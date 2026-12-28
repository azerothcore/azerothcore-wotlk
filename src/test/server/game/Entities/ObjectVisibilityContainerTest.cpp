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
#include "CellImpl.h"
#include "CreatureAI.h"
#include "GridNotifiers.h"
#include "MovementGenerator.h"
#include "ObjectGuid.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SpellInfoTestHelper.h"
#include "UpdateData.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <boost/version.hpp>
#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session = nullptr;
    uint16 Opcode = 0;
    WorldPacket Packet;
};

class VisibilityPacketCapture : public ServerScript
{
public:
    VisibilityPacketCapture() : ServerScript("VisibilityPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_UPDATE_OBJECT && opcode != SMSG_AURA_UPDATE_ALL &&
            opcode != SMSG_ATTACKSTART && opcode != SMSG_DESTROY_OBJECT &&
            opcode != SMSG_ARENA_UNIT_DESTROYED)
            return;

        CapturedPacket entry;
        entry.Session = session;
        entry.Opcode = opcode;
        entry.Packet = packet;
        Packets.push_back(std::move(entry));
    }

    static void EnsureRegistered()
    {
        static VisibilityPacketCapture* instance = new VisibilityPacketCapture();
        (void)instance;
    }

    static void Reset()
    {
        Packets.clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
    }

    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Packets;
};

struct DecodedUpdateHeader
{
    uint32 BlockCount = 0;
    uint8 FirstBlockType = 0xFF;
    std::vector<ObjectGuid> OutOfRangeGuids;
};

DecodedUpdateHeader DecodeUpdatePacketHeader(WorldPacket const& pkt)
{
    DecodedUpdateHeader result;
    WorldPacket copy(pkt);
    copy.rpos(0);
    copy >> result.BlockCount;
    if (result.BlockCount == 0)
        return result;

    copy >> result.FirstBlockType;
    if (result.FirstBlockType == UPDATETYPE_OUT_OF_RANGE_OBJECTS)
    {
        uint32 count = 0;
        copy >> count;
        result.OutOfRangeGuids.reserve(count);
        for (uint32 i = 0; i < count; ++i)
        {
            ObjectGuid guid;
            copy >> guid.ReadAsPacked();
            result.OutOfRangeGuids.push_back(guid);
        }
    }

    return result;
}

struct RelocationSightEvent
{
    Unit const* Seen = nullptr;
    std::size_t PacketsFlushedBeforeSight = 0;
};

class RelocationSightTrackerAI : public CreatureAI
{
public:
    explicit RelocationSightTrackerAI(Creature* creature) : CreatureAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override { }

    void MoveInLineOfSight(Unit* who) override
    {
        RelocationSightEvent ev;
        ev.Seen = who;
        ev.PacketsFlushedBeforeSight = VisibilityPacketCapture::Packets.size();
        SightLog.push_back(ev);
    }

    std::vector<RelocationSightEvent> SightLog;
};

class ObjectVisibilityContainerTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        VisibilityPacketCapture::EnsureRegistered();
        VisibilityPacketCapture::Stop();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();
    }

    void TearDown() override
    {
        VisibilityPacketCapture::Stop();
        VisibilityPacketCapture::Packets.clear();

        for (TestPlayer* player : _players)
        {
            player->GetObjectVisibilityContainer().CleanVisibilityReferences();
            if (player->IsInGrid())
                player->RemoveFromGrid();
        }

        for (TestCreature* creature : _creatures)
        {
            creature->AttackStop();
            creature->GetObjectVisibilityContainer().CleanVisibilityReferences();
            if (creature->IsInGrid())
                creature->RemoveFromGrid();
        }

        _players.clear();
        _creatures.clear();
        IntegrationTestFixture::TearDown();
    }

    template <class T>
    void PlaceInTestGrid(T* obj, float x, float y, float z)
    {
        obj->Relocate(x, y, z, 0.0f);
        Cell const cell(x, y);
        GetTestMap()->LoadGrid(x, y);
        for (auto gItr = GetTestMap()->begin(); gItr != GetTestMap()->end(); ++gItr)
        {
            MapGridType* grid = gItr->GetSource();
            if (grid && grid->GetX() == cell.GridX() && grid->GetY() == cell.GridY())
            {
                grid->AddGridObject(cell.CellX(), cell.CellY(), obj);
                return;
            }
        }
    }

    TestPlayer* AddPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        _players.push_back(player);
        return player;
    }

    TestCreature* AddCreature(ObjectGuid::LowType guidLow, uint32 entry = 12345)
    {
        TestCreature* creature = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_ALL);
        _creatures.push_back(creature);
        return creature;
    }

private:
    std::vector<TestPlayer*> _players;
    std::vector<TestCreature*> _creatures;
};
}

TEST_F(ObjectVisibilityContainerTest, EmptyContainerAndFlatMapSizing)
{
#if BOOST_VERSION >= 108100
    EXPECT_LE(sizeof(VisiblePlayersMap), 48u);
    EXPECT_LE(sizeof(ObjectVisibilityContainer), 64u);
#endif

    TestPlayer* player = AddPlayer(1, "SoloPlayer");
    TestCreature* creature = AddCreature(10);

    EXPECT_TRUE(player->GetObjectVisibilityContainer().GetVisiblePlayersMap().empty());
    ASSERT_NE(player->GetObjectVisibilityContainer().GetVisibleWorldObjectsMap(), nullptr);
    EXPECT_TRUE(player->GetObjectVisibilityContainer().GetVisibleWorldObjectsMap()->empty());
    EXPECT_EQ(creature->GetObjectVisibilityContainer().GetVisibleWorldObjectsMap(), nullptr);
    EXPECT_TRUE(creature->GetObjectVisibilityContainer().GetVisiblePlayersMap().empty());

#if BOOST_VERSION >= 108100
    EXPECT_EQ(player->GetObjectVisibilityContainer().GetVisiblePlayersMap().bucket_count(), 0u);
    EXPECT_EQ(player->GetObjectVisibilityContainer().GetVisibleWorldObjectsMap()->bucket_count(), 0u);
    EXPECT_EQ(creature->GetObjectVisibilityContainer().GetVisiblePlayersMap().bucket_count(), 0u);
#endif

    EXPECT_TRUE(player->HaveAtClient(player));
    EXPECT_TRUE(player->HaveAtClient(player->GetGUID()));
    EXPECT_FALSE(player->HaveAtClient(creature));
    EXPECT_FALSE(player->HaveAtClient(creature->GetGUID()));
}

TEST_F(ObjectVisibilityContainerTest, BidirectionalLinkUnlinkAndEmptyShrink)
{
    TestPlayer* observer = AddPlayer(1, "Observer");
    TestPlayer* other = AddPlayer(2, "Other");
    TestCreature* creature = AddCreature(10);

    // Self-link is ignored.
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(observer);
    EXPECT_TRUE(observer->GetObjectVisibilityContainer().GetVisibleWorldObjectsMap()->empty());
    EXPECT_TRUE(observer->GetObjectVisibilityContainer().GetVisiblePlayersMap().empty());

    // Non-player link is ignored.
    creature->GetObjectVisibilityContainer().LinkWorldObjectVisibility(observer);
    EXPECT_TRUE(observer->GetObjectVisibilityContainer().GetVisiblePlayersMap().empty());

    // Bidirectional link (idempotent on duplicate link).
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(creature);
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(creature);
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(other);

    EXPECT_EQ(observer->GetObjectVisibilityContainer().GetVisibleWorldObjectsMap()->size(), 2u);
    EXPECT_TRUE(observer->HaveAtClient(creature));
    EXPECT_TRUE(observer->HaveAtClient(other));
    EXPECT_EQ(creature->GetObjectVisibilityContainer().GetVisiblePlayersMap().size(), 1u);
    EXPECT_EQ(other->GetObjectVisibilityContainer().GetVisiblePlayersMap().size(), 1u);
    EXPECT_TRUE(creature->GetObjectVisibilityContainer().GetVisiblePlayersMap().contains(observer->GetGUID()));
    EXPECT_TRUE(other->GetObjectVisibilityContainer().GetVisiblePlayersMap().contains(observer->GetGUID()));

    // Unlink one object: creature table shrinks back to 0 when empty, observer still has other.
    observer->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(creature);
    EXPECT_FALSE(observer->HaveAtClient(creature));
    EXPECT_TRUE(observer->HaveAtClient(other));
    EXPECT_TRUE(creature->GetObjectVisibilityContainer().GetVisiblePlayersMap().empty());
#if BOOST_VERSION >= 108100
    EXPECT_EQ(creature->GetObjectVisibilityContainer().GetVisiblePlayersMap().bucket_count(), 0u);
#endif

    // Unlink last object: both observer and other shrink back to 0.
    observer->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(other);
    EXPECT_FALSE(observer->HaveAtClient(other));
    EXPECT_TRUE(observer->GetObjectVisibilityContainer().GetVisibleWorldObjectsMap()->empty());
    EXPECT_TRUE(other->GetObjectVisibilityContainer().GetVisiblePlayersMap().empty());
#if BOOST_VERSION >= 108100
    EXPECT_EQ(observer->GetObjectVisibilityContainer().GetVisibleWorldObjectsMap()->bucket_count(), 0u);
    EXPECT_EQ(other->GetObjectVisibilityContainer().GetVisiblePlayersMap().bucket_count(), 0u);
#endif
}

TEST_F(ObjectVisibilityContainerTest, BulkInsertRehashIterationEraseAndClean)
{
    TestPlayer* observer = AddPlayer(1, "HubObserver");
    constexpr uint32 COUNT = 200;

    std::vector<TestCreature*> targets;
    targets.reserve(COUNT);
    for (uint32 i = 0; i < COUNT; ++i)
    {
        TestCreature* c = AddCreature(100 + i, 12345 + (i % 10));
        targets.push_back(c);
        observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(c);
    }

    VisibleWorldObjectsMap* visible = observer->GetObjectVisibilityContainer().GetVisibleWorldObjectsMap();
    ASSERT_EQ(visible->size(), COUNT);
    for (TestCreature* c : targets)
    {
        EXPECT_TRUE(observer->HaveAtClient(c));
        EXPECT_EQ(c->GetObjectVisibilityContainer().GetVisiblePlayersMap().size(), 1u);
    }

    // Partial iteration-erase using UnlinkVisibilityFromPlayer (mirrors VisibleNotifier::SendToSelf).
    std::set<ObjectGuid> erasedGuids;
    for (VisibleWorldObjectsMap::iterator itr = visible->begin(); itr != visible->end();)
    {
        WorldObject* obj = itr->second;
        if ((obj->GetGUID().GetCounter() % 2) == 0)
        {
            erasedGuids.insert(obj->GetGUID());
            itr = observer->GetObjectVisibilityContainer().UnlinkVisibilityFromPlayer(obj, itr);
        }
        else
            ++itr;
    }

    EXPECT_EQ(erasedGuids.size(), COUNT / 2);
    EXPECT_EQ(visible->size(), COUNT / 2);

    for (TestCreature* c : targets)
    {
        bool const shouldBeErased = (c->GetGUID().GetCounter() % 2) == 0;
        EXPECT_EQ(observer->HaveAtClient(c), !shouldBeErased);
        EXPECT_EQ(c->GetObjectVisibilityContainer().GetVisiblePlayersMap().empty(), shouldBeErased);
#if BOOST_VERSION >= 108100
        EXPECT_TRUE(!shouldBeErased ||
                    c->GetObjectVisibilityContainer().GetVisiblePlayersMap().bucket_count() == 0u);
#endif
    }

    // CleanVisibilityReferences removes all remaining reciprocal links and frees storage.
    observer->GetObjectVisibilityContainer().CleanVisibilityReferences();
    EXPECT_TRUE(visible->empty());
#if BOOST_VERSION >= 108100
    EXPECT_EQ(visible->bucket_count(), 0u);
#endif
    for (TestCreature* c : targets)
    {
        EXPECT_TRUE(c->GetObjectVisibilityContainer().GetVisiblePlayersMap().empty());
#if BOOST_VERSION >= 108100
        EXPECT_EQ(c->GetObjectVisibilityContainer().GetVisiblePlayersMap().bucket_count(), 0u);
#endif
    }
}

TEST_F(ObjectVisibilityContainerTest, UnlinkVisibilityFromWorldObjectDrain)
{
    TestCreature* boss = AddCreature(500);
    constexpr uint32 VIEWERS = 64;

    std::vector<TestPlayer*> viewers;
    viewers.reserve(VIEWERS);
    for (uint32 i = 0; i < VIEWERS; ++i)
    {
        TestPlayer* p = AddPlayer(10 + i, "Viewer" + std::to_string(i));
        viewers.push_back(p);
        p->GetObjectVisibilityContainer().LinkWorldObjectVisibility(boss);
    }

    VisiblePlayersMap& visiblePlayers = boss->GetObjectVisibilityContainer().GetVisiblePlayersMap();
    ASSERT_EQ(visiblePlayers.size(), VIEWERS);

    // Full drain via UnlinkVisibilityFromWorldObject (mirrors WorldObject::DestroyForVisiblePlayers).
    uint32 visited = 0;
    for (VisiblePlayersMap::iterator itr = visiblePlayers.begin(); itr != visiblePlayers.end();)
    {
        Player* viewer = itr->second;
        itr = boss->GetObjectVisibilityContainer().UnlinkVisibilityFromWorldObject(viewer, itr);
        ++visited;
    }

    if (visiblePlayers.empty() && visiblePlayers.bucket_count() > 0)
        visiblePlayers.rehash(0);

    EXPECT_EQ(visited, VIEWERS);
    EXPECT_TRUE(visiblePlayers.empty());
#if BOOST_VERSION >= 108100
    EXPECT_EQ(visiblePlayers.bucket_count(), 0u);
#endif

    for (TestPlayer* p : viewers)
    {
        EXPECT_FALSE(p->HaveAtClient(boss));
        EXPECT_TRUE(p->GetObjectVisibilityContainer().GetVisibleWorldObjectsMap()->empty());
#if BOOST_VERSION >= 108100
        EXPECT_EQ(p->GetObjectVisibilityContainer().GetVisibleWorldObjectsMap()->bucket_count(), 0u);
#endif
    }
}

TEST_F(ObjectVisibilityContainerTest, VisibilityUpdateBatchCoalescesAndOrdersCreateBeforeInitialPackets)
{
    TestPlayer* observer = AddPlayer(1, "Observer");
    TestCreature* dummy = AddCreature(100);
    TestCreature* c1 = AddCreature(101);
    TestCreature* c2 = AddCreature(102);
    TestCreature* c3 = AddCreature(103);

    // Put creatures in melee attack state so GetInitialVisiblePackets emits SMSG_ATTACKSTART.
    ASSERT_TRUE(c1->Attack(dummy, true));
    ASSERT_TRUE(c2->Attack(dummy, true));
    ASSERT_TRUE(c3->Attack(dummy, true));

    VisibilityPacketCapture::Reset();

    Acore::VisibilityUpdateBatch batch;
    batch.AppendCreate(observer, c1);
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(c1);
    batch.AppendCreate(observer, c2);
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(c2);
    batch.AppendCreate(observer, c3);
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(c3);

    // Nothing flushed yet before FlushAll().
    EXPECT_TRUE(VisibilityPacketCapture::Packets.empty());

    batch.FlushAll();
    EXPECT_TRUE(batch.Empty());

    // First packet MUST be the single coalesced SMSG_UPDATE_OBJECT with 3 CREATE blocks,
    // followed by 3 SMSG_ATTACKSTART initial visible packets.
    ASSERT_EQ(VisibilityPacketCapture::Packets.size(), 4u);
    EXPECT_EQ(VisibilityPacketCapture::Packets[0].Opcode, SMSG_UPDATE_OBJECT);

    DecodedUpdateHeader const hdr = DecodeUpdatePacketHeader(VisibilityPacketCapture::Packets[0].Packet);
    EXPECT_EQ(hdr.BlockCount, 3u);
    EXPECT_TRUE(hdr.FirstBlockType == UPDATETYPE_CREATE_OBJECT || hdr.FirstBlockType == UPDATETYPE_CREATE_OBJECT2);
    EXPECT_TRUE(hdr.OutOfRangeGuids.empty());

    EXPECT_EQ(VisibilityPacketCapture::Packets[1].Opcode, SMSG_ATTACKSTART);
    EXPECT_EQ(VisibilityPacketCapture::Packets[2].Opcode, SMSG_ATTACKSTART);
    EXPECT_EQ(VisibilityPacketCapture::Packets[3].Opcode, SMSG_ATTACKSTART);
}

TEST_F(ObjectVisibilityContainerTest, VisibilityUpdateBatchCreateThenOutOfRangeFlushesFirst)
{
    TestPlayer* observer = AddPlayer(1, "Observer");
    TestCreature* dummy = AddCreature(200);
    TestCreature* target = AddCreature(201);
    ASSERT_TRUE(target->Attack(dummy, true));

    VisibilityPacketCapture::Reset();

    Acore::VisibilityUpdateBatch batch;
    batch.AppendCreate(observer, target);
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(target);

    // Same GUID transitions OUT_OF_RANGE in the same batch: MUST flush CREATE + initial packets
    // BEFORE queuing OUT_OF_RANGE so UpdateData::BuildPacket never inverts OUT_OF_RANGE before CREATE.
    batch.AddOutOfRangeGuid(observer, target->GetGUID());
    observer->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(target);

    // Flush of CREATE + SMSG_ATTACKSTART must already have occurred before FlushAll().
    ASSERT_EQ(VisibilityPacketCapture::Packets.size(), 2u);
    EXPECT_EQ(VisibilityPacketCapture::Packets[0].Opcode, SMSG_UPDATE_OBJECT);
    EXPECT_EQ(VisibilityPacketCapture::Packets[1].Opcode, SMSG_ATTACKSTART);

    DecodedUpdateHeader const createHdr = DecodeUpdatePacketHeader(VisibilityPacketCapture::Packets[0].Packet);
    EXPECT_EQ(createHdr.BlockCount, 1u);
    EXPECT_TRUE(createHdr.OutOfRangeGuids.empty());

    batch.FlushAll();

    // Now the OUT_OF_RANGE packet arrives strictly AFTER the CREATE packet.
    ASSERT_EQ(VisibilityPacketCapture::Packets.size(), 3u);
    EXPECT_EQ(VisibilityPacketCapture::Packets[2].Opcode, SMSG_UPDATE_OBJECT);

    DecodedUpdateHeader const oorHdr = DecodeUpdatePacketHeader(VisibilityPacketCapture::Packets[2].Packet);
    EXPECT_EQ(oorHdr.BlockCount, 1u);
    EXPECT_EQ(oorHdr.FirstBlockType, UPDATETYPE_OUT_OF_RANGE_OBJECTS);
    ASSERT_EQ(oorHdr.OutOfRangeGuids.size(), 1u);
    EXPECT_EQ(oorHdr.OutOfRangeGuids[0], target->GetGUID());
}

TEST_F(ObjectVisibilityContainerTest, VisibilityUpdateBatchDistinctOutOfRangeAndCreateCoalesce)
{
    TestPlayer* observer = AddPlayer(1, "Observer");
    TestCreature* dummy = AddCreature(300);
    TestCreature* leaving = AddCreature(301);
    TestCreature* entering = AddCreature(302);
    ASSERT_TRUE(entering->Attack(dummy, true));

    VisibilityPacketCapture::Reset();

    Acore::VisibilityUpdateBatch batch;
    batch.AppendCreate(observer, entering);
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(entering);

    // Distinct GUID going out of range coalesces into the SAME UpdateData packet
    // (OUT_OF_RANGE block first, CREATE block second).
    batch.AddOutOfRangeGuid(observer, leaving->GetGUID());
    batch.FlushAll();

    ASSERT_EQ(VisibilityPacketCapture::Packets.size(), 2u);
    EXPECT_EQ(VisibilityPacketCapture::Packets[0].Opcode, SMSG_UPDATE_OBJECT);
    EXPECT_EQ(VisibilityPacketCapture::Packets[1].Opcode, SMSG_ATTACKSTART);

    DecodedUpdateHeader const hdr = DecodeUpdatePacketHeader(VisibilityPacketCapture::Packets[0].Packet);
    EXPECT_EQ(hdr.BlockCount, 2u);
    EXPECT_EQ(hdr.FirstBlockType, UPDATETYPE_OUT_OF_RANGE_OBJECTS);
    ASSERT_EQ(hdr.OutOfRangeGuids.size(), 1u);
    EXPECT_EQ(hdr.OutOfRangeGuids[0], leaving->GetGUID());
}

TEST_F(ObjectVisibilityContainerTest, VisibilityUpdateBatchFlushesWhenExceedingChunkLimit)
{
    TestPlayer* observer = AddPlayer(1, "Observer");
    TestCreature* dummy = AddCreature(399);
    constexpr uint32 COUNT = 600;

    std::vector<TestCreature*> creatures;
    creatures.reserve(COUNT);
    for (uint32 i = 0; i < COUNT; ++i)
    {
        TestCreature* c = AddCreature(400 + i);
        ASSERT_TRUE(c->Attack(dummy, true));
        creatures.push_back(c);
    }

    VisibilityPacketCapture::Reset();

    Acore::VisibilityUpdateBatch batch;
    uint32 flushesObserved = 0;
    std::size_t pendingBytes = 0;

    // Verify no flush occurs strictly below MAX_UNCOMPRESSED_BATCH_BYTES (64 KB),
    // and crossing the threshold triggers an immediate intermediate flush.
    for (TestCreature* c : creatures)
    {
        UpdateData probe;
        c->BuildCreateUpdateBlockForPlayer(&probe, observer);
        std::size_t const createBlockBytes = probe.GetDataSize();
        ASSERT_GT(createBlockBytes, 0u);
        ASSERT_LT(createBlockBytes, Acore::VisibilityUpdateBatch::MAX_UNCOMPRESSED_BATCH_BYTES);

        batch.AppendCreate(observer, c);
        observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(c);
        pendingBytes += createBlockBytes;

        std::size_t const beforeCount = VisibilityPacketCapture::Packets.size();
        batch.FlushIfFull(observer);
        if (pendingBytes < Acore::VisibilityUpdateBatch::MAX_UNCOMPRESSED_BATCH_BYTES)
            EXPECT_EQ(VisibilityPacketCapture::Packets.size(), beforeCount);
        else
        {
            EXPECT_GT(VisibilityPacketCapture::Packets.size(), beforeCount);
            ++flushesObserved;
            pendingBytes = 0;
        }
    }

    EXPECT_GE(flushesObserved, 1u);

    batch.FlushAll();

    uint32 updatePackets = 0;
    uint32 attackStartPackets = 0;
    for (auto const& captured : VisibilityPacketCapture::Packets)
    {
        if (captured.Opcode == SMSG_UPDATE_OBJECT)
            ++updatePackets;
        else if (captured.Opcode == SMSG_ATTACKSTART)
            ++attackStartPackets;
    }

    EXPECT_EQ(updatePackets, flushesObserved + (pendingBytes > 0 ? 1u : 0u));
    EXPECT_EQ(attackStartPackets, COUNT);
}

TEST_F(ObjectVisibilityContainerTest, VisibilityUpdateBatchFlushesOutOfRangeOnlyAtChunkLimit)
{
    TestPlayer* observer = AddPlayer(1, "Observer");
    VisibilityPacketCapture::Reset();

    // UpdateData::GetDataSize() accounts for the 5-byte OUT_OF_RANGE header plus 9 bytes per GUID.
    constexpr uint32 OOR_BEFORE_FLUSH =
        (Acore::VisibilityUpdateBatch::MAX_UNCOMPRESSED_BATCH_BYTES - 1u - 5u) / PACKED_GUID_MIN_BUFFER_SIZE;

    Acore::VisibilityUpdateBatch batch;
    for (uint32 i = 1; i <= OOR_BEFORE_FLUSH; ++i)
        batch.AddOutOfRangeGuid(observer, ObjectGuid(HighGuid::Unit, uint32(12345), i));

    // Strictly below 64 KB: no intermediate flush yet.
    EXPECT_TRUE(VisibilityPacketCapture::Packets.empty());

    // Crossing 64 KB triggers an immediate flush of the OUT_OF_RANGE chunk.
    batch.AddOutOfRangeGuid(observer, ObjectGuid(HighGuid::Unit, uint32(12345), OOR_BEFORE_FLUSH + 1u));
    ASSERT_EQ(VisibilityPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(VisibilityPacketCapture::Packets[0].Opcode, SMSG_UPDATE_OBJECT);

    DecodedUpdateHeader const firstHdr = DecodeUpdatePacketHeader(VisibilityPacketCapture::Packets[0].Packet);
    EXPECT_EQ(firstHdr.BlockCount, 1u);
    EXPECT_EQ(firstHdr.FirstBlockType, UPDATETYPE_OUT_OF_RANGE_OBJECTS);
    EXPECT_EQ(firstHdr.OutOfRangeGuids.size(), OOR_BEFORE_FLUSH + 1u);

    // Remaining GUIDs below 64 KB stay buffered until FlushAll().
    batch.AddOutOfRangeGuid(observer, ObjectGuid(HighGuid::Unit, uint32(12345), OOR_BEFORE_FLUSH + 2u));
    batch.AddOutOfRangeGuid(observer, ObjectGuid(HighGuid::Unit, uint32(12345), OOR_BEFORE_FLUSH + 3u));
    EXPECT_EQ(VisibilityPacketCapture::Packets.size(), 1u);

    batch.FlushAll();
    ASSERT_EQ(VisibilityPacketCapture::Packets.size(), 2u);

    DecodedUpdateHeader const secondHdr = DecodeUpdatePacketHeader(VisibilityPacketCapture::Packets[1].Packet);
    EXPECT_EQ(secondHdr.BlockCount, 1u);
    EXPECT_EQ(secondHdr.FirstBlockType, UPDATETYPE_OUT_OF_RANGE_OBJECTS);
    EXPECT_EQ(secondHdr.OutOfRangeGuids.size(), 2u);
}

TEST_F(ObjectVisibilityContainerTest, CoRelocatingPlayerAndCreaturePreserveAINotificationAfterFlush)
{
    TestPlayer* player = AddPlayer(1, "Runner");
    TestCreature* creature = AddCreature(601);

    PlaceInTestGrid<Player>(player, 10.0f, 10.0f, 0.0f);
    PlaceInTestGrid<Creature>(creature, 15.0f, 10.0f, 0.0f);
    player->m_last_notify_position.Relocate(-500.0f, -500.0f, 0.0f);
    creature->m_last_notify_position.Relocate(-500.0f, -500.0f, 0.0f);
    player->SetPhaseMask(1, false);
    creature->SetPhaseMask(1, false);
    player->setDeathState(DeathState::Alive);
    creature->m_SightDistance = 50.0f;

    auto* trackerAI = new RelocationSightTrackerAI(creature);
    creature->AIM_Initialize(trackerAI);

    VisibilityPacketCapture::Reset();

    GetTestMap()->i_objectsForDelayedVisibility.insert(player);
    GetTestMap()->i_objectsForDelayedVisibility.insert(creature);
    GetTestMap()->HandleDelayedVisibility();

    EXPECT_TRUE(GetTestMap()->i_objectsForDelayedVisibility.empty());
    EXPECT_TRUE(player->HaveAtClient(creature));
    EXPECT_TRUE(player->isNeedNotify(NOTIFY_AI_RELOCATION));
    EXPECT_TRUE(creature->isNeedNotify(NOTIFY_AI_RELOCATION));

    ASSERT_EQ(trackerAI->SightLog.size(), 1u);
    EXPECT_EQ(trackerAI->SightLog[0].Seen, player);
    EXPECT_GE(trackerAI->SightLog[0].PacketsFlushedBeforeSight, 1u);
}

namespace
{
class ArenaVisibilityScope
{
public:
    ArenaVisibilityScope(TestMap* map, uint32 instanceId) : _instanceId(instanceId)
    {
        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        _arena = std::make_unique<Battleground>();
        _arena->SetBgTypeID(BATTLEGROUND_AA);
        _arena->SetInstanceID(_instanceId);
        _arena->SetArenaorBGType(true);
        _arena->SetBgMap(reinterpret_cast<BattlegroundMap*>(map));
        sBattlegroundMgr->AddBattleground(_arena.get());
    }

    ~ArenaVisibilityScope()
    {
        for (TestPlayer* player : _players)
            player->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, PLAYER_MAX_BATTLEGROUND_QUEUES,
                                      false, false, TEAM_NEUTRAL);

        _arena->SetBgMap(nullptr);
        _arena.reset();
    }

    void AddPlayer(TestPlayer* player, TeamId team)
    {
        player->SetBattlegroundId(_instanceId, BATTLEGROUND_AA, 0, false, false, team);
        _players.push_back(player);
    }

private:
    uint32 _instanceId = 0;
    std::unique_ptr<Battleground> _arena;
    std::vector<TestPlayer*> _players;
};
}

TEST_F(ObjectVisibilityContainerTest, ArenaOpponentStealthSendsOutOfRangeReappearsWithAurasAndLeaveDestroys)
{
    ArenaVisibilityScope arena(GetTestMap(), 907301);

    TestPlayer* observer = AddPlayer(701, "ArenaObserver");
    TestPlayer* rogue = AddPlayer(702, "ArenaRogue");
    observer->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
    rogue->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    observer->SetPhaseMask(1, false);
    rogue->SetPhaseMask(1, false);
    observer->setDeathState(DeathState::Alive);
    rogue->setDeathState(DeathState::Alive);
    observer->Relocate(10.0f, 10.0f, 0.0f, 0.0f);
    rogue->Relocate(35.0f, 10.0f, 0.0f, 3.14f);
    arena.AddPlayer(observer, TEAM_ALLIANCE);
    arena.AddPlayer(rogue, TEAM_HORDE);

    ASSERT_TRUE(observer->InArena());

    auto buffInfo = SpellInfoBuilder()
        .WithId(907301)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .BuildUnique();
    ASSERT_NE(rogue->AddAura(buffInfo.get(), MAX_EFFECT_MASK, rogue), nullptr);

    // Opponent starts visible to observer.
    observer->UpdateVisibilityOf(rogue);
    ASSERT_TRUE(observer->HaveAtClient(rogue));

    // Opponent enters stealth: single-target UpdateVisibilityOf runs from VisibleChangesNotifier.
    rogue->m_stealth.AddFlag(STEALTH_GENERAL);
    rogue->m_stealth.AddValue(STEALTH_GENERAL, 1000);
    ASSERT_FALSE(observer->CanSeeOrDetect(rogue, false, true));

    VisibilityPacketCapture::Reset();
    observer->UpdateVisibilityOf(rogue);

    EXPECT_FALSE(observer->HaveAtClient(rogue));
    ASSERT_EQ(VisibilityPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(VisibilityPacketCapture::Packets[0].Opcode, SMSG_UPDATE_OBJECT);

    DecodedUpdateHeader const oorHdr = DecodeUpdatePacketHeader(VisibilityPacketCapture::Packets[0].Packet);
    EXPECT_EQ(oorHdr.BlockCount, 1u);
    EXPECT_EQ(oorHdr.FirstBlockType, UPDATETYPE_OUT_OF_RANGE_OBJECTS);
    ASSERT_EQ(oorHdr.OutOfRangeGuids.size(), 1u);
    EXPECT_EQ(oorHdr.OutOfRangeGuids[0], rogue->GetGUID());

    // Opponent breaks stealth: recreated immediately with active auras.
    rogue->m_stealth.DelFlag(STEALTH_GENERAL);
    rogue->m_stealth.AddValue(STEALTH_GENERAL, -1000);
    ASSERT_TRUE(observer->CanSeeOrDetect(rogue, false, true));

    VisibilityPacketCapture::Reset();
    observer->UpdateVisibilityOf(rogue);

    EXPECT_TRUE(observer->HaveAtClient(rogue));
    ASSERT_EQ(VisibilityPacketCapture::Packets.size(), 2u);
    EXPECT_EQ(VisibilityPacketCapture::Packets[0].Opcode, SMSG_UPDATE_OBJECT);
    DecodedUpdateHeader const createHdr = DecodeUpdatePacketHeader(VisibilityPacketCapture::Packets[0].Packet);
    EXPECT_EQ(createHdr.BlockCount, 1u);
    EXPECT_TRUE(createHdr.FirstBlockType == UPDATETYPE_CREATE_OBJECT ||
                createHdr.FirstBlockType == UPDATETYPE_CREATE_OBJECT2);
    EXPECT_EQ(VisibilityPacketCapture::Packets[1].Opcode, SMSG_AURA_UPDATE_ALL);

    // Real leave/despawn in the arena still sends SMSG_ARENA_UNIT_DESTROYED and SMSG_DESTROY_OBJECT.
    VisibilityPacketCapture::Reset();
    rogue->DestroyForVisiblePlayers();

    EXPECT_FALSE(observer->HaveAtClient(rogue));
    bool sawArenaDestroyed = false;
    bool sawDestroyObject = false;
    for (CapturedPacket const& cap : VisibilityPacketCapture::Packets)
    {
        if (cap.Opcode == SMSG_ARENA_UNIT_DESTROYED)
        {
            WorldPacket copy(cap.Packet);
            copy.rpos(0);
            ObjectGuid guid;
            copy >> guid;
            if (guid == rogue->GetGUID())
                sawArenaDestroyed = true;
        }
        else if (cap.Opcode == SMSG_DESTROY_OBJECT)
            sawDestroyObject = true;
    }

    EXPECT_TRUE(sawArenaDestroyed);
    EXPECT_TRUE(sawDestroyObject);

    rogue->RemoveAllAuras();
}

TEST_F(ObjectVisibilityContainerTest, ArenaBatchedOpponentStealthSendsOutOfRangeNotArenaDestroyed)
{
    ArenaVisibilityScope arena(GetTestMap(), 907302);

    TestPlayer* observer = AddPlayer(703, "ArenaObserver");
    TestPlayer* rogue = AddPlayer(704, "ArenaRogue");
    observer->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
    rogue->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    observer->SetPhaseMask(1, false);
    rogue->SetPhaseMask(1, false);
    observer->setDeathState(DeathState::Alive);
    rogue->setDeathState(DeathState::Alive);
    observer->Relocate(10.0f, 10.0f, 0.0f, 0.0f);
    rogue->Relocate(35.0f, 10.0f, 0.0f, 3.14f);
    arena.AddPlayer(observer, TEAM_ALLIANCE);
    arena.AddPlayer(rogue, TEAM_HORDE);

    observer->UpdateVisibilityOf(rogue);
    ASSERT_TRUE(observer->HaveAtClient(rogue));

    rogue->m_stealth.AddFlag(STEALTH_GENERAL);
    rogue->m_stealth.AddValue(STEALTH_GENERAL, 1000);
    ASSERT_FALSE(observer->CanSeeOrDetect(rogue, false, true));

    VisibilityPacketCapture::Reset();
    Acore::VisibilityUpdateBatch batch;
    observer->UpdateVisibilityOf(rogue, batch, false);
    batch.FlushAll();

    EXPECT_FALSE(observer->HaveAtClient(rogue));
    ASSERT_EQ(VisibilityPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(VisibilityPacketCapture::Packets[0].Opcode, SMSG_UPDATE_OBJECT);

    DecodedUpdateHeader const oorHdr = DecodeUpdatePacketHeader(VisibilityPacketCapture::Packets[0].Packet);
    EXPECT_EQ(oorHdr.BlockCount, 1u);
    EXPECT_EQ(oorHdr.FirstBlockType, UPDATETYPE_OUT_OF_RANGE_OBJECTS);
    ASSERT_EQ(oorHdr.OutOfRangeGuids.size(), 1u);
    EXPECT_EQ(oorHdr.OutOfRangeGuids[0], rogue->GetGUID());
}

TEST_F(ObjectVisibilityContainerTest, ArenaProwlingPetSendsOutOfRangeNotArenaDestroyed)
{
    ArenaVisibilityScope arena(GetTestMap(), 907303);

    TestPlayer* observer = AddPlayer(705, "ArenaObserver");
    TestCreature* pet = AddCreature(706);
    observer->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
    observer->SetPhaseMask(1, false);
    observer->setDeathState(DeathState::Alive);
    observer->Relocate(10.0f, 10.0f, 0.0f, 0.0f);
    pet->Relocate(35.0f, 10.0f, 0.0f, 3.14f);
    arena.AddPlayer(observer, TEAM_ALLIANCE);

    // Single-target path (pet casts Prowl).
    observer->UpdateVisibilityOf(pet);
    ASSERT_TRUE(observer->HaveAtClient(pet));

    pet->m_stealth.AddFlag(STEALTH_GENERAL);
    pet->m_stealth.AddValue(STEALTH_GENERAL, 1000);
    ASSERT_FALSE(observer->CanSeeOrDetect(pet, false, true));

    VisibilityPacketCapture::Reset();
    observer->UpdateVisibilityOf(pet);

    EXPECT_FALSE(observer->HaveAtClient(pet));
    ASSERT_EQ(VisibilityPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(VisibilityPacketCapture::Packets[0].Opcode, SMSG_UPDATE_OBJECT);

    DecodedUpdateHeader const singleHdr = DecodeUpdatePacketHeader(VisibilityPacketCapture::Packets[0].Packet);
    EXPECT_EQ(singleHdr.BlockCount, 1u);
    EXPECT_EQ(singleHdr.FirstBlockType, UPDATETYPE_OUT_OF_RANGE_OBJECTS);
    ASSERT_EQ(singleHdr.OutOfRangeGuids.size(), 1u);
    EXPECT_EQ(singleHdr.OutOfRangeGuids[0], pet->GetGUID());

    // Batched relocation path (prowling pet moves out of detection range).
    pet->m_stealth.DelFlag(STEALTH_GENERAL);
    pet->m_stealth.AddValue(STEALTH_GENERAL, -1000);
    observer->UpdateVisibilityOf(pet);
    ASSERT_TRUE(observer->HaveAtClient(pet));

    pet->m_stealth.AddFlag(STEALTH_GENERAL);
    pet->m_stealth.AddValue(STEALTH_GENERAL, 1000);

    VisibilityPacketCapture::Reset();
    Acore::VisibilityUpdateBatch batch;
    observer->UpdateVisibilityOf(pet, batch, false);
    batch.FlushAll();

    EXPECT_FALSE(observer->HaveAtClient(pet));
    ASSERT_EQ(VisibilityPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(VisibilityPacketCapture::Packets[0].Opcode, SMSG_UPDATE_OBJECT);

    DecodedUpdateHeader const batchHdr = DecodeUpdatePacketHeader(VisibilityPacketCapture::Packets[0].Packet);
    EXPECT_EQ(batchHdr.BlockCount, 1u);
    EXPECT_EQ(batchHdr.FirstBlockType, UPDATETYPE_OUT_OF_RANGE_OBJECTS);
    ASSERT_EQ(batchHdr.OutOfRangeGuids.size(), 1u);
    EXPECT_EQ(batchHdr.OutOfRangeGuids[0], pet->GetGUID());
}
