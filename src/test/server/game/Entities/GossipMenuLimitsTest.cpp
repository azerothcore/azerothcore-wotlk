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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field clashes with them
#include "Define.h"
#include "Field.h"
#include "GossipDef.h"
#include "NPCHandler.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptDefines/ServerScript.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr uint32 TEST_MENU_ID = 9095;
constexpr uint32 TEST_QUEST_BASE_ID = 99400;

class GossipLimitTestQuest : public Quest
{
public:
    explicit GossipLimitTestQuest(uint32 id) : Quest(EmptyFields())
    {
        Id = id;
        Method = 2;
        Title = "Quest " + std::to_string(id);
    }

private:
    static ::Field* EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields.data();
    }
};

class GossipMenuPacketCapture : public ServerScript
{
public:
    GossipMenuPacketCapture() : ServerScript("GossipMenuLimitsPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_GOSSIP_MESSAGE || opcode == SMSG_QUESTGIVER_QUEST_LIST)
            Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GossipMenuPacketCapture();
    }

    static void Arm(WorldSession* session)
    {
        Session = session;
        Sent.clear();
    }

    static void Disarm()
    {
        Session = nullptr;
        Sent.clear();
    }

    inline static GossipMenuPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

struct GossipMessageView
{
    uint32 OptionCount = 0;
    uint32 QuestCount = 0;
    std::vector<uint8> OptionIcons;
};

GossipMessageView ReadGossipMessage(WorldPacket packet)
{
    GossipMessageView view;
    ObjectGuid guid;
    uint32 menuId = 0;
    uint32 titleTextId = 0;
    packet >> guid >> menuId >> titleTextId >> view.OptionCount;

    for (uint32 i = 0; i < view.OptionCount; ++i)
    {
        uint32 id = 0;
        uint8 icon = 0;
        uint8 coded = 0;
        uint32 boxMoney = 0;
        std::string message;
        std::string boxMessage;
        packet >> id >> icon >> coded >> boxMoney >> message >> boxMessage;
        view.OptionIcons.push_back(icon);
    }

    packet >> view.QuestCount;
    return view;
}

uint8 ReadQuestListCount(WorldPacket packet)
{
    ObjectGuid guid;
    std::string title;
    uint32 delay = 0;
    uint32 emote = 0;
    uint8 count = 0;
    packet >> guid >> title >> delay >> emote >> count;
    return count;
}

class GossipMenuLimitsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GossipMenuPacketCapture::EnsureRegistered();
        Actor = CreateTestPlayer(9911, "GossipLimit");
        GossipMenuPacketCapture::Arm(Actor->GetSession());
    }

    void TearDown() override
    {
        GossipMenuPacketCapture::Disarm();
        for (auto const& quest : Quests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());

        Quests.clear();
        IntegrationTestFixture::TearDown();
    }

    void RegisterQuests(uint32 count)
    {
        for (uint32 i = 0; i < count; ++i)
        {
            Quests.push_back(std::make_unique<GossipLimitTestQuest>(TEST_QUEST_BASE_ID + i));
            sObjectMgr->AddQuestTemplateForTest(Quests.back().get());
        }
    }

    TestPlayer* Actor = nullptr;
    std::vector<std::unique_ptr<GossipLimitTestQuest>> Quests;
};
}

TEST_F(GossipMenuLimitsTest, Rejects33rdGossipOptionAndAllowsReplacingExisting)
{
    GossipMenu& menu = Actor->PlayerTalkClass->GetGossipMenu();
    menu.SetMenuId(TEST_MENU_ID);

    for (uint32 i = 0; i < GOSSIP_MAX_MENU_ITEMS; ++i)
    {
        menu.AddMenuItem(int32(i), GOSSIP_ICON_CHAT, "Opt " + std::to_string(i), 1, i, "", 0);
        menu.AddGossipMenuItemData(i, 100 + i, 0);
    }

    // Replacing an existing entry while full must still succeed
    menu.AddMenuItem(5, GOSSIP_ICON_VENDOR, "Updated", 2, 55, "", 0);
    menu.AddGossipMenuItemData(5, 500, 0);

    GossipMenuItem const* replaced = menu.GetItem(5);
    ASSERT_NE(replaced, nullptr);
    EXPECT_EQ(replaced->MenuItemIcon, uint8(GOSSIP_ICON_VENDOR));
    EXPECT_EQ(replaced->Message, "Updated");
    EXPECT_EQ(menu.GetMenuItemSender(5), 2u);
    EXPECT_EQ(menu.GetMenuItemAction(5), 55u);
    ASSERT_NE(menu.GetItemData(5), nullptr);
    EXPECT_EQ(menu.GetItemData(5)->GossipActionMenuId, 500u);
    EXPECT_EQ(menu.GetMenuItemCount(), uint32(GOSSIP_MAX_MENU_ITEMS));

    // A 33rd option with an explicit id is not added, and follow-up lookups stay empty
    constexpr uint32 overflowId = GOSSIP_MAX_MENU_ITEMS;
    menu.AddMenuItem(int32(overflowId), GOSSIP_ICON_CHAT, "Overflow", 9, 99, "", 0, true);

    EXPECT_EQ(menu.GetMenuItemCount(), uint32(GOSSIP_MAX_MENU_ITEMS));
    EXPECT_EQ(menu.GetItem(overflowId), nullptr);
    EXPECT_EQ(menu.GetMenuItemSender(overflowId), 0u);
    EXPECT_EQ(menu.GetMenuItemAction(overflowId), 0u);
    EXPECT_FALSE(menu.IsMenuItemCoded(overflowId));

    Actor->PlayerTalkClass->SendGossipMenu(1, ObjectGuid::Empty);
    ASSERT_EQ(GossipMenuPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(ReadGossipMessage(GossipMenuPacketCapture::Sent[0]).OptionCount, uint32(GOSSIP_MAX_MENU_ITEMS));

    // A 33rd option with an auto-assigned id (-1) is also not added
    menu.ClearMenu();
    for (uint32 i = 0; i < GOSSIP_MAX_MENU_ITEMS + 1; ++i)
        menu.AddMenuItem(-1, GOSSIP_ICON_CHAT, "Auto " + std::to_string(i), 1, i, "", 0);

    EXPECT_EQ(menu.GetMenuItemCount(), uint32(GOSSIP_MAX_MENU_ITEMS));
    EXPECT_EQ(menu.GetItem(GOSSIP_MAX_MENU_ITEMS), nullptr);
}

TEST_F(GossipMenuLimitsTest, Rejects33rdQuestMenuItem)
{
    RegisterQuests(GOSSIP_MAX_MENU_ITEMS + 1);

    QuestMenu& questMenu = Actor->PlayerTalkClass->GetQuestMenu();
    for (uint32 i = 0; i < GOSSIP_MAX_MENU_ITEMS + 1; ++i)
        questMenu.AddMenuItem(TEST_QUEST_BASE_ID + i, 2);

    EXPECT_EQ(questMenu.GetMenuItemCount(), uint8(GOSSIP_MAX_MENU_ITEMS));
    EXPECT_TRUE(questMenu.HasItem(TEST_QUEST_BASE_ID + GOSSIP_MAX_MENU_ITEMS - 1));
    EXPECT_FALSE(questMenu.HasItem(TEST_QUEST_BASE_ID + GOSSIP_MAX_MENU_ITEMS));

    Actor->PlayerTalkClass->SendGossipMenu(1, ObjectGuid::Empty);
    QEmote emote{ 0, 0 };
    Actor->PlayerTalkClass->SendQuestGiverQuestList(emote, "Quests", ObjectGuid::Empty);

    ASSERT_EQ(GossipMenuPacketCapture::Sent.size(), 2u);
    EXPECT_EQ(ReadGossipMessage(GossipMenuPacketCapture::Sent[0]).QuestCount, uint32(GOSSIP_MAX_MENU_ITEMS));
    EXPECT_EQ(ReadQuestListCount(GossipMenuPacketCapture::Sent[1]), uint8(GOSSIP_MAX_MENU_ITEMS));
}

TEST_F(GossipMenuLimitsTest, ReplacesUnknownGossipIconsWithChatIcon)
{
    GossipMenu& menu = Actor->PlayerTalkClass->GetGossipMenu();
    menu.SetMenuId(TEST_MENU_ID);

    menu.AddMenuItem(0, GOSSIP_ICON_UNK_14, "Icon 14", 1, 0, "", 0);
    menu.AddMenuItem(1, GOSSIP_ICON_UNK_15, "Icon 15", 1, 1, "", 0);
    menu.AddMenuItem(2, GOSSIP_ICON_MAX, "Icon 21", 1, 2, "", 0);
    menu.AddMenuItem(3, 255, "Icon 255", 1, 3, "", 0);
    menu.AddMenuItem(4, GOSSIP_ICON_CHAT_13, "Icon 13", 1, 4, "", 0);
    menu.AddMenuItem(5, GOSSIP_ICON_CHAT_16, "Icon 16", 1, 5, "", 0);
    menu.AddMenuItem(6, GOSSIP_ICON_CHAT_20, "Icon 20", 1, 6, "", 0);
    menu.AddMenuItem(7, GOSSIP_ICON_VENDOR, "Icon 1", 1, 7, "", 0);

    for (uint32 id = 0; id < 4; ++id)
    {
        GossipMenuItem const* item = menu.GetItem(id);
        ASSERT_NE(item, nullptr);
        EXPECT_EQ(item->MenuItemIcon, uint8(GOSSIP_ICON_CHAT));
    }

    EXPECT_EQ(menu.GetItem(4)->MenuItemIcon, uint8(GOSSIP_ICON_CHAT_13));
    EXPECT_EQ(menu.GetItem(5)->MenuItemIcon, uint8(GOSSIP_ICON_CHAT_16));
    EXPECT_EQ(menu.GetItem(6)->MenuItemIcon, uint8(GOSSIP_ICON_CHAT_20));
    EXPECT_EQ(menu.GetItem(7)->MenuItemIcon, uint8(GOSSIP_ICON_VENDOR));

    Actor->PlayerTalkClass->SendGossipMenu(1, ObjectGuid::Empty);
    ASSERT_EQ(GossipMenuPacketCapture::Sent.size(), 1u);

    GossipMessageView view = ReadGossipMessage(GossipMenuPacketCapture::Sent[0]);
    ASSERT_EQ(view.OptionIcons.size(), 8u);
    EXPECT_EQ(view.OptionIcons[0], uint8(GOSSIP_ICON_CHAT));
    EXPECT_EQ(view.OptionIcons[1], uint8(GOSSIP_ICON_CHAT));
    EXPECT_EQ(view.OptionIcons[2], uint8(GOSSIP_ICON_CHAT));
    EXPECT_EQ(view.OptionIcons[3], uint8(GOSSIP_ICON_CHAT));
    EXPECT_EQ(view.OptionIcons[4], uint8(GOSSIP_ICON_CHAT_13));
    EXPECT_EQ(view.OptionIcons[5], uint8(GOSSIP_ICON_CHAT_16));
    EXPECT_EQ(view.OptionIcons[6], uint8(GOSSIP_ICON_CHAT_20));
    EXPECT_EQ(view.OptionIcons[7], uint8(GOSSIP_ICON_VENDOR));
}
