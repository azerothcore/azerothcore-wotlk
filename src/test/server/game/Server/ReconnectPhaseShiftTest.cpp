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

#include "AreaDefines.h"
#include "CreatureAI.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "WorldStateDefines.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <map>
#include <vector>

namespace
{
constexpr uint32 PHASE_TWILIGHT_REALM = 32;

constexpr uint32 NPC_HIGHLORD_DARION_MOGRAINE = 29173;
constexpr ObjectGuid::LowType SPAWN_HIGHLORD_DARION_MOGRAINE = 130956;

/// Records the phase masks and the initial world states sent to one session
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

            uint16 const count = packet.read<uint16>(12);
            for (uint16 i = 0; i < count; ++i)
                WorldStates[packet.read<uint32>(14 + i * 8)] = packet.read<uint32>(18 + i * 8);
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
        WorldStates.clear();
    }

    inline static PhaseShiftCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint32> Masks;
    inline static bool WorldStatesSent = false;
    inline static std::size_t MasksBeforeWorldStates = 0;
    inline static std::map<uint32, uint32> WorldStates;
};

/// Answers for the running countdown of the battle for Light's Hope Chapel
class MograineCountdownAI : public CreatureAI
{
public:
    explicit MograineCountdownAI(Creature* creature) : CreatureAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override { }

    uint32 GetData(uint32 type) const override
    {
        switch (type)
        {
            case WORLD_STATE_BATTLE_FOR_LIGHTS_HOPE_DEFENDERS_COUNT:
                return 300;
            case WORLD_STATE_BATTLE_FOR_LIGHTS_HOPE_COUNTDOWN_TIME:
                return 4;
            default:
                return 0;
        }
    }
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

TEST_F(ReconnectPhaseShiftTest, ScarletEnclaveSendsTheBattleForLightsHope)
{
    TestCreature* mograine = CreateTestCreature(1, NPC_HIGHLORD_DARION_MOGRAINE, TEST_FACTION_HOSTILE_TO_ALL);
    MograineCountdownAI mograineAI(mograine);
    mograine->SetAI(&mograineAI);
    GetTestMap()->GetCreatureBySpawnIdStore().emplace(SPAWN_HIGHLORD_DARION_MOGRAINE, mograine);

    Reconnecting->SendInitWorldStates(AREA_PLAGUELANDS_THE_SCARLET_ENCLAVE, 0);

    GetTestMap()->GetCreatureBySpawnIdStore().clear();
    mograine->SetAI(nullptr);

    EXPECT_EQ(PhaseShiftCapture::WorldStates[WORLD_STATE_BATTLE_FOR_LIGHTS_HOPE_DEFENDERS_COUNT], 300u);
    EXPECT_EQ(PhaseShiftCapture::WorldStates[WORLD_STATE_BATTLE_FOR_LIGHTS_HOPE_COUNTDOWN_TIME], 4u);
}
