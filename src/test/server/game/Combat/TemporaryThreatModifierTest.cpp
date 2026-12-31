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

#include "IntegrationTestFixture.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "ThreatManager.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
// Spells with SPELL_AURA_MOD_TOTAL_THREAT
constexpr uint32 SPELL_FADE = 586;
constexpr uint32 SPELL_SONIC_BLAST = 29300;
constexpr uint32 SPELL_SHADOWMELD = 58984;

constexpr int32 FADE_THREAT = -90000000;
constexpr int32 SONIC_BLAST_THREAT = -1000;

// Keeps the threat lists the creature sends to the clients around it
class ThreatListCaptureCreature : public TestCreature
{
public:
    using TestCreature::SendMessageToSet;

    void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override
    {
        if (data->GetOpcode() == SMSG_THREAT_UPDATE || data->GetOpcode() == SMSG_HIGHEST_THREAT_UPDATE)
            _sent.push_back(*data);
    }

    void ClearSent() { _sent.clear(); }

    // the victim's value in the last list sent, -1 when no list was sent or the victim isn't in it
    int64 LastSentThreat(ObjectGuid const& victim) const
    {
        if (_sent.empty())
            return -1;

        WorldPacket packet(_sent.back());
        ObjectGuid guid;
        packet >> guid.ReadAsPacked();
        if (packet.GetOpcode() == SMSG_HIGHEST_THREAT_UPDATE)
            packet >> guid.ReadAsPacked();

        uint32 count = 0;
        packet >> count;
        for (uint32 i = 0; i < count; ++i)
        {
            uint32 threat = 0;
            packet >> guid.ReadAsPacked() >> threat;
            if (guid == victim)
                return threat;
        }
        return -1;
    }

private:
    mutable std::vector<WorldPacket> _sent;
};

std::unique_ptr<SpellInfo> BuildTotalThreatInfo(uint32 spellId, int32 amount)
{
    // Permanent aura, removed by the tests themselves
    static SpellDurationEntry permanentDuration = { };
    permanentDuration.Duration[0] = -1;
    permanentDuration.Duration[1] = -1;
    permanentDuration.Duration[2] = -1;

    std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
        .WithId(spellId)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_TOTAL_THREAT)
        .WithEffectBasePoints(0, amount)
        .BuildUnique();
    info->DurationEntry = &permanentDuration;
    return info;
}

class TemporaryThreatModifierTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Priest = CreateTestPlayer(1, "Priest");
        Tank = CreateTestPlayer(2, "Tank");
        for (TestPlayer* player : { Priest, Tank })
        {
            player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
            player->SetLevel(80);
            player->SetMaxHealth(10000);
            player->SetHealth(10000);
        }
    }

    void TearDown() override
    {
        Priest->RemoveAllAuras();
        Priest->CombatStop();
        Tank->CombatStop();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Priest = nullptr;
    TestPlayer* Tank = nullptr;
};
} // namespace

TEST_F(TemporaryThreatModifierTest, FadeAndItsEndAreSentToTheClients)
{
    std::unique_ptr<SpellInfo> fade = BuildTotalThreatInfo(SPELL_FADE, FADE_THREAT);
    ThreatListCaptureCreature mob;
    mob.SetupForCombatTest(GetTestMap(), 100, 12345);
    mob.SetFaction(TEST_FACTION_HOSTILE_TO_ALL);

    ThreatManager& mgr = mob.TestGetThreatMgr();
    mgr.AddThreat(Tank, 1000.0f);
    mgr.AddThreat(Priest, 300.0f);
    mgr.Update(ThreatManager::THREAT_UPDATE_INTERVAL);
    ASSERT_EQ(mob.LastSentThreat(Priest->GetGUID()), 30000);

    mob.ClearSent();
    ASSERT_NE(Priest->AddAura(fade.get(), 0x1, Priest), nullptr);
    mgr.Update(ThreatManager::THREAT_UPDATE_INTERVAL);
    EXPECT_EQ(mob.LastSentThreat(Priest->GetGUID()), 0);

    mob.ClearSent();
    Priest->RemoveAurasDueToSpell(SPELL_FADE);
    mgr.Update(ThreatManager::THREAT_UPDATE_INTERVAL);
    EXPECT_EQ(mob.LastSentThreat(Priest->GetGUID()), 30000);

    mob.CleanupCombatState();
}

TEST_F(TemporaryThreatModifierTest, SonicBlastLowersTheThreatOfItsTarget)
{
    std::unique_ptr<SpellInfo> sonicBlast = BuildTotalThreatInfo(SPELL_SONIC_BLAST, SONIC_BLAST_THREAT);
    TestCreature* bat = CreateTestCreature(100, 16174, TEST_FACTION_HOSTILE_TO_ALL);

    ThreatManager& mgr = bat->TestGetThreatMgr();
    mgr.AddThreat(Tank, 5000.0f);
    ASSERT_FLOAT_EQ(mgr.GetThreat(Tank), 5000.0f);

    ASSERT_NE(bat->AddAura(sonicBlast.get(), 0x1, Tank), nullptr);
    EXPECT_FLOAT_EQ(mgr.GetThreat(Tank), 4000.0f);

    Tank->RemoveAurasDueToSpell(SPELL_SONIC_BLAST);
    EXPECT_FLOAT_EQ(mgr.GetThreat(Tank), 5000.0f);

    bat->CleanupCombatState();
}

// Two such auras, a mob engaged while both are up, then one ends: the modifier rises for the mobs from before and drops
// for the new one. Several GUIDs, because they decide which mob is updated first.
TEST_F(TemporaryThreatModifierTest, NewMobKeepsItsThreatOrderWhenOneOfTwoAurasEnds)
{
    std::unique_ptr<SpellInfo> fade = BuildTotalThreatInfo(SPELL_FADE, FADE_THREAT);
    std::unique_ptr<SpellInfo> shadowmeld = BuildTotalThreatInfo(SPELL_SHADOWMELD, FADE_THREAT);

    for (uint32 offset = 2; offset < 32; ++offset)
    {
        uint32 const guid = 100 * offset;
        TestCreature* firstMob = CreateTestCreature(guid, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        TestCreature* secondMob = CreateTestCreature(guid + 1, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        firstMob->TestGetThreatMgr().AddThreat(Priest, 1000.0f);
        secondMob->TestGetThreatMgr().AddThreat(Priest, 1000.0f);
        ASSERT_NE(Priest->AddAura(fade.get(), 0x1, Priest), nullptr);
        ASSERT_NE(Priest->AddAura(shadowmeld.get(), 0x1, Priest), nullptr);

        TestCreature* newMob = CreateTestCreature(guid + offset, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        ThreatManager& mgr = newMob->TestGetThreatMgr();
        mgr.AddThreat(Priest, 1000.0f);
        mgr.AddThreat(Tank, 500.0f);

        Priest->RemoveAurasDueToSpell(SPELL_SHADOWMELD);
        EXPECT_FLOAT_EQ(mgr.GetThreat(Priest), 0.0f);
        mgr.UpdateVictimForTesting();
        EXPECT_EQ(mgr.GetCurrentVictim(), Tank) << "new mob " << offset << " GUIDs after the first";

        Priest->RemoveAurasDueToSpell(SPELL_FADE);
        for (TestCreature* mob : { firstMob, secondMob, newMob })
            mob->CleanupCombatState();
    }
}
