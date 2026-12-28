/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "Common.h"
#include "Define.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "gtest/gtest.h"
#include "IntegrationTestFixture.h"
#include <array>
#include <cstddef>
#include <ctime>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session = nullptr;
    uint16 Opcode = 0;
    std::vector<uint8> Data;
};

class ReconnectLoginPacketCapture : public ServerScript
{
public:
    ReconnectLoginPacketCapture()
        : ServerScript("ReconnectLoginPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_ACCOUNT_DATA_TIMES && opcode != SMSG_UPDATE_ACCOUNT_DATA &&
            opcode != SMSG_TUTORIAL_FLAGS && opcode != SMSG_GUILD_EVENT &&
            opcode != SMSG_GUILD_ROSTER && opcode != SMSG_SET_PROFICIENCY)
            return;

        CapturedPacket cap;
        cap.Session = session;
        cap.Opcode = opcode;
        if (!packet.empty())
            cap.Data.assign(packet.contents(), packet.contents() + packet.size());

        Packets.push_back(std::move(cap));
    }

    static void Start()
    {
        if (!Instance)
            Instance = new ReconnectLoginPacketCapture();

        Packets.clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
        Packets.clear();
    }

    static WorldPacket ToWorldPacket(CapturedPacket const& cap)
    {
        WorldPacket packet(cap.Opcode, cap.Data.size());
        if (!cap.Data.empty())
            packet.append(cap.Data.data(), cap.Data.size());

        return packet;
    }

    inline static ReconnectLoginPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Packets;
};

class TestReconnectGuild : public Guild
{
public:
    explicit TestReconnectGuild(uint32 guildId, std::string_view motd)
    {
        m_id = guildId;
        m_name = "ReconnectGuild";
        m_motd = std::string(motd);
        m_info = "Guild info text";
        m_bankMoney = 0;
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, 0);
    }

    void AddMemberForTest(Player* player, uint8 rankId)
    {
        ObjectGuid const guid = player->GetGUID();
        Member& member = m_members.emplace(std::piecewise_construct, std::forward_as_tuple(guid.GetCounter()),
            std::forward_as_tuple(m_id, guid, rankId)).first->second;
        member.SetStats(player);
        member.UpdateLogoutTime();

        if (rankId == GR_GUILDMASTER)
            m_leaderGuid = guid;
    }
};

class LoginToCharInWorldTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Reconnecting = CreateTestPlayer(99101, "Reconnecting");
        Reconnecting->SetName("Reconnecting");
        Reconnecting->SetSocialForTest(&Social);
        OriginalSession = Reconnecting->GetSession();

        ReconnectLoginPacketCapture::Start();
    }

    void TearDown() override
    {
        ReconnectLoginPacketCapture::Stop();

        for (uint32 guildId : RegisteredGuilds)
            sGuildMgr->RemoveGuild(guildId);

        RegisteredGuilds.clear();

        for (TestPlayer* player : AddedPlayers)
            ObjectAccessor::RemoveObject<Player>(player);

        AddedPlayers.clear();

        if (Reconnecting && OriginalSession)
        {
            Reconnecting->SetSession(OriginalSession);
            OriginalSession->SetPlayer(Reconnecting);
            Reconnecting->SetSocialForTest(nullptr);
        }

        for (std::unique_ptr<WorldSession>& session : ExtraSessions)
            session->SetPlayer(nullptr);

        ExtraSessions.clear();

        IntegrationTestFixture::TearDown();
    }

    WorldSession* CreateFreshSession(uint32 accountId, std::string name)
    {
        return ExtraSessions.emplace_back(std::make_unique<WorldSession>(accountId, std::move(name), 0, nullptr,
            SEC_PLAYER, EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0)).get();
    }

    void ReconnectWith(WorldSession* targetSession, WorldSession* previousSession)
    {
        previousSession->SetPlayer(nullptr);
        targetSession->SetPlayer(Reconnecting);
        Reconnecting->SetSession(targetSession);
        targetSession->HandlePlayerLoginToCharInWorld(Reconnecting, previousSession);
    }

    PlayerSocial Social;
    TestPlayer* Reconnecting = nullptr;
    WorldSession* OriginalSession = nullptr;
    std::vector<TestPlayer*> AddedPlayers;
    std::vector<uint32> RegisteredGuilds;
    std::vector<std::unique_ptr<WorldSession>> ExtraSessions;
};
} // namespace

TEST_F(LoginToCharInWorldTest, PerCharacterAccountDataSurvivesReconnect)
{
    constexpr std::array<std::pair<AccountDataType, time_t>, 5> expectedTimes = {{
        { PER_CHARACTER_CONFIG_CACHE,   1700000101 },
        { PER_CHARACTER_BINDINGS_CACHE, 1700000103 },
        { PER_CHARACTER_MACROS_CACHE,   1700000105 },
        { PER_CHARACTER_LAYOUT_CACHE,   1700000106 },
        { PER_CHARACTER_CHAT_CACHE,     1700000107 }
    }};
    std::string const macroPayload = "MACRO 16777217 \"ReconnectMacro\" INV_Misc_QuestionMark\n/say back\nEND\n";

    for (auto const& [type, ts] : expectedTimes)
    {
        AccountData* slot = OriginalSession->GetAccountData(type);
        slot->Time = ts;
        slot->Data = (type == PER_CHARACTER_MACROS_CACHE) ? macroPayload : "entry=1\n";
    }

    WorldSession* newSession = CreateFreshSession(1, "reconnected");
    AccountData* globalSlot = newSession->GetAccountData(GLOBAL_MACROS_CACHE);
    globalSlot->Time = 1700000999;
    globalSlot->Data = "global-macro-from-db";

    ReconnectWith(newSession, OriginalSession);

    bool foundTimes = false;
    for (CapturedPacket const& cap : ReconnectLoginPacketCapture::Packets)
    {
        if (cap.Session != newSession || cap.Opcode != SMSG_ACCOUNT_DATA_TIMES)
            continue;

        WorldPacket packet = ReconnectLoginPacketCapture::ToWorldPacket(cap);
        uint32 serverTime = 0;
        uint8 unk = 0;
        uint32 mask = 0;
        packet >> serverTime >> unk >> mask;
        ASSERT_EQ(mask, uint32(PER_CHARACTER_CACHE_MASK));

        for (auto const& [type, expectedTs] : expectedTimes)
        {
            uint32 wireTs = 0;
            packet >> wireTs;
            EXPECT_EQ(wireTs, uint32(expectedTs));
        }
        foundTimes = true;
    }
    ASSERT_TRUE(foundTimes);

    EXPECT_EQ(newSession->GetAccountData(PER_CHARACTER_MACROS_CACHE)->Data, macroPayload);
    EXPECT_EQ(newSession->GetAccountData(GLOBAL_MACROS_CACHE)->Time, 1700000999);
    EXPECT_EQ(newSession->GetAccountData(GLOBAL_MACROS_CACHE)->Data, "global-macro-from-db");

    ReconnectLoginPacketCapture::Packets.clear();
    WorldPacket req(CMSG_REQUEST_ACCOUNT_DATA, 4);
    req << uint32(PER_CHARACTER_MACROS_CACHE);
    newSession->HandleRequestAccountData(req);

    bool foundUpdate = false;
    for (CapturedPacket const& cap : ReconnectLoginPacketCapture::Packets)
    {
        if (cap.Session != newSession || cap.Opcode != SMSG_UPDATE_ACCOUNT_DATA)
            continue;

        WorldPacket packet = ReconnectLoginPacketCapture::ToWorldPacket(cap);
        ObjectGuid guid;
        uint32 type = 0;
        uint32 ts = 0;
        uint32 uncompressedSize = 0;
        packet >> guid >> type >> ts >> uncompressedSize;
        EXPECT_EQ(guid, Reconnecting->GetGUID());
        EXPECT_EQ(type, uint32(PER_CHARACTER_MACROS_CACHE));
        EXPECT_EQ(ts, 1700000105u);
        EXPECT_EQ(uncompressedSize, macroPayload.size());
        foundUpdate = true;
    }
    EXPECT_TRUE(foundUpdate);
}

TEST_F(LoginToCharInWorldTest, UnsavedTutorialFlagsSurviveReconnect)
{
    OriginalSession->SetTutorialInt(0, 0x0000002Au);
    OriginalSession->SetTutorialInt(3, 0x80000001u);

    WorldSession* secondSession = CreateFreshSession(1, "reconnect-1");
    ReconnectWith(secondSession, OriginalSession);

    EXPECT_EQ(secondSession->GetTutorialInt(0), 0x0000002Au);
    EXPECT_EQ(secondSession->GetTutorialInt(3), 0x80000001u);

    std::size_t tutorialPackets = 0;
    for (CapturedPacket const& cap : ReconnectLoginPacketCapture::Packets)
    {
        if (cap.Session != secondSession || cap.Opcode != SMSG_TUTORIAL_FLAGS)
            continue;

        WorldPacket packet = ReconnectLoginPacketCapture::ToWorldPacket(cap);
        std::array<uint32, MAX_ACCOUNT_TUTORIAL_VALUES> flags{};
        for (uint8 i = 0; i < MAX_ACCOUNT_TUTORIAL_VALUES; ++i)
            packet >> flags[i];

        EXPECT_EQ(flags[0], 0x0000002Au);
        EXPECT_EQ(flags[3], 0x80000001u);
        ++tutorialPackets;
    }
    EXPECT_EQ(tutorialPackets, 1u);

    // A second reconnect before any DB save still carries and resends the unsaved flags
    ReconnectLoginPacketCapture::Packets.clear();
    WorldSession* thirdSession = CreateFreshSession(1, "reconnect-2");
    ReconnectWith(thirdSession, secondSession);

    EXPECT_EQ(thirdSession->GetTutorialInt(0), 0x0000002Au);
    EXPECT_EQ(thirdSession->GetTutorialInt(3), 0x80000001u);

    std::size_t chainedPackets = 0;
    for (CapturedPacket const& cap : ReconnectLoginPacketCapture::Packets)
        if (cap.Session == thirdSession && cap.Opcode == SMSG_TUTORIAL_FLAGS)
            ++chainedPackets;

    EXPECT_EQ(chainedPackets, 1u);

    // Old session already saved (m_TutorialsChanged false) after new session loaded stale flags from DB
    ReconnectLoginPacketCapture::Packets.clear();
    WorldSession* staleNew = CreateFreshSession(1, "stale-db-new");
    ReconnectWith(staleNew, OriginalSession);

    EXPECT_EQ(staleNew->GetTutorialInt(0), 0x0000002Au);
    EXPECT_EQ(staleNew->GetTutorialInt(3), 0x80000001u);

    std::size_t savedPackets = 0;
    for (CapturedPacket const& cap : ReconnectLoginPacketCapture::Packets)
    {
        if (cap.Session != staleNew || cap.Opcode != SMSG_TUTORIAL_FLAGS)
            continue;

        WorldPacket packet = ReconnectLoginPacketCapture::ToWorldPacket(cap);
        std::array<uint32, MAX_ACCOUNT_TUTORIAL_VALUES> flags{};
        for (uint8 i = 0; i < MAX_ACCOUNT_TUTORIAL_VALUES; ++i)
            packet >> flags[i];

        EXPECT_EQ(flags[0], 0x0000002Au);
        EXPECT_EQ(flags[3], 0x80000001u);
        ++savedPackets;
    }
    EXPECT_EQ(savedPackets, 1u);
    // m_TutorialsChanged stays false (returns early without touching DB)
    staleNew->SaveTutorialsData(nullptr);

    // An unchanged session does not resend tutorial flags
    ReconnectLoginPacketCapture::Packets.clear();
    WorldSession* cleanOld = CreateFreshSession(1, "clean-old");
    WorldSession* cleanNew = CreateFreshSession(1, "clean-new");
    ReconnectWith(cleanNew, cleanOld);

    for (CapturedPacket const& cap : ReconnectLoginPacketCapture::Packets)
        EXPECT_NE(cap.Opcode, SMSG_TUTORIAL_FLAGS);
}

TEST_F(LoginToCharInWorldTest, GuildMotdAndRosterAreSentOnReconnectWithoutSignOnBroadcast)
{
    TestPlayer* guildmate = CreateTestPlayer(99102, "Guildmate");
    guildmate->SetName("Guildmate");
    ObjectAccessor::AddObject<Player>(Reconnecting);
    ObjectAccessor::AddObject<Player>(guildmate);
    AddedPlayers.push_back(Reconnecting);
    AddedPlayers.push_back(guildmate);

    TestReconnectGuild guild(9901, "Raid starts at 20:00");
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
    guild.AddRankForTest(GR_OFFICER, "Member", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
    guild.AddMemberForTest(Reconnecting, GR_GUILDMASTER);
    guild.AddMemberForTest(guildmate, GR_OFFICER);
    Reconnecting->SetInGuild(guild.GetId());
    Reconnecting->SetRank(GR_GUILDMASTER);
    guildmate->SetInGuild(guild.GetId());
    guildmate->SetRank(GR_OFFICER);
    sGuildMgr->AddGuild(&guild);
    RegisteredGuilds.push_back(guild.GetId());

    WorldSession* newSession = CreateFreshSession(1, "guild-reconnect");
    ReconnectWith(newSession, OriginalSession);

    bool foundMotd = false;
    bool foundRoster = false;
    for (CapturedPacket const& cap : ReconnectLoginPacketCapture::Packets)
    {
        if (cap.Opcode == SMSG_GUILD_EVENT)
        {
            WorldPacket packet = ReconnectLoginPacketCapture::ToWorldPacket(cap);
            uint8 eventType = 0;
            uint8 stringCount = 0;
            packet >> eventType >> stringCount;

            EXPECT_NE(eventType, uint8(GE_SIGNED_ON));
            if (cap.Session == newSession && eventType == uint8(GE_MOTD))
            {
                ASSERT_EQ(stringCount, 1u);
                std::string motd;
                packet >> motd;
                EXPECT_EQ(motd, "Raid starts at 20:00");
                foundMotd = true;
            }
        }
        else if (cap.Session == newSession && cap.Opcode == SMSG_GUILD_ROSTER)
        {
            WorldPacket packet = ReconnectLoginPacketCapture::ToWorldPacket(cap);
            uint32 memberCount = 0;
            std::string motd;
            std::string info;
            packet >> memberCount >> motd >> info;
            EXPECT_EQ(memberCount, 2u);
            EXPECT_EQ(motd, "Raid starts at 20:00");
            foundRoster = true;
        }
    }

    EXPECT_TRUE(foundMotd);
    EXPECT_TRUE(foundRoster);
}

TEST_F(LoginToCharInWorldTest, WeaponAndArmorProficienciesAreResentOnReconnect)
{
    constexpr uint32 weaponMask = (1u << ITEM_SUBCLASS_WEAPON_STAFF) | (1u << ITEM_SUBCLASS_WEAPON_WAND);
    constexpr uint32 armorMask = (1u << ITEM_SUBCLASS_ARMOR_MISC) | (1u << ITEM_SUBCLASS_ARMOR_CLOTH);

    Reconnecting->AddWeaponProficiency(weaponMask);
    Reconnecting->AddArmorProficiency(armorMask);

    Reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(Reconnecting);

    std::map<uint8, uint32> proficiencies;
    for (CapturedPacket const& cap : ReconnectLoginPacketCapture::Packets)
    {
        if (cap.Session != Reconnecting->GetSession() || cap.Opcode != SMSG_SET_PROFICIENCY)
            continue;

        WorldPacket packet = ReconnectLoginPacketCapture::ToWorldPacket(cap);
        uint8 itemClass = 0;
        uint32 mask = 0;
        packet >> itemClass >> mask;
        proficiencies[itemClass] = mask;
    }

    ASSERT_EQ(proficiencies.count(uint8(ITEM_CLASS_WEAPON)), 1u);
    EXPECT_EQ(proficiencies[uint8(ITEM_CLASS_WEAPON)], weaponMask);
    ASSERT_EQ(proficiencies.count(uint8(ITEM_CLASS_ARMOR)), 1u);
    EXPECT_EQ(proficiencies[uint8(ITEM_CLASS_ARMOR)], armorMask);
}
