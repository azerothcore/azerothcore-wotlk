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

#include "CalendarMgr.h"
#include "CharacterCache.h"
#include "CharacterDatabase.h"
#include "Common.h"
#include "DatabaseEnv.h"
#include "DatabaseEnvFwd.h"
#include "Define.h"
#include "Field.h"
#include "GameTime.h"
#include "Mail.h"
#include "MailMgr.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "PreparedStatement.h"
#include "QueryResult.h"
#include "SQLOperation.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "Transaction.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstddef>
#include <ctime>
#include <deque>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace
{
constexpr ObjectGuid::LowType CREATOR_GUID_LOW     = 8401;
constexpr ObjectGuid::LowType INVITEE_GUID_LOW     = 8402;
constexpr ObjectGuid::LowType SELF_REMOVE_GUID_LOW = 8403;
constexpr ObjectGuid::LowType PROBE_GUID_LOW       = 8404;
constexpr uint32 REMOVAL_MAIL_FLAGS                = MAIL_CHECK_MASK_COPIED | MAIL_CHECK_MASK_CALENDAR_INVITE;

class TestField : public ::Field
{
public:
    TestField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetByteValue(static_cast<char const*>(data), length);
    }
};

struct LoadedMailRow
{
    uint32 Id = 0;
    uint8 MessageType = MAIL_CALENDAR;
    uint32 Sender = 0;
    uint32 Receiver = 0;
    std::string Subject;
    std::string Body;
    uint32 ExpireTime = 0;
    uint32 DeliverTime = 0;
    uint32 Money = 0;
    uint32 Cod = 0;
    uint32 Checked = 0;
    uint8 Stationery = MAIL_STATIONERY_DEFAULT;
    int16 MailTemplateId = 0;
    bool HasItems = false;
};

class LoadedMailResultSet : public PreparedResultSet
{
public:
    explicit LoadedMailResultSet(std::vector<LoadedMailRow> rows)
        : PreparedResultSet(nullptr, nullptr, 0, 0)
    {
        m_fieldCount = 14;
        m_rowCount = rows.size();
        m_fieldMetadata.resize(m_fieldCount);
        m_fieldMetadata[0].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[1].Type = DatabaseFieldTypes::Int8;
        m_fieldMetadata[2].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[3].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[4].Type = DatabaseFieldTypes::Binary;
        m_fieldMetadata[5].Type = DatabaseFieldTypes::Binary;
        m_fieldMetadata[6].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[7].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[8].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[9].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[10].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[11].Type = DatabaseFieldTypes::Int8;
        m_fieldMetadata[12].Type = DatabaseFieldTypes::Int16;
        m_fieldMetadata[13].Type = DatabaseFieldTypes::Int8;

        for (LoadedMailRow const& r : rows)
            _rows.push_back(r);

        m_rows.resize(rows.size() * m_fieldCount);
        for (std::size_t i = 0; i < _rows.size(); ++i)
        {
            LoadedMailRow const& r = _rows[i];
            std::size_t const base = i * m_fieldCount;
            m_rows[base + 0] = TestField(&r.Id, sizeof(r.Id), &m_fieldMetadata[0]);
            m_rows[base + 1] = TestField(&r.MessageType, sizeof(r.MessageType), &m_fieldMetadata[1]);
            m_rows[base + 2] = TestField(&r.Sender, sizeof(r.Sender), &m_fieldMetadata[2]);
            m_rows[base + 3] = TestField(&r.Receiver, sizeof(r.Receiver), &m_fieldMetadata[3]);
            m_rows[base + 4] = TestField(r.Subject.data(), uint32(r.Subject.size()), &m_fieldMetadata[4]);
            m_rows[base + 5] = TestField(r.Body.data(), uint32(r.Body.size()), &m_fieldMetadata[5]);
            m_rows[base + 6] = TestField(&r.ExpireTime, sizeof(r.ExpireTime), &m_fieldMetadata[6]);
            m_rows[base + 7] = TestField(&r.DeliverTime, sizeof(r.DeliverTime), &m_fieldMetadata[7]);
            m_rows[base + 8] = TestField(&r.Money, sizeof(r.Money), &m_fieldMetadata[8]);
            m_rows[base + 9] = TestField(&r.Cod, sizeof(r.Cod), &m_fieldMetadata[9]);
            m_rows[base + 10] = TestField(&r.Checked, sizeof(r.Checked), &m_fieldMetadata[10]);
            m_rows[base + 11] = TestField(&r.Stationery, sizeof(r.Stationery), &m_fieldMetadata[11]);
            m_rows[base + 12] = TestField(&r.MailTemplateId, sizeof(r.MailTemplateId), &m_fieldMetadata[12]);
            m_rows[base + 13] = TestField(&r.HasItems, sizeof(r.HasItems), &m_fieldMetadata[13]);
        }
    }

private:
    std::deque<LoadedMailRow> _rows;
};

struct ExpiredMailRow
{
    uint32 Id = 0;
    uint8 MessageType = MAIL_NORMAL;
    uint32 Sender = 0;
    uint32 Receiver = 0;
    bool HasItems = false;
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

struct CapturedMailListEntry
{
    uint32 MessageId = 0;
    uint8 MessageType = 0;
    uint32 SenderEntry = 0;
    uint32 Flags = 0;
    std::string Subject;
    std::string Body;
};

class MailListPacketCapture : public ServerScript
{
public:
    MailListPacketCapture() : ServerScript("CalendarInviteRemoveMailListCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != TargetSession || packet.GetOpcode() != SMSG_MAIL_LIST_RESULT)
            return;

        WorldPacket copy(packet);
        uint32 realCount = 0;
        uint8 mailsCount = 0;
        copy >> realCount >> mailsCount;

        for (uint8 i = 0; i < mailsCount; ++i)
        {
            uint16 messageSize = 0;
            CapturedMailListEntry entry;
            copy >> messageSize >> entry.MessageId >> entry.MessageType;

            if (entry.MessageType == MAIL_NORMAL)
                copy.read_skip<uint64>();
            else
                copy >> entry.SenderEntry;

            copy.read_skip<uint32>(); // cod
            copy.read_skip<uint32>(); // package
            copy.read_skip<uint32>(); // stationery
            copy.read_skip<uint32>(); // money
            copy >> entry.Flags;
            copy.read_skip<float>();  // expire_time
            copy.read_skip<uint32>(); // mailTemplateId
            copy >> entry.Subject >> entry.Body;

            uint8 itemCount = 0;
            copy >> itemCount;
            EXPECT_EQ(itemCount, 0u);
            Entries.push_back(entry);
        }

        EXPECT_EQ(copy.rpos(), copy.size());
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MailListPacketCapture();
    }

    inline static MailListPacketCapture* Instance = nullptr;
    inline static WorldSession* TargetSession = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedMailListEntry> Entries;
};

struct QueuedMailWrite
{
    bool HasInviteDelete = false;
    bool HasMailInsert = false;
    bool InsertCheckedIsUint32 = false;
    uint32 InsertChecked = 0;
    bool HasReturnUpdate = false;
    bool ReturnCheckedIsUint32 = false;
    uint32 ReturnChecked = 0;
};

std::vector<QueuedMailWrite> DrainQueuedTransactions()
{
    std::vector<QueuedMailWrite> writes;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        if (auto* txTask = dynamic_cast<TransactionTask*>(op))
        {
            QueuedMailWrite entry;
            if (TransactionBase const* tx = txTask->GetTransactionForTest())
            {
                for (SQLElementData const& elem : tx->GetQueriesForTest())
                {
                    if (elem.type != SQL_ELEMENT_PREPARED)
                        continue;

                    PreparedStatementBase const* stmt = std::get<PreparedStatementBase*>(elem.element);
                    if (!stmt)
                        continue;

                    if (stmt->GetIndex() == CHAR_DEL_CALENDAR_INVITE)
                        entry.HasInviteDelete = true;
                    else if (stmt->GetIndex() == CHAR_INS_MAIL)
                    {
                        entry.HasMailInsert = true;
                        auto const& data = stmt->GetParameters()[13].data;
                        entry.InsertCheckedIsUint32 = std::holds_alternative<uint32>(data);
                        if (entry.InsertCheckedIsUint32)
                            entry.InsertChecked = std::get<uint32>(data);
                    }
                    else if (stmt->GetIndex() == CHAR_UPD_MAIL_RETURNED)
                    {
                        entry.HasReturnUpdate = true;
                        auto const& data = stmt->GetParameters()[4].data;
                        entry.ReturnCheckedIsUint32 = std::holds_alternative<uint32>(data);
                        if (entry.ReturnCheckedIsUint32)
                            entry.ReturnChecked = std::get<uint32>(data);
                    }
                }
            }
            writes.push_back(entry);
        }

        delete op;
    }

    return writes;
}

class MailProbePlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void CallLoadMail(PreparedQueryResult mailsResult, PreparedQueryResult mailItemsResult)
    {
        _LoadMail(mailsResult, mailItemsResult);
    }

    void CallSaveMail(CharacterDatabaseTransaction trans) { _SaveMail(trans); }
    void MarkMailsUpdatedForTest() { m_mailsUpdated = true; }
};

class CalendarInviteRemoveMailTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();

        MailListPacketCapture::EnsureRegistered();
        MailListPacketCapture::Entries.clear();
        MailListPacketCapture::TargetSession = nullptr;
        MailListPacketCapture::Capturing = false;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedTransactions();

        Creator = CreatePlayerInAccessor(CREATOR_GUID_LOW, "Calremcreator");
        Invitee = CreatePlayerInAccessor(INVITEE_GUID_LOW, "Calreminvitee");
        SelfRemover = CreatePlayerInAccessor(SELF_REMOVE_GUID_LOW, "Calremself");
    }

    void TearDown() override
    {
        MailListPacketCapture::Capturing = false;
        MailListPacketCapture::TargetSession = nullptr;
        MailListPacketCapture::Entries.clear();

        for (uint64 eventId : CreatedEvents)
            if (sCalendarMgr->GetEvent(eventId))
                sCalendarMgr->RemoveEvent(eventId, ObjectGuid::Empty);

        CreatedEvents.clear();

        if (ProbePlayer)
        {
            ProbePlayer->RemoveFromWorld();
            ProbePlayer->ResetMap();
            ProbePlayer = nullptr;
        }

        for (TestPlayer* player : AddedPlayers)
        {
            sCharacterCache->DeleteCharacterCacheEntry(player->GetGUID(), player->GetName());
            ObjectAccessor::RemoveObject<Player>(player);
        }

        AddedPlayers.clear();

        DrainQueuedTransactions();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayerInAccessor(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        ObjectAccessor::AddObject<Player>(player);
        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), player->GetSession()->GetAccountId(),
            name, GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);
        AddedPlayers.push_back(player);
        return player;
    }

    MailProbePlayer* CreateProbePlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();
        auto* player = new MailProbePlayer(session);
        player->ForceInitValues(guidLow);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetName(name);
        player->SetMap(GetTestMap());
        player->AddToWorld();
        ProbePlayer = player;
        return player;
    }

    CalendarEvent* CreateEvent(TestPlayer* creator, std::string const& title)
    {
        uint64 eventId = sCalendarMgr->GetFreeEventId();
        time_t eventTime = GameTime::GetGameTime().count() + DAY;
        auto* ev = new CalendarEvent(eventId, creator->GetGUID(), 0, CALENDAR_TYPE_RAID, -1, eventTime,
            CALENDAR_FLAG_ALL_ALLOWED, eventTime, title, "Event description");
        sCalendarMgr->AddEvent(ev, CALENDAR_SENDTYPE_ADD);
        CreatedEvents.push_back(eventId);
        return ev;
    }

    CalendarInvite* AddInvite(CalendarEvent* ev, TestPlayer* invitee, TestPlayer* sender,
        CalendarInviteStatus status, CalendarModerationRank rank)
    {
        uint64 inviteId = sCalendarMgr->GetFreeInviteId();
        auto* inv = new CalendarInvite(inviteId, ev->GetEventId(), invitee->GetGUID(), sender->GetGUID(),
            GameTime::GetGameTime().count(), status, rank, "");
        sCalendarMgr->AddInvite(ev, inv);
        return inv;
    }

    TestPlayer* Creator = nullptr;
    TestPlayer* Invitee = nullptr;
    TestPlayer* SelfRemover = nullptr;
    MailProbePlayer* ProbePlayer = nullptr;
    std::vector<TestPlayer*> AddedPlayers;
    std::vector<uint64> CreatedEvents;
};
} // namespace

TEST_F(CalendarInviteRemoveMailTest, RemoveInviteSendsCalendarMailWithInviteFlagAndSkipsSelfRemoval)
{
    CalendarEvent* ev = CreateEvent(Creator, "Raid Night");
    AddInvite(ev, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* invTarget = AddInvite(ev, Invitee, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);
    CalendarInvite* invSelf = AddInvite(ev, SelfRemover, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);
    DrainQueuedTransactions();

    std::string const expectedSubject = ev->BuildCalendarMailSubject(Creator->GetGUID());
    std::string const expectedBody = ev->BuildCalendarMailBody();

    sCalendarMgr->RemoveInvite(invTarget->GetInviteId(), ev->GetEventId(), Creator->GetGUID());

    ASSERT_EQ(Invitee->GetMailSize(), 1u);
    EXPECT_EQ(Invitee->unReadMails, 1u);

    Mail const* mail = Invitee->GetMails().front();
    ASSERT_NE(mail, nullptr);
    EXPECT_EQ(mail->messageType, MAIL_CALENDAR);
    EXPECT_EQ(mail->sender, ev->GetEventId());
    EXPECT_EQ(mail->subject, expectedSubject);
    EXPECT_EQ(mail->body, expectedBody);
    EXPECT_EQ(mail->checked, REMOVAL_MAIL_FLAGS);

    std::vector<QueuedMailWrite> writes = DrainQueuedTransactions();
    ASSERT_EQ(writes.size(), 1u);
    EXPECT_TRUE(writes[0].HasInviteDelete);
    EXPECT_TRUE(writes[0].HasMailInsert);
    EXPECT_TRUE(writes[0].InsertCheckedIsUint32);
    EXPECT_EQ(writes[0].InsertChecked, REMOVAL_MAIL_FLAGS);

    MailListPacketCapture::Entries.clear();
    MailListPacketCapture::TargetSession = Invitee->GetSession();
    MailListPacketCapture::Capturing = true;
    Invitee->GetSession()->SendMailList();
    MailListPacketCapture::Capturing = false;

    ASSERT_EQ(MailListPacketCapture::Entries.size(), 1u);
    EXPECT_EQ(MailListPacketCapture::Entries[0].MessageType, MAIL_CALENDAR);
    EXPECT_EQ(MailListPacketCapture::Entries[0].SenderEntry, ev->GetEventId());
    EXPECT_EQ(MailListPacketCapture::Entries[0].Flags, REMOVAL_MAIL_FLAGS);
    EXPECT_EQ(MailListPacketCapture::Entries[0].Subject, expectedSubject);
    EXPECT_EQ(MailListPacketCapture::Entries[0].Body, expectedBody);

    // Self-removal must not send a removal mail
    sCalendarMgr->RemoveInvite(invSelf->GetInviteId(), ev->GetEventId(), SelfRemover->GetGUID());
    EXPECT_EQ(SelfRemover->GetMailSize(), 0u);

    std::vector<QueuedMailWrite> selfWrites = DrainQueuedTransactions();
    ASSERT_EQ(selfWrites.size(), 1u);
    EXPECT_TRUE(selfWrites[0].HasInviteDelete);
    EXPECT_FALSE(selfWrites[0].HasMailInsert);
}

TEST_F(CalendarInviteRemoveMailTest, MailCheckMaskBit0x100SurvivesDbLoadSaveAndExpiredScan)
{
    time_t const now = GameTime::GetGameTime().count();
    MailProbePlayer* probe = CreateProbePlayer(PROBE_GUID_LOW, "Mailflagprobe");

    LoadedMailRow row;
    row.Id = 9101;
    row.MessageType = MAIL_CALENDAR;
    row.Sender = 42;
    row.Receiver = PROBE_GUID_LOW;
    row.Subject = "8401:Raid Night";
    row.Body = "123456";
    row.ExpireTime = uint32(now + 30 * DAY);
    row.DeliverTime = uint32(now - 60);
    row.Checked = REMOVAL_MAIL_FLAGS;

    auto loaded = std::make_shared<LoadedMailResultSet>(std::vector<LoadedMailRow>{ row });
    probe->CallLoadMail(loaded, nullptr);

    ASSERT_EQ(probe->GetMailSize(), 1u);
    Mail* mail = probe->GetMails().front();
    ASSERT_NE(mail, nullptr);
    EXPECT_EQ(mail->checked, REMOVAL_MAIL_FLAGS);

    mail->checked |= MAIL_CHECK_MASK_READ;
    mail->state = MAIL_STATE_CHANGED;
    probe->MarkMailsUpdatedForTest();

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    probe->CallSaveMail(trans);

    bool foundUpdate = false;
    for (SQLElementData const& elem : trans->GetQueriesForTest())
    {
        if (elem.type != SQL_ELEMENT_PREPARED)
            continue;

        PreparedStatementBase const* stmt = std::get<PreparedStatementBase*>(elem.element);
        if (!stmt || stmt->GetIndex() != CHAR_UPD_MAIL)
            continue;

        foundUpdate = true;
        auto const& data = stmt->GetParameters()[5].data;
        ASSERT_TRUE(std::holds_alternative<uint32>(data));
        EXPECT_EQ(std::get<uint32>(data), REMOVAL_MAIL_FLAGS | MAIL_CHECK_MASK_READ);
    }

    EXPECT_TRUE(foundUpdate);

    // Expired mail scan reads and writes checked as uint32
    ExpiredMailRow expired;
    expired.Id = 9102;
    expired.MessageType = MAIL_NORMAL;
    expired.Sender = CREATOR_GUID_LOW;
    expired.Receiver = INVITEE_GUID_LOW;
    expired.ExpireTime = uint32(now - 60);
    expired.Checked = MAIL_CHECK_MASK_NONE;
    expired.Money = 1000;

    auto expiredSet = std::make_shared<ExpiredMailResultSet>(std::vector<ExpiredMailRow>{ expired });
    auto [deletedCount, returnedCount] = sMailMgr->ProcessExpiredMails(false, now, expiredSet, nullptr);
    EXPECT_EQ(deletedCount, 0u);
    EXPECT_EQ(returnedCount, 1u);

    std::vector<QueuedMailWrite> writes = DrainQueuedTransactions();
    ASSERT_EQ(writes.size(), 1u);
    EXPECT_TRUE(writes[0].HasReturnUpdate);
    EXPECT_TRUE(writes[0].ReturnCheckedIsUint32);
    EXPECT_EQ(writes[0].ReturnChecked, uint32(MAIL_CHECK_MASK_RETURNED));
}
