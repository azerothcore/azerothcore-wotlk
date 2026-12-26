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
#include "Unit.h"
#include "WorldPacket.h"
#include <memory>
#include <optional>

namespace
{
constexpr uint32 ABSORB_SPELL_ID = 48066;
constexpr uint32 ABSORB_FLAGS    = HITINFO_FULL_ABSORB | HITINFO_PARTIAL_ABSORB;
constexpr uint32 RESIST_FLAGS    = HITINFO_FULL_RESIST | HITINFO_PARTIAL_RESIST;

struct AttackRound
{
    uint32 HitInfo = 0;
    uint32 Damage = 0;
    uint32 Absorb = 0;
    uint32 Resist = 0;
    uint8 VictimState = 0;
};

class AttackRoundCapture : public ServerScript
{
public:
    AttackRoundCapture() : ServerScript("AttackerStatePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == SMSG_EMOTE)
            ++Emotes;

        if (packet.GetOpcode() != SMSG_ATTACKERSTATEUPDATE)
            return;

        // The fields in the order the client reads them
        WorldPacket data(packet);
        AttackRound round;
        ObjectGuid guid;
        data >> round.HitInfo;
        data >> guid.ReadAsPacked();
        data >> guid.ReadAsPacked();
        data >> round.Damage;
        data.read_skip<uint32>(); // overkill
        uint8 const count = data.read<uint8>();
        for (uint8 i = 0; i < count; ++i)
        {
            data.read_skip<uint32>();
            data.read_skip<float>();
            data.read_skip<uint32>();
        }

        if (round.HitInfo & ABSORB_FLAGS)
            for (uint8 i = 0; i < count; ++i)
                round.Absorb += data.read<uint32>();

        if (round.HitInfo & RESIST_FLAGS)
            for (uint8 i = 0; i < count; ++i)
                round.Resist += data.read<uint32>();

        data >> round.VictimState;
        Last = round;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new AttackRoundCapture();
    }

    inline static AttackRoundCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::optional<AttackRound> Last;
    inline static uint32 Emotes = 0;
};

class AttackerStatePacketTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        AttackRoundCapture::EnsureRegistered();

        AbsorbInfo = SpellInfoBuilder()
            .WithId(ABSORB_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_HOLY)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_SCHOOL_ABSORB)
            .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_ALL)
            .WithEffectBasePoints(EFFECT_0, 1000000)
            .BuildUnique();

        Defender = CreateTestPlayer(9701, "Defender");
        Defender->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Defender->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        Defender->SetLevel(80);
        Defender->SetMaxHealth(1000000);
        Defender->SetHealth(1000000);
        Defender->Relocate(0.0f, 0.0f, 0.0f);

        Monster = CreateTestCreature(9702, 6, TEST_FACTION_HOSTILE_TO_ALL);
        Monster->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 1000.0f);
        Monster->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 2000.0f);
        Monster->SetAttackTime(BASE_ATTACK, 2000);
        Monster->UpdateDamagePhysical(BASE_ATTACK);
        Monster->Relocate(1.0f, 0.0f, 0.0f);

        AttackRoundCapture::Session = Defender->GetSession();
        AttackRoundCapture::Last.reset();
        AttackRoundCapture::Emotes = 0;
    }

    void TearDown() override
    {
        AttackRoundCapture::Session = nullptr;
        AttackRoundCapture::Last.reset();
        Defender->RemoveAllAuras();
        IntegrationTestFixture::TearDown();
    }

    // A round the monster lands on the player, as AttackerStateUpdate builds it. A sitting victim is always crit.
    CalcDamageInfo LandedRound(bool sittingVictim = false)
    {
        CalcDamageInfo info;
        for (uint32 i = 0; i < 5000; ++i)
        {
            Monster->CalculateMeleeDamage(Defender, &info, BASE_ATTACK, sittingVictim);
            if (info.TargetState == VICTIMSTATE_HIT)
                return info;
        }

        ADD_FAILURE() << "The monster never hit";
        return info;
    }

    // What the player's client is told about the round
    AttackRound Send(CalcDamageInfo& info)
    {
        AttackRoundCapture::Last.reset();
        Defender->SendAttackStateUpdate(&info);
        EXPECT_TRUE(AttackRoundCapture::Last);
        return AttackRoundCapture::Last.value_or(AttackRound());
    }

    std::unique_ptr<SpellInfo> AbsorbInfo;
    TestPlayer* Defender = nullptr;
    TestCreature* Monster = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(AttackerStatePacketTest, EvadedSwingIsNotFlaggedAsMiss)
{
    Monster->AddUnitState(UNIT_STATE_EVADE);

    CalcDamageInfo info;
    Defender->CalculateMeleeDamage(Monster, &info);
    AttackRound const round = Send(info);

    EXPECT_EQ(round.VictimState, VICTIMSTATE_EVADES);
    EXPECT_FALSE(round.HitInfo & HITINFO_MISS);
}

TEST_F(AttackerStatePacketTest, FullyAbsorbedSwingDoesNotAffectVictim)
{
    ASSERT_NE(Defender->AddAura(AbsorbInfo.get(), 1, Defender), nullptr);

    CalcDamageInfo info = LandedRound();
    AttackRound const round = Send(info);

    EXPECT_EQ(round.Damage, 0u);
    EXPECT_GT(round.Absorb, 0u);
    EXPECT_EQ(round.HitInfo & ABSORB_FLAGS, HITINFO_FULL_ABSORB);
    EXPECT_FALSE(round.HitInfo & HITINFO_AFFECTS_VICTIM);
}

TEST_F(AttackerStatePacketTest, ResistedThenAbsorbedSwingIsFullAbsorb)
{
    ASSERT_NE(Defender->AddAura(AbsorbInfo.get(), 1, Defender), nullptr);
    Monster->SetMeleeDamageSchool(SPELL_SCHOOL_FROST);
    Defender->SetResistance(SPELL_SCHOOL_FROST, 400);

    CalcDamageInfo info = LandedRound();
    for (uint32 i = 0; i < 5000 && !(info.damages[0].resist && info.damages[0].absorb); ++i)
        info = LandedRound();

    ASSERT_GT(info.damages[0].resist, 0u);
    ASSERT_GT(info.damages[0].absorb, 0u);
    AttackRound const round = Send(info);

    EXPECT_EQ(round.Damage, 0u);
    EXPECT_EQ(round.Absorb, info.damages[0].absorb);
    EXPECT_EQ(round.Resist, info.damages[0].resist);
    EXPECT_EQ(round.HitInfo & ABSORB_FLAGS, HITINFO_FULL_ABSORB);
    EXPECT_EQ(round.HitInfo & RESIST_FLAGS, HITINFO_PARTIAL_RESIST);
}

// A weapon with a second damage school, against a shield or a resistance that only stops that school
TEST_F(AttackerStatePacketTest, SecondDamageSchoolKeepsItsAbsorbAndResist)
{
    CalcDamageInfo info = LandedRound();
    info.damages[1].damageSchoolMask = SPELL_SCHOOL_MASK_SHADOW;
    info.damages[1].absorb = 30;
    info.damages[1].resist = 20;
    AttackRound const round = Send(info);

    EXPECT_GT(round.Damage, 0u);
    EXPECT_EQ(round.Absorb, 30u);
    EXPECT_EQ(round.Resist, 20u);
    EXPECT_EQ(round.HitInfo & ABSORB_FLAGS, HITINFO_PARTIAL_ABSORB);
    EXPECT_EQ(round.HitInfo & RESIST_FLAGS, HITINFO_PARTIAL_RESIST);
}

TEST_F(AttackerStatePacketTest, GodModeSwingIsFullAbsorb)
{
    Defender->SetCommandStatusOn(CHEAT_GOD);

    CalcDamageInfo info = LandedRound();
    uint32 const damage = info.damages[0].damage;
    info.damages[0].absorb = 100;
    AttackRound const round = Send(info);

    EXPECT_EQ(round.Damage, 0u);
    EXPECT_EQ(round.Absorb, damage + 100);
    EXPECT_EQ(round.HitInfo & ABSORB_FLAGS, HITINFO_FULL_ABSORB);
}

TEST_F(AttackerStatePacketTest, CriticalHitSendsNoEmote)
{
    CalcDamageInfo info = LandedRound(true);
    ASSERT_TRUE(info.HitInfo & HITINFO_CRITICALHIT);
    Monster->DealMeleeDamage(&info, false);

    EXPECT_LT(Defender->GetHealth(), Defender->GetMaxHealth());
    EXPECT_EQ(AttackRoundCapture::Emotes, 0u);
}

TEST_F(AttackerStatePacketTest, PartialBlockSendsNoEmote)
{
    CalcDamageInfo info = LandedRound();
    info.HitInfo = HITINFO_AFFECTS_VICTIM | HITINFO_BLOCK;
    info.blocked_amount = 50;
    Monster->DealMeleeDamage(&info, false);

    EXPECT_LT(Defender->GetHealth(), Defender->GetMaxHealth());
    EXPECT_EQ(AttackRoundCapture::Emotes, 0u);
}
