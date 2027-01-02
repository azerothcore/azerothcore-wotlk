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
#include "CharacterCache.h"
#include "DBCStores.h"
#include "Language.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstring>
#include <gtest/gtest.h>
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
constexpr uint32 TEST_ZONE_WESTFALL = 40;
constexpr uint32 TEST_ZONE_STORMWIND = 1519;

class BuiltInChannelTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void SetZoneIdForTest(uint32 zoneId)
    {
        _zoneId = zoneId;
        _updatePositionData = false;
    }
};

struct BuiltInChannelNotifyEvent
{
    WorldSession* Session = nullptr;
    uint8 Type = 0;
    std::string ChannelName;
    uint32 ChatChannelId = 0;
    uint8 Suspended = 0;
    std::string Extra;
};

class BuiltInChannelNotifyCapture : public ServerScript
{
public:
    BuiltInChannelNotifyCapture() : ServerScript("BuiltInChannelNotifyCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Tracking || packet.GetOpcode() != SMSG_CHANNEL_NOTIFY)
            return;

        ByteBuffer copy(packet);
        uint8 type = 0;
        std::string name;
        copy >> type >> name;

        BuiltInChannelNotifyEvent ev;
        ev.Session = session;
        ev.Type = type;
        ev.ChannelName = std::move(name);

        if (type == CHAT_YOU_JOINED_NOTICE && copy.rpos() + 9 <= copy.size())
        {
            uint8 flags = 0;
            uint32 unk = 0;
            copy >> flags >> ev.ChatChannelId >> unk;
        }
        else if (type == CHAT_YOU_LEFT_NOTICE && copy.rpos() + 5 <= copy.size())
            copy >> ev.ChatChannelId >> ev.Suspended;
        else if (type == CHAT_CHANNEL_OWNER_NOTICE && copy.rpos() < copy.size())
            copy >> ev.Extra;

        Events.push_back(std::move(ev));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new BuiltInChannelNotifyCapture();
    }

    inline static BuiltInChannelNotifyCapture* Instance = nullptr;
    inline static bool Tracking = false;
    inline static std::vector<BuiltInChannelNotifyEvent> Events;
};

WorldPacket MakeJoinPacket(uint32 channelId, uint8 silent, std::string const& name, std::string const& password = "")
{
    WorldPacket pkt(CMSG_JOIN_CHANNEL, 4 + 1 + 1 + name.size() + 1 + password.size() + 1);
    pkt << channelId;
    pkt << silent;
    pkt << uint8(0);
    pkt << name;
    pkt << password;
    return pkt;
}

WorldPacket MakeLeavePacket(uint32 channelId, std::string const& name)
{
    WorldPacket pkt(CMSG_LEAVE_CHANNEL, 4 + name.size() + 1);
    pkt << channelId;
    pkt << name;
    return pkt;
}

ChatChannelsEntry* MakeBuiltInChatChannelEntry(uint32 id, uint32 flags, char const* patternEn)
{
    auto* entry = new ChatChannelsEntry();
    std::memset(entry, 0, sizeof(ChatChannelsEntry));
    entry->ChannelID = id;
    entry->flags = flags;
    entry->pattern[LOCALE_enUS] = patternEn;
    return entry;
}

AreaTableEntry* MakeBuiltInAreaEntry(uint32 id, uint32 flags, char const* nameEn)
{
    auto* entry = new AreaTableEntry();
    std::memset(entry, 0, sizeof(AreaTableEntry));
    entry->ID = id;
    entry->flags = flags;
    entry->area_name[LOCALE_enUS] = nameEn;
    return entry;
}

class BuiltInChannelTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        BuiltInChannelNotifyCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        sChatChannelsStore.SetEntry(TEST_CHANNEL_GENERAL,
            MakeBuiltInChatChannelEntry(TEST_CHANNEL_GENERAL,
                CHANNEL_DBC_FLAG_INITIAL | CHANNEL_DBC_FLAG_ZONE_DEP | CHANNEL_DBC_FLAG_UNK1,
                "General - %s"));
        sChatChannelsStore.SetEntry(TEST_CHANNEL_TRADE,
            MakeBuiltInChatChannelEntry(TEST_CHANNEL_TRADE,
                CHANNEL_DBC_FLAG_INITIAL | CHANNEL_DBC_FLAG_ZONE_DEP | CHANNEL_DBC_FLAG_TRADE |
                CHANNEL_DBC_FLAG_CITY_ONLY | CHANNEL_DBC_FLAG_CITY_ONLY2,
                "Trade - %s"));
        sChatChannelsStore.SetEntry(TEST_CHANNEL_LOCAL_DEFENSE,
            MakeBuiltInChatChannelEntry(TEST_CHANNEL_LOCAL_DEFENSE,
                CHANNEL_DBC_FLAG_INITIAL | CHANNEL_DBC_FLAG_ZONE_DEP | CHANNEL_DBC_FLAG_DEFENSE,
                "LocalDefense - %s"));
        sChatChannelsStore.SetEntry(TEST_CHANNEL_WORLD_DEFENSE,
            MakeBuiltInChatChannelEntry(TEST_CHANNEL_WORLD_DEFENSE,
                CHANNEL_DBC_FLAG_GLOBAL | CHANNEL_DBC_FLAG_DEFENSE,
                "WorldDefense"));
        sChatChannelsStore.SetEntry(TEST_CHANNEL_LFG,
            MakeBuiltInChatChannelEntry(TEST_CHANNEL_LFG,
                CHANNEL_DBC_FLAG_INITIAL | CHANNEL_DBC_FLAG_TRADE | CHANNEL_DBC_FLAG_CITY_ONLY |
                CHANNEL_DBC_FLAG_CITY_ONLY2 | CHANNEL_DBC_FLAG_LFG,
                "LookingForGroup"));

        sAreaTableStore.SetEntry(TEST_ZONE_ELWYNN, MakeBuiltInAreaEntry(TEST_ZONE_ELWYNN, 0, "Elwynn Forest"));
        sAreaTableStore.SetEntry(TEST_ZONE_WESTFALL, MakeBuiltInAreaEntry(TEST_ZONE_WESTFALL, 0, "Westfall"));
        sAreaTableStore.SetEntry(TEST_ZONE_STORMWIND,
            MakeBuiltInAreaEntry(TEST_ZONE_STORMWIND, AREA_FLAG_SLAVE_CAPITAL | AREA_FLAG_CAPITAL, "Stormwind City"));

        PlayerA = CreateTestChannelPlayer(9801, "BuiltInPlrA", TEST_ZONE_ELWYNN, LOCALE_enUS);
        PlayerFr = CreateTestChannelPlayer(9802, "BuiltInPlrFr", TEST_ZONE_ELWYNN, LOCALE_frFR);

        BuiltInChannelNotifyCapture::Events.clear();
        BuiltInChannelNotifyCapture::Tracking = true;
    }

    void TearDown() override
    {
        BuiltInChannelNotifyCapture::Tracking = false;
        BuiltInChannelNotifyCapture::Events.clear();

        if (PlayerA)
        {
            sCharacterCache->DeleteCharacterCacheEntry(PlayerA->GetGUID(), PlayerA->GetName());
            PlayerA->CleanupChannels();
            ObjectAccessor::RemoveObject<Player>(PlayerA);
            if (PlayerA->IsInWorld())
                PlayerA->RemoveFromWorld();
        }

        if (PlayerFr)
        {
            PlayerFr->CleanupChannels();
            ObjectAccessor::RemoveObject<Player>(PlayerFr);
            if (PlayerFr->IsInWorld())
                PlayerFr->RemoveFromWorld();
        }

        sObjectMgr->RemoveAcoreStringForTest(LANG_CHANNEL_OWNER_NOBODY);
        sObjectMgr->RemoveAcoreStringForTest(LANG_CHANNEL_OWNER_NOT_FOUND);
        sChatChannelsStore.SetEntry(TEST_CHANNEL_GENERAL, nullptr);
        sChatChannelsStore.SetEntry(TEST_CHANNEL_TRADE, nullptr);
        sChatChannelsStore.SetEntry(TEST_CHANNEL_LOCAL_DEFENSE, nullptr);
        sChatChannelsStore.SetEntry(TEST_CHANNEL_WORLD_DEFENSE, nullptr);
        sChatChannelsStore.SetEntry(TEST_CHANNEL_LFG, nullptr);
        sAreaTableStore.SetEntry(TEST_ZONE_ELWYNN, nullptr);
        sAreaTableStore.SetEntry(TEST_ZONE_WESTFALL, nullptr);
        sAreaTableStore.SetEntry(TEST_ZONE_STORMWIND, nullptr);

        IntegrationTestFixture::TearDown();
    }

    BuiltInChannelTestPlayer* CreateTestChannelPlayer(ObjectGuid::LowType guidLow, std::string const& name,
        uint32 zoneId, LocaleConstant locale)
    {
        auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, locale, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new BuiltInChannelTestPlayer(session);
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

    BuiltInChannelTestPlayer* PlayerA = nullptr;
    BuiltInChannelTestPlayer* PlayerFr = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(BuiltInChannelTest, LeaveGeneralThenZoneChangeDoesNotRejoin)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    WorldPacket joinElwynn = MakeJoinPacket(TEST_CHANNEL_GENERAL, 1, "General - Elwynn Forest");
    PlayerA->GetSession()->HandleJoinChannel(joinElwynn);

    Channel* generalElwynn = cMgr->GetChannel("General - Elwynn Forest", PlayerA, false);
    ASSERT_NE(generalElwynn, nullptr);
    EXPECT_EQ(generalElwynn->GetNumPlayers(), 1u);

    BuiltInChannelNotifyCapture::Events.clear();
    WorldPacket leaveElwynn = MakeLeavePacket(TEST_CHANNEL_GENERAL, "General - Elwynn Forest");
    PlayerA->GetSession()->HandleLeaveChannel(leaveElwynn);

    EXPECT_EQ(generalElwynn->GetNumPlayers(), 0u);
    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_YOU_LEFT_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Suspended, 0u);

    BuiltInChannelNotifyCapture::Events.clear();
    PlayerA->SetZoneIdForTest(TEST_ZONE_WESTFALL);
    PlayerA->UpdateLocalChannels(TEST_ZONE_WESTFALL);

    Channel* generalWestfall = cMgr->GetChannel("General - Westfall", PlayerA, false);
    EXPECT_EQ(generalWestfall ? generalWestfall->GetNumPlayers() : 0u, 0u);

    EXPECT_TRUE(BuiltInChannelNotifyCapture::Events.empty());

    // Rejoining General manually in the new zone succeeds and replies YOU_JOINED
    WorldPacket rejoinWestfall = MakeJoinPacket(TEST_CHANNEL_GENERAL, 0, "General - Westfall");
    PlayerA->GetSession()->HandleJoinChannel(rejoinWestfall);

    generalWestfall = cMgr->GetChannel("General - Westfall", PlayerA, false);
    ASSERT_NE(generalWestfall, nullptr);
    EXPECT_EQ(generalWestfall->GetNumPlayers(), 1u);
    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_YOU_JOINED_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, "General - Westfall");
}

// cppcheck-suppress syntaxError
TEST_F(BuiltInChannelTest, NeverJoinedBuiltInChannelsNotJoinedOnZoneChange)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    WorldPacket joinElwynn = MakeJoinPacket(TEST_CHANNEL_GENERAL, 1, "General - Elwynn Forest");
    PlayerA->GetSession()->HandleJoinChannel(joinElwynn);
    BuiltInChannelNotifyCapture::Events.clear();

    PlayerA->SetZoneIdForTest(TEST_ZONE_WESTFALL);
    PlayerA->UpdateLocalChannels(TEST_ZONE_WESTFALL);

    Channel* generalWestfall = cMgr->GetChannel("General - Westfall", PlayerA, false);
    ASSERT_NE(generalWestfall, nullptr);
    EXPECT_EQ(generalWestfall->GetNumPlayers(), 1u);

    Channel* localDef = cMgr->GetChannel("LocalDefense - Westfall", PlayerA, false);
    EXPECT_EQ(localDef ? localDef->GetNumPlayers() : 0u, 0u);

    Channel* worldDef = cMgr->GetChannel("WorldDefense", PlayerA, false);
    EXPECT_EQ(worldDef ? worldDef->GetNumPlayers() : 0u, 0u);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_YOU_JOINED_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, "General - Westfall");
}

// cppcheck-suppress syntaxError
TEST_F(BuiltInChannelTest, TradeAutoJoinSuspendsOnCityExitAndStopsAfterExplicitLeave)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    // Login auto-join outside city (silent = 1): no error sent, Trade remembered for city entry
    WorldPacket autoTrade = MakeJoinPacket(TEST_CHANNEL_TRADE, 1, "Trade - Elwynn Forest");
    PlayerA->GetSession()->HandleJoinChannel(autoTrade);
    EXPECT_TRUE(BuiltInChannelNotifyCapture::Events.empty());

    // Enter Stormwind: joins Trade
    PlayerA->SetZoneIdForTest(TEST_ZONE_STORMWIND);
    PlayerA->UpdateLocalChannels(TEST_ZONE_STORMWIND);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_YOU_JOINED_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChatChannelId, TEST_CHANNEL_TRADE);
    std::string const tradeName = BuiltInChannelNotifyCapture::Events[0].ChannelName;

    Channel* trade = cMgr->GetChannel(tradeName, PlayerA, false);
    ASSERT_NE(trade, nullptr);
    EXPECT_EQ(trade->GetNumPlayers(), 1u);

    // Leave Stormwind: suspended (susp = 1)
    BuiltInChannelNotifyCapture::Events.clear();
    PlayerA->SetZoneIdForTest(TEST_ZONE_ELWYNN);
    PlayerA->UpdateLocalChannels(TEST_ZONE_ELWYNN);

    EXPECT_EQ(trade->GetNumPlayers(), 0u);
    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_YOU_LEFT_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChatChannelId, TEST_CHANNEL_TRADE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Suspended, 1u);

    // Re-enter Stormwind: resumes Trade
    BuiltInChannelNotifyCapture::Events.clear();
    PlayerA->SetZoneIdForTest(TEST_ZONE_STORMWIND);
    PlayerA->UpdateLocalChannels(TEST_ZONE_STORMWIND);

    EXPECT_EQ(trade->GetNumPlayers(), 1u);
    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_YOU_JOINED_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChatChannelId, TEST_CHANNEL_TRADE);

    // Explicitly leave Trade: susp = 0
    BuiltInChannelNotifyCapture::Events.clear();
    WorldPacket leaveTrade = MakeLeavePacket(TEST_CHANNEL_TRADE, tradeName);
    PlayerA->GetSession()->HandleLeaveChannel(leaveTrade);

    EXPECT_EQ(trade->GetNumPlayers(), 0u);
    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_YOU_LEFT_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Suspended, 0u);

    // Leaving and re-entering Stormwind must NOT rejoin Trade
    BuiltInChannelNotifyCapture::Events.clear();
    PlayerA->SetZoneIdForTest(TEST_ZONE_ELWYNN);
    PlayerA->UpdateLocalChannels(TEST_ZONE_ELWYNN);
    PlayerA->SetZoneIdForTest(TEST_ZONE_STORMWIND);
    PlayerA->UpdateLocalChannels(TEST_ZONE_STORMWIND);

    EXPECT_EQ(trade->GetNumPlayers(), 0u);
    EXPECT_TRUE(BuiltInChannelNotifyCapture::Events.empty());
}

// cppcheck-suppress syntaxError
TEST_F(BuiltInChannelTest, AlreadyJoinedBuiltInRepliesYouJoinedAndGlobalNotResentOnZoneChange)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    WorldPacket joinGeneral = MakeJoinPacket(TEST_CHANNEL_GENERAL, 1, "General - Elwynn Forest");
    PlayerA->GetSession()->HandleJoinChannel(joinGeneral);
    WorldPacket joinWorldDef = MakeJoinPacket(TEST_CHANNEL_WORLD_DEFENSE, 0, "WorldDefense");
    PlayerA->GetSession()->HandleJoinChannel(joinWorldDef);

    // Re-sending CMSG_JOIN_CHANNEL for an already-joined built-in channel answers YOU_JOINED
    BuiltInChannelNotifyCapture::Events.clear();
    WorldPacket joinGeneralAgain = MakeJoinPacket(TEST_CHANNEL_GENERAL, 0, "General - Elwynn Forest");
    PlayerA->GetSession()->HandleJoinChannel(joinGeneralAgain);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_YOU_JOINED_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, "General - Elwynn Forest");

    // Zone change moves General but does not re-send YOU_JOINED for already-joined WorldDefense
    BuiltInChannelNotifyCapture::Events.clear();
    PlayerA->SetZoneIdForTest(TEST_ZONE_WESTFALL);
    PlayerA->UpdateLocalChannels(TEST_ZONE_WESTFALL);

    Channel* worldDef = cMgr->GetChannel("WorldDefense", PlayerA, false);
    ASSERT_NE(worldDef, nullptr);
    EXPECT_EQ(worldDef->GetNumPlayers(), 1u);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_YOU_JOINED_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, "General - Westfall");
}

// cppcheck-suppress syntaxError
TEST_F(BuiltInChannelTest, RestrictedLfgDoesNotSpamOnCityEntry)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_RESTRICTED_LFG_CHANNEL)).WillByDefault(Return(true));
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_LFG_LOCATION_ALL)).WillByDefault(Return(false));

    // Silent auto-join for LFG outside a city while not using LFG must not subscribe or spam NOT_IN_LFG in cities
    WorldPacket autoLfg = MakeJoinPacket(TEST_CHANNEL_LFG, 1, "LookingForGroup");
    PlayerA->GetSession()->HandleJoinChannel(autoLfg);
    EXPECT_TRUE(BuiltInChannelNotifyCapture::Events.empty());

    PlayerA->SetZoneIdForTest(TEST_ZONE_STORMWIND);
    PlayerA->UpdateLocalChannels(TEST_ZONE_STORMWIND);
    EXPECT_TRUE(BuiltInChannelNotifyCapture::Events.empty());

    // Even if LFG was subscribed and suspended outside a city, UpdateLFGChannel clears it without spamming later
    PlayerA->SetBuiltInChannelJoined(TEST_CHANNEL_LFG, true);
    PlayerA->SetZoneIdForTest(TEST_ZONE_ELWYNN);
    PlayerA->UpdateLFGChannel();
    EXPECT_FALSE(PlayerA->HasBuiltInChannelJoined(TEST_CHANNEL_LFG));

    PlayerA->SetZoneIdForTest(TEST_ZONE_STORMWIND);
    PlayerA->UpdateLocalChannels(TEST_ZONE_STORMWIND);
    EXPECT_TRUE(BuiltInChannelNotifyCapture::Events.empty());
}

// cppcheck-suppress syntaxError
TEST_F(BuiltInChannelTest, JoinChannelAccepts110And127ByteNames)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    std::string const name110(110, 'a');
    std::string const name127(127, 'b');

    WorldPacket join110 = MakeJoinPacket(0, 0, name110);
    PlayerA->GetSession()->HandleJoinChannel(join110);

    Channel* ch110 = cMgr->GetChannel(name110, PlayerA, false);
    ASSERT_NE(ch110, nullptr);
    EXPECT_EQ(ch110->GetNumPlayers(), 1u);
    ASSERT_FALSE(BuiltInChannelNotifyCapture::Events.empty());
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_YOU_JOINED_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, name110);

    BuiltInChannelNotifyCapture::Events.clear();
    WorldPacket join127 = MakeJoinPacket(0, 0, name127);
    PlayerA->GetSession()->HandleJoinChannel(join127);

    Channel* ch127 = cMgr->GetChannel(name127, PlayerA, false);
    ASSERT_NE(ch127, nullptr);
    EXPECT_EQ(ch127->GetNumPlayers(), 1u);
    ASSERT_FALSE(BuiltInChannelNotifyCapture::Events.empty());
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_YOU_JOINED_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, name127);
}

// cppcheck-suppress syntaxError
TEST_F(BuiltInChannelTest, JoinChannelRefusalsSendInvalidNameOrNotInArea)
{
    std::string const name128(128, 'c');
    WorldPacket join128 = MakeJoinPacket(0, 0, name128);
    PlayerA->GetSession()->HandleJoinChannel(join128);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_INVALID_NAME_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, name128.substr(0, 127));

    // 64 x 2-byte UTF-8 chars (128 bytes) truncates cleanly to 63 complete chars (126 bytes)
    BuiltInChannelNotifyCapture::Events.clear();
    std::string utf8Name128;
    for (int i = 0; i < 64; ++i)
        utf8Name128 += "\xD0\xB6";

    WorldPacket joinUtf8 = MakeJoinPacket(0, 0, utf8Name128);
    PlayerA->GetSession()->HandleJoinChannel(joinUtf8);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_INVALID_NAME_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, utf8Name128.substr(0, 126));

    BuiltInChannelNotifyCapture::Events.clear();
    WorldPacket joinDigit = MakeJoinPacket(0, 0, "1badchan");
    PlayerA->GetSession()->HandleJoinChannel(joinDigit);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_INVALID_NAME_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, "1badchan");

    BuiltInChannelNotifyCapture::Events.clear();
    WorldPacket joinEmpty = MakeJoinPacket(0, 0, "");
    PlayerA->GetSession()->HandleJoinChannel(joinEmpty);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_INVALID_NAME_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, "");

    BuiltInChannelNotifyCapture::Events.clear();
    WorldPacket joinLink = MakeJoinPacket(0, 0, "|Hitem:6948:0:0:0:0:0:0:0:0|h[Hearthstone]|h");
    PlayerA->GetSession()->HandleJoinChannel(joinLink);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_INVALID_NAME_NOTICE);

    BuiltInChannelNotifyCapture::Events.clear();
    WorldPacket joinUnknownId = MakeJoinPacket(999, 0, "UnknownBuiltIn");
    PlayerA->GetSession()->HandleJoinChannel(joinUnknownId);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_INVALID_NAME_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, "UnknownBuiltIn");

    // Manual /join Trade outside city sends CHAT_NOT_IN_AREA_NOTICE and does not subscribe Trade
    BuiltInChannelNotifyCapture::Events.clear();
    WorldPacket manualTrade = MakeJoinPacket(TEST_CHANNEL_TRADE, 0, "Trade - Elwynn Forest");
    PlayerA->GetSession()->HandleJoinChannel(manualTrade);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_NOT_IN_AREA_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, "Trade - Elwynn Forest");

    BuiltInChannelNotifyCapture::Events.clear();
    PlayerA->SetZoneIdForTest(TEST_ZONE_STORMWIND);
    PlayerA->UpdateLocalChannels(TEST_ZONE_STORMWIND);
    EXPECT_TRUE(BuiltInChannelNotifyCapture::Events.empty());
}

// cppcheck-suppress syntaxError
TEST_F(BuiltInChannelTest, SendWhoOwnerUsesLocalizedAcoreStrings)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    sObjectMgr->AddAcoreStringForTest(LANG_CHANNEL_OWNER_NOBODY, LOCALE_enUS, "Nobody");
    sObjectMgr->AddAcoreStringForTest(LANG_CHANNEL_OWNER_NOBODY, LOCALE_frFR, "Personne");
    sObjectMgr->AddAcoreStringForTest(LANG_CHANNEL_OWNER_NOT_FOUND, LOCALE_enUS, "Unknown");
    sObjectMgr->AddAcoreStringForTest(LANG_CHANNEL_OWNER_NOT_FOUND, LOCALE_frFR, "Inconnu");

    // Constant built-in channel (no owner): uses LANG_CHANNEL_OWNER_NOBODY in requester's locale
    WorldPacket joinGeneralEn = MakeJoinPacket(TEST_CHANNEL_GENERAL, 1, "General - Elwynn Forest");
    PlayerA->GetSession()->HandleJoinChannel(joinGeneralEn);
    WorldPacket joinGeneralFr = MakeJoinPacket(TEST_CHANNEL_GENERAL, 1, "General - Elwynn Forest");
    PlayerFr->GetSession()->HandleJoinChannel(joinGeneralFr);

    Channel* general = cMgr->GetChannel("General - Elwynn Forest", PlayerA, false);
    ASSERT_NE(general, nullptr);

    BuiltInChannelNotifyCapture::Events.clear();
    general->SendWhoOwner(PlayerA->GetGUID());
    general->SendWhoOwner(PlayerFr->GetGUID());

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 2u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_CHANNEL_OWNER_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Extra, "Nobody");
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[1].Type, CHAT_CHANNEL_OWNER_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[1].Extra, "Personne");

    // Custom channel whose owner GUID is missing from CharacterCache: uses LANG_CHANNEL_OWNER_NOT_FOUND
    WorldPacket joinCustomEn = MakeJoinPacket(0, 0, "dtownerlocale");
    PlayerA->GetSession()->HandleJoinChannel(joinCustomEn);
    WorldPacket joinCustomFr = MakeJoinPacket(0, 0, "dtownerlocale");
    PlayerFr->GetSession()->HandleJoinChannel(joinCustomFr);

    Channel* custom = cMgr->GetChannel("dtownerlocale", PlayerA, false);
    ASSERT_NE(custom, nullptr);

    BuiltInChannelNotifyCapture::Events.clear();
    custom->SendWhoOwner(PlayerA->GetGUID());
    custom->SendWhoOwner(PlayerFr->GetGUID());

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 2u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_CHANNEL_OWNER_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Extra, "Unknown");
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[1].Type, CHAT_CHANNEL_OWNER_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[1].Extra, "Inconnu");

    // Custom channel whose owner GUID is present in CharacterCache: sends owner's name
    sCharacterCache->AddCharacterCacheEntry(PlayerA->GetGUID(), 1, PlayerA->GetName(), 0, RACE_HUMAN, CLASS_PRIEST, 1);

    BuiltInChannelNotifyCapture::Events.clear();
    custom->SendWhoOwner(PlayerFr->GetGUID());

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_CHANNEL_OWNER_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Extra, PlayerA->GetName());
}

// cppcheck-suppress syntaxError
TEST_F(BuiltInChannelTest, LeaveUnjoinedBuiltInOutsideCitySendsNoNotMember)
{
    WorldPacket autoTrade = MakeJoinPacket(TEST_CHANNEL_TRADE, 1, "Trade - Elwynn Forest");
    PlayerA->GetSession()->HandleJoinChannel(autoTrade);
    EXPECT_TRUE(PlayerA->HasBuiltInChannelJoined(TEST_CHANNEL_TRADE));

    BuiltInChannelNotifyCapture::Events.clear();
    WorldPacket leaveTrade = MakeLeavePacket(TEST_CHANNEL_TRADE, "Trade - Elwynn Forest");
    PlayerA->GetSession()->HandleLeaveChannel(leaveTrade);

    EXPECT_FALSE(PlayerA->HasBuiltInChannelJoined(TEST_CHANNEL_TRADE));
    EXPECT_TRUE(BuiltInChannelNotifyCapture::Events.empty());

    PlayerA->SetZoneIdForTest(TEST_ZONE_STORMWIND);
    PlayerA->UpdateLocalChannels(TEST_ZONE_STORMWIND);
    EXPECT_TRUE(BuiltInChannelNotifyCapture::Events.empty());
}

// cppcheck-suppress syntaxError
TEST_F(BuiltInChannelTest, LeaveSuspendedBuiltInOutsideCitySendsNoNotMember)
{
    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);

    WorldPacket autoTrade = MakeJoinPacket(TEST_CHANNEL_TRADE, 1, "Trade - Elwynn Forest");
    PlayerA->GetSession()->HandleJoinChannel(autoTrade);

    PlayerA->SetZoneIdForTest(TEST_ZONE_STORMWIND);
    PlayerA->UpdateLocalChannels(TEST_ZONE_STORMWIND);
    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    std::string const tradeName = BuiltInChannelNotifyCapture::Events[0].ChannelName;

    // Leaving Stormwind suspends Trade while keeping the channel in ChannelMgr
    BuiltInChannelNotifyCapture::Events.clear();
    PlayerA->SetZoneIdForTest(TEST_ZONE_ELWYNN);
    PlayerA->UpdateLocalChannels(TEST_ZONE_ELWYNN);

    Channel* trade = cMgr->GetChannel(tradeName, PlayerA, false);
    ASSERT_NE(trade, nullptr);
    EXPECT_EQ(trade->GetNumPlayers(), 0u);

    BuiltInChannelNotifyCapture::Events.clear();
    WorldPacket leaveTrade = MakeLeavePacket(TEST_CHANNEL_TRADE, tradeName);
    PlayerA->GetSession()->HandleLeaveChannel(leaveTrade);

    EXPECT_FALSE(PlayerA->HasBuiltInChannelJoined(TEST_CHANNEL_TRADE));
    EXPECT_TRUE(BuiltInChannelNotifyCapture::Events.empty());

    PlayerA->SetZoneIdForTest(TEST_ZONE_STORMWIND);
    PlayerA->UpdateLocalChannels(TEST_ZONE_STORMWIND);
    EXPECT_EQ(trade->GetNumPlayers(), 0u);
    EXPECT_TRUE(BuiltInChannelNotifyCapture::Events.empty());

    // Leaving a custom channel the player is not on still replies CHAT_NOT_MEMBER_NOTICE
    WorldPacket leaveCustom = MakeLeavePacket(0, "dtnotjoinedcustom");
    PlayerA->GetSession()->HandleLeaveChannel(leaveCustom);

    ASSERT_EQ(BuiltInChannelNotifyCapture::Events.size(), 1u);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].Type, CHAT_NOT_MEMBER_NOTICE);
    EXPECT_EQ(BuiltInChannelNotifyCapture::Events[0].ChannelName, "dtnotjoinedcustom");
}
