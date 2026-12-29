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
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellAuras.h"
#include "Vehicle.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 GHOST_AURA_SPELL_ID  = 90701;
    constexpr uint32 TEST_VEHICLE_ID      = 90710;
    constexpr uint32 TEST_VEHICLE_SEAT_0  = 90711;
    constexpr uint32 TEST_VEHICLE_SEAT_1  = 90712;
    constexpr uint32 TEST_ZONE_ID         = 12;
    constexpr uint32 TEST_SUBZONE_A       = 87;
    constexpr uint32 TEST_SUBZONE_B       = 9;

    class FullStatsCapture : public ServerScript
    {
    public:
        FullStatsCapture() : ServerScript("PartyMemberStatusFullCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (Capturing && packet.GetOpcode() == SMSG_PARTY_MEMBER_STATS_FULL)
                Sent.push_back(packet);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new FullStatsCapture();
        }

        inline static FullStatsCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<WorldPacket> Sent;
    };

    struct ParsedPartyStats
    {
        uint32 mask = 0;
        uint16 status = 0;
        uint16 zoneId = 0;
        uint32 vehicleSeatId = 0;
    };

    void SkipAuraBlock(WorldPacket& packet)
    {
        uint64 auraMask = packet.read<uint64>();
        for (uint8 i = 0; i < 64; ++i)
            if (auraMask & (uint64(1) << i))
            {
                packet.read_skip<uint32>();
                packet.read_skip<uint8>();
            }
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
            SkipAuraBlock(packet);

        if (out.mask & GROUP_UPDATE_FLAG_PET_GUID)
            packet.read_skip<uint64>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_NAME)
        {
            std::string petName;
            packet >> petName;
        }

        if (out.mask & GROUP_UPDATE_FLAG_PET_MODEL_ID)
            packet.read_skip<uint16>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_CUR_HP)
            packet.read_skip<uint32>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_MAX_HP)
            packet.read_skip<uint32>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_POWER_TYPE)
            packet.read_skip<uint8>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_CUR_POWER)
            packet.read_skip<uint16>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_MAX_POWER)
            packet.read_skip<uint16>();

        if (out.mask & GROUP_UPDATE_FLAG_PET_AURAS)
            SkipAuraBlock(packet);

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
            EnsureVehicleEntries();

            _ghostSpell = SpellInfoBuilder()
                .WithId(GHOST_AURA_SPELL_ID)
                .WithAttributesEx3(SPELL_ATTR3_ALLOW_AURA_WHILE_DEAD)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_GHOST)
                .BuildUnique();

            _member = CreateTestPlayer(90721, "Statusmember");
            _viewer = CreateTestPlayer(90722, "Statusviewer");
            _group = std::make_unique<TestGroup>();
            _group->Add(_member);
            _group->Add(_viewer);
            ClearPendingUpdates();
        }

        void TearDown() override
        {
            FullStatsCapture::Capturing = false;
            FullStatsCapture::Sent.clear();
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
            return ParsePartyStatsPacket(data, false);
        }

        ParsedPartyStats RequestFullStats(Player* requester, Player* target)
        {
            ObjectAccessor::AddObject(target);
            FullStatsCapture::Sent.clear();
            FullStatsCapture::Capturing = true;
            WorldPacket request(CMSG_REQUEST_PARTY_MEMBER_STATS, 8);
            request << target->GetGUID();
            requester->GetSession()->HandleRequestPartyMemberStatsOpcode(request);
            FullStatsCapture::Capturing = false;
            ObjectAccessor::RemoveObject(target);
            EXPECT_EQ(FullStatsCapture::Sent.size(), 1u);
            return FullStatsCapture::Sent.empty()
                ? ParsedPartyStats()
                : ParsePartyStatsPacket(FullStatsCapture::Sent.front(), true);
        }

        std::unique_ptr<SpellInfo> _ghostSpell;
        TestPlayer* _member = nullptr;
        TestPlayer* _viewer = nullptr;
        std::unique_ptr<TestGroup> _group;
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
    EXPECT_TRUE(statusChanged);
    if (statusChanged)
    {
        EXPECT_FALSE(BuildChangedStats().status & MEMBER_STATUS_PVP);
    }

    charmer->SetCharm(_member, false);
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
