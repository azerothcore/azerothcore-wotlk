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

#include "CombatPackets.h"
#include "IntegrationTestFixture.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <array>
#include <vector>

namespace
{
constexpr uint32 SPELL_WEAPON_SWAP_COOLDOWN = 6119;

enum TestItems : uint32
{
    ITEM_FAST_MAIN_HAND = 900601,
    ITEM_SLOW_MAIN_HAND,
    ITEM_FAST_OFF_HAND,
    ITEM_SLOW_OFF_HAND,
    ITEM_BOW,
    ITEM_FAST_BOW,
    ITEM_SHIELD,
    ITEM_TEST_END
};

class RangedTimerCapture : public ServerScript
{
public:
    RangedTimerCapture() : ServerScript("RangedTimerCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_RESET_RANGED_COMBAT_TIMER)
            return;

        WorldPacket copy(packet);
        uint32 timer = 0;
        copy >> timer;
        Timers.push_back(timer);
    }

    inline static RangedTimerCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint32> Timers;
};

class WeaponSwapTimerTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        if (!RangedTimerCapture::Instance)
            RangedTimerCapture::Instance = new RangedTimerCapture();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() < ITEM_TEST_END)
            templates->resize(ITEM_TEST_END);

        AddTemplate(ITEM_FAST_MAIN_HAND, INVTYPE_WEAPONMAINHAND, 1300);
        AddTemplate(ITEM_SLOW_MAIN_HAND, INVTYPE_WEAPONMAINHAND, 3800);
        AddTemplate(ITEM_FAST_OFF_HAND, INVTYPE_WEAPONOFFHAND, 1500);
        AddTemplate(ITEM_SLOW_OFF_HAND, INVTYPE_WEAPONOFFHAND, 2700);
        AddTemplate(ITEM_BOW, INVTYPE_RANGED, 3000);
        AddTemplate(ITEM_FAST_BOW, INVTYPE_RANGED, 2000);
        AddTemplate(ITEM_SHIELD, INVTYPE_SHIELD, 0);

        SpellInfo* swapCooldown = SpellInfoBuilder().WithId(SPELL_WEAPON_SWAP_COOLDOWN).Build();
        swapCooldown->StartRecoveryTime = 1500;
        sSpellMgr->SetSpellInfoForTest(SPELL_WEAPON_SWAP_COOLDOWN, swapCooldown);

        _player = CreateTestPlayer(9701, "Swapper");
        _player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        _player->SetLevel(80);
        _player->SetHealth(1);
        _player->SetCanDualWield(true);

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        _player->GetMotionMaster()->Initialize();

        RangedTimerCapture::Session = _player->GetSession();
        RangedTimerCapture::Timers.clear();
    }

    void TearDown() override
    {
        RangedTimerCapture::Session = nullptr;
        RangedTimerCapture::Timers.clear();

        IntegrationTestFixture::TearDown();

        sSpellMgr->SetSpellInfoForTest(SPELL_WEAPON_SWAP_COOLDOWN, nullptr); // deletes the SpellInfo

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 entry = ITEM_FAST_MAIN_HAND; entry < ITEM_TEST_END; ++entry)
            (*templates)[entry] = nullptr;

        templates->resize(_oldTemplateSize);
    }

    void AddTemplate(uint32 entry, InventoryType inventoryType, uint32 delay)
    {
        ItemTemplate& tmpl = _templates[entry - ITEM_FAST_MAIN_HAND];
        tmpl.ItemId = entry;
        tmpl.Class = delay ? ITEM_CLASS_WEAPON : ITEM_CLASS_ARMOR;
        tmpl.SubClass = delay ? uint32(ITEM_SUBCLASS_WEAPON_MISC) : uint32(ITEM_SUBCLASS_ARMOR_MISC);
        tmpl.InventoryType = inventoryType;
        tmpl.Delay = delay;
        tmpl.Stackable = 1;
        tmpl.AllowableClass = -1;
        tmpl.AllowableRace = -1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[entry] = &tmpl;
    }

    // Puts a new item in the backpack and swaps it into the slot, as a player does
    void Equip(uint32 entry, uint8 slot)
    {
        ItemPosCountVec dest;
        ASSERT_EQ(_player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1), EQUIP_ERR_OK);
        Item* item = _player->StoreNewItem(dest, entry, true);
        ASSERT_NE(item, nullptr);

        _player->SwapItem(item->GetPos(), (INVENTORY_SLOT_BAG_0 << 8) | slot);
        ASSERT_EQ(_player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot), item);
    }

    TestPlayer* _player = nullptr;
    std::array<ItemTemplate, ITEM_TEST_END - ITEM_FAST_MAIN_HAND> _templates{};
    std::size_t _oldTemplateSize = 0;
};
}

TEST_F(WeaponSwapTimerTest, MainHandWeaponStartsAFullSwing)
{
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_FAST_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_FAST_OFF_HAND, EQUIPMENT_SLOT_OFFHAND));
    _player->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    _player->setAttackTimer(BASE_ATTACK, 100);
    _player->setAttackTimer(OFF_ATTACK, 700);

    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_SLOW_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));

    EXPECT_EQ(_player->getAttackTimer(BASE_ATTACK), 3800);
    EXPECT_EQ(_player->getAttackTimer(OFF_ATTACK), 700); // the other hand keeps its swing
}

TEST_F(WeaponSwapTimerTest, OffHandWeaponStartsAFullSwing)
{
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_FAST_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_FAST_OFF_HAND, EQUIPMENT_SLOT_OFFHAND));
    _player->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    _player->setAttackTimer(BASE_ATTACK, 700);
    _player->setAttackTimer(OFF_ATTACK, 100);

    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_SLOW_OFF_HAND, EQUIPMENT_SLOT_OFFHAND));

    EXPECT_EQ(_player->getAttackTimer(BASE_ATTACK), 700);
    EXPECT_EQ(_player->getAttackTimer(OFF_ATTACK), 2700);
}

// The second weapon of an equipment set arrives while the first one's swap cooldown runs
TEST_F(WeaponSwapTimerTest, BothHandsRestartWhenSwappedTogether)
{
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_FAST_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_FAST_OFF_HAND, EQUIPMENT_SLOT_OFFHAND));
    _player->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    _player->ApplyAttackTimePercentMod(BASE_ATTACK, 25.0f, true);
    _player->ApplyAttackTimePercentMod(OFF_ATTACK, 25.0f, true);
    _player->setAttackTimer(BASE_ATTACK, 0);
    _player->setAttackTimer(OFF_ATTACK, 0);

    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_SLOW_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_SLOW_OFF_HAND, EQUIPMENT_SLOT_OFFHAND));

    EXPECT_EQ(_player->getAttackTimer(BASE_ATTACK), 3040); // 3800 / 1.25
    EXPECT_EQ(_player->getAttackTimer(OFF_ATTACK), 2160);  // 2700 / 1.25
}

TEST_F(WeaponSwapTimerTest, WeaponInAHandRestartsTheRangedTimer)
{
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_FAST_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_BOW, EQUIPMENT_SLOT_RANGED));
    _player->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    _player->Update(1);
    _player->setAttackTimer(RANGED_ATTACK, 100);
    RangedTimerCapture::Timers.clear();

    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_SLOW_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));
    _player->Update(1);

    EXPECT_EQ(_player->getAttackTimer(RANGED_ATTACK), 2999);
    ASSERT_EQ(RangedTimerCapture::Timers.size(), 1u);
    EXPECT_EQ(RangedTimerCapture::Timers[0], 3000u);

    // A shield is no weapon
    _player->setAttackTimer(RANGED_ATTACK, 100);
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_SHIELD, EQUIPMENT_SLOT_OFFHAND));
    _player->Update(1);
    EXPECT_EQ(_player->getAttackTimer(RANGED_ATTACK), 99);
    EXPECT_EQ(RangedTimerCapture::Timers.size(), 1u);
}

TEST_F(WeaponSwapTimerTest, EquipmentSetRestartsTheRangedTimerOnce)
{
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_FAST_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_FAST_OFF_HAND, EQUIPMENT_SLOT_OFFHAND));
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_BOW, EQUIPMENT_SLOT_RANGED));
    _player->Update(1);
    RangedTimerCapture::Timers.clear();

    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_SLOW_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_SLOW_OFF_HAND, EQUIPMENT_SLOT_OFFHAND));
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_FAST_BOW, EQUIPMENT_SLOT_RANGED));
    _player->Update(1);

    EXPECT_EQ(_player->getAttackTimer(RANGED_ATTACK), 1999); // the new bow
    ASSERT_EQ(RangedTimerCapture::Timers.size(), 1u);
    EXPECT_EQ(RangedTimerCapture::Timers[0], 2000u);
}

// A two-handed weapon removes the off-hand, and its haste, after it was equipped
TEST_F(WeaponSwapTimerTest, HasteLostDuringTheSwapCountsForTheRangedTimer)
{
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_BOW, EQUIPMENT_SLOT_RANGED));
    _player->ApplyAttackTimePercentMod(RANGED_ATTACK, 25.0f, true);

    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_SLOW_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));
    _player->ApplyAttackTimePercentMod(RANGED_ATTACK, 25.0f, false);
    _player->Update(1);

    EXPECT_EQ(_player->getAttackTimer(RANGED_ATTACK), 2999);
    ASSERT_EQ(RangedTimerCapture::Timers.size(), 1u);
    EXPECT_EQ(RangedTimerCapture::Timers[0], 3000u); // not 2400
}

TEST_F(WeaponSwapTimerTest, RangedTimerRestartsOutOfCombatToo)
{
    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_FAST_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));
    _player->Update(1);
    ASSERT_EQ(RangedTimerCapture::Timers.size(), 1u);
    EXPECT_EQ(RangedTimerCapture::Timers[0], 0u); // no ranged weapon

    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_BOW, EQUIPMENT_SLOT_RANGED));
    _player->setAttackTimer(BASE_ATTACK, 100);
    _player->setAttackTimer(RANGED_ATTACK, 100);

    ASSERT_NO_FATAL_FAILURE(Equip(ITEM_SLOW_MAIN_HAND, EQUIPMENT_SLOT_MAINHAND));
    _player->Update(1);

    EXPECT_EQ(_player->getAttackTimer(BASE_ATTACK), 99);
    EXPECT_EQ(_player->getAttackTimer(RANGED_ATTACK), 2999);
    ASSERT_EQ(RangedTimerCapture::Timers.size(), 2u);
    EXPECT_EQ(RangedTimerCapture::Timers[1], 3000u);
}

TEST(ResetRangedCombatTimerPacketTest, WritesTheTimer)
{
    WorldPackets::Combat::ResetRangedCombatTimer packet;
    packet.Timer = 2900;
    WorldPacket data(*packet.Write());

    EXPECT_EQ(data.GetOpcode(), SMSG_RESET_RANGED_COMBAT_TIMER);
    ASSERT_EQ(data.size(), 4u);
    EXPECT_EQ(data.read<uint32>(), 2900u);
}
