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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "DBCStores.h"
#include "DBCStructure.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/MiscScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <vector>

namespace
{
constexpr uint32 TEST_OVERRIDE_ID_A = 9901;
constexpr uint32 TEST_OVERRIDE_ID_B = 9902;

constexpr uint32 TEST_OVERRIDE_SPELL_A1 = 99701;
constexpr uint32 TEST_OVERRIDE_SPELL_A2 = 99702;
constexpr uint32 TEST_OVERRIDE_SPELL_B1 = 99703;
constexpr uint32 TEST_OVERRIDE_AURA_A = 99711;
constexpr uint32 TEST_OVERRIDE_AURA_B = 99712;

class OverrideSpellPacketCapture : public ServerScript
{
public:
    OverrideSpellPacketCapture() : ServerScript("OverrideSpellPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        WorldPacket copy(packet);
        switch (copy.GetOpcode())
        {
            case SMSG_LEARNED_SPELL:
                Learned.push_back(copy.read<uint32>());
                break;
            case SMSG_REMOVED_SPELL:
                Removed.push_back(copy.read<uint32>());
                break;
            case SMSG_INITIAL_SPELLS:
            {
                InitialSpells.clear();
                copy.read_skip<uint8>();
                uint16 count = 0;
                copy >> count;
                for (uint16 i = 0; i < count; ++i)
                {
                    uint32 spellId = 0;
                    copy >> spellId;
                    copy.read_skip<uint16>();
                    InitialSpells.push_back(spellId);
                }
                break;
            }
            default:
                break;
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new OverrideSpellPacketCapture();
    }

    static void Clear()
    {
        Learned.clear();
        Removed.clear();
        InitialSpells.clear();
    }

    inline static OverrideSpellPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint32> Learned;
    inline static std::vector<uint32> Removed;
    inline static std::vector<uint32> InitialSpells;
};

class OverrideCastTracker : public MiscScript
{
public:
    OverrideCastTracker() : MiscScript("OverrideCastTracker", { MISCHOOK_VALIDATE_SPELL_AT_CAST_SPELL }) { }

    void ValidateSpellAtCastSpell(Player* player, uint32& /*oldSpellId*/, uint32& spellId,
        uint8& /*castCount*/, uint8& /*castFlags*/) override
    {
        if (player == TrackedPlayer)
            AcceptedSpells.push_back(spellId);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new OverrideCastTracker();
    }

    inline static OverrideCastTracker* Instance = nullptr;
    inline static Player* TrackedPlayer = nullptr;
    inline static std::vector<uint32> AcceptedSpells;
};

class OverrideTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void LearnSpecSpellForTest(uint32 spellId, uint8 specMask)
    {
        auto* spell = new PlayerSpell();
        spell->State = PLAYERSPELL_UNCHANGED;
        spell->Active = true;
        spell->specMask = specMask;
        GetSpellMap()[spellId] = spell;
    }
};

SpellEntry* MakeOverrideTestSpellEntry(uint32 id)
{
    auto* entry = new SpellEntry{};
    entry->Id = id;
    entry->EquippedItemClass = -1;
    entry->SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    for (auto& name : entry->SpellName)
        name = "";
    for (auto& rank : entry->Rank)
        rank = "";
    return entry;
}

class OverrideSpellDataAuraTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        auto registerSpell = [](SpellEntry* entry)
        {
            sSpellStore.SetEntry(entry->Id, entry);
            sSpellMgr->SetSpellInfoForTest(entry->Id, new SpellInfo(entry));
        };

        for (uint32 id : { TEST_OVERRIDE_SPELL_A1, TEST_OVERRIDE_SPELL_A2, TEST_OVERRIDE_SPELL_B1 })
        {
            SpellEntry* ability = MakeOverrideTestSpellEntry(id);
            ability->Effect[0] = SPELL_EFFECT_DUMMY;
            ability->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
            registerSpell(ability);
        }

        SpellEntry* auraA = MakeOverrideTestSpellEntry(TEST_OVERRIDE_AURA_A);
        auraA->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        auraA->EffectApplyAuraName[0] = SPELL_AURA_OVERRIDE_SPELLS;
        auraA->EffectMiscValue[0] = static_cast<int32>(TEST_OVERRIDE_ID_A);
        auraA->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(auraA);

        SpellEntry* auraB = MakeOverrideTestSpellEntry(TEST_OVERRIDE_AURA_B);
        auraB->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        auraB->EffectApplyAuraName[0] = SPELL_AURA_OVERRIDE_SPELLS;
        auraB->EffectMiscValue[0] = static_cast<int32>(TEST_OVERRIDE_ID_B);
        auraB->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(auraB);

        auto* overrideA = new OverrideSpellDataEntry{};
        overrideA->id = TEST_OVERRIDE_ID_A;
        overrideA->spellId[0] = TEST_OVERRIDE_SPELL_A1;
        overrideA->spellId[1] = TEST_OVERRIDE_SPELL_A2;
        sOverrideSpellDataStore.SetEntry(TEST_OVERRIDE_ID_A, overrideA);

        auto* overrideB = new OverrideSpellDataEntry{};
        overrideB->id = TEST_OVERRIDE_ID_B;
        overrideB->spellId[0] = TEST_OVERRIDE_SPELL_B1;
        sOverrideSpellDataStore.SetEntry(TEST_OVERRIDE_ID_B, overrideB);
    }

    static void TearDownTestSuite()
    {
        for (uint32 id : { TEST_OVERRIDE_SPELL_A1, TEST_OVERRIDE_SPELL_A2, TEST_OVERRIDE_SPELL_B1,
                           TEST_OVERRIDE_AURA_A, TEST_OVERRIDE_AURA_B })
        {
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
            sSpellStore.SetEntry(id, nullptr);
        }

        sOverrideSpellDataStore.SetEntry(TEST_OVERRIDE_ID_A, nullptr);
        sOverrideSpellDataStore.SetEntry(TEST_OVERRIDE_ID_B, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        OverrideSpellPacketCapture::EnsureRegistered();
        OverrideCastTracker::EnsureRegistered();

        auto* session = new WorldSession(2, "OverrideTester", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        _tester = new OverrideTestPlayer(session);
        _tester->ForceInitValues(2);
        session->SetPlayer(_tester);
        _tester->SetSession(session);
        _tester->SetMap(GetTestMap());
        _tester->SetPhaseMask(1, false);
        _tester->SetMaxHealth(10000);
        _tester->SetHealth(10000);
        _tester->AddToWorld();
        ObjectAccessor::AddObject(static_cast<Player*>(_tester));

        OverrideSpellPacketCapture::Session = session;
        OverrideSpellPacketCapture::Clear();
        OverrideCastTracker::TrackedPlayer = _tester;
        OverrideCastTracker::AcceptedSpells.clear();
    }

    void TearDown() override
    {
        OverrideSpellPacketCapture::Session = nullptr;
        OverrideSpellPacketCapture::Clear();
        OverrideCastTracker::TrackedPlayer = nullptr;
        OverrideCastTracker::AcceptedSpells.clear();

        _tester->RemoveAllAuras();
        ObjectAccessor::RemoveObject(static_cast<Player*>(_tester));
        if (_tester->IsInWorld())
            _tester->RemoveFromWorld();

        _tester->GetSession()->SetPlayer(nullptr);
        IntegrationTestFixture::TearDown();
    }

    OverrideTestPlayer* GetTester() const { return _tester; }

    static uint16 GetOverrideId(Player const* player)
    {
        return player->GetUInt16Value(PLAYER_FIELD_BYTES2, PLAYER_BYTES_2_OVERRIDE_SPELLS_UINT16_OFFSET);
    }

    bool TryCastFromClient(uint32 spellId)
    {
        OverrideCastTracker::AcceptedSpells.clear();

        WorldPacket packet(CMSG_CAST_SPELL, 16);
        packet << uint8(1);
        packet << spellId;
        packet << uint8(0);
        packet << uint32(TARGET_FLAG_NONE);
        _tester->GetSession()->HandleCastSpellOpcode(packet);

        return std::ranges::find(OverrideCastTracker::AcceptedSpells, spellId) !=
            OverrideCastTracker::AcceptedSpells.end();
    }

private:
    OverrideTestPlayer* _tester = nullptr;
};
}

TEST_F(OverrideSpellDataAuraTest, ApplyAndRemoveAvoidLearnPacketsAndSpellbookLeakWhileAllowingCast)
{
    OverrideTestPlayer* player = GetTester();
    Aura* aura = player->AddAura(sSpellMgr->GetSpellInfo(TEST_OVERRIDE_AURA_A), 0x1, player);
    ASSERT_NE(aura, nullptr);

    EXPECT_EQ(GetOverrideId(player), TEST_OVERRIDE_ID_A);
    EXPECT_TRUE(OverrideSpellPacketCapture::Learned.empty());
    EXPECT_EQ(player->GetSpellMap().find(TEST_OVERRIDE_SPELL_A1), player->GetSpellMap().end());
    EXPECT_EQ(player->GetSpellMap().find(TEST_OVERRIDE_SPELL_A2), player->GetSpellMap().end());

    player->SendInitialSpells();
    EXPECT_EQ(std::ranges::find(OverrideSpellPacketCapture::InitialSpells, TEST_OVERRIDE_SPELL_A1),
        OverrideSpellPacketCapture::InitialSpells.end());
    EXPECT_EQ(std::ranges::find(OverrideSpellPacketCapture::InitialSpells, TEST_OVERRIDE_SPELL_A2),
        OverrideSpellPacketCapture::InitialSpells.end());

    EXPECT_TRUE(TryCastFromClient(TEST_OVERRIDE_SPELL_A1));
    EXPECT_FALSE(TryCastFromClient(TEST_OVERRIDE_SPELL_B1));

    aura->Remove();

    EXPECT_EQ(GetOverrideId(player), 0u);
    EXPECT_TRUE(OverrideSpellPacketCapture::Removed.empty());
    EXPECT_FALSE(TryCastFromClient(TEST_OVERRIDE_SPELL_A1));
}

TEST_F(OverrideSpellDataAuraTest, AuraLoadedWhileNotInWorldRestoresOverrideIdAndAllowsCast)
{
    OverrideTestPlayer* player = GetTester();
    player->RemoveFromWorld();
    ASSERT_FALSE(player->IsInWorld());

    Aura* aura = player->AddAura(sSpellMgr->GetSpellInfo(TEST_OVERRIDE_AURA_A), 0x1, player);
    ASSERT_NE(aura, nullptr);
    EXPECT_EQ(GetOverrideId(player), TEST_OVERRIDE_ID_A);

    player->AddToWorld();
    EXPECT_TRUE(TryCastFromClient(TEST_OVERRIDE_SPELL_A1));
}

TEST_F(OverrideSpellDataAuraTest, RemovingTopOverrideAuraRestoresUnderlyingOverrideBarAndCastAccess)
{
    OverrideTestPlayer* player = GetTester();
    Aura* auraA = player->AddAura(sSpellMgr->GetSpellInfo(TEST_OVERRIDE_AURA_A), 0x1, player);
    Aura* auraB = player->AddAura(sSpellMgr->GetSpellInfo(TEST_OVERRIDE_AURA_B), 0x1, player);
    ASSERT_NE(auraA, nullptr);
    ASSERT_NE(auraB, nullptr);
    EXPECT_EQ(GetOverrideId(player), TEST_OVERRIDE_ID_B);

    auraB->Remove();

    EXPECT_EQ(GetOverrideId(player), TEST_OVERRIDE_ID_A);
    EXPECT_TRUE(TryCastFromClient(TEST_OVERRIDE_SPELL_A1));
    EXPECT_FALSE(TryCastFromClient(TEST_OVERRIDE_SPELL_B1));

    auraA->Remove();

    EXPECT_EQ(GetOverrideId(player), 0u);
    EXPECT_FALSE(TryCastFromClient(TEST_OVERRIDE_SPELL_A1));
}

TEST_F(OverrideSpellDataAuraTest, RemovingUnderlyingOverrideAuraKeepsTopOverrideBarActive)
{
    OverrideTestPlayer* player = GetTester();
    Aura* auraA = player->AddAura(sSpellMgr->GetSpellInfo(TEST_OVERRIDE_AURA_A), 0x1, player);
    Aura* auraB = player->AddAura(sSpellMgr->GetSpellInfo(TEST_OVERRIDE_AURA_B), 0x1, player);
    ASSERT_NE(auraA, nullptr);
    ASSERT_NE(auraB, nullptr);

    auraA->Remove();

    EXPECT_EQ(GetOverrideId(player), TEST_OVERRIDE_ID_B);
    EXPECT_TRUE(TryCastFromClient(TEST_OVERRIDE_SPELL_B1));
    EXPECT_FALSE(TryCastFromClient(TEST_OVERRIDE_SPELL_A1));
}

TEST_F(OverrideSpellDataAuraTest, KnownSpecSpellIsNeitherAnnouncedNorMutatedByOverrideAura)
{
    OverrideTestPlayer* player = GetTester();
    player->SetSpecsCount(2);
    player->SetActiveSpec(0);
    player->LearnSpecSpellForTest(TEST_OVERRIDE_SPELL_A1, 1);

    Aura* aura = player->AddAura(sSpellMgr->GetSpellInfo(TEST_OVERRIDE_AURA_A), 0x1, player);
    ASSERT_NE(aura, nullptr);

    EXPECT_TRUE(OverrideSpellPacketCapture::Learned.empty());
    auto itr = player->GetSpellMap().find(TEST_OVERRIDE_SPELL_A1);
    ASSERT_NE(itr, player->GetSpellMap().end());
    EXPECT_EQ(itr->second->State, PLAYERSPELL_UNCHANGED);
    EXPECT_EQ(itr->second->specMask, 1u);

    aura->Remove();

    EXPECT_TRUE(OverrideSpellPacketCapture::Removed.empty());
    EXPECT_TRUE(player->HasActiveSpell(TEST_OVERRIDE_SPELL_A1));
    itr = player->GetSpellMap().find(TEST_OVERRIDE_SPELL_A1);
    ASSERT_NE(itr, player->GetSpellMap().end());
    EXPECT_EQ(itr->second->State, PLAYERSPELL_UNCHANGED);
    EXPECT_EQ(itr->second->specMask, 1u);
}
