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
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "TestPlayer.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "IntegrationTestFixture.h"
#include <cstddef>
#include <gtest/gtest.h>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_MH_WEAPON_ENTRY           = 900701;
constexpr uint32 TEST_OH_WEAPON_ENTRY           = 900702;
constexpr uint32 TEST_EXTRA_ATTACK_WEAPON_ENTRY = 900703;
constexpr uint32 TEST_MH_PROC_SPELL             = 900711;
constexpr uint32 TEST_OH_PROC_SPELL             = 900712;
constexpr uint32 TEST_ENCHANT_SPELL             = 900713;
constexpr uint32 TEST_EXTRA_ATTACK_PROC_SPELL   = 900714;
constexpr uint32 TEST_COMBAT_ENCHANT            = 900721;

ItemTemplate MakeWeaponTemplate(uint32 entry, uint32 procSpellId)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_WEAPON;
    tmpl.SubClass = ITEM_SUBCLASS_WEAPON_SWORD;
    tmpl.InventoryType = INVTYPE_WEAPON;
    tmpl.Quality = ITEM_QUALITY_EPIC;
    tmpl.Stackable = 1;
    tmpl.BuyCount = 1;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.Spells[0].SpellId = procSpellId;
    tmpl.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_CHANCE_ON_HIT;
    tmpl.Spells[0].SpellPPMRate = 0.0f;
    return tmpl;
}

class WeaponProcChanceTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _templates[0] = MakeWeaponTemplate(TEST_MH_WEAPON_ENTRY, TEST_MH_PROC_SPELL);
        _templates[1] = MakeWeaponTemplate(TEST_OH_WEAPON_ENTRY, TEST_OH_PROC_SPELL);
        _templates[2] = MakeWeaponTemplate(TEST_EXTRA_ATTACK_WEAPON_ENTRY, TEST_EXTRA_ATTACK_PROC_SPELL);

        auto* store = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = store->size();
        if (store->size() <= TEST_EXTRA_ATTACK_WEAPON_ENTRY)
            store->resize(TEST_EXTRA_ATTACK_WEAPON_ENTRY + 1);

        for (ItemTemplate& tmpl : _templates)
            (*store)[tmpl.ItemId] = &tmpl;
        _templatesInstalled = true;

        _procDuration.Duration[0] = -1;
        _procDuration.Duration[1] = -1;
        _procDuration.Duration[2] = -1;

        for (uint32 spellId : { TEST_MH_PROC_SPELL, TEST_OH_PROC_SPELL })
        {
            std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
                .WithId(spellId)
                .WithProcChance(101)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
                .BuildUnique();
            info->DurationEntry = &_procDuration;
            sSpellMgr->SetSpellInfoForTest(spellId, info.release());
            _registeredSpells.push_back(spellId);
        }

        std::unique_ptr<SpellInfo> extraAttackInfo = SpellInfoBuilder()
            .WithId(TEST_EXTRA_ATTACK_PROC_SPELL)
            .WithProcChance(101)
            .WithEffect(EFFECT_0, SPELL_EFFECT_ADD_EXTRA_ATTACKS)
            .WithEffectBasePoints(EFFECT_0, 1)
            .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .BuildUnique();
        extraAttackInfo->DurationEntry = &_procDuration;
        sSpellMgr->SetSpellInfoForTest(TEST_EXTRA_ATTACK_PROC_SPELL, extraAttackInfo.release());
        _registeredSpells.push_back(TEST_EXTRA_ATTACK_PROC_SPELL);

        sSpellMgr->SetSpellInfoForTest(TEST_ENCHANT_SPELL, SpellInfoBuilder()
            .WithId(TEST_ENCHANT_SPELL)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .BuildUnique().release());
        _registeredSpells.push_back(TEST_ENCHANT_SPELL);

        auto* enchant = new SpellItemEnchantmentEntry{};
        enchant->ID = TEST_COMBAT_ENCHANT;
        enchant->type[0] = ITEM_ENCHANTMENT_TYPE_COMBAT_SPELL;
        enchant->amount[0] = 0;
        enchant->spellid[0] = TEST_ENCHANT_SPELL;
        sSpellItemEnchantmentStore.SetEntry(TEST_COMBAT_ENCHANT, enchant);
        _enchantInstalled = true;

        Tester = CreateTestPlayer(9711, "WeaponProcTester");
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Tester->SetLevel(80);
        ObjectAccessor::AddObject<Player>(Tester);
        _playerRegistered = true;
    }

    void TearDown() override
    {
        if (Tester)
        {
            Tester->RemoveAllAuras();
            Tester->InterruptNonMeleeSpells(true);
            Tester->m_Events.KillAllEvents(true);
            for (uint8 slot : _placedSlots)
                Tester->RemoveItem(INVENTORY_SLOT_BAG_0, slot, false);

            _placedSlots.clear();
            if (_playerRegistered)
                ObjectAccessor::RemoveObject<Player>(Tester);

            _playerRegistered = false;
        }

        _ownedItems.clear();

        if (_enchantInstalled)
        {
            sSpellItemEnchantmentStore.SetEntry(TEST_COMBAT_ENCHANT, nullptr);
            _enchantInstalled = false;
        }

        for (uint32 spellId : _registeredSpells)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        _registeredSpells.clear();

        if (_templatesInstalled)
        {
            auto* store = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            for (ItemTemplate const& tmpl : _templates)
                (*store)[tmpl.ItemId] = nullptr;
            store->resize(_oldTemplateSize);
            _templatesInstalled = false;
        }

        IntegrationTestFixture::TearDown();
    }

    Item* EquipTestWeapon(uint32 entry, uint8 slot)
    {
        auto item = std::make_unique<Item>();
        EXPECT_TRUE(item->Create(static_cast<ObjectGuid::LowType>(200 + _ownedItems.size()), entry, Tester));
        Item* raw = item.get();
        _ownedItems.push_back(std::move(item));
        Tester->VisualizeItem(slot, raw);
        _placedSlots.push_back(slot);
        return raw;
    }

    TestPlayer* Tester = nullptr;

private:
    ItemTemplate _templates[3]{};
    SpellDurationEntry _procDuration{};
    std::size_t _oldTemplateSize = 0;
    bool _templatesInstalled = false;
    bool _enchantInstalled = false;
    bool _playerRegistered = false;
    std::vector<uint32> _registeredSpells;
    std::vector<std::unique_ptr<Item>> _ownedItems;
    std::vector<uint8> _placedSlots;
};
} // namespace

TEST_F(WeaponProcChanceTest, MainHandAndOffHandProcChanceIgnoreSwingTimers)
{
    Tester->SetAttackTime(BASE_ATTACK, 2400);
    Tester->SetAttackTime(OFF_ATTACK, 1800);
    EquipTestWeapon(TEST_MH_WEAPON_ENTRY, EQUIPMENT_SLOT_MAINHAND);
    EquipTestWeapon(TEST_OH_WEAPON_ENTRY, EQUIPMENT_SLOT_OFFHAND);

    Tester->resetAttackTimer(BASE_ATTACK);
    Tester->resetAttackTimer(OFF_ATTACK);
    ASSERT_FALSE(Tester->isAttackReady(BASE_ATTACK));
    ASSERT_FALSE(Tester->isAttackReady(OFF_ATTACK));

    EXPECT_FLOAT_EQ(Tester->GetWeaponProcChance(BASE_ATTACK), 2400.0f * 1.8f / 1000.0f);
    EXPECT_FLOAT_EQ(Tester->GetWeaponProcChance(OFF_ATTACK), 1800.0f * 1.6f / 1000.0f);
    EXPECT_FLOAT_EQ(Tester->GetWeaponProcChance(RANGED_ATTACK), 0.0f);

    // Ready main-hand swing timer must not hijack off-hand or ranged proc chance
    Tester->setAttackTimer(BASE_ATTACK, 0);
    ASSERT_TRUE(Tester->isAttackReady(BASE_ATTACK));
    EXPECT_FLOAT_EQ(Tester->GetWeaponProcChance(OFF_ATTACK), 1800.0f * 1.6f / 1000.0f);
    EXPECT_FLOAT_EQ(Tester->GetWeaponProcChance(RANGED_ATTACK), 0.0f);

    // Without an off-hand weapon, off-hand proc chance is zero
    Tester->RemoveItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND, false);
    EXPECT_FLOAT_EQ(Tester->GetWeaponProcChance(OFF_ATTACK), 0.0f);
}

TEST_F(WeaponProcChanceTest, ChanceOnHitWeaponProcsWhileSwingTimerIsCoolingDown)
{
    Item* mainHand = EquipTestWeapon(TEST_MH_WEAPON_ENTRY, EQUIPMENT_SLOT_MAINHAND);
    Item* offHand = EquipTestWeapon(TEST_OH_WEAPON_ENTRY, EQUIPMENT_SLOT_OFFHAND);

    // Attack times high enough that GetWeaponProcChance exceeds 100% for a deterministic roll
    Tester->SetAttackTime(BASE_ATTACK, 60000);
    Tester->SetAttackTime(OFF_ATTACK, 70000);
    Tester->resetAttackTimer(BASE_ATTACK);
    Tester->resetAttackTimer(OFF_ATTACK);
    ASSERT_FALSE(Tester->isAttackReady(BASE_ATTACK));
    ASSERT_FALSE(Tester->isAttackReady(OFF_ATTACK));

    Tester->CastItemCombatSpell(Tester, BASE_ATTACK, PROC_FLAG_TAKEN_DAMAGE, PROC_EX_NORMAL_HIT, mainHand,
        mainHand->GetTemplate());
    EXPECT_TRUE(Tester->HasAura(TEST_MH_PROC_SPELL));

    Tester->CastItemCombatSpell(Tester, OFF_ATTACK, PROC_FLAG_TAKEN_DAMAGE, PROC_EX_NORMAL_HIT, offHand,
        offHand->GetTemplate());
    EXPECT_TRUE(Tester->HasAura(TEST_OH_PROC_SPELL));
}

TEST_F(WeaponProcChanceTest, CombatEnchantWithFallbackChanceProcsWhileSwingTimerIsCoolingDown)
{
    Item* mainHand = EquipTestWeapon(TEST_MH_WEAPON_ENTRY, EQUIPMENT_SLOT_MAINHAND);
    Item* offHand = EquipTestWeapon(TEST_OH_WEAPON_ENTRY, EQUIPMENT_SLOT_OFFHAND);
    mainHand->SetEnchantment(PERM_ENCHANTMENT_SLOT, TEST_COMBAT_ENCHANT, 0, 5);
    offHand->SetEnchantment(PERM_ENCHANTMENT_SLOT, TEST_COMBAT_ENCHANT, 0, 5);

    Tester->SetAttackTime(BASE_ATTACK, 60000);
    Tester->SetAttackTime(OFF_ATTACK, 70000);
    Tester->resetAttackTimer(BASE_ATTACK);
    Tester->resetAttackTimer(OFF_ATTACK);
    ASSERT_FALSE(Tester->isAttackReady(BASE_ATTACK));
    ASSERT_FALSE(Tester->isAttackReady(OFF_ATTACK));

    Tester->CastItemCombatSpell(Tester, BASE_ATTACK, PROC_FLAG_TAKEN_DAMAGE, PROC_EX_NORMAL_HIT, mainHand,
        mainHand->GetTemplate());
    EXPECT_EQ(mainHand->GetEnchantmentCharges(PERM_ENCHANTMENT_SLOT), 4u);

    Tester->CastItemCombatSpell(Tester, OFF_ATTACK, PROC_FLAG_TAKEN_DAMAGE, PROC_EX_NORMAL_HIT, offHand,
        offHand->GetTemplate());
    EXPECT_EQ(offHand->GetEnchantmentCharges(PERM_ENCHANTMENT_SLOT), 4u);
}

TEST_F(WeaponProcChanceTest, ExtraAttackWeaponProcDoesNotChainFromItsOwnExtraAttack)
{
    Item* mainHand = EquipTestWeapon(TEST_EXTRA_ATTACK_WEAPON_ENTRY, EQUIPMENT_SLOT_MAINHAND);

    Tester->SetAttackTime(BASE_ATTACK, 60000);
    Tester->setAttackTimer(BASE_ATTACK, 0);
    ASSERT_TRUE(Tester->isAttackReady(BASE_ATTACK));

    Tester->SetLastExtraAttackSpell(TEST_EXTRA_ATTACK_PROC_SPELL);
    Tester->CastItemCombatSpell(Tester, BASE_ATTACK, PROC_FLAG_TAKEN_DAMAGE, PROC_EX_NORMAL_HIT, mainHand,
        mainHand->GetTemplate());
    EXPECT_FALSE(Tester->HasAura(TEST_EXTRA_ATTACK_PROC_SPELL));

    Tester->SetLastExtraAttackSpell(0);
    Tester->CastItemCombatSpell(Tester, BASE_ATTACK, PROC_FLAG_TAKEN_DAMAGE, PROC_EX_NORMAL_HIT, mainHand,
        mainHand->GetTemplate());
    EXPECT_TRUE(Tester->HasAura(TEST_EXTRA_ATTACK_PROC_SPELL));
}
