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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "AuctionHouseMgr.h"
#include "CharacterCache.h"
#include "Common.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "GameTime.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AuctionHouseScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SQLOperation.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_AUCTION_ITEM_ENTRY = 900701;
constexpr uint32 TEST_AUCTION_ID_FIRST   = 900801;
constexpr uint32 TEST_AUCTION_ID_SECOND  = 900802;
constexpr uint32 TEST_NEUTRAL_HOUSE_ID   = 7;
constexpr uint32 TEST_DELIVERY_DELAY     = 3600;
constexpr int32  TEST_RANDOM_PROPERTY_ID = 1180;
constexpr int32  TEST_RANDOM_SUFFIX_ID   = -42;

class AuctionNotificationCapture : public ServerScript
{
public:
    AuctionNotificationCapture() : ServerScript("AuctionNotificationCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_AUCTION_BIDDER_NOTIFICATION)
            BidderNotifications.emplace_back(session, packet);
        else if (opcode == SMSG_AUCTION_OWNER_NOTIFICATION)
            OwnerNotifications.emplace_back(session, packet);
        else if (opcode == SMSG_AUCTION_LIST_PENDING_SALES)
            PendingSaleLists.emplace_back(session, packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new AuctionNotificationCapture();
    }

    static void Clear()
    {
        BidderNotifications.clear();
        OwnerNotifications.clear();
        PendingSaleLists.clear();
    }

    inline static AuctionNotificationCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<std::pair<WorldSession*, WorldPacket>> BidderNotifications;
    inline static std::vector<std::pair<WorldSession*, WorldPacket>> OwnerNotifications;
    inline static std::vector<std::pair<WorldSession*, WorldPacket>> PendingSaleLists;
};

void DrainCharacterQueue()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class AuctionNotificationsAndMailsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ScriptRegistry<AuctionHouseScript>::InitEnabledHooksIfNeeded(AUCTIONHOUSEHOOK_END);
        AuctionNotificationCapture::EnsureRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterQueue();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAIL_DELIVERY_DELAY)).WillByDefault(Return(TEST_DELIVERY_DELAY));

        _itemTemplate.ItemId = TEST_AUCTION_ITEM_ENTRY;
        _itemTemplate.Class = ITEM_CLASS_ARMOR;
        _itemTemplate.InventoryType = INVTYPE_WRISTS;
        _itemTemplate.Quality = ITEM_QUALITY_UNCOMMON;
        _itemTemplate.Stackable = 1;
        _itemTemplate.AllowableClass = -1;
        _itemTemplate.AllowableRace = -1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_AUCTION_ITEM_ENTRY)
            templates->resize(TEST_AUCTION_ITEM_ENTRY + 1);

        (*templates)[TEST_AUCTION_ITEM_ENTRY] = &_itemTemplate;

        _houseEntry = new AuctionHouseEntry{};
        _houseEntry->houseId = TEST_NEUTRAL_HOUSE_ID;
        _houseEntry->depositPercent = 25;
        _houseEntry->cutPercent = 15;
        sAuctionHouseStore.SetEntry(TEST_NEUTRAL_HOUSE_ID, _houseEntry);

        Seller = MakePlayer(9801, "AucSeller");
        OldBidder = MakePlayer(9802, "AucOldBid");
        NewBidder = MakePlayer(9803, "AucNewBid");

        Auctioneer = CreateTestCreature(9804, 8669, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Auctioneer->ReplaceAllNpcFlags(UNIT_NPC_FLAG_AUCTIONEER);
        Auctioneer->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Auctioneer->GetGUID(), Auctioneer);

        AuctionNotificationCapture::Clear();
        AuctionNotificationCapture::Active = true;
    }

    void TearDown() override
    {
        AuctionNotificationCapture::Active = false;
        AuctionNotificationCapture::Clear();

        for (uint32 auctionId : _auctionIds)
        {
            if (AuctionEntry* auction = House()->GetAuction(auctionId))
                House()->RemoveAuction(auction);
        }
        _auctionIds.clear();

        for (ObjectGuid itemGuid : _itemGuids)
        {
            Item* item = sAuctionMgr->GetAItem(itemGuid);
            bool const ownedByMail = Seller->GetMItem(itemGuid.GetCounter()) != nullptr
                || OldBidder->GetMItem(itemGuid.GetCounter()) != nullptr
                || NewBidder->GetMItem(itemGuid.GetCounter()) != nullptr;
            sAuctionMgr->RemoveAItem(itemGuid);
            if (item && !ownedByMail)
                delete item;
        }
        _itemGuids.clear();

        GetTestMap()->GetObjectsStore().Remove<Creature>(Auctioneer->GetGUID());

        CleanupPlayer(NewBidder, "AucNewBid");
        CleanupPlayer(OldBidder, "AucOldBid");
        CleanupPlayer(Seller, "AucSeller");

        sAuctionHouseStore.SetEntry(TEST_NEUTRAL_HOUSE_ID, nullptr);
        _houseEntry = nullptr;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_AUCTION_ITEM_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);

        DrainCharacterQueue();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* MakePlayer(ObjectGuid::LowType guidLow, char const* name)
    {
        TestPlayer* p = CreateTestPlayer(guidLow, name);
        p->SetName(name);
        p->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        p->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        p->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        p->setTeamId(TEAM_ALLIANCE);
        p->SetLevel(80);
        p->SetMaxHealth(1000);
        p->SetHealth(1000);
        p->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(p);
        sCharacterCache->AddCharacterCacheEntry(p->GetGUID(), p->GetSession()->GetAccountId(), name,
            GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);
        return p;
    }

    void CleanupPlayer(TestPlayer* p, char const* name)
    {
        if (!p)
            return;

        sCharacterCache->DeleteCharacterCacheEntry(p->GetGUID(), name);
        ObjectAccessor::RemoveObject<Player>(p);
    }

    // Asks for the seller's pending sales and returns the answer
    WorldPacket RequestPendingSales()
    {
        AuctionNotificationCapture::PendingSaleLists.clear();

        WorldPacket request(CMSG_AUCTION_LIST_PENDING_SALES, 8);
        request << Auctioneer->GetGUID();
        Seller->GetSession()->HandleAuctionListPendingSales(request);

        if (AuctionNotificationCapture::PendingSaleLists.size() != 1)
        {
            ADD_FAILURE() << "Expected exactly one SMSG_AUCTION_LIST_PENDING_SALES";
            return WorldPacket(SMSG_AUCTION_LIST_PENDING_SALES, 0);
        }

        return AuctionNotificationCapture::PendingSaleLists[0].second;
    }

    AuctionHouseObject* House() { return sAuctionMgr->GetAuctionsMap(TEST_FACTION_HOSTILE_TO_MONSTERS); }

    AuctionEntry* ListAuction(uint32 auctionId, ObjectGuid owner, uint32 bid, uint32 buyout, ObjectGuid bidder,
        int32 randomPropertyId, time_t expireTime = 0)
    {
        Item* item = Item::CreateItem(TEST_AUCTION_ITEM_ENTRY, 1, nullptr);
        item->SetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID, randomPropertyId);
        sAuctionMgr->AddAItem(item);
        _itemGuids.push_back(item->GetGUID());

        auto* auction = new AuctionEntry();
        auction->Id = auctionId;
        auction->houseId = AuctionHouseId::Neutral;
        auction->item_guid = item->GetGUID();
        auction->item_template = TEST_AUCTION_ITEM_ENTRY;
        auction->itemCount = 1;
        auction->owner = owner;
        auction->startbid = 10000;
        auction->bid = bid;
        auction->buyout = buyout;
        auction->expire_time = expireTime;
        auction->bidder = bidder;
        auction->deposit = 1000;
        auction->auctionHouseEntry = _houseEntry;
        House()->AddAuction(auction);
        _auctionIds.push_back(auctionId);
        return auction;
    }

    TestPlayer* Seller = nullptr;
    TestPlayer* OldBidder = nullptr;
    TestPlayer* NewBidder = nullptr;
    TestCreature* Auctioneer = nullptr;

private:
    ItemTemplate _itemTemplate{};
    AuctionHouseEntry* _houseEntry = nullptr;
    size_t _oldTemplateSize = 0;
    std::vector<uint32> _auctionIds;
    std::vector<ObjectGuid> _itemGuids;
};
}

// Auction mail subjects carry the item's random property id so the inbox and invoice show its suffix.
// cppcheck-suppress syntaxError
TEST_F(AuctionNotificationsAndMailsTest, MailSubjectIncludesRandomPropertyId)
{
    AuctionEntry* auction = ListAuction(TEST_AUCTION_ID_FIRST, Seller->GetGUID(), 10000, 50000, OldBidder->GetGUID(),
        TEST_RANDOM_PROPERTY_ID);

    std::string const expectedPrefix = std::to_string(TEST_AUCTION_ITEM_ENTRY) + ':'
        + std::to_string(TEST_RANDOM_PROPERTY_ID) + ':';
    EXPECT_EQ(auction->BuildAuctionMailSubject(AUCTION_WON),
        expectedPrefix + std::to_string(AUCTION_WON) + ':' + std::to_string(TEST_AUCTION_ID_FIRST) + ":1");
    EXPECT_EQ(auction->BuildAuctionMailSubject(AUCTION_SALE_PENDING),
        expectedPrefix + std::to_string(AUCTION_SALE_PENDING) + ':' + std::to_string(TEST_AUCTION_ID_FIRST) + ":1");
}

// Negative random suffix ids must be formatted as signed integers in the mail subject.
TEST_F(AuctionNotificationsAndMailsTest, MailSubjectIncludesNegativeRandomSuffixId)
{
    AuctionEntry* auction = ListAuction(TEST_AUCTION_ID_FIRST, Seller->GetGUID(), 10000, 50000, OldBidder->GetGUID(),
        TEST_RANDOM_SUFFIX_ID);

    EXPECT_EQ(auction->BuildAuctionMailSubject(AUCTION_SUCCESSFUL),
        std::to_string(TEST_AUCTION_ITEM_ENTRY) + ':' + std::to_string(TEST_RANDOM_SUFFIX_ID) + ':'
        + std::to_string(AUCTION_SUCCESSFUL) + ':' + std::to_string(TEST_AUCTION_ID_FIRST) + ":1");
}

// Outbid and won notifications carry the item's random property id so chat notices include the item suffix.
TEST_F(AuctionNotificationsAndMailsTest, OutbidAndWonNotificationsIncludeRandomPropertyId)
{
    AuctionEntry* auction = ListAuction(TEST_AUCTION_ID_FIRST, Seller->GetGUID(), 10000, 50000, OldBidder->GetGUID(),
        TEST_RANDOM_PROPERTY_ID);

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    sAuctionMgr->SendAuctionOutbiddedMail(auction, 20000, NewBidder, trans);

    ASSERT_EQ(AuctionNotificationCapture::BidderNotifications.size(), 1u);
    EXPECT_EQ(AuctionNotificationCapture::BidderNotifications[0].first, OldBidder->GetSession());
    {
        WorldPacket pkt = AuctionNotificationCapture::BidderNotifications[0].second;
        EXPECT_EQ(pkt.read<uint32>(), TEST_NEUTRAL_HOUSE_ID);
        EXPECT_EQ(pkt.read<uint32>(), TEST_AUCTION_ID_FIRST);
        EXPECT_EQ(pkt.read<uint64>(), NewBidder->GetGUID().GetRawValue());
        EXPECT_EQ(pkt.read<uint32>(), 20000u);
        EXPECT_EQ(pkt.read<uint32>(), 1000u);
        EXPECT_EQ(pkt.read<uint32>(), TEST_AUCTION_ITEM_ENTRY);
        EXPECT_EQ(pkt.read<int32>(), TEST_RANDOM_PROPERTY_ID);
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    AuctionNotificationCapture::Clear();
    auction->bidder = NewBidder->GetGUID();
    auction->bid = 20000;
    sAuctionMgr->SendAuctionWonMail(auction, trans);

    ASSERT_EQ(AuctionNotificationCapture::BidderNotifications.size(), 1u);
    EXPECT_EQ(AuctionNotificationCapture::BidderNotifications[0].first, NewBidder->GetSession());
    {
        WorldPacket pkt = AuctionNotificationCapture::BidderNotifications[0].second;
        EXPECT_EQ(pkt.read<uint32>(), TEST_NEUTRAL_HOUSE_ID);
        EXPECT_EQ(pkt.read<uint32>(), TEST_AUCTION_ID_FIRST);
        EXPECT_EQ(pkt.read<uint64>(), NewBidder->GetGUID().GetRawValue());
        EXPECT_EQ(pkt.read<uint32>(), 0u);
        EXPECT_EQ(pkt.read<uint32>(), 0u);
        EXPECT_EQ(pkt.read<uint32>(), TEST_AUCTION_ITEM_ENTRY);
        EXPECT_EQ(pkt.read<int32>(), TEST_RANDOM_PROPERTY_ID);
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }
}

// Sold and expired owner notifications carry randomPropertyId and report the proceeds delivery delay on sales.
TEST_F(AuctionNotificationsAndMailsTest, SoldAndExpiredOwnerNotificationsIncludeRandomPropertyIdAndMailDelay)
{
    AuctionEntry* sold = ListAuction(TEST_AUCTION_ID_FIRST, Seller->GetGUID(), 25000, 50000, NewBidder->GetGUID(),
        TEST_RANDOM_SUFFIX_ID);
    AuctionEntry* expired = ListAuction(TEST_AUCTION_ID_SECOND, Seller->GetGUID(), 0, 50000, ObjectGuid::Empty,
        TEST_RANDOM_PROPERTY_ID);

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    sAuctionMgr->SendAuctionSuccessfulMail(sold, trans);

    ASSERT_EQ(AuctionNotificationCapture::OwnerNotifications.size(), 1u);
    EXPECT_EQ(AuctionNotificationCapture::OwnerNotifications[0].first, Seller->GetSession());
    {
        WorldPacket pkt = AuctionNotificationCapture::OwnerNotifications[0].second;
        EXPECT_EQ(pkt.read<uint32>(), TEST_AUCTION_ID_FIRST);
        EXPECT_EQ(pkt.read<uint32>(), 25000u);
        EXPECT_EQ(pkt.read<uint32>(), 0u);
        EXPECT_EQ(pkt.read<uint64>(), 0u);
        EXPECT_EQ(pkt.read<uint32>(), TEST_AUCTION_ITEM_ENTRY);
        EXPECT_EQ(pkt.read<int32>(), TEST_RANDOM_SUFFIX_ID);
        EXPECT_FLOAT_EQ(pkt.read<float>(), float(TEST_DELIVERY_DELAY));
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    AuctionNotificationCapture::Clear();
    sAuctionMgr->SendAuctionExpiredMail(expired, trans);

    ASSERT_EQ(AuctionNotificationCapture::OwnerNotifications.size(), 1u);
    EXPECT_EQ(AuctionNotificationCapture::OwnerNotifications[0].first, Seller->GetSession());
    {
        WorldPacket pkt = AuctionNotificationCapture::OwnerNotifications[0].second;
        EXPECT_EQ(pkt.read<uint32>(), TEST_AUCTION_ID_SECOND);
        EXPECT_EQ(pkt.read<uint32>(), 0u);
        EXPECT_EQ(pkt.read<uint32>(), 0u);
        EXPECT_EQ(pkt.read<uint64>(), 0u);
        EXPECT_EQ(pkt.read<uint32>(), TEST_AUCTION_ITEM_ENTRY);
        EXPECT_EQ(pkt.read<int32>(), TEST_RANDOM_PROPERTY_ID);
        EXPECT_FLOAT_EQ(pkt.read<float>(), 0.0f);
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }
}

// A non-buyout bid notifies the online seller with a non-zero bidder guid and min increment so the Auctions tab
// updates live without showing a sold message.
TEST_F(AuctionNotificationsAndMailsTest, LiveBidNotifiesOnlineOwnerWithBidderAndIncrement)
{
    ListAuction(TEST_AUCTION_ID_FIRST, Seller->GetGUID(), 0, 50000, ObjectGuid::Empty, TEST_RANDOM_PROPERTY_ID);
    NewBidder->SetMoney(100000);

    WorldPacket bidPacket(CMSG_AUCTION_PLACE_BID, 8 + 4 + 4);
    bidPacket << Auctioneer->GetGUID() << uint32(TEST_AUCTION_ID_FIRST) << uint32(20000);
    NewBidder->GetSession()->HandleAuctionPlaceBid(bidPacket);

    ASSERT_EQ(AuctionNotificationCapture::OwnerNotifications.size(), 1u);
    EXPECT_EQ(AuctionNotificationCapture::OwnerNotifications[0].first, Seller->GetSession());

    WorldPacket pkt = AuctionNotificationCapture::OwnerNotifications[0].second;
    EXPECT_EQ(pkt.read<uint32>(), TEST_AUCTION_ID_FIRST);
    EXPECT_EQ(pkt.read<uint32>(), 20000u);
    EXPECT_EQ(pkt.read<uint32>(), 1000u);
    EXPECT_EQ(pkt.read<uint64>(), NewBidder->GetGUID().GetRawValue());
    EXPECT_EQ(pkt.read<uint32>(), TEST_AUCTION_ITEM_ENTRY);
    EXPECT_EQ(pkt.read<int32>(), TEST_RANDOM_PROPERTY_ID);
    EXPECT_FLOAT_EQ(pkt.read<float>(), 0.0f);
    EXPECT_EQ(pkt.rpos(), pkt.size());
}

// An auction won when its timer expires sends both the immediate sale-pending invoice and the delayed proceeds mail.
TEST_F(AuctionNotificationsAndMailsTest, ExpiredAuctionWithBidderSendsSalePendingMail)
{
    time_t const now = GameTime::GetGameTime().count();
    ListAuction(TEST_AUCTION_ID_FIRST, Seller->GetGUID(), 20000, 50000, NewBidder->GetGUID(),
        TEST_RANDOM_PROPERTY_ID, now - 10);

    EXPECT_EQ(House()->UpdateExpired(1), 1u);

    std::string const pendingSubject = std::to_string(TEST_AUCTION_ITEM_ENTRY) + ':'
        + std::to_string(TEST_RANDOM_PROPERTY_ID) + ':' + std::to_string(AUCTION_SALE_PENDING) + ':'
        + std::to_string(TEST_AUCTION_ID_FIRST) + ":1";
    std::string const soldSubject = std::to_string(TEST_AUCTION_ITEM_ENTRY) + ':'
        + std::to_string(TEST_RANDOM_PROPERTY_ID) + ':' + std::to_string(AUCTION_SUCCESSFUL) + ':'
        + std::to_string(TEST_AUCTION_ID_FIRST) + ":1";

    Mail const* pendingMail = nullptr;
    Mail const* soldMail = nullptr;
    for (Mail const* mail : Seller->GetMails())
    {
        if (mail->subject == pendingSubject)
            pendingMail = mail;
        else if (mail->subject == soldSubject)
            soldMail = mail;
    }

    ASSERT_NE(pendingMail, nullptr);
    EXPECT_EQ(pendingMail->money, 0u);
    EXPECT_LE(pendingMail->deliver_time, now);

    ASSERT_NE(soldMail, nullptr);
    EXPECT_GT(soldMail->money, 0u);
    EXPECT_EQ(soldMail->deliver_time, now + TEST_DELIVERY_DELAY);
}

// A sold auction is listed from its payment mail until that mail is delivered. The client only accepts that mail type.
TEST_F(AuctionNotificationsAndMailsTest, PendingSalesListShowsSoldAuctionUntilPayment)
{
    time_t const now = GameTime::GetGameTime().count();
    ListAuction(TEST_AUCTION_ID_FIRST, Seller->GetGUID(), 20000, 50000, NewBidder->GetGUID(),
        TEST_RANDOM_SUFFIX_ID, now - 10);

    ASSERT_EQ(House()->UpdateExpired(1), 1u);

    std::string const paymentSubject = std::to_string(TEST_AUCTION_ITEM_ENTRY) + ':'
        + std::to_string(TEST_RANDOM_SUFFIX_ID) + ':' + std::to_string(AUCTION_SUCCESSFUL) + ':'
        + std::to_string(TEST_AUCTION_ID_FIRST) + ":1";

    Mail* paymentMail = nullptr;
    for (Mail* mail : Seller->GetMails())
        if (mail->subject == paymentSubject)
            paymentMail = mail;

    ASSERT_NE(paymentMail, nullptr);

    // The sale pending mail is in the mailbox data too, but only the payment mail is listed
    WorldPacket pkt = RequestPendingSales();
    ASSERT_GT(pkt.size(), sizeof(uint32));
    EXPECT_EQ(pkt.read<uint32>(), 1u);

    std::string subject;
    std::string body;
    pkt >> subject >> body;
    EXPECT_EQ(subject, paymentSubject);
    EXPECT_EQ(body, paymentMail->body);
    EXPECT_EQ(pkt.read<uint32>(), paymentMail->messageID);
    EXPECT_EQ(pkt.read<uint32>(), 0u);
    EXPECT_FLOAT_EQ(pkt.read<float>(), float(TEST_DELIVERY_DELAY) / DAY);
    EXPECT_EQ(pkt.rpos(), pkt.size());

    paymentMail->state = MAIL_STATE_DELETED;
    WorldPacket deletedPkt = RequestPendingSales();
    ASSERT_EQ(deletedPkt.size(), sizeof(uint32));
    EXPECT_EQ(deletedPkt.read<uint32>(), 0u);

    paymentMail->state = MAIL_STATE_UNCHANGED;
    paymentMail->deliver_time = now;
    WorldPacket deliveredPkt = RequestPendingSales();
    ASSERT_EQ(deliveredPkt.size(), sizeof(uint32));
    EXPECT_EQ(deliveredPkt.read<uint32>(), 0u);
}
