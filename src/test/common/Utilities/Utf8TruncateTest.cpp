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

#include "Util.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <string>

// Every character counts as one, also those that UTF-8 stores in four bytes
TEST(Utf8TruncateTest, CountsFourByteCharactersAsOne)
{
    std::string text;
    std::string expected;
    for (std::size_t i = 0; i < 6; ++i)
    {
        text += "\xF0\x9F\x98\x80";
        if (i < 4)
            expected += "\xF0\x9F\x98\x80";
    }

    utf8truncate(text, 4);
    EXPECT_EQ(text, expected);
}
