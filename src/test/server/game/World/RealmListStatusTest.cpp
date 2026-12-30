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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "DatabaseEnv.h"
#include "LoginDatabase.h"
#include "PreparedStatement.h"
#include "Realm.h"
#include "SQLOperation.h"
#include "TestPlayer.h"
#include "World.h"
#include "WorldSession.h"
#include "WorldSessionMgr.h"
#include "IntegrationTestFixture.h"
#include <variant>

namespace
{
void DrainLoginQueue()
{
    while (SQLOperation* op = LoginDatabase.PopQueuedOperationForTest())
        delete op;
}

class RealmListStatusTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        _savedRealmId = realm.Id.Realm;
        _savedPopulation = realm.PopulationLevel;
        _savedPlayerLimit = sWorldSessionMgr->GetPlayerAmountLimit();

        LoginDatabase.InitPreparedStatementSizesForTest(MAX_LOGINDATABASE_STATEMENTS, 32);
        DrainLoginQueue();
    }

    void TearDown() override
    {
        DrainLoginQueue();

        if (AddedAccountId)
            sWorldSessionMgr->RemoveSessionForTest(AddedAccountId);

        realm.Id.Realm = _savedRealmId;
        realm.PopulationLevel = _savedPopulation;
        sWorldSessionMgr->SetPlayerAmountLimit(_savedPlayerLimit);
        IntegrationTestFixture::TearDown();
    }

    uint32 AddedAccountId = 0;

private:
    uint32 _savedRealmId = 0;
    float _savedPopulation = 0.0f;
    uint32 _savedPlayerLimit = 0;
};
}

TEST(RealmPopulationFormulaTest, EmptyRealmHasZeroPopulation)
{
    EXPECT_FLOAT_EQ(World::CalculateRealmPopulation(0, 0, 1000), 0.0f);
}

TEST(RealmPopulationFormulaTest, HalfCapacityMatchesSingleRealmMidpoint)
{
    EXPECT_FLOAT_EQ(World::CalculateRealmPopulation(500, 0, 1000), 1.0f);
}

TEST(RealmPopulationFormulaTest, PartialLoadScalesBelowFull)
{
    EXPECT_FLOAT_EQ(World::CalculateRealmPopulation(250, 0, 1000), 0.5f);
    EXPECT_FLOAT_EQ(World::CalculateRealmPopulation(750, 0, 1000), 1.5f);
    EXPECT_FLOAT_EQ(World::CalculateRealmPopulation(999, 0, 1000), 1.998f);
}

TEST(RealmPopulationFormulaTest, ReachingPlayerLimitReportsFull)
{
    EXPECT_FLOAT_EQ(World::CalculateRealmPopulation(1000, 0, 1000), World::REALM_POPULATION_FULL);
    EXPECT_FLOAT_EQ(World::CalculateRealmPopulation(1005, 0, 1000), World::REALM_POPULATION_FULL);
}

TEST(RealmPopulationFormulaTest, QueuedSessionsReportFull)
{
    EXPECT_FLOAT_EQ(World::CalculateRealmPopulation(999, 1, 1000), World::REALM_POPULATION_FULL);
}

TEST(RealmPopulationFormulaTest, UnlimitedRealmReportsZeroPopulation)
{
    EXPECT_FLOAT_EQ(World::CalculateRealmPopulation(50, 0, 0), 0.0f);
    EXPECT_FLOAT_EQ(World::CalculateRealmPopulation(50, 5, 0), 0.0f);
}

TEST_F(RealmListStatusTest, UpdateRealmStatusQueuesOnlineFlagAndPopulation)
{
    realm.Id.Realm = 7;

    TestPlayer* player = CreateTestPlayer(99001, "LoadTester");
    AddedAccountId = player->GetSession()->GetAccountId();
    sWorldSessionMgr->AddSessionForTest(player->GetSession());

    sWorldSessionMgr->SetPlayerAmountLimit(4);
    World::UpdateRealmStatus();

    EXPECT_FLOAT_EQ(realm.PopulationLevel, 0.5f);

    SQLOperation* op = LoginDatabase.PopQueuedOperationForTest();
    ASSERT_NE(op, nullptr);
    auto* task = dynamic_cast<PreparedStatementTask*>(op);
    ASSERT_NE(task, nullptr);
    PreparedStatementBase const* stmt = task->GetStatementForTest();
    ASSERT_NE(stmt, nullptr);
    EXPECT_EQ(stmt->GetIndex(), static_cast<uint32>(LOGIN_UPD_REALM_STATUS));
    ASSERT_GE(stmt->GetParameters().size(), 3u);
    EXPECT_EQ(std::get<uint8>(stmt->GetParameters()[0].data), static_cast<uint8>(REALM_FLAG_OFFLINE));
    EXPECT_FLOAT_EQ(std::get<float>(stmt->GetParameters()[1].data), 0.5f);
    EXPECT_EQ(std::get<uint32>(stmt->GetParameters()[2].data), 7u);
    delete op;

    sWorldSessionMgr->SetPlayerAmountLimit(1);
    World::UpdateRealmStatus();

    EXPECT_FLOAT_EQ(realm.PopulationLevel, World::REALM_POPULATION_FULL);

    op = LoginDatabase.PopQueuedOperationForTest();
    ASSERT_NE(op, nullptr);
    task = dynamic_cast<PreparedStatementTask*>(op);
    ASSERT_NE(task, nullptr);
    stmt = task->GetStatementForTest();
    ASSERT_NE(stmt, nullptr);
    EXPECT_EQ(stmt->GetIndex(), static_cast<uint32>(LOGIN_UPD_REALM_STATUS));
    ASSERT_GE(stmt->GetParameters().size(), 3u);
    EXPECT_EQ(std::get<uint8>(stmt->GetParameters()[0].data), static_cast<uint8>(REALM_FLAG_OFFLINE));
    EXPECT_FLOAT_EQ(std::get<float>(stmt->GetParameters()[1].data), World::REALM_POPULATION_FULL);
    EXPECT_EQ(std::get<uint32>(stmt->GetParameters()[2].data), 7u);
    delete op;
}
