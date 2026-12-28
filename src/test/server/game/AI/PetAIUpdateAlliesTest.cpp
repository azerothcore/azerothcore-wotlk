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
#include "DBCStores.h"
#include "Group.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Pet.h"
#include "PetAI.h"
#include "Player.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

/**
 * @file PetAIUpdateAlliesTest.cpp
 * @brief Friendly autocast target selection in PetAI::UpdateAllies
 *
 * Pets must keep their owner as a valid friendly autocast target while grouped,
 * and refresh their ally set when leaving a party or changing owner.
 */

namespace
{
constexpr uint32 TEST_DISPLAY_ID = 908501;
constexpr uint32 MASTER_BUFF_SPELL_ID = 908502;
constexpr uint32 RAID_BUFF_SPELL_ID = 908503;
constexpr uint32 ALLY_BUFF_SPELL_ID = 908504;
constexpr uint32 ALLY_REFRESH_MS = 10 * IN_MILLISECONDS;

class TestGroup : public Group
{
public:
    TestGroup() = default;

    ~TestGroup()
    {
        ClearMembers();
    }

    void AddTestMember(Player* player, uint8 subgroup = 0)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = subgroup;
        slot.flags = 0;
        slot.roles = 0;
        m_memberSlots.push_back(slot);

        player->SetGroup(this, subgroup);
        _linkedMembers.push_back(player);
    }

    void ClearMembers()
    {
        for (Player* player : _linkedMembers)
        {
            if (player->GetGroup() == this)
                player->SetGroup(nullptr);
        }

        _linkedMembers.clear();
        m_memberSlots.clear();
    }

private:
    std::vector<Player*> _linkedMembers;
};

class TestAllyPet : public Pet
{
public:
    explicit TestAllyPet(Player* owner) : Pet(owner, HUNTER_PET) { }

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
        GetCharmInfo()->SetPetNumber(guidLow, false);
    }
};

class PetAIUpdateAlliesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EnsureStores();

        Owner = CreatePlayer(90851, "PetOwner");
        Teammate = CreatePlayer(90852, "Teammate");

        _range.RangeMax[0] = _range.RangeMax[1] = 40.0f;
        _duration.Duration[0] = -1;
        _duration.Duration[1] = 0;
        _duration.Duration[2] = -1;

        RegisterBuffSpell(MASTER_BUFF_SPELL_ID, TARGET_UNIT_MASTER, 0, 0);
        RegisterBuffSpell(RAID_BUFF_SPELL_ID, TARGET_UNIT_TARGET_RAID, SPELL_ATTR1_EXCLUDE_CASTER,
            TARGET_FLAG_UNIT_RAID);
        RegisterBuffSpell(ALLY_BUFF_SPELL_ID, TARGET_UNIT_TARGET_ALLY, SPELL_ATTR1_EXCLUDE_CASTER,
            TARGET_FLAG_UNIT_ALLY);

        _petTemplate = std::make_unique<CreatureTemplate>();
        AllyPet = std::make_unique<TestAllyPet>(Owner);
        AllyPet->ForceInitValues(90853, _petTemplate.get());
        AllyPet->SetMap(GetTestMap());
        AllyPet->SetVisibilityDistanceOverride(VisibilityDistanceType::Normal);
        GetTestMap()->GetObjectsStore().Insert<Creature>(AllyPet->GetGUID(), AllyPet.get());
        AllyPet->AddToWorld();
        AllyPet->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        AllyPet->SetPhaseMask(1, false);
        AllyPet->SetLevel(80);
        AllyPet->SetMaxHealth(10000);
        AllyPet->SetHealth(10000);
        AllyPet->SetNativeDisplayId(TEST_DISPLAY_ID);
        AllyPet->SetDisplayId(TEST_DISPLAY_ID);
        AllyPet->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        AllyPet->SetOwnerGUID(Owner->GetGUID());
        Owner->SetPetGUID(AllyPet->GetGUID());
        AllyPet->SetReactState(REACT_PASSIVE);
        AllyPet->GetCharmInfo()->SetCommandState(COMMAND_FOLLOW);
        AllyPet->GetCharmInfo()->SetIsFollowing(true);
        AllyPet->AIM_Initialize(new PetAI(AllyPet.get()));
    }

    void TearDown() override
    {
        for (Unit* unit : std::initializer_list<Unit*>{ AllyPet.get(), Owner, Teammate })
        {
            if (!unit)
                continue;

            unit->InterruptNonMeleeSpells(true);
            unit->m_Events.KillAllEvents(true);
            unit->RemoveAllAuras();
            unit->GetCombatManager().EndAllCombat();
        }

        if (AllyPet)
        {
            Owner->SetPetGUID(ObjectGuid::Empty);
            Teammate->SetPetGUID(ObjectGuid::Empty);
            AllyPet->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->GetObjectsStore().Remove<Creature>(AllyPet->GetGUID());
            AllyPet->RemoveFromWorld();
            AllyPet.reset();
        }

        ObjectAccessor::RemoveObject<Player>(Teammate);
        ObjectAccessor::RemoveObject<Player>(Owner);

        for (uint32 spellId : { MASTER_BUFF_SPELL_ID, RAID_BUFF_SPELL_ID, ALLY_BUFF_SPELL_ID })
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetPhaseMask(1, false);
        player->SetLevel(80);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        player->SetNativeDisplayId(TEST_DISPLAY_ID);
        player->SetDisplayId(TEST_DISPLAY_ID);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    void RegisterBuffSpell(uint32 spellId, uint32 targetA, uint32 attrEx, uint32 explicitTargetMask)
    {
        std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
            .WithId(spellId)
            .WithAttributesEx(attrEx)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, targetA)
            .BuildUnique();
        info->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        info->ExplicitTargetMask = explicitTargetMask;
        info->RangeEntry = &_range;
        info->DurationEntry = &_duration;
        sSpellMgr->SetSpellInfoForTest(spellId, info.release());
    }

    static void EnsureStores()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        if (sCreatureDisplayInfoStore.LookupEntry(TEST_DISPLAY_ID))
            return;

        auto* model = new CreatureModelDataEntry{};
        model->Id = TEST_DISPLAY_ID;
        model->Scale = 1.0f;
        model->CollisionWidth = 1.0f;
        model->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, model);

        auto* display = new CreatureDisplayInfoEntry{};
        display->Displayid = TEST_DISPLAY_ID;
        display->ModelId = TEST_DISPLAY_ID;
        display->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, display);
    }

    TestPlayer* Owner = nullptr;
    TestPlayer* Teammate = nullptr;
    std::unique_ptr<TestAllyPet> AllyPet;

private:
    std::unique_ptr<CreatureTemplate> _petTemplate;
    SpellRangeEntry _range{};
    SpellDurationEntry _duration{};
};
}

// cppcheck-suppress syntaxError
TEST_F(PetAIUpdateAlliesTest, GroupedPetAutocastsMasterSpellOnOwner)
{
    TestGroup group;
    group.AddTestMember(Owner);
    group.AddTestMember(Teammate);

    AllyPet->m_autospells.push_back(MASTER_BUFF_SPELL_ID);
    AllyPet->AI()->UpdateAI(ALLY_REFRESH_MS);

    EXPECT_TRUE(Owner->HasAura(MASTER_BUFF_SPELL_ID));
}

// cppcheck-suppress syntaxError
TEST_F(PetAIUpdateAlliesTest, GroupedPetAutocastsFriendlyRaidSpellOnOwner)
{
    TestGroup group;
    group.AddTestMember(Owner);
    group.AddTestMember(Teammate);

    // Teammate already has the buff so only the owner needs it
    ASSERT_NE(AllyPet->AddAura(RAID_BUFF_SPELL_ID, Teammate), nullptr);

    AllyPet->m_autospells.push_back(RAID_BUFF_SPELL_ID);
    AllyPet->AI()->UpdateAI(ALLY_REFRESH_MS);

    EXPECT_TRUE(Owner->HasAura(RAID_BUFF_SPELL_ID));
}

// cppcheck-suppress syntaxError
TEST_F(PetAIUpdateAlliesTest, LeavingTwoPlayerPartyClearsExMemberAndRestoresOwner)
{
    TestGroup group;
    group.AddTestMember(Owner);
    group.AddTestMember(Teammate);

    // Populate the ally set while in the 2-player party
    AllyPet->AI()->UpdateAI(ALLY_REFRESH_MS);

    // Disband the party and refresh allies while solo
    group.ClearMembers();
    AllyPet->m_autospells.push_back(ALLY_BUFF_SPELL_ID);

    // The owner has the buff already, so only the ex-member could get it
    ASSERT_NE(AllyPet->AddAura(ALLY_BUFF_SPELL_ID, Owner), nullptr);
    AllyPet->AI()->UpdateAI(ALLY_REFRESH_MS);
    EXPECT_FALSE(Teammate->HasAura(ALLY_BUFF_SPELL_ID));

    Owner->RemoveAurasDueToSpell(ALLY_BUFF_SPELL_ID);
    AllyPet->AI()->UpdateAI(ALLY_REFRESH_MS);
    EXPECT_TRUE(Owner->HasAura(ALLY_BUFF_SPELL_ID));
}

// cppcheck-suppress syntaxError
TEST_F(PetAIUpdateAlliesTest, SoloOwnerChangeRefreshesAllySet)
{
    // Populate the 2-entry solo ally set for the original owner
    AllyPet->AI()->UpdateAI(ALLY_REFRESH_MS);

    // Switch control to another solo player
    Owner->SetPetGUID(ObjectGuid::Empty);
    AllyPet->SetOwnerGUID(Teammate->GetGUID());
    Teammate->SetPetGUID(AllyPet->GetGUID());

    AllyPet->m_autospells.push_back(ALLY_BUFF_SPELL_ID);
    AllyPet->AI()->UpdateAI(ALLY_REFRESH_MS);

    EXPECT_TRUE(Teammate->HasAura(ALLY_BUFF_SPELL_ID));
    EXPECT_FALSE(Owner->HasAura(ALLY_BUFF_SPELL_ID));
}
