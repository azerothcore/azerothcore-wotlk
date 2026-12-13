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

#include "CharacterCache.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "WorldSessionMgr.h"
#include <string>
#include <vector>

namespace
{
struct CapturedInvalidate
{
    WorldSession* Session = nullptr;
    std::vector<uint8> Body;
};

class InvalidatePlayerCapture : public ServerScript
{
public:
    InvalidatePlayerCapture() : ServerScript("InvalidatePlayerCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active || packet.GetOpcode() != SMSG_INVALIDATE_PLAYER)
            return;

        CapturedInvalidate entry;
        entry.Session = session;
        if (!packet.empty())
            entry.Body.assign(packet.contents(), packet.contents() + packet.size());

        Packets.push_back(std::move(entry));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new InvalidatePlayerCapture();
    }

    static std::vector<CapturedInvalidate> ForSession(WorldSession* session)
    {
        std::vector<CapturedInvalidate> result;
        for (auto const& pkt : Packets)
        {
            if (pkt.Session == session)
                result.push_back(pkt);
        }

        return result;
    }

    inline static InvalidatePlayerCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<CapturedInvalidate> Packets;
};

ObjectGuid DecodeInvalidatePlayerGuid(CapturedInvalidate const& pkt)
{
    ByteBuffer buf(pkt.Body.size());
    if (!pkt.Body.empty())
        buf.append(pkt.Body.data(), pkt.Body.size());

    ObjectGuid guid;
    buf >> guid;
    EXPECT_EQ(buf.rpos(), buf.size());
    return guid;
}

class InvalidatePlayerTest : public IntegrationTestFixture
{
protected:
    static constexpr ObjectGuid::LowType TargetGuidLow = 900101;
    static constexpr ObjectGuid::LowType UnknownGuidLow = 900102;

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        InvalidatePlayerCapture::EnsureRegistered();

        ViewerA = CreateTestPlayer(90011, "ViewerA");
        ViewerB = CreateTestPlayer(90012, "ViewerB");
        NotInWorld = CreateTestPlayer(90013, "LobbyViewer");
        NotInWorld->RemoveFromWorld();

        sWorldSessionMgr->AddSessionForTest(ViewerA->GetSession());
        sWorldSessionMgr->AddSessionForTest(ViewerB->GetSession());
        sWorldSessionMgr->AddSessionForTest(NotInWorld->GetSession());

        TargetGuid = ObjectGuid::Create<HighGuid::Player>(TargetGuidLow);
        sCharacterCache->AddCharacterCacheEntry(
            TargetGuid, 90014, "OldName", GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);

        InvalidatePlayerCapture::Packets.clear();
        InvalidatePlayerCapture::Active = true;
    }

    void TearDown() override
    {
        InvalidatePlayerCapture::Active = false;
        InvalidatePlayerCapture::Packets.clear();

        if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByGuid(TargetGuid))
        {
            std::string const name = entry->Name;
            sCharacterCache->DeleteCharacterCacheEntry(TargetGuid, name);
        }

        sWorldSessionMgr->RemoveSessionForTest(ViewerA->GetSession()->GetAccountId());
        sWorldSessionMgr->RemoveSessionForTest(ViewerB->GetSession()->GetAccountId());
        sWorldSessionMgr->RemoveSessionForTest(NotInWorld->GetSession()->GetAccountId());

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* ViewerA = nullptr;
    TestPlayer* ViewerB = nullptr;
    TestPlayer* NotInWorld = nullptr;
    ObjectGuid TargetGuid;
};
}

// Updating cached character data (rename, customize, race/faction change) must broadcast
// SMSG_INVALIDATE_PLAYER with the character's 8-byte GUID to every in-world session so
// clients drop stale name-cache entries.
// cppcheck-suppress syntaxError
TEST_F(InvalidatePlayerTest, UpdateCharacterDataBroadcastsToInWorldSessions)
{
    sCharacterCache->UpdateCharacterData(TargetGuid, "NewName", uint8(GENDER_FEMALE), uint8(RACE_DWARF));

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByGuid(TargetGuid);
    ASSERT_NE(entry, nullptr);
    EXPECT_EQ(entry->Name, "NewName");
    EXPECT_EQ(entry->Sex, GENDER_FEMALE);
    EXPECT_EQ(entry->Race, RACE_DWARF);
    EXPECT_EQ(sCharacterCache->GetCharacterCacheByName("OldName"), nullptr);
    EXPECT_EQ(sCharacterCache->GetCharacterCacheByName("NewName"), entry);

    auto const sentA = InvalidatePlayerCapture::ForSession(ViewerA->GetSession());
    auto const sentB = InvalidatePlayerCapture::ForSession(ViewerB->GetSession());
    auto const sentLobby = InvalidatePlayerCapture::ForSession(NotInWorld->GetSession());

    ASSERT_EQ(sentA.size(), 1u);
    ASSERT_EQ(sentB.size(), 1u);
    EXPECT_TRUE(sentLobby.empty());

    EXPECT_EQ(sentA[0].Body.size(), sizeof(uint64));
    EXPECT_EQ(DecodeInvalidatePlayerGuid(sentA[0]), TargetGuid);
    EXPECT_EQ(sentB[0].Body.size(), sizeof(uint64));
    EXPECT_EQ(DecodeInvalidatePlayerGuid(sentB[0]), TargetGuid);
}

// Updating a GUID absent from the character cache must not broadcast an invalidation packet.
// cppcheck-suppress syntaxError
TEST_F(InvalidatePlayerTest, UpdateCharacterDataMissingGuidDoesNotBroadcast)
{
    ObjectGuid const missingGuid = ObjectGuid::Create<HighGuid::Player>(UnknownGuidLow);
    sCharacterCache->UpdateCharacterData(missingGuid, "GhostName");

    EXPECT_TRUE(InvalidatePlayerCapture::Packets.empty());
}
