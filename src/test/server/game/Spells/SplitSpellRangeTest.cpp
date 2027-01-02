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

#include "DBCStores.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <ostream>

#ifndef TEST_P
#define TEST_P(fixture, name) void fixture##_##name()
#endif

namespace
{

constexpr uint32 TEST_FACTION_NEUTRAL = 90101;

// Every 3.3.5a spell whose SpellRange.dbc entry has different hostile and friendly values.
struct SplitRangeSpell
{
    uint32 SpellId;
    char const* Name;
    uint32 RangeId;
    float HostileMin;
    float FriendlyMin;
    float HostileMax;
    float FriendlyMax;
};

std::ostream& operator<<(std::ostream& os, SplitRangeSpell const& spell)
{
    return os << spell.Name << " (" << spell.SpellId << ")";
}

constexpr SplitRangeSpell SplitRangeSpells[] =
{
    { 46487, "Copy of Holy Bolt",           159,  0.0f, 0.0f,  40.0f, 100.0f },
    { 47541, "Death Coil",                  160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 47633, "Death Coil (heal)",           160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 49892, "Death Coil",                  160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 49893, "Death Coil",                  160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 49894, "Death Coil",                  160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 49895, "Death Coil",                  160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 527,   "Dispel Magic",                160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 988,   "Dispel Magic",                160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 65546, "Dispel Magic",                160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 68624, "Dispel Magic",                160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 68625, "Dispel Magic",                160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 68626, "Dispel Magic",                160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 47540, "Penance",                     160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 53005, "Penance",                     160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 53006, "Penance",                     160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 53007, "Penance",                     160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 50675, "Runic Blast",                 160,  0.0f, 0.0f,  30.0f,  40.0f },
    { 20473, "Holy Shock",                  161,  0.0f, 0.0f,  20.0f,  40.0f },
    { 20929, "Holy Shock",                  161,  0.0f, 0.0f,  20.0f,  40.0f },
    { 20930, "Holy Shock",                  161,  0.0f, 0.0f,  20.0f,  40.0f },
    { 27174, "Holy Shock",                  161,  0.0f, 0.0f,  20.0f,  40.0f },
    { 33072, "Holy Shock",                  161,  0.0f, 0.0f,  20.0f,  40.0f },
    { 48824, "Holy Shock",                  161,  0.0f, 0.0f,  20.0f,  40.0f },
    { 48825, "Holy Shock",                  161,  0.0f, 0.0f,  20.0f,  40.0f },
    { 61115, "Belly Flop",                  162,  0.0f, 0.0f,  20.0f,  30.0f },
    { 57642, "Tell Cannon to Fire (A)",     162,  0.0f, 0.0f,  20.0f,  30.0f },
    { 57737, "Tell Cannon to Fire (H)",     162,  0.0f, 0.0f,  20.0f,  30.0f },
    { 60127, "Loaned Gryphon Reins",        162,  0.0f, 0.0f,  20.0f,  30.0f },
    { 60129, "Loaned Wind Rider Reins",     162,  0.0f, 0.0f,  20.0f,  30.0f },
    { 53345, "Arrow Assault",               167, 40.0f, 0.0f, 150.0f, 150.0f },
    { 53332, "Shoot",                       167, 40.0f, 0.0f, 150.0f, 150.0f },
};

class SplitSpellRangeTest : public IntegrationTestFixture, public testing::WithParamInterface<SplitRangeSpell>
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        if (!sFactionTemplateStore.LookupEntry(TEST_FACTION_NEUTRAL))
        {
            // No faction group masks: neither friendly nor hostile to players, like a neutral beast
            auto* neutral = new FactionTemplateEntry{};
            neutral->ID = TEST_FACTION_NEUTRAL;
            neutral->faction = TEST_FACTION_NEUTRAL;
            sFactionTemplateStore.SetEntry(TEST_FACTION_NEUTRAL, neutral);
        }

        SplitRangeSpell const& spell = GetParam();
        _range.ID = spell.RangeId;
        _range.RangeMin[0] = spell.HostileMin;
        _range.RangeMin[1] = spell.FriendlyMin;
        _range.RangeMax[0] = spell.HostileMax;
        _range.RangeMax[1] = spell.FriendlyMax;
        _spellInfo = SpellInfoBuilder().WithId(spell.SpellId).BuildUnique();
        _spellInfo->RangeEntry = &_range;

        _caster = CreatePlayer(1, "Caster");
        _ally = CreatePlayer(2, "Ally");
        _hostile = CreateTestCreature(100, 99001, TEST_FACTION_HOSTILE_TO_ALL);
        _neutral = CreateTestCreature(101, 99002, TEST_FACTION_NEUTRAL);
    }

    TestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        player->SetLevel(80);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        return player;
    }

    void ExpectRanges(Unit const* target, float expectedMin, float expectedMax) const
    {
        EXPECT_FLOAT_EQ(_caster->GetSpellMinRangeForTarget(target, _spellInfo.get()), expectedMin);
        EXPECT_FLOAT_EQ(_caster->GetSpellMaxRangeForTarget(target, _spellInfo.get()), expectedMax);
    }

    SpellRangeEntry _range{};
    std::unique_ptr<SpellInfo> _spellInfo;
    TestPlayer* _caster = nullptr;
    TestPlayer* _ally = nullptr;
    TestCreature* _hostile = nullptr;
    TestCreature* _neutral = nullptr;
};

TEST_P(SplitSpellRangeTest, HostileTargetUsesHostileRange)
{
    SplitRangeSpell const& spell = GetParam();
    ExpectRanges(_hostile, spell.HostileMin, spell.HostileMax);
}

// The client picks the friendly range only for targets it can assist, so a neutral
// attackable creature must get the hostile range or the cast checks disagree.
TEST_P(SplitSpellRangeTest, NeutralTargetUsesHostileRange)
{
    ASSERT_FALSE(_caster->IsHostileTo(_neutral));
    ASSERT_FALSE(_caster->IsValidAssistTarget(_neutral));

    SplitRangeSpell const& spell = GetParam();
    ExpectRanges(_neutral, spell.HostileMin, spell.HostileMax);
}

TEST_P(SplitSpellRangeTest, AssistableTargetUsesFriendlyRange)
{
    ASSERT_TRUE(_caster->IsValidAssistTarget(_ally));

    SplitRangeSpell const& spell = GetParam();
    ExpectRanges(_ally, spell.FriendlyMin, spell.FriendlyMax);
}

INSTANTIATE_TEST_SUITE_P(AllSplitRangeSpells, SplitSpellRangeTest, testing::ValuesIn(SplitRangeSpells),
    [](testing::TestParamInfo<SplitRangeSpell> const& info) { return "Spell" + std::to_string(info.param.SpellId); });

} // namespace
