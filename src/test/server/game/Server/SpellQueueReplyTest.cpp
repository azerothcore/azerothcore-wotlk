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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "GameTime.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/AllItemScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

/*
 * The client keeps a cast it sent pending, with its action button lit, until SMSG_SPELL_START / SMSG_SPELL_GO or
 * SMSG_CAST_FAILED comes back with the cast's count and spell. An item use ends the same way, or with an
 * SMSG_INVENTORY_CHANGE_FAILURE that names the item. Every request the server drops needs one of these answers.
 */

namespace
{
    constexpr uint32 SPELL_ID = 99431;
    constexpr uint32 UNKNOWN_SPELL_ID = 99432;
    constexpr uint32 POTION_SPELL_ID = 99433;
    constexpr uint32 CAST_IN_PROGRESS_SPELL_ID = 99434;
    constexpr uint32 POTION_ITEM_ID = 99431;
    constexpr uint32 POTION_CATEGORY = 4;
    constexpr uint32 GCD_CATEGORY = 133;

    using CastFailed = std::tuple<uint8 /*castCount*/, uint32 /*spellId*/, uint8 /*reason*/>;

    // Collects the failure packets while Capturing is set (the test sessions have no socket).
    class FailureCapture : public ServerScript
    {
    public:
        FailureCapture() : ServerScript("SpellQueueReplyFailureCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            WorldPacket copy(packet);
            if (packet.GetOpcode() == SMSG_CAST_FAILED)
            {
                uint8 castCount, reason;
                uint32 spellId;
                copy >> castCount >> spellId >> reason;
                Casts.emplace_back(castCount, spellId, reason);
            }
            else if (packet.GetOpcode() == SMSG_INVENTORY_CHANGE_FAILURE)
            {
                uint8 error;
                ObjectGuid item;
                copy >> error >> item;
                Items.emplace_back(error, item);
            }
        }

        static void Reset(bool capturing)
        {
            Capturing = capturing;
            Casts.clear();
            Items.clear();
        }

        inline static bool Capturing = false;
        inline static std::vector<CastFailed> Casts;
        inline static std::vector<std::pair<uint8, ObjectGuid>> Items;
    };

    // Kills the player from inside the use of an item, and stops there, before the cast.
    class DeadlyItemUse : public AllItemScript
    {
    public:
        DeadlyItemUse() : AllItemScript("SpellQueueReplyDeadlyItemUse") { }

        bool CanItemUse(Player* player, Item* /*item*/, SpellCastTargets const& /*targets*/) override
        {
            if (!Active)
                return false;

            player->setDeathState(DeathState::JustDied);
            return true;
        }

        inline static bool Active = false;
    };

    class QueueTestPlayer : public TestPlayer
    {
    public:
        using TestPlayer::ProcessSpellQueue;
        using TestPlayer::TestPlayer;

        void LearnActiveSpellForTest(uint32 spellId)
        {
            auto* spell = new PlayerSpell();
            spell->State = PLAYERSPELL_UNCHANGED;
            spell->Active = true;
            spell->specMask = uint8(1u << GetActiveSpec());
            GetSpellMap()[spellId] = spell;
        }
    };

    class SpellQueueReplyTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            GameTime::UpdateGameTimers();

            static FailureCapture* failureCapture = new FailureCapture();
            static DeadlyItemUse* deadlyItemUse = new DeadlyItemUse();
            (void)failureCapture;
            (void)deadlyItemUse;

            if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE)) // a dying unit goes idle
                (new IdleMovementFactory())->RegisterSelf();

            ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SPELL_QUEUE_ENABLED)).WillByDefault(Return(true));
            ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SPELL_QUEUE_WINDOW)).WillByDefault(Return(400));

            for (uint32 spellId : { SPELL_ID, UNKNOWN_SPELL_ID, POTION_SPELL_ID, CAST_IN_PROGRESS_SPELL_ID })
            {
                SpellInfo* spellInfo = SpellInfoBuilder().WithId(spellId).Build();
                spellInfo->StartRecoveryCategory = GCD_CATEGORY;
                // Its own category lets a potion and a spell share the queue
                if (spellId == POTION_SPELL_ID)
                    spellInfo->CategoryEntry = &_potionCategory;
                sSpellMgr->SetSpellInfoForTest(spellId, spellInfo);
            }

            _potionTemplate.ItemId = POTION_ITEM_ID;
            _potionTemplate.Class = ITEM_CLASS_CONSUMABLE;
            _potionTemplate.AllowableClass = -1;
            _potionTemplate.AllowableRace = -1;
            _potionTemplate.Stackable = 20;
            _potionTemplate.Spells[0].SpellId = POTION_SPELL_ID;
            _potionTemplate.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            _oldTemplateSize = templates->size();
            if (templates->size() <= POTION_ITEM_ID)
                templates->resize(POTION_ITEM_ID + 1);
            (*templates)[POTION_ITEM_ID] = &_potionTemplate;

            _player = CreatePlayer(9431, "Queuer");
            _player->LearnActiveSpellForTest(SPELL_ID);

            FailureCapture::Reset(true);
        }

        void TearDown() override
        {
            FailureCapture::Reset(false);
            DeadlyItemUse::Active = false;

            for (auto const& item : _items)
                _player->RemoveItem(INVENTORY_SLOT_BAG_0, item->GetSlot(), false);
            _items.clear();
            for (QueueTestPlayer* player : _players)
                player->RemoveFromWorld();

            IntegrationTestFixture::TearDown();

            for (uint32 spellId : { SPELL_ID, UNKNOWN_SPELL_ID, POTION_SPELL_ID, CAST_IN_PROGRESS_SPELL_ID })
                sSpellMgr->SetSpellInfoForTest(spellId, nullptr); // deletes the SpellInfo

            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            (*templates)[POTION_ITEM_ID] = nullptr;
            templates->resize(_oldTemplateSize);
        }

        // Leaked like the fixture's own players, their destructor needs the database
        QueueTestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, std::string const& name)
        {
            auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
                EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
            session->InitRBACDataForTest();

            auto* player = new QueueTestPlayer(session);
            player->ForceInitValues(guidLow);
            session->SetPlayer(player);
            player->SetSession(session);
            player->SetMap(GetTestMap());
            player->SetMaxHealth(1000);
            player->SetHealth(1000);
            player->SetLevel(80);
            player->AddToWorld();
            _players.push_back(player);
            return player;
        }

        Item* GivePotion(uint8 slot)
        {
            auto item = std::make_unique<Item>();
            EXPECT_TRUE(item->Create(slot + 1, POTION_ITEM_ID, _player));
            _player->VisualizeItem(slot, item.get());
            _items.push_back(std::move(item));
            return _items.back().get();
        }

        void CastSpell(uint8 castCount, uint32 spellId)
        {
            WorldPacket packet(CMSG_CAST_SPELL, 1 + 4 + 1 + 4);
            packet << castCount << spellId << uint8(0) << uint32(TARGET_FLAG_NONE);
            _player->GetSession()->HandleCastSpellOpcode(packet);
        }

        void UseItem(uint8 castCount, Item const* item)
        {
            WorldPacket packet(CMSG_USE_ITEM, 1 + 1 + 1 + 4 + 8 + 4 + 1 + 4);
            packet << uint8(INVENTORY_SLOT_BAG_0) << uint8(item->GetSlot()) << castCount << POTION_SPELL_ID;
            packet << item->GetGUID() << uint32(0) << uint8(0) << uint32(TARGET_FLAG_NONE);
            _player->GetSession()->HandleUseItemOpcode(packet);
        }

        // Everything cast from now on is held by the spell queue, until EndGlobalCooldown
        void StartGlobalCooldown()
        {
            _player->GetSpellHistory()->AddGlobalCooldown(sSpellMgr->GetSpellInfo(SPELL_ID), 300);
        }

        void EndGlobalCooldown()
        {
            _player->GetSpellHistory()->CancelGlobalCooldown(sSpellMgr->GetSpellInfo(SPELL_ID));
        }

        void QueueSpellAndPotion(uint8 spellCastCount, uint8 potionCastCount)
        {
            Item* potion = GivePotion(INVENTORY_SLOT_ITEM_START);
            StartGlobalCooldown();
            CastSpell(spellCastCount, SPELL_ID);
            UseItem(potionCastCount, potion);
            ASSERT_EQ(_player->SpellQueue.size(), 2u);
            ASSERT_TRUE(FailureCapture::Casts.empty());
        }

        static CastFailed Quiet(uint8 castCount, uint32 spellId)
        {
            return CastFailed(castCount, spellId, SPELL_FAILED_DONT_REPORT);
        }

        SpellCategoryEntry _potionCategory{ POTION_CATEGORY, 0 };
        ItemTemplate _potionTemplate{};
        size_t _oldTemplateSize = 0;
        std::vector<std::unique_ptr<Item>> _items;
        std::vector<QueueTestPlayer*> _players;
        QueueTestPlayer* _player = nullptr;
    };
}

// Escape or a step during a cast sends CMSG_CANCEL_CAST for that cast and drops the queue with it.
// cppcheck-suppress syntaxError
TEST_F(SpellQueueReplyTest, CancelCastAnswersQueuedCasts)
{
    QueueSpellAndPotion(5, 6);

    WorldPacket packet(CMSG_CANCEL_CAST, 1 + 4);
    packet << uint8(4) << CAST_IN_PROGRESS_SPELL_ID;
    _player->GetSession()->HandleCancelCastOpcode(packet);

    EXPECT_TRUE(_player->SpellQueue.empty());
    EXPECT_THAT(FailureCapture::Casts, ElementsAre(Quiet(5, SPELL_ID), Quiet(6, POTION_SPELL_ID)));
}

TEST_F(SpellQueueReplyTest, DeathAnswersQueuedCasts)
{
    QueueSpellAndPotion(5, 6);

    _player->setDeathState(DeathState::JustDied);

    EXPECT_TRUE(_player->SpellQueue.empty());
    EXPECT_THAT(FailureCapture::Casts, ElementsAre(Quiet(5, SPELL_ID), Quiet(6, POTION_SPELL_ID)));
}

// The player dies from the queued potion: the spell behind it is answered, the potion itself is not answered twice.
TEST_F(SpellQueueReplyTest, DeathFromQueuedCastAnswersOnlyTheOthers)
{
    Item* potion = GivePotion(INVENTORY_SLOT_ITEM_START);
    StartGlobalCooldown();
    UseItem(6, potion);
    CastSpell(7, SPELL_ID);
    ASSERT_EQ(_player->SpellQueue.size(), 2u);

    DeadlyItemUse::Active = true;
    EndGlobalCooldown();
    _player->ProcessSpellQueue();

    EXPECT_FALSE(_player->IsAlive());
    EXPECT_TRUE(_player->SpellQueue.empty());
    EXPECT_THAT(FailureCapture::Casts, ElementsAre(Quiet(7, SPELL_ID)));
}

// A spell the player lost while the request was on its way, or one a periodic client trigger aura casts.
TEST_F(SpellQueueReplyTest, UnknownSpellIsAnswered)
{
    CastSpell(8, UNKNOWN_SPELL_ID);
    EXPECT_THAT(FailureCapture::Casts, ElementsAre(Quiet(8, UNKNOWN_SPELL_ID)));
}

// The player's own spells and items while controlling another unit.
TEST_F(SpellQueueReplyTest, OwnCastsWhileControllingCreatureAreAnswered)
{
    Item* potion = GivePotion(INVENTORY_SLOT_ITEM_START);
    _player->m_mover = CreateTestCreature(9435, 9435, TEST_FACTION_HOSTILE_TO_ALL);

    CastSpell(9, SPELL_ID);
    UseItem(10, potion);

    EXPECT_THAT(FailureCapture::Casts, ElementsAre(Quiet(9, SPELL_ID), Quiet(10, POTION_SPELL_ID)));
    _player->m_mover = _player;
}

TEST_F(SpellQueueReplyTest, OwnCastsWhileControllingPlayerAreAnswered)
{
    _player->m_mover = CreatePlayer(9432, "Controlled");

    CastSpell(11, SPELL_ID);

    EXPECT_THAT(FailureCapture::Casts, ElementsAre(Quiet(11, SPELL_ID)));
    _player->m_mover = _player;
}

// The check that follows the spell check: the player knows the spell, but possesses another unit.
TEST_F(SpellQueueReplyTest, OwnCastWhilePossessingIsAnswered)
{
    QueueTestPlayer* possessed = CreatePlayer(9433, "Possessed");
    ObjectAccessor::AddObject(static_cast<Player*>(possessed));
    _player->SetGuidValue(UNIT_FIELD_CHARM, possessed->GetGUID());
    possessed->AddUnitState(UNIT_STATE_POSSESSED);

    CastSpell(12, SPELL_ID);

    EXPECT_THAT(FailureCapture::Casts, ElementsAre(Quiet(12, SPELL_ID)));
    _player->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
    ObjectAccessor::RemoveObject(static_cast<Player*>(possessed));
}

// The queued potion is moved to another slot before its turn, another potion takes its place.
TEST_F(SpellQueueReplyTest, MovedQueuedItemIsNamedInError)
{
    Item* potion = GivePotion(INVENTORY_SLOT_ITEM_START);
    Item* other = GivePotion(INVENTORY_SLOT_ITEM_START + 1);
    StartGlobalCooldown();
    UseItem(13, potion);
    ASSERT_EQ(_player->SpellQueue.size(), 1u);

    _player->RemoveItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, false);
    _player->RemoveItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, false);
    _player->VisualizeItem(INVENTORY_SLOT_ITEM_START, other);
    _player->VisualizeItem(INVENTORY_SLOT_ITEM_START + 1, potion);
    EndGlobalCooldown();
    _player->ProcessSpellQueue();

    ASSERT_EQ(FailureCapture::Items.size(), 1u);
    EXPECT_EQ(FailureCapture::Items[0].first, uint8(EQUIP_ERR_ITEM_NOT_FOUND));
    EXPECT_EQ(FailureCapture::Items[0].second, potion->GetGUID());
}
