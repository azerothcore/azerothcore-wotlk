/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "DatabaseEnv.h"
#include "IntegrationTestFixture.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "TC9GrpcHandler.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <future>
#include <thread>
#include <vector>

namespace
{
using namespace std::chrono_literals;

constexpr uint32 TEST_GRPC_ITEM_ENTRY = 900701;
constexpr ObjectGuid::LowType TEST_GRPC_PLAYER_GUID = 9711;
constexpr ObjectGuid::LowType TEST_GRPC_OTHER_PLAYER_GUID = 9712;

// The handler runs on another thread; wait for the commit it queues.
SQLOperation* WaitForQueuedOperation()
{
    for (uint32 i = 0; i < 200; ++i)
    {
        if (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            return op;

        std::this_thread::sleep_for(10ms);
    }

    return nullptr;
}

// Stands in for the DB worker after a successful commit: sets the result the handler waits for.
// The promise is protected; a derived class may name it to form the member pointer.
struct CommitCompleter : TransactionWithResultTask
{
    static void Complete(SQLOperation* op)
    {
        if (auto* task = dynamic_cast<TransactionWithResultTask*>(op))
            (task->*(&CommitCompleter::m_result)).set_value(true);
    }
};

std::vector<uint32> StatementIndicesOf(SQLOperation const* op)
{
    std::vector<uint32> indices;
    auto const* txTask = dynamic_cast<TransactionTask const*>(op);
    if (!txTask)
        return indices;

    for (SQLElementData const& elem : txTask->GetTransactionForTest()->GetQueriesForTest())
    {
        if (elem.type != SQL_ELEMENT_PREPARED)
            continue;

        if (PreparedStatementBase* stmt = std::get<PreparedStatementBase*>(elem.element))
            indices.push_back(stmt->GetIndex());
    }

    return indices;
}

bool HasStatement(std::vector<uint32> const& statements, CharacterDatabaseStatements index)
{
    return std::find(statements.begin(), statements.end(), uint32(index)) != statements.end();
}

void DrainQueuedOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

// A handler that waits for a commit nobody took would block its future forever. On every exit
// path, drop queued commits until the handler has returned.
template <typename T>
struct ReleaseHandlerOnExit
{
    std::future<T>& Reply;

    ~ReleaseHandlerOnExit()
    {
        while (Reply.valid() && Reply.wait_for(10ms) != std::future_status::ready)
            DrainQueuedOperations();
    }
};

class TC9GrpcHandlerSaveTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedOperations();

        _template.ItemId = TEST_GRPC_ITEM_ENTRY;
        _template.Class = ITEM_CLASS_TRADE_GOODS;
        _template.InventoryType = INVTYPE_NON_EQUIP;
        _template.Quality = ITEM_QUALITY_NORMAL;
        _template.Stackable = 20;
        _template.AllowableClass = -1;
        _template.AllowableRace = -1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_GRPC_ITEM_ENTRY)
            templates->resize(TEST_GRPC_ITEM_ENTRY + 1);

        (*templates)[TEST_GRPC_ITEM_ENTRY] = &_template;

        PlayerObj = CreateTestPlayer(TEST_GRPC_PLAYER_GUID, "GrpcPlayer");
        PlayerObj->SetName("GrpcPlayer");
        PlayerObj->SetLevel(20);
        ObjectAccessor::AddObject<Player>(PlayerObj);
    }

    void TearDown() override
    {
        DrainQueuedOperations();
        ObjectAccessor::RemoveObject<Player>(PlayerObj);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_GRPC_ITEM_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* PlayerObj = nullptr;

private:
    ItemTemplate _template{};
    size_t _oldTemplateSize = 0;
};
} // namespace

// The sidecar acts on each reply right away, so the handlers must not reply
// before the change they report is committed. Completing the queued commit
// unblocks a handler that waits for it.

// cppcheck-suppress syntaxError
TEST_F(TC9GrpcHandlerSaveTest, ModifyMoneyRepliesAfterMoneyIsSaved)
{
    PlayerObj->SetMoney(1000);
    uint64 playerGuid = PlayerObj->GetGUID().GetRawValue();

    std::future<ModifyMoneyForPlayerResponse> reply = std::async(std::launch::async, [playerGuid]()
    {
        return ToCloud9GrpcHandler::ModifyMoneyForPlayer(playerGuid, 500);
    });
    ReleaseHandlerOnExit<ModifyMoneyForPlayerResponse> release{ reply };

    SQLOperation* commit = WaitForQueuedOperation();
    EXPECT_EQ(reply.wait_for(100ms), std::future_status::timeout) << "replied before the save was committed";
    bool queued = commit != nullptr;
    std::vector<uint32> statements = StatementIndicesOf(commit);
    CommitCompleter::Complete(commit);
    delete commit;
    ASSERT_TRUE(queued) << "no commit was queued";

    ModifyMoneyForPlayerResponse response = reply.get();
    EXPECT_TRUE(HasStatement(statements, CHAR_UDP_CHAR_MONEY));
    EXPECT_EQ(response.errorCode, PlayerMoneyErrorCodeNoError);
    EXPECT_EQ(response.newMoneyValue, 1500u);
}

// cppcheck-suppress syntaxError
TEST_F(TC9GrpcHandlerSaveTest, RemoveItemsRepliesAfterRemovalIsSaved)
{
    ItemPosCountVec dest;
    ASSERT_EQ(PlayerObj->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_GRPC_ITEM_ENTRY, 1), EQUIP_ERR_OK);
    Item* item = PlayerObj->StoreNewItem(dest, TEST_GRPC_ITEM_ENTRY, true);
    ASSERT_NE(item, nullptr);
    DrainQueuedOperations();

    uint64 playerGuid = PlayerObj->GetGUID().GetRawValue();
    uint64 itemGuid = item->GetGUID().GetRawValue();
    uint64 newOwnerGuid = ObjectGuid::Create<HighGuid::Player>(TEST_GRPC_OTHER_PLAYER_GUID).GetRawValue();

    std::future<RemoveItemsWithGuidsFromPlayerResponse> reply = std::async(std::launch::async,
        [playerGuid, itemGuid, newOwnerGuid]()
    {
        uint64 items[1] = { itemGuid };
        return ToCloud9GrpcHandler::RemoveItemsWithGuidsFromPlayer(playerGuid, items, 1, newOwnerGuid);
    });
    ReleaseHandlerOnExit<RemoveItemsWithGuidsFromPlayerResponse> release{ reply };

    SQLOperation* commit = WaitForQueuedOperation();
    EXPECT_EQ(reply.wait_for(100ms), std::future_status::timeout) << "replied before the removal was committed";
    bool queued = commit != nullptr;
    std::vector<uint32> statements = StatementIndicesOf(commit);
    CommitCompleter::Complete(commit);
    delete commit;
    ASSERT_TRUE(queued) << "no commit was queued";

    RemoveItemsWithGuidsFromPlayerResponse response = reply.get();
    EXPECT_TRUE(HasStatement(statements, CHAR_DEL_CHAR_INVENTORY_BY_ITEM));
    EXPECT_EQ(response.errorCode, PlayerItemErrorCodeNoError);
    ASSERT_EQ(response.updatedItemsSize, 1);
    EXPECT_EQ(response.updatedItems[0], itemGuid);
    free(response.updatedItems);
    EXPECT_FALSE(PlayerObj->HasItemCount(TEST_GRPC_ITEM_ENTRY, 1));
}

// cppcheck-suppress syntaxError
TEST_F(TC9GrpcHandlerSaveTest, AddExistingItemRepliesAfterItemIsSaved)
{
    AddExistingItemToPlayerRequest request{};
    request.playerGuid = PlayerObj->GetGUID().GetRawValue();
    request.itemGuid = ObjectGuid::Create<HighGuid::Item>(424242).GetRawValue();
    request.itemEntry = TEST_GRPC_ITEM_ENTRY;
    request.itemCount = 3;

    std::future<PlayerItemErrorCode> reply = std::async(std::launch::async, [&request]()
    {
        return ToCloud9GrpcHandler::AddExistingItemToPlayer(&request);
    });
    ReleaseHandlerOnExit<PlayerItemErrorCode> release{ reply };

    SQLOperation* commit = WaitForQueuedOperation();
    EXPECT_EQ(reply.wait_for(100ms), std::future_status::timeout) << "replied before the item was committed";
    bool queued = commit != nullptr;
    std::vector<uint32> statements = StatementIndicesOf(commit);
    CommitCompleter::Complete(commit);
    delete commit;
    ASSERT_TRUE(queued) << "no commit was queued";

    EXPECT_EQ(reply.get(), PlayerItemErrorCodeNoError);
    EXPECT_TRUE(HasStatement(statements, CHAR_REP_INVENTORY_ITEM));
    EXPECT_TRUE(PlayerObj->HasItemCount(TEST_GRPC_ITEM_ENTRY, 3));
}
