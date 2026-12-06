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

#include "Opcodes.h"
#include <array>
#include <gtest/gtest.h>
#include <memory>

namespace
{
class OpcodeProcessingPlaceTest : public ::testing::Test
{
protected:
    static void SetUpTestSuite()
    {
        Table = std::make_unique<OpcodeTable>();
        Table->Initialize();
    }

    static void TearDownTestSuite()
    {
        Table.reset();
    }

    static std::unique_ptr<OpcodeTable> Table;
};

std::unique_ptr<OpcodeTable> OpcodeProcessingPlaceTest::Table;
}

// cppcheck-suppress syntaxError
TEST_F(OpcodeProcessingPlaceTest, ChannelListAndMemberCountAreThreadUnsafe)
{
    constexpr std::array<Opcodes, 2> opcodes =
    {
        CMSG_CHANNEL_DISPLAY_LIST,
        CMSG_GET_CHANNEL_MEMBER_COUNT
    };

    for (Opcodes opcode : opcodes)
    {
        ClientOpcodeHandler const* handler = (*Table)[opcode];
        ASSERT_NE(handler, nullptr) << "Missing handler for opcode " << uint16(opcode);
        EXPECT_EQ(handler->ProcessingPlace, PROCESS_THREADUNSAFE) << handler->Name;
    }
}

// cppcheck-suppress syntaxError
TEST_F(OpcodeProcessingPlaceTest, PetitionOpcodesAreThreadUnsafe)
{
    constexpr std::array<Opcodes, 9> opcodes =
    {
        CMSG_PETITION_SHOWLIST,
        CMSG_PETITION_BUY,
        CMSG_PETITION_SHOW_SIGNATURES,
        CMSG_PETITION_SIGN,
        MSG_PETITION_DECLINE,
        CMSG_OFFER_PETITION,
        CMSG_TURN_IN_PETITION,
        CMSG_PETITION_QUERY,
        MSG_PETITION_RENAME
    };

    for (Opcodes opcode : opcodes)
    {
        ClientOpcodeHandler const* handler = (*Table)[opcode];
        ASSERT_NE(handler, nullptr) << "Missing handler for opcode " << uint16(opcode);
        EXPECT_EQ(handler->ProcessingPlace, PROCESS_THREADUNSAFE) << handler->Name;
    }
}
