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
#include "GameTime.h"
#include "Object.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "Position.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestPlayer.h"
#include <cstdlib>
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace
{
Position const StartPos(10.0f, 20.0f, 30.0f, 1.0f);

class EmotePacketCapture : public ServerScript
{
public:
    EmotePacketCapture()
        : ServerScript("EmotePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != _session || packet.GetOpcode() != SMSG_EMOTE)
            return;

        WorldPacket copy = packet;
        uint32 emoteId = 0;
        copy >> emoteId;
        _emotes.push_back(emoteId);
    }

    static void Start(WorldSession* session)
    {
        if (!_instance)
            _instance = new EmotePacketCapture();

        _session = session;
        _emotes.clear();
    }

    static void Stop()
    {
        _session = nullptr;
        _emotes.clear();
    }

    static void Clear() { _emotes.clear(); }

    static std::vector<uint32> const& GetEmotes() { return _emotes; }

private:
    inline static EmotePacketCapture* _instance = nullptr;
    inline static WorldSession* _session = nullptr;
    inline static std::vector<uint32> _emotes;
};

// Needs EmotesText.dbc from the client data (AC_DATA_DIR, set in CI)
class TextEmoteStandCowerTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ScriptRegistry<MovementHandlerScript>::InitEnabledHooksIfNeeded(MOVEMENTHOOK_END);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            GTEST_SKIP() << "AC_DATA_DIR is not set";

        std::string const dbcDir = std::string(dataDir) + "/dbc/";
        if (!_emotesText.Load((dbcDir + "EmotesText.dbc").c_str()))
            GTEST_SKIP() << "no client data in " << dbcDir;

        for (uint32 id : { uint32(TEXT_EMOTE_STAND), uint32(TEXT_EMOTE_DANCE), uint32(TEXT_EMOTE_COWER) })
        {
            EmotesTextEntry const* entry = _emotesText.AssertEntry(id);
            sEmotesTextStore.SetEntry(id, new EmotesTextEntry(*entry));
            _loadedTextEmoteIds.push_back(id);
        }

        GameTime::UpdateGameTimers();
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_MESSAGE_COUNT)).WillByDefault(Return(10));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_MESSAGE_DELAY)).WillByDefault(Return(1));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_MUTE_TIME)).WillByDefault(Return(10));
        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_LISTEN_RANGE_TEXTEMOTE)).WillByDefault(Return(25.0f));

        _player = CreateTestPlayer(1, "EmoteTester");
        _player->Relocate(StartPos);
        EmotePacketCapture::Start(_player->GetSession());
    }

    void TearDown() override
    {
        EmotePacketCapture::Stop();

        for (uint32 id : _loadedTextEmoteIds)
            sEmotesTextStore.SetEntry(id, nullptr);
        _loadedTextEmoteIds.clear();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* GetPlayer() { return _player; }

    void SendTextEmote(uint32 textEmote)
    {
        WorldPacket pkt(CMSG_TEXT_EMOTE, 16);
        pkt << textEmote;
        pkt << uint32(0);
        pkt << ObjectGuid::Empty;
        _player->GetSession()->HandleTextEmoteOpcode(pkt);
    }

    bool ProcessMoveForward()
    {
        MovementInfo mi;
        mi.guid = _player->GetGUID();
        mi.pos = StartPos;
        mi.flags = MOVEMENTFLAG_FORWARD;
        WorldPacket pkt(MSG_MOVE_START_FORWARD, 0);
        return _player->GetSession()->ProcessMovementInfo(mi, _player, _player, pkt);
    }

private:
    DBCStorage<EmotesTextEntry> _emotesText{ EmotesTextEntryfmt };
    std::vector<uint32> _loadedTextEmoteIds;
    TestPlayer* _player = nullptr;
};
} // namespace

TEST_F(TextEmoteStandCowerTest, StandTextEmoteSendsNoEmotePacket)
{
    EmotePacketCapture::Clear();

    SendTextEmote(TEXT_EMOTE_STAND);

    EXPECT_TRUE(EmotePacketCapture::GetEmotes().empty());
    EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_ONESHOT_NONE));
}

TEST_F(TextEmoteStandCowerTest, CowerTextEmoteSetsEmoteStateWithoutEmotePacketAndClearsOnMove)
{
    EmotePacketCapture::Clear();

    SendTextEmote(TEXT_EMOTE_COWER);

    EXPECT_TRUE(EmotePacketCapture::GetEmotes().empty());
    EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_STATE_COWER));

    ASSERT_TRUE(ProcessMoveForward());
    EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_ONESHOT_NONE));
}

// Nobody dances while feigning death
TEST_F(TextEmoteStandCowerTest, StateEmoteIsIgnoredDuringFeignDeath)
{
    GetPlayer()->AddUnitState(UNIT_STATE_DIED);

    for (uint32 textEmote : { uint32(TEXT_EMOTE_DANCE), uint32(TEXT_EMOTE_COWER) })
    {
        SendTextEmote(textEmote);
        EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_ONESHOT_NONE));
    }

    GetPlayer()->ClearUnitState(UNIT_STATE_DIED);
}
