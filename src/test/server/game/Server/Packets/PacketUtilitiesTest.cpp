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

#include "ByteBuffer.h"
#include "GuildPackets.h"
#include "Opcodes.h"
#include "PacketUtilities.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"
#include <string>

namespace
{
ByteBuffer MakeCStringBuffer(std::string const& text)
{
    ByteBuffer buffer;
    buffer << text;
    return buffer;
}
}

TEST(PacketUtilitiesTest, StringAcceptsUpToMaxByteSize)
{
    std::string const maxPlain(128, 'a');
    ByteBuffer buffer = MakeCStringBuffer(maxPlain);

    WorldPackets::String<128, WorldPackets::Strings::NoHyperlinks> str;
    ASSERT_NO_THROW(buffer >> str);
    EXPECT_EQ(std::string_view(str), maxPlain);
    EXPECT_EQ(buffer.rpos(), buffer.size());
}

TEST(PacketUtilitiesTest, StringAcceptsEmpty)
{
    ByteBuffer buffer = MakeCStringBuffer("");

    WorldPackets::String<128, WorldPackets::Strings::NoHyperlinks> str;
    ASSERT_NO_THROW(buffer >> str);
    EXPECT_TRUE(str.empty());
    EXPECT_EQ(buffer.rpos(), buffer.size());
}

TEST(PacketUtilitiesTest, StringRejectsOneByteOverLimit)
{
    ByteBuffer buffer = MakeCStringBuffer(std::string(129, 'a'));

    WorldPackets::String<128, WorldPackets::Strings::NoHyperlinks> str;
    EXPECT_THROW(buffer >> str, WorldPackets::InvalidStringValueException);
}

TEST(PacketUtilitiesTest, StringRejectsOversizedWithHyperlinkOrInvalidUtf8)
{
    {
        std::string text(290, 'a');
        text += "|cffff0000";
        ByteBuffer buffer = MakeCStringBuffer(text);

        WorldPackets::String<128, WorldPackets::Strings::NoHyperlinks> str;
        EXPECT_THROW(buffer >> str, WorldPackets::InvalidStringValueException);
    }

    {
        std::string text(298, 'a');
        text += "\xff\xfe";
        ByteBuffer buffer = MakeCStringBuffer(text);

        WorldPackets::String<128, WorldPackets::Strings::NoHyperlinks> str;
        EXPECT_THROW(buffer >> str, WorldPackets::InvalidStringValueException);
    }
}

TEST(PacketUtilitiesTest, StringShortWithHyperlinkStillThrowsIllegalHyperlink)
{
    ByteBuffer buffer = MakeCStringBuffer("hello |cffff0000world|r");

    WorldPackets::String<128, WorldPackets::Strings::NoHyperlinks> str;
    EXPECT_THROW(buffer >> str, WorldPackets::IllegalHyperlinkException);
}

TEST(PacketUtilitiesTest, StringShortWithInvalidUtf8StillThrowsInvalidUtf8)
{
    ByteBuffer buffer = MakeCStringBuffer("hello \xff\xfe");

    WorldPackets::String<128, WorldPackets::Strings::NoHyperlinks> str;
    EXPECT_THROW(buffer >> str, WorldPackets::InvalidUtf8ValueException);
}

TEST(PacketUtilitiesTest, StringRawBytesEnforcesMaxByteSize)
{
    {
        std::string const raw(16, '\xff');
        ByteBuffer buffer = MakeCStringBuffer(raw);

        WorldPackets::String<16, WorldPackets::Strings::RawBytes> str;
        ASSERT_NO_THROW(buffer >> str);
        EXPECT_EQ(std::string_view(str), raw);
    }

    {
        ByteBuffer buffer = MakeCStringBuffer(std::string(17, '\xff'));

        WorldPackets::String<16, WorldPackets::Strings::RawBytes> str;
        EXPECT_THROW(buffer >> str, WorldPackets::InvalidStringValueException);
    }
}

TEST(PacketUtilitiesTest, GuildPacketReadRejectsOversizedString)
{
    WorldPacket data(CMSG_GUILD_MOTD, 200);
    data << std::string(129, 'm');

    WorldPackets::Guild::GuildUpdateMotdText packet(std::move(data));
    EXPECT_THROW(packet.Read(), WorldPackets::InvalidStringValueException);
}

TEST(PacketUtilitiesTest, Utf8LengthAcceptsMultiByteCharactersWithinCharacterLimit)
{
    // 15 two-byte Cyrillic characters (30 bytes) fit a 15-character guild rank name.
    std::string rankName;
    for (int i = 0; i < 15; ++i)
        rankName += "\xD0\xAF";

    WorldPacket data(CMSG_GUILD_ADD_RANK, 64);
    data << rankName;

    WorldPackets::Guild::GuildAddRank packet(std::move(data));
    ASSERT_NO_THROW(packet.Read());
    EXPECT_EQ(std::string_view(packet.Name), rankName);

    // 16 two-byte Cyrillic characters (32 bytes) exceed the 15-character limit.
    std::string tooLongRank = rankName + "\xD0\xAF";
    WorldPacket tooLongData(CMSG_GUILD_ADD_RANK, 64);
    tooLongData << tooLongRank;

    WorldPackets::Guild::GuildAddRank tooLongPacket(std::move(tooLongData));
    EXPECT_THROW(tooLongPacket.Read(), WorldPackets::InvalidStringValueException);
}

TEST(PacketUtilitiesTest, Utf8LengthRejectsInvalidUtf8Directly)
{
    EXPECT_THROW(WorldPackets::Strings::Utf8Length<16>::Validate("bad\xff\xfe"),
                 WorldPackets::InvalidUtf8ValueException);
}

TEST(PacketUtilitiesTest, GuildMotdAccepts128MultiByteCharsAndRejects129)
{
    // 128 three-byte UTF-8 characters (384 bytes) fit MOTD's 128-character limit.
    std::string motd;
    for (int i = 0; i < 128; ++i)
        motd += "\xE4\xB8\xAD";

    WorldPacket okData(CMSG_GUILD_MOTD, 400);
    okData << motd;

    WorldPackets::Guild::GuildUpdateMotdText okPacket(std::move(okData));
    ASSERT_NO_THROW(okPacket.Read());
    EXPECT_EQ(std::string_view(okPacket.MotdText), motd);

    // 129 three-byte UTF-8 characters (387 bytes) exceed the 128-character limit.
    WorldPacket badData(CMSG_GUILD_MOTD, 400);
    badData << (motd + "\xE4\xB8\xAD");

    WorldPackets::Guild::GuildUpdateMotdText badPacket(std::move(badData));
    EXPECT_THROW(badPacket.Read(), WorldPackets::InvalidStringValueException);
}

TEST(PacketUtilitiesTest, GuildBankTabNameEnforcesClient15CharAnd60ByteLimit)
{
    // 15 four-byte UTF-8 characters (60 bytes) fit both the 15-character limit and the client's 64-byte buffer.
    std::string tabName;
    for (int i = 0; i < 15; ++i)
        tabName += "\xF0\x9F\x98\x80";

    WorldPacket okData(CMSG_GUILD_BANK_UPDATE_TAB, 96);
    okData << ObjectGuid::Empty << uint8(0) << tabName << std::string("INV_Misc_QuestionMark");

    WorldPackets::Guild::GuildBankUpdateTab okPacket(std::move(okData));
    ASSERT_NO_THROW(okPacket.Read());
    EXPECT_EQ(std::string_view(okPacket.Name), tabName);

    // 16 four-byte UTF-8 characters (64 bytes) would overflow the client's 64-byte buffer and must be rejected.
    WorldPacket badBytesData(CMSG_GUILD_BANK_UPDATE_TAB, 96);
    badBytesData << ObjectGuid::Empty << uint8(0) << (tabName + "\xF0\x9F\x98\x80")
                 << std::string("INV_Misc_QuestionMark");

    WorldPackets::Guild::GuildBankUpdateTab badBytesPacket(std::move(badBytesData));
    EXPECT_THROW(badBytesPacket.Read(), WorldPackets::InvalidStringValueException);

    // 16 ASCII characters (16 bytes <= 60 bytes) still exceed the 15-character limit.
    WorldPacket badCharsData(CMSG_GUILD_BANK_UPDATE_TAB, 64);
    badCharsData << ObjectGuid::Empty << uint8(0) << std::string(16, 'a') << std::string("INV_Misc_QuestionMark");

    WorldPackets::Guild::GuildBankUpdateTab badCharsPacket(std::move(badCharsData));
    EXPECT_THROW(badCharsPacket.Read(), WorldPackets::InvalidStringValueException);
}
