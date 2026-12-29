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
#include "CellImpl.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "MapGrid.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 SPELL_SUPPRESSION_AURA_ID = 22247;
constexpr uint32 VISUAL_TEST_ID            = 6459;

class GoVisualPacketCapture : public ServerScript
{
public:
    GoVisualPacketCapture() : ServerScript("GoVisualPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session && (session == Session || session == UnseenSession) &&
            (packet.GetOpcode() == SMSG_SPELL_GO || packet.GetOpcode() == SMSG_NOTIFY_DEST_LOC_SPELL_CAST))
            Sent.emplace_back(session, packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GoVisualPacketCapture();
    }

    inline static GoVisualPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static WorldSession* UnseenSession = nullptr;
    inline static std::vector<std::pair<WorldSession*, WorldPacket>> Sent;
};

// Adds a target to a spell before its cast
struct VisualTestTargetAccess : Spell
{
    static void Add(Spell& spell, Unit* target)
    {
        (spell.*&VisualTestTargetAccess::AddUnitTarget)(target, 0x1, true, true);
    }
};

class GameObjectSpellVisualTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GoVisualPacketCapture::EnsureRegistered();
        GetTestMap()->SetVisibilityRange(DEFAULT_VISIBILITY_DISTANCE);

        Viewer = CreateTestPlayer(9901, "GoViewer");
        Viewer->Relocate(10.0f, 20.0f, 30.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Viewer);
        AddPlayerToTestGrid(Viewer);

        UnseenViewer = CreateTestPlayer(9903, "GoUnseenViewer");
        UnseenViewer->Relocate(14.0f, 24.0f, 30.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(UnseenViewer);
        AddPlayerToTestGrid(UnseenViewer);

        Go = std::make_unique<GameObject>();
        Go->_Create(9902, HighGuid::GameObject, PHASEMASK_NORMAL);
        Go->SetMap(GetTestMap());
        Go->Relocate(12.0f, 22.0f, 30.0f, 0.0f);
        Go->Object::AddToWorld();
        Viewer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Go.get());

        if (SpellVisualEntry const* existing = sSpellVisualStore.LookupEntry(VISUAL_TEST_ID))
            _prevVisual = *existing;

        Visual = new SpellVisualEntry{};
        sSpellVisualStore.SetEntry(VISUAL_TEST_ID, Visual);

        GoVisualPacketCapture::Session = Viewer->GetSession();
        GoVisualPacketCapture::UnseenSession = UnseenViewer->GetSession();
        GoVisualPacketCapture::Sent.clear();
    }

    void TearDown() override
    {
        sSpellVisualStore.SetEntry(VISUAL_TEST_ID, _prevVisual ? new SpellVisualEntry(*_prevVisual) : nullptr);
        Visual = nullptr;
        _prevVisual.reset();
        GoVisualPacketCapture::Session = nullptr;
        GoVisualPacketCapture::UnseenSession = nullptr;
        GoVisualPacketCapture::Sent.clear();

        Go->GetObjectVisibilityContainer().CleanVisibilityReferences();
        Go->Object::RemoveFromWorld();
        Go.reset();

        for (TestPlayer* player : { Viewer, UnseenViewer })
        {
            player->RemoveFromGrid();
            player->GetObjectVisibilityContainer().CleanVisibilityReferences();
            ObjectAccessor::RemoveObject<Player>(player);
            player->m_Events.KillAllEvents(true);
        }

        IntegrationTestFixture::TearDown();
    }

    void AddPlayerToTestGrid(Player* player)
    {
        Cell cell(player->GetPositionX(), player->GetPositionY());
        GetTestMap()->LoadGrid(player->GetPositionX(), player->GetPositionY());
        for (auto gItr = GetTestMap()->begin(); gItr != GetTestMap()->end(); ++gItr)
        {
            MapGridType* grid = gItr->GetSource();
            if (grid && grid->GetX() == cell.GridX() && grid->GetY() == cell.GridY())
            {
                grid->AddGridObject(cell.CellX(), cell.CellY(), player);
                return;
            }
        }
    }

    std::unique_ptr<SpellInfo> MakeSpell(float speed = 0.0f) const
    {
        auto info = SpellInfoBuilder()
            .WithId(SPELL_SUPPRESSION_AURA_ID)
            .BuildUnique();
        info->Speed = speed;
        info->SpellVisual[0] = VISUAL_TEST_ID;
        return info;
    }

    static std::vector<WorldPacket> CollectByOpcode(uint16 opcode, WorldSession* session = GoVisualPacketCapture::Session)
    {
        std::vector<WorldPacket> result;
        for (auto const& [pktSession, pkt] : GoVisualPacketCapture::Sent)
            if (pktSession == session && pkt.GetOpcode() == opcode)
                result.push_back(pkt);

        return result;
    }

    TestPlayer* Viewer = nullptr;
    TestPlayer* UnseenViewer = nullptr;
    std::unique_ptr<GameObject> Go;
    SpellVisualEntry* Visual = nullptr;

private:
    std::optional<SpellVisualEntry> _prevVisual;
};
}

// cppcheck-suppress syntaxError
TEST_F(GameObjectSpellVisualTest, InstantAreaKitOnlySendsNotifyDestLoc)
{
    Visual->InstantAreaKit = 9236;
    Visual->ImpactAreaKit = 0;

    auto info = MakeSpell();
    Spell spell(Go.get(), info.get(), TRIGGERED_NONE);
    spell.m_targets.SetDst(Position(15.0f, 25.0f, 31.0f));
    spell.SendSpellGo();

    ASSERT_EQ(CollectByOpcode(SMSG_SPELL_GO).size(), 1u);
    auto notifies = CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST);
    ASSERT_EQ(notifies.size(), 1u);

    WorldPacket read(notifies[0]);
    ASSERT_EQ(read.size(), 64u);
    EXPECT_EQ(read.read<ObjectGuid>(), ObjectGuid::Empty);
    EXPECT_EQ(read.read<ObjectGuid>(), ObjectGuid::Empty);
    EXPECT_EQ(read.read<uint32>(), SPELL_SUPPRESSION_AURA_ID);
    EXPECT_FLOAT_EQ(read.read<float>(), 12.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 22.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 30.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 15.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 25.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 31.0f);
}

TEST_F(GameObjectSpellVisualTest, InstantAreaKitWithoutDstFallsBackToCasterPosition)
{
    Visual->InstantAreaKit = 9236;
    Visual->ImpactAreaKit = 0;

    auto info = MakeSpell();
    Spell spell(Go.get(), info.get(), TRIGGERED_NONE);
    spell.SendSpellGo();

    auto notifies = CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST);
    ASSERT_EQ(notifies.size(), 1u);

    WorldPacket read(notifies[0]);
    read.rpos(20); // skip Caster(8) + DestTransport(8) + SpellID(4)
    EXPECT_FLOAT_EQ(read.read<float>(), 12.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 22.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 30.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 12.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 22.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 30.0f);
}

TEST_F(GameObjectSpellVisualTest, ImpactAreaKitWithDstIsAlreadyHandledBySpellGo)
{
    Visual->InstantAreaKit = 0;
    Visual->ImpactAreaKit = 10079;

    auto info = MakeSpell();
    Spell spell(Go.get(), info.get(), TRIGGERED_NONE);
    spell.m_targets.SetDst(Position(15.0f, 25.0f, 31.0f));
    spell.SendSpellGo();

    EXPECT_EQ(CollectByOpcode(SMSG_SPELL_GO).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST).empty());
}

TEST_F(GameObjectSpellVisualTest, ImpactAreaKitWithMissileStillSendsNotifyDestLoc)
{
    Visual->HasMissile = 1;
    Visual->MissileModel = 123;
    Visual->ImpactAreaKit = 10079;

    auto info = MakeSpell(20.0f);
    Spell spell(Go.get(), info.get(), TRIGGERED_NONE);
    spell.m_targets.SetDst(Position(18.0f, 28.0f, 32.0f));
    spell.m_targets.SetElevation(0.25f);
    spell.m_targets.SetSpeed(20.0f);
    spell.SendSpellGo();

    auto notifies = CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST);
    ASSERT_EQ(notifies.size(), 1u);

    WorldPacket read(notifies[0]);
    read.rpos(32); // skip Caster(8) + DestTransport(8) + SpellID(4) + Start(12)
    EXPECT_FLOAT_EQ(read.read<float>(), 18.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 28.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 32.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 0.25f);
    EXPECT_FLOAT_EQ(read.read<float>(), 20.0f);
}

TEST_F(GameObjectSpellVisualTest, NegativeSentinelMissileModelSkipsNotifyDestLoc)
{
    Visual->HasMissile = 1;
    Visual->MissileModel = -1;
    Visual->InstantAreaKit = 9236;

    auto info = MakeSpell(20.0f);
    Spell spell(Go.get(), info.get(), TRIGGERED_NONE);
    spell.m_targets.SetDst(Position(18.0f, 28.0f, 32.0f));
    spell.SendSpellGo();

    EXPECT_EQ(CollectByOpcode(SMSG_SPELL_GO).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST).empty());
}

TEST_F(GameObjectSpellVisualTest, ImplicitTargetMissileSendsToHitUnitPosition)
{
    Visual->HasMissile = 1;
    Visual->MissileModel = 123;

    auto info = MakeSpell(20.0f);
    Spell spell(Go.get(), info.get(), TRIGGERED_NONE);
    TargetInfo target{};
    target.targetGUID = Viewer->GetGUID();
    target.effectMask = 1;
    spell.GetUniqueTargetInfo()->push_back(target);
    spell.SendSpellGo();

    auto notifies = CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST);
    ASSERT_EQ(notifies.size(), 1u);

    WorldPacket read(notifies[0]);
    read.rpos(32); // skip Caster(8) + DestTransport(8) + SpellID(4) + Start(12)
    EXPECT_FLOAT_EQ(read.read<float>(), 10.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 20.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 30.0f);
}

TEST_F(GameObjectSpellVisualTest, ImplicitTargetMissileWithNoTargetsSkipsNotifyDestLoc)
{
    Visual->HasMissile = 1;
    Visual->MissileModel = 123;

    auto info = MakeSpell(20.0f);
    Spell spell(Go.get(), info.get(), TRIGGERED_NONE);
    spell.SendSpellGo();

    EXPECT_EQ(CollectByOpcode(SMSG_SPELL_GO).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST).empty());
}

TEST_F(GameObjectSpellVisualTest, NoAreaOrMissileVisualDoesNotSendNotifyDestLoc)
{
    auto info = MakeSpell();
    Spell spell(Go.get(), info.get(), TRIGGERED_NONE);
    spell.m_targets.SetDst(Position(15.0f, 25.0f, 31.0f));
    spell.SendSpellGo();

    EXPECT_EQ(CollectByOpcode(SMSG_SPELL_GO).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST).empty());
}

TEST_F(GameObjectSpellVisualTest, UnitCasterDoesNotSendNotifyDestLocToSeenPlayers)
{
    Visual->InstantAreaKit = 9236;
    Visual->ImpactAreaKit = 0;

    UnseenViewer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Viewer);

    auto info = MakeSpell();
    Spell spell(Viewer, info.get(), TRIGGERED_NONE);
    spell.m_targets.SetDst(Position(15.0f, 25.0f, 31.0f));
    spell.SendSpellGo();

    EXPECT_EQ(CollectByOpcode(SMSG_SPELL_GO, Viewer->GetSession()).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, Viewer->GetSession()).empty());
    EXPECT_EQ(CollectByOpcode(SMSG_SPELL_GO, UnseenViewer->GetSession()).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, UnseenViewer->GetSession()).empty());
}

TEST_F(GameObjectSpellVisualTest, StealthedGameObjectSendsNotifyDestLocToUnseenNearbyPlayer)
{
    // UnseenViewer is near the trap in the map grid, but not in Go's VisiblePlayersMap (like a stealthed Spirit Alarm).
    // Even for an ImpactAreaKit spell (where visible players use SMSG_SPELL_GO), unseen players must receive 0x48E.
    Visual->InstantAreaKit = 0;
    Visual->ImpactAreaKit = 10079;

    auto info = MakeSpell();
    Spell spell(Go.get(), info.get(), TRIGGERED_NONE);
    spell.m_targets.SetDst(Position(12.0f, 22.0f, 30.0f));
    spell.SendSpellGo();

    EXPECT_EQ(CollectByOpcode(SMSG_SPELL_GO, Viewer->GetSession()).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, Viewer->GetSession()).empty());

    EXPECT_TRUE(CollectByOpcode(SMSG_SPELL_GO, UnseenViewer->GetSession()).empty());
    ASSERT_EQ(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, UnseenViewer->GetSession()).size(), 1u);
}

TEST_F(GameObjectSpellVisualTest, UnseenPlayerInDifferentPhaseDoesNotReceiveNotifyDestLoc)
{
    Visual->InstantAreaKit = 9236;
    UnseenViewer->SetPhaseMask(2, false);

    auto info = MakeSpell();
    Spell spell(Go.get(), info.get(), TRIGGERED_NONE);
    spell.m_targets.SetDst(Position(12.0f, 22.0f, 30.0f));
    spell.SendSpellGo();

    EXPECT_EQ(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, Viewer->GetSession()).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, UnseenViewer->GetSession()).empty());
}

TEST_F(GameObjectSpellVisualTest, OutOfSightUnitDestLocCastSendsNotifyDestLocToUnseenOnly)
{
    Visual->InstantAreaKit = 9236;

    // Viewer is the caster; UnseenViewer is near the destination but does not see Viewer.
    auto info = MakeSpell();
    Spell spell(Viewer, info.get(), TRIGGERED_NONE);
    spell.m_targets.SetDst(Position(14.0f, 24.0f, 30.0f));
    spell.SendSpellGo();

    EXPECT_EQ(CollectByOpcode(SMSG_SPELL_GO, Viewer->GetSession()).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, Viewer->GetSession()).empty());

    EXPECT_TRUE(CollectByOpcode(SMSG_SPELL_GO, UnseenViewer->GetSession()).empty());
    ASSERT_EQ(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, UnseenViewer->GetSession()).size(), 1u);
}

// The caster's own client shows the visual at once too, only the hit waits for the spell batch
TEST_F(GameObjectSpellVisualTest, BatchedSpellSendsNotifyDestLocWithoutDelay)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SPELL_BATCHING_ENABLED)).WillByDefault(Return(true));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SPELL_BATCHING_WINDOW)).WillByDefault(Return(400));
    Visual->InstantAreaKit = 9236;

    auto info = MakeSpell();
    info->Effects[EFFECT_0].Effect = SPELL_EFFECT_SCHOOL_DAMAGE;
    info->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
    info->AttributesEx3 |= SPELL_ATTR3_ALWAYS_HIT;
    info->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
    Spell spell(Viewer, info.get(), TRIGGERED_NONE);
    spell.m_targets.SetDst(Position(14.0f, 24.0f, 30.0f));
    VisualTestTargetAccess::Add(spell, UnseenViewer);
    spell.PrepareBatchDelay();
    ASSERT_TRUE(spell.IsBatched());
    spell.SendSpellGo();
    Viewer->RemoveBatchedSpell(&spell);

    auto notifies = CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, UnseenViewer->GetSession());
    ASSERT_EQ(notifies.size(), 1u);
    EXPECT_EQ(notifies[0].read<uint32>(52), 0u);
}

TEST_F(GameObjectSpellVisualTest, UnseenPlayerOutsideVisibilityRangeDoesNotReceiveNotifyDestLoc)
{
    Visual->InstantAreaKit = 9236;
    UnseenViewer->RemoveFromGrid();
    UnseenViewer->Relocate(12.0f + DEFAULT_VISIBILITY_DISTANCE + 20.0f, 22.0f, 30.0f, 0.0f);
    AddPlayerToTestGrid(UnseenViewer);

    auto info = MakeSpell();
    Spell spell(Go.get(), info.get(), TRIGGERED_NONE);
    spell.m_targets.SetDst(Position(12.0f, 22.0f, 30.0f));
    spell.SendSpellGo();

    EXPECT_EQ(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, Viewer->GetSession()).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, UnseenViewer->GetSession()).empty());
}

TEST_F(GameObjectSpellVisualTest, CrossMapDestinationDoesNotSendNotifyDestLoc)
{
    Visual->InstantAreaKit = 9236;

    auto info = MakeSpell();
    Spell unitSpell(Viewer, info.get(), TRIGGERED_NONE);
    unitSpell.m_targets.SetDst(SpellDestination(14.0f, 24.0f, 30.0f, 0.0f, 571));
    unitSpell.SendSpellGo();

    EXPECT_EQ(CollectByOpcode(SMSG_SPELL_GO, Viewer->GetSession()).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, UnseenViewer->GetSession()).empty());

    GoVisualPacketCapture::Sent.clear();
    Spell goSpell(Go.get(), info.get(), TRIGGERED_NONE);
    goSpell.m_targets.SetDst(SpellDestination(14.0f, 24.0f, 30.0f, 0.0f, 571));
    goSpell.SendSpellGo();

    EXPECT_EQ(CollectByOpcode(SMSG_SPELL_GO, Viewer->GetSession()).size(), 1u);
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, Viewer->GetSession()).empty());
    EXPECT_TRUE(CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, UnseenViewer->GetSession()).empty());
}

TEST_F(GameObjectSpellVisualTest, SourceLocationUsedForNotifyStart)
{
    Visual->HasMissile = 1;
    Visual->MissileModel = 123;

    auto info = MakeSpell(20.0f);
    Spell spell(Viewer, info.get(), TRIGGERED_NONE);
    spell.m_targets.SetSrc(Position(1.0f, 2.0f, 3.0f));
    spell.m_targets.SetDst(Position(14.0f, 24.0f, 30.0f));
    spell.SendSpellGo();

    auto notifies = CollectByOpcode(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, UnseenViewer->GetSession());
    ASSERT_EQ(notifies.size(), 1u);

    WorldPacket read(notifies[0]);
    read.rpos(20); // skip Caster(8) + DestTransport(8) + SpellID(4)
    EXPECT_FLOAT_EQ(read.read<float>(), 1.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 2.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 3.0f);
}
