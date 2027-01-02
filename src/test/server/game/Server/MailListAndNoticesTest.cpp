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
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "GameTime.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SQLOperation.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <cstddef>
#include <ctime>
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_MAILBOX_ENTRY    = 904219;
constexpr uint32 TEST_LOCKBOX_ENTRY    = 904230;
constexpr uint32 TEST_PLAIN_ITEM_ENTRY = 904231;
constexpr uint32 INITIAL_MONEY         = 1000;

struct MailAttachmentEntry
{
    uint8 Slot = 0;
    uint32 ItemGuidLow = 0;
    uint32 Entry = 0;
    uint8 Unlocked = 0;
};

struct MailListPacket
{
    uint32 RealCount = 0;
    uint8 ShownCount = 0;
    std::vector<MailAttachmentEntry> Attachments;
};

struct NextMailSenderInfo
{
    ObjectGuid PlayerGuid;
    uint32 SenderEntry = 0;
    uint32 MessageType = 0;
    uint32 Stationery = 0;
    float TimeLeft = 0.0f;
};

struct NextMailTimePacket
{
    float NextTime = 0.0f;
    uint32 Count = 0;
    std::vector<NextMailSenderInfo> Senders;
};

struct MailResultPacket
{
    uint32 MailId = 0;
    uint32 Action = 0;
    uint32 Error = 0;
};

class MailListAndNoticesPacketCapture : public ServerScript
{
public:
    MailListAndNoticesPacketCapture()
        : ServerScript("MailListAndNoticesPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == SMSG_MAIL_LIST_RESULT)
        {
            WorldPacket copy(packet);
            MailListPacket parsed;
            copy >> parsed.RealCount >> parsed.ShownCount;
            for (uint8 i = 0; i < parsed.ShownCount; ++i)
            {
                uint16 messageSize = 0;
                uint32 messageId = 0;
                uint8 messageType = 0;
                copy >> messageSize >> messageId >> messageType;
                if (messageType == MAIL_NORMAL)
                    copy.read_skip<ObjectGuid>();
                else
                    copy.read_skip<uint32>();

                copy.read_skip<uint32>(); // COD
                copy.read_skip<uint32>(); // unused
                copy.read_skip<uint32>(); // stationery
                copy.read_skip<uint32>(); // money
                copy.read_skip<uint32>(); // flags
                copy.read_skip<float>();  // expire time
                copy.read_skip<uint32>(); // mail template

                std::string subject;
                std::string body;
                uint8 itemCount = 0;
                copy >> subject >> body >> itemCount;

                for (uint8 k = 0; k < itemCount; ++k)
                {
                    MailAttachmentEntry entry;
                    copy >> entry.Slot >> entry.ItemGuidLow >> entry.Entry;
                    for (uint8 j = 0; j < MAX_INSPECTED_ENCHANTMENT_SLOT; ++j)
                    {
                        copy.read_skip<uint32>();
                        copy.read_skip<uint32>();
                        copy.read_skip<uint32>();
                    }
                    copy.read_skip<int32>();  // random property id
                    copy.read_skip<uint32>(); // suffix factor
                    copy.read_skip<uint32>(); // stack count
                    copy.read_skip<uint32>(); // charges
                    copy.read_skip<uint32>(); // max durability
                    copy.read_skip<uint32>(); // durability
                    copy >> entry.Unlocked;
                    parsed.Attachments.push_back(entry);
                }
            }
            EXPECT_EQ(copy.rpos(), copy.size());
            MailLists.push_back(parsed);
        }
        else if (packet.GetOpcode() == MSG_QUERY_NEXT_MAIL_TIME)
        {
            WorldPacket copy(packet);
            NextMailTimePacket parsed;
            copy >> parsed.NextTime >> parsed.Count;
            for (uint32 i = 0; i < parsed.Count; ++i)
            {
                NextMailSenderInfo info;
                copy >> info.PlayerGuid >> info.SenderEntry >> info.MessageType >> info.Stationery >> info.TimeLeft;
                parsed.Senders.push_back(info);
            }
            EXPECT_EQ(copy.rpos(), copy.size());
            NextMailResponses.push_back(parsed);
        }
        else if (packet.GetOpcode() == SMSG_SEND_MAIL_RESULT)
        {
            WorldPacket copy(packet);
            MailResultPacket result;
            copy >> result.MailId >> result.Action >> result.Error;
            MailResults.push_back(result);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MailListAndNoticesPacketCapture();
    }

    static void Clear()
    {
        MailLists.clear();
        NextMailResponses.clear();
        MailResults.clear();
    }

    inline static MailListAndNoticesPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<MailListPacket> MailLists;
    inline static std::vector<NextMailTimePacket> NextMailResponses;
    inline static std::vector<MailResultPacket> MailResults;
};

void DrainCharacterQueue()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

ItemTemplate MakeTestItemTemplate(uint32 entry, uint32 lockId)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_MISC;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Stackable = 1;
    tmpl.BuyCount = 1;
    tmpl.LockID = lockId;
    tmpl.AllowableClass = uint32(-1);
    tmpl.AllowableRace = uint32(-1);
    return tmpl;
}

class MailListAndNoticesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        MailListAndNoticesPacketCapture::EnsureRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterQueue();

        _lockboxTemplate = MakeTestItemTemplate(TEST_LOCKBOX_ENTRY, 1);
        _plainItemTemplate = MakeTestItemTemplate(TEST_PLAIN_ITEM_ENTRY, 0);
        _bodyItemTemplate = MakeTestItemTemplate(MAIL_BODY_ITEM_TEMPLATE, 0);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        std::size_t const maxEntry = std::max<std::size_t>({ TEST_LOCKBOX_ENTRY, TEST_PLAIN_ITEM_ENTRY,
                                                             MAIL_BODY_ITEM_TEMPLATE });
        if (templates->size() <= maxEntry)
            templates->resize(maxEntry + 1, nullptr);

        _savedLockboxTemplate = (*templates)[TEST_LOCKBOX_ENTRY];
        _savedPlainItemTemplate = (*templates)[TEST_PLAIN_ITEM_ENTRY];
        _savedBodyItemTemplate = (*templates)[MAIL_BODY_ITEM_TEMPLATE];

        (*templates)[TEST_LOCKBOX_ENTRY] = &_lockboxTemplate;
        (*templates)[TEST_PLAIN_ITEM_ENTRY] = &_plainItemTemplate;
        (*templates)[MAIL_BODY_ITEM_TEMPLATE] = &_bodyItemTemplate;

        Sender = CreateTestPlayer(9981, "Mailnoticea");
        Sender->SetName("Mailnoticea");
        Sender->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Sender->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Sender->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Sender->setTeamId(TEAM_ALLIANCE);
        Sender->SetLevel(80);
        Sender->SetMoney(INITIAL_MONEY);
        Sender->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Sender);

        Receiver = CreateTestPlayer(9982, "Mailnoticeb");
        Receiver->SetName("Mailnoticeb");
        Receiver->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Receiver->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Receiver->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Receiver->setTeamId(TEAM_ALLIANCE);
        Receiver->SetLevel(80);
        Receiver->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Receiver);

        sCharacterCache->AddCharacterCacheEntry(Sender->GetGUID(), Sender->GetSession()->GetAccountId(),
                                                "Mailnoticea", GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);
        sCharacterCache->AddCharacterCacheEntry(Receiver->GetGUID(), Receiver->GetSession()->GetAccountId(),
                                                "Mailnoticeb", GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);

        Mailbox = CreateTestCreature(9983, TEST_MAILBOX_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Mailbox->SetEntry(TEST_MAILBOX_ENTRY);
        Mailbox->ReplaceAllNpcFlags(NPCFlags(UNIT_NPC_FLAG_MAILBOX));
        Mailbox->Relocate(0.0f, 1.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Mailbox->GetGUID(), Mailbox);

        MailListAndNoticesPacketCapture::Session = Receiver->GetSession();
        MailListAndNoticesPacketCapture::Clear();
    }

    void TearDown() override
    {
        MailListAndNoticesPacketCapture::Session = nullptr;
        MailListAndNoticesPacketCapture::Clear();

        if (Mailbox)
            GetTestMap()->GetObjectsStore().Remove<Creature>(Mailbox->GetGUID());

        if (Receiver)
        {
            sCharacterCache->DeleteCharacterCacheEntry(Receiver->GetGUID(), "Mailnoticeb");
            ObjectAccessor::RemoveObject<Player>(Receiver);
        }

        if (Sender)
        {
            sCharacterCache->DeleteCharacterCacheEntry(Sender->GetGUID(), "Mailnoticea");
            ObjectAccessor::RemoveObject<Player>(Sender);
        }

        DrainCharacterQueue();
        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_LOCKBOX_ENTRY] = _savedLockboxTemplate;
        (*templates)[TEST_PLAIN_ITEM_ENTRY] = _savedPlainItemTemplate;
        (*templates)[MAIL_BODY_ITEM_TEMPLATE] = _savedBodyItemTemplate;
        templates->resize(_oldTemplateSize);
    }

    Mail* AddMail(Player* target, uint32 mailId, uint8 messageType, uint32 senderId, std::string const& subject,
                  std::string const& body = "", bool countUnread = true)
    {
        time_t const now = GameTime::GetGameTime().count();
        Mail* m = new Mail();
        m->messageID = mailId;
        m->messageType = messageType;
        m->stationery = MAIL_STATIONERY_DEFAULT;
        m->mailTemplateId = 0;
        m->sender = senderId;
        m->receiver = target->GetGUID().GetCounter();
        m->subject = subject;
        m->body = body;
        m->expire_time = now + 30 * DAY;
        m->deliver_time = now - 10;
        m->money = 0;
        m->COD = 0;
        m->checked = MAIL_CHECK_MASK_NONE;
        m->state = MAIL_STATE_UNCHANGED;
        target->AddMail(m);
        if (countUnread)
            ++target->unReadMails;

        return m;
    }

    Item* CreateMailAttachment(ObjectGuid::LowType guidLow, uint32 entry, bool unlocked)
    {
        Item* item = new Item();
        EXPECT_TRUE(item->Create(guidLow, entry, Receiver));
        if (unlocked)
            item->SetFlag(ITEM_FIELD_FLAGS, ITEM_FIELD_FLAG_UNLOCKED);

        Receiver->AddMItem(item);
        return item;
    }

    NextMailTimePacket QueryNextMailTime(Player* target)
    {
        MailListAndNoticesPacketCapture::Session = target->GetSession();
        MailListAndNoticesPacketCapture::Clear();
        WorldPacket pkt(MSG_QUERY_NEXT_MAIL_TIME);
        target->GetSession()->HandleQueryNextMailTime(pkt);
        EXPECT_EQ(MailListAndNoticesPacketCapture::NextMailResponses.size(), 1u);
        return MailListAndNoticesPacketCapture::NextMailResponses.front();
    }

    TestPlayer* Sender = nullptr;
    TestPlayer* Receiver = nullptr;
    TestCreature* Mailbox = nullptr;

private:
    ItemTemplate _lockboxTemplate{};
    ItemTemplate _plainItemTemplate{};
    ItemTemplate _bodyItemTemplate{};
    ItemTemplate* _savedLockboxTemplate = nullptr;
    ItemTemplate* _savedPlainItemTemplate = nullptr;
    ItemTemplate* _savedBodyItemTemplate = nullptr;
    std::size_t _oldTemplateSize = 0;
};
}

TEST_F(MailListAndNoticesTest, SendMailListWritesUnlockedByteForAttachments)
{
    Mail* mail = AddMail(Receiver, 7001, MAIL_NORMAL, Sender->GetGUID().GetCounter(), "Lockboxes");
    Item* unlockedBox = CreateMailAttachment(910001, TEST_LOCKBOX_ENTRY, true);
    Item* lockedBox = CreateMailAttachment(910002, TEST_LOCKBOX_ENTRY, false);
    Item* plainItem = CreateMailAttachment(910003, TEST_PLAIN_ITEM_ENTRY, false);

    mail->AddItem(unlockedBox->GetGUID().GetCounter(), unlockedBox->GetEntry());
    mail->AddItem(lockedBox->GetGUID().GetCounter(), lockedBox->GetEntry());
    mail->AddItem(plainItem->GetGUID().GetCounter(), plainItem->GetEntry());

    WorldPacket pkt(CMSG_GET_MAIL_LIST);
    pkt << Mailbox->GetGUID();
    Receiver->GetSession()->HandleGetMailList(pkt);

    ASSERT_EQ(MailListAndNoticesPacketCapture::MailLists.size(), 1u);
    MailListPacket const& list = MailListAndNoticesPacketCapture::MailLists.front();
    ASSERT_EQ(list.ShownCount, 1u);
    ASSERT_EQ(list.Attachments.size(), 3u);
    EXPECT_EQ(list.Attachments[0].Entry, TEST_LOCKBOX_ENTRY);
    EXPECT_EQ(list.Attachments[0].Unlocked, 1u);
    EXPECT_EQ(list.Attachments[1].Entry, TEST_LOCKBOX_ENTRY);
    EXPECT_EQ(list.Attachments[1].Unlocked, 0u);
    EXPECT_EQ(list.Attachments[2].Entry, TEST_PLAIN_ITEM_ENTRY);
    EXPECT_EQ(list.Attachments[2].Unlocked, 0u);
}

TEST_F(MailListAndNoticesTest, QueryNextMailTimeResolvesAndDeduplicatesCalendarSenders)
{
    AddMail(Receiver, 7101, MAIL_NORMAL, 77, "Normal");
    AddMail(Receiver, 7102, MAIL_CALENDAR, 101, "42:First Event");
    AddMail(Receiver, 7103, MAIL_CALENDAR, 102, "42:Second Event");
    AddMail(Receiver, 7104, MAIL_CALENDAR, 103, "missing-colon");
    AddMail(Receiver, 7105, MAIL_CALENDAR, 104, "0:Zero Guid");

    NextMailTimePacket resp = QueryNextMailTime(Receiver);
    EXPECT_FLOAT_EQ(resp.NextTime, 0.0f);
    ASSERT_EQ(resp.Count, 2u);
    ASSERT_EQ(resp.Senders.size(), 2u);

    EXPECT_EQ(resp.Senders[0].PlayerGuid, ObjectGuid::Create<HighGuid::Player>(42));
    EXPECT_EQ(resp.Senders[0].SenderEntry, 0u);
    EXPECT_EQ(resp.Senders[0].MessageType, uint32(MAIL_CALENDAR));

    EXPECT_EQ(resp.Senders[1].PlayerGuid, ObjectGuid::Create<HighGuid::Player>(77));
    EXPECT_EQ(resp.Senders[1].SenderEntry, 0u);
    EXPECT_EQ(resp.Senders[1].MessageType, uint32(MAIL_NORMAL));
}

TEST_F(MailListAndNoticesTest, QueryNextMailTimeSkipsMalformedCalendarSenderWithoutClearingUnread)
{
    AddMail(Receiver, 7110, MAIL_CALENDAR, 201, "invalid");

    NextMailTimePacket resp = QueryNextMailTime(Receiver);
    EXPECT_FLOAT_EQ(resp.NextTime, 0.0f);
    EXPECT_EQ(resp.Count, 0u);
    EXPECT_EQ(Receiver->unReadMails, 1u);
}

TEST_F(MailListAndNoticesTest, SendMailIgnoresDeletedMailsForOnlineRecipientCap)
{
    for (uint32 id = 7201; id <= 7301; ++id)
        AddMail(Receiver, id, MAIL_NORMAL, Sender->GetGUID().GetCounter(), "Filler");

    ASSERT_EQ(Receiver->GetMailSize(), 101u);

    WorldPacket delPkt(CMSG_MAIL_DELETE);
    delPkt << Mailbox->GetGUID() << uint32(7201) << uint32(0);
    Receiver->GetSession()->HandleMailDelete(delPkt);

    ASSERT_EQ(Receiver->GetMailSize(), 101u);

    MailListAndNoticesPacketCapture::Session = Sender->GetSession();
    MailListAndNoticesPacketCapture::Clear();

    WorldPacket sendPkt(CMSG_SEND_MAIL);
    sendPkt << Mailbox->GetGUID() << std::string("Mailnoticeb") << std::string("Subject") << std::string("Body");
    sendPkt << uint32(MAIL_STATIONERY_DEFAULT) << uint32(0) << uint8(0);
    sendPkt << uint32(0) << uint32(0) << uint64(0) << uint8(0);
    Sender->GetSession()->HandleSendMail(sendPkt);

    ASSERT_EQ(MailListAndNoticesPacketCapture::MailResults.size(), 1u);
    EXPECT_EQ(MailListAndNoticesPacketCapture::MailResults[0].Action, uint32(MAIL_SEND));
    EXPECT_EQ(MailListAndNoticesPacketCapture::MailResults[0].Error, uint32(MAIL_OK));
    EXPECT_EQ(Receiver->GetMailSize(), 102u);
}

TEST_F(MailListAndNoticesTest, UnreadMailCountDoesNotWrapAt256)
{
    time_t const deliverTime = GameTime::GetGameTime().count() - 10;
    for (uint32 i = 0; i < 256; ++i)
    {
        AddMail(Receiver, 7400 + i, MAIL_NORMAL, 1000 + i, "Bulk", "", false);
        Receiver->AddNewMailDeliverTime(deliverTime);
    }

    EXPECT_EQ(Receiver->unReadMails, 256u);

    Receiver->UpdateNextMailTimeAndUnreads();
    EXPECT_EQ(Receiver->unReadMails, 256u);

    NextMailTimePacket resp = QueryNextMailTime(Receiver);
    EXPECT_FLOAT_EQ(resp.NextTime, 0.0f);
    EXPECT_EQ(resp.Count, 3u);
}

TEST_F(MailListAndNoticesTest, CreateTextItemOnlySetsCreatorForPlayerMail)
{
    AddMail(Receiver, 7701, MAIL_CREATURE, 4732, "Trainer", "Visit your trainer.");
    AddMail(Receiver, 7702, MAIL_GAMEOBJECT, 1234, "Chest", "A note inside.");
    AddMail(Receiver, 7703, MAIL_NORMAL, Sender->GetGUID().GetCounter(), "Letter", "Hello friend.");

    for (uint32 mailId : { 7701u, 7702u, 7703u })
    {
        WorldPacket pkt(CMSG_MAIL_CREATE_TEXT_ITEM);
        pkt << Mailbox->GetGUID() << mailId;
        Receiver->GetSession()->HandleMailCreateTextItem(pkt);
    }

    ASSERT_EQ(MailListAndNoticesPacketCapture::MailResults.size(), 3u);
    for (auto const& res : MailListAndNoticesPacketCapture::MailResults)
    {
        EXPECT_EQ(res.Action, uint32(MAIL_MADE_PERMANENT));
        EXPECT_EQ(res.Error, uint32(MAIL_OK));
    }

    Item const* creatureCopy = Receiver->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START);
    Item const* goCopy = Receiver->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1);
    Item const* playerCopy = Receiver->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 2);

    ASSERT_NE(creatureCopy, nullptr);
    ASSERT_NE(goCopy, nullptr);
    ASSERT_NE(playerCopy, nullptr);

    EXPECT_EQ(creatureCopy->GetGuidValue(ITEM_FIELD_CREATOR), ObjectGuid::Empty);
    EXPECT_EQ(goCopy->GetGuidValue(ITEM_FIELD_CREATOR), ObjectGuid::Empty);
    EXPECT_EQ(playerCopy->GetGuidValue(ITEM_FIELD_CREATOR), Sender->GetGUID());
}
