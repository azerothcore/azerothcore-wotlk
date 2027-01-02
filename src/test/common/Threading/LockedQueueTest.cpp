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

#include "LockedQueue.h"
#include "gtest/gtest.h"
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <iterator>
#include <stdexcept>
#include <thread>
#include <vector>

namespace
{
    struct ThresholdChecker
    {
        int MinValue = 0;
        int Calls = 0;

        bool Process(int value)
        {
            ++Calls;
            return value >= MinValue;
        }
    };

    class ThrowingInputIterator
    {
    public:
        using iterator_category = std::input_iterator_tag;
        using value_type = int;
        using difference_type = std::ptrdiff_t;
        using pointer = int const*;
        using reference = int;

        ThrowingInputIterator() = default;
        ThrowingInputIterator(int index, int throwAt) : _index(index), _throwAt(throwAt) { }

        int operator*() const
        {
            if (_index == _throwAt)
                throw std::runtime_error("iterator failure");

            return _index * 10;
        }

        ThrowingInputIterator& operator++()
        {
            ++_index;
            return *this;
        }

        ThrowingInputIterator operator++(int)
        {
            ThrowingInputIterator copy = *this;
            ++_index;
            return copy;
        }

        bool operator==(ThrowingInputIterator const& other) const
        {
            return _index == other._index;
        }

        bool operator!=(ThrowingInputIterator const& other) const
        {
            return _index != other._index;
        }

    private:
        int _index = 0;
        int _throwAt = -1;
    };

    class PartialInsertStorage
    {
    public:
        using iterator = std::deque<int>::iterator;

        iterator begin() { return _data.begin(); }
        bool empty() const { return _data.empty(); }
        int& front() { return _data.front(); }
        void push_back(int value) { _data.push_back(value); }
        void pop_front() { _data.pop_front(); }

        template<class Iterator>
        void insert(iterator pos, Iterator first, Iterator last)
        {
            std::deque<int>::difference_type offset = pos - _data.begin();
            for (; first != last; ++first)
            {
                _data.insert(_data.begin() + offset, *first);
                ++offset;
            }
        }

    private:
        std::deque<int> _data;
    };
}

TEST(LockedQueueTest, InitiallyEmpty)
{
    LockedQueue<int> queue;
    int value = -1;
    ThresholdChecker checker{0, 0};

    EXPECT_TRUE(queue.empty());
    EXPECT_FALSE(queue.cancelled());
    EXPECT_FALSE(queue.next(value));
    EXPECT_EQ(value, -1);
    EXPECT_FALSE(queue.next(value, checker));
    EXPECT_EQ(checker.Calls, 0);
}

TEST(LockedQueueTest, FifoOrderAndEmptyTransitions)
{
    LockedQueue<int> queue;
    queue.add(1);
    queue.add(2);
    queue.add(3);

    EXPECT_FALSE(queue.empty());
    EXPECT_EQ(queue.peek(), 1);

    int value = 0;
    ASSERT_TRUE(queue.next(value));
    EXPECT_EQ(value, 1);
    EXPECT_FALSE(queue.empty());

    ASSERT_TRUE(queue.next(value));
    EXPECT_EQ(value, 2);

    ASSERT_TRUE(queue.next(value));
    EXPECT_EQ(value, 3);
    EXPECT_TRUE(queue.empty());
    EXPECT_FALSE(queue.next(value));

    queue.add(4);
    EXPECT_FALSE(queue.empty());
    ASSERT_TRUE(queue.next(value));
    EXPECT_EQ(value, 4);
    EXPECT_TRUE(queue.empty());
}

TEST(LockedQueueTest, ReaddPrependsInOrderAndHandlesEmptyRange)
{
    LockedQueue<int> queue;
    std::vector<int> emptyVec;

    queue.readd(emptyVec.begin(), emptyVec.end());
    EXPECT_TRUE(queue.empty());

    int value = 0;
    EXPECT_FALSE(queue.next(value));

    std::vector<int> firstBatch = {10, 20};
    queue.readd(firstBatch.begin(), firstBatch.end());
    EXPECT_FALSE(queue.empty());

    queue.add(30);
    queue.readd(emptyVec.begin(), emptyVec.end());

    std::vector<int> frontBatch = {1, 2};
    queue.readd(frontBatch.begin(), frontBatch.end());

    std::vector<int> drained;
    while (queue.next(value))
        drained.push_back(value);

    std::vector<int> const expected = {1, 2, 10, 20, 30};
    EXPECT_EQ(drained, expected);
    EXPECT_TRUE(queue.empty());
}

TEST(LockedQueueTest, ReaddThrowingInputIteratorPreservesEmptyFlag)
{
    LockedQueue<int, PartialInsertStorage> queue;
    ThrowingInputIterator begin(1, 2);
    ThrowingInputIterator end(4, 2);

    EXPECT_THROW(queue.readd(begin, end), std::runtime_error);
    EXPECT_FALSE(queue.empty());

    int value = 0;
    ASSERT_TRUE(queue.next(value));
    EXPECT_EQ(value, 10);
    EXPECT_TRUE(queue.empty());
    EXPECT_FALSE(queue.next(value));

    LockedQueue<int> defaultQueue;
    EXPECT_THROW(defaultQueue.readd(begin, end), std::runtime_error);
    bool const wasEmpty = defaultQueue.empty();
    int defaultValue = 0;
    EXPECT_EQ(defaultQueue.next(defaultValue), !wasEmpty);
    EXPECT_EQ(defaultValue, wasEmpty ? 0 : 10);

    EXPECT_TRUE(defaultQueue.empty());
    EXPECT_FALSE(defaultQueue.next(defaultValue));
}

TEST(LockedQueueTest, NextWithChecker)
{
    LockedQueue<int> queue;
    queue.add(5);
    queue.add(15);

    int value = 0;
    ThresholdChecker rejectSmall{10, 0};
    EXPECT_FALSE(queue.next(value, rejectSmall));
    EXPECT_EQ(rejectSmall.Calls, 1);
    EXPECT_FALSE(queue.empty());
    EXPECT_EQ(queue.peek(), 5);

    ThresholdChecker acceptAll{0, 0};
    ASSERT_TRUE(queue.next(value, acceptAll));
    EXPECT_EQ(value, 5);
    EXPECT_FALSE(queue.empty());

    ASSERT_TRUE(queue.next(value, acceptAll));
    EXPECT_EQ(value, 15);
    EXPECT_TRUE(queue.empty());

    EXPECT_FALSE(queue.next(value, acceptAll));
    EXPECT_EQ(acceptAll.Calls, 2);
}

TEST(LockedQueueTest, PopFrontUpdatesEmptyState)
{
    LockedQueue<int> queue;
    queue.add(7);
    queue.add(8);

    EXPECT_EQ(queue.peek(), 7);
    queue.pop_front();
    EXPECT_FALSE(queue.empty());
    EXPECT_EQ(queue.peek(), 8);

    queue.pop_front();
    EXPECT_TRUE(queue.empty());

    int value = -1;
    EXPECT_FALSE(queue.next(value));
    EXPECT_EQ(value, -1);
}

TEST(LockedQueueTest, CancelLeavesQueuedItemsIntact)
{
    LockedQueue<int> queue;
    queue.add(42);
    queue.cancel();

    EXPECT_TRUE(queue.cancelled());
    EXPECT_FALSE(queue.empty());

    int value = 0;
    ASSERT_TRUE(queue.next(value));
    EXPECT_EQ(value, 42);
    EXPECT_TRUE(queue.empty());
    EXPECT_TRUE(queue.cancelled());
}

TEST(LockedQueueTest, MultiProducerSingleConsumerStress)
{
    constexpr std::size_t PRODUCERS = 4;
    constexpr std::uint32_t ITEMS_PER_PRODUCER = 50000;
    constexpr std::size_t TOTAL_ITEMS = PRODUCERS * ITEMS_PER_PRODUCER;

    LockedQueue<std::uint64_t> queue;
    std::atomic<bool> start{false};
    std::atomic<std::size_t> finishedProducers{0};

    std::vector<std::thread> producers;
    producers.reserve(PRODUCERS);
    for (std::size_t p = 0; p < PRODUCERS; ++p)
    {
        producers.emplace_back([&, p]()
        {
            while (!start.load(std::memory_order_acquire))
                std::this_thread::yield();

            for (std::uint32_t seq = 0; seq < ITEMS_PER_PRODUCER; ++seq)
            {
                std::uint64_t const encoded = (static_cast<std::uint64_t>(p) << 32) | seq;
                queue.add(encoded);
                if ((seq & 0xFF) == 0)
                    std::this_thread::yield();
            }

            finishedProducers.fetch_add(1, std::memory_order_release);
        });
    }

    start.store(true, std::memory_order_release);

    std::array<std::uint32_t, PRODUCERS> expectedSeq{};
    std::size_t consumed = 0;
    std::uint64_t item = 0;

    while (consumed < TOTAL_ITEMS)
    {
        if (queue.next(item))
        {
            std::size_t const producerId = static_cast<std::size_t>(item >> 32);
            std::uint32_t const seq = static_cast<std::uint32_t>(item & 0xFFFFFFFFu);
            EXPECT_LT(producerId, PRODUCERS);
            if (producerId >= PRODUCERS)
                break;

            EXPECT_EQ(seq, expectedSeq[producerId]);
            if (seq != expectedSeq[producerId])
                break;

            ++expectedSeq[producerId];
            ++consumed;
        }
        else if (finishedProducers.load(std::memory_order_acquire) == PRODUCERS && queue.empty())
            break;
    }

    for (std::thread& producer : producers)
        producer.join();

    EXPECT_EQ(consumed, TOTAL_ITEMS);
    for (std::size_t p = 0; p < PRODUCERS; ++p)
        EXPECT_EQ(expectedSeq[p], ITEMS_PER_PRODUCER);

    EXPECT_TRUE(queue.empty());
    EXPECT_FALSE(queue.next(item));
}

TEST(LockedQueueTest, MultiProducerMultiConsumerStress)
{
    constexpr std::size_t PRODUCERS = 4;
    constexpr std::size_t CONSUMERS = 4;
    constexpr std::size_t ITEMS_PER_PRODUCER = 25000;
    constexpr std::size_t TOTAL_ITEMS = PRODUCERS * ITEMS_PER_PRODUCER;

    LockedQueue<std::size_t> queue;
    std::atomic<bool> start{false};
    std::atomic<std::size_t> producersDone{0};
    std::atomic<std::size_t> totalConsumed{0};
    std::vector<std::atomic<int>> seen(TOTAL_ITEMS);
    for (std::atomic<int>& slot : seen)
        slot.store(0, std::memory_order_relaxed);

    std::vector<std::thread> producers;
    producers.reserve(PRODUCERS);
    for (std::size_t p = 0; p < PRODUCERS; ++p)
    {
        producers.emplace_back([&, p]()
        {
            while (!start.load(std::memory_order_acquire))
                std::this_thread::yield();

            std::size_t const base = p * ITEMS_PER_PRODUCER;
            for (std::size_t i = 0; i < ITEMS_PER_PRODUCER; ++i)
                queue.add(base + i);

            producersDone.fetch_add(1, std::memory_order_release);
        });
    }

    std::vector<std::thread> consumers;
    consumers.reserve(CONSUMERS);
    for (std::size_t c = 0; c < CONSUMERS; ++c)
    {
        consumers.emplace_back([&]()
        {
            while (!start.load(std::memory_order_acquire))
                std::this_thread::yield();

            std::size_t value = 0;
            for (;;)
            {
                if (queue.next(value))
                {
                    seen[value].fetch_add(1, std::memory_order_relaxed);
                    totalConsumed.fetch_add(1, std::memory_order_relaxed);
                }
                else if (producersDone.load(std::memory_order_acquire) == PRODUCERS && queue.empty())
                    break;
            }
        });
    }

    start.store(true, std::memory_order_release);

    for (std::thread& producer : producers)
        producer.join();

    for (std::thread& consumer : consumers)
        consumer.join();

    EXPECT_EQ(totalConsumed.load(), TOTAL_ITEMS);
    for (std::size_t i = 0; i < TOTAL_ITEMS; ++i)
        EXPECT_EQ(seen[i].load(std::memory_order_relaxed), 1);

    EXPECT_TRUE(queue.empty());
}
