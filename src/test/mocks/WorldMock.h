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

#ifndef AZEROTHCORE_WORLDMOCK_H
#define AZEROTHCORE_WORLDMOCK_H

#include "Common.h"
#include "Duration.h"
#include "IWorld.h"
#include "Optional.h"
#include "WorldConfig.h"
#include "gmock/gmock.h"
#include <ctime>
#include <string>
#include <string_view>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"

inline void AddScripts() {}

/// Matches every RATE_* option; they form one contiguous block in ServerConfigs.
/// ON_CALL uses the last match, so set it after a getFloatConfig(_) default.
inline auto AnyRate()
{
    return ::testing::AllOf(::testing::Ge(RATE_HEALTH), ::testing::Le(RATE_MISS_CHANCE_MULTIPLIER_TARGET_PLAYER));
}

class WorldMock: public IWorld
{
public:
    ~WorldMock() override { }
    MOCK_METHOD(bool, IsClosed, (), (const));
    MOCK_METHOD(void, SetClosed, (bool val), ());
    MOCK_METHOD(AccountTypes, GetPlayerSecurityLimit, (), (const));
    MOCK_METHOD(void, SetPlayerSecurityLimit, (AccountTypes sec), ());
    MOCK_METHOD(void, LoadDBAllowedSecurityLevel, ());
    MOCK_METHOD(bool, getAllowMovement, (), (const));
    MOCK_METHOD(void, SetAllowMovement, (bool allow), ());
    MOCK_METHOD(LocaleConstant, GetDefaultDbcLocale, (), (const));
    MOCK_METHOD(std::string const&, GetDataPath, (), (const));
    MOCK_METHOD(Seconds, GetNextDailyQuestsResetTime, (), (const));
    MOCK_METHOD(Seconds, GetNextWeeklyQuestsResetTime, (), (const));
    MOCK_METHOD(Seconds, GetNextRandomBGResetTime, (), (const));
    MOCK_METHOD(uint16, GetConfigMaxSkillValue, (), (const));
    MOCK_METHOD(void, SetInitialWorldSettings, ());
    MOCK_METHOD(void, LoadConfigSettings, (bool reload), ());
    MOCK_METHOD(bool, IsShuttingDown, (), (const));
    MOCK_METHOD(uint32, GetShutDownTimeLeft, (), (const));
    MOCK_METHOD(void, ShutdownServ, (uint32 time, uint32 options, uint8 exitcode, std::string const& reason), ());
    MOCK_METHOD(void, ShutdownCancel, ());
    MOCK_METHOD(void, ShutdownMsg, (bool show, Player* player, std::string const& reason), ());
    MOCK_METHOD(void, SaveSessionEnd, (bool finished), ());
    MOCK_METHOD(Optional<PreviousSessionInfo> const&, GetPreviousSessionInfo, (), (const));
    MOCK_METHOD(uint32, GetLifetimeMaxPlayerCount, (), (const));
    MOCK_METHOD(void, Update, (uint32 diff), ());
    MOCK_METHOD(void, setBoolConfig, (ServerConfigs index, bool value), ());
    MOCK_METHOD(bool, getBoolConfig, (ServerConfigs index), (const));
    MOCK_METHOD(void, setFloatConfig, (ServerConfigs index, float value), ());
    MOCK_METHOD(float, getFloatConfig, (ServerConfigs index), (const));
    MOCK_METHOD(void, setIntConfig, (ServerConfigs index, uint32 value), ());
    MOCK_METHOD(uint32, getIntConfig, (ServerConfigs index), (const));
    MOCK_METHOD(void, setStringConfig, (ServerConfigs index, std::string const& value), ());
    MOCK_METHOD(std::string_view, getStringConfig, (ServerConfigs index), (const));
    MOCK_METHOD(void, setWorldState, (uint32 index, uint64 value), ());
    MOCK_METHOD(uint64, getWorldState, (uint32 index), (const));
    MOCK_METHOD(void, LoadWorldStates, ());
    MOCK_METHOD(bool, IsPvPRealm, (), (const));
    MOCK_METHOD(bool, IsFFAPvPRealm, (), (const));
    MOCK_METHOD(uint32, GetNextWhoListUpdateDelaySecs, ());
    MOCK_METHOD(void, ProcessCliCommands, ());
    MOCK_METHOD(void, QueueCliCommand, (CliCommandHolder* commandHolder), ());
    MOCK_METHOD(void, ForceGameEventUpdate, ());
    MOCK_METHOD(void, UpdateRealmCharCount, (uint32 accid), ());
    MOCK_METHOD(LocaleConstant, GetAvailableDbcLocale, (LocaleConstant locale), (const));
    MOCK_METHOD(void, LoadDBVersion, ());
    MOCK_METHOD(char const *, GetDBVersion, (), (const));
    MOCK_METHOD(void, UpdateAreaDependentAuras, ());
    MOCK_METHOD(uint32, GetCleaningFlags, (), (const));
    MOCK_METHOD(void, SetCleaningFlags, (uint32 flags), ());
    MOCK_METHOD(void, ResetEventSeasonalQuests, (uint16 event_id), ());
    MOCK_METHOD(time_t, GetNextTimeWithDayAndHour, (int8 dayOfWeek, int8 hour), ());
    MOCK_METHOD(time_t, GetNextTimeWithMonthAndHour, (int8 month, int8 hour), ());
    MOCK_METHOD(std::string const&, GetRealmName, (), (const));
    MOCK_METHOD(void, SetRealmName, (std::string name), ());
    MOCK_METHOD(void, RemoveOldCorpses, ());
    MOCK_METHOD(void, ReloadRBAC, ());
};
#pragma GCC diagnostic pop

#endif //AZEROTHCORE_WORLDMOCK_H
