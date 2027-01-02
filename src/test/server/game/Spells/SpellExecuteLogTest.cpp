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
#include "CreatureData.h"
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "LootStore.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Pet.h"
#include "Player.h"
#include "PlayerDefines.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <array>
#include <cstddef>
#include <cstdlib>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr uint32 SPELL_BIND = 3286;
constexpr uint32 SPELL_BOLD_BLOODSTONE = 53831;
constexpr uint32 SPELL_DARKMOON_CARD_NORTH = 59504;
constexpr uint32 SPELL_NORTHREND_ALCHEMY_RESEARCH = 60893;
constexpr uint32 SPELL_ABYSSAL_SHATTER = 69412;
constexpr uint32 SPELL_SUMMON_IMP = 688;

constexpr uint32 ENTRY_IMP = 416;
constexpr uint32 TEST_DISPLAY_ID = 49;
constexpr uint32 TOTEM_CATEGORY_VIRTUOSO_INKING_SET = 121;

constexpr uint32 ITEM_HEARTHSTONE = 6948;
constexpr uint32 ITEM_INFINITE_DUST = 34054;
constexpr uint32 ITEM_BOLD_BLOODSTONE = 39900;
constexpr uint32 ITEM_DARKMOON_PLACEHOLDER = 44318;
constexpr uint32 ITEM_ACE_OF_NOBLES = 44268;
constexpr uint32 ITEM_POTION_OF_SPEED = 40211;
constexpr uint32 ITEM_ELIXIR_OF_ACCURACY = 44325;

constexpr std::array<uint32, 7> TEST_ITEM_IDS =
{
    ITEM_HEARTHSTONE,
    ITEM_INFINITE_DUST,
    ITEM_BOLD_BLOODSTONE,
    ITEM_DARKMOON_PLACEHOLDER,
    ITEM_ACE_OF_NOBLES,
    ITEM_POTION_OF_SPEED,
    ITEM_ELIXIR_OF_ACCURACY
};

ItemTemplate MakeItemTemplate(uint32 itemId)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = itemId;
    tmpl.Class = ITEM_CLASS_MISC;
    tmpl.Stackable = 20;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    return tmpl;
}

class ExecuteLogPacketCapture : public ServerScript
{
public:
    ExecuteLogPacketCapture() : ServerScript("ExecuteLogPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (Capturing)
            Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ExecuteLogPacketCapture();
    }

    static std::vector<WorldPacket> Get(uint16 opcode)
    {
        std::vector<WorldPacket> found;
        for (WorldPacket const& packet : Sent)
            if (packet.GetOpcode() == opcode)
                found.push_back(packet);

        return found;
    }

    inline static ExecuteLogPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Sent;
};

class CraftSkillCallCounter : public PlayerScript
{
public:
    CraftSkillCallCounter() : PlayerScript("CraftSkillCallCounter", { PLAYERHOOK_ON_UPDATE_CRAFTING_SKILL }) { }

    void OnPlayerUpdateCraftingSkill(Player* player, SkillLineAbilityEntry const* /*skill*/,
        uint32 /*currentSkill*/, uint32& /*gain*/) override
    {
        if (Target && player == Target)
            ++Calls;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CraftSkillCallCounter();
    }

    inline static CraftSkillCallCounter* Instance = nullptr;
    inline static Player* Target = nullptr;
    inline static uint32 Calls = 0;
};

class ScopedCraftDbcData
{
public:
    bool Load(std::initializer_list<uint32> skillIds, std::initializer_list<uint32> spellIds)
    {
        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            return false;

        std::string const dbcDir = std::string(dataDir) + "/dbc/";
        if (!_skillLines.Load((dbcDir + "SkillLine.dbc").c_str())
            || !_skillLineAbilities.Load((dbcDir + "SkillLineAbility.dbc").c_str())
            || !_spells.Load((dbcDir + "Spell.dbc").c_str()))
            return false;

        for (uint32 skillId : skillIds)
        {
            if (SkillLineEntry const* entry = _skillLines.LookupEntry(skillId))
                if (!sSkillLineStore.LookupEntry(skillId))
                {
                    sSkillLineStore.SetEntry(skillId, new SkillLineEntry(*entry));
                    _loadedSkillLines.push_back(skillId);
                }
        }

        for (uint32 spellId : spellIds)
        {
            if (SpellEntry const* se = _spells.LookupEntry(spellId))
                if (!sSpellStore.LookupEntry(spellId))
                {
                    auto* copy = new SpellEntry(*se);
                    sSpellStore.SetEntry(spellId, copy);
                    sSpellMgr->SetSpellInfoForTest(spellId, new SpellInfo(copy));
                    _loadedSpells.push_back(spellId);
                }
        }

        for (SkillLineAbilityEntry const* sla : _skillLineAbilities)
        {
            if (!sla)
                continue;

            bool wanted = false;
            for (uint32 spellId : spellIds)
                if (sla->Spell == spellId)
                    wanted = true;

            if (wanted && !sSkillLineAbilityStore.LookupEntry(sla->ID))
            {
                sSkillLineAbilityStore.SetEntry(sla->ID, new SkillLineAbilityEntry(*sla));
                _loadedAbilities.push_back(sla->ID);
            }
        }

        sSpellMgr->LoadSkillLineAbilityMap();
        return true;
    }

    ~ScopedCraftDbcData()
    {
        for (uint32 abilityId : _loadedAbilities)
            sSkillLineAbilityStore.SetEntry(abilityId, nullptr);

        if (!_loadedAbilities.empty())
            sSpellMgr->LoadSkillLineAbilityMap();

        for (uint32 spellId : _loadedSpells)
        {
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);
            sSpellStore.SetEntry(spellId, nullptr);
        }

        for (uint32 skillId : _loadedSkillLines)
            sSkillLineStore.SetEntry(skillId, nullptr);
    }

private:
    DBCStorage<SkillLineEntry> _skillLines{ SkillLinefmt };
    DBCStorage<SkillLineAbilityEntry> _skillLineAbilities{ SkillLineAbilityfmt };
    DBCStorage<SpellEntry> _spells{ SpellEntryfmt };
    std::vector<uint32> _loadedSkillLines;
    std::vector<uint32> _loadedSpells;
    std::vector<uint32> _loadedAbilities;
};

class ExecuteLogTestPet : public Pet
{
public:
    explicit ExecuteLogTestPet(Player* owner) : Pet(owner, SUMMON_PET) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        SetEntry(tmpl->Entry);
        SetMaxHealth(1000);
        SetHealth(1000);
        SetNativeDisplayId(TEST_DISPLAY_ID);
        SetDisplayId(TEST_DISPLAY_ID);
        SetPhaseMask(1, false);
        GetCharmInfo()->SetPetNumber(guidLow, false);
    }
};
} // namespace

class SpellExecuteLogTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ExecuteLogPacketCapture::EnsureRegistered();
        ExecuteLogPacketCapture::Sent.clear();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();

        uint32 maxItemId = 0;
        for (uint32 itemId : TEST_ITEM_IDS)
            if (itemId > maxItemId)
                maxItemId = itemId;

        if (templates->size() <= maxItemId)
            templates->resize(maxItemId + 1, nullptr);

        for (size_t i = 0; i < TEST_ITEM_IDS.size(); ++i)
        {
            _savedTemplates[i] = (*templates)[TEST_ITEM_IDS[i]];
            _itemTemplates[i] = MakeItemTemplate(TEST_ITEM_IDS[i]);
            (*templates)[TEST_ITEM_IDS[i]] = &_itemTemplates[i];
        }

        if (!sCreatureModelDataStore.LookupEntry(TEST_DISPLAY_ID))
        {
            auto* model = new CreatureModelDataEntry{};
            model->Id = TEST_DISPLAY_ID;
            model->Scale = 1.0f;
            model->CollisionWidth = 1.0f;
            model->CollisionHeight = 2.0f;
            sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, model);
        }

        if (!sCreatureDisplayInfoStore.LookupEntry(TEST_DISPLAY_ID))
        {
            auto* display = new CreatureDisplayInfoEntry{};
            display->Displayid = TEST_DISPLAY_ID;
            display->ModelId = TEST_DISPLAY_ID;
            display->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, display);
        }

        Caster = CreateTestPlayer(1, "Crafter");
        Caster->SetLevel(80);
        Caster->SetNativeDisplayId(TEST_DISPLAY_ID);
        Caster->SetDisplayId(TEST_DISPLAY_ID);
        ExecuteLogPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        ExecuteLogPacketCapture::Capturing = false;
        ExecuteLogPacketCapture::Sent.clear();
        CraftSkillCallCounter::Target = nullptr;
        CraftSkillCallCounter::Calls = 0;

        if (_testPet)
        {
            Caster->SetMinion(_testPet, false);
            GetTestMap()->GetObjectsStore().Remove<Creature>(_testPet->GetGUID());
            _testPet->RemoveFromWorld();
            delete _testPet;
            _testPet = nullptr;
        }

        delete _petTemplate;
        _petTemplate = nullptr;

        for (uint32 lootId : _addedSpellLoots)
        {
            auto it = LootTemplates_Spell._lootTemplates.find(lootId);
            if (it != LootTemplates_Spell._lootTemplates.end())
            {
                delete it->second;
                LootTemplates_Spell._lootTemplates.erase(it);
            }
        }
        _addedSpellLoots.clear();

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (size_t i = 0; i < TEST_ITEM_IDS.size(); ++i)
            (*templates)[TEST_ITEM_IDS[i]] = _savedTemplates[i];

        templates->resize(_oldTemplateSize);
    }

    void AddSpellLoot(uint32 spellId, std::initializer_list<uint32> itemIds)
    {
        auto* lootTemplate = new LootTemplate();
        for (uint32 itemId : itemIds)
        {
            auto* storeItem = new LootStoreItem(itemId, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1);
            lootTemplate->AddEntry(storeItem);
        }

        LootTemplates_Spell._lootTemplates[spellId] = lootTemplate;
        _addedSpellLoots.push_back(spellId);
    }

    ExecuteLogTestPet* AttachSummonedPet(uint32 entry)
    {
        _petTemplate = new CreatureTemplate();
        _petTemplate->Entry = entry;
        _petTemplate->type = CREATURE_TYPE_DEMON;

        _testPet = new ExecuteLogTestPet(Caster);
        _testPet->ForceInitValues(9801, _petTemplate);
        _testPet->SetMap(GetTestMap());
        _testPet->Relocate(Caster->GetPositionX(), Caster->GetPositionY(), Caster->GetPositionZ(), 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_testPet->GetGUID(), _testPet);
        _testPet->AddToWorld();
        Caster->SetMinion(_testPet, true);
        return _testPet;
    }

    void ExpectSingleCreateItemLog(uint32 expectedSpell, uint32 expectedItem)
    {
        std::vector<WorldPacket> packets = ExecuteLogPacketCapture::Get(SMSG_SPELLLOGEXECUTE);
        ASSERT_EQ(packets.size(), 1u);

        ObjectGuid casterGuid;
        uint32 spellId = 0;
        uint32 effectCount = 0;
        uint32 effect = 0;
        uint32 targetCount = 0;
        uint32 itemId = 0;
        packets[0] >> casterGuid.ReadAsPacked() >> spellId >> effectCount >> effect >> targetCount >> itemId;

        EXPECT_EQ(casterGuid, Caster->GetGUID());
        EXPECT_EQ(spellId, expectedSpell);
        EXPECT_EQ(effectCount, 1u);
        EXPECT_EQ(effect, uint32(SPELL_EFFECT_CREATE_ITEM));
        EXPECT_EQ(targetCount, 1u);
        EXPECT_EQ(itemId, expectedItem);
        EXPECT_EQ(packets[0].rpos(), packets[0].size());
    }

    TestPlayer* Caster = nullptr;

private:
    size_t _oldTemplateSize = 0;
    std::array<ItemTemplate, TEST_ITEM_IDS.size()> _itemTemplates{};
    std::array<ItemTemplate*, TEST_ITEM_IDS.size()> _savedTemplates{};
    std::vector<uint32> _addedSpellLoots;
    CreatureTemplate* _petTemplate = nullptr;
    ExecuteLogTestPet* _testPet = nullptr;
};

// Regular CREATE_ITEM_2 recipe (e.g. gem cut) logs SMSG_SPELLLOGEXECUTE with the created item ID
TEST_F(SpellExecuteLogTest, CreateItem2LogsCreatedItem)
{
    std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
        .WithId(SPELL_BOLD_BLOODSTONE)
        .WithEffect(EFFECT_0, SPELL_EFFECT_CREATE_ITEM_2)
        .BuildUnique();
    spellInfo->Effects[EFFECT_0].ItemType = ITEM_BOLD_BLOODSTONE;

    {
        Spell spell(Caster, spellInfo.get(), TRIGGERED_FULL_MASK);
        spell.HandleEffects(Caster, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }

    EXPECT_TRUE(Caster->HasItemCount(ITEM_BOLD_BLOODSTONE, 1));

    std::vector<WorldPacket> packets = ExecuteLogPacketCapture::Get(SMSG_SPELLLOGEXECUTE);
    ASSERT_EQ(packets.size(), 1u);

    ObjectGuid casterGuid;
    uint32 spellId = 0;
    uint32 effectCount = 0;
    uint32 effect = 0;
    uint32 targetCount = 0;
    uint32 itemId = 0;
    packets[0] >> casterGuid.ReadAsPacked() >> spellId >> effectCount >> effect >> targetCount >> itemId;

    EXPECT_EQ(casterGuid, Caster->GetGUID());
    EXPECT_EQ(spellId, SPELL_BOLD_BLOODSTONE);
    EXPECT_EQ(effectCount, 1u);
    EXPECT_EQ(effect, uint32(SPELL_EFFECT_CREATE_ITEM_2));
    EXPECT_EQ(targetCount, 1u);
    EXPECT_EQ(itemId, ITEM_BOLD_BLOODSTONE);
    EXPECT_EQ(packets[0].rpos(), packets[0].size());
}

// Loot-crafting CREATE_ITEM_2 with ItemType == 0 (e.g. research, Abyssal Shatter) logs every created loot item
TEST_F(SpellExecuteLogTest, CreateItem2LogsLootCraftedItems)
{
    AddSpellLoot(SPELL_NORTHREND_ALCHEMY_RESEARCH, { ITEM_POTION_OF_SPEED, ITEM_ELIXIR_OF_ACCURACY });

    std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
        .WithId(SPELL_NORTHREND_ALCHEMY_RESEARCH)
        .WithEffect(EFFECT_0, SPELL_EFFECT_CREATE_ITEM_2)
        .BuildUnique();

    ASSERT_TRUE(spellInfo->IsLootCrafting());

    {
        Spell spell(Caster, spellInfo.get(), TRIGGERED_FULL_MASK);
        spell.HandleEffects(Caster, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }

    EXPECT_TRUE(Caster->HasItemCount(ITEM_POTION_OF_SPEED, 1));
    EXPECT_TRUE(Caster->HasItemCount(ITEM_ELIXIR_OF_ACCURACY, 1));

    std::vector<WorldPacket> packets = ExecuteLogPacketCapture::Get(SMSG_SPELLLOGEXECUTE);
    ASSERT_EQ(packets.size(), 1u);

    ObjectGuid casterGuid;
    uint32 spellId = 0;
    uint32 effectCount = 0;
    uint32 effect = 0;
    uint32 targetCount = 0;
    uint32 item1 = 0;
    uint32 item2 = 0;
    packets[0] >> casterGuid.ReadAsPacked() >> spellId >> effectCount >> effect >> targetCount >> item1 >> item2;

    EXPECT_EQ(casterGuid, Caster->GetGUID());
    EXPECT_EQ(spellId, SPELL_NORTHREND_ALCHEMY_RESEARCH);
    EXPECT_EQ(effectCount, 1u);
    EXPECT_EQ(effect, uint32(SPELL_EFFECT_CREATE_ITEM_2));
    EXPECT_EQ(targetCount, 2u);
    EXPECT_EQ(item1, ITEM_POTION_OF_SPEED);
    EXPECT_EQ(item2, ITEM_ELIXIR_OF_ACCURACY);
    EXPECT_EQ(packets[0].rpos(), packets[0].size());
}

// Fake-item loot-crafting CREATE_ITEM_2 (e.g. Darkmoon Card of the North) logs only the replacement item
TEST_F(SpellExecuteLogTest, CreateItem2LogsReplacementLootItemNotPlaceholder)
{
    AddSpellLoot(SPELL_DARKMOON_CARD_NORTH, { ITEM_ACE_OF_NOBLES });

    std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
        .WithId(SPELL_DARKMOON_CARD_NORTH)
        .WithEffect(EFFECT_0, SPELL_EFFECT_CREATE_ITEM_2)
        .BuildUnique();
    spellInfo->Effects[EFFECT_0].ItemType = ITEM_DARKMOON_PLACEHOLDER;
    spellInfo->TotemCategory[0] = TOTEM_CATEGORY_VIRTUOSO_INKING_SET;

    ASSERT_TRUE(spellInfo->IsLootCrafting());

    {
        Spell spell(Caster, spellInfo.get(), TRIGGERED_FULL_MASK);
        spell.HandleEffects(Caster, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }

    EXPECT_FALSE(Caster->HasItemCount(ITEM_DARKMOON_PLACEHOLDER, 1));
    EXPECT_TRUE(Caster->HasItemCount(ITEM_ACE_OF_NOBLES, 1));

    std::vector<WorldPacket> packets = ExecuteLogPacketCapture::Get(SMSG_SPELLLOGEXECUTE);
    ASSERT_EQ(packets.size(), 1u);

    ObjectGuid casterGuid;
    uint32 spellId = 0;
    uint32 effectCount = 0;
    uint32 effect = 0;
    uint32 targetCount = 0;
    uint32 itemId = 0;
    packets[0] >> casterGuid.ReadAsPacked() >> spellId >> effectCount >> effect >> targetCount >> itemId;

    EXPECT_EQ(casterGuid, Caster->GetGUID());
    EXPECT_EQ(spellId, SPELL_DARKMOON_CARD_NORTH);
    EXPECT_EQ(effectCount, 1u);
    EXPECT_EQ(effect, uint32(SPELL_EFFECT_CREATE_ITEM_2));
    EXPECT_EQ(targetCount, 1u);
    EXPECT_EQ(itemId, ITEM_ACE_OF_NOBLES);
    EXPECT_EQ(packets[0].rpos(), packets[0].size());
}

// SUMMON_PET logs SMSG_SPELLLOGEXECUTE with the summoned pet's packed GUID
TEST_F(SpellExecuteLogTest, SummonPetLogsSummonedPet)
{
    ExecuteLogTestPet* pet = AttachSummonedPet(ENTRY_IMP);
    ASSERT_NE(pet, nullptr);

    std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
        .WithId(SPELL_SUMMON_IMP)
        .WithEffect(EFFECT_0, SPELL_EFFECT_SUMMON_PET)
        .WithEffectMiscValue(EFFECT_0, ENTRY_IMP)
        .BuildUnique();

    {
        Spell spell(Caster, spellInfo.get(), TRIGGERED_FULL_MASK);
        spell.HandleEffects(nullptr, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT);
        spell.SendLogExecute();
    }

    std::vector<WorldPacket> packets = ExecuteLogPacketCapture::Get(SMSG_SPELLLOGEXECUTE);
    ASSERT_EQ(packets.size(), 1u);

    ObjectGuid casterGuid;
    uint32 spellId = 0;
    uint32 effectCount = 0;
    uint32 effect = 0;
    uint32 targetCount = 0;
    ObjectGuid petGuid;
    packets[0] >> casterGuid.ReadAsPacked() >> spellId >> effectCount >> effect >> targetCount
        >> petGuid.ReadAsPacked();

    EXPECT_EQ(casterGuid, Caster->GetGUID());
    EXPECT_EQ(spellId, SPELL_SUMMON_IMP);
    EXPECT_EQ(effectCount, 1u);
    EXPECT_EQ(effect, uint32(SPELL_EFFECT_SUMMON_PET));
    EXPECT_EQ(targetCount, 1u);
    EXPECT_EQ(petGuid, pet->GetGUID());
    EXPECT_EQ(packets[0].rpos(), packets[0].size());
}

// Abyssal Shatter (69412) skills up once per cast.
TEST_F(SpellExecuteLogTest, CreateItem2AbyssalShatterUpdatesCraftSkill)
{
    ScopedCraftDbcData dbc;
    if (!dbc.Load({ SKILL_ENCHANTING }, { SPELL_ABYSSAL_SHATTER }))
        GTEST_SKIP() << "AC_DATA_DIR is not set or missing DBC files";

    CraftSkillCallCounter::EnsureRegistered();
    CraftSkillCallCounter::Target = Caster;
    CraftSkillCallCounter::Calls = 0;

    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SKILL_CHANCE_ORANGE)).WillByDefault(Return(100));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SKILL_CHANCE_GREY)).WillByDefault(Return(0));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SKILL_GAIN_CRAFTING)).WillByDefault(Return(1));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_TRIAL_TRADE_SKILL_CAP)).WillByDefault(Return(0));

    SpellInfo const* shatter = sSpellMgr->AssertSpellInfo(SPELL_ABYSSAL_SHATTER);
    ASSERT_TRUE(shatter->IsLootCrafting());
    ASSERT_EQ(shatter->Effects[EFFECT_0].ItemType, 0u);

    Caster->SetSkill(SKILL_ENCHANTING, 6, 375, 450);

    AddSpellLoot(SPELL_ABYSSAL_SHATTER, { ITEM_INFINITE_DUST });
    {
        Spell spell(Caster, shatter, TRIGGERED_FULL_MASK);
        spell.HandleEffects(Caster, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }
    EXPECT_TRUE(Caster->HasItemCount(ITEM_INFINITE_DUST, 1));
    EXPECT_EQ(CraftSkillCallCounter::Calls, 1u);
    EXPECT_EQ(Caster->GetPureSkillValue(SKILL_ENCHANTING), 376u);

    CraftSkillCallCounter::Target = nullptr;
}

// ItemType == 0 research spells get their single skill-up chance from EffectCreateItem2,
// and ItemType != 0 placeholder loot crafts still get only one.
TEST_F(SpellExecuteLogTest, CreateItem2ResearchAndPlaceholderLootCraftsUpdateCraftSkillOnce)
{
    ScopedCraftDbcData dbc;
    if (!dbc.Load({ SKILL_ALCHEMY, SKILL_INSCRIPTION },
            { SPELL_NORTHREND_ALCHEMY_RESEARCH, SPELL_DARKMOON_CARD_NORTH }))
        GTEST_SKIP() << "AC_DATA_DIR is not set or missing DBC files";

    CraftSkillCallCounter::EnsureRegistered();
    CraftSkillCallCounter::Target = Caster;
    CraftSkillCallCounter::Calls = 0;

    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SKILL_CHANCE_ORANGE)).WillByDefault(Return(100));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SKILL_CHANCE_GREY)).WillByDefault(Return(0));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SKILL_GAIN_CRAFTING)).WillByDefault(Return(1));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_TRIAL_TRADE_SKILL_CAP)).WillByDefault(Return(0));

    SpellInfo const* research = sSpellMgr->AssertSpellInfo(SPELL_NORTHREND_ALCHEMY_RESEARCH);
    ASSERT_TRUE(research->IsLootCrafting());
    ASSERT_EQ(research->Effects[EFFECT_0].ItemType, 0u);

    Caster->SetSkill(SKILL_ALCHEMY, 6, 400, 450);
    AddSpellLoot(SPELL_NORTHREND_ALCHEMY_RESEARCH, { ITEM_POTION_OF_SPEED });
    {
        Spell spell(Caster, research, TRIGGERED_FULL_MASK);
        spell.HandleEffects(Caster, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }
    EXPECT_TRUE(Caster->HasItemCount(ITEM_POTION_OF_SPEED, 1));
    EXPECT_EQ(CraftSkillCallCounter::Calls, 1u);
    EXPECT_EQ(Caster->GetPureSkillValue(SKILL_ALCHEMY), 401u);

    // Same when the created item cannot be stored
    auto* potion = const_cast<ItemTemplate*>(sObjectMgr->GetItemTemplate(ITEM_POTION_OF_SPEED));
    ASSERT_NE(potion, nullptr);
    potion->MaxCount = 1;
    CraftSkillCallCounter::Calls = 0;
    {
        Spell spell(Caster, research, TRIGGERED_FULL_MASK);
        spell.HandleEffects(Caster, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }
    EXPECT_FALSE(Caster->HasItemCount(ITEM_POTION_OF_SPEED, 2));
    EXPECT_EQ(CraftSkillCallCounter::Calls, 1u);
    EXPECT_EQ(Caster->GetPureSkillValue(SKILL_ALCHEMY), 402u);

    CraftSkillCallCounter::Calls = 0;
    SpellInfo const* darkmoon = sSpellMgr->AssertSpellInfo(SPELL_DARKMOON_CARD_NORTH);
    ASSERT_TRUE(darkmoon->IsLootCrafting());
    ASSERT_EQ(darkmoon->Effects[EFFECT_0].ItemType, ITEM_DARKMOON_PLACEHOLDER);

    Caster->SetSkill(SKILL_INSCRIPTION, 6, 400, 450);
    AddSpellLoot(SPELL_DARKMOON_CARD_NORTH, { ITEM_ACE_OF_NOBLES });
    {
        Spell spell(Caster, darkmoon, TRIGGERED_FULL_MASK);
        spell.HandleEffects(Caster, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }
    EXPECT_TRUE(Caster->HasItemCount(ITEM_ACE_OF_NOBLES, 1));
    EXPECT_EQ(CraftSkillCallCounter::Calls, 1u);
    EXPECT_EQ(Caster->GetPureSkillValue(SKILL_INSCRIPTION), 401u);

    CraftSkillCallCounter::Target = nullptr;
}

// CREATE_ITEM logs only when an item is actually created, not when a unique item is already owned
TEST_F(SpellExecuteLogTest, CreateItemSkipsLogWhenUniqueItemAlreadyOwned)
{
    auto* hearthstone = const_cast<ItemTemplate*>(sObjectMgr->GetItemTemplate(ITEM_HEARTHSTONE));
    ASSERT_NE(hearthstone, nullptr);
    hearthstone->MaxCount = 1;
    hearthstone->Stackable = 1;

    std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
        .WithId(SPELL_BIND)
        .WithEffect(EFFECT_1, SPELL_EFFECT_CREATE_ITEM)
        .BuildUnique();
    spellInfo->Effects[EFFECT_1].ItemType = ITEM_HEARTHSTONE;

    {
        Spell spell(Caster, spellInfo.get(), TRIGGERED_FULL_MASK);
        spell.HandleEffects(Caster, nullptr, nullptr, EFFECT_1, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }

    EXPECT_EQ(Caster->GetItemCount(ITEM_HEARTHSTONE), 1u);

    ExpectSingleCreateItemLog(SPELL_BIND, ITEM_HEARTHSTONE);

    ExecuteLogPacketCapture::Sent.clear();

    {
        Spell spell(Caster, spellInfo.get(), TRIGGERED_FULL_MASK);
        spell.HandleEffects(Caster, nullptr, nullptr, EFFECT_1, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }

    EXPECT_EQ(Caster->GetItemCount(ITEM_HEARTHSTONE), 1u);
    EXPECT_TRUE(ExecuteLogPacketCapture::Get(SMSG_SPELLLOGEXECUTE).empty());
}

// CREATE_ITEM logs a partial creation when some items fit, and skips the log when bags are completely full
TEST_F(SpellExecuteLogTest, CreateItemLogsPartialCreationAndSkipsLogWhenBagsFull)
{
    auto* filler = const_cast<ItemTemplate*>(sObjectMgr->GetItemTemplate(ITEM_INFINITE_DUST));
    ASSERT_NE(filler, nullptr);
    filler->Stackable = 1;

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END - 1; ++slot)
    {
        ItemPosCountVec dest;
        ASSERT_EQ(Caster->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, ITEM_INFINITE_DUST, 1), EQUIP_ERR_OK);
        ASSERT_NE(Caster->StoreNewItem(dest, ITEM_INFINITE_DUST, true), nullptr);
    }

    ItemPosCountVec partialDest;
    ASSERT_EQ(Caster->CanStoreNewItem(NULL_BAG, NULL_SLOT, partialDest, ITEM_BOLD_BLOODSTONE, 18), EQUIP_ERR_OK);
    ASSERT_NE(Caster->StoreNewItem(partialDest, ITEM_BOLD_BLOODSTONE, true), nullptr);

    std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
        .WithId(SPELL_BOLD_BLOODSTONE)
        .WithEffect(EFFECT_0, SPELL_EFFECT_CREATE_ITEM)
        .WithEffectBasePoints(EFFECT_0, 4)
        .WithEffectDieSides(EFFECT_0, 1)
        .BuildUnique();
    spellInfo->Effects[EFFECT_0].ItemType = ITEM_BOLD_BLOODSTONE;

    ExecuteLogPacketCapture::Sent.clear();

    {
        Spell spell(Caster, spellInfo.get(), TRIGGERED_FULL_MASK);
        spell.HandleEffects(Caster, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }

    EXPECT_EQ(Caster->GetItemCount(ITEM_BOLD_BLOODSTONE), 20u);

    ExpectSingleCreateItemLog(SPELL_BOLD_BLOODSTONE, ITEM_BOLD_BLOODSTONE);

    ExecuteLogPacketCapture::Sent.clear();

    {
        Spell spell(Caster, spellInfo.get(), TRIGGERED_FULL_MASK);
        spell.HandleEffects(Caster, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }

    EXPECT_EQ(Caster->GetItemCount(ITEM_BOLD_BLOODSTONE), 20u);
    EXPECT_TRUE(ExecuteLogPacketCapture::Get(SMSG_SPELLLOGEXECUTE).empty());
}
