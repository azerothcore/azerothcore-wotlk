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

#include "DatabaseEnv.h"
#include "Guild.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include <string>
#include <string_view>
#include <vector>

namespace
{
class WithdrawMoneyHookCapture : public GuildScript
{
public:
    struct Call
    {
        uint32 Amount;
        bool IsRepair;
    };

    WithdrawMoneyHookCapture()
        : GuildScript("GuildBankWithdrawMoneyHookCapture", { GUILDHOOK_ON_MEMBER_WITDRAW_MONEY }) { }

    void OnMemberWitdrawMoney(Guild* /*guild*/, Player* /*player*/, uint32& amount, bool isRepair) override
    {
        if (!Capturing)
            return;

        Calls.push_back(Call{ amount, isRepair });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new WithdrawMoneyHookCapture();
    }

    inline static WithdrawMoneyHookCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<Call> Calls;
};

// Collects the SMSG_GUILD_COMMAND_RESULT packets sent to Session (the test session has no socket).
class GuildCommandResultCapture : public ServerScript
{
public:
    struct Result
    {
        int32 Command;
        int32 Error;
    };

    GuildCommandResultCapture() : ServerScript("GuildBankWithdrawMoneyResultCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_GUILD_COMMAND_RESULT)
            return;

        WorldPacket copy(packet);
        int32 command = 0;
        std::string name;
        int32 error = 0;
        copy >> command >> name >> error;
        Sent.push_back(Result{ command, error });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildCommandResultCapture();
    }

    inline static GuildCommandResultCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<Result> Sent;
};

class TestGuild : public Guild
{
public:
    explicit TestGuild(uint32 guildId, uint64 bankMoney)
    {
        m_id = guildId;
        m_name = "TestGuild";
        m_bankMoney = bankMoney;
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights, uint32 moneyPerDay)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, moneyPerDay);
    }

    void AddMemberForTest(ObjectGuid guid, uint8 rankId)
    {
        m_members.emplace(std::piecewise_construct, std::forward_as_tuple(guid.GetCounter()),
            std::forward_as_tuple(m_id, guid, rankId));
    }

    size_t GetMoneyLogCountForTest() const
    {
        return m_bankEventLog[GUILD_BANK_MAX_TABS].GetGuildLog().size();
    }
};

size_t DrainQueuedCharacterOperations()
{
    size_t count = 0;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        ++count;
        delete op;
    }

    return count;
}

class GuildBankWithdrawMoneyTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        WithdrawMoneyHookCapture::EnsureRegistered();
        WithdrawMoneyHookCapture::Calls.clear();
        WithdrawMoneyHookCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));

        PlayerObj = CreateTestPlayer(9701, "GuildMember");
        PlayerObj->SetMoney(1000);

        GuildCommandResultCapture::EnsureRegistered();
        GuildCommandResultCapture::Session = PlayerObj->GetSession();
        GuildCommandResultCapture::Sent.clear();
    }

    void TearDown() override
    {
        GuildCommandResultCapture::Session = nullptr;
        GuildCommandResultCapture::Sent.clear();
        WithdrawMoneyHookCapture::Capturing = false;
        WithdrawMoneyHookCapture::Calls.clear();
        DrainQueuedCharacterOperations();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* PlayerObj = nullptr;
};
} // namespace

TEST_F(GuildBankWithdrawMoneyTest, RepairOnlyRankCannotWithdrawGold)
{
    TestGuild guild(1, 50000);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, GUILD_WITHDRAW_MONEY_UNLIMITED);
    guild.AddRankForTest(GR_OFFICER, "Repair Only", GR_RIGHT_EMPTY | GR_RIGHT_WITHDRAW_REPAIR, 10000);
    guild.AddMemberForTest(PlayerObj->GetGUID(), GR_OFFICER);

    EXPECT_FALSE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 5000, false));
    EXPECT_EQ(PlayerObj->GetMoney(), 1000u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 50000u);
    EXPECT_EQ(guild.GetMember(PlayerObj->GetGUID())->GetBankWithdrawValue(GUILD_BANK_MAX_TABS), 0);
    EXPECT_EQ(guild.GetMoneyLogCountForTest(), 0u);
    EXPECT_TRUE(WithdrawMoneyHookCapture::Calls.empty());
    EXPECT_EQ(DrainQueuedCharacterOperations(), 0u);
}

TEST_F(GuildBankWithdrawMoneyTest, RepairOnlyRankCanRepairFromGuildBank)
{
    TestGuild guild(1, 50000);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, GUILD_WITHDRAW_MONEY_UNLIMITED);
    guild.AddRankForTest(GR_OFFICER, "Repair Only", GR_RIGHT_EMPTY | GR_RIGHT_WITHDRAW_REPAIR, 10000);
    guild.AddMemberForTest(PlayerObj->GetGUID(), GR_OFFICER);

    EXPECT_TRUE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 3000, true));
    EXPECT_EQ(PlayerObj->GetMoney(), 1000u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 47000u);
    EXPECT_EQ(guild.GetMember(PlayerObj->GetGUID())->GetBankWithdrawValue(GUILD_BANK_MAX_TABS), 3000);
    EXPECT_EQ(guild.GetMoneyLogCountForTest(), 1u);
    ASSERT_EQ(WithdrawMoneyHookCapture::Calls.size(), 1u);
    EXPECT_EQ(WithdrawMoneyHookCapture::Calls[0].Amount, 3000u);
    EXPECT_TRUE(WithdrawMoneyHookCapture::Calls[0].IsRepair);
}

TEST_F(GuildBankWithdrawMoneyTest, WithdrawGoldRankCanWithdrawGoldButNotRepair)
{
    TestGuild guild(1, 50000);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, GUILD_WITHDRAW_MONEY_UNLIMITED);
    guild.AddRankForTest(GR_OFFICER, "Gold Only", GR_RIGHT_EMPTY | GR_RIGHT_WITHDRAW_GOLD, 10000);
    guild.AddMemberForTest(PlayerObj->GetGUID(), GR_OFFICER);

    EXPECT_TRUE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 4000, false));
    EXPECT_EQ(PlayerObj->GetMoney(), 5000u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 46000u);
    EXPECT_EQ(guild.GetMember(PlayerObj->GetGUID())->GetBankWithdrawValue(GUILD_BANK_MAX_TABS), 4000);
    EXPECT_EQ(guild.GetMoneyLogCountForTest(), 1u);
    ASSERT_EQ(WithdrawMoneyHookCapture::Calls.size(), 1u);
    EXPECT_EQ(WithdrawMoneyHookCapture::Calls[0].Amount, 4000u);
    EXPECT_FALSE(WithdrawMoneyHookCapture::Calls[0].IsRepair);

    EXPECT_FALSE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 1000, true));
    EXPECT_EQ(PlayerObj->GetMoney(), 5000u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 46000u);
    EXPECT_EQ(WithdrawMoneyHookCapture::Calls.size(), 1u);
}

TEST_F(GuildBankWithdrawMoneyTest, GuildMasterCanWithdrawGoldAndRepair)
{
    TestGuild guild(1, 50000);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_EMPTY, 0);
    guild.AddMemberForTest(PlayerObj->GetGUID(), GR_GUILDMASTER);

    EXPECT_TRUE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 5000, false));
    EXPECT_EQ(PlayerObj->GetMoney(), 6000u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 45000u);
    EXPECT_EQ(guild.GetMoneyLogCountForTest(), 1u);
    ASSERT_EQ(WithdrawMoneyHookCapture::Calls.size(), 1u);
    EXPECT_EQ(WithdrawMoneyHookCapture::Calls[0].Amount, 5000u);
    EXPECT_FALSE(WithdrawMoneyHookCapture::Calls[0].IsRepair);

    EXPECT_TRUE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 2000, true));
    EXPECT_EQ(PlayerObj->GetMoney(), 6000u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 43000u);
    EXPECT_EQ(guild.GetMoneyLogCountForTest(), 2u);
    ASSERT_EQ(WithdrawMoneyHookCapture::Calls.size(), 2u);
    EXPECT_EQ(WithdrawMoneyHookCapture::Calls[1].Amount, 2000u);
    EXPECT_TRUE(WithdrawMoneyHookCapture::Calls[1].IsRepair);
}

TEST_F(GuildBankWithdrawMoneyTest, ZeroAmountWithoutWithdrawGoldRightIsRefused)
{
    TestGuild guild(1, 50000);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, GUILD_WITHDRAW_MONEY_UNLIMITED);
    guild.AddRankForTest(GR_OFFICER, "Repair Only", GR_RIGHT_EMPTY | GR_RIGHT_WITHDRAW_REPAIR, 10000);
    guild.AddMemberForTest(PlayerObj->GetGUID(), GR_OFFICER);

    EXPECT_FALSE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 0, false));
    EXPECT_EQ(guild.GetMoneyLogCountForTest(), 0u);
    EXPECT_TRUE(WithdrawMoneyHookCapture::Calls.empty());
    EXPECT_EQ(DrainQueuedCharacterOperations(), 0u);
}

// The client shows result 26 ("The guild bank does not have enough money") for a withdrawal larger than the bank.
TEST_F(GuildBankWithdrawMoneyTest, WithdrawMoreThanBankSendsNotEnoughMoney)
{
    TestGuild guild(1, 10000);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, GUILD_WITHDRAW_MONEY_UNLIMITED);
    guild.AddMemberForTest(PlayerObj->GetGUID(), GR_GUILDMASTER);

    EXPECT_FALSE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 20000, false));
    EXPECT_EQ(PlayerObj->GetMoney(), 1000u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 10000u);
    ASSERT_EQ(GuildCommandResultCapture::Sent.size(), 1u);
    EXPECT_EQ(GuildCommandResultCapture::Sent[0].Command, int32(GUILD_COMMAND_MOVE_ITEM));
    EXPECT_EQ(GuildCommandResultCapture::Sent[0].Error, int32(ERR_GUILD_NOT_ENOUGH_MONEY));
}

// The client shows result 25 ("You cannot withdraw that much from the guild bank.") above the daily allowance.
TEST_F(GuildBankWithdrawMoneyTest, WithdrawOverDailyAllowanceSendsWithdrawLimit)
{
    TestGuild guild(1, 50000);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, GUILD_WITHDRAW_MONEY_UNLIMITED);
    guild.AddRankForTest(GR_OFFICER, "Gold", GR_RIGHT_EMPTY | GR_RIGHT_WITHDRAW_GOLD, 10000);
    guild.AddMemberForTest(PlayerObj->GetGUID(), GR_OFFICER);

    EXPECT_FALSE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 20000, false));
    EXPECT_EQ(PlayerObj->GetMoney(), 1000u);
    EXPECT_EQ(guild.GetTotalBankMoney(), 50000u);
    ASSERT_EQ(GuildCommandResultCapture::Sent.size(), 1u);
    EXPECT_EQ(GuildCommandResultCapture::Sent[0].Command, int32(GUILD_COMMAND_MOVE_ITEM));
    EXPECT_EQ(GuildCommandResultCapture::Sent[0].Error, int32(ERR_GUILD_WITHDRAW_LIMIT));
}

TEST_F(GuildBankWithdrawMoneyTest, RepairOverDailyAllowanceSendsWithdrawLimit)
{
    TestGuild guild(1, 50000);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, GUILD_WITHDRAW_MONEY_UNLIMITED);
    guild.AddRankForTest(GR_OFFICER, "Repair Only", GR_RIGHT_EMPTY | GR_RIGHT_WITHDRAW_REPAIR, 1000);
    guild.AddMemberForTest(PlayerObj->GetGUID(), GR_OFFICER);

    EXPECT_FALSE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 2000, true));
    EXPECT_EQ(guild.GetTotalBankMoney(), 50000u);
    ASSERT_EQ(GuildCommandResultCapture::Sent.size(), 1u);
    EXPECT_EQ(GuildCommandResultCapture::Sent[0].Command, int32(GUILD_COMMAND_REPAIR));
    EXPECT_EQ(GuildCommandResultCapture::Sent[0].Error, int32(ERR_GUILD_WITHDRAW_LIMIT));
}

// A rank without the withdraw right is refused before the money checks, so it gets no money reply.
TEST_F(GuildBankWithdrawMoneyTest, RankWithoutRightGetsNoMoneyReply)
{
    TestGuild guild(1, 100);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, GUILD_WITHDRAW_MONEY_UNLIMITED);
    guild.AddRankForTest(GR_OFFICER, "Repair Only", GR_RIGHT_EMPTY | GR_RIGHT_WITHDRAW_REPAIR, 10000);
    guild.AddMemberForTest(PlayerObj->GetGUID(), GR_OFFICER);

    EXPECT_FALSE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 5000, false));
    EXPECT_TRUE(GuildCommandResultCapture::Sent.empty());
}

TEST_F(GuildBankWithdrawMoneyTest, SuccessfulWithdrawSendsNoCommandResult)
{
    TestGuild guild(1, 50000);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, GUILD_WITHDRAW_MONEY_UNLIMITED);
    guild.AddMemberForTest(PlayerObj->GetGUID(), GR_GUILDMASTER);

    EXPECT_TRUE(guild.HandleMemberWithdrawMoney(PlayerObj->GetSession(), 5000, false));
    EXPECT_TRUE(GuildCommandResultCapture::Sent.empty());
}
