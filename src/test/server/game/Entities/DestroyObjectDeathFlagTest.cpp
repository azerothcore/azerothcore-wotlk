/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "CharmInfo.h"
#include "Creature.h"
#include "CreatureData.h"
#include "DBCStructure.h"
#include "Map.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Pet.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "TemporarySummon.h"
#include "Totem.h"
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
struct DestroyObjectPacket
{
    WorldSession* Session = nullptr;
    std::size_t Size = 0;
    ObjectGuid Guid;
    uint8 OnDeath = 0xFF;
};

class DestroyObjectCapture : public ServerScript
{
public:
    DestroyObjectCapture() : ServerScript("DestroyObjectCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != SMSG_DESTROY_OBJECT)
            return;

        WorldPacket copy(packet);
        copy.rpos(0);
        DestroyObjectPacket entry;
        entry.Session = session;
        entry.Size = copy.size();
        if (copy.size() >= sizeof(uint64) + sizeof(uint8))
        {
            copy >> entry.Guid;
            copy >> entry.OnDeath;
        }
        Packets.push_back(entry);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new DestroyObjectCapture();
    }

    static void Reset()
    {
        Packets.clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
    }

    inline static DestroyObjectCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<DestroyObjectPacket> Packets;
};

class WorldTestCreature : public Creature
{
public:
    WorldTestCreature(Map* map, ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl, bool compatMode)
    {
        Object::_Create(guidLow, tmpl->Entry, HighGuid::Unit);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_originalEntry = tmpl->Entry;
        m_creatureInfo = tmpl;
        _respawnCompatibilityMode = compatMode;
        SetMap(map);
        SetPhaseMask(PHASEMASK_NORMAL, false);
        SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, tmpl->faction);
        SetLevel(80);
        SetMaxHealth(1000);
        SetHealth(1000);
        m_deathState = DeathState::Alive;
        map->GetObjectsStore().Insert<Creature>(GetGUID(), this);
        Object::AddToWorld();
    }

    ~WorldTestCreature() override
    {
        if (IsInWorld())
            Object::RemoveFromWorld();

        if (FindMap())
            GetMap()->GetObjectsStore().Remove<Creature>(GetGUID());
    }

    [[nodiscard]] float GetCollisionHeight() const override { return 1.0f; }

    void SetVisibilityViewers(std::vector<Player*> viewers) { _visibilityViewers = std::move(viewers); }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override
    {
        // Auras are removed while the creature dies and still has health
        if (getDeathState() == DeathState::JustDied && GetHealth() > 0)
            ++VisibilityUpdatesWhileDying;

        for (Player* viewer : _visibilityViewers)
            viewer->UpdateVisibilityOf(this);
    }

    uint32 VisibilityUpdatesWhileDying = 0;

private:
    std::vector<Player*> _visibilityViewers;
};

class WorldTestSummon : public TempSummon
{
public:
    WorldTestSummon(SummonPropertiesEntry const* properties, ObjectGuid owner, Map* map,
        ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl) : TempSummon(properties, owner)
    {
        Object::_Create(guidLow, tmpl->Entry, HighGuid::Unit);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_originalEntry = tmpl->Entry;
        m_creatureInfo = tmpl;
        SetMap(map);
        SetPhaseMask(PHASEMASK_NORMAL, false);
        SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, tmpl->faction);
        SetLevel(80);
        SetMaxHealth(1000);
        SetHealth(1000);
        m_deathState = DeathState::Alive;
        map->GetObjectsStore().Insert<Creature>(GetGUID(), this);
        Object::AddToWorld();
    }

    ~WorldTestSummon() override
    {
        if (IsInWorld())
            Object::RemoveFromWorld();

        if (FindMap())
            GetMap()->GetObjectsStore().Remove<Creature>(GetGUID());
    }

    [[nodiscard]] float GetCollisionHeight() const override { return 1.0f; }
    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
};

class WorldTestTotem : public Totem
{
public:
    WorldTestTotem(SummonPropertiesEntry const* properties, ObjectGuid owner, Map* map,
        ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl) : Totem(properties, owner)
    {
        Object::_Create(guidLow, tmpl->Entry, HighGuid::Unit);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_originalEntry = tmpl->Entry;
        m_creatureInfo = tmpl;
        SetMap(map);
        SetPhaseMask(PHASEMASK_NORMAL, false);
        SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, tmpl->faction);
        SetLevel(80);
        SetMaxHealth(5);
        SetHealth(5);
        m_deathState = DeathState::Alive;
        map->GetObjectsStore().Insert<Creature>(GetGUID(), this);
        Object::AddToWorld();
    }

    ~WorldTestTotem() override
    {
        if (IsInWorld())
            Object::RemoveFromWorld();

        if (FindMap())
            GetMap()->GetObjectsStore().Remove<Creature>(GetGUID());
    }

    [[nodiscard]] float GetCollisionHeight() const override { return 1.0f; }
    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
};

class WorldTestPet : public Pet
{
public:
    WorldTestPet(Player* owner, PetType type, Map* map, ObjectGuid::LowType guidLow,
        CreatureTemplate const* tmpl) : Pet(owner, type)
    {
        Object::_Create(guidLow, tmpl->Entry, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_originalEntry = tmpl->Entry;
        m_creatureInfo = tmpl;
        SetMap(map);
        SetPhaseMask(PHASEMASK_NORMAL, false);
        SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, tmpl->faction);
        SetLevel(80);
        SetMaxHealth(5000);
        SetHealth(5000);
        m_deathState = DeathState::Alive;
        GetCharmInfo()->SetPetNumber(guidLow, false);
        map->GetObjectsStore().Insert<Creature>(GetGUID(), this);
        Object::AddToWorld();
    }

    ~WorldTestPet() override
    {
        if (IsInWorld())
            Object::RemoveFromWorld();

        if (FindMap())
            GetMap()->GetObjectsStore().Remove<Creature>(GetGUID());
    }

    [[nodiscard]] float GetCollisionHeight() const override { return 1.0f; }
    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
};

std::vector<DestroyObjectPacket> PacketsFor(ObjectGuid guid, WorldSession* session)
{
    std::vector<DestroyObjectPacket> result;
    for (DestroyObjectPacket const& pkt : DestroyObjectCapture::Packets)
        if (pkt.Guid == guid && pkt.Session == session)
            result.push_back(pkt);

    return result;
}

class DestroyObjectDeathFlagTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        DestroyObjectCapture::EnsureRegistered();

        Owner = CreateTestPlayer(9801, "Owner");
        Observer = CreateTestPlayer(9802, "Observer");
        Owner->SetPhaseMask(PHASEMASK_NORMAL, false);
        Observer->SetPhaseMask(PHASEMASK_NORMAL, false);
        Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Observer->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
        ObjectAccessor::AddObject(static_cast<Player*>(Owner));
        ObjectAccessor::AddObject(static_cast<Player*>(Observer));

        _template = std::make_unique<CreatureTemplate>();
        _template->Entry = 2523;
        _template->faction = TEST_FACTION_HOSTILE_TO_MONSTERS;
        _template->unit_class = CLASS_WARRIOR;
        _template->rank = 0;

        _totemProps = std::make_unique<SummonPropertiesEntry>();
        _totemProps->Category = SUMMON_CATEGORY_WILD;
        _totemProps->Type = SUMMON_TYPE_TOTEM;
        _totemProps->Slot = SUMMON_SLOT_TOTEM_FIRE;

        _summonProps = std::make_unique<SummonPropertiesEntry>();
        _summonProps->Category = SUMMON_CATEGORY_WILD;
        _summonProps->Type = SUMMON_TYPE_GUARDIAN;
        _summonProps->Slot = 0;
    }

    void TearDown() override
    {
        DestroyObjectCapture::Stop();
        DestroyObjectCapture::Packets.clear();

        Owner->RemoveAllControlled();
        Owner->RemoveFromWorld();
        Observer->RemoveFromWorld();

        for (ObjectGuid& slot : Owner->m_SummonSlot)
            slot.Clear();

        ObjectAccessor::RemoveObject(static_cast<Player*>(Owner));
        ObjectAccessor::RemoveObject(static_cast<Player*>(Observer));

        _ownedCreatures.clear();
        _ownedSummons.clear();
        _ownedTotems.clear();
        _ownedPets.clear();
        _ownedSpells.clear();

        IntegrationTestFixture::TearDown();
    }

    void MakeVisibleToBoth(WorldObject* obj)
    {
        Owner->GetObjectVisibilityContainer().LinkWorldObjectVisibility(obj);
        Observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(obj);
    }

    WorldTestTotem* CreateTotem(ObjectGuid::LowType guidLow)
    {
        auto totem = std::make_unique<WorldTestTotem>(_totemProps.get(), Owner->GetGUID(), GetTestMap(), guidLow,
            _template.get());
        WorldTestTotem* raw = totem.get();
        _ownedTotems.push_back(std::move(totem));
        return raw;
    }

    WorldTestCreature* CreateWorldCreature(ObjectGuid::LowType guidLow, bool compatMode)
    {
        auto creature = std::make_unique<WorldTestCreature>(GetTestMap(), guidLow, _template.get(), compatMode);
        WorldTestCreature* raw = creature.get();
        _ownedCreatures.push_back(std::move(creature));
        return raw;
    }

    WorldTestSummon* CreateWorldSummon(ObjectGuid::LowType guidLow)
    {
        auto summon = std::make_unique<WorldTestSummon>(_summonProps.get(), Owner->GetGUID(), GetTestMap(), guidLow,
            _template.get());
        WorldTestSummon* raw = summon.get();
        _ownedSummons.push_back(std::move(summon));
        return raw;
    }

    WorldTestPet* CreateWorldPet(ObjectGuid::LowType guidLow, PetType type)
    {
        auto pet = std::make_unique<WorldTestPet>(Owner, type, GetTestMap(), guidLow, _template.get());
        WorldTestPet* raw = pet.get();
        _ownedPets.push_back(std::move(pet));
        return raw;
    }

    void ExpectDestroyFlagForBoth(char const* label, ObjectGuid guid, uint8 expectedFlag)
    {
        SCOPED_TRACE(label);
        for (Player* viewer : { static_cast<Player*>(Owner), static_cast<Player*>(Observer) })
        {
            std::vector<DestroyObjectPacket> pkts = PacketsFor(guid, viewer->GetSession());
            ASSERT_EQ(pkts.size(), 1u);
            EXPECT_EQ(pkts[0].Size, 9u);
            EXPECT_EQ(pkts[0].OnDeath, expectedFlag);
        }
    }

    void AddInvisibilityAura(WorldTestCreature* creature, uint32 spellId)
    {
        static SpellDurationEntry const PermanentDuration{ 1, { -1, 0, -1 } };
        std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
            .WithId(spellId)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_INVISIBILITY)
            .BuildUnique();
        spellInfo->DurationEntry = &PermanentDuration;
        spellInfo->Effects[EFFECT_0].MiscValue = INVISIBILITY_GENERAL;
        spellInfo->Effects[EFFECT_0].BasePoints = 1;

        SpellInfo const* raw = spellInfo.get();
        _ownedSpells.push_back(std::move(spellInfo));
        Aura* aura = Aura::TryCreate(raw, 1, creature, creature);
        ASSERT_NE(aura, nullptr);
        aura->ApplyForTargets();
        ASSERT_TRUE(creature->HasInvisibilityAura());
    }

    TestPlayer* Owner = nullptr;
    TestPlayer* Observer = nullptr;

private:
    std::unique_ptr<CreatureTemplate> _template;
    std::unique_ptr<SummonPropertiesEntry> _totemProps;
    std::unique_ptr<SummonPropertiesEntry> _summonProps;
    std::vector<std::unique_ptr<WorldTestCreature>> _ownedCreatures;
    std::vector<std::unique_ptr<WorldTestSummon>> _ownedSummons;
    std::vector<std::unique_ptr<WorldTestTotem>> _ownedTotems;
    std::vector<std::unique_ptr<WorldTestPet>> _ownedPets;
    std::vector<std::unique_ptr<SpellInfo>> _ownedSpells;
};
}

TEST_F(DestroyObjectDeathFlagTest, KilledTotemSetsDeathFlagWhileOutOfSightDoesNot)
{
    WorldTestTotem* killedTotem = CreateTotem(101);
    killedTotem->InitStats(60000);
    MakeVisibleToBoth(killedTotem);

    WorldTestTotem* distantTotem = CreateTotem(102);
    distantTotem->SetPhaseMask(2, false);
    Observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(distantTotem);

    // A totem that leaves a player's sight uses an out-of-range update, never SMSG_DESTROY_OBJECT with flag 1.
    DestroyObjectCapture::Reset();
    Observer->UpdateVisibilityOf(distantTotem);
    EXPECT_FALSE(Observer->HaveAtClient(distantTotem));
    EXPECT_TRUE(PacketsFor(distantTotem->GetGUID(), Observer->GetSession()).empty());

    // Direct DestroyForPlayer defaults to flag 0.
    distantTotem->DestroyForPlayer(Observer);
    std::vector<DestroyObjectPacket> directPkts = PacketsFor(distantTotem->GetGUID(), Observer->GetSession());
    ASSERT_EQ(directPkts.size(), 1u);
    EXPECT_EQ(directPkts[0].Size, 9u);
    EXPECT_EQ(directPkts[0].OnDeath, 0u);

    // A killed totem leaves the world with the death flag set for every player who had it at the client.
    DestroyObjectCapture::Reset();
    killedTotem->setDeathState(DeathState::JustDied);
    killedTotem->Update(1);

    ExpectDestroyFlagForBoth("killed totem", killedTotem->GetGUID(), 1u);
}

TEST_F(DestroyObjectDeathFlagTest, ReplacedTotemSetsDeathFlagWhileDismissedPetStaysZero)
{
    WorldTestTotem* firstTotem = CreateTotem(201);
    firstTotem->InitStats(60000);
    MakeVisibleToBoth(firstTotem);

    WorldTestPet* hunterPet = CreateWorldPet(202, HUNTER_PET);
    MakeVisibleToBoth(hunterPet);

    WorldTestPet* summonedPet = CreateWorldPet(203, SUMMON_PET);
    MakeVisibleToBoth(summonedPet);

    // Replacing a living totem in the same element slot unsummons the old one with flag 1 for every viewer.
    DestroyObjectCapture::Reset();
    WorldTestTotem* replacementTotem = CreateTotem(204);
    replacementTotem->InitStats(60000);

    ExpectDestroyFlagForBoth("replaced totem", firstTotem->GetGUID(), 1u);

    // Dismissing a hunter pet (alive) or a summoned pet (put into DeathState::Corpse on dismiss) keeps flag 0.
    DestroyObjectCapture::Reset();
    hunterPet->RemoveFromWorld();
    ExpectDestroyFlagForBoth("dismissed hunter pet", hunterPet->GetGUID(), 0u);

    DestroyObjectCapture::Reset();
    summonedPet->setDeathState(DeathState::Corpse);
    summonedPet->RemoveFromWorld();
    ExpectDestroyFlagForBoth("dismissed summoned pet", summonedPet->GetGUID(), 0u);
}

TEST_F(DestroyObjectDeathFlagTest, DeadCreatureSetsDeathFlagWhileLivingDespawnAndPlayerStayZero)
{
    // Dead creature corpse removal (compatibility respawn mode).
    WorldTestCreature* deadCompat = CreateWorldCreature(301, true);
    MakeVisibleToBoth(deadCompat);
    deadCompat->setDeathState(DeathState::JustDied);

    DestroyObjectCapture::Reset();
    deadCompat->RemoveCorpse(false);
    ExpectDestroyFlagForBoth("dead creature compat", deadCompat->GetGUID(), 1u);

    // Dead creature corpse removal (dynamic respawn mode -> RemoveFromWorld).
    WorldTestCreature* deadDynamic = CreateWorldCreature(302, false);
    MakeVisibleToBoth(deadDynamic);
    deadDynamic->setDeathState(DeathState::JustDied);

    DestroyObjectCapture::Reset();
    deadDynamic->RemoveCorpse(false);
    ExpectDestroyFlagForBoth("dead creature dynamic", deadDynamic->GetGUID(), 1u);

    // Dead temporary summon immediately unsummoned on death.
    WorldTestSummon* deadSummon = CreateWorldSummon(303);
    MakeVisibleToBoth(deadSummon);
    deadSummon->setDeathState(DeathState::JustDied);

    DestroyObjectCapture::Reset();
    deadSummon->UnSummon();
    ExpectDestroyFlagForBoth("dead temp summon", deadSummon->GetGUID(), 1u);

    // Living creature despawned via DespawnOrUnsummon -> ForcedDespawn (compat and dynamic modes) keeps flag 0.
    WorldTestCreature* livingCompat = CreateWorldCreature(304, true);
    MakeVisibleToBoth(livingCompat);

    DestroyObjectCapture::Reset();
    livingCompat->DespawnOrUnsummon();
    ExpectDestroyFlagForBoth("living forced despawn compat", livingCompat->GetGUID(), 0u);

    WorldTestCreature* livingDynamic = CreateWorldCreature(305, false);
    MakeVisibleToBoth(livingDynamic);

    DestroyObjectCapture::Reset();
    livingDynamic->DespawnOrUnsummon();
    ExpectDestroyFlagForBoth("living forced despawn dynamic", livingDynamic->GetGUID(), 0u);

    // Dead non-summoned creature despawned immediately in JustDied via DespawnOrUnsummon -> ForcedDespawn sets flag 1.
    WorldTestCreature* deadJustDiedDespawn = CreateWorldCreature(309, true);
    MakeVisibleToBoth(deadJustDiedDespawn);
    deadJustDiedDespawn->setDeathState(DeathState::JustDied);

    DestroyObjectCapture::Reset();
    deadJustDiedDespawn->DespawnOrUnsummon();
    ExpectDestroyFlagForBoth("dead creature JustDied despawn", deadJustDiedDespawn->GetGUID(), 1u);

    // Dead creature despawned via DisappearAndDie sets flag 1; living one keeps flag 0.
    WorldTestCreature* deadDisappear = CreateWorldCreature(310, true);
    MakeVisibleToBoth(deadDisappear);
    deadDisappear->setDeathState(DeathState::JustDied);

    DestroyObjectCapture::Reset();
    deadDisappear->DisappearAndDie();
    ExpectDestroyFlagForBoth("dead disappear and die", deadDisappear->GetGUID(), 1u);

    WorldTestCreature* livingDisappear = CreateWorldCreature(306, true);
    MakeVisibleToBoth(livingDisappear);

    DestroyObjectCapture::Reset();
    livingDisappear->DisappearAndDie();
    ExpectDestroyFlagForBoth("living disappear and die", livingDisappear->GetGUID(), 0u);

    // Living creature with an aura whose removal refreshes visibility during setDeathState
    // sends one destroy packet with flag 0 and is not left at the client afterwards.
    WorldTestCreature* auraDespawn = CreateWorldCreature(311, true);
    ASSERT_NO_FATAL_FAILURE(AddInvisibilityAura(auraDespawn, 98101));
    MakeVisibleToBoth(auraDespawn);
    auraDespawn->SetVisibilityViewers({ Owner, Observer });

    DestroyObjectCapture::Reset();
    auraDespawn->DespawnOrUnsummon();
    EXPECT_GE(auraDespawn->VisibilityUpdatesWhileDying, 1u);
    ExpectDestroyFlagForBoth("living aura forced despawn", auraDespawn->GetGUID(), 0u);
    EXPECT_FALSE(Owner->HaveAtClient(auraDespawn));
    EXPECT_FALSE(Observer->HaveAtClient(auraDespawn));

    WorldTestCreature* auraDisappear = CreateWorldCreature(312, true);
    ASSERT_NO_FATAL_FAILURE(AddInvisibilityAura(auraDisappear, 98102));
    MakeVisibleToBoth(auraDisappear);
    auraDisappear->SetVisibilityViewers({ Owner, Observer });

    DestroyObjectCapture::Reset();
    auraDisappear->DisappearAndDie();
    EXPECT_GE(auraDisappear->VisibilityUpdatesWhileDying, 1u);
    ExpectDestroyFlagForBoth("living aura disappear and die", auraDisappear->GetGUID(), 0u);
    EXPECT_FALSE(Owner->HaveAtClient(auraDisappear));
    EXPECT_FALSE(Observer->HaveAtClient(auraDisappear));

    WorldTestCreature* livingRespawn = CreateWorldCreature(307, true);
    MakeVisibleToBoth(livingRespawn);

    DestroyObjectCapture::Reset();
    livingRespawn->Respawn(true);
    ExpectDestroyFlagForBoth("living forced respawn", livingRespawn->GetGUID(), 0u);

    // Living temporary summon unsummoned by timer/script keeps flag 0.
    WorldTestSummon* livingSummon = CreateWorldSummon(308);
    MakeVisibleToBoth(livingSummon);

    DestroyObjectCapture::Reset();
    livingSummon->UnSummon();
    ExpectDestroyFlagForBoth("living temp summon", livingSummon->GetGUID(), 0u);

    // A dead player leaving the world (logout / teleport) keeps flag 0.
    TestPlayer* deadPlayer = CreateTestPlayer(9803, "DeadPlayer");
    deadPlayer->SetPhaseMask(PHASEMASK_NORMAL, false);
    MakeVisibleToBoth(deadPlayer);
    deadPlayer->setDeathState(DeathState::Corpse);

    DestroyObjectCapture::Reset();
    deadPlayer->WorldObject::RemoveFromWorld();
    ExpectDestroyFlagForBoth("dead player leaving world", deadPlayer->GetGUID(), 0u);
}
