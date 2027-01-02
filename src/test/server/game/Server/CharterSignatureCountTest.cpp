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
#include "DatabaseEnv.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PetitionMgr.h"
#include "Player.h"
#include "PreparedStatement.h"
#include "QueryResult.h"
#include "SQLOperation.h"
#include "ScriptDefines/ArenaTeamScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "Transaction.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace
{
constexpr uint32 TEST_GUILD_PETITION_ID = 91310;
constexpr uint32 TEST_ARENA_PETITION_ID = 91311;
constexpr uint32 TEST_NON_CHARTER_ENTRY = 5864;

struct QueuedStatement
{
    uint32 Index = 0;
    uint32 FirstParam = 0;
};

class EnchantTimeUpdateCapture : public ServerScript
{
public:
    EnchantTimeUpdateCapture()
        : ServerScript("CharterEnchantTimeUpdateCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        if (packet.GetOpcode() == SMSG_PETITION_SIGN_RESULTS)
            ++SignResultCount;

        if (session == Session && packet.GetOpcode() == SMSG_ITEM_ENCHANT_TIME_UPDATE)
            ++EnchantTimeUpdateCount;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new EnchantTimeUpdateCapture();
    }

    inline static EnchantTimeUpdateCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static uint32 EnchantTimeUpdateCount = 0;
    inline static uint32 SignResultCount = 0;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

std::vector<QueuedStatement> CollectQueuedStatements()
{
    std::vector<QueuedStatement> result;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        std::unique_ptr<SQLOperation> guard(op);
        if (auto const* txTask = dynamic_cast<TransactionTask const*>(op))
        {
            for (SQLElementData const& elem : txTask->GetTransactionForTest()->GetQueriesForTest())
            {
                if (elem.type != SQL_ELEMENT_PREPARED)
                    continue;

                if (PreparedStatementBase const* stmt = std::get<PreparedStatementBase*>(elem.element))
                {
                    uint32 firstParam = 0;
                    if (auto const& params = stmt->GetParameters(); !params.empty())
                    {
                        if (uint32 const* val = std::get_if<uint32>(&params[0].data))
                            firstParam = *val;
                    }

                    result.push_back({ stmt->GetIndex(), firstParam });
                }
            }
        }
        else if (auto const* stmtTask = dynamic_cast<PreparedStatementTask const*>(op))
        {
            if (PreparedStatementBase const* stmt = stmtTask->GetStatementForTest())
            {
                uint32 firstParam = 0;
                if (auto const& params = stmt->GetParameters(); !params.empty())
                {
                    if (uint32 const* val = std::get_if<uint32>(&params[0].data))
                        firstParam = *val;
                }

                result.push_back({ stmt->GetIndex(), firstParam });
            }
        }
    }

    return result;
}

bool HasStatement(
    std::vector<QueuedStatement> const& statements, CharacterDatabaseStatements index, uint32 firstParam)
{
    for (QueuedStatement const& stmt : statements)
    {
        if (stmt.Index == uint32(index) && stmt.FirstParam == firstParam)
            return true;
    }

    return false;
}

bool HasStatementIndex(std::vector<QueuedStatement> const& statements, CharacterDatabaseStatements index)
{
    for (QueuedStatement const& stmt : statements)
    {
        if (stmt.Index == uint32(index))
            return true;
    }

    return false;
}

ItemTemplate MakeCharterTemplate(uint32 entry)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_MISC;
    tmpl.SubClass = ITEM_SUBCLASS_JUNK;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Flags = ITEM_FLAG_PETITION;
    tmpl.Bonding = BIND_WHEN_PICKED_UP;
    tmpl.MaxCount = 1;
    tmpl.Stackable = 1;
    tmpl.BuyCount = 1;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    return tmpl;
}

ItemTemplate MakePlainItemTemplate(uint32 entry)
{
    ItemTemplate tmpl = MakeCharterTemplate(entry);
    tmpl.Flags = ItemFlags{};
    tmpl.Bonding = NO_BIND;
    return tmpl;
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

struct InventoryDbRow
{
    uint32 CreatorGuid = 0;
    uint32 GiftCreatorGuid = 0;
    uint32 Count = 1;
    uint32 Duration = 0;
    std::string Charges = "0 0 0 0 0 ";
    uint32 Flags = ITEM_FIELD_FLAG_SOULBOUND;
    std::string Enchantments;
    int16 RandomPropertyId = 0;
    uint16 Durability = 0;
    uint32 PlayedTime = 0;
    std::string Text;
    uint32 Bag = 0;
    uint8 Slot = INVENTORY_SLOT_ITEM_START;
    uint32 ItemGuid = 0;
    uint32 ItemEntry = 0;
};

class InMemoryInventoryResultSet : public PreparedResultSet
{
public:
    explicit InMemoryInventoryResultSet(InventoryDbRow row)
        : InMemoryInventoryResultSet(std::vector<InventoryDbRow>{ std::move(row) }) { }

    explicit InMemoryInventoryResultSet(std::vector<InventoryDbRow> rows)
        : PreparedResultSet(nullptr, nullptr, 0, 0), _rows(std::move(rows))
    {
        m_fieldCount = 15;
        m_rowCount = _rows.size();
        m_rowPosition = 0;
        m_fieldMetadata.resize(15);

        auto setMeta = [&](uint32 idx, DatabaseFieldTypes type, char const* typeName)
        {
            m_fieldMetadata[idx].Index = idx;
            m_fieldMetadata[idx].Type = type;
            m_fieldMetadata[idx].TypeName = typeName;
        };

        setMeta(0, DatabaseFieldTypes::Int32, "INT");
        setMeta(1, DatabaseFieldTypes::Int32, "INT");
        setMeta(2, DatabaseFieldTypes::Int32, "INT");
        setMeta(3, DatabaseFieldTypes::Int32, "INT");
        setMeta(4, DatabaseFieldTypes::Binary, "TINYTEXT");
        setMeta(5, DatabaseFieldTypes::Int32, "INT");
        setMeta(6, DatabaseFieldTypes::Binary, "TEXT");
        setMeta(7, DatabaseFieldTypes::Int16, "SMALLINT");
        setMeta(8, DatabaseFieldTypes::Int16, "SMALLINT");
        setMeta(9, DatabaseFieldTypes::Int32, "INT");
        setMeta(10, DatabaseFieldTypes::Binary, "TEXT");
        setMeta(11, DatabaseFieldTypes::Int32, "INT");
        setMeta(12, DatabaseFieldTypes::Int8, "TINYINT");
        setMeta(13, DatabaseFieldTypes::Int32, "INT");
        setMeta(14, DatabaseFieldTypes::Int32, "INT");

        m_rows.resize(_rows.size() * 15);
        for (std::size_t r = 0; r < _rows.size(); ++r)
        {
            std::size_t const base = r * 15;
            InventoryDbRow const& row = _rows[r];
            m_rows[base + 0] = TestField(
                reinterpret_cast<char const*>(&row.CreatorGuid), sizeof(uint32), &m_fieldMetadata[0]);
            m_rows[base + 1] = TestField(
                reinterpret_cast<char const*>(&row.GiftCreatorGuid), sizeof(uint32), &m_fieldMetadata[1]);
            m_rows[base + 2] = TestField(
                reinterpret_cast<char const*>(&row.Count), sizeof(uint32), &m_fieldMetadata[2]);
            m_rows[base + 3] = TestField(
                reinterpret_cast<char const*>(&row.Duration), sizeof(uint32), &m_fieldMetadata[3]);
            m_rows[base + 4] = TestField(row.Charges.data(), uint32(row.Charges.size()), &m_fieldMetadata[4]);
            m_rows[base + 5] = TestField(
                reinterpret_cast<char const*>(&row.Flags), sizeof(uint32), &m_fieldMetadata[5]);
            m_rows[base + 6] = TestField(
                row.Enchantments.data(), uint32(row.Enchantments.size()), &m_fieldMetadata[6]);
            m_rows[base + 7] = TestField(
                reinterpret_cast<char const*>(&row.RandomPropertyId), sizeof(int16), &m_fieldMetadata[7]);
            m_rows[base + 8] = TestField(
                reinterpret_cast<char const*>(&row.Durability), sizeof(uint16), &m_fieldMetadata[8]);
            m_rows[base + 9] = TestField(
                reinterpret_cast<char const*>(&row.PlayedTime), sizeof(uint32), &m_fieldMetadata[9]);
            m_rows[base + 10] = TestField(row.Text.data(), uint32(row.Text.size()), &m_fieldMetadata[10]);
            m_rows[base + 11] = TestField(
                reinterpret_cast<char const*>(&row.Bag), sizeof(uint32), &m_fieldMetadata[11]);
            m_rows[base + 12] = TestField(
                reinterpret_cast<char const*>(&row.Slot), sizeof(uint8), &m_fieldMetadata[12]);
            m_rows[base + 13] = TestField(
                reinterpret_cast<char const*>(&row.ItemGuid), sizeof(uint32), &m_fieldMetadata[13]);
            m_rows[base + 14] = TestField(
                reinterpret_cast<char const*>(&row.ItemEntry), sizeof(uint32), &m_fieldMetadata[14]);
        }
    }

private:
    std::vector<InventoryDbRow> _rows;
};

class CharterTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void LoadInventoryForTest(PreparedQueryResult result)
    {
        _LoadInventory(std::move(result), 0);
    }
};

std::string MakeCharterEnchantmentsString(uint32 petitionId, uint32 signatures)
{
    std::string ench = std::to_string(petitionId) + " " + std::to_string(signatures) + " 0 ";
    for (uint32 i = 3; i < MAX_ENCHANTMENT_SLOT * MAX_ENCHANTMENT_OFFSET; ++i)
        ench += "0 ";
    return ench;
}

class CharterSignatureCountTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EnchantTimeUpdateCapture::EnsureRegistered();
        ScriptRegistry<ArenaTeamScript>::InitEnabledHooksIfNeeded(ARENATEAMHOOK_END);

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_ARENA)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GUILD)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_TRIAL_RESTRICTION_GUILD)).WillByDefault(Return(false));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(80));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MIN_PETITION_SIGNS)).WillByDefault(Return(9));

        _guildCharterTemplate = MakeCharterTemplate(GUILD_CHARTER);
        _arena2v2CharterTemplate = MakeCharterTemplate(ARENA_TEAM_CHARTER_2v2);
        _arenaCharterTemplate = MakeCharterTemplate(ARENA_TEAM_CHARTER_3v3);
        _plainItemTemplate = MakePlainItemTemplate(TEST_NON_CHARTER_ENTRY);

        auto* store = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = store->size();
        uint32 const maxEntry = ARENA_TEAM_CHARTER_3v3;
        if (store->size() <= maxEntry)
            store->resize(maxEntry + 1, nullptr);

        _savedTemplates[0] = (*store)[GUILD_CHARTER];
        _savedTemplates[1] = (*store)[ARENA_TEAM_CHARTER_2v2];
        _savedTemplates[2] = (*store)[ARENA_TEAM_CHARTER_3v3];
        _savedTemplates[3] = (*store)[TEST_NON_CHARTER_ENTRY];
        (*store)[GUILD_CHARTER] = &_guildCharterTemplate;
        (*store)[ARENA_TEAM_CHARTER_2v2] = &_arena2v2CharterTemplate;
        (*store)[ARENA_TEAM_CHARTER_3v3] = &_arenaCharterTemplate;
        (*store)[TEST_NON_CHARTER_ENTRY] = &_plainItemTemplate;
        _templatesInstalled = true;

        _ownerSession = std::make_unique<WorldSession>(91301, "CharterOwnerAcct", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        _ownerSession->InitRBACDataForTest();

        Owner = std::make_unique<CharterTestPlayer>(_ownerSession.get());
        Owner->ForceInitValues(91301);
        Owner->SetName("CharterOwner");
        _ownerSession->SetPlayer(Owner.get());
        Owner->SetSession(_ownerSession.get());
        Owner->SetMap(GetTestMap());
        Owner->AddToWorld();
        Owner->SetLevel(80);
        Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        ObjectAccessor::AddObject<Player>(Owner.get());

        Signer1 = CreateNamedPlayer(91302, "CharterSignerOne");
        Signer2 = CreateNamedPlayer(91303, "CharterSignerTwo");

        EnchantTimeUpdateCapture::Session = _ownerSession.get();
        EnchantTimeUpdateCapture::EnchantTimeUpdateCount = 0;
        EnchantTimeUpdateCapture::SignResultCount = 0;
        EnchantTimeUpdateCapture::Capturing = true;
    }

    void TearDown() override
    {
        EnchantTimeUpdateCapture::Capturing = false;
        EnchantTimeUpdateCapture::Session = nullptr;
        EnchantTimeUpdateCapture::EnchantTimeUpdateCount = 0;
        EnchantTimeUpdateCapture::SignResultCount = 0;

        for (ObjectGuid const& guid : Petitions)
            sPetitionMgr->RemovePetition(guid);
        Petitions.clear();

        if (Owner)
        {
            for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            {
                if (Owner->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    Owner->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
            }

            for (uint8 slot = BANK_SLOT_ITEM_START; slot < BANK_SLOT_ITEM_END; ++slot)
            {
                if (Owner->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    Owner->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
            }

            ObjectAccessor::RemoveObject<Player>(Owner.get());
            Owner->RemoveFromWorld();
            _ownerSession->SetPlayer(nullptr);
            Owner.reset();
        }

        _ownerSession.reset();

        for (TestPlayer* player : _signers)
            ObjectAccessor::RemoveObject<Player>(player);
        _signers.clear();

        if (_templatesInstalled)
        {
            auto* store = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            (*store)[GUILD_CHARTER] = _savedTemplates[0];
            (*store)[ARENA_TEAM_CHARTER_2v2] = _savedTemplates[1];
            (*store)[ARENA_TEAM_CHARTER_3v3] = _savedTemplates[2];
            (*store)[TEST_NON_CHARTER_ENTRY] = _savedTemplates[3];
            store->resize(_oldTemplateSize);
            _templatesInstalled = false;
        }

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateNamedPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetLevel(80);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        ObjectAccessor::AddObject<Player>(player);
        _signers.push_back(player);
        return player;
    }

    Item* GiveCharter(uint32 entry, uint8 petitionType, uint32 petitionId, std::string const& name)
    {
        ItemPosCountVec dest;
        InventoryResult msg = Owner->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1);
        if (msg != EQUIP_ERR_OK)
            return nullptr;

        Item* charter = Owner->StoreNewItem(dest, entry, true);
        if (!charter)
            return nullptr;

        charter->SetUInt32Value(ITEM_FIELD_ENCHANTMENT_1_1, petitionId);
        charter->SetState(ITEM_UNCHANGED, Owner.get());
        sPetitionMgr->AddPetition(charter->GetGUID(), Owner->GetGUID(), name, petitionType, petitionId);
        Petitions.push_back(charter->GetGUID());
        return charter;
    }

    static WorldPacket MakeSignPacket(ObjectGuid petitionGuid)
    {
        WorldPacket packet(CMSG_PETITION_SIGN, 8 + 1);
        packet << petitionGuid << uint8(0);
        return packet;
    }

    std::unique_ptr<CharterTestPlayer> Owner;
    TestPlayer* Signer1 = nullptr;
    TestPlayer* Signer2 = nullptr;

    std::vector<ObjectGuid> Petitions;

private:
    std::unique_ptr<WorldSession> _ownerSession;
    ItemTemplate _guildCharterTemplate{};
    ItemTemplate _arena2v2CharterTemplate{};
    ItemTemplate _arenaCharterTemplate{};
    ItemTemplate _plainItemTemplate{};
    std::array<ItemTemplate*, 4> _savedTemplates{};
    std::size_t _oldTemplateSize = 0;
    bool _templatesInstalled = false;
    std::vector<TestPlayer*> _signers;
};
}

// Signing a guild charter writes the updated signature count to the owner's charter item
// cppcheck-suppress syntaxError
TEST_F(CharterSignatureCountTest, SigningGuildCharterUpdatesOwnerItemSignatureCount)
{
    Item* charter = GiveCharter(GUILD_CHARTER, GUILD_CHARTER_TYPE, TEST_GUILD_PETITION_ID, "GuildSignTest");
    ASSERT_NE(charter, nullptr);
    EXPECT_EQ(charter->GetEnchantmentDuration(PERM_ENCHANTMENT_SLOT), 0u);

    WorldPacket sign1 = MakeSignPacket(charter->GetGUID());
    Signer1->GetSession()->HandlePetitionSignOpcode(sign1);

    EXPECT_EQ(charter->GetEnchantmentId(PERM_ENCHANTMENT_SLOT), TEST_GUILD_PETITION_ID);
    EXPECT_EQ(charter->GetEnchantmentDuration(PERM_ENCHANTMENT_SLOT), 1u);
    EXPECT_EQ(charter->GetState(), ITEM_CHANGED);

    WorldPacket sign2 = MakeSignPacket(charter->GetGUID());
    Signer2->GetSession()->HandlePetitionSignOpcode(sign2);

    EXPECT_EQ(charter->GetEnchantmentDuration(PERM_ENCHANTMENT_SLOT), 2u);
}

// Signing an arena team charter writes the updated signature count to the owner's charter item
// cppcheck-suppress syntaxError
TEST_F(CharterSignatureCountTest, SigningArenaCharterUpdatesOwnerItemSignatureCount)
{
    Item* charter = GiveCharter(
        ARENA_TEAM_CHARTER_3v3, ARENA_TEAM_CHARTER_3v3_TYPE, TEST_ARENA_PETITION_ID, "ArenaSignTest");
    ASSERT_NE(charter, nullptr);

    WorldPacket sign1 = MakeSignPacket(charter->GetGUID());
    Signer1->GetSession()->HandlePetitionSignOpcode(sign1);
    EXPECT_EQ(charter->GetEnchantmentDuration(PERM_ENCHANTMENT_SLOT), 1u);

    WorldPacket sign2 = MakeSignPacket(charter->GetGUID());
    Signer2->GetSession()->HandlePetitionSignOpcode(sign2);
    EXPECT_EQ(charter->GetEnchantmentDuration(PERM_ENCHANTMENT_SLOT), 2u);
}

// Removing a signer (guild/team join or character deletion) updates the online owner's charter count
// cppcheck-suppress syntaxError
TEST_F(CharterSignatureCountTest, RemovingSignerUpdatesOnlineOwnerCharterSignatureCount)
{
    Item* charter = GiveCharter(GUILD_CHARTER, GUILD_CHARTER_TYPE, TEST_GUILD_PETITION_ID, "RemoveSignTest");
    ASSERT_NE(charter, nullptr);

    sPetitionMgr->AddSignature(charter->GetGUID(), Signer1->GetSession()->GetAccountId(), Signer1->GetGUID());
    sPetitionMgr->AddSignature(charter->GetGUID(), Signer2->GetSession()->GetAccountId(), Signer2->GetGUID());
    charter->SetEnchantmentDuration(PERM_ENCHANTMENT_SLOT, 2, Owner.get());

    Player::RemovePetitionsAndSigns(Signer1->GetGUID(), GUILD_CHARTER_TYPE);
    EXPECT_EQ(charter->GetEnchantmentDuration(PERM_ENCHANTMENT_SLOT), 1u);

    Player::RemovePetitionsAndSigns(Signer2->GetGUID(), 10);
    EXPECT_EQ(charter->GetEnchantmentDuration(PERM_ENCHANTMENT_SLOT), 0u);
}

// Loading inventory syncs a charter's signature count from PetitionMgr and never expires it as a timed enchant
// cppcheck-suppress syntaxError
TEST_F(CharterSignatureCountTest, LoadingInventorySyncsCharterSignatureCountAndSurvivesEnchantTick)
{
    ObjectGuid const itemGuid = ObjectGuid::Create<HighGuid::Item>(91350);
    sPetitionMgr->AddPetition(
        itemGuid, Owner->GetGUID(), "OfflineSignTest", GUILD_CHARTER_TYPE, TEST_GUILD_PETITION_ID);
    Petitions.push_back(itemGuid);
    sPetitionMgr->AddSignature(itemGuid, Signer1->GetSession()->GetAccountId(), Signer1->GetGUID());
    sPetitionMgr->AddSignature(itemGuid, Signer2->GetSession()->GetAccountId(), Signer2->GetGUID());

    InventoryDbRow row;
    row.Enchantments = MakeCharterEnchantmentsString(TEST_GUILD_PETITION_ID, 0);
    row.ItemGuid = itemGuid.GetCounter();
    row.ItemEntry = GUILD_CHARTER;
    row.Slot = INVENTORY_SLOT_ITEM_START;

    Owner->LoadInventoryForTest(std::make_shared<InMemoryInventoryResultSet>(std::move(row)));

    Item* charter = Owner->GetItemByGuid(itemGuid);
    ASSERT_NE(charter, nullptr);
    EXPECT_EQ(charter->GetEnchantmentId(PERM_ENCHANTMENT_SLOT), TEST_GUILD_PETITION_ID);
    EXPECT_EQ(charter->GetEnchantmentDuration(PERM_ENCHANTMENT_SLOT), 2u);

    Owner->UpdateEnchantTime(5000);
    EXPECT_EQ(charter->GetEnchantmentId(PERM_ENCHANTMENT_SLOT), TEST_GUILD_PETITION_ID);
    EXPECT_EQ(charter->GetEnchantmentDuration(PERM_ENCHANTMENT_SLOT), 2u);
    EXPECT_EQ(EnchantTimeUpdateCapture::EnchantTimeUpdateCount, 0u);
}

// Registering item enchantment durations on a signed charter does not count down or clear slot 0
// cppcheck-suppress syntaxError
TEST_F(CharterSignatureCountTest, SignedCharterIsNotClearedByEnchantDurationTracking)
{
    Item* charter = GiveCharter(GUILD_CHARTER, GUILD_CHARTER_TYPE, TEST_GUILD_PETITION_ID, "DurationGuardTest");
    ASSERT_NE(charter, nullptr);
    charter->SetEnchantmentDuration(PERM_ENCHANTMENT_SLOT, 3, Owner.get());

    Owner->AddEnchantmentDurations(charter);
    Owner->UpdateEnchantTime(1000);

    EXPECT_EQ(charter->GetEnchantmentId(PERM_ENCHANTMENT_SLOT), TEST_GUILD_PETITION_ID);
    EXPECT_EQ(charter->GetEnchantmentDuration(PERM_ENCHANTMENT_SLOT), 3u);
    EXPECT_EQ(EnchantTimeUpdateCapture::EnchantTimeUpdateCount, 0u);
}

// Destroying a charter removes its petition and signatures in memory and DB while another item leaves them intact
// cppcheck-suppress syntaxError
TEST_F(CharterSignatureCountTest, DestroyingCharterRemovesPetitionAndSignatures)
{
    Item* charter = GiveCharter(GUILD_CHARTER, GUILD_CHARTER_TYPE, TEST_GUILD_PETITION_ID, "DestroyCharterTest");
    ASSERT_NE(charter, nullptr);
    ObjectGuid const charterGuid = charter->GetGUID();
    sPetitionMgr->AddSignature(charterGuid, Signer1->GetSession()->GetAccountId(), Signer1->GetGUID());

    ItemPosCountVec plainDest;
    ASSERT_EQ(Owner->CanStoreNewItem(NULL_BAG, NULL_SLOT, plainDest, TEST_NON_CHARTER_ENTRY, 1), EQUIP_ERR_OK);
    Item* plainItem = Owner->StoreNewItem(plainDest, TEST_NON_CHARTER_ENTRY, true);
    ASSERT_NE(plainItem, nullptr);

    DrainQueuedCharacterOperations();
    EnchantTimeUpdateCapture::SignResultCount = 0;

    // Destroying another item must not touch the charter's petition or signatures
    Owner->DestroyItem(plainItem->GetBagSlot(), plainItem->GetSlot(), true);
    EXPECT_NE(sPetitionMgr->GetPetition(charterGuid), nullptr);
    EXPECT_NE(sPetitionMgr->GetSignature(charterGuid), nullptr);
    std::vector<QueuedStatement> const plainOps = CollectQueuedStatements();
    EXPECT_FALSE(HasStatementIndex(plainOps, CHAR_DEL_PETITION_BY_ID));
    EXPECT_FALSE(HasStatementIndex(plainOps, CHAR_DEL_PETITION_SIGNATURE_BY_ID));

    // Destroying the charter removes it from stores and DB, and a later sign attempt gets no reply
    Owner->DestroyItem(charter->GetBagSlot(), charter->GetSlot(), true);
    EXPECT_EQ(sPetitionMgr->GetPetition(charterGuid), nullptr);
    EXPECT_EQ(sPetitionMgr->GetSignature(charterGuid), nullptr);

    std::vector<QueuedStatement> const charterOps = CollectQueuedStatements();
    EXPECT_TRUE(HasStatement(charterOps, CHAR_DEL_PETITION_BY_ID, TEST_GUILD_PETITION_ID));
    EXPECT_TRUE(HasStatement(charterOps, CHAR_DEL_PETITION_SIGNATURE_BY_ID, TEST_GUILD_PETITION_ID));

    WorldPacket lateSign = MakeSignPacket(charterGuid);
    Signer2->GetSession()->HandlePetitionSignOpcode(lateSign);
    EXPECT_EQ(EnchantTimeUpdateCapture::SignResultCount, 0u);
    EXPECT_EQ(sPetitionMgr->GetSignature(charterGuid), nullptr);
}

// Login removes orphaned charters from bags and bank while keeping a valid zero-signature charter
// cppcheck-suppress syntaxError
TEST_F(CharterSignatureCountTest, LoadingInventoryRemovesOrphanedChartersAndKeepsValidCharter)
{
    ObjectGuid const validGuid = ObjectGuid::Create<HighGuid::Item>(91360);
    ObjectGuid const orphanBagGuid = ObjectGuid::Create<HighGuid::Item>(91361);
    ObjectGuid const orphanBankGuid = ObjectGuid::Create<HighGuid::Item>(91362);

    sPetitionMgr->AddPetition(
        validGuid, Owner->GetGUID(), "ValidZeroSignTest", GUILD_CHARTER_TYPE, TEST_GUILD_PETITION_ID);
    Petitions.push_back(validGuid);

    InventoryDbRow validRow;
    validRow.Enchantments = MakeCharterEnchantmentsString(TEST_GUILD_PETITION_ID, 0);
    validRow.ItemGuid = validGuid.GetCounter();
    validRow.ItemEntry = GUILD_CHARTER;
    validRow.Slot = INVENTORY_SLOT_ITEM_START;

    InventoryDbRow orphanBagRow;
    orphanBagRow.Enchantments = MakeCharterEnchantmentsString(91361, 0);
    orphanBagRow.ItemGuid = orphanBagGuid.GetCounter();
    orphanBagRow.ItemEntry = ARENA_TEAM_CHARTER_2v2;
    orphanBagRow.Slot = INVENTORY_SLOT_ITEM_START + 1;

    InventoryDbRow orphanBankRow;
    orphanBankRow.Enchantments = MakeCharterEnchantmentsString(91362, 0);
    orphanBankRow.ItemGuid = orphanBankGuid.GetCounter();
    orphanBankRow.ItemEntry = ARENA_TEAM_CHARTER_3v3;
    orphanBankRow.Slot = BANK_SLOT_ITEM_START;

    DrainQueuedCharacterOperations();

    std::vector<InventoryDbRow> rows;
    rows.push_back(std::move(validRow));
    rows.push_back(std::move(orphanBagRow));
    rows.push_back(std::move(orphanBankRow));
    Owner->LoadInventoryForTest(std::make_shared<InMemoryInventoryResultSet>(std::move(rows)));

    EXPECT_NE(Owner->GetItemByGuid(validGuid), nullptr);
    EXPECT_EQ(Owner->GetItemByGuid(orphanBagGuid), nullptr);
    EXPECT_EQ(Owner->GetItemByGuid(orphanBankGuid), nullptr);

    std::vector<QueuedStatement> const ops = CollectQueuedStatements();
    EXPECT_TRUE(HasStatement(ops, CHAR_DEL_CHAR_INVENTORY_BY_ITEM, orphanBagGuid.GetCounter()));
    EXPECT_TRUE(HasStatement(ops, CHAR_DEL_ITEM_INSTANCE, orphanBagGuid.GetCounter()));
    EXPECT_TRUE(HasStatement(ops, CHAR_DEL_CHAR_INVENTORY_BY_ITEM, orphanBankGuid.GetCounter()));
    EXPECT_TRUE(HasStatement(ops, CHAR_DEL_ITEM_INSTANCE, orphanBankGuid.GetCounter()));
    EXPECT_FALSE(HasStatement(ops, CHAR_DEL_CHAR_INVENTORY_BY_ITEM, validGuid.GetCounter()));
    EXPECT_FALSE(HasStatement(ops, CHAR_DEL_ITEM_INSTANCE, validGuid.GetCounter()));
}

// Removing a petition for an offline owner deletes its charter item in DB and keeps petitions of other types
// cppcheck-suppress syntaxError
TEST_F(CharterSignatureCountTest, RemovePetitionByOwnerAndTypeRemovesOfflineCharterAndKeepsOtherType)
{
    ObjectGuid const offlineOwner = ObjectGuid::Create<HighGuid::Player>(91390);
    ObjectGuid const guildCharterGuid = ObjectGuid::Create<HighGuid::Item>(91370);
    ObjectGuid const arenaCharterGuid = ObjectGuid::Create<HighGuid::Item>(91371);

    sPetitionMgr->AddPetition(
        guildCharterGuid, offlineOwner, "OfflineGuildTest", GUILD_CHARTER_TYPE, TEST_GUILD_PETITION_ID);
    sPetitionMgr->AddPetition(
        arenaCharterGuid, offlineOwner, "OfflineArenaTest", ARENA_TEAM_CHARTER_3v3_TYPE, TEST_ARENA_PETITION_ID);
    Petitions.push_back(guildCharterGuid);
    Petitions.push_back(arenaCharterGuid);

    sPetitionMgr->AddSignature(guildCharterGuid, Signer1->GetSession()->GetAccountId(), Signer1->GetGUID());
    sPetitionMgr->AddSignature(arenaCharterGuid, Signer2->GetSession()->GetAccountId(), Signer2->GetGUID());

    DrainQueuedCharacterOperations();

    sPetitionMgr->RemovePetitionByOwnerAndType(offlineOwner, GUILD_CHARTER_TYPE);

    EXPECT_EQ(sPetitionMgr->GetPetition(guildCharterGuid), nullptr);
    EXPECT_EQ(sPetitionMgr->GetSignature(guildCharterGuid), nullptr);
    EXPECT_NE(sPetitionMgr->GetPetition(arenaCharterGuid), nullptr);
    EXPECT_NE(sPetitionMgr->GetSignature(arenaCharterGuid), nullptr);

    std::vector<QueuedStatement> const ops = CollectQueuedStatements();
    EXPECT_TRUE(HasStatement(ops, CHAR_DEL_CHAR_INVENTORY_BY_ITEM, guildCharterGuid.GetCounter()));
    EXPECT_TRUE(HasStatement(ops, CHAR_DEL_ITEM_INSTANCE, guildCharterGuid.GetCounter()));
    EXPECT_FALSE(HasStatement(ops, CHAR_DEL_CHAR_INVENTORY_BY_ITEM, arenaCharterGuid.GetCounter()));

    // Type 0 (character deletion) clears remaining petitions without queueing duplicate item deletes
    sPetitionMgr->RemovePetitionByOwnerAndType(offlineOwner, 0);
    EXPECT_EQ(sPetitionMgr->GetPetition(arenaCharterGuid), nullptr);
    EXPECT_EQ(sPetitionMgr->GetSignature(arenaCharterGuid), nullptr);

    std::vector<QueuedStatement> const charDeleteOps = CollectQueuedStatements();
    EXPECT_FALSE(HasStatementIndex(charDeleteOps, CHAR_DEL_CHAR_INVENTORY_BY_ITEM));
    EXPECT_FALSE(HasStatementIndex(charDeleteOps, CHAR_DEL_ITEM_INSTANCE));
}

// Online removal by type destroys only that charter without duplicate petition deletes, keeping other types
// cppcheck-suppress syntaxError
TEST_F(CharterSignatureCountTest, RemovePetitionByOwnerAndTypeOnlineKeepsOtherType)
{
    Item* guildCharter = GiveCharter(GUILD_CHARTER, GUILD_CHARTER_TYPE, TEST_GUILD_PETITION_ID, "OnlineGuildTest");
    Item* arenaCharter = GiveCharter(
        ARENA_TEAM_CHARTER_3v3, ARENA_TEAM_CHARTER_3v3_TYPE, TEST_ARENA_PETITION_ID, "OnlineArenaTest");
    ASSERT_NE(guildCharter, nullptr);
    ASSERT_NE(arenaCharter, nullptr);

    ObjectGuid const guildGuid = guildCharter->GetGUID();
    ObjectGuid const arenaGuid = arenaCharter->GetGUID();
    sPetitionMgr->AddSignature(guildGuid, Signer1->GetSession()->GetAccountId(), Signer1->GetGUID());
    sPetitionMgr->AddSignature(arenaGuid, Signer2->GetSession()->GetAccountId(), Signer2->GetGUID());

    DrainQueuedCharacterOperations();

    sPetitionMgr->RemovePetitionByOwnerAndType(Owner->GetGUID(), GUILD_CHARTER_TYPE);

    EXPECT_EQ(Owner->GetItemByGuid(guildGuid), nullptr);
    EXPECT_EQ(sPetitionMgr->GetPetition(guildGuid), nullptr);
    EXPECT_EQ(sPetitionMgr->GetSignature(guildGuid), nullptr);
    EXPECT_NE(Owner->GetItemByGuid(arenaGuid), nullptr);
    EXPECT_NE(sPetitionMgr->GetPetition(arenaGuid), nullptr);
    EXPECT_NE(sPetitionMgr->GetSignature(arenaGuid), nullptr);

    std::vector<QueuedStatement> const removeOps = CollectQueuedStatements();
    EXPECT_FALSE(HasStatementIndex(removeOps, CHAR_DEL_PETITION_BY_ID));
    EXPECT_FALSE(HasStatementIndex(removeOps, CHAR_DEL_PETITION_SIGNATURE_BY_ID));

    // Destroying the remaining charter cleans up its petition and signatures
    Owner->DestroyItem(arenaCharter->GetBagSlot(), arenaCharter->GetSlot(), true);
    EXPECT_EQ(sPetitionMgr->GetPetition(arenaGuid), nullptr);
    EXPECT_EQ(sPetitionMgr->GetSignature(arenaGuid), nullptr);

    std::vector<QueuedStatement> const destroyOps = CollectQueuedStatements();
    EXPECT_TRUE(HasStatement(destroyOps, CHAR_DEL_PETITION_BY_ID, TEST_ARENA_PETITION_ID));
    EXPECT_TRUE(HasStatement(destroyOps, CHAR_DEL_PETITION_SIGNATURE_BY_ID, TEST_ARENA_PETITION_ID));
}
