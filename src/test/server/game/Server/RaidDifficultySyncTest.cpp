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
#include "Group.h"
#include "gtest/gtest.h"
#include "ObjectAccessor.h"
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
class RaidDifficultyCapture : public ServerScript
{
public:
    RaidDifficultyCapture() : ServerScript("RaidDifficultyCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == MSG_SET_RAID_DIFFICULTY)
        {
            Difficulties.push_back(packet.read<uint32>(0));
            GroupFlags.push_back(packet.read<uint32>(8));
        }
        else if (packet.GetOpcode() == SMSG_GROUP_LIST)
            GroupListDifficulties.push_back(packet.read<uint8>(packet.size() - 2));
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new RaidDifficultyCapture();

        Session = session;
        Clear();
    }

    static void Clear()
    {
        Difficulties.clear();
        GroupFlags.clear();
        GroupListDifficulties.clear();
    }

    inline static RaidDifficultyCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint32> Difficulties;
    inline static std::vector<uint32> GroupFlags;
    inline static std::vector<uint8> GroupListDifficulties;
};

class RaidSyncTestGroup : public Group
{
public:
    ~RaidSyncTestGroup()
    {
        for (Player* player : _linked)
            player->SetGroup(nullptr);
    }

    void Setup(Player* leader, Player* member, Difficulty difficulty)
    {
        m_groupType = GROUPTYPE_RAID;
        m_raidDifficulty = difficulty;
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
        AddTestMember(leader);
        AddTestMember(member);
    }

private:
    void AddTestMember(Player* player)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = 0;
        slot.flags = 0;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
        player->SetGroup(this, 0);
        _linked.push_back(player);
    }

    std::vector<Player*> _linked;
};

class RaidSyncTestMap : public TestMap
{
public:
    void Configure(uint32 mapId, Difficulty difficulty, uint32 flags = 0)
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

class RaidDifficultySyncTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        Raid25Map = std::make_unique<RaidSyncTestMap>();
        DownscaledRaidMap = std::make_unique<RaidSyncTestMap>();
        Tester = CreateTestPlayer(93641, "RaidSyncTester");
        Tester->SetSocialForTest(&Social);
        ObjectAccessor::AddObject<Player>(Tester);
        RaidDifficultyCapture::Start(Tester->GetSession());
    }

    void TearDown() override
    {
        RaidDifficultyCapture::Session = nullptr;
        RaidDifficultyCapture::Clear();
        ObjectAccessor::RemoveObject<Player>(Tester);
        Tester->SetSocialForTest(nullptr);
        SwitchMap(Tester, GetTestMap());
        DownscaledRaidMap.reset();
        Raid25Map.reset();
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
    std::unique_ptr<RaidSyncTestMap> Raid25Map;
    std::unique_ptr<RaidSyncTestMap> DownscaledRaidMap;
    TestPlayer* Tester = nullptr;
};
}

TEST_F(RaidDifficultySyncTest, ClientFollowsRaidDifficultyOnLoginReconnectAndMapChange)
{
    Tester->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);
    Tester->SendInitialPacketsAfterAddToMap();

    ASSERT_EQ(RaidDifficultyCapture::Difficulties.size(), 1u);
    EXPECT_EQ(RaidDifficultyCapture::Difficulties[0], uint32(RAID_DIFFICULTY_10MAN_NORMAL));

    RaidDifficultyCapture::Clear();
    Tester->SendInitialPacketsAfterAddToMap();
    EXPECT_TRUE(RaidDifficultyCapture::Difficulties.empty());

    Tester->GetSession()->HandlePlayerLoginToCharInWorld(Tester);
    ASSERT_EQ(RaidDifficultyCapture::Difficulties.size(), 1u);
    EXPECT_EQ(RaidDifficultyCapture::Difficulties[0], uint32(RAID_DIFFICULTY_10MAN_NORMAL));

    RaidDifficultyCapture::Clear();
    Raid25Map->Configure(MAP_ICECROWN_CITADEL, RAID_DIFFICULTY_25MAN_NORMAL);
    Tester->SetRaidDifficulty(RAID_DIFFICULTY_25MAN_NORMAL);
    SwitchMap(Tester, Raid25Map.get());

    Tester->GetSession()->HandlePlayerLoginToCharInWorld(Tester);

    ASSERT_EQ(RaidDifficultyCapture::Difficulties.size(), 1u);
    EXPECT_EQ(RaidDifficultyCapture::Difficulties[0], uint32(RAID_DIFFICULTY_25MAN_NORMAL));

    DownscaledRaidMap->Configure(MAP_MOLTEN_CORE, RAID_DIFFICULTY_10MAN_NORMAL);
    RaidDifficultyCapture::Clear();
    SwitchMap(Tester, DownscaledRaidMap.get());
    Tester->SendInitialPacketsAfterAddToMap();

    ASSERT_EQ(RaidDifficultyCapture::Difficulties.size(), 1u);
    EXPECT_EQ(RaidDifficultyCapture::Difficulties[0], uint32(RAID_DIFFICULTY_10MAN_NORMAL));

    RaidDifficultyCapture::Clear();
    SwitchMap(Tester, Raid25Map.get());
    Tester->SendInitialPacketsAfterAddToMap();

    ASSERT_EQ(RaidDifficultyCapture::Difficulties.size(), 1u);
    EXPECT_EQ(RaidDifficultyCapture::Difficulties[0], uint32(RAID_DIFFICULTY_25MAN_NORMAL));

    // The client has it now
    RaidDifficultyCapture::Clear();
    SwitchMap(Tester, GetTestMap());
    Tester->SendInitialPacketsAfterAddToMap();
    EXPECT_TRUE(RaidDifficultyCapture::Difficulties.empty());

    SwitchMap(Tester, DownscaledRaidMap.get());
    Tester->SendInitialPacketsAfterAddToMap();
    RaidDifficultyCapture::Clear();
    SwitchMap(Tester, GetTestMap());
    Tester->SendInitialPacketsAfterAddToMap();

    ASSERT_EQ(RaidDifficultyCapture::Difficulties.size(), 1u);
    EXPECT_EQ(RaidDifficultyCapture::Difficulties[0], uint32(RAID_DIFFICULTY_25MAN_NORMAL));
}

TEST_F(RaidDifficultySyncTest, LeaderInDynamicRaidGetsGroupValueFromGroupList)
{
    TestPlayer* member = CreateTestPlayer(93642, "RaidSyncMember");
    RaidSyncTestGroup group;
    group.Setup(Tester, member, RAID_DIFFICULTY_25MAN_NORMAL);
    Tester->SetRaidDifficulty(RAID_DIFFICULTY_25MAN_NORMAL);
    DownscaledRaidMap->Configure(MAP_MOLTEN_CORE, RAID_DIFFICULTY_10MAN_NORMAL);
    SwitchMap(Tester, DownscaledRaidMap.get());
    Tester->SendInitialPacketsAfterAddToMap();

    RaidDifficultyCapture::Clear();
    Raid25Map->Configure(MAP_ICECROWN_CITADEL, RAID_DIFFICULTY_25MAN_NORMAL, MAP_FLAG_DYNAMIC_DIFFICULTY);
    SwitchMap(Tester, Raid25Map.get());
    Tester->SendInitialPacketsAfterAddToMap();

    ASSERT_EQ(RaidDifficultyCapture::Difficulties.size(), 1u);
    EXPECT_EQ(RaidDifficultyCapture::Difficulties[0], uint32(RAID_DIFFICULTY_25MAN_NORMAL));
    EXPECT_EQ(RaidDifficultyCapture::GroupFlags[0], 0u);
    ASSERT_EQ(RaidDifficultyCapture::GroupListDifficulties.size(), 1u);
    EXPECT_EQ(RaidDifficultyCapture::GroupListDifficulties[0], uint8(RAID_DIFFICULTY_25MAN_NORMAL));
}
