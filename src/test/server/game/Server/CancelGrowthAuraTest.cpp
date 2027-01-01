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

#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Opcodes.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "Unit.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <gtest/gtest.h>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_DISPLAY_ID = 99550;
constexpr uint32 SPELL_GROWTH_SCALE = 99501;
constexpr uint32 SPELL_GROWTH_SCALE_2 = 99502;
constexpr uint32 SPELL_SHRINK_SCALE = 99503;
constexpr uint32 SPELL_SHRINK_SCALE_2 = 99504;
constexpr uint32 SPELL_GROWTH_NO_CANCEL = 99505;
constexpr uint32 SPELL_GROWTH_PASSIVE = 99506;
constexpr uint32 SPELL_GROWTH_DEBUFF = 99507;
constexpr uint32 SPELL_NON_SCALE_BUFF = 99509;
constexpr uint32 SPELL_GROWTH_AND_HASTE = 99510;

class CancelGrowthAuraTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_DISPLAY_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_DISPLAY_ID;
        displayInfo->ModelId = TEST_DISPLAY_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);

        _permanentDuration = { 0, { -1, -1, -1 } };
        _player = CreateTestPlayer(1, "ScaleTester");
        _player->SetNativeDisplayId(TEST_DISPLAY_ID);
        _player->SetDisplayId(TEST_DISPLAY_ID);
        _player->SetAttackTime(BASE_ATTACK, BASE_ATTACK_TIME);
        _player->SetAttackTime(OFF_ATTACK, BASE_ATTACK_TIME);
    }

    void TearDown() override
    {
        if (_controlled)
            _controlled->RemoveAllAuras();

        if (_player)
            _player->m_mover = _player;

        IntegrationTestFixture::TearDown();
        _ownedSpells.clear();

        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, nullptr);
    }

    // Like Heroism: haste and size in one aura
    Aura* AddGrowthWithHaste(int32 haste, int32 growth)
    {
        std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
            .WithId(SPELL_GROWTH_AND_HASTE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_MELEE_HASTE)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(EFFECT_0, haste)
            .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_SCALE)
            .WithEffectImplicitTargets(EFFECT_1, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(EFFECT_1, growth)
            .BuildUnique();
        info->DurationEntry = &_permanentDuration;

        SpellInfo* raw = info.get();
        _ownedSpells.push_back(std::move(info));
        return _player->AddAura(raw, 0x3, _player);
    }

    Aura* AddAuraSpell(Unit* target, uint32 id, int32 amount, uint32 attr0 = 0, uint32 attrCu = 0,
        AuraType auraType = SPELL_AURA_MOD_SCALE)
    {
        std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
            .WithId(id)
            .WithAttributes(attr0)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, auraType)
            .WithEffectImplicitTargets(0, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(0, amount)
            .BuildUnique();
        info->DurationEntry = &_permanentDuration;
        info->AttributesCu |= attrCu;

        SpellInfo* raw = info.get();
        _ownedSpells.push_back(std::move(info));
        return target->AddAura(raw, 0x1, target);
    }

    TestPlayer* GetPlayer() { return _player; }
    TestCreature* CreateControlledCreature()
    {
        _controlled = CreateTestCreature(100, 99001, TEST_FACTION_HOSTILE_TO_ALL);
        return _controlled;
    }

private:
    SpellDurationEntry _permanentDuration{};
    std::vector<std::unique_ptr<SpellInfo>> _ownedSpells;
    TestPlayer* _player = nullptr;
    TestCreature* _controlled = nullptr;
};
}

TEST_F(CancelGrowthAuraTest, RemovesOnlyCancelablePositiveScaleAuras)
{
    TestPlayer* player = GetPlayer();
    TestCreature* controlled = CreateControlledCreature();
    player->m_mover = controlled;

    ASSERT_NE(AddAuraSpell(player, SPELL_GROWTH_SCALE, 50), nullptr);
    ASSERT_NE(AddAuraSpell(player, SPELL_GROWTH_SCALE_2, 30, 0, 0, SPELL_AURA_MOD_SCALE_2), nullptr);
    ASSERT_NE(AddAuraSpell(player, SPELL_SHRINK_SCALE, -20), nullptr);
    ASSERT_NE(AddAuraSpell(player, SPELL_SHRINK_SCALE_2, -30, 0, 0, SPELL_AURA_MOD_SCALE_2), nullptr);
    ASSERT_NE(AddAuraSpell(player, SPELL_GROWTH_NO_CANCEL, 25, SPELL_ATTR0_NO_AURA_CANCEL), nullptr);
    ASSERT_NE(AddAuraSpell(player, SPELL_GROWTH_PASSIVE, 15, SPELL_ATTR0_PASSIVE), nullptr);
    ASSERT_NE(AddAuraSpell(player, SPELL_GROWTH_DEBUFF, 20, 0, SPELL_ATTR0_CU_NEGATIVE), nullptr);
    ASSERT_NE(AddAuraSpell(player, SPELL_NON_SCALE_BUFF, 0, 0, 0, SPELL_AURA_DUMMY), nullptr);
    ASSERT_NE(AddAuraSpell(controlled, SPELL_GROWTH_SCALE, 50), nullptr);

    ASSERT_FLOAT_EQ(player->GetObjectScale(), 1.9f);
    ASSERT_FLOAT_EQ(controlled->GetObjectScale(), 1.5f);

    WorldPacket pkt(CMSG_CANCEL_GROWTH_AURA, 0);
    player->GetSession()->HandleCancelGrowthAuraOpcode(pkt);

    EXPECT_FALSE(player->HasAura(SPELL_GROWTH_SCALE));
    EXPECT_FALSE(player->HasAura(SPELL_GROWTH_SCALE_2));
    EXPECT_TRUE(player->HasAura(SPELL_SHRINK_SCALE));
    EXPECT_TRUE(player->HasAura(SPELL_SHRINK_SCALE_2));
    EXPECT_TRUE(player->HasAura(SPELL_GROWTH_NO_CANCEL));
    EXPECT_TRUE(player->HasAura(SPELL_GROWTH_PASSIVE));
    EXPECT_TRUE(player->HasAura(SPELL_GROWTH_DEBUFF));
    EXPECT_TRUE(player->HasAura(SPELL_NON_SCALE_BUFF));
    EXPECT_FLOAT_EQ(player->GetObjectScale(), 1.1f);

    EXPECT_TRUE(controlled->HasAura(SPELL_GROWTH_SCALE));
    EXPECT_FLOAT_EQ(controlled->GetObjectScale(), 1.5f);
}

TEST_F(CancelGrowthAuraTest, AuraWithOtherEffectsOnlyLosesItsSize)
{
    TestPlayer* player = GetPlayer();
    Aura* aura = AddGrowthWithHaste(30, 30);
    ASSERT_NE(aura, nullptr);
    ASSERT_FLOAT_EQ(player->GetObjectScale(), 1.3f);

    WorldPacket pkt(CMSG_CANCEL_GROWTH_AURA, 0);
    player->GetSession()->HandleCancelGrowthAuraOpcode(pkt);

    ASSERT_TRUE(player->HasAura(SPELL_GROWTH_AND_HASTE));
    EXPECT_EQ(aura->GetEffect(EFFECT_0)->GetAmount(), 30);
    EXPECT_FLOAT_EQ(player->GetObjectScale(), 1.0f);
}
