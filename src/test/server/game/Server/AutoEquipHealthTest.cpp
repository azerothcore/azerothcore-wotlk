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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Item.h"
#include "ItemPackets.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <cstring>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_WORN_CHEST         = 904401;
constexpr uint32 TEST_WRONG_CLASS_CHEST  = 904402;
constexpr uint32 TEST_ALT_CHEST          = 904403;
constexpr uint32 TEST_UNIQUE_GEM_HELM    = 904404;
constexpr uint32 TEST_SKILL_HELM         = 904405;
constexpr uint32 TEST_UNIQUE_GEM         = 904406;
constexpr uint32 TEST_ENCHANT_STAM_MANA  = 90441;
constexpr uint32 TEST_ENCHANT_UNIQUE_GEM = 90442;

uint16 Pos(uint8 bag, uint8 slot)
{
    return uint16((bag << 8) | slot);
}

class AutoEquipErrorCapture : public ServerScript
{
public:
    AutoEquipErrorCapture() : ServerScript("AutoEquipErrorCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_INVENTORY_CHANGE_FAILURE)
            return;

        WorldPacket copy(packet);
        uint8 code = 0;
        copy >> code;
        EquipErrors.push_back(code);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new AutoEquipErrorCapture();
    }

    static void Clear()
    {
        EquipErrors.clear();
    }

    inline static AutoEquipErrorCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint8> EquipErrors;
};

ItemTemplate MakeArmorTemplate(uint32 entry, uint32 invType)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_ARMOR;
    tmpl.SubClass = ITEM_SUBCLASS_ARMOR_MISC;
    tmpl.InventoryType = invType;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Stackable = 1;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.Bonding = NO_BIND;
    return tmpl;
}

class AutoEquipHealthTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        AutoEquipErrorCapture::EnsureRegistered();
        EnsureDbcEntries();

        _wornChest = MakeArmorTemplate(TEST_WORN_CHEST, INVTYPE_CHEST);
        _wornChest.Socket[0].Color = SOCKET_COLOR_RED;

        _wrongClassChest = MakeArmorTemplate(TEST_WRONG_CLASS_CHEST, INVTYPE_CHEST);
        _wrongClassChest.AllowableClass = 1u << (CLASS_MAGE - 1);

        _altChest = MakeArmorTemplate(TEST_ALT_CHEST, INVTYPE_CHEST);
        _altChest.Socket[0].Color = SOCKET_COLOR_RED;

        _uniqueGemHelm = MakeArmorTemplate(TEST_UNIQUE_GEM_HELM, INVTYPE_HEAD);
        _uniqueGemHelm.Socket[0].Color = SOCKET_COLOR_RED;

        _skillHelm = MakeArmorTemplate(TEST_SKILL_HELM, INVTYPE_HEAD);
        _skillHelm.RequiredSkill = SKILL_FISHING;
        _skillHelm.RequiredSkillRank = 300;

        _uniqueGem = ItemTemplate{};
        _uniqueGem.ItemId = TEST_UNIQUE_GEM;
        _uniqueGem.Class = ITEM_CLASS_GEM;
        _uniqueGem.SubClass = ITEM_SUBCLASS_GEM_PRISMATIC;
        _uniqueGem.InventoryType = INVTYPE_NON_EQUIP;
        _uniqueGem.Quality = ITEM_QUALITY_EPIC;
        _uniqueGem.Flags = ITEM_FLAG_UNIQUE_EQUIPPABLE;
        _uniqueGem.Stackable = 1;
        _uniqueGem.AllowableClass = -1;
        _uniqueGem.AllowableRace = -1;
        _uniqueGem.GemProperties = 1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_UNIQUE_GEM)
            templates->resize(TEST_UNIQUE_GEM + 1);

        (*templates)[TEST_WORN_CHEST] = &_wornChest;
        (*templates)[TEST_WRONG_CLASS_CHEST] = &_wrongClassChest;
        (*templates)[TEST_ALT_CHEST] = &_altChest;
        (*templates)[TEST_UNIQUE_GEM_HELM] = &_uniqueGemHelm;
        (*templates)[TEST_SKILL_HELM] = &_skillHelm;
        (*templates)[TEST_UNIQUE_GEM] = &_uniqueGem;

        Tester = CreateTestPlayer(9844, "EquipHealthTester");
        Tester->SetName("EquipHealthTester");
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PALADIN);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 3, POWER_MANA);
        Tester->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Tester->setTeamId(TEAM_ALLIANCE);
        Tester->SetLevel(80);
        Tester->SetCanModifyStats(true);
        Tester->SetCreateHealth(1000);
        Tester->SetCreateMana(1000);
        Tester->HandleStatFlatModifier(UNIT_MOD_STAT_STAMINA, BASE_VALUE, 20.0f, true);
        Tester->UpdateMaxHealth();
        Tester->UpdateMaxPower(POWER_MANA);
        Tester->SetHealth(Tester->GetMaxHealth());
        Tester->SetPower(POWER_MANA, Tester->GetMaxPower(POWER_MANA));
        Tester->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Tester);

        AutoEquipErrorCapture::Session = Tester->GetSession();
        AutoEquipErrorCapture::Clear();
    }

    void TearDown() override
    {
        AutoEquipErrorCapture::Session = nullptr;
        AutoEquipErrorCapture::Clear();

        if (Tester)
            ObjectAccessor::RemoveObject<Player>(Tester);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_WORN_CHEST] = nullptr;
        (*templates)[TEST_WRONG_CLASS_CHEST] = nullptr;
        (*templates)[TEST_ALT_CHEST] = nullptr;
        (*templates)[TEST_UNIQUE_GEM_HELM] = nullptr;
        (*templates)[TEST_SKILL_HELM] = nullptr;
        (*templates)[TEST_UNIQUE_GEM] = nullptr;
        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();

        // SetEntry deletes the old entry
        sSpellItemEnchantmentStore.SetEntry(TEST_ENCHANT_STAM_MANA, nullptr);
        sSpellItemEnchantmentStore.SetEntry(TEST_ENCHANT_UNIQUE_GEM, nullptr);
        if (_addedFishing)
            sSkillLineStore.SetEntry(SKILL_FISHING, nullptr);
    }

    void EnsureDbcEntries()
    {
        if (!sSpellItemEnchantmentStore.LookupEntry(TEST_ENCHANT_STAM_MANA))
        {
            auto* stamMana = new SpellItemEnchantmentEntry();
            std::memset(stamMana, 0, sizeof(SpellItemEnchantmentEntry));
            stamMana->ID = TEST_ENCHANT_STAM_MANA;
            stamMana->type[0] = ITEM_ENCHANTMENT_TYPE_STAT;
            stamMana->amount[0] = 30;
            stamMana->spellid[0] = ITEM_MOD_STAMINA;
            stamMana->type[1] = ITEM_ENCHANTMENT_TYPE_STAT;
            stamMana->amount[1] = 250;
            stamMana->spellid[1] = ITEM_MOD_MANA;
            sSpellItemEnchantmentStore.SetEntry(TEST_ENCHANT_STAM_MANA, stamMana);
        }

        if (!sSpellItemEnchantmentStore.LookupEntry(TEST_ENCHANT_UNIQUE_GEM))
        {
            auto* uniqueGem = new SpellItemEnchantmentEntry();
            std::memset(uniqueGem, 0, sizeof(SpellItemEnchantmentEntry));
            uniqueGem->ID = TEST_ENCHANT_UNIQUE_GEM;
            uniqueGem->type[0] = ITEM_ENCHANTMENT_TYPE_STAT;
            uniqueGem->amount[0] = 10;
            uniqueGem->spellid[0] = ITEM_MOD_STAMINA;
            uniqueGem->GemID = TEST_UNIQUE_GEM;
            sSpellItemEnchantmentStore.SetEntry(TEST_ENCHANT_UNIQUE_GEM, uniqueGem);
        }

        if (!sSkillLineStore.LookupEntry(SKILL_FISHING))
        {
            auto* skill = new SkillLineEntry();
            std::memset(skill, 0, sizeof(SkillLineEntry));
            skill->id = SKILL_FISHING;
            sSkillLineStore.SetEntry(SKILL_FISHING, skill);
            _addedFishing = true;
        }
    }

    Item* StoreInBag(uint32 entry)
    {
        ItemPosCountVec dest;
        if (Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) != EQUIP_ERR_OK)
            return nullptr;

        return Tester->StoreNewItem(dest, entry, true);
    }

    void SendAutoEquip(Item const* item)
    {
        WorldPacket raw(CMSG_AUTOEQUIP_ITEM, 2);
        raw << uint8(item->GetBagSlot());
        raw << uint8(item->GetSlot());
        WorldPackets::Item::AutoEquipItem pkt(std::move(raw));
        pkt.Read();
        Tester->GetSession()->HandleAutoEquipItemOpcode(pkt);
    }

    TestPlayer* Tester = nullptr;

private:
    ItemTemplate _wornChest{};
    ItemTemplate _wrongClassChest{};
    ItemTemplate _altChest{};
    ItemTemplate _uniqueGemHelm{};
    ItemTemplate _skillHelm{};
    ItemTemplate _uniqueGem{};
    std::size_t _oldTemplateSize = 0;
    bool _addedFishing = false;
};
}

TEST_F(AutoEquipHealthTest, FailedAutoEquipAndSwapKeepHealthManaAndUniqueGemChecks)
{
    uint32 const baseMaxHealth = Tester->GetMaxHealth();
    uint32 const baseMaxMana = Tester->GetMaxPower(POWER_MANA);

    Item* wornChest = Item::CreateItem(TEST_WORN_CHEST, 1, Tester);
    ASSERT_NE(wornChest, nullptr);
    wornChest->SetEnchantment(PERM_ENCHANTMENT_SLOT, TEST_ENCHANT_STAM_MANA, 0, 0);
    wornChest->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_ENCHANT_UNIQUE_GEM, 0, 0);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), wornChest, true), nullptr);

    uint32 const fullHealth = Tester->GetMaxHealth();
    uint32 const fullMana = Tester->GetMaxPower(POWER_MANA);
    ASSERT_GT(fullHealth, baseMaxHealth);
    ASSERT_GT(fullMana, baseMaxMana);
    Tester->SetHealth(fullHealth);
    Tester->SetPower(POWER_MANA, fullMana);

    Item* wrongChest = StoreInBag(TEST_WRONG_CLASS_CHEST);
    ASSERT_NE(wrongChest, nullptr);

    // 1) Refused auto-equip must not clamp current health or mana.
    AutoEquipErrorCapture::Clear();
    SendAutoEquip(wrongChest);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), wornChest);
    EXPECT_EQ(Tester->GetHealth(), fullHealth);
    EXPECT_EQ(Tester->GetMaxHealth(), fullHealth);
    EXPECT_EQ(Tester->GetPower(POWER_MANA), fullMana);
    EXPECT_EQ(Tester->GetMaxPower(POWER_MANA), fullMana);
    ASSERT_EQ(AutoEquipErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(AutoEquipErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_YOU_CAN_NEVER_USE_THAT_ITEM));

    // 2) Refused SwapItem onto the same enchanted chest must not clamp health or mana either.
    AutoEquipErrorCapture::Clear();
    Tester->SwapItem(wrongChest->GetPos(), Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), wornChest);
    EXPECT_EQ(Tester->GetHealth(), fullHealth);
    EXPECT_EQ(Tester->GetPower(POWER_MANA), fullMana);
    ASSERT_EQ(AutoEquipErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(AutoEquipErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_YOU_CAN_NEVER_USE_THAT_ITEM));

    // 3) Cross-slot unique-equipped gem in another slot is still rejected without touching health or mana.
    Item* gemHelm = StoreInBag(TEST_UNIQUE_GEM_HELM);
    ASSERT_NE(gemHelm, nullptr);
    gemHelm->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_ENCHANT_UNIQUE_GEM, 0, 0);

    AutoEquipErrorCapture::Clear();
    SendAutoEquip(gemHelm);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), nullptr);
    EXPECT_EQ(Tester->GetHealth(), fullHealth);
    EXPECT_EQ(Tester->GetPower(POWER_MANA), fullMana);
    ASSERT_EQ(AutoEquipErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(AutoEquipErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_ITEM_UNIQUE_EQUIPABLE));

    // 4) Same-slot replacement with the same unique-equipped gem still succeeds.
    Item* altChest = StoreInBag(TEST_ALT_CHEST);
    ASSERT_NE(altChest, nullptr);
    altChest->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_ENCHANT_UNIQUE_GEM, 0, 0);

    AutoEquipErrorCapture::Clear();
    SendAutoEquip(altChest);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), altChest);
    EXPECT_TRUE(AutoEquipErrorCapture::EquipErrors.empty());
}

TEST_F(AutoEquipHealthTest, TemporarySkillBonusDoesNotSatisfyRequiredSkill)
{
    Tester->SetSkill(SKILL_FISHING, 1, 250, 300);
    Tester->ModifySkillBonus(SKILL_FISHING, 100, false);
    ASSERT_EQ(Tester->GetSkillValue(SKILL_FISHING), 350u);
    ASSERT_EQ(Tester->GetBaseSkillValue(SKILL_FISHING), 250u);

    Item* skillHelm = StoreInBag(TEST_SKILL_HELM);
    ASSERT_NE(skillHelm, nullptr);

    AutoEquipErrorCapture::Clear();
    SendAutoEquip(skillHelm);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), nullptr);
    ASSERT_EQ(AutoEquipErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(AutoEquipErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_CANT_EQUIP_SKILL));

    // Permanent (racial/talent) bonus counts toward the required skill rank.
    Tester->ModifySkillBonus(SKILL_FISHING, 50, true);
    ASSERT_EQ(Tester->GetBaseSkillValue(SKILL_FISHING), 300u);

    AutoEquipErrorCapture::Clear();
    SendAutoEquip(skillHelm);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), skillHelm);
    EXPECT_TRUE(AutoEquipErrorCapture::EquipErrors.empty());
}
