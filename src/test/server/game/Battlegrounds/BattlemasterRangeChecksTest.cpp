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
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Item.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ArenaTeamScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <vector>

extern DBCStorage<PvPDifficultyEntry> sPvPDifficultyStore;

namespace
{
constexpr uint32 TEST_ARENA_MAP_ID = 559;
constexpr uint32 TEST_ARENA_BRACKET_ID = 90851;
constexpr uint32 TEST_BG_INSTANCE_ID = 90852;
constexpr uint32 TEST_BATTLEMASTER_ENTRY = 90853;
constexpr uint32 TEST_SPIRIT_GUIDE_ENTRY = 31842;
constexpr uint32 TEST_SPIRIT_HEALER_ENTRY = 6491;
constexpr uint32 TEST_INSIGNIA_ITEM_ID = 90854;
constexpr uint32 TEST_REMOVE_INSIGNIA_SPELL_ID = 22027;

class RangeCheckPacketCapture : public ServerScript
{
public:
    RangeCheckPacketCapture() : ServerScript("BattlemasterRangeCheckCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == TargetOpcode)
            Packets.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new RangeCheckPacketCapture();
    }

    static void Reset(WorldSession* session, uint16 opcode)
    {
        Session = session;
        TargetOpcode = opcode;
        Packets.clear();
    }

    inline static RangeCheckPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static uint16 TargetOpcode = 0;
    inline static std::vector<WorldPacket> Packets;
};

class TestInteractNpc : public TestCreature
{
public:
    void InitNpc(Map* map, ObjectGuid::LowType guidLow, uint32 entry, uint32 factionId, uint32 npcFlags,
        uint32 typeFlags = 0)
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
        _template.type_flags = typeFlags;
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

class BattlemasterRangeChecksTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ScriptRegistry<AllBattlegroundScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        ScriptRegistry<ArenaTeamScript>::InitEnabledHooksIfNeeded(ARENATEAMHOOK_END);
        RangeCheckPacketCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Actor = CreateTestPlayer(90860, "RangeActor");
        Actor->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Actor->SetLevel(80);
        Actor->SetMaxHealth(1000);
        Actor->SetHealth(1000);
        Actor->SetObjectScale(1.0f);
        Actor->Relocate(100.0f, 100.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Actor);

        sPvPDifficultyStore.SetEntry(TEST_ARENA_BRACKET_ID, new PvPDifficultyEntry(TEST_ARENA_MAP_ID, 7, 80, 80, 0));

        _removeInsigniaRange = {};
        _removeInsigniaRange.ID = 7;
        _removeInsigniaRange.RangeMax[0] = 10.0f;
        _removeInsigniaRange.RangeMax[1] = 10.0f;
        SpellInfo* removeInsignia = SpellInfoBuilder().WithId(TEST_REMOVE_INSIGNIA_SPELL_ID).Build();
        removeInsignia->RangeEntry = &_removeInsigniaRange;
        sSpellMgr->SetSpellInfoForTest(TEST_REMOVE_INSIGNIA_SPELL_ID, removeInsignia);

        _insigniaTemplate.ItemId = TEST_INSIGNIA_ITEM_ID;
        _insigniaTemplate.Class = ITEM_CLASS_TRADE_GOODS;
        _insigniaTemplate.Stackable = 20;
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_INSIGNIA_ITEM_ID)
            templates->resize(TEST_INSIGNIA_ITEM_ID + 1, nullptr);

        (*templates)[TEST_INSIGNIA_ITEM_ID] = &_insigniaTemplate;
    }

    void TearDown() override
    {
        RangeCheckPacketCapture::Reset(nullptr, 0);

        if (Actor)
        {
            if (Actor->InBattlegroundQueueForBattlegroundQueueType(BATTLEGROUND_QUEUE_2v2))
            {
                sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_2v2).RemovePlayer(Actor->GetGUID(), false);
                Actor->RemoveBattlegroundQueueId(BATTLEGROUND_QUEUE_2v2);
            }

            Actor->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, 0, false, false, TEAM_NEUTRAL);
            Actor->SetLootGUID(ObjectGuid::Empty);
            ObjectAccessor::RemoveObject<Player>(Actor);
        }

        if (_corpse)
        {
            GetTestMap()->GetObjectsStore().Remove<Corpse>(_corpse->GetGUID());
            _corpse->RemoveFromWorld();
            delete _corpse;
            _corpse = nullptr;
        }

        for (TestInteractNpc* npc : _npcs)
        {
            GetTestMap()->GetObjectsStore().Remove<Creature>(npc->GetGUID());
            delete npc;
        }
        _npcs.clear();

        sSpellMgr->SetSpellInfoForTest(TEST_REMOVE_INSIGNIA_SPELL_ID, nullptr);
        sPvPDifficultyStore.SetEntry(TEST_ARENA_BRACKET_ID, nullptr);

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_INSIGNIA_ITEM_ID] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    TestInteractNpc* SpawnNpc(ObjectGuid::LowType guidLow, uint32 entry, uint32 factionId, uint32 npcFlags,
        float x, float y, uint32 typeFlags = 0)
    {
        auto* npc = new TestInteractNpc();
        npc->InitNpc(GetTestMap(), guidLow, entry, factionId, npcFlags, typeFlags);
        npc->Relocate(x, y, 0.0f, 0.0f);
        npc->SetHomePosition(0.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(npc->GetGUID(), npc);
        _npcs.push_back(npc);
        return npc;
    }

    Corpse* SpawnLootableCorpse(ObjectGuid::LowType guidLow, float x, float y, uint32 gold = 0)
    {
        auto* corpse = new Corpse(CORPSE_BONES);
        EXPECT_TRUE(corpse->Create(guidLow, Actor));
        corpse->SetMap(GetTestMap());
        corpse->Relocate(x, y, 0.0f, 0.0f);
        corpse->AddToWorld();
        corpse->SetFlag(CORPSE_FIELD_DYNAMIC_FLAGS, CORPSE_DYNFLAG_LOOTABLE);
        corpse->loot.clear();
        corpse->loot.loot_type = LOOT_CORPSE;
        corpse->loot.gold = gold;
        corpse->loot.unlootedCount = 1;

        LootItem item{};
        item.itemid = TEST_INSIGNIA_ITEM_ID;
        item.itemIndex = 0;
        item.count = 1;
        item.is_counted = true;
        corpse->loot.items.push_back(item);

        GetTestMap()->GetObjectsStore().Insert<Corpse>(corpse->GetGUID(), corpse);
        _corpse = corpse;
        return corpse;
    }

    void SendBattlemasterHello(ObjectGuid guid)
    {
        WorldPacket pkt(CMSG_BATTLEMASTER_HELLO, 8);
        pkt << guid;
        Actor->GetSession()->HandleBattlemasterHelloOpcode(pkt);
    }

    void SendBattlemasterJoinArena(ObjectGuid guid)
    {
        WorldPacket pkt(CMSG_BATTLEMASTER_JOIN_ARENA, 11);
        pkt << guid << uint8(0) << uint8(0) << uint8(0);
        Actor->GetSession()->HandleBattlemasterJoinArena(pkt);
    }

    void SendAreaSpiritHealerQuery(ObjectGuid guid)
    {
        WorldPacket pkt(CMSG_AREA_SPIRIT_HEALER_QUERY, 8);
        pkt << guid;
        Actor->GetSession()->HandleAreaSpiritHealerQueryOpcode(pkt);
    }

    void SendAutostoreLootItem(uint8 slot)
    {
        WorldPacket pkt(CMSG_AUTOSTORE_LOOT_ITEM, 1);
        pkt << slot;
        Actor->GetSession()->HandleAutostoreLootItemOpcode(pkt);
    }

    void SendLootMoney()
    {
        WorldPacket pkt(CMSG_LOOT_MONEY, 0);
        Actor->GetSession()->HandleLootMoneyOpcode(pkt);
    }

    void SendLootRelease(ObjectGuid guid)
    {
        WorldPacket pkt(CMSG_LOOT_RELEASE, 8);
        pkt << guid;
        Actor->GetSession()->HandleLootReleaseOpcode(pkt);
    }

    TestPlayer* Actor = nullptr;

private:
    std::vector<TestInteractNpc*> _npcs;
    Corpse* _corpse = nullptr;
    ItemTemplate _insigniaTemplate{};
    SpellRangeEntry _removeInsigniaRange{};
    std::size_t _oldTemplateSize = 0;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(BattlemasterRangeChecksTest, BattlemasterHelloRequiresInteractableNpcInRange)
{
    Battleground bgTemplate;
    bgTemplate.SetBgTypeID(BATTLEGROUND_TYPE_NONE);
    bgTemplate.SetInstanceID(0);
    bgTemplate.SetLevelRange(10, 80);
    sBattlegroundMgr->AddBattleground(&bgTemplate);

    TestInteractNpc* farBm = SpawnNpc(90861, TEST_BATTLEMASTER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_BATTLEMASTER, 130.0f, 100.0f);
    TestInteractNpc* hostileBm = SpawnNpc(90862, TEST_BATTLEMASTER_ENTRY, TEST_FACTION_HOSTILE_TO_ALL,
        UNIT_NPC_FLAG_BATTLEMASTER, 103.0f, 100.0f);

    RangeCheckPacketCapture::Reset(Actor->GetSession(), SMSG_BATTLEFIELD_LIST);
    SendBattlemasterHello(farBm->GetGUID());
    EXPECT_TRUE(RangeCheckPacketCapture::Packets.empty());
    EXPECT_FLOAT_EQ(farBm->GetHomePosition().GetPositionX(), 0.0f);

    SendBattlemasterHello(hostileBm->GetGUID());
    EXPECT_TRUE(RangeCheckPacketCapture::Packets.empty());

    farBm->Relocate(103.0f, 100.0f, 0.0f, 0.0f);
    SendBattlemasterHello(farBm->GetGUID());
    EXPECT_EQ(RangeCheckPacketCapture::Packets.size(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(BattlemasterRangeChecksTest, BattlemasterJoinArenaRequiresInteractableNpcInRange)
{
    Battleground arenaTemplate;
    arenaTemplate.SetBgTypeID(BATTLEGROUND_AA);
    arenaTemplate.SetInstanceID(0);
    arenaTemplate.SetMapId(TEST_ARENA_MAP_ID);
    arenaTemplate.SetLevelRange(10, 80);
    arenaTemplate.SetArenaorBGType(true);
    sBattlegroundMgr->AddBattleground(&arenaTemplate);

    TestInteractNpc* farBm = SpawnNpc(90863, TEST_BATTLEMASTER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_BATTLEMASTER, 130.0f, 100.0f);
    TestInteractNpc* hostileBm = SpawnNpc(90864, TEST_BATTLEMASTER_ENTRY, TEST_FACTION_HOSTILE_TO_ALL,
        UNIT_NPC_FLAG_BATTLEMASTER, 103.0f, 100.0f);

    RangeCheckPacketCapture::Reset(Actor->GetSession(), SMSG_BATTLEFIELD_STATUS);
    SendBattlemasterJoinArena(farBm->GetGUID());
    EXPECT_FALSE(Actor->InBattlegroundQueue());
    EXPECT_TRUE(RangeCheckPacketCapture::Packets.empty());

    SendBattlemasterJoinArena(hostileBm->GetGUID());
    EXPECT_FALSE(Actor->InBattlegroundQueue());
    EXPECT_TRUE(RangeCheckPacketCapture::Packets.empty());

    farBm->Relocate(103.0f, 100.0f, 0.0f, 0.0f);
    SendBattlemasterJoinArena(farBm->GetGUID());
    EXPECT_TRUE(Actor->InBattlegroundQueueForBattlegroundQueueType(BATTLEGROUND_QUEUE_2v2));
    EXPECT_EQ(RangeCheckPacketCapture::Packets.size(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(BattlemasterRangeChecksTest, AreaSpiritHealerQueryRequiresGhostAndFriendlySpiritGuideInRange)
{
    Battleground bg;
    bg.SetBgTypeID(BATTLEGROUND_WS);
    bg.SetInstanceID(TEST_BG_INSTANCE_ID);
    bg.SetBgMap(reinterpret_cast<BattlegroundMap*>(GetTestMap()));
    sBattlegroundMgr->AddBattleground(&bg);
    Actor->SetBattlegroundId(TEST_BG_INSTANCE_ID, BATTLEGROUND_WS, 0, false, false, TEAM_ALLIANCE);

    TestInteractNpc* guide = SpawnNpc(90865, TEST_SPIRIT_GUIDE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITGUIDE, 110.0f, 100.0f, CREATURE_TYPE_FLAG_VISIBLE_TO_GHOSTS);
    TestInteractNpc* healer = SpawnNpc(90866, TEST_SPIRIT_HEALER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS,
        UNIT_NPC_FLAG_SPIRITHEALER, 110.0f, 100.0f, CREATURE_TYPE_FLAG_VISIBLE_TO_GHOSTS);
    TestInteractNpc* hostileGuide = SpawnNpc(90867, TEST_SPIRIT_GUIDE_ENTRY, TEST_FACTION_HOSTILE_TO_ALL,
        UNIT_NPC_FLAG_SPIRITGUIDE, 110.0f, 100.0f, CREATURE_TYPE_FLAG_VISIBLE_TO_GHOSTS);

    RangeCheckPacketCapture::Reset(Actor->GetSession(), SMSG_AREA_SPIRIT_HEALER_TIME);

    // Living player cannot query the spirit guide.
    SendAreaSpiritHealerQuery(guide->GetGUID());
    EXPECT_TRUE(RangeCheckPacketCapture::Packets.empty());

    Actor->setDeathState(DeathState::Dead);
    Actor->SetPlayerFlag(PLAYER_FLAGS_GHOST);

    // Non-guide spirit healer and hostile spirit guide do not answer the area query.
    SendAreaSpiritHealerQuery(healer->GetGUID());
    SendAreaSpiritHealerQuery(hostileGuide->GetGUID());
    EXPECT_TRUE(RangeCheckPacketCapture::Packets.empty());

    // Out-of-range friendly spirit guide does not answer.
    guide->Relocate(130.0f, 100.0f, 0.0f, 0.0f);
    SendAreaSpiritHealerQuery(guide->GetGUID());
    EXPECT_TRUE(RangeCheckPacketCapture::Packets.empty());

    // Friendly spirit guide within AREA_SPIRIT_HEALER_RANGE answers.
    guide->Relocate(120.0f, 100.0f, 0.0f, 0.0f);
    SendAreaSpiritHealerQuery(guide->GetGUID());
    EXPECT_EQ(RangeCheckPacketCapture::Packets.size(), 1u);

    bg.SetBgMap(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(BattlemasterRangeChecksTest, CorpseAutostoreLootUsesRemoveInsigniaRange)
{
    Corpse* corpse = SpawnLootableCorpse(90868, 130.0f, 100.0f);
    Actor->SetLootGUID(corpse->GetGUID());

    RangeCheckPacketCapture::Reset(Actor->GetSession(), SMSG_LOOT_RELEASE_RESPONSE);
    SendAutostoreLootItem(0);
    EXPECT_FALSE(Actor->HasItemCount(TEST_INSIGNIA_ITEM_ID, 1));
    EXPECT_TRUE(Actor->GetLootGUID().IsEmpty());
    EXPECT_EQ(RangeCheckPacketCapture::Packets.size(), 1u);

    RangeCheckPacketCapture::Packets.clear();
    corpse->Relocate(112.0f, 100.0f, 0.0f, 0.0f);
    corpse->SetFlag(CORPSE_FIELD_DYNAMIC_FLAGS, CORPSE_DYNFLAG_LOOTABLE);
    corpse->loot.loot_type = LOOT_CORPSE;
    corpse->loot.unlootedCount = 1;
    LootItem item{};
    item.itemid = TEST_INSIGNIA_ITEM_ID;
    item.itemIndex = 0;
    item.count = 1;
    item.is_counted = true;
    corpse->loot.items.push_back(item);
    Actor->SetLootGUID(corpse->GetGUID());
    SendAutostoreLootItem(0);
    EXPECT_TRUE(Actor->HasItemCount(TEST_INSIGNIA_ITEM_ID, 1));
    EXPECT_TRUE(RangeCheckPacketCapture::Packets.empty());
}

// cppcheck-suppress syntaxError
TEST_F(BattlemasterRangeChecksTest, CorpseLootMoneyUsesRemoveInsigniaRange)
{
    Corpse* corpse = SpawnLootableCorpse(90869, 130.0f, 100.0f, 500);
    Actor->SetMoney(0);
    Actor->SetLootGUID(corpse->GetGUID());

    RangeCheckPacketCapture::Reset(Actor->GetSession(), SMSG_LOOT_MONEY_NOTIFY);
    SendLootMoney();
    EXPECT_EQ(Actor->GetMoney(), 0u);
    EXPECT_TRUE(Actor->GetLootGUID().IsEmpty());
    EXPECT_TRUE(RangeCheckPacketCapture::Packets.empty());

    corpse->Relocate(112.0f, 100.0f, 0.0f, 0.0f);
    corpse->loot.loot_type = LOOT_CORPSE;
    corpse->loot.gold = 500;
    Actor->SetLootGUID(corpse->GetGUID());
    SendLootMoney();
    EXPECT_EQ(Actor->GetMoney(), 500u);
    EXPECT_EQ(corpse->loot.gold, 0u);
    EXPECT_EQ(RangeCheckPacketCapture::Packets.size(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(BattlemasterRangeChecksTest, CorpseLootReleaseClearsLootAtAnyDistance)
{
    Corpse* corpse = SpawnLootableCorpse(90870, 130.0f, 100.0f, 500);
    Actor->SetLootGUID(corpse->GetGUID());
    corpse->loot.AddLooter(Actor->GetGUID());

    RangeCheckPacketCapture::Reset(Actor->GetSession(), SMSG_LOOT_RELEASE_RESPONSE);
    SendLootRelease(corpse->GetGUID());
    EXPECT_TRUE(Actor->GetLootGUID().IsEmpty());
    EXPECT_EQ(RangeCheckPacketCapture::Packets.size(), 1u);
    EXPECT_TRUE(corpse->loot.empty());
    EXPECT_FALSE(corpse->HasFlag(CORPSE_FIELD_DYNAMIC_FLAGS, CORPSE_DYNFLAG_LOOTABLE));
    EXPECT_FALSE(corpse->loot.HasLooter(Actor->GetGUID()));
}
