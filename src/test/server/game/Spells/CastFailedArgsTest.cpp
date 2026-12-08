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
#include "Item.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

/*
 * SMSG_CAST_FAILED: the client reads uint8 cast count, uint32 spell, uint8 reason, then up to two uint32 arguments.
 * For SPELL_FAILED_NEED_MORE_ITEMS they are the item entry and the count needed ("Requires 5 Copper Ore."); with no
 * such item the client shows nothing.
 */

namespace
{
    constexpr uint32 PROSPECTING_SPELL_ID = 31252;
    constexpr uint32 MILLING_SPELL_ID     = 51005;
    constexpr uint32 ORE_ITEM_ID          = 99301;
    constexpr uint32 HERB_ITEM_ID         = 99302;
    constexpr uint32 NEEDED_COUNT         = 5;    // Spell::CheckItems: prospecting and milling take 5

    struct CastFailed
    {
        uint8 CastCount = 0;
        uint32 SpellId = 0;
        uint8 Reason = 0;
        std::vector<uint32> Args;
        bool ReadToEnd = false;
    };

    // Reads the message in the client's order: the arguments are whatever follows the reason.
    CastFailed ReadCastFailed(WorldPacket packet)
    {
        CastFailed failed;
        packet >> failed.CastCount;
        packet >> failed.SpellId;
        packet >> failed.Reason;
        while (packet.size() - packet.rpos() >= sizeof(uint32))
            failed.Args.push_back(packet.read<uint32>());
        failed.ReadToEnd = packet.rpos() == packet.size();
        return failed;
    }

    // Collects SMSG_CAST_FAILED while Capturing is set (the test sessions have no socket).
    class CastFailedCapture : public ServerScript
    {
    public:
        CastFailedCapture() : ServerScript("CastFailedCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (Capturing && packet.GetOpcode() == SMSG_CAST_FAILED)
                Sent.push_back(packet);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new CastFailedCapture();
        }

        inline static CastFailedCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<WorldPacket> Sent;
    };

    class CastFailedArgsTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            CastFailedCapture::EnsureRegistered();

            _oreTemplate = MakeTemplate(ORE_ITEM_ID, ITEM_FLAG_IS_PROSPECTABLE);
            _herbTemplate = MakeTemplate(HERB_ITEM_ID, ITEM_FLAG_IS_MILLABLE);
            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            _oldTemplateSize = templates->size();
            if (templates->size() <= HERB_ITEM_ID)
                templates->resize(HERB_ITEM_ID + 1);
            (*templates)[ORE_ITEM_ID] = &_oreTemplate;
            (*templates)[HERB_ITEM_ID] = &_herbTemplate;

            _prospecting = MakeItemSpell(PROSPECTING_SPELL_ID, SPELL_EFFECT_PROSPECTING);
            _milling = MakeItemSpell(MILLING_SPELL_ID, SPELL_EFFECT_MILLING);

            _player = CreateTestPlayer(9501, "Castfailer");
            _player->SetLevel(80);

            CastFailedCapture::Sent.clear();
            CastFailedCapture::Capturing = true;
        }

        void TearDown() override
        {
            CastFailedCapture::Capturing = false;
            CastFailedCapture::Sent.clear();

            _player->InterruptNonMeleeSpells(true);
            _player->m_Events.KillAllEvents(true);
            if (_item)
                _player->RemoveItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, false);
            _item.reset();

            IntegrationTestFixture::TearDown();

            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            (*templates)[ORE_ITEM_ID] = nullptr;
            (*templates)[HERB_ITEM_ID] = nullptr;
            templates->resize(_oldTemplateSize);
        }

        static ItemTemplate MakeTemplate(uint32 entry, ItemFlags flags)
        {
            ItemTemplate tmpl{};
            tmpl.ItemId = entry;
            tmpl.Class = ITEM_CLASS_TRADE_GOODS;
            tmpl.Flags = flags;
            tmpl.Stackable = 20;
            return tmpl;
        }

        static std::unique_ptr<SpellInfo> MakeItemSpell(uint32 spellId, uint32 effect)
        {
            std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
                .WithId(spellId)
                .WithEffect(EFFECT_0, effect)
                .BuildUnique();
            info->Targets = TARGET_FLAG_ITEM;
            info->ExplicitTargetMask = TARGET_FLAG_ITEM;
            return info;
        }

        // A stack of count in the first backpack slot, where Player::GetItemByGuid finds the spell's item target.
        Item* GiveStack(uint32 entry, uint32 count)
        {
            _item = std::make_unique<Item>();
            EXPECT_TRUE(_item->Create(1, entry, _player));
            _item->SetCount(count);
            _player->VisualizeItem(INVENTORY_SLOT_ITEM_START, _item.get());
            return _item.get();
        }

        // The cast start: Spell::prepare runs CheckCast(true) and reports its result.
        CastFailed Prepare(SpellInfo const* info, Item* item)
        {
            SpellCastTargets targets;
            targets.SetItemTarget(item);
            auto* spell = new Spell(_player, info, TRIGGERED_NONE);
            EXPECT_EQ(spell->prepare(&targets), SPELL_FAILED_NEED_MORE_ITEMS);
            _player->m_Events.Update(1);
            return TakeOnlyCastFailed();
        }

        // The cast end: Spell::cast runs CheckCast(false) again, e.g. after the stack shrank during the cast bar.
        CastFailed FinishCast(SpellInfo const* info, Item* item)
        {
            SpellCastTargets targets;
            targets.SetItemTarget(item);
            Spell spell(_player, info, TRIGGERED_NONE);
            spell.InitExplicitTargets(targets);
            spell.cast(false);
            return TakeOnlyCastFailed();
        }

        static CastFailed TakeOnlyCastFailed()
        {
            EXPECT_EQ(CastFailedCapture::Sent.size(), 1u);
            if (CastFailedCapture::Sent.empty())
                return CastFailed();

            CastFailed failed = ReadCastFailed(CastFailedCapture::Sent.front());
            CastFailedCapture::Sent.clear();
            return failed;
        }

        ItemTemplate _oreTemplate{};
        ItemTemplate _herbTemplate{};
        size_t _oldTemplateSize = 0;
        std::unique_ptr<SpellInfo> _prospecting;
        std::unique_ptr<SpellInfo> _milling;
        std::unique_ptr<Item> _item;
        TestPlayer* _player = nullptr;
    };
}

// Prospecting 3 ore: the client needs the ore's entry and 5 to show "Requires 5 <ore>".
// cppcheck-suppress syntaxError
TEST_F(CastFailedArgsTest, ProspectingTooFewOreSendsItemAndCount)
{
    Item* ore = GiveStack(ORE_ITEM_ID, 3);

    CastFailed failed = Prepare(_prospecting.get(), ore);

    EXPECT_EQ(failed.SpellId, PROSPECTING_SPELL_ID);
    EXPECT_EQ(failed.Reason, uint8(SPELL_FAILED_NEED_MORE_ITEMS));
    ASSERT_EQ(failed.Args.size(), 2u);
    EXPECT_EQ(failed.Args[0], ORE_ITEM_ID);
    EXPECT_EQ(failed.Args[1], NEEDED_COUNT);
    EXPECT_TRUE(failed.ReadToEnd);
}

TEST_F(CastFailedArgsTest, MillingTooFewHerbsSendsItemAndCount)
{
    Item* herb = GiveStack(HERB_ITEM_ID, 4);

    CastFailed failed = Prepare(_milling.get(), herb);

    EXPECT_EQ(failed.SpellId, MILLING_SPELL_ID);
    EXPECT_EQ(failed.Reason, uint8(SPELL_FAILED_NEED_MORE_ITEMS));
    ASSERT_EQ(failed.Args.size(), 2u);
    EXPECT_EQ(failed.Args[0], HERB_ITEM_ID);
    EXPECT_EQ(failed.Args[1], NEEDED_COUNT);
    EXPECT_TRUE(failed.ReadToEnd);
}

// The client checks the stack before casting, so in game the server's refusal comes from the second check at cast end.
TEST_F(CastFailedArgsTest, StackShrunkBeforeCastEndSendsItemAndCount)
{
    Item* ore = GiveStack(ORE_ITEM_ID, 3);

    CastFailed failed = FinishCast(_prospecting.get(), ore);

    EXPECT_EQ(failed.SpellId, PROSPECTING_SPELL_ID);
    EXPECT_EQ(failed.Reason, uint8(SPELL_FAILED_NEED_MORE_ITEMS));
    ASSERT_EQ(failed.Args.size(), 2u);
    EXPECT_EQ(failed.Args[0], ORE_ITEM_ID);
    EXPECT_EQ(failed.Args[1], NEEDED_COUNT);
    EXPECT_TRUE(failed.ReadToEnd);
}
