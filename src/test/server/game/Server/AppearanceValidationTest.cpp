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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Field.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "QueryResult.h"
#include "RaceMgr.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstdlib>
#include <initializer_list>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
struct Look
{
    uint8 Race;
    uint8 Class;
    uint8 Gender;
    uint8 Skin;
    uint8 Face;
    uint8 HairStyle;
    uint8 HairColor;
    uint8 FacialHair;
};

bool IsValidLook(Look const& look, bool create = false)
{
    return Player::ValidateAppearance(look.Race, look.Class, look.Gender,
        look.HairStyle, look.HairColor, look.Face, look.FacialHair, look.Skin, create);
}

struct TestChangeInfo : public CharacterFactionChangeInfo
{
    TestChangeInfo(ObjectGuid guid, uint8 race, bool factionChange, uint8 gender, uint8 skin, uint8 hairStyle)
    {
        Guid = guid;
        Name = "Custhero";
        Race = race;
        FactionChange = factionChange;
        Gender = gender;
        Skin = skin;
        HairStyle = hairStyle;
    }
};

class RawResultField : public Field
{
public:
    RawResultField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetByteValue(reinterpret_cast<char const*>(data), length);
    }
};

// Single-row result matching HandleCharCustomizeCallback (0=name, 4=at_login)
// and HandleCharFactionOrRaceChangeCallback (0=at_login, 1=name, 2=money).
class SingleRowResultSet : public PreparedResultSet
{
public:
    SingleRowResultSet(uint16 atLoginFlags, uint32 money, bool forCustomize)
        : PreparedResultSet(nullptr, nullptr, 0, 0), _atLoginFlags(atLoginFlags), _money(money)
    {
        m_fieldCount = 5;
        m_rowCount = 1;
        m_fieldMetadata.resize(m_fieldCount);
        m_rows.resize(m_fieldCount);

        uint32 const flagsIndex = forCustomize ? 4u : 0u;
        uint32 const nameIndex = forCustomize ? 0u : 1u;

        SetField(flagsIndex, DatabaseFieldTypes::Int16, &_atLoginFlags, sizeof(_atLoginFlags));
        SetField(nameIndex, DatabaseFieldTypes::Binary, _name.c_str(), uint32(_name.size()));
        SetField(2, DatabaseFieldTypes::Int32, &_money, sizeof(_money));
    }

private:
    void SetField(uint32 index, DatabaseFieldTypes type, void const* data, uint32 length)
    {
        m_fieldMetadata[index].Type = type;
        m_rows[index] = RawResultField(data, length, &m_fieldMetadata[index]);
    }

    std::string _name = "Custhero";
    uint16 _atLoginFlags;
    uint32 _money;
};

class AppearancePacketCapture : public ServerScript
{
public:
    AppearancePacketCapture() : ServerScript("AppearancePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_CHAR_CUSTOMIZE || opcode == SMSG_CHAR_FACTION_CHANGE || opcode == SMSG_BARBER_SHOP_RESULT)
        {
            uint8 const firstByte = packet.empty() ? uint8(0xFF) : packet.contents()[0];
            Sent.emplace_back(opcode, firstByte);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new AppearancePacketCapture();
    }

    inline static AppearancePacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<std::pair<uint16, uint8>> Sent;
};

class AppearanceValidationTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        _savedSections = sCharSectionMap;
        _savedFacialHairs = sCharFacialHairMap;
        _savedMaxRaces = sRaceMgr->GetMaxRaces();

        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            GTEST_SKIP() << "AC_DATA_DIR is not set";

        std::string const dbcDir = std::string(dataDir) + "/dbc/";
        if (!Sections.Load((dbcDir + "CharSections.dbc").c_str()) ||
            !FacialHairs.Load((dbcDir + "CharacterFacialHairStyles.dbc").c_str()) ||
            !Races.Load((dbcDir + "ChrRaces.dbc").c_str()))
            GTEST_SKIP() << "no client data in " << dbcDir;

        sCharSectionMap.clear();
        sCharFacialHairMap.clear();

        for (CharacterFacialHairStylesEntry const* entry : FacialHairs)
        {
            if (IsPlayableRace(entry->RaceID))
            {
                uint32 const key = entry->RaceID | (entry->SexID << 8) | (entry->VariationID << 16);
                sCharFacialHairMap.insert({ key, entry });
            }
        }

        for (CharSectionsEntry const* entry : Sections)
        {
            if (IsPlayableRace(entry->RaceID))
            {
                uint32 const key = entry->BaseSection | (entry->SexID << 8) | (entry->RaceID << 16);
                sCharSectionMap.insert({ key, entry });
            }
        }

        AppearancePacketCapture::EnsureRegistered();
        AppearancePacketCapture::Session = nullptr;
        AppearancePacketCapture::Sent.clear();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedOperations();
    }

    void TearDown() override
    {
        AppearancePacketCapture::Session = nullptr;
        AppearancePacketCapture::Sent.clear();
        DrainQueuedOperations();

        for (uint8 race : _addedPlayerInfoRaces)
            sObjectMgr->SetPlayerInfoForTest(race, CLASS_WARRIOR, nullptr);

        _addedPlayerInfoRaces.clear();
        sRaceMgr->SetMaxRaces(_savedMaxRaces);

        if (_cachedGuid)
            sCharacterCache->DeleteCharacterCacheEntry(_cachedGuid, "Custhero");

        for (uint32 styleId : _addedBarberStyleIds)
            sBarberShopStyleStore.SetEntry(styleId, nullptr);

        _addedBarberStyleIds.clear();

        for (uint32 race : _addedRaces)
            sChrRacesStore.SetEntry(race, nullptr);

        _addedRaces.clear();

        if (_addedWarriorClass)
            sChrClassesStore.SetEntry(CLASS_WARRIOR, nullptr);

        sCharSectionMap = std::move(_savedSections);
        sCharFacialHairMap = std::move(_savedFacialHairs);
        IntegrationTestFixture::TearDown();
    }

    bool IsPlayableRace(uint32 raceId) const
    {
        ChrRacesEntry const* race = Races.LookupEntry(raceId);
        return race && !(race->Flags & CHRRACES_FLAGS_NOT_PLAYABLE);
    }

    // Character-select session (no player); leaked like the fixture's sessions.
    WorldSession* MakeCharSelectSession(uint32 accountId)
    {
        auto* session = new WorldSession(accountId, "AppearAcct", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();
        AppearancePacketCapture::Session = session;
        return session;
    }

    void AddCachedWarrior(ObjectGuid guid, uint32 accountId)
    {
        _cachedGuid = guid;
        sCharacterCache->AddCharacterCacheEntry(
            guid, accountId, "Custhero", GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);
    }

    void EnsureRaceAndWarriorLoaded(std::initializer_list<uint8> raceIds)
    {
        for (uint8 race : raceIds)
        {
            if (!sChrRacesStore.LookupEntry(race))
            {
                sChrRacesStore.SetEntry(race, new ChrRacesEntry{ *Races.AssertEntry(race) });
                _addedRaces.push_back(race);
            }
        }

        if (!sChrClassesStore.LookupEntry(CLASS_WARRIOR))
        {
            auto* classEntry = new ChrClassesEntry{};
            classEntry->ClassID = CLASS_WARRIOR;
            sChrClassesStore.SetEntry(CLASS_WARRIOR, classEntry);
            _addedWarriorClass = true;
        }
    }

    void AddWarriorPlayerInfo(uint8 race)
    {
        sObjectMgr->SetPlayerInfoForTest(race, CLASS_WARRIOR, &_dummyPlayerInfo);
        _addedPlayerInfoRaces.push_back(race);
    }

    void AddBarberStyle(uint32 id, uint32 type, uint8 race, uint8 gender, uint32 styleData)
    {
        auto* style = new BarberShopStyleEntry{};
        style->Id = id;
        style->type = type;
        style->race = race;
        style->gender = gender;
        style->hair_id = styleData;
        sBarberShopStyleStore.SetEntry(id, style);
        _addedBarberStyleIds.push_back(id);
    }

    static size_t DrainQueuedOperations()
    {
        size_t count = 0;
        while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
        {
            ++count;
            delete operation;
        }

        return count;
    }

    static uint8 LastResponse(uint16 opcode)
    {
        auto const& sent = AppearancePacketCapture::Sent;
        if (sent.empty() || sent.back().first != opcode)
            return 0xFF;

        return sent.back().second;
    }

    DBCStorage<CharSectionsEntry> Sections{ CharSectionsEntryfmt };
    DBCStorage<CharacterFacialHairStylesEntry> FacialHairs{ CharacterFacialHairStylesfmt };
    DBCStorage<ChrRacesEntry> Races{ ChrRacesEntryfmt };

private:
    CharSectionMap _savedSections;
    CharFacialHairMap _savedFacialHairs;
    uint8 _savedMaxRaces = 0;
    PlayerInfo _dummyPlayerInfo{};
    ObjectGuid _cachedGuid;
    std::vector<uint8> _addedPlayerInfoRaces;
    std::vector<uint32> _addedBarberStyleIds;
    std::vector<uint32> _addedRaces;
    bool _addedWarriorClass = false;
};
}

// cppcheck-suppress syntaxError
TEST_F(AppearanceValidationTest, RejectsInvalidSectionRulesAndLimitsBarberHair)
{
    struct LookCase
    {
        Look Appearance;
        bool ForCreate;
        bool Expected;
    };

    LookCase const cases[] =
    {
        // Skin does not exist for the race
        { { RACE_HUMAN, CLASS_WARRIOR, GENDER_MALE, 12, 0, 0, 0, 0 }, true, false },
        // Face belongs to regular classes, not death knights
        { { RACE_HUMAN, CLASS_DEATH_KNIGHT, GENDER_MALE, 0, 0, 0, 0, 0 }, true, false },
        // Death knight face on a shared skin
        { { RACE_HUMAN, CLASS_DEATH_KNIGHT, GENDER_MALE, 0, 12, 0, 0, 0 }, true, true },
        // Skin belongs to death knights
        { { RACE_HUMAN, CLASS_WARRIOR, GENDER_MALE, 10, 0, 0, 0, 0 }, false, false },
        // Hair color belongs to creatures
        { { RACE_TAUREN, CLASS_WARRIOR, GENDER_MALE, 0, 0, 0, 3, 0 }, false, false },
        // Barbershop hairstyle is not offered at creation
        { { RACE_HUMAN, CLASS_WARRIOR, GENDER_MALE, 0, 0, 12, 0, 0 }, true, false },
        // Barbershop hairstyle is accepted outside creation
        { { RACE_HUMAN, CLASS_WARRIOR, GENDER_MALE, 0, 0, 12, 0, 0 }, false, true },
        // Facial hair exists for a gender without section-2 rows
        { { RACE_HUMAN, CLASS_WARRIOR, GENDER_FEMALE, 0, 0, 0, 0, 6 }, true, true },
        // Facial hair style does not exist for the race and gender
        { { RACE_HUMAN, CLASS_WARRIOR, GENDER_FEMALE, 0, 0, 0, 0, 7 }, true, false },
        // Gender does not exist
        { { RACE_HUMAN, CLASS_WARRIOR, 2, 0, 0, 0, 0, 0 }, false, false }
    };

    for (LookCase const& testCase : cases)
        EXPECT_EQ(IsValidLook(testCase.Appearance, testCase.ForCreate), testCase.Expected);
}

// cppcheck-suppress syntaxError
TEST_F(AppearanceValidationTest, CustomizeRefusesInvalidLookAndKeepsBarberHair)
{
    WorldSession* session = MakeCharSelectSession(401);
    ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(9801);
    AddCachedWarrior(guid, 401);

    struct CustomizeCase
    {
        uint8 Gender;
        uint8 Skin;
        uint8 HairStyle;
        uint8 ExpectedResult;
    };

    CustomizeCase const cases[] =
    {
        // Gender does not exist
        { 2, 0, 0, CHAR_CREATE_ERROR },
        // Skin does not exist for the race
        { GENDER_MALE, 12, 0, CHAR_CREATE_ERROR },
        // Barbershop hairstyle is kept during customize
        { GENDER_MALE, 0, 12, RESPONSE_SUCCESS }
    };

    for (CustomizeCase const& testCase : cases)
    {
        AppearancePacketCapture::Sent.clear();
        auto info = std::make_shared<TestChangeInfo>(
            guid, RACE_HUMAN, false, testCase.Gender, testCase.Skin, testCase.HairStyle);
        auto result = std::make_shared<SingleRowResultSet>(uint16(AT_LOGIN_CUSTOMIZE), 0u, true);

        session->HandleCharCustomizeCallback(info, result);

        ASSERT_EQ(AppearancePacketCapture::Sent.size(), 1u);
        EXPECT_EQ(LastResponse(SMSG_CHAR_CUSTOMIZE), testCase.ExpectedResult);
        if (testCase.ExpectedResult == RESPONSE_SUCCESS)
        {
            EXPECT_GT(DrainQueuedOperations(), 0u);
        }
        else
        {
            EXPECT_EQ(DrainQueuedOperations(), 0u);
        }
    }
}

// cppcheck-suppress syntaxError
TEST_F(AppearanceValidationTest, RaceAndFactionChangeRefusesInvalidLookAndKeepsBarberHair)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHANGE_FACTION_MAX_MONEY)).WillByDefault(Return(1u));
    EnsureRaceAndWarriorLoaded({ RACE_HUMAN, RACE_DWARF, RACE_ORC });
    sRaceMgr->SetMaxRaces(uint8(RACE_DRAENEI + 1));
    AddWarriorPlayerInfo(RACE_DWARF);
    AddWarriorPlayerInfo(RACE_ORC);

    WorldSession* session = MakeCharSelectSession(402);
    ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(9802);
    AddCachedWarrior(guid, 402);

    struct RaceChangeCase
    {
        uint8 TargetRace;
        bool FactionChange;
        uint8 Gender;
        uint8 Skin;
        uint8 HairStyle;
        uint8 ExpectedResult;
    };

    RaceChangeCase const cases[] =
    {
        // Gender does not exist
        { RACE_DWARF, false, 2, 0, 0, CHAR_CREATE_ERROR },
        // Skin does not exist for the target race
        { RACE_ORC, true, GENDER_MALE, 15, 0, CHAR_CREATE_ERROR },
        // Barbershop hairstyle passes the look check and reaches the gold limit check
        { RACE_DWARF, false, GENDER_MALE, 0, 12, CHAR_CREATE_CHARACTER_GOLD_LIMIT }
    };

    for (RaceChangeCase const& testCase : cases)
    {
        AppearancePacketCapture::Sent.clear();
        uint16 const atLoginFlag = testCase.FactionChange
            ? uint16(AT_LOGIN_CHANGE_FACTION) : uint16(AT_LOGIN_CHANGE_RACE);
        auto info = std::make_shared<TestChangeInfo>(
            guid, testCase.TargetRace, testCase.FactionChange, testCase.Gender, testCase.Skin, testCase.HairStyle);
        auto result = std::make_shared<SingleRowResultSet>(atLoginFlag, 10u, false);

        session->HandleCharFactionOrRaceChangeCallback(info, result);

        ASSERT_EQ(AppearancePacketCapture::Sent.size(), 1u);
        EXPECT_EQ(LastResponse(SMSG_CHAR_FACTION_CHANGE), testCase.ExpectedResult);
    }
}

// cppcheck-suppress syntaxError
TEST_F(AppearanceValidationTest, BarberShopRefusesInvalidHairColor)
{
    TestPlayer* player = CreateTestPlayer(403, "Barberhero");
    player->setRace(RACE_TAUREN);
    player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    player->SetByteValue(UNIT_FIELD_BYTES_0, 2, GENDER_MALE);
    player->SetByteValue(PLAYER_BYTES, PLAYER_BYTES_OFFSET_SKIN_ID, 0);
    player->SetByteValue(PLAYER_BYTES, PLAYER_BYTES_OFFSET_FACE_ID, 0);

    AppearancePacketCapture::Session = player->GetSession();
    AddBarberStyle(9901, 0, RACE_TAUREN, GENDER_MALE, 8);
    AddBarberStyle(9902, 2, RACE_TAUREN, GENDER_MALE, 0);

    struct BarberCase
    {
        uint32 HairColor;
        bool ExpectReply;
    };

    BarberCase const cases[] =
    {
        // Hair color belongs to creatures
        { 3u, false },
        // Hair colors that do not exist for the race
        { 200u, false },
        { 256u, false },
        // Valid hair color with the kept skin color
        { 0u, true }
    };

    for (BarberCase const& testCase : cases)
    {
        AppearancePacketCapture::Sent.clear();
        WorldPacket packet(CMSG_ALTER_APPEARANCE, 16);
        packet << uint32(9901) << testCase.HairColor << uint32(9902) << uint32(0);

        player->GetSession()->HandleAlterAppearance(packet);

        EXPECT_EQ(AppearancePacketCapture::Sent.size(), testCase.ExpectReply ? 1u : 0u);
    }
}
