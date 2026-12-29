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

#include "AreaDefines.h"
#include "ByteBuffer.h"
#include "CalendarMgr.h"
#include "Common.h"
#include "DatabaseEnv.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GameTime.h"
#include "gtest/gtest.h"
#include "InstanceSaveMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h" // after game headers: has using namespace testing
#include <algorithm>
#include <cstddef>
#include <ctime>
#include <string>
#include <utility>
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

struct ParsedLockoutUpdated
{
    uint32 CurrentTime = 0;
    uint32 MapId = 0;
    uint32 Difficulty = 0;
    uint32 OldReset = 0;
    uint32 NewReset = 0;
};

struct ParsedRaidInfoEntry
{
    uint32 MapId = 0;
    uint32 Difficulty = 0;
    ObjectGuid InstanceId;
    uint8 Locked = 0;
    uint8 Extended = 0;
    uint32 ResetTime = 0;
};

class CalendarTextExtendCapture : public ServerScript
{
public:
    CalendarTextExtendCapture()
        : ServerScript("CalendarTextExtendCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        switch (packet.GetOpcode())
        {
            case SMSG_CALENDAR_SEND_EVENT:
            case SMSG_CALENDAR_EVENT_UPDATED_ALERT:
            case SMSG_CALENDAR_COMMAND_RESULT:
            case SMSG_CALENDAR_RAID_LOCKOUT_UPDATED:
            case SMSG_RAID_INSTANCE_INFO:
                Sent.push_back(CapturedPacket{ session, packet });
                break;
            default:
                break;
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CalendarTextExtendCapture();
    }

    inline static CalendarTextExtendCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

std::string RepeatUtf8(std::string const& unit, std::size_t count)
{
    std::string result;
    result.reserve(unit.size() * count);
    for (std::size_t i = 0; i < count; ++i)
        result += unit;

    return result;
}

uint32 ParseCommandResult(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    copy.read_skip<uint32>();
    copy.read_skip<uint8>();
    std::string param;
    copy >> param;
    uint32 err = 0;
    copy >> err;
    EXPECT_EQ(copy.rpos(), copy.size());
    return err;
}

ParsedLockoutUpdated ParseLockoutUpdated(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    ParsedLockoutUpdated parsed;
    copy >> parsed.CurrentTime;
    copy >> parsed.MapId;
    copy >> parsed.Difficulty;
    copy >> parsed.OldReset;
    copy >> parsed.NewReset;
    EXPECT_EQ(copy.rpos(), copy.size());
    return parsed;
}

std::vector<ParsedRaidInfoEntry> ParseRaidInfo(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    uint32 count = 0;
    copy >> count;
    std::vector<ParsedRaidInfoEntry> entries;
    entries.reserve(count);
    for (uint32 i = 0; i < count; ++i)
    {
        ParsedRaidInfoEntry entry;
        copy >> entry.MapId;
        copy >> entry.Difficulty;
        copy >> entry.InstanceId;
        copy >> entry.Locked;
        copy >> entry.Extended;
        copy >> entry.ResetTime;
        entries.push_back(entry);
    }

    EXPECT_EQ(copy.rpos(), copy.size());
    return entries;
}

class CalendarTextAndExtendTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CalendarTextExtendCapture::EnsureRegistered();
        CalendarTextExtendCapture::Sent.clear();
        CalendarTextExtendCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        PlayerOne = CreateTestPlayer(8601, "Caltext");
        PlayerOne->SetName("Caltext");
        PlayerOne->SetUInt32Value(UNIT_FIELD_LEVEL, 80);
        ObjectAccessor::AddObject<Player>(PlayerOne);
    }

    void TearDown() override
    {
        CalendarTextExtendCapture::Capturing = false;
        CalendarTextExtendCapture::Sent.clear();

        for (uint64 eventId : CreatedEvents)
            if (sCalendarMgr->GetEvent(eventId))
                sCalendarMgr->RemoveEvent(eventId, ObjectGuid::Empty);
        CreatedEvents.clear();

        for (auto const& [mapId, diff] : CreatedBinds)
            sInstanceSaveMgr->PlayerUnbindInstance(PlayerOne->GetGUID(), mapId, diff, false);
        CreatedBinds.clear();

        for (uint32 key : AddedMapDifficulties)
            sMapDifficultyMap.erase(key);
        AddedMapDifficulties.clear();

        if (PlayerOne)
            ObjectAccessor::RemoveObject<Player>(PlayerOne);

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    WorldPacket BuildAddEventPacket(std::string const& title, std::string const& description, time_t eventTime) const
    {
        WorldPacket pkt(CMSG_CALENDAR_ADD_EVENT, 128);
        pkt << title;
        pkt << description;
        pkt << uint8(CALENDAR_TYPE_RAID);
        pkt << uint8(CALENDAR_REPEAT_NEVER);
        pkt << uint32(CALENDAR_MAX_INVITES);
        pkt << int32(-1);
        pkt.AppendPackedTime(eventTime);
        pkt.AppendPackedTime(eventTime);
        pkt << uint32(CALENDAR_FLAG_ALL_ALLOWED);
        pkt << uint32(1);
        pkt << PlayerOne->GetGUID().WriteAsPacked();
        pkt << uint8(CALENDAR_STATUS_CONFIRMED);
        pkt << uint8(CALENDAR_RANK_OWNER);
        return pkt;
    }

    WorldPacket BuildUpdateEventPacket(uint64 eventId, std::string const& title, std::string const& description,
        time_t eventTime) const
    {
        WorldPacket pkt(CMSG_CALENDAR_UPDATE_EVENT, 128);
        pkt << uint64(eventId);
        pkt << uint64(0);
        pkt << title;
        pkt << description;
        pkt << uint8(CALENDAR_TYPE_RAID);
        pkt << uint8(CALENDAR_REPEAT_NEVER);
        pkt << uint32(CALENDAR_MAX_INVITES);
        pkt << int32(-1);
        pkt.AppendPackedTime(eventTime);
        pkt.AppendPackedTime(eventTime);
        pkt << uint32(CALENDAR_FLAG_ALL_ALLOWED);
        return pkt;
    }

    void TrackNewEvents()
    {
        for (CalendarEvent const* ev : sCalendarMgr->GetEvents())
        {
            uint64 id = ev->GetEventId();
            if (std::find(CreatedEvents.begin(), CreatedEvents.end(), id) == CreatedEvents.end())
                CreatedEvents.push_back(id);
        }
    }

    std::vector<WorldPacket> PacketsFor(uint16 opcode) const
    {
        std::vector<WorldPacket> matches;
        for (CapturedPacket const& entry : CalendarTextExtendCapture::Sent)
            if (entry.Session == PlayerOne->GetSession() && entry.Packet.GetOpcode() == opcode)
                matches.push_back(entry.Packet);

        return matches;
    }

    void EnsureDungeonMap(uint32 mapId)
    {
        if (!sMapStore.LookupEntry(mapId))
        {
            MapEntry* map = new MapEntry{};
            map->MapID = mapId;
            map->map_type = MAP_INSTANCE;
            map->entrance_map = -1;
            sMapStore.SetEntry(mapId, map);
        }

        uint32 normalKey = MAKE_PAIR32(mapId, DUNGEON_DIFFICULTY_NORMAL);
        if (!sMapDifficultyMap.contains(normalKey))
        {
            sMapDifficultyMap[normalKey] = MapDifficulty(0, 5, false);
            AddedMapDifficulties.push_back(normalKey);
        }

        uint32 heroicKey = MAKE_PAIR32(mapId, DUNGEON_DIFFICULTY_HEROIC);
        if (!sMapDifficultyMap.contains(heroicKey))
        {
            sMapDifficultyMap[heroicKey] = MapDifficulty(DAY, 5, false);
            AddedMapDifficulties.push_back(heroicKey);
        }
    }

    TestPlayer* PlayerOne = nullptr;
    std::vector<uint64> CreatedEvents;
    std::vector<std::pair<uint32, Difficulty>> CreatedBinds;
    std::vector<uint32> AddedMapDifficulties;
};
} // namespace

TEST_F(CalendarTextAndExtendTest, CreateAndUpdateAcceptMultibyteUtf8WithinCharacterLimits)
{
    time_t const future = GameTime::GetGameTime().count() + 2 * DAY;
    std::string const cyrillicChar = "\xD0\x90"; // Cyrillic 'А' (2 UTF-8 bytes)
    std::string const title20 = RepeatUtf8(cyrillicChar, 20);
    std::string const desc150 = RepeatUtf8(cyrillicChar, 150);

    WorldPacket addPkt = BuildAddEventPacket(title20, desc150, future);
    PlayerOne->GetSession()->HandleCalendarAddEvent(addPkt);
    TrackNewEvents();

    EXPECT_TRUE(PacketsFor(SMSG_CALENDAR_COMMAND_RESULT).empty());
    ASSERT_EQ(PacketsFor(SMSG_CALENDAR_SEND_EVENT).size(), 1u);
    ASSERT_EQ(CreatedEvents.size(), 1u);

    CalendarEvent* ev = sCalendarMgr->GetEvent(CreatedEvents[0]);
    ASSERT_NE(ev, nullptr);
    EXPECT_EQ(ev->GetTitle(), title20);
    EXPECT_EQ(ev->GetDescription(), desc150);

    CalendarTextExtendCapture::Sent.clear();
    std::string const title31 = RepeatUtf8(cyrillicChar, 31);
    std::string const desc255 = RepeatUtf8(cyrillicChar, 255);
    WorldPacket updatePkt = BuildUpdateEventPacket(ev->GetEventId(), title31, desc255, future + HOUR);
    PlayerOne->GetSession()->HandleCalendarUpdateEvent(updatePkt);

    EXPECT_TRUE(PacketsFor(SMSG_CALENDAR_COMMAND_RESULT).empty());
    ASSERT_EQ(PacketsFor(SMSG_CALENDAR_EVENT_UPDATED_ALERT).size(), 1u);
    EXPECT_EQ(ev->GetTitle(), title31);
    EXPECT_EQ(ev->GetDescription(), desc255);
}

TEST_F(CalendarTextAndExtendTest, InvalidTextAndPastUpdateSendCalendarCommandResult)
{
    time_t const now = GameTime::GetGameTime().count();
    time_t const future = now + 2 * DAY;

    // Creating an event with 32 characters (over the 31-character limit) returns an error and drains the packet
    std::string const overTitle(32, 'A');
    WorldPacket overTitlePkt = BuildAddEventPacket(overTitle, "Valid description", future);
    PlayerOne->GetSession()->HandleCalendarAddEvent(overTitlePkt);
    TrackNewEvents();

    EXPECT_TRUE(CreatedEvents.empty());
    EXPECT_EQ(overTitlePkt.rpos(), overTitlePkt.size());
    auto results = PacketsFor(SMSG_CALENDAR_COMMAND_RESULT);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(ParseCommandResult(results[0]), uint32(CALENDAR_ERROR_INTERNAL));

    // Creating an event with 256 characters in description returns an error and drains the packet
    CalendarTextExtendCapture::Sent.clear();
    std::string const overDesc(256, 'B');
    WorldPacket overDescAdd = BuildAddEventPacket("Valid Title", overDesc, future);
    PlayerOne->GetSession()->HandleCalendarAddEvent(overDescAdd);
    TrackNewEvents();

    EXPECT_TRUE(CreatedEvents.empty());
    EXPECT_EQ(overDescAdd.rpos(), overDescAdd.size());
    results = PacketsFor(SMSG_CALENDAR_COMMAND_RESULT);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(ParseCommandResult(results[0]), uint32(CALENDAR_ERROR_INTERNAL));

    // Create a valid event to test update failures
    CalendarTextExtendCapture::Sent.clear();
    PlayerOne->GetSession()->SetCalendarEventCreationCooldown(0);
    WorldPacket validAdd = BuildAddEventPacket("Original Title", "Original Desc", future);
    PlayerOne->GetSession()->HandleCalendarAddEvent(validAdd);
    TrackNewEvents();
    ASSERT_EQ(CreatedEvents.size(), 1u);
    CalendarEvent* ev = sCalendarMgr->GetEvent(CreatedEvents[0]);
    ASSERT_NE(ev, nullptr);

    // Title over 31 characters on update returns an error
    CalendarTextExtendCapture::Sent.clear();
    WorldPacket overTitleUpdate = BuildUpdateEventPacket(ev->GetEventId(), overTitle, "Desc", future);
    PlayerOne->GetSession()->HandleCalendarUpdateEvent(overTitleUpdate);

    EXPECT_EQ(ev->GetTitle(), "Original Title");
    results = PacketsFor(SMSG_CALENDAR_COMMAND_RESULT);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(ParseCommandResult(results[0]), uint32(CALENDAR_ERROR_INTERNAL));

    // Description over 255 characters on update returns an error
    CalendarTextExtendCapture::Sent.clear();
    WorldPacket overDescUpdate = BuildUpdateEventPacket(ev->GetEventId(), "New Title", overDesc, future);
    PlayerOne->GetSession()->HandleCalendarUpdateEvent(overDescUpdate);

    EXPECT_EQ(ev->GetTitle(), "Original Title");
    EXPECT_EQ(ev->GetDescription(), "Original Desc");
    results = PacketsFor(SMSG_CALENDAR_COMMAND_RESULT);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(ParseCommandResult(results[0]), uint32(CALENDAR_ERROR_INTERNAL));

    // Past date on update returns CALENDAR_ERROR_EVENT_PASSED
    CalendarTextExtendCapture::Sent.clear();
    WorldPacket pastUpdate = BuildUpdateEventPacket(ev->GetEventId(), "Past Title", "Desc", now - 2 * DAY);
    PlayerOne->GetSession()->HandleCalendarUpdateEvent(pastUpdate);

    EXPECT_EQ(ev->GetTitle(), "Original Title");
    results = PacketsFor(SMSG_CALENDAR_COMMAND_RESULT);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(ParseCommandResult(results[0]), uint32(CALENDAR_ERROR_EVENT_PASSED));
}

TEST_F(CalendarTextAndExtendTest, HeroicFiveManLockCanBeExtendedAndUnextended)
{
    EnsureDungeonMap(MAP_UTGARDE_KEEP);
    time_t const now = GameTime::GetGameTime().count();
    time_t const resetTime = now + DAY;
    time_t const extendedResetTime = now + 2 * DAY;

    sInstanceSaveMgr->SetResetTimeFor(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, resetTime);
    sInstanceSaveMgr->SetExtendedResetTimeFor(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, extendedResetTime);

    InstanceSave* heroicSave = sInstanceSaveMgr->AddInstanceSave(MAP_UTGARDE_KEEP, 95001,
        DUNGEON_DIFFICULTY_HEROIC, true);
    ASSERT_NE(heroicSave, nullptr);

    sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(PlayerOne->GetGUID());
    InstancePlayerBind* bind = sInstanceSaveMgr->PlayerBindToInstance(PlayerOne->GetGUID(), heroicSave, true);
    ASSERT_NE(bind, nullptr);
    CreatedBinds.emplace_back(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC);
    EXPECT_FALSE(bind->extended);

    // Extending a Heroic 5-man lock persists and notifies both calendar and raid info
    CalendarTextExtendCapture::Sent.clear();
    WorldPacket extendPkt(CMSG_SET_SAVED_INSTANCE_EXTEND, 9);
    extendPkt << uint32(MAP_UTGARDE_KEEP) << uint32(DUNGEON_DIFFICULTY_HEROIC) << uint8(1);
    PlayerOne->GetSession()->HandleSetSavedInstanceExtend(extendPkt);

    EXPECT_TRUE(bind->extended);
    auto updates = PacketsFor(SMSG_CALENDAR_RAID_LOCKOUT_UPDATED);
    ASSERT_EQ(updates.size(), 1u);
    ParsedLockoutUpdated extendedUpdate = ParseLockoutUpdated(updates[0]);
    EXPECT_EQ(extendedUpdate.MapId, uint32(MAP_UTGARDE_KEEP));
    EXPECT_EQ(extendedUpdate.Difficulty, uint32(DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_GT(extendedUpdate.NewReset, extendedUpdate.OldReset);

    CalendarTextExtendCapture::Sent.clear();
    PlayerOne->SendRaidInfo();
    auto raidInfos = PacketsFor(SMSG_RAID_INSTANCE_INFO);
    ASSERT_EQ(raidInfos.size(), 1u);
    auto entries = ParseRaidInfo(raidInfos[0]);
    ASSERT_EQ(entries.size(), 1u);
    EXPECT_EQ(entries[0].MapId, uint32(MAP_UTGARDE_KEEP));
    EXPECT_EQ(entries[0].Difficulty, uint32(DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(entries[0].Extended, 1u);

    // Unextending the Heroic 5-man lock clears it again
    CalendarTextExtendCapture::Sent.clear();
    WorldPacket unextendPkt(CMSG_SET_SAVED_INSTANCE_EXTEND, 9);
    unextendPkt << uint32(MAP_UTGARDE_KEEP) << uint32(DUNGEON_DIFFICULTY_HEROIC) << uint8(0);
    PlayerOne->GetSession()->HandleSetSavedInstanceExtend(unextendPkt);

    EXPECT_FALSE(bind->extended);
    updates = PacketsFor(SMSG_CALENDAR_RAID_LOCKOUT_UPDATED);
    ASSERT_EQ(updates.size(), 1u);
    ParsedLockoutUpdated revertedUpdate = ParseLockoutUpdated(updates[0]);
    EXPECT_LT(revertedUpdate.NewReset, revertedUpdate.OldReset);

    // Normal 5-man dungeons remain non-extendable
    InstanceSave* normalSave = sInstanceSaveMgr->AddInstanceSave(MAP_UTGARDE_KEEP, 95002,
        DUNGEON_DIFFICULTY_NORMAL, true);
    ASSERT_NE(normalSave, nullptr);
    InstancePlayerBind* normalBind = sInstanceSaveMgr->PlayerBindToInstance(PlayerOne->GetGUID(), normalSave, true);
    ASSERT_NE(normalBind, nullptr);
    CreatedBinds.emplace_back(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_NORMAL);

    CalendarTextExtendCapture::Sent.clear();
    WorldPacket normalExtendPkt(CMSG_SET_SAVED_INSTANCE_EXTEND, 9);
    normalExtendPkt << uint32(MAP_UTGARDE_KEEP) << uint32(DUNGEON_DIFFICULTY_NORMAL) << uint8(1);
    PlayerOne->GetSession()->HandleSetSavedInstanceExtend(normalExtendPkt);

    EXPECT_FALSE(normalBind->extended);
    EXPECT_TRUE(PacketsFor(SMSG_CALENDAR_RAID_LOCKOUT_UPDATED).empty());
}

TEST_F(CalendarTextAndExtendTest, HeroicFiveManInstanceExtendsFullLockRespawnTime)
{
    EnsureDungeonMap(MAP_UTGARDE_KEEP);
    time_t const now = GameTime::GetGameTime().count();
    time_t const resetTime = now + DAY;
    time_t const extendedResetTime = now + 2 * DAY;

    sInstanceSaveMgr->SetResetTimeFor(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, resetTime);
    sInstanceSaveMgr->SetExtendedResetTimeFor(MAP_UTGARDE_KEEP, DUNGEON_DIFFICULTY_HEROIC, extendedResetTime);

    InstanceMap heroicMap(MAP_UTGARDE_KEEP, 95003, DUNGEON_DIFFICULTY_HEROIC, GetTestMap());
    EXPECT_EQ(heroicMap.GetInstanceResetPeriod(), time_t(DAY));

    time_t creatureRespawn = now + DAY;
    heroicMap.SaveCreatureRespawnTime(99001, creatureRespawn);
    EXPECT_GT(creatureRespawn, extendedResetTime);
    EXPECT_EQ(heroicMap.GetCreatureRespawnTime(99001), creatureRespawn);

    time_t goRespawn = now + DAY;
    heroicMap.SaveGORespawnTime(99002, goRespawn);
    EXPECT_GT(goRespawn, extendedResetTime);
    EXPECT_EQ(heroicMap.GetGORespawnTime(99002), goRespawn);

    // Normal 5-man dungeons have no reset period and keep their original respawn time
    InstanceMap normalMap(MAP_UTGARDE_KEEP, 95004, DUNGEON_DIFFICULTY_NORMAL, GetTestMap());
    EXPECT_EQ(normalMap.GetInstanceResetPeriod(), time_t(0));

    time_t normalRespawn = now + DAY;
    normalMap.SaveCreatureRespawnTime(99003, normalRespawn);
    EXPECT_EQ(normalRespawn, now + DAY);
    EXPECT_EQ(normalMap.GetCreatureRespawnTime(99003), now + DAY);
}
