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

#include "DBCStructure.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "TemporarySummon.h"
#include "Totem.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 SPELL_FLAMETONGUE_TOTEM = 58656;
constexpr uint32 SPELL_STONESKIN_TOTEM   = 58753;
constexpr uint32 SPELL_RAISE_DEAD_GHOUL  = 46585;
constexpr uint32 SPELL_WRATH_OF_AIR      = 3738;

constexpr uint32 REMAINING_FIRE_MS  = 185000;
constexpr uint32 REMAINING_EARTH_MS = 240000;
constexpr uint32 REMAINING_GHOUL_MS = 42000;
constexpr uint32 REMAINING_AIR_MS   = 120000;

struct CapturedTotemPacket
{
    std::size_t Size = 0;
    uint8 Slot = 0;
    uint64 Guid = 0;
    uint32 Duration = 0;
    uint32 SpellId = 0;
    bool AfterSelfCreate = false;
};

class TotemReconnectCapture : public ServerScript
{
public:
    TotemReconnectCapture() : ServerScript("TotemReconnectCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_UPDATE_OBJECT || opcode == SMSG_COMPRESSED_UPDATE_OBJECT)
        {
            SelfCreateSeen = true;
            return;
        }

        if (opcode == SMSG_TOTEM_CREATED)
        {
            CapturedTotemPacket captured;
            captured.Size = packet.size();
            captured.Slot = packet.read<uint8>(0);
            captured.Guid = packet.read<uint64>(1);
            captured.Duration = packet.read<uint32>(9);
            captured.SpellId = packet.read<uint32>(13);
            captured.AfterSelfCreate = SelfCreateSeen;
            Totems.push_back(captured);
        }
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new TotemReconnectCapture();

        Session = session;
        SelfCreateSeen = false;
        Totems.clear();
    }

    inline static TotemReconnectCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool SelfCreateSeen = false;
    inline static std::vector<CapturedTotemPacket> Totems;
};

class ReconnectTotemPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override
    {
        ++VisibilityUpdateCount;
        TotemPacketsBeforeVisibility = TotemReconnectCapture::Totems.size();
    }

    uint32 VisibilityUpdateCount = 0;
    std::size_t TotemPacketsBeforeVisibility = 0;
};

class TestTotem : public Totem
{
public:
    TestTotem(SummonPropertiesEntry const* properties, ObjectGuid owner, Map* map, ObjectGuid::LowType guidLow,
        CreatureTemplate const* creatureTemplate, uint32 spellId, uint32 remainingDuration)
        : Totem(properties, owner)
    {
        Object::_Create(guidLow, creatureTemplate->Entry, HighGuid::Unit);
        m_creatureInfo = creatureTemplate;
        SetMap(map);
        SetPhaseMask(PHASEMASK_NORMAL, false);
        SetUInt32Value(UNIT_CREATED_BY_SPELL, spellId);
        SetTotemDuration(remainingDuration);
        map->GetObjectsStore().Insert<Creature>(GetGUID(), this);
    }

    ~TestTotem() override { GetMap()->GetObjectsStore().Remove<Creature>(GetGUID()); }

    void SetAliveForTest(bool alive) { m_deathState = alive ? DeathState::Alive : DeathState::Dead; }
};

class TestSlotSummon : public TempSummon
{
public:
    TestSlotSummon(SummonPropertiesEntry const* properties, ObjectGuid owner, Map* map, ObjectGuid::LowType guidLow,
        CreatureTemplate const* creatureTemplate, uint32 spellId, uint32 remainingDuration)
        : TempSummon(properties, owner)
    {
        Object::_Create(guidLow, creatureTemplate->Entry, HighGuid::Unit);
        m_creatureInfo = creatureTemplate;
        SetMap(map);
        SetPhaseMask(PHASEMASK_NORMAL, false);
        SetUInt32Value(UNIT_CREATED_BY_SPELL, spellId);
        SetTimer(remainingDuration);
        map->GetObjectsStore().Insert<Creature>(GetGUID(), this);
    }

    ~TestSlotSummon() override { GetMap()->GetObjectsStore().Remove<Creature>(GetGUID()); }
};

class ReconnectTotemTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        auto* session = new WorldSession(9710, "ReconnectTotem", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        Reconnecting = new ReconnectTotemPlayer(session);
        Reconnecting->ForceInitValues(9710);
        session->SetPlayer(Reconnecting);
        Reconnecting->SetSession(session);
        Reconnecting->SetMap(GetTestMap());
        Reconnecting->AddToWorld();
        Reconnecting->SetSocialForTest(&Social);

        _template = std::make_unique<CreatureTemplate>();
        _template->Entry = 31129;

        TotemReconnectCapture::Start(Reconnecting->GetSession());
    }

    void TearDown() override
    {
        TotemReconnectCapture::Session = nullptr;
        TotemReconnectCapture::Totems.clear();

        for (ObjectGuid& slot : Reconnecting->m_SummonSlot)
            slot.Clear();

        _totems.clear();
        _summons.clear();
        _properties.clear();

        Reconnecting->SetSocialForTest(nullptr);
        if (Reconnecting->IsInWorld())
            Reconnecting->RemoveFromWorld();

        IntegrationTestFixture::TearDown();
    }

    TestTotem* PlaceTotem(ObjectGuid::LowType guidLow, uint32 slot, uint32 spellId, uint32 remainingDuration)
    {
        auto properties = std::make_unique<SummonPropertiesEntry>();
        properties->Category = SUMMON_CATEGORY_PUPPET;
        properties->Type = SUMMON_TYPE_TOTEM;
        properties->Slot = slot;

        _totems.push_back(std::make_unique<TestTotem>(properties.get(), Reconnecting->GetGUID(), GetTestMap(),
            guidLow, _template.get(), spellId, remainingDuration));
        _properties.push_back(std::move(properties));

        TestTotem* totem = _totems.back().get();
        Reconnecting->m_SummonSlot[slot] = totem->GetGUID();
        return totem;
    }

    TestSlotSummon* PlaceSlotSummon(ObjectGuid::LowType guidLow, uint32 slot, uint32 spellId, uint32 remainingDuration)
    {
        auto properties = std::make_unique<SummonPropertiesEntry>();
        properties->Category = SUMMON_CATEGORY_ALLY;
        properties->Type = SUMMON_TYPE_GUARDIAN;
        properties->Slot = slot;

        _summons.push_back(std::make_unique<TestSlotSummon>(properties.get(), Reconnecting->GetGUID(), GetTestMap(),
            guidLow, _template.get(), spellId, remainingDuration));
        _properties.push_back(std::move(properties));

        TestSlotSummon* summon = _summons.back().get();
        Reconnecting->m_SummonSlot[slot] = summon->GetGUID();
        return summon;
    }

    PlayerSocial Social;
    ReconnectTotemPlayer* Reconnecting = nullptr;

private:
    std::unique_ptr<CreatureTemplate> _template;
    std::vector<std::unique_ptr<SummonPropertiesEntry>> _properties;
    std::vector<std::unique_ptr<TestTotem>> _totems;
    std::vector<std::unique_ptr<TestSlotSummon>> _summons;
};
}

// cppcheck-suppress syntaxError
TEST_F(ReconnectTotemTest, ReconnectResendsActiveTotemsAndSummonsBeforeVisibility)
{
    TestTotem* fireTotem = PlaceTotem(101, SUMMON_SLOT_TOTEM_FIRE, SPELL_FLAMETONGUE_TOTEM, REMAINING_FIRE_MS);
    TestTotem* earthTotem = PlaceTotem(102, SUMMON_SLOT_TOTEM_EARTH, SPELL_STONESKIN_TOTEM, REMAINING_EARTH_MS);
    TestSlotSummon* ghoul = PlaceSlotSummon(103, SUMMON_SLOT_TOTEM_WATER, SPELL_RAISE_DEAD_GHOUL, REMAINING_GHOUL_MS);
    TestTotem* deadAirTotem = PlaceTotem(104, SUMMON_SLOT_TOTEM_AIR, SPELL_WRATH_OF_AIR, REMAINING_AIR_MS);
    deadAirTotem->SetAliveForTest(false);

    Reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(Reconnecting);

    ASSERT_EQ(TotemReconnectCapture::Totems.size(), 3u);
    EXPECT_EQ(Reconnecting->VisibilityUpdateCount, 1u);
    EXPECT_EQ(Reconnecting->TotemPacketsBeforeVisibility, 3u);

    CapturedTotemPacket const& p0 = TotemReconnectCapture::Totems[0];
    EXPECT_EQ(p0.Size, 17u);
    EXPECT_EQ(p0.Slot, 0u);
    EXPECT_EQ(p0.Guid, fireTotem->GetGUID().GetRawValue());
    EXPECT_EQ(p0.Duration, REMAINING_FIRE_MS);
    EXPECT_EQ(p0.SpellId, SPELL_FLAMETONGUE_TOTEM);
    EXPECT_TRUE(p0.AfterSelfCreate);

    CapturedTotemPacket const& p1 = TotemReconnectCapture::Totems[1];
    EXPECT_EQ(p1.Size, 17u);
    EXPECT_EQ(p1.Slot, 1u);
    EXPECT_EQ(p1.Guid, earthTotem->GetGUID().GetRawValue());
    EXPECT_EQ(p1.Duration, REMAINING_EARTH_MS);
    EXPECT_EQ(p1.SpellId, SPELL_STONESKIN_TOTEM);
    EXPECT_TRUE(p1.AfterSelfCreate);

    CapturedTotemPacket const& p2 = TotemReconnectCapture::Totems[2];
    EXPECT_EQ(p2.Size, 17u);
    EXPECT_EQ(p2.Slot, 2u);
    EXPECT_EQ(p2.Guid, ghoul->GetGUID().GetRawValue());
    EXPECT_EQ(p2.Duration, REMAINING_GHOUL_MS);
    EXPECT_EQ(p2.SpellId, SPELL_RAISE_DEAD_GHOUL);
    EXPECT_TRUE(p2.AfterSelfCreate);
}

TEST_F(ReconnectTotemTest, ReconnectSkipsZeroDurationTotemWhileSendingLiveOne)
{
    PlaceTotem(201, SUMMON_SLOT_TOTEM_FIRE, SPELL_FLAMETONGUE_TOTEM, 0);
    TestTotem* airTotem = PlaceTotem(202, SUMMON_SLOT_TOTEM_AIR, SPELL_WRATH_OF_AIR, REMAINING_AIR_MS);

    Reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(Reconnecting);

    ASSERT_EQ(TotemReconnectCapture::Totems.size(), 1u);
    CapturedTotemPacket const& p = TotemReconnectCapture::Totems[0];
    EXPECT_EQ(p.Slot, 3u);
    EXPECT_EQ(p.Guid, airTotem->GetGUID().GetRawValue());
    EXPECT_EQ(p.Duration, REMAINING_AIR_MS);
    EXPECT_EQ(p.SpellId, SPELL_WRATH_OF_AIR);
    EXPECT_TRUE(p.AfterSelfCreate);
    EXPECT_EQ(Reconnecting->TotemPacketsBeforeVisibility, 1u);
}
