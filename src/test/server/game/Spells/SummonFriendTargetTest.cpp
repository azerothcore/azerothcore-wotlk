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
#include "ByteBuffer.h"
#include "Common.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestPlayer.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 SUMMON_FRIEND_SPELL_ID = 45927;
constexpr uint32 OTHER_CAST_SPELL_ID = 99920;
constexpr int32 SUMMON_FRIEND_CAST_MS = 10000;
constexpr int32 SHORT_CAST_MS = 300;

struct CapturedPacket
{
    WorldSession* Session = nullptr;
    uint16 Opcode = 0;
    std::vector<uint8> Data;
};

class SummonFriendPacketCapture : public ServerScript
{
public:
    SummonFriendPacketCapture() : ServerScript("SummonFriendPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Tracking)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_SUMMON_REQUEST && opcode != SMSG_CAST_FAILED)
            return;

        CapturedPacket cap;
        cap.Session = session;
        cap.Opcode = opcode;
        if (!packet.empty())
            cap.Data.assign(packet.contents(), packet.contents() + packet.size());

        Packets.push_back(std::move(cap));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SummonFriendPacketCapture();
    }

    inline static SummonFriendPacketCapture* Instance = nullptr;
    inline static bool Tracking = false;
    inline static std::vector<CapturedPacket> Packets;
};

class SummonTestPlayer : public TestPlayer
{
public:
    using TestPlayer::ProcessSpellQueue;
    using TestPlayer::TestPlayer;

    void LearnActiveSpellForTest(uint32 spellId)
    {
        auto* spell = new PlayerSpell();
        spell->State = PLAYERSPELL_UNCHANGED;
        spell->Active = true;
        spell->specMask = uint8(1u << GetActiveSpec());
        GetSpellMap()[spellId] = spell;
    }
};

class SummonFriendTargetTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        SummonFriendPacketCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(80));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_RECRUIT_A_FRIEND_BONUS_PLAYER_LEVEL))
            .WillByDefault(Return(60));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SPELL_QUEUE_ENABLED)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SPELL_QUEUE_WINDOW)).WillByDefault(Return(400));

        GameTime::UpdateGameTimers();

        _summonCastTime.ID = 7;
        _summonCastTime.CastTime = SUMMON_FRIEND_CAST_MS;
        _summonCastTime.MinCastTime = SUMMON_FRIEND_CAST_MS;

        _shortCastTime.ID = 99920;
        _shortCastTime.CastTime = SHORT_CAST_MS;
        _shortCastTime.MinCastTime = SHORT_CAST_MS;

        SummonFriend = SpellInfoBuilder()
            .WithId(SUMMON_FRIEND_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_SUMMON_RAF_FRIEND)
            .Build();
        SummonFriend->CastTimeEntry = &_summonCastTime;
        SummonFriend->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(SUMMON_FRIEND_SPELL_ID, SummonFriend);

        OtherCast = SpellInfoBuilder()
            .WithId(OTHER_CAST_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .Build();
        OtherCast->CastTimeEntry = &_shortCastTime;
        OtherCast->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(OTHER_CAST_SPELL_ID, OtherCast);

        Recruiter = CreateRafPlayer(9701, "Summoner", 9701, 0, true);
        Recruiter->SetLevel(60);
        Recruiter->LearnActiveSpellForTest(SUMMON_FRIEND_SPELL_ID);

        Recruit = CreateRafPlayer(9702, "FriendA", 9702, 9701, false);
        Recruit->SetLevel(50);

        OtherRecruit = CreateRafPlayer(9703, "FriendB", 9703, 9701, false);
        OtherRecruit->SetLevel(50);

        SummonFriendPacketCapture::Packets.clear();
        SummonFriendPacketCapture::Tracking = true;
    }

    void TearDown() override
    {
        SummonFriendPacketCapture::Tracking = false;
        SummonFriendPacketCapture::Packets.clear();

        for (SummonTestPlayer* player : _players)
        {
            player->InterruptNonMeleeSpells(true);
            player->m_Events.KillAllEvents(true);
            ObjectAccessor::RemoveObject<Player>(player);
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }
        _players.clear();

        IntegrationTestFixture::TearDown();

        sSpellMgr->SetSpellInfoForTest(SUMMON_FRIEND_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(OTHER_CAST_SPELL_ID, nullptr);
    }

    SummonTestPlayer* CreateRafPlayer(ObjectGuid::LowType guidLow, std::string const& name, uint32 accountId,
        uint32 recruiterId, bool isRecruiter)
    {
        auto* session = new WorldSession(accountId, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, recruiterId, isRecruiter, false, 0);
        session->InitRBACDataForTest();

        auto* player = new SummonTestPlayer(session);
        player->ForceInitValues(guidLow);
        player->SetName(name);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();
        ObjectAccessor::AddObject<Player>(player);
        _players.push_back(player);
        return player;
    }

    SpellCastResult StartSummonFriend(SummonTestPlayer* caster)
    {
        SpellCastTargets emptyTargets;
        auto* spell = new Spell(caster, SummonFriend, TRIGGERED_NONE);
        return spell->prepare(&emptyTargets);
    }

    static void FinishCast(SummonTestPlayer* caster, uint32 castTimeMs)
    {
        caster->m_Events.Update(1);
        caster->m_Events.Update(castTimeMs);
        caster->m_Events.Update(1);
    }

    static void SendCastSpellNoTarget(SummonTestPlayer* caster, uint8 castCount, uint32 spellId)
    {
        WorldPacket packet(CMSG_CAST_SPELL, 1 + 4 + 1 + 4);
        packet << castCount << spellId << uint8(0) << uint32(TARGET_FLAG_NONE);
        caster->GetSession()->HandleCastSpellOpcode(packet);
    }

    static std::vector<ObjectGuid> SummonRequestRecipients()
    {
        std::vector<ObjectGuid> recipients;
        for (CapturedPacket const& cap : SummonFriendPacketCapture::Packets)
            if (cap.Opcode == SMSG_SUMMON_REQUEST && cap.Session && cap.Session->GetPlayer())
                recipients.push_back(cap.Session->GetPlayer()->GetGUID());

        return recipients;
    }

    static std::vector<uint8> CastFailedReasonsFor(WorldSession const* session, uint32 spellId)
    {
        std::vector<uint8> reasons;
        for (CapturedPacket const& cap : SummonFriendPacketCapture::Packets)
        {
            if (cap.Opcode != SMSG_CAST_FAILED || cap.Session != session || cap.Data.size() < 6)
                continue;

            ByteBuffer buf;
            buf.append(cap.Data.data(), cap.Data.size());
            uint8 castCount = 0;
            uint32 failedSpell = 0;
            uint8 reason = 0;
            buf >> castCount >> failedSpell >> reason;
            if (failedSpell == spellId)
                reasons.push_back(reason);
        }

        return reasons;
    }

    SpellInfo* SummonFriend = nullptr;
    SpellInfo* OtherCast = nullptr;
    SummonTestPlayer* Recruiter = nullptr;
    SummonTestPlayer* Recruit = nullptr;
    SummonTestPlayer* OtherRecruit = nullptr;

private:
    SpellCastTimesEntry _summonCastTime{};
    SpellCastTimesEntry _shortCastTime{};
    std::vector<SummonTestPlayer*> _players;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(SummonFriendTargetTest, SummonFriendSurvivesClearedSelectionDuringCast)
{
    Recruiter->SetSelection(Recruit->GetGUID());
    ASSERT_EQ(StartSummonFriend(Recruiter), SPELL_CAST_OK);

    Recruiter->SetSelection(ObjectGuid::Empty);
    FinishCast(Recruiter, SUMMON_FRIEND_CAST_MS);

    std::vector<ObjectGuid> recipients = SummonRequestRecipients();
    ASSERT_EQ(recipients.size(), 1u);
    EXPECT_EQ(recipients[0], Recruit->GetGUID());
    EXPECT_GT(Recruit->GetMovementMgr().GetSummonExpireTimer(), 0);
    EXPECT_TRUE(CastFailedReasonsFor(Recruiter->GetSession(), SUMMON_FRIEND_SPELL_ID).empty());
}

// cppcheck-suppress syntaxError
TEST_F(SummonFriendTargetTest, SummonFriendKeepsInitialFriendWhenSelectionSwitches)
{
    Recruiter->SetSelection(Recruit->GetGUID());
    ASSERT_EQ(StartSummonFriend(Recruiter), SPELL_CAST_OK);

    Recruiter->SetSelection(OtherRecruit->GetGUID());
    FinishCast(Recruiter, SUMMON_FRIEND_CAST_MS);

    std::vector<ObjectGuid> recipients = SummonRequestRecipients();
    ASSERT_EQ(recipients.size(), 1u);
    EXPECT_EQ(recipients[0], Recruit->GetGUID());
    EXPECT_GT(Recruit->GetMovementMgr().GetSummonExpireTimer(), 0);
    EXPECT_EQ(OtherRecruit->GetMovementMgr().GetSummonExpireTimer(), 0);
}

// cppcheck-suppress syntaxError
TEST_F(SummonFriendTargetTest, SummonFriendFailsWhenInitialFriendLogsOutDuringCast)
{
    Recruiter->SetSelection(Recruit->GetGUID());
    ASSERT_EQ(StartSummonFriend(Recruiter), SPELL_CAST_OK);

    Recruiter->SetSelection(OtherRecruit->GetGUID());
    ObjectAccessor::RemoveObject<Player>(Recruit);
    Recruit->RemoveFromWorld();

    FinishCast(Recruiter, SUMMON_FRIEND_CAST_MS);

    EXPECT_TRUE(SummonRequestRecipients().empty());
    EXPECT_EQ(OtherRecruit->GetMovementMgr().GetSummonExpireTimer(), 0);

    std::vector<uint8> reasons = CastFailedReasonsFor(Recruiter->GetSession(), SUMMON_FRIEND_SPELL_ID);
    ASSERT_EQ(reasons.size(), 1u);
    EXPECT_EQ(reasons[0], uint8(SPELL_FAILED_BAD_TARGETS));
}

// cppcheck-suppress syntaxError
TEST_F(SummonFriendTargetTest, SummonFriendRechecksPendingSummonAndLevelForInitialFriend)
{
    Recruiter->SetSelection(Recruit->GetGUID());
    ASSERT_EQ(StartSummonFriend(Recruiter), SPELL_CAST_OK);

    Recruiter->SetSelection(OtherRecruit->GetGUID());
    Recruit->GetMovementMgr().SetSummonPoint(OtherRecruit);

    FinishCast(Recruiter, SUMMON_FRIEND_CAST_MS);

    EXPECT_TRUE(SummonRequestRecipients().empty());
    std::vector<uint8> reasons = CastFailedReasonsFor(Recruiter->GetSession(), SUMMON_FRIEND_SPELL_ID);
    ASSERT_EQ(reasons.size(), 1u);
    EXPECT_EQ(reasons[0], uint8(SPELL_FAILED_SUMMON_PENDING));

    // Clear the pending summon and level the initial friend above the cap during the next cast
    SummonFriendPacketCapture::Packets.clear();
    Recruit->GetMovementMgr().SummonIfPossible(false, ObjectGuid::Empty);
    Recruit->SetLevel(60);

    Recruiter->SetSelection(Recruit->GetGUID());
    ASSERT_EQ(StartSummonFriend(Recruiter), SPELL_CAST_OK);

    Recruiter->SetSelection(OtherRecruit->GetGUID());
    Recruit->SetLevel(61);

    FinishCast(Recruiter, SUMMON_FRIEND_CAST_MS);

    EXPECT_TRUE(SummonRequestRecipients().empty());
    EXPECT_EQ(OtherRecruit->GetMovementMgr().GetSummonExpireTimer(), 0);
}

// cppcheck-suppress syntaxError
TEST_F(SummonFriendTargetTest, SummonFriendIsNotQueuedWhileAnotherCastIsInProgress)
{
    SpellCastTargets selfTargets;
    selfTargets.SetUnitTarget(Recruiter);
    auto* activeCast = new Spell(Recruiter, OtherCast, TRIGGERED_NONE);
    ASSERT_EQ(activeCast->prepare(&selfTargets), SPELL_CAST_OK);

    Recruiter->SetSelection(Recruit->GetGUID());
    SendCastSpellNoTarget(Recruiter, 1, SUMMON_FRIEND_SPELL_ID);
    Recruiter->SetSelection(OtherRecruit->GetGUID());

    EXPECT_TRUE(Recruiter->SpellQueue.empty());

    std::vector<uint8> reasons = CastFailedReasonsFor(Recruiter->GetSession(), SUMMON_FRIEND_SPELL_ID);
    ASSERT_EQ(reasons.size(), 1u);
    EXPECT_EQ(reasons[0], uint8(SPELL_FAILED_SPELL_IN_PROGRESS));
}
