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
#include "DBCStructure.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <gtest/gtest.h>
#include <memory>

namespace
{
constexpr uint32 SPELL_DISPEL_MAGIC = 527;
constexpr uint32 SPELL_SPELLSTEAL = 30449;
constexpr uint32 SPELL_AREA_PARTY_BUFF = 64205;
constexpr uint32 SPELL_AREA_FRIEND_BUFF = 99701;
constexpr uint32 SPELL_CHANNELED_BUFF = 99702;
constexpr uint32 SPELL_NON_STEALABLE_BUFF = 99703;
constexpr uint32 SPELL_NON_MAGIC_BUFF = 99704;
constexpr uint32 SPELL_NORMAL_MAGIC_BUFF = 99705;

class DispelStealRulesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _range.RangeMax[0] = 30.0f;
        _range.RangeMax[1] = 30.0f;
        _duration.Duration[0] = 30000;
        _duration.Duration[1] = 30000;
        _duration.Duration[2] = 30000;

        _dispelInfo = SpellInfoBuilder()
            .WithId(SPELL_DISPEL_MAGIC)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DISPEL)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ANY)
            .WithEffectMiscValue(EFFECT_0, DISPEL_MAGIC)
            .BuildUnique();
        _dispelInfo->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        _dispelInfo->RangeEntry = &_range;
        _dispelInfo->_InitializeExplicitTargetMask();

        _stealInfo = SpellInfoBuilder()
            .WithId(SPELL_SPELLSTEAL)
            .WithEffect(EFFECT_0, SPELL_EFFECT_STEAL_BENEFICIAL_BUFF)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY)
            .WithEffectMiscValue(EFFECT_0, DISPEL_MAGIC)
            .WithEffectBasePoints(EFFECT_0, 9)
            .WithEffectDieSides(EFFECT_0, 1)
            .BuildUnique();
        _stealInfo->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        _stealInfo->RangeEntry = &_range;
        _stealInfo->_InitializeExplicitTargetMask();

        _areaPartyBuff = BuildBuff(SPELL_AREA_PARTY_BUFF, SPELL_EFFECT_APPLY_AREA_AURA_PARTY, DISPEL_MAGIC);
        _areaFriendBuff = BuildBuff(SPELL_AREA_FRIEND_BUFF, SPELL_EFFECT_APPLY_AREA_AURA_FRIEND, DISPEL_MAGIC);
        _channeledBuff = BuildBuff(SPELL_CHANNELED_BUFF, SPELL_EFFECT_APPLY_AURA, DISPEL_MAGIC);
        _channeledBuff->AttributesEx |= SPELL_ATTR1_IS_CHANNELED;
        _nonStealableBuff = BuildBuff(SPELL_NON_STEALABLE_BUFF, SPELL_EFFECT_APPLY_AURA, DISPEL_MAGIC);
        _nonStealableBuff->AttributesEx4 |= SPELL_ATTR4_CANNOT_BE_STOLEN;
        _nonMagicBuff = BuildBuff(SPELL_NON_MAGIC_BUFF, SPELL_EFFECT_APPLY_AURA, DISPEL_NONE);
        _normalMagicBuff = BuildBuff(SPELL_NORMAL_MAGIC_BUFF, SPELL_EFFECT_APPLY_AURA, DISPEL_MAGIC);

        _caster = CreateTestPlayer(9801, "Stealer");
        _caster->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        _caster->SetLevel(80);
        _caster->SetMaxHealth(10000);
        _caster->SetHealth(10000);

        _enemy = CreateTestCreature(9802, 6, TEST_FACTION_HOSTILE_TO_ALL);
        _enemy->SetLevel(80);
        _enemy->SetMaxHealth(10000);
        _enemy->SetHealth(10000);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_enemy->GetGUID(), _enemy);
    }

    void TearDown() override
    {
        _caster->RemoveAllAuras();
        _enemy->RemoveAllAuras();
        GetTestMap()->GetObjectsStore().Remove<Creature>(_enemy->GetGUID());
        IntegrationTestFixture::TearDown();
    }

    std::unique_ptr<SpellInfo> BuildBuff(uint32 spellId, SpellEffects effect, DispelType dispel)
    {
        std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
            .WithId(spellId)
            .WithEffect(EFFECT_0, effect, SPELL_AURA_DUMMY)
            .BuildUnique();
        info->Dispel = dispel;
        info->DurationEntry = &_duration;
        return info;
    }

    SpellCastResult CheckSpellsteal(Unit* target)
    {
        SpellCastTargets targets;
        targets.SetUnitTarget(target);
        Spell spell(_caster, _stealInfo.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(targets);
        return spell.CheckCast(true);
    }

    void HitSpellsteal(Unit* target)
    {
        Spell spell(_caster, _stealInfo.get(), TRIGGERED_NONE);
        spell.HandleEffects(target, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
    }

    TestPlayer* Caster() const { return _caster; }
    TestCreature* Enemy() const { return _enemy; }
    SpellInfo const* DispelInfo() const { return _dispelInfo.get(); }
    SpellInfo const* AreaPartyBuff() const { return _areaPartyBuff.get(); }
    SpellInfo const* AreaFriendBuff() const { return _areaFriendBuff.get(); }
    SpellInfo const* ChanneledBuff() const { return _channeledBuff.get(); }
    SpellInfo const* NonStealableBuff() const { return _nonStealableBuff.get(); }
    SpellInfo const* NonMagicBuff() const { return _nonMagicBuff.get(); }
    SpellInfo const* NormalMagicBuff() const { return _normalMagicBuff.get(); }

private:
    SpellRangeEntry _range{};
    SpellDurationEntry _duration{};
    std::unique_ptr<SpellInfo> _dispelInfo;
    std::unique_ptr<SpellInfo> _stealInfo;
    std::unique_ptr<SpellInfo> _areaPartyBuff;
    std::unique_ptr<SpellInfo> _areaFriendBuff;
    std::unique_ptr<SpellInfo> _channeledBuff;
    std::unique_ptr<SpellInfo> _nonStealableBuff;
    std::unique_ptr<SpellInfo> _nonMagicBuff;
    std::unique_ptr<SpellInfo> _normalMagicBuff;
    TestPlayer* _caster = nullptr;
    TestCreature* _enemy = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(DispelStealRulesTest, DispelListSkipsAreaAuraEffects)
{
    ASSERT_NE(Enemy()->AddAura(AreaPartyBuff(), 1, Enemy()), nullptr);
    ASSERT_NE(Enemy()->AddAura(AreaFriendBuff(), 1, Enemy()), nullptr);

    DispelChargesList list;
    Enemy()->GetDispellableAuraList(Caster(), SpellInfo::GetDispelMask(DISPEL_MAGIC), list, DispelInfo());
    EXPECT_TRUE(list.empty());

    ASSERT_NE(Enemy()->AddAura(NormalMagicBuff(), 1, Enemy()), nullptr);
    Enemy()->GetDispellableAuraList(Caster(), SpellInfo::GetDispelMask(DISPEL_MAGIC), list, DispelInfo());
    ASSERT_EQ(list.size(), 1u);
    EXPECT_EQ(list.front().first->GetId(), SPELL_NORMAL_MAGIC_BUFF);
}

TEST_F(DispelStealRulesTest, SpellstealCheckCastRejectsUnstealableBuffs)
{
    ASSERT_NE(Enemy()->AddAura(NonMagicBuff(), 1, Enemy()), nullptr);
    EXPECT_EQ(CheckSpellsteal(Enemy()), SPELL_FAILED_NOTHING_TO_STEAL);
    Enemy()->RemoveAllAuras();

    ASSERT_NE(Enemy()->AddAura(NonStealableBuff(), 1, Enemy()), nullptr);
    EXPECT_EQ(CheckSpellsteal(Enemy()), SPELL_FAILED_NOTHING_TO_STEAL);
    Enemy()->RemoveAllAuras();

    ASSERT_NE(Enemy()->AddAura(AreaPartyBuff(), 1, Enemy()), nullptr);
    EXPECT_EQ(CheckSpellsteal(Enemy()), SPELL_FAILED_NOTHING_TO_STEAL);
    Enemy()->RemoveAllAuras();

    ASSERT_NE(Enemy()->AddAura(ChanneledBuff(), 1, Enemy()), nullptr);
    EXPECT_EQ(CheckSpellsteal(Enemy()), SPELL_FAILED_NOTHING_TO_STEAL);

    ASSERT_NE(Enemy()->AddAura(NormalMagicBuff(), 1, Enemy()), nullptr);
    EXPECT_EQ(CheckSpellsteal(Enemy()), SPELL_CAST_OK);
}

TEST_F(DispelStealRulesTest, SpellstealEffectSkipsAreaAndChanneledBuffs)
{
    ASSERT_NE(Enemy()->AddAura(AreaPartyBuff(), 1, Enemy()), nullptr);
    ASSERT_NE(Enemy()->AddAura(ChanneledBuff(), 1, Enemy()), nullptr);

    HitSpellsteal(Enemy());

    EXPECT_TRUE(Enemy()->HasAura(SPELL_AREA_PARTY_BUFF));
    EXPECT_TRUE(Enemy()->HasAura(SPELL_CHANNELED_BUFF));
    EXPECT_FALSE(Caster()->HasAura(SPELL_AREA_PARTY_BUFF));
    EXPECT_FALSE(Caster()->HasAura(SPELL_CHANNELED_BUFF));
}
