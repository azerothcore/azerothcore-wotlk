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
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

/*
 * A unit that comes into view in the middle of a cast or a channel: the client gets the cast bar from
 * SMSG_RESUME_CAST_BAR (packed caster, packed target, uint32 spell, uint32 time left, uint32 total time).
 */

namespace
{
    constexpr uint32 LONG_SPELL_ID    = 8690;
    constexpr uint8  CAST_COUNT       = 51;
    constexpr int32  TOTAL_TIME       = 10000;
    constexpr uint32 TIME_LEFT        = 6000;

    class CastBarCapture : public ServerScript
    {
    public:
        CastBarCapture() : ServerScript("CastBarCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            if (session == Session)
                Sent.push_back(packet);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new CastBarCapture();
        }

        inline static CastBarCapture* Instance = nullptr;
        inline static WorldSession* Session = nullptr; // the viewer's
        inline static std::vector<WorldPacket> Sent;
    };

    class ResumeCastBarTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            GameTime::UpdateGameTimers(); // no school counts as locked
            CastBarCapture::EnsureRegistered();

            CastTime.CastTime = TOTAL_TIME;
            Duration.Duration[0] = Duration.Duration[1] = Duration.Duration[2] = TOTAL_TIME;

            Info = SpellInfoBuilder()
                .WithId(LONG_SPELL_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
                .BuildUnique();
            Info->Effects[EFFECT_0].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_CASTER);

            Caster = CreateTestPlayer(9801, "Barcaster");
            Viewer = CreateTestPlayer(9802, "Barviewer");
            for (TestPlayer* player : { Caster, Viewer })
            {
                player->SetMaxHealth(5000);
                player->SetHealth(5000);
                ObjectAccessor::AddObject<Player>(player);
            }

            CastBarCapture::Session = Viewer->GetSession();
            CastBarCapture::Sent.clear();
        }

        void TearDown() override
        {
            sSpellStore.SetEntry(LONG_SPELL_ID, nullptr);
            CastBarCapture::Session = nullptr;
            CastBarCapture::Sent.clear();
            for (TestPlayer* player : { Caster, Viewer })
            {
                player->GetObjectVisibilityContainer().CleanVisibilityReferences();
                ObjectAccessor::RemoveObject<Player>(player);
                player->m_Events.KillAllEvents(true);
            }

            IntegrationTestFixture::TearDown();
        }

        // Starts the cast (or the channel) out of the viewer's sight and lets it run until TIME_LEFT
        void StartCast(uint32 attributesEx = 0)
        {
            Info->AttributesEx = attributesEx;
            if (Info->IsChanneled())
                Info->DurationEntry = &Duration;
            else
                Info->CastTimeEntry = &CastTime;

            SpellCastTargets targets;
            targets.SetUnitTarget(Caster);
            Running = new Spell(Caster, Info.get(), TRIGGERED_NONE);
            Running->m_cast_count = CAST_COUNT;
            ASSERT_EQ(Running->prepare(&targets), SPELL_CAST_OK);
            Caster->m_Events.Update(1);
            Running->update(Running->GetCastTimeRemaining() - TIME_LEFT);
            ASSERT_EQ(Running->GetCastTimeRemaining(), int32(TIME_LEFT));
            ASSERT_TRUE(CastBarCapture::Sent.empty());
        }

        void ComeIntoView()
        {
            Viewer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Caster);
            Viewer->GetInitialVisiblePackets(Caster);
        }

        static std::vector<uint16> SentOpcodes()
        {
            std::vector<uint16> opcodes;
            for (WorldPacket const& packet : CastBarCapture::Sent)
                opcodes.push_back(packet.GetOpcode());

            return opcodes;
        }

        void ExpectResumed(WorldPacket packet) const
        {
            ObjectGuid caster;
            ObjectGuid target;
            ASSERT_EQ(packet.GetOpcode(), SMSG_RESUME_CAST_BAR);
            packet >> caster.ReadAsPacked();
            packet >> target.ReadAsPacked();
            EXPECT_EQ(caster, Caster->GetGUID());
            EXPECT_EQ(packet.read<uint32>(), LONG_SPELL_ID);
            EXPECT_EQ(packet.read<uint32>(), TIME_LEFT);
            EXPECT_EQ(packet.read<uint32>(), uint32(TOTAL_TIME));
            EXPECT_EQ(packet.rpos(), packet.size());
        }

        SpellCastTimesEntry CastTime = {};
        SpellDurationEntry Duration = {};
        std::unique_ptr<SpellInfo> Info;
        TestPlayer* Caster = nullptr;
        TestPlayer* Viewer = nullptr;
        Spell* Running = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(ResumeCastBarTest, CastIsResumed)
{
    StartCast();
    ComeIntoView();

    ASSERT_EQ(CastBarCapture::Sent.size(), 1u);
    ExpectResumed(CastBarCapture::Sent.front());
}

TEST_F(ResumeCastBarTest, ChannelIsResumed)
{
    StartCast(SPELL_ATTR1_IS_CHANNELED);
    ComeIntoView();

    ASSERT_EQ(CastBarCapture::Sent.size(), 1u);
    ExpectResumed(CastBarCapture::Sent.front());
}

// The client would resume a channel of the second type as a cast, so it gets the start and the time left
TEST_F(ResumeCastBarTest, SelfChannelIsStartedAndUpdated)
{
    StartCast(SPELL_ATTR1_IS_SELF_CHANNELED);
    ComeIntoView();

    ASSERT_EQ(SentOpcodes(), (std::vector<uint16>{ MSG_CHANNEL_START, MSG_CHANNEL_UPDATE }));

    ObjectGuid caster;
    WorldPacket& start = CastBarCapture::Sent[0];
    start >> caster.ReadAsPacked();
    EXPECT_EQ(caster, Caster->GetGUID());
    EXPECT_EQ(start.read<uint32>(), LONG_SPELL_ID);
    EXPECT_EQ(start.read<uint32>(), uint32(TOTAL_TIME));
    EXPECT_EQ(start.rpos(), start.size());

    WorldPacket& update = CastBarCapture::Sent[1];
    update >> caster.ReadAsPacked();
    EXPECT_EQ(caster, Caster->GetGUID());
    EXPECT_EQ(update.read<uint32>(), TIME_LEFT);
    EXPECT_EQ(update.rpos(), update.size());
}

// The client hides the bar of these spells when it sees the cast start, but not when it is told to resume it
TEST_F(ResumeCastBarTest, HiddenCastIsOnlyResumedWhenTheBarIsForced)
{
    StartCast();

    for (uint32 attribute : { SPELL_ATTR0_USES_RANGED_SLOT, SPELL_ATTR0_DO_NOT_DISPLAY, SPELL_ATTR0_DO_NOT_LOG })
    {
        Info->Attributes = attribute;
        Info->AttributesEx4 = 0;
        ComeIntoView();
        EXPECT_TRUE(CastBarCapture::Sent.empty()) << "attribute " << attribute;

        Info->AttributesEx4 = SPELL_ATTR4_FORCE_DISPLAY_CASTBAR;
        ComeIntoView();
        EXPECT_EQ(CastBarCapture::Sent.size(), 1u) << "attribute " << attribute;
        CastBarCapture::Sent.clear();
    }

    Info->Attributes = 0;
    Info->AttributesEx4 = SPELL_ATTR4_NO_CAST_LOG;
    ComeIntoView();
    EXPECT_TRUE(CastBarCapture::Sent.empty());
}

// The client doesn't know the spell corrections of the server: the attributes in the client's data decide
TEST_F(ResumeCastBarTest, SpellCorrectionDoesNotHideTheBar)
{
    SpellEntry* entry = new SpellEntry();
    entry->Id = LONG_SPELL_ID;
    sSpellStore.SetEntry(LONG_SPELL_ID, entry); // the store deletes it

    StartCast();
    Info->Attributes = SPELL_ATTR0_USES_RANGED_SLOT;
    Info->AttributesEx4 = SPELL_ATTR4_NO_CAST_LOG;
    ComeIntoView();
    EXPECT_EQ(CastBarCapture::Sent.size(), 1u);

    CastBarCapture::Sent.clear();
    entry->AttributesEx4 = SPELL_ATTR4_NO_CAST_LOG;
    Info->Attributes = 0;
    Info->AttributesEx4 = 0;
    ComeIntoView();
    EXPECT_TRUE(CastBarCapture::Sent.empty());
}

TEST_F(ResumeCastBarTest, HiddenChannelBarIsNotResumed)
{
    StartCast(SPELL_ATTR1_IS_CHANNELED);

    Info->AttributesEx3 = SPELL_ATTR3_HIDE_CHANNEL_BAR;
    ComeIntoView();
    EXPECT_TRUE(CastBarCapture::Sent.empty());

    Info->AttributesEx3 = 0;
    ComeIntoView();
    EXPECT_EQ(CastBarCapture::Sent.size(), 1u);
}

// A resumed bar has no cast count: the client only stops it for a failure whose cast count is 0
TEST_F(ResumeCastBarTest, InterruptStopsTheResumedBar)
{
    StartCast();
    ComeIntoView();
    CastBarCapture::Sent.clear();

    Caster->InterruptNonMeleeSpells(false);

    std::vector<uint8> castCounts;
    for (WorldPacket& packet : CastBarCapture::Sent)
    {
        if (packet.GetOpcode() != SMSG_SPELL_FAILED_OTHER)
            continue;

        ObjectGuid caster;
        packet >> caster.ReadAsPacked();
        EXPECT_EQ(caster, Caster->GetGUID());
        castCounts.push_back(packet.read<uint8>());
        EXPECT_EQ(packet.read<uint32>(), LONG_SPELL_ID);
        EXPECT_EQ(packet.read<uint8>(), uint8(SPELL_FAILED_INTERRUPTED));
        EXPECT_EQ(packet.rpos(), packet.size());
    }

    EXPECT_EQ(castCounts, (std::vector<uint8>{ CAST_COUNT, 0 }));
}

TEST_F(ResumeCastBarTest, InterruptOutOfViewIsNotSent)
{
    StartCast();
    ComeIntoView();
    ASSERT_EQ(CastBarCapture::Sent.size(), 1u);
    CastBarCapture::Sent.clear();

    Viewer->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(Caster);
    Caster->InterruptNonMeleeSpells(false);

    EXPECT_TRUE(CastBarCapture::Sent.empty());
}
