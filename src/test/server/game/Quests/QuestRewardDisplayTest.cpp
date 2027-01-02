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
#include "DBCfmt.h"
#include "DBCStores.h"
#include "Field.h"
#include "GossipDef.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PlayerMovementMgr.h"
#include "QuestDef.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellAuraDefines.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr uint32 MAX_LEVEL_CONFIG = 80;

// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;

class QuestRewardPacketCapture : public ServerScript
{
public:
    QuestRewardPacketCapture() : ServerScript("QuestRewardPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (Capturing)
            Sent.push_back(packet);
    }

    inline static QuestRewardPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Sent;
};

class MoneyInsteadOfXPScript : public PlayerScript
{
public:
    MoneyInsteadOfXPScript() : PlayerScript("MoneyInsteadOfXPScript",
        { PLAYERHOOK_SHOULD_BE_REWARDED_WITH_MONEY_INSTEAD_OF_EXP }) { }

    bool OnPlayerShouldBeRewardedWithMoneyInsteadOfExp(Player* /*player*/) override { return Active; }

    inline static bool Active = false;
};

class RewardQuest : public Quest
{
public:
    RewardQuest(int32 level, int32 money, uint8 xpDifficulty, float killHonor = 0.0f, uint8 moneyDifficulty = 0)
        : Quest(EmptyFields().data())
    {
        Id = 99052;
        Level = level;
        RewardMoney = money;
        RewardMoneyDifficulty = moneyDifficulty;
        RewardXPDifficulty = xpDifficulty;
        RewardKillHonor = killHonor;
    }

    void SetReputationMask(uint32 mask) { RewardReputationMask = mask; }

private:
    static std::vector<::Field>& EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields;
    }
};

struct ShownReward
{
    int32 Money = 0;
    uint32 XP = 0;
    uint32 Honor = 0;
    uint32 ReputationMask = 0;
};

WorldPacket Captured(uint16 opcode)
{
    for (WorldPacket const& packet : QuestRewardPacketCapture::Sent)
        if (packet.GetOpcode() == opcode)
            return packet;

    ADD_FAILURE() << "opcode " << opcode << " not sent";
    return WorldPacket(opcode, 0);
}

template <typename T>
DBCStorage<T>& LoadClientData(DBCStorage<T>& store, std::string const& file)
{
    char const* dataDir = std::getenv("AC_DATA_DIR");
    if (dataDir)
        store.Load((std::string(dataDir) + "/dbc/" + file).c_str());

    return store;
}

// Needs QuestXP.dbc and TeamContributionPoints.dbc from the client data (AC_DATA_DIR, set in CI)
class QuestRewardDisplayTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        LoadClientData(_questXP, "QuestXP.dbc");
        LoadClientData(_honor, "TeamContributionPoints.dbc");
        if (!_questXP.LookupEntry(MAX_LEVEL_CONFIG) || !_honor.LookupEntry(MAX_LEVEL_CONFIG))
            GTEST_SKIP() << "no client data in AC_DATA_DIR";

        for (uint32 level = 1; level <= MAX_LEVEL_CONFIG; ++level)
        {
            sQuestXPStore.SetEntry(level, new QuestXPEntry(*_questXP.LookupEntry(level)));
            sTeamContributionPointsStore.SetEntry(level, new TeamContributionPointsEntry(*_honor.LookupEntry(level)));
        }

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(MAX_LEVEL_CONFIG));

        if (!QuestRewardPacketCapture::Instance)
        {
            QuestRewardPacketCapture::Instance = new QuestRewardPacketCapture();
            new MoneyInsteadOfXPScript();                   // the script registry keeps it
        }
        QuestRewardPacketCapture::Sent.clear();
        QuestRewardPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        QuestRewardPacketCapture::Capturing = false;
        QuestRewardPacketCapture::Sent.clear();
        MoneyInsteadOfXPScript::Active = false;
        sObjectMgr->RemoveQuestMoneyRewardForTest(70);
        sObjectMgr->RemoveQuestMoneyRewardForTest(MAX_LEVEL_CONFIG);
        for (uint32 level = 1; level <= MAX_LEVEL_CONFIG; ++level)
        {
            sQuestXPStore.SetEntry(level, nullptr);
            sTeamContributionPointsStore.SetEntry(level, nullptr);
        }

        IntegrationTestFixture::TearDown();
        _spells.clear();
    }

    void AddQuestXPBonus(Player* player, uint32 spellId, int32 pct)
    {
        SpellInfoBuilder builder;
        builder.WithId(spellId)
            .WithAttributes(SPELL_ATTR0_PASSIVE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_XP_QUEST_PCT)
            .WithEffectBasePoints(EFFECT_0, pct - 1)
            .WithEffectDieSides(EFFECT_0, 1);

        _spells.push_back(builder.BuildUnique());
        ASSERT_NE(player->AddAura(_spells.back().get(), 1, player), nullptr);
    }

    TestPlayer* CreatePlayer(uint8 level)
    {
        TestPlayer* player = CreateTestPlayer(9491, "QuestReward");
        player->SetLevel(level);
        player->SetUInt32Value(PLAYER_FIELD_MAX_LEVEL, MAX_LEVEL_CONFIG);
        player->GetMovementMgr().SetSemaphoreTeleportFar(1);                 // RewardQuest saves the player: a teleport delays it
        return player;
    }

    // Money, XP and honor follow two empty item lists
    static void ReadReward(WorldPacket& packet, ShownReward& reward)
    {
        uint32 choiceItems, items;
        packet >> choiceItems >> items >> reward.Money >> reward.XP >> reward.Honor;
        EXPECT_EQ(choiceItems, 0u);
        EXPECT_EQ(items, 0u);
    }

    static ShownReward ShownInDetails(Player* player, Quest const& quest)
    {
        player->PlayerTalkClass->SendQuestGiverQuestDetails(&quest, player->GetGUID(), true);

        WorldPacket packet = Captured(SMSG_QUESTGIVER_QUEST_DETAILS);
        packet.read_skip(8 + 8 + 4);                        // questgiver, sharer, quest id
        for (uint8 i = 0; i < 3; ++i)
            packet.read_skip<std::string>();
        packet.read_skip(1 + 4 + 4 + 1);                    // activate accept, flags, suggested players, finished
        ShownReward reward;
        ReadReward(packet, reward);
        packet.read_skip(6 * 4);                            // honor multiplier to arena points
        packet >> reward.ReputationMask;
        return reward;
    }

    static ShownReward ShownInRewardWindow(Player* player, Quest const& quest)
    {
        player->PlayerTalkClass->SendQuestGiverOfferReward(&quest, player->GetGUID(), true);

        WorldPacket packet = Captured(SMSG_QUESTGIVER_OFFER_REWARD);
        packet.read_skip(8 + 4);                            // questgiver, quest id
        for (uint8 i = 0; i < 2; ++i)
            packet.read_skip<std::string>();
        packet.read_skip(1 + 4 + 4 + 4);                    // auto finish, flags, suggested players, emote count (0)
        ShownReward reward;
        ReadReward(packet, reward);
        packet.read_skip(7 * 4);                            // honor multiplier to arena points
        packet >> reward.ReputationMask;
        return reward;
    }

    static ShownReward ShownAtCompletion(Player* player, Quest const& quest)
    {
        player->RewardQuest(&quest, 0, player);

        WorldPacket packet = Captured(SMSG_QUESTGIVER_QUEST_COMPLETE);
        packet.read_skip(4);                                // quest id
        ShownReward reward;
        packet >> reward.XP >> reward.Money >> reward.Honor;
        return reward;
    }

private:
    DBCStorage<QuestXPEntry> _questXP{ QuestXPfmt };
    DBCStorage<TeamContributionPointsEntry> _honor{ TeamContributionPointsfmt };
    std::vector<std::unique_ptr<SpellInfo>> _spells;
};
}

TEST_F(QuestRewardDisplayTest, DetailsShowHonorOfPlayerLevel)
{
    RewardQuest quest(70, 0, 0, 5.0f);
    EXPECT_EQ(ShownInDetails(CreatePlayer(80), quest).Honor, 10 * quest.CalculateHonorGain(80));
}

TEST_F(QuestRewardDisplayTest, RewardWindowShowsHonorOfPlayerLevel)
{
    RewardQuest quest(70, 0, 0, 5.0f);
    EXPECT_EQ(ShownInRewardWindow(CreatePlayer(80), quest).Honor, 10 * quest.CalculateHonorGain(80));
}

TEST_F(QuestRewardDisplayTest, CompletionShowsHonorOfPlayerLevel)
{
    RewardQuest quest(70, 0, 0, 5.0f);
    EXPECT_EQ(ShownAtCompletion(CreatePlayer(80), quest).Honor, 10 * quest.CalculateHonorGain(80));
}

TEST_F(QuestRewardDisplayTest, WindowsSendReputationMask)
{
    RewardQuest quest(70, 0, 0);
    quest.SetReputationMask(0b101);

    TestPlayer* player = CreatePlayer(80);
    EXPECT_EQ(ShownInDetails(player, quest).ReputationMask, 0b101u);
    EXPECT_EQ(ShownInRewardWindow(player, quest).ReputationMask, 0b101u);
}

// The client shows a negative value as required money
TEST_F(QuestRewardDisplayTest, MaxLevelDetailsShowAllRequiredMoney)
{
    EXPECT_EQ(ShownInDetails(CreatePlayer(80), RewardQuest(-1, -1500000, 3)).Money, -1500000);
}

TEST_F(QuestRewardDisplayTest, MaxLevelRewardWindowShowsAllRequiredMoney)
{
    EXPECT_EQ(ShownInRewardWindow(CreatePlayer(80), RewardQuest(-1, -1500000, 3)).Money, -1500000);
}

// The client keeps the answer for the whole account: its quest log shows the first value below the max level and the
// larger of the two at the max level. The second one has the reward too: it is what a player gets at the max level.
TEST_F(QuestRewardDisplayTest, QuestQueryAtMaxLevelKeepsBonusOutOfReward)
{
    RewardQuest quest(80, 74000, 5);
    ASSERT_GT(quest.GetRewMoneyMaxLevel(), 0u);

    CreatePlayer(80)->PlayerTalkClass->SendQuestQueryResponse(&quest);

    WorldPacket packet = Captured(SMSG_QUEST_QUERY_RESPONSE);
    packet.read_skip(13 * 4);                               // quest id to XP difficulty
    int32 money;
    uint32 maxLevelMoney;
    packet >> money >> maxLevelMoney;
    EXPECT_EQ(money, 74000);
    EXPECT_EQ(maxLevelMoney, 74000 + quest.GetRewMoneyMaxLevel());
}

// A level 80 character on the account can read the answer that a level 70 character got
TEST_F(QuestRewardDisplayTest, QuestQueryBelowMaxLevelHasRewardOfMaxLevel)
{
    sObjectMgr->AddQuestMoneyRewardForTest(70, 5, 44000);
    sObjectMgr->AddQuestMoneyRewardForTest(MAX_LEVEL_CONFIG, 5, 74000);
    RewardQuest quest(-1, 74000, 5, 0.0f, 5);
    ASSERT_EQ(quest.GetRewMoneyMaxLevel(), 132300u);

    CreatePlayer(70)->PlayerTalkClass->SendQuestQueryResponse(&quest);

    WorldPacket packet = Captured(SMSG_QUEST_QUERY_RESPONSE);
    packet.read_skip(13 * 4);                               // quest id to XP difficulty
    EXPECT_EQ(packet.read<int32>(), 44000);
    EXPECT_EQ(packet.read<uint32>(), 74000u + 132300u);
}

TEST_F(QuestRewardDisplayTest, QuestQueryAtMaxLevelShowsAllRequiredMoney)
{
    RewardQuest quest(53, -800000, 6);
    ASSERT_GT(quest.GetRewMoneyMaxLevel(), 0u);

    CreatePlayer(80)->PlayerTalkClass->SendQuestQueryResponse(&quest);

    WorldPacket packet = Captured(SMSG_QUEST_QUERY_RESPONSE);
    packet.read_skip(13 * 4);                               // quest id to XP difficulty
    EXPECT_EQ(packet.read<int32>(), -800000);
}

TEST_F(QuestRewardDisplayTest, CompletionShowsMoneyPaidWithPartialPlayTime)
{
    TestPlayer* player = CreatePlayer(80);
    player->SetPlayerFlag(PLAYER_FLAGS_PARTIAL_PLAY_TIME);

    ShownReward shown = ShownAtCompletion(player, RewardQuest(80, 74000, 5));

    ASSERT_GT(player->GetMoney(), 0u);
    EXPECT_EQ(shown.Money, int32(player->GetMoney()));
}

TEST_F(QuestRewardDisplayTest, CompletionShowsMoneyPaidInsteadOfXP)
{
    MoneyInsteadOfXPScript::Active = true;
    TestPlayer* player = CreatePlayer(70);

    ShownReward shown = ShownAtCompletion(player, RewardQuest(70, 50000, 5));

    ASSERT_GT(player->GetMoney(), 50000u);
    EXPECT_EQ(shown.Money, int32(player->GetMoney()));
    EXPECT_EQ(shown.XP, 0u);
}

TEST_F(QuestRewardDisplayTest, CompletionShowsHalfXPWithPartialPlayTime)
{
    TestPlayer* player = CreatePlayer(70);
    player->SetUInt32Value(PLAYER_NEXT_LEVEL_XP, 1000000);
    player->SetPlayerFlag(PLAYER_FLAGS_PARTIAL_PLAY_TIME);

    ShownReward shown = ShownAtCompletion(player, RewardQuest(70, 0, 5));

    ASSERT_GT(player->GetUInt32Value(PLAYER_XP), 0u);
    EXPECT_EQ(shown.XP, player->GetUInt32Value(PLAYER_XP));
}

TEST_F(QuestRewardDisplayTest, CompletionShowsNoXPWithXPGainTurnedOff)
{
    TestPlayer* player = CreatePlayer(70);
    player->SetPlayerFlag(PLAYER_FLAGS_NO_XP_GAIN);

    ShownReward shown = ShownAtCompletion(player, RewardQuest(70, 0, 5));

    ASSERT_EQ(player->GetUInt32Value(PLAYER_XP), 0u);
    EXPECT_EQ(shown.XP, 0u);
}

// The XP must not be left out, or the max level bonus announced, because the player is at the max level afterwards
TEST_F(QuestRewardDisplayTest, CompletionShowsXPAndMoneyPaidWhenReachingMaxLevel)
{
    TestPlayer* player = CreatePlayer(MAX_LEVEL_CONFIG - 1);
    // A class past the last one skips the class stats lookup, which has no data here
    player->SetByteValue(UNIT_FIELD_BYTES_0, 1, MAX_CLASSES);
    player->SetUInt32Value(PLAYER_NEXT_LEVEL_XP, 1000);

    ShownReward shown = ShownAtCompletion(player, RewardQuest(80, 74000, 5));

    ASSERT_EQ(player->GetLevel(), MAX_LEVEL_CONFIG);
    EXPECT_EQ(shown.XP, 1000 + player->GetUInt32Value(PLAYER_XP));
    EXPECT_EQ(shown.Money, int32(player->GetMoney()));
}

TEST_F(QuestRewardDisplayTest, QuestXPBonusAurasStackAdditively)
{
    TestPlayer* player = CreatePlayer(65);
    player->SetUInt32Value(PLAYER_NEXT_LEVEL_XP, 1000000);
    AddQuestXPBonus(player, 90901, 10);
    AddQuestXPBonus(player, 90902, 10);

    RewardQuest quest(65, 0, 5);
    ASSERT_EQ(quest.XPValue(65), 11000u);

    EXPECT_EQ(player->CalculateQuestRewardXP(&quest), 13200u);
    EXPECT_EQ(ShownInDetails(player, quest).XP, 13200u);
    EXPECT_EQ(ShownInRewardWindow(player, quest).XP, 13200u);
    EXPECT_EQ(ShownAtCompletion(player, quest).XP, 13200u);
}

TEST_F(QuestRewardDisplayTest, ThreeQuestXPBonusAurasStackAdditively)
{
    TestPlayer* player = CreatePlayer(65);
    AddQuestXPBonus(player, 90901, 10);
    AddQuestXPBonus(player, 90902, 10);
    AddQuestXPBonus(player, 90903, 5);

    RewardQuest quest(65, 0, 5);
    ASSERT_EQ(quest.XPValue(65), 11000u);

    EXPECT_EQ(player->CalculateQuestRewardXP(&quest), 13750u);
}

TEST_F(QuestRewardDisplayTest, SingleQuestXPBonusRoundsToNearest)
{
    TestPlayer* player = CreatePlayer(1);
    AddQuestXPBonus(player, 90903, 5);

    RewardQuest quest(1, 0, 6);
    ASSERT_EQ(quest.XPValue(1), 100u);

    EXPECT_EQ(player->CalculateQuestRewardXP(&quest), 105u);
}

TEST_F(QuestRewardDisplayTest, NegativeQuestXPBonusAurasClampToZero)
{
    TestPlayer* player = CreatePlayer(65);
    AddQuestXPBonus(player, 90904, -60);
    AddQuestXPBonus(player, 90905, -60);

    RewardQuest quest(65, 0, 5);
    ASSERT_EQ(quest.XPValue(65), 11000u);

    EXPECT_EQ(player->CalculateQuestRewardXP(&quest), 0u);
}
