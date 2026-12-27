/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "DBCStores.h"
#include "DBCStructure.h"
#include "GameTime.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <array>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

/*
 * Verifies weapon, movement, and charm state checks at cast start for player casts.
 */

namespace
{
constexpr uint32 TEST_MODEL_ID = 99850;

constexpr uint32 TEST_ITEM_DAGGER = 900850;
constexpr uint32 TEST_ITEM_SHIELD = 900851;
constexpr uint32 TEST_ITEM_REGULAR_USE = 900852;
constexpr uint32 TEST_ITEM_TRINKET_USE = 900853;
constexpr uint32 TEST_ITEM_END = 900854;

constexpr uint32 TEST_SPELL_REGULAR = 99860;
constexpr uint32 TEST_SPELL_NOT_ATTACK = 99861;
constexpr uint32 TEST_SPELL_FEAR_IMMUNE = 99862;
constexpr uint32 TEST_SPELL_SCHOOL_IMMUNE = 99863;
constexpr uint32 TEST_SPELL_PVP_TRINKET = 42292;
constexpr uint32 TEST_SPELL_EMFH = 59752;
constexpr uint32 TEST_SPELL_WOTF = 7744;
constexpr uint32 TEST_SPELL_POSSESS_CHARM = 99864;
constexpr uint32 TEST_SPELL_NO_IMMUNE_CHARM = 99865;
constexpr uint32 TEST_SPELL_WEAPON_AURA = 99866;
constexpr uint32 TEST_SPELL_MH_WEAPON_AURA = 99867;
constexpr uint32 TEST_SPELL_SHIELD_AURA = 99868;
constexpr uint32 TEST_SPELL_DISARM_MH = 99869;
constexpr uint32 TEST_SPELL_DISARM_OH = 99870;

struct CastFailedPacket
{
    uint8 CastCount = 0;
    uint32 SpellId = 0;
    uint8 Reason = 0;
    std::vector<uint32> Args;
};

class CastStateFailCapture : public ServerScript
{
public:
    CastStateFailCapture() : ServerScript("CastStateFailCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != Session || packet.GetOpcode() != SMSG_CAST_FAILED)
            return;

        WorldPacket copy(packet);
        CastFailedPacket failed;
        copy >> failed.CastCount >> failed.SpellId >> failed.Reason;
        while (copy.rpos() + sizeof(uint32) <= copy.size())
            failed.Args.push_back(copy.read<uint32>());

        Sent.push_back(failed);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CastStateFailCapture();
    }

    static void Clear()
    {
        Sent.clear();
    }

    inline static CastStateFailCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CastFailedPacket> Sent;
};

void LearnActiveSpell(Player* player, uint32 spellId)
{
    auto* spell = new PlayerSpell();
    spell->State = PLAYERSPELL_UNCHANGED;
    spell->Active = true;
    spell->specMask = 1;
    player->GetSpellMap()[spellId] = spell;
}

SpellEntry* MakeBaseSpellEntry(uint32 id)
{
    auto* entry = new SpellEntry{};
    entry->Id = id;
    entry->EquippedItemClass = -1;
    entry->SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    entry->Effect[0] = SPELL_EFFECT_DUMMY;
    entry->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
    for (auto& name : entry->SpellName)
        name = "";
    for (auto& rank : entry->Rank)
        rank = "";
    return entry;
}

class CastStateChecksTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_MODEL_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, displayInfo);

        auto registerSpell = [](SpellEntry* entry)
        {
            sSpellStore.SetEntry(entry->Id, entry);
            auto* spellInfo = new SpellInfo(entry);
            spellInfo->_LoadImmunityInfo();
            sSpellMgr->SetSpellInfoForTest(entry->Id, spellInfo);
        };

        registerSpell(MakeBaseSpellEntry(TEST_SPELL_REGULAR));

        SpellEntry* notAttack = MakeBaseSpellEntry(TEST_SPELL_NOT_ATTACK);
        notAttack->AttributesEx6 = SPELL_ATTR6_NOT_AN_ATTACK;
        registerSpell(notAttack);

        SpellEntry* fearImmune = MakeBaseSpellEntry(TEST_SPELL_FEAR_IMMUNE);
        fearImmune->AttributesEx = SPELL_ATTR1_IMMUNITY_PURGES_EFFECT;
        fearImmune->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        fearImmune->EffectApplyAuraName[0] = SPELL_AURA_MECHANIC_IMMUNITY;
        fearImmune->EffectMiscValue[0] = MECHANIC_FEAR;
        registerSpell(fearImmune);

        SpellEntry* schoolImmune = MakeBaseSpellEntry(TEST_SPELL_SCHOOL_IMMUNE);
        schoolImmune->AttributesEx = SPELL_ATTR1_IMMUNITY_PURGES_EFFECT;
        schoolImmune->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        schoolImmune->EffectApplyAuraName[0] = SPELL_AURA_SCHOOL_IMMUNITY;
        schoolImmune->EffectMiscValue[0] = SPELL_SCHOOL_MASK_ALL;
        registerSpell(schoolImmune);

        SpellEntry* pvpTrinket = MakeBaseSpellEntry(TEST_SPELL_PVP_TRINKET);
        pvpTrinket->AttributesEx = SPELL_ATTR1_IMMUNITY_PURGES_EFFECT;
        pvpTrinket->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        pvpTrinket->EffectApplyAuraName[0] = SPELL_AURA_MECHANIC_IMMUNITY;
        pvpTrinket->EffectMiscValue[0] = MECHANIC_CHARM;
        registerSpell(pvpTrinket);

        SpellEntry* emfh = MakeBaseSpellEntry(TEST_SPELL_EMFH);
        emfh->AttributesEx = SPELL_ATTR1_IMMUNITY_PURGES_EFFECT;
        emfh->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        emfh->EffectApplyAuraName[0] = SPELL_AURA_MECHANIC_IMMUNITY;
        emfh->EffectMiscValue[0] = MECHANIC_CHARM;
        registerSpell(emfh);

        SpellEntry* wotf = MakeBaseSpellEntry(TEST_SPELL_WOTF);
        wotf->AttributesEx = SPELL_ATTR1_IMMUNITY_PURGES_EFFECT;
        wotf->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        wotf->EffectApplyAuraName[0] = SPELL_AURA_MECHANIC_IMMUNITY;
        wotf->EffectMiscValue[0] = MECHANIC_FEAR;
        wotf->Effect[1] = SPELL_EFFECT_APPLY_AURA;
        wotf->EffectApplyAuraName[1] = SPELL_AURA_MECHANIC_IMMUNITY;
        wotf->EffectMiscValue[1] = MECHANIC_SLEEP;
        wotf->Effect[2] = SPELL_EFFECT_APPLY_AURA;
        wotf->EffectApplyAuraName[2] = SPELL_AURA_MECHANIC_IMMUNITY;
        wotf->EffectMiscValue[2] = MECHANIC_CHARM;
        registerSpell(wotf);
    }

    static void TearDownTestSuite()
    {
        for (uint32 id : { TEST_SPELL_REGULAR, TEST_SPELL_NOT_ATTACK, TEST_SPELL_FEAR_IMMUNE,
            TEST_SPELL_SCHOOL_IMMUNE, TEST_SPELL_PVP_TRINKET, TEST_SPELL_EMFH, TEST_SPELL_WOTF })
        {
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
            sSpellStore.SetEntry(id, nullptr);
        }

        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();
        CastStateFailCapture::EnsureRegistered();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() < TEST_ITEM_END)
            templates->resize(TEST_ITEM_END);

        AddTemplate(TEST_ITEM_DAGGER, ITEM_CLASS_WEAPON, ITEM_SUBCLASS_WEAPON_DAGGER, INVTYPE_WEAPONMAINHAND, 100);
        AddTemplate(TEST_ITEM_SHIELD, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_SHIELD, INVTYPE_SHIELD, 100);

        ItemTemplate& regItem = AddTemplate(
            TEST_ITEM_REGULAR_USE, ITEM_CLASS_CONSUMABLE, ITEM_SUBCLASS_CONSUMABLE, INVTYPE_NON_EQUIP, 0);
        regItem.Spells[0].SpellId = TEST_SPELL_REGULAR;
        regItem.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;

        ItemTemplate& trinketItem = AddTemplate(
            TEST_ITEM_TRINKET_USE, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_TRINKET, 0);
        trinketItem.Spells[0].SpellId = TEST_SPELL_PVP_TRINKET;
        trinketItem.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;

        _player = CreateTestPlayer(9851, "CastChecks");
        _player->SetLevel(80);
        _player->SetMaxHealth(10000);
        _player->SetHealth(10000);
        _player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        _player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        _player->SetDisplayId(TEST_MODEL_ID);
        _player->SetNativeDisplayId(TEST_MODEL_ID);
        _player->AddWeaponProficiency(1u << ITEM_SUBCLASS_WEAPON_DAGGER);
        _player->AddArmorProficiency(1u << ITEM_SUBCLASS_ARMOR_SHIELD);

        _charmer = CreateTestCreature(9852, 6, TEST_FACTION_HOSTILE_TO_ALL);
        _charmer->SetDisplayId(TEST_MODEL_ID);
        _charmer->SetNativeDisplayId(TEST_MODEL_ID);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_charmer->GetGUID(), _charmer);

        CastStateFailCapture::Session = _player->GetSession();
        CastStateFailCapture::Clear();
        CastStateFailCapture::Capturing = true;
    }

    void TearDown() override
    {
        CastStateFailCapture::Capturing = false;
        CastStateFailCapture::Session = nullptr;
        CastStateFailCapture::Clear();

        if (_player->IsCharmed())
            _player->RemoveCharmedBy(_player->GetCharmer());

        _player->RemoveAllAuras();
        _player->InterruptSpell(CURRENT_GENERIC_SPELL); // a finished cast stays there until the next unit update
        _player->m_Events.KillAllEvents(true);
        _charmer->RemoveAllAuras();
        _charmer->m_Events.KillAllEvents(true);
        _charmer->GetObjectVisibilityContainer().CleanVisibilityReferences();
        GetTestMap()->GetObjectsStore().Remove<Creature>(_charmer->GetGUID());

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 entry = TEST_ITEM_DAGGER; entry < TEST_ITEM_END; ++entry)
            (*templates)[entry] = nullptr;

        templates->resize(_oldTemplateSize);
    }

    ItemTemplate& AddTemplate(uint32 entry, uint32 itemClass, uint32 subClass, InventoryType invType, uint32 maxDur)
    {
        ItemTemplate& tmpl = _templates[entry - TEST_ITEM_DAGGER];
        tmpl = ItemTemplate{};
        tmpl.ItemId = entry;
        tmpl.Class = itemClass;
        tmpl.SubClass = subClass;
        tmpl.InventoryType = invType;
        tmpl.MaxDurability = maxDur;
        tmpl.Stackable = 1;
        tmpl.AllowableClass = -1;
        tmpl.AllowableRace = -1;
        if (itemClass == ITEM_CLASS_WEAPON)
            tmpl.Delay = 1800;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[entry] = &tmpl;
        return tmpl;
    }

    Item* StoreNew(uint32 entry)
    {
        ItemPosCountVec dest;
        EXPECT_EQ(_player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1), EQUIP_ERR_OK);
        Item* item = _player->StoreNewItem(dest, entry, true);
        EXPECT_NE(item, nullptr);
        return item;
    }

    Item* EquipNew(uint32 entry, uint8 slot)
    {
        Item* item = _player->EquipNewItem((INVENTORY_SLOT_BAG_0 << 8) | slot, entry, true);
        EXPECT_NE(item, nullptr);
        EXPECT_EQ(_player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot), item);
        return item;
    }

    // Auras point to the spell info: it is freed after they are removed in TearDown
    SpellInfo* Keep(std::unique_ptr<SpellInfo> info)
    {
        _spellInfos.push_back(std::move(info));
        return _spellInfos.back().get();
    }

    void SendClientCast(uint32 spellId, uint8 castCount)
    {
        WorldPacket pkt(CMSG_CAST_SPELL, 1 + 4 + 1 + 4);
        pkt << castCount << spellId << uint8(0) << uint32(TARGET_FLAG_NONE);
        _player->GetSession()->HandleCastSpellOpcode(pkt);
        _player->m_Events.Update(1);
    }

    void SendClientUseItem(Item* item, uint32 spellId, uint8 castCount)
    {
        WorldPacket pkt(CMSG_USE_ITEM, 1 + 1 + 1 + 4 + 8 + 4 + 1 + 4);
        pkt << item->GetBagSlot() << item->GetSlot() << castCount << spellId
            << item->GetGUID() << uint32(0) << uint8(0) << uint32(TARGET_FLAG_NONE);
        _player->GetSession()->HandleUseItemOpcode(pkt);
        _player->m_Events.Update(1);
    }

    TestPlayer* _player = nullptr;
    TestCreature* _charmer = nullptr;
    std::array<ItemTemplate, TEST_ITEM_END - TEST_ITEM_DAGGER> _templates{};
    std::size_t _oldTemplateSize = 0;
    std::vector<std::unique_ptr<SpellInfo>> _spellInfos;
};
}

// cppcheck-suppress syntaxError
TEST_F(CastStateChecksTest, WeaponRequirementAppliesToNonTriggeredAuraSpellCasts)
{
    SpellInfo* weaponAura = Keep(SpellInfoBuilder()
        .WithId(TEST_SPELL_WEAPON_AURA)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STUN)
        .BuildUnique());
    weaponAura->EquippedItemClass = ITEM_CLASS_WEAPON;
    weaponAura->EquippedItemSubClassMask = 1 << ITEM_SUBCLASS_WEAPON_DAGGER;

    SpellInfo* mhWeaponAura = Keep(SpellInfoBuilder()
        .WithId(TEST_SPELL_MH_WEAPON_AURA)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STUN)
        .BuildUnique());
    mhWeaponAura->EquippedItemClass = ITEM_CLASS_WEAPON;
    mhWeaponAura->EquippedItemSubClassMask = 1 << ITEM_SUBCLASS_WEAPON_DAGGER;
    mhWeaponAura->AttributesEx3 |= SPELL_ATTR3_REQUIRES_MAIN_HAND_WEAPON;

    SpellInfo* shieldAura = Keep(SpellInfoBuilder()
        .WithId(TEST_SPELL_SHIELD_AURA)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN)
        .BuildUnique());
    shieldAura->EquippedItemClass = ITEM_CLASS_ARMOR;
    shieldAura->EquippedItemSubClassMask = 1 << ITEM_SUBCLASS_ARMOR_SHIELD;

    auto check = [this](SpellInfo const* info, TriggerCastFlags flags = TRIGGERED_NONE, Item* targetItem = nullptr)
    {
        Spell spell(_player, info, flags);
        SpellCastTargets targets;
        if (targetItem)
            targets.SetItemTarget(targetItem);
        spell.InitExplicitTargets(targets);
        return spell.CheckItems();
    };

    // Empty weapon slots: non-triggered cast fails, triggered cast keeps existing behavior
    EXPECT_EQ(check(weaponAura), SPELL_FAILED_EQUIPPED_ITEM_CLASS);
    EXPECT_EQ(check(mhWeaponAura), SPELL_FAILED_EQUIPPED_ITEM_CLASS_MAINHAND);
    EXPECT_EQ(check(weaponAura, TRIGGERED_FULL_MASK), SPELL_CAST_OK);

    // Item-targeted spell targeting a fitting weapon in a bag still succeeds with empty hands
    Item* bagDagger = StoreNew(TEST_ITEM_DAGGER);
    EXPECT_EQ(check(weaponAura, TRIGGERED_NONE, bagDagger), SPELL_CAST_OK);

    // Equipping a usable fitting weapon allows the cast; breaking it refuses the cast
    Item* mainHandDagger = EquipNew(TEST_ITEM_DAGGER, EQUIPMENT_SLOT_MAINHAND);
    EXPECT_EQ(check(weaponAura), SPELL_CAST_OK);
    EXPECT_EQ(check(mhWeaponAura), SPELL_CAST_OK);

    mainHandDagger->SetUInt32Value(ITEM_FIELD_DURABILITY, 0);
    EXPECT_TRUE(mainHandDagger->IsBroken());
    EXPECT_EQ(check(weaponAura), SPELL_FAILED_EQUIPPED_ITEM_CLASS);
    mainHandDagger->SetUInt32Value(ITEM_FIELD_DURABILITY, 100);

    // Active weapon aura stays on disarm while casting a new one requires a usable weapon
    _player->AddAura(weaponAura, 1, _player);
    ASSERT_TRUE(_player->HasAura(TEST_SPELL_WEAPON_AURA));
    SpellInfo* disarmMh = Keep(SpellInfoBuilder()
        .WithId(TEST_SPELL_DISARM_MH)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DISARM)
        .BuildUnique());
    _player->AddAura(disarmMh, 1, _player);
    EXPECT_EQ(check(weaponAura), SPELL_FAILED_EQUIPPED_ITEM_CLASS);
    _player->RemoveItemDependentAurasAndCasts(nullptr);
    EXPECT_TRUE(_player->HasAura(TEST_SPELL_WEAPON_AURA));
    _player->RemoveAurasDueToSpell(TEST_SPELL_DISARM_MH);

    // Shield aura: disarmed offhand refuses new cast but preserves an already active aura
    EquipNew(TEST_ITEM_SHIELD, EQUIPMENT_SLOT_OFFHAND);
    EXPECT_EQ(check(shieldAura), SPELL_CAST_OK);
    _player->AddAura(shieldAura, 1, _player);
    ASSERT_TRUE(_player->HasAura(TEST_SPELL_SHIELD_AURA));
    SpellInfo* disarmOh = Keep(SpellInfoBuilder()
        .WithId(TEST_SPELL_DISARM_OH)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DISARM_OFFHAND)
        .BuildUnique());
    _player->AddAura(disarmOh, 1, _player);
    EXPECT_EQ(check(shieldAura), SPELL_FAILED_EQUIPPED_ITEM_CLASS);
    _player->RemoveItemDependentAurasAndCasts(nullptr);
    EXPECT_TRUE(_player->HasAura(TEST_SPELL_SHIELD_AURA));

    // Form spell without an equipped item class requirement still succeeds in Cat Form
    _player->SetShapeshiftForm(FORM_CAT);
    EXPECT_EQ(check(sSpellMgr->GetSpellInfo(TEST_SPELL_REGULAR)), SPELL_CAST_OK);
}

TEST_F(CastStateChecksTest, MovementCheckAppliesToChannelsAndMoveBreakInstantAuras)
{
    SpellInfo* instantMoveAura = Keep(SpellInfoBuilder()
        .WithId(99871)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_FEIGN_DEATH)
        .BuildUnique());
    instantMoveAura->InterruptFlags = SPELL_INTERRUPT_FLAG_MOVEMENT;
    instantMoveAura->AuraInterruptFlags = AURA_INTERRUPT_FLAG_MOVE | AURA_INTERRUPT_FLAG_TURNING;

    SpellInfo* channelMove = Keep(SpellInfoBuilder()
        .WithId(99872)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_HEAL)
        .BuildUnique());
    channelMove->AttributesEx = SPELL_ATTR1_IS_CHANNELED;
    channelMove->InterruptFlags = 0;
    channelMove->ChannelInterruptFlags = AURA_INTERRUPT_FLAG_MOVE;

    auto check = [](Unit* caster, SpellInfo const* info, TriggerCastFlags flags = TRIGGERED_NONE,
        SpellCastTargets const& targets = SpellCastTargets(), bool fromClient = true)
    {
        Spell spell(caster, info, flags);
        spell.SetFromClient(fromClient);
        spell.InitExplicitTargets(targets);
        return spell.CheckCast(true);
    };

    // Standing still: both casts succeed
    EXPECT_EQ(check(_player, instantMoveAura), SPELL_CAST_OK);
    EXPECT_EQ(check(_player, channelMove), SPELL_CAST_OK);

    // Every movement flag in the client's movement mask refuses both casts
    for (uint32 flag : { uint32(MOVEMENTFLAG_FORWARD), uint32(MOVEMENTFLAG_BACKWARD),
        uint32(MOVEMENTFLAG_STRAFE_LEFT), uint32(MOVEMENTFLAG_STRAFE_RIGHT),
        uint32(MOVEMENTFLAG_FALLING), uint32(MOVEMENTFLAG_ASCENDING), uint32(MOVEMENTFLAG_DESCENDING) })
    {
        _player->AddUnitMovementFlag(flag);
        EXPECT_EQ(check(_player, instantMoveAura), SPELL_FAILED_MOVING) << "flag=" << flag;
        EXPECT_EQ(check(_player, channelMove), SPELL_FAILED_MOVING) << "flag=" << flag;
        _player->RemoveUnitMovementFlag(flag);
    }

    // Turning or pitching alone is outside the movement mask and stays allowed
    for (uint32 flag : { uint32(MOVEMENTFLAG_LEFT), uint32(MOVEMENTFLAG_RIGHT),
        uint32(MOVEMENTFLAG_PITCH_UP), uint32(MOVEMENTFLAG_PITCH_DOWN) })
    {
        _player->AddUnitMovementFlag(flag);
        EXPECT_EQ(check(_player, instantMoveAura), SPELL_CAST_OK) << "flag=" << flag;
        EXPECT_EQ(check(_player, channelMove), SPELL_CAST_OK) << "flag=" << flag;
        _player->RemoveUnitMovementFlag(flag);
    }

    // Casts that the server starts, for example from a clicked object, are exempt
    _player->AddUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    EXPECT_EQ(check(_player, instantMoveAura, TRIGGERED_NONE, SpellCastTargets(), false), SPELL_CAST_OK);
    EXPECT_EQ(check(_player, channelMove, TRIGGERED_NONE, SpellCastTargets(), false), SPELL_CAST_OK);

    // Triggered casts, location-targeted spells (0x60), auto-repeat spells, and creature casters are exempt
    EXPECT_EQ(check(_player, instantMoveAura, TRIGGERED_FULL_MASK), SPELL_CAST_OK);
    EXPECT_EQ(check(_player, channelMove, TRIGGERED_FULL_MASK), SPELL_CAST_OK);

    instantMoveAura->Targets = TARGET_FLAG_DEST_LOCATION;
    channelMove->Targets = TARGET_FLAG_SOURCE_LOCATION;
    SpellCastTargets locTargets;
    locTargets.SetDst(*_player);
    locTargets.SetSrc(*_player);
    EXPECT_NE(check(_player, instantMoveAura, TRIGGERED_NONE, locTargets), SPELL_FAILED_MOVING);
    EXPECT_NE(check(_player, channelMove, TRIGGERED_NONE, locTargets), SPELL_FAILED_MOVING);
    instantMoveAura->Targets = 0;
    channelMove->Targets = 0;

    instantMoveAura->AttributesEx2 |= SPELL_ATTR2_AUTO_REPEAT;
    {
        Spell autoRepeatSpell(_player, instantMoveAura, TRIGGERED_NONE);
        autoRepeatSpell.SetAutoRepeat(false);
        autoRepeatSpell.SetFromClient();
        autoRepeatSpell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(autoRepeatSpell.CheckCast(true), SPELL_CAST_OK);
    }
    instantMoveAura->AttributesEx2 &= ~SPELL_ATTR2_AUTO_REPEAT;

    _charmer->AddUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    EXPECT_EQ(check(_charmer, instantMoveAura), SPELL_CAST_OK);
    EXPECT_EQ(check(_charmer, channelMove), SPELL_CAST_OK);
    _charmer->RemoveUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    _player->RemoveUnitMovementFlag(MOVEMENTFLAG_FORWARD);
}

TEST_F(CastStateChecksTest, CharmedPlayerClientCastsRequireCharmBreakingSpell)
{
    for (uint32 id : { TEST_SPELL_REGULAR, TEST_SPELL_NOT_ATTACK, TEST_SPELL_FEAR_IMMUNE,
        TEST_SPELL_SCHOOL_IMMUNE, TEST_SPELL_PVP_TRINKET, TEST_SPELL_EMFH, TEST_SPELL_WOTF })
        LearnActiveSpell(_player, id);

    SpellInfo* possessCharm = Keep(SpellInfoBuilder()
        .WithId(TEST_SPELL_POSSESS_CHARM)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_POSSESS)
        .BuildUnique());
    possessCharm->Mechanic = MECHANIC_CHARM;
    possessCharm->SchoolMask = SPELL_SCHOOL_MASK_SHADOW;
    possessCharm->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;

    // Apply possess charm with MECHANIC_CHARM
    _charmer->AddAura(possessCharm, 1, _player);
    ASSERT_TRUE(_player->IsCharmed());

    // Regular spell from the player's client fails with PREVENTED_BY_MECHANIC (MECHANIC_CHARM)
    CastStateFailCapture::Clear();
    SendClientCast(TEST_SPELL_REGULAR, 1);
    ASSERT_EQ(CastStateFailCapture::Sent.size(), 1u);
    EXPECT_EQ(CastStateFailCapture::Sent[0].Reason, uint8(SPELL_FAILED_PREVENTED_BY_MECHANIC));
    EXPECT_EQ(CastStateFailCapture::Sent[0].Args, std::vector<uint32>{ uint32(MECHANIC_CHARM) });

    // Spell with SPELL_ATTR6_NOT_AN_ATTACK is also refused while charmed
    CastStateFailCapture::Clear();
    SendClientCast(TEST_SPELL_NOT_ATTACK, 2);
    ASSERT_EQ(CastStateFailCapture::Sent.size(), 1u);
    EXPECT_EQ(CastStateFailCapture::Sent[0].Reason, uint8(SPELL_FAILED_PREVENTED_BY_MECHANIC));
    EXPECT_EQ(CastStateFailCapture::Sent[0].Args, std::vector<uint32>{ uint32(MECHANIC_CHARM) });

    // Immunity that does not cover charm still fails with MECHANIC_CHARM
    CastStateFailCapture::Clear();
    SendClientCast(TEST_SPELL_FEAR_IMMUNE, 3);
    ASSERT_EQ(CastStateFailCapture::Sent.size(), 1u);
    EXPECT_EQ(CastStateFailCapture::Sent[0].Reason, uint8(SPELL_FAILED_PREVENTED_BY_MECHANIC));
    EXPECT_EQ(CastStateFailCapture::Sent[0].Args, std::vector<uint32>{ uint32(MECHANIC_CHARM) });

    // PvP trinket, Every Man for Himself, and Will of the Forsaken end the charm
    for (uint32 escapeId : { TEST_SPELL_PVP_TRINKET, TEST_SPELL_EMFH, TEST_SPELL_WOTF })
    {
        if (!_player->IsCharmed())
            _charmer->AddAura(possessCharm, 1, _player);

        ASSERT_TRUE(_player->IsCharmed());
        _player->GetSpellHistory()->ResetAllCooldowns();
        _player->GetSpellHistory()->CancelGlobalCooldown(sSpellMgr->GetSpellInfo(escapeId));
        CastStateFailCapture::Clear();
        SendClientCast(escapeId, 3);
        EXPECT_TRUE(CastStateFailCapture::Sent.empty()) << "spell=" << escapeId;
        EXPECT_FALSE(_player->IsCharmed()) << "spell=" << escapeId;
        _player->RemoveAurasDueToSpell(escapeId); // its immunity would block the next charm
    }

    // Server/AI casts on the charmed player are not blocked
    _player->GetSpellHistory()->ResetAllCooldowns();
    _player->GetSpellHistory()->CancelGlobalCooldown(sSpellMgr->GetSpellInfo(TEST_SPELL_REGULAR));
    if (!_player->IsCharmed())
        _charmer->AddAura(possessCharm, 1, _player);

    ASSERT_TRUE(_player->IsCharmed());
    Spell serverSpell(_player, sSpellMgr->GetSpellInfo(TEST_SPELL_REGULAR), TRIGGERED_NONE);
    serverSpell.InitExplicitTargets(SpellCastTargets());
    EXPECT_EQ(serverSpell.CheckCast(true), SPELL_CAST_OK);

    // Switch to a charm aura with SPELL_ATTR0_NO_IMMUNITIES and no mechanic
    _player->RemoveAurasDueToSpell(TEST_SPELL_POSSESS_CHARM);
    ASSERT_FALSE(_player->IsCharmed());

    SpellInfo* noImmuneCharm = Keep(SpellInfoBuilder()
        .WithId(TEST_SPELL_NO_IMMUNE_CHARM)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_AOE_CHARM)
        .BuildUnique());
    noImmuneCharm->Attributes |= SPELL_ATTR0_NO_IMMUNITIES;
    noImmuneCharm->SchoolMask = SPELL_SCHOOL_MASK_SHADOW;
    noImmuneCharm->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
    _charmer->AddAura(noImmuneCharm, 1, _player);
    ASSERT_TRUE(_player->IsCharmed());

    for (uint32 id : { TEST_SPELL_REGULAR, TEST_SPELL_PVP_TRINKET, TEST_SPELL_SCHOOL_IMMUNE })
    {
        CastStateFailCapture::Clear();
        SendClientCast(id, 4);
        ASSERT_EQ(CastStateFailCapture::Sent.size(), 1u) << "spell=" << id;
        EXPECT_EQ(CastStateFailCapture::Sent[0].Reason, uint8(SPELL_FAILED_CHARMED)) << "spell=" << id;
        EXPECT_TRUE(CastStateFailCapture::Sent[0].Args.empty()) << "spell=" << id;
    }

    // Direct charm without a charm aura also refuses immunity spells with SPELL_FAILED_CHARMED
    _player->RemoveAurasDueToSpell(TEST_SPELL_NO_IMMUNE_CHARM);
    ASSERT_TRUE(_player->SetCharmedBy(_charmer, CHARM_TYPE_CHARM));
    CastStateFailCapture::Clear();
    SendClientCast(TEST_SPELL_PVP_TRINKET, 5);
    ASSERT_EQ(CastStateFailCapture::Sent.size(), 1u);
    EXPECT_EQ(CastStateFailCapture::Sent[0].Reason, uint8(SPELL_FAILED_CHARMED));
    EXPECT_TRUE(CastStateFailCapture::Sent[0].Args.empty());
    _player->RemoveCharmedBy(_charmer);

    // A unit controlled by the player is not blocked by the player-charm check
    _charmer->SetCharmerGUID(_player->GetGUID());
    ASSERT_TRUE(_charmer->IsCharmed());
    Spell controlledCast(_charmer, sSpellMgr->GetSpellInfo(TEST_SPELL_REGULAR), TRIGGERED_NONE);
    controlledCast.InitExplicitTargets(SpellCastTargets());
    EXPECT_EQ(controlledCast.CheckCast(true), SPELL_CAST_OK);
    _charmer->SetCharmerGUID(ObjectGuid::Empty);
}

TEST_F(CastStateChecksTest, CharmedPlayerItemUseRequiresCharmBreakingSpell)
{
    Item* regularItem = StoreNew(TEST_ITEM_REGULAR_USE);
    Item* trinketItem = EquipNew(TEST_ITEM_TRINKET_USE, EQUIPMENT_SLOT_TRINKET1);

    SpellInfo* possessCharm = Keep(SpellInfoBuilder()
        .WithId(TEST_SPELL_POSSESS_CHARM)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_POSSESS)
        .BuildUnique());
    possessCharm->Mechanic = MECHANIC_CHARM;
    possessCharm->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
    _charmer->AddAura(possessCharm, 1, _player);
    ASSERT_TRUE(_player->IsCharmed());

    // Regular on-use item fails with SPELL_FAILED_CHARMED while charmed
    CastStateFailCapture::Clear();
    SendClientUseItem(regularItem, TEST_SPELL_REGULAR, 10);
    ASSERT_EQ(CastStateFailCapture::Sent.size(), 1u);
    EXPECT_EQ(CastStateFailCapture::Sent[0].Reason, uint8(SPELL_FAILED_CHARMED));
    EXPECT_TRUE(CastStateFailCapture::Sent[0].Args.empty());

    // Equipped PvP trinket item ends the charm
    CastStateFailCapture::Clear();
    SendClientUseItem(trinketItem, TEST_SPELL_PVP_TRINKET, 12);
    EXPECT_TRUE(CastStateFailCapture::Sent.empty());
    EXPECT_FALSE(_player->IsCharmed());
}
