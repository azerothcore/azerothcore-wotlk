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

#include "Appender.h"
#include "LogMessage.h"

Appender::Appender(uint8 _id, std::string const& _name, LogLevel _level /* = LOG_LEVEL_DISABLED */, AppenderFlags _flags /* = APPENDER_FLAGS_NONE */):
    id(_id), name(_name), level(_level), flags(_flags) { }

Appender::~Appender() { }

uint8 Appender::getId() const
{
    return id;
}

std::string const& Appender::getName() const
{
    return name;
}

LogLevel Appender::getLogLevel() const
{
    return level.load(std::memory_order_relaxed);
}

AppenderFlags Appender::getFlags() const
{
    return flags;
}

void Appender::setLogLevel(LogLevel _level)
{
    level.store(_level, std::memory_order_release);
}

void Appender::write(LogMessage* message)
{
    LogLevel const currentLevel = level.load(std::memory_order_relaxed);
    if (!currentLevel || currentLevel < message->level)
        return;

    message->prefix.clear();

    if (flags & (APPENDER_FLAGS_PREFIX_TIMESTAMP | APPENDER_FLAGS_PREFIX_LOGLEVEL | APPENDER_FLAGS_PREFIX_LOGFILTERTYPE))
    {
        message->prefix.reserve(64);

        if (flags & APPENDER_FLAGS_PREFIX_TIMESTAMP)
        {
            message->prefix.append(message->getTimeStr());
            message->prefix.push_back(' ');
        }

        if (flags & APPENDER_FLAGS_PREFIX_LOGLEVEL)
        {
            message->prefix.append(Appender::getLogLevelString(message->level));
            message->prefix.push_back(' ');
        }

        if (flags & APPENDER_FLAGS_PREFIX_LOGFILTERTYPE)
        {
            message->prefix.push_back('[');
            message->prefix.append(message->type);
            message->prefix.append("] ");
        }
    }

    _write(message);
}

char const* Appender::getLogLevelString(LogLevel level)
{
    switch (level)
    {
        case LOG_LEVEL_FATAL:
            return "FATAL";
        case LOG_LEVEL_ERROR:
            return "ERROR";
        case LOG_LEVEL_WARN:
            return "WARN";
        case LOG_LEVEL_INFO:
            return "INFO";
        case LOG_LEVEL_DEBUG:
            return "DEBUG";
        case LOG_LEVEL_TRACE:
            return "TRACE";
        default:
            return "DISABLED";
    }
}
