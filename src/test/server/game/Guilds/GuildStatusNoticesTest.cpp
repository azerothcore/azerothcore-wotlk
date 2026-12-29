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
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "gmock/gmock.h"
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace
{
struct RosterEntry
{
    uint8 Status = 0;
    std::string Name;
};

struct SentPacket
{
    WorldSession* Session = nullptr;
    uint16 Opcode = 0;
    int32 Command = -1;
    int32 Error = -1;
    uint8 GuildEventType = 0;
    std::unordered_map<ObjectGuid, RosterEntry> Roster;
};

std::unordered_map<ObjectGuid, RosterEntry> ParseRosterPacket(WorldPacket const& packet)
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

    std::unordered_map<ObjectGuid, RosterEntry> members;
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

        RosterEntry entry;
        entry.Status = status;
        entry.Name = std::move(name);
        members.emplace(guid, std::move(entry));
    }

    return members;
}

class GuildPacketCapture : public ServerScript
{
public:
    GuildPacketCapture() : ServerScript("GuildStatusNoticesPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        SentPacket sent;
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
        {
            sent.Roster = ParseRosterPacket(packet);
        }

        Packets.push_back(std::move(sent));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildPacketCapture();
    }

    static std::vector<SentPacket> ForSession(WorldSession* session, uint16 opcode)
    {
        std::vector<SentPacket> out;
        for (SentPacket const& sent : Packets)
            if (sent.Session == session && sent.Opcode == opcode)
                out.push_back(sent);

        return out;
    }

    static std::vector<uint8> GuildEvents(WorldSession* session)
    {
        std::vector<uint8> events;
        for (SentPacket const& sent : Packets)
            if (sent.Session == session && sent.Opcode == SMSG_GUILD_EVENT)
                events.push_back(sent.GuildEventType);

        return events;
    }

    inline static GuildPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<SentPacket> Packets;
};

class GuildHookInit : public GuildScript
{
public:
    GuildHookInit() : GuildScript("GuildStatusNoticesHookInit", { GUILDHOOK_ON_EVENT }) { }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildHookInit();
    }

    inline static GuildHookInit* Instance = nullptr;
};

class TestGuild : public Guild
{
public:
    explicit TestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_name = "StatusTestGuild";
        m_motd = "Welcome";
        m_bankMoney = 0;
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, 0);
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
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class GuildStatusNoticesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        GuildHookInit::EnsureRegistered();
        GuildPacketCapture::EnsureRegistered();
        GuildPacketCapture::Packets.clear();
        GuildPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));
    }

    void TearDown() override
    {
        GuildPacketCapture::Capturing = false;
        GuildPacketCapture::Packets.clear();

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

    TestPlayer* CreatePlayerInAccessor(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetSocialForTest(sSocialMgr->LoadFromDB(nullptr, player->GetGUID()));
        ObjectAccessor::AddObject<Player>(player);
        AddedPlayers.push_back(player);
        return player;
    }

    void SetUpGuild(TestGuild& guild, TestPlayer* leader, TestPlayer* member = nullptr)
    {
        guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
        guild.AddRankForTest(GR_OFFICER, "Officer", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddRankForTest(GR_VETERAN, "Veteran", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddRankForTest(GR_MEMBER, "Member", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddRankForTest(GR_INITIATE, "Initiate", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddMemberForTest(leader, GR_GUILDMASTER);
        leader->SetInGuild(guild.GetId());
        leader->SetRank(GR_GUILDMASTER);
        guild.SendLoginInfo(leader->GetSession());

        if (member)
        {
            guild.AddMemberForTest(member, GR_MEMBER);
            member->SetInGuild(guild.GetId());
            member->SetRank(GR_MEMBER);
            guild.SendLoginInfo(member->GetSession());
        }

        sGuildMgr->AddGuild(&guild);
        RegisteredGuilds.push_back(guild.GetId());
        DrainQueuedCharacterOperations();
    }

    std::vector<TestPlayer*> AddedPlayers;
    std::vector<uint32> RegisteredGuilds;
};
} // namespace

TEST_F(GuildStatusNoticesTest, ToggleAfkAndDndUpdateGuildRosterStatus)
{
    TestPlayer* leader = CreatePlayerInAccessor(9871, "Gsleader");
    TestPlayer* member = CreatePlayerInAccessor(9872, "Gsmember");
    TestGuild guild(961);
    SetUpGuild(guild, leader, member);

    GuildPacketCapture::Packets.clear();
    member->ToggleAFK();

    Guild::Member const* guildMember = guild.GetMember(member->GetGUID());
    ASSERT_NE(guildMember, nullptr);
    EXPECT_EQ(guildMember->GetFlags(), uint8(GUILDMEMBER_STATUS_ONLINE | GUILDMEMBER_STATUS_AFK));
    EXPECT_TRUE(GuildPacketCapture::ForSession(leader->GetSession(), SMSG_GUILD_ROSTER).empty());

    guild.HandleRoster(leader->GetSession());
    auto rosters = GuildPacketCapture::ForSession(leader->GetSession(), SMSG_GUILD_ROSTER);
    ASSERT_EQ(rosters.size(), 1u);
    ASSERT_NE(rosters[0].Roster.find(member->GetGUID()), rosters[0].Roster.end());
    EXPECT_EQ(rosters[0].Roster.at(member->GetGUID()).Status,
        uint8(GUILDMEMBER_STATUS_ONLINE | GUILDMEMBER_STATUS_AFK));

    member->ToggleAFK();
    EXPECT_EQ(guildMember->GetFlags(), uint8(GUILDMEMBER_STATUS_ONLINE));

    member->ToggleDND();
    EXPECT_EQ(guildMember->GetFlags(), uint8(GUILDMEMBER_STATUS_ONLINE | GUILDMEMBER_STATUS_DND));

    GuildPacketCapture::Packets.clear();
    guild.HandleRoster(leader->GetSession());
    rosters = GuildPacketCapture::ForSession(leader->GetSession(), SMSG_GUILD_ROSTER);
    ASSERT_EQ(rosters.size(), 1u);
    EXPECT_EQ(rosters[0].Roster.at(member->GetGUID()).Status,
        uint8(GUILDMEMBER_STATUS_ONLINE | GUILDMEMBER_STATUS_DND));

    member->ToggleDND();
    EXPECT_EQ(guildMember->GetFlags(), uint8(GUILDMEMBER_STATUS_ONLINE));
}

TEST_F(GuildStatusNoticesTest, AddMemberCopiesStatusAndOmitsSignedOnNotice)
{
    TestPlayer* leader = CreatePlayerInAccessor(9873, "Gjleader");
    TestPlayer* afkJoiner = CreatePlayerInAccessor(9874, "Gjafk");
    TestPlayer* dndJoiner = CreatePlayerInAccessor(9875, "Gjdnd");
    TestGuild guild(962);
    SetUpGuild(guild, leader);
    ASSERT_TRUE(guild.SetName("RenamedStatusGuild"));

    afkJoiner->ToggleAFK();
    dndJoiner->ToggleDND();
    GuildPacketCapture::Packets.clear();

    ASSERT_TRUE(guild.AddMember(afkJoiner->GetGUID()));

    auto const leaderEvents = GuildPacketCapture::GuildEvents(leader->GetSession());
    ASSERT_EQ(leaderEvents.size(), 1u);
    EXPECT_EQ(leaderEvents[0], uint8(GE_JOINED));

    auto const joinerEvents = GuildPacketCapture::GuildEvents(afkJoiner->GetSession());
    ASSERT_EQ(joinerEvents.size(), 2u);
    EXPECT_EQ(joinerEvents[0], uint8(GE_MOTD));
    EXPECT_EQ(joinerEvents[1], uint8(GE_JOINED));

    auto const joinerRosters = GuildPacketCapture::ForSession(afkJoiner->GetSession(), SMSG_GUILD_ROSTER);
    ASSERT_EQ(joinerRosters.size(), 1u);
    ASSERT_NE(joinerRosters[0].Roster.find(afkJoiner->GetGUID()), joinerRosters[0].Roster.end());
    EXPECT_EQ(joinerRosters[0].Roster.at(afkJoiner->GetGUID()).Status,
        uint8(GUILDMEMBER_STATUS_ONLINE | GUILDMEMBER_STATUS_AFK));
    EXPECT_EQ(afkJoiner->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP));

    GuildPacketCapture::Packets.clear();
    ASSERT_TRUE(guild.AddMember(dndJoiner->GetGUID()));

    auto const leaderEvents2 = GuildPacketCapture::GuildEvents(leader->GetSession());
    ASSERT_EQ(leaderEvents2.size(), 1u);
    EXPECT_EQ(leaderEvents2[0], uint8(GE_JOINED));

    Guild::Member const* dndMember = guild.GetMember(dndJoiner->GetGUID());
    ASSERT_NE(dndMember, nullptr);
    EXPECT_EQ(dndMember->GetFlags(), uint8(GUILDMEMBER_STATUS_ONLINE | GUILDMEMBER_STATUS_DND));
}

TEST_F(GuildStatusNoticesTest, UnguildedGuildSlashCommandsSendNotInGuildError)
{
    TestPlayer* solo = CreatePlayerInAccessor(9876, "Gssolo");
    WorldSession* session = solo->GetSession();
    GuildPacketCapture::Packets.clear();

    auto expectError = [&](GuildCommandType expectedCommand, auto&& invoke)
    {
        GuildPacketCapture::Packets.clear();
        invoke();
        auto const results = GuildPacketCapture::ForSession(session, SMSG_GUILD_COMMAND_RESULT);
        ASSERT_EQ(results.size(), 1u) << "command=" << int32(expectedCommand);
        EXPECT_EQ(results[0].Command, int32(expectedCommand));
        EXPECT_EQ(results[0].Error, int32(ERR_GUILD_PLAYER_NOT_IN_GUILD));
    };

    expectError(GUILD_COMMAND_INVITE, [&]()
    {
        WorldPacket data(CMSG_GUILD_INVITE);
        data << std::string("Target");
        WorldPackets::Guild::GuildInviteByName packet(std::move(data));
        packet.Read();
        session->HandleGuildInviteOpcode(packet);
    });

    expectError(GUILD_COMMAND_REMOVE, [&]()
    {
        WorldPacket data(CMSG_GUILD_REMOVE);
        data << std::string("Target");
        WorldPackets::Guild::GuildOfficerRemoveMember packet(std::move(data));
        packet.Read();
        session->HandleGuildRemoveOpcode(packet);
    });

    expectError(GUILD_COMMAND_CREATE, [&]()
    {
        WorldPacket data(CMSG_GUILD_INFO);
        WorldPackets::Guild::GuildGetInfo packet(std::move(data));
        packet.Read();
        session->HandleGuildInfoOpcode(packet);
    });

    expectError(GUILD_COMMAND_PROMOTE, [&]()
    {
        WorldPacket data(CMSG_GUILD_PROMOTE);
        data << std::string("");
        WorldPackets::Guild::GuildPromoteMember packet(std::move(data));
        packet.Read();
        session->HandleGuildPromoteOpcode(packet);
    });

    expectError(GUILD_COMMAND_DEMOTE, [&]()
    {
        WorldPacket data(CMSG_GUILD_DEMOTE);
        data << std::string("");
        WorldPackets::Guild::GuildDemoteMember packet(std::move(data));
        packet.Read();
        session->HandleGuildDemoteOpcode(packet);
    });

    expectError(GUILD_COMMAND_QUIT, [&]()
    {
        WorldPacket data(CMSG_GUILD_LEAVE);
        WorldPackets::Guild::GuildLeave packet(std::move(data));
        packet.Read();
        session->HandleGuildLeaveOpcode(packet);
    });

    expectError(GUILD_COMMAND_CHANGE_LEADER, [&]()
    {
        WorldPacket data(CMSG_GUILD_LEADER);
        data << std::string("");
        WorldPackets::Guild::GuildSetGuildMaster packet(std::move(data));
        packet.Read();
        session->HandleGuildLeaderOpcode(packet);
    });

    expectError(GUILD_COMMAND_EDIT_MOTD, [&]()
    {
        WorldPacket data(CMSG_GUILD_MOTD);
        data << std::string("Hello");
        WorldPackets::Guild::GuildUpdateMotdText packet(std::move(data));
        packet.Read();
        session->HandleGuildMOTDOpcode(packet);
    });
}

TEST_F(GuildStatusNoticesTest, UnguildedGuildAndOfficerChatSendNotInGuildError)
{
    TestPlayer* solo = CreatePlayerInAccessor(9877, "Gschatsolo");
    WorldSession* session = solo->GetSession();

    auto sendChat = [&](uint32 chatType, uint32 lang, std::string const& msg)
    {
        WorldPacket data(CMSG_MESSAGECHAT);
        data << chatType << lang << msg;
        session->HandleMessagechatOpcode(data);
    };

    GuildPacketCapture::Packets.clear();
    sendChat(CHAT_MSG_GUILD, LANG_ZOMBIE, "hello");
    auto results = GuildPacketCapture::ForSession(session, SMSG_GUILD_COMMAND_RESULT);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Command, int32(GUILD_COMMAND_GUILD_CHAT));
    EXPECT_EQ(results[0].Error, int32(ERR_GUILD_PLAYER_NOT_IN_GUILD));

    GuildPacketCapture::Packets.clear();
    sendChat(CHAT_MSG_OFFICER, LANG_ZOMBIE, "hello");
    results = GuildPacketCapture::ForSession(session, SMSG_GUILD_COMMAND_RESULT);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Command, int32(GUILD_COMMAND_GUILD_CHAT));
    EXPECT_EQ(results[0].Error, int32(ERR_GUILD_PLAYER_NOT_IN_GUILD));

    // Messages of add-ons are allowed, but get no error
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ADDON_CHANNEL)).WillByDefault(testing::Return(true));
    GuildPacketCapture::Packets.clear();
    sendChat(CHAT_MSG_GUILD, LANG_ADDON, "pfx\tmsg");
    EXPECT_TRUE(GuildPacketCapture::ForSession(session, SMSG_GUILD_COMMAND_RESULT).empty());
}
