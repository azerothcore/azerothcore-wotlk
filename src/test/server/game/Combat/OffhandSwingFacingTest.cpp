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

#include "DBCStores.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "MovementGenerator.h"
#include "ObjectMgr.h"
#include "Vehicle.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
class OffhandSwingFacingTest : public IntegrationTestFixture
{
protected:
    static constexpr uint32 WeaponEntry = 900601;
    static constexpr uint32 TestVehicleId = 90020;
    static constexpr uint32 TestSeatId = 90021;
    static constexpr uint32 VictimEntry = 90022;
    static constexpr int32 MainHandTimer = 3000;
    static constexpr int32 RetryDelay = 100;
    static constexpr uint32 Diff = 50;

    static void SetUpTestSuite()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        auto* seat = new VehicleSeatEntry{};
        seat->m_ID = TestSeatId;
        seat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
        sVehicleSeatStore.SetEntry(TestSeatId, seat);

        auto* vehicle = new VehicleEntry{};
        vehicle->m_ID = TestVehicleId;
        vehicle->m_seatID[0] = TestSeatId;
        sVehicleStore.SetEntry(TestVehicleId, vehicle);
    }

    static void TearDownTestSuite()
    {
        sVehicleStore.SetEntry(TestVehicleId, nullptr);
        sVehicleSeatStore.SetEntry(TestSeatId, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        WeaponTemplate.ItemId = WeaponEntry;
        WeaponTemplate.Class = ITEM_CLASS_WEAPON;
        WeaponTemplate.SubClass = ITEM_SUBCLASS_WEAPON_SWORD;
        WeaponTemplate.InventoryType = INVTYPE_WEAPON;
        WeaponTemplate.Stackable = 1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        OldTemplateSize = templates->size();
        if (templates->size() <= WeaponEntry)
            templates->resize(WeaponEntry + 1);
        (*templates)[WeaponEntry] = &WeaponTemplate;

        Attacker = CreateTestPlayer();
        Attacker->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Attacker->SetLevel(80);
        Attacker->SetMaxHealth(10000);
        Attacker->SetHealth(10000);
        Attacker->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        Attacker->GetMotionMaster()->Initialize();

        OffhandWeapon = std::make_unique<Item>();
        ASSERT_TRUE(OffhandWeapon->Create(1, WeaponEntry, Attacker));
        Attacker->VisualizeItem(EQUIPMENT_SLOT_OFFHAND, OffhandWeapon.get());
        ASSERT_TRUE(Attacker->HasOffhandWeaponForAttack());

        Victim = CreateTestCreature(100, VictimEntry, TEST_FACTION_HOSTILE_TO_ALL);
        Victim->Relocate(3.0f, 0.0f, 0.0f);

        ASSERT_TRUE(Attacker->Attack(Victim, true));
        ASSERT_TRUE(Attacker->IsWithinMeleeRange(Victim));
        ASSERT_FALSE(Attacker->IsWithinBoundaryRadius(Victim));
    }

    void TearDown() override
    {
        Attacker->AttackStop();
        Attacker->GetCombatManager().EndAllCombat();
        Attacker->RemoveItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND, false);
        OffhandWeapon.reset();
        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[WeaponEntry] = nullptr;
        templates->resize(OldTemplateSize);
    }

    // One update with the off-hand ready and the main hand still waiting for its swing.
    void UpdateWithOffhandReady()
    {
        Attacker->setAttackTimer(BASE_ATTACK, MainHandTimer);
        Attacker->setAttackTimer(OFF_ATTACK, 0);
        Attacker->Update(Diff);
    }

    ItemTemplate WeaponTemplate{};
    std::size_t OldTemplateSize = 0;
    std::unique_ptr<Item> OffhandWeapon;
    TestPlayer* Attacker = nullptr;
    TestCreature* Victim = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(OffhandSwingFacingTest, BadFacingDelaysTheOffhandOnly)
{
    Attacker->SetOrientation(float(M_PI));

    UpdateWithOffhandReady();

    EXPECT_EQ(Attacker->getAttackTimer(BASE_ATTACK), MainHandTimer - int32(Diff));
    EXPECT_EQ(Attacker->getAttackTimer(OFF_ATTACK), RetryDelay);
}

TEST_F(OffhandSwingFacingTest, VictimRidingTheAttackerDelaysTheOffhandOnly)
{
    ASSERT_TRUE(Attacker->CreateVehicleKit(TestVehicleId, 0));
    Victim->EnterVehicleBeforeCreate(Attacker->GetVehicleKit(), 0);
    ASSERT_EQ(Victim->GetVehicleBase(), Attacker);
    ASSERT_TRUE(Attacker->HasInArc(2 * float(M_PI) / 3, Victim));

    UpdateWithOffhandReady();

    EXPECT_EQ(Attacker->getAttackTimer(BASE_ATTACK), MainHandTimer - int32(Diff));
    EXPECT_EQ(Attacker->getAttackTimer(OFF_ATTACK), RetryDelay);
}
