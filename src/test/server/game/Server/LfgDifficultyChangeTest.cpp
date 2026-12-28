/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "DatabaseEnv.h"
#include "DBCEnums.h"
#include "Group.h"
#include "gtest/gtest.h"
#include "InstancePackets.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h" // last: it has a using namespace testing
#include <utility>
#include <vector>

namespace
{
struct DifficultyEcho
{
    uint32 Difficulty = 0;
    uint32 IsInGroup = 0;
};

class LfgDifficultyCapture : public ServerScript
{
public:
    LfgDifficultyCapture() : ServerScript("LfgDifficultyCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == MSG_SET_DUNGEON_DIFFICULTY)
        {
            DifficultyEcho entry;
            entry.Difficulty = packet.read<uint32>(0);
            entry.IsInGroup = packet.read<uint32>(8);
            DungeonEchoes.push_back(entry);
        }
        else if (packet.GetOpcode() == MSG_SET_RAID_DIFFICULTY)
        {
            DifficultyEcho entry;
            entry.Difficulty = packet.read<uint32>(0);
            entry.IsInGroup = packet.read<uint32>(8);
            RaidEchoes.push_back(entry);
        }
        else if (packet.GetOpcode() == SMSG_MESSAGECHAT)
            ++ChatMessages;
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new LfgDifficultyCapture();

        Session = session;
        Clear();
    }

    static void Clear()
    {
        DungeonEchoes.clear();
        RaidEchoes.clear();
        ChatMessages = 0;
    }

    inline static LfgDifficultyCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<DifficultyEcho> DungeonEchoes;
    inline static std::vector<DifficultyEcho> RaidEchoes;
    inline static uint32 ChatMessages = 0;
};

class LfgTestGroup : public Group
{
public:
    ~LfgTestGroup()
    {
        for (Player* p : _linked)
            if (p->GetGroup() == this)
                p->SetGroup(nullptr);
    }

    void SetupLfg(Player* leader, Player* member)
    {
        m_groupType = GROUPTYPE_LFG;
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
        AddTestMember(leader);
        AddTestMember(member);
    }

private:
    void AddTestMember(Player* player)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = 0;
        slot.flags = 0;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
        player->SetGroup(this, 0);
        _linked.push_back(player);
    }

    std::vector<Player*> _linked;
};

class LfgDifficultyChangeTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);

        Leader = CreateTestPlayer(93631, "LfgDiffLeader");
        Member = CreateTestPlayer(93632, "LfgDiffMember");
        LfgDifficultyCapture::Start(Leader->GetSession());
    }

    void TearDown() override
    {
        LfgDifficultyCapture::Session = nullptr;
        LfgDifficultyCapture::Clear();

        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Member = nullptr;
};
}

TEST_F(LfgDifficultyChangeTest, RejectsDungeonAndRaidDifficultyChangeAndResendsCurrent)
{
    LfgTestGroup group;
    group.SetupLfg(Leader, Member);
    Leader->SetDungeonDifficulty(DUNGEON_DIFFICULTY_NORMAL);
    Leader->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);

    WorldPacket dungeonRaw(MSG_SET_DUNGEON_DIFFICULTY, 4);
    dungeonRaw << uint32(DUNGEON_DIFFICULTY_HEROIC);
    WorldPackets::Instance::SetDungeonDifficultyClient dungeonPkt(std::move(dungeonRaw));
    dungeonPkt.Read();
    Leader->GetSession()->HandleSetDungeonDifficultyOpcode(dungeonPkt);

    EXPECT_EQ(group.GetDungeonDifficulty(), DUNGEON_DIFFICULTY_NORMAL);
    EXPECT_EQ(Leader->GetDungeonDifficulty(), DUNGEON_DIFFICULTY_NORMAL);
    ASSERT_EQ(LfgDifficultyCapture::DungeonEchoes.size(), 1u);
    EXPECT_EQ(LfgDifficultyCapture::DungeonEchoes[0].Difficulty, uint32(DUNGEON_DIFFICULTY_NORMAL));
    EXPECT_EQ(LfgDifficultyCapture::DungeonEchoes[0].IsInGroup, 1u);

    LfgDifficultyCapture::Clear();
    group.SetDifficultyChangePrevention(DIFFICULTY_PREVENTION_CHANGE_RECENTLY_CHANGED);

    WorldPacket raidRaw(MSG_SET_RAID_DIFFICULTY, 4);
    raidRaw << uint32(RAID_DIFFICULTY_25MAN_NORMAL);
    WorldPackets::Instance::SetRaidDifficultyClient raidPkt(std::move(raidRaw));
    raidPkt.Read();
    Leader->GetSession()->HandleSetRaidDifficultyOpcode(raidPkt);

    EXPECT_EQ(group.GetRaidDifficulty(), RAID_DIFFICULTY_10MAN_NORMAL);
    EXPECT_EQ(Leader->GetRaidDifficulty(), RAID_DIFFICULTY_10MAN_NORMAL);
    EXPECT_EQ(LfgDifficultyCapture::ChatMessages, 0u);
    ASSERT_EQ(LfgDifficultyCapture::RaidEchoes.size(), 1u);
    EXPECT_EQ(LfgDifficultyCapture::RaidEchoes[0].Difficulty, uint32(RAID_DIFFICULTY_10MAN_NORMAL));
    EXPECT_EQ(LfgDifficultyCapture::RaidEchoes[0].IsInGroup, 1u);
}
