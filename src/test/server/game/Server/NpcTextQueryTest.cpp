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
#include "Creature.h"
#include "Field.h"
#include "GossipDef.h"
#include "NPCHandler.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "QuestDef.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include "IntegrationTestFixture.h"
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr uint32 TEST_NPC_TEXT_ID           = 980201;
constexpr uint32 TEST_BCT_WITH_EMOTES_ID    = 980201;
constexpr uint32 TEST_BCT_WITHOUT_EMOTES_ID = 980202;
constexpr uint32 TEST_BCT_EMPTY_FIRST_ID    = 980203;
constexpr uint32 TEST_QUEST_NPC_ENTRY       = 980201;
constexpr uint32 TEST_QUEST_ID_1            = 99251;
constexpr uint32 TEST_QUEST_ID_2            = 99252;

class TestQuest : public Quest
{
public:
    TestQuest(uint32 id, std::string title) : Quest(EmptyFields().data())
    {
        Id = id;
        Title = std::move(title);
    }

private:
    static std::vector<::Field>& EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields;
    }
};

class NpcTextPacketCapture : public ServerScript
{
public:
    NpcTextPacketCapture() : ServerScript("NpcTextPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        uint16 const opcode = packet.GetOpcode();
        if (session == TargetSession && (opcode == SMSG_NPC_TEXT_UPDATE || opcode == SMSG_QUESTGIVER_QUEST_LIST))
            Packets.push_back(packet);
    }

    inline static WorldSession* TargetSession = nullptr;
    inline static std::vector<WorldPacket> Packets;
};

class NpcTextQueryTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        static bool registered = false;
        if (!std::exchange(registered, true))
            new NpcTextPacketCapture();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Actor = CreateTestPlayer(9803, "NpcTextActor");
        NpcTextPacketCapture::Packets.clear();
        NpcTextPacketCapture::TargetSession = Actor->GetSession();
    }

    void TearDown() override
    {
        NpcTextPacketCapture::TargetSession = nullptr;
        NpcTextPacketCapture::Packets.clear();

        if (QuestNpc)
            GetTestMap()->GetObjectsStore().Remove<Creature>(QuestNpc->GetGUID());

        for (auto const& quest : Quests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());

        Quests.clear();

        sObjectMgr->RemoveGossipTextForTest(TEST_NPC_TEXT_ID);
        sObjectMgr->RemoveGossipTextForTest(DEFAULT_GOSSIP_MESSAGE);
        sObjectMgr->RemoveBroadcastTextForTest(TEST_BCT_WITH_EMOTES_ID);
        sObjectMgr->RemoveBroadcastTextForTest(TEST_BCT_WITHOUT_EMOTES_ID);
        sObjectMgr->RemoveBroadcastTextForTest(TEST_BCT_EMPTY_FIRST_ID);

        IntegrationTestFixture::TearDown();
    }

    void AddTestQuest(uint32 id, std::string title)
    {
        Quests.push_back(std::make_unique<TestQuest>(id, std::move(title)));
        sObjectMgr->AddQuestTemplateForTest(Quests.back().get());
    }

    TestPlayer* Actor = nullptr;
    TestCreature* QuestNpc = nullptr;
    std::vector<std::unique_ptr<TestQuest>> Quests;
};
}

TEST_F(NpcTextQueryTest, BroadcastTextEmotesOverrideNpcTextWhileKeepingLanguageAndFallback)
{
    BroadcastText bctWithEmotes;
    bctWithEmotes.Id = TEST_BCT_WITH_EMOTES_ID;
    bctWithEmotes.LanguageID = LANG_COMMON;
    bctWithEmotes.MaleText[DEFAULT_LOCALE] = "Please help!";
    bctWithEmotes.FemaleText[DEFAULT_LOCALE] = "Please help!";
    bctWithEmotes.EmoteDelay1 = 0;
    bctWithEmotes.EmoteId1 = 20;
    bctWithEmotes.EmoteDelay2 = 500;
    bctWithEmotes.EmoteId2 = 5;
    bctWithEmotes.EmoteDelay3 = 0;
    bctWithEmotes.EmoteId3 = 0;
    sObjectMgr->AddBroadcastTextForTest(TEST_BCT_WITH_EMOTES_ID, bctWithEmotes);

    BroadcastText bctWithoutEmotes;
    bctWithoutEmotes.Id = TEST_BCT_WITHOUT_EMOTES_ID;
    bctWithoutEmotes.LanguageID = LANG_ORCISH;
    bctWithoutEmotes.MaleText[DEFAULT_LOCALE] = "Fallback greeting";
    bctWithoutEmotes.FemaleText[DEFAULT_LOCALE] = "Fallback greeting";
    sObjectMgr->AddBroadcastTextForTest(TEST_BCT_WITHOUT_EMOTES_ID, bctWithoutEmotes);

    BroadcastText bctEmptyFirst;
    bctEmptyFirst.Id = TEST_BCT_EMPTY_FIRST_ID;
    bctEmptyFirst.LanguageID = LANG_COMMON;
    bctEmptyFirst.MaleText[DEFAULT_LOCALE] = "Missing first emote";
    bctEmptyFirst.FemaleText[DEFAULT_LOCALE] = "Missing first emote";
    bctEmptyFirst.EmoteDelay2 = 500;
    bctEmptyFirst.EmoteId2 = 5;
    sObjectMgr->AddBroadcastTextForTest(TEST_BCT_EMPTY_FIRST_ID, bctEmptyFirst);

    GossipText gossip{};
    gossip.Options[0].BroadcastTextID = TEST_BCT_WITH_EMOTES_ID;
    gossip.Options[0].Language = LANG_UNIVERSAL;
    gossip.Options[0].Probability = 1.0f;
    // Swapped delay/emote values in npc_text must be overridden by broadcast_text.
    gossip.Options[0].Emotes[0]._Delay = 20;
    gossip.Options[0].Emotes[0]._Emote = 0;

    gossip.Options[1].BroadcastTextID = TEST_BCT_WITHOUT_EMOTES_ID;
    gossip.Options[1].Language = LANG_UNIVERSAL;
    gossip.Options[1].Probability = 1.0f;
    // When broadcast_text defines no emotes, keep npc_text emotes.
    gossip.Options[1].Emotes[0]._Delay = 250;
    gossip.Options[1].Emotes[0]._Emote = 1;

    gossip.Options[2].BroadcastTextID = TEST_BCT_EMPTY_FIRST_ID;
    gossip.Options[2].Language = LANG_UNIVERSAL;
    gossip.Options[2].Probability = 1.0f;
    // When broadcast_text has EmoteId1 == 0, keep npc_text emotes.
    gossip.Options[2].Emotes[0]._Delay = 100;
    gossip.Options[2].Emotes[0]._Emote = 6;

    sObjectMgr->AddGossipTextForTest(TEST_NPC_TEXT_ID, gossip);

    WorldPacket recvData(CMSG_NPC_TEXT_QUERY, 4 + 8);
    recvData << TEST_NPC_TEXT_ID << ObjectGuid::Empty;
    Actor->GetSession()->HandleNpcTextQueryOpcode(recvData);

    ASSERT_EQ(NpcTextPacketCapture::Packets.size(), 1u);
    WorldPacket reply = NpcTextPacketCapture::Packets[0];

    uint32 textId = 0;
    reply >> textId;
    EXPECT_EQ(textId, TEST_NPC_TEXT_ID);

    float prob0 = 0.0f;
    std::string text0Male;
    std::string text0Female;
    uint32 lang0 = 99;
    uint32 delay0[MAX_GOSSIP_TEXT_EMOTES]{};
    uint32 emote0[MAX_GOSSIP_TEXT_EMOTES]{};
    reply >> prob0 >> text0Male >> text0Female >> lang0;
    for (uint8 j = 0; j < MAX_GOSSIP_TEXT_EMOTES; ++j)
        reply >> delay0[j] >> emote0[j];

    EXPECT_FLOAT_EQ(prob0, 1.0f);
    EXPECT_EQ(text0Male, "Please help!");
    EXPECT_EQ(text0Female, "Please help!");
    EXPECT_EQ(lang0, uint32(LANG_UNIVERSAL));
    EXPECT_EQ(delay0[0], 0u);
    EXPECT_EQ(emote0[0], 20u);
    EXPECT_EQ(delay0[1], 500u);
    EXPECT_EQ(emote0[1], 5u);
    EXPECT_EQ(delay0[2], 0u);
    EXPECT_EQ(emote0[2], 0u);

    float prob1 = 0.0f;
    std::string text1Male;
    std::string text1Female;
    uint32 lang1 = 99;
    uint32 delay1[MAX_GOSSIP_TEXT_EMOTES]{};
    uint32 emote1[MAX_GOSSIP_TEXT_EMOTES]{};
    reply >> prob1 >> text1Male >> text1Female >> lang1;
    for (uint8 j = 0; j < MAX_GOSSIP_TEXT_EMOTES; ++j)
        reply >> delay1[j] >> emote1[j];

    EXPECT_FLOAT_EQ(prob1, 1.0f);
    EXPECT_EQ(text1Male, "Fallback greeting");
    EXPECT_EQ(lang1, uint32(LANG_UNIVERSAL));
    EXPECT_EQ(delay1[0], 250u);
    EXPECT_EQ(emote1[0], 1u);
    EXPECT_EQ(delay1[1], 0u);
    EXPECT_EQ(emote1[1], 0u);
    EXPECT_EQ(delay1[2], 0u);
    EXPECT_EQ(emote1[2], 0u);

    float prob2 = 0.0f;
    std::string text2Male;
    std::string text2Female;
    uint32 lang2 = 99;
    uint32 delay2[MAX_GOSSIP_TEXT_EMOTES]{};
    uint32 emote2[MAX_GOSSIP_TEXT_EMOTES]{};
    reply >> prob2 >> text2Male >> text2Female >> lang2;
    for (uint8 j = 0; j < MAX_GOSSIP_TEXT_EMOTES; ++j)
        reply >> delay2[j] >> emote2[j];

    EXPECT_FLOAT_EQ(prob2, 1.0f);
    EXPECT_EQ(text2Male, "Missing first emote");
    EXPECT_EQ(lang2, uint32(LANG_UNIVERSAL));
    EXPECT_EQ(delay2[0], 100u);
    EXPECT_EQ(emote2[0], 6u);
    EXPECT_EQ(delay2[1], 0u);
    EXPECT_EQ(emote2[1], 0u);
    EXPECT_EQ(delay2[2], 0u);
    EXPECT_EQ(emote2[2], 0u);
}

TEST_F(NpcTextQueryTest, QuestListUsesBroadcastTextEmote)
{
    BroadcastText bctWithEmotes;
    bctWithEmotes.Id = TEST_BCT_WITH_EMOTES_ID;
    bctWithEmotes.LanguageID = LANG_COMMON;
    bctWithEmotes.MaleText[DEFAULT_LOCALE] = "Please help!";
    bctWithEmotes.FemaleText[DEFAULT_LOCALE] = "Please help!";
    bctWithEmotes.EmoteDelay1 = 300;
    bctWithEmotes.EmoteId1 = 20;
    sObjectMgr->AddBroadcastTextForTest(TEST_BCT_WITH_EMOTES_ID, bctWithEmotes);

    GossipText gossip{};
    gossip.Options[0].BroadcastTextID = TEST_BCT_WITH_EMOTES_ID;
    gossip.Options[0].Emotes[0]._Delay = 20;
    gossip.Options[0].Emotes[0]._Emote = 0;
    sObjectMgr->AddGossipTextForTest(DEFAULT_GOSSIP_MESSAGE, gossip);

    AddTestQuest(TEST_QUEST_ID_1, "First Quest");
    AddTestQuest(TEST_QUEST_ID_2, "Second Quest");

    QuestNpc = CreateTestCreature(9804, TEST_QUEST_NPC_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
    GetTestMap()->GetObjectsStore().Insert<Creature>(QuestNpc->GetGUID(), QuestNpc);

    QuestMenu& questMenu = Actor->PlayerTalkClass->GetQuestMenu();
    questMenu.ClearMenu();
    questMenu.AddMenuItem(TEST_QUEST_ID_1, 2);
    questMenu.AddMenuItem(TEST_QUEST_ID_2, 2);

    Actor->SendPreparedQuest(QuestNpc->GetGUID());

    ASSERT_EQ(NpcTextPacketCapture::Packets.size(), 1u);
    WorldPacket reply = NpcTextPacketCapture::Packets[0];
    ASSERT_EQ(reply.GetOpcode(), SMSG_QUESTGIVER_QUEST_LIST);

    ObjectGuid giverGuid;
    std::string title;
    uint32 emoteDelay = 999;
    uint32 emoteId = 999;
    uint8 questCount = 0;
    reply >> giverGuid >> title >> emoteDelay >> emoteId >> questCount;

    EXPECT_EQ(giverGuid, QuestNpc->GetGUID());
    EXPECT_EQ(title, "Please help!");
    EXPECT_EQ(emoteDelay, 300u);
    EXPECT_EQ(emoteId, 20u);
    EXPECT_EQ(questCount, 2u);
}
