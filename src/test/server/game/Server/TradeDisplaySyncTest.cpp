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
#include "Define.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "SQLOperation.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "TestPlayer.h"
#include "TradeData.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_TRADE_DISPLAY_ITEM_ENTRY_A = 900421;
constexpr uint32 TEST_TRADE_DISPLAY_ITEM_ENTRY_B = 900422;
constexpr uint32 TEST_TRADE_DISPLAY_SPELL = 900423;

struct TradeDisplayStatusEvent
{
    WorldSession* Session;
    uint32 Status;
    uint8 Slot;
};

struct TradeDisplayUpdateEvent
{
    WorldSession* Session;
    uint8 Trader;
    uint32 TradeId;
    uint32 UpdateSeq;
    uint32 AcceptSeq;
    uint32 Money;
    uint32 Spell;
    uint32 Slot0Entry;
    uint32 Slot0Count;
};

class TradeDisplayPacketCapture : public ServerScript
{
public:
    TradeDisplayPacketCapture() : ServerScript("TradeDisplayPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        if (packet.GetOpcode() == SMSG_TRADE_STATUS)
        {
            WorldPacket copy(packet);
            TradeDisplayStatusEvent ev{};
            ev.Session = session;
            copy >> ev.Status;
            if (ev.Status == TRADE_STATUS_WRONG_REALM || ev.Status == TRADE_STATUS_NOT_ON_TAPLIST)
                copy >> ev.Slot;

            Statuses.push_back(ev);
        }
        else if (packet.GetOpcode() == SMSG_TRADE_STATUS_EXTENDED)
        {
            WorldPacket copy(packet);
            TradeDisplayUpdateEvent ev{};
            ev.Session = session;
            copy >> ev.Trader >> ev.TradeId >> ev.UpdateSeq >> ev.AcceptSeq >> ev.Money >> ev.Spell;
            uint8 slot = 0;
            uint32 displayId = 0;
            copy >> slot >> ev.Slot0Entry >> displayId >> ev.Slot0Count;
            Updates.push_back(ev);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TradeDisplayPacketCapture();
    }

    static void Clear()
    {
        Statuses.clear();
        Updates.clear();
    }

    static bool HasStatus(WorldSession const* session, uint32 status)
    {
        for (auto const& ev : Statuses)
            if (ev.Session == session && ev.Status == status)
                return true;

        return false;
    }

    static TradeDisplayStatusEvent const* LastStatus(WorldSession const* session, uint32 status)
    {
        for (auto it = Statuses.rbegin(); it != Statuses.rend(); ++it)
            if (it->Session == session && it->Status == status)
                return &(*it);

        return nullptr;
    }

    static uint32 CountUpdates(WorldSession const* session, uint8 trader)
    {
        uint32 count = 0;
        for (auto const& ev : Updates)
            if (ev.Session == session && ev.Trader == trader)
                ++count;

        return count;
    }

    static TradeDisplayUpdateEvent const* LastUpdate(WorldSession const* session, uint8 trader)
    {
        for (auto it = Updates.rbegin(); it != Updates.rend(); ++it)
            if (it->Session == session && it->Trader == trader)
                return &(*it);

        return nullptr;
    }

    inline static TradeDisplayPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<TradeDisplayStatusEvent> Statuses;
    inline static std::vector<TradeDisplayUpdateEvent> Updates;
};

ItemTemplate MakeTradeDisplayItemTemplate(uint32 entry)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_TRADE_GOODS;
    tmpl.SubClass = 0;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Stackable = 1;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    return tmpl;
}

class TradeDisplaySyncTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        TradeDisplayPacketCapture::EnsureRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);

        _templateA = MakeTradeDisplayItemTemplate(TEST_TRADE_DISPLAY_ITEM_ENTRY_A);
        _templateB = MakeTradeDisplayItemTemplate(TEST_TRADE_DISPLAY_ITEM_ENTRY_B);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_TRADE_DISPLAY_ITEM_ENTRY_B)
            templates->resize(TEST_TRADE_DISPLAY_ITEM_ENTRY_B + 1);

        (*templates)[TEST_TRADE_DISPLAY_ITEM_ENTRY_A] = &_templateA;
        (*templates)[TEST_TRADE_DISPLAY_ITEM_ENTRY_B] = &_templateB;

        PlayerA = CreateTestPlayer(9521, "TradeDispA");
        PlayerB = CreateTestPlayer(9522, "TradeDispB");
        ConfigurePlayer(PlayerA, "TradeDispA");
        ConfigurePlayer(PlayerB, "TradeDispB");

        SocialA = sSocialMgr->LoadFromDB(nullptr, PlayerA->GetGUID());
        SocialB = sSocialMgr->LoadFromDB(nullptr, PlayerB->GetGUID());
        PlayerA->SetSocialForTest(SocialA);
        PlayerB->SetSocialForTest(SocialB);

        TradeDisplayPacketCapture::Clear();
        TradeDisplayPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        TradeDisplayPacketCapture::Capturing = false;
        TradeDisplayPacketCapture::Clear();
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;

        if (PlayerA && PlayerA->GetTradeData())
            PlayerA->TradeCancel(false);

        if (PlayerA)
        {
            PlayerA->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(PlayerA->GetGUID());
            ObjectAccessor::RemoveObject<Player>(PlayerA);
        }

        if (PlayerB)
        {
            PlayerB->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(PlayerB->GetGUID());
            ObjectAccessor::RemoveObject<Player>(PlayerB);
        }

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_TRADE_DISPLAY_ITEM_ENTRY_A] = nullptr;
        (*templates)[TEST_TRADE_DISPLAY_ITEM_ENTRY_B] = nullptr;
        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    void ConfigurePlayer(TestPlayer* player, std::string const& name)
    {
        player->SetName(name);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->setTeamId(TEAM_ALLIANCE);
        player->SetLevel(20);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(player);
    }

    Item* AddItemToBackpack(TestPlayer* player, uint32 entry, uint32 count)
    {
        ItemPosCountVec dest;
        if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count) != EQUIP_ERR_OK)
            return nullptr;

        return player->StoreNewItem(dest, entry, true);
    }

    void OpenTrade(TestPlayer* initiator, TestPlayer* target)
    {
        WorldPacket initPkt(CMSG_INITIATE_TRADE, 8);
        initPkt << target->GetGUID();
        initiator->GetSession()->HandleInitiateTradeOpcode(initPkt);

        WorldPacket beginPkt(CMSG_BEGIN_TRADE, 0);
        target->GetSession()->HandleBeginTradeOpcode(beginPkt);
        TradeDisplayPacketCapture::Clear();
    }

    void SendSetTradeGold(TestPlayer* player, uint32 copper)
    {
        WorldPacket pkt(CMSG_SET_TRADE_GOLD, 4);
        pkt << copper;
        player->GetSession()->HandleSetTradeGoldOpcode(pkt);
    }

    void SendSetTradeItem(TestPlayer* player, uint8 tradeSlot, Item* item)
    {
        WorldPacket pkt(CMSG_SET_TRADE_ITEM, 3);
        pkt << tradeSlot << item->GetBagSlot() << item->GetSlot();
        player->GetSession()->HandleSetTradeItemOpcode(pkt);
    }

    void SendClearTradeItem(TestPlayer* player, uint8 tradeSlot)
    {
        WorldPacket pkt(CMSG_CLEAR_TRADE_ITEM, 1);
        pkt << tradeSlot;
        player->GetSession()->HandleClearTradeItemOpcode(pkt);
    }

    void SendAcceptTrade(TestPlayer* player, uint32 acceptSeq)
    {
        WorldPacket pkt(CMSG_ACCEPT_TRADE, 4);
        pkt << acceptSeq;
        player->GetSession()->HandleAcceptTradeOpcode(pkt);
    }

    void SendUnacceptTrade(TestPlayer* player)
    {
        WorldPacket pkt(CMSG_UNACCEPT_TRADE, 0);
        player->GetSession()->HandleUnacceptTradeOpcode(pkt);
    }

    TestPlayer* PlayerA = nullptr;
    TestPlayer* PlayerB = nullptr;
    PlayerSocial* SocialA = nullptr;
    PlayerSocial* SocialB = nullptr;

private:
    ItemTemplate _templateA{};
    ItemTemplate _templateB{};
    size_t _oldTemplateSize = 0;
};
}

// Gold and item changes echo the player's own offer back, including unchanged updates.
// cppcheck-suppress syntaxError
TEST_F(TradeDisplaySyncTest, OfferUpdatesEchoOwnStateIncludingNoOps)
{
    PlayerA->SetMoney(50000);
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_DISPLAY_ITEM_ENTRY_A, 1);
    ASSERT_NE(itemA, nullptr);

    OpenTrade(PlayerA, PlayerB);

    SendSetTradeGold(PlayerA, 1000);
    TradeDisplayUpdateEvent const* ownGold = TradeDisplayPacketCapture::LastUpdate(PlayerA->GetSession(), 0);
    TradeDisplayUpdateEvent const* partnerGold = TradeDisplayPacketCapture::LastUpdate(PlayerB->GetSession(), 1);
    ASSERT_NE(ownGold, nullptr);
    ASSERT_NE(partnerGold, nullptr);
    EXPECT_EQ(ownGold->UpdateSeq, 2u);
    EXPECT_EQ(ownGold->AcceptSeq, 2u);
    EXPECT_EQ(ownGold->Money, 1000u);
    EXPECT_EQ(partnerGold->Money, 1000u);

    // Unchanged gold after partner acceptance resets acceptance and updates both sides.
    SendAcceptTrade(PlayerB, PlayerA->GetTradeData()->GetServerStateIndex());
    ASSERT_TRUE(PlayerB->GetTradeData()->IsAccepted());

    TradeDisplayPacketCapture::Clear();
    SendSetTradeGold(PlayerA, 1000);
    EXPECT_FALSE(PlayerA->GetTradeData()->IsAccepted());
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_EQ(TradeDisplayPacketCapture::CountUpdates(PlayerA->GetSession(), 0), 1u);
    EXPECT_EQ(TradeDisplayPacketCapture::CountUpdates(PlayerB->GetSession(), 1), 1u);

    TradeDisplayUpdateEvent const* ownSameGold = TradeDisplayPacketCapture::LastUpdate(PlayerA->GetSession(), 0);
    TradeDisplayUpdateEvent const* partnerSameGold = TradeDisplayPacketCapture::LastUpdate(PlayerB->GetSession(), 1);
    ASSERT_NE(ownSameGold, nullptr);
    ASSERT_NE(partnerSameGold, nullptr);
    EXPECT_EQ(ownSameGold->UpdateSeq, 3u);
    EXPECT_EQ(ownSameGold->AcceptSeq, 3u);
    EXPECT_EQ(ownSameGold->Money, 1000u);
    EXPECT_EQ(partnerSameGold->UpdateSeq, 3u);
    EXPECT_EQ(partnerSameGold->AcceptSeq, 3u);
    EXPECT_EQ(partnerSameGold->Money, 1000u);

    // Accepting now must not complete the trade because the partner's acceptance was cleared.
    SendAcceptTrade(PlayerA, PlayerB->GetTradeData()->GetServerStateIndex());
    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    EXPECT_TRUE(PlayerA->GetTradeData()->IsAccepted());

    TradeDisplayPacketCapture::Clear();
    SendSetTradeItem(PlayerA, 0, itemA);
    TradeDisplayUpdateEvent const* ownItem = TradeDisplayPacketCapture::LastUpdate(PlayerA->GetSession(), 0);
    TradeDisplayUpdateEvent const* partnerItem = TradeDisplayPacketCapture::LastUpdate(PlayerB->GetSession(), 1);
    ASSERT_NE(ownItem, nullptr);
    ASSERT_NE(partnerItem, nullptr);
    EXPECT_FALSE(PlayerA->GetTradeData()->IsAccepted());
    EXPECT_EQ(TradeDisplayPacketCapture::CountUpdates(PlayerA->GetSession(), 0), 1u);
    EXPECT_EQ(TradeDisplayPacketCapture::CountUpdates(PlayerB->GetSession(), 1), 1u);
    EXPECT_EQ(ownItem->UpdateSeq, 4u);
    EXPECT_EQ(ownItem->AcceptSeq, 4u);
    EXPECT_EQ(ownItem->Slot0Entry, TEST_TRADE_DISPLAY_ITEM_ENTRY_A);
    EXPECT_EQ(partnerItem->AcceptSeq, 4u);
    EXPECT_EQ(partnerItem->Slot0Entry, TEST_TRADE_DISPLAY_ITEM_ENTRY_A);

    // Clearing an already empty slot resets partner acceptance and updates both sides once.
    SendAcceptTrade(PlayerB, PlayerA->GetTradeData()->GetServerStateIndex());
    ASSERT_TRUE(PlayerB->GetTradeData()->IsAccepted());

    TradeDisplayPacketCapture::Clear();
    SendClearTradeItem(PlayerA, 1);
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_EQ(TradeDisplayPacketCapture::CountUpdates(PlayerA->GetSession(), 0), 1u);
    EXPECT_EQ(TradeDisplayPacketCapture::CountUpdates(PlayerB->GetSession(), 1), 1u);

    TradeDisplayUpdateEvent const* ownEmptyClear = TradeDisplayPacketCapture::LastUpdate(PlayerA->GetSession(), 0);
    TradeDisplayUpdateEvent const* partnerEmptyClear = TradeDisplayPacketCapture::LastUpdate(PlayerB->GetSession(), 1);
    ASSERT_NE(ownEmptyClear, nullptr);
    ASSERT_NE(partnerEmptyClear, nullptr);
    EXPECT_EQ(ownEmptyClear->UpdateSeq, 5u);
    EXPECT_EQ(ownEmptyClear->AcceptSeq, 5u);
    EXPECT_EQ(partnerEmptyClear->UpdateSeq, 5u);
    EXPECT_EQ(partnerEmptyClear->AcceptSeq, 5u);

    TradeDisplayPacketCapture::Clear();
    SendClearTradeItem(PlayerA, 0);
    EXPECT_EQ(TradeDisplayPacketCapture::CountUpdates(PlayerA->GetSession(), 0), 1u);
    EXPECT_EQ(TradeDisplayPacketCapture::CountUpdates(PlayerB->GetSession(), 1), 1u);
    TradeDisplayUpdateEvent const* ownCleared = TradeDisplayPacketCapture::LastUpdate(PlayerA->GetSession(), 0);
    TradeDisplayUpdateEvent const* partnerCleared = TradeDisplayPacketCapture::LastUpdate(PlayerB->GetSession(), 1);
    ASSERT_NE(ownCleared, nullptr);
    ASSERT_NE(partnerCleared, nullptr);
    EXPECT_EQ(ownCleared->UpdateSeq, 6u);
    EXPECT_EQ(ownCleared->AcceptSeq, 6u);
    EXPECT_EQ(ownCleared->Slot0Entry, 0u);
    EXPECT_EQ(partnerCleared->AcceptSeq, 6u);
    EXPECT_EQ(partnerCleared->Slot0Entry, 0u);
}

// Offer edits reset server-side acceptance on both sides without sending TRADE_STATUS_BACK_TO_TRADE.
// cppcheck-suppress syntaxError
TEST_F(TradeDisplaySyncTest, OfferChangesResetAcceptanceWithoutBackToTrade)
{
    PlayerA->SetMoney(50000);
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_DISPLAY_ITEM_ENTRY_A, 1);
    ASSERT_NE(itemA, nullptr);

    OpenTrade(PlayerA, PlayerB);

    SendSetTradeGold(PlayerA, 100);
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));

    // Partner accepts, then PlayerA edits an item: acceptance clears silently and cannot complete the trade.
    SendAcceptTrade(PlayerB, PlayerA->GetTradeData()->GetServerStateIndex());
    ASSERT_TRUE(PlayerB->GetTradeData()->IsAccepted());

    TradeDisplayPacketCapture::Clear();
    SendSetTradeItem(PlayerA, 0, itemA);
    EXPECT_FALSE(PlayerA->GetTradeData()->IsAccepted());
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));

    SendAcceptTrade(PlayerA, PlayerB->GetTradeData()->GetServerStateIndex());
    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    EXPECT_TRUE(PlayerA->GetTradeData()->IsAccepted());
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_COMPLETE));

    // Applying a trade spell also clears both acceptances silently.
    TradeDisplayPacketCapture::Clear();
    PlayerB->GetTradeData()->SetSpell(7418);
    EXPECT_FALSE(PlayerA->GetTradeData()->IsAccepted());
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
}

// Rejecting an ineligible bound item clears any displaced item from that trade slot on the server.
// cppcheck-suppress syntaxError
TEST_F(TradeDisplaySyncTest, NotOnTaplistClearsDisplacedItemAndResetsAccept)
{
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_DISPLAY_ITEM_ENTRY_A, 1);
    Item* bopItem = AddItemToBackpack(PlayerA, TEST_TRADE_DISPLAY_ITEM_ENTRY_B, 1);
    ASSERT_NE(itemA, nullptr);
    ASSERT_NE(bopItem, nullptr);

    bopItem->SetBinding(true);
    AllowedLooterSet otherLooters;
    bopItem->SetSoulboundTradeable(otherLooters);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerA, 0, itemA);
    ASSERT_EQ(PlayerA->GetTradeData()->GetItem(TradeSlots(0)), itemA);

    SendAcceptTrade(PlayerB, PlayerA->GetTradeData()->GetServerStateIndex());
    ASSERT_TRUE(PlayerB->GetTradeData()->IsAccepted());

    TradeDisplayPacketCapture::Clear();
    SendSetTradeItem(PlayerA, 0, bopItem);

    TradeDisplayStatusEvent const* status =
        TradeDisplayPacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_NOT_ON_TAPLIST);
    ASSERT_NE(status, nullptr);
    EXPECT_EQ(status->Slot, 0u);
    EXPECT_EQ(PlayerA->GetTradeData()->GetItem(TradeSlots(0)), nullptr);
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());

    TradeDisplayUpdateEvent const* partnerUpd = TradeDisplayPacketCapture::LastUpdate(PlayerB->GetSession(), 1);
    TradeDisplayUpdateEvent const* ownUpd = TradeDisplayPacketCapture::LastUpdate(PlayerA->GetSession(), 0);
    ASSERT_NE(partnerUpd, nullptr);
    ASSERT_NE(ownUpd, nullptr);
    EXPECT_EQ(partnerUpd->Slot0Entry, 0u);
    EXPECT_EQ(partnerUpd->AcceptSeq, 3u);
    EXPECT_EQ(ownUpd->Slot0Entry, 0u);
    EXPECT_EQ(ownUpd->UpdateSeq, 3u);

    // Accepting now must not complete the trade or transfer the displaced item.
    SendAcceptTrade(PlayerA, PlayerB->GetTradeData()->GetServerStateIndex());
    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    EXPECT_TRUE(PlayerA->HasItemCount(TEST_TRADE_DISPLAY_ITEM_ENTRY_A, 1));
    EXPECT_FALSE(PlayerB->HasItemCount(TEST_TRADE_DISPLAY_ITEM_ENTRY_A, 1));
}

// Rejecting an ineligible bound item in an empty slot also resets acceptance and updates both sides.
// cppcheck-suppress syntaxError
TEST_F(TradeDisplaySyncTest, NotOnTaplistInEmptySlotResetsAcceptAndUpdatesBoth)
{
    Item* bopItem = AddItemToBackpack(PlayerA, TEST_TRADE_DISPLAY_ITEM_ENTRY_B, 1);
    ASSERT_NE(bopItem, nullptr);

    bopItem->SetBinding(true);
    AllowedLooterSet otherLooters;
    bopItem->SetSoulboundTradeable(otherLooters);

    OpenTrade(PlayerA, PlayerB);
    PlayerA->GetTradeData()->SetSpell(TEST_TRADE_DISPLAY_SPELL);
    SendAcceptTrade(PlayerB, PlayerA->GetTradeData()->GetServerStateIndex());
    ASSERT_TRUE(PlayerB->GetTradeData()->IsAccepted());

    TradeDisplayPacketCapture::Clear();
    SendSetTradeItem(PlayerA, 0, bopItem);

    TradeDisplayStatusEvent const* status =
        TradeDisplayPacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_NOT_ON_TAPLIST);
    ASSERT_NE(status, nullptr);
    EXPECT_EQ(status->Slot, 0u);
    EXPECT_EQ(PlayerA->GetTradeData()->GetItem(TradeSlots(0)), nullptr);
    EXPECT_EQ(PlayerA->GetTradeData()->GetSpell(), TEST_TRADE_DISPLAY_SPELL);
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_EQ(TradeDisplayPacketCapture::CountUpdates(PlayerA->GetSession(), 0), 1u);
    EXPECT_EQ(TradeDisplayPacketCapture::CountUpdates(PlayerB->GetSession(), 1), 1u);

    TradeDisplayUpdateEvent const* partnerUpd = TradeDisplayPacketCapture::LastUpdate(PlayerB->GetSession(), 1);
    TradeDisplayUpdateEvent const* ownUpd = TradeDisplayPacketCapture::LastUpdate(PlayerA->GetSession(), 0);
    ASSERT_NE(partnerUpd, nullptr);
    ASSERT_NE(ownUpd, nullptr);
    EXPECT_EQ(partnerUpd->Slot0Entry, 0u);
    EXPECT_EQ(partnerUpd->UpdateSeq, 2u);
    EXPECT_EQ(partnerUpd->AcceptSeq, 3u);
    EXPECT_EQ(ownUpd->Slot0Entry, 0u);
    EXPECT_EQ(ownUpd->UpdateSeq, 2u);
    EXPECT_EQ(ownUpd->AcceptSeq, 3u);

    // Accepting now must not complete the trade because the partner's acceptance was cleared.
    SendAcceptTrade(PlayerA, PlayerB->GetTradeData()->GetServerStateIndex());
    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    EXPECT_TRUE(PlayerA->GetTradeData()->IsAccepted());
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_COMPLETE));
}

// Unaccept sends TRADE_STATUS_TRADE_REJECTED to the partner and nothing when the sender had not accepted.
// cppcheck-suppress syntaxError
TEST_F(TradeDisplaySyncTest, UnacceptSendsTradeRejectedAndIgnoresWhenNotAccepted)
{
    OpenTrade(PlayerA, PlayerB);
    SendAcceptTrade(PlayerB, 1);
    ASSERT_TRUE(PlayerB->GetTradeData()->IsAccepted());
    ASSERT_FALSE(PlayerA->GetTradeData()->IsAccepted());

    // Unaccepting while not accepted sends nothing and keeps the partner accepted.
    TradeDisplayPacketCapture::Clear();
    SendUnacceptTrade(PlayerA);
    EXPECT_TRUE(TradeDisplayPacketCapture::Statuses.empty());
    EXPECT_TRUE(PlayerB->GetTradeData()->IsAccepted());

    // Unaccepting while accepted sends TRADE_STATUS_TRADE_REJECTED only to the partner.
    TradeDisplayPacketCapture::Clear();
    SendUnacceptTrade(PlayerB);
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_TRUE(TradeDisplayPacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_REJECTED));
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_EQ(TradeDisplayPacketCapture::Statuses.size(), 1u);

    // Other resets of acceptance (such as a stale accept sequence) keep TRADE_STATUS_BACK_TO_TRADE.
    TradeDisplayPacketCapture::Clear();
    SendAcceptTrade(PlayerA, 99);
    EXPECT_TRUE(TradeDisplayPacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradeDisplayPacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_REJECTED));
}
