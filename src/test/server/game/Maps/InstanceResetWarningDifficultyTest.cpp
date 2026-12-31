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
#include "AreaDefines.h"
#include "Common.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "GameTime.h"
#include "InstanceSaveMgr.h"
#include "Map.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <ctime>
#include <gtest/gtest.h>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace
{
class ResetWarningCapture : public ServerScript
{
public:
    ResetWarningCapture() : ServerScript("InstanceResetWarningDifficultyCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != SMSG_RAID_INSTANCE_MESSAGE)
            return;

        Sent[session].push_back(packet);
    }

    static void Start()
    {
        if (!Instance)
            Instance = new ResetWarningCapture();

        Sent.clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
        Sent.clear();
    }

    inline static ResetWarningCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::map<WorldSession*, std::vector<WorldPacket>> Sent;
};

class InstanceResetWarningDifficultyTest : public IntegrationTestFixture
{
protected:
    void DrainCharacterOps()
    {
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterOps();

        MapEntry const* existing = sMapStore.LookupEntry(MAP_NAXXRAMAS);
        if (existing)
            _savedNaxxEntry = *existing;

        auto* naxx = new MapEntry{};
        naxx->MapID = MAP_NAXXRAMAS;
        naxx->map_type = MAP_RAID;
        naxx->entrance_map = -1;
        sMapStore.SetEntry(MAP_NAXXRAMAS, naxx);

        for (Difficulty diff : { RAID_DIFFICULTY_10MAN_NORMAL, RAID_DIFFICULTY_25MAN_NORMAL })
        {
            uint32 const key = MAKE_PAIR32(MAP_NAXXRAMAS, diff);
            if (!sMapDifficultyMap.contains(key))
            {
                sMapDifficultyMap[key] = MapDifficulty(7 * DAY, diff == RAID_DIFFICULTY_10MAN_NORMAL ? 10 : 25, false);
                _addedMapDiffKeys.push_back(key);
            }
        }

        ResetWarningCapture::Start();
    }

    void TearDown() override
    {
        ResetWarningCapture::Stop();

        for (auto const& [guid, mapId, diff] : _createdBinds)
            sInstanceSaveMgr->PlayerUnbindInstance(guid, mapId, diff, false);
        _createdBinds.clear();

        for (uint32 key : _addedMapDiffKeys)
            sMapDifficultyMap.erase(key);
        _addedMapDiffKeys.clear();

        sMapStore.SetEntry(MAP_NAXXRAMAS, _savedNaxxEntry.has_value() ? new MapEntry(*_savedNaxxEntry) : nullptr);
        DrainCharacterOps();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* AddRaidPlayer(ObjectGuid::LowType guidLow, std::string const& name, InstanceMap& map,
        Difficulty preference)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetRaidDifficulty(preference);
        player->GetMapRef().link(&map, player);
        return player;
    }

    std::optional<MapEntry> _savedNaxxEntry;
    std::vector<uint32> _addedMapDiffKeys;
    std::vector<std::tuple<ObjectGuid, uint32, Difficulty>> _createdBinds;
};
}

TEST_F(InstanceResetWarningDifficultyTest, ResetWarningUsesInstanceDifficultyForDownscaledRaid)
{
    InstanceMap naxx25(MAP_NAXXRAMAS, 96101, RAID_DIFFICULTY_25MAN_NORMAL, GetTestMap());
    TestPlayer* player = AddRaidPlayer(9601, "HeroicPrefRaider", naxx25, RAID_DIFFICULTY_25MAN_HEROIC);

    naxx25.SendResetWarnings(1800);

    auto const& packets = ResetWarningCapture::Sent[player->GetSession()];
    ASSERT_EQ(packets.size(), 1u);

    WorldPacket packet = packets[0];
    uint32 type = 0;
    uint32 mapId = 0;
    uint32 difficulty = 0;
    uint32 timeLeft = 0;
    packet >> type >> mapId >> difficulty >> timeLeft;

    EXPECT_EQ(type, uint32(RAID_INSTANCE_WARNING_MIN));
    EXPECT_EQ(mapId, uint32(MAP_NAXXRAMAS));
    EXPECT_EQ(difficulty, uint32(RAID_DIFFICULTY_25MAN_NORMAL));
    EXPECT_EQ(timeLeft, 1800u);
    EXPECT_EQ(packet.rpos(), packet.size());
}

TEST_F(InstanceResetWarningDifficultyTest, ExtendedBindSuppressesResetWarningWhenPreferenceDiffers)
{
    time_t const now = GameTime::GetGameTime().count();
    sInstanceSaveMgr->SetResetTimeFor(MAP_NAXXRAMAS, RAID_DIFFICULTY_10MAN_NORMAL, now + 1800);
    sInstanceSaveMgr->SetExtendedResetTimeFor(MAP_NAXXRAMAS, RAID_DIFFICULTY_10MAN_NORMAL, now + 1800 + 7 * DAY);

    InstanceMap naxx10(MAP_NAXXRAMAS, 96102, RAID_DIFFICULTY_10MAN_NORMAL, GetTestMap());
    TestPlayer* extendedPlayer = AddRaidPlayer(9602, "ExtendedRaider", naxx10, RAID_DIFFICULTY_25MAN_HEROIC);
    TestPlayer* normalPlayer = AddRaidPlayer(9603, "UnboundRaider", naxx10, RAID_DIFFICULTY_25MAN_HEROIC);

    InstanceSave* save = sInstanceSaveMgr->AddInstanceSave(MAP_NAXXRAMAS, 96102, RAID_DIFFICULTY_10MAN_NORMAL, true);
    ASSERT_NE(save, nullptr);

    sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(extendedPlayer->GetGUID());
    InstancePlayerBind* bind = sInstanceSaveMgr->PlayerBindToInstance(extendedPlayer->GetGUID(), save, true);
    ASSERT_NE(bind, nullptr);
    bind->extended = true;
    _createdBinds.emplace_back(extendedPlayer->GetGUID(), MAP_NAXXRAMAS, RAID_DIFFICULTY_10MAN_NORMAL);

    naxx10.SendResetWarnings(1800);

    // Extended bind on the actual 10N difficulty must suppress the expiration warning.
    EXPECT_TRUE(ResetWarningCapture::Sent[extendedPlayer->GetSession()].empty());

    // Unbound player in the same instance still gets the warning with the map's 10N difficulty.
    auto const& normalPackets = ResetWarningCapture::Sent[normalPlayer->GetSession()];
    ASSERT_EQ(normalPackets.size(), 1u);
    WorldPacket packet = normalPackets[0];
    uint32 type = 0;
    uint32 mapId = 0;
    uint32 difficulty = 0;
    uint32 timeLeft = 0;
    packet >> type >> mapId >> difficulty >> timeLeft;
    EXPECT_EQ(type, uint32(RAID_INSTANCE_WARNING_MIN));
    EXPECT_EQ(mapId, uint32(MAP_NAXXRAMAS));
    EXPECT_EQ(difficulty, uint32(RAID_DIFFICULTY_10MAN_NORMAL));
    EXPECT_EQ(timeLeft, 1800u);
}
