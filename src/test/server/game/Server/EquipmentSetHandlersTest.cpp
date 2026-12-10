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

#include "IntegrationTestFixture.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <array>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_EQSET_TRINKET_ENTRY = 900501;
constexpr uint32 TEST_EQSET_HEAD_ENTRY    = 900502;

struct EquipmentSetSavedEvent
{
    uint32 Index;
    uint64 SetGuid;
};

struct EquipmentSetListEntry
{
    uint64 SetGuid;
    uint32 Index;
    std::string Name;
    std::string Icon;
};

class EquipmentSetPacketCapture : public ServerScript
{
public:
    EquipmentSetPacketCapture() : ServerScript("EquipmentSetPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 opcode = packet.GetOpcode();
        if (opcode == SMSG_EQUIPMENT_SET_SAVED)
        {
            WorldPacket copy(packet);
            uint32 index = 0;
            uint64 setGuid = 0;
            copy >> index;
            copy.readPackGUID(setGuid);
            SavedEvents.push_back(EquipmentSetSavedEvent{ index, setGuid });
        }
        else if (opcode == SMSG_EQUIPMENT_SET_LIST)
        {
            WorldPacket copy(packet);
            uint32 count = 0;
            copy >> count;
            LastList.clear();
            for (uint32 i = 0; i < count; ++i)
            {
                EquipmentSetListEntry entry{};
                copy.readPackGUID(entry.SetGuid);
                copy >> entry.Index >> entry.Name >> entry.Icon;
                for (uint32 slot = 0; slot < EQUIPMENT_SLOT_END; ++slot)
                {
                    ObjectGuid itemGuid;
                    copy >> itemGuid.ReadAsPacked();
                }
                LastList.push_back(entry);
            }
        }
        else if (opcode == SMSG_EQUIPMENT_SET_USE_RESULT)
        {
            WorldPacket copy(packet);
            uint8 result = 0;
            copy >> result;
            UseResults.push_back(result);
        }
        else if (opcode == SMSG_INVENTORY_CHANGE_FAILURE)
        {
            WorldPacket copy(packet);
            uint8 code = 0;
            copy >> code;
            EquipErrors.push_back(code);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new EquipmentSetPacketCapture();
    }

    static void Clear()
    {
        SavedEvents.clear();
        LastList.clear();
        UseResults.clear();
        EquipErrors.clear();
    }

    inline static EquipmentSetPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<EquipmentSetSavedEvent> SavedEvents;
    inline static std::vector<EquipmentSetListEntry> LastList;
    inline static std::vector<uint8> UseResults;
    inline static std::vector<uint8> EquipErrors;
};

ItemTemplate MakeArmorTemplate(uint32 entry, uint32 subClass, uint32 inventoryType, uint32 requiredLevel)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_ARMOR;
    tmpl.SubClass = subClass;
    tmpl.InventoryType = inventoryType;
    tmpl.Quality = ITEM_QUALITY_RARE;
    tmpl.Stackable = 1;
    tmpl.RequiredLevel = requiredLevel;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.Bonding = NO_BIND;
    return tmpl;
}

WorldPacket BuildEquipmentSetSavePacket(uint64 setGuid, uint32 index, std::string const& name, std::string const& icon)
{
    WorldPacket pkt(CMSG_EQUIPMENT_SET_SAVE);
    pkt.appendPackGUID(setGuid);
    pkt << index;
    pkt << name;
    pkt << icon;
    for (uint32 slot = 0; slot < EQUIPMENT_SLOT_END; ++slot)
        pkt.appendPackGUID(uint64(1));

    return pkt;
}

WorldPacket BuildEquipmentSetUsePacket(std::array<ObjectGuid, EQUIPMENT_SLOT_END> const& slotGuids)
{
    WorldPacket pkt(CMSG_EQUIPMENT_SET_USE);
    for (uint32 slot = 0; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        pkt.appendPackGUID(slotGuids[slot].GetRawValue());
        pkt << uint8(0) << uint8(0);
    }

    return pkt;
}

std::array<ObjectGuid, EQUIPMENT_SLOT_END> MakeIgnoredSlots()
{
    std::array<ObjectGuid, EQUIPMENT_SLOT_END> slots{};
    for (auto& guid : slots)
        guid = ObjectGuid(uint64(1));

    return slots;
}

class EquipmentSetHandlersTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EquipmentSetPacketCapture::EnsureRegistered();

        TrinketTemplate = MakeArmorTemplate(TEST_EQSET_TRINKET_ENTRY, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_TRINKET, 80);
        HeadTemplate = MakeArmorTemplate(TEST_EQSET_HEAD_ENTRY, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_HEAD, 1);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        OldTemplateSize = templates->size();
        if (templates->size() <= TEST_EQSET_HEAD_ENTRY)
            templates->resize(TEST_EQSET_HEAD_ENTRY + 1);

        (*templates)[TEST_EQSET_TRINKET_ENTRY] = &TrinketTemplate;
        (*templates)[TEST_EQSET_HEAD_ENTRY] = &HeadTemplate;

        Tester = CreateTestPlayer(9601, "EqSetTester");
        Tester->SetName("EqSetTester");
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        Tester->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Tester->setTeamId(TEAM_ALLIANCE);
        Tester->SetLevel(80);
        Tester->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Tester);

        EquipmentSetPacketCapture::Session = Tester->GetSession();
        EquipmentSetPacketCapture::Clear();
    }

    void TearDown() override
    {
        EquipmentSetPacketCapture::Session = nullptr;
        EquipmentSetPacketCapture::Clear();

        if (Tester)
            ObjectAccessor::RemoveObject<Player>(Tester);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_EQSET_TRINKET_ENTRY] = nullptr;
        (*templates)[TEST_EQSET_HEAD_ENTRY] = nullptr;
        templates->resize(OldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    Item* AddItemToBackpack(uint32 entry)
    {
        ItemPosCountVec dest;
        if (Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) != EQUIP_ERR_OK)
            return nullptr;

        return Tester->StoreNewItem(dest, entry, true);
    }

    TestPlayer* Tester = nullptr;
    ItemTemplate TrinketTemplate{};
    ItemTemplate HeadTemplate{};
    std::size_t OldTemplateSize = 0;
};
}

// 10 Cyrillic characters (20 UTF-8 bytes) are within the client's 31-character limit and must be saved.
// cppcheck-suppress syntaxError
TEST_F(EquipmentSetHandlersTest, SaveAcceptsTenCyrillicCharacters)
{
    std::string const cyrillic10 = "\xD0\xA1\xD0\xBD\xD0\xB0\xD1\x80\xD1\x8F\xD0\xB6\xD0\xB5\xD0\xBD\xD0\xB8\xD0\xB5";
    ASSERT_EQ(cyrillic10.size(), 20u);

    WorldPacket pkt = BuildEquipmentSetSavePacket(0, 0, cyrillic10, "INV_Misc_QuestionMark");
    Tester->GetSession()->HandleEquipmentSetSave(pkt);

    ASSERT_EQ(EquipmentSetPacketCapture::SavedEvents.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::SavedEvents[0].Index, 0u);
    EXPECT_NE(EquipmentSetPacketCapture::SavedEvents[0].SetGuid, 0u);
}

// Up to 31 UTF-8 characters (ASCII or multibyte) are accepted; 32 UTF-8 characters are rejected.
// cppcheck-suppress syntaxError
TEST_F(EquipmentSetHandlersTest, SaveEnforcesThirtyOneUtf8CharacterLimit)
{
    std::string const ascii31(31, 'A');
    WorldPacket pktAscii31 = BuildEquipmentSetSavePacket(0, 0, ascii31, "INV_Misc_QuestionMark");
    Tester->GetSession()->HandleEquipmentSetSave(pktAscii31);
    ASSERT_EQ(EquipmentSetPacketCapture::SavedEvents.size(), 1u);

    // 31 two-byte Cyrillic 'А' (62 bytes, 31 UTF-8 characters)
    std::string cyrillic31;
    for (uint32 i = 0; i < 31; ++i)
        cyrillic31 += "\xD0\x90";

    ASSERT_EQ(cyrillic31.size(), 62u);
    WorldPacket pktCyr31 = BuildEquipmentSetSavePacket(0, 1, cyrillic31, "INV_Misc_QuestionMark");
    Tester->GetSession()->HandleEquipmentSetSave(pktCyr31);
    ASSERT_EQ(EquipmentSetPacketCapture::SavedEvents.size(), 2u);

    std::string const ascii32(32, 'A');
    WorldPacket pktAscii32 = BuildEquipmentSetSavePacket(0, 2, ascii32, "INV_Misc_QuestionMark");
    Tester->GetSession()->HandleEquipmentSetSave(pktAscii32);
    EXPECT_EQ(EquipmentSetPacketCapture::SavedEvents.size(), 2u);

    std::string const cyrillic32 = cyrillic31 + "\xD0\x90";
    WorldPacket pktCyr32 = BuildEquipmentSetSavePacket(0, 3, cyrillic32, "INV_Misc_QuestionMark");
    Tester->GetSession()->HandleEquipmentSetSave(pktCyr32);
    EXPECT_EQ(EquipmentSetPacketCapture::SavedEvents.size(), 2u);
}

// Renaming an existing set to a 10-character Cyrillic name (20 bytes) updates the stored set name.
// cppcheck-suppress syntaxError
TEST_F(EquipmentSetHandlersTest, RenameToLongUtf8NameUpdatesExistingSet)
{
    WorldPacket createPkt = BuildEquipmentSetSavePacket(0, 0, "Short", "INV_Misc_QuestionMark");
    Tester->GetSession()->HandleEquipmentSetSave(createPkt);
    ASSERT_EQ(EquipmentSetPacketCapture::SavedEvents.size(), 1u);
    uint64 const setGuid = EquipmentSetPacketCapture::SavedEvents[0].SetGuid;

    std::string const cyrillic10 = "\xD0\xA1\xD0\xBD\xD0\xB0\xD1\x80\xD1\x8F\xD0\xB6\xD0\xB5\xD0\xBD\xD0\xB8\xD0\xB5";
    WorldPacket renamePkt = BuildEquipmentSetSavePacket(setGuid, 0, cyrillic10, "INV_Misc_QuestionMark");
    Tester->GetSession()->HandleEquipmentSetSave(renamePkt);

    Tester->SendEquipmentSetList();
    ASSERT_EQ(EquipmentSetPacketCapture::LastList.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::LastList[0].Name, cyrillic10);
}

// Using a set with an item whose level requirement is not met must send a non-zero, non-4 result.
// cppcheck-suppress syntaxError
TEST_F(EquipmentSetHandlersTest, UseReportsFailureWhenItemRequiresHigherLevel)
{
    Item* trinket = AddItemToBackpack(TEST_EQSET_TRINKET_ENTRY);
    ASSERT_NE(trinket, nullptr);

    Tester->SetLevel(70);

    auto slots = MakeIgnoredSlots();
    slots[EQUIPMENT_SLOT_TRINKET1] = trinket->GetGUID();
    WorldPacket usePkt = BuildEquipmentSetUsePacket(slots);
    Tester->GetSession()->HandleEquipmentSetUse(usePkt);

    ASSERT_EQ(EquipmentSetPacketCapture::UseResults.size(), 1u);
    EXPECT_NE(EquipmentSetPacketCapture::UseResults[0], 0u);
    EXPECT_NE(EquipmentSetPacketCapture::UseResults[0], 4u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), nullptr);
    ASSERT_FALSE(EquipmentSetPacketCapture::EquipErrors.empty());
    EXPECT_EQ(EquipmentSetPacketCapture::EquipErrors.back(), uint8(EQUIP_ERR_CANT_EQUIP_LEVEL_I));
}

// When SwapItem fails after CanEquipItem(NULL_SLOT) passes (wrong target slot), result must be non-zero, non-4.
// cppcheck-suppress syntaxError
TEST_F(EquipmentSetHandlersTest, UseReportsFailureWhenSwapItemFails)
{
    Item* helm = AddItemToBackpack(TEST_EQSET_HEAD_ENTRY);
    ASSERT_NE(helm, nullptr);

    auto slots = MakeIgnoredSlots();
    slots[EQUIPMENT_SLOT_CHEST] = helm->GetGUID();
    WorldPacket usePkt = BuildEquipmentSetUsePacket(slots);
    Tester->GetSession()->HandleEquipmentSetUse(usePkt);

    ASSERT_EQ(EquipmentSetPacketCapture::UseResults.size(), 1u);
    EXPECT_NE(EquipmentSetPacketCapture::UseResults[0], 0u);
    EXPECT_NE(EquipmentSetPacketCapture::UseResults[0], 4u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), nullptr);
}

// Skipping a non-weapon slot in combat when it does not already match must report failure.
// cppcheck-suppress syntaxError
TEST_F(EquipmentSetHandlersTest, UseReportsFailureWhenSkippedInCombat)
{
    Item* helm = AddItemToBackpack(TEST_EQSET_HEAD_ENTRY);
    ASSERT_NE(helm, nullptr);

    Tester->SetUnitFlag(UNIT_FLAG_IN_COMBAT);

    auto slots = MakeIgnoredSlots();
    slots[EQUIPMENT_SLOT_HEAD] = helm->GetGUID();
    WorldPacket usePkt = BuildEquipmentSetUsePacket(slots);
    Tester->GetSession()->HandleEquipmentSetUse(usePkt);

    ASSERT_EQ(EquipmentSetPacketCapture::UseResults.size(), 1u);
    EXPECT_NE(EquipmentSetPacketCapture::UseResults[0], 0u);
    EXPECT_NE(EquipmentSetPacketCapture::UseResults[0], 4u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), nullptr);
}

// Failing CanUnequipItem when trying to clear an equipped slot must report failure.
// cppcheck-suppress syntaxError
TEST_F(EquipmentSetHandlersTest, UseReportsFailureWhenCanUnequipFails)
{
    Item* helm = AddItemToBackpack(TEST_EQSET_HEAD_ENTRY);
    ASSERT_NE(helm, nullptr);

    auto equipSlots = MakeIgnoredSlots();
    equipSlots[EQUIPMENT_SLOT_HEAD] = helm->GetGUID();
    WorldPacket equipPkt = BuildEquipmentSetUsePacket(equipSlots);
    Tester->GetSession()->HandleEquipmentSetUse(equipPkt);
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), helm);
    EquipmentSetPacketCapture::Clear();

    helm->m_lootGenerated = true;

    auto unequipSlots = MakeIgnoredSlots();
    unequipSlots[EQUIPMENT_SLOT_HEAD] = ObjectGuid::Empty;
    WorldPacket unequipPkt = BuildEquipmentSetUsePacket(unequipSlots);
    Tester->GetSession()->HandleEquipmentSetUse(unequipPkt);

    ASSERT_EQ(EquipmentSetPacketCapture::UseResults.size(), 1u);
    EXPECT_NE(EquipmentSetPacketCapture::UseResults[0], 0u);
    EXPECT_NE(EquipmentSetPacketCapture::UseResults[0], 4u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), helm);
}

// Requesting a non-existent item GUID must report failure without unequipping the current item.
// cppcheck-suppress syntaxError
TEST_F(EquipmentSetHandlersTest, UseReportsFailureWhenRequestedItemMissing)
{
    Item* helm = AddItemToBackpack(TEST_EQSET_HEAD_ENTRY);
    ASSERT_NE(helm, nullptr);

    auto equipSlots = MakeIgnoredSlots();
    equipSlots[EQUIPMENT_SLOT_HEAD] = helm->GetGUID();
    WorldPacket equipPkt = BuildEquipmentSetUsePacket(equipSlots);
    Tester->GetSession()->HandleEquipmentSetUse(equipPkt);
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), helm);
    EquipmentSetPacketCapture::Clear();

    auto missingSlots = MakeIgnoredSlots();
    missingSlots[EQUIPMENT_SLOT_HEAD] = ObjectGuid::Create<HighGuid::Item>(999999);
    WorldPacket missingPkt = BuildEquipmentSetUsePacket(missingSlots);
    Tester->GetSession()->HandleEquipmentSetUse(missingPkt);

    ASSERT_EQ(EquipmentSetPacketCapture::UseResults.size(), 1u);
    EXPECT_NE(EquipmentSetPacketCapture::UseResults[0], 0u);
    EXPECT_NE(EquipmentSetPacketCapture::UseResults[0], 4u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), helm);
}

// A complete swap (and re-using a set whose item is already equipped) must report result 0.
// cppcheck-suppress syntaxError
TEST_F(EquipmentSetHandlersTest, UseReportsSuccessWhenSwapCompletes)
{
    Item* trinket = AddItemToBackpack(TEST_EQSET_TRINKET_ENTRY);
    ASSERT_NE(trinket, nullptr);

    auto slots = MakeIgnoredSlots();
    slots[EQUIPMENT_SLOT_TRINKET1] = trinket->GetGUID();
    WorldPacket usePkt = BuildEquipmentSetUsePacket(slots);
    Tester->GetSession()->HandleEquipmentSetUse(usePkt);

    ASSERT_EQ(EquipmentSetPacketCapture::UseResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::UseResults[0], 0u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), trinket);

    EquipmentSetPacketCapture::Clear();
    WorldPacket reusePkt = BuildEquipmentSetUsePacket(slots);
    Tester->GetSession()->HandleEquipmentSetUse(reusePkt);

    ASSERT_EQ(EquipmentSetPacketCapture::UseResults.size(), 1u);
    EXPECT_EQ(EquipmentSetPacketCapture::UseResults[0], 0u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), trinket);
}
