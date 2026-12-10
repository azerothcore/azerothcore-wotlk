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
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <string>
#include <vector>

namespace
{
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
    }

    inline static EquipmentSetPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<EquipmentSetSavedEvent> SavedEvents;
    inline static std::vector<EquipmentSetListEntry> LastList;
};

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

class EquipmentSetHandlersTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EquipmentSetPacketCapture::EnsureRegistered();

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

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Tester = nullptr;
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
