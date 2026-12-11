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

#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "SpellHistory.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_ITEM_ID = 99201;
constexpr uint32 TEST_SPELL_ID = 99202;

struct Durations
{
    int32 Cooldown = -2;
    uint32 CategoryId = 0;
    int32 CategoryCooldown = -2;
};

class ItemCooldownDurationsTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        _spell = SpellInfoBuilder().WithId(TEST_SPELL_ID).BuildUnique();
        _item.ItemId = TEST_ITEM_ID;
        _item.Spells[0].SpellId = TEST_SPELL_ID;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_ITEM_ID)
            templates->resize(TEST_ITEM_ID + 1);
        _oldTemplate = (*templates)[TEST_ITEM_ID];
        (*templates)[TEST_ITEM_ID] = &_item;
    }

    void TearDown() override
    {
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_ITEM_ID] = _oldTemplate;
        templates->resize(_oldTemplateSize);
    }

    void SetSpell(int32 recoveryTime, uint32 categoryId, int32 categoryRecoveryTime)
    {
        _category.Id = categoryId;
        _spell->CategoryEntry = categoryId ? &_category : nullptr;
        _spell->RecoveryTime = recoveryTime;
        _spell->CategoryRecoveryTime = categoryRecoveryTime;
    }

    void SetItem(int32 cooldown, uint32 categoryId, int32 categoryCooldown)
    {
        _item.Spells[0].SpellCooldown = cooldown;
        _item.Spells[0].SpellCategory = categoryId;
        _item.Spells[0].SpellCategoryCooldown = categoryCooldown;
    }

    Durations Get(uint32 itemId = TEST_ITEM_ID) const
    {
        Durations d;
        SpellHistory::GetCooldownDurations(_spell.get(), itemId, &d.Cooldown, &d.CategoryId, &d.CategoryCooldown);
        return d;
    }

    std::unique_ptr<SpellInfo> _spell;
    SpellCategoryEntry _category{};
    ItemTemplate _item{};
    ItemTemplate* _oldTemplate = nullptr;
    std::size_t _oldTemplateSize = 0;
};
}

// The client takes each of the three values on its own from the spell when the item leaves it unset
TEST_F(ItemCooldownDurationsTest, ItemCategoryZeroUsesSpellCategory)
{
    SetSpell(0, 11, 60000);
    SetItem(0, 0, 1000);

    Durations d = Get();
    EXPECT_EQ(d.Cooldown, 0);
    EXPECT_EQ(d.CategoryId, 11u);
    EXPECT_EQ(d.CategoryCooldown, 1000);
}

TEST_F(ItemCooldownDurationsTest, NegativeItemCategoryCooldownUsesSpellCategoryCooldown)
{
    SetSpell(0, 99, 1000);
    SetItem(6000, 0, -1);

    Durations d = Get();
    EXPECT_EQ(d.Cooldown, 6000);
    EXPECT_EQ(d.CategoryId, 99u);
    EXPECT_EQ(d.CategoryCooldown, 1000);
}

TEST_F(ItemCooldownDurationsTest, NegativeItemCooldownUsesSpellRecoveryTime)
{
    SetSpell(30000, 4, 120000);
    SetItem(-1, 0, 60000);

    Durations d = Get();
    EXPECT_EQ(d.Cooldown, 30000);
    EXPECT_EQ(d.CategoryId, 4u);
    EXPECT_EQ(d.CategoryCooldown, 60000);
}

// Energy Cloak: item (3600000, 0, 180000), spell 5405 in category 100 (the mana gems)
TEST_F(ItemCooldownDurationsTest, EnergyCloakSharesTheSpellCategory)
{
    SetSpell(0, 100, 120000);
    SetItem(3600000, 0, 180000);

    Durations d = Get();
    EXPECT_EQ(d.Cooldown, 3600000);
    EXPECT_EQ(d.CategoryId, 100u);
    EXPECT_EQ(d.CategoryCooldown, 180000);
}

TEST_F(ItemCooldownDurationsTest, ItemCategoryKeptWhenBothCooldownsUnset)
{
    SetSpell(1500, 0, 0);
    SetItem(-1, 330, -1);

    Durations d = Get();
    EXPECT_EQ(d.Cooldown, 1500);
    EXPECT_EQ(d.CategoryId, 330u);
    EXPECT_EQ(d.CategoryCooldown, 0);
}

TEST_F(ItemCooldownDurationsTest, ItemValuesWinWhenSet)
{
    SetSpell(1000, 11, 2000);
    SetItem(5000, 30, 7000);

    Durations d = Get();
    EXPECT_EQ(d.Cooldown, 5000);
    EXPECT_EQ(d.CategoryId, 30u);
    EXPECT_EQ(d.CategoryCooldown, 7000);
}

TEST_F(ItemCooldownDurationsTest, AllUnsetUsesSpellValues)
{
    SetSpell(1000, 11, 2000);
    SetItem(-1, 0, -1);

    Durations d = Get();
    EXPECT_EQ(d.Cooldown, 1000);
    EXPECT_EQ(d.CategoryId, 11u);
    EXPECT_EQ(d.CategoryCooldown, 2000);
}

TEST_F(ItemCooldownDurationsTest, SpellCastWithoutItemUsesSpellValues)
{
    SetSpell(1000, 11, 2000);
    SetItem(5000, 30, 7000);

    Durations d = Get(0);
    EXPECT_EQ(d.Cooldown, 1000);
    EXPECT_EQ(d.CategoryId, 11u);
    EXPECT_EQ(d.CategoryCooldown, 2000);
}
