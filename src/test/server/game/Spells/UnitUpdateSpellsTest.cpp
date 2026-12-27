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

// Game headers first: IntegrationTestFixture.h has using namespace testing
#include "Define.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "gtest/gtest.h"
#include <array>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 BASE_TEST_SPELL_ID = 90800;

class SpellUpdateTestCreature : public TestCreature
{
public:
    void RunUpdateSpells(uint32 diff) { _UpdateSpells(diff); }
};

class UnitUpdateSpellsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        TestUnit = std::make_unique<SpellUpdateTestCreature>();
        TestUnit->SetupForCombatTest(GetTestMap(), 90801, 90801);
        TestUnit->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
    }

    void TearDown() override
    {
        if (TestUnit)
        {
            TestUnit->RemoveAllAuras();
            TestUnit->RunUpdateSpells(50);
            if (TestUnit->IsInWorld())
                TestUnit->RemoveFromWorld();

            TestUnit.reset();
        }

        _ownedSpells.clear();
        IntegrationTestFixture::TearDown();
    }

    SpellInfo const* BuildTimedAura(uint32 id, bool passive = false)
    {
        SpellInfoBuilder builder;
        builder.WithId(id)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY);
        if (passive)
            builder.WithAttributes(SPELL_ATTR0_PASSIVE);

        _ownedSpells.push_back(builder.BuildUnique());
        return _ownedSpells.back().get();
    }

    Aura* ApplyTimed(SpellInfo const* info, int32 durationMs)
    {
        Aura* aura = TestUnit->AddAura(info, 1, TestUnit.get());
        if (aura)
        {
            aura->SetMaxDuration(durationMs);
            aura->SetDuration(durationMs);
        }

        return aura;
    }

    std::unique_ptr<SpellUpdateTestCreature> TestUnit;

private:
    std::vector<std::unique_ptr<SpellInfo>> _ownedSpells;
};
}

// cppcheck-suppress syntaxError
TEST_F(UnitUpdateSpellsTest, IdleUnitEarlyOutDoesNotAllocateVisibleAuras)
{
    EXPECT_TRUE(TestUnit->GetVisibleAuras()->empty());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->IsAllocated());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());

    TestUnit->RunUpdateSpells(50);
    TestUnit->RunUpdateSpells(50);

    EXPECT_TRUE(TestUnit->GetVisibleAuras()->empty());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->IsAllocated());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());
}

TEST_F(UnitUpdateSpellsTest, VisibleAuraDirtyMaskFlushesAndResetsOnUpdate)
{
    SpellInfo const* info = BuildTimedAura(BASE_TEST_SPELL_ID + 1);
    Aura* aura = ApplyTimed(info, 5000);
    ASSERT_NE(aura, nullptr);

    AuraApplication* app = aura->GetApplicationOfTarget(TestUnit->GetGUID());
    ASSERT_NE(app, nullptr);
    ASSERT_LT(app->GetSlot(), MAX_AURAS);

    // Newly applied visible aura starts dirty and pending client update
    EXPECT_EQ(TestUnit->GetVisibleAura(app->GetSlot()), app);
    EXPECT_TRUE(app->IsNeedClientUpdate());
    EXPECT_TRUE(TestUnit->GetVisibleAuras()->HasDirty());
    EXPECT_TRUE(TestUnit->GetVisibleAuras()->IsDirty(app->GetSlot()));

    // First _UpdateSpells flushes ClientUpdate() and clears dirty bit
    TestUnit->RunUpdateSpells(50);
    EXPECT_FALSE(app->IsNeedClientUpdate());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->IsDirty(app->GetSlot()));

    // Triggering SetNeedClientUpdateForTargets re-dirties the visible slot
    aura->SetNeedClientUpdateForTargets();
    EXPECT_TRUE(app->IsNeedClientUpdate());
    EXPECT_TRUE(TestUnit->GetVisibleAuras()->HasDirty());
    EXPECT_TRUE(TestUnit->GetVisibleAuras()->IsDirty(app->GetSlot()));

    // Direct ClientUpdate() clears the dirty bit even before _UpdateSpells runs
    app->ClientUpdate();
    EXPECT_FALSE(app->IsNeedClientUpdate());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());

    // Re-dirty and let _UpdateSpells flush again, then expire cleanly
    app->SetNeedClientUpdate();
    EXPECT_TRUE(TestUnit->GetVisibleAuras()->HasDirty());
    TestUnit->RunUpdateSpells(5000);

    EXPECT_FALSE(TestUnit->HasAura(BASE_TEST_SPELL_ID + 1));
    EXPECT_TRUE(TestUnit->GetVisibleAuras()->empty());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());
    EXPECT_TRUE(TestUnit->GetOwnedAuras().empty());
}

TEST_F(UnitUpdateSpellsTest, HiddenPassiveAuraUpdatesAndExpiresWithoutVisibleDirtyBit)
{
    SpellInfo const* info = BuildTimedAura(BASE_TEST_SPELL_ID + 2, true);
    Aura* aura = ApplyTimed(info, 1000);
    ASSERT_NE(aura, nullptr);

    AuraApplication* app = aura->GetApplicationOfTarget(TestUnit->GetGUID());
    ASSERT_NE(app, nullptr);
    EXPECT_EQ(app->GetSlot(), MAX_AURAS);
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->IsAllocated());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());

    // Marking a hidden aura dirty must not set visible dirty mask
    app->SetNeedClientUpdate();
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());

    // Single-aura fast path still updates and expires the passive aura
    TestUnit->RunUpdateSpells(600);
    EXPECT_TRUE(TestUnit->HasAura(BASE_TEST_SPELL_ID + 2));
    EXPECT_EQ(aura->GetDuration(), 400);

    TestUnit->RunUpdateSpells(500);
    EXPECT_FALSE(TestUnit->HasAura(BASE_TEST_SPELL_ID + 2));
    EXPECT_TRUE(TestUnit->GetOwnedAuras().empty());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->IsAllocated());
}

TEST_F(UnitUpdateSpellsTest, SnapshotPathsSingleStackAndHeapFallbackAllUpdateAndExpire)
{
    // 1) Stack snapshot path (5 owned auras: 2..32 branch)
    for (uint32 i = 0; i < 5u; ++i)
        ASSERT_NE(ApplyTimed(BuildTimedAura(BASE_TEST_SPELL_ID + 10u + i), 1000), nullptr);

    EXPECT_EQ(TestUnit->GetOwnedAuras().size(), 5u);
    EXPECT_EQ(TestUnit->GetVisibleAuras()->size(), 5u);
    EXPECT_TRUE(TestUnit->GetVisibleAuras()->HasDirty());

    TestUnit->RunUpdateSpells(400);
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());
    EXPECT_EQ(TestUnit->GetOwnedAuras().size(), 5u);

    TestUnit->RunUpdateSpells(700);
    EXPECT_TRUE(TestUnit->GetOwnedAuras().empty());
    EXPECT_TRUE(TestUnit->GetVisibleAuras()->empty());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());

    // 2) Exact stack-buffer boundary: 32 owned auras (stack path) then 33 owned auras (heap fallback)
    constexpr std::array<uint32, 2> boundaryCounts = { 32u, 33u };
    for (uint32 const boundaryCount : boundaryCounts)
    {
        for (uint32 i = 0; i < boundaryCount; ++i)
            ASSERT_NE(ApplyTimed(BuildTimedAura(BASE_TEST_SPELL_ID + boundaryCount * 100u + i), 1000), nullptr);

        EXPECT_EQ(TestUnit->GetOwnedAuras().size(), boundaryCount);
        EXPECT_EQ(TestUnit->GetVisibleAuras()->size(), boundaryCount);
        EXPECT_TRUE(TestUnit->GetVisibleAuras()->HasDirty());
        EXPECT_NE(TestUnit->GetVisibleAura(0), nullptr);

        TestUnit->RunUpdateSpells(500);
        EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());
        EXPECT_EQ(TestUnit->GetOwnedAuras().size(), boundaryCount);

        TestUnit->RunUpdateSpells(600);
        EXPECT_TRUE(TestUnit->GetOwnedAuras().empty());
        EXPECT_TRUE(TestUnit->GetVisibleAuras()->empty());
        EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());
    }

    // 3) Active -> Idle -> Active transition + larger heap snapshot fallback (> 32 owned auras: 40 auras)
    for (uint32 i = 0; i < 40u; ++i)
        ASSERT_NE(ApplyTimed(BuildTimedAura(BASE_TEST_SPELL_ID + 100u + i), 1000), nullptr);

    EXPECT_EQ(TestUnit->GetOwnedAuras().size(), 40u);
    EXPECT_EQ(TestUnit->GetVisibleAuras()->size(), 40u);
    EXPECT_TRUE(TestUnit->GetVisibleAuras()->HasDirty());

    // Verify slot 0 was reused cleanly after returning to idle
    EXPECT_NE(TestUnit->GetVisibleAura(0), nullptr);

    TestUnit->RunUpdateSpells(500);
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());
    EXPECT_EQ(TestUnit->GetOwnedAuras().size(), 40u);

    TestUnit->RunUpdateSpells(600);
    EXPECT_TRUE(TestUnit->GetOwnedAuras().empty());
    EXPECT_TRUE(TestUnit->GetVisibleAuras()->empty());
    EXPECT_FALSE(TestUnit->GetVisibleAuras()->HasDirty());
}
