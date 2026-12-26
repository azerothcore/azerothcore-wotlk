/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Field.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QueryResult.h"
#include "SharedDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <array>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>
#include <vector>

extern SkillRaceClassInfoMap SkillRaceClassInfoBySkill;

namespace
{
constexpr uint32 ENCHANT_RING_STAMINA = 3791; // +30 Stamina, requires Enchanting 400
constexpr uint32 ENCHANT_INVALID_ID = 999999;

constexpr uint32 SPELL_ARCANE_AFFINITY = 28877; // +10 Enchanting (SPELL_AURA_MOD_SKILL_TALENT)
constexpr uint32 SPELL_FISHING_GRAND_MASTER = 51294;
constexpr uint32 SPELL_FISHING_APPRENTICE_HIGH_ID = 62734;

constexpr uint32 ITEM_TEST_RING = 900701;
constexpr uint32 ITEM_TEST_WEAPON = 900702;
constexpr std::array<uint32, 2> TEST_ITEM_IDS = { ITEM_TEST_RING, ITEM_TEST_WEAPON };

constexpr std::array<uint32, 8> TEST_SKILL_IDS =
{
    SKILL_ENCHANTING,
    SKILL_TAILORING,
    SKILL_ALCHEMY,
    SKILL_FIRST_AID,
    SKILL_COOKING,
    SKILL_FISHING,
    SKILL_LANG_COMMON,
    SKILL_LANG_ORCISH
};

ItemTemplate MakeRingTemplate(uint32 entry)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_ARMOR;
    tmpl.SubClass = ITEM_SUBCLASS_ARMOR_MISC;
    tmpl.InventoryType = INVTYPE_FINGER;
    tmpl.Quality = ITEM_QUALITY_EPIC;
    tmpl.Stackable = 1;
    tmpl.BuyCount = 1;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.MaxDurability = 100;
    return tmpl;
}

ItemTemplate MakeWeaponTemplate(uint32 entry)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_WEAPON;
    tmpl.SubClass = ITEM_SUBCLASS_WEAPON_MISC;
    tmpl.InventoryType = INVTYPE_2HWEAPON;
    tmpl.Quality = ITEM_QUALITY_EPIC;
    tmpl.Stackable = 1;
    tmpl.BuyCount = 1;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.MaxDurability = 100;
    tmpl.Delay = 2000;
    return tmpl;
}

class TestField : public Field
{
public:
    void SetUInt16(uint16 const* ptr, QueryResultFieldMetadata const* fieldMeta)
    {
        SetMetadata(fieldMeta);
        SetByteValue(reinterpret_cast<char const*>(ptr), sizeof(uint16));
    }
};

struct SkillDbRow
{
    uint16 Skill;
    uint16 Value;
    uint16 Max;
};

class InMemorySkillResultSet : public PreparedResultSet
{
public:
    explicit InMemorySkillResultSet(std::vector<SkillDbRow> rows)
        : PreparedResultSet(nullptr, nullptr, 0, 0), _storage(std::move(rows))
    {
        m_fieldCount = 3;
        m_rowCount = _storage.size();
        m_rowPosition = 0;
        m_fieldMetadata.resize(3);
        for (uint32 c = 0; c < 3; ++c)
        {
            m_fieldMetadata[c].Index = c;
            m_fieldMetadata[c].Type = DatabaseFieldTypes::Int16;
            m_fieldMetadata[c].TypeName = "SMALLINT";
        }
        m_rows.resize(_storage.size() * 3);
        for (std::size_t i = 0; i < _storage.size(); ++i)
        {
            static_cast<TestField&>(m_rows[i * 3 + 0]).SetUInt16(&_storage[i].Skill, &m_fieldMetadata[0]);
            static_cast<TestField&>(m_rows[i * 3 + 1]).SetUInt16(&_storage[i].Value, &m_fieldMetadata[1]);
            static_cast<TestField&>(m_rows[i * 3 + 2]).SetUInt16(&_storage[i].Max, &m_fieldMetadata[2]);
        }
    }

private:
    std::vector<SkillDbRow> _storage;
};

class SkillTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void LoadSkillsForTest(PreparedQueryResult result)
    {
        _LoadSkills(std::move(result));
    }

    void AddSpellForTest(uint32 spellId)
    {
        _addSpell(spellId, SPEC_MASK_ALL, false, false, false);
    }
};

class PlayerSkillsAndEnchantsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            GTEST_SKIP() << "AC_DATA_DIR is not set";

        std::string const dbcDir = std::string(dataDir) + "/dbc/";
        if (!_skillLines.Load((dbcDir + "SkillLine.dbc").c_str())
            || !_skillTiers.Load((dbcDir + "SkillTiers.dbc").c_str())
            || !_skillRaceClassInfo.Load((dbcDir + "SkillRaceClassInfo.dbc").c_str())
            || !_spellItemEnchants.Load((dbcDir + "SpellItemEnchantment.dbc").c_str())
            || !_spells.Load((dbcDir + "Spell.dbc").c_str()))
            GTEST_SKIP() << "no client data in " << dbcDir;

        for (uint32 skillId : TEST_SKILL_IDS)
        {
            SkillLineEntry const* entry = _skillLines.LookupEntry(skillId);
            ASSERT_NE(entry, nullptr) << "missing SkillLine.dbc row " << skillId;
            if (!sSkillLineStore.LookupEntry(skillId))
            {
                sSkillLineStore.SetEntry(skillId, new SkillLineEntry(*entry));
                _loadedSkillLines.push_back(skillId);
            }
        }

        for (SkillTiersEntry const* tier : _skillTiers)
        {
            if (tier && !sSkillTiersStore.LookupEntry(tier->ID))
            {
                sSkillTiersStore.SetEntry(tier->ID, new SkillTiersEntry(*tier));
                _loadedSkillTiers.push_back(tier->ID);
            }
        }

        _savedRaceClassInfo = SkillRaceClassInfoBySkill;
        _storesChanged = true;
        SkillRaceClassInfoBySkill.clear();
        for (SkillRaceClassInfoEntry const* rc : _skillRaceClassInfo)
        {
            if (rc && sSkillLineStore.LookupEntry(rc->SkillID))
                SkillRaceClassInfoBySkill.emplace(rc->SkillID, rc);
        }

        if (SpellItemEnchantmentEntry const* ringEnch = _spellItemEnchants.LookupEntry(ENCHANT_RING_STAMINA))
        {
            if (!sSpellItemEnchantmentStore.LookupEntry(ENCHANT_RING_STAMINA))
            {
                sSpellItemEnchantmentStore.SetEntry(ENCHANT_RING_STAMINA, new SpellItemEnchantmentEntry(*ringEnch));
                _loadedEnchants.push_back(ENCHANT_RING_STAMINA);
            }
        }

        for (uint32 spellId : { SPELL_ARCANE_AFFINITY, SPELL_FISHING_GRAND_MASTER, SPELL_FISHING_APPRENTICE_HIGH_ID })
        {
            SpellEntry const* se = _spells.LookupEntry(spellId);
            ASSERT_NE(se, nullptr) << "missing Spell.dbc row " << spellId;
            if (!sSpellStore.LookupEntry(spellId))
            {
                auto* copy = new SpellEntry(*se);
                sSpellStore.SetEntry(spellId, copy);
                sSpellMgr->SetSpellInfoForTest(spellId, new SpellInfo(copy));
                _loadedSpells.push_back(spellId);
            }
        }

        sSpellMgr->LoadSpellLearnSkills();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        _templatesChanged = true;
        uint32 maxItemId = 0;
        for (uint32 id : TEST_ITEM_IDS)
            if (id > maxItemId)
                maxItemId = id;

        if (templates->size() <= maxItemId)
            templates->resize(maxItemId + 1, nullptr);

        _ringTemplate = MakeRingTemplate(ITEM_TEST_RING);
        _weaponTemplate = MakeWeaponTemplate(ITEM_TEST_WEAPON);

        for (std::size_t i = 0; i < TEST_ITEM_IDS.size(); ++i)
            _savedTemplates[i] = (*templates)[TEST_ITEM_IDS[i]];

        (*templates)[ITEM_TEST_RING] = &_ringTemplate;
        (*templates)[ITEM_TEST_WEAPON] = &_weaponTemplate;

        auto* session = new WorldSession(1, "SkillTester", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        _player = new SkillTestPlayer(session);
        _player->ForceInitValues(9801);
        session->SetPlayer(_player);
        _player->SetSession(session);
        _player->SetMap(GetTestMap());
        _player->AddToWorld();
        ObjectAccessor::AddObject<Player>(_player);
        _player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        _player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        _player->SetRaceForTest(RACE_HUMAN);
        _player->SetLevel(80);
        _player->SetCanModifyStats(true);
    }

    void TearDown() override
    {
        if (_player)
        {
            _player->RemoveAllAuras();
            for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            {
                if (_player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    _player->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
            }
            ObjectAccessor::RemoveObject<Player>(_player);
            _player->RemoveFromWorld();
            _player->GetSession()->SetPlayer(nullptr);
            _player = nullptr;
        }

        if (_templatesChanged)
        {
            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            for (std::size_t i = 0; i < TEST_ITEM_IDS.size(); ++i)
                (*templates)[TEST_ITEM_IDS[i]] = _savedTemplates[i];
            templates->resize(_oldTemplateSize);
        }

        for (uint32 spellId : _loadedSpells)
        {
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);
            sSpellStore.SetEntry(spellId, nullptr);
        }
        _loadedSpells.clear();

        if (_storesChanged)
            sSpellMgr->LoadSpellLearnSkills();

        for (uint32 enchId : _loadedEnchants)
            sSpellItemEnchantmentStore.SetEntry(enchId, nullptr);
        _loadedEnchants.clear();

        if (_storesChanged)
            SkillRaceClassInfoBySkill = std::move(_savedRaceClassInfo);

        for (uint32 tierId : _loadedSkillTiers)
            sSkillTiersStore.SetEntry(tierId, nullptr);
        _loadedSkillTiers.clear();

        for (uint32 skillId : _loadedSkillLines)
            sSkillLineStore.SetEntry(skillId, nullptr);
        _loadedSkillLines.clear();

        IntegrationTestFixture::TearDown();
    }

    Item* EquipItemWithEnchant(uint32 entry, uint8 equipSlot, uint32 enchantId)
    {
        Item* item = Item::CreateItem(entry, 1, _player);
        EXPECT_NE(item, nullptr);
        if (!item)
            return nullptr;

        if (enchantId)
            item->SetUInt32Value(
                ITEM_FIELD_ENCHANTMENT_1_1 + PERM_ENCHANTMENT_SLOT * MAX_ENCHANTMENT_OFFSET + ENCHANTMENT_ID_OFFSET,
                enchantId);

        uint16 dest = 0;
        InventoryResult res = _player->CanEquipItem(equipSlot, dest, item, false);
        EXPECT_EQ(res, EQUIP_ERR_OK);
        if (res != EQUIP_ERR_OK)
        {
            delete item;
            return nullptr;
        }

        return _player->EquipItem(dest, item, true);
    }

    float GetStaminaTotalMod() const
    {
        return _player->GetFlatModifierValue(UNIT_MOD_STAT_STAMINA, TOTAL_VALUE);
    }

    SkillTestPlayer* _player = nullptr;

private:
    DBCStorage<SkillLineEntry> _skillLines{ SkillLinefmt };
    DBCStorage<SkillTiersEntry> _skillTiers{ SkillTiersfmt };
    DBCStorage<SkillRaceClassInfoEntry> _skillRaceClassInfo{ SkillRaceClassInfofmt };
    DBCStorage<SpellItemEnchantmentEntry> _spellItemEnchants{ SpellItemEnchantmentfmt };
    DBCStorage<SpellEntry> _spells{ SpellEntryfmt };

    SkillRaceClassInfoMap _savedRaceClassInfo;
    std::vector<uint32> _loadedSkillLines;
    std::vector<uint32> _loadedSkillTiers;
    std::vector<uint32> _loadedEnchants;
    std::vector<uint32> _loadedSpells;

    ItemTemplate _ringTemplate{};
    ItemTemplate _weaponTemplate{};
    std::array<ItemTemplate*, TEST_ITEM_IDS.size()> _savedTemplates{};
    std::size_t _oldTemplateSize = 0;
    bool _templatesChanged = false;
    bool _storesChanged = false;
};
} // namespace

// Effective skill (pure + permanent bonus) activates ring enchant at 390+10=400,
// does not double-apply at 400+10=410, and removes cleanly on unequip.
TEST_F(PlayerSkillsAndEnchantsTest, EffectiveSkillActivatesOnceAcrossThresholdAndUnequipsCleanly)
{
    _player->SetSkill(SKILL_ENCHANTING, 6, 389, 450);
    _player->ModifySkillBonus(SKILL_ENCHANTING, 10, true);
    ASSERT_EQ(_player->GetSkillValue(SKILL_ENCHANTING), 399u);

    Item* ring = EquipItemWithEnchant(ITEM_TEST_RING, EQUIPMENT_SLOT_FINGER1, ENCHANT_RING_STAMINA);
    ASSERT_NE(ring, nullptr);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);

    // Pure 389 -> 390, effective 399 -> 400 via SetSkill: must activate immediately.
    _player->SetSkill(SKILL_ENCHANTING, 6, 390, 450);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 30.0f);

    // Pure 390 -> 400, effective 400 -> 410: must NOT double-apply.
    _player->SetSkill(SKILL_ENCHANTING, 6, 400, 450);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 30.0f);

    // Unequip must remove exactly once, back to 0.
    _player->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1, true);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);

    // Also verify UpdateSkill and UpdateSkillPro cross effective 399 -> 400 cleanly.
    _player->SetSkill(SKILL_ENCHANTING, 6, 389, 450);
    ring = EquipItemWithEnchant(ITEM_TEST_RING, EQUIPMENT_SLOT_FINGER1, ENCHANT_RING_STAMINA);
    ASSERT_NE(ring, nullptr);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);

    ASSERT_TRUE(_player->UpdateSkill(SKILL_ENCHANTING, 1));
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 30.0f);

    _player->SetSkill(SKILL_ENCHANTING, 6, 389, 450);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);

    ASSERT_TRUE(_player->UpdateSkillPro(SKILL_ENCHANTING, 1000, 1));
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 30.0f);

    // Crossing pure 399 -> 400 via UpdateSkill must not double-apply either.
    _player->SetSkill(SKILL_ENCHANTING, 6, 399, 450);
    ASSERT_TRUE(_player->UpdateSkill(SKILL_ENCHANTING, 1));
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 30.0f);
}

// ModifySkillBonus activates/deactivates enchants immediately, and unlearning while
// pure < req <= effective removes the enchant without leaking stats.
TEST_F(PlayerSkillsAndEnchantsTest, ModifySkillBonusAndUnlearnUpdateSkillEnchantments)
{
    _player->SetSkill(SKILL_ENCHANTING, 6, 390, 450);
    Item* ring = EquipItemWithEnchant(ITEM_TEST_RING, EQUIPMENT_SLOT_FINGER1, ENCHANT_RING_STAMINA);
    ASSERT_NE(ring, nullptr);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);

    // Permanent bonus +10 raises effective 390 -> 400.
    _player->ModifySkillBonus(SKILL_ENCHANTING, 10, true);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 30.0f);

    // Losing permanent bonus drops effective 400 -> 390.
    _player->ModifySkillBonus(SKILL_ENCHANTING, -10, true);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);

    // Temporary bonus +10 raises effective 390 -> 400.
    _player->ModifySkillBonus(SKILL_ENCHANTING, 10, false);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 30.0f);

    // Unlearn while pure (390) < 400 <= effective (400): must remove enchant before zeroing skill.
    _player->SetSkill(SKILL_ENCHANTING, 0, 0, 0);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);

    // Unequipping afterward must stay at 0 (no underflow or leak).
    _player->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1, true);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);
}

// Adding a skill while a bonus aura is already present applies the enchant once
// using the post-aura effective skill value.
TEST_F(PlayerSkillsAndEnchantsTest, AddSkillAppliesEnchantAfterBonusAurasOnce)
{
    Item* ring = EquipItemWithEnchant(ITEM_TEST_RING, EQUIPMENT_SLOT_FINGER1, ENCHANT_RING_STAMINA);
    ASSERT_NE(ring, nullptr);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);

    Aura* racial = _player->AddAura(SPELL_ARCANE_AFFINITY, _player);
    ASSERT_NE(racial, nullptr);

    // Add Enchanting at pure 390: Arcane Affinity (+10) makes effective 400.
    _player->SetSkill(SKILL_ENCHANTING, 6, 390, 450);
    EXPECT_EQ(_player->GetSkillValue(SKILL_ENCHANTING), 400u);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 30.0f);

    _player->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1, true);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);
}

// An unknown enchant ID must not abort UpdateSkillEnchantments for later items;
// broken items stay unapplied until repaired; disarmed weapons still update cleanly.
TEST_F(PlayerSkillsAndEnchantsTest, UnknownEnchantDoesNotAbortLoopAndBrokenOrDisarmedItemsStayBalanced)
{
    _player->SetSkill(SKILL_ENCHANTING, 6, 399, 450);

    // Finger 1 has an unknown enchant ID; Finger 2 has a valid req=400 enchant.
    Item* badRing = EquipItemWithEnchant(ITEM_TEST_RING, EQUIPMENT_SLOT_FINGER1, ENCHANT_INVALID_ID);
    Item* goodRing = EquipItemWithEnchant(ITEM_TEST_RING, EQUIPMENT_SLOT_FINGER2, ENCHANT_RING_STAMINA);
    Item* weapon = EquipItemWithEnchant(ITEM_TEST_WEAPON, EQUIPMENT_SLOT_MAINHAND, ENCHANT_RING_STAMINA);
    ASSERT_NE(badRing, nullptr);
    ASSERT_NE(goodRing, nullptr);
    ASSERT_NE(weapon, nullptr);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);

    // Crossing 399 -> 400 must skip the invalid enchant on Finger 1 and activate Finger 2 + MainHand.
    _player->SetSkill(SKILL_ENCHANTING, 6, 400, 450);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 60.0f);

    // Break Finger 2 while active, drop skill while broken, then repair: must not double-remove or re-apply.
    _player->DurabilityPointsLoss(goodRing, 100);
    ASSERT_TRUE(goodRing->IsBroken());
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 30.0f);

    // Disarm MainHand while active, then drop skill below 400: weapon enchant must still be removed once.
    _player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISARMED);
    _player->SetSkill(SKILL_ENCHANTING, 6, 399, 450);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);
    _player->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISARMED);

    // Repair Finger 2 while skill is 399: stays inactive.
    _player->DurabilityPointsLoss(goodRing, -100);
    ASSERT_FALSE(goodRing->IsBroken());
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 0.0f);

    // Break Finger 2 while inactive, raise skill to 400 while broken, then repair: activates once.
    _player->DurabilityPointsLoss(goodRing, 100);
    _player->SetSkill(SKILL_ENCHANTING, 6, 400, 450);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 30.0f); // MainHand only
    _player->DurabilityPointsLoss(goodRing, -100);
    EXPECT_FLOAT_EQ(GetStaminaTotalMod(), 60.0f); // MainHand + repaired Finger 2
}

// _LoadSkills resolves the real tier step (2..6) for Journeyman through Grand Master.
TEST_F(PlayerSkillsAndEnchantsTest, LoadSkillsResolvesTierStepForAllProfessionRanks)
{
    auto result = std::make_shared<InMemorySkillResultSet>(std::vector<SkillDbRow>{
        { SKILL_TAILORING, 150, 150 },
        { SKILL_FIRST_AID, 225, 225 },
        { SKILL_ENCHANTING, 300, 300 },
        { SKILL_COOKING, 375, 375 },
        { SKILL_ALCHEMY, 450, 450 }
    });

    _player->LoadSkillsForTest(result);

    EXPECT_EQ(_player->GetSkillStep(SKILL_TAILORING), 2u);
    EXPECT_EQ(_player->GetSkillStep(SKILL_FIRST_AID), 3u);
    EXPECT_EQ(_player->GetSkillStep(SKILL_ENCHANTING), 4u);
    EXPECT_EQ(_player->GetSkillStep(SKILL_COOKING), 5u);
    EXPECT_EQ(_player->GetSkillStep(SKILL_ALCHEMY), 6u);
}

// Non-native languages (SkillTierID=21, Flags=0xA0) classify as SKILL_RANGE_LANGUAGE
// and load with value=max=300 and step=0 (no broken Unlearn button).
TEST_F(PlayerSkillsAndEnchantsTest, NonNativeLanguageClassifiesAsLanguageAndLoadsWithZeroStep)
{
    SkillRaceClassInfoEntry const* orcishForHuman = GetSkillRaceClassInfo(SKILL_LANG_ORCISH, RACE_HUMAN, CLASS_PRIEST);
    ASSERT_NE(orcishForHuman, nullptr);
    EXPECT_EQ(GetSkillRangeType(orcishForHuman), SKILL_RANGE_LANGUAGE);

    auto result = std::make_shared<InMemorySkillResultSet>(std::vector<SkillDbRow>{
        { SKILL_LANG_ORCISH, 1, 300 }
    });

    _player->LoadSkillsForTest(result);

    EXPECT_EQ(_player->GetPureSkillValue(SKILL_LANG_ORCISH), 300u);
    EXPECT_EQ(_player->GetPureMaxSkillValue(SKILL_LANG_ORCISH), 300u);
    EXPECT_EQ(_player->GetSkillStep(SKILL_LANG_ORCISH), 0u);
}

// _addSpell does not downgrade skill step when a lower rank spell is processed after a higher rank.
TEST_F(PlayerSkillsAndEnchantsTest, AddSpellDoesNotDowngradeSkillStepOnLowerRank)
{
    _player->AddSpellForTest(SPELL_FISHING_GRAND_MASTER);
    ASSERT_EQ(_player->GetSkillStep(SKILL_FISHING), 6u);
    ASSERT_EQ(_player->GetPureMaxSkillValue(SKILL_FISHING), 450u);

    _player->AddSpellForTest(SPELL_FISHING_APPRENTICE_HIGH_ID);

    EXPECT_EQ(_player->GetSkillStep(SKILL_FISHING), 6u);
    EXPECT_EQ(_player->GetPureMaxSkillValue(SKILL_FISHING), 450u);
}
