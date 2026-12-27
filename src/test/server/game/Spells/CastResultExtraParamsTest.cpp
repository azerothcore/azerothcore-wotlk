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
#include "DBCfmt.h"
#include "DBCStores.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellScript.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 TOTEM_SPELL_ID          = 58856;
    constexpr uint32 TOTEM_CAT_SPELL_ID      = 12584;
    constexpr uint32 HEALTHSTONE_SPELL_ID    = 47878;
    constexpr uint32 SOULWELL_SPELL_ID       = 58890;
    constexpr uint32 DRAGONS_EYE_SPELL_ID    = 56049;

    constexpr uint32 TOTEM_ITEM_A            = 99401;
    constexpr uint32 TOTEM_ITEM_B            = 99402;
    constexpr uint32 HAMMER_ITEM_ID          = 99403;
    constexpr uint32 SPANNER_ITEM_ID         = 99404;
    constexpr uint32 FILLER_ITEM_ID          = 99405;
    constexpr uint32 HEALTHSTONE_ITEM_ID     = 99406;
    constexpr uint32 DRAGONS_EYE_ITEM_ID     = 99407;
    constexpr uint32 MAX_TEST_ITEM_ID        = DRAGONS_EYE_ITEM_ID;

    constexpr uint32 LIMIT_CAT_JEWELERS_GEMS = 2;
    constexpr uint32 LIMIT_CAT_HEALTHSTONE   = 3;

    struct CastFailedPacket
    {
        uint8 CastCount = 0;
        uint32 SpellId = 0;
        uint8 Reason = 0;
        std::vector<uint32> Args;
        bool ReadToEnd = false;
    };

    struct EquipErrorPacket
    {
        uint8 Code = 0;
        ObjectGuid ItemGuid;
        ObjectGuid OtherItemGuid;
        uint8 BagSubClass = 0;
    };

    CastFailedPacket ReadCastFailed(WorldPacket packet)
    {
        CastFailedPacket failed;
        packet >> failed.CastCount;
        packet >> failed.SpellId;
        packet >> failed.Reason;
        while (packet.size() - packet.rpos() >= sizeof(uint32))
            failed.Args.push_back(packet.read<uint32>());

        failed.ReadToEnd = packet.rpos() == packet.size();
        return failed;
    }

    EquipErrorPacket ReadEquipError(WorldPacket packet)
    {
        EquipErrorPacket err;
        packet >> err.Code;
        if (err.Code != EQUIP_ERR_OK)
            packet >> err.ItemGuid >> err.OtherItemGuid >> err.BagSubClass;

        return err;
    }

    class CastResultPacketCapture : public ServerScript
    {
    public:
        CastResultPacketCapture() : ServerScript("CastResultPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            if (packet.GetOpcode() == SMSG_CAST_FAILED)
                CastFailed.push_back(packet);
            else if (packet.GetOpcode() == SMSG_INVENTORY_CHANGE_FAILURE)
                EquipErrors.push_back(packet);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new CastResultPacketCapture();
        }

        static void Clear()
        {
            CastFailed.clear();
            EquipErrors.clear();
        }

        inline static CastResultPacketCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<WorldPacket> CastFailed;
        inline static std::vector<WorldPacket> EquipErrors;
    };

    // Refuses the cast because of an item limit category
    class ItemLimitScript : public SpellScript
    {
        PrepareSpellScript(ItemLimitScript);

    public:
        explicit ItemLimitScript(uint32 limitCategory) : _limitCategory(limitCategory) { }

    private:
        SpellCastResult CheckCast()
        {
            SetCastResultParam(_limitCategory);
            return SPELL_FAILED_TOO_MANY_OF_ITEM;
        }

        void Register() override
        {
            OnCheckCast += SpellCheckCastFn(ItemLimitScript::CheckCast);
        }

        uint32 _limitCategory;
    };

    class ScriptedSpell : public Spell
    {
    public:
        ScriptedSpell(Unit* caster, SpellInfo const* info) : Spell(caster, info, TRIGGERED_NONE)
        {
            LoadScripts();
        }

        void AddScript(SpellScript* script)
        {
            script->_Init(&_scriptName, GetSpellInfo()->Id);
            script->_Load(this);
            script->Register();
            m_loadedScripts.push_back(script);
        }

    private:
        std::string _scriptName = "ItemLimitScript";
    };

    class CastResultExtraParamsTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            CastResultPacketCapture::EnsureRegistered();

            _totemA = MakeTemplate(TOTEM_ITEM_A, 1, 0, 0);
            _totemB = MakeTemplate(TOTEM_ITEM_B, 1, 0, 0);
            _hammer = MakeTemplate(HAMMER_ITEM_ID, 1, TC_BLACKSMITH_HAMMER, 0);
            _spanner = MakeTemplate(SPANNER_ITEM_ID, 1, TC_ARCLIGHT_SPANNER, 0);
            _filler = MakeTemplate(FILLER_ITEM_ID, 1, 0, 0);
            _healthstone = MakeTemplate(HEALTHSTONE_ITEM_ID, 1, 0, LIMIT_CAT_HEALTHSTONE);
            _dragonsEye = MakeTemplate(DRAGONS_EYE_ITEM_ID, 1, 0, LIMIT_CAT_JEWELERS_GEMS);

            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            _oldTemplateSize = templates->size();
            if (templates->size() <= MAX_TEST_ITEM_ID)
                templates->resize(MAX_TEST_ITEM_ID + 1, nullptr);

            (*templates)[TOTEM_ITEM_A] = &_totemA;
            (*templates)[TOTEM_ITEM_B] = &_totemB;
            (*templates)[HAMMER_ITEM_ID] = &_hammer;
            (*templates)[SPANNER_ITEM_ID] = &_spanner;
            (*templates)[FILLER_ITEM_ID] = &_filler;
            (*templates)[HEALTHSTONE_ITEM_ID] = &_healthstone;
            (*templates)[DRAGONS_EYE_ITEM_ID] = &_dragonsEye;

            Caster = CreateTestPlayer(9601, "CastResulter");
            Caster->SetLevel(80);

            CastResultPacketCapture::Clear();
            CastResultPacketCapture::Capturing = true;
        }

        void TearDown() override
        {
            CastResultPacketCapture::Capturing = false;
            CastResultPacketCapture::Clear();

            Caster->InterruptNonMeleeSpells(true);
            Caster->m_Events.KillAllEvents(true);
            ClearItems();

            for (uint32 id : _totemCategories)
                sTotemCategoryStore.SetEntry(id, nullptr);

            for (uint32 id : _limitCategories)
                sItemLimitCategoryStore.SetEntry(id, nullptr);

            IntegrationTestFixture::TearDown();

            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            for (uint32 id = TOTEM_ITEM_A; id <= MAX_TEST_ITEM_ID; ++id)
                (*templates)[id] = nullptr;

            templates->resize(_oldTemplateSize);
        }

        static ItemTemplate MakeTemplate(uint32 entry, uint32 stackable, uint32 totemCategory, uint32 limitCategory)
        {
            ItemTemplate tmpl{};
            tmpl.ItemId = entry;
            tmpl.Class = ITEM_CLASS_MISC;
            tmpl.Stackable = stackable;
            tmpl.TotemCategory = totemCategory;
            tmpl.ItemLimitCategory = limitCategory;
            return tmpl;
        }

        // Loads real TotemCategory.dbc and ItemLimitCategory.dbc entries from AC_DATA_DIR (set in CI).
        bool LoadClientDbcs(std::string& reason)
        {
            char const* dataDir = std::getenv("AC_DATA_DIR");
            if (!dataDir)
            {
                reason = "AC_DATA_DIR is not set";
                return false;
            }

            if (!sTotemCategoryStore.LookupEntry(TC_BLACKSMITH_HAMMER) ||
                !sTotemCategoryStore.LookupEntry(TC_ARCLIGHT_SPANNER))
            {
                DBCStorage<TotemCategoryEntry> tcStore(TotemCategoryEntryfmt);
                std::string const tcFile = std::string(dataDir) + "/dbc/TotemCategory.dbc";
                if (!tcStore.Load(tcFile.c_str()))
                {
                    reason = "no client data: " + tcFile;
                    return false;
                }

                for (uint32 id : { TC_BLACKSMITH_HAMMER, TC_ARCLIGHT_SPANNER })
                {
                    TotemCategoryEntry const* row = tcStore.LookupEntry(id);
                    if (!row)
                    {
                        reason = "missing TotemCategory.dbc entry";
                        return false;
                    }

                    sTotemCategoryStore.SetEntry(id, new TotemCategoryEntry(*row));
                    _totemCategories.push_back(id);
                }
            }

            if (!sItemLimitCategoryStore.LookupEntry(LIMIT_CAT_JEWELERS_GEMS) ||
                !sItemLimitCategoryStore.LookupEntry(LIMIT_CAT_HEALTHSTONE))
            {
                DBCStorage<ItemLimitCategoryEntry> ilcStore(ItemLimitCategoryEntryfmt);
                std::string const ilcFile = std::string(dataDir) + "/dbc/ItemLimitCategory.dbc";
                if (!ilcStore.Load(ilcFile.c_str()))
                {
                    reason = "no client data: " + ilcFile;
                    return false;
                }

                for (uint32 id : { LIMIT_CAT_JEWELERS_GEMS, LIMIT_CAT_HEALTHSTONE })
                {
                    ItemLimitCategoryEntry const* row = ilcStore.LookupEntry(id);
                    if (!row)
                    {
                        reason = "missing ItemLimitCategory.dbc entry";
                        return false;
                    }

                    sItemLimitCategoryStore.SetEntry(id, new ItemLimitCategoryEntry(*row));
                    _limitCategories.push_back(id);
                }
            }

            return true;
        }

        Item* PlaceItem(uint8 slot, uint32 entry, uint32 count = 1)
        {
            auto item = std::make_unique<Item>();
            EXPECT_TRUE(item->Create(_nextItemGuid++, entry, Caster));
            item->SetCount(count);
            Caster->VisualizeItem(slot, item.get());
            Item* raw = item.get();
            _placedSlots.push_back(slot);
            _items.push_back(std::move(item));
            return raw;
        }

        void FillBackpack()
        {
            for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
                PlaceItem(slot, FILLER_ITEM_ID, 1);
        }

        void ClearItems()
        {
            for (uint8 slot : _placedSlots)
                Caster->RemoveItem(INVENTORY_SLOT_BAG_0, slot, false);

            _placedSlots.clear();
            _items.clear();
        }

        SpellCastResult PrepareSelfCast(SpellInfo const* info)
        {
            SpellCastTargets targets;
            targets.SetUnitTarget(Caster);
            auto* spell = new Spell(Caster, info, TRIGGERED_NONE);
            SpellCastResult res = spell->prepare(&targets);
            Caster->m_Events.Update(1);
            return res;
        }

        TestPlayer* Caster = nullptr;

    private:
        ItemTemplate _totemA{};
        ItemTemplate _totemB{};
        ItemTemplate _hammer{};
        ItemTemplate _spanner{};
        ItemTemplate _filler{};
        ItemTemplate _healthstone{};
        ItemTemplate _dragonsEye{};
        size_t _oldTemplateSize = 0;
        uint32 _nextItemGuid = 100;
        std::vector<uint8> _placedSlots;
        std::vector<uint32> _totemCategories;
        std::vector<uint32> _limitCategories;
        std::vector<std::unique_ptr<Item>> _items;
    };
}

// Missing the second required totem item: SMSG_CAST_FAILED must carry only that single missing item ID.
// cppcheck-suppress syntaxError
TEST_F(CastResultExtraParamsTest, MissingSecondTotemSendsOnlyMissingItem)
{
    std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
        .WithId(TOTEM_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();
    info->Totem = { TOTEM_ITEM_A, TOTEM_ITEM_B };

    PlaceItem(INVENTORY_SLOT_ITEM_START, TOTEM_ITEM_A);

    EXPECT_EQ(PrepareSelfCast(info.get()), SPELL_FAILED_TOTEMS);
    ASSERT_EQ(CastResultPacketCapture::CastFailed.size(), 1u);

    CastFailedPacket failed = ReadCastFailed(CastResultPacketCapture::CastFailed.front());
    EXPECT_EQ(failed.SpellId, TOTEM_SPELL_ID);
    EXPECT_EQ(failed.Reason, uint8(SPELL_FAILED_TOTEMS));
    ASSERT_EQ(failed.Args.size(), 1u);
    EXPECT_EQ(failed.Args[0], TOTEM_ITEM_B);
    EXPECT_TRUE(failed.ReadToEnd);
}

// Missing the second required TotemCategory: SMSG_CAST_FAILED must carry only that single missing category ID.
TEST_F(CastResultExtraParamsTest, MissingSecondTotemCategorySendsOnlyMissingCategory)
{
    std::string skipReason;
    if (!LoadClientDbcs(skipReason))
        GTEST_SKIP() << skipReason;

    std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
        .WithId(TOTEM_CAT_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();
    info->TotemCategory = { TC_BLACKSMITH_HAMMER, TC_ARCLIGHT_SPANNER };

    PlaceItem(INVENTORY_SLOT_ITEM_START, HAMMER_ITEM_ID);

    EXPECT_EQ(PrepareSelfCast(info.get()), SPELL_FAILED_TOTEM_CATEGORY);
    ASSERT_EQ(CastResultPacketCapture::CastFailed.size(), 1u);

    CastFailedPacket failed = ReadCastFailed(CastResultPacketCapture::CastFailed.front());
    EXPECT_EQ(failed.SpellId, TOTEM_CAT_SPELL_ID);
    EXPECT_EQ(failed.Reason, uint8(SPELL_FAILED_TOTEM_CATEGORY));
    ASSERT_EQ(failed.Args.size(), 1u);
    EXPECT_EQ(failed.Args[0], TC_ARCLIGHT_SPANNER);
    EXPECT_TRUE(failed.ReadToEnd);
}

// The caster has both tools, for example when a vellum can't be enchanted: the first one is sent.
TEST_F(CastResultExtraParamsTest, OwningBothToolsSendsTheFirst)
{
    std::string skipReason;
    if (!LoadClientDbcs(skipReason))
        GTEST_SKIP() << skipReason;

    std::unique_ptr<SpellInfo> bothOwnedSpell = SpellInfoBuilder()
        .WithId(TOTEM_CAT_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();
    bothOwnedSpell->TotemCategory = { TC_BLACKSMITH_HAMMER, TC_ARCLIGHT_SPANNER };

    PlaceItem(INVENTORY_SLOT_ITEM_START, HAMMER_ITEM_ID);
    PlaceItem(INVENTORY_SLOT_ITEM_START + 1, SPANNER_ITEM_ID);

    WorldPacket ownedPkt(SMSG_CAST_FAILED, 10);
    Spell::WriteCastResultInfo(ownedPkt, Caster, bothOwnedSpell.get(), 1, SPELL_FAILED_TOTEM_CATEGORY,
        SPELL_CUSTOM_ERROR_NONE);
    CastFailedPacket owned = ReadCastFailed(ownedPkt);
    ASSERT_EQ(owned.Args.size(), 1u);
    EXPECT_EQ(owned.Args[0], TC_BLACKSMITH_HAMMER);
    EXPECT_TRUE(owned.ReadToEnd);
}

// Script-created item spells (EffectItemType == 0, like Create Healthstone) must send param1 as the ItemLimitCategory.
TEST_F(CastResultExtraParamsTest, TooManyOfItemWritesLimitCategoryFromParam1)
{
    std::string skipReason;
    if (!LoadClientDbcs(skipReason))
        GTEST_SKIP() << skipReason;

    ItemLimitCategoryEntry const* healthstoneLimit = sItemLimitCategoryStore.LookupEntry(LIMIT_CAT_HEALTHSTONE);
    ASSERT_NE(healthstoneLimit, nullptr);
    EXPECT_EQ(healthstoneLimit->maxCount, 1u);
    EXPECT_EQ(healthstoneLimit->mode, uint32(ITEM_LIMIT_CATEGORY_MODE_HAVE));

    std::unique_ptr<SpellInfo> scriptSpell = SpellInfoBuilder()
        .WithId(HEALTHSTONE_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT)
        .BuildUnique();
    ASSERT_EQ(scriptSpell->Effects[EFFECT_0].ItemType, 0u);

    uint32 limitCategory = LIMIT_CAT_HEALTHSTONE;
    WorldPacket pkt(SMSG_CAST_FAILED, 10);
    Spell::WriteCastResultInfo(pkt, Caster, scriptSpell.get(), 1, SPELL_FAILED_TOO_MANY_OF_ITEM,
        SPELL_CUSTOM_ERROR_NONE, &limitCategory);

    CastFailedPacket failed = ReadCastFailed(pkt);
    EXPECT_EQ(failed.SpellId, HEALTHSTONE_SPELL_ID);
    EXPECT_EQ(failed.Reason, uint8(SPELL_FAILED_TOO_MANY_OF_ITEM));
    ASSERT_EQ(failed.Args.size(), 1u);
    EXPECT_EQ(failed.Args[0], LIMIT_CAT_HEALTHSTONE);
    EXPECT_TRUE(failed.ReadToEnd);
}

// Spell::CheckItems limit-category branch: full bags with 0 items must report EQUIP_ERR_INVENTORY_FULL, not too-many.
TEST_F(CastResultExtraParamsTest, CheckItemsLimitCategoryFullBagsSendsInventoryFull)
{
    std::string skipReason;
    if (!LoadClientDbcs(skipReason))
        GTEST_SKIP() << skipReason;

    std::unique_ptr<SpellInfo> dragonsEyeSpell = SpellInfoBuilder()
        .WithId(DRAGONS_EYE_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_CREATE_ITEM)
        .BuildUnique();
    dragonsEyeSpell->Effects[EFFECT_0].ItemType = DRAGONS_EYE_ITEM_ID;

    std::unique_ptr<SpellInfo> healthstoneCreateSpell = SpellInfoBuilder()
        .WithId(SOULWELL_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_CREATE_ITEM)
        .BuildUnique();
    healthstoneCreateSpell->Effects[EFFECT_0].ItemType = HEALTHSTONE_ITEM_ID;

    FillBackpack();

    // EQUIP-mode limit category (Jeweler's Gems) with 0 gems carried and full bags
    EXPECT_EQ(PrepareSelfCast(dragonsEyeSpell.get()), SPELL_FAILED_DONT_REPORT);
    ASSERT_EQ(CastResultPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ReadEquipError(CastResultPacketCapture::EquipErrors.front()).Code, uint8(EQUIP_ERR_INVENTORY_FULL));
    ASSERT_EQ(CastResultPacketCapture::CastFailed.size(), 1u);
    EXPECT_EQ(ReadCastFailed(CastResultPacketCapture::CastFailed.front()).Reason, uint8(SPELL_FAILED_DONT_REPORT));

    CastResultPacketCapture::Clear();

    // HAVE-mode limit category (Healthstone) with 0 stones carried and full bags
    EXPECT_EQ(PrepareSelfCast(healthstoneCreateSpell.get()), SPELL_FAILED_DONT_REPORT);
    ASSERT_EQ(CastResultPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ReadEquipError(CastResultPacketCapture::EquipErrors.front()).Code, uint8(EQUIP_ERR_INVENTORY_FULL));
    ASSERT_EQ(CastResultPacketCapture::CastFailed.size(), 1u);
    EXPECT_EQ(ReadCastFailed(CastResultPacketCapture::CastFailed.front()).Reason, uint8(SPELL_FAILED_DONT_REPORT));

    // A Healthstone already in the bank still fails with SPELL_FAILED_TOO_MANY_OF_ITEM and limit category 3
    CastResultPacketCapture::Clear();
    PlaceItem(BANK_SLOT_ITEM_START, HEALTHSTONE_ITEM_ID);
    EXPECT_EQ(PrepareSelfCast(healthstoneCreateSpell.get()), SPELL_FAILED_TOO_MANY_OF_ITEM);
    EXPECT_TRUE(CastResultPacketCapture::EquipErrors.empty());
    ASSERT_EQ(CastResultPacketCapture::CastFailed.size(), 1u);
    CastFailedPacket bankFailed = ReadCastFailed(CastResultPacketCapture::CastFailed.front());
    EXPECT_EQ(bankFailed.Reason, uint8(SPELL_FAILED_TOO_MANY_OF_ITEM));
    ASSERT_EQ(bankFailed.Args.size(), 1u);
    EXPECT_EQ(bankFailed.Args[0], LIMIT_CAT_HEALTHSTONE);
}

// Two scripts refuse the cast: the reason and the extra value both come from the first one.
TEST_F(CastResultExtraParamsTest, FirstFailingScriptKeepsItsParam)
{
    std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
        .WithId(HEALTHSTONE_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();

    auto* spell = new ScriptedSpell(Caster, info.get());
    spell->AddScript(new ItemLimitScript(LIMIT_CAT_HEALTHSTONE));
    spell->AddScript(new ItemLimitScript(LIMIT_CAT_JEWELERS_GEMS));

    SpellCastTargets targets;
    targets.SetUnitTarget(Caster);
    EXPECT_EQ(spell->prepare(&targets), SPELL_FAILED_TOO_MANY_OF_ITEM);
    Caster->m_Events.Update(1);

    ASSERT_EQ(CastResultPacketCapture::CastFailed.size(), 1u);
    CastFailedPacket failed = ReadCastFailed(CastResultPacketCapture::CastFailed.front());
    ASSERT_EQ(failed.Args.size(), 1u);
    EXPECT_EQ(failed.Args[0], LIMIT_CAT_HEALTHSTONE);
}
