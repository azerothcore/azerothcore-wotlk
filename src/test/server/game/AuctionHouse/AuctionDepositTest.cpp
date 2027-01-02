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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "AuctionHouseMgr.h"
#include "Common.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "SharedDefines.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "IntegrationTestFixture.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_DEPOSIT_ITEM_ENTRY = 900701;

AuctionHouseEntry MakeHouse(AuctionHouseId houseId, uint32 depositPercent, uint32 cutPercent)
{
    AuctionHouseEntry entry{};
    entry.houseId = uint32(houseId);
    entry.depositPercent = depositPercent;
    entry.cutPercent = cutPercent;
    return entry;
}

class AuctionDepositTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _itemTemplate.ItemId = TEST_DEPOSIT_ITEM_ENTRY;
        _itemTemplate.Class = ITEM_CLASS_TRADE_GOODS;
        _itemTemplate.InventoryType = INVTYPE_NON_EQUIP;
        _itemTemplate.Quality = ITEM_QUALITY_NORMAL;
        _itemTemplate.Stackable = 1000;
        _itemTemplate.AllowableClass = -1;
        _itemTemplate.AllowableRace = -1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_DEPOSIT_ITEM_ENTRY)
            templates->resize(TEST_DEPOSIT_ITEM_ENTRY + 1);

        (*templates)[TEST_DEPOSIT_ITEM_ENTRY] = &_itemTemplate;

        _item.reset(Item::CreateItem(TEST_DEPOSIT_ITEM_ENTRY, 1, nullptr));
        ASSERT_NE(_item, nullptr);
    }

    void TearDown() override
    {
        _item.reset();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_DEPOSIT_ITEM_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    uint32 Deposit(AuctionHouseEntry const& house, uint32 duration, uint32 sellPrice, uint32 count = 1)
    {
        _itemTemplate.SellPrice = sellPrice;
        return AuctionHouseMgr::GetAuctionDeposit(&house, duration, _item.get(), count);
    }

    void SetDepositRate(float rate)
    {
        ON_CALL(*GetWorldMock(), getFloatConfig(RATE_AUCTION_DEPOSIT)).WillByDefault(Return(rate));
    }

    AuctionHouseEntry const AllianceHouse = MakeHouse(AuctionHouseId::Alliance, 5, 5);
    AuctionHouseEntry const HordeHouse = MakeHouse(AuctionHouseId::Horde, 5, 5);
    AuctionHouseEntry const NeutralHouse = MakeHouse(AuctionHouseId::Neutral, 25, 15);

private:
    ItemTemplate _itemTemplate{};
    std::unique_ptr<Item> _item;
    size_t _oldTemplateSize = 0;
};
}

// Faction auction houses (5%) truncate the 4-hour base deposit before multiplying by 3, 6 or 12.
TEST_F(AuctionDepositTest, FactionHousesTruncateBeforeDurationScaling)
{
    // SellPrice 707: base = (5 * 707) / 100 = 35; 12h is off by 1 copper without truncation.
    EXPECT_EQ(Deposit(AllianceHouse, 1 * MIN_AUCTION_TIME, 707), 105u);
    EXPECT_EQ(Deposit(HordeHouse, 1 * MIN_AUCTION_TIME, 707), 105u);
    EXPECT_EQ(Deposit(HordeHouse, 2 * MIN_AUCTION_TIME, 707), 210u);
    EXPECT_EQ(Deposit(HordeHouse, 4 * MIN_AUCTION_TIME, 707), 420u);

    // SellPrice 559: base = (5 * 559) / 100 = 27; 24h and 48h are off by 5 and 11 copper.
    EXPECT_EQ(Deposit(AllianceHouse, 1 * MIN_AUCTION_TIME, 559), 100u);
    EXPECT_EQ(Deposit(AllianceHouse, 2 * MIN_AUCTION_TIME, 559), 162u);
    EXPECT_EQ(Deposit(AllianceHouse, 4 * MIN_AUCTION_TIME, 559), 324u);
}

// Neutral auction house (25%) truncates the 4-hour base deposit across all three durations.
TEST_F(AuctionDepositTest, NeutralHouseTruncatesBeforeDurationScaling)
{
    // SellPrice 138: base = (25 * 138) / 100 = 34; 12h is off by 1 copper without truncation.
    EXPECT_EQ(Deposit(NeutralHouse, 1 * MIN_AUCTION_TIME, 138), 102u);

    // SellPrice 559: base = (25 * 559) / 100 = 139; 12h, 24h and 48h are off by 2, 4 and 9 copper.
    EXPECT_EQ(Deposit(NeutralHouse, 1 * MIN_AUCTION_TIME, 559), 417u);
    EXPECT_EQ(Deposit(NeutralHouse, 2 * MIN_AUCTION_TIME, 559), 834u);
    EXPECT_EQ(Deposit(NeutralHouse, 4 * MIN_AUCTION_TIME, 559), 1668u);
}

// Stack count multiplies the vendor value before integer division by 100.
TEST_F(AuctionDepositTest, StacksMultiplyBeforeTruncation)
{
    // 7 x 201 at 5%: (5 * 201 * 7) / 100 = 70; 12h is off by 1 copper without truncation.
    EXPECT_EQ(Deposit(AllianceHouse, 1 * MIN_AUCTION_TIME, 201, 7), 210u);

    // 3 x 499 at 5%: (5 * 499 * 3) / 100 = 74; differs from both float math and per-item truncation.
    EXPECT_EQ(Deposit(AllianceHouse, 1 * MIN_AUCTION_TIME, 499, 3), 222u);
    EXPECT_EQ(Deposit(AllianceHouse, 2 * MIN_AUCTION_TIME, 499, 3), 444u);
    EXPECT_EQ(Deposit(AllianceHouse, 4 * MIN_AUCTION_TIME, 499, 3), 888u);

    // 3 x 103 at 25%: (25 * 103 * 3) / 100 = 77; 48h is 924 instead of 927.
    EXPECT_EQ(Deposit(NeutralHouse, 4 * MIN_AUCTION_TIME, 103, 3), 924u);
}

// Items with no vendor price and items whose truncated deposit falls below 100 copper pay the minimum deposit.
TEST_F(AuctionDepositTest, MinimumDepositFloorAndZeroSellPrice)
{
    EXPECT_EQ(Deposit(AllianceHouse, 1 * MIN_AUCTION_TIME, 0), 100u);
    EXPECT_EQ(Deposit(HordeHouse, 2 * MIN_AUCTION_TIME, 0, 5), 100u);
    EXPECT_EQ(Deposit(NeutralHouse, 4 * MIN_AUCTION_TIME, 0, 20), 100u);

    // Base truncates to 8, so 8 * 12 = 96 clamps to 100 instead of exceeding it in float math.
    EXPECT_EQ(Deposit(AllianceHouse, 4 * MIN_AUCTION_TIME, 169), 100u);
    EXPECT_EQ(Deposit(HordeHouse, 4 * MIN_AUCTION_TIME, 179), 100u);
    EXPECT_EQ(Deposit(NeutralHouse, 4 * MIN_AUCTION_TIME, 35), 100u);
}

// Rate.Auction.Deposit scales both the truncated deposit and the minimum deposit floor.
TEST_F(AuctionDepositTest, DepositRateScalesTruncatedDepositAndMinimum)
{
    SetDepositRate(0.5f);
    EXPECT_EQ(Deposit(AllianceHouse, 4 * MIN_AUCTION_TIME, 559), 162u);
    EXPECT_EQ(Deposit(AllianceHouse, 4 * MIN_AUCTION_TIME, 179), 50u);
    EXPECT_EQ(Deposit(AllianceHouse, 1 * MIN_AUCTION_TIME, 0), 50u);

    SetDepositRate(1.5f);
    EXPECT_EQ(Deposit(NeutralHouse, 4 * MIN_AUCTION_TIME, 103), 450u);
    EXPECT_EQ(Deposit(NeutralHouse, 4 * MIN_AUCTION_TIME, 0), 150u);

    SetDepositRate(2.0f);
    EXPECT_EQ(Deposit(AllianceHouse, 4 * MIN_AUCTION_TIME, 559), 648u);
    EXPECT_EQ(Deposit(AllianceHouse, 4 * MIN_AUCTION_TIME, 179), 200u);

    SetDepositRate(0.0f);
    EXPECT_EQ(Deposit(AllianceHouse, 4 * MIN_AUCTION_TIME, 559), 0u);
    EXPECT_EQ(Deposit(AllianceHouse, 4 * MIN_AUCTION_TIME, 0), 0u);
}

// Expensive stacks where depositPercent * SellPrice * count exceeds UINT32_MAX must not overflow 32-bit math.
TEST_F(AuctionDepositTest, ExpensiveStackDoesNotOverflow32Bit)
{
    // 25 * 200001 * 999 = 4995024975 (> UINT32_MAX), base = 49950249.
    EXPECT_EQ(Deposit(NeutralHouse, 1 * MIN_AUCTION_TIME, 200001, 999), 149850747u);
    EXPECT_EQ(Deposit(NeutralHouse, 2 * MIN_AUCTION_TIME, 200001, 999), 299701494u);
    EXPECT_EQ(Deposit(NeutralHouse, 4 * MIN_AUCTION_TIME, 200001, 999), 599402988u);

    // 5 * 1000019 * 1000 = 5000095000 (> UINT32_MAX), base = 50000950.
    EXPECT_EQ(Deposit(AllianceHouse, 1 * MIN_AUCTION_TIME, 1000019, 1000), 150002850u);
    EXPECT_EQ(Deposit(AllianceHouse, 4 * MIN_AUCTION_TIME, 1000019, 1000), 600011400u);
}
