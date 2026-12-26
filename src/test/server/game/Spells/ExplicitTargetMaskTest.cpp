/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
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
#include "CreatureData.h"
#include "Define.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "UnitDefines.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_MINIPET_SPELL_ID = 99701;
constexpr uint32 TEST_RAID_CLASS_SPELL_ID = 99702;

class TypedTestCreature : public TestCreature
{
public:
    void SetCreatureTemplateForTest(CreatureTemplate const* tmpl) { m_creatureInfo = tmpl; }
};

class TestGroup : public Group
{
public:
    TestGroup(uint8 groupType, ObjectGuid::LowType groupGuidLow, Player* leader)
    {
        m_groupType = GroupType(groupType);
        m_guid = ObjectGuid::Create<HighGuid::Group>(groupGuidLow);
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
        if (isRaidGroup())
            _initRaidSubGroupsCounter();
    }

    ~TestGroup()
    {
        for (Player* player : _linked)
            if (player->GetGroup() == this)
                player->SetGroup(nullptr);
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
        SubGroupCounterIncrease(subgroup);

        player->SetGroup(this, subgroup);
        _linked.push_back(player);
    }

private:
    std::vector<Player*> _linked;
};

class ExplicitTargetMaskTest : public IntegrationTestFixture
{
protected:
    void TearDown() override
    {
        for (TestPlayer* player : _registeredPlayers)
            ObjectAccessor::RemoveObject<Player>(player);
        _registeredPlayers.clear();

        for (TypedTestCreature* creature : _typedCreatures)
        {
            if (creature->IsInWorld())
                creature->RemoveFromWorld();

            delete creature;
        }
        _typedCreatures.clear();

        IntegrationTestFixture::TearDown();
        _templates.clear();
    }

    TestPlayer* CreateRegisteredPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        player->SetLevel(80);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        player->SetPhaseMask(1, false);
        ObjectAccessor::AddObject<Player>(player);
        _registeredPlayers.push_back(player);
        return player;
    }

    TypedTestCreature* CreateTypedCreature(ObjectGuid::LowType guidLow, uint32 entry, uint32 creatureType,
                                           uint32 faction = TEST_FACTION_HOSTILE_TO_MONSTERS)
    {
        auto tmpl = std::make_unique<CreatureTemplate>();
        tmpl->Entry = entry;
        tmpl->faction = faction;
        tmpl->unit_class = CLASS_WARRIOR;
        tmpl->type = creatureType;
        tmpl->BaseAttackTime = 2000;
        tmpl->RangeAttackTime = 2000;
        CreatureTemplate const* raw = tmpl.get();
        _templates.push_back(std::move(tmpl));

        auto* creature = new TypedTestCreature();
        creature->ForceInitValues(guidLow, entry);
        creature->SetCreatureTemplateForTest(raw);
        creature->SetTestMap(GetTestMap());
        creature->SetInWorld(true);
        creature->SetAlive(true);
        creature->SetPhase(1);
        creature->SetFaction(faction);
        creature->SetLevel(80);
        creature->SetMaxHealth(10000);
        creature->SetHealth(10000);
        _typedCreatures.push_back(creature);
        return creature;
    }

    std::vector<TestPlayer*> _registeredPlayers;
    std::vector<TypedTestCreature*> _typedCreatures;
    std::vector<std::unique_ptr<CreatureTemplate>> _templates;
};
} // namespace

// Pet Biscuit and similar companion spells require a non-combat pet as target, as the client does.
// cppcheck-suppress syntaxError
TEST_F(ExplicitTargetMaskTest, MinipetTargetRequiresNonCombatPet)
{
    std::unique_ptr<SpellInfo> petSpell = SpellInfoBuilder()
        .WithId(TEST_MINIPET_SPELL_ID)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_SCALE)
        .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_MINIPET)
        .BuildUnique();
    petSpell->_InitializeExplicitTargetMask();

    EXPECT_EQ(petSpell->GetExplicitTargetMask(), uint32(TARGET_FLAG_UNIT_MINIPET));
    EXPECT_TRUE(petSpell->NeedsExplicitUnitTarget());

    TestPlayer* caster = CreateRegisteredPlayer(99711, "PetOwner");
    TestPlayer* otherPlayer = CreateRegisteredPlayer(99712, "Bystander");
    TypedTestCreature* ownPet = CreateTypedCreature(99713, 99713, CREATURE_TYPE_NON_COMBAT_PET);
    TypedTestCreature* otherPet = CreateTypedCreature(99714, 99714, CREATURE_TYPE_NON_COMBAT_PET);
    TypedTestCreature* regularBeast = CreateTypedCreature(99715, 99715, CREATURE_TYPE_BEAST);
    caster->SetCritterGUID(ownPet->GetGUID());
    otherPlayer->SetCritterGUID(otherPet->GetGUID());

    EXPECT_EQ(petSpell->CheckExplicitTarget(caster, ownPet), SPELL_CAST_OK);
    EXPECT_EQ(petSpell->CheckExplicitTarget(caster, otherPet), SPELL_CAST_OK);
    EXPECT_EQ(petSpell->CheckExplicitTarget(caster, otherPlayer), SPELL_FAILED_BAD_TARGETS);
    EXPECT_EQ(petSpell->CheckExplicitTarget(caster, regularBeast), SPELL_FAILED_BAD_TARGETS);
    EXPECT_EQ(petSpell->CheckExplicitTarget(caster, nullptr), SPELL_FAILED_BAD_TARGETS);

    Spell spell(caster, petSpell.get(), TRIGGERED_NONE);
    SpellCastTargets emptyTargets;
    spell.InitExplicitTargets(emptyTargets);
    EXPECT_EQ(spell.m_targets.GetUnitTarget(), nullptr);
}

// Greater Blessings require a target in the caster's party or raid, matching the client check.
// cppcheck-suppress syntaxError
TEST_F(ExplicitTargetMaskTest, RaidClassTargetRequiresRaidMember)
{
    std::unique_ptr<SpellInfo> blessing = SpellInfoBuilder()
        .WithId(TEST_RAID_CLASS_SPELL_ID)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STAT)
        .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_AREA_RAID_CLASS)
        .BuildUnique();
    blessing->_InitializeExplicitTargetMask();

    EXPECT_EQ(blessing->GetExplicitTargetMask(), uint32(TARGET_FLAG_UNIT_RAID));
    EXPECT_TRUE(blessing->NeedsExplicitUnitTarget());

    TestPlayer* caster = CreateRegisteredPlayer(99721, "Paladin");
    TestPlayer* allySameGroup = CreateRegisteredPlayer(99722, "AllyOne");
    TestPlayer* allyOtherSubgroup = CreateRegisteredPlayer(99723, "AllyTwo");
    TestPlayer* outsider = CreateRegisteredPlayer(99724, "Outsider");
    TypedTestCreature* allyPet = CreateTypedCreature(99725, 99725, CREATURE_TYPE_BEAST);
    allyPet->SetOwnerGUID(allySameGroup->GetGUID());
    allyPet->SetControlledByPlayer(true);
    allyPet->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
    TypedTestCreature* friendlyNpc = CreateTypedCreature(99726, 99726, CREATURE_TYPE_HUMANOID);

    // Solo caster: self is accepted, ungrouped players and regular NPCs are rejected.
    EXPECT_EQ(blessing->CheckExplicitTarget(caster, caster), SPELL_CAST_OK);
    EXPECT_EQ(blessing->CheckExplicitTarget(caster, outsider), SPELL_FAILED_BAD_TARGETS);
    EXPECT_EQ(blessing->CheckExplicitTarget(caster, friendlyNpc), SPELL_FAILED_BAD_TARGETS);

    // Party: caster and party member are accepted, outsider is rejected.
    {
        TestGroup party(GROUPTYPE_NORMAL, 99701, caster);
        party.AddTestMember(caster, 0);
        party.AddTestMember(allySameGroup, 0);

        EXPECT_EQ(blessing->CheckExplicitTarget(caster, allySameGroup), SPELL_CAST_OK);
        EXPECT_EQ(blessing->CheckExplicitTarget(caster, outsider), SPELL_FAILED_BAD_TARGETS);
    }

    // Raid: same subgroup, another subgroup, and a raid member's pet are accepted; outsider is rejected.
    {
        TestGroup raid(GROUPTYPE_RAID, 99702, caster);
        raid.AddTestMember(caster, 0);
        raid.AddTestMember(allySameGroup, 0);
        raid.AddTestMember(allyOtherSubgroup, 1);

        EXPECT_EQ(blessing->CheckExplicitTarget(caster, allySameGroup), SPELL_CAST_OK);
        EXPECT_EQ(blessing->CheckExplicitTarget(caster, allyOtherSubgroup), SPELL_CAST_OK);
        EXPECT_EQ(blessing->CheckExplicitTarget(caster, allyPet), SPELL_CAST_OK);
        EXPECT_EQ(blessing->CheckExplicitTarget(caster, outsider), SPELL_FAILED_BAD_TARGETS);
    }

    // With no explicit target provided, a raid-target spell falls back to self.
    Spell spell(caster, blessing.get(), TRIGGERED_NONE);
    SpellCastTargets emptyTargets;
    spell.InitExplicitTargets(emptyTargets);
    EXPECT_EQ(spell.m_targets.GetUnitTarget(), caster);
}
