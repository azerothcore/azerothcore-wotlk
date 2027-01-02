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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "CharmInfo.h"
#include "Common.h"
#include "CreatureData.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Pet.h"
#include "PetDefines.h"
#include "Player.h"
#include "ScriptDefines/PetScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestCreature.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <vector>

/*
 * Pet names (SMSG_PET_NAME_QUERY_RESPONSE)
 *
 * The client keeps pet names by pet number. The unit frame asks by the pet number field, the combat log by the number
 * inside the pet's GUID, so a pet must carry the same number in both.
 */

namespace
{
constexpr ObjectGuid::LowType OWNER_GUID_LOW = 908300;
constexpr ObjectGuid::LowType TAMED_PET_GUID_LOW = 908301;
constexpr uint32 TAMED_PET_NUMBER = 908302;
constexpr ObjectGuid::LowType DEMON_GUID_LOW = 908303;
constexpr uint32 DEMON_ENTRY = 908304;
constexpr uint32 DEMON_PET_NUMBER = 908305;

class PetNameCapture : public ServerScript
{
public:
    PetNameCapture() : ServerScript("PetNameQueryCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Session && session == Session && packet.GetOpcode() == SMSG_PET_NAME_QUERY_RESPONSE)
            Sent.push_back(packet);
    }

    static void Start(WorldSession const* session)
    {
        if (!Instance)
            Instance = new PetNameCapture();

        Sent.clear();
        Session = session;
    }

    inline static PetNameCapture* Instance = nullptr;
    inline static WorldSession const* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

class TamedPet : public Pet
{
public:
    explicit TamedPet(Player* owner) : Pet(owner, HUNTER_PET) { }

    void ForceInitValues(CreatureTemplate const* tmpl)
    {
        Object::_Create(TAMED_PET_GUID_LOW, TAMED_PET_NUMBER, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
    }
};

// Stands in for the creature_template_locale row of the demon
class LocalizedDemon : public TestCreature
{
public:
    std::string const& GetNameForLocaleIdx(LocaleConstant localeIdx) const override
    {
        return localeIdx == LOCALE_deDE ? GermanName : GetName();
    }

    inline static std::string const GermanName = "Leerwandler";
};

class PetNameQueryTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ScriptRegistry<PetScript>::InitEnabledHooksIfNeeded(PETHOOK_END);

        Owner = CreateTestPlayer(OWNER_GUID_LOW, "PetOwner");
        Owner->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);

        PetNameCapture::Start(Owner->GetSession());
    }

    void TearDown() override
    {
        PetNameCapture::Start(nullptr);
        delete _tamedPet;
        _petTemplate.reset();

        if (_demon)
        {
            GetTestMap()->GetObjectsStore().Remove<Creature>(_demon->GetGUID());
            delete _demon;
        }

        IntegrationTestFixture::TearDown();
    }

    TamedPet* CreateTamedPet()
    {
        _petTemplate = std::make_unique<CreatureTemplate>();
        _tamedPet = new TamedPet(Owner);
        _tamedPet->ForceInitValues(_petTemplate.get());
        _tamedPet->SetMap(GetTestMap());
        return _tamedPet;
    }

    // A demon that a warlock enslaved: a creature under control, with a pet number but no Pet
    LocalizedDemon* SpawnControlledDemon()
    {
        _demon = new LocalizedDemon();
        _demon->ForceInitValues(DEMON_GUID_LOW, DEMON_ENTRY);
        _demon->SetTestMap(GetTestMap());
        _demon->SetName("Voidwalker");
        _demon->SetCharmerGUID(Owner->GetGUID());
        _demon->InitCharmInfo();
        _demon->GetCharmInfo()->SetPetNumber(DEMON_PET_NUMBER, true);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_demon->GetGUID(), _demon);
        return _demon;
    }

    TestPlayer* Owner = nullptr;

private:
    std::unique_ptr<CreatureTemplate> _petTemplate;
    TamedPet* _tamedPet = nullptr;
    LocalizedDemon* _demon = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(PetNameQueryTest, TamedPetUsesTheNumberOfItsGuid)
{
    TamedPet* pet = CreateTamedPet();

    ASSERT_TRUE(Owner->InitTamedPet(pet, 80, 0));

    uint32 const guidNumber = pet->GetGUID().GetEntry();
    EXPECT_EQ(pet->GetUInt32Value(UNIT_FIELD_PETNUMBER), guidNumber);
    EXPECT_EQ(pet->GetCharmInfo()->GetPetNumber(), guidNumber);
    ASSERT_TRUE(Owner->GetPetStable()->CurrentPet.has_value());
    EXPECT_EQ(Owner->GetPetStable()->CurrentPet->PetNumber, guidNumber);
}

// The client shows the creature query name until the pet number is set, then the name of this answer
// cppcheck-suppress syntaxError
TEST_F(PetNameQueryTest, ControlledCreatureNameIsInThePlayersLanguage)
{
    LocalizedDemon* demon = SpawnControlledDemon();
    Owner->GetSession()->SetSessionDbLocaleIndex(LOCALE_deDE);

    WorldPacket query(CMSG_PET_NAME_QUERY, 4 + 8);
    query << uint32(DEMON_PET_NUMBER);
    query << demon->GetGUID();
    Owner->GetSession()->HandlePetNameQuery(query);

    ASSERT_EQ(PetNameCapture::Sent.size(), 1u);
    WorldPacket response(PetNameCapture::Sent[0]);
    uint32 petNumber = 0;
    std::string name;
    response >> petNumber >> name;
    EXPECT_EQ(petNumber, DEMON_PET_NUMBER);
    EXPECT_EQ(name, LocalizedDemon::GermanName);
}
