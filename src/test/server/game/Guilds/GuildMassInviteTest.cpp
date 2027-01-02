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

#include "ByteBuffer.h"
#include "CalendarMgr.h"
#include "CalendarPackets.h"
#include "CharacterCache.h"
#include "Define.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
class GuildMassInviteCapture : public ServerScript
{
public:
    GuildMassInviteCapture()
        : ServerScript("GuildMassInvitePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != TargetSession)
            return;

        uint16 opcode = packet.GetOpcode();
        if (opcode == SMSG_CALENDAR_FILTER_GUILD)
        {
            FilterPackets.emplace_back(packet);
            return;
        }

        if (opcode != SMSG_CALENDAR_COMMAND_RESULT || packet.size() < 9)
            return;

        ByteBuffer copy(packet);
        copy.read_skip<uint32>();
        copy.read_skip<uint8>();
        std::string param;
        copy >> param;
        uint32 err = 0;
        copy >> err;
        Errors.push_back(CalendarError(err));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildMassInviteCapture();
    }

    inline static GuildMassInviteCapture* Instance = nullptr;
    inline static WorldSession* TargetSession = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> FilterPackets;
    inline static std::vector<CalendarError> Errors;
};

class MassInviteTestGuild : public Guild
{
public:
    explicit MassInviteTestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_name = "MassInviteTestGuild";
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, 0);
    }

    void AddMemberForTest(ObjectGuid guid, uint8 rankId)
    {
        m_members.emplace(std::piecewise_construct, std::forward_as_tuple(guid.GetCounter()),
            std::forward_as_tuple(m_id, guid, rankId));
    }

    void SetMemberRankForTest(ObjectGuid::LowType guidLow, uint8 rankId)
    {
        auto itr = m_members.find(guidLow);
        ASSERT_NE(itr, m_members.end());
        itr->second = Member(m_id, itr->second.GetGUID(), rankId);
    }
};

std::map<ObjectGuid, uint8> ParseFilterGuildPacket(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    uint32 count = 0;
    copy >> count;

    std::map<ObjectGuid, uint8> result;
    for (uint32 i = 0; i < count; ++i)
    {
        ObjectGuid guid;
        uint8 level = 0;
        copy >> guid.ReadAsPacked();
        copy >> level;
        result[guid] = level;
    }

    return result;
}

class GuildMassInviteTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        GuildMassInviteCapture::EnsureRegistered();
        GuildMassInviteCapture::FilterPackets.clear();
        GuildMassInviteCapture::Errors.clear();
        GuildMassInviteCapture::TargetSession = nullptr;
        GuildMassInviteCapture::Capturing = true;
    }

    void TearDown() override
    {
        GuildMassInviteCapture::Capturing = false;
        GuildMassInviteCapture::TargetSession = nullptr;
        GuildMassInviteCapture::FilterPackets.clear();
        GuildMassInviteCapture::Errors.clear();

        for (uint32 guildId : RegisteredGuilds)
            sGuildMgr->RemoveGuild(guildId);

        RegisteredGuilds.clear();
        OwnedGuilds.clear();

        for (auto const& entry : AddedCacheEntries)
            sCharacterCache->DeleteCharacterCacheEntry(entry.first, entry.second);

        AddedCacheEntries.clear();

        for (TestPlayer* player : AddedPlayers)
            ObjectAccessor::RemoveObject<Player>(player);

        AddedPlayers.clear();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayerInAccessor(ObjectGuid::LowType guidLow, std::string const& name, uint8 level)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetUInt32Value(UNIT_FIELD_LEVEL, level);
        ObjectAccessor::AddObject<Player>(player);
        AddedPlayers.push_back(player);
        return player;
    }

    MassInviteTestGuild* CreateGuild(uint32 guildId)
    {
        auto guild = std::make_unique<MassInviteTestGuild>(guildId);
        MassInviteTestGuild* ptr = guild.get();
        sGuildMgr->AddGuild(ptr);
        RegisteredGuilds.push_back(guildId);
        OwnedGuilds.push_back(std::move(guild));
        return ptr;
    }

    void AddOfflineCacheEntry(ObjectGuid guid, std::string const& name, uint8 level)
    {
        sCharacterCache->AddCharacterCacheEntry(
            guid, guid.GetCounter(), name, GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, level);
        AddedCacheEntries.emplace_back(guid, name);
    }

    void RunGuildFilter(TestPlayer* player, uint32 minLevel, uint32 maxLevel, uint32 minRank)
    {
        GuildMassInviteCapture::FilterPackets.clear();
        GuildMassInviteCapture::Errors.clear();
        GuildMassInviteCapture::TargetSession = player->GetSession();

        WorldPackets::Calendar::GuildFilter filterPkt(WorldPacket(CMSG_CALENDAR_GUILD_FILTER, 12));
        filterPkt.MinimumLevel = minLevel;
        filterPkt.MaximumLevel = maxLevel;
        filterPkt.MinimumRank = minRank;
        player->GetSession()->HandleCalendarGuildFilter(filterPkt);
    }

    std::vector<TestPlayer*> AddedPlayers;
    std::vector<uint32> RegisteredGuilds;
    std::vector<std::unique_ptr<MassInviteTestGuild>> OwnedGuilds;
    std::vector<std::pair<ObjectGuid, std::string>> AddedCacheEntries;
};
}

TEST_F(GuildMassInviteTest, CapReservesCreatorSlotAndCountsOnlyMatches)
{
    MassInviteTestGuild* guild = CreateGuild(590);
    guild->AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
    guild->AddRankForTest(GR_OFFICER, "Officer", GR_RIGHT_GCHATLISTEN);
    guild->AddRankForTest(GR_VETERAN, "Veteran", GR_RIGHT_GCHATLISTEN);

    // Populate all 101 members first so the unordered_map iteration order is fixed.
    constexpr ObjectGuid::LowType baseGuidLow = 95001;
    for (uint32 i = 0; i < CALENDAR_MAX_INVITES + 1; ++i)
        guild->AddMemberForTest(ObjectGuid::Create<HighGuid::Player>(baseGuidLow + i), GR_OFFICER);

    auto const& members = guild->GetUnorderedMembers();
    ObjectGuid::LowType creatorLow = members.begin()->first;
    ObjectGuid::LowType trailingLow = creatorLow;
    for (auto const& [low, member] : members)
        trailingLow = low;

    ASSERT_NE(creatorLow, trailingLow);

    // Place the creator first and the extra member last in iteration order.
    guild->SetMemberRankForTest(creatorLow, GR_GUILDMASTER);
    guild->SetMemberRankForTest(trailingLow, GR_VETERAN);

    TestPlayer* creator = CreatePlayerInAccessor(creatorLow, "Massinvcreator", 80);
    creator->SetUInt32Value(PLAYER_GUILDID, guild->GetId());

    ObjectGuid trailingGuid = ObjectGuid::Create<HighGuid::Player>(trailingLow);
    for (auto const& [low, member] : members)
    {
        if (low == creatorLow)
            continue;

        uint8 level = (low == trailingLow) ? 70 : 80;
        AddOfflineCacheEntry(member.GetGUID(), "Massinvm" + std::to_string(low), level);
    }

    // 100 matching non-creators exceed the 100-invite limit once the creator is included.
    RunGuildFilter(creator, 70, 80, GR_VETERAN);
    EXPECT_TRUE(GuildMassInviteCapture::FilterPackets.empty());
    EXPECT_EQ(GuildMassInviteCapture::Errors,
        (std::vector<CalendarError>{ CALENDAR_ERROR_INVITES_EXCEEDED }));

    // 99 matching non-creators plus a trailing member filtered out by level still succeed.
    RunGuildFilter(creator, 80, 80, GR_VETERAN);
    EXPECT_TRUE(GuildMassInviteCapture::Errors.empty());
    ASSERT_EQ(GuildMassInviteCapture::FilterPackets.size(), 1u);
    auto byLevel = ParseFilterGuildPacket(GuildMassInviteCapture::FilterPackets[0]);
    EXPECT_EQ(byLevel.size(), std::size_t(CALENDAR_MAX_INVITES - 1));
    EXPECT_FALSE(byLevel.count(creator->GetGUID()));
    EXPECT_FALSE(byLevel.count(trailingGuid));

    // 99 matching non-creators plus a trailing member filtered out by rank still succeed.
    RunGuildFilter(creator, 70, 80, GR_OFFICER);
    EXPECT_TRUE(GuildMassInviteCapture::Errors.empty());
    ASSERT_EQ(GuildMassInviteCapture::FilterPackets.size(), 1u);
    auto byRank = ParseFilterGuildPacket(GuildMassInviteCapture::FilterPackets[0]);
    EXPECT_EQ(byRank.size(), std::size_t(CALENDAR_MAX_INVITES - 1));
    EXPECT_FALSE(byRank.count(creator->GetGUID()));
    EXPECT_FALSE(byRank.count(trailingGuid));
}
