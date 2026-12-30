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
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "TradeData.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <array>
#include <cstddef>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_EQ_ENG_BAG        = 904501;
constexpr uint32 TEST_EQ_ENG_HELM       = 904502;
constexpr uint32 TEST_EQ_NORMAL_HELM    = 904503;
constexpr uint32 TEST_EQ_UNIQUE_RING    = 904504;
constexpr uint32 TEST_EQ_PLAIN_RING     = 904505;
constexpr uint32 TEST_EQ_GEM_HELM       = 904506;
constexpr uint32 TEST_EQ_GEM_CHEST      = 904507;
constexpr uint32 TEST_EQ_PLAIN_CHEST    = 904508;
constexpr uint32 TEST_EQ_UNIQUE_GEM     = 904509;
constexpr uint32 TEST_EQ_LIMIT_GEM      = 904510;
constexpr uint32 TEST_EQ_ONEHAND_A      = 904511;
constexpr uint32 TEST_EQ_SHIELD         = 904513;
constexpr uint32 TEST_EQ_TWOHAND_A      = 904514;
constexpr uint32 TEST_EQ_TWOHAND_B      = 904515;
constexpr uint32 TEST_EQ_FILLER         = 904516;
constexpr uint32 TEST_EQ_ENG_HELM_MAGE  = 904517;
constexpr uint32 TEST_EQ_UNIQUE_TRINKET = 904518;
constexpr uint32 TEST_EQ_ENG_TRINKET    = 904519;
constexpr uint32 TEST_EQ_RANGED_A       = 904520;
constexpr uint32 TEST_EQ_RANGED_B       = 904521;
constexpr uint32 TEST_EQ_LIMIT_CAT      = 9045;
constexpr uint32 TEST_EQ_ENCH_UNIQUE    = 90451;
constexpr uint32 TEST_EQ_ENCH_LIMIT     = 90452;
constexpr uint32 SPELL_TITANS_GRIP_MOD  = 49152;

uint16 Pos(uint8 bag, uint8 slot)
{
    return uint16((bag << 8) | slot);
}

class EquipmentSetPacketCapture : public ServerScript
{
public:
    EquipmentSetPacketCapture() : ServerScript("EquipmentSetPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == SMSG_INVENTORY_CHANGE_FAILURE)
        {
            WorldPacket copy(packet);
            uint8 code = 0;
            copy >> code;
            EquipErrors.push_back(code);
        }
        else if (packet.GetOpcode() == SMSG_EQUIPMENT_SET_USE_RESULT)
        {
            WorldPacket copy(packet);
            uint8 result = 0;
            copy >> result;
            SetResults.push_back(result);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new EquipmentSetPacketCapture();
    }

    static void Clear()
    {
        EquipErrors.clear();
        SetResults.clear();
    }

    inline static EquipmentSetPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint8> EquipErrors;
    inline static std::vector<uint8> SetResults;
};

ItemTemplate MakeTemplate(uint32 entry, uint32 itemClass, uint32 subClass, uint32 invType, int32 stackable = 1)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = itemClass;
    tmpl.SubClass = subClass;
    tmpl.InventoryType = invType;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Stackable = stackable;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.Bonding = NO_BIND;
    return tmpl;
}

class EquipmentSetUseTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EquipmentSetPacketCapture::EnsureRegistered();
        EnsureDbcEntries();

        _engBag = MakeTemplate(TEST_EQ_ENG_BAG, ITEM_CLASS_CONTAINER, ITEM_SUBCLASS_ENGINEERING_CONTAINER,
            INVTYPE_BAG);
        _engBag.ContainerSlots = 8;
        _engBag.BagFamily = BAG_FAMILY_MASK_ENGINEERING_SUPP;

        _engHelm = MakeTemplate(TEST_EQ_ENG_HELM, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_HEAD);
        _engHelm.BagFamily = BAG_FAMILY_MASK_ENGINEERING_SUPP;

        _normalHelm = MakeTemplate(TEST_EQ_NORMAL_HELM, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_HEAD);

        _uniqueRing = MakeTemplate(TEST_EQ_UNIQUE_RING, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_FINGER);
        _uniqueRing.Flags = ITEM_FLAG_UNIQUE_EQUIPPABLE;

        _plainRing = MakeTemplate(TEST_EQ_PLAIN_RING, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_FINGER);

        _gemHelm = MakeTemplate(TEST_EQ_GEM_HELM, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_HEAD);
        _gemHelm.Socket[0].Color = SOCKET_COLOR_RED;

        _gemChest = MakeTemplate(TEST_EQ_GEM_CHEST, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_CHEST);
        _gemChest.Socket[0].Color = SOCKET_COLOR_RED;

        _plainChest = MakeTemplate(TEST_EQ_PLAIN_CHEST, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_CHEST);

        _uniqueGem = MakeTemplate(TEST_EQ_UNIQUE_GEM, ITEM_CLASS_GEM, ITEM_SUBCLASS_GEM_PRISMATIC, INVTYPE_NON_EQUIP);
        _uniqueGem.Quality = ITEM_QUALITY_EPIC;
        _uniqueGem.Flags = ITEM_FLAG_UNIQUE_EQUIPPABLE;
        _uniqueGem.GemProperties = 1;

        _limitGem = MakeTemplate(TEST_EQ_LIMIT_GEM, ITEM_CLASS_GEM, ITEM_SUBCLASS_GEM_PRISMATIC, INVTYPE_NON_EQUIP);
        _limitGem.Quality = ITEM_QUALITY_EPIC;
        _limitGem.ItemLimitCategory = TEST_EQ_LIMIT_CAT;
        _limitGem.GemProperties = 1;

        _oneHandA = MakeTemplate(TEST_EQ_ONEHAND_A, ITEM_CLASS_WEAPON, ITEM_SUBCLASS_WEAPON_SWORD, INVTYPE_WEAPON);
        _oneHandA.Socket[0].Color = SOCKET_COLOR_RED;
        _shield = MakeTemplate(TEST_EQ_SHIELD, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_SHIELD, INVTYPE_SHIELD);
        _twoHandA = MakeTemplate(TEST_EQ_TWOHAND_A, ITEM_CLASS_WEAPON, ITEM_SUBCLASS_WEAPON_SWORD2, INVTYPE_2HWEAPON);
        _twoHandB = MakeTemplate(TEST_EQ_TWOHAND_B, ITEM_CLASS_WEAPON, ITEM_SUBCLASS_WEAPON_SWORD2, INVTYPE_2HWEAPON);
        _filler = MakeTemplate(TEST_EQ_FILLER, ITEM_CLASS_MISC, 0, INVTYPE_NON_EQUIP);

        _engHelmMage = MakeTemplate(TEST_EQ_ENG_HELM_MAGE, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_HEAD);
        _engHelmMage.BagFamily = BAG_FAMILY_MASK_ENGINEERING_SUPP;
        _engHelmMage.AllowableClass = 1u << (CLASS_MAGE - 1);

        _uniqueTrinket = MakeTemplate(TEST_EQ_UNIQUE_TRINKET, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC,
            INVTYPE_TRINKET);
        _uniqueTrinket.Flags = ITEM_FLAG_UNIQUE_EQUIPPABLE;

        _engTrinket = MakeTemplate(TEST_EQ_ENG_TRINKET, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_TRINKET);
        _engTrinket.BagFamily = BAG_FAMILY_MASK_ENGINEERING_SUPP;

        _rangedA = MakeTemplate(TEST_EQ_RANGED_A, ITEM_CLASS_WEAPON, ITEM_SUBCLASS_WEAPON_BOW, INVTYPE_RANGED);
        _rangedA.Socket[0].Color = SOCKET_COLOR_RED;
        _rangedB = MakeTemplate(TEST_EQ_RANGED_B, ITEM_CLASS_WEAPON, ITEM_SUBCLASS_WEAPON_BOW, INVTYPE_RANGED);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_EQ_RANGED_B)
            templates->resize(TEST_EQ_RANGED_B + 1);

        (*templates)[TEST_EQ_ENG_BAG] = &_engBag;
        (*templates)[TEST_EQ_ENG_HELM] = &_engHelm;
        (*templates)[TEST_EQ_NORMAL_HELM] = &_normalHelm;
        (*templates)[TEST_EQ_UNIQUE_RING] = &_uniqueRing;
        (*templates)[TEST_EQ_PLAIN_RING] = &_plainRing;
        (*templates)[TEST_EQ_GEM_HELM] = &_gemHelm;
        (*templates)[TEST_EQ_GEM_CHEST] = &_gemChest;
        (*templates)[TEST_EQ_PLAIN_CHEST] = &_plainChest;
        (*templates)[TEST_EQ_UNIQUE_GEM] = &_uniqueGem;
        (*templates)[TEST_EQ_LIMIT_GEM] = &_limitGem;
        (*templates)[TEST_EQ_ONEHAND_A] = &_oneHandA;
        (*templates)[TEST_EQ_SHIELD] = &_shield;
        (*templates)[TEST_EQ_TWOHAND_A] = &_twoHandA;
        (*templates)[TEST_EQ_TWOHAND_B] = &_twoHandB;
        (*templates)[TEST_EQ_FILLER] = &_filler;
        (*templates)[TEST_EQ_ENG_HELM_MAGE] = &_engHelmMage;
        (*templates)[TEST_EQ_UNIQUE_TRINKET] = &_uniqueTrinket;
        (*templates)[TEST_EQ_ENG_TRINKET] = &_engTrinket;
        (*templates)[TEST_EQ_RANGED_A] = &_rangedA;
        (*templates)[TEST_EQ_RANGED_B] = &_rangedB;

        Tester = CreateTestPlayer(9846, "EqSetTester");
        Peer = CreateTestPlayer(9847, "EqSetPeer");
        ConfigurePlayer(Tester, "EqSetTester");
        ConfigurePlayer(Peer, "EqSetPeer");

        _socialTester = sSocialMgr->LoadFromDB(nullptr, Tester->GetGUID());
        _socialPeer = sSocialMgr->LoadFromDB(nullptr, Peer->GetGUID());
        Tester->SetSocialForTest(_socialTester);
        Peer->SetSocialForTest(_socialPeer);

        EquipmentSetPacketCapture::Session = Tester->GetSession();
        EquipmentSetPacketCapture::Clear();
    }

    void TearDown() override
    {
        EquipmentSetPacketCapture::Session = nullptr;
        EquipmentSetPacketCapture::Clear();

        if (Tester && Tester->GetTradeData())
            Tester->TradeCancel(false);

        if (Tester)
        {
            Tester->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(Tester->GetGUID());
            ObjectAccessor::RemoveObject<Player>(Tester);
        }

        if (Peer)
        {
            Peer->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(Peer->GetGUID());
            ObjectAccessor::RemoveObject<Player>(Peer);
        }

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 entry = TEST_EQ_ENG_BAG; entry <= TEST_EQ_RANGED_B; ++entry)
            (*templates)[entry] = nullptr;

        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();

        if (_addedLimitCat)
            sItemLimitCategoryStore.SetEntry(TEST_EQ_LIMIT_CAT, nullptr);

        if (_addedUniqueEnch)
            sSpellItemEnchantmentStore.SetEntry(TEST_EQ_ENCH_UNIQUE, nullptr);

        if (_addedLimitEnch)
            sSpellItemEnchantmentStore.SetEntry(TEST_EQ_ENCH_LIMIT, nullptr);

        for (uint32 skill : _addedSkills)
            sSkillLineStore.SetEntry(skill, nullptr);

        _addedSkills.clear();
    }

    void EnsureDbcEntries()
    {
        if (!sItemLimitCategoryStore.LookupEntry(TEST_EQ_LIMIT_CAT))
        {
            auto* cat = new ItemLimitCategoryEntry();
            std::memset(cat, 0, sizeof(ItemLimitCategoryEntry));
            cat->ID = TEST_EQ_LIMIT_CAT;
            cat->maxCount = 1;
            cat->mode = ITEM_LIMIT_CATEGORY_MODE_EQUIP;
            sItemLimitCategoryStore.SetEntry(TEST_EQ_LIMIT_CAT, cat);
            _addedLimitCat = true;
        }

        if (!sSpellItemEnchantmentStore.LookupEntry(TEST_EQ_ENCH_UNIQUE))
        {
            auto* ench = new SpellItemEnchantmentEntry();
            std::memset(ench, 0, sizeof(SpellItemEnchantmentEntry));
            ench->ID = TEST_EQ_ENCH_UNIQUE;
            ench->type[0] = ITEM_ENCHANTMENT_TYPE_STAT;
            ench->amount[0] = 10;
            ench->spellid[0] = ITEM_MOD_STAMINA;
            ench->GemID = TEST_EQ_UNIQUE_GEM;
            sSpellItemEnchantmentStore.SetEntry(TEST_EQ_ENCH_UNIQUE, ench);
            _addedUniqueEnch = true;
        }

        if (!sSpellItemEnchantmentStore.LookupEntry(TEST_EQ_ENCH_LIMIT))
        {
            auto* ench = new SpellItemEnchantmentEntry();
            std::memset(ench, 0, sizeof(SpellItemEnchantmentEntry));
            ench->ID = TEST_EQ_ENCH_LIMIT;
            ench->type[0] = ITEM_ENCHANTMENT_TYPE_STAT;
            ench->amount[0] = 10;
            ench->spellid[0] = ITEM_MOD_STAMINA;
            ench->GemID = TEST_EQ_LIMIT_GEM;
            sSpellItemEnchantmentStore.SetEntry(TEST_EQ_ENCH_LIMIT, ench);
            _addedLimitEnch = true;
        }

        for (uint32 skill : { SKILL_SWORDS, SKILL_2H_SWORDS, SKILL_SHIELD, SKILL_BOWS })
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

    void ConfigurePlayer(TestPlayer* player, std::string const& name)
    {
        player->SetName(name);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 3, POWER_MANA);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->setTeamId(TEAM_ALLIANCE);
        player->SetLevel(80);
        player->SetCreateHealth(1000);
        player->SetCreateMana(1000);
        player->HandleStatFlatModifier(UNIT_MOD_STAT_STAMINA, BASE_VALUE, 20.0f, true);
        player->UpdateMaxHealth();
        player->UpdateMaxPower(POWER_MANA);
        player->SetHealth(player->GetMaxHealth());
        player->SetPower(POWER_MANA, player->GetMaxPower(POWER_MANA));
        player->SetSkill(SKILL_SWORDS, 1, 400, 400);
        player->SetSkill(SKILL_2H_SWORDS, 1, 400, 400);
        player->SetSkill(SKILL_SHIELD, 1, 400, 400);
        player->SetSkill(SKILL_BOWS, 1, 400, 400);
        player->SetCanDualWield(true);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(player);
    }

    Item* StoreAt(uint8 bag, uint8 slot, uint32 entry)
    {
        ItemPosCountVec dest;
        if (Tester->CanStoreNewItem(bag, slot, dest, entry, 1) != EQUIP_ERR_OK)
            return nullptr;

        return Tester->StoreNewItem(dest, entry, true);
    }

    void FillBackpack()
    {
        for (uint8 s = INVENTORY_SLOT_ITEM_START; s < INVENTORY_SLOT_ITEM_END; ++s)
            if (!Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, s))
                StoreAt(INVENTORY_SLOT_BAG_0, s, TEST_EQ_FILLER);
    }

    void OpenTradeWithPeer()
    {
        WorldPacket initPkt(CMSG_INITIATE_TRADE, 8);
        initPkt << Peer->GetGUID();
        Tester->GetSession()->HandleInitiateTradeOpcode(initPkt);

        WorldPacket beginPkt(CMSG_BEGIN_TRADE, 0);
        Peer->GetSession()->HandleBeginTradeOpcode(beginPkt);
    }

    void SendUseSet(std::array<uint64, EQUIPMENT_SLOT_END> const& rawGuids)
    {
        WorldPacket pkt(CMSG_EQUIPMENT_SET_USE, EQUIPMENT_SLOT_END * 11);
        for (uint32 i = 0; i < EQUIPMENT_SLOT_END; ++i)
        {
            pkt.appendPackGUID(rawGuids[i]);
            pkt << uint8(0) << uint8(0);
        }

        Tester->GetSession()->HandleEquipmentSetUse(pkt);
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

    static std::array<uint64, EQUIPMENT_SLOT_END> AllIgnored()
    {
        std::array<uint64, EQUIPMENT_SLOT_END> guids;
        guids.fill(1);
        return guids;
    }

    TestPlayer* Tester = nullptr;
    TestPlayer* Peer = nullptr;
    SpellDurationEntry PermanentDuration{};
    std::unique_ptr<SpellInfo> TitansGripSpell;

private:
    PlayerSocial* _socialTester = nullptr;
    PlayerSocial* _socialPeer = nullptr;
    ItemTemplate _engBag{};
    ItemTemplate _engHelm{};
    ItemTemplate _normalHelm{};
    ItemTemplate _uniqueRing{};
    ItemTemplate _plainRing{};
    ItemTemplate _gemHelm{};
    ItemTemplate _gemChest{};
    ItemTemplate _plainChest{};
    ItemTemplate _uniqueGem{};
    ItemTemplate _limitGem{};
    ItemTemplate _oneHandA{};
    ItemTemplate _shield{};
    ItemTemplate _twoHandA{};
    ItemTemplate _twoHandB{};
    ItemTemplate _filler{};
    ItemTemplate _engHelmMage{};
    ItemTemplate _uniqueTrinket{};
    ItemTemplate _engTrinket{};
    ItemTemplate _rangedA{};
    ItemTemplate _rangedB{};
    std::size_t _oldTemplateSize = 0;
    bool _addedLimitCat = false;
    bool _addedUniqueEnch = false;
    bool _addedLimitEnch = false;
    std::vector<uint32> _addedSkills;
};
}

TEST_F(EquipmentSetUseTest, SpecialtyBagSwapFallbackRefusalAndAutoEquip)
{
    Item* engBag = Item::CreateItem(TEST_EQ_ENG_BAG, 1, Tester);
    ASSERT_NE(engBag, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_BAG_START), engBag, true), nullptr);

    Item* normalHelm = Item::CreateItem(TEST_EQ_NORMAL_HELM, 1, Tester);
    ASSERT_NE(normalHelm, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), normalHelm, true), nullptr);

    Item* engHelm = StoreAt(INVENTORY_SLOT_BAG_START, 0, TEST_EQ_ENG_HELM);
    ASSERT_NE(engHelm, nullptr);

    // 1) Normal backpack has free space: replaced helm lands in backpack and goggles equip cleanly.
    auto set = AllIgnored();
    set[EQUIPMENT_SLOT_HEAD] = engHelm->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), engHelm);
    EXPECT_EQ(normalHelm->GetBagSlot(), INVENTORY_SLOT_BAG_0);
    EXPECT_TRUE(EquipmentSetPacketCapture::EquipErrors.empty());
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);

    // 2) Auto-equip handler from a special bag still works cleanly too.
    Tester->SwapItem(normalHelm->GetPos(), Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD));
    Tester->SwapItem(engHelm->GetPos(), Pos(INVENTORY_SLOT_BAG_START, 0));
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), normalHelm);

    EquipmentSetPacketCapture::Clear();
    SendAutoEquip(engHelm);

    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), engHelm);
    EXPECT_EQ(normalHelm->GetBagSlot(), INVENTORY_SLOT_BAG_0);
    EXPECT_TRUE(EquipmentSetPacketCapture::EquipErrors.empty());

    // Put normalHelm back on Head and engHelm back in special bag.
    Tester->SwapItem(normalHelm->GetPos(), Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD));
    Tester->SwapItem(engHelm->GetPos(), Pos(INVENTORY_SLOT_BAG_START, 0));

    // 3) Refused new item (wrong class) from a special bag keeps the worn helm.
    Item* mageEngHelm = StoreAt(INVENTORY_SLOT_BAG_START, 1, TEST_EQ_ENG_HELM_MAGE);
    ASSERT_NE(mageEngHelm, nullptr);

    set = AllIgnored();
    set[EQUIPMENT_SLOT_HEAD] = mageEngHelm->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), normalHelm);
    EXPECT_EQ(mageEngHelm->GetBagSlot(), INVENTORY_SLOT_BAG_START);
    ASSERT_EQ(EquipmentSetPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::EquipErrors[0], uint8(EQUIP_ERR_YOU_CAN_NEVER_USE_THAT_ITEM));
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 1u);

    // 4) Special-bag swap refused due to open trade keeps all slots untouched.
    OpenTradeWithPeer();
    ASSERT_NE(Tester->GetTradeData(), nullptr);
    Tester->GetTradeData()->SetItem(TradeSlots(0), engHelm);

    set = AllIgnored();
    set[EQUIPMENT_SLOT_HEAD] = engHelm->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), normalHelm);
    EXPECT_EQ(engHelm->GetBagSlot(), INVENTORY_SLOT_BAG_START);
    ASSERT_EQ(EquipmentSetPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::EquipErrors[0], uint8(EQUIP_ERR_CANT_DO_RIGHT_NOW));
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 1u);
    Tester->TradeCancel(false);

    // 5) Special-bag swap refused due to no room (0 free slots) leaves all slots intact.
    Item* chest = Item::CreateItem(TEST_EQ_PLAIN_CHEST, 1, Tester);
    ASSERT_NE(chest, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), chest, true), nullptr);
    FillBackpack();

    set = AllIgnored();
    set[EQUIPMENT_SLOT_HEAD] = engHelm->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_CHEST] = 0;

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), normalHelm);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), chest);
    EXPECT_EQ(engHelm->GetBagSlot(), INVENTORY_SLOT_BAG_START);
    EXPECT_TRUE(EquipmentSetPacketCapture::EquipErrors.empty());
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 4u);

    // 6) With 1 free slot, Chest (slot 4) empties into it and then Trinket 1 (slot 12) special-bag swap hits
    //    no room, returning result 4 and rolling Chest back on.
    Item* uniqueTrinket = Item::CreateItem(TEST_EQ_UNIQUE_TRINKET, 1, Tester);
    ASSERT_NE(uniqueTrinket, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), uniqueTrinket, true), nullptr);
    Item* engTrinket = StoreAt(INVENTORY_SLOT_BAG_START, 2, TEST_EQ_ENG_TRINKET);
    ASSERT_NE(engTrinket, nullptr);
    Tester->DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);

    set = AllIgnored();
    set[EQUIPMENT_SLOT_CHEST] = 0;
    set[EQUIPMENT_SLOT_TRINKET1] = engTrinket->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), chest);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), uniqueTrinket);
    EXPECT_EQ(engTrinket->GetBagSlot(), INVENTORY_SLOT_BAG_START);
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 4u);
}

TEST_F(EquipmentSetUseTest, PairedMovesAndSpecialtyTrinketWithFullBags)
{
    Item* uniqueRing = Item::CreateItem(TEST_EQ_UNIQUE_RING, 1, Tester);
    ASSERT_NE(uniqueRing, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1), uniqueRing, true), nullptr);
    FillBackpack();

    // 1) Finger 1 empty, Finger 2 gets uniqueRing with 0 free bag slots: moves directly without unequipping first.
    auto set = AllIgnored();
    set[EQUIPMENT_SLOT_FINGER1] = 0;
    set[EQUIPMENT_SLOT_FINGER2] = uniqueRing->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1), nullptr);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2), uniqueRing);
    EXPECT_TRUE(EquipmentSetPacketCapture::EquipErrors.empty());
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);

    // 2) Reverse direction (Finger 2 -> Finger 1) and swapping two rings with full bags.
    set = AllIgnored();
    set[EQUIPMENT_SLOT_FINGER1] = uniqueRing->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_FINGER2] = 0;

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1), uniqueRing);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2), nullptr);
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);

    Item* plainRing = Item::CreateItem(TEST_EQ_PLAIN_RING, 1, Tester);
    ASSERT_NE(plainRing, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2), plainRing, true), nullptr);

    set = AllIgnored();
    set[EQUIPMENT_SLOT_FINGER1] = plainRing->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_FINGER2] = uniqueRing->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1), plainRing);
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2), uniqueRing);
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);

    // 3) Unique ring moves from Finger 1 to empty Finger 2 while Finger 1 gets a new ring from bags.
    Tester->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1, true);
    Tester->RemoveItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2, true);
    Tester->DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);
    Item* bagRing = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_EQ_PLAIN_RING);
    ASSERT_NE(bagRing, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1), uniqueRing, true), nullptr);

    set = AllIgnored();
    set[EQUIPMENT_SLOT_FINGER1] = bagRing->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_FINGER2] = uniqueRing->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1), bagRing);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2), uniqueRing);
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);

    // 4) Special-bag trinket replacing UniqueTrinket in Trinket 1 while Trinket 2 takes UniqueTrinket (full bags).
    Item* engBag = Item::CreateItem(TEST_EQ_ENG_BAG, 1, Tester);
    ASSERT_NE(engBag, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_BAG_START), engBag, true), nullptr);
    Item* uniqueTrinket = Item::CreateItem(TEST_EQ_UNIQUE_TRINKET, 1, Tester);
    ASSERT_NE(uniqueTrinket, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), uniqueTrinket, true), nullptr);
    Item* engTrinket = StoreAt(INVENTORY_SLOT_BAG_START, 0, TEST_EQ_ENG_TRINKET);
    ASSERT_NE(engTrinket, nullptr);

    set = AllIgnored();
    set[EQUIPMENT_SLOT_TRINKET1] = engTrinket->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_TRINKET2] = uniqueTrinket->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), engTrinket);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET2), uniqueTrinket);
    EXPECT_TRUE(EquipmentSetPacketCapture::EquipErrors.empty());
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);

    // 5) Main hand -> empty off hand with full bags.
    Item* oneHand = Item::CreateItem(TEST_EQ_ONEHAND_A, 1, Tester);
    ASSERT_NE(oneHand, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), oneHand, true), nullptr);

    set = AllIgnored();
    set[EQUIPMENT_SLOT_MAINHAND] = 0;
    set[EQUIPMENT_SLOT_OFFHAND] = oneHand->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), nullptr);
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), oneHand);
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);

    // 6) Main hand -> off hand holding a shield, MH empty in set, with free bag space: shield goes to bag.
    Tester->RemoveItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND, true);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), oneHand, true), nullptr);
    Item* shield = Item::CreateItem(TEST_EQ_SHIELD, 1, Tester);
    ASSERT_NE(shield, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), shield, true), nullptr);
    Tester->DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, true);

    set = AllIgnored();
    set[EQUIPMENT_SLOT_MAINHAND] = 0;
    set[EQUIPMENT_SLOT_OFFHAND] = oneHand->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), nullptr);
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), oneHand);
    EXPECT_EQ(shield->GetBagSlot(), INVENTORY_SLOT_BAG_0);
    EXPECT_TRUE(EquipmentSetPacketCapture::EquipErrors.empty());
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);
}

TEST_F(EquipmentSetUseTest, UniqueGemMovesFromChestToHeadWithFullBags)
{
    Item* normalHelm = Item::CreateItem(TEST_EQ_NORMAL_HELM, 1, Tester);
    ASSERT_NE(normalHelm, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), normalHelm, true), nullptr);

    Item* gemChest = Item::CreateItem(TEST_EQ_GEM_CHEST, 1, Tester);
    ASSERT_NE(gemChest, nullptr);
    gemChest->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_EQ_ENCH_UNIQUE, 0, 0);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), gemChest, true), nullptr);

    Item* gemHelm = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_EQ_GEM_HELM);
    ASSERT_NE(gemHelm, nullptr);
    gemHelm->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_EQ_ENCH_UNIQUE, 0, 0);

    Item* plainChest = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, TEST_EQ_PLAIN_CHEST);
    ASSERT_NE(plainChest, nullptr);
    FillBackpack();

    auto set = AllIgnored();
    set[EQUIPMENT_SLOT_HEAD] = gemHelm->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_CHEST] = plainChest->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), gemHelm);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), plainChest);
    EXPECT_TRUE(EquipmentSetPacketCapture::EquipErrors.empty());
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);
}

TEST_F(EquipmentSetUseTest, LimitCategoryGemMovesFromChestToHeadWithFullBags)
{
    Item* normalHelm = Item::CreateItem(TEST_EQ_NORMAL_HELM, 1, Tester);
    ASSERT_NE(normalHelm, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), normalHelm, true), nullptr);

    Item* gemChest = Item::CreateItem(TEST_EQ_GEM_CHEST, 1, Tester);
    ASSERT_NE(gemChest, nullptr);
    gemChest->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_EQ_ENCH_LIMIT, 0, 0);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), gemChest, true), nullptr);

    Item* gemHelm = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_EQ_GEM_HELM);
    ASSERT_NE(gemHelm, nullptr);
    gemHelm->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_EQ_ENCH_LIMIT, 0, 0);

    Item* plainChest = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, TEST_EQ_PLAIN_CHEST);
    ASSERT_NE(plainChest, nullptr);
    FillBackpack();

    auto set = AllIgnored();
    set[EQUIPMENT_SLOT_HEAD] = gemHelm->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_CHEST] = plainChest->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), gemHelm);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), plainChest);
    EXPECT_TRUE(EquipmentSetPacketCapture::EquipErrors.empty());
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);
}

TEST_F(EquipmentSetUseTest, OffhandWaitsForDeferredMainhandWithUniqueGemRanged)
{
    Item* twoHand = Item::CreateItem(TEST_EQ_TWOHAND_A, 1, Tester);
    Item* gemRanged = Item::CreateItem(TEST_EQ_RANGED_A, 1, Tester);
    ASSERT_NE(twoHand, nullptr);
    ASSERT_NE(gemRanged, nullptr);
    gemRanged->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_EQ_ENCH_UNIQUE, 0, 0);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), twoHand, true), nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED), gemRanged, true), nullptr);

    Item* gemOneHand = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_EQ_ONEHAND_A);
    Item* bagShield = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, TEST_EQ_SHIELD);
    Item* plainRanged = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 2, TEST_EQ_RANGED_B);
    ASSERT_NE(gemOneHand, nullptr);
    ASSERT_NE(bagShield, nullptr);
    ASSERT_NE(plainRanged, nullptr);
    gemOneHand->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_EQ_ENCH_UNIQUE, 0, 0);
    FillBackpack();

    auto set = AllIgnored();
    set[EQUIPMENT_SLOT_MAINHAND] = gemOneHand->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_OFFHAND] = bagShield->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_RANGED] = plainRanged->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), gemOneHand);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), bagShield);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED), plainRanged);
    EXPECT_TRUE(EquipmentSetPacketCapture::EquipErrors.empty());
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);
}

// A set saved with Titan's Grip, used without it
TEST_F(EquipmentSetUseTest, ShieldTakenOffByTheDeferredTwoHanderIsReported)
{
    Item* oneHand = Item::CreateItem(TEST_EQ_ONEHAND_A, 1, Tester);
    Item* gemRanged = Item::CreateItem(TEST_EQ_RANGED_A, 1, Tester);
    ASSERT_NE(oneHand, nullptr);
    ASSERT_NE(gemRanged, nullptr);
    gemRanged->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_EQ_ENCH_UNIQUE, 0, 0);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), oneHand, true), nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED), gemRanged, true), nullptr);

    Item* gemTwoHand = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_EQ_TWOHAND_A);
    Item* bagShield = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, TEST_EQ_SHIELD);
    Item* plainRanged = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 2, TEST_EQ_RANGED_B);
    ASSERT_NE(gemTwoHand, nullptr);
    ASSERT_NE(bagShield, nullptr);
    ASSERT_NE(plainRanged, nullptr);
    gemTwoHand->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_EQ_ENCH_UNIQUE, 0, 0);

    auto set = AllIgnored();
    set[EQUIPMENT_SLOT_MAINHAND] = gemTwoHand->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_OFFHAND] = bagShield->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_RANGED] = plainRanged->GetGUID().GetRawValue();

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), gemTwoHand);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), nullptr);
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 1u);
}

TEST_F(EquipmentSetUseTest, UnequippingOffhandWeaponClearsTitansGripPenalty)
{
    Tester->SetCanTitanGrip(true);
    PermanentDuration.Duration[0] = -1;
    TitansGripSpell = SpellInfoBuilder()
        .WithId(SPELL_TITANS_GRIP_MOD)
        .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE)
        .WithEffectBasePoints(0, 0)
        .WithEffectMiscValue(0, SPELL_SCHOOL_MASK_NORMAL)
        .BuildUnique();
    TitansGripSpell->DurationEntry = &PermanentDuration;

    Aura* tgAura = Tester->AddAura(TitansGripSpell.get(), 0x1, Tester);
    ASSERT_NE(tgAura, nullptr);

    Item* mh = Item::CreateItem(TEST_EQ_TWOHAND_A, 1, Tester);
    Item* oh = Item::CreateItem(TEST_EQ_TWOHAND_B, 1, Tester);
    ASSERT_NE(mh, nullptr);
    ASSERT_NE(oh, nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), mh, true), nullptr);
    ASSERT_NE(Tester->EquipItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), oh, true), nullptr);
    Tester->UpdateTitansGrip();
    ASSERT_NE(tgAura->GetEffect(EFFECT_0), nullptr);
    ASSERT_EQ(tgAura->GetEffect(EFFECT_0)->GetAmount(), -10);

    auto set = AllIgnored();
    set[EQUIPMENT_SLOT_MAINHAND] = mh->GetGUID().GetRawValue();
    set[EQUIPMENT_SLOT_OFFHAND] = 0;

    EquipmentSetPacketCapture::Clear();
    SendUseSet(set);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), mh);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), nullptr);
    EXPECT_EQ(tgAura->GetEffect(EFFECT_0)->GetAmount(), 0);
    ASSERT_EQ(EquipmentSetPacketCapture::SetResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SetResults[0], 0u);
}
