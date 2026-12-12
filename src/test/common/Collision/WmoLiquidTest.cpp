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

#include "WorldModel.h"

#include "VMapDefinitions.h"
#include "gtest/gtest.h"

namespace
{
    VMAP::WmoLiquid MakeSingleTileLiquid(float h00, float h10, float h01, float h11, uint8 tileFlag = 0x00)
    {
        VMAP::WmoLiquid liquid(1, 1, G3D::Vector3(0.0f, 0.0f, 0.0f), 1);
        float* heights = liquid.GetHeightStorage();
        // rowOffset = iTilesX + 1 = 2; index = tx + ty * rowOffset
        heights[0] = h00; // (0, 0)
        heights[1] = h10; // (1, 0)
        heights[2] = h01; // (0, 1)
        heights[3] = h11; // (1, 1)
        liquid.GetFlagsStorage()[0] = tileFlag;
        return liquid;
    }
}

TEST(WmoLiquidTest, BilinearInterpolationOnSaddleTile)
{
    // Non-planar saddle: (0,0)=0, (1,0)=10, (0,1)=10, (1,1)=0.
    // Bilinear interpolation at the center gives 5.0; a 2-triangle split along (0,0)-(1,1) gives 0.0.
    VMAP::WmoLiquid liquid = MakeSingleTileLiquid(0.0f, 10.0f, 10.0f, 0.0f);
    float height = 0.0f;

    ASSERT_TRUE(liquid.GetLiquidHeight(G3D::Vector3(0.5f * LIQUID_TILE_SIZE, 0.5f * LIQUID_TILE_SIZE, 0.0f), height));
    EXPECT_NEAR(height, 5.0f, 1e-4f);

    // Corners (staying inside [0, 1)^2)
    ASSERT_TRUE(liquid.GetLiquidHeight(G3D::Vector3(0.0f, 0.0f, 0.0f), height));
    EXPECT_NEAR(height, 0.0f, 1e-4f);

    ASSERT_TRUE(liquid.GetLiquidHeight(G3D::Vector3(0.999f * LIQUID_TILE_SIZE, 0.0f, 0.0f), height));
    EXPECT_NEAR(height, 9.99f, 1e-2f);

    ASSERT_TRUE(liquid.GetLiquidHeight(G3D::Vector3(0.0f, 0.999f * LIQUID_TILE_SIZE, 0.0f), height));
    EXPECT_NEAR(height, 9.99f, 1e-2f);

    ASSERT_TRUE(liquid.GetLiquidHeight(G3D::Vector3(0.999f * LIQUID_TILE_SIZE, 0.999f * LIQUID_TILE_SIZE, 0.0f), height));
    EXPECT_NEAR(height, 0.02f, 1e-2f);

    // Edge midpoints
    ASSERT_TRUE(liquid.GetLiquidHeight(G3D::Vector3(0.5f * LIQUID_TILE_SIZE, 0.0f, 0.0f), height));
    EXPECT_NEAR(height, 5.0f, 1e-4f);

    ASSERT_TRUE(liquid.GetLiquidHeight(G3D::Vector3(0.0f, 0.5f * LIQUID_TILE_SIZE, 0.0f), height));
    EXPECT_NEAR(height, 5.0f, 1e-4f);

    // Asymmetric interior point (dx=0.25, dy=0.75):
    // near0 = 0 + (10 - 0)*0.25 = 2.5; near1 = 10 + (0 - 10)*0.25 = 7.5;
    // height = 2.5 + (7.5 - 2.5)*0.75 = 6.25
    ASSERT_TRUE(liquid.GetLiquidHeight(G3D::Vector3(0.25f * LIQUID_TILE_SIZE, 0.75f * LIQUID_TILE_SIZE, 0.0f), height));
    EXPECT_NEAR(height, 6.25f, 1e-4f);
}

TEST(WmoLiquidTest, DisabledAndOutOfBoundsTilesReturnFalse)
{
    VMAP::WmoLiquid disabled = MakeSingleTileLiquid(5.0f, 5.0f, 5.0f, 5.0f, 0x0F);
    float height = -1.0f;
    EXPECT_FALSE(disabled.GetLiquidHeight(G3D::Vector3(0.5f * LIQUID_TILE_SIZE, 0.5f * LIQUID_TILE_SIZE, 0.0f), height));

    VMAP::WmoLiquid valid = MakeSingleTileLiquid(5.0f, 5.0f, 5.0f, 5.0f, 0x00);
    EXPECT_FALSE(valid.GetLiquidHeight(G3D::Vector3(-0.1f, 0.5f * LIQUID_TILE_SIZE, 0.0f), height));
    EXPECT_FALSE(valid.GetLiquidHeight(G3D::Vector3(1.1f * LIQUID_TILE_SIZE, 0.5f * LIQUID_TILE_SIZE, 0.0f), height));
}
