/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers before IntegrationTestFixture.h: its `using namespace testing` clashes with Field/Optional
#include "DBCStores.h"
#include "DBCStructure.h"
#include "GameTime.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "UpdateFields.h"
#include "Util.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_RUNE_COST_FROST_ID = 99401;
constexpr uint32 TEST_RUNE_COST_BLOOD_ID = 99402;
constexpr uint32 TEST_FROST_SPELL_ID = 99411;
constexpr uint32 TEST_BLOOD_SPELL_ID = 99412;
constexpr uint32 TEST_COST_MOD_AURA_ID = 99413;
constexpr uint32 TEST_SPELL_FAMILY_FLAG = 0x1;

class RuneAndComboPacketCapture : public ServerScript
{
public:
    RuneAndComboPacketCapture()
        : ServerScript("RuneAndComboPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_RESYNC_RUNES || opcode == SMSG_CONVERT_RUNE ||
            opcode == SMSG_SPELL_GO || opcode == SMSG_UPDATE_COMBO_POINTS)
            Packets.push_back(packet);
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new RuneAndComboPacketCapture();

        Session = session;
        Packets.clear();
    }

    static void Stop()
    {
        Session = nullptr;
        Packets.clear();
    }

    inline static RuneAndComboPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Packets;
};

struct SpellGoRuneData
{
    uint8 Before = 0;
    uint8 After = 0;
    std::vector<uint8> Passed;
};

SpellGoRuneData ReadSpellGoRunes(WorldPacket packet)
{
    ObjectGuid castItem;
    ObjectGuid caster;
    uint8 castCount = 0;
    uint32 spellId = 0;
    uint32 castFlags = 0;
    uint32 timestamp = 0;
    uint8 hitCount = 0;
    uint8 missCount = 0;
    uint32 targetMask = 0;

    packet >> castItem.ReadAsPacked() >> caster.ReadAsPacked() >> castCount >> spellId >> castFlags >> timestamp;
    packet >> hitCount;
    for (uint8 i = 0; i < hitCount; ++i)
    {
        uint64 guid = 0;
        packet >> guid;
    }

    packet >> missCount;
    for (uint8 i = 0; i < missCount; ++i)
    {
        uint64 guid = 0;
        uint8 reason = 0;
        packet >> guid >> reason;
        if (reason == SPELL_MISS_REFLECT)
        {
            uint8 reflect = 0;
            packet >> reflect;
        }
    }

    packet >> targetMask;
    if (castFlags & CAST_FLAG_POWER_LEFT_SELF)
    {
        uint32 power = 0;
        packet >> power;
    }

    SpellGoRuneData result;
    if (castFlags & CAST_FLAG_RUNE_LIST)
    {
        packet >> result.Before >> result.After;
        for (uint8 i = 0; i < MAX_RUNES; ++i)
        {
            uint8 const mask = 1 << i;
            if ((result.Before & mask) && !(result.After & mask))
            {
                uint8 passed = 0;
                packet >> passed;
                result.Passed.push_back(passed);
            }
        }
    }

    return result;
}

class RuneAndComboSyncTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();

        _frostCost = new SpellRuneCostEntry();
        _frostCost->ID = TEST_RUNE_COST_FROST_ID;
        _frostCost->RuneCost[RUNE_BLOOD] = 0;
        _frostCost->RuneCost[RUNE_UNHOLY] = 0;
        _frostCost->RuneCost[RUNE_FROST] = 1;
        _frostCost->runePowerGain = 100;
        sSpellRuneCostStore.SetEntry(TEST_RUNE_COST_FROST_ID, _frostCost);

        _bloodCost = new SpellRuneCostEntry();
        _bloodCost->ID = TEST_RUNE_COST_BLOOD_ID;
        _bloodCost->RuneCost[RUNE_BLOOD] = 1;
        _bloodCost->RuneCost[RUNE_UNHOLY] = 0;
        _bloodCost->RuneCost[RUNE_FROST] = 0;
        _bloodCost->runePowerGain = 100;
        sSpellRuneCostStore.SetEntry(TEST_RUNE_COST_BLOOD_ID, _bloodCost);

        _frostSpell = SpellInfoBuilder()
            .WithId(TEST_FROST_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_FROST)
            .WithSpellFamilyName(SPELLFAMILY_DEATHKNIGHT)
            .WithSpellFamilyFlags(TEST_SPELL_FAMILY_FLAG)
            .Build();
        _frostSpell->PowerType = POWER_RUNE;
        _frostSpell->RuneCostID = TEST_RUNE_COST_FROST_ID;
        sSpellMgr->SetSpellInfoForTest(TEST_FROST_SPELL_ID, _frostSpell);

        _bloodSpell = SpellInfoBuilder()
            .WithId(TEST_BLOOD_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_FROST | SPELL_SCHOOL_MASK_SHADOW)
            .WithSpellFamilyName(SPELLFAMILY_DEATHKNIGHT)
            .WithSpellFamilyFlags(TEST_SPELL_FAMILY_FLAG)
            .Build();
        _bloodSpell->PowerType = POWER_RUNE;
        _bloodSpell->RuneCostID = TEST_RUNE_COST_BLOOD_ID;
        sSpellMgr->SetSpellInfoForTest(TEST_BLOOD_SPELL_ID, _bloodSpell);

        _costModAura = SpellInfoBuilder()
            .WithId(TEST_COST_MOD_AURA_ID)
            .WithSpellFamilyName(SPELLFAMILY_DEATHKNIGHT)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_ADD_FLAT_MODIFIER)
            .WithEffectBasePoints(EFFECT_0, -51)
            .WithEffectMiscValue(EFFECT_0, SPELLMOD_COST)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .Build();
        _costModAura->Effects[EFFECT_0].DieSides = 1;
        _costModAura->Effects[EFFECT_0].SpellClassMask = flag96(TEST_SPELL_FAMILY_FLAG);
        sSpellMgr->SetSpellInfoForTest(TEST_COST_MOD_AURA_ID, _costModAura);

        _dk = CreateClassPlayer(1, "DeathKnight", CLASS_DEATH_KNIGHT);
        _dk->InitRunes();
        _dk->setPowerType(POWER_RUNIC_POWER);
        _dk->SetMaxPower(POWER_RUNIC_POWER, 1000);
        _dk->SetPower(POWER_RUNIC_POWER, 0);
        RuneAndComboPacketCapture::Start(_dk->GetSession());
    }

    void TearDown() override
    {
        RuneAndComboPacketCapture::Stop();
        _dk->RemoveAura(TEST_COST_MOD_AURA_ID);
        for (TestPlayer* player : _socialPlayers)
            player->SetSocialForTest(nullptr);

        _socialPlayers.clear();
        sSpellMgr->SetSpellInfoForTest(TEST_FROST_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_BLOOD_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_COST_MOD_AURA_ID, nullptr);
        sSpellRuneCostStore.SetEntry(TEST_RUNE_COST_FROST_ID, nullptr);
        sSpellRuneCostStore.SetEntry(TEST_RUNE_COST_BLOOD_ID, nullptr);
        _frostCost = nullptr;
        _bloodCost = nullptr;
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateClassPlayer(ObjectGuid::LowType guidLow, std::string const& name, uint8 classId)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, classId);
        player->SetSocialForTest(&_social);
        _socialPlayers.push_back(player);
        for (uint8 i = 0; i < MAX_SPELL_SCHOOL; ++i)
        {
            player->SetInt32Value(static_cast<uint16>(UNIT_FIELD_POWER_COST_MODIFIER) + i, 0);
            player->SetFloatValue(static_cast<uint16>(UNIT_FIELD_POWER_COST_MULTIPLIER) + i, 0.0f);
        }

        return player;
    }

    void ApplyFlatCostModAura()
    {
        ASSERT_NE(_dk->AddAura(TEST_COST_MOD_AURA_ID, _dk), nullptr);
    }

    void PutAllRunesOnCooldown(uint32 cooldownMs)
    {
        for (uint8 i = 0; i < MAX_RUNES; ++i)
            _dk->SetRuneCooldown(i, cooldownMs);
    }

    void ResetAllRunesReady()
    {
        for (uint8 i = 0; i < MAX_RUNES; ++i)
            _dk->SetRuneCooldown(i, 0);
    }

    void CastRuneSpell(SpellInfo const* spellInfo, bool didHit = true)
    {
        Spell spell(_dk, spellInfo, TRIGGERED_NONE);
        spell.TakeRunePower(didHit);
        spell.SendSpellGo();
    }

    TestPlayer* Dk() const { return _dk; }
    SpellInfo* FrostSpell() const { return _frostSpell; }
    SpellInfo* BloodSpell() const { return _bloodSpell; }

private:
    PlayerSocial _social;
    std::vector<TestPlayer*> _socialPlayers;
    TestPlayer* _dk = nullptr;
    SpellRuneCostEntry* _frostCost = nullptr;
    SpellRuneCostEntry* _bloodCost = nullptr;
    SpellInfo* _frostSpell = nullptr;
    SpellInfo* _bloodSpell = nullptr;
    SpellInfo* _costModAura = nullptr;
};
}

TEST_F(RuneAndComboSyncTest, PowerCostMultiplierZeroMakesRuneSpellFreeAndKeepsRunicPowerGain)
{
    Dk()->SetFloatValue(static_cast<uint16>(UNIT_FIELD_POWER_COST_MULTIPLIER) + SPELL_SCHOOL_FROST, -1.0f);

    PutAllRunesOnCooldown(5000);
    Spell checkSpell(Dk(), FrostSpell(), TRIGGERED_NONE);
    EXPECT_EQ(checkSpell.CheckRuneCost(TEST_RUNE_COST_FROST_ID), SPELL_CAST_OK);

    ResetAllRunesReady();
    Dk()->SetPower(POWER_RUNIC_POWER, 0);
    RuneAndComboPacketCapture::Packets.clear();
    CastRuneSpell(FrostSpell(), true);

    EXPECT_EQ(Dk()->GetRunesState(), 0x3Fu);
    for (uint8 i = 0; i < MAX_RUNES; ++i)
        EXPECT_EQ(Dk()->GetRuneCooldown(i), 0u);

    EXPECT_EQ(Dk()->GetPower(POWER_RUNIC_POWER), 100u);

    std::vector<WorldPacket> spellGoPackets;
    for (WorldPacket const& pkt : RuneAndComboPacketCapture::Packets)
        if (pkt.GetOpcode() == SMSG_SPELL_GO)
            spellGoPackets.push_back(pkt);

    ASSERT_EQ(spellGoPackets.size(), 1u);
    SpellGoRuneData const goRunes = ReadSpellGoRunes(spellGoPackets[0]);
    EXPECT_EQ(goRunes.Before, 0x3Fu);
    EXPECT_EQ(goRunes.After, 0x3Fu);
    EXPECT_TRUE(goRunes.Passed.empty());

    // A miss under -100% power cost must not apply RUNE_MISS_COOLDOWN or grant runic power
    Dk()->SetPower(POWER_RUNIC_POWER, 0);
    CastRuneSpell(FrostSpell(), false);
    EXPECT_EQ(Dk()->GetRunesState(), 0x3Fu);
    EXPECT_EQ(Dk()->GetPower(POWER_RUNIC_POWER), 0u);
}

TEST_F(RuneAndComboSyncTest, PowerCostModifierAndMultiplierScaleAndPickMinimumSchool)
{
    // Multi-school spell (Frost | Shadow): -100 flat modifier on Shadow alone makes cost 0
    Dk()->SetInt32Value(static_cast<uint16>(UNIT_FIELD_POWER_COST_MODIFIER) + SPELL_SCHOOL_SHADOW, -100);
    PutAllRunesOnCooldown(5000);
    Spell freeCheck(Dk(), BloodSpell(), TRIGGERED_NONE);
    EXPECT_EQ(freeCheck.CheckRuneCost(TEST_RUNE_COST_BLOOD_ID), SPELL_CAST_OK);

    // Below zero the runes cost the full amount again
    Dk()->SetInt32Value(static_cast<uint16>(UNIT_FIELD_POWER_COST_MODIFIER) + SPELL_SCHOOL_SHADOW, -500);
    Spell negativeCheck(Dk(), BloodSpell(), TRIGGERED_NONE);
    EXPECT_EQ(negativeCheck.CheckRuneCost(TEST_RUNE_COST_BLOOD_ID), SPELL_FAILED_NO_POWER);

    // Reset Shadow modifier; +100% multiplier on both Frost and Shadow doubles 1-Blood cost to 2 Blood runes
    Dk()->SetInt32Value(static_cast<uint16>(UNIT_FIELD_POWER_COST_MODIFIER) + SPELL_SCHOOL_SHADOW, 0);
    Dk()->SetFloatValue(static_cast<uint16>(UNIT_FIELD_POWER_COST_MULTIPLIER) + SPELL_SCHOOL_FROST, 1.0f);
    Dk()->SetFloatValue(static_cast<uint16>(UNIT_FIELD_POWER_COST_MULTIPLIER) + SPELL_SCHOOL_SHADOW, 1.0f);

    ResetAllRunesReady();
    Dk()->SetRuneCooldown(1, 5000);
    Spell oneBloodCheck(Dk(), BloodSpell(), TRIGGERED_NONE);
    EXPECT_EQ(oneBloodCheck.CheckRuneCost(TEST_RUNE_COST_BLOOD_ID), SPELL_FAILED_NO_POWER);

    Dk()->SetRuneCooldown(1, 0);
    Spell twoBloodCheck(Dk(), BloodSpell(), TRIGGERED_NONE);
    EXPECT_EQ(twoBloodCheck.CheckRuneCost(TEST_RUNE_COST_BLOOD_ID), SPELL_CAST_OK);

    twoBloodCheck.TakeRunePower(true);
    EXPECT_GT(Dk()->GetRuneCooldown(0), 0u);
    EXPECT_GT(Dk()->GetRuneCooldown(1), 0u);

    // -50% school multiplier plus -50 flat SPELLMOD_COST drops percent to 0 (free)
    Dk()->SetFloatValue(static_cast<uint16>(UNIT_FIELD_POWER_COST_MULTIPLIER) + SPELL_SCHOOL_FROST, -0.5f);
    Dk()->SetFloatValue(static_cast<uint16>(UNIT_FIELD_POWER_COST_MULTIPLIER) + SPELL_SCHOOL_SHADOW, -0.5f);
    ApplyFlatCostModAura();
    PutAllRunesOnCooldown(5000);
    Spell combinedCheck(Dk(), BloodSpell(), TRIGGERED_NONE);
    EXPECT_EQ(combinedCheck.CheckRuneCost(TEST_RUNE_COST_BLOOD_ID), SPELL_CAST_OK);
}

TEST_F(RuneAndComboSyncTest, WorldEntryResyncsDeathKnightRunesAndConvertedRunesInOrder)
{
    Dk()->SetCurrentRune(0, RUNE_DEATH);
    Dk()->SetRuneCooldown(2, 5000);
    Dk()->SetRuneCooldown(4, 2500);

    RuneAndComboPacketCapture::Packets.clear();
    Dk()->SendInitialPacketsAfterAddToMap();

    std::size_t resyncIdx = RuneAndComboPacketCapture::Packets.size();
    std::size_t convertIdx = RuneAndComboPacketCapture::Packets.size();
    uint32 resyncCount = 0;
    uint32 convertCount = 0;
    for (std::size_t i = 0; i < RuneAndComboPacketCapture::Packets.size(); ++i)
    {
        uint16 const opcode = RuneAndComboPacketCapture::Packets[i].GetOpcode();
        if (opcode == SMSG_RESYNC_RUNES)
        {
            resyncIdx = i;
            ++resyncCount;
        }
        else if (opcode == SMSG_CONVERT_RUNE)
        {
            convertIdx = i;
            ++convertCount;
        }
    }

    ASSERT_EQ(resyncCount, 1u);
    ASSERT_EQ(convertCount, 1u);
    EXPECT_LT(resyncIdx, convertIdx);

    WorldPacket resync = RuneAndComboPacketCapture::Packets[resyncIdx];
    uint32 count = 0;
    resync >> count;
    ASSERT_EQ(count, uint32(MAX_RUNES));

    uint8 expectedTypes[MAX_RUNES] = { RUNE_DEATH, RUNE_BLOOD, RUNE_UNHOLY, RUNE_UNHOLY, RUNE_FROST, RUNE_FROST };
    uint8 expectedPassed[MAX_RUNES] = { 255, 255, 127, 255, 191, 255 };
    for (uint8 i = 0; i < MAX_RUNES; ++i)
    {
        uint8 type = 0;
        uint8 passed = 0;
        resync >> type >> passed;
        EXPECT_EQ(type, expectedTypes[i]);
        EXPECT_EQ(passed, expectedPassed[i]);
    }

    WorldPacket convert = RuneAndComboPacketCapture::Packets[convertIdx];
    uint8 slot = 0;
    uint8 newType = 0;
    convert >> slot >> newType;
    EXPECT_EQ(slot, 0u);
    EXPECT_EQ(newType, uint8(RUNE_DEATH));

    // All runes ready: only the death rune is sent, a resync would mark the ready runes as recharging
    ResetAllRunesReady();
    RuneAndComboPacketCapture::Packets.clear();
    Dk()->SendInitialPacketsAfterAddToMap();
    convertCount = 0;
    for (WorldPacket const& pkt : RuneAndComboPacketCapture::Packets)
    {
        EXPECT_NE(pkt.GetOpcode(), SMSG_RESYNC_RUNES);
        convertCount += pkt.GetOpcode() == SMSG_CONVERT_RUNE;
    }

    EXPECT_EQ(convertCount, 1u);

    // Normal entry for non-Death Knight classes sends neither packet
    TestPlayer* rogue = CreateClassPlayer(2, "Rogue", CLASS_ROGUE);
    RuneAndComboPacketCapture::Start(rogue->GetSession());
    rogue->SendInitialPacketsAfterAddToMap();
    for (WorldPacket const& pkt : RuneAndComboPacketCapture::Packets)
    {
        EXPECT_NE(pkt.GetOpcode(), SMSG_RESYNC_RUNES);
        EXPECT_NE(pkt.GetOpcode(), SMSG_CONVERT_RUNE);
    }
}

TEST_F(RuneAndComboSyncTest, InWorldReconnectResendsComboPointsOnlyWhenNonZero)
{
    TestPlayer* rogue = CreateClassPlayer(3, "ComboRogue", CLASS_ROGUE);
    TestCreature* target = CreateTestCreature(10, 1001, TEST_FACTION_HOSTILE_TO_ALL);
    rogue->AddComboPoints(target, 3);

    RuneAndComboPacketCapture::Start(rogue->GetSession());
    rogue->GetSession()->HandlePlayerLoginToCharInWorld(rogue);

    std::vector<WorldPacket> comboPackets;
    for (WorldPacket const& pkt : RuneAndComboPacketCapture::Packets)
        if (pkt.GetOpcode() == SMSG_UPDATE_COMBO_POINTS)
            comboPackets.push_back(pkt);

    ASSERT_EQ(comboPackets.size(), 1u);
    ObjectGuid targetGuid;
    uint8 points = 0;
    comboPackets[0] >> targetGuid.ReadAsPacked() >> points;
    EXPECT_EQ(targetGuid, target->GetGUID());
    EXPECT_EQ(points, 3u);

    // Reconnecting with 0 combo points sends no SMSG_UPDATE_COMBO_POINTS
    rogue->ClearComboPoints();
    RuneAndComboPacketCapture::Packets.clear();
    rogue->GetSession()->HandlePlayerLoginToCharInWorld(rogue);

    for (WorldPacket const& pkt : RuneAndComboPacketCapture::Packets)
        EXPECT_NE(pkt.GetOpcode(), SMSG_UPDATE_COMBO_POINTS);
}
