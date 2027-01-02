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
#include "Cell.h"
#include "CellImpl.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GameTime.h"
#include "MapGrid.h"
#include "ObjectGuid.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestPlayer.h"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace
{
class TextEmotePacketCapture : public ServerScript
{
public:
    TextEmotePacketCapture()
        : ServerScript("TextEmotePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_TEXT_EMOTE)
            return;

        Packets.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TextEmotePacketCapture();
    }

    inline static TextEmotePacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Packets;
};

void ExpectTextEmotePacket(WorldPacket const& packet, ObjectGuid expectedSender, uint32 expectedEmote,
                           uint32 expectedSound, std::string_view expectedName)
{
    uint32 const expectedNameLen = uint32(expectedName.size() + 1);
    ASSERT_EQ(packet.GetOpcode(), SMSG_TEXT_EMOTE);
    ASSERT_EQ(packet.size(), 20u + expectedNameLen);

    WorldPacket read(packet);
    EXPECT_EQ(read.read<ObjectGuid>(), expectedSender);
    EXPECT_EQ(read.read<uint32>(), expectedEmote);
    EXPECT_EQ(read.read<uint32>(), expectedSound);
    EXPECT_EQ(read.read<uint32>(), expectedNameLen);

    for (char ch : expectedName)
        EXPECT_EQ(read.read<uint8>(), uint8(ch));

    EXPECT_EQ(read.read<uint8>(), uint8(0));
    EXPECT_EQ(read.rpos(), read.size());
}

class TextEmotePacketTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        TextEmotePacketCapture::EnsureRegistered();

        if (EmotesTextEntry const* existing = sEmotesTextStore.LookupEntry(TEXT_EMOTE_WAVE))
            _prevEmote = *existing;

        auto* entry = new EmotesTextEntry{};
        entry->Id = TEXT_EMOTE_WAVE;
        entry->textid = EMOTE_ONESHOT_NONE;
        sEmotesTextStore.SetEntry(TEXT_EMOTE_WAVE, entry);

        GameTime::UpdateGameTimers();
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_MESSAGE_COUNT)).WillByDefault(Return(10));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_MESSAGE_DELAY)).WillByDefault(Return(1));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_MUTE_TIME)).WillByDefault(Return(10));
        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_LISTEN_RANGE_TEXTEMOTE)).WillByDefault(Return(40.0f));

        Sender = CreateTestPlayer(1, "EmoteSender");
        Sender->SetName("EmoteSender");
        Sender->Relocate(10.0f, 20.0f, 30.0f, 0.0f);

        Receiver = CreateTestPlayer(2, "EmoteReceiver");
        Receiver->SetName("Arthas");
        Receiver->Relocate(12.0f, 20.0f, 30.0f, 0.0f);
        AddPlayerToTestGrid(Receiver);
        Receiver->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Sender);

        TextEmotePacketCapture::Session = Receiver->GetSession();
        TextEmotePacketCapture::Packets.clear();
    }

    void TearDown() override
    {
        TextEmotePacketCapture::Session = nullptr;
        TextEmotePacketCapture::Packets.clear();

        Receiver->RemoveFromGrid();
        Receiver->GetObjectVisibilityContainer().CleanVisibilityReferences();
        Sender->GetObjectVisibilityContainer().CleanVisibilityReferences();

        sEmotesTextStore.SetEntry(TEXT_EMOTE_WAVE, _prevEmote ? new EmotesTextEntry(*_prevEmote) : nullptr);
        _prevEmote.reset();

        IntegrationTestFixture::TearDown();
    }

    void AddPlayerToTestGrid(Player* player)
    {
        Cell cell(player->GetPositionX(), player->GetPositionY());
        GetTestMap()->LoadGrid(player->GetPositionX(), player->GetPositionY());
        for (auto gItr = GetTestMap()->begin(); gItr != GetTestMap()->end(); ++gItr)
        {
            MapGridType* grid = gItr->GetSource();
            if (grid && grid->GetX() == cell.GridX() && grid->GetY() == cell.GridY())
            {
                grid->AddGridObject(cell.CellX(), cell.CellY(), player);
                return;
            }
        }
    }

    void SendTextEmote(uint32 textEmote, uint32 emoteNum, ObjectGuid targetGuid)
    {
        WorldPacket pkt(CMSG_TEXT_EMOTE, 16);
        pkt << textEmote;
        pkt << emoteNum;
        pkt << targetGuid;
        Sender->GetSession()->HandleTextEmoteOpcode(pkt);
    }

    TestPlayer* Sender = nullptr;
    TestPlayer* Receiver = nullptr;

private:
    std::optional<EmotesTextEntry> _prevEmote;
};
} // namespace

TEST_F(TextEmotePacketTest, MultiByteTargetNameLengthIncludesNullTerminator)
{
    Receiver->SetName("Arthas");

    SendTextEmote(TEXT_EMOTE_WAVE, 3, Receiver->GetGUID());

    ASSERT_EQ(TextEmotePacketCapture::Packets.size(), 1u);
    ExpectTextEmotePacket(TextEmotePacketCapture::Packets[0], Sender->GetGUID(), TEXT_EMOTE_WAVE, 3, "Arthas");
}

TEST_F(TextEmotePacketTest, SingleByteTargetNameIsWrittenWithNullTerminator)
{
    Receiver->SetName("A");

    SendTextEmote(TEXT_EMOTE_WAVE, 3, Receiver->GetGUID());

    ASSERT_EQ(TextEmotePacketCapture::Packets.size(), 1u);
    ExpectTextEmotePacket(TextEmotePacketCapture::Packets[0], Sender->GetGUID(), TEXT_EMOTE_WAVE, 3, "A");
}

TEST_F(TextEmotePacketTest, EmptyTargetNameWritesLengthOneAndNullByte)
{
    SendTextEmote(TEXT_EMOTE_WAVE, 3, ObjectGuid::Empty);

    ASSERT_EQ(TextEmotePacketCapture::Packets.size(), 1u);
    ExpectTextEmotePacket(TextEmotePacketCapture::Packets[0], Sender->GetGUID(), TEXT_EMOTE_WAVE, 3, "");
}
