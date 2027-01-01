/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "DatabaseEnv.h"
#include "Opcodes.h"
#include "Pet.h"
#include "PetPackets.h"
#include "PreparedStatement.h"
#include "ScriptDefines/ServerScript.h"
#include "Transaction.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <variant>
#include <vector>

namespace
{
struct CapturedPetSpells
{
    WorldSession* Session;
    WorldPacket Packet;
};

class PetSpellsCapture : public ServerScript
{
public:
    PetSpellsCapture() : ServerScript("PetSpellsCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != SMSG_PET_SPELLS)
            return;

        Sent.push_back({ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new PetSpellsCapture();
    }

    inline static PetSpellsCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPetSpells> Sent;
};

class TestHunterPet : public Pet
{
public:
    explicit TestHunterPet(Player* owner) : Pet(owner, HUNTER_PET) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
    {
        // Entry 0 makes Pet::SavePetToDB return early without touching CharacterDatabase.
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        GetCharmInfo()->SetPetNumber(guidLow, false);
        SetMaxPower(POWER_HAPPINESS, HAPPINESS_LEVEL_SIZE * 3);
        SetPower(POWER_HAPPINESS, InitialHappiness);
    }

    static constexpr uint32 InitialHappiness = 600000;
};

class PetAbandonTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        PetSpellsCapture::EnsureRegistered();

        Owner = CreateTestPlayer(1, "PetOwner");
        OtherNoStable = CreateTestPlayer(2, "OtherNoStable");
        OtherWithStable = CreateTestPlayer(3, "OtherWithStable");
        OtherWithStable->GetOrInitPetStable();

        _petTemplate = new CreatureTemplate();
        _petTemplate->Entry = 0;
        _petTemplate->family = CREATURE_FAMILY_WOLF;

        HunterPet = new TestHunterPet(Owner);
        HunterPet->ForceInitValues(42, _petTemplate);
        HunterPet->SetMap(Owner->GetMap());
        Owner->GetMap()->GetObjectsStore().Insert<Creature>(HunterPet->GetGUID(), HunterPet);
        HunterPet->AddToWorld();

        Owner->SetMinion(HunterPet, true);

        PetStable& ownerStable = Owner->GetOrInitPetStable();
        PetStable::PetInfo& petInfo = ownerStable.CurrentPet.emplace();
        petInfo.PetNumber = HunterPet->GetCharmInfo()->GetPetNumber();
        petInfo.CreatureId = 299;
        petInfo.Type = HUNTER_PET;

        PetSpellsCapture::Sent.clear();
        PetSpellsCapture::Capturing = true;
    }

    void TearDown() override
    {
        PetSpellsCapture::Capturing = false;
        PetSpellsCapture::Sent.clear();

        if (HunterPet)
        {
            if (HunterPet->GetOwnerGUID() == Owner->GetGUID() && !HunterPet->m_removed)
                Owner->SetMinion(HunterPet, false);

            Owner->GetMap()->GetObjectsStore().Remove<Creature>(HunterPet->GetGUID());
            if (HunterPet->IsInWorld())
                HunterPet->RemoveFromWorld();

            delete HunterPet;
            HunterPet = nullptr;
        }

        delete _petTemplate;
        _petTemplate = nullptr;

        IntegrationTestFixture::TearDown();
    }

    static void SendAbandon(TestPlayer* sender, ObjectGuid petGuid)
    {
        WorldPacket raw(CMSG_PET_ABANDON, 8);
        raw << petGuid;

        WorldPackets::Pet::PetAbandon packet(std::move(raw));
        packet.Read();
        sender->GetSession()->HandlePetAbandon(packet);
    }

    TestPlayer* Owner = nullptr;
    TestPlayer* OtherNoStable = nullptr;
    TestPlayer* OtherWithStable = nullptr;
    TestHunterPet* HunterPet = nullptr;

private:
    CreatureTemplate* _petTemplate = nullptr;
};

std::vector<uint32> PopQueuedPreparedStatementIndices()
{
    std::vector<uint32> indices;
    while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
    {
        if (auto* task = dynamic_cast<TransactionTask*>(operation))
        {
            for (SQLElementData const& elem : task->GetTransactionForTest()->GetQueriesForTest())
            {
                if (elem.type != SQL_ELEMENT_PREPARED)
                    continue;

                indices.push_back(std::get<PreparedStatementBase*>(elem.element)->GetIndex());
            }
        }

        delete operation;
    }

    return indices;
}

bool HasQueuedPreparedStatement(std::vector<uint32> const& statements, uint32 index)
{
    return std::find(statements.begin(), statements.end(), index) != statements.end();
}
}

// cppcheck-suppress syntaxError
TEST_F(PetAbandonTest, PacketReadParsesPetGuid)
{
    ObjectGuid expected = HunterPet->GetGUID();
    WorldPacket raw(CMSG_PET_ABANDON, 8);
    raw << expected;

    WorldPackets::Pet::PetAbandon packet(std::move(raw));
    packet.Read();

    EXPECT_EQ(packet.PetGUID, expected);
    EXPECT_EQ(packet.GetRawPacket()->rpos(), packet.GetRawPacket()->size());
}

// cppcheck-suppress syntaxError
TEST_F(PetAbandonTest, NonOwnerWithoutPetStableIsIgnored)
{
    ASSERT_EQ(OtherNoStable->GetPetStable(), nullptr);

    SendAbandon(OtherNoStable, HunterPet->GetGUID());

    EXPECT_FALSE(HunterPet->m_removed);
    EXPECT_EQ(Owner->GetPetGUID(), HunterPet->GetGUID());
    EXPECT_TRUE(Owner->GetPetStable()->CurrentPet.has_value());
    EXPECT_EQ(HunterPet->GetPower(POWER_HAPPINESS), TestHunterPet::InitialHappiness);
    EXPECT_TRUE(PetSpellsCapture::Sent.empty());
}

// cppcheck-suppress syntaxError
TEST_F(PetAbandonTest, NonOwnerWithPetStableIsIgnored)
{
    ASSERT_NE(OtherWithStable->GetPetStable(), nullptr);

    SendAbandon(OtherWithStable, HunterPet->GetGUID());

    EXPECT_FALSE(HunterPet->m_removed);
    EXPECT_EQ(Owner->GetPetGUID(), HunterPet->GetGUID());
    EXPECT_TRUE(Owner->GetPetStable()->CurrentPet.has_value());
    EXPECT_EQ(HunterPet->GetPower(POWER_HAPPINESS), TestHunterPet::InitialHappiness);
    EXPECT_TRUE(PetSpellsCapture::Sent.empty());
}

// cppcheck-suppress syntaxError
TEST_F(PetAbandonTest, OwnerAbandonsOwnHunterPet)
{
    SendAbandon(Owner, HunterPet->GetGUID());

    EXPECT_TRUE(HunterPet->m_removed);
    EXPECT_TRUE(Owner->GetPetGUID().IsEmpty());
    EXPECT_FALSE(Owner->GetPetStable()->CurrentPet.has_value());
    EXPECT_EQ(HunterPet->GetPower(POWER_HAPPINESS), TestHunterPet::InitialHappiness - 50000);
    ASSERT_FALSE(PetSpellsCapture::Sent.empty());
    for (CapturedPetSpells const& captured : PetSpellsCapture::Sent)
    {
        EXPECT_EQ(captured.Session, Owner->GetSession());

        WorldPacket response(captured.Packet);
        EXPECT_EQ(response.size(), 8u);

        uint64 clearedGuid = 1;
        response >> clearedGuid;
        EXPECT_EQ(clearedGuid, 0u);
    }
}

// Without the pet the bar still shows the charmed unit, an empty bar would take away its spells
// cppcheck-suppress syntaxError
TEST_F(PetAbandonTest, RemovedPetDoesNotClearTheBarOfACharmedUnit)
{
    TestCreature* charm = CreateTestCreature(43, 43, TEST_FACTION_HOSTILE_TO_MONSTERS);
    Owner->SetCharm(charm, true);
    PetSpellsCapture::Sent.clear();

    SendAbandon(Owner, HunterPet->GetGUID());

    EXPECT_TRUE(HunterPet->m_removed);
    EXPECT_EQ(Owner->GetCharmGUID(), charm->GetGUID());
    EXPECT_TRUE(PetSpellsCapture::Sent.empty());

    Owner->SetCharm(charm, false);
}

// cppcheck-suppress syntaxError
TEST_F(PetAbandonTest, RenameWithAWrongDeclinedFormChangesNothing)
{
    HunterPet->SetName("Волк");
    HunterPet->SetByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_RENAMED);

    WorldPacket packet(CMSG_PET_RENAME, 64);
    packet << HunterPet->GetGUID() << "Арта" << uint8(1);
    packet << "Арты" << "Арте" << "Кот" << "Артой" << "Арте";
    Owner->GetSession()->HandlePetRename(packet);

    EXPECT_EQ(HunterPet->GetName(), "Волк");
    EXPECT_TRUE(HunterPet->HasByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_RENAMED));
    EXPECT_FALSE(Owner->GetPetStable()->CurrentPet->WasRenamed);
}

// cppcheck-suppress syntaxError
TEST_F(PetAbandonTest, RenameChangesTheDeclinedFormsRightAway)
{
    // The rename queues its statements
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DECLINED_NAMES_USED)).WillByDefault(testing::Return(true));
    HunterPet->SetByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_RENAMED);

    WorldPacket packet(CMSG_PET_RENAME, 64);
    packet << HunterPet->GetGUID() << "Арта" << uint8(1);
    packet << "Арты" << "Арте" << "Арту" << "Артой" << "Арте";
    Owner->GetSession()->HandlePetRename(packet);

    EXPECT_EQ(HunterPet->GetName(), "Арта");
    DeclinedName const* names = HunterPet->GetDeclinedNames();
    ASSERT_NE(names, nullptr);
    EXPECT_EQ(names->name[0], "Арты");
    EXPECT_EQ(names->name[4], "Арте");

    while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
        delete operation;
}

// cppcheck-suppress syntaxError
TEST_F(PetAbandonTest, RenameWithoutDeclinedFormsClearsOldForms)
{
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DECLINED_NAMES_USED)).WillByDefault(testing::Return(true));
    HunterPet->SetByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_RENAMED);

    WorldPacket firstRename(CMSG_PET_RENAME, 64);
    firstRename << HunterPet->GetGUID() << "Арта" << uint8(1);
    firstRename << "Арты" << "Арте" << "Арту" << "Артой" << "Арте";
    Owner->GetSession()->HandlePetRename(firstRename);
    ASSERT_NE(HunterPet->GetDeclinedNames(), nullptr);

    while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
        delete operation;

    HunterPet->SetByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_RENAMED);

    WorldPacket secondRename(CMSG_PET_RENAME, 64);
    secondRename << HunterPet->GetGUID() << "Волк" << uint8(0);
    Owner->GetSession()->HandlePetRename(secondRename);

    EXPECT_EQ(HunterPet->GetName(), "Волк");
    EXPECT_EQ(HunterPet->GetDeclinedNames(), nullptr);

    std::vector<uint32> statements = PopQueuedPreparedStatementIndices();
    EXPECT_TRUE(HasQueuedPreparedStatement(statements, CHAR_DEL_CHAR_PET_DECLINEDNAME));
}

// cppcheck-suppress syntaxError
TEST_F(PetAbandonTest, RenameWithDeclinedNamesDisabledDeletesOldFormsWithoutInserting)
{
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_DECLINED_NAMES_USED)).WillByDefault(testing::Return(false));

    DeclinedName oldForms = {{ "Волка", "Волку", "Волка", "Волком", "Волке" }};
    HunterPet->SetDeclinedNames(&oldForms);
    HunterPet->SetByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_RENAMED);

    WorldPacket packet(CMSG_PET_RENAME, 64);
    packet << HunterPet->GetGUID() << "Арта" << uint8(1);
    packet << "Арты" << "Арте" << "Арту" << "Артой" << "Арте";
    Owner->GetSession()->HandlePetRename(packet);

    EXPECT_EQ(HunterPet->GetName(), "Арта");
    EXPECT_EQ(HunterPet->GetDeclinedNames(), nullptr);

    std::vector<uint32> statements = PopQueuedPreparedStatementIndices();
    EXPECT_TRUE(HasQueuedPreparedStatement(statements, CHAR_DEL_CHAR_PET_DECLINEDNAME));
    EXPECT_FALSE(HasQueuedPreparedStatement(statements, CHAR_ADD_CHAR_PET_DECLINEDNAME));
}
