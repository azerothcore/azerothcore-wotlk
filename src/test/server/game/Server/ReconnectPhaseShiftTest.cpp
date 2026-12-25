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

#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <vector>

namespace
{
constexpr uint32 PHASE_TWILIGHT_REALM = 32;

/// Records the phase masks sent to one session, and how many of them came before SMSG_INIT_WORLD_STATES
class PhaseShiftCapture : public ServerScript
{
public:
    PhaseShiftCapture() : ServerScript("PhaseShiftCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == SMSG_SET_PHASE_SHIFT)
            Masks.push_back(packet.read<uint32>(0));
        else if (packet.GetOpcode() == SMSG_INIT_WORLD_STATES && !WorldStatesSent)
        {
            WorldStatesSent = true;
            MasksBeforeWorldStates = Masks.size();
        }
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new PhaseShiftCapture();

        Session = session;
        Masks.clear();
        WorldStatesSent = false;
        MasksBeforeWorldStates = 0;
    }

    inline static PhaseShiftCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint32> Masks;
    inline static bool WorldStatesSent = false;
    inline static std::size_t MasksBeforeWorldStates = 0;
};

class ReconnectPhaseShiftTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Reconnecting = CreateTestPlayer(1, "Reconnecting");
        Reconnecting->SetSocialForTest(&Social);
        PhaseShiftCapture::Start(Reconnecting->GetSession());
    }

    void TearDown() override
    {
        PhaseShiftCapture::Session = nullptr;
        Reconnecting->SetSocialForTest(nullptr);
        IntegrationTestFixture::TearDown();
    }

    PlayerSocial Social;
    TestPlayer* Reconnecting = nullptr;
};
}

TEST_F(ReconnectPhaseShiftTest, PhasedCharacterStillInWorldSendsItsPhase)
{
    Reconnecting->SetPhaseMask(PHASE_TWILIGHT_REALM, false);

    Reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(Reconnecting);

    ASSERT_EQ(PhaseShiftCapture::Masks.size(), 1u);
    EXPECT_EQ(PhaseShiftCapture::Masks[0], PHASE_TWILIGHT_REALM);
    ASSERT_TRUE(PhaseShiftCapture::WorldStatesSent);
    EXPECT_EQ(PhaseShiftCapture::MasksBeforeWorldStates, 1u);
}
