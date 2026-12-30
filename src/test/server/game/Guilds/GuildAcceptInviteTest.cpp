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
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "GuildPackets.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_GUILD_ID = 913001;
constexpr uint32 DISBANDED_GUILD_ID = 913002;
constexpr uint32 OTHER_GUILD_ID = 913003;

class GuildAcceptPacketCapture : public ServerScript
{
public:
    GuildAcceptPacketCapture() : ServerScript("GuildAcceptInviteCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Active && packet.GetOpcode() == SMSG_GUILD_COMMAND_RESULT)
            CommandResults.push_back(session);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildAcceptPacketCapture();
    }

    static size_t CommandResultCount(WorldSession* session)
    {
        size_t count = 0;
        for (WorldSession* sentTo : CommandResults)
            if (sentTo == session)
                ++count;

        return count;
    }

    inline static GuildAcceptPacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<WorldSession*> CommandResults;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class TestAcceptGuild : public Guild
{
public:
    explicit TestAcceptGuild(uint32 guildId, ObjectGuid leaderGuid)
    {
        m_id = guildId;
        m_name = "TestAcceptGuild";
        m_leaderGuid = leaderGuid;
        m_ranks.emplace_back(m_id, GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, 0);
        m_ranks.emplace_back(m_id, GR_INITIATE, "Initiate", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK, 0);
        m_members.emplace(std::piecewise_construct, std::forward_as_tuple(leaderGuid.GetCounter()),
            std::forward_as_tuple(m_id, leaderGuid, GR_GUILDMASTER));
    }
};

class GuildAcceptInviteTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GuildAcceptPacketCapture::EnsureRegistered();
        ScriptRegistry<GuildScript>::InitEnabledHooksIfNeeded(GUILDHOOK_END);

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_TRIAL_RESTRICTION_GUILD)).WillByDefault(Return(false));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GUILD)).WillByDefault(Return(false));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_MEMBER_LIMIT)).WillByDefault(Return(0));

        Leader = CreateNamedPlayer(91311, "Guildlead", RACE_HUMAN, TEAM_ALLIANCE);
        Invitee = CreateNamedPlayer(91312, "Guildinv", RACE_HUMAN, TEAM_ALLIANCE);

        GuildObj = new TestAcceptGuild(TEST_GUILD_ID, Leader->GetGUID());
        sGuildMgr->AddGuild(GuildObj);

        GuildAcceptPacketCapture::CommandResults.clear();
        GuildAcceptPacketCapture::Active = true;
    }

    void TearDown() override
    {
        GuildAcceptPacketCapture::Active = false;
        GuildAcceptPacketCapture::CommandResults.clear();

        sGuildMgr->RemoveGuild(TEST_GUILD_ID);
        delete GuildObj;
        GuildObj = nullptr;

        for (TestPlayer* player : _added)
        {
            ObjectAccessor::RemoveObject<Player>(player);
            sCharacterCache->DeleteCharacterCacheEntry(player->GetGUID(), player->GetName());
        }
        _added.clear();

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateNamedPlayer(ObjectGuid::LowType guidLow, std::string const& name, uint8 race, TeamId teamId)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetRaceForTest(race);
        player->setTeamId(teamId);
        ObjectAccessor::AddObject<Player>(player);
        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), guidLow, name, GENDER_MALE, race, CLASS_WARRIOR, 80);
        _added.push_back(player);
        return player;
    }

    static void SendAcceptOpcode(TestPlayer* player)
    {
        WorldPacket raw(CMSG_GUILD_ACCEPT, 0);
        WorldPackets::Guild::AcceptGuildInvite packet(std::move(raw));
        player->GetSession()->HandleGuildAcceptOpcode(packet);
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Invitee = nullptr;
    TestAcceptGuild* GuildObj = nullptr;

private:
    std::vector<TestPlayer*> _added;
};
}

// cppcheck-suppress syntaxError
TEST_F(GuildAcceptInviteTest, AcceptDisbandedGuildClearsInvite)
{
    Invitee->SetGuildIdInvited(DISBANDED_GUILD_ID);

    SendAcceptOpcode(Invitee);

    EXPECT_EQ(Invitee->GetGuildIdInvited(), 0u);
    EXPECT_EQ(GuildAcceptPacketCapture::CommandResultCount(Invitee->GetSession()), 0u);
}

TEST_F(GuildAcceptInviteTest, AcceptWhenAlreadyInGuildClearsInvite)
{
    Invitee->SetInGuild(OTHER_GUILD_ID);
    Invitee->SetGuildIdInvited(TEST_GUILD_ID);

    SendAcceptOpcode(Invitee);

    EXPECT_EQ(Invitee->GetGuildIdInvited(), 0u);
    EXPECT_EQ(Invitee->GetGuildId(), OTHER_GUILD_ID);
}

TEST_F(GuildAcceptInviteTest, AcceptFromOpposingFactionClearsInvite)
{
    TestPlayer* hordeInvitee = CreateNamedPlayer(91313, "Guildhorde", RACE_ORC, TEAM_HORDE);
    hordeInvitee->SetGuildIdInvited(TEST_GUILD_ID);

    SendAcceptOpcode(hordeInvitee);

    EXPECT_EQ(hordeInvitee->GetGuildIdInvited(), 0u);
    EXPECT_EQ(hordeInvitee->GetGuildId(), 0u);
    EXPECT_EQ(GuildObj->GetMember(hordeInvitee->GetGUID()), nullptr);
}
