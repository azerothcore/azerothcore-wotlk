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
#include "AreaDefines.h"
#include "Common.h"
#include "DatabaseEnv.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GameTime.h"
#include "Group.h"
#include "InstancePackets.h"
#include "InstanceSaveMgr.h"
#include "Map.h"
#include "MapInstanced.h"
#include "ObjectAccessor.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "SQLOperation.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <ctime>
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
struct DifficultyPacket
{
    uint32 Difficulty = 0;
    uint32 SetLocal = 0;
    uint32 SetParty = 0;
};

struct GroupListDifficulties
{
    uint8 DungeonDifficulty = 0;
    uint8 RaidDifficulty = 0;
    uint8 RaidHeroic = 0;
};

class GroupDifficultyCapture : public ServerScript
{
public:
    GroupDifficultyCapture() : ServerScript("GroupDifficultyCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == LeaderSession)
            RecordPacket(packet, LeaderDungeonPackets, LeaderRaidPackets, LeaderGroupLists);
        else if (session == MemberSession)
            RecordPacket(packet, MemberDungeonPackets, MemberRaidPackets, MemberGroupLists);
    }

    static void Start(WorldSession* leader, WorldSession* member)
    {
        if (!Instance)
            Instance = new GroupDifficultyCapture();

        LeaderSession = leader;
        MemberSession = member;
        Clear();
    }

    static void Clear()
    {
        LeaderDungeonPackets.clear();
        LeaderRaidPackets.clear();
        LeaderGroupLists.clear();
        MemberDungeonPackets.clear();
        MemberRaidPackets.clear();
        MemberGroupLists.clear();
    }

    inline static GroupDifficultyCapture* Instance = nullptr;
    inline static WorldSession* LeaderSession = nullptr;
    inline static WorldSession* MemberSession = nullptr;
    inline static std::vector<DifficultyPacket> LeaderDungeonPackets;
    inline static std::vector<DifficultyPacket> LeaderRaidPackets;
    inline static std::vector<GroupListDifficulties> LeaderGroupLists;
    inline static std::vector<DifficultyPacket> MemberDungeonPackets;
    inline static std::vector<DifficultyPacket> MemberRaidPackets;
    inline static std::vector<GroupListDifficulties> MemberGroupLists;

private:
    static void RecordPacket(WorldPacket const& packet,
        std::vector<DifficultyPacket>& dungeonPackets,
        std::vector<DifficultyPacket>& raidPackets,
        std::vector<GroupListDifficulties>& groupLists)
    {
        if (packet.GetOpcode() == MSG_SET_DUNGEON_DIFFICULTY && packet.size() >= 12)
        {
            DifficultyPacket entry;
            entry.Difficulty = packet.read<uint32>(0);
            entry.SetLocal = packet.read<uint32>(4);
            entry.SetParty = packet.read<uint32>(8);
            dungeonPackets.push_back(entry);
        }
        else if (packet.GetOpcode() == MSG_SET_RAID_DIFFICULTY && packet.size() >= 12)
        {
            DifficultyPacket entry;
            entry.Difficulty = packet.read<uint32>(0);
            entry.SetLocal = packet.read<uint32>(4);
            entry.SetParty = packet.read<uint32>(8);
            raidPackets.push_back(entry);
        }
        else if (packet.GetOpcode() == SMSG_GROUP_LIST && packet.size() >= 3)
        {
            GroupListDifficulties entry;
            entry.DungeonDifficulty = packet.read<uint8>(packet.size() - 3);
            entry.RaidDifficulty = packet.read<uint8>(packet.size() - 2);
            entry.RaidHeroic = packet.read<uint8>(packet.size() - 1);
            groupLists.push_back(entry);
        }
    }
};

class LoadingTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    [[nodiscard]] bool isBeingLoaded() const override { return _loading; }
    void SetLoadingForTest(bool loading) { _loading = loading; }
    void SetLoginInstanceIdForTest(uint32 instanceId) { SetLocationInstanceId(instanceId); }

private:
    bool _loading = false;
};

class DifficultyTestGroup : public Group
{
public:
    DifficultyTestGroup() = default;

    DifficultyTestGroup(GroupType groupType, ObjectGuid::LowType guidLow, Player* leader,
        Difficulty dungeonDiff, Difficulty raidDiff)
    {
        m_groupType = groupType;
        m_guid = ObjectGuid::Create<HighGuid::Group>(guidLow);
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
        m_dungeonDifficulty = dungeonDiff;
        m_raidDifficulty = raidDiff;
        if (isRaidGroup())
            _initRaidSubGroupsCounter();
    }

    ~DifficultyTestGroup()
    {
        bool const isBgOrBf = m_bgGroup || m_bfGroup;
        m_bgGroup = nullptr;
        m_bfGroup = nullptr;

        while (GroupReference* ref = GetFirstMember())
            if (Player* player = ref->GetSource())
            {
                if (isBgOrBf)
                    player->RemoveFromBattlegroundOrBattlefieldRaid();
                else
                    player->SetGroup(nullptr);
            }
    }

    void MarkBattleground()
    {
        m_bgGroup = reinterpret_cast<Battleground*>(0x1);
    }

    void MarkBattlefield()
    {
        m_bfGroup = reinterpret_cast<Battlefield*>(0x1);
    }

    void AddExistingMember(Player* player)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = 0;
        slot.flags = 0;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
        SubGroupCounterIncrease(0);
        player->SetGroup(this, 0);
    }

    void AddExistingBattlegroundMember(Player* player)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = 0;
        slot.flags = 0;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
        SubGroupCounterIncrease(0);
        player->SetBattlegroundOrBattlefieldRaid(this, 0);
    }
};

class ScopedMapSwitch
{
public:
    ScopedMapSwitch(TestPlayer* player, Map* map, Map* restore) : _player(player), _restore(restore)
    {
        Switch(_player, map);
    }

    ~ScopedMapSwitch()
    {
        Switch(_player, _restore);
    }

private:
    static void Switch(TestPlayer* player, Map* map)
    {
        if (player->IsInWorld())
            player->RemoveFromWorld();

        player->ResetMap();
        player->SetMap(map);
        player->AddToWorld();
    }

    TestPlayer* _player;
    Map* _restore;
};

class GroupDifficultyTest : public IntegrationTestFixture
{
protected:
    static void DrainCharacterOps()
    {
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterOps();
        GameTime::UpdateGameTimers();

        Leader = CreateTestPlayer(97101, "GrpDiffLeader");
        Member = CreateTestPlayer(97102, "GrpDiffMember");
        Member->SetSocialForTest(&_memberSocial);
        ObjectAccessor::AddObject<Player>(Leader);
        ObjectAccessor::AddObject<Player>(Member);

        GroupDifficultyCapture::Start(Leader->GetSession(), Member->GetSession());
    }

    void TearDown() override
    {
        GroupDifficultyCapture::LeaderSession = nullptr;
        GroupDifficultyCapture::MemberSession = nullptr;
        GroupDifficultyCapture::Clear();

        for (LoadingTestPlayer* player : _extraPlayers)
            if (player->IsInWorld())
                player->RemoveFromWorld();
        _extraPlayers.clear();

        for (auto const& [guid, mapId, diff] : CreatedBinds)
            sInstanceSaveMgr->PlayerUnbindInstance(guid, mapId, diff, false);
        CreatedBinds.clear();

        for (uint32 key : _addedMapDiffKeys)
            sMapDifficultyMap.erase(key);
        _addedMapDiffKeys.clear();

        if (_replacedUtgarde)
            sMapStore.SetEntry(MAP_UTGARDE_KEEP, _savedUtgarde.has_value() ? new MapEntry(*_savedUtgarde) : nullptr);

        Member->SetSocialForTest(nullptr);
        ObjectAccessor::RemoveObject<Player>(Leader);
        ObjectAccessor::RemoveObject<Player>(Member);
        DrainCharacterOps();
        IntegrationTestFixture::TearDown();
    }

    LoadingTestPlayer* CreateLoadingPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new LoadingTestPlayer(session);
        player->ForceInitValues(guidLow);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();
        _extraPlayers.push_back(player);
        return player;
    }

    void SetupUtgardeMap()
    {
        if (MapEntry const* existing = sMapStore.LookupEntry(MAP_UTGARDE_KEEP))
            _savedUtgarde = *existing;

        auto* entry = new MapEntry{};
        entry->MapID = MAP_UTGARDE_KEEP;
        entry->map_type = MAP_INSTANCE;
        entry->entrance_map = -1;
        sMapStore.SetEntry(MAP_UTGARDE_KEEP, entry);
        _replacedUtgarde = true;

        for (Difficulty diff : { DUNGEON_DIFFICULTY_NORMAL, DUNGEON_DIFFICULTY_HEROIC })
        {
            uint32 const key = MAKE_PAIR32(MAP_UTGARDE_KEEP, diff);
            if (!sMapDifficultyMap.contains(key))
            {
                sMapDifficultyMap[key] = MapDifficulty(diff == DUNGEON_DIFFICULTY_HEROIC ? DAY : 0, 5, false);
                _addedMapDiffKeys.push_back(key);
            }
        }
    }

    static void SendSetDungeonDifficulty(TestPlayer* player, uint32 mode)
    {
        WorldPacket raw(MSG_SET_DUNGEON_DIFFICULTY, 4);
        raw << mode;
        WorldPackets::Instance::SetDungeonDifficultyClient pkt(std::move(raw));
        pkt.Read();
        player->GetSession()->HandleSetDungeonDifficultyOpcode(pkt);
    }

    static void SendSetRaidDifficulty(TestPlayer* player, uint32 mode)
    {
        WorldPacket raw(MSG_SET_RAID_DIFFICULTY, 4);
        raw << mode;
        WorldPackets::Instance::SetRaidDifficultyClient pkt(std::move(raw));
        pkt.Read();
        player->GetSession()->HandleSetRaidDifficultyOpcode(pkt);
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Member = nullptr;
    std::vector<std::tuple<ObjectGuid, uint32, Difficulty>> CreatedBinds;

private:
    PlayerSocial _memberSocial;
    bool _replacedUtgarde = false;
    std::optional<MapEntry> _savedUtgarde;
    std::vector<uint32> _addedMapDiffKeys;
    std::vector<LoadingTestPlayer*> _extraPlayers;
};
}

TEST_F(GroupDifficultyTest, JoiningGroupKeepsOwnDifficultyAndSendsOnlyGroupList)
{
    Leader->SetDungeonDifficulty(DUNGEON_DIFFICULTY_HEROIC);
    Leader->SetRaidDifficulty(RAID_DIFFICULTY_25MAN_HEROIC);
    Member->SetDungeonDifficulty(DUNGEON_DIFFICULTY_NORMAL);
    Member->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);

    {
        DifficultyTestGroup group(
            GROUPTYPE_NORMAL, 97150, Leader, DUNGEON_DIFFICULTY_HEROIC, RAID_DIFFICULTY_25MAN_HEROIC);
        group.AddExistingMember(Leader);

        GroupDifficultyCapture::Clear();
        ASSERT_TRUE(group.AddMember(Member));

        EXPECT_EQ(Member->GetDungeonDifficulty(), DUNGEON_DIFFICULTY_HEROIC);
        EXPECT_EQ(Member->GetRaidDifficulty(), RAID_DIFFICULTY_25MAN_HEROIC);
        EXPECT_EQ(Member->GetDifficulty(false), DUNGEON_DIFFICULTY_HEROIC);
        EXPECT_EQ(Member->GetDifficulty(true), RAID_DIFFICULTY_25MAN_HEROIC);

        EXPECT_TRUE(GroupDifficultyCapture::MemberDungeonPackets.empty());
        EXPECT_TRUE(GroupDifficultyCapture::MemberRaidPackets.empty());
        ASSERT_EQ(GroupDifficultyCapture::MemberGroupLists.size(), 1u);
        EXPECT_EQ(GroupDifficultyCapture::MemberGroupLists[0].DungeonDifficulty, uint8(DUNGEON_DIFFICULTY_HEROIC));
        EXPECT_EQ(GroupDifficultyCapture::MemberGroupLists[0].RaidDifficulty, uint8(RAID_DIFFICULTY_25MAN_HEROIC));
        EXPECT_EQ(GroupDifficultyCapture::MemberGroupLists[0].RaidHeroic, 1u);
    }

    EXPECT_EQ(Member->GetDungeonDifficulty(), DUNGEON_DIFFICULTY_NORMAL);
    EXPECT_EQ(Member->GetRaidDifficulty(), RAID_DIFFICULTY_10MAN_NORMAL);
}

TEST_F(GroupDifficultyTest, LeaderDifficultyChangeUpdatesGroupListWithoutOverwritingMember)
{
    Leader->SetDungeonDifficulty(DUNGEON_DIFFICULTY_NORMAL);
    Leader->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);
    Member->SetDungeonDifficulty(DUNGEON_DIFFICULTY_NORMAL);
    Member->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);

    {
        DifficultyTestGroup group(
            GROUPTYPE_RAID, 97151, Leader, DUNGEON_DIFFICULTY_NORMAL, RAID_DIFFICULTY_10MAN_NORMAL);
        group.AddExistingMember(Leader);
        group.AddExistingMember(Member);

        GroupDifficultyCapture::Clear();
        SendSetDungeonDifficulty(Leader, DUNGEON_DIFFICULTY_HEROIC);

        EXPECT_EQ(group.GetDungeonDifficulty(), DUNGEON_DIFFICULTY_HEROIC);
        EXPECT_EQ(Leader->GetDungeonDifficulty(), DUNGEON_DIFFICULTY_HEROIC);
        EXPECT_EQ(Member->GetDungeonDifficulty(), DUNGEON_DIFFICULTY_HEROIC);
        EXPECT_EQ(Member->GetDifficulty(false), DUNGEON_DIFFICULTY_HEROIC);
        EXPECT_TRUE(GroupDifficultyCapture::LeaderDungeonPackets.empty());
        EXPECT_TRUE(GroupDifficultyCapture::MemberDungeonPackets.empty());
        ASSERT_EQ(GroupDifficultyCapture::MemberGroupLists.size(), 1u);
        EXPECT_EQ(GroupDifficultyCapture::MemberGroupLists[0].DungeonDifficulty, uint8(DUNGEON_DIFFICULTY_HEROIC));

        GroupDifficultyCapture::Clear();
        SendSetRaidDifficulty(Leader, RAID_DIFFICULTY_25MAN_HEROIC);

        EXPECT_EQ(group.GetRaidDifficulty(), RAID_DIFFICULTY_25MAN_HEROIC);
        EXPECT_EQ(Leader->GetRaidDifficulty(), RAID_DIFFICULTY_25MAN_HEROIC);
        EXPECT_EQ(Member->GetRaidDifficulty(), RAID_DIFFICULTY_25MAN_HEROIC);
        EXPECT_EQ(Member->GetDifficulty(true), RAID_DIFFICULTY_25MAN_HEROIC);
        EXPECT_TRUE(GroupDifficultyCapture::LeaderRaidPackets.empty());
        EXPECT_TRUE(GroupDifficultyCapture::MemberRaidPackets.empty());
        ASSERT_EQ(GroupDifficultyCapture::MemberGroupLists.size(), 1u);
        EXPECT_EQ(GroupDifficultyCapture::MemberGroupLists[0].RaidDifficulty, uint8(RAID_DIFFICULTY_25MAN_HEROIC));
        EXPECT_EQ(GroupDifficultyCapture::MemberGroupLists[0].RaidHeroic, 1u);
    }

    EXPECT_EQ(Leader->GetDungeonDifficulty(), DUNGEON_DIFFICULTY_HEROIC);
    EXPECT_EQ(Leader->GetRaidDifficulty(), RAID_DIFFICULTY_25MAN_HEROIC);
    EXPECT_EQ(Member->GetDungeonDifficulty(), DUNGEON_DIFFICULTY_NORMAL);
    EXPECT_EQ(Member->GetRaidDifficulty(), RAID_DIFFICULTY_10MAN_NORMAL);
}

TEST_F(GroupDifficultyTest, EnteringInstanceUsesGroupDifficultyAndIgnoresBattlegroundRaid)
{
    SetupUtgardeMap();

    time_t const now = GameTime::GetGameTime().count();
    sInstanceSaveMgr->SetResetTimeFor(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, now + DAY);
    sInstanceSaveMgr->SetExtendedResetTimeFor(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, now + 2 * DAY);

    MapInstanced instancedMap(MAP_UTGARDE_KEEP);
    InstanceMap normalMap(MAP_UTGARDE_KEEP, 97201, DUNGEON_DIFFICULTY_NORMAL, &instancedMap);
    InstanceMap heroicMap(MAP_UTGARDE_KEEP, 97202, DUNGEON_DIFFICULTY_HEROIC, &instancedMap);
    instancedMap.GetInstancedMaps()[97201] = &normalMap;
    instancedMap.GetInstancedMaps()[97202] = &heroicMap;

    InstanceSave* normalSave =
        sInstanceSaveMgr->AddInstanceSave(MAP_UTGARDE_KEEP, 97201, DUNGEON_DIFFICULTY_NORMAL, true);
    InstanceSave* heroicSave =
        sInstanceSaveMgr->AddInstanceSave(MAP_UTGARDE_KEEP, 97202, DUNGEON_DIFFICULTY_HEROIC, true);
    ASSERT_NE(normalSave, nullptr);
    ASSERT_NE(heroicSave, nullptr);

    sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(Leader->GetGUID());
    sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(Member->GetGUID());
    ASSERT_NE(sInstanceSaveMgr->PlayerBindToInstance(Leader->GetGUID(), normalSave, false), nullptr);
    ASSERT_NE(sInstanceSaveMgr->PlayerBindToInstance(Leader->GetGUID(), heroicSave, false), nullptr);
    CreatedBinds.emplace_back(Leader->GetGUID(), MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_NORMAL);
    CreatedBinds.emplace_back(Leader->GetGUID(), MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC);

    Member->SetDungeonDifficulty(DUNGEON_DIFFICULTY_NORMAL);
    Member->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);

    {
        DifficultyTestGroup group(
            GROUPTYPE_NORMAL, 97152, Leader, DUNGEON_DIFFICULTY_HEROIC, RAID_DIFFICULTY_25MAN_NORMAL);
        group.AddExistingMember(Leader);
        group.AddExistingMember(Member);

        Map* entered = instancedMap.CreateInstanceForPlayer(MAP_UTGARDE_KEEP, Member);
        ASSERT_EQ(entered, &heroicMap);
        EXPECT_EQ(entered->GetDifficulty(), DUNGEON_DIFFICULTY_HEROIC);
    }

    Member->SetDungeonDifficulty(DUNGEON_DIFFICULTY_HEROIC);
    Member->SetRaidDifficulty(RAID_DIFFICULTY_25MAN_HEROIC);

    {
        DifficultyTestGroup bgRaid(
            GROUPTYPE_BGRAID, 97153, Leader, DUNGEON_DIFFICULTY_NORMAL, RAID_DIFFICULTY_10MAN_NORMAL);
        bgRaid.MarkBattleground();
        bgRaid.AddExistingMember(Leader);
        bgRaid.AddExistingMember(Member);

        EXPECT_EQ(Member->GetDifficulty(false), DUNGEON_DIFFICULTY_HEROIC);
        EXPECT_EQ(Member->GetDifficulty(true), RAID_DIFFICULTY_25MAN_HEROIC);
    }

    {
        DifficultyTestGroup bfRaid(
            GROUPTYPE_BGRAID, 97154, Leader, DUNGEON_DIFFICULTY_NORMAL, RAID_DIFFICULTY_10MAN_NORMAL);
        bfRaid.MarkBattlefield();
        bfRaid.AddExistingMember(Leader);
        bfRaid.AddExistingMember(Member);

        EXPECT_EQ(Member->GetDifficulty(false), DUNGEON_DIFFICULTY_HEROIC);
        EXPECT_EQ(Member->GetDifficulty(true), RAID_DIFFICULTY_25MAN_HEROIC);
    }

    instancedMap.GetInstancedMaps().clear();
}

TEST_F(GroupDifficultyTest, SoloLoginInsideInstanceKeepsSavedInstanceDifficulty)
{
    SetupUtgardeMap();

    time_t const now = GameTime::GetGameTime().count();
    sInstanceSaveMgr->SetResetTimeFor(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, now + DAY);
    sInstanceSaveMgr->SetExtendedResetTimeFor(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, now + 2 * DAY);

    MapInstanced instancedMap(MAP_UTGARDE_KEEP);
    InstanceMap normalMap(MAP_UTGARDE_KEEP, 97203, DUNGEON_DIFFICULTY_NORMAL, &instancedMap);
    InstanceMap heroicMap(MAP_UTGARDE_KEEP, 97204, DUNGEON_DIFFICULTY_HEROIC, &instancedMap);
    instancedMap.GetInstancedMaps()[97203] = &normalMap;
    instancedMap.GetInstancedMaps()[97204] = &heroicMap;

    InstanceSave* normalSave =
        sInstanceSaveMgr->AddInstanceSave(MAP_UTGARDE_KEEP, 97203, DUNGEON_DIFFICULTY_NORMAL, true);
    InstanceSave* heroicSave =
        sInstanceSaveMgr->AddInstanceSave(MAP_UTGARDE_KEEP, 97204, DUNGEON_DIFFICULTY_HEROIC, true);
    ASSERT_NE(normalSave, nullptr);
    ASSERT_NE(heroicSave, nullptr);

    LoadingTestPlayer* solo = CreateLoadingPlayer(97103, "GrpDiffSolo");
    sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(solo->GetGUID());
    ASSERT_NE(sInstanceSaveMgr->PlayerBindToInstance(solo->GetGUID(), normalSave, false), nullptr);
    ASSERT_NE(sInstanceSaveMgr->PlayerBindToInstance(solo->GetGUID(), heroicSave, false), nullptr);
    CreatedBinds.emplace_back(solo->GetGUID(), MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_NORMAL);
    CreatedBinds.emplace_back(solo->GetGUID(), MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC);

    solo->SetDungeonDifficulty(DUNGEON_DIFFICULTY_NORMAL);
    solo->SetLoadingForTest(true);
    solo->SetLoginInstanceIdForTest(97204);

    Map* entered = instancedMap.CreateInstanceForPlayer(MAP_UTGARDE_KEEP, solo);
    ASSERT_EQ(entered, &heroicMap);
    EXPECT_EQ(entered->GetDifficulty(), DUNGEON_DIFFICULTY_HEROIC);

    instancedMap.GetInstancedMaps().clear();
}

TEST_F(GroupDifficultyTest, RejectedGroupDifficultyChangeKeepsLeaderLocalDifficulty)
{
    Leader->SetDungeonDifficulty(DUNGEON_DIFFICULTY_HEROIC);
    Leader->SetRaidDifficulty(RAID_DIFFICULTY_25MAN_HEROIC);

    DifficultyTestGroup lfgGroup(
        GROUPTYPE_LFG, 97155, Leader, DUNGEON_DIFFICULTY_NORMAL, RAID_DIFFICULTY_10MAN_NORMAL);
    lfgGroup.AddExistingMember(Leader);
    lfgGroup.AddExistingMember(Member);

    GroupDifficultyCapture::Clear();
    SendSetDungeonDifficulty(Leader, DUNGEON_DIFFICULTY_HEROIC);

    ASSERT_EQ(GroupDifficultyCapture::LeaderDungeonPackets.size(), 2u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderDungeonPackets[0].Difficulty, uint32(DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(GroupDifficultyCapture::LeaderDungeonPackets[0].SetLocal, 1u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderDungeonPackets[0].SetParty, 0u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderDungeonPackets[1].Difficulty, uint32(DUNGEON_DIFFICULTY_NORMAL));
    EXPECT_EQ(GroupDifficultyCapture::LeaderDungeonPackets[1].SetLocal, 0u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderDungeonPackets[1].SetParty, 1u);

    GroupDifficultyCapture::Clear();
    SendSetDungeonDifficulty(Leader, DUNGEON_DIFFICULTY_NORMAL);

    ASSERT_EQ(GroupDifficultyCapture::LeaderDungeonPackets.size(), 1u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderDungeonPackets[0].Difficulty, uint32(DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(GroupDifficultyCapture::LeaderDungeonPackets[0].SetLocal, 1u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderDungeonPackets[0].SetParty, 0u);

    GroupDifficultyCapture::Clear();
    SendSetRaidDifficulty(Leader, RAID_DIFFICULTY_25MAN_HEROIC);

    ASSERT_EQ(GroupDifficultyCapture::LeaderRaidPackets.size(), 2u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderRaidPackets[0].Difficulty, uint32(RAID_DIFFICULTY_25MAN_HEROIC));
    EXPECT_EQ(GroupDifficultyCapture::LeaderRaidPackets[0].SetLocal, 1u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderRaidPackets[0].SetParty, 0u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderRaidPackets[1].Difficulty, uint32(RAID_DIFFICULTY_10MAN_NORMAL));
    EXPECT_EQ(GroupDifficultyCapture::LeaderRaidPackets[1].SetLocal, 0u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderRaidPackets[1].SetParty, 1u);

    GroupDifficultyCapture::Clear();
    SendSetRaidDifficulty(Leader, RAID_DIFFICULTY_10MAN_NORMAL);

    ASSERT_EQ(GroupDifficultyCapture::LeaderRaidPackets.size(), 1u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderRaidPackets[0].Difficulty, uint32(RAID_DIFFICULTY_25MAN_HEROIC));
    EXPECT_EQ(GroupDifficultyCapture::LeaderRaidPackets[0].SetLocal, 1u);
    EXPECT_EQ(GroupDifficultyCapture::LeaderRaidPackets[0].SetParty, 0u);
}

TEST_F(GroupDifficultyTest, BattlegroundRaidUsesOriginalGroupDifficulty)
{
    Member->SetDungeonDifficulty(DUNGEON_DIFFICULTY_NORMAL);
    Member->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);

    {
        DifficultyTestGroup originalGroup(
            GROUPTYPE_RAID, 97156, Leader, DUNGEON_DIFFICULTY_HEROIC, RAID_DIFFICULTY_25MAN_HEROIC);
        originalGroup.AddExistingMember(Leader);
        originalGroup.AddExistingMember(Member);

        {
            DifficultyTestGroup bgRaid(
                GROUPTYPE_BGRAID, 97157, Member, DUNGEON_DIFFICULTY_NORMAL, RAID_DIFFICULTY_10MAN_NORMAL);
            bgRaid.MarkBattleground();
            bgRaid.AddExistingBattlegroundMember(Member);

            EXPECT_EQ(Member->GetDifficulty(false), DUNGEON_DIFFICULTY_HEROIC);
            EXPECT_EQ(Member->GetDifficulty(true), RAID_DIFFICULTY_25MAN_HEROIC);
            EXPECT_EQ(Member->GetDungeonDifficulty(), DUNGEON_DIFFICULTY_HEROIC);
            EXPECT_EQ(Member->GetRaidDifficulty(), RAID_DIFFICULTY_25MAN_HEROIC);

            GroupDifficultyCapture::Clear();
            SendSetDungeonDifficulty(Member, DUNGEON_DIFFICULTY_HEROIC);
            SendSetRaidDifficulty(Member, RAID_DIFFICULTY_25MAN_HEROIC);

            ASSERT_EQ(GroupDifficultyCapture::MemberDungeonPackets.size(), 1u);
            EXPECT_EQ(GroupDifficultyCapture::MemberDungeonPackets[0].Difficulty, uint32(DUNGEON_DIFFICULTY_NORMAL));
            EXPECT_EQ(GroupDifficultyCapture::MemberDungeonPackets[0].SetLocal, 1u);
            EXPECT_EQ(GroupDifficultyCapture::MemberDungeonPackets[0].SetParty, 0u);
            ASSERT_EQ(GroupDifficultyCapture::MemberRaidPackets.size(), 1u);
            EXPECT_EQ(GroupDifficultyCapture::MemberRaidPackets[0].Difficulty, uint32(RAID_DIFFICULTY_10MAN_NORMAL));
            EXPECT_EQ(GroupDifficultyCapture::MemberRaidPackets[0].SetLocal, 1u);
            EXPECT_EQ(GroupDifficultyCapture::MemberRaidPackets[0].SetParty, 0u);

            GroupDifficultyCapture::Clear();
            SendSetRaidDifficulty(Member, RAID_DIFFICULTY_25MAN_NORMAL);
            ASSERT_EQ(GroupDifficultyCapture::MemberRaidPackets.size(), 1u);
            EXPECT_EQ(GroupDifficultyCapture::MemberRaidPackets[0].Difficulty, uint32(RAID_DIFFICULTY_10MAN_NORMAL));
            EXPECT_EQ(GroupDifficultyCapture::MemberRaidPackets[0].SetLocal, 1u);
            EXPECT_EQ(GroupDifficultyCapture::MemberRaidPackets[0].SetParty, 0u);

            Member->SetStoredRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);
            GroupDifficultyCapture::Clear();
            Member->SendInitialPacketsAfterAddToMap();

            ASSERT_EQ(GroupDifficultyCapture::MemberRaidPackets.size(), 1u);
            EXPECT_EQ(GroupDifficultyCapture::MemberRaidPackets[0].Difficulty, uint32(RAID_DIFFICULTY_25MAN_HEROIC));
            EXPECT_EQ(GroupDifficultyCapture::MemberRaidPackets[0].SetLocal, 0u);
            EXPECT_EQ(GroupDifficultyCapture::MemberRaidPackets[0].SetParty, 1u);
        }

        {
            DifficultyTestGroup bfRaid(
                GROUPTYPE_BGRAID, 97158, Member, DUNGEON_DIFFICULTY_NORMAL, RAID_DIFFICULTY_10MAN_NORMAL);
            bfRaid.MarkBattlefield();
            bfRaid.AddExistingBattlegroundMember(Member);

            EXPECT_EQ(Member->GetDifficulty(false), DUNGEON_DIFFICULTY_HEROIC);
            EXPECT_EQ(Member->GetDifficulty(true), RAID_DIFFICULTY_25MAN_HEROIC);
        }
    }

    EXPECT_EQ(Member->GetDungeonDifficulty(), DUNGEON_DIFFICULTY_NORMAL);
    EXPECT_EQ(Member->GetRaidDifficulty(), RAID_DIFFICULTY_10MAN_NORMAL);
}

TEST_F(GroupDifficultyTest, ReformingNormalGroupInHeroicDungeonCancelsHomebind)
{
    SetupUtgardeMap();

    time_t const now = GameTime::GetGameTime().count();
    sInstanceSaveMgr->SetResetTimeFor(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, now + DAY);
    sInstanceSaveMgr->SetExtendedResetTimeFor(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, now + 2 * DAY);

    MapInstanced instancedMap(MAP_UTGARDE_KEEP);
    InstanceMap heroicMap(MAP_UTGARDE_KEEP, 97205, DUNGEON_DIFFICULTY_HEROIC, &instancedMap);

    InstanceSave* heroicSave =
        sInstanceSaveMgr->AddInstanceSave(MAP_UTGARDE_KEEP, 97205, DUNGEON_DIFFICULTY_HEROIC, true);
    ASSERT_NE(heroicSave, nullptr);

    sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(Leader->GetGUID());
    sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(Member->GetGUID());
    ASSERT_NE(sInstanceSaveMgr->PlayerBindToInstance(Leader->GetGUID(), heroicSave, true), nullptr);
    ASSERT_NE(sInstanceSaveMgr->PlayerBindToInstance(Member->GetGUID(), heroicSave, true), nullptr);
    CreatedBinds.emplace_back(Leader->GetGUID(), MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC);
    CreatedBinds.emplace_back(Member->GetGUID(), MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC);

    Leader->SetDungeonDifficulty(DUNGEON_DIFFICULTY_HEROIC);
    Member->SetDungeonDifficulty(DUNGEON_DIFFICULTY_NORMAL);

    auto* oldGroup = new Group();
    ASSERT_TRUE(oldGroup->Create(Leader));
    ASSERT_TRUE(oldGroup->AddMember(Member));

    ScopedMapSwitch leaderInHeroic(Leader, &heroicMap, GetTestMap());
    ScopedMapSwitch memberInHeroic(Member, &heroicMap, GetTestMap());

    oldGroup->RemoveMember(Leader->GetGUID());
    EXPECT_FALSE(Leader->m_InstanceValid);
    EXPECT_FALSE(Member->m_InstanceValid);

    DifficultyTestGroup newGroup;
    ASSERT_TRUE(newGroup.Create(Member));
    ASSERT_TRUE(newGroup.AddMember(Leader));

    EXPECT_EQ(newGroup.GetDungeonDifficulty(), DUNGEON_DIFFICULTY_NORMAL);
    EXPECT_TRUE(Member->m_InstanceValid);
    EXPECT_TRUE(Leader->m_InstanceValid);
}
