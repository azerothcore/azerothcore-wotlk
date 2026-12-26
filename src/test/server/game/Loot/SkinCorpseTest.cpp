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

#include "Creature.h"
#include "Define.h"
#include "IntegrationTestFixture.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "UnitDefines.h"
#include "gtest/gtest.h"
#include <memory>

namespace
{
constexpr uint32 SPELL_SKINNING = 8613;

class SkinCorpseTestSpell : public Spell
{
public:
    SkinCorpseTestSpell(Player* skinner, Creature* corpse, SpellInfo const* spellInfo)
        : Spell(skinner, spellInfo, TRIGGERED_NONE)
    {
        unitTarget = corpse;
        effectHandleMode = SPELL_EFFECT_HANDLE_HIT_TARGET;
    }
};

class SkinCorpseTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Skinner = CreateTestPlayer(9601, "Skinner");
        ObjectAccessor::AddObject<Player>(Skinner);

        // Not added to ObjectAccessor, so the corpse can't find its loot recipient, as when the player is offline
        TestPlayer* offlineLooter = CreateTestPlayer(9602, "Looter");

        Corpse = CreateTestCreature(9603, 32485, TEST_FACTION_HOSTILE_TO_ALL);
        Corpse->SetAlive(false);
        Corpse->SetLootRecipient(offlineLooter);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Corpse->GetGUID(), Corpse);
    }

    void TearDown() override
    {
        GetTestMap()->GetObjectsStore().Remove<Creature>(Corpse->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Skinner);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Skinner = nullptr;
    TestCreature* Corpse = nullptr;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(SkinCorpseTest, OthersCanSkinWhenTheLooterIsOffline)
{
    Corpse->SetUnitFlag(UNIT_FLAG_SKINNABLE); // As AllLootRemovedFromCorpse does

    std::unique_ptr<SpellInfo> spellInfo =
        SpellInfoBuilder().WithId(SPELL_SKINNING).WithEffect(0, SPELL_EFFECT_SKINNING).BuildUnique();
    SkinCorpseTestSpell(Skinner, Corpse, spellInfo.get()).EffectSkinning(EFFECT_0);

    EXPECT_EQ(Skinner->GetLootGUID(), Corpse->GetGUID());
    EXPECT_EQ(Corpse->loot.loot_type, LOOT_SKINNING);
    EXPECT_EQ(Corpse->GetLootRecipientGUID(), Skinner->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(SkinCorpseTest, OthersCannotLootWhenTheLooterIsOffline)
{
    Corpse->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
    Corpse->loot.gold = 100;

    Skinner->SendLoot(Corpse->GetGUID(), LOOT_CORPSE);

    EXPECT_TRUE(Skinner->GetLootGUID().IsEmpty());
    EXPECT_EQ(Corpse->loot.loot_type, LOOT_NONE);
}
