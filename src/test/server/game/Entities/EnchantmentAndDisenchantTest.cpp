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

#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstdlib>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 ENCHANT_SHARPENED = 40, ENCHANT_INSTANT_POISON = 323, ENCHANT_SOLID_STAMINA = 3532;
constexpr uint32 ENCHANT_STONESKIN_GARGOYLE = 3847, ENCHANT_FALLEN_CRUSADER = 3368;
constexpr uint32 SPELL_DISENCHANT = 13262, SPELL_CHANGE_ITEM = 23041;
constexpr uint32 SPELL_UNHOLY_STRENGTH = 53365;
constexpr uint32 TEST_WEAPON_ENTRY = 900602;
constexpr uint32 TEST_CONVERTED_ENTRY = 900603, TEST_DISENCHANT_ENTRY = 900604;

struct EnchantLogEvent { ObjectGuid Target; ObjectGuid Caster; uint32 ItemId = 0; uint32 EnchantId = 0; };
struct CastFailedEvent { uint32 SpellId = 0; uint8 Reason = 0; bool HasExtraBytes = false; };

class EnchantPacketCapture : public ServerScript
{
public:
    EnchantPacketCapture() : ServerScript("EnchantPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != Session)
            return;

        if (packet.GetOpcode() == SMSG_ENCHANTMENTLOG)
        {
            WorldPacket copy(packet);
            EnchantLogEvent ev;
            copy >> ev.Target.ReadAsPacked() >> ev.Caster.ReadAsPacked() >> ev.ItemId >> ev.EnchantId;
            Logs.push_back(ev);
        }
        else if (packet.GetOpcode() == SMSG_CAST_FAILED)
        {
            WorldPacket copy(packet);
            uint8 castCount = 0;
            CastFailedEvent ev;
            copy >> castCount >> ev.SpellId >> ev.Reason;
            ev.HasExtraBytes = copy.rpos() < copy.size();
            CastFails.push_back(ev);
        }
    }

    static void EnsureRegistered() { if (!Instance) Instance = new EnchantPacketCapture(); }
    static void Clear() { Logs.clear(); CastFails.clear(); }

    inline static EnchantPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<EnchantLogEvent> Logs;
    inline static std::vector<CastFailedEvent> CastFails;
};

ItemTemplate MakeItem(uint32 entry, uint32 itemClass, uint32 subClass, uint32 invType)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry; tmpl.Class = itemClass; tmpl.SubClass = subClass; tmpl.InventoryType = invType;
    tmpl.Quality = ITEM_QUALITY_EPIC; tmpl.Stackable = 1; tmpl.BuyCount = 1;
    tmpl.AllowableClass = -1; tmpl.AllowableRace = -1;
    return tmpl;
}

// Needs SpellItemEnchantment.dbc and SkillLine.dbc from the client data (AC_DATA_DIR, set in CI)
class EnchantmentAndDisenchantTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EnchantPacketCapture::EnsureRegistered();

        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            GTEST_SKIP() << "AC_DATA_DIR is not set";

        std::string const dbcDir = std::string(dataDir) + "/dbc/";
        if (!_enchantStorage.Load((dbcDir + "SpellItemEnchantment.dbc").c_str())
            || !_skillLineStorage.Load((dbcDir + "SkillLine.dbc").c_str()))
            GTEST_SKIP() << "no client data in " << dbcDir;

        for (uint32 id : { ENCHANT_SHARPENED, ENCHANT_INSTANT_POISON, ENCHANT_SOLID_STAMINA,
                           ENCHANT_STONESKIN_GARGOYLE, ENCHANT_FALLEN_CRUSADER })
        {
            sSpellItemEnchantmentStore.SetEntry(id, new SpellItemEnchantmentEntry(*_enchantStorage.AssertEntry(id)));
            _loadedEnchantIds.push_back(id);
        }
        for (uint32 id : { uint32(SKILL_RUNEFORGING), uint32(SKILL_ENCHANTING) })
        {
            sSkillLineStore.SetEntry(id, new SkillLineEntry(*_skillLineStorage.AssertEntry(id)));
            _loadedSkillIds.push_back(id);
        }

        _templates[0] = MakeItem(TEST_WEAPON_ENTRY, ITEM_CLASS_WEAPON, ITEM_SUBCLASS_WEAPON_SWORD2, INVTYPE_2HWEAPON);
        _templates[1] = MakeItem(
            TEST_CONVERTED_ENTRY, ITEM_CLASS_WEAPON, ITEM_SUBCLASS_WEAPON_SWORD2, INVTYPE_2HWEAPON);
        _templates[2] = MakeItem(TEST_DISENCHANT_ENTRY, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_CLOTH, INVTYPE_CHEST);
        _templates[2].Quality = ITEM_QUALITY_UNCOMMON;
        _templates[2].RequiredDisenchantSkill = 225;
        _templates[2].DisenchantID = 1;

        auto* store = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = store->size();
        if (store->size() <= TEST_DISENCHANT_ENTRY)
            store->resize(TEST_DISENCHANT_ENTRY + 1);

        for (ItemTemplate& tmpl : _templates)
            (*store)[tmpl.ItemId] = &tmpl;
        _templatesInstalled = true;

        _player = CreateTestPlayer(9701, "EnchantTester");
        _player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        _player->SetByteValue(UNIT_FIELD_BYTES_0, 1, MAX_CLASSES);
        _player->SetLevel(80);
        ObjectAccessor::AddObject<Player>(_player);
        _playerRegistered = true;

        EnchantPacketCapture::Session = _player->GetSession();
        EnchantPacketCapture::Clear();
        EnchantPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        EnchantPacketCapture::Capturing = false;
        EnchantPacketCapture::Session = nullptr;
        EnchantPacketCapture::Clear();

        if (_player)
        {
            _player->InterruptNonMeleeSpells(true);
            _player->m_Events.KillAllEvents(true);
            for (uint8 slot : _placedSlots)
                _player->RemoveItem(INVENTORY_SLOT_BAG_0, slot, false);

            _placedSlots.clear();
            if (_player->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START))
                _player->DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);

            if (_playerRegistered)
                ObjectAccessor::RemoveObject<Player>(_player);

            _playerRegistered = false;
        }
        _ownedItems.clear();
        if (_templatesInstalled)
        {
            auto* store = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            for (ItemTemplate const& tmpl : _templates)
                (*store)[tmpl.ItemId] = nullptr;
            store->resize(_oldTemplateSize);
            _templatesInstalled = false;
        }
        for (uint32 id : _loadedEnchantIds)
            sSpellItemEnchantmentStore.SetEntry(id, nullptr);

        _loadedEnchantIds.clear();
        for (uint32 id : _loadedSkillIds)
            sSkillLineStore.SetEntry(id, nullptr);

        _loadedSkillIds.clear();
        IntegrationTestFixture::TearDown();
    }

    Item* PlaceItem(uint32 entry, uint8 slot)
    {
        auto item = std::make_unique<Item>();
        EXPECT_TRUE(item->Create(static_cast<ObjectGuid::LowType>(100 + _ownedItems.size()), entry, _player));
        Item* raw = item.get();
        _ownedItems.push_back(std::move(item));
        _player->VisualizeItem(slot, raw);
        _placedSlots.push_back(slot);
        return raw;
    }

    DBCStorage<SpellItemEnchantmentEntry> _enchantStorage{ SpellItemEnchantmentfmt };
    DBCStorage<SkillLineEntry> _skillLineStorage{ SkillLinefmt };
    std::vector<uint32> _loadedEnchantIds, _loadedSkillIds;
    ItemTemplate _templates[3]{};
    size_t _oldTemplateSize = 0;
    bool _templatesInstalled = false, _playerRegistered = false;
    std::vector<std::unique_ptr<Item>> _ownedItems;
    std::vector<uint8> _placedSlots;
    TestPlayer* _player = nullptr;
};
} // namespace

TEST_F(EnchantmentAndDisenchantTest, RequiredSkillWithZeroRankBlocksWithoutSkillAndAllowsWithSkill)
{
    Item* weapon = PlaceItem(TEST_WEAPON_ENTRY, EQUIPMENT_SLOT_MAINHAND);
    weapon->SetEnchantment(PERM_ENCHANTMENT_SLOT, ENCHANT_STONESKIN_GARGOYLE, 0, 0);
    uint32 const visField = PLAYER_VISIBLE_ITEM_1_ENCHANTMENT + (EQUIPMENT_SLOT_MAINHAND * 2);

    _player->ApplyEnchantment(weapon, PERM_ENCHANTMENT_SLOT, true);
    EXPECT_EQ(_player->GetUInt16Value(visField, 0), 0u);

    // Learning or losing the skill updates the equipped weapon
    _player->SetSkill(SKILL_RUNEFORGING, 0, 1, 1);
    EXPECT_EQ(_player->GetUInt16Value(visField, 0), ENCHANT_STONESKIN_GARGOYLE);
    _player->SetSkill(SKILL_RUNEFORGING, 0, 0, 0);
    EXPECT_EQ(_player->GetUInt16Value(visField, 0), 0u);
}

TEST_F(EnchantmentAndDisenchantTest, CombatEnchantProcsOnlyWithRequiredSkill)
{
    auto* enchant = new SpellItemEnchantmentEntry(*_enchantStorage.AssertEntry(ENCHANT_FALLEN_CRUSADER));
    enchant->amount[0] = 100; // proc chance
    sSpellItemEnchantmentStore.SetEntry(ENCHANT_FALLEN_CRUSADER, enchant);
    sSpellMgr->SetSpellInfoForTest(SPELL_UNHOLY_STRENGTH, SpellInfoBuilder()
        .WithId(SPELL_UNHOLY_STRENGTH).WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY).BuildUnique().release());

    Item* weapon = PlaceItem(TEST_WEAPON_ENTRY, EQUIPMENT_SLOT_MAINHAND);
    weapon->SetEnchantment(PERM_ENCHANTMENT_SLOT, ENCHANT_FALLEN_CRUSADER, 0, 5);
    auto hit = [&]
    {
        _player->CastItemCombatSpell(_player, BASE_ATTACK, PROC_FLAG_TAKEN_DAMAGE, PROC_EX_NORMAL_HIT, weapon,
            weapon->GetTemplate());
        return weapon->GetEnchantmentCharges(PERM_ENCHANTMENT_SLOT); // a proc uses one charge
    };

    EXPECT_EQ(hit(), 5u);
    _player->SetSkill(SKILL_RUNEFORGING, 0, 1, 1);
    EXPECT_EQ(hit(), 4u);
    _player->SetSkill(SKILL_RUNEFORGING, 0, 0, 0);
    EXPECT_EQ(hit(), 4u);

    _player->m_Events.KillAllEvents(true);
    sSpellMgr->SetSpellInfoForTest(SPELL_UNHOLY_STRENGTH, nullptr);
}

TEST_F(EnchantmentAndDisenchantTest, ClearEnchantmentSendsEnchantRemovedLogForInspectedSlot)
{
    Item* weapon = PlaceItem(TEST_WEAPON_ENTRY, EQUIPMENT_SLOT_MAINHAND);
    weapon->SetEnchantment(TEMP_ENCHANTMENT_SLOT, ENCHANT_SHARPENED, 60000, 0, _player->GetGUID());
    EnchantPacketCapture::Clear();

    weapon->ClearEnchantment(TEMP_ENCHANTMENT_SLOT);
    ASSERT_EQ(EnchantPacketCapture::Logs.size(), 1u);
    EXPECT_EQ(EnchantPacketCapture::Logs[0].Target, _player->GetGUID());
    EXPECT_EQ(EnchantPacketCapture::Logs[0].Caster, ObjectGuid::Empty);
    EXPECT_EQ(EnchantPacketCapture::Logs[0].ItemId, TEST_WEAPON_ENTRY);
    EXPECT_EQ(EnchantPacketCapture::Logs[0].EnchantId, ENCHANT_SHARPENED);
    EXPECT_EQ(weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT), 0u);

    weapon->SetEnchantment(TEMP_ENCHANTMENT_SLOT, ENCHANT_SHARPENED, 60000, 0, _player->GetGUID());
    EnchantPacketCapture::Clear();
    weapon->SetEnchantment(TEMP_ENCHANTMENT_SLOT, ENCHANT_INSTANT_POISON, 60000, 0, _player->GetGUID());
    ASSERT_EQ(EnchantPacketCapture::Logs.size(), 2u);
    EXPECT_EQ(EnchantPacketCapture::Logs[0].Caster, ObjectGuid::Empty);
    EXPECT_EQ(EnchantPacketCapture::Logs[0].EnchantId, ENCHANT_SHARPENED);
    EXPECT_EQ(EnchantPacketCapture::Logs[1].Caster, _player->GetGUID());
    EXPECT_EQ(EnchantPacketCapture::Logs[1].EnchantId, ENCHANT_INSTANT_POISON);

    EnchantPacketCapture::Clear();
    weapon->SetEnchantment(PROP_ENCHANTMENT_SLOT_0, ENCHANT_SOLID_STAMINA, 0, 0);
    weapon->ClearEnchantment(PROP_ENCHANTMENT_SLOT_0);
    EXPECT_TRUE(EnchantPacketCapture::Logs.empty());

    _player->RemoveFromWorld();
    weapon->ClearEnchantment(TEMP_ENCHANTMENT_SLOT);
    EXPECT_TRUE(EnchantPacketCapture::Logs.empty());
}

TEST_F(EnchantmentAndDisenchantTest, EffectSummonChangeItemCopiesEnchantWithPlayerAsCaster)
{
    ItemPosCountVec dest;
    ASSERT_EQ(_player->CanStoreNewItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, dest, TEST_WEAPON_ENTRY, 1),
        EQUIP_ERR_OK);
    Item* staff = _player->StoreNewItem(dest, TEST_WEAPON_ENTRY, true);
    ASSERT_NE(staff, nullptr);
    staff->SetEnchantment(PERM_ENCHANTMENT_SLOT, ENCHANT_SOLID_STAMINA, 0, 0, _player->GetGUID());
    EnchantPacketCapture::Clear();

    std::unique_ptr<SpellInfo> changeSpell = SpellInfoBuilder()
        .WithId(SPELL_CHANGE_ITEM).WithEffect(EFFECT_0, SPELL_EFFECT_SUMMON_CHANGE_ITEM).BuildUnique();
    changeSpell->Effects[EFFECT_0].ItemType = TEST_CONVERTED_ENTRY;
    Spell spell(_player, changeSpell.get(), TRIGGERED_FULL_MASK);
    spell.m_CastItem = staff;
    spell.m_castItemGUID = staff->GetGUID();
    spell.HandleEffects(nullptr, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT);

    ASSERT_EQ(EnchantPacketCapture::Logs.size(), 1u);
    EXPECT_EQ(EnchantPacketCapture::Logs[0].Target, _player->GetGUID());
    EXPECT_EQ(EnchantPacketCapture::Logs[0].Caster, _player->GetGUID());
    EXPECT_EQ(EnchantPacketCapture::Logs[0].ItemId, TEST_CONVERTED_ENTRY);
    EXPECT_EQ(EnchantPacketCapture::Logs[0].EnchantId, ENCHANT_SOLID_STAMINA);
}

TEST_F(EnchantmentAndDisenchantTest, DisenchantErrorDependsOnSkillAndItem)
{
    _player->SetSkill(SKILL_ENCHANTING, 1, 100, 150);
    Item* armor = PlaceItem(TEST_DISENCHANT_ENTRY, INVENTORY_SLOT_ITEM_START);
    std::unique_ptr<SpellInfo> disenchantSpell = SpellInfoBuilder()
        .WithId(SPELL_DISENCHANT).WithEffect(EFFECT_0, SPELL_EFFECT_DISENCHANT).BuildUnique();
    disenchantSpell->Targets = TARGET_FLAG_ITEM;
    disenchantSpell->ExplicitTargetMask = TARGET_FLAG_ITEM;

    SpellCastTargets targets;
    targets.SetItemTarget(armor);
    auto* spell = new Spell(_player, disenchantSpell.get(), TRIGGERED_NONE);
    SpellCastResult const result = spell->prepare(&targets);
    _player->m_Events.Update(1);

    EXPECT_EQ(result, SPELL_FAILED_CANT_BE_DISENCHANTED_SKILL);
    ASSERT_EQ(EnchantPacketCapture::CastFails.size(), 1u);
    EXPECT_EQ(EnchantPacketCapture::CastFails[0].SpellId, SPELL_DISENCHANT);
    EXPECT_EQ(EnchantPacketCapture::CastFails[0].Reason, uint8(SPELL_FAILED_CANT_BE_DISENCHANTED_SKILL));
    EXPECT_FALSE(EnchantPacketCapture::CastFails[0].HasExtraBytes);

    // An item that can never be disenchanted does not ask for more skill
    _templates[2].DisenchantID = 0;
    EnchantPacketCapture::Clear();
    spell = new Spell(_player, disenchantSpell.get(), TRIGGERED_NONE);
    EXPECT_EQ(spell->prepare(&targets), SPELL_FAILED_CANT_BE_DISENCHANTED);
    _player->m_Events.Update(1);
}
