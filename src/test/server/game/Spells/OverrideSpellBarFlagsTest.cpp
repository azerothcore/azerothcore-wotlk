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
#include "CombatManager.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllItemScript.h"
#include "ScriptDefines/MiscScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <cstddef>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_OVERRIDE_ID = 9931, TEST_BAR_SPELL_ID = 99851, TEST_KNOWN_SPELL_ID = 99852;
constexpr uint32 TEST_ATTACK_SPELL_ID = 99853, TEST_RANGED_SPELL_ID = 99854, TEST_AUTOREPEAT_SPELL_ID = 99855;
constexpr uint32 TEST_ITEM_SPELL_ID = 99856, TEST_ITEM_ID = 99861, TEST_LOCK_ID = 99871;
constexpr uint8 TEST_CAST_COUNT = 5;
constexpr uint32 TEST_SPELL_IDS[] =
{
    TEST_BAR_SPELL_ID, TEST_KNOWN_SPELL_ID, TEST_ATTACK_SPELL_ID,
    TEST_RANGED_SPELL_ID, TEST_AUTOREPEAT_SPELL_ID, TEST_ITEM_SPELL_ID
};

struct CastFailedEntry { uint8 CastCount = 0; uint32 SpellId = 0; uint8 Reason = 0; };
struct InvFailureEntry { uint8 Result = 0; ObjectGuid ItemGuid; };

class OverrideBarPacketCapture : public ServerScript
{
public:
    OverrideBarPacketCapture() : ServerScript("OverrideBarPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Session || session != Session)
            return;

        WorldPacket copy(packet);
        if (copy.GetOpcode() == SMSG_CAST_FAILED)
        {
            CastFailedEntry e;
            copy >> e.CastCount >> e.SpellId >> e.Reason;
            CastFailed.push_back(e);
        }
        else if (copy.GetOpcode() == SMSG_INVENTORY_CHANGE_FAILURE)
        {
            InvFailureEntry e;
            copy >> e.Result >> e.ItemGuid;
            InvFailures.push_back(e);
        }
        else if (copy.GetOpcode() == SMSG_ATTACKSTOP)
        {
            ObjectGuid attacker, victim;
            copy >> attacker.ReadAsPacked() >> victim.ReadAsPacked();
            AttackStops.push_back(victim);
        }
    }

    inline static WorldSession* Session = nullptr;
    inline static std::vector<CastFailedEntry> CastFailed;
    inline static std::vector<InvFailureEntry> InvFailures;
    inline static std::vector<ObjectGuid> AttackStops;
};

class OverrideBarCastTracker : public MiscScript
{
public:
    OverrideBarCastTracker() : MiscScript("OverrideBarCastTracker", { MISCHOOK_VALIDATE_SPELL_AT_CAST_SPELL }) { }
    void ValidateSpellAtCastSpell(Player* player, uint32&, uint32& spellId, uint8&, uint8&) override
    {
        if (player == Tracked)
            Accepted.push_back(spellId);
    }
    inline static Player* Tracked = nullptr;
    inline static std::vector<uint32> Accepted;
};

class OverrideBarItemTracker : public AllItemScript
{
public:
    OverrideBarItemTracker() : AllItemScript("OverrideBarItemTracker") { }
    bool CanItemUse(Player* player, Item* item, SpellCastTargets const&) override
    {
        if (player != Tracked)
            return false;

        Used.push_back(item->GetEntry());
        return true;
    }
    inline static Player* Tracked = nullptr;
    inline static std::vector<uint32> Used;
};

void ResetCaptures(WorldSession* session, Player* player)
{
    OverrideBarPacketCapture::Session = session;
    OverrideBarPacketCapture::CastFailed.clear();
    OverrideBarPacketCapture::InvFailures.clear();
    OverrideBarPacketCapture::AttackStops.clear();
    OverrideBarCastTracker::Tracked = player;
    OverrideBarCastTracker::Accepted.clear();
    OverrideBarItemTracker::Tracked = player;
    OverrideBarItemTracker::Used.clear();
}

class OverrideSpellBarFlagsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        static bool const reg = (new OverrideBarPacketCapture(), new OverrideBarCastTracker(),
            new OverrideBarItemTracker(), true);
        (void)reg;

        for (uint32 id : TEST_SPELL_IDS)
        {
            SpellInfo* info = SpellInfoBuilder().WithId(id)
                .WithEffect(EFFECT_0, id == TEST_ATTACK_SPELL_ID ? SPELL_EFFECT_ATTACK : SPELL_EFFECT_DUMMY)
                .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER).Build();
            if (id == TEST_RANGED_SPELL_ID)
                info->Attributes |= SPELL_ATTR0_USES_RANGED_SLOT;
            else if (id == TEST_AUTOREPEAT_SPELL_ID)
                info->AttributesEx2 |= SPELL_ATTR2_AUTO_REPEAT;

            sSpellMgr->SetSpellInfoForTest(id, info);
        }

        _overrideEntry = new OverrideSpellDataEntry{};
        _overrideEntry->id = TEST_OVERRIDE_ID;
        _overrideEntry->spellId[0] = TEST_BAR_SPELL_ID;
        sOverrideSpellDataStore.SetEntry(TEST_OVERRIDE_ID, _overrideEntry);

        _itemTemplate = ItemTemplate{};
        _itemTemplate.ItemId = TEST_ITEM_ID;
        _itemTemplate.Class = ITEM_CLASS_CONSUMABLE;
        _itemTemplate.InventoryType = INVTYPE_NON_EQUIP;
        _itemTemplate.Flags = ITEM_FLAG_HAS_LOOT;
        _itemTemplate.LockID = TEST_LOCK_ID;
        _itemTemplate.AllowableClass = -1;
        _itemTemplate.AllowableRace = -1;
        _itemTemplate.Stackable = 20;
        _itemTemplate.Spells[0].SpellId = TEST_ITEM_SPELL_ID;
        _itemTemplate.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_ITEM_ID)
            templates->resize(TEST_ITEM_ID + 1, nullptr);

        _savedTemplate = (*templates)[TEST_ITEM_ID];
        (*templates)[TEST_ITEM_ID] = &_itemTemplate;
        _templateRegistered = true;

        _player = CreateTestPlayer(9851, "Baruser");
        _player->SetLevel(80);
        _player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        _player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        _player->SetMaxHealth(10000);
        _player->SetHealth(10000);
        _player->SetPhaseMask(1, false);
        ObjectAccessor::AddObject<Player>(_player);
        for (uint32 id : { TEST_KNOWN_SPELL_ID, TEST_ATTACK_SPELL_ID, TEST_RANGED_SPELL_ID, TEST_AUTOREPEAT_SPELL_ID })
            _player->GetSpellMap()[id] = new PlayerSpell{ PLAYERSPELL_UNCHANGED, true,
                static_cast<uint8>(1u << _player->GetActiveSpec()) };

        _enemy = CreateTestCreature(9852, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        _enemy->SetIsCombatDisallowed(false);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_enemy->GetGUID(), _enemy);
        ResetCaptures(_player->GetSession(), _player);
    }

    void TearDown() override
    {
        ResetCaptures(nullptr, nullptr);
        for (Unit* unit : { static_cast<Unit*>(_player), static_cast<Unit*>(_enemy) })
        {
            if (!unit)
                continue;

            unit->AttackStop();
            unit->GetCombatManager().EndAllCombat();
            unit->GetObjectVisibilityContainer().CleanVisibilityReferences();
        }
        if (_player)
        {
            if (_item)
            {
                _player->RemoveItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, false);
                _item.reset();
            }
            ObjectAccessor::RemoveObject<Player>(_player);
        }
        if (_enemy)
            GetTestMap()->GetObjectsStore().Remove<Creature>(_enemy->GetGUID());

        IntegrationTestFixture::TearDown();
        sOverrideSpellDataStore.SetEntry(TEST_OVERRIDE_ID, nullptr);
        _overrideEntry = nullptr;
        for (uint32 id : TEST_SPELL_IDS)
            sSpellMgr->SetSpellInfoForTest(id, nullptr);

        if (_templateRegistered)
        {
            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            (*templates)[TEST_ITEM_ID] = _savedTemplate;
            templates->resize(_oldTemplateSize);
            _templateRegistered = false;
        }
    }

    void SetOverrideBar(uint32 flags, uint16 overrideId = TEST_OVERRIDE_ID)
    {
        _overrideEntry->flags = flags;
        _player->SetUInt16Value(PLAYER_FIELD_BYTES2, PLAYER_BYTES_2_OVERRIDE_SPELLS_UINT16_OFFSET, overrideId);
    }
    bool SendCastSpell(uint32 spellId)
    {
        OverrideBarCastTracker::Accepted.clear();
        OverrideBarPacketCapture::CastFailed.clear();
        WorldPacket packet(CMSG_CAST_SPELL, 16);
        packet << TEST_CAST_COUNT << spellId << uint8(0) << uint32(TARGET_FLAG_NONE);
        _player->GetSession()->HandleCastSpellOpcode(packet);
        return std::ranges::find(OverrideBarCastTracker::Accepted, spellId) != OverrideBarCastTracker::Accepted.end();
    }
    void SendUseItem(Item* item)
    {
        OverrideBarItemTracker::Used.clear();
        OverrideBarPacketCapture::InvFailures.clear();
        WorldPacket packet(CMSG_USE_ITEM, 32);
        packet << uint8(INVENTORY_SLOT_BAG_0) << uint8(item->GetSlot()) << TEST_CAST_COUNT << TEST_ITEM_SPELL_ID;
        packet << item->GetGUID() << uint32(0) << uint8(0) << uint32(TARGET_FLAG_NONE);
        _player->GetSession()->HandleUseItemOpcode(packet);
    }
    void SendOpenItem(Item* item)
    {
        OverrideBarPacketCapture::InvFailures.clear();
        WorldPacket packet(CMSG_OPEN_ITEM, 2);
        packet << uint8(INVENTORY_SLOT_BAG_0) << uint8(item->GetSlot());
        _player->GetSession()->HandleOpenItemOpcode(packet);
    }
    void SendAttackSwing(ObjectGuid targetGuid)
    {
        OverrideBarPacketCapture::AttackStops.clear();
        WorldPacket packet(CMSG_ATTACKSWING, 8);
        packet << targetGuid;
        _player->GetSession()->HandleAttackSwingOpcode(packet);
    }

    OverrideSpellDataEntry* _overrideEntry = nullptr;
    ItemTemplate _itemTemplate{};
    ItemTemplate* _savedTemplate = nullptr;
    std::size_t _oldTemplateSize = 0;
    bool _templateRegistered = false;
    std::unique_ptr<Item> _item;
    TestPlayer* _player = nullptr;
    TestCreature* _enemy = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(OverrideSpellBarFlagsTest, CastSpellFollowsOverrideBarFlag)
{
    SetOverrideBar(0);
    EXPECT_FALSE(SendCastSpell(TEST_KNOWN_SPELL_ID));
    ASSERT_EQ(OverrideBarPacketCapture::CastFailed.size(), 1u);
    EXPECT_EQ(OverrideBarPacketCapture::CastFailed[0].CastCount, TEST_CAST_COUNT);
    EXPECT_EQ(OverrideBarPacketCapture::CastFailed[0].SpellId, TEST_KNOWN_SPELL_ID);
    EXPECT_EQ(OverrideBarPacketCapture::CastFailed[0].Reason, uint8(SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW));

    for (uint32 id : { TEST_BAR_SPELL_ID, TEST_ATTACK_SPELL_ID, TEST_RANGED_SPELL_ID, TEST_AUTOREPEAT_SPELL_ID })
        EXPECT_TRUE(SendCastSpell(id));

    for (uint32 flags : { uint32(OVERRIDE_SPELL_DATA_FLAG_ALLOW_OTHER_SPELLS), 0u })
    {
        SetOverrideBar(flags, flags ? TEST_OVERRIDE_ID : 0);
        EXPECT_TRUE(SendCastSpell(TEST_KNOWN_SPELL_ID));
    }
}

// cppcheck-suppress syntaxError
TEST_F(OverrideSpellBarFlagsTest, UseItemFollowsOverrideBarFlag)
{
    _item = std::make_unique<Item>();
    ASSERT_TRUE(_item->Create(INVENTORY_SLOT_ITEM_START + 1, TEST_ITEM_ID, _player));
    _player->VisualizeItem(INVENTORY_SLOT_ITEM_START, _item.get());
    SetOverrideBar(0);

    SendUseItem(_item.get());
    EXPECT_TRUE(OverrideBarItemTracker::Used.empty());
    ASSERT_EQ(OverrideBarPacketCapture::InvFailures.size(), 1u);
    EXPECT_EQ(OverrideBarPacketCapture::InvFailures[0].Result, uint8(EQUIP_ERR_CANT_DO_RIGHT_NOW));
    EXPECT_EQ(OverrideBarPacketCapture::InvFailures[0].ItemGuid, _item->GetGUID());

    SendOpenItem(_item.get());
    ASSERT_EQ(OverrideBarPacketCapture::InvFailures.size(), 1u);
    EXPECT_EQ(OverrideBarPacketCapture::InvFailures[0].Result, uint8(EQUIP_ERR_CANT_DO_RIGHT_NOW));

    for (uint32 flags : { uint32(OVERRIDE_SPELL_DATA_FLAG_ALLOW_ITEMS), 0u })
    {
        SetOverrideBar(flags, flags ? TEST_OVERRIDE_ID : 0);
        SendUseItem(_item.get());
        EXPECT_TRUE(OverrideBarPacketCapture::InvFailures.empty());
        ASSERT_EQ(OverrideBarItemTracker::Used.size(), 1u);
        EXPECT_EQ(OverrideBarItemTracker::Used[0], TEST_ITEM_ID);

        // not blocked by the bar, but the item is locked
        SendOpenItem(_item.get());
        ASSERT_EQ(OverrideBarPacketCapture::InvFailures.size(), 1u);
        EXPECT_EQ(OverrideBarPacketCapture::InvFailures[0].Result, uint8(EQUIP_ERR_ITEM_LOCKED));
    }
}

// cppcheck-suppress syntaxError
TEST_F(OverrideSpellBarFlagsTest, AttackSwingFollowsOverrideBarFlag)
{
    SetOverrideBar(0);
    SendAttackSwing(_enemy->GetGUID());
    EXPECT_EQ(_player->GetVictim(), nullptr);
    ASSERT_EQ(OverrideBarPacketCapture::AttackStops.size(), 1u);
    EXPECT_EQ(OverrideBarPacketCapture::AttackStops[0], _enemy->GetGUID());

    for (uint32 flags : { uint32(OVERRIDE_SPELL_DATA_FLAG_ALLOW_ATTACK), 0u })
    {
        SetOverrideBar(flags, flags ? TEST_OVERRIDE_ID : 0);
        SendAttackSwing(_enemy->GetGUID());
        EXPECT_EQ(_player->GetVictim(), _enemy);
        EXPECT_TRUE(OverrideBarPacketCapture::AttackStops.empty());
        _player->AttackStop();
    }
}
