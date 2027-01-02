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
#include "CharacterDatabase.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "DBCfmt.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "Field.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "LFG.h"
#include "LFGMgr.h"
#include "LFGQueue.h"
#include "LFGScripts.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "QuestDef.h"
#include "SQLOperation.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestPlayer.h"
#include "WorldMock.h"
#include <cstdlib>
#include <ctime>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 SPECIFIC_DUNGEON = 900201;
constexpr uint32 RANDOM_DUNGEON = 900202;
constexpr uint32 MAX_LEVEL_CONFIG = 80;

struct LfgPacketCapture : ServerScript
{
    LfgPacketCapture() : ServerScript("LfgPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }
    void OnPacketSent(WorldSession* s, WorldPacket const& p) override
    {
        if (Capturing && s && s->GetPlayer())
            Sent.emplace_back(s->GetPlayer()->GetGUID(), p);
    }
    inline static bool Capturing = false;
    inline static std::vector<std::pair<ObjectGuid, WorldPacket>> Sent;
};

struct LfgTestGroup : Group
{
    LfgTestGroup(uint32 id, std::vector<Player*> const& members, bool lfg)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(id);
        m_leaderGuid = members.front()->GetGUID();
        m_groupType = lfg ? GROUPTYPE_LFG : GROUPTYPE_NORMAL;
        for (Player* p : members)
        {
            m_memberSlots.push_back({ p->GetGUID(), p->GetName(), 0, 0, 0 });
            p->SetGroup(this, 0);
        }
    }
};

struct LfgRewardQuest : Quest
{
    LfgRewardQuest(uint32 id, int32 money, uint8 xpDiff) : Quest(std::vector<::Field>(104).data())
    {
        Id = id;
        Level = MAX_LEVEL_CONFIG;
        RewardMoney = money;
        RewardXPDifficulty = xpDiff;
    }
};

std::vector<WorldPacket> PacketsFor(ObjectGuid guid, uint16 opcode)
{
    std::vector<WorldPacket> out;
    for (auto const& [receiver, packet] : LfgPacketCapture::Sent)
    {
        if (receiver == guid && packet.GetOpcode() == opcode)
            out.push_back(packet);
    }
    return out;
}

struct ProposalMemberInfo
{
    uint32 Role = 0;
    uint8 Self = 0;
};

std::map<ObjectGuid, uint32> ReadRoleCheckMemberRoles(WorldPacket packet, uint32& stateOut)
{
    packet.rpos(0);
    uint8 beginning = 0;
    uint8 dungeonCount = 0;
    packet >> stateOut >> beginning >> dungeonCount;
    for (uint8 i = 0; i < dungeonCount; ++i)
        packet.read_skip<uint32>();

    uint8 playerCount = 0;
    packet >> playerCount;
    std::map<ObjectGuid, uint32> roles;
    for (uint8 i = 0; i < playerCount; ++i)
    {
        ObjectGuid memberGuid;
        uint8 ready = 0;
        uint32 memberRoles = 0;
        uint8 level = 0;
        packet >> memberGuid >> ready >> memberRoles >> level;
        roles[memberGuid] = memberRoles;
    }

    return roles;
}

std::vector<ProposalMemberInfo> ReadProposalMembers(WorldPacket packet)
{
    packet.rpos(0);
    uint32 dungeonEntry = 0;
    uint8 state = 0;
    uint32 proposalId = 0;
    uint32 encounters = 0;
    uint8 silent = 0;
    uint8 playerCount = 0;
    packet >> dungeonEntry >> state >> proposalId >> encounters >> silent >> playerCount;

    std::vector<ProposalMemberInfo> members;
    members.reserve(playerCount);
    for (uint8 i = 0; i < playerCount; ++i)
    {
        ProposalMemberInfo info;
        uint8 inDungeon = 0;
        uint8 sameGroup = 0;
        uint8 answered = 0;
        uint8 accepted = 0;
        packet >> info.Role >> info.Self >> inDungeon >> sameGroup >> answered >> accepted;
        members.push_back(info);
    }

    return members;
}

uint32 ProposalSelfRole(std::vector<ProposalMemberInfo> const& members)
{
    for (ProposalMemberInfo const& entry : members)
        if (entry.Self)
            return entry.Role;

    return 0;
}
}

class LFGProposalAndRewardTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();
        [[maybe_unused]] static LfgPacketCapture* capture = new LfgPacketCapture();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(MAX_LEVEL_CONFIG));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_LFG_MAX_KICK_COUNT)).WillByDefault(Return(5));
        _savedOptions = sLFGMgr->GetOptions();
        sLFGMgr->Clean();
        for (uint32 id : { SPECIFIC_DUNGEON, RANDOM_DUNGEON })
        {
            lfg::LFGDungeonData& d = sLFGMgr->LfgDungeonStore[id];
            d.id = id;
            d.type = id == RANDOM_DUNGEON ? lfg::LFG_TYPE_RANDOM : lfg::LFG_TYPE_DUNGEON;
            d.minlevel = 1;
            d.maxlevel = MAX_LEVEL_CONFIG;
        }
        LfgPacketCapture::Sent.clear();
        LfgPacketCapture::Capturing = true;
    }
    void TearDown() override
    {
        LfgPacketCapture::Capturing = false;
        LfgPacketCapture::Sent.clear();
        sLFGMgr->RoleChecksStore.clear();
        sLFGMgr->ProposalsStore.clear();
        sLFGMgr->QueuesStore.clear();
        sLFGMgr->SetOptions(_savedOptions);
        for (uint32 id : { SPECIFIC_DUNGEON, RANDOM_DUNGEON })
            sLFGMgr->LfgDungeonStore.erase(id);
        for (auto [it, end] = sLFGMgr->RewardMapStore.equal_range(RANDOM_DUNGEON); it != end;)
        {
            delete it->second;
            it = sLFGMgr->RewardMapStore.erase(it);
        }
        sObjectMgr->RemoveQuestTemplateForTest(99201);
        for (auto& g : _groups)
        {
            sLFGMgr->GroupsStore.erase(g->GetGUID());
            sGroupMgr->RemoveGroup(g.get());
        }
        for (TestPlayer* p : _players)
        {
            p->SetGroup(nullptr);
            p->SetSocialForTest(nullptr);
            sLFGMgr->PlayersStore.erase(p->GetGUID());
            ObjectAccessor::RemoveObject<Player>(p);
        }
        for (uint32 lvl = 1; QuestXP.LookupEntry(MAX_LEVEL_CONFIG) && lvl <= MAX_LEVEL_CONFIG; ++lvl)
            sQuestXPStore.SetEntry(lvl, nullptr);
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
        IntegrationTestFixture::TearDown();
    }
    Player* AddPlayer(uint32 id, bool selectRandom = false, uint8 level = MAX_LEVEL_CONFIG)
    {
        TestPlayer* p = CreateTestPlayer(id, "Lfg" + std::to_string(id));
        p->SetLevel(level);
        p->SetUInt32Value(PLAYER_FIELD_MAX_LEVEL, MAX_LEVEL_CONFIG);
        p->setTeamId(TEAM_ALLIANCE);
        p->SetSocialForTest(&_social);
        ObjectAccessor::AddObject<Player>(p);
        sLFGMgr->SetTeam(p->GetGUID(), TEAM_ALLIANCE);
        sLFGMgr->SetRoles(p->GetGUID(), lfg::PLAYER_ROLE_DAMAGE);
        if (selectRandom)
            sLFGMgr->SetSelectedDungeons(p->GetGUID(), { RANDOM_DUNGEON });

        return _players.emplace_back(p);
    }
    Player* AddPlayer(uint32 id, Classes playerClass)
    {
        Player* p = AddPlayer(id);
        p->SetByteValue(UNIT_FIELD_BYTES_0, 1, playerClass);
        return p;
    }
    LfgTestGroup* AddGroup(uint32 id, std::vector<Player*> const& members, bool lfg = false)
    {
        LfgTestGroup* grp = _groups.emplace_back(std::make_unique<LfgTestGroup>(id, members, lfg)).get();
        sGroupMgr->AddGroup(grp);
        sLFGMgr->SetLeader(grp->GetGUID(), members.front()->GetGUID());
        for (Player* p : members)
        {
            sLFGMgr->SetGroup(p->GetGUID(), grp->GetGUID());
            sLFGMgr->AddPlayerToGroup(grp->GetGUID(), p->GetGUID());
        }
        return grp;
    }
    void EnableDungeonFinder() { sLFGMgr->SetOptions(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER); }
    void QueueSoloPlayer(Player* player, uint8 roles)
    {
        sLFGMgr->BeginRoleCheck(player->GetGUID(), player->GetGUID(), roles,
            { player->GetGUID() }, { SPECIFIC_DUNGEON }, 0);
    }
    void AcceptProposal(LfgTestGroup* grp, std::vector<Player*> const& members)
    {
        lfg::LfgProposal prop(SPECIFIC_DUNGEON);
        prop.isNew = false;
        prop.group = grp->GetGUID();
        prop.leader = members.front()->GetGUID();
        prop.queues = lfg::Lfg5Guids(grp->GetGUID());
        for (Player* p : members)
        {
            lfg::LfgProposalPlayer& pp = prop.players[p->GetGUID()];
            pp.role = lfg::PLAYER_ROLE_DAMAGE;
            pp.accept = p == members.back() ? lfg::LFG_ANSWER_PENDING : lfg::LFG_ANSWER_AGREE;
            pp.group = grp->GetGUID();
        }
        LfgPacketCapture::Sent.clear();
        sLFGMgr->UpdateProposal(sLFGMgr->AddProposal(prop), members.back()->GetGUID(), true);
    }
    void SetStates(ObjectGuid g, ObjectGuid p, lfg::LfgState s) { sLFGMgr->SetState(g, s); sLFGMgr->SetState(p, s); }
    void SetSelected(ObjectGuid g, lfg::LfgDungeonSet const& d) { sLFGMgr->SetSelectedDungeons(g, d); }
    void UseKick(ObjectGuid g) { sLFGMgr->DecreaseKicksLeft(g); }
    lfg::LFGQueue& Queue() { return sLFGMgr->QueuesStore[TEAM_ALLIANCE]; }
    void AddReward(uint32 q) { sLFGMgr->RewardMapStore.emplace(RANDOM_DUNGEON, new lfg::LfgReward(80, q, 99203)); }
    DBCStorage<QuestXPEntry> QuestXP{ QuestXPfmt };

private:
    uint32 _savedOptions = 0;
    PlayerSocial _social;
    std::vector<TestPlayer*> _players;
    std::vector<std::unique_ptr<LfgTestGroup>> _groups;
};

TEST_F(LFGProposalAndRewardTest, AcceptedProposalSendsGroupFoundAndSecondsWaitTime)
{
    Player* p1 = AddPlayer(9201, true);
    Player* p2 = AddPlayer(9202, true);
    LfgTestGroup* grp = AddGroup(9200, { p1, p2 });
    time_t now = GameTime::GetGameTime().count();
    auto qDps = [&](ObjectGuid q, ObjectGuid p, time_t t)
    {
        Queue().AddQueueData(q, t, { SPECIFIC_DUNGEON }, { { p, lfg::PLAYER_ROLE_DAMAGE } });
    };
    qDps(grp->GetGUID(), p1->GetGUID(), now - 120);
    AcceptProposal(grp, { p1, p2 });
    for (Player* p : { p1, p2 })
    {
        std::vector<WorldPacket> u = PacketsFor(p->GetGUID(), SMSG_LFG_UPDATE_PARTY);
        ASSERT_EQ(u.size(), 2u);
        EXPECT_EQ(u[0].read<uint8>(0), uint8(lfg::LFG_UPDATETYPE_GROUP_FOUND));
        EXPECT_EQ(u[1].read<uint8>(0), uint8(lfg::LFG_UPDATETYPE_REMOVED_FROM_QUEUE));
    }
    Player* rnd = AddPlayer(9212, true);
    Player* bf = AddPlayer(9213, true);
    Player* empty = AddPlayer(9215);
    LfgTestGroup* bfGrp = AddGroup(9214, { bf }, true);
    SetStates(bfGrp->GetGUID(), bf->GetGUID(), lfg::LFG_STATE_DUNGEON);
    qDps(rnd->GetGUID(), rnd->GetGUID(), now - 30);
    qDps(bfGrp->GetGUID(), bf->GetGUID(), now - 15);
    qDps(empty->GetGUID(), empty->GetGUID(), now - 10);
    LfgPacketCapture::Sent.clear();
    Queue().UpdateQueueTimers(lfg::LFG_QUEUEUPDATE_INTERVAL + 1);
    Queue().UpdateQueueTimers(0);
    WorldPacket s1 = PacketsFor(rnd->GetGUID(), SMSG_LFG_QUEUE_STATUS)[0];
    EXPECT_EQ(s1.read<uint32>(0), RANDOM_DUNGEON);
    EXPECT_EQ(s1.read<int32>(4), 120);
    EXPECT_EQ(s1.read<int32>(8), -1);
    EXPECT_EQ(s1.read<int32>(20), 120);
    EXPECT_EQ(PacketsFor(bf->GetGUID(), SMSG_LFG_QUEUE_STATUS)[0].read<uint32>(0), SPECIFIC_DUNGEON);
    EXPECT_EQ(PacketsFor(empty->GetGUID(), SMSG_LFG_QUEUE_STATUS)[0].read<uint32>(0), SPECIFIC_DUNGEON);
}

TEST_F(LFGProposalAndRewardTest, BackfillCancelRestoresDungeonStateAndGuardsEmptySelection)
{
    Player* leader = AddPlayer(9221, true);
    LfgTestGroup* grp = AddGroup(9220, { leader }, true);
    uint32 const entry = SPECIFIC_DUNGEON | (uint32(lfg::LFG_TYPE_DUNGEON) << 24);
    sLFGMgr->SetDungeon(grp->GetGUID(), entry);
    SetStates(grp->GetGUID(), leader->GetGUID(), lfg::LFG_STATE_DUNGEON);
    UseKick(grp->GetGUID());
    for (int mode : { 0, 1, 2 })
    {
        lfg::LfgState expected = mode == 2 ? lfg::LFG_STATE_FINISHED_DUNGEON : lfg::LFG_STATE_DUNGEON;
        if (mode == 2)
        {
            SetStates(grp->GetGUID(), leader->GetGUID(), expected);
            SetSelected(leader->GetGUID(), { RANDOM_DUNGEON });
        }
        SetStates(grp->GetGUID(), leader->GetGUID(), lfg::LFG_STATE_QUEUED);
        if (mode == 1)
            sLFGMgr->LeaveAllLfgQueues(leader->GetGUID(), true, grp->GetGUID());
        else
            sLFGMgr->LeaveLfg(grp->GetGUID());

        EXPECT_EQ(sLFGMgr->GetState(grp->GetGUID()), expected);
        EXPECT_EQ(sLFGMgr->GetState(leader->GetGUID()), expected);
        EXPECT_EQ(sLFGMgr->GetDungeon(grp->GetGUID(), false), entry);
        EXPECT_EQ(sLFGMgr->GetKicksLeft(grp->GetGUID()), 4u);
        EXPECT_EQ(sLFGMgr->GetSelectedDungeons(leader->GetGUID()).empty(), mode == 2);
    }

    // A member leaves while the group searches for a replacement
    Player* leaver = AddPlayer(9222, true);
    LfgTestGroup* grp2 = AddGroup(9224, { AddPlayer(9223, true), leaver }, true);
    ObjectGuid stays = grp2->GetLeaderGUID();
    sLFGMgr->SetDungeon(grp2->GetGUID(), entry);
    SetStates(grp2->GetGUID(), stays, lfg::LFG_STATE_DUNGEON);
    SetStates(grp2->GetGUID(), stays, lfg::LFG_STATE_QUEUED);
    SetStates(grp2->GetGUID(), leaver->GetGUID(), lfg::LFG_STATE_QUEUED);
    uint32 const options = sLFGMgr->GetOptions();
    sLFGMgr->SetOptions(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER);
    static lfg::LFGGroupScript* script = new lfg::LFGGroupScript();
    script->OnRemoveMember(grp2, leaver->GetGUID(), GROUP_REMOVEMETHOD_LEAVE, ObjectGuid::Empty, nullptr);
    sLFGMgr->SetOptions(options);
    EXPECT_EQ(sLFGMgr->GetState(stays), lfg::LFG_STATE_DUNGEON);
    EXPECT_EQ(sLFGMgr->GetState(leaver->GetGUID()), lfg::LFG_STATE_NONE);

    lfg::LfgProposal prop(SPECIFIC_DUNGEON);
    prop.players[leader->GetGUID()] = lfg::LfgProposalPlayer();
    LfgPacketCapture::Sent.clear();
    leader->GetSession()->SendLfgUpdateProposal(prop);
    EXPECT_EQ(PacketsFor(leader->GetGUID(), SMSG_LFG_PROPOSAL_UPDATE)[0].read<uint32>(0), entry);
    AcceptProposal(grp, { leader });
}

TEST_F(LFGProposalAndRewardTest, MaxLevelInfoAndRewardIncludeXpToGoldAndZeroXp)
{
    char const* dir = std::getenv("AC_DATA_DIR");
    if (!dir || !QuestXP.Load((std::string(dir) + "/dbc/QuestXP.dbc").c_str()) || !QuestXP.LookupEntry(80))
        GTEST_SKIP() << "no QuestXP.dbc in AC_DATA_DIR";

    for (uint32 lvl = 1; lvl <= MAX_LEVEL_CONFIG; ++lvl)
        sQuestXPStore.SetEntry(lvl, new QuestXPEntry(*QuestXP.LookupEntry(lvl)));

    LfgRewardQuest h1(99201, 222000, 8);
    EXPECT_EQ(h1.GetRewMoneyMaxLevel(), 6u * 44100u);
    EXPECT_EQ(LfgRewardQuest(99202, 148000, 7).GetRewMoneyMaxLevel(), 6u * 33100u);
    EXPECT_EQ(LfgRewardQuest(99203, 74000, 5).GetRewMoneyMaxLevel(), 6u * 22050u);
    sObjectMgr->AddQuestTemplateForTest(&h1);
    AddReward(99201);
    WorldPacket req(CMSG_LFD_PLAYER_LOCK_INFO_REQUEST, 0);
    // Level and level cap of the account: at the realm's maximum, below it, at the cap of an older expansion
    std::vector<std::pair<uint8, uint32>> const levels = { { 80, 80 }, { 75, 80 }, { 70, 70 } };
    for (auto const& [lvl, cap] : levels)
    {
        uint32 money = lvl == MAX_LEVEL_CONFIG ? 486600u : 222000u;
        uint32 xp = lvl == cap ? 0u : h1.XPValue(lvl);
        Player* p = AddPlayer(9230 + lvl, false, lvl);
        p->SetUInt32Value(PLAYER_FIELD_MAX_LEVEL, cap);
        LfgPacketCapture::Sent.clear();
        p->GetSession()->HandleLfgPlayerLockInfoRequestOpcode(req);
        lfg::LfgPlayerRewardData reward(p, RANDOM_DUNGEON, SPECIFIC_DUNGEON, false, &h1);
        if (lvl == 75)
            p->SetLevel(MAX_LEVEL_CONFIG);                  // the XP of the reward can raise the level

        p->GetSession()->SendLfgPlayerReward(reward);
        EXPECT_EQ(PacketsFor(p->GetGUID(), SMSG_LFG_PLAYER_INFO)[0].read<uint32>(6), money);
        EXPECT_EQ(PacketsFor(p->GetGUID(), SMSG_LFG_PLAYER_INFO)[0].read<uint32>(10), xp);
        EXPECT_EQ(PacketsFor(p->GetGUID(), SMSG_LFG_PLAYER_REWARD)[0].read<uint32>(13), money);
        EXPECT_EQ(PacketsFor(p->GetGUID(), SMSG_LFG_PLAYER_REWARD)[0].read<uint32>(17), xp);
    }
}

// A partial party member who selects both tank and damage in the role check must keep both roles when entering the
// queue so the party can still match with a waiting solo tank, healer, and damage dealer
TEST_F(LFGProposalAndRewardTest, PartialPartyMultiRoleMemberMatchesSoloTankHealerDamage)
{
    EnableDungeonFinder();

    Player* paladin = AddPlayer(9401, CLASS_PALADIN);
    Player* mage = AddPlayer(9402, CLASS_MAGE);
    Player* soloTank = AddPlayer(9403, CLASS_WARRIOR);
    Player* soloHealer = AddPlayer(9404, CLASS_PRIEST);
    Player* soloDps = AddPlayer(9405, CLASS_MAGE);

    ObjectGuid const groupGuid = AddGroup(9400, { paladin, mage })->GetGUID();
    uint8 const tankAndDamage = lfg::PLAYER_ROLE_TANK | lfg::PLAYER_ROLE_DAMAGE;

    sLFGMgr->BeginRoleCheck(groupGuid, paladin->GetGUID(), tankAndDamage,
        { paladin->GetGUID(), mage->GetGUID() }, { SPECIFIC_DUNGEON }, 0);

    LfgPacketCapture::Sent.clear();
    sLFGMgr->UpdateRoleCheck(groupGuid, mage->GetGUID(), lfg::PLAYER_ROLE_DAMAGE);

    std::vector<WorldPacket> roleUpdates = PacketsFor(paladin->GetGUID(), SMSG_LFG_ROLE_CHECK_UPDATE);
    ASSERT_EQ(roleUpdates.size(), 1u);
    uint32 state = 0;
    std::map<ObjectGuid, uint32> const memberRoles = ReadRoleCheckMemberRoles(roleUpdates[0], state);
    EXPECT_EQ(state, uint32(lfg::LFG_ROLECHECK_FINISHED));
    std::map<ObjectGuid, uint32> const expectedRoles = {
        { paladin->GetGUID(), uint32(tankAndDamage) },
        { mage->GetGUID(), uint32(lfg::PLAYER_ROLE_DAMAGE) }
    };
    EXPECT_EQ(memberRoles, expectedRoles);
    EXPECT_EQ(sLFGMgr->GetRoles(paladin->GetGUID()), tankAndDamage);

    QueueSoloPlayer(soloTank, lfg::PLAYER_ROLE_TANK);
    QueueSoloPlayer(soloHealer, lfg::PLAYER_ROLE_HEALER);
    QueueSoloPlayer(soloDps, lfg::PLAYER_ROLE_DAMAGE);

    LfgPacketCapture::Sent.clear();
    for (uint8 i = 0; i < 4; ++i)
    {
        sLFGMgr->Update(0, 1);
        sLFGMgr->Update(0, 2);
    }

    EXPECT_EQ(sLFGMgr->GetState(groupGuid), lfg::LFG_STATE_PROPOSAL);

    std::vector<WorldPacket> paladinProposals = PacketsFor(paladin->GetGUID(), SMSG_LFG_PROPOSAL_UPDATE);
    ASSERT_EQ(paladinProposals.size(), 1u);
    std::vector<ProposalMemberInfo> const paladinView = ReadProposalMembers(paladinProposals[0]);
    ASSERT_EQ(paladinView.size(), 5u);
    EXPECT_EQ(ProposalSelfRole(paladinView), uint32(lfg::PLAYER_ROLE_DAMAGE));

    std::vector<WorldPacket> tankProposals = PacketsFor(soloTank->GetGUID(), SMSG_LFG_PROPOSAL_UPDATE);
    ASSERT_EQ(tankProposals.size(), 1u);
    std::vector<ProposalMemberInfo> const tankView = ReadProposalMembers(tankProposals[0]);
    ASSERT_EQ(tankView.size(), 5u);
    EXPECT_EQ(ProposalSelfRole(tankView), uint32(lfg::PLAYER_ROLE_TANK));
}

// A full party of five selecting multiple roles keeps all selected roles in the finished role check update and still
// receives a single resolved role per member in the dungeon proposal
TEST_F(LFGProposalAndRewardTest, FullPartyWithMultipleRolesPreservesRoleCheckMasksAndResolvesProposal)
{
    EnableDungeonFinder();

    Player* paladin = AddPlayer(9411, CLASS_PALADIN);
    Player* priest = AddPlayer(9412, CLASS_PRIEST);
    Player* warrior = AddPlayer(9413, CLASS_WARRIOR);
    Player* druid = AddPlayer(9414, CLASS_DRUID);
    Player* mage = AddPlayer(9415, CLASS_MAGE);

    ObjectGuid const groupGuid = AddGroup(9410, { paladin, priest, warrior, druid, mage })->GetGUID();
    lfg::LfgGuidSet const members = {
        paladin->GetGUID(), priest->GetGUID(), warrior->GetGUID(), druid->GetGUID(), mage->GetGUID()
    };

    uint8 const paladinRoles = lfg::PLAYER_ROLE_LEADER | lfg::PLAYER_ROLE_TANK | lfg::PLAYER_ROLE_DAMAGE;
    uint8 const priestRoles = lfg::PLAYER_ROLE_HEALER | lfg::PLAYER_ROLE_DAMAGE;
    uint8 const warriorRoles = lfg::PLAYER_ROLE_TANK | lfg::PLAYER_ROLE_DAMAGE;
    uint8 const druidRoles = lfg::PLAYER_ROLE_TANK | lfg::PLAYER_ROLE_HEALER | lfg::PLAYER_ROLE_DAMAGE;
    uint8 const mageRoles = lfg::PLAYER_ROLE_DAMAGE;

    sLFGMgr->BeginRoleCheck(groupGuid, paladin->GetGUID(), paladinRoles, members, { SPECIFIC_DUNGEON }, 0);
    sLFGMgr->UpdateRoleCheck(groupGuid, priest->GetGUID(), priestRoles);
    sLFGMgr->UpdateRoleCheck(groupGuid, warrior->GetGUID(), warriorRoles);
    sLFGMgr->UpdateRoleCheck(groupGuid, druid->GetGUID(), druidRoles);

    LfgPacketCapture::Sent.clear();
    sLFGMgr->UpdateRoleCheck(groupGuid, mage->GetGUID(), mageRoles);

    std::vector<WorldPacket> roleUpdates = PacketsFor(paladin->GetGUID(), SMSG_LFG_ROLE_CHECK_UPDATE);
    ASSERT_EQ(roleUpdates.size(), 1u);
    uint32 state = 0;
    std::map<ObjectGuid, uint32> const memberRoles = ReadRoleCheckMemberRoles(roleUpdates[0], state);
    EXPECT_EQ(state, uint32(lfg::LFG_ROLECHECK_FINISHED));
    std::map<ObjectGuid, uint32> const expectedRoles = {
        { paladin->GetGUID(), uint32(paladinRoles) },
        { priest->GetGUID(), uint32(priestRoles) },
        { warrior->GetGUID(), uint32(warriorRoles) },
        { druid->GetGUID(), uint32(druidRoles) },
        { mage->GetGUID(), uint32(mageRoles) }
    };
    EXPECT_EQ(memberRoles, expectedRoles);

    LfgPacketCapture::Sent.clear();
    sLFGMgr->Update(0, 1);
    sLFGMgr->Update(0, 2);

    std::vector<WorldPacket> proposals = PacketsFor(paladin->GetGUID(), SMSG_LFG_PROPOSAL_UPDATE);
    ASSERT_EQ(proposals.size(), 1u);
    std::vector<ProposalMemberInfo> const proposalMembers = ReadProposalMembers(proposals[0]);
    ASSERT_EQ(proposalMembers.size(), 5u);

    uint8 tanks = 0;
    uint8 healers = 0;
    uint8 dps = 0;
    for (ProposalMemberInfo const& entry : proposalMembers)
    {
        uint32 const assigned = entry.Role & ~uint32(lfg::PLAYER_ROLE_LEADER);
        if (assigned == lfg::PLAYER_ROLE_TANK)
            ++tanks;
        else if (assigned == lfg::PLAYER_ROLE_HEALER)
            ++healers;
        else if (assigned == lfg::PLAYER_ROLE_DAMAGE)
            ++dps;
        else
            ADD_FAILURE() << "Unexpected unresolved proposal role mask: " << entry.Role;
    }

    EXPECT_EQ(tanks, 1u);
    EXPECT_EQ(healers, 1u);
    EXPECT_EQ(dps, 3u);
}

// Finishing an LFG dungeon queues an SMSG_GROUP_LIST with finished status (2) for the main-thread update pass
TEST_F(LFGProposalAndRewardTest, FinishDungeonQueuesGroupListWithFinishedStatus)
{
    EnableDungeonFinder();

    Player* p1 = AddPlayer(9421);
    Player* p2 = AddPlayer(9422);
    Player* p3 = AddPlayer(9423);
    LfgTestGroup* grp = AddGroup(9420, { p1, p2, p3 }, true);

    sLFGMgr->SetDungeon(grp->GetGUID(), SPECIFIC_DUNGEON);
    SetStates(grp->GetGUID(), p1->GetGUID(), lfg::LFG_STATE_DUNGEON);
    SetStates(grp->GetGUID(), p2->GetGUID(), lfg::LFG_STATE_DUNGEON);
    SetStates(grp->GetGUID(), p3->GetGUID(), lfg::LFG_STATE_DUNGEON);

    LfgPacketCapture::Sent.clear();
    sLFGMgr->FinishDungeon(grp->GetGUID(), SPECIFIC_DUNGEON, GetTestMap());

    EXPECT_EQ(sLFGMgr->GetState(grp->GetGUID()), lfg::LFG_STATE_FINISHED_DUNGEON);
    EXPECT_TRUE(PacketsFor(p1->GetGUID(), SMSG_GROUP_LIST).empty());

    sLFGMgr->Update(0, 2);

    for (Player* member : { p1, p2, p3 })
    {
        std::vector<WorldPacket> lists = PacketsFor(member->GetGUID(), SMSG_GROUP_LIST);
        ASSERT_EQ(lists.size(), 1u);

        WorldPacket pkt = lists[0];
        pkt.rpos(0);
        uint8 groupType = 0;
        uint8 subgroup = 0;
        uint8 flags = 0;
        uint8 roles = 0;
        uint8 lfgStatus = 0;
        uint32 lfgDungeon = 0;
        ObjectGuid groupGuid;
        pkt >> groupType >> subgroup >> flags >> roles >> lfgStatus >> lfgDungeon >> groupGuid;

        EXPECT_EQ(groupType, uint8(GROUPTYPE_LFG));
        EXPECT_EQ(lfgStatus, uint8(2));
        EXPECT_EQ(lfgDungeon, SPECIFIC_DUNGEON);
        EXPECT_EQ(groupGuid, grp->GetGUID());
    }

    LfgPacketCapture::Sent.clear();
    sLFGMgr->Update(0, 2);
    EXPECT_TRUE(PacketsFor(p1->GetGUID(), SMSG_GROUP_LIST).empty());
}
