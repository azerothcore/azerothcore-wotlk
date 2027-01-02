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
#include "CreatureAI.h"
#include "Field.h"
#include "GossipDef.h"
#include "MovementGenerator.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptedGossip.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <vector>

namespace
{
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr uint32 TEST_NPC_ENTRY = 900936;
constexpr uint32 TEST_QUEST_ID = 99936;
constexpr uint32 TEST_SCRIPT_TEXT_ID = 93601;
constexpr uint32 TEST_EARLIER_TEXT_ID = 93602;
constexpr uint32 TEST_FINAL_MENU_ID = 9361;

class TestQuest : public Quest
{
public:
    explicit TestQuest(uint32 id) : Quest(EmptyFields().data())
    {
        Id = id;
        Method = 2;
    }

private:
    static std::vector<::Field>& EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields;
    }
};

class GossipHelloPacketCapture : public ServerScript
{
public:
    GossipHelloPacketCapture() : ServerScript("GossipHelloOrderPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == SMSG_GOSSIP_MESSAGE)
            GossipMessages.push_back(packet);
        else if (packet.GetOpcode() == SMSG_GOSSIP_COMPLETE)
            ++CloseCount;
        else if (packet.GetOpcode() == SMSG_QUESTGIVER_QUEST_DETAILS)
            ++QuestDetailsCount;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GossipHelloPacketCapture();
    }

    static void Arm(WorldSession* session)
    {
        Session = session;
        GossipMessages.clear();
        CloseCount = 0;
        QuestDetailsCount = 0;
    }

    static void Disarm()
    {
        Session = nullptr;
    }

    inline static GossipHelloPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> GossipMessages;
    inline static uint32 CloseCount = 0;
    inline static uint32 QuestDetailsCount = 0;
};

enum class HelloAction
{
    None,
    SendGossipMenu,
    SendFinalChoiceMenu,
    CloseGossip,
    SendQuestDetails
};

class GossipHelloSpyAI : public CreatureAI
{
public:
    explicit GossipHelloSpyAI(Creature* creature) : CreatureAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override { }

    void sGossipHello(Player* player) override
    {
        ++HelloCount;
        MessagesBeforeHello = static_cast<uint32>(GossipHelloPacketCapture::GossipMessages.size());

        switch (Action)
        {
            case HelloAction::None:
                break;
            case HelloAction::SendGossipMenu:
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Script option", GOSSIP_SENDER_MAIN, 1);
                SendGossipMenuFor(player, TEST_SCRIPT_TEXT_ID, me->GetGUID());
                break;
            case HelloAction::SendFinalChoiceMenu:
            {
                GossipMenu& menu = player->PlayerTalkClass->GetGossipMenu();
                menu.SetMenuId(TEST_FINAL_MENU_ID);
                menu.AddMenuItem(0, GOSSIP_ICON_CHAT, "Final option", 1, GOSSIP_OPTION_GOSSIP, "", 0, false);
                menu.AddGossipMenuItemData(0, 0, 0);
                SendGossipMenuFor(player, TEST_SCRIPT_TEXT_ID, me->GetGUID());
                break;
            }
            case HelloAction::CloseGossip:
                CloseGossipMenuFor(player);
                break;
            case HelloAction::SendQuestDetails:
            {
                TestQuest quest(TEST_QUEST_ID);
                player->PlayerTalkClass->SendQuestGiverQuestDetails(&quest, me->GetGUID(), true);
                break;
            }
        }
    }

    HelloAction Action = HelloAction::None;
    uint32 HelloCount = 0;
    uint32 MessagesBeforeHello = 0;
};

class GossipHelloOrderTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GossipHelloPacketCapture::EnsureRegistered();

        Actor = CreateTestPlayer(9936, "GossipHelloActor");
        Actor->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Actor->Relocate(100.0f, 100.0f, 0.0f, 0.0f);

        Npc = CreateTestCreature(9937, TEST_NPC_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Npc->Relocate(102.0f, 100.0f, 0.0f, 0.0f);
        Npc->ReplaceAllNpcFlags(UNIT_NPC_FLAG_GOSSIP);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Npc->GetGUID(), Npc);

        Spy = new GossipHelloSpyAI(Npc);
        Npc->AIM_Initialize(Spy);
    }

    void TearDown() override
    {
        GossipHelloPacketCapture::Disarm();
        GetTestMap()->GetObjectsStore().Remove<Creature>(Npc->GetGUID());
        IntegrationTestFixture::TearDown();
    }

    void SendGossipHello()
    {
        GossipHelloPacketCapture::Arm(Actor->GetSession());

        WorldPacket packet(CMSG_GOSSIP_HELLO, 8);
        packet << Npc->GetGUID();
        Actor->GetSession()->HandleGossipHelloOpcode(packet);
    }

    void SendQuestgiverHello()
    {
        GossipHelloPacketCapture::Arm(Actor->GetSession());

        WorldPacket packet(CMSG_QUESTGIVER_HELLO, 8);
        packet << Npc->GetGUID();
        Actor->GetSession()->HandleQuestgiverHelloOpcode(packet);
    }

    void SendGossipSelect(uint32 menuId)
    {
        WorldPacket packet(CMSG_GOSSIP_SELECT_OPTION, 16);
        packet << Npc->GetGUID() << menuId << uint32(0);
        Actor->GetSession()->HandleGossipSelectOptionOpcode(packet);
    }

    TestPlayer* Actor = nullptr;
    TestCreature* Npc = nullptr;
    GossipHelloSpyAI* Spy = nullptr;
};
}

TEST_F(GossipHelloOrderTest, ScriptedGossipMenuSkipsDefaultMenu)
{
    AddGossipItemFor(Actor, GOSSIP_ICON_CHAT, "Stale option", GOSSIP_SENDER_MAIN, 99);
    Spy->Action = HelloAction::SendGossipMenu;

    SendGossipHello();

    ASSERT_EQ(GossipHelloPacketCapture::GossipMessages.size(), 1u);
    EXPECT_EQ(GossipHelloPacketCapture::CloseCount, 0u);

    WorldPacket msg = GossipHelloPacketCapture::GossipMessages[0];
    ObjectGuid guid;
    uint32 menuId = 0;
    uint32 textId = 0;
    uint32 optionCount = 0;
    msg >> guid >> menuId >> textId >> optionCount;

    EXPECT_EQ(guid, Npc->GetGUID());
    EXPECT_EQ(textId, TEST_SCRIPT_TEXT_ID);
    EXPECT_EQ(optionCount, 1u);
}

TEST_F(GossipHelloOrderTest, ScriptCloseGossipSkipsDefaultMenu)
{
    Spy->Action = HelloAction::CloseGossip;

    SendGossipHello();

    EXPECT_EQ(GossipHelloPacketCapture::GossipMessages.size(), 0u);
    EXPECT_EQ(GossipHelloPacketCapture::CloseCount, 1u);
}

TEST_F(GossipHelloOrderTest, QuestgiverHelloScriptQuestSkipsDefaultMenu)
{
    Npc->ReplaceAllNpcFlags(UNIT_NPC_FLAG_QUESTGIVER);
    Spy->Action = HelloAction::SendQuestDetails;
    // The menu of an object that the player used before
    ObjectGuid const earlierSender = ObjectGuid::Create<HighGuid::GameObject>(900937, 1);
    Actor->PlayerTalkClass->SendGossipMenu(TEST_EARLIER_TEXT_ID, earlierSender);

    SendQuestgiverHello();

    EXPECT_EQ(GossipHelloPacketCapture::QuestDetailsCount, 1u);
    EXPECT_EQ(GossipHelloPacketCapture::GossipMessages.size(), 0u);
    EXPECT_TRUE(Actor->PlayerTalkClass->GetGossipMenu().GetSenderGUID().IsEmpty());
}

TEST_F(GossipHelloOrderTest, SideEffectOnlyRunsBeforeDefaultMenuAfterEarlierWindow)
{
    // Simulate an earlier window opened on the same PlayerMenu (game object, item, area or another NPC)
    Actor->PlayerTalkClass->SendGossipMenu(TEST_EARLIER_TEXT_ID, ObjectGuid::Empty);
    Spy->Action = HelloAction::None;

    SendGossipHello();

    EXPECT_EQ(Spy->HelloCount, 1u);
    EXPECT_EQ(Spy->MessagesBeforeHello, 0u);
    EXPECT_EQ(GossipHelloPacketCapture::GossipMessages.size(), 1u);
}

TEST_F(GossipHelloOrderTest, ScriptedMenuThenFinalSelectClosesGossip)
{
    Spy->Action = HelloAction::SendFinalChoiceMenu;

    SendGossipHello();

    ASSERT_EQ(GossipHelloPacketCapture::GossipMessages.size(), 1u);
    EXPECT_EQ(GossipHelloPacketCapture::CloseCount, 0u);

    SendGossipSelect(TEST_FINAL_MENU_ID);

    EXPECT_EQ(GossipHelloPacketCapture::CloseCount, 1u);
    EXPECT_EQ(GossipHelloPacketCapture::GossipMessages.size(), 1u);
}
