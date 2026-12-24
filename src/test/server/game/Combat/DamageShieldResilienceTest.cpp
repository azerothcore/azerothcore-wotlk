/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "IntegrationTestFixture.h"
#include "ObjectAccessor.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"

namespace
{
class DamageShieldResilienceTest : public IntegrationTestFixture
{
protected:
    static constexpr uint32 InitialHealth = 10000;
    static constexpr uint32 ShieldDamage = 100;

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Attacker = CreateFighter(1, "Attacker", TEST_FACTION_HOSTILE_TO_MONSTERS);
        ShieldOwner = CreateFighter(2, "ShieldOwner", TEST_FACTION_HOSTILE_TO_ALL);

        AttackerPet = CreateTestCreature(11, 12346, TEST_FACTION_HOSTILE_TO_MONSTERS);
        AttackerPet->SetIsCombatDisallowed(false);
        AttackerPet->SetOwnerGUID(Attacker->GetGUID());

        ShieldCreature = CreateTestCreature(12, 12347, TEST_FACTION_HOSTILE_TO_ALL);
        ShieldCreature->SetIsCombatDisallowed(false);

        // No rating tables in the tests: 1 rating is 1% resilience. 10% resilience lowers player damage by 20%.
        Attacker->SetUInt32Value(static_cast<uint16>(PLAYER_FIELD_COMBAT_RATING_1) + CR_CRIT_TAKEN_SPELL, 10);

        Duration.Duration[0] = -1;
        Duration.Duration[1] = -1;
        Duration.Duration[2] = -1;
        ShieldSpell = SpellInfoBuilder()
            .WithId(900001)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NATURE)
            .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DAMAGE_SHIELD)
            .WithEffectBasePoints(0, ShieldDamage)
            .BuildUnique();
        ShieldSpell->DurationEntry = &Duration;
        ShieldSpell->AttributesEx3 |= SPELL_ATTR3_ALWAYS_HIT;
    }

    void TearDown() override
    {
        ShieldOwner->RemoveAllAuras();
        ShieldCreature->RemoveAllAuras();

        for (TestPlayer* player : { Attacker, ShieldOwner })
        {
            player->GetCombatManager().EndAllCombat();
            ObjectAccessor::RemoveObject<Player>(player);
        }

        for (TestCreature* creature : { AttackerPet, ShieldCreature })
            creature->CleanupCombatState();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateFighter(ObjectGuid::LowType guidLow, std::string const& name, uint32 faction)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(faction);
        player->SetLevel(80);
        player->SetMaxHealth(InitialHealth);
        player->SetHealth(InitialHealth);
        player->SetIsCombatDisallowed(false);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    // Puts the shield on the owner and returns what one hit of it costs the attacker.
    uint32 ShieldHit(Unit* owner, Unit* attacker)
    {
        owner->AddAura(ShieldSpell.get(), 0x1, owner);
        uint32 const health = attacker->GetHealth();
        attacker->DealDamageShieldDamage(owner);
        return health - attacker->GetHealth();
    }

    TestPlayer* Attacker = nullptr;
    TestPlayer* ShieldOwner = nullptr;
    TestCreature* AttackerPet = nullptr;
    TestCreature* ShieldCreature = nullptr;
    std::unique_ptr<SpellInfo> ShieldSpell;
    SpellDurationEntry Duration{};
};
}

// cppcheck-suppress syntaxError
TEST_F(DamageShieldResilienceTest, LowersPlayerShieldDamageOnly)
{
    ASSERT_FLOAT_EQ(Attacker->GetRatingBonusValue(CR_CRIT_TAKEN_SPELL), 10.0f);

    EXPECT_EQ(ShieldHit(ShieldCreature, Attacker), ShieldDamage);
    EXPECT_EQ(ShieldHit(ShieldOwner, Attacker), 80u);
}

TEST_F(DamageShieldResilienceTest, LowersPlayerShieldDamageToPets)
{
    ASSERT_FLOAT_EQ(Attacker->GetRatingBonusValue(CR_CRIT_TAKEN_SPELL), 10.0f);

    EXPECT_EQ(ShieldHit(ShieldOwner, AttackerPet), 80u);
}
