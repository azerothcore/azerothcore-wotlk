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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "IntegrationTestFixture.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "ThreatManager.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 SPELL_BATTLE_STANCE_PASSIVE = 21156;
constexpr uint32 SPELL_BLOODRAGE = 29131;
constexpr uint32 SPELL_REPLENISHMENT = 57669;
constexpr uint32 SPELL_TANK_CLASS_PASSIVE_THREAT = 57340;

class PeriodicEnergizeThreatTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        PermanentDuration.Duration[0] = PermanentDuration.Duration[1] = PermanentDuration.Duration[2] = -1;
        Caster = CreatePlayer(1, "Caster");
    }

    void TearDown() override
    {
        for (TestCreature* mob : Mobs)
            mob->CleanupCombatState();
        for (TestPlayer* player : Players)
            player->RemoveAllAuras();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayer(ObjectGuid::LowType guid, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guid, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetLevel(80);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        Players.push_back(player);
        return player;
    }

    void EngageMobs(uint32 count, Unit* victim)
    {
        for (uint32 i = 0; i < count; ++i)
        {
            Mobs.push_back(CreateTestCreature(100 + i, 12345, TEST_FACTION_HOSTILE_TO_ALL));
            Mobs.back()->TestGetThreatMgr().AddThreat(victim, 0.0f);
        }
    }

    Aura* AddAura(uint32 spellId, SpellSchoolMask school, AuraType type, int32 amount, int32 miscValue, Unit* target)
    {
        Spells.push_back(SpellInfoBuilder()
            .WithId(spellId)
            .WithSchoolMask(school)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, type)
            .WithEffectBasePoints(0, amount)
            .WithEffectMiscValue(0, miscValue)
            .BuildUnique());
        Spells.back()->DurationEntry = &PermanentDuration;
        return Caster->AddAura(Spells.back().get(), 0x1, target);
    }

    void Tick(Aura* aura, Unit* target)
    {
        aura->GetEffect(EFFECT_0)->PeriodicTick(aura->GetApplicationOfTarget(target->GetGUID()), Caster);
    }

    SpellDurationEntry PermanentDuration{};
    std::vector<std::unique_ptr<SpellInfo>> Spells;
    std::vector<TestPlayer*> Players;
    std::vector<TestCreature*> Mobs;
    TestPlayer* Caster = nullptr;
};
} // namespace

TEST_F(PeriodicEnergizeThreatTest, BloodrageTickUsesTheStanceModifier)
{
    Caster->setPowerType(POWER_RAGE);
    Caster->SetMaxPower(POWER_RAGE, 1000);
    Caster->SetPower(POWER_RAGE, 0);
    ASSERT_NE(AddAura(SPELL_BATTLE_STANCE_PASSIVE, SPELL_SCHOOL_MASK_NORMAL, SPELL_AURA_MOD_THREAT, -20,
        SPELL_SCHOOL_MASK_ALL, Caster), nullptr);
    Aura* bloodrage = AddAura(SPELL_BLOODRAGE, SPELL_SCHOOL_MASK_NORMAL, SPELL_AURA_PERIODIC_ENERGIZE, 10, POWER_RAGE,
        Caster);
    ASSERT_NE(bloodrage, nullptr);
    EngageMobs(6, Caster);

    Tick(bloodrage, Caster);

    ASSERT_EQ(Caster->GetPower(POWER_RAGE), 10u);
    // 10 x 0.5 x 0.8 over 6 mobs, which the client gets as 66
    for (TestCreature* mob : Mobs)
        EXPECT_FLOAT_EQ(mob->TestGetThreatMgr().GetThreat(Caster), 10 * 0.5f * 0.8f / 6);
}

TEST_F(PeriodicEnergizeThreatTest, ReplenishmentTickUsesTheModifierOfItsCaster)
{
    TestPlayer* healer = CreatePlayer(2, "Healer");
    healer->SetMaxPower(POWER_MANA, 10000);
    healer->SetPower(POWER_MANA, 0);
    ASSERT_NE(AddAura(SPELL_TANK_CLASS_PASSIVE_THREAT, SPELL_SCHOOL_MASK_NORMAL, SPELL_AURA_MOD_THREAT, 43,
        SPELL_SCHOOL_MASK_ALL, Caster), nullptr);
    Aura* replenishment = AddAura(SPELL_REPLENISHMENT, SPELL_SCHOOL_MASK_NATURE, SPELL_AURA_PERIODIC_ENERGIZE, 40,
        POWER_MANA, healer);
    ASSERT_NE(replenishment, nullptr);
    EngageMobs(2, healer);

    Tick(replenishment, healer);

    ASSERT_EQ(healer->GetPower(POWER_MANA), 40u);
    for (TestCreature* mob : Mobs)
    {
        EXPECT_FLOAT_EQ(mob->TestGetThreatMgr().GetThreat(Caster), 40 * 0.5f * 1.43f / 2);
        EXPECT_FLOAT_EQ(mob->TestGetThreatMgr().GetThreat(healer), 0.0f);
    }
}
