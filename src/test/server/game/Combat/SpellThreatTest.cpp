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
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "ThreatManager.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 SPELL_BATTLE_STANCE_PASSIVE = 21156;
constexpr uint32 SPELL_HEROIC_STRIKE = 284;
constexpr uint32 SPELL_JUDGEMENTS_OF_THE_WISE = 31930;

class SpellThreatTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        PermanentDuration.Duration[0] = PermanentDuration.Duration[1] = PermanentDuration.Duration[2] = -1;
        Caster = CreateTestPlayer(1, "Caster");
        Caster->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Caster->SetLevel(80);
        Caster->SetMaxHealth(10000);
        Caster->SetHealth(10000);
    }

    void TearDown() override
    {
        for (TestCreature* mob : Mobs)
        {
            mob->CleanupCombatState();
            GetTestMap()->GetObjectsStore().Remove<Creature>(mob->GetGUID());
        }
        Caster->RemoveAllAuras();
        for (uint32 spellId : { SPELL_HEROIC_STRIKE, SPELL_JUDGEMENTS_OF_THE_WISE })
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);
        IntegrationTestFixture::TearDown();
    }

    void EngageMobs(uint32 count)
    {
        for (uint32 i = 0; i < count; ++i)
        {
            Mobs.push_back(CreateTestCreature(100 + i, 12345, TEST_FACTION_HOSTILE_TO_ALL));
            GetTestMap()->GetObjectsStore().Insert<Creature>(Mobs.back()->GetGUID(), Mobs.back());
            Mobs.back()->TestGetThreatMgr().AddThreat(Caster, 0.0f);
        }
    }

    // Without a spell_threat row the flat threat of a spell is its level
    SpellInfo const* CreateHarmfulSpell(uint32 flatThreat)
    {
        SpellInfo* spellInfo = SpellInfoBuilder()
            .WithId(SPELL_HEROIC_STRIKE)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
            .WithSpellFamilyName(SPELLFAMILY_WARRIOR)
            .WithSpellFamilyFlags(0x40)
            .WithEffect(EFFECT_0, SPELL_EFFECT_WEAPON_DAMAGE)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY)
            .Build();
        spellInfo->SpellLevel = flatThreat;
        sSpellMgr->SetSpellInfoForTest(SPELL_HEROIC_STRIKE, spellInfo);
        return spellInfo;
    }

    void HitMobs(SpellInfo const* spellInfo)
    {
        Spell spell(Caster, spellInfo, TRIGGERED_NONE);
        for (TestCreature* mob : Mobs)
        {
            TargetInfo target{};
            target.targetGUID = mob->GetGUID();
            target.missCondition = SPELL_MISS_NONE;
            spell.GetUniqueTargetInfo()->push_back(target);
        }
        spell.HandleThreatSpells();
    }

    void EnergizeCaster(uint32 power, uint32 amount)
    {
        sSpellMgr->SetSpellInfoForTest(SPELL_JUDGEMENTS_OF_THE_WISE, SpellInfoBuilder()
            .WithId(SPELL_JUDGEMENTS_OF_THE_WISE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_ENERGIZE)
            .Build());
        Caster->SetMaxPower(POWER_MANA, 6289);
        Caster->SetPower(POWER_MANA, power);
        Caster->EnergizeBySpell(Caster, SPELL_JUDGEMENTS_OF_THE_WISE, amount, POWER_MANA);
        ASSERT_EQ(Caster->GetPower(POWER_MANA), 6289u);
    }

    SpellDurationEntry PermanentDuration{};
    std::vector<TestCreature*> Mobs;
    TestPlayer* Caster = nullptr;
};
} // namespace

TEST_F(SpellThreatTest, FlatThreatOfHarmfulSpellUsesTheStanceModifier)
{
    std::unique_ptr<SpellInfo> stance = SpellInfoBuilder()
        .WithId(SPELL_BATTLE_STANCE_PASSIVE)
        .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_THREAT)
        .WithEffectBasePoints(EFFECT_0, -20)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_ALL)
        .BuildUnique();
    stance->DurationEntry = &PermanentDuration;
    ASSERT_NE(Caster->AddAura(stance.get(), 0x1, Caster), nullptr);
    EngageMobs(1);

    HitMobs(CreateHarmfulSpell(28));

    // The client gets this as 2240
    EXPECT_FLOAT_EQ(Mobs.front()->TestGetThreatMgr().GetThreat(Caster), 28 * 0.8f);
    Caster->RemoveAllAuras();
}

TEST_F(SpellThreatTest, FlatThreatOfHarmfulSpellUsesTheThreatSpellModifier)
{
    auto* mod = new SpellModifier();
    mod->op = SPELLMOD_THREAT;
    mod->type = SPELLMOD_PCT;
    mod->value = -30;
    mod->mask = flag96(0x40);
    mod->spellId = SPELL_HEROIC_STRIKE;
    SpellInfo const* spellInfo = CreateHarmfulSpell(28);
    Caster->AddSpellMod(mod, true);
    EngageMobs(1);

    HitMobs(spellInfo);
    Caster->AddSpellMod(mod, false);

    EXPECT_FLOAT_EQ(Mobs.front()->TestGetThreatMgr().GetThreat(Caster), 28 * 0.7f);
}

TEST_F(SpellThreatTest, EnergizeAtNearlyFullPowerCausesThreatForTheGainOnly)
{
    EngageMobs(8);

    EnergizeCaster(6070, 1098);

    // 219 of the 1098 mana were missing
    for (TestCreature* mob : Mobs)
        EXPECT_FLOAT_EQ(mob->TestGetThreatMgr().GetThreat(Caster), 219 * 0.5f / 8);
}

TEST_F(SpellThreatTest, EnergizeAtFullPowerCausesNoThreat)
{
    EngageMobs(1);

    EnergizeCaster(6289, 1098);

    EXPECT_FLOAT_EQ(Mobs.front()->TestGetThreatMgr().GetThreat(Caster), 0.0f);
}
