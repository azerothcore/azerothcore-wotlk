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
#include "Field.h"
#include "Guild.h"
#include "IntegrationTestFixture.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
struct QueryEmblemFields
{
    uint32 GuildId = 0;
    std::string GuildName;
    int32 Style = 0;
    int32 Color = 0;
    int32 BorderStyle = 0;
    int32 BorderColor = 0;
    int32 BackgroundColor = 0;
    uint32 RankCount = 0;
    bool FullyRead = false;
};

class GuildEmblemPacketCapture : public ServerScript
{
public:
    GuildEmblemPacketCapture() : ServerScript("GuildEmblemPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != TargetSession)
            return;

        if (packet.GetOpcode() == SMSG_GUILD_QUERY_RESPONSE)
        {
            WorldPacket copy(packet);
            QueryEmblemFields decoded;
            copy >> decoded.GuildId;
            copy >> decoded.GuildName;
            for (uint8 i = 0; i < GUILD_RANKS_MAX_COUNT; ++i)
            {
                std::string rankName;
                copy >> rankName;
            }
            copy >> decoded.Style;
            copy >> decoded.Color;
            copy >> decoded.BorderStyle;
            copy >> decoded.BorderColor;
            copy >> decoded.BackgroundColor;
            copy >> decoded.RankCount;
            decoded.FullyRead = (copy.rpos() == copy.size());
            QueryResponses.push_back(std::move(decoded));
        }
        else if (packet.GetOpcode() == MSG_SAVE_GUILD_EMBLEM)
        {
            WorldPacket copy(packet);
            int32 error = -1;
            copy >> error;
            SaveResults.push_back(error);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildEmblemPacketCapture();
    }

    static void Clear()
    {
        QueryResponses.clear();
        SaveResults.clear();
    }

    inline static GuildEmblemPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static WorldSession* TargetSession = nullptr;
    inline static std::vector<QueryEmblemFields> QueryResponses;
    inline static std::vector<int32> SaveResults;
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

class TestField : public ::Field
{
public:
    TestField(char const* value, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetStructuredValue(value, length);
    }
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class GuildEmblemTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        GuildEmblemPacketCapture::EnsureRegistered();
        GuildEmblemPacketCapture::Clear();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));

        Leader = CreateTestPlayer(9871, "Emblemleader");
        Leader->SetName("Emblemleader");
        Leader->SetSocialForTest(sSocialMgr->LoadFromDB(nullptr, Leader->GetGUID()));
        ObjectAccessor::AddObject<Player>(Leader);

        GuildEmblemPacketCapture::TargetSession = Leader->GetSession();
        GuildEmblemPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        GuildEmblemPacketCapture::Capturing = false;
        GuildEmblemPacketCapture::TargetSession = nullptr;
        GuildEmblemPacketCapture::Clear();

        if (Leader)
        {
            ObjectAccessor::RemoveObject<Player>(Leader);
            Leader->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(Leader->GetGUID());
            Leader = nullptr;
        }

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    void SetUpGuild(TestGuild& guild)
    {
        guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
        guild.AddRankForTest(GR_OFFICER, "Officer", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddRankForTest(GR_VETERAN, "Veteran", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddRankForTest(GR_MEMBER, "Member", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddRankForTest(GR_INITIATE, "Initiate", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddMemberForTest(Leader, GR_GUILDMASTER);
        Leader->SetInGuild(guild.GetId());
    }

    TestPlayer* Leader = nullptr;
};
} // namespace

// cppcheck-suppress syntaxError
TEST(GuildEmblemUnitTest, EmblemInfoDefaultsToUnset)
{
    EmblemInfo emblem;
    EXPECT_EQ(emblem.GetStyle(), -1);
    EXPECT_EQ(emblem.GetColor(), -1);
    EXPECT_EQ(emblem.GetBorderStyle(), -1);
    EXPECT_EQ(emblem.GetBorderColor(), -1);
    EXPECT_EQ(emblem.GetBackgroundColor(), -1);
}

// cppcheck-suppress syntaxError
TEST(GuildEmblemUnitTest, LoadFromDBReadsUnsetAndHighStyleValues)
{
    QueryResultFieldMetadata meta;
    meta.Type = DatabaseFieldTypes::Int32;
    meta.TypeName = "INT";
    meta.TableName = "guild";

    std::string const unset = "-1";
    std::array<::Field, 8> unsetFields;
    for (std::size_t i = 3; i <= 7; ++i)
        unsetFields[i] = TestField(unset.c_str(), uint32(unset.size()), &meta);

    EmblemInfo emblem;
    emblem.LoadFromDB(unsetFields.data());
    EXPECT_EQ(emblem.GetStyle(), -1);
    EXPECT_EQ(emblem.GetColor(), -1);
    EXPECT_EQ(emblem.GetBorderStyle(), -1);
    EXPECT_EQ(emblem.GetBorderColor(), -1);
    EXPECT_EQ(emblem.GetBackgroundColor(), -1);

    std::array<std::string, 5> const maxValues = { "169", "16", "5", "16", "50" };
    std::array<::Field, 8> maxFields;
    for (std::size_t i = 0; i < maxValues.size(); ++i)
        maxFields[i + 3] = TestField(maxValues[i].c_str(), uint32(maxValues[i].size()), &meta);

    emblem.LoadFromDB(maxFields.data());
    EXPECT_EQ(emblem.GetStyle(), 169);
    EXPECT_EQ(emblem.GetColor(), 16);
    EXPECT_EQ(emblem.GetBorderStyle(), 5);
    EXPECT_EQ(emblem.GetBorderColor(), 16);
    EXPECT_EQ(emblem.GetBackgroundColor(), 50);
}

// cppcheck-suppress syntaxError
TEST_F(GuildEmblemTest, NewGuildQueryResponseSendsUnsetEmblem)
{
    TestGuild guild(961);
    SetUpGuild(guild);

    GuildEmblemPacketCapture::Clear();
    guild.HandleQuery(Leader->GetSession());

    ASSERT_EQ(GuildEmblemPacketCapture::QueryResponses.size(), 1u);
    QueryEmblemFields const& response = GuildEmblemPacketCapture::QueryResponses[0];
    EXPECT_TRUE(response.FullyRead);
    EXPECT_EQ(response.GuildId, 961u);
    EXPECT_EQ(response.GuildName, "TestGuild");
    EXPECT_EQ(response.RankCount, 5u);
    EXPECT_EQ(response.Style, -1);
    EXPECT_EQ(response.Color, -1);
    EXPECT_EQ(response.BorderStyle, -1);
    EXPECT_EQ(response.BorderColor, -1);
    EXPECT_EQ(response.BackgroundColor, -1);
}

// cppcheck-suppress syntaxError
TEST_F(GuildEmblemTest, SaveEmblemRejectsUnsetAndOutOfRangeValues)
{
    TestGuild guild(962);
    SetUpGuild(guild);
    Leader->SetMoney(50 * GOLD);

    std::array<EmblemInfo, 11> const invalidEmblems =
    {
        EmblemInfo(),
        EmblemInfo(-1, 0, 0, 0, 0),
        EmblemInfo(170, 0, 0, 0, 0),
        EmblemInfo(0, -1, 0, 0, 0),
        EmblemInfo(0, 17, 0, 0, 0),
        EmblemInfo(0, 0, -1, 0, 0),
        EmblemInfo(0, 0, 6, 0, 0),
        EmblemInfo(0, 0, 0, -1, 0),
        EmblemInfo(0, 0, 0, 17, 0),
        EmblemInfo(0, 0, 0, 0, -1),
        EmblemInfo(0, 0, 0, 0, 51)
    };

    for (EmblemInfo const& invalid : invalidEmblems)
    {
        GuildEmblemPacketCapture::Clear();
        guild.HandleSetEmblem(Leader->GetSession(), invalid);

        ASSERT_EQ(GuildEmblemPacketCapture::SaveResults.size(), 1u);
        EXPECT_EQ(GuildEmblemPacketCapture::SaveResults[0], ERR_GUILDEMBLEM_INVALID_TABARD_COLORS);
        EXPECT_TRUE(GuildEmblemPacketCapture::QueryResponses.empty());
        EXPECT_EQ(Leader->GetMoney(), 50u * GOLD);
    }

    GuildEmblemPacketCapture::Clear();
    guild.HandleQuery(Leader->GetSession());
    ASSERT_EQ(GuildEmblemPacketCapture::QueryResponses.size(), 1u);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].Style, -1);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].BackgroundColor, -1);

    // Design 0 is a valid selectable emblem and must save cleanly.
    GuildEmblemPacketCapture::Clear();
    guild.HandleSetEmblem(Leader->GetSession(), EmblemInfo(0, 0, 0, 0, 0));
    ASSERT_EQ(GuildEmblemPacketCapture::SaveResults.size(), 1u);
    EXPECT_EQ(GuildEmblemPacketCapture::SaveResults[0], ERR_GUILDEMBLEM_SUCCESS);
    EXPECT_EQ(Leader->GetMoney(), 40u * GOLD);
    ASSERT_EQ(GuildEmblemPacketCapture::QueryResponses.size(), 1u);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].Style, 0);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].Color, 0);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].BorderStyle, 0);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].BorderColor, 0);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].BackgroundColor, 0);

    // Upper boundary values must also save cleanly.
    GuildEmblemPacketCapture::Clear();
    guild.HandleSetEmblem(Leader->GetSession(), EmblemInfo(169, 16, 5, 16, 50));
    ASSERT_EQ(GuildEmblemPacketCapture::SaveResults.size(), 1u);
    EXPECT_EQ(GuildEmblemPacketCapture::SaveResults[0], ERR_GUILDEMBLEM_SUCCESS);
    EXPECT_EQ(Leader->GetMoney(), 30u * GOLD);
    ASSERT_EQ(GuildEmblemPacketCapture::QueryResponses.size(), 1u);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].Style, 169);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].Color, 16);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].BorderStyle, 5);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].BorderColor, 16);
    EXPECT_EQ(GuildEmblemPacketCapture::QueryResponses[0].BackgroundColor, 50);
}
