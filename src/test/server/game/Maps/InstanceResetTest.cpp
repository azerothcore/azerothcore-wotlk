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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them.
#include "AreaDefines.h"
#include "Common.h"
#include "DatabaseEnv.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceSaveMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "PlayerDefines.h"
#include "PlayerMovementMgr.h"
#include "Position.h"
#include "ScriptDefines/ServerScript.h"
#include "SQLOperation.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <ctime>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace
{
struct ResetFailedRecord
{
    uint32 Reason = 0;
    uint32 MapId = 0;
};

class InstanceResetPacketCapture : public ServerScript
{
public:
    InstanceResetPacketCapture() : ServerScript("InstanceResetPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        if (packet.GetOpcode() == SMSG_INSTANCE_RESET)
        {
            WorldPacket copy(packet);
            uint32 mapId = 0;
            copy >> mapId;
            SuccessMaps[session].push_back(mapId);
        }
        else if (packet.GetOpcode() == SMSG_INSTANCE_RESET_FAILED)
        {
            WorldPacket copy(packet);
            uint32 reason = 0;
            uint32 mapId = 0;
            copy >> reason >> mapId;
            FailedRecords[session].push_back({ reason, mapId });
        }
    }

    static void Start()
    {
        if (!Instance)
            Instance = new InstanceResetPacketCapture();

        Clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
        Clear();
    }

    static void Clear()
    {
        SuccessMaps.clear();
        FailedRecords.clear();
    }

    inline static InstanceResetPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::map<WorldSession*, std::vector<uint32>> SuccessMaps;
    inline static std::map<WorldSession*, std::vector<ResetFailedRecord>> FailedRecords;
};

class TestResetGroup : public Group
{
public:
    TestResetGroup(ObjectGuid::LowType guidLow, Player* leader, GroupType groupType = GROUPTYPE_NORMAL)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(guidLow);
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
        m_groupType = groupType;
        AddOnlineMember(leader);
    }

    explicit TestResetGroup(ObjectGuid::LowType guidLow, GroupType groupType)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(guidLow);
        m_groupType = groupType;
    }

    ~TestResetGroup()
    {
        for (Player* member : _bgMembers)
            if (member->GetGroup() == this)
                member->RemoveFromBattlegroundOrBattlefieldRaid();

        for (Player* member : _members)
        {
            if (member->GetOriginalGroup() == this)
                member->SetOriginalGroup(nullptr);

            if (member->GetGroup() == this)
                member->SetGroup(nullptr);
        }
    }

    void AddOnlineMember(Player* player)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = 0;
        slot.flags = 0;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
        player->SetGroup(this, 0);
        _members.push_back(player);
    }

    void AddOfflineMember(ObjectGuid guid, std::string const& name)
    {
        MemberSlot slot;
        slot.guid = guid;
        slot.name = name;
        slot.group = 0;
        slot.flags = 0;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
    }

    void RemoveMemberSlot(ObjectGuid guid)
    {
        m_memberSlots.remove_if([guid](MemberSlot const& slot) { return slot.guid == guid; });
    }

    void AttachAsBgRaid(Player* player)
    {
        player->SetBattlegroundOrBattlefieldRaid(this, 0);
        _bgMembers.push_back(player);
    }

private:
    std::vector<Player*> _members;
    std::vector<Player*> _bgMembers;
};

void DrainCharacterOps()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class InstanceResetTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterOps();

        EnsureMapEntry(MAP_EASTERN_KINGDOMS, MAP_COMMON);
        EnsureMapEntry(MAP_STORMWIND_STOCKADE, MAP_INSTANCE);
        EnsureMapEntry(MAP_DEADMINES, MAP_INSTANCE);
        EnsureMapEntry(MAP_UTGARDE_KEEP, MAP_INSTANCE);
        EnsureMapEntry(MAP_NAXXRAMAS, MAP_RAID);

        EnsureMapDifficulty(MAP_STORMWIND_STOCKADE, DUNGEON_DIFFICULTY_NORMAL, 0, 5);
        EnsureMapDifficulty(MAP_DEADMINES, DUNGEON_DIFFICULTY_NORMAL, 0, 5);
        EnsureMapDifficulty(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_NORMAL, 0, 5);
        EnsureMapDifficulty(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, DAY, 5);
        EnsureMapDifficulty(MAP_NAXXRAMAS, RAID_DIFFICULTY_10MAN_NORMAL, 7 * DAY, 10);

        time_t const now = GameTime::GetGameTime().count();
        sInstanceSaveMgr->SetResetTimeFor(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, now + DAY);
        sInstanceSaveMgr->SetResetTimeFor(MAP_NAXXRAMAS, RAID_DIFFICULTY_10MAN_NORMAL, now + 7 * DAY);

        InstanceResetPacketCapture::Start();
    }

    void TearDown() override
    {
        InstanceResetPacketCapture::Stop();

        for (auto const& [guid, mapId, diff] : _createdBinds)
            sInstanceSaveMgr->PlayerUnbindInstance(guid, mapId, diff, false);
        _createdBinds.clear();

        for (TestPlayer* player : _registeredPlayers)
            ObjectAccessor::RemoveObject<Player>(player);
        _registeredPlayers.clear();

        for (uint32 key : _addedMapDiffKeys)
            sMapDifficultyMap.erase(key);
        _addedMapDiffKeys.clear();

        for (auto const& [mapId, saved] : _savedMapEntries)
            sMapStore.SetEntry(mapId, saved.has_value() ? new MapEntry(*saved) : nullptr);
        _savedMapEntries.clear();

        DrainCharacterOps();
        IntegrationTestFixture::TearDown();
    }

    void EnsureMapEntry(uint32 mapId, uint32 mapType)
    {
        if (!_savedMapEntries.contains(mapId))
        {
            MapEntry const* existing = sMapStore.LookupEntry(mapId);
            _savedMapEntries[mapId] = existing ? std::optional<MapEntry>(*existing) : std::nullopt;
        }

        auto* entry = new MapEntry{};
        entry->MapID = mapId;
        entry->map_type = mapType;
        entry->entrance_map = -1;
        sMapStore.SetEntry(mapId, entry);
    }

    void EnsureMapDifficulty(uint32 mapId, Difficulty diff, uint32 resetTime, uint32 maxPlayers)
    {
        uint32 const key = MAKE_PAIR32(mapId, diff);
        if (!sMapDifficultyMap.contains(key))
        {
            sMapDifficultyMap[key] = MapDifficulty(resetTime, maxPlayers, false);
            _addedMapDiffKeys.push_back(key);
        }
    }

    TestPlayer* CreateOnlinePlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        ObjectAccessor::AddObject<Player>(player);
        sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(player->GetGUID());
        _registeredPlayers.push_back(player);
        return player;
    }

    InstanceSave* CreateAndBindSave(uint32 mapId, uint32 instanceId, Difficulty diff,
        std::vector<Player*> const& players)
    {
        InstanceSave* save = sInstanceSaveMgr->AddInstanceSave(mapId, instanceId, diff, true);
        EXPECT_NE(save, nullptr);
        if (!save)
            return nullptr;

        for (Player* player : players)
        {
            sInstanceSaveMgr->PlayerBindToInstance(player->GetGUID(), save, false, player);
            _createdBinds.emplace_back(player->GetGUID(), mapId, diff);
        }

        return save;
    }

    void BindOfflineMember(ObjectGuid guid, InstanceSave* save)
    {
        sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(guid);
        sInstanceSaveMgr->PlayerBindToInstance(guid, save, false);
        _createdBinds.emplace_back(guid, save->GetMapId(), save->GetDifficulty());
    }

    static void StartFarTeleportTo(Player* player, uint32 destMapId)
    {
        if (player->IsInWorld())
            player->RemoveFromWorld();

        player->GetMovementMgr().GetTeleportDest() = WorldLocation(destMapId, 0.0f, 0.0f, 0.0f, 0.0f);
        player->GetMovementMgr().SetSemaphoreTeleportFar(GameTime::GetGameTime().count());
    }

    static void StartFarTeleportTo(Player* player, uint32 destMapId, uint32 destInstanceId)
    {
        if (player->IsInWorld())
            player->RemoveFromWorld();

        // Use an open-world delayed teleport to pin the destination copy without dungeon template setup.
        PlayerMovementMgr& moveMgr = player->GetMovementMgr();
        moveMgr.SetMustDelayTeleport(true);
        EXPECT_TRUE(moveMgr.TeleportTo(MAP_EASTERN_KINGDOMS, 0.0f, 0.0f, 0.0f, 0.0f, 0, nullptr, true,
            destInstanceId));
        moveMgr.SetMustDelayTeleport(false);
        moveMgr.SetHasDelayedTeleport(false);
        moveMgr.GetTeleportDest() = WorldLocation(destMapId, 0.0f, 0.0f, 0.0f, 0.0f);
    }

private:
    std::map<uint32, std::optional<MapEntry>> _savedMapEntries;
    std::vector<uint32> _addedMapDiffKeys;
    std::vector<TestPlayer*> _registeredPlayers;
    std::vector<std::tuple<ObjectGuid, uint32, Difficulty>> _createdBinds;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(InstanceResetTest, SoloResetAllOnHeroicResetsNormalOnlyDungeon)
{
    TestPlayer* player = CreateOnlinePlayer(97101, "SoloHeroic");
    player->SetDungeonDifficulty(DUNGEON_DIFFICULTY_HEROIC);

    ASSERT_NE(CreateAndBindSave(MAP_STORMWIND_STOCKADE, 97101, DUNGEON_DIFFICULTY_NORMAL, { player }), nullptr);
    ASSERT_NE(CreateAndBindSave(MAP_UTGARDE_KEEP, 97102, DUNGEON_DIFFICULTY_HEROIC, { player }), nullptr);
    ASSERT_NE(CreateAndBindSave(MAP_NAXXRAMAS, 97103, RAID_DIFFICULTY_10MAN_NORMAL, { player }), nullptr);

    Player::ResetInstances(player->GetGUID(), INSTANCE_RESET_ALL, false);

    EXPECT_EQ(sInstanceSaveMgr->PlayerGetBoundInstance(
        player->GetGUID(), MAP_STORMWIND_STOCKADE, DUNGEON_DIFFICULTY_NORMAL), nullptr);
    EXPECT_NE(sInstanceSaveMgr->PlayerGetBoundInstance(
        player->GetGUID(), MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC), nullptr);
    EXPECT_NE(sInstanceSaveMgr->PlayerGetBoundInstance(
        player->GetGUID(), MAP_NAXXRAMAS, RAID_DIFFICULTY_10MAN_NORMAL), nullptr);

    auto const& resets = InstanceResetPacketCapture::SuccessMaps[player->GetSession()];
    ASSERT_EQ(resets.size(), 1u);
    EXPECT_EQ(resets[0], uint32(MAP_STORMWIND_STOCKADE));
    EXPECT_TRUE(InstanceResetPacketCapture::FailedRecords[player->GetSession()].empty());
}

// cppcheck-suppress syntaxError
TEST_F(InstanceResetTest, GroupResetAllOnHeroicWorksForConvertedGroupBgAndExitingMember)
{
    TestPlayer* leader = CreateOnlinePlayer(97201, "LeaderHeroic");
    TestPlayer* bgMember = CreateOnlinePlayer(97202, "BgMember");
    TestPlayer* exitingMember = CreateOnlinePlayer(97203, "ExitingMember");
    leader->SetDungeonDifficulty(DUNGEON_DIFFICULTY_HEROIC);

    // Converted raid group with one member in a battleground and one mid-teleport out to the open world.
    TestResetGroup group(97201, leader, GROUPTYPE_RAID);
    group.AddOnlineMember(bgMember);
    group.AddOnlineMember(exitingMember);

    TestResetGroup bgGroup(97202, GROUPTYPE_BGRAID);
    bgGroup.AttachAsBgRaid(bgMember);

    StartFarTeleportTo(exitingMember, MAP_EASTERN_KINGDOMS);

    ASSERT_NE(CreateAndBindSave(MAP_STORMWIND_STOCKADE, 97201, DUNGEON_DIFFICULTY_NORMAL,
        { leader, bgMember, exitingMember }), nullptr);
    ASSERT_NE(CreateAndBindSave(MAP_UTGARDE_KEEP, 97202, DUNGEON_DIFFICULTY_HEROIC, { leader }), nullptr);
    ASSERT_NE(CreateAndBindSave(MAP_NAXXRAMAS, 97203, RAID_DIFFICULTY_10MAN_NORMAL, { leader }), nullptr);

    group.ResetInstances(INSTANCE_RESET_ALL, false, leader);

    EXPECT_EQ(sInstanceSaveMgr->PlayerGetBoundInstance(
        leader->GetGUID(), MAP_STORMWIND_STOCKADE, DUNGEON_DIFFICULTY_NORMAL), nullptr);
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetBoundInstance(
        bgMember->GetGUID(), MAP_STORMWIND_STOCKADE, DUNGEON_DIFFICULTY_NORMAL), nullptr);
    EXPECT_NE(sInstanceSaveMgr->PlayerGetBoundInstance(
        leader->GetGUID(), MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC), nullptr);
    EXPECT_NE(sInstanceSaveMgr->PlayerGetBoundInstance(
        leader->GetGUID(), MAP_NAXXRAMAS, RAID_DIFFICULTY_10MAN_NORMAL), nullptr);

    auto const& resets = InstanceResetPacketCapture::SuccessMaps[leader->GetSession()];
    ASSERT_EQ(resets.size(), 1u);
    EXPECT_EQ(resets[0], uint32(MAP_STORMWIND_STOCKADE));
    EXPECT_TRUE(InstanceResetPacketCapture::FailedRecords[leader->GetSession()].empty());
}

// cppcheck-suppress syntaxError
TEST_F(InstanceResetTest, GroupResetFailsOnlyForTheInstanceOfAnOfflineMember)
{
    TestPlayer* leader = CreateOnlinePlayer(97301, "LeaderOfflineTest");
    ObjectGuid const offlineGuid = ObjectGuid::Create<HighGuid::Player>(97302);

    TestResetGroup group(97301, leader);
    group.AddOfflineMember(offlineGuid, "OfflineMember");

    InstanceSave* stockade = CreateAndBindSave(MAP_STORMWIND_STOCKADE, 97301, DUNGEON_DIFFICULTY_NORMAL, { leader });
    ASSERT_NE(stockade, nullptr);
    BindOfflineMember(offlineGuid, stockade);
    ASSERT_NE(CreateAndBindSave(MAP_DEADMINES, 97302, DUNGEON_DIFFICULTY_NORMAL, { leader }), nullptr);
    ASSERT_NE(CreateAndBindSave(MAP_NAXXRAMAS, 97303, RAID_DIFFICULTY_10MAN_NORMAL, { leader }), nullptr);

    group.ResetInstances(INSTANCE_RESET_ALL, false, leader);

    EXPECT_NE(sInstanceSaveMgr->PlayerGetBoundInstance(
        leader->GetGUID(), MAP_STORMWIND_STOCKADE, DUNGEON_DIFFICULTY_NORMAL), nullptr);
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetBoundInstance(
        leader->GetGUID(), MAP_DEADMINES, DUNGEON_DIFFICULTY_NORMAL), nullptr);

    auto const& failed = InstanceResetPacketCapture::FailedRecords[leader->GetSession()];
    ASSERT_EQ(failed.size(), 1u);
    EXPECT_EQ(failed[0].Reason, uint32(INSTANCE_RESET_FAILED_OFFLINE));
    EXPECT_EQ(failed[0].MapId, uint32(MAP_STORMWIND_STOCKADE));

    auto const& resets = InstanceResetPacketCapture::SuccessMaps[leader->GetSession()];
    ASSERT_EQ(resets.size(), 1u);
    EXPECT_EQ(resets[0], uint32(MAP_DEADMINES));
}

// cppcheck-suppress syntaxError
TEST_F(InstanceResetTest, GroupResetFailsWhenMemberIsZoningIntoThatInstance)
{
    TestPlayer* leader = CreateOnlinePlayer(97401, "LeaderZoningTest");
    TestPlayer* zoningMember = CreateOnlinePlayer(97402, "ZoningMember");
    ObjectGuid const offlineGuid = ObjectGuid::Create<HighGuid::Player>(97403);

    TestResetGroup group(97401, leader);
    group.AddOnlineMember(zoningMember);
    group.AddOfflineMember(offlineGuid, "OfflineMember");

    InstanceSave* stockade = CreateAndBindSave(MAP_STORMWIND_STOCKADE, 97401, DUNGEON_DIFFICULTY_NORMAL,
        { leader, zoningMember });
    ASSERT_NE(stockade, nullptr);
    BindOfflineMember(offlineGuid, stockade);

    StartFarTeleportTo(zoningMember, MAP_STORMWIND_STOCKADE);

    // Offline member takes precedence over a zoning member.
    group.ResetInstances(INSTANCE_RESET_ALL, false, leader);
    auto const& offlineFirst = InstanceResetPacketCapture::FailedRecords[leader->GetSession()];
    ASSERT_EQ(offlineFirst.size(), 1u);
    EXPECT_EQ(offlineFirst[0].Reason, uint32(INSTANCE_RESET_FAILED_OFFLINE));
    EXPECT_EQ(offlineFirst[0].MapId, uint32(MAP_STORMWIND_STOCKADE));

    // Once only the zoning member remains, the zoning reason is reported and the bind stays intact.
    group.RemoveMemberSlot(offlineGuid);
    InstanceResetPacketCapture::Clear();
    group.ResetInstances(INSTANCE_RESET_ALL, false, leader);

    EXPECT_TRUE(InstanceResetPacketCapture::SuccessMaps[leader->GetSession()].empty());
    EXPECT_NE(sInstanceSaveMgr->PlayerGetBoundInstance(
        leader->GetGUID(), MAP_STORMWIND_STOCKADE, DUNGEON_DIFFICULTY_NORMAL), nullptr);

    auto const& zoningOnly = InstanceResetPacketCapture::FailedRecords[leader->GetSession()];
    ASSERT_EQ(zoningOnly.size(), 1u);
    EXPECT_EQ(zoningOnly[0].Reason, uint32(INSTANCE_RESET_FAILED_ZONING));
    EXPECT_EQ(zoningOnly[0].MapId, uint32(MAP_STORMWIND_STOCKADE));

    // A teleport into another dungeon does not block the reset.
    StartFarTeleportTo(zoningMember, MAP_DEADMINES);
    InstanceResetPacketCapture::Clear();
    group.ResetInstances(INSTANCE_RESET_ALL, false, leader);

    EXPECT_EQ(sInstanceSaveMgr->PlayerGetBoundInstance(
        leader->GetGUID(), MAP_STORMWIND_STOCKADE, DUNGEON_DIFFICULTY_NORMAL), nullptr);
    auto const& resets = InstanceResetPacketCapture::SuccessMaps[leader->GetSession()];
    ASSERT_EQ(resets.size(), 1u);
    EXPECT_EQ(resets[0], uint32(MAP_STORMWIND_STOCKADE));
    EXPECT_TRUE(InstanceResetPacketCapture::FailedRecords[leader->GetSession()].empty());
}

// cppcheck-suppress syntaxError
TEST_F(InstanceResetTest, GroupResetAllowsMemberZoningIntoHeroicCopy)
{
    TestPlayer* leader = CreateOnlinePlayer(97501, "LeaderHeroicZoning");
    TestPlayer* zoningMember = CreateOnlinePlayer(97502, "HeroicZoningMember");

    TestResetGroup group(97501, leader);
    group.AddOnlineMember(zoningMember);
    group.SetDungeonDifficulty(DUNGEON_DIFFICULTY_HEROIC);

    ASSERT_NE(CreateAndBindSave(MAP_UTGARDE_KEEP, 97501, DUNGEON_DIFFICULTY_NORMAL, { leader }), nullptr);
    StartFarTeleportTo(zoningMember, MAP_UTGARDE_KEEP);

    group.ResetInstances(INSTANCE_RESET_ALL, false, leader);

    EXPECT_EQ(sInstanceSaveMgr->PlayerGetBoundInstance(
        leader->GetGUID(), MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_NORMAL), nullptr);
    auto const& resets = InstanceResetPacketCapture::SuccessMaps[leader->GetSession()];
    ASSERT_EQ(resets.size(), 1u);
    EXPECT_EQ(resets[0], uint32(MAP_UTGARDE_KEEP));
    EXPECT_TRUE(InstanceResetPacketCapture::FailedRecords[leader->GetSession()].empty());

    // A dungeon with no heroic version downscales to normal, so zoning into it still blocks.
    ASSERT_NE(CreateAndBindSave(MAP_STORMWIND_STOCKADE, 97502, DUNGEON_DIFFICULTY_NORMAL, { leader }), nullptr);
    StartFarTeleportTo(zoningMember, MAP_STORMWIND_STOCKADE);
    InstanceResetPacketCapture::Clear();
    group.ResetInstances(INSTANCE_RESET_ALL, false, leader);

    EXPECT_TRUE(InstanceResetPacketCapture::SuccessMaps[leader->GetSession()].empty());
    EXPECT_NE(sInstanceSaveMgr->PlayerGetBoundInstance(
        leader->GetGUID(), MAP_STORMWIND_STOCKADE, DUNGEON_DIFFICULTY_NORMAL), nullptr);

    auto const& failed = InstanceResetPacketCapture::FailedRecords[leader->GetSession()];
    ASSERT_EQ(failed.size(), 1u);
    EXPECT_EQ(failed[0].Reason, uint32(INSTANCE_RESET_FAILED_ZONING));
    EXPECT_EQ(failed[0].MapId, uint32(MAP_STORMWIND_STOCKADE));
}

// cppcheck-suppress syntaxError
TEST_F(InstanceResetTest, GroupResetChecksPinnedDestinationInstanceId)
{
    TestPlayer* leader = CreateOnlinePlayer(97601, "LeaderPinnedCopy");
    TestPlayer* zoningMember = CreateOnlinePlayer(97602, "PinnedCopyMember");

    TestResetGroup group(97601, leader);
    group.AddOnlineMember(zoningMember);

    // A member teleporting to another copy of the same dungeon and difficulty does not block the reset.
    ASSERT_NE(CreateAndBindSave(MAP_STORMWIND_STOCKADE, 97601, DUNGEON_DIFFICULTY_NORMAL, { leader }), nullptr);
    StartFarTeleportTo(zoningMember, MAP_STORMWIND_STOCKADE, 97602);
    ASSERT_TRUE(zoningMember->GetMovementMgr().IsBeingTeleportedFar());
    ASSERT_EQ(zoningMember->GetMovementMgr().GetTeleportDestInstanceId(), 97602u);

    group.ResetInstances(INSTANCE_RESET_ALL, false, leader);

    EXPECT_EQ(sInstanceSaveMgr->PlayerGetBoundInstance(
        leader->GetGUID(), MAP_STORMWIND_STOCKADE, DUNGEON_DIFFICULTY_NORMAL), nullptr);
    auto const& resets = InstanceResetPacketCapture::SuccessMaps[leader->GetSession()];
    ASSERT_EQ(resets.size(), 1u);
    EXPECT_EQ(resets[0], uint32(MAP_STORMWIND_STOCKADE));
    EXPECT_TRUE(InstanceResetPacketCapture::FailedRecords[leader->GetSession()].empty());

    // A member teleporting to the same copy of that dungeon and difficulty blocks the reset with zoning.
    ASSERT_NE(CreateAndBindSave(MAP_STORMWIND_STOCKADE, 97602, DUNGEON_DIFFICULTY_NORMAL, { leader }), nullptr);
    InstanceResetPacketCapture::Clear();
    group.ResetInstances(INSTANCE_RESET_ALL, false, leader);

    EXPECT_TRUE(InstanceResetPacketCapture::SuccessMaps[leader->GetSession()].empty());
    EXPECT_NE(sInstanceSaveMgr->PlayerGetBoundInstance(
        leader->GetGUID(), MAP_STORMWIND_STOCKADE, DUNGEON_DIFFICULTY_NORMAL), nullptr);

    auto const& failed = InstanceResetPacketCapture::FailedRecords[leader->GetSession()];
    ASSERT_EQ(failed.size(), 1u);
    EXPECT_EQ(failed[0].Reason, uint32(INSTANCE_RESET_FAILED_ZONING));
    EXPECT_EQ(failed[0].MapId, uint32(MAP_STORMWIND_STOCKADE));
}
