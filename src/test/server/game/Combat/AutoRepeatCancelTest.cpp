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

#include "MovementGenerator.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellInfoTestHelper.h"
#include "WorldPacket.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include <memory>
#include <vector>

/**
 * @file AutoRepeatCancelTest.cpp
 * @brief Start and end of auto repeat spells
 *
 * SMSG_CANCEL_AUTO_REPEAT holds the packed guid of a unit whose auto repeat spell ended. The client expects it for
 * creatures too, and for every unit that dies.
 */

namespace
{
constexpr uint32 AUTO_REPEAT_SPELL_ID = 907501;
constexpr uint32 GENERIC_SPELL_ID = 907502;
constexpr uint32 SHOOTER_ENTRY = 907503;

class AutoRepeatCancelCapture : public ServerScript
{
public:
    AutoRepeatCancelCapture() : ServerScript("AutoRepeatCancelCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_CANCEL_AUTO_REPEAT)
            return;

        WorldPacket data(packet);
        ObjectGuid guid;
        data >> guid.ReadAsPacked();
        Sent.push_back(guid);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new AutoRepeatCancelCapture();
    }

    inline static AutoRepeatCancelCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<ObjectGuid> Sent;
};

class AutoRepeatCancelTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        AutoRepeatCancelCapture::EnsureRegistered();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        Observer = CreateTestPlayer(90751, "Observer");
        Observer->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Observer->SetPhaseMask(1, false);
        Observer->SetMaxHealth(10000);
        Observer->SetHealth(10000);

        Shooter = CreateTestCreature(90752, SHOOTER_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
        Shooter->AddUnitMovementFlag(MOVEMENTFLAG_ROOT);    // no floor height lookup without map data
        Observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Shooter);

        _range.RangeMax[0] = _range.RangeMax[1] = 40.0f;
        AutoRepeatInfo = SpellInfoBuilder()
            .WithId(AUTO_REPEAT_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
            .WithDmgClass(SPELL_DAMAGE_CLASS_RANGED)
            .WithEffect(EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY)
            .BuildUnique();
        AutoRepeatInfo->AttributesEx2 |= SPELL_ATTR2_AUTO_REPEAT | SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        AutoRepeatInfo->RangeEntry = &_range;
        AutoRepeatInfo->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;

        AutoRepeatCancelCapture::Session = Observer->GetSession();
        AutoRepeatCancelCapture::Sent.clear();
    }

    void TearDown() override
    {
        AutoRepeatCancelCapture::Session = nullptr;
        for (Unit* unit : { static_cast<Unit*>(Observer), static_cast<Unit*>(Shooter) })
        {
            unit->InterruptNonMeleeSpells(true);
            unit->GetCombatManager().EndAllCombat();
        }

        _spells.clear();

        Shooter->GetObjectVisibilityContainer().CleanVisibilityReferences();
        IntegrationTestFixture::TearDown();
    }

    void SetCurrentSpell(Unit* unit, SpellInfo const* info)
    {
        _spells.push_back(std::make_unique<Spell>(unit, info, TRIGGERED_NONE));
        unit->SetCurrentCastedSpell(_spells.back().get());
    }

    TestPlayer* Observer = nullptr;
    TestCreature* Shooter = nullptr;
    std::unique_ptr<SpellInfo> AutoRepeatInfo;
    std::unique_ptr<SpellInfo> GenericInfo;                 // outlives the spells that TearDown interrupts

private:
    std::vector<std::unique_ptr<Spell>> _spells;
    SpellRangeEntry _range{};
};
}

// cppcheck-suppress syntaxError
TEST_F(AutoRepeatCancelTest, InterruptedCreatureTellsTheClient)
{
    SetCurrentSpell(Shooter, AutoRepeatInfo.get());
    ASSERT_NE(Shooter->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);

    Shooter->InterruptSpell(CURRENT_AUTOREPEAT_SPELL);

    ASSERT_EQ(Shooter->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);
    EXPECT_EQ(AutoRepeatCancelCapture::Sent, std::vector<ObjectGuid>{ Shooter->GetGUID() });
}

// cppcheck-suppress syntaxError
TEST_F(AutoRepeatCancelTest, DyingUnitTellsTheClient)
{
    Shooter->Unit::setDeathState(DeathState::JustDied);
    Observer->Unit::setDeathState(DeathState::JustDied);

    std::vector<ObjectGuid> const expected = { Shooter->GetGUID(), Observer->GetGUID() };
    EXPECT_EQ(AutoRepeatCancelCapture::Sent, expected);
}

// cppcheck-suppress syntaxError
TEST_F(AutoRepeatCancelTest, DyingShooterTellsTheClientOnce)
{
    SetCurrentSpell(Shooter, AutoRepeatInfo.get());
    ASSERT_NE(Shooter->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);

    Shooter->Unit::setDeathState(DeathState::JustDied);

    EXPECT_EQ(AutoRepeatCancelCapture::Sent, std::vector<ObjectGuid>{ Shooter->GetGUID() });
}

// Shoot ends the cast that is still running
// cppcheck-suppress syntaxError
TEST_F(AutoRepeatCancelTest, AutoRepeatSpellInterruptsAGenericCast)
{
    GenericInfo = SpellInfoBuilder()
        .WithId(GENERIC_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
        .BuildUnique();
    SetCurrentSpell(Observer, GenericInfo.get());
    ASSERT_NE(Observer->GetCurrentSpell(CURRENT_GENERIC_SPELL), nullptr);

    SetCurrentSpell(Observer, AutoRepeatInfo.get());

    EXPECT_EQ(Observer->GetCurrentSpell(CURRENT_GENERIC_SPELL), nullptr);
    EXPECT_NE(Observer->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);
}
