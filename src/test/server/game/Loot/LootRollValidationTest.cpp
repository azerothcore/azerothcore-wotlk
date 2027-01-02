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
#include "Group.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ROLL_ITEM_ID = 900200;

struct RollPacketEvent
{
    uint16 Opcode = 0;
    ObjectGuid TargetGuid;
    uint8 RollNumber = 0;
    uint8 RollType = 0;
    WorldSession const* Receiver = nullptr;
    uint32 Received = 0;
    uint32 Created = 0;
    uint32 SendChatMessage = 0;
    uint32 ItemId = 0;
    uint32 Count = 0;
};

class LootRollPacketCapture : public ServerScript
{
public:
    LootRollPacketCapture() : ServerScript("LootRollPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || (session != Session && (!SecondSession || session != SecondSession)))
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_LOOT_ROLL)
        {
            WorldPacket copy(packet);
            ObjectGuid sourceGuid;
            uint32 slot = 0;
            ObjectGuid targetGuid;
            uint32 itemId = 0;
            uint32 suffix = 0;
            int32 propId = 0;
            uint8 rollNumber = 0;
            uint8 rollType = 0;
            uint8 autoPass = 0;
            copy >> sourceGuid >> slot >> targetGuid >> itemId >> suffix >> propId >> rollNumber >> rollType >> autoPass;
            Events.push_back({ opcode, targetGuid, rollNumber, rollType, session });
        }
        else if (opcode == SMSG_LOOT_ROLL_WON)
        {
            WorldPacket copy(packet);
            ObjectGuid sourceGuid;
            uint32 slot = 0;
            uint32 itemId = 0;
            uint32 suffix = 0;
            int32 propId = 0;
            ObjectGuid winnerGuid;
            uint8 rollNumber = 0;
            uint8 rollType = 0;
            copy >> sourceGuid >> slot >> itemId >> suffix >> propId >> winnerGuid >> rollNumber >> rollType;
            Events.push_back({ opcode, winnerGuid, rollNumber, rollType, session });
        }
        else if (opcode == SMSG_LOOT_ALL_PASSED)
        {
            Events.push_back({ opcode, ObjectGuid::Empty, 0, 0, session });
        }
        else if (opcode == SMSG_LOOT_START_ROLL)
        {
            WorldPacket copy(packet);
            ObjectGuid itemGuid;
            uint32 mapId = 0;
            uint32 slot = 0;
            uint32 itemId = 0;
            uint32 suffix = 0;
            int32 propId = 0;
            uint32 count = 0;
            uint32 countdown = 0;
            uint8 voteMask = 0;
            copy >> itemGuid >> mapId >> slot >> itemId >> suffix >> propId >> count >> countdown >> voteMask;
            Events.push_back({ opcode, itemGuid, voteMask, 0, session });
        }
        else if (opcode == SMSG_ITEM_PUSH_RESULT)
        {
            WorldPacket copy(packet);
            RollPacketEvent ev;
            ev.Opcode = opcode;
            ev.Receiver = session;
            copy >> ev.TargetGuid >> ev.Received >> ev.Created >> ev.SendChatMessage;
            copy.read_skip(sizeof(uint8) + sizeof(uint32));
            copy >> ev.ItemId;
            copy.read_skip(sizeof(uint32) + sizeof(int32));
            copy >> ev.Count;
            Events.push_back(ev);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new LootRollPacketCapture();
    }

    static void Reset(WorldSession* session, WorldSession* secondSession = nullptr)
    {
        Session = session;
        SecondSession = secondSession;
        Events.clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
        Session = nullptr;
        SecondSession = nullptr;
    }

    inline static LootRollPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static WorldSession* SecondSession = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<RollPacketEvent> Events;
};

class LootRollTestGroup : public Group
{
public:
    LootRollTestGroup(Player* leader, std::vector<Player*> const& members)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(900300);
        m_leaderGuid = leader->GetGUID();
        m_groupType = GROUPTYPE_NORMAL;
        m_lootMethod = GROUP_LOOT;
        m_lootThreshold = ITEM_QUALITY_UNCOMMON;

        for (Player* member : members)
        {
            m_memberSlots.push_back({ member->GetGUID(), member->GetName(), 0, 0, 0 });
            member->SetGroup(this, 0);
        }
    }

    ~LootRollTestGroup()
    {
        ClearRollsForTest();
    }

    Roll* AddRollForTest(ObjectGuid rollGuid, Loot* loot, uint8 slot, uint8 voteMask,
                         std::vector<std::pair<ObjectGuid, RollVote>> const& votes)
    {
        LootItem const& li = slot >= loot->items.size()
            ? loot->quest_items[slot - loot->items.size()]
            : loot->items[slot];
        Roll* roll = new Roll(rollGuid, li, false);
        roll->setLoot(loot);
        roll->itemSlot = slot;
        roll->rollVoteMask = voteMask;
        for (auto const& [guid, vote] : votes)
        {
            roll->playerVote[guid] = vote;
            ++roll->totalPlayersRolling;
        }
        RollId.push_back(roll);
        return roll;
    }

    void ClearRollsForTest()
    {
        for (Roll* roll : RollId)
            delete roll;
        RollId.clear();
    }
};

ItemTemplate MakeRollTestItemTemplate(uint32 entry)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_TRADE_GOODS;
    tmpl.SubClass = 0;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_UNCOMMON;
    tmpl.Stackable = 20;
    tmpl.MaxCount = 0;
    tmpl.DisenchantID = 0;
    return tmpl;
}

WorldPacket BuildLootRollPacket(ObjectGuid rollGuid, uint32 slot, uint8 rollType)
{
    WorldPacket pkt(CMSG_LOOT_ROLL, 8 + 4 + 1);
    pkt << rollGuid;
    pkt << slot;
    pkt << rollType;
    return pkt;
}

class LootRollValidationTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        LootRollPacketCapture::EnsureRegistered();

        _itemTemplate = MakeRollTestItemTemplate(TEST_ROLL_ITEM_ID);
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_ROLL_ITEM_ID)
            templates->resize(TEST_ROLL_ITEM_ID + 1, nullptr);

        _prevTemplate = (*templates)[TEST_ROLL_ITEM_ID];
        (*templates)[TEST_ROLL_ITEM_ID] = &_itemTemplate;

        _playerA = CreateTestPlayer(901001, "RollerA");
        _playerB = CreateTestPlayer(901002, "RollerB");
        ObjectAccessor::AddObject(static_cast<Player*>(_playerA));
        ObjectAccessor::AddObject(static_cast<Player*>(_playerB));

        _group = std::make_unique<LootRollTestGroup>(_playerA, std::vector<Player*>{ _playerA, _playerB });

        _loot.items.clear();
        LootStoreItem storeItem(TEST_ROLL_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1);
        LootItem li(storeItem);
        li.count = 1;
        li.is_blocked = true;
        _loot.items.push_back(li);
        _loot.unlootedCount = 1;
    }

    void TearDown() override
    {
        LootRollPacketCapture::Stop();
        _group.reset();

        if (_playerA)
        {
            _playerA->SetGroup(nullptr);
            ObjectAccessor::RemoveObject(static_cast<Player*>(_playerA));
        }

        if (_playerB)
        {
            _playerB->SetGroup(nullptr);
            ObjectAccessor::RemoveObject(static_cast<Player*>(_playerB));
        }

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_ROLL_ITEM_ID] = _prevTemplate;
        if (templates->size() > _oldTemplateSize)
            templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    uint32 CountCapturedOpcode(uint16 opcode) const
    {
        uint32 count = 0;
        for (RollPacketEvent const& ev : LootRollPacketCapture::Events)
            if (ev.Opcode == opcode)
                ++count;

        return count;
    }

    void ExpectItemPushAfterRollWon(WorldSession const* receiver, ObjectGuid winnerGuid, uint32 itemId, uint32 count)
    {
        std::size_t wonIndex = LootRollPacketCapture::Events.size();
        std::size_t pushIndex = LootRollPacketCapture::Events.size();
        uint32 wonCount = 0;
        uint32 pushCount = 0;

        for (std::size_t i = 0; i < LootRollPacketCapture::Events.size(); ++i)
        {
            RollPacketEvent const& ev = LootRollPacketCapture::Events[i];
            if (ev.Receiver != receiver)
                continue;

            if (ev.Opcode == SMSG_LOOT_ROLL_WON)
            {
                wonIndex = i;
                ++wonCount;
            }
            else if (ev.Opcode == SMSG_ITEM_PUSH_RESULT)
            {
                pushIndex = i;
                ++pushCount;
            }
        }

        ASSERT_EQ(wonCount, 1u);
        ASSERT_EQ(pushCount, 1u);
        EXPECT_GT(pushIndex, wonIndex);

        RollPacketEvent const& push = LootRollPacketCapture::Events[pushIndex];
        EXPECT_EQ(push.TargetGuid, winnerGuid);
        EXPECT_EQ(push.Received, 0u);
        EXPECT_EQ(push.Created, 0u);
        EXPECT_EQ(push.SendChatMessage, 1u);
        EXPECT_EQ(push.ItemId, itemId);
        EXPECT_EQ(push.Count, count);
    }

    // Rolls until each player has won a tie. About one roll in 100 ties, so a fair tie-break gets there long before
    // the limit.
    void ExpectBothPlayersCanWinTies(RollType typeA, RollType typeB)
    {
        constexpr uint32 maxRolls = 20000;

        // One copy each, so thousands of wins don't fill the bags
        _itemTemplate.MaxCount = 1;

        ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905040);
        bool wonTieA = false;
        bool wonTieB = false;
        for (uint32 i = 0; i < maxRolls && !(wonTieA && wonTieB); ++i)
        {
            _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_MASK,
                                   { { _playerA->GetGUID(), NOT_EMITED_YET },
                                     { _playerB->GetGUID(), NOT_EMITED_YET } });

            LootRollPacketCapture::Reset(_playerA->GetSession());
            ASSERT_TRUE(_group->CountRollVote(_playerA->GetGUID(), rollGuid, typeA));
            ASSERT_TRUE(_group->CountRollVote(_playerB->GetGUID(), rollGuid, typeB));
            ASSERT_TRUE(_group->GetRolls().empty());

            uint8 numberA = 0;
            uint8 numberB = 0;
            RollPacketEvent won;
            for (RollPacketEvent const& ev : LootRollPacketCapture::Events)
            {
                if (ev.Opcode == SMSG_LOOT_ROLL_WON)
                    won = ev;
                // Votes use the same packet with number 0 or 128
                else if (ev.Opcode == SMSG_LOOT_ROLL && ev.RollNumber >= 1 && ev.RollNumber <= 100)
                    (ev.TargetGuid == _playerA->GetGUID() ? numberA : numberB) = ev.RollNumber;
            }

            ASSERT_GT(numberA, 0u);
            ASSERT_GT(numberB, 0u);

            bool const wonByA = won.TargetGuid == _playerA->GetGUID();
            ASSERT_TRUE(wonByA || won.TargetGuid == _playerB->GetGUID());
            EXPECT_EQ(won.RollNumber, std::max(numberA, numberB));
            EXPECT_EQ(won.RollNumber, wonByA ? numberA : numberB);
            EXPECT_EQ(won.RollType, uint8(wonByA ? typeA : typeB));

            if (numberA == numberB)
                (wonByA ? wonTieA : wonTieB) = true;
        }

        EXPECT_TRUE(wonTieA);
        EXPECT_TRUE(wonTieB);
    }

    ItemTemplate _itemTemplate{};
    ItemTemplate* _prevTemplate = nullptr;
    std::size_t _oldTemplateSize = 0;
    TestPlayer* _playerA = nullptr;
    TestPlayer* _playerB = nullptr;
    std::unique_ptr<LootRollTestGroup> _group;
    Loot _loot;
};
} // namespace

TEST_F(LootRollValidationTest, DuplicateVoteDoesNotRecountOrEndRollEarly)
{
    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905001);
    Roll* roll = _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_NO_DISENCHANT,
                                        { { _playerA->GetGUID(), NOT_EMITED_YET },
                                          { _playerB->GetGUID(), NOT_EMITED_YET } });

    LootRollPacketCapture::Reset(_playerA->GetSession());

    WorldPacket firstNeed = BuildLootRollPacket(rollGuid, 0, ROLL_NEED);
    _playerA->GetSession()->HandleLootRoll(firstNeed);

    EXPECT_EQ(_group->GetRolls().size(), 1u);
    EXPECT_EQ(roll->totalNeed, 1u);
    EXPECT_EQ(roll->playerVote[_playerA->GetGUID()], NEED);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 1u);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL_WON), 0u);

    // Sending NEED a second time from the same player must be ignored.
    WorldPacket secondNeed = BuildLootRollPacket(rollGuid, 0, ROLL_NEED);
    _playerA->GetSession()->HandleLootRoll(secondNeed);

    ASSERT_EQ(_group->GetRolls().size(), 1u);
    EXPECT_EQ(roll->totalNeed, 1u);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 1u);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL_WON), 0u);

    // Once player B votes PASS, the roll resolves normally with player A winning.
    WorldPacket bPass = BuildLootRollPacket(rollGuid, 0, ROLL_PASS);
    _playerB->GetSession()->HandleLootRoll(bPass);

    EXPECT_TRUE(_group->GetRolls().empty());
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL_WON), 1u);
}

TEST_F(LootRollValidationTest, DisallowedDisenchantVoteIgnoredAndPlayerCanStillVote)
{
    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905002);
    Roll* roll = _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_NO_DISENCHANT,
                                        { { _playerA->GetGUID(), NOT_EMITED_YET },
                                          { _playerB->GetGUID(), NOT_EMITED_YET } });

    LootRollPacketCapture::Reset(_playerA->GetSession());

    WorldPacket disenchantPkt = BuildLootRollPacket(rollGuid, 0, ROLL_DISENCHANT);
    _playerA->GetSession()->HandleLootRoll(disenchantPkt);

    EXPECT_EQ(roll->totalGreed, 0u);
    EXPECT_EQ(roll->playerVote[_playerA->GetGUID()], NOT_EMITED_YET);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 0u);

    // Player A can still cast an allowed vote afterward.
    WorldPacket greedPkt = BuildLootRollPacket(rollGuid, 0, ROLL_GREED);
    _playerA->GetSession()->HandleLootRoll(greedPkt);

    EXPECT_EQ(roll->totalGreed, 1u);
    EXPECT_EQ(roll->playerVote[_playerA->GetGUID()], GREED);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 1u);
}

TEST_F(LootRollValidationTest, NeedRejectedOnGreedOnlyMask)
{
    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905003);
    Roll* roll = _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_FLAG_TYPE_PASS | ROLL_FLAG_TYPE_GREED,
                                        { { _playerA->GetGUID(), NOT_EMITED_YET },
                                          { _playerB->GetGUID(), NOT_EMITED_YET } });

    LootRollPacketCapture::Reset(_playerA->GetSession());

    WorldPacket needPkt = BuildLootRollPacket(rollGuid, 0, ROLL_NEED);
    _playerA->GetSession()->HandleLootRoll(needPkt);

    EXPECT_EQ(roll->totalNeed, 0u);
    EXPECT_EQ(roll->playerVote[_playerA->GetGUID()], NOT_EMITED_YET);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 0u);
}

TEST_F(LootRollValidationTest, AutoPassedPlayerCannotVoteNeed)
{
    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905004);
    Roll* roll = _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_NO_DISENCHANT,
                                        { { _playerA->GetGUID(), PASS },
                                          { _playerB->GetGUID(), NOT_EMITED_YET } });

    LootRollPacketCapture::Reset(_playerA->GetSession());

    WorldPacket needPkt = BuildLootRollPacket(rollGuid, 0, ROLL_NEED);
    _playerA->GetSession()->HandleLootRoll(needPkt);

    EXPECT_EQ(roll->totalNeed, 0u);
    EXPECT_EQ(roll->playerVote[_playerA->GetGUID()], PASS);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 0u);
}

TEST_F(LootRollValidationTest, InvalidRollTypeAtOrAboveMaxIsRejected)
{
    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905005);
    Roll* roll = _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_MASK,
                                        { { _playerA->GetGUID(), NOT_EMITED_YET } });
    // Artificially set totalPass to match totalPlayersRolling so reaching the end-check via MAX_ROLL_TYPE would close it.
    roll->totalPass = 1;

    WorldPacket maxTypePkt = BuildLootRollPacket(rollGuid, 0, MAX_ROLL_TYPE);
    _playerB->GetSession()->HandleLootRoll(maxTypePkt);

    EXPECT_EQ(_group->GetRolls().size(), 1u);
}

TEST_F(LootRollValidationTest, RemovePlayerFromRollsStillSettlesCompletedRoll)
{
    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905006);
    _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_NO_DISENCHANT,
                           { { _playerA->GetGUID(), NOT_EMITED_YET },
                             { _playerB->GetGUID(), NOT_EMITED_YET } });

    LootRollPacketCapture::Reset(_playerA->GetSession());

    WorldPacket aNeed = BuildLootRollPacket(rollGuid, 0, ROLL_NEED);
    _playerA->GetSession()->HandleLootRoll(aNeed);
    ASSERT_EQ(_group->GetRolls().size(), 1u);

    // Player B leaves before voting: remaining player A already voted, so the roll settles.
    _group->RemovePlayerFromRolls(_playerB->GetGUID());

    EXPECT_TRUE(_group->GetRolls().empty());
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL_WON), 1u);
}

TEST_F(LootRollValidationTest, PerPlayerNeedRestrictionRefusesNeedAndPreservesPendingMask)
{
    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905007);
    Roll* roll = _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_NO_DISENCHANT,
                                        { { _playerA->GetGUID(), NOT_EMITED_YET },
                                          { _playerB->GetGUID(), NOT_EMITED_YET } });
    roll->DisallowNeed(_playerA->GetGUID());

    LootRollPacketCapture::Reset(_playerA->GetSession());

    // Re-sending pending rolls preserves the stripped NEED bit for player A.
    _group->SendPendingRollsToPlayer(_playerA, GetTestMap());
    ASSERT_EQ(LootRollPacketCapture::Events.size(), 1u);
    EXPECT_EQ(LootRollPacketCapture::Events[0].Opcode, SMSG_LOOT_START_ROLL);
    EXPECT_EQ(LootRollPacketCapture::Events[0].RollNumber, uint8(ROLL_ALL_TYPE_NO_DISENCHANT & ~ROLL_FLAG_TYPE_NEED));

    // Player A's NEED vote is rejected, while player B can still NEED and player A can still GREED.
    LootRollPacketCapture::Reset(_playerA->GetSession());
    WorldPacket aNeed = BuildLootRollPacket(rollGuid, 0, ROLL_NEED);
    _playerA->GetSession()->HandleLootRoll(aNeed);
    EXPECT_EQ(roll->totalNeed, 0u);
    EXPECT_EQ(roll->playerVote[_playerA->GetGUID()], NOT_EMITED_YET);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 0u);

    WorldPacket aGreed = BuildLootRollPacket(rollGuid, 0, ROLL_GREED);
    _playerA->GetSession()->HandleLootRoll(aGreed);
    EXPECT_EQ(roll->totalGreed, 1u);
    EXPECT_EQ(roll->playerVote[_playerA->GetGUID()], GREED);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 1u);

    WorldPacket bNeed = BuildLootRollPacket(rollGuid, 0, ROLL_NEED);
    _playerB->GetSession()->HandleLootRoll(bNeed);
    EXPECT_TRUE(_group->GetRolls().empty());
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL_WON), 1u);
}

TEST_F(LootRollValidationTest, NeedWinLowersUnlootedCountOnlyForCountedItem)
{
    // The first item was never counted, the second one was.
    _loot.items.push_back(_loot.items[0]);
    _loot.items[1].is_counted = true;

    for (uint8 slot = 0; slot < 2; ++slot)
    {
        ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905010 + slot);
        _group->AddRollForTest(rollGuid, &_loot, slot, ROLL_ALL_TYPE_NO_DISENCHANT,
                               { { _playerA->GetGUID(), NOT_EMITED_YET } });

        WorldPacket vote = BuildLootRollPacket(rollGuid, slot, ROLL_NEED);
        _playerA->GetSession()->HandleLootRoll(vote);

        EXPECT_TRUE(_group->GetRolls().empty());
        EXPECT_TRUE(_loot.items[slot].is_looted);
        EXPECT_EQ(_loot.unlootedCount, slot == 0 ? 1u : 0u);
    }
}

TEST_F(LootRollValidationTest, GreedWinLowersUnlootedCountOnlyForCountedItem)
{
    // The first item was never counted, the second one was.
    _loot.items.push_back(_loot.items[0]);
    _loot.items[1].is_counted = true;

    for (uint8 slot = 0; slot < 2; ++slot)
    {
        ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905020 + slot);
        _group->AddRollForTest(rollGuid, &_loot, slot, ROLL_ALL_TYPE_NO_DISENCHANT,
                               { { _playerA->GetGUID(), NOT_EMITED_YET } });

        WorldPacket vote = BuildLootRollPacket(rollGuid, slot, ROLL_GREED);
        _playerA->GetSession()->HandleLootRoll(vote);

        EXPECT_TRUE(_group->GetRolls().empty());
        EXPECT_TRUE(_loot.items[slot].is_looted);
        EXPECT_EQ(_loot.unlootedCount, slot == 0 ? 1u : 0u);
    }
}

TEST_F(LootRollValidationTest, QuestItemOnlyRollAcceptsVotesAndSettles)
{
    Loot questOnlyLoot;
    LootStoreItem storeItem(TEST_ROLL_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1);
    LootItem li(storeItem);
    li.count = 1;
    li.is_blocked = true;
    questOnlyLoot.quest_items.push_back(li);
    questOnlyLoot.unlootedCount = 1;

    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905008);
    _group->AddRollForTest(rollGuid, &questOnlyLoot, 0, ROLL_ALL_TYPE_NO_DISENCHANT,
                           { { _playerA->GetGUID(), NOT_EMITED_YET },
                             { _playerB->GetGUID(), NOT_EMITED_YET } });

    LootRollPacketCapture::Reset(_playerA->GetSession());

    WorldPacket aNeed = BuildLootRollPacket(rollGuid, 0, ROLL_NEED);
    _playerA->GetSession()->HandleLootRoll(aNeed);
    ASSERT_EQ(_group->GetRolls().size(), 1u);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 1u);

    _group->RemovePlayerFromRolls(_playerB->GetGUID());
    EXPECT_TRUE(_group->GetRolls().empty());
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL_WON), 1u);
}

TEST_F(LootRollValidationTest, RemovePlayerFromRollsCleansUpInvalidatedRoll)
{
    Loot transientLoot;
    LootStoreItem storeItem(TEST_ROLL_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1);
    LootItem li(storeItem);
    li.count = 1;
    li.is_blocked = true;
    transientLoot.items.push_back(li);
    transientLoot.unlootedCount = 1;

    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905009);
    _group->AddRollForTest(rollGuid, &transientLoot, 0, ROLL_ALL_TYPE_NO_DISENCHANT,
                           { { _playerA->GetGUID(), NOT_EMITED_YET },
                             { _playerB->GetGUID(), NOT_EMITED_YET } });

    transientLoot.clear();
    _group->RemovePlayerFromRolls(_playerB->GetGUID());

    EXPECT_TRUE(_group->GetRolls().empty());
}

TEST_F(LootRollValidationTest, NeedWinBroadcastsItemPushAfterRollWon)
{
    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905030);
    _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_NO_DISENCHANT,
                           { { _playerA->GetGUID(), NOT_EMITED_YET },
                             { _playerB->GetGUID(), NOT_EMITED_YET } });

    LootRollPacketCapture::Reset(_playerA->GetSession(), _playerB->GetSession());

    WorldPacket aNeed = BuildLootRollPacket(rollGuid, 0, ROLL_NEED);
    _playerA->GetSession()->HandleLootRoll(aNeed);
    WorldPacket bPass = BuildLootRollPacket(rollGuid, 0, ROLL_PASS);
    _playerB->GetSession()->HandleLootRoll(bPass);

    EXPECT_TRUE(_group->GetRolls().empty());
    EXPECT_EQ(_playerA->GetItemCount(TEST_ROLL_ITEM_ID), 1u);
    ExpectItemPushAfterRollWon(_playerA->GetSession(), _playerA->GetGUID(), TEST_ROLL_ITEM_ID, 1u);
    ExpectItemPushAfterRollWon(_playerB->GetSession(), _playerA->GetGUID(), TEST_ROLL_ITEM_ID, 1u);
}

TEST_F(LootRollValidationTest, GreedWinBroadcastsItemPushAfterRollWon)
{
    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905031);
    _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_NO_DISENCHANT,
                           { { _playerA->GetGUID(), NOT_EMITED_YET },
                             { _playerB->GetGUID(), NOT_EMITED_YET } });

    LootRollPacketCapture::Reset(_playerA->GetSession(), _playerB->GetSession());

    WorldPacket aGreed = BuildLootRollPacket(rollGuid, 0, ROLL_GREED);
    _playerA->GetSession()->HandleLootRoll(aGreed);
    WorldPacket bPass = BuildLootRollPacket(rollGuid, 0, ROLL_PASS);
    _playerB->GetSession()->HandleLootRoll(bPass);

    EXPECT_TRUE(_group->GetRolls().empty());
    EXPECT_EQ(_playerA->GetItemCount(TEST_ROLL_ITEM_ID), 1u);
    ExpectItemPushAfterRollWon(_playerA->GetSession(), _playerA->GetGUID(), TEST_ROLL_ITEM_ID, 1u);
    ExpectItemPushAfterRollWon(_playerB->GetSession(), _playerA->GetGUID(), TEST_ROLL_ITEM_ID, 1u);
}

TEST_F(LootRollValidationTest, RemovePlayerFromRollsPassesLeaverAndStillSendsRollEnd)
{
    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905030);
    Roll* roll = _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_NO_DISENCHANT,
                                        { { _playerA->GetGUID(), NOT_EMITED_YET },
                                          { _playerB->GetGUID(), NOT_EMITED_YET } });

    LootRollPacketCapture::Reset(_playerA->GetSession());

    _playerB->SetGroup(nullptr);
    _group->RemovePlayerFromRolls(_playerB->GetGUID());

    ASSERT_EQ(_group->GetRolls().size(), 1u);
    EXPECT_EQ(roll->totalPlayersRolling, 2u);
    EXPECT_EQ(roll->totalPass, 1u);
    EXPECT_EQ(roll->playerVote[_playerB->GetGUID()], PASS);
    ASSERT_EQ(LootRollPacketCapture::Events.size(), 1u);
    EXPECT_EQ(LootRollPacketCapture::Events[0].Opcode, SMSG_LOOT_ROLL);
    EXPECT_EQ(LootRollPacketCapture::Events[0].TargetGuid, _playerB->GetGUID());
    EXPECT_EQ(LootRollPacketCapture::Events[0].RollNumber, 128u);
    EXPECT_EQ(LootRollPacketCapture::Events[0].RollType, uint8(ROLL_PASS));

    LootRollPacketCapture::Reset(_playerB->GetSession());

    WorldPacket aPass = BuildLootRollPacket(rollGuid, 0, ROLL_PASS);
    _playerA->GetSession()->HandleLootRoll(aPass);

    EXPECT_TRUE(_group->GetRolls().empty());
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ALL_PASSED), 1u);
}

TEST_F(LootRollValidationTest, LeaverNeedVoteIsWithdrawnAndLeaverStillGetsWinner)
{
    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905031);
    Roll* roll = _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_NO_DISENCHANT,
                                        { { _playerA->GetGUID(), NOT_EMITED_YET },
                                          { _playerB->GetGUID(), NOT_EMITED_YET } });

    WorldPacket aNeed = BuildLootRollPacket(rollGuid, 0, ROLL_NEED);
    _playerA->GetSession()->HandleLootRoll(aNeed);
    ASSERT_EQ(roll->totalNeed, 1u);

    LootRollPacketCapture::Reset(_playerA->GetSession());

    _playerA->SetGroup(nullptr);
    _group->RemovePlayerFromRolls(_playerA->GetGUID());

    ASSERT_EQ(_group->GetRolls().size(), 1u);
    EXPECT_EQ(roll->totalNeed, 0u);
    EXPECT_EQ(roll->totalPass, 1u);
    EXPECT_EQ(roll->playerVote[_playerA->GetGUID()], PASS);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 0u);

    WorldPacket bGreed = BuildLootRollPacket(rollGuid, 0, ROLL_GREED);
    _playerB->GetSession()->HandleLootRoll(bGreed);

    EXPECT_TRUE(_group->GetRolls().empty());
    EXPECT_EQ(_playerA->GetItemCount(TEST_ROLL_ITEM_ID), 0u);
    EXPECT_EQ(_playerB->GetItemCount(TEST_ROLL_ITEM_ID), 1u);

    auto const wonIt = std::ranges::find_if(LootRollPacketCapture::Events,
                                            [](RollPacketEvent const& ev) { return ev.Opcode == SMSG_LOOT_ROLL_WON; });
    ASSERT_NE(wonIt, LootRollPacketCapture::Events.end());
    EXPECT_EQ(wonIt->TargetGuid, _playerB->GetGUID());
    EXPECT_EQ(wonIt->RollType, uint8(ROLL_GREED));
}

TEST_F(LootRollValidationTest, MapTransferAcceptsOnlyPassAndHandlesMissingPlayer)
{
    if (!opcodeTable[CMSG_LOOT_ROLL])
        opcodeTable.Initialize();

    ASSERT_NE(opcodeTable[CMSG_LOOT_ROLL], nullptr);
    ASSERT_EQ(opcodeTable[CMSG_LOOT_ROLL]->Status, STATUS_LOGGEDIN_OR_RECENTLY_LOGGOUT);

    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(905032);
    Roll* roll = _group->AddRollForTest(rollGuid, &_loot, 0, ROLL_ALL_TYPE_MASK,
                                        { { _playerA->GetGUID(), NOT_EMITED_YET },
                                          { _playerB->GetGUID(), NOT_EMITED_YET } });

    WorldSession* sessionA = _playerA->GetSession();
    _playerA->RemoveFromWorld();
    ASSERT_FALSE(_playerA->IsInWorld());

    LootRollPacketCapture::Reset(_playerB->GetSession());

    for (RollType rollType : { ROLL_NEED, ROLL_GREED, ROLL_DISENCHANT })
    {
        WorldPacket vote = BuildLootRollPacket(rollGuid, 0, uint8(rollType));
        sessionA->HandleLootRoll(vote);
    }

    EXPECT_EQ(roll->totalNeed, 0u);
    EXPECT_EQ(roll->totalGreed, 0u);
    EXPECT_EQ(roll->playerVote[_playerA->GetGUID()], NOT_EMITED_YET);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 0u);

    // Without a player nothing happens
    sessionA->SetPlayer(nullptr);
    WorldPacket detachedPass = BuildLootRollPacket(rollGuid, 0, ROLL_PASS);
    sessionA->HandleLootRoll(detachedPass);
    sessionA->SetPlayer(_playerA);

    EXPECT_EQ(roll->totalPass, 0u);
    EXPECT_EQ(roll->playerVote[_playerA->GetGUID()], NOT_EMITED_YET);

    WorldPacket transferPass = BuildLootRollPacket(rollGuid, 0, ROLL_PASS);
    sessionA->HandleLootRoll(transferPass);

    EXPECT_EQ(roll->totalPass, 1u);
    EXPECT_EQ(roll->playerVote[_playerA->GetGUID()], PASS);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 1u);

    // Re-entering a map after passing must not re-open the roll window
    _playerA->AddToWorld();
    LootRollPacketCapture::Reset(sessionA);
    _group->SendPendingRollsToPlayer(_playerA, GetTestMap());
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_START_ROLL), 0u);
}

TEST_F(LootRollValidationTest, EitherPlayerCanWinTiedNeedRoll)
{
    ExpectBothPlayersCanWinTies(ROLL_NEED, ROLL_NEED);
}

TEST_F(LootRollValidationTest, EitherPlayerCanWinTiedGreedAndDisenchantRoll)
{
    ExpectBothPlayersCanWinTies(ROLL_GREED, ROLL_DISENCHANT);
}
