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
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Opcodes.h"
#include "Player.h"
#include "QueryCallback.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <vector>

namespace
{
constexpr uint32 GLYPH_OLD_SPEC = 90101;
constexpr uint32 GLYPH_BOTH_SPECS = 90102;
constexpr uint32 GLYPH_NEW_SPEC = 90103;

uint32 GlyphSpell(uint32 glyphId)
{
    return glyphId + 100;
}

class GlyphTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void SetGlyphForSpec(uint8 spec, uint8 slot, uint32 glyphId)
    {
        m_Glyphs[spec][slot] = glyphId;
    }
};

class SpellListCapture : public ServerScript
{
public:
    SpellListCapture() : ServerScript("SpecGlyphSpellListCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        WorldPacket copy(packet);
        if (copy.GetOpcode() == SMSG_LEARNED_SPELL)
            Learned.push_back(copy.read<uint32>());
        else if (copy.GetOpcode() == SMSG_REMOVED_SPELL)
            Removed.push_back(copy.read<uint32>());
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SpellListCapture();
    }

    inline static SpellListCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint32> Learned;
    inline static std::vector<uint32> Removed;
};

class PlayerSpecGlyphTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        SpellListCapture::EnsureRegistered();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedOperations();

        for (uint32 glyphId : { GLYPH_OLD_SPEC, GLYPH_BOTH_SPECS, GLYPH_NEW_SPEC })
        {
            if (sGlyphPropertiesStore.LookupEntry(glyphId))
                continue;

            auto* glyph = new GlyphPropertiesEntry{};
            glyph->Id = glyphId;
            glyph->SpellId = GlyphSpell(glyphId);
            sGlyphPropertiesStore.SetEntry(glyphId, glyph);
        }

        auto* session = new WorldSession(1, "GlyphTester", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        Tester = new GlyphTestPlayer(session);
        Tester->ForceInitValues(1);
        session->SetPlayer(Tester);
        Tester->SetSession(session);
        Tester->SetMap(GetTestMap());
        Tester->AddToWorld();
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);
        Tester->SetSpecsCount(2);
        Tester->SetActiveSpec(0);
        Tester->SetGlyphForSpec(0, 0, GLYPH_OLD_SPEC);
        Tester->SetGlyphForSpec(0, 1, GLYPH_BOTH_SPECS);
        Tester->SetGlyphForSpec(1, 0, GLYPH_NEW_SPEC);
        Tester->SetGlyphForSpec(1, 2, GLYPH_BOTH_SPECS);

        SpellListCapture::Session = session;
        SpellListCapture::Learned.clear();
        SpellListCapture::Removed.clear();
    }

    void TearDown() override
    {
        SpellListCapture::Session = nullptr;
        DrainQueuedOperations();
        Tester->RemoveFromWorld();
        Tester->GetSession()->SetPlayer(nullptr);
        IntegrationTestFixture::TearDown();
    }

    static void DrainQueuedOperations()
    {
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
    }

    // The session and the player are leaked on purpose, like in the fixture
    GlyphTestPlayer* Tester = nullptr;
};
}

// The client picks the text of glyphed spells by the glyph spells it knows
TEST_F(PlayerSpecGlyphTest, SpecChangeRemovesGlyphSpellsOfTheOldSpec)
{
    Tester->ActivateSpec(1);

    ASSERT_EQ(Tester->GetActiveSpec(), 1);
    EXPECT_THAT(SpellListCapture::Removed, ElementsAre(GlyphSpell(GLYPH_OLD_SPEC)));
}

TEST_F(PlayerSpecGlyphTest, SpecChangeTeachesGlyphSpellsOfTheNewSpec)
{
    Tester->ActivateSpec(1);

    ASSERT_EQ(Tester->GetActiveSpec(), 1);
    EXPECT_THAT(SpellListCapture::Learned, ElementsAre(GlyphSpell(GLYPH_NEW_SPEC)));
}
