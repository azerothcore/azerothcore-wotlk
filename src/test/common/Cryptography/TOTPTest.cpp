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

#include "StringFormat.h"
#include "TOTP.h"
#include "Timer.h"
#include "gtest/gtest.h"
#include <string>
#include <string_view>

namespace
{
    Acore::Crypto::TOTP::Secret MakeTestSecret()
    {
        return Acore::Crypto::TOTP::Secret(20, 0x35);
    }

    uint32 PickInvalidNumericToken(Acore::Crypto::TOTP::Secret const& secret)
    {
        time_t const now = GetEpochTime().count();
        uint32 const prev = Acore::Crypto::TOTP::GenerateToken(secret, now - 30);
        uint32 const curr = Acore::Crypto::TOTP::GenerateToken(secret, now);
        uint32 const next = Acore::Crypto::TOTP::GenerateToken(secret, now + 30);

        uint32 candidate = (curr + 1) % 1000000;
        while (candidate == prev || candidate == curr || candidate == next)
            candidate = (candidate + 1) % 1000000;

        return candidate;
    }
}

TEST(TOTPTest, ValidateTokenAcceptsValidNumericString)
{
    Acore::Crypto::TOTP::Secret const secret = MakeTestSecret();
    uint32 const current = Acore::Crypto::TOTP::GenerateToken(secret, GetEpochTime().count());

    EXPECT_TRUE(Acore::Crypto::TOTP::ValidateToken(secret, Acore::StringFormat("{:06}", current)));
    EXPECT_TRUE(Acore::Crypto::TOTP::ValidateToken(secret, std::to_string(current)));
}

TEST(TOTPTest, ValidateTokenRejectsEmptyAndNonNumericStrings)
{
    Acore::Crypto::TOTP::Secret const secret = MakeTestSecret();
    uint32 const current = Acore::Crypto::TOTP::GenerateToken(secret, GetEpochTime().count());
    std::string const validStr = Acore::StringFormat("{:06}", current);

    EXPECT_FALSE(Acore::Crypto::TOTP::ValidateToken(secret, std::string_view("")));
    EXPECT_FALSE(Acore::Crypto::TOTP::ValidateToken(secret, std::string_view("abcdef")));
    EXPECT_FALSE(Acore::Crypto::TOTP::ValidateToken(secret, std::string_view("12a456")));
    EXPECT_FALSE(Acore::Crypto::TOTP::ValidateToken(secret, std::string(" ") + validStr));
    EXPECT_FALSE(Acore::Crypto::TOTP::ValidateToken(secret, validStr + " "));
    EXPECT_FALSE(Acore::Crypto::TOTP::ValidateToken(secret, std::string("+") + validStr));
    EXPECT_FALSE(Acore::Crypto::TOTP::ValidateToken(secret, std::string_view("-1")));
    EXPECT_FALSE(Acore::Crypto::TOTP::ValidateToken(secret, std::string_view("9999999999999999")));
    EXPECT_FALSE(Acore::Crypto::TOTP::ValidateToken(secret, std::string_view("4294967296")));

    std::string withNull = validStr;
    withNull.push_back('\0');
    EXPECT_FALSE(Acore::Crypto::TOTP::ValidateToken(secret, std::string_view(withNull.data(), withNull.size())));
}

TEST(TOTPTest, ValidateTokenRejectsWrongNumericString)
{
    Acore::Crypto::TOTP::Secret const secret = MakeTestSecret();
    uint32 const wrong = PickInvalidNumericToken(secret);

    EXPECT_FALSE(Acore::Crypto::TOTP::ValidateToken(secret, Acore::StringFormat("{:06}", wrong)));
}
