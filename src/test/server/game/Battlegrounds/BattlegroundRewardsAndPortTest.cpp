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

#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "BattlegroundQueue.h"
#include "BattlegroundScore.h"
#include "DatabaseEnv.h"
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Formulas.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "MiscPackets.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SQLOperation.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <cstddef>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

extern DBCStorage<PvPDifficultyEntry> sPvPDifficultyStore;

namespace
{
constexpr uint32 TEST_WSG_MAP_ID = 489, TEST_ARENA_MAP_ID = 559, TEST_BG_INSTANCE_ID = 908101;
constexpr uint32 WINNER_HONOR_FIRST = 30, WINNER_ARENA_FIRST = 25, LOSER_HONOR_FIRST = 5;

class BgPacketCapture : public ServerScript
{
public:
    BgPacketCapture() : ServerScript("BgRewardsAndPortCapture", { SERVERHOOK_ON_PACKET_SENT }) { }
    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Session && session == Session)
            Packets.emplace_back(packet);
    }

    inline static BgPacketCapture* Instance = nullptr;
    inline static WorldSession const* Session = nullptr;
    inline static std::vector<WorldPacket> Packets;
};

class TestRandomBattleground : public Battleground
{
    struct Score : public BattlegroundScore
    {
        explicit Score(ObjectGuid guid) : BattlegroundScore(guid) { }
        void BuildObjectivesBlock(WorldPacket& data) override { data << uint32(0); }
    };
public:
    void AddTestParticipant(Player* player)
    {
        m_Players[player->GetGUID()] = player;
        PlayerScores[player->GetGUID().GetCounter()] = new Score(player->GetGUID());
    }
    bool UpdatePlayerScore(Player* player, uint32 type, uint32 value, bool /*doAddHonor*/ = true) override
    {
        return Battleground::UpdatePlayerScore(player, type, value, false);
    }
};

class BattlegroundRewardsAndPortTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        TestMap::EnsureDBC();
        if (!BgPacketCapture::Instance)
            BgPacketCapture::Instance = new BgPacketCapture();

        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
        _originalWorld = sWorld.release();
        auto* worldMock = new ::testing::NiceMock<WorldMock>();
        sWorld.reset(worldMock);
        static std::string empty;
        ON_CALL(*worldMock, GetDataPath()).WillByDefault(::testing::ReturnRef(empty));
        ON_CALL(*worldMock, GetRealmName()).WillByDefault(::testing::ReturnRef(empty));
        for (auto const& [key, val] : std::vector<std::pair<ServerConfigs, uint32>>{
            { CONFIG_MAX_ARENA_POINTS, 5000 }, { CONFIG_BG_REWARD_WINNER_HONOR_FIRST, WINNER_HONOR_FIRST },
            { CONFIG_BG_REWARD_WINNER_ARENA_FIRST, WINNER_ARENA_FIRST },
            { CONFIG_BG_REWARD_LOSER_HONOR_FIRST, LOSER_HONOR_FIRST }, { CONFIG_DAILY_RBG_MIN_LEVEL_AP_REWARD, 71 } })
            ON_CALL(*worldMock, getIntConfig(key)).WillByDefault(::testing::Return(val));
        _testMap = new TestMap();
        auto* session = new WorldSession(90811, "BgTester", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();
        TestChar = new TestPlayer(session);
        TestChar->ForceInitValues(90811);
        TestChar->SetRaceForTest(RACE_HUMAN);
        TestChar->SetLevel(80);
        session->SetPlayer(TestChar);
        TestChar->SetMap(_testMap);
        TestChar->AddToWorld();
        BgPacketCapture::Packets.clear();
        BgPacketCapture::Session = session;
    }

    void TearDown() override
    {
        BgPacketCapture::Session = nullptr;
        BgPacketCapture::Packets.clear();
        BattlegroundQueue& q = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_WS);
        if (q.m_QueuedPlayers.count(TestChar->GetGUID()))
            q.RemovePlayer(TestChar->GetGUID(), true);

        if (Mate)
        {
            if (q.m_QueuedPlayers.count(Mate->GetGUID()))
                q.RemovePlayer(Mate->GetGUID(), true);

            ObjectAccessor::RemoveObject<Player>(Mate);
            Mate->RemoveFromWorld();
        }

        BattlegroundQueue& arenaQueue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_2v2);
        if (arenaQueue.m_QueuedPlayers.count(TestChar->GetGUID()))
            arenaQueue.RemovePlayer(TestChar->GetGUID(), true);

        TestChar->RemoveBattlegroundQueueId(BATTLEGROUND_QUEUE_WS);
        if (InObjectAccessor)
            ObjectAccessor::RemoveObject<Player>(TestChar);

        for (uint32 id : _pvpDifficultyIds)
            sPvPDifficultyStore.SetEntry(id, nullptr);

        if (_addedBattlemaster)
            sBattlemasterListStore.SetEntry(BATTLEGROUND_WS, nullptr);

        if (TestChar->IsInWorld())
            TestChar->RemoveFromWorld();

        delete _testMap;
        delete sWorld.release();
        sWorld.reset(_originalWorld);
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
    }

    bool LoadBattlegroundDBCs()
    {
        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            return false;

        std::string const dbcDir = std::string(dataDir) + "/dbc/";
        if (!_pvpDifficultyDbc.Load((dbcDir + "PvpDifficulty.dbc").c_str()) ||
            !_battlemasterDbc.Load((dbcDir + "BattlemasterList.dbc").c_str()))
            return false;

        for (uint32 id = 0; id < _pvpDifficultyDbc.GetNumRows(); ++id)
        {
            if (auto const* e = _pvpDifficultyDbc.LookupEntry(id); e && !sPvPDifficultyStore.LookupEntry(id))
            {
                sPvPDifficultyStore.SetEntry(id, new PvPDifficultyEntry(*e));
                _pvpDifficultyIds.push_back(id);
            }
        }

        if (auto const* e = _battlemasterDbc.LookupEntry(BATTLEGROUND_WS);
            e && !sBattlemasterListStore.LookupEntry(BATTLEGROUND_WS))
        {
            sBattlemasterListStore.SetEntry(BATTLEGROUND_WS, new BattlemasterListEntry(*e));
            _addedBattlemaster = true;
        }
        return sBattlemasterListStore.LookupEntry(BATTLEGROUND_WS) != nullptr;
    }

    static void RegisterBgTemplate(Battleground& bg, BattlegroundTypeId type, uint32 mapId)
    {
        bg.SetBgTypeID(type);
        bg.SetInstanceID(0);
        bg.SetMapId(mapId);
        sBattlegroundMgr->AddBattleground(&bg);
    }

    void CheckList(uint8 lvl, BattlegroundTypeId type, uint8 minL, uint8 maxL, uint32 honorLvl, uint32 ap)
    {
        TestChar->SetLevel(lvl);
        WorldPacket data;
        sBattlegroundMgr->BuildBattlegroundListPacket(&data, ObjectGuid::Empty, TestChar, type, 1);
        data.rpos(sizeof(uint64) + sizeof(uint8) + sizeof(uint32));
        uint8 minGot = 0, maxGot = 0, hasWin = 0;
        uint32 winHonor = 0, winArena = 0, lossHonor = 0;
        data >> minGot >> maxGot >> hasWin >> winHonor >> winArena >> lossHonor;
        EXPECT_EQ(minGot, minL);
        EXPECT_EQ(maxGot, maxL);
        EXPECT_EQ(winHonor, Acore::Honor::hk_honor_at_level(honorLvl, float(WINNER_HONOR_FIRST)));
        EXPECT_EQ(winArena, ap);
        EXPECT_EQ(lossHonor, Acore::Honor::hk_honor_at_level(honorLvl, float(LOSER_HONOR_FIRST)));
    }

    void SendPort(uint8 action)
    {
        WorldPacket packet(CMSG_BATTLEFIELD_PORT, 9);
        packet << uint8(0) << uint8(0) << uint32(BATTLEGROUND_WS) << uint16(0x1F90) << action;
        TestChar->GetSession()->HandleBattleFieldPortOpcode(packet);
    }

    TestPlayer* TestChar = nullptr;
    TestPlayer* Mate = nullptr;
    bool InObjectAccessor = false;
private:
    IWorld* _originalWorld = nullptr;
    TestMap* _testMap = nullptr;
    DBCStorage<PvPDifficultyEntry> _pvpDifficultyDbc{ PvPDifficultyfmt };
    DBCStorage<BattlemasterListEntry> _battlemasterDbc{ BattlemasterListEntryfmt };
    std::vector<uint32> _pvpDifficultyIds;
    bool _addedBattlemaster = false;
};
}

// cppcheck-suppress syntaxError
TEST_F(BattlegroundRewardsAndPortTest, EndBattlegroundScoreboardIncludesRandomBonusHonor)
{
    TestRandomBattleground bg;
    bg.SetBgTypeID(BATTLEGROUND_RB);
    bg.SetInstanceID(TEST_BG_INSTANCE_ID);
    bg.SetRandom(true);
    bg.SetLevelRange(80, 80);
    bg.SetStatus(STATUS_IN_PROGRESS);
    TestChar->SetBattlegroundId(TEST_BG_INSTANCE_ID, BATTLEGROUND_RB, 0, true, true, TEAM_ALLIANCE);
    bg.AddTestParticipant(TestChar);
    bg.EndBattleground(PVP_TEAM_ALLIANCE);
    int logIndex = -1, statusIndex = -1;
    for (std::size_t i = 0; i < BgPacketCapture::Packets.size(); ++i)
    {
        if (BgPacketCapture::Packets[i].GetOpcode() == MSG_PVP_LOG_DATA && logIndex < 0)
            logIndex = static_cast<int>(i);
        else if (BgPacketCapture::Packets[i].GetOpcode() == SMSG_BATTLEFIELD_STATUS && statusIndex < 0)
            statusIndex = static_cast<int>(i);
    }

    ASSERT_GE(logIndex, 0);
    ASSERT_GT(statusIndex, logIndex);
    WorldPacket pkt(BgPacketCapture::Packets[logIndex]);
    uint8 type = 0, ended = 0, winner = 0;
    uint32 count = 0, bonusHonor = 0;
    pkt >> type >> ended >> winner >> count;
    pkt.rpos(pkt.rpos() + sizeof(uint64) + 3 * sizeof(uint32));
    pkt >> bonusHonor;
    EXPECT_EQ(ended, 1u);
    EXPECT_EQ(winner, uint8(PVP_TEAM_ALLIANCE));
    EXPECT_EQ(bonusHonor, bg.GetBonusHonorFromKill(WINNER_HONOR_FIRST));
}

// cppcheck-suppress syntaxError
TEST_F(BattlegroundRewardsAndPortTest, BattlefieldListRewardsUseBracketLevelsAndMinApLevel)
{
    if (!LoadBattlegroundDBCs())
        GTEST_SKIP() << "AC_DATA_DIR client DBCs not available";

    Battleground wsgTemplate, arenaTemplate;
    RegisterBgTemplate(wsgTemplate, BATTLEGROUND_WS, TEST_WSG_MAP_ID);
    RegisterBgTemplate(arenaTemplate, BATTLEGROUND_AA, TEST_ARENA_MAP_ID);
    CheckList(60, BATTLEGROUND_WS, 60, 69, 69, 0);
    CheckList(71, BATTLEGROUND_WS, 70, 79, 79, WINNER_ARENA_FIRST);
    CheckList(80, BATTLEGROUND_WS, 80, 85, 80, WINNER_ARENA_FIRST);
    CheckList(80, BATTLEGROUND_AA, 80, 84, 80, WINNER_ARENA_FIRST);
    CheckList(60, BATTLEGROUND_AB, 0, 0, 60, 0);
}

// cppcheck-suppress syntaxError
TEST_F(BattlegroundRewardsAndPortTest, BattlefieldPortAllowsLeaveQueueInCombatAndBlocksAccept)
{
    if (!LoadBattlegroundDBCs())
        GTEST_SKIP() << "AC_DATA_DIR client DBCs not available";

    Battleground wsgTemplate;
    RegisterBgTemplate(wsgTemplate, BATTLEGROUND_WS, TEST_WSG_MAP_ID);
    PvPDifficultyEntry const* bracket = GetBattlegroundBracketByLevel(TEST_WSG_MAP_ID, 80);
    ASSERT_NE(bracket, nullptr);

    ObjectAccessor::AddObject<Player>(TestChar);
    InObjectAccessor = true;
    auto& queue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_WS);
    queue.AddGroup(TestChar, nullptr, BATTLEGROUND_WS, bracket, 0, false, false, 0, 0);
    TestChar->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_WS);
    TestChar->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    SendPort(1);
    EXPECT_TRUE(TestChar->InBattlegroundQueue());
    ASSERT_EQ(BgPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BgPacketCapture::Packets[0].GetOpcode(), SMSG_NOTIFICATION);
    BgPacketCapture::Packets.clear();
    SendPort(0);
    EXPECT_FALSE(TestChar->InBattlegroundQueue());
    ASSERT_EQ(BgPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BgPacketCapture::Packets[0].GetOpcode(), SMSG_BATTLEFIELD_STATUS);
}

// cppcheck-suppress syntaxError
TEST_F(BattlegroundRewardsAndPortTest, LeaveQueueSendsTheMembersTheirOwnSlot)
{
    if (!LoadBattlegroundDBCs())
        GTEST_SKIP() << "AC_DATA_DIR client DBCs not available";

    Battleground wsgTemplate;
    RegisterBgTemplate(wsgTemplate, BATTLEGROUND_WS, TEST_WSG_MAP_ID);
    PvPDifficultyEntry const* bracket = GetBattlegroundBracketByLevel(TEST_WSG_MAP_ID, 80);
    ASSERT_NE(bracket, nullptr);

    auto* mateSession = new WorldSession(90812, "BgMate", 0, nullptr, SEC_PLAYER,
        EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
    mateSession->InitRBACDataForTest();
    auto* mate = new TestPlayer(mateSession);
    Mate = mate;
    mate->ForceInitValues(90812);
    mateSession->SetPlayer(mate);
    mate->SetMap(TestChar->GetMap());
    mate->AddToWorld();
    ObjectAccessor::AddObject<Player>(mate);
    ObjectAccessor::AddObject<Player>(TestChar);
    InObjectAccessor = true;

    auto& queue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_WS);
    GroupQueueInfo* info = queue.AddGroup(TestChar, nullptr, BATTLEGROUND_WS, bracket, 0, false, false, 0, 0);
    info->Players.insert(mate->GetGUID());
    queue.m_QueuedPlayers[mate->GetGUID()] = info;
    ASSERT_EQ(TestChar->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_WS), 0u);
    ASSERT_EQ(mate->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_AB), 0u);
    ASSERT_EQ(mate->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_WS), 1u);

    BgPacketCapture::Session = mateSession;
    SendPort(0);

    EXPECT_FALSE(mate->InBattlegroundQueueForBattlegroundQueueType(BATTLEGROUND_QUEUE_WS));
    EXPECT_EQ(BgPacketCapture::Packets.size(), 1u);
    if (!BgPacketCapture::Packets.empty())
    {
        uint32 slot = 99;
        BgPacketCapture::Packets[0] >> slot;
        EXPECT_EQ(slot, 1u);
    }
}

// cppcheck-suppress syntaxError
TEST(RemovedFromPvPQueuePacketTest, WritesReasonForGrantLevelAndXpGain)
{
    for (PvPQueueRemovalReason reason : { PVP_QUEUE_REMOVAL_GRANT_LEVEL, PVP_QUEUE_REMOVAL_XP_GAIN })
    {
        WorldPackets::Misc::RemovedFromPvPQueue packet(reason);
        WorldPacket data(*packet.Write());

        EXPECT_EQ(data.GetOpcode(), SMSG_REMOVED_FROM_PVP_QUEUE);
        ASSERT_EQ(data.size(), 4u);
        EXPECT_EQ(data.read<uint32>(), static_cast<uint32>(reason));
    }
}

// cppcheck-suppress syntaxError
TEST_F(BattlegroundRewardsAndPortTest, RemovePlayerFromAllQueuesClearsBgAndArenaAndKeepsActiveBg)
{
    // Active battleground slot without a queue entry must stay untouched and send no notice.
    ASSERT_EQ(TestChar->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_AB), 0u);
    sBattlegroundMgr->RemovePlayerFromAllQueues(TestChar, PVP_QUEUE_REMOVAL_XP_GAIN);
    EXPECT_TRUE(TestChar->InBattlegroundQueueForBattlegroundQueueType(BATTLEGROUND_QUEUE_AB));
    EXPECT_TRUE(BgPacketCapture::Packets.empty());
    TestChar->RemoveBattlegroundQueueId(BATTLEGROUND_QUEUE_AB);

    PvPDifficultyEntry bracket(TEST_WSG_MAP_ID, 0, 80, 80, 0);

    auto& wsQueue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_WS);
    auto& arenaQueue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_2v2);
    wsQueue.AddGroup(TestChar, nullptr, BATTLEGROUND_WS, &bracket, 0, false, false, 0, 0);
    arenaQueue.AddGroup(TestChar, nullptr, BATTLEGROUND_AA, &bracket, ARENA_TYPE_2v2, false, false, 0, 0);
    ASSERT_EQ(TestChar->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_WS), 0u);
    ASSERT_EQ(TestChar->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_2v2), 1u);

    sBattlegroundMgr->RemovePlayerFromAllQueues(TestChar, PVP_QUEUE_REMOVAL_XP_GAIN);

    EXPECT_FALSE(TestChar->InBattlegroundQueue());
    EXPECT_EQ(wsQueue.m_QueuedPlayers.count(TestChar->GetGUID()), 0u);
    EXPECT_EQ(arenaQueue.m_QueuedPlayers.count(TestChar->GetGUID()), 0u);

    ASSERT_EQ(BgPacketCapture::Packets.size(), 3u);
    for (uint32 slot = 0; slot < 2; ++slot)
    {
        WorldPacket status(BgPacketCapture::Packets[slot]);
        EXPECT_EQ(status.GetOpcode(), SMSG_BATTLEFIELD_STATUS);
        uint32 gotSlot = 99;
        uint64 bgGuid = 1;
        status >> gotSlot >> bgGuid;
        EXPECT_EQ(gotSlot, slot);
        EXPECT_EQ(bgGuid, 0u);
    }

    WorldPacket removed(BgPacketCapture::Packets[2]);
    EXPECT_EQ(removed.GetOpcode(), SMSG_REMOVED_FROM_PVP_QUEUE);
    ASSERT_EQ(removed.size(), 4u);
    EXPECT_EQ(removed.read<uint32>(), static_cast<uint32>(PVP_QUEUE_REMOVAL_XP_GAIN));
}

// cppcheck-suppress syntaxError
TEST_F(BattlegroundRewardsAndPortTest, RemovePlayerFromAllQueuesReleasesInviteWithoutDesertionAndKeepsMate)
{
    PvPDifficultyEntry bracket(TEST_WSG_MAP_ID, 0, 80, 80, 0);

    Battleground bg;
    bg.SetBgTypeID(BATTLEGROUND_WS);
    bg.SetInstanceID(TEST_BG_INSTANCE_ID);
    bg.SetMapId(TEST_WSG_MAP_ID);
    bg.SetStatus(STATUS_IN_PROGRESS);
    bg.SetMaxPlayersPerTeam(10);
    bg.IncreaseInvitedCount(TEAM_ALLIANCE);
    bg.IncreaseInvitedCount(TEAM_ALLIANCE);
    sBattlegroundMgr->AddBattleground(&bg);
    auto& wsQueue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_WS);

    // bg is on the stack: nothing may refer to it after the test, also when an assertion ends it early
    struct Cleanup
    {
        BattlegroundQueue& Queue;
        std::vector<ObjectGuid> Guids;

        ~Cleanup()
        {
            for (ObjectGuid const& guid : Guids)
                if (Queue.m_QueuedPlayers.count(guid))
                    Queue.RemovePlayer(guid, true);

            sBattlegroundMgr->RemoveFromBGFreeSlotQueue(BATTLEGROUND_WS, TEST_BG_INSTANCE_ID);
            sBattlegroundMgr->RemoveBattleground(BATTLEGROUND_WS, TEST_BG_INSTANCE_ID);
        }
    } cleanup{ wsQueue, { TestChar->GetGUID() } };

    auto* mateSession = new WorldSession(90813, "BgMate2", 0, nullptr, SEC_PLAYER,
        EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
    mateSession->InitRBACDataForTest();
    auto* mate = new TestPlayer(mateSession);
    Mate = mate;
    mate->ForceInitValues(90813);
    mateSession->SetPlayer(mate);
    mate->SetMap(TestChar->GetMap());
    mate->AddToWorld();
    ObjectAccessor::AddObject<Player>(mate);
    cleanup.Guids.push_back(mate->GetGUID());

    GroupQueueInfo* info = wsQueue.AddGroup(TestChar, nullptr, BATTLEGROUND_WS, &bracket, 0, false, false, 0, 0);
    info->teamId = TEAM_ALLIANCE;
    info->IsInvitedToBGInstanceGUID = TEST_BG_INSTANCE_ID;
    info->Players.insert(mate->GetGUID());
    wsQueue.m_QueuedPlayers[mate->GetGUID()] = info;
    ASSERT_EQ(TestChar->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_WS), 0u);
    TestChar->SetInviteForBattlegroundQueueType(BATTLEGROUND_QUEUE_WS, TEST_BG_INSTANCE_ID);
    ASSERT_EQ(mate->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_WS), 0u);

    auto* worldMock = static_cast<WorldMock*>(sWorld.get());
    ON_CALL(*worldMock, getBoolConfig(CONFIG_BATTLEGROUND_TRACK_DESERTERS)).WillByDefault(::testing::Return(true));

    sBattlegroundMgr->RemovePlayerFromAllQueues(TestChar, PVP_QUEUE_REMOVAL_XP_GAIN);

    EXPECT_FALSE(TestChar->InBattlegroundQueue());
    EXPECT_TRUE(mate->InBattlegroundQueueForBattlegroundQueueType(BATTLEGROUND_QUEUE_WS));
    EXPECT_EQ(wsQueue.m_QueuedPlayers.count(mate->GetGUID()), 1u);
    EXPECT_EQ(bg.GetInvitedCount(TEAM_ALLIANCE), 1u);
    EXPECT_EQ(CharacterDatabase.PopQueuedOperationForTest(), nullptr);

    ASSERT_EQ(BgPacketCapture::Packets.size(), 2u);
    EXPECT_EQ(BgPacketCapture::Packets[0].GetOpcode(), SMSG_BATTLEFIELD_STATUS);
    EXPECT_EQ(BgPacketCapture::Packets[1].GetOpcode(), SMSG_REMOVED_FROM_PVP_QUEUE);
    EXPECT_EQ(BgPacketCapture::Packets[1].read<uint32>(), static_cast<uint32>(PVP_QUEUE_REMOVAL_XP_GAIN));
}
