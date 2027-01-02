/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "AreaDefines.h"
#include "DBCEnums.h"
#include "DBCStructure.h"
#include "gtest/gtest.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h" // last: it has a using namespace testing
#include <memory>
#include <vector>

namespace
{
struct InstanceDifficultyEntry
{
    uint32 Difficulty = 0;
    uint32 Heroic = 0;
};

class InstanceDifficultyCapture : public ServerScript
{
public:
    InstanceDifficultyCapture() : ServerScript("InstanceDifficultyCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_INSTANCE_DIFFICULTY)
            return;

        InstanceDifficultyEntry entry;
        entry.Difficulty = packet.read<uint32>(0);
        entry.Heroic = packet.read<uint32>(4);
        Packets.push_back(entry);
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new InstanceDifficultyCapture();

        Session = session;
        Packets.clear();
    }

    inline static InstanceDifficultyCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<InstanceDifficultyEntry> Packets;
};

class RaidDifficultyTestMap : public TestMap
{
public:
    void Configure(uint32 mapId, uint32 flags, Difficulty difficulty)
    {
        _entry = {};
        _entry.MapID = mapId;
        _entry.map_type = MAP_RAID;
        _entry.Flags = flags;
        _entry.entrance_map = -1;
        const_cast<MapEntry const*&>(i_mapEntry) = &_entry;
        i_spawnMode = static_cast<uint8>(difficulty);
    }

private:
    MapEntry _entry{};
};

class DynamicRaidDifficultyTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        RaidMap = std::make_unique<RaidDifficultyTestMap>();
        Tester = CreateTestPlayer(93601, "DynamicRaidTester");
        Tester->SetSocialForTest(&Social);
        InstanceDifficultyCapture::Start(Tester->GetSession());
    }

    void TearDown() override
    {
        InstanceDifficultyCapture::Session = nullptr;
        InstanceDifficultyCapture::Packets.clear();
        Tester->SetSocialForTest(nullptr);
        SwitchMap(Tester, GetTestMap());
        RaidMap.reset();
        IntegrationTestFixture::TearDown();
    }

    static void SwitchMap(TestPlayer* player, Map* map)
    {
        if (player->IsInWorld())
            player->RemoveFromWorld();

        player->ResetMap();
        player->SetMap(map);
        player->AddToWorld();
    }

    PlayerSocial Social;
    std::unique_ptr<RaidDifficultyTestMap> RaidMap;
    TestPlayer* Tester = nullptr;
};
}

TEST_F(DynamicRaidDifficultyTest, DynamicHeroicRaidSendsBaseDifficultyAndHeroicFlag)
{
    SwitchMap(Tester, RaidMap.get());

    struct Case
    {
        uint32 MapId;
        uint32 Flags;
        Difficulty SpawnMode;
        uint32 ExpectedDifficulty;
        uint32 ExpectedHeroic;
    };

    Case const cases[] =
    {
        { MAP_ICECROWN_CITADEL, MAP_FLAG_DYNAMIC_DIFFICULTY, RAID_DIFFICULTY_10MAN_NORMAL, 0, 0 },
        { MAP_ICECROWN_CITADEL, MAP_FLAG_DYNAMIC_DIFFICULTY, RAID_DIFFICULTY_25MAN_NORMAL, 1, 0 },
        { MAP_ICECROWN_CITADEL, MAP_FLAG_DYNAMIC_DIFFICULTY, RAID_DIFFICULTY_10MAN_HEROIC, 0, 1 },
        { MAP_ICECROWN_CITADEL, MAP_FLAG_DYNAMIC_DIFFICULTY, RAID_DIFFICULTY_25MAN_HEROIC, 1, 1 },
        { MAP_TRIAL_OF_THE_CRUSADER, 0, RAID_DIFFICULTY_10MAN_HEROIC, 2, 0 },
        { MAP_TRIAL_OF_THE_CRUSADER, 0, RAID_DIFFICULTY_25MAN_HEROIC, 3, 0 }
    };

    for (Case const& tc : cases)
    {
        InstanceDifficultyCapture::Packets.clear();
        RaidMap->Configure(tc.MapId, tc.Flags, tc.SpawnMode);
        Tester->SendInitialPacketsBeforeAddToMap();

        ASSERT_EQ(InstanceDifficultyCapture::Packets.size(), 1u);
        EXPECT_EQ(InstanceDifficultyCapture::Packets[0].Difficulty, tc.ExpectedDifficulty);
        EXPECT_EQ(InstanceDifficultyCapture::Packets[0].Heroic, tc.ExpectedHeroic);
    }
}
