/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "Common.h"
#include "Creature.h"
#include "CreatureData.h"
#include "Define.h"
#include "Formulas.h"
#include "Language.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "UnitDefines.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <vector>

namespace
{
constexpr uint32 TEST_RB_BM_ENTRY = 90910;
constexpr uint32 TEST_AV_BM_ENTRY = 90911;
constexpr uint32 TEST_AV_MAP_ID = 30;
constexpr uint32 TEST_WSG_MAP_ID = 489;
constexpr uint32 TEST_AB_MAP_ID = 529;
constexpr uint32 TEST_ARENA_MAP_ID = 559;
constexpr uint32 TEST_WINNER_HONOR_FIRST = 30;
constexpr uint32 TEST_WINNER_ARENA_FIRST = 25;
constexpr uint32 TEST_LOSER_HONOR_FIRST = 5;
constexpr uint32 TEST_MIN_AP_LEVEL = 71;

class RbAccessPacketCapture : public ServerScript
{
public:
    RbAccessPacketCapture() : ServerScript("RandomBattlemasterAccessCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Session && session == Session)
            Packets.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new RbAccessPacketCapture();
    }

    static void Reset(WorldSession* session)
    {
        Session = session;
        Packets.clear();
    }

    static std::vector<WorldPacket> PacketsWithOpcode(uint16 opcode)
    {
        std::vector<WorldPacket> result;
        for (WorldPacket const& pkt : Packets)
        {
            if (pkt.GetOpcode() == opcode)
                result.push_back(pkt);
        }

        return result;
    }

    inline static RbAccessPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Packets;
};

class TestBattlemasterNpc : public TestCreature
{
public:
    void InitBattlemaster(Map* map, ObjectGuid::LowType guidLow, uint32 entry, uint32 factionId, float x, float y)
    {
        ForceInitValues(guidLow, entry);
        SetEntry(entry);

        _template.Entry = entry;
        _template.faction = factionId;
        _template.minlevel = 80;
        _template.maxlevel = 80;
        _template.unit_class = CLASS_WARRIOR;
        _template.DamageModifier = 1.0f;
        _template.BaseAttackTime = 2000;
        _template.RangeAttackTime = 2000;
        _template.BaseVariance = 1.0f;
        _template.RangeVariance = 1.0f;
        _template.ModHealth = 1.0f;
        m_creatureInfo = &_template;

        SetTestMap(map);
        SetInWorld(true);
        SetAlive(true);
        SetPhase(1);
        SetFaction(factionId);
        SetLevel(80);
        SetMaxHealth(10000);
        SetHealth(10000);
        ReplaceAllNpcFlags(UNIT_NPC_FLAG_BATTLEMASTER);
        Relocate(x, y, 0.0f, 0.0f);
        SetHomePosition(x, y, 0.0f, 0.0f);
    }

private:
    CreatureTemplate _template{};
};

void RegisterTemplate(Battleground& bg, BattlegroundTypeId typeId, uint32 mapId, uint8 minLvl, uint8 maxLvl,
    bool isArena = false)
{
    bg.SetBgTypeID(typeId);
    bg.SetInstanceID(0);
    bg.SetMapId(mapId);
    bg.SetLevelRange(minLvl, maxLvl);
    bg.SetArenaorBGType(isArena);
    sBattlegroundMgr->AddBattleground(&bg);
}
} // namespace

class RandomBattlemasterAccessTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ScriptRegistry<AllBattlegroundScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        RbAccessPacketCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_BG_REWARD_WINNER_HONOR_FIRST))
            .WillByDefault(Return(TEST_WINNER_HONOR_FIRST));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_BG_REWARD_WINNER_ARENA_FIRST))
            .WillByDefault(Return(TEST_WINNER_ARENA_FIRST));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_BG_REWARD_LOSER_HONOR_FIRST))
            .WillByDefault(Return(TEST_LOSER_HONOR_FIRST));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_DAILY_RBG_MIN_LEVEL_AP_REWARD))
            .WillByDefault(Return(TEST_MIN_AP_LEVEL));

        sObjectMgr->AddAcoreStringForTest(LANG_YOUR_BG_LEVEL_REQ_ERROR, LOCALE_enUS,
            "You don't meet Battleground level requirements");

        Actor = CreateTestPlayer(90920, "RbAccessActor");
        Actor->SetRaceForTest(RACE_HUMAN);
        Actor->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Actor->SetLevel(30);
        Actor->SetMaxHealth(1000);
        Actor->SetHealth(1000);
        Actor->SetObjectScale(1.0f);
        Actor->Relocate(100.0f, 100.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Actor);

        sBattlegroundMgr->mBattleMastersMap[TEST_RB_BM_ENTRY] = BATTLEGROUND_RB;
        sBattlegroundMgr->mBattleMastersMap[TEST_AV_BM_ENTRY] = BATTLEGROUND_AV;
    }

    void TearDown() override
    {
        RbAccessPacketCapture::Reset(nullptr);

        if (Actor)
            ObjectAccessor::RemoveObject<Player>(Actor);

        for (TestBattlemasterNpc* npc : _npcs)
        {
            GetTestMap()->GetObjectsStore().Remove<Creature>(npc->GetGUID());
            delete npc;
        }
        _npcs.clear();

        sBattlegroundMgr->mBattleMastersMap.erase(TEST_RB_BM_ENTRY);
        sBattlegroundMgr->mBattleMastersMap.erase(TEST_AV_BM_ENTRY);

        sObjectMgr->RemoveAcoreStringForTest(LANG_YOUR_BG_LEVEL_REQ_ERROR);

        IntegrationTestFixture::TearDown();
    }

    TestBattlemasterNpc* SpawnBattlemaster(ObjectGuid::LowType guidLow, uint32 entry)
    {
        auto* npc = new TestBattlemasterNpc();
        npc->InitBattlemaster(GetTestMap(), guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS, 102.0f, 100.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(npc->GetGUID(), npc);
        _npcs.push_back(npc);
        return npc;
    }

    void SendBattlemasterHello(ObjectGuid guid)
    {
        WorldPacket pkt(CMSG_BATTLEMASTER_HELLO, 8);
        pkt << guid;
        Actor->GetSession()->HandleBattlemasterHelloOpcode(pkt);
    }

    TestPlayer* Actor = nullptr;

private:
    std::vector<TestBattlemasterNpc*> _npcs;
};

// cppcheck-suppress syntaxError
TEST_F(RandomBattlemasterAccessTest, HelloOpensListForLevel10To79AndRefusesBelowMin)
{
    Battleground rbTemplate;
    Battleground wsgTemplate;
    Battleground abTemplate;
    Battleground arenaTemplate;
    RegisterTemplate(rbTemplate, BATTLEGROUND_RB, TEST_AV_MAP_ID, 80, 80);
    RegisterTemplate(wsgTemplate, BATTLEGROUND_WS, TEST_WSG_MAP_ID, 10, 80);
    RegisterTemplate(abTemplate, BATTLEGROUND_AB, TEST_AB_MAP_ID, 20, 80);
    RegisterTemplate(arenaTemplate, BATTLEGROUND_AA, TEST_ARENA_MAP_ID, 10, 80, true);

    TestBattlemasterNpc* rbBm = SpawnBattlemaster(90921, TEST_RB_BM_ENTRY);

    // Level 30 can enter WSG/AB so the random battlemaster opens the window with a well-formed list packet.
    Actor->SetLevel(30);
    RbAccessPacketCapture::Reset(Actor->GetSession());
    SendBattlemasterHello(rbBm->GetGUID());

    std::vector<WorldPacket> lists = RbAccessPacketCapture::PacketsWithOpcode(SMSG_BATTLEFIELD_LIST);
    ASSERT_EQ(lists.size(), 1u);
    EXPECT_TRUE(RbAccessPacketCapture::PacketsWithOpcode(SMSG_NOTIFICATION).empty());

    ObjectGuid listGuid;
    uint8 fromWhere = 99;
    uint32 bgTypeId = 0;
    uint8 minLvl = 99;
    uint8 maxLvl = 99;
    uint8 hasWin = 99;
    uint32 winHonor = 0;
    uint32 winArena = 99;
    uint32 lossHonor = 0;
    uint8 isRandom = 0;
    uint8 hasWinRandom = 99;
    uint32 winHonorRandom = 0;
    uint32 winArenaRandom = 99;
    uint32 lossHonorRandom = 0;
    uint32 instanceCount = 99;

    lists[0] >> listGuid >> fromWhere >> bgTypeId >> minLvl >> maxLvl
        >> hasWin >> winHonor >> winArena >> lossHonor
        >> isRandom >> hasWinRandom >> winHonorRandom >> winArenaRandom >> lossHonorRandom
        >> instanceCount;

    uint32 const expectedWinHonor = Acore::Honor::hk_honor_at_level(30, float(TEST_WINNER_HONOR_FIRST));
    uint32 const expectedLossHonor = Acore::Honor::hk_honor_at_level(30, float(TEST_LOSER_HONOR_FIRST));
    EXPECT_EQ(listGuid, rbBm->GetGUID());
    EXPECT_EQ(fromWhere, 0u);
    EXPECT_EQ(bgTypeId, uint32(BATTLEGROUND_RB));
    EXPECT_EQ(minLvl, 0u);
    EXPECT_EQ(maxLvl, 0u);
    EXPECT_EQ(hasWin, 0u);
    EXPECT_EQ(winHonor, expectedWinHonor);
    EXPECT_EQ(winArena, 0u);
    EXPECT_EQ(lossHonor, expectedLossHonor);
    EXPECT_EQ(isRandom, 1u);
    EXPECT_EQ(hasWinRandom, 0u);
    EXPECT_EQ(winHonorRandom, expectedWinHonor);
    EXPECT_EQ(winArenaRandom, 0u);
    EXPECT_EQ(lossHonorRandom, expectedLossHonor);
    EXPECT_EQ(instanceCount, 0u);
    EXPECT_EQ(lists[0].rpos(), lists[0].size());

    // Direct level access for BATTLEGROUND_RB stays unchanged for other callers.
    EXPECT_FALSE(Actor->GetBGAccessByLevel(BATTLEGROUND_RB));
    EXPECT_TRUE(Actor->GetBGAccessByLevel(BATTLEGROUND_WS));

    // Level 10 meets WSG and is also allowed through.
    Actor->SetLevel(10);
    RbAccessPacketCapture::Reset(Actor->GetSession());
    SendBattlemasterHello(rbBm->GetGUID());
    EXPECT_EQ(RbAccessPacketCapture::PacketsWithOpcode(SMSG_BATTLEFIELD_LIST).size(), 1u);
    EXPECT_TRUE(RbAccessPacketCapture::PacketsWithOpcode(SMSG_NOTIFICATION).empty());

    // Level 9 meets no battleground and is still refused.
    Actor->SetLevel(9);
    RbAccessPacketCapture::Reset(Actor->GetSession());
    SendBattlemasterHello(rbBm->GetGUID());
    EXPECT_TRUE(RbAccessPacketCapture::PacketsWithOpcode(SMSG_BATTLEFIELD_LIST).empty());
    EXPECT_EQ(RbAccessPacketCapture::PacketsWithOpcode(SMSG_NOTIFICATION).size(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(RandomBattlemasterAccessTest, CreatureInteractAllowsEligibleNonArenaBGsAndExcludesArenas)
{
    Battleground rbTemplate;
    Battleground abTemplate;
    Battleground avTemplate;
    Battleground arenaTemplate;
    RegisterTemplate(rbTemplate, BATTLEGROUND_RB, TEST_AV_MAP_ID, 80, 80);
    RegisterTemplate(abTemplate, BATTLEGROUND_AB, TEST_AB_MAP_ID, 20, 80);
    RegisterTemplate(avTemplate, BATTLEGROUND_AV, TEST_AV_MAP_ID, 51, 80);
    RegisterTemplate(arenaTemplate, BATTLEGROUND_AA, TEST_ARENA_MAP_ID, 10, 80, true);

    TestBattlemasterNpc* rbBm = SpawnBattlemaster(90922, TEST_RB_BM_ENTRY);
    TestBattlemasterNpc* avBm = SpawnBattlemaster(90923, TEST_AV_BM_ENTRY);

    // Level 30 qualifies for AB (20-80), so the random battlemaster allows gossip/interaction.
    Actor->SetLevel(30);
    EXPECT_TRUE(rbBm->isCanInteractWithBattleMaster(Actor, false));
    EXPECT_TRUE(rbBm->isCanInteractWithBattleMaster(Actor, true));

    // A single-BG battlemaster still checks only its own battleground's level range.
    EXPECT_FALSE(avBm->isCanInteractWithBattleMaster(Actor, false));

    // Level 15 qualifies only for the arena template (10-80), not any non-arena BG (AB starts at 20).
    Actor->SetLevel(15);
    EXPECT_FALSE(rbBm->isCanInteractWithBattleMaster(Actor, false));
    EXPECT_FALSE(rbBm->isCanInteractWithBattleMaster(Actor, true));

    // Level 9 qualifies for nothing.
    Actor->SetLevel(9);
    EXPECT_FALSE(rbBm->isCanInteractWithBattleMaster(Actor, false));
}
