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

#include "BattlegroundSA.h"
#include "gtest/gtest.h"

TEST(BattlegroundSATest, SpiritGuideOrientationsMatchTheGraveyards)
{
    EXPECT_FLOAT_EQ(BG_SA_GYOrientation[BG_SA_BEACH_GY], 6.202f);
    EXPECT_FLOAT_EQ(BG_SA_GYOrientation[BG_SA_DEFENDER_LAST_GY], 6.148f);
    EXPECT_FLOAT_EQ(BG_SA_GYOrientation[BG_SA_RIGHT_CAPTURABLE_GY], 1.926f);
    EXPECT_FLOAT_EQ(BG_SA_GYOrientation[BG_SA_LEFT_CAPTURABLE_GY], 3.917f);
    EXPECT_FLOAT_EQ(BG_SA_GYOrientation[BG_SA_CENTRAL_CAPTURABLE_GY], 3.104f);
}
