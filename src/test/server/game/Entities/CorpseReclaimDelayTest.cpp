/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "Corpse.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <chrono>
#include <thread>
#include <utility>
#include <vector>

namespace
{
class CorpseReclaimPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;
    void SetDeathExpireTimeForTest(time_t expireTime) { m_deathExpireTime = expireTime; }
};

class CorpseDelayPacketCapture : public ServerScript
{
public:
    CorpseDelayPacketCapture() : ServerScript("CorpseDelayPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }
    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == SMSG_CORPSE_RECLAIM_DELAY)
            Delays.push_back(packet.read<uint32>(0));
    }
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint32> Delays;
};

class CorpseReclaimDelayTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        static bool registered = false;
        if (!std::exchange(registered, true))
            new CorpseDelayPacketCapture();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        GameTime::UpdateGameTimers();

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DEATH_CORPSE_RECLAIM_DELAY_PVP)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DEATH_CORPSE_RECLAIM_DELAY_PVE)).WillByDefault(Return(true));

        auto* session = new WorldSession(9711, "ReclaimTest", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        Ghost = new CorpseReclaimPlayer(session);
        Ghost->ForceInitValues(9711);
        session->SetPlayer(Ghost);
        Ghost->SetSession(session);
        Ghost->SetMap(GetTestMap());
        Ghost->AddToWorld();
        Ghost->SetSocialForTest(&Social);
        Ghost->Relocate(100.0f, 100.0f, 0.0f, 0.0f);

        CorpseDelayPacketCapture::Session = session;
        CorpseDelayPacketCapture::Delays.clear();
    }

    void TearDown() override
    {
        CorpseDelayPacketCapture::Session = nullptr;
        CorpseDelayPacketCapture::Delays.clear();
        RemoveCorpseIfPresent();

        if (Ghost)
        {
            Ghost->SetSocialForTest(nullptr);
            if (Ghost->IsInWorld())
                Ghost->RemoveFromWorld();
        }
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
        IntegrationTestFixture::TearDown();
    }

    void RemoveCorpseIfPresent()
    {
        if (!Ghost || !GetTestMap())
            return;

        if (Corpse* corpse = GetTestMap()->GetCorpseByPlayer(Ghost->GetGUID()))
        {
            GetTestMap()->RemoveCorpse(corpse);
            delete corpse;
        }
    }

    Corpse* SpawnCorpse(CorpseType type)
    {
        RemoveCorpseIfPresent();
        auto* corpse = new Corpse(type);
        EXPECT_TRUE(corpse->Create(97110, Ghost));
        GetTestMap()->AddCorpse(corpse);
        corpse->AddToWorld();
        return corpse;
    }

    void MakeGhost()
    {
        Ghost->setDeathState(DeathState::Dead);
        Ghost->SetHealth(1);
        Ghost->SetPlayerFlag(PLAYER_FLAGS_GHOST);
    }

    PlayerSocial Social;
    CorpseReclaimPlayer* Ghost = nullptr;
};
}

TEST_F(CorpseReclaimDelayTest, CalculateOnLoadMatchesDeathTiersAndConfig)
{
    GameTime::UpdateGameTimers();
    Corpse* corpse = SpawnCorpse(CORPSE_RESURRECTABLE_PVE);
    time_t const ghostTime = corpse->GetGhostTime();

    // Consecutive deaths released in the same second: 30s, 60s, 120s (not shifted to 60s/120s).
    Ghost->SetDeathExpireTimeForTest(ghostTime + DEATH_EXPIRE_STEP);
    EXPECT_EQ(Ghost->CalculateCorpseReclaimDelay(true), 30 * IN_MILLISECONDS);
    Ghost->SetDeathExpireTimeForTest(ghostTime + 2 * DEATH_EXPIRE_STEP);
    EXPECT_EQ(Ghost->CalculateCorpseReclaimDelay(true), 60 * IN_MILLISECONDS);
    Ghost->SetDeathExpireTimeForTest(ghostTime + 3 * DEATH_EXPIRE_STEP);
    EXPECT_EQ(Ghost->CalculateCorpseReclaimDelay(true), 120 * IN_MILLISECONDS);

    // Underflow protection when m_deathExpireTime <= ghostTime + 1 or 0 keeps base 30s tier.
    Ghost->SetDeathExpireTimeForTest(ghostTime);
    EXPECT_EQ(Ghost->CalculateCorpseReclaimDelay(true), 30 * IN_MILLISECONDS);
    Ghost->SetDeathExpireTimeForTest(0);
    EXPECT_EQ(Ghost->CalculateCorpseReclaimDelay(true), 30 * IN_MILLISECONDS);

    // Remaining time decreases as wall time advances instead of restarting a full 30s delay.
    Ghost->SetDeathExpireTimeForTest(ghostTime + DEATH_EXPIRE_STEP);
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    GameTime::UpdateGameTimers();
    int32 const elapsed = int32(GameTime::GetGameTime().count() - ghostTime);
    EXPECT_GT(elapsed, 0);
    EXPECT_EQ(Ghost->CalculateCorpseReclaimDelay(true), (30 - elapsed) * IN_MILLISECONDS);

    // PvE delay disabled yields no delay; PvP delay disabled keeps the base 30s PvP delay.
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DEATH_CORPSE_RECLAIM_DELAY_PVE)).WillByDefault(Return(false));
    EXPECT_EQ(Ghost->CalculateCorpseReclaimDelay(true), -1);
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DEATH_CORPSE_RECLAIM_DELAY_PVP)).WillByDefault(Return(false));
    SpawnCorpse(CORPSE_RESURRECTABLE_PVP);
    Ghost->SetDeathExpireTimeForTest(0);
    EXPECT_EQ(Ghost->CalculateCorpseReclaimDelay(true), 30 * IN_MILLISECONDS);
}

TEST_F(CorpseReclaimDelayTest, ReconnectToCharInWorldSendsZeroOrRemainingDelay)
{
    // Alive character with no delay receives SMSG_CORPSE_RECLAIM_DELAY(0) once.
    Ghost->GetSession()->HandlePlayerLoginToCharInWorld(Ghost);
    ASSERT_EQ(CorpseDelayPacketCapture::Delays.size(), 1u);
    EXPECT_EQ(CorpseDelayPacketCapture::Delays[0], 0u);

    // Ghost with an active delay receives the remaining time without restarting or lengthening it.
    MakeGhost();
    SpawnCorpse(CORPSE_RESURRECTABLE_PVE);
    Ghost->SetDeathExpireTimeForTest(GameTime::GetGameTime().count() + DEATH_EXPIRE_STEP);
    Ghost->SendCorpseReclaimDelay(20 * IN_MILLISECONDS);
    CorpseDelayPacketCapture::Delays.clear();
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    GameTime::UpdateGameTimers();
    Ghost->GetSession()->HandlePlayerLoginToCharInWorld(Ghost);
    ASSERT_EQ(CorpseDelayPacketCapture::Delays.size(), 1u);
    EXPECT_GT(CorpseDelayPacketCapture::Delays[0], 18u * IN_MILLISECONDS);
    EXPECT_LT(CorpseDelayPacketCapture::Delays[0], 20u * IN_MILLISECONDS);
    EXPECT_TRUE(Ghost->HasCorpseReclaimDelay());
}
