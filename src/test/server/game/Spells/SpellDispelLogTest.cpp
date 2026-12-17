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
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <vector>

/*
 * SMSG_SPELLDISPELLOG: per removed aura the client reads uint32 spell id + uint8 "harmful", and logs the removal as
 * SPELL_DISPEL with aura type DEBUFF ("X's Y is cleansed by Z") when it is 1, BUFF ("is dispelled by") when 0.
 * These tests run Spell::EffectDispel on real auras and check the byte against the aura's positivity on the target.
 */

namespace
{
    constexpr uint32 DISPEL_SPELL_ID = 527;   // Dispel Magic
    constexpr uint32 DEBUFF_SPELL_ID = 589;   // Shadow Word: Pain
    constexpr uint32 BUFF_SPELL_ID   = 1243;  // Power Word: Fortitude

    struct DispelledAura
    {
        uint32 SpellId;
        uint8 Harmful;
    };

    struct DispelLog
    {
        ObjectGuid Victim;
        ObjectGuid Caster;
        uint32 DispelSpellId = 0;
        std::vector<DispelledAura> Auras;
        bool ReadToEnd = false;
    };

    // Collects SMSG_SPELLDISPELLOG while Capturing is set (the test sessions have no socket).
    class DispelLogCapture : public ServerScript
    {
    public:
        DispelLogCapture() : ServerScript("DispelLogCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (Capturing && packet.GetOpcode() == SMSG_SPELLDISPELLOG)
                Sent.push_back(packet);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new DispelLogCapture();
        }

        inline static DispelLogCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<WorldPacket> Sent;
    };

    // Reads the message in the client's order.
    DispelLog ReadDispelLog(WorldPacket packet)
    {
        DispelLog log;
        packet >> log.Victim.ReadAsPacked();
        packet >> log.Caster.ReadAsPacked();
        packet >> log.DispelSpellId;
        packet.read_skip<uint8>();
        uint32 count = packet.read<uint32>();
        for (uint32 i = 0; i < count; ++i)
        {
            DispelledAura aura{};
            packet >> aura.SpellId;
            packet >> aura.Harmful;
            log.Auras.push_back(aura);
        }
        log.ReadToEnd = packet.rpos() == packet.size();
        return log;
    }

    class SpellDispelLogTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            DispelLogCapture::EnsureRegistered();

            // Dispel Magic: removes one magic aura (the effect's value, 1)
            _dispelInfo = SpellInfoBuilder()
                .WithId(DISPEL_SPELL_ID)
                .WithSchoolMask(SPELL_SCHOOL_MASK_HOLY)
                .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
                .WithEffect(EFFECT_0, SPELL_EFFECT_DISPEL)
                .WithEffectMiscValue(EFFECT_0, DISPEL_MAGIC)
                .WithEffectBasePoints(EFFECT_0, 0)
                .WithEffectDieSides(EFFECT_0, 1)
                .BuildUnique();

            _debuffInfo = BuildMagicAura(DEBUFF_SPELL_ID, true);
            _buffInfo = BuildMagicAura(BUFF_SPELL_ID, false);

            DispelLogCapture::Sent.clear();
            DispelLogCapture::Capturing = true;
        }

        void TearDown() override
        {
            DispelLogCapture::Capturing = false;
            DispelLogCapture::Sent.clear();

            for (TestCreature* creature : _creatures)
            {
                creature->RemoveAllAuras();
                GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
            }

            IntegrationTestFixture::TearDown();
        }

        static std::unique_ptr<SpellInfo> BuildMagicAura(uint32 spellId, bool negative)
        {
            std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
                .WithId(spellId)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
                .BuildUnique();
            info->Dispel = DISPEL_MAGIC;
            if (negative)
                info->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
            return info;
        }

        TestCreature* CreateHostileCreature(ObjectGuid::LowType guidLow)
        {
            TestCreature* creature = CreateTestCreature(guidLow, 6, TEST_FACTION_HOSTILE_TO_ALL);
            GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
            _creatures.push_back(creature);
            return creature;
        }

        TestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, std::string const& name)
        {
            TestPlayer* player = CreateTestPlayer(guidLow, name);
            player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
            return player;
        }

        DispelLog Dispel(Unit* caster, Unit* target)
        {
            Spell spell(caster, _dispelInfo.get(), TRIGGERED_NONE);
            spell.HandleEffects(target, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);

            EXPECT_EQ(DispelLogCapture::Sent.size(), 1u);
            if (DispelLogCapture::Sent.empty())
                return DispelLog();

            DispelLog log = ReadDispelLog(DispelLogCapture::Sent.front());
            DispelLogCapture::Sent.clear();
            return log;
        }

        std::unique_ptr<SpellInfo> _dispelInfo;
        std::unique_ptr<SpellInfo> _debuffInfo;
        std::unique_ptr<SpellInfo> _buffInfo;
        std::vector<TestCreature*> _creatures;
    };
}

// A priest dispels a debuff from himself: the client must log a DEBUFF ("is cleansed by").
// cppcheck-suppress syntaxError
TEST_F(SpellDispelLogTest, DebuffOnFriendlyTargetIsHarmful)
{
    TestPlayer* priest = CreatePlayer(9401, "Dispelpriest");
    priest->AddAura(_debuffInfo.get(), 1, priest);
    ASSERT_TRUE(priest->HasAura(DEBUFF_SPELL_ID));
    ASSERT_FALSE(priest->GetAuraApplication(DEBUFF_SPELL_ID)->IsPositive());

    DispelLog log = Dispel(priest, priest);

    EXPECT_FALSE(priest->HasAura(DEBUFF_SPELL_ID));
    EXPECT_EQ(log.Victim, priest->GetGUID());
    EXPECT_EQ(log.Caster, priest->GetGUID());
    EXPECT_EQ(log.DispelSpellId, DISPEL_SPELL_ID);
    ASSERT_EQ(log.Auras.size(), 1u);
    EXPECT_EQ(log.Auras[0].SpellId, DEBUFF_SPELL_ID);
    EXPECT_EQ(int(log.Auras[0].Harmful), 1);
    EXPECT_TRUE(log.ReadToEnd);
}

// A debuff an enemy put on a friendly player is harmful too.
TEST_F(SpellDispelLogTest, DebuffFromEnemyIsHarmful)
{
    TestPlayer* priest = CreatePlayer(9402, "Dispelpriest");
    TestPlayer* ally = CreatePlayer(9403, "Dispelally");
    TestCreature* enemy = CreateHostileCreature(9404);
    enemy->AddAura(_debuffInfo.get(), 1, ally);
    ASSERT_TRUE(ally->HasAura(DEBUFF_SPELL_ID));

    DispelLog log = Dispel(priest, ally);

    EXPECT_FALSE(ally->HasAura(DEBUFF_SPELL_ID));
    EXPECT_EQ(log.Victim, ally->GetGUID());
    ASSERT_EQ(log.Auras.size(), 1u);
    EXPECT_EQ(log.Auras[0].SpellId, DEBUFF_SPELL_ID);
    EXPECT_EQ(int(log.Auras[0].Harmful), 1);
    EXPECT_TRUE(log.ReadToEnd);
}

// An offensive dispel of an enemy's buff stays a BUFF ("is dispelled by").
TEST_F(SpellDispelLogTest, BuffOnHostileTargetIsNotHarmful)
{
    TestPlayer* priest = CreatePlayer(9405, "Dispelpriest");
    TestCreature* enemy = CreateHostileCreature(9406);
    enemy->AddAura(_buffInfo.get(), 1, enemy);
    ASSERT_TRUE(enemy->HasAura(BUFF_SPELL_ID));
    ASSERT_TRUE(enemy->GetAuraApplication(BUFF_SPELL_ID)->IsPositive());

    DispelLog log = Dispel(priest, enemy);

    EXPECT_FALSE(enemy->HasAura(BUFF_SPELL_ID));
    EXPECT_EQ(log.Victim, enemy->GetGUID());
    ASSERT_EQ(log.Auras.size(), 1u);
    EXPECT_EQ(log.Auras[0].SpellId, BUFF_SPELL_ID);
    EXPECT_EQ(int(log.Auras[0].Harmful), 0);
    EXPECT_TRUE(log.ReadToEnd);
}
