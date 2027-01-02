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

// Game headers before IntegrationTestFixture.h (its using namespace testing clashes with Field/Optional).
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "TestPlayer.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "IntegrationTestFixture.h"
#include <cstddef>
#include <cstring>
#include <gtest/gtest.h>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_DW_TWOHAND_A        = 904601;
constexpr uint32 TEST_DW_TWOHAND_B        = 904602;
constexpr uint32 TEST_DW_SWORD_A          = 904603;
constexpr uint32 TEST_DW_SWORD_B          = 904604;
constexpr uint32 TEST_DW_AXE_A            = 904605;
constexpr uint32 TEST_DW_AXE_B            = 904606;
constexpr uint32 SPELL_TITANS_GRIP_MOD    = 49152;
constexpr uint32 TEST_SWORD_EXPERTISE_ID  = 904611;
constexpr uint32 TEST_AXE_CRIT_ID         = 904612;

uint16 Pos(uint8 bag, uint8 slot)
{
    return uint16((bag << 8) | slot);
}

ItemTemplate MakeWeaponTemplate(uint32 entry, uint32 subClass, uint32 invType)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_WEAPON;
    tmpl.SubClass = subClass;
    tmpl.InventoryType = invType;
    tmpl.Quality = ITEM_QUALITY_RARE;
    tmpl.Stackable = 1;
    tmpl.Delay = 2600;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.Bonding = NO_BIND;
    return tmpl;
}

class DestroyedWeaponStatsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        EnsureSkills();

        _twoHandA = MakeWeaponTemplate(TEST_DW_TWOHAND_A, ITEM_SUBCLASS_WEAPON_SWORD2, INVTYPE_2HWEAPON);
        _twoHandB = MakeWeaponTemplate(TEST_DW_TWOHAND_B, ITEM_SUBCLASS_WEAPON_SWORD2, INVTYPE_2HWEAPON);
        _swordA = MakeWeaponTemplate(TEST_DW_SWORD_A, ITEM_SUBCLASS_WEAPON_SWORD, INVTYPE_WEAPON);
        _swordB = MakeWeaponTemplate(TEST_DW_SWORD_B, ITEM_SUBCLASS_WEAPON_SWORD, INVTYPE_WEAPON);
        _axeA = MakeWeaponTemplate(TEST_DW_AXE_A, ITEM_SUBCLASS_WEAPON_AXE, INVTYPE_WEAPON);
        _axeB = MakeWeaponTemplate(TEST_DW_AXE_B, ITEM_SUBCLASS_WEAPON_AXE, INVTYPE_WEAPON);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_DW_AXE_B)
            templates->resize(TEST_DW_AXE_B + 1);

        (*templates)[TEST_DW_TWOHAND_A] = &_twoHandA;
        (*templates)[TEST_DW_TWOHAND_B] = &_twoHandB;
        (*templates)[TEST_DW_SWORD_A] = &_swordA;
        (*templates)[TEST_DW_SWORD_B] = &_swordB;
        (*templates)[TEST_DW_AXE_A] = &_axeA;
        (*templates)[TEST_DW_AXE_B] = &_axeB;

        _permanentDuration.Duration[0] = -1;
        _permanentDuration.Duration[1] = -1;
        _permanentDuration.Duration[2] = -1;

        Tester = CreateTestPlayer(9849, "DestroyedWeaponTester");
        Tester->SetName("DestroyedWeaponTester");
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 3, POWER_RAGE);
        Tester->SetLevel(80);
        Tester->SetCanDualWield(true);
        Tester->SetCanModifyStats(true);
        Tester->SetSkill(SKILL_UNARMED, 1, 400, 400);
        Tester->SetSkill(SKILL_SWORDS, 1, 400, 400);
        Tester->SetSkill(SKILL_2H_SWORDS, 1, 400, 400);
        Tester->SetSkill(SKILL_AXES, 1, 400, 400);
        ObjectAccessor::AddObject<Player>(Tester);
    }

    void TearDown() override
    {
        if (Tester)
        {
            Tester->RemoveAllAuras();
            ObjectAccessor::RemoveObject<Player>(Tester);
        }

        _ownedSpells.clear();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 entry = TEST_DW_TWOHAND_A; entry <= TEST_DW_AXE_B; ++entry)
            (*templates)[entry] = nullptr;

        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();

        for (uint32 skill : _addedSkills)
            sSkillLineStore.SetEntry(skill, nullptr);

        _addedSkills.clear();
    }

    Aura* EquipDualTwoHandersWithTitansGrip()
    {
        Tester->SetCanTitanGrip(true);

        std::unique_ptr<SpellInfo> tgSpell = SpellInfoBuilder()
            .WithId(SPELL_TITANS_GRIP_MOD)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE)
            .WithEffectBasePoints(EFFECT_0, 0)
            .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_NORMAL)
            .BuildUnique();
        tgSpell->DurationEntry = &_permanentDuration;
        SpellInfo const* spellPtr = tgSpell.get();
        _ownedSpells.push_back(std::move(tgSpell));

        Aura* tgAura = Tester->AddAura(spellPtr, MAX_EFFECT_MASK, Tester);
        if (!tgAura)
            return nullptr;

        Item* mh = Item::CreateItem(TEST_DW_TWOHAND_A, 1, Tester);
        Item* oh = Item::CreateItem(TEST_DW_TWOHAND_B, 1, Tester);
        if (!mh || !oh)
            return nullptr;

        if (!Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), mh, true))
            return nullptr;

        if (!Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), oh, true))
            return nullptr;

        Tester->UpdateTitansGrip();
        return tgAura;
    }

    Item* EquipDualSwordsWithExpertise()
    {
        Item* mh = Item::CreateItem(TEST_DW_SWORD_A, 1, Tester);
        Item* oh = Item::CreateItem(TEST_DW_SWORD_B, 1, Tester);
        if (!mh || !oh)
            return nullptr;

        if (!Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), mh, true))
            return nullptr;

        if (!Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), oh, true))
            return nullptr;

        std::unique_ptr<SpellInfo> swordSpec = SpellInfoBuilder()
            .WithId(TEST_SWORD_EXPERTISE_ID)
            .WithAttributes(SPELL_ATTR0_PASSIVE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_EXPERTISE)
            .WithEffectBasePoints(EFFECT_0, 3)
            .BuildUnique();
        swordSpec->DurationEntry = &_permanentDuration;
        swordSpec->EquippedItemClass = ITEM_CLASS_WEAPON;
        swordSpec->EquippedItemSubClassMask =
            (1 << ITEM_SUBCLASS_WEAPON_SWORD) | (1 << ITEM_SUBCLASS_WEAPON_SWORD2);
        SpellInfo const* spellPtr = swordSpec.get();
        _ownedSpells.push_back(std::move(swordSpec));

        return Tester->AddAura(spellPtr, MAX_EFFECT_MASK, Tester) ? mh : nullptr;
    }

    Item* EquipDualAxesWithWeaponCrit()
    {
        Item* mh = Item::CreateItem(TEST_DW_AXE_A, 1, Tester);
        Item* oh = Item::CreateItem(TEST_DW_AXE_B, 1, Tester);
        if (!mh || !oh)
            return nullptr;

        if (!Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), mh, true))
            return nullptr;

        if (!Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), oh, true))
            return nullptr;

        std::unique_ptr<SpellInfo> axeCrit = SpellInfoBuilder()
            .WithId(TEST_AXE_CRIT_ID)
            .WithAttributes(SPELL_ATTR0_PASSIVE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_WEAPON_CRIT_PERCENT)
            .WithEffectBasePoints(EFFECT_0, 5)
            .BuildUnique();
        axeCrit->DurationEntry = &_permanentDuration;
        axeCrit->EquippedItemClass = ITEM_CLASS_WEAPON;
        axeCrit->EquippedItemSubClassMask = 1 << ITEM_SUBCLASS_WEAPON_AXE;
        SpellInfo const* spellPtr = axeCrit.get();
        _ownedSpells.push_back(std::move(axeCrit));

        return Tester->AddAura(spellPtr, MAX_EFFECT_MASK, Tester) ? mh : nullptr;
    }

    TestPlayer* Tester = nullptr;

private:
    void EnsureSkills()
    {
        for (uint32 skill : { SKILL_UNARMED, SKILL_SWORDS, SKILL_2H_SWORDS, SKILL_AXES })
        {
            if (!sSkillLineStore.LookupEntry(skill))
            {
                auto* entry = new SkillLineEntry();
                std::memset(entry, 0, sizeof(SkillLineEntry));
                entry->id = skill;
                sSkillLineStore.SetEntry(skill, entry);
                _addedSkills.push_back(skill);
            }
        }
    }

    SpellDurationEntry _permanentDuration{};
    std::vector<std::unique_ptr<SpellInfo>> _ownedSpells;
    ItemTemplate _twoHandA{};
    ItemTemplate _twoHandB{};
    ItemTemplate _swordA{};
    ItemTemplate _swordB{};
    ItemTemplate _axeA{};
    ItemTemplate _axeB{};
    std::size_t _oldTemplateSize = 0;
    std::vector<uint32> _addedSkills;
};
}

TEST_F(DestroyedWeaponStatsTest, DestroyMainHandTwoHanderClearsTitansGripPenalty)
{
    Aura* tgAura = EquipDualTwoHandersWithTitansGrip();
    ASSERT_NE(tgAura, nullptr);
    ASSERT_NE(tgAura->GetEffect(EFFECT_0), nullptr);
    ASSERT_EQ(tgAura->GetEffect(EFFECT_0)->GetAmount(), -10);
    ASSERT_FLOAT_EQ(Tester->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT), 0.9f);

    Tester->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, true);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), nullptr);
    EXPECT_EQ(tgAura->GetEffect(EFFECT_0)->GetAmount(), 0);
    EXPECT_FLOAT_EQ(Tester->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT), 1.0f);
}

TEST_F(DestroyedWeaponStatsTest, DestroyOffHandTwoHanderClearsTitansGripPenalty)
{
    Aura* tgAura = EquipDualTwoHandersWithTitansGrip();
    ASSERT_NE(tgAura, nullptr);
    ASSERT_NE(tgAura->GetEffect(EFFECT_0), nullptr);
    ASSERT_EQ(tgAura->GetEffect(EFFECT_0)->GetAmount(), -10);
    ASSERT_FLOAT_EQ(Tester->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT), 0.9f);

    Tester->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND, true);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), nullptr);
    EXPECT_EQ(tgAura->GetEffect(EFFECT_0)->GetAmount(), 0);
    EXPECT_FLOAT_EQ(Tester->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT), 1.0f);
}

TEST_F(DestroyedWeaponStatsTest, DestroyMainHandDualSwordClearsMainHandExpertise)
{
    ASSERT_NE(EquipDualSwordsWithExpertise(), nullptr);
    ASSERT_EQ(Tester->GetUInt32Value(PLAYER_EXPERTISE), 3u);
    ASSERT_EQ(Tester->GetUInt32Value(PLAYER_OFFHAND_EXPERTISE), 3u);

    Tester->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, true);

    EXPECT_EQ(Tester->GetUInt32Value(PLAYER_EXPERTISE), 0u);
    EXPECT_EQ(Tester->GetUInt32Value(PLAYER_OFFHAND_EXPERTISE), 3u);
}

TEST_F(DestroyedWeaponStatsTest, DestroyMainHandDualAxeClearsMainHandWeaponCrit)
{
    ASSERT_NE(EquipDualAxesWithWeaponCrit(), nullptr);
    ASSERT_FLOAT_EQ(Tester->GetBaseModValue(CRIT_PERCENTAGE, FLAT_MOD), 5.0f);
    ASSERT_FLOAT_EQ(Tester->GetBaseModValue(OFFHAND_CRIT_PERCENTAGE, FLAT_MOD), 5.0f);
    float const shownCrit = Tester->GetFloatValue(PLAYER_CRIT_PERCENTAGE);

    Tester->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, true);

    EXPECT_FLOAT_EQ(Tester->GetBaseModValue(CRIT_PERCENTAGE, FLAT_MOD), 0.0f);
    EXPECT_LT(Tester->GetFloatValue(PLAYER_CRIT_PERCENTAGE), shownCrit);
    EXPECT_FLOAT_EQ(Tester->GetBaseModValue(OFFHAND_CRIT_PERCENTAGE, FLAT_MOD), 5.0f);
}

TEST_F(DestroyedWeaponStatsTest, RemoveMainHandDualAxeClearsMainHandWeaponCrit)
{
    Item* mh = EquipDualAxesWithWeaponCrit();
    ASSERT_NE(mh, nullptr);
    ASSERT_FLOAT_EQ(Tester->GetBaseModValue(CRIT_PERCENTAGE, FLAT_MOD), 5.0f);
    float const shownCrit = Tester->GetFloatValue(PLAYER_CRIT_PERCENTAGE);

    Tester->RemoveItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, true);

    EXPECT_FLOAT_EQ(Tester->GetBaseModValue(CRIT_PERCENTAGE, FLAT_MOD), 0.0f);
    EXPECT_LT(Tester->GetFloatValue(PLAYER_CRIT_PERCENTAGE), shownCrit);
    EXPECT_FLOAT_EQ(Tester->GetBaseModValue(OFFHAND_CRIT_PERCENTAGE, FLAT_MOD), 5.0f);

    mh->RemoveFromUpdateQueueOf(Tester);
    if (mh->IsInWorld())
        mh->RemoveFromWorld();

    delete mh;
}
