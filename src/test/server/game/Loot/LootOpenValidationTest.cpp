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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "PlayerMovementMgr.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <vector>

namespace
{
struct LootResponseEvent
{
    ObjectGuid LootGuid;
    uint8 LootType;
    uint8 Error;
};

class LootOpenPacketCapture : public ServerScript
{
public:
    LootOpenPacketCapture() : ServerScript("LootOpenPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != Session)
            return;

        if (packet.GetOpcode() == SMSG_LOOT_RESPONSE)
        {
            WorldPacket copy(packet);
            ObjectGuid guid;
            uint8 lootType = 0;
            copy >> guid >> lootType;
            uint8 error = 0;
            if (lootType == LOOT_NONE && copy.rpos() < copy.size())
                copy >> error;

            Responses.push_back({ guid, lootType, error });
        }
        else if (packet.GetOpcode() == SMSG_LOOT_RELEASE_RESPONSE)
        {
            WorldPacket copy(packet);
            ObjectGuid guid;
            uint8 released = 0;
            copy >> guid >> released;
            if (released)
                Releases.push_back(guid);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new LootOpenPacketCapture();
    }

    inline static LootOpenPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<LootResponseEvent> Responses;
    inline static std::vector<ObjectGuid> Releases;
};

class LootOpenValidationTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        LootOpenPacketCapture::EnsureRegistered();

        Looter = CreateTestPlayer(9301, "Looter");
        Looter->SetName("Looter");
        Looter->Relocate(0.0f, 0.0f, 10.0f, 0.0f);
        Looter->GetMovementMgr().SetFallInformation(0, 10.0f);
        ObjectAccessor::AddObject<Player>(Looter);

        OtherUnit = CreateTestCreature(9402, 299, TEST_FACTION_HOSTILE_TO_ALL);
        OtherUnit->Relocate(2.0f, 0.0f, 10.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(OtherUnit->GetGUID(), OtherUnit);

        Corpse = CreateTestCreature(9401, 15209, TEST_FACTION_HOSTILE_TO_ALL);
        Corpse->SetAlive(false);
        Corpse->Relocate(1.0f, 0.0f, 10.0f, 0.0f);
        Corpse->SetLootRecipient(Looter, false);
        Corpse->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
        Corpse->loot.gold = 100;
        GetTestMap()->GetObjectsStore().Insert<Creature>(Corpse->GetGUID(), Corpse);

        LootOpenPacketCapture::Session = Looter->GetSession();
        LootOpenPacketCapture::Responses.clear();
        LootOpenPacketCapture::Releases.clear();
        LootOpenPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        LootOpenPacketCapture::Capturing = false;
        LootOpenPacketCapture::Session = nullptr;
        LootOpenPacketCapture::Responses.clear();
        LootOpenPacketCapture::Releases.clear();

        Looter->m_mover = Looter;
        Corpse->loot.clear();
        GetTestMap()->GetObjectsStore().Remove<Creature>(Corpse->GetGUID());
        GetTestMap()->GetObjectsStore().Remove<Creature>(OtherUnit->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Looter);

        IntegrationTestFixture::TearDown();
    }

    void SendOpenLoot()
    {
        WorldPacket pkt(CMSG_LOOT, 8);
        pkt << Corpse->GetGUID();
        Looter->GetSession()->HandleLootOpcode(pkt);
    }

    TestPlayer* Looter = nullptr;
    TestCreature* Corpse = nullptr;
    TestCreature* OtherUnit = nullptr;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(LootOpenValidationTest, StunnedPlayerReceivesLootErrorStunned)
{
    Looter->SetUnitFlag(UNIT_FLAG_STUNNED);

    SendOpenLoot();

    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    ASSERT_EQ(LootOpenPacketCapture::Responses.size(), 1u);
    EXPECT_EQ(LootOpenPacketCapture::Responses[0].LootGuid, Corpse->GetGUID());
    EXPECT_EQ(LootOpenPacketCapture::Responses[0].LootType, LOOT_NONE);
    EXPECT_EQ(LootOpenPacketCapture::Responses[0].Error, LOOT_ERROR_STUNNED);
}

// cppcheck-suppress syntaxError
TEST_F(LootOpenValidationTest, DeadPlayerReceivesLootRelease)
{
    Looter->setDeathState(DeathState::Dead);

    SendOpenLoot();

    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_TRUE(LootOpenPacketCapture::Responses.empty());
    ASSERT_EQ(LootOpenPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootOpenPacketCapture::Releases[0], Corpse->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(LootOpenValidationTest, CharmedPlayerCannotOpenLoot)
{
    Looter->SetGuidValue(UNIT_FIELD_CHARMEDBY, OtherUnit->GetGUID());

    SendOpenLoot();

    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_TRUE(LootOpenPacketCapture::Responses.empty());
    ASSERT_EQ(LootOpenPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootOpenPacketCapture::Releases[0], Corpse->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(LootOpenValidationTest, NonActiveMoverCannotOpenLoot)
{
    Looter->m_mover = OtherUnit;

    SendOpenLoot();

    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_TRUE(LootOpenPacketCapture::Responses.empty());
    ASSERT_EQ(LootOpenPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootOpenPacketCapture::Releases[0], Corpse->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(LootOpenValidationTest, FearedPlayerCannotOpenLoot)
{
    Looter->AddUnitState(UNIT_STATE_FLEEING);

    SendOpenLoot();

    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_TRUE(LootOpenPacketCapture::Responses.empty());
    ASSERT_EQ(LootOpenPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootOpenPacketCapture::Releases[0], Corpse->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(LootOpenValidationTest, ConfusedPlayerCannotOpenLoot)
{
    Looter->AddUnitState(UNIT_STATE_CONFUSED);

    SendOpenLoot();

    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_TRUE(LootOpenPacketCapture::Responses.empty());
    ASSERT_EQ(LootOpenPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootOpenPacketCapture::Releases[0], Corpse->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(LootOpenValidationTest, FallingFlagPlayerCannotOpenLoot)
{
    Looter->AddUnitMovementFlag(MOVEMENTFLAG_FALLING);

    SendOpenLoot();

    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_TRUE(LootOpenPacketCapture::Responses.empty());
    ASSERT_EQ(LootOpenPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootOpenPacketCapture::Releases[0], Corpse->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(LootOpenValidationTest, FallingFarFlagPlayerCannotOpenLoot)
{
    Looter->AddUnitMovementFlag(MOVEMENTFLAG_FALLING_FAR);

    SendOpenLoot();

    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_TRUE(LootOpenPacketCapture::Responses.empty());
    ASSERT_EQ(LootOpenPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootOpenPacketCapture::Releases[0], Corpse->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(LootOpenValidationTest, LoweredHeightWithoutFallingFlagStillOpensLoot)
{
    // Simulates standing on a descending transport or right after a vehicle exit where the stored fall height
    // is still above the player's Z without MOVEMENTFLAG_FALLING set.
    Looter->GetMovementMgr().SetFallInformation(100, 50.0f);

    SendOpenLoot();

    EXPECT_EQ(Looter->GetLootGUID(), Corpse->GetGUID());
    ASSERT_EQ(LootOpenPacketCapture::Responses.size(), 1u);
    EXPECT_EQ(LootOpenPacketCapture::Responses[0].LootGuid, Corpse->GetGUID());
    EXPECT_EQ(LootOpenPacketCapture::Responses[0].LootType, LOOT_CORPSE);
}

// cppcheck-suppress syntaxError
TEST_F(LootOpenValidationTest, StandingFreePlayerOpensLootNormally)
{
    SendOpenLoot();

    EXPECT_EQ(Looter->GetLootGUID(), Corpse->GetGUID());
    ASSERT_EQ(LootOpenPacketCapture::Responses.size(), 1u);
    EXPECT_EQ(LootOpenPacketCapture::Responses[0].LootGuid, Corpse->GetGUID());
    EXPECT_EQ(LootOpenPacketCapture::Responses[0].LootType, LOOT_CORPSE);
}
