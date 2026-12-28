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

#include "UnitReactionUtils.h"
// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "ObjectAccessor.h"
#include "ReputationMgr.h"
#include "SharedDefines.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "IntegrationTestFixture.h"
#include <cstdlib>
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 FACTION_ID_BOOTY_BAY = 21;
    constexpr uint32 FACTION_ID_DARKMOON = 909;
    constexpr uint32 FACTION_ID_THRALLMAR = 947;
    constexpr uint32 FACTION_ID_SPOREGGAR = 970;

    constexpr uint32 FACTION_TEMPLATE_HUMAN = 1;
    constexpr uint32 FACTION_TEMPLATE_BOOTY_BAY_NPC = 120;
    constexpr uint32 FACTION_TEMPLATE_BOOTY_BAY_GUARD = 121;
    constexpr uint32 FACTION_TEMPLATE_THRALLMAR_GUARD = 1668;
    constexpr uint32 FACTION_TEMPLATE_SPOREGGAR_NPC = 1707;
    constexpr uint32 FACTION_TEMPLATE_DARKMOON_GUARD = 1896;

    // Needs Faction.dbc and FactionTemplate.dbc from the client data (AC_DATA_DIR, set in CI).
    class PlayerNpcReactionTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            char const* dataDir = std::getenv("AC_DATA_DIR");
            if (!dataDir)
                GTEST_SKIP() << "AC_DATA_DIR is not set";

            std::string const factionPath = std::string(dataDir) + "/dbc/Faction.dbc";
            std::string const templatePath = std::string(dataDir) + "/dbc/FactionTemplate.dbc";
            if (!_factions.Load(factionPath.c_str()) || !_factionTemplates.Load(templatePath.c_str()))
                GTEST_SKIP() << "no client data in " << dataDir;

            for (uint32 id : { FACTION_ID_BOOTY_BAY, FACTION_ID_DARKMOON, FACTION_ID_THRALLMAR, FACTION_ID_SPOREGGAR })
            {
                FactionEntry const* entry = _factions.AssertEntry(id);
                sFactionStore.SetEntry(id, new FactionEntry(*entry));
                _factionIds.push_back(id);
            }

            for (uint32 id : { FACTION_TEMPLATE_HUMAN, FACTION_TEMPLATE_BOOTY_BAY_NPC, FACTION_TEMPLATE_BOOTY_BAY_GUARD,
                               FACTION_TEMPLATE_THRALLMAR_GUARD, FACTION_TEMPLATE_SPOREGGAR_NPC,
                               FACTION_TEMPLATE_DARKMOON_GUARD })
            {
                FactionTemplateEntry const* entry = _factionTemplates.AssertEntry(id);
                sFactionTemplateStore.SetEntry(id, new FactionTemplateEntry(*entry));
                _templateIds.push_back(id);
            }

            _player = CreateTestPlayer(9801, "ReactTester");
            _player->SetRaceForTest(RACE_HUMAN);
            _player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
            _player->SetFaction(FACTION_TEMPLATE_HUMAN);
            _player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
            _player->GetReputationMgr().LoadFromDB(nullptr);
            ObjectAccessor::AddObject<Player>(_player);
        }

        void TearDown() override
        {
            if (_player)
                ObjectAccessor::RemoveObject<Player>(_player);

            IntegrationTestFixture::TearDown();

            for (uint32 id : _templateIds)
                sFactionTemplateStore.SetEntry(id, nullptr);
            _templateIds.clear();

            for (uint32 id : _factionIds)
                sFactionStore.SetEntry(id, nullptr);
            _factionIds.clear();
        }

        DBCStorage<FactionEntry> _factions{ FactionEntryfmt };
        DBCStorage<FactionTemplateEntry> _factionTemplates{ FactionTemplateEntryfmt };
        std::vector<uint32> _factionIds;
        std::vector<uint32> _templateIds;
        TestPlayer* _player = nullptr;
    };
}

using Acore::UnitReactionUtils::ShouldCheckOriginalVehicleFaction;

TEST(UnitReactionTest, NeutralDriverChecksExplicitlyFriendlyVehicleFaction)
{
    EXPECT_TRUE(ShouldCheckOriginalVehicleFaction(false, REP_NEUTRAL, true, true, true));
}

TEST(UnitReactionTest, NeutralDriverDoesNotCheckNonVehicleFaction)
{
    EXPECT_FALSE(ShouldCheckOriginalVehicleFaction(false, REP_NEUTRAL, false, true, true));
}

TEST(UnitReactionTest, UncontrolledVehicleDoesNotUseOriginalFaction)
{
    EXPECT_FALSE(ShouldCheckOriginalVehicleFaction(false, REP_NEUTRAL, true, false, true));
}

TEST(UnitReactionTest, NonPlayerCharmerDoesNotUseOriginalFaction)
{
    EXPECT_FALSE(ShouldCheckOriginalVehicleFaction(false, REP_NEUTRAL, true, true, false));
}

TEST(UnitReactionTest, AtWarDriverDoesNotUseOriginalVehicleFaction)
{
    EXPECT_FALSE(ShouldCheckOriginalVehicleFaction(true, REP_NEUTRAL, true, true, true));
}

TEST(UnitReactionTest, HostileReactionDoesNotUseOriginalVehicleFaction)
{
    EXPECT_FALSE(ShouldCheckOriginalVehicleFaction(false, REP_HOSTILE, true, true, true));
}

// cppcheck-suppress syntaxError
TEST_F(PlayerNpcReactionTest, ContestedGuardIsHostileAndAttackableDuringContestedPvP)
{
    TestCreature* guard = CreateTestCreature(9810, 4624, FACTION_TEMPLATE_BOOTY_BAY_GUARD);
    TestCreature* darkmoonGuard = CreateTestCreature(9812, 33069, FACTION_TEMPLATE_DARKMOON_GUARD);

    // Peaceful neutral-town guard: player treats it as friendly and cannot attack it.
    EXPECT_EQ(_player->GetReactionTo(guard), REP_FRIENDLY);
    EXPECT_FALSE(_player->IsValidAttackTarget(guard));

    // Contested PvP makes neutral and friendly-masked contested guards hostile and attackable.
    _player->SetPlayerFlag(PLAYER_FLAGS_CONTESTED_PVP);
    EXPECT_EQ(_player->GetReactionTo(guard), REP_HOSTILE);
    EXPECT_TRUE(_player->IsHostileTo(guard));
    EXPECT_TRUE(_player->IsValidAttackTarget(guard));

    EXPECT_EQ(_player->GetReactionTo(darkmoonGuard), REP_HOSTILE);
    EXPECT_TRUE(_player->IsValidAttackTarget(darkmoonGuard));

    // Forced reaction takes precedence over contested PvP for player-to-NPC reaction.
    _player->GetReputationMgr().ApplyForceReaction(FACTION_ID_BOOTY_BAY, REP_FRIENDLY, true);
    EXPECT_EQ(_player->GetReactionTo(guard), REP_FRIENDLY);
    _player->GetReputationMgr().ApplyForceReaction(FACTION_ID_BOOTY_BAY, REP_FRIENDLY, false);

    // Ignoring reputation bypasses the contested guard reputation check.
    _player->SetUnitFlag2(UNIT_FLAG2_IGNORE_REPUTATION);
    EXPECT_EQ(_player->GetReactionTo(guard), REP_NEUTRAL);
}

// cppcheck-suppress syntaxError
TEST_F(PlayerNpcReactionTest, AtWarNeutralNpcIsHostileAndAttackable)
{
    TestCreature* bootyBayNpc = CreateTestCreature(9811, 2858, FACTION_TEMPLATE_BOOTY_BAY_NPC);

    ReputationMgr& rep = _player->GetReputationMgr();
    FactionEntry const* bootyBay = sFactionStore.AssertEntry(FACTION_ID_BOOTY_BAY);

    // Toggling At War makes neutral reputation NPCs hostile and attackable.
    rep.SetAtWar(bootyBay->reputationListID, true);
    ASSERT_TRUE(rep.IsAtWar(bootyBay));
    EXPECT_EQ(_player->GetReactionTo(bootyBayNpc), REP_HOSTILE);
    EXPECT_TRUE(_player->IsHostileTo(bootyBayNpc));
    EXPECT_TRUE(_player->IsValidAttackTarget(bootyBayNpc));

    // Forced reaction takes precedence over At War.
    rep.ApplyForceReaction(FACTION_ID_BOOTY_BAY, REP_FRIENDLY, true);
    EXPECT_EQ(_player->GetReactionTo(bootyBayNpc), REP_FRIENDLY);
    rep.ApplyForceReaction(FACTION_ID_BOOTY_BAY, REP_FRIENDLY, false);
}

// cppcheck-suppress syntaxError
TEST_F(PlayerNpcReactionTest, HostileBaseReputationStartsAtWarOnInitialize)
{
    TestCreature* thrallmarGrunt = CreateTestCreature(9813, 16580, FACTION_TEMPLATE_THRALLMAR_GUARD);
    TestCreature* sporeggarNpc = CreateTestCreature(9814, 17923, FACTION_TEMPLATE_SPOREGGAR_NPC);

    ReputationMgr& rep = _player->GetReputationMgr();
    FactionEntry const* thrallmar = sFactionStore.AssertEntry(FACTION_ID_THRALLMAR);
    FactionEntry const* sporeggar = sFactionStore.AssertEntry(FACTION_ID_SPOREGGAR);

    // Factions starting at Hostile or Hated begin At War on first initialization.
    EXPECT_TRUE(rep.IsAtWar(thrallmar));
    EXPECT_EQ(_player->GetReactionTo(thrallmarGrunt), REP_HOSTILE);
    EXPECT_TRUE(_player->IsValidAttackTarget(thrallmarGrunt));

    // Unfriendly factions without the At War default flag stay peaceful.
    EXPECT_FALSE(rep.IsAtWar(sporeggar));
    EXPECT_EQ(_player->GetReactionTo(sporeggarNpc), REP_FRIENDLY);
    EXPECT_FALSE(_player->IsValidAttackTarget(sporeggarNpc));
}

// cppcheck-suppress syntaxError
TEST_F(PlayerNpcReactionTest, PlayerOwnedCreatureUsesOwnerReputationReaction)
{
    TestCreature* pet = CreateTestCreature(9815, 416, FACTION_TEMPLATE_HUMAN);
    pet->SetOwnerGUID(_player->GetGUID());
    pet->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
    pet->SetControlledByPlayer(true);
    ASSERT_EQ(pet->GetAffectingPlayer(), _player);

    TestCreature* guard = CreateTestCreature(9816, 4624, FACTION_TEMPLATE_BOOTY_BAY_GUARD);
    TestCreature* npc = CreateTestCreature(9817, 2858, FACTION_TEMPLATE_BOOTY_BAY_NPC);

    _player->SetPlayerFlag(PLAYER_FLAGS_CONTESTED_PVP);
    EXPECT_EQ(pet->GetReactionTo(guard), REP_HOSTILE);
    EXPECT_TRUE(pet->IsValidAttackTarget(guard));

    _player->RemovePlayerFlag(PLAYER_FLAGS_CONTESTED_PVP);
    FactionEntry const* bootyBay = sFactionStore.AssertEntry(FACTION_ID_BOOTY_BAY);
    _player->GetReputationMgr().SetAtWar(bootyBay->reputationListID, true);
    EXPECT_EQ(pet->GetReactionTo(npc), REP_HOSTILE);
    EXPECT_TRUE(pet->IsValidAttackTarget(npc));
}
