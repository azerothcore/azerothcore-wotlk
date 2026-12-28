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

#include "Metric.h"
#include "Config.h"
#include "IoContext.h"
#include "Log.h"
#include "SteadyTimer.h"
#include "Strand.h"
#include "Tokenize.h"
#include <boost/algorithm/string/replace.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <cstring>
#include <fmt/format.h>
#include <iterator>

namespace
{
    struct MetricConnectionConfig
    {
        std::string Hostname;
        std::string Port;
        std::string DatabaseName;
        bool UseV2 = false;
        std::string Org;
        std::string Bucket;
        std::string Token;
    };
}

std::atomic<bool> Metric::_enabled{ false };

Metric::Metric()
{
}

Metric::~Metric()
{
}

Metric* Metric::instance()
{
    static Metric instance;
    return &instance;
}

void Metric::Initialize(std::string const& realmName, Acore::Asio::IoContext& ioContext, std::function<void()> overallStatusLogger)
{
    _dataStream = std::make_unique<boost::asio::ip::tcp::iostream>();
    _realmName = FormatInfluxDBTagValue(realmName);
    _ioContext = &ioContext;
    _strand = std::make_unique<Acore::Asio::Strand>(ioContext);
    _batchTimer = std::make_unique<boost::asio::steady_timer>(ioContext);
    _overallStatusTimer = std::make_unique<boost::asio::steady_timer>(ioContext);
    _overallStatusLogger = std::move(overallStatusLogger);
    _overallStatusTimerTriggered.store(false, std::memory_order_release);
    _initialized = false;
    LoadFromConfigs();
    _initialized = true;
}

bool Metric::Connect()
{
    auto& stream = static_cast<boost::asio::ip::tcp::iostream&>(GetDataStream());
    stream.connect(_hostname, _port);

    auto error = stream.error();
    if (error)
    {
        LOG_ERROR("metric", "Error connecting to '{}:{}', disabling Metric. Error message: {}",
            _hostname, _port, error.message());

        _enabled.store(false, std::memory_order_release);
        return false;
    }

    stream.clear();
    return true;
}

void Metric::LoadFromConfigs()
{
    bool const newEnabled = sConfigMgr->GetOption<bool>("Metric.Enable", false);
    uint64 generation = 0;
    {
        std::lock_guard<std::mutex> lock(_stateMutex);
        generation = _configGeneration.fetch_add(1, std::memory_order_acq_rel) + 1;
        if (!newEnabled)
            _enabled.store(false, std::memory_order_release);
    }

    int32 updateInterval = sConfigMgr->GetOption<int32>("Metric.Interval", 1);

    if (updateInterval < 1)
    {
        LOG_ERROR("metric", "'Metric.Interval' config set to {}, overriding to 1.", updateInterval);
        updateInterval = 1;
    }

    _updateInterval.store(updateInterval, std::memory_order_relaxed);

    int32 overallStatusTimerInterval = sConfigMgr->GetOption<int32>("Metric.OverallStatusInterval", 1);
    if (overallStatusTimerInterval < 1)
    {
        LOG_ERROR("metric", "'Metric.OverallStatusInterval' config set to {}, overriding to 1.", overallStatusTimerInterval);
        overallStatusTimerInterval = 1;
    }

    _overallStatusTimerInterval.store(overallStatusTimerInterval, std::memory_order_relaxed);

    _thresholds.clear();
    std::vector<std::string> thresholdSettings = sConfigMgr->GetKeysByString("Metric.Threshold.");
    for (std::string const& thresholdSetting : thresholdSettings)
    {
        int64 thresholdValue = sConfigMgr->GetOption<int64>(thresholdSetting, 0);
        std::string thresholdName = thresholdSetting.substr(strlen("Metric.Threshold."));
        _thresholds[thresholdName] = thresholdValue;
    }

    auto disableOnStrand = [this, generation]()
    {
        {
            std::lock_guard<std::mutex> lock(_stateMutex);
            _enabled.store(false, std::memory_order_release);
        }

        if (_initialized && _strand && _ioContext && _batchTimer && !Acore::Asio::get_io_context(*_batchTimer).stopped())
        {
            Acore::Asio::post(*_ioContext, Acore::Asio::bind_executor(*_strand, [this, generation]()
            {
                if (generation != _configGeneration.load(std::memory_order_acquire))
                    return;

                {
                    std::lock_guard<std::mutex> lock(_stateMutex);
                    if (generation != _configGeneration.load(std::memory_order_acquire))
                        return;

                    _enabled.store(false, std::memory_order_release);
                }

                if (_batchTimer)
                    _batchTimer->cancel();

                if (_overallStatusTimer)
                    _overallStatusTimer->cancel();

                ScheduleSend();
            }));
        }
        else
        {
            if (_batchTimer)
                _batchTimer->cancel();

            if (_overallStatusTimer)
                _overallStatusTimer->cancel();
        }
    };

    if (!newEnabled)
    {
        if (_initialized || _enabled.load(std::memory_order_acquire))
            disableOnStrand();

        return;
    }

    MetricConnectionConfig cfg;
    std::string connectionInfo = sConfigMgr->GetOption<std::string>("Metric.InfluxDB.Connection", "");
    if (connectionInfo.empty())
    {
        LOG_ERROR("metric", "Metric.InfluxDB.Connection not specified in configuration file.");
        disableOnStrand();
        return;
    }

    std::vector<std::string_view> tokens = Acore::Tokenize(connectionInfo, ';', true);
    cfg.UseV2 = sConfigMgr->GetOption<bool>("Metric.InfluxDB.v2", false);
    if (cfg.UseV2)
    {
        if (tokens.size() != 2)
        {
            LOG_ERROR("metric", "Metric.InfluxDB.Connection specified with wrong format in configuration file. (hostname;port)");
            disableOnStrand();
            return;
        }

        cfg.Hostname.assign(tokens[0]);
        cfg.Port.assign(tokens[1]);
        cfg.Org = sConfigMgr->GetOption<std::string>("Metric.InfluxDB.Org", "");
        cfg.Bucket = sConfigMgr->GetOption<std::string>("Metric.InfluxDB.Bucket", "");
        cfg.Token = sConfigMgr->GetOption<std::string>("Metric.InfluxDB.Token", "");

        if (cfg.Org.empty() || cfg.Bucket.empty() || cfg.Token.empty())
        {
            LOG_ERROR("metric", "InfluxDB v2 parameters missing: org, bucket, or token.");
            disableOnStrand();
            return;
        }
    }
    else
    {
        if (tokens.size() != 3)
        {
            LOG_ERROR("metric", "Metric.InfluxDB.Connection specified with wrong format in configuration file. (hostname;port;database)");
            disableOnStrand();
            return;
        }

        cfg.Hostname.assign(tokens[0]);
        cfg.Port.assign(tokens[1]);
        cfg.DatabaseName.assign(tokens[2]);
    }

    auto applyEnable = [this, generation, cfg = std::move(cfg)]() mutable
    {
        if (generation != _configGeneration.load(std::memory_order_acquire))
            return;

        if (_enabled.load(std::memory_order_acquire))
            return;

        if (_dataStream)
            static_cast<boost::asio::ip::tcp::iostream&>(GetDataStream()).close();

        MetricData* staleData;
        while (_queuedData.Dequeue(staleData))
            delete staleData;

        _useV2 = cfg.UseV2;
        _hostname = std::move(cfg.Hostname);
        _port = std::move(cfg.Port);
        _databaseName = std::move(cfg.DatabaseName);
        _org = std::move(cfg.Org);
        _bucket = std::move(cfg.Bucket);
        _token = std::move(cfg.Token);

        if (!Connect())
        {
            ScheduleSend();
            return;
        }

        bool committed = false;
        {
            std::lock_guard<std::mutex> lock(_stateMutex);
            if (generation == _configGeneration.load(std::memory_order_acquire))
            {
                _enabled.store(true, std::memory_order_release);
                committed = true;
            }
        }

        if (!committed)
        {
            ScheduleSend();
            return;
        }

        ScheduleSend();
        ScheduleOverallStatusLog();
    };

    // During Initialize() no metric timers are active yet; during live reload serialize onto _strand.
    if (_initialized && _strand && _ioContext && _batchTimer && !Acore::Asio::get_io_context(*_batchTimer).stopped())
        Acore::Asio::post(*_ioContext, Acore::Asio::bind_executor(*_strand, std::move(applyEnable)));
    else
        applyEnable();
}

void Metric::Update()
{
    if (_overallStatusTimerTriggered.load(std::memory_order_relaxed) &&
        _overallStatusTimerTriggered.exchange(false, std::memory_order_acq_rel))
    {
        if (_overallStatusLogger)
            _overallStatusLogger();
    }
}

bool Metric::ShouldLog(std::string_view category, int64 value) const
{
    auto threshold = _thresholds.find(category);
    if (threshold == _thresholds.end())
        return false;

    return value >= threshold->second;
}

void Metric::LogEvent(std::string const& category, std::string const& title, std::string const& description)
{
    using namespace std::chrono;

    MetricData* data = new MetricData;
    data->Category = category;
    data->Timestamp = system_clock::now();
    data->Type = METRIC_DATA_EVENT;
    data->Title = title;
    data->Text = description;

    _queuedData.Enqueue(data);
}

void Metric::SendBatch()
{
    using namespace std::chrono;

    fmt::memory_buffer batchedData;
    MetricData* data;
    bool firstLoop = true;

    while (_queuedData.Dequeue(data))
    {
        if (!firstLoop)
            batchedData.push_back('\n');

        fmt::format_to(std::back_inserter(batchedData), "{}", data->Category);
        if (!_realmName.empty())
            fmt::format_to(std::back_inserter(batchedData), ",realm={}", _realmName);

        for (MetricTag const& tag : data->Tags)
            fmt::format_to(std::back_inserter(batchedData), ",{}={}", tag.first, FormatInfluxDBTagValue(tag.second));

        batchedData.push_back(' ');

        switch (data->Type)
        {
            case METRIC_DATA_VALUE:
                fmt::format_to(std::back_inserter(batchedData), "value={}", data->Value);
                break;
            case METRIC_DATA_EVENT:
                fmt::format_to(std::back_inserter(batchedData), "title=\"{}\",text=\"{}\"", data->Title, data->Text);
                break;
        }

        fmt::format_to(std::back_inserter(batchedData), " {}", duration_cast<nanoseconds>(data->Timestamp.time_since_epoch()).count());

        firstLoop = false;
        delete data;
    }

    // Check if there's any data to send
    if (batchedData.size() == 0)
    {
        ScheduleSend();
        return;
    }

    if (!GetDataStream().good() && !Connect())
    {
        ScheduleSend();
        return;
    }

    if (_useV2)
    {
        GetDataStream() << "POST " << "/api/v2/write?bucket=" << _bucket
                        << "&org=" << _org << "&precision=ns HTTP/1.1\r\n";
        GetDataStream() << "Host: " << _hostname << ":" << _port << "\r\n";
        GetDataStream() << "Authorization: Token " << _token << "\r\n";
    }
    else
    {
        GetDataStream() << "POST " << "/write?db=" << _databaseName << " HTTP/1.1\r\n";
        GetDataStream() << "Host: " << _hostname << ":" << _port << "\r\n";
    }
    GetDataStream() << "Accept: */*\r\n";
    GetDataStream() << "Content-Type: application/octet-stream\r\n";
    GetDataStream() << "Content-Transfer-Encoding: binary\r\n";

    GetDataStream() << "Content-Length: " << batchedData.size() << "\r\n\r\n";
    GetDataStream().write(batchedData.data(), static_cast<std::streamsize>(batchedData.size()));
    GetDataStream().flush();

    std::string http_version;
    GetDataStream() >> http_version;
    unsigned int status_code = 0;
    GetDataStream() >> status_code;

    if (status_code != 204)
    {
        LOG_ERROR("metric", "Error sending data, returned HTTP code: {}", status_code);
    }

    // Read and ignore the status description
    std::string status_description;
    std::getline(GetDataStream(), status_description);

    // Read headers
    std::string header;

    while (std::getline(GetDataStream(), header) && header != "\r")
    {
        if (header == "Connection: close\r")
        {
            static_cast<boost::asio::ip::tcp::iostream&>(GetDataStream()).close();
        }
    }

    ScheduleSend();
}

void Metric::ScheduleSend()
{
    if (_enabled.load(std::memory_order_acquire))
    {
        if (!_batchTimer || !_strand)
            return;

        _batchTimer->expires_at(Acore::Asio::SteadyTimer::GetExpirationTime(_updateInterval.load(std::memory_order_relaxed)));
        _batchTimer->async_wait(Acore::Asio::bind_executor(*_strand, [this](boost::system::error_code const& ec)
        {
            if (!ec && _enabled.load(std::memory_order_acquire))
                SendBatch();
            else if (!_enabled.load(std::memory_order_acquire))
                ScheduleSend();
        }));
    }
    else
    {
        if (_dataStream)
            static_cast<boost::asio::ip::tcp::iostream&>(GetDataStream()).close();

        MetricData* data;

        // Clear the queue
        while (_queuedData.Dequeue(data))
            delete data;
    }
}

void Metric::Unload()
{
    uint64 generation = 0;
    bool wasEnabled = false;
    {
        std::lock_guard<std::mutex> lock(_stateMutex);
        generation = _configGeneration.fetch_add(1, std::memory_order_acq_rel) + 1;
        wasEnabled = _enabled.exchange(false, std::memory_order_acq_rel);
    }

    _initialized = false;

    if (!_batchTimer)
        return;

    // Send what's queued only if IoContext is stopped (so only on shutdown)
    if (Acore::Asio::get_io_context(*_batchTimer).stopped())
    {
        if (wasEnabled)
            SendBatch();
        else
            ScheduleSend();

        _batchTimer->cancel();
        if (_overallStatusTimer)
            _overallStatusTimer->cancel();

        _batchTimer.reset();
        _overallStatusTimer.reset();
        _strand.reset();
        _dataStream.reset();
        _overallStatusLogger = nullptr;
        _ioContext = nullptr;
    }
    else if (_strand && _ioContext)
    {
        Acore::Asio::post(*_ioContext, Acore::Asio::bind_executor(*_strand, [this, generation]()
        {
            if (generation != _configGeneration.load(std::memory_order_acquire))
                return;

            {
                std::lock_guard<std::mutex> lock(_stateMutex);
                if (generation != _configGeneration.load(std::memory_order_acquire))
                    return;

                _enabled.store(false, std::memory_order_release);
            }

            if (_batchTimer)
                _batchTimer->cancel();

            if (_overallStatusTimer)
                _overallStatusTimer->cancel();

            ScheduleSend();
        }));
    }
}

void Metric::ScheduleOverallStatusLog()
{
    if (_enabled.load(std::memory_order_acquire))
    {
        if (!_overallStatusTimer || !_strand)
            return;

        _overallStatusTimer->expires_at(Acore::Asio::SteadyTimer::GetExpirationTime(_overallStatusTimerInterval.load(std::memory_order_relaxed)));
        _overallStatusTimer->async_wait(Acore::Asio::bind_executor(*_strand, [this](boost::system::error_code const& ec)
        {
            if (ec || !_enabled.load(std::memory_order_acquire))
                return;

            _overallStatusTimerTriggered.store(true, std::memory_order_release);
            ScheduleOverallStatusLog();
        }));
    }
}

std::string Metric::FormatInfluxDBValue(bool value)
{
    return value ? "t" : "f";
}

template<class T>
std::string Metric::FormatInfluxDBValue(T value)
{
    return std::to_string(value) + 'i';
}

std::string Metric::FormatInfluxDBValue(std::string const& value)
{
    return '"' + boost::replace_all_copy(value, "\"", "\\\"") + '"';
}

std::string Metric::FormatInfluxDBValue(char const* value)
{
    return FormatInfluxDBValue(std::string(value));
}

std::string Metric::FormatInfluxDBValue(double value)
{
    return std::to_string(value);
}

std::string Metric::FormatInfluxDBValue(float value)
{
    return FormatInfluxDBValue(double(value));
}

std::string Metric::FormatInfluxDBTagValue(std::string const& value)
{
    /// @todo: should handle '=' and ',' characters too
    if (value.find(' ') == std::string::npos)
        return value;

    return boost::replace_all_copy(value, " ", "\\ ");
}

std::string Metric::FormatInfluxDBValue(std::chrono::nanoseconds value)
{
    return FormatInfluxDBValue(std::chrono::duration_cast<Milliseconds>(value).count());
}

template AC_COMMON_API std::string Metric::FormatInfluxDBValue(int8);
template AC_COMMON_API std::string Metric::FormatInfluxDBValue(uint8);
template AC_COMMON_API std::string Metric::FormatInfluxDBValue(int16);
template AC_COMMON_API std::string Metric::FormatInfluxDBValue(uint16);
template AC_COMMON_API std::string Metric::FormatInfluxDBValue(int32);
template AC_COMMON_API std::string Metric::FormatInfluxDBValue(uint32);
template AC_COMMON_API std::string Metric::FormatInfluxDBValue(int64);
template AC_COMMON_API std::string Metric::FormatInfluxDBValue(uint64);
