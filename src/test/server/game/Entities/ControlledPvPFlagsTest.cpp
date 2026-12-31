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

#include "DBCStores.h"
#include "IntegrationTestFixture.h"
#include <gtest/gtest.h>

namespace
{
constexpr uint32 TEST_AREA_PLAIN     = 5201;
constexpr uint32 TEST_AREA_SANCTUARY = 5202;
constexpr uint32 TEST_AREA_ARENA     = 5203;

AreaTableEntry* MakeAreaEntry(uint32 id, uint32 flags)
{
    AreaTableEntry* entry = new AreaTableEntry();
    entry->ID = id;
    entry->flags = flags;
    return entry;
}

class ControlledPvPFlagsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        sAreaTableStore.SetEntry(TEST_AREA_PLAIN, MakeAreaEntry(TEST_AREA_PLAIN, 0));
        sAreaTableStore.SetEntry(TEST_AREA_SANCTUARY, MakeAreaEntry(TEST_AREA_SANCTUARY, AREA_FLAG_SANCTUARY));
        sAreaTableStore.SetEntry(TEST_AREA_ARENA, MakeAreaEntry(TEST_AREA_ARENA, AREA_FLAG_ARENA));

        Owner = CreatePlayer(1, "Owner");
        Enemy = CreatePlayer(2, "Enemy");
        OwnPet = CreateControlled(11, Owner);
    }

    void TearDown() override
    {
        for (Unit* unit : Units)
            unit->m_Controlled.clear();

        sAreaTableStore.SetEntry(TEST_AREA_PLAIN, nullptr);
        sAreaTableStore.SetEntry(TEST_AREA_SANCTUARY, nullptr);
        sAreaTableStore.SetEntry(TEST_AREA_ARENA, nullptr);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        Units.push_back(player);
        return player;
    }

    TestCreature* CreateControlled(ObjectGuid::LowType guidLow, Unit* owner)
    {
        TestCreature* creature = CreateTestCreature(guidLow, 12345 + guidLow, TEST_FACTION_HOSTILE_TO_MONSTERS);
        creature->SetOwnerGUID(owner->GetGUID());
        owner->m_Controlled.insert(creature);
        Units.push_back(creature);
        return creature;
    }

    static uint8 PvPFlags(Unit const* unit) { return unit->GetByteValue(UNIT_FIELD_BYTES_2, 1); }

    TestPlayer* Owner = nullptr;
    TestPlayer* Enemy = nullptr;
    TestCreature* OwnPet = nullptr;
    std::vector<Unit*> Units;
};
}

// cppcheck-suppress syntaxError
TEST_F(ControlledPvPFlagsTest, PetFollowsItsOwnerIntoAndOutOfASanctuary)
{
    Owner->SetPvP(true);

    Owner->UpdateArea(TEST_AREA_SANCTUARY);
    EXPECT_EQ(PvPFlags(Owner), UNIT_BYTE2_FLAG_PVP | UNIT_BYTE2_FLAG_SANCTUARY);
    EXPECT_EQ(PvPFlags(OwnPet), UNIT_BYTE2_FLAG_PVP | UNIT_BYTE2_FLAG_SANCTUARY);

    Owner->UpdateArea(TEST_AREA_PLAIN);
    EXPECT_EQ(PvPFlags(Owner), UNIT_BYTE2_FLAG_PVP);
    EXPECT_EQ(PvPFlags(OwnPet), UNIT_BYTE2_FLAG_PVP);
}

TEST_F(ControlledPvPFlagsTest, PetSummonedInASanctuaryLosesTheFlagOutside)
{
    Owner->UpdateArea(TEST_AREA_SANCTUARY);
    OwnPet->SetByteValue(UNIT_FIELD_BYTES_2, 1, PvPFlags(Owner)); // what summoning does

    Owner->UpdateArea(TEST_AREA_PLAIN);
    EXPECT_EQ(PvPFlags(OwnPet), 0);
}

TEST_F(ControlledPvPFlagsTest, ElementalOfATotemFollowsThePlayer)
{
    TestCreature* totem = CreateControlled(12, Owner);
    totem->AddUnitTypeMask(UNIT_MASK_TOTEM);
    TestCreature* elemental = CreateControlled(13, totem);

    Owner->UpdateArea(TEST_AREA_SANCTUARY);
    EXPECT_EQ(PvPFlags(elemental), UNIT_BYTE2_FLAG_SANCTUARY);

    Owner->UpdateArea(TEST_AREA_PLAIN);
    EXPECT_EQ(PvPFlags(elemental), 0);

    Owner->UpdateArea(TEST_AREA_ARENA);
    EXPECT_EQ(PvPFlags(elemental), UNIT_BYTE2_FLAG_FFA_PVP);

    Owner->UpdateArea(TEST_AREA_PLAIN);
    EXPECT_EQ(PvPFlags(elemental), 0);
}

TEST_F(ControlledPvPFlagsTest, OnlyCreaturesUnderThePlayersOwnControlFollow)
{
    TestCreature* petCharmedByEnemy = CreateControlled(12, Owner);
    petCharmedByEnemy->SetGuidValue(UNIT_FIELD_CHARMEDBY, Enemy->GetGUID());

    TestCreature* petCharmedByOwner = CreateControlled(13, Enemy);
    petCharmedByOwner->SetGuidValue(UNIT_FIELD_CHARMEDBY, Owner->GetGUID());
    Owner->m_Controlled.insert(petCharmedByOwner);

    // A charmed player has an area of their own.
    TestPlayer* charmedPlayer = CreatePlayer(3, "Charmed");
    charmedPlayer->SetGuidValue(UNIT_FIELD_CHARMEDBY, Owner->GetGUID());
    Owner->m_Controlled.insert(charmedPlayer);

    Owner->UpdateArea(TEST_AREA_SANCTUARY);
    EXPECT_TRUE(petCharmedByOwner->IsInSanctuary());
    EXPECT_FALSE(petCharmedByEnemy->IsInSanctuary());
    EXPECT_FALSE(charmedPlayer->IsInSanctuary());
}

TEST_F(ControlledPvPFlagsTest, FreeForAllAreaKeepsTheOtherFlagsOfAPet)
{
    Owner->SetPvP(true);

    Owner->UpdateArea(TEST_AREA_ARENA);
    EXPECT_EQ(PvPFlags(Owner), UNIT_BYTE2_FLAG_PVP | UNIT_BYTE2_FLAG_FFA_PVP);
    EXPECT_EQ(PvPFlags(OwnPet), UNIT_BYTE2_FLAG_PVP | UNIT_BYTE2_FLAG_FFA_PVP);

    Owner->UpdateArea(TEST_AREA_PLAIN);
    EXPECT_EQ(PvPFlags(Owner), UNIT_BYTE2_FLAG_PVP);
    EXPECT_EQ(PvPFlags(OwnPet), UNIT_BYTE2_FLAG_PVP);
}

TEST_F(ControlledPvPFlagsTest, GameMasterModeInAFreeForAllAreaCoversThePet)
{
    Owner->SetPvP(true);
    Owner->UpdateArea(TEST_AREA_ARENA);

    Owner->SetGameMaster(true);
    EXPECT_EQ(PvPFlags(Owner), UNIT_BYTE2_FLAG_PVP);
    EXPECT_EQ(PvPFlags(OwnPet), UNIT_BYTE2_FLAG_PVP);

    Owner->SetGameMaster(false);
    EXPECT_EQ(PvPFlags(Owner), UNIT_BYTE2_FLAG_PVP | UNIT_BYTE2_FLAG_FFA_PVP);
    EXPECT_EQ(PvPFlags(OwnPet), UNIT_BYTE2_FLAG_PVP | UNIT_BYTE2_FLAG_FFA_PVP);
}

TEST_F(ControlledPvPFlagsTest, SpectatorModeOnAFreeForAllRealmCoversThePet)
{
    ON_CALL(*GetWorldMock(), IsFFAPvPRealm()).WillByDefault(Return(true));
    Owner->UpdateArea(TEST_AREA_PLAIN);
    ASSERT_EQ(PvPFlags(OwnPet), UNIT_BYTE2_FLAG_FFA_PVP);

    Owner->SetIsSpectator(true);
    EXPECT_EQ(PvPFlags(Owner), 0);
    EXPECT_EQ(PvPFlags(OwnPet), 0);

    Owner->SetIsSpectator(false);
    EXPECT_EQ(PvPFlags(Owner), UNIT_BYTE2_FLAG_FFA_PVP);
    EXPECT_EQ(PvPFlags(OwnPet), UNIT_BYTE2_FLAG_FFA_PVP);
}
