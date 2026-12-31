/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by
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

#include "LootMgr.h"
#include "ObjectGuid.h"
#include "gtest/gtest.h"

namespace
{
class TestLootValidatorRef : public LootValidatorRef
{
public:
    void targetObjectBuildLink() override
    {
        getTarget()->addLootValidatorRef(this);
    }
};

LootItem MakeSimpleItem(uint32 itemId, bool underThreshold = false, bool freeForAll = false)
{
    LootItem item;
    item.itemid = itemId;
    item.itemIndex = 0;
    item.randomSuffix = 0;
    item.randomPropertyId = 0;
    item.count = 1;
    item.is_looted = false;
    item.is_blocked = false;
    item.freeforall = freeForAll;
    item.is_underthreshold = underThreshold;
    item.is_counted = !freeForAll;
    item.needs_quest = false;
    item.follow_loot_rules = false;
    item.groupid = 0;
    return item;
}
} // namespace

TEST(LootStorageTest, DefaultConstructedHasNoLootingStateOrVectorCapacity)
{
    Loot loot;

    EXPECT_FALSE(loot.HasLootingState());
    EXPECT_EQ(loot.items.capacity(), 0u);
    EXPECT_EQ(loot.quest_items.capacity(), 0u);
    EXPECT_TRUE(loot.empty());
    EXPECT_TRUE(loot.isLooted());
    EXPECT_EQ(loot.gold, 0u);
    EXPECT_EQ(loot.unlootedCount, 0u);
    EXPECT_EQ(loot.loot_type, LOOT_NONE);
    EXPECT_FALSE(loot.FinishedByRoll);
    EXPECT_FLOAT_EQ(loot.professionDropRate, 1.0f);

    EXPECT_TRUE(loot.GetPlayerQuestItems().empty());
    EXPECT_TRUE(loot.GetPlayerFFAItems().empty());
    EXPECT_TRUE(loot.GetPlayerNonQuestNonFFAConditionalItems().empty());
    EXPECT_FALSE(loot.HasLootingState());

    ObjectGuid const playerGuid = ObjectGuid::Create<HighGuid::Player>(42);
    EXPECT_FALSE(loot.HasLooter(playerGuid));
    EXPECT_FALSE(loot.HasOpenWindow());
    EXPECT_FALSE(loot.IsRolledFor(0));
    EXPECT_EQ(loot.GetSlotFor(0, playerGuid), 0u);
    EXPECT_EQ(loot.GetSlotFor(3, playerGuid), 3u);
    EXPECT_FALSE(loot.HasLootingState());
}

TEST(LootStorageTest, ColdMutatorsOnUnallocatedLootDoNotAllocate)
{
    Loot loot;
    ObjectGuid const playerGuid = ObjectGuid::Create<HighGuid::Player>(100);

    loot.RemoveLooter(playerGuid);
    loot.NotifyItemRemoved(0);
    loot.NotifyMoneyRemoved();
    loot.NotifyQuestItemRemoved(0);
    loot.clear();
    loot.clear();

    EXPECT_FALSE(loot.HasLootingState());
    EXPECT_EQ(loot.items.capacity(), 0u);
    EXPECT_EQ(loot.quest_items.capacity(), 0u);
}

TEST(LootStorageTest, LooterTrackingAllocatesLazilyAndClearsOnReset)
{
    Loot loot;
    ObjectGuid const playerA = ObjectGuid::Create<HighGuid::Player>(101);
    ObjectGuid const playerB = ObjectGuid::Create<HighGuid::Player>(102);

    EXPECT_FALSE(loot.HasLootingState());

    loot.AddLooter(playerA);
    EXPECT_TRUE(loot.HasLootingState());
    EXPECT_TRUE(loot.HasLooter(playerA));
    EXPECT_FALSE(loot.HasLooter(playerB));

    loot.AddLooter(playerB);
    EXPECT_TRUE(loot.HasLooter(playerA));
    EXPECT_TRUE(loot.HasLooter(playerB));

    loot.RemoveLooter(playerA);
    EXPECT_FALSE(loot.HasLooter(playerA));
    EXPECT_TRUE(loot.HasLooter(playerB));

    loot.clear();
    EXPECT_FALSE(loot.HasLootingState());
    EXPECT_FALSE(loot.HasLooter(playerA));
    EXPECT_FALSE(loot.HasLooter(playerB));

    // Re-adding after clear allocates cleanly again
    loot.AddLooter(playerA);
    EXPECT_TRUE(loot.HasLootingState());
    EXPECT_TRUE(loot.HasLooter(playerA));
}

TEST(LootStorageTest, ValidatorRefInvalidatedOnClearAndDestruction)
{
    TestLootValidatorRef refA;
    TestLootValidatorRef refB;

    {
        Loot loot;
        EXPECT_FALSE(loot.HasLootingState());

        refA.link(&loot, &refA);
        EXPECT_TRUE(loot.HasLootingState());
        EXPECT_TRUE(refA.isValid());
        EXPECT_EQ(refA.getTarget(), &loot);

        loot.clear();
        EXPECT_FALSE(loot.HasLootingState());
        EXPECT_FALSE(refA.isValid());
        EXPECT_EQ(refA.getTarget(), nullptr);

        // Re-link after clear, then verify destructor invalidates without explicit clear()
        refB.link(&loot, &refB);
        EXPECT_TRUE(loot.HasLootingState());
        EXPECT_TRUE(refB.isValid());
    }

    EXPECT_FALSE(refB.isValid());
    EXPECT_EQ(refB.getTarget(), nullptr);
}

TEST(LootStorageTest, ClearReleasesVectorBuffersAndPreservesSourceIdentity)
{
    Loot loot(500);
    ObjectGuid const ownerGuid = ObjectGuid::Create<HighGuid::Player>(201);
    ObjectGuid const containerGuid = ObjectGuid::Create<HighGuid::Item>(202);
    ObjectGuid const sourceGuid = ObjectGuid::Create<HighGuid::Unit>(1000, 203);
    ObjectGuid const rrGuid = ObjectGuid::Create<HighGuid::Player>(204);

    loot.lootOwnerGUID = ownerGuid;
    loot.containerGUID = containerGuid;
    loot.sourceWorldObjectGUID = sourceGuid;
    loot.roundRobinPlayer = rrGuid;
    loot.loot_type = LOOT_CORPSE;
    loot.FinishedByRoll = true;
    loot.professionDropRate = 2.5f;
    loot.unlootedCount = 2;
    loot.items.push_back(MakeSimpleItem(12345));
    loot.quest_items.push_back(MakeSimpleItem(23456));
    loot.AddLooter(ownerGuid);

    EXPECT_GT(loot.items.capacity(), 0u);
    EXPECT_GT(loot.quest_items.capacity(), 0u);
    EXPECT_TRUE(loot.HasLootingState());
    EXPECT_FALSE(loot.empty());
    EXPECT_FALSE(loot.isLooted());

    loot.clear();

    EXPECT_FALSE(loot.HasLootingState());
    EXPECT_TRUE(loot.items.empty());
    EXPECT_EQ(loot.items.capacity(), 0u);
    EXPECT_TRUE(loot.quest_items.empty());
    EXPECT_EQ(loot.quest_items.capacity(), 0u);
    EXPECT_EQ(loot.gold, 0u);
    EXPECT_EQ(loot.unlootedCount, 0u);
    EXPECT_FALSE(loot.roundRobinPlayer);
    EXPECT_EQ(loot.loot_type, LOOT_NONE);
    EXPECT_FALSE(loot.FinishedByRoll);
    EXPECT_FLOAT_EQ(loot.professionDropRate, 1.0f);
    EXPECT_TRUE(loot.empty());
    EXPECT_TRUE(loot.isLooted());

    // Identity fields set on the owning entity must survive clear()
    EXPECT_EQ(loot.lootOwnerGUID, ownerGuid);
    EXPECT_EQ(loot.containerGUID, containerGuid);
    EXPECT_EQ(loot.sourceWorldObjectGUID, sourceGuid);
}

TEST(LootStorageTest, ItemHelpersWorkWithoutAllocatedLootingState)
{
    Loot loot;
    loot.items.push_back(MakeSimpleItem(10001, true, false));
    loot.items.push_back(MakeSimpleItem(10002, false, false));
    loot.unlootedCount = 2;

    EXPECT_FALSE(loot.HasLootingState());
    EXPECT_TRUE(loot.hasItemForAll());
    EXPECT_TRUE(loot.hasOverThresholdItem());

    loot.LowerUnlootedCount(loot.items[0]);
    EXPECT_EQ(loot.unlootedCount, 1u);

    loot.items[1].is_looted = true;
    loot.LowerUnlootedCount(loot.items[1]);
    EXPECT_EQ(loot.unlootedCount, 0u);
    EXPECT_FALSE(loot.hasOverThresholdItem());
    EXPECT_TRUE(loot.isLooted());

    // UncountUnlistedItem on an unallocated Loot must safely uncount a quest item
    LootItem questItem = MakeSimpleItem(10003);
    questItem.needs_quest = true;
    loot.quest_items.push_back(questItem);
    loot.unlootedCount = 1;
    loot.UncountUnlistedItem(uint32(loot.items.size()), nullptr);
    EXPECT_EQ(loot.unlootedCount, 0u);
    EXPECT_FALSE(loot.quest_items[0].is_counted);
    EXPECT_FALSE(loot.HasLootingState());
}

TEST(LootStorageTest, CompactFootprint)
{
    // Cold containers live behind _lootingState so idle Item/Creature/GameObject stay compact
    EXPECT_LE(sizeof(Loot), 128u);
}
