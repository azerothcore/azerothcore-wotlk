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
#include "DBCfmt.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_AREA_NORTHSHIRE = 9;    // area_level == 0
constexpr uint32 TEST_AREA_GOLDSHIRE  = 87;   // area_level == 5
constexpr uint32 TEST_AREA_VERDANTIS  = 2521; // area_level == -1
constexpr uint32 TEST_EXPLORE_XP      = 100;

struct ExplorePacket
{
    uint32 AreaId = 0;
    uint32 Xp = 0;
};

class ExplorationPacketCapture : public ServerScript
{
public:
    ExplorationPacketCapture()
        : ServerScript("ExplorationPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == SMSG_EXPLORATION_EXPERIENCE)
            Packets.push_back({ packet.read<uint32>(0), packet.read<uint32>(4) });
    }

    inline static WorldSession* Session = nullptr;
    inline static std::vector<ExplorePacket> Packets;
};

class ExplorationXPHookSpy : public PlayerScript
{
public:
    ExplorationXPHookSpy()
        : PlayerScript("ExplorationXPHookSpy",
            { PLAYERHOOK_ON_BEFORE_GET_LEVEL_FOR_XP_GAIN, PLAYERHOOK_ON_GIVE_EXP }) { }

    void OnPlayerBeforeGetLevelForXPGain(Player const* player, uint8& /*level*/) override
    {
        if (player == Target)
            Events.push_back("before_level");
    }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8 xpSource) override
    {
        if (player != Target)
            return;

        Events.push_back("give_xp");
        LastVictim = victim;
        LastSource = xpSource;
        amount = OverrideXP;
    }

    inline static Player* Target = nullptr;
    inline static uint32 OverrideXP = 0;
    inline static Unit* LastVictim = nullptr;
    inline static uint8 LastSource = 0;
    inline static std::vector<std::string> Events;
};

class ExplorationExperienceTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        static bool registered = false;
        if (!std::exchange(registered, true))
        {
            new ExplorationPacketCapture();
            new ExplorationXPHookSpy();
        }
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            GTEST_SKIP() << "AC_DATA_DIR is not set";

        std::string const file = std::string(dataDir) + "/dbc/AreaTable.dbc";
        if (!_areas.Load(file.c_str()))
            GTEST_SKIP() << "no client data: " << file;

        for (uint32 areaId : { TEST_AREA_NORTHSHIRE, TEST_AREA_GOLDSHIRE, TEST_AREA_VERDANTIS })
        {
            AreaTableEntry const* loaded = _areas.LookupEntry(areaId);
            ASSERT_NE(loaded, nullptr) << "missing AreaTable row " << areaId;

            std::unique_ptr<AreaTableEntry> prev;
            if (AreaTableEntry const* existing = sAreaTableStore.LookupEntry(areaId))
                prev = std::make_unique<AreaTableEntry>(*existing);

            _savedAreas.emplace_back(areaId, std::move(prev));
            sAreaTableStore.SetEntry(areaId, new AreaTableEntry(*loaded));
        }

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(80));
        ON_CALL(*GetWorldMock(), getFloatConfig(RATE_XP_EXPLORE)).WillByDefault(Return(1.0f));

        Explorer = CreateTestPlayer(9701, "Explorer");
        Explorer->setDeathState(DeathState::Alive);
        Explorer->SetLevel(10);
        Explorer->SetUInt32Value(PLAYER_XP, 0);
        Explorer->SetUInt32Value(PLAYER_NEXT_LEVEL_XP, 10000);

        ExplorationPacketCapture::Session = Explorer->GetSession();
        ExplorationPacketCapture::Packets.clear();
        ExplorationXPHookSpy::Target = Explorer;
        ExplorationXPHookSpy::OverrideXP = TEST_EXPLORE_XP;
        ExplorationXPHookSpy::LastVictim = nullptr;
        ExplorationXPHookSpy::LastSource = 0;
        ExplorationXPHookSpy::Events.clear();
    }

    void TearDown() override
    {
        ExplorationPacketCapture::Session = nullptr;
        ExplorationPacketCapture::Packets.clear();
        ExplorationXPHookSpy::Target = nullptr;
        ExplorationXPHookSpy::Events.clear();

        for (auto& [areaId, prev] : _savedAreas)
            sAreaTableStore.SetEntry(areaId, prev ? new AreaTableEntry(*prev) : nullptr);
        _savedAreas.clear();

        IntegrationTestFixture::TearDown();
    }

    void ClearExploredBit(uint32 areaId)
    {
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
        ASSERT_NE(area, nullptr);
        Explorer->RemoveFlag(PLAYER_EXPLORED_ZONES_1 + area->exploreFlag / 32, 1u << (area->exploreFlag % 32));
    }

    bool HasExploredBit(uint32 areaId) const
    {
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
        if (!area)
            return false;

        return (Explorer->GetUInt32Value(PLAYER_EXPLORED_ZONES_1 + area->exploreFlag / 32)
            & (1u << (area->exploreFlag % 32))) != 0;
    }

    TestPlayer* Explorer = nullptr;

private:
    DBCStorage<AreaTableEntry> _areas{ AreaTableEntryfmt };
    std::vector<std::pair<uint32, std::unique_ptr<AreaTableEntry>>> _savedAreas;
};
}

TEST_F(ExplorationExperienceTest, LevelZeroAreaSendsDiscoveryWhileNegativeStaysSilent)
{
    // Negative area_level stays silent.
    Explorer->SetZoneAndAreaForTest(357, TEST_AREA_VERDANTIS);
    Explorer->CheckAreaExploreAndOutdoor();
    EXPECT_TRUE(HasExploredBit(TEST_AREA_VERDANTIS));
    EXPECT_TRUE(ExplorationPacketCapture::Packets.empty());

    // Zero area_level sends discovery with 0 XP and does not run XP hooks.
    Explorer->SetZoneAndAreaForTest(12, TEST_AREA_NORTHSHIRE);
    Explorer->CheckAreaExploreAndOutdoor();
    EXPECT_TRUE(HasExploredBit(TEST_AREA_NORTHSHIRE));
    EXPECT_TRUE(ExplorationXPHookSpy::Events.empty());
    ASSERT_EQ(ExplorationPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(ExplorationPacketCapture::Packets[0].AreaId, TEST_AREA_NORTHSHIRE);
    EXPECT_EQ(ExplorationPacketCapture::Packets[0].Xp, 0u);

    // Revisiting an already explored area does not resend.
    Explorer->CheckAreaExploreAndOutdoor();
    EXPECT_EQ(ExplorationPacketCapture::Packets.size(), 1u);
}

TEST_F(ExplorationExperienceTest, LeveledAreaReportsActualAwardedXPAndPreservesHooks)
{
    Explorer->SetZoneAndAreaForTest(12, TEST_AREA_GOLDSHIRE);

    // Normal player receives full XP; hooks run in order with expected arguments.
    Explorer->CheckAreaExploreAndOutdoor();
    ASSERT_EQ(ExplorationPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(ExplorationPacketCapture::Packets[0].AreaId, TEST_AREA_GOLDSHIRE);
    EXPECT_EQ(ExplorationPacketCapture::Packets[0].Xp, TEST_EXPLORE_XP);
    EXPECT_EQ(Explorer->GetUInt32Value(PLAYER_XP), TEST_EXPLORE_XP);
    ASSERT_GE(ExplorationXPHookSpy::Events.size(), 2u);
    EXPECT_EQ(ExplorationXPHookSpy::Events[0], "before_level");
    EXPECT_EQ(ExplorationXPHookSpy::Events[1], "give_xp");
    EXPECT_EQ(ExplorationXPHookSpy::LastVictim, nullptr);
    EXPECT_EQ(ExplorationXPHookSpy::LastSource, static_cast<uint8>(PlayerXPSource::XPSOURCE_EXPLORE));

    // XP-disabled player receives 0 XP and must be sent 0 in SMSG_EXPLORATION_EXPERIENCE.
    ClearExploredBit(TEST_AREA_GOLDSHIRE);
    Explorer->SetPlayerFlag(PLAYER_FLAGS_NO_XP_GAIN);
    Explorer->CheckAreaExploreAndOutdoor();
    ASSERT_EQ(ExplorationPacketCapture::Packets.size(), 2u);
    EXPECT_EQ(ExplorationPacketCapture::Packets[1].AreaId, TEST_AREA_GOLDSHIRE);
    EXPECT_EQ(ExplorationPacketCapture::Packets[1].Xp, 0u);
    EXPECT_EQ(Explorer->GetUInt32Value(PLAYER_XP), TEST_EXPLORE_XP);

    // Partial play-time halves awarded XP and reports the halved amount.
    ClearExploredBit(TEST_AREA_GOLDSHIRE);
    Explorer->RemovePlayerFlag(PLAYER_FLAGS_NO_XP_GAIN);
    Explorer->SetPlayerFlag(PLAYER_FLAGS_PARTIAL_PLAY_TIME);
    Explorer->CheckAreaExploreAndOutdoor();
    ASSERT_EQ(ExplorationPacketCapture::Packets.size(), 3u);
    EXPECT_EQ(ExplorationPacketCapture::Packets[2].AreaId, TEST_AREA_GOLDSHIRE);
    EXPECT_EQ(ExplorationPacketCapture::Packets[2].Xp, TEST_EXPLORE_XP / 2);
    EXPECT_EQ(Explorer->GetUInt32Value(PLAYER_XP), TEST_EXPLORE_XP + TEST_EXPLORE_XP / 2);
}
