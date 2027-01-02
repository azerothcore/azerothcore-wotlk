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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field clashes with Field.h
#include "Battleground.h"
#include "CharacterDatabase.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "DBCfmt.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceSaveMgr.h"
#include "LFG.h"
#include "LFGMgr.h"
#include "LFGPackets.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "RBAC.h"
#include "SQLOperation.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/GlobalScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstdlib>
#include <gtest/gtest.h>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_RAID_DUNGEON = 900301;
constexpr uint32 TEST_LOCK_DUNGEON = 900302;
constexpr uint32 TEST_HEROIC_LOCK_DUNGEON = 900303;
constexpr uint32 TEST_BG_JOIN_DUNGEON = 991;
constexpr uint32 TEST_BG_JOIN_RANDOM = 992;
constexpr uint32 TEST_BG_JOIN_RAID = 993;
constexpr uint32 TEST_RANDOM_HEROIC = 900310;
constexpr uint32 TEST_POOL_HEROIC_1 = 900311;
constexpr uint32 TEST_POOL_HEROIC_2 = 900312;
constexpr uint32 TEST_POOL_HEROIC_3 = 900313;
constexpr uint8 TEST_RANDOM_GROUP = 99;
constexpr uint32 RANDOM_CLASSIC_DUNGEON = 258;
constexpr uint32 RANDOM_TBC_DUNGEON = 259;
constexpr uint32 BRD_PRISON_DUNGEON = 30;
constexpr uint32 SCHOLOMANCE_DUNGEON = 2;
constexpr uint32 HELLFIRE_RAMPARTS_DUNGEON = 136;

struct DungeonLockOverrideScript : GlobalScript
{
    DungeonLockOverrideScript() : GlobalScript("DungeonLockOverrideScript",
        { GLOBALHOOK_ON_INITIALIZE_LOCKED_DUNGEONS }) { }

    void OnInitializeLockedDungeons(Player* player, uint8& /*level*/, uint32& lockData,
        lfg::LFGDungeonData const* dungeon) override
    {
        if (!Active || !player || !dungeon)
            return;

        auto playerIt = Overrides.find(player->GetGUID());
        if (playerIt == Overrides.end())
            return;

        auto dungeonIt = playerIt->second.find(dungeon->id);
        if (dungeonIt != playerIt->second.end())
            lockData = dungeonIt->second;
    }

    inline static bool Active = false;
    inline static std::unordered_map<ObjectGuid, std::unordered_map<uint32, uint32>> Overrides;
};

struct RaidBrowserPacketCapture : ServerScript
{
    RaidBrowserPacketCapture() : ServerScript("RaidBrowserPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Capturing && session && session->GetPlayer())
            Sent.emplace_back(session->GetPlayer()->GetGUID(), packet);
    }

    inline static bool Capturing = false;
    inline static std::vector<std::pair<ObjectGuid, WorldPacket>> Sent;
};

struct RaidBrowserTestGroup : Group
{
    RaidBrowserTestGroup(uint32 id, std::vector<Player*> const& members, Battleground* bg = nullptr,
        GroupType groupType = GROUPTYPE_NORMAL)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(id);
        m_leaderGuid = members.front()->GetGUID();
        m_groupType = bg ? GROUPTYPE_BGRAID : groupType;
        if (bg)
            bg->SetBgRaid(TEAM_ALLIANCE, this);

        for (Player* member : members)
        {
            m_memberSlots.push_back({ member->GetGUID(), member->GetName(), 0, 0, 0 });
            if (bg && member->GetGroup())
                member->SetBattlegroundOrBattlefieldRaid(this, 0);
            else
                member->SetGroup(this, 0);
        }
    }
};

std::vector<WorldPacket> PacketsFor(ObjectGuid guid, uint16 opcode)
{
    std::vector<WorldPacket> out;
    for (auto const& [receiver, packet] : RaidBrowserPacketCapture::Sent)
    {
        if (receiver == guid && packet.GetOpcode() == opcode)
            out.push_back(packet);
    }
    return out;
}

void ReadPlayerInfoPacket(WorldPacket pkt, std::set<uint32>& offered, lfg::LfgLockMap& locks)
{
    pkt.rpos(0);
    offered.clear();
    locks.clear();

    uint8 offeredCount = 0;
    pkt >> offeredCount;
    for (uint8 i = 0; i < offeredCount; ++i)
    {
        uint32 entry = 0;
        uint8 done = 0;
        uint32 money = 0;
        uint32 xp = 0;
        uint32 varMoney = 0;
        uint32 varXp = 0;
        uint8 itemCount = 0;
        pkt >> entry >> done >> money >> xp >> varMoney >> varXp >> itemCount;
        for (uint8 j = 0; j < itemCount; ++j)
        {
            uint32 itemId = 0;
            uint32 displayId = 0;
            uint32 qty = 0;
            pkt >> itemId >> displayId >> qty;
        }
        offered.insert(entry);
    }

    uint32 lockCount = 0;
    pkt >> lockCount;
    for (uint32 i = 0; i < lockCount; ++i)
    {
        uint32 entry = 0;
        uint32 reason = 0;
        pkt >> entry >> reason;
        locks[entry] = reason;
    }
}

std::string ReadUpdateComment(WorldPacket packet)
{
    packet.rpos(0);
    uint8 updateType = 0;
    uint8 extraInfo = 0;
    packet >> updateType >> extraInfo;
    if (!extraInfo)
        return std::string();

    packet.read_skip(3);

    uint8 count = 0;
    packet >> count;
    for (uint8 i = 0; i < count; ++i)
        packet.read_skip<uint32>();

    std::string comment;
    packet >> comment;
    return comment;
}

void SendLfgJoin(Player* player, uint32 slot)
{
    WorldPackets::LFG::LFGJoin join(WorldPacket(CMSG_LFG_JOIN, 0));
    join.Roles = lfg::PLAYER_ROLE_DAMAGE;
    join.Slots.push_back(slot);
    player->GetSession()->HandleLfgJoinOpcode(join);
}

struct ParsedLfgUpdate
{
    uint8 UpdateType = 0;
    uint8 Joined = 0;
    uint8 LfgJoined = 0;
    uint8 Queued = 0;
    lfg::LfgDungeonSet Dungeons;
    std::string Comment;
};

ParsedLfgUpdate ReadLfgUpdate(WorldPacket packet, bool isParty)
{
    packet.rpos(0);
    ParsedLfgUpdate parsed;
    packet >> parsed.UpdateType >> parsed.Joined;
    if (!parsed.Joined)
        return parsed;

    if (isParty)
        packet >> parsed.LfgJoined;

    packet >> parsed.Queued;
    packet.read_skip(isParty ? 5 : 2);

    uint8 count = 0;
    packet >> count;
    for (uint8 i = 0; i < count; ++i)
    {
        uint32 dungeon = 0;
        packet >> dungeon;
        parsed.Dungeons.insert(dungeon);
    }

    packet >> parsed.Comment;
    return parsed;
}
}

class LFGRaidBrowserAndLevelsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        [[maybe_unused]] static RaidBrowserPacketCapture* capture = new RaidBrowserPacketCapture();
        [[maybe_unused]] static DungeonLockOverrideScript* lockOverrides = new DungeonLockOverrideScript();
        _savedOptions = sLFGMgr->GetOptions();
        sLFGMgr->SetOptions(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER | lfg::LFG_OPTION_ENABLE_RAID_BROWSER);

        lfg::LFGDungeonData& raid = sLFGMgr->LfgDungeonStore[TEST_RAID_DUNGEON];
        raid.id = TEST_RAID_DUNGEON;
        raid.type = lfg::LFG_TYPE_RAID;
        raid.minlevel = 1;
        raid.maxlevel = 80;
        _addedDungeons.push_back(TEST_RAID_DUNGEON);

        DungeonLockOverrideScript::Overrides.clear();
        DungeonLockOverrideScript::Active = true;
        RaidBrowserPacketCapture::Sent.clear();
        RaidBrowserPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        RaidBrowserPacketCapture::Capturing = false;
        RaidBrowserPacketCapture::Sent.clear();
        DungeonLockOverrideScript::Active = false;
        DungeonLockOverrideScript::Overrides.clear();
        sLFGMgr->RoleChecksStore.clear();
        sLFGMgr->ProposalsStore.clear();
        sLFGMgr->QueuesStore.clear();
        sLFGMgr->SetOptions(_savedOptions);

        for (uint8 groupId : _addedGroups)
            sLFGMgr->CachedDungeonMapStore.erase(groupId);

        for (uint32 id : _addedDbcDungeons)
            sLFGDungeonStore.SetEntry(id, nullptr);

        for (uint32 id : _addedDungeons)
        {
            sLFGMgr->LfgDungeonStore.erase(id);
            sLFGMgr->CachedDungeonMapStore[0].erase(id);
        }

        for (auto& group : _groups)
        {
            sLFGMgr->GroupsStore.erase(group->GetGUID());
            sGroupMgr->RemoveGroup(group.get());
        }

        for (Player* player : _players)
        {
            sLFGMgr->LeaveRaidBrowser(player->GetGUID());
            player->SetOriginalGroup(nullptr);
            player->SetGroup(nullptr);
            sLFGMgr->PlayersStore.erase(player->GetGUID());
            ObjectAccessor::RemoveObject(player);
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }

        _groups.clear();
        _battleground.reset(); // its destructor needs the world mock
        while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
            delete operation;

        IntegrationTestFixture::TearDown();
    }

    Player* AddPlayer(ObjectGuid::LowType guidLow, uint8 level, uint8 expansion = EXPANSION_WRATH_OF_THE_LICH_KING)
    {
        auto* session = new WorldSession(guidLow, "LfgRb" + std::to_string(guidLow), 0, nullptr, SEC_PLAYER,
            expansion, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();
        auto& permissions = const_cast<rbac::RBACPermissionContainer&>(session->GetRBACData()->GetPermissions());
        permissions.insert(rbac::RBAC_PERM_JOIN_DUNGEON_FINDER);

        auto* player = new TestPlayer(session);
        player->ForceInitValues(guidLow);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();
        player->SetLevel(level);
        player->setTeamId(TEAM_ALLIANCE);
        Player* basePlayer = player;
        ObjectAccessor::AddObject(basePlayer);
        _players.push_back(basePlayer);
        return basePlayer;
    }

    Group* AddGroup(uint32 id, std::vector<Player*> const& members, GroupType groupType = GROUPTYPE_NORMAL)
    {
        RaidBrowserTestGroup* group =
            _groups.emplace_back(std::make_unique<RaidBrowserTestGroup>(id, members, nullptr, groupType)).get();
        sGroupMgr->AddGroup(group);
        sLFGMgr->SetLeader(group->GetGUID(), members.front()->GetGUID());
        for (Player* member : members)
        {
            sLFGMgr->SetGroup(member->GetGUID(), group->GetGUID());
            sLFGMgr->AddPlayerToGroup(group->GetGUID(), member->GetGUID());
        }
        return group;
    }

    static void SetLfgState(ObjectGuid guid, lfg::LfgState state) { sLFGMgr->SetState(guid, state); }
    static void SetSelected(ObjectGuid guid, lfg::LfgDungeonSet const& dungeons)
    {
        sLFGMgr->SetSelectedDungeons(guid, dungeons);
    }
    static void RemoveTestProposal(uint32 proposalId, lfg::LfgUpdateType reason)
    {
        auto itr = sLFGMgr->ProposalsStore.find(proposalId);
        ASSERT_NE(itr, sLFGMgr->ProposalsStore.end());
        sLFGMgr->RemoveProposal(itr, reason);
    }

    Group* AddBattlegroundRaid(uint32 id, std::vector<Player*> const& members)
    {
        ScriptRegistry<AllBattlegroundScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        _battleground = std::make_unique<Battleground>();
        RaidBrowserTestGroup* group =
            _groups.emplace_back(std::make_unique<RaidBrowserTestGroup>(id, members, _battleground.get())).get();
        sGroupMgr->AddGroup(group);
        return group;
    }

    uint32 AddLockDungeon(uint32 id, uint8 minLevel, uint8 maxLevel, uint8 type = lfg::LFG_TYPE_DUNGEON)
    {
        lfg::LFGDungeonData& dungeon = sLFGMgr->LfgDungeonStore[id];
        dungeon.id = id;
        dungeon.type = type;
        dungeon.minlevel = minLevel;
        dungeon.maxlevel = maxLevel;
        sLFGMgr->CachedDungeonMapStore[0].insert(id);
        _addedDungeons.push_back(id);
        return dungeon.Entry();
    }

    uint32 AddJoinDbcDungeon(uint32 id, uint8 type)
    {
        auto* dbcEntry = new LFGDungeonEntry{};
        dbcEntry->ID = id;
        dbcEntry->TypeID = type;
        sLFGDungeonStore.SetEntry(id, dbcEntry);
        _addedDbcDungeons.push_back(id);

        lfg::LFGDungeonData& dungeon = sLFGMgr->LfgDungeonStore[id];
        dungeon.id = id;
        dungeon.type = type;
        dungeon.minlevel = 1;
        dungeon.maxlevel = 80;
        sLFGMgr->CachedDungeonMapStore[0].insert(id);
        _addedDungeons.push_back(id);
        return dungeon.Entry();
    }

    void RegisterDungeonsFromDbc(DBCStorage<LFGDungeonEntry> const& dungeons)
    {
        for (uint32 id : { RANDOM_CLASSIC_DUNGEON, RANDOM_TBC_DUNGEON, BRD_PRISON_DUNGEON,
                           SCHOLOMANCE_DUNGEON, HELLFIRE_RAMPARTS_DUNGEON })
        {
            LFGDungeonEntry const* entry = dungeons.LookupEntry(id);
            ASSERT_NE(entry, nullptr);
            sLFGMgr->LfgDungeonStore[id] = lfg::LFGDungeonData(entry);
            sLFGMgr->CachedDungeonMapStore[0].insert(id);
            _addedDungeons.push_back(id);
        }
    }

    static lfg::LFGDungeonData& DungeonData(uint32 id) { return sLFGMgr->LfgDungeonStore[id]; }

    uint32 RegisterHeroicRandomPool()
    {
        lfg::LFGDungeonData randomDungeon;
        randomDungeon.id = TEST_RANDOM_HEROIC;
        randomDungeon.type = lfg::LFG_TYPE_RANDOM;
        randomDungeon.expansion = EXPANSION_WRATH_OF_THE_LICH_KING;
        randomDungeon.group = TEST_RANDOM_GROUP;
        randomDungeon.minlevel = 80;
        randomDungeon.maxlevel = 80;
        randomDungeon.difficulty = DUNGEON_DIFFICULTY_HEROIC;
        sLFGMgr->LfgDungeonStore[randomDungeon.id] = randomDungeon;
        sLFGMgr->CachedDungeonMapStore[0].insert(randomDungeon.id);
        _addedDungeons.push_back(randomDungeon.id);
        _addedGroups.push_back(TEST_RANDOM_GROUP);

        uint16 mapId = 574;
        for (uint32 id : { TEST_POOL_HEROIC_1, TEST_POOL_HEROIC_2, TEST_POOL_HEROIC_3 })
        {
            lfg::LFGDungeonData member;
            member.id = id;
            member.map = mapId++;
            member.type = lfg::LFG_TYPE_HEROIC;
            member.expansion = EXPANSION_WRATH_OF_THE_LICH_KING;
            member.group = TEST_RANDOM_GROUP;
            member.minlevel = 80;
            member.maxlevel = 80;
            member.difficulty = DUNGEON_DIFFICULTY_HEROIC;
            sLFGMgr->LfgDungeonStore[id] = member;
            sLFGMgr->CachedDungeonMapStore[0].insert(id);
            sLFGMgr->CachedDungeonMapStore[TEST_RANDOM_GROUP].insert(id);
            _addedDungeons.push_back(id);
        }

        return randomDungeon.Entry();
    }

    static std::string RaidBrowserComment(Player const* player)
    {
        return sLFGMgr->RaidBrowserStore[TEAM_ALLIANCE][TEST_RAID_DUNGEON][player->GetGUID()].comment;
    }

private:
    uint32 _savedOptions = 0;
    std::vector<uint8> _addedGroups;
    std::vector<uint32> _addedDbcDungeons;
    std::vector<uint32> _addedDungeons;
    std::vector<Player*> _players;
    std::unique_ptr<Battleground> _battleground;
    std::vector<std::unique_ptr<RaidBrowserTestGroup>> _groups;
};

TEST_F(LFGRaidBrowserAndLevelsTest, RaidBrowserPartyJoinAndLeaveUpdates)
{
    Player* leader = AddPlayer(9301, 80);
    Player* member = AddPlayer(9302, 80);
    AddGroup(9300, { leader, member });

    lfg::LfgDungeonSet raids{ TEST_RAID_DUNGEON };
    RaidBrowserPacketCapture::Sent.clear();
    sLFGMgr->JoinLfg(leader, lfg::PLAYER_ROLE_LEADER, raids, "LFM");

    std::vector<WorldPacket> partyJoin = PacketsFor(leader->GetGUID(), SMSG_LFG_UPDATE_PARTY);
    ASSERT_EQ(partyJoin.size(), 1u);
    EXPECT_EQ(partyJoin[0].read<uint8>(0), uint8(lfg::LFG_UPDATETYPE_JOIN_RAIDBROWSER));
    EXPECT_EQ(partyJoin[0].read<uint8>(1), 1u);
    EXPECT_EQ(partyJoin[0].read<uint8>(2), 1u);
    EXPECT_EQ(partyJoin[0].read<uint8>(3), 0u);

    RaidBrowserPacketCapture::Sent.clear();
    sLFGMgr->LeaveLfg(leader->GetGUID());

    std::vector<WorldPacket> partyLeave = PacketsFor(leader->GetGUID(), SMSG_LFG_UPDATE_PARTY);
    ASSERT_EQ(partyLeave.size(), 1u);
    EXPECT_EQ(partyLeave[0].read<uint8>(0), uint8(lfg::LFG_UPDATETYPE_REMOVED_FROM_QUEUE));
    EXPECT_EQ(partyLeave[0].read<uint8>(1), 0u);

    Player* solo = AddPlayer(9303, 80);
    sLFGMgr->JoinLfg(solo, lfg::PLAYER_ROLE_DAMAGE, raids, "LFG");
    RaidBrowserPacketCapture::Sent.clear();
    sLFGMgr->LeaveLfg(solo->GetGUID());

    std::vector<WorldPacket> soloLeave = PacketsFor(solo->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(soloLeave.size(), 1u);
    EXPECT_EQ(soloLeave[0].read<uint8>(0), uint8(lfg::LFG_UPDATETYPE_REMOVED_FROM_QUEUE));
    EXPECT_EQ(soloLeave[0].read<uint8>(1), 0u);
}

// A comment has room for 63 characters, no matter how many bytes a character needs
TEST_F(LFGRaidBrowserAndLevelsTest, RaidBrowserCommentIsCutByCharacters)
{
    Player* player = AddPlayer(9511, 80);
    lfg::LfgDungeonSet dungeons = { TEST_RAID_DUNGEON };
    std::string letters;
    for (uint32 i = 0; i < 62; ++i)
        letters += "\xD0\x96"; // Cyrillic Zhe

    RaidBrowserPacketCapture::Sent.clear();
    sLFGMgr->JoinLfg(player, lfg::PLAYER_ROLE_DAMAGE, dungeons, "1" + letters + "\xD0\x96");
    EXPECT_EQ(RaidBrowserComment(player), "1" + letters);
    EXPECT_EQ(sLFGMgr->GetComment(player->GetGUID()), "1" + letters);
    std::vector<WorldPacket> updates = PacketsFor(player->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(updates.size(), 1u);
    EXPECT_EQ(ReadUpdateComment(updates[0]), "1" + letters);

    WorldPacket setComment(CMSG_SET_LFG_COMMENT);
    setComment << "2" + letters + "\xD0\x96";
    player->GetSession()->HandleLfgSetCommentOpcode(setComment);
    EXPECT_EQ(sLFGMgr->GetComment(player->GetGUID()), "2" + letters);
    EXPECT_EQ(RaidBrowserComment(player), "2" + letters);
}

TEST_F(LFGRaidBrowserAndLevelsTest, DungeonExpansionOverridesLevelRangeByAccountExpansion)
{
    char const* dataDir = std::getenv("AC_DATA_DIR");
    if (!dataDir)
        GTEST_SKIP() << "AC_DATA_DIR is not set";

    DBCStorage<LFGDungeonEntry> dungeons(LFGDungeonEntryfmt);
    if (!dungeons.Load((std::string(dataDir) + "/dbc/LFGDungeons.dbc").c_str()))
        GTEST_SKIP() << "no LFGDungeons.dbc in AC_DATA_DIR";

    if (!sLFGDungeonExpansionStore.GetNumRows())
    {
        if (!sLFGDungeonExpansionStore.Load((std::string(dataDir) + "/dbc/LFGDungeonExpansion.dbc").c_str()))
            GTEST_SKIP() << "no LFGDungeonExpansion.dbc in AC_DATA_DIR";

        BuildLFGDungeonExpansionIndex();
    }

    RegisterDungeonsFromDbc(dungeons);

    uint32 const randomClassicEntry = dungeons.LookupEntry(RANDOM_CLASSIC_DUNGEON)->Entry();
    uint32 const randomTbcEntry = dungeons.LookupEntry(RANDOM_TBC_DUNGEON)->Entry();
    uint32 const brdPrisonEntry = dungeons.LookupEntry(BRD_PRISON_DUNGEON)->Entry();
    uint32 const scholoEntry = dungeons.LookupEntry(SCHOLOMANCE_DUNGEON)->Entry();
    uint32 const rampartsEntry = dungeons.LookupEntry(HELLFIRE_RAMPARTS_DUNGEON)->Entry();

    // Classic-capped account at level 60: Random Classic (15..60) and BRD Prison (47..60) are unlocked
    Player* classic60 = AddPlayer(9310, 60, EXPANSION_CLASSIC);
    sLFGMgr->InitializeLockedDungeons(classic60, nullptr);
    lfg::LfgLockMap const& classic60Locks = sLFGMgr->GetLockedDungeons(classic60->GetGUID());
    EXPECT_EQ(classic60Locks.count(randomClassicEntry), 0u);
    EXPECT_EQ(classic60Locks.count(brdPrisonEntry), 0u);
    EXPECT_EQ(sLFGMgr->GetRandomAndSeasonalDungeons(60, EXPANSION_CLASSIC).count(randomClassicEntry), 1u);

    // WotLK account at level 60: Random Classic stays capped at 58
    Player* wotlk60 = AddPlayer(9311, 60, EXPANSION_WRATH_OF_THE_LICH_KING);
    sLFGMgr->InitializeLockedDungeons(wotlk60, nullptr);
    lfg::LfgLockMap const& wotlk60Locks = sLFGMgr->GetLockedDungeons(wotlk60->GetGUID());
    ASSERT_EQ(wotlk60Locks.count(randomClassicEntry), 1u);
    EXPECT_EQ(wotlk60Locks.at(randomClassicEntry), uint32(lfg::LFG_LOCKSTATUS_TOO_HIGH_LEVEL));
    lfg::LfgDungeonSet const wotlk60Random =
        sLFGMgr->GetRandomAndSeasonalDungeons(60, EXPANSION_WRATH_OF_THE_LICH_KING);
    EXPECT_EQ(wotlk60Random.count(randomClassicEntry), 0u);

    // TBC-capped account at level 70: Random TBC (59..70) and Hellfire Ramparts (58..70) are unlocked
    Player* tbc70 = AddPlayer(9312, 70, EXPANSION_THE_BURNING_CRUSADE);
    sLFGMgr->InitializeLockedDungeons(tbc70, nullptr);
    lfg::LfgLockMap const& tbc70Locks = sLFGMgr->GetLockedDungeons(tbc70->GetGUID());
    EXPECT_EQ(tbc70Locks.count(randomTbcEntry), 0u);
    EXPECT_EQ(tbc70Locks.count(rampartsEntry), 0u);
    EXPECT_EQ(sLFGMgr->GetRandomAndSeasonalDungeons(70, EXPANSION_THE_BURNING_CRUSADE).count(randomTbcEntry), 1u);

    // Raised HardLevelMin overrides on Classic (Scholomance 57) and TBC (Hellfire Ramparts 58)
    Player* classic56 = AddPlayer(9313, 56, EXPANSION_CLASSIC);
    sLFGMgr->InitializeLockedDungeons(classic56, nullptr);
    lfg::LfgLockMap const& classic56Locks = sLFGMgr->GetLockedDungeons(classic56->GetGUID());
    ASSERT_EQ(classic56Locks.count(scholoEntry), 1u);
    EXPECT_EQ(classic56Locks.at(scholoEntry), uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL));

    Player* tbc57 = AddPlayer(9314, 57, EXPANSION_THE_BURNING_CRUSADE);
    sLFGMgr->InitializeLockedDungeons(tbc57, nullptr);
    lfg::LfgLockMap const& tbc57Locks = sLFGMgr->GetLockedDungeons(tbc57->GetGUID());
    ASSERT_EQ(tbc57Locks.count(rampartsEntry), 1u);
    EXPECT_EQ(tbc57Locks.at(rampartsEntry), uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL));
}

TEST_F(LFGRaidBrowserAndLevelsTest, RandomDungeonLockedAndOmittedWhenPoolIsLocked)
{
    uint32 const randomEntry = RegisterHeroicRandomPool();
    Player* player = AddPlayer(9320, 80);

    // Every pool dungeon is locked (mixed reasons): the random entry takes the most common reason and is not offered
    DungeonLockOverrideScript::Overrides[player->GetGUID()] =
    {
        { TEST_POOL_HEROIC_1, lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE },
        { TEST_POOL_HEROIC_2, lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE },
        { TEST_POOL_HEROIC_3, lfg::LFG_LOCKSTATUS_QUEST_NOT_COMPLETED }
    };

    RaidBrowserPacketCapture::Sent.clear();
    WorldPacket request(CMSG_LFD_PLAYER_LOCK_INFO_REQUEST, 0);
    player->GetSession()->HandleLfgPlayerLockInfoRequestOpcode(request);

    lfg::LfgLockMap const& lockedAll = sLFGMgr->GetLockedDungeons(player->GetGUID());
    ASSERT_EQ(lockedAll.count(randomEntry), 1u);
    EXPECT_EQ(lockedAll.at(randomEntry), uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE));

    std::vector<WorldPacket> playerInfoPackets = PacketsFor(player->GetGUID(), SMSG_LFG_PLAYER_INFO);
    ASSERT_EQ(playerInfoPackets.size(), 1u);
    std::set<uint32> offered;
    lfg::LfgLockMap packetLocks;
    ReadPlayerInfoPacket(playerInfoPackets[0], offered, packetLocks);
    EXPECT_EQ(offered.count(randomEntry), 0u);
    ASSERT_EQ(packetLocks.count(randomEntry), 1u);
    EXPECT_EQ(packetLocks.at(randomEntry), uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE));

    // One pool dungeon unlocked: the random entry is unlocked and offered again
    DungeonLockOverrideScript::Overrides[player->GetGUID()].erase(TEST_POOL_HEROIC_3);
    RaidBrowserPacketCapture::Sent.clear();
    player->GetSession()->HandleLfgPlayerLockInfoRequestOpcode(request);
    EXPECT_EQ(sLFGMgr->GetLockedDungeons(player->GetGUID()).count(randomEntry), 0u);

    playerInfoPackets = PacketsFor(player->GetGUID(), SMSG_LFG_PLAYER_INFO);
    ASSERT_EQ(playerInfoPackets.size(), 1u);
    ReadPlayerInfoPacket(playerInfoPackets[0], offered, packetLocks);
    EXPECT_EQ(offered.count(randomEntry), 1u);
    EXPECT_EQ(packetLocks.count(randomEntry), 0u);

    // Saved to every heroic: unlocked when AllowCompleted is enabled, locked when disabled
    DungeonLockOverrideScript::Overrides[player->GetGUID()] =
    {
        { TEST_POOL_HEROIC_1, lfg::LFG_LOCKSTATUS_RAID_LOCKED },
        { TEST_POOL_HEROIC_2, lfg::LFG_LOCKSTATUS_RAID_LOCKED },
        { TEST_POOL_HEROIC_3, lfg::LFG_LOCKSTATUS_RAID_LOCKED }
    };
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_LFG_ALLOW_COMPLETED)).WillByDefault(Return(true));
    sLFGMgr->InitializeLockedDungeons(player, nullptr);
    EXPECT_EQ(sLFGMgr->GetLockedDungeons(player->GetGUID()).count(randomEntry), 0u);

    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_LFG_ALLOW_COMPLETED)).WillByDefault(Return(false));
    sLFGMgr->InitializeLockedDungeons(player, nullptr);
    lfg::LfgLockMap const& savedLocks = sLFGMgr->GetLockedDungeons(player->GetGUID());
    ASSERT_EQ(savedLocks.count(randomEntry), 1u);
    EXPECT_EQ(savedLocks.at(randomEntry), uint32(lfg::LFG_LOCKSTATUS_RAID_LOCKED));

    // Level lock on the random entry itself is preserved instead of overwritten by pool locks
    Player* lowLevel = AddPlayer(9321, 75);
    DungeonLockOverrideScript::Overrides[lowLevel->GetGUID()] =
    {
        { TEST_POOL_HEROIC_1, lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE },
        { TEST_POOL_HEROIC_2, lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE },
        { TEST_POOL_HEROIC_3, lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE }
    };
    sLFGMgr->InitializeLockedDungeons(lowLevel, nullptr);
    lfg::LfgLockMap const& lowLevelLocks = sLFGMgr->GetLockedDungeons(lowLevel->GetGUID());
    ASSERT_EQ(lowLevelLocks.count(randomEntry), 1u);
    EXPECT_EQ(lowLevelLocks.at(randomEntry), uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL));
}

TEST_F(LFGRaidBrowserAndLevelsTest, PartyLockInfoReportsLockedRandomDungeonForIneligibleMember)
{
    uint32 const randomEntry = RegisterHeroicRandomPool();
    Player* leader = AddPlayer(9330, 80);
    Player* member = AddPlayer(9331, 80);
    AddGroup(9330, { leader, member });

    DungeonLockOverrideScript::Overrides[member->GetGUID()] =
    {
        { TEST_POOL_HEROIC_1, lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE },
        { TEST_POOL_HEROIC_2, lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE },
        { TEST_POOL_HEROIC_3, lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE }
    };

    RaidBrowserPacketCapture::Sent.clear();
    WorldPacket request(CMSG_LFD_PARTY_LOCK_INFO_REQUEST, 0);
    leader->GetSession()->HandleLfgPartyLockInfoRequestOpcode(request);

    std::vector<WorldPacket> partyInfoPackets = PacketsFor(leader->GetGUID(), SMSG_LFG_PARTY_INFO);
    ASSERT_EQ(partyInfoPackets.size(), 1u);
    WorldPacket pkt = partyInfoPackets[0];
    pkt.rpos(0);

    uint8 memberCount = 0;
    pkt >> memberCount;
    ASSERT_EQ(memberCount, 1u);

    ObjectGuid memberGuid;
    uint32 lockCount = 0;
    pkt >> memberGuid >> lockCount;
    EXPECT_EQ(memberGuid, member->GetGUID());

    lfg::LfgLockMap memberLocks;
    for (uint32 i = 0; i < lockCount; ++i)
    {
        uint32 entry = 0;
        uint32 reason = 0;
        pkt >> entry >> reason;
        memberLocks[entry] = reason;
    }

    ASSERT_EQ(memberLocks.count(randomEntry), 1u);
    EXPECT_EQ(memberLocks.at(randomEntry), uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE));
}

TEST_F(LFGRaidBrowserAndLevelsTest, SavedHeroicKeepsTheReasonThatClosesIt)
{
    uint32 const randomEntry = RegisterHeroicRandomPool();
    uint32 const savedMap = DungeonData(TEST_POOL_HEROIC_1).map;
    uint32 const savedEntry = DungeonData(TEST_POOL_HEROIC_1).Entry();
    Player* player = AddPlayer(9340, 80);
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_LFG_ALLOW_COMPLETED)).WillByDefault(Return(true));

    MapDifficultyMap const oldDifficulties = sMapDifficultyMap;
    sMapDifficultyMap[MAKE_PAIR32(savedMap, DUNGEON_DIFFICULTY_HEROIC)] = MapDifficulty(DAY, 5, false);
    auto* map = new MapEntry{};
    map->MapID = savedMap;
    map->map_type = MAP_INSTANCE;
    sMapStore.SetEntry(savedMap, map);
    InstanceSave* save = sInstanceSaveMgr->AddInstanceSave(savedMap, 95010, DUNGEON_DIFFICULTY_HEROIC, true);
    ASSERT_NE(save, nullptr);
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(player->GetGUID());
    sInstanceSaveMgr->PlayerBindToInstance(player->GetGUID(), save, true);

    // Only the save is in the way: the heroic is closed, the random dungeon is not
    sLFGMgr->InitializeLockedDungeons(player, nullptr);
    lfg::LfgLockMap locks = sLFGMgr->GetLockedDungeons(player->GetGUID());
    ASSERT_EQ(locks.count(savedEntry), 1u);
    EXPECT_EQ(locks.at(savedEntry), uint32(lfg::LFG_LOCKSTATUS_RAID_LOCKED));
    EXPECT_EQ(locks.count(randomEntry), 0u);

    // The player may not enter any heroic, saved or not: the random dungeon is closed too
    for (uint32 id : { TEST_POOL_HEROIC_1, TEST_POOL_HEROIC_2, TEST_POOL_HEROIC_3 })
        DungeonData(id).minlevel = 81;

    sLFGMgr->InitializeLockedDungeons(player, nullptr);
    locks = sLFGMgr->GetLockedDungeons(player->GetGUID());
    ASSERT_EQ(locks.count(savedEntry), 1u);
    EXPECT_EQ(locks.at(savedEntry), uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL));
    ASSERT_EQ(locks.count(randomEntry), 1u);
    EXPECT_EQ(locks.at(randomEntry), uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL));

    sInstanceSaveMgr->PlayerUnbindInstance(player->GetGUID(), savedMap, DUNGEON_DIFFICULTY_HEROIC, false);
    sMapStore.SetEntry(savedMap, nullptr);
    sMapDifficultyMap = oldDifficulties;
    while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
        delete operation;
}

TEST_F(LFGRaidBrowserAndLevelsTest, PartyLockInfoUsesOriginalGroupInBattlegroundRaid)
{
    uint32 const dungeonEntry = AddLockDungeon(TEST_LOCK_DUNGEON, 80, 80);
    Player* player = AddPlayer(9321, 80);
    Player* partyMate = AddPlayer(9322, 70);
    Player* bgStranger = AddPlayer(9323, 70);
    AddGroup(9320, { player, partyMate });
    AddBattlegroundRaid(9324, { bgStranger, player });

    WorldPacket request(CMSG_LFD_PARTY_LOCK_INFO_REQUEST, 0);

    // Player in a battleground raid gets locks of their own party, not the raid strangers
    RaidBrowserPacketCapture::Sent.clear();
    player->GetSession()->HandleLfgPartyLockInfoRequestOpcode(request);

    std::vector<WorldPacket> packets = PacketsFor(player->GetGUID(), SMSG_LFG_PARTY_INFO);
    ASSERT_EQ(packets.size(), 1u);
    uint8 memberCount = 0;
    ObjectGuid memberGuid;
    uint32 lockCount = 0;
    uint32 lockedEntry = 0;
    uint32 lockStatus = 0;
    packets[0] >> memberCount;
    ASSERT_EQ(memberCount, 1u);
    packets[0] >> memberGuid >> lockCount;
    EXPECT_EQ(memberGuid, partyMate->GetGUID());
    ASSERT_EQ(lockCount, 1u);
    packets[0] >> lockedEntry >> lockStatus;
    EXPECT_EQ(lockedEntry, dungeonEntry);
    EXPECT_EQ(lockStatus, uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL));
    EXPECT_EQ(packets[0].rpos(), packets[0].size());

    // Solo player in the same battleground raid gets an empty list
    RaidBrowserPacketCapture::Sent.clear();
    bgStranger->GetSession()->HandleLfgPartyLockInfoRequestOpcode(request);

    packets = PacketsFor(bgStranger->GetGUID(), SMSG_LFG_PARTY_INFO);
    ASSERT_EQ(packets.size(), 1u);
    EXPECT_EQ(packets[0].size(), 1u);
    EXPECT_EQ(packets[0].read<uint8>(0), 0u);
}

TEST_F(LFGRaidBrowserAndLevelsTest, PartyLockInfoSendsEmptyListWithoutGroup)
{
    Player* solo = AddPlayer(9330, 80);
    WorldPacket request(CMSG_LFD_PARTY_LOCK_INFO_REQUEST, 0);

    RaidBrowserPacketCapture::Sent.clear();
    solo->GetSession()->HandleLfgPartyLockInfoRequestOpcode(request);

    std::vector<WorldPacket> packets = PacketsFor(solo->GetGUID(), SMSG_LFG_PARTY_INFO);
    ASSERT_EQ(packets.size(), 1u);
    EXPECT_EQ(packets[0].size(), 1u);
    EXPECT_EQ(packets[0].read<uint8>(0), 0u);
}

TEST_F(LFGRaidBrowserAndLevelsTest, BattlegroundRaidMembersGetBgErrorOnDungeonJoin)
{
    uint32 const dungeonEntry = AddJoinDbcDungeon(TEST_BG_JOIN_DUNGEON, lfg::LFG_TYPE_DUNGEON);
    uint32 const randomEntry = AddJoinDbcDungeon(TEST_BG_JOIN_RANDOM, lfg::LFG_TYPE_RANDOM);
    uint32 const raidEntry = AddJoinDbcDungeon(TEST_BG_JOIN_RAID, lfg::LFG_TYPE_RAID);

    Player* bgLeader = AddPlayer(9350, 80);
    Player* bgMember = AddPlayer(9351, 80);
    AddBattlegroundRaid(9350, { bgLeader, bgMember });
    bgLeader->SetBattlegroundId(1, BATTLEGROUND_WS, 0, false, false, TEAM_ALLIANCE);
    bgMember->SetBattlegroundId(1, BATTLEGROUND_WS, 0, false, false, TEAM_ALLIANCE);

    RaidBrowserPacketCapture::Sent.clear();
    SendLfgJoin(bgLeader, dungeonEntry);
    std::vector<WorldPacket> packets = PacketsFor(bgLeader->GetGUID(), SMSG_LFG_JOIN_RESULT);
    ASSERT_EQ(packets.size(), 1u);
    uint32 result = 0;
    uint32 state = 0;
    packets[0] >> result >> state;
    EXPECT_EQ(result, uint32(lfg::LFG_JOIN_USING_BG_SYSTEM));
    EXPECT_EQ(state, 0u);
    EXPECT_EQ(packets[0].rpos(), packets[0].size());
    EXPECT_EQ(sLFGMgr->GetState(bgLeader->GetGUID()), lfg::LFG_STATE_NONE);

    RaidBrowserPacketCapture::Sent.clear();
    SendLfgJoin(bgMember, randomEntry);
    packets = PacketsFor(bgMember->GetGUID(), SMSG_LFG_JOIN_RESULT);
    ASSERT_EQ(packets.size(), 1u);
    packets[0] >> result >> state;
    EXPECT_EQ(result, uint32(lfg::LFG_JOIN_USING_BG_SYSTEM));
    EXPECT_EQ(state, 0u);
    EXPECT_EQ(packets[0].rpos(), packets[0].size());
    EXPECT_EQ(sLFGMgr->GetState(bgMember->GetGUID()), lfg::LFG_STATE_NONE);

    RaidBrowserPacketCapture::Sent.clear();
    SendLfgJoin(bgLeader, raidEntry);
    EXPECT_TRUE(PacketsFor(bgLeader->GetGUID(), SMSG_LFG_JOIN_RESULT).empty());
    EXPECT_EQ(sLFGMgr->GetState(bgLeader->GetGUID()), lfg::LFG_STATE_NONE);
}

TEST_F(LFGRaidBrowserAndLevelsTest, PartyJoinResultLockListKeepsDungeonTypeByte)
{
    uint32 const dungeonEntry = AddLockDungeon(TEST_LOCK_DUNGEON, 80, 80, lfg::LFG_TYPE_DUNGEON);
    uint32 const heroicEntry = AddLockDungeon(TEST_HEROIC_LOCK_DUNGEON, 80, 80, lfg::LFG_TYPE_HEROIC);

    Player* leader = AddPlayer(9360, 80);
    Player* member = AddPlayer(9361, 70);
    AddGroup(9360, { leader, member });
    sLFGMgr->InitializeLockedDungeons(leader);
    sLFGMgr->InitializeLockedDungeons(member);

    lfg::LfgDungeonSet dungeons{ TEST_LOCK_DUNGEON, TEST_HEROIC_LOCK_DUNGEON };
    RaidBrowserPacketCapture::Sent.clear();
    sLFGMgr->JoinLfg(leader, lfg::PLAYER_ROLE_DAMAGE, dungeons, "");

    std::vector<WorldPacket> packets = PacketsFor(leader->GetGUID(), SMSG_LFG_JOIN_RESULT);
    ASSERT_EQ(packets.size(), 1u);

    uint32 result = 0;
    uint32 state = 0;
    uint8 memberCount = 0;
    ObjectGuid memberGuid;
    uint32 lockCount = 0;
    packets[0] >> result >> state >> memberCount;
    EXPECT_EQ(result, uint32(lfg::LFG_JOIN_PARTY_NOT_MEET_REQS));
    EXPECT_EQ(state, 0u);
    ASSERT_EQ(memberCount, 1u);
    packets[0] >> memberGuid >> lockCount;
    EXPECT_EQ(memberGuid, member->GetGUID());
    ASSERT_EQ(lockCount, 2u);

    lfg::LfgLockMap memberLocks;
    for (uint32 i = 0; i < lockCount; ++i)
    {
        uint32 entry = 0;
        uint32 reason = 0;
        packets[0] >> entry >> reason;
        memberLocks[entry] = reason;
    }

    ASSERT_EQ(memberLocks.count(dungeonEntry), 1u);
    EXPECT_EQ(memberLocks.at(dungeonEntry), uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL));
    ASSERT_EQ(memberLocks.count(heroicEntry), 1u);
    EXPECT_EQ(memberLocks.at(heroicEntry), uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL));
    EXPECT_EQ(packets[0].rpos(), packets[0].size());
}

TEST_F(LFGRaidBrowserAndLevelsTest, StatusAnswerClearsActiveDungeonAndKeepsActiveQueueStates)
{
    AddLockDungeon(TEST_LOCK_DUNGEON, 1, 80);
    Player* leader = AddPlayer(9350, 80);
    Player* member = AddPlayer(9351, 80);
    AddGroup(9350, { leader, member }, GROUPTYPE_LFG);
    Player* solo = AddPlayer(9352, 80);

    lfg::LfgDungeonSet const selected{ TEST_LOCK_DUNGEON };
    SetSelected(leader->GetGUID(), selected);
    sLFGMgr->SetComment(leader->GetGUID(), "group note");
    SetSelected(solo->GetGUID(), selected);
    sLFGMgr->SetComment(solo->GetGUID(), "solo note");

    WorldPacket statusReq(CMSG_LFG_GET_STATUS, 0);

    // Active dungeon and vote-kick states are not queued, so status answers report empty slots and join = 0
    for (lfg::LfgState inactiveState : { lfg::LFG_STATE_DUNGEON, lfg::LFG_STATE_BOOT })
    {
        SetLfgState(leader->GetGUID(), inactiveState);
        RaidBrowserPacketCapture::Sent.clear();
        leader->GetSession()->HandleLfgGetStatus(statusReq);

        std::vector<WorldPacket> partyPackets = PacketsFor(leader->GetGUID(), SMSG_LFG_UPDATE_PARTY);
        ASSERT_EQ(partyPackets.size(), 1u);
        ParsedLfgUpdate status = ReadLfgUpdate(partyPackets[0], true);
        EXPECT_EQ(status.UpdateType, uint8(lfg::LFG_UPDATETYPE_UPDATE_STATUS));
        EXPECT_EQ(status.Joined, 0u);

        RaidBrowserPacketCapture::Sent.clear();
        leader->GetSession()->SendLfgUpdateParty(
            lfg::LfgUpdateData(lfg::LFG_UPDATETYPE_UPDATE_STATUS, inactiveState, selected));
        partyPackets = PacketsFor(leader->GetGUID(), SMSG_LFG_UPDATE_PARTY);
        ASSERT_EQ(partyPackets.size(), 1u);
        ParsedLfgUpdate direct = ReadLfgUpdate(partyPackets[0], true);
        EXPECT_EQ(direct.LfgJoined, 0u);
        EXPECT_EQ(direct.Queued, 0u);
    }

    // Active queue states survive a loading screen with their dungeons, flags and comment intact
    SetLfgState(leader->GetGUID(), lfg::LFG_STATE_ROLECHECK);
    RaidBrowserPacketCapture::Sent.clear();
    leader->GetSession()->HandleLfgGetStatus(statusReq);
    std::vector<WorldPacket> roleCheckPackets = PacketsFor(leader->GetGUID(), SMSG_LFG_UPDATE_PARTY);
    ASSERT_EQ(roleCheckPackets.size(), 1u);
    ParsedLfgUpdate roleCheck = ReadLfgUpdate(roleCheckPackets[0], true);
    EXPECT_EQ(roleCheck.Joined, 1u);
    EXPECT_EQ(roleCheck.LfgJoined, 0u);
    EXPECT_EQ(roleCheck.Queued, 0u);
    EXPECT_EQ(roleCheck.Dungeons, selected);
    EXPECT_EQ(roleCheck.Comment, "group note");

    SetLfgState(leader->GetGUID(), lfg::LFG_STATE_QUEUED);
    RaidBrowserPacketCapture::Sent.clear();
    leader->GetSession()->HandleLfgGetStatus(statusReq);
    std::vector<WorldPacket> queuedPartyPackets = PacketsFor(leader->GetGUID(), SMSG_LFG_UPDATE_PARTY);
    ASSERT_EQ(queuedPartyPackets.size(), 1u);
    ParsedLfgUpdate queuedParty = ReadLfgUpdate(queuedPartyPackets[0], true);
    EXPECT_EQ(queuedParty.Joined, 1u);
    EXPECT_EQ(queuedParty.LfgJoined, 1u);
    EXPECT_EQ(queuedParty.Queued, 1u);
    EXPECT_EQ(queuedParty.Dungeons, selected);
    EXPECT_EQ(queuedParty.Comment, "group note");

    SetLfgState(leader->GetGUID(), lfg::LFG_STATE_PROPOSAL);
    RaidBrowserPacketCapture::Sent.clear();
    leader->GetSession()->HandleLfgGetStatus(statusReq);
    std::vector<WorldPacket> proposalPartyPackets = PacketsFor(leader->GetGUID(), SMSG_LFG_UPDATE_PARTY);
    ASSERT_EQ(proposalPartyPackets.size(), 1u);
    ParsedLfgUpdate proposalParty = ReadLfgUpdate(proposalPartyPackets[0], true);
    EXPECT_EQ(proposalParty.Joined, 1u);
    EXPECT_EQ(proposalParty.LfgJoined, 1u);
    EXPECT_EQ(proposalParty.Queued, 0u);
    EXPECT_EQ(proposalParty.Dungeons, selected);
    EXPECT_EQ(proposalParty.Comment, "group note");

    SetLfgState(solo->GetGUID(), lfg::LFG_STATE_QUEUED);
    RaidBrowserPacketCapture::Sent.clear();
    solo->GetSession()->HandleLfgGetStatus(statusReq);
    std::vector<WorldPacket> queuedSoloPackets = PacketsFor(solo->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(queuedSoloPackets.size(), 1u);
    ParsedLfgUpdate queuedSolo = ReadLfgUpdate(queuedSoloPackets[0], false);
    EXPECT_EQ(queuedSolo.Joined, 1u);
    EXPECT_EQ(queuedSolo.Queued, 1u);
    EXPECT_EQ(queuedSolo.Dungeons, selected);
    EXPECT_EQ(queuedSolo.Comment, "solo note");

    SetLfgState(solo->GetGUID(), lfg::LFG_STATE_PROPOSAL);
    RaidBrowserPacketCapture::Sent.clear();
    solo->GetSession()->HandleLfgGetStatus(statusReq);
    std::vector<WorldPacket> proposalSoloPackets = PacketsFor(solo->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(proposalSoloPackets.size(), 1u);
    ParsedLfgUpdate proposalSolo = ReadLfgUpdate(proposalSoloPackets[0], false);
    EXPECT_EQ(proposalSolo.Joined, 1u);
    EXPECT_EQ(proposalSolo.Queued, 0u);
    EXPECT_EQ(proposalSolo.Dungeons, selected);
    EXPECT_EQ(proposalSolo.Comment, "solo note");
}

TEST_F(LFGRaidBrowserAndLevelsTest, StatusAnswerKeepsRaidBrowserListingAndComment)
{
    WorldPacket statusReq(CMSG_LFG_GET_STATUS, 0);
    lfg::LfgDungeonSet raids{ TEST_RAID_DUNGEON };

    // Solo Horde listing (even when LFG team is remapped) keeps listed raid and comment across status queries
    Player* solo = AddPlayer(9355, 80);
    solo->setTeamId(TEAM_HORDE);
    solo->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);
    sLFGMgr->SetTeam(solo->GetGUID(), TEAM_ALLIANCE);
    sLFGMgr->JoinLfg(solo, lfg::PLAYER_ROLE_DAMAGE, raids, "LFR solo note");

    RaidBrowserPacketCapture::Sent.clear();
    solo->GetSession()->HandleLfgGetStatus(statusReq);

    std::vector<WorldPacket> soloPlayer = PacketsFor(solo->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    std::vector<WorldPacket> soloParty = PacketsFor(solo->GetGUID(), SMSG_LFG_UPDATE_PARTY);
    ASSERT_EQ(soloPlayer.size(), 1u);
    ASSERT_EQ(soloParty.size(), 1u);
    ParsedLfgUpdate soloStatus = ReadLfgUpdate(soloPlayer[0], false);
    EXPECT_EQ(soloStatus.UpdateType, uint8(lfg::LFG_UPDATETYPE_UPDATE_STATUS));
    EXPECT_EQ(soloStatus.Joined, 1u);
    EXPECT_EQ(soloStatus.Queued, 0u);
    EXPECT_EQ(soloStatus.Dungeons, raids);
    EXPECT_EQ(soloStatus.Comment, "LFR solo note");
    EXPECT_EQ(ReadLfgUpdate(soloParty[0], true).Joined, 0u);

    WorldPacket setComment(CMSG_SET_LFG_COMMENT);
    setComment << std::string("LFR updated note");
    solo->GetSession()->HandleLfgSetCommentOpcode(setComment);

    RaidBrowserPacketCapture::Sent.clear();
    solo->GetSession()->HandleLfgGetStatus(statusReq);
    soloPlayer = PacketsFor(solo->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(soloPlayer.size(), 1u);
    EXPECT_EQ(ReadLfgUpdate(soloPlayer[0], false).Comment, "LFR updated note");

    // Party leader listing keeps listed raid, join = 1, queued = 0 and comment on the party update
    Player* leader = AddPlayer(9356, 80);
    Player* member = AddPlayer(9357, 80);
    AddGroup(9356, { leader, member });
    sLFGMgr->JoinLfg(leader, lfg::PLAYER_ROLE_LEADER, raids, "LFR party note");

    RaidBrowserPacketCapture::Sent.clear();
    leader->GetSession()->HandleLfgGetStatus(statusReq);

    std::vector<WorldPacket> grpParty = PacketsFor(leader->GetGUID(), SMSG_LFG_UPDATE_PARTY);
    std::vector<WorldPacket> grpPlayer = PacketsFor(leader->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(grpParty.size(), 1u);
    ASSERT_EQ(grpPlayer.size(), 1u);
    ParsedLfgUpdate grpStatus = ReadLfgUpdate(grpParty[0], true);
    EXPECT_EQ(grpStatus.UpdateType, uint8(lfg::LFG_UPDATETYPE_UPDATE_STATUS));
    EXPECT_EQ(grpStatus.Joined, 1u);
    EXPECT_EQ(grpStatus.LfgJoined, 1u);
    EXPECT_EQ(grpStatus.Queued, 0u);
    EXPECT_EQ(grpStatus.Dungeons, raids);
    EXPECT_EQ(grpStatus.Comment, "LFR party note");
    EXPECT_EQ(ReadLfgUpdate(grpPlayer[0], false).Joined, 0u);
}

TEST_F(LFGRaidBrowserAndLevelsTest, LonePlayerInDungeonFinderGroupReceivesPlayerUpdates)
{
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
    AddLockDungeon(TEST_LOCK_DUNGEON, 1, 80);

    Player* lone = AddPlayer(9360, 80);
    lone->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
    sLFGMgr->SetTeam(lone->GetGUID(), TEAM_ALLIANCE);
    Group* lfgGroup = AddGroup(9360, { lone }, GROUPTYPE_LFG);
    sLFGMgr->SetDungeon(lfgGroup->GetGUID(), TEST_LOCK_DUNGEON);
    SetLfgState(lfgGroup->GetGUID(), lfg::LFG_STATE_DUNGEON);
    SetLfgState(lone->GetGUID(), lfg::LFG_STATE_DUNGEON);
    SetSelected(lone->GetGUID(), { TEST_LOCK_DUNGEON });

    // Queuing while alone in a non-raid LFG group sends player updates, never party updates
    lfg::LfgDungeonSet dungeons{ TEST_LOCK_DUNGEON };
    RaidBrowserPacketCapture::Sent.clear();
    sLFGMgr->JoinLfg(lone, lfg::PLAYER_ROLE_HEALER, dungeons, "");

    EXPECT_TRUE(PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PARTY).empty());
    std::vector<WorldPacket> joinUpdates = PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(joinUpdates.size(), 2u);
    EXPECT_EQ(ReadLfgUpdate(joinUpdates[0], false).UpdateType, uint8(lfg::LFG_UPDATETYPE_JOIN_QUEUE));
    ParsedLfgUpdate added = ReadLfgUpdate(joinUpdates[1], false);
    EXPECT_EQ(added.UpdateType, uint8(lfg::LFG_UPDATETYPE_ADDED_TO_QUEUE));
    EXPECT_EQ(added.Joined, 1u);
    EXPECT_EQ(added.Queued, 1u);
    EXPECT_EQ(added.Dungeons, dungeons);

    // Status request while queued reports the queue on the player update
    WorldPacket statusReq(CMSG_LFG_GET_STATUS, 0);
    RaidBrowserPacketCapture::Sent.clear();
    lone->GetSession()->HandleLfgGetStatus(statusReq);
    std::vector<WorldPacket> statusPlayer = PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    std::vector<WorldPacket> statusParty = PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PARTY);
    ASSERT_EQ(statusPlayer.size(), 1u);
    ASSERT_EQ(statusParty.size(), 1u);
    EXPECT_EQ(ReadLfgUpdate(statusPlayer[0], false).Joined, 1u);
    EXPECT_EQ(ReadLfgUpdate(statusPlayer[0], false).Queued, 1u);
    EXPECT_EQ(ReadLfgUpdate(statusParty[0], true).Joined, 0u);

    // Leaving the queue ends the player status and the party status, the group may have had more members
    RaidBrowserPacketCapture::Sent.clear();
    sLFGMgr->LeaveLfg(lfgGroup->GetGUID());
    EXPECT_EQ(PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PARTY).size(), 1u);
    std::vector<WorldPacket> leaveUpdates = PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(leaveUpdates.size(), 1u);
    EXPECT_EQ(ReadLfgUpdate(leaveUpdates[0], false).UpdateType, uint8(lfg::LFG_UPDATETYPE_REMOVED_FROM_QUEUE));

    // A proposal begins on the player update; decline, accept and disband end both
    lfg::LfgProposal declinedProp(TEST_LOCK_DUNGEON);
    declinedProp.isNew = false;
    declinedProp.group = lfgGroup->GetGUID();
    declinedProp.leader = lone->GetGUID();
    declinedProp.queues = lfg::Lfg5Guids(lfgGroup->GetGUID());
    lfg::LfgProposalPlayer& declMember = declinedProp.players[lone->GetGUID()];
    declMember.role = lfg::PLAYER_ROLE_HEALER;
    declMember.accept = lfg::LFG_ANSWER_DENY;
    declMember.group = lfgGroup->GetGUID();
    uint32 const declinedId = sLFGMgr->AddProposal(declinedProp);

    RaidBrowserPacketCapture::Sent.clear();
    sLFGMgr->Update(0, 2);
    EXPECT_TRUE(PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PARTY).empty());
    std::vector<WorldPacket> beginUpdates = PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(beginUpdates.size(), 1u);
    EXPECT_EQ(ReadLfgUpdate(beginUpdates[0], false).UpdateType, uint8(lfg::LFG_UPDATETYPE_PROPOSAL_BEGIN));

    RaidBrowserPacketCapture::Sent.clear();
    RemoveTestProposal(declinedId, lfg::LFG_UPDATETYPE_PROPOSAL_DECLINED);
    EXPECT_EQ(PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PARTY).size(), 1u);
    std::vector<WorldPacket> declineUpdates = PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(declineUpdates.size(), 1u);
    EXPECT_EQ(ReadLfgUpdate(declineUpdates[0], false).UpdateType, uint8(lfg::LFG_UPDATETYPE_PROPOSAL_DECLINED));

    lfg::LfgProposal acceptProp(TEST_LOCK_DUNGEON);
    acceptProp.isNew = false;
    acceptProp.group = lfgGroup->GetGUID();
    acceptProp.leader = lone->GetGUID();
    acceptProp.queues = lfg::Lfg5Guids(lfgGroup->GetGUID());
    lfg::LfgProposalPlayer& acceptMember = acceptProp.players[lone->GetGUID()];
    acceptMember.role = lfg::PLAYER_ROLE_HEALER;
    acceptMember.accept = lfg::LFG_ANSWER_PENDING;
    acceptMember.group = lfgGroup->GetGUID();
    uint32 const acceptId = sLFGMgr->AddProposal(acceptProp);

    RaidBrowserPacketCapture::Sent.clear();
    sLFGMgr->UpdateProposal(acceptId, lone->GetGUID(), true);
    std::vector<WorldPacket> acceptPlayer = PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    std::vector<WorldPacket> acceptParty = PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PARTY);
    ASSERT_EQ(acceptPlayer.size(), 2u);
    EXPECT_EQ(ReadLfgUpdate(acceptPlayer[0], false).UpdateType, uint8(lfg::LFG_UPDATETYPE_GROUP_FOUND));
    EXPECT_EQ(ReadLfgUpdate(acceptPlayer[1], false).UpdateType, uint8(lfg::LFG_UPDATETYPE_REMOVED_FROM_QUEUE));
    ASSERT_EQ(acceptParty.size(), 2u);
    EXPECT_EQ(ReadLfgUpdate(acceptParty[1], true).UpdateType, uint8(lfg::LFG_UPDATETYPE_REMOVED_FROM_QUEUE));

    RaidBrowserPacketCapture::Sent.clear();
    sLFGMgr->RemoveGroupData(lfgGroup->GetGUID());
    EXPECT_EQ(PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PARTY).size(), 1u);
    std::vector<WorldPacket> disbandUpdates = PacketsFor(lone->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(disbandUpdates.size(), 1u);
    EXPECT_EQ(ReadLfgUpdate(disbandUpdates[0], false).UpdateType, uint8(lfg::LFG_UPDATETYPE_REMOVED_FROM_QUEUE));

    // A 1-member raid group still receives party updates
    Player* raidSolo = AddPlayer(9361, 80);
    AddGroup(9361, { raidSolo }, GROUPTYPE_RAID);
    lfg::LfgDungeonSet raids{ TEST_RAID_DUNGEON };
    sLFGMgr->JoinLfg(raidSolo, lfg::PLAYER_ROLE_LEADER, raids, "Solo raid");

    RaidBrowserPacketCapture::Sent.clear();
    raidSolo->GetSession()->HandleLfgGetStatus(statusReq);
    std::vector<WorldPacket> raidParty = PacketsFor(raidSolo->GetGUID(), SMSG_LFG_UPDATE_PARTY);
    std::vector<WorldPacket> raidPlayer = PacketsFor(raidSolo->GetGUID(), SMSG_LFG_UPDATE_PLAYER);
    ASSERT_EQ(raidParty.size(), 1u);
    ASSERT_EQ(raidPlayer.size(), 1u);
    ParsedLfgUpdate raidStatus = ReadLfgUpdate(raidParty[0], true);
    EXPECT_EQ(raidStatus.Joined, 1u);
    EXPECT_EQ(raidStatus.LfgJoined, 1u);
    EXPECT_EQ(raidStatus.Dungeons, raids);
    EXPECT_EQ(raidStatus.Comment, "Solo raid");
    EXPECT_EQ(ReadLfgUpdate(raidPlayer[0], false).Joined, 0u);
}
