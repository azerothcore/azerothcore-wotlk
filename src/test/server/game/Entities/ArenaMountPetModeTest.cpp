/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "CharmInfo.h"
#include "DBCStores.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Pet.h"
#include "PetAI.h"
#include "PetPackets.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellInfoTestHelper.h"
#include "WorldPacket.h"
#include "WorldSession.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include <memory>
#include <vector>

/**
 * @file ArenaMountPetModeTest.cpp
 * @brief The pet of a player who mounts in an arena
 *
 * A pet stays out while its owner is mounted in an arena. The client disables the pet bar for the
 * disable-actions flag of the pet mode, the pet itself is not stunned.
 */

namespace
{
constexpr uint32 TEST_ARENA_INSTANCE_ID = 907201;
constexpr uint32 TEST_DISPLAY_ID = 907202;
constexpr uint32 TEST_MOUNT_DISPLAY_ID = 14554;
constexpr uint32 TEST_SPELL_ID = 907203;
constexpr uint32 TEST_VICTIM_ENTRY = 907204;

struct PetModeWord
{
    uint64 Guid = 0;
    uint8 ReactState = 0;
    uint8 CommandState = 0;
    uint16 Flags = 0;
};

class PetModeCapture : public ServerScript
{
public:
    PetModeCapture() : ServerScript("ArenaMountPetModeCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (!Capturing || (packet.GetOpcode() != SMSG_PET_MODE && packet.GetOpcode() != SMSG_PET_SPELLS))
            return;

        WorldPacket copy(packet);
        PetModeWord mode;
        copy >> mode.Guid;
        if (packet.GetOpcode() == SMSG_PET_SPELLS)
        {
            copy.read_skip<uint16>();                       // family
            copy.read_skip<uint32>();                       // duration
        }
        copy >> mode.ReactState >> mode.CommandState >> mode.Flags;
        (packet.GetOpcode() == SMSG_PET_MODE ? Modes : Bars).push_back(mode);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new PetModeCapture();
    }

    static void Clear()
    {
        Modes.clear();
        Bars.clear();
    }

    inline static PetModeCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<PetModeWord> Modes;
    inline static std::vector<PetModeWord> Bars;
};

class TestArenaPet : public Pet
{
public:
    explicit TestArenaPet(Player* owner) : Pet(owner, SUMMON_PET) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        GetCharmInfo()->SetPetNumber(guidLow, false);
    }
};

class ArenaMountPetModeTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        PetModeCapture::EnsureRegistered();
        // AddBattleground and ~Battleground fire BG hooks, the registry must be sized first
        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        EnsureDisplayInfo();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        Owner = CreateTestPlayer(90721, "MountedOwner");
        Owner->SetNativeDisplayId(TEST_DISPLAY_ID);
        Owner->SetDisplayId(TEST_DISPLAY_ID);

        _petTemplate = std::make_unique<CreatureTemplate>();
        ArenaPet = new TestArenaPet(Owner);
        ArenaPet->ForceInitValues(90722, _petTemplate.get());
        ArenaPet->SetMap(Owner->GetMap());
        Owner->GetMap()->GetObjectsStore().Insert<Creature>(ArenaPet->GetGUID(), ArenaPet);
        ArenaPet->AddToWorld();
        ArenaPet->SetNativeDisplayId(TEST_DISPLAY_ID);
        ArenaPet->SetReactState(REACT_DEFENSIVE);
        ArenaPet->GetCharmInfo()->SetCommandState(COMMAND_FOLLOW);
        Owner->SetPetGUID(ArenaPet->GetGUID());

        _arena = std::make_unique<Battleground>();
        _arena->SetBgTypeID(BATTLEGROUND_AA);
        _arena->SetInstanceID(TEST_ARENA_INSTANCE_ID);
        _arena->SetArenaorBGType(true);
        _arena->SetBgMap(reinterpret_cast<BattlegroundMap*>(GetTestMap()));
        sBattlegroundMgr->AddBattleground(_arena.get());
        Owner->SetBattlegroundId(TEST_ARENA_INSTANCE_ID, BATTLEGROUND_AA, 0, false, false, TEAM_ALLIANCE);

        PetModeCapture::Clear();
        PetModeCapture::Capturing = true;
    }

    void TearDown() override
    {
        PetModeCapture::Capturing = false;
        PetModeCapture::Clear();

        ArenaPet->AttackStop();
        ArenaPet->GetCombatManager().EndAllCombat();
        ObjectAccessor::RemoveObject<Player>(Owner);
        Owner->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, PLAYER_MAX_BATTLEGROUND_QUEUES, false, false, TEAM_NEUTRAL);
        _arena->SetBgMap(nullptr);
        _arena.reset();

        Owner->SetPetGUID(ObjectGuid::Empty);
        Owner->GetMap()->GetObjectsStore().Remove<Creature>(ArenaPet->GetGUID());
        ArenaPet->RemoveFromWorld();
        delete ArenaPet;
        ArenaPet = nullptr;

        IntegrationTestFixture::TearDown();
    }

    static void EnsureDisplayInfo()
    {
        if (sCreatureDisplayInfoStore.LookupEntry(TEST_DISPLAY_ID))
            return;

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_DISPLAY_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, modelData);

        for (uint32 displayId : { TEST_DISPLAY_ID, TEST_MOUNT_DISPLAY_ID })
        {
            auto* displayInfo = new CreatureDisplayInfoEntry{};
            displayInfo->Displayid = displayId;
            displayInfo->ModelId = TEST_DISPLAY_ID;
            displayInfo->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(displayId, displayInfo);
        }
    }

    void ExpectMode(PetModeWord const& mode, uint16 flags) const
    {
        EXPECT_EQ(mode.Guid, ArenaPet->GetGUID().GetRawValue());
        EXPECT_EQ(mode.ReactState, uint8(REACT_DEFENSIVE));
        EXPECT_EQ(mode.CommandState, uint8(COMMAND_FOLLOW));
        EXPECT_EQ(mode.Flags, flags);
    }

    TestPlayer* Owner = nullptr;
    TestArenaPet* ArenaPet = nullptr;

private:
    std::unique_ptr<CreatureTemplate> _petTemplate;
    std::unique_ptr<Battleground> _arena;
};
}

// cppcheck-suppress syntaxError
TEST(PetPacketsTest, PetModeWritesGuidStatesAndFlags)
{
    ObjectGuid const guid = ObjectGuid::Create<HighGuid::Pet>(417, 42);
    WorldPackets::Pet::PetMode packet;
    packet.PetGUID = guid;
    packet.ReactState = REACT_AGGRESSIVE;
    packet.CommandState = COMMAND_FOLLOW;
    packet.Flags = PET_MODE_FLAG_DISABLE_ACTIONS;

    WorldPacket data(*packet.Write());
    EXPECT_EQ(data.GetOpcode(), SMSG_PET_MODE);
    ASSERT_EQ(data.size(), 12u);

    uint64 rawGuid = 0;
    uint32 mode = 0;
    data >> rawGuid >> mode;
    EXPECT_EQ(rawGuid, guid.GetRawValue());
    EXPECT_EQ(mode, 0x08000102u);
}

// cppcheck-suppress syntaxError
TEST_F(ArenaMountPetModeTest, MountingDisablesActionsWithoutStun)
{
    Owner->Mount(TEST_MOUNT_DISPLAY_ID);

    EXPECT_FALSE(ArenaPet->HasUnitFlag(UNIT_FLAG_STUNNED));
    ASSERT_EQ(PetModeCapture::Modes.size(), 1u);
    ExpectMode(PetModeCapture::Modes[0], 0x0800);
}

// cppcheck-suppress syntaxError
TEST_F(ArenaMountPetModeTest, DismountingEnablesActions)
{
    Owner->Mount(TEST_MOUNT_DISPLAY_ID);
    PetModeCapture::Clear();

    Owner->Dismount();

    ASSERT_EQ(PetModeCapture::Modes.size(), 1u);
    ExpectMode(PetModeCapture::Modes[0], 0);
}

// The bar can be sent again while the owner is mounted, for example after a loading screen
// cppcheck-suppress syntaxError
TEST_F(ArenaMountPetModeTest, PetBarSentWhileMountedStaysDisabled)
{
    Owner->Mount(TEST_MOUNT_DISPLAY_ID);
    PetModeCapture::Clear();

    Owner->PetSpellInitialize();

    ASSERT_EQ(PetModeCapture::Bars.size(), 1u);
    ExpectMode(PetModeCapture::Bars[0], 0x0800);
}

// A spell queued before the owner mounted goes to CheckCast directly
// cppcheck-suppress syntaxError
TEST_F(ArenaMountPetModeTest, PetDoesNotCastWhileOwnerIsMounted)
{
    Owner->Mount(TEST_MOUNT_DISPLAY_ID);

    auto spellInfo = SpellInfoBuilder().WithId(TEST_SPELL_ID).BuildUnique();
    auto spell = std::make_unique<Spell>(ArenaPet, spellInfo.get(), TRIGGERED_NONE);
    EXPECT_EQ(spell->CheckCast(true), SPELL_FAILED_NOT_MOUNTED);
}

// An order out of range must not send the pet to the target
// cppcheck-suppress syntaxError
TEST_F(ArenaMountPetModeTest, OrderOutOfRangeIsRefusedWhileOwnerIsMounted)
{
    Owner->SetMaxHealth(1000);
    Owner->SetHealth(1000);
    ArenaPet->Relocate(Owner->GetPositionX() + 50.0f, Owner->GetPositionY(), Owner->GetPositionZ());
    Owner->Mount(TEST_MOUNT_DISPLAY_ID);

    SpellRangeEntry range{};
    range.RangeMax[0] = range.RangeMax[1] = 10.0f;
    auto spellInfo = SpellInfoBuilder().WithId(TEST_SPELL_ID).BuildUnique();
    spellInfo->RangeEntry = &range;
    auto spell = std::make_unique<Spell>(ArenaPet, spellInfo.get(), TRIGGERED_NONE);
    spell->m_targets.SetUnitTarget(Owner);
    EXPECT_EQ(spell->CheckPetCast(Owner), SPELL_FAILED_NOT_MOUNTED);
}

// cppcheck-suppress syntaxError
TEST_F(ArenaMountPetModeTest, RefusedOrderKeepsTheCurrentAttack)
{
    Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
    TestCreature* victim = CreateTestCreature(90723, TEST_VICTIM_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
    ArenaPet->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
    ArenaPet->SetMaxHealth(1000);
    ArenaPet->SetHealth(1000);
    ArenaPet->SetOwnerGUID(Owner->GetGUID());
    ObjectAccessor::AddObject<Player>(Owner);
    ASSERT_EQ(static_cast<Unit*>(ArenaPet)->GetOwner(), Owner);
    ArenaPet->GetMotionMaster()->Initialize();
    ArenaPet->AIM_Initialize(new PetAI(ArenaPet));
    ASSERT_TRUE(ArenaPet->Attack(victim, true));
    ASSERT_TRUE(Owner->IsValidAttackTarget(victim));
    Owner->Mount(TEST_MOUNT_DISPLAY_ID);

    auto spellInfo = SpellInfoBuilder().WithId(TEST_SPELL_ID).BuildUnique();
    ArenaPet->PetSpellFail(spellInfo.get(), victim, SPELL_FAILED_NOT_MOUNTED);

    EXPECT_EQ(ArenaPet->GetVictim(), victim);
}
