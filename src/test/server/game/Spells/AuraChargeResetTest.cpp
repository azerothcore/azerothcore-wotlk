/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "IntegrationTestFixture.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"

#ifndef TEST_F
#define TEST_F(fixture, name) void fixture##_##name()
#endif

// Charges and stacks used by a spell in the current batch drop on the batch boundary (spell_proc attribute 0x200).
// A refresh before that boundary (Fingers of Frost proccing again) must not lose a charge to the older use.
class AuraChargeResetTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _chargeInfo = SpellInfoBuilder()
            .WithId(900101)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .WithProcCharges(2)
            .BuildUnique();

        _stackInfo = SpellInfoBuilder()
            .WithId(900102)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .BuildUnique();
        _stackInfo->StackAmount = 3;
    }

    // a use whose drop waits for the batch boundary
    static void UseCharge(Aura* aura)
    {
        ++aura->_pendingChargeDrops;
        aura->_pendingDropTime = 1;
    }

    static void UseStack(Aura* aura)
    {
        ++aura->_pendingStackDrops;
        aura->_pendingDropTime = 1;
    }

    // the batch boundary
    static void ReachBoundary(Aura* aura) { aura->DropPendingCharges(); }

    Aura* CreateAura(SpellInfo const* spellInfo)
    {
        TestPlayer* player = CreateTestPlayer();
        return Aura::TryCreate(spellInfo, 1, player, player);
    }

    std::unique_ptr<SpellInfo> _chargeInfo;
    std::unique_ptr<SpellInfo> _stackInfo;
};

TEST_F(AuraChargeResetTest, AUseDropsItsChargeOnTheBoundary)
{
    Aura* aura = CreateAura(_chargeInfo.get());
    ASSERT_NE(aura, nullptr);
    ASSERT_EQ(aura->GetCharges(), 2);

    UseCharge(aura);
    EXPECT_EQ(aura->GetCharges(), 2); // still there for a spell in the same batch
    ReachBoundary(aura);
    EXPECT_EQ(aura->GetCharges(), 1);

    aura->Remove();
}

TEST_F(AuraChargeResetTest, AResetAfterAUseKeepsFullCharges)
{
    Aura* aura = CreateAura(_chargeInfo.get());
    ASSERT_NE(aura, nullptr);

    UseCharge(aura);
    aura->ResetCharges(2); // Fingers of Frost procs again in the same batch
    ReachBoundary(aura);
    EXPECT_EQ(aura->GetCharges(), 2);

    aura->Remove();
}

TEST_F(AuraChargeResetTest, AReapplicationAfterAUseKeepsFullCharges)
{
    Aura* aura = CreateAura(_chargeInfo.get());
    ASSERT_NE(aura, nullptr);

    UseCharge(aura);
    EXPECT_FALSE(aura->ModStackAmount(1)); // the same aura applied again refreshes it
    ReachBoundary(aura);
    EXPECT_EQ(aura->GetCharges(), 2);

    aura->Remove();
}

TEST_F(AuraChargeResetTest, AReapplicationAfterAStackUseCountsTheUseFirst)
{
    Aura* aura = CreateAura(_stackInfo.get());
    ASSERT_NE(aura, nullptr);
    aura->ModStackAmount(1);
    ASSERT_EQ(aura->GetStackAmount(), 2);

    UseStack(aura);
    aura->ModStackAmount(1); // as without batching: 2 - 1 + 1
    EXPECT_EQ(aura->GetStackAmount(), 2);
    ReachBoundary(aura);
    EXPECT_EQ(aura->GetStackAmount(), 2);

    aura->Remove();
}
