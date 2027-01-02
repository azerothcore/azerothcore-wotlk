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

#include "CharacterCache.h"
#include "CharacterDatabase.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "Field.h"
#include "GameTime.h"
#include "IntegrationTestFixture.h"
#include "Mail.h"
#include "MailMgr.h"
#include "ObjectGuid.h"
#include "PreparedStatement.h"
#include "QueryResult.h"
#include "SharedDefines.h"
#include "SQLOperation.h"
#include "Transaction.h"
#include <algorithm>
#include <ctime>
#include <deque>
#include <gtest/gtest.h>
#include <memory>
#include <vector>

namespace
{
constexpr ObjectGuid::LowType SENDER_GUID_LOW   = 9951;
constexpr ObjectGuid::LowType RECEIVER_GUID_LOW = 9952;
constexpr uint32 TEST_GOLD_AMOUNT               = 50000;

class TestField : public ::Field
{
public:
    TestField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetByteValue(static_cast<char const*>(data), length);
    }
};

struct ExpiredMailRow
{
    uint32 Id = 0;
    uint8 MessageType = MAIL_NORMAL;
    uint32 Sender = 0;
    uint32 Receiver = 0;
    uint8 HasItems = 0;
    uint32 ExpireTime = 0;
    uint8 Stationery = MAIL_STATIONERY_DEFAULT;
    uint32 Checked = MAIL_CHECK_MASK_NONE;
    int16 MailTemplateId = 0;
    uint32 Money = 0;
};

class ExpiredMailResultSet : public PreparedResultSet
{
public:
    explicit ExpiredMailResultSet(std::vector<ExpiredMailRow> rows)
        : PreparedResultSet(nullptr, nullptr, 0, 0)
    {
        m_fieldCount = 10;
        m_rowCount = rows.size();
        m_fieldMetadata.resize(m_fieldCount);
        m_fieldMetadata[0].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[1].Type = DatabaseFieldTypes::Int8;
        m_fieldMetadata[2].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[3].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[4].Type = DatabaseFieldTypes::Int8;
        m_fieldMetadata[5].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[6].Type = DatabaseFieldTypes::Int8;
        m_fieldMetadata[7].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[8].Type = DatabaseFieldTypes::Int16;
        m_fieldMetadata[9].Type = DatabaseFieldTypes::Int32;

        for (ExpiredMailRow const& r : rows)
            _rows.push_back(r);

        m_rows.resize(rows.size() * m_fieldCount);
        for (std::size_t i = 0; i < _rows.size(); ++i)
        {
            ExpiredMailRow const& r = _rows[i];
            std::size_t const base = i * m_fieldCount;
            m_rows[base + 0] = TestField(&r.Id, sizeof(r.Id), &m_fieldMetadata[0]);
            m_rows[base + 1] = TestField(&r.MessageType, sizeof(r.MessageType), &m_fieldMetadata[1]);
            m_rows[base + 2] = TestField(&r.Sender, sizeof(r.Sender), &m_fieldMetadata[2]);
            m_rows[base + 3] = TestField(&r.Receiver, sizeof(r.Receiver), &m_fieldMetadata[3]);
            m_rows[base + 4] = TestField(&r.HasItems, sizeof(r.HasItems), &m_fieldMetadata[4]);
            m_rows[base + 5] = TestField(&r.ExpireTime, sizeof(r.ExpireTime), &m_fieldMetadata[5]);
            m_rows[base + 6] = TestField(&r.Stationery, sizeof(r.Stationery), &m_fieldMetadata[6]);
            m_rows[base + 7] = TestField(&r.Checked, sizeof(r.Checked), &m_fieldMetadata[7]);
            m_rows[base + 8] = TestField(&r.MailTemplateId, sizeof(r.MailTemplateId), &m_fieldMetadata[8]);
            m_rows[base + 9] = TestField(&r.Money, sizeof(r.Money), &m_fieldMetadata[9]);
        }
    }

private:
    std::deque<ExpiredMailRow> _rows;
};

struct QueuedTransaction
{
    std::vector<uint32> Statements;
    uint32 ReturnedSender = 0;
    uint32 ReturnedReceiver = 0;
    uint32 ReturnedChecked = 0;
};

std::vector<QueuedTransaction> DrainQueuedTransactions()
{
    std::vector<QueuedTransaction> transactions;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        if (auto* txTask = dynamic_cast<TransactionTask*>(op))
        {
            QueuedTransaction qt;
            if (TransactionBase const* tx = txTask->GetTransactionForTest())
            {
                for (SQLElementData const& elem : tx->GetQueriesForTest())
                {
                    if (elem.type != SQL_ELEMENT_PREPARED)
                        continue;

                    PreparedStatementBase const* stmt = std::get<PreparedStatementBase*>(elem.element);
                    if (!stmt)
                        continue;

                    qt.Statements.push_back(stmt->GetIndex());
                    if (stmt->GetIndex() == CHAR_UPD_MAIL_RETURNED)
                    {
                        qt.ReturnedSender   = std::get<uint32>(stmt->GetParameters()[0].data);
                        qt.ReturnedReceiver = std::get<uint32>(stmt->GetParameters()[1].data);
                        qt.ReturnedChecked  = std::get<uint32>(stmt->GetParameters()[4].data);
                    }
                }
            }
            transactions.push_back(qt);
        }

        delete op;
    }

    return transactions;
}

bool HasStatement(std::vector<uint32> const& statements, CharacterDatabaseStatements index)
{
    return std::find(statements.begin(), statements.end(), uint32(index)) != statements.end();
}

class MailExpiredReturnTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedTransactions();

        ObjectGuid const senderGuid = ObjectGuid::Create<HighGuid::Player>(SENDER_GUID_LOW);
        ObjectGuid const receiverGuid = ObjectGuid::Create<HighGuid::Player>(RECEIVER_GUID_LOW);

        sCharacterCache->AddCharacterCacheEntry(senderGuid, 101, "Expsender", GENDER_MALE,
                                                RACE_HUMAN, CLASS_WARRIOR, 80);
        sCharacterCache->AddCharacterCacheEntry(receiverGuid, 102, "Expreceiver", GENDER_MALE,
                                                RACE_HUMAN, CLASS_WARRIOR, 80);
        sMailMgr->OnMailSent(RECEIVER_GUID_LOW);
    }

    void TearDown() override
    {
        sCharacterCache->DeleteCharacterCacheEntry(
            ObjectGuid::Create<HighGuid::Player>(SENDER_GUID_LOW), "Expsender");
        sCharacterCache->DeleteCharacterCacheEntry(
            ObjectGuid::Create<HighGuid::Player>(RECEIVER_GUID_LOW), "Expreceiver");

        DrainQueuedTransactions();
        IntegrationTestFixture::TearDown();
    }
};
}

TEST_F(MailExpiredReturnTest, ExpiredGoldOnlyMailReturnsToSender)
{
    time_t const now = GameTime::GetGameTime().count();

    ExpiredMailRow row;
    row.Id = 7001;
    row.MessageType = MAIL_NORMAL;
    row.Sender = SENDER_GUID_LOW;
    row.Receiver = RECEIVER_GUID_LOW;
    row.HasItems = 0;
    row.ExpireTime = uint32(now - 60);
    row.Stationery = MAIL_STATIONERY_DEFAULT;
    row.Checked = MAIL_CHECK_MASK_NONE;
    row.Money = TEST_GOLD_AMOUNT;

    auto mails = std::make_shared<ExpiredMailResultSet>(std::vector<ExpiredMailRow>{ row });
    auto [deletedCount, returnedCount] = sMailMgr->ProcessExpiredMails(false, now, mails, nullptr);

    EXPECT_EQ(deletedCount, 0u);
    EXPECT_EQ(returnedCount, 1u);

    std::vector<QueuedTransaction> txs = DrainQueuedTransactions();
    ASSERT_EQ(txs.size(), 1u);
    EXPECT_TRUE(HasStatement(txs[0].Statements, CHAR_UPD_MAIL_RETURNED));
    EXPECT_FALSE(HasStatement(txs[0].Statements, CHAR_DEL_MAIL_BY_ID));
    EXPECT_EQ(txs[0].ReturnedSender, RECEIVER_GUID_LOW);
    EXPECT_EQ(txs[0].ReturnedReceiver, SENDER_GUID_LOW);
    EXPECT_EQ(txs[0].ReturnedChecked, uint32(MAIL_CHECK_MASK_RETURNED));

    CharacterCacheEntry const* senderCache =
        sCharacterCache->GetCharacterCacheByGuid(ObjectGuid::Create<HighGuid::Player>(SENDER_GUID_LOW));
    CharacterCacheEntry const* receiverCache =
        sCharacterCache->GetCharacterCacheByGuid(ObjectGuid::Create<HighGuid::Player>(RECEIVER_GUID_LOW));
    ASSERT_NE(senderCache, nullptr);
    ASSERT_NE(receiverCache, nullptr);
    EXPECT_EQ(senderCache->MailCount, 1u);
    EXPECT_EQ(receiverCache->MailCount, 0u);
}
