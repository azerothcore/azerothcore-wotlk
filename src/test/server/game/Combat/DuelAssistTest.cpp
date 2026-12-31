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

#include "Define.h"
#include "GridNotifiers.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "TestPlayer.h"
#include "UnitDefines.h"
#include "IntegrationTestFixture.h"
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_MAX_HEALTH = 10000;
constexpr uint32 TEST_HEAL_SPELL_ID = 99611;
constexpr uint32 TEST_DISPEL_SPELL_ID = 99612;

class TestGroup : public Group
{
public:
    TestGroup() = default;

    ~TestGroup()
    {
        ClearMembers();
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

        player->SetGroup(this, subgroup);
        _linkedMembers.push_back(player);
    }

    void ClearMembers()
    {
        for (Player* player : _linkedMembers)
        {
            if (player->GetGroup() == this)
                player->SetGroup(nullptr);
        }

        _linkedMembers.clear();
        m_memberSlots.clear();
    }

private:
    std::vector<Player*> _linkedMembers;
};

class DuelAssistTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        HealSpell = SpellInfoBuilder()
            .WithId(TEST_HEAL_SPELL_ID)
            .WithEffect(0, SPELL_EFFECT_HEAL)
            .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ALLY)
            .BuildUnique();
        HealSpell->_InitializeExplicitTargetMask();

        DispelSpell = SpellInfoBuilder()
            .WithId(TEST_DISPEL_SPELL_ID)
            .WithEffect(0, SPELL_EFFECT_DISPEL)
            .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ANY)
            .WithEffectMiscValue(0, DISPEL_MAGIC)
            .BuildUnique();
        DispelSpell->_InitializeExplicitTargetMask();

        Healer = CreateFriendlyPlayer(1, "Healer");
        Duelist = CreateFriendlyPlayer(2, "Duelist");
        Opponent = CreateFriendlyPlayer(3, "Opponent");
    }

    void TearDown() override
    {
        for (TestPlayer* player : { Healer, Duelist, Opponent })
        {
            player->duel.reset();
            ObjectAccessor::RemoveObject<Player>(player);
        }

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateFriendlyPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        player->SetPhaseMask(1, false);
        player->SetLevel(80);
        player->SetMaxHealth(TEST_MAX_HEALTH);
        player->SetHealth(TEST_MAX_HEALTH);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    void SetDuel(DuelState state)
    {
        Duelist->duel = std::make_unique<DuelInfo>(Opponent, Duelist, false);
        Opponent->duel = std::make_unique<DuelInfo>(Duelist, Duelist, false);
        Duelist->duel->State = Opponent->duel->State = state;
    }

    std::unique_ptr<SpellInfo> HealSpell;
    std::unique_ptr<SpellInfo> DispelSpell;
    TestPlayer* Healer = nullptr;
    TestPlayer* Duelist = nullptr;
    TestPlayer* Opponent = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(DuelAssistTest, CanAssistUntilDuelStarts)
{
    for (DuelState state : { DUEL_STATE_CHALLENGED, DUEL_STATE_COUNTDOWN })
    {
        SetDuel(state);
        EXPECT_TRUE(Healer->IsValidAssistTarget(Duelist));
        EXPECT_TRUE(Healer->IsValidAssistTarget(Opponent));
    }

    SetDuel(DUEL_STATE_IN_PROGRESS);
    EXPECT_FALSE(Healer->IsValidAssistTarget(Duelist));
    EXPECT_FALSE(Healer->IsValidAssistTarget(Opponent));
}

// cppcheck-suppress syntaxError
TEST_F(DuelAssistTest, SpellTargetCheckAllowsAssistUntilDuelStarts)
{
    for (DuelState state : { DUEL_STATE_CHALLENGED, DUEL_STATE_COUNTDOWN })
    {
        SetDuel(state);
        EXPECT_EQ(HealSpell->CheckTarget(Healer, Duelist, false), SPELL_CAST_OK);
        EXPECT_EQ(HealSpell->CheckTarget(Healer, Opponent, false), SPELL_CAST_OK);
        EXPECT_EQ(DispelSpell->CheckTarget(Healer, Duelist, false), SPELL_CAST_OK);
        EXPECT_EQ(DispelSpell->CheckTarget(Healer, Opponent, false), SPELL_CAST_OK);
    }

    SetDuel(DUEL_STATE_IN_PROGRESS);
    EXPECT_EQ(HealSpell->CheckTarget(Healer, Duelist, false), SPELL_FAILED_TARGET_DUELING);
    EXPECT_EQ(HealSpell->CheckTarget(Healer, Opponent, false), SPELL_FAILED_TARGET_DUELING);
    EXPECT_EQ(DispelSpell->CheckTarget(Healer, Duelist, false), SPELL_FAILED_TARGET_DUELING);
    EXPECT_EQ(DispelSpell->CheckTarget(Healer, Opponent, false), SPELL_FAILED_TARGET_DUELING);
}

// cppcheck-suppress syntaxError
TEST_F(DuelAssistTest, GroupHealSearchIncludesTargetUntilDuelStarts)
{
    TestGroup group;
    group.AddTestMember(Healer);
    group.AddTestMember(Duelist);
    Duelist->SetHealth(TEST_MAX_HEALTH / 2);

    for (DuelState state : { DUEL_STATE_CHALLENGED, DUEL_STATE_COUNTDOWN })
    {
        SetDuel(state);
        Acore::MostHPMissingGroupInRange check(Healer, 40.0f, 0, Healer);
        EXPECT_TRUE(check(Duelist));
    }

    SetDuel(DUEL_STATE_IN_PROGRESS);
    Acore::MostHPMissingGroupInRange check(Healer, 40.0f, 0, Healer);
    EXPECT_FALSE(check(Duelist));
}
