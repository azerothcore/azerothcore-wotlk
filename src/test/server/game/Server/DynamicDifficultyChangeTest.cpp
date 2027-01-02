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

#include "AreaDefines.h"
#include "DatabaseEnv.h"
#include "DBCEnums.h"
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStructure.h"
#include "GameTime.h"
#include "Group.h"
#include "gtest/gtest.h"
#include "InstancePackets.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllMapScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "TestPlayer.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h" // last: it has a using namespace testing
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
struct DifficultyResultPacket
{
    uint32 Result = 0;
    uint32 Param = 0;
    std::size_t Size = 0;
};

struct RaidDifficultyEcho
{
    uint32 Difficulty = 0;
    uint32 IsInGroup = 0;
};

class DynamicDifficultyCapture : public ServerScript
{
public:
    DynamicDifficultyCapture() : ServerScript("DynamicDifficultyCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == LeaderSession)
            RecordPacket(packet, LeaderResults, LeaderRaidEchoes, LeaderChatMessages, LeaderGroupLists);
        else if (session == MemberSession)
            RecordPacket(packet, MemberResults, MemberRaidEchoes, MemberChatMessages, MemberGroupLists);
    }

    static void Start(WorldSession* leader, WorldSession* member)
    {
        if (!Instance)
            Instance = new DynamicDifficultyCapture();

        LeaderSession = leader;
        MemberSession = member;
        Clear();
    }

    static void Clear()
    {
        LeaderResults.clear();
        LeaderRaidEchoes.clear();
        LeaderChatMessages = 0;
        LeaderGroupLists = 0;
        MemberResults.clear();
        MemberRaidEchoes.clear();
        MemberChatMessages = 0;
        MemberGroupLists = 0;
    }

    inline static DynamicDifficultyCapture* Instance = nullptr;
    inline static WorldSession* LeaderSession = nullptr;
    inline static WorldSession* MemberSession = nullptr;
    inline static std::vector<DifficultyResultPacket> LeaderResults;
    inline static std::vector<RaidDifficultyEcho> LeaderRaidEchoes;
    inline static uint32 LeaderChatMessages = 0;
    inline static uint32 LeaderGroupLists = 0;
    inline static std::vector<DifficultyResultPacket> MemberResults;
    inline static std::vector<RaidDifficultyEcho> MemberRaidEchoes;
    inline static uint32 MemberChatMessages = 0;
    inline static uint32 MemberGroupLists = 0;

private:
    static void RecordPacket(WorldPacket const& packet,
        std::vector<DifficultyResultPacket>& results,
        std::vector<RaidDifficultyEcho>& raidEchoes,
        uint32& chatMessages,
        uint32& groupLists)
    {
        if (packet.GetOpcode() == SMSG_CHANGEPLAYER_DIFFICULTY_RESULT)
        {
            DifficultyResultPacket entry;
            entry.Size = packet.size();
            entry.Result = packet.read<uint32>(0);
            if (packet.size() == 5)
                entry.Param = packet.read<uint8>(4);
            else if (packet.size() == 8)
                entry.Param = packet.read<uint32>(4);

            results.push_back(entry);
        }
        else if (packet.GetOpcode() == MSG_SET_RAID_DIFFICULTY)
        {
            RaidDifficultyEcho entry;
            entry.Difficulty = packet.read<uint32>(0);
            entry.IsInGroup = packet.read<uint32>(8);
            raidEchoes.push_back(entry);
        }
        else if (packet.GetOpcode() == SMSG_MESSAGECHAT)
            ++chatMessages;
        else if (packet.GetOpcode() == SMSG_GROUP_LIST)
            ++groupLists;
    }
};

class DynamicRaidTestGroup : public Group
{
public:
    ~DynamicRaidTestGroup()
    {
        for (Player* p : _linked)
            if (p->GetGroup() == this)
                p->SetGroup(nullptr);
    }

    void SetupRaid(Player* leader, Player* member, Difficulty difficulty)
    {
        m_groupType = GROUPTYPE_RAID;
        m_raidDifficulty = difficulty;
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

class TestDynamicInstanceScript : public InstanceScript
{
public:
    explicit TestDynamicInstanceScript(Map* map) : InstanceScript(map) { }

    [[nodiscard]] bool IsEncounterInProgress() const override { return EncounterActive; }

    bool EncounterActive = false;
};

class TestDynamicInstanceHook : public AllMapScript
{
public:
    TestDynamicInstanceHook()
        : AllMapScript("TestDynamicInstanceHook", { ALLMAPHOOK_ON_BEFORE_CREATE_INSTANCE_SCRIPT }) { }

    void OnBeforeCreateInstanceScript(InstanceMap* instanceMap, InstanceScript** instanceData,
        bool /*load*/, std::string /*data*/, uint32 /*completedEncounterMask*/) override
    {
        if (instanceMap == TargetMap)
            InstanceDataSlot = instanceData;
    }

    static void SetTarget(InstanceMap* map)
    {
        if (map && !Instance)
            Instance = new TestDynamicInstanceHook();

        TargetMap = map;
        InstanceDataSlot = nullptr;
    }

    inline static TestDynamicInstanceHook* Instance = nullptr;
    inline static InstanceMap* TargetMap = nullptr;
    inline static InstanceScript** InstanceDataSlot = nullptr;
};

class DynamicRaidInstanceMap : public InstanceMap
{
public:
    explicit DynamicRaidInstanceMap(Map* parent) : InstanceMap(0, 1, RAID_DIFFICULTY_10MAN_NORMAL, parent)
    {
        Configure(MAP_ICECROWN_CITADEL, RAID_DIFFICULTY_10MAN_NORMAL, MAP_FLAG_DYNAMIC_DIFFICULTY);
    }

    void Configure(uint32 mapId, Difficulty difficulty, uint32 flags)
    {
        _entry = {};
        _entry.MapID = mapId;
        _entry.map_type = MAP_RAID;
        _entry.Flags = flags;
        _entry.entrance_map = -1;
        const_cast<MapEntry const*&>(i_mapEntry) = &_entry;
        i_spawnMode = static_cast<uint8>(difficulty);
    }

private:
    MapEntry _entry{};
};

class DynamicDifficultyChangeTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        GameTime::UpdateGameTimers();
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_INSTANCE_SHARED_ID)).WillByDefault(Return(true));

        Leader = CreateTestPlayer(93701, "DynDiffLeader");
        Member = CreateTestPlayer(93702, "DynDiffMember");
        Leader->SetSocialForTest(&LeaderSocial);
        Member->SetSocialForTest(&MemberSocial);
        ObjectAccessor::AddObject<Player>(Leader);
        ObjectAccessor::AddObject<Player>(Member);

        RaidMap = std::make_unique<DynamicRaidInstanceMap>(GetTestMap());
        TestDynamicInstanceHook::SetTarget(RaidMap.get());
        RaidMap->CreateInstanceScript(false, "", 0);
        if (TestDynamicInstanceHook::InstanceDataSlot)
        {
            Script = new TestDynamicInstanceScript(RaidMap.get());
            *TestDynamicInstanceHook::InstanceDataSlot = Script;
        }
        TestDynamicInstanceHook::SetTarget(nullptr);

        DynamicDifficultyCapture::Start(Leader->GetSession(), Member->GetSession());
    }

    void TearDown() override
    {
        DynamicDifficultyCapture::LeaderSession = nullptr;
        DynamicDifficultyCapture::MemberSession = nullptr;
        DynamicDifficultyCapture::Clear();

        ObjectAccessor::RemoveObject<Player>(Leader);
        ObjectAccessor::RemoveObject<Player>(Member);
        SwitchMap(Leader, GetTestMap());
        SwitchMap(Member, GetTestMap());
        Leader->SetSocialForTest(nullptr);
        Member->SetSocialForTest(nullptr);

        RaidMap.reset();
        Script = nullptr;

        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;

        IntegrationTestFixture::TearDown();
    }

    static void SwitchMap(TestPlayer* player, Map* map)
    {
        if (player->IsInWorld())
            player->RemoveFromWorld();

        player->ResetMap();
        player->SetMap(map);
        player->AddToWorld();
    }

    static void SendChangePlayerDifficulty(TestPlayer* player, uint32 heroic)
    {
        WorldPacket raw(CMSG_CHANGEPLAYER_DIFFICULTY, 4);
        raw << heroic;
        WorldPackets::Instance::ChangePlayerDifficulty pkt(std::move(raw));
        pkt.Read();
        player->GetSession()->HandleChangePlayerDifficultyOpcode(pkt);
    }

    static void SendSetRaidDifficulty(TestPlayer* player, uint32 mode)
    {
        WorldPacket raw(MSG_SET_RAID_DIFFICULTY, 4);
        raw << mode;
        WorldPackets::Instance::SetRaidDifficultyClient pkt(std::move(raw));
        pkt.Read();
        player->GetSession()->HandleSetRaidDifficultyOpcode(pkt);
    }

    PlayerSocial LeaderSocial;
    PlayerSocial MemberSocial;
    std::unique_ptr<DynamicRaidInstanceMap> RaidMap;
    TestDynamicInstanceScript* Script = nullptr;
    TestPlayer* Leader = nullptr;
    TestPlayer* Member = nullptr;
};
}

TEST(DynamicDifficultyPacketsTest, ChangePlayerDifficultyReadAndResultWriteLayouts)
{
    WorldPacket reqRaw(CMSG_CHANGEPLAYER_DIFFICULTY, 4);
    reqRaw << uint32(1);
    WorldPackets::Instance::ChangePlayerDifficulty req(std::move(reqRaw));
    req.Read();
    EXPECT_EQ(req.Difficulty, 1u);

    {
        WorldPackets::Instance::ChangePlayerDifficultyResult res;
        res.Result = WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_SET_HEROIC;
        res.Heroic = 1;
        WorldPacket const* pkt = res.Write();
        EXPECT_EQ(pkt->GetOpcode(), SMSG_CHANGEPLAYER_DIFFICULTY_RESULT);
        ASSERT_EQ(pkt->size(), 5u);
        EXPECT_EQ(pkt->read<uint32>(0), 0u);
        EXPECT_EQ(pkt->read<uint8>(4), 1u);
    }

    {
        WorldPackets::Instance::ChangePlayerDifficultyResult res;
        res.Result = WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_COOLDOWN;
        res.Cooldown = 45;
        WorldPacket const* pkt = res.Write();
        ASSERT_EQ(pkt->size(), 8u);
        EXPECT_EQ(pkt->read<uint32>(0), 1u);
        EXPECT_EQ(pkt->read<uint32>(4), 45u);
    }

    for (uint32 code : { uint32(WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_ENCOUNTER),
                         uint32(WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_COMBAT),
                         uint32(WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_PLAYER_BUSY),
                         uint32(WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_COMPLETE) })
    {
        WorldPackets::Instance::ChangePlayerDifficultyResult res;
        res.Result = code;
        WorldPacket const* pkt = res.Write();
        ASSERT_EQ(pkt->size(), 4u);
        EXPECT_EQ(pkt->read<uint32>(0), code);
    }

    {
        WorldPackets::Instance::ChangePlayerDifficultyResult res;
        res.Result = WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_START;
        res.Cooldown = 60;
        WorldPacket const* pkt = res.Write();
        ASSERT_EQ(pkt->size(), 8u);
        EXPECT_EQ(pkt->read<uint32>(0), 6u);
        EXPECT_EQ(pkt->read<uint32>(4), 60u);
    }

    {
        WorldPackets::Instance::ChangePlayerDifficultyResult res;
        res.Result = WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_MAP_DIFFICULTY;
        res.MapDifficultyId = 487;
        WorldPacket const* pkt = res.Write();
        ASSERT_EQ(pkt->size(), 8u);
        EXPECT_EQ(pkt->read<uint32>(0), 8u);
        EXPECT_EQ(pkt->read<uint32>(4), 487u);
    }
}

TEST(DynamicDifficultyPacketsTest, MapDifficultyDbcLoadsRecordId)
{
    char const* dataDir = std::getenv("AC_DATA_DIR");
    if (!dataDir)
        GTEST_SKIP() << "AC_DATA_DIR is not set";

    std::string const path = std::string(dataDir) + "/dbc/MapDifficulty.dbc";
    if (!std::filesystem::exists(path))
        GTEST_SKIP() << "no MapDifficulty.dbc in " << dataDir;

    DBCStorage<MapDifficultyEntry> store(MapDifficultyEntryfmt);
    ASSERT_TRUE(store.Load(path.c_str()));

    uint32 icc10HeroicId = 0;
    bool hasMessage = false;
    for (MapDifficultyEntry const* entry : store)
    {
        if (entry->MapId == MAP_ICECROWN_CITADEL && entry->Difficulty == RAID_DIFFICULTY_10MAN_HEROIC)
        {
            icc10HeroicId = entry->Id;
            hasMessage = entry->areaTriggerText[0] != '\0';
            break;
        }
    }

    EXPECT_EQ(icc10HeroicId, 487u);
    EXPECT_TRUE(hasMessage);
}

TEST_F(DynamicDifficultyChangeTest, RefusalsInsideDynamicRaidSendResultCodesToLeaderOnly)
{
    ASSERT_NE(Script, nullptr);
    DynamicRaidTestGroup group;
    group.SetupRaid(Leader, Member, RAID_DIFFICULTY_10MAN_NORMAL);
    Leader->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);
    Member->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);
    SwitchMap(Leader, RaidMap.get());
    SwitchMap(Member, RaidMap.get());

    // Encounter in progress -> result 3
    Script->EncounterActive = true;
    DynamicDifficultyCapture::Clear();
    SendChangePlayerDifficulty(Leader, 1);
    ASSERT_EQ(DynamicDifficultyCapture::LeaderResults.size(), 1u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Result,
        uint32(WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_ENCOUNTER));
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Size, 4u);
    EXPECT_TRUE(DynamicDifficultyCapture::MemberResults.empty());
    EXPECT_EQ(DynamicDifficultyCapture::LeaderChatMessages, 0u);
    Script->EncounterActive = false;

    // Member in combat -> result 4
    Member->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    DynamicDifficultyCapture::Clear();
    SendChangePlayerDifficulty(Leader, 1);
    ASSERT_EQ(DynamicDifficultyCapture::LeaderResults.size(), 1u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Result,
        uint32(WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_COMBAT));
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Size, 4u);
    EXPECT_TRUE(DynamicDifficultyCapture::MemberResults.empty());
    Member->RemoveUnitFlag(UNIT_FLAG_IN_COMBAT);

    // Member dead / busy -> result 5
    Member->setDeathState(DeathState::Dead);
    DynamicDifficultyCapture::Clear();
    SendChangePlayerDifficulty(Leader, 1);
    ASSERT_EQ(DynamicDifficultyCapture::LeaderResults.size(), 1u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Result,
        uint32(WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_PLAYER_BUSY));
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Size, 4u);
    EXPECT_TRUE(DynamicDifficultyCapture::MemberResults.empty());
    Member->setDeathState(DeathState::Alive);

    // Cooldown active -> result 1 with remaining seconds, no English system chat message
    group.SetDifficultyChangePrevention(DIFFICULTY_PREVENTION_CHANGE_RECENTLY_CHANGED);
    DynamicDifficultyCapture::Clear();
    SendChangePlayerDifficulty(Leader, 1);
    ASSERT_EQ(DynamicDifficultyCapture::LeaderResults.size(), 1u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Result,
        uint32(WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_COOLDOWN));
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Size, 8u);
    EXPECT_GT(DynamicDifficultyCapture::LeaderResults[0].Param, 0u);
    EXPECT_LE(DynamicDifficultyCapture::LeaderResults[0].Param, uint32(MINUTE));
    EXPECT_EQ(DynamicDifficultyCapture::LeaderChatMessages, 0u);
    EXPECT_TRUE(DynamicDifficultyCapture::MemberResults.empty());
}

TEST_F(DynamicDifficultyChangeTest, FollowUpSetRaidDifficultyInsideDynamicRaidResyncsLocalOnly)
{
    DynamicRaidTestGroup group;
    group.SetupRaid(Leader, Member, RAID_DIFFICULTY_10MAN_NORMAL);
    Leader->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);
    Member->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);
    SwitchMap(Leader, RaidMap.get());
    SwitchMap(Member, RaidMap.get());
    group.SetDifficultyChangePrevention(DIFFICULTY_PREVENTION_CHANGE_RECENTLY_CHANGED);

    DynamicDifficultyCapture::Clear();
    SendSetRaidDifficulty(Leader, RAID_DIFFICULTY_10MAN_HEROIC);

    EXPECT_EQ(group.GetRaidDifficulty(), RAID_DIFFICULTY_10MAN_NORMAL);
    EXPECT_TRUE(DynamicDifficultyCapture::LeaderResults.empty());
    EXPECT_EQ(DynamicDifficultyCapture::LeaderChatMessages, 0u);
    ASSERT_EQ(DynamicDifficultyCapture::LeaderRaidEchoes.size(), 1u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderRaidEchoes[0].Difficulty, uint32(RAID_DIFFICULTY_10MAN_NORMAL));
    EXPECT_EQ(DynamicDifficultyCapture::LeaderRaidEchoes[0].IsInGroup, 0u);
}

TEST_F(DynamicDifficultyChangeTest, FollowUpSetRaidDifficultyWhilePendingSwitchResyncsLocalWithoutCooldown)
{
    DynamicRaidTestGroup group;
    group.SetupRaid(Leader, Member, RAID_DIFFICULTY_10MAN_HEROIC);
    Leader->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_HEROIC);
    Member->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_HEROIC);
    group.SetDifficultyChangePrevention(DIFFICULTY_PREVENTION_CHANGE_RECENTLY_CHANGED);
    Leader->SetPendingDynamicDifficultyChange(true);

    DynamicDifficultyCapture::Clear();
    SendSetRaidDifficulty(Leader, RAID_DIFFICULTY_25MAN_HEROIC);

    EXPECT_EQ(group.GetRaidDifficulty(), RAID_DIFFICULTY_10MAN_HEROIC);
    EXPECT_EQ(Leader->GetRaidDifficulty(), RAID_DIFFICULTY_10MAN_HEROIC);
    EXPECT_TRUE(DynamicDifficultyCapture::LeaderResults.empty());
    ASSERT_EQ(DynamicDifficultyCapture::LeaderRaidEchoes.size(), 1u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderRaidEchoes[0].Difficulty, uint32(RAID_DIFFICULTY_10MAN_HEROIC));
    EXPECT_EQ(DynamicDifficultyCapture::LeaderRaidEchoes[0].IsInGroup, 0u);
}

TEST_F(DynamicDifficultyChangeTest, CooldownOutsideDynamicRaidSendsResultInsteadOfSystemChat)
{
    DynamicRaidTestGroup group;
    group.SetupRaid(Leader, Member, RAID_DIFFICULTY_10MAN_NORMAL);
    Leader->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);
    Member->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);
    group.SetDifficultyChangePrevention(DIFFICULTY_PREVENTION_CHANGE_RECENTLY_CHANGED);

    DynamicDifficultyCapture::Clear();
    SendSetRaidDifficulty(Leader, RAID_DIFFICULTY_10MAN_HEROIC);

    EXPECT_EQ(group.GetRaidDifficulty(), RAID_DIFFICULTY_10MAN_NORMAL);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderChatMessages, 0u);
    ASSERT_EQ(DynamicDifficultyCapture::LeaderResults.size(), 1u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Result,
        uint32(WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_COOLDOWN));
    EXPECT_GT(DynamicDifficultyCapture::LeaderResults[0].Param, 0u);
    ASSERT_EQ(DynamicDifficultyCapture::LeaderRaidEchoes.size(), 1u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderRaidEchoes[0].IsInGroup, 1u);
}

TEST_F(DynamicDifficultyChangeTest, GroupSetRaidDifficultySendsGroupListOnlyOutsideDynamicRaid)
{
    {
        DynamicRaidTestGroup group;
        group.SetupRaid(Leader, Member, RAID_DIFFICULTY_10MAN_NORMAL);
        Leader->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);
        Member->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_NORMAL);
        SwitchMap(Leader, RaidMap.get());

        DynamicDifficultyCapture::Clear();
        group.SetRaidDifficulty(RAID_DIFFICULTY_10MAN_HEROIC);

        EXPECT_TRUE(DynamicDifficultyCapture::LeaderRaidEchoes.empty());
        EXPECT_EQ(DynamicDifficultyCapture::LeaderGroupLists, 0u);

        EXPECT_TRUE(DynamicDifficultyCapture::MemberRaidEchoes.empty());
        EXPECT_EQ(DynamicDifficultyCapture::MemberGroupLists, 1u);
        EXPECT_EQ(Member->GetRaidDifficulty(), RAID_DIFFICULTY_10MAN_HEROIC);
    }

    EXPECT_EQ(Member->GetRaidDifficulty(), RAID_DIFFICULTY_10MAN_NORMAL);
}

TEST_F(DynamicDifficultyChangeTest, CompletionOnDynamicRaidEntrySendsSetHeroicAndCompleteWithoutGroupList)
{
    DynamicRaidTestGroup group;
    group.SetupRaid(Leader, Member, RAID_DIFFICULTY_10MAN_HEROIC);
    Leader->SetRaidDifficulty(RAID_DIFFICULTY_10MAN_HEROIC);
    Leader->SetStoredRaidDifficulty(RAID_DIFFICULTY_10MAN_HEROIC);
    RaidMap->Configure(MAP_ICECROWN_CITADEL, RAID_DIFFICULTY_10MAN_HEROIC, MAP_FLAG_DYNAMIC_DIFFICULTY);
    SwitchMap(Leader, RaidMap.get());
    Leader->SetPendingDynamicDifficultyChange(true);

    DynamicDifficultyCapture::Clear();
    Leader->SendInitialPacketsAfterAddToMap();

    EXPECT_FALSE(Leader->HasPendingDynamicDifficultyChange());
    EXPECT_EQ(DynamicDifficultyCapture::LeaderGroupLists, 0u);
    ASSERT_EQ(DynamicDifficultyCapture::LeaderResults.size(), 2u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Result,
        uint32(WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_SET_HEROIC));
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Param, 1u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[0].Size, 5u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[1].Result,
        uint32(WorldPackets::Instance::DIFFICULTY_CHANGE_RESULT_COMPLETE));
    EXPECT_EQ(DynamicDifficultyCapture::LeaderResults[1].Size, 4u);

    // Outside of the raid the client needs the difficulty of the group
    SwitchMap(Leader, GetTestMap());
    DynamicDifficultyCapture::Clear();
    Leader->SendInitialPacketsAfterAddToMap();

    EXPECT_TRUE(DynamicDifficultyCapture::LeaderResults.empty());
    ASSERT_EQ(DynamicDifficultyCapture::LeaderRaidEchoes.size(), 1u);
    EXPECT_EQ(DynamicDifficultyCapture::LeaderRaidEchoes[0].Difficulty, uint32(RAID_DIFFICULTY_10MAN_HEROIC));
    EXPECT_EQ(DynamicDifficultyCapture::LeaderRaidEchoes[0].IsInGroup, 1u);
}
