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
#include "Creature.h"
#include "CreatureData.h"
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Field.h"
#include "GameObject.h"
#include "GameObjectData.h"
#include "Map.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Player.h"
#include "QuestDef.h"
#include "ReputationMgr.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstddef>
#include <cstdlib>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace
{
constexpr uint32 FACTION_ID_BOOTY_BAY = 21;
constexpr uint32 FACTION_ID_SPOREGGAR = 970;

constexpr uint32 FACTION_TEMPLATE_HUMAN = 1;
constexpr uint32 FACTION_TEMPLATE_FRIENDLY = 35;
constexpr uint32 FACTION_TEMPLATE_HORDE_GENERIC = 83;
constexpr uint32 FACTION_TEMPLATE_BOOTY_BAY_NPC = 120;
constexpr uint32 FACTION_TEMPLATE_SPOREGGAR_NPC = 1708;

constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr uint32 TEST_QUEST_ID = 99875;

constexpr uint32 BOOTY_BAY_NPC_ENTRY = 99831;
constexpr uint32 FRIENDLY_NPC_ENTRY = 99832;
constexpr uint32 HOSTILE_INTERACT_NPC_ENTRY = 99833;
constexpr uint32 GHOST_VISIBLE_NPC_ENTRY = 99834;
constexpr uint32 HOSTILE_GO_ENTRY = 99835;
constexpr uint32 UNFRIENDLY_GO_ENTRY = 99836;
constexpr uint32 FRIENDLY_GO_ENTRY = 99837;

class SimpleQuest : public Quest
{
public:
    explicit SimpleQuest(uint32 questId) : Quest(EmptyFields())
    {
        Id = questId;
        Method = 2;
        Level = 64;
        MinLevel = 62;
    }

private:
    static ::Field* EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields.data();
    }
};

class GhostVisibleTestCreature : public TestCreature
{
public:
    GhostVisibleTestCreature(ObjectGuid::LowType guidLow, uint32 entry, uint32 factionTemplate, Map* map)
    {
        ForceInitValues(guidLow, entry);
        _savedInfo = m_creatureInfo;
        _template = *m_creatureInfo;
        _template.Entry = entry;
        _template.faction = factionTemplate;
        _template.type_flags = CREATURE_TYPE_FLAG_VISIBLE_TO_GHOSTS;
        m_creatureInfo = &_template;

        SetTestMap(map);
        SetInWorld(true);
        SetAlive(true);
        SetPhase(1);
        SetEntry(entry);
        SetFaction(factionTemplate);
        SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        map->GetObjectsStore().Insert<Creature>(GetGUID(), this);
    }

    ~GhostVisibleTestCreature() override
    {
        m_creatureInfo = _savedInfo;
    }

    void Cleanup()
    {
        GetMap()->GetObjectsStore().Remove<Creature>(GetGUID());
        CleanupCombatState();
    }

private:
    CreatureTemplate _template{};
    CreatureTemplate const* _savedInfo = nullptr;
};

class TestMarkerGameObject : public GameObject
{
public:
    TestMarkerGameObject(ObjectGuid::LowType guidLow, uint32 entry, uint32 factionTemplate, Map* map)
    {
        _template.entry = entry;
        _template.type = GAMEOBJECT_TYPE_QUESTGIVER;
        Object::_Create(guidLow, entry, HighGuid::GameObject);
        SetEntry(entry);
        m_goInfo = &_template;
        SetMap(map);
        Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        SetPhaseMask(1, false);
        SetGoType(GAMEOBJECT_TYPE_QUESTGIVER);
        SetUInt32Value(GAMEOBJECT_FACTION, factionTemplate);
        m_lootState = GO_READY;
        Object::AddToWorld();
        map->GetObjectsStore().Insert<GameObject>(GetGUID(), this);
    }

    void Cleanup()
    {
        GetMap()->GetObjectsStore().Remove<GameObject>(GetGUID());
        if (IsInWorld())
            Object::RemoveFromWorld();

        m_goInfo = nullptr;
        ResetMap();
    }

private:
    GameObjectTemplate _template{};
};

class QuestGiverStatusMarkerCapture : public ServerScript
{
public:
    QuestGiverStatusMarkerCapture() : ServerScript("QuestGiverStatusMarkerCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != TargetSession)
            return;

        uint16 const op = packet.GetOpcode();
        if (op == SMSG_QUESTGIVER_STATUS_MULTIPLE || op == SMSG_QUESTGIVER_STATUS)
            Sent.push_back(packet);
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new QuestGiverStatusMarkerCapture();

        TargetSession = session;
        Sent.clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
        TargetSession = nullptr;
        Sent.clear();
    }

    inline static QuestGiverStatusMarkerCapture* Instance = nullptr;
    inline static WorldSession* TargetSession = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Sent;
};

class QuestGiverStatusMarkerTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            GTEST_SKIP() << "AC_DATA_DIR is not set";

        std::string const factionPath = std::string(dataDir) + "/dbc/Faction.dbc";
        std::string const templatePath = std::string(dataDir) + "/dbc/FactionTemplate.dbc";
        if (!_factions.Load(factionPath.c_str()) || !_factionTemplates.Load(templatePath.c_str()))
            GTEST_SKIP() << "no client data in " << dataDir;

        for (uint32 id : { FACTION_ID_BOOTY_BAY, FACTION_ID_SPOREGGAR })
        {
            FactionEntry const* existing = sFactionStore.LookupEntry(id);
            _savedFactions.emplace(id, existing ? std::optional<FactionEntry>(*existing) : std::nullopt);
            FactionEntry const* entry = _factions.AssertEntry(id);
            sFactionStore.SetEntry(id, new FactionEntry(*entry));
        }

        for (uint32 id : { FACTION_TEMPLATE_HUMAN, FACTION_TEMPLATE_FRIENDLY, FACTION_TEMPLATE_HORDE_GENERIC,
                           FACTION_TEMPLATE_BOOTY_BAY_NPC, FACTION_TEMPLATE_SPOREGGAR_NPC })
        {
            FactionTemplateEntry const* existing = sFactionTemplateStore.LookupEntry(id);
            _savedTemplates.emplace(id, existing ? std::optional<FactionTemplateEntry>(*existing) : std::nullopt);
            FactionTemplateEntry const* entry = _factionTemplates.AssertEntry(id);
            sFactionTemplateStore.SetEntry(id, new FactionTemplateEntry(*entry));
        }

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_OBJECT_QUEST_MARKERS)).WillByDefault(Return(true));

        _quest = std::make_unique<SimpleQuest>(TEST_QUEST_ID);
        sObjectMgr->AddQuestTemplateForTest(_quest.get());

        for (uint32 entry : { BOOTY_BAY_NPC_ENTRY, FRIENDLY_NPC_ENTRY,
                              HOSTILE_INTERACT_NPC_ENTRY, GHOST_VISIBLE_NPC_ENTRY })
            sObjectMgr->GetCreatureQuestRelationMap()->emplace(entry, TEST_QUEST_ID);

        for (uint32 entry : { HOSTILE_GO_ENTRY, UNFRIENDLY_GO_ENTRY, FRIENDLY_GO_ENTRY })
            sObjectMgr->GetGOQuestRelationMap()->emplace(entry, TEST_QUEST_ID);

        _player = CreateTestPlayer(9751, "QuestMarkerTester");
        _player->SetRaceForTest(RACE_HUMAN);
        _player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        _player->SetLevel(64);
        _player->SetFaction(FACTION_TEMPLATE_HUMAN);
        _player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        _player->GetReputationMgr().LoadFromDB(nullptr);
        ObjectAccessor::AddObject<Player>(_player);

        _bootyBayNpc = CreateQuestNpc(9752, BOOTY_BAY_NPC_ENTRY, FACTION_TEMPLATE_BOOTY_BAY_NPC);
        _friendlyNpc = CreateQuestNpc(9753, FRIENDLY_NPC_ENTRY, FACTION_TEMPLATE_FRIENDLY);
        _hostileInteractNpc = CreateQuestNpc(9754, HOSTILE_INTERACT_NPC_ENTRY, FACTION_TEMPLATE_HORDE_GENERIC);
        _hostileInteractNpc->SetUnitFlag2(UNIT_FLAG2_ALLOW_ENEMY_INTERACT);

        _ghostVisibleNpc = std::make_unique<GhostVisibleTestCreature>(
            9755, GHOST_VISIBLE_NPC_ENTRY, FACTION_TEMPLATE_FRIENDLY, GetTestMap());
        _player->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_ghostVisibleNpc.get());

        _hostileGo = CreateQuestGo(9756, HOSTILE_GO_ENTRY, FACTION_TEMPLATE_HORDE_GENERIC);
        _unfriendlyGo = CreateQuestGo(9757, UNFRIENDLY_GO_ENTRY, FACTION_TEMPLATE_SPOREGGAR_NPC);
        _friendlyGo = CreateQuestGo(9758, FRIENDLY_GO_ENTRY, FACTION_TEMPLATE_FRIENDLY);

        QuestGiverStatusMarkerCapture::Start(_player->GetSession());
    }

    void TearDown() override
    {
        QuestGiverStatusMarkerCapture::Stop();

        if (_player)
        {
            for (TestCreature* npc : { _bootyBayNpc, _friendlyNpc, _hostileInteractNpc })
            {
                if (!npc)
                    continue;

                _player->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(npc);
                GetTestMap()->GetObjectsStore().Remove<Creature>(npc->GetGUID());
            }

            if (_ghostVisibleNpc)
            {
                _player->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(_ghostVisibleNpc.get());
                _ghostVisibleNpc->Cleanup();
                _ghostVisibleNpc.reset();
            }

            for (std::unique_ptr<TestMarkerGameObject>* go : { &_hostileGo, &_unfriendlyGo, &_friendlyGo })
            {
                if (!*go)
                    continue;

                _player->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(go->get());
                (*go)->Cleanup();
                go->reset();
            }

            ObjectAccessor::RemoveObject<Player>(_player);
        }

        for (uint32 entry : { BOOTY_BAY_NPC_ENTRY, FRIENDLY_NPC_ENTRY,
                              HOSTILE_INTERACT_NPC_ENTRY, GHOST_VISIBLE_NPC_ENTRY })
            sObjectMgr->GetCreatureQuestRelationMap()->erase(entry);

        for (uint32 entry : { HOSTILE_GO_ENTRY, UNFRIENDLY_GO_ENTRY, FRIENDLY_GO_ENTRY })
            sObjectMgr->GetGOQuestRelationMap()->erase(entry);

        if (_quest)
            sObjectMgr->RemoveQuestTemplateForTest(TEST_QUEST_ID);

        _quest.reset();

        IntegrationTestFixture::TearDown();

        for (auto const& [id, saved] : _savedTemplates)
            sFactionTemplateStore.SetEntry(id, saved.has_value() ? new FactionTemplateEntry(*saved) : nullptr);

        _savedTemplates.clear();

        for (auto const& [id, saved] : _savedFactions)
            sFactionStore.SetEntry(id, saved.has_value() ? new FactionEntry(*saved) : nullptr);

        _savedFactions.clear();
    }

    TestCreature* CreateQuestNpc(ObjectGuid::LowType guidLow, uint32 entry, uint32 factionTemplate)
    {
        TestCreature* npc = CreateTestCreature(guidLow, entry, factionTemplate);
        npc->SetEntry(entry);
        npc->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        GetTestMap()->GetObjectsStore().Insert<Creature>(npc->GetGUID(), npc);
        _player->GetObjectVisibilityContainer().LinkWorldObjectVisibility(npc);
        return npc;
    }

    std::unique_ptr<TestMarkerGameObject> CreateQuestGo(ObjectGuid::LowType guidLow, uint32 entry,
                                                        uint32 factionTemplate)
    {
        auto go = std::make_unique<TestMarkerGameObject>(guidLow, entry, factionTemplate, GetTestMap());
        _player->GetObjectVisibilityContainer().LinkWorldObjectVisibility(go.get());
        return go;
    }

    std::map<ObjectGuid, uint8> QueryMultipleStatuses()
    {
        QuestGiverStatusMarkerCapture::Sent.clear();
        WorldPacket query(CMSG_QUESTGIVER_STATUS_MULTIPLE_QUERY, 0);
        _player->GetSession()->HandleQuestgiverStatusMultipleQuery(query);

        EXPECT_EQ(QuestGiverStatusMarkerCapture::Sent.size(), 1u);
        std::map<ObjectGuid, uint8> statuses;
        if (QuestGiverStatusMarkerCapture::Sent.empty())
            return statuses;

        WorldPacket packet = QuestGiverStatusMarkerCapture::Sent[0];
        EXPECT_EQ(packet.GetOpcode(), SMSG_QUESTGIVER_STATUS_MULTIPLE);

        uint32 count = 0;
        packet >> count;
        for (uint32 i = 0; i < count; ++i)
        {
            ObjectGuid guid;
            uint8 status = 0;
            packet >> guid >> status;
            statuses[guid] = status;
        }

        EXPECT_EQ(packet.rpos(), packet.size());
        return statuses;
    }

    uint8 QuerySingleStatus(ObjectGuid guid)
    {
        QuestGiverStatusMarkerCapture::Sent.clear();
        WorldPacket query(CMSG_QUESTGIVER_STATUS_QUERY, 8);
        query << guid;
        _player->GetSession()->HandleQuestgiverStatusQueryOpcode(query);

        EXPECT_EQ(QuestGiverStatusMarkerCapture::Sent.size(), 1u);
        if (QuestGiverStatusMarkerCapture::Sent.empty())
            return uint8(DIALOG_STATUS_NONE);

        WorldPacket packet = QuestGiverStatusMarkerCapture::Sent[0];
        EXPECT_EQ(packet.GetOpcode(), SMSG_QUESTGIVER_STATUS);

        ObjectGuid responseGuid;
        uint8 status = 0;
        packet >> responseGuid >> status;
        EXPECT_EQ(responseGuid, guid);
        return status;
    }

    DBCStorage<FactionEntry> _factions{ FactionEntryfmt };
    DBCStorage<FactionTemplateEntry> _factionTemplates{ FactionTemplateEntryfmt };
    std::map<uint32, std::optional<FactionEntry>> _savedFactions;
    std::map<uint32, std::optional<FactionTemplateEntry>> _savedTemplates;
    std::unique_ptr<SimpleQuest> _quest;
    TestPlayer* _player = nullptr;
    TestCreature* _bootyBayNpc = nullptr;
    TestCreature* _friendlyNpc = nullptr;
    TestCreature* _hostileInteractNpc = nullptr;
    std::unique_ptr<GhostVisibleTestCreature> _ghostVisibleNpc;
    std::unique_ptr<TestMarkerGameObject> _hostileGo;
    std::unique_ptr<TestMarkerGameObject> _unfriendlyGo;
    std::unique_ptr<TestMarkerGameObject> _friendlyGo;
};
}

TEST_F(QuestGiverStatusMarkerTest, AtWarNpcHiddenInSingleAndMultipleStatus)
{
    _player->GetReputationMgr().SetAtWar(sFactionStore.AssertEntry(FACTION_ID_BOOTY_BAY)->reputationListID, true);
    ASSERT_EQ(_bootyBayNpc->GetReactionTo(_player), REP_NEUTRAL);
    ASSERT_EQ(_player->GetReactionTo(_bootyBayNpc), REP_HOSTILE);

    std::map<ObjectGuid, uint8> const statuses = QueryMultipleStatuses();
    EXPECT_FALSE(statuses.contains(_bootyBayNpc->GetGUID()));
    ASSERT_TRUE(statuses.contains(_friendlyNpc->GetGUID()));
    EXPECT_EQ(statuses.at(_friendlyNpc->GetGUID()), uint8(DIALOG_STATUS_AVAILABLE));

    EXPECT_EQ(QuerySingleStatus(_bootyBayNpc->GetGUID()), uint8(DIALOG_STATUS_NONE));
    EXPECT_EQ(QuerySingleStatus(_friendlyNpc->GetGUID()), uint8(DIALOG_STATUS_AVAILABLE));
}

TEST_F(QuestGiverStatusMarkerTest, AllowEnemyInteractNpcKeepsMarkerWhileHostileAndAtWar)
{
    _player->GetReputationMgr().SetAtWar(sFactionStore.AssertEntry(FACTION_ID_BOOTY_BAY)->reputationListID, true);
    _bootyBayNpc->SetUnitFlag2(UNIT_FLAG2_ALLOW_ENEMY_INTERACT);
    ASSERT_EQ(_hostileInteractNpc->GetReactionTo(_player), REP_HOSTILE);
    ASSERT_EQ(_player->GetReactionTo(_bootyBayNpc), REP_HOSTILE);

    std::map<ObjectGuid, uint8> const statuses = QueryMultipleStatuses();
    ASSERT_TRUE(statuses.contains(_hostileInteractNpc->GetGUID()));
    EXPECT_EQ(statuses.at(_hostileInteractNpc->GetGUID()), uint8(DIALOG_STATUS_AVAILABLE));
    ASSERT_TRUE(statuses.contains(_bootyBayNpc->GetGUID()));
    EXPECT_EQ(statuses.at(_bootyBayNpc->GetGUID()), uint8(DIALOG_STATUS_AVAILABLE));

    EXPECT_EQ(QuerySingleStatus(_hostileInteractNpc->GetGUID()), uint8(DIALOG_STATUS_AVAILABLE));
    EXPECT_EQ(QuerySingleStatus(_bootyBayNpc->GetGUID()), uint8(DIALOG_STATUS_AVAILABLE));
}

TEST_F(QuestGiverStatusMarkerTest, HostileAndUnfriendlyGameObjectsHiddenInSingleAndMultipleStatus)
{
    ASSERT_EQ(_hostileGo->GetReactionTo(_player), REP_HOSTILE);
    ASSERT_EQ(_unfriendlyGo->GetReactionTo(_player), REP_UNFRIENDLY);
    ASSERT_EQ(_friendlyGo->GetReactionTo(_player), REP_FRIENDLY);

    std::map<ObjectGuid, uint8> const statuses = QueryMultipleStatuses();
    EXPECT_FALSE(statuses.contains(_hostileGo->GetGUID()));
    EXPECT_FALSE(statuses.contains(_unfriendlyGo->GetGUID()));
    ASSERT_TRUE(statuses.contains(_friendlyGo->GetGUID()));
    EXPECT_EQ(statuses.at(_friendlyGo->GetGUID()), uint8(DIALOG_STATUS_AVAILABLE));

    EXPECT_EQ(QuerySingleStatus(_hostileGo->GetGUID()), uint8(DIALOG_STATUS_NONE));
    EXPECT_EQ(QuerySingleStatus(_unfriendlyGo->GetGUID()), uint8(DIALOG_STATUS_NONE));
    EXPECT_EQ(QuerySingleStatus(_friendlyGo->GetGUID()), uint8(DIALOG_STATUS_AVAILABLE));
}

TEST_F(QuestGiverStatusMarkerTest, GhostHidesLivingNpcAndGameObjectButKeepsGhostVisibleNpc)
{
    _player->SetPlayerFlag(PLAYER_FLAGS_GHOST);

    std::map<ObjectGuid, uint8> const statuses = QueryMultipleStatuses();
    EXPECT_FALSE(statuses.contains(_friendlyNpc->GetGUID()));
    EXPECT_FALSE(statuses.contains(_hostileInteractNpc->GetGUID()));
    EXPECT_FALSE(statuses.contains(_friendlyGo->GetGUID()));
    ASSERT_TRUE(statuses.contains(_ghostVisibleNpc->GetGUID()));
    EXPECT_EQ(statuses.at(_ghostVisibleNpc->GetGUID()), uint8(DIALOG_STATUS_AVAILABLE));

    EXPECT_EQ(QuerySingleStatus(_friendlyNpc->GetGUID()), uint8(DIALOG_STATUS_NONE));
    EXPECT_EQ(QuerySingleStatus(_hostileInteractNpc->GetGUID()), uint8(DIALOG_STATUS_NONE));
    EXPECT_EQ(QuerySingleStatus(_friendlyGo->GetGUID()), uint8(DIALOG_STATUS_NONE));
    EXPECT_EQ(QuerySingleStatus(_ghostVisibleNpc->GetGUID()), uint8(DIALOG_STATUS_AVAILABLE));
}
