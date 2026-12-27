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

#include "SynchConnectionWaiter.h"
#include "Transaction.h"
#include "gtest/gtest.h"
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

#if defined(__linux__)
#include <time.h>
#endif

namespace
{
using namespace std::chrono_literals;

constexpr int TEST_ER_DUP_ENTRY = 1062;
constexpr int TEST_ER_LOCK_DEADLOCK = 1213;

struct FakeSynchConnection
{
    explicit FakeSynchConnection(std::size_t id) : Id(id) { }

    bool LockIfReady()
    {
        return Mutex.try_lock();
    }

    void Unlock()
    {
        Mutex.unlock();
    }

    std::size_t Id;
    std::mutex Mutex;
};

class ScriptedTransactionTask : public TransactionTask
{
public:
    ScriptedTransactionTask(std::shared_ptr<TransactionBase> trans, std::function<int()> tryExecute)
        : TransactionTask(std::move(trans)), _tryExecute(std::move(tryExecute))
    {
    }

    bool RunExecute()
    {
        return Execute();
    }

protected:
    int TryExecute() override
    {
        ++Attempts;
        return _tryExecute();
    }

public:
    std::atomic<int> Attempts{0};

private:
    std::function<int()> _tryExecute;
};

class ScriptedTransactionWithResultTask : public TransactionWithResultTask
{
public:
    ScriptedTransactionWithResultTask(std::shared_ptr<TransactionBase> trans, std::function<int()> tryExecute)
        : TransactionWithResultTask(std::move(trans)), _tryExecute(std::move(tryExecute))
    {
    }

    bool RunExecute()
    {
        return Execute();
    }

protected:
    int TryExecute() override
    {
        ++Attempts;
        return _tryExecute();
    }

public:
    std::atomic<int> Attempts{0};

private:
    std::function<int()> _tryExecute;
};
} // namespace

TEST(SynchConnectionWaiterTest, SingleConnectionMutualExclusionAndWakeup)
{
    SynchConnectionWaiter waiter;
    std::vector<std::unique_ptr<FakeSynchConnection>> connections;
    connections.push_back(std::make_unique<FakeSynchConnection>(0));

    constexpr int threadCount = 12;
    constexpr int iterationsPerThread = 400;

    std::atomic<int> activeCount{0};
    std::atomic<int> maxConcurrent{0};
    std::atomic<int> completed{0};

    std::vector<std::thread> threads;
    threads.reserve(threadCount);
    for (int t = 0; t < threadCount; ++t)
    {
        threads.emplace_back([&]
        {
            for (int i = 0; i < iterationsPerThread; ++i)
            {
                FakeSynchConnection* conn = waiter.Acquire(connections, [](FakeSynchConnection* c)
                {
                    return c->LockIfReady();
                });

                int const current = activeCount.fetch_add(1, std::memory_order_acq_rel) + 1;
                int prevMax = maxConcurrent.load(std::memory_order_relaxed);
                while (current > prevMax && !maxConcurrent.compare_exchange_weak(prevMax, current))
                {
                }

                completed.fetch_add(1, std::memory_order_relaxed);
                activeCount.fetch_sub(1, std::memory_order_acq_rel);

                waiter.Release([conn] { conn->Unlock(); });
            }
        });
    }

    for (std::thread& thread : threads)
        thread.join();

    EXPECT_EQ(maxConcurrent.load(), 1);
    EXPECT_EQ(completed.load(), threadCount * iterationsPerThread);
}

TEST(SynchConnectionWaiterTest, RoundRobinAcrossMultipleConnections)
{
    SynchConnectionWaiter waiter;
    std::vector<std::unique_ptr<FakeSynchConnection>> connections;
    for (std::size_t i = 0; i < 4; ++i)
        connections.push_back(std::make_unique<FakeSynchConnection>(i));

    for (std::size_t i = 0; i < 12; ++i)
    {
        FakeSynchConnection* conn = waiter.Acquire(connections, [](FakeSynchConnection* c)
        {
            return c->LockIfReady();
        });

        ASSERT_NE(conn, nullptr);
        EXPECT_EQ(conn->Id, i % 4);
        waiter.Release([conn] { conn->Unlock(); });
    }

    waiter.Reset();
    FakeSynchConnection* first = waiter.Acquire(connections, [](FakeSynchConnection* c)
    {
        return c->LockIfReady();
    });

    ASSERT_NE(first, nullptr);
    EXPECT_EQ(first->Id, 0u);
    waiter.Release([first] { first->Unlock(); });
}

TEST(SynchConnectionWaiterTest, ConcurrentKeepAliveDirectLockNoMissedWakeup)
{
    SynchConnectionWaiter waiter;
    std::vector<std::unique_ptr<FakeSynchConnection>> connections;
    connections.push_back(std::make_unique<FakeSynchConnection>(0));
    connections.push_back(std::make_unique<FakeSynchConnection>(1));

    constexpr int workerThreads = 8;
    constexpr int iterations = 500;
    std::atomic<bool> stopKeepAlive{false};
    std::atomic<int> totalAcquired{0};

    std::thread keepAlive([&]
    {
        while (!stopKeepAlive.load(std::memory_order_relaxed))
        {
            for (auto const& conn : connections)
            {
                if (conn->LockIfReady())
                    waiter.Release([c = conn.get()] { c->Unlock(); });
            }
        }
    });

    std::vector<std::thread> workers;
    workers.reserve(workerThreads);
    for (int w = 0; w < workerThreads; ++w)
    {
        workers.emplace_back([&]
        {
            for (int i = 0; i < iterations; ++i)
            {
                FakeSynchConnection* conn = waiter.Acquire(connections, [](FakeSynchConnection* c)
                {
                    return c->LockIfReady();
                });

                totalAcquired.fetch_add(1, std::memory_order_relaxed);
                waiter.Release([conn] { conn->Unlock(); });
            }
        });
    }

    for (std::thread& worker : workers)
        worker.join();

    stopKeepAlive.store(true, std::memory_order_relaxed);
    keepAlive.join();

    EXPECT_EQ(totalAcquired.load(), workerThreads * iterations);
}

#if defined(__linux__)
TEST(SynchConnectionWaiterTest, ContendedWaiterSleepsInsteadOfBusySpinning)
{
    SynchConnectionWaiter waiter;
    std::vector<std::unique_ptr<FakeSynchConnection>> connections;
    connections.push_back(std::make_unique<FakeSynchConnection>(0));

    FakeSynchConnection* held = waiter.Acquire(connections, [](FakeSynchConnection* c)
    {
        return c->LockIfReady();
    });

    std::atomic<bool> waiterStarted{false};
    std::atomic<int64_t> waiterCpuNs{0};

    std::thread waiterThread([&]
    {
        timespec start{};
        timespec end{};
        clock_gettime(CLOCK_THREAD_CPUTIME_ID, &start);
        waiterStarted.store(true, std::memory_order_release);

        FakeSynchConnection* conn = waiter.Acquire(connections, [](FakeSynchConnection* c)
        {
            return c->LockIfReady();
        });

        clock_gettime(CLOCK_THREAD_CPUTIME_ID, &end);
        waiter.Release([conn] { conn->Unlock(); });

        int64_t const elapsedNs =
            (static_cast<int64_t>(end.tv_sec) - static_cast<int64_t>(start.tv_sec)) * 1000000000LL +
            (static_cast<int64_t>(end.tv_nsec) - static_cast<int64_t>(start.tv_nsec));
        waiterCpuNs.store(elapsedNs, std::memory_order_release);
    });

    while (!waiterStarted.load(std::memory_order_acquire))
        std::this_thread::yield();

    std::this_thread::sleep_for(50ms);
    waiter.Release([held] { held->Unlock(); });
    waiterThread.join();

    // A busy-spin loop would consume ~50 ms of thread CPU time; a CV wait uses sub-millisecond CPU.
    EXPECT_LT(waiterCpuNs.load(std::memory_order_acquire), 15000000LL);
}
#endif

TEST(TransactionDeadlockRetryTest, SucceedsImmediatelyWithoutRetry)
{
    auto trans = std::make_shared<TransactionBase>();
    trans->Append("SELECT 1");

    ScriptedTransactionTask task(trans, [] { return 0; });
    EXPECT_TRUE(task.RunExecute());
    EXPECT_EQ(task.Attempts.load(), 1);
    EXPECT_EQ(trans->GetSize(), 1u);
}

TEST(TransactionDeadlockRetryTest, NonDeadlockErrorFailsImmediatelyAndCleansUp)
{
    auto trans = std::make_shared<TransactionBase>();
    trans->Append("INSERT INTO dummy VALUES (1)");

    ScriptedTransactionTask task(trans, [] { return TEST_ER_DUP_ENTRY; });
    EXPECT_FALSE(task.RunExecute());
    EXPECT_EQ(task.Attempts.load(), 1);
    EXPECT_EQ(trans->GetSize(), 0u);
}

TEST(TransactionDeadlockRetryTest, DeadlockRetriesWithBackoffAndSucceeds)
{
    auto trans = std::make_shared<TransactionBase>();
    trans->Append("UPDATE dummy SET x = 1");

    std::atomic<int> call{0};
    auto const start = std::chrono::steady_clock::now();

    ScriptedTransactionTask task(trans, [&]
    {
        return call.fetch_add(1) < 3 ? TEST_ER_LOCK_DEADLOCK : 0;
    });

    EXPECT_TRUE(task.RunExecute());
    auto const elapsed = std::chrono::steady_clock::now() - start;

    EXPECT_EQ(task.Attempts.load(), 4);
    EXPECT_GE(elapsed, 12ms);
    EXPECT_EQ(trans->GetSize(), 1u);
}

TEST(TransactionDeadlockRetryTest, DeadlockStopsWhenRetryHitsNonDeadlockError)
{
    auto trans = std::make_shared<TransactionBase>();
    trans->Append("UPDATE dummy SET x = 1");

    std::atomic<int> call{0};
    ScriptedTransactionTask task(trans, [&]
    {
        return call.fetch_add(1) == 0 ? TEST_ER_LOCK_DEADLOCK : TEST_ER_DUP_ENTRY;
    });

    EXPECT_FALSE(task.RunExecute());
    EXPECT_EQ(task.Attempts.load(), 2);
    EXPECT_EQ(trans->GetSize(), 0u);
}

TEST(TransactionDeadlockRetryTest, BackoffReleasesDeadlockLockForUnrelatedRetry)
{
    auto transA = std::make_shared<TransactionBase>();
    transA->Append("UPDATE a SET x = 1");
    auto transB = std::make_shared<TransactionBase>();
    transB->Append("UPDATE b SET x = 1");

    std::atomic<bool> taskBCompleted{false};
    std::atomic<int> taskARetries{0};

    ScriptedTransactionTask taskA(transA, [&]
    {
        int const n = taskARetries.fetch_add(1);
        if (n >= 2 && taskBCompleted.load(std::memory_order_acquire))
            return 0;

        return TEST_ER_LOCK_DEADLOCK;
    });

    std::atomic<int> taskBCalls{0};
    ScriptedTransactionTask taskB(transB, [&]
    {
        return taskBCalls.fetch_add(1) == 0 ? TEST_ER_LOCK_DEADLOCK : 0;
    });

    std::thread threadA([&] { EXPECT_TRUE(taskA.RunExecute()); });

    while (taskARetries.load(std::memory_order_acquire) < 2)
        std::this_thread::yield();

    // Task A is repeatedly deadlocking and sleeping in backoff; Task B must acquire _deadlockLock
    // during Task A's backoff sleep and complete immediately.
    EXPECT_TRUE(taskB.RunExecute());
    taskBCompleted.store(true, std::memory_order_release);

    threadA.join();
    EXPECT_EQ(taskB.Attempts.load(), 2);
}

TEST(TransactionDeadlockRetryTest, TransactionWithResultTaskSetsFutureOnSuccessAndFailure)
{
    {
        auto trans = std::make_shared<TransactionBase>();
        trans->Append("UPDATE ok SET x = 1");
        std::atomic<int> call{0};

        ScriptedTransactionWithResultTask task(trans, [&]
        {
            return call.fetch_add(1) == 0 ? TEST_ER_LOCK_DEADLOCK : 0;
        });

        TransactionFuture future = task.GetFuture();
        EXPECT_TRUE(task.RunExecute());
        ASSERT_EQ(future.wait_for(0s), std::future_status::ready);
        EXPECT_TRUE(future.get());
        EXPECT_EQ(task.Attempts.load(), 2);
    }

    {
        auto trans = std::make_shared<TransactionBase>();
        trans->Append("UPDATE fail SET x = 1");

        ScriptedTransactionWithResultTask task(trans, [] { return TEST_ER_DUP_ENTRY; });
        TransactionFuture future = task.GetFuture();
        EXPECT_FALSE(task.RunExecute());
        ASSERT_EQ(future.wait_for(0s), std::future_status::ready);
        EXPECT_FALSE(future.get());
        EXPECT_EQ(trans->GetSize(), 0u);
    }
}

TEST(TransactionDeadlockRetryTest, AfterCommitCallbacksFireOnlyOnCommitSuccess)
{
    {
        auto trans = std::make_shared<TransactionBase>();
        trans->Append("UPDATE ok SET x = 1");
        int fired = 0;
        trans->AddAfterCommit([&fired] { ++fired; });

        std::atomic<int> call{0};
        ScriptedTransactionTask task(trans, [&]
        {
            return call.fetch_add(1) == 0 ? TEST_ER_LOCK_DEADLOCK : 0;
        });

        EXPECT_TRUE(task.RunExecute());
        EXPECT_EQ(fired, 1);
    }

    {
        auto trans = std::make_shared<TransactionBase>();
        trans->Append("UPDATE fail SET x = 1");
        int fired = 0;
        trans->AddAfterCommit([&fired] { ++fired; });

        ScriptedTransactionTask task(trans, [] { return TEST_ER_DUP_ENTRY; });
        EXPECT_FALSE(task.RunExecute());
        EXPECT_EQ(fired, 0);
        EXPECT_EQ(trans->GetSize(), 0u);
    }

    {
        auto trans = std::make_shared<TransactionBase>();
        trans->Append("UPDATE commit_fail_result SET x = 1");
        int fired = 0;
        trans->AddAfterCommit([&fired] { ++fired; });

        ScriptedTransactionWithResultTask task(trans, [] { return -1; });
        TransactionFuture future = task.GetFuture();
        EXPECT_FALSE(task.RunExecute());
        ASSERT_EQ(future.wait_for(0s), std::future_status::ready);
        EXPECT_FALSE(future.get());
        EXPECT_EQ(fired, 0);
        EXPECT_EQ(trans->GetSize(), 0u);
    }
}
