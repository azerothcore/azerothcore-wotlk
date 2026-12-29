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
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellHistory.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstring>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_ITEM_ID = 99211;
constexpr uint32 TEST_SPELL_ID = 99212;

class ItemQueryCapture : public ServerScript
{
public:
    ItemQueryCapture() : ServerScript("ItemQueryCooldownCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == SMSG_ITEM_QUERY_SINGLE_RESPONSE)
            Responses.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ItemQueryCapture();
    }

    inline static ItemQueryCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Responses;
};

struct QueryCooldowns
{
    bool Found = false;
    int32 Cooldown = 0;
    uint32 CategoryId = 0;
    int32 CategoryCooldown = 0;
};

// The spell block is spell id, trigger, charges, cooldown, category, category cooldown (uint32 each)
QueryCooldowns FindSpellCooldowns(WorldPacket const& packet, uint32 spellId)
{
    QueryCooldowns result;
    uint8 const* data = packet.contents();
    for (std::size_t pos = 0; pos + 24 <= packet.size(); ++pos)
    {
        uint32 values[6];
        std::memcpy(values, data + pos, sizeof(values));
        if (values[0] != spellId)
            continue;

        result.Found = true;
        result.Cooldown = int32(values[3]);
        result.CategoryId = values[4];
        result.CategoryCooldown = int32(values[5]);
        break;
    }
    return result;
}

class ItemQueryCooldownTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ItemQueryCapture::EnsureRegistered();

        // SpellMgr owns it and deletes it when the test clears the entry
        _spell = SpellInfoBuilder().WithId(TEST_SPELL_ID).BuildUnique().release();
        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_ID, _spell);

        _item.ItemId = TEST_ITEM_ID;
        _item.Name1 = "Test Item";
        _item.Spells[0].SpellId = TEST_SPELL_ID;
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_ITEM_ID)
            templates->resize(TEST_ITEM_ID + 1);
        _oldTemplate = (*templates)[TEST_ITEM_ID];
        (*templates)[TEST_ITEM_ID] = &_item;

        _player = CreateTestPlayer();
        ItemQueryCapture::Session = _player->GetSession();
        ItemQueryCapture::Responses.clear();
    }

    void TearDown() override
    {
        ItemQueryCapture::Session = nullptr;
        ItemQueryCapture::Responses.clear();
        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_ID, nullptr);
        _spell = nullptr;
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_ITEM_ID] = _oldTemplate;
        templates->resize(_oldTemplateSize);
        IntegrationTestFixture::TearDown();
    }

    void SetSpell(int32 recoveryTime, uint32 categoryId, int32 categoryRecoveryTime)
    {
        _category.Id = categoryId;
        _spell->CategoryEntry = categoryId ? &_category : nullptr;
        _spell->RecoveryTime = recoveryTime;
        _spell->CategoryRecoveryTime = categoryRecoveryTime;
    }

    void SetItem(int32 cooldown, uint32 categoryId, int32 categoryCooldown)
    {
        _item.Spells[0].SpellCooldown = cooldown;
        _item.Spells[0].SpellCategory = categoryId;
        _item.Spells[0].SpellCategoryCooldown = categoryCooldown;
    }

    QueryCooldowns Query()
    {
        WorldPacket request(CMSG_ITEM_QUERY_SINGLE, 4);
        request << uint32(TEST_ITEM_ID);
        _player->GetSession()->HandleItemQuerySingleOpcode(request);
        if (ItemQueryCapture::Responses.size() != 1)
            return QueryCooldowns();
        return FindSpellCooldowns(ItemQueryCapture::Responses[0], TEST_SPELL_ID);
    }

    SpellInfo* _spell = nullptr;
    SpellCategoryEntry _category{};
    ItemTemplate _item{};
    ItemTemplate* _oldTemplate = nullptr;
    std::size_t _oldTemplateSize = 0;
    Player* _player = nullptr;
};
}

// Razorthorn Flayer Gland: item (-1, 24, -1), its spell has no category. The item's raw fields keep the category
// while leaving cooldowns unset so the client falls back to the spell's cooldowns
TEST_F(ItemQueryCooldownTest, ItemCategoryKeptWhenBothCooldownsUnset)
{
    SetSpell(1500, 0, 2000);
    SetItem(-1, 24, -1);

    QueryCooldowns q = Query();
    ASSERT_TRUE(q.Found);
    EXPECT_EQ(q.Cooldown, -1);
    EXPECT_EQ(q.CategoryId, 24u);
    EXPECT_EQ(q.CategoryCooldown, -1);

    uint32 categoryId = 0;
    SpellHistory::GetCooldownDurations(_spell, TEST_ITEM_ID, nullptr, &categoryId, nullptr);
    EXPECT_EQ(categoryId, q.CategoryId);
}

// Hearthstone: item (-1, 0, -1), spell (0, 1176, 1800000). Sending -1/-1 lets the client show the spell's cooldown
TEST_F(ItemQueryCooldownTest, UnsetCooldownsSentRawWhenItemSetsNothing)
{
    SetSpell(0, 1176, 1800000);
    SetItem(-1, 0, -1);

    QueryCooldowns q = Query();
    ASSERT_TRUE(q.Found);
    EXPECT_EQ(q.Cooldown, -1);
    EXPECT_EQ(q.CategoryId, 0u);
    EXPECT_EQ(q.CategoryCooldown, -1);
}

TEST_F(ItemQueryCooldownTest, ItemValuesAsStoredWhenItemSetsACooldown)
{
    SetSpell(0, 100, 120000);
    SetItem(3600000, 0, 180000);

    QueryCooldowns q = Query();
    ASSERT_TRUE(q.Found);
    EXPECT_EQ(q.Cooldown, 3600000);
    EXPECT_EQ(q.CategoryId, 0u);
    EXPECT_EQ(q.CategoryCooldown, 180000);
}

// The item query sends the item's raw fields even for non-on-use spells; SpellHistory still uses the spell's category
TEST_F(ItemQueryCooldownTest, EquipSpellSendsRawItemValuesWhenBothCooldownsUnset)
{
    SetSpell(1500, 11, 2000);
    SetItem(-1, 1141, -1);
    _item.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_EQUIP;

    QueryCooldowns q = Query();
    ASSERT_TRUE(q.Found);
    EXPECT_EQ(q.Cooldown, -1);
    EXPECT_EQ(q.CategoryId, 1141u);
    EXPECT_EQ(q.CategoryCooldown, -1);

    uint32 categoryId = 0;
    SpellHistory::GetCooldownDurations(_spell, TEST_ITEM_ID, nullptr, &categoryId, nullptr);
    EXPECT_EQ(categoryId, 11u);
}
