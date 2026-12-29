/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "ByteBuffer.h"
#include "CreatureData.h"
#include "DBCStores.h"
#include "Group.h"
#include "IntegrationTestFixture.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "Trainer.h"
#include "Unit.h"
#include "UpdateData.h"
#include "UpdateFieldFlags.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <cstring>
#include <memory>
#include <unordered_map>
#include <vector>

namespace
{
constexpr uint32 TEST_FACTION_ALLIANCE = 90501;
constexpr uint32 TEST_FACTION_HORDE    = 90502;
constexpr uint32 TEST_EMPATHY_SPELL_1  = 90511;
constexpr uint32 TEST_EMPATHY_SPELL_2  = 90512;
constexpr uint32 TEST_PROFESSION_SPELL = 90513;
constexpr uint32 TEST_CLASS_TRAINER_ENTRY = 95610;
constexpr uint32 TEST_CLASS_TRAINER_ID    = 95611;
constexpr uint32 TEST_PROF_TRAINER_ENTRY  = 95620;
constexpr uint32 TEST_PROF_TRAINER_ID     = 95621;

class BeastTestCreature : public TestCreature
{
public:
    void SetCreatureTemplateForTest(CreatureTemplate const* tmpl) { m_creatureInfo = tmpl; }
};

using FieldMap = std::unordered_map<uint16, uint32>;

FieldMap ReadValuesUpdateFields(Unit* source, Player* viewer)
{
    UpdateData data;
    source->BuildValuesUpdateBlockForPlayer(&data, viewer);

    WorldPacket packet;
    EXPECT_TRUE(data.BuildPacket(packet));

    uint32 blockCount = 0;
    uint8 updateType = 0;
    ObjectGuid guid;
    uint8 maskBlocks = 0;

    packet >> blockCount;
    EXPECT_EQ(blockCount, 1u);

    packet >> updateType;
    EXPECT_EQ(updateType, static_cast<uint8>(UPDATETYPE_VALUES));

    packet >> guid.ReadAsPacked();
    EXPECT_EQ(guid, source->GetGUID());

    packet >> maskBlocks;
    std::vector<uint32> mask(maskBlocks, 0);
    for (uint8 i = 0; i < maskBlocks; ++i)
        packet >> mask[i];

    FieldMap fields;
    for (uint16 index = 0; index < static_cast<uint16>(maskBlocks) * 32; ++index)
    {
        if (mask[index >> 5] & (1u << (index & 31)))
        {
            uint32 value = 0;
            packet >> value;
            fields[index] = value;
        }
    }

    EXPECT_EQ(packet.rpos(), packet.wpos());
    return fields;
}

class UnitValuesPerViewerTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EnsureOppositeFactions();
    }

    void TearDown() override
    {
        sObjectMgr->RemoveTrainerForTest(TEST_CLASS_TRAINER_ENTRY, TEST_CLASS_TRAINER_ID);
        sObjectMgr->RemoveTrainerForTest(TEST_PROF_TRAINER_ENTRY, TEST_PROF_TRAINER_ID);

        for (TestPlayer* player : _extraPlayers)
        {
            player->SetGroup(nullptr);
            ObjectAccessor::RemoveObject<Player>(player);
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }
        _extraPlayers.clear();

        for (BeastTestCreature* creature : _extraCreatures)
        {
            creature->RemoveAllAuras();
            delete creature;
        }
        _extraCreatures.clear();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayerWithSession(ObjectGuid::LowType guidLow, std::string const& name, uint32 accountId,
        uint32 recruiterId = 0, bool isRecruiter = false, AccountTypes security = SEC_PLAYER)
    {
        auto* session = new WorldSession(accountId, std::string(name), 0, nullptr, security,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, recruiterId, isRecruiter, false, 0);
        session->InitRBACDataForTest();

        auto* player = new TestPlayer(session);
        player->ForceInitValues(guidLow);
        player->SetName(name);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();
        ObjectAccessor::AddObject<Player>(player);
        _extraPlayers.push_back(player);
        return player;
    }

    BeastTestCreature* CreateBeastCreature(ObjectGuid::LowType guidLow, uint32 entry)
    {
        auto tmpl = std::make_unique<CreatureTemplate>();
        tmpl->Entry = entry;
        tmpl->faction = TEST_FACTION_HOSTILE_TO_ALL;
        tmpl->minlevel = 80;
        tmpl->maxlevel = 80;
        tmpl->unit_class = CLASS_WARRIOR;
        tmpl->type = CREATURE_TYPE_BEAST;
        tmpl->DamageModifier = 1.0f;
        tmpl->BaseAttackTime = 2000;
        tmpl->RangeAttackTime = 2000;
        tmpl->BaseVariance = 1.0f;
        tmpl->RangeVariance = 1.0f;
        tmpl->ModHealth = 1.0f;

        auto* beast = new BeastTestCreature();
        beast->ForceInitValues(guidLow, entry);
        beast->SetCreatureTemplateForTest(tmpl.get());
        beast->SetTestMap(GetTestMap());
        beast->SetInWorld(true);
        beast->SetAlive(true);
        beast->SetPhase(1);
        beast->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
        beast->SetLevel(80);
        beast->SetMaxHealth(10000);
        beast->SetHealth(10000);
        beast->SetFloatValue(UNIT_FIELD_MINDAMAGE, 42.0f);
        beast->SetFloatValue(UNIT_FIELD_MAXDAMAGE, 84.0f);
        beast->InitializeThreatManager();

        _extraTemplates.push_back(std::move(tmpl));
        _extraCreatures.push_back(beast);
        return beast;
    }

    // The auras point to the spell until TearDown removes them
    SpellInfo* CreateEmpathySpell(uint32 id)
    {
        _spells.push_back(SpellInfoBuilder()
            .WithId(id)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_EMPATHY)
            .BuildUnique());
        return _spells.back().get();
    }

private:
    static void EnsureOppositeFactions()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;

        auto* alliance = new FactionTemplateEntry();
        std::memset(alliance, 0, sizeof(FactionTemplateEntry));
        alliance->ID = TEST_FACTION_ALLIANCE;
        alliance->faction = TEST_FACTION_ALLIANCE;
        alliance->ourMask = FACTION_MASK_PLAYER | FACTION_MASK_ALLIANCE;
        alliance->friendlyMask = FACTION_MASK_ALLIANCE;
        alliance->hostileMask = FACTION_MASK_HORDE;
        sFactionTemplateStore.SetEntry(TEST_FACTION_ALLIANCE, alliance);

        auto* horde = new FactionTemplateEntry();
        std::memset(horde, 0, sizeof(FactionTemplateEntry));
        horde->ID = TEST_FACTION_HORDE;
        horde->faction = TEST_FACTION_HORDE;
        horde->ourMask = FACTION_MASK_PLAYER | FACTION_MASK_HORDE;
        horde->friendlyMask = FACTION_MASK_HORDE;
        horde->hostileMask = FACTION_MASK_ALLIANCE;
        sFactionTemplateStore.SetEntry(TEST_FACTION_HORDE, horde);
    }

    std::vector<TestPlayer*> _extraPlayers;
    std::vector<BeastTestCreature*> _extraCreatures;
    std::vector<std::unique_ptr<CreatureTemplate>> _extraTemplates;
    std::vector<std::unique_ptr<SpellInfo>> _spells;
};
}

// cppcheck-suppress syntaxError
TEST_F(UnitValuesPerViewerTest, RafDynamicFlagOnlySentToSelfAndRafPartner)
{
    TestPlayer* recruiter = CreatePlayerWithSession(9501, "Recruiter", 9501, 0, true);
    TestPlayer* recruit = CreatePlayerWithSession(9502, "Recruit", 9502, 9501, false);
    TestPlayer* otherRecruit = CreatePlayerWithSession(9503, "OtherRecruit", 9503, 9501, false);
    TestPlayer* stranger = CreatePlayerWithSession(9504, "Stranger", 9504, 0, false);

    recruiter->SetDynamicFlag(UNIT_DYNFLAG_REFER_A_FRIEND);
    recruit->SetDynamicFlag(UNIT_DYNFLAG_REFER_A_FRIEND);

    FieldMap recruitToSelf = ReadValuesUpdateFields(recruit, recruit);
    FieldMap recruitToRecruiter = ReadValuesUpdateFields(recruit, recruiter);
    FieldMap recruitToOtherRecruit = ReadValuesUpdateFields(recruit, otherRecruit);
    FieldMap recruitToStranger = ReadValuesUpdateFields(recruit, stranger);

    EXPECT_NE(recruitToSelf.at(UNIT_DYNAMIC_FLAGS) & UNIT_DYNFLAG_REFER_A_FRIEND, 0u);
    EXPECT_NE(recruitToRecruiter.at(UNIT_DYNAMIC_FLAGS) & UNIT_DYNFLAG_REFER_A_FRIEND, 0u);
    EXPECT_EQ(recruitToOtherRecruit.at(UNIT_DYNAMIC_FLAGS) & UNIT_DYNFLAG_REFER_A_FRIEND, 0u);
    EXPECT_EQ(recruitToStranger.at(UNIT_DYNAMIC_FLAGS) & UNIT_DYNFLAG_REFER_A_FRIEND, 0u);

    FieldMap recruiterToSelf = ReadValuesUpdateFields(recruiter, recruiter);
    FieldMap recruiterToRecruit = ReadValuesUpdateFields(recruiter, recruit);
    FieldMap recruiterToStranger = ReadValuesUpdateFields(recruiter, stranger);

    EXPECT_NE(recruiterToSelf.at(UNIT_DYNAMIC_FLAGS) & UNIT_DYNFLAG_REFER_A_FRIEND, 0u);
    EXPECT_NE(recruiterToRecruit.at(UNIT_DYNAMIC_FLAGS) & UNIT_DYNFLAG_REFER_A_FRIEND, 0u);
    EXPECT_EQ(recruiterToStranger.at(UNIT_DYNAMIC_FLAGS) & UNIT_DYNFLAG_REFER_A_FRIEND, 0u);
}

TEST_F(UnitValuesPerViewerTest, SpecialInfoDynamicFlagOnlySentToEmpathyCaster)
{
    TestPlayer* hunter = CreatePlayerWithSession(9511, "Hunter", 9511);
    TestPlayer* bystander = CreatePlayerWithSession(9512, "Bystander", 9512);
    BeastTestCreature* beast = CreateBeastCreature(9513, 95130);

    SpellInfo* beastLore = CreateEmpathySpell(TEST_EMPATHY_SPELL_1);
    ASSERT_NE(hunter->AddAura(beastLore, MAX_EFFECT_MASK, beast), nullptr);
    ASSERT_TRUE(beast->HasDynamicFlag(UNIT_DYNFLAG_SPECIALINFO));

    FieldMap toHunter = ReadValuesUpdateFields(beast, hunter);
    FieldMap toBystander = ReadValuesUpdateFields(beast, bystander);

    EXPECT_NE(toHunter.at(UNIT_DYNAMIC_FLAGS) & UNIT_DYNFLAG_SPECIALINFO, 0u);
    EXPECT_TRUE(toHunter.contains(UNIT_FIELD_MINDAMAGE));

    EXPECT_EQ(toBystander.at(UNIT_DYNAMIC_FLAGS) & UNIT_DYNFLAG_SPECIALINFO, 0u);
    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_MINDAMAGE));
}

TEST_F(UnitValuesPerViewerTest, EmpathyAuraUsesBitFlagWithoutCorruptingDynamicFlags)
{
    TestPlayer* hunter1 = CreatePlayerWithSession(9521, "HunterOne", 9521);
    TestPlayer* hunter2 = CreatePlayerWithSession(9522, "HunterTwo", 9522);
    BeastTestCreature* beast = CreateBeastCreature(9523, 95230);

    SpellInfo* spell1 = CreateEmpathySpell(TEST_EMPATHY_SPELL_1);
    SpellInfo* spell2 = CreateEmpathySpell(TEST_EMPATHY_SPELL_2);

    ASSERT_NE(hunter1->AddAura(spell1, MAX_EFFECT_MASK, beast), nullptr);
    EXPECT_EQ(beast->GetDynamicFlags() & (UNIT_DYNFLAG_SPECIALINFO | UNIT_DYNFLAG_DEAD),
        static_cast<uint32>(UNIT_DYNFLAG_SPECIALINFO));

    ASSERT_NE(hunter2->AddAura(spell2, MAX_EFFECT_MASK, beast), nullptr);
    EXPECT_EQ(beast->GetDynamicFlags() & (UNIT_DYNFLAG_SPECIALINFO | UNIT_DYNFLAG_DEAD),
        static_cast<uint32>(UNIT_DYNFLAG_SPECIALINFO));

    beast->RemoveAurasDueToSpell(TEST_EMPATHY_SPELL_1);
    EXPECT_EQ(beast->GetDynamicFlags() & (UNIT_DYNFLAG_SPECIALINFO | UNIT_DYNFLAG_DEAD),
        static_cast<uint32>(UNIT_DYNFLAG_SPECIALINFO));

    beast->RemoveAurasDueToSpell(TEST_EMPATHY_SPELL_2);
    EXPECT_EQ(beast->GetDynamicFlags() & (UNIT_DYNFLAG_SPECIALINFO | UNIT_DYNFLAG_DEAD), 0u);
}

TEST_F(UnitValuesPerViewerTest, CrossFactionGroupPatchPreservesSheathPetFlagsAndShapeshiftForm)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GROUP)).WillByDefault(Return(true));

    TestPlayer* alliance = CreatePlayerWithSession(9531, "AllianceMember", 9531);
    TestPlayer* horde = CreatePlayerWithSession(9532, "HordeMember", 9532);

    alliance->SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, TEST_FACTION_ALLIANCE);
    horde->SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, TEST_FACTION_HORDE);

    Group group;
    alliance->SetGroup(&group, 0);
    horde->SetGroup(&group, 0);

    horde->SetByteValue(UNIT_FIELD_BYTES_2, 0, SHEATH_STATE_MELEE);
    horde->SetByteValue(UNIT_FIELD_BYTES_2, 1,
        UNIT_BYTE2_FLAG_PVP | UNIT_BYTE2_FLAG_FFA_PVP | UNIT_BYTE2_FLAG_SANCTUARY);
    horde->SetByteValue(UNIT_FIELD_BYTES_2, 2, 0x03);
    horde->SetByteValue(UNIT_FIELD_BYTES_2, 3, FORM_CAT);

    FieldMap toAlliance = ReadValuesUpdateFields(horde, alliance);
    ASSERT_TRUE(toAlliance.contains(UNIT_FIELD_BYTES_2));

    uint32 const patched = toAlliance.at(UNIT_FIELD_BYTES_2);
    EXPECT_EQ(patched & 0xFFu, static_cast<uint32>(SHEATH_STATE_MELEE));
    EXPECT_EQ((patched >> 8) & 0xFFu, static_cast<uint32>(UNIT_BYTE2_FLAG_SANCTUARY));
    EXPECT_EQ((patched >> 16) & 0xFFu, 0x03u);
    EXPECT_EQ((patched >> 24) & 0xFFu, static_cast<uint32>(FORM_CAT));

    // Also verify PvP bits clear cleanly when sanctuary is absent.
    horde->SetUInt32Value(UNIT_FIELD_HEALTH, 100);
    horde->SetByteValue(UNIT_FIELD_BYTES_2, 1, UNIT_BYTE2_FLAG_PVP);
    FieldMap noSanctuary = ReadValuesUpdateFields(horde, alliance);
    ASSERT_TRUE(noSanctuary.contains(UNIT_FIELD_BYTES_2));

    uint32 const patchedNoSanctuary = noSanctuary.at(UNIT_FIELD_BYTES_2);
    EXPECT_EQ(patchedNoSanctuary & 0xFFu, static_cast<uint32>(SHEATH_STATE_MELEE));
    EXPECT_EQ((patchedNoSanctuary >> 8) & 0xFFu, 0u);
    EXPECT_EQ((patchedNoSanctuary >> 16) & 0xFFu, 0x03u);
    EXPECT_EQ((patchedNoSanctuary >> 24) & 0xFFu, static_cast<uint32>(FORM_CAT));
}

TEST_F(UnitValuesPerViewerTest, ForcedFieldNotifyBypassesStaleValuesUpdateCache)
{
    TestPlayer* memberA = CreatePlayerWithSession(9541, "MemberA", 9541);
    TestPlayer* memberB = CreatePlayerWithSession(9542, "MemberB", 9542);
    TestPlayer* memberC = CreatePlayerWithSession(9543, "MemberC", 9543);

    Group group;
    memberB->SetGroup(&group, 0);
    memberC->SetGroup(&group, 0);

    // Quest is already in B's log from an earlier tick.
    memberB->SetUInt32Value(PLAYER_QUEST_LOG_1_1, 12345);
    memberB->ClearUpdateMask(false);

    // Tick N: B changes an unrelated field and broadcasts to party member C, populating the values cache.
    memberB->SetUInt32Value(UNIT_FIELD_POWER1, 500);
    FieldMap tickN = ReadValuesUpdateFields(memberB, memberC);
    EXPECT_TRUE(tickN.contains(UNIT_FIELD_POWER1));
    EXPECT_FALSE(tickN.contains(PLAYER_QUEST_LOG_1_1));
    memberB->ClearUpdateMask(false);

    // Tick N+1 (before Unit::Update): A joins B's group and Group::AddMember forces UF_FLAG_PARTY_MEMBER fields.
    memberA->SetGroup(&group, 0);
    memberB->SetFieldNotifyFlag(UF_FLAG_PARTY_MEMBER);
    FieldMap onJoin = ReadValuesUpdateFields(memberB, memberA);
    memberB->RemoveFieldNotifyFlag(UF_FLAG_PARTY_MEMBER);

    ASSERT_TRUE(onJoin.contains(PLAYER_QUEST_LOG_1_1));
    EXPECT_EQ(onJoin.at(PLAYER_QUEST_LOG_1_1), 12345u);
}

TEST_F(UnitValuesPerViewerTest, ForcedFieldNotifyDoesNotPoisonValuesUpdateCache)
{
    TestPlayer* gm = CreatePlayerWithSession(9551, "GmViewer", 9551, 0, false, SEC_GAMEMASTER);
    TestPlayer* viewer = CreatePlayerWithSession(9552, "NormalViewer", 9552);
    BeastTestCreature* creature = CreateBeastCreature(9553, 95530);
    creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    creature->ClearUpdateMask(false);

    // Forced UF_FLAG_PUBLIC send (as in Player::UpdateTriggerVisibility) with empty cache.
    creature->SetFieldNotifyFlag(UF_FLAG_PUBLIC);
    FieldMap forcedToGm = ReadValuesUpdateFields(creature, gm);
    creature->RemoveFieldNotifyFlag(UF_FLAG_PUBLIC);
    ASSERT_TRUE(forcedToGm.contains(UNIT_FIELD_FLAGS));

    // Subsequent normal update before Unit::Update must reflect the newly changed field, not the forced buffer.
    creature->SetUInt32Value(UNIT_FIELD_POWER1, 250);
    FieldMap normalToViewer = ReadValuesUpdateFields(creature, viewer);

    ASSERT_TRUE(normalToViewer.contains(UNIT_FIELD_POWER1));
    EXPECT_EQ(normalToViewer.at(UNIT_FIELD_POWER1), 250u);
    EXPECT_FALSE(normalToViewer.contains(UNIT_FIELD_LEVEL));
}

TEST_F(UnitValuesPerViewerTest, UnavailableClassTrainerClearsMinimapTrackingFlags)
{
    TestPlayer* warrior = CreatePlayerWithSession(9561, "WarriorViewer", 9561);
    TestPlayer* mage = CreatePlayerWithSession(9562, "MageViewer", 9562);
    warrior->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    mage->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);

    sObjectMgr->AddTrainerForTest(TEST_CLASS_TRAINER_ENTRY, TEST_CLASS_TRAINER_ID, Trainer::Type::Class, CLASS_MAGE);

    BeastTestCreature* trainer = CreateBeastCreature(9563, TEST_CLASS_TRAINER_ENTRY);
    trainer->SetEntry(TEST_CLASS_TRAINER_ENTRY);
    trainer->ReplaceAllNpcFlags(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_TRAINER_CLASS);

    // Populate the values update cache with an ineligible viewer first, then check an eligible viewer.
    FieldMap toWarrior = ReadValuesUpdateFields(trainer, warrior);
    ASSERT_TRUE(toWarrior.contains(UNIT_NPC_FLAGS));
    EXPECT_EQ(toWarrior.at(UNIT_NPC_FLAGS), static_cast<uint32>(UNIT_NPC_FLAG_GOSSIP));

    FieldMap toMage = ReadValuesUpdateFields(trainer, mage);
    ASSERT_TRUE(toMage.contains(UNIT_NPC_FLAGS));
    EXPECT_EQ(toMage.at(UNIT_NPC_FLAGS),
        static_cast<uint32>(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_TRAINER_CLASS));
}

TEST_F(UnitValuesPerViewerTest, UnavailableProfessionTrainerClearsAndRestoresMinimapTrackingFlags)
{
    TestPlayer* viewer = CreatePlayerWithSession(9564, "ProfessionViewer", 9564);

    sObjectMgr->AddTrainerForTest(TEST_PROF_TRAINER_ENTRY, TEST_PROF_TRAINER_ID,
        Trainer::Type::Tradeskill, TEST_PROFESSION_SPELL);

    BeastTestCreature* trainer = CreateBeastCreature(9565, TEST_PROF_TRAINER_ENTRY);
    trainer->SetEntry(TEST_PROF_TRAINER_ENTRY);
    trainer->ReplaceAllNpcFlags(UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_TRAINER_PROFESSION);

    FieldMap beforeLearn = ReadValuesUpdateFields(trainer, viewer);
    ASSERT_TRUE(beforeLearn.contains(UNIT_NPC_FLAGS));
    EXPECT_EQ(beforeLearn.at(UNIT_NPC_FLAGS), 0u);

    auto* learnedSpell = new PlayerSpell{ PLAYERSPELL_UNCHANGED, true, SPEC_MASK_ALL };
    viewer->GetSpellMap()[TEST_PROFESSION_SPELL] = learnedSpell;

    FieldMap afterLearn = ReadValuesUpdateFields(trainer, viewer);
    ASSERT_TRUE(afterLearn.contains(UNIT_NPC_FLAGS));
    EXPECT_EQ(afterLearn.at(UNIT_NPC_FLAGS),
        static_cast<uint32>(UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_TRAINER_PROFESSION));

    viewer->GetSpellMap().erase(TEST_PROFESSION_SPELL);
    delete learnedSpell;
}
