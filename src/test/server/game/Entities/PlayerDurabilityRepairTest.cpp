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

#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include <string>
#include <string_view>
#include <vector>

namespace
{
// Rare plate, item level 200: DurabilityCosts 335 per point (plate column), DurabilityQuality 1.25 (id 8).
constexpr uint32 TEST_REPAIR_ITEM_ENTRY = 900601;
constexpr uint32 TEST_REPAIR_ITEM_LEVEL = 200;
constexpr uint32 TEST_REPAIR_PLATE_COST = 335;
constexpr float TEST_REPAIR_RARE_QUALITY_MOD = 1.25f;
constexpr uint32 TEST_REPAIR_MAX_DURABILITY = 100;
constexpr uint32 TEST_REPAIR_GUILD_ID = 9602;

// Collects the SMSG_GUILD_COMMAND_RESULT packets sent to Session (the test session has no socket).
class RepairGuildResultCapture : public ServerScript
{
public:
    struct Result
    {
        int32 Command;
        int32 Error;
    };

    RepairGuildResultCapture() : ServerScript("RepairGuildResultCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_GUILD_COMMAND_RESULT)
            return;

        WorldPacket copy(packet);
        int32 command = 0;
        std::string name;
        int32 error = 0;
        copy >> command >> name >> error;
        Sent.push_back(Result{ command, error });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new RepairGuildResultCapture();
    }

    inline static RepairGuildResultCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<Result> Sent;
};

class RepairTestGuild : public Guild
{
public:
    explicit RepairTestGuild(uint64 bankMoney)
    {
        m_id = TEST_REPAIR_GUILD_ID;
        m_name = "RepairGuild";
        m_bankMoney = bankMoney;
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights, uint32 moneyPerDay)
    {
        m_ranks.emplace_back(m_id, rankId, name, rights, moneyPerDay);
    }

    void AddMemberForTest(ObjectGuid guid, uint8 rankId)
    {
        m_members.emplace(std::piecewise_construct, std::forward_as_tuple(guid.GetCounter()),
            std::forward_as_tuple(m_id, guid, rankId));
    }
};

std::vector<uint32> ExtractStatementIndices(TransactionBase const* trans)
{
    std::vector<uint32> indices;
    if (!trans)
        return indices;

    for (SQLElementData const& elem : trans->GetQueriesForTest())
    {
        if (elem.type != SQL_ELEMENT_PREPARED)
            continue;

        if (PreparedStatementBase* stmt = std::get<PreparedStatementBase*>(elem.element))
            indices.push_back(stmt->GetIndex());
    }

    return indices;
}

// One entry per queued character DB operation, with the prepared statement indices it holds.
std::vector<std::vector<uint32>> DrainQueuedStatements()
{
    std::vector<std::vector<uint32>> batches;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        if (auto* txTask = dynamic_cast<TransactionTask*>(op))
            batches.push_back(ExtractStatementIndices(txTask->GetTransactionForTest()));
        else if (auto* stmtTask = dynamic_cast<PreparedStatementTask*>(op))
        {
            std::vector<uint32> single;
            if (PreparedStatementBase const* stmt = stmtTask->GetStatementForTest())
                single.push_back(stmt->GetIndex());

            batches.push_back(single);
        }
        else
            batches.emplace_back();

        delete op;
    }

    return batches;
}

void EnsureDurabilityDBC()
{
    static bool initialized = false;
    if (initialized)
        return;
    initialized = true;

    // HandleMemberWithdrawMoney calls the guild hooks
    ScriptRegistry<GuildScript>::InitEnabledHooksIfNeeded(GUILDHOOK_END);

    auto* cost = new DurabilityCostsEntry{};
    cost->Itemlvl = TEST_REPAIR_ITEM_LEVEL;
    cost->multiplier[ItemSubClassToDurabilityMultiplierId(ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_PLATE)] = TEST_REPAIR_PLATE_COST;
    sDurabilityCostsStore.SetEntry(TEST_REPAIR_ITEM_LEVEL, cost);

    uint32 const qualityId = (ITEM_QUALITY_RARE + 1) * 2;
    auto* quality = new DurabilityQualityEntry{};
    quality->Id = qualityId;
    quality->quality_mod = TEST_REPAIR_RARE_QUALITY_MOD;
    sDurabilityQualityStore.SetEntry(qualityId, quality);
}

class PlayerDurabilityRepairTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EnsureDurabilityDBC();
        RepairGuildResultCapture::EnsureRegistered();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedStatements();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));

        ChestTemplate.ItemId = TEST_REPAIR_ITEM_ENTRY;
        ChestTemplate.Class = ITEM_CLASS_ARMOR;
        ChestTemplate.SubClass = ITEM_SUBCLASS_ARMOR_PLATE;
        ChestTemplate.InventoryType = INVTYPE_CHEST;
        ChestTemplate.Quality = ITEM_QUALITY_RARE;
        ChestTemplate.ItemLevel = TEST_REPAIR_ITEM_LEVEL;
        ChestTemplate.MaxDurability = TEST_REPAIR_MAX_DURABILITY;
        ChestTemplate.Stackable = 1;
        ChestTemplate.AllowableClass = -1;
        ChestTemplate.AllowableRace = -1;
        ChestTemplate.Bonding = NO_BIND;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        OldTemplateSize = templates->size();
        if (templates->size() <= TEST_REPAIR_ITEM_ENTRY)
            templates->resize(TEST_REPAIR_ITEM_ENTRY + 1);

        (*templates)[TEST_REPAIR_ITEM_ENTRY] = &ChestTemplate;

        Tester = CreateTestPlayer(9602, "RepairTester");
        Tester->SetMoney(100000);

        RepairGuildResultCapture::Session = Tester->GetSession();
        RepairGuildResultCapture::Sent.clear();
    }

    void TearDown() override
    {
        RepairGuildResultCapture::Session = nullptr;
        RepairGuildResultCapture::Sent.clear();

        sGuildMgr->RemoveGuild(TEST_REPAIR_GUILD_ID);
        delete GuildObj;
        GuildObj = nullptr;
        DrainQueuedStatements();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_REPAIR_ITEM_ENTRY] = nullptr;
        templates->resize(OldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    // A chest in the backpack, already saved, that lost lostDurability points.
    Item* AddDamagedChest(uint32 lostDurability)
    {
        ItemPosCountVec dest;
        if (Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_REPAIR_ITEM_ENTRY, 1) != EQUIP_ERR_OK)
            return nullptr;

        Item* item = Tester->StoreNewItem(dest, TEST_REPAIR_ITEM_ENTRY, true);
        if (!item)
            return nullptr;

        item->SetUInt32Value(ITEM_FIELD_DURABILITY, TEST_REPAIR_MAX_DURABILITY - lostDurability);
        Tester->SaveInventoryAndGoldToDB(CharacterDatabase.BeginTransaction());
        return item;
    }

    RepairTestGuild* CreateGuild(uint64 bankMoney, uint32 repairPerDay)
    {
        auto* guild = new RepairTestGuild(bankMoney);
        guild->AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL, GUILD_WITHDRAW_MONEY_UNLIMITED);
        guild->AddRankForTest(GR_OFFICER, "Repair", GR_RIGHT_EMPTY | GR_RIGHT_WITHDRAW_REPAIR, repairPerDay);
        guild->AddMemberForTest(Tester->GetGUID(), repairPerDay == GUILD_WITHDRAW_MONEY_UNLIMITED ? GR_GUILDMASTER : GR_OFFICER);
        sGuildMgr->AddGuild(guild);
        Tester->SetUInt32Value(PLAYER_GUILDID, TEST_REPAIR_GUILD_ID);
        GuildObj = guild;
        return guild;
    }

    TestPlayer* Tester = nullptr;
    RepairTestGuild* GuildObj = nullptr;
    ItemTemplate ChestTemplate{};
    std::size_t OldTemplateSize = 0;
};
} // namespace

// 2 points x 335 x 1.25 = 837.5: the client shows 838 (half away from zero).
TEST_F(PlayerDurabilityRepairTest, RepairCostRoundsHalfAwayFromZero)
{
    Item* chest = AddDamagedChest(2);
    ASSERT_NE(chest, nullptr);

    EXPECT_EQ(Tester->DurabilityRepair(chest->GetPos(), true, 1.0f, false), 0u);
    EXPECT_EQ(Tester->GetMoney(), 100000u - 838u);
    EXPECT_EQ(chest->GetUInt32Value(ITEM_FIELD_DURABILITY), TEST_REPAIR_MAX_DURABILITY);
}

// The discounted price is rounded to the nearest copper: 419 x 0.95 = 398.05 -> 398, 838 x 0.8 = 670.4 -> 670.
TEST_F(PlayerDurabilityRepairTest, DiscountedRepairCostRoundsToNearest)
{
    Item* friendlyChest = AddDamagedChest(1);
    Item* exaltedChest = AddDamagedChest(2);
    ASSERT_NE(friendlyChest, nullptr);
    ASSERT_NE(exaltedChest, nullptr);

    Tester->DurabilityRepair(friendlyChest->GetPos(), true, 1.0f - 0.05f, false);
    EXPECT_EQ(Tester->GetMoney(), 100000u - 398u);

    Tester->DurabilityRepair(exaltedChest->GetPos(), true, 1.0f - 0.05f * 4, false);
    EXPECT_EQ(Tester->GetMoney(), 100000u - 398u - 670u);
}

// Rate.RepairCost scales the price the client shows: 838 x 2.
TEST_F(PlayerDurabilityRepairTest, RepairCostRateAppliesToClientPrice)
{
    ON_CALL(*GetWorldMock(), getRate(RATE_REPAIRCOST)).WillByDefault(Return(2.0f));
    Item* chest = AddDamagedChest(2);
    ASSERT_NE(chest, nullptr);

    Tester->DurabilityRepair(chest->GetPos(), true, 1.0f, false);
    EXPECT_EQ(Tester->GetMoney(), 100000u - 1676u);
}

// A guild repair-all the bank cannot pay for gets one "not enough money" reply, not one per item.
TEST_F(PlayerDurabilityRepairTest, GuildRepairAllReportsNotEnoughMoneyOnce)
{
    RepairTestGuild* guild = CreateGuild(100, 100000);
    Item* first = AddDamagedChest(4);
    Item* second = AddDamagedChest(4);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);

    EXPECT_EQ(Tester->DurabilityRepairAll(true, 1.0f, true), 0u);
    EXPECT_EQ(guild->GetTotalBankMoney(), 100u);
    EXPECT_EQ(first->GetUInt32Value(ITEM_FIELD_DURABILITY), TEST_REPAIR_MAX_DURABILITY - 4);
    EXPECT_EQ(second->GetUInt32Value(ITEM_FIELD_DURABILITY), TEST_REPAIR_MAX_DURABILITY - 4);
    ASSERT_EQ(RepairGuildResultCapture::Sent.size(), 1u);
    EXPECT_EQ(RepairGuildResultCapture::Sent[0].Command, int32(GUILD_COMMAND_REPAIR));
    EXPECT_EQ(RepairGuildResultCapture::Sent[0].Error, int32(ERR_GUILD_NOT_ENOUGH_MONEY));
}

// Items within the daily allowance are still repaired; the refused ones are reported once.
// 4 points cost 4 x 335 x 1.25 = 1675, 8 points 3350.
TEST_F(PlayerDurabilityRepairTest, GuildRepairAllReportsWithdrawLimitOnce)
{
    RepairTestGuild* guild = CreateGuild(100000, 2000);
    Item* expensive = AddDamagedChest(8);
    Item* cheap = AddDamagedChest(4);
    Item* alsoExpensive = AddDamagedChest(8);
    ASSERT_NE(expensive, nullptr);
    ASSERT_NE(cheap, nullptr);
    ASSERT_NE(alsoExpensive, nullptr);

    EXPECT_EQ(Tester->DurabilityRepairAll(true, 1.0f, true), 1675u);
    EXPECT_EQ(guild->GetTotalBankMoney(), 100000u - 1675u);
    EXPECT_EQ(Tester->GetMoney(), 100000u);
    EXPECT_EQ(expensive->GetUInt32Value(ITEM_FIELD_DURABILITY), TEST_REPAIR_MAX_DURABILITY - 8);
    EXPECT_EQ(cheap->GetUInt32Value(ITEM_FIELD_DURABILITY), TEST_REPAIR_MAX_DURABILITY);
    EXPECT_EQ(alsoExpensive->GetUInt32Value(ITEM_FIELD_DURABILITY), TEST_REPAIR_MAX_DURABILITY - 8);
    ASSERT_EQ(RepairGuildResultCapture::Sent.size(), 1u);
    EXPECT_EQ(RepairGuildResultCapture::Sent[0].Command, int32(GUILD_COMMAND_REPAIR));
    EXPECT_EQ(RepairGuildResultCapture::Sent[0].Error, int32(ERR_GUILD_WITHDRAW_LIMIT));
}
