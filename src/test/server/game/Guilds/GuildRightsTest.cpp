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
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
// Records the packets the server sends to the test sessions (they have no socket).
class GuildRightsPacketCapture : public ServerScript
{
public:
    struct Sent
    {
        WorldSession* Session;
        uint16 Opcode;
        int32 Command;
        int32 Error;
    };

    GuildRightsPacketCapture() : ServerScript("GuildRightsPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        Sent sent{ session, packet.GetOpcode(), -1, -1 };
        if (packet.GetOpcode() == SMSG_GUILD_COMMAND_RESULT)
        {
            WorldPacket copy(packet);
            std::string name;
            copy >> sent.Command >> name >> sent.Error;
        }

        Packets.push_back(sent);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildRightsPacketCapture();
    }

    static size_t Count(WorldSession* session, uint16 opcode)
    {
        size_t count = 0;
        for (Sent const& sent : Packets)
            if (sent.Session == session && sent.Opcode == opcode)
                ++count;

        return count;
    }

    static std::vector<Sent> CommandResults(WorldSession* session)
    {
        std::vector<Sent> results;
        for (Sent const& sent : Packets)
            if (sent.Session == session && sent.Opcode == SMSG_GUILD_COMMAND_RESULT)
                results.push_back(sent);

        return results;
    }

    inline static GuildRightsPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<Sent> Packets;
};

// Records the guild event log entries (invites, joins).
class GuildEventLogCapture : public GuildScript
{
public:
    GuildEventLogCapture() : GuildScript("GuildRightsEventLogCapture", { GUILDHOOK_ON_EVENT }) { }

    void OnEvent(Guild* /*guild*/, uint8 eventType, ObjectGuid::LowType /*playerGuid1*/,
                 ObjectGuid::LowType /*playerGuid2*/, uint8 /*newRank*/) override
    {
        Events.push_back(eventType);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildEventLogCapture();
    }

    inline static GuildEventLogCapture* Instance = nullptr;
    inline static std::vector<uint8> Events;
};

class TestGuild : public Guild
{
public:
    explicit TestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_name = "TestGuild";
        m_bankMoney = 0;
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, 0);
    }

    void SetRankTabRightsForTest(uint8 rankId, uint8 tabId, uint8 rights)
    {
        m_ranks[rankId].SetBankTabSlotsAndRights(GuildBankRightsAndSlots(tabId, rights, 0), false);
    }

    void AddMemberForTest(ObjectGuid guid, uint8 rankId)
    {
        m_members.emplace(std::piecewise_construct, std::forward_as_tuple(guid.GetCounter()),
            std::forward_as_tuple(m_id, guid, rankId));

        if (rankId == GR_GUILDMASTER)
            m_leaderGuid = guid;
    }

    void AddBankTabForTest(std::string_view name, std::string_view text)
    {
        uint8 tabId = uint8(m_bankTabs.size());
        m_bankTabs.emplace_back(m_id, tabId);
        m_bankTabs.back().SetInfo(name, "INV_Misc_QuestionMark");
        m_bankTabs.back().SetText(text);
    }

    size_t GetBankTabCountForTest() const { return m_bankTabs.size(); }
    std::string const& GetBankTabNameForTest(uint8 tabId) const { return m_bankTabs[tabId].GetName(); }
    std::string const& GetBankTabTextForTest(uint8 tabId) const { return m_bankTabs[tabId].GetText(); }
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class GuildRightsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        GuildEventLogCapture::EnsureRegistered();
        GuildEventLogCapture::Events.clear();
        GuildRightsPacketCapture::EnsureRegistered();
        GuildRightsPacketCapture::Packets.clear();
        GuildRightsPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GUILD)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));

        Leader = CreatePlayerInAccessor(9801, "Gleader");
        Member = CreatePlayerInAccessor(9802, "Gmember");
    }

    void TearDown() override
    {
        GuildRightsPacketCapture::Capturing = false;
        GuildRightsPacketCapture::Packets.clear();
        GuildEventLogCapture::Events.clear();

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

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayerInAccessor(ObjectGuid::LowType guidLow, std::string const& name,
                                       AccountTypes security = SEC_PLAYER)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name, security);
        player->SetName(name);
        player->SetSocialForTest(sSocialMgr->LoadFromDB(nullptr, player->GetGUID()));
        ObjectAccessor::AddObject<Player>(player);
        AddedPlayers.push_back(player);
        return player;
    }

    // Guild master, an officer rank with the invite right and a member rank without it.
    // Member ranks see tab 0 only; tab 1 is hidden from them.
    void SetUpGuild(TestGuild& guild)
    {
        guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
        guild.AddRankForTest(GR_OFFICER, "Officer", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK | GR_RIGHT_INVITE);
        guild.AddRankForTest(GR_VETERAN, "Member", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddBankTabForTest("Tab 1", "Tab 1 text");
        guild.AddBankTabForTest("Tab 2", "Tab 2 text");
        guild.SetRankTabRightsForTest(GR_VETERAN, 0, GUILD_BANK_RIGHT_VIEW_TAB);
        guild.AddMemberForTest(Leader->GetGUID(), GR_GUILDMASTER);
        guild.AddMemberForTest(Member->GetGUID(), GR_VETERAN);
        Leader->SetUInt32Value(PLAYER_GUILDID, guild.GetId());
        Member->SetUInt32Value(PLAYER_GUILDID, guild.GetId());
        DrainQueuedCharacterOperations();
    }

    void RegisterGuild(TestGuild& guild)
    {
        sGuildMgr->AddGuild(&guild);
        RegisteredGuilds.push_back(guild.GetId());
    }

    static void SendSetTabText(Player* player, uint8 tabId, std::string const& text)
    {
        WorldPacket data(CMSG_SET_GUILD_BANK_TEXT);
        data << tabId << text;
        WorldPackets::Guild::GuildBankSetTabText packet(std::move(data));
        packet.Read();
        player->GetSession()->HandleSetGuildBankTabText(packet);
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Member = nullptr;
    std::vector<TestPlayer*> AddedPlayers;
    std::vector<uint32> RegisteredGuilds;
};
} // namespace

TEST_F(GuildRightsTest, OnlyGuildMasterChangesBankTabInfo)
{
    TestGuild guild(901);
    SetUpGuild(guild);
    guild.SetRankTabRightsForTest(GR_VETERAN, 0, GUILD_BANK_RIGHT_FULL);

    guild.HandleSetBankTabInfo(Member->GetSession(), 0, "Renamed", "INV_Misc_Bag_10");
    EXPECT_EQ(guild.GetBankTabNameForTest(0), "Tab 1");
    EXPECT_EQ(GuildRightsPacketCapture::Count(Leader->GetSession(), SMSG_GUILD_EVENT), 0u);

    guild.HandleSetBankTabInfo(Leader->GetSession(), 0, "Renamed", "INV_Misc_Bag_10");
    EXPECT_EQ(guild.GetBankTabNameForTest(0), "Renamed");
}

TEST_F(GuildRightsTest, BankTabTextNeedsUpdateTextRight)
{
    TestGuild guild(902);
    SetUpGuild(guild);
    RegisterGuild(guild);

    SendSetTabText(Member, 0, "Member text");
    EXPECT_EQ(guild.GetBankTabTextForTest(0), "Tab 1 text");

    guild.SetRankTabRightsForTest(GR_VETERAN, 0, GUILD_BANK_RIGHT_VIEW_TAB | GUILD_BANK_RIGHT_UPDATE_TEXT);
    SendSetTabText(Member, 0, "Member text");
    EXPECT_EQ(guild.GetBankTabTextForTest(0), "Member text");

    SendSetTabText(Leader, 1, "Leader text");
    EXPECT_EQ(guild.GetBankTabTextForTest(1), "Leader text");
}

TEST_F(GuildRightsTest, BankLogNeedsTabViewRight)
{
    TestGuild guild(903);
    SetUpGuild(guild);

    guild.SendBankLog(Member->GetSession(), 1);
    EXPECT_EQ(GuildRightsPacketCapture::Count(Member->GetSession(), MSG_GUILD_BANK_LOG_QUERY), 0u);

    guild.SendBankLog(Member->GetSession(), 0);
    EXPECT_EQ(GuildRightsPacketCapture::Count(Member->GetSession(), MSG_GUILD_BANK_LOG_QUERY), 1u);

    // The money log is open to every member.
    guild.SendBankLog(Member->GetSession(), GUILD_BANK_MAX_TABS);
    EXPECT_EQ(GuildRightsPacketCapture::Count(Member->GetSession(), MSG_GUILD_BANK_LOG_QUERY), 2u);

    guild.SendBankLog(Leader->GetSession(), 1);
    EXPECT_EQ(GuildRightsPacketCapture::Count(Leader->GetSession(), MSG_GUILD_BANK_LOG_QUERY), 1u);
}

TEST_F(GuildRightsTest, BankTabTextQueryNeedsTabViewRight)
{
    TestGuild guild(904);
    SetUpGuild(guild);

    guild.SendBankTabText(Member->GetSession(), 1);
    EXPECT_EQ(GuildRightsPacketCapture::Count(Member->GetSession(), MSG_QUERY_GUILD_BANK_TEXT), 0u);

    guild.SendBankTabText(Member->GetSession(), 0);
    EXPECT_EQ(GuildRightsPacketCapture::Count(Member->GetSession(), MSG_QUERY_GUILD_BANK_TEXT), 1u);

    guild.SendBankTabText(Leader->GetSession(), 1);
    EXPECT_EQ(GuildRightsPacketCapture::Count(Leader->GetSession(), MSG_QUERY_GUILD_BANK_TEXT), 1u);
}

TEST_F(GuildRightsTest, BankTabTextUpdateGoesToTabViewersOnly)
{
    TestGuild guild(905);
    SetUpGuild(guild);

    guild.SetBankTabText(1, "Hidden tab text");
    EXPECT_EQ(GuildRightsPacketCapture::Count(Leader->GetSession(), MSG_QUERY_GUILD_BANK_TEXT), 1u);
    EXPECT_EQ(GuildRightsPacketCapture::Count(Member->GetSession(), MSG_QUERY_GUILD_BANK_TEXT), 0u);

    guild.SetBankTabText(0, "Shared tab text");
    EXPECT_EQ(GuildRightsPacketCapture::Count(Leader->GetSession(), MSG_QUERY_GUILD_BANK_TEXT), 2u);
    EXPECT_EQ(GuildRightsPacketCapture::Count(Member->GetSession(), MSG_QUERY_GUILD_BANK_TEXT), 1u);
}

TEST_F(GuildRightsTest, MemberLimitIsCheckedOnAccept)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_MEMBER_LIMIT)).WillByDefault(Return(2));

    TestGuild guild(906);
    SetUpGuild(guild);
    TestPlayer* invitee = CreatePlayerInAccessor(9803, "Ginvitee");
    invitee->SetGuildIdInvited(guild.GetId());

    guild.HandleAcceptMember(invitee->GetSession());

    EXPECT_EQ(guild.GetMemberCount(), 2u);
    EXPECT_EQ(guild.GetMember(invitee->GetGUID()), nullptr);
    EXPECT_EQ(invitee->GetGuildId(), 0u);
    EXPECT_EQ(invitee->GetGuildIdInvited(), 0u);
    EXPECT_TRUE(GuildEventLogCapture::Events.empty());
    auto const results = GuildRightsPacketCapture::CommandResults(invitee->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Command, int32(GUILD_COMMAND_INVITE));
    EXPECT_EQ(results[0].Error, int32(ERR_GUILD_INTERNAL));
}

TEST_F(GuildRightsTest, InviteRightIsCheckedBeforeInviteeLookup)
{
    TestGuild guild(907);
    SetUpGuild(guild);

    guild.HandleInviteMember(Member->GetSession(), "Gnobody");

    auto const results = GuildRightsPacketCapture::CommandResults(Member->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Command, int32(GUILD_COMMAND_INVITE));
    EXPECT_EQ(results[0].Error, int32(ERR_GUILD_PERMISSIONS));
}

TEST_F(GuildRightsTest, HiddenGameMasterCannotBeInvited)
{
    TestGuild guild(908);
    SetUpGuild(guild);
    TestPlayer* officer = CreatePlayerInAccessor(9804, "Gofficer");
    guild.AddMemberForTest(officer->GetGUID(), GR_OFFICER);
    TestPlayer* gm = CreatePlayerInAccessor(9805, "Ghiddengm", SEC_GAMEMASTER);
    gm->SetServerSideVisibility(SERVERSIDE_VISIBILITY_GM, SEC_GAMEMASTER);
    TestPlayer* visible = CreatePlayerInAccessor(9806, "Gvisible");

    guild.HandleInviteMember(officer->GetSession(), "Ghiddengm");
    EXPECT_EQ(gm->GetGuildIdInvited(), 0u);
    EXPECT_EQ(GuildRightsPacketCapture::Count(gm->GetSession(), SMSG_GUILD_INVITE), 0u);
    EXPECT_TRUE(GuildEventLogCapture::Events.empty());
    auto const results = GuildRightsPacketCapture::CommandResults(officer->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Error, int32(ERR_GUILD_PLAYER_NOT_FOUND_S));

    guild.HandleInviteMember(officer->GetSession(), "Gvisible");
    EXPECT_EQ(visible->GetGuildIdInvited(), guild.GetId());
    EXPECT_EQ(GuildRightsPacketCapture::Count(visible->GetSession(), SMSG_GUILD_INVITE), 1u);
}

TEST_F(GuildRightsTest, OnlyGuildMasterBuysBankTabs)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_TAB_COST_2)).WillByDefault(Return(1000));

    TestGuild guild(909);
    SetUpGuild(guild);
    Member->SetMoney(5000);
    Leader->SetMoney(5000);

    guild.HandleBuyBankTab(Member->GetSession(), 2);
    EXPECT_EQ(guild.GetBankTabCountForTest(), 2u);
    EXPECT_EQ(Member->GetMoney(), 5000u);

    guild.HandleBuyBankTab(Leader->GetSession(), 2);
    EXPECT_EQ(guild.GetBankTabCountForTest(), 3u);
    EXPECT_EQ(Leader->GetMoney(), 4000u);
}
