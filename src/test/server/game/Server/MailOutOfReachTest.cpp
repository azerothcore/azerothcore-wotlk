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

#include "Creature.h"
#include "Define.h"
#include "IntegrationTestFixture.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_MAILBOX_ENTRY = 904218;

struct MailResultPacket
{
    uint32 MailId = 0;
    uint32 Action = 0;
    uint32 Error  = 0;
};

class MailOutOfReachPacketCapture : public ServerScript
{
public:
    MailOutOfReachPacketCapture() : ServerScript("MailOutOfReachPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_SEND_MAIL_RESULT)
            return;

        WorldPacket copy(packet);
        MailResultPacket result;
        copy >> result.MailId >> result.Action >> result.Error;
        EXPECT_EQ(copy.rpos(), copy.size());
        Results.push_back(result);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MailOutOfReachPacketCapture();
    }

    static void Clear()
    {
        Results.clear();
    }

    inline static MailOutOfReachPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<MailResultPacket> Results;
};

class MailOutOfReachTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        MailOutOfReachPacketCapture::EnsureRegistered();

        Sender = CreateTestPlayer(9971, "Mailreach");
        Sender->SetName("Mailreach");
        Sender->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Sender->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Sender->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Sender->setTeamId(TEAM_ALLIANCE);
        Sender->SetLevel(80);
        Sender->SetMoney(1000);
        Sender->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Sender);

        Mailbox = CreateTestCreature(9972, TEST_MAILBOX_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Mailbox->SetEntry(TEST_MAILBOX_ENTRY);
        Mailbox->ReplaceAllNpcFlags(NPCFlags(UNIT_NPC_FLAG_MAILBOX));
        Mailbox->Relocate(100.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Mailbox->GetGUID(), Mailbox);

        MailOutOfReachPacketCapture::Session = Sender->GetSession();
        MailOutOfReachPacketCapture::Clear();
    }

    void TearDown() override
    {
        MailOutOfReachPacketCapture::Session = nullptr;
        MailOutOfReachPacketCapture::Clear();

        if (Mailbox)
            GetTestMap()->GetObjectsStore().Remove<Creature>(Mailbox->GetGUID());

        if (Sender)
            ObjectAccessor::RemoveObject<Player>(Sender);

        IntegrationTestFixture::TearDown();
    }

    void ExpectSingleError(uint32 expectedMailId, MailResponseType expectedAction,
        MailResponseResult expectedError = MAIL_ERR_INTERNAL_ERROR)
    {
        ASSERT_EQ(MailOutOfReachPacketCapture::Results.size(), 1u);
        EXPECT_EQ(MailOutOfReachPacketCapture::Results[0].MailId, expectedMailId);
        EXPECT_EQ(MailOutOfReachPacketCapture::Results[0].Action, uint32(expectedAction));
        EXPECT_EQ(MailOutOfReachPacketCapture::Results[0].Error, uint32(expectedError));
        MailOutOfReachPacketCapture::Clear();
    }

    TestPlayer* Sender = nullptr;
    TestCreature* Mailbox = nullptr;
};
}

TEST_F(MailOutOfReachTest, OutOfReachMailboxRepliesForPendingHandlersOnly)
{
    ObjectGuid const mailboxGuid = Mailbox->GetGUID();

    // Every mail exists and could be used at a mailbox in reach.
    for (uint32 mailId = 42; mailId <= 47; ++mailId)
    {
        Mail* mail = new Mail();
        mail->messageID = mailId;
        mail->messageType = MAIL_NORMAL;
        mail->sender = 1;
        mail->receiver = Sender->GetGUID().GetCounter();
        mail->body = "Body";
        mail->money = 100;
        mail->state = MAIL_STATE_UNCHANGED;
        mail->AddItem(100, 1);
        Sender->AddMail(mail);
    }

    {
        WorldPacket pkt(CMSG_GET_MAIL_LIST);
        pkt << mailboxGuid;
        Sender->GetSession()->HandleGetMailList(pkt);
        ExpectSingleError(0, MAIL_SEND);
    }

    {
        WorldPacket pkt(CMSG_SEND_MAIL);
        pkt << mailboxGuid << std::string("Recipient") << std::string("Subject") << std::string("Body");
        pkt << uint32(0) << uint32(0) << uint8(0);
        pkt << uint32(0) << uint32(0) << uint64(0) << uint8(0);
        Sender->GetSession()->HandleSendMail(pkt);
        ExpectSingleError(0, MAIL_SEND);
    }

    {
        WorldPacket pkt(CMSG_MAIL_TAKE_MONEY);
        pkt << mailboxGuid << uint32(42);
        Sender->GetSession()->HandleMailTakeMoney(pkt);
        ExpectSingleError(42, MAIL_MONEY_TAKEN);
    }

    {
        WorldPacket pkt(CMSG_MAIL_TAKE_ITEM);
        pkt << mailboxGuid << uint32(43) << uint32(100);
        Sender->GetSession()->HandleMailTakeItem(pkt);
        ExpectSingleError(43, MAIL_ITEM_TAKEN);
    }

    {
        WorldPacket pkt(CMSG_MAIL_RETURN_TO_SENDER);
        pkt << mailboxGuid << uint32(44) << uint64(0);
        Sender->GetSession()->HandleMailReturnToSender(pkt);
        ExpectSingleError(44, MAIL_RETURNED_TO_SENDER);
    }

    {
        WorldPacket pkt(CMSG_MAIL_DELETE);
        pkt << mailboxGuid << uint32(45) << uint32(0);
        Sender->GetSession()->HandleMailDelete(pkt);
        ExpectSingleError(45, MAIL_DELETED);
    }

    {
        WorldPacket pkt(CMSG_MAIL_CREATE_TEXT_ITEM);
        pkt << mailboxGuid << uint32(46);
        Sender->GetSession()->HandleMailCreateTextItem(pkt);
        ExpectSingleError(46, MAIL_MADE_PERMANENT);
    }

    {
        WorldPacket pkt(CMSG_MAIL_MARK_AS_READ);
        pkt << mailboxGuid << uint32(47);
        Sender->GetSession()->HandleMailMarkAsRead(pkt);
        EXPECT_TRUE(MailOutOfReachPacketCapture::Results.empty());
    }

    EXPECT_EQ(Sender->GetMoney(), 1000u);
    for (uint32 mailId = 42; mailId <= 47; ++mailId)
    {
        Mail const* mail = Sender->GetMail(mailId);
        ASSERT_NE(mail, nullptr);
        EXPECT_EQ(mail->state, MAIL_STATE_UNCHANGED);
        EXPECT_EQ(mail->money, 100u);
        EXPECT_EQ(mail->items.size(), 1u);
    }
}

TEST_F(MailOutOfReachTest, SendMailBelowLevelRequirementRepliesWithError)
{
    Mailbox->Relocate(0.0f, 1.0f, 0.0f, 0.0f);
    Sender->SetLevel(1);
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAIL_LEVEL_REQ)).WillByDefault(testing::Return(10));

    WorldPacket pkt(CMSG_SEND_MAIL);
    pkt << Mailbox->GetGUID() << std::string("Recipient") << std::string("Subject") << std::string("Body");
    pkt << uint32(0) << uint32(0) << uint8(0);
    pkt << uint32(0) << uint32(0) << uint64(0) << uint8(0);
    Sender->GetSession()->HandleSendMail(pkt);

    ExpectSingleError(0, MAIL_SEND, MAIL_ERR_NO_MESSAGE);
}
