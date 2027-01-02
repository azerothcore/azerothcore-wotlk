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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "Corpse.h"
#include "CreatureAI.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "GameTime.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "PlayerMovementMgr.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <algorithm>
#include <cstddef>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_BG_INSTANCE_ID = 9876;
constexpr uint32 TEST_SELF_RES_SPELL_ID = 20758;
constexpr uint32 TEST_PREVENT_RES_SPELL_ID = 72351;
constexpr uint32 TEST_SPIRIT_GUIDE_ENTRY = 31842;
constexpr uint32 TEST_SPIRIT_HEALER_ENTRY = 6491;
constexpr uint32 TEST_MODEL_ID = 98765;
constexpr uint32 TEST_DISPLAY_ID = 98765;

class ResurrectFailedCapture : public ServerScript
{
public:
    ResurrectFailedCapture() : ServerScript("SpiritHealerChecksResurrectFailedCapture", { SERVERHOOK_ON_PACKET_SENT })
    {
    }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_RESURRECT_FAILED)
            return;

        PacketSizes.push_back(packet.size());
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ResurrectFailedCapture();
    }

    inline static ResurrectFailedCapture* Instance = nullptr;
    inline static WorldSession const* Session = nullptr;
    inline static std::vector<std::size_t> PacketSizes;
};

class ResurrectTracker : public PlayerScript
{
public:
    ResurrectTracker() : PlayerScript("SpiritHealerChecksResurrectTracker", { PLAYERHOOK_CAN_RESURRECT }) { }

    bool OnPlayerCanResurrect(Player* player) override
    {
        if (!Tracking)
            return true;

        ResurrectedPlayers.push_back(player->GetGUID());
        return false;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ResurrectTracker();
    }

    inline static ResurrectTracker* Instance = nullptr;
    inline static bool Tracking = false;
    inline static std::vector<ObjectGuid> ResurrectedPlayers;
};

class InspectableBattleground : public Battleground
{
public:
    void CallProcessResurrect(uint32 diff) { _ProcessResurrect(diff); }

    uint32 CountInReviveQueue(ObjectGuid playerGuid) const
    {
        uint32 count = 0;
        for (auto const& [guideGuid, queue] : m_ReviveQueue)
            count += static_cast<uint32>(std::count(queue.begin(), queue.end(), playerGuid));

        return count;
    }

    uint32 CountInGuideQueue(ObjectGuid guideGuid, ObjectGuid playerGuid) const
    {
        auto it = m_ReviveQueue.find(guideGuid);
        if (it == m_ReviveQueue.end())
            return 0;

        return static_cast<uint32>(std::count(it->second.begin(), it->second.end(), playerGuid));
    }
};

class GossipHelloSpyAI : public CreatureAI
{
public:
    GossipHelloSpyAI(Creature* creature, bool& called) : CreatureAI(creature), _called(called) { }

    void UpdateAI(uint32 /*diff*/) override { }
    void sGossipHello(Player* /*player*/) override { _called = true; }

private:
    bool& _called;
};

class TestSpiritNpc : public TestCreature
{
public:
    void InitSpirit(Map* map, ObjectGuid::LowType guidLow, uint32 entry, uint32 factionId, uint32 npcFlags)
    {
        ForceInitValues(guidLow, entry);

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
        _template.type_flags = CREATURE_TYPE_FLAG_VISIBLE_TO_GHOSTS;
        m_creatureInfo = &_template;

        SetTestMap(map);
        SetInWorld(true);
        SetAlive(true);
        SetPhase(1);
        SetFaction(factionId);
        SetLevel(80);
        SetMaxHealth(10000);
        SetHealth(10000);
        ReplaceAllNpcFlags(NPCFlags(npcFlags));
    }

private:
    CreatureTemplate _template{};
};

class SpiritHealerChecksTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        ScriptRegistry<AllBattlegroundScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        ResurrectTracker::EnsureRegistered();
        ResurrectFailedCapture::EnsureRegistered();

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_DISPLAY_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);
    }

    static void TearDownTestSuite()
    {
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_BATTLEGROUND_PLAYER_RESPAWN)).WillByDefault(Return(30));

        Actor = CreateTestPlayer(9801, "ResurrectActor");
        Actor->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Actor->SetDisplayId(TEST_DISPLAY_ID);
        Actor->SetNativeDisplayId(TEST_DISPLAY_ID);
        Actor->SetMaxHealth(1000);
        Actor->SetHealth(1000);
        Actor->SetLevel(30);
        Actor->Relocate(100.0f, 100.0f, 0.0f, 0.0f);

        ObjectAccessor::AddObject<Player>(Actor);

        Bg = new InspectableBattleground();
        Bg->SetBgTypeID(BATTLEGROUND_WS);
        Bg->SetInstanceID(TEST_BG_INSTANCE_ID);
        Bg->SetBgMap(reinterpret_cast<BattlegroundMap*>(GetTestMap()));
        sBattlegroundMgr->AddBattleground(Bg);

        ResurrectTracker::ResurrectedPlayers.clear();
        ResurrectTracker::Tracking = true;
        ResurrectFailedCapture::PacketSizes.clear();
        ResurrectFailedCapture::Session = Actor->GetSession();
    }

    void TearDown() override
    {
        ResurrectFailedCapture::Session = nullptr;
        ResurrectFailedCapture::PacketSizes.clear();
        ResurrectTracker::Tracking = false;
        ResurrectTracker::ResurrectedPlayers.clear();

        if (Actor)
        {
            Actor->RemoveAllAuras();
            Actor->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, 0, false, false, TEAM_NEUTRAL);
            ObjectAccessor::RemoveObject<Player>(Actor);
        }

        _preventResurrectSpell.reset();

        if (Bg)
        {
            sBattlegroundMgr->RemoveBattleground(Bg->GetBgTypeID(), TEST_BG_INSTANCE_ID);
            Bg->SetBgMap(nullptr);
            delete Bg;
            Bg = nullptr;
        }

        for (TestSpiritNpc* npc : _npcs)
        {
            GetTestMap()->GetObjectsStore().Remove<Creature>(npc->GetGUID());
            delete npc;
        }
        _npcs.clear();

        IntegrationTestFixture::TearDown();
    }

    TestSpiritNpc* SpawnNpc(ObjectGuid::LowType guidLow, uint32 entry, uint32 factionId, uint32 npcFlags, float x, float y)
    {
        auto* npc = new TestSpiritNpc();
        npc->InitSpirit(GetTestMap(), guidLow, entry, factionId, npcFlags);
        npc->Relocate(x, y, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(npc->GetGUID(), npc);
        _npcs.push_back(npc);
        return npc;
    }

    void JoinBg(bool arena = false)
    {
        Bg->SetArenaorBGType(arena);
        Actor->SetBattlegroundId(TEST_BG_INSTANCE_ID, BATTLEGROUND_WS, 0, false, false, TEAM_ALLIANCE);
    }

    void MakeUnreleasedDead()
    {
        Actor->RemovePlayerFlag(PLAYER_FLAGS_GHOST);
        Actor->setDeathState(DeathState::Corpse);
        Actor->SetHealth(0);
    }

    void MakeGhost()
    {
        Actor->setDeathState(DeathState::Dead);
        Actor->SetPlayerFlag(PLAYER_FLAGS_GHOST);
        Actor->SetHealth(1);
    }

    static void SendAreaSpiritHealerQueue(Player* player, ObjectGuid npcGuid)
    {
        WorldPacket pkt(CMSG_AREA_SPIRIT_HEALER_QUEUE, 8);
        pkt << npcGuid;
        player->GetSession()->HandleAreaSpiritHealerQueueOpcode(pkt);
    }

    static void SendGossipHello(Player* player, ObjectGuid npcGuid)
    {
        WorldPacket pkt(CMSG_GOSSIP_HELLO, 8);
        pkt << npcGuid;
        player->GetSession()->HandleGossipHelloOpcode(pkt);
    }

    static void SendSpiritHealerActivate(Player* player, ObjectGuid npcGuid)
    {
        WorldPacket pkt(CMSG_SPIRIT_HEALER_ACTIVATE, 8);
        pkt << npcGuid;
        player->GetSession()->HandleSpiritHealerActivateOpcode(pkt);
    }

    static void SendResurrectResponse(Player* player, ObjectGuid casterGuid, uint8 accept)
    {
        WorldPacket pkt(CMSG_RESURRECT_RESPONSE, 9);
        pkt << casterGuid << accept;
        player->GetSession()->HandleResurrectResponseOpcode(pkt);
    }

    void ApplyPreventResurrectionAura()
    {
        _preventResurrectDuration.Duration[0] = -1;
        _preventResurrectDuration.Duration[1] = -1;
        _preventResurrectDuration.Duration[2] = -1;
        _preventResurrectSpell = SpellInfoBuilder()
            .WithId(TEST_PREVENT_RES_SPELL_ID)
            .WithAttributesEx3(SPELL_ATTR3_ALLOW_AURA_WHILE_DEAD)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PREVENT_RESURRECTION)
            .BuildUnique();
        _preventResurrectSpell->DurationEntry = &_preventResurrectDuration;
        ASSERT_NE(Actor->AddAura(_preventResurrectSpell.get(), 0x1, Actor), nullptr);
        ASSERT_TRUE(Actor->HasPreventResurectionAura());
    }

    TestPlayer* Actor = nullptr;
    InspectableBattleground* Bg = nullptr;

private:
    std::vector<TestSpiritNpc*> _npcs;
    SpellDurationEntry _preventResurrectDuration{};
    std::unique_ptr<SpellInfo> _preventResurrectSpell;
};
}

// Self-resurrection state checks

TEST_F(SpiritHealerChecksTest, BuildPlayerRepopClearsSelfResSpell)
{
    GetTestMap()->SetMapType(MAP_BATTLEGROUND);
    MakeUnreleasedDead();
    Actor->SetUInt32Value(PLAYER_SELF_RES_SPELL, TEST_SELF_RES_SPELL_ID);

    Actor->BuildPlayerRepop();

    EXPECT_EQ(Actor->GetUInt32Value(PLAYER_SELF_RES_SPELL), 0u);

    if (Corpse* corpse = Actor->GetCorpse())
    {
        GetTestMap()->RemoveCorpse(corpse);
        delete corpse;
    }
}

// Area spirit healer queue and resurrect checks

TEST_F(SpiritHealerChecksTest, AreaSpiritHealerQueueRejectsLivingPlayer)
{
    JoinBg();
    TestSpiritNpc* guide = SpawnNpc(9810, TEST_SPIRIT_GUIDE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITGUIDE, 102.0f, 100.0f);

    SendAreaSpiritHealerQueue(Actor, guide->GetGUID());

    EXPECT_EQ(Bg->CountInReviveQueue(Actor->GetGUID()), 0u);
}

TEST_F(SpiritHealerChecksTest, AreaSpiritHealerQueueRejectsUnreleasedCorpse)
{
    JoinBg();
    MakeUnreleasedDead();
    TestSpiritNpc* guide = SpawnNpc(9811, TEST_SPIRIT_GUIDE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITGUIDE, 102.0f, 100.0f);

    SendAreaSpiritHealerQueue(Actor, guide->GetGUID());

    EXPECT_EQ(Bg->CountInReviveQueue(Actor->GetGUID()), 0u);
}

TEST_F(SpiritHealerChecksTest, AreaSpiritHealerQueueRejectsSpiritHealerNpc)
{
    JoinBg();
    MakeGhost();
    TestSpiritNpc* healer = SpawnNpc(9812, TEST_SPIRIT_HEALER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITHEALER, 102.0f, 100.0f);

    SendAreaSpiritHealerQueue(Actor, healer->GetGUID());

    EXPECT_EQ(Bg->CountInReviveQueue(Actor->GetGUID()), 0u);
}

TEST_F(SpiritHealerChecksTest, AreaSpiritHealerQueueRejectsHostileSpiritGuide)
{
    JoinBg();
    MakeGhost();
    TestSpiritNpc* guide = SpawnNpc(9813, TEST_SPIRIT_GUIDE_ENTRY, TEST_FACTION_HOSTILE_TO_ALL,
        UNIT_NPC_FLAG_SPIRITGUIDE, 102.0f, 100.0f);

    SendAreaSpiritHealerQueue(Actor, guide->GetGUID());

    EXPECT_EQ(Bg->CountInReviveQueue(Actor->GetGUID()), 0u);
}

TEST_F(SpiritHealerChecksTest, AreaSpiritHealerQueueRejectsOutOfRangeSpiritGuide)
{
    JoinBg();
    MakeGhost();
    TestSpiritNpc* guide = SpawnNpc(9814, TEST_SPIRIT_GUIDE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITGUIDE, 130.0f, 100.0f);

    SendAreaSpiritHealerQueue(Actor, guide->GetGUID());

    EXPECT_EQ(Bg->CountInReviveQueue(Actor->GetGUID()), 0u);
}

TEST_F(SpiritHealerChecksTest, AreaSpiritHealerQueueAcceptsGhostInRangeAndDeduplicates)
{
    JoinBg();
    MakeGhost();
    TestSpiritNpc* guideA = SpawnNpc(9815, TEST_SPIRIT_GUIDE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITGUIDE, 115.0f, 100.0f);
    TestSpiritNpc* guideB = SpawnNpc(9818, TEST_SPIRIT_GUIDE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITGUIDE, 110.0f, 100.0f);

    SendAreaSpiritHealerQueue(Actor, guideA->GetGUID());
    SendAreaSpiritHealerQueue(Actor, guideA->GetGUID());

    EXPECT_EQ(Bg->CountInReviveQueue(Actor->GetGUID()), 1u);
    EXPECT_EQ(Bg->CountInGuideQueue(guideA->GetGUID(), Actor->GetGUID()), 1u);

    // Switching to another spirit guide moves the player from guideA to guideB.
    SendAreaSpiritHealerQueue(Actor, guideB->GetGUID());

    EXPECT_EQ(Bg->CountInReviveQueue(Actor->GetGUID()), 1u);
    EXPECT_EQ(Bg->CountInGuideQueue(guideA->GetGUID(), Actor->GetGUID()), 0u);
    EXPECT_EQ(Bg->CountInGuideQueue(guideB->GetGUID(), Actor->GetGUID()), 1u);
}

TEST_F(SpiritHealerChecksTest, GossipHelloSpiritGuideRejectsLivingPlayer)
{
    JoinBg();
    TestSpiritNpc* guide = SpawnNpc(9816, TEST_SPIRIT_GUIDE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_SPIRITGUIDE, 102.0f, 100.0f);
    bool gossipCalled = false;
    guide->AIM_Initialize(new GossipHelloSpyAI(guide, gossipCalled));

    SendGossipHello(Actor, guide->GetGUID());

    EXPECT_EQ(Bg->CountInReviveQueue(Actor->GetGUID()), 0u);
    EXPECT_FALSE(gossipCalled);
}

TEST_F(SpiritHealerChecksTest, GossipHelloSpiritGuideOutsideBattlegroundReachesGossip)
{
    TestSpiritNpc* guide = SpawnNpc(9819, TEST_SPIRIT_GUIDE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_SPIRITGUIDE, 102.0f, 100.0f);
    bool gossipCalled = false;
    guide->AIM_Initialize(new GossipHelloSpyAI(guide, gossipCalled));

    SendGossipHello(Actor, guide->GetGUID());

    EXPECT_TRUE(gossipCalled);
}

TEST_F(SpiritHealerChecksTest, BattlegroundProcessResurrectSkipsLivingAndOutOfRangePlayers)
{
    JoinBg();
    TestSpiritNpc* guide = SpawnNpc(9817, TEST_SPIRIT_GUIDE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITGUIDE, 102.0f, 100.0f);

    // Living player somehow queued is skipped.
    Bg->AddPlayerToResurrectQueue(guide->GetGUID(), Actor->GetGUID());
    Bg->CallProcessResurrect(30 * IN_MILLISECONDS);
    Bg->CallProcessResurrect(600);
    EXPECT_TRUE(ResurrectTracker::ResurrectedPlayers.empty());

    // Ghost that walked out of range before tick is skipped.
    MakeGhost();
    Actor->Relocate(140.0f, 100.0f, 0.0f, 0.0f);
    Bg->AddPlayerToResurrectQueue(guide->GetGUID(), Actor->GetGUID());
    Bg->CallProcessResurrect(30 * IN_MILLISECONDS);
    Bg->CallProcessResurrect(600);
    EXPECT_TRUE(ResurrectTracker::ResurrectedPlayers.empty());

    // Ghost within range is resurrected.
    Actor->Relocate(110.0f, 100.0f, 0.0f, 0.0f);
    Bg->AddPlayerToResurrectQueue(guide->GetGUID(), Actor->GetGUID());
    Bg->CallProcessResurrect(30 * IN_MILLISECONDS);
    Bg->CallProcessResurrect(600);
    ASSERT_EQ(ResurrectTracker::ResurrectedPlayers.size(), 1u);
    EXPECT_EQ(ResurrectTracker::ResurrectedPlayers[0], Actor->GetGUID());
}

// Resurrect response corpse-reclaim delay checks

TEST_F(SpiritHealerChecksTest, ResurrectResponseRejectsEarlyAcceptDuringCorpseDelay)
{
    MakeUnreleasedDead();
    GameTime::UpdateGameTimers();
    Actor->SendCorpseReclaimDelay(30 * IN_MILLISECONDS);

    ObjectGuid casterGuid = ObjectGuid::Create<HighGuid::Player>(9999);
    Actor->setResurrectRequestData(casterGuid, 0, 100.0f, 100.0f, 0.0f, 500, 500);

    SendResurrectResponse(Actor, casterGuid, 1);

    EXPECT_TRUE(ResurrectTracker::ResurrectedPlayers.empty());
    EXPECT_FALSE(Actor->GetMovementMgr().IsBeingTeleported());
    EXPECT_FALSE(Actor->isResurrectRequested());
    ASSERT_EQ(ResurrectFailedCapture::PacketSizes.size(), 1u);
    EXPECT_EQ(ResurrectFailedCapture::PacketSizes[0], 0u);
}

TEST_F(SpiritHealerChecksTest, ResurrectResponseAllowsAcceptWhenDelayIsZero)
{
    MakeUnreleasedDead();
    GameTime::UpdateGameTimers();
    Actor->SendCorpseReclaimDelay(0);

    ObjectGuid casterGuid = ObjectGuid::Create<HighGuid::Player>(9999);
    Actor->setResurrectRequestData(casterGuid, 0, 100.0f, 100.0f, 0.0f, 500, 500);

    SendResurrectResponse(Actor, casterGuid, 1);

    EXPECT_TRUE(Actor->GetMovementMgr().IsBeingTeleported() || !ResurrectTracker::ResurrectedPlayers.empty());
}

TEST_F(SpiritHealerChecksTest, ResurrectResponseAllowsNoTimerSpellDuringCorpseDelay)
{
    MakeUnreleasedDead();
    GameTime::UpdateGameTimers();
    Actor->SendCorpseReclaimDelay(30 * IN_MILLISECONDS);

    ObjectGuid casterGuid = ObjectGuid::Create<HighGuid::Player>(9999);
    Actor->setResurrectRequestData(casterGuid, 0, 100.0f, 100.0f, 0.0f, 500, 500, false);

    SendResurrectResponse(Actor, casterGuid, 1);

    EXPECT_TRUE(Actor->GetMovementMgr().IsBeingTeleported() || !ResurrectTracker::ResurrectedPlayers.empty());
}

TEST_F(SpiritHealerChecksTest, ResurrectResponseAllowsAcceptInArenaDuringCorpseDelay)
{
    JoinBg(true);
    MakeUnreleasedDead();
    GameTime::UpdateGameTimers();
    Actor->SendCorpseReclaimDelay(30 * IN_MILLISECONDS);

    ObjectGuid casterGuid = ObjectGuid::Create<HighGuid::Player>(9999);
    Actor->setResurrectRequestData(casterGuid, 0, 100.0f, 100.0f, 0.0f, 500, 500, true);

    SendResurrectResponse(Actor, casterGuid, 1);

    EXPECT_TRUE(Actor->GetMovementMgr().IsBeingTeleported() || !ResurrectTracker::ResurrectedPlayers.empty());
}

TEST_F(SpiritHealerChecksTest, ResurrectResponseDeclineClearsOfferDuringPreventResurrection)
{
    MakeUnreleasedDead();
    ObjectGuid casterGuid = ObjectGuid::Create<HighGuid::Player>(9999);
    Actor->setResurrectRequestData(casterGuid, 0, 100.0f, 100.0f, 0.0f, 500, 500);
    ASSERT_NO_FATAL_FAILURE(ApplyPreventResurrectionAura());

    SendResurrectResponse(Actor, casterGuid, 0);

    EXPECT_FALSE(Actor->isResurrectRequested());
    EXPECT_TRUE(ResurrectTracker::ResurrectedPlayers.empty());
    EXPECT_TRUE(ResurrectFailedCapture::PacketSizes.empty());
}

TEST_F(SpiritHealerChecksTest, ResurrectResponseAcceptClearsOfferAndNotifiesDuringPreventResurrection)
{
    MakeUnreleasedDead();
    ObjectGuid casterGuid = ObjectGuid::Create<HighGuid::Player>(9999);
    ObjectGuid otherGuid = ObjectGuid::Create<HighGuid::Player>(9998);
    Actor->setResurrectRequestData(casterGuid, 0, 100.0f, 100.0f, 0.0f, 500, 500);
    ASSERT_NO_FATAL_FAILURE(ApplyPreventResurrectionAura());

    // A mismatched caster GUID leaves the pending offer intact.
    SendResurrectResponse(Actor, otherGuid, 1);
    EXPECT_TRUE(Actor->isResurrectRequestedBy(casterGuid));
    EXPECT_TRUE(ResurrectFailedCapture::PacketSizes.empty());

    SendResurrectResponse(Actor, casterGuid, 1);

    EXPECT_TRUE(ResurrectTracker::ResurrectedPlayers.empty());
    EXPECT_FALSE(Actor->GetMovementMgr().IsBeingTeleported());
    EXPECT_FALSE(Actor->isResurrectRequested());
    ASSERT_EQ(ResurrectFailedCapture::PacketSizes.size(), 1u);
    EXPECT_EQ(ResurrectFailedCapture::PacketSizes[0], 0u);
}

// Spirit healer activation ghost checks

TEST_F(SpiritHealerChecksTest, SpiritHealerActivateRejectsLivingPlayer)
{
    TestSpiritNpc* healer = SpawnNpc(9820, TEST_SPIRIT_HEALER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITHEALER, 102.0f, 100.0f);

    SendSpiritHealerActivate(Actor, healer->GetGUID());

    EXPECT_TRUE(ResurrectTracker::ResurrectedPlayers.empty());
}

TEST_F(SpiritHealerChecksTest, SpiritHealerActivateRejectsUnreleasedCorpse)
{
    MakeUnreleasedDead();
    TestSpiritNpc* healer = SpawnNpc(9821, TEST_SPIRIT_HEALER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITHEALER, 102.0f, 100.0f);

    SendSpiritHealerActivate(Actor, healer->GetGUID());

    EXPECT_TRUE(ResurrectTracker::ResurrectedPlayers.empty());
}

TEST_F(SpiritHealerChecksTest, SpiritHealerActivateAcceptsGhost)
{
    MakeGhost();
    TestSpiritNpc* healer = SpawnNpc(9822, TEST_SPIRIT_HEALER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITHEALER, 102.0f, 100.0f);

    SendSpiritHealerActivate(Actor, healer->GetGUID());

    ASSERT_EQ(ResurrectTracker::ResurrectedPlayers.size(), 1u);
    EXPECT_EQ(ResurrectTracker::ResurrectedPlayers[0], Actor->GetGUID());
}
