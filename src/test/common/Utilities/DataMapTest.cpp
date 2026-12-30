/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "DataMap.h"
#include "gtest/gtest.h"
#include <string>
#include <utility>

namespace
{
struct CounterData : DataMap::Base
{
    int Value{0};
    int* DestroyCount{nullptr};

    CounterData() = default;
    CounterData(int val, int* destroyCount = nullptr) : Value(val), DestroyCount(destroyCount) { }

    ~CounterData() override
    {
        if (DestroyCount)
            ++(*DestroyCount);
    }
};

struct OtherData : DataMap::Base
{
    int Tag{42};
};
} // namespace

TEST(DataMapTest, SizeIsSinglePointer)
{
    EXPECT_EQ(sizeof(DataMap), sizeof(void*));
}

TEST(DataMapTest, EmptyReadAndEraseReturnNullAndFalse)
{
    DataMap map;

    EXPECT_EQ(map.Get<CounterData>("missing"), nullptr);
    EXPECT_FALSE(map.Erase("missing"));
}

TEST(DataMapTest, SetGetOverwriteAndEraseLifecycle)
{
    int destroyed = 0;
    {
        DataMap map;

        map.Set("k1", new CounterData(10, &destroyed));
        CounterData* got = map.Get<CounterData>("k1");
        ASSERT_NE(got, nullptr);
        EXPECT_EQ(got->Value, 10);
        EXPECT_EQ(map.Get<OtherData>("k1"), nullptr);

        // Overwriting destroys the previous entry.
        map.Set("k1", new CounterData(20, &destroyed));
        EXPECT_EQ(destroyed, 1);
        got = map.Get<CounterData>("k1");
        ASSERT_NE(got, nullptr);
        EXPECT_EQ(got->Value, 20);

        map.Set("k2", new CounterData(30, &destroyed));
        EXPECT_FALSE(map.Erase("nonexistent"));
        EXPECT_TRUE(map.Erase("k1"));
        EXPECT_EQ(destroyed, 2);
        EXPECT_EQ(map.Get<CounterData>("k1"), nullptr);
        ASSERT_NE(map.Get<CounterData>("k2"), nullptr);
        EXPECT_EQ(map.Get<CounterData>("k2")->Value, 30);

        // Erasing last key releases internal container cleanly and allows re-insertion.
        EXPECT_TRUE(map.Erase("k2"));
        EXPECT_EQ(destroyed, 3);
        EXPECT_FALSE(map.Erase("k2"));

        map.Set("k3", new CounterData(99, &destroyed));
        ASSERT_NE(map.Get<CounterData>("k3"), nullptr);
        EXPECT_EQ(map.Get<CounterData>("k3")->Value, 99);
    }

    EXPECT_EQ(destroyed, 4);
}

TEST(DataMapTest, GetDefaultCreatesOnceAndReplacesOnTypeMismatch)
{
    DataMap map;

    CounterData* first = map.GetDefault<CounterData>("slot");
    ASSERT_NE(first, nullptr);
    first->Value = 77;

    CounterData* second = map.GetDefault<CounterData>("slot");
    EXPECT_EQ(second, first);
    EXPECT_EQ(second->Value, 77);

    // Requesting a different derived type on the same key must replace cleanly without dangling.
    OtherData* replaced = map.GetDefault<OtherData>("slot");
    ASSERT_NE(replaced, nullptr);
    EXPECT_EQ(replaced->Tag, 42);
    EXPECT_EQ(map.Get<CounterData>("slot"), nullptr);
    EXPECT_EQ(map.Get<OtherData>("slot"), replaced);
}

TEST(DataMapTest, MoveSemanticsTransferOwnership)
{
    int destroyed = 0;
    {
        DataMap source;
        source.Set("a", new CounterData(5, &destroyed));

        DataMap moved(std::move(source));
        EXPECT_EQ(destroyed, 0);
        EXPECT_EQ(source.Get<CounterData>("a"), nullptr);
        ASSERT_NE(moved.Get<CounterData>("a"), nullptr);
        EXPECT_EQ(moved.Get<CounterData>("a")->Value, 5);
    }

    EXPECT_EQ(destroyed, 1);
}

TEST(DataMapTest, ReentrantEraseDuringDestructorIsSafe)
{
    struct ReentrantData : DataMap::Base
    {
        DataMap* Owner;
        std::string OtherKey;
        bool* Ran;

        ReentrantData(DataMap* owner, std::string otherKey, bool* ran)
            : Owner(owner), OtherKey(std::move(otherKey)), Ran(ran) { }

        ~ReentrantData() override
        {
            *Ran = true;
            Owner->Erase(OtherKey);
        }
    };

    DataMap map;
    bool ran = false;
    map.Set("only", new ReentrantData(&map, "missing", &ran));
    EXPECT_TRUE(map.Erase("only"));
    EXPECT_TRUE(ran);
    EXPECT_EQ(map.Get<ReentrantData>("only"), nullptr);

    // Also test cascading erase of a sibling key from inside ~Base().
    bool ranSibling = false;
    int siblingDestroyed = 0;
    map.Set("parent", new ReentrantData(&map, "child", &ranSibling));
    map.Set("child", new CounterData(1, &siblingDestroyed));
    EXPECT_TRUE(map.Erase("parent"));
    EXPECT_TRUE(ranSibling);
    EXPECT_EQ(siblingDestroyed, 1);
    EXPECT_EQ(map.Get<CounterData>("child"), nullptr);
}
