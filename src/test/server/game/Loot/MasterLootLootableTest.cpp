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

#include "Group.h"
#include "GroupMgr.h"
#include "IntegrationTestFixture.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "ObjectMgr.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_LOOT_ITEM_ID = 900120;
constexpr uint32 TEST_FFA_ITEM_ID = 900121;

class MasterLootLootableTestGroup : public Group
{
public:
    MasterLootLootableTestGroup(Player* master, std::vector<Player*> const& members)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(900320);
        m_leaderGuid = master->GetGUID();
        m_groupType = GROUPTYPE_NORMAL;
        m_lootMethod = MASTER_LOOT;
        m_masterLooterGuid = master->GetGUID();
        m_lootThreshold = ITEM_QUALITY_UNCOMMON;

        for (Player* member : members)
        {
            m_memberSlots.push_back({ member->GetGUID(), member->GetName(), 0, 0, 0 });
            member->SetGroup(this, 0);
        }
    }
};

ItemTemplate MakeLootableTestItemTemplate(uint32 entry)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_TRADE_GOODS;
    tmpl.SubClass = 0;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Stackable = 20;
    return tmpl;
}

class MasterLootLootableTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _itemTemplate = MakeLootableTestItemTemplate(TEST_LOOT_ITEM_ID);
        _ffaItemTemplate = MakeLootableTestItemTemplate(TEST_FFA_ITEM_ID);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_FFA_ITEM_ID)
            templates->resize(TEST_FFA_ITEM_ID + 1);

        (*templates)[TEST_LOOT_ITEM_ID] = &_itemTemplate;
        (*templates)[TEST_FFA_ITEM_ID] = &_ffaItemTemplate;

        MasterLooter = CreateTestPlayer(9801, "MasterLooter");
        RoundRobinOwner = CreateTestPlayer(9802, "RoundRobinOwner");
        OtherMember = CreateTestPlayer(9803, "OtherMember");

        GroupObj = std::make_unique<MasterLootLootableTestGroup>(MasterLooter,
            std::vector<Player*>{ MasterLooter, RoundRobinOwner, OtherMember });
        // Creature::GetLootRecipientGroup() resolves the group through sGroupMgr.
        sGroupMgr->AddGroup(GroupObj.get());

        Corpse = CreateTestCreature(9811, 15209, TEST_FACTION_HOSTILE_TO_ALL);
        Corpse->SetAlive(false);
        Corpse->LowerPlayerDamageReq(Corpse->GetMaxHealth());
        Corpse->SetLootRecipient(RoundRobinOwner, true);
        Corpse->loot.loot_type = LOOT_CORPSE;
        Corpse->loot.roundRobinPlayer = RoundRobinOwner->GetGUID();

        ASSERT_TRUE(Corpse->IsDamageEnoughForLootingAndReward());
        ASSERT_EQ(Corpse->GetLootRecipientGroup(), GroupObj.get());
    }

    void TearDown() override
    {
        Corpse->loot.clear();

        for (TestPlayer* player : { MasterLooter, RoundRobinOwner, OtherMember })
            player->SetGroup(nullptr);

        sGroupMgr->RemoveGroup(GroupObj.get());
        GroupObj.reset();

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_LOOT_ITEM_ID] = nullptr;
        (*templates)[TEST_FFA_ITEM_ID] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    void AddLootItem(uint32 itemId, bool underThreshold, bool freeForAll = false)
    {
        LootItem li{};
        li.itemid = itemId;
        li.count = 1;
        li.is_underthreshold = underThreshold;
        li.is_blocked = !underThreshold;
        li.freeforall = freeForAll;
        li.needs_quest = false;
        li.follow_loot_rules = false;
        Corpse->loot.items.push_back(li);
        // FFA items are counted per player by Loot::FillFFALoot.
        if (!freeForAll)
            ++Corpse->loot.unlootedCount;
    }

    TestPlayer* MasterLooter = nullptr;
    TestPlayer* RoundRobinOwner = nullptr;
    TestPlayer* OtherMember = nullptr;
    TestCreature* Corpse = nullptr;
    std::unique_ptr<MasterLootLootableTestGroup> GroupObj;

private:
    ItemTemplate _itemTemplate{};
    ItemTemplate _ffaItemTemplate{};
    std::size_t _oldTemplateSize = 0;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(MasterLootLootableTest, UnderThresholdCorpseIsLootableOnlyForRoundRobinOwner)
{
    AddLootItem(TEST_LOOT_ITEM_ID, true);

    EXPECT_TRUE(RoundRobinOwner->isAllowedToLoot(Corpse));
    EXPECT_FALSE(MasterLooter->isAllowedToLoot(Corpse));
    EXPECT_FALSE(OtherMember->isAllowedToLoot(Corpse));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootLootableTest, UnderThresholdCorpseIsLootableForAllAfterRoundRobinRelease)
{
    AddLootItem(TEST_LOOT_ITEM_ID, true);
    Corpse->loot.roundRobinPlayer.Clear();

    EXPECT_TRUE(RoundRobinOwner->isAllowedToLoot(Corpse));
    EXPECT_TRUE(MasterLooter->isAllowedToLoot(Corpse));
    EXPECT_TRUE(OtherMember->isAllowedToLoot(Corpse));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootLootableTest, OverThresholdItemMakesCorpseLootableForAllMembers)
{
    AddLootItem(TEST_LOOT_ITEM_ID, true);
    AddLootItem(TEST_LOOT_ITEM_ID, false);

    EXPECT_TRUE(RoundRobinOwner->isAllowedToLoot(Corpse));
    EXPECT_TRUE(MasterLooter->isAllowedToLoot(Corpse));
    EXPECT_TRUE(OtherMember->isAllowedToLoot(Corpse));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootLootableTest, FreeForAllItemMakesCorpseLootableForItsOwner)
{
    AddLootItem(TEST_LOOT_ITEM_ID, true);
    AddLootItem(TEST_FFA_ITEM_ID, true, true);
    Corpse->loot.FillNotNormalLootFor(OtherMember);

    EXPECT_TRUE(OtherMember->isAllowedToLoot(Corpse));
    EXPECT_FALSE(MasterLooter->isAllowedToLoot(Corpse));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootLootableTest, MasterLooterTapIsLootableForMasterLooter)
{
    Corpse->loot.roundRobinPlayer = MasterLooter->GetGUID();
    AddLootItem(TEST_LOOT_ITEM_ID, true);

    EXPECT_TRUE(MasterLooter->isAllowedToLoot(Corpse));
    EXPECT_FALSE(OtherMember->isAllowedToLoot(Corpse));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootLootableTest, FreeForAllMethodStaysLootableForAllMembers)
{
    GroupObj->SetLootMethod(FREE_FOR_ALL);
    AddLootItem(TEST_LOOT_ITEM_ID, true);

    EXPECT_TRUE(MasterLooter->isAllowedToLoot(Corpse));
    EXPECT_TRUE(OtherMember->isAllowedToLoot(Corpse));
}
