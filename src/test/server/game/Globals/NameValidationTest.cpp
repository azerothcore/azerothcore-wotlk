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
#include "ObjectMgr.h"
#include "Util.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "gtest/gtest.h"
#include <string>
#include <utility>

namespace
{
    // Enough patterns to make a real list, so a locale with one or two patterns counts as having none
    constexpr char const* FullNameList[] =
    {
        "\\<arthas\\>", "\\<thrall\\>", "\\<blizzard", "\\<jaina\\>", "\\<sylvanas\\>", "\\<illidan\\>",
        "\\<varian\\>", "\\<garrosh\\>", "\\<uther\\>", "\\<tirion\\>", "\\<malygos\\>", "\\<onyxia\\>"
    };

    class NameValidationTest : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            _previousWorld = std::move(sWorld);
            _worldMock = new ::testing::NiceMock<WorldMock>();
            sWorld.reset(_worldMock);

            ON_CALL(*_worldMock, getIntConfig(CONFIG_MIN_PLAYER_NAME)).WillByDefault(::testing::Return(2));
            ON_CALL(*_worldMock, getIntConfig(CONFIG_MIN_PET_NAME)).WillByDefault(::testing::Return(2));
            ON_CALL(*_worldMock, getIntConfig(CONFIG_MIN_CHARTER_NAME)).WillByDefault(::testing::Return(2));
            ON_CALL(*_worldMock, getIntConfig(CONFIG_STRICT_PLAYER_NAMES)).WillByDefault(::testing::Return(0));
            ON_CALL(*_worldMock, getIntConfig(CONFIG_STRICT_PET_NAMES)).WillByDefault(::testing::Return(0));
            ON_CALL(*_worldMock, getIntConfig(CONFIG_STRICT_CHARTER_NAMES)).WillByDefault(::testing::Return(0));
            ON_CALL(*_worldMock, getBoolConfig(CONFIG_STRICT_NAMES_RESERVED)).WillByDefault(::testing::Return(true));
            ON_CALL(*_worldMock, getBoolConfig(CONFIG_STRICT_NAMES_PROFANITY)).WillByDefault(::testing::Return(true));
            ON_CALL(*_worldMock, GetDefaultDbcLocale()).WillByDefault(::testing::Return(LOCALE_enUS));
        }

        void TearDown() override
        {
            for (uint32 id : _reservedIds)
                sNamesReservedStore.SetEntry(id, nullptr);

            for (uint32 id : _profanityIds)
                sNamesProfanityStore.SetEntry(id, nullptr);

            ON_CALL(*_worldMock, getBoolConfig(CONFIG_STRICT_NAMES_RESERVED)).WillByDefault(::testing::Return(false));
            ON_CALL(*_worldMock, getBoolConfig(CONFIG_STRICT_NAMES_PROFANITY)).WillByDefault(::testing::Return(false));
            sObjectMgr->LoadReservedPlayerNamesDBC();
            sObjectMgr->LoadProfanityNamesFromDBC();

            sWorld = std::move(_previousWorld);
        }

        void AddReservedDbc(uint32 id, char const* pattern, int32 language)
        {
            auto* entry = new NamesReservedEntry();
            entry->Pattern = pattern;
            entry->Language = language;
            sNamesReservedStore.SetEntry(id, entry);
            _reservedIds.push_back(id);
        }

        void AddProfanityDbc(uint32 id, char const* pattern, int32 language)
        {
            auto* entry = new NamesProfanityEntry();
            entry->Pattern = pattern;
            entry->Language = language;
            sNamesProfanityStore.SetEntry(id, entry);
            _profanityIds.push_back(id);
        }

        std::unique_ptr<IWorld> _previousWorld;
        ::testing::NiceMock<WorldMock>* _worldMock = nullptr;
        std::vector<uint32> _reservedIds;
        std::vector<uint32> _profanityIds;
    };
}

TEST_F(NameValidationTest, PerLocaleReservedAndProfanityFilters)
{
    AddReservedDbc(1, "\\<devin\\>", LOCALE_frFR);
    AddReservedDbc(2, "\\<garde\\>", LOCALE_frFR);
    AddReservedDbc(3, "\\<CON\\>", -1);
    // enUS has a list of its own, so it does not fall back to the frFR patterns
    AddReservedDbc(4, "\\<arthas\\>", LOCALE_enUS);
    AddReservedDbc(5, "\\<thrall\\>", LOCALE_enUS);
    AddProfanityDbc(1, "blanc", LOCALE_frFR);
    AddProfanityDbc(2, "\\<Homo\\>", -1);
    AddProfanityDbc(3, "\\<shmegma\\>", LOCALE_enUS);
    sObjectMgr->LoadReservedPlayerNamesDBC();
    sObjectMgr->LoadProfanityNamesFromDBC();

    // enUS accepts frFR-only names
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Devin", true, LOCALE_enUS), CHAR_NAME_SUCCESS);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Garde", true, LOCALE_enUS), CHAR_NAME_SUCCESS);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Blanc", true, LOCALE_enUS), CHAR_NAME_SUCCESS);
    EXPECT_EQ(ObjectMgr::CheckPetName("Garde", LOCALE_enUS), PET_NAME_SUCCESS);
    EXPECT_TRUE(ObjectMgr::IsValidCharterName("Garde", LOCALE_enUS));

    // frFR rejects frFR-only names (including substring profanity match)
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Devin", true, LOCALE_frFR), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Garde", true, LOCALE_frFR), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Blanc", true, LOCALE_frFR), CHAR_NAME_PROFANE);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Leblanc", true, LOCALE_frFR), CHAR_NAME_PROFANE);
    EXPECT_EQ(ObjectMgr::CheckPetName("Garde", LOCALE_frFR), PET_NAME_RESERVED);
    EXPECT_FALSE(ObjectMgr::IsValidCharterName("Le Blanc", LOCALE_frFR));

    // Language -1 entries apply to every locale
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Con", true, LOCALE_enUS), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Con", true, LOCALE_frFR), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Homo", true, LOCALE_enUS), CHAR_NAME_PROFANE);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Homo", true, LOCALE_ruRU), CHAR_NAME_PROFANE);
}

TEST_F(NameValidationTest, WordBoundariesRegexAndCaseFolding)
{
    AddReservedDbc(1, "\\<Tybress\\>", LOCALE_enUS);
    AddReservedDbc(2, "\\<callist[aeo]\\>", LOCALE_enUS);
    AddReservedDbc(3, "\\<ju+das", LOCALE_enUS);
    AddReservedDbc(4, "gm\\>", LOCALE_enUS);
    AddReservedDbc(5, "\\<devin\\>", LOCALE_frFR);
    AddReservedDbc(6,
        "\\<\xD0\x9D\xD0\xB5\xD0\xB8\xD0\xB7\xD0\xB2\xD0\xB5\xD1\x81\xD1\x82\xD0\xBD\xD0\xBE\\>",
        LOCALE_ruRU);
    AddProfanityDbc(1, "\\<eichelk\xC3\xA4se\\>", LOCALE_enUS);
    sObjectMgr->LoadReservedPlayerNamesDBC();
    sObjectMgr->LoadProfanityNamesFromDBC();

    // Mixed-case pattern and character class
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Tybress", true, LOCALE_enUS), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Callisto", true, LOCALE_enUS), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Callista", true, LOCALE_enUS), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Callistu", true, LOCALE_enUS), CHAR_NAME_SUCCESS);

    // Prefix-only word boundary (\<) and suffix-only word boundary (\>)
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Juudas", true, LOCALE_enUS), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Judasman", true, LOCALE_enUS), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Ajudas", true, LOCALE_enUS), CHAR_NAME_SUCCESS);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Foogm", true, LOCALE_enUS), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Gman", true, LOCALE_enUS), CHAR_NAME_SUCCESS);

    // Non-ASCII letters do not create false word boundaries (Deviné != Devin)
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Devinus", true, LOCALE_frFR), CHAR_NAME_SUCCESS);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Devin\xC3\xA9", true, LOCALE_frFR), CHAR_NAME_SUCCESS);

    // Non-ASCII case-insensitive match ("EICHELKÄSE" matches "\<eichelkäse\>")
    EXPECT_EQ(ObjectMgr::CheckPlayerName("EICHELK\xC3\x84SE", true, LOCALE_enUS), CHAR_NAME_PROFANE);

    // Cyrillic word boundaries ("Неизвестно" matches, "Неизвестност" does not)
    EXPECT_EQ(
        ObjectMgr::CheckPlayerName(
            "\xD0\x9D\xD0\xB5\xD0\xB8\xD0\xB7\xD0\xB2\xD0\xB5\xD1\x81\xD1\x82\xD0\xBD\xD0\xBE",
            true, LOCALE_ruRU),
        CHAR_NAME_RESERVED);
    EXPECT_EQ(
        ObjectMgr::CheckPlayerName(
            "\xD0\x9D\xD0\xB5\xD0\xB8\xD0\xB7\xD0\xB2\xD0\xB5\xD1\x81\xD1\x82\xD0\xBD\xD0\xBE\xD1\x81\xD1\x82",
            true, LOCALE_ruRU),
        CHAR_NAME_SUCCESS);
}

TEST_F(NameValidationTest, CharterNamesSkipReservedDbcFilters)
{
    AddReservedDbc(1, "\\<the\\>", LOCALE_enUS);
    AddReservedDbc(2, "\\<raid\\>", -1);
    AddReservedDbc(3, "\\<knight", LOCALE_enUS);
    AddProfanityDbc(1, "\\<homo\\>", -1);
    sObjectMgr->LoadReservedPlayerNamesDBC();
    sObjectMgr->LoadProfanityNamesFromDBC();

    // Guild and arena team names only go through the profanity filters
    EXPECT_TRUE(ObjectMgr::IsValidCharterName("The Last Stand", LOCALE_enUS));
    EXPECT_TRUE(ObjectMgr::IsValidCharterName("Raid or Die", LOCALE_enUS));
    EXPECT_TRUE(ObjectMgr::IsValidCharterName("Knights of Ni", LOCALE_enUS));
    EXPECT_FALSE(ObjectMgr::IsValidCharterName("Homo Sapiens", LOCALE_enUS));

    // Player names still use the reserved filters
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Raid", true, LOCALE_enUS), CHAR_NAME_RESERVED);
}

TEST_F(NameValidationTest, LoginCheckSkipsDbcRegexFilters)
{
    AddReservedDbc(1, "\\<devin\\>", LOCALE_frFR);
    AddProfanityDbc(1, "blanc", LOCALE_frFR);
    sObjectMgr->LoadReservedPlayerNamesDBC();
    sObjectMgr->LoadProfanityNamesFromDBC();

    // Existing characters logging in (create == false) are not forced to rename by DBC filters
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Devin", false, LOCALE_frFR), CHAR_NAME_SUCCESS);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Leblanc", false, LOCALE_frFR), CHAR_NAME_SUCCESS);
}

TEST_F(NameValidationTest, InvalidDbcPatternsAreSkippedSafely)
{
    AddReservedDbc(1, "[unclosed", LOCALE_enUS);
    AddReservedDbc(2, "\\<devin\\>", 99);
    AddReservedDbc(3, "\\<arthas\\>", LOCALE_enUS);
    sObjectMgr->LoadReservedPlayerNamesDBC();

    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_enUS), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Devin", true, LOCALE_enUS), CHAR_NAME_SUCCESS);
    // Out-of-range locale values fall back safely to the default locale
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, TOTAL_LOCALES), CHAR_NAME_RESERVED);
    EXPECT_EQ(
        ObjectMgr::CheckPlayerName("Devin", true, static_cast<LocaleConstant>(TOTAL_LOCALES + 1)),
        CHAR_NAME_SUCCESS);
}

TEST_F(NameValidationTest, CharsetAcceptsDiaeresisYAndCjkCompatibility)
{
    EXPECT_TRUE(isExtendedLatinCharacter(0x00FF));
    EXPECT_TRUE(isEastAsianCharacter(0xF900));
    EXPECT_TRUE(isEastAsianCharacter(0xFAFF));

    // "Zoÿa" (U+00FF = 0xC3 0xBF)
    std::string zoya = "zo\xC3\xBF""a";
    ASSERT_TRUE(normalizePlayerName(zoya));
    EXPECT_EQ(zoya, "Zo\xC3\xBF""a");
    EXPECT_EQ(ObjectMgr::CheckPlayerName(zoya, true, LOCALE_enUS), CHAR_NAME_SUCCESS);

    // U+F900 U+F901 (0xEF 0xA4 0x80, 0xEF 0xA4 0x81)
    EXPECT_EQ(ObjectMgr::CheckPlayerName("\xEF\xA4\x80\xEF\xA4\x81", true, LOCALE_enUS), CHAR_NAME_SUCCESS);
}

TEST_F(NameValidationTest, NormalizePlayerNameKeepsLeadingSharpS)
{
    // "ßeta" (U+00DF = 0xC3 0x9F) must remain lowercase sharp s, not become U+1E9E
    std::string name = "\xC3\x9F""ETA";
    ASSERT_TRUE(normalizePlayerName(name));
    EXPECT_EQ(name, "\xC3\x9F""eta");
    EXPECT_EQ(ObjectMgr::CheckPlayerName(name, true, LOCALE_enUS), CHAR_NAME_SUCCESS);

    // Pre-existing names stored with U+1E9E (ẞ) are rejected at login so they trigger AT_LOGIN_RENAME
    EXPECT_FALSE(isExtendedLatinCharacter(0x1E9E));
    EXPECT_EQ(ObjectMgr::CheckPlayerName("\xE1\xBA\x9E""eta", false, LOCALE_enUS), CHAR_NAME_MIXED_LANGUAGES);
}

TEST_F(NameValidationTest, SparseLocalesFallBackToDefaultLocale)
{
    uint32 id = 1;
    for (char const* pattern : FullNameList)
        AddReservedDbc(id++, pattern, LOCALE_enUS);

    AddReservedDbc(id++, "\\<devin\\>", LOCALE_frFR);
    AddReservedDbc(id++, "\\<garde\\>", LOCALE_frFR);
    AddReservedDbc(id++,
        "\\<\xD0\x9D\xD0\xB5\xD0\xB8\xD0\xB7\xD0\xB2\xD0\xB5\xD1\x81\xD1\x82\xD0\xBD\xD0\xBE\\>",
        LOCALE_ruRU);
    sObjectMgr->LoadReservedPlayerNamesDBC();

    // ruRU (1 pattern) and an empty module locale use the default locale's patterns
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_ruRU), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Blizzardfan", true, LOCALE_ruRU), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPetName("Thrall", LOCALE_ruRU), PET_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Thrall", true, static_cast<LocaleConstant>(9)), CHAR_NAME_RESERVED);

    // ruRU keeps its own patterns
    EXPECT_EQ(
        ObjectMgr::CheckPlayerName(
            "\xD0\x9D\xD0\xB5\xD0\xB8\xD0\xB7\xD0\xB2\xD0\xB5\xD1\x81\xD1\x82\xD0\xBD\xD0\xBE",
            true, LOCALE_ruRU),
        CHAR_NAME_RESERVED);

    // A locale with its own list does not get the default locale's patterns
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_frFR), CHAR_NAME_SUCCESS);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Devin", true, LOCALE_frFR), CHAR_NAME_RESERVED);

    // The default locale's own list is unchanged
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Devin", true, LOCALE_enUS), CHAR_NAME_SUCCESS);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_enUS), CHAR_NAME_RESERVED);
}

TEST_F(NameValidationTest, GmSuffixRefusedWithoutDbcFilters)
{
    ON_CALL(*_worldMock, getBoolConfig(CONFIG_STRICT_NAMES_RESERVED)).WillByDefault(::testing::Return(false));
    ON_CALL(*_worldMock, getBoolConfig(CONFIG_STRICT_NAMES_PROFANITY)).WillByDefault(::testing::Return(false));
    sObjectMgr->LoadReservedPlayerNamesDBC();
    sObjectMgr->LoadProfanityNamesFromDBC();

    for (LocaleConstant locale : { LOCALE_enUS, LOCALE_frFR, LOCALE_ruRU, static_cast<LocaleConstant>(9) })
    {
        EXPECT_EQ(ObjectMgr::CheckPlayerName("Foogm", true, locale), CHAR_NAME_RESERVED);
        EXPECT_EQ(ObjectMgr::CheckPlayerName("FooGM", true, locale), CHAR_NAME_RESERVED);
        EXPECT_EQ(ObjectMgr::CheckPetName("Petgm", locale), PET_NAME_RESERVED);
        EXPECT_FALSE(ObjectMgr::IsValidCharterName("Raid GM", locale));
        EXPECT_EQ(ObjectMgr::CheckPlayerName("Gman", true, locale), CHAR_NAME_SUCCESS);
    }

    // Existing characters logging in are not forced to rename
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Foogm", false, LOCALE_enUS), CHAR_NAME_SUCCESS);
}

TEST_F(NameValidationTest, SparseDefaultLocaleFallsBackToFullList)
{
    ON_CALL(*_worldMock, GetDefaultDbcLocale()).WillByDefault(::testing::Return(LOCALE_ruRU));

    uint32 id = 1;
    for (char const* pattern : FullNameList)
        AddReservedDbc(id++, pattern, LOCALE_enUS);

    AddReservedDbc(id++, "\\<devin\\>", LOCALE_frFR);
    AddReservedDbc(id++, "\\<garde\\>", LOCALE_frFR);
    AddReservedDbc(id++,
        "\\<\xD0\x9D\xD0\xB5\xD0\xB8\xD0\xB7\xD0\xB2\xD0\xB5\xD1\x81\xD1\x82\xD0\xBD\xD0\xBE\\>",
        LOCALE_ruRU);
    sObjectMgr->LoadReservedPlayerNamesDBC();

    // The default DBC locale (ruRU) has no real list, so ruRU and module locales use the enUS list
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_ruRU), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Blizzardfan", true, LOCALE_ruRU), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Thrall", true, static_cast<LocaleConstant>(9)), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Thrall", true, TOTAL_LOCALES), CHAR_NAME_RESERVED);

    // frFR keeps its own list
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Devin", true, LOCALE_frFR), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_frFR), CHAR_NAME_SUCCESS);
}

TEST_F(NameValidationTest, SparseDefaultLocaleWithoutEnUSListUsesLargestList)
{
    ON_CALL(*_worldMock, GetDefaultDbcLocale()).WillByDefault(::testing::Return(LOCALE_ruRU));

    uint32 id = 1;
    for (char const* pattern : FullNameList)
        AddReservedDbc(id++, pattern, LOCALE_deDE);

    AddReservedDbc(id++, "\\<devin\\>", LOCALE_frFR);
    AddReservedDbc(id++, "\\<garde\\>", LOCALE_frFR);
    sObjectMgr->LoadReservedPlayerNamesDBC();

    // Neither ruRU nor enUS has a real list, so the deDE list is used
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_ruRU), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_enUS), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Thrall", true, static_cast<LocaleConstant>(9)), CHAR_NAME_RESERVED);

    // frFR keeps its own list
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Devin", true, LOCALE_frFR), CHAR_NAME_RESERVED);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_frFR), CHAR_NAME_SUCCESS);
}

TEST_F(NameValidationTest, ModuleLocalesUseDefaultLocaleProfanityList)
{
    ON_CALL(*_worldMock, GetDefaultDbcLocale()).WillByDefault(::testing::Return(LOCALE_ruRU));

    // enUS: 12 patterns, zhCN (largest): 24 patterns, ruRU: 2 patterns. ruRU has more than a tenth of
    // the enUS list, so it has a real list even though it has less than a tenth of the zhCN list.
    uint32 id = 1;
    for (char const* pattern : FullNameList)
        AddProfanityDbc(id++, pattern, LOCALE_enUS);

    for (uint32 i = 0; i < 2; ++i)
        for (char const* pattern : FullNameList)
            AddProfanityDbc(id++, pattern, LOCALE_zhCN);

    AddProfanityDbc(id++, "\\<durak\\>", LOCALE_ruRU);
    AddProfanityDbc(id++, "\\<pridurok\\>", LOCALE_ruRU);
    sObjectMgr->LoadProfanityNamesFromDBC();

    // ruRU keeps its own list
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Durak", true, LOCALE_ruRU), CHAR_NAME_PROFANE);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_ruRU), CHAR_NAME_SUCCESS);

    // Module locales use the DBC.Locale (ruRU) list, not the enUS one
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Durak", true, static_cast<LocaleConstant>(9)), CHAR_NAME_PROFANE);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, static_cast<LocaleConstant>(9)), CHAR_NAME_SUCCESS);

    // enUS keeps its own list
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_enUS), CHAR_NAME_PROFANE);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Durak", true, LOCALE_enUS), CHAR_NAME_SUCCESS);
}

TEST_F(NameValidationTest, LocaleListsAreJudgedAgainstEnUSList)
{
    ON_CALL(*_worldMock, GetDefaultDbcLocale()).WillByDefault(::testing::Return(LOCALE_zhCN));

    // enUS: 12 patterns, zhCN (DBC.Locale and largest): 24 patterns, ruRU: 2 patterns. ruRU has more than a
    // tenth of the enUS list, so it has a real list and does not use the zhCN list.
    uint32 id = 1;
    for (char const* pattern : FullNameList)
        AddProfanityDbc(id++, pattern, LOCALE_enUS);

    for (uint32 i = 0; i < 2; ++i)
        for (char const* pattern : FullNameList)
            AddProfanityDbc(id++, pattern, LOCALE_zhCN);

    AddProfanityDbc(id++, "\\<durak\\>", LOCALE_ruRU);
    AddProfanityDbc(id++, "\\<pridurok\\>", LOCALE_ruRU);
    sObjectMgr->LoadProfanityNamesFromDBC();

    EXPECT_EQ(ObjectMgr::CheckPlayerName("Durak", true, LOCALE_ruRU), CHAR_NAME_PROFANE);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, LOCALE_ruRU), CHAR_NAME_SUCCESS);

    // A module locale has no list and uses the zhCN list
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Arthas", true, static_cast<LocaleConstant>(9)), CHAR_NAME_PROFANE);
    EXPECT_EQ(ObjectMgr::CheckPlayerName("Durak", true, static_cast<LocaleConstant>(9)), CHAR_NAME_SUCCESS);
}

TEST_F(NameValidationTest, DeclinedNamesFollowTheRulesOfTheClient)
{
    // Each name with a set of declined forms that the client offers for it
    std::pair<std::wstring, DeclinedName> const names[] =
    {
        { L"Тёмный",  { { "Тёмного", "Тёмному", "Тёмного", "Тёмным", "Тёмном" } } },
        { L"Синий",   { { "Синего", "Синему", "Синего", "Синим", "Синем" } } },
        { L"Ветерок", { { "Ветерка", "Ветерку", "Ветерка", "Ветерком", "Ветерке" } } },
        { L"Боец",    { { "Бойца", "Бойцу", "Бойца", "Бойцем", "Бойце" } } },
        { L"Огонь",   { { "Огня", "Огню", "Огня", "Огнем", "Огне" } } },
        { L"Тёмная",  { { "Тёмной", "Тёмной", "Тёмную", "Тёмной", "Тёмной" } } }
    };

    for (auto const& [name, forms] : names)
        EXPECT_TRUE(ObjectMgr::CheckDeclinedNames(name, forms)) << forms.name[0];
}

TEST_F(NameValidationTest, DeclinedNamesUseTheProfanityFilter)
{
    AddProfanityDbc(1, "\\<арты\\>", -1);
    sObjectMgr->LoadProfanityNamesFromDBC();

    EXPECT_FALSE(ObjectMgr::CheckDeclinedNames(L"Арта", { { "Арты", "Арте", "Арту", "Артой", "Арте" } }));
}
