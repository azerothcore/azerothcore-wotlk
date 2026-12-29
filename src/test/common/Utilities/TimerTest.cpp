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

#include "Define.h"
#include "Duration.h"
#include "Timer.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <ctime>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace
{
    std::string ReferenceFormatLocalTime(Seconds time, char const* fmt)
    {
        time_t const t = time.count();
        std::tm localTm{};
        if (!localtime_r(&t, &localTm))
            return std::string();

        std::ostringstream ss;
        ss << std::put_time(&localTm, fmt);
        return ss.str();
    }
}

TEST(TimerFormatTest, TimeToTimestampStrMatchesReference)
{
    std::vector<Seconds> const samples = {
        Seconds(0),
        Seconds(86400),
        Seconds(946684800),   // 2000-01-01 00:00:00 UTC
        Seconds(1709164800),  // 2024-02-29 00:00:00 UTC (leap day)
        Seconds(1735689599),  // 2024-12-31 23:59:59 UTC
        Seconds(1798329600),  // 2026-12-27 00:00:00 UTC
        Seconds(2147483647)   // 2038-01-19 03:14:07 UTC
    };

    for (Seconds const s : samples)
    {
        EXPECT_EQ(Acore::Time::TimeToTimestampStr(s), ReferenceFormatLocalTime(s, "%Y-%m-%d %X"));
        EXPECT_EQ(Acore::Time::TimeToTimestampStr(s, "%Y-%m-%d_%H_%M_%S"), ReferenceFormatLocalTime(s, "%Y-%m-%d_%H_%M_%S"));
        EXPECT_EQ(Acore::Time::TimeToHumanReadable(s), ReferenceFormatLocalTime(s, "%a %b %d %Y %X"));
    }

    // Non-null-terminated string_view slice
    std::string const full = "PREFIX%Y/%m/%dSUFFIX";
    std::string_view const slice = std::string_view(full).substr(6, 8);
    EXPECT_EQ(Acore::Time::TimeToTimestampStr(Seconds(1709164800), slice),
        ReferenceFormatLocalTime(Seconds(1709164800), "%Y/%m/%d"));
}

TEST(TimerFormatTest, LongFormatFallsBackBeyondStackBuffer)
{
    std::string const longFmt = std::string(150, 'x') + "%Y-%m-%d %H:%M:%S";
    Seconds const sample(1709164800);
    EXPECT_EQ(Acore::Time::TimeToTimestampStr(sample, longFmt),
        ReferenceFormatLocalTime(sample, longFmt.c_str()));

    // Expanded output exceeding 4096 bytes must not be truncated or dropped;
    // build expected output from std::strftime so Windows MSVC std::put_time %c differences do not skew the size check.
    std::string const single = Acore::Time::TimeToTimestampStr(sample, "%c");
    ASSERT_FALSE(single.empty());

    std::size_t const repeatCount = (4096 / single.size()) + 10;
    std::string hugeFmt;
    std::string expected;
    hugeFmt.reserve(repeatCount * 2);
    expected.reserve(repeatCount * single.size());
    for (std::size_t i = 0; i < repeatCount; ++i)
    {
        hugeFmt += "%c";
        expected += single;
    }

    ASSERT_GT(expected.size(), 4096u);
    EXPECT_EQ(Acore::Time::TimeToTimestampStr(sample, hugeFmt), expected);
    EXPECT_EQ(Acore::Time::TimeToHumanReadable(sample, hugeFmt), expected);
}

TEST(TimerFormatTest, OutOfRangeTimestampHandledSafely)
{
    // Extreme values where localtime_r / localtime_s fails must not crash
    Seconds const extremeMax(std::numeric_limits<int64>::max());
    EXPECT_EQ(Acore::Time::TimeToTimestampStr(extremeMax), ReferenceFormatLocalTime(extremeMax, "%Y-%m-%d %X"));
}

TEST(TimerFormatTest, ConcurrentFormattingIsThreadSafe)
{
    constexpr int numThreads = 4;
    constexpr int itersPerThread = 5000;

    std::vector<Seconds> baseTimes = {
        Seconds(946684800),
        Seconds(1600000000),
        Seconds(1709164800),
        Seconds(1798329600)
    };
    std::vector<std::string> expected(numThreads);
    for (int t = 0; t < numThreads; ++t)
        expected[t] = ReferenceFormatLocalTime(baseTimes[t], "%Y-%m-%d %X");

    std::vector<int> mismatches(numThreads, 0);
    std::vector<std::thread> threads;
    for (int t = 0; t < numThreads; ++t)
    {
        threads.emplace_back([&, t]()
        {
            for (int i = 0; i < itersPerThread; ++i)
            {
                if (Acore::Time::TimeToTimestampStr(baseTimes[t]) != expected[t])
                    ++mismatches[t];
            }
        });
    }

    for (std::thread& th : threads)
        th.join();

    for (int t = 0; t < numThreads; ++t)
        EXPECT_EQ(mismatches[t], 0);
}
