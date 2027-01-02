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
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PassiveAI.h"
#include "ScriptDefines/ServerScript.h"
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
#include "IntegrationTestFixture.h"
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

    uint32 GetUpdateFieldDataForTest(Player const* target) const
    {
        uint32* flags = nullptr;
        return GetUpdateFieldData(target, flags);
    }

    void BuildValuesUpdateForTest(uint8 updateType, ByteBuffer* data, Player* target)
    {
        BuildValuesUpdate(updateType, data, target);
    }
};

class UpdateObjectCapture : public ServerScript
{
public:
    UpdateObjectCapture() : ServerScript("UpdateObjectCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Capturing && session == TargetSession && packet.GetOpcode() == SMSG_UPDATE_OBJECT)
            Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new UpdateObjectCapture();
    }

    inline static UpdateObjectCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static WorldSession* TargetSession = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

using FieldMap = std::unordered_map<uint16, uint32>;

FieldMap ReadRawValuesFields(ByteBuffer& buf)
{
    uint8 maskBlocks = 0;
    buf >> maskBlocks;

    std::vector<uint32> mask(maskBlocks, 0);
    for (uint8 i = 0; i < maskBlocks; ++i)
        buf >> mask[i];

    FieldMap fields;
    for (uint16 index = 0; index < static_cast<uint16>(maskBlocks) * 32; ++index)
    {
        if (mask[index >> 5] & (1u << (index & 31)))
        {
            uint32 value = 0;
            buf >> value;
            fields[index] = value;
        }
    }

    EXPECT_EQ(buf.rpos(), buf.wpos());
    return fields;
}

FieldMap ReadValuesUpdatePacketFields(WorldPacket& packet, ObjectGuid expectedGuid)
{
    uint32 blockCount = 0;
    uint8 updateType = 0;
    ObjectGuid guid;

    packet >> blockCount;
    EXPECT_EQ(blockCount, 1u);

    packet >> updateType;
    EXPECT_EQ(updateType, static_cast<uint8>(UPDATETYPE_VALUES));

    packet >> guid.ReadAsPacked();
    EXPECT_EQ(guid, expectedGuid);

    return ReadRawValuesFields(packet);
}

FieldMap ReadValuesUpdateFields(Unit* source, Player* viewer)
{
    UpdateData data;
    source->BuildValuesUpdateBlockForPlayer(&data, viewer);

    WorldPacket packet;
    EXPECT_TRUE(data.BuildPacket(packet));

    return ReadValuesUpdatePacketFields(packet, source->GetGUID());
}

FieldMap ReadCreateValuesFields(BeastTestCreature* source, Player* viewer)
{
    ByteBuffer buf;
    source->BuildValuesUpdateForTest(UPDATETYPE_CREATE_OBJECT, &buf, viewer);
    return ReadRawValuesFields(buf);
}

class UnitValuesPerViewerTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        EnsureOppositeFactions();
    }

    void TearDown() override
    {
        sObjectMgr->RemoveTrainerForTest(TEST_CLASS_TRAINER_ENTRY, TEST_CLASS_TRAINER_ID);
        sObjectMgr->RemoveTrainerForTest(TEST_PROF_TRAINER_ENTRY, TEST_PROF_TRAINER_ID);

        for (BeastTestCreature* creature : _extraCreatures)
        {
            if (creature->HasUnitState(UNIT_STATE_CHARMED))
                creature->RemoveCharmedBy(nullptr);

            creature->AttackStop();
            creature->GetCombatManager().EndAllCombat();
            creature->GetObjectVisibilityContainer().CleanVisibilityReferences();
            creature->RemoveAllAuras();
            delete creature;
        }
        _extraCreatures.clear();

        for (TestPlayer* player : _extraPlayers)
        {
            player->GetCombatManager().EndAllCombat();
            player->GetObjectVisibilityContainer().CleanVisibilityReferences();
            player->SetGroup(nullptr);
            ObjectAccessor::RemoveObject<Player>(player);
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }
        _extraPlayers.clear();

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

TEST_F(UnitValuesPerViewerTest, CharmedUnitCreateBlockIncludesOwnerFieldsOnlyForCharmer)
{
    TestPlayer* charmer = CreatePlayerWithSession(9571, "Charmer", 9571);
    TestPlayer* bystander = CreatePlayerWithSession(9572, "Bystander", 9572);
    BeastTestCreature* demon = CreateBeastCreature(9573, 95730);

    demon->SetUInt32Value(UNIT_FIELD_STAT0, 110);
    demon->SetUInt32Value(UNIT_FIELD_RESISTANCES, 450);
    demon->SetUInt32Value(UNIT_FIELD_RESISTANCES + 2, 75);
    demon->SetInt32Value(UNIT_FIELD_ATTACK_POWER, 220);
    demon->SetInt32Value(UNIT_FIELD_POWER_COST_MODIFIER, -15);
    demon->SetCharmerGUID(charmer->GetGUID());

    EXPECT_NE(demon->GetUpdateFieldDataForTest(charmer) & UF_FLAG_OWNER, 0u);
    EXPECT_EQ(demon->GetUpdateFieldDataForTest(bystander) & UF_FLAG_OWNER, 0u);

    // Populate the create-block cache with a bystander first, then read as the charmer.
    FieldMap toBystander = ReadCreateValuesFields(demon, bystander);
    FieldMap toCharmer = ReadCreateValuesFields(demon, charmer);

    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_STAT0));
    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_RESISTANCES));
    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_RESISTANCES + 2));
    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_MINDAMAGE));
    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_ATTACK_POWER));
    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_POWER_COST_MODIFIER));

    ASSERT_TRUE(toCharmer.contains(UNIT_FIELD_STAT0));
    EXPECT_EQ(toCharmer.at(UNIT_FIELD_STAT0), 110u);
    ASSERT_TRUE(toCharmer.contains(UNIT_FIELD_RESISTANCES));
    EXPECT_EQ(toCharmer.at(UNIT_FIELD_RESISTANCES), 450u);
    ASSERT_TRUE(toCharmer.contains(UNIT_FIELD_RESISTANCES + 2));
    EXPECT_EQ(toCharmer.at(UNIT_FIELD_RESISTANCES + 2), 75u);
    EXPECT_TRUE(toCharmer.contains(UNIT_FIELD_MINDAMAGE));
    ASSERT_TRUE(toCharmer.contains(UNIT_FIELD_ATTACK_POWER));
    EXPECT_EQ(toCharmer.at(UNIT_FIELD_ATTACK_POWER), 220u);
    EXPECT_TRUE(toCharmer.contains(UNIT_FIELD_POWER_COST_MODIFIER));
}

TEST_F(UnitValuesPerViewerTest, CharmedUnitValuesUpdateSeparatesCharmerFromBystanderInCache)
{
    TestPlayer* charmer = CreatePlayerWithSession(9581, "Charmer", 9581);
    TestPlayer* bystander = CreatePlayerWithSession(9582, "Bystander", 9582);
    BeastTestCreature* demon = CreateBeastCreature(9583, 95830);

    demon->SetCharmerGUID(charmer->GetGUID());
    demon->ClearUpdateMask(false);

    // Populate the values-update cache with the charmer first, then verify a bystander does not receive owner fields.
    demon->SetUInt32Value(UNIT_FIELD_HEALTH, 9000);
    demon->SetUInt32Value(UNIT_FIELD_STAT0, 130);
    demon->SetInt32Value(UNIT_FIELD_ATTACK_POWER, 300);
    demon->SetUInt32Value(UNIT_FIELD_RESISTANCES, 600);

    FieldMap toCharmer = ReadValuesUpdateFields(demon, charmer);
    FieldMap toBystander = ReadValuesUpdateFields(demon, bystander);

    EXPECT_TRUE(toCharmer.contains(UNIT_FIELD_HEALTH));
    ASSERT_TRUE(toCharmer.contains(UNIT_FIELD_STAT0));
    EXPECT_EQ(toCharmer.at(UNIT_FIELD_STAT0), 130u);
    ASSERT_TRUE(toCharmer.contains(UNIT_FIELD_ATTACK_POWER));
    EXPECT_EQ(toCharmer.at(UNIT_FIELD_ATTACK_POWER), 300u);
    ASSERT_TRUE(toCharmer.contains(UNIT_FIELD_RESISTANCES));
    EXPECT_EQ(toCharmer.at(UNIT_FIELD_RESISTANCES), 600u);

    EXPECT_TRUE(toBystander.contains(UNIT_FIELD_HEALTH));
    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_STAT0));
    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_ATTACK_POWER));
    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_RESISTANCES));
}

TEST_F(UnitValuesPerViewerTest, OwnedPetCharmedByEnemyKeepsOwnerFieldsForBothOwnerAndCharmer)
{
    TestPlayer* owner = CreatePlayerWithSession(9591, "PetOwner", 9591);
    TestPlayer* enemy = CreatePlayerWithSession(9592, "EnemyCharmer", 9592);
    TestPlayer* bystander = CreatePlayerWithSession(9593, "Bystander", 9593);
    BeastTestCreature* pet = CreateBeastCreature(9594, 95940);

    pet->SetOwnerGUID(owner->GetGUID());
    pet->SetCharmerGUID(enemy->GetGUID());
    pet->ClearUpdateMask(false);

    pet->SetInt32Value(UNIT_FIELD_ATTACK_POWER, 180);
    pet->SetUInt32Value(UNIT_FIELD_RESISTANCES, 320);

    FieldMap toBystander = ReadValuesUpdateFields(pet, bystander);
    FieldMap toOwner = ReadValuesUpdateFields(pet, owner);
    FieldMap toEnemy = ReadValuesUpdateFields(pet, enemy);

    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_ATTACK_POWER));
    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_RESISTANCES));

    ASSERT_TRUE(toOwner.contains(UNIT_FIELD_ATTACK_POWER));
    EXPECT_EQ(toOwner.at(UNIT_FIELD_ATTACK_POWER), 180u);
    ASSERT_TRUE(toOwner.contains(UNIT_FIELD_RESISTANCES));
    EXPECT_EQ(toOwner.at(UNIT_FIELD_RESISTANCES), 320u);

    ASSERT_TRUE(toEnemy.contains(UNIT_FIELD_ATTACK_POWER));
    EXPECT_EQ(toEnemy.at(UNIT_FIELD_ATTACK_POWER), 180u);
    ASSERT_TRUE(toEnemy.contains(UNIT_FIELD_RESISTANCES));
    EXPECT_EQ(toEnemy.at(UNIT_FIELD_RESISTANCES), 320u);
}

TEST_F(UnitValuesPerViewerTest, CharmedPlayerSendsUnitOwnerFieldsWithoutPrivatePlayerFields)
{
    TestPlayer* priest = CreatePlayerWithSession(9601, "PriestCharmer", 9601);
    TestPlayer* victim = CreatePlayerWithSession(9602, "CharmedVictim", 9602);
    TestPlayer* bystander = CreatePlayerWithSession(9603, "Bystander", 9603);

    victim->SetCharmerGUID(priest->GetGUID());
    victim->ClearUpdateMask(false);

    victim->SetInt32Value(UNIT_FIELD_POWER_COST_MODIFIER, -20);
    victim->SetInt32Value(UNIT_FIELD_ATTACK_POWER, 500);
    victim->SetUInt32Value(PLAYER_FIELD_COINAGE, 999999);
    victim->SetUInt32Value(PLAYER_QUEST_LOG_1_2, 777);
    victim->SetUInt32Value(PLAYER_SKILL_INFO_1_1, 300);

    FieldMap toPriest = ReadValuesUpdateFields(victim, priest);
    FieldMap toBystander = ReadValuesUpdateFields(victim, bystander);

    EXPECT_TRUE(toPriest.contains(UNIT_FIELD_POWER_COST_MODIFIER));
    ASSERT_TRUE(toPriest.contains(UNIT_FIELD_ATTACK_POWER));
    EXPECT_EQ(toPriest.at(UNIT_FIELD_ATTACK_POWER), 500u);
    EXPECT_FALSE(toPriest.contains(PLAYER_FIELD_COINAGE));
    EXPECT_FALSE(toPriest.contains(PLAYER_QUEST_LOG_1_2));
    EXPECT_FALSE(toPriest.contains(PLAYER_SKILL_INFO_1_1));

    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_POWER_COST_MODIFIER));
    EXPECT_FALSE(toBystander.contains(UNIT_FIELD_ATTACK_POWER));
    EXPECT_FALSE(toBystander.contains(PLAYER_FIELD_COINAGE));
}

TEST_F(UnitValuesPerViewerTest, CharmingAlreadyVisibleUnitSendsOwnerFieldsAndClearsNotifyFlag)
{
    UpdateObjectCapture::EnsureRegistered();

    TestPlayer* charmer = CreatePlayerWithSession(9611, "Warlock", 9611);
    TestPlayer* bystander = CreatePlayerWithSession(9612, "Bystander", 9612);
    BeastTestCreature* demon = CreateBeastCreature(9613, 96130);
    demon->AIM_Initialize(new PassiveAI(demon));

    demon->SetUInt32Value(UNIT_FIELD_STAT0, 125);
    demon->SetUInt32Value(UNIT_FIELD_RESISTANCES, 480);
    demon->SetUInt32Value(UNIT_FIELD_RESISTANCES + 2, 75);
    demon->SetInt32Value(UNIT_FIELD_ATTACK_POWER, 260);
    demon->ClearUpdateMask(false);

    charmer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(demon);

    UpdateObjectCapture::Sent.clear();
    UpdateObjectCapture::TargetSession = charmer->GetSession();
    UpdateObjectCapture::Capturing = true;

    bool const charmed = demon->SetCharmedBy(charmer, CHARM_TYPE_CHARM);

    UpdateObjectCapture::Capturing = false;
    UpdateObjectCapture::TargetSession = nullptr;

    ASSERT_TRUE(charmed);
    ASSERT_FALSE(UpdateObjectCapture::Sent.empty());

    FieldMap pushedFields = ReadValuesUpdatePacketFields(UpdateObjectCapture::Sent.back(), demon->GetGUID());
    ASSERT_TRUE(pushedFields.contains(UNIT_FIELD_STAT0));
    EXPECT_EQ(pushedFields.at(UNIT_FIELD_STAT0), 125u);
    ASSERT_TRUE(pushedFields.contains(UNIT_FIELD_RESISTANCES));
    EXPECT_EQ(pushedFields.at(UNIT_FIELD_RESISTANCES), 480u);
    ASSERT_TRUE(pushedFields.contains(UNIT_FIELD_RESISTANCES + 2));
    EXPECT_EQ(pushedFields.at(UNIT_FIELD_RESISTANCES + 2), 75u);
    ASSERT_TRUE(pushedFields.contains(UNIT_FIELD_ATTACK_POWER));
    EXPECT_EQ(pushedFields.at(UNIT_FIELD_ATTACK_POWER), 260u);
    EXPECT_TRUE(pushedFields.contains(UNIT_FIELD_MINDAMAGE));

    // UF_FLAG_OWNER notify flag must be cleared so subsequent updates only send changed fields.
    demon->ClearUpdateMask(false);
    demon->SetUInt32Value(UNIT_FIELD_HEALTH, 8000);

    FieldMap nextToCharmer = ReadValuesUpdateFields(demon, charmer);
    FieldMap nextToBystander = ReadValuesUpdateFields(demon, bystander);

    EXPECT_TRUE(nextToCharmer.contains(UNIT_FIELD_HEALTH));
    EXPECT_FALSE(nextToCharmer.contains(UNIT_FIELD_STAT0));
    EXPECT_FALSE(nextToCharmer.contains(UNIT_FIELD_ATTACK_POWER));
    EXPECT_TRUE(nextToBystander.contains(UNIT_FIELD_HEALTH));
    EXPECT_FALSE(nextToBystander.contains(UNIT_FIELD_STAT0));
    EXPECT_FALSE(nextToBystander.contains(UNIT_FIELD_ATTACK_POWER));

    demon->RemoveCharmedBy(charmer);
    demon->AttackStop();
    demon->GetCombatManager().EndAllCombat();
    charmer->GetCombatManager().EndAllCombat();
    charmer->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(demon);
}
