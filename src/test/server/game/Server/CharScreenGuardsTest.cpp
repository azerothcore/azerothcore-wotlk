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
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "PreparedStatement.h"
#include "QueryResult.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <memory>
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

struct TestRenameInfo : public CharacterRenameInfo
{
    TestRenameInfo(ObjectGuid guid, std::string name)
    {
        Guid = guid;
        Name = std::move(name);
    }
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

class RenameResultField : public ::Field
{
public:
    RenameResultField(void const* data, uint32 length, QueryResultFieldMetadata const* fieldMeta)
    {
        SetMetadata(fieldMeta);
        SetByteValue(reinterpret_cast<char const*>(data), length);
    }
};

class InMemoryRenameInfoResultSet : public PreparedResultSet
{
public:
    InMemoryRenameInfoResultSet(uint32 guidLow, std::string oldName, uint16 atLoginFlags, uint64 nameInUse)
        : PreparedResultSet(nullptr, nullptr, 0, 0), _guidLow(guidLow), _oldName(std::move(oldName)),
          _atLoginFlags(atLoginFlags), _nameInUse(nameInUse)
    {
        m_fieldCount = 4;
        m_rowCount = 1;
        m_rowPosition = 0;
        m_fieldMetadata.resize(4);
        m_fieldMetadata[0].Index = 0;
        m_fieldMetadata[0].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[0].TypeName = "INT";
        m_fieldMetadata[1].Index = 1;
        m_fieldMetadata[1].Type = DatabaseFieldTypes::Binary;
        m_fieldMetadata[1].TypeName = "VARCHAR";
        m_fieldMetadata[2].Index = 2;
        m_fieldMetadata[2].Type = DatabaseFieldTypes::Int16;
        m_fieldMetadata[2].TypeName = "SMALLINT";
        m_fieldMetadata[3].Index = 3;
        m_fieldMetadata[3].Type = DatabaseFieldTypes::Int64;
        m_fieldMetadata[3].TypeName = "BIGINT";
        m_rows.resize(4);
        m_rows[0] = RenameResultField(&_guidLow, sizeof(_guidLow), &m_fieldMetadata[0]);
        m_rows[1] = RenameResultField(_oldName.data(), uint32(_oldName.size()), &m_fieldMetadata[1]);
        m_rows[2] = RenameResultField(&_atLoginFlags, sizeof(_atLoginFlags), &m_fieldMetadata[2]);
        m_rows[3] = RenameResultField(&_nameInUse, sizeof(_nameInUse), &m_fieldMetadata[3]);
    }

private:
    uint32 _guidLow;
    std::string _oldName;
    uint16 _atLoginFlags;
    uint64 _nameInUse;
};

struct TestCustomizeInfo : public CharacterCustomizeInfo
{
    TestCustomizeInfo(ObjectGuid guid, std::string name)
    {
        Guid = guid;
        Name = std::move(name);
        Gender = GENDER_MALE;
    }
};

class CharScreenPacketCapture : public ServerScript
{
public:
    CharScreenPacketCapture() : ServerScript("CharScreenPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 opcode = packet.GetOpcode();
        if (opcode == SMSG_CHAR_DELETE || opcode == SMSG_CHAR_CREATE || opcode == SMSG_CHAR_RENAME ||
            opcode == SMSG_CHAR_CUSTOMIZE || opcode == SMSG_CHAR_FACTION_CHANGE ||
            opcode == SMSG_SET_PLAYER_DECLINED_NAMES_RESULT)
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
            Instance = new CharScreenPacketCapture();
    }

    inline static CharScreenPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<CapturedCharPacket> Sent;
};

class CharScreenGuardsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharScreenPacketCapture::EnsureRegistered();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 128);
        DrainQueuedOperations(CharacterDatabase);

        InWorldPlayer = CreateTestPlayer(101, "InWorldHero");
        InWorldPlayer->SetName("InWorldHero");

        CharSelectSession = new WorldSession(202, "CharSelectAcct", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        CharSelectSession->InitRBACDataForTest();

        _savedSections = sCharSectionMap;
        _savedFacialHairs = sCharFacialHairMap;
        for (uint32 type = 0; type < 4; ++type)
        {
            _defaultSections[type] = { RACE_HUMAN, GENDER_MALE, type, SECTION_FLAG_PLAYER, 0, 0 };
            sCharSectionMap.insert({ type | (GENDER_MALE << 8) | (RACE_HUMAN << 16), &_defaultSections[type] });
        }

        _defaultFacialHair = { RACE_HUMAN, GENDER_MALE, 0 };
        sCharFacialHairMap[RACE_HUMAN | (GENDER_MALE << 8)] = &_defaultFacialHair;

        CharScreenPacketCapture::Session = nullptr;
        CharScreenPacketCapture::Sent.clear();
    }

    void TearDown() override
    {
        sCharSectionMap = std::move(_savedSections);
        sCharFacialHairMap = std::move(_savedFacialHairs);

        CharScreenPacketCapture::Session = nullptr;
        CharScreenPacketCapture::Sent.clear();

        if (_addedToAccessor)
        {
            ObjectAccessor::RemoveObject<Player>(_addedToAccessor);
            _addedToAccessor = nullptr;
        }

        for (auto const& [guid, name] : _cachedEntries)
            sCharacterCache->DeleteCharacterCacheEntry(guid, name);

        _cachedEntries.clear();
        DrainQueuedOperations(CharacterDatabase);

        IntegrationTestFixture::TearDown();
    }

    void RegisterInAccessor(TestPlayer* player)
    {
        ObjectAccessor::AddObject<Player>(player);
        _addedToAccessor = player;
    }

    void AddCacheEntry(ObjectGuid guid, uint32 accountId, std::string const& name)
    {
        sCharacterCache->AddCharacterCacheEntry(guid, accountId, name, GENDER_MALE, RACE_HUMAN, CLASS_PRIEST, 80);
        _cachedEntries.emplace_back(guid, name);
    }

    void SendDeclinedNames(ObjectGuid guid)
    {
        WorldPacket packet(CMSG_SET_PLAYER_DECLINED_NAMES, 64);
        packet << guid << "Арта" << "Арты" << "Арте" << "Арту" << "Артой" << "Арте";

        CharSelectSession->HandleSetPlayerDeclinedNames(packet);
        EXPECT_EQ(packet.rpos(), packet.size());
    }

    static void ExpectDeclinedNamesResult(DeclinedNameResult result, ObjectGuid guid)
    {
        ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);

        CapturedCharPacket const& sent = CharScreenPacketCapture::Sent[0];
        EXPECT_EQ(sent.Opcode, SMSG_SET_PLAYER_DECLINED_NAMES_RESULT);

        ByteBuffer reply;
        reply.append(sent.Body.data(), sent.Body.size());
        EXPECT_EQ(reply.read<uint32>(), uint32(result));
        EXPECT_EQ(reply.read<uint64>(), guid.GetRawValue());
    }

    static PreparedQueryResult MakeEmptySentinelResult()
    {
        // Non-null PreparedQueryResult with 0 rows; Fetch() asserts if reached.
        return std::make_shared<PreparedResultSet>(nullptr, nullptr, 0, 0);
    }

    TestPlayer* InWorldPlayer = nullptr;
    WorldSession* CharSelectSession = nullptr;

private:
    TestPlayer* _addedToAccessor = nullptr;
    std::vector<std::pair<ObjectGuid, std::string>> _cachedEntries;
    CharSectionMap _savedSections;
    CharFacialHairMap _savedFacialHairs;
    CharSectionsEntry _defaultSections[4]{};
    CharacterFacialHairStylesEntry _defaultFacialHair{};
};
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, DeleteRefusedWhenSessionHasPlayer)
{
    WorldSession* session = InWorldPlayer->GetSession();
    CharScreenPacketCapture::Session = session;

    // Owned by the same account and not registered in ObjectAccessor: without the entry guard
    // HandleCharDeleteOpcode proceeds into deletion instead of replying CHAR_DELETE_FAILED.
    ObjectGuid altGuid = ObjectGuid::Create<HighGuid::Player>(9991);
    AddCacheEntry(altGuid, session->GetAccountId(), "SameAcctAlt");

    WorldPacket pkt(CMSG_CHAR_DELETE, 8);
    pkt << altGuid;

    session->HandleCharDeleteOpcode(pkt);

    EXPECT_EQ(pkt.rpos(), pkt.size());
    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_DELETE);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_DELETE_FAILED));
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, CreateRefusedWhenSessionHasPlayer)
{
    WorldSession* session = InWorldPlayer->GetSession();
    CharScreenPacketCapture::Session = session;

    // Disable Alliance creation so an unguarded handler returns CHAR_CREATE_DISABLED instead of CHAR_CREATE_ERROR.
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHARACTER_CREATING_DISABLED))
        .WillByDefault(Return(1u << TEAM_ALLIANCE));

    WorldPacket pkt(CMSG_CHAR_CREATE, 32);
    pkt << std::string("Newhero");
    pkt << uint8(RACE_HUMAN) << uint8(CLASS_PRIEST) << uint8(GENDER_MALE);
    pkt << uint8(0) << uint8(0) << uint8(0) << uint8(0) << uint8(0) << uint8(0);

    session->HandleCharCreateOpcode(pkt);

    EXPECT_EQ(pkt.rpos(), pkt.size());
    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_CREATE);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_CREATE_ERROR));
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, RenameRefusedWhenSessionHasPlayer)
{
    WorldSession* session = InWorldPlayer->GetSession();
    CharScreenPacketCapture::Session = session;

    // Empty name causes an unguarded handler to answer CHAR_NAME_NO_NAME instead of CHAR_CREATE_ERROR.
    WorldPacket pkt(CMSG_CHAR_RENAME, 16);
    pkt << InWorldPlayer->GetGUID() << std::string("");

    session->HandleCharRenameOpcode(pkt);

    EXPECT_EQ(pkt.rpos(), pkt.size());
    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_RENAME);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_CREATE_ERROR));
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, DeclinedNamesRefusedWhenSessionHasPlayer)
{
    WorldSession* session = InWorldPlayer->GetSession();
    CharScreenPacketCapture::Session = session;

    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DECLINED_NAMES_USED)).WillByDefault(Return(true));

    ObjectGuid targetGuid = ObjectGuid::Create<HighGuid::Player>(9992);
    WorldPacket pkt(CMSG_SET_PLAYER_DECLINED_NAMES, 32);
    pkt << targetGuid << std::string("Name") << std::string("A") << std::string("B")
        << std::string("C") << std::string("D") << std::string("E");

    session->HandleSetPlayerDeclinedNames(pkt);

    EXPECT_EQ(pkt.rpos(), pkt.size());
    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_SET_PLAYER_DECLINED_NAMES_RESULT);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 12u);

    ByteBuffer reply;
    reply.append(CharScreenPacketCapture::Sent[0].Body.data(), CharScreenPacketCapture::Sent[0].Body.size());
    uint32 result = 0;
    ObjectGuid replyGuid;
    reply >> result >> replyGuid;
    EXPECT_EQ(result, uint32(DECLINED_NAMES_RESULT_ERROR));
    EXPECT_EQ(replyGuid, ObjectGuid::Empty);
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, DeclinedNamesAreAcceptedWhenTheyAreNotUsed)
{
    CharScreenPacketCapture::Session = CharSelectSession;

    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DECLINED_NAMES_USED)).WillByDefault(Return(false));

    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9994);
    SendDeclinedNames(guid);

    ExpectDeclinedNamesResult(DECLINED_NAMES_RESULT_SUCCESS, guid);
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, DeclinedNamesNeedACharacterOfTheAccount)
{
    CharScreenPacketCapture::Session = CharSelectSession;

    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DECLINED_NAMES_USED)).WillByDefault(Return(true));

    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(9995);
    AddCacheEntry(guid, 303, "Арта");
    SendDeclinedNames(guid);

    ExpectDeclinedNamesResult(DECLINED_NAMES_RESULT_ERROR, guid);
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, CustomizeRefusedWhenSessionHasPlayer)
{
    WorldSession* session = InWorldPlayer->GetSession();
    CharScreenPacketCapture::Session = session;

    // Character owned by another account: an unguarded handler kicks without sending SMSG_CHAR_CUSTOMIZE.
    ObjectGuid otherGuid = ObjectGuid::Create<HighGuid::Player>(9993);
    WorldPacket pkt(CMSG_CHAR_CUSTOMIZE, 32);
    pkt << otherGuid << std::string("Newname") << uint8(0) << uint8(0) << uint8(0)
        << uint8(0) << uint8(0) << uint8(0);

    session->HandleCharCustomize(pkt);

    EXPECT_EQ(pkt.rpos(), pkt.size());
    EXPECT_FALSE(session->IsKicked());
    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_CUSTOMIZE);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_CREATE_ERROR));
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, FactionAndRaceChangeRefusedWhenSessionHasPlayer)
{
    WorldSession* session = InWorldPlayer->GetSession();
    CharScreenPacketCapture::Session = session;

    ObjectGuid otherGuid = ObjectGuid::Create<HighGuid::Player>(9994);

    for (Opcodes opcode : { CMSG_CHAR_FACTION_CHANGE, CMSG_CHAR_RACE_CHANGE })
    {
        CharScreenPacketCapture::Sent.clear();

        WorldPacket pkt(opcode, 32);
        pkt << otherGuid << std::string("Newname") << uint8(0) << uint8(0) << uint8(0)
            << uint8(0) << uint8(0) << uint8(0) << uint8(RACE_UNDEAD_PLAYER);

        session->HandleCharFactionOrRaceChange(pkt);

        EXPECT_EQ(pkt.rpos(), pkt.size());
        EXPECT_FALSE(session->IsKicked());
        ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
        EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_FACTION_CHANGE);
        ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
        EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_CREATE_ERROR));
    }
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, DeleteOnlineCharacterRepliesCharDeleteFailed)
{
    RegisterInAccessor(InWorldPlayer);
    CharScreenPacketCapture::Session = CharSelectSession;

    WorldPacket pkt(CMSG_CHAR_DELETE, 8);
    pkt << InWorldPlayer->GetGUID();

    CharSelectSession->HandleCharDeleteOpcode(pkt);

    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_DELETE);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_DELETE_FAILED));
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, DeleteOtherAccountCharacterRepliesCharDeleteFailed)
{
    ObjectGuid foreignGuid = ObjectGuid::Create<HighGuid::Player>(9995);
    AddCacheEntry(foreignGuid, 9999, "ForeignHero");
    CharScreenPacketCapture::Session = CharSelectSession;

    WorldPacket pkt(CMSG_CHAR_DELETE, 8);
    pkt << foreignGuid;

    CharSelectSession->HandleCharDeleteOpcode(pkt);

    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_DELETE);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_DELETE_FAILED));
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, CustomizeCallbackRefusedWhenPlayerInWorldOrConnected)
{
    AddCacheEntry(InWorldPlayer->GetGUID(), InWorldPlayer->GetSession()->GetAccountId(), "InWorldHero");

    std::shared_ptr<CharacterCustomizeInfo> info =
        std::make_shared<TestCustomizeInfo>(InWorldPlayer->GetGUID(), "RenamedHero");

    // Case 1: callback arrives after the same session already has a player.
    CharScreenPacketCapture::Session = InWorldPlayer->GetSession();
    InWorldPlayer->GetSession()->HandleCharCustomizeCallback(info, MakeEmptySentinelResult());

    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_CUSTOMIZE);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_CREATE_ERROR));

    // Case 2: character-select session, target character is already connected.
    RegisterInAccessor(InWorldPlayer);
    CharScreenPacketCapture::Sent.clear();
    CharScreenPacketCapture::Session = CharSelectSession;
    CharSelectSession->HandleCharCustomizeCallback(info, MakeEmptySentinelResult());

    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_CUSTOMIZE);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_CREATE_ERROR));
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, RenameCallbackRefusedWhenSessionHasPlayer)
{
    std::shared_ptr<CharacterRenameInfo> info =
        std::make_shared<TestRenameInfo>(InWorldPlayer->GetGUID(), "RenamedHero");

    CharScreenPacketCapture::Session = InWorldPlayer->GetSession();
    InWorldPlayer->GetSession()->HandleCharRenameCallBack(info, MakeEmptySentinelResult());

    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_RENAME);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_CREATE_ERROR));
}

// cppcheck-suppress syntaxError
TEST_F(CharScreenGuardsTest, RenameReportsNameInUseOnlyWhenFlaggedAndTaken)
{
    ObjectGuid const ownGuid = ObjectGuid::Create<HighGuid::Player>(9996);
    CharScreenPacketCapture::Session = CharSelectSession;

    // Handler binds (normalized name, guid, account) to CHAR_SEL_CHAR_RENAME_INFO.
    WorldPacket pkt(CMSG_CHAR_RENAME, 24);
    pkt << ownGuid << std::string("takenHero");
    CharSelectSession->HandleCharRenameOpcode(pkt);

    std::unique_ptr<SQLOperation> op(CharacterDatabase.PopQueuedOperationForTest());
    auto* task = dynamic_cast<PreparedStatementTask*>(op.get());
    ASSERT_NE(task, nullptr);

    PreparedStatementBase const* stmt = task->GetStatementForTest();
    ASSERT_NE(stmt, nullptr);
    EXPECT_EQ(stmt->GetIndex(), uint32(CHAR_SEL_CHAR_RENAME_INFO));

    auto const& params = stmt->GetParameters();
    ASSERT_GE(params.size(), 3u);
    if (auto const* boundName = std::get_if<std::string>(&params[0].data))
        EXPECT_EQ(*boundName, "Takenhero");
    else
        ADD_FAILURE() << "Parameter 0 should be the normalized name";

    if (auto const* boundGuid = std::get_if<uint32>(&params[1].data))
        EXPECT_EQ(*boundGuid, ownGuid.GetCounter());
    else
        ADD_FAILURE() << "Parameter 1 should be the character guid";

    if (auto const* boundAccount = std::get_if<uint32>(&params[2].data))
        EXPECT_EQ(*boundAccount, CharSelectSession->GetAccountId());
    else
        ADD_FAILURE() << "Parameter 2 should be the account id";

    // Rename flag set and requested name already taken -> CHAR_CREATE_NAME_IN_USE, no DB update.
    task->SetResultForTest(std::make_shared<InMemoryRenameInfoResultSet>(
        ownGuid.GetCounter(), "OldHero", AT_LOGIN_RENAME, 1));
    CharSelectSession->GetQueryProcessor().ProcessReadyCallbacks();

    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_RENAME);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_CREATE_NAME_IN_USE));
    EXPECT_EQ(DrainQueuedOperations(CharacterDatabase), 0u);

    std::shared_ptr<CharacterRenameInfo> info = std::make_shared<TestRenameInfo>(ownGuid, "Takenhero");

    // Only a character that has to be renamed gets this answer.
    CharScreenPacketCapture::Sent.clear();
    CharSelectSession->HandleCharRenameCallBack(
        info, std::make_shared<InMemoryRenameInfoResultSet>(ownGuid.GetCounter(), "OldHero", 0, 1));

    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_RENAME);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_CREATE_ERROR));

    // No matching character row keeps CHAR_CREATE_ERROR.
    CharScreenPacketCapture::Sent.clear();
    CharSelectSession->HandleCharRenameCallBack(info, PreparedQueryResult(nullptr));

    ASSERT_EQ(CharScreenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Opcode, SMSG_CHAR_RENAME);
    ASSERT_EQ(CharScreenPacketCapture::Sent[0].Body.size(), 1u);
    EXPECT_EQ(CharScreenPacketCapture::Sent[0].Body[0], uint8(CHAR_CREATE_ERROR));
}
