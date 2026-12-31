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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCFileLoader.h"
#include "DBCfmt.h"
#include "DBCStores.h"
#include "ReputationMgr.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>

/*
 * Spell.dbc columns 219-220 name a faction and the lowest reputation rank the caster needs with it. The client
 * refuses the cast below that rank with SPELL_FAILED_REPUTATION, e.g. the Sholazar Basin companion summons need
 * Neutral with their tribe.
 */

namespace
{
    constexpr uint32 TEST_FACTION_ID = 99501;
    constexpr int32 TEST_REPUTATION_LIST_ID = 120;
    constexpr uint32 TEST_SPELL_ID = 99502;
    constexpr int32 HATED_STANDING = -42000;

    // Byte offset of a column in a record loaded with this format.
    std::size_t FormatOffset(char const* format, uint32 column)
    {
        std::size_t offset = 0;
        for (uint32 i = 0; i < column; ++i)
        {
            switch (format[i])
            {
                case FT_IND:
                case FT_INT:
                case FT_FLOAT:
                    offset += sizeof(uint32);
                    break;
                case FT_BYTE:
                    offset += sizeof(uint8);
                    break;
                case FT_STRING:
                    offset += sizeof(char*);
                    break;
                default:
                    break;
            }
        }

        return offset;
    }

    SpellEntry MakeSpellEntry()
    {
        SpellEntry entry{};
        entry.Id = TEST_SPELL_ID;
        entry.EquippedItemClass = -1;
        entry.SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
        entry.Effect[0] = SPELL_EFFECT_DUMMY;
        entry.EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        entry.MinFactionId = TEST_FACTION_ID;
        entry.MinReputation = REP_NEUTRAL;
        for (auto& name : entry.SpellName)
            name = "";
        for (auto& rank : entry.Rank)
            rank = "";
        return entry;
    }

    class SpellReputationRequirementTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            auto* faction = new FactionEntry{};
            faction->ID = TEST_FACTION_ID;
            faction->reputationListID = TEST_REPUTATION_LIST_ID;
            for (auto& name : faction->name)
                name = "";
            sFactionStore.SetEntry(TEST_FACTION_ID, faction);
            _faction = faction;

            _entry = MakeSpellEntry();
            _spell = std::make_unique<SpellInfo>(&_entry);

            _player = CreateTestPlayer(9502, "Repcaster");
            _player->SetLevel(80);
            _player->GetReputationMgr().LoadFromDB(nullptr); // no saved rows: every faction at its base standing
        }

        void TearDown() override
        {
            IntegrationTestFixture::TearDown();
            sFactionStore.SetEntry(TEST_FACTION_ID, nullptr);
        }

        SpellCastResult CheckCast(TriggerCastFlags triggerFlags = TRIGGERED_NONE)
        {
            Spell spell(_player, _spell.get(), triggerFlags);
            spell.InitExplicitTargets(SpellCastTargets());
            return spell.CheckCast(true);
        }

        void SetStanding(int32 standing)
        {
            ASSERT_TRUE(_player->GetReputationMgr().SetOneFactionReputation(_faction, float(standing), false));
        }

        SpellEntry _entry{};
        std::unique_ptr<SpellInfo> _spell;
        FactionEntry const* _faction = nullptr;
        TestPlayer* _player = nullptr;
    };
}

// The format loads columns 219-220 into the fields SpellInfo copies.
TEST(SpellReputationRequirementFormatTest, SpellEntryLoadsFactionColumns)
{
    EXPECT_EQ(FormatOffset(SpellEntryfmt, 219), offsetof(SpellEntry, MinFactionId));
    EXPECT_EQ(FormatOffset(SpellEntryfmt, 220), offsetof(SpellEntry, MinReputation));
    EXPECT_EQ(DBCFileLoader::GetFormatRecordSize(SpellEntryfmt), sizeof(SpellEntry));

    SpellEntry entry = MakeSpellEntry();
    SpellInfo info(&entry);
    EXPECT_EQ(info.MinFactionId, TEST_FACTION_ID);
    EXPECT_EQ(info.MinReputation, uint32(REP_NEUTRAL));
}

// Hated with the faction fails the cast; Neutral, the required rank, passes. Triggered casts skip the check.
// cppcheck-suppress syntaxError
TEST_F(SpellReputationRequirementTest, BelowRequiredRankFailsCast)
{
    SetStanding(HATED_STANDING);
    ASSERT_EQ(_player->GetReputationRank(TEST_FACTION_ID), REP_HATED);
    EXPECT_EQ(CheckCast(), SPELL_FAILED_REPUTATION);
    EXPECT_EQ(CheckCast(TRIGGERED_FULL_MASK), SPELL_CAST_OK);

    SetStanding(0);
    ASSERT_EQ(_player->GetReputationRank(TEST_FACTION_ID), REP_NEUTRAL);
    EXPECT_EQ(CheckCast(), SPELL_CAST_OK);
}
