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
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "Common.h"
#include "DBCEnums.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/AllItemScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "TestMap.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ARENA_ID = 909501;
constexpr uint32 TEST_ITEM_ID = 99511;
constexpr uint32 SHORT_SPELL_ID = 99513;
constexpr uint32 LONG_SPELL_ID = 99514;
constexpr uint32 BATTLEGROUND_SPELL_ID = 99515;
constexpr int32 MAX_ARENA_CD = 15 * MINUTE * IN_MILLISECONDS;

bool gCapturing = false;
std::vector<std::pair<uint8, ObjectGuid>> gEquipErrors;
std::vector<uint32> gUsedItems;

class ArenaEquipErrorCapture : public ServerScript
{
public:
    ArenaEquipErrorCapture() : ServerScript("UseItemArenaEquipErrorCapture", { SERVERHOOK_ON_PACKET_SENT }) { }
    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (!gCapturing || packet.GetOpcode() != SMSG_INVENTORY_CHANGE_FAILURE)
            return;

        WorldPacket copy(packet);
        uint8 result = 0;
        copy >> result;
        gEquipErrors.emplace_back(result, result != EQUIP_ERR_OK ? copy.read<ObjectGuid>() : ObjectGuid::Empty);
    }
};

class ArenaItemUseCapture : public AllItemScript
{
public:
    ArenaItemUseCapture() : AllItemScript("UseItemArenaItemUseCapture") { }
    bool CanItemUse(Player* /*player*/, Item* item, SpellCastTargets const& /*targets*/) override
    {
        if (!gCapturing)
            return false;

        gUsedItems.push_back(item->GetEntry());
        return true;
    }
};

class UseItemArenaTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        static ArenaEquipErrorCapture* equipErr = new ArenaEquipErrorCapture();
        static ArenaItemUseCapture* itemUse = new ArenaItemUseCapture();
        (void)equipErr;
        (void)itemUse;
        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        Tmpl.ItemId = TEST_ITEM_ID;
        Tmpl.Class = ITEM_CLASS_CONSUMABLE;
        Tmpl.InventoryType = INVTYPE_NON_EQUIP;
        Tmpl.AllowableClass = -1;
        Tmpl.AllowableRace = -1;
        Tmpl.Stackable = 20;
        Tmpl.Spells[0] = { static_cast<int32>(SHORT_SPELL_ID), ITEM_SPELLTRIGGER_ON_USE, 0, 0.0f, -1, 0, -1 };
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldSize = templates->size();
        if (templates->size() <= TEST_ITEM_ID)
            templates->resize(TEST_ITEM_ID + 1);

        _oldTmpl = (*templates)[TEST_ITEM_ID];
        (*templates)[TEST_ITEM_ID] = &Tmpl;
        SpellInfo* shortSpell = SpellInfoBuilder().WithId(SHORT_SPELL_ID).Build();
        shortSpell->RecoveryTime = 60 * IN_MILLISECONDS;
        sSpellMgr->SetSpellInfoForTest(SHORT_SPELL_ID, shortSpell);
        SpellInfo* longSpell = SpellInfoBuilder().WithId(LONG_SPELL_ID).Build();
        longSpell->CategoryRecoveryTime = 20 * MINUTE * IN_MILLISECONDS;
        sSpellMgr->SetSpellInfoForTest(LONG_SPELL_ID, longSpell);
        _player = CreateTestPlayer(9511, "Arenauser");
        _player->SetLevel(80);
        _arena = std::make_unique<Battleground>();
        _arena->SetBgTypeID(BATTLEGROUND_AA);
        _arena->SetInstanceID(TEST_ARENA_ID);
        _arena->SetArenaorBGType(true);
        _arena->SetBgMap(reinterpret_cast<BattlegroundMap*>(GetTestMap()));
        sBattlegroundMgr->AddBattleground(_arena.get());
        SetInArena(true);
        _item = std::make_unique<Item>();
        ASSERT_TRUE(_item->Create(1, TEST_ITEM_ID, _player));
        _player->VisualizeItem(INVENTORY_SLOT_ITEM_START, _item.get());
        gCapturing = true;
    }

    void TearDown() override
    {
        gCapturing = false;
        gEquipErrors.clear();
        gUsedItems.clear();
        if (_item && _player)
            _player->RemoveItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, false);

        _item.reset();
        if (_player)
            SetInArena(false);

        if (_arena)
            _arena->SetBgMap(nullptr);

        _arena.reset();
        IntegrationTestFixture::TearDown();
        sSpellMgr->SetSpellInfoForTest(SHORT_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(LONG_SPELL_ID, nullptr);
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_ITEM_ID] = _oldTmpl;
        templates->resize(_oldSize);
    }

    void SetInArena(bool inArena) const
    {
        _player->SetBattlegroundId(inArena ? TEST_ARENA_ID : 0, inArena ? BATTLEGROUND_AA : BATTLEGROUND_TYPE_NONE,
            inArena ? 0 : PLAYER_MAX_BATTLEGROUND_QUEUES, false, false, inArena ? TEAM_ALLIANCE : TEAM_NEUTRAL);
    }

    void UseAndExpect(bool allowed, uint32 spellId = SHORT_SPELL_ID)
    {
        gEquipErrors.clear();
        gUsedItems.clear();
        WorldPacket packet(CMSG_USE_ITEM, 1 + 1 + 1 + 4 + 8 + 4 + 1 + 4);
        packet << uint8(INVENTORY_SLOT_BAG_0) << uint8(INVENTORY_SLOT_ITEM_START) << uint8(1) << spellId;
        packet << _item->GetGUID() << uint32(0) << uint8(0) << uint32(TARGET_FLAG_NONE);
        _player->GetSession()->HandleUseItemOpcode(packet);
        if (allowed)
        {
            EXPECT_TRUE(gEquipErrors.empty());
            EXPECT_EQ(gUsedItems, std::vector<uint32>{ TEST_ITEM_ID });
        }
        else
        {
            EXPECT_TRUE(gUsedItems.empty());
            EXPECT_EQ(gEquipErrors, (std::vector<std::pair<uint8, ObjectGuid>>{
                { uint8(EQUIP_ERR_NOT_DURING_ARENA_MATCH), _item->GetGUID() } }));
        }
    }

    SpellCastResult CheckBattlegroundSpell(uint32 mapType)
    {
        GetTestMap()->SetMapType(mapType);
        std::unique_ptr<SpellInfo> info = SpellInfoBuilder().WithId(BATTLEGROUND_SPELL_ID).BuildUnique();
        info->AttributesEx3 = SPELL_ATTR3_ONLY_BATTLEGROUNDS;
        return Spell(_player, info.get(), TRIGGERED_FULL_MASK).CheckCast(true);
    }

    ItemTemplate Tmpl{};

private:
    ItemTemplate* _oldTmpl = nullptr;
    std::size_t _oldSize = 0;
    std::unique_ptr<Item> _item;
    std::unique_ptr<Battleground> _arena;
    TestPlayer* _player = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(UseItemArenaTest, ArenaItemUseChecksFlagsChargesBondingAndCooldowns)
{
    UseAndExpect(true);
    Tmpl.Flags = ITEM_FLAG_NOT_USEABLE_IN_ARENA;
    UseAndExpect(false);
    Tmpl.Flags = ItemFlags(ITEM_FLAG_NOT_USEABLE_IN_ARENA | ITEM_FLAG_IGNORE_DEFAULT_ARENA_RESTRICTIONS);
    UseAndExpect(true);
    Tmpl.Flags = ItemFlags(0);
    Tmpl.Class = ITEM_CLASS_TRADE_GOODS;
    Tmpl.Spells[0].SpellCharges = -1;
    UseAndExpect(false);
    Tmpl.Flags = ITEM_FLAG_IGNORE_DEFAULT_ARENA_RESTRICTIONS;
    UseAndExpect(true);
    Tmpl.Flags = ItemFlags(0);
    Tmpl.Spells[0].SpellCharges = 0;
    Tmpl.Bonding = BIND_QUEST_ITEM;
    UseAndExpect(false);
    SetInArena(false);
    UseAndExpect(true);
    SetInArena(true);
    Tmpl.Bonding = NO_BIND;
    Tmpl.Spells[0].SpellId = static_cast<int32>(LONG_SPELL_ID);
    Tmpl.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_EQUIP;
    Tmpl.Spells[0].SpellCharges = -1;
    Tmpl.Spells[1] = { static_cast<int32>(SHORT_SPELL_ID), ITEM_SPELLTRIGGER_ON_USE, 0, 0.0f, MAX_ARENA_CD, 0, 0 };
    UseAndExpect(true);
    Tmpl.Spells[1].SpellCooldown = MAX_ARENA_CD + 1;
    UseAndExpect(false);
    Tmpl.Spells[1].SpellCooldown = 0;
    Tmpl.Spells[1].SpellCategoryCooldown = MAX_ARENA_CD + 1;
    UseAndExpect(false);
    Tmpl.Spells[1] = { static_cast<int32>(LONG_SPELL_ID), ITEM_SPELLTRIGGER_ON_USE, 0, 0.0f, -1, 0, -1 };
    UseAndExpect(false, LONG_SPELL_ID);
}

TEST_F(UseItemArenaTest, SpellForBattlegroundsFailsInArena)
{
    EXPECT_EQ(CheckBattlegroundSpell(MAP_ARENA), SPELL_FAILED_ONLY_BATTLEGROUNDS);
    EXPECT_EQ(CheckBattlegroundSpell(MAP_BATTLEGROUND), SPELL_CAST_OK);
}
