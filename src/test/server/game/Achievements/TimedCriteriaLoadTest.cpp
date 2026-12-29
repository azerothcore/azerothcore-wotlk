/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "AchievementMgr.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Field.h"
#include "GameTime.h"
#include "QueryResult.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>

namespace
{
constexpr uint16 TEST_CRITERIA = 60301;

class ProgressField : public ::Field
{
public:
    ProgressField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetByteValue(static_cast<char const*>(data), length);
    }
};

// One row of character_achievement_progress: criteria, counter, date
class ProgressResultSet : public PreparedResultSet
{
public:
    ProgressResultSet(uint16 criteria, uint64 counter, uint32 date)
        : PreparedResultSet(nullptr, nullptr, 0, 0), _criteria(criteria), _counter(counter), _date(date)
    {
        m_fieldCount = 3;
        m_rowCount = 1;
        m_fieldMetadata.resize(3);
        m_fieldMetadata[0].Type = DatabaseFieldTypes::Int16;
        m_fieldMetadata[1].Type = DatabaseFieldTypes::Int64;
        m_fieldMetadata[2].Type = DatabaseFieldTypes::Int32;
        m_rows.resize(3);
        m_rows[0] = ProgressField(&_criteria, sizeof(_criteria), &m_fieldMetadata[0]);
        m_rows[1] = ProgressField(&_counter, sizeof(_counter), &m_fieldMetadata[1]);
        m_rows[2] = ProgressField(&_date, sizeof(_date), &m_fieldMetadata[2]);
    }

private:
    uint16 _criteria;
    uint64 _counter;
    uint32 _date;
};

class TimedCriteriaLoadTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        auto* criteria = new AchievementCriteriaEntry{};
        criteria->ID = TEST_CRITERIA;
        criteria->timeLimit = 135;
        sAchievementCriteriaStore.SetEntry(TEST_CRITERIA, criteria);
    }

    void TearDown() override
    {
        sAchievementCriteriaStore.SetEntry(TEST_CRITERIA, nullptr);
        IntegrationTestFixture::TearDown();
    }
};
}

// The timer does not survive a logout, so the client must not show a countdown for the old progress
TEST_F(TimedCriteriaLoadTest, ProgressOfATimedCriteriaIsNotLoaded)
{
    AchievementMgr* mgr = CreateTestPlayer(1, "TimedTester")->GetAchievementMgr();
    uint32 const savedAt = uint32(GameTime::GetGameTime().count());

    mgr->LoadFromDB(nullptr, std::make_shared<ProgressResultSet>(TEST_CRITERIA, 1ull, savedAt), nullptr);

    EXPECT_EQ(mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRITERIA)), nullptr);
}
