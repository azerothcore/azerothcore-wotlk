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

#include "Common.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "DatabaseEnv.h"
#include "Field.h"
#include "Item.h"
#include "ItemPackets.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "QueryResult.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "TC9Sidecar.h"
#include "TradeData.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_TRADE_ITEM_ENTRY_A = 900401;
constexpr uint32 TEST_TRADE_ITEM_ENTRY_B = 900402;
constexpr uint32 TEST_TRADE_UNIQUE_ITEM_ENTRY = 900403;
constexpr uint32 TEST_TRADE_LIMITCAT_ITEM_ENTRY = 900404;
constexpr uint32 TEST_TRADE_WRAPPER_ENTRY = 900405;
constexpr uint32 TEST_TRADE_SINGLE_ITEM_ENTRY = 900406;
constexpr uint32 TEST_TRADE_CONJURED_ITEM_ENTRY = 900407;
constexpr uint32 TEST_TRADE_EQUIP_LIMITCAT_ITEM_ENTRY = 900408;
constexpr uint32 TEST_TRADE_LIMITCAT_ID = 9004;
constexpr uint32 TEST_TRADE_EQUIP_LIMITCAT_ID = 9005;

struct EquipErrorEvent
{
    uint8 Code;
    ObjectGuid ItemGuid;
    uint32 ExtraU32;
};

struct TradeStatusEvent
{
    WorldSession* Session;
    uint32 Status;
    uint32 Result;
    uint8 Flag;
    uint32 ItemId;
};

struct TradeUpdateEvent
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

class TradePacketCapture : public ServerScript
{
public:
    TradePacketCapture() : ServerScript("TradePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        if (packet.GetOpcode() == SMSG_TRADE_STATUS)
        {
            WorldPacket copy(packet);
            TradeStatusEvent ev{};
            ev.Session = session;
            copy >> ev.Status;
            if (ev.Status == TRADE_STATUS_CLOSE_WINDOW)
                copy >> ev.Result >> ev.Flag >> ev.ItemId;

            Statuses.push_back(ev);
        }
        else if (packet.GetOpcode() == SMSG_TRADE_STATUS_EXTENDED)
        {
            WorldPacket copy(packet);
            TradeUpdateEvent ev{};
            ev.Session = session;
            copy >> ev.Trader >> ev.TradeId >> ev.UpdateSeq >> ev.AcceptSeq >> ev.Money >> ev.Spell;
            uint8 slot = 0;
            uint32 displayId = 0;
            copy >> slot >> ev.Slot0Entry >> displayId >> ev.Slot0Count;
            Updates.push_back(ev);
        }
        else if (packet.GetOpcode() == SMSG_INVENTORY_CHANGE_FAILURE)
        {
            WorldPacket copy(packet);
            EquipErrorEvent ev{};
            copy >> ev.Code;
            if (ev.Code != EQUIP_ERR_OK)
            {
                ObjectGuid otherItem;
                uint8 bagSubClass = 0;
                copy >> ev.ItemGuid >> otherItem >> bagSubClass;
                if (copy.rpos() + sizeof(uint32) <= copy.size())
                    copy >> ev.ExtraU32;
            }

            EquipErrors.push_back(ev);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TradePacketCapture();
    }

    static void Clear()
    {
        Statuses.clear();
        Updates.clear();
        EquipErrors.clear();
    }

    static bool HasStatus(WorldSession const* session, uint32 status)
    {
        for (auto const& ev : Statuses)
            if (ev.Session == session && ev.Status == status)
                return true;

        return false;
    }

    static uint32 CountStatus(WorldSession const* session, uint32 status)
    {
        uint32 count = 0;
        for (auto const& ev : Statuses)
            if (ev.Session == session && ev.Status == status)
                ++count;

        return count;
    }

    static TradeStatusEvent const* LastStatus(WorldSession const* session, uint32 status)
    {
        for (auto it = Statuses.rbegin(); it != Statuses.rend(); ++it)
            if (it->Session == session && it->Status == status)
                return &(*it);

        return nullptr;
    }

    static TradeUpdateEvent const* LastUpdate(WorldSession const* session, uint8 trader)
    {
        for (auto it = Updates.rbegin(); it != Updates.rend(); ++it)
            if (it->Session == session && it->Trader == trader)
                return &(*it);

        return nullptr;
    }

    inline static TradePacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<TradeStatusEvent> Statuses;
    inline static std::vector<TradeUpdateEvent> Updates;
    inline static std::vector<EquipErrorEvent> EquipErrors;
};

class GiftField : public ::Field
{
public:
    GiftField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetByteValue(static_cast<char const*>(data), length);
    }
};

class GiftRowResultSet : public PreparedResultSet
{
public:
    GiftRowResultSet(uint32 entry, uint32 flags)
        : PreparedResultSet(nullptr, nullptr, 0, 0), _entry(entry), _flags(flags)
    {
        m_fieldCount = 2;
        m_rowCount = 1;
        m_fieldMetadata.resize(m_fieldCount);
        m_fieldMetadata[0].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[1].Type = DatabaseFieldTypes::Int32;
        m_rows.resize(m_fieldCount);
        m_rows[0] = GiftField(&_entry, sizeof(_entry), &m_fieldMetadata[0]);
        m_rows[1] = GiftField(&_flags, sizeof(_flags), &m_fieldMetadata[1]);
    }

private:
    uint32 _entry;
    uint32 _flags;
};

struct QueuedTransaction
{
    std::vector<uint32> Statements;
    uint16 RealmContext = 0;
    uint64 MoneyOwnerGuid = 0;
    std::vector<uint32> InventoryDeletes;
    std::vector<uint32> InstanceDeletes;
};

QueuedTransaction ExtractTransaction(TransactionBase const* trans)
{
    QueuedTransaction result;
    for (SQLElementData const& elem : trans->GetQueriesForTest())
    {
        if (elem.type != SQL_ELEMENT_PREPARED)
            continue;

        PreparedStatementBase* stmt = std::get<PreparedStatementBase*>(elem.element);
        if (!stmt)
            continue;

        result.Statements.push_back(stmt->GetIndex());
        if (stmt->GetIndex() == CHAR_NO_OP_PROVIDE_REALM_CONTEXT)
            result.RealmContext = std::get<uint16>(stmt->GetParameters()[0].data);
        else if (stmt->GetIndex() == CHAR_UDP_CHAR_MONEY)
            result.MoneyOwnerGuid = std::get<uint64>(stmt->GetParameters()[1].data);
        else if (stmt->GetIndex() == CHAR_DEL_CHAR_INVENTORY_BY_ITEM)
            result.InventoryDeletes.push_back(std::get<uint32>(stmt->GetParameters()[0].data));
        else if (stmt->GetIndex() == CHAR_DEL_ITEM_INSTANCE)
            result.InstanceDeletes.push_back(std::get<uint32>(stmt->GetParameters()[0].data));
    }

    return result;
}

// Each queued character DB transaction; other queued operations are dropped.
std::vector<QueuedTransaction> DrainQueuedTransactions()
{
    std::vector<QueuedTransaction> transactions;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        if (auto* txTask = dynamic_cast<TransactionTask*>(op))
            transactions.push_back(ExtractTransaction(txTask->GetTransactionForTest()));

        delete op;
    }

    return transactions;
}

bool HasStatement(std::vector<uint32> const& statements, CharacterDatabaseStatements index)
{
    return std::find(statements.begin(), statements.end(), uint32(index)) != statements.end();
}

ItemTemplate MakeTradeItemTemplate(uint32 entry, int32 stackable)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_TRADE_GOODS;
    tmpl.SubClass = 0;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Stackable = stackable;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    return tmpl;
}

class TradeAcceptChecksTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        TradePacketCapture::EnsureRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);

        _templateA = MakeTradeItemTemplate(TEST_TRADE_ITEM_ENTRY_A, 20);
        _templateB = MakeTradeItemTemplate(TEST_TRADE_ITEM_ENTRY_B, 20);
        _templateUnique = MakeTradeItemTemplate(TEST_TRADE_UNIQUE_ITEM_ENTRY, 1);
        _templateUnique.MaxCount = 1;
        _templateLimitCat = MakeTradeItemTemplate(TEST_TRADE_LIMITCAT_ITEM_ENTRY, 1);
        _templateLimitCat.ItemLimitCategory = TEST_TRADE_LIMITCAT_ID;
        _templateWrapper = MakeTradeItemTemplate(TEST_TRADE_WRAPPER_ENTRY, 20);
        _templateWrapper.Flags = ITEM_FLAG_IS_WRAPPER;
        _templateSingle = MakeTradeItemTemplate(TEST_TRADE_SINGLE_ITEM_ENTRY, 1);
        _templateConjured = MakeTradeItemTemplate(TEST_TRADE_CONJURED_ITEM_ENTRY, 1);
        _templateConjured.Flags = ITEM_FLAG_CONJURED;
        _templateEquipLimitCat = MakeTradeItemTemplate(TEST_TRADE_EQUIP_LIMITCAT_ITEM_ENTRY, 1);
        _templateEquipLimitCat.ItemLimitCategory = TEST_TRADE_EQUIP_LIMITCAT_ID;

        EnsureTradeLimitCategoryEntry();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_TRADE_EQUIP_LIMITCAT_ITEM_ENTRY)
            templates->resize(TEST_TRADE_EQUIP_LIMITCAT_ITEM_ENTRY + 1);

        (*templates)[TEST_TRADE_ITEM_ENTRY_A] = &_templateA;
        (*templates)[TEST_TRADE_ITEM_ENTRY_B] = &_templateB;
        (*templates)[TEST_TRADE_UNIQUE_ITEM_ENTRY] = &_templateUnique;
        (*templates)[TEST_TRADE_LIMITCAT_ITEM_ENTRY] = &_templateLimitCat;
        (*templates)[TEST_TRADE_WRAPPER_ENTRY] = &_templateWrapper;
        (*templates)[TEST_TRADE_SINGLE_ITEM_ENTRY] = &_templateSingle;
        (*templates)[TEST_TRADE_CONJURED_ITEM_ENTRY] = &_templateConjured;
        (*templates)[TEST_TRADE_EQUIP_LIMITCAT_ITEM_ENTRY] = &_templateEquipLimitCat;

        PlayerA = CreateTestPlayer(9501, "TradePlayerA");
        PlayerB = CreateTestPlayer(9502, "TradePlayerB");
        ConfigurePlayer(PlayerA, "TradePlayerA");
        ConfigurePlayer(PlayerB, "TradePlayerB");

        SocialA = sSocialMgr->LoadFromDB(nullptr, PlayerA->GetGUID());
        SocialB = sSocialMgr->LoadFromDB(nullptr, PlayerB->GetGUID());
        PlayerA->SetSocialForTest(SocialA);
        PlayerB->SetSocialForTest(SocialB);

        TradePacketCapture::Clear();
        TradePacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        TradePacketCapture::Capturing = false;
        TradePacketCapture::Clear();
        sToCloud9Sidecar->SetCrossrealmForTest(false);
        DrainQueuedTransactions();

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
        (*templates)[TEST_TRADE_ITEM_ENTRY_A] = nullptr;
        (*templates)[TEST_TRADE_ITEM_ENTRY_B] = nullptr;
        (*templates)[TEST_TRADE_UNIQUE_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_TRADE_LIMITCAT_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_TRADE_WRAPPER_ENTRY] = nullptr;
        (*templates)[TEST_TRADE_SINGLE_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_TRADE_CONJURED_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_TRADE_EQUIP_LIMITCAT_ITEM_ENTRY] = nullptr;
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

    void MoveToRealm(TestPlayer* player, uint16 realmId)
    {
        ObjectAccessor::RemoveObject<Player>(player);
        player->SetGuidForTest(ObjectGuid((uint64(realmId) << 32) | player->GetGUID().GetCounter()));
        ObjectAccessor::AddObject<Player>(player);
    }

    void SendInitiateTrade(TestPlayer* from, TestPlayer* to)
    {
        WorldPacket pkt(CMSG_INITIATE_TRADE, 8);
        pkt << to->GetGUID();
        from->GetSession()->HandleInitiateTradeOpcode(pkt);
    }

    void SendBeginTrade(TestPlayer* player)
    {
        WorldPacket pkt(CMSG_BEGIN_TRADE, 0);
        player->GetSession()->HandleBeginTradeOpcode(pkt);
    }

    void SendSetTradeItem(TestPlayer* player, uint8 tradeSlot, Item* item)
    {
        WorldPacket pkt(CMSG_SET_TRADE_ITEM, 3);
        pkt << tradeSlot << item->GetBagSlot() << item->GetSlot();
        player->GetSession()->HandleSetTradeItemOpcode(pkt);
    }

    void SendSetTradeGold(TestPlayer* player, uint32 copper)
    {
        WorldPacket pkt(CMSG_SET_TRADE_GOLD, 4);
        pkt << copper;
        player->GetSession()->HandleSetTradeGoldOpcode(pkt);
    }

    void SendAcceptTrade(TestPlayer* player, uint32 acceptSeq)
    {
        WorldPacket pkt(CMSG_ACCEPT_TRADE, 4);
        pkt << acceptSeq;
        player->GetSession()->HandleAcceptTradeOpcode(pkt);
    }

    void SendCancelTrade(TestPlayer* player)
    {
        WorldPacket pkt(CMSG_CANCEL_TRADE, 0);
        player->GetSession()->HandleCancelTradeOpcode(pkt);
    }

    void OpenTrade(TestPlayer* initiator, TestPlayer* target)
    {
        SendInitiateTrade(initiator, target);
        SendBeginTrade(target);
        TradePacketCapture::Clear();
    }

    Item* AddWrappedGift(TestPlayer* player)
    {
        Item* gift = AddItemToBackpack(player, TEST_TRADE_SINGLE_ITEM_ENTRY, 1);
        if (!gift)
            return nullptr;

        gift->SetEntry(TEST_TRADE_WRAPPER_ENTRY);
        gift->SetFlag(ITEM_FIELD_FLAGS, ITEM_FIELD_FLAG_WRAPPED);
        return gift;
    }

    void SendWrapItem(TestPlayer* player, Item* paper, Item* target)
    {
        WorldPacket pkt(CMSG_WRAP_ITEM, 4);
        pkt << paper->GetBagSlot() << paper->GetSlot() << target->GetBagSlot() << target->GetSlot();
        WorldPackets::Item::WrapItem wrap(std::move(pkt));
        wrap.Read();
        player->GetSession()->HandleWrapItemOpcode(wrap);
    }

    void OpenWrappedItem(TestPlayer* player, Item* wrapped, uint32 origEntry, uint32 origFlags)
    {
        PreparedQueryResult result = std::make_shared<GiftRowResultSet>(origEntry, origFlags);
        player->GetSession()->HandleOpenWrappedItemCallback(
            wrapped->GetBagSlot(), wrapped->GetSlot(), wrapped->GetGUID().GetCounter(), result);
    }

    TestPlayer* PlayerA = nullptr;
    TestPlayer* PlayerB = nullptr;
    PlayerSocial* SocialA = nullptr;
    PlayerSocial* SocialB = nullptr;

private:
    static void EnsureTradeLimitCategoryEntry()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;
        auto addCategory = [](uint32 id, uint32 mode)
        {
            auto* entry = new ItemLimitCategoryEntry();
            std::memset(entry, 0, sizeof(ItemLimitCategoryEntry));
            entry->ID = id;
            entry->maxCount = 1;
            entry->mode = mode;
            sItemLimitCategoryStore.SetEntry(id, entry);
        };
        addCategory(TEST_TRADE_LIMITCAT_ID, ITEM_LIMIT_CATEGORY_MODE_HAVE);
        addCategory(TEST_TRADE_EQUIP_LIMITCAT_ID, ITEM_LIMIT_CATEGORY_MODE_EQUIP);
    }

    ItemTemplate _templateA{};
    ItemTemplate _templateB{};
    ItemTemplate _templateUnique{};
    ItemTemplate _templateLimitCat{};
    ItemTemplate _templateWrapper{};
    ItemTemplate _templateSingle{};
    ItemTemplate _templateConjured{};
    ItemTemplate _templateEquipLimitCat{};
    size_t _oldTemplateSize = 0;
};
}

// A bank item can be offered in a trade only while a banker is in range.
// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, BankItemOfferNeedsBanker)
{
    Item* item = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_A, 1);
    ASSERT_NE(item, nullptr);
    PlayerA->SwapItem(item->GetPos(), uint16((INVENTORY_SLOT_BAG_0 << 8) | BANK_SLOT_ITEM_START));
    ASSERT_EQ(PlayerA->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), item);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerA, 0, item);

    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerA->GetTradeData()->GetItem(TradeSlots(0)), nullptr);
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_CANCELED));

    TestCreature* banker = CreateTestCreature(9511, 904211, TEST_FACTION_HOSTILE_TO_MONSTERS);
    banker->ReplaceAllNpcFlags(UNIT_NPC_FLAG_BANKER);
    banker->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
    GetTestMap()->GetObjectsStore().Insert<Creature>(banker->GetGUID(), banker);
    PlayerA->GetSession()->SendShowBank(banker->GetGUID());

    SendSetTradeItem(PlayerA, 0, item);

    EXPECT_EQ(PlayerA->GetTradeData()->GetItem(TradeSlots(0)), item);
    GetTestMap()->GetObjectsStore().Remove<Creature>(banker->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, AcceptSequenceTracksChangesAndRejectsStaleAccept)
{
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_A, 1);
    ASSERT_NE(itemA, nullptr);
    PlayerA->SetMoney(10000);

    OpenTrade(PlayerA, PlayerB);

    // Initial empty offer has accept sequence 1; the old hardcoded constant 7 must be rejected.
    SendAcceptTrade(PlayerB, TRADE_SLOT_COUNT);
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_ACCEPT));

    TradePacketCapture::Clear();
    SendSetTradeItem(PlayerA, 0, itemA);

    TradeUpdateEvent const* upd1 = TradePacketCapture::LastUpdate(PlayerB->GetSession(), 1);
    ASSERT_NE(upd1, nullptr);
    EXPECT_EQ(upd1->AcceptSeq, 2u);

    TradePacketCapture::Clear();
    SendSetTradeGold(PlayerA, 500);

    TradeUpdateEvent const* upd2 = TradePacketCapture::LastUpdate(PlayerB->GetSession(), 1);
    ASSERT_NE(upd2, nullptr);
    EXPECT_EQ(upd2->AcceptSeq, 3u);

    // Stale accept carrying the previous sequence (2) must be rejected.
    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerB, 2);
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_ACCEPT));

    // Current sequence (3) is accepted.
    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerB, 3);
    EXPECT_TRUE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_ACCEPT));
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, StaleAcceptDoesNotCompleteWhenPartnerAlreadyAccepted)
{
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_A, 1);
    Item* itemB = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_B, 1);
    ASSERT_NE(itemA, nullptr);
    ASSERT_NE(itemB, nullptr);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerA, 0, itemA);
    SendSetTradeItem(PlayerA, 0, itemB);

    // Partner A accepts B's unchanged empty offer (acceptSeq 1).
    SendAcceptTrade(PlayerA, 1);
    ASSERT_TRUE(PlayerA->GetTradeData()->IsAccepted());

    // B's in-flight accept for itemA's sequence (2) arrives after A swapped to itemB (sequence 3).
    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerB, 2);

    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    ASSERT_NE(PlayerB->GetTradeData(), nullptr);
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_COMPLETE));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_TRADE_COMPLETE));
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, OfferShrinkResetsAcceptanceAndResendsUpdatedCount)
{
    Item* stackB = AddItemToBackpack(PlayerB, TEST_TRADE_ITEM_ENTRY_A, 20);
    ASSERT_NE(stackB, nullptr);
    PlayerA->SetMoney(100000);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerB, 0, stackB);
    SendSetTradeGold(PlayerA, 100000);

    TradeUpdateEvent const* initialUpd = TradePacketCapture::LastUpdate(PlayerA->GetSession(), 1);
    ASSERT_NE(initialUpd, nullptr);
    EXPECT_EQ(initialUpd->Slot0Entry, TEST_TRADE_ITEM_ENTRY_A);
    EXPECT_EQ(initialUpd->Slot0Count, 20u);
    EXPECT_EQ(initialUpd->AcceptSeq, 2u);

    // Buyer A accepts the 20-stack offer.
    SendAcceptTrade(PlayerA, initialUpd->AcceptSeq);
    ASSERT_TRUE(PlayerA->GetTradeData()->IsAccepted());

    // Seller B's stack shrinks out of band (e.g. consumed or partially destroyed) to 5.
    uint32 removeCount = 15;
    PlayerB->DestroyItemCount(stackB, removeCount, true);
    ASSERT_EQ(stackB->GetCount(), 5u);

    // Seller B now accepts with A's current sequence (2): must detect mismatch, reset both accepts, and resend 5.
    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerB, 2);

    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    ASSERT_NE(PlayerB->GetTradeData(), nullptr);
    EXPECT_FALSE(PlayerA->GetTradeData()->IsAccepted());
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_COMPLETE));

    TradeUpdateEvent const* refreshedUpd = TradePacketCapture::LastUpdate(PlayerA->GetSession(), 1);
    ASSERT_NE(refreshedUpd, nullptr);
    EXPECT_EQ(refreshedUpd->Slot0Entry, TEST_TRADE_ITEM_ENTRY_A);
    EXPECT_EQ(refreshedUpd->Slot0Count, 5u);
    EXPECT_EQ(refreshedUpd->AcceptSeq, 3u);

    // Buyer A re-accepting with the refreshed sequence succeeds.
    uint32 refreshedSeq = refreshedUpd->AcceptSeq;
    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, refreshedSeq);
    EXPECT_TRUE(PlayerA->GetTradeData()->IsAccepted());
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, OfferVanishResetsAcceptanceAndClearsSlot)
{
    Item* stackB = AddItemToBackpack(PlayerB, TEST_TRADE_ITEM_ENTRY_A, 5);
    ASSERT_NE(stackB, nullptr);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerB, 0, stackB);

    // Seller B's offered item is completely removed before A accepts.
    PlayerB->DestroyItem(stackB->GetBagSlot(), stackB->GetSlot(), true);

    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, 2);

    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    ASSERT_NE(PlayerB->GetTradeData(), nullptr);
    EXPECT_FALSE(PlayerA->GetTradeData()->IsAccepted());
    EXPECT_FALSE(PlayerB->GetTradeData()->IsAccepted());
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));

    TradeUpdateEvent const* refreshedForA = TradePacketCapture::LastUpdate(PlayerA->GetSession(), 1);
    ASSERT_NE(refreshedForA, nullptr);
    EXPECT_EQ(refreshedForA->Slot0Entry, 0u);
    EXPECT_EQ(refreshedForA->Slot0Count, 0u);
    EXPECT_EQ(refreshedForA->AcceptSeq, 3u);

    TradeUpdateEvent const* refreshedForB = TradePacketCapture::LastUpdate(PlayerB->GetSession(), 0);
    ASSERT_NE(refreshedForB, nullptr);
    EXPECT_EQ(refreshedForB->Slot0Entry, 0u);
    EXPECT_EQ(refreshedForB->Slot0Count, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, InitiateTradeRefusedWhenTargetIgnoresInitiator)
{
    SocialB->SetSocialEntryForTest(PlayerA->GetGUID(), SOCIAL_FLAG_IGNORED, "");

    SendInitiateTrade(PlayerA, PlayerB);

    EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerB->GetTradeData(), nullptr);
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_IGNORE_YOU));
    EXPECT_EQ(TradePacketCapture::CountStatus(PlayerB->GetSession(), TRADE_STATUS_BEGIN_TRADE), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, BeginTradeIgnoredFromInitiatorAndWhenWindowAlreadyOpen)
{
    SendInitiateTrade(PlayerA, PlayerB);
    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    ASSERT_NE(PlayerB->GetTradeData(), nullptr);
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BEGIN_TRADE));

    // Initiator A sending CMSG_BEGIN_TRADE must not open the window.
    TradePacketCapture::Clear();
    SendBeginTrade(PlayerA);
    EXPECT_EQ(TradePacketCapture::CountStatus(PlayerA->GetSession(), TRADE_STATUS_OPEN_WINDOW), 0u);
    EXPECT_EQ(TradePacketCapture::CountStatus(PlayerB->GetSession(), TRADE_STATUS_OPEN_WINDOW), 0u);

    // Target B sending CMSG_BEGIN_TRADE opens the window once for both sides.
    TradePacketCapture::Clear();
    SendBeginTrade(PlayerB);
    EXPECT_EQ(TradePacketCapture::CountStatus(PlayerA->GetSession(), TRADE_STATUS_OPEN_WINDOW), 1u);
    EXPECT_EQ(TradePacketCapture::CountStatus(PlayerB->GetSession(), TRADE_STATUS_OPEN_WINDOW), 1u);

    // A second CMSG_BEGIN_TRADE from either side once open must be ignored.
    TradePacketCapture::Clear();
    SendBeginTrade(PlayerB);
    SendBeginTrade(PlayerA);
    EXPECT_EQ(TradePacketCapture::CountStatus(PlayerA->GetSession(), TRADE_STATUS_OPEN_WINDOW), 0u);
    EXPECT_EQ(TradePacketCapture::CountStatus(PlayerB->GetSession(), TRADE_STATUS_OPEN_WINDOW), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, TradeOfferAndAcceptIgnoredBeforeWindowOpens)
{
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_A, 1);
    ASSERT_NE(itemA, nullptr);
    PlayerA->SetMoney(10000);

    SendInitiateTrade(PlayerA, PlayerB);
    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    ASSERT_NE(PlayerB->GetTradeData(), nullptr);
    TradePacketCapture::Clear();

    // Offer mutations and accept/unaccept before target opens the window must be ignored.
    SendSetTradeItem(PlayerA, 0, itemA);
    SendSetTradeGold(PlayerA, 500);
    WorldPacket clearPkt(CMSG_CLEAR_TRADE_ITEM, 1);
    clearPkt << uint8(0);
    PlayerA->GetSession()->HandleClearTradeItemOpcode(clearPkt);
    SendAcceptTrade(PlayerA, 1);
    WorldPacket unacceptPkt(CMSG_UNACCEPT_TRADE, 0);
    PlayerA->GetSession()->HandleUnacceptTradeOpcode(unacceptPkt);

    EXPECT_EQ(PlayerA->GetTradeData()->GetClientStateIndex(), 1u);
    EXPECT_EQ(PlayerA->GetTradeData()->GetServerStateIndex(), 1u);
    EXPECT_EQ(PlayerA->GetTradeData()->GetMoney(), 0u);
    EXPECT_EQ(PlayerA->GetTradeData()->GetItem(TradeSlots(0)), nullptr);
    EXPECT_FALSE(PlayerA->GetTradeData()->IsAccepted());
    EXPECT_TRUE(TradePacketCapture::Statuses.empty());
    EXPECT_TRUE(TradePacketCapture::Updates.empty());

    // Once target opens the window, sequences start cleanly at 1.
    SendBeginTrade(PlayerB);
    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, 1);
    EXPECT_TRUE(PlayerA->GetTradeData()->IsAccepted());
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, NonTradedItemVanishClearsPartnerEnchantSpell)
{
    Item* itemB = AddItemToBackpack(PlayerB, TEST_TRADE_ITEM_ENTRY_A, 1);
    ASSERT_NE(itemB, nullptr);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerB, TRADE_SLOT_NONTRADED, itemB);
    PlayerA->GetTradeData()->SetSpell(7418);
    ASSERT_EQ(PlayerA->GetTradeData()->GetSpell(), 7418u);

    // Non-traded item disappears out of band.
    PlayerB->DestroyItem(itemB->GetBagSlot(), itemB->GetSlot(), true);

    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, 2);

    EXPECT_EQ(PlayerA->GetTradeData()->GetSpell(), 0u);
    EXPECT_EQ(PlayerB->GetTradeData()->GetItem(TRADE_SLOT_NONTRADED), nullptr);

    TradeUpdateEvent const* partnerSpellUpdate = TradePacketCapture::LastUpdate(PlayerB->GetSession(), 1);
    ASSERT_NE(partnerSpellUpdate, nullptr);
    EXPECT_EQ(partnerSpellUpdate->Spell, 0u);
    EXPECT_EQ(partnerSpellUpdate->AcceptSeq, 3u);

    TradeUpdateEvent const* ownSpellUpdate = TradePacketCapture::LastUpdate(PlayerA->GetSession(), 0);
    ASSERT_NE(ownSpellUpdate, nullptr);
    EXPECT_EQ(ownSpellUpdate->Spell, 0u);

    // Out-of-bounds slot passed to RecordSentSlot must be ignored safely.
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_B, 1);
    ASSERT_NE(itemA, nullptr);
    PlayerB->GetTradeData()->RecordSentSlot(TRADE_SLOT_INVALID, itemA);
    PlayerB->GetTradeData()->RecordSentSlot(TRADE_SLOT_COUNT, itemA);
    EXPECT_FALSE(PlayerB->GetTradeData()->HasSentOfferChanged());
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, CloseWindowFlagForUniqueItemFailure)
{
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_UNIQUE_ITEM_ENTRY, 1);
    Item* itemB = AddItemToBackpack(PlayerB, TEST_TRADE_UNIQUE_ITEM_ENTRY, 1);
    ASSERT_NE(itemA, nullptr);
    ASSERT_NE(itemB, nullptr);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerA, 0, itemA);

    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, 1);
    SendAcceptTrade(PlayerB, 2);

    // PlayerB already holds the unique item: client expects flag 0 on PlayerB ("You...") and 1 on PlayerA
    // ("Your trade partner...").
    TradeStatusEvent const* statusB = TradePacketCapture::LastStatus(PlayerB->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    TradeStatusEvent const* statusA = TradePacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    ASSERT_NE(statusB, nullptr);
    ASSERT_NE(statusA, nullptr);
    EXPECT_EQ(statusB->Result, uint32(EQUIP_ERR_CANT_CARRY_MORE_OF_THIS));
    EXPECT_EQ(statusB->Flag, 0u);
    EXPECT_EQ(statusA->Result, uint32(EQUIP_ERR_CANT_CARRY_MORE_OF_THIS));
    EXPECT_EQ(statusA->Flag, 1u);
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, CloseWindowFlagForLimitCategoryFailure)
{
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_LIMITCAT_ITEM_ENTRY, 1);
    Item* itemB = AddItemToBackpack(PlayerB, TEST_TRADE_LIMITCAT_ITEM_ENTRY, 1);
    ASSERT_NE(itemA, nullptr);
    ASSERT_NE(itemB, nullptr);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerA, 0, itemA);

    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerB, 2);
    SendAcceptTrade(PlayerA, 1);

    // PlayerB hits the carry limit category (hisCanCompleteInfo branch): flag 0 to PlayerB, 1 to PlayerA,
    // itemId preserved.
    TradeStatusEvent const* statusB = TradePacketCapture::LastStatus(PlayerB->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    TradeStatusEvent const* statusA = TradePacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    ASSERT_NE(statusB, nullptr);
    ASSERT_NE(statusA, nullptr);
    EXPECT_EQ(statusB->Result, uint32(EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_COUNT_EXCEEDED));
    EXPECT_EQ(statusB->Flag, 0u);
    EXPECT_EQ(statusB->ItemId, TEST_TRADE_LIMITCAT_ITEM_ENTRY);
    EXPECT_EQ(statusA->Result, uint32(EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_COUNT_EXCEEDED));
    EXPECT_EQ(statusA->Flag, 1u);
    EXPECT_EQ(statusA->ItemId, TEST_TRADE_LIMITCAT_ITEM_ENTRY);
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, CloseWindowFlagForBagFullPreserved)
{
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_A, 1);
    ASSERT_NE(itemA, nullptr);

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        ASSERT_NE(AddItemToBackpack(PlayerB, TEST_TRADE_ITEM_ENTRY_B, 20), nullptr);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerA, 0, itemA);

    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, 1);
    SendAcceptTrade(PlayerB, 2);

    // For EQUIP_ERR_BAG_FULL, client expects flag 1 on the failing player (PlayerB) and 0 on the partner (PlayerA).
    TradeStatusEvent const* statusB = TradePacketCapture::LastStatus(PlayerB->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    TradeStatusEvent const* statusA = TradePacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    ASSERT_NE(statusB, nullptr);
    ASSERT_NE(statusA, nullptr);
    EXPECT_EQ(statusB->Result, uint32(EQUIP_ERR_BAG_FULL));
    EXPECT_EQ(statusB->Flag, 1u);
    EXPECT_EQ(statusA->Result, uint32(EQUIP_ERR_BAG_FULL));
    EXPECT_EQ(statusA->Flag, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, CrossrealmTradeSavesEachRealmInOneTransaction)
{
    MoveToRealm(PlayerA, 1);
    MoveToRealm(PlayerB, 2);
    sToCloud9Sidecar->SetCrossrealmForTest(true);

    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_A, 1);
    Item* itemB = AddItemToBackpack(PlayerB, TEST_TRADE_ITEM_ENTRY_B, 1);
    ASSERT_NE(itemA, nullptr);
    ASSERT_NE(itemB, nullptr);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerA, 0, itemA);
    SendSetTradeItem(PlayerB, 0, itemB);
    DrainQueuedTransactions();

    // The traded originals are deleted by the trade; keep their guids.
    std::map<uint16, uint32> givenItemByRealm;
    givenItemByRealm[1] = itemA->GetGUID().GetCounter();
    givenItemByRealm[2] = itemB->GetGUID().GetCounter();

    SendAcceptTrade(PlayerA, 2);
    SendAcceptTrade(PlayerB, 2);

    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_COMPLETE));
    EXPECT_TRUE(PlayerA->HasItemCount(TEST_TRADE_ITEM_ENTRY_B, 1));
    EXPECT_TRUE(PlayerB->HasItemCount(TEST_TRADE_ITEM_ENTRY_A, 1));

    // Each realm's database gets one transaction: the given item's rows go away together
    // with the save of the item that player received and of their money.
    std::vector<QueuedTransaction> transactions = DrainQueuedTransactions();
    ASSERT_EQ(transactions.size(), 2u);
    std::set<uint16> realms = { transactions[0].RealmContext, transactions[1].RealmContext };
    EXPECT_EQ(realms, (std::set<uint16>{ 1, 2 }));
    for (QueuedTransaction const& trans : transactions)
    {
        std::vector<uint32> const& statements = trans.Statements;
        ASSERT_FALSE(statements.empty());
        EXPECT_EQ(statements.front(), uint32(CHAR_NO_OP_PROVIDE_REALM_CONTEXT));
        // The money saved in a realm's transaction belongs to that realm's player.
        EXPECT_EQ(ObjectGuid(trans.MoneyOwnerGuid).GetRealmID(), trans.RealmContext);
        // And the rows it deletes are those of the item that realm's player gave.
        std::vector<uint32> givenItem = { givenItemByRealm[trans.RealmContext] };
        EXPECT_EQ(trans.InventoryDeletes, givenItem);
        EXPECT_EQ(trans.InstanceDeletes, givenItem);
        EXPECT_TRUE(HasStatement(statements, CHAR_DEL_CHAR_INVENTORY_BY_ITEM));
        EXPECT_TRUE(HasStatement(statements, CHAR_DEL_ITEM_INSTANCE));
        EXPECT_TRUE(HasStatement(statements, CHAR_REP_INVENTORY_ITEM));
        EXPECT_TRUE(HasStatement(statements, CHAR_REP_ITEM_INSTANCE));
        EXPECT_TRUE(HasStatement(statements, CHAR_UDP_CHAR_MONEY));
    }
}

// The gift creator is the player who wrapped the item, a trade does not change it.
// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, TradeKeepsGiftCreator)
{
    ObjectGuid const giver = ObjectGuid::Create<HighGuid::Player>(9503);
    Item* gift = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_A, 1);
    Item* plain = AddItemToBackpack(PlayerB, TEST_TRADE_ITEM_ENTRY_B, 1);
    ASSERT_NE(gift, nullptr);
    ASSERT_NE(plain, nullptr);
    gift->SetGuidValue(ITEM_FIELD_GIFTCREATOR, giver);
    gift->SetFlag(ITEM_FIELD_FLAGS, ITEM_FIELD_FLAG_WRAPPED);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerA, 0, gift);
    SendSetTradeItem(PlayerB, 0, plain);
    SendAcceptTrade(PlayerA, 2);
    SendAcceptTrade(PlayerB, 2);

    ASSERT_EQ(gift->GetOwnerGUID(), PlayerB->GetGUID());
    ASSERT_EQ(plain->GetOwnerGUID(), PlayerA->GetGUID());
    EXPECT_EQ(gift->GetGuidValue(ITEM_FIELD_GIFTCREATOR), giver);
    EXPECT_EQ(plain->GetGuidValue(ITEM_FIELD_GIFTCREATOR), ObjectGuid::Empty);
}

// Items from older trades still have a gift creator in the database, but only the flag says that an item is wrapped.
// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, ItemWithGiftCreatorButNotWrappedCanBeWrapped)
{
    Item* item = AddItemToBackpack(PlayerA, TEST_TRADE_SINGLE_ITEM_ENTRY, 1);
    Item* paper = AddItemToBackpack(PlayerA, TEST_TRADE_WRAPPER_ENTRY, 2);
    ASSERT_NE(item, nullptr);
    ASSERT_NE(paper, nullptr);
    item->SetGuidValue(ITEM_FIELD_GIFTCREATOR, PlayerB->GetGUID());

    WorldPacket pkt(CMSG_WRAP_ITEM, 4);
    pkt << paper->GetBagSlot() << paper->GetSlot() << item->GetBagSlot() << item->GetSlot();
    WorldPackets::Item::WrapItem wrap(std::move(pkt));
    wrap.Read();
    PlayerA->GetSession()->HandleWrapItemOpcode(wrap);

    EXPECT_TRUE(item->IsWrapped());
    EXPECT_EQ(item->GetGuidValue(ITEM_FIELD_GIFTCREATOR), PlayerA->GetGUID());
}

// When an accepted trade fails due to full bags (accepting side or partner side), both players'
// trade state is cleared immediately so the clients' follow-up CMSG_CANCEL_TRADE sends nothing.
// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, FullBagsCloseWindowClearsTradeInBothDirections)
{
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_A, 1);
    ASSERT_NE(itemA, nullptr);

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        ASSERT_NE(AddItemToBackpack(PlayerB, TEST_TRADE_ITEM_ENTRY_B, 20), nullptr);

    // Direction 1: accepting player (PlayerB) has full bags (myCanCompleteInfo branch).
    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerA, 0, itemA);

    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, 1);
    SendAcceptTrade(PlayerB, 2);

    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_CLOSE_WINDOW));
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_CLOSE_WINDOW));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerB->GetTradeData(), nullptr);
    EXPECT_FALSE(itemA->IsInTrade());

    TradePacketCapture::Clear();
    SendCancelTrade(PlayerB);
    SendCancelTrade(PlayerA);
    EXPECT_TRUE(TradePacketCapture::Statuses.empty());

    // Direction 2: partner (PlayerB) has full bags when PlayerA completes accept (hisCanCompleteInfo branch).
    OpenTrade(PlayerA, PlayerB);
    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    ASSERT_NE(PlayerB->GetTradeData(), nullptr);
    SendSetTradeItem(PlayerA, 0, itemA);

    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerB, 2);
    SendAcceptTrade(PlayerA, 1);

    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_CLOSE_WINDOW));
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_CLOSE_WINDOW));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerB->GetTradeData(), nullptr);
    EXPECT_FALSE(itemA->IsInTrade());

    TradePacketCapture::Clear();
    SendCancelTrade(PlayerA);
    SendCancelTrade(PlayerB);
    EXPECT_TRUE(TradePacketCapture::Statuses.empty());

    // A fresh trade between the two players opens cleanly afterwards.
    OpenTrade(PlayerA, PlayerB);
    EXPECT_NE(PlayerA->GetTradeData(), nullptr);
    EXPECT_NE(PlayerB->GetTradeData(), nullptr);
}

// Early TRADE_STATUS_CLOSE_WINDOW rejections in HandleAcceptTradeOpcode (money and bind checks)
// clear both players' trade state and cancel the partner without sending a spurious cancel back.
// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, EarlyCloseWindowAcceptChecksClearTradeWithoutSpuriousCancel)
{
    // 1. Accepting player exceeds MAX_MONEY_AMOUNT.
    PlayerA->SetMoney(MAX_MONEY_AMOUNT);
    PlayerB->SetMoney(100);
    OpenTrade(PlayerA, PlayerB);
    SendSetTradeGold(PlayerB, 100);
    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, 2);

    TradeStatusEvent const* statusA = TradePacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    ASSERT_NE(statusA, nullptr);
    EXPECT_EQ(statusA->Result, uint32(EQUIP_ERR_TOO_MUCH_GOLD));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerB->GetTradeData(), nullptr);

    TradePacketCapture::Clear();
    SendCancelTrade(PlayerA);
    SendCancelTrade(PlayerB);
    EXPECT_TRUE(TradePacketCapture::Statuses.empty());

    // 2. Partner exceeds MAX_MONEY_AMOUNT.
    PlayerA->SetMoney(100);
    PlayerB->SetMoney(MAX_MONEY_AMOUNT);
    OpenTrade(PlayerA, PlayerB);
    SendSetTradeGold(PlayerA, 100);
    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, 1);

    TradeStatusEvent const* statusB = TradePacketCapture::LastStatus(PlayerB->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    ASSERT_NE(statusB, nullptr);
    EXPECT_EQ(statusB->Result, uint32(EQUIP_ERR_TOO_MUCH_GOLD));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_BACK_TO_TRADE));
    EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerB->GetTradeData(), nullptr);

    TradePacketCapture::Clear();
    SendCancelTrade(PlayerB);
    SendCancelTrade(PlayerA);
    EXPECT_TRUE(TradePacketCapture::Statuses.empty());

    // 3. Accepting player no longer has offered money.
    PlayerA->SetMoney(500);
    PlayerB->SetMoney(0);
    OpenTrade(PlayerA, PlayerB);
    SendSetTradeGold(PlayerA, 500);
    PlayerA->SetMoney(0);
    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, 1);

    statusA = TradePacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    ASSERT_NE(statusA, nullptr);
    EXPECT_EQ(statusA->Result, uint32(EQUIP_ERR_NOT_ENOUGH_MONEY));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerB->GetTradeData(), nullptr);

    TradePacketCapture::Clear();
    SendCancelTrade(PlayerA);
    SendCancelTrade(PlayerB);
    EXPECT_TRUE(TradePacketCapture::Statuses.empty());

    // 4. Partner no longer has offered money.
    PlayerA->SetMoney(0);
    PlayerB->SetMoney(500);
    OpenTrade(PlayerA, PlayerB);
    SendSetTradeGold(PlayerB, 500);
    PlayerB->SetMoney(0);
    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, 2);

    statusB = TradePacketCapture::LastStatus(PlayerB->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    ASSERT_NE(statusB, nullptr);
    EXPECT_EQ(statusB->Result, uint32(EQUIP_ERR_NOT_ENOUGH_MONEY));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerB->GetTradeData(), nullptr);

    TradePacketCapture::Clear();
    SendCancelTrade(PlayerB);
    SendCancelTrade(PlayerA);
    EXPECT_TRUE(TradePacketCapture::Statuses.empty());

    // 5. Offered BoP-tradable item is not eligible for partner.
    Item* itemA = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_A, 1);
    ASSERT_NE(itemA, nullptr);
    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerA, 0, itemA);
    itemA->SetBinding(true);
    AllowedLooterSet noLooters;
    itemA->SetSoulboundTradeable(noLooters);
    TradePacketCapture::Clear();
    SendAcceptTrade(PlayerA, 1);

    statusA = TradePacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    ASSERT_NE(statusA, nullptr);
    EXPECT_EQ(statusA->Result, uint32(EQUIP_ERR_CANNOT_TRADE_THAT));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerB->GetTradeData(), nullptr);

    TradePacketCapture::Clear();
    SendCancelTrade(PlayerA);
    SendCancelTrade(PlayerB);
    EXPECT_TRUE(TradePacketCapture::Statuses.empty());
}

// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, OfferingTooMuchMoneyEndsTheTrade)
{
    PlayerA->SetMoney(100);
    OpenTrade(PlayerA, PlayerB);
    TradePacketCapture::Clear();
    SendSetTradeGold(PlayerA, 500);

    TradeStatusEvent const* status = TradePacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_CLOSE_WINDOW);
    ASSERT_NE(status, nullptr);
    EXPECT_EQ(status->Result, uint32(EQUIP_ERR_NOT_ENOUGH_MONEY));
    EXPECT_FALSE(TradePacketCapture::HasStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_TRUE(TradePacketCapture::HasStatus(PlayerB->GetSession(), TRADE_STATUS_TRADE_CANCELED));
    EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerB->GetTradeData(), nullptr);

    TradePacketCapture::Clear();
    SendCancelTrade(PlayerA);
    SendCancelTrade(PlayerB);
    EXPECT_TRUE(TradePacketCapture::Statuses.empty());
}

// An offered item can become soulbound before the trade is accepted, on either side.
// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, ItemThatBecameSoulboundCancelsTheTradeOnce)
{
    Item* item = AddItemToBackpack(PlayerA, TEST_TRADE_ITEM_ENTRY_A, 1);
    ASSERT_NE(item, nullptr);

    for (TestPlayer* accepting : { PlayerA, PlayerB })
    {
        item->SetBinding(false);
        OpenTrade(PlayerA, PlayerB);
        SendSetTradeItem(PlayerA, 0, item);
        item->SetBinding(true);
        TradePacketCapture::Clear();
        SendAcceptTrade(accepting, accepting == PlayerA ? 1 : 2);

        EXPECT_EQ(TradePacketCapture::CountStatus(PlayerA->GetSession(), TRADE_STATUS_TRADE_CANCELED), 1u);
        EXPECT_EQ(TradePacketCapture::CountStatus(PlayerB->GetSession(), TRADE_STATUS_TRADE_CANCELED), 1u);
        EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
        EXPECT_EQ(PlayerB->GetTradeData(), nullptr);

        TradePacketCapture::Clear();
        SendCancelTrade(PlayerA);
        SendCancelTrade(PlayerB);
        EXPECT_TRUE(TradePacketCapture::Statuses.empty());
    }
}

// Carry-limited and conjured items cannot be wrapped; unique-equipped items can.
// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, WrapRefusesLimitCategoryAndConjuredItems)
{
    Item* paper = AddItemToBackpack(PlayerA, TEST_TRADE_WRAPPER_ENTRY, 5);
    Item* haveLimit = AddItemToBackpack(PlayerA, TEST_TRADE_LIMITCAT_ITEM_ENTRY, 1);
    Item* conjured = AddItemToBackpack(PlayerA, TEST_TRADE_CONJURED_ITEM_ENTRY, 1);
    Item* equipLimit = AddItemToBackpack(PlayerA, TEST_TRADE_EQUIP_LIMITCAT_ITEM_ENTRY, 1);
    ASSERT_TRUE(paper && haveLimit && conjured && equipLimit);

    for (Item* restricted : { haveLimit, conjured })
    {
        TradePacketCapture::Clear();
        SendWrapItem(PlayerA, paper, restricted);
        ASSERT_EQ(TradePacketCapture::EquipErrors.size(), 1u);
        EXPECT_EQ(TradePacketCapture::EquipErrors[0].Code, EQUIP_ERR_UNIQUE_CANT_BE_WRAPPED);
        EXPECT_EQ(TradePacketCapture::EquipErrors[0].ItemGuid, restricted->GetGUID());
        EXPECT_FALSE(restricted->IsWrapped());
    }

    EXPECT_EQ(paper->GetCount(), 5u);

    TradePacketCapture::Clear();
    SendWrapItem(PlayerA, paper, equipLimit);
    EXPECT_TRUE(TradePacketCapture::EquipErrors.empty());
    EXPECT_TRUE(equipLimit->IsWrapped());
    EXPECT_EQ(paper->GetCount(), 4u);
}

// A refundable item cannot be wrapped while its refund window is active and can be wrapped once it expires.
// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, WrapRefusesRefundableItemUntilWindowExpires)
{
    Item* paper = AddItemToBackpack(PlayerA, TEST_TRADE_WRAPPER_ENTRY, 5);
    Item* item = AddItemToBackpack(PlayerA, TEST_TRADE_SINGLE_ITEM_ENTRY, 1);
    ASSERT_TRUE(paper && item);

    item->SetFlag(ITEM_FIELD_FLAGS, ITEM_FIELD_FLAG_REFUNDABLE);
    item->SetRefundRecipient(PlayerA->GetGUID().GetCounter());
    item->SetPaidExtendedCost(1);
    PlayerA->AddRefundReference(item->GetGUID());

    TradePacketCapture::Clear();
    SendWrapItem(PlayerA, paper, item);
    ASSERT_EQ(TradePacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(TradePacketCapture::EquipErrors[0].Code, EQUIP_ERR_CANT_DO_RIGHT_NOW);
    EXPECT_EQ(TradePacketCapture::EquipErrors[0].ItemGuid, item->GetGUID());
    EXPECT_FALSE(item->IsWrapped());
    EXPECT_TRUE(item->IsRefundable());
    EXPECT_EQ(paper->GetCount(), 5u);

    item->SetUInt32Value(ITEM_FIELD_CREATE_PLAYED_TIME, 2 * HOUR + 1);
    TradePacketCapture::Clear();
    SendWrapItem(PlayerA, paper, item);
    EXPECT_TRUE(TradePacketCapture::EquipErrors.empty());
    EXPECT_TRUE(item->IsWrapped());
    EXPECT_FALSE(item->IsRefundable());
    EXPECT_EQ(paper->GetCount(), 4u);
}

// Opening a gift when the player already carries the maximum count leaves the gift wrapped.
// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, OpenWrappedItemAtLimitIsRefusedAndKeepsGift)
{
    Item* carriedLimit = AddItemToBackpack(PlayerA, TEST_TRADE_LIMITCAT_ITEM_ENTRY, 1);
    Item* wrappedLimit = AddWrappedGift(PlayerA);
    Item* carriedUnique = AddItemToBackpack(PlayerA, TEST_TRADE_UNIQUE_ITEM_ENTRY, 1);
    Item* wrappedUnique = AddWrappedGift(PlayerA);
    ASSERT_TRUE(carriedLimit && wrappedLimit && carriedUnique && wrappedUnique);

    TradePacketCapture::Clear();
    DrainQueuedTransactions();
    OpenWrappedItem(PlayerA, wrappedLimit, TEST_TRADE_LIMITCAT_ITEM_ENTRY, 0);
    ASSERT_EQ(TradePacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(TradePacketCapture::EquipErrors[0].Code, EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_COUNT_EXCEEDED);
    EXPECT_EQ(TradePacketCapture::EquipErrors[0].ItemGuid, wrappedLimit->GetGUID());
    EXPECT_EQ(TradePacketCapture::EquipErrors[0].ExtraU32, TEST_TRADE_LIMITCAT_ID);
    EXPECT_TRUE(wrappedLimit->IsWrapped());
    EXPECT_TRUE(DrainQueuedTransactions().empty());

    PlayerA->DestroyItem(carriedLimit->GetBagSlot(), carriedLimit->GetSlot(), true);
    TradePacketCapture::Clear();
    OpenWrappedItem(PlayerA, wrappedLimit, TEST_TRADE_LIMITCAT_ITEM_ENTRY, 0);
    EXPECT_TRUE(TradePacketCapture::EquipErrors.empty());
    EXPECT_FALSE(wrappedLimit->IsWrapped());
    EXPECT_EQ(wrappedLimit->GetEntry(), TEST_TRADE_LIMITCAT_ITEM_ENTRY);
    std::vector<QueuedTransaction> txs = DrainQueuedTransactions();
    ASSERT_EQ(txs.size(), 1u);
    EXPECT_TRUE(HasStatement(txs[0].Statements, CHAR_DEL_GIFT));

    TradePacketCapture::Clear();
    OpenWrappedItem(PlayerA, wrappedUnique, TEST_TRADE_UNIQUE_ITEM_ENTRY, 0);
    ASSERT_EQ(TradePacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(TradePacketCapture::EquipErrors[0].Code, EQUIP_ERR_CANT_CARRY_MORE_OF_THIS);
    EXPECT_EQ(TradePacketCapture::EquipErrors[0].ItemGuid, wrappedUnique->GetGUID());
    EXPECT_TRUE(wrappedUnique->IsWrapped());
    EXPECT_TRUE(DrainQueuedTransactions().empty());
}

// Opening a gift whose saved flags include refundable clears the refund state and deletes its refund row.
// cppcheck-suppress syntaxError
TEST_F(TradeAcceptChecksTest, OpenWrappedItemSavedAsRefundableClearsRefund)
{
    Item* gift = AddWrappedGift(PlayerA);
    ASSERT_NE(gift, nullptr);

    TradePacketCapture::Clear();
    DrainQueuedTransactions();
    OpenWrappedItem(PlayerA, gift, TEST_TRADE_SINGLE_ITEM_ENTRY, ITEM_FIELD_FLAG_REFUNDABLE);
    EXPECT_TRUE(TradePacketCapture::EquipErrors.empty());
    EXPECT_FALSE(gift->IsWrapped());
    EXPECT_EQ(gift->GetEntry(), TEST_TRADE_SINGLE_ITEM_ENTRY);
    EXPECT_FALSE(gift->IsRefundable());

    std::vector<QueuedTransaction> txs = DrainQueuedTransactions();
    ASSERT_EQ(txs.size(), 1u);
    EXPECT_TRUE(HasStatement(txs[0].Statements, CHAR_DEL_GIFT));
    EXPECT_TRUE(HasStatement(txs[0].Statements, CHAR_DEL_ITEM_REFUND_INSTANCE));
}
