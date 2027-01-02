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
#include "Guild.h"
#include "GuildMgr.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "PlayerDefines.h"
#include "SQLOperation.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstddef>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_CLOTH_ENTRY       = 999201;
constexpr uint32 TEST_STAFF_ENTRY       = 999202;
constexpr uint32 TEST_HERB_BAG_ENTRY    = 999203;
constexpr uint32 TEST_UNIQUE_ITEM_ENTRY = 999204;
constexpr uint32 TEST_TIMED_ITEM_ENTRY  = 999205;

constexpr uint8 HERB_BAG_SLOT = INVENTORY_SLOT_BAG_START;

struct InvErrorPacket
{
    uint8 Code = 0;
    ObjectGuid ItemGuid;
    ObjectGuid OtherItemGuid;
    uint8 BagSlot = 0;
};

struct GuildCmdErrorPacket
{
    int32 Command = -1;
    int32 Error = -1;
};

uint16 BagPos(uint8 bag, uint8 slot)
{
    return uint16((bag << 8) | slot);
}

ItemTemplate MakeItemTemplate(uint32 entry, uint32 itemClass, uint32 subClass, uint32 invType, int32 stackable,
    uint32 bagFamily = 0, uint32 containerSlots = 0, int32 maxCount = 0, uint32 duration = 0)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = itemClass;
    tmpl.SubClass = subClass;
    tmpl.InventoryType = invType;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Stackable = stackable;
    tmpl.MaxCount = maxCount;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.BagFamily = bagFamily;
    tmpl.ContainerSlots = containerSlots;
    tmpl.Duration = duration;
    return tmpl;
}

class GuildBankSwapErrorScriptInit : public GuildScript
{
public:
    GuildBankSwapErrorScriptInit() : GuildScript("GuildBankSwapErrorScriptInit", {}) { }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildBankSwapErrorScriptInit();
    }

    inline static GuildBankSwapErrorScriptInit* Instance = nullptr;
};

class GuildBankErrorPacketCapture : public ServerScript
{
public:
    GuildBankErrorPacketCapture() : ServerScript("GuildBankErrorPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != Session)
            return;

        if (packet.GetOpcode() == SMSG_INVENTORY_CHANGE_FAILURE)
        {
            WorldPacket copy(packet);
            InvErrorPacket err;
            copy >> err.Code;
            if (err.Code != EQUIP_ERR_OK)
                copy >> err.ItemGuid >> err.OtherItemGuid >> err.BagSlot;

            InvErrors.push_back(err);
        }
        else if (packet.GetOpcode() == SMSG_GUILD_COMMAND_RESULT)
        {
            WorldPacket copy(packet);
            GuildCmdErrorPacket err;
            std::string name;
            copy >> err.Command >> name >> err.Error;
            GuildErrors.push_back(err);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildBankErrorPacketCapture();
    }

    static void Clear()
    {
        InvErrors.clear();
        GuildErrors.clear();
    }

    inline static GuildBankErrorPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<InvErrorPacket> InvErrors;
    inline static std::vector<GuildCmdErrorPacket> GuildErrors;
};

class TestGuild : public Guild
{
public:
    explicit TestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_name = "SwapErrGuild";
        m_bankMoney = 0;
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, 0);
    }

    void SetRankTabRightsAndSlotsForTest(uint8 rankId, uint8 tabId, uint8 rights, uint32 slots)
    {
        m_ranks[rankId].SetBankTabSlotsAndRights(GuildBankRightsAndSlots(tabId, rights, slots), false);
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

    void AddBankTabForTest(std::string_view name)
    {
        uint8 const tabId = uint8(m_bankTabs.size());
        m_bankTabs.emplace_back(m_id, tabId);
        m_bankTabs.back().SetInfo(name, "INV_Misc_QuestionMark");
    }

    void PlaceItemInTabForTest(uint8 tabId, uint8 slotId, Item* item)
    {
        ASSERT_NE(item, nullptr);
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        ASSERT_TRUE(m_bankTabs[tabId].SetItem(trans, slotId, item));
        CharacterDatabase.CommitTransaction(trans);
    }

    Item* GetTabItemForTest(uint8 tabId, uint8 slotId) const
    {
        return m_bankTabs[tabId].GetItem(slotId);
    }
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class GuildBankSwapErrorsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        GuildBankSwapErrorScriptInit::EnsureRegistered();
        GuildBankErrorPacketCapture::EnsureRegistered();
        GuildBankErrorPacketCapture::Clear();
        GuildBankErrorPacketCapture::Session = nullptr;
        GuildBankErrorPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));

        _clothTemplate = MakeItemTemplate(TEST_CLOTH_ENTRY, ITEM_CLASS_TRADE_GOODS, ITEM_SUBCLASS_TRADE_GOODS,
            INVTYPE_NON_EQUIP, 20);
        _staffTemplate = MakeItemTemplate(TEST_STAFF_ENTRY, ITEM_CLASS_TRADE_GOODS, ITEM_SUBCLASS_TRADE_GOODS,
            INVTYPE_NON_EQUIP, 1);
        _herbBagTemplate = MakeItemTemplate(TEST_HERB_BAG_ENTRY, ITEM_CLASS_CONTAINER, ITEM_SUBCLASS_HERB_CONTAINER,
            INVTYPE_BAG, 1, BAG_FAMILY_MASK_HERBS, 8);
        _uniqueTemplate = MakeItemTemplate(TEST_UNIQUE_ITEM_ENTRY, ITEM_CLASS_TRADE_GOODS, ITEM_SUBCLASS_TRADE_GOODS,
            INVTYPE_NON_EQUIP, 1, 0, 0, 1);
        _timedTemplate = MakeItemTemplate(TEST_TIMED_ITEM_ENTRY, ITEM_CLASS_TRADE_GOODS, ITEM_SUBCLASS_TRADE_GOODS,
            INVTYPE_NON_EQUIP, 1, 0, 0, 0, 3600);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_TIMED_ITEM_ENTRY)
            templates->resize(TEST_TIMED_ITEM_ENTRY + 1);

        (*templates)[TEST_CLOTH_ENTRY] = &_clothTemplate;
        (*templates)[TEST_STAFF_ENTRY] = &_staffTemplate;
        (*templates)[TEST_HERB_BAG_ENTRY] = &_herbBagTemplate;
        (*templates)[TEST_UNIQUE_ITEM_ENTRY] = &_uniqueTemplate;
        (*templates)[TEST_TIMED_ITEM_ENTRY] = &_timedTemplate;

        Leader = CreatePlayerInAccessor(9981, "GbErrLeader");
        Member = CreatePlayerInAccessor(9982, "GbErrMember");
    }

    void TearDown() override
    {
        GuildBankErrorPacketCapture::Capturing = false;
        GuildBankErrorPacketCapture::Session = nullptr;
        GuildBankErrorPacketCapture::Clear();

        for (uint32 guildId : _registeredGuilds)
            sGuildMgr->RemoveGuild(guildId);

        _registeredGuilds.clear();

        for (TestPlayer* player : _addedPlayers)
        {
            ObjectAccessor::RemoveObject<Player>(player);
            player->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(player->GetGUID());
        }

        _addedPlayers.clear();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 entry = TEST_CLOTH_ENTRY; entry <= TEST_TIMED_ITEM_ENTRY; ++entry)
            (*templates)[entry] = nullptr;

        templates->resize(_oldTemplateSize);

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayerInAccessor(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARLOCK);
        player->SetLevel(80);
        player->SetMaxHealth(1000);
        player->SetHealth(1000);
        player->SetSocialForTest(sSocialMgr->LoadFromDB(nullptr, player->GetGUID()));
        ObjectAccessor::AddObject<Player>(player);
        _addedPlayers.push_back(player);
        return player;
    }

    void SetUpGuild(TestGuild& guild)
    {
        guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
        guild.AddRankForTest(GR_OFFICER, "Officer", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddBankTabForTest("Tab 1");
        guild.AddBankTabForTest("Tab 2");
        guild.SetRankTabRightsAndSlotsForTest(GR_GUILDMASTER, 0, GUILD_BANK_RIGHT_FULL, GUILD_WITHDRAW_SLOT_UNLIMITED);
        guild.SetRankTabRightsAndSlotsForTest(GR_GUILDMASTER, 1, GUILD_BANK_RIGHT_FULL, GUILD_WITHDRAW_SLOT_UNLIMITED);
        guild.AddMemberForTest(Leader, GR_GUILDMASTER);
        guild.AddMemberForTest(Member, GR_OFFICER);
        Leader->SetInGuild(guild.GetId());
        Leader->SetRank(GR_GUILDMASTER);
        Member->SetInGuild(guild.GetId());
        Member->SetRank(GR_OFFICER);
        sGuildMgr->AddGuild(&guild);
        _registeredGuilds.push_back(guild.GetId());
        DrainQueuedCharacterOperations();
    }

    static Item* StoreInSlot(Player* player, uint8 bag, uint8 slot, uint32 entry, uint32 count = 1)
    {
        ItemPosCountVec dest;
        if (player->CanStoreNewItem(bag, slot, dest, entry, count) != EQUIP_ERR_OK)
            return nullptr;

        return player->StoreNewItem(dest, entry, true);
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Member = nullptr;

private:
    ItemTemplate _clothTemplate{};
    ItemTemplate _staffTemplate{};
    ItemTemplate _herbBagTemplate{};
    ItemTemplate _uniqueTemplate{};
    ItemTemplate _timedTemplate{};
    std::size_t _oldTemplateSize = 0;
    std::vector<TestPlayer*> _addedPlayers;
    std::vector<uint32> _registeredGuilds;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(GuildBankSwapErrorsTest, WithdrawAutoStoreWithFullBagsSendsInventoryFull)
{
    TestGuild guild(981);
    SetUpGuild(guild);

    Item* bankItem = Item::CreateItem(TEST_CLOTH_ENTRY, 1, nullptr);
    guild.PlaceItemInTabForTest(0, 0, bankItem);

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        ASSERT_NE(StoreInSlot(Leader, INVENTORY_SLOT_BAG_0, slot, TEST_STAFF_ENTRY), nullptr);

    GuildBankErrorPacketCapture::Session = Leader->GetSession();
    GuildBankErrorPacketCapture::Clear();

    guild.SwapItemsWithInventory(Leader, true, 0, 0, NULL_BAG, NULL_SLOT, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::InvErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::GuildErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].Code, uint8(EQUIP_ERR_INVENTORY_FULL));
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].ItemGuid, bankItem->GetGUID());
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].OtherItemGuid, ObjectGuid::Empty);
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].BagSlot, 0u);
    EXPECT_EQ(guild.GetTabItemForTest(0, 0), bankItem);
}

// cppcheck-suppress syntaxError
TEST_F(GuildBankSwapErrorsTest, WithdrawIntoEmptySlotReportsErrorOnceAndKeepsSingleErrorOnSoulboundTarget)
{
    TestGuild guild(982);
    SetUpGuild(guild);

    ASSERT_NE(Leader->EquipNewItem(BagPos(INVENTORY_SLOT_BAG_0, HERB_BAG_SLOT), TEST_HERB_BAG_ENTRY, true), nullptr);

    Item* bankCloth = Item::CreateItem(TEST_CLOTH_ENTRY, 1, nullptr);
    guild.PlaceItemInTabForTest(0, 0, bankCloth);

    Item* bankUnique = Item::CreateItem(TEST_UNIQUE_ITEM_ENTRY, 1, nullptr);
    guild.PlaceItemInTabForTest(0, 1, bankUnique);

    Item* carriedUnique = StoreInSlot(Leader, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_UNIQUE_ITEM_ENTRY);
    ASSERT_NE(carriedUnique, nullptr);

    Item* soulbound = StoreInSlot(Leader, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, TEST_STAFF_ENTRY);
    ASSERT_NE(soulbound, nullptr);
    soulbound->SetBinding(true);

    GuildBankErrorPacketCapture::Session = Leader->GetSession();

    // Non-herb item into an empty herb bag slot sends the specialty bag mismatch with the target bag slot.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItemsWithInventory(Leader, true, 0, 0, HERB_BAG_SLOT, 0, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::InvErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::GuildErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].Code, uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2));
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].ItemGuid, bankCloth->GetGUID());
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].BagSlot, HERB_BAG_SLOT);

    // Unique item into an empty backpack slot when already at cap reports the carry limit once.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItemsWithInventory(Leader, true, 0, 1, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 2, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::InvErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::GuildErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].Code, uint8(EQUIP_ERR_CANT_CARRY_MORE_OF_THIS));
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].ItemGuid, bankUnique->GetGUID());

    // Dropping a bank item onto a soulbound bag item must send only the swap error, not a second merge error.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItemsWithInventory(Leader, true, 0, 0, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::InvErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::GuildErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].Code, uint8(EQUIP_ERR_ITEMS_CANT_BE_SWAPPED));
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].ItemGuid, soulbound->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(GuildBankSwapErrorsTest, DepositIntoFullTabAndTimedItemIntoEmptySlotSendEquipError)
{
    TestGuild guild(983);
    SetUpGuild(guild);

    for (uint8 slot = 0; slot < GUILD_BANK_MAX_SLOTS; ++slot)
        guild.PlaceItemInTabForTest(0, slot, Item::CreateItem(TEST_STAFF_ENTRY, 1, nullptr));

    Item* bagCloth = StoreInSlot(Leader, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_CLOTH_ENTRY);
    ASSERT_NE(bagCloth, nullptr);

    Item* timedItem = StoreInSlot(Leader, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, TEST_TIMED_ITEM_ENTRY);
    ASSERT_NE(timedItem, nullptr);

    GuildBankErrorPacketCapture::Session = Leader->GetSession();

    // Auto-deposit into a full guild bank tab reports EQUIP_ERR_BANK_FULL once.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItemsWithInventory(Leader, false, 0, NULL_SLOT, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::InvErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::GuildErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].Code, uint8(EQUIP_ERR_BANK_FULL));
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].ItemGuid, bagCloth->GetGUID());
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].BagSlot, 0u);
    EXPECT_EQ(Leader->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), bagCloth);

    // Timed item into an empty bank slot reports EQUIP_ERR_ITEMS_CANT_BE_SWAPPED once.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItemsWithInventory(Leader, false, 1, 0, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::InvErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::GuildErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].Code, uint8(EQUIP_ERR_ITEMS_CANT_BE_SWAPPED));
    EXPECT_EQ(GuildBankErrorPacketCapture::InvErrors[0].ItemGuid, timedItem->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(GuildBankSwapErrorsTest, ExhaustedDailyWithdrawalsSendWithdrawLimit)
{
    TestGuild guild(984);
    SetUpGuild(guild);
    guild.SetRankTabRightsAndSlotsForTest(GR_OFFICER, 0, GUILD_BANK_RIGHT_DEPOSIT_ITEM, 1);
    guild.SetRankTabRightsAndSlotsForTest(GR_OFFICER, 1, GUILD_BANK_RIGHT_DEPOSIT_ITEM, 1);

    guild.PlaceItemInTabForTest(0, 0, Item::CreateItem(TEST_STAFF_ENTRY, 1, nullptr));
    guild.PlaceItemInTabForTest(0, 1, Item::CreateItem(TEST_STAFF_ENTRY, 1, nullptr));

    Item* bagCloth = StoreInSlot(Member, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_CLOTH_ENTRY);
    ASSERT_NE(bagCloth, nullptr);

    // Use up the single daily withdrawal on tab 0.
    guild.SwapItemsWithInventory(Member, true, 0, 0, NULL_BAG, NULL_SLOT, 0);
    ASSERT_EQ(guild.GetTabItemForTest(0, 0), nullptr);

    GuildBankErrorPacketCapture::Session = Member->GetSession();

    // Direct withdraw after daily limit is exhausted.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItemsWithInventory(Member, true, 0, 1, NULL_BAG, NULL_SLOT, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::GuildErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::InvErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Command, int32(GUILD_COMMAND_MOVE_ITEM));
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Error, int32(ERR_GUILD_WITHDRAW_LIMIT));

    // Cross-tab move out of tab 0 after daily limit is exhausted.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItems(Member, 0, 1, 1, 0, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::GuildErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::InvErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Command, int32(GUILD_COMMAND_MOVE_ITEM));
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Error, int32(ERR_GUILD_WITHDRAW_LIMIT));

    // Swapping a bag item onto an occupied slot in tab 0 also requires a withdrawal from tab 0.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItemsWithInventory(Member, false, 0, 1, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::GuildErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::InvErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Command, int32(GUILD_COMMAND_MOVE_ITEM));
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Error, int32(ERR_GUILD_WITHDRAW_LIMIT));
}

// cppcheck-suppress syntaxError
TEST_F(GuildBankSwapErrorsTest, MissingTabRightsSendGuildPermissions)
{
    TestGuild guild(985);
    SetUpGuild(guild);
    // Tab 0: withdraw-only (no deposit right). Tab 1: deposit-only (zero daily withdrawals).
    guild.SetRankTabRightsAndSlotsForTest(GR_OFFICER, 0, GUILD_BANK_RIGHT_VIEW_TAB, 5);
    guild.SetRankTabRightsAndSlotsForTest(GR_OFFICER, 1, GUILD_BANK_RIGHT_DEPOSIT_ITEM, 0);

    guild.PlaceItemInTabForTest(0, 0, Item::CreateItem(TEST_STAFF_ENTRY, 1, nullptr));
    guild.PlaceItemInTabForTest(1, 0, Item::CreateItem(TEST_STAFF_ENTRY, 1, nullptr));

    Item* bagCloth = StoreInSlot(Member, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_CLOTH_ENTRY);
    ASSERT_NE(bagCloth, nullptr);

    GuildBankErrorPacketCapture::Session = Member->GetSession();

    // Depositing into a withdraw-only tab.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItemsWithInventory(Member, false, 0, NULL_SLOT, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::GuildErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::InvErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Command, int32(GUILD_COMMAND_MOVE_ITEM));
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Error, int32(ERR_GUILD_PERMISSIONS));

    // Withdrawing from a deposit-only tab.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItemsWithInventory(Member, true, 1, 0, NULL_BAG, NULL_SLOT, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::GuildErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::InvErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Command, int32(GUILD_COMMAND_MOVE_ITEM));
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Error, int32(ERR_GUILD_PERMISSIONS));

    // Swapping a bag item onto an occupied slot in a deposit-only tab.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItemsWithInventory(Member, false, 1, 0, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::GuildErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::InvErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Command, int32(GUILD_COMMAND_MOVE_ITEM));
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Error, int32(ERR_GUILD_PERMISSIONS));

    // Swapping a bank item from a withdraw-only tab onto an occupied bag slot.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItemsWithInventory(Member, true, 0, 0, INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::GuildErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::InvErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Command, int32(GUILD_COMMAND_MOVE_ITEM));
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Error, int32(ERR_GUILD_PERMISSIONS));

    // Swapping across tabs when the source tab lacks deposit right for the returning item.
    GuildBankErrorPacketCapture::Clear();
    guild.SwapItems(Member, 0, 0, 1, 0, 0);

    ASSERT_EQ(GuildBankErrorPacketCapture::GuildErrors.size(), 1u);
    EXPECT_TRUE(GuildBankErrorPacketCapture::InvErrors.empty());
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Command, int32(GUILD_COMMAND_MOVE_ITEM));
    EXPECT_EQ(GuildBankErrorPacketCapture::GuildErrors[0].Error, int32(ERR_GUILD_PERMISSIONS));
}
