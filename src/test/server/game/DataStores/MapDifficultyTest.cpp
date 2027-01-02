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

#include "AreaDefines.h"
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStructure.h"
#include "Define.h"
#include "gtest/gtest.h"
#include "SharedDefines.h"
#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 WDBC_MAGIC = 0x43424457u;
constexpr uint32 MAP_DIFFICULTY_FIELDS = 23u;
constexpr uint32 MAP_DIFFICULTY_RECORD_SIZE = MAP_DIFFICULTY_FIELDS * sizeof(uint32);
constexpr std::size_t MESSAGE_COL_FIRST = 3u;
constexpr std::size_t MESSAGE_COL_RURU = MESSAGE_COL_FIRST + 8u;
constexpr std::size_t MESSAGE_COL_LAST = MESSAGE_COL_FIRST + 15u;

struct TempFileGuard
{
    explicit TempFileGuard(std::filesystem::path filePath) : Path(std::move(filePath)) { }

    ~TempFileGuard()
    {
        std::error_code ec;
        std::filesystem::remove(Path, ec);
    }

    TempFileGuard(TempFileGuard const&) = delete;
    TempFileGuard& operator=(TempFileGuard const&) = delete;

    std::filesystem::path Path;
};

struct SyntheticRow
{
    uint32 Id = 0;
    uint32 MapId = 0;
    uint32 Difficulty = 0;
    std::size_t MessageCol = MESSAGE_COL_FIRST;
    std::string Message;
    uint32 ResetTime = 0;
    uint32 MaxPlayers = 0;
};

bool WriteSyntheticMapDifficultyDbc(std::filesystem::path const& path, std::vector<SyntheticRow> const& rows)
{
    std::string stringBlock(1, '\0');
    std::vector<std::array<uint32, MAP_DIFFICULTY_FIELDS>> records;
    records.reserve(rows.size());

    for (SyntheticRow const& row : rows)
    {
        std::array<uint32, MAP_DIFFICULTY_FIELDS> fields{};
        fields[0] = row.Id;
        fields[1] = row.MapId;
        fields[2] = row.Difficulty;
        if (!row.Message.empty())
        {
            fields[row.MessageCol] = static_cast<uint32>(stringBlock.size());
            stringBlock.append(row.Message);
            stringBlock.push_back('\0');
        }

        fields[20] = row.ResetTime;
        fields[21] = row.MaxPlayers;
        records.push_back(fields);
    }

    std::array<uint32, 5> header = {
        WDBC_MAGIC,
        static_cast<uint32>(records.size()),
        MAP_DIFFICULTY_FIELDS,
        MAP_DIFFICULTY_RECORD_SIZE,
        static_cast<uint32>(stringBlock.size())
    };

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out)
        return false;

    out.write(reinterpret_cast<char const*>(header.data()), sizeof(header));
    for (auto const& rec : records)
        out.write(reinterpret_cast<char const*>(rec.data()), sizeof(rec));

    out.write(stringBlock.data(), static_cast<std::streamsize>(stringBlock.size()));
    return out.good();
}
}

TEST(MapDifficultyDbcTest, TextInOneOtherLanguageIsFound)
{
    TempFileGuard dbcFile(std::filesystem::temp_directory_path() / "ac_test_mapdifficulty_non_english.dbc");
    std::vector<SyntheticRow> const rows = {
        { 101u, MAP_HELLFIRE_CITADEL_RAMPARTS, DUNGEON_DIFFICULTY_HEROIC, MESSAGE_COL_RURU,
            "Heroic key required", 86400u, 5u },
        { 102u, MAP_ICECROWN_CITADEL, RAID_DIFFICULTY_10MAN_HEROIC, MESSAGE_COL_LAST,
            "Defeat the Lich King", 604800u, 10u },
        { 103u, MAP_HELLFIRE_CITADEL_RAMPARTS, DUNGEON_DIFFICULTY_NORMAL, MESSAGE_COL_FIRST,
            "", 86400u, 5u }
    };
    ASSERT_TRUE(WriteSyntheticMapDifficultyDbc(dbcFile.Path, rows));

    DBCStorage<MapDifficultyEntry> store(MapDifficultyEntryfmt);
    ASSERT_TRUE(store.Load(dbcFile.Path.string().c_str()));

    for (uint32 id : { 101u, 102u })
    {
        MapDifficultyEntry const* entry = store.LookupEntry(id);
        ASSERT_NE(entry, nullptr);
        EXPECT_TRUE(entry->HasErrorMessage());
    }

    MapDifficultyEntry const* withoutText = store.LookupEntry(103u);
    ASSERT_NE(withoutText, nullptr);
    EXPECT_FALSE(withoutText->HasErrorMessage());
    EXPECT_EQ(withoutText->resetTime, 86400u);
    EXPECT_EQ(withoutText->maxPlayers, 5u);
}
