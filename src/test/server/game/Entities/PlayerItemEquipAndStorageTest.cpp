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
#include "DBCStructure.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "Util.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h" // last: it has a using namespace testing
#include <cstddef>
#include <gtest/gtest.h>
#include <vector>

namespace
{
enum TestItems : uint32
{
    ITEM_TEST_KEY = 900801,
    ITEM_TEST_HEIRLOOM_2H,
    ITEM_TEST_TIMED_HEAD,
    ITEM_TEST_LOW_SCALING,
    ITEM_TEST_END
};

constexpr uint32 TEST_SSD_HEIRLOOM_ID = 9001;
constexpr uint32 TEST_SSD_LOW_MAX_ID = 9002;
constexpr uint32 TEST_PREDATORY_SPELL_ID = 9050801;

class ItemPacketCapture : public ServerScript
{
public:
    ItemPacketCapture() : ServerScript("ItemPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 const op = packet.GetOpcode();
        if (op == SMSG_UPDATE_OBJECT || op == SMSG_ITEM_TIME_UPDATE)
            Opcodes.push_back(op);
        else if (op == SMSG_INVENTORY_CHANGE_FAILURE)
        {
            WorldPacket copy(packet);
            EquipErrors.push_back(copy.read<uint8>());
            EquipErrorSizes.push_back(packet.size());
        }
    }

    static void EnsureRegistered() { if (!Instance) Instance = new ItemPacketCapture(); }
    static void Clear() { Opcodes.clear(); EquipErrors.clear(); EquipErrorSizes.clear(); }

    inline static ItemPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint16> Opcodes;
    inline static std::vector<uint8> EquipErrors;
    inline static std::vector<std::size_t> EquipErrorSizes;
};

ItemTemplate MakeTemplate(uint32 entry, uint32 cls, uint32 sub, uint32 inv)
{
    ItemTemplate t{};
    t.ItemId = entry;
    t.Class = cls;
    t.SubClass = sub;
    t.InventoryType = inv;
    t.Quality = ITEM_QUALITY_RARE;
    t.Stackable = 1;
    t.AllowableClass = -1;
    t.AllowableRace = -1;
    return t;
}

ScalingStatDistributionEntry* MakeSsd(uint32 id, uint32 maxLevel, int32 statMod = -1, uint32 mod = 0)
{
    auto* ssd = new ScalingStatDistributionEntry{};
    ssd->Id = id;
    ssd->MaxLevel = maxLevel;
    for (uint8 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
        ssd->StatMod[i] = -1;

    ssd->StatMod[0] = statMod;
    ssd->Modifier[0] = mod;
    return ssd;
}

class PlayerItemEquipAndStorageTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ItemPacketCapture::EnsureRegistered();

        auto* store = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldSize = store->size();
        if (store->size() < ITEM_TEST_END)
            store->resize(ITEM_TEST_END);

        _key = MakeTemplate(ITEM_TEST_KEY, ITEM_CLASS_KEY, ITEM_SUBCLASS_KEY, INVTYPE_NON_EQUIP);
        _key.BagFamily = BAG_FAMILY_MASK_KEYS;
        _heirloom = MakeTemplate(ITEM_TEST_HEIRLOOM_2H, ITEM_CLASS_WEAPON,
            ITEM_SUBCLASS_WEAPON_MACE2, INVTYPE_2HWEAPON);
        _heirloom.Quality = ITEM_QUALITY_HEIRLOOM;
        _heirloom.Delay = 3000;
        _heirloom.ScalingStatDistribution = TEST_SSD_HEIRLOOM_ID;
        _heirloom.ScalingStatValue = 0x00000400 | 0x00000010;
        _timed = MakeTemplate(ITEM_TEST_TIMED_HEAD, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_HEAD);
        _timed.Duration = 3600;
        _lowScaling = MakeTemplate(ITEM_TEST_LOW_SCALING, ITEM_CLASS_ARMOR,
            ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_SHOULDERS);
        _lowScaling.ScalingStatDistribution = TEST_SSD_LOW_MAX_ID;
        (*store)[ITEM_TEST_KEY] = &_key;
        (*store)[ITEM_TEST_HEIRLOOM_2H] = &_heirloom;
        (*store)[ITEM_TEST_TIMED_HEAD] = &_timed;
        (*store)[ITEM_TEST_LOW_SCALING] = &_lowScaling;

        sScalingStatDistributionStore.SetEntry(TEST_SSD_HEIRLOOM_ID,
            MakeSsd(TEST_SSD_HEIRLOOM_ID, 80, ITEM_MOD_ATTACK_POWER, 5000));
        sScalingStatDistributionStore.SetEntry(TEST_SSD_LOW_MAX_ID, MakeSsd(TEST_SSD_LOW_MAX_ID, 15));
        if (ScalingStatValuesEntry const* prev = sScalingStatValuesStore.LookupEntry(80))
        {
            _savedSsv80 = *prev;
            _hadSsv80 = true;
        }

        auto* ssv80 = new ScalingStatValuesEntry{};
        ssv80->Id = 80;
        ssv80->Level = 80;
        ssv80->ssdMultiplier[3] = 2000;
        ssv80->dpsMod[1] = 200;
        sScalingStatValuesStore.SetEntry(80, ssv80);

        Tester = CreateTestPlayer(9841, "ItemTester");
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_NIGHTELF);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DRUID);
        Tester->SetLevel(80);
        Tester->SetCanModifyStats(true);
        Tester->SetStat(STAT_STRENGTH, 100);
        Tester->SetStat(STAT_AGILITY, 100);
        ObjectAccessor::AddObject<Player>(Tester);
        ItemPacketCapture::Session = Tester->GetSession();
        ItemPacketCapture::Clear();
    }

    void TearDown() override
    {
        ItemPacketCapture::Session = nullptr;
        ItemPacketCapture::Clear();
        if (Tester)
        {
            Tester->RemoveAllAuras();
            ObjectAccessor::RemoveObject<Player>(Tester);
        }

        IntegrationTestFixture::TearDown();
        sScalingStatDistributionStore.SetEntry(TEST_SSD_HEIRLOOM_ID, nullptr);
        sScalingStatDistributionStore.SetEntry(TEST_SSD_LOW_MAX_ID, nullptr);
        sScalingStatValuesStore.SetEntry(80, _hadSsv80 ? new ScalingStatValuesEntry(_savedSsv80) : nullptr);

        auto* store = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 entry = ITEM_TEST_KEY; entry < ITEM_TEST_END; ++entry)
            (*store)[entry] = nullptr;

        store->resize(_oldSize);
    }

    TestPlayer* Tester = nullptr;

private:
    ItemTemplate _key{};
    ItemTemplate _heirloom{};
    ItemTemplate _timed{};
    ItemTemplate _lowScaling{};
    ScalingStatValuesEntry _savedSsv80{};
    bool _hadSsv80 = false;
    std::size_t _oldSize = 0;
};
}

TEST_F(PlayerItemEquipAndStorageTest, BackpackKeyAutoStoreOverflowsToBackpackNotCurrencySlots)
{
    for (uint32 i = 0; i < Tester->GetMaxKeyringSize(); ++i)
    {
        ItemPosCountVec dest;
        ASSERT_EQ(Tester->CanStoreNewItem(INVENTORY_SLOT_BAG_0, NULL_SLOT, dest, ITEM_TEST_KEY, 1), EQUIP_ERR_OK);
        ASSERT_NE(Tester->StoreNewItem(dest, ITEM_TEST_KEY, true), nullptr);
    }

    ItemPosCountVec overflow;
    ASSERT_EQ(Tester->CanStoreNewItem(INVENTORY_SLOT_BAG_0, NULL_SLOT, overflow, ITEM_TEST_KEY, 1), EQUIP_ERR_OK);
    ASSERT_EQ(overflow.size(), 1u);
    uint8 const slot = overflow[0].pos & 0xFF;
    EXPECT_GE(slot, uint8(INVENTORY_SLOT_ITEM_START));
    EXPECT_LT(slot, uint8(INVENTORY_SLOT_ITEM_END));
}

TEST_F(PlayerItemEquipAndStorageTest, PredatoryStrikesIncludesHeirloomScalingDpsAndAttackPower)
{
    Tester->SetShapeshiftForm(FORM_CAT);
    uint16 const mhPos = (INVENTORY_SLOT_BAG_0 << 8) | EQUIPMENT_SLOT_MAINHAND;
    ASSERT_NE(Tester->EquipNewItem(mhPos, ITEM_TEST_HEIRLOOM_2H, false), nullptr);
    Tester->UpdateAttackPowerAndDamage();
    float const baseAp = Tester->GetTotalAttackPowerValue(BASE_ATTACK);

    auto info = SpellInfoBuilder()
        .WithId(TEST_PREDATORY_SPELL_ID)
        .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .WithEffectBasePoints(EFFECT_1, 19)
        .BuildUnique();
    info->SpellIconID = 1563;
    Aura* aura = Tester->AddAura(info.get(), MAX_EFFECT_MASK, Tester);
    ASSERT_TRUE(aura && aura->GetEffect(EFFECT_1));
    int32 const pct = aura->GetEffect(EFFECT_1)->GetAmount();

    Tester->UpdateAttackPowerAndDamage();
    int32 const weaponAp = (200 * 14 - 767) + (2000 * 5000) / 10000;
    EXPECT_NEAR(Tester->GetTotalAttackPowerValue(BASE_ATTACK) - baseAp,
        CalculatePct(float(weaponAp), pct), 1.0f);

    // The bonus goes away with the weapon
    Item* weapon = Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
    Tester->RemoveItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, false);
    float const unarmedAp = Tester->GetTotalAttackPowerValue(BASE_ATTACK);
    Tester->UpdateAttackPowerAndDamage();
    EXPECT_FLOAT_EQ(unarmedAp, Tester->GetTotalAttackPowerValue(BASE_ATTACK));
    Tester->EquipItem(mhPos, weapon, false);
    EXPECT_GT(Tester->GetTotalAttackPowerValue(BASE_ATTACK), unarmedAp);
    Tester->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, false);
    EXPECT_FLOAT_EQ(unarmedAp, Tester->GetTotalAttackPowerValue(BASE_ATTACK));
    Tester->RemoveAllAuras();
}

TEST_F(PlayerItemEquipAndStorageTest, EquipNewTimedItemSendsUpdateObjectBeforeTimeUpdate)
{
    uint16 const headPos = (INVENTORY_SLOT_BAG_0 << 8) | EQUIPMENT_SLOT_HEAD;
    ASSERT_NE(Tester->EquipNewItem(headPos, ITEM_TEST_TIMED_HEAD, true), nullptr);

    std::size_t createIdx = ItemPacketCapture::Opcodes.size();
    std::size_t timeIdx = ItemPacketCapture::Opcodes.size();
    for (std::size_t i = 0; i < ItemPacketCapture::Opcodes.size(); ++i)
    {
        if (ItemPacketCapture::Opcodes[i] == SMSG_UPDATE_OBJECT && createIdx == ItemPacketCapture::Opcodes.size())
            createIdx = i;
        else if (ItemPacketCapture::Opcodes[i] == SMSG_ITEM_TIME_UPDATE && timeIdx == ItemPacketCapture::Opcodes.size())
            timeIdx = i;
    }

    ASSERT_LT(createIdx, ItemPacketCapture::Opcodes.size());
    ASSERT_LT(timeIdx, ItemPacketCapture::Opcodes.size());
    EXPECT_LT(createIdx, timeIdx);
}

TEST_F(PlayerItemEquipAndStorageTest, CanEquipScalingItemAboveMaxLevelReturnsLevelExceeded)
{
    uint16 dest = 0;
    InventoryResult const res = Tester->CanEquipNewItem(NULL_SLOT, dest, ITEM_TEST_LOW_SCALING, true);
    EXPECT_EQ(res, EQUIP_ERR_SCALING_STAT_ITEM_LEVEL_EXCEEDED);

    Tester->SendEquipError(res, nullptr, nullptr);
    ASSERT_EQ(ItemPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemPacketCapture::EquipErrors[0], uint8(EQUIP_ERR_SCALING_STAT_ITEM_LEVEL_EXCEEDED));
    EXPECT_EQ(ItemPacketCapture::EquipErrorSizes[0], 18u);
}
