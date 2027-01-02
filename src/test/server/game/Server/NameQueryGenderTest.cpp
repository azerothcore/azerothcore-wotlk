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
#include "CharacterCache.h"
#include "Define.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "QueryPackets.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr ObjectGuid::LowType VIEWER_GUID_LOW = 909801;
constexpr ObjectGuid::LowType TARGET_GUID_LOW = 909802;
constexpr char const* TARGET_NAME = "Shapeshifter";

struct DecodedNameQueryResponse
{
    ObjectGuid Guid;
    uint8 NameUnknown = 1;
    std::string Name;
    std::string RealmName;
    uint8 Race = RACE_NONE;
    uint8 Sex = GENDER_NONE;
    uint8 Class = CLASS_NONE;
    uint8 Declined = 1;
};

class NameQueryCapture : public ServerScript
{
public:
    NameQueryCapture() : ServerScript("NameQueryGenderCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Session && session == Session && packet.GetOpcode() == SMSG_NAME_QUERY_RESPONSE)
            Sent.push_back(packet);
    }

    static void Start(WorldSession const* session)
    {
        if (!Instance)
            Instance = new NameQueryCapture();

        Sent.clear();
        Session = session;
    }

    inline static NameQueryCapture* Instance = nullptr;
    inline static WorldSession const* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

class NameQueryGenderTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Viewer = CreateTestPlayer(VIEWER_GUID_LOW, "NameViewer");
        Target = CreateTestPlayer(TARGET_GUID_LOW, TARGET_NAME);
        Target->SetName(TARGET_NAME);
        Target->SetRaceForTest(RACE_NIGHTELF);
        Target->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_NIGHTELF);
        Target->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DRUID);
        ObjectAccessor::AddObject<Player>(Target);

        NameQueryCapture::Start(Viewer->GetSession());
    }

    void TearDown() override
    {
        NameQueryCapture::Start(nullptr);

        if (Target)
        {
            if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByGuid(Target->GetGUID()))
            {
                std::string const name = entry->Name;
                sCharacterCache->DeleteCharacterCacheEntry(Target->GetGUID(), name);
            }

            ObjectAccessor::RemoveObject<Player>(Target);
        }

        IntegrationTestFixture::TearDown();
    }

    void SetupTargetGenders(uint8 cachedSex, uint8 nativeGender, uint8 displayGender)
    {
        sCharacterCache->AddCharacterCacheEntry(
            Target->GetGUID(), TARGET_GUID_LOW, TARGET_NAME, cachedSex, RACE_NIGHTELF, CLASS_DRUID, 80);
        Target->SetByteValue(PLAYER_BYTES_3, PLAYER_BYTES_3_OFFSET_GENDER, nativeGender);
        // Active display models overwrite the unit gender byte in UNIT_FIELD_BYTES_0
        Target->SetByteValue(UNIT_FIELD_BYTES_0, 2, displayGender);
    }

    DecodedNameQueryResponse QueryTargetName()
    {
        NameQueryCapture::Sent.clear();

        WorldPacket raw(CMSG_NAME_QUERY, 8);
        raw << Target->GetGUID();
        WorldPackets::Query::NameQuery query(std::move(raw));
        query.Read();
        Viewer->GetSession()->HandleNameQueryOpcode(query);

        DecodedNameQueryResponse decoded;
        EXPECT_EQ(NameQueryCapture::Sent.size(), 1u);
        if (NameQueryCapture::Sent.empty())
            return decoded;

        WorldPacket packet(NameQueryCapture::Sent[0]);
        packet >> decoded.Guid.ReadAsPacked();
        packet >> decoded.NameUnknown;
        packet >> decoded.Name;
        packet >> decoded.RealmName;
        packet >> decoded.Race;
        packet >> decoded.Sex;
        packet >> decoded.Class;
        packet >> decoded.Declined;
        EXPECT_EQ(packet.rpos(), packet.size());
        return decoded;
    }

    TestPlayer* Viewer = nullptr;
    TestPlayer* Target = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(NameQueryGenderTest, MalePlayerInFemaleModelKeepsMaleGender)
{
    SetupTargetGenders(GENDER_MALE, GENDER_MALE, GENDER_FEMALE);

    DecodedNameQueryResponse const response = QueryTargetName();
    EXPECT_EQ(response.Guid, Target->GetGUID());
    EXPECT_EQ(response.NameUnknown, 0u);
    EXPECT_EQ(response.Name, TARGET_NAME);
    EXPECT_TRUE(response.RealmName.empty());
    EXPECT_EQ(response.Race, RACE_NIGHTELF);
    EXPECT_EQ(response.Sex, GENDER_MALE);
    EXPECT_EQ(response.Class, CLASS_DRUID);
    EXPECT_EQ(response.Declined, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(NameQueryGenderTest, FemalePlayerInGenderlessModelKeepsFemaleGender)
{
    SetupTargetGenders(GENDER_FEMALE, GENDER_FEMALE, GENDER_NONE);

    DecodedNameQueryResponse const response = QueryTargetName();
    EXPECT_EQ(response.Guid, Target->GetGUID());
    EXPECT_EQ(response.NameUnknown, 0u);
    EXPECT_EQ(response.Name, TARGET_NAME);
    EXPECT_TRUE(response.RealmName.empty());
    EXPECT_EQ(response.Race, RACE_NIGHTELF);
    EXPECT_EQ(response.Sex, GENDER_FEMALE);
    EXPECT_EQ(response.Class, CLASS_DRUID);
    EXPECT_EQ(response.Declined, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(NameQueryGenderTest, GenderChangeWhileTransformedUsesNativeGender)
{
    SetupTargetGenders(GENDER_MALE, GENDER_FEMALE, GENDER_NONE);

    DecodedNameQueryResponse const response = QueryTargetName();
    EXPECT_EQ(response.Guid, Target->GetGUID());
    EXPECT_EQ(response.NameUnknown, 0u);
    EXPECT_EQ(response.Sex, GENDER_FEMALE);
}
