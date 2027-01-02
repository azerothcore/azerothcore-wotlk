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

#include "ConditionMgr.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "gmock/gmock.h"
#include "Group.h"
#include "GroupMgr.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/AllGameObjectScript.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_LOOT_ITEM_ID = 900100;
constexpr uint32 TEST_QUEST_ITEM_A_ID = 900101;
constexpr uint32 TEST_QUEST_ITEM_B_ID = 900102;

// ChrRaces.dbc TeamID values
constexpr uint32 TEST_TEAM_ID_HORDE = 1;
constexpr uint32 TEST_TEAM_ID_ALLIANCE = 7;

struct LootErrorEvent
{
    ObjectGuid LootGuid;
    uint8 LootType;
    uint8 Error;
};

struct MasterLootListEvent
{
    WorldSession* Session;
    std::vector<ObjectGuid> Candidates;
};

struct ScopedGroupRegistration
{
    explicit ScopedGroupRegistration(Group* group) : _group(group) { sGroupMgr->AddGroup(_group); }
    ~ScopedGroupRegistration() { sGroupMgr->RemoveGroup(_group); }

private:
    Group* _group;
};

class MasterLootPacketCapture : public ServerScript
{
public:
    MasterLootPacketCapture() : ServerScript("MasterLootPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        if (packet.GetOpcode() == SMSG_LOOT_MASTER_LIST)
        {
            WorldPacket copy(packet);
            uint8 count = 0;
            copy >> count;
            std::vector<ObjectGuid> candidates;
            candidates.reserve(count);
            for (uint8 i = 0; i < count; ++i)
            {
                ObjectGuid guid;
                copy >> guid;
                candidates.push_back(guid);
            }

            MasterLists.push_back({ session, std::move(candidates) });
            if (session == Session)
                LootOpcodes.push_back(SMSG_LOOT_MASTER_LIST);

            return;
        }

        if (session != Session)
            return;

        if (packet.GetOpcode() == SMSG_LOOT_RESPONSE)
        {
            WorldPacket copy(packet);
            ObjectGuid guid;
            uint8 lootType = 0;
            copy >> guid >> lootType;
            uint8 error = 0;
            if (lootType == LOOT_NONE && copy.rpos() < copy.size())
                copy >> error;

            Errors.push_back({ guid, lootType, error });
            LootOpcodes.push_back(SMSG_LOOT_RESPONSE);
        }
        else if (packet.GetOpcode() == SMSG_LOOT_REMOVED)
        {
            WorldPacket copy(packet);
            uint8 slot = 0;
            copy >> slot;
            RemovedSlots.push_back(slot);
        }
    }

    static std::vector<std::vector<ObjectGuid>> MasterListsFor(WorldSession const* session)
    {
        std::vector<std::vector<ObjectGuid>> result;
        for (MasterLootListEvent const& event : MasterLists)
            if (event.Session == session)
                result.push_back(event.Candidates);

        return result;
    }

    static void ClearCaptured()
    {
        Errors.clear();
        RemovedSlots.clear();
        MasterLists.clear();
        LootOpcodes.clear();
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MasterLootPacketCapture();
    }

    inline static MasterLootPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<LootErrorEvent> Errors;
    inline static std::vector<uint8> RemovedSlots;
    inline static std::vector<MasterLootListEvent> MasterLists;
    inline static std::vector<uint16> LootOpcodes;
};

class MasterLootTestGroup : public Group
{
public:
    MasterLootTestGroup(Player* master, std::vector<Player*> const& members)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(900200);
        m_leaderGuid = master->GetGUID();
        m_groupType = GROUPTYPE_NORMAL;
        m_lootMethod = MASTER_LOOT;
        m_masterLooterGuid = master->GetGUID();
        m_lootThreshold = ITEM_QUALITY_EPIC;

        for (Player* member : members)
        {
            m_memberSlots.push_back({ member->GetGUID(), member->GetName(), 0, 0, 0 });
            member->SetGroup(this, 0);
        }
    }

    void SetLootMethodForTest(LootMethod method) { m_lootMethod = method; }

    void AddActiveRoll(Loot* loot, LootItem const& li, uint8 slot, uint8 playersRolling = 0, uint8 passed = 0,
                       ObjectGuid greeder = ObjectGuid::Empty)
    {
        Roll* roll = new Roll(ObjectGuid::Create<HighGuid::Item>(900500 + slot), li, false);
        roll->setLoot(loot);
        roll->itemSlot = slot;
        roll->totalPlayersRolling = playersRolling;
        roll->totalPass = passed;
        if (greeder)
        {
            roll->playerVote[greeder] = GREED;
            roll->totalGreed = 1;
        }
        RollId.push_back(roll);
    }

    void ClearRollsForTest()
    {
        for (Roll* roll : RollId)
            delete roll;
        RollId.clear();
    }
};

constexpr uint32 TEST_CHEST_ID = 900600;

// GameObject::SetLootState calls the AI, and the tests don't load the AI registry.
class LootChestAIScript : public AllGameObjectScript
{
public:
    LootChestAIScript() : AllGameObjectScript("LootChestAIScript") { }

    GameObjectAI* GetGameObjectAI(GameObject* go) const override
    {
        return go->GetEntry() == TEST_CHEST_ID ? new NullGameObjectAI(go) : nullptr;
    }

    static void EnsureRegistered()
    {
        static auto* instance = new LootChestAIScript();
        (void)instance;
    }
};

class TestLootChest : public GameObject
{
public:
    explicit TestLootChest(Map* map)
    {
        LootChestAIScript::EnsureRegistered();
        _template.entry = TEST_CHEST_ID;
        _template.type = GAMEOBJECT_TYPE_CHEST;
        Object::_Create(9301, _template.entry, HighGuid::GameObject);
        SetEntry(_template.entry);
        m_goInfo = &_template;
        SetMap(map);
        Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        SetPhaseMask(1, false);
        SetGoType(GAMEOBJECT_TYPE_CHEST);
        m_lootState = GO_ACTIVATED;
        AIM_Initialize();
        Object::AddToWorld();
        map->GetObjectsStore().Insert<GameObject>(GetGUID(), this);
    }

    ~TestLootChest() override
    {
        GetMap()->GetObjectsStore().Remove<GameObject>(GetGUID());
        Object::RemoveFromWorld();
    }

    void SetGroupLootRulesForTest(bool enabled) { _template.chest.groupLootRules = enabled ? 1 : 0; }
    void SetLootStateForTest(LootState state) { m_lootState = state; }

private:
    GameObjectTemplate _template{};
};

ItemTemplate MakeTestItemTemplate(uint32 entry, ItemFlags2 flags2 = ItemFlags2(0),
                                  ItemFlagsCustom flagsCu = ItemFlagsCustom(0))
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_TRADE_GOODS;
    tmpl.SubClass = 0;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_EPIC;
    tmpl.Stackable = 20;
    tmpl.Flags2 = flags2;
    tmpl.FlagsCu = flagsCu;
    return tmpl;
}

ChrRacesEntry* MakeRaceEntry(uint32 raceId, uint32 teamId)
{
    auto* entry = new ChrRacesEntry();
    entry->RaceID = raceId;
    entry->TeamID = teamId;
    return entry;
}

class MasterLootGiveTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        MasterLootPacketCapture::EnsureRegistered();

        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_GROUP_XP_DISTANCE)).WillByDefault(Return(74.0f));

        // Without these, Player::TeamIdForRace puts every race in the Alliance.
        sChrRacesStore.SetEntry(RACE_HUMAN, MakeRaceEntry(RACE_HUMAN, TEST_TEAM_ID_ALLIANCE));
        sChrRacesStore.SetEntry(RACE_ORC, MakeRaceEntry(RACE_ORC, TEST_TEAM_ID_HORDE));

        _itemTemplate = MakeTestItemTemplate(TEST_LOOT_ITEM_ID);
        _questItemATemplate = MakeTestItemTemplate(TEST_QUEST_ITEM_A_ID, ITEM_FLAG2_FACTION_HORDE);
        _questItemBTemplate = MakeTestItemTemplate(TEST_QUEST_ITEM_B_ID, ITEM_FLAG2_FACTION_ALLIANCE,
                                                   ITEM_FLAGS_CU_FOLLOW_LOOT_RULES);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_QUEST_ITEM_B_ID)
            templates->resize(TEST_QUEST_ITEM_B_ID + 1);

        (*templates)[TEST_LOOT_ITEM_ID] = &_itemTemplate;
        (*templates)[TEST_QUEST_ITEM_A_ID] = &_questItemATemplate;
        (*templates)[TEST_QUEST_ITEM_B_ID] = &_questItemBTemplate;

        Master = CreateTestPlayer(9101, "MasterLooter");
        Master->SetName("MasterLooter");
        Master->SetRaceForTest(RACE_HUMAN);
        Master->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Master);

        Member = CreateTestPlayer(9102, "LootMember");
        Member->SetName("LootMember");
        Member->SetRaceForTest(RACE_HUMAN);
        Member->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Member);

        FarMember = CreateTestPlayer(9103, "FarMember");
        FarMember->SetName("FarMember");
        FarMember->SetRaceForTest(RACE_HUMAN);
        FarMember->Relocate(150.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(FarMember);

        GroupObj = std::make_unique<MasterLootTestGroup>(Master, std::vector<Player*>{ Master, Member, FarMember });

        Corpse = CreateTestCreature(9201, 15209, TEST_FACTION_HOSTILE_TO_ALL);
        Corpse->SetAlive(false);
        Corpse->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Corpse->GetGUID(), Corpse);

        Master->SetLootGUID(Corpse->GetGUID());
        Corpse->loot.AddLooter(Master->GetGUID());

        MasterLootPacketCapture::Session = Master->GetSession();
        MasterLootPacketCapture::ClearCaptured();
        MasterLootPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        MasterLootPacketCapture::Capturing = false;
        MasterLootPacketCapture::Session = nullptr;
        MasterLootPacketCapture::ClearCaptured();

        if (GroupObj)
            GroupObj->ClearRollsForTest();

        Corpse->loot.clear();
        GetTestMap()->GetObjectsStore().Remove<Creature>(Corpse->GetGUID());

        for (TestPlayer* player : { Master, Member, FarMember })
        {
            player->SetGroup(nullptr);
            ObjectAccessor::RemoveObject<Player>(player);
        }

        GroupObj.reset();

        sChrRacesStore.SetEntry(RACE_HUMAN, nullptr);
        sChrRacesStore.SetEntry(RACE_ORC, nullptr);

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_LOOT_ITEM_ID] = nullptr;
        (*templates)[TEST_QUEST_ITEM_A_ID] = nullptr;
        (*templates)[TEST_QUEST_ITEM_B_ID] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    LootItem& AddNormalLootItem(uint32 itemId, bool blocked, bool looted = false, bool freeForAll = false)
    {
        LootItem li{};
        li.itemid = itemId;
        li.count = 1;
        li.is_looted = looted;
        li.is_blocked = blocked;
        li.freeforall = freeForAll;
        li.is_underthreshold = !blocked;
        li.is_counted = true;
        li.needs_quest = false;
        li.follow_loot_rules = false;
        Corpse->loot.items.push_back(li);
        if (!looted)
            ++Corpse->loot.unlootedCount;

        return Corpse->loot.items.back();
    }

    LootItem& AddQuestLootItem(uint32 itemId, bool followLootRules)
    {
        LootItem li{};
        li.itemid = itemId;
        li.count = 1;
        li.needs_quest = false;
        li.follow_loot_rules = followLootRules;
        Corpse->loot.quest_items.push_back(li);
        return Corpse->loot.quest_items.back();
    }

    // Item list of the loot window sent to viewer (the SMSG_LOOT_RESPONSE part after GUID and loot type),
    // as (item id, slot type) pairs.
    std::vector<std::pair<uint32, uint8>> LootWindowItems(Player* viewer, PermissionTypes permission,
                                                          Loot* loot = nullptr)
    {
        ByteBuffer data;
        data << LootView(loot ? *loot : Corpse->loot, viewer, permission);

        uint32 gold = 0;
        uint8 itemCount = 0;
        data >> gold >> itemCount;

        std::vector<std::pair<uint32, uint8>> shown;
        for (uint8 i = 0; i < itemCount; ++i)
        {
            uint8 slot = 0;
            uint32 itemId = 0;
            uint32 count = 0;
            uint32 displayId = 0;
            uint32 randomSuffix = 0;
            uint32 randomPropertyId = 0;
            uint8 slotType = 0;
            data >> slot >> itemId >> count >> displayId >> randomSuffix >> randomPropertyId >> slotType;
            shown.emplace_back(itemId, slotType);
        }

        return shown;
    }

    bool IsQuestLootListedFor(Player const* player) const
    {
        return Corpse->loot.GetPlayerQuestItems().count(player->GetGUID()) != 0;
    }

    void SendMasterGive(uint8 slot, ObjectGuid targetGuid)
    {
        WorldPacket pkt(CMSG_LOOT_MASTER_GIVE, 8 + 1 + 8);
        pkt << Corpse->GetGUID();
        pkt << slot;
        pkt << targetGuid;
        Master->GetSession()->HandleLootMasterGiveOpcode(pkt);
    }

    TestPlayer* Master = nullptr;
    TestPlayer* Member = nullptr;
    TestPlayer* FarMember = nullptr;
    TestCreature* Corpse = nullptr;
    std::unique_ptr<MasterLootTestGroup> GroupObj;

private:
    ItemTemplate _itemTemplate{};
    ItemTemplate _questItemATemplate{};
    ItemTemplate _questItemBTemplate{};
    std::size_t _oldTemplateSize = 0;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesAlreadyLootedSlot)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, true);
    Corpse->loot.unlootedCount = 1;

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    EXPECT_TRUE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].LootType, LOOT_NONE);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesSecondGiveOnSameSlot)
{
    AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);

    SendMasterGive(0, Member->GetGUID());
    ASSERT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 1u);
    ASSERT_EQ(Corpse->loot.unlootedCount, 0u);
    ASSERT_TRUE(MasterLootPacketCapture::Errors.empty());
    ASSERT_EQ(MasterLootPacketCapture::RemovedSlots, (std::vector<uint8>{ 0 }));

    SendMasterGive(0, Member->GetGUID());
    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 1u);
    EXPECT_EQ(Corpse->loot.unlootedCount, 0u);
    EXPECT_EQ(MasterLootPacketCapture::RemovedSlots, (std::vector<uint8>{ 0 }));
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesFreeForAllSlot)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, false, false, true);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesUnderThresholdUnblockedSlot)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, false, false, false);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesSlotWithRollWinner)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);
    item.rollWinnerGUID = Member->GetGUID();

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesSlotWithActiveRoll)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);
    GroupObj->AddActiveRoll(&Corpse->loot, item, 0);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ResolvesQuestItemByMasterLooterSlot)
{
    // Build PlayerQuestItems while the group is not yet MASTER_LOOT so Master only gets quest_items[1]
    // (Alliance item), mapping client slot 0 (items.size() + 0) to quest_items[1] instead of quest_items[0].
    LootItem qA{};
    qA.itemid = TEST_QUEST_ITEM_A_ID;
    qA.count = 1;
    qA.needs_quest = false;
    qA.follow_loot_rules = false;

    LootItem qB{};
    qB.itemid = TEST_QUEST_ITEM_B_ID;
    qB.count = 1;
    qB.needs_quest = false;
    qB.follow_loot_rules = true;

    Corpse->loot.quest_items.push_back(qA);
    Corpse->loot.quest_items.push_back(qB);

    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    Corpse->loot.FillNotNormalLootFor(Master);
    GroupObj->SetLootMethodForTest(MASTER_LOOT);

    // Master's slot 0 corresponds to quest_items[1] (TEST_QUEST_ITEM_B_ID).
    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_B_ID), 1u);
    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_A_ID), 0u);
    EXPECT_TRUE(Corpse->loot.quest_items[1].is_looted);
    EXPECT_FALSE(Corpse->loot.quest_items[0].is_looted);
    EXPECT_EQ(MasterLootPacketCapture::RemovedSlots, (std::vector<uint8>{ 0 }));

    // Repeating the same quest slot must be refused.
    SendMasterGive(0, Member->GetGUID());
    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_B_ID), 1u);
    EXPECT_EQ(MasterLootPacketCapture::RemovedSlots, (std::vector<uint8>{ 0 }));
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, GivesFollowLootRulesQuestItemWhenMasterLooterIsNotAllowed)
{
    // Master is Horde, Member is Alliance, and the quest item is Alliance-only with follow_loot_rules.
    Master->SetRaceForTest(RACE_ORC);

    LootItem qB{};
    qB.itemid = TEST_QUEST_ITEM_B_ID;
    qB.count = 1;
    qB.needs_quest = false;
    qB.follow_loot_rules = true;
    Corpse->loot.quest_items.push_back(qB);

    // Master is not allowed, but FillQuestLoot still lists the item for Master because Member, a master-loot
    // candidate, is.
    Corpse->loot.FillNotNormalLootFor(Master, Corpse);
    Corpse->loot.FillNotNormalLootFor(Member, Corpse);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_B_ID), 1u);
    EXPECT_TRUE(Corpse->loot.quest_items[0].is_looted);
    EXPECT_TRUE(MasterLootPacketCapture::Errors.empty());
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, HidesQuestItemNoCandidateCanLoot)
{
    // Everyone is Alliance and the quest item is Horde-only.
    AddQuestLootItem(TEST_QUEST_ITEM_A_ID, false);

    Corpse->loot.FillNotNormalLootFor(Master, Corpse);
    Corpse->loot.FillNotNormalLootFor(Member, Corpse);

    EXPECT_FALSE(IsQuestLootListedFor(Master));
    EXPECT_FALSE(IsQuestLootListedFor(Member));
    EXPECT_TRUE(LootWindowItems(Master, MASTER_PERMISSION).empty());
    EXPECT_FALSE(Corpse->loot.hasItemFor(Master));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, HidesQuestItemOnlyOutOfRangeMemberCanLoot)
{
    // Only FarMember can loot the Horde-only item, and FarMember is out of loot range in the open world.
    FarMember->SetRaceForTest(RACE_ORC);
    AddQuestLootItem(TEST_QUEST_ITEM_A_ID, false);

    Corpse->loot.FillNotNormalLootFor(Master, Corpse);

    EXPECT_FALSE(IsQuestLootListedFor(Master));
    EXPECT_TRUE(LootWindowItems(Master, MASTER_PERMISSION).empty());
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, HidesQuestItemFromMasterLooterInPersonalLoot)
{
    // Member could loot the Horde-only item, but personal loot passes no looted object to check candidates against.
    Member->SetRaceForTest(RACE_ORC);
    AddQuestLootItem(TEST_QUEST_ITEM_A_ID, false);

    Corpse->loot.FillNotNormalLootFor(Master);

    EXPECT_FALSE(IsQuestLootListedFor(Master));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, HidesFreeForAllQuestItemMasterLooterCannotLoot)
{
    // Only Member can loot the Horde-only item, and a free-for-all item cannot be given by the master looter.
    Member->SetRaceForTest(RACE_ORC);
    AddQuestLootItem(TEST_QUEST_ITEM_A_ID, false).freeforall = true;

    Corpse->loot.FillNotNormalLootFor(Master, Corpse);
    Corpse->loot.FillNotNormalLootFor(Member, Corpse);

    EXPECT_FALSE(IsQuestLootListedFor(Master));
    EXPECT_TRUE(IsQuestLootListedFor(Member));
    EXPECT_TRUE(LootWindowItems(Master, MASTER_PERMISSION).empty());
    EXPECT_FALSE(Corpse->loot.hasItemFor(Master));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ShowsQuestItemOnlyCandidateCanLootAndGivesIt)
{
    // Only Member can loot the Horde-only item; Master's list is built before Member's.
    Member->SetRaceForTest(RACE_ORC);
    AddQuestLootItem(TEST_QUEST_ITEM_A_ID, false);

    Corpse->loot.FillNotNormalLootFor(Master, Corpse);
    Corpse->loot.FillNotNormalLootFor(Member, Corpse);

    EXPECT_TRUE(IsQuestLootListedFor(Master));
    EXPECT_EQ(LootWindowItems(Master, MASTER_PERMISSION),
              (std::vector<std::pair<uint32, uint8>>{ { TEST_QUEST_ITEM_A_ID, LOOT_SLOT_TYPE_MASTER } }));
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    EXPECT_TRUE(Corpse->loot.quest_items[0].GetAllowedLooters() == AllowedLooterSet{ Member->GetGUID() });

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_A_ID), 1u);
    EXPECT_TRUE(Corpse->loot.quest_items[0].is_looted);
    EXPECT_TRUE(MasterLootPacketCapture::Errors.empty());
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ShowsFollowLootRulesQuestItemBuiltAfterCandidateAndGivesIt)
{
    // Only Member can loot the Alliance-only item; Master's list is built after Member's.
    Master->SetRaceForTest(RACE_ORC);
    AddQuestLootItem(TEST_QUEST_ITEM_B_ID, true);

    Corpse->loot.FillNotNormalLootFor(Member, Corpse);
    Corpse->loot.FillNotNormalLootFor(Master, Corpse);

    EXPECT_TRUE(IsQuestLootListedFor(Master));

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_B_ID), 1u);
    EXPECT_TRUE(Corpse->loot.quest_items[0].is_looted);
    EXPECT_TRUE(MasterLootPacketCapture::Errors.empty());
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, KeepsQuestItemMasterLooterCanLoot)
{
    // Only Master can loot the Alliance-only item.
    Member->SetRaceForTest(RACE_ORC);
    FarMember->SetRaceForTest(RACE_ORC);
    AddQuestLootItem(TEST_QUEST_ITEM_B_ID, false);

    Corpse->loot.FillNotNormalLootFor(Master, Corpse);

    EXPECT_TRUE(IsQuestLootListedFor(Master));
    EXPECT_EQ(LootWindowItems(Master, MASTER_PERMISSION),
              (std::vector<std::pair<uint32, uint8>>{ { TEST_QUEST_ITEM_B_ID, LOOT_SLOT_TYPE_MASTER } }));
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    EXPECT_TRUE(Corpse->loot.quest_items[0].GetAllowedLooters() == AllowedLooterSet{ Master->GetGUID() });
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, GivingItemNobodyCouldLootAtGenerationKeepsTheLastItem)
{
    // Member, the only player who can loot the Alliance-only item, is away while the loot is generated.
    Master->SetRaceForTest(RACE_ORC);
    FarMember->SetRaceForTest(RACE_ORC);
    Member->SetGroup(nullptr);

    Corpse->loot.lootOwnerGUID = Master->GetGUID();
    Corpse->loot.sourceWorldObjectGUID = Corpse->GetGUID();
    Corpse->loot.AddItem(LootStoreItem(TEST_QUEST_ITEM_B_ID, 0, 100.0f, false, 1, 0, 1, 1));
    Corpse->loot.AddItem(LootStoreItem(TEST_LOOT_ITEM_ID, 0, 100.0f, false, 1, 0, 1, 1));
    ASSERT_EQ(Corpse->loot.items.size(), 2u);
    for (LootItem& item : Corpse->loot.items)
        item.is_blocked = true;

    EXPECT_FALSE(Corpse->loot.items[0].is_counted);
    EXPECT_TRUE(Corpse->loot.items[1].is_counted);
    ASSERT_EQ(Corpse->loot.unlootedCount, 1u);

    Member->SetGroup(GroupObj.get(), 0);
    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_B_ID), 1u);
    EXPECT_TRUE(Corpse->loot.items[0].is_looted);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    EXPECT_FALSE(Corpse->loot.isLooted());

    SendMasterGive(1, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 1u);
    EXPECT_EQ(Corpse->loot.unlootedCount, 0u);
    EXPECT_TRUE(Corpse->loot.isLooted());
    EXPECT_TRUE(MasterLootPacketCapture::Errors.empty());
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, OnlyLootersTakeItemsAndMoney)
{
    GroupObj->SetLootMethodForTest(FREE_FOR_ALL);
    Member->SetLootGUID(Corpse->GetGUID());
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, false);
    Corpse->loot.gold = 100;

    auto takeAll = [this]()
    {
        WorldPacket itemPacket(CMSG_AUTOSTORE_LOOT_ITEM, 1);
        itemPacket << uint8(0);
        Member->GetSession()->HandleAutostoreLootItemOpcode(itemPacket);
        WorldPacket moneyPacket(CMSG_LOOT_MONEY, 0);
        Member->GetSession()->HandleLootMoneyOpcode(moneyPacket);
    };

    WorldPacket itemPacket(CMSG_AUTOSTORE_LOOT_ITEM, 1);
    itemPacket << uint8(0);
    Member->GetSession()->HandleAutostoreLootItemOpcode(itemPacket);
    EXPECT_FALSE(item.is_looted);
    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_TRUE(Member->GetLootGUID().IsEmpty());

    Member->SetLootGUID(Corpse->GetGUID());
    WorldPacket moneyPacket(CMSG_LOOT_MONEY, 0);
    Member->GetSession()->HandleLootMoneyOpcode(moneyPacket);
    EXPECT_EQ(Corpse->loot.gold, 100u);
    EXPECT_EQ(Member->GetMoney(), 0u);
    EXPECT_TRUE(Member->GetLootGUID().IsEmpty());

    Member->SetLootGUID(Corpse->GetGUID());
    Corpse->loot.AddLooter(Member->GetGUID());
    takeAll();
    EXPECT_TRUE(item.is_looted);
    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 1u);
    EXPECT_EQ(Corpse->loot.gold, 0u);
    EXPECT_GT(Member->GetMoney(), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesMasterLooterNotLooting)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true);

    Corpse->loot.RemoveLooter(Master->GetGUID());
    SendMasterGive(0, Member->GetGUID());
    EXPECT_FALSE(item.is_looted);
    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ClearingTheLootForgetsItsLooters)
{
    ASSERT_TRUE(Corpse->loot.HasLooter(Master->GetGUID()));
    Corpse->loot.clear();
    EXPECT_FALSE(Corpse->loot.HasLooter(Master->GetGUID()));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, LootingItemNobodyCouldLootAtGenerationKeepsTheLastItem)
{
    // Member, the only player who can loot the Alliance-only item, is away while the loot is generated.
    GroupObj->SetLootMethodForTest(FREE_FOR_ALL);
    Master->SetRaceForTest(RACE_ORC);
    FarMember->SetRaceForTest(RACE_ORC);
    Member->SetGroup(nullptr);

    Corpse->loot.lootOwnerGUID = Master->GetGUID();
    Corpse->loot.sourceWorldObjectGUID = Corpse->GetGUID();
    Corpse->loot.AddItem(LootStoreItem(TEST_QUEST_ITEM_B_ID, 0, 100.0f, false, 1, 0, 1, 1));
    Corpse->loot.AddItem(LootStoreItem(TEST_LOOT_ITEM_ID, 0, 100.0f, false, 1, 0, 1, 1));
    ASSERT_EQ(Corpse->loot.items.size(), 2u);
    ASSERT_EQ(Corpse->loot.unlootedCount, 1u);

    Member->SetGroup(GroupObj.get(), 0);
    Member->SetLootGUID(Corpse->GetGUID());

    InventoryResult msg = EQUIP_ERR_OK;
    ASSERT_NE(Member->StoreLootItem(0, &Corpse->loot, msg), nullptr);
    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_B_ID), 1u);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    EXPECT_FALSE(Corpse->loot.isLooted());

    ASSERT_NE(Member->StoreLootItem(1, &Corpse->loot, msg), nullptr);
    EXPECT_EQ(Corpse->loot.unlootedCount, 0u);
    EXPECT_TRUE(Corpse->loot.isLooted());
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, LowersUnlootedCountOnlyForCountedItems)
{
    LootItem item{};
    Corpse->loot.unlootedCount = 2;

    Corpse->loot.LowerUnlootedCount(item);
    EXPECT_EQ(Corpse->loot.unlootedCount, 2u);

    item.is_counted = true;
    Corpse->loot.LowerUnlootedCount(item);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);

    // Free for all items are counted once per player, without setting is_counted.
    item.is_counted = false;
    item.freeforall = true;
    Corpse->loot.LowerUnlootedCount(item);
    EXPECT_EQ(Corpse->loot.unlootedCount, 0u);

    Corpse->loot.LowerUnlootedCount(item);
    EXPECT_EQ(Corpse->loot.unlootedCount, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, CountsLeftoverItemOnceACandidateIsBack)
{
    // Only Member can loot the Alliance-only item. FarMember can too, but is out of range.
    GroupObj->SetLootMethodForTest(FREE_FOR_ALL);
    Master->SetRaceForTest(RACE_ORC);
    LootItem& item = AddNormalLootItem(TEST_QUEST_ITEM_B_ID, false);
    item.is_counted = false;
    Corpse->loot.unlootedCount = 0;

    Member->SetGroup(nullptr);
    Corpse->loot.CountItemsForGroup(GroupObj.get(), Corpse);
    EXPECT_TRUE(Corpse->loot.isLooted());

    Member->SetGroup(GroupObj.get(), 0);
    Corpse->loot.CountItemsForGroup(GroupObj.get(), Corpse);
    EXPECT_TRUE(item.is_counted);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);

    Corpse->loot.CountItemsForGroup(GroupObj.get(), Corpse);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ReleasingCorpseKeepsLeftoverItem)
{
    // Only Member can loot the Alliance-only item, which nobody could loot at generation.
    GroupObj->SetLootMethodForTest(FREE_FOR_ALL);
    Master->SetRaceForTest(RACE_ORC);
    AddNormalLootItem(TEST_QUEST_ITEM_B_ID, false).is_counted = false;
    Corpse->loot.unlootedCount = 0;
    Corpse->loot.loot_type = LOOT_CORPSE;

    sGroupMgr->AddGroup(GroupObj.get());
    Corpse->SetLootRecipient(Master);
    Master->GetSession()->DoLootRelease(Corpse->GetGUID());
    sGroupMgr->RemoveGroup(GroupObj.get());

    EXPECT_EQ(Corpse->loot.items.size(), 1u);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ReleasingChestKeepsLeftoverItem)
{
    TestLootChest chest(GetTestMap());
    GroupObj->SetLootMethodForTest(FREE_FOR_ALL);
    Master->SetRaceForTest(RACE_ORC);
    AddNormalLootItem(TEST_QUEST_ITEM_B_ID, false).is_counted = false;
    chest.loot.items = Corpse->loot.items;

    Master->SetPhaseMask(1, false);
    Master->SetLootGUID(chest.GetGUID());
    Master->GetSession()->DoLootRelease(chest.GetGUID());

    EXPECT_EQ(chest.loot.items.size(), 1u);
    EXPECT_EQ(chest.loot.unlootedCount, 1u);
    EXPECT_NE(chest.getLootState(), GO_JUST_DEACTIVATED);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, EndingLastRollOnChestKeepsLeftoverItem)
{
    TestLootChest chest(GetTestMap());
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    Master->SetRaceForTest(RACE_ORC);
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false, true);
    AddNormalLootItem(TEST_QUEST_ITEM_B_ID, false).is_counted = false;
    chest.loot.items = Corpse->loot.items;
    chest.loot.sourceGameObject = &chest;

    GroupObj->AddActiveRoll(&chest.loot, chest.loot.items[0], 0);
    GroupObj->EndRoll(&chest.loot);

    EXPECT_TRUE(GroupObj->GetRolls().empty());
    EXPECT_EQ(chest.loot.unlootedCount, 1u);
    EXPECT_NE(chest.getLootState(), GO_JUST_DEACTIVATED);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, WinningTheLastItemFinishesTheCorpse)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    LootItem const item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true);
    Corpse->loot.loot_type = LOOT_CORPSE;
    Corpse->loot.sourceWorldObjectGUID = Corpse->GetGUID();
    Corpse->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);

    GroupObj->AddActiveRoll(&Corpse->loot, item, 0, 1, 0, Member->GetGUID());
    GroupObj->EndRoll(&Corpse->loot);
    ASSERT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 1u);
    ASSERT_TRUE(Corpse->loot.FinishedByRoll);

    // Master still has the loot window open.
    Corpse->FinishLootAfterRoll();
    EXPECT_TRUE(Corpse->HasDynamicFlag(UNIT_DYNFLAG_LOOTABLE));
    EXPECT_TRUE(Corpse->loot.FinishedByRoll);

    Master->SetLootGUID(ObjectGuid::Empty);
    Corpse->FinishLootAfterRoll();
    EXPECT_FALSE(Corpse->HasDynamicFlag(UNIT_DYNFLAG_LOOTABLE));
    EXPECT_FALSE(Corpse->loot.FinishedByRoll);
    EXPECT_TRUE(Corpse->loot.items.empty());
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, EndingRollWithLootLeftKeepsTheCorpse)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    LootItem const item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true);
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false);
    Corpse->loot.loot_type = LOOT_CORPSE;

    GroupObj->AddActiveRoll(&Corpse->loot, item, 0, 1, 0, Member->GetGUID());
    GroupObj->EndRoll(&Corpse->loot);

    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    EXPECT_FALSE(Corpse->loot.FinishedByRoll);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, FinishingCorpseAfterRollKeepsLeftoverItem)
{
    // Only Member can loot the Alliance-only item, which nobody could loot at generation.
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    Master->SetRaceForTest(RACE_ORC);
    AddNormalLootItem(TEST_QUEST_ITEM_B_ID, false).is_counted = false;
    Corpse->loot.unlootedCount = 0;
    Corpse->loot.sourceWorldObjectGUID = Corpse->GetGUID();
    Corpse->loot.FinishedByRoll = true;
    Master->SetLootGUID(ObjectGuid::Empty);

    sGroupMgr->AddGroup(GroupObj.get());
    Corpse->SetLootRecipient(Master);
    Corpse->FinishLootAfterRoll();
    sGroupMgr->RemoveGroup(GroupObj.get());

    EXPECT_EQ(Corpse->loot.items.size(), 1u);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    EXPECT_FALSE(Corpse->loot.FinishedByRoll);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, PassingOnUnlistedQuestItemUncountsIt)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    AddQuestLootItem(TEST_QUEST_ITEM_B_ID, true);
    LootItem& item = Corpse->loot.quest_items[0];
    item.is_blocked = true;
    item.is_counted = true;
    Corpse->loot.unlootedCount = 1;
    Corpse->loot.loot_type = LOOT_CORPSE;

    GroupObj->AddActiveRoll(&Corpse->loot, item, 0, 1, 1);
    GroupObj->EndRoll(&Corpse->loot);

    EXPECT_FALSE(item.is_counted);
    EXPECT_EQ(Corpse->loot.unlootedCount, 0u);
    EXPECT_TRUE(Corpse->loot.FinishedByRoll);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, MasterLooterKeepsOnlyUnlistedItemsTheyCanTake)
{
    // The leader switched to Master Loot during the roll.
    Condition condition;
    condition.ConditionType = CONDITION_ALIVE;
    Corpse->loot.loot_type = LOOT_CORPSE;
    Corpse->loot.sourceWorldObjectGUID = Corpse->GetGUID();

    auto const isCountedAfterRoll = [&](uint32 itemId, bool isQuestItem)
    {
        Corpse->loot.items.clear();
        Corpse->loot.quest_items.clear();
        Corpse->loot.unlootedCount = 0;
        Corpse->loot.FinishedByRoll = false;
        if (isQuestItem)
            AddQuestLootItem(itemId, true);
        else
            AddNormalLootItem(itemId, true).conditions.push_back(&condition);

        LootItem& item = isQuestItem ? Corpse->loot.quest_items[0] : Corpse->loot.items[0];
        item.is_blocked = true;
        item.is_counted = true;
        Corpse->loot.unlootedCount = 1;
        GroupObj->AddActiveRoll(&Corpse->loot, item, 0, 1, 1);
        GroupObj->EndRoll(&Corpse->loot);
        EXPECT_NE(item.is_counted, Corpse->loot.FinishedByRoll);
        return item.is_counted;
    };

    EXPECT_TRUE(isCountedAfterRoll(TEST_LOOT_ITEM_ID, false));
    // Quest items are shown only to players who have them listed.
    EXPECT_FALSE(isCountedAfterRoll(TEST_QUEST_ITEM_B_ID, true));
    // Item of the other faction.
    EXPECT_FALSE(isCountedAfterRoll(TEST_QUEST_ITEM_A_ID, false));

    Master->SetLootGUID(ObjectGuid::Empty);
    EXPECT_FALSE(isCountedAfterRoll(TEST_LOOT_ITEM_ID, false));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, PassingOnListedQuestItemKeepsItCounted)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    AddQuestLootItem(TEST_QUEST_ITEM_B_ID, true);
    LootItem& item = Corpse->loot.quest_items[0];
    Corpse->loot.unlootedCount = 0;
    Corpse->loot.loot_type = LOOT_CORPSE;
    Corpse->loot.FillNotNormalLootFor(Member, Corpse);
    ASSERT_EQ(Corpse->loot.unlootedCount, 1u);
    item.is_blocked = true;

    GroupObj->AddActiveRoll(&Corpse->loot, item, 0, 1, 1);
    GroupObj->EndRoll(&Corpse->loot);

    EXPECT_TRUE(item.is_counted);
    EXPECT_FALSE(Corpse->loot.FinishedByRoll);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, GroupLootLeavesItemEveryoneAutoPassedUnblocked)
{
    // Both members in range are Alliance, so the Horde-only item starts no roll.
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    AddNormalLootItem(TEST_QUEST_ITEM_A_ID, false);
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false);

    GroupObj->GroupLoot(&Corpse->loot, Corpse);

    ASSERT_EQ(GroupObj->GetRolls().size(), 1u);
    EXPECT_FALSE(Corpse->loot.items[0].is_blocked);
    EXPECT_TRUE(Corpse->loot.items[1].is_blocked);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, CountsLeftoverItemStillBeingRolledFor)
{
    // Nobody in range can loot the Horde-only item, so only the open roll can keep it.
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    LootItem& item = AddNormalLootItem(TEST_QUEST_ITEM_A_ID, true);
    item.is_counted = false;
    Corpse->loot.unlootedCount = 0;

    GroupObj->AddActiveRoll(&Corpse->loot, item, 0, 2, 2);
    Corpse->loot.CountItemsForGroup(GroupObj.get(), Corpse);
    EXPECT_TRUE(Corpse->loot.isLooted());

    GroupObj->ClearRollsForTest();
    GroupObj->AddActiveRoll(&Corpse->loot, item, 0, 2, 1);
    Corpse->loot.CountItemsForGroup(GroupObj.get(), Corpse);
    EXPECT_TRUE(item.is_counted);
    EXPECT_FALSE(Corpse->loot.isLooted());
    GroupObj->ClearRollsForTest();
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, CountsLeftoverItemAnotherGroupIsRollingFor)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true);
    item.is_counted = false;
    Corpse->loot.unlootedCount = 0;
    MasterLootTestGroup rollingGroup(FarMember, {});
    rollingGroup.AddActiveRoll(&Corpse->loot, item, 0, 2, 1);

    Corpse->loot.CountItemsForGroup(GroupObj.get(), Corpse);
    EXPECT_TRUE(item.is_counted);
    EXPECT_FALSE(Corpse->loot.isLooted());
    rollingGroup.ClearRollsForTest();
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, CountsLeftoverItemWithoutGroupOnlyWhileRolledFor)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true);
    item.is_counted = false;
    Corpse->loot.unlootedCount = 0;

    Corpse->loot.CountItemsForGroup(nullptr, Corpse);
    EXPECT_FALSE(item.is_counted);
    EXPECT_TRUE(Corpse->loot.isLooted());

    GroupObj->AddActiveRoll(&Corpse->loot, item, 0, 2, 1);
    Corpse->loot.CountItemsForGroup(nullptr, Corpse);
    EXPECT_TRUE(item.is_counted);
    EXPECT_FALSE(Corpse->loot.isLooted());
    GroupObj->ClearRollsForTest();
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, CountsLeftoverQuestItemOnlyWhileRolledFor)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false).is_looted = true;
    LootItem questItem = Corpse->loot.items[0];
    questItem.is_looted = false;
    questItem.is_counted = false;
    questItem.is_blocked = true;
    questItem.needs_quest = true;
    Corpse->loot.quest_items.push_back(questItem);
    Corpse->loot.unlootedCount = 0;

    Corpse->loot.CountItemsForGroup(GroupObj.get(), Corpse);
    EXPECT_EQ(Corpse->loot.unlootedCount, 0u);

    // Quest items take the slots after the regular ones.
    GroupObj->AddActiveRoll(&Corpse->loot, questItem, 1, 1);
    Corpse->loot.CountItemsForGroup(GroupObj.get(), Corpse);
    EXPECT_TRUE(Corpse->loot.quest_items[0].is_counted);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    GroupObj->ClearRollsForTest();
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, CountsLeftoverBlockedItemOnlyUnderMasterLoot)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true);
    item.is_counted = false;
    Corpse->loot.unlootedCount = 0;

    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    Corpse->loot.CountItemsForGroup(GroupObj.get(), Corpse);
    EXPECT_EQ(Corpse->loot.unlootedCount, 0u);

    GroupObj->SetLootMethodForTest(MASTER_LOOT);
    Corpse->loot.CountItemsForGroup(GroupObj.get(), Corpse);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesSlotWithRollMissingFromGroupRolls)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true);
    MasterLootTestGroup rollingGroup(FarMember, {});
    rollingGroup.AddActiveRoll(&Corpse->loot, item, 0, 1);

    SendMasterGive(0, Member->GetGUID());
    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);

    rollingGroup.ClearRollsForTest();
    SendMasterGive(0, Member->GetGUID());
    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 1u);
    EXPECT_TRUE(item.is_looted);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesOutOfRangeMemberInOpenWorld)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);

    SendMasterGive(0, FarMember->GetGUID());

    EXPECT_EQ(FarMember->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesDungeonMemberNotInAllowedLooters)
{
    GetTestMap()->SetIsDungeon(true);
    Corpse->AddAllowedLooter(Master->GetGUID());
    Corpse->AddAllowedLooter(Member->GetGUID());
    FarMember->Relocate(5.0f, 0.0f, 0.0f, 0.0f);

    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);

    SendMasterGive(0, FarMember->GetGUID());

    EXPECT_EQ(FarMember->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, AllowsDungeonMemberInAllowedLooters)
{
    GetTestMap()->SetIsDungeon(true);
    Corpse->AddAllowedLooter(Master->GetGUID());
    Corpse->AddAllowedLooter(Member->GetGUID());

    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 1u);
    EXPECT_TRUE(item.is_looted);
    EXPECT_TRUE(MasterLootPacketCapture::Errors.empty());
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, MasterLooterSeesConditionalItemsOnce)
{
    Condition condition;
    condition.ConditionType = CONDITION_ALIVE;
    AddNormalLootItem(TEST_LOOT_ITEM_ID, true).conditions.push_back(&condition);
    Corpse->loot.FillNotNormalLootFor(Master, Corpse);
    Corpse->loot.FillNotNormalLootFor(Member, Corpse);

    EXPECT_EQ(LootWindowItems(Master, MASTER_PERMISSION),
              (std::vector<std::pair<uint32, uint8>>{ { TEST_LOOT_ITEM_ID, LOOT_SLOT_TYPE_MASTER } }));
    EXPECT_EQ(LootWindowItems(Member, RESTRICTED_PERMISSION),
              (std::vector<std::pair<uint32, uint8>>{ { TEST_LOOT_ITEM_ID, LOOT_SLOT_TYPE_LOCKED } }));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, MasterLooterCanTakeConditionalItemBelowThreshold)
{
    Condition condition;
    condition.ConditionType = CONDITION_ALIVE;
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false).conditions.push_back(&condition);
    Corpse->loot.FillNotNormalLootFor(Master, Corpse);

    std::vector<std::pair<uint32, uint8>> const lootable{ { TEST_LOOT_ITEM_ID, LOOT_SLOT_TYPE_ALLOW_LOOT } };
    EXPECT_EQ(LootWindowItems(Master, MASTER_PERMISSION), lootable);

    // Also when it was another member's turn to loot
    Corpse->loot.roundRobinPlayer = Member->GetGUID();
    EXPECT_EQ(LootWindowItems(Master, MASTER_PERMISSION), lootable);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ConditionalItemIsNotLootableDuringItsRoll)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    Condition condition;
    condition.ConditionType = CONDITION_ALIVE;
    AddNormalLootItem(TEST_LOOT_ITEM_ID, true).conditions.push_back(&condition);
    Corpse->loot.FillNotNormalLootFor(Member, Corpse);

    EXPECT_EQ(LootWindowItems(Member, GROUP_PERMISSION),
              (std::vector<std::pair<uint32, uint8>>{ { TEST_LOOT_ITEM_ID, LOOT_SLOT_TYPE_ROLL_ONGOING } }));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, OnlyTheRollWinnerSeesAConditionalItemLeftInTheLoot)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    Condition condition;
    condition.ConditionType = CONDITION_ALIVE;
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, false);
    item.conditions.push_back(&condition);
    Corpse->loot.FillNotNormalLootFor(Master, Corpse);
    Corpse->loot.FillNotNormalLootFor(Member, Corpse);
    // The winner's bags were full
    item.rollWinnerGUID = Member->GetGUID();

    EXPECT_EQ(LootWindowItems(Member, GROUP_PERMISSION),
              (std::vector<std::pair<uint32, uint8>>{ { TEST_LOOT_ITEM_ID, LOOT_SLOT_TYPE_OWNER } }));
    EXPECT_TRUE(LootWindowItems(Master, GROUP_PERMISSION).empty());
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesMemberWithPendingBind)
{
    GetTestMap()->SetIsDungeon(true);
    Member->SetPendingBind(1, 60000);

    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ItemsOfAMembersTurnAreOnlyForThem)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    Corpse->loot.roundRobinPlayer = Master->GetGUID();
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, false);
    ASSERT_TRUE(LootWindowItems(Member, GROUP_PERMISSION).empty());

    InventoryResult msg = EQUIP_ERR_OK;
    EXPECT_EQ(Member->StoreLootItem(0, &Corpse->loot, msg), nullptr);
    EXPECT_FALSE(item.is_looted);

    // with Round Robin the threshold doesn't matter
    GroupObj->SetLootMethodForTest(ROUND_ROBIN);
    item.is_underthreshold = false;
    ASSERT_TRUE(LootWindowItems(Member, ROUND_ROBIN_PERMISSION).empty());
    EXPECT_EQ(Member->StoreLootItem(0, &Corpse->loot, msg), nullptr);
    EXPECT_FALSE(item.is_looted);

    Corpse->loot.roundRobinPlayer = Member->GetGUID();
    EXPECT_NE(Member->StoreLootItem(0, &Corpse->loot, msg), nullptr);
    EXPECT_TRUE(item.is_looted);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, TurnDoesNotReserveItemsForEverybody)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    Corpse->loot.roundRobinPlayer = Master->GetGUID();
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false).is_underthreshold = false; // everybody passed on it
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false, false, true);
    Corpse->loot.FillNotNormalLootFor(Member);
    ASSERT_EQ(LootWindowItems(Member, GROUP_PERMISSION).size(), 2u);

    InventoryResult msg = EQUIP_ERR_OK;
    EXPECT_NE(Member->StoreLootItem(0, &Corpse->loot, msg), nullptr);
    EXPECT_NE(Member->StoreLootItem(1, &Corpse->loot, msg), nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RollWinnerTakesTheItemOutOfTurn)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    Corpse->loot.roundRobinPlayer = Master->GetGUID();
    // below the threshold when the creature died, and rolled for because the leader lowered it before the first open
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, false);
    item.rollWinnerGUID = Member->GetGUID();
    ASSERT_EQ(LootWindowItems(Member, GROUP_PERMISSION).size(), 1u);

    InventoryResult msg = EQUIP_ERR_OK;
    EXPECT_EQ(FarMember->StoreLootItem(0, &Corpse->loot, msg), nullptr);
    EXPECT_FALSE(item.is_looted);
    EXPECT_NE(Member->StoreLootItem(0, &Corpse->loot, msg), nullptr);
    EXPECT_TRUE(item.is_looted);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, CreatureLootFollowsTheGroupItBelongsTo)
{
    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    sGroupMgr->AddGroup(GroupObj.get());
    Corpse->SetLootRecipient(Master);
    Corpse->loot.roundRobinPlayer = FarMember->GetGUID();
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false);
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false).is_underthreshold = false;
    Member->SetLootGUID(Corpse->GetGUID());
    Member->SetGroup(nullptr);

    InventoryResult msg = EQUIP_ERR_OK;
    EXPECT_EQ(Member->StoreLootItem(0, &Corpse->loot, msg), nullptr);

    // without the group, all the items are for the recipient
    sGroupMgr->RemoveGroup(GroupObj.get());
    Master->SetGroup(nullptr);
    for (uint8 slot : { 0, 1 })
    {
        EXPECT_EQ(Member->StoreLootItem(slot, &Corpse->loot, msg), nullptr);
        EXPECT_NE(Master->StoreLootItem(slot, &Corpse->loot, msg), nullptr);
    }
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ChestLootFollowsTheGroupItBelongsTo)
{
    GroupObj->SetLootMethodForTest(ROUND_ROBIN);
    sGroupMgr->AddGroup(GroupObj.get());
    Corpse->SetLootRecipient(Master);
    TestLootChest chest(GetTestMap());
    chest.SetLootRecipient(Corpse);
    chest.loot.roundRobinPlayer = FarMember->GetGUID();
    chest.loot.items.push_back(AddNormalLootItem(TEST_LOOT_ITEM_ID, false));
    chest.loot.unlootedCount = 1;
    Member->SetLootGUID(chest.GetGUID());
    Member->SetGroup(nullptr);

    InventoryResult msg = EQUIP_ERR_OK;
    EXPECT_EQ(Member->StoreLootItem(0, &chest.loot, msg), nullptr);

    sGroupMgr->RemoveGroup(GroupObj.get());
    EXPECT_EQ(Member->StoreLootItem(0, &chest.loot, msg), nullptr);

    // the recipient can still open the chest without the group
    Master->SetLootGUID(chest.GetGUID());
    Master->SetGroup(nullptr);
    EXPECT_NE(Master->StoreLootItem(0, &chest.loot, msg), nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ReopeningMasterLootCorpseResendsCandidateList)
{
    ScopedGroupRegistration registeredGroup(GroupObj.get());
    Master->SetLootGUID(ObjectGuid::Empty);
    Corpse->loot.RemoveLooter(Master->GetGUID());
    Corpse->SetLootRecipient(Master, true);
    Corpse->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false).is_underthreshold = false;

    TestCreature* secondCorpse = CreateTestCreature(9202, 15209, TEST_FACTION_HOSTILE_TO_ALL);
    secondCorpse->SetAlive(false);
    secondCorpse->Relocate(150.0f, 0.0f, 0.0f, 0.0f);
    secondCorpse->SetLootRecipient(Master, true);
    secondCorpse->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
    GetTestMap()->GetObjectsStore().Insert<Creature>(secondCorpse->GetGUID(), secondCorpse);
    struct ScopedCorpseCleanup
    {
        Map* TestMap;
        TestCreature* Second;
        ~ScopedCorpseCleanup()
        {
            Second->loot.clear();
            TestMap->GetObjectsStore().Remove<Creature>(Second->GetGUID());
        }
    } cleanup{ GetTestMap(), secondCorpse };

    // First open of the first corpse sends the candidate list once to every candidate.
    Master->SendLoot(Corpse->GetGUID(), LOOT_CORPSE);
    auto firstOpenLists = MasterLootPacketCapture::MasterListsFor(Master->GetSession());
    ASSERT_EQ(firstOpenLists.size(), 1u);
    EXPECT_THAT(firstOpenLists[0], UnorderedElementsAre(Master->GetGUID(), Member->GetGUID()));
    EXPECT_EQ(MasterLootPacketCapture::MasterListsFor(Member->GetSession()).size(), 1u);

    // Opening a second corpse near FarMember replaces the client's list with that corpse's candidates.
    Master->SetLootGUID(ObjectGuid::Empty);
    Corpse->loot.RemoveLooter(Master->GetGUID());
    Master->Relocate(150.0f, 0.0f, 0.0f, 0.0f);
    MasterLootPacketCapture::ClearCaptured();
    Master->SendLoot(secondCorpse->GetGUID(), LOOT_CORPSE);
    auto secondCorpseLists = MasterLootPacketCapture::MasterListsFor(Master->GetSession());
    ASSERT_EQ(secondCorpseLists.size(), 1u);
    EXPECT_THAT(secondCorpseLists[0], UnorderedElementsAre(Master->GetGUID(), FarMember->GetGUID()));

    // Reopening the first corpse resends its own candidate list before the loot window response.
    Master->SetLootGUID(ObjectGuid::Empty);
    secondCorpse->loot.RemoveLooter(Master->GetGUID());
    Master->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    MasterLootPacketCapture::ClearCaptured();
    Master->SendLoot(Corpse->GetGUID(), LOOT_CORPSE);
    auto reopenLists = MasterLootPacketCapture::MasterListsFor(Master->GetSession());
    ASSERT_EQ(reopenLists.size(), 1u);
    EXPECT_THAT(reopenLists[0], UnorderedElementsAre(Master->GetGUID(), Member->GetGUID()));
    EXPECT_EQ(MasterLootPacketCapture::LootOpcodes,
              (std::vector<uint16>{ SMSG_LOOT_MASTER_LIST, SMSG_LOOT_RESPONSE }));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ReopeningMasterLootCorpseReflectsEligibilityChanges)
{
    ScopedGroupRegistration registeredGroup(GroupObj.get());
    Master->SetLootGUID(ObjectGuid::Empty);
    Corpse->loot.RemoveLooter(Master->GetGUID());
    Corpse->SetLootRecipient(Master, true);
    Corpse->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false).is_underthreshold = false;

    Master->SendLoot(Corpse->GetGUID(), LOOT_CORPSE);
    ASSERT_EQ(MasterLootPacketCapture::MasterListsFor(Master->GetSession()).size(), 1u);

    auto reopenMasterList = [this]()
    {
        Master->SetLootGUID(ObjectGuid::Empty);
        Corpse->loot.RemoveLooter(Master->GetGUID());
        MasterLootPacketCapture::ClearCaptured();
        Master->SendLoot(Corpse->GetGUID(), LOOT_CORPSE);
        return MasterLootPacketCapture::MasterListsFor(Master->GetSession());
    };

    // Moved out of range since the first open.
    Member->Relocate(150.0f, 0.0f, 0.0f, 0.0f);
    auto afterMoveFar = reopenMasterList();
    ASSERT_EQ(afterMoveFar.size(), 1u);
    EXPECT_EQ(afterMoveFar[0], (std::vector<ObjectGuid>{ Master->GetGUID() }));

    // Back in range, then offline / not in world.
    Member->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
    Member->RemoveFromWorld();
    auto afterOffline = reopenMasterList();
    Member->AddToWorld();
    ASSERT_EQ(afterOffline.size(), 1u);
    EXPECT_EQ(afterOffline[0], (std::vector<ObjectGuid>{ Master->GetGUID() }));

    // Left the group since the first open.
    Member->SetGroup(nullptr);
    auto afterLeftGroup = reopenMasterList();
    ASSERT_EQ(afterLeftGroup.size(), 1u);
    EXPECT_EQ(afterLeftGroup[0], (std::vector<ObjectGuid>{ Master->GetGUID() }));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ReopeningMasterLootCorpseAfterMasterLooterChangeSendsList)
{
    ScopedGroupRegistration registeredGroup(GroupObj.get());
    Master->SetLootGUID(ObjectGuid::Empty);
    Corpse->loot.RemoveLooter(Master->GetGUID());
    Corpse->SetLootRecipient(Master, true);
    Corpse->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
    AddNormalLootItem(TEST_LOOT_ITEM_ID, false).is_underthreshold = false;

    Master->SendLoot(Corpse->GetGUID(), LOOT_CORPSE);
    Master->SetLootGUID(ObjectGuid::Empty);
    Corpse->loot.RemoveLooter(Master->GetGUID());

    GroupObj->SetMasterLooterGuid(Member->GetGUID());
    MasterLootPacketCapture::ClearCaptured();
    Member->SendLoot(Corpse->GetGUID(), LOOT_CORPSE);

    auto lists = MasterLootPacketCapture::MasterListsFor(Member->GetSession());
    ASSERT_EQ(lists.size(), 1u);
    EXPECT_THAT(lists[0], UnorderedElementsAre(Master->GetGUID(), Member->GetGUID()));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ReopeningMasterLootChestResendsCandidateList)
{
    Master->SetLootGUID(ObjectGuid::Empty);
    TestLootChest chest(GetTestMap());
    chest.SetGroupLootRulesForTest(true);
    chest.SetLootStateForTest(GO_READY);

    Master->SendLoot(chest.GetGUID(), LOOT_CORPSE);
    auto firstLists = MasterLootPacketCapture::MasterListsFor(Master->GetSession());
    ASSERT_EQ(firstLists.size(), 1u);
    EXPECT_THAT(firstLists[0], UnorderedElementsAre(Master->GetGUID(), Member->GetGUID()));

    Master->SetLootGUID(ObjectGuid::Empty);
    chest.loot.RemoveLooter(Master->GetGUID());
    MasterLootPacketCapture::ClearCaptured();
    Master->SendLoot(chest.GetGUID(), LOOT_CORPSE);

    auto reopenLists = MasterLootPacketCapture::MasterListsFor(Master->GetSession());
    ASSERT_EQ(reopenLists.size(), 1u);
    EXPECT_THAT(reopenLists[0], UnorderedElementsAre(Master->GetGUID(), Member->GetGUID()));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, MasterLooterNotInDungeonAllowedLootersStillReceivesList)
{
    ScopedGroupRegistration registeredGroup(GroupObj.get());
    GetTestMap()->SetIsDungeon(true);
    Master->SetLootGUID(ObjectGuid::Empty);
    Corpse->loot.RemoveLooter(Master->GetGUID());
    Corpse->SetLootRecipient(Master, true);
    Corpse->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
    Corpse->ResetAllowedLooters();
    Corpse->AddAllowedLooter(Member->GetGUID());

    Master->SendLoot(Corpse->GetGUID(), LOOT_CORPSE);

    auto lists = MasterLootPacketCapture::MasterListsFor(Master->GetSession());
    ASSERT_EQ(lists.size(), 1u);
    EXPECT_EQ(lists[0], (std::vector<ObjectGuid>{ Member->GetGUID() }));
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ChestWithoutGroupLootRulesSendsMasterLootListAndAcceptsGive)
{
    Master->SetLootGUID(ObjectGuid::Empty);
    TestLootChest chest(GetTestMap());
    chest.SetGroupLootRulesForTest(false);
    chest.SetLootStateForTest(GO_READY);
    chest.loot.sourceWorldObjectGUID = chest.GetGUID();

    LootItem questItem{};
    questItem.itemid = TEST_QUEST_ITEM_B_ID;
    questItem.count = 1;
    questItem.needs_quest = false;
    questItem.follow_loot_rules = false;
    chest.loot.quest_items.push_back(questItem);
    chest.loot.FillNotNormalLootFor(Master);

    Master->SendLoot(chest.GetGUID(), LOOT_CORPSE);

    auto lists = MasterLootPacketCapture::MasterListsFor(Master->GetSession());
    ASSERT_EQ(lists.size(), 1u);
    EXPECT_THAT(lists[0], UnorderedElementsAre(Master->GetGUID(), Member->GetGUID()));
    EXPECT_EQ(LootWindowItems(Master, MASTER_PERMISSION, &chest.loot),
              (std::vector<std::pair<uint32, uint8>>{ { TEST_QUEST_ITEM_B_ID, LOOT_SLOT_TYPE_MASTER } }));

    MasterLootPacketCapture::ClearCaptured();
    WorldPacket pkt(CMSG_LOOT_MASTER_GIVE, 8 + 1 + 8);
    pkt << chest.GetGUID() << uint8(0) << Member->GetGUID();
    Master->GetSession()->HandleLootMasterGiveOpcode(pkt);

    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_B_ID), 1u);
    EXPECT_TRUE(chest.loot.quest_items[0].is_looted);
    EXPECT_EQ(MasterLootPacketCapture::RemovedSlots, (std::vector<uint8>{ 0 }));
    EXPECT_TRUE(MasterLootPacketCapture::Errors.empty());
}
