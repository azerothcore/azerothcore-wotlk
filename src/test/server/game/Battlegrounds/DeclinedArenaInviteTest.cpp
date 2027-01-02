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
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "BattlegroundQueue.h"
#include "DBCEnums.h"
#include "DBCStore.h"
#include "DBCStructure.h"
#include "GameTime.h"
#include "ObjectGuid.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "WorldConfig.h"
#include "IntegrationTestFixture.h"
#include <vector>

extern DBCStorage<PvPDifficultyEntry> sPvPDifficultyStore;

namespace
{
constexpr uint32 TEST_ARENA_NA_MAP_ID = 559;
constexpr uint32 TEST_ARENA_BRACKET_DBC_ID = 915901;
constexpr uint32 TEST_INSTANCE_NA_LOOKUP = 915001;
constexpr uint32 TEST_INSTANCE_WS_LOOKUP = 915002;
constexpr uint32 TEST_INSTANCE_DECLINE_EMPTY = 915003;
constexpr uint32 TEST_INSTANCE_NO_BACKFILL = 915004;

class ArenaQueueUpdateSpy : public AllBattlegroundScript
{
public:
    ArenaQueueUpdateSpy()
        : AllBattlegroundScript("DeclinedArenaQueueUpdateSpy",
              { ALLBATTLEGROUNDHOOK_ON_QUEUE_UPDATE, ALLBATTLEGROUNDHOOK_ON_QUEUE_UPDATE_VALIDITY })
    {
    }

    void OnQueueUpdate(BattlegroundQueue* /*queue*/, uint32 /*diff*/, BattlegroundTypeId /*bgTypeId*/,
        BattlegroundBracketId /*bracketId*/, uint8 /*arenaType*/, bool /*isRated*/, uint32 /*arenaRating*/) override
    {
        if (Active)
            ++Calls;
    }

    bool OnQueueUpdateValidity(BattlegroundQueue* /*queue*/, uint32 /*diff*/, BattlegroundTypeId /*bgTypeId*/,
        BattlegroundBracketId /*bracketId*/, uint8 /*arenaType*/, bool /*isRated*/, uint32 /*arenaRating*/) override
    {
        return !Active;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ArenaQueueUpdateSpy();
    }

    inline static ArenaQueueUpdateSpy* Instance = nullptr;
    inline static bool Active = false;
    inline static uint32 Calls = 0;
};

class DeclinedArenaInviteTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ArenaQueueUpdateSpy::EnsureRegistered();
        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ARENA_QUEUE_ANNOUNCER_ENABLE)).WillByDefault(Return(false));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ARENA_AUTO_DISTRIBUTE_POINTS)).WillByDefault(Return(false));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_BATTLEGROUND_INVITATION_TYPE))
            .WillByDefault(Return(BG_QUEUE_INVITATION_TYPE_NO_BALANCE));

        sBattlegroundMgr->DeleteAllBattlegrounds();
        sBattlegroundMgr->Update(0);

        ArenaQueueUpdateSpy::Calls = 0;
        ArenaQueueUpdateSpy::Active = false;
    }

    void TearDown() override
    {
        ArenaQueueUpdateSpy::Active = false;
        ArenaQueueUpdateSpy::Calls = 0;

        BattlegroundQueue& queue = ArenaQueue();
        for (ObjectGuid const& guid : _queuedGuids)
        {
            if (queue.m_QueuedPlayers.count(guid))
                queue.RemovePlayer(guid, false);
        }
        _queuedGuids.clear();

        sPvPDifficultyStore.SetEntry(TEST_ARENA_BRACKET_DBC_ID, nullptr);
        sBattlegroundMgr->DeleteAllBattlegrounds();
        sBattlegroundMgr->Update(0);

        IntegrationTestFixture::TearDown();
    }

    static BattlegroundQueue& ArenaQueue()
    {
        return sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_2v2);
    }

    static void ConfigureArena(Battleground& bg, BattlegroundTypeId bgTypeId, uint32 instanceId, uint32 mapId,
        bool isRated, BattlegroundStatus status)
    {
        bg.SetBgTypeID(bgTypeId);
        bg.SetInstanceID(instanceId);
        bg.SetMapId(mapId);
        bg.SetArenaorBGType(true);
        bg.SetArenaType(ARENA_TYPE_2v2);
        bg.SetRated(isRated);
        bg.SetMaxPlayersPerTeam(ARENA_TYPE_2v2);
        bg.SetLevelRange(80, 80);
        bg.SetStatus(status);
        sBattlegroundMgr->AddBattleground(&bg);
    }

    GroupQueueInfo* QueueArenaGroup(BattlegroundQueue& queue, TeamId teamId, BattlegroundQueueGroupTypes groupType,
        uint32 invitedInstanceId, bool isRated, std::vector<ObjectGuid> const& players)
    {
        auto* ginfo = new GroupQueueInfo();
        ginfo->teamId = teamId;
        ginfo->RealTeamID = teamId;
        ginfo->BgTypeId = BATTLEGROUND_AA;
        ginfo->IsRated = isRated;
        ginfo->ArenaType = ARENA_TYPE_2v2;
        ginfo->ArenaTeamId = 0;
        ginfo->JoinTime = 0;
        ginfo->RemoveInviteTime = GameTime::GetGameTimeMS().count() + INVITE_ACCEPT_WAIT_TIME;
        ginfo->IsInvitedToBGInstanceGUID = invitedInstanceId;
        ginfo->BracketId = BG_BRACKET_ID_FIRST;
        ginfo->GroupType = groupType;

        for (ObjectGuid const& guid : players)
        {
            ginfo->Players.emplace(guid);
            queue.m_QueuedPlayers[guid] = ginfo;
            _queuedGuids.push_back(guid);
        }

        queue.m_QueuedGroups[BG_BRACKET_ID_FIRST][groupType].push_back(ginfo);
        return ginfo;
    }

private:
    std::vector<ObjectGuid> _queuedGuids;
};
}

// cppcheck-suppress syntaxError
TEST_F(DeclinedArenaInviteTest, GetBattlegroundFindsConcreteArenaViaAllArenasType)
{
    Battleground arena;
    ConfigureArena(arena, BATTLEGROUND_NA, TEST_INSTANCE_NA_LOOKUP, TEST_ARENA_NA_MAP_ID, false, STATUS_WAIT_JOIN);

    Battleground bg;
    bg.SetBgTypeID(BATTLEGROUND_WS);
    bg.SetInstanceID(TEST_INSTANCE_WS_LOOKUP);
    bg.SetArenaorBGType(false);
    bg.SetStatus(STATUS_WAIT_JOIN);
    sBattlegroundMgr->AddBattleground(&bg);

    EXPECT_EQ(sBattlegroundMgr->GetBattleground(TEST_INSTANCE_NA_LOOKUP, BATTLEGROUND_AA), &arena);
    EXPECT_EQ(sBattlegroundMgr->GetBattleground(TEST_INSTANCE_WS_LOOKUP, BATTLEGROUND_AA), nullptr);
}

TEST_F(DeclinedArenaInviteTest, RemovePlayerLowersArenaInvitedCountAndMarksEmptyArenaForDeletion)
{
    Battleground arena;
    ConfigureArena(arena, BATTLEGROUND_NA, TEST_INSTANCE_DECLINE_EMPTY, TEST_ARENA_NA_MAP_ID, false, STATUS_WAIT_JOIN);
    arena.IncreaseInvitedCount(TEAM_ALLIANCE);
    arena.IncreaseInvitedCount(TEAM_HORDE);

    ObjectGuid const allianceGuid = ObjectGuid::Create<HighGuid::Player>(915101);
    ObjectGuid const hordeGuid = ObjectGuid::Create<HighGuid::Player>(915102);

    BattlegroundQueue& queue = ArenaQueue();
    QueueArenaGroup(queue, TEAM_ALLIANCE, BG_QUEUE_NORMAL_ALLIANCE, TEST_INSTANCE_DECLINE_EMPTY, false,
        { allianceGuid });
    QueueArenaGroup(queue, TEAM_HORDE, BG_QUEUE_NORMAL_HORDE, TEST_INSTANCE_DECLINE_EMPTY, false, { hordeGuid });

    queue.RemovePlayer(allianceGuid, true);

    EXPECT_EQ(arena.GetInvitedCount(TEAM_ALLIANCE), 0u);
    EXPECT_EQ(arena.GetInvitedCount(TEAM_HORDE), 1u);

    arena.Update(BATTLEGROUND_UPDATE_INTERVAL);
    EXPECT_FALSE(arena.ToBeDeleted());

    queue.RemovePlayer(hordeGuid, true);

    EXPECT_EQ(arena.GetInvitedCount(TEAM_HORDE), 0u);

    arena.Update(BATTLEGROUND_UPDATE_INTERVAL);
    EXPECT_TRUE(arena.ToBeDeleted());
}

TEST_F(DeclinedArenaInviteTest, DecliningArenaInviteDoesNotRequeueOrScheduleQueueUpdate)
{
    sPvPDifficultyStore.SetEntry(TEST_ARENA_BRACKET_DBC_ID,
        new PvPDifficultyEntry(TEST_ARENA_NA_MAP_ID, BG_BRACKET_ID_FIRST, 80, 80, 0));

    Battleground arenaTemplate;
    ConfigureArena(arenaTemplate, BATTLEGROUND_NA, 0, TEST_ARENA_NA_MAP_ID, false, STATUS_NONE);

    Battleground arena;
    ConfigureArena(arena, BATTLEGROUND_NA, TEST_INSTANCE_NO_BACKFILL, TEST_ARENA_NA_MAP_ID, false, STATUS_WAIT_JOIN);
    arena.IncreaseInvitedCount(TEAM_ALLIANCE);
    arena.IncreaseInvitedCount(TEAM_ALLIANCE);
    arena.IncreaseInvitedCount(TEAM_HORDE);
    arena.IncreaseInvitedCount(TEAM_HORDE);

    ObjectGuid const declinerGuid = ObjectGuid::Create<HighGuid::Player>(915201);
    ObjectGuid const teammateGuid = ObjectGuid::Create<HighGuid::Player>(915202);
    ObjectGuid const waiterGuid = ObjectGuid::Create<HighGuid::Player>(915203);

    BattlegroundQueue& queue = ArenaQueue();
    QueueArenaGroup(queue, TEAM_ALLIANCE, BG_QUEUE_NORMAL_ALLIANCE, TEST_INSTANCE_NO_BACKFILL, false,
        { declinerGuid, teammateGuid });
    GroupQueueInfo* waitingGroup = QueueArenaGroup(queue, TEAM_ALLIANCE, BG_QUEUE_NORMAL_ALLIANCE, 0, false,
        { waiterGuid });

    ArenaQueueUpdateSpy::Active = true;
    queue.RemovePlayer(declinerGuid, true);
    sBattlegroundMgr->Update(0);

    EXPECT_EQ(arena.GetInvitedCount(TEAM_ALLIANCE), 1u);
    EXPECT_EQ(arena.GetInvitedCount(TEAM_HORDE), 2u);
    EXPECT_TRUE(sBattlegroundMgr->GetBGFreeSlotQueueStore(BATTLEGROUND_NA).empty());
    EXPECT_TRUE(sBattlegroundMgr->GetBGFreeSlotQueueStore(BATTLEGROUND_AA).empty());
    EXPECT_EQ(ArenaQueueUpdateSpy::Calls, 0u);
    EXPECT_EQ(waitingGroup->IsInvitedToBGInstanceGUID, 0u);
}
