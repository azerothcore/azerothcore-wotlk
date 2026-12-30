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

#include "DatabaseEnv.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "GuildPackets.h"
#include "IntegrationTestFixture.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ITEM_A = 999101;
constexpr uint32 TEST_ITEM_B = 999102;
constexpr uint32 TEST_ITEM_C = 999103;

struct RosterRankEntry
{
    uint32 Flags = 0;
    uint32 WithdrawGoldLimit = 0;
    std::array<uint32, GUILD_BANK_MAX_TABS> TabFlags = {};
    std::array<uint32, GUILD_BANK_MAX_TABS> TabWithdrawItemLimit = {};
};

struct RosterMemberEntry
{
    uint8 Status = 0;
    int32 RankId = 0;
    uint8 Level = 0;
    std::string Name;
};

struct BankLogRecord
{
    int8 EntryType = 0;
    ObjectGuid PlayerGuid;
    uint32 ItemId = 0;
    uint32 Count = 0;
    uint8 OtherTab = 0;
};

struct CapturedPacket
{
    WorldSession* Session = nullptr;
    uint16 Opcode = 0;
    int32 Command = -1;
    int32 Error = -1;
    uint8 GuildEventType = 0;
    std::vector<RosterRankEntry> Ranks;
    std::unordered_map<ObjectGuid, RosterMemberEntry> Members;
    uint8 BankLogTab = 0;
    std::vector<BankLogRecord> BankLogEntries;
};

void ParseRosterPacket(WorldPacket const& packet, CapturedPacket& out)
{
    WorldPacket copy(packet);
    uint32 memberCount = 0;
    std::string motd;
    std::string infoText;
    uint32 rankCount = 0;
    copy >> memberCount >> motd >> infoText >> rankCount;

    out.Ranks.resize(rankCount);
    for (uint32 i = 0; i < rankCount; ++i)
    {
        copy >> out.Ranks[i].Flags >> out.Ranks[i].WithdrawGoldLimit;
        for (uint8 tab = 0; tab < GUILD_BANK_MAX_TABS; ++tab)
            copy >> out.Ranks[i].TabFlags[tab] >> out.Ranks[i].TabWithdrawItemLimit[tab];
    }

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

        RosterMemberEntry entry;
        entry.Status = status;
        entry.RankId = rankId;
        entry.Level = level;
        entry.Name = std::move(name);
        out.Members.emplace(guid, std::move(entry));
    }
}

void ParseBankLogPacket(WorldPacket const& packet, CapturedPacket& out)
{
    WorldPacket copy(packet);
    uint8 count = 0;
    copy >> out.BankLogTab >> count;

    out.BankLogEntries.reserve(count);
    for (uint8 i = 0; i < count; ++i)
    {
        BankLogRecord rec;
        copy >> rec.EntryType >> rec.PlayerGuid;
        switch (rec.EntryType)
        {
            case GUILD_BANK_LOG_DEPOSIT_ITEM:
            case GUILD_BANK_LOG_WITHDRAW_ITEM:
                copy >> rec.ItemId >> rec.Count;
                break;
            case GUILD_BANK_LOG_MOVE_ITEM:
            case GUILD_BANK_LOG_MOVE_ITEM2:
                copy >> rec.ItemId >> rec.Count >> rec.OtherTab;
                break;
            default:
            {
                uint32 money = 0;
                copy >> money;
                break;
            }
        }

        uint32 timeOffset = 0;
        copy >> timeOffset;
        out.BankLogEntries.push_back(rec);
    }
}

class GuildRankRulesPacketCapture : public ServerScript
{
public:
    GuildRankRulesPacketCapture() : ServerScript("GuildRankRulesPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        CapturedPacket sent;
        sent.Session = session;
        sent.Opcode = packet.GetOpcode();

        if (packet.GetOpcode() == SMSG_GUILD_COMMAND_RESULT)
        {
            WorldPacket copy(packet);
            std::string name;
            copy >> sent.Command >> name >> sent.Error;
        }
        else if (packet.GetOpcode() == SMSG_GUILD_EVENT)
        {
            WorldPacket copy(packet);
            copy >> sent.GuildEventType;
        }
        else if (packet.GetOpcode() == SMSG_GUILD_ROSTER)
            ParseRosterPacket(packet, sent);
        else if (packet.GetOpcode() == MSG_GUILD_BANK_LOG_QUERY)
            ParseBankLogPacket(packet, sent);

        Packets.push_back(std::move(sent));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildRankRulesPacketCapture();
    }

    static std::vector<CapturedPacket> ForSession(WorldSession* session)
    {
        std::vector<CapturedPacket> out;
        for (CapturedPacket const& sent : Packets)
            if (sent.Session == session)
                out.push_back(sent);

        return out;
    }

    static std::vector<CapturedPacket> ForSession(WorldSession* session, uint16 opcode)
    {
        std::vector<CapturedPacket> out;
        for (CapturedPacket const& sent : Packets)
            if (sent.Session == session && sent.Opcode == opcode)
                out.push_back(sent);

        return out;
    }

    inline static GuildRankRulesPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Packets;
};

class GuildRankRulesScriptInit : public GuildScript
{
public:
    GuildRankRulesScriptInit() : GuildScript("GuildRankRulesScriptInit", {}) { }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildRankRulesScriptInit();
    }

    inline static GuildRankRulesScriptInit* Instance = nullptr;
};

class TestGuild : public Guild
{
public:
    explicit TestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_name = "RankRulesGuild";
        m_motd = "Guild MOTD";
        m_bankMoney = 0;
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, 0);
    }

    void SetRankTabRightsAndSlotsForTest(uint8 rankId, uint8 tabId, uint8 rights, uint32 slots)
    {
        m_ranks[rankId].SetBankTabSlotsAndRights(GuildBankRightsAndSlots(tabId, rights, slots), false);
    }

    void AddMemberForTest(Player* player, uint8 rankId)
    {
        ObjectGuid const guid = player->GetGUID();
        auto itr = m_members.emplace(std::piecewise_construct, std::forward_as_tuple(guid.GetCounter()),
            std::forward_as_tuple(m_id, guid, rankId)).first;
        itr->second.SetStats(player);
        itr->second.UpdateLogoutTime();

        if (rankId == GR_GUILDMASTER)
            m_leaderGuid = guid;
    }

    void AddBankTabForTest(std::string_view name)
    {
        uint8 const tabId = uint8(m_bankTabs.size());
        m_bankTabs.emplace_back(m_id, tabId);
        m_bankTabs.back().SetInfo(name, "INV_Misc_QuestionMark");
    }

    void PlaceItemInTabForTest(uint8 tabId, uint8 slotId, Item* item)
    {
        ASSERT_NE(item, nullptr);
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        ASSERT_TRUE(m_bankTabs[tabId].SetItem(trans, slotId, item));
        CharacterDatabase.CommitTransaction(trans);
    }

    std::size_t GetRankCountForTest() const { return m_ranks.size(); }
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class GuildRankRulesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        GuildRankRulesScriptInit::EnsureRegistered();
        GuildRankRulesPacketCapture::EnsureRegistered();
        GuildRankRulesPacketCapture::Packets.clear();
        GuildRankRulesPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        OldTemplateSize = templates->size();
        if (templates->size() <= TEST_ITEM_C)
            templates->resize(TEST_ITEM_C + 1);

        InitTemplate(ItemTemplateA, TEST_ITEM_A);
        InitTemplate(ItemTemplateB, TEST_ITEM_B);
        InitTemplate(ItemTemplateC, TEST_ITEM_C);
        (*templates)[TEST_ITEM_A] = &ItemTemplateA;
        (*templates)[TEST_ITEM_B] = &ItemTemplateB;
        (*templates)[TEST_ITEM_C] = &ItemTemplateC;

        Leader = CreatePlayerInAccessor(9951, "Grleader");
        Member = CreatePlayerInAccessor(9952, "Grmember");
    }

    void TearDown() override
    {
        GuildRankRulesPacketCapture::Capturing = false;
        GuildRankRulesPacketCapture::Packets.clear();

        for (uint32 guildId : RegisteredGuilds)
            sGuildMgr->RemoveGuild(guildId);

        RegisteredGuilds.clear();

        for (TestPlayer* player : AddedPlayers)
        {
            ObjectAccessor::RemoveObject<Player>(player);
            player->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(player->GetGUID());
        }

        AddedPlayers.clear();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_ITEM_A] = nullptr;
        (*templates)[TEST_ITEM_B] = nullptr;
        (*templates)[TEST_ITEM_C] = nullptr;
        templates->resize(OldTemplateSize);

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    static void InitTemplate(ItemTemplate& proto, uint32 entry)
    {
        proto.ItemId = entry;
        proto.Class = ITEM_CLASS_TRADE_GOODS;
        proto.InventoryType = INVTYPE_NON_EQUIP;
        proto.Quality = ITEM_QUALITY_NORMAL;
        proto.Stackable = 20;
        proto.AllowableClass = -1;
        proto.AllowableRace = -1;
    }

    TestPlayer* CreatePlayerInAccessor(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetSocialForTest(sSocialMgr->LoadFromDB(nullptr, player->GetGUID()));
        ObjectAccessor::AddObject<Player>(player);
        AddedPlayers.push_back(player);
        return player;
    }

    void SetUpGuild(TestGuild& guild, uint8 memberRank = GR_MEMBER, bool logInMembers = true)
    {
        guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
        guild.AddRankForTest(GR_OFFICER, "Officer", GR_RIGHT_ALL);
        guild.AddRankForTest(GR_VETERAN, "Veteran", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddRankForTest(GR_MEMBER, "Member", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddRankForTest(GR_INITIATE, "Initiate", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddBankTabForTest("Tab 1");
        guild.AddBankTabForTest("Tab 2");
        guild.SetRankTabRightsAndSlotsForTest(GR_GUILDMASTER, 0, GUILD_BANK_RIGHT_FULL, GUILD_WITHDRAW_SLOT_UNLIMITED);
        guild.SetRankTabRightsAndSlotsForTest(GR_GUILDMASTER, 1, GUILD_BANK_RIGHT_FULL, GUILD_WITHDRAW_SLOT_UNLIMITED);

        guild.AddMemberForTest(Leader, GR_GUILDMASTER);
        guild.AddMemberForTest(Member, memberRank);
        Leader->SetInGuild(guild.GetId());
        Leader->SetRank(GR_GUILDMASTER);
        Member->SetInGuild(guild.GetId());
        Member->SetRank(memberRank);

        sGuildMgr->AddGuild(&guild);
        RegisteredGuilds.push_back(guild.GetId());

        if (logInMembers)
        {
            guild.SendLoginInfo(Leader->GetSession());
            guild.SendLoginInfo(Member->GetSession());
        }

        DrainQueuedCharacterOperations();
        GuildRankRulesPacketCapture::Packets.clear();
    }

    static std::vector<BankLogRecord> QueryBankLog(Player* player, uint8 tabId)
    {
        GuildRankRulesPacketCapture::Packets.clear();
        WorldPacket data(MSG_GUILD_BANK_LOG_QUERY, 1);
        data << tabId;
        WorldPackets::Guild::GuildBankLogQuery query(std::move(data));
        query.Read();
        player->GetSession()->HandleGuildBankLogQuery(query);

        auto const packets = GuildRankRulesPacketCapture::ForSession(player->GetSession(), MSG_GUILD_BANK_LOG_QUERY);
        if (packets.empty())
            return {};

        return packets.back().BankLogEntries;
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Member = nullptr;
    ItemTemplate ItemTemplateA{};
    ItemTemplate ItemTemplateB{};
    ItemTemplate ItemTemplateC{};
    std::size_t OldTemplateSize = 0;
    std::vector<TestPlayer*> AddedPlayers;
    std::vector<uint32> RegisteredGuilds;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(GuildRankRulesTest, RankSaveKeepsZeroWithdrawLimitAndZeroFlags)
{
    TestGuild guild(971);
    SetUpGuild(guild, GR_OFFICER);

    WorldPacket saveData(CMSG_GUILD_RANK);
    saveData << uint32(GR_OFFICER);
    saveData << uint32(0);
    saveData << std::string("Restricted");
    saveData << uint32(0);
    for (uint8 tab = 0; tab < GUILD_BANK_MAX_TABS; ++tab)
    {
        saveData << uint32(tab == 0 ? GUILD_BANK_RIGHT_VIEW_TAB : 0);
        saveData << uint32(0);
    }

    WorldPackets::Guild::GuildSetRankPermissions savePacket(std::move(saveData));
    savePacket.Read();
    Leader->GetSession()->HandleGuildRankOpcode(savePacket);

    GuildRankRulesPacketCapture::Packets.clear();
    WorldPacket rosterData(CMSG_GUILD_ROSTER, 0);
    WorldPackets::Guild::GuildGetRoster rosterPacket(std::move(rosterData));
    rosterPacket.Read();
    Leader->GetSession()->HandleGuildRosterOpcode(rosterPacket);

    auto const rosters = GuildRankRulesPacketCapture::ForSession(Leader->GetSession(), SMSG_GUILD_ROSTER);
    ASSERT_EQ(rosters.size(), 1u);
    ASSERT_GT(rosters[0].Ranks.size(), std::size_t(GR_OFFICER));
    EXPECT_EQ(rosters[0].Ranks[GR_OFFICER].Flags, 0u);
    EXPECT_EQ(rosters[0].Ranks[GR_OFFICER].TabWithdrawItemLimit[0], 0u);
    EXPECT_FALSE(guild.HasRankRight(Member, GR_RIGHT_GCHATLISTEN));
    EXPECT_FALSE(guild.HasRankRight(Member, GR_RIGHT_INVITE));
}

// cppcheck-suppress syntaxError
TEST_F(GuildRankRulesTest, SetLeaderToSelfKeepsGuildMasterRank)
{
    TestGuild guild(972);
    SetUpGuild(guild);

    WorldPacket data(CMSG_GUILD_LEADER);
    data << Leader->GetName();
    WorldPackets::Guild::GuildSetGuildMaster packet(std::move(data));
    packet.Read();
    Leader->GetSession()->HandleGuildLeaderOpcode(packet);

    Guild::Member const* leaderMember = guild.GetMember(Leader->GetGUID());
    ASSERT_NE(leaderMember, nullptr);
    EXPECT_EQ(leaderMember->GetRankId(), uint8(GR_GUILDMASTER));
    EXPECT_EQ(Leader->GetRank(), uint8(GR_GUILDMASTER));
    EXPECT_EQ(guild.GetLeaderGUID(), Leader->GetGUID());
    EXPECT_TRUE(GuildRankRulesPacketCapture::ForSession(Leader->GetSession(), SMSG_GUILD_EVENT).empty());
}

// cppcheck-suppress syntaxError
TEST_F(GuildRankRulesTest, DeleteRankRejectsInUseRankAndValidateRepairsOutOfBoundsRank)
{
    TestGuild guild(973);
    SetUpGuild(guild, GR_INITIATE);

    guild.HandleAddNewRank(Leader->GetSession(), "Trial");
    ASSERT_EQ(guild.GetRankCountForTest(), 6u);
    ASSERT_TRUE(guild.ChangeMemberRank(Member->GetGUID(), 5));
    GuildRankRulesPacketCapture::Packets.clear();

    WorldPacket delData(CMSG_GUILD_DEL_RANK, 0);
    WorldPackets::Guild::GuildDeleteRank delPacket(std::move(delData));
    delPacket.Read();
    Leader->GetSession()->HandleGuildDelRankOpcode(delPacket);

    EXPECT_EQ(guild.GetRankCountForTest(), 6u);
    auto const results = GuildRankRulesPacketCapture::ForSession(Leader->GetSession(), SMSG_GUILD_COMMAND_RESULT);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Command, int32(GUILD_COMMAND_CHANGE_RANK));
    EXPECT_EQ(results[0].Error, int32(ERR_GUILD_RANK_IN_USE));
    EXPECT_TRUE(GuildRankRulesPacketCapture::ForSession(Leader->GetSession(), SMSG_GUILD_EVENT).empty());

    // A member stranded at rankId == rank count must be repaired to the lowest valid rank.
    TestGuild repairGuild(974);
    SetUpGuild(repairGuild, 5, false);
    ASSERT_EQ(repairGuild.GetRankCountForTest(), 5u);
    ASSERT_TRUE(repairGuild.Validate());

    Guild::Member const* repaired = repairGuild.GetMember(Member->GetGUID());
    ASSERT_NE(repaired, nullptr);
    EXPECT_EQ(repaired->GetRankId(), uint8(GR_INITIATE));
}

// cppcheck-suppress syntaxError
TEST_F(GuildRankRulesTest, LoginSendsMotdSignedOnThenOnlineRosterAndReconnectMarksOnline)
{
    TestGuild guild(975);
    SetUpGuild(guild, GR_MEMBER, false);
    guild.SendLoginInfo(Leader->GetSession());
    GuildRankRulesPacketCapture::Packets.clear();

    // Real logins call SendLoginInfo before ObjectAccessor::AddObject.
    TestPlayer* joining = CreateTestPlayer(9953, "Grjoining");
    joining->SetName("Grjoining");
    joining->SetLevel(80);
    guild.AddMemberForTest(joining, GR_MEMBER);
    joining->SetInGuild(guild.GetId());
    joining->SetRank(GR_MEMBER);
    ASSERT_EQ(ObjectAccessor::FindConnectedPlayer(joining->GetGUID()), nullptr);

    guild.SendLoginInfo(joining->GetSession());

    auto const joiningPackets = GuildRankRulesPacketCapture::ForSession(joining->GetSession());
    ASSERT_EQ(joiningPackets.size(), 3u);
    EXPECT_EQ(joiningPackets[0].Opcode, SMSG_GUILD_EVENT);
    EXPECT_EQ(joiningPackets[0].GuildEventType, uint8(GE_MOTD));
    EXPECT_EQ(joiningPackets[1].Opcode, SMSG_GUILD_EVENT);
    EXPECT_EQ(joiningPackets[1].GuildEventType, uint8(GE_SIGNED_ON));
    EXPECT_EQ(joiningPackets[2].Opcode, SMSG_GUILD_ROSTER);

    auto const joiningIt = joiningPackets[2].Members.find(joining->GetGUID());
    ASSERT_NE(joiningIt, joiningPackets[2].Members.end());
    EXPECT_EQ(joiningIt->second.Status, uint8(GUILDMEMBER_STATUS_ONLINE));
    EXPECT_EQ(joiningIt->second.Level, 80u);

    auto const leaderEventsForJoining = GuildRankRulesPacketCapture::ForSession(Leader->GetSession(), SMSG_GUILD_EVENT);
    ASSERT_EQ(leaderEventsForJoining.size(), 1u);
    EXPECT_EQ(leaderEventsForJoining[0].GuildEventType, uint8(GE_SIGNED_ON));

    // A member already registered in ObjectAccessor receives GE_SIGNED_ON once, and other online members receive it.
    GuildRankRulesPacketCapture::Packets.clear();
    Member->SetLevel(75);
    guild.SendLoginInfo(Member->GetSession());

    auto const loginPackets = GuildRankRulesPacketCapture::ForSession(Member->GetSession());
    ASSERT_EQ(loginPackets.size(), 3u);
    EXPECT_EQ(loginPackets[0].Opcode, SMSG_GUILD_EVENT);
    EXPECT_EQ(loginPackets[0].GuildEventType, uint8(GE_MOTD));
    EXPECT_EQ(loginPackets[1].Opcode, SMSG_GUILD_EVENT);
    EXPECT_EQ(loginPackets[1].GuildEventType, uint8(GE_SIGNED_ON));
    EXPECT_EQ(loginPackets[2].Opcode, SMSG_GUILD_ROSTER);

    auto const memberIt = loginPackets[2].Members.find(Member->GetGUID());
    ASSERT_NE(memberIt, loginPackets[2].Members.end());
    EXPECT_EQ(memberIt->second.Status, uint8(GUILDMEMBER_STATUS_ONLINE));
    EXPECT_EQ(memberIt->second.Level, 75u);

    auto const leaderEventsForMember = GuildRankRulesPacketCapture::ForSession(Leader->GetSession(), SMSG_GUILD_EVENT);
    ASSERT_EQ(leaderEventsForMember.size(), 1u);
    EXPECT_EQ(leaderEventsForMember[0].GuildEventType, uint8(GE_SIGNED_ON));

    // Reconnect keeps the same packet set (MOTD + roster, no signed-on notice) while marking the member online.
    Guild::Member* guildMember = guild.GetMember(Member->GetGUID());
    ASSERT_NE(guildMember, nullptr);
    guildMember->ResetFlags();
    GuildRankRulesPacketCapture::Packets.clear();

    guild.SendLoginInfo(Member->GetSession(), true);

    auto const reconnectPackets = GuildRankRulesPacketCapture::ForSession(Member->GetSession());
    ASSERT_EQ(reconnectPackets.size(), 2u);
    EXPECT_EQ(reconnectPackets[0].Opcode, SMSG_GUILD_EVENT);
    EXPECT_EQ(reconnectPackets[0].GuildEventType, uint8(GE_MOTD));
    EXPECT_EQ(reconnectPackets[1].Opcode, SMSG_GUILD_ROSTER);
    EXPECT_TRUE(GuildRankRulesPacketCapture::ForSession(Leader->GetSession(), SMSG_GUILD_EVENT).empty());

    auto const reconnectIt = reconnectPackets[1].Members.find(Member->GetGUID());
    ASSERT_NE(reconnectIt, reconnectPackets[1].Members.end());
    EXPECT_EQ(reconnectIt->second.Status, uint8(GUILDMEMBER_STATUS_ONLINE));
}

// cppcheck-suppress syntaxError
TEST_F(GuildRankRulesTest, InterTabBankMoveAndSwapLogBothTabsWhileSameTabLogsNothing)
{
    TestGuild guild(976);
    SetUpGuild(guild);

    guild.PlaceItemInTabForTest(0, 0, Item::CreateItem(TEST_ITEM_A, 5, nullptr));
    guild.PlaceItemInTabForTest(1, 0, Item::CreateItem(TEST_ITEM_B, 3, nullptr));
    guild.PlaceItemInTabForTest(0, 2, Item::CreateItem(TEST_ITEM_C, 2, nullptr));

    // Moving within the same tab logs nothing.
    guild.SwapItems(Leader, 0, 0, 0, 1, 0);
    EXPECT_TRUE(QueryBankLog(Leader, 0).empty());
    EXPECT_TRUE(QueryBankLog(Leader, 1).empty());

    // Moving an item from tab 0 to an empty slot in tab 1 logs move on tab 0 and move2 on tab 1.
    guild.SwapItems(Leader, 0, 1, 1, 1, 0);

    auto tab0Log = QueryBankLog(Leader, 0);
    auto tab1Log = QueryBankLog(Leader, 1);
    ASSERT_EQ(tab0Log.size(), 1u);
    EXPECT_EQ(tab0Log[0].EntryType, int8(GUILD_BANK_LOG_MOVE_ITEM));
    EXPECT_EQ(tab0Log[0].ItemId, TEST_ITEM_A);
    EXPECT_EQ(tab0Log[0].Count, 5u);
    EXPECT_EQ(tab0Log[0].OtherTab, 1u);

    ASSERT_EQ(tab1Log.size(), 1u);
    EXPECT_EQ(tab1Log[0].EntryType, int8(GUILD_BANK_LOG_MOVE_ITEM2));
    EXPECT_EQ(tab1Log[0].ItemId, TEST_ITEM_A);
    EXPECT_EQ(tab1Log[0].Count, 5u);
    EXPECT_EQ(tab1Log[0].OtherTab, 0u);

    // Swapping two items between tabs logs both outgoing and incoming entries on each tab.
    guild.SwapItems(Leader, 0, 2, 1, 0, 0);

    tab0Log = QueryBankLog(Leader, 0);
    tab1Log = QueryBankLog(Leader, 1);
    ASSERT_EQ(tab0Log.size(), 3u);
    EXPECT_EQ(tab0Log[1].EntryType, int8(GUILD_BANK_LOG_MOVE_ITEM));
    EXPECT_EQ(tab0Log[1].ItemId, TEST_ITEM_C);
    EXPECT_EQ(tab0Log[1].Count, 2u);
    EXPECT_EQ(tab0Log[1].OtherTab, 1u);
    EXPECT_EQ(tab0Log[2].EntryType, int8(GUILD_BANK_LOG_MOVE_ITEM2));
    EXPECT_EQ(tab0Log[2].ItemId, TEST_ITEM_B);
    EXPECT_EQ(tab0Log[2].Count, 3u);
    EXPECT_EQ(tab0Log[2].OtherTab, 1u);

    ASSERT_EQ(tab1Log.size(), 3u);
    EXPECT_EQ(tab1Log[1].EntryType, int8(GUILD_BANK_LOG_MOVE_ITEM2));
    EXPECT_EQ(tab1Log[1].ItemId, TEST_ITEM_C);
    EXPECT_EQ(tab1Log[1].Count, 2u);
    EXPECT_EQ(tab1Log[1].OtherTab, 0u);
    EXPECT_EQ(tab1Log[2].EntryType, int8(GUILD_BANK_LOG_MOVE_ITEM));
    EXPECT_EQ(tab1Log[2].ItemId, TEST_ITEM_B);
    EXPECT_EQ(tab1Log[2].Count, 3u);
    EXPECT_EQ(tab1Log[2].OtherTab, 0u);
}
