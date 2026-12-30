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

#include "CharacterCache.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "IntegrationTestFixture.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SQLOperation.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_MAILBOX_ENTRY = 904215;
constexpr uint32 INITIAL_MONEY      = 1000;
constexpr uint32 MAIL_POSTAGE       = 30;

struct SendMailResultPacket
{
    uint32 MailId = 0;
    uint32 Action = 0;
    uint32 Error  = 0;
};

class MailSendPacketCapture : public ServerScript
{
public:
    MailSendPacketCapture() : ServerScript("MailSendPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_SEND_MAIL_RESULT)
            return;

        WorldPacket copy(packet);
        SendMailResultPacket result;
        copy >> result.MailId >> result.Action >> result.Error;
        Results.push_back(result);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MailSendPacketCapture();
    }

    static void Clear()
    {
        Results.clear();
    }

    inline static MailSendPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<SendMailResultPacket> Results;
};

void DrainCharacterQueue()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class MailSendTextCheckTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        MailSendPacketCapture::EnsureRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterQueue();

        Sender = CreateTestPlayer(9941, "Mailsender");
        Sender->SetName("Mailsender");
        Sender->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Sender->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Sender->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Sender->setTeamId(TEAM_ALLIANCE);
        Sender->SetLevel(80);
        Sender->SetMoney(INITIAL_MONEY);
        Sender->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Sender);

        Receiver = CreateTestPlayer(9942, "Mailreceiver");
        Receiver->SetName("Mailreceiver");
        Receiver->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Receiver->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Receiver->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Receiver->setTeamId(TEAM_ALLIANCE);
        Receiver->SetLevel(80);
        Receiver->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Receiver);

        sCharacterCache->AddCharacterCacheEntry(Receiver->GetGUID(), Receiver->GetSession()->GetAccountId(),
                                                "Mailreceiver", GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);

        Mailbox = CreateTestCreature(9943, TEST_MAILBOX_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Mailbox->SetEntry(TEST_MAILBOX_ENTRY);
        Mailbox->ReplaceAllNpcFlags(NPCFlags(UNIT_NPC_FLAG_MAILBOX));
        Mailbox->Relocate(0.0f, 1.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Mailbox->GetGUID(), Mailbox);

        MailSendPacketCapture::Session = Sender->GetSession();
        MailSendPacketCapture::Clear();
    }

    void TearDown() override
    {
        MailSendPacketCapture::Session = nullptr;
        MailSendPacketCapture::Clear();

        if (Mailbox)
            GetTestMap()->GetObjectsStore().Remove<Creature>(Mailbox->GetGUID());

        if (Receiver)
        {
            sCharacterCache->DeleteCharacterCacheEntry(Receiver->GetGUID(), "Mailreceiver");
            ObjectAccessor::RemoveObject<Player>(Receiver);
        }

        if (Sender)
            ObjectAccessor::RemoveObject<Player>(Sender);

        DrainCharacterQueue();
        IntegrationTestFixture::TearDown();
    }

    WorldPacket SendMailPacket(ObjectGuid mailboxGuid, std::string const& subject, std::string const& body)
    {
        WorldPacket pkt(CMSG_SEND_MAIL);
        pkt << mailboxGuid << std::string("Mailreceiver") << subject << body;
        pkt << uint32(0) << uint32(0) << uint8(0);
        pkt << uint32(0) << uint32(0) << uint64(0) << uint8(0);
        Sender->GetSession()->HandleSendMail(pkt);
        return pkt;
    }

    TestPlayer* Sender = nullptr;
    TestPlayer* Receiver = nullptr;
    TestCreature* Mailbox = nullptr;
};
}

TEST_F(MailSendTextCheckTest, SubjectTextCheckRepliesAndAllowsValidMail)
{
    WorldPacket rejected = SendMailPacket(Mailbox->GetGUID(), "hello| |world", "plain body");

    EXPECT_EQ(rejected.rpos(), rejected.size());
    EXPECT_EQ(Sender->GetMoney(), INITIAL_MONEY);
    EXPECT_EQ(Receiver->GetMailSize(), 0u);
    ASSERT_EQ(MailSendPacketCapture::Results.size(), 1u);
    EXPECT_EQ(MailSendPacketCapture::Results[0].MailId, 0u);
    EXPECT_EQ(MailSendPacketCapture::Results[0].Action, uint32(MAIL_SEND));
    EXPECT_EQ(MailSendPacketCapture::Results[0].Error, uint32(MAIL_ERR_INTERNAL_ERROR));

    MailSendPacketCapture::Clear();
    WorldPacket noMailbox = SendMailPacket(ObjectGuid::Empty, "hello| |world", "plain body");

    EXPECT_EQ(noMailbox.rpos(), noMailbox.size());
    ASSERT_EQ(MailSendPacketCapture::Results.size(), 1u);
    EXPECT_EQ(MailSendPacketCapture::Results[0].MailId, 0u);
    EXPECT_EQ(MailSendPacketCapture::Results[0].Action, uint32(MAIL_SEND));
    EXPECT_EQ(MailSendPacketCapture::Results[0].Error, uint32(MAIL_ERR_INTERNAL_ERROR));

    MailSendPacketCapture::Clear();
    WorldPacket allowed = SendMailPacket(Mailbox->GetGUID(), "a|b||c", "plain body");

    EXPECT_EQ(allowed.rpos(), allowed.size());
    EXPECT_EQ(Sender->GetMoney(), INITIAL_MONEY - MAIL_POSTAGE);
    ASSERT_EQ(MailSendPacketCapture::Results.size(), 1u);
    EXPECT_EQ(MailSendPacketCapture::Results[0].Error, uint32(MAIL_OK));
    ASSERT_EQ(Receiver->GetMailSize(), 1u);
    EXPECT_EQ(Receiver->GetMails().front()->subject, "a|b||c");
    EXPECT_EQ(Receiver->GetMails().front()->body, "plain body");
}

TEST_F(MailSendTextCheckTest, BodyTextCheckRepliesAndAllowsValidMail)
{
    WorldPacket rejected = SendMailPacket(Mailbox->GetGUID(), "plain subject", "hello| |world");

    EXPECT_EQ(rejected.rpos(), rejected.size());
    EXPECT_EQ(Sender->GetMoney(), INITIAL_MONEY);
    EXPECT_EQ(Receiver->GetMailSize(), 0u);
    ASSERT_EQ(MailSendPacketCapture::Results.size(), 1u);
    EXPECT_EQ(MailSendPacketCapture::Results[0].MailId, 0u);
    EXPECT_EQ(MailSendPacketCapture::Results[0].Action, uint32(MAIL_SEND));
    EXPECT_EQ(MailSendPacketCapture::Results[0].Error, uint32(MAIL_ERR_INTERNAL_ERROR));

    MailSendPacketCapture::Clear();
    WorldPacket allowed = SendMailPacket(Mailbox->GetGUID(), "plain subject", "a|b and a||b");

    EXPECT_EQ(allowed.rpos(), allowed.size());
    EXPECT_EQ(Sender->GetMoney(), INITIAL_MONEY - MAIL_POSTAGE);
    ASSERT_EQ(MailSendPacketCapture::Results.size(), 1u);
    EXPECT_EQ(MailSendPacketCapture::Results[0].Error, uint32(MAIL_OK));
    ASSERT_EQ(Receiver->GetMailSize(), 1u);
    EXPECT_EQ(Receiver->GetMails().front()->subject, "plain subject");
    EXPECT_EQ(Receiver->GetMails().front()->body, "a|b and a||b");
}
