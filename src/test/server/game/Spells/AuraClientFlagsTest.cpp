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
#include "ByteBuffer.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>

/*
 * Aura flags in SMSG_AURA_UPDATE(_ALL) and party aura lists: the client reads 0x10 (AFLAG_POSITIVE) as "can be
 * cancelled" (right-click and the CANCELABLE filter). Retail never sets it on passive auras or on auras applied by
 * another unit's area aura. Retail sends passive auras that can proc or are area auras; the client reads the quest XP
 * bonus aura itself.
 */

namespace
{
    constexpr uint32 BUFF_ID             = 90701;
    constexpr uint32 AREA_BUFF_ID        = 90702;
    constexpr uint32 PASSIVE_ID          = 90703;
    constexpr uint32 PASSIVE_PROC_ID     = 90704;
    constexpr uint32 PASSIVE_QUEST_XP_ID = 90705;
    constexpr uint32 PASSIVE_AREA_ID     = 90706;

    class AuraClientFlagsTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            _caster = CreateTestPlayer(90711, "Flagcaster");
            _target = CreateTestPlayer(90712, "Flagtarget");
        }

        static std::unique_ptr<SpellInfo> Build(uint32 id, uint32 effect, uint32 auraType, bool passive,
            uint32 procFlags = 0)
        {
            SpellInfoBuilder builder;
            builder.WithId(id).WithEffect(EFFECT_0, effect, auraType).WithProcFlags(procFlags);
            if (passive)
                builder.WithAttributes(SPELL_ATTR0_PASSIVE);

            return builder.BuildUnique();
        }

        AuraApplication* Apply(SpellInfo const* info, Unit* caster, Unit* target)
        {
            Aura* aura = caster->AddAura(info, 1, target);
            EXPECT_NE(aura, nullptr);
            return aura ? aura->GetApplicationOfTarget(target->GetGUID()) : nullptr;
        }

        // The flag byte of the aura's SMSG_AURA_UPDATE entry: slot, spell id, flags
        static uint8 SentFlags(AuraApplication const* app)
        {
            ByteBuffer data;
            app->BuildUpdatePacket(data, false);
            data.read_skip<uint8>();
            data.read_skip<uint32>();
            return data.read<uint8>();
        }

        TestPlayer* _caster = nullptr;
        TestPlayer* _target = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(AuraClientFlagsTest, OwnBuffIsCancelable)
{
    std::unique_ptr<SpellInfo> info = Build(BUFF_ID, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY, false);
    AuraApplication* app = Apply(info.get(), _target, _target);
    ASSERT_NE(app, nullptr);

    EXPECT_TRUE(SentFlags(app) & AFLAG_POSITIVE);
    EXPECT_TRUE(SentFlags(app) & AFLAG_CASTER);
}

TEST_F(AuraClientFlagsTest, BuffFromAnotherCasterIsCancelable)
{
    std::unique_ptr<SpellInfo> info = Build(BUFF_ID, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY, false);
    AuraApplication* app = Apply(info.get(), _caster, _target);
    ASSERT_NE(app, nullptr);

    EXPECT_TRUE(SentFlags(app) & AFLAG_POSITIVE);
}

TEST_F(AuraClientFlagsTest, OwnAreaAuraIsCancelable)
{
    std::unique_ptr<SpellInfo> info = Build(AREA_BUFF_ID, SPELL_EFFECT_APPLY_AREA_AURA_PARTY, SPELL_AURA_DUMMY, false);
    AuraApplication* app = Apply(info.get(), _target, _target);
    ASSERT_NE(app, nullptr);

    EXPECT_TRUE(SentFlags(app) & AFLAG_POSITIVE);
}

TEST_F(AuraClientFlagsTest, AnotherCastersAreaAuraIsNotCancelable)
{
    std::unique_ptr<SpellInfo> info = Build(AREA_BUFF_ID, SPELL_EFFECT_APPLY_AREA_AURA_PARTY, SPELL_AURA_DUMMY, false);
    AuraApplication* app = Apply(info.get(), _caster, _target);
    ASSERT_NE(app, nullptr);

    EXPECT_TRUE(app->IsPositive());
    EXPECT_FALSE(SentFlags(app) & AFLAG_POSITIVE);
    EXPECT_FALSE(SentFlags(app) & AFLAG_NEGATIVE);
}

TEST_F(AuraClientFlagsTest, PassiveWithoutProcIsNotSent)
{
    std::unique_ptr<SpellInfo> info = Build(PASSIVE_ID, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_ADD_FLAT_MODIFIER, true);
    AuraApplication* app = Apply(info.get(), _target, _target);
    ASSERT_NE(app, nullptr);

    EXPECT_FALSE(app->GetBase()->CanBeSentToClient());
    EXPECT_EQ(app->GetSlot(), MAX_AURAS);
}

TEST_F(AuraClientFlagsTest, PassiveThatCanProcIsSentAndNotCancelable)
{
    std::unique_ptr<SpellInfo> info = Build(PASSIVE_PROC_ID, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PROC_TRIGGER_SPELL,
        true, PROC_FLAG_DONE_MELEE_AUTO_ATTACK);
    AuraApplication* app = Apply(info.get(), _target, _target);
    ASSERT_NE(app, nullptr);

    EXPECT_TRUE(app->GetBase()->CanBeSentToClient());
    ASSERT_LT(app->GetSlot(), MAX_AURAS);
    EXPECT_EQ(_target->GetVisibleAura(app->GetSlot()), app);
    EXPECT_FALSE(SentFlags(app) & AFLAG_POSITIVE);
    EXPECT_TRUE(SentFlags(app) & AFLAG_CASTER);
}

// The client adds the quest XP bonus to the quest log's reward XP only when it has the aura
TEST_F(AuraClientFlagsTest, PassiveQuestXpBonusIsSent)
{
    std::unique_ptr<SpellInfo> info = Build(PASSIVE_QUEST_XP_ID, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_XP_QUEST_PCT,
        true);
    AuraApplication* app = Apply(info.get(), _target, _target);
    ASSERT_NE(app, nullptr);

    EXPECT_TRUE(app->GetBase()->CanBeSentToClient());
    ASSERT_LT(app->GetSlot(), MAX_AURAS);
    EXPECT_FALSE(SentFlags(app) & AFLAG_POSITIVE);
}

TEST_F(AuraClientFlagsTest, PassiveAreaAuraIsNotCancelable)
{
    std::unique_ptr<SpellInfo> info = Build(PASSIVE_AREA_ID, SPELL_EFFECT_APPLY_AREA_AURA_PARTY, SPELL_AURA_DUMMY,
        true);
    AuraApplication* app = Apply(info.get(), _target, _target);
    ASSERT_NE(app, nullptr);

    EXPECT_TRUE(app->GetBase()->CanBeSentToClient());
    ASSERT_LT(app->GetSlot(), MAX_AURAS);
    EXPECT_FALSE(SentFlags(app) & AFLAG_POSITIVE);
}
