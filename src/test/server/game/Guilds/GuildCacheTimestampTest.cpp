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
#include "ObjectAccessor.h"
#include "SocialMgr.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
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

class GuildCacheTimestampTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));

        Leader = CreatePlayerInAccessor(9851, "Gtsleader");
        Member = CreatePlayerInAccessor(9852, "Gtsmember");
    }

    void TearDown() override
    {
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

    void SetUpGuild(TestGuild& guild)
    {
        guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
        guild.AddRankForTest(GR_OFFICER, "Officer", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddRankForTest(GR_VETERAN, "Veteran", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddRankForTest(GR_MEMBER, "Member", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddRankForTest(GR_INITIATE, "Initiate", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddMemberForTest(Leader, GR_GUILDMASTER);
        guild.AddMemberForTest(Member, GR_MEMBER);
        Leader->SetInGuild(guild.GetId());
        Member->SetInGuild(guild.GetId());
        guild.SendLoginInfo(Leader->GetSession());
        guild.SendLoginInfo(Member->GetSession());
        DrainQueuedCharacterOperations();
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Member = nullptr;
    std::vector<TestPlayer*> AddedPlayers;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(GuildCacheTimestampTest, LoginAfterAChangeSetsGuildTimestampAndLeaveClearsIt)
{
    TestGuild guild(951);
    SetUpGuild(guild);

    EXPECT_EQ(Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), 0u);
    ASSERT_TRUE(guild.SetName("RenamedGuild"));

    // The member was offline during the change
    Member->SetUInt32Value(PLAYER_GUILD_TIMESTAMP, 0);
    guild.SendLoginInfo(Member->GetSession());

    uint32 const leaderTs = Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP);
    EXPECT_NE(leaderTs, 0u);
    EXPECT_EQ(Member->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), leaderTs);

    Member->SetInGuild(0);
    EXPECT_EQ(Member->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(GuildCacheTimestampTest, EmblemSaveAdvancesGuildTimestampOnOnlineMembers)
{
    TestGuild guild(952);
    SetUpGuild(guild);
    Leader->SetMoney(50 * GOLD);

    uint32 const initial = Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP);

    EmblemInfo firstEmblem(1, 2, 3, 4, 5);
    guild.HandleSetEmblem(Leader->GetSession(), firstEmblem);

    uint32 const afterFirst = Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP);
    EXPECT_GT(afterFirst, initial);
    EXPECT_EQ(Member->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), afterFirst);

    EmblemInfo secondEmblem(2, 3, 4, 5, 6);
    guild.HandleSetEmblem(Leader->GetSession(), secondEmblem);

    uint32 const afterSecond = Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP);
    EXPECT_GT(afterSecond, afterFirst);
    EXPECT_EQ(Member->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), afterSecond);
}

// cppcheck-suppress syntaxError
TEST_F(GuildCacheTimestampTest, GuildRenameAdvancesGuildTimestampOnOnlineMembers)
{
    TestGuild guild(953);
    SetUpGuild(guild);

    uint32 const initial = Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP);
    ASSERT_TRUE(guild.SetName("RenamedGuild"));

    uint32 const afterRename = Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP);
    EXPECT_GT(afterRename, initial);
    EXPECT_EQ(Member->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), afterRename);
}

// cppcheck-suppress syntaxError
TEST_F(GuildCacheTimestampTest, RankNameAndCountChangesAdvanceGuildTimestamp)
{
    TestGuild guild(954);
    SetUpGuild(guild);

    uint32 const initial = Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP);

    // Changing only rights without changing the rank name does not invalidate cached guild info.
    std::array<GuildBankRightsAndSlots, GUILD_BANK_MAX_TABS> bankRights{};
    guild.HandleSetRankInfo(Leader->GetSession(), GR_MEMBER, "Member", GR_RIGHT_GCHATLISTEN, 0, bankRights);
    EXPECT_EQ(Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), initial);
    EXPECT_EQ(Member->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), initial);

    // Renaming a rank advances the timestamp for online members.
    guild.HandleSetRankInfo(Leader->GetSession(), GR_MEMBER, "Raider", GR_RIGHT_GCHATLISTEN, 0, bankRights);
    uint32 const afterRankRename = Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP);
    EXPECT_GT(afterRankRename, initial);
    EXPECT_EQ(Member->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), afterRankRename);

    // Adding a rank advances the timestamp.
    guild.HandleAddNewRank(Leader->GetSession(), "Trial");
    uint32 const afterRankAdd = Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP);
    EXPECT_GT(afterRankAdd, afterRankRename);
    EXPECT_EQ(Member->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), afterRankAdd);

    // Removing a rank advances the timestamp.
    guild.HandleRemoveRank(Leader->GetSession(), 5);
    uint32 const afterRankRemove = Leader->GetUInt32Value(PLAYER_GUILD_TIMESTAMP);
    EXPECT_GT(afterRankRemove, afterRankAdd);
    EXPECT_EQ(Member->GetUInt32Value(PLAYER_GUILD_TIMESTAMP), afterRankRemove);
}
