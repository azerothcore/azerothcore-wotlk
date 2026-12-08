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

#include "AuctionHouseMgr.h"
#include "Item.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <vector>

using namespace testing;

namespace
{
// Collects the SMSG_AUCTION_COMMAND_RESULT packets sent to Session (the test session has no socket).
class AuctionResultCapture : public ServerScript
{
public:
    AuctionResultCapture() : ServerScript("AuctionResultCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_AUCTION_COMMAND_RESULT)
            return;

        Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new AuctionResultCapture();
    }

    inline static AuctionResultCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

AuctionEntry MakeAuction(uint32 id, uint32 bid, ObjectGuid bidder)
{
    AuctionEntry auction{};
    auction.Id = id;
    auction.startbid = 10000;
    auction.bid = bid;
    auction.bidder = bidder;
    return auction;
}

class AuctionCommandResultTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        AuctionResultCapture::EnsureRegistered();

        originalWorld = sWorld.release();
        worldMock = new NiceMock<WorldMock>();
        sWorld.reset(worldMock);

        static std::string emptyString;
        ON_CALL(*worldMock, GetDataPath()).WillByDefault(ReturnRef(emptyString));
        ON_CALL(*worldMock, GetRealmName()).WillByDefault(ReturnRef(emptyString));
        ON_CALL(*worldMock, GetDefaultDbcLocale()).WillByDefault(Return(LOCALE_enUS));
        ON_CALL(*worldMock, getRate(_)).WillByDefault(Return(1.0f));
        ON_CALL(*worldMock, getBoolConfig(_)).WillByDefault(Return(false));
        ON_CALL(*worldMock, getIntConfig(_)).WillByDefault(Return(0));
        ON_CALL(*worldMock, getFloatConfig(_)).WillByDefault(Return(0.0f));

        session = new WorldSession(1, "auction", 0, nullptr, SEC_PLAYER, EXPANSION_WRATH_OF_THE_LICH_KING,
            0, LOCALE_enUS, 0, false, false, 0);

        AuctionResultCapture::Session = session;
        AuctionResultCapture::Sent.clear();
    }

    void TearDown() override
    {
        AuctionResultCapture::Session = nullptr;
        AuctionResultCapture::Sent.clear();

        // Intentional leak of the session to avoid database access in its destructor.
        IWorld* currentWorld = sWorld.release();
        delete currentWorld;
        worldMock = nullptr;

        sWorld.reset(originalWorld);
        originalWorld = nullptr;
        session = nullptr;
    }

    // The one packet sent, its three leading fields checked.
    WorldPacket& Result(uint32 auctionId, uint32 action, uint32 errorCode)
    {
        EXPECT_EQ(AuctionResultCapture::Sent.size(), 1u);
        if (AuctionResultCapture::Sent.empty())
            AuctionResultCapture::Sent.emplace_back(SMSG_AUCTION_COMMAND_RESULT, 0);

        WorldPacket& packet = AuctionResultCapture::Sent.front();
        EXPECT_EQ(packet.read<uint32>(), auctionId);
        EXPECT_EQ(packet.read<uint32>(), action);
        EXPECT_EQ(packet.read<uint32>(), errorCode);
        return packet;
    }

    IWorld* originalWorld = nullptr;
    NiceMock<WorldMock>* worldMock = nullptr;
    WorldSession* session = nullptr;
};
}

// A bid accepted carries the auction's new minimum increment: the client stores it in the browse row and suggests
// bid + increment as the next bid, which must be what HandleAuctionPlaceBid accepts (bid + 5%).
// cppcheck-suppress syntaxError
TEST_F(AuctionCommandResultTest, BidAcceptedCarriesMinIncrement)
{
    AuctionEntry auction = MakeAuction(9001, 10500, ObjectGuid::Create<HighGuid::Player>(1));
    session->SendAuctionCommandResult(&auction, AUCTION_PLACE_BID, ERR_AUCTION_OK);

    WorldPacket& packet = Result(9001, AUCTION_PLACE_BID, ERR_AUCTION_OK);
    EXPECT_EQ(packet.read<uint32>(), 525u);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// Below 20 copper 5% rounds to 0: the server still needs 1 copper more, and so does the client.
TEST_F(AuctionCommandResultTest, SmallBidMinIncrementIsOneCopper)
{
    AuctionEntry auction = MakeAuction(9002, 10, ObjectGuid::Create<HighGuid::Player>(1));
    session->SendAuctionCommandResult(&auction, AUCTION_PLACE_BID, ERR_AUCTION_OK);

    WorldPacket& packet = Result(9002, AUCTION_PLACE_BID, ERR_AUCTION_OK);
    EXPECT_EQ(packet.read<uint32>(), 1u);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// The client reads nothing after a sell or cancel accepted.
TEST_F(AuctionCommandResultTest, SellAcceptedHasNoMinIncrement)
{
    AuctionEntry auction = MakeAuction(9003, 0, ObjectGuid::Empty);
    session->SendAuctionCommandResult(&auction, AUCTION_SELL_ITEM, ERR_AUCTION_OK);

    WorldPacket& packet = Result(9003, AUCTION_SELL_ITEM, ERR_AUCTION_OK);
    EXPECT_EQ(packet.rpos(), packet.size());
}

TEST_F(AuctionCommandResultTest, CancelAcceptedHasNoMinIncrement)
{
    AuctionEntry auction = MakeAuction(9004, 12000, ObjectGuid::Create<HighGuid::Player>(1));
    session->SendAuctionCommandResult(&auction, AUCTION_CANCEL, ERR_AUCTION_OK);

    WorldPacket& packet = Result(9004, AUCTION_CANCEL, ERR_AUCTION_OK);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// Errors without an auction send id 0 and nothing else.
TEST_F(AuctionCommandResultTest, ErrorWithoutAuctionSendsIdZero)
{
    session->SendAuctionCommandResult(nullptr, AUCTION_PLACE_BID, ERR_AUCTION_ITEM_NOT_FOUND);

    WorldPacket& packet = Result(0, AUCTION_PLACE_BID, ERR_AUCTION_ITEM_NOT_FOUND);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// The client reads a uint32 inventory error after ERR_AUCTION_INVENTORY.
TEST_F(AuctionCommandResultTest, InventoryErrorCarriesBagResult)
{
    session->SendAuctionCommandResult(nullptr, AUCTION_SELL_ITEM, ERR_AUCTION_INVENTORY, EQUIP_ERR_ITEM_NOT_FOUND);

    WorldPacket& packet = Result(0, AUCTION_SELL_ITEM, ERR_AUCTION_INVENTORY);
    EXPECT_EQ(packet.read<uint32>(), uint32(EQUIP_ERR_ITEM_NOT_FOUND));
    EXPECT_EQ(packet.rpos(), packet.size());
}

// The client reads the high bidder, the bid and the min increment after ERR_AUCTION_HIGHER_BID.
TEST_F(AuctionCommandResultTest, HigherBidCarriesBidderBidAndMinIncrement)
{
    ObjectGuid const bidder = ObjectGuid::Create<HighGuid::Player>(42);
    AuctionEntry auction = MakeAuction(9005, 20000, bidder);
    session->SendAuctionCommandResult(&auction, AUCTION_PLACE_BID, ERR_AUCTION_HIGHER_BID);

    WorldPacket& packet = Result(9005, AUCTION_PLACE_BID, ERR_AUCTION_HIGHER_BID);
    EXPECT_EQ(packet.read<uint64>(), bidder.GetRawValue());
    EXPECT_EQ(packet.read<uint32>(), 20000u);
    EXPECT_EQ(packet.read<uint32>(), 1000u);
    EXPECT_EQ(packet.rpos(), packet.size());
}
