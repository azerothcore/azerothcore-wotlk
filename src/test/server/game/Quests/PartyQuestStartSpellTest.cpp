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
#include "DBCStructure.h"
#include "Field.h"
#include "Group.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "ScriptDefines/PlayerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr uint32 PARTY_QUEST_ID = 99171;
constexpr uint32 NO_OBJECTIVE_PARTY_QUEST_ID = 99172;
constexpr uint32 FILLER_QUEST_ID = 99173;
constexpr uint32 START_SPELL_ID = 99171;
constexpr uint32 NPC_ENTRY = 900917;

class TestPartyQuest : public Quest
{
public:
    TestPartyQuest(uint32 id, uint32 flags, uint32 specialFlags, uint32 sourceSpellId) : Quest(EmptyFields().data())
    {
        Id = id;
        Method = 2;
        Flags = flags;
        SpecialFlags = specialFlags;
        SourceSpellid = sourceSpellId;
    }

private:
    static std::vector<::Field>& EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields;
    }
};

struct RecordedCast
{
    ObjectGuid Caster;
    uint32 SpellId;
    bool Triggered;
    QuestStatus StatusAtCast;
};

class PartyStartSpellCapture : public PlayerScript
{
public:
    PartyStartSpellCapture() : PlayerScript("PartyStartSpellCapture", { PLAYERHOOK_ON_SPELL_CAST }) { }

    void OnPlayerSpellCast(Player* player, Spell* spell, bool /*skipCheck*/) override
    {
        if (!Capturing)
            return;

        Casts.push_back(RecordedCast{
            player->GetGUID(),
            spell->GetSpellInfo()->Id,
            spell->IsTriggered(),
            player->GetQuestStatus(TrackedQuestId)
        });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new PartyStartSpellCapture();
    }

    inline static PartyStartSpellCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static uint32 TrackedQuestId = PARTY_QUEST_ID;
    inline static std::vector<RecordedCast> Casts;
};

class PartyQuestStartSpellTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        PartyStartSpellCapture::EnsureRegistered();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        _duration.Duration[0] = 60000;
        _duration.Duration[1] = 0;
        _duration.Duration[2] = 60000;
        _range.RangeMax[0] = _range.RangeMax[1] = 40.0f;

        std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
            .WithId(START_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .BuildUnique();
        spellInfo->DurationEntry = &_duration;
        spellInfo->RangeEntry = &_range;
        sSpellMgr->SetSpellInfoForTest(START_SPELL_ID, spellInfo.release());

        AddTestQuest(PARTY_QUEST_ID, QUEST_FLAGS_PARTY_ACCEPT, QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT,
            START_SPELL_ID);
        AddTestQuest(NO_OBJECTIVE_PARTY_QUEST_ID, QUEST_FLAGS_PARTY_ACCEPT, 0, START_SPELL_ID);

        Npc = CreateTestCreature(9179, NPC_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Npc->SetEntry(NPC_ENTRY);
        Npc->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        Npc->AIM_Initialize(new NullCreatureAI(Npc));
        GetTestMap()->GetObjectsStore().Insert<Creature>(Npc->GetGUID(), Npc);
        sObjectMgr->GetCreatureQuestRelationMap()->insert({ NPC_ENTRY, PARTY_QUEST_ID });
        sObjectMgr->GetCreatureQuestRelationMap()->insert({ NPC_ENTRY, NO_OBJECTIVE_PARTY_QUEST_ID });

        PartyStartSpellCapture::TrackedQuestId = PARTY_QUEST_ID;
        PartyStartSpellCapture::Casts.clear();
        PartyStartSpellCapture::Capturing = true;
    }

    void TearDown() override
    {
        PartyStartSpellCapture::Capturing = false;
        PartyStartSpellCapture::Casts.clear();

        for (TestPlayer* player : Players)
        {
            player->InterruptNonMeleeSpells(true);
            player->m_Events.KillAllEvents(true);
            player->RemoveAllAuras();
            ObjectAccessor::RemoveObject<Player>(player);
        }
        Players.clear();

        if (Npc)
            GetTestMap()->GetObjectsStore().Remove<Creature>(Npc->GetGUID());

        sObjectMgr->GetCreatureQuestRelationMap()->erase(NPC_ENTRY);
        for (auto const& quest : Quests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());
        Quests.clear();

        sSpellMgr->SetSpellInfoForTest(START_SPELL_ID, nullptr);

        IntegrationTestFixture::TearDown();
    }

    void AddTestQuest(uint32 id, uint32 flags, uint32 specialFlags, uint32 sourceSpellId)
    {
        Quests.push_back(std::make_unique<TestPartyQuest>(id, flags, specialFlags, sourceSpellId));
        sObjectMgr->AddQuestTemplateForTest(Quests.back().get());
    }

    TestPlayer* CreateQuestPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetPhaseMask(1, false);
        player->SetLevel(80);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        ObjectAccessor::AddObject<Player>(player);
        Players.push_back(player);
        return player;
    }

    static void AcceptQuest(Player* player, ObjectGuid questGiver, uint32 questId)
    {
        WorldPacket packet(CMSG_QUESTGIVER_ACCEPT_QUEST, 16);
        packet << questGiver << questId << uint32(0);
        player->GetSession()->HandleQuestgiverAcceptQuestOpcode(packet);
    }

    static void ConfirmAccept(Player* player, uint32 questId)
    {
        WorldPacket data(CMSG_QUEST_CONFIRM_ACCEPT, 4);
        data << questId;
        WorldPackets::Quest::QuestConfirmAcceptClient packet(std::move(data));
        packet.Read();
        player->GetSession()->HandleQuestConfirmAccept(packet);
    }

    std::vector<std::unique_ptr<TestPartyQuest>> Quests;
    std::vector<TestPlayer*> Players;
    TestCreature* Npc = nullptr;

private:
    SpellDurationEntry _duration{};
    SpellRangeEntry _range{};
};
}

TEST_F(PartyQuestStartSpellTest, ConfirmAcceptCastsStartSpellOnceOnMember)
{
    Group group;
    TestPlayer* starter = CreateQuestPlayer(9171, "PartyStarter");
    TestPlayer* member = CreateQuestPlayer(9172, "PartyMember");
    starter->SetGroup(&group, 0);
    member->SetGroup(&group, 0);

    AcceptQuest(starter, Npc->GetGUID(), PARTY_QUEST_ID);
    ASSERT_EQ(starter->GetQuestStatus(PARTY_QUEST_ID), QUEST_STATUS_INCOMPLETE);
    ASSERT_TRUE(starter->HasAura(START_SPELL_ID));
    ASSERT_EQ(PartyStartSpellCapture::Casts.size(), 1u);
    ASSERT_EQ(member->GetQuestOfferer(PARTY_QUEST_ID), starter->GetGUID());

    PartyStartSpellCapture::Casts.clear();
    ConfirmAccept(member, PARTY_QUEST_ID);

    EXPECT_EQ(member->GetQuestStatus(PARTY_QUEST_ID), QUEST_STATUS_INCOMPLETE);
    ASSERT_EQ(PartyStartSpellCapture::Casts.size(), 1u);
    EXPECT_EQ(PartyStartSpellCapture::Casts[0].Caster, member->GetGUID());
    EXPECT_EQ(PartyStartSpellCapture::Casts[0].SpellId, START_SPELL_ID);
    EXPECT_TRUE(PartyStartSpellCapture::Casts[0].Triggered);
    EXPECT_EQ(PartyStartSpellCapture::Casts[0].StatusAtCast, QUEST_STATUS_INCOMPLETE);

    Aura const* aura = member->GetAura(START_SPELL_ID);
    ASSERT_NE(aura, nullptr);
    EXPECT_EQ(aura->GetCasterGUID(), member->GetGUID());
}

TEST_F(PartyQuestStartSpellTest, ConfirmAcceptCastsStartSpellOnlyWhenQuestIsAdded)
{
    Group group;
    TestPlayer* starter = CreateQuestPlayer(9173, "PartyStarter");
    TestPlayer* fullLog = CreateQuestPlayer(9174, "FullQuestLog");
    TestPlayer* accepted = CreateQuestPlayer(9175, "AcceptedMember");
    starter->SetGroup(&group, 0);
    fullLog->SetGroup(&group, 0);
    accepted->SetGroup(&group, 0);

    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
        fullLog->SetQuestSlot(slot, FILLER_QUEST_ID);

    AcceptQuest(starter, Npc->GetGUID(), PARTY_QUEST_ID);
    ASSERT_EQ(fullLog->GetQuestOfferer(PARTY_QUEST_ID), starter->GetGUID());
    ASSERT_EQ(accepted->GetQuestOfferer(PARTY_QUEST_ID), starter->GetGUID());

    PartyStartSpellCapture::Casts.clear();
    ConfirmAccept(fullLog, PARTY_QUEST_ID);
    ConfirmAccept(accepted, PARTY_QUEST_ID);

    EXPECT_EQ(fullLog->GetQuestStatus(PARTY_QUEST_ID), QUEST_STATUS_NONE);
    EXPECT_FALSE(fullLog->HasAura(START_SPELL_ID));

    EXPECT_EQ(accepted->GetQuestStatus(PARTY_QUEST_ID), QUEST_STATUS_INCOMPLETE);
    EXPECT_TRUE(accepted->HasAura(START_SPELL_ID));
    ASSERT_EQ(PartyStartSpellCapture::Casts.size(), 1u);
    EXPECT_EQ(PartyStartSpellCapture::Casts[0].Caster, accepted->GetGUID());
    EXPECT_EQ(PartyStartSpellCapture::Casts[0].SpellId, START_SPELL_ID);
    EXPECT_TRUE(PartyStartSpellCapture::Casts[0].Triggered);
}

TEST_F(PartyQuestStartSpellTest, ConfirmAcceptCastsStartSpellForQuestWithoutObjectives)
{
    Group group;
    TestPlayer* starter = CreateQuestPlayer(9176, "PartyStarter");
    TestPlayer* member = CreateQuestPlayer(9177, "PartyMember");
    starter->SetGroup(&group, 0);
    member->SetGroup(&group, 0);
    PartyStartSpellCapture::TrackedQuestId = NO_OBJECTIVE_PARTY_QUEST_ID;

    AcceptQuest(starter, Npc->GetGUID(), NO_OBJECTIVE_PARTY_QUEST_ID);
    ASSERT_EQ(starter->GetQuestStatus(NO_OBJECTIVE_PARTY_QUEST_ID), QUEST_STATUS_COMPLETE);
    ASSERT_TRUE(starter->HasAura(START_SPELL_ID));

    PartyStartSpellCapture::Casts.clear();
    ConfirmAccept(member, NO_OBJECTIVE_PARTY_QUEST_ID);

    EXPECT_EQ(member->GetQuestStatus(NO_OBJECTIVE_PARTY_QUEST_ID), QUEST_STATUS_COMPLETE);
    EXPECT_TRUE(member->HasAura(START_SPELL_ID));
    ASSERT_EQ(PartyStartSpellCapture::Casts.size(), 1u);
    EXPECT_EQ(PartyStartSpellCapture::Casts[0].Caster, member->GetGUID());
    EXPECT_EQ(PartyStartSpellCapture::Casts[0].SpellId, START_SPELL_ID);
    EXPECT_TRUE(PartyStartSpellCapture::Casts[0].Triggered);
    EXPECT_EQ(PartyStartSpellCapture::Casts[0].StatusAtCast, QUEST_STATUS_COMPLETE);
}
