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

#include "Config.h"
#include "Log.h"
#include "gtest/gtest.h"
#include <atomic>
#include <boost/filesystem.hpp>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace
{
    std::string WriteTempLogConfig(std::string const& content)
    {
        boost::filesystem::path const tempPath = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path("ac_log_test_%%%%-%%%%.conf");
        std::ofstream out(tempPath.string());
        out << content;
        out.close();
        return tempPath.string();
    }

    class LogFastPathTest : public testing::Test
    {
    protected:
        void LoadConfigText(std::string const& content)
        {
            if (!_confPath.empty())
                std::remove(_confPath.c_str());

            _confPath = WriteTempLogConfig(content);
            sConfigMgr->Configure(_confPath, {});
            ASSERT_TRUE(sConfigMgr->LoadAppConfigs());
            sLog->SetSynchronous();
            sLog->LoadFromConfig();
        }

        void TearDown() override
        {
            sLog->Close();
            if (!_confPath.empty())
                std::remove(_confPath.c_str());

            if (!_logFilePath.empty())
                std::remove(_logFilePath.c_str());
        }

        std::string _confPath;
        std::string _logFilePath;
    };
}

TEST_F(LogFastPathTest, TransparentLookupAndParentFallback)
{
    LoadConfigText(
        "LogsDir = \"\"\n"
        "Appender.Console = 1,6,0\n"
        "Logger.root = 2,Console\n"
        "Logger.entities = 3,Console\n"
        "Logger.entities.unit = 4,Console\n"
        "Logger.spells = 0,Console\n"
    );

    EXPECT_EQ(Log::GetHighestLogLevel(), LOG_LEVEL_INFO);

    // Exact match and parent hierarchy fallback across char const*, std::string, std::string_view
    std::string const aiFilterStr = "entities.unit.ai";
    std::string_view const aiFilterSv = aiFilterStr;

    EXPECT_TRUE(sLog->ShouldLog("entities.unit.ai", LOG_LEVEL_INFO));
    EXPECT_TRUE(sLog->ShouldLog(aiFilterStr, LOG_LEVEL_INFO));
    EXPECT_TRUE(sLog->ShouldLog(aiFilterSv, LOG_LEVEL_INFO));

    EXPECT_FALSE(sLog->ShouldLog("entities.unit.ai", LOG_LEVEL_DEBUG));
    EXPECT_FALSE(sLog->ShouldLog(aiFilterStr, LOG_LEVEL_DEBUG));
    EXPECT_FALSE(sLog->ShouldLog(aiFilterSv, LOG_LEVEL_DEBUG));

    // Falls back to "entities" (WARN=3)
    EXPECT_TRUE(sLog->ShouldLog("entities.player.items", LOG_LEVEL_WARN));
    EXPECT_FALSE(sLog->ShouldLog("entities.player.items", LOG_LEVEL_INFO));

    // Falls back to "root" (ERROR=2)
    EXPECT_TRUE(sLog->ShouldLog("network.opcode.buffer", LOG_LEVEL_ERROR));
    EXPECT_FALSE(sLog->ShouldLog("network.opcode.buffer", LOG_LEVEL_WARN));

    // Disabled logger masks parent root
    EXPECT_FALSE(sLog->ShouldLog("spells", LOG_LEVEL_FATAL));
    EXPECT_FALSE(sLog->ShouldLog("spells.aura.effect", LOG_LEVEL_FATAL));

    // Edge cases: empty and leading dot fall back to root
    EXPECT_TRUE(sLog->ShouldLog("", LOG_LEVEL_ERROR));
    EXPECT_FALSE(sLog->ShouldLog("", LOG_LEVEL_WARN));
    EXPECT_TRUE(sLog->ShouldLog(".leading", LOG_LEVEL_ERROR));
}

TEST_F(LogFastPathTest, SetLogLevelRaisesAndLowersHighestLogLevel)
{
    LoadConfigText(
        "LogsDir = \"\"\n"
        "Appender.Console = 1,6,0\n"
        "Logger.root = 2,Console\n"
        "Logger.server = 4,Console\n"
        "Logger.network = 3,Console\n"
    );

    EXPECT_EQ(Log::GetHighestLogLevel(), LOG_LEVEL_INFO);

    // Raise network to TRACE
    ASSERT_TRUE(sLog->SetLogLevel("network", LOG_LEVEL_TRACE, true));
    EXPECT_EQ(Log::GetHighestLogLevel(), LOG_LEVEL_TRACE);
    EXPECT_TRUE(sLog->ShouldLog("network.opcode.buffer", LOG_LEVEL_TRACE));
    EXPECT_FALSE(sLog->ShouldLog("entities.unit.ai", LOG_LEVEL_TRACE));

    // Lower network back to WARN -> highestLogLevel must drop back to INFO (from server)
    ASSERT_TRUE(sLog->SetLogLevel("network", LOG_LEVEL_WARN, true));
    EXPECT_EQ(Log::GetHighestLogLevel(), LOG_LEVEL_INFO);
    EXPECT_FALSE(sLog->ShouldLog("network.opcode.buffer", LOG_LEVEL_DEBUG));

    // Disable server -> highestLogLevel drops to WARN (from network)
    ASSERT_TRUE(sLog->SetLogLevel("server", LOG_LEVEL_DISABLED, true));
    EXPECT_EQ(Log::GetHighestLogLevel(), LOG_LEVEL_WARN);

    // Disable remaining loggers -> highestLogLevel becomes DISABLED
    ASSERT_TRUE(sLog->SetLogLevel("network", LOG_LEVEL_DISABLED, true));
    ASSERT_TRUE(sLog->SetLogLevel("root", LOG_LEVEL_DISABLED, true));
    EXPECT_EQ(Log::GetHighestLogLevel(), LOG_LEVEL_DISABLED);
    EXPECT_FALSE(sLog->ShouldLog("root", LOG_LEVEL_FATAL));

    // Invalid levels and unknown loggers are rejected
    EXPECT_FALSE(sLog->SetLogLevel("root", -1, true));
    EXPECT_FALSE(sLog->SetLogLevel("root", NUM_ENABLED_LOG_LEVELS + 1, true));
    EXPECT_FALSE(sLog->SetLogLevel("does.not.exist", LOG_LEVEL_INFO, true));
    EXPECT_EQ(Log::GetHighestLogLevel(), LOG_LEVEL_DISABLED);

    // Appender level update works and does not disturb logger highestLogLevel
    EXPECT_TRUE(sLog->SetLogLevel("Console", LOG_LEVEL_WARN, false));
    EXPECT_FALSE(sLog->SetLogLevel("MissingAppender", LOG_LEVEL_WARN, false));
    EXPECT_EQ(Log::GetHighestLogLevel(), LOG_LEVEL_DISABLED);
}

TEST_F(LogFastPathTest, CloseResetsHighestLogLevel)
{
    LoadConfigText(
        "LogsDir = \"\"\n"
        "Appender.Console = 1,6,0\n"
        "Logger.root = 5,Console\n"
    );

    EXPECT_EQ(Log::GetHighestLogLevel(), LOG_LEVEL_DEBUG);
    sLog->Close();
    EXPECT_EQ(Log::GetHighestLogLevel(), LOG_LEVEL_DISABLED);
    EXPECT_FALSE(sLog->ShouldLog("root", LOG_LEVEL_FATAL));
}

TEST_F(LogFastPathTest, AppenderPrefixFormatting)
{
#ifdef PERFORMANCE_PROFILING
    GTEST_SKIP() << "Logging macros are disabled under PERFORMANCE_PROFILING";
#endif

    boost::filesystem::path const tempDir = boost::filesystem::temp_directory_path();
    std::string const fileName = boost::filesystem::unique_path("ac_log_out_%%%%-%%%%.log").string();

    // Ensure an environment-overridden AC_LOGS_DIR exists before AppenderFile opens the file.
    if (char const* envLogsDir = std::getenv("AC_LOGS_DIR"); envLogsDir && envLogsDir[0] != '\0')
    {
        boost::system::error_code ec;
        boost::filesystem::create_directories(envLogsDir, ec);
    }

    // Flags: 1 (timestamp) | 2 (loglevel) | 4 (filtertype) = 7
    LoadConfigText(
        "LogsDir = \"" + tempDir.string() + "\"\n"
        "Appender.TestFile = 2,6,7," + fileName + ",w\n"
        "Logger.root = 4,TestFile\n"
    );

    _logFilePath = sLog->GetLogsDir() + fileName;

    LOG_INFO("entities.unit.ai", "hello {}", 42);
    LOG_DEBUG("entities.unit.ai", "suppressed {}", 99);
    sLog->Close();

    std::ifstream in(_logFilePath);
    ASSERT_TRUE(in.is_open());
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string const content = ss.str();

    EXPECT_NE(content.find(" INFO [entities.unit.ai] hello 42\n"), std::string::npos);
    EXPECT_EQ(content.find("suppressed"), std::string::npos);
}

TEST_F(LogFastPathTest, ConcurrentShouldLogAndSetLogLevel)
{
    LoadConfigText(
        "LogsDir = \"\"\n"
        "Appender.Console = 1,6,0\n"
        "Logger.root = 3,Console\n"
        "Logger.entities = 3,Console\n"
        "Logger.network = 4,Console\n"
    );

    std::atomic<bool> done{ false };
    std::vector<std::thread> readers;
    for (int i = 0; i < 4; ++i)
    {
        readers.emplace_back([&done]()
        {
            while (!done.load(std::memory_order_acquire))
            {
                (void)sLog->ShouldLog("entities.unit.ai", LOG_LEVEL_DEBUG);
                (void)sLog->ShouldLog("network.opcode.buffer", LOG_LEVEL_TRACE);
                (void)sLog->ShouldLog("root", LOG_LEVEL_ERROR);
                (void)Log::GetHighestLogLevel();
            }
        });
    }

    for (int iter = 0; iter < 5000; ++iter)
    {
        LogLevel const lvl = (iter % 2 == 0) ? LOG_LEVEL_TRACE : LOG_LEVEL_WARN;
        ASSERT_TRUE(sLog->SetLogLevel("network", lvl, true));
    }

    done.store(true, std::memory_order_release);
    for (std::thread& t : readers)
        t.join();

    EXPECT_EQ(Log::GetHighestLogLevel(), LOG_LEVEL_WARN);
}
