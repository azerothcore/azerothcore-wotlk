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
#include "Group.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <ostream>
#include <string>
#include <vector>

/*
 * SMSG_PARTYKILLLOG: uint64 killer, uint64 victim. The client shows it as "<killer> has slain <victim>!" and raises
 * the PARTY_KILL combat log event, so the first guid must be the player with the killing blow, not the one who tapped.
 */

namespace
{
constexpr uint32 VICTIM_ENTRY = 90701;
constexpr uint32 GUARD_ENTRY = 90702;

struct KillMessage
{
    ObjectGuid Receiver;
    ObjectGuid Killer;
    ObjectGuid Victim;

    bool operator==(KillMessage const& other) const
    {
        return Receiver == other.Receiver && Killer == other.Killer && Victim == other.Victim;
    }

    friend void PrintTo(KillMessage const& message, std::ostream* os)
    {
        *os << "to " << message.Receiver.ToString() << ": " << message.Killer.ToString() << " has slain "
            << message.Victim.ToString();
    }
};

class PartyKillLogCapture : public ServerScript
{
public:
    PartyKillLogCapture() : ServerScript("PartyKillLogCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != SMSG_PARTYKILLLOG)
            return;

        KillMessage message;
        message.Receiver = session->GetPlayer()->GetGUID();
        WorldPacket data(packet);
        data >> message.Killer >> message.Victim;
        Sent.push_back(message);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new PartyKillLogCapture();
    }

    inline static PartyKillLogCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<KillMessage> Sent;
};

class TestGroup : public Group
{
public:
    explicit TestGroup(GroupType type)
    {
        m_groupType = type;
        if (isRaidGroup())
            _initRaidSubGroupsCounter();
    }

    ~TestGroup()
    {
        for (Player* player : _linked)
            if (player->GetGroup() == this)
                player->SetGroup(nullptr);
    }

    void Add(Player* player, uint8 subGroup = 0)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = subGroup;
        slot.flags = 0;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
        SubGroupCounterIncrease(subGroup);
        player->SetGroup(this, subGroup);
        _linked.push_back(player);
    }

private:
    std::vector<Player*> _linked;
};

class PartyKillLogTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        PartyKillLogCapture::EnsureRegistered();
        PartyKillLogCapture::Sent.clear();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        Tapper = CreateNamedPlayer(90701, "Tapper");
        Killer = CreateNamedPlayer(90702, "Killer");
        Victim = CreateUnit(90711, VICTIM_ENTRY);
        Victim->AddUnitMovementFlag(MOVEMENTFLAG_ROOT); // the corpse stays put: no floor height lookup without map data

        PartyKillLogCapture::Capturing = true;
    }

    void TearDown() override
    {
        PartyKillLogCapture::Capturing = false;

        for (TestCreature* creature : _units)
        {
            creature->CleanupCombatState();
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }

        for (TestPlayer* player : _players)
        {
            player->GetCombatManager().EndAllCombat();
            ObjectAccessor::RemoveObject<Player>(player);
        }

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateNamedPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetPhaseMask(1, false);
        player->SetLevel(80);
        player->SetMaxHealth(1000);
        player->SetHealth(1000);
        ObjectAccessor::AddObject<Player>(player);
        _players.push_back(player);
        return player;
    }

    TestCreature* CreateUnit(ObjectGuid::LowType guidLow, uint32 entry)
    {
        TestCreature* creature = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_ALL);
        creature->SetMaxHealth(1000);
        creature->SetHealth(1000);
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        _units.push_back(creature);
        return creature;
    }

    // Victim, tapped by Tapper and hurt enough by players to give loot, dies to `killer`
    std::vector<KillMessage> TapAndKill(Unit* killer)
    {
        Victim->SetLootRecipient(Tapper);
        Victim->LowerPlayerDamageReq(Victim->GetMaxHealth());
        Unit::Kill(killer, Victim);
        return PartyKillLogCapture::Sent;
    }

    TestPlayer* Tapper = nullptr;
    TestPlayer* Killer = nullptr;
    TestCreature* Victim = nullptr;

private:
    std::vector<TestPlayer*> _players;
    std::vector<TestCreature*> _units;
};
}

// cppcheck-suppress syntaxError
TEST_F(PartyKillLogTest, NamesTheKillingBlowNotTheTapper)
{
    TestGroup party(GROUPTYPE_NORMAL);
    party.Add(Tapper);
    party.Add(Killer);

    EXPECT_THAT(TapAndKill(Killer), UnorderedElementsAre(
        KillMessage{ Tapper->GetGUID(), Killer->GetGUID(), Victim->GetGUID() },
        KillMessage{ Killer->GetGUID(), Killer->GetGUID(), Victim->GetGUID() }));
}

// Only the raid subgroup of the killer gets the message
TEST_F(PartyKillLogTest, GoesToTheSubgroupOfTheKiller)
{
    TestPlayer* sameSubgroup = CreateNamedPlayer(90703, "Same");
    TestGroup raid(GROUPTYPE_RAID);
    raid.Add(Tapper, 0);
    raid.Add(Killer, 1);
    raid.Add(sameSubgroup, 1);

    EXPECT_THAT(TapAndKill(Killer), UnorderedElementsAre(
        KillMessage{ Killer->GetGUID(), Killer->GetGUID(), Victim->GetGUID() },
        KillMessage{ sameSubgroup->GetGUID(), Killer->GetGUID(), Victim->GetGUID() }));
}

// The tapper still gets the loot, but did not slay the creature
TEST_F(PartyKillLogTest, NotSentWhenACreatureLandsTheKillingBlow)
{
    TestCreature* guard = CreateUnit(90712, GUARD_ENTRY);

    EXPECT_THAT(TapAndKill(guard), IsEmpty());
}

TEST_F(PartyKillLogTest, NotSentWhenAPlayerOutsideTheGroupLandsTheKillingBlow)
{
    TestGroup party(GROUPTYPE_NORMAL);
    party.Add(Tapper);

    EXPECT_THAT(TapAndKill(Killer), IsEmpty());
}
