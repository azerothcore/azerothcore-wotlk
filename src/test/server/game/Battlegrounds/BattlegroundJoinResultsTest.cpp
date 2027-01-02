/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "AccountMgr.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "Corpse.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Group.h"
#include "gtest/gtest.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "RBAC.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <vector>

extern DBCStorage<PvPDifficultyEntry> sPvPDifficultyStore;

namespace
{
class BgPacketCapture : public ServerScript
{
public:
    BgPacketCapture() : ServerScript("BgJoinResultsCapture", { SERVERHOOK_ON_PACKET_SENT }) { }
    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == TargetOpcode)
            Packets.push_back(packet);
    }

    inline static WorldSession* Session = nullptr;
    inline static uint16 TargetOpcode = 0;
    inline static std::vector<WorldPacket> Packets;
};

class SkinnedTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;
    void SetDeathTimerForTest(uint32 timer) { m_deathTimer = timer; }
};

class TestJoinGroup : public Group
{
public:
    ~TestJoinGroup()
    {
        for (Player* p : _members)
        {
            if (p->GetGroup() == this)
                p->SetGroup(nullptr);
        }
    }
    void Add(Player* p, bool leader = false)
    {
        if (leader)
            m_leaderGuid = p->GetGUID();

        m_memberSlots.push_back(MemberSlot{ p->GetGUID(), "", 0, 0, 0 });
        p->SetGroup(this, 0);
        _members.push_back(p);
    }

private:
    std::vector<Player*> _members;
};

class BattlegroundJoinResultsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        static auto* capture = new BgPacketCapture();
        (void)capture;
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        GetTestMap()->LoadGrid(0.0f, 0.0f);
        sAccountMgr->AddPermissionForTest(rbac::RBAC_PERM_JOIN_NORMAL_BG, "Join Normal BG");
        auto* bg = new BattlemasterListEntry{};
        bg->id = BATTLEGROUND_WS;
        bg->mapid[0] = 489;
        bg->maxGroupSize = 5;
        sBattlemasterListStore.SetEntry(BATTLEGROUND_WS, bg);
        sPvPDifficultyStore.SetEntry(90701, new PvPDifficultyEntry(489, 7, 80, 80, 0));
        sPvPDifficultyStore.SetEntry(90702, new PvPDifficultyEntry(489, 1, 20, 29, 0));
        auto* model = new CreatureModelDataEntry{};
        model->Id = 90710;
        model->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(90710, model);
        auto* display = new CreatureDisplayInfoEntry{};
        display->Displayid = 90711;
        display->ModelId = 90710;
        sCreatureDisplayInfoStore.SetEntry(90711, display);
    }
    void TearDown() override
    {
        BgPacketCapture::Session = nullptr;
        BgPacketCapture::TargetOpcode = 0;
        BgPacketCapture::Packets.clear();
        if (_victim)
        {
            if (Corpse* c = GetTestMap()->GetCorpseByPlayer(_victim->GetGUID()))
            {
                GetTestMap()->RemoveCorpse(c);
                delete c;
            }
            if (_victim->IsInWorld())
                _victim->RemoveFromWorld();

            _victim = nullptr;
        }
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
        sAccountMgr->ClearPermissionsForTest();
        sBattlemasterListStore.SetEntry(BATTLEGROUND_WS, nullptr);
        sPvPDifficultyStore.SetEntry(90701, nullptr);
        sPvPDifficultyStore.SetEntry(90702, nullptr);
        sCreatureDisplayInfoStore.SetEntry(90711, nullptr);
        sCreatureModelDataStore.SetEntry(90710, nullptr);
        IntegrationTestFixture::TearDown();
    }
    TestPlayer* MakeBgPlayer(ObjectGuid::LowType low, uint8 level)
    {
        TestPlayer* p = CreateTestPlayer(low);
        p->SetLevel(level);
        p->GetSession()->GetRBACData()->GrantPermission(rbac::RBAC_PERM_JOIN_NORMAL_BG);
        p->GetSession()->GetRBACData()->RecalculatePermissions();
        return p;
    }
    SkinnedTestPlayer* MakeVictim(ObjectGuid::LowType low)
    {
        auto* session = new WorldSession(low, "VictimTest", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();
        _victim = new SkinnedTestPlayer(session);
        _victim->ForceInitValues(low);
        session->SetPlayer(_victim);
        _victim->SetSession(session);
        _victim->SetMap(GetTestMap());
        _victim->AddToWorld();
        _victim->SetNativeDisplayId(90711);
        _victim->SetBattlegroundId(1, BATTLEGROUND_WS, 0, false, false, TEAM_ALLIANCE);
        return _victim;
    }
    static WorldPacket JoinAsGroup(TestPlayer* leader)
    {
        BgPacketCapture::Session = leader->GetSession();
        BgPacketCapture::TargetOpcode = SMSG_GROUP_JOINED_BATTLEGROUND;
        BgPacketCapture::Packets.clear();
        WorldPacket pkt(CMSG_BATTLEMASTER_JOIN, 17);
        pkt << ObjectGuid::Empty << uint32(BATTLEGROUND_WS) << uint32(0) << uint8(1);
        leader->GetSession()->HandleBattlemasterJoinOpcode(pkt);
        EXPECT_EQ(BgPacketCapture::Packets.size(), 1u);
        return BgPacketCapture::Packets.empty() ? WorldPacket() : BgPacketCapture::Packets[0];
    }

    static void RegisterWarsongTemplate(Battleground& bg)
    {
        bg.SetBgTypeID(BATTLEGROUND_WS);
        bg.SetInstanceID(0);
        bg.SetMapId(489);
        bg.SetLevelRange(10, 80);
        bg.SetMaxPlayersPerTeam(10);
        sBattlegroundMgr->AddBattleground(&bg);
    }

private:
    SkinnedTestPlayer* _victim = nullptr;
};
}

TEST_F(BattlegroundJoinResultsTest, GroupJoinRefusalSendsBlockingMemberGuid)
{
    Battleground bg;
    RegisterWarsongTemplate(bg);
    TestPlayer* leader = MakeBgPlayer(907001, 80);
    TestPlayer* blocker = MakeBgPlayer(907002, 80);
    TestJoinGroup group;
    group.Add(leader, true);
    group.Add(blocker);
    blocker->SetBattlegroundId(1, BATTLEGROUND_WS, 0, false, false, TEAM_ALLIANCE);
    WorldPacket pkt = JoinAsGroup(leader);
    ASSERT_EQ(pkt.size(), 12u);
    EXPECT_EQ(pkt.read<int32>(), ERR_BATTLEGROUND_JOIN_FAILED);
    EXPECT_EQ(pkt.read<ObjectGuid>(), blocker->GetGUID());
    blocker->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, 0, false, false, TEAM_ALLIANCE);
    blocker->SetLevel(25);
    pkt = JoinAsGroup(leader);
    ASSERT_EQ(pkt.size(), 4u);
    EXPECT_EQ(pkt.read<int32>(), ERR_BATTLEGROUND_JOIN_RANGE_INDEX);
    blocker->SetLevel(5);
    TestPlayer* firstBlocker = MakeBgPlayer(907003, 5);
    group.Add(firstBlocker);
    pkt = JoinAsGroup(leader);
    ASSERT_EQ(pkt.size(), 12u);
    EXPECT_EQ(pkt.read<int32>(), ERR_BATTLEGROUND_JOIN_TIMED_OUT);
    EXPECT_EQ(pkt.read<ObjectGuid>(), firstBlocker->GetGUID());
}

TEST_F(BattlegroundJoinResultsTest, GroupJoinQueuedMemberReportsJoinFailedWithBlockerGuid)
{
    Battleground bg;
    RegisterWarsongTemplate(bg);
    TestPlayer* leader = MakeBgPlayer(907021, 80);
    TestPlayer* queued = MakeBgPlayer(907022, 80);
    TestJoinGroup group;
    group.Add(leader, true);
    group.Add(queued);
    queued->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_WS);
    WorldPacket pkt = JoinAsGroup(leader);
    ASSERT_EQ(pkt.size(), 12u);
    EXPECT_EQ(pkt.read<int32>(), ERR_BATTLEGROUND_JOIN_FAILED);
    EXPECT_EQ(pkt.read<ObjectGuid>(), queued->GetGUID());
}

TEST_F(BattlegroundJoinResultsTest, GroupJoinDoesNotOverwriteEarlierMemberError)
{
    Battleground bg;
    RegisterWarsongTemplate(bg);
    TestPlayer* leader = MakeBgPlayer(907031, 80);
    TestPlayer* lowLevel = MakeBgPlayer(907032, 5);
    TestPlayer* inRandomBg = MakeBgPlayer(907033, 80);
    inRandomBg->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_RB);
    TestJoinGroup group;
    group.Add(leader, true);
    group.Add(lowLevel);
    group.Add(inRandomBg);
    WorldPacket pkt = JoinAsGroup(leader);
    ASSERT_EQ(pkt.size(), 4u);
    EXPECT_EQ(pkt.read<int32>(), ERR_IN_RANDOM_BG);
}

TEST_F(BattlegroundJoinResultsTest, RatedJoinNamesTheMemberOfAnotherTeam)
{
    Battleground bg;
    bg.SetBgTypeID(BATTLEGROUND_WS);
    bg.SetMapId(489);
    TestPlayer* leader = MakeBgPlayer(907011, 80);
    TestPlayer* teammate = MakeBgPlayer(907012, 80);
    TestPlayer* outsider = MakeBgPlayer(907013, 80);
    leader->SetArenaTeamInfoField(0, ARENA_TEAM_ID, 90750);
    teammate->SetArenaTeamInfoField(0, ARENA_TEAM_ID, 90750);
    TestJoinGroup group;
    group.Add(leader, true);
    group.Add(teammate);
    group.Add(outsider);
    ObjectAccessor::AddObject<Player>(leader);
    ObjectGuid blockerGuid;
    GroupJoinBattlegroundResult result = group.CanJoinBattlegroundQueue(&bg, BATTLEGROUND_QUEUE_WS, 3, 3, true, 0,
        &blockerGuid);
    ObjectAccessor::RemoveObject<Player>(leader);
    EXPECT_EQ(result, ERR_BATTLEGROUND_JOIN_FAILED);
    EXPECT_EQ(blockerGuid, outsider->GetGUID());
}

TEST_F(BattlegroundJoinResultsTest, RemovedInsigniaSendsPlayerSkinnedOnlyWhenBonesCreated)
{
    SkinnedTestPlayer* victim = MakeVictim(907101);
    TestPlayer* looter = CreateTestPlayer(907102);
    BgPacketCapture::Session = victim->GetSession();
    BgPacketCapture::TargetOpcode = SMSG_PLAYER_SKINNED;
    auto* corpse = new Corpse(CORPSE_RESURRECTABLE_PVP);
    ASSERT_TRUE(corpse->Create(907110, victim));
    GetTestMap()->AddCorpse(corpse);
    corpse->AddToWorld();
    BgPacketCapture::Packets.clear();
    victim->RemovedInsignia(looter);
    ASSERT_EQ(BgPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BgPacketCapture::Packets[0].size(), 1u);
    EXPECT_EQ(BgPacketCapture::Packets[0].read<uint8>(0), 0u);
    BgPacketCapture::Packets.clear();
    victim->RemovedInsignia(looter);
    EXPECT_TRUE(BgPacketCapture::Packets.empty());
    victim->SetDeathTimerForTest(10000);
    victim->RemovedInsignia(looter);
    ASSERT_EQ(BgPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BgPacketCapture::Packets[0].size(), 1u);
    EXPECT_EQ(BgPacketCapture::Packets[0].read<uint8>(0), 1u);
}
