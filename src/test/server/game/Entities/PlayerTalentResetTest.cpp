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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <vector>

namespace
{
constexpr uint32 TEST_TALENT_SPELL_ID = 14522;
constexpr uint32 TEST_TALENT_ID = 342;

class TalentResetTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    uint32 GetUsedTalentCountForTest() const { return m_usedTalentCount; }

    void SetTalentStateForTest(uint8 level, uint32 usedCount, uint32 freePoints, uint32 lastResetCost = 0)
    {
        SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        SetLevel(level);
        m_usedTalentCount = usedCount;
        m_resetTalentsCost = lastResetCost;
        m_resetTalentsTime = 0;
        SetFreeTalentPoints(freePoints);
    }

    void AddFakeTalentEntry(uint32 spellId, uint32 talentId)
    {
        auto* talent = new PlayerTalent();
        talent->State = PLAYERSPELL_UNCHANGED;
        talent->specMask = GetActiveSpecMask();
        talent->talentID = talentId;
        talent->inSpellBook = false;
        m_talents[spellId] = talent;
    }

    void ClearFakeTalentEntries()
    {
        for (auto& [spellId, talent] : m_talents)
            delete talent;

        m_talents.clear();
    }
};

class BuyFailedCapture : public ServerScript
{
public:
    BuyFailedCapture() : ServerScript("TalentResetBuyFailedCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != SMSG_BUY_FAILED)
            return;

        Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new BuyFailedCapture();
    }

    inline static BuyFailedCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Sent;
};

class TalentResetHookCapture : public PlayerScript
{
public:
    TalentResetHookCapture() : PlayerScript("TalentResetHookCapture", { PLAYERHOOK_ON_TALENTS_RESET }) { }

    void OnPlayerTalentsReset(Player* /*player*/, bool noCost) override
    {
        if (!Capturing)
            return;

        Calls.push_back(noCost);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TalentResetHookCapture();
    }

    inline static TalentResetHookCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<bool> Calls;
};

uint8 ReadBuyFailedError(WorldPacket packet)
{
    ObjectGuid vendorGuid;
    uint32 itemEntry = 0;
    uint8 error = 0;
    packet >> vendorGuid >> itemEntry >> error;
    EXPECT_TRUE(vendorGuid.IsEmpty());
    EXPECT_EQ(itemEntry, 0u);
    EXPECT_EQ(packet.rpos(), packet.size());
    return error;
}

class PlayerTalentResetTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        BuyFailedCapture::EnsureRegistered();
        TalentResetHookCapture::EnsureRegistered();

        auto* session = new WorldSession(1, "TalentResetTester", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        Player = new TalentResetTestPlayer(session);
        Player->ForceInitValues(1);
        session->SetPlayer(Player);
        Player->SetSession(session);
        Player->SetMap(GetTestMap());
        Player->AddToWorld();

        BuyFailedCapture::Sent.clear();
        BuyFailedCapture::Capturing = true;
        TalentResetHookCapture::Calls.clear();
        TalentResetHookCapture::Capturing = true;
    }

    void TearDown() override
    {
        BuyFailedCapture::Capturing = false;
        BuyFailedCapture::Sent.clear();
        TalentResetHookCapture::Capturing = false;
        TalentResetHookCapture::Calls.clear();

        if (Player)
        {
            Player->ClearFakeTalentEntries();
            if (Player->IsInWorld())
                Player->RemoveFromWorld();

            Player = nullptr;
        }

        IntegrationTestFixture::TearDown();
    }

    TalentResetTestPlayer* Player = nullptr;
};
}

TEST_F(PlayerTalentResetTest, InsufficientMoneyPreservesUsedTalentCountAndTalents)
{
    Player->SetTalentStateForTest(70, 61, 0);
    Player->AddFakeTalentEntry(TEST_TALENT_SPELL_ID, TEST_TALENT_ID);
    Player->SetMoney(0);

    EXPECT_FALSE(Player->resetTalents(false));

    EXPECT_EQ(Player->GetUsedTalentCountForTest(), 61u);
    EXPECT_TRUE(Player->HasTalent(TEST_TALENT_SPELL_ID, Player->GetActiveSpec()));
    EXPECT_EQ(Player->GetMoney(), 0u);
    EXPECT_TRUE(TalentResetHookCapture::Calls.empty());

    ASSERT_EQ(BuyFailedCapture::Sent.size(), 1u);
    EXPECT_EQ(ReadBuyFailedError(BuyFailedCapture::Sent[0]), uint8(BUY_ERR_NOT_ENOUGHT_MONEY));

    // Levelling up after a failed reset must grant only the new level's point, not the full pool again.
    Player->SetLevel(71);
    Player->InitTalentForLevel();
    EXPECT_EQ(Player->GetFreeTalentPoints(), 1u);
}

TEST_F(PlayerTalentResetTest, SecondResetInsufficientMoneyPreservesUsedTalentCount)
{
    // After one paid 1g reset, the next reset costs 5g; holding 1g must fail without mutating state.
    Player->SetTalentStateForTest(70, 61, 0, 1 * GOLD);
    Player->AddFakeTalentEntry(TEST_TALENT_SPELL_ID, TEST_TALENT_ID);
    Player->SetMoney(1 * GOLD);

    ASSERT_EQ(Player->resetTalentsCost(), uint32(5 * GOLD));
    EXPECT_FALSE(Player->resetTalents(false));

    EXPECT_EQ(Player->GetUsedTalentCountForTest(), 61u);
    EXPECT_TRUE(Player->HasTalent(TEST_TALENT_SPELL_ID, Player->GetActiveSpec()));
    EXPECT_EQ(Player->GetMoney(), uint32(1 * GOLD));
    EXPECT_TRUE(TalentResetHookCapture::Calls.empty());

    ASSERT_EQ(BuyFailedCapture::Sent.size(), 1u);
    EXPECT_EQ(ReadBuyFailedError(BuyFailedCapture::Sent[0]), uint8(BUY_ERR_NOT_ENOUGHT_MONEY));

    Player->SetLevel(71);
    Player->InitTalentForLevel();
    EXPECT_EQ(Player->GetFreeTalentPoints(), 1u);
}

TEST_F(PlayerTalentResetTest, SufficientMoneyResetsTalentsAndChargesCost)
{
    Player->SetTalentStateForTest(70, 61, 0);
    Player->SetMoney(2 * GOLD);

    EXPECT_TRUE(Player->resetTalents(false));

    EXPECT_EQ(Player->GetUsedTalentCountForTest(), 0u);
    EXPECT_EQ(Player->GetFreeTalentPoints(), 61u);
    EXPECT_EQ(Player->GetMoney(), uint32(1 * GOLD));
    EXPECT_EQ(Player->resetTalentsCost(), uint32(5 * GOLD));
    EXPECT_TRUE(BuyFailedCapture::Sent.empty());

    ASSERT_EQ(TalentResetHookCapture::Calls.size(), 1u);
    EXPECT_FALSE(TalentResetHookCapture::Calls[0]);
}

TEST_F(PlayerTalentResetTest, FreeResetSkipsMoneyCheck)
{
    Player->SetTalentStateForTest(70, 61, 0);
    Player->SetMoney(0);

    EXPECT_TRUE(Player->resetTalents(true));

    EXPECT_EQ(Player->GetUsedTalentCountForTest(), 0u);
    EXPECT_EQ(Player->GetFreeTalentPoints(), 61u);
    EXPECT_EQ(Player->GetMoney(), 0u);
    EXPECT_EQ(Player->resetTalentsCost(), uint32(1 * GOLD));
    EXPECT_TRUE(BuyFailedCapture::Sent.empty());

    ASSERT_EQ(TalentResetHookCapture::Calls.size(), 1u);
    EXPECT_TRUE(TalentResetHookCapture::Calls[0]);
}

TEST_F(PlayerTalentResetTest, ConfigNoResetTalentCostSkipsMoneyCheck)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_NO_RESET_TALENT_COST)).WillByDefault(Return(true));

    Player->SetTalentStateForTest(70, 61, 0);
    Player->SetMoney(0);

    EXPECT_TRUE(Player->resetTalents(false));

    EXPECT_EQ(Player->GetUsedTalentCountForTest(), 0u);
    EXPECT_EQ(Player->GetFreeTalentPoints(), 61u);
    EXPECT_EQ(Player->GetMoney(), 0u);
    EXPECT_TRUE(BuyFailedCapture::Sent.empty());

    ASSERT_EQ(TalentResetHookCapture::Calls.size(), 1u);
    EXPECT_FALSE(TalentResetHookCapture::Calls[0]);
}

TEST_F(PlayerTalentResetTest, InsufficientMoneyPreservesAtLoginResetFlag)
{
    Player->SetTalentStateForTest(70, 61, 0);
    Player->SetAtLoginFlag(AT_LOGIN_RESET_TALENTS);
    Player->SetMoney(0);

    EXPECT_FALSE(Player->resetTalents(false));

    EXPECT_TRUE(Player->HasAtLoginFlag(AT_LOGIN_RESET_TALENTS));
    EXPECT_EQ(Player->GetUsedTalentCountForTest(), 61u);
    EXPECT_TRUE(TalentResetHookCapture::Calls.empty());
    ASSERT_EQ(BuyFailedCapture::Sent.size(), 1u);
    EXPECT_EQ(ReadBuyFailedError(BuyFailedCapture::Sent[0]), uint8(BUY_ERR_NOT_ENOUGHT_MONEY));
}

TEST_F(PlayerTalentResetTest, ZeroUsedTalentsReturnsFalseWithoutCharging)
{
    Player->SetTalentStateForTest(70, 0, 61);
    Player->SetMoney(2 * GOLD);

    EXPECT_FALSE(Player->resetTalents(false));

    EXPECT_EQ(Player->GetUsedTalentCountForTest(), 0u);
    EXPECT_EQ(Player->GetFreeTalentPoints(), 61u);
    EXPECT_EQ(Player->GetMoney(), uint32(2 * GOLD));
    EXPECT_TRUE(BuyFailedCapture::Sent.empty());
}
