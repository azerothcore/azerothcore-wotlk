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
#include "ArenaSeasonMgr.h"
#include "ArenaTeam.h"
#include "ArenaTeamMgr.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "BattlegroundQueue.h"
#include "Creature.h"
#include "CreatureData.h"
#include "DBCEnums.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GameTime.h"
#include "GridRefMgr.h"
#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "Position.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ArenaScript.h"
#include "ScriptDefines/ArenaTeamScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "gtest/gtest.h"
#include "IntegrationTestFixture.h"
#include <optional>
#include <vector>

extern DBCStorage<PvPDifficultyEntry> sPvPDifficultyStore;

namespace
{
constexpr uint32 TEST_ARENA_MAP_ID = 559;
constexpr uint32 TEST_ARENA_BRACKET_ID = 90951;
constexpr uint32 TEST_ARENA_INSTANCE_ID = 90952;
constexpr uint32 TEST_BATTLEMASTER_ENTRY = 90953;
constexpr uint32 TEST_ARENA_TEAM_ID = 90954;

struct ParsedBattlefieldStatus
{
    uint32 QueueSlot = 0;
    uint8 ArenaType = 0;
    uint8 Unk2 = 0;
    uint32 BgTypeId = 0;
    uint16 Unk = 0;
    uint8 MinLevel = 0;
    uint8 MaxLevel = 0;
    uint32 ClientInstanceId = 0;
    uint8 Rated = 0;
    uint32 StatusId = 0;
    uint32 MapId = 0;
    uint64 Unk64 = 0;
    uint32 Time1 = 0;
    uint32 Time2 = 0;
};

ParsedBattlefieldStatus ParseBattlefieldStatus(WorldPacket packet)
{
    ParsedBattlefieldStatus parsed;
    packet >> parsed.QueueSlot >> parsed.ArenaType >> parsed.Unk2 >> parsed.BgTypeId >> parsed.Unk
           >> parsed.MinLevel >> parsed.MaxLevel >> parsed.ClientInstanceId >> parsed.Rated >> parsed.StatusId;

    if (parsed.StatusId == STATUS_WAIT_QUEUE)
        packet >> parsed.Time1 >> parsed.Time2;
    else if (parsed.StatusId == STATUS_WAIT_JOIN)
        packet >> parsed.MapId >> parsed.Unk64 >> parsed.Time1;

    return parsed;
}

class ArenaStatusPacketCapture : public ServerScript
{
public:
    ArenaStatusPacketCapture() : ServerScript("ArenaQueueStatusCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == TargetOpcode)
            Packets.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ArenaStatusPacketCapture();
    }

    static void Reset(WorldSession* session, uint16 opcode)
    {
        Session = session;
        TargetOpcode = opcode;
        Packets.clear();
    }

    inline static ArenaStatusPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static uint16 TargetOpcode = 0;
    inline static std::vector<WorldPacket> Packets;
};

class TestBattlemasterNpc : public TestCreature
{
public:
    void Init(Map* map, ObjectGuid::LowType guidLow, uint32 entry, uint32 factionId)
    {
        ForceInitValues(guidLow, entry);

        _template.Entry = entry;
        _template.faction = factionId;
        _template.minlevel = 80;
        _template.maxlevel = 80;
        _template.unit_class = CLASS_WARRIOR;
        _template.DamageModifier = 1.0f;
        _template.BaseAttackTime = 2000;
        _template.RangeAttackTime = 2000;
        _template.BaseVariance = 1.0f;
        _template.RangeVariance = 1.0f;
        _template.ModHealth = 1.0f;
        m_creatureInfo = &_template;

        SetTestMap(map);
        SetInWorld(true);
        SetAlive(true);
        SetPhase(1);
        SetFaction(factionId);
        SetLevel(80);
        SetMaxHealth(10000);
        SetHealth(10000);
        ReplaceAllNpcFlags(NPCFlags(UNIT_NPC_FLAG_BATTLEMASTER));
    }

private:
    CreatureTemplate _template{};
};

class TestArenaGroup : public Group
{
public:
    ~TestArenaGroup()
    {
        for (Player* member : _members)
            if (member->GetGroup() == this)
                member->SetGroup(nullptr);
    }

    void Add(Player* member, bool leader = false)
    {
        if (leader)
            m_leaderGuid = member->GetGUID();

        m_memberSlots.push_back(MemberSlot{ member->GetGUID(), "", 0, 0, 0 });
        member->SetGroup(this, 0);
        _members.push_back(member);
    }

private:
    std::vector<Player*> _members;
};

struct ArenaTeamAccess : public ArenaTeam
{
    static ArenaTeam* Create(uint32 id, Player* captain, Player* teammate)
    {
        auto* team = new ArenaTeam();
        team->*(&ArenaTeamAccess::TeamId) = id;
        team->*(&ArenaTeamAccess::Type) = uint8(ARENA_TEAM_2v2);
        team->*(&ArenaTeamAccess::TeamName) = "QueueStatusTeam";
        team->*(&ArenaTeamAccess::CaptainGuid) = captain->GetGUID();
        (team->*(&ArenaTeamAccess::Stats)).Rating = 1600;

        for (Player* member : { captain, teammate })
        {
            ArenaTeamMember entry{};
            entry.Guid = member->GetGUID();
            entry.Name = member->GetName();
            entry.MatchMakerRating = 1600;
            team->GetMembers().push_back(entry);
            member->SetArenaTeamInfoField(0, ARENA_TEAM_ID, id);
        }

        return team;
    }
};

class ArenaQueueStatusTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ScriptRegistry<AllBattlegroundScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        ScriptRegistry<ArenaScript>::InitEnabledHooksIfNeeded(ARENAHOOK_END);
        ScriptRegistry<ArenaTeamScript>::InitEnabledHooksIfNeeded(ARENATEAMHOOK_END);
        ArenaStatusPacketCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _prevSeason = sArenaSeasonMgr->GetCurrentSeason();
        _prevSeasonState = sArenaSeasonMgr->GetSeasonState();
        sArenaSeasonMgr->SetSeasonForTest(8, ARENA_SEASON_STATE_IN_PROGRESS);

        if (MapEntry const* existing = sMapStore.LookupEntry(TEST_ARENA_MAP_ID))
            _savedArenaMapEntry = *existing;

        auto* arenaMap = new MapEntry{};
        arenaMap->MapID = TEST_ARENA_MAP_ID;
        arenaMap->map_type = MAP_ARENA;
        arenaMap->entrance_map = -1;
        sMapStore.SetEntry(TEST_ARENA_MAP_ID, arenaMap);

        if (!sBattlemasterListStore.LookupEntry(BATTLEGROUND_AA))
        {
            auto* entry = new BattlemasterListEntry{};
            entry->id = BATTLEGROUND_AA;
            entry->mapid[0] = TEST_ARENA_MAP_ID;
            entry->maxGroupSize = 5;
            sBattlemasterListStore.SetEntry(BATTLEGROUND_AA, entry);
            _addedAaListEntry = true;
        }

        if (!sBattlemasterListStore.LookupEntry(BATTLEGROUND_NA))
        {
            auto* entry = new BattlemasterListEntry{};
            entry->id = BATTLEGROUND_NA;
            entry->mapid[0] = TEST_ARENA_MAP_ID;
            entry->maxGroupSize = 5;
            sBattlemasterListStore.SetEntry(BATTLEGROUND_NA, entry);
            _addedNaListEntry = true;
        }

        sPvPDifficultyStore.SetEntry(TEST_ARENA_BRACKET_ID,
            new PvPDifficultyEntry(TEST_ARENA_MAP_ID, 7, 80, 80, 0));

        ArenaTemplate.SetBgTypeID(BATTLEGROUND_AA);
        ArenaTemplate.SetInstanceID(0);
        ArenaTemplate.SetMapId(TEST_ARENA_MAP_ID);
        ArenaTemplate.SetLevelRange(10, 80);
        ArenaTemplate.SetArenaorBGType(true);
        ArenaTemplate.SetRated(false);
        sBattlegroundMgr->AddBattleground(&ArenaTemplate);
    }

    void TearDown() override
    {
        ArenaStatusPacketCapture::Reset(nullptr, 0);

        BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_2v2);
        for (TestPlayer* player : _arenaPlayers)
        {
            if (queue.m_QueuedPlayers.count(player->GetGUID()))
                queue.RemovePlayer(player->GetGUID(), false);

            player->RemoveBattlegroundQueueId(BATTLEGROUND_QUEUE_2v2);
            player->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, 0, false, false, TEAM_NEUTRAL);
            ObjectAccessor::RemoveObject<Player>(player);
        }
        _arenaPlayers.clear();

        if (Team)
        {
            sArenaTeamMgr->RemoveArenaTeam(TEST_ARENA_TEAM_ID);
            delete Team;
            Team = nullptr;
        }

        if (_battlemaster)
        {
            GetTestMap()->GetObjectsStore().Remove<Creature>(_battlemaster->GetGUID());
            delete _battlemaster;
            _battlemaster = nullptr;
        }

        sBattlegroundMgr->RemoveBattleground(BATTLEGROUND_AA, 0);
        sPvPDifficultyStore.SetEntry(TEST_ARENA_BRACKET_ID, nullptr);

        if (_addedNaListEntry)
            sBattlemasterListStore.SetEntry(BATTLEGROUND_NA, nullptr);

        if (_addedAaListEntry)
            sBattlemasterListStore.SetEntry(BATTLEGROUND_AA, nullptr);

        sMapStore.SetEntry(TEST_ARENA_MAP_ID,
            _savedArenaMapEntry.has_value() ? new MapEntry(*_savedArenaMapEntry) : nullptr);

        sArenaSeasonMgr->SetSeasonForTest(_prevSeason, _prevSeasonState);
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* MakeArenaPlayer(ObjectGuid::LowType guidLow, char const* name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetRaceForTest(RACE_HUMAN);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetLevel(80);
        player->SetMaxHealth(1000);
        player->SetHealth(1000);
        player->SetObjectScale(1.0f);
        player->Relocate(100.0f, 100.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(player);
        _arenaPlayers.push_back(player);
        return player;
    }

    TestBattlemasterNpc* SpawnBattlemaster(ObjectGuid::LowType guidLow)
    {
        _battlemaster = new TestBattlemasterNpc();
        _battlemaster->Init(GetTestMap(), guidLow, TEST_BATTLEMASTER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _battlemaster->Relocate(103.0f, 100.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_battlemaster->GetGUID(), _battlemaster);
        return _battlemaster;
    }

    static void RequestStatus(TestPlayer* player)
    {
        ArenaStatusPacketCapture::Reset(player->GetSession(), SMSG_BATTLEFIELD_STATUS);
        WorldPacket pkt(CMSG_BATTLEFIELD_STATUS, 0);
        player->GetSession()->HandleBattlefieldStatusOpcode(pkt);
    }

    static void JoinArena(TestPlayer* player, ObjectGuid bmGuid, uint8 slot, uint8 asGroup, uint8 isRated)
    {
        ArenaStatusPacketCapture::Reset(player->GetSession(), SMSG_BATTLEFIELD_STATUS);
        WorldPacket pkt(CMSG_BATTLEMASTER_JOIN_ARENA, 11);
        pkt << bmGuid << slot << asGroup << isRated;
        player->GetSession()->HandleBattlemasterJoinArena(pkt);
    }

    Battleground ArenaTemplate;
    ArenaTeam* Team = nullptr;

private:
    std::vector<TestPlayer*> _arenaPlayers;
    TestBattlemasterNpc* _battlemaster = nullptr;
    uint8 _prevSeason = 0;
    ArenaSeasonState _prevSeasonState = ARENA_SEASON_STATE_DISABLED;
    std::optional<MapEntry> _savedArenaMapEntry;
    bool _addedAaListEntry = false;
    bool _addedNaListEntry = false;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(ArenaQueueStatusTest, BattlefieldStatusRestoresArenaInviteForAccept)
{
    PvPDifficultyEntry const* bracket = GetBattlegroundBracketByLevel(TEST_ARENA_MAP_ID, 80);
    ASSERT_NE(bracket, nullptr);

    Battleground arena;
    arena.SetBgTypeID(BATTLEGROUND_NA);
    arena.SetInstanceID(TEST_ARENA_INSTANCE_ID);
    arena.SetMapId(TEST_ARENA_MAP_ID);
    arena.SetLevelRange(80, 80);
    arena.SetArenaorBGType(true);
    arena.SetArenaType(ARENA_TYPE_2v2);
    arena.SetRated(false);
    arena.SetStatus(STATUS_WAIT_JOIN);
    arena.SetTeamStartPosition(TEAM_ALLIANCE, Position(0.0f, 0.0f, 0.0f, 0.0f));
    arena.IncreaseInvitedCount(TEAM_ALLIANCE);
    sBattlegroundMgr->AddBattleground(&arena);

    TestPlayer* player = MakeArenaPlayer(90960, "ArenaReload");
    BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_2v2);
    GroupQueueInfo* ginfo = queue.AddGroup(player, nullptr, BATTLEGROUND_AA, bracket, ARENA_TYPE_2v2,
        false, false, 0, 0);
    ginfo->teamId = TEAM_ALLIANCE;
    ginfo->IsInvitedToBGInstanceGUID = TEST_ARENA_INSTANCE_ID;
    ginfo->RemoveInviteTime = static_cast<uint32>(GameTime::GetGameTimeMS().count()) + INVITE_ACCEPT_WAIT_TIME;
    ASSERT_EQ(player->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_2v2), 0u);
    player->SetInviteForBattlegroundQueueType(BATTLEGROUND_QUEUE_2v2, TEST_ARENA_INSTANCE_ID);

    RequestStatus(player);

    ASSERT_EQ(ArenaStatusPacketCapture::Packets.size(), 1u);
    ParsedBattlefieldStatus const status = ParseBattlefieldStatus(ArenaStatusPacketCapture::Packets[0]);
    EXPECT_EQ(status.QueueSlot, 0u);
    EXPECT_EQ(status.ArenaType, ARENA_TYPE_2v2);
    EXPECT_EQ(status.Unk2, 0xEu);
    EXPECT_EQ(status.BgTypeId, uint32(BATTLEGROUND_NA));
    EXPECT_EQ(status.Unk, 0x1F90u);
    EXPECT_EQ(status.Rated, 0u);
    EXPECT_EQ(status.StatusId, uint32(STATUS_WAIT_JOIN));
    EXPECT_EQ(status.MapId, TEST_ARENA_MAP_ID);
    EXPECT_GT(status.Time1, 0u);

    // Echoing the restored identifier back in CMSG_BATTLEFIELD_PORT must resolve and accept the arena.
    EXPECT_EQ(sBattlegroundMgr->GetBattleground(TEST_ARENA_INSTANCE_ID, BattlegroundTypeId(status.BgTypeId)), &arena);
    // Far teleport removes the player from its current map grid.
    GridRefMgr<Player> oldCell;
    player->AddToGrid(oldCell);
    ArenaStatusPacketCapture::Reset(player->GetSession(), SMSG_BATTLEFIELD_STATUS);
    WorldPacket portPkt(CMSG_BATTLEFIELD_PORT, 9);
    portPkt << status.ArenaType << status.Unk2 << status.BgTypeId << status.Unk << uint8(1);
    player->GetSession()->HandleBattleFieldPortOpcode(portPkt);

    ASSERT_EQ(ArenaStatusPacketCapture::Packets.size(), 1u);
    ParsedBattlefieldStatus const accepted = ParseBattlefieldStatus(ArenaStatusPacketCapture::Packets[0]);
    EXPECT_EQ(accepted.StatusId, uint32(STATUS_IN_PROGRESS));
    EXPECT_EQ(accepted.BgTypeId, uint32(BATTLEGROUND_NA));
    EXPECT_EQ(player->GetBattlegroundId(), TEST_ARENA_INSTANCE_ID);
    EXPECT_EQ(queue.m_QueuedPlayers.count(player->GetGUID()), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(ArenaQueueStatusTest, RatedGroupJoinDoesNotTaintSkirmishStatusOrRefresh)
{
    TestBattlemasterNpc* bm = SpawnBattlemaster(90961);
    TestPlayer* leader = MakeArenaPlayer(90962, "RatedLeader");
    TestPlayer* mate = MakeArenaPlayer(90963, "RatedMate");
    TestPlayer* skirmisher = MakeArenaPlayer(90964, "SoloSkirmish");

    Team = ArenaTeamAccess::Create(TEST_ARENA_TEAM_ID, leader, mate);
    sArenaTeamMgr->AddArenaTeam(Team);

    TestArenaGroup group;
    group.Add(leader, true);
    group.Add(mate);

    JoinArena(leader, bm->GetGUID(), 0, 1, 1);

    ASSERT_EQ(ArenaStatusPacketCapture::Packets.size(), 1u);
    ParsedBattlefieldStatus const ratedStatus = ParseBattlefieldStatus(ArenaStatusPacketCapture::Packets[0]);
    EXPECT_EQ(ratedStatus.StatusId, uint32(STATUS_WAIT_QUEUE));
    EXPECT_EQ(ratedStatus.Rated, 1u);
    EXPECT_FALSE(ArenaTemplate.isRated());

    JoinArena(skirmisher, bm->GetGUID(), 0, 0, 0);

    ASSERT_EQ(ArenaStatusPacketCapture::Packets.size(), 1u);
    ParsedBattlefieldStatus const skirmishStatus = ParseBattlefieldStatus(ArenaStatusPacketCapture::Packets[0]);
    EXPECT_EQ(skirmishStatus.StatusId, uint32(STATUS_WAIT_QUEUE));
    EXPECT_EQ(skirmishStatus.Rated, 0u);

    RequestStatus(skirmisher);

    ASSERT_EQ(ArenaStatusPacketCapture::Packets.size(), 1u);
    ParsedBattlefieldStatus const refreshStatus = ParseBattlefieldStatus(ArenaStatusPacketCapture::Packets[0]);
    EXPECT_EQ(refreshStatus.StatusId, uint32(STATUS_WAIT_QUEUE));
    EXPECT_EQ(refreshStatus.Rated, 0u);
}
