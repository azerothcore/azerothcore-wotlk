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
#include "DBCStores.h"
#include "Group.h"
#include "IdleMovementGenerator.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "PassiveAI.h"
#include "Pet.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellAuras.h"
#include "Vehicle.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 GHOST_AURA_SPELL_ID      = 90701;
    constexpr uint32 VEHICLE_BUFF_SPELL_ID    = 90702;
    constexpr uint32 PET_BUFF_SPELL_ID        = 90703;
    constexpr uint32 TEST_VEHICLE_ID          = 90710;
    constexpr uint32 TEST_VEHICLE_SEAT_0      = 90711;
    constexpr uint32 TEST_VEHICLE_SEAT_1      = 90712;
    constexpr uint32 TEST_VEHICLE_CONTROL_ID  = 90713;
    constexpr uint32 TEST_VEHICLE_SEAT_CTRL   = 90714;
    constexpr uint32 TEST_VEHICLE_KEEP_PET_ID = 90715;
    constexpr uint32 TEST_VEHICLE_SEAT_KEEP   = 90716;
    constexpr uint32 TEST_VEHICLE_SEAT_PASS   = 90717;
    constexpr uint32 TEST_ZONE_ID             = 12;
    constexpr uint32 TEST_SUBZONE_A           = 87;
    constexpr uint32 TEST_SUBZONE_B           = 9;

    class TestControlledPet : public Pet
    {
    public:
        explicit TestControlledPet(Player* owner) : Pet(owner, SUMMON_PET) { }

        void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
        void AddToWorld() override { Object::AddToWorld(); }
        void RemoveFromWorld() override { Object::RemoveFromWorld(); }
        void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

        void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
        {
            Object::_Create(guidLow, tmpl->Entry, HighGuid::Pet);
            m_objectType |= TYPEMASK_UNIT;
            m_objectTypeId = TYPEID_UNIT;
            m_creatureInfo = tmpl;
            SetUInt32Value(OBJECT_FIELD_TYPE, m_objectType);
            SetUInt32Value(OBJECT_FIELD_ENTRY, tmpl->Entry);
            SetFloatValue(OBJECT_FIELD_SCALE_X, 1.0f);
            SetUInt32Value(UNIT_FIELD_LEVEL, 80);
            SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, tmpl->faction);
            SetUInt32Value(UNIT_FIELD_MAXHEALTH, 8000);
            SetUInt32Value(UNIT_FIELD_HEALTH, 8000);
            SetUInt32Value(static_cast<uint16>(UNIT_FIELD_MAXPOWER1) + POWER_MANA, 5000);
            SetUInt32Value(static_cast<uint16>(UNIT_FIELD_POWER1) + POWER_MANA, 5000);
            SetUInt32Value(UNIT_FIELD_DISPLAYID, 12001);
            SetPhaseMask(1, false);
        }

        void FlushAuras()
        {
            RemoveAllAuras();
            _DeleteRemovedAuras();
        }
    };

    class TestAuraHelper : public Unit
    {
    public:
        static void Flush(Unit* unit)
        {
            unit->RemoveAllAuras();
            static_cast<TestAuraHelper*>(unit)->_DeleteRemovedAuras();
        }
    };

    class FullStatsCapture : public ServerScript
    {
    public:
        FullStatsCapture() : ServerScript("PartyMemberStatusFullCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (Capturing && packet.GetOpcode() == SMSG_PARTY_MEMBER_STATS_FULL)
                Sent.push_back(packet);

            if (CapturingStats && packet.GetOpcode() == SMSG_PARTY_MEMBER_STATS)
                SentStats.push_back(packet);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new FullStatsCapture();
        }

        inline static FullStatsCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static bool CapturingStats = false;
        inline static std::vector<WorldPacket> Sent;
        inline static std::vector<WorldPacket> SentStats;
    };

    struct ParsedPartyStats
    {
        uint32 mask = 0;
        uint16 status = 0;
        uint16 zoneId = 0;
        ObjectGuid petGuid;
        std::string petName;
        uint16 petModelId = 0;
        uint32 petHealth = 0;
        uint32 petMaxHealth = 0;
        uint8 petPowerType = 0;
        uint16 petPower = 0;
        uint16 petMaxPower = 0;
        uint64 petAuraMask = 0;
        std::map<uint8, uint32> petAuras;
        uint32 vehicleSeatId = 0;
    };

    uint64 ReadAuraBlock(WorldPacket& packet, std::map<uint8, uint32>* entries = nullptr)
    {
        uint64 auraMask = packet.read<uint64>();
        for (uint8 i = 0; i < 64; ++i)
            if (auraMask & (uint64(1) << i))
            {
                uint32 spellId = packet.read<uint32>();
                packet.read_skip<uint8>();
                if (entries)
                    (*entries)[i] = spellId;
            }

        return auraMask;
    }

    ParsedPartyStats ParsePartyStatsPacket(WorldPacket packet, bool full)
    {
        ParsedPartyStats out;
        if (full)
            packet.read_skip<uint8>();

        ObjectGuid guid;
        packet >> guid.ReadAsPacked();
        out.mask = packet.read<uint32>();

        if (out.mask & GROUP_UPDATE_FLAG_STATUS)
            out.status = packet.read<uint16>();

        if (out.mask & GROUP_UPDATE_FLAG_CUR_HP)
            packet.read_skip<uint32>();

        if (out.mask & GROUP_UPDATE_FLAG_MAX_HP)
            packet.read_skip<uint32>();

        if (out.mask & GROUP_UPDATE_FLAG_POWER_TYPE)
            packet.read_skip<uint8>();

        if (out.mask & GROUP_UPDATE_FLAG_CUR_POWER)
            packet.read_skip<uint16>();

        if (out.mask & GROUP_UPDATE_FLAG_MAX_POWER)
            packet.read_skip<uint16>();

        if (out.mask & GROUP_UPDATE_FLAG_LEVEL)
            packet.read_skip<uint16>();

        if (out.mask & GROUP_UPDATE_FLAG_ZONE)
            out.zoneId = packet.read<uint16>();

        if (out.mask & GROUP_UPDATE_FLAG_POSITION)
        {
            packet.read_skip<uint16>();
            packet.read_skip<uint16>();
        }

        if (out.mask & GROUP_UPDATE_FLAG_AURAS)
            ReadAuraBlock(packet);

        if (out.mask & GROUP_UPDATE_FLAG_PET_GUID)
            packet >> out.petGuid;

        if (out.mask & GROUP_UPDATE_FLAG_PET_NAME)
            packet >> out.petName;

        if (out.mask & GROUP_UPDATE_FLAG_PET_MODEL_ID)
            out.petModelId = packet.read<uint16>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_CUR_HP)
            out.petHealth = packet.read<uint32>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_MAX_HP)
            out.petMaxHealth = packet.read<uint32>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_POWER_TYPE)
            out.petPowerType = packet.read<uint8>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_CUR_POWER)
            out.petPower = packet.read<uint16>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_MAX_POWER)
            out.petMaxPower = packet.read<uint16>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_AURAS)
            out.petAuraMask = ReadAuraBlock(packet, &out.petAuras);

        if (out.mask & GROUP_UPDATE_FLAG_VEHICLE_SEAT)
            out.vehicleSeatId = packet.read<uint32>();

        EXPECT_EQ(packet.rpos(), packet.size());
        return out;
    }

    class TestGroup : public Group
    {
    public:
        ~TestGroup()
        {
            for (Player* player : _linked)
                if (player->GetGroup() == this)
                    player->SetGroup(nullptr);
        }

        void Add(Player* player)
        {
            if (m_memberSlots.empty())
            {
                m_leaderGuid = player->GetGUID();
                m_leaderName = player->GetName();
            }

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

    private:
        std::vector<Player*> _linked;
    };

    class PartyMemberStatusTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
                (new IdleMovementFactory())->RegisterSelf();

            FullStatsCapture::EnsureRegistered();
            FullStatsCapture::Sent.clear();
            FullStatsCapture::SentStats.clear();
            EnsureVehicleEntries();

            _ghostSpell = SpellInfoBuilder()
                .WithId(GHOST_AURA_SPELL_ID)
                .WithAttributesEx3(SPELL_ATTR3_ALLOW_AURA_WHILE_DEAD)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_GHOST)
                .BuildUnique();

            _vehicleBuff = SpellInfoBuilder()
                .WithId(VEHICLE_BUFF_SPELL_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
                .BuildUnique();

            _petBuff = SpellInfoBuilder()
                .WithId(PET_BUFF_SPELL_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
                .BuildUnique();

            _member = CreateRegisteredPlayer(90721, "Statusmember");
            _viewer = CreateRegisteredPlayer(90722, "Statusviewer");
            _group = std::make_unique<TestGroup>();
            _group->Add(_member);
            _group->Add(_viewer);
            ClearPendingUpdates();
        }

        void TearDown() override
        {
            FullStatsCapture::Capturing = false;
            FullStatsCapture::CapturingStats = false;
            FullStatsCapture::Sent.clear();
            FullStatsCapture::SentStats.clear();
            if (_member && _member->GetVehicle())
            {
                Position exitPos(0.0f, 0.0f, 0.0f, 0.0f);
                _member->_ExitVehicle(&exitPos);
            }

            for (Creature* creature : _registeredCreatures)
            {
                TestAuraHelper::Flush(creature);
                if (creature->GetVehicleKit())
                    creature->RemoveVehicleKit();

                creature->GetObjectVisibilityContainer().CleanVisibilityReferences();
                GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
            }

            _registeredCreatures.clear();
            for (Player* player : _registeredPlayers)
            {
                player->GetObjectVisibilityContainer().CleanVisibilityReferences();
                ObjectAccessor::RemoveObject<Player>(player);
            }

            _registeredPlayers.clear();
            _group.reset();
            IntegrationTestFixture::TearDown();
        }

        static void EnsureVehicleEntries()
        {
            static bool initialized = false;
            if (initialized)
                return;

            initialized = true;

            auto* seat0 = new VehicleSeatEntry{};
            seat0->m_ID = TEST_VEHICLE_SEAT_0;
            seat0->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
            sVehicleSeatStore.SetEntry(TEST_VEHICLE_SEAT_0, seat0);

            auto* seat1 = new VehicleSeatEntry{};
            seat1->m_ID = TEST_VEHICLE_SEAT_1;
            seat1->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
            sVehicleSeatStore.SetEntry(TEST_VEHICLE_SEAT_1, seat1);

            auto* vehicle = new VehicleEntry{};
            vehicle->m_ID = TEST_VEHICLE_ID;
            vehicle->m_seatID[0] = TEST_VEHICLE_SEAT_0;
            vehicle->m_seatID[1] = TEST_VEHICLE_SEAT_1;
            sVehicleStore.SetEntry(TEST_VEHICLE_ID, vehicle);

            auto* ctrlSeat = new VehicleSeatEntry{};
            ctrlSeat->m_ID = TEST_VEHICLE_SEAT_CTRL;
            ctrlSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT | VEHICLE_SEAT_FLAG_CAN_CONTROL
                | VEHICLE_SEAT_FLAG_CAN_CAST;
            sVehicleSeatStore.SetEntry(TEST_VEHICLE_SEAT_CTRL, ctrlSeat);

            auto* ctrlVehicle = new VehicleEntry{};
            ctrlVehicle->m_ID = TEST_VEHICLE_CONTROL_ID;
            ctrlVehicle->m_seatID[0] = TEST_VEHICLE_SEAT_CTRL;
            sVehicleStore.SetEntry(TEST_VEHICLE_CONTROL_ID, ctrlVehicle);

            auto* keepPetSeat = new VehicleSeatEntry{};
            keepPetSeat->m_ID = TEST_VEHICLE_SEAT_KEEP;
            keepPetSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT | VEHICLE_SEAT_FLAG_CAN_CONTROL
                | VEHICLE_SEAT_FLAG_CAN_CAST;
            keepPetSeat->m_flagsB = VEHICLE_SEAT_FLAG_B_KEEP_PET;
            sVehicleSeatStore.SetEntry(TEST_VEHICLE_SEAT_KEEP, keepPetSeat);

            auto* passSeat = new VehicleSeatEntry{};
            passSeat->m_ID = TEST_VEHICLE_SEAT_PASS;
            passSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
            passSeat->m_flagsB = VEHICLE_SEAT_FLAG_B_KEEP_PET;
            sVehicleSeatStore.SetEntry(TEST_VEHICLE_SEAT_PASS, passSeat);

            auto* keepPetVehicle = new VehicleEntry{};
            keepPetVehicle->m_ID = TEST_VEHICLE_KEEP_PET_ID;
            keepPetVehicle->m_seatID[0] = TEST_VEHICLE_SEAT_KEEP;
            keepPetVehicle->m_seatID[1] = TEST_VEHICLE_SEAT_PASS;
            sVehicleStore.SetEntry(TEST_VEHICLE_KEEP_PET_ID, keepPetVehicle);
        }

        TestCreature* CreateRegisteredVehicle(ObjectGuid::LowType guidLow, uint32 entry, uint32 vehicleId,
            std::string const& name)
        {
            TestCreature* vehicleBase = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
            vehicleBase->SetName(name);
            vehicleBase->AIM_Initialize(new NullCreatureAI(vehicleBase));
            GetTestMap()->GetObjectsStore().Insert<Creature>(vehicleBase->GetGUID(), vehicleBase);
            _registeredCreatures.push_back(vehicleBase);
            EXPECT_TRUE(vehicleBase->CreateVehicleKit(vehicleId, entry));
            return vehicleBase;
        }

        TestPlayer* CreateRegisteredPlayer(ObjectGuid::LowType guidLow, std::string const& name)
        {
            TestPlayer* player = CreateTestPlayer(guidLow, name);
            player->SetName(name);
            ObjectAccessor::AddObject<Player>(player);
            _registeredPlayers.push_back(player);
            return player;
        }

        TestPlayer* CreatePlayerWithRecruiter(ObjectGuid::LowType guidLow, std::string const& name,
            uint32 recruiterId, bool isARecruiter)
        {
            auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
                EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, recruiterId, isARecruiter, false, 0);
            session->InitRBACDataForTest();

            auto* player = new TestPlayer(session);
            player->ForceInitValues(guidLow);
            session->SetPlayer(player);
            player->SetSession(session);
            player->SetMap(GetTestMap());
            player->AddToWorld();
            return player;
        }

        void ClearPendingUpdates()
        {
            _member->SendUpdateToOutOfRangeGroupMembers();
        }

        ParsedPartyStats BuildChangedStats()
        {
            WorldPacket data;
            _member->GetSession()->BuildPartyMemberStatsChangedPacket(_member, &data);
            _member->SendUpdateToOutOfRangeGroupMembers();
            return data.empty() ? ParsedPartyStats() : ParsePartyStatsPacket(data, false);
        }

        ParsedPartyStats RequestFullStats(Player* requester, Player* target)
        {
            bool const added = HashMapHolder<Player>::Find(target->GetGUID()) != target;
            if (added)
                ObjectAccessor::AddObject(target);

            FullStatsCapture::Sent.clear();
            FullStatsCapture::Capturing = true;
            WorldPacket request(CMSG_REQUEST_PARTY_MEMBER_STATS, 8);
            request << target->GetGUID();
            requester->GetSession()->HandleRequestPartyMemberStatsOpcode(request);
            FullStatsCapture::Capturing = false;
            if (added)
                ObjectAccessor::RemoveObject(target);

            EXPECT_EQ(FullStatsCapture::Sent.size(), 1u);
            return FullStatsCapture::Sent.empty()
                ? ParsedPartyStats()
                : ParsePartyStatsPacket(FullStatsCapture::Sent.front(), true);
        }

        std::unique_ptr<SpellInfo> _ghostSpell;
        std::unique_ptr<SpellInfo> _vehicleBuff;
        std::unique_ptr<SpellInfo> _petBuff;
        TestPlayer* _member = nullptr;
        TestPlayer* _viewer = nullptr;
        std::unique_ptr<TestGroup> _group;
        std::vector<Creature*> _registeredCreatures;
        std::vector<Player*> _registeredPlayers;
    };
}

// cppcheck-suppress syntaxError
TEST_F(PartyMemberStatusTest, DeathAndResurrectSyncStatusFlag)
{
    _member->setDeathState(DeathState::JustDied);
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    ParsedPartyStats deadStats = BuildChangedStats();
    EXPECT_EQ(deadStats.status, uint16(MEMBER_STATUS_ONLINE | MEMBER_STATUS_DEAD));

    _member->setDeathState(DeathState::Corpse);
    EXPECT_FALSE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);

    _member->setDeathState(DeathState::Alive);
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    ParsedPartyStats aliveStats = BuildChangedStats();
    EXPECT_EQ(aliveStats.status, uint16(MEMBER_STATUS_ONLINE));
}

TEST_F(PartyMemberStatusTest, GhostAuraSyncsStatusFlag)
{
    _member->setDeathState(DeathState::JustDied);
    ClearPendingUpdates();

    Aura* ghostAura = _member->AddAura(_ghostSpell.get(), 1, _member);
    ASSERT_NE(ghostAura, nullptr);
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    ParsedPartyStats ghostStats = BuildChangedStats();
    EXPECT_EQ(ghostStats.status, uint16(MEMBER_STATUS_ONLINE | MEMBER_STATUS_GHOST));

    _member->RemoveAurasDueToSpell(GHOST_AURA_SPELL_ID);
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    ParsedPartyStats deadStats = BuildChangedStats();
    EXPECT_EQ(deadStats.status, uint16(MEMBER_STATUS_ONLINE | MEMBER_STATUS_DEAD));
}

TEST_F(PartyMemberStatusTest, AfkAndDndToggleSyncStatusFlag)
{
    _member->ToggleAFK();
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    EXPECT_TRUE(BuildChangedStats().status & MEMBER_STATUS_AFK);

    _member->ToggleAFK();
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    EXPECT_FALSE(BuildChangedStats().status & MEMBER_STATUS_AFK);

    _member->ToggleDND();
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    EXPECT_TRUE(BuildChangedStats().status & MEMBER_STATUS_DND);

    _member->ToggleDND();
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    EXPECT_FALSE(BuildChangedStats().status & MEMBER_STATUS_DND);
}

TEST_F(PartyMemberStatusTest, PvPAndFfaPvPFlagsSyncStatusFlag)
{
    _member->SetPvP(true);
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    EXPECT_TRUE(BuildChangedStats().status & MEMBER_STATUS_PVP);

    _member->SetPvP(true);
    EXPECT_FALSE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);

    _member->SetPvP(false);
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    EXPECT_FALSE(BuildChangedStats().status & MEMBER_STATUS_PVP);

    _member->SetPvPStateFlag(UNIT_BYTE2_FLAG_FFA_PVP, true);
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    EXPECT_TRUE(BuildChangedStats().status & MEMBER_STATUS_PVP_FFA);

    _member->SetPvPStateFlag(UNIT_BYTE2_FLAG_SANCTUARY, true);
    EXPECT_FALSE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);

    _member->SetPvPStateFlag(UNIT_BYTE2_FLAG_FFA_PVP, false);
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    EXPECT_FALSE(BuildChangedStats().status & MEMBER_STATUS_PVP_FFA);
}

TEST_F(PartyMemberStatusTest, MindControlSyncsPvPState)
{
    _member->SetPvP(true);
    ClearPendingUpdates();

    TestCreature* charmer = CreateTestCreature(90731, 90731, TEST_FACTION_HOSTILE_TO_MONSTERS);
    charmer->SetCharm(_member, true);
    bool const statusChanged = _member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS;
    uint16 const status = statusChanged ? BuildChangedStats().status : 0;
    charmer->SetCharm(_member, false);

    ASSERT_TRUE(statusChanged);
    EXPECT_FALSE(status & MEMBER_STATUS_PVP);
}

TEST_F(PartyMemberStatusTest, SubzoneChangeUpdatesAreaId)
{
    _member->SetZoneAndAreaForTest(TEST_ZONE_ID, TEST_SUBZONE_A);
    _member->UpdateArea(TEST_SUBZONE_A);
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_ZONE);
    EXPECT_EQ(BuildChangedStats().zoneId, uint16(TEST_SUBZONE_A));

    _member->UpdateArea(TEST_SUBZONE_A);
    EXPECT_FALSE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_ZONE);

    EXPECT_EQ(RequestFullStats(_viewer, _member).zoneId, uint16(TEST_SUBZONE_A));

    _member->SetZoneAndAreaForTest(TEST_ZONE_ID, TEST_SUBZONE_B);
    _member->UpdateArea(TEST_SUBZONE_B);
    ASSERT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_ZONE);
    EXPECT_EQ(BuildChangedStats().zoneId, uint16(TEST_SUBZONE_B));
}

TEST_F(PartyMemberStatusTest, VehicleBoardAndExitSyncStatusAndSeat)
{
    TestCreature* vehicleBase = CreateTestCreature(90730, 90730, TEST_FACTION_HOSTILE_TO_MONSTERS);
    ASSERT_TRUE(vehicleBase->CreateVehicleKit(TEST_VEHICLE_ID, 90730));
    Vehicle* vehicle = vehicleBase->GetVehicleKit();
    ASSERT_NE(vehicle, nullptr);

    _member->EnterVehicleBeforeCreate(vehicle, 0);
    ASSERT_EQ(_member->GetVehicle(), vehicle);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_VEHICLE_SEAT);

    if (_member->GetGroupUpdateFlag() & (GROUP_UPDATE_FLAG_STATUS | GROUP_UPDATE_FLAG_VEHICLE_SEAT))
    {
        ParsedPartyStats boarded = BuildChangedStats();
        EXPECT_TRUE(boarded.status & MEMBER_STATUS_VEHICLE);
        EXPECT_EQ(boarded.vehicleSeatId, TEST_VEHICLE_SEAT_0);
    }

    ParsedPartyStats fullBoarded = RequestFullStats(_viewer, _member);
    EXPECT_TRUE(fullBoarded.status & MEMBER_STATUS_VEHICLE);
    EXPECT_TRUE(fullBoarded.mask & GROUP_UPDATE_FLAG_VEHICLE_SEAT);
    EXPECT_EQ(fullBoarded.vehicleSeatId, TEST_VEHICLE_SEAT_0);

    Position exitPos(0.0f, 0.0f, 0.0f, 0.0f);
    _member->_ExitVehicle(&exitPos);
    EXPECT_EQ(_member->GetVehicle(), nullptr);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_STATUS);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_VEHICLE_SEAT);

    if (_member->GetGroupUpdateFlag() & (GROUP_UPDATE_FLAG_STATUS | GROUP_UPDATE_FLAG_VEHICLE_SEAT))
    {
        ParsedPartyStats exited = BuildChangedStats();
        EXPECT_FALSE(exited.status & MEMBER_STATUS_VEHICLE);
        EXPECT_EQ(exited.vehicleSeatId, 0u);
    }

    vehicleBase->RemoveVehicleKit();
}

TEST_F(PartyMemberStatusTest, FullStatsSetsRafFlagOnlyForLinkedRequester)
{
    TestPlayer* recruiter = CreatePlayerWithRecruiter(90741, "RafRecruiter", 0, true);
    TestPlayer* recruit   = CreatePlayerWithRecruiter(90742, "RafRecruit", 90741, false);
    _group->Add(recruiter);
    _group->Add(recruit);

    EXPECT_TRUE(RequestFullStats(recruiter, recruit).status & MEMBER_STATUS_RAF);
    EXPECT_TRUE(RequestFullStats(recruit, recruiter).status & MEMBER_STATUS_RAF);
    EXPECT_FALSE(RequestFullStats(_viewer, recruit).status & MEMBER_STATUS_RAF);
    EXPECT_FALSE(RequestFullStats(_viewer, recruiter).status & MEMBER_STATUS_RAF);

    recruit->SetGroupUpdateFlag(GROUP_UPDATE_FLAG_STATUS);
    WorldPacket broadcast;
    recruit->GetSession()->BuildPartyMemberStatsChangedPacket(recruit, &broadcast);
    recruit->SendUpdateToOutOfRangeGroupMembers();
    EXPECT_FALSE(ParsePartyStatsPacket(broadcast, false).status & MEMBER_STATUS_RAF);

    recruiter->RemoveFromWorld();
    recruit->RemoveFromWorld();
}

TEST_F(PartyMemberStatusTest, ControlledVehicleSyncsPetFieldsInBothPacketsAndUpdates)
{
    TestCreature* vehicleBase = CreateRegisteredVehicle(90750, 90750, TEST_VEHICLE_CONTROL_ID, "Siege Vehicle");
    Vehicle* vehicle = vehicleBase->GetVehicleKit();
    ASSERT_NE(vehicle, nullptr);

    vehicleBase->SetDisplayId(25001);
    vehicleBase->SetMaxHealth(50000);
    vehicleBase->SetHealth(42000);
    vehicleBase->setPowerType(POWER_ENERGY);
    vehicleBase->SetMaxPower(POWER_ENERGY, 100);
    vehicleBase->SetPower(POWER_ENERGY, 75);
    ASSERT_NE(vehicleBase->AddAura(_vehicleBuff.get(), 1, vehicleBase), nullptr);

    _member->EnterVehicleBeforeCreate(vehicle, 0);
    ASSERT_EQ(_member->GetCharm(), vehicleBase);
    EXPECT_EQ(_member->GetGroupUpdateFlag() & GROUP_UPDATE_PET, uint32(GROUP_UPDATE_PET));

    ParsedPartyStats boarded = BuildChangedStats();
    EXPECT_EQ(boarded.petGuid, vehicleBase->GetGUID());
    EXPECT_EQ(boarded.petName, "Siege Vehicle");
    EXPECT_EQ(boarded.petModelId, 25001u);
    EXPECT_EQ(boarded.petHealth, 42000u);
    EXPECT_EQ(boarded.petMaxHealth, 50000u);
    EXPECT_EQ(boarded.petPowerType, uint8(POWER_ENERGY));
    EXPECT_EQ(boarded.petPower, 75u);
    EXPECT_EQ(boarded.petMaxPower, 100u);
    EXPECT_EQ(boarded.petAuras[0], VEHICLE_BUFF_SPELL_ID);

    ParsedPartyStats fullBoarded = RequestFullStats(_viewer, _member);
    EXPECT_EQ(fullBoarded.petGuid, vehicleBase->GetGUID());
    EXPECT_EQ(fullBoarded.petName, "Siege Vehicle");
    EXPECT_EQ(fullBoarded.petModelId, 25001u);
    EXPECT_EQ(fullBoarded.petHealth, 42000u);
    EXPECT_EQ(fullBoarded.petMaxHealth, 50000u);
    EXPECT_EQ(fullBoarded.petPowerType, uint8(POWER_ENERGY));
    EXPECT_EQ(fullBoarded.petPower, 75u);
    EXPECT_EQ(fullBoarded.petMaxPower, 100u);
    EXPECT_EQ(fullBoarded.petAuras[0], VEHICLE_BUFF_SPELL_ID);

    vehicleBase->SetHealth(30000);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_CUR_HP);
    EXPECT_EQ(BuildChangedStats().petHealth, 30000u);

    vehicleBase->SetMaxHealth(60000);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_MAX_HP);
    EXPECT_EQ(BuildChangedStats().petMaxHealth, 60000u);

    vehicleBase->SetPower(POWER_ENERGY, 40);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_CUR_POWER);
    EXPECT_EQ(BuildChangedStats().petPower, 40u);

    vehicleBase->SetMaxPower(POWER_ENERGY, 120);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_MAX_POWER);
    EXPECT_EQ(BuildChangedStats().petMaxPower, 120u);

    vehicleBase->setPowerType(POWER_MANA);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_POWER_TYPE);
    EXPECT_EQ(BuildChangedStats().petPowerType, uint8(POWER_MANA));

    vehicleBase->SetDisplayId(25002);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_MODEL_ID);
    EXPECT_EQ(BuildChangedStats().petModelId, 25002u);

    ASSERT_NE(vehicleBase->AddAura(_petBuff.get(), 1, vehicleBase), nullptr);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_AURAS);
    ParsedPartyStats auraChanged = BuildChangedStats();
    EXPECT_EQ(auraChanged.petAuras[1], PET_BUFF_SPELL_ID);

    Position exitPos(0.0f, 0.0f, 0.0f, 0.0f);
    _member->_ExitVehicle(&exitPos);
    EXPECT_EQ(_member->GetGroupUpdateFlag() & GROUP_UPDATE_PET, uint32(GROUP_UPDATE_PET));

    ParsedPartyStats exited = BuildChangedStats();
    EXPECT_TRUE(exited.petGuid.IsEmpty());
    EXPECT_TRUE(exited.petName.empty());
    EXPECT_EQ(exited.petModelId, 0u);
    EXPECT_EQ(exited.petHealth, 0u);
    EXPECT_EQ(exited.petMaxHealth, 0u);

    ParsedPartyStats fullExited = RequestFullStats(_viewer, _member);
    EXPECT_FALSE(fullExited.mask & GROUP_UPDATE_FLAG_PET_GUID);
    EXPECT_TRUE(fullExited.petName.empty());
}

TEST_F(PartyMemberStatusTest, ControlledVehicleOverridesOwnPetAndRestoresItOnExit)
{
    CreatureTemplate petTmpl{};
    petTmpl.Entry = 90760;
    petTmpl.faction = TEST_FACTION_HOSTILE_TO_MONSTERS;
    petTmpl.minlevel = 80;
    petTmpl.maxlevel = 80;
    petTmpl.unit_class = CLASS_WARRIOR;
    petTmpl.DamageModifier = 1.0f;
    petTmpl.BaseAttackTime = 2000;
    petTmpl.RangeAttackTime = 2000;
    petTmpl.BaseVariance = 1.0f;
    petTmpl.RangeVariance = 1.0f;
    petTmpl.ModHealth = 1.0f;

    auto* pet = new TestControlledPet(_member);
    pet->ForceInitValues(90760, &petTmpl);
    pet->SetName("Wolf");
    pet->SetMap(GetTestMap());
    GetTestMap()->GetObjectsStore().Insert<Creature>(pet->GetGUID(), pet);
    pet->AddToWorld();

    struct PetGuard
    {
        TestPlayer* Owner;
        TestControlledPet* PetPtr;
        Map* TestMapPtr;

        ~PetGuard()
        {
            PetPtr->FlushAuras();
            if (Owner->GetPetGUID() == PetPtr->GetGUID())
                Owner->SetMinion(PetPtr, false);

            PetPtr->GetObjectVisibilityContainer().CleanVisibilityReferences();
            TestMapPtr->GetObjectsStore().Remove<Creature>(PetPtr->GetGUID());
            if (PetPtr->IsInWorld())
                PetPtr->RemoveFromWorld();

            PetPtr->ResetMap();
            delete PetPtr;
        }
    } petGuard{ _member, pet, GetTestMap() };

    _member->SetMinion(pet, true);
    ASSERT_NE(pet->AddAura(_petBuff.get(), 1, pet), nullptr);
    EXPECT_EQ(_member->GetGroupUpdateFlag() & GROUP_UPDATE_PET, uint32(GROUP_UPDATE_PET));

    ParsedPartyStats initialPet = BuildChangedStats();
    EXPECT_EQ(initialPet.petGuid, pet->GetGUID());
    EXPECT_EQ(initialPet.petName, "Wolf");
    EXPECT_EQ(initialPet.petAuras[0], PET_BUFF_SPELL_ID);

    TestCreature* vehicleBase = CreateRegisteredVehicle(90761, 90761, TEST_VEHICLE_KEEP_PET_ID, "Command Tank");
    Vehicle* vehicle = vehicleBase->GetVehicleKit();
    ASSERT_NE(vehicle, nullptr);
    vehicleBase->SetMaxHealth(40000);
    vehicleBase->SetHealth(35000);
    ASSERT_NE(vehicleBase->AddAura(_vehicleBuff.get(), 1, vehicleBase), nullptr);

    // Passenger seat without control keeps the own pet fields intact
    _member->EnterVehicleBeforeCreate(vehicle, 1);
    EXPECT_EQ(_member->GetGroupUpdateFlag() & GROUP_UPDATE_PET, 0u);
    EXPECT_EQ(RequestFullStats(_viewer, _member).petGuid, pet->GetGUID());
    Position exitPos(0.0f, 0.0f, 0.0f, 0.0f);
    _member->_ExitVehicle(&exitPos);
    ClearPendingUpdates();

    // Controllable seat replaces pet fields with the vehicle and resets the pet aura delta
    _member->EnterVehicleBeforeCreate(vehicle, 0);
    EXPECT_EQ(_member->GetGroupUpdateFlag() & GROUP_UPDATE_PET, uint32(GROUP_UPDATE_PET));
    ParsedPartyStats inVehicle = BuildChangedStats();
    EXPECT_EQ(inVehicle.petGuid, vehicleBase->GetGUID());
    EXPECT_EQ(inVehicle.petName, "Command Tank");
    EXPECT_EQ(inVehicle.petHealth, 35000u);
    EXPECT_EQ(inVehicle.petAuras[0], VEHICLE_BUFF_SPELL_ID);

    // Own pet changes must not set pet group flags while the vehicle stands in its place
    pet->SetHealth(5000);
    pet->SetMaxHealth(9000);
    pet->SetPower(POWER_MANA, 1200);
    pet->SetMaxPower(POWER_MANA, 6000);
    pet->SetDisplayId(12002);
    pet->RemoveAurasDueToSpell(PET_BUFF_SPELL_ID);
    ASSERT_NE(pet->AddAura(_petBuff.get(), 1, pet), nullptr);
    EXPECT_EQ(_member->GetGroupUpdateFlag() & GROUP_UPDATE_PET, 0u);

    // Exiting restores the own pet fields and starts the aura list cleanly from the pet
    _member->_ExitVehicle(&exitPos);
    EXPECT_EQ(_member->GetGroupUpdateFlag() & GROUP_UPDATE_PET, uint32(GROUP_UPDATE_PET));

    ParsedPartyStats restored = BuildChangedStats();
    EXPECT_EQ(restored.petGuid, pet->GetGUID());
    EXPECT_EQ(restored.petName, "Wolf");
    EXPECT_EQ(restored.petModelId, 12002u);
    EXPECT_EQ(restored.petHealth, 5000u);
    EXPECT_EQ(restored.petMaxHealth, 9000u);
    EXPECT_EQ(restored.petPower, 1200u);
    EXPECT_EQ(restored.petMaxPower, 6000u);
    EXPECT_EQ(restored.petAuras[0], PET_BUFF_SPELL_ID);

    ParsedPartyStats fullRestored = RequestFullStats(_viewer, _member);
    EXPECT_EQ(fullRestored.petGuid, pet->GetGUID());
    EXPECT_EQ(fullRestored.petHealth, 5000u);
    EXPECT_EQ(fullRestored.petAuras[0], PET_BUFF_SPELL_ID);
}

TEST_F(PartyMemberStatusTest, CharmedPlayerFillsPetFieldsAndInRangeSendsNoPacket)
{
    TestPlayer* target = CreateRegisteredPlayer(90771, "Mindtarget");
    target->SetMaxHealth(12000);
    target->SetHealth(11000);
    _group->Add(target);
    ClearPendingUpdates();
    target->SendUpdateToOutOfRangeGroupMembers();

    // Viewer and target are at the same spot as _member: no out-of-range packets may be sent
    FullStatsCapture::SentStats.clear();
    FullStatsCapture::CapturingStats = true;
    ASSERT_TRUE(target->SetCharmedBy(_member, CHARM_TYPE_CHARM));
    EXPECT_EQ(_member->GetGroupUpdateFlag() & GROUP_UPDATE_PET, uint32(GROUP_UPDATE_PET));

    _member->SendUpdateToOutOfRangeGroupMembers();
    FullStatsCapture::CapturingStats = false;
    EXPECT_TRUE(FullStatsCapture::SentStats.empty());

    ParsedPartyStats fullCharmed = RequestFullStats(_viewer, _member);
    EXPECT_EQ(fullCharmed.petGuid, target->GetGUID());
    EXPECT_EQ(fullCharmed.petName, "Mindtarget");
    EXPECT_EQ(fullCharmed.petHealth, 11000u);
    EXPECT_EQ(fullCharmed.petMaxHealth, 12000u);

    target->SetHealth(9000);
    EXPECT_TRUE(target->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_CUR_HP);
    EXPECT_TRUE(_member->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_CUR_HP);
    EXPECT_EQ(BuildChangedStats().petHealth, 9000u);

    target->RemoveCharmedBy(_member);
    EXPECT_EQ(_member->GetGroupUpdateFlag() & GROUP_UPDATE_PET, uint32(GROUP_UPDATE_PET));
    EXPECT_TRUE(BuildChangedStats().petGuid.IsEmpty());
}
