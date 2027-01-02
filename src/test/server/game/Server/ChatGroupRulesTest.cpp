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

#include "Chat.h"
#include "Define.h"
#include "Group.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <string>
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session = nullptr;
    uint16 Opcode = 0;
    std::vector<uint8> Body;
};

struct DecodedChat
{
    uint8 ChatType = 0;
    int32 Language = 0;
    ObjectGuid SenderGuid;
    uint32 Unk = 0;
    ObjectGuid TargetGuid;
    std::string Text;
    uint8 ChatTag = 0;
};

class ChatPacketCapture : public ServerScript
{
public:
    ChatPacketCapture() : ServerScript("ChatPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_MESSAGECHAT && opcode != SMSG_GM_MESSAGECHAT
            && opcode != SMSG_CHAT_NOT_IN_PARTY && opcode != SMSG_NOTIFICATION)
            return;

        CapturedPacket entry;
        entry.Session = session;
        entry.Opcode = opcode;
        if (!packet.empty())
            entry.Body.assign(packet.contents(), packet.contents() + packet.size());

        Packets.push_back(std::move(entry));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ChatPacketCapture();
    }

    static std::vector<CapturedPacket> ForSession(WorldSession* session, uint16 opcode)
    {
        std::vector<CapturedPacket> result;
        for (auto const& pkt : Packets)
        {
            if (pkt.Session == session && pkt.Opcode == opcode)
                result.push_back(pkt);
        }

        return result;
    }

    inline static ChatPacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<CapturedPacket> Packets;
};

DecodedChat DecodeGenericChatPacket(CapturedPacket const& pkt)
{
    ByteBuffer buf(pkt.Body.size());
    if (!pkt.Body.empty())
        buf.append(pkt.Body.data(), pkt.Body.size());

    DecodedChat decoded;
    uint32 textLen = 0;
    buf >> decoded.ChatType >> decoded.Language >> decoded.SenderGuid >> decoded.Unk
        >> decoded.TargetGuid >> textLen >> decoded.Text >> decoded.ChatTag;
    EXPECT_EQ(textLen, decoded.Text.size() + 1);
    EXPECT_EQ(buf.rpos(), buf.size());
    return decoded;
}

uint32 DecodeNotInPartyPacket(CapturedPacket const& pkt)
{
    ByteBuffer buf(pkt.Body.size());
    if (!pkt.Body.empty())
        buf.append(pkt.Body.data(), pkt.Body.size());

    uint32 chatType = 0;
    buf >> chatType;
    EXPECT_EQ(buf.rpos(), buf.size());
    return chatType;
}

WorldPacket MakeClientChatPacket(uint32 chatType, uint32 lang, std::string const& text)
{
    WorldPacket pkt(CMSG_MESSAGECHAT, 8 + text.size() + 1);
    pkt << chatType;
    pkt << lang;
    pkt << text;
    return pkt;
}

class TestGroup : public Group
{
public:
    TestGroup(GroupType groupType, Player* leader, bool isBg, bool isBf = false)
    {
        m_groupType = groupType;
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
        if (isBg)
            m_bgGroup = reinterpret_cast<Battleground*>(0x1);

        if (isBf)
            m_bfGroup = reinterpret_cast<Battlefield*>(0x1);
    }

    ~TestGroup()
    {
        for (Player* p : _linkedCurrent)
            p->SetGroup(nullptr);

        for (Player* p : _linkedOriginal)
            p->SetOriginalGroup(nullptr);

        m_bgGroup = nullptr;
        m_bfGroup = nullptr;
    }

    void AddTestMember(Player* player, uint8 subgroup, uint8 flags = 0)
    {
        AddSlot(player, subgroup, flags);
        player->SetGroup(this, int8(subgroup));
        _linkedCurrent.push_back(player);
    }

    // A player whose current group is the one of the battleground
    void AddOriginalMember(Player* player)
    {
        AddSlot(player, 0, 0);
        player->SetOriginalGroup(this, 0);
        _linkedOriginal.push_back(player);
    }

private:
    void AddSlot(Player* player, uint8 subgroup, uint8 flags)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = subgroup;
        slot.flags = flags;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
    }

    std::vector<Player*> _linkedCurrent;
    std::vector<Player*> _linkedOriginal;
};

class ChatGroupRulesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ChatPacketCapture::EnsureRegistered();

        Leader = CreateTestPlayer(1, "Leader");
        Assistant = CreateTestPlayer(2, "Assistant");
        Member = CreateTestPlayer(3, "Member");

        ChatPacketCapture::Packets.clear();
        ChatPacketCapture::Active = true;
    }

    void TearDown() override
    {
        ChatPacketCapture::Active = false;
        ChatPacketCapture::Packets.clear();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Assistant = nullptr;
    TestPlayer* Member = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(ChatGroupRulesTest, BattlegroundRaidLeaderAndAssistantCanSendRaidWarning)
{
    TestGroup bgRaid(GROUPTYPE_BGRAID, Leader, true);
    bgRaid.AddTestMember(Leader, 0);
    bgRaid.AddTestMember(Assistant, 0, MEMBER_FLAG_ASSISTANT);
    bgRaid.AddTestMember(Member, 1);

    WorldPacket leaderPkt = MakeClientChatPacket(CHAT_MSG_RAID_WARNING, LANG_ZOMBIE, "Focus flag carrier");
    Leader->GetSession()->HandleMessagechatOpcode(leaderPkt);

    auto const memberMsgs = ChatPacketCapture::ForSession(Member->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(memberMsgs.size(), 1u);
    DecodedChat const fromLeader = DecodeGenericChatPacket(memberMsgs[0]);
    EXPECT_EQ(fromLeader.ChatType, uint8(CHAT_MSG_RAID_WARNING));
    EXPECT_EQ(fromLeader.SenderGuid, Leader->GetGUID());
    EXPECT_EQ(fromLeader.Text, "Focus flag carrier");

    ChatPacketCapture::Packets.clear();
    WorldPacket assistPkt = MakeClientChatPacket(CHAT_MSG_RAID_WARNING, LANG_ZOMBIE, "Defend base");
    Assistant->GetSession()->HandleMessagechatOpcode(assistPkt);

    auto const leaderMsgs = ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(leaderMsgs.size(), 1u);
    DecodedChat const fromAssist = DecodeGenericChatPacket(leaderMsgs[0]);
    EXPECT_EQ(fromAssist.ChatType, uint8(CHAT_MSG_RAID_WARNING));
    EXPECT_EQ(fromAssist.SenderGuid, Assistant->GetGUID());
    EXPECT_EQ(fromAssist.Text, "Defend base");

    ChatPacketCapture::Packets.clear();
    WorldPacket memberPkt = MakeClientChatPacket(CHAT_MSG_RAID_WARNING, LANG_ZOMBIE, "Denied");
    Member->GetSession()->HandleMessagechatOpcode(memberPkt);

    EXPECT_TRUE(ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_MESSAGECHAT).empty());
}

// The client sends the messages of the battleground leader to the own party as those of a party leader
// cppcheck-suppress syntaxError
TEST_F(ChatGroupRulesTest, BattlegroundLeaderWritesToTheOwnPartyAsMember)
{
    TestGroup party(GROUPTYPE_NORMAL, Member, false);
    party.AddOriginalMember(Member);
    party.AddOriginalMember(Leader);
    TestGroup bgRaid(GROUPTYPE_BGRAID, Leader, true);
    bgRaid.AddTestMember(Leader, 0);
    bgRaid.AddTestMember(Assistant, 0);
    bgRaid.AddTestMember(Member, 0);

    WorldPacket pkt = MakeClientChatPacket(CHAT_MSG_PARTY_LEADER, LANG_ZOMBIE, "Take the flag");
    Leader->GetSession()->HandleMessagechatOpcode(pkt);

    auto const received = ChatPacketCapture::ForSession(Member->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(received.size(), 1u);
    DecodedChat const chat = DecodeGenericChatPacket(received[0]);
    EXPECT_EQ(chat.ChatType, uint8(CHAT_MSG_PARTY));
    EXPECT_EQ(chat.SenderGuid, Leader->GetGUID());
    EXPECT_EQ(chat.Text, "Take the flag");
    EXPECT_TRUE(ChatPacketCapture::ForSession(Assistant->GetSession(), SMSG_MESSAGECHAT).empty());
}

// cppcheck-suppress syntaxError
TEST_F(ChatGroupRulesTest, PartyLeaderKeepsTheMarkInABattleground)
{
    TestGroup party(GROUPTYPE_NORMAL, Member, false);
    party.AddOriginalMember(Member);
    party.AddOriginalMember(Leader);
    TestGroup bgRaid(GROUPTYPE_BGRAID, Leader, true);
    bgRaid.AddTestMember(Leader, 0);
    bgRaid.AddTestMember(Member, 0);

    WorldPacket pkt = MakeClientChatPacket(CHAT_MSG_PARTY, LANG_ZOMBIE, "Follow me");
    Member->GetSession()->HandleMessagechatOpcode(pkt);

    auto const received = ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(received.size(), 1u);
    EXPECT_EQ(DecodeGenericChatPacket(received[0]).ChatType, uint8(CHAT_MSG_PARTY_LEADER));

    // An addon message of the same player stays a party message
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ADDON_CHANNEL)).WillByDefault(testing::Return(true));
    ChatPacketCapture::Packets.clear();
    WorldPacket addonPkt = MakeClientChatPacket(CHAT_MSG_PARTY, uint32(LANG_ADDON), "Prefix\tText");
    Member->GetSession()->HandleMessagechatOpcode(addonPkt);

    auto const addon = ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(addon.size(), 1u);
    EXPECT_EQ(DecodeGenericChatPacket(addon[0]).ChatType, uint8(CHAT_MSG_PARTY));
}

TEST_F(ChatGroupRulesTest, PartyRaidWarningSendsNotInParty)
{
    TestGroup party(GROUPTYPE_NORMAL, Leader, false);
    party.AddTestMember(Leader, 0);
    party.AddTestMember(Member, 0);

    WorldPacket pkt = MakeClientChatPacket(CHAT_MSG_RAID_WARNING, LANG_ZOMBIE, "Party warn");
    Member->GetSession()->HandleMessagechatOpcode(pkt);

    EXPECT_TRUE(ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_MESSAGECHAT).empty());
    auto const notInParty = ChatPacketCapture::ForSession(Member->GetSession(), SMSG_CHAT_NOT_IN_PARTY);
    ASSERT_EQ(notInParty.size(), 1u);
    EXPECT_EQ(DecodeNotInPartyPacket(notInParty[0]), uint32(CHAT_MSG_RAID_WARNING));
}

TEST_F(ChatGroupRulesTest, WhisperToAfkPlayerSendsChatMsgAfk)
{
    Assistant->ToggleAFK();
    Assistant->autoReplyMsg = "Gone fishing";

    Leader->Whisper("Hello", LANG_UNIVERSAL, Assistant);

    auto const replies = ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_MESSAGECHAT);
    bool foundAfk = false;
    for (auto const& pkt : replies)
    {
        DecodedChat const decoded = DecodeGenericChatPacket(pkt);
        EXPECT_NE(decoded.ChatType, uint8(CHAT_MSG_SYSTEM));
        if (decoded.ChatType == uint8(CHAT_MSG_AFK))
        {
            foundAfk = true;
            EXPECT_EQ(decoded.Language, int32(LANG_UNIVERSAL));
            EXPECT_EQ(decoded.SenderGuid, Assistant->GetGUID());
            EXPECT_EQ(decoded.TargetGuid, Leader->GetGUID());
            EXPECT_EQ(decoded.Text, "Gone fishing");
        }
    }

    EXPECT_TRUE(foundAfk);
}

TEST_F(ChatGroupRulesTest, WhisperToDndPlayerSendsChatMsgDnd)
{
    Assistant->ToggleDND();
    Assistant->autoReplyMsg = "In raid";

    Leader->Whisper("Hello", LANG_UNIVERSAL, Assistant);

    auto const replies = ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_MESSAGECHAT);
    bool foundDnd = false;
    for (auto const& pkt : replies)
    {
        DecodedChat const decoded = DecodeGenericChatPacket(pkt);
        EXPECT_NE(decoded.ChatType, uint8(CHAT_MSG_SYSTEM));
        if (decoded.ChatType == uint8(CHAT_MSG_DND))
        {
            foundDnd = true;
            EXPECT_EQ(decoded.Language, int32(LANG_UNIVERSAL));
            EXPECT_EQ(decoded.SenderGuid, Assistant->GetGUID());
            EXPECT_EQ(decoded.TargetGuid, Leader->GetGUID());
            EXPECT_EQ(decoded.Text, "In raid");
        }
    }

    EXPECT_TRUE(foundDnd);
}

TEST_F(ChatGroupRulesTest, AfkInCombatAndLaterEmptyClearDoesNotEnableAfk)
{
    Leader->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    ASSERT_TRUE(Leader->IsInCombat());

    WorldPacket setAfk = MakeClientChatPacket(CHAT_MSG_AFK, LANG_UNIVERSAL, "Away from Keyboard");
    Leader->GetSession()->HandleMessagechatOpcode(setAfk);

    EXPECT_FALSE(Leader->isAFK());
    EXPECT_EQ(ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_NOTIFICATION).size(), 1u);

    Leader->RemoveUnitFlag(UNIT_FLAG_IN_COMBAT);
    ChatPacketCapture::Packets.clear();

    WorldPacket clearAfk = MakeClientChatPacket(CHAT_MSG_AFK, LANG_UNIVERSAL, "");
    Leader->GetSession()->HandleMessagechatOpcode(clearAfk);

    EXPECT_FALSE(Leader->isAFK());
}

TEST_F(ChatGroupRulesTest, AlreadyAfkPlayerCanClearAfkInCombat)
{
    WorldPacket setAfk = MakeClientChatPacket(CHAT_MSG_AFK, LANG_UNIVERSAL, "BRB");
    Leader->GetSession()->HandleMessagechatOpcode(setAfk);
    ASSERT_TRUE(Leader->isAFK());
    EXPECT_EQ(Leader->autoReplyMsg, "BRB");

    Leader->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    WorldPacket clearAfk = MakeClientChatPacket(CHAT_MSG_AFK, LANG_UNIVERSAL, "");
    Leader->GetSession()->HandleMessagechatOpcode(clearAfk);

    EXPECT_FALSE(Leader->isAFK());
}

TEST_F(ChatGroupRulesTest, SoloBattlegroundPartyAndRaidChatSendNotInParty)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ADDON_CHANNEL)).WillByDefault(testing::Return(true));

    TestGroup bgRaid(GROUPTYPE_BGRAID, Leader, true);
    bgRaid.AddTestMember(Leader, 0);
    bgRaid.AddTestMember(Member, 0);

    auto expectNotInParty = [this](TestPlayer* sender, uint32 chatType, uint32 lang, std::string const& text)
    {
        ChatPacketCapture::Packets.clear();
        WorldPacket pkt = MakeClientChatPacket(chatType, lang, text);
        sender->GetSession()->HandleMessagechatOpcode(pkt);

        EXPECT_TRUE(ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_MESSAGECHAT).empty());
        EXPECT_TRUE(ChatPacketCapture::ForSession(Member->GetSession(), SMSG_MESSAGECHAT).empty());
        auto const replies = ChatPacketCapture::ForSession(sender->GetSession(), SMSG_CHAT_NOT_IN_PARTY);
        ASSERT_EQ(replies.size(), 1u);
        EXPECT_EQ(DecodeNotInPartyPacket(replies[0]), chatType);
    };

    expectNotInParty(Member, CHAT_MSG_PARTY, LANG_ZOMBIE, "Solo party");
    expectNotInParty(Leader, CHAT_MSG_PARTY_LEADER, LANG_ZOMBIE, "Solo party leader");
    expectNotInParty(Member, CHAT_MSG_RAID, LANG_ZOMBIE, "Solo raid");
    expectNotInParty(Leader, CHAT_MSG_RAID_LEADER, LANG_ZOMBIE, "Solo raid leader");
    expectNotInParty(Member, CHAT_MSG_PARTY, uint32(LANG_ADDON), "Prefix\tParty");
    expectNotInParty(Member, CHAT_MSG_RAID, uint32(LANG_ADDON), "Prefix\tRaid");
}

TEST_F(ChatGroupRulesTest, BattlegroundPartyMemberRaidChatSendsNotInParty)
{
    TestGroup party(GROUPTYPE_NORMAL, Member, false);
    party.AddOriginalMember(Member);
    party.AddOriginalMember(Assistant);
    TestGroup bgRaid(GROUPTYPE_BGRAID, Leader, true);
    bgRaid.AddTestMember(Leader, 0);
    bgRaid.AddTestMember(Member, 0);
    bgRaid.AddTestMember(Assistant, 0);

    WorldPacket pkt = MakeClientChatPacket(CHAT_MSG_RAID, LANG_ZOMBIE, "Not a raid");
    Member->GetSession()->HandleMessagechatOpcode(pkt);

    EXPECT_TRUE(ChatPacketCapture::ForSession(Assistant->GetSession(), SMSG_MESSAGECHAT).empty());
    EXPECT_TRUE(ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_MESSAGECHAT).empty());
    auto const replies = ChatPacketCapture::ForSession(Member->GetSession(), SMSG_CHAT_NOT_IN_PARTY);
    ASSERT_EQ(replies.size(), 1u);
    EXPECT_EQ(DecodeNotInPartyPacket(replies[0]), uint32(CHAT_MSG_RAID));
}

TEST_F(ChatGroupRulesTest, BattlefieldRaidChatWithPreBattlePartyGoesToBattlefieldRaid)
{
    TestGroup party(GROUPTYPE_NORMAL, Member, false);
    party.AddOriginalMember(Member);
    party.AddOriginalMember(Assistant);
    TestGroup bfRaid(GROUPTYPE_BGRAID, Leader, false, true);
    bfRaid.AddTestMember(Leader, 0);
    bfRaid.AddTestMember(Member, 0);
    bfRaid.AddTestMember(Assistant, 0);

    WorldPacket pkt = MakeClientChatPacket(CHAT_MSG_RAID, LANG_ZOMBIE, "Attack the keep");
    Member->GetSession()->HandleMessagechatOpcode(pkt);

    auto const received = ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(received.size(), 1u);
    DecodedChat const chat = DecodeGenericChatPacket(received[0]);
    EXPECT_EQ(chat.ChatType, uint8(CHAT_MSG_RAID));
    EXPECT_EQ(chat.SenderGuid, Member->GetGUID());
    EXPECT_EQ(chat.Text, "Attack the keep");
    EXPECT_TRUE(ChatPacketCapture::ForSession(Member->GetSession(), SMSG_CHAT_NOT_IN_PARTY).empty());
}

TEST_F(ChatGroupRulesTest, EscapedPipeZeroInChatMessageArrives)
{
    WorldPacket sayPkt = MakeClientChatPacket(CHAT_MSG_SAY, LANG_ZOMBIE, "HP 100||0");
    Leader->GetSession()->HandleMessagechatOpcode(sayPkt);

    auto const sayMsgs = ChatPacketCapture::ForSession(Leader->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(sayMsgs.size(), 1u);
    DecodedChat const say = DecodeGenericChatPacket(sayMsgs[0]);
    EXPECT_EQ(say.ChatType, uint8(CHAT_MSG_SAY));
    EXPECT_EQ(say.Text, "HP 100||0");

    WorldPacket afkPkt = MakeClientChatPacket(CHAT_MSG_AFK, LANG_UNIVERSAL, "Away 1||0");
    Leader->GetSession()->HandleMessagechatOpcode(afkPkt);

    EXPECT_TRUE(Leader->isAFK());
    EXPECT_EQ(Leader->autoReplyMsg, "Away 1||0");
}
