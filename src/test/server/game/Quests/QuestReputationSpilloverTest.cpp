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
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Field.h"
#include "QuestDef.h"
#include "ReputationMgr.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "UpdateFields.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <cstdlib>
#include <string>
#include <vector>

namespace
{
constexpr uint32 FACTION_ID_IRONFORGE = 47;
constexpr uint32 FACTION_ID_STORMWIND = 72;
constexpr uint32 FACTION_ID_ALLIANCE  = 469;

// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;

// Gives 250 reputation with a faction in one reward slot
class ReputationQuest : public Quest
{
public:
    ReputationQuest(uint8 slot, uint32 factionId, uint32 mask)
        : Quest(std::vector<::Field>(QUEST_TEMPLATE_FIELDS).data())
    {
        RewardFactionId[slot] = factionId;
        RewardFactionValueIdOverride[slot] = 25000;
        RewardReputationMask = mask;
    }
};

// Restores Faction.dbc test entries and team lists on scope exit
class ScopedAllianceCityFactions
{
public:
    bool LoadFromClientData()
    {
        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            return false;

        std::string const dbcPath = std::string(dataDir) + "/dbc/Faction.dbc";
        if (!_factions.Load(dbcPath.c_str()))
            return false;

        for (uint32 id : { FACTION_ID_ALLIANCE, FACTION_ID_STORMWIND, FACTION_ID_IRONFORGE })
        {
            FactionEntry const* entry = _factions.AssertEntry(id);
            sFactionStore.SetEntry(id, new FactionEntry(*entry));
            _factionIds.push_back(id);
        }

        _cities = { FACTION_ID_STORMWIND, FACTION_ID_IRONFORGE };
        SetFactionTeamListForTest(FACTION_ID_ALLIANCE, &_cities);
        _teamRegistered = true;
        return true;
    }

    ~ScopedAllianceCityFactions()
    {
        if (_teamRegistered)
            SetFactionTeamListForTest(FACTION_ID_ALLIANCE, nullptr);

        for (uint32 id : _factionIds)
            sFactionStore.SetEntry(id, nullptr);
    }

private:
    DBCStorage<FactionEntry> _factions{ FactionEntryfmt };
    std::vector<uint32> _factionIds;
    SimpleFactionsList _cities;
    bool _teamRegistered = false;
};

class QuestReputationSpilloverTest : public IntegrationTestFixture
{
};
}

// A marked reward faction gets the reputation alone, an unmarked one shares it with the other cities
TEST_F(QuestReputationSpilloverTest, MarkedFactionsDoNotShareReputation)
{
    ScopedAllianceCityFactions factions;
    if (!factions.LoadFromClientData())
        GTEST_SKIP() << "AC_DATA_DIR with dbc/Faction.dbc is required";

    TestPlayer* player = CreateTestPlayer(9205, "Questturnin");
    player->SetRaceForTest(RACE_HUMAN);
    player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
    ReputationMgr& rep = player->GetReputationMgr();
    rep.LoadFromDB(nullptr);

    FactionEntry const* stormwind = sFactionStore.AssertEntry(FACTION_ID_STORMWIND);
    FactionEntry const* ironforge = sFactionStore.AssertEntry(FACTION_ID_IRONFORGE);
    int32 const stormwindStart = rep.GetReputation(stormwind);
    int32 const ironforgeStart = rep.GetReputation(ironforge);

    ReputationQuest markedFirst(0, FACTION_ID_STORMWIND, 0b01);
    player->RewardReputation(&markedFirst);
    int32 const stormwindMarked = rep.GetReputation(stormwind);
    EXPECT_GT(stormwindMarked, stormwindStart);
    EXPECT_EQ(rep.GetReputation(ironforge), ironforgeStart);

    ReputationQuest markedSecond(1, FACTION_ID_IRONFORGE, 0b10);
    player->RewardReputation(&markedSecond);
    int32 const ironforgeMarked = rep.GetReputation(ironforge);
    EXPECT_GT(ironforgeMarked, ironforgeStart);
    EXPECT_EQ(rep.GetReputation(stormwind), stormwindMarked);

    // The bit belongs to another slot
    ReputationQuest unmarked(0, FACTION_ID_STORMWIND, 0b10);
    player->RewardReputation(&unmarked);
    EXPECT_GT(rep.GetReputation(stormwind), stormwindMarked);
    EXPECT_GT(rep.GetReputation(ironforge), ironforgeMarked);
}
