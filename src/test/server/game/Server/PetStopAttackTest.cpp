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

#include "CharmInfo.h"
#include "CreatureData.h"
#include "DBCStructure.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Pet.h"
#include "PetDefines.h"
#include "PetPackets.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 PET_ENTRY = 90841;
constexpr uint32 GUARDIAN_ENTRY = 90842;
constexpr uint32 UNCONTROLLED_ENTRY = 90843;
constexpr uint32 TARGET_ENTRY = 90844;
constexpr uint32 LEAVE_COMBAT_SPELL_ID = 908401;

class TestStopPet : public Pet
{
public:
    explicit TestStopPet(Player* owner) : Pet(owner, HUNTER_PET) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        SetEntry(tmpl->Entry);
        m_creatureInfo = tmpl;
        SetLevel(80);
        SetMaxHealth(10000);
        SetHealth(10000);
        SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        SetPhaseMask(PHASEMASK_NORMAL, false);
        m_ControlledByPlayer = true;
    }
};

class PetStopAttackTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        PermanentDuration.Duration[0] = PermanentDuration.Duration[1] = PermanentDuration.Duration[2] = -1;

        Owner = CreateTestPlayer(90840, "StopAttackOwner");
        Owner->SetLevel(80);
        Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Owner->SetMaxHealth(10000);
        Owner->SetHealth(10000);
        Owner->SetPhaseMask(PHASEMASK_NORMAL, false);
        ObjectAccessor::AddObject<Player>(Owner);

        Target = CreateTestCreature(90849, TARGET_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Target->GetGUID(), Target);

        _petTemplate = std::make_unique<CreatureTemplate>();
        _petTemplate->Entry = PET_ENTRY;
    }

    void TearDown() override
    {
        if (ActivePet)
        {
            Owner->m_Controlled.erase(ActivePet);
            ActivePet->AttackStop();
            ActivePet->GetCombatManager().EndAllCombat();
            ActivePet->SetCharmerGUID(ObjectGuid::Empty);
            GetTestMap()->GetObjectsStore().Remove<Creature>(ActivePet->GetGUID());
            ActivePet->RemoveFromWorld();
            delete ActivePet;
            ActivePet = nullptr;
        }

        for (TestCreature* creature : _extraCreatures)
        {
            creature->AttackStop();
            creature->GetCombatManager().EndAllCombat();
            creature->SetCharmerGUID(ObjectGuid::Empty);
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }
        _extraCreatures.clear();

        for (TestPlayer* player : _extraPlayers)
        {
            player->RemoveAllAuras();
            player->AttackStop();
            player->GetCombatManager().EndAllCombat();
            player->SetCharmerGUID(ObjectGuid::Empty);
            player->DeleteCharmInfo();
            ObjectAccessor::RemoveObject<Player>(player);
        }
        _extraPlayers.clear();

        if (Target)
        {
            Target->AttackStop();
            Target->GetCombatManager().EndAllCombat();
            GetTestMap()->GetObjectsStore().Remove<Creature>(Target->GetGUID());
        }

        Owner->GetCombatManager().EndAllCombat();
        Owner->m_Controlled.clear();
        Owner->SetPetGUID(ObjectGuid::Empty);
        Owner->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
        Owner->SetGuidValue(UNIT_FIELD_SUMMON, ObjectGuid::Empty);
        ObjectAccessor::RemoveObject<Player>(Owner);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateExtraPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetLevel(80);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        player->SetPhaseMask(PHASEMASK_NORMAL, false);
        ObjectAccessor::AddObject<Player>(player);
        _extraPlayers.push_back(player);
        return player;
    }

    TestCreature* CreateRegisteredCreature(ObjectGuid::LowType guidLow, uint32 entry)
    {
        TestCreature* creature = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
        creature->SetEntry(entry);
        creature->SetControlledByPlayer(true);
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        _extraCreatures.push_back(creature);
        return creature;
    }

    TestCreature* CreateControllableGuardian(ObjectGuid::LowType guidLow, uint32 entry)
    {
        TestCreature* guardian = CreateRegisteredCreature(guidLow, entry);
        guardian->AddUnitTypeMask(UNIT_MASK_CONTROLLABLE_GUARDIAN);
        guardian->SetOwnerGUID(Owner->GetGUID());
        guardian->InitCharmInfo();
        Owner->m_Controlled.insert(guardian);
        return guardian;
    }

    TestStopPet* CreateOwnedPet(ObjectGuid::LowType guidLow)
    {
        ActivePet = new TestStopPet(Owner);
        ActivePet->ForceInitValues(guidLow, _petTemplate.get());
        ActivePet->SetMap(GetTestMap());
        GetTestMap()->GetObjectsStore().Insert<Creature>(ActivePet->GetGUID(), ActivePet);
        ActivePet->AddToWorld();
        ActivePet->SetOwnerGUID(Owner->GetGUID());
        Owner->SetPetGUID(ActivePet->GetGUID());
        Owner->SetMinionGUID(ActivePet->GetGUID());
        Owner->m_Controlled.insert(ActivePet);
        return ActivePet;
    }

    SpellInfo* AddSpell(SpellInfoBuilder& builder)
    {
        _spells.push_back(builder.BuildUnique());
        _spells.back()->DurationEntry = &PermanentDuration;
        return _spells.back().get();
    }

    void SendPetStopAttack(ObjectGuid petGuid)
    {
        WorldPacket packet(CMSG_PET_STOP_ATTACK, 8);
        packet << petGuid;
        WorldPackets::Pet::PetStopAttack stopAttack(std::move(packet));
        stopAttack.Read();
        Owner->GetSession()->HandlePetStopAttack(stopAttack);
    }

    SpellDurationEntry PermanentDuration{};
    TestPlayer* Owner = nullptr;
    TestCreature* Target = nullptr;
    TestStopPet* ActivePet = nullptr;

private:
    std::unique_ptr<CreatureTemplate> _petTemplate;
    std::vector<std::unique_ptr<SpellInfo>> _spells;
    std::vector<TestCreature*> _extraCreatures;
    std::vector<TestPlayer*> _extraPlayers;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(PetStopAttackTest, CharmedPlayerStopsAttackingWithoutClearingLeaveCombatAuras)
{
    TestPlayer* charmedPlayer = CreateExtraPlayer(90845, "CharmedPlayer");
    charmedPlayer->SetCharmerGUID(Owner->GetGUID());
    charmedPlayer->InitCharmInfo();
    Owner->SetGuidValue(UNIT_FIELD_CHARM, charmedPlayer->GetGUID());
    Owner->m_Controlled.insert(charmedPlayer);

    ASSERT_TRUE(charmedPlayer->Attack(Target, true));
    charmedPlayer->GetCharmInfo()->SetIsCommandAttack(true);

    SpellInfo* leaveCombatBuff = AddSpell(SpellInfoBuilder()
        .WithId(LEAVE_COMBAT_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY));
    leaveCombatBuff->AuraInterruptFlags = AURA_INTERRUPT_FLAG_LEAVE_COMBAT;
    ASSERT_NE(charmedPlayer->AddAura(leaveCombatBuff, 0x1, charmedPlayer), nullptr);

    SendPetStopAttack(charmedPlayer->GetGUID());

    EXPECT_EQ(charmedPlayer->GetVictim(), nullptr);
    EXPECT_FALSE(charmedPlayer->GetCharmInfo()->IsCommandAttack());
    EXPECT_TRUE(charmedPlayer->HasAura(LEAVE_COMBAT_SPELL_ID));
}

TEST_F(PetStopAttackTest, ControllableGuardianStopsAttackingWhileUncontrolledSummonDoesNot)
{
    TestCreature* guardian = CreateRegisteredCreature(90846, GUARDIAN_ENTRY);
    guardian->AddUnitTypeMask(UNIT_MASK_CONTROLLABLE_GUARDIAN);
    guardian->SetOwnerGUID(Owner->GetGUID());
    guardian->InitCharmInfo();
    Owner->SetMinionGUID(guardian->GetGUID());
    Owner->m_Controlled.insert(guardian);

    ASSERT_TRUE(guardian->Attack(Target, true));
    guardian->GetCharmInfo()->SetIsCommandAttack(true);
    guardian->SetUnitFlag(UNIT_FLAG_PET_IN_COMBAT);

    TestCreature* uncontrolled = CreateRegisteredCreature(90847, UNCONTROLLED_ENTRY);
    uncontrolled->SetOwnerGUID(Owner->GetGUID());
    ASSERT_TRUE(uncontrolled->Attack(Target, true));

    SendPetStopAttack(uncontrolled->GetGUID());
    EXPECT_EQ(uncontrolled->GetVictim(), Target);

    SendPetStopAttack(guardian->GetGUID());
    EXPECT_EQ(guardian->GetVictim(), nullptr);
    EXPECT_FALSE(guardian->GetCharmInfo()->IsCommandAttack());
    EXPECT_FALSE(guardian->HasUnitFlag(UNIT_FLAG_PET_IN_COMBAT));
}

TEST_F(PetStopAttackTest, OwnPetCharmedByAnotherCannotBeStoppedByOwner)
{
    TestPlayer* enemy = CreateExtraPlayer(90848, "EnemyCharmer");
    TestStopPet* pet = CreateOwnedPet(90850);
    pet->SetCharmerGUID(enemy->GetGUID());

    ASSERT_TRUE(pet->Attack(Target, true));
    pet->GetCharmInfo()->SetIsCommandAttack(true);

    SendPetStopAttack(pet->GetGUID());

    EXPECT_EQ(pet->GetVictim(), Target);
    EXPECT_TRUE(pet->GetCharmInfo()->IsCommandAttack());
}

TEST_F(PetStopAttackTest, StopAttackStopsAllSameEntryControllableGuardians)
{
    TestCreature* first = CreateControllableGuardian(90851, GUARDIAN_ENTRY);
    TestCreature* second = CreateControllableGuardian(90852, GUARDIAN_ENTRY);
    TestCreature* other = CreateControllableGuardian(90853, UNCONTROLLED_ENTRY);
    Owner->SetMinionGUID(first->GetGUID());

    TestCreature* const guardians[] = { first, second, other };
    for (TestCreature* guardian : guardians)
    {
        ASSERT_TRUE(guardian->Attack(Target, true));
        guardian->GetCharmInfo()->SetIsCommandAttack(true);
        guardian->SetUnitFlag(UNIT_FLAG_PET_IN_COMBAT);
    }

    SendPetStopAttack(first->GetGUID());

    TestCreature* const sameEntry[] = { first, second };
    for (TestCreature* guardian : sameEntry)
    {
        EXPECT_EQ(guardian->GetVictim(), nullptr);
        EXPECT_FALSE(guardian->GetCharmInfo()->IsCommandAttack());
        EXPECT_FALSE(guardian->HasUnitFlag(UNIT_FLAG_PET_IN_COMBAT));
    }

    EXPECT_EQ(other->GetVictim(), Target);
    EXPECT_TRUE(other->GetCharmInfo()->IsCommandAttack());
    EXPECT_TRUE(other->HasUnitFlag(UNIT_FLAG_PET_IN_COMBAT));
}
