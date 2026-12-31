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
#include "GossipDef.h"
#include "MovementGenerator.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <string>

namespace
{
constexpr uint32 TEST_NPC_ENTRY = 900901;
constexpr uint32 TEST_OPEN_MENU_ID = 9091;
constexpr uint32 TEST_OTHER_MENU_ID = 9092;
constexpr uint32 TEST_BOX_MONEY = 10000;

class GossipSelectSpyAI : public CreatureAI
{
public:
    explicit GossipSelectSpyAI(Creature* creature) : CreatureAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override { }

    void sGossipSelect(Player* player, uint32 /*menuId*/, uint32 /*gossipListId*/) override
    {
        ++SelectCount;
        if (ReplyTextId)
            player->PlayerTalkClass->SendGossipMenu(ReplyTextId, me->GetGUID());
    }

    void sGossipSelectCode(Player* /*player*/, uint32 /*menuId*/, uint32 /*gossipListId*/,
        char const* /*code*/) override
    {
        ++SelectCount;
    }

    uint32 SelectCount = 0;
    uint32 ReplyTextId = 0;
};

class GossipSelectPacketCapture : public ServerScript
{
public:
    GossipSelectPacketCapture() : ServerScript("GossipSelectChecksPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == SMSG_GOSSIP_COMPLETE)
            ++CloseCount;
        else if (packet.GetOpcode() == SMSG_GOSSIP_MESSAGE)
            ++MessageCount;
        else if (packet.GetOpcode() == SMSG_BUY_FAILED && packet.size())
            LastBuyError = packet.contents()[packet.size() - 1];
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GossipSelectPacketCapture();
    }

    static void Arm(WorldSession* session)
    {
        Session = session;
        CloseCount = 0;
        MessageCount = 0;
        LastBuyError = -1;
    }

    static void Disarm()
    {
        Session = nullptr;
    }

    inline static GossipSelectPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static uint32 CloseCount = 0;
    inline static uint32 MessageCount = 0;
    inline static int32 LastBuyError = -1;
};

class GossipSelectChecksTest : public IntegrationTestFixture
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
        GossipSelectPacketCapture::EnsureRegistered();

        Actor = CreateTestPlayer(9901, "GossipActor");
        Actor->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Actor->Relocate(100.0f, 100.0f, 0.0f, 0.0f);

        Npc = CreateTestCreature(9902, TEST_NPC_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Npc->Relocate(102.0f, 100.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Npc->GetGUID(), Npc);

        Spy = new GossipSelectSpyAI(Npc);
        Npc->AIM_Initialize(Spy);
    }

    void TearDown() override
    {
        GossipSelectPacketCapture::Disarm();
        GetTestMap()->GetObjectsStore().Remove<Creature>(Npc->GetGUID());
        IntegrationTestFixture::TearDown();
    }

    void OpenMenu(uint32 boxMoney, bool coded = false, uint32 actionMenuId = 0)
    {
        Actor->PlayerTalkClass->ClearMenus();
        GossipMenu& menu = Actor->PlayerTalkClass->GetGossipMenu();
        menu.SetMenuId(TEST_OPEN_MENU_ID);
        menu.AddMenuItem(0, GOSSIP_ICON_CHAT, "Option", 1, GOSSIP_OPTION_GOSSIP,
            boxMoney ? "Pay?" : "", boxMoney, coded);
        menu.AddGossipMenuItemData(0, actionMenuId, 0);
        menu.SetSenderGUID(Npc->GetGUID());
    }

    void SendSelect(uint32 menuId, std::string const& code = "")
    {
        GossipSelectPacketCapture::Arm(Actor->GetSession());

        WorldPacket packet(CMSG_GOSSIP_SELECT_OPTION, 16 + code.size() + 1);
        packet << Npc->GetGUID() << menuId << uint32(0);
        if (!code.empty())
            packet << code;

        Actor->GetSession()->HandleGossipSelectOptionOpcode(packet);
    }

    TestPlayer* Actor = nullptr;
    TestCreature* Npc = nullptr;
    GossipSelectSpyAI* Spy = nullptr;
};
}

TEST_F(GossipSelectChecksTest, CreatureSelectForAnotherMenuIdDoesNotReachAI)
{
    OpenMenu(0);

    SendSelect(TEST_OTHER_MENU_ID);

    EXPECT_EQ(Spy->SelectCount, 0u);
}

TEST_F(GossipSelectChecksTest, UnaffordableBoxMoneyRefusedBeforeAI)
{
    Actor->SetMoney(TEST_BOX_MONEY - 1);
    OpenMenu(TEST_BOX_MONEY);

    SendSelect(TEST_OPEN_MENU_ID);

    EXPECT_EQ(Spy->SelectCount, 0u);
    EXPECT_EQ(GossipSelectPacketCapture::LastBuyError, int32(BUY_ERR_NOT_ENOUGHT_MONEY));
    EXPECT_EQ(GossipSelectPacketCapture::CloseCount, 1u);
    EXPECT_EQ(Actor->GetMoney(), TEST_BOX_MONEY - 1);
}

TEST_F(GossipSelectChecksTest, UnaffordableCodedBoxMoneyRefusedBeforeAI)
{
    Actor->SetMoney(0);
    OpenMenu(TEST_BOX_MONEY, true);

    SendSelect(TEST_OPEN_MENU_ID, "code");

    EXPECT_EQ(Spy->SelectCount, 0u);
    EXPECT_EQ(GossipSelectPacketCapture::LastBuyError, int32(BUY_ERR_NOT_ENOUGHT_MONEY));
    EXPECT_EQ(GossipSelectPacketCapture::CloseCount, 1u);
}

TEST_F(GossipSelectChecksTest, FinalChoiceWithoutNextMenuClosesGossip)
{
    OpenMenu(0);

    SendSelect(TEST_OPEN_MENU_ID);

    EXPECT_EQ(GossipSelectPacketCapture::CloseCount, 1u);
    EXPECT_EQ(GossipSelectPacketCapture::MessageCount, 0u);
}

TEST_F(GossipSelectChecksTest, CodedFinalChoiceWithoutNextMenuClosesGossip)
{
    OpenMenu(0, true);

    SendSelect(TEST_OPEN_MENU_ID, "code");

    EXPECT_EQ(GossipSelectPacketCapture::CloseCount, 1u);
    EXPECT_EQ(GossipSelectPacketCapture::MessageCount, 0u);
}

TEST_F(GossipSelectChecksTest, ScriptSentGossipPageSkipsDefaultMenuAction)
{
    Spy->ReplyTextId = 12345;
    OpenMenu(0, false, TEST_OTHER_MENU_ID);

    SendSelect(TEST_OPEN_MENU_ID);

    EXPECT_EQ(GossipSelectPacketCapture::MessageCount, 1u);
    EXPECT_EQ(GossipSelectPacketCapture::CloseCount, 0u);
}
