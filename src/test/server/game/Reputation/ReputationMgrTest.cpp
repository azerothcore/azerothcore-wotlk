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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "ObjectMgr.h"
#include "ReputationMgr.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "UpdateFields.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstdlib>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 FACTION_ID_BOOTY_BAY      = 21;
    constexpr uint32 FACTION_ID_GELKIS_CENTAUR = 92;
    constexpr uint32 FACTION_ID_ALDOR          = 932;
    constexpr uint32 FACTION_ID_SCRYERS        = 934;
    constexpr uint32 FACTION_ID_SHATAR         = 935;
    constexpr uint32 FACTION_ID_SHATTRATH      = 936;

    // Needs Faction.dbc from the client data (AC_DATA_DIR, set in CI).
    class ReputationMgrTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            char const* dataDir = std::getenv("AC_DATA_DIR");
            if (!dataDir)
                GTEST_SKIP() << "AC_DATA_DIR is not set";

            std::string const dbcPath = std::string(dataDir) + "/dbc/Faction.dbc";
            if (!_factions.Load(dbcPath.c_str()))
                GTEST_SKIP() << "no client data in " << dbcPath;

            for (uint32 id : { FACTION_ID_BOOTY_BAY, FACTION_ID_GELKIS_CENTAUR, FACTION_ID_ALDOR,
                               FACTION_ID_SCRYERS, FACTION_ID_SHATAR, FACTION_ID_SHATTRATH })
            {
                FactionEntry const* entry = _factions.AssertEntry(id);
                sFactionStore.SetEntry(id, new FactionEntry(*entry));
                _factionIds.push_back(id);
            }

            _player = CreateTestPlayer(9701, "Reptester");
            _player->SetRaceForTest(RACE_HUMAN);
            _player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
            _player->GetReputationMgr().LoadFromDB(nullptr);
        }

        void TearDown() override
        {
            for (uint32 id : _spilloverIds)
                sObjectMgr->RemoveRepSpilloverTemplateForTest(id);
            _spilloverIds.clear();

            for (uint32 id : _teamIds)
                SetFactionTeamListForTest(id, nullptr);
            _teamIds.clear();

            IntegrationTestFixture::TearDown();

            for (uint32 id : _factionIds)
                sFactionStore.SetEntry(id, nullptr);
            _factionIds.clear();
        }

        void RegisterSpillover(uint32 factionId, RepSpilloverTemplate const& tmpl)
        {
            sObjectMgr->AddRepSpilloverTemplateForTest(factionId, tmpl);
            _spilloverIds.push_back(factionId);
        }

        void RegisterTeamList(uint32 parentId, SimpleFactionsList const& children)
        {
            SetFactionTeamListForTest(parentId, &children);
            _teamIds.push_back(parentId);
        }

        DBCStorage<FactionEntry> _factions{ FactionEntryfmt };
        std::vector<uint32> _factionIds;
        std::vector<uint32> _spilloverIds;
        std::vector<uint32> _teamIds;
        TestPlayer* _player = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(ReputationMgrTest, TemplateSpilloverStopsAtMaxRank)
{
    EXPECT_EQ(ReputationMgr::ReputationRankToStanding(REP_FRIENDLY), 8999);

    RepSpilloverTemplate tmpl{};
    tmpl.faction[0] = FACTION_ID_SCRYERS;
    tmpl.faction_rate[0] = -1.1f;
    tmpl.faction_rank[0] = REP_EXALTED;
    tmpl.faction[1] = FACTION_ID_SHATAR;
    tmpl.faction_rate[1] = 0.5f;
    tmpl.faction_rank[1] = REP_FRIENDLY;
    RegisterSpillover(FACTION_ID_ALDOR, tmpl);

    ReputationMgr& rep = _player->GetReputationMgr();
    FactionEntry const* aldor = sFactionStore.AssertEntry(FACTION_ID_ALDOR);
    FactionEntry const* scryers = sFactionStore.AssertEntry(FACTION_ID_SCRYERS);
    FactionEntry const* shatar = sFactionStore.AssertEntry(FACTION_ID_SHATAR);

    // The gain stops at the last point of Friendly, the loss of the rival still applies
    ASSERT_TRUE(rep.SetOneFactionReputation(shatar, 8990.0f, false));
    ASSERT_TRUE(rep.SetOneFactionReputation(scryers, 10000.0f, false));
    ASSERT_TRUE(rep.ModifyReputation(aldor, 250.0f));
    EXPECT_EQ(rep.GetReputation(shatar), 8999);
    EXPECT_EQ(rep.GetRank(shatar), REP_FRIENDLY);
    EXPECT_EQ(rep.GetReputation(scryers), 9725);

    // A loss is not limited, a target above the rank does not get anything
    ASSERT_TRUE(rep.ModifyReputation(aldor, -200.0f));
    EXPECT_EQ(rep.GetReputation(shatar), 8899);
    ASSERT_TRUE(rep.SetOneFactionReputation(shatar, 10000.0f, false));
    ASSERT_TRUE(rep.ModifyReputation(aldor, 250.0f));
    EXPECT_EQ(rep.GetReputation(shatar), 10000);
}

// cppcheck-suppress syntaxError
TEST_F(ReputationMgrTest, DbcSpilloverStopsAtMaxRank)
{
    RegisterTeamList(FACTION_ID_SHATTRATH, { FACTION_ID_ALDOR, FACTION_ID_SHATAR });

    ReputationMgr& rep = _player->GetReputationMgr();
    FactionEntry const* aldor = sFactionStore.AssertEntry(FACTION_ID_ALDOR);
    FactionEntry const* shatar = sFactionStore.AssertEntry(FACTION_ID_SHATAR);

    ASSERT_TRUE(rep.SetOneFactionReputation(shatar, 8990.0f, false));
    ASSERT_TRUE(rep.ModifyReputation(aldor, 250.0f));
    EXPECT_EQ(rep.GetReputation(shatar), 8999);
    EXPECT_EQ(rep.GetRank(shatar), REP_FRIENDLY);

    ASSERT_TRUE(rep.SetOneFactionReputation(shatar, 10000.0f, false));
    ASSERT_TRUE(rep.ModifyReputation(aldor, 250.0f));
    EXPECT_EQ(rep.GetReputation(shatar), 10000);
}
