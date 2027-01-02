/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "CharacterDatabase.h"
#include "ConditionMgr.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "Field.h"
#include "Group.h"
#include "GroupReference.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Player.h"
#include "PlayerDefines.h"
#include "QuestDef.h"
#include "SQLOperation.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "UnitDefines.h"
#include "UpdateData.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace
{
// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr uint32 FIRST_CLICK_ENTRY = 91811;
constexpr uint32 TEST_QUEST_ID = 91880;
constexpr uint32 TEST_ITEM_ID = 91890;

// Populate private spell-click stores without changing ObjectMgr or ConditionMgr headers
template <typename Tag, typename MemberPtr, MemberPtr Ptr>
struct MemberAccess { friend MemberPtr GetMember(Tag) { return Ptr; } };
struct ClickStoreTag { friend SpellClickInfoContainer ObjectMgr::* GetMember(ClickStoreTag); };
struct ClickCondTag { friend CreatureSpellConditionContainer ConditionMgr::* GetMember(ClickCondTag); };
template struct MemberAccess<ClickStoreTag, SpellClickInfoContainer ObjectMgr::*, &ObjectMgr::_spellClickInfoStore>;
template struct MemberAccess<ClickCondTag, CreatureSpellConditionContainer ConditionMgr::*,
                             &ConditionMgr::SpellClickEventConditionStore>;
SpellClickInfoContainer& GetSpellClickStore() { return (*sObjectMgr).*GetMember(ClickStoreTag{}); }
CreatureSpellConditionContainer& GetSpellClickCondStore() { return (*sConditionMgr).*GetMember(ClickCondTag{}); }

struct TestQuest : Quest
{
    explicit TestQuest(uint32 id) : Quest(std::vector<::Field>(QUEST_TEMPLATE_FIELDS).data()) { Id = id; }
};

struct CapturedUpdate { WorldSession* Session; ObjectGuid Guid; uint32 NpcFlags; uint32 Level; };

class SpellClickUpdateCapture : public ServerScript
{
public:
    SpellClickUpdateCapture() : ServerScript("SpellClickUpdateCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active || packet.GetOpcode() != SMSG_UPDATE_OBJECT)
            return;

        WorldPacket copy(packet);
        copy.rpos(0);
        for (uint32 block = copy.read<uint32>(); block > 0; --block)
        {
            if (copy.read<uint8>() != UPDATETYPE_VALUES)
                break;

            ObjectGuid guid;
            copy >> guid.ReadAsPacked();
            std::vector<uint32> mask(copy.read<uint8>(), 0);
            for (uint32& word : mask)
                copy >> word;

            std::optional<uint32> npcFlags;
            uint32 level = 0;
            for (uint16 idx = 0; idx < static_cast<uint16>(mask.size()) * 32; ++idx)
            {
                if (!(mask[idx >> 5] & (1u << (idx & 31))))
                    continue;

                uint32 const value = copy.read<uint32>();
                if (idx == UNIT_NPC_FLAGS)
                    npcFlags = value;
                else if (idx == UNIT_FIELD_LEVEL)
                    level = value;
            }

            if (npcFlags)
                Updates.push_back({ session, guid, *npcFlags, level });
        }
    }

    inline static bool Active = false;
    inline static std::vector<CapturedUpdate> Updates;
};

void DrainCharacterOps()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class TestGroup : public Group
{
public:
    TestGroup(uint8 groupType, Player* leader, uint8 subgroup = 0)
    {
        static ObjectGuid::LowType nextGuidLow = 91850;
        m_groupType = GroupType(groupType);
        m_guid = ObjectGuid::Create<HighGuid::Group>(++nextGuidLow);
        m_leaderGuid = leader->GetGUID();
        if (isRaidGroup())
            _initRaidSubGroupsCounter();

        AddCurrentMember(leader, subgroup);
    }

    ~TestGroup()
    {
        while (GroupReference* ref = GetFirstMember())
            ref->unlink();
    }

    void AddCurrentMember(Player* player, uint8 subgroup = 0)
    {
        m_memberSlots.push_back({ player->GetGUID(), player->GetName(), subgroup, 0, 0 });
        SubGroupCounterIncrease(subgroup);
        player->SetGroup(this, subgroup);
    }
};

class SpellClickRefreshTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        [[maybe_unused]] static SpellClickUpdateCapture* const capture = new SpellClickUpdateCapture();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterOps();
        Priest = CreateTestPlayer(91801, "Priest");
        Member = CreateTestPlayer(91802, "Member");
        Third = CreateTestPlayer(91803, "Third");
        for (TestPlayer* player : { Priest, Member, Third })
        {
            player->GetMotionMaster()->Initialize();
            ObjectAccessor::AddObject<Player>(player);
        }
    }

    void TearDown() override
    {
        SpellClickUpdateCapture::Active = false;
        SpellClickUpdateCapture::Updates.clear();
        for (TestPlayer* player : { Priest, Member, Third })
        {
            player->m_Controlled.clear();
            player->GetObjectVisibilityContainer().CleanVisibilityReferences();
            ObjectAccessor::RemoveObject<Player>(player);
        }

        for (uint32 entry = FIRST_CLICK_ENTRY; entry < _nextEntry; ++entry)
        {
            GetSpellClickStore().erase(entry);
            GetSpellClickCondStore().erase(entry);
        }

        if (_quest)
            sObjectMgr->RemoveQuestTemplateForTest(TEST_QUEST_ID);

        DrainCharacterOps();
        IntegrationTestFixture::TearDown();
        if (_itemTemplate.ItemId)
        {
            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            (*templates)[TEST_ITEM_ID] = _prevItemTemplate;
            templates->resize(_oldItemTemplateSize);
        }
    }

    TestCreature* CreateClickNpc(SpellClickUserTypes userType, TestPlayer* owner = nullptr, bool linkThird = false)
    {
        uint32 const entry = _nextEntry++;
        GetSpellClickStore().emplace(entry, SpellClickInfo{ entry, 0, userType });
        TestCreature* npc = CreateTestCreature(_nextGuidLow++, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
        npc->SetEntry(entry);
        npc->ReplaceAllNpcFlags(UNIT_NPC_FLAG_SPELLCLICK);
        if (owner)
        {
            npc->SetOwnerGUID(owner->GetGUID());
            owner->m_Controlled.insert(npc);
        }

        Member->GetObjectVisibilityContainer().LinkWorldObjectVisibility(npc);
        if (linkThird)
            Third->GetObjectVisibilityContainer().LinkWorldObjectVisibility(npc);

        return npc;
    }

    TestCreature* CreateCondNpc(ConditionTypes type, uint32 value1, uint32 value2 = 0, bool linkThird = false)
    {
        TestCreature* npc = CreateClickNpc(SPELL_CLICK_USER_ANY, nullptr, linkThird);
        uint32 const entry = npc->GetEntry();
        _condition.ConditionType = type;
        _condition.ConditionValue1 = value1;
        _condition.ConditionValue2 = value2;
        GetSpellClickCondStore()[entry][entry].push_back(&_condition);
        if (type != CONDITION_ITEM)
        {
            _quest = std::make_unique<TestQuest>(TEST_QUEST_ID);
            sObjectMgr->AddQuestTemplateForTest(_quest.get());
            Member->getQuestStatusMap()[TEST_QUEST_ID].Status = QUEST_STATUS_INCOMPLETE;
            Member->SetQuestSlot(0, TEST_QUEST_ID);
        }

        return npc;
    }

    void RegisterTestItem()
    {
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldItemTemplateSize = templates->size();
        if (templates->size() <= TEST_ITEM_ID)
            templates->resize(TEST_ITEM_ID + 1);

        _prevItemTemplate = (*templates)[TEST_ITEM_ID];
        _itemTemplate.ItemId = TEST_ITEM_ID;
        _itemTemplate.Class = ITEM_CLASS_MISC;
        _itemTemplate.Stackable = 20;
        _itemTemplate.AllowableClass = -1;
        _itemTemplate.AllowableRace = -1;
        (*templates)[TEST_ITEM_ID] = &_itemTemplate;
    }

    // Map::Update(0, 0) returns before SendObjectUpdates(); a 1 ms tick flushes queued object updates
    void FlushUpdates() { GetTestMap()->Update(1, 0); }

    void StartCapture()
    {
        SpellClickUpdateCapture::Active = false;
        FlushUpdates();
        SpellClickUpdateCapture::Updates.clear();
        SpellClickUpdateCapture::Active = true;
    }

    static std::vector<CapturedUpdate> UpdatesFor(TestPlayer const* viewer, TestCreature const* creature)
    {
        std::vector<CapturedUpdate> result;
        for (CapturedUpdate const& entry : SpellClickUpdateCapture::Updates)
            if (entry.Session == viewer->GetSession() && entry.Guid == creature->GetGUID())
                result.push_back(entry);

        return result;
    }

    static void ExpectSpellClick(TestPlayer const* viewer, TestCreature const* creature, bool visible)
    {
        auto const updates = UpdatesFor(viewer, creature);
        ASSERT_EQ(updates.size(), 1u);
        EXPECT_EQ((updates[0].NpcFlags & UNIT_NPC_FLAG_SPELLCLICK) != 0, visible);
    }

    TestPlayer* Priest = nullptr;
    TestPlayer* Member = nullptr;
    TestPlayer* Third = nullptr;

private:
    uint32 _nextEntry = FIRST_CLICK_ENTRY;
    ObjectGuid::LowType _nextGuidLow = 91831;
    Condition _condition;
    std::unique_ptr<TestQuest> _quest;
    ItemTemplate _itemTemplate{};
    ItemTemplate* _prevItemTemplate = nullptr;
    std::size_t _oldItemTemplateSize = 0;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(SpellClickRefreshTest, MemberJoiningGroupRefreshesLightwell)
{
    TestCreature* anyNpc = CreateClickNpc(SPELL_CLICK_USER_ANY);
    TestCreature* friendNpc = CreateClickNpc(SPELL_CLICK_USER_FRIEND, Priest);
    TestCreature* lightwell = CreateClickNpc(SPELL_CLICK_USER_RAID, Priest);
    TestGroup party(GROUPTYPE_NORMAL, Priest);

    StartCapture();
    ASSERT_TRUE(party.AddMember(Member));
    FlushUpdates();
    EXPECT_TRUE(UpdatesFor(Member, anyNpc).empty());
    EXPECT_TRUE(UpdatesFor(Member, friendNpc).empty());
    ExpectSpellClick(Member, lightwell, true);
}

TEST_F(SpellClickRefreshTest, PriestJoiningGroupRefreshesOwnLightwellForViewers)
{
    TestCreature* lightwell = CreateClickNpc(SPELL_CLICK_USER_RAID, Priest, true);
    TestGroup party(GROUPTYPE_NORMAL, Member);

    StartCapture();
    ASSERT_TRUE(party.AddMember(Priest));
    FlushUpdates();
    ExpectSpellClick(Member, lightwell, true);
    ExpectSpellClick(Third, lightwell, false);
}

TEST_F(SpellClickRefreshTest, PriestLeavingGroupOfThreeClearsLightwellForOthers)
{
    TestCreature* friendNpc = CreateClickNpc(SPELL_CLICK_USER_FRIEND, Priest);
    TestCreature* lightwell = CreateClickNpc(SPELL_CLICK_USER_RAID, Priest, true);
    TestGroup party(GROUPTYPE_NORMAL, Member);
    party.AddCurrentMember(Priest);
    party.AddCurrentMember(Third);

    StartCapture();
    ASSERT_TRUE(party.RemoveMember(Priest->GetGUID()));
    FlushUpdates();
    EXPECT_TRUE(UpdatesFor(Member, friendNpc).empty());
    ExpectSpellClick(Member, lightwell, false);
    ExpectSpellClick(Third, lightwell, false);
}

TEST_F(SpellClickRefreshTest, MovingSubgroupInRaidRefreshesPartySpellClick)
{
    TestCreature* partyWell = CreateClickNpc(SPELL_CLICK_USER_PARTY, Priest);
    TestGroup raid(GROUPTYPE_RAID, Priest, 0);
    raid.AddCurrentMember(Member, 1);

    StartCapture();
    raid.ChangeMembersGroup(Member->GetGUID(), 0);
    FlushUpdates();
    ExpectSpellClick(Member, partyWell, true);
}

TEST_F(SpellClickRefreshTest, CompletingQuestRefreshesQuestCompleteSpellClick)
{
    TestCreature* portal = CreateCondNpc(CONDITION_QUEST_COMPLETE, TEST_QUEST_ID, 0, true);

    StartCapture();
    Member->CompleteQuest(TEST_QUEST_ID);
    ExpectSpellClick(Member, portal, true);

    // The per-player quest update must invalidate the shared values cache for other viewers
    portal->SetLevel(70);
    SpellClickUpdateCapture::Updates.clear();
    FlushUpdates();
    auto const thirdUpdates = UpdatesFor(Third, portal);
    ASSERT_EQ(thirdUpdates.size(), 1u);
    EXPECT_EQ(thirdUpdates[0].Level, 70u);
}

TEST_F(SpellClickRefreshTest, AbandoningQuestRefreshesQuestNoneSpellClick)
{
    TestCreature* npc = CreateCondNpc(CONDITION_QUEST_NONE, TEST_QUEST_ID);

    StartCapture();
    Member->RemoveActiveQuest(TEST_QUEST_ID);
    ExpectSpellClick(Member, npc, true);
}

TEST_F(SpellClickRefreshTest, GainingItemRefreshesItemConditionSpellClick)
{
    RegisterTestItem();
    TestCreature* npc = CreateCondNpc(CONDITION_ITEM, TEST_ITEM_ID, 1);

    StartCapture();
    ItemPosCountVec dest;
    ASSERT_EQ(Member->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_ITEM_ID, 1), EQUIP_ERR_OK);
    ASSERT_NE(Member->StoreNewItem(dest, TEST_ITEM_ID, false), nullptr);
    Member->UpdateForQuestWorldObjects();
    ExpectSpellClick(Member, npc, true);
}
