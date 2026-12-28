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
#include "IoContext.h"
#include "Metric.h"
#include "gtest/gtest.h"
#include <atomic>
#include <boost/asio/executor_work_guard.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/streambuf.hpp>
#include <boost/asio/write.hpp>
#include <boost/filesystem.hpp>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace
{
    class LoopbackInfluxServer
    {
    public:
        LoopbackInfluxServer()
            : _acceptor(_io, boost::asio::ip::tcp::endpoint(boost::asio::ip::make_address_v4("127.0.0.1"), 0))
            , _port(_acceptor.local_endpoint().port())
        {
            StartAccept();
            _thread = std::thread([this]() { _io.run(); });
        }

        ~LoopbackInfluxServer()
        {
            Stop();
        }

        void Stop()
        {
            if (_stopped.exchange(true, std::memory_order_acq_rel))
                return;

            boost::asio::post(_io, [this]()
            {
                boost::system::error_code ec;
                _acceptor.close(ec);
                for (std::shared_ptr<Session> const& s : _sessions)
                    s->Close();

                _sessions.clear();
            });
            if (_thread.joinable())
                _thread.join();
        }

        uint16 Port() const { return _port; }

        std::string GetReceivedPayload() const
        {
            std::lock_guard<std::mutex> lock(_mutex);
            return _received;
        }

    private:
        struct Session : std::enable_shared_from_this<Session>
        {
            Session(LoopbackInfluxServer& owner, boost::asio::io_context& io)
                : Owner(owner)
                , Socket(io)
            {
            }

            void Start()
            {
                ReadHeaders();
            }

            void Close()
            {
                boost::system::error_code ec;
                Socket.close(ec);
            }

            void ReadHeaders()
            {
                auto self = shared_from_this();
                boost::asio::async_read_until(Socket, Buffer, "\r\n\r\n",
                    [this, self](boost::system::error_code const& ec, std::size_t headerBytes)
                {
                    if (ec || Owner._stopped.load(std::memory_order_acquire))
                        return;

                    std::string headerStr(boost::asio::buffers_begin(Buffer.data()),
                        boost::asio::buffers_begin(Buffer.data()) + static_cast<std::ptrdiff_t>(headerBytes));
                    Buffer.consume(headerBytes);

                    std::size_t contentLength = 0;
                    std::size_t const clPos = headerStr.find("Content-Length: ");
                    if (clPos != std::string::npos)
                        contentLength = std::stoull(headerStr.substr(clPos + 16));

                    if (Buffer.size() >= contentLength)
                    {
                        FinishRequest(contentLength);
                        return;
                    }

                    std::size_t const remaining = contentLength - Buffer.size();
                    boost::asio::async_read(Socket, Buffer, boost::asio::transfer_exactly(remaining),
                        [this, self, contentLength](boost::system::error_code const& readEc, std::size_t)
                    {
                        if (readEc || Owner._stopped.load(std::memory_order_acquire))
                            return;

                        FinishRequest(contentLength);
                    });
                });
            }

            void FinishRequest(std::size_t contentLength)
            {
                std::string body(boost::asio::buffers_begin(Buffer.data()),
                    boost::asio::buffers_begin(Buffer.data()) + static_cast<std::ptrdiff_t>(contentLength));
                Buffer.consume(contentLength);
                Owner.AppendPayload(body);

                static constexpr std::string_view response = "HTTP/1.1 204 No Content\r\nContent-Length: 0\r\n\r\n";
                auto self = shared_from_this();
                boost::asio::async_write(Socket, boost::asio::buffer(response.data(), response.size()),
                    [this, self](boost::system::error_code const& ec, std::size_t)
                {
                    if (ec || Owner._stopped.load(std::memory_order_acquire))
                        return;

                    ReadHeaders();
                });
            }

            LoopbackInfluxServer& Owner;
            boost::asio::ip::tcp::socket Socket;
            boost::asio::streambuf Buffer;
        };

        void AppendPayload(std::string const& body)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            _received += body;
            _received.push_back('\n');
        }

        void StartAccept()
        {
            auto session = std::make_shared<Session>(*this, _io);
            _acceptor.async_accept(session->Socket, [this, session](boost::system::error_code const& ec)
            {
                if (ec || _stopped.load(std::memory_order_acquire))
                    return;

                _sessions.push_back(session);
                session->Start();
                StartAccept();
            });
        }

        boost::asio::io_context _io;
        boost::asio::ip::tcp::acceptor _acceptor;
        std::vector<std::shared_ptr<Session>> _sessions;
        uint16 _port;
        std::atomic<bool> _stopped{ false };
        std::thread _thread;
        mutable std::mutex _mutex;
        std::string _received;
    };

    class MetricFastPathTest : public testing::Test
    {
    protected:
        void SetUp() override
        {
            _io = std::make_unique<Acore::Asio::IoContext>();
        }

        void WriteAndLoadConfig(std::string const& content)
        {
            if (_confPath.empty())
            {
                boost::filesystem::path const p = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path("ac_metric_test_%%%%-%%%%.conf");
                _confPath = p.string();
            }

            std::ofstream out(_confPath);
            out << content;
            out.close();

            sConfigMgr->Configure(_confPath, {});
            ASSERT_TRUE(sConfigMgr->LoadAppConfigs());
        }

        void TearDown() override
        {
            if (_io)
                _io->stop();

            sMetric->Unload();
            _io.reset();

            if (!_confPath.empty())
                std::remove(_confPath.c_str());
        }

        std::unique_ptr<Acore::Asio::IoContext> _io;
        std::string _confPath;
    };
}

TEST_F(MetricFastPathTest, DisabledFastPathAndTransparentThresholdLookup)
{
    WriteAndLoadConfig(
        "Metric.Enable = 0\n"
        "Metric.Interval = 1\n"
        "Metric.OverallStatusInterval = 1\n"
        "Metric.Threshold.world_update_sessions_time = 50\n"
    );

    sMetric->Initialize("Test Realm", *_io, []() {});

    EXPECT_FALSE(Metric::IsEnabled());
    EXPECT_FALSE(sMetric->IsEnabled());

    // Macros must be safe no-ops when disabled
    METRIC_EVENT("events", "Test", "Disabled");
    METRIC_VALUE("update_time_diff", uint32(12), METRIC_TAG("type", "noop"));
    {
        METRIC_TIMER("world_update_time", METRIC_TAG("type", "noop"));
    }

    // Threshold lookup works with char const*, std::string, and std::string_view
    std::string const catStr = "world_update_sessions_time";
    std::string_view const catSv = catStr;
    EXPECT_TRUE(sMetric->ShouldLog("world_update_sessions_time", 50));
    EXPECT_TRUE(sMetric->ShouldLog(catStr, 100));
    EXPECT_FALSE(sMetric->ShouldLog(catSv, 49));
    EXPECT_FALSE(sMetric->ShouldLog("unknown_category", 1000));
}

TEST_F(MetricFastPathTest, InvalidConnectionDisablesMetric)
{
    WriteAndLoadConfig(
        "Metric.Enable = 1\n"
        "Metric.Interval = 1\n"
        "Metric.OverallStatusInterval = 1\n"
        "Metric.InfluxDB.Connection = \"malformed_no_semicolons\"\n"
    );

    sMetric->Initialize("TestRealm", *_io, []() {});

    EXPECT_FALSE(Metric::IsEnabled());
}

TEST_F(MetricFastPathTest, EnabledEnqueueAndFlushWireFormat)
{
    LoopbackInfluxServer server;

    WriteAndLoadConfig(
        "Metric.Enable = 1\n"
        "Metric.Interval = 60\n"
        "Metric.OverallStatusInterval = 60\n"
        "Metric.InfluxDB.Connection = \"127.0.0.1;" + std::to_string(server.Port()) + ";testdb\"\n"
    );

    sMetric->Initialize("My Realm", *_io, []() {});
    ASSERT_TRUE(Metric::IsEnabled());

    sMetric->LogValue("update_time_diff", uint32(17), { MetricTag("type", "Update maps") });
    sMetric->LogEvent("player_events", "Login", "Tester");
#if !defined(PERFORMANCE_PROFILING) && !defined(WITHOUT_METRICS)
    {
        METRIC_TIMER("world_update_time", METRIC_TAG("phase", "tick"));
    }
#endif

    _io->stop();
    sMetric->Unload();
    EXPECT_FALSE(Metric::IsEnabled());

    // Give loopback thread a brief moment to finish recording the body before stop
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    server.Stop();

    std::string const payload = server.GetReceivedPayload();
    EXPECT_NE(payload.find("update_time_diff,realm=My\\ Realm,type=Update\\ maps value=17i "), std::string::npos);
    EXPECT_NE(payload.find("player_events,realm=My\\ Realm title=\"Login\",text=\"Tester\" "), std::string::npos);
#if !defined(PERFORMANCE_PROFILING) && !defined(WITHOUT_METRICS)
    EXPECT_NE(payload.find("world_update_time,realm=My\\ Realm,phase=tick value="), std::string::npos);
#endif
}

TEST_F(MetricFastPathTest, ConcurrentProducersAndReloadToggle)
{
    LoopbackInfluxServer server;

    std::string const enabledCfg =
        "Metric.Enable = 1\n"
        "Metric.Interval = 1\n"
        "Metric.OverallStatusInterval = 1\n"
        "Metric.InfluxDB.Connection = \"127.0.0.1;" + std::to_string(server.Port()) + ";testdb\"\n";
    std::string const disabledCfg =
        "Metric.Enable = 0\n"
        "Metric.Interval = 1\n"
        "Metric.OverallStatusInterval = 1\n"
        "Metric.InfluxDB.Connection = \"127.0.0.1;" + std::to_string(server.Port()) + ";testdb\"\n";

    WriteAndLoadConfig(enabledCfg);

    std::atomic<int> statusCalls{ 0 };
    sMetric->Initialize("StressRealm", *_io, [&statusCalls]() { statusCalls.fetch_add(1, std::memory_order_relaxed); });
    ASSERT_TRUE(Metric::IsEnabled());

    auto workGuard = boost::asio::make_work_guard(static_cast<boost::asio::io_context&>(*_io));
    std::thread ioThread([this]() { _io->run(); });

    std::atomic<bool> stopProducers{ false };
    std::vector<std::thread> producers;
    for (int t = 0; t < 4; ++t)
    {
        producers.emplace_back([&stopProducers, t]()
        {
            int i = 0;
            while (!stopProducers.load(std::memory_order_acquire))
            {
                if (Metric::IsEnabled())
                {
                    sMetric->LogValue("stress_val", int32(i), { MetricTag("tid", std::to_string(t)) });
                    sMetric->LogEvent("stress_ev", "Tick", "Payload");
                }

#if !defined(PERFORMANCE_PROFILING) && !defined(WITHOUT_METRICS)
                {
                    METRIC_TIMER("stress_timer");
                }
#endif

                ++i;
            }
        });
    }

    // Exercise live disable -> re-enable -> disable reloads while producers and ioContext are active
    std::this_thread::sleep_for(std::chrono::milliseconds(15));
    WriteAndLoadConfig(disabledCfg);
    sMetric->LoadFromConfigs();
    EXPECT_FALSE(Metric::IsEnabled());

    // Rapid enable immediately followed by disable must never leave metrics enabled
    for (int r = 0; r < 5; ++r)
    {
        WriteAndLoadConfig(enabledCfg);
        sMetric->LoadFromConfigs();
        WriteAndLoadConfig(disabledCfg);
        sMetric->LoadFromConfigs();
        EXPECT_FALSE(Metric::IsEnabled());
    }

    stopProducers.store(true, std::memory_order_release);
    for (std::thread& p : producers)
        p.join();

    workGuard.reset();
    sMetric->Update();
    ioThread.join();
    EXPECT_FALSE(Metric::IsEnabled());
    _io->stop();
    sMetric->Unload();
    server.Stop();
    EXPECT_GE(statusCalls.load(std::memory_order_relaxed), 0);
}
