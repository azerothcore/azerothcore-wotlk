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

#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "IntegrationTestFixture.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include <array>
#include <cstdlib>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr uint32 SPELL_TEST_HASTE_RATING = 99721;
constexpr uint32 HASTE_RATING_MASK = (1u << CR_HASTE_MELEE) | (1u << CR_HASTE_RANGED) | (1u << CR_HASTE_SPELL);
constexpr std::array<CombatRating, 3> HASTE_RATINGS = { CR_HASTE_MELEE, CR_HASTE_RANGED, CR_HASTE_SPELL };

float ExpectedSpeedScale(float ratingPct)
{
    return 100.0f / (100.0f + ratingPct);
}

// Needs gtCombatRatings.dbc and gtOCTClassCombatRatingScalar.dbc from the client data (AC_DATA_DIR, set in CI)
class PlayerLevelUpHasteTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            GTEST_SKIP() << "AC_DATA_DIR is not set";

        std::string const dbcDir = std::string(dataDir) + "/dbc/";
        if (!_combatRatings.Load((dbcDir + "gtCombatRatings.dbc").c_str())
            || !_classScalars.Load((dbcDir + "gtOCTClassCombatRatingScalar.dbc").c_str()))
            GTEST_SKIP() << "no client data in " << dbcDir;

        for (CombatRating cr : HASTE_RATINGS)
        {
            for (uint32 level = 1; level <= 80; ++level)
            {
                uint32 const id = static_cast<uint32>(cr) * GT_MAX_LEVEL + level - 1;
                GtCombatRatingsEntry const* entry = _combatRatings.AssertEntry(id);
                sGtCombatRatingsStore.SetEntry(id, new GtCombatRatingsEntry(*entry));
                _loadedRatingIds.push_back(id);
            }
        }

        for (uint8 cls : { uint8(CLASS_PALADIN), uint8(CLASS_PRIEST) })
        {
            for (CombatRating cr : HASTE_RATINGS)
            {
                uint32 const id = (cls - 1) * GT_MAX_RATING + static_cast<uint32>(cr) + 1;
                GtOCTClassCombatRatingScalarEntry const* entry = _classScalars.AssertEntry(id);
                sGtOCTClassCombatRatingScalarStore.SetEntry(id, new GtOCTClassCombatRatingScalarEntry(*entry));
                _loadedScalarIds.push_back(id);
            }
        }

        // GiveLevel skips ObjectMgr player class level info for MAX_CLASSES when DB stats are unloaded;
        // mirror Priest's loaded DBC scalar into that slot so GiveLevel can be exercised end-to-end.
        for (CombatRating cr : HASTE_RATINGS)
        {
            uint32 const priestId = (CLASS_PRIEST - 1) * GT_MAX_RATING + static_cast<uint32>(cr) + 1;
            uint32 const testClassId = (MAX_CLASSES - 1) * GT_MAX_RATING + static_cast<uint32>(cr) + 1;
            GtOCTClassCombatRatingScalarEntry const* entry = _classScalars.AssertEntry(priestId);
            sGtOCTClassCombatRatingScalarStore.SetEntry(testClassId, new GtOCTClassCombatRatingScalarEntry(*entry));
            _loadedScalarIds.push_back(testClassId);
        }
    }

    void TearDown() override
    {
        for (TestPlayer* player : _hastePlayers)
            player->RemoveAllAuras();
        _hastePlayers.clear();
        _hasteSpell.reset();

        for (uint32 id : _loadedRatingIds)
            sGtCombatRatingsStore.SetEntry(id, nullptr);
        _loadedRatingIds.clear();

        for (uint32 id : _loadedScalarIds)
            sGtOCTClassCombatRatingScalarStore.SetEntry(id, nullptr);
        _loadedScalarIds.clear();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateHastePlayer(uint8 cls, uint8 level, uint32 mhTime = 2000, uint32 ohTime = 2000,
        uint32 rangedTime = 2000)
    {
        TestPlayer* player = CreateTestPlayer(static_cast<ObjectGuid::LowType>(9850 + _hastePlayers.size()),
            "HasteTester");
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, cls);
        player->SetLevel(level);
        player->SetFloatValue(UNIT_MOD_CAST_SPEED, 1.0f);
        player->SetAttackTime(BASE_ATTACK, mhTime);
        player->SetAttackTime(OFF_ATTACK, ohTime);
        player->SetAttackTime(RANGED_ATTACK, rangedTime);
        player->SetCanModifyStats(true);
        _hastePlayers.push_back(player);
        return player;
    }

    SpellInfo const* BuildHasteRatingAuraSpell(int32 rating)
    {
        _hasteSpell = SpellInfoBuilder()
            .WithId(SPELL_TEST_HASTE_RATING)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RATING)
            .WithEffectBasePoints(0, rating)
            .WithEffectMiscValue(0, static_cast<int32>(HASTE_RATING_MASK))
            .BuildUnique();
        return _hasteSpell.get();
    }

private:
    DBCStorage<GtCombatRatingsEntry> _combatRatings{ GtCombatRatingsfmt };
    DBCStorage<GtOCTClassCombatRatingScalarEntry> _classScalars{ GtOCTClassCombatRatingScalarfmt };
    std::vector<uint32> _loadedRatingIds;
    std::vector<uint32> _loadedScalarIds;
    std::vector<TestPlayer*> _hastePlayers;
    std::unique_ptr<SpellInfo> _hasteSpell;
};
} // namespace

TEST_F(PlayerLevelUpHasteTest, LevelUpRefreshesHasteRatingsAndRemovesWithoutLeak)
{
    TestPlayer* player = CreateHastePlayer(CLASS_PRIEST, 79);
    SpellInfo const* hasteSpell = BuildHasteRatingAuraSpell(500);

    Aura* aura = player->AddAura(hasteSpell, MAX_EFFECT_MASK, player);
    ASSERT_NE(aura, nullptr);

    player->SetLevel(80);

    float const expectedMelee80 = 2000.0f * ExpectedSpeedScale(500.0f * player->GetRatingMultiplier(CR_HASTE_MELEE));
    float const expectedRanged80 = 2000.0f * ExpectedSpeedScale(500.0f * player->GetRatingMultiplier(CR_HASTE_RANGED));
    float const expectedCast80 = ExpectedSpeedScale(500.0f * player->GetRatingMultiplier(CR_HASTE_SPELL));

    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME), expectedMelee80, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + 1), expectedMelee80, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_RANGEDATTACKTIME), expectedRanged80, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_MOD_CAST_SPEED), expectedCast80, 1e-5f);

    player->RemoveAura(aura);

    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME), 2000.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + 1), 2000.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_RANGEDATTACKTIME), 2000.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_MOD_CAST_SPEED), 1.0f, 1e-5f);
}

TEST_F(PlayerLevelUpHasteTest, LevelDownRefreshesHasteRatingsWithClassScalarAndRemovesWithoutLeak)
{
    TestPlayer* player = CreateHastePlayer(CLASS_PALADIN, 80, 2600, 1800, 2000);
    SpellInfo const* hasteSpell = BuildHasteRatingAuraSpell(500);

    Aura* aura = player->AddAura(hasteSpell, MAX_EFFECT_MASK, player);
    ASSERT_NE(aura, nullptr);

    player->SetLevel(79);

    float const meleeScale79 = ExpectedSpeedScale(500.0f * player->GetRatingMultiplier(CR_HASTE_MELEE));
    float const rangedScale79 = ExpectedSpeedScale(500.0f * player->GetRatingMultiplier(CR_HASTE_RANGED));
    float const castScale79 = ExpectedSpeedScale(500.0f * player->GetRatingMultiplier(CR_HASTE_SPELL));

    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME), 2600.0f * meleeScale79, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + 1), 1800.0f * meleeScale79, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_RANGEDATTACKTIME), 2000.0f * rangedScale79, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_MOD_CAST_SPEED), castScale79, 1e-5f);

    player->RemoveAura(aura);

    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME), 2600.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + 1), 1800.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_RANGEDATTACKTIME), 2000.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_MOD_CAST_SPEED), 1.0f, 1e-5f);
}

TEST_F(PlayerLevelUpHasteTest, GiveLevelRefreshesActiveHasteAuraAndRemovesWithoutLeak)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(80));
    TestPlayer* player = CreateHastePlayer(MAX_CLASSES, 79);
    SpellInfo const* hasteSpell = BuildHasteRatingAuraSpell(500);

    Aura* aura = player->AddAura(hasteSpell, MAX_EFFECT_MASK, player);
    ASSERT_NE(aura, nullptr);

    player->GiveLevel(80);
    ASSERT_EQ(player->GetLevel(), 80);

    float const expectedMelee80 = 2000.0f * ExpectedSpeedScale(500.0f * player->GetRatingMultiplier(CR_HASTE_MELEE));
    float const expectedRanged80 = 2000.0f * ExpectedSpeedScale(500.0f * player->GetRatingMultiplier(CR_HASTE_RANGED));
    float const expectedCast80 = ExpectedSpeedScale(500.0f * player->GetRatingMultiplier(CR_HASTE_SPELL));

    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME), expectedMelee80, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + 1), expectedMelee80, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_RANGEDATTACKTIME), expectedRanged80, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_MOD_CAST_SPEED), expectedCast80, 1e-5f);

    player->RemoveAura(aura);

    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME), 2000.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + 1), 2000.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_RANGEDATTACKTIME), 2000.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_MOD_CAST_SPEED), 1.0f, 1e-5f);
}

TEST_F(PlayerLevelUpHasteTest, EightyLevelUpsAndRemoveRestoreBaseSpeed)
{
    TestPlayer* player = CreateHastePlayer(CLASS_PRIEST, 1);
    SpellInfo const* hasteSpell = BuildHasteRatingAuraSpell(40);

    Aura* aura = player->AddAura(hasteSpell, MAX_EFFECT_MASK, player);
    ASSERT_NE(aura, nullptr);

    for (uint8 level = 2; level <= 80; ++level)
        player->SetLevel(level);

    float const expectedMelee80 = 2000.0f * ExpectedSpeedScale(40.0f * player->GetRatingMultiplier(CR_HASTE_MELEE));
    float const expectedRanged80 = 2000.0f * ExpectedSpeedScale(40.0f * player->GetRatingMultiplier(CR_HASTE_RANGED));
    float const expectedCast80 = ExpectedSpeedScale(40.0f * player->GetRatingMultiplier(CR_HASTE_SPELL));

    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME), expectedMelee80, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + 1), expectedMelee80, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_RANGEDATTACKTIME), expectedRanged80, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_MOD_CAST_SPEED), expectedCast80, 1e-5f);

    player->RemoveAura(aura);

    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME), 2000.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + 1), 2000.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_RANGEDATTACKTIME), 2000.0f, 0.01f);
    EXPECT_NEAR(player->GetFloatValue(UNIT_MOD_CAST_SPEED), 1.0f, 1e-5f);
}
