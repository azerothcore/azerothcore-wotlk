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
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Field.h"
#include "IdleMovementGenerator.h"
#include "ItemTemplate.h"
#include "MapMgr.h"
#include "MovementGenerator.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "QueryResult.h"
#include "RaceMgr.h"
#include "ScriptDefines/AccountScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Transaction.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <array>
#include <cstddef>
#include <deque>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace
{
struct CapturedCharPacket
{
    uint16 Opcode;
    std::vector<uint8> Body;
};

struct TestFactionChangeInfo : public CharacterFactionChangeInfo
{
    TestFactionChangeInfo(ObjectGuid guid, std::string name, uint8 race, bool factionChange,
        uint8 gender = GENDER_MALE)
    {
        Guid = guid;
        Name = std::move(name);
        Race = race;
        FactionChange = factionChange;
        Gender = gender;
    }
};

class CharCreatePacketCapture : public ServerScript
{
public:
    CharCreatePacketCapture() : ServerScript("CharCreatePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 opcode = packet.GetOpcode();
        if (opcode == SMSG_CHAR_CREATE || opcode == SMSG_CHAR_FACTION_CHANGE)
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
            Instance = new CharCreatePacketCapture();
    }

    inline static CharCreatePacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<CapturedCharPacket> Sent;
};

// Registered without hooks: it only sets up the account hook list the last creation step reads
class CharCreateAccountScript : public AccountScript
{
public:
    CharCreateAccountScript() : AccountScript("CharCreateAccountScript") { }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CharCreateAccountScript();
    }

    inline static CharCreateAccountScript* Instance = nullptr;
};

template <class T>
size_t DrainQueuedOperations(DatabaseWorkerPool<T>& db)
{
    size_t count = 0;
    while (SQLOperation* op = db.PopQueuedOperationForTest())
    {
        ++count;
        delete op;
    }

    return count;
}

// Answers the oldest queued query of db with result, as a worker would; returns its statement index.
template <class T>
uint32 AnswerQueuedQuery(DatabaseWorkerPool<T>& db, PreparedQueryResult result)
{
    std::unique_ptr<SQLOperation> op(db.PopQueuedOperationForTest());
    auto* task = dynamic_cast<PreparedStatementTask*>(op.get());
    if (!task)
        return 0xFFFFFFFF;

    task->SetResultForTest(std::move(result));
    return task->GetStatementForTest()->GetIndex();
}

WorldPacket MakeCreatePacket(std::string const& name, uint8 gender = GENDER_MALE, uint8 skin = 0, uint8 hairStyle = 0)
{
    WorldPacket packet(CMSG_CHAR_CREATE, 32);
    packet << name;
    packet << uint8(RACE_HUMAN) << uint8(CLASS_PRIEST) << gender;
    packet << skin << uint8(0) << hairStyle << uint8(0) << uint8(0) << uint8(0);
    return packet;
}

class TestField : public ::Field
{
public:
    TestField(char const* data, uint32 length, QueryResultFieldMetadata const* fieldMeta)
    {
        SetMetadata(fieldMeta);
        SetByteValue(data, length);
    }
};

struct FactionChangeDbRow
{
    uint16 AtLogin;
    std::string Titles;
    uint32 Money;
};

class InMemoryFactionChangeResultSet : public PreparedResultSet
{
public:
    explicit InMemoryFactionChangeResultSet(FactionChangeDbRow row)
        : PreparedResultSet(nullptr, nullptr, 0, 0), _row(std::move(row))
    {
        m_fieldCount = 3;
        m_rowCount = 1;
        m_rowPosition = 0;
        m_fieldMetadata.resize(3);
        m_fieldMetadata[0].Index = 0;
        m_fieldMetadata[0].Type = DatabaseFieldTypes::Int16;
        m_fieldMetadata[0].TypeName = "SMALLINT";
        m_fieldMetadata[1].Index = 1;
        m_fieldMetadata[1].Type = DatabaseFieldTypes::Binary;
        m_fieldMetadata[1].TypeName = "TEXT";
        m_fieldMetadata[2].Index = 2;
        m_fieldMetadata[2].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[2].TypeName = "INT";
        m_rows.resize(3);
        m_rows[0] = TestField(reinterpret_cast<char const*>(&_row.AtLogin), sizeof(uint16), &m_fieldMetadata[0]);
        m_rows[1] = TestField(_row.Titles.data(), uint32(_row.Titles.size()), &m_fieldMetadata[1]);
        m_rows[2] = TestField(reinterpret_cast<char const*>(&_row.Money), sizeof(uint32), &m_fieldMetadata[2]);
    }

private:
    FactionChangeDbRow _row;
};

struct CharCreateInfoDbRow
{
    uint8 Level;
    uint8 Race;
    uint8 Class;
};

class InMemoryCharCreateInfoResultSet : public PreparedResultSet
{
public:
    explicit InMemoryCharCreateInfoResultSet(std::vector<CharCreateInfoDbRow> rows)
        : PreparedResultSet(nullptr, nullptr, 0, 0), _rows(std::move(rows))
    {
        m_fieldCount = 3;
        m_rowCount = _rows.size();
        m_rowPosition = 0;
        m_fieldMetadata.resize(3);
        for (uint32 c = 0; c < 3; ++c)
        {
            m_fieldMetadata[c].Index = c;
            m_fieldMetadata[c].Type = DatabaseFieldTypes::Int8;
            m_fieldMetadata[c].TypeName = "TINYINT";
        }
        m_rows.resize(_rows.size() * 3);
        for (std::size_t i = 0; i < _rows.size(); ++i)
        {
            m_rows[i * 3 + 0] = TestField(reinterpret_cast<char const*>(&_rows[i].Level), 1, &m_fieldMetadata[0]);
            m_rows[i * 3 + 1] = TestField(reinterpret_cast<char const*>(&_rows[i].Race), 1, &m_fieldMetadata[1]);
            m_rows[i * 3 + 2] = TestField(reinterpret_cast<char const*>(&_rows[i].Class), 1, &m_fieldMetadata[2]);
        }
    }

private:
    std::vector<CharCreateInfoDbRow> _rows;
};

// Parameter index of `cinematic` in CHAR_INS_CHARACTER (Player::_SaveCharacter)
constexpr std::size_t CHAR_INS_CINEMATIC_INDEX = 30;

uint8 PopInsertedCinematic()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        std::unique_ptr<SQLOperation> guard(op);
        auto* txTask = dynamic_cast<TransactionTask*>(op);
        if (!txTask || !txTask->GetTransactionForTest())
            continue;

        for (SQLElementData const& elem : txTask->GetTransactionForTest()->GetQueriesForTest())
        {
            if (elem.type != SQL_ELEMENT_PREPARED)
                continue;

            PreparedStatementBase* stmt = std::get<PreparedStatementBase*>(elem.element);
            if (!stmt || stmt->GetIndex() != uint32(CHAR_INS_CHARACTER))
                continue;

            auto const& params = stmt->GetParameters();
            if (params.size() > CHAR_INS_CINEMATIC_INDEX)
                return std::get<uint8>(params[CHAR_INS_CINEMATIC_INDEX].data);
        }
    }

    return 0xFF;
}

struct CharEnumDbRow
{
    uint32 Guid = 500;
    std::string Name = "GlowHero";
    uint8 Race = RACE_HUMAN;
    uint8 Class = CLASS_PRIEST;
    uint8 Gender = GENDER_MALE;
    uint8 Skin = 0;
    uint8 Face = 0;
    uint8 HairStyle = 0;
    uint8 HairColor = 0;
    uint8 FacialStyle = 0;
    uint8 Level = 80;
    uint16 Zone = 12;
    uint16 Map = 0;
    float PosX = 0.0f;
    float PosY = 0.0f;
    float PosZ = 0.0f;
    uint32 GuildId = 0;
    uint32 PlayerFlags = 0;
    uint16 AtLogin = 0;
    uint32 PetEntry = 0;
    uint32 PetModelId = 0;
    uint16 PetLevel = 0;
    std::string EquipmentCache;
    uint32 BannedGuid = 0;
    uint16 ExtraFlags = 0;
    std::string DeclinedGenitive;
};

class InMemoryCharEnumResultSet : public PreparedResultSet
{
public:
    explicit InMemoryCharEnumResultSet(CharEnumDbRow row)
        : PreparedResultSet(nullptr, nullptr, 0, 0), _row(std::move(row))
    {
        m_fieldCount = 26;
        m_rowCount = 1;
        m_rowPosition = 0;
        m_fieldMetadata.resize(26);
        m_rows.resize(26);

        SetInt32(0, _row.Guid);
        SetString(1, _row.Name);
        SetInt8(2, _row.Race);
        SetInt8(3, _row.Class);
        SetInt8(4, _row.Gender);
        SetInt8(5, _row.Skin);
        SetInt8(6, _row.Face);
        SetInt8(7, _row.HairStyle);
        SetInt8(8, _row.HairColor);
        SetInt8(9, _row.FacialStyle);
        SetInt8(10, _row.Level);
        SetInt16(11, _row.Zone);
        SetInt16(12, _row.Map);
        SetFloat(13, _row.PosX);
        SetFloat(14, _row.PosY);
        SetFloat(15, _row.PosZ);
        SetInt32(16, _row.GuildId);
        SetInt32(17, _row.PlayerFlags);
        SetInt16(18, _row.AtLogin);
        SetInt32(19, _row.PetEntry);
        SetInt32(20, _row.PetModelId);
        SetInt16(21, _row.PetLevel);
        SetString(22, _row.EquipmentCache);
        SetInt32(23, _row.BannedGuid);
        SetInt16(24, _row.ExtraFlags);
        SetString(25, _row.DeclinedGenitive);
    }

private:
    void SetInt8(uint32 idx, uint8 const& val)
    {
        SetValue(idx, DatabaseFieldTypes::Int8, "TINYINT", reinterpret_cast<char const*>(&val), sizeof(uint8));
    }

    void SetInt16(uint32 idx, uint16 const& val)
    {
        SetValue(idx, DatabaseFieldTypes::Int16, "SMALLINT", reinterpret_cast<char const*>(&val), sizeof(uint16));
    }

    void SetInt32(uint32 idx, uint32 const& val)
    {
        SetValue(idx, DatabaseFieldTypes::Int32, "INT", reinterpret_cast<char const*>(&val), sizeof(uint32));
    }

    void SetFloat(uint32 idx, float const& val)
    {
        SetValue(idx, DatabaseFieldTypes::Float, "FLOAT", reinterpret_cast<char const*>(&val), sizeof(float));
    }

    void SetString(uint32 idx, std::string const& val)
    {
        SetValue(idx, DatabaseFieldTypes::Binary, "TEXT", val.data(), uint32(val.size()));
    }

    void SetValue(uint32 idx, DatabaseFieldTypes type, char const* typeName, char const* data, uint32 size)
    {
        m_fieldMetadata[idx].Index = idx;
        m_fieldMetadata[idx].Type = type;
        m_fieldMetadata[idx].TypeName = typeName;
        m_rows[idx] = TestField(data, size, &m_fieldMetadata[idx]);
    }

    CharEnumDbRow _row;
};

struct EnumEquipmentSlot
{
    uint32 DisplayId = 0;
    uint8 InventoryType = 0;
    uint32 EnchantVisual = 0;
};

std::array<EnumEquipmentSlot, INVENTORY_SLOT_BAG_END> ReadEnumEquipment(WorldPacket& data)
{
    ObjectGuid guid;
    std::string name;
    uint8 race = 0;
    uint8 playerClass = 0;
    uint8 gender = 0;
    uint8 skin = 0;
    uint8 face = 0;
    uint8 hairStyle = 0;
    uint8 hairColor = 0;
    uint8 facialStyle = 0;
    uint8 level = 0;
    uint32 zone = 0;
    uint32 map = 0;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    uint32 guildId = 0;
    uint32 charFlags = 0;
    uint32 customizeFlags = 0;
    uint8 firstLogin = 0;
    uint32 petDisplayId = 0;
    uint32 petLevel = 0;
    uint32 petFamily = 0;

    data >> guid >> name >> race >> playerClass >> gender >> skin >> face >> hairStyle >> hairColor >> facialStyle
         >> level >> zone >> map >> x >> y >> z >> guildId >> charFlags >> customizeFlags >> firstLogin
         >> petDisplayId >> petLevel >> petFamily;

    std::array<EnumEquipmentSlot, INVENTORY_SLOT_BAG_END> slots{};
    for (uint8 slot = 0; slot < INVENTORY_SLOT_BAG_END; ++slot)
        data >> slots[slot].DisplayId >> slots[slot].InventoryType >> slots[slot].EnchantVisual;

    return slots;
}
}

class CharCreateRulesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharCreatePacketCapture::EnsureRegistered();
        CharCreateAccountScript::EnsureRegistered();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 128);
        LoginDatabase.InitPreparedStatementSizesForTest(MAX_LOGINDATABASE_STATEMENTS, 32);
        DrainQueuedOperations(CharacterDatabase);
        DrainQueuedOperations(LoginDatabase);

        // The unit test world has no DBC data: add the races and classes these tests use
        SetRace(RACE_HUMAN, 7, EXPANSION_CLASSIC);
        SetRace(RACE_DWARF, 7, EXPANSION_CLASSIC);
        SetRace(RACE_ORC, 1, EXPANSION_CLASSIC);
        SetRace(RACE_DRAENEI, 7, EXPANSION_THE_BURNING_CRUSADE);
        SetClass(CLASS_WARRIOR);
        SetClass(CLASS_PRIEST);

        _savedSections = sCharSectionMap;
        _savedFacialHairs = sCharFacialHairMap;
        RegisterDefaultLook(RACE_HUMAN, GENDER_MALE);

        _prevMaxRaces = sRaceMgr->GetMaxRaces();
        _hadEmptyPlayerInfo = sObjectMgr->_playerInfo.empty();

        CharCreatePacketCapture::Session = nullptr;
        CharCreatePacketCapture::Sent.clear();
    }

    void TearDown() override
    {
        sCharSectionMap = std::move(_savedSections);
        sCharFacialHairMap = std::move(_savedFacialHairs);
        _addedSections.clear();
        _addedFacialHairs.clear();

        DrainQueuedOperations(CharacterDatabase);
        DrainQueuedOperations(LoginDatabase);

        for (uint32 mapId : _addedMapIds)
            sMapMgr->i_maps.erase(mapId);

        _addedMapIds.clear();

        for (auto const& [race, playerClass] : _addedPlayerInfos)
        {
            if (race < sObjectMgr->_playerInfo.size() && playerClass < sObjectMgr->_playerInfo[race].size())
            {
                if (PlayerInfo* info = sObjectMgr->_playerInfo[race][playerClass])
                {
                    delete[] info->levelInfo;
                    delete info;
                    sObjectMgr->_playerInfo[race][playerClass] = nullptr;
                }
            }
        }
        _addedPlayerInfos.clear();

        if (_hadEmptyPlayerInfo)
            sObjectMgr->_playerInfo.clear();

        sRaceMgr->SetMaxRaces(_prevMaxRaces);

        for (uint8 playerClass : _addedPlayerClassInfos)
        {
            if (PlayerClassInfo* classInfo = sObjectMgr->_playerClassInfo[playerClass])
            {
                delete[] classInfo->levelInfo;
                delete classInfo;
                sObjectMgr->_playerClassInfo[playerClass] = nullptr;
            }
        }
        _addedPlayerClassInfos.clear();

        for (std::string const& name : _reservedNames)
            sCharacterCache->ReleaseCharacterName(name);

        _reservedNames.clear();

        for (uint32 race : _addedRaces)
            sChrRacesStore.SetEntry(race, nullptr);

        _addedRaces.clear();

        for (uint32 playerClass : _addedClasses)
            sChrClassesStore.SetEntry(playerClass, nullptr);

        _addedClasses.clear();

        CharCreatePacketCapture::Session = nullptr;
        CharCreatePacketCapture::Sent.clear();

        for (auto const& [guid, name] : _cachedEntries)
            sCharacterCache->DeleteCharacterCacheEntry(guid, name);

        _cachedEntries.clear();

        IntegrationTestFixture::TearDown();
    }

    // Character-select session (no player); leaked like the fixture's sessions.
    WorldSession* MakeCharSelectSession(uint32 accountId, uint8 expansion = EXPANSION_WRATH_OF_THE_LICH_KING)
    {
        WorldSession* session = new WorldSession(accountId, "CharCreateAcct", 0, nullptr, SEC_PLAYER,
            expansion, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();
        CharCreatePacketCapture::Session = session;
        return session;
    }

    void AddCacheEntry(ObjectGuid guid, uint32 accountId, std::string const& name, uint8 race)
    {
        sCharacterCache->AddCharacterCacheEntry(guid, accountId, name, GENDER_MALE, race, CLASS_WARRIOR, 80);
        _cachedEntries.emplace_back(guid, name);
    }

    void RegisterDefaultLook(uint8 race, uint8 gender)
    {
        for (uint32 type = 0; type < 4; ++type)
        {
            CharSectionsEntry const& section = _addedSections.emplace_back(
                CharSectionsEntry{ race, gender, type, SECTION_FLAG_PLAYER, 0, 0 });
            sCharSectionMap.insert({ type | (uint32(gender) << 8) | (uint32(race) << 16), &section });
        }

        CharacterFacialHairStylesEntry const& facialHair = _addedFacialHairs.emplace_back(
            CharacterFacialHairStylesEntry{ race, gender, 0 });
        sCharFacialHairMap[uint32(race) | (uint32(gender) << 8)] = &facialHair;
    }

    void RegisterPlayerInfo(uint8 race, uint8 playerClass)
    {
        if (sRaceMgr->GetMaxRaces() <= race)
            sRaceMgr->SetMaxRaces(race + 1);

        if (sObjectMgr->_playerInfo.size() < sRaceMgr->GetMaxRaces())
        {
            sObjectMgr->_playerInfo.resize(sRaceMgr->GetMaxRaces());
            for (auto& classVec : sObjectMgr->_playerInfo)
                classVec.resize(MAX_CLASSES, nullptr);
        }

        if (sObjectMgr->_playerInfo[race][playerClass])
            return;

        auto* info = new PlayerInfo{};
        info->levelInfo = new PlayerLevelInfo[1]{};
        sObjectMgr->_playerInfo[race][playerClass] = info;
        _addedPlayerInfos.emplace_back(race, playerClass);
    }

    void RegisterPlayerClassInfo(uint8 playerClass)
    {
        if (sObjectMgr->_playerClassInfo[playerClass])
            return;

        auto* classInfo = new PlayerClassInfo{};
        classInfo->levelInfo = new PlayerClassLevelInfo[1]{};
        sObjectMgr->_playerClassInfo[playerClass] = classInfo;
        _addedPlayerClassInfos.push_back(playerClass);
    }

    void RegisterTestMap(uint32 mapId)
    {
        if (sMapMgr->i_maps.contains(mapId))
            return;

        sMapMgr->i_maps[mapId] = GetTestMap();
        _addedMapIds.push_back(mapId);
    }

    void TrackReservedName(std::string name)
    {
        _reservedNames.push_back(std::move(name));
    }

    static PreparedQueryResult MakeEmptySentinelResult()
    {
        // Non-null PreparedQueryResult with 0 rows; Fetch() asserts if reached.
        return std::make_shared<PreparedResultSet>(nullptr, nullptr, 0, 0);
    }

    static uint8 LastResponse(uint16 opcode)
    {
        if (CharCreatePacketCapture::Sent.empty() || CharCreatePacketCapture::Sent.back().Opcode != opcode ||
            CharCreatePacketCapture::Sent.back().Body.empty())
            return 0xFF;

        return CharCreatePacketCapture::Sent.back().Body[0];
    }

private:
    void SetRace(uint8 race, uint32 teamId, uint32 expansion)
    {
        if (sChrRacesStore.LookupEntry(race))
            return;

        // The store owns its rows: SetEntry(race, nullptr) in TearDown frees it
        auto* entry = new ChrRacesEntry{};
        entry->RaceID = race;
        entry->TeamID = teamId;
        entry->expansion = expansion;
        sChrRacesStore.SetEntry(race, entry);
        _addedRaces.push_back(race);
    }

    void SetClass(uint8 playerClass)
    {
        if (sChrClassesStore.LookupEntry(playerClass))
            return;

        auto* entry = new ChrClassesEntry{};
        entry->ClassID = playerClass;
        sChrClassesStore.SetEntry(playerClass, entry);
        _addedClasses.push_back(playerClass);
    }

    std::vector<std::pair<ObjectGuid, std::string>> _cachedEntries;
    std::vector<uint32> _addedRaces;
    std::vector<uint32> _addedClasses;
    CharSectionMap _savedSections;
    CharFacialHairMap _savedFacialHairs;
    std::deque<CharSectionsEntry> _addedSections;
    std::deque<CharacterFacialHairStylesEntry> _addedFacialHairs;
    std::vector<std::pair<uint8, uint8>> _addedPlayerInfos;
    std::vector<uint8> _addedPlayerClassInfos;
    std::vector<uint32> _addedMapIds;
    std::vector<std::string> _reservedNames;
    uint8 _prevMaxRaces = 0;
    bool _hadEmptyPlayerInfo = true;
};

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, SecondCreateRefusedWhileFirstIsPending)
{
    WorldSession* session = MakeCharSelectSession(301);

    WorldPacket first = MakeCreatePacket("Firsthero");
    session->HandleCharCreateOpcode(first);

    // The first creation waits for its name check
    EXPECT_TRUE(CharCreatePacketCapture::Sent.empty());

    WorldPacket second = MakeCreatePacket("Secondhero");
    session->HandleCharCreateOpcode(second);

    EXPECT_EQ(second.rpos(), second.size());
    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_CREATE), uint8(CHAR_CREATE_ERROR));

    // Only the first creation reached the database
    EXPECT_EQ(DrainQueuedOperations(CharacterDatabase), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, CreateAcceptedAgainOnceTheFirstHasAnswered)
{
    WorldSession* session = MakeCharSelectSession(302);

    WorldPacket first = MakeCreatePacket("Firsthero");
    session->HandleCharCreateOpcode(first);

    // The name is taken: the first creation ends with its answer
    EXPECT_EQ(AnswerQueuedQuery(CharacterDatabase, MakeEmptySentinelResult()), uint32(CHAR_SEL_CHECK_NAME));
    session->GetQueryProcessor().ProcessReadyCallbacks();
    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_CREATE), uint8(CHAR_CREATE_NAME_IN_USE));

    WorldPacket second = MakeCreatePacket("Secondhero");
    session->HandleCharCreateOpcode(second);

    EXPECT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(DrainQueuedOperations(CharacterDatabase), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, RaceChangeRefusesRaceOfLaterExpansion)
{
    WorldSession* session = MakeCharSelectSession(303, EXPANSION_CLASSIC);
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9701);
    AddCacheEntry(guid, 303, "Racechanger", RACE_HUMAN);

    auto info = std::make_shared<TestFactionChangeInfo>(guid, "Racechanger", RACE_DRAENEI, false);
    session->HandleCharFactionOrRaceChangeCallback(info, MakeEmptySentinelResult());

    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_FACTION_CHANGE), uint8(CHAR_CREATE_RESTRICTED_RACECLASS));
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, RaceChangeAllowsRaceOfAccountExpansion)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHANGE_FACTION_MAX_MONEY)).WillByDefault(Return(1u));

    WorldSession* session = MakeCharSelectSession(304, EXPANSION_THE_BURNING_CRUSADE);
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9702);
    AddCacheEntry(guid, 304, "Racechangerb", RACE_HUMAN);
    RegisterPlayerInfo(RACE_DRAENEI, CLASS_WARRIOR);
    RegisterDefaultLook(RACE_DRAENEI, GENDER_MALE);

    auto info = std::make_shared<TestFactionChangeInfo>(guid, "Racechangerb", RACE_DRAENEI, false);

    // Passes expansion, race/class and look checks; stops at the missing AT_LOGIN_CHANGE_RACE flag
    auto missingFlagRow = std::make_shared<InMemoryFactionChangeResultSet>(FactionChangeDbRow{ 0, "", 10 });
    session->HandleCharFactionOrRaceChangeCallback(info, missingFlagRow);

    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_FACTION_CHANGE), uint8(CHAR_CREATE_ERROR));

    // With the flag set, the same request reaches the gold limit check (proving the look check passed)
    CharCreatePacketCapture::Sent.clear();
    auto withFlagRow = std::make_shared<InMemoryFactionChangeResultSet>(
        FactionChangeDbRow{ uint16(AT_LOGIN_CHANGE_RACE), "", 10 });
    session->HandleCharFactionOrRaceChangeCallback(info, withFlagRow);

    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_FACTION_CHANGE), uint8(CHAR_CREATE_CHARACTER_GOLD_LIMIT));
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, FactionChangeRefusesTeamClosedToNewCharacters)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHARACTER_CREATING_DISABLED))
        .WillByDefault(Return(1u << TEAM_HORDE));

    WorldSession* session = MakeCharSelectSession(305);
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9703);
    AddCacheEntry(guid, 305, "Sidechanger", RACE_HUMAN);

    auto info = std::make_shared<TestFactionChangeInfo>(guid, "Sidechanger", RACE_ORC, true);
    session->HandleCharFactionOrRaceChangeCallback(info, MakeEmptySentinelResult());

    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_FACTION_CHANGE), uint8(CHAR_CREATE_DISABLED));
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, RaceChangeInsideClosedTeamAllowed)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHARACTER_CREATING_DISABLED))
        .WillByDefault(Return(1u << TEAM_ALLIANCE));

    WorldSession* session = MakeCharSelectSession(306);
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9704);
    AddCacheEntry(guid, 306, "Sidekeeper", RACE_HUMAN);

    // A race change keeps the team, so closing the team to new characters doesn't apply
    auto info = std::make_shared<TestFactionChangeInfo>(guid, "Sidekeeper", RACE_DWARF, false);
    session->HandleCharFactionOrRaceChangeCallback(info, MakeEmptySentinelResult());

    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_FACTION_CHANGE), uint8(CHAR_CREATE_RESTRICTED_RACECLASS));
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, CharacterNameReservedOnce)
{
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9705);
    AddCacheEntry(guid, 307, "Cachedhero", RACE_HUMAN);

    EXPECT_FALSE(sCharacterCache->ReserveCharacterName("Cachedhero"));

    ASSERT_TRUE(sCharacterCache->ReserveCharacterName("Pendinghero"));
    EXPECT_FALSE(sCharacterCache->ReserveCharacterName("Pendinghero"));

    sCharacterCache->ReleaseCharacterName("Pendinghero");
    EXPECT_TRUE(sCharacterCache->ReserveCharacterName("Pendinghero"));
    sCharacterCache->ReleaseCharacterName("Pendinghero");
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, CreateRefusesNameHeldByAnotherCreation)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHARACTERS_PER_ACCOUNT)).WillByDefault(Return(50u));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHARACTERS_PER_REALM)).WillByDefault(Return(10u));

    // Another session's creation holds the name until its character is saved
    ASSERT_TRUE(sCharacterCache->ReserveCharacterName("Takenhero"));

    WorldSession* session = MakeCharSelectSession(308);
    WorldPacket packet = MakeCreatePacket("Takenhero");
    session->HandleCharCreateOpcode(packet);

    // Neither in the database nor at the limits yet
    EXPECT_EQ(AnswerQueuedQuery(CharacterDatabase, nullptr), uint32(CHAR_SEL_CHECK_NAME));
    session->GetQueryProcessor().ProcessReadyCallbacks();
    EXPECT_EQ(AnswerQueuedQuery(LoginDatabase, nullptr), uint32(LOGIN_SEL_SUM_REALM_CHARACTERS));
    session->GetQueryProcessor().ProcessReadyCallbacks();
    EXPECT_EQ(AnswerQueuedQuery(CharacterDatabase, nullptr), uint32(CHAR_SEL_SUM_CHARS));
    session->GetQueryProcessor().ProcessReadyCallbacks();

    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_CREATE), uint8(CHAR_CREATE_NAME_IN_USE));

    sCharacterCache->ReleaseCharacterName("Takenhero");
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, FactionChangeRefusedWhileCreateIsPending)
{
    WorldSession* session = MakeCharSelectSession(309);

    WorldPacket create = MakeCreatePacket("Firsthero");
    session->HandleCharCreateOpcode(create);
    EXPECT_TRUE(CharCreatePacketCapture::Sent.empty());

    // The creation counts the account's teams; a faction change must not slip in before it is saved
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9706);
    WorldPacket change(CMSG_CHAR_FACTION_CHANGE, 32);
    change << guid << std::string("Sidechanger") << uint8(0) << uint8(0) << uint8(0)
           << uint8(0) << uint8(0) << uint8(0) << uint8(RACE_ORC);
    session->HandleCharFactionOrRaceChange(change);

    EXPECT_EQ(change.rpos(), change.size());
    EXPECT_FALSE(session->IsKicked());
    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_FACTION_CHANGE), uint8(CHAR_CREATE_ERROR));
    EXPECT_EQ(DrainQueuedOperations(CharacterDatabase), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, FactionChangeTeamCheckReadsEveryCharacter)
{
    ON_CALL(*GetWorldMock(), IsPvPRealm()).WillByDefault(Return(true));
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_ACCOUNTS)).WillByDefault(Return(false));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHARACTERS_PER_REALM)).WillByDefault(Return(1u));

    WorldSession* session = MakeCharSelectSession(310);
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9707);
    AddCacheEntry(guid, 310, "Sidechanger0", RACE_HUMAN);
    session->AddLegitCharacterForTest(guid);
    WorldPacket change(CMSG_CHAR_FACTION_CHANGE, 32);
    change << guid << std::string("Sidechanger") << uint8(0) << uint8(0) << uint8(0)
           << uint8(0) << uint8(0) << uint8(0) << uint8(RACE_ORC);
    session->HandleCharFactionOrRaceChange(change);

    // A lowered CharactersPerRealm must not hide characters from the team check
    std::unique_ptr<SQLOperation> op(CharacterDatabase.PopQueuedOperationForTest());
    auto* task = dynamic_cast<PreparedStatementTask*>(op.get());
    ASSERT_NE(task, nullptr);
    EXPECT_EQ(task->GetStatementForTest()->GetIndex(), uint32(CHAR_SEL_CHAR_CREATE_INFO));
    auto const& parameters = task->GetStatementForTest()->GetParameters();
    ASSERT_GE(parameters.size(), 2u);
    EXPECT_EQ(std::get<uint32>(parameters[1].data), std::numeric_limits<uint32>::max());
    task->SetResultForTest(nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, FactionChangeRefusedWhenTeamQueryFails)
{
    ON_CALL(*GetWorldMock(), IsPvPRealm()).WillByDefault(Return(true));
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_ACCOUNTS)).WillByDefault(Return(false));

    WorldSession* session = MakeCharSelectSession(311);
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9708);
    AddCacheEntry(guid, 311, "Sidechanger1", RACE_HUMAN);
    session->AddLegitCharacterForTest(guid);
    WorldPacket change(CMSG_CHAR_FACTION_CHANGE, 32);
    change << guid << std::string("Sidechanger") << uint8(0) << uint8(0) << uint8(0)
           << uint8(0) << uint8(0) << uint8(0) << uint8(RACE_ORC);
    session->HandleCharFactionOrRaceChange(change);

    // The changed character is on the account: no row means the query failed
    EXPECT_EQ(AnswerQueuedQuery(CharacterDatabase, nullptr), uint32(CHAR_SEL_CHAR_CREATE_INFO));
    session->GetQueryProcessor().ProcessReadyCallbacks();

    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_FACTION_CHANGE), uint8(CHAR_CREATE_ERROR));
    EXPECT_EQ(DrainQueuedOperations(CharacterDatabase), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, CreateRefusesLookMissingFromRaceSections)
{
    // Add a barbershop-only hair section alongside the default player creation sections
    CharSectionsEntry barberHair{ RACE_HUMAN, GENDER_MALE, SECTION_TYPE_HAIR, SECTION_FLAG_BARBER, 12, 0 };
    uint32 const hairKey = uint32(SECTION_TYPE_HAIR) | (uint32(GENDER_MALE) << 8) | (uint32(RACE_HUMAN) << 16);
    sCharSectionMap.insert({ hairKey, &barberHair });

    struct CreateLookCase
    {
        uint8 Gender;
        uint8 Skin;
        uint8 HairStyle;
    };

    CreateLookCase const cases[] =
    {
        // Skin does not exist for the race
        { GENDER_MALE, 12, 0 },
        // Barbershop hairstyle is not offered at creation
        { GENDER_MALE, 0, 12 },
        // Gender does not exist
        { 2, 0, 0 }
    };

    WorldSession* session = MakeCharSelectSession(315);
    for (CreateLookCase const& testCase : cases)
    {
        CharCreatePacketCapture::Sent.clear();
        WorldPacket packet = MakeCreatePacket("Newhero", testCase.Gender, testCase.Skin, testCase.HairStyle);
        session->HandleCharCreateOpcode(packet);

        ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
        EXPECT_EQ(LastResponse(SMSG_CHAR_CREATE), uint8(CHAR_CREATE_FAILED));
        EXPECT_EQ(DrainQueuedOperations(CharacterDatabase), 0u);
    }
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, RaceChangeRefusesInvalidRaceClassPair)
{
    WorldSession* session = MakeCharSelectSession(312);
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9709);
    AddCacheEntry(guid, 312, "Badpair", RACE_HUMAN);

    // No PlayerInfo entry for (RACE_DWARF, CLASS_WARRIOR): invalid race/class combination
    auto info = std::make_shared<TestFactionChangeInfo>(guid, "Badpair", RACE_DWARF, false);
    session->HandleCharFactionOrRaceChangeCallback(info, MakeEmptySentinelResult());

    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_FACTION_CHANGE), uint8(CHAR_CREATE_RESTRICTED_RACECLASS));
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, RaceChangeRefusesSameRace)
{
    // Cap money below the row's gold so unfixed code stops cleanly before EscapeString
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHANGE_FACTION_MAX_MONEY)).WillByDefault(Return(50u));

    WorldSession* session = MakeCharSelectSession(313);
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9710);
    AddCacheEntry(guid, 313, "Samehero", RACE_HUMAN);
    RegisterPlayerInfo(RACE_HUMAN, CLASS_WARRIOR);

    auto info = std::make_shared<TestFactionChangeInfo>(guid, "Samehero", RACE_HUMAN, false);
    auto row = std::make_shared<InMemoryFactionChangeResultSet>(
        FactionChangeDbRow{ uint16(AT_LOGIN_CHANGE_RACE), "", 100 });
    session->HandleCharFactionOrRaceChangeCallback(info, row);

    ASSERT_EQ(CharCreatePacketCapture::Sent.size(), 1u);
    EXPECT_EQ(LastResponse(SMSG_CHAR_FACTION_CHANGE), uint8(CHAR_CREATE_CHARACTER_CHOOSE_RACE));
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, SkipCinematicsMatchesFirstAccountCharacter)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHARACTERS_PER_ACCOUNT)).WillByDefault(Return(50u));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHARACTERS_PER_REALM)).WillByDefault(Return(10u));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SKIP_CINEMATICS)).WillByDefault(Return(1u));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_START_PLAYER_LEVEL)).WillByDefault(Return(1u));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(80u));

    RegisterPlayerInfo(RACE_HUMAN, CLASS_PRIEST);
    RegisterPlayerClassInfo(CLASS_PRIEST);
    RegisterTestMap(0);
    TrackReservedName("Secondhuman");

    WorldSession* session = MakeCharSelectSession(314);
    WorldPacket packet = MakeCreatePacket("Secondhuman");
    session->HandleCharCreateOpcode(packet);

    EXPECT_EQ(AnswerQueuedQuery(CharacterDatabase, nullptr), uint32(CHAR_SEL_CHECK_NAME));
    session->GetQueryProcessor().ProcessReadyCallbacks();
    EXPECT_EQ(AnswerQueuedQuery(LoginDatabase, nullptr), uint32(LOGIN_SEL_SUM_REALM_CHARACTERS));
    session->GetQueryProcessor().ProcessReadyCallbacks();
    EXPECT_EQ(AnswerQueuedQuery(CharacterDatabase, nullptr), uint32(CHAR_SEL_SUM_CHARS));
    session->GetQueryProcessor().ProcessReadyCallbacks();

    auto existingChars = std::make_shared<InMemoryCharCreateInfoResultSet>(
        std::vector<CharCreateInfoDbRow>{ { 80, RACE_HUMAN, CLASS_PRIEST } });
    EXPECT_EQ(AnswerQueuedQuery(CharacterDatabase, existingChars), uint32(CHAR_SEL_CHAR_CREATE_INFO));
    session->GetQueryProcessor().ProcessReadyCallbacks();

    EXPECT_EQ(PopInsertedCinematic(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(CharCreateRulesTest, CharEnumFallsBackToTempEnchantWhenPermEnchantHasNoVisual)
{
    constexpr uint32 TEST_WEAPON_ENTRY = 990001;
    constexpr uint32 TEST_WEAPON_DISPLAY_ID = 44444;
    constexpr uint32 TEST_PERM_ENCHANT_NO_VISUAL = 60001;
    constexpr uint32 TEST_TEMP_ENCHANT_WITH_VISUAL = 60002;
    constexpr uint32 TEST_PERM_ENCHANT_WITH_VISUAL = 60003;
    constexpr uint32 TEST_TEMP_VISUAL_ID = 32;
    constexpr uint32 TEST_PERM_VISUAL_ID = 178;

    RegisterPlayerInfo(RACE_HUMAN, CLASS_PRIEST);

    ItemTemplate weaponTemplate{};
    weaponTemplate.ItemId = TEST_WEAPON_ENTRY;
    weaponTemplate.DisplayInfoID = TEST_WEAPON_DISPLAY_ID;
    weaponTemplate.InventoryType = INVTYPE_WEAPON;

    auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
    std::size_t const prevTemplateSize = templates->size();
    if (templates->size() <= TEST_WEAPON_ENTRY)
        templates->resize(TEST_WEAPON_ENTRY + 1, nullptr);

    ItemTemplate* const prevTemplate = (*templates)[TEST_WEAPON_ENTRY];
    (*templates)[TEST_WEAPON_ENTRY] = &weaponTemplate;

    auto makeEnchant = [](uint32 id, uint32 auraId)
    {
        auto* entry = new SpellItemEnchantmentEntry{};
        entry->ID = id;
        entry->aura_id = auraId;
        sSpellItemEnchantmentStore.SetEntry(id, entry);
    };

    makeEnchant(TEST_PERM_ENCHANT_NO_VISUAL, 0);
    makeEnchant(TEST_TEMP_ENCHANT_WITH_VISUAL, TEST_TEMP_VISUAL_ID);
    makeEnchant(TEST_PERM_ENCHANT_WITH_VISUAL, TEST_PERM_VISUAL_ID);

    std::array<std::pair<uint32, uint32>, INVENTORY_SLOT_BAG_END> eq{};
    // Main hand: permanent enchant without a visual + glowing temporary enchant -> uses temporary visual.
    eq[EQUIPMENT_SLOT_MAINHAND] = {
        TEST_WEAPON_ENTRY,
        TEST_PERM_ENCHANT_NO_VISUAL | (TEST_TEMP_ENCHANT_WITH_VISUAL << 16)
    };
    // Off hand: glowing permanent enchant + glowing temporary enchant -> keeps permanent visual.
    eq[EQUIPMENT_SLOT_OFFHAND] = {
        TEST_WEAPON_ENTRY,
        TEST_PERM_ENCHANT_WITH_VISUAL | (TEST_TEMP_ENCHANT_WITH_VISUAL << 16)
    };
    // Ranged: permanent enchant without a visual and no temporary enchant -> sends 0.
    eq[EQUIPMENT_SLOT_RANGED] = {
        TEST_WEAPON_ENTRY,
        TEST_PERM_ENCHANT_NO_VISUAL
    };

    std::ostringstream ss;
    for (uint8 slot = 0; slot < INVENTORY_SLOT_BAG_END; ++slot)
        ss << eq[slot].first << ' ' << eq[slot].second << ' ';

    CharEnumDbRow row;
    row.EquipmentCache = ss.str();
    PreparedQueryResult result = std::make_shared<InMemoryCharEnumResultSet>(std::move(row));

    WorldPacket data(SMSG_CHAR_ENUM, 256);
    bool const built = Player::BuildEnumData(result, &data);

    sSpellItemEnchantmentStore.SetEntry(TEST_PERM_ENCHANT_NO_VISUAL, nullptr);
    sSpellItemEnchantmentStore.SetEntry(TEST_TEMP_ENCHANT_WITH_VISUAL, nullptr);
    sSpellItemEnchantmentStore.SetEntry(TEST_PERM_ENCHANT_WITH_VISUAL, nullptr);
    (*templates)[TEST_WEAPON_ENTRY] = prevTemplate;
    templates->resize(prevTemplateSize);

    ASSERT_TRUE(built);

    auto slots = ReadEnumEquipment(data);
    EXPECT_EQ(data.rpos(), data.size());

    EXPECT_EQ(slots[EQUIPMENT_SLOT_MAINHAND].DisplayId, TEST_WEAPON_DISPLAY_ID);
    EXPECT_EQ(slots[EQUIPMENT_SLOT_MAINHAND].InventoryType, uint8(INVTYPE_WEAPON));
    EXPECT_EQ(slots[EQUIPMENT_SLOT_MAINHAND].EnchantVisual, TEST_TEMP_VISUAL_ID);

    EXPECT_EQ(slots[EQUIPMENT_SLOT_OFFHAND].EnchantVisual, TEST_PERM_VISUAL_ID);
    EXPECT_EQ(slots[EQUIPMENT_SLOT_RANGED].EnchantVisual, 0u);
}
