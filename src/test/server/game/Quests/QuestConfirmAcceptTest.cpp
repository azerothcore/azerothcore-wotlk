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
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "QuestDef.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <string>
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

class QuestConfirmAcceptCapture : public ServerScript
{
public:
    QuestConfirmAcceptCapture() : ServerScript("QuestConfirmAcceptCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Capturing && packet.GetOpcode() == SMSG_QUEST_CONFIRM_ACCEPT)
            Sent.push_back(CapturedPacket{ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new QuestConfirmAcceptCapture();
    }

    inline static QuestConfirmAcceptCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr uint32 TEST_QUEST_ID = 990022;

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

class QuestConfirmAcceptTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        QuestConfirmAcceptCapture::EnsureRegistered();

        Sharer = CreateTestPlayer(9221, "QuestSharer");
        Receiver = CreateTestPlayer(9222, "QuestReceiver");

        sObjectMgr->AddQuestLocaleForTest(TEST_QUEST_ID, LOCALE_deDE, "Pr\xC3\xBC""fung des Sees");

        QuestConfirmAcceptCapture::Sent.clear();
        QuestConfirmAcceptCapture::Capturing = true;
    }

    void TearDown() override
    {
        QuestConfirmAcceptCapture::Capturing = false;
        QuestConfirmAcceptCapture::Sent.clear();
        sObjectMgr->RemoveQuestLocaleForTest(TEST_QUEST_ID);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Sharer = nullptr;
    TestPlayer* Receiver = nullptr;
};
}

// The client displays the title string from SMSG_QUEST_CONFIRM_ACCEPT verbatim in the confirmation popup
TEST_F(QuestConfirmAcceptTest, SendsLocalizedTitleForNonEnglishSession)
{
    Receiver->GetSession()->SetSessionDbLocaleIndex(LOCALE_deDE);
    TestQuest quest(TEST_QUEST_ID, "Trial of the Lake");

    Sharer->SendQuestConfirmAccept(&quest, Receiver);

    ASSERT_EQ(QuestConfirmAcceptCapture::Sent.size(), 1u);
    EXPECT_EQ(QuestConfirmAcceptCapture::Sent[0].Session, Receiver->GetSession());

    WorldPacket packet(QuestConfirmAcceptCapture::Sent[0].Packet);
    uint32 questId = 0;
    std::string title;
    ObjectGuid sharerGuid;
    packet >> questId >> title >> sharerGuid;

    EXPECT_EQ(questId, TEST_QUEST_ID);
    EXPECT_EQ(title, "Pr\xC3\xBC""fung des Sees");
    EXPECT_EQ(sharerGuid, Sharer->GetGUID());
    EXPECT_EQ(packet.rpos(), packet.size());
}

TEST_F(QuestConfirmAcceptTest, FallsBackToEnglishTitleWhenLocaleMissing)
{
    Receiver->GetSession()->SetSessionDbLocaleIndex(LOCALE_frFR);
    TestQuest quest(TEST_QUEST_ID, "Trial of the Lake");

    Sharer->SendQuestConfirmAccept(&quest, Receiver);

    ASSERT_EQ(QuestConfirmAcceptCapture::Sent.size(), 1u);
    EXPECT_EQ(QuestConfirmAcceptCapture::Sent[0].Session, Receiver->GetSession());

    WorldPacket packet(QuestConfirmAcceptCapture::Sent[0].Packet);
    uint32 questId = 0;
    std::string title;
    ObjectGuid sharerGuid;
    packet >> questId >> title >> sharerGuid;

    EXPECT_EQ(questId, TEST_QUEST_ID);
    EXPECT_EQ(title, "Trial of the Lake");
    EXPECT_EQ(sharerGuid, Sharer->GetGUID());
    EXPECT_EQ(packet.rpos(), packet.size());
}

TEST_F(QuestConfirmAcceptTest, SendsEnglishTitleForEnglishSession)
{
    Receiver->GetSession()->SetSessionDbLocaleIndex(LOCALE_enUS);
    TestQuest quest(TEST_QUEST_ID, "Trial of the Lake");

    Sharer->SendQuestConfirmAccept(&quest, Receiver);

    ASSERT_EQ(QuestConfirmAcceptCapture::Sent.size(), 1u);

    WorldPacket packet(QuestConfirmAcceptCapture::Sent[0].Packet);
    uint32 questId = 0;
    std::string title;
    ObjectGuid sharerGuid;
    packet >> questId >> title >> sharerGuid;

    EXPECT_EQ(questId, TEST_QUEST_ID);
    EXPECT_EQ(title, "Trial of the Lake");
    EXPECT_EQ(sharerGuid, Sharer->GetGUID());
    EXPECT_EQ(packet.rpos(), packet.size());
}

TEST_F(QuestConfirmAcceptTest, NullReceiverSendsNothing)
{
    TestQuest quest(TEST_QUEST_ID, "Trial of the Lake");

    Sharer->SendQuestConfirmAccept(&quest, nullptr);

    EXPECT_TRUE(QuestConfirmAcceptCapture::Sent.empty());
}
