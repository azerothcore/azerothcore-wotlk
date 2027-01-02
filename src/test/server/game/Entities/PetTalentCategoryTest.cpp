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
#include "CharmInfo.h"
#include "CreatureData.h"
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "ObjectMgr.h"
#include "Pet.h"
#include "SharedDefines.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "TestPlayer.h"
#include "IntegrationTestFixture.h"
#include <cstdlib>
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 TEST_WOLF_ENTRY = 99701;
    constexpr uint32 TEST_WASP_ENTRY = 99702;

    constexpr uint32 TALENT_TAB_FEROCITY = 410;
    constexpr uint32 TALENT_COBRA_REFLEXES = 2107;
    constexpr uint32 TALENT_FEROCITY_DASH = 2109;
    constexpr uint32 TALENT_FEROCITY_DIVE = 2203;

    class TestTalentPet : public Pet
    {
    public:
        TestTalentPet(Player* owner, PetType type) : Pet(owner, type) { }

        void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
        void AddToWorld() override { Object::AddToWorld(); }
        void RemoveFromWorld() override { Object::RemoveFromWorld(); }
        void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

        void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
        {
            Object::_Create(guidLow, 0, HighGuid::Pet);
            m_objectType |= TYPEMASK_UNIT;
            m_objectTypeId = TYPEID_UNIT;
            m_creatureInfo = tmpl;
            SetLevel(80);
            SetMaxHealth(1000);
            SetHealth(1000);
            GetCharmInfo()->SetPetNumber(guidLow, false);
        }
    };

    // Needs CreatureFamily.dbc, TalentTab.dbc and Talent.dbc from client data (AC_DATA_DIR, set in CI).
    class PetTalentCategoryTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            char const* dataDir = std::getenv("AC_DATA_DIR");
            if (!dataDir)
                GTEST_SKIP() << "AC_DATA_DIR is not set";

            std::string const dbcDir = std::string(dataDir) + "/dbc/";
            if (!_families.Load((dbcDir + "CreatureFamily.dbc").c_str())
                || !_talentTabs.Load((dbcDir + "TalentTab.dbc").c_str())
                || !_talents.Load((dbcDir + "Talent.dbc").c_str()))
                GTEST_SKIP() << "no client DBC data in " << dbcDir;

            for (uint32 id : { uint32(CREATURE_FAMILY_WOLF), uint32(CREATURE_FAMILY_WASP) })
            {
                sCreatureFamilyStore.SetEntry(id, new CreatureFamilyEntry(*_families.AssertEntry(id)));
                _familyIds.push_back(id);
            }

            sTalentTabStore.SetEntry(TALENT_TAB_FEROCITY,
                new TalentTabEntry(*_talentTabs.AssertEntry(TALENT_TAB_FEROCITY)));
            _talentTabIds.push_back(TALENT_TAB_FEROCITY);

            for (uint32 id : { TALENT_COBRA_REFLEXES, TALENT_FEROCITY_DASH, TALENT_FEROCITY_DIVE })
            {
                TalentEntry const* entry = _talents.AssertEntry(id);
                sTalentStore.SetEntry(id, new TalentEntry(*entry));
                _talentIds.push_back(id);

                uint32 const spellId = entry->RankID[0];
                sSpellMgr->SetSpellInfoForTest(spellId, SpellInfoBuilder().WithId(spellId).Build());
                _spellIds.push_back(spellId);
            }

            Hunter = CreateTestPlayer(9751, "PetTalentHunter");
            Hunter->SetLevel(80);

            AddTemplate(TEST_WOLF_ENTRY, CREATURE_FAMILY_WOLF);
            AddTemplate(TEST_WASP_ENTRY, CREATURE_FAMILY_WASP);
        }

        void TearDown() override
        {
            DetachPet();

            for (uint32 entry : _templateEntries)
                sObjectMgr->RemoveCreatureTemplateForTest(entry);

            _templateEntries.clear();

            for (uint32 spellId : _spellIds)
                sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

            _spellIds.clear();

            IntegrationTestFixture::TearDown();

            for (uint32 id : _talentIds)
                sTalentStore.SetEntry(id, nullptr);

            _talentIds.clear();

            for (uint32 id : _talentTabIds)
                sTalentTabStore.SetEntry(id, nullptr);

            _talentTabIds.clear();

            for (uint32 id : _familyIds)
                sCreatureFamilyStore.SetEntry(id, nullptr);

            _familyIds.clear();
        }

        TestTalentPet* AttachPet(ObjectGuid::LowType guidLow, uint32 templateEntry)
        {
            DetachPet();

            _pet = new TestTalentPet(Hunter, HUNTER_PET);
            _pet->ForceInitValues(guidLow, sObjectMgr->GetCreatureTemplate(templateEntry));
            _pet->SetMap(GetTestMap());
            GetTestMap()->GetObjectsStore().Insert<Creature>(_pet->GetGUID(), _pet);
            _pet->AddToWorld();
            Hunter->SetMinion(_pet, true);
            _pet->SetFreeTalentPoints(5);
            return _pet;
        }

        TestPlayer* Hunter = nullptr;

    private:
        void AddTemplate(uint32 entry, uint32 family)
        {
            CreatureTemplate tmpl{};
            tmpl.Entry = entry;
            tmpl.type = CREATURE_TYPE_BEAST;
            tmpl.family = family;
            sObjectMgr->AddCreatureTemplateForTest(tmpl);
            _templateEntries.push_back(entry);
        }

        void DetachPet()
        {
            if (!_pet)
                return;

            if (Hunter && Hunter->GetPetGUID() == _pet->GetGUID())
                Hunter->SetMinion(_pet, false);

            GetTestMap()->GetObjectsStore().Remove<Creature>(_pet->GetGUID());
            if (_pet->IsInWorld())
                _pet->RemoveFromWorld();

            delete _pet;
            _pet = nullptr;
        }

        DBCStorage<CreatureFamilyEntry> _families{ CreatureFamilyfmt };
        DBCStorage<TalentTabEntry> _talentTabs{ TalentTabEntryfmt };
        DBCStorage<TalentEntry> _talents{ TalentEntryfmt };
        std::vector<uint32> _familyIds;
        std::vector<uint32> _talentTabIds;
        std::vector<uint32> _talentIds;
        std::vector<uint32> _spellIds;
        std::vector<uint32> _templateEntries;
        TestTalentPet* _pet = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(PetTalentCategoryTest, WolfLearnsDashAndUnmaskedButNotDive)
{
    TestTalentPet* wolf = AttachPet(97510, TEST_WOLF_ENTRY);
    uint32 const dashSpell = sTalentStore.AssertEntry(TALENT_FEROCITY_DASH)->RankID[0];
    uint32 const diveSpell = sTalentStore.AssertEntry(TALENT_FEROCITY_DIVE)->RankID[0];
    uint32 const cobraSpell = sTalentStore.AssertEntry(TALENT_COBRA_REFLEXES)->RankID[0];

    Hunter->LearnPetTalent(wolf->GetGUID(), TALENT_FEROCITY_DIVE, 0);
    EXPECT_FALSE(wolf->HasSpell(diveSpell));
    EXPECT_EQ(wolf->GetFreeTalentPoints(), 5u);

    Hunter->LearnPetTalent(wolf->GetGUID(), TALENT_FEROCITY_DASH, 0);
    EXPECT_TRUE(wolf->HasSpell(dashSpell));
    EXPECT_EQ(wolf->GetFreeTalentPoints(), 4u);

    Hunter->LearnPetTalent(wolf->GetGUID(), TALENT_COBRA_REFLEXES, 0);
    EXPECT_TRUE(wolf->HasSpell(cobraSpell));
    EXPECT_EQ(wolf->GetFreeTalentPoints(), 3u);
}

// cppcheck-suppress syntaxError
TEST_F(PetTalentCategoryTest, WaspLearnsDiveNotDash)
{
    TestTalentPet* wasp = AttachPet(97511, TEST_WASP_ENTRY);
    uint32 const dashSpell = sTalentStore.AssertEntry(TALENT_FEROCITY_DASH)->RankID[0];
    uint32 const diveSpell = sTalentStore.AssertEntry(TALENT_FEROCITY_DIVE)->RankID[0];

    Hunter->LearnPetTalent(wasp->GetGUID(), TALENT_FEROCITY_DASH, 0);
    EXPECT_FALSE(wasp->HasSpell(dashSpell));
    EXPECT_EQ(wasp->GetFreeTalentPoints(), 5u);

    Hunter->LearnPetTalent(wasp->GetGUID(), TALENT_FEROCITY_DIVE, 0);
    EXPECT_TRUE(wasp->HasSpell(diveSpell));
    EXPECT_EQ(wasp->GetFreeTalentPoints(), 4u);
}
