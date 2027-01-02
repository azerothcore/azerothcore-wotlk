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
#include "DatabaseEnvFwd.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <array>
#include <vector>

namespace
{
constexpr uint32 TEST_ACTION_SPELL_A = 99601;
constexpr uint32 TEST_ACTION_SPELL_B = 99602;

struct CapturedActionButtonsPacket
{
    uint8 State = 0;
    std::array<uint32, MAX_ACTION_BUTTONS> Slots{};
};

class ActionButtonsPacketCapture : public ServerScript
{
public:
    ActionButtonsPacketCapture() : ServerScript("ActionButtonsPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_ACTION_BUTTONS)
            return;

        WorldPacket copy(packet);
        CapturedActionButtonsPacket parsed;
        copy >> parsed.State;
        if (parsed.State != 2)
        {
            for (uint8 i = 0; i < MAX_ACTION_BUTTONS; ++i)
                copy >> parsed.Slots[i];
        }

        Packets.push_back(parsed);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ActionButtonsPacketCapture();
    }

    inline static ActionButtonsPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<CapturedActionButtonsPacket> Packets;
};

class ActionButtonsTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void LearnActiveSpellForTest(uint32 spellId)
    {
        auto* spell = new PlayerSpell();
        spell->State = PLAYERSPELL_UNCHANGED;
        spell->Active = true;
        spell->specMask = SPEC_MASK_ALL;
        GetSpellMap()[spellId] = spell;
    }
};

SpellEntry* MakeActionTestSpellEntry(uint32 id)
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

class PlayerActionButtonsSpecTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        for (uint32 id : { TEST_ACTION_SPELL_A, TEST_ACTION_SPELL_B })
        {
            SpellEntry* entry = MakeActionTestSpellEntry(id);
            sSpellStore.SetEntry(id, entry);
            sSpellMgr->SetSpellInfoForTest(id, new SpellInfo(entry));
        }
    }

    static void TearDownTestSuite()
    {
        for (uint32 id : { TEST_ACTION_SPELL_A, TEST_ACTION_SPELL_B })
        {
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
            sSpellStore.SetEntry(id, nullptr);
        }
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ActionButtonsPacketCapture::EnsureRegistered();

        auto* session = new WorldSession(1, "ActionSpecTester", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        _tester = new ActionButtonsTestPlayer(session);
        _tester->ForceInitValues(1);
        session->SetPlayer(_tester);
        _tester->SetSession(session);
        _tester->SetMap(GetTestMap());
        _tester->AddToWorld();
        _tester->SetSpecsCount(2);
        _tester->SetActiveSpec(0);
        _tester->LearnActiveSpellForTest(TEST_ACTION_SPELL_A);
        _tester->LearnActiveSpellForTest(TEST_ACTION_SPELL_B);

        ActionButtonsPacketCapture::Session = session;
        ActionButtonsPacketCapture::Packets.clear();
    }

    void TearDown() override
    {
        ActionButtonsPacketCapture::Session = nullptr;
        ActionButtonsPacketCapture::Packets.clear();
        _tester->RemoveFromWorld();
        _tester->GetSession()->SetPlayer(nullptr);
        IntegrationTestFixture::TearDown();
    }

    ActionButtonsTestPlayer* GetTester() const { return _tester; }

private:
    ActionButtonsTestPlayer* _tester = nullptr;
};
}

TEST_F(PlayerActionButtonsSpecTest, LoadActionsWithEmptyResultClearsStaleButtonsAndSendsZeros)
{
    ActionButtonsTestPlayer* player = GetTester();
    ActionButton* existing = player->addActionButton(0, TEST_ACTION_SPELL_A, ACTION_BUTTON_SPELL);
    ASSERT_NE(existing, nullptr);
    existing->uState = ACTIONBUTTON_UNCHANGED;

    player->LoadActions(PreparedQueryResult(nullptr));

    EXPECT_EQ(player->GetActionButton(0), nullptr);
    ASSERT_EQ(ActionButtonsPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(ActionButtonsPacketCapture::Packets[0].State, 1u);
    EXPECT_EQ(ActionButtonsPacketCapture::Packets[0].Slots[0], 0u);
}

TEST_F(PlayerActionButtonsSpecTest, HandleLoadActionsSwitchSpecWithEmptyResultClearsStaleButtons)
{
    ActionButtonsTestPlayer* player = GetTester();
    ActionButton* existing = player->addActionButton(3, TEST_ACTION_SPELL_A, ACTION_BUTTON_SPELL);
    ASSERT_NE(existing, nullptr);
    existing->uState = ACTIONBUTTON_UNCHANGED;

    player->GetSession()->HandleLoadActionsSwitchSpec(PreparedQueryResult(nullptr));

    EXPECT_EQ(player->GetActionButton(3), nullptr);
    ASSERT_EQ(ActionButtonsPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(ActionButtonsPacketCapture::Packets[0].State, 1u);
    EXPECT_EQ(ActionButtonsPacketCapture::Packets[0].Slots[3], 0u);
}

TEST_F(PlayerActionButtonsSpecTest, AddingButtonOnPreviouslyUsedSlotAfterEmptySpecLoadMarksNew)
{
    ActionButtonsTestPlayer* player = GetTester();
    ActionButton* oldSpecButton = player->addActionButton(0, TEST_ACTION_SPELL_A, ACTION_BUTTON_SPELL);
    ASSERT_NE(oldSpecButton, nullptr);
    oldSpecButton->uState = ACTIONBUTTON_UNCHANGED;

    player->LoadActions(PreparedQueryResult(nullptr));

    ActionButton* newSpecButton = player->addActionButton(0, TEST_ACTION_SPELL_B, ACTION_BUTTON_SPELL);
    ASSERT_NE(newSpecButton, nullptr);
    EXPECT_EQ(newSpecButton->GetAction(), TEST_ACTION_SPELL_B);
    EXPECT_EQ(newSpecButton->uState, ACTIONBUTTON_NEW);
}
