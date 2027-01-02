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

// Game headers first: IntegrationTestFixture.h brings in testing::Field and testing::Optional
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SQLOperation.h"
#include "TestPlayer.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "WorldSessionMgr.h"
#include "IntegrationTestFixture.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace
{
struct RosterMemberInfo
{
    std::string Name;
    uint8 Gender = 0;
    int32 RankId = 0;
};

struct CapturedSyncPacket
{
    WorldSession* Session = nullptr;
    uint16 Opcode = 0;
    ObjectGuid InvalidatedGuid;
    std::string GuildMemberNameAtInvalidate;
    uint8 GuildMemberGenderAtInvalidate = 0;
    std::string NewLeaderName;
    std::unordered_map<ObjectGuid, std::string> GroupMemberNames;
    std::unordered_map<ObjectGuid, RosterMemberInfo> GuildRoster;
};

std::unordered_map<ObjectGuid, RosterMemberInfo> ParseGuildRoster(WorldPacket const& packet)
{
    WorldPacket copy(packet);
    uint32 memberCount = 0;
    std::string motd;
    std::string infoText;
    uint32 rankCount = 0;
    copy >> memberCount >> motd >> infoText >> rankCount;

    for (uint32 i = 0; i < rankCount; ++i)
    {
        uint32 flags = 0;
        uint32 goldLimit = 0;
        copy >> flags >> goldLimit;
        for (uint8 tab = 0; tab < GUILD_BANK_MAX_TABS; ++tab)
        {
            uint32 tabFlags = 0;
            uint32 tabSlots = 0;
            copy >> tabFlags >> tabSlots;
        }
    }

    std::unordered_map<ObjectGuid, RosterMemberInfo> roster;
    for (uint32 i = 0; i < memberCount; ++i)
    {
        ObjectGuid guid;
        uint8 status = 0;
        std::string name;
        int32 rankId = 0;
        uint8 level = 0;
        uint8 classId = 0;
        uint8 gender = 0;
        int32 areaId = 0;
        copy >> guid >> status >> name >> rankId >> level >> classId >> gender >> areaId;
        if (!status)
        {
            float lastSave = 0.0f;
            copy >> lastSave;
        }

        std::string note;
        std::string officerNote;
        copy >> note >> officerNote;

        RosterMemberInfo info;
        info.Name = std::move(name);
        info.Gender = gender;
        info.RankId = rankId;
        roster.emplace(guid, std::move(info));
    }

    return roster;
}

std::unordered_map<ObjectGuid, std::string> ParseGroupListNames(WorldPacket const& packet)
{
    WorldPacket copy(packet);
    uint8 groupType = 0;
    uint8 ownSubgroup = 0;
    uint8 flags = 0;
    uint8 roles = 0;
    ObjectGuid groupGuid;
    uint32 counter = 0;
    uint32 otherCount = 0;
    copy >> groupType >> ownSubgroup >> flags >> roles;
    if (groupType & GROUPTYPE_LFG)
    {
        uint8 lfgStatus = 0;
        uint32 lfgDungeon = 0;
        copy >> lfgStatus >> lfgDungeon;
    }

    copy >> groupGuid >> counter >> otherCount;

    std::unordered_map<ObjectGuid, std::string> names;
    for (uint32 i = 0; i < otherCount; ++i)
    {
        std::string memberName;
        ObjectGuid memberGuid;
        uint8 onlineState = 0;
        uint8 subgroup = 0;
        uint8 memberFlags = 0;
        uint8 memberRoles = 0;
        copy >> memberName >> memberGuid >> onlineState >> subgroup >> memberFlags >> memberRoles;
        names.emplace(memberGuid, std::move(memberName));
    }

    return names;
}

class MemberSyncPacketCapture : public ServerScript
{
public:
    MemberSyncPacketCapture() : ServerScript("CharacterCacheMemberSyncCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_INVALIDATE_PLAYER
            && opcode != SMSG_GUILD_ROSTER
            && opcode != SMSG_GROUP_LIST
            && opcode != SMSG_GROUP_SET_LEADER)
            return;

        CapturedSyncPacket entry;
        entry.Session = session;
        entry.Opcode = opcode;

        if (opcode == SMSG_INVALIDATE_PLAYER)
        {
            WorldPacket copy(packet);
            copy >> entry.InvalidatedGuid;

            if (ObservedGuild)
                if (Guild::Member const* member = ObservedGuild->GetMember(entry.InvalidatedGuid))
                {
                    entry.GuildMemberNameAtInvalidate = member->GetName();
                    entry.GuildMemberGenderAtInvalidate = member->GetGender();
                }
        }
        else if (opcode == SMSG_GUILD_ROSTER)
            entry.GuildRoster = ParseGuildRoster(packet);
        else if (opcode == SMSG_GROUP_LIST)
            entry.GroupMemberNames = ParseGroupListNames(packet);
        else if (opcode == SMSG_GROUP_SET_LEADER)
        {
            WorldPacket copy(packet);
            copy >> entry.NewLeaderName;
        }

        Packets.push_back(std::move(entry));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MemberSyncPacketCapture();
    }

    static std::vector<CapturedSyncPacket> ForSession(WorldSession const* session)
    {
        std::vector<CapturedSyncPacket> out;
        for (CapturedSyncPacket const& pkt : Packets)
            if (pkt.Session == session)
                out.push_back(pkt);

        return out;
    }

    static std::vector<CapturedSyncPacket> ForSession(WorldSession const* session, uint16 opcode)
    {
        std::vector<CapturedSyncPacket> out;
        for (CapturedSyncPacket const& pkt : Packets)
            if (pkt.Session == session && pkt.Opcode == opcode)
                out.push_back(pkt);

        return out;
    }

    inline static MemberSyncPacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static Guild const* ObservedGuild = nullptr;
    inline static std::vector<CapturedSyncPacket> Packets;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class SyncTestGuild : public Guild
{
public:
    explicit SyncTestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_name = "SyncTestGuild";
        m_motd = "Welcome";
        m_bankMoney = 0;
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, 0);
    }

    void AddOnlineMemberForTest(Player* player, uint8 rankId)
    {
        ObjectGuid const guid = player->GetGUID();
        auto itr = m_members.emplace(std::piecewise_construct, std::forward_as_tuple(guid.GetCounter()),
            std::forward_as_tuple(m_id, guid, rankId)).first;
        itr->second.SetStats(player);
        itr->second.AddFlag(GUILDMEMBER_STATUS_ONLINE);

        if (rankId == GR_GUILDMASTER)
            m_leaderGuid = guid;
    }

    void AddOfflineMemberForTest(ObjectGuid guid, std::string_view name, uint8 gender, uint8 rankId)
    {
        auto itr = m_members.emplace(std::piecewise_construct, std::forward_as_tuple(guid.GetCounter()),
            std::forward_as_tuple(m_id, guid, rankId)).first;
        itr->second.SetStats(name, 80, CLASS_WARRIOR, gender, 1, 91699, 0);
    }
};

class SyncTestGroup : public Group
{
public:
    SyncTestGroup(uint8 groupType, ObjectGuid::LowType groupGuidLow, Player* leader)
    {
        m_groupType = GroupType(groupType);
        m_guid = ObjectGuid::Create<HighGuid::Group>(groupGuidLow);
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
        if (isRaidGroup())
            _initRaidSubGroupsCounter();
    }

    ~SyncTestGroup()
    {
        for (Player* player : _linked)
            if (player->GetGroup() == this)
                player->SetGroup(nullptr);

        while (GroupReference* ref = GetFirstMember())
            ref->unlink();
    }

    void AddMemberForTest(Player* player, uint8 subgroup, uint8 flags = 0)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = subgroup;
        slot.flags = flags;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
        SubGroupCounterIncrease(subgroup);
        player->SetGroup(this, int8(subgroup));
        _linked.push_back(player);
    }

private:
    std::vector<Player*> _linked;
};

class CharacterCacheMemberSyncTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        MemberSyncPacketCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ScriptRegistry<GuildScript>::InitEnabledHooksIfNeeded(GUILDHOOK_END);
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));

        MemberSyncPacketCapture::ObservedGuild = nullptr;
        MemberSyncPacketCapture::Packets.clear();
        MemberSyncPacketCapture::Active = true;
    }

    void TearDown() override
    {
        MemberSyncPacketCapture::Active = false;
        MemberSyncPacketCapture::ObservedGuild = nullptr;
        MemberSyncPacketCapture::Packets.clear();

        for (std::unique_ptr<SyncTestGuild> const& guild : _registeredGuilds)
            sGuildMgr->RemoveGuild(guild->GetId());

        _registeredGuilds.clear();

        for (std::unique_ptr<SyncTestGroup> const& group : _registeredGroups)
            sGroupMgr->RemoveGroup(group.get());

        _registeredGroups.clear();

        for (ObjectGuid const& guid : _cachedGuids)
            if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByGuid(guid))
            {
                std::string const name = entry->Name;
                sCharacterCache->DeleteCharacterCacheEntry(guid, name);
            }

        _cachedGuids.clear();

        for (TestPlayer* player : _sessions)
            sWorldSessionMgr->RemoveSessionForTest(player->GetSession()->GetAccountId());

        _sessions.clear();

        for (TestPlayer* player : _addedPlayers)
        {
            player->SetGroup(nullptr);
            if (HashMapHolder<Player>::Find(player->GetGUID()) == player)
                ObjectAccessor::RemoveObject<Player>(player);
        }

        _addedPlayers.clear();

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateOnlinePlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        ObjectAccessor::AddObject<Player>(player);
        _addedPlayers.push_back(player);
        sWorldSessionMgr->AddSessionForTest(player->GetSession());
        _sessions.push_back(player);
        return player;
    }

    void CacheCharacter(ObjectGuid guid, uint32 accountId, std::string const& name, uint8 gender,
        ObjectGuid::LowType guildId, ObjectGuid groupGuid)
    {
        sCharacterCache->AddCharacterCacheEntry(guid, accountId, name, gender, RACE_HUMAN, CLASS_WARRIOR, 80);
        if (guildId)
            sCharacterCache->UpdateCharacterGuildId(guid, guildId);

        if (groupGuid)
            sCharacterCache->UpdateCharacterGroup(guid, groupGuid);

        _cachedGuids.push_back(guid);
    }

    static void RenameOnlinePlayer(Player* player, std::string const& newName)
    {
        std::string const oldName = player->GetName();
        player->SetName(newName);
        ObjectAccessor::UpdatePlayerNameMapReference(oldName, player);
    }

    SyncTestGuild& CreateRegisteredGuild(uint32 guildId)
    {
        SyncTestGuild& guild = *_registeredGuilds.emplace_back(std::make_unique<SyncTestGuild>(guildId));
        sGuildMgr->AddGuild(&guild);
        return guild;
    }

    SyncTestGroup& CreateRegisteredGroup(uint8 groupType, ObjectGuid::LowType groupGuidLow, Player* leader)
    {
        SyncTestGroup& group = *_registeredGroups.emplace_back(
            std::make_unique<SyncTestGroup>(groupType, groupGuidLow, leader));
        sGroupMgr->AddGroup(&group);
        return group;
    }

    static WorldPacket MakeSwapPacket(std::string const& name1, std::string const& name2)
    {
        WorldPacket pkt(CMSG_GROUP_SWAP_SUB_GROUP, name1.size() + 1 + name2.size() + 1);
        pkt << name1 << name2;
        return pkt;
    }

private:
    std::vector<TestPlayer*> _addedPlayers;
    std::vector<TestPlayer*> _sessions;
    std::vector<ObjectGuid> _cachedGuids;
    std::vector<std::unique_ptr<SyncTestGuild>> _registeredGuilds;
    std::vector<std::unique_ptr<SyncTestGroup>> _registeredGroups;
};
}

// Renaming or customizing a guild member updates the cached guild roster name and gender before
// SMSG_INVALIDATE_PLAYER goes out, and lets officers target the offline member by the new name.
// cppcheck-suppress syntaxError
TEST_F(CharacterCacheMemberSyncTest, UpdateCharacterDataSyncsGuildRosterNameGenderAndCommands)
{
    TestPlayer* leader = CreateOnlinePlayer(91601, "Guildlead");
    ObjectGuid const offlineGuid = ObjectGuid::Create<HighGuid::Player>(91602);

    SyncTestGuild& guild = CreateRegisteredGuild(91600);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
    guild.AddRankForTest(1, "Officer", GR_RIGHT_ALL);
    guild.AddRankForTest(2, "Veteran", GR_RIGHT_GCHATLISTEN);
    guild.AddRankForTest(3, "Member", GR_RIGHT_GCHATLISTEN);
    guild.AddRankForTest(4, "Initiate", GR_RIGHT_GCHATLISTEN);
    guild.AddOnlineMemberForTest(leader, GR_GUILDMASTER);
    guild.AddOfflineMemberForTest(offlineGuid, "Oldguild", GENDER_MALE, 4);

    CacheCharacter(offlineGuid, 91699, "Oldguild", GENDER_MALE, guild.GetId(), ObjectGuid::Empty);
    MemberSyncPacketCapture::ObservedGuild = &guild;
    MemberSyncPacketCapture::Packets.clear();

    // Rename + gender change
    sCharacterCache->UpdateCharacterData(offlineGuid, "Newguild", uint8(GENDER_FEMALE), uint8(RACE_DWARF));

    auto const invalidates = MemberSyncPacketCapture::ForSession(leader->GetSession(), SMSG_INVALIDATE_PLAYER);
    ASSERT_EQ(invalidates.size(), 1u);
    EXPECT_EQ(invalidates[0].InvalidatedGuid, offlineGuid);
    EXPECT_EQ(invalidates[0].GuildMemberNameAtInvalidate, "Newguild");
    EXPECT_EQ(invalidates[0].GuildMemberGenderAtInvalidate, uint8(GENDER_FEMALE));

    EXPECT_EQ(guild.GetMember("Oldguild"), nullptr);
    ASSERT_NE(guild.GetMember("Newguild"), nullptr);

    // Guild roster packet carries the updated name and gender
    MemberSyncPacketCapture::Packets.clear();
    guild.HandleRoster(leader->GetSession());
    auto const rosters = MemberSyncPacketCapture::ForSession(leader->GetSession(), SMSG_GUILD_ROSTER);
    ASSERT_EQ(rosters.size(), 1u);
    ASSERT_TRUE(rosters[0].GuildRoster.contains(offlineGuid));
    EXPECT_EQ(rosters[0].GuildRoster.at(offlineGuid).Name, "Newguild");
    EXPECT_EQ(rosters[0].GuildRoster.at(offlineGuid).Gender, uint8(GENDER_FEMALE));

    // Offline officer command using the new name succeeds
    guild.HandleUpdateMemberRank(leader->GetSession(), "Newguild", false);
    ASSERT_NE(guild.GetMember(offlineGuid), nullptr);
    EXPECT_EQ(guild.GetMember(offlineGuid)->GetRankId(), 3u);

    // Rename-only preserves the member's current gender
    sCharacterCache->UpdateCharacterData(offlineGuid, "Renamedagain");
    EXPECT_EQ(guild.GetMember(offlineGuid)->GetName(), "Renamedagain");
    EXPECT_EQ(guild.GetMember(offlineGuid)->GetGender(), uint8(GENDER_FEMALE));

    // Gender-only change with unchanged name still updates the guild roster gender
    sCharacterCache->UpdateCharacterData(offlineGuid, "Renamedagain", uint8(GENDER_MALE));
    EXPECT_EQ(guild.GetMember(offlineGuid)->GetGender(), uint8(GENDER_MALE));
}

// Renaming a raid member updates their group slot, sends SMSG_GROUP_LIST after SMSG_INVALIDATE_PLAYER,
// unblocks raid subgroup swaps under the new name, and skips redundant updates on gender-only changes.
// cppcheck-suppress syntaxError
TEST_F(CharacterCacheMemberSyncTest, UpdateCharacterDataSyncsGroupSlotAndRaidSubgroupSwap)
{
    TestPlayer* leader = CreateOnlinePlayer(91611, "Raidlead");
    TestPlayer* renamed = CreateOnlinePlayer(91612, "Oldraid");
    TestPlayer* teammate = CreateOnlinePlayer(91613, "Raidmate");

    SyncTestGroup& raid = CreateRegisteredGroup(GROUPTYPE_RAID, 91610, leader);
    raid.AddMemberForTest(leader, 0);
    raid.AddMemberForTest(renamed, 0);
    raid.AddMemberForTest(teammate, 1);

    CacheCharacter(renamed->GetGUID(), renamed->GetSession()->GetAccountId(),
        "Oldraid", GENDER_MALE, 0, raid.GetGUID());

    MemberSyncPacketCapture::Packets.clear();
    sCharacterCache->UpdateCharacterData(renamed->GetGUID(), "Newraid");

    EXPECT_TRUE(raid.GetMemberGUID("Oldraid").IsEmpty());
    EXPECT_EQ(raid.GetMemberGUID("Newraid"), renamed->GetGUID());

    auto const leaderPackets = MemberSyncPacketCapture::ForSession(leader->GetSession());
    ASSERT_EQ(leaderPackets.size(), 2u);
    EXPECT_EQ(leaderPackets[0].Opcode, SMSG_INVALIDATE_PLAYER);
    EXPECT_EQ(leaderPackets[1].Opcode, SMSG_GROUP_LIST);
    ASSERT_TRUE(leaderPackets[1].GroupMemberNames.contains(renamed->GetGUID()));
    EXPECT_EQ(leaderPackets[1].GroupMemberNames.at(renamed->GetGUID()), "Newraid");

    // Raid subgroup swap using the new name succeeds
    RenameOnlinePlayer(renamed, "Newraid");
    WorldPacket swapPkt = MakeSwapPacket("Newraid", teammate->GetName());
    leader->GetSession()->HandleGroupSwapSubGroupOpcode(swapPkt);
    EXPECT_EQ(raid.GetMemberGroup(renamed->GetGUID()), 1u);
    EXPECT_EQ(raid.GetMemberGroup(teammate->GetGUID()), 0u);

    // Gender-only customization without a name change does not resend SMSG_GROUP_LIST
    MemberSyncPacketCapture::Packets.clear();
    sCharacterCache->UpdateCharacterData(renamed->GetGUID(), "Newraid", uint8(GENDER_FEMALE));
    EXPECT_TRUE(MemberSyncPacketCapture::ForSession(leader->GetSession(), SMSG_GROUP_LIST).empty());
}

// Renaming the group leader updates Group::GetLeaderName, and promoting a renamed member announces
// the new name in SMSG_GROUP_SET_LEADER.
// cppcheck-suppress syntaxError
TEST_F(CharacterCacheMemberSyncTest, UpdateCharacterDataSyncsGroupLeaderNameAndPromotion)
{
    TestPlayer* leader = CreateOnlinePlayer(91621, "Oldlead");
    TestPlayer* member = CreateOnlinePlayer(91622, "Oldmem");

    SyncTestGroup& party = CreateRegisteredGroup(GROUPTYPE_NORMAL, 91611, leader);
    party.AddMemberForTest(leader, 0);
    party.AddMemberForTest(member, 0);

    CacheCharacter(leader->GetGUID(), leader->GetSession()->GetAccountId(),
        "Oldlead", GENDER_MALE, 0, party.GetGUID());
    CacheCharacter(member->GetGUID(), member->GetSession()->GetAccountId(),
        "Oldmem", GENDER_MALE, 0, party.GetGUID());

    // Leader renames while leading the party
    MemberSyncPacketCapture::Packets.clear();
    sCharacterCache->UpdateCharacterData(leader->GetGUID(), "Newlead");
    EXPECT_STREQ(party.GetLeaderName(), "Newlead");
    EXPECT_EQ(party.GetMemberGUID("Newlead"), leader->GetGUID());

    auto const memberPackets = MemberSyncPacketCapture::ForSession(member->GetSession());
    ASSERT_EQ(memberPackets.size(), 2u);
    EXPECT_EQ(memberPackets[0].Opcode, SMSG_INVALIDATE_PLAYER);
    EXPECT_EQ(memberPackets[1].Opcode, SMSG_GROUP_LIST);
    ASSERT_TRUE(memberPackets[1].GroupMemberNames.contains(leader->GetGUID()));
    EXPECT_EQ(memberPackets[1].GroupMemberNames.at(leader->GetGUID()), "Newlead");

    // Non-leader renames, logs in with the new name, and is promoted to leader
    sCharacterCache->UpdateCharacterData(member->GetGUID(), "Newmem");
    RenameOnlinePlayer(member, "Newmem");

    MemberSyncPacketCapture::Packets.clear();
    party.ChangeLeader(member->GetGUID());
    EXPECT_STREQ(party.GetLeaderName(), "Newmem");

    auto const toMember = MemberSyncPacketCapture::ForSession(member->GetSession(), SMSG_GROUP_SET_LEADER);
    auto const toLeader = MemberSyncPacketCapture::ForSession(leader->GetSession(), SMSG_GROUP_SET_LEADER);
    ASSERT_EQ(toMember.size(), 1u);
    ASSERT_EQ(toLeader.size(), 1u);
    EXPECT_EQ(toMember[0].NewLeaderName, "Newmem");
    EXPECT_EQ(toLeader[0].NewLeaderName, "Newmem");
}
