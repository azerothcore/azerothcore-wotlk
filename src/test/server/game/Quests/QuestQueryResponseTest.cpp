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
#include "Field.h"
#include "GossipDef.h"
#include "Opcodes.h"
#include "QuestDef.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <array>
#include <string>
#include <vector>

namespace
{
// Collects the SMSG_QUEST_QUERY_RESPONSE messages the server sends while Capturing is set (the test session has no
// socket).
class QuestQueryPacketCapture : public ServerScript
{
public:
    QuestQueryPacketCapture() : ServerScript("QuestQueryPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (Capturing && packet.GetOpcode() == SMSG_QUEST_QUERY_RESPONSE)
            Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new QuestQueryPacketCapture();
    }

    inline static QuestQueryPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Sent;
};

// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr std::size_t QUEST_QUERY_FLAGS_OFFSET = 20 * sizeof(uint32);
constexpr std::size_t EMPTY_QUEST_QUERY_SIZE =
    65 * sizeof(uint32) + 5 +
    (QUEST_OBJECTIVES_COUNT * 4 + QUEST_ITEM_OBJECTIVES_COUNT * 2) * sizeof(uint32) +
    QUEST_OBJECTIVES_COUNT;

class ReputationMaskQuest : public Quest
{
public:
    ReputationMaskQuest(uint32 mask) : Quest(std::vector<::Field>(QUEST_TEMPLATE_FIELDS).data())
    {
        RewardReputationMask = mask;
    }
};

struct QuestObjective
{
    uint32 NpcOrGo;
    uint32 NpcOrGoCount;
    uint32 ItemDrop;
    uint32 ItemDropCount;
};

struct QuestQueryObjectives
{
    std::array<QuestObjective, QUEST_OBJECTIVES_COUNT> Objectives;
    std::array<uint32, QUEST_ITEM_OBJECTIVES_COUNT * 2> RequiredItems;
    bool ReadToEnd;
};

// Reads the message in the client's order: 65 4-byte fields (id to the POI priority; the honor multiplier and POI x
// and y are floats), title, objectives, details, area description and completed text, then 4 x {npc or go, its count,
// item drop, its count}, 6 x {required item, its count} and the 4 objective texts
QuestQueryObjectives ReadQuestQueryObjectives(WorldPacket packet)
{
    QuestQueryObjectives read;
    packet.read_skip(65 * sizeof(uint32));
    for (uint8 i = 0; i < 5; ++i)
        packet.read_skip<std::string>();

    for (QuestObjective& objective : read.Objectives)
        packet >> objective.NpcOrGo >> objective.NpcOrGoCount >> objective.ItemDrop >> objective.ItemDropCount;

    for (uint32& value : read.RequiredItems)
        packet >> value;

    for (uint8 i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
        packet.read_skip<std::string>();

    read.ReadToEnd = packet.rpos() == packet.size();
    return read;
}

uint32 ReadUInt32At(WorldPacket packet, std::size_t offset)
{
    packet.rpos(offset);
    return packet.read<uint32>();
}

// NULL fields: an empty quest
Quest MakeQuest()
{
    std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
    return Quest(fields.data());
}

// The mask follows 25 4-byte fields (id to the arena points)
uint32 ReadReputationMask(WorldPacket packet)
{
    packet.read_skip(25 * sizeof(uint32));
    return packet.read<uint32>();
}

class QuestQueryResponseTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        QuestQueryPacketCapture::EnsureRegistered();
        QuestQueryPacketCapture::Sent.clear();
        QuestQueryPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        QuestQueryPacketCapture::Capturing = false;
        QuestQueryPacketCapture::Sent.clear();
        IntegrationTestFixture::TearDown();
    }
};
}

// The client shows each item drop as "<item>: have/count" and counts it done once have >= count: a count of 0 shows
// "0/0", done before the first item drops
TEST_F(QuestQueryResponseTest, SendsItemDropQuantities)
{
    Player* player = CreateTestPlayer(9201, "Questquery");

    Quest quest = MakeQuest();
    quest.RequiredNpcOrGo[0] = 2152;
    quest.RequiredNpcOrGoCount[0] = 7;
    quest.ItemDrop[0] = 8049;
    quest.ItemDropQuantity[0] = 1;
    quest.ItemDrop[2] = 5165;
    quest.ItemDropQuantity[2] = 3;
    quest.RequiredItemId[0] = 8050;
    quest.RequiredItemCount[0] = 1;

    player->PlayerTalkClass->SendQuestQueryResponse(&quest);

    ASSERT_EQ(QuestQueryPacketCapture::Sent.size(), 1u);
    QuestQueryObjectives read = ReadQuestQueryObjectives(QuestQueryPacketCapture::Sent[0]);
    EXPECT_TRUE(read.ReadToEnd);

    EXPECT_EQ(read.Objectives[0].NpcOrGo, 2152u);
    EXPECT_EQ(read.Objectives[0].NpcOrGoCount, 7u);
    EXPECT_EQ(read.Objectives[0].ItemDrop, 8049u);
    EXPECT_EQ(read.Objectives[0].ItemDropCount, 1u);
    EXPECT_EQ(read.Objectives[1].ItemDrop, 0u);
    EXPECT_EQ(read.Objectives[1].ItemDropCount, 0u);
    EXPECT_EQ(read.Objectives[2].ItemDrop, 5165u);
    EXPECT_EQ(read.Objectives[2].ItemDropCount, 3u);
    EXPECT_EQ(read.Objectives[3].ItemDrop, 0u);
    EXPECT_EQ(read.Objectives[3].ItemDropCount, 0u);

    EXPECT_EQ(read.RequiredItems[0], 8050u);
    EXPECT_EQ(read.RequiredItems[1], 1u);
}

// The client needs 0x20000 to show a quest-drop usable item in the tracker and 0x40000 to show objectives instead of
// completion text once done, while 0x10000 and 0x80000 stay masked
TEST_F(QuestQueryResponseTest, KeepsTrackerItemAndObjectiveTextFlags)
{
    Player* player = CreateTestPlayer(9202, "Questflags");

    Quest trackerQuest = MakeQuest();
    trackerQuest.SetFlag(0x2108A);
    player->PlayerTalkClass->SendQuestQueryResponse(&trackerQuest);

    Quest objTextQuest = MakeQuest();
    objTextQuest.SetFlag(0x4000C);
    player->PlayerTalkClass->SendQuestQueryResponse(&objTextQuest);

    Quest mixedQuest = MakeQuest();
    mixedQuest.SetFlag(QUEST_FLAGS_SHARABLE | QUEST_FLAGS_AUTOCOMPLETE | QUEST_FLAGS_DISPLAY_ITEM_IN_TRACKER
        | QUEST_FLAGS_OBJ_TEXT | QUEST_FLAGS_AUTO_ACCEPT);
    player->PlayerTalkClass->SendQuestQueryResponse(&mixedQuest);

    ASSERT_EQ(QuestQueryPacketCapture::Sent.size(), 3u);
    EXPECT_EQ(ReadUInt32At(QuestQueryPacketCapture::Sent[0], QUEST_QUERY_FLAGS_OFFSET), 0x2108Au);
    EXPECT_EQ(ReadUInt32At(QuestQueryPacketCapture::Sent[1], QUEST_QUERY_FLAGS_OFFSET), 0x4000Cu);
    EXPECT_EQ(ReadUInt32At(QuestQueryPacketCapture::Sent[2], QUEST_QUERY_FLAGS_OFFSET),
        uint32(QUEST_FLAGS_SHARABLE | QUEST_FLAGS_DISPLAY_ITEM_IN_TRACKER | QUEST_FLAGS_OBJ_TEXT));
}

// Answering an unknown quest query with a full zeroed record lets the client unpack to the exact end and deny the
// pending cache entry instead of leaving it pending for the session
TEST_F(QuestQueryResponseTest, RepliesToUnknownQuestQueryWithEmptyRecord)
{
    Player* player = CreateTestPlayer(9204, "Questunk");
    constexpr uint32 unknownQuestId = 999999;

    WorldPacket recv(CMSG_QUEST_QUERY, sizeof(uint32));
    recv << unknownQuestId;
    player->GetSession()->HandleQuestQueryOpcode(recv);

    ASSERT_EQ(QuestQueryPacketCapture::Sent.size(), 1u);
    WorldPacket packet = QuestQueryPacketCapture::Sent[0];
    ASSERT_EQ(packet.size(), EMPTY_QUEST_QUERY_SIZE);

    EXPECT_EQ(packet.read<uint32>(), unknownQuestId);
    for (uint8 i = 1; i < 65; ++i)
        EXPECT_EQ(packet.read<uint32>(), 0u);

    for (uint8 i = 0; i < 5; ++i)
    {
        std::string text;
        packet >> text;
        EXPECT_TRUE(text.empty());
    }

    for (uint8 i = 0; i < QUEST_OBJECTIVES_COUNT * 4 + QUEST_ITEM_OBJECTIVES_COUNT * 2; ++i)
        EXPECT_EQ(packet.read<uint32>(), 0u);

    for (uint8 i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
    {
        std::string objectiveText;
        packet >> objectiveText;
        EXPECT_TRUE(objectiveText.empty());
    }

    EXPECT_EQ(packet.rpos(), packet.size());
}

// The client adds the allies of a reward faction to the rewards, unless the bit of that faction is set
TEST_F(QuestQueryResponseTest, SendsReputationMask)
{
    Player* player = CreateTestPlayer(9201, "Questquery");

    ReputationMaskQuest unmarked(0);
    ReputationMaskQuest marked(0b101);
    player->PlayerTalkClass->SendQuestQueryResponse(&unmarked);
    player->PlayerTalkClass->SendQuestQueryResponse(&marked);

    ASSERT_EQ(QuestQueryPacketCapture::Sent.size(), 2u);
    EXPECT_EQ(ReadReputationMask(QuestQueryPacketCapture::Sent[0]), 0u);
    EXPECT_EQ(ReadReputationMask(QuestQueryPacketCapture::Sent[1]), 0b101u);
}
