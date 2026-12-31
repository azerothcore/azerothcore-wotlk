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

#include "gtest/gtest.h"
#include "WardenPayloadMgr.h"
#include <string>

// The check request sends a payload's length in 1 byte.
TEST(WardenPayloadMgrTest, PayloadLongerThan255BytesIsRejected)
{
    WardenPayloadMgr payloadMgr;
    std::string const payload(256, 'a');

    EXPECT_FALSE(payloadMgr.RegisterPayload(payload, WardenPayloadMgr::WardenPayloadOffsetMin));
    EXPECT_EQ(payloadMgr.GetPayloadById(WardenPayloadMgr::WardenPayloadOffsetMin), nullptr);
    EXPECT_EQ(payloadMgr.RegisterPayload(payload), 0);
    EXPECT_TRUE(payloadMgr.CachedChecks.empty());
}
