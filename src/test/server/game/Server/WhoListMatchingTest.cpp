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
#include "IntegrationTestFixture.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WhoListCacheMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_ZONE_ELWYNN = 12;
constexpr uint32 TEST_ZONE_DALARAN = 4395;

class WhoTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void SetZoneIdForTest(uint32 zoneId)
    {
        _zoneId = zoneId;
        _updatePositionData = false;
    }
};

struct WhoPacketEntry
{
    std::string Name;
    std::string Guild;
    uint32 Level = 0;
    uint32 ClassId = 0;
    uint32 RaceId = 0;
    uint8 Gender = 0;
    uint32 ZoneId = 0;
};

struct WhoPacketResponse
{
    uint32 DisplayCount = 0;
    uint32 MatchCount = 0;
    std::vector<WhoPacketEntry> Entries;
};

class WhoResponseCapture : public ServerScript
{
public:
    WhoResponseCapture() : ServerScript("WhoResponseCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Tracking || session != Session || packet.GetOpcode() != SMSG_WHO)
            return;

        ByteBuffer copy(packet);
        WhoPacketResponse response;
        copy >> response.DisplayCount;
        copy >> response.MatchCount;
        for (uint32 i = 0; i < response.DisplayCount; ++i)
        {
            WhoPacketEntry entry;
            copy >> entry.Name;
            copy >> entry.Guild;
            copy >> entry.Level;
            copy >> entry.ClassId;
            copy >> entry.RaceId;
            copy >> entry.Gender;
            copy >> entry.ZoneId;
            response.Entries.push_back(std::move(entry));
        }

        Responses.push_back(std::move(response));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new WhoResponseCapture();
    }

    inline static WhoResponseCapture* Instance = nullptr;
    inline static bool Tracking = false;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WhoPacketResponse> Responses;
};

AreaTableEntry* MakeAreaEntry(uint32 id, char const* nameEn, char const* nameFr = nullptr)
{
    auto* entry = new AreaTableEntry();
    std::memset(entry, 0, sizeof(AreaTableEntry));
    entry->ID = id;
    entry->area_name[LOCALE_enUS] = nameEn;
    if (nameFr)
        entry->area_name[LOCALE_frFR] = nameFr;

    return entry;
}

ChrRacesEntry* MakeRaceEntry(uint32 id, char const* nameEn, char const* nameFr = nullptr)
{
    auto* entry = new ChrRacesEntry();
    std::memset(entry, 0, sizeof(ChrRacesEntry));
    entry->RaceID = id;
    entry->name[LOCALE_enUS] = nameEn;
    if (nameFr)
        entry->name[LOCALE_frFR] = nameFr;

    return entry;
}

ChrClassesEntry* MakeClassEntry(uint32 id, char const* nameEn, char const* nameFr = nullptr)
{
    auto* entry = new ChrClassesEntry();
    std::memset(entry, 0, sizeof(ChrClassesEntry));
    entry->ClassID = id;
    entry->name[LOCALE_enUS] = nameEn;
    if (nameFr)
        entry->name[LOCALE_frFR] = nameFr;

    return entry;
}

WorldPacket MakeWhoRequestPacket(std::vector<std::string> const& words,
    uint32 minLevel = 0, uint32 maxLevel = 100,
    std::string const& name = "", std::string const& guild = "",
    uint32 raceMask = 0xFFFFFFFF, uint32 classMask = 0xFFFFFFFF,
    std::vector<uint32> const& zones = {})
{
    WorldPacket pkt(CMSG_WHO, 64);
    pkt << minLevel;
    pkt << maxLevel;
    pkt << name;
    pkt << guild;
    pkt << raceMask;
    pkt << classMask;
    pkt << uint32(zones.size());
    for (uint32 zoneId : zones)
        pkt << zoneId;

    pkt << uint32(words.size());
    for (std::string const& word : words)
        pkt << word;

    return pkt;
}

std::vector<std::string> SortedNames(WhoPacketResponse const& response)
{
    std::vector<std::string> names;
    names.reserve(response.Entries.size());
    for (WhoPacketEntry const& entry : response.Entries)
        names.push_back(entry.Name);

    std::sort(names.begin(), names.end());
    return names;
}

class WhoListMatchingTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        WhoResponseCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GM_LEVEL_IN_WHO_LIST)).WillByDefault(Return(SEC_ADMINISTRATOR));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_WHO_LIST_RETURN)).WillByDefault(Return(50));
        ON_CALL(*GetWorldMock(), GetAvailableDbcLocale(_)).WillByDefault([](LocaleConstant locale) { return locale; });

        sAreaTableStore.SetEntry(TEST_ZONE_ELWYNN,
            MakeAreaEntry(TEST_ZONE_ELWYNN, "Elwynn Forest", "For\xC3\xAAt d'Elwynn"));
        sAreaTableStore.SetEntry(TEST_ZONE_DALARAN, MakeAreaEntry(TEST_ZONE_DALARAN, "Dalaran", "Dalaran"));

        sChrRacesStore.SetEntry(RACE_HUMAN, MakeRaceEntry(RACE_HUMAN, "Human", "Humain"));
        sChrRacesStore.SetEntry(RACE_DWARF, MakeRaceEntry(RACE_DWARF, "Dwarf", "Nain"));
        sChrRacesStore.SetEntry(RACE_GNOME, MakeRaceEntry(RACE_GNOME, "Gnome", "Gnome"));

        sChrClassesStore.SetEntry(CLASS_WARRIOR, MakeClassEntry(CLASS_WARRIOR, "Warrior", "Guerrier"));
        sChrClassesStore.SetEntry(CLASS_PRIEST, MakeClassEntry(CLASS_PRIEST, "Priest", "Pr\xC3\xAAtre"));
        sChrClassesStore.SetEntry(CLASS_MAGE, MakeClassEntry(CLASS_MAGE, "Mage", "Mage"));

        WhoResponseCapture::Responses.clear();
        WhoResponseCapture::Session = nullptr;
        WhoResponseCapture::Tracking = true;
    }

    void TearDown() override
    {
        WhoResponseCapture::Tracking = false;
        WhoResponseCapture::Session = nullptr;
        WhoResponseCapture::Responses.clear();

        for (WhoTestPlayer* player : _whoPlayers)
        {
            ObjectAccessor::RemoveObject<Player>(player);
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }
        _whoPlayers.clear();

        sWhoListCacheMgr->Update();

        sAreaTableStore.SetEntry(TEST_ZONE_ELWYNN, nullptr);
        sAreaTableStore.SetEntry(TEST_ZONE_DALARAN, nullptr);
        sChrRacesStore.SetEntry(RACE_HUMAN, nullptr);
        sChrRacesStore.SetEntry(RACE_DWARF, nullptr);
        sChrRacesStore.SetEntry(RACE_GNOME, nullptr);
        sChrClassesStore.SetEntry(CLASS_WARRIOR, nullptr);
        sChrClassesStore.SetEntry(CLASS_PRIEST, nullptr);
        sChrClassesStore.SetEntry(CLASS_MAGE, nullptr);

        IntegrationTestFixture::TearDown();
    }

    WhoTestPlayer* AddWhoPlayer(ObjectGuid::LowType guidLow, std::string const& name,
        uint8 race, uint8 classId, uint32 zoneId, uint8 level = 80, LocaleConstant locale = LOCALE_enUS)
    {
        auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, locale, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new WhoTestPlayer(session);
        player->ForceInitValues(guidLow);
        player->SetName(name);
        player->setRace(race);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, classId);
        player->SetLevel(level);
        player->setTeamId(TEAM_ALLIANCE);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->SetZoneIdForTest(zoneId);
        player->AddToWorld();
        ObjectAccessor::AddObject<Player>(player);
        _whoPlayers.push_back(player);
        return player;
    }

    WhoPacketResponse QueryWho(WhoTestPlayer* requester, std::vector<std::string> const& words)
    {
        WhoResponseCapture::Session = requester->GetSession();
        WhoResponseCapture::Responses.clear();

        WorldPacket pkt = MakeWhoRequestPacket(words);
        requester->GetSession()->HandleWhoOpcode(pkt);

        EXPECT_EQ(WhoResponseCapture::Responses.size(), 1u);
        WhoPacketResponse result;
        if (!WhoResponseCapture::Responses.empty())
            result = WhoResponseCapture::Responses.front();

        return result;
    }

private:
    std::vector<WhoTestPlayer*> _whoPlayers;
};
}

// cppcheck-suppress syntaxError
TEST_F(WhoListMatchingTest, FreeTextWordMatchesClassName)
{
    WhoTestPlayer* requester = AddWhoPlayer(9801, "Seeker", RACE_HUMAN, CLASS_PRIEST, TEST_ZONE_ELWYNN);
    AddWhoPlayer(9802, "Aurelia", RACE_HUMAN, CLASS_MAGE, TEST_ZONE_DALARAN);
    AddWhoPlayer(9803, "Magebane", RACE_HUMAN, CLASS_WARRIOR, TEST_ZONE_ELWYNN);
    AddWhoPlayer(9804, "Guard", RACE_HUMAN, CLASS_WARRIOR, TEST_ZONE_DALARAN);
    sWhoListCacheMgr->Update();

    WhoPacketResponse response = QueryWho(requester, { "mage" });
    EXPECT_EQ(response.DisplayCount, 2u);
    EXPECT_EQ(response.MatchCount, 2u);
    EXPECT_EQ(SortedNames(response), (std::vector<std::string>{ "Aurelia", "Magebane" }));
}

// cppcheck-suppress syntaxError
TEST_F(WhoListMatchingTest, FreeTextWordMatchesRaceName)
{
    WhoTestPlayer* requester = AddWhoPlayer(9811, "Seeker", RACE_HUMAN, CLASS_PRIEST, TEST_ZONE_ELWYNN);
    AddWhoPlayer(9812, "Aurelia", RACE_HUMAN, CLASS_MAGE, TEST_ZONE_DALARAN);
    AddWhoPlayer(9813, "Sparky", RACE_GNOME, CLASS_MAGE, TEST_ZONE_DALARAN);
    sWhoListCacheMgr->Update();

    WhoPacketResponse response = QueryWho(requester, { "gnome" });
    EXPECT_EQ(response.DisplayCount, 1u);
    EXPECT_EQ(response.MatchCount, 1u);
    EXPECT_EQ(SortedNames(response), (std::vector<std::string>{ "Sparky" }));
}

// cppcheck-suppress syntaxError
TEST_F(WhoListMatchingTest, MultipleFreeTextWordsRequireAllToMatch)
{
    WhoTestPlayer* requester = AddWhoPlayer(9821, "Seeker", RACE_HUMAN, CLASS_PRIEST, TEST_ZONE_ELWYNN);
    AddWhoPlayer(9822, "Aurelia", RACE_HUMAN, CLASS_MAGE, TEST_ZONE_DALARAN);
    AddWhoPlayer(9823, "Magebane", RACE_HUMAN, CLASS_WARRIOR, TEST_ZONE_ELWYNN);
    AddWhoPlayer(9824, "Guard", RACE_HUMAN, CLASS_WARRIOR, TEST_ZONE_DALARAN);
    AddWhoPlayer(9825, "Sparky", RACE_GNOME, CLASS_MAGE, TEST_ZONE_DALARAN);
    sWhoListCacheMgr->Update();

    WhoPacketResponse magesInDalaran = QueryWho(requester, { "mage", "dalaran" });
    EXPECT_EQ(magesInDalaran.DisplayCount, 2u);
    EXPECT_EQ(magesInDalaran.MatchCount, 2u);
    EXPECT_EQ(SortedNames(magesInDalaran), (std::vector<std::string>{ "Aurelia", "Sparky" }));

    WhoPacketResponse gnomeMagesInDalaran = QueryWho(requester, { "gnome", "mage", "dalaran" });
    EXPECT_EQ(gnomeMagesInDalaran.DisplayCount, 1u);
    EXPECT_EQ(gnomeMagesInDalaran.MatchCount, 1u);
    EXPECT_EQ(SortedNames(gnomeMagesInDalaran), (std::vector<std::string>{ "Sparky" }));

    WhoPacketResponse mismatchedNameAndZone = QueryWho(requester, { "aurel", "elwynn" });
    EXPECT_EQ(mismatchedNameAndZone.DisplayCount, 0u);
    EXPECT_EQ(mismatchedNameAndZone.MatchCount, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(WhoListMatchingTest, UsesSessionDbcLocaleForRaceClassAndZone)
{
    WhoTestPlayer* requester = AddWhoPlayer(
        9831, "Seeker", RACE_HUMAN, CLASS_PRIEST, TEST_ZONE_DALARAN, 80, LOCALE_frFR);
    AddWhoPlayer(9832, "Borin", RACE_DWARF, CLASS_WARRIOR, TEST_ZONE_ELWYNN);
    AddWhoPlayer(9833, "Aurelia", RACE_HUMAN, CLASS_MAGE, TEST_ZONE_DALARAN);
    AddWhoPlayer(9834, "Thrain", RACE_DWARF, CLASS_MAGE, TEST_ZONE_ELWYNN);
    sWhoListCacheMgr->Update();

    WhoPacketResponse dwarfWarriors = QueryWho(requester, { "nain", "guerrier" });
    EXPECT_EQ(dwarfWarriors.DisplayCount, 1u);
    EXPECT_EQ(dwarfWarriors.MatchCount, 1u);
    EXPECT_EQ(SortedNames(dwarfWarriors), (std::vector<std::string>{ "Borin" }));

    WhoPacketResponse elwynnWarriors = QueryWho(requester, { "for\xC3\xAAt", "guerrier" });
    EXPECT_EQ(elwynnWarriors.DisplayCount, 1u);
    EXPECT_EQ(elwynnWarriors.MatchCount, 1u);
    EXPECT_EQ(SortedNames(elwynnWarriors), (std::vector<std::string>{ "Borin" }));
}

// cppcheck-suppress syntaxError
TEST_F(WhoListMatchingTest, EmptyWordListReturnsAllVisiblePlayers)
{
    WhoTestPlayer* requester = AddWhoPlayer(9841, "Seeker", RACE_HUMAN, CLASS_PRIEST, TEST_ZONE_ELWYNN);
    AddWhoPlayer(9842, "Aurelia", RACE_HUMAN, CLASS_MAGE, TEST_ZONE_DALARAN);
    sWhoListCacheMgr->Update();

    WhoPacketResponse response = QueryWho(requester, {});
    EXPECT_EQ(response.DisplayCount, 2u);
    EXPECT_EQ(response.MatchCount, 2u);
    EXPECT_EQ(SortedNames(response), (std::vector<std::string>{ "Aurelia", "Seeker" }));
}

// cppcheck-suppress syntaxError
TEST_F(WhoListMatchingTest, DefaultMaxWhoListReturnsIs50AndCapsDisplayedRows)
{
    WorldConfig config;
    config.Initialize(false);
    uint32 defaultLimit = config.GetConfigValue<uint32>(CONFIG_MAX_WHO_LIST_RETURN);
    EXPECT_EQ(defaultLimit, 50u);

    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_WHO_LIST_RETURN)).WillByDefault(Return(defaultLimit));

    WhoTestPlayer* requester = AddWhoPlayer(9900, "Seeker", RACE_HUMAN, CLASS_PRIEST, TEST_ZONE_ELWYNN);
    for (uint32 i = 1; i <= 50; ++i)
        AddWhoPlayer(9900 + i, "Player" + std::to_string(i), RACE_HUMAN, CLASS_WARRIOR, TEST_ZONE_ELWYNN);

    sWhoListCacheMgr->Update();

    WhoPacketResponse response = QueryWho(requester, {});
    EXPECT_EQ(response.DisplayCount, 50u);
    EXPECT_EQ(response.Entries.size(), 50u);
    EXPECT_EQ(response.MatchCount, 51u);
}
