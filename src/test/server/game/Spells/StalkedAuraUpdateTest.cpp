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

#include "ByteBuffer.h"
#include "Define.h"
#include "gtest/gtest.h"
#include "IntegrationTestFixture.h"
#include "Object.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "Unit.h"
#include "UpdateData.h"
#include "UpdateFields.h"
#include "UpdateMask.h"
#include <memory>
#include <optional>
#include <vector>

namespace
{
    constexpr uint32 HUNTERS_MARK_SPELL_ID = 53338;
    constexpr uint32 MIND_VISION_SPELL_ID  = 2096;

    class TrackedTestCreature : public TestCreature
    {
    public:
        bool HasChangeBit(uint32 index) const { return _changesMask.GetBit(index); }
        bool IsQueuedForObjectUpdate() const { return m_objectUpdated; }

        void FlushPendingUpdates()
        {
            ClearUpdateMask(true);
            SetUInt32Value(UNIT_FIELD_HEALTH, GetHealth());
        }

        std::optional<uint32> BuildDynamicFlagsFor(Player* viewer)
        {
            ByteBuffer buf;
            BuildValuesUpdate(UPDATETYPE_VALUES, &buf, viewer);

            uint8 const blockCount = buf.read<uint8>();
            std::vector<uint32> mask(blockCount);
            for (uint8 i = 0; i < blockCount; ++i)
                mask[i] = buf.read<uint32>();

            for (uint32 i = 0; i < static_cast<uint32>(blockCount) * 32; ++i)
            {
                if (!((mask[i / 32] >> (i % 32)) & 1u))
                    continue;

                uint32 const value = buf.read<uint32>();
                if (i == UNIT_DYNAMIC_FLAGS)
                    return value;
            }

            return std::nullopt;
        }
    };

    class StalkedAuraUpdateTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            HuntersMark = SpellInfoBuilder()
                .WithId(HUNTERS_MARK_SPELL_ID)
                .WithSpellFamilyName(SPELLFAMILY_HUNTER)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STALKED)
                .BuildUnique();
            HuntersMark->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;

            MindVision = SpellInfoBuilder()
                .WithId(MIND_VISION_SPELL_ID)
                .WithSpellFamilyName(SPELLFAMILY_PRIEST)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STALKED)
                .BuildUnique();
            MindVision->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;

            FirstCaster = CreateTestPlayer(9701, "Hunter");
            SecondCaster = CreateTestPlayer(9702, "Priest");
            Bystander = CreateTestPlayer(9703, "Bystander");

            Target = std::make_unique<TrackedTestCreature>();
            Target->SetupForCombatTest(GetTestMap(), 9710, 31144);
            Target->FlushPendingUpdates();
        }

        void TearDown() override
        {
            if (Target)
            {
                Target->RemoveAllAuras();
                Target->FlushPendingUpdates();
                Target->CleanupCombatState();
                Target.reset();
            }

            IntegrationTestFixture::TearDown();
        }

        std::unique_ptr<SpellInfo> HuntersMark;
        std::unique_ptr<SpellInfo> MindVision;
        TestPlayer* FirstCaster = nullptr;
        TestPlayer* SecondCaster = nullptr;
        TestPlayer* Bystander = nullptr;
        std::unique_ptr<TrackedTestCreature> Target;
    };
}

// cppcheck-suppress syntaxError
TEST_F(StalkedAuraUpdateTest, SecondTrackerMarksDynamicFlagsForUpdate)
{
    ASSERT_NE(FirstCaster->AddAura(HuntersMark.get(), 1, Target.get()), nullptr);
    ASSERT_TRUE(Target->HasDynamicFlag(UNIT_DYNFLAG_TRACK_UNIT));
    ASSERT_TRUE(Target->HasChangeBit(UNIT_DYNAMIC_FLAGS));
    ASSERT_TRUE(Target->IsQueuedForObjectUpdate());

    std::optional<uint32> const firstBefore = Target->BuildDynamicFlagsFor(FirstCaster);
    std::optional<uint32> const secondBefore = Target->BuildDynamicFlagsFor(SecondCaster);
    ASSERT_TRUE(firstBefore.has_value());
    ASSERT_TRUE(secondBefore.has_value());
    EXPECT_NE(*firstBefore & UNIT_DYNFLAG_TRACK_UNIT, 0u);
    EXPECT_EQ(*secondBefore & UNIT_DYNFLAG_TRACK_UNIT, 0u);

    Target->FlushPendingUpdates();
    ASSERT_FALSE(Target->HasChangeBit(UNIT_DYNAMIC_FLAGS));
    ASSERT_FALSE(Target->IsQueuedForObjectUpdate());

    ASSERT_NE(SecondCaster->AddAura(MindVision.get(), 1, Target.get()), nullptr);
    EXPECT_TRUE(Target->HasDynamicFlag(UNIT_DYNFLAG_TRACK_UNIT));
    EXPECT_TRUE(Target->HasChangeBit(UNIT_DYNAMIC_FLAGS));
    EXPECT_TRUE(Target->IsQueuedForObjectUpdate());

    std::optional<uint32> const firstAfter = Target->BuildDynamicFlagsFor(FirstCaster);
    std::optional<uint32> const secondAfter = Target->BuildDynamicFlagsFor(SecondCaster);
    std::optional<uint32> const bystanderAfter = Target->BuildDynamicFlagsFor(Bystander);
    ASSERT_TRUE(firstAfter.has_value());
    ASSERT_TRUE(secondAfter.has_value());
    ASSERT_TRUE(bystanderAfter.has_value());
    EXPECT_NE(*firstAfter & UNIT_DYNFLAG_TRACK_UNIT, 0u);
    EXPECT_NE(*secondAfter & UNIT_DYNFLAG_TRACK_UNIT, 0u);
    EXPECT_EQ(*bystanderAfter & UNIT_DYNFLAG_TRACK_UNIT, 0u);
}

TEST_F(StalkedAuraUpdateTest, RemovingOneOfTwoTrackersMarksDynamicFlagsAndClearsRemovedCaster)
{
    ASSERT_NE(FirstCaster->AddAura(HuntersMark.get(), 1, Target.get()), nullptr);
    ASSERT_NE(SecondCaster->AddAura(MindVision.get(), 1, Target.get()), nullptr);
    Target->FlushPendingUpdates();

    Target->RemoveAurasDueToSpell(HUNTERS_MARK_SPELL_ID, FirstCaster->GetGUID());
    EXPECT_TRUE(Target->HasDynamicFlag(UNIT_DYNFLAG_TRACK_UNIT));
    EXPECT_TRUE(Target->HasChangeBit(UNIT_DYNAMIC_FLAGS));
    EXPECT_TRUE(Target->IsQueuedForObjectUpdate());

    std::optional<uint32> const firstAfterRemove = Target->BuildDynamicFlagsFor(FirstCaster);
    std::optional<uint32> const secondAfterRemove = Target->BuildDynamicFlagsFor(SecondCaster);
    ASSERT_TRUE(firstAfterRemove.has_value());
    ASSERT_TRUE(secondAfterRemove.has_value());
    EXPECT_EQ(*firstAfterRemove & UNIT_DYNFLAG_TRACK_UNIT, 0u);
    EXPECT_NE(*secondAfterRemove & UNIT_DYNFLAG_TRACK_UNIT, 0u);

    Target->FlushPendingUpdates();
    Target->RemoveAurasDueToSpell(MIND_VISION_SPELL_ID, SecondCaster->GetGUID());
    EXPECT_FALSE(Target->HasDynamicFlag(UNIT_DYNFLAG_TRACK_UNIT));
    EXPECT_TRUE(Target->HasChangeBit(UNIT_DYNAMIC_FLAGS));
    EXPECT_TRUE(Target->IsQueuedForObjectUpdate());

    std::optional<uint32> const secondAfterFinal = Target->BuildDynamicFlagsFor(SecondCaster);
    ASSERT_TRUE(secondAfterFinal.has_value());
    EXPECT_EQ(*secondAfterFinal & UNIT_DYNFLAG_TRACK_UNIT, 0u);
}

TEST_F(StalkedAuraUpdateTest, RemovingOneOfTwoTrackingEffectsFromSameCasterKeepsTrackFlag)
{
    ASSERT_NE(FirstCaster->AddAura(HuntersMark.get(), 1, Target.get()), nullptr);
    ASSERT_NE(FirstCaster->AddAura(MindVision.get(), 1, Target.get()), nullptr);
    Target->FlushPendingUpdates();

    Target->RemoveAurasDueToSpell(HUNTERS_MARK_SPELL_ID, FirstCaster->GetGUID());
    EXPECT_TRUE(Target->HasDynamicFlag(UNIT_DYNFLAG_TRACK_UNIT));
    EXPECT_TRUE(Target->HasChangeBit(UNIT_DYNAMIC_FLAGS));
    EXPECT_TRUE(Target->IsQueuedForObjectUpdate());

    std::optional<uint32> const casterAfterFirst = Target->BuildDynamicFlagsFor(FirstCaster);
    std::optional<uint32> const bystanderAfterFirst = Target->BuildDynamicFlagsFor(Bystander);
    ASSERT_TRUE(casterAfterFirst.has_value());
    ASSERT_TRUE(bystanderAfterFirst.has_value());
    EXPECT_NE(*casterAfterFirst & UNIT_DYNFLAG_TRACK_UNIT, 0u);
    EXPECT_EQ(*bystanderAfterFirst & UNIT_DYNFLAG_TRACK_UNIT, 0u);

    Target->FlushPendingUpdates();
    Target->RemoveAurasDueToSpell(MIND_VISION_SPELL_ID, FirstCaster->GetGUID());
    EXPECT_FALSE(Target->HasDynamicFlag(UNIT_DYNFLAG_TRACK_UNIT));
    EXPECT_TRUE(Target->HasChangeBit(UNIT_DYNAMIC_FLAGS));
    EXPECT_TRUE(Target->IsQueuedForObjectUpdate());

    std::optional<uint32> const casterAfterSecond = Target->BuildDynamicFlagsFor(FirstCaster);
    ASSERT_TRUE(casterAfterSecond.has_value());
    EXPECT_EQ(*casterAfterSecond & UNIT_DYNFLAG_TRACK_UNIT, 0u);
}
