/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "CharmInfo.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellHistory.h"
#include "WorldPacket.h"
#include "WorldSession.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include <vector>

/**
 * @file CharmBarTest.cpp
 * @brief The bar of a possessed or charmed unit
 *
 * The client drops every pet cooldown it knows on SMSG_PET_SPELLS and takes the cooldowns, the reaction and the command
 * from that packet, so the possess and charm bars have to carry them as the normal pet bar does.
 */

namespace
{
constexpr uint32 COOLDOWN_SPELL_ID = 61684;
constexpr uint32 COOLDOWN_MS = 32000;

class CharmBarCapture : public ServerScript
{
public:
    CharmBarCapture() : ServerScript("CharmBarCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (Capturing && packet.GetOpcode() == SMSG_PET_SPELLS)
            Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CharmBarCapture();
    }

    inline static CharmBarCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Sent;
};

struct BarCooldown
{
    uint32 SpellId = 0;
    uint16 Category = 0;
    uint32 Cooldown = 0;
    uint32 CategoryCooldown = 0;
};

struct Bar
{
    uint64 Guid = 0;
    uint8 ReactState = 0;
    uint8 CommandState = 0;
    uint16 Flags = 0;
    std::vector<BarCooldown> Cooldowns;
};

class CharmBarTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharmBarCapture::EnsureRegistered();

        Controller = CreateTestPlayer(90711, "Controller");
        Charm = CreateTestCreature(90712, 90712, TEST_FACTION_HOSTILE_TO_MONSTERS);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Charm->GetGUID(), Charm);
        Charm->InitCharmInfo();

        CharmBarCapture::Sent.clear();
        CharmBarCapture::Capturing = true;
    }

    void TearDown() override
    {
        CharmBarCapture::Capturing = false;
        CharmBarCapture::Sent.clear();

        Controller->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
        GetTestMap()->GetObjectsStore().Remove<Creature>(Charm->GetGUID());
        IntegrationTestFixture::TearDown();
    }

    static Bar ReadBar()
    {
        Bar bar;
        EXPECT_EQ(CharmBarCapture::Sent.size(), 1u);
        if (CharmBarCapture::Sent.size() != 1)
            return bar;

        WorldPacket packet(CharmBarCapture::Sent.front());
        packet >> bar.Guid;
        packet.read_skip<uint16>();                         // family
        packet.read_skip<uint32>();                         // duration
        packet >> bar.ReactState >> bar.CommandState >> bar.Flags;
        for (uint32 i = 0; i < MAX_UNIT_ACTION_BAR_INDEX; ++i)
            packet.read_skip<uint32>();

        uint8 spells = 0;
        packet >> spells;
        for (uint8 i = 0; i < spells; ++i)
            packet.read_skip<uint32>();

        uint8 cooldowns = 0;
        packet >> cooldowns;
        for (uint8 i = 0; i < cooldowns; ++i)
        {
            BarCooldown cooldown;
            packet >> cooldown.SpellId >> cooldown.Category >> cooldown.Cooldown >> cooldown.CategoryCooldown;
            bar.Cooldowns.push_back(cooldown);
        }

        EXPECT_EQ(packet.rpos(), packet.size());
        return bar;
    }

    void ExpectCooldownOnBar(Bar const& bar) const
    {
        EXPECT_EQ(bar.Guid, Charm->GetGUID().GetRawValue());
        ASSERT_EQ(bar.Cooldowns.size(), 1u);
        EXPECT_EQ(bar.Cooldowns[0].SpellId, COOLDOWN_SPELL_ID);
        EXPECT_GT(bar.Cooldowns[0].Cooldown, 0u);
        EXPECT_LE(bar.Cooldowns[0].Cooldown, COOLDOWN_MS);
    }

    TestPlayer* Controller = nullptr;
    TestCreature* Charm = nullptr;
};
}

// Eyes of the Beast: the pet's running cooldowns stay on the possess bar
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, PossessBarCarriesCooldowns)
{
    Controller->SetGuidValue(UNIT_FIELD_CHARM, Charm->GetGUID());
    Charm->GetSpellHistory()->AddCooldown(COOLDOWN_SPELL_ID, 0, Milliseconds(COOLDOWN_MS));

    Controller->PossessSpellInitialize();

    ExpectCooldownOnBar(ReadBar());
}

// Eyes of the Beast: the pet keeps its reaction and command, and the possess bar shows them
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, PossessBarCarriesModes)
{
    Controller->SetGuidValue(UNIT_FIELD_CHARM, Charm->GetGUID());
    Charm->SetReactState(REACT_DEFENSIVE);
    Charm->GetCharmInfo()->SetCommandState(COMMAND_FOLLOW);

    Controller->PossessSpellInitialize();

    Bar const bar = ReadBar();
    EXPECT_EQ(bar.ReactState, uint8(REACT_DEFENSIVE));
    EXPECT_EQ(bar.CommandState, uint8(COMMAND_FOLLOW));
    EXPECT_EQ(bar.Flags, 0u);
}

// Charmed creatures and guardians such as Feral Spirit
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, CharmBarCarriesCooldowns)
{
    Controller->SetGuidValue(UNIT_FIELD_CHARM, Charm->GetGUID());
    Charm->GetSpellHistory()->AddCooldown(COOLDOWN_SPELL_ID, 0, Milliseconds(COOLDOWN_MS));

    Controller->CharmSpellInitialize();

    ExpectCooldownOnBar(ReadBar());
}

// A charmed player follows the charmer and keeps the reaction chosen on the bar
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, CharmedPlayerBarCarriesModes)
{
    TestPlayer* charmed = CreateTestPlayer(90713, "Charmed");
    ObjectAccessor::AddObject<Player>(charmed);
    charmed->InitCharmInfo();
    charmed->GetCharmInfo()->SetPlayerReactState(REACT_DEFENSIVE);
    Controller->SetGuidValue(UNIT_FIELD_CHARM, charmed->GetGUID());

    Controller->CharmSpellInitialize();

    Bar const bar = ReadBar();
    EXPECT_EQ(bar.Guid, charmed->GetGUID().GetRawValue());
    EXPECT_EQ(bar.ReactState, uint8(REACT_DEFENSIVE));
    EXPECT_EQ(bar.CommandState, uint8(COMMAND_FOLLOW));

    ObjectAccessor::RemoveObject<Player>(charmed);
}
