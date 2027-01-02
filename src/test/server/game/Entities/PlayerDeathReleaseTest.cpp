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
#include "BattlegroundAB.h"
#include "BattlegroundMgr.h"
#include "CellImpl.h"
#include "Corpse.h"
#include "DatabaseEnv.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "GameGraveyard.h"
#include "MapMgr.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "PassiveAI.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ZONE_ID        = 65001;
constexpr uint32 TEST_BG_INSTANCE_ID = 9877;
constexpr uint32 TEST_MODEL_ID       = 98766;

constexpr uint32 REMOVE_INSIGNIA     = 22027;
constexpr uint32 REINCARNATION       = 20608;
constexpr uint32 REINCARNATION_CAST  = 21169;
constexpr uint32 GLYPH_RENEWED_LIFE  = 58059;

constexpr uint32 GRAVEYARD_NEAR      = 990001;
constexpr uint32 GRAVEYARD_FAR       = 990002;
constexpr uint32 GRAVEYARD_SCRIPTED  = 990003;
constexpr uint32 GRAVEYARD_HORDE     = 990004;
constexpr uint32 GRAVEYARD_EBON_HOLD = 1369;

struct SentPacket
{
    WorldSession* Session = nullptr;
    WorldPacket Packet;
};

class DeathPacketCapture : public ServerScript
{
public:
    DeathPacketCapture() : ServerScript("DeathPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Active && (packet.GetOpcode() == SMSG_DEATH_RELEASE_LOC ||
                       packet.GetOpcode() == SMSG_PRE_RESURRECT ||
                       packet.GetOpcode() == SMSG_FORCED_DEATH_UPDATE ||
                       packet.GetOpcode() == SMSG_PET_SPELLS))
            Packets.push_back({ session, packet });
    }

    inline static bool Active = false;
    inline static std::vector<SentPacket> Packets;
};

// Sends every release to GRAVEYARD_SCRIPTED while it is active
class GraveyardRedirect : public PlayerScript
{
public:
    GraveyardRedirect() : PlayerScript("DeathReleaseGraveyardRedirect", { PLAYERHOOK_ON_BEFORE_CHOOSE_GRAVEYARD }) { }

    void OnPlayerBeforeChooseGraveyard(Player* /*player*/, TeamId /*teamId*/, bool /*nearCorpse*/,
        uint32& graveyardOverride) override
    {
        if (!Active)
            return;

        ++Calls;
        graveyardOverride = GRAVEYARD_SCRIPTED;
    }

    inline static bool Active = false;
    inline static uint32 Calls = 0;
};

// Collects the bones in the visited cells
struct BonesCollector
{
    std::vector<Corpse*> Bones;

    void Visit(CorpseMapType& corpses)
    {
        for (GridReference<Corpse>& ref : corpses)
            Bones.push_back(ref.GetSource());
    }

    template<class T>
    void Visit(GridRefMgr<T>&) { }
};

class PlayerDeathReleaseTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        ScriptRegistry<AllBattlegroundScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);

        static bool registered = false;
        if (!std::exchange(registered, true))
        {
            new DeathPacketCapture();
            new GraveyardRedirect();
        }

        // Creating the corpse looks up the size of the player
        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_MODEL_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, displayInfo);
    }

    static void TearDownTestSuite()
    {
        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        AddGraveyard(GRAVEYARD_NEAR, 150.0f, TEAM_ALLIANCE);
        AddGraveyard(GRAVEYARD_FAR, 900.0f, TEAM_ALLIANCE);
        AddGraveyard(GRAVEYARD_SCRIPTED, 500.0f, TEAM_ALLIANCE);
        AddGraveyard(GRAVEYARD_HORDE, 110.0f, TEAM_HORDE);

        Actor = CreatePlayer(9901, "ReleaseActor");
        Viewer = CreatePlayer(9902, "ReleaseViewer");
        ObjectAccessor::AddObject<Player>(Actor);
        Actor->GetObjectVisibilityContainer().GetVisiblePlayersMap()[Viewer->GetGUID()] = Viewer;

        DeathPacketCapture::Packets.clear();
        DeathPacketCapture::Active = true;
        GraveyardRedirect::Calls = 0;
    }

    void TearDown() override
    {
        DeathPacketCapture::Active = false;
        DeathPacketCapture::Packets.clear();
        GraveyardRedirect::Active = false;

        if (Corpse* corpse = Actor->GetCorpse())
        {
            GetTestMap()->RemoveCorpse(corpse);
            delete corpse;
        }

        for (TestCreature* summon : _summons)
        {
            summon->RemoveCharmedBy(nullptr);
            summon->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->GetObjectsStore().Remove<Creature>(summon->GetGUID());
        }
        _summons.clear();

        Actor->SetMover(Actor);
        Actor->GetObjectVisibilityContainer().CleanVisibilityReferences();
        Actor->GetObjectVisibilityContainer().GetVisiblePlayersMap().clear();
        ObjectAccessor::RemoveObject<Player>(Actor);
        Actor->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, 0, false, false, TEAM_NEUTRAL);

        if (Bg)
        {
            sBattlegroundMgr->RemoveBattleground(Bg->GetBgTypeID(), TEST_BG_INSTANCE_ID);
            Bg->SetBgMap(nullptr);
            Bg.reset();
        }

        for (auto const& [id, teamId] : _graveyards)
        {
            sGraveyard->RemoveGraveyardLink(id, TEST_ZONE_ID, teamId, false);
            Graveyards().erase(id);
        }

        const_cast<MapEntry*>(GetTestMap()->GetEntry())->linked_zone = 0;
        sAreaTableStore.SetEntry(TEST_ZONE_ID, nullptr);
        IntegrationTestFixture::TearDown();
    }

    static Graveyard::GraveyardContainer& Graveyards()
    {
        return const_cast<Graveyard::GraveyardContainer&>(sGraveyard->GetGraveyardData());
    }

    void AddGraveyard(uint32 id, float x, TeamId teamId)
    {
        GraveyardStruct& graveyard = Graveyards()[id];
        graveyard.ID = id;
        graveyard.Map = 0;
        graveyard.x = x;
        graveyard.y = 100.0f;
        graveyard.z = 5.0f;
        sGraveyard->AddGraveyardLink(id, TEST_ZONE_ID, teamId, false);
        _graveyards.emplace_back(id, teamId);
    }

    TestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, char const* name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetRaceForTest(RACE_HUMAN);
        player->setTeamId(TEAM_ALLIANCE);
        player->SetDisplayId(TEST_MODEL_ID);
        player->SetNativeDisplayId(TEST_MODEL_ID);
        player->SetZoneAndAreaForTest(TEST_ZONE_ID, TEST_ZONE_ID);
        player->SetMaxHealth(1000);
        player->SetHealth(1000);
        player->SetLevel(30);
        player->Relocate(100.0f, 100.0f, 0.0f, 0.0f);
        // Relocate marks the zone as outdated
        player->SetZoneAndAreaForTest(TEST_ZONE_ID, TEST_ZONE_ID);
        return player;
    }

    void ExpectReleaseLeavesNoBones()
    {
        // Deleting a corpse queues a statement
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
        // Corpses are saved to the database elsewhere
        GetTestMap()->SetMapType(MAP_BATTLEGROUND);
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DEATH_BONES_BG_OR_ARENA)).WillByDefault(Return(true));
        // Bones only appear in a loaded grid
        GetTestMap()->LoadGrid(Actor->GetPositionX(), Actor->GetPositionY());
        // The map has no terrain to read the zone from
        const_cast<MapEntry*>(GetTestMap()->GetEntry())->linked_zone = TEST_ZONE_ID;

        Die();
        Actor->BuildPlayerRepop();
        ASSERT_NE(Actor->GetCorpse(), nullptr);
        WorldLocation const place = Actor->GetWorldLocation();

        Actor->RepopAtGraveyard();
        EXPECT_TRUE(Actor->IsAlive());

        BonesCollector collector;
        Cell::VisitObjects(place.GetPositionX(), place.GetPositionY(), GetTestMap(), collector, 1.0f);
        EXPECT_TRUE(collector.Bones.empty());

        for (Corpse* bones : collector.Bones)
        {
            GetTestMap()->RemoveCorpse(bones);
            delete bones;
        }

        while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
            delete operation;
    }

    bool IsRemoveInsigniaTarget(Corpse* corpse)
    {
        std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
            .WithId(REMOVE_INSIGNIA)
            .WithEffect(EFFECT_0, SPELL_EFFECT_SKIN_PLAYER_CORPSE)
            .BuildUnique();
        Spell spell(Viewer, info.get(), TRIGGERED_NONE);
        spell.m_targets.SetCorpseTarget(corpse);
        return spell.CheckEffectTarget(Actor, EFFECT_0);
    }

    void JoinBattleground(std::unique_ptr<Battleground> bg, bool arena, TeamId bgTeamId)
    {
        Bg = std::move(bg);
        Bg->SetBgTypeID(arena ? BATTLEGROUND_NA : BATTLEGROUND_AB);
        Bg->SetArenaorBGType(arena);
        Bg->SetInstanceID(TEST_BG_INSTANCE_ID);
        Bg->SetBgMap(reinterpret_cast<BattlegroundMap*>(GetTestMap()));
        sBattlegroundMgr->AddBattleground(Bg.get());
        Actor->SetBattlegroundId(TEST_BG_INSTANCE_ID, Bg->GetBgTypeID(), 0, false, false, bgTeamId);
    }

    void Die()
    {
        Actor->SetHealth(0);
        Actor->setDeathState(DeathState::JustDied);
        Actor->KillPlayer();
    }

    static std::vector<WorldPacket> Sent(Player const* receiver, uint16 opcode)
    {
        std::vector<WorldPacket> result;
        for (SentPacket const& sent : DeathPacketCapture::Packets)
            if (sent.Session == receiver->GetSession() && sent.Packet.GetOpcode() == opcode)
                result.push_back(sent.Packet);

        return result;
    }

    static void ExpectReleasePosition(WorldPacket packet, uint32 graveyardId)
    {
        GraveyardStruct const* graveyard = sGraveyard->GetGraveyard(graveyardId);
        ASSERT_NE(graveyard, nullptr);
        ASSERT_EQ(packet.size(), 16u);

        uint32 mapId = 0;
        float x = 0.0f, y = 0.0f, z = 0.0f;
        packet >> mapId >> x >> y >> z;
        EXPECT_EQ(mapId, graveyard->Map);
        EXPECT_FLOAT_EQ(x, graveyard->x);
        EXPECT_FLOAT_EQ(y, graveyard->y);
        EXPECT_FLOAT_EQ(z, graveyard->z);
    }

    TestCreature* SpawnSummon(ObjectGuid::LowType guidLow, uint32 entry, ObjectGuid ownerGuid)
    {
        TestCreature* creature = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
        creature->SetEntry(entry);
        creature->SetOwnerGUID(ownerGuid);
        creature->Relocate(100.0f, 100.0f, 0.0f, 0.0f);
        creature->InitCharmInfo();
        creature->AIM_Initialize(new NullCreatureAI(creature));
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        Actor->GetObjectVisibilityContainer().LinkWorldObjectVisibility(creature);
        _summons.push_back(creature);
        return creature;
    }

    TestPlayer* Actor = nullptr;
    TestPlayer* Viewer = nullptr;
    std::unique_ptr<Battleground> Bg;

private:
    std::vector<std::pair<uint32, TeamId>> _graveyards;
    std::vector<TestCreature*> _summons;
};
}

TEST_F(PlayerDeathReleaseTest, DeathSendsTheReleasePosition)
{
    Die();

    std::vector<WorldPacket> const sent = Sent(Actor, SMSG_DEATH_RELEASE_LOC);
    ASSERT_EQ(sent.size(), 1u);
    ExpectReleasePosition(sent[0], GRAVEYARD_NEAR);
    EXPECT_TRUE(Sent(Viewer, SMSG_DEATH_RELEASE_LOC).empty());
}

// An area can have a graveyard for each team, in any order
TEST_F(PlayerDeathReleaseTest, AnAreaCanHaveAGraveyardForEachTeam)
{
    constexpr uint32 TEST_AREA_ID = 990010;
    sGraveyard->AddGraveyardLink(GRAVEYARD_HORDE, TEST_AREA_ID, TEAM_HORDE, false);
    sGraveyard->AddGraveyardLink(GRAVEYARD_FAR, TEST_AREA_ID, TEAM_ALLIANCE, false);

    GraveyardStruct const* alliance = sGraveyard->GetClosestGraveyard(0, 100.0f, 100.0f, 0.0f, TEAM_ALLIANCE,
        TEST_AREA_ID, TEST_ZONE_ID);
    GraveyardStruct const* horde = sGraveyard->GetClosestGraveyard(0, 100.0f, 100.0f, 0.0f, TEAM_HORDE,
        TEST_AREA_ID, TEST_ZONE_ID);

    sGraveyard->RemoveGraveyardLink(GRAVEYARD_HORDE, TEST_AREA_ID, TEAM_HORDE, false);
    sGraveyard->RemoveGraveyardLink(GRAVEYARD_FAR, TEST_AREA_ID, TEAM_ALLIANCE, false);

    ASSERT_NE(alliance, nullptr);
    EXPECT_EQ(alliance->ID, GRAVEYARD_FAR);
    ASSERT_NE(horde, nullptr);
    EXPECT_EQ(horde->ID, GRAVEYARD_HORDE);
}

// nearCorpse takes zone and area from the corpse's position, not the ghost's
TEST_F(PlayerDeathReleaseTest, NearCorpseUsesTheAreaOfTheCorpse)
{
    constexpr uint32 TEST_AREA_ID = 65002;
    constexpr uint32 GRAVEYARD_AREA = 990005;

    auto* area = new AreaTableEntry{};
    area->ID = TEST_AREA_ID;
    area->zone = TEST_ZONE_ID;
    sAreaTableStore.SetEntry(TEST_AREA_ID, area);

    GraveyardStruct& areaGraveyard = Graveyards()[GRAVEYARD_AREA];
    areaGraveyard.ID = GRAVEYARD_AREA;
    areaGraveyard.Map = 0;
    areaGraveyard.x = 800.0f;
    areaGraveyard.y = 100.0f;
    areaGraveyard.z = 5.0f;
    sGraveyard->AddGraveyardLink(GRAVEYARD_AREA, TEST_AREA_ID, TEAM_ALLIANCE, false);

    // Map::GetAreaId falls back to linked_zone without map files; instanceable skips DB loads in CreateBaseMap
    MapEntry* mapEntry = const_cast<MapEntry*>(sMapStore.LookupEntry(0));
    uint32 const oldMapType = mapEntry->map_type;
    uint32 const oldLinkedZone = mapEntry->linked_zone;
    mapEntry->map_type = MAP_BATTLEGROUND;
    mapEntry->linked_zone = TEST_AREA_ID;

    // Corpses are saved to the database elsewhere
    GetTestMap()->SetMapType(MAP_BATTLEGROUND);
    Die();
    Actor->BuildPlayerRepop();

    // Move the ghost out of the area into the surrounding zone
    Actor->Relocate(500.0f, 100.0f, 0.0f, 0.0f);
    Actor->SetZoneAndAreaForTest(TEST_ZONE_ID, TEST_ZONE_ID);

    GraveyardStruct const* nearCorpse = sGraveyard->GetClosestGraveyard(Actor, TEAM_ALLIANCE, true);
    GraveyardStruct const* nearGhost = sGraveyard->GetClosestGraveyard(Actor, TEAM_ALLIANCE, false);
    uint32 const nearCorpseId = nearCorpse ? nearCorpse->ID : 0;
    uint32 const nearGhostId = nearGhost ? nearGhost->ID : 0;

    sMapMgr->UnloadAll();
    mapEntry->map_type = oldMapType;
    mapEntry->linked_zone = oldLinkedZone;
    sAreaTableStore.SetEntry(TEST_AREA_ID, nullptr);
    sGraveyard->RemoveGraveyardLink(GRAVEYARD_AREA, TEST_AREA_ID, TEAM_ALLIANCE, false);
    Graveyards().erase(GRAVEYARD_AREA);

    EXPECT_EQ(nearCorpseId, GRAVEYARD_AREA);
    EXPECT_EQ(nearGhostId, GRAVEYARD_SCRIPTED);
}

// The graveyard on the ground below Acherus is not only for death knights
TEST_F(PlayerDeathReleaseTest, EveryClassUsesTheEbonHoldGraveyard)
{
    AddGraveyard(GRAVEYARD_EBON_HOLD, 120.0f, TEAM_NEUTRAL);
    ASSERT_NE(Actor->getClass(), CLASS_DEATH_KNIGHT);

    Die();

    std::vector<WorldPacket> const sent = Sent(Actor, SMSG_DEATH_RELEASE_LOC);
    ASSERT_EQ(sent.size(), 1u);
    ExpectReleasePosition(sent[0], GRAVEYARD_EBON_HOLD);
}

TEST_F(PlayerDeathReleaseTest, OnlyTheReleaseAsksTheGraveyardHook)
{
    GraveyardRedirect::Active = true;

    Die();

    std::vector<WorldPacket> sent = Sent(Actor, SMSG_DEATH_RELEASE_LOC);
    ASSERT_EQ(sent.size(), 1u);
    ExpectReleasePosition(sent[0], GRAVEYARD_NEAR);
    EXPECT_EQ(GraveyardRedirect::Calls, 0u);

    Actor->RepopAtGraveyard();

    sent = Sent(Actor, SMSG_DEATH_RELEASE_LOC);
    ASSERT_EQ(sent.size(), 2u);
    ExpectReleasePosition(sent[1], GRAVEYARD_SCRIPTED);
    EXPECT_EQ(GraveyardRedirect::Calls, 1u);
}

TEST_F(PlayerDeathReleaseTest, ArenaDeathUsesTheArenaTeamAndNotTheHook)
{
    GraveyardRedirect::Active = true;
    JoinBattleground(std::make_unique<Battleground>(), true, TEAM_HORDE);

    Die();

    std::vector<WorldPacket> const sent = Sent(Actor, SMSG_DEATH_RELEASE_LOC);
    ASSERT_EQ(sent.size(), 1u);
    ExpectReleasePosition(sent[0], GRAVEYARD_HORDE);
    EXPECT_EQ(GraveyardRedirect::Calls, 0u);
}

TEST_F(PlayerDeathReleaseTest, BattlegroundDeathAndReleaseAgree)
{
    // The battleground picks its own graveyard, not the one of the zone
    AddGraveyard(BG_AB_GraveyardIds[BG_AB_SPIRIT_ALIANCE], 300.0f, TEAM_ALLIANCE);
    JoinBattleground(std::make_unique<BattlegroundAB>(), false, TEAM_ALLIANCE);

    Die();
    Actor->RepopAtGraveyard();

    std::vector<WorldPacket> const sent = Sent(Actor, SMSG_DEATH_RELEASE_LOC);
    ASSERT_EQ(sent.size(), 2u);
    ExpectReleasePosition(sent[0], BG_AB_GraveyardIds[BG_AB_SPIRIT_ALIANCE]);
    ExpectReleasePosition(sent[1], BG_AB_GraveyardIds[BG_AB_SPIRIT_ALIANCE]);
}

TEST_F(PlayerDeathReleaseTest, ReleaseTellsObserversToDropMissiles)
{
    // Corpses are saved to the database elsewhere
    GetTestMap()->SetMapType(MAP_BATTLEGROUND);
    Die();
    Actor->BuildPlayerRepop();
    Actor->SetPlayerFlag(PLAYER_FLAGS_GHOST);
    // Leaving the ghost form is no second pre-resurrect
    Actor->ResurrectPlayer(0.5f);

    std::vector<WorldPacket> sent = Sent(Viewer, SMSG_PRE_RESURRECT);
    ASSERT_EQ(sent.size(), 1u);

    ObjectGuid guid;
    sent[0] >> guid.ReadAsPacked();
    EXPECT_EQ(guid, Actor->GetGUID());
    EXPECT_EQ(Sent(Actor, SMSG_PRE_RESURRECT).size(), 1u);
}

TEST_F(PlayerDeathReleaseTest, ReleaseInAnUnreachableAreaLeavesNoBones)
{
    auto* area = new AreaTableEntry{};
    area->ID = TEST_ZONE_ID;
    area->flags = AREA_FLAG_NEED_FLY;
    area->area_name[LOCALE_enUS] = "";
    sAreaTableStore.SetEntry(TEST_ZONE_ID, area);

    ExpectReleaseLeavesNoBones();
}

TEST_F(PlayerDeathReleaseTest, ReleaseBelowTheMapLeavesNoBones)
{
    Actor->Relocate(100.0f, 100.0f, -1000.0f, 0.0f);
    Actor->SetZoneAndAreaForTest(TEST_ZONE_ID, TEST_ZONE_ID);

    ExpectReleaseLeavesNoBones();
}

TEST_F(PlayerDeathReleaseTest, ResurrectionWithoutReleaseTellsEveryoneToDropMissiles)
{
    Die();
    Actor->ResurrectPlayer(0.5f);

    EXPECT_EQ(Sent(Actor, SMSG_PRE_RESURRECT).size(), 1u);
    EXPECT_EQ(Sent(Viewer, SMSG_PRE_RESURRECT).size(), 1u);
}

// The PvP flags are the state of the owner at the release. The bones keep the flags of the corpse, except for the
// lootable flag when the insignia was taken.
TEST_F(PlayerDeathReleaseTest, BonesKeepTheFlagsOfTheCorpse)
{
    struct Case
    {
        uint8 PvPState;
        uint32 PlayerFlags;
        bool Lootable;
        bool Insignia;
        uint32 CorpseFlags;
        uint32 BonesFlags;
    };

    constexpr uint8 PVP = UNIT_BYTE2_FLAG_PVP;
    constexpr uint8 FFA = UNIT_BYTE2_FLAG_FFA_PVP;
    constexpr uint32 HELM = PLAYER_FLAGS_HIDE_HELM;
    constexpr uint32 CLOAK = PLAYER_FLAGS_HIDE_CLOAK;
    Case const cases[] =
    {
        { 0,         0,            false, false, 0x00, 0x01 },
        { PVP,       0,            false, false, 0x04, 0x05 },
        { PVP | FFA, 0,            false, false, 0x44, 0x45 },
        { 0,         HELM,         false, false, 0x08, 0x09 },
        { PVP,       CLOAK,        false, false, 0x14, 0x15 },
        { PVP,       HELM | CLOAK, false, false, 0x1C, 0x1D },
        { PVP,       0,            true,  false, 0x24, 0x25 },
        { PVP,       0,            true,  true,  0x24, 0x05 },
        { PVP,       HELM | CLOAK, true,  true,  0x3C, 0x1D }
    };

    // Deleting a corpse queues a statement
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    // Corpses are saved to the database elsewhere
    GetTestMap()->SetMapType(MAP_BATTLEGROUND);
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DEATH_BONES_BG_OR_ARENA)).WillByDefault(Return(true));
    // Bones only appear in a loaded grid
    GetTestMap()->LoadGrid(Actor->GetPositionX(), Actor->GetPositionY());

    for (Case const& test : cases)
    {
        SCOPED_TRACE(testing::Message() << "corpse flags " << test.CorpseFlags << ", insignia " << test.Insignia);
        Actor->SetByteValue(UNIT_FIELD_BYTES_2, 1, test.PvPState);
        Actor->RemovePlayerFlag(PlayerFlags(HELM | CLOAK));
        Actor->SetPlayerFlag(PlayerFlags(test.PlayerFlags));
        Die();
        Actor->BuildPlayerRepop();
        // Later changes of the owner don't matter
        Actor->SetByteValue(UNIT_FIELD_BYTES_2, 1, test.PvPState ? 0 : PVP);

        Corpse* corpse = Actor->GetCorpse();
        ASSERT_NE(corpse, nullptr);
        // The release sets it in battlegrounds and Wintergrasp
        if (test.Lootable)
            corpse->SetFlag(CORPSE_FIELD_FLAGS, CORPSE_FLAG_LOOTABLE);
        EXPECT_EQ(corpse->GetUInt32Value(CORPSE_FIELD_FLAGS), test.CorpseFlags);
        EXPECT_EQ(IsRemoveInsigniaTarget(corpse), test.Lootable);

        Corpse* bones = GetTestMap()->ConvertCorpseToBones(Actor->GetGUID(), test.Insignia);
        ASSERT_NE(bones, nullptr);
        EXPECT_EQ(bones->GetUInt32Value(CORPSE_FIELD_FLAGS), test.BonesFlags);
        EXPECT_FALSE(IsRemoveInsigniaTarget(bones));

        GetTestMap()->RemoveCorpse(bones);
        delete bones;
    }

    while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
        delete operation;
}

TEST_F(PlayerDeathReleaseTest, RisenAllyEndResetsReleaseTimerOutdoorsOnly)
{
    constexpr uint32 NPC_RISEN_ALLY = 30230;
    constexpr uint32 NPC_RISEN_GHOUL = 26125;
    constexpr uint32 REMAINING_MS = 120 * IN_MILLISECONDS;

    Die();
    Actor->SetDeathTimerForTest(REMAINING_MS);

    // Other creatures do not reset the timer
    TestCreature* otherCreature = SpawnSummon(9910, NPC_RISEN_GHOUL, Actor->GetGUID());
    Actor->SetViewpoint(otherCreature, true);
    DeathPacketCapture::Packets.clear();
    Actor->SetViewpoint(otherCreature, false);
    EXPECT_EQ(Actor->GetDeathTimer(), REMAINING_MS);
    EXPECT_TRUE(Sent(Actor, SMSG_FORCED_DEATH_UPDATE).empty());

    // Instances do not count the release timer, so ending Raise Ally there does not reset or notify
    TestCreature* risenAlly = SpawnSummon(9912, NPC_RISEN_ALLY, Actor->GetGUID());
    GetTestMap()->SetIsDungeon(true);
    Actor->SetViewpoint(risenAlly, true);
    DeathPacketCapture::Packets.clear();
    Actor->SetViewpoint(risenAlly, false);
    EXPECT_EQ(Actor->GetDeathTimer(), REMAINING_MS);
    EXPECT_TRUE(Sent(Actor, SMSG_FORCED_DEATH_UPDATE).empty());

    // Outdoors: ending Raise Ally resets the 6-minute timer and notifies the client before clearing the control bar
    GetTestMap()->SetIsDungeon(false);
    ASSERT_TRUE(risenAlly->SetCharmedBy(Actor, CHARM_TYPE_POSSESS));
    DeathPacketCapture::Packets.clear();
    risenAlly->RemoveCharmedBy(Actor);

    EXPECT_EQ(Actor->GetDeathTimer(), 6u * MINUTE * IN_MILLISECONDS);
    std::vector<WorldPacket> const forcedUpdates = Sent(Actor, SMSG_FORCED_DEATH_UPDATE);
    ASSERT_EQ(forcedUpdates.size(), 1u);
    EXPECT_EQ(forcedUpdates[0].size(), 0u);

    auto forcedIt = std::find_if(DeathPacketCapture::Packets.begin(), DeathPacketCapture::Packets.end(),
        [this](SentPacket const& sent)
        {
            return sent.Session == Actor->GetSession() && sent.Packet.GetOpcode() == SMSG_FORCED_DEATH_UPDATE;
        });
    auto barClearIt = std::find_if(DeathPacketCapture::Packets.begin(), DeathPacketCapture::Packets.end(),
        [this](SentPacket const& sent)
        {
            return sent.Session == Actor->GetSession() && sent.Packet.GetOpcode() == SMSG_PET_SPELLS;
        });
    ASSERT_NE(forcedIt, DeathPacketCapture::Packets.end());
    ASSERT_NE(barClearIt, DeathPacketCapture::Packets.end());
    EXPECT_LT(forcedIt, barClearIt);
}

TEST_F(PlayerDeathReleaseTest, ReleaseSkipsRisenAllyTimerReset)
{
    constexpr uint32 NPC_RISEN_ALLY = 30230;
    constexpr uint32 REMAINING_MS = 120 * IN_MILLISECONDS;

    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
    TestCreature* risenAlly = SpawnSummon(9913, NPC_RISEN_ALLY, Actor->GetGUID());

    // Releasing spirit clears the release timer before ghoul cleanup so ending the ghoul does not restart it
    Die();
    Actor->SetDeathTimerForTest(REMAINING_MS);
    Actor->SetViewpoint(risenAlly, true);
    Actor->BuildPlayerRepop();
    EXPECT_EQ(Actor->GetDeathTimer(), 0u);

    DeathPacketCapture::Packets.clear();
    Actor->SetViewpoint(risenAlly, false);
    EXPECT_EQ(Actor->GetDeathTimer(), 0u);
    EXPECT_TRUE(Sent(Actor, SMSG_FORCED_DEATH_UPDATE).empty());

    while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
        delete operation;
}

TEST_F(PlayerDeathReleaseTest, ReincarnationIsOfferedOutsideOfArenasOnly)
{
    std::unique_ptr<SpellInfo> glyph = SpellInfoBuilder()
        .WithId(GLYPH_RENEWED_LIFE)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
        .BuildUnique();
    ASSERT_NE(Actor->AddAura(glyph.get(), 1 << EFFECT_0, Actor), nullptr);
    sSpellMgr->SetSpellInfoForTest(REINCARNATION, SpellInfoBuilder().WithId(REINCARNATION).Build());
    Actor->learnSpell(REINCARNATION, false);
    EXPECT_TRUE(Actor->HasSpell(REINCARNATION));

    for (uint32 mapType : { MAP_COMMON, MAP_BATTLEGROUND })
    {
        GetTestMap()->SetMapType(mapType);
        EXPECT_EQ(Actor->GetResurrectionSpellId(), REINCARNATION_CAST);
    }

    GetTestMap()->SetMapType(MAP_ARENA);
    EXPECT_EQ(Actor->GetResurrectionSpellId(), 0u);

    GetTestMap()->SetMapType(MAP_COMMON);
    Actor->RemoveAurasDueToSpell(GLYPH_RENEWED_LIFE);
    sSpellMgr->SetSpellInfoForTest(REINCARNATION, nullptr);
}
