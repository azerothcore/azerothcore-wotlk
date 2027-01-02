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

// Game headers before the fixture: its `using namespace testing` makes Field and Optional ambiguous in them
#include "CharacterDatabase.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "GameTime.h"
#include "Mail.h"
#include "Player.h"
#include "PlayerSettings.h"
#include "PlayerTaxi.h"
#include "PreparedStatement.h"
#include "SpellHistory.h"
#include "Transaction.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestPlayer.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace
{
using namespace std::chrono_literals;

class MockCommitTransactionTask : public TransactionTask
{
public:
    MockCommitTransactionTask(std::shared_ptr<TransactionBase> trans, int errorCode)
        : TransactionTask(std::move(trans)), _errorCode(errorCode)
    {
    }

    bool RunExecute()
    {
        return Execute();
    }

protected:
    int TryExecute() override
    {
        return _errorCode;
    }

private:
    int _errorCode;
};

bool CommitTransactionForTest(CharacterDatabaseTransaction const& trans, int errorCode = 0)
{
    MockCommitTransactionTask task(trans, errorCode);
    return task.RunExecute();
}

class SaveProbePlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void CallSaveMail(CharacterDatabaseTransaction trans) { _SaveMail(trans); }
    void CallSaveEntryPoint(CharacterDatabaseTransaction trans) { _SaveEntryPoint(trans); }
    void CallSavePlayerSettings(CharacterDatabaseTransaction trans) { _SavePlayerSettings(trans); }
    void CallSaveCharacter(bool create, CharacterDatabaseTransaction trans) { _SaveCharacter(create, trans); }

    void AddMailForTest(Mail* mail)
    {
        m_mail.push_back(mail);
        m_mailsUpdated = true;
    }

    PlayerMails const& GetMailsForTest() const { return m_mail; }
    bool IsMailsUpdatedForTest() const { return m_mailsUpdated; }

    void SetEntryPointRawForTest(WorldLocation const& loc, uint32 taxi0, uint32 taxi1, uint32 mountSpell)
    {
        m_entryPointData.joinPos = loc;
        m_entryPointData.taxiPath[0] = taxi0;
        m_entryPointData.taxiPath[1] = taxi1;
        m_entryPointData.mountSpell = mountSpell;
    }

    PlayerTaxi& GetTaxiForTest() { return m_taxi; }
};

std::vector<PreparedStatementBase const*> PreparedStatementsOf(CharacterDatabaseTransaction const& trans)
{
    std::vector<PreparedStatementBase const*> out;
    for (SQLElementData const& elem : trans->GetQueriesForTest())
    {
        if (elem.type == SQL_ELEMENT_PREPARED)
            out.push_back(std::get<PreparedStatementBase*>(elem.element));
    }

    return out;
}

std::vector<uint32> StatementIndicesOf(CharacterDatabaseTransaction const& trans)
{
    std::vector<uint32> out;
    for (PreparedStatementBase const* stmt : PreparedStatementsOf(trans))
        out.push_back(stmt->GetIndex());

    return out;
}

class PlayerSaveOptimizationTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 80);

        Session = new WorldSession(4242, "SaveOptAcct", 0, nullptr, SEC_PLAYER, EXPANSION_WRATH_OF_THE_LICH_KING,
            0, LOCALE_enUS, 0, false, false, 0);
        Session->InitRBACDataForTest();
        ProbePlayer = new SaveProbePlayer(Session);
        ProbePlayer->ForceInitValues(7777);
        Session->SetPlayer(ProbePlayer);
        ProbePlayer->SetSession(Session);
        ProbePlayer->SetName("SaveOpt");
        ProbePlayer->SetMap(GetTestMap());
        ProbePlayer->AddToWorld();
        ProbePlayer->Relocate(10.0f, 20.0f, 30.0f, 1.5f);
    }

    void TearDown() override
    {
        ProbePlayer->RemoveFromWorld();
        ProbePlayer->ResetMap();
        ProbePlayer = nullptr;
        Session = nullptr;

        IntegrationTestFixture::TearDown();
    }

    SaveProbePlayer* ProbePlayer = nullptr;
    WorldSession* Session = nullptr;
};
} // namespace

TEST_F(PlayerSaveOptimizationTest, SaveMailSinglePassErasesDeletedAndPreservesOrder)
{
    auto makeMail = [](uint32 id, MailState state)
    {
        Mail* mail = new Mail{};
        mail->messageID = id;
        mail->state = state;
        return mail;
    };

    ProbePlayer->AddMailForTest(makeMail(1, MAIL_STATE_DELETED));
    ProbePlayer->AddMailForTest(makeMail(2, MAIL_STATE_UNCHANGED));
    ProbePlayer->AddMailForTest(makeMail(3, MAIL_STATE_DELETED));
    ProbePlayer->AddMailForTest(makeMail(4, MAIL_STATE_DELETED));
    ProbePlayer->AddMailForTest(makeMail(5, MAIL_STATE_CHANGED));
    ProbePlayer->AddMailForTest(makeMail(6, MAIL_STATE_UNCHANGED));
    ProbePlayer->AddMailForTest(makeMail(7, MAIL_STATE_DELETED));

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSaveMail(trans);

    EXPECT_FALSE(ProbePlayer->IsMailsUpdatedForTest());

    PlayerMails const& remaining = ProbePlayer->GetMailsForTest();
    ASSERT_EQ(remaining.size(), 3u);
    EXPECT_EQ(remaining[0]->messageID, 2u);
    EXPECT_EQ(remaining[1]->messageID, 5u);
    EXPECT_EQ(remaining[1]->state, MAIL_STATE_UNCHANGED);
    EXPECT_EQ(remaining[2]->messageID, 6u);
}

TEST_F(PlayerSaveOptimizationTest, SpellHistoryDirtyFlagSkipsUnchangedSavesAndTracksAllMutations)
{
    SpellHistory* history = ProbePlayer->GetSpellHistory();

    // Fresh SpellHistory is clean
    CharacterDatabaseTransaction trans0 = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(trans0);
    EXPECT_TRUE(trans0->GetQueriesForTest().empty());

    // AddCooldown marks dirty
    auto const futureEnd = GameTime::GetSystemTime() + 60s;
    history->AddCooldown(133, 0, futureEnd, 0, GameTime::GetSystemTime());

    CharacterDatabaseTransaction trans1 = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(trans1);
    EXPECT_EQ(StatementIndicesOf(trans1),
        (std::vector<uint32>{ CHAR_DEL_CHAR_SPELL_COOLDOWN, CHAR_INS_CHAR_SPELL_COOLDOWN }));

    // A failed commit must preserve dirty state so the next save retries
    EXPECT_FALSE(CommitTransactionForTest(trans1, 1062));
    CharacterDatabaseTransaction transRetry = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(transRetry);
    EXPECT_EQ(StatementIndicesOf(transRetry),
        (std::vector<uint32>{ CHAR_DEL_CHAR_SPELL_COOLDOWN, CHAR_INS_CHAR_SPELL_COOLDOWN }));
    EXPECT_TRUE(CommitTransactionForTest(transRetry));

    // After a successful commit, saving again without mutations skips DELETE + INSERT
    CharacterDatabaseTransaction trans2 = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(trans2);
    EXPECT_TRUE(trans2->GetQueriesForTest().empty());

    // A mutation during an in-flight save must stay dirty after the earlier save commits
    history->ModifyCooldown(133, -5000);
    CharacterDatabaseTransaction transInFlight = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(transInFlight);
    EXPECT_EQ(StatementIndicesOf(transInFlight),
        (std::vector<uint32>{ CHAR_DEL_CHAR_SPELL_COOLDOWN, CHAR_INS_CHAR_SPELL_COOLDOWN }));

    history->ModifyCooldown(133, -2000);
    EXPECT_TRUE(CommitTransactionForTest(transInFlight));

    CharacterDatabaseTransaction trans3 = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(trans3);
    EXPECT_EQ(StatementIndicesOf(trans3),
        (std::vector<uint32>{ CHAR_DEL_CHAR_SPELL_COOLDOWN, CHAR_INS_CHAR_SPELL_COOLDOWN }));
    EXPECT_TRUE(CommitTransactionForTest(trans3));

    // ResetCooldown marks dirty and writes DELETE only
    history->ResetCooldown(133);
    CharacterDatabaseTransaction trans4 = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(trans4);
    EXPECT_EQ(StatementIndicesOf(trans4), (std::vector<uint32>{ CHAR_DEL_CHAR_SPELL_COOLDOWN }));
    EXPECT_TRUE(CommitTransactionForTest(trans4));

    // ResetAllCooldowns on empty storage stays clean
    history->ResetAllCooldowns();
    CharacterDatabaseTransaction trans5 = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(trans5);
    EXPECT_TRUE(trans5->GetQueriesForTest().empty());

    // Expiration via Update() marks dirty
    history->AddCooldown(134, 0, GameTime::GetSystemTime() - 1s, 0, GameTime::GetSystemTime());
    CharacterDatabaseTransaction trans6 = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(trans6);
    EXPECT_FALSE(trans6->GetQueriesForTest().empty());
    EXPECT_TRUE(CommitTransactionForTest(trans6));

    history->Update();
    CharacterDatabaseTransaction trans7 = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(trans7);
    EXPECT_EQ(StatementIndicesOf(trans7), (std::vector<uint32>{ CHAR_DEL_CHAR_SPELL_COOLDOWN }));
    EXPECT_TRUE(CommitTransactionForTest(trans7));

    // LoadFromDB with empty result must preserve dirty state from cooldowns added earlier during load
    history->AddCooldown(135, 0, futureEnd, 0, GameTime::GetSystemTime());
    history->LoadFromDB<Player>(PreparedQueryResult(nullptr));
    CharacterDatabaseTransaction trans8 = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(trans8);
    EXPECT_EQ(StatementIndicesOf(trans8),
        (std::vector<uint32>{ CHAR_DEL_CHAR_SPELL_COOLDOWN, CHAR_INS_CHAR_SPELL_COOLDOWN }));
    EXPECT_TRUE(CommitTransactionForTest(trans8));

    // Out-of-order commits (older transaction commits after newer) leave stale rows in DB,
    // so savedGen reverts to the older generation and the next save must rewrite current state
    history->AddCooldown(136, 0, futureEnd, 0, GameTime::GetSystemTime());
    CharacterDatabaseTransaction transOld = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(transOld);

    history->ModifyCooldown(136, -1000);
    CharacterDatabaseTransaction transNew = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(transNew);

    EXPECT_TRUE(CommitTransactionForTest(transNew));
    EXPECT_TRUE(CommitTransactionForTest(transOld));

    CharacterDatabaseTransaction transRewrite = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(transRewrite);
    EXPECT_EQ(StatementIndicesOf(transRewrite), (std::vector<uint32>{
        CHAR_DEL_CHAR_SPELL_COOLDOWN, CHAR_INS_CHAR_SPELL_COOLDOWN, CHAR_INS_CHAR_SPELL_COOLDOWN }));
    EXPECT_TRUE(CommitTransactionForTest(transRewrite));

    CharacterDatabaseTransaction transClean = CharacterDatabase.BeginTransaction();
    history->SaveToDB<Player>(transClean);
    EXPECT_TRUE(transClean->GetQueriesForTest().empty());
}

TEST_F(PlayerSaveOptimizationTest, EntryPointDirtyFlagSkipsUnchangedSaves)
{
    // Loaded valid entry point without mutations must not rewrite on save
    ProbePlayer->SetEntryPointRawForTest(WorldLocation(0, 1.0f, 2.0f, 3.0f, 0.5f), 0, 0, 0);
    CharacterDatabaseTransaction trans0 = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSaveEntryPoint(trans0);
    EXPECT_TRUE(trans0->GetQueriesForTest().empty());

    // SetEntryPoint marks dirty; a failed commit preserves dirty state for retry
    ProbePlayer->SetEntryPoint();
    CharacterDatabaseTransaction trans1 = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSaveEntryPoint(trans1);
    EXPECT_EQ(StatementIndicesOf(trans1),
        (std::vector<uint32>{ CHAR_DEL_PLAYER_ENTRY_POINT, CHAR_INS_PLAYER_ENTRY_POINT }));
    EXPECT_FALSE(CommitTransactionForTest(trans1, 1062));

    CharacterDatabaseTransaction transRetry = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSaveEntryPoint(transRetry);
    EXPECT_EQ(StatementIndicesOf(transRetry),
        (std::vector<uint32>{ CHAR_DEL_PLAYER_ENTRY_POINT, CHAR_INS_PLAYER_ENTRY_POINT }));

    // Mutation during an in-flight save remains dirty after the earlier save commits
    ProbePlayer->SetEntryPoint();
    EXPECT_TRUE(CommitTransactionForTest(transRetry));

    CharacterDatabaseTransaction transAfterMut = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSaveEntryPoint(transAfterMut);
    EXPECT_EQ(StatementIndicesOf(transAfterMut),
        (std::vector<uint32>{ CHAR_DEL_PLAYER_ENTRY_POINT, CHAR_INS_PLAYER_ENTRY_POINT }));
    EXPECT_TRUE(CommitTransactionForTest(transAfterMut));

    // Second save without changes is skipped
    CharacterDatabaseTransaction trans2 = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSaveEntryPoint(trans2);
    EXPECT_TRUE(trans2->GetQueriesForTest().empty());

    // Out-of-order commits (older commits after newer) must trigger a rewrite on the next save
    ProbePlayer->SetEntryPoint();
    CharacterDatabaseTransaction transOld = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSaveEntryPoint(transOld);

    ProbePlayer->SetEntryPoint();
    CharacterDatabaseTransaction transNew = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSaveEntryPoint(transNew);

    EXPECT_TRUE(CommitTransactionForTest(transNew));
    EXPECT_TRUE(CommitTransactionForTest(transOld));

    CharacterDatabaseTransaction transRewrite = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSaveEntryPoint(transRewrite);
    EXPECT_EQ(StatementIndicesOf(transRewrite),
        (std::vector<uint32>{ CHAR_DEL_PLAYER_ENTRY_POINT, CHAR_INS_PLAYER_ENTRY_POINT }));
    EXPECT_TRUE(CommitTransactionForTest(transRewrite));
}

TEST_F(PlayerSaveOptimizationTest, PlayerSettingsDirtyTrackingAndSerializationParity)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_PLAYER_SETTINGS_ENABLED)).WillByDefault(::testing::Return(true));

    // Serialization byte-for-byte parity with legacy ostringstream output
    EXPECT_EQ(PlayerSettingsStore::SerializeSettingsData({}), "");
    EXPECT_EQ(PlayerSettingsStore::SerializeSettingsData({ PlayerSetting(0) }), "0 ");
    EXPECT_EQ(
        PlayerSettingsStore::SerializeSettingsData(
            { PlayerSetting(7), PlayerSetting(0), PlayerSetting(4294967295u) }),
        "7 0 4294967295 ");

    // No settings modified -> clean save
    CharacterDatabaseTransaction trans0 = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSavePlayerSettings(trans0);
    EXPECT_TRUE(trans0->GetQueriesForTest().empty());

    // Updating a setting marks only that source dirty; failed commit keeps it dirty
    ProbePlayer->UpdatePlayerSetting("src_a", 0, 5);
    ProbePlayer->UpdatePlayerSetting("src_b", 1, 9);
    CharacterDatabaseTransaction trans1 = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSavePlayerSettings(trans1);
    EXPECT_EQ(StatementIndicesOf(trans1),
        (std::vector<uint32>{ CHAR_REP_CHAR_SETTINGS, CHAR_REP_CHAR_SETTINGS }));
    EXPECT_FALSE(CommitTransactionForTest(trans1, 1062));

    CharacterDatabaseTransaction transRetry = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSavePlayerSettings(transRetry);
    EXPECT_EQ(StatementIndicesOf(transRetry),
        (std::vector<uint32>{ CHAR_REP_CHAR_SETTINGS, CHAR_REP_CHAR_SETTINGS }));

    // Mutate src_b while transRetry is in flight; src_a becomes clean on commit while src_b stays dirty
    ProbePlayer->UpdatePlayerSetting("src_b", 1, 11);
    EXPECT_TRUE(CommitTransactionForTest(transRetry));

    // Re-writing src_a with the same value leaves src_a clean; only src_b is saved
    ProbePlayer->UpdatePlayerSetting("src_a", 0, 5);
    CharacterDatabaseTransaction trans3 = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSavePlayerSettings(trans3);
    std::vector<PreparedStatementBase const*> stmts3 = PreparedStatementsOf(trans3);
    ASSERT_EQ(stmts3.size(), 1u);
    EXPECT_EQ(stmts3[0]->GetIndex(), static_cast<uint32>(CHAR_REP_CHAR_SETTINGS));
    EXPECT_EQ(std::get<std::string>(stmts3[0]->GetParameters()[1].data), "src_b");
    EXPECT_EQ(std::get<std::string>(stmts3[0]->GetParameters()[2].data), "0 11 ");
    EXPECT_TRUE(CommitTransactionForTest(trans3));

    // After commit, subsequent save emits nothing (while retaining tracking entry)
    CharacterDatabaseTransaction trans4 = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSavePlayerSettings(trans4);
    EXPECT_TRUE(trans4->GetQueriesForTest().empty());

    // Out-of-order commits (older commits after newer and after a clean save) must trigger a rewrite
    ProbePlayer->UpdatePlayerSetting("src_b", 1, 12);
    CharacterDatabaseTransaction transOld = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSavePlayerSettings(transOld);

    ProbePlayer->UpdatePlayerSetting("src_b", 1, 13);
    CharacterDatabaseTransaction transNew = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSavePlayerSettings(transNew);

    EXPECT_TRUE(CommitTransactionForTest(transNew));

    // A clean save while transOld is still in flight must NOT erase the tracking entry
    CharacterDatabaseTransaction transCleanMid = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSavePlayerSettings(transCleanMid);
    EXPECT_TRUE(transCleanMid->GetQueriesForTest().empty());

    // Now transOld commits late, overwriting DB with value 12; next save must rewrite value 13
    EXPECT_TRUE(CommitTransactionForTest(transOld));

    CharacterDatabaseTransaction transRewrite = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSavePlayerSettings(transRewrite);
    std::vector<PreparedStatementBase const*> stmtsRewrite = PreparedStatementsOf(transRewrite);
    ASSERT_EQ(stmtsRewrite.size(), 1u);
    EXPECT_EQ(stmtsRewrite[0]->GetIndex(), static_cast<uint32>(CHAR_REP_CHAR_SETTINGS));
    EXPECT_EQ(std::get<std::string>(stmtsRewrite[0]->GetParameters()[1].data), "src_b");
    EXPECT_EQ(std::get<std::string>(stmtsRewrite[0]->GetParameters()[2].data), "0 13 ");
    EXPECT_TRUE(CommitTransactionForTest(transRewrite));
}

TEST_F(PlayerSaveOptimizationTest, SaveCharacterFormattingMatchesLegacyOStringStream)
{
    PlayerTaxi& taxi = ProbePlayer->GetTaxiForTest();
    taxi.SetTaximaskNode(2);
    taxi.SetTaximaskNode(23);
    taxi.SetTaximaskNode(213);
    taxi.SetFlightMasterFactionTemplateId(12);
    taxi.AddTaxiDestination(2);
    taxi.AddTaxiDestination(23);

    ProbePlayer->SetUInt32Value(PLAYER_EXPLORED_ZONES_1 + 0, 0x00000001u);
    ProbePlayer->SetUInt32Value(PLAYER_EXPLORED_ZONES_1 + 127, 0xFFFFFFFFu);
    ProbePlayer->SetUInt32Value(PLAYER_VISIBLE_ITEM_1_ENTRYID, 12345u);
    ProbePlayer->SetInt32Value(PLAYER_VISIBLE_ITEM_16_ENTRYID, -23456); // broken weapon, saved as 23456
    ProbePlayer->SetUInt32Value(PLAYER_VISIBLE_ITEM_16_ENCHANTMENT, 0x80000001u); // packed, saved unchanged
    ProbePlayer->SetUInt32Value(PLAYER__FIELD_KNOWN_TITLES, 0x55AAu);

    // Build expected strings using legacy ostringstream logic
    std::ostringstream expectedTaximask;
    expectedTaximask << taxi;

    std::ostringstream expectedExplored;
    for (uint32 i = 0; i < PLAYER_EXPLORED_ZONES_SIZE; ++i)
        expectedExplored << ProbePlayer->GetUInt32Value(PLAYER_EXPLORED_ZONES_1 + i) << ' ';

    std::ostringstream expectedEquip;
    for (uint32 i = 0; i < EQUIPMENT_SLOT_END; ++i)
        expectedEquip << std::abs(ProbePlayer->GetInt32Value(PLAYER_VISIBLE_ITEM_1_ENTRYID + i * 2)) << ' '
                      << ProbePlayer->GetUInt32Value(PLAYER_VISIBLE_ITEM_1_ENCHANTMENT + i * 2) << ' ';

    for (uint32 i = INVENTORY_SLOT_BAG_START; i < INVENTORY_SLOT_BAG_END; ++i)
        expectedEquip << "0 0 ";

    std::ostringstream expectedTitles;
    for (uint32 i = 0; i < KNOWN_TITLES_SIZE * 2; ++i)
        expectedTitles << ProbePlayer->GetUInt32Value(PLAYER__FIELD_KNOWN_TITLES + i) << ' ';

    EXPECT_EQ(taxi.SaveTaxiDestinationsToString(), "12 2 23 ");

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    ProbePlayer->CallSaveCharacter(false, trans);

    std::vector<PreparedStatementBase const*> stmts = PreparedStatementsOf(trans);
    ASSERT_EQ(stmts.size(), 1u);
    EXPECT_EQ(stmts[0]->GetIndex(), static_cast<uint32>(CHAR_UPD_CHARACTER));

    auto const& params = stmts[0]->GetParameters();
    // Collect all string parameters emitted by CHAR_UPD_CHARACTER in order:
    // name, taximask, taxi_path, exploredZones, equipmentCache, knownTitles
    std::vector<std::string> stringParams;
    for (PreparedStatementData const& param : params)
    {
        if (std::holds_alternative<std::string>(param.data))
            stringParams.push_back(std::get<std::string>(param.data));
    }

    ASSERT_EQ(stringParams.size(), 6u);
    EXPECT_EQ(stringParams[0], "SaveOpt");
    EXPECT_EQ(stringParams[1], expectedTaximask.str());
    EXPECT_EQ(stringParams[2], "12 2 23 ");
    EXPECT_EQ(stringParams[3], expectedExplored.str());
    EXPECT_EQ(stringParams[4], expectedEquip.str());
    EXPECT_EQ(stringParams[5], expectedTitles.str());
}
