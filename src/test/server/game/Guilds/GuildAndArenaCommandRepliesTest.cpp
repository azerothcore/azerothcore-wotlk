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
#include "ArenaTeam.h"
#include "ArenaTeamMgr.h"
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "GuildPackets.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Language.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PetitionMgr.h"
#include "Player.h"
#include "ScriptDefines/ArenaTeamScript.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SocialMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstddef>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_GUILD_A_ID = 914001;
constexpr uint32 TEST_GUILD_B_ID = 914002;
constexpr uint32 TEST_ARENA_TEAM_ID = 914003;
constexpr uint32 OTHER_GUILD_ID = 914004;

struct CapturedGuildCommandResult
{
    int32 Command = 0;
    std::string Name;
    int32 Result = 0;
};

struct CapturedArenaCommandResult
{
    uint32 Action = 0;
    std::string Team;
    std::string Player;
    uint32 Error = 0;
};

class RepliesPacketCapture : public ServerScript
{
public:
    RepliesPacketCapture() : ServerScript("GuildAndArenaRepliesCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_GUILD_DECLINE)
        {
            WorldPacket copy(packet);
            std::string name;
            copy >> name;
            GuildDeclines.emplace_back(session, std::move(name));
        }
        else if (opcode == SMSG_GUILD_COMMAND_RESULT)
        {
            WorldPacket copy(packet);
            CapturedGuildCommandResult res;
            copy >> res.Command >> res.Name >> res.Result;
            GuildResults.emplace_back(session, std::move(res));
        }
        else if (opcode == SMSG_ARENA_TEAM_COMMAND_RESULT)
        {
            WorldPacket copy(packet);
            CapturedArenaCommandResult res;
            copy >> res.Action >> res.Team >> res.Player >> res.Error;
            ArenaResults.emplace_back(session, std::move(res));
        }
        else if (opcode == SMSG_GUILD_INVITE || opcode == SMSG_ARENA_TEAM_INVITE)
            Invites.emplace_back(session, opcode);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new RepliesPacketCapture();
    }

    static void Clear()
    {
        GuildDeclines.clear();
        GuildResults.clear();
        ArenaResults.clear();
        Invites.clear();
    }

    static std::vector<std::string> DeclinesFor(WorldSession* session)
    {
        std::vector<std::string> out;
        for (auto const& [sentTo, name] : GuildDeclines)
            if (sentTo == session)
                out.push_back(name);

        return out;
    }

    static std::vector<CapturedGuildCommandResult> GuildResultsFor(WorldSession* session)
    {
        std::vector<CapturedGuildCommandResult> out;
        for (auto const& [sentTo, res] : GuildResults)
            if (sentTo == session)
                out.push_back(res);

        return out;
    }

    static std::vector<CapturedArenaCommandResult> ArenaResultsFor(WorldSession* session)
    {
        std::vector<CapturedArenaCommandResult> out;
        for (auto const& [sentTo, res] : ArenaResults)
            if (sentTo == session)
                out.push_back(res);

        return out;
    }

    static std::size_t InviteCount(WorldSession* session, uint16 opcode)
    {
        std::size_t count = 0;
        for (auto const& [sentTo, sentOpcode] : Invites)
            if (sentTo == session && sentOpcode == opcode)
                ++count;

        return count;
    }

    inline static RepliesPacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<std::pair<WorldSession*, std::string>> GuildDeclines;
    inline static std::vector<std::pair<WorldSession*, CapturedGuildCommandResult>> GuildResults;
    inline static std::vector<std::pair<WorldSession*, CapturedArenaCommandResult>> ArenaResults;
    inline static std::vector<std::pair<WorldSession*, uint16>> Invites;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class RepliesTestGuild : public Guild
{
public:
    RepliesTestGuild(uint32 guildId, std::string_view name)
    {
        m_id = guildId;
        m_name = name;
        m_ranks.emplace_back(m_id, GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, 0);
        m_ranks.emplace_back(m_id, GR_OFFICER, "Officer",
            GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK | GR_RIGHT_INVITE, 0);
        m_ranks.emplace_back(m_id, GR_INITIATE, "Initiate", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK, 0);
    }

    void AddMemberForTest(Player* player, uint8 rankId)
    {
        auto [it, inserted] = m_members.emplace(std::piecewise_construct,
            std::forward_as_tuple(player->GetGUID().GetCounter()),
            std::forward_as_tuple(m_id, player->GetGUID(), rankId));
        if (inserted)
            it->second.SetStats(player);

        if (rankId == GR_GUILDMASTER)
            m_leaderGuid = player->GetGUID();

        player->SetInGuild(m_id);
        player->SetRank(rankId);
    }
};

struct ArenaTeamTestAccess : public ArenaTeam
{
    static ArenaTeam* Create(uint32 id, Player* captain, std::string const& name)
    {
        ArenaTeam* team = new ArenaTeam();
        team->*(&ArenaTeamTestAccess::TeamId) = id;
        team->*(&ArenaTeamTestAccess::Type) = uint8(ARENA_TEAM_2v2);
        team->*(&ArenaTeamTestAccess::TeamName) = name;
        team->*(&ArenaTeamTestAccess::CaptainGuid) = captain->GetGUID();

        ArenaTeamMember member{};
        member.Guid = captain->GetGUID();
        member.Name = captain->GetName();
        member.Class = captain->getClass();
        member.MatchMakerRating = 1500;
        member.MaxMMR = 1500;
        (team->*(&ArenaTeamTestAccess::Members)).push_back(member);
        captain->SetInArenaTeam(team->GetId(), team->GetSlot(), team->GetType());
        return team;
    }
};

class GuildAndArenaCommandRepliesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        RepliesPacketCapture::EnsureRegistered();
        ScriptRegistry<ArenaTeamScript>::InitEnabledHooksIfNeeded(ARENATEAMHOOK_END);
        ScriptRegistry<GuildScript>::InitEnabledHooksIfNeeded(GUILDHOOK_END);
        ScriptRegistry<PlayerScript>::InitEnabledHooksIfNeeded(PLAYERHOOK_END);

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GUILD)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_ARENA)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_TRIAL_RESTRICTION_GUILD)).WillByDefault(Return(false));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(80));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MIN_PETITION_SIGNS)).WillByDefault(Return(1));

        sObjectMgr->AddAcoreStringForTest(LANG_GUILD_MASTER, LOCALE_enUS, "Guild Master");
        sObjectMgr->AddAcoreStringForTest(LANG_GUILD_OFFICER, LOCALE_enUS, "Officer");
        sObjectMgr->AddAcoreStringForTest(LANG_GUILD_VETERAN, LOCALE_enUS, "Veteran");
        sObjectMgr->AddAcoreStringForTest(LANG_GUILD_MEMBER, LOCALE_enUS, "Member");
        sObjectMgr->AddAcoreStringForTest(LANG_GUILD_INITIATE, LOCALE_enUS, "Initiate");

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        uint32 const maxEntry = GUILD_CHARTER;
        if (templates->size() <= maxEntry)
            templates->resize(maxEntry + 1, nullptr);

        _savedGuildCharter = (*templates)[GUILD_CHARTER];

        _guildCharterTemplate.ItemId = GUILD_CHARTER;
        _guildCharterTemplate.Class = ITEM_CLASS_QUEST;
        _guildCharterTemplate.InventoryType = INVTYPE_NON_EQUIP;
        _guildCharterTemplate.Stackable = 1;
        (*templates)[GUILD_CHARTER] = &_guildCharterTemplate;

        RepliesPacketCapture::Clear();
        RepliesPacketCapture::Active = true;
    }

    void TearDown() override
    {
        RepliesPacketCapture::Active = false;
        RepliesPacketCapture::Clear();

        for (ObjectGuid const& petitionGuid : _petitions)
            sPetitionMgr->RemovePetition(petitionGuid);
        _petitions.clear();

        if (Guild* created = sGuildMgr->GetGuildByName("FoundedGuild"))
        {
            sGuildMgr->RemoveGuild(created->GetId());
            delete created;
        }

        for (Guild* guild : _ownedGuilds)
        {
            sGuildMgr->RemoveGuild(guild->GetId());
            delete guild;
        }
        _ownedGuilds.clear();

        for (ArenaTeam* team : _ownedTeams)
        {
            sArenaTeamMgr->RemoveArenaTeam(team->GetId());
            delete team;
        }
        _ownedTeams.clear();

        for (TestPlayer* player : _addedPlayers)
        {
            ObjectAccessor::RemoveObject<Player>(player);
            player->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(player->GetGUID());
            sCharacterCache->DeleteCharacterCacheEntry(player->GetGUID(), player->GetName());
        }
        _addedPlayers.clear();

        sObjectMgr->RemoveAcoreStringForTest(LANG_GUILD_MASTER);
        sObjectMgr->RemoveAcoreStringForTest(LANG_GUILD_OFFICER);
        sObjectMgr->RemoveAcoreStringForTest(LANG_GUILD_VETERAN);
        sObjectMgr->RemoveAcoreStringForTest(LANG_GUILD_MEMBER);
        sObjectMgr->RemoveAcoreStringForTest(LANG_GUILD_INITIATE);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[GUILD_CHARTER] = _savedGuildCharter;
        templates->resize(_oldTemplateSize);

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateNamedPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetRaceForTest(RACE_HUMAN);
        player->setTeamId(TEAM_ALLIANCE);
        player->SetLevel(80);
        player->SetSocialForTest(sSocialMgr->LoadFromDB(nullptr, player->GetGUID()));
        ObjectAccessor::AddObject<Player>(player);
        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), guidLow, name, GENDER_MALE, RACE_HUMAN,
            CLASS_WARRIOR, 80);
        _addedPlayers.push_back(player);
        return player;
    }

    RepliesTestGuild* RegisterGuild(uint32 guildId, std::string_view name)
    {
        auto* guild = new RepliesTestGuild(guildId, name);
        sGuildMgr->AddGuild(guild);
        _ownedGuilds.push_back(guild);
        return guild;
    }

    ArenaTeam* RegisterArenaTeam(uint32 teamId, Player* captain, std::string const& name)
    {
        ArenaTeam* team = ArenaTeamTestAccess::Create(teamId, captain, name);
        sArenaTeamMgr->AddArenaTeam(team);
        _ownedTeams.push_back(team);
        return team;
    }

    ObjectGuid GiveCharterItem(Player* owner, uint32 entry, std::string const& name, uint32 type, uint32 petitionId)
    {
        Item* charter = Item::CreateItem(entry, 1, owner);
        uint16 const bagSlot = (INVENTORY_SLOT_BAG_0 << 8) | INVENTORY_SLOT_ITEM_START;
        owner->StoreItem({ ItemPosCount(bagSlot, 1) }, charter, true);
        ObjectGuid const guid = charter->GetGUID();
        sPetitionMgr->AddPetition(guid, owner->GetGUID(), name, type, petitionId);
        _petitions.push_back(guid);
        return guid;
    }

    static void SendGuildDecline(Player* player)
    {
        WorldPacket raw(CMSG_GUILD_DECLINE, 0);
        WorldPackets::Guild::GuildDeclineInvitation packet(std::move(raw));
        player->GetSession()->HandleGuildDeclineOpcode(packet);
    }

    static void SendGuildAccept(Player* player)
    {
        WorldPacket raw(CMSG_GUILD_ACCEPT, 0);
        WorldPackets::Guild::AcceptGuildInvite packet(std::move(raw));
        player->GetSession()->HandleGuildAcceptOpcode(packet);
    }

    static void SendArenaInvite(Player* captain, uint32 teamId, std::string const& targetName)
    {
        WorldPacket packet(CMSG_ARENA_TEAM_INVITE, 4 + targetName.size() + 1);
        packet << teamId << targetName;
        captain->GetSession()->HandleArenaTeamInviteOpcode(packet);
    }

private:
    ItemTemplate _guildCharterTemplate{};
    ItemTemplate* _savedGuildCharter = nullptr;
    std::size_t _oldTemplateSize = 0;
    std::vector<TestPlayer*> _addedPlayers;
    std::vector<Guild*> _ownedGuilds;
    std::vector<ArenaTeam*> _ownedTeams;
    std::vector<ObjectGuid> _petitions;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(GuildAndArenaCommandRepliesTest, GuildDeclineNotifiesInviterAcrossMapsAndClearsState)
{
    TestPlayer* leader = CreateNamedPlayer(91411, "Glead");
    TestPlayer* officer = CreateNamedPlayer(91412, "Gofficer");
    TestPlayer* invitee = CreateNamedPlayer(91413, "Ginvitee");

    RepliesTestGuild* guild = RegisterGuild(TEST_GUILD_A_ID, "DeclineGuild");
    guild->AddMemberForTest(leader, GR_GUILDMASTER);
    guild->AddMemberForTest(officer, GR_OFFICER);

    guild->HandleInviteMember(officer->GetSession(), invitee->GetName());
    EXPECT_EQ(invitee->GetGuildIdInvited(), TEST_GUILD_A_ID);

    // Simulate the inviter being off the invitee's map (e.g. another map or map transfer) while still connected.
    officer->RemoveFromWorld();

    SendGuildDecline(invitee);

    EXPECT_EQ(invitee->GetGuildIdInvited(), 0u);

    auto const declines = RepliesPacketCapture::DeclinesFor(officer->GetSession());
    ASSERT_EQ(declines.size(), 1u);
    EXPECT_EQ(declines[0], invitee->GetName());

    // A repeated decline packet must not notify the inviter again.
    SendGuildDecline(invitee);
    EXPECT_EQ(RepliesPacketCapture::DeclinesFor(officer->GetSession()).size(), 1u);
}

TEST_F(GuildAndArenaCommandRepliesTest, GuildDeclineSkipsOfflineFormerMemberAndReplacedInvite)
{
    TestPlayer* leaderA = CreateNamedPlayer(91421, "Leadera");
    TestPlayer* officerA = CreateNamedPlayer(91422, "Officera");
    TestPlayer* leaderB = CreateNamedPlayer(91423, "Leaderb");
    TestPlayer* invitee1 = CreateNamedPlayer(91424, "Invone");
    TestPlayer* invitee2 = CreateNamedPlayer(91425, "Invtwo");
    TestPlayer* invitee3 = CreateNamedPlayer(91426, "Invthree");

    RepliesTestGuild* guildA = RegisterGuild(TEST_GUILD_A_ID, "GuildA");
    guildA->AddMemberForTest(leaderA, GR_GUILDMASTER);
    guildA->AddMemberForTest(officerA, GR_OFFICER);

    RepliesTestGuild* guildB = RegisterGuild(TEST_GUILD_B_ID, "GuildB");
    guildB->AddMemberForTest(leaderB, GR_GUILDMASTER);

    // Replaced invite without an inviter clears the old inviter.
    guildA->HandleInviteMember(officerA->GetSession(), invitee1->GetName());
    invitee1->SetGuildIdInvited(TEST_GUILD_B_ID);
    SendGuildDecline(invitee1);
    EXPECT_TRUE(RepliesPacketCapture::DeclinesFor(officerA->GetSession()).empty());

    // Accepting clears the inviter so a later decline after leaving notifies nobody.
    guildA->HandleInviteMember(officerA->GetSession(), invitee1->GetName());
    SendGuildAccept(invitee1);

    // Inviter left the guild before the decline.
    guildA->HandleInviteMember(officerA->GetSession(), invitee2->GetName());
    guildA->DeleteMember(officerA->GetGUID());
    SendGuildDecline(invitee2);
    EXPECT_TRUE(RepliesPacketCapture::DeclinesFor(officerA->GetSession()).empty());

    // Inviter went offline before the decline.
    guildA->HandleInviteMember(leaderA->GetSession(), invitee3->GetName());
    ObjectAccessor::RemoveObject<Player>(leaderA);
    SendGuildDecline(invitee3);
    ObjectAccessor::AddObject<Player>(leaderA);
    EXPECT_TRUE(RepliesPacketCapture::DeclinesFor(leaderA->GetSession()).empty());

    // A fresh invite from guild B still notifies its inviter on decline.
    guildB->HandleInviteMember(leaderB->GetSession(), invitee3->GetName());
    SendGuildDecline(invitee3);
    auto const declinesB = RepliesPacketCapture::DeclinesFor(leaderB->GetSession());
    ASSERT_EQ(declinesB.size(), 1u);
    EXPECT_EQ(declinesB[0], invitee3->GetName());
}

TEST_F(GuildAndArenaCommandRepliesTest, GuildCommandsOnNonMemberReplyNotInGuild)
{
    TestPlayer* leader = CreateNamedPlayer(91431, "Cmdlead");
    RepliesTestGuild* guild = RegisterGuild(TEST_GUILD_A_ID, "CmdGuild");
    guild->AddMemberForTest(leader, GR_GUILDMASTER);

    guild->HandleUpdateMemberRank(leader->GetSession(), "Outsider", false);
    guild->HandleUpdateMemberRank(leader->GetSession(), "Outsider", true);
    guild->HandleRemoveMember(leader->GetSession(), "Outsider");
    guild->HandleSetLeader(leader->GetSession(), "Outsider");
    guild->HandleSetMemberNote(leader->GetSession(), "Outsider", "pub", true);
    guild->HandleSetMemberNote(leader->GetSession(), "Outsider", "off", false);

    // Naming self for /gleader stays silent.
    guild->HandleSetLeader(leader->GetSession(), leader->GetName());

    auto const results = RepliesPacketCapture::GuildResultsFor(leader->GetSession());
    ASSERT_EQ(results.size(), 6u);

    int32 const expectedCommands[6] =
    {
        GUILD_COMMAND_PROMOTE,
        GUILD_COMMAND_DEMOTE,
        GUILD_COMMAND_REMOVE,
        GUILD_COMMAND_CHANGE_LEADER,
        GUILD_COMMAND_PUBLIC_NOTE,
        GUILD_COMMAND_PUBLIC_NOTE
    };
    for (std::size_t i = 0; i < 6; ++i)
    {
        EXPECT_EQ(results[i].Command, expectedCommands[i]);
        EXPECT_EQ(results[i].Name, "Outsider");
        EXPECT_EQ(results[i].Result, int32(ERR_GUILD_PLAYER_NOT_IN_GUILD_S));
    }
}

TEST_F(GuildAndArenaCommandRepliesTest, GuildInviteToIgnoringPlayerRepliesIgnoringYou)
{
    TestPlayer* leader = CreateNamedPlayer(91441, "Ignlead");
    TestPlayer* invitee = CreateNamedPlayer(91442, "Igninv");
    invitee->GetSocial()->SetSocialEntryForTest(leader->GetGUID(), SOCIAL_FLAG_IGNORED, "");

    RepliesTestGuild* guild = RegisterGuild(TEST_GUILD_A_ID, "IgnGuild");
    guild->AddMemberForTest(leader, GR_GUILDMASTER);

    guild->HandleInviteMember(leader->GetSession(), invitee->GetName());

    EXPECT_EQ(invitee->GetGuildIdInvited(), 0u);
    EXPECT_EQ(RepliesPacketCapture::InviteCount(invitee->GetSession(), SMSG_GUILD_INVITE), 0u);

    auto const results = RepliesPacketCapture::GuildResultsFor(leader->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Command, int32(GUILD_COMMAND_INVITE));
    EXPECT_EQ(results[0].Name, invitee->GetName());
    EXPECT_EQ(results[0].Result, int32(ERR_GUILD_IGNORING_YOU_S));
}

TEST_F(GuildAndArenaCommandRepliesTest, ArenaTeamInviteConfirmsToInviterAndReportsIgnore)
{
    TestPlayer* captain = CreateNamedPlayer(91451, "Arenacap");
    TestPlayer* invitee = CreateNamedPlayer(91452, "Arenainv");
    TestPlayer* ignoring = CreateNamedPlayer(91453, "Arenaign");
    ignoring->GetSocial()->SetSocialEntryForTest(captain->GetGUID(), SOCIAL_FLAG_IGNORED, "");

    ArenaTeam* team = RegisterArenaTeam(TEST_ARENA_TEAM_ID, captain, "SharpBlades");

    SendArenaInvite(captain, team->GetId(), invitee->GetName());
    EXPECT_EQ(invitee->GetArenaTeamIdInvited(), team->GetId());
    EXPECT_EQ(RepliesPacketCapture::InviteCount(invitee->GetSession(), SMSG_ARENA_TEAM_INVITE), 1u);

    SendArenaInvite(captain, team->GetId(), ignoring->GetName());
    EXPECT_EQ(ignoring->GetArenaTeamIdInvited(), 0u);
    EXPECT_EQ(RepliesPacketCapture::InviteCount(ignoring->GetSession(), SMSG_ARENA_TEAM_INVITE), 0u);

    auto const results = RepliesPacketCapture::ArenaResultsFor(captain->GetSession());
    ASSERT_EQ(results.size(), 2u);

    EXPECT_EQ(results[0].Action, uint32(ERR_ARENA_TEAM_INVITE_SS));
    EXPECT_EQ(results[0].Team, "SharpBlades");
    EXPECT_EQ(results[0].Player, invitee->GetName());
    EXPECT_EQ(results[0].Error, 0u);

    EXPECT_EQ(results[1].Action, uint32(ERR_ARENA_TEAM_INVITE_SS));
    EXPECT_EQ(results[1].Team, "");
    EXPECT_EQ(results[1].Player, ignoring->GetName());
    EXPECT_EQ(results[1].Error, uint32(ERR_ARENA_TEAM_IGNORING_YOU_S));
}

TEST_F(GuildAndArenaCommandRepliesTest, GuildCharterTurnInSendsFounderOnceToOnlineSigners)
{
    TestPlayer* owner = CreateNamedPlayer(91461, "Gowner");
    TestPlayer* signer = CreateNamedPlayer(91462, "Gsigner");
    TestPlayer* alreadyGuilded = CreateNamedPlayer(91463, "Gtaken");
    alreadyGuilded->SetInGuild(OTHER_GUILD_ID);

    ObjectGuid const petitionGuid = GiveCharterItem(owner, GUILD_CHARTER, "FoundedGuild", GUILD_CHARTER_TYPE, 91461);
    sPetitionMgr->AddSignature(petitionGuid, signer->GetSession()->GetAccountId(), signer->GetGUID());
    sPetitionMgr->AddSignature(petitionGuid, alreadyGuilded->GetSession()->GetAccountId(), alreadyGuilded->GetGUID());

    WorldPacket turnIn(CMSG_TURN_IN_PETITION, 8);
    turnIn << petitionGuid;
    owner->GetSession()->HandleTurnInPetitionOpcode(turnIn);

    auto const ownerResults = RepliesPacketCapture::GuildResultsFor(owner->GetSession());
    ASSERT_EQ(ownerResults.size(), 1u);
    EXPECT_EQ(ownerResults[0].Command, int32(GUILD_COMMAND_CREATE));
    EXPECT_EQ(ownerResults[0].Name, "FoundedGuild");
    EXPECT_EQ(ownerResults[0].Result, int32(ERR_GUILD_COMMAND_SUCCESS));

    auto const signerResults = RepliesPacketCapture::GuildResultsFor(signer->GetSession());
    ASSERT_EQ(signerResults.size(), 1u);
    EXPECT_EQ(signerResults[0].Command, int32(GUILD_COMMAND_FOUNDER));
    EXPECT_EQ(signerResults[0].Name, "FoundedGuild");
    EXPECT_EQ(signerResults[0].Result, int32(ERR_GUILD_COMMAND_SUCCESS));

    EXPECT_TRUE(RepliesPacketCapture::GuildResultsFor(alreadyGuilded->GetSession()).empty());
}
