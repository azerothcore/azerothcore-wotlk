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

#include "gtest/gtest.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellInfoTestHelper.h"
#include "WorldPacket.h"
#include <memory>
#include <optional>

namespace
{
constexpr uint32 TEST_DISPLAY_ID  = 99102;
constexpr uint32 ABSORB_SPELL_ID  = 17;
constexpr uint32 MORTAL_STRIKE_ID = 12294;
constexpr uint32 MAX_TEST_RAGE    = 100000;

struct Swing
{
    uint32 HitInfo = 0;
    uint32 Damage = 0;
    uint32 Absorb = 0;
    uint8 TargetState = 0;
    std::optional<uint32> RageGained;
    bool ReadToEnd = false;
};

class SwingCapture : public ServerScript
{
public:
    SwingCapture() : ServerScript("MeleeRageGainSwingCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_ATTACKERSTATEUPDATE)
            return;

        // The fields in the order the client reads them
        WorldPacket data(packet);
        Swing swing;
        ObjectGuid guid;
        data >> swing.HitInfo;
        data >> guid.ReadAsPacked();
        data >> guid.ReadAsPacked();
        data >> swing.Damage;
        data.read_skip<uint32>(); // overkill
        uint8 const count = data.read<uint8>();
        for (uint8 i = 0; i < count; ++i)
        {
            data.read_skip<uint32>();
            data.read_skip<float>();
            data.read_skip<uint32>();
        }

        if (swing.HitInfo & (HITINFO_FULL_ABSORB | HITINFO_PARTIAL_ABSORB))
            for (uint8 i = 0; i < count; ++i)
                swing.Absorb += data.read<uint32>();

        data >> swing.TargetState;
        data.read_skip<uint32>();
        data.read_skip<uint32>();
        if (swing.HitInfo & HITINFO_BLOCK)
            data.read_skip<uint32>();

        if (swing.HitInfo & HITINFO_RAGE_GAIN)
            swing.RageGained = data.read<uint32>();

        swing.ReadToEnd = data.rpos() == data.size();
        Last = swing;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SwingCapture();
    }

    inline static SwingCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::optional<Swing> Last;
};

class MeleeRageGainTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        SwingCapture::EnsureRegistered();

        // The melee line-of-sight check reads the collision height from the native display
        if (!sCreatureModelDataStore.LookupEntry(TEST_DISPLAY_ID))
        {
            auto* model = new CreatureModelDataEntry{};
            model->Id = TEST_DISPLAY_ID;
            model->Scale = 1.0f;
            model->CollisionWidth = 1.0f;
            model->CollisionHeight = 2.0f;
            sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, model);
        }

        if (!sCreatureDisplayInfoStore.LookupEntry(TEST_DISPLAY_ID))
        {
            auto* display = new CreatureDisplayInfoEntry{};
            display->Displayid = TEST_DISPLAY_ID;
            display->ModelId = TEST_DISPLAY_ID;
            display->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, display);
        }

        AbsorbInfo = SpellInfoBuilder()
            .WithId(ABSORB_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_HOLY)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_SCHOOL_ABSORB)
            .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_ALL)
            .WithEffectBasePoints(EFFECT_0, 1000000)
            .BuildUnique();

        MortalStrikeInfo = SpellInfoBuilder()
            .WithId(MORTAL_STRIKE_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
            .WithDmgClass(SPELL_DAMAGE_CLASS_MELEE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE)
            .BuildUnique();

        Warrior = CreateTestPlayer(9601, "Ragewar");
        Warrior->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Warrior->SetLevel(80);
        Warrior->SetNativeDisplayId(TEST_DISPLAY_ID);
        Warrior->SetMaxHealth(5000);
        Warrior->SetHealth(5000);
        Warrior->setPowerType(POWER_RAGE);
        Warrior->SetMaxPower(POWER_RAGE, MAX_TEST_RAGE);
        Warrior->SetPower(POWER_RAGE, 0);
        Warrior->SetAttackTime(BASE_ATTACK, 3400);
        Warrior->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 1000.0f);
        Warrior->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 2000.0f);
        Warrior->Relocate(0.0f, 0.0f, 0.0f);

        Victim = CreateTestCreature(9602, 6, TEST_FACTION_HOSTILE_TO_ALL);
        Victim->SetNativeDisplayId(TEST_DISPLAY_ID);
        Victim->SetIsCombatDisallowed(false);
        Victim->SetMaxHealth(100000000);
        Victim->SetHealth(100000000);
        Victim->Relocate(1.0f, 0.0f, 0.0f);
        Victim->SetOrientation(static_cast<float>(M_PI)); // facing the warrior, so it can dodge and parry
        GetTestMap()->GetObjectsStore().Insert<Creature>(Victim->GetGUID(), Victim);

        SwingCapture::Session = Warrior->GetSession();
        SwingCapture::Last.reset();
    }

    void TearDown() override
    {
        SwingCapture::Session = nullptr;
        SwingCapture::Last.reset();
        Victim->RemoveAllAuras();
        Victim->GetObjectVisibilityContainer().CleanVisibilityReferences();
        GetTestMap()->GetObjectsStore().Remove<Creature>(Victim->GetGUID());
        IntegrationTestFixture::TearDown();
    }

    // Swings once with an empty rage bar and returns the rage really gained
    uint32 SwingOnce()
    {
        SwingCapture::Last.reset();
        Warrior->SetPower(POWER_RAGE, 0);
        Victim->SetHealth(Victim->GetMaxHealth());
        Warrior->AttackerStateUpdate(Victim);
        return Warrior->GetPower(POWER_RAGE);
    }

    std::unique_ptr<SpellInfo> AbsorbInfo;
    std::unique_ptr<SpellInfo> MortalStrikeInfo;
    TestPlayer* Warrior = nullptr;
    TestCreature* Victim = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(MeleeRageGainTest, SwingAnnouncesTheRageItGives)
{
    bool hit = false;
    bool avoided = false;
    for (uint32 i = 0; i < 5000 && !(hit && avoided); ++i)
    {
        uint32 const gained = SwingOnce();
        ASSERT_TRUE(SwingCapture::Last);
        Swing const& swing = *SwingCapture::Last;
        ASSERT_TRUE(swing.ReadToEnd);

        // A miss gives no rage and carries no value
        ASSERT_EQ(swing.RageGained.value_or(0), gained);
        ASSERT_EQ(swing.RageGained.has_value(), !(swing.HitInfo & HITINFO_MISS));

        hit |= swing.Damage > 0;
        avoided |= swing.TargetState == VICTIMSTATE_DODGE || swing.TargetState == VICTIMSTATE_PARRY;
    }

    EXPECT_TRUE(hit);
    EXPECT_TRUE(avoided);
}

TEST_F(MeleeRageGainTest, FullyAbsorbedSwingGivesRageOnce)
{
    ASSERT_NE(Victim->AddAura(AbsorbInfo.get(), 1, Victim), nullptr);

    bool absorbed = false;
    for (uint32 i = 0; i < 5000 && !absorbed; ++i)
    {
        uint32 const gained = SwingOnce();
        ASSERT_TRUE(SwingCapture::Last);
        Swing const& swing = *SwingCapture::Last;
        if (!(swing.HitInfo & HITINFO_FULL_ABSORB))
            continue;

        absorbed = true;
        EXPECT_EQ(swing.Damage, 0u);

        // Same formula as a hit that lands: half of the damage part (7.5 / 453.32 per point) and half of the speed
        // part (3.4 * 3.5), which a critical hit doubles
        float const speedPart = 11.9f * (swing.HitInfo & HITINFO_CRITICALHIT ? 2.0f : 1.0f);
        float const expected = (swing.Absorb * 7.5f / 453.32f + speedPart) / 2.0f * 10.0f;
        EXPECT_NEAR(gained, expected, 1.0f);
    }

    EXPECT_TRUE(absorbed);
}

TEST_F(MeleeRageGainTest, FullyAbsorbedAbilityGivesAttackerNoRage)
{
    CleanDamage const cleanDamage(0, 1500, BASE_ATTACK, MELEE_HIT_NORMAL);
    Unit::DealDamage(Warrior, Victim, 0, &cleanDamage, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL,
        MortalStrikeInfo.get());

    EXPECT_EQ(Warrior->GetPower(POWER_RAGE), 0u);
}
