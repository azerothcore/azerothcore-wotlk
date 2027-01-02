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

#include "CharacterDatabase.h"
#include "DatabaseEnv.h"
#include "Field.h"
#include "Guild.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "PreparedStatement.h"
#include "SQLOperation.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "Transaction.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace
{
static_assert(GUILD_BANK_LOG_UNK1 == GUILD_BANK_LOG_WITHDRAW_TO_BUY_TAB);
static_assert(GUILD_BANK_LOG_BUY_SLOT == GUILD_BANK_LOG_BUY_TAB);

struct GuildEventRecord
{
    uint8 Type = 0;
    std::vector<std::string> Params;
};

struct MoneyLogRecord
{
    int8 EntryType = 0;
    ObjectGuid PlayerGuid;
    uint32 Money = 0;
};

struct SavedBankLogRow
{
    uint32 GuildId = 0;
    uint8 TabId = 0;
    uint32 LogGuid = 0;
    uint8 EventType = 0;
    uint32 PlayerGuid = 0;
    uint32 ItemOrMoney = 0;
    uint16 ItemStackCount = 0;
    uint8 DestTabId = 0;
    uint32 Timestamp = 0;
};

struct QueuedBatch
{
    bool IsTransaction = false;
    std::vector<uint32> StatementIndices;
    std::vector<SavedBankLogRow> SavedBankLogs;
};

class RawField : public ::Field
{
public:
    RawField(void const* value, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetByteValue(static_cast<char const*>(value), length);
    }
};

class GuildScriptInit : public GuildScript
{
public:
    GuildScriptInit() : GuildScript("GuildBankTabPurchaseScriptInit", {}) { }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildScriptInit();
    }

    inline static GuildScriptInit* Instance = nullptr;
};

class TabPurchasePacketCapture : public ServerScript
{
public:
    TabPurchasePacketCapture() : ServerScript("GuildBankTabPurchasePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != TargetSession)
            return;

        Opcodes.push_back(packet.GetOpcode());
        if (packet.GetOpcode() == SMSG_GUILD_EVENT)
        {
            WorldPacket copy(packet);
            GuildEventRecord rec;
            uint8 paramCount = 0;
            copy >> rec.Type >> paramCount;
            rec.Params.resize(paramCount);
            for (uint8 i = 0; i < paramCount; ++i)
                copy >> rec.Params[i];

            GuildEvents.push_back(std::move(rec));
        }
        else if (packet.GetOpcode() == MSG_GUILD_BANK_LOG_QUERY)
        {
            WorldPacket copy(packet);
            uint8 count = 0;
            copy >> LastLogTab >> count;
            LastMoneyLog.clear();
            LastMoneyLog.reserve(count);
            for (uint8 i = 0; i < count; ++i)
            {
                MoneyLogRecord rec;
                uint32 timeOffset = 0;
                copy >> rec.EntryType >> rec.PlayerGuid >> rec.Money >> timeOffset;
                LastMoneyLog.push_back(rec);
            }
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TabPurchasePacketCapture();
    }

    static void Clear()
    {
        Opcodes.clear();
        GuildEvents.clear();
        LastLogTab = 0;
        LastMoneyLog.clear();
    }

    inline static TabPurchasePacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static WorldSession* TargetSession = nullptr;
    inline static std::vector<uint16> Opcodes;
    inline static std::vector<GuildEventRecord> GuildEvents;
    inline static uint8 LastLogTab = 0;
    inline static std::vector<MoneyLogRecord> LastMoneyLog;
};

class TestGuild : public Guild
{
public:
    TestGuild(uint32 guildId, uint64 bankMoney)
    {
        m_id = guildId;
        m_name = "TestGuild";
        m_bankMoney = bankMoney;
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, GUILD_WITHDRAW_MONEY_UNLIMITED);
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

    std::size_t GetBankTabCountForTest() const
    {
        return m_bankTabs.size();
    }
};

SavedBankLogRow DecodeBankLogInsert(PreparedStatementBase const* stmt)
{
    auto const& params = stmt->GetParameters();
    SavedBankLogRow row;
    row.GuildId = std::get<uint32>(params[0].data);
    row.LogGuid = std::get<uint32>(params[1].data);
    row.TabId = std::get<uint8>(params[2].data);
    row.EventType = std::get<uint8>(params[3].data);
    row.PlayerGuid = std::get<uint32>(params[4].data);
    row.ItemOrMoney = std::get<uint32>(params[5].data);
    row.ItemStackCount = std::get<uint16>(params[6].data);
    row.DestTabId = std::get<uint8>(params[7].data);
    row.Timestamp = uint32(std::get<uint64>(params[8].data));
    return row;
}

std::vector<QueuedBatch> DrainQueuedStatements()
{
    std::vector<QueuedBatch> batches;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        QueuedBatch batch;
        if (TransactionTask const* txTask = dynamic_cast<TransactionTask const*>(op))
        {
            batch.IsTransaction = true;
            if (TransactionBase const* trans = txTask->GetTransactionForTest())
            {
                for (SQLElementData const& elem : trans->GetQueriesForTest())
                {
                    if (elem.type != SQL_ELEMENT_PREPARED)
                        continue;

                    PreparedStatementBase const* stmt = std::get<PreparedStatementBase*>(elem.element);
                    if (!stmt)
                        continue;

                    batch.StatementIndices.push_back(stmt->GetIndex());
                    if (stmt->GetIndex() == CHAR_INS_GUILD_BANK_EVENTLOG)
                        batch.SavedBankLogs.push_back(DecodeBankLogInsert(stmt));
                }
            }
        }
        else if (PreparedStatementTask const* stmtTask = dynamic_cast<PreparedStatementTask const*>(op))
        {
            if (PreparedStatementBase const* stmt = stmtTask->GetStatementForTest())
                batch.StatementIndices.push_back(stmt->GetIndex());
        }

        batches.push_back(std::move(batch));
        delete op;
    }

    return batches;
}

std::size_t CountStatement(std::vector<uint32> const& indices, uint32 statement)
{
    return std::count(indices.begin(), indices.end(), statement);
}

bool LoadSavedBankLogRow(Guild& guild, SavedBankLogRow const& row)
{
    std::array<QueryResultFieldMetadata, 9> meta;
    meta[0].Type = DatabaseFieldTypes::Int32;
    meta[1].Type = DatabaseFieldTypes::Int8;
    meta[2].Type = DatabaseFieldTypes::Int32;
    meta[3].Type = DatabaseFieldTypes::Int8;
    meta[4].Type = DatabaseFieldTypes::Int32;
    meta[5].Type = DatabaseFieldTypes::Int32;
    meta[6].Type = DatabaseFieldTypes::Int16;
    meta[7].Type = DatabaseFieldTypes::Int8;
    meta[8].Type = DatabaseFieldTypes::Int32;

    std::array<::Field, 9> fields;
    fields[0] = RawField(&row.GuildId, sizeof(row.GuildId), &meta[0]);
    fields[1] = RawField(&row.TabId, sizeof(row.TabId), &meta[1]);
    fields[2] = RawField(&row.LogGuid, sizeof(row.LogGuid), &meta[2]);
    fields[3] = RawField(&row.EventType, sizeof(row.EventType), &meta[3]);
    fields[4] = RawField(&row.PlayerGuid, sizeof(row.PlayerGuid), &meta[4]);
    fields[5] = RawField(&row.ItemOrMoney, sizeof(row.ItemOrMoney), &meta[5]);
    fields[6] = RawField(&row.ItemStackCount, sizeof(row.ItemStackCount), &meta[6]);
    fields[7] = RawField(&row.DestTabId, sizeof(row.DestTabId), &meta[7]);
    fields[8] = RawField(&row.Timestamp, sizeof(row.Timestamp), &meta[8]);

    return guild.LoadBankEventLogFromDB(fields.data());
}

class GuildBankTabPurchaseTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        GuildScriptInit::EnsureRegistered();
        TabPurchasePacketCapture::EnsureRegistered();
        TabPurchasePacketCapture::Clear();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedStatements();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_TAB_COST_0)).WillByDefault(Return(1000));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_TAB_COST_1)).WillByDefault(Return(1000));

        Leader = CreateTestPlayer(9951, "TabLeader");
        Leader->SetName("TabLeader");
        Leader->SetSocialForTest(sSocialMgr->LoadFromDB(nullptr, Leader->GetGUID()));
        ObjectAccessor::AddObject<Player>(Leader);

        TabPurchasePacketCapture::TargetSession = Leader->GetSession();
        TabPurchasePacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        TabPurchasePacketCapture::Capturing = false;
        TabPurchasePacketCapture::TargetSession = nullptr;
        TabPurchasePacketCapture::Clear();

        if (Leader)
        {
            ObjectAccessor::RemoveObject<Player>(Leader);
            Leader->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(Leader->GetGUID());
            Leader = nullptr;
        }

        DrainQueuedStatements();
        IntegrationTestFixture::TearDown();
    }

    void SetUpGuild(TestGuild& guild)
    {
        guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
        guild.AddMemberForTest(Leader, GR_GUILDMASTER);
        Leader->SetInGuild(guild.GetId());
        DrainQueuedStatements();
        TabPurchasePacketCapture::Clear();
    }

    TestPlayer* Leader = nullptr;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(GuildBankTabPurchaseTest, GuildMoneyPaysFullTabAndShortfallStaysSilent)
{
    TestGuild guild(951, 1400);
    SetUpGuild(guild);
    Leader->SetMoney(0);

    guild.HandleBuyBankTab(Leader->GetSession(), 0);

    EXPECT_EQ(guild.GetBankTabCountForTest(), 1u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 400u);
    EXPECT_EQ(Leader->GetMoney(), 0u);

    auto const batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(batches[0].IsTransaction);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_UPD_GUILD_BANK_MONEY), 1u);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_UDP_CHAR_MONEY), 0u);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_INS_GUILD_BANK_EVENTLOG), 2u);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_INS_GUILD_BANK_TAB), 1u);

    ASSERT_EQ(TabPurchasePacketCapture::GuildEvents.size(), 2u);
    EXPECT_EQ(TabPurchasePacketCapture::GuildEvents[0].Type, uint8(GE_BANK_MONEY_SET));
    ASSERT_EQ(TabPurchasePacketCapture::GuildEvents[0].Params.size(), 1u);
    EXPECT_EQ(TabPurchasePacketCapture::GuildEvents[0].Params[0], "0000000000000190");
    EXPECT_EQ(TabPurchasePacketCapture::GuildEvents[1].Type, uint8(GE_BANK_TAB_PURCHASED));

    guild.SendBankLog(Leader->GetSession(), GUILD_BANK_MAX_TABS);
    EXPECT_EQ(TabPurchasePacketCapture::LastLogTab, uint8(GUILD_BANK_MAX_TABS));
    ASSERT_EQ(TabPurchasePacketCapture::LastMoneyLog.size(), 2u);
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].EntryType, int8(GUILD_BANK_LOG_WITHDRAW_TO_BUY_TAB));
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].PlayerGuid, Leader->GetGUID());
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].Money, 1000u);
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[1].EntryType, int8(GUILD_BANK_LOG_BUY_TAB));
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[1].PlayerGuid, Leader->GetGUID());
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[1].Money, 1000u);

    // Remaining bank money (400) + player money (500) is below the next tab price (1000): stay silent, spend nothing.
    Leader->SetMoney(500);
    TabPurchasePacketCapture::Clear();

    guild.HandleBuyBankTab(Leader->GetSession(), 1);

    EXPECT_EQ(guild.GetBankTabCountForTest(), 1u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 400u);
    EXPECT_EQ(Leader->GetMoney(), 500u);
    EXPECT_TRUE(DrainQueuedStatements().empty());
    EXPECT_TRUE(TabPurchasePacketCapture::Opcodes.empty());
}

// cppcheck-suppress syntaxError
TEST_F(GuildBankTabPurchaseTest, GuildMoneyPaysFirstAndLeaderPaysRemainder)
{
    TestGuild guild(952, 600);
    SetUpGuild(guild);
    Leader->SetMoney(700);

    guild.HandleBuyBankTab(Leader->GetSession(), 0);

    EXPECT_EQ(guild.GetBankTabCountForTest(), 1u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 0u);
    EXPECT_EQ(Leader->GetMoney(), 300u);

    auto const batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(batches[0].IsTransaction);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_UPD_GUILD_BANK_MONEY), 1u);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_UDP_CHAR_MONEY), 1u);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_INS_GUILD_BANK_EVENTLOG), 2u);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_INS_GUILD_BANK_TAB), 1u);

    ASSERT_EQ(TabPurchasePacketCapture::GuildEvents.size(), 2u);
    EXPECT_EQ(TabPurchasePacketCapture::GuildEvents[0].Type, uint8(GE_BANK_MONEY_SET));
    ASSERT_EQ(TabPurchasePacketCapture::GuildEvents[0].Params.size(), 1u);
    EXPECT_EQ(TabPurchasePacketCapture::GuildEvents[0].Params[0], "0000000000000000");
    EXPECT_EQ(TabPurchasePacketCapture::GuildEvents[1].Type, uint8(GE_BANK_TAB_PURCHASED));

    guild.SendBankLog(Leader->GetSession(), GUILD_BANK_MAX_TABS);
    ASSERT_EQ(TabPurchasePacketCapture::LastMoneyLog.size(), 2u);
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].EntryType, int8(GUILD_BANK_LOG_WITHDRAW_TO_BUY_TAB));
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].PlayerGuid, Leader->GetGUID());
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].Money, 600u);
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[1].EntryType, int8(GUILD_BANK_LOG_BUY_TAB));
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[1].PlayerGuid, Leader->GetGUID());
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[1].Money, 1000u);
}

// cppcheck-suppress syntaxError
TEST_F(GuildBankTabPurchaseTest, LeaderOnlyPurchaseLogsBuyTabAndCommitsGoldInSameTransaction)
{
    TestGuild guild(953, 0);
    SetUpGuild(guild);
    Leader->SetMoney(1500);

    guild.HandleBuyBankTab(Leader->GetSession(), 0);

    EXPECT_EQ(guild.GetBankTabCountForTest(), 1u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 0u);
    EXPECT_EQ(Leader->GetMoney(), 500u);

    auto const batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(batches[0].IsTransaction);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_UPD_GUILD_BANK_MONEY), 0u);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_UDP_CHAR_MONEY), 1u);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_INS_GUILD_BANK_EVENTLOG), 1u);
    EXPECT_EQ(CountStatement(batches[0].StatementIndices, CHAR_INS_GUILD_BANK_TAB), 1u);

    ASSERT_EQ(TabPurchasePacketCapture::GuildEvents.size(), 1u);
    EXPECT_EQ(TabPurchasePacketCapture::GuildEvents[0].Type, uint8(GE_BANK_TAB_PURCHASED));

    guild.SendBankLog(Leader->GetSession(), GUILD_BANK_MAX_TABS);
    ASSERT_EQ(TabPurchasePacketCapture::LastMoneyLog.size(), 1u);
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].EntryType, int8(GUILD_BANK_LOG_BUY_TAB));
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].PlayerGuid, Leader->GetGUID());
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].Money, 1000u);
}

// cppcheck-suppress syntaxError
TEST_F(GuildBankTabPurchaseTest, MoneyLogReloadsTabPurchaseEntriesFromDB)
{
    TestGuild guild(954, 600);
    SetUpGuild(guild);
    Leader->SetMoney(700);

    guild.HandleBuyBankTab(Leader->GetSession(), 0);

    auto const batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    ASSERT_EQ(batches[0].SavedBankLogs.size(), 2u);
    EXPECT_EQ(batches[0].SavedBankLogs[0].TabId, uint8(GUILD_BANK_MONEY_LOGS_TAB));
    EXPECT_EQ(batches[0].SavedBankLogs[1].TabId, uint8(GUILD_BANK_MONEY_LOGS_TAB));

    TestGuild reloaded(954, 0);
    SetUpGuild(reloaded);
    // Load newest first, matching the guild_bank_eventlog load query order.
    EXPECT_TRUE(LoadSavedBankLogRow(reloaded, batches[0].SavedBankLogs[1]));
    EXPECT_TRUE(LoadSavedBankLogRow(reloaded, batches[0].SavedBankLogs[0]));

    reloaded.SendBankLog(Leader->GetSession(), GUILD_BANK_MAX_TABS);
    EXPECT_EQ(TabPurchasePacketCapture::LastLogTab, uint8(GUILD_BANK_MAX_TABS));
    ASSERT_EQ(TabPurchasePacketCapture::LastMoneyLog.size(), 2u);
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].EntryType, int8(GUILD_BANK_LOG_WITHDRAW_TO_BUY_TAB));
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].PlayerGuid, Leader->GetGUID());
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[0].Money, 600u);
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[1].EntryType, int8(GUILD_BANK_LOG_BUY_TAB));
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[1].PlayerGuid, Leader->GetGUID());
    EXPECT_EQ(TabPurchasePacketCapture::LastMoneyLog[1].Money, 1000u);
}
