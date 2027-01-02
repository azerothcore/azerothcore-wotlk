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

#include "Channel.h"
#include "ChannelMgr.h"
#include "DBCStores.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstring>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_CHANNEL_GENERAL = 1;
constexpr uint32 TEST_CHANNEL_TRADE = 2;
constexpr uint32 TEST_CHANNEL_LOCAL_DEFENSE = 22;
constexpr uint32 TEST_CHANNEL_WORLD_DEFENSE = 23;
constexpr uint32 TEST_CHANNEL_LFG = 26;

constexpr uint32 TEST_ZONE_ELWYNN = 12;
constexpr uint32 TEST_ZONE_STORMWIND = 1519;

class ChannelTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void SetZoneIdForTest(uint32 zoneId)
    {
        _zoneId = zoneId;
        _updatePositionData = false;
    }
};

struct ChannelNotifyEvent
{
    WorldSession* Session = nullptr;
    uint8 Type = 0;
    std::string ChannelName;
};

class ChannelNotifyCapture : public ServerScript
{
public:
    ChannelNotifyCapture() : ServerScript("ChannelNotifyCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Tracking || packet.GetOpcode() != SMSG_CHANNEL_NOTIFY)
            return;

        ByteBuffer copy(packet);
        uint8 type = 0;
        std::string name;
        copy >> type >> name;
        Events.push_back({ session, type, std::move(name) });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ChannelNotifyCapture();
    }

    inline static ChannelNotifyCapture* Instance = nullptr;
    inline static bool Tracking = false;
    inline static std::vector<ChannelNotifyEvent> Events;
};

WorldPacket MakeJoinChannelPacket(uint32 channelId, std::string const& name, std::string const& password = "")
{
    WorldPacket pkt(CMSG_JOIN_CHANNEL, 4 + 1 + 1 + name.size() + 1 + password.size() + 1);
    pkt << channelId;
    pkt << uint8(0);
    pkt << uint8(0);
    pkt << name;
    pkt << password;
    return pkt;
}

WorldPacket MakeLeaveChannelPacket(uint32 channelId, std::string const& name)
{
    WorldPacket pkt(CMSG_LEAVE_CHANNEL, 4 + name.size() + 1);
    pkt << channelId;
    pkt << name;
    return pkt;
}

WorldPacket MakeChannelPasswordPacket(std::string const& name, std::string const& password)
{
    WorldPacket pkt(CMSG_CHANNEL_PASSWORD, name.size() + 1 + password.size() + 1);
    pkt << name;
    pkt << password;
    return pkt;
}

ChatChannelsEntry* MakeChatChannelEntry(uint32 id, uint32 flags, char const* patternEn, char const* patternFr = nullptr)
{
    auto* entry = new ChatChannelsEntry();
    std::memset(entry, 0, sizeof(ChatChannelsEntry));
    entry->ChannelID = id;
    entry->flags = flags;
    entry->pattern[LOCALE_enUS] = patternEn;
    if (patternFr)
        entry->pattern[LOCALE_frFR] = patternFr;

    return entry;
}

AreaTableEntry* MakeAreaEntry(uint32 id, uint32 flags, char const* nameEn)
{
    auto* entry = new AreaTableEntry();
    std::memset(entry, 0, sizeof(AreaTableEntry));
    entry->ID = id;
    entry->flags = flags;
    entry->area_name[LOCALE_enUS] = nameEn;
    return entry;
}

class ChannelJoinChecksTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ChannelNotifyCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        sChatChannelsStore.SetEntry(TEST_CHANNEL_GENERAL,
            MakeChatChannelEntry(TEST_CHANNEL_GENERAL,
                CHANNEL_DBC_FLAG_INITIAL | CHANNEL_DBC_FLAG_ZONE_DEP | CHANNEL_DBC_FLAG_UNK1,
                "General - %s", "G\xC3\xA9n\xC3\xA9ral - %s"));
        sChatChannelsStore.SetEntry(TEST_CHANNEL_TRADE,
            MakeChatChannelEntry(TEST_CHANNEL_TRADE,
                CHANNEL_DBC_FLAG_INITIAL | CHANNEL_DBC_FLAG_ZONE_DEP | CHANNEL_DBC_FLAG_TRADE |
                CHANNEL_DBC_FLAG_CITY_ONLY | CHANNEL_DBC_FLAG_CITY_ONLY2,
                "Trade - %s", "Commerce - %s"));
        sChatChannelsStore.SetEntry(TEST_CHANNEL_LOCAL_DEFENSE,
            MakeChatChannelEntry(TEST_CHANNEL_LOCAL_DEFENSE,
                CHANNEL_DBC_FLAG_INITIAL | CHANNEL_DBC_FLAG_ZONE_DEP | CHANNEL_DBC_FLAG_DEFENSE,
                "LocalDefense - %s"));
        sChatChannelsStore.SetEntry(TEST_CHANNEL_WORLD_DEFENSE,
            MakeChatChannelEntry(TEST_CHANNEL_WORLD_DEFENSE,
                CHANNEL_DBC_FLAG_GLOBAL | CHANNEL_DBC_FLAG_DEFENSE,
                "WorldDefense"));
        sChatChannelsStore.SetEntry(TEST_CHANNEL_LFG,
            MakeChatChannelEntry(TEST_CHANNEL_LFG,
                CHANNEL_DBC_FLAG_INITIAL | CHANNEL_DBC_FLAG_TRADE | CHANNEL_DBC_FLAG_CITY_ONLY |
                CHANNEL_DBC_FLAG_CITY_ONLY2 | CHANNEL_DBC_FLAG_LFG,
                "LookingForGroup"));

        sAreaTableStore.SetEntry(TEST_ZONE_ELWYNN, MakeAreaEntry(TEST_ZONE_ELWYNN, 0, "Elwynn Forest"));
        sAreaTableStore.SetEntry(TEST_ZONE_STORMWIND,
            MakeAreaEntry(TEST_ZONE_STORMWIND, AREA_FLAG_SLAVE_CAPITAL | AREA_FLAG_CAPITAL, "Stormwind City"));

        PlayerA = CreateChannelPlayer(9701, "ChanPlayerA", TEST_ZONE_STORMWIND);
        PlayerB = CreateChannelPlayer(9702, "ChanPlayerB", TEST_ZONE_ELWYNN);

        ChannelNotifyCapture::Events.clear();
        ChannelNotifyCapture::Tracking = true;
    }

    void TearDown() override
    {
        ChannelNotifyCapture::Tracking = false;
        ChannelNotifyCapture::Events.clear();

        if (PlayerA)
        {
            PlayerA->CleanupChannels();
            ObjectAccessor::RemoveObject<Player>(PlayerA);
            if (PlayerA->IsInWorld())
                PlayerA->RemoveFromWorld();
        }

        if (PlayerB)
        {
            PlayerB->CleanupChannels();
            ObjectAccessor::RemoveObject<Player>(PlayerB);
            if (PlayerB->IsInWorld())
                PlayerB->RemoveFromWorld();
        }

        sChatChannelsStore.SetEntry(TEST_CHANNEL_GENERAL, nullptr);
        sChatChannelsStore.SetEntry(TEST_CHANNEL_TRADE, nullptr);
        sChatChannelsStore.SetEntry(TEST_CHANNEL_LOCAL_DEFENSE, nullptr);
        sChatChannelsStore.SetEntry(TEST_CHANNEL_WORLD_DEFENSE, nullptr);
        sChatChannelsStore.SetEntry(TEST_CHANNEL_LFG, nullptr);
        sAreaTableStore.SetEntry(TEST_ZONE_ELWYNN, nullptr);
        sAreaTableStore.SetEntry(TEST_ZONE_STORMWIND, nullptr);

        IntegrationTestFixture::TearDown();
    }

    ChannelTestPlayer* CreateChannelPlayer(ObjectGuid::LowType guidLow, std::string const& name, uint32 zoneId)
    {
        auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new ChannelTestPlayer(session);
        player->ForceInitValues(guidLow);
        player->SetName(name);
        player->setTeamId(TEAM_ALLIANCE);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->SetZoneIdForTest(zoneId);
        player->AddToWorld();
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    ChannelTestPlayer* PlayerA = nullptr;
    ChannelTestPlayer* PlayerB = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST(BuiltInChannelPatternTest, MatchesPrefixSuffixExactAndLocales)
{
    EXPECT_TRUE(ChannelMgr::MatchesBuiltInChannelPattern("General - Elwynn Forest", "General - %s"));
    EXPECT_TRUE(ChannelMgr::MatchesBuiltInChannelPattern("general - westfall", "General - %s"));
    EXPECT_TRUE(ChannelMgr::MatchesBuiltInChannelPattern("GENERAL - ", "General - %s"));
    EXPECT_FALSE(ChannelMgr::MatchesBuiltInChannelPattern("General", "General - %s"));
    EXPECT_FALSE(ChannelMgr::MatchesBuiltInChannelPattern("General-Elwynn", "General - %s"));
    EXPECT_FALSE(ChannelMgr::MatchesBuiltInChannelPattern("MyGeneral - Foo", "General - %s"));
    EXPECT_FALSE(ChannelMgr::MatchesBuiltInChannelPattern("my-channel", "General - %s"));

    EXPECT_TRUE(ChannelMgr::MatchesBuiltInChannelPattern("LookingForGroup", "LookingForGroup"));
    EXPECT_TRUE(ChannelMgr::MatchesBuiltInChannelPattern("lookingforgroup", "LookingForGroup"));
    EXPECT_FALSE(ChannelMgr::MatchesBuiltInChannelPattern("LookingForGroup2", "LookingForGroup"));
    EXPECT_FALSE(ChannelMgr::MatchesBuiltInChannelPattern("world", "WorldDefense"));

    EXPECT_TRUE(ChannelMgr::MatchesBuiltInChannelPattern("Elwynn - General", "%s - General"));
    EXPECT_FALSE(ChannelMgr::MatchesBuiltInChannelPattern("General", "%s - General"));

    EXPECT_TRUE(ChannelMgr::MatchesBuiltInChannelPattern("[Elwynn] General", "[%s] General"));
    EXPECT_FALSE(ChannelMgr::MatchesBuiltInChannelPattern("[General", "[%s] General"));

    EXPECT_TRUE(ChannelMgr::MatchesBuiltInChannelPattern(
        "g\xC3\xA9n\xC3\xA9ral - for\xC3\xAAt d'elwynn", "G\xC3\xA9n\xC3\xA9ral - %s"));
    EXPECT_TRUE(ChannelMgr::MatchesBuiltInChannelPattern(
        "\xD0\xBE\xD0\xB1\xD1\x89\xD0\xB8\xD0\xB9: \xD0\xB7\xD0\xB0\xD0\xBF\xD0\xB0\xD0\xB4",
        "\xD0\x9E\xD0\xB1\xD1\x89\xD0\xB8\xD0\xB9: %s"));

    EXPECT_FALSE(ChannelMgr::MatchesBuiltInChannelPattern("", "General - %s"));
    EXPECT_FALSE(ChannelMgr::MatchesBuiltInChannelPattern("General - Test", ""));
    EXPECT_FALSE(ChannelMgr::MatchesBuiltInChannelPattern("anything", "%s"));
}

// cppcheck-suppress syntaxError
TEST_F(ChannelJoinChecksTest, IsBuiltInChannelNameChecksAllStoreLocales)
{
    EXPECT_TRUE(ChannelMgr::IsBuiltInChannelName("Trade - City"));
    EXPECT_TRUE(ChannelMgr::IsBuiltInChannelName("General - Westfall"));
    EXPECT_TRUE(ChannelMgr::IsBuiltInChannelName("G\xC3\xA9n\xC3\xA9ral - Marche de l'Ouest"));
    EXPECT_TRUE(ChannelMgr::IsBuiltInChannelName("commerce - capitale"));
    EXPECT_TRUE(ChannelMgr::IsBuiltInChannelName("LocalDefense - Elwynn Forest"));
    EXPECT_TRUE(ChannelMgr::IsBuiltInChannelName("WorldDefense"));
    EXPECT_TRUE(ChannelMgr::IsBuiltInChannelName("LookingForGroup"));

    EXPECT_FALSE(ChannelMgr::IsBuiltInChannelName("world"));
    EXPECT_FALSE(ChannelMgr::IsBuiltInChannelName("my-channel"));
    EXPECT_FALSE(ChannelMgr::IsBuiltInChannelName("lfg-raid"));
    EXPECT_FALSE(ChannelMgr::IsBuiltInChannelName("TradeChat"));
}

// cppcheck-suppress syntaxError
TEST_F(ChannelJoinChecksTest, GetJoinChannelRejectsMismatchedChannelId)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    Channel* trade = cMgr->GetJoinChannel("Trade - City", TEST_CHANNEL_TRADE);
    ASSERT_NE(trade, nullptr);
    EXPECT_EQ(trade->GetChannelId(), TEST_CHANNEL_TRADE);

    EXPECT_EQ(cMgr->GetJoinChannel("Trade - City", 0), nullptr);
    EXPECT_EQ(cMgr->GetJoinChannel("Trade - City", TEST_CHANNEL_GENERAL), nullptr);
    EXPECT_EQ(cMgr->GetJoinChannel("Trade - City", TEST_CHANNEL_TRADE), trade);

    Channel* custom = cMgr->GetJoinChannel("dtunitmismatch", 0);
    ASSERT_NE(custom, nullptr);
    EXPECT_EQ(cMgr->GetJoinChannel("dtunitmismatch", TEST_CHANNEL_GENERAL), nullptr);
    EXPECT_EQ(cMgr->GetJoinChannel("dtunitmismatch", 0), custom);
    cMgr->LeftChannel("dtunitmismatch");
}

// cppcheck-suppress syntaxError
TEST_F(ChannelJoinChecksTest, HandleJoinChannelIdZeroCannotJoinExistingBuiltIn)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    Channel* trade = cMgr->GetJoinChannel("Trade - City", TEST_CHANNEL_TRADE);
    ASSERT_NE(trade, nullptr);

    WorldPacket joinZero = MakeJoinChannelPacket(0, "Trade - City");
    PlayerB->GetSession()->HandleJoinChannel(joinZero);

    EXPECT_EQ(trade->GetNumPlayers(), 0u);
    ASSERT_EQ(ChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(ChannelNotifyCapture::Events[0].Type, CHAT_INVALID_NAME_NOTICE);
    EXPECT_EQ(ChannelNotifyCapture::Events[0].ChannelName, "Trade - City");
}

// cppcheck-suppress syntaxError
TEST_F(ChannelJoinChecksTest, HandleJoinChannelIdZeroCannotCreateBuiltInNamedChannel)
{
    PlayerB->setTeamId(TEAM_HORDE);
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_HORDE);
    ASSERT_NE(cMgr, nullptr);

    for (std::string const& reserved : {
        std::string("General - Westfall"),
        std::string("G\xC3\xA9n\xC3\xA9ral - Marche de l'Ouest"),
        std::string("LookingForGroup"),
        std::string("WorldDefense") })
    {
        ChannelNotifyCapture::Events.clear();
        WorldPacket joinZero = MakeJoinChannelPacket(0, reserved);
        PlayerB->GetSession()->HandleJoinChannel(joinZero);
        EXPECT_EQ(cMgr->GetChannel(reserved, PlayerB, false), nullptr) << reserved;
        ASSERT_EQ(ChannelNotifyCapture::Events.size(), 1u) << reserved;
        EXPECT_EQ(ChannelNotifyCapture::Events[0].Type, CHAT_INVALID_NAME_NOTICE) << reserved;
        EXPECT_EQ(ChannelNotifyCapture::Events[0].ChannelName, reserved);
    }
}

// cppcheck-suppress syntaxError
TEST_F(ChannelJoinChecksTest, HandleJoinChannelBuiltInUsesServerBuiltName)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    Channel* trade = cMgr->GetJoinChannel("Trade - City", TEST_CHANNEL_TRADE);
    ASSERT_NE(trade, nullptr);

    WorldPacket joinMismatch = MakeJoinChannelPacket(TEST_CHANNEL_GENERAL, "Trade - City");
    PlayerB->GetSession()->HandleJoinChannel(joinMismatch);

    EXPECT_EQ(trade->GetNumPlayers(), 0u);

    Channel* generalElwynn = cMgr->GetChannel("General - Elwynn Forest", PlayerB, false);
    ASSERT_NE(generalElwynn, nullptr);
    EXPECT_EQ(generalElwynn->GetChannelId(), TEST_CHANNEL_GENERAL);
    EXPECT_EQ(generalElwynn->GetNumPlayers(), 1u);

    WorldPacket joinTradeOutsideCity = MakeJoinChannelPacket(TEST_CHANNEL_TRADE, "Trade - City");
    PlayerB->GetSession()->HandleJoinChannel(joinTradeOutsideCity);
    EXPECT_EQ(trade->GetNumPlayers(), 0u);

    WorldPacket joinWorldDef = MakeJoinChannelPacket(TEST_CHANNEL_WORLD_DEFENSE, "Trade - City");
    PlayerB->GetSession()->HandleJoinChannel(joinWorldDef);
    Channel* worldDef = cMgr->GetChannel("WorldDefense", PlayerB, false);
    ASSERT_NE(worldDef, nullptr);
    EXPECT_EQ(worldDef->GetNumPlayers(), 1u);

    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_LFG_LOCATION_ALL)).WillByDefault(Return(true));
    WorldPacket joinLfg = MakeJoinChannelPacket(TEST_CHANNEL_LFG, "Trade - City");
    PlayerB->GetSession()->HandleJoinChannel(joinLfg);
    Channel* lfg = cMgr->GetChannel("LookingForGroup", PlayerB, false);
    ASSERT_NE(lfg, nullptr);
    EXPECT_EQ(lfg->GetNumPlayers(), 1u);

    WorldPacket joinCustomDash = MakeJoinChannelPacket(0, "my-guild-chat");
    PlayerB->GetSession()->HandleJoinChannel(joinCustomDash);
    Channel* customDash = cMgr->GetChannel("my-guild-chat", PlayerB, false);
    ASSERT_NE(customDash, nullptr);
    EXPECT_EQ(customDash->GetChannelId(), 0u);
    EXPECT_EQ(customDash->GetNumPlayers(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(ChannelJoinChecksTest, EmptyCustomChannelFreedOnLeave)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    WorldPacket joinA = MakeJoinChannelPacket(0, "dtunitfree1");
    PlayerA->GetSession()->HandleJoinChannel(joinA);
    ASSERT_NE(cMgr->GetChannel("dtunitfree1", PlayerA, false), nullptr);

    WorldPacket passPkt = MakeChannelPasswordPacket("dtunitfree1", "secret");
    PlayerA->GetSession()->HandleChannelPassword(passPkt);
    EXPECT_EQ(cMgr->GetChannel("dtunitfree1", PlayerA, false)->GetPassword(), "secret");

    WorldPacket leaveA = MakeLeaveChannelPacket(0, "dtunitfree1");
    PlayerA->GetSession()->HandleLeaveChannel(leaveA);
    EXPECT_EQ(cMgr->GetChannel("dtunitfree1", PlayerA, false), nullptr);

    ChannelNotifyCapture::Events.clear();
    WorldPacket joinB = MakeJoinChannelPacket(0, "dtunitfree1");
    PlayerB->GetSession()->HandleJoinChannel(joinB);

    Channel* recreated = cMgr->GetChannel("dtunitfree1", PlayerB, false);
    ASSERT_NE(recreated, nullptr);
    EXPECT_TRUE(recreated->GetPassword().empty());
    EXPECT_EQ(recreated->GetNumPlayers(), 1u);

    ASSERT_FALSE(ChannelNotifyCapture::Events.empty());
    EXPECT_EQ(ChannelNotifyCapture::Events.front().Type, CHAT_YOU_JOINED_NOTICE);
}

// cppcheck-suppress syntaxError
TEST_F(ChannelJoinChecksTest, EmptyCustomChannelFreedOnCleanupChannels)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    WorldPacket joinA = MakeJoinChannelPacket(0, "dtunitfree2");
    PlayerA->GetSession()->HandleJoinChannel(joinA);
    ASSERT_NE(cMgr->GetChannel("dtunitfree2", PlayerA, false), nullptr);

    PlayerA->CleanupChannels();
    EXPECT_EQ(cMgr->GetChannel("dtunitfree2", PlayerA, false), nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ChannelJoinChecksTest, CustomChannelKeptWhileMembersRemain)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    WorldPacket joinA = MakeJoinChannelPacket(0, "dtunitkeep");
    PlayerA->GetSession()->HandleJoinChannel(joinA);
    WorldPacket joinB = MakeJoinChannelPacket(0, "dtunitkeep");
    PlayerB->GetSession()->HandleJoinChannel(joinB);

    WorldPacket passPkt = MakeChannelPasswordPacket("dtunitkeep", "keeppass");
    PlayerA->GetSession()->HandleChannelPassword(passPkt);

    WorldPacket leaveA = MakeLeaveChannelPacket(0, "dtunitkeep");
    PlayerA->GetSession()->HandleLeaveChannel(leaveA);

    Channel* stillThere = cMgr->GetChannel("dtunitkeep", PlayerB, false);
    ASSERT_NE(stillThere, nullptr);
    EXPECT_EQ(stillThere->GetNumPlayers(), 1u);
    EXPECT_EQ(stillThere->GetPassword(), "keeppass");

    WorldPacket leaveB = MakeLeaveChannelPacket(0, "dtunitkeep");
    PlayerB->GetSession()->HandleLeaveChannel(leaveB);
    EXPECT_EQ(cMgr->GetChannel("dtunitkeep", PlayerB, false), nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ChannelJoinChecksTest, BuiltInChannelNotFreedWhenEmpty)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    WorldPacket joinGeneral = MakeJoinChannelPacket(TEST_CHANNEL_GENERAL, "General - Elwynn Forest");
    PlayerB->GetSession()->HandleJoinChannel(joinGeneral);
    ASSERT_NE(cMgr->GetChannel("General - Elwynn Forest", PlayerB, false), nullptr);

    WorldPacket leaveGeneral = MakeLeaveChannelPacket(TEST_CHANNEL_GENERAL, "General - Elwynn Forest");
    PlayerB->GetSession()->HandleLeaveChannel(leaveGeneral);

    Channel* general = cMgr->GetChannel("General - Elwynn Forest", PlayerB, false);
    ASSERT_NE(general, nullptr);
    EXPECT_EQ(general->GetNumPlayers(), 0u);
    EXPECT_TRUE(general->IsConstant());
}
