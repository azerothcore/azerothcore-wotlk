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

// Game headers before IntegrationTestFixture.h: its `using namespace testing` clashes with Field/Optional
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "UpdateFields.h"
#include "Util.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <vector>

namespace
{
constexpr uint32 MAGE_BUFF = 99601;
constexpr uint32 SHAMAN_BUFF = 99602;
constexpr uint32 FIREBALL_FAMILY_FLAG = 0x1;

// Values of the spell modifier messages sent to one session
class SpellModValueCapture : public ServerScript
{
public:
    SpellModValueCapture() : ServerScript("SpellModifierClassTestCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == SMSG_SET_PCT_SPELL_MODIFIER)
            Values.push_back(packet.read<int32>(2));
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new SpellModValueCapture();

        Session = session;
        Values.clear();
    }

    inline static SpellModValueCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<int32> Values;
};

class SpellModifierClassTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        auto* mageEntry = new ChrClassesEntry{};
        mageEntry->ClassID = CLASS_MAGE;
        mageEntry->spellfamily = SPELLFAMILY_MAGE;
        sChrClassesStore.SetEntry(CLASS_MAGE, mageEntry); // the store deletes it

        SetBuff(MAGE_BUFF, SPELLFAMILY_MAGE);
        SetBuff(SHAMAN_BUFF, SPELLFAMILY_SHAMAN);

        _mage = CreateTestPlayer();
        _mage->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);
        SpellModValueCapture::Start(_mage->GetSession());
    }

    void TearDown() override
    {
        SpellModValueCapture::Start(nullptr);
        for (SpellModifier* mod : _mods)
            _mage->AddSpellMod(mod, false);

        sSpellMgr->SetSpellInfoForTest(MAGE_BUFF, nullptr);
        sSpellMgr->SetSpellInfoForTest(SHAMAN_BUFF, nullptr);
        sChrClassesStore.SetEntry(CLASS_MAGE, nullptr);
        IntegrationTestFixture::TearDown();
    }

    void AddCastTimeMod(uint32 spellId, int32 value)
    {
        auto* mod = new SpellModifier();
        mod->op = SPELLMOD_CASTING_TIME;
        mod->type = SPELLMOD_PCT;
        mod->value = value;
        mod->mask = flag96(FIREBALL_FAMILY_FLAG);
        mod->spellId = spellId;
        _mods.push_back(mod);
        _mage->AddSpellMod(mod, true);
    }

private:
    static void SetBuff(uint32 spellId, uint32 familyName)
    {
        sSpellMgr->SetSpellInfoForTest(spellId,
            SpellInfoBuilder().WithId(spellId).WithSpellFamilyName(familyName).Build());
    }

    TestPlayer* _mage = nullptr;
    std::vector<SpellModifier*> _mods;
};
}

// A mage steals Maelstrom Weapon, whose family flags are also those of Fireball
TEST_F(SpellModifierClassTest, ModifierOfAnotherClassIsNotSent)
{
    AddCastTimeMod(SHAMAN_BUFF, -20);
    EXPECT_TRUE(SpellModValueCapture::Values.empty());
}

TEST_F(SpellModifierClassTest, OwnModifierIsSentWithoutTheOneOfAnotherClass)
{
    AddCastTimeMod(SHAMAN_BUFF, -20);
    SpellModValueCapture::Values.clear();

    AddCastTimeMod(MAGE_BUFF, -10);
    ASSERT_EQ(SpellModValueCapture::Values.size(), 1u);
    EXPECT_EQ(SpellModValueCapture::Values[0], -10);
}
