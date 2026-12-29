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
#include "CharmInfo.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Pet.h"
#include "ScriptDefines/MiscScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cmath>
#include <limits>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_RANGE_30YD_ID = 995;
constexpr uint32 TEST_CAST_TIME_500MS_ID = 995;
constexpr uint32 TEST_DISPLAY_ID = 90025;
constexpr uint32 TEST_MODEL_ID = 90025;

constexpr uint32 TEST_GROUND_AOE_SPELL_ID = 99501;
constexpr uint32 TEST_TRAJ_SPELL_ID = 99502;
constexpr uint32 TEST_VICTIM_SPELL_ID = 99503;
constexpr uint32 TEST_PET_DEBUFF_SPELL_ID = 99504;
constexpr uint32 TEST_PET_NO_CANCEL_SPELL_ID = 99505;
constexpr uint32 TEST_PET_PASSIVE_SPELL_ID = 99506;
constexpr uint32 TEST_PET_TOGGLE_SPELL_ID = 99507;
constexpr uint32 TEST_GO_ITEM_LOCK_SPELL_ID = 99508;
constexpr uint32 TEST_LOCK_KEY_SPELL_ID = 99509;
constexpr uint32 TEST_TRAJ_TARGETB_SPELL_ID = 99510;
constexpr uint32 TEST_DELAYED_NON_TRAJ_SPELL_ID = 99511;
constexpr uint32 TEST_CAST_TRAJ_SPELL_ID = 99512;

constexpr uint32 TEST_LOCK_KEY_AND_SKILL_ZERO = 99501;
constexpr uint32 TEST_LOCK_SPELL_KEY_ONLY = 99502;

struct CapturedSessionPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

class SpellPacketCapture : public ServerScript
{
public:
    SpellPacketCapture() : ServerScript("SpellPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    ~SpellPacketCapture() override
    {
        if (Instance == this)
            Instance = nullptr;
    }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        Sent.push_back({ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SpellPacketCapture();
    }

    static void Reset(bool capturing)
    {
        Sent.clear();
        Capturing = capturing;
    }

    inline static SpellPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedSessionPacket> Sent;
};

class CastSpellValidationTracker : public MiscScript
{
public:
    CastSpellValidationTracker() : MiscScript("CastSpellValidationTracker", { MISCHOOK_VALIDATE_SPELL_AT_CAST_SPELL }) { }

    ~CastSpellValidationTracker() override
    {
        if (Instance == this)
            Instance = nullptr;
    }

    void ValidateSpellAtCastSpell(Player* player, uint32& /*oldSpellId*/, uint32& spellId,
        uint8& /*castCount*/, uint8& /*castFlags*/) override
    {
        if (!Tracking || player != TrackedPlayer)
            return;

        ValidatedSpells.push_back(spellId);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CastSpellValidationTracker();
    }

    static void Arm(Player* player)
    {
        ValidatedSpells.clear();
        TrackedPlayer = player;
        Tracking = true;
    }

    static void Disarm()
    {
        Tracking = false;
        TrackedPlayer = nullptr;
        ValidatedSpells.clear();
    }

    inline static CastSpellValidationTracker* Instance = nullptr;
    inline static bool Tracking = false;
    inline static Player* TrackedPlayer = nullptr;
    inline static std::vector<uint32> ValidatedSpells;
};

class SpellTestPlayer : public TestPlayer
{
public:
    using TestPlayer::SendMessageToSet;
    using TestPlayer::TestPlayer;

    void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override
    {
        _broadcasts.push_back(*data);
    }

    void SendMessageToSet(WorldPacket const* data, Player const* /*skipped_rcvr*/) const override
    {
        _broadcasts.push_back(*data);
    }

    void SetCurrentSpellForTest(CurrentSpellTypes type, Spell* spell)
    {
        m_currentSpells[type] = spell;
    }

    void LearnActiveSpellForTest(uint32 spellId)
    {
        PlayerSpell* ps = new PlayerSpell();
        ps->State = PLAYERSPELL_UNCHANGED;
        ps->Active = true;
        ps->specMask = static_cast<uint8>(1u << GetActiveSpec());
        GetSpellMap()[spellId] = ps;
    }

    void ClearBroadcasts() { _broadcasts.clear(); }
    std::vector<WorldPacket> const& Broadcasts() const { return _broadcasts; }

private:
    mutable std::vector<WorldPacket> _broadcasts;
};

class SpellTestPet : public Pet
{
public:
    explicit SpellTestPet(Player* owner) : Pet(owner, HUNTER_PET) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        SetMaxHealth(10000);
        SetHealth(10000);
        SetPhaseMask(1, false);
        GetCharmInfo()->SetPetNumber(guidLow, false);
    }
};

class SpellTestGameObject : public GameObject
{
public:
    void Init(ObjectGuid::LowType guidLow, GameObjectTemplate const* goInfo, Map* map)
    {
        Object::_Create(guidLow, goInfo->entry, HighGuid::GameObject);
        m_goInfo = goInfo;
        SetMap(map);
        Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        SetPhaseMask(1, false);
        SetGoType(GameobjectTypes(goInfo->type));
        SetGoState(GO_STATE_READY);
        SetSpawnedByDefault(true);
        m_respawnTime = 0;
        m_respawnDelayTime = 0;
        Object::AddToWorld();
    }

    void Cleanup()
    {
        if (IsInWorld())
            Object::RemoveFromWorld();

        m_goInfo = nullptr;
        ResetMap();
    }
};

SpellEntry* MakeBaseSpellEntry(uint32 id)
{
    auto* entry = new SpellEntry{};
    entry->Id = id;
    entry->EquippedItemClass = -1;
    entry->SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    for (auto& name : entry->SpellName)
        name = "";
    for (auto& rank : entry->Rank)
        rank = "";
    return entry;
}

class SpellPacketValidationTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_DISPLAY_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);

        auto* range30 = new SpellRangeEntry{};
        range30->ID = TEST_RANGE_30YD_ID;
        range30->RangeMax[0] = 30.0f;
        range30->RangeMax[1] = 30.0f;
        sSpellRangeStore.SetEntry(TEST_RANGE_30YD_ID, range30);

        auto* cast500 = new SpellCastTimesEntry{};
        cast500->ID = TEST_CAST_TIME_500MS_ID;
        cast500->CastTime = 500;
        sSpellCastTimesStore.SetEntry(TEST_CAST_TIME_500MS_ID, cast500);

        auto registerSpell = [](SpellEntry* entry) -> SpellInfo*
        {
            sSpellStore.SetEntry(entry->Id, entry);
            auto* info = new SpellInfo(entry);
            sSpellMgr->SetSpellInfoForTest(entry->Id, info);
            return info;
        };

        // Ground-targeted 30 yd AoE spell (not TARGET_DEST_TRAJ), like Flamestrike.
        SpellEntry* groundAoe = MakeBaseSpellEntry(TEST_GROUND_AOE_SPELL_ID);
        groundAoe->RangeIndex = TEST_RANGE_30YD_ID;
        groundAoe->Targets = TARGET_FLAG_DEST_LOCATION;
        groundAoe->Effect[0] = SPELL_EFFECT_SCHOOL_DAMAGE;
        groundAoe->EffectImplicitTargetA[0] = TARGET_UNIT_DEST_AREA_ENEMY;
        SpellInfo* groundAoeInfo = registerSpell(groundAoe);
        groundAoeInfo->ExplicitTargetMask = TARGET_FLAG_DEST_LOCATION;

        // Trajectory missile spell (TARGET_DEST_TRAJ).
        SpellEntry* trajSpell = MakeBaseSpellEntry(TEST_TRAJ_SPELL_ID);
        trajSpell->RangeIndex = TEST_RANGE_30YD_ID;
        trajSpell->Targets = TARGET_FLAG_DEST_LOCATION;
        trajSpell->Speed = 20.0f;
        trajSpell->Effect[0] = SPELL_EFFECT_TRIGGER_MISSILE;
        trajSpell->EffectImplicitTargetA[0] = TARGET_DEST_TRAJ;
        SpellInfo* trajSpellInfo = registerSpell(trajSpell);
        trajSpellInfo->ExplicitTargetMask = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;

        // Trajectory missile spell (TARGET_DEST_TRAJ on TargetB).
        SpellEntry* trajSpellB = MakeBaseSpellEntry(TEST_TRAJ_TARGETB_SPELL_ID);
        trajSpellB->RangeIndex = TEST_RANGE_30YD_ID;
        trajSpellB->Targets = TARGET_FLAG_DEST_LOCATION;
        trajSpellB->Effect[0] = SPELL_EFFECT_TRIGGER_MISSILE;
        trajSpellB->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        trajSpellB->EffectImplicitTargetB[0] = TARGET_DEST_TRAJ;
        registerSpell(trajSpellB);

        // Delayed non-trajectory missile spell (has speed and destination, no trajectory flag).
        SpellEntry* delayedNonTraj = MakeBaseSpellEntry(TEST_DELAYED_NON_TRAJ_SPELL_ID);
        delayedNonTraj->RangeIndex = TEST_RANGE_30YD_ID;
        delayedNonTraj->Targets = TARGET_FLAG_DEST_LOCATION;
        delayedNonTraj->Speed = 20.0f;
        delayedNonTraj->Effect[0] = SPELL_EFFECT_TRIGGER_MISSILE;
        delayedNonTraj->EffectImplicitTargetA[0] = TARGET_DEST_DEST;
        SpellInfo* delayedNonTrajInfo = registerSpell(delayedNonTraj);
        delayedNonTrajInfo->ExplicitTargetMask = TARGET_FLAG_DEST_LOCATION;

        // Cast-time trajectory missile spell (stays in SPELL_STATE_PREPARING until cast finishes).
        SpellEntry* castTraj = MakeBaseSpellEntry(TEST_CAST_TRAJ_SPELL_ID);
        castTraj->CastingTimeIndex = TEST_CAST_TIME_500MS_ID;
        castTraj->Targets = TARGET_FLAG_DEST_LOCATION;
        castTraj->Speed = 20.0f;
        castTraj->Effect[0] = SPELL_EFFECT_TRIGGER_MISSILE;
        castTraj->EffectImplicitTargetA[0] = TARGET_DEST_TRAJ;
        SpellInfo* castTrajInfo = registerSpell(castTraj);
        castTrajInfo->CastTimeEntry = cast500;
        castTrajInfo->ExplicitTargetMask = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;

        // Self-buff spell known by a charmed player victim.
        SpellEntry* victimSpell = MakeBaseSpellEntry(TEST_VICTIM_SPELL_ID);
        victimSpell->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        victimSpell->EffectApplyAuraName[0] = SPELL_AURA_DUMMY;
        victimSpell->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(victimSpell);

        // Pet negative debuff (e.g. Polymorph-style).
        SpellEntry* petDebuff = MakeBaseSpellEntry(TEST_PET_DEBUFF_SPELL_ID);
        petDebuff->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        petDebuff->EffectApplyAuraName[0] = SPELL_AURA_DUMMY;
        petDebuff->EffectImplicitTargetA[0] = TARGET_UNIT_TARGET_ENEMY;
        SpellInfo* petDebuffInfo = registerSpell(petDebuff);
        // Mark debuff spell as negative (normally computed by LoadSpellInfoCustomAttributes).
        petDebuffInfo->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;

        // Pet positive aura that cannot be manually cancelled.
        SpellEntry* petNoCancel = MakeBaseSpellEntry(TEST_PET_NO_CANCEL_SPELL_ID);
        petNoCancel->Attributes = SPELL_ATTR0_NO_AURA_CANCEL;
        petNoCancel->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        petNoCancel->EffectApplyAuraName[0] = SPELL_AURA_DUMMY;
        petNoCancel->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(petNoCancel);

        // Pet passive aura.
        SpellEntry* petPassive = MakeBaseSpellEntry(TEST_PET_PASSIVE_SPELL_ID);
        petPassive->Attributes = SPELL_ATTR0_PASSIVE;
        petPassive->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        petPassive->EffectApplyAuraName[0] = SPELL_AURA_DUMMY;
        petPassive->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(petPassive);

        // Pet positive cancelable toggle aura (e.g. cat Prowl).
        SpellEntry* petToggle = MakeBaseSpellEntry(TEST_PET_TOGGLE_SPELL_ID);
        petToggle->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        petToggle->EffectApplyAuraName[0] = SPELL_AURA_MOD_STEALTH;
        petToggle->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(petToggle);

        // Open-lock spell with TARGET_FLAG_GAMEOBJECT_ITEM.
        SpellEntry* goItemLock = MakeBaseSpellEntry(TEST_GO_ITEM_LOCK_SPELL_ID);
        goItemLock->Targets = TARGET_FLAG_GAMEOBJECT_ITEM;
        goItemLock->Effect[0] = SPELL_EFFECT_OPEN_LOCK;
        goItemLock->EffectImplicitTargetA[0] = TARGET_GAMEOBJECT_TARGET;
        registerSpell(goItemLock);

        // Special LOCK_KEY_SPELL open-lock spell.
        SpellEntry* lockKeySpell = MakeBaseSpellEntry(TEST_LOCK_KEY_SPELL_ID);
        lockKeySpell->Targets = TARGET_FLAG_GAMEOBJECT_ITEM;
        lockKeySpell->Effect[0] = SPELL_EFFECT_OPEN_LOCK;
        lockKeySpell->EffectImplicitTargetA[0] = TARGET_GAMEOBJECT_TARGET;
        registerSpell(lockKeySpell);

        auto* lockKeyAndZero = new LockEntry{};
        lockKeyAndZero->ID = TEST_LOCK_KEY_AND_SKILL_ZERO;
        lockKeyAndZero->Type[0] = LOCK_KEY_ITEM;
        lockKeyAndZero->Index[0] = 13304;
        lockKeyAndZero->Type[1] = LOCK_KEY_SKILL;
        lockKeyAndZero->Index[1] = 0;
        sLockStore.SetEntry(TEST_LOCK_KEY_AND_SKILL_ZERO, lockKeyAndZero);

        auto* lockSpellOnly = new LockEntry{};
        lockSpellOnly->ID = TEST_LOCK_SPELL_KEY_ONLY;
        lockSpellOnly->Type[0] = LOCK_KEY_SPELL;
        lockSpellOnly->Index[0] = TEST_LOCK_KEY_SPELL_ID;
        sLockStore.SetEntry(TEST_LOCK_SPELL_KEY_ONLY, lockSpellOnly);
    }

    static void TearDownTestSuite()
    {
        uint32 const spellIds[] = {
            TEST_GROUND_AOE_SPELL_ID, TEST_TRAJ_SPELL_ID, TEST_TRAJ_TARGETB_SPELL_ID,
            TEST_DELAYED_NON_TRAJ_SPELL_ID, TEST_CAST_TRAJ_SPELL_ID, TEST_VICTIM_SPELL_ID,
            TEST_PET_DEBUFF_SPELL_ID, TEST_PET_NO_CANCEL_SPELL_ID, TEST_PET_PASSIVE_SPELL_ID,
            TEST_PET_TOGGLE_SPELL_ID, TEST_GO_ITEM_LOCK_SPELL_ID, TEST_LOCK_KEY_SPELL_ID
        };
        for (uint32 id : spellIds)
        {
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
            sSpellStore.SetEntry(id, nullptr);
        }

        sSpellRangeStore.SetEntry(TEST_RANGE_30YD_ID, nullptr);
        sSpellCastTimesStore.SetEntry(TEST_CAST_TIME_500MS_ID, nullptr);
        sLockStore.SetEntry(TEST_LOCK_KEY_AND_SKILL_ZERO, nullptr);
        sLockStore.SetEntry(TEST_LOCK_SPELL_KEY_ONLY, nullptr);
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        SpellPacketCapture::EnsureRegistered();
        CastSpellValidationTracker::EnsureRegistered();

        Caster = CreateSpellPlayer(9701, "Caster");
        Other = CreateSpellPlayer(9702, "Other");
        Caster->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        Other->Relocate(5.0f, 0.0f, 0.0f, 0.0f);

        SpellPacketCapture::Reset(true);
    }

    void TearDown() override
    {
        SpellPacketCapture::Reset(false);
        CastSpellValidationTracker::Disarm();

        for (SpellTestGameObject* go : _spawnedGOs)
        {
            GetTestMap()->GetObjectsStore().Remove<GameObject>(go->GetGUID());
            go->Cleanup();
            delete go;
        }
        _spawnedGOs.clear();

        for (GameObjectTemplate* tmpl : _goTemplates)
            delete tmpl;
        _goTemplates.clear();

        if (HunterPet)
        {
            HunterPet->RemoveAllAuras();
            if (HunterPet->GetOwnerGUID() == Caster->GetGUID())
                Caster->SetMinion(HunterPet, false);

            GetTestMap()->GetObjectsStore().Remove<Creature>(HunterPet->GetGUID());
            if (HunterPet->IsInWorld())
                HunterPet->RemoveFromWorld();

            delete HunterPet;
            HunterPet = nullptr;
        }

        delete _petTemplate;
        _petTemplate = nullptr;

        if (Caster)
        {
            Caster->m_Events.KillAllEvents(true);
            Caster->SetCurrentSpellForTest(CURRENT_GENERIC_SPELL, nullptr);
        }

        if (Other)
        {
            Other->SetCurrentSpellForTest(CURRENT_GENERIC_SPELL, nullptr);
            if (Caster)
            {
                Caster->m_Controlled.erase(Other);
                if (Caster->GetCharmGUID() == Other->GetGUID())
                {
                    Caster->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
                    Other->SetCharmerGUID(ObjectGuid::Empty);
                }
            }
        }

        _activeSpell.reset();

        for (SpellTestPlayer* player : _spellPlayers)
        {
            ObjectAccessor::RemoveObject(static_cast<Player*>(player));
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }
        _spellPlayers.clear();

        IntegrationTestFixture::TearDown();
    }

    SpellTestPlayer* CreateSpellPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new SpellTestPlayer(session);
        player->ForceInitValues(guidLow);
        player->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
        player->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetPhaseMask(1, false);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        player->AddToWorld();
        ObjectAccessor::AddObject(static_cast<Player*>(player));
        _spellPlayers.push_back(player);
        return player;
    }

    SpellTestPet* AttachHunterPet()
    {
        _petTemplate = new CreatureTemplate();
        _petTemplate->Entry = 0;
        _petTemplate->family = CREATURE_FAMILY_CAT;

        HunterPet = new SpellTestPet(Caster);
        HunterPet->ForceInitValues(9750, _petTemplate);
        HunterPet->SetMap(GetTestMap());
        GetTestMap()->GetObjectsStore().Insert<Creature>(HunterPet->GetGUID(), HunterPet);
        HunterPet->AddToWorld();
        Caster->SetMinion(HunterPet, true);
        return HunterPet;
    }

    SpellTestGameObject* SpawnChestWithLock(ObjectGuid::LowType guidLow, uint32 entry, uint32 lockId)
    {
        auto* tmpl = new GameObjectTemplate{};
        tmpl->entry = entry;
        tmpl->type = GAMEOBJECT_TYPE_CHEST;
        tmpl->chest.lockId = lockId;
        _goTemplates.push_back(tmpl);

        auto* go = new SpellTestGameObject();
        go->Init(guidLow, tmpl, GetTestMap());
        GetTestMap()->GetObjectsStore().Insert<GameObject>(go->GetGUID(), go);
        _spawnedGOs.push_back(go);
        return go;
    }

    Spell* InstallCurrentSpell(uint32 spellId, bool withTraj, uint32 state = SPELL_STATE_DELAYED)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        _activeSpell = std::make_unique<Spell>(Caster, spellInfo, TRIGGERED_NONE);
        _activeSpell->m_targets.SetSrc(0.0f, 0.0f, 0.0f);
        _activeSpell->m_targets.SetDst(40.0f, 0.0f, 0.0f, 0.0f);
        if (withTraj)
        {
            _activeSpell->m_targets.SetElevation(0.4f);
            _activeSpell->m_targets.SetSpeed(20.0f);
        }

        _activeSpell->setState(state);
        Caster->SetCurrentSpellForTest(CURRENT_GENERIC_SPELL, _activeSpell.get());
        return _activeSpell.get();
    }

    Spell* InstallDelayedProjectileSpell(uint8 castCount, float elevation = 0.4f)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(TEST_TRAJ_SPELL_ID);
        auto* spell = new Spell(Caster, spellInfo, TRIGGERED_FULL_MASK);
        spell->m_cast_count = castCount;

        SpellCastTargets targets;
        targets.SetSrc(0.0f, 0.0f, 0.0f);
        targets.SetDst(40.0f, 0.0f, 0.0f, 0.0f);
        targets.SetElevation(elevation);
        targets.SetSpeed(20.0f);

        spell->prepare(&targets);
        Caster->m_Events.Update(1);
        return spell;
    }

    static WorldPacket BuildProjectilePosPacket(ObjectGuid casterGuid, uint32 spellId, uint8 castCount,
        float x, float y, float z)
    {
        WorldPacket packet(CMSG_UPDATE_PROJECTILE_POSITION, 32);
        packet << casterGuid << spellId << castCount << x << y << z;
        return packet;
    }

    static WorldPacket BuildMissileTrajPacket(ObjectGuid casterGuid, uint32 spellId, float elevation, float speed,
        Position const& src, Position const& dst)
    {
        WorldPacket packet(CMSG_UPDATE_MISSILE_TRAJECTORY, 64);
        packet << casterGuid << spellId << elevation << speed;
        packet << src.GetPositionX() << src.GetPositionY() << src.GetPositionZ();
        packet << dst.GetPositionX() << dst.GetPositionY() << dst.GetPositionZ();
        packet << uint8(0); // moveStop = 0
        return packet;
    }

    static WorldPacket BuildPetCancelAuraPacket(ObjectGuid petGuid, uint32 spellId)
    {
        WorldPacket packet(CMSG_PET_CANCEL_AURA, 12);
        packet << petGuid << spellId;
        return packet;
    }

    static WorldPacket BuildCastSpellOnGoPacket(uint32 spellId, ObjectGuid goGuid)
    {
        WorldPacket packet(CMSG_CAST_SPELL, 32);
        packet << uint8(1); // castCount
        packet << spellId;
        packet << uint8(0); // castFlags
        packet << uint32(TARGET_FLAG_GAMEOBJECT);
        packet << goGuid.WriteAsPacked();
        return packet;
    }

    static WorldPacket BuildPetCastSelfPacket(ObjectGuid petGuid, uint32 spellId)
    {
        WorldPacket packet(CMSG_PET_CAST_SPELL, 32);
        packet << petGuid;
        packet << uint8(1); // castCount
        packet << spellId;
        packet << uint8(0); // castFlags
        packet << uint32(TARGET_FLAG_NONE);
        return packet;
    }

    static WorldPacket BuildPetSetActionPacket(ObjectGuid petGuid, uint32 position, uint32 action, ActiveStates state)
    {
        WorldPacket packet(CMSG_PET_SET_ACTION, 16);
        packet << petGuid << position << MAKE_UNIT_ACTION_BUTTON(action, state);
        return packet;
    }

    static WorldPacket BuildPetSwapActionPacket(ObjectGuid petGuid, uint32 pos0, uint32 action0, ActiveStates state0,
        uint32 pos1, uint32 action1, ActiveStates state1)
    {
        WorldPacket packet(CMSG_PET_SET_ACTION, 24);
        packet << petGuid
               << pos0 << MAKE_UNIT_ACTION_BUTTON(action0, state0)
               << pos1 << MAKE_UNIT_ACTION_BUTTON(action1, state1);
        return packet;
    }

    static int FindCastFailedReason(WorldSession* session, uint32 spellId)
    {
        for (CapturedSessionPacket const& cap : SpellPacketCapture::Sent)
        {
            if (cap.Session != session || cap.Packet.GetOpcode() != SMSG_CAST_FAILED)
                continue;

            WorldPacket copy(cap.Packet);
            uint8 castCount = 0;
            uint32 sid = 0;
            uint8 result = 0;
            copy >> castCount >> sid >> result;
            if (sid == spellId)
                return static_cast<int>(result);
        }

        return -1;
    }

    SpellTestPlayer* Caster = nullptr;
    SpellTestPlayer* Other = nullptr;
    SpellTestPet* HunterPet = nullptr;

private:
    CreatureTemplate* _petTemplate = nullptr;
    std::unique_ptr<Spell> _activeSpell;
    std::vector<SpellTestPlayer*> _spellPlayers;
    std::vector<GameObjectTemplate*> _goTemplates;
    std::vector<SpellTestGameObject*> _spawnedGOs;
};
}

// HandleClientCastFlags stores elevation and speed only for TARGET_DEST_TRAJ spells with valid trajectory parameters.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, ClientCastFlagsHonoursOnlyTrajectorySpellsWithPositiveSpeed)
{
    auto buildFlags = [](float elevation, float speed)
    {
        WorldPacket pkt(CMSG_CAST_SPELL, 16);
        pkt << elevation << speed << uint8(0);
        return pkt;
    };

    // Non-trajectory spell: packet consumed, trajectory ignored.
    {
        WorldPacket pkt = buildFlags(0.4f, 25.0f);
        SpellCastTargets targets;
        Caster->GetSession()->HandleClientCastFlags(pkt, 0x02, targets, sSpellMgr->GetSpellInfo(TEST_GROUND_AOE_SPELL_ID));
        EXPECT_EQ(pkt.rpos(), pkt.size());
        EXPECT_FALSE(targets.HasTraj());
        EXPECT_FLOAT_EQ(targets.GetElevation(), 0.0f);
        EXPECT_FLOAT_EQ(targets.GetSpeed(), 0.0f);
    }

    // TARGET_DEST_TRAJ on TargetA with valid trajectory parameters: stored.
    {
        WorldPacket pkt = buildFlags(0.4f, 25.0f);
        SpellCastTargets targets;
        Caster->GetSession()->HandleClientCastFlags(pkt, 0x02, targets, sSpellMgr->GetSpellInfo(TEST_TRAJ_SPELL_ID));
        EXPECT_EQ(pkt.rpos(), pkt.size());
        EXPECT_TRUE(targets.HasTraj());
        EXPECT_FLOAT_EQ(targets.GetElevation(), 0.4f);
        EXPECT_FLOAT_EQ(targets.GetSpeed(), 25.0f);
    }

    // TARGET_DEST_TRAJ on TargetB with valid trajectory parameters: stored.
    {
        WorldPacket pkt = buildFlags(0.25f, 18.0f);
        SpellCastTargets targets;
        Caster->GetSession()->HandleClientCastFlags(pkt, 0x02, targets, sSpellMgr->GetSpellInfo(TEST_TRAJ_TARGETB_SPELL_ID));
        EXPECT_EQ(pkt.rpos(), pkt.size());
        EXPECT_TRUE(targets.HasTraj());
        EXPECT_FLOAT_EQ(targets.GetElevation(), 0.25f);
        EXPECT_FLOAT_EQ(targets.GetSpeed(), 18.0f);
    }

    // TARGET_DEST_TRAJ with out-of-range elevation or speed: ignored.
    {
        float const halfPi = static_cast<float>(M_PI / 2.0);
        float const justUnderHalfPi = std::nextafter(halfPi, 0.0f);
        float const nanVal = std::numeric_limits<float>::quiet_NaN();
        float const infVal = std::numeric_limits<float>::infinity();

        std::pair<float, float> const invalidCases[] = {
            { 0.4f, 0.0f },
            { 0.4f, -10.0f },
            { 0.4f, 1e-30f },
            { 0.4f, 0.5f },
            { 0.4f, 1e30f },
            { halfPi, 25.0f },
            { -halfPi, 25.0f },
            { 2.0f, 25.0f },
            { justUnderHalfPi, 65.0f }
        };

        for (auto const& [elev, spd] : invalidCases)
        {
            WorldPacket pkt = buildFlags(elev, spd);
            SpellCastTargets targets;
            Caster->GetSession()->HandleClientCastFlags(pkt, 0x02, targets,
                sSpellMgr->GetSpellInfo(TEST_TRAJ_SPELL_ID));
            EXPECT_EQ(pkt.rpos(), pkt.size());
            EXPECT_FALSE(targets.HasTraj());
            EXPECT_FLOAT_EQ(targets.GetElevation(), 0.0f);
            EXPECT_FLOAT_EQ(targets.GetSpeed(), 0.0f);
        }

        EXPECT_FALSE(SpellCastTargets::IsValidTrajectory(nanVal, 25.0f));
        EXPECT_FALSE(SpellCastTargets::IsValidTrajectory(0.4f, infVal));
    }

    // Steep valid elevation within (-pi/2, pi/2) with sufficient horizontal speed: stored.
    {
        WorldPacket pkt = buildFlags(1.48f, 45.0f);
        SpellCastTargets targets;
        Caster->GetSession()->HandleClientCastFlags(pkt, 0x02, targets, sSpellMgr->GetSpellInfo(TEST_TRAJ_SPELL_ID));
        EXPECT_EQ(pkt.rpos(), pkt.size());
        EXPECT_TRUE(targets.HasTraj());
        EXPECT_FLOAT_EQ(targets.GetElevation(), 1.48f);
        EXPECT_FLOAT_EQ(targets.GetSpeed(), 45.0f);
    }
}

// Cast flag 0x02 on a non-trajectory spell must not skip the destination range check.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, CastSpellIgnoresTrajectoryFlagForNonTrajSpell)
{
    Caster->LearnActiveSpellForTest(TEST_GROUND_AOE_SPELL_ID);

    WorldPacket packet(CMSG_CAST_SPELL, 48);
    packet << uint8(1);                        // castCount
    packet << TEST_GROUND_AOE_SPELL_ID;
    packet << uint8(0x02);                     // castFlags (trajectory)
    packet << uint32(TARGET_FLAG_DEST_LOCATION);
    packet << uint8(0);                        // empty packed transport GUID
    packet << float(80.0f) << float(0.0f) << float(0.0f); // 80 yd > 30 yd max range
    packet << float(0.3f);                     // elevation
    packet << float(20.0f);                    // speed
    packet << uint8(0);                        // hasMovementData

    Caster->GetSession()->HandleCastSpellOpcode(packet);

    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_EQ(FindCastFailedReason(Caster->GetSession(), TEST_GROUND_AOE_SPELL_ID),
        static_cast<int>(SPELL_FAILED_OUT_OF_RANGE));
}

// CMSG_UPDATE_PROJECTILE_POSITION rejects updates for another player's missile.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, ProjectilePositionRejectsOtherPlayersMissile)
{
    Spell* spell = InstallDelayedProjectileSpell(1);
    Caster->ClearBroadcasts();

    WorldPacket packet = BuildProjectilePosPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 1, 20.0f, 0.0f, 0.0f);
    Other->GetSession()->HandleUpdateProjectilePosition(packet);

    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 40.0f);
    EXPECT_TRUE(Caster->Broadcasts().empty());
}

// CMSG_UPDATE_PROJECTILE_POSITION rejects non-trajectory spells.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, ProjectilePositionRejectsNonTrajectorySpell)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(TEST_DELAYED_NON_TRAJ_SPELL_ID);
    auto* spell = new Spell(Caster, spellInfo, TRIGGERED_FULL_MASK);
    spell->m_cast_count = 1;

    SpellCastTargets targets;
    targets.SetDst(25.0f, 0.0f, 0.0f, 0.0f);

    spell->prepare(&targets);
    Caster->m_Events.Update(1);
    ASSERT_EQ(spell->getState(), SPELL_STATE_DELAYED);
    ASSERT_FALSE(spell->m_targets.HasTraj());
    Caster->ClearBroadcasts();

    WorldPacket packet = BuildProjectilePosPacket(Caster->GetGUID(), TEST_DELAYED_NON_TRAJ_SPELL_ID, 1,
        12.5f, 0.0f, 0.0f);
    Caster->GetSession()->HandleUpdateProjectilePosition(packet);

    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 25.0f);
    EXPECT_TRUE(Caster->Broadcasts().empty());
}

// CMSG_UPDATE_PROJECTILE_POSITION rejects invalid map coordinates.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, ProjectilePositionRejectsInvalidCoords)
{
    Spell* spell = InstallDelayedProjectileSpell(1);
    Caster->ClearBroadcasts();

    WorldPacket packet = BuildProjectilePosPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 1, 1e20f, 0.0f, 0.0f);
    Caster->GetSession()->HandleUpdateProjectilePosition(packet);

    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 40.0f);
    EXPECT_TRUE(Caster->Broadcasts().empty());
}

// CMSG_UPDATE_PROJECTILE_POSITION rejects points off the trajectory segment or beyond original distance.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, ProjectilePositionRejectsOffSegmentPoint)
{
    Spell* spell = InstallDelayedProjectileSpell(1);
    Caster->ClearBroadcasts();

    // 30 yd laterally off the (0,0,0) -> (40,0,0) segment.
    WorldPacket lateral = BuildProjectilePosPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 1, 20.0f, 30.0f, 0.0f);
    Caster->GetSession()->HandleUpdateProjectilePosition(lateral);
    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 40.0f);
    EXPECT_TRUE(Caster->Broadcasts().empty());

    // 50 yd past the destination.
    WorldPacket pastDst = BuildProjectilePosPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 1, 90.0f, 0.0f, 0.0f);
    Caster->GetSession()->HandleUpdateProjectilePosition(pastDst);
    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 40.0f);
    EXPECT_TRUE(Caster->Broadcasts().empty());

    // Far above the parabolic arc directly above the launch point (inside 3D sphere, off the arc).
    WorldPacket highZ = BuildProjectilePosPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 1, 0.0f, 0.0f, 35.0f);
    Caster->GetSession()->HandleUpdateProjectilePosition(highZ);
    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionZ(), 0.0f);
    EXPECT_TRUE(Caster->Broadcasts().empty());
}

// CMSG_UPDATE_PROJECTILE_POSITION accepts a valid collision point along the caster's trajectory,
// only while delayed, and at most once per spell.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, ProjectilePositionAcceptsOwnOnSegmentPointOnceWhileDelayed)
{
    SpellInfo const* castTrajInfo = sSpellMgr->GetSpellInfo(TEST_CAST_TRAJ_SPELL_ID);
    auto* prepSpell = new Spell(Caster, castTrajInfo, TRIGGERED_NONE);
    prepSpell->m_cast_count = 7;

    SpellCastTargets prepTargets;
    prepTargets.SetSrc(0.0f, 0.0f, 0.0f);
    prepTargets.SetDst(40.0f, 0.0f, 0.0f, 0.0f);
    prepTargets.SetElevation(0.4f);
    prepTargets.SetSpeed(20.0f);

    prepSpell->prepare(&prepTargets);
    ASSERT_EQ(prepSpell->getState(), SPELL_STATE_PREPARING);
    ASSERT_TRUE(prepSpell->m_targets.HasTraj());
    ASSERT_TRUE(Caster->m_Events.HasEvents());
    Caster->ClearBroadcasts();

    WorldPacket prepPkt = BuildProjectilePosPacket(Caster->GetGUID(), TEST_CAST_TRAJ_SPELL_ID, 7, 20.0f, 1.0f, 5.0f);
    Caster->GetSession()->HandleUpdateProjectilePosition(prepPkt);
    EXPECT_FLOAT_EQ(prepSpell->m_targets.GetDstPos()->GetPositionX(), 40.0f);
    EXPECT_TRUE(Caster->Broadcasts().empty());

    Caster->m_Events.KillAllEvents(true);
    Caster->SetCurrentSpellForTest(CURRENT_GENERIC_SPELL, nullptr);

    Spell* spell = InstallDelayedProjectileSpell(7);
    Caster->ClearBroadcasts();

    WorldPacket first = BuildProjectilePosPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 7, 20.0f, 1.0f, 5.0f);
    Caster->GetSession()->HandleUpdateProjectilePosition(first);

    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 20.0f);
    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionY(), 1.0f);
    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionZ(), 5.0f);
    ASSERT_EQ(Caster->Broadcasts().size(), 1u);
    EXPECT_EQ(Caster->Broadcasts()[0].GetOpcode(), SMSG_SET_PROJECTILE_POSITION);

    // A second update attempting to walk the destination outward must be ignored.
    WorldPacket second = BuildProjectilePosPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 7, 24.0f, 1.0f, 5.0f);
    Caster->GetSession()->HandleUpdateProjectilePosition(second);
    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 20.0f);
    EXPECT_EQ(Caster->Broadcasts().size(), 1u);
}

// CMSG_UPDATE_PROJECTILE_POSITION accepts a mid-arc collision on a steep parabolic trajectory
// whose 3D distance from the launch point exceeds the ground destination distance.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, ProjectilePositionAcceptsSteepArcCollision)
{
    Spell* spell = InstallDelayedProjectileSpell(8, 1.4f);
    Caster->ClearBroadcasts();

    WorldPacket steep = BuildProjectilePosPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 8, 20.0f, 0.0f, 57.98f);
    Caster->GetSession()->HandleUpdateProjectilePosition(steep);

    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 20.0f);
    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionZ(), 57.98f);
    ASSERT_EQ(Caster->Broadcasts().size(), 1u);
    EXPECT_EQ(Caster->Broadcasts()[0].GetOpcode(), SMSG_SET_PROJECTILE_POSITION);
}

// CMSG_UPDATE_MISSILE_TRAJECTORY rejects updates for another player's spell.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, MissileTrajectoryRejectsOtherPlayersSpell)
{
    Spell* spell = InstallCurrentSpell(TEST_TRAJ_SPELL_ID, true, SPELL_STATE_PREPARING);

    WorldPacket packet = BuildMissileTrajPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 0.7f, 35.0f,
        Position(1.0f, 2.0f, 3.0f), Position(50.0f, 60.0f, 0.0f));
    Other->GetSession()->HandleUpdateMissileTrajectory(packet);

    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 40.0f);
    EXPECT_FLOAT_EQ(spell->m_targets.GetSpeed(), 20.0f);
}

// CMSG_UPDATE_MISSILE_TRAJECTORY rejects non-trajectory spells.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, MissileTrajectoryRejectsNonTrajectorySpell)
{
    Spell* spell = InstallCurrentSpell(TEST_GROUND_AOE_SPELL_ID, false, SPELL_STATE_PREPARING);

    WorldPacket packet = BuildMissileTrajPacket(Caster->GetGUID(), TEST_GROUND_AOE_SPELL_ID, 0.7f, 35.0f,
        Position(1.0f, 2.0f, 3.0f), Position(50.0f, 60.0f, 0.0f));
    Caster->GetSession()->HandleUpdateMissileTrajectory(packet);

    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_FALSE(spell->m_targets.HasTraj());
    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 40.0f);
}

// CMSG_UPDATE_MISSILE_TRAJECTORY rejects invalid coordinates, elevation, and speed.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, MissileTrajectoryRejectsInvalidCoordsOrTrajectoryParams)
{
    Spell* spell = InstallCurrentSpell(TEST_TRAJ_SPELL_ID, true, SPELL_STATE_PREPARING);

    float const halfPi = static_cast<float>(M_PI / 2.0);
    float const justUnderHalfPi = std::nextafter(halfPi, 0.0f);

    std::pair<float, float> const invalidParams[] = {
        { 0.5f, 0.0f },
        { 0.5f, -5.0f },
        { 0.5f, 1e-30f },
        { 0.5f, 0.5f },
        { 0.5f, 1e30f },
        { halfPi, 25.0f },
        { -halfPi, 25.0f },
        { 2.0f, 25.0f },
        { justUnderHalfPi, 65.0f }
    };

    for (auto const& [elev, spd] : invalidParams)
    {
        WorldPacket pkt = BuildMissileTrajPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, elev, spd,
            Position(1.0f, 0.0f, 0.0f), Position(30.0f, 0.0f, 0.0f));
        Caster->GetSession()->HandleUpdateMissileTrajectory(pkt);
        EXPECT_EQ(pkt.rpos(), pkt.size());
        EXPECT_FLOAT_EQ(spell->m_targets.GetElevation(), 0.4f);
        EXPECT_FLOAT_EQ(spell->m_targets.GetSpeed(), 20.0f);
        EXPECT_FALSE(spell->HasUpdatedMissileTrajectory());
    }

    WorldPacket hugeDst = BuildMissileTrajPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 0.5f, 25.0f,
        Position(1.0f, 0.0f, 0.0f), Position(1e20f, 0.0f, 0.0f));
    Caster->GetSession()->HandleUpdateMissileTrajectory(hugeDst);
    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 40.0f);
}

// CMSG_UPDATE_MISSILE_TRAJECTORY rejects invalid states, repeated updates, and out-of-range positions.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, MissileTrajectoryRejectsInvalidStateRepeatAndOutOfRangeCoords)
{
    Spell* finishedSpell = InstallCurrentSpell(TEST_TRAJ_SPELL_ID, true, SPELL_STATE_FINISHED);
    WorldPacket finishedPkt = BuildMissileTrajPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 0.6f, 28.0f,
        Position(1.0f, 2.0f, 3.0f), Position(35.0f, 4.0f, 0.0f));
    Caster->GetSession()->HandleUpdateMissileTrajectory(finishedPkt);
    EXPECT_EQ(finishedPkt.rpos(), finishedPkt.size());
    EXPECT_FLOAT_EQ(finishedSpell->m_targets.GetDstPos()->GetPositionX(), 40.0f);

    Spell* prepSpell = InstallCurrentSpell(TEST_TRAJ_SPELL_ID, true, SPELL_STATE_PREPARING);
    WorldPacket farSrc = BuildMissileTrajPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 0.6f, 28.0f,
        Position(50.0f, 0.0f, 0.0f), Position(35.0f, 4.0f, 0.0f));
    Caster->GetSession()->HandleUpdateMissileTrajectory(farSrc);
    EXPECT_FLOAT_EQ(prepSpell->m_targets.GetSrcPos()->GetPositionX(), 0.0f);

    WorldPacket farDst = BuildMissileTrajPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 0.6f, 28.0f,
        Position(1.0f, 0.0f, 0.0f), Position(500.0f, 0.0f, 0.0f));
    Caster->GetSession()->HandleUpdateMissileTrajectory(farDst);
    EXPECT_FLOAT_EQ(prepSpell->m_targets.GetDstPos()->GetPositionX(), 40.0f);

    // A delayed trajectory spell accepts one final update, then rejects any second update.
    Spell* delayedSpell = InstallCurrentSpell(TEST_TRAJ_SPELL_ID, true, SPELL_STATE_DELAYED);
    WorldPacket firstDelayed = BuildMissileTrajPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 0.6f, 28.0f,
        Position(1.0f, 2.0f, 3.0f), Position(35.0f, 4.0f, 0.0f));
    Caster->GetSession()->HandleUpdateMissileTrajectory(firstDelayed);
    EXPECT_FLOAT_EQ(delayedSpell->m_targets.GetDstPos()->GetPositionX(), 35.0f);

    WorldPacket secondDelayed = BuildMissileTrajPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 0.5f, 25.0f,
        Position(1.0f, 2.0f, 3.0f), Position(60.0f, 0.0f, 0.0f));
    Caster->GetSession()->HandleUpdateMissileTrajectory(secondDelayed);
    EXPECT_EQ(secondDelayed.rpos(), secondDelayed.size());
    EXPECT_FLOAT_EQ(delayedSpell->m_targets.GetDstPos()->GetPositionX(), 35.0f);
}

// CMSG_UPDATE_MISSILE_TRAJECTORY accepts valid updates for the caster's own trajectory spell.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, MissileTrajectoryAcceptsOwnTrajectorySpell)
{
    Spell* spell = InstallCurrentSpell(TEST_TRAJ_SPELL_ID, true, SPELL_STATE_PREPARING);

    WorldPacket packet = BuildMissileTrajPacket(Caster->GetGUID(), TEST_TRAJ_SPELL_ID, 0.6f, 28.0f,
        Position(1.0f, 2.0f, 3.0f), Position(35.0f, 4.0f, 0.0f));
    Caster->GetSession()->HandleUpdateMissileTrajectory(packet);

    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_FLOAT_EQ(spell->m_targets.GetElevation(), 0.6f);
    EXPECT_FLOAT_EQ(spell->m_targets.GetSpeed(), 28.0f);
    EXPECT_FLOAT_EQ(spell->m_targets.GetSrcPos()->GetPositionX(), 1.0f);
    EXPECT_FLOAT_EQ(spell->m_targets.GetDstPos()->GetPositionX(), 35.0f);
}

// CMSG_PET_CAST_SPELL refuses spells not on a charmed player's charm action bar.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, PetCastRejectsCharmedPlayerSpellNotOnCharmBar)
{
    Other->LearnActiveSpellForTest(TEST_VICTIM_SPELL_ID);
    Caster->SetGuidValue(UNIT_FIELD_CHARM, Other->GetGUID());
    Other->SetCharmerGUID(Caster->GetGUID());
    Other->InitCharmInfo()->InitCharmCreateSpells();

    WorldPacket packet = BuildPetCastSelfPacket(Other->GetGUID(), TEST_VICTIM_SPELL_ID);
    Caster->GetSession()->HandlePetCastSpellOpcode(packet);

    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_FALSE(Other->HasAura(TEST_VICTIM_SPELL_ID));
}

// CMSG_PET_SET_ACTION refuses adding spells to a charmed player's action bar while still
// allowing command buttons to be rearranged.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, PetSetActionRefusesCharmedPlayerSpell)
{
    Other->LearnActiveSpellForTest(TEST_VICTIM_SPELL_ID);
    Caster->SetGuidValue(UNIT_FIELD_CHARM, Other->GetGUID());
    Other->SetCharmerGUID(Caster->GetGUID());
    Caster->m_Controlled.insert(Other);
    CharmInfo* charmInfo = Other->InitCharmInfo();
    charmInfo->InitCharmCreateSpells();

    for (ActiveStates state : { ACT_PASSIVE, ACT_DISABLED, ACT_ENABLED })
    {
        WorldPacket setPkt = BuildPetSetActionPacket(Other->GetGUID(), ACTION_BAR_INDEX_PET_SPELL_START,
            TEST_VICTIM_SPELL_ID, state);
        Caster->GetSession()->HandlePetSetAction(setPkt);

        UnitActionBarEntry const* entry = charmInfo->GetActionBarEntry(ACTION_BAR_INDEX_PET_SPELL_START);
        ASSERT_NE(entry, nullptr);
        EXPECT_EQ(entry->GetAction(), 0u);
    }

    WorldPacket castPkt = BuildPetCastSelfPacket(Other->GetGUID(), TEST_VICTIM_SPELL_ID);
    Caster->GetSession()->HandlePetCastSpellOpcode(castPkt);
    EXPECT_EQ(castPkt.rpos(), castPkt.size());
    EXPECT_FALSE(Other->HasAura(TEST_VICTIM_SPELL_ID));

    // Rearranging a command button onto an empty slot on the charmed player's bar still works.
    WorldPacket swapPkt = BuildPetSwapActionPacket(Other->GetGUID(),
        ACTION_BAR_INDEX_PET_SPELL_START, COMMAND_ATTACK, ACT_COMMAND,
        ACTION_BAR_INDEX_START, 0, ACT_PASSIVE);
    Caster->GetSession()->HandlePetSetAction(swapPkt);

    UnitActionBarEntry const* movedEntry = charmInfo->GetActionBarEntry(ACTION_BAR_INDEX_PET_SPELL_START);
    UnitActionBarEntry const* clearedEntry = charmInfo->GetActionBarEntry(ACTION_BAR_INDEX_START);
    ASSERT_NE(movedEntry, nullptr);
    ASSERT_NE(clearedEntry, nullptr);
    EXPECT_EQ(movedEntry->GetType(), ACT_COMMAND);
    EXPECT_EQ(movedEntry->GetAction(), static_cast<uint32>(COMMAND_ATTACK));
    EXPECT_EQ(clearedEntry->GetAction(), 0u);
}

// CMSG_PET_CANCEL_AURA refuses negative debuffs, non-cancelable auras and passive auras,
// while still cancelling positive toggle auras.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, PetCancelAuraEnforcesCancelRules)
{
    SpellTestPet* pet = AttachHunterPet();

    ASSERT_NE(pet->AddAura(sSpellMgr->GetSpellInfo(TEST_PET_DEBUFF_SPELL_ID), MAX_EFFECT_MASK, pet), nullptr);
    ASSERT_NE(pet->AddAura(sSpellMgr->GetSpellInfo(TEST_PET_NO_CANCEL_SPELL_ID), MAX_EFFECT_MASK, pet), nullptr);
    ASSERT_NE(pet->AddAura(sSpellMgr->GetSpellInfo(TEST_PET_PASSIVE_SPELL_ID), MAX_EFFECT_MASK, pet), nullptr);
    ASSERT_NE(pet->AddAura(sSpellMgr->GetSpellInfo(TEST_PET_TOGGLE_SPELL_ID), MAX_EFFECT_MASK, pet), nullptr);

    WorldPacket debuffPkt = BuildPetCancelAuraPacket(pet->GetGUID(), TEST_PET_DEBUFF_SPELL_ID);
    Caster->GetSession()->HandlePetCancelAuraOpcode(debuffPkt);
    EXPECT_TRUE(pet->HasAura(TEST_PET_DEBUFF_SPELL_ID));

    WorldPacket noCancelPkt = BuildPetCancelAuraPacket(pet->GetGUID(), TEST_PET_NO_CANCEL_SPELL_ID);
    Caster->GetSession()->HandlePetCancelAuraOpcode(noCancelPkt);
    EXPECT_TRUE(pet->HasAura(TEST_PET_NO_CANCEL_SPELL_ID));

    WorldPacket passivePkt = BuildPetCancelAuraPacket(pet->GetGUID(), TEST_PET_PASSIVE_SPELL_ID);
    Caster->GetSession()->HandlePetCancelAuraOpcode(passivePkt);
    EXPECT_TRUE(pet->HasAura(TEST_PET_PASSIVE_SPELL_ID));

    WorldPacket togglePkt = BuildPetCancelAuraPacket(pet->GetGUID(), TEST_PET_TOGGLE_SPELL_ID);
    Caster->GetSession()->HandlePetCancelAuraOpcode(togglePkt);
    EXPECT_FALSE(pet->HasAura(TEST_PET_TOGGLE_SPELL_ID));
}

// CMSG_CAST_SPELL refuses unknown TARGET_FLAG_GAMEOBJECT_ITEM spells not granted by GetSpellForLock.
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, CastSpellRefusesUnknownGameObjectItemSpell)
{
    SpellTestGameObject* postbox = SpawnChestWithLock(9780, 176350, TEST_LOCK_KEY_AND_SKILL_ZERO);
    CastSpellValidationTracker::Arm(Caster);

    WorldPacket packet = BuildCastSpellOnGoPacket(TEST_GO_ITEM_LOCK_SPELL_ID, postbox->GetGUID());
    Caster->GetSession()->HandleCastSpellOpcode(packet);

    EXPECT_TRUE(CastSpellValidationTracker::ValidatedSpells.empty());
}

// CMSG_CAST_SPELL still allows known open-lock spells (herbalism, mining, Opening, etc.).
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, CastSpellAllowsKnownGameObjectItemSpell)
{
    Caster->LearnActiveSpellForTest(TEST_GO_ITEM_LOCK_SPELL_ID);
    SpellTestGameObject* chest = SpawnChestWithLock(9781, 176351, TEST_LOCK_KEY_AND_SKILL_ZERO);
    CastSpellValidationTracker::Arm(Caster);

    WorldPacket packet = BuildCastSpellOnGoPacket(TEST_GO_ITEM_LOCK_SPELL_ID, chest->GetGUID());
    Caster->GetSession()->HandleCastSpellOpcode(packet);

    ASSERT_EQ(CastSpellValidationTracker::ValidatedSpells.size(), 1u);
    EXPECT_EQ(CastSpellValidationTracker::ValidatedSpells[0], TEST_GO_ITEM_LOCK_SPELL_ID);
}

// CMSG_CAST_SPELL still allows unknown spells permitted by GameObject::GetSpellForLock (LOCK_KEY_SPELL).
// cppcheck-suppress syntaxError
TEST_F(SpellPacketValidationTest, CastSpellAllowsLockKeySpellViaGetSpellForLock)
{
    SpellTestGameObject* go = SpawnChestWithLock(9782, 176352, TEST_LOCK_SPELL_KEY_ONLY);
    CastSpellValidationTracker::Arm(Caster);

    WorldPacket packet = BuildCastSpellOnGoPacket(TEST_LOCK_KEY_SPELL_ID, go->GetGUID());
    Caster->GetSession()->HandleCastSpellOpcode(packet);

    ASSERT_EQ(CastSpellValidationTracker::ValidatedSpells.size(), 1u);
    EXPECT_EQ(CastSpellValidationTracker::ValidatedSpells[0], TEST_LOCK_KEY_SPELL_ID);
}
