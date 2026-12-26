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
#include "IntegrationTestFixture.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "PetPackets.h"
#include "Player.h"
#include "SharedDefines.h"
#include "TemporarySummon.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <gtest/gtest.h>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 ENTRY_BOMBAY_CAT   = 7385;
constexpr uint32 ENTRY_GOLDEN_HARE  = 15923;
constexpr uint32 ENTRY_QUEST_HUNTER = 28214;

class TestMinion : public Minion
{
public:
    TestMinion(SummonPropertiesEntry const* properties, ObjectGuid owner, Map* map, ObjectGuid::LowType guidLow,
        CreatureTemplate const* creatureTemplate) : Minion(properties, owner)
    {
        Object::_Create(guidLow, creatureTemplate->Entry, HighGuid::Unit);
        m_creatureInfo = creatureTemplate;
        SetMap(map);
        SetPhaseMask(PHASEMASK_NORMAL, false);
        map->GetObjectsStore().Insert<Creature>(GetGUID(), this);
    }

    ~TestMinion() override { GetMap()->GetObjectsStore().Remove<Creature>(GetGUID()); }

    void UnSummon(Milliseconds /*msTime*/ = 0ms) override { ++UnSummonCount; }

    uint32 UnSummonCount = 0;
};

class CritterSummonSlotTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Owner = CreateTestPlayer(9751, "Owner");
        ObjectAccessor::AddObject(static_cast<Player*>(Owner));
    }

    void TearDown() override
    {
        for (std::unique_ptr<TestMinion>& minion : _minions)
            if (Owner->m_Controlled.find(minion.get()) != Owner->m_Controlled.end())
                Owner->SetMinion(minion.get(), false);

        for (ObjectGuid& slot : Owner->m_SummonSlot)
            slot.Clear();

        Owner->SetCritterGUID(ObjectGuid::Empty);
        ObjectAccessor::RemoveObject(static_cast<Player*>(Owner));
        _minions.clear();
        _properties.clear();
        _templates.clear();

        IntegrationTestFixture::TearDown();
    }

    TestMinion* SummonMinion(ObjectGuid::LowType guidLow, uint32 entry, uint32 type, uint32 slot,
        uint32 duration = 0)
    {
        auto creatureTemplate = std::make_unique<CreatureTemplate>();
        creatureTemplate->Entry = entry;

        auto properties = std::make_unique<SummonPropertiesEntry>();
        properties->Category = SUMMON_CATEGORY_ALLY;
        properties->Type = type;
        properties->Slot = slot;

        auto minion = std::make_unique<TestMinion>(properties.get(), Owner->GetGUID(), GetTestMap(), guidLow,
            creatureTemplate.get());
        TestMinion* raw = minion.get();

        _templates.push_back(std::move(creatureTemplate));
        _properties.push_back(std::move(properties));
        _minions.push_back(std::move(minion));

        raw->InitStats(duration);
        return raw;
    }

    void DismissCritter(ObjectGuid guid)
    {
        WorldPacket packet(CMSG_DISMISS_CRITTER, 8);
        packet << guid;
        WorldPackets::Pet::DismissCritter dismiss(std::move(packet));
        dismiss.Read();
        Owner->GetSession()->HandleDismissCritter(dismiss);
    }

    TestPlayer* Owner = nullptr;

private:
    std::vector<std::unique_ptr<CreatureTemplate>> _templates;
    std::vector<std::unique_ptr<SummonPropertiesEntry>> _properties;
    std::vector<std::unique_ptr<TestMinion>> _minions;
};
}

// cppcheck-suppress syntaxError
TEST_F(CritterSummonSlotTest, FigurineLeavesCompanionLinkAndDismissIntact)
{
    TestMinion* companion = SummonMinion(1, ENTRY_BOMBAY_CAT, SUMMON_TYPE_MINIPET, SUMMON_SLOT_MINIPET);
    ASSERT_EQ(Owner->GetCritterGUID(), companion->GetGUID());

    TestMinion* figurine = SummonMinion(2, ENTRY_GOLDEN_HARE, SUMMON_TYPE_MINIPET, SUMMON_SLOT_PET, 30000);
    EXPECT_EQ(Owner->GetCritterGUID(), companion->GetGUID());

    Owner->SetMinion(figurine, false);
    EXPECT_EQ(Owner->GetCritterGUID(), companion->GetGUID());

    DismissCritter(companion->GetGUID());
    EXPECT_EQ(companion->UnSummonCount, 1u);

    Owner->SetMinion(companion, false);
    EXPECT_TRUE(Owner->GetCritterGUID().IsEmpty());
}

TEST_F(CritterSummonSlotTest, QuestPetLeavesCompanionLinkIntact)
{
    TestMinion* companion = SummonMinion(1, ENTRY_BOMBAY_CAT, SUMMON_TYPE_MINIPET, SUMMON_SLOT_MINIPET);
    ASSERT_EQ(Owner->GetCritterGUID(), companion->GetGUID());

    TestMinion* questPet = SummonMinion(2, ENTRY_QUEST_HUNTER, SUMMON_TYPE_MINIPET, SUMMON_SLOT_QUEST, 300000);
    EXPECT_EQ(Owner->GetCritterGUID(), companion->GetGUID());
    EXPECT_EQ(Owner->m_SummonSlot[SUMMON_SLOT_MINIPET], companion->GetGUID());
    EXPECT_EQ(Owner->m_SummonSlot[SUMMON_SLOT_QUEST], questPet->GetGUID());

    Owner->SetMinion(questPet, false);
    EXPECT_EQ(Owner->GetCritterGUID(), companion->GetGUID());
}

TEST_F(CritterSummonSlotTest, NonSlotMinipetAloneDoesNotSetCritter)
{
    TestMinion* figurine = SummonMinion(1, ENTRY_GOLDEN_HARE, SUMMON_TYPE_MINIPET, SUMMON_SLOT_PET, 30000);
    EXPECT_TRUE(Owner->GetCritterGUID().IsEmpty());

    DismissCritter(figurine->GetGUID());
    EXPECT_EQ(figurine->UnSummonCount, 0u);

    TestMinion* questPet = SummonMinion(2, ENTRY_QUEST_HUNTER, SUMMON_TYPE_MINIPET, SUMMON_SLOT_QUEST, 300000);
    EXPECT_TRUE(Owner->GetCritterGUID().IsEmpty());

    Owner->SetMinion(figurine, false);
    Owner->SetMinion(questPet, false);
    EXPECT_TRUE(Owner->GetCritterGUID().IsEmpty());
}

TEST_F(CritterSummonSlotTest, SlotMinipetSetsAndClearsCritterRegardlessOfType)
{
    TestMinion* slotMinion = SummonMinion(1, ENTRY_BOMBAY_CAT, SUMMON_TYPE_NONE, SUMMON_SLOT_MINIPET);
    EXPECT_EQ(Owner->GetCritterGUID(), slotMinion->GetGUID());

    Owner->SetMinion(slotMinion, false);
    EXPECT_TRUE(Owner->GetCritterGUID().IsEmpty());
}
