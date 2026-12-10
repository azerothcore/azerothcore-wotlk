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

#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "WorldSession.h"
#include "gtest/gtest.h"
#include <array>

namespace
{
constexpr time_t TELEPORT_START = 1000;

constexpr std::array<uint16, 12> CACHE_QUERY_OPCODES =
{
    CMSG_NAME_QUERY, CMSG_PET_NAME_QUERY, CMSG_ITEM_QUERY_SINGLE, CMSG_ITEM_NAME_QUERY,
    CMSG_ITEM_TEXT_QUERY, CMSG_PAGE_TEXT_QUERY, CMSG_QUEST_QUERY, CMSG_GAMEOBJECT_QUERY,
    CMSG_CREATURE_QUERY, CMSG_NPC_TEXT_QUERY, CMSG_PETITION_QUERY, CMSG_ARENA_TEAM_QUERY
};

constexpr std::array<uint16, 5> OLD_MAP_OPCODES =
{
    MSG_MOVE_START_FORWARD, CMSG_CAST_SPELL, CMSG_MESSAGECHAT, CMSG_SET_SELECTION, CMSG_GOSSIP_HELLO
};

class FarTeleportSessionTest : public IntegrationTestFixture
{
protected:
    TestPlayer* CreateFarTeleportingPlayer()
    {
        TestPlayer* player = CreateTestPlayer();
        player->RemoveFromWorld();
        player->SetSemaphoreTeleportFar(TELEPORT_START);
        return player;
    }
};
}

TEST_F(FarTeleportSessionTest, CacheQueriesWaitForWorldportAck)
{
    WorldSession* session = CreateFarTeleportingPlayer()->GetSession();

    for (uint16 opcode : CACHE_QUERY_OPCODES)
        EXPECT_TRUE(session->ShouldRequeueDuringFarTeleport(opcode)) << "opcode " << opcode;
}

TEST_F(FarTeleportSessionTest, OldMapPacketsAreNotKept)
{
    WorldSession* session = CreateFarTeleportingPlayer()->GetSession();

    for (uint16 opcode : OLD_MAP_OPCODES)
        EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(opcode)) << "opcode " << opcode;

    // handled during a transfer already (STATUS_TRANSFER / STATUS_AUTHED)
    EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(MSG_MOVE_WORLDPORT_ACK));
    EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(CMSG_GUILD_QUERY));
}

TEST_F(FarTeleportSessionTest, CacheQueriesRunNormallyOutsideFarTeleport)
{
    TestPlayer* player = CreateTestPlayer();
    WorldSession* session = player->GetSession();

    // in world: handled right away
    EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(CMSG_NAME_QUERY));

    // delayed teleport: still in world until the end of its update
    player->SetSemaphoreTeleportFar(TELEPORT_START);
    EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(CMSG_NAME_QUERY));

    // out of world without a far teleport (e.g. still loading at login)
    player->SetSemaphoreTeleportFar(0);
    player->RemoveFromWorld();
    EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(CMSG_NAME_QUERY));
}

TEST_F(FarTeleportSessionTest, NoPlayerNeverRequeues)
{
    WorldSession session(2, "noplayer", 0, nullptr, SEC_PLAYER, EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0,
        false, false, 0);

    EXPECT_FALSE(session.ShouldRequeueDuringFarTeleport(CMSG_NAME_QUERY));
}

TEST_F(FarTeleportSessionTest, FarTeleportTimesOutAtTheLimit)
{
    WorldSession* session = CreateFarTeleportingPlayer()->GetSession();

    EXPECT_FALSE(session->IsFarTeleportTimedOut(TELEPORT_START, 60));
    EXPECT_FALSE(session->IsFarTeleportTimedOut(TELEPORT_START + 59, 60));
    EXPECT_TRUE(session->IsFarTeleportTimedOut(TELEPORT_START + 60, 60));
    EXPECT_TRUE(session->IsFarTeleportTimedOut(TELEPORT_START + 3600, 60));

    // 0 disables the limit
    EXPECT_FALSE(session->IsFarTeleportTimedOut(TELEPORT_START + 3600, 0));
}

TEST_F(FarTeleportSessionTest, NoTimeoutWithoutPendingTransfer)
{
    TestPlayer* player = CreateFarTeleportingPlayer();
    WorldSession* session = player->GetSession();

    // acknowledged
    player->SetSemaphoreTeleportFar(0);
    EXPECT_FALSE(session->IsFarTeleportTimedOut(TELEPORT_START + 3600, 60));

    WorldSession noPlayer(2, "noplayer", 0, nullptr, SEC_PLAYER, EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0,
        false, false, 0);
    EXPECT_FALSE(noPlayer.IsFarTeleportTimedOut(TELEPORT_START + 3600, 60));
}
