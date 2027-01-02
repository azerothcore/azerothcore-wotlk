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

#include "GameTime.h"
#include "LFG.h"
#include "LFGMgr.h"
#include "LFGQueue.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <initializer_list>
#include <iterator>
#include <utility>
#include <vector>

using namespace testing;

class LFGQueueTest : public ::testing::Test
{
protected:
    static ObjectGuid MakePlayerGuid(ObjectGuid::LowType low)
    {
        return ObjectGuid::Create<HighGuid::Player>(low);
    }

    static lfg::Lfg5Guids MakeCompatible(std::initializer_list<ObjectGuid> guids, lfg::LfgRolesMap const& roles)
    {
        lfg::Lfg5Guids entry;
        for (ObjectGuid guid : guids)
            entry.insert(guid);

        entry.addRoles(roles);
        return entry;
    }

    static void PushCompatibleDirect(lfg::LFGQueue& queue, lfg::Lfg5Guids const& entry, bool toFront = false)
    {
        queue.AddToCompatibles(entry);
        if (!queue.CompatibleTempList.empty())
        {
            auto insertPos = toFront ? queue.CompatibleList.begin() : queue.CompatibleList.end();
            queue.CompatibleList.insert(insertPos, std::make_move_iterator(queue.CompatibleTempList.begin()),
                std::make_move_iterator(queue.CompatibleTempList.end()));
            queue.CompatibleTempList.clear();
            ++queue._compatiblesGeneration;
            if (queue._hasUnresolvedEmptyBestCompatible)
                queue._needsBestCompatibleScan = true;
        }
    }

    static lfg::LfgQueueDataContainer& GetQueueData(lfg::LFGQueue& queue)
    {
        return queue.QueueDataStore;
    }

    static lfg::LfgCompatibleContainer& GetCompatibles(lfg::LFGQueue& queue)
    {
        return queue.CompatibleList;
    }

    static bool NeedsBestCompatibleScan(lfg::LFGQueue const& queue)
    {
        return queue._needsBestCompatibleScan;
    }

    static bool HasEmptyCompatibles(lfg::LFGQueue const& queue)
    {
        return queue._hasEmptyCompatibles;
    }

    static bool HasUnresolvedEmptyBest(lfg::LFGQueue const& queue)
    {
        return queue._hasUnresolvedEmptyBestCompatible;
    }

    static uint64 GetCompatiblesGeneration(lfg::LFGQueue const& queue)
    {
        return queue._compatiblesGeneration;
    }

    static uint64 GetLastCheckedGeneration(lfg::LFGQueue const& queue)
    {
        return queue._lastCheckedGeneration;
    }
};

class LFGDungeonCooldownTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        _originalWorld = sWorld.release();
        _worldMock = new NiceMock<WorldMock>();
        sWorld.reset(_worldMock);

        ON_CALL(*_worldMock, getBoolConfig(_)).WillByDefault(Return(false));
        ON_CALL(*_worldMock, getIntConfig(_)).WillByDefault(Return(0));
        ON_CALL(*_worldMock, getIntConfig(CONFIG_LFG_OPTIONSMASK))
            .WillByDefault(Return(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER));
        ON_CALL(*_worldMock, getIntConfig(CONFIG_LFG_DUNGEON_SELECTION_COOLDOWN)).WillByDefault(Return(1));

        _manager = new lfg::LFGMgr();
    }

    void TearDown() override
    {
        delete _manager;
        _manager = nullptr;

        IWorld* currentWorld = sWorld.release();
        delete currentWorld;
        _worldMock = nullptr;

        sWorld.reset(_originalWorld);
        _originalWorld = nullptr;
    }

    void InsertCooldownAt(ObjectGuid guid, uint32 dungeonId, TimePoint completionTime)
    {
        _manager->DungeonCooldownStore[guid][dungeonId] = completionTime;
    }

    std::size_t CooldownPlayerCount() const
    {
        return _manager->DungeonCooldownStore.size();
    }

    uint32 CleanupTimer() const
    {
        return _manager->_dungeonCooldownCleanupTimer;
    }

    IWorld* _originalWorld = nullptr;
    NiceMock<WorldMock>* _worldMock = nullptr;
    lfg::LFGMgr* _manager = nullptr;
};

TEST_F(LFGQueueTest, DirtySkipAndWakeOnEveryQueueMutation)
{
    GameTime::UpdateGameTimers();
    time_t const now = GameTime::GetGameTime().count();

    lfg::LFGQueue queue;
    ObjectGuid const p1 = MakePlayerGuid(101);
    ObjectGuid const p2 = MakePlayerGuid(102);
    ObjectGuid const p3 = MakePlayerGuid(103);

    lfg::LfgDungeonSet dungeons{ 261 };
    queue.AddQueueData(p1, now, dungeons, { { p1, lfg::PLAYER_ROLE_TANK } });
    EXPECT_TRUE(NeedsBestCompatibleScan(queue));

    // First timer tick scans and marks p1 unresolved empty (no compatibles added yet)
    queue.UpdateQueueTimers(50);
    EXPECT_FALSE(NeedsBestCompatibleScan(queue));
    EXPECT_TRUE(HasUnresolvedEmptyBest(queue));
    EXPECT_EQ(GetLastCheckedGeneration(queue), GetCompatiblesGeneration(queue));

    // Unchanged tick stays clean and skips redundant scans
    queue.UpdateQueueTimers(50);
    EXPECT_FALSE(NeedsBestCompatibleScan(queue));
    EXPECT_TRUE(HasUnresolvedEmptyBest(queue));

    // Adding a compatible bumps generation and wakes the scan on the next tick
    PushCompatibleDirect(queue,
        MakeCompatible({ p1, p2 }, { { p1, lfg::PLAYER_ROLE_TANK }, { p2, lfg::PLAYER_ROLE_HEALER } }));
    EXPECT_TRUE(NeedsBestCompatibleScan(queue));
    queue.UpdateQueueTimers(50);
    EXPECT_FALSE(NeedsBestCompatibleScan(queue));
    EXPECT_FALSE(HasUnresolvedEmptyBest(queue));
    ASSERT_EQ(GetQueueData(queue)[p1].bestCompatible.size(), 2u);

    // Add p2 and p3; removing p2 invalidates p1's bestCompatible and wakes a rescan
    queue.AddQueueData(p2, now, dungeons, { { p2, lfg::PLAYER_ROLE_HEALER } });
    queue.AddQueueData(p3, now, dungeons, { { p3, lfg::PLAYER_ROLE_DAMAGE } });
    PushCompatibleDirect(queue,
        MakeCompatible({ p1, p3 }, { { p1, lfg::PLAYER_ROLE_TANK }, { p3, lfg::PLAYER_ROLE_DAMAGE } }), true);
    EXPECT_TRUE(GetCompatibles(queue).front().hasGuid(p3));

    queue.RemoveFromQueue(p2);
    EXPECT_TRUE(HasEmptyCompatibles(queue));
    EXPECT_TRUE(NeedsBestCompatibleScan(queue));
    EXPECT_TRUE(GetQueueData(queue)[p1].bestCompatible.empty());

    // Next tick compacts tombstones and picks {p1, p3} as p1's new bestCompatible
    queue.UpdateQueueTimers(50);
    EXPECT_FALSE(HasEmptyCompatibles(queue));
    EXPECT_FALSE(NeedsBestCompatibleScan(queue));
    EXPECT_EQ(GetCompatibles(queue).size(), 1u);
    EXPECT_EQ(GetQueueData(queue)[p1].bestCompatible.size(), 2u);
    EXPECT_TRUE(GetQueueData(queue)[p1].bestCompatible.hasGuid(p3));

    // Missing guid in GetJoinTime does not insert a phantom QueueDataStore entry
    ObjectGuid const missing = MakePlayerGuid(999);
    std::size_t const sizeBefore = GetQueueData(queue).size();
    (void)queue.GetJoinTime(missing);
    EXPECT_EQ(GetQueueData(queue).size(), sizeBefore);

    // Removing remaining queue data resets flags cleanly
    queue.RemoveQueueData(p1);
    queue.RemoveQueueData(p3);
    EXPECT_TRUE(GetQueueData(queue).empty());
    EXPECT_FALSE(NeedsBestCompatibleScan(queue));
    EXPECT_FALSE(HasUnresolvedEmptyBest(queue));
}

TEST_F(LFGDungeonCooldownTest, CleanupIsThrottledWhileFilterIgnoresExpiredImmediately)
{
    GameTime::UpdateGameTimers();
    TimePoint const now = GameTime::Now();
    ObjectGuid const p1 = ObjectGuid::Create<HighGuid::Player>(501);
    ObjectGuid const p2 = ObjectGuid::Create<HighGuid::Player>(502);

    // p1 completed dungeon 100 two minutes ago (expired for 1-minute cooldown)
    // p2 completed dungeon 101 five seconds ago (still active)
    InsertCooldownAt(p1, 100, now - Seconds(120));
    InsertCooldownAt(p2, 101, now - Seconds(5));
    ASSERT_EQ(CooldownPlayerCount(), 2u);

    // Before the 60s cleanup timer fires, Update(50, 0) skips sweeping DungeonCooldownStore
    _manager->Update(50, 0);
    EXPECT_EQ(CleanupTimer(), 50u);
    EXPECT_EQ(CooldownPlayerCount(), 2u);

    // FilterCooldownDungeons still ignores p1's expired cooldown immediately while enforcing p2's active cooldown
    lfg::LfgDungeonSet const candidates{ 100, 101, 102 };
    lfg::LfgRolesMap const roles{ { p1, lfg::PLAYER_ROLE_TANK }, { p2, lfg::PLAYER_ROLE_HEALER } };
    lfg::LfgDungeonSet const filtered = _manager->FilterCooldownDungeons(candidates, roles);
    EXPECT_TRUE(filtered.contains(100));
    EXPECT_FALSE(filtered.contains(101));
    EXPECT_TRUE(filtered.contains(102));

    // Advancing to 59,950ms total does not sweep yet
    _manager->Update(59900, 0);
    EXPECT_EQ(CooldownPlayerCount(), 2u);

    // Crossing 60,000ms sweeps expired p1 while keeping active p2
    _manager->Update(50, 0);
    EXPECT_EQ(CleanupTimer(), 0u);
    EXPECT_EQ(CooldownPlayerCount(), 1u);

    // ClearDungeonCooldowns empties store and resets timer
    _manager->Update(500, 0);
    EXPECT_EQ(CleanupTimer(), 500u);
    _manager->ClearDungeonCooldowns();
    EXPECT_EQ(CooldownPlayerCount(), 0u);
    EXPECT_EQ(CleanupTimer(), 0u);
}

TEST(Lfg5GuidsTest, MoveAndSelfAssignmentPreserveRolesWithoutLeak)
{
    ObjectGuid const g1 = ObjectGuid::Create<HighGuid::Player>(1);
    ObjectGuid const g2 = ObjectGuid::Create<HighGuid::Player>(2);
    lfg::LfgRolesMap roles{ { g1, lfg::PLAYER_ROLE_TANK }, { g2, lfg::PLAYER_ROLE_HEALER } };

    lfg::Lfg5Guids original;
    original.insert(g2);
    original.insert(g1);
    original.addRoles(roles);

    // Self copy assignment must be safe and preserve roles
    lfg::Lfg5Guids& selfRef = original;
    original = selfRef;
    ASSERT_NE(original.roles, nullptr);
    EXPECT_EQ(original.size(), 2u);
    EXPECT_EQ(original.roles->size(), 2u);

    // Move construction transfers ownership cleanly
    lfg::Lfg5Guids moved(std::move(original));
    EXPECT_TRUE(original.empty());
    EXPECT_EQ(original.roles, nullptr);
    ASSERT_NE(moved.roles, nullptr);
    EXPECT_EQ(moved.size(), 2u);
    EXPECT_EQ(moved.front(), g1);

    // Vector growth and erase_if use noexcept move without leaking
    std::vector<lfg::Lfg5Guids> vec;
    for (uint32 i = 0; i < 64; ++i)
    {
        lfg::Lfg5Guids entry;
        entry.insert(ObjectGuid::Create<HighGuid::Player>(i + 10));
        entry.addRoles({ { ObjectGuid::Create<HighGuid::Player>(i + 10), lfg::PLAYER_ROLE_DAMAGE } });
        vec.push_back(std::move(entry));
    }

    vec[10].clear();
    vec[25].clear();
    std::erase_if(vec, [](lfg::Lfg5Guids const& entry) { return entry.empty(); });
    EXPECT_EQ(vec.size(), 62u);
    for (lfg::Lfg5Guids const& entry : vec)
    {
        ASSERT_NE(entry.roles, nullptr);
        EXPECT_FALSE(entry.empty());
    }
}
