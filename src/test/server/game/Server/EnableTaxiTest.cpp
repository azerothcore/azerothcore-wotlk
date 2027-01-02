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
#include "CreatureData.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_FLIGHT_MASTER_ENTRY = 352;
constexpr uint32 TEST_MOUNT_ENTRY = 541;
constexpr uint32 NODE_HERE = 4;
constexpr uint32 SPELL_FEIGN_DEATH = 5384;
constexpr int32 FEIGN_DEATH_DURATION = 360000;

struct TaxiStatusPacket
{
    ObjectGuid Guid;
    uint8 Known = 0;
};

class EnableTaxiPacketCapture : public ServerScript
{
public:
    EnableTaxiPacketCapture() : ServerScript("EnableTaxiPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        switch (packet.GetOpcode())
        {
            case SMSG_NEW_TAXI_PATH:
                ++NewTaxiPathCount;
                break;
            case SMSG_SHOWTAXINODES:
                ++ShowTaxiNodesCount;
                break;
            case SMSG_TAXINODE_STATUS:
            {
                WorldPacket copy(packet);
                TaxiStatusPacket status;
                copy >> status.Guid >> status.Known;
                Statuses.push_back(status);
                break;
            }
            default:
                break;
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new EnableTaxiPacketCapture();
    }

    static void Clear()
    {
        NewTaxiPathCount = 0;
        ShowTaxiNodesCount = 0;
        Statuses.clear();
    }

    inline static EnableTaxiPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static uint32 NewTaxiPathCount = 0;
    inline static uint32 ShowTaxiNodesCount = 0;
    inline static std::vector<TaxiStatusPacket> Statuses;
};

class TestEnableFlightMaster : public TestCreature
{
public:
    void Init(Map* map, ObjectGuid::LowType guidLow)
    {
        ForceInitValues(guidLow, TEST_FLIGHT_MASTER_ENTRY);

        _template.Entry = TEST_FLIGHT_MASTER_ENTRY;
        _template.faction = TEST_FACTION_HOSTILE_TO_MONSTERS;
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
        SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        SetLevel(80);
        SetMaxHealth(10000);
        SetHealth(10000);
        ReplaceAllNpcFlags(UNIT_NPC_FLAG_FLIGHTMASTER);
    }

private:
    CreatureTemplate _template{};
};

class EnableTaxiTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!opcodeTable[CMSG_ENABLETAXI])
            opcodeTable.Initialize();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        EnableTaxiPacketCapture::EnsureRegistered();

        _savedNodesMask = sTaxiNodesMask;
        auto* node = new TaxiNodesEntry{};
        node->ID = NODE_HERE;
        node->map_id = 0;
        node->x = 101.0f;
        node->y = 100.0f;
        node->z = 0.0f;
        node->MountCreatureID[0] = TEST_MOUNT_ENTRY;
        node->MountCreatureID[1] = TEST_MOUNT_ENTRY;
        sTaxiNodesStore.SetEntry(NODE_HERE, node);
        sTaxiNodesMask[(NODE_HERE - 1) / 32] |= 1 << ((NODE_HERE - 1) % 32);

        Actor = CreateTestPlayer(9951, "EnableTaxiActor");
        Actor->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Actor->SetMaxHealth(1000);
        Actor->SetHealth(1000);
        Actor->SetLevel(68);
        Actor->Relocate(100.0f, 100.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Actor);

        FlightMaster = new TestEnableFlightMaster();
        FlightMaster->Init(GetTestMap(), 9952);
        FlightMaster->Relocate(102.0f, 100.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(FlightMaster->GetGUID(), FlightMaster);

        EnableTaxiPacketCapture::Session = Actor->GetSession();
        EnableTaxiPacketCapture::Clear();
    }

    void TearDown() override
    {
        EnableTaxiPacketCapture::Session = nullptr;
        EnableTaxiPacketCapture::Clear();

        Actor->RemoveAllAuras();
        ObjectAccessor::RemoveObject<Player>(Actor);

        GetTestMap()->GetObjectsStore().Remove<Creature>(FlightMaster->GetGUID());
        delete FlightMaster;
        FlightMaster = nullptr;

        sTaxiNodesStore.SetEntry(NODE_HERE, nullptr);
        sTaxiNodesMask = _savedNodesMask;

        IntegrationTestFixture::TearDown();
    }

    void DispatchOpcode(Opcodes opcode, ObjectGuid guid)
    {
        ClientOpcodeHandler const* handler = opcodeTable[opcode];
        ASSERT_NE(handler, nullptr);

        WorldPacket pkt(opcode, 8);
        pkt << guid;
        handler->Call(Actor->GetSession(), pkt);
    }

    SpellInfo const* BuildFeignDeath()
    {
        _durationEntries.push_back(std::make_unique<SpellDurationEntry>());
        SpellDurationEntry* entry = _durationEntries.back().get();
        entry->Duration[0] = entry->Duration[1] = entry->Duration[2] = FEIGN_DEATH_DURATION;

        _spellInfos.push_back(SpellInfoBuilder()
            .WithId(SPELL_FEIGN_DEATH)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_FEIGN_DEATH)
            .BuildUnique());
        _spellInfos.back()->DurationEntry = entry;
        return _spellInfos.back().get();
    }

    TestPlayer* Actor = nullptr;
    TestEnableFlightMaster* FlightMaster = nullptr;

private:
    TaxiMask _savedNodesMask{};
    std::vector<std::unique_ptr<SpellDurationEntry>> _durationEntries;
    std::vector<std::unique_ptr<SpellInfo>> _spellInfos;
};
}

TEST_F(EnableTaxiTest, KnownNodeSendsStatusWithoutOpeningMap)
{
    Actor->m_taxi.SetTaximaskNode(NODE_HERE);

    DispatchOpcode(CMSG_ENABLETAXI, FlightMaster->GetGUID());

    EXPECT_EQ(EnableTaxiPacketCapture::NewTaxiPathCount, 0u);
    EXPECT_EQ(EnableTaxiPacketCapture::ShowTaxiNodesCount, 0u);
    ASSERT_EQ(EnableTaxiPacketCapture::Statuses.size(), 1u);
    EXPECT_EQ(EnableTaxiPacketCapture::Statuses[0].Guid, FlightMaster->GetGUID());
    EXPECT_EQ(EnableTaxiPacketCapture::Statuses[0].Known, 1u);

    // Querying available nodes on the same known node still opens the flight map.
    EnableTaxiPacketCapture::Clear();
    DispatchOpcode(CMSG_TAXIQUERYAVAILABLENODES, FlightMaster->GetGUID());

    EXPECT_EQ(EnableTaxiPacketCapture::ShowTaxiNodesCount, 1u);
    EXPECT_TRUE(EnableTaxiPacketCapture::Statuses.empty());
}

TEST_F(EnableTaxiTest, DuplicateEnableLearnsOnceThenClearsStatus)
{
    ASSERT_FALSE(Actor->m_taxi.IsTaximaskNodeKnown(NODE_HERE));

    DispatchOpcode(CMSG_ENABLETAXI, FlightMaster->GetGUID());

    EXPECT_TRUE(Actor->m_taxi.IsTaximaskNodeKnown(NODE_HERE));
    EXPECT_EQ(EnableTaxiPacketCapture::NewTaxiPathCount, 1u);
    EXPECT_EQ(EnableTaxiPacketCapture::ShowTaxiNodesCount, 0u);
    ASSERT_EQ(EnableTaxiPacketCapture::Statuses.size(), 1u);
    EXPECT_EQ(EnableTaxiPacketCapture::Statuses[0].Guid, FlightMaster->GetGUID());
    EXPECT_EQ(EnableTaxiPacketCapture::Statuses[0].Known, 1u);

    EnableTaxiPacketCapture::Clear();
    DispatchOpcode(CMSG_ENABLETAXI, FlightMaster->GetGUID());

    EXPECT_EQ(EnableTaxiPacketCapture::NewTaxiPathCount, 0u);
    EXPECT_EQ(EnableTaxiPacketCapture::ShowTaxiNodesCount, 0u);
    ASSERT_EQ(EnableTaxiPacketCapture::Statuses.size(), 1u);
    EXPECT_EQ(EnableTaxiPacketCapture::Statuses[0].Guid, FlightMaster->GetGUID());
    EXPECT_EQ(EnableTaxiPacketCapture::Statuses[0].Known, 1u);
}

TEST_F(EnableTaxiTest, GuardsMatchQueryHandlerBeforeReplying)
{
    Actor->m_taxi.SetTaximaskNode(NODE_HERE);

    // Missing flightmaster flag is ignored.
    FlightMaster->ReplaceAllNpcFlags(UNIT_NPC_FLAG_NONE);
    DispatchOpcode(CMSG_ENABLETAXI, FlightMaster->GetGUID());
    EXPECT_EQ(EnableTaxiPacketCapture::ShowTaxiNodesCount, 0u);
    EXPECT_TRUE(EnableTaxiPacketCapture::Statuses.empty());
    FlightMaster->ReplaceAllNpcFlags(UNIT_NPC_FLAG_FLIGHTMASTER);

    // Out of interact range is ignored.
    Actor->Relocate(500.0f, 500.0f, 0.0f, 0.0f);
    DispatchOpcode(CMSG_ENABLETAXI, FlightMaster->GetGUID());
    EXPECT_EQ(EnableTaxiPacketCapture::ShowTaxiNodesCount, 0u);
    EXPECT_TRUE(EnableTaxiPacketCapture::Statuses.empty());
    Actor->Relocate(100.0f, 100.0f, 0.0f, 0.0f);

    // Fake death is cleared and the known node still gets status only.
    ASSERT_NE(Actor->AddAura(BuildFeignDeath(), 0x1, Actor), nullptr);
    ASSERT_TRUE(Actor->HasUnitState(UNIT_STATE_DIED));

    DispatchOpcode(CMSG_ENABLETAXI, FlightMaster->GetGUID());

    EXPECT_FALSE(Actor->HasUnitState(UNIT_STATE_DIED));
    EXPECT_FALSE(Actor->HasAuraType(SPELL_AURA_FEIGN_DEATH));
    EXPECT_EQ(EnableTaxiPacketCapture::ShowTaxiNodesCount, 0u);
    ASSERT_EQ(EnableTaxiPacketCapture::Statuses.size(), 1u);
    EXPECT_EQ(EnableTaxiPacketCapture::Statuses[0].Guid, FlightMaster->GetGUID());
    EXPECT_EQ(EnableTaxiPacketCapture::Statuses[0].Known, 1u);
}
