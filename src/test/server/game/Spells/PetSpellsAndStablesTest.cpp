/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "CharmInfo.h"
#include "CreatureData.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Pet.h"
#include "PreparedStatement.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include "Transaction.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <variant>
#include <vector>

namespace
{
    constexpr uint32 TEST_NORMAL_BEAST_ENTRY = 99601;
    constexpr uint32 TEST_EXOTIC_BEAST_ENTRY = 99602;
    constexpr uint32 TEST_STABLE_MASTER_ENTRY = 99603;
    constexpr uint32 TEST_GUARDIAN_ENTRY = 99604;
    constexpr uint32 TEST_FOOD_ITEM_ENTRY = 99605;
    constexpr uint32 TEST_MOUNT_SPELL_ID = 458;
    constexpr uint32 TEST_MODEL_ID = 99610;
    constexpr uint32 TEST_DISPLAY_ID = 99610;
    constexpr uint32 TEST_MEAT_FOOD_TYPE = 1;
    constexpr uint32 TEST_SLOT_PRICE = 500;

    struct CapturedPacket
    {
        WorldSession* Session;
        WorldPacket Packet;
    };

    class PetStablePacketCapture : public ServerScript
    {
    public:
        PetStablePacketCapture() : ServerScript("PetStablePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            uint16 opcode = packet.GetOpcode();
            if (opcode != MSG_LIST_STABLED_PETS && opcode != SMSG_STABLE_RESULT && opcode != SMSG_PET_TAME_FAILURE)
                return;

            Sent.push_back({ session, packet });
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new PetStablePacketCapture();
        }

        inline static PetStablePacketCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<CapturedPacket> Sent;
    };

    class TestPet : public Pet
    {
    public:
        TestPet(Player* owner, PetType type) : Pet(owner, type) { }

        void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
        void AddToWorld() override { Object::AddToWorld(); }
        void RemoveFromWorld() override { Object::RemoveFromWorld(); }
        void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

        void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl, uint8 level = 80)
        {
            Object::_Create(guidLow, 0, HighGuid::Pet);
            m_objectType |= TYPEMASK_UNIT;
            m_objectTypeId = TYPEID_UNIT;
            m_creatureInfo = tmpl;
            SetLevel(level);
            SetMaxHealth(1000);
            SetHealth(1000);
            GetCharmInfo()->SetPetNumber(guidLow, false);
        }
    };

    class TestTempGuardian : public Guardian
    {
    public:
        explicit TestTempGuardian(Player* owner) : Guardian(nullptr, owner->GetGUID()) { }

        void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
        void AddToWorld() override { Object::AddToWorld(); }
        void RemoveFromWorld() override { Object::RemoveFromWorld(); }
        void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

        void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
        {
            Object::_Create(guidLow, tmpl->Entry, HighGuid::Unit);
            m_objectType |= TYPEMASK_UNIT;
            m_objectTypeId = TYPEID_UNIT;
            m_creatureInfo = tmpl;
            SetLevel(80);
            SetMaxHealth(1000);
            SetHealth(1000);
        }
    };

    class PetSpellsAndStablesTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            PetStablePacketCapture::EnsureRegistered();

            if (!sCreatureModelDataStore.LookupEntry(TEST_MODEL_ID))
            {
                auto* modelData = new CreatureModelDataEntry{};
                modelData->Id = TEST_MODEL_ID;
                modelData->Scale = 1.0f;
                modelData->CollisionWidth = 1.0f;
                modelData->CollisionHeight = 2.0f;
                sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);
                _installedModelData = true;
            }

            if (!sCreatureDisplayInfoStore.LookupEntry(TEST_DISPLAY_ID))
            {
                auto* displayInfo = new CreatureDisplayInfoEntry{};
                displayInfo->Displayid = TEST_DISPLAY_ID;
                displayInfo->ModelId = TEST_MODEL_ID;
                displayInfo->scale = 1.0f;
                sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);
                _installedDisplayInfo = true;
            }

            Hunter = CreateTestPlayer(9601, "StableHunter");
            Hunter->SetLevel(80);
            Hunter->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
            Hunter->SetDisplayId(TEST_DISPLAY_ID);
            Hunter->SetNativeDisplayId(TEST_DISPLAY_ID);

            CreatureTemplate normalBeast{};
            normalBeast.Entry = TEST_NORMAL_BEAST_ENTRY;
            normalBeast.type = CREATURE_TYPE_BEAST;
            normalBeast.family = CREATURE_FAMILY_WOLF;
            normalBeast.type_flags = CREATURE_TYPE_FLAG_TAMEABLE;
            sObjectMgr->AddCreatureTemplateForTest(normalBeast);
            NormalBeastTemplate = sObjectMgr->GetCreatureTemplate(TEST_NORMAL_BEAST_ENTRY);

            CreatureTemplate exoticBeast{};
            exoticBeast.Entry = TEST_EXOTIC_BEAST_ENTRY;
            exoticBeast.type = CREATURE_TYPE_BEAST;
            exoticBeast.family = CREATURE_FAMILY_SPIRIT_BEAST;
            exoticBeast.type_flags = CREATURE_TYPE_FLAG_TAMEABLE | CREATURE_TYPE_FLAG_TAMEABLE_EXOTIC;
            sObjectMgr->AddCreatureTemplateForTest(exoticBeast);

            CreatureTemplate guardianTmpl{};
            guardianTmpl.Entry = TEST_GUARDIAN_ENTRY;
            guardianTmpl.type = CREATURE_TYPE_ELEMENTAL;
            sObjectMgr->AddCreatureTemplateForTest(guardianTmpl);
            _guardianTemplate = sObjectMgr->GetCreatureTemplate(TEST_GUARDIAN_ENTRY);

            if (!sCreatureFamilyStore.LookupEntry(CREATURE_FAMILY_WOLF))
            {
                auto* wolfFamily = new CreatureFamilyEntry{};
                wolfFamily->ID = CREATURE_FAMILY_WOLF;
                wolfFamily->petFoodMask = 1u << (TEST_MEAT_FOOD_TYPE - 1);
                sCreatureFamilyStore.SetEntry(CREATURE_FAMILY_WOLF, wolfFamily);
                _installedWolfFamily = true;
            }

            if (!sStableSlotPricesStore.LookupEntry(1))
            {
                auto* slotPrice = new StableSlotPricesEntry{};
                slotPrice->Slot = 1;
                slotPrice->Price = TEST_SLOT_PRICE;
                sStableSlotPricesStore.SetEntry(1, slotPrice);
                _installedSlotPrice = true;
            }

            _foodTemplate.ItemId = TEST_FOOD_ITEM_ENTRY;
            _foodTemplate.Class = ITEM_CLASS_CONSUMABLE;
            _foodTemplate.SubClass = ITEM_SUBCLASS_FOOD;
            _foodTemplate.InventoryType = INVTYPE_NON_EQUIP;
            _foodTemplate.ItemLevel = 80;
            _foodTemplate.FoodType = TEST_MEAT_FOOD_TYPE;
            _foodTemplate.Stackable = 20;

            auto* itemTemplates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            _oldItemTemplateSize = itemTemplates->size();
            if (itemTemplates->size() <= TEST_FOOD_ITEM_ENTRY)
                itemTemplates->resize(TEST_FOOD_ITEM_ENTRY + 1);

            _oldFoodTemplate = (*itemTemplates)[TEST_FOOD_ITEM_ENTRY];
            (*itemTemplates)[TEST_FOOD_ITEM_ENTRY] = &_foodTemplate;

            PetStablePacketCapture::Sent.clear();
            PetStablePacketCapture::Capturing = true;
        }

        void TearDown() override
        {
            PetStablePacketCapture::Capturing = false;
            PetStablePacketCapture::Sent.clear();

            if (Hunter)
            {
                Hunter->SetTemporaryUnsummonedPetNumber(0);
                Hunter->RemoveAurasDueToSpell(TEST_MOUNT_SPELL_ID);
            }

            while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
                delete operation;

            DetachActiveMinion();

            if (StableMaster)
            {
                GetTestMap()->GetObjectsStore().Remove<Creature>(StableMaster->GetGUID());
                StableMaster = nullptr;
            }

            delete FoodItem;
            FoodItem = nullptr;

            auto* itemTemplates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            (*itemTemplates)[TEST_FOOD_ITEM_ENTRY] = _oldFoodTemplate;
            itemTemplates->resize(_oldItemTemplateSize);

            if (_installedSlotPrice)
                sStableSlotPricesStore.SetEntry(1, nullptr);

            if (_installedWolfFamily)
                sCreatureFamilyStore.SetEntry(CREATURE_FAMILY_WOLF, nullptr);

            if (_installedDisplayInfo)
                sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);

            if (_installedModelData)
                sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);

            sObjectMgr->RemoveCreatureTemplateForTest(TEST_NORMAL_BEAST_ENTRY);
            sObjectMgr->RemoveCreatureTemplateForTest(TEST_EXOTIC_BEAST_ENTRY);
            sObjectMgr->RemoveCreatureTemplateForTest(TEST_GUARDIAN_ENTRY);

            IntegrationTestFixture::TearDown();
        }

        TestPet* AttachPet(ObjectGuid::LowType guidLow, PetType type, CreatureTemplate const* tmpl)
        {
            DetachActiveMinion();

            _activePet = new TestPet(Hunter, type);
            _activePet->ForceInitValues(guidLow, tmpl, 80);
            _activePet->SetMap(GetTestMap());
            GetTestMap()->GetObjectsStore().Insert<Creature>(_activePet->GetGUID(), _activePet);
            _activePet->AddToWorld();
            Hunter->SetMinion(_activePet, true);
            return _activePet;
        }

        TestTempGuardian* AttachTempGuardian(ObjectGuid::LowType guidLow)
        {
            DetachActiveMinion();

            _activeGuardian = new TestTempGuardian(Hunter);
            _activeGuardian->ForceInitValues(guidLow, _guardianTemplate);
            _activeGuardian->SetMap(GetTestMap());
            GetTestMap()->GetObjectsStore().Insert<Creature>(_activeGuardian->GetGUID(), _activeGuardian);
            _activeGuardian->AddToWorld();
            Hunter->SetPetGUID(_activeGuardian->GetGUID());
            return _activeGuardian;
        }

        void DetachActiveMinion()
        {
            if (_activePet)
            {
                if (Hunter->GetPetGUID() == _activePet->GetGUID())
                    Hunter->SetMinion(_activePet, false);

                GetTestMap()->GetObjectsStore().Remove<Creature>(_activePet->GetGUID());
                if (_activePet->IsInWorld())
                    _activePet->RemoveFromWorld();

                delete _activePet;
                _activePet = nullptr;
            }

            if (_activeGuardian)
            {
                if (Hunter->GetPetGUID() == _activeGuardian->GetGUID())
                    Hunter->SetPetGUID(ObjectGuid::Empty);

                GetTestMap()->GetObjectsStore().Remove<Creature>(_activeGuardian->GetGUID());
                if (_activeGuardian->IsInWorld())
                    _activeGuardian->RemoveFromWorld();

                delete _activeGuardian;
                _activeGuardian = nullptr;
            }
        }

        std::vector<uint8> CollectTameFailures() const
        {
            std::vector<uint8> results;
            for (CapturedPacket const& entry : PetStablePacketCapture::Sent)
            {
                if (entry.Session != Hunter->GetSession() || entry.Packet.GetOpcode() != SMSG_PET_TAME_FAILURE)
                    continue;

                WorldPacket copy(entry.Packet);
                copy.rpos(0);
                uint8 code = 0;
                copy >> code;
                results.push_back(code);
            }

            return results;
        }

        std::vector<ObjectGuid> CollectStableListGuids() const
        {
            std::vector<ObjectGuid> guids;
            for (CapturedPacket const& entry : PetStablePacketCapture::Sent)
            {
                if (entry.Session != Hunter->GetSession() || entry.Packet.GetOpcode() != MSG_LIST_STABLED_PETS)
                    continue;

                WorldPacket copy(entry.Packet);
                copy.rpos(0);
                ObjectGuid guid;
                copy >> guid;
                guids.push_back(guid);
            }

            return guids;
        }

        std::vector<uint8> CollectStableResults() const
        {
            std::vector<uint8> results;
            for (CapturedPacket const& entry : PetStablePacketCapture::Sent)
            {
                if (entry.Session != Hunter->GetSession() || entry.Packet.GetOpcode() != SMSG_STABLE_RESULT)
                    continue;

                WorldPacket copy(entry.Packet);
                copy.rpos(0);
                uint8 code = 0;
                copy >> code;
                results.push_back(code);
            }

            return results;
        }

        void SpawnStableMaster(ObjectGuid::LowType guidLow)
        {
            StableMaster = CreateTestCreature(guidLow, TEST_STABLE_MASTER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
            StableMaster->SetNpcFlag(UNIT_NPC_FLAG_STABLEMASTER);
            GetTestMap()->GetObjectsStore().Insert<Creature>(StableMaster->GetGUID(), StableMaster);
        }

        void MountHunter()
        {
            _mountSpell = SpellInfoBuilder()
                .WithId(TEST_MOUNT_SPELL_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOUNTED)
                .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
                .BuildUnique();

            ASSERT_NE(Hunter->AddAura(_mountSpell.get(), 0x1, Hunter), nullptr);
            ASSERT_TRUE(Hunter->IsMounted());
        }

        static PetStable::PetInfo MakeHunterPetInfo(uint32 petNumber, uint32 createdBySpellId = 0)
        {
            PetStable::PetInfo info{};
            info.PetNumber = petNumber;
            info.CreatureId = TEST_NORMAL_BEAST_ENTRY;
            info.Type = HUNTER_PET;
            info.Level = 80;
            info.Health = 5000;
            info.CreatedBySpellId = createdBySpellId;
            return info;
        }

        struct QueuedPetSlotUpdate
        {
            uint32 Index;
            uint8 Slot;
            uint32 PetNumber;
        };

        static std::vector<QueuedPetSlotUpdate> PopQueuedPetSlotUpdates()
        {
            std::vector<QueuedPetSlotUpdate> updates;
            auto record = [&updates](PreparedStatementBase const* stmt)
            {
                auto const& params = stmt->GetParameters();
                uint8 slot = 0;
                if (params.size() >= 3)
                {
                    if (std::holds_alternative<uint8>(params[0].data))
                        slot = std::get<uint8>(params[0].data);
                    else if (std::holds_alternative<int8>(params[0].data))
                        slot = static_cast<uint8>(std::get<int8>(params[0].data));

                    updates.push_back({ stmt->GetIndex(), slot, std::get<uint32>(params[2].data) });
                }
            };

            while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
            {
                if (auto* task = dynamic_cast<TransactionTask*>(operation))
                {
                    for (SQLElementData const& elem : task->GetTransactionForTest()->GetQueriesForTest())
                    {
                        if (elem.type == SQL_ELEMENT_PREPARED)
                            record(std::get<PreparedStatementBase*>(elem.element));
                    }
                }
                else if (auto* stmtTask = dynamic_cast<PreparedStatementTask*>(operation))
                    record(stmtTask->GetStatementForTest());

                delete operation;
            }

            return updates;
        }

        static std::vector<uint32> PopQueuedPreparedStatementIndices(uint32* transactionCount = nullptr)
        {
            std::vector<uint32> indices;
            while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
            {
                if (auto* task = dynamic_cast<TransactionTask*>(operation))
                {
                    if (transactionCount)
                        ++(*transactionCount);

                    for (SQLElementData const& elem : task->GetTransactionForTest()->GetQueriesForTest())
                    {
                        if (elem.type != SQL_ELEMENT_PREPARED)
                            continue;

                        indices.push_back(std::get<PreparedStatementBase*>(elem.element)->GetIndex());
                    }
                }
                else if (auto* stmtTask = dynamic_cast<PreparedStatementTask*>(operation))
                    indices.push_back(stmtTask->GetStatementForTest()->GetIndex());

                delete operation;
            }

            return indices;
        }

        TestPlayer* Hunter = nullptr;
        TestCreature* StableMaster = nullptr;
        CreatureTemplate const* NormalBeastTemplate = nullptr;
        Item* FoodItem = nullptr;

    private:
        TestPet* _activePet = nullptr;
        TestTempGuardian* _activeGuardian = nullptr;
        CreatureTemplate const* _guardianTemplate = nullptr;
        std::unique_ptr<SpellInfo> _mountSpell;
        bool _installedWolfFamily = false;
        bool _installedSlotPrice = false;
        bool _installedModelData = false;
        bool _installedDisplayInfo = false;
        ItemTemplate _foodTemplate{};
        std::size_t _oldItemTemplateSize = 0;
        ItemTemplate* _oldFoodTemplate = nullptr;
    };
}

// Call Stabled Pet (SPELL_AURA_OPEN_STABLE) sends an empty GUID so the client does not treat the player as an NPC
// interact target, CheckStableMaster accepts the empty GUID while the aura is active, and HandleBuyStableSlot
// requires a reachable stable master NPC.
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, CallStabledPetSendsEmptyGuidAndRejectsRemoteSlotPurchase)
{
    std::unique_ptr<SpellInfo> openStableSpell = SpellInfoBuilder()
        .WithId(62757)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_OPEN_STABLE)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
        .BuildUnique();

    ASSERT_NE(Hunter->AddAura(openStableSpell.get(), 0x1, Hunter), nullptr);

    std::vector<ObjectGuid> listGuids = CollectStableListGuids();
    ASSERT_EQ(listGuids.size(), 1u);
    EXPECT_EQ(listGuids[0], ObjectGuid::Empty);

    EXPECT_TRUE(Hunter->GetSession()->CheckStableMaster(ObjectGuid::Empty));
    EXPECT_FALSE(Hunter->GetSession()->CheckStableMaster(Hunter->GetGUID()));

    Hunter->SetMoney(TEST_SLOT_PRICE * 2);
    PetStablePacketCapture::Sent.clear();

    WorldPacket remoteEmpty(CMSG_BUY_STABLE_SLOT, 8);
    remoteEmpty << ObjectGuid::Empty;
    Hunter->GetSession()->HandleBuyStableSlot(remoteEmpty);

    WorldPacket remoteSelf(CMSG_BUY_STABLE_SLOT, 8);
    remoteSelf << Hunter->GetGUID();
    Hunter->GetSession()->HandleBuyStableSlot(remoteSelf);

    EXPECT_EQ(Hunter->GetMoney(), TEST_SLOT_PRICE * 2);
    ASSERT_EQ(Hunter->GetPetStable(), nullptr);
    std::vector<uint8> results = CollectStableResults();
    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(results[0], 0x06u);
    EXPECT_EQ(results[1], 0x06u);

    // Removing the aura closes empty-GUID access; a real stable master NPC still passes and can sell slots.
    Hunter->RemoveAurasDueToSpell(62757);
    EXPECT_FALSE(Hunter->GetSession()->CheckStableMaster(ObjectGuid::Empty));

    StableMaster = CreateTestCreature(9610, TEST_STABLE_MASTER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
    StableMaster->SetNpcFlag(UNIT_NPC_FLAG_STABLEMASTER);
    GetTestMap()->GetObjectsStore().Insert<Creature>(StableMaster->GetGUID(), StableMaster);

    EXPECT_TRUE(Hunter->GetSession()->CheckStableMaster(StableMaster->GetGUID()));

    PetStablePacketCapture::Sent.clear();
    WorldPacket atNpc(CMSG_BUY_STABLE_SLOT, 8);
    atNpc << StableMaster->GetGUID();
    Hunter->GetSession()->HandleBuyStableSlot(atNpc);

    ASSERT_NE(Hunter->GetPetStable(), nullptr);
    EXPECT_EQ(Hunter->GetPetStable()->MaxStabledPets, 1u);
    EXPECT_EQ(Hunter->GetMoney(), TEST_SLOT_PRICE);
    results = CollectStableResults();
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0], 0x0Au);
}

// Revive Pet fails before the cast with PET_TAME_NOTDEAD if the dismissed pet is alive, a dead one can be revived.
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, RevivePetDismissedAlivePetSendsNotDead)
{
    std::unique_ptr<SpellInfo> reviveSpell = SpellInfoBuilder()
        .WithId(982)
        .WithEffect(EFFECT_0, SPELL_EFFECT_RESURRECT_PET)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_DEST_CASTER_FRONT)
        .BuildUnique();

    PetStable& stable = Hunter->GetOrInitPetStable();
    PetStable::PetInfo dismissedAlive{};
    dismissedAlive.PetNumber = 9630;
    dismissedAlive.CreatureId = TEST_NORMAL_BEAST_ENTRY;
    dismissedAlive.Type = HUNTER_PET;
    dismissedAlive.Health = 5000;
    stable.UnslottedPets.push_back(dismissedAlive);

    {
        Spell spell(Hunter, reviveSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_FAILED_DONT_REPORT);
    }

    std::vector<uint8> failures = CollectTameFailures();
    ASSERT_EQ(failures.size(), 1u);
    EXPECT_EQ(failures[0], uint8(PET_TAME_NOTDEAD));

    // A temporarily unsummoned living pet in CurrentPet must also be rejected with PET_TAME_NOTDEAD.
    PetStablePacketCapture::Sent.clear();
    stable.CurrentPet = stable.UnslottedPets.back();
    stable.UnslottedPets.clear();

    {
        Spell spell(Hunter, reviveSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_FAILED_DONT_REPORT);
    }

    failures = CollectTameFailures();
    ASSERT_EQ(failures.size(), 1u);
    EXPECT_EQ(failures[0], uint8(PET_TAME_NOTDEAD));

    // A dead stored pet must still be revivable.
    PetStablePacketCapture::Sent.clear();
    stable.CurrentPet->Health = 0;

    {
        Spell spell(Hunter, reviveSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_CAST_OK);
    }

    EXPECT_TRUE(CollectTameFailures().empty());
}

// Casting Revive Pet on a dismissed dead exotic pet without Beast Mastery fails pre-cast with
// PET_TAME_CANT_CONTROL_EXOTIC instead of completing the cast and failing silently in LoadPetFromDB.
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, RevivePetDismissedDeadExoticWithoutMasterySendsCantControlExotic)
{
    std::unique_ptr<SpellInfo> reviveSpell = SpellInfoBuilder()
        .WithId(982)
        .WithEffect(EFFECT_0, SPELL_EFFECT_RESURRECT_PET)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_DEST_CASTER_FRONT)
        .BuildUnique();

    PetStable& stable = Hunter->GetOrInitPetStable();
    PetStable::PetInfo deadExotic{};
    deadExotic.PetNumber = 9640;
    deadExotic.CreatureId = TEST_EXOTIC_BEAST_ENTRY;
    deadExotic.Type = HUNTER_PET;
    deadExotic.Health = 0;
    stable.UnslottedPets.push_back(deadExotic);

    {
        Spell spell(Hunter, reviveSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_FAILED_DONT_REPORT);
    }

    std::vector<uint8> failures = CollectTameFailures();
    ASSERT_EQ(failures.size(), 1u);
    EXPECT_EQ(failures[0], uint8(PET_TAME_CANT_CONTROL_EXOTIC));

    // With exotic taming aura active (Beast Mastery), reviving the same pet passes CheckCast.
    std::unique_ptr<SpellInfo> exoticAuraSpell = SpellInfoBuilder()
        .WithId(53270)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_ALLOW_TAME_PET_TYPE)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
        .BuildUnique();
    ASSERT_NE(Hunter->AddAura(exoticAuraSpell.get(), 0x1, Hunter), nullptr);
    PetStablePacketCapture::Sent.clear();

    {
        Spell spell(Hunter, reviveSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_CAST_OK);
    }

    EXPECT_TRUE(CollectTameFailures().empty());
}

// Call Pet (MiscValue == 0) must send PET_TAME_NOPET_AVAILABLE even when m_petStable has not been allocated yet,
// while class summon spells with a non-zero creature entry (MiscValue != 0) remain allowed.
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, CallPetWithUninitializedStableSendsNoPetAvailable)
{
    ASSERT_EQ(Hunter->GetPetStable(), nullptr);

    std::unique_ptr<SpellInfo> callPetSpell = SpellInfoBuilder()
        .WithId(883)
        .WithEffect(EFFECT_0, SPELL_EFFECT_SUMMON_PET)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_DEST_CASTER_SUMMON)
        .WithEffectMiscValue(EFFECT_0, 0)
        .BuildUnique();

    {
        Spell spell(Hunter, callPetSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_FAILED_DONT_REPORT);
    }

    std::vector<uint8> failures = CollectTameFailures();
    ASSERT_EQ(failures.size(), 1u);
    EXPECT_EQ(failures[0], uint8(PET_TAME_NOPET_AVAILABLE));

    // A non-zero MiscValue summon (e.g. Warlock Summon Imp) still passes when m_petStable is null.
    PetStablePacketCapture::Sent.clear();
    std::unique_ptr<SpellInfo> summonImpSpell = SpellInfoBuilder()
        .WithId(688)
        .WithEffect(EFFECT_0, SPELL_EFFECT_SUMMON_PET)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_DEST_CASTER_SUMMON)
        .WithEffectMiscValue(EFFECT_0, NPC_IMP)
        .BuildUnique();

    {
        Spell spell(Hunter, summonImpSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_CAST_OK);
    }

    EXPECT_TRUE(CollectTameFailures().empty());
}

// Certificate of Ownership (SPELL_EFFECT_ALLOW_RENAME_PET) must fail CheckCast before the cast item is consumed when
// the hunter pet is already renameable, dead, or not a hunter pet (summoned pet or temporary guardian).
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, AllowRenamePetRejectsAlreadyRenameableAndNonHunterAndDeadPets)
{
    std::unique_ptr<SpellInfo> renameSpell = SpellInfoBuilder()
        .WithId(59385)
        .WithEffect(EFFECT_0, SPELL_EFFECT_ALLOW_RENAME_PET)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_PET)
        .BuildUnique();

    TestPet* hunterPet = AttachPet(9650, HUNTER_PET, NormalBeastTemplate);
    hunterPet->SetByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_RENAMED);

    {
        Spell spell(Hunter, renameSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_FAILED_PET_CAN_RENAME);
    }

    hunterPet->RemoveByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_RENAMED);
    {
        Spell spell(Hunter, renameSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_CAST_OK);
    }

    hunterPet->setDeathState(DeathState::Corpse);
    {
        Spell spell(Hunter, renameSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_FAILED_DONT_REPORT);
        EXPECT_EQ(CollectTameFailures(), std::vector<uint8>{ PET_TAME_DEAD });
    }

    AttachPet(9651, SUMMON_PET, NormalBeastTemplate);
    {
        Spell spell(Hunter, renameSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_FAILED_BAD_TARGETS);
    }

    AttachTempGuardian(9652);
    {
        Spell spell(Hunter, renameSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(SpellCastTargets());
        EXPECT_EQ(spell.CheckCast(true), SPELL_FAILED_NO_PET);
    }
}

// Feed Pet (SPELL_EFFECT_FEED_PET) fails before the cast with PET_TAME_DEAD on a dead pet.
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, FeedPetOnDeadPetSendsDead)
{
    TestPet* hunterPet = AttachPet(9660, HUNTER_PET, NormalBeastTemplate);

    FoodItem = Item::CreateItem(TEST_FOOD_ITEM_ENTRY, 1, Hunter);
    ASSERT_NE(FoodItem, nullptr);

    std::unique_ptr<SpellInfo> feedSpell = SpellInfoBuilder()
        .WithId(6991)
        .WithEffect(EFFECT_0, SPELL_EFFECT_FEED_PET)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
        .WithEffect(EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL)
        .WithEffectImplicitTargets(EFFECT_1, TARGET_UNIT_PET)
        .BuildUnique();

    SpellCastTargets targets;
    targets.SetItemTarget(FoodItem);

    {
        Spell spell(Hunter, feedSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(targets);
        EXPECT_EQ(spell.CheckCast(true), SPELL_CAST_OK);
    }

    hunterPet->setDeathState(DeathState::Corpse);

    {
        Spell spell(Hunter, feedSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(targets);
        EXPECT_EQ(spell.CheckCast(true), SPELL_FAILED_DONT_REPORT);
        EXPECT_EQ(CollectTameFailures(), std::vector<uint8>{ PET_TAME_DEAD });
    }
}

// A mounted hunter whose living pet is temporarily unsummoned can stable it into a free slot without dismounting,
// clearing the pending resummon so no pet returns on dismount.
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, MountedHunterStablesTemporarilyUnsummonedPet)
{
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    SpawnStableMaster(9670);
    MountHunter();

    PetStable& stable = Hunter->GetOrInitPetStable();
    stable.MaxStabledPets = 2;
    stable.CurrentPet = MakeHunterPetInfo(9671);
    stable.StabledPets[0] = MakeHunterPetInfo(9672);
    Hunter->SetTemporaryUnsummonedPetNumber(9671);

    WorldPacket pkt(CMSG_STABLE_PET, 8);
    pkt << StableMaster->GetGUID();
    Hunter->GetSession()->HandleStablePet(pkt);

    EXPECT_EQ(CollectStableResults(), std::vector<uint8>{ 0x08u });
    EXPECT_FALSE(stable.CurrentPet.has_value());
    ASSERT_TRUE(stable.StabledPets[1].has_value());
    EXPECT_EQ(stable.StabledPets[1]->PetNumber, 9671u);
    EXPECT_EQ(Hunter->GetTemporaryUnsummonedPetNumber(), 0u);
    EXPECT_TRUE(Hunter->IsMounted());

    std::vector<uint32> statements = PopQueuedPreparedStatementIndices();
    EXPECT_EQ(statements, std::vector<uint32>{ CHAR_UPD_CHAR_PET_SLOT_BY_ID });
}

// Dragging a stabled pet onto the temporarily unsummoned active pet while mounted (CMSG_UNSTABLE_PET) swaps them
// atomically without spawning the pet while mounted and schedules the new pet to return on dismount.
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, MountedHunterUnstablesPetOntoTemporarilyUnsummonedPet)
{
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    SpawnStableMaster(9673);
    MountHunter();

    PetStable& stable = Hunter->GetOrInitPetStable();
    stable.MaxStabledPets = 2;
    stable.CurrentPet = MakeHunterPetInfo(9674);
    stable.StabledPets[0] = MakeHunterPetInfo(9675, 13481);
    Hunter->SetTemporaryUnsummonedPetNumber(9674);

    WorldPacket pkt(CMSG_UNSTABLE_PET, 12);
    pkt << StableMaster->GetGUID() << uint32(9675);
    Hunter->GetSession()->HandleUnstablePet(pkt);

    EXPECT_EQ(CollectStableResults(), std::vector<uint8>{ 0x09u });
    EXPECT_EQ(Hunter->GetPet(), nullptr);
    ASSERT_TRUE(stable.CurrentPet.has_value());
    EXPECT_EQ(stable.CurrentPet->PetNumber, 9675u);
    ASSERT_TRUE(stable.StabledPets[0].has_value());
    EXPECT_EQ(stable.StabledPets[0]->PetNumber, 9674u);
    EXPECT_EQ(Hunter->GetTemporaryUnsummonedPetNumber(), 9675u);
    EXPECT_EQ(Hunter->GetLastPetSpell(), 13481u);
    EXPECT_TRUE(Hunter->IsMounted());

    uint32 transactionCount = 0;
    std::vector<uint32> statements = PopQueuedPreparedStatementIndices(&transactionCount);
    EXPECT_EQ(transactionCount, 1u);
    EXPECT_EQ(statements, (std::vector<uint32>{ CHAR_UPD_CHAR_PET_SLOT_BY_ID, CHAR_UPD_CHAR_PET_SLOT_BY_ID }));
}

// Dragging the temporarily unsummoned active pet onto a stabled pet while mounted (CMSG_STABLE_SWAP_PET) swaps them
// atomically without spawning the pet while mounted and schedules the new pet to return on dismount.
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, MountedHunterSwapsTemporarilyUnsummonedPetWithStabledPet)
{
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    SpawnStableMaster(9676);
    MountHunter();

    PetStable& stable = Hunter->GetOrInitPetStable();
    stable.MaxStabledPets = 2;
    stable.CurrentPet = MakeHunterPetInfo(9677);
    stable.StabledPets[0] = MakeHunterPetInfo(9678, 13481);
    Hunter->SetTemporaryUnsummonedPetNumber(9677);

    WorldPacket pkt(CMSG_STABLE_SWAP_PET, 12);
    pkt << StableMaster->GetGUID() << uint32(9678);
    Hunter->GetSession()->HandleStableSwapPet(pkt);

    EXPECT_EQ(CollectStableResults(), std::vector<uint8>{ 0x09u });
    EXPECT_EQ(Hunter->GetPet(), nullptr);
    ASSERT_TRUE(stable.CurrentPet.has_value());
    EXPECT_EQ(stable.CurrentPet->PetNumber, 9678u);
    ASSERT_TRUE(stable.StabledPets[0].has_value());
    EXPECT_EQ(stable.StabledPets[0]->PetNumber, 9677u);
    EXPECT_EQ(Hunter->GetTemporaryUnsummonedPetNumber(), 9678u);
    EXPECT_EQ(Hunter->GetLastPetSpell(), 13481u);
    EXPECT_TRUE(Hunter->IsMounted());

    uint32 transactionCount = 0;
    std::vector<uint32> statements = PopQueuedPreparedStatementIndices(&transactionCount);
    EXPECT_EQ(transactionCount, 1u);
    EXPECT_EQ(statements, (std::vector<uint32>{ CHAR_UPD_CHAR_PET_SLOT_BY_ID, CHAR_UPD_CHAR_PET_SLOT_BY_ID }));
}

// Refreshing or requesting the stable list (MSG_LIST_STABLED_PETS) must keep a mounted hunter mounted.
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, ListingStabledPetsKeepsPlayerMounted)
{
    SpawnStableMaster(9679);
    MountHunter();

    WorldPacket pkt(MSG_LIST_STABLED_PETS, 8);
    pkt << StableMaster->GetGUID();
    Hunter->GetSession()->HandleListStabledPetsOpcode(pkt);

    EXPECT_EQ(CollectStableListGuids(), std::vector<ObjectGuid>{ StableMaster->GetGUID() });
    EXPECT_TRUE(Hunter->IsMounted());
    EXPECT_TRUE(Hunter->HasAuraType(SPELL_AURA_MOUNTED));
}

// Swapping while mounted updates the last pet number to the new active pet, and stabling clears it so a later
// resurrection does not pull a stabled pet out of the stable.
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, MountedSwapUpdatesLastPetNumber)
{
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    SpawnStableMaster(9683);
    MountHunter();

    PetStable& stable = Hunter->GetOrInitPetStable();
    stable.MaxStabledPets = 2;
    stable.CurrentPet = MakeHunterPetInfo(9684);
    stable.StabledPets[0] = MakeHunterPetInfo(9685);
    Hunter->SetTemporaryUnsummonedPetNumber(9684);
    Hunter->SetLastPetNumber(9684);

    WorldPacket swapPkt(CMSG_STABLE_SWAP_PET, 12);
    swapPkt << StableMaster->GetGUID() << uint32(9685);
    Hunter->GetSession()->HandleStableSwapPet(swapPkt);

    EXPECT_EQ(Hunter->GetLastPetNumber(), 9685u);

    WorldPacket stablePkt(CMSG_STABLE_PET, 8);
    stablePkt << StableMaster->GetGUID();
    Hunter->GetSession()->HandleStablePet(stablePkt);

    EXPECT_EQ(Hunter->GetLastPetNumber(), 0u);
}

// When LoadPetFromDB fails during an on-foot unstable/swap, the old pet (moved to UnslottedPets) gets
// PET_SAVE_NOT_IN_SLOT in the database while the stabled pet stays untouched in its slot.
// cppcheck-suppress syntaxError
TEST_F(PetSpellsAndStablesTest, FailedUnstableLoadUpdatesOldPetSlotNotStabledPet)
{
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    SpawnStableMaster(9680);
    Hunter->SetIsSpectator(true);

    PetStable& stable = Hunter->GetOrInitPetStable();
    stable.MaxStabledPets = 2;
    stable.UnslottedPets.push_back(MakeHunterPetInfo(9681));
    stable.StabledPets[0] = MakeHunterPetInfo(9682);

    WorldPacket swapPkt(CMSG_UNSTABLE_PET, 12);
    swapPkt << StableMaster->GetGUID() << uint32(9682);
    Hunter->GetSession()->HandleUnstablePet(swapPkt);

    EXPECT_EQ(CollectStableResults(), std::vector<uint8>{ 0x06u });
    EXPECT_FALSE(stable.CurrentPet.has_value());
    ASSERT_EQ(stable.UnslottedPets.size(), 1u);
    EXPECT_EQ(stable.UnslottedPets[0].PetNumber, 9681u);
    ASSERT_TRUE(stable.StabledPets[0].has_value());
    EXPECT_EQ(stable.StabledPets[0]->PetNumber, 9682u);

    std::vector<QueuedPetSlotUpdate> updates = PopQueuedPetSlotUpdates();
    ASSERT_EQ(updates.size(), 2u);
    EXPECT_EQ(updates[0].Index, CHAR_UPD_CHAR_PET_SLOT_BY_ID);
    EXPECT_EQ(updates[0].Slot, uint8(PET_SAVE_FIRST_STABLE_SLOT));
    EXPECT_EQ(updates[0].PetNumber, 9681u);
    EXPECT_EQ(updates[1].Index, CHAR_UPD_CHAR_PET_SLOT_BY_ID);
    EXPECT_EQ(updates[1].Slot, uint8(PET_SAVE_NOT_IN_SLOT));
    EXPECT_EQ(updates[1].PetNumber, 9681u);
}
