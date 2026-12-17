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
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "PetitionMgr.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

class PetitionDeclineCapture : public ServerScript
{
public:
    PetitionDeclineCapture() : ServerScript("PetitionDeclineCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != MSG_PETITION_DECLINE)
            return;

        Sent.push_back({ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new PetitionDeclineCapture();
    }

    inline static PetitionDeclineCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

class PetitionDeclineTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        PetitionDeclineCapture::EnsureRegistered();

        Owner = CreateTestPlayer(1, "PetitionOwner");
        Owner->SetName("PetitionOwner");
        ObjectAccessor::AddObject<Player>(Owner);

        Decliner = CreateTestPlayer(2, "PetitionDecliner");
        Decliner->SetName("PetitionDecliner");
        ObjectAccessor::AddObject<Player>(Decliner);

        PetitionGuid = ObjectGuid::Create<HighGuid::Item>(1001);
        sPetitionMgr->AddPetition(PetitionGuid, Owner->GetGUID(), "TestGuild", GUILD_CHARTER_TYPE, 1);

        PetitionDeclineCapture::Sent.clear();
        PetitionDeclineCapture::Capturing = true;
    }

    void TearDown() override
    {
        PetitionDeclineCapture::Capturing = false;
        PetitionDeclineCapture::Sent.clear();

        sPetitionMgr->RemovePetition(PetitionGuid);
        ObjectAccessor::RemoveObject<Player>(Decliner);
        ObjectAccessor::RemoveObject<Player>(Owner);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Owner = nullptr;
    TestPlayer* Decliner = nullptr;
    ObjectGuid PetitionGuid;
};
}

// cppcheck-suppress syntaxError
TEST_F(PetitionDeclineTest, DeclineNotifiesOnlineOwner)
{
    WorldPacket recv(MSG_PETITION_DECLINE, 8);
    recv << PetitionGuid;

    Decliner->GetSession()->HandlePetitionDeclineOpcode(recv);

    ASSERT_EQ(PetitionDeclineCapture::Sent.size(), 1u);
    EXPECT_EQ(PetitionDeclineCapture::Sent[0].Session, Owner->GetSession());

    WorldPacket response(PetitionDeclineCapture::Sent[0].Packet);
    EXPECT_EQ(response.size(), 8u);

    ObjectGuid declinerGuid;
    response >> declinerGuid;
    EXPECT_EQ(declinerGuid, Decliner->GetGUID());
    EXPECT_EQ(response.rpos(), response.size());
}

// cppcheck-suppress syntaxError
TEST_F(PetitionDeclineTest, DeclineUnknownPetitionSendsNothing)
{
    WorldPacket recv(MSG_PETITION_DECLINE, 8);
    recv << ObjectGuid::Create<HighGuid::Item>(9999);

    Decliner->GetSession()->HandlePetitionDeclineOpcode(recv);

    EXPECT_TRUE(PetitionDeclineCapture::Sent.empty());
}

// cppcheck-suppress syntaxError
TEST_F(PetitionDeclineTest, DeclineOfflineOwnerSendsNothing)
{
    ObjectAccessor::RemoveObject<Player>(Owner);

    WorldPacket recv(MSG_PETITION_DECLINE, 8);
    recv << PetitionGuid;

    Decliner->GetSession()->HandlePetitionDeclineOpcode(recv);

    EXPECT_TRUE(PetitionDeclineCapture::Sent.empty());
}
