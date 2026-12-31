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

// Game headers before IntegrationTestFixture.h: its using namespace testing brings in names that clash with World.h.
#include "Common.h"
#include "CreatureData.h"
#include "IWorld.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "World.h"
#include "WorldMock.h"
#include "IntegrationTestFixture.h"
#include "gmock/gmock.h"
#include <string>

void IntegrationTestFixture::SetUp()
{
    TestMap::EnsureDBC();
    EnsureFactionTemplates();

    _originalWorld = sWorld.release();
    _worldMock = new NiceMock<WorldMock>();
    sWorld.reset(_worldMock);

    static std::string emptyString;
    ON_CALL(*_worldMock, GetDataPath()).WillByDefault(ReturnRef(emptyString));
    ON_CALL(*_worldMock, GetRealmName()).WillByDefault(ReturnRef(emptyString));
    ON_CALL(*_worldMock, GetDefaultDbcLocale()).WillByDefault(Return(LOCALE_enUS));
    ON_CALL(*_worldMock, getBoolConfig(_)).WillByDefault(Return(false));
    ON_CALL(*_worldMock, getIntConfig(_)).WillByDefault(Return(0));
    ON_CALL(*_worldMock, getFloatConfig(_)).WillByDefault(Return(0.0f));
    ON_CALL(*_worldMock, getFloatConfig(AnyRate())).WillByDefault(Return(1.0f));
    ON_CALL(*_worldMock, GetPlayerSecurityLimit()).WillByDefault(Return(SEC_PLAYER));

    _testMap = new TestMap();
}

void IntegrationTestFixture::TearDown()
{
    for (auto* creature : _trackedCreatures)
    {
        if (creature->IsInWorld())
            creature->RemoveFromWorld();
        delete creature;
    }
    _trackedCreatures.clear();

    for (auto* player : _trackedPlayers)
    {
        if (player->IsInWorld())
            player->RemoveFromWorld();
    }
    _trackedPlayers.clear();

    for (auto* tmpl : _ownedCreatureTemplates)
        delete tmpl;
    _ownedCreatureTemplates.clear();

    delete _testMap;
    _testMap = nullptr;

    IWorld* currentWorld = sWorld.release();
    delete currentWorld;
    _worldMock = nullptr;

    sWorld.reset(_originalWorld);
    _originalWorld = nullptr;

    // Intentional leaks of session/player to avoid database access in destructors
}
