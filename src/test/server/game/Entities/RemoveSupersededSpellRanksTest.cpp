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
#include "Common.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TestPlayer.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <cstddef>
#include <gtest/gtest.h>
#include <optional>
#include <vector>

namespace
{
constexpr uint32 TALENT_CHAIN_R1 = 99401;
constexpr uint32 TALENT_CHAIN_R2 = 99402;
constexpr uint32 TALENT_CHAIN_R3 = 99403;
constexpr uint32 TALENT_CHAIN_ID = 9941;

constexpr uint32 STACKABLE_CHAIN_R1 = 99411;
constexpr uint32 STACKABLE_CHAIN_R2 = 99412;
constexpr uint32 STACKABLE_CHAIN_ID = 9942;

constexpr uint32 PROF_CHAIN_R1 = 99421;
constexpr uint32 PROF_CHAIN_R2 = 99422;
constexpr uint32 PROF_CHAIN_R3 = 99423;
constexpr uint32 PROF_CHAIN_R4 = 99424;
constexpr uint32 PROF_CHAIN_ID = 9943;

constexpr uint32 TEST_PROF_SKILL_ID = SKILL_ALCHEMY;
constexpr uint32 TEST_SLA_BASE_ID = 99450;

struct SpellPacketRecord
{
    uint16 Opcode;
    uint32 SpellId;
    uint32 NewSpellId;
};

class SpellRankPacketCapture : public ServerScript
{
public:
    SpellRankPacketCapture() : ServerScript("RemoveSupersededSpellRanksCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != TargetSession)
            return;

        uint16 const op = packet.GetOpcode();
        if (op == SMSG_LEARNED_SPELL || op == SMSG_REMOVED_SPELL)
        {
            WorldPacket copy = packet;
            uint32 spellId = 0;
            copy >> spellId;
            Records.push_back({ op, spellId, 0 });
        }
        else if (op == SMSG_SUPERCEDED_SPELL)
        {
            WorldPacket copy = packet;
            uint32 oldId = 0;
            uint32 newId = 0;
            copy >> oldId >> newId;
            Records.push_back({ op, oldId, newId });
        }
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new SpellRankPacketCapture();

        TargetSession = session;
        Records.clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
        TargetSession = nullptr;
        Records.clear();
    }

    inline static SpellRankPacketCapture* Instance = nullptr;
    inline static WorldSession* TargetSession = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<SpellPacketRecord> Records;
};

class SpellRankTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void AddTalentEntryForTest(uint32 spellId, uint32 talentId)
    {
        auto* talent = new PlayerTalent();
        talent->State = PLAYERSPELL_UNCHANGED;
        talent->specMask = GetActiveSpecMask();
        talent->talentID = talentId;
        talent->inSpellBook = true;
        m_talents[spellId] = talent;
        m_usedTalentCount = 1;
    }

    void ClearTalentEntriesForTest()
    {
        for (auto& [spellId, talent] : m_talents)
            delete talent;
        m_talents.clear();
        m_usedTalentCount = 0;
    }
};

class RemoveSupersededSpellRanksTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        RegisterSpell(TALENT_CHAIN_R1, false);
        RegisterSpell(TALENT_CHAIN_R2, false);
        RegisterSpell(TALENT_CHAIN_R3, false);
        RegisterTalentChain(TALENT_CHAIN_ID, { TALENT_CHAIN_R1, TALENT_CHAIN_R2, TALENT_CHAIN_R3 }, true);

        RegisterSpell(STACKABLE_CHAIN_R1, true);
        RegisterSpell(STACKABLE_CHAIN_R2, true);
        RegisterTalentChain(STACKABLE_CHAIN_ID, { STACKABLE_CHAIN_R1, STACKABLE_CHAIN_R2 }, false);

        RegisterProfSpell(PROF_CHAIN_R1, 1);
        RegisterProfSpell(PROF_CHAIN_R2, 2);
        RegisterProfSpell(PROF_CHAIN_R3, 3);
        RegisterProfSpell(PROF_CHAIN_R4, 4);
        RegisterTalentChain(PROF_CHAIN_ID, { PROF_CHAIN_R1, PROF_CHAIN_R2, PROF_CHAIN_R3, PROF_CHAIN_R4 }, false);

        SkillLineEntry const* existingSkill = sSkillLineStore.LookupEntry(TEST_PROF_SKILL_ID);
        if (existingSkill)
            _savedSkillLine = *existingSkill;

        auto* skillLine = new SkillLineEntry{};
        skillLine->id = TEST_PROF_SKILL_ID;
        skillLine->categoryId = SKILL_CATEGORY_PROFESSION;
        sSkillLineStore.SetEntry(TEST_PROF_SKILL_ID, skillLine);

        if (auto it = sSkillLineAbilityIndexBySkillLine.find(TEST_PROF_SKILL_ID);
            it != sSkillLineAbilityIndexBySkillLine.end())
            _savedSkillLineIndex = it->second;

        uint32 idx = 0;
        for (uint32 spellId : { PROF_CHAIN_R1, PROF_CHAIN_R2, PROF_CHAIN_R3, PROF_CHAIN_R4 })
        {
            uint32 const slaId = TEST_SLA_BASE_ID + idx++;
            auto* sla = new SkillLineAbilityEntry{};
            sla->ID = slaId;
            sla->SkillLine = TEST_PROF_SKILL_ID;
            sla->Spell = spellId;
            sSkillLineAbilityStore.SetEntry(slaId, sla);
            sSkillLineAbilityIndexBySkillLine[TEST_PROF_SKILL_ID].push_back(sla);
            _addedSlaIds.push_back(slaId);
        }

        sSpellMgr->LoadSpellTalentRanks();
        sSpellMgr->LoadSpellLearnSkills();
        sSpellMgr->LoadSkillLineAbilityMap();

        auto* session = new WorldSession(9940, "SpellRankTester", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        _player = new SpellRankTestPlayer(session);
        _player->ForceInitValues(9940);
        _player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        _player->SetLevel(80);
        session->SetPlayer(_player);
        _player->SetSession(session);
        _player->SetMap(GetTestMap());
        _player->AddToWorld();

        SpellRankPacketCapture::Start(session);
    }

    void TearDown() override
    {
        SpellRankPacketCapture::Stop();

        if (_player)
        {
            _player->ClearTalentEntriesForTest();
            if (_player->IsInWorld())
                _player->RemoveFromWorld();

            _player = nullptr;
        }

        sSpellMgr->UnloadSpellInfoChains();

        if (_savedSkillLineIndex.has_value())
            sSkillLineAbilityIndexBySkillLine[TEST_PROF_SKILL_ID] = *_savedSkillLineIndex;
        else
            sSkillLineAbilityIndexBySkillLine.erase(TEST_PROF_SKILL_ID);

        for (uint32 slaId : _addedSlaIds)
            sSkillLineAbilityStore.SetEntry(slaId, nullptr);
        _addedSlaIds.clear();
        sSpellMgr->LoadSkillLineAbilityMap();

        sSkillLineStore.SetEntry(TEST_PROF_SKILL_ID,
            _savedSkillLine.has_value() ? new SkillLineEntry(*_savedSkillLine) : nullptr);

        for (uint32 talentId : _addedTalentIds)
            sTalentStore.SetEntry(talentId, nullptr);
        _addedTalentIds.clear();

        for (uint32 spellId : _addedSpellIds)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);
        _addedSpellIds.clear();

        sSpellMgr->LoadSpellLearnSkills();
        IntegrationTestFixture::TearDown();
    }

    void RegisterSpell(uint32 spellId, bool stackable)
    {
        SpellInfo* info = SpellInfoBuilder().WithId(spellId).Build();
        info->SetStackableWithRanks(stackable);
        sSpellMgr->SetSpellInfoForTest(spellId, info);
        _addedSpellIds.push_back(spellId);
    }

    void RegisterProfSpell(uint32 spellId, int32 step)
    {
        SpellInfo* info = SpellInfoBuilder()
            .WithId(spellId)
            .WithEffect(EFFECT_0, SPELL_EFFECT_SKILL)
            .WithEffectBasePoints(EFFECT_0, step - 1)
            .WithEffectMiscValue(EFFECT_0, TEST_PROF_SKILL_ID)
            .Build();
        info->SetStackableWithRanks(false);
        sSpellMgr->SetSpellInfoForTest(spellId, info);
        _addedSpellIds.push_back(spellId);
    }

    void RegisterTalentChain(uint32 talentId, std::vector<uint32> const& ranks, bool addToSpellBook)
    {
        auto* talent = new TalentEntry{};
        talent->TalentID = talentId;
        talent->addToSpellBook = addToSpellBook ? 1 : 0;
        for (std::size_t i = 0; i < ranks.size() && i < MAX_TALENT_RANK; ++i)
            talent->RankID[i] = ranks[i];
        sTalentStore.SetEntry(talentId, talent);
        _addedTalentIds.push_back(talentId);
    }

    SpellRankTestPlayer* _player = nullptr;
    std::optional<SkillLineEntry> _savedSkillLine;
    std::optional<std::vector<SkillLineAbilityEntry const*>> _savedSkillLineIndex;
    std::vector<uint32> _addedSpellIds;
    std::vector<uint32> _addedTalentIds;
    std::vector<uint32> _addedSlaIds;
};
}

TEST_F(RemoveSupersededSpellRanksTest, ResetTalentsSendsRemovedOnlyForActiveHighestRank)
{
    _player->learnSpell(TALENT_CHAIN_R1, false);
    _player->learnSpell(TALENT_CHAIN_R2, false);
    _player->learnSpell(TALENT_CHAIN_R3, false);

    // Client learned Rank 1, then superseded it up to Rank 3.
    ASSERT_EQ(SpellRankPacketCapture::Records.size(), 3u);
    EXPECT_EQ(SpellRankPacketCapture::Records[0].Opcode, SMSG_LEARNED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[0].SpellId, TALENT_CHAIN_R1);
    EXPECT_EQ(SpellRankPacketCapture::Records[1].Opcode, SMSG_SUPERCEDED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[1].SpellId, TALENT_CHAIN_R1);
    EXPECT_EQ(SpellRankPacketCapture::Records[1].NewSpellId, TALENT_CHAIN_R2);
    EXPECT_EQ(SpellRankPacketCapture::Records[2].Opcode, SMSG_SUPERCEDED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[2].SpellId, TALENT_CHAIN_R2);
    EXPECT_EQ(SpellRankPacketCapture::Records[2].NewSpellId, TALENT_CHAIN_R3);

    _player->AddTalentEntryForTest(TALENT_CHAIN_R1, TALENT_CHAIN_ID);
    SpellRankPacketCapture::Records.clear();

    ASSERT_TRUE(_player->resetTalents(true));

    // Only the active top rank is removed on the client; no superseded lower ranks or re-learn packets.
    ASSERT_EQ(SpellRankPacketCapture::Records.size(), 1u);
    EXPECT_EQ(SpellRankPacketCapture::Records[0].Opcode, SMSG_REMOVED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[0].SpellId, TALENT_CHAIN_R3);
    EXPECT_FALSE(_player->HasSpell(TALENT_CHAIN_R1));
    EXPECT_FALSE(_player->HasSpell(TALENT_CHAIN_R2));
    EXPECT_FALSE(_player->HasSpell(TALENT_CHAIN_R3));

    // Stackable multi-rank spells keep every rank active and still remove all of them on the client.
    SpellRankPacketCapture::Records.clear();
    _player->learnSpell(STACKABLE_CHAIN_R1, false);
    _player->learnSpell(STACKABLE_CHAIN_R2, false);
    ASSERT_EQ(SpellRankPacketCapture::Records.size(), 2u);
    EXPECT_EQ(SpellRankPacketCapture::Records[0].Opcode, SMSG_LEARNED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[1].Opcode, SMSG_LEARNED_SPELL);

    SpellRankPacketCapture::Records.clear();
    _player->removeSpell(STACKABLE_CHAIN_R1, SPEC_MASK_ALL, false);
    ASSERT_EQ(SpellRankPacketCapture::Records.size(), 2u);
    EXPECT_EQ(SpellRankPacketCapture::Records[0].Opcode, SMSG_REMOVED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[0].SpellId, STACKABLE_CHAIN_R2);
    EXPECT_EQ(SpellRankPacketCapture::Records[1].Opcode, SMSG_REMOVED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[1].SpellId, STACKABLE_CHAIN_R1);
}

TEST_F(RemoveSupersededSpellRanksTest, DroppingMultiRankProfessionSendsRemovedOnlyForActiveRank)
{
    _player->learnSpell(PROF_CHAIN_R1, false);
    _player->learnSpell(PROF_CHAIN_R2, false);
    _player->learnSpell(PROF_CHAIN_R3, false);
    _player->learnSpell(PROF_CHAIN_R4, false);

    ASSERT_EQ(SpellRankPacketCapture::Records.size(), 4u);
    EXPECT_EQ(SpellRankPacketCapture::Records[0].Opcode, SMSG_LEARNED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[0].SpellId, PROF_CHAIN_R1);
    EXPECT_EQ(SpellRankPacketCapture::Records[1].Opcode, SMSG_SUPERCEDED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[1].SpellId, PROF_CHAIN_R1);
    EXPECT_EQ(SpellRankPacketCapture::Records[1].NewSpellId, PROF_CHAIN_R2);
    EXPECT_EQ(SpellRankPacketCapture::Records[2].Opcode, SMSG_SUPERCEDED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[2].SpellId, PROF_CHAIN_R2);
    EXPECT_EQ(SpellRankPacketCapture::Records[2].NewSpellId, PROF_CHAIN_R3);
    EXPECT_EQ(SpellRankPacketCapture::Records[3].Opcode, SMSG_SUPERCEDED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[3].SpellId, PROF_CHAIN_R3);
    EXPECT_EQ(SpellRankPacketCapture::Records[3].NewSpellId, PROF_CHAIN_R4);
    ASSERT_TRUE(_player->HasSkill(TEST_PROF_SKILL_ID));

    SpellRankPacketCapture::Records.clear();
    _player->SetSkill(TEST_PROF_SKILL_ID, 0, 0, 0);

    // Dropping the profession removes only the active top rank on the client, leaving zero ranks known.
    ASSERT_EQ(SpellRankPacketCapture::Records.size(), 1u);
    EXPECT_EQ(SpellRankPacketCapture::Records[0].Opcode, SMSG_REMOVED_SPELL);
    EXPECT_EQ(SpellRankPacketCapture::Records[0].SpellId, PROF_CHAIN_R4);
    EXPECT_FALSE(_player->HasSkill(TEST_PROF_SKILL_ID));
    EXPECT_FALSE(_player->HasSpell(PROF_CHAIN_R1));
    EXPECT_FALSE(_player->HasSpell(PROF_CHAIN_R2));
    EXPECT_FALSE(_player->HasSpell(PROF_CHAIN_R3));
    EXPECT_FALSE(_player->HasSpell(PROF_CHAIN_R4));
}
