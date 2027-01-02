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

// Game headers before the fixture: its `using namespace testing` makes Field and Optional ambiguous in them
#include "CharacterDatabase.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Field.h"
#include "GameTime.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "PreparedStatement.h"
#include "QueryResult.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Transaction.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace
{
using namespace std::chrono_literals;

constexpr uint32 TEST_CAT_SHARED       = 1911;
constexpr uint32 TEST_CAT_ENCHANT      = 1912;

constexpr uint32 TEST_SPELL_SHARED     = 99601;
constexpr uint32 TEST_SPELL_PEER       = 99602;
constexpr uint32 TEST_SPELL_ENCHANT    = 99603;
constexpr uint32 TEST_SPELL_ENCH_PEER  = 99604;

constexpr uint32 TEST_ITEM_SHARED_A    = 59611;
constexpr uint32 TEST_ITEM_SHARED_B    = 59612;
constexpr uint32 TEST_ITEM_PEER        = 59613;
constexpr uint32 TEST_ITEM_ENCHANT     = 59614;
constexpr uint32 TEST_ITEM_ENCH_PEER   = 59615;

constexpr uint32 TEST_ENCHANT_ID       = 9621;

struct InitialCooldownWire
{
    uint32 SpellId = 0;
    uint16 ItemId = 0;
    uint16 CategoryId = 0;
    uint32 Cooldown = 0;
    uint32 CategoryCooldown = 0;
};

struct SavedCooldownRow
{
    uint32 SpellId = 0;
    uint32 ItemId = 0;
    uint32 Time = 0;
    uint32 CategoryId = 0;
    uint32 CategoryEnd = 0;
};

class CooldownField : public ::Field
{
public:
    CooldownField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetByteValue(static_cast<char const*>(data), length);
    }
};

class CooldownResultSet : public PreparedResultSet
{
public:
    explicit CooldownResultSet(std::vector<SavedCooldownRow> rows)
        : PreparedResultSet(nullptr, nullptr, 0, 0), _storage(std::move(rows))
    {
        m_fieldCount = 5;
        m_rowCount = _storage.size();
        m_fieldMetadata.resize(5);
        for (uint32 i = 0; i < 5; ++i)
            m_fieldMetadata[i].Type = DatabaseFieldTypes::Int32;

        m_rows.resize(_storage.size() * 5);
        for (std::size_t row = 0; row < _storage.size(); ++row)
        {
            std::size_t const base = row * 5;
            m_rows[base + 0] = CooldownField(&_storage[row].SpellId, sizeof(uint32), &m_fieldMetadata[0]);
            m_rows[base + 1] = CooldownField(&_storage[row].ItemId, sizeof(uint32), &m_fieldMetadata[1]);
            m_rows[base + 2] = CooldownField(&_storage[row].Time, sizeof(uint32), &m_fieldMetadata[2]);
            m_rows[base + 3] = CooldownField(&_storage[row].CategoryId, sizeof(uint32), &m_fieldMetadata[3]);
            m_rows[base + 4] = CooldownField(&_storage[row].CategoryEnd, sizeof(uint32), &m_fieldMetadata[4]);
        }
    }

private:
    std::vector<SavedCooldownRow> _storage;
};

std::vector<InitialCooldownWire> ReadPlayerCooldownPacket(SpellHistory const& history)
{
    WorldPacket packet;
    history.WritePacket<Player>(packet);
    packet.rpos(0);

    uint16 count = 0;
    packet >> count;
    std::vector<InitialCooldownWire> out;
    out.reserve(count);
    for (uint16 i = 0; i < count; ++i)
    {
        InitialCooldownWire row;
        packet >> row.SpellId >> row.ItemId >> row.CategoryId >> row.Cooldown >> row.CategoryCooldown;
        out.push_back(row);
    }

    return out;
}

std::vector<SavedCooldownRow> ExtractSavedCooldownRows(CharacterDatabaseTransaction const& trans)
{
    std::vector<SavedCooldownRow> out;
    for (SQLElementData const& elem : trans->GetQueriesForTest())
    {
        if (elem.type != SQL_ELEMENT_PREPARED)
            continue;

        PreparedStatementBase* stmt = std::get<PreparedStatementBase*>(elem.element);
        if (!stmt || stmt->GetIndex() != uint32(CHAR_INS_CHAR_SPELL_COOLDOWN))
            continue;

        auto const& params = stmt->GetParameters();
        if (params.size() < 6)
            continue;

        SavedCooldownRow row;
        row.SpellId = std::get<uint32>(params[1].data);
        row.ItemId = std::get<uint32>(params[2].data);
        row.Time = std::get<uint32>(params[3].data);
        row.CategoryId = std::get<uint32>(params[4].data);
        row.CategoryEnd = std::get<uint32>(params[5].data);
        out.push_back(row);
    }

    return out;
}

class ItemCooldownPacketCapture : public ServerScript
{
public:
    ItemCooldownPacketCapture() : ServerScript("ItemCooldownPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != Session || packet.GetOpcode() != SMSG_ITEM_COOLDOWN)
            return;

        WorldPacket copy(packet);
        ObjectGuid itemGuid;
        uint32 spellId = 0;
        copy >> itemGuid >> spellId;
        Sent.emplace_back(itemGuid, spellId);
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new ItemCooldownPacketCapture();

        Session = session;
        Sent.clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
        Session = nullptr;
        Sent.clear();
    }

    inline static ItemCooldownPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<std::pair<ObjectGuid, uint32>> Sent;
};

class EquipCooldownTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 80);

        RegisterCategory(TEST_CAT_SHARED);
        RegisterCategory(TEST_CAT_ENCHANT);

        RegisterSpell(MakeSpell(TEST_SPELL_SHARED, 0, TEST_CAT_SHARED, 180000));
        RegisterSpell(MakeSpell(TEST_SPELL_PEER, 0, TEST_CAT_SHARED, 180000));
        RegisterSpell(MakeSpell(TEST_SPELL_ENCHANT, 0, TEST_CAT_ENCHANT, 60000));
        RegisterSpell(MakeSpell(TEST_SPELL_ENCH_PEER, 0, TEST_CAT_ENCHANT, 60000));

        RegisterItem(TEST_ITEM_SHARED_A, INVTYPE_TRINKET, TEST_SPELL_SHARED, -1, TEST_CAT_SHARED, 180000);
        RegisterItem(TEST_ITEM_SHARED_B, INVTYPE_TRINKET, TEST_SPELL_SHARED, -1, TEST_CAT_SHARED, 180000);
        RegisterItem(TEST_ITEM_PEER, INVTYPE_TRINKET, TEST_SPELL_PEER, -1, TEST_CAT_SHARED, 180000);
        RegisterItem(TEST_ITEM_ENCHANT, INVTYPE_HANDS, 0, -1, 0, -1);
        RegisterItem(TEST_ITEM_ENCH_PEER, INVTYPE_HANDS, TEST_SPELL_ENCH_PEER, -1, TEST_CAT_ENCHANT, 60000);

        RegisterUseEnchant(TEST_ENCHANT_ID, TEST_SPELL_ENCHANT);

        Owner = CreateTestPlayer(99601, "EquipCdPlayer");
        ReloadedPlayer = CreateTestPlayer(99602, "EquipCdReload");
    }

    void TearDown() override
    {
        ItemCooldownPacketCapture::Stop();

        for (uint32 spellId : RegisteredSpells)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        auto* itemTemplates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (auto const& [itemId, prev] : SavedItems)
            (*itemTemplates)[itemId] = prev;
        itemTemplates->resize(OldItemStoreSize);

        for (auto const& [id, prev] : SavedEnchants)
            sSpellItemEnchantmentStore.SetEntry(id, prev ? new SpellItemEnchantmentEntry(*prev) : nullptr);
        sSpellMgr->LoadUseSpellEnchantmentSpells();

        for (auto const& [id, prev] : SavedCategories)
            sSpellCategoryStore.SetEntry(id, prev ? new SpellCategoryEntry(*prev) : nullptr);

        IntegrationTestFixture::TearDown();
    }

    SpellInfo* MakeSpell(uint32 id, uint32 recoveryTime, uint32 categoryId, uint32 categoryRecoveryTime) const
    {
        SpellInfo* info = SpellInfoBuilder().WithId(id).Build();
        info->RecoveryTime = recoveryTime;
        info->CategoryRecoveryTime = categoryRecoveryTime;
        info->CategoryEntry = categoryId ? sSpellCategoryStore.LookupEntry(categoryId) : nullptr;
        return info;
    }

    void RegisterSpell(SpellInfo* info)
    {
        sSpellMgr->SetSpellInfoForTest(info->Id, info);
        RegisteredSpells.push_back(info->Id);
    }

    void RegisterCategory(uint32 id)
    {
        std::optional<SpellCategoryEntry> prev;
        if (SpellCategoryEntry const* existing = sSpellCategoryStore.LookupEntry(id))
            prev = *existing;

        SavedCategories.emplace_back(id, prev);
        auto* entry = new SpellCategoryEntry{};
        entry->Id = id;
        sSpellCategoryStore.SetEntry(id, entry);
    }

    void RegisterUseEnchant(uint32 id, uint32 spellId)
    {
        std::optional<SpellItemEnchantmentEntry> prev;
        if (SpellItemEnchantmentEntry const* existing = sSpellItemEnchantmentStore.LookupEntry(id))
            prev = *existing;

        SavedEnchants.emplace_back(id, prev);
        auto* entry = new SpellItemEnchantmentEntry{};
        entry->ID = id;
        entry->type[0] = ITEM_ENCHANTMENT_TYPE_USE_SPELL;
        entry->spellid[0] = spellId;
        sSpellItemEnchantmentStore.SetEntry(id, entry);
        sSpellMgr->LoadUseSpellEnchantmentSpells();
    }

    void RegisterItem(uint32 entry, uint32 inventoryType, uint32 spellId, int32 cooldown,
        uint32 categoryId, int32 categoryCooldown)
    {
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        if (SavedItems.empty())
            OldItemStoreSize = templates->size();

        if (templates->size() <= entry)
            templates->resize(entry + 1, nullptr);

        SavedItems.emplace_back(entry, (*templates)[entry]);

        auto tmpl = std::make_unique<ItemTemplate>();
        tmpl->ItemId = entry;
        tmpl->Class = ITEM_CLASS_ARMOR;
        tmpl->InventoryType = inventoryType;
        tmpl->MaxCount = 1;
        tmpl->Stackable = 1;
        if (spellId)
        {
            tmpl->Spells[0].SpellId = int32(spellId);
            tmpl->Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
            tmpl->Spells[0].SpellCooldown = cooldown;
            tmpl->Spells[0].SpellCategory = categoryId;
            tmpl->Spells[0].SpellCategoryCooldown = categoryCooldown;
        }

        (*templates)[entry] = tmpl.get();
        OwnedItemTemplates.push_back(std::move(tmpl));
    }

    std::unique_ptr<Item> CreateTestItem(uint32 entry) const
    {
        return std::unique_ptr<Item>(Item::CreateItem(entry, 1, Owner));
    }

    void SaveAndReloadCooldowns(Player* from, Player* to) const
    {
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        from->GetSpellHistory()->SaveToDB<Player>(trans);
        std::vector<SavedCooldownRow> rows = ExtractSavedCooldownRows(trans);
        ASSERT_FALSE(rows.empty());

        to->GetSpellHistory()->LoadFromDB<Player>(std::make_shared<CooldownResultSet>(std::move(rows)));
    }

    TestPlayer* Owner = nullptr;
    TestPlayer* ReloadedPlayer = nullptr;
    std::vector<uint32> RegisteredSpells;
    std::vector<std::pair<uint32, std::optional<SpellCategoryEntry>>> SavedCategories;
    std::vector<std::pair<uint32, std::optional<SpellItemEnchantmentEntry>>> SavedEnchants;
    std::vector<std::pair<uint32, ItemTemplate*>> SavedItems;
    std::vector<std::unique_ptr<ItemTemplate>> OwnedItemTemplates;
    std::size_t OldItemStoreSize = 0;
};
} // namespace

TEST_F(EquipCooldownTest, EquipSharedSpellItemKeepsLongerCooldownAcrossSyncAndReload)
{
    SpellInfo const* sharedSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_SHARED);
    SpellInfo const* peerSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_PEER);
    SpellHistory* history = Owner->GetSpellHistory();

    std::unique_ptr<Item> itemA = CreateTestItem(TEST_ITEM_SHARED_A);
    std::unique_ptr<Item> itemB = CreateTestItem(TEST_ITEM_SHARED_B);
    ASSERT_NE(itemA, nullptr);
    ASSERT_NE(itemB, nullptr);

    // An item with no running cooldown still gets the 30s equip cooldown
    ItemCooldownPacketCapture::Start(Owner->GetSession());
    Owner->ApplyEquipCooldown(itemA.get());
    EXPECT_NEAR(history->GetRemainingCooldown(sharedSpell, TEST_ITEM_SHARED_A), 30000u, 500u);
    ASSERT_EQ(ItemCooldownPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(ItemCooldownPacketCapture::Sent[0].second, TEST_SPELL_SHARED);

    history->ResetAllCooldowns();
    history->StartCooldown(sharedSpell, TEST_ITEM_SHARED_A);
    ItemCooldownPacketCapture::Sent.clear();

    Owner->ApplyEquipCooldown(itemB.get());

    EXPECT_TRUE(ItemCooldownPacketCapture::Sent.empty());
    EXPECT_NEAR(history->GetRemainingCooldown(sharedSpell, TEST_ITEM_SHARED_B), 180000u, 500u);
    EXPECT_NEAR(history->GetRemainingCooldown(peerSpell, TEST_ITEM_PEER), 180000u, 500u);

    std::vector<InitialCooldownWire> const synced = ReadPlayerCooldownPacket(*history);
    ASSERT_EQ(synced.size(), 1u);
    EXPECT_EQ(synced[0].SpellId, TEST_SPELL_SHARED);
    EXPECT_EQ(synced[0].CategoryId, uint16(TEST_CAT_SHARED));
    EXPECT_NEAR(synced[0].CategoryCooldown, 180000u, 500u);

    SaveAndReloadCooldowns(Owner, ReloadedPlayer);
    SpellHistory* reloaded = ReloadedPlayer->GetSpellHistory();
    EXPECT_NEAR(reloaded->GetRemainingCooldown(sharedSpell, TEST_ITEM_SHARED_B), 180000u, 1500u);
    EXPECT_NEAR(reloaded->GetRemainingCooldown(peerSpell, TEST_ITEM_PEER), 180000u, 1500u);

    std::vector<InitialCooldownWire> const afterLogin = ReadPlayerCooldownPacket(*reloaded);
    ASSERT_EQ(afterLogin.size(), 1u);
    EXPECT_EQ(afterLogin[0].CategoryId, uint16(TEST_CAT_SHARED));
    EXPECT_NEAR(afterLogin[0].CategoryCooldown, 180000u, 1500u);
}

TEST_F(EquipCooldownTest, EquipItemWithShorterOwnAndLongerCategoryCooldownSkipsOverwrite)
{
    SpellInfo const* sharedSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_SHARED);
    SpellInfo const* peerSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_PEER);
    SpellHistory* history = Owner->GetSpellHistory();

    std::unique_ptr<Item> itemPeer = CreateTestItem(TEST_ITEM_PEER);
    ASSERT_NE(itemPeer, nullptr);

    SpellHistory::Clock::time_point const now = GameTime::GetSystemTime();
    history->AddCooldown(TEST_SPELL_PEER, TEST_ITEM_PEER, now + 10s, 0, now);
    history->StartCooldown(sharedSpell, TEST_ITEM_SHARED_A);

    EXPECT_NEAR(history->GetRemainingCooldown(peerSpell, TEST_ITEM_PEER), 180000u, 500u);

    ItemCooldownPacketCapture::Start(Owner->GetSession());
    Owner->ApplyEquipCooldown(itemPeer.get());

    EXPECT_TRUE(ItemCooldownPacketCapture::Sent.empty());
    EXPECT_NEAR(history->GetRemainingCooldown(peerSpell, TEST_ITEM_PEER), 180000u, 500u);

    auto const itr = history->GetSpellCooldowns().find(SpellHistory::SpellCooldownKey{ TEST_SPELL_PEER, 0 });
    ASSERT_NE(itr, history->GetSpellCooldowns().end());
    EXPECT_LE(itr->second.CooldownEnd, now + 15s);
}

TEST_F(EquipCooldownTest, EquipItemExtendingShortCooldownKeepsActiveCategory)
{
    SpellInfo const* sharedSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_SHARED);
    SpellInfo const* peerSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_PEER);
    SpellHistory* history = Owner->GetSpellHistory();

    std::unique_ptr<Item> itemB = CreateTestItem(TEST_ITEM_SHARED_B);
    ASSERT_NE(itemB, nullptr);

    SpellHistory::Clock::time_point const now = GameTime::GetSystemTime();
    history->AddCooldown(TEST_SPELL_SHARED, TEST_ITEM_SHARED_A, now + 15s, TEST_CAT_SHARED, now + 15s);

    ItemCooldownPacketCapture::Start(Owner->GetSession());
    Owner->ApplyEquipCooldown(itemB.get());

    ASSERT_EQ(ItemCooldownPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(ItemCooldownPacketCapture::Sent[0].second, TEST_SPELL_SHARED);
    EXPECT_NEAR(history->GetRemainingCooldown(sharedSpell, TEST_ITEM_SHARED_B), 30000u, 500u);
    EXPECT_NEAR(history->GetRemainingCooldown(peerSpell, TEST_ITEM_PEER), 15000u, 500u);

    std::vector<InitialCooldownWire> const synced = ReadPlayerCooldownPacket(*history);
    ASSERT_EQ(synced.size(), 1u);
    EXPECT_EQ(synced[0].CategoryId, uint16(TEST_CAT_SHARED));
    EXPECT_NEAR(synced[0].Cooldown, 30000u, 500u);
    EXPECT_NEAR(synced[0].CategoryCooldown, 15000u, 500u);

    SaveAndReloadCooldowns(Owner, ReloadedPlayer);
    SpellHistory* reloaded = ReloadedPlayer->GetSpellHistory();
    EXPECT_NEAR(reloaded->GetRemainingCooldown(sharedSpell, TEST_ITEM_SHARED_B), 30000u, 1500u);
    EXPECT_NEAR(reloaded->GetRemainingCooldown(peerSpell, TEST_ITEM_PEER), 15000u, 1500u);
}

TEST_F(EquipCooldownTest, EquipEnchantedItemExtendingShortCooldownKeepsActiveCategory)
{
    SpellInfo const* enchantSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_ENCHANT);
    SpellInfo const* peerSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_ENCH_PEER);
    SpellHistory* history = Owner->GetSpellHistory();

    std::unique_ptr<Item> itemEnchant = CreateTestItem(TEST_ITEM_ENCHANT);
    ASSERT_NE(itemEnchant, nullptr);
    itemEnchant->SetEnchantment(PERM_ENCHANTMENT_SLOT, TEST_ENCHANT_ID, 0, 0);

    SpellHistory::Clock::time_point const now = GameTime::GetSystemTime();
    history->AddCooldown(TEST_SPELL_ENCHANT, TEST_ITEM_ENCHANT, now + 15s, TEST_CAT_ENCHANT, now + 15s, false, true);

    ItemCooldownPacketCapture::Start(Owner->GetSession());
    Owner->ApplyEquipCooldown(itemEnchant.get());

    ASSERT_EQ(ItemCooldownPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(ItemCooldownPacketCapture::Sent[0].second, TEST_SPELL_ENCHANT);
    EXPECT_NEAR(history->GetRemainingCooldown(enchantSpell, TEST_ITEM_ENCHANT), 30000u, 500u);
    EXPECT_NEAR(history->GetRemainingCooldown(peerSpell, TEST_ITEM_ENCH_PEER), 15000u, 500u);

    SaveAndReloadCooldowns(Owner, ReloadedPlayer);
    SpellHistory* reloaded = ReloadedPlayer->GetSpellHistory();
    EXPECT_NEAR(reloaded->GetRemainingCooldown(enchantSpell, TEST_ITEM_ENCHANT), 30000u, 1500u);
    EXPECT_NEAR(reloaded->GetRemainingCooldown(peerSpell, TEST_ITEM_ENCH_PEER), 15000u, 1500u);
}
