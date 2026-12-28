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
#include "Field.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QueryResult.h"
#include "ReputationMgr.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <cstdlib>
#include <gtest/gtest.h>
#include <memory>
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

    constexpr uint32 SPELL_TEST_DISPEL_MAGIC = 527;
    constexpr uint32 SPELL_TEST_MAGIC_BUFF = 99751;

    class ReputationField : public ::Field
    {
    public:
        ReputationField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
        {
            SetMetadata(metadata);
            SetByteValue(static_cast<char const*>(data), length);
        }
    };

    // One row of character_reputation: faction, standing, flags
    class ReputationRowResultSet : public PreparedResultSet
    {
    public:
        ReputationRowResultSet(uint16 faction, int32 standing, uint16 flags)
            : PreparedResultSet(nullptr, nullptr, 0, 0), _faction(faction), _standing(standing), _flags(flags)
        {
            m_fieldCount = 3;
            m_rowCount = 1;
            m_fieldMetadata.resize(3);
            m_fieldMetadata[0].Type = DatabaseFieldTypes::Int16;
            m_fieldMetadata[1].Type = DatabaseFieldTypes::Int32;
            m_fieldMetadata[2].Type = DatabaseFieldTypes::Int16;
            m_rows.resize(3);
            m_rows[0] = ReputationField(&_faction, sizeof(_faction), &m_fieldMetadata[0]);
            m_rows[1] = ReputationField(&_standing, sizeof(_standing), &m_fieldMetadata[1]);
            m_rows[2] = ReputationField(&_flags, sizeof(_flags), &m_fieldMetadata[2]);
        }

    private:
        uint16 _faction;
        int32 _standing;
        uint16 _flags;
    };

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

// cppcheck-suppress syntaxError
TEST_F(PlayerNpcReactionTest, LoadFromDBClearsInitialAtWarForHiddenFactionAboveHostile)
{
    ReputationMgr& rep = _player->GetReputationMgr();
    FactionEntry const* thrallmar = sFactionStore.AssertEntry(FACTION_ID_THRALLMAR);
    TestCreature* thrallmarGrunt = CreateTestCreature(9818, 16580, FACTION_TEMPLATE_THRALLMAR_GUARD);

    // Thrallmar starts Hated (-42000) and hidden; a saved row above Hostile with not-at-war must win over Initialize.
    rep.LoadFromDB(std::make_shared<ReputationRowResultSet>(uint16(FACTION_ID_THRALLMAR), 42000, uint16(0)));
    EXPECT_FALSE(rep.IsAtWar(thrallmar));
    EXPECT_EQ(_player->GetReactionTo(thrallmarGrunt), REP_FRIENDLY);

    // A saved row still at Hostile or lower keeps At War forced on.
    rep.LoadFromDB(std::make_shared<ReputationRowResultSet>(uint16(FACTION_ID_THRALLMAR), 0, uint16(0)));
    EXPECT_TRUE(rep.IsAtWar(thrallmar));
}

// cppcheck-suppress syntaxError
TEST_F(PlayerNpcReactionTest, IgnoreReputationMakesNeutralReputationNpcAttackable)
{
    TestCreature* bootyBayNpc = CreateTestCreature(9819, 2858, FACTION_TEMPLATE_BOOTY_BAY_NPC);
    TestCreature* pet = CreateTestCreature(9820, 416, FACTION_TEMPLATE_HUMAN);
    pet->SetOwnerGUID(_player->GetGUID());
    pet->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
    pet->SetControlledByPlayer(true);

    EXPECT_FALSE(_player->IsValidAttackTarget(bootyBayNpc));
    EXPECT_FALSE(bootyBayNpc->IsValidAttackTarget(_player));
    EXPECT_FALSE(pet->IsValidAttackTarget(bootyBayNpc));

    _player->SetUnitFlag2(UNIT_FLAG2_IGNORE_REPUTATION);
    EXPECT_EQ(_player->GetReactionTo(bootyBayNpc), REP_NEUTRAL);
    EXPECT_TRUE(_player->IsValidAttackTarget(bootyBayNpc));
    EXPECT_TRUE(bootyBayNpc->IsValidAttackTarget(_player));
    EXPECT_TRUE(pet->IsValidAttackTarget(bootyBayNpc));
}

// cppcheck-suppress syntaxError
TEST_F(PlayerNpcReactionTest, DispellableAuraListFollowsPlayerReputationReaction)
{
    SpellDurationEntry duration{};
    duration.Duration[0] = 30000;
    duration.Duration[1] = 30000;
    duration.Duration[2] = 30000;

    std::unique_ptr<SpellInfo> dispelInfo = SpellInfoBuilder()
        .WithId(SPELL_TEST_DISPEL_MAGIC)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DISPEL)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ANY)
        .WithEffectMiscValue(EFFECT_0, DISPEL_MAGIC)
        .BuildUnique();

    std::unique_ptr<SpellInfo> magicBuff = SpellInfoBuilder()
        .WithId(SPELL_TEST_MAGIC_BUFF)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .BuildUnique();
    magicBuff->Dispel = DISPEL_MAGIC;
    magicBuff->DurationEntry = &duration;

    TestCreature* sporeggarNpc = CreateTestCreature(9821, 17923, FACTION_TEMPLATE_SPOREGGAR_NPC);
    TestCreature* bootyBayNpc = CreateTestCreature(9822, 2858, FACTION_TEMPLATE_BOOTY_BAY_NPC);
    ASSERT_NE(sporeggarNpc->AddAura(magicBuff.get(), 1, sporeggarNpc), nullptr);
    ASSERT_NE(bootyBayNpc->AddAura(magicBuff.get(), 1, bootyBayNpc), nullptr);

    // Peaceful Unfriendly reputation NPC is treated as friendly: positive magic buffs are not dispellable.
    DispelChargesList list;
    sporeggarNpc->GetDispellableAuraList(_player, SpellInfo::GetDispelMask(DISPEL_MAGIC), list, dispelInfo.get());
    EXPECT_TRUE(list.empty());

    // Declaring war makes the Unfriendly reputation NPC hostile: positive magic buffs become dispellable.
    FactionEntry const* sporeggar = sFactionStore.AssertEntry(FACTION_ID_SPOREGGAR);
    _player->GetReputationMgr().SetAtWar(sporeggar->reputationListID, true);
    list.clear();
    sporeggarNpc->GetDispellableAuraList(_player, SpellInfo::GetDispelMask(DISPEL_MAGIC), list, dispelInfo.get());
    EXPECT_EQ(list.size(), 1u);

    // Ignoring reputation treats a neutral reputation NPC as non-friendly for dispel too.
    list.clear();
    bootyBayNpc->GetDispellableAuraList(_player, SpellInfo::GetDispelMask(DISPEL_MAGIC), list, dispelInfo.get());
    EXPECT_TRUE(list.empty());

    _player->SetUnitFlag2(UNIT_FLAG2_IGNORE_REPUTATION);
    list.clear();
    bootyBayNpc->GetDispellableAuraList(_player, SpellInfo::GetDispelMask(DISPEL_MAGIC), list, dispelInfo.get());
    EXPECT_EQ(list.size(), 1u);

    sporeggarNpc->RemoveAllAuras();
    bootyBayNpc->RemoveAllAuras();
}
