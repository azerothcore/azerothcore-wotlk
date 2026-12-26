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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "CharmInfo.h"
#include "DBCStores.h"
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Pet.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <chrono>
#include <thread>
#include <vector>

namespace
{
constexpr uint32 TEST_DISPLAY_ID = 90027;
constexpr uint32 TEST_MODEL_ID = 90027;

constexpr uint32 TEST_DUR_1S_ID = 9971;
constexpr uint32 TEST_DUR_2S_ID = 9972;

constexpr uint32 TEST_TRIGGERED_SPELL_ID = 99701;
constexpr uint32 TEST_OTHER_SPELL_ID = 99702;
constexpr uint32 TEST_STUN_SPELL_ID = 99704;
constexpr uint32 TEST_CLIENT_AURA_100MS_ID = 99705;
constexpr uint32 TEST_CLIENT_AURA_500MS_ID = 99706;
constexpr uint32 TEST_SERVER_AURA_23_ID = 99708;

struct CapturedPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

class ClientTriggerPacketCapture : public ServerScript
{
public:
    ClientTriggerPacketCapture()
        : ServerScript("ClientTriggerPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    ~ClientTriggerPacketCapture() override
    {
        if (Instance == this)
            Instance = nullptr;
    }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        Sent.push_back(CapturedPacket{ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ClientTriggerPacketCapture();
    }

    static void Reset(bool capturing)
    {
        Sent.clear();
        Capturing = capturing;
    }

    static bool HasCastFailed(WorldSession* session, uint16 opcode, uint8 expectedCastCount,
        uint32 expectedSpellId, uint8 expectedResult)
    {
        for (CapturedPacket const& cap : Sent)
        {
            if (cap.Session != session || cap.Packet.GetOpcode() != opcode)
                continue;

            WorldPacket copy(cap.Packet);
            copy.rpos(0);
            uint8 castCount = 0;
            uint32 spellId = 0;
            uint8 result = 0;
            copy >> castCount >> spellId >> result;
            if (castCount == expectedCastCount && spellId == expectedSpellId && result == expectedResult)
                return true;
        }

        return false;
    }

    inline static ClientTriggerPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

class ClientTriggerTestPlayer : public TestPlayer
{
public:
    using TestPlayer::SendMessageToSet;
    using TestPlayer::TestPlayer;

    void SendMessageToSet(WorldPacket const* /*data*/, bool /*self*/) const override { }
    void SendMessageToSet(WorldPacket const* /*data*/, Player const* /*skipped_rcvr*/) const override { }
};

class ClientTriggerTestPet : public Pet
{
public:
    explicit ClientTriggerTestPet(Player* owner) : Pet(owner, HUNTER_PET) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        SetMaxHealth(10000);
        SetHealth(10000);
        SetPhaseMask(1, false);
        GetCharmInfo()->SetPetNumber(guidLow, false);
    }
};

SpellEntry* MakeBaseSpellEntry(uint32 id)
{
    auto* entry = new SpellEntry{};
    entry->Id = id;
    entry->EquippedItemClass = -1;
    entry->SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    for (auto& name : entry->SpellName)
        name = "";
    for (auto& rank : entry->Rank)
        rank = "";
    return entry;
}

WorldPacket BuildPetCastSelfPacket(ObjectGuid petGuid, uint32 spellId, uint8 castCount)
{
    WorldPacket pkt(CMSG_PET_CAST_SPELL, 20);
    pkt << petGuid;
    pkt << castCount;
    pkt << spellId;
    pkt << uint8(0); // castFlags
    pkt << uint32(TARGET_FLAG_NONE);
    pkt.rpos(0);
    return pkt;
}

WorldPacket BuildPlayerCastSelfPacket(uint32 spellId, uint8 castCount)
{
    WorldPacket pkt(CMSG_CAST_SPELL, 12);
    pkt << castCount;
    pkt << spellId;
    pkt << uint8(0); // castFlags
    pkt << uint32(TARGET_FLAG_NONE);
    pkt.rpos(0);
    return pkt;
}

WorldPacket BuildPetActionSpellPacket(ObjectGuid petGuid, uint32 spellId)
{
    WorldPacket pkt(CMSG_PET_ACTION, 20);
    pkt << petGuid;
    pkt << uint32(MAKE_UNIT_ACTION_BUTTON(spellId, ACT_ENABLED));
    pkt << ObjectGuid::Empty;
    pkt.rpos(0);
    return pkt;
}

void AdvanceRealTime(Milliseconds delay)
{
    std::this_thread::sleep_for(delay);
    GameTime::UpdateGameTimers();
}

class ClientPeriodicTriggerTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_DISPLAY_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);

        auto registerDuration = [](uint32 id, int32 ms)
        {
            auto* dur = new SpellDurationEntry{};
            dur->ID = id;
            dur->Duration[0] = ms;
            dur->Duration[1] = 0;
            dur->Duration[2] = ms;
            sSpellDurationStore.SetEntry(id, dur);
        };
        registerDuration(TEST_DUR_1S_ID, 1000);
        registerDuration(TEST_DUR_2S_ID, 2000);

        auto registerSpell = [](SpellEntry* entry) -> SpellInfo*
        {
            sSpellStore.SetEntry(entry->Id, entry);
            auto* info = new SpellInfo(entry);
            sSpellMgr->SetSpellInfoForTest(entry->Id, info);
            return info;
        };

        SpellEntry* triggered = MakeBaseSpellEntry(TEST_TRIGGERED_SPELL_ID);
        triggered->DurationIndex = TEST_DUR_2S_ID;
        triggered->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        triggered->EffectApplyAuraName[0] = SPELL_AURA_DUMMY;
        triggered->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(triggered);

        SpellEntry* other = MakeBaseSpellEntry(TEST_OTHER_SPELL_ID);
        other->DurationIndex = TEST_DUR_2S_ID;
        other->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        other->EffectApplyAuraName[0] = SPELL_AURA_DUMMY;
        other->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(other);

        SpellEntry* stun = MakeBaseSpellEntry(TEST_STUN_SPELL_ID);
        stun->DurationIndex = TEST_DUR_2S_ID;
        stun->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        stun->EffectApplyAuraName[0] = SPELL_AURA_MOD_STUN;
        stun->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(stun);

        SpellEntry* clientAura100 = MakeBaseSpellEntry(TEST_CLIENT_AURA_100MS_ID);
        clientAura100->DurationIndex = TEST_DUR_1S_ID;
        clientAura100->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        clientAura100->EffectApplyAuraName[0] = SPELL_AURA_PERIODIC_TRIGGER_SPELL_FROM_CLIENT;
        clientAura100->EffectAmplitude[0] = 100;
        clientAura100->EffectTriggerSpell[0] = TEST_TRIGGERED_SPELL_ID;
        clientAura100->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(clientAura100);

        SpellEntry* clientAura500 = MakeBaseSpellEntry(TEST_CLIENT_AURA_500MS_ID);
        clientAura500->DurationIndex = TEST_DUR_2S_ID;
        clientAura500->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        clientAura500->EffectApplyAuraName[0] = SPELL_AURA_PERIODIC_TRIGGER_SPELL_FROM_CLIENT;
        clientAura500->EffectAmplitude[0] = 500;
        clientAura500->EffectTriggerSpell[0] = TEST_TRIGGERED_SPELL_ID;
        clientAura500->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(clientAura500);

        SpellEntry* serverAura23 = MakeBaseSpellEntry(TEST_SERVER_AURA_23_ID);
        serverAura23->DurationIndex = TEST_DUR_2S_ID;
        serverAura23->Effect[0] = SPELL_EFFECT_APPLY_AURA;
        serverAura23->EffectApplyAuraName[0] = SPELL_AURA_PERIODIC_TRIGGER_SPELL;
        serverAura23->EffectAmplitude[0] = 500;
        serverAura23->EffectTriggerSpell[0] = TEST_TRIGGERED_SPELL_ID;
        serverAura23->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        registerSpell(serverAura23);
    }

    static void TearDownTestSuite()
    {
        uint32 const spellIds[] = {
            TEST_TRIGGERED_SPELL_ID, TEST_OTHER_SPELL_ID, TEST_STUN_SPELL_ID, TEST_CLIENT_AURA_100MS_ID,
            TEST_CLIENT_AURA_500MS_ID, TEST_SERVER_AURA_23_ID
        };
        for (uint32 id : spellIds)
        {
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
            sSpellStore.SetEntry(id, nullptr);
        }

        sSpellDurationStore.SetEntry(TEST_DUR_1S_ID, nullptr);
        sSpellDurationStore.SetEntry(TEST_DUR_2S_ID, nullptr);
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ClientTriggerPacketCapture::EnsureRegistered();
        GameTime::UpdateGameTimers();

        Caster = CreateTestPlayer(9721, "PeriodicCaster");
        Other = CreateTestPlayer(9722, "PeriodicOther");
        Caster->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        Other->Relocate(5.0f, 0.0f, 0.0f, 0.0f);

        ClientTriggerPacketCapture::Reset(true);
    }

    void TearDown() override
    {
        ClientTriggerPacketCapture::Reset(false);

        if (ControlledPet)
        {
            ControlledPet->RemoveAllAuras();
            if (Caster->GetCharmGUID() == ControlledPet->GetGUID())
            {
                Caster->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
                ControlledPet->SetCharmerGUID(ObjectGuid::Empty);
            }

            if (ControlledPet->GetOwnerGUID() == Caster->GetGUID())
                Caster->SetMinion(ControlledPet, false);

            GetTestMap()->GetObjectsStore().Remove<Creature>(ControlledPet->GetGUID());
            if (ControlledPet->IsInWorld())
                ControlledPet->RemoveFromWorld();

            delete ControlledPet;
            ControlledPet = nullptr;
        }

        delete PetTemplate;
        PetTemplate = nullptr;

        if (Caster)
            Caster->RemoveAllAuras();

        if (Other)
        {
            Other->RemoveAllAuras();
            if (Caster)
            {
                Caster->m_Controlled.erase(Other);
                if (Caster->GetCharmGUID() == Other->GetGUID())
                {
                    Caster->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
                    Other->SetCharmerGUID(ObjectGuid::Empty);
                }

                if (Caster->GetCharmerGUID() == Other->GetGUID())
                {
                    Other->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
                    Caster->SetCharmerGUID(ObjectGuid::Empty);
                }
            }
        }

        for (ClientTriggerTestPlayer* player : Players)
        {
            ObjectAccessor::RemoveObject(static_cast<Player*>(player));
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }
        Players.clear();

        IntegrationTestFixture::TearDown();
    }

    ClientTriggerTestPlayer* CreateTestPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new ClientTriggerTestPlayer(session);
        player->ForceInitValues(guidLow);
        player->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
        player->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetPhaseMask(1, false);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        player->AddToWorld();
        ObjectAccessor::AddObject(static_cast<Player*>(player));
        Players.push_back(player);
        return player;
    }

    ClientTriggerTestPet* AttachControlledPet()
    {
        PetTemplate = new CreatureTemplate();
        PetTemplate->Entry = 0;
        PetTemplate->family = CREATURE_FAMILY_CAT;

        ControlledPet = new ClientTriggerTestPet(Caster);
        ControlledPet->ForceInitValues(9760, PetTemplate);
        ControlledPet->SetMap(GetTestMap());
        GetTestMap()->GetObjectsStore().Insert<Creature>(ControlledPet->GetGUID(), ControlledPet);
        ControlledPet->AddToWorld();
        Caster->SetMinion(ControlledPet, true);
        Caster->SetGuidValue(UNIT_FIELD_CHARM, ControlledPet->GetGUID());
        ControlledPet->SetCharmerGUID(Caster->GetGUID());
        return ControlledPet;
    }

    ClientTriggerTestPlayer* Caster = nullptr;
    ClientTriggerTestPlayer* Other = nullptr;
    ClientTriggerTestPet* ControlledPet = nullptr;
    CreatureTemplate* PetTemplate = nullptr;
    std::vector<ClientTriggerTestPlayer*> Players;
};
} // namespace

// CMSG_PET_CAST_SPELL accepts the trigger spell of an aura 48 on the controlled unit once per period.
// Earlier casts, other spells, other players and stunned units are refused.
// cppcheck-suppress syntaxError
TEST_F(ClientPeriodicTriggerTest, PetCastAcceptsClientPeriodicTrigger)
{
    ClientTriggerTestPet* unit = AttachControlledPet();
    ASSERT_NE(unit->AddAura(TEST_CLIENT_AURA_100MS_ID, unit), nullptr);

    // Too early (0 ms elapsed < 100 ms period): rejected with DONT_REPORT.
    WorldPacket earlyPkt = BuildPetCastSelfPacket(unit->GetGUID(), TEST_TRIGGERED_SPELL_ID, 1);
    Caster->GetSession()->HandlePetCastSpellOpcode(earlyPkt);
    EXPECT_EQ(earlyPkt.rpos(), earlyPkt.size());
    EXPECT_FALSE(unit->HasAura(TEST_TRIGGERED_SPELL_ID));
    EXPECT_TRUE(ClientTriggerPacketCapture::HasCastFailed(Caster->GetSession(), SMSG_PET_CAST_FAILED,
        1, TEST_TRIGGERED_SPELL_ID, SPELL_FAILED_DONT_REPORT));

    AdvanceRealTime(110ms);

    // Non-controller cannot trigger casts for someone else's controlled unit.
    WorldPacket wrongOwnerPkt = BuildPetCastSelfPacket(unit->GetGUID(), TEST_TRIGGERED_SPELL_ID, 2);
    Other->GetSession()->HandlePetCastSpellOpcode(wrongOwnerPkt);
    EXPECT_FALSE(unit->HasAura(TEST_TRIGGERED_SPELL_ID));

    // Unrelated unlearned spell is still rejected while aura 48 is active.
    WorldPacket wrongSpellPkt = BuildPetCastSelfPacket(unit->GetGUID(), TEST_OTHER_SPELL_ID, 3);
    Caster->GetSession()->HandlePetCastSpellOpcode(wrongSpellPkt);
    EXPECT_EQ(wrongSpellPkt.rpos(), wrongSpellPkt.size());
    EXPECT_FALSE(unit->HasAura(TEST_OTHER_SPELL_ID));
    EXPECT_TRUE(ClientTriggerPacketCapture::HasCastFailed(Caster->GetSession(), SMSG_PET_CAST_FAILED,
        3, TEST_OTHER_SPELL_ID, SPELL_FAILED_DONT_REPORT));

    // Legitimate cast after one period succeeds.
    WorldPacket validPkt = BuildPetCastSelfPacket(unit->GetGUID(), TEST_TRIGGERED_SPELL_ID, 4);
    Caster->GetSession()->HandlePetCastSpellOpcode(validPkt);
    EXPECT_TRUE(unit->HasAura(TEST_TRIGGERED_SPELL_ID));

    unit->RemoveAura(TEST_TRIGGERED_SPELL_ID);

    // Caster prevention auras (stun) still block the triggered cast even when the period has elapsed.
    ASSERT_NE(unit->AddAura(TEST_STUN_SPELL_ID, unit), nullptr);
    AdvanceRealTime(110ms);
    ClientTriggerPacketCapture::Reset(true);
    WorldPacket stunnedPkt = BuildPetCastSelfPacket(unit->GetGUID(), TEST_TRIGGERED_SPELL_ID, 6);
    Caster->GetSession()->HandlePetCastSpellOpcode(stunnedPkt);
    EXPECT_FALSE(unit->HasAura(TEST_TRIGGERED_SPELL_ID));
    EXPECT_TRUE(ClientTriggerPacketCapture::HasCastFailed(Caster->GetSession(), SMSG_PET_CAST_FAILED,
        6, TEST_TRIGGERED_SPELL_ID, SPELL_FAILED_DONT_REPORT));
}

// CMSG_PET_CAST_SPELL accepts a charmed player's aura-48 trigger spell even though it is not on the charm bar.
// cppcheck-suppress syntaxError
TEST_F(ClientPeriodicTriggerTest, PetCastAcceptsClientPeriodicTriggerOnCharmedPlayer)
{
    Caster->SetGuidValue(UNIT_FIELD_CHARM, Other->GetGUID());
    Other->SetCharmerGUID(Caster->GetGUID());
    Other->InitCharmInfo()->InitCharmCreateSpells();

    ASSERT_NE(Other->AddAura(TEST_CLIENT_AURA_100MS_ID, Other), nullptr);
    AdvanceRealTime(110ms);

    WorldPacket validPkt = BuildPetCastSelfPacket(Other->GetGUID(), TEST_TRIGGERED_SPELL_ID, 7);
    Caster->GetSession()->HandlePetCastSpellOpcode(validPkt);
    EXPECT_TRUE(Other->HasAura(TEST_TRIGGERED_SPELL_ID));

    // Other unlearned spells remain rejected.
    WorldPacket otherPkt = BuildPetCastSelfPacket(Other->GetGUID(), TEST_OTHER_SPELL_ID, 8);
    Caster->GetSession()->HandlePetCastSpellOpcode(otherPkt);
    EXPECT_FALSE(Other->HasAura(TEST_OTHER_SPELL_ID));
}

// CMSG_CAST_SPELL accepts the trigger spell of the player's own aura 48 once per period, not while charmed.
// cppcheck-suppress syntaxError
TEST_F(ClientPeriodicTriggerTest, PlayerCastAcceptsClientPeriodicTrigger)
{
    ASSERT_NE(Caster->AddAura(TEST_CLIENT_AURA_100MS_ID, Caster), nullptr);

    // Too early: rejected with DONT_REPORT.
    WorldPacket earlyPkt = BuildPlayerCastSelfPacket(TEST_TRIGGERED_SPELL_ID, 10);
    Caster->GetSession()->HandleCastSpellOpcode(earlyPkt);
    EXPECT_FALSE(Caster->HasAura(TEST_TRIGGERED_SPELL_ID));
    EXPECT_TRUE(ClientTriggerPacketCapture::HasCastFailed(Caster->GetSession(), SMSG_CAST_FAILED,
        10, TEST_TRIGGERED_SPELL_ID, SPELL_FAILED_DONT_REPORT));

    AdvanceRealTime(110ms);

    // Legitimate cast after one period succeeds.
    WorldPacket validPkt = BuildPlayerCastSelfPacket(TEST_TRIGGERED_SPELL_ID, 11);
    Caster->GetSession()->HandleCastSpellOpcode(validPkt);
    EXPECT_TRUE(Caster->HasAura(TEST_TRIGGERED_SPELL_ID));

    Caster->RemoveAura(TEST_TRIGGERED_SPELL_ID);

    // A charmed player does not control themselves and cannot trigger their own aura-48 casts via CMSG_CAST_SPELL.
    Other->SetGuidValue(UNIT_FIELD_CHARM, Caster->GetGUID());
    Caster->SetCharmerGUID(Other->GetGUID());
    AdvanceRealTime(110ms);
    WorldPacket charmedPkt = BuildPlayerCastSelfPacket(TEST_TRIGGERED_SPELL_ID, 13);
    Caster->GetSession()->HandleCastSpellOpcode(charmedPkt);
    EXPECT_FALSE(Caster->HasAura(TEST_TRIGGERED_SPELL_ID));
}

// CMSG_PET_ACTION follows the period of the aura as well.
// cppcheck-suppress syntaxError
TEST_F(ClientPeriodicTriggerTest, PetActionFollowsPeriodOfClientTrigger)
{
    ClientTriggerTestPet* unit = AttachControlledPet();
    ASSERT_NE(unit->AddAura(TEST_CLIENT_AURA_100MS_ID, unit), nullptr);

    // Immediate CMSG_PET_ACTION before the first period is rejected.
    WorldPacket earlyPkt = BuildPetActionSpellPacket(unit->GetGUID(), TEST_TRIGGERED_SPELL_ID);
    Caster->GetSession()->HandlePetAction(earlyPkt);
    EXPECT_FALSE(unit->HasAura(TEST_TRIGGERED_SPELL_ID));

    AdvanceRealTime(110ms);

    // One cast after the period succeeds.
    WorldPacket validPkt = BuildPetActionSpellPacket(unit->GetGUID(), TEST_TRIGGERED_SPELL_ID);
    Caster->GetSession()->HandlePetAction(validPkt);
    EXPECT_TRUE(unit->HasAura(TEST_TRIGGERED_SPELL_ID));
}

// An aura 48 effect accepts one cast per period, a little early or late, never one of another aura type.
// cppcheck-suppress syntaxError
TEST_F(ClientPeriodicTriggerTest, AuraEffectAcceptsOneCastPerPeriod)
{
    TimePoint const t0 = GameTime::Now();
    Aura* aura = Caster->AddAura(TEST_CLIENT_AURA_500MS_ID, Caster);
    ASSERT_NE(aura, nullptr);
    AuraEffect* aurEff = aura->GetEffect(EFFECT_0);
    ASSERT_NE(aurEff, nullptr);

    // period 500 ms, up to 100 ms early; an early cast does not move the next one forward
    EXPECT_FALSE(aurEff->TryConsumeClientPeriodicTrigger(t0));
    EXPECT_FALSE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 399ms));
    EXPECT_TRUE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 400ms));
    EXPECT_FALSE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 899ms));
    EXPECT_TRUE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 900ms));

    // the casts of 1500 ms and 2000 ms are held up by lag and arrive together, no extra one is accepted
    EXPECT_TRUE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 2050ms));
    EXPECT_TRUE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 2050ms));
    EXPECT_FALSE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 2050ms));

    // a refresh does not make a cast possible earlier
    aura->RefreshTimers(true);
    EXPECT_FALSE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 2399ms));
    EXPECT_TRUE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 2400ms));

    // after a long pause only the casts of the last second are accepted
    EXPECT_TRUE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 9000ms));
    EXPECT_TRUE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 9000ms));
    EXPECT_TRUE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 9000ms));
    EXPECT_FALSE(aurEff->TryConsumeClientPeriodicTrigger(t0 + 9000ms));

    // Server-side aura 23 (SPELL_AURA_PERIODIC_TRIGGER_SPELL) is never accepted as a client trigger.
    Aura* serverAura = Caster->AddAura(TEST_SERVER_AURA_23_ID, Caster);
    ASSERT_NE(serverAura, nullptr);
    AuraEffect* serverEff = serverAura->GetEffect(EFFECT_0);
    ASSERT_NE(serverEff, nullptr);
    EXPECT_FALSE(serverEff->TryConsumeClientPeriodicTrigger(t0 + 500ms));
    Caster->RemoveAura(TEST_SERVER_AURA_23_ID);
}
