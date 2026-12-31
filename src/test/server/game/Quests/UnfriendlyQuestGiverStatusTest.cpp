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
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Field.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "QuestDef.h"
#include "ReputationMgr.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstddef>
#include <cstdlib>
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
constexpr uint32 FACTION_TEMPLATE_BOOTY_BAY_NPC = 120;
constexpr uint32 FACTION_TEMPLATE_SPOREGGAR_NPC = 1708;

constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr uint32 TEST_QUEST_ID = 99874;
constexpr uint32 UNFRIENDLY_NPC_ENTRY = 99822;
constexpr uint32 NEUTRAL_NPC_ENTRY = 99823;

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

class QuestGiverStatusCapture : public ServerScript
{
public:
    QuestGiverStatusCapture() : ServerScript("UnfriendlyQuestGiverStatusCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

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
            Instance = new QuestGiverStatusCapture();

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

    inline static QuestGiverStatusCapture* Instance = nullptr;
    inline static WorldSession* TargetSession = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Sent;
};

class UnfriendlyQuestGiverStatusTest : public IntegrationTestFixture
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

        for (uint32 id : { FACTION_TEMPLATE_HUMAN, FACTION_TEMPLATE_BOOTY_BAY_NPC, FACTION_TEMPLATE_SPOREGGAR_NPC })
        {
            FactionTemplateEntry const* existing = sFactionTemplateStore.LookupEntry(id);
            _savedTemplates.emplace(id, existing ? std::optional<FactionTemplateEntry>(*existing) : std::nullopt);
            FactionTemplateEntry const* entry = _factionTemplates.AssertEntry(id);
            sFactionTemplateStore.SetEntry(id, new FactionTemplateEntry(*entry));
        }

        _quest = std::make_unique<SimpleQuest>(TEST_QUEST_ID);
        sObjectMgr->AddQuestTemplateForTest(_quest.get());
        sObjectMgr->GetCreatureQuestRelationMap()->emplace(UNFRIENDLY_NPC_ENTRY, TEST_QUEST_ID);
        sObjectMgr->GetCreatureQuestRelationMap()->emplace(NEUTRAL_NPC_ENTRY, TEST_QUEST_ID);

        _player = CreateTestPlayer(9701, "QuestIconTester");
        _player->SetRaceForTest(RACE_HUMAN);
        _player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        _player->SetLevel(64);
        _player->SetFaction(FACTION_TEMPLATE_HUMAN);
        _player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        _player->GetReputationMgr().LoadFromDB(nullptr);
        ObjectAccessor::AddObject<Player>(_player);

        _unfriendlyNpc = CreateTestCreature(9710, UNFRIENDLY_NPC_ENTRY, FACTION_TEMPLATE_SPOREGGAR_NPC);
        _unfriendlyNpc->SetEntry(UNFRIENDLY_NPC_ENTRY);
        _unfriendlyNpc->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_unfriendlyNpc->GetGUID(), _unfriendlyNpc);
        _player->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_unfriendlyNpc);

        _neutralNpc = CreateTestCreature(9711, NEUTRAL_NPC_ENTRY, FACTION_TEMPLATE_BOOTY_BAY_NPC);
        _neutralNpc->SetEntry(NEUTRAL_NPC_ENTRY);
        _neutralNpc->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_neutralNpc->GetGUID(), _neutralNpc);
        _player->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_neutralNpc);

        QuestGiverStatusCapture::Start(_player->GetSession());
    }

    void TearDown() override
    {
        QuestGiverStatusCapture::Stop();

        if (_player)
        {
            if (_unfriendlyNpc)
            {
                _player->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(_unfriendlyNpc);
                GetTestMap()->GetObjectsStore().Remove<Creature>(_unfriendlyNpc->GetGUID());
            }

            if (_neutralNpc)
            {
                _player->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(_neutralNpc);
                GetTestMap()->GetObjectsStore().Remove<Creature>(_neutralNpc->GetGUID());
            }

            ObjectAccessor::RemoveObject<Player>(_player);
        }

        sObjectMgr->GetCreatureQuestRelationMap()->erase(UNFRIENDLY_NPC_ENTRY);
        sObjectMgr->GetCreatureQuestRelationMap()->erase(NEUTRAL_NPC_ENTRY);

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

    DBCStorage<FactionEntry> _factions{ FactionEntryfmt };
    DBCStorage<FactionTemplateEntry> _factionTemplates{ FactionTemplateEntryfmt };
    std::map<uint32, std::optional<FactionEntry>> _savedFactions;
    std::map<uint32, std::optional<FactionTemplateEntry>> _savedTemplates;
    std::unique_ptr<SimpleQuest> _quest;
    TestPlayer* _player = nullptr;
    TestCreature* _unfriendlyNpc = nullptr;
    TestCreature* _neutralNpc = nullptr;
};
}

TEST_F(UnfriendlyQuestGiverStatusTest, StatusMultipleOmitsUnfriendlyQuestGiver)
{
    ASSERT_EQ(_unfriendlyNpc->GetReactionTo(_player), REP_UNFRIENDLY);
    ASSERT_EQ(_neutralNpc->GetReactionTo(_player), REP_NEUTRAL);

    WorldPacket query(CMSG_QUESTGIVER_STATUS_MULTIPLE_QUERY, 0);
    _player->GetSession()->HandleQuestgiverStatusMultipleQuery(query);

    ASSERT_EQ(QuestGiverStatusCapture::Sent.size(), 1u);
    WorldPacket packet = QuestGiverStatusCapture::Sent[0];
    ASSERT_EQ(packet.GetOpcode(), SMSG_QUESTGIVER_STATUS_MULTIPLE);

    uint32 count = 0;
    packet >> count;

    std::map<ObjectGuid, uint8> statuses;
    for (uint32 i = 0; i < count; ++i)
    {
        ObjectGuid guid;
        uint8 status = 0;
        packet >> guid >> status;
        statuses[guid] = status;
    }

    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_FALSE(statuses.contains(_unfriendlyNpc->GetGUID()));
    ASSERT_TRUE(statuses.contains(_neutralNpc->GetGUID()));
    EXPECT_EQ(statuses[_neutralNpc->GetGUID()], uint8(DIALOG_STATUS_AVAILABLE));
}

TEST_F(UnfriendlyQuestGiverStatusTest, StatusQueryReturnsNoneForUnfriendlyQuestGiver)
{
    ASSERT_EQ(_unfriendlyNpc->GetReactionTo(_player), REP_UNFRIENDLY);
    ASSERT_EQ(_neutralNpc->GetReactionTo(_player), REP_NEUTRAL);

    WorldPacket queryUnfriendly(CMSG_QUESTGIVER_STATUS_QUERY, 8);
    queryUnfriendly << _unfriendlyNpc->GetGUID();
    _player->GetSession()->HandleQuestgiverStatusQueryOpcode(queryUnfriendly);

    WorldPacket queryNeutral(CMSG_QUESTGIVER_STATUS_QUERY, 8);
    queryNeutral << _neutralNpc->GetGUID();
    _player->GetSession()->HandleQuestgiverStatusQueryOpcode(queryNeutral);

    ASSERT_EQ(QuestGiverStatusCapture::Sent.size(), 2u);

    ObjectGuid guid;
    uint8 status = 0;
    WorldPacket respUnfriendly = QuestGiverStatusCapture::Sent[0];
    ASSERT_EQ(respUnfriendly.GetOpcode(), SMSG_QUESTGIVER_STATUS);
    respUnfriendly >> guid >> status;
    EXPECT_EQ(guid, _unfriendlyNpc->GetGUID());
    EXPECT_EQ(status, uint8(DIALOG_STATUS_NONE));

    WorldPacket respNeutral = QuestGiverStatusCapture::Sent[1];
    ASSERT_EQ(respNeutral.GetOpcode(), SMSG_QUESTGIVER_STATUS);
    respNeutral >> guid >> status;
    EXPECT_EQ(guid, _neutralNpc->GetGUID());
    EXPECT_EQ(status, uint8(DIALOG_STATUS_AVAILABLE));
}
