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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "Common.h"
#include "Creature.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Trainer.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_CLASS_TRAINER_ENTRY      = 96101;
constexpr uint32 TEST_CLASS_TRAINER_ID         = 96101;
constexpr uint32 TEST_TRADESKILL_TRAINER_ENTRY = 96102;
constexpr uint32 TEST_TRADESKILL_TRAINER_ID    = 96102;
constexpr uint32 TEST_MOUNT_TRAINER_ENTRY      = 96103;
constexpr uint32 TEST_MOUNT_TRAINER_ID         = 96103;
constexpr uint32 TEST_PET_TRAINER_ENTRY        = 96104;
constexpr uint32 TEST_PET_TRAINER_ID           = 96104;

class TalentWipeTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    uint32 GetUsedTalentCountForTest() const { return m_usedTalentCount; }

    void SetTalentStateForTest(uint8 playerClass, uint8 level, uint32 usedCount)
    {
        SetByteValue(UNIT_FIELD_BYTES_0, 1, playerClass);
        SetLevel(level);
        m_usedTalentCount = usedCount;
        m_resetTalentsCost = 0;
        m_resetTalentsTime = 0;
        SetFreeTalentPoints(0);
    }
};

class CreatureCanResetTalentsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        auto* session = new WorldSession(9610, "TalentTrainerTester", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        Actor = new TalentWipeTestPlayer(session);
        Actor->ForceInitValues(9610);
        session->SetPlayer(Actor);
        Actor->SetSession(session);
        Actor->SetMap(GetTestMap());
        Actor->AddToWorld();
        Actor->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Actor->Relocate(100.0f, 100.0f, 0.0f, 0.0f);
    }

    void TearDown() override
    {
        for (ObjectGuid guid : _mapCreatures)
            GetTestMap()->GetObjectsStore().Remove<Creature>(guid);

        _mapCreatures.clear();

        for (auto const& [entry, trainerId] : _registeredTrainers)
            sObjectMgr->RemoveTrainerForTest(entry, trainerId);

        _registeredTrainers.clear();

        if (Actor)
        {
            if (Actor->IsInWorld())
                Actor->RemoveFromWorld();

            Actor = nullptr;
        }

        IntegrationTestFixture::TearDown();
    }

    TestCreature* CreateTrainer(ObjectGuid::LowType guidLow, uint32 entry, uint32 trainerId,
        Trainer::Type type, uint32 requirement, uint32 npcFlags = UNIT_NPC_FLAG_TRAINER)
    {
        sObjectMgr->AddTrainerForTest(entry, trainerId, type, requirement);
        _registeredTrainers.emplace_back(entry, trainerId);

        TestCreature* trainer = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
        trainer->SetEntry(entry);
        trainer->ReplaceAllNpcFlags(NPCFlags(npcFlags));
        trainer->Relocate(102.0f, 100.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(trainer->GetGUID(), trainer);
        _mapCreatures.push_back(trainer->GetGUID());
        return trainer;
    }

    TalentWipeTestPlayer* Actor = nullptr;

private:
    std::vector<ObjectGuid> _mapCreatures;
    std::vector<std::pair<uint32, uint32>> _registeredTrainers;
};
}

TEST_F(CreatureCanResetTalentsTest, NonClassTrainersCannotResetClassTalents)
{
    Actor->SetTalentStateForTest(CLASS_PRIEST, 80, 0);

    TestCreature* tradeskill = CreateTrainer(9611, TEST_TRADESKILL_TRAINER_ENTRY, TEST_TRADESKILL_TRAINER_ID,
        Trainer::Type::Tradeskill, 0, UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_TRAINER_PROFESSION);
    TestCreature* mount = CreateTrainer(9612, TEST_MOUNT_TRAINER_ENTRY, TEST_MOUNT_TRAINER_ID,
        Trainer::Type::Mount, 0, UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_TRAINER_PROFESSION);
    TestCreature* pet = CreateTrainer(9613, TEST_PET_TRAINER_ENTRY, TEST_PET_TRAINER_ID,
        Trainer::Type::Pet, 0, UNIT_NPC_FLAG_TRAINER);

    EXPECT_FALSE(tradeskill->CanResetTalents(Actor));
    EXPECT_FALSE(mount->CanResetTalents(Actor, false));
    EXPECT_FALSE(pet->CanResetTalents(Actor, false));
}

TEST_F(CreatureCanResetTalentsTest, OnlyPetTrainersCanResetPetTalents)
{
    Actor->SetTalentStateForTest(CLASS_HUNTER, 80, 0);

    TestCreature* classTrainer = CreateTrainer(9614, TEST_CLASS_TRAINER_ENTRY, TEST_CLASS_TRAINER_ID,
        Trainer::Type::Class, CLASS_HUNTER, UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_TRAINER_CLASS);
    TestCreature* tradeskill = CreateTrainer(9615, TEST_TRADESKILL_TRAINER_ENTRY, TEST_TRADESKILL_TRAINER_ID,
        Trainer::Type::Tradeskill, 0, UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_TRAINER_PROFESSION);
    TestCreature* mount = CreateTrainer(9616, TEST_MOUNT_TRAINER_ENTRY, TEST_MOUNT_TRAINER_ID,
        Trainer::Type::Mount, 0, UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_TRAINER_PROFESSION);
    TestCreature* pet = CreateTrainer(9617, TEST_PET_TRAINER_ENTRY, TEST_PET_TRAINER_ID,
        Trainer::Type::Pet, 0, UNIT_NPC_FLAG_TRAINER);

    EXPECT_TRUE(classTrainer->CanResetTalents(Actor));
    EXPECT_TRUE(classTrainer->CanResetTalents(Actor, false));
    EXPECT_FALSE(classTrainer->CanResetTalents(Actor, true));
    EXPECT_FALSE(tradeskill->CanResetTalents(Actor, true));
    EXPECT_FALSE(mount->CanResetTalents(Actor, true));
    EXPECT_TRUE(pet->CanResetTalents(Actor, true));
}

TEST_F(CreatureCanResetTalentsTest, HandleTalentWipeConfirmRejectsNonClassTrainer)
{
    Actor->SetTalentStateForTest(CLASS_PRIEST, 80, 5);
    Actor->SetMoney(2 * GOLD);

    TestCreature* tradeskill = CreateTrainer(9618, TEST_TRADESKILL_TRAINER_ENTRY, TEST_TRADESKILL_TRAINER_ID,
        Trainer::Type::Tradeskill, 0, UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_TRAINER_PROFESSION);
    ASSERT_EQ(Actor->GetNPCIfCanInteractWith(tradeskill->GetGUID(), UNIT_NPC_FLAG_TRAINER), tradeskill);

    WorldPacket packet(MSG_TALENT_WIPE_CONFIRM, 8);
    packet << tradeskill->GetGUID();
    Actor->GetSession()->HandleTalentWipeConfirmOpcode(packet);

    EXPECT_EQ(Actor->GetUsedTalentCountForTest(), 5u);
    EXPECT_EQ(Actor->GetMoney(), uint32(2 * GOLD));
}
