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
#include "GameTime.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SQLOperation.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <ctime>
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_MAILBOX_ENTRY = 904216;
constexpr uint32 INITIAL_MONEY      = 1000;

struct NextMailSenderInfo
{
    ObjectGuid PlayerGuid;
    uint32 SenderEntry = 0;
    uint32 MessageType = 0;
    uint32 Stationery = 0;
    float TimeLeft = 0.0f;
};

struct NextMailTimePacket
{
    float NextTime = 0.0f;
    uint32 Count = 0;
    std::vector<NextMailSenderInfo> Senders;
};

class MailUnreadPacketCapture : public ServerScript
{
public:
    MailUnreadPacketCapture() : ServerScript("MailUnreadPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != MSG_QUERY_NEXT_MAIL_TIME)
            return;

        WorldPacket copy(packet);
        NextMailTimePacket parsed;
        copy >> parsed.NextTime >> parsed.Count;
        for (uint32 i = 0; i < parsed.Count; ++i)
        {
            NextMailSenderInfo info;
            copy >> info.PlayerGuid >> info.SenderEntry >> info.MessageType >> info.Stationery >> info.TimeLeft;
            parsed.Senders.push_back(info);
        }
        NextMailResponses.push_back(parsed);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MailUnreadPacketCapture();
    }

    static void Clear()
    {
        NextMailResponses.clear();
    }

    inline static MailUnreadPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<NextMailTimePacket> NextMailResponses;
};

void DrainCharacterQueue()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class MailUnreadAndFlagsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        MailUnreadPacketCapture::EnsureRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterQueue();

        Sender = CreateTestPlayer(9961, "Unreadsender");
        Sender->SetName("Unreadsender");
        Sender->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Sender->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Sender->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Sender->setTeamId(TEAM_ALLIANCE);
        Sender->SetLevel(80);
        Sender->SetMoney(INITIAL_MONEY);
        Sender->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Sender);

        Receiver = CreateTestPlayer(9962, "Unreadrecv");
        Receiver->SetName("Unreadrecv");
        Receiver->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Receiver->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Receiver->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Receiver->setTeamId(TEAM_ALLIANCE);
        Receiver->SetLevel(80);
        Receiver->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Receiver);

        sCharacterCache->AddCharacterCacheEntry(Sender->GetGUID(), Sender->GetSession()->GetAccountId(),
                                                "Unreadsender", GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);
        sCharacterCache->AddCharacterCacheEntry(Receiver->GetGUID(), Receiver->GetSession()->GetAccountId(),
                                                "Unreadrecv", GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);

        Mailbox = CreateTestCreature(9963, TEST_MAILBOX_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Mailbox->SetEntry(TEST_MAILBOX_ENTRY);
        Mailbox->ReplaceAllNpcFlags(NPCFlags(UNIT_NPC_FLAG_MAILBOX));
        Mailbox->Relocate(0.0f, 1.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Mailbox->GetGUID(), Mailbox);

        MailUnreadPacketCapture::Session = Receiver->GetSession();
        MailUnreadPacketCapture::Clear();
    }

    void TearDown() override
    {
        MailUnreadPacketCapture::Session = nullptr;
        MailUnreadPacketCapture::Clear();

        if (Mailbox)
            GetTestMap()->GetObjectsStore().Remove<Creature>(Mailbox->GetGUID());

        if (Receiver)
        {
            sCharacterCache->DeleteCharacterCacheEntry(Receiver->GetGUID(), "Unreadrecv");
            ObjectAccessor::RemoveObject<Player>(Receiver);
        }

        if (Sender)
        {
            sCharacterCache->DeleteCharacterCacheEntry(Sender->GetGUID(), "Unreadsender");
            ObjectAccessor::RemoveObject<Player>(Sender);
        }

        DrainCharacterQueue();
        IntegrationTestFixture::TearDown();
    }

    void AddUnreadMail(Player* target, uint32 mailId, uint8 messageType, uint32 senderId, uint32 money = 0)
    {
        time_t const now = GameTime::GetGameTime().count();
        Mail* m = new Mail();
        m->messageID = mailId;
        m->messageType = messageType;
        m->stationery = messageType == MAIL_AUCTION ? MAIL_STATIONERY_AUCTION : MAIL_STATIONERY_DEFAULT;
        m->mailTemplateId = 0;
        m->sender = senderId;
        m->receiver = target->GetGUID().GetCounter();
        m->subject = "Test";
        m->body = "";
        m->expire_time = now + 30 * DAY;
        m->deliver_time = now - 10;
        m->money = money;
        m->COD = 0;
        m->checked = MAIL_CHECK_MASK_NONE;
        m->state = MAIL_STATE_UNCHANGED;
        target->AddMail(m);
        ++target->unReadMails;
    }

    NextMailTimePacket QueryNextMailTime(Player* target)
    {
        MailUnreadPacketCapture::Clear();
        WorldPacket pkt(MSG_QUERY_NEXT_MAIL_TIME);
        target->GetSession()->HandleQueryNextMailTime(pkt);
        EXPECT_EQ(MailUnreadPacketCapture::NextMailResponses.size(), 1u);
        return MailUnreadPacketCapture::NextMailResponses.front();
    }

    TestPlayer* Sender = nullptr;
    TestPlayer* Receiver = nullptr;
    TestCreature* Mailbox = nullptr;
};
}

TEST_F(MailUnreadAndFlagsTest, DeleteUnreadMailDecrementsUnreadAndSkipsDeletedInQueryAndRefresh)
{
    AddUnreadMail(Receiver, 8001, MAIL_NORMAL, 1001);
    AddUnreadMail(Receiver, 8002, MAIL_NORMAL, 1002);
    ASSERT_EQ(Receiver->unReadMails, 2u);

    WorldPacket delFirst(CMSG_MAIL_DELETE);
    delFirst << Mailbox->GetGUID() << uint32(8001) << uint32(0);
    Receiver->GetSession()->HandleMailDelete(delFirst);

    EXPECT_EQ(Receiver->unReadMails, 1u);

    NextMailTimePacket afterFirst = QueryNextMailTime(Receiver);
    EXPECT_FLOAT_EQ(afterFirst.NextTime, 0.0f);
    ASSERT_EQ(afterFirst.Count, 1u);
    ASSERT_EQ(afterFirst.Senders.size(), 1u);
    EXPECT_EQ(afterFirst.Senders[0].PlayerGuid, ObjectGuid::Create<HighGuid::Player>(1002));

    Receiver->UpdateNextMailTimeAndUnreads();
    EXPECT_EQ(Receiver->unReadMails, 1u);

    WorldPacket delSecond(CMSG_MAIL_DELETE);
    delSecond << Mailbox->GetGUID() << uint32(8002) << uint32(0);
    Receiver->GetSession()->HandleMailDelete(delSecond);

    EXPECT_EQ(Receiver->unReadMails, 0u);

    NextMailTimePacket afterSecond = QueryNextMailTime(Receiver);
    EXPECT_LT(afterSecond.NextTime, 0.0f);
    EXPECT_EQ(afterSecond.Count, 0u);
}

TEST_F(MailUnreadAndFlagsTest, ReturnUnreadMailDecrementsUnreadAndClearsPendingMail)
{
    AddUnreadMail(Receiver, 8010, MAIL_NORMAL, Sender->GetGUID().GetCounter(), 500);
    ASSERT_EQ(Receiver->unReadMails, 1u);

    WorldPacket retPkt(CMSG_MAIL_RETURN_TO_SENDER);
    retPkt << Mailbox->GetGUID() << uint32(8010) << uint64(Sender->GetGUID().GetRawValue());
    Receiver->GetSession()->HandleMailReturnToSender(retPkt);

    EXPECT_EQ(Receiver->unReadMails, 0u);

    NextMailTimePacket resp = QueryNextMailTime(Receiver);
    EXPECT_LT(resp.NextTime, 0.0f);
    EXPECT_EQ(resp.Count, 0u);
}

TEST_F(MailUnreadAndFlagsTest, QueryNextMailTimeDeduplicatesSendersByMessageTypeAndId)
{
    AddUnreadMail(Receiver, 8020, MAIL_NORMAL, 2);
    AddUnreadMail(Receiver, 8021, MAIL_AUCTION, 2);
    ASSERT_EQ(Receiver->unReadMails, 2u);

    NextMailTimePacket resp = QueryNextMailTime(Receiver);
    EXPECT_FLOAT_EQ(resp.NextTime, 0.0f);
    ASSERT_EQ(resp.Count, 2u);
    ASSERT_EQ(resp.Senders.size(), 2u);
    EXPECT_NE(resp.Senders[0].MessageType, resp.Senders[1].MessageType);
}

TEST_F(MailUnreadAndFlagsTest, QueryNextMailTimeClearsStaleUnreadWhenMailExpired)
{
    AddUnreadMail(Receiver, 8030, MAIL_NORMAL, 1003);
    Receiver->GetMails().front()->expire_time = GameTime::GetGameTime().count() - 60;
    ASSERT_EQ(Receiver->unReadMails, 1u);

    NextMailTimePacket resp = QueryNextMailTime(Receiver);
    EXPECT_LT(resp.NextTime, 0.0f);
    EXPECT_EQ(resp.Count, 0u);
    EXPECT_EQ(Receiver->unReadMails, 0u);
}

TEST_F(MailUnreadAndFlagsTest, BodylessPlayerMailDoesNotSetCopiedFlag)
{
    WorldPacket pkt(CMSG_SEND_MAIL);
    pkt << Mailbox->GetGUID() << std::string("Unreadrecv") << std::string("Quick note") << std::string("");
    pkt << uint32(MAIL_STATIONERY_DEFAULT) << uint32(0) << uint8(0);
    pkt << uint32(0) << uint32(0) << uint64(0) << uint8(0);
    Sender->GetSession()->HandleSendMail(pkt);

    ASSERT_EQ(Receiver->GetMailSize(), 1u);
    Mail const* mail = Receiver->GetMails().front();
    ASSERT_NE(mail, nullptr);
    EXPECT_EQ(mail->checked, uint32(MAIL_CHECK_MASK_NONE));
    EXPECT_EQ(mail->checked & MAIL_CHECK_MASK_COPIED, 0u);
}
