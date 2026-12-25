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
#include "Player.h"

namespace
{
constexpr uint8 TEST_BARBER_LEVEL = 80;
constexpr float TEST_BARBER_BASE_COST = 111173.0f;      // gtBarberShopCostBase at level 80

// Test-only BarberShopStyle rows for a male Tauren: style data 1 is the current look, 2 the new one
constexpr uint32 TEST_STYLE_ID_FIRST = 9701;
constexpr uint8 TEST_STYLE_CURRENT = 1;
constexpr uint8 TEST_STYLE_NEW = 2;

BarberShopStyleEntry const* FindTestStyle(uint32 type, uint8 data)
{
    for (uint32 id = TEST_STYLE_ID_FIRST; id < TEST_STYLE_ID_FIRST + 6; ++id)
        if (BarberShopStyleEntry const* style = sBarberShopStyleStore.LookupEntry(id))
            if (style->type == type && style->hair_id == data)
                return style;

    return nullptr;
}

void EnsureBarberShopDBC()
{
    static bool initialized = false;
    if (initialized)
        return;

    initialized = true;

    auto* base = new GtBarberShopCostBaseEntry{};
    base->cost = TEST_BARBER_BASE_COST;
    sGtBarberShopCostBaseStore.SetEntry(TEST_BARBER_LEVEL - 1, base);

    // BarberShopStyle.dbc cost modifiers: hair 1, facial hair 0.75, skin 0.5
    struct StyleRow
    {
        uint32 Type;
        float CostModifier;
    };

    StyleRow const rows[] = { { 0, 1.0f }, { 2, 0.75f }, { 3, 0.5f } };
    uint32 id = TEST_STYLE_ID_FIRST;
    for (StyleRow const& row : rows)
    {
        for (uint8 data : { TEST_STYLE_CURRENT, TEST_STYLE_NEW })
        {
            auto* style = new BarberShopStyleEntry{};
            style->Id = id;
            style->type = row.Type;
            style->costModifier = row.CostModifier;
            style->race = RACE_TAUREN;
            style->gender = GENDER_MALE;
            style->hair_id = data;
            sBarberShopStyleStore.SetEntry(id++, style);
        }
    }
}

class PlayerBarberShopCostTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EnsureBarberShopDBC();

        Tester = CreateTestPlayer(9701, "BarberTester");
        Tester->setRace(RACE_TAUREN);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 2, GENDER_MALE);
        Tester->SetUInt32Value(UNIT_FIELD_LEVEL, TEST_BARBER_LEVEL);
        Tester->SetByteValue(PLAYER_BYTES, 0, TEST_STYLE_CURRENT);      // skin
        Tester->SetByteValue(PLAYER_BYTES, 2, TEST_STYLE_CURRENT);      // hair style
        Tester->SetByteValue(PLAYER_BYTES, 3, TEST_STYLE_CURRENT);      // hair colour
        Tester->SetByteValue(PLAYER_BYTES_2, 0, TEST_STYLE_CURRENT);    // facial hair
    }

    uint32 Cost(uint8 hairStyle, uint8 hairColor, uint8 facialHair, uint8 skin)
    {
        return Tester->GetBarberShopCost(FindTestStyle(0, hairStyle), hairColor, FindTestStyle(2, facialHair),
            FindTestStyle(3, skin));
    }

    TestPlayer* Tester = nullptr;
};
}

TEST_F(PlayerBarberShopCostTest, FacialHairRoundsToNearest)
{
    // 83379.75 rounds up
    EXPECT_EQ(Cost(TEST_STYLE_CURRENT, TEST_STYLE_CURRENT, TEST_STYLE_NEW, TEST_STYLE_CURRENT), 83380u);
}

TEST_F(PlayerBarberShopCostTest, SkinColourUsesItsCostModifier)
{
    EXPECT_EQ(Cost(TEST_STYLE_CURRENT, TEST_STYLE_CURRENT, TEST_STYLE_CURRENT, TEST_STYLE_NEW), 55586u);
}

TEST_F(PlayerBarberShopCostTest, EachPartIsRoundedOnItsOwn)
{
    // A new hair style includes the colour: 111173 + 83380 + 55586
    EXPECT_EQ(Cost(TEST_STYLE_NEW, TEST_STYLE_NEW, TEST_STYLE_NEW, TEST_STYLE_NEW), 250139u);
}

TEST_F(PlayerBarberShopCostTest, StyleDataOverloadLooksUpTheStyles)
{
    BarberShopStyleEntry const* newSkin = FindTestStyle(3, TEST_STYLE_NEW);
    EXPECT_EQ(Tester->GetBarberShopCost(TEST_STYLE_NEW, TEST_STYLE_NEW, TEST_STYLE_NEW, newSkin), 250139u);
    EXPECT_EQ(Tester->GetBarberShopCost(TEST_STYLE_CURRENT, TEST_STYLE_CURRENT, TEST_STYLE_NEW), 83380u);
}

TEST_F(PlayerBarberShopCostTest, StyleDataOverloadRejectsUnknownStyles)
{
    EXPECT_EQ(Tester->GetBarberShopCost(TEST_STYLE_NEW + 1, TEST_STYLE_CURRENT, TEST_STYLE_CURRENT), 0xFFFFFFFFu);
}
