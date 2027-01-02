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

#include "CreatureData.h"
#include "DBCStructure.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "TemporarySummon.h"
#include "TestPlayer.h"
#include "TotemPackets.h"
#include "Unit.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 SPELL_RAISE_DEAD_GHOUL = 46585;
constexpr uint32 GHOUL_DURATION         = 60000;

// Collects the SMSG_TOTEM_CREATED packets sent to Session (the test sessions have no socket).
class TotemCreatedCapture : public ServerScript
{
public:
    TotemCreatedCapture() : ServerScript("TotemCreatedCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == SMSG_TOTEM_CREATED)
            Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TotemCreatedCapture();
    }

    inline static TotemCreatedCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

// A summon that is not a totem, such as a death knight's ghoul
class TestSummon : public TempSummon
{
public:
    TestSummon(SummonPropertiesEntry const* properties, ObjectGuid owner, Map* map, ObjectGuid::LowType guidLow,
        CreatureTemplate const* creatureTemplate) : TempSummon(properties, owner)
    {
        Object::_Create(guidLow, creatureTemplate->Entry, HighGuid::Unit);
        m_creatureInfo = creatureTemplate;
        SetMap(map);
        SetPhaseMask(PHASEMASK_NORMAL, false);
        SetUInt32Value(UNIT_CREATED_BY_SPELL, SPELL_RAISE_DEAD_GHOUL);
        map->GetObjectsStore().Insert<Creature>(GetGUID(), this);
    }

    ~TestSummon() override { GetMap()->GetObjectsStore().Remove<Creature>(GetGUID()); }

    void UnSummon(Milliseconds /*msTime*/ = 0ms) override
    {
        ++UnSummonCount;
        PacketsSentBefore = TotemCreatedCapture::Sent.size();
    }

    uint32 UnSummonCount = 0;
    std::size_t PacketsSentBefore = 0;
};

class TotemFrameSummonTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        TotemCreatedCapture::EnsureRegistered();

        Owner = CreateTestPlayer(9701, "Owner");
        TotemCreatedCapture::Session = Owner->GetSession();
        TotemCreatedCapture::Sent.clear();
        ObjectAccessor::AddObject(static_cast<Player*>(Owner));

        _template = std::make_unique<CreatureTemplate>();
        _template->Entry = 26125;
    }

    void TearDown() override
    {
        if (Owner->m_mover != Owner)
            Owner->SetMover(Owner);

        Owner->SetCharmerGUID(ObjectGuid::Empty);
        for (TestPlayer* player : _extraPlayers)
        {
            for (ObjectGuid& slot : player->m_SummonSlot)
                slot.Clear();

            ObjectAccessor::RemoveObject(static_cast<Player*>(player));
        }
        _extraPlayers.clear();

        ObjectAccessor::RemoveObject(static_cast<Player*>(Owner));
        for (ObjectGuid& slot : Owner->m_SummonSlot)
            slot.Clear();

        _summons.clear();
        TotemCreatedCapture::Session = nullptr;
        TotemCreatedCapture::Sent.clear();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateExtraPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        ObjectAccessor::AddObject(static_cast<Player*>(player));
        _extraPlayers.push_back(player);
        return player;
    }

    TestSummon* SummonFor(TestPlayer* owner, ObjectGuid::LowType guidLow, uint32 slot)
    {
        auto properties = std::make_unique<SummonPropertiesEntry>();
        properties->Category = SUMMON_CATEGORY_ALLY;
        properties->Type = SUMMON_TYPE_GUARDIAN;
        properties->Slot = slot;

        _summons.push_back(std::make_unique<TestSummon>(properties.get(), owner->GetGUID(), GetTestMap(), guidLow,
            _template.get()));
        _properties.push_back(std::move(properties));
        _summons.back()->InitStats(GHOUL_DURATION);
        return _summons.back().get();
    }

    TestSummon* Summon(ObjectGuid::LowType guidLow, uint32 slot)
    {
        return SummonFor(Owner, guidLow, slot);
    }

    void ClickTotemFrame(uint8 slot)
    {
        WorldPacket packet(CMSG_TOTEM_DESTROYED, 1);
        packet << slot;
        WorldPackets::Totem::TotemDestroyed totemDestroyed(std::move(packet));
        totemDestroyed.Read();
        Owner->GetSession()->HandleTotemDestroyed(totemDestroyed);
    }

    TestPlayer* Owner = nullptr;

private:
    std::unique_ptr<CreatureTemplate> _template;
    std::vector<std::unique_ptr<SummonPropertiesEntry>> _properties;
    std::vector<std::unique_ptr<TestSummon>> _summons;
    std::vector<TestPlayer*> _extraPlayers;
};
}

// cppcheck-suppress syntaxError
TEST_F(TotemFrameSummonTest, SummonInATotemSlotShowsOnTheFrame)
{
    for (uint8 slot = SUMMON_SLOT_TOTEM_FIRE; slot < MAX_TOTEM_SLOT; ++slot)
    {
        TotemCreatedCapture::Sent.clear();
        TestSummon* summon = Summon(slot, slot);

        ASSERT_EQ(TotemCreatedCapture::Sent.size(), 1u);
        WorldPacket packet = TotemCreatedCapture::Sent.front();
        EXPECT_EQ(packet.size(), 17u);
        EXPECT_EQ(packet.read<uint8>(), slot - SUMMON_SLOT_TOTEM_FIRE);
        EXPECT_EQ(packet.read<uint64>(), summon->GetGUID().GetRawValue());
        EXPECT_EQ(packet.read<uint32>(), GHOUL_DURATION);
        EXPECT_EQ(packet.read<uint32>(), SPELL_RAISE_DEAD_GHOUL);
    }
}

// The client answers the removal of a unit that is still on its frame with CMSG_TOTEM_DESTROYED for the slot, so the
// new summon has to be on the frame before the old one goes.
TEST_F(TotemFrameSummonTest, ReplacementShowsOnTheFrameBeforeTheOldSummonGoes)
{
    TestSummon* oldSummon = Summon(1, SUMMON_SLOT_TOTEM_FIRE);
    TestSummon* newSummon = Summon(2, SUMMON_SLOT_TOTEM_FIRE);

    EXPECT_EQ(oldSummon->UnSummonCount, 1u);
    EXPECT_EQ(oldSummon->PacketsSentBefore, 2u);
    EXPECT_EQ(newSummon->UnSummonCount, 0u);
}

TEST_F(TotemFrameSummonTest, SummonIsDismissedFromTheFrame)
{
    TestSummon* summon = Summon(1, SUMMON_SLOT_TOTEM_FIRE);
    TestSummon* other = Summon(2, SUMMON_SLOT_TOTEM_EARTH);
    TestSummon* quest = Summon(3, SUMMON_SLOT_QUEST);

    ClickTotemFrame(0);

    EXPECT_EQ(summon->UnSummonCount, 1u);
    EXPECT_EQ(other->UnSummonCount, 0u);
    EXPECT_EQ(quest->UnSummonCount, 0u);
}

TEST_F(TotemFrameSummonTest, SummonIsDismissedWhileMovingAnotherUnitWithoutTouchingTheirs)
{
    TestPlayer* controlled = CreateExtraPlayer(9702, "Controlled");
    TestSummon* ownSummon = SummonFor(Owner, 10, SUMMON_SLOT_TOTEM_FIRE);
    TestSummon* otherSummon = SummonFor(controlled, 11, SUMMON_SLOT_TOTEM_FIRE);
    Owner->SetMover(controlled);

    ClickTotemFrame(0);

    EXPECT_EQ(ownSummon->UnSummonCount, 1u);
    EXPECT_EQ(otherSummon->UnSummonCount, 0u);
}

TEST_F(TotemFrameSummonTest, CharmedPlayerCannotDismissOwnSummon)
{
    TestPlayer* charmer = CreateExtraPlayer(9703, "Charmer");
    TestSummon* ownSummon = SummonFor(Owner, 12, SUMMON_SLOT_TOTEM_FIRE);
    Owner->SetCharmerGUID(charmer->GetGUID());

    ClickTotemFrame(0);

    EXPECT_EQ(ownSummon->UnSummonCount, 0u);
}
