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
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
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
#include "WorldConfig.h"
#include "WorldMock.h"
#include "WorldSession.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <ctime>
#include <memory>

namespace
{
constexpr ObjectGuid::LowType TEST_DECAY_GROUP_ID = 900320;
constexpr uint32 TEST_CORPSE_TIME = 300;
constexpr uint32 TEST_RESPAWN_TIME = 600;
constexpr uint32 SPELL_SKINNING = 8613;

class DecayTestGroup : public Group
{
public:
    DecayTestGroup(Player* leader, Player* member)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(TEST_DECAY_GROUP_ID);
        m_leaderGuid = leader->GetGUID();
        m_groupType = GROUPTYPE_NORMAL;
        m_lootMethod = FREE_FOR_ALL;

        for (Player* player : { leader, member })
        {
            m_memberSlots.push_back({ player->GetGUID(), player->GetName(), 0, 0, 0 });
            player->SetGroup(this, 0);
        }
    }
};

class SkinningTestSpell : public Spell
{
public:
    SkinningTestSpell(Player* skinner, Creature* corpse, SpellInfo const* spellInfo)
        : Spell(skinner, spellInfo, TRIGGERED_NONE)
    {
        unitTarget = corpse;
        effectHandleMode = SPELL_EFFECT_HANDLE_HIT_TARGET;
    }
};

class LootedCorpseDecayTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ON_CALL(*GetWorldMock(), getFloatConfig(RATE_CORPSE_DECAY_LOOTED)).WillByDefault(Return(0.5f));

        Looter = CreateTestPlayer(9501, "Looter");
        Watcher = CreateTestPlayer(9502, "Watcher");
        for (TestPlayer* player : { Looter, Watcher })
            ObjectAccessor::AddObject<Player>(player);

        GroupObj = std::make_unique<DecayTestGroup>(Looter, Watcher);
        sGroupMgr->AddGroup(GroupObj.get());

        Corpse = CreateTestCreature(9503, 32485, TEST_FACTION_HOSTILE_TO_ALL);
        Corpse->SetAlive(false);
        Corpse->SetCorpseRemoveTime(TEST_CORPSE_TIME);
        Corpse->SetRespawnTime(TEST_RESPAWN_TIME);
        Corpse->SetLootRecipient(Looter);
        Corpse->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
        Corpse->loot.gold = 100;
        GetTestMap()->GetObjectsStore().Insert<Creature>(Corpse->GetGUID(), Corpse);
    }

    void TearDown() override
    {
        Corpse->loot.clear();
        GetTestMap()->GetObjectsStore().Remove<Creature>(Corpse->GetGUID());

        sGroupMgr->RemoveGroup(GroupObj.get());
        for (TestPlayer* player : { Looter, Watcher })
        {
            player->SetGroup(nullptr);
            ObjectAccessor::RemoveObject<Player>(player);
        }
        GroupObj.reset();

        IntegrationTestFixture::TearDown();
    }

    void Open(TestPlayer* player, LootType lootType = LOOT_CORPSE)
    {
        player->SendLoot(Corpse->GetGUID(), lootType);
        ASSERT_EQ(player->GetLootGUID(), Corpse->GetGUID());
    }

    void Close(TestPlayer* player) { player->GetSession()->DoLootRelease(Corpse->GetGUID()); }

    void Skin(TestPlayer* player)
    {
        std::unique_ptr<SpellInfo> spellInfo =
            SpellInfoBuilder().WithId(SPELL_SKINNING).WithEffect(0, SPELL_EFFECT_SKINNING).BuildUnique();
        SkinningTestSpell(player, Corpse, spellInfo.get()).EffectSkinning(EFFECT_0);
        ASSERT_EQ(player->GetLootGUID(), Corpse->GetGUID());
        ASSERT_EQ(Corpse->loot.loot_type, LOOT_SKINNING);
    }

    // As Unit::Kill does: the corpse gets its own loot, but the pickpocket window stays open
    void KillWithPickpocketWindowOpen(TestPlayer* rogue)
    {
        Corpse->SetAlive(true);
        Corpse->RemoveDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
        Open(rogue, LOOT_PICKPOCKETING);
        Corpse->SetAlive(false);
        Corpse->loot.clear();
    }

    static time_t SecondsLeft(time_t time) { return time - GameTime::GetGameTime().count(); }

    TestPlayer* Looter = nullptr;
    TestPlayer* Watcher = nullptr;
    TestCreature* Corpse = nullptr;
    std::unique_ptr<DecayTestGroup> GroupObj;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(LootedCorpseDecayTest, OnlyTheFirstCloseShortensTheCorpse)
{
    Open(Looter);
    Open(Watcher);
    Corpse->loot.gold = 0;

    Close(Looter);
    EXPECT_EQ(SecondsLeft(Corpse->TestGetCorpseRemoveTime()), TEST_CORPSE_TIME / 2);
    EXPECT_EQ(SecondsLeft(Corpse->GetRespawnTime()), TEST_RESPAWN_TIME - TEST_CORPSE_TIME / 2);

    Close(Watcher);
    EXPECT_EQ(SecondsLeft(Corpse->TestGetCorpseRemoveTime()), TEST_CORPSE_TIME / 2);
    EXPECT_EQ(SecondsLeft(Corpse->GetRespawnTime()), TEST_RESPAWN_TIME - TEST_CORPSE_TIME / 2);
}

// cppcheck-suppress syntaxError
TEST_F(LootedCorpseDecayTest, SkinnedCorpseStillGoesAwayAtOnce)
{
    Open(Looter);
    Corpse->loot.gold = 0;
    Close(Looter);

    Skin(Watcher);
    Close(Watcher);

    EXPECT_EQ(SecondsLeft(Corpse->TestGetCorpseRemoveTime()), 0);
}

// cppcheck-suppress syntaxError
TEST_F(LootedCorpseDecayTest, SkinnerWithAnOldWindowOpenCanSkin)
{
    Open(Looter);
    Open(Watcher);
    Corpse->loot.gold = 0;
    Close(Looter);

    Skin(Watcher);
    EXPECT_EQ(SecondsLeft(Corpse->TestGetCorpseRemoveTime()), TEST_CORPSE_TIME / 2);
}

// cppcheck-suppress syntaxError
TEST_F(LootedCorpseDecayTest, CorpseLootedThroughAnOldPickpocketWindowIsFinished)
{
    KillWithPickpocketWindowOpen(Looter);
    Corpse->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
    Corpse->loot.gold = 100;

    Corpse->loot.gold = 0;
    Close(Looter);
    EXPECT_EQ(SecondsLeft(Corpse->TestGetCorpseRemoveTime()), TEST_CORPSE_TIME / 2);
    EXPECT_FALSE(Corpse->HasDynamicFlag(UNIT_DYNFLAG_LOOTABLE));
}

// cppcheck-suppress syntaxError
TEST_F(LootedCorpseDecayTest, OldPickpocketWindowDoesNotShortenACorpseFinishedAtDeath)
{
    KillWithPickpocketWindowOpen(Looter);
    Corpse->loot.items.emplace_back(); // nobody can loot it, so it isn't counted and the corpse is finished right away
    Corpse->AllLootRemovedFromCorpse();

    Close(Looter);
    EXPECT_EQ(SecondsLeft(Corpse->TestGetCorpseRemoveTime()), TEST_CORPSE_TIME / 2);
}
