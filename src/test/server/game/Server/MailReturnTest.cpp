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
#include "Common.h"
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
#include <cstddef>
#include <ctime>
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_MAILBOX_ENTRY = 904219;
constexpr uint32 TEST_ITEM_ENTRY    = 904290;
constexpr uint32 TEST_MONEY         = 50000;

struct MailResultPacket
{
    uint32 MailId = 0;
    uint32 Action = 0;
    uint32 Error  = 0;
};

struct MailListEntry
{
    uint32 MailId     = 0;
    uint8 MessageType = 0;
    uint32 Stationery = 0;
    uint32 Money      = 0;
    uint32 Flags      = 0;
};

class MailReturnPacketCapture : public ServerScript
{
public:
    MailReturnPacketCapture() : ServerScript("MailReturnPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == SMSG_SEND_MAIL_RESULT)
        {
            WorldPacket copy(packet);
            MailResultPacket result;
            copy >> result.MailId >> result.Action >> result.Error;
            EXPECT_EQ(copy.rpos(), copy.size());
            Results.push_back(result);
            return;
        }

        if (packet.GetOpcode() == SMSG_MAIL_LIST_RESULT)
            ListPackets.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MailReturnPacketCapture();
    }

    static void Clear()
    {
        Results.clear();
        ListPackets.clear();
    }

    inline static MailReturnPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<MailResultPacket> Results;
    inline static std::vector<WorldPacket> ListPackets;
};

ItemTemplate MakeTestItemTemplate(uint32 entry)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Name1 = "Test Mail Item";
    tmpl.Class = ITEM_CLASS_ARMOR;
    tmpl.InventoryType = INVTYPE_NECK;
    tmpl.Quality = ITEM_QUALITY_RARE;
    tmpl.Stackable = 1;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    return tmpl;
}

void DrainCharacterQueue()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

std::vector<MailListEntry> ParseMailListPacket(WorldPacket const& packet)
{
    WorldPacket copy(packet);
    uint32 realCount = 0;
    uint8 mailsCount = 0;
    copy >> realCount >> mailsCount;

    std::vector<MailListEntry> entries;
    entries.reserve(mailsCount);
    for (uint8 i = 0; i < mailsCount; ++i)
    {
        uint16 msgSize = 0;
        MailListEntry entry;
        copy >> msgSize >> entry.MailId >> entry.MessageType;
        if (entry.MessageType == MAIL_NORMAL)
        {
            ObjectGuid senderGuid;
            copy >> senderGuid;
        }
        else
        {
            uint32 senderEntry = 0;
            copy >> senderEntry;
        }

        uint32 cod = 0;
        uint32 unk = 0;
        float timeLeft = 0.0f;
        uint32 mailTemplateId = 0;
        std::string subject;
        std::string body;
        uint8 itemCount = 0;
        copy >> cod >> unk >> entry.Stationery >> entry.Money >> entry.Flags >> timeLeft >> mailTemplateId
             >> subject >> body >> itemCount;
        EXPECT_EQ(itemCount, 0u);
        entries.push_back(entry);
    }

    EXPECT_EQ(copy.rpos(), copy.size());
    return entries;
}

class MailReturnTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        MailReturnPacketCapture::EnsureRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterQueue();

        _itemTemplate = MakeTestItemTemplate(TEST_ITEM_ENTRY);
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_ITEM_ENTRY)
            templates->resize(TEST_ITEM_ENTRY + 1);

        (*templates)[TEST_ITEM_ENTRY] = &_itemTemplate;

        Sender = CreateConfiguredPlayer(9981, "RetSender");
        Receiver = CreateConfiguredPlayer(9982, "RetReceiver");

        Mailbox = CreateTestCreature(9983, TEST_MAILBOX_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Mailbox->SetEntry(TEST_MAILBOX_ENTRY);
        Mailbox->ReplaceAllNpcFlags(NPCFlags(UNIT_NPC_FLAG_MAILBOX));
        Mailbox->Relocate(0.0f, 1.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Mailbox->GetGUID(), Mailbox);

        MailReturnPacketCapture::Session = Receiver->GetSession();
        MailReturnPacketCapture::Clear();
    }

    void TearDown() override
    {
        MailReturnPacketCapture::Session = nullptr;
        MailReturnPacketCapture::Clear();

        if (Mailbox)
            GetTestMap()->GetObjectsStore().Remove<Creature>(Mailbox->GetGUID());

        if (Receiver)
        {
            sCharacterCache->DeleteCharacterCacheEntry(Receiver->GetGUID(), "RetReceiver");
            ObjectAccessor::RemoveObject<Player>(Receiver);
        }

        if (Sender)
        {
            sCharacterCache->DeleteCharacterCacheEntry(Sender->GetGUID(), "RetSender");
            ObjectAccessor::RemoveObject<Player>(Sender);
        }

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_ITEM_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);

        DrainCharacterQueue();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateConfiguredPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->setTeamId(TEAM_ALLIANCE);
        player->SetLevel(80);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(player);
        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), player->GetSession()->GetAccountId(),
                                                name, GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);
        return player;
    }

    Mail* AddMailToReceiver(uint32 mailId, uint8 messageType, uint8 stationery, uint32 senderId,
        uint32 money, uint32 checked, bool attachItem, uint32 cod = 0)
    {
        time_t const now = GameTime::GetGameTime().count();
        Mail* mail = new Mail();
        mail->messageID = mailId;
        mail->messageType = messageType;
        mail->stationery = stationery;
        mail->mailTemplateId = 0;
        mail->sender = senderId;
        mail->receiver = Receiver->GetGUID().GetCounter();
        mail->subject = "Subject";
        mail->body = "Body";
        mail->expire_time = now + 30 * DAY;
        mail->deliver_time = now - 10;
        mail->money = money;
        mail->COD = cod;
        mail->checked = checked;
        mail->state = MAIL_STATE_UNCHANGED;

        if (attachItem)
        {
            Item* item = Item::CreateItem(TEST_ITEM_ENTRY, 1, Receiver);
            EXPECT_NE(item, nullptr);
            if (item)
            {
                Receiver->AddMItem(item);
                mail->AddItem(item->GetGUID().GetCounter(), TEST_ITEM_ENTRY);
            }
        }

        Receiver->AddMail(mail);
        if (!(checked & MAIL_CHECK_MASK_READ))
            ++Receiver->unReadMails;

        return mail;
    }

    void SendReturnRequest(uint32 mailId, uint64 senderRawGuid = 0)
    {
        WorldPacket pkt(CMSG_MAIL_RETURN_TO_SENDER);
        pkt << Mailbox->GetGUID() << mailId << senderRawGuid;
        Receiver->GetSession()->HandleMailReturnToSender(pkt);
    }

    void SendDeleteRequest(uint32 mailId, uint32 mailTemplateId = 0)
    {
        WorldPacket pkt(CMSG_MAIL_DELETE);
        pkt << Mailbox->GetGUID() << mailId << mailTemplateId;
        Receiver->GetSession()->HandleMailDelete(pkt);
    }

    TestPlayer* Sender = nullptr;
    TestPlayer* Receiver = nullptr;
    TestCreature* Mailbox = nullptr;

private:
    ItemTemplate _itemTemplate{};
    std::size_t _oldTemplateSize = 0;
};
}

TEST_F(MailReturnTest, RefusesReturningGMMailAndKeepsMoneyAndItem)
{
    Mail const* gmMail = AddMailToReceiver(8101, MAIL_NORMAL, MAIL_STATIONERY_GM,
        Sender->GetGUID().GetCounter(), TEST_MONEY, MAIL_CHECK_MASK_COPIED, true);
    ASSERT_EQ(gmMail->items.size(), 1u);
    ObjectGuid::LowType const itemGuidLow = gmMail->items[0].item_guid;
    ASSERT_NE(Receiver->GetMItem(itemGuidLow), nullptr);
    ASSERT_EQ(Receiver->unReadMails, 1u);

    SendReturnRequest(8101, Sender->GetGUID().GetRawValue());

    ASSERT_EQ(MailReturnPacketCapture::Results.size(), 1u);
    EXPECT_EQ(MailReturnPacketCapture::Results[0].MailId, 8101u);
    EXPECT_EQ(MailReturnPacketCapture::Results[0].Action, uint32(MAIL_RETURNED_TO_SENDER));
    EXPECT_EQ(MailReturnPacketCapture::Results[0].Error, uint32(MAIL_ERR_INTERNAL_ERROR));

    Mail const* kept = Receiver->GetMail(8101);
    ASSERT_NE(kept, nullptr);
    EXPECT_EQ(kept->state, MAIL_STATE_UNCHANGED);
    EXPECT_EQ(kept->money, TEST_MONEY);
    ASSERT_EQ(kept->items.size(), 1u);
    EXPECT_EQ(kept->items[0].item_guid, itemGuidLow);
    EXPECT_NE(Receiver->GetMItem(itemGuidLow), nullptr);
    EXPECT_EQ(Receiver->unReadMails, 1u);
    EXPECT_EQ(Sender->GetMailSize(), 0u);
}

TEST_F(MailReturnTest, RefusesReturningNonPlayerReturnedAndCODPaymentMails)
{
    Mail const* auctionMail = AddMailToReceiver(8111, MAIL_AUCTION, MAIL_STATIONERY_AUCTION,
        2, TEST_MONEY, MAIL_CHECK_MASK_NONE, true);
    Mail const* returnedMail = AddMailToReceiver(8112, MAIL_NORMAL, MAIL_STATIONERY_DEFAULT,
        Sender->GetGUID().GetCounter(), TEST_MONEY, MAIL_CHECK_MASK_RETURNED, true);
    Mail const* codPaymentMail = AddMailToReceiver(8113, MAIL_NORMAL, MAIL_STATIONERY_DEFAULT,
        Sender->GetGUID().GetCounter(), TEST_MONEY, MAIL_CHECK_MASK_COD_PAYMENT, true);

    ASSERT_EQ(auctionMail->items.size(), 1u);
    ASSERT_EQ(returnedMail->items.size(), 1u);
    ASSERT_EQ(codPaymentMail->items.size(), 1u);
    ObjectGuid::LowType const auctionItem = auctionMail->items[0].item_guid;
    ObjectGuid::LowType const returnedItem = returnedMail->items[0].item_guid;
    ObjectGuid::LowType const codItem = codPaymentMail->items[0].item_guid;
    ASSERT_EQ(Receiver->unReadMails, 3u);

    SendReturnRequest(8111);
    SendReturnRequest(8112, Sender->GetGUID().GetRawValue());
    SendReturnRequest(8113, Sender->GetGUID().GetRawValue());

    ASSERT_EQ(MailReturnPacketCapture::Results.size(), 3u);
    for (std::size_t i = 0; i < 3; ++i)
    {
        EXPECT_EQ(MailReturnPacketCapture::Results[i].MailId, 8111u + uint32(i));
        EXPECT_EQ(MailReturnPacketCapture::Results[i].Action, uint32(MAIL_RETURNED_TO_SENDER));
        EXPECT_EQ(MailReturnPacketCapture::Results[i].Error, uint32(MAIL_ERR_INTERNAL_ERROR));
    }

    ObjectGuid::LowType const expectedItems[3] = { auctionItem, returnedItem, codItem };
    for (std::size_t i = 0; i < 3; ++i)
    {
        Mail const* kept = Receiver->GetMail(8111u + uint32(i));
        ASSERT_NE(kept, nullptr);
        EXPECT_EQ(kept->state, MAIL_STATE_UNCHANGED);
        EXPECT_EQ(kept->money, TEST_MONEY);
        ASSERT_EQ(kept->items.size(), 1u);
        EXPECT_EQ(kept->items[0].item_guid, expectedItems[i]);
        EXPECT_NE(Receiver->GetMItem(expectedItems[i]), nullptr);
    }

    EXPECT_EQ(Receiver->unReadMails, 3u);
    EXPECT_EQ(Sender->GetMailSize(), 0u);
}

TEST_F(MailReturnTest, SendMailListAddsReturnedFlagOnlyToGMMailOnTheWire)
{
    Mail const* gmMail = AddMailToReceiver(8121, MAIL_NORMAL, MAIL_STATIONERY_GM,
        0, TEST_MONEY, MAIL_CHECK_MASK_COPIED, false);
    AddMailToReceiver(8122, MAIL_NORMAL, MAIL_STATIONERY_DEFAULT,
        Sender->GetGUID().GetCounter(), TEST_MONEY, MAIL_CHECK_MASK_NONE, false);

    MailReturnPacketCapture::Clear();
    Receiver->GetSession()->SendMailList(false);

    ASSERT_EQ(MailReturnPacketCapture::ListPackets.size(), 1u);
    std::vector<MailListEntry> entries = ParseMailListPacket(MailReturnPacketCapture::ListPackets[0]);
    ASSERT_EQ(entries.size(), 2u);

    bool foundGM = false;
    bool foundNormal = false;
    for (MailListEntry const& entry : entries)
    {
        if (entry.MailId == 8121u)
        {
            foundGM = true;
            EXPECT_EQ(entry.Flags, uint32(MAIL_CHECK_MASK_COPIED | MAIL_CHECK_MASK_RETURNED));
        }
        else if (entry.MailId == 8122u)
        {
            foundNormal = true;
            EXPECT_EQ(entry.Flags, uint32(MAIL_CHECK_MASK_NONE));
        }
    }

    EXPECT_TRUE(foundGM);
    EXPECT_TRUE(foundNormal);
    EXPECT_EQ(gmMail->checked, uint32(MAIL_CHECK_MASK_COPIED));
}

TEST_F(MailReturnTest, AllowsDeletingGMCODMailButRefusesReturnableCODMail)
{
    Mail const* gmCodMail = AddMailToReceiver(8131, MAIL_NORMAL, MAIL_STATIONERY_GM,
        Sender->GetGUID().GetCounter(), 0, MAIL_CHECK_MASK_COPIED, true, TEST_MONEY);
    Mail const* playerCodMail = AddMailToReceiver(8132, MAIL_NORMAL, MAIL_STATIONERY_DEFAULT,
        Sender->GetGUID().GetCounter(), 0, MAIL_CHECK_MASK_NONE, true, TEST_MONEY);
    ASSERT_EQ(gmCodMail->items.size(), 1u);
    ASSERT_EQ(playerCodMail->items.size(), 1u);
    ASSERT_EQ(Receiver->unReadMails, 2u);

    SendDeleteRequest(8131);
    SendDeleteRequest(8132);

    ASSERT_EQ(MailReturnPacketCapture::Results.size(), 2u);
    EXPECT_EQ(MailReturnPacketCapture::Results[0].MailId, 8131u);
    EXPECT_EQ(MailReturnPacketCapture::Results[0].Action, uint32(MAIL_DELETED));
    EXPECT_EQ(MailReturnPacketCapture::Results[0].Error, uint32(MAIL_OK));
    EXPECT_EQ(MailReturnPacketCapture::Results[1].MailId, 8132u);
    EXPECT_EQ(MailReturnPacketCapture::Results[1].Action, uint32(MAIL_DELETED));
    EXPECT_EQ(MailReturnPacketCapture::Results[1].Error, uint32(MAIL_ERR_INTERNAL_ERROR));

    EXPECT_EQ(gmCodMail->state, MAIL_STATE_DELETED);
    EXPECT_EQ(playerCodMail->state, MAIL_STATE_UNCHANGED);
    EXPECT_EQ(Receiver->unReadMails, 1u);
}
