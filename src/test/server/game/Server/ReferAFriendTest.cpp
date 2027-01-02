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
#include "BattlegroundMgr.h"
#include "BattlegroundQueue.h"
#include "DBCStructure.h"
#include "Duration.h"
#include "GameTime.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session = nullptr;
    uint16 Opcode = 0;
    std::vector<uint8> Data;
};

class RafPacketCapture : public ServerScript
{
public:
    RafPacketCapture() : ServerScript("RafPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Tracking)
            return;

        uint16 opcode = packet.GetOpcode();
        if (opcode != SMSG_PROPOSE_LEVEL_GRANT && opcode != SMSG_REFER_A_FRIEND_FAILURE &&
            opcode != SMSG_BATTLEFIELD_STATUS && opcode != SMSG_REMOVED_FROM_PVP_QUEUE)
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
            Instance = new RafPacketCapture();
    }

    inline static RafPacketCapture* Instance = nullptr;
    inline static bool Tracking = false;
    inline static std::vector<CapturedPacket> Packets;
};

class GiveLevelTracker : public PlayerScript
{
public:
    GiveLevelTracker() : PlayerScript("RafGiveLevelTracker", { PLAYERHOOK_ON_CAN_GIVE_LEVEL }) { }

    bool OnPlayerCanGiveLevel(Player* player, uint8 newLevel) override
    {
        if (!Tracking)
            return true;

        GrantedLevels.emplace_back(player->GetGUID(), newLevel);
        return false;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GiveLevelTracker();
    }

    inline static GiveLevelTracker* Instance = nullptr;
    inline static bool Tracking = false;
    inline static std::vector<std::pair<ObjectGuid, uint8>> GrantedLevels;
};

class ReferAFriendTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        RafPacketCapture::EnsureRegistered();
        GiveLevelTracker::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(80));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_RECRUIT_A_FRIEND_BONUS_PLAYER_LEVEL))
            .WillByDefault(Return(60));

        GameTime::UpdateGameTimers();

        Recruiter = CreateRafPlayer(9601, "Recruiter", 9601, 0, true);
        Recruiter->setTeamId(TEAM_ALLIANCE);
        Recruiter->SetLevel(40);

        Recruit = CreateRafPlayer(9602, "Recruit", 9602, 9601, false);
        Recruit->setTeamId(TEAM_ALLIANCE);
        Recruit->SetLevel(50);
        Recruit->SetGrantableLevels(3);

        OtherRecruit = CreateRafPlayer(9603, "OtherRecruit", 9603, 9601, false);
        OtherRecruit->setTeamId(TEAM_ALLIANCE);
        OtherRecruit->SetLevel(50);
        OtherRecruit->SetGrantableLevels(3);

        RafPacketCapture::Packets.clear();
        RafPacketCapture::Tracking = true;
        GiveLevelTracker::GrantedLevels.clear();
        GiveLevelTracker::Tracking = true;
    }

    void TearDown() override
    {
        RafPacketCapture::Tracking = false;
        RafPacketCapture::Packets.clear();
        GiveLevelTracker::Tracking = false;
        GiveLevelTracker::GrantedLevels.clear();

        BattlegroundQueue& wsQueue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_WS);
        for (TestPlayer* player : _rafPlayers)
        {
            if (wsQueue.m_QueuedPlayers.count(player->GetGUID()))
                wsQueue.RemovePlayer(player->GetGUID(), false);

            player->SetGroup(nullptr);
            ObjectAccessor::RemoveObject<Player>(player);
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }
        _rafPlayers.clear();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateRafPlayer(ObjectGuid::LowType guidLow, std::string const& name, uint32 accountId,
        uint32 recruiterId, bool isRecruiter)
    {
        auto* session = new WorldSession(accountId, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, recruiterId, isRecruiter, false, 0);
        session->InitRBACDataForTest();

        auto* player = new TestPlayer(session);
        player->ForceInitValues(guidLow);
        player->SetName(name);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();
        ObjectAccessor::AddObject<Player>(player);
        _rafPlayers.push_back(player);
        return player;
    }

    static void SendGrantLevel(Player* granter, ObjectGuid targetGuid)
    {
        WorldPacket pkt(CMSG_GRANT_LEVEL, 9);
        pkt << targetGuid.WriteAsPacked();
        granter->GetSession()->HandleGrantLevel(pkt);
    }

    static void SendAcceptGrantLevel(Player* accepter, ObjectGuid granterGuid)
    {
        WorldPacket pkt(CMSG_ACCEPT_LEVEL_GRANT, 9);
        pkt << granterGuid.WriteAsPacked();
        accepter->GetSession()->HandleAcceptGrantLevel(pkt);
    }

    static uint32 ReadFailureError(CapturedPacket const& cap, std::string* outName = nullptr)
    {
        ByteBuffer buf;
        if (!cap.Data.empty())
            buf.append(cap.Data.data(), cap.Data.size());

        uint32 error = 0;
        buf >> error;
        if (outName && error == ERR_REFER_A_FRIEND_NOT_IN_GROUP)
            buf >> *outName;

        return error;
    }

    static ObjectGuid ReadProposeGranter(CapturedPacket const& cap)
    {
        ByteBuffer buf;
        if (!cap.Data.empty())
            buf.append(cap.Data.data(), cap.Data.size());

        ObjectGuid guid;
        buf >> guid.ReadAsPacked();
        return guid;
    }

    TestPlayer* Recruiter = nullptr;
    TestPlayer* Recruit = nullptr;
    TestPlayer* OtherRecruit = nullptr;

private:
    std::vector<TestPlayer*> _rafPlayers;
};
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, AcceptWithoutOfferIsRejected)
{
    Recruiter->SetLevel(80);
    Recruit->SetLevel(30);
    Recruit->SetGrantableLevels(3);

    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());

    EXPECT_TRUE(GiveLevelTracker::GrantedLevels.empty());
    EXPECT_EQ(Recruit->GetGrantableLevels(), 3u);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, GrantLevelRejectsUngroupedPlayers)
{
    SendGrantLevel(Recruit, Recruiter->GetGUID());

    ASSERT_EQ(RafPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(RafPacketCapture::Packets[0].Session, Recruit->GetSession());
    EXPECT_EQ(RafPacketCapture::Packets[0].Opcode, SMSG_REFER_A_FRIEND_FAILURE);

    std::string targetName;
    EXPECT_EQ(ReadFailureError(RafPacketCapture::Packets[0], &targetName),
        static_cast<uint32>(ERR_REFER_A_FRIEND_NOT_IN_GROUP));
    EXPECT_EQ(targetName, "Recruiter");
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, ValidOfferThenAcceptGrantsOneLevelAndRejectsReplay)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);

    SendGrantLevel(Recruit, Recruiter->GetGUID());

    ASSERT_EQ(RafPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(RafPacketCapture::Packets[0].Session, Recruiter->GetSession());
    EXPECT_EQ(RafPacketCapture::Packets[0].Opcode, SMSG_PROPOSE_LEVEL_GRANT);
    EXPECT_EQ(ReadProposeGranter(RafPacketCapture::Packets[0]), Recruit->GetGUID());

    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());

    ASSERT_EQ(GiveLevelTracker::GrantedLevels.size(), 1u);
    EXPECT_EQ(GiveLevelTracker::GrantedLevels[0].first, Recruiter->GetGUID());
    EXPECT_EQ(GiveLevelTracker::GrantedLevels[0].second, 41u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 2u);

    // A second accept for the same offer must be ignored.
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());

    EXPECT_EQ(GiveLevelTracker::GrantedLevels.size(), 1u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 2u);

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, AcceptRejectsWrongGranterAndPreservesPendingOffer)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);
    OtherRecruit->SetGroup(&group, 0);

    SendGrantLevel(Recruit, Recruiter->GetGUID());
    ASSERT_EQ(RafPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(RafPacketCapture::Packets[0].Opcode, SMSG_PROPOSE_LEVEL_GRANT);

    // Accepting with another recruit's GUID does not consume the pending offer.
    SendAcceptGrantLevel(Recruiter, OtherRecruit->GetGUID());
    EXPECT_TRUE(GiveLevelTracker::GrantedLevels.empty());
    EXPECT_EQ(OtherRecruit->GetGrantableLevels(), 3u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 3u);

    // Accepting with the actual granter's GUID still succeeds.
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    ASSERT_EQ(GiveLevelTracker::GrantedLevels.size(), 1u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 2u);

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
    OtherRecruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, AcceptRechecksGroupAfterOffer)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);

    SendGrantLevel(Recruit, Recruiter->GetGUID());
    ASSERT_EQ(RafPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(RafPacketCapture::Packets[0].Opcode, SMSG_PROPOSE_LEVEL_GRANT);

    Recruiter->SetGroup(nullptr);

    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());

    EXPECT_TRUE(GiveLevelTracker::GrantedLevels.empty());
    EXPECT_EQ(Recruit->GetGrantableLevels(), 3u);

    // Rejoining the group must not allow reusing the consumed offer.
    Recruiter->SetGroup(&group, 0);
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    EXPECT_TRUE(GiveLevelTracker::GrantedLevels.empty());

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, AcceptRechecksLevelsAndFactionAfterOffer)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);

    // Target reaches granter's level before accepting.
    Recruiter->SetLevel(49);
    SendGrantLevel(Recruit, Recruiter->GetGUID());
    Recruiter->SetLevel(50);
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    EXPECT_TRUE(GiveLevelTracker::GrantedLevels.empty());
    EXPECT_EQ(Recruit->GetGrantableLevels(), 3u);

    // Target reaches max RAF level before accepting.
    Recruit->SetLevel(70);
    Recruiter->SetLevel(59);
    SendGrantLevel(Recruit, Recruiter->GetGUID());
    Recruiter->SetLevel(60);
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    EXPECT_TRUE(GiveLevelTracker::GrantedLevels.empty());
    EXPECT_EQ(Recruit->GetGrantableLevels(), 3u);

    // Granter runs out of grantable levels before accepting.
    Recruiter->SetLevel(40);
    Recruit->SetGrantableLevels(1);
    SendGrantLevel(Recruit, Recruiter->GetGUID());
    Recruit->SetGrantableLevels(0);
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    EXPECT_TRUE(GiveLevelTracker::GrantedLevels.empty());

    // Target changes faction before accepting.
    Recruit->SetGrantableLevels(3);
    SendGrantLevel(Recruit, Recruiter->GetGUID());
    Recruiter->setTeamId(TEAM_HORDE);
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    EXPECT_TRUE(GiveLevelTracker::GrantedLevels.empty());
    EXPECT_EQ(Recruit->GetGrantableLevels(), 3u);

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, GrantLevelValidatesAllRules)
{
    Group groupA;
    Group groupB;
    Recruiter->SetGroup(&groupA, 0);
    Recruit->SetGroup(&groupA, 0);

    // Missing target.
    SendGrantLevel(Recruit, ObjectGuid::Create<HighGuid::Player>(99999));
    ASSERT_EQ(RafPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(ReadFailureError(RafPacketCapture::Packets[0]), static_cast<uint32>(ERR_REFER_A_FRIEND_NO_TARGET));
    RafPacketCapture::Packets.clear();

    // Insufficient grantable levels.
    Recruit->SetGrantableLevels(0);
    SendGrantLevel(Recruit, Recruiter->GetGUID());
    ASSERT_EQ(RafPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(ReadFailureError(RafPacketCapture::Packets[0]),
        static_cast<uint32>(ERR_REFER_A_FRIEND_INSUFFICIENT_GRANTABLE_LEVELS));
    Recruit->SetGrantableLevels(3);
    RafPacketCapture::Packets.clear();

    // Not referred by target.
    TestPlayer* unrelated = CreateRafPlayer(9604, "Unrelated", 9604, 0, false);
    unrelated->setTeamId(TEAM_ALLIANCE);
    unrelated->SetLevel(40);
    unrelated->SetGroup(&groupA, 0);
    SendGrantLevel(Recruit, unrelated->GetGUID());
    ASSERT_EQ(RafPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(ReadFailureError(RafPacketCapture::Packets[0]), static_cast<uint32>(ERR_REFER_A_FRIEND_NOT_REFERRED_BY));
    unrelated->SetGroup(nullptr);
    RafPacketCapture::Packets.clear();

    // Different faction.
    Recruiter->setTeamId(TEAM_HORDE);
    SendGrantLevel(Recruit, Recruiter->GetGUID());
    ASSERT_EQ(RafPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(ReadFailureError(RafPacketCapture::Packets[0]),
        static_cast<uint32>(ERR_REFER_A_FRIEND_DIFFERENT_FACTION));
    Recruiter->setTeamId(TEAM_ALLIANCE);
    RafPacketCapture::Packets.clear();

    // Target level >= granter level.
    Recruiter->SetLevel(50);
    SendGrantLevel(Recruit, Recruiter->GetGUID());
    ASSERT_EQ(RafPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(ReadFailureError(RafPacketCapture::Packets[0]), static_cast<uint32>(ERR_REFER_A_FRIEND_TARGET_TOO_HIGH));
    RafPacketCapture::Packets.clear();

    // Target level >= RecruitAFriend.MaxLevel.
    Recruit->SetLevel(70);
    Recruiter->SetLevel(60);
    SendGrantLevel(Recruit, Recruiter->GetGUID());
    ASSERT_EQ(RafPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(ReadFailureError(RafPacketCapture::Packets[0]),
        static_cast<uint32>(ERR_REFER_A_FRIEND_GRANT_LEVEL_MAX_I));
    Recruiter->SetLevel(40);
    RafPacketCapture::Packets.clear();

    // Different groups.
    Recruiter->SetGroup(&groupB, 0);
    SendGrantLevel(Recruit, Recruiter->GetGUID());
    ASSERT_EQ(RafPacketCapture::Packets.size(), 1u);
    std::string targetName;
    EXPECT_EQ(ReadFailureError(RafPacketCapture::Packets[0], &targetName),
        static_cast<uint32>(ERR_REFER_A_FRIEND_NOT_IN_GROUP));
    EXPECT_EQ(targetName, "Recruiter");

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, AcceptRejectsExpiredOffer)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);

    Recruiter->SetPendingLevelGrant(Recruit->GetGUID(), Milliseconds(-1));

    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());

    EXPECT_TRUE(GiveLevelTracker::GrantedLevels.empty());
    EXPECT_EQ(Recruit->GetGrantableLevels(), 3u);

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
}

// The client offers Summon Friend up to level 60, and to both sides of a referral
// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, SummonFriendReachesEveryLinkedFriendUpToLevelSixty)
{
    std::unique_ptr<SpellInfo> summonFriend = SpellInfoBuilder()
        .WithId(45927)
        .WithEffect(0, SPELL_EFFECT_SUMMON_RAF_FRIEND)
        .BuildUnique();

    Recruit->SetLevel(60);
    Spell fromRecruiter(Recruiter, summonFriend.get(), TRIGGERED_NONE);
    EXPECT_TRUE(fromRecruiter.CheckEffectTarget(Recruit, EFFECT_0));

    Recruit->SetLevel(61);
    EXPECT_FALSE(fromRecruiter.CheckEffectTarget(Recruit, EFFECT_0));

    // A recruit who recruited somebody too
    TestPlayer* middle = CreateRafPlayer(9604, "Middle", 9604, 9601, true);
    middle->SetLevel(50);
    Spell fromMiddle(middle, summonFriend.get(), TRIGGERED_NONE);
    EXPECT_TRUE(fromMiddle.CheckEffectTarget(Recruiter, EFFECT_0));
    EXPECT_TRUE(fromRecruiter.CheckEffectTarget(middle, EFFECT_0));
    EXPECT_FALSE(fromMiddle.CheckEffectTarget(OtherRecruit, EFFECT_0));
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, GrantingLastLevelClearsGrantableFlag)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);

    Recruit->SetGrantableLevels(2);

    SendGrantLevel(Recruit, Recruiter->GetGUID());
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    EXPECT_EQ(Recruit->GetGrantableLevels(), 1u);
    EXPECT_EQ(Recruit->GetByteValue(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTES_OFFSET_RAF_GRANTABLE_LEVEL), 1u);

    SendGrantLevel(Recruit, Recruiter->GetGUID());
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    EXPECT_EQ(Recruit->GetGrantableLevels(), 0u);
    EXPECT_EQ(Recruit->GetByteValue(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTES_OFFSET_RAF_GRANTABLE_LEVEL), 0u);

    Recruit->SetGrantableLevels(1);
    EXPECT_EQ(Recruit->GetByteValue(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTES_OFFSET_RAF_GRANTABLE_LEVEL), 1u);

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, AcceptGrantLevelRemovesRecipientFromPvPQueues)
{
    ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);

    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);

    PvPDifficultyEntry bracket(489, 0, 40, 49, 0);

    auto& wsQueue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_WS);
    GroupQueueInfo* info = wsQueue.AddGroup(Recruiter, nullptr, BATTLEGROUND_WS, &bracket, 0, false, false, 0, 0);
    info->Players.insert(Recruit->GetGUID());
    wsQueue.m_QueuedPlayers[Recruit->GetGUID()] = info;
    ASSERT_EQ(Recruiter->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_WS), 0u);
    ASSERT_EQ(Recruit->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_WS), 0u);

    SendGrantLevel(Recruit, Recruiter->GetGUID());
    RafPacketCapture::Packets.clear();

    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());

    EXPECT_FALSE(Recruiter->InBattlegroundQueue());
    EXPECT_EQ(wsQueue.m_QueuedPlayers.count(Recruiter->GetGUID()), 0u);
    EXPECT_TRUE(Recruit->InBattlegroundQueueForBattlegroundQueueType(BATTLEGROUND_QUEUE_WS));

    ASSERT_EQ(RafPacketCapture::Packets.size(), 2u);
    EXPECT_EQ(RafPacketCapture::Packets[0].Session, Recruiter->GetSession());
    EXPECT_EQ(RafPacketCapture::Packets[0].Opcode, SMSG_BATTLEFIELD_STATUS);
    EXPECT_EQ(RafPacketCapture::Packets[1].Session, Recruiter->GetSession());
    EXPECT_EQ(RafPacketCapture::Packets[1].Opcode, SMSG_REMOVED_FROM_PVP_QUEUE);
    ASSERT_EQ(RafPacketCapture::Packets[1].Data.size(), 4u);
    ByteBuffer reasonBuf;
    reasonBuf.append(RafPacketCapture::Packets[1].Data.data(), RafPacketCapture::Packets[1].Data.size());
    EXPECT_EQ(reasonBuf.read<uint32>(), 0u);

    // Accepting another granted level while not queued sends no removal notice.
    SendGrantLevel(Recruit, Recruiter->GetGUID());
    RafPacketCapture::Packets.clear();
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    EXPECT_TRUE(RafPacketCapture::Packets.empty());

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, ConcurrentOffersPreserveFirstGranterAndSpendEachOnce)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);
    OtherRecruit->SetGroup(&group, 0);

    Recruit->SetGrantableLevels(1);
    OtherRecruit->SetGrantableLevels(1);

    SendGrantLevel(Recruit, Recruiter->GetGUID());
    SendGrantLevel(OtherRecruit, Recruiter->GetGUID());

    ASSERT_EQ(RafPacketCapture::Packets.size(), 2u);
    EXPECT_EQ(RafPacketCapture::Packets[0].Opcode, SMSG_PROPOSE_LEVEL_GRANT);
    EXPECT_EQ(ReadProposeGranter(RafPacketCapture::Packets[0]), Recruit->GetGUID());
    EXPECT_EQ(RafPacketCapture::Packets[1].Opcode, SMSG_PROPOSE_LEVEL_GRANT);
    EXPECT_EQ(ReadProposeGranter(RafPacketCapture::Packets[1]), OtherRecruit->GetGUID());

    // Accepting the first offer still works after the second recruit proposes.
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    ASSERT_EQ(GiveLevelTracker::GrantedLevels.size(), 1u);
    EXPECT_EQ(GiveLevelTracker::GrantedLevels[0].first, Recruiter->GetGUID());
    EXPECT_EQ(GiveLevelTracker::GrantedLevels[0].second, 41u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 0u);
    EXPECT_EQ(Recruit->GetByteValue(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTES_OFFSET_RAF_GRANTABLE_LEVEL), 0u);
    EXPECT_EQ(OtherRecruit->GetGrantableLevels(), 1u);

    // Replaying the first accept is ignored.
    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    EXPECT_EQ(GiveLevelTracker::GrantedLevels.size(), 1u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 0u);

    // Accepting the second offer also spends its single grantable level once.
    Recruiter->SetLevel(41);
    SendAcceptGrantLevel(Recruiter, OtherRecruit->GetGUID());
    ASSERT_EQ(GiveLevelTracker::GrantedLevels.size(), 2u);
    EXPECT_EQ(GiveLevelTracker::GrantedLevels[1].second, 42u);
    EXPECT_EQ(OtherRecruit->GetGrantableLevels(), 0u);
    EXPECT_EQ(OtherRecruit->GetByteValue(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTES_OFFSET_RAF_GRANTABLE_LEVEL), 0u);

    SendAcceptGrantLevel(Recruiter, OtherRecruit->GetGUID());
    EXPECT_EQ(GiveLevelTracker::GrantedLevels.size(), 2u);
    EXPECT_EQ(OtherRecruit->GetGrantableLevels(), 0u);

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
    OtherRecruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, RepeatedOfferFromSameGranterRefreshesWithoutOverwritingOther)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);
    OtherRecruit->SetGroup(&group, 0);

    // A renewed offer refreshes that granter's expiry without stacking or replacing another granter.
    Recruiter->SetPendingLevelGrant(Recruit->GetGUID(), Milliseconds(-1));
    SendGrantLevel(OtherRecruit, Recruiter->GetGUID());
    SendGrantLevel(Recruit, Recruiter->GetGUID());

    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    ASSERT_EQ(GiveLevelTracker::GrantedLevels.size(), 1u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 2u);

    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    EXPECT_EQ(GiveLevelTracker::GrantedLevels.size(), 1u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 2u);

    SendAcceptGrantLevel(Recruiter, OtherRecruit->GetGUID());
    ASSERT_EQ(GiveLevelTracker::GrantedLevels.size(), 2u);
    EXPECT_EQ(OtherRecruit->GetGrantableLevels(), 2u);

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
    OtherRecruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, ExpiredOfferIsPrunedWithoutClearingValidOffer)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);
    OtherRecruit->SetGroup(&group, 0);

    Recruiter->SetPendingLevelGrant(Recruit->GetGUID(), Minutes(1));
    Recruiter->SetPendingLevelGrant(OtherRecruit->GetGUID(), Milliseconds(-1));

    SendAcceptGrantLevel(Recruiter, OtherRecruit->GetGUID());
    EXPECT_TRUE(GiveLevelTracker::GrantedLevels.empty());
    EXPECT_EQ(OtherRecruit->GetGrantableLevels(), 3u);

    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    ASSERT_EQ(GiveLevelTracker::GrantedLevels.size(), 1u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 2u);

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
    OtherRecruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, LeavingTheMapClearsPendingLevelGrants)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);
    OtherRecruit->SetGroup(&group, 0);

    SendGrantLevel(Recruit, Recruiter->GetGUID());
    SendGrantLevel(OtherRecruit, Recruiter->GetGUID());

    Recruiter->Player::RemoveFromWorld();

    EXPECT_FALSE(Recruiter->ConsumePendingLevelGrant(Recruit->GetGUID()));
    EXPECT_FALSE(Recruiter->ConsumePendingLevelGrant(OtherRecruit->GetGUID()));

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
    OtherRecruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, ConcurrentOffersRejectOfflineGranterWithoutClearingOther)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);
    OtherRecruit->SetGroup(&group, 0);

    SendGrantLevel(Recruit, Recruiter->GetGUID());
    SendGrantLevel(OtherRecruit, Recruiter->GetGUID());

    // The second granter logs out before the offers are answered.
    OtherRecruit->SetGroup(nullptr);
    OtherRecruit->CleanupsBeforeDelete();
    ObjectAccessor::RemoveObject<Player>(OtherRecruit);

    SendAcceptGrantLevel(Recruiter, OtherRecruit->GetGUID());
    EXPECT_TRUE(GiveLevelTracker::GrantedLevels.empty());
    EXPECT_EQ(OtherRecruit->GetGrantableLevels(), 3u);

    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    ASSERT_EQ(GiveLevelTracker::GrantedLevels.size(), 1u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 2u);

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ReferAFriendTest, ConcurrentOffersRecheckReceiverLevelLimitsBetweenAccepts)
{
    Group group;
    Recruiter->SetGroup(&group, 0);
    Recruit->SetGroup(&group, 0);
    OtherRecruit->SetGroup(&group, 0);

    // Reaching the RAF bonus level cap on the first accept rejects the second offer.
    Recruit->SetLevel(70);
    OtherRecruit->SetLevel(70);
    Recruiter->SetLevel(59);

    SendGrantLevel(Recruit, Recruiter->GetGUID());
    SendGrantLevel(OtherRecruit, Recruiter->GetGUID());

    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    ASSERT_EQ(GiveLevelTracker::GrantedLevels.size(), 1u);
    EXPECT_EQ(GiveLevelTracker::GrantedLevels[0].second, 60u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 2u);

    Recruiter->SetLevel(60);
    SendAcceptGrantLevel(Recruiter, OtherRecruit->GetGUID());
    EXPECT_EQ(GiveLevelTracker::GrantedLevels.size(), 1u);
    EXPECT_EQ(OtherRecruit->GetGrantableLevels(), 3u);

    // Reaching the second granter's level on the first accept also rejects the second offer.
    Recruit->SetLevel(50);
    OtherRecruit->SetLevel(50);
    Recruiter->SetLevel(49);

    SendGrantLevel(Recruit, Recruiter->GetGUID());
    SendGrantLevel(OtherRecruit, Recruiter->GetGUID());

    SendAcceptGrantLevel(Recruiter, Recruit->GetGUID());
    ASSERT_EQ(GiveLevelTracker::GrantedLevels.size(), 2u);
    EXPECT_EQ(GiveLevelTracker::GrantedLevels[1].second, 50u);
    EXPECT_EQ(Recruit->GetGrantableLevels(), 1u);

    Recruiter->SetLevel(50);
    SendAcceptGrantLevel(Recruiter, OtherRecruit->GetGUID());
    EXPECT_EQ(GiveLevelTracker::GrantedLevels.size(), 2u);
    EXPECT_EQ(OtherRecruit->GetGrantableLevels(), 3u);

    Recruiter->SetGroup(nullptr);
    Recruit->SetGroup(nullptr);
    OtherRecruit->SetGroup(nullptr);
}
