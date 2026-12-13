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

#include "Group.h"
#include "GroupMgr.h"
#include "IntegrationTestFixture.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_TIMEOUT_ITEM_ID = 900210;
constexpr ObjectGuid::LowType TEST_TIMEOUT_GROUP_ID = 900310;

struct TimeoutPacketEvent
{
    uint16 Opcode;
    ObjectGuid TargetGuid;
    uint8 RollType;
};

class TimeoutPacketCapture : public ServerScript
{
public:
    TimeoutPacketCapture() : ServerScript("TimeoutPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != Session)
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
            Events.push_back({ opcode, targetGuid, rollType });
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
            Events.push_back({ opcode, winnerGuid, rollType });
        }
        else if (opcode == SMSG_LOOT_ALL_PASSED)
        {
            Events.push_back({ opcode, ObjectGuid::Empty, 0 });
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TimeoutPacketCapture();
    }

    static void Reset(WorldSession* session)
    {
        Session = session;
        Events.clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
        Session = nullptr;
    }

    inline static TimeoutPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<TimeoutPacketEvent> Events;
};

class TimeoutTestGroup : public Group
{
public:
    TimeoutTestGroup(ObjectGuid::LowType groupLowGuid, Player* leader, std::vector<Player*> const& members)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(groupLowGuid);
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

    ~TimeoutTestGroup()
    {
        for (Roll* roll : RollId)
            delete roll;
        RollId.clear();
    }

    Roll* AddRollForTest(ObjectGuid rollGuid, Loot* loot, uint8 slot,
                         std::vector<std::pair<ObjectGuid, RollVote>> const& votes)
    {
        Roll* roll = new Roll(rollGuid, loot->items[slot], false);
        roll->setLoot(loot);
        roll->itemSlot = slot;
        roll->rollVoteMask = ROLL_ALL_TYPE_NO_DISENCHANT;
        for (auto const& [guid, vote] : votes)
        {
            roll->playerVote[guid] = vote;
            ++roll->totalPlayersRolling;
            if (vote == NEED)
                ++roll->totalNeed;
            else if (vote == GREED || vote == DISENCHANT)
                ++roll->totalGreed;
            else if (vote == PASS)
                ++roll->totalPass;
        }
        RollId.push_back(roll);
        return roll;
    }
};

ItemTemplate MakeTimeoutTestItemTemplate(uint32 entry)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_TRADE_GOODS;
    tmpl.SubClass = 0;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_UNCOMMON;
    tmpl.Stackable = 20;
    return tmpl;
}

void PopulateLootItem(Loot& loot, ObjectGuid sourceGuid)
{
    loot.items.clear();
    loot.sourceWorldObjectGUID = sourceGuid;
    LootStoreItem storeItem(TEST_TIMEOUT_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1);
    LootItem li(storeItem);
    li.count = 1;
    li.is_blocked = true;
    loot.items.push_back(li);
    loot.unlootedCount = 1;
}

class LootRollTimeoutDeferralTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        TimeoutPacketCapture::EnsureRegistered();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        sGroupMgr->ProcessPendingEndRolls();

        _itemTemplate = MakeTimeoutTestItemTemplate(TEST_TIMEOUT_ITEM_ID);
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_TIMEOUT_ITEM_ID)
            templates->resize(TEST_TIMEOUT_ITEM_ID + 1, nullptr);

        _prevTemplate = (*templates)[TEST_TIMEOUT_ITEM_ID];
        (*templates)[TEST_TIMEOUT_ITEM_ID] = &_itemTemplate;

        _playerA = CreateTestPlayer(902001, "TimeoutA");
        _playerB = CreateTestPlayer(902002, "TimeoutB");
        ObjectAccessor::AddObject(static_cast<Player*>(_playerA));
        ObjectAccessor::AddObject(static_cast<Player*>(_playerB));

        _group = std::make_unique<TimeoutTestGroup>(
            TEST_TIMEOUT_GROUP_ID, _playerA, std::vector<Player*>{ _playerA, _playerB });
        sGroupMgr->AddGroup(_group.get());
    }

    void TearDown() override
    {
        TimeoutPacketCapture::Stop();
        sGroupMgr->ProcessPendingEndRolls();

        if (_group)
        {
            sGroupMgr->RemoveGroup(_group.get());
            _group.reset();
        }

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
        (*templates)[TEST_TIMEOUT_ITEM_ID] = _prevTemplate;
        if (templates->size() > _oldTemplateSize)
            templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    uint32 CountCapturedOpcode(uint16 opcode) const
    {
        uint32 count = 0;
        for (TimeoutPacketEvent const& ev : TimeoutPacketCapture::Events)
            if (ev.Opcode == opcode)
                ++count;

        return count;
    }

    ItemTemplate _itemTemplate{};
    ItemTemplate* _prevTemplate = nullptr;
    std::size_t _oldTemplateSize = 0;
    TestPlayer* _playerA = nullptr;
    TestPlayer* _playerB = nullptr;
    std::unique_ptr<TimeoutTestGroup> _group;
};
} // namespace

TEST_F(LootRollTimeoutDeferralTest, CreatureTimeoutDefersEndRollUntilWorldTick)
{
    TestCreature* corpse = CreateTestCreature(903001, 903001, TEST_FACTION_HOSTILE_TO_ALL);
    corpse->GetMotionMaster()->MoveIdle();
    corpse->setDeathState(DeathState::Corpse);
    PopulateLootItem(corpse->loot, corpse->GetGUID());
    corpse->m_groupLootTimer = 500;
    corpse->lootingGroupLowGUID = _group->GetGUID().GetCounter();

    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(906001);
    _group->AddRollForTest(rollGuid, &corpse->loot, 0,
                           { { _playerA->GetGUID(), NEED },
                             { _playerB->GetGUID(), NOT_EMITED_YET } });

    TimeoutPacketCapture::Reset(_playerA->GetSession());

    // During Creature::Update (map thread), the roll timer queues end-roll without settling it inline.
    corpse->Update(1000);

    EXPECT_EQ(corpse->m_groupLootTimer, 0u);
    EXPECT_EQ(corpse->lootingGroupLowGUID, 0u);
    EXPECT_EQ(_group->GetRolls().size(), 1u);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL_WON), 0u);

    // Draining pending end-rolls on the world thread resolves the roll and awards it to player A.
    sGroupMgr->ProcessPendingEndRolls();

    EXPECT_TRUE(_group->GetRolls().empty());
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL_WON), 1u);

    bool sawTimeoutPassForB = false;
    for (TimeoutPacketEvent const& ev : TimeoutPacketCapture::Events)
        if (ev.Opcode == SMSG_LOOT_ROLL && ev.TargetGuid == _playerB->GetGUID() && ev.RollType == ROLL_PASS)
            sawTimeoutPassForB = true;

    EXPECT_TRUE(sawTimeoutPassForB);
}

TEST_F(LootRollTimeoutDeferralTest, CrossMapWinnerStillWinsWhenSettledOnWorldThread)
{
    TestMap otherMap;
    _playerA->RemoveFromWorld();
    _playerA->ResetMap();
    _playerA->SetMap(&otherMap);
    _playerA->AddToWorld();

    Loot loot;
    ObjectGuid const corpseGuid = ObjectGuid::Create<HighGuid::Unit>(903002, 903002);
    PopulateLootItem(loot, corpseGuid);

    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(906002);
    _group->AddRollForTest(rollGuid, &loot, 0,
                           { { _playerA->GetGUID(), NEED },
                             { _playerB->GetGUID(), NOT_EMITED_YET } });

    TimeoutPacketCapture::Reset(_playerA->GetSession());

    sGroupMgr->QueueEndRoll(_group->GetGUID().GetCounter(), corpseGuid);
    sGroupMgr->ProcessPendingEndRolls();

    EXPECT_TRUE(_group->GetRolls().empty());
    ASSERT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL_WON), 1u);

    ObjectGuid winnerGuid;
    for (TimeoutPacketEvent const& ev : TimeoutPacketCapture::Events)
        if (ev.Opcode == SMSG_LOOT_ROLL_WON)
            winnerGuid = ev.TargetGuid;

    EXPECT_EQ(winnerGuid, _playerA->GetGUID());

    _playerA->RemoveFromWorld();
    _playerA->ResetMap();
    _playerA->SetMap(GetTestMap());
    _playerA->AddToWorld();
}

TEST_F(LootRollTimeoutDeferralTest, MissingGroupBeforeWorldTickIsIgnored)
{
    ObjectGuid const corpseGuid = ObjectGuid::Create<HighGuid::Unit>(903003, 903003);
    sGroupMgr->QueueEndRoll(TEST_TIMEOUT_GROUP_ID + 999, corpseGuid);
    sGroupMgr->ProcessPendingEndRolls();
    SUCCEED();
}

TEST_F(LootRollTimeoutDeferralTest, InvalidatedLootRollCleanedUpWithoutPassBroadcast)
{
    Loot loot;
    ObjectGuid const corpseGuid = ObjectGuid::Create<HighGuid::Unit>(903004, 903004);
    PopulateLootItem(loot, corpseGuid);

    ObjectGuid const rollGuid = ObjectGuid::Create<HighGuid::Item>(906004);
    _group->AddRollForTest(rollGuid, &loot, 0,
                           { { _playerA->GetGUID(), NOT_EMITED_YET },
                             { _playerB->GetGUID(), NOT_EMITED_YET } });

    TimeoutPacketCapture::Reset(_playerA->GetSession());

    // Simulate corpse despawn / loot clear before ProcessPendingEndRolls runs.
    loot.clear();
    sGroupMgr->QueueEndRoll(_group->GetGUID().GetCounter(), corpseGuid);
    sGroupMgr->ProcessPendingEndRolls();

    EXPECT_TRUE(_group->GetRolls().empty());
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ROLL), 0u);
    EXPECT_EQ(CountCapturedOpcode(SMSG_LOOT_ALL_PASSED), 0u);
}

TEST_F(LootRollTimeoutDeferralTest, EndRollBySourceOnlySettlesMatchingLootSource)
{
    Loot lootA;
    Loot lootB;
    ObjectGuid const corpseAGuid = ObjectGuid::Create<HighGuid::Unit>(903005, 903005);
    ObjectGuid const corpseBGuid = ObjectGuid::Create<HighGuid::Unit>(903006, 903006);
    PopulateLootItem(lootA, corpseAGuid);
    PopulateLootItem(lootB, corpseBGuid);

    ObjectGuid const rollAGuid = ObjectGuid::Create<HighGuid::Item>(906005);
    ObjectGuid const rollBGuid = ObjectGuid::Create<HighGuid::Item>(906006);
    _group->AddRollForTest(rollAGuid, &lootA, 0,
                           { { _playerA->GetGUID(), NEED },
                             { _playerB->GetGUID(), NOT_EMITED_YET } });
    _group->AddRollForTest(rollBGuid, &lootB, 0,
                           { { _playerA->GetGUID(), NOT_EMITED_YET },
                             { _playerB->GetGUID(), NOT_EMITED_YET } });

    sGroupMgr->QueueEndRoll(_group->GetGUID().GetCounter(), corpseAGuid);
    sGroupMgr->ProcessPendingEndRolls();

    ASSERT_EQ(_group->GetRolls().size(), 1u);
    EXPECT_EQ(_group->GetRolls()[0]->itemGUID, rollBGuid);
}
