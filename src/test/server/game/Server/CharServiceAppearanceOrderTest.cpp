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

#include "ByteBuffer.h"
#include "IntegrationTestFixture.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <string>
#include <utility>
#include <vector>

namespace
{
struct CapturedAppearancePacket
{
    uint16 Opcode;
    std::vector<uint8> Body;
};

struct TestCharCustomizeInfo : public CharacterCustomizeInfo
{
    TestCharCustomizeInfo(ObjectGuid guid, std::string name, uint8 gender, uint8 skin,
        uint8 face, uint8 hairStyle, uint8 hairColor, uint8 facialHair)
    {
        Guid = guid;
        Name = std::move(name);
        Gender = gender;
        Skin = skin;
        Face = face;
        HairStyle = hairStyle;
        HairColor = hairColor;
        FacialHair = facialHair;
    }
};

struct TestCharFactionChangeInfo : public CharacterFactionChangeInfo
{
    TestCharFactionChangeInfo(ObjectGuid guid, std::string name, uint8 gender, uint8 skin,
        uint8 face, uint8 hairStyle, uint8 hairColor, uint8 facialHair, uint8 race)
    {
        Guid = guid;
        Name = std::move(name);
        Gender = gender;
        Skin = skin;
        Face = face;
        HairStyle = hairStyle;
        HairColor = hairColor;
        FacialHair = facialHair;
        Race = race;
        FactionChange = true;
    }
};

class CharServicePacketCapture : public ServerScript
{
public:
    CharServicePacketCapture() : ServerScript("CharServicePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 opcode = packet.GetOpcode();
        if (opcode == SMSG_CHAR_CUSTOMIZE || opcode == SMSG_CHAR_FACTION_CHANGE)
        {
            std::vector<uint8> body;
            if (!packet.empty())
                body.assign(packet.contents(), packet.contents() + packet.size());

            Sent.push_back({ opcode, std::move(body) });
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CharServicePacketCapture();
    }

    inline static CharServicePacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<CapturedAppearancePacket> Sent;
};

class CharServiceAppearanceOrderTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharServicePacketCapture::EnsureRegistered();

        Session = new WorldSession(301, "CharServiceAcct", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        Session->InitRBACDataForTest();

        CharServicePacketCapture::Session = Session;
        CharServicePacketCapture::Sent.clear();
    }

    void TearDown() override
    {
        CharServicePacketCapture::Session = nullptr;
        CharServicePacketCapture::Sent.clear();

        IntegrationTestFixture::TearDown();
    }

    WorldSession* Session = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(CharServiceAppearanceOrderTest, CustomizeSuccessWritesClientAppearanceOrder)
{
    ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(42);
    TestCharCustomizeInfo info(guid, "Hero", GENDER_FEMALE, 2, 3, 4, 5, 6);

    Session->SendCharCustomize(RESPONSE_SUCCESS, &info);

    ASSERT_EQ(CharServicePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharServicePacketCapture::Sent[0].Opcode, SMSG_CHAR_CUSTOMIZE);

    ByteBuffer reply;
    reply.append(CharServicePacketCapture::Sent[0].Body.data(), CharServicePacketCapture::Sent[0].Body.size());

    uint8 result = 0;
    ObjectGuid replyGuid;
    std::string replyName;
    uint8 gender = 0;
    uint8 skin = 0;
    uint8 hairColor = 0;
    uint8 hairStyle = 0;
    uint8 facialHair = 0;
    uint8 face = 0;

    reply >> result >> replyGuid >> replyName >> gender >> skin >> hairColor >> hairStyle >> facialHair >> face;

    EXPECT_EQ(reply.rpos(), reply.size());
    EXPECT_EQ(result, uint8(RESPONSE_SUCCESS));
    EXPECT_EQ(replyGuid, guid);
    EXPECT_EQ(replyName, "Hero");
    EXPECT_EQ(gender, uint8(GENDER_FEMALE));
    EXPECT_EQ(skin, 2u);
    EXPECT_EQ(hairColor, 5u);
    EXPECT_EQ(hairStyle, 4u);
    EXPECT_EQ(facialHair, 6u);
    EXPECT_EQ(face, 3u);
}

// cppcheck-suppress syntaxError
TEST_F(CharServiceAppearanceOrderTest, FactionChangeSuccessWritesClientAppearanceOrder)
{
    ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(43);
    TestCharFactionChangeInfo info(guid, "Converted", GENDER_FEMALE, 2, 3, 4, 5, 6, RACE_UNDEAD_PLAYER);

    Session->SendCharFactionChange(RESPONSE_SUCCESS, &info);

    ASSERT_EQ(CharServicePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharServicePacketCapture::Sent[0].Opcode, SMSG_CHAR_FACTION_CHANGE);

    ByteBuffer reply;
    reply.append(CharServicePacketCapture::Sent[0].Body.data(), CharServicePacketCapture::Sent[0].Body.size());

    uint8 result = 0;
    ObjectGuid replyGuid;
    std::string replyName;
    uint8 gender = 0;
    uint8 skin = 0;
    uint8 hairColor = 0;
    uint8 hairStyle = 0;
    uint8 facialHair = 0;
    uint8 face = 0;
    uint8 race = 0;

    reply >> result >> replyGuid >> replyName >> gender >> skin >> hairColor >> hairStyle >> facialHair >> face >> race;

    EXPECT_EQ(reply.rpos(), reply.size());
    EXPECT_EQ(result, uint8(RESPONSE_SUCCESS));
    EXPECT_EQ(replyGuid, guid);
    EXPECT_EQ(replyName, "Converted");
    EXPECT_EQ(gender, uint8(GENDER_FEMALE));
    EXPECT_EQ(skin, 2u);
    EXPECT_EQ(hairColor, 5u);
    EXPECT_EQ(hairStyle, 4u);
    EXPECT_EQ(facialHair, 6u);
    EXPECT_EQ(face, 3u);
    EXPECT_EQ(race, uint8(RACE_UNDEAD_PLAYER));
}
