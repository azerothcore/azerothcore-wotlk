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
#include "DBCStores.h"
#include "Group.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <iterator>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ITEM_ID = 900700;
constexpr uint32 TEST_HORDE_ITEM_ID = 900701;
constexpr uint32 TEST_CLOTH_ID = 900702;
constexpr uint32 TEST_PLATE_ID = 900703;
constexpr uint32 TEST_SPELL_POWER_PLATE_ID = 900704;
constexpr uint32 TEST_SHIELD_ID = 900705;
constexpr uint32 TEST_WEAPON_WITHOUT_SKILL_ID = 900706;
constexpr uint32 TEST_DISENCHANT_225_ID = 900707;
constexpr uint32 TEST_DISENCHANT_0_ID = 900708;
constexpr uint32 TEST_ITEM_ID_END = 900709;

struct RollPacket
{
    uint16 Opcode = 0;
    ObjectGuid LootGuid;
    uint32 Slot = 0;
    ObjectGuid PlayerGuid;
    uint8 VoteMask = 0;
    bool AutoPass = false;
};

class LootRollStartCapture : public ServerScript
{
public:
    LootRollStartCapture() : ServerScript("LootRollStartCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Session || session != Session)
            return;

        WorldPacket copy(packet);
        RollPacket roll;
        roll.Opcode = packet.GetOpcode();
        uint32 mapId = 0;
        uint8 autoPass = 0;
        uint8 windowSlot = 0;
        switch (roll.Opcode)
        {
            case SMSG_LOOT_START_ROLL:
                copy >> roll.LootGuid >> mapId >> roll.Slot;
                copy.read_skip(5 * sizeof(uint32));         // item, random suffix and property, count, countdown
                copy >> roll.VoteMask;
                break;
            case SMSG_LOOT_ROLL:
                copy >> roll.LootGuid >> roll.Slot >> roll.PlayerGuid;
                copy.read_skip(3 * sizeof(uint32) + 2 * sizeof(uint8));
                copy >> autoPass;
                roll.AutoPass = autoPass != 0;
                break;
            case SMSG_LOOT_ROLL_WON:
            case SMSG_LOOT_ALL_PASSED:
                copy >> roll.LootGuid >> roll.Slot;
                break;
            case SMSG_LOOT_REMOVED:
                copy >> windowSlot;
                roll.Slot = windowSlot;
                break;
            default:
                return;
        }

        Packets.push_back(roll);
    }

    static void Start(WorldSession* session)
    {
        static auto* instance = new LootRollStartCapture();
        (void)instance;
        Session = session;
        Packets.clear();
    }

    static void Stop()
    {
        Session = nullptr;
        Packets.clear();
    }

    inline static WorldSession* Session = nullptr;
    inline static std::vector<RollPacket> Packets;
};

class LootRollStartGroup : public Group
{
public:
    LootRollStartGroup(std::vector<Player*> const& members)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(900700);
        m_leaderGuid = members.front()->GetGUID();
        m_groupType = GROUPTYPE_NORMAL;
        m_lootThreshold = ITEM_QUALITY_UNCOMMON;

        for (Player* member : members)
        {
            m_memberSlots.push_back({ member->GetGUID(), member->GetName(), 0, 0, 0 });
            member->SetGroup(this, 0);
        }
    }

    ~LootRollStartGroup()
    {
        for (Roll* roll : RollId)
            delete roll;

        RollId.clear();
    }

    // Starts the rolls as opening the corpse does under this loot method
    void StartRolls(LootMethod method, TestCreature* corpse)
    {
        m_lootMethod = method;
        if (method == NEED_BEFORE_GREED)
            NeedBeforeGreed(&corpse->loot, corpse);
        else
            GroupLoot(&corpse->loot, corpse);
    }
};

class LootRollStartTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_GROUP_XP_DISTANCE)).WillByDefault(Return(74.0f));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_LOOT_NEED_BEFORE_GREED_ILVL_RESTRICTION))
            .WillByDefault(Return(70));

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() < TEST_ITEM_ID_END)
            templates->resize(TEST_ITEM_ID_END, nullptr);

        // Without the entry, Player::TeamIdForRace puts orcs in the Alliance
        auto* orc = new ChrRacesEntry();
        orc->RaceID = RACE_ORC;
        orc->TeamID = 1;
        sChrRacesStore.SetEntry(RACE_ORC, orc);

        // Player::SetSkill ignores a skill without an entry
        auto* enchanting = new SkillLineEntry();
        enchanting->id = SKILL_ENCHANTING;
        sSkillLineStore.SetEntry(SKILL_ENCHANTING, enchanting);

        AddTemplate(TEST_ITEM_ID, ITEM_CLASS_TRADE_GOODS, 0);
        // The group is Alliance, so nobody in it can loot this one
        AddTemplate(TEST_HORDE_ITEM_ID, ITEM_CLASS_TRADE_GOODS, 0).Flags2 = ITEM_FLAG2_FACTION_HORDE;
        AddTemplate(TEST_CLOTH_ID, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_CLOTH);
        AddTemplate(TEST_PLATE_ID, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_PLATE);
        ItemTemplate& spellPowerPlate = AddTemplate(TEST_SPELL_POWER_PLATE_ID, ITEM_CLASS_ARMOR,
                                                    ITEM_SUBCLASS_ARMOR_PLATE);
        spellPowerPlate.StatsCount = 1;
        spellPowerPlate.ItemStat[0].ItemStatType = ITEM_MOD_SPELL_POWER;
        spellPowerPlate.ItemStat[0].ItemStatValue = 50;
        AddTemplate(TEST_SHIELD_ID, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_SHIELD);
        AddTemplate(TEST_WEAPON_WITHOUT_SKILL_ID, ITEM_CLASS_WEAPON, ITEM_SUBCLASS_WEAPON_MISC);
        for (auto const& [itemId, requiredSkill] : { std::pair(TEST_DISENCHANT_225_ID, 225u),
                                                     std::pair(TEST_DISENCHANT_0_ID, 0u) })
        {
            ItemTemplate& disenchantable = AddTemplate(itemId, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_PLATE);
            disenchantable.DisenchantID = 1;
            disenchantable.RequiredDisenchantSkill = requiredSkill;
        }

        Warrior = CreateMember(907001, CLASS_WARRIOR);
        Priest = CreateMember(907002, CLASS_PRIEST);
        GroupObj = std::make_unique<LootRollStartGroup>(std::vector<Player*>{ Warrior, Priest });

        Corpse = CreateTestCreature(907100, 15209, TEST_FACTION_HOSTILE_TO_ALL);
        Corpse->SetAlive(false);
        Corpse->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        Corpse->loot.sourceWorldObjectGUID = Corpse->GetGUID();

        LootRollStartCapture::Start(Warrior->GetSession());
    }

    void TearDown() override
    {
        LootRollStartCapture::Stop();
        GroupObj.reset();
        Corpse->loot.clear();

        for (TestPlayer* player : { Warrior, Priest })
        {
            player->SetGroup(nullptr);
            ObjectAccessor::RemoveObject<Player>(player);
        }

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (std::unique_ptr<ItemTemplate> const& tmpl : _templates)
            (*templates)[tmpl->ItemId] = nullptr;

        templates->resize(_oldTemplateSize);
        sChrRacesStore.SetEntry(RACE_ORC, nullptr);
        sSkillLineStore.SetEntry(SKILL_ENCHANTING, nullptr);

        IntegrationTestFixture::TearDown();
    }

    ItemTemplate& AddTemplate(uint32 entry, uint32 itemClass, uint32 subClass)
    {
        _templates.push_back(std::make_unique<ItemTemplate>());
        ItemTemplate& tmpl = *_templates.back();
        tmpl.ItemId = entry;
        tmpl.Class = itemClass;
        tmpl.SubClass = subClass;
        tmpl.InventoryType = itemClass == ITEM_CLASS_ARMOR ? INVTYPE_CHEST : INVTYPE_NON_EQUIP;
        tmpl.Quality = ITEM_QUALITY_RARE;
        tmpl.ItemLevel = 200;
        tmpl.Stackable = 20;
        tmpl.AllowableClass = -1;
        tmpl.AllowableRace = -1;

        (*const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast()))[entry] = &tmpl;
        return tmpl;
    }

    TestPlayer* CreateMember(ObjectGuid::LowType guid, uint8 playerClass)
    {
        TestPlayer* player = CreateTestPlayer(guid, "Roller");
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, playerClass);
        player->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    void AddLoot(uint32 itemId, bool questItem = false)
    {
        LootItem item{};
        item.itemid = itemId;
        item.count = 1;
        item.follow_loot_rules = questItem;
        (questItem ? Corpse->loot.quest_items : Corpse->loot.items).push_back(item);
    }

    // Two quest items that are rolled for. Only the Priest, now Horde, can loot the first one, so the second one is the
    // first quest item in the Warrior's loot window. The Warrior has that window open.
    void AddQuestLootListedDifferently()
    {
        Priest->SetRaceForTest(RACE_ORC);
        AddLoot(TEST_HORDE_ITEM_ID, true);
        AddLoot(TEST_ITEM_ID, true);
        Corpse->loot.FillNotNormalLootFor(Warrior, Corpse);
        Corpse->loot.FillNotNormalLootFor(Priest, Corpse);
        Corpse->loot.AddLooter(Warrior->GetGUID());
    }

    // Whether the roll window for a new corpse with this item has the Disenchant button
    bool IsDisenchantOffered(LootMethod method, uint32 itemId)
    {
        LootRollStartCapture::Packets.clear();
        Corpse->loot.items.clear();
        AddLoot(itemId);
        GroupObj->StartRolls(method, Corpse);

        std::vector<RollPacket> const started = Sent(SMSG_LOOT_START_ROLL);
        EXPECT_EQ(started.size(), 1u);
        return !started.empty() && (started[0].VoteMask & ROLL_FLAG_TYPE_DISENCHANT) != 0;
    }

    static std::vector<uint32> SentSlots(uint16 opcode)
    {
        std::vector<uint32> slots;
        for (RollPacket const& packet : Sent(opcode))
            slots.push_back(packet.Slot);
        return slots;
    }

    void SendVote(Player* player, uint32 slot, uint8 vote)
    {
        WorldPacket packet(CMSG_LOOT_ROLL, 8 + 4 + 1);
        packet << Corpse->GetGUID() << slot << vote;
        player->GetSession()->HandleLootRoll(packet);
    }

    static std::vector<RollPacket> Sent(uint16 opcode)
    {
        std::vector<RollPacket> packets;
        std::ranges::copy_if(LootRollStartCapture::Packets, std::back_inserter(packets),
                             [opcode](RollPacket const& packet) { return packet.Opcode == opcode; });
        return packets;
    }

    TestPlayer* Warrior = nullptr;
    TestPlayer* Priest = nullptr;
    TestCreature* Corpse = nullptr;
    std::unique_ptr<LootRollStartGroup> GroupObj;

private:
    std::vector<std::unique_ptr<ItemTemplate>> _templates;
    std::size_t _oldTemplateSize = 0;
};

class LootRollStartMethodTest : public LootRollStartTest, public WithParamInterface<LootMethod> { };
} // namespace

INSTANTIATE_TEST_SUITE_P(GroupLootAndNeedBeforeGreed, LootRollStartMethodTest, Values(GROUP_LOOT, NEED_BEFORE_GREED));

// cppcheck-suppress syntaxError
TEST_P(LootRollStartMethodTest, RollPacketsNameTheCorpseAndSlot)
{
    AddLoot(TEST_ITEM_ID);
    AddLoot(TEST_ITEM_ID);
    AddLoot(TEST_ITEM_ID, true);
    GroupObj->StartRolls(GetParam(), Corpse);

    SendVote(Warrior, 1, ROLL_GREED);
    SendVote(Priest, 1, ROLL_PASS);
    SendVote(Warrior, 2, ROLL_PASS);
    SendVote(Priest, 2, ROLL_PASS);

    std::vector<RollPacket> const started = Sent(SMSG_LOOT_START_ROLL);
    ASSERT_EQ(started.size(), 3u);
    for (uint32 slot = 0; slot < started.size(); ++slot)
    {
        EXPECT_EQ(started[slot].LootGuid, Corpse->GetGUID());
        EXPECT_EQ(started[slot].Slot, slot);
    }

    // 4 votes and the greed roll
    std::vector<RollPacket> const votes = Sent(SMSG_LOOT_ROLL);
    EXPECT_EQ(votes.size(), 5u);
    for (RollPacket const& vote : votes)
        EXPECT_EQ(vote.LootGuid, Corpse->GetGUID());

    std::vector<RollPacket> const won = Sent(SMSG_LOOT_ROLL_WON);
    ASSERT_EQ(won.size(), 1u);
    EXPECT_EQ(won[0].LootGuid, Corpse->GetGUID());
    EXPECT_EQ(won[0].Slot, 1u);

    std::vector<RollPacket> const allPassed = Sent(SMSG_LOOT_ALL_PASSED);
    ASSERT_EQ(allPassed.size(), 1u);
    EXPECT_EQ(allPassed[0].LootGuid, Corpse->GetGUID());
    EXPECT_EQ(allPassed[0].Slot, 2u);
}

TEST_P(LootRollStartMethodTest, VoteCountsForTheSlotItNames)
{
    AddLoot(TEST_ITEM_ID);
    AddLoot(TEST_ITEM_ID);
    GroupObj->StartRolls(GetParam(), Corpse);
    ASSERT_EQ(GroupObj->GetRolls().size(), 2u);

    SendVote(Warrior, 1, ROLL_NEED);
    SendVote(Warrior, 2, ROLL_NEED);

    EXPECT_EQ(GroupObj->GetRolls()[0]->totalNeed, 0u);
    EXPECT_EQ(GroupObj->GetRolls()[1]->totalNeed, 1u);
}

TEST_P(LootRollStartMethodTest, VoteWithoutSlotCountsForTheNextOpenRoll)
{
    AddLoot(TEST_ITEM_ID);
    AddLoot(TEST_ITEM_ID);
    GroupObj->StartRolls(GetParam(), Corpse);
    ASSERT_EQ(GroupObj->GetRolls().size(), 2u);

    EXPECT_TRUE(GroupObj->CountRollVote(Warrior->GetGUID(), Corpse->GetGUID(), ROLL_NEED));
    EXPECT_TRUE(GroupObj->CountRollVote(Warrior->GetGUID(), Corpse->GetGUID(), ROLL_GREED));
    EXPECT_FALSE(GroupObj->CountRollVote(Warrior->GetGUID(), Corpse->GetGUID(), ROLL_GREED));

    EXPECT_EQ(GroupObj->GetRolls()[0]->totalNeed, 1u);
    EXPECT_EQ(GroupObj->GetRolls()[0]->totalGreed, 0u);
    EXPECT_EQ(GroupObj->GetRolls()[1]->totalGreed, 1u);
}

TEST_P(LootRollStartMethodTest, QuestItemRollStartsWithThePlayersOwnSlot)
{
    AddQuestLootListedDifferently();
    GroupObj->StartRolls(GetParam(), Corpse);
    EXPECT_EQ(SentSlots(SMSG_LOOT_START_ROLL), std::vector<uint32>{ 0u });

    LootRollStartCapture::Packets.clear();
    GroupObj->SendPendingRollsToPlayer(Warrior, Warrior->GetMap());
    EXPECT_EQ(SentSlots(SMSG_LOOT_START_ROLL), std::vector<uint32>{ 0u });

    SendVote(Warrior, 0, ROLL_GREED);

    ASSERT_EQ(GroupObj->GetRolls().size(), 2u);
    EXPECT_EQ(GroupObj->GetRolls()[0]->totalGreed, 0u);
    EXPECT_EQ(GroupObj->GetRolls()[1]->totalGreed, 1u);
}

TEST_P(LootRollStartMethodTest, QuestItemRollEndsWithThePlayersOwnSlot)
{
    AddQuestLootListedDifferently();
    GroupObj->StartRolls(GetParam(), Corpse);

    SendVote(Priest, 0, ROLL_PASS);
    // Not slot 0, which the other item has in the Warrior's window
    EXPECT_EQ(SentSlots(SMSG_LOOT_ALL_PASSED), std::vector<uint32>{ 1u });

    SendVote(Priest, 1, ROLL_PASS);
    SendVote(Warrior, 0, ROLL_GREED);
    EXPECT_EQ(SentSlots(SMSG_LOOT_ROLL_WON), std::vector<uint32>{ 0u });
    EXPECT_EQ(SentSlots(SMSG_LOOT_REMOVED), std::vector<uint32>{ 0u });
    EXPECT_EQ(Warrior->GetItemCount(TEST_ITEM_ID), 1u);
}

TEST_P(LootRollStartMethodTest, QuestItemStaysInTheLootUntilItsRollHasEnded)
{
    AddLoot(TEST_ITEM_ID, true);
    Corpse->loot.FillNotNormalLootFor(Warrior, Corpse);
    GroupObj->StartRolls(GetParam(), Corpse);
    ASSERT_EQ(GroupObj->GetRolls().size(), 1u);

    InventoryResult result = EQUIP_ERR_OK;
    EXPECT_EQ(Warrior->StoreLootItem(0, &Corpse->loot, result), nullptr);
    EXPECT_FALSE(Corpse->loot.quest_items[0].is_looted);
    EXPECT_EQ(Warrior->GetItemCount(TEST_ITEM_ID), 0u);

    SendVote(Warrior, 0, ROLL_PASS);
    SendVote(Priest, 0, ROLL_PASS);

    EXPECT_NE(Warrior->StoreLootItem(0, &Corpse->loot, result), nullptr);
    EXPECT_EQ(Warrior->GetItemCount(TEST_ITEM_ID), 1u);
}

TEST_P(LootRollStartMethodTest, RollEndsOnceEverybodyButThePassOnLootPlayerVoted)
{
    AddLoot(TEST_ITEM_ID);
    Priest->SetPassOnGroupLoot(true);
    GroupObj->StartRolls(GetParam(), Corpse);
    ASSERT_EQ(GroupObj->GetRolls().size(), 1u);

    GroupObj->CountRollVote(Warrior->GetGUID(), GroupObj->GetRolls()[0]->itemGUID, ROLL_GREED);

    EXPECT_TRUE(GroupObj->GetRolls().empty());
    EXPECT_EQ(Sent(SMSG_LOOT_ROLL_WON).size(), 1u);
}

TEST_P(LootRollStartMethodTest, RollStaysOpenWhenThePassOnLootPlayerLeaves)
{
    AddLoot(TEST_ITEM_ID);
    Priest->SetPassOnGroupLoot(true);
    GroupObj->StartRolls(GetParam(), Corpse);
    ASSERT_EQ(GroupObj->GetRolls().size(), 1u);

    GroupObj->RemovePlayerFromRolls(Priest->GetGUID());

    ASSERT_EQ(GroupObj->GetRolls().size(), 1u);
    EXPECT_TRUE(Corpse->loot.items[0].is_blocked);
}

TEST_P(LootRollStartMethodTest, AutoPassFlagIsSetOnlyForAnItemThePlayerCannotLoot)
{
    AddLoot(TEST_HORDE_ITEM_ID);
    AddLoot(TEST_ITEM_ID);
    Warrior->SetPassOnGroupLoot(true);
    GroupObj->StartRolls(GetParam(), Corpse);

    std::vector<RollPacket> const passes = Sent(SMSG_LOOT_ROLL);
    ASSERT_EQ(passes.size(), 3u);
    for (RollPacket const& pass : passes)
        EXPECT_EQ(pass.AutoPass, pass.Slot == 0) << "slot " << pass.Slot;
}

TEST_P(LootRollStartMethodTest, ItemEverybodyPassesIsFreeAtOnce)
{
    AddLoot(TEST_ITEM_ID);
    AddLoot(TEST_HORDE_ITEM_ID, true);
    Warrior->SetPassOnGroupLoot(true);
    Priest->SetPassOnGroupLoot(true);
    GroupObj->StartRolls(GetParam(), Corpse);

    EXPECT_TRUE(GroupObj->GetRolls().empty());
    EXPECT_FALSE(Corpse->loot.items[0].is_blocked);
    EXPECT_FALSE(Corpse->loot.quest_items[0].is_blocked);
    EXPECT_TRUE(Sent(SMSG_LOOT_START_ROLL).empty());

    std::vector<RollPacket> const allPassed = Sent(SMSG_LOOT_ALL_PASSED);
    ASSERT_EQ(allPassed.size(), 2u);
    EXPECT_EQ(allPassed[0].Slot, 0u);
    EXPECT_EQ(allPassed[1].Slot, 1u);
}

TEST_P(LootRollStartMethodTest, PassOnLootAppliesToQuestItemsFollowingLootRules)
{
    AddLoot(TEST_ITEM_ID, true);
    Warrior->SetPassOnGroupLoot(true);
    GroupObj->StartRolls(GetParam(), Corpse);

    ASSERT_EQ(GroupObj->GetRolls().size(), 1u);
    EXPECT_EQ(GroupObj->GetRolls()[0]->playerVote.at(Warrior->GetGUID()), PASS);
    EXPECT_EQ(GroupObj->GetRolls()[0]->totalPass, 1u);
    EXPECT_TRUE(Sent(SMSG_LOOT_START_ROLL).empty());

    std::vector<RollPacket> const passes = Sent(SMSG_LOOT_ROLL);
    ASSERT_EQ(passes.size(), 1u);
    EXPECT_EQ(passes[0].PlayerGuid, Warrior->GetGUID());
    EXPECT_FALSE(passes[0].AutoPass);

    SendVote(Priest, 0, ROLL_GREED);
    EXPECT_TRUE(GroupObj->GetRolls().empty());
    EXPECT_EQ(Sent(SMSG_LOOT_ROLL_WON).size(), 1u);
}

TEST_P(LootRollStartMethodTest, NoRollForAQuestItemWithoutASlotInTheLootWindow)
{
    for (uint32 i = 0; i < MAX_NR_LOOT_ITEMS; ++i)
        AddLoot(TEST_ITEM_ID);

    for (LootItem& item : Corpse->loot.items)
        item.is_looted = true;

    AddLoot(TEST_ITEM_ID, true);
    GroupObj->StartRolls(GetParam(), Corpse);

    EXPECT_TRUE(GroupObj->GetRolls().empty());
    EXPECT_TRUE(LootRollStartCapture::Packets.empty());
}

TEST_P(LootRollStartMethodTest, DisenchantFollowsTheEnchantingSkillOfTheGroup)
{
    Priest->SetSkill(SKILL_ENCHANTING, 3, 225, 225);
    EXPECT_TRUE(IsDisenchantOffered(GetParam(), TEST_DISENCHANT_225_ID));
}

TEST_P(LootRollStartMethodTest, DisenchantFollowsASkillUpInTheGroup)
{
    Priest->SetSkill(SKILL_ENCHANTING, 3, 224, 225);
    ASSERT_TRUE(Priest->UpdateSkill(SKILL_ENCHANTING, 1));
    EXPECT_TRUE(IsDisenchantOffered(GetParam(), TEST_DISENCHANT_225_ID));
}

TEST_P(LootRollStartMethodTest, DisenchantCountsTheEnchantingBonus)
{
    Priest->SetSkill(SKILL_ENCHANTING, 3, 215, 225);
    Priest->ModifySkillBonus(SKILL_ENCHANTING, 10, true);
    EXPECT_TRUE(IsDisenchantOffered(GetParam(), TEST_DISENCHANT_225_ID));
}

TEST_P(LootRollStartMethodTest, DisenchantWithoutRequiredSkillStillNeedsAnEnchanter)
{
    EXPECT_FALSE(IsDisenchantOffered(GetParam(), TEST_DISENCHANT_0_ID));
}

TEST_F(LootRollStartTest, NeedBeforeGreedOutsideTheDungeonFinderOffersNeedForSuitableGearOnly)
{
    for (uint32 itemId : { TEST_CLOTH_ID, TEST_PLATE_ID, TEST_SPELL_POWER_PLATE_ID, TEST_SHIELD_ID,
                           TEST_WEAPON_WITHOUT_SKILL_ID })
        AddLoot(itemId);

    GroupObj->StartRolls(NEED_BEFORE_GREED, Corpse);

    std::vector<Roll const*> const rolls = GroupObj->GetRolls();
    ASSERT_EQ(rolls.size(), 5u);
    std::vector<bool> const warriorCanNeed = { false, true, false, true, true };
    std::vector<bool> const priestCanNeed = { true, false, false, false, true };
    std::vector<RollPacket> const started = Sent(SMSG_LOOT_START_ROLL);
    ASSERT_EQ(started.size(), 5u);
    for (std::size_t i = 0; i < rolls.size(); ++i)
    {
        EXPECT_EQ(rolls[i]->IsVoteAllowed(Warrior->GetGUID(), ROLL_NEED), warriorCanNeed[i]) << "slot " << i;
        EXPECT_EQ(rolls[i]->IsVoteAllowed(Priest->GetGUID(), ROLL_NEED), priestCanNeed[i]) << "slot " << i;
        EXPECT_EQ((started[i].VoteMask & ROLL_FLAG_TYPE_NEED) != 0, warriorCanNeed[i]) << "slot " << i;
        EXPECT_NE(started[i].VoteMask & ROLL_FLAG_TYPE_GREED, 0) << "slot " << i;
    }
}

TEST_F(LootRollStartTest, NeedBeforeGreedSkipsMembersOutsideAllowedLooters)
{
    Corpse->AddAllowedLooter(Warrior->GetGUID());
    AddLoot(TEST_ITEM_ID);
    AddLoot(TEST_ITEM_ID, true);

    LootRollStartCapture::Start(Priest->GetSession());
    GroupObj->StartRolls(NEED_BEFORE_GREED, Corpse);

    std::vector<Roll const*> const rolls = GroupObj->GetRolls();
    ASSERT_EQ(rolls.size(), 2u);
    for (Roll const* roll : rolls)
    {
        EXPECT_EQ(roll->totalPlayersRolling, 1u);
        EXPECT_TRUE(roll->playerVote.contains(Warrior->GetGUID()));
        EXPECT_FALSE(roll->playerVote.contains(Priest->GetGUID()));
    }

    EXPECT_TRUE(Sent(SMSG_LOOT_START_ROLL).empty());
}

TEST_F(LootRollStartTest, NeedBeforeGreedSkipsMembersWithPendingBind)
{
    Priest->SetPendingBind(1, 60000);
    AddLoot(TEST_ITEM_ID);
    AddLoot(TEST_ITEM_ID, true);

    LootRollStartCapture::Start(Priest->GetSession());
    GroupObj->StartRolls(NEED_BEFORE_GREED, Corpse);

    std::vector<Roll const*> const rolls = GroupObj->GetRolls();
    ASSERT_EQ(rolls.size(), 2u);
    for (Roll const* roll : rolls)
    {
        EXPECT_EQ(roll->totalPlayersRolling, 1u);
        EXPECT_TRUE(roll->playerVote.contains(Warrior->GetGUID()));
        EXPECT_FALSE(roll->playerVote.contains(Priest->GetGUID()));
    }

    EXPECT_TRUE(Sent(SMSG_LOOT_START_ROLL).empty());
}

TEST_F(LootRollStartTest, NeedBeforeGreedIncludesAllowedLooterOutOfRangeForQuestItem)
{
    Corpse->AddAllowedLooter(Warrior->GetGUID());
    Corpse->AddAllowedLooter(Priest->GetGUID());
    Priest->Relocate(100.0f, 0.0f, 0.0f, 0.0f);
    AddLoot(TEST_ITEM_ID, true);

    LootRollStartCapture::Start(Priest->GetSession());
    GroupObj->StartRolls(NEED_BEFORE_GREED, Corpse);

    std::vector<Roll const*> const rolls = GroupObj->GetRolls();
    ASSERT_EQ(rolls.size(), 1u);
    EXPECT_EQ(rolls[0]->totalPlayersRolling, 2u);
    EXPECT_TRUE(rolls[0]->playerVote.contains(Warrior->GetGUID()));
    EXPECT_TRUE(rolls[0]->playerVote.contains(Priest->GetGUID()));
    EXPECT_EQ(Sent(SMSG_LOOT_START_ROLL).size(), 1u);
}
