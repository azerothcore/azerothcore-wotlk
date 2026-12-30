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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "DBCStructure.h"
#include "Define.h"
#include "GameObject.h"
#include "Map.h"
#include "Object.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <string>
#include <vector>

namespace
{
constexpr uint32 SPELL_DIRECT_HIT = 900901;
constexpr uint32 SPELL_LEECH_DOT = 900902;

struct SentDamageLog
{
    SentDamageLog(WorldSession* receiver, WorldPacket packet) : Receiver(receiver)
    {
        uint32 overkill = 0;
        uint8 schoolMask = 0;
        uint32 absorb = 0;
        uint32 resist = 0;
        uint8 unused = 0;
        uint32 blocked = 0;
        uint8 debug = 0;
        packet >> Target.ReadAsPacked() >> Attacker.ReadAsPacked() >> SpellId >> Damage >> overkill >> schoolMask;
        packet >> absorb >> resist >> Periodic >> unused >> blocked >> HitInfo >> debug;
        EXPECT_EQ(packet.rpos(), packet.size());
    }

    WorldSession* Receiver = nullptr;
    ObjectGuid Target;
    ObjectGuid Attacker;
    uint32 SpellId = 0;
    uint32 Damage = 0;
    uint8 Periodic = 0;
    uint32 HitInfo = 0;
};

class SpellDamageLogTargetCapture : public ServerScript
{
public:
    SpellDamageLogTargetCapture() : ServerScript("SpellDamageLogTargetCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Capturing && packet.GetOpcode() == SMSG_SPELLNONMELEEDAMAGELOG)
            Sent.emplace_back(session, packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SpellDamageLogTargetCapture();
    }

    inline static SpellDamageLogTargetCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<SentDamageLog> Sent;
};

class TestDamageTrap : public GameObject
{
public:
    ~TestDamageTrap() override
    {
        GetObjectVisibilityContainer().CleanVisibilityReferences();
        if (IsInWorld())
            Object::RemoveFromWorld();
    }

    void Init(ObjectGuid::LowType guidLow, uint32 entry, Map* map)
    {
        Object::_Create(guidLow, entry, HighGuid::GameObject);
        SetMap(map);
        SetPhaseMask(1, false);
        Object::AddToWorld();
    }
};

class SpellDamageLogTargetTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        SpellDamageLogTargetCapture::EnsureRegistered();
        SpellDamageLogTargetCapture::Sent.clear();
        SpellDamageLogTargetCapture::Capturing = true;

        PermanentDuration.Duration[0] = PermanentDuration.Duration[1] = PermanentDuration.Duration[2] = -1;

        DirectSpell = AddSpell(SPELL_DIRECT_HIT, SpellInfoBuilder()
            .WithSchoolMask(SPELL_SCHOOL_MASK_FIRE)
            .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
            .WithEffectBasePoints(0, 100));

        LeechSpell = AddSpell(SPELL_LEECH_DOT, SpellInfoBuilder()
            .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_LEECH)
            .WithEffectBasePoints(0, 100));

        Caster = CreateUnit(9901, "LogCaster", TEST_FACTION_HOSTILE_TO_MONSTERS);
        Victim = CreateUnit(9902, "LogVictim", TEST_FACTION_HOSTILE_TO_ALL);
        VictimWitness = CreateUnit(9903, "VictimWitness", TEST_FACTION_HOSTILE_TO_ALL);
        CasterWitness = CreateUnit(9904, "CasterWitness", TEST_FACTION_HOSTILE_TO_MONSTERS);
    }

    void TearDown() override
    {
        SpellDamageLogTargetCapture::Capturing = false;
        SpellDamageLogTargetCapture::Sent.clear();

        for (TestCreature* creature : Creatures)
        {
            creature->RemoveAllAuras();
            creature->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }

        Creatures.clear();

        for (TestPlayer* player : { Caster, Victim, VictimWitness, CasterWitness })
        {
            player->RemoveAllAuras();
            player->GetObjectVisibilityContainer().CleanVisibilityReferences();
        }

        for (uint32 spellId : RegisteredSpells)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateUnit(ObjectGuid::LowType guidLow, std::string const& name, uint32 factionId)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(factionId);
        player->SetLevel(80);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        return player;
    }

    TestCreature* CreateMob(ObjectGuid::LowType guidLow, uint32 entry)
    {
        TestCreature* creature = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        Creatures.push_back(creature);
        return creature;
    }

    SpellInfo* AddSpell(uint32 spellId, SpellInfoBuilder& builder)
    {
        SpellInfo* spellInfo = builder.WithId(spellId).Build();
        spellInfo->DurationEntry = &PermanentDuration;
        sSpellMgr->SetSpellInfoForTest(spellId, spellInfo);
        RegisteredSpells.push_back(spellId);
        return spellInfo;
    }

    static std::vector<SentDamageLog const*> LogsFor(TestPlayer const* player)
    {
        std::vector<SentDamageLog const*> result;
        for (SentDamageLog const& entry : SpellDamageLogTargetCapture::Sent)
            if (entry.Receiver == player->GetSession())
                result.push_back(&entry);

        return result;
    }

    SpellDurationEntry PermanentDuration{};
    std::vector<uint32> RegisteredSpells;
    std::vector<TestCreature*> Creatures;
    SpellInfo* DirectSpell = nullptr;
    SpellInfo* LeechSpell = nullptr;
    TestPlayer* Caster = nullptr;
    TestPlayer* Victim = nullptr;
    TestPlayer* VictimWitness = nullptr;
    TestPlayer* CasterWitness = nullptr;
};
} // namespace

TEST_F(SpellDamageLogTargetTest, VictimAndWitnessGetLogWhenCasterIsHiddenAndFarAway)
{
    VictimWitness->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Victim);
    CasterWitness->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Caster);

    Caster->SendSpellNonMeleeDamageLog(Victim, DirectSpell, 100, SPELL_SCHOOL_MASK_FIRE, 0, 0, true, 0);

    auto victimLogs = LogsFor(Victim);
    auto victimWitnessLogs = LogsFor(VictimWitness);
    auto casterLogs = LogsFor(Caster);
    auto casterWitnessLogs = LogsFor(CasterWitness);

    ASSERT_EQ(victimLogs.size(), 1u);
    EXPECT_EQ(victimLogs[0]->Target, Victim->GetGUID());
    EXPECT_EQ(victimLogs[0]->Attacker, Caster->GetGUID());
    EXPECT_EQ(victimLogs[0]->SpellId, SPELL_DIRECT_HIT);
    EXPECT_EQ(victimLogs[0]->Damage, 100u);
    EXPECT_EQ(victimLogs[0]->Periodic, 1);

    EXPECT_EQ(victimWitnessLogs.size(), 1u);
    EXPECT_EQ(casterLogs.size(), 1u);
    EXPECT_TRUE(casterWitnessLogs.empty());
}

TEST_F(SpellDamageLogTargetTest, HiddenCasterWhoSeesVictimStillGetsLogOnce)
{
    Caster->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Victim);

    Caster->SendSpellNonMeleeDamageLog(Victim, DirectSpell, 100, SPELL_SCHOOL_MASK_FIRE, 0, 0, true, 0);

    EXPECT_EQ(LogsFor(Victim).size(), 1u);
    EXPECT_EQ(LogsFor(Caster).size(), 1u);
}

TEST_F(SpellDamageLogTargetTest, ReflectedDamageReachesTargetWitnessesAndBothSidesOnce)
{
    TestCreature* totem = CreateMob(9920, 12345);
    TestPlayer* reflector = Victim;
    reflector->GetObjectVisibilityContainer().LinkWorldObjectVisibility(totem);
    VictimWitness->GetObjectVisibilityContainer().LinkWorldObjectVisibility(totem);

    SpellNonMeleeDamage log(Caster, totem, DirectSpell, SPELL_SCHOOL_MASK_FIRE);
    log.damage = 100;
    Caster->SendSpellNonMeleeDamageLog(&log, reflector);

    auto reflectorLogs = LogsFor(reflector);
    ASSERT_EQ(reflectorLogs.size(), 1u);
    EXPECT_EQ(reflectorLogs[0]->Target, totem->GetGUID());
    EXPECT_EQ(reflectorLogs[0]->Attacker, reflector->GetGUID());
    EXPECT_EQ(reflectorLogs[0]->HitInfo, uint32(SPELL_HIT_TYPE_VICTIM_IS_ATTACKER));

    EXPECT_EQ(LogsFor(VictimWitness).size(), 1u);
    EXPECT_EQ(LogsFor(Caster).size(), 1u);
}

TEST_F(SpellDamageLogTargetTest, WorldObjectDamageLogReachesVictimWhenSourceIsHidden)
{
    TestDamageTrap trap;
    trap.Init(9930, 9930, GetTestMap());
    VictimWitness->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Victim);
    CasterWitness->GetObjectVisibilityContainer().LinkWorldObjectVisibility(&trap);

    trap.SendSpellNonMeleeDamageLog(Victim, DirectSpell, 100, SPELL_SCHOOL_MASK_FIRE, 0, 0);

    auto victimLogs = LogsFor(Victim);
    ASSERT_EQ(victimLogs.size(), 1u);
    EXPECT_EQ(victimLogs[0]->Target, Victim->GetGUID());
    EXPECT_EQ(victimLogs[0]->Attacker, trap.GetGUID());
    EXPECT_EQ(victimLogs[0]->Damage, 100u);

    EXPECT_EQ(LogsFor(VictimWitness).size(), 1u);
    EXPECT_TRUE(LogsFor(CasterWitness).empty());
}

TEST_F(SpellDamageLogTargetTest, PeriodicHealthLeechLogsDamageWhenCasterIsGone)
{
    VictimWitness->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Victim);
    Aura* aura = Caster->AddAura(LeechSpell, 0x1, Victim);
    ASSERT_NE(aura, nullptr);

    aura->GetEffect(EFFECT_0)->PeriodicTick(aura->GetApplicationOfTarget(Victim->GetGUID()), nullptr);

    auto victimLogs = LogsFor(Victim);
    ASSERT_EQ(victimLogs.size(), 1u);
    EXPECT_EQ(victimLogs[0]->Target, Victim->GetGUID());
    EXPECT_EQ(victimLogs[0]->Attacker, Caster->GetGUID());
    EXPECT_EQ(victimLogs[0]->SpellId, SPELL_LEECH_DOT);
    EXPECT_EQ(victimLogs[0]->Damage, 100u);
    EXPECT_EQ(victimLogs[0]->Periodic, 1);

    EXPECT_EQ(LogsFor(VictimWitness).size(), 1u);
    EXPECT_TRUE(LogsFor(Caster).empty());
}
