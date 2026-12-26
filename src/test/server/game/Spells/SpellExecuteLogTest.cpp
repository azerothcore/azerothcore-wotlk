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
#include "DBCStores.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Pet.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellInfoTestHelper.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <array>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 SPELL_BOLD_BLOODSTONE = 53831;
constexpr uint32 SPELL_DARKMOON_CARD_NORTH = 59504;
constexpr uint32 SPELL_NORTHREND_ALCHEMY_RESEARCH = 60893;
constexpr uint32 SPELL_SUMMON_IMP = 688;

constexpr uint32 ENTRY_IMP = 416;
constexpr uint32 TEST_DISPLAY_ID = 49;
constexpr uint32 TOTEM_CATEGORY_VIRTUOSO_INKING_SET = 121;

constexpr uint32 ITEM_BOLD_BLOODSTONE = 39900;
constexpr uint32 ITEM_DARKMOON_PLACEHOLDER = 44318;
constexpr uint32 ITEM_ACE_OF_NOBLES = 44268;
constexpr uint32 ITEM_POTION_OF_SPEED = 40211;
constexpr uint32 ITEM_ELIXIR_OF_ACCURACY = 44325;

constexpr std::array<uint32, 5> TEST_ITEM_IDS =
{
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
            auto it = LootTemplates_Spell.m_LootTemplates.find(lootId);
            if (it != LootTemplates_Spell.m_LootTemplates.end())
            {
                delete it->second;
                LootTemplates_Spell.m_LootTemplates.erase(it);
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

        LootTemplates_Spell.m_LootTemplates[spellId] = lootTemplate;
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
