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

#include "Common.h"
#include "DatabaseEnv.h"
#include "PreparedStatement.h"
#include "SQLOperation.h"
#include "Transaction.h"
#include "World.h"
#include "WorldMock.h"
#include "WorldSession.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <memory>
#include <variant>

using namespace testing;

namespace
{
constexpr uint32 ACCOUNT_ID = 7;

// No database is connected, so a save that reads before writing crashes here
class TutorialSaveTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);

        OriginalWorld = sWorld.release();
        sWorld.reset(new NiceMock<WorldMock>());

        Session = std::make_unique<WorldSession>(ACCOUNT_ID, "tutorial", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
    }

    void TearDown() override
    {
        Session.reset();
        delete sWorld.release();
        sWorld.reset(OriginalWorld);
    }

    // Saves and checks the single statement appended
    void ExpectOneWrite(uint32 firstValue)
    {
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        Session->SaveTutorialsData(trans);

        ASSERT_EQ(trans->GetSize(), 1u);

        SQLElementData const& element = trans->GetQueriesForTest().front();
        ASSERT_EQ(element.type, SQL_ELEMENT_PREPARED);

        PreparedStatementBase const* stmt = std::get<PreparedStatementBase*>(element.element);
        EXPECT_EQ(stmt->GetIndex(), CHAR_REP_TUTORIALS);

        for (uint8 i = 0; i < MAX_ACCOUNT_TUTORIAL_VALUES; ++i)
            EXPECT_EQ(std::get<uint32>(stmt->GetParameters()[i].data), firstValue ? firstValue + i : 0u);

        EXPECT_EQ(std::get<uint32>(stmt->GetParameters()[MAX_ACCOUNT_TUTORIAL_VALUES].data), ACCOUNT_ID);
    }

    void SetTutorials(uint32 firstValue)
    {
        for (uint8 i = 0; i < MAX_ACCOUNT_TUTORIAL_VALUES; ++i)
            Session->SetTutorialInt(i, firstValue ? firstValue + i : 0u);
    }

    IWorld* OriginalWorld = nullptr;
    std::unique_ptr<WorldSession> Session;
};
}

TEST_F(TutorialSaveTest, ChangedTutorialsAreWrittenWithoutReadingFirst)
{
    SetTutorials(100);

    ExpectOneWrite(100);
}

TEST_F(TutorialSaveTest, TutorialsAreWrittenOnlyWhenChanged)
{
    CharacterDatabaseTransaction untouched = CharacterDatabase.BeginTransaction();
    Session->SaveTutorialsData(untouched);
    EXPECT_EQ(untouched->GetSize(), 0u);

    SetTutorials(100);
    ExpectOneWrite(100);

    CharacterDatabaseTransaction repeated = CharacterDatabase.BeginTransaction();
    Session->SaveTutorialsData(repeated);
    EXPECT_EQ(repeated->GetSize(), 0u);

    // A tutorial reset writes zeroes over the stored row
    SetTutorials(0);
    ExpectOneWrite(0);
}
