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
#include "CharacterCache.h"
#include "Creature.h"
#include "CreatureData.h"
#include "DatabaseEnv.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
    constexpr uint32 GUARDIAN_BUFF_A_ID = 90911;
    constexpr uint32 GUARDIAN_BUFF_B_ID = 90912;
    constexpr uint32 GUARDIAN_ENTRY     = 90920;

    struct CapturedPacket
    {
        WorldSession* Session = nullptr;
        WorldPacket Packet;
    };

    class GroupStatsPacketCapture : public ServerScript
    {
    public:
        GroupStatsPacketCapture() : ServerScript("GroupLeaderAndStatsCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            if (!Active)
                return;

            uint16 const opcode = packet.GetOpcode();
            if (opcode == SMSG_PARTY_MEMBER_STATS_FULL
                || opcode == MSG_RAID_READY_CHECK
                || opcode == MSG_RAID_READY_CHECK_CONFIRM
                || opcode == MSG_RAID_READY_CHECK_FINISHED)
                Packets.push_back({ session, packet });
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new GroupStatsPacketCapture();
        }

        static std::vector<WorldPacket> ForSession(WorldSession const* session, uint16 opcode)
        {
            std::vector<WorldPacket> result;
            for (CapturedPacket const& entry : Packets)
                if (entry.Session == session && entry.Packet.GetOpcode() == opcode)
                    result.push_back(entry.Packet);

            return result;
        }

        inline static GroupStatsPacketCapture* Instance = nullptr;
        inline static bool Active = false;
        inline static std::vector<CapturedPacket> Packets;
    };

    void DrainQueuedCharacterOperations()
    {
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
    }

    struct ParsedPartyStats
    {
        uint32 Mask = 0;
        uint16 Status = 0;
        uint32 MaxHealth = 0;
        ObjectGuid PetGuid;
        std::string PetName;
        uint16 PetModelId = 0;
        uint32 PetHealth = 0;
        uint32 PetMaxHealth = 0;
        uint8 PetPowerType = 0;
        uint16 PetPower = 0;
        uint16 PetMaxPower = 0;
        std::map<uint8, uint32> PetAuras;
    };

    uint64 ReadAuraBlock(WorldPacket& packet, std::map<uint8, uint32>* entries = nullptr)
    {
        uint64 const auraMask = packet.read<uint64>();
        for (uint8 i = 0; i < 64; ++i)
            if (auraMask & (uint64(1) << i))
            {
                uint32 const spellId = packet.read<uint32>();
                packet.read_skip<uint8>();
                if (entries)
                    (*entries)[i] = spellId;
            }

        return auraMask;
    }

    ParsedPartyStats ParsePartyStatsPacket(WorldPacket packet, bool full)
    {
        ParsedPartyStats out;
        if (full)
            packet.read_skip<uint8>();

        ObjectGuid guid;
        packet >> guid.ReadAsPacked();
        out.Mask = packet.read<uint32>();

        if (out.Mask & GROUP_UPDATE_FLAG_STATUS)
            out.Status = packet.read<uint16>();

        if (out.Mask & GROUP_UPDATE_FLAG_CUR_HP)
            packet.read_skip<uint32>();

        if (out.Mask & GROUP_UPDATE_FLAG_MAX_HP)
            out.MaxHealth = packet.read<uint32>();

        if (out.Mask & GROUP_UPDATE_FLAG_POWER_TYPE)
            packet.read_skip<uint8>();

        if (out.Mask & GROUP_UPDATE_FLAG_CUR_POWER)
            packet.read_skip<uint16>();

        if (out.Mask & GROUP_UPDATE_FLAG_MAX_POWER)
            packet.read_skip<uint16>();

        if (out.Mask & GROUP_UPDATE_FLAG_LEVEL)
            packet.read_skip<uint16>();

        if (out.Mask & GROUP_UPDATE_FLAG_ZONE)
            packet.read_skip<uint16>();

        if (out.Mask & GROUP_UPDATE_FLAG_POSITION)
        {
            packet.read_skip<uint16>();
            packet.read_skip<uint16>();
        }

        if (out.Mask & GROUP_UPDATE_FLAG_AURAS)
            ReadAuraBlock(packet);

        if (out.Mask & GROUP_UPDATE_FLAG_PET_GUID)
            packet >> out.PetGuid;

        if (out.Mask & GROUP_UPDATE_FLAG_PET_NAME)
            packet >> out.PetName;

        if (out.Mask & GROUP_UPDATE_FLAG_PET_MODEL_ID)
            out.PetModelId = packet.read<uint16>();

        if (out.Mask & GROUP_UPDATE_FLAG_PET_CUR_HP)
            out.PetHealth = packet.read<uint32>();

        if (out.Mask & GROUP_UPDATE_FLAG_PET_MAX_HP)
            out.PetMaxHealth = packet.read<uint32>();

        if (out.Mask & GROUP_UPDATE_FLAG_PET_POWER_TYPE)
            out.PetPowerType = packet.read<uint8>();

        if (out.Mask & GROUP_UPDATE_FLAG_PET_CUR_POWER)
            out.PetPower = packet.read<uint16>();

        if (out.Mask & GROUP_UPDATE_FLAG_PET_MAX_POWER)
            out.PetMaxPower = packet.read<uint16>();

        if (out.Mask & GROUP_UPDATE_FLAG_PET_AURAS)
            ReadAuraBlock(packet, &out.PetAuras);

        if (out.Mask & GROUP_UPDATE_FLAG_VEHICLE_SEAT)
            packet.read_skip<uint32>();

        EXPECT_EQ(packet.rpos(), packet.size());
        return out;
    }

    class TestPlayerGroupLoader : public Player
    {
    public:
        static void LoadGroup(Player* player)
        {
            void (Player::*loadGroup)() = &TestPlayerGroupLoader::_LoadGroup;
            (player->*loadGroup)();
        }
    };

    class TestControllableGuardian : public Guardian
    {
    public:
        TestControllableGuardian(SummonPropertiesEntry const* properties, ObjectGuid owner)
            : Guardian(properties, owner) { }

        void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
        void AddToWorld() override { Object::AddToWorld(); }
        void RemoveFromWorld() override { Object::RemoveFromWorld(); }
        void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

        void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
        {
            Object::_Create(guidLow, tmpl->Entry, HighGuid::Unit);
            m_objectType |= TYPEMASK_UNIT;
            m_objectTypeId = TYPEID_UNIT;
            m_creatureInfo = tmpl;
            SetUInt32Value(OBJECT_FIELD_TYPE, m_objectType);
            SetUInt32Value(OBJECT_FIELD_ENTRY, tmpl->Entry);
            SetFloatValue(OBJECT_FIELD_SCALE_X, 1.0f);
            SetUInt32Value(UNIT_FIELD_LEVEL, 80);
            SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, tmpl->faction);
            SetUInt32Value(UNIT_FIELD_MAXHEALTH, 9000);
            SetUInt32Value(UNIT_FIELD_HEALTH, 8500);
            SetUInt32Value(static_cast<uint16>(UNIT_FIELD_MAXPOWER1) + POWER_MANA, 6000);
            SetUInt32Value(static_cast<uint16>(UNIT_FIELD_POWER1) + POWER_MANA, 4500);
            SetUInt32Value(UNIT_FIELD_DISPLAYID, 18001);
            SetPhaseMask(1, false);
        }

        void FlushAuras()
        {
            RemoveAllAuras();
            _DeleteRemovedAuras();
        }
    };

    class TestGroup : public Group
    {
    public:
        TestGroup(uint8 groupType, ObjectGuid::LowType groupGuidLow, Player* leader, bool isBattlefield = false)
        {
            m_groupType = GroupType(groupType);
            m_guid = ObjectGuid::Create<HighGuid::Group>(groupGuidLow);
            m_leaderGuid = leader->GetGUID();
            m_leaderName = leader->GetName();
            if (isBattlefield)
                m_bfGroup = reinterpret_cast<Battlefield*>(0x1);

            if (isRaidGroup())
                _initRaidSubGroupsCounter();
        }

        ~TestGroup()
        {
            m_bgGroup = nullptr;
            m_bfGroup = nullptr;

            for (Player* player : _linkedMembers)
            {
                if (player->GetGroup() == this)
                    player->SetGroup(nullptr);

                if (player->GetOriginalGroup() == this)
                    player->SetOriginalGroup(nullptr);
            }

            while (GroupReference* ref = GetFirstMember())
                ref->unlink();
        }

        void AddCurrentMember(Player* player, uint8 flags = 0)
        {
            AddSlot(player->GetGUID(), player->GetName(), flags);
            player->SetGroup(this, 0);
            _linkedMembers.push_back(player);
        }

        void AddBattlegroundMember(Player* player, uint8 flags = 0)
        {
            AddSlot(player->GetGUID(), player->GetName(), flags);
            player->SetBattlegroundOrBattlefieldRaid(this, 0);
            _linkedMembers.push_back(player);
        }

        void AddOfflineMember(ObjectGuid guid, std::string const& name, uint8 flags = 0)
        {
            AddSlot(guid, name, flags);
        }

    private:
        void AddSlot(ObjectGuid guid, std::string const& name, uint8 flags)
        {
            MemberSlot slot;
            slot.guid = guid;
            slot.name = name;
            slot.group = 0;
            slot.flags = flags;
            slot.roles = 0;
            m_memberSlots.push_back(slot);
            SubGroupCounterIncrease(0);
        }

        std::vector<Player*> _linkedMembers;
    };

    class GroupLeaderAndStatsTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            GroupStatsPacketCapture::EnsureRegistered();
            CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
            DrainQueuedCharacterOperations();

            BuffA = SpellInfoBuilder()
                .WithId(GUARDIAN_BUFF_A_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
                .BuildUnique();

            BuffB = SpellInfoBuilder()
                .WithId(GUARDIAN_BUFF_B_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
                .BuildUnique();

            Leader = CreateNamedPlayer(90901, "GrpLeader");
            MemberA = CreateNamedPlayer(90902, "GrpMemberA");
            MemberB = CreateNamedPlayer(90903, "GrpMemberB");
            Outsider = CreateNamedPlayer(90904, "GrpOutsider");
            Solo = CreateNamedPlayer(90905, "GrpSolo");

            GroupStatsPacketCapture::Packets.clear();
            GroupStatsPacketCapture::Active = true;
        }

        void TearDown() override
        {
            GroupStatsPacketCapture::Active = false;
            GroupStatsPacketCapture::Packets.clear();

            for (auto const& [guid, name] : _cachedPlayers)
                sCharacterCache->DeleteCharacterCacheEntry(guid, name);
            _cachedPlayers.clear();

            for (TestPlayer* player : _added)
            {
                player->SetGroup(nullptr);
                player->SetOriginalGroup(nullptr);
                if (HashMapHolder<Player>::Find(player->GetGUID()) == player)
                    ObjectAccessor::RemoveObject<Player>(player);
            }

            _added.clear();
            DrainQueuedCharacterOperations();
            IntegrationTestFixture::TearDown();
        }

        TestPlayer* CreateNamedPlayer(ObjectGuid::LowType guidLow, std::string const& name)
        {
            TestPlayer* player = CreateTestPlayer(guidLow, name);
            player->SetName(name);
            player->SetMaxHealth(15000);
            player->SetHealth(15000);
            player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
            ObjectAccessor::AddObject<Player>(player);
            _added.push_back(player);
            return player;
        }

        void CachePlayer(TestPlayer* player)
        {
            sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), player->GetSession()->GetAccountId(),
                player->GetName(), 0, 1, CLASS_WARRIOR, 80);
            _cachedPlayers.emplace_back(player->GetGUID(), player->GetName());
        }

        ParsedPartyStats RequestFullStats(Player* requester, Player* target)
        {
            GroupStatsPacketCapture::Packets.clear();
            WorldPacket request(CMSG_REQUEST_PARTY_MEMBER_STATS, 8);
            request << target->GetGUID();
            requester->GetSession()->HandleRequestPartyMemberStatsOpcode(request);

            auto const sent = GroupStatsPacketCapture::ForSession(requester->GetSession(),
                SMSG_PARTY_MEMBER_STATS_FULL);
            EXPECT_EQ(sent.size(), 1u);
            return sent.empty() ? ParsedPartyStats() : ParsePartyStatsPacket(sent.front(), true);
        }

        ParsedPartyStats BuildChangedStats(Player* player)
        {
            WorldPacket data;
            player->GetSession()->BuildPartyMemberStatsChangedPacket(player, &data);
            player->SendUpdateToOutOfRangeGroupMembers();
            return data.empty() ? ParsedPartyStats() : ParsePartyStatsPacket(data, false);
        }

        std::unique_ptr<SpellInfo> BuffA;
        std::unique_ptr<SpellInfo> BuffB;
        TestPlayer* Leader = nullptr;
        TestPlayer* MemberA = nullptr;
        TestPlayer* MemberB = nullptr;
        TestPlayer* Outsider = nullptr;
        TestPlayer* Solo = nullptr;

    private:
        std::vector<TestPlayer*> _added;
        std::vector<std::pair<ObjectGuid, std::string>> _cachedPlayers;
    };
}

// Party member stat requests accept members sharing either an active or original group,
// while still rejecting players who share neither and leaving Player::IsInSameRaidWith unchanged.
// cppcheck-suppress syntaxError
TEST_F(GroupLeaderAndStatsTest, RequestPartyMemberStatsMatchesActiveOrOriginalGroup)
{
    TestGroup normalParty(GROUPTYPE_NORMAL, 90910, Leader);
    normalParty.AddCurrentMember(Leader);
    normalParty.AddCurrentMember(MemberA);
    normalParty.AddCurrentMember(MemberB);

    TestGroup bfRaidA(GROUPTYPE_BGRAID, 90911, MemberA, true);
    bfRaidA.AddBattlegroundMember(MemberA);

    TestGroup bfRaidB(GROUPTYPE_BGRAID, 90912, MemberB, true);
    bfRaidB.AddBattlegroundMember(MemberB);

    TestGroup otherParty(GROUPTYPE_NORMAL, 90913, Outsider);
    otherParty.AddCurrentMember(Outsider);

    ASSERT_EQ(MemberA->GetGroup(), &bfRaidA);
    ASSERT_EQ(MemberA->GetOriginalGroup(), &normalParty);
    ASSERT_EQ(MemberB->GetGroup(), &bfRaidB);
    ASSERT_EQ(MemberB->GetOriginalGroup(), &normalParty);
    EXPECT_FALSE(Leader->IsInSameRaidWith(MemberA));

    // Outside member querying teammate inside a battlefield raid (active == original)
    ParsedPartyStats const outsideToBg = RequestFullStats(Leader, MemberA);
    EXPECT_TRUE(outsideToBg.Status & MEMBER_STATUS_ONLINE);
    EXPECT_EQ(outsideToBg.MaxHealth, 15000u);

    // Inside-raid member querying outside teammate (original == active)
    ParsedPartyStats const bgToOutside = RequestFullStats(MemberA, Leader);
    EXPECT_TRUE(bgToOutside.Status & MEMBER_STATUS_ONLINE);
    EXPECT_EQ(bgToOutside.MaxHealth, 15000u);

    // Two members in different raids sharing their original group (original == original)
    ParsedPartyStats const bgToBg = RequestFullStats(MemberA, MemberB);
    EXPECT_TRUE(bgToBg.Status & MEMBER_STATUS_ONLINE);
    EXPECT_EQ(bgToBg.MaxHealth, 15000u);

    // Unrelated players must still be rejected as offline
    ParsedPartyStats const outsideToOutsider = RequestFullStats(Leader, Outsider);
    EXPECT_EQ(outsideToOutsider.Mask, uint32(GROUP_UPDATE_FLAG_STATUS));
    EXPECT_EQ(outsideToOutsider.Status, uint16(MEMBER_STATUS_OFFLINE));

    ParsedPartyStats const outsideToSolo = RequestFullStats(Leader, Solo);
    EXPECT_EQ(outsideToSolo.Mask, uint32(GROUP_UPDATE_FLAG_STATUS));
    EXPECT_EQ(outsideToSolo.Status, uint16(MEMBER_STATUS_OFFLINE));

    ParsedPartyStats const bgToOutsider = RequestFullStats(MemberA, Outsider);
    EXPECT_EQ(bgToOutsider.Mask, uint32(GROUP_UPDATE_FLAG_STATUS));
    EXPECT_EQ(bgToOutsider.Status, uint16(MEMBER_STATUS_OFFLINE));

    ParsedPartyStats const soloToOutside = RequestFullStats(Solo, Leader);
    EXPECT_EQ(soloToOutside.Mask, uint32(GROUP_UPDATE_FLAG_STATUS));
    EXPECT_EQ(soloToOutside.Status, uint16(MEMBER_STATUS_OFFLINE));
}

// PLAYER_FLAGS_GROUP_LEADER stays in sync with the active group's leader across create, disband,
// leader changes, battleground/battlefield raid transitions, offline handovers and login.
// cppcheck-suppress syntaxError
TEST_F(GroupLeaderAndStatsTest, GroupLeaderFlagTracksGroupLeaderBgRaidAndLogin)
{
    CachePlayer(Leader);
    CachePlayer(MemberA);
    CachePlayer(MemberB);

    // Create and disband a 2-player party: former leader must not retain the flag
    auto* firstParty = new Group();
    ASSERT_TRUE(firstParty->Create(Leader));
    ASSERT_TRUE(firstParty->AddMember(MemberA));
    EXPECT_TRUE(Leader->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_FALSE(MemberA->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    firstParty->Disband();
    EXPECT_FALSE(Leader->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_FALSE(MemberA->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    // Former leader joins a new party as non-leader
    auto* mainParty = new Group();
    ASSERT_TRUE(mainParty->Create(MemberA));
    ASSERT_TRUE(mainParty->AddMember(Leader));
    EXPECT_TRUE(MemberA->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_FALSE(Leader->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    // Party leader enters a battlefield raid as non-leader -> active flag clears
    auto* bfRaid = new Group();
    bfRaid->SetBattlefieldGroup(reinterpret_cast<Battlefield*>(0x1));
    ASSERT_TRUE(bfRaid->Create(MemberB));
    ASSERT_TRUE(bfRaid->AddMember(MemberA));
    EXPECT_TRUE(MemberB->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_FALSE(MemberA->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    // Promote MemberA inside the battlefield raid, then change mainParty leader while MemberA still leads bfRaid
    bfRaid->ChangeLeader(MemberA->GetGUID());
    EXPECT_TRUE(MemberA->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_FALSE(MemberB->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    mainParty->ChangeLeader(Leader->GetGUID());
    EXPECT_TRUE(Leader->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_TRUE(MemberA->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    // Leaving/disbanding bfRaid restores MemberA to mainParty (non-leader) and leaves MemberB solo
    bfRaid->Disband();
    EXPECT_FALSE(MemberA->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_FALSE(MemberB->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_TRUE(Leader->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    // Leader entering and leaving a battlefield raid restores the flag on return to mainParty
    TestGroup bfRaid2(GROUPTYPE_BGRAID, 90915, MemberB, true);
    bfRaid2.AddCurrentMember(MemberB);
    bfRaid2.AddBattlegroundMember(Leader);
    EXPECT_FALSE(Leader->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    Leader->RemoveFromBattlegroundOrBattlefieldRaid();
    EXPECT_TRUE(Leader->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    // Offline leader handover + login sync through _LoadGroup
    sGroupMgr->AddGroup(mainParty);
    ObjectAccessor::RemoveObject<Player>(Leader);
    mainParty->ChangeLeader(MemberA->GetGUID());
    EXPECT_TRUE(MemberA->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    // Former leader logs back in with stale flag still set in DB values
    ObjectAccessor::AddObject<Player>(Leader);
    Leader->SetGroup(nullptr);
    Leader->SetPlayerFlag(PLAYER_FLAGS_GROUP_LEADER);
    sCharacterCache->UpdateCharacterGroup(Leader->GetGUID(), mainParty->GetGUID());
    TestPlayerGroupLoader::LoadGroup(Leader);
    EXPECT_EQ(Leader->GetGroup(), mainParty);
    EXPECT_FALSE(Leader->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    // Active leader logs back in without flag set -> restored by _LoadGroup
    MemberA->SetGroup(nullptr);
    MemberA->RemovePlayerFlag(PLAYER_FLAGS_GROUP_LEADER);
    sCharacterCache->UpdateCharacterGroup(MemberA->GetGUID(), mainParty->GetGUID());
    TestPlayerGroupLoader::LoadGroup(MemberA);
    EXPECT_EQ(MemberA->GetGroup(), mainParty);
    EXPECT_TRUE(MemberA->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    // Disbanded while offline -> _LoadGroup clears stale flag when no group exists
    mainParty->Disband();
    EXPECT_FALSE(MemberA->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_FALSE(Leader->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));

    MemberB->SetGroup(nullptr);
    MemberB->SetPlayerFlag(PLAYER_FLAGS_GROUP_LEADER);
    sCharacterCache->ClearCharacterGroup(MemberB->GetGUID());
    TestPlayerGroupLoader::LoadGroup(MemberB);
    EXPECT_FALSE(MemberB->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
}

// Temporary controllable guardians populate party pet stats out of range, forward live stat updates,
// and clear or promote the next controllable guardian on removal.
// cppcheck-suppress syntaxError
TEST_F(GroupLeaderAndStatsTest, ControllableGuardianPopulatesOutOfRangePetStats)
{
    TestGroup party(GROUPTYPE_NORMAL, 90920, Leader);
    party.AddCurrentMember(Leader);
    party.AddCurrentMember(MemberA);
    Leader->SendUpdateToOutOfRangeGroupMembers();

    CreatureTemplate guardianTmpl{};
    guardianTmpl.Entry = GUARDIAN_ENTRY;
    guardianTmpl.faction = TEST_FACTION_HOSTILE_TO_MONSTERS;
    guardianTmpl.minlevel = 80;
    guardianTmpl.maxlevel = 80;
    guardianTmpl.unit_class = CLASS_MAGE;
    guardianTmpl.DamageModifier = 1.0f;
    guardianTmpl.BaseAttackTime = 2000;
    guardianTmpl.RangeAttackTime = 2000;
    guardianTmpl.BaseVariance = 1.0f;
    guardianTmpl.RangeVariance = 1.0f;
    guardianTmpl.ModHealth = 1.0f;

    SummonPropertiesEntry props{};
    props.Category = SUMMON_CATEGORY_PET;
    props.Type = SUMMON_TYPE_PET;

    auto makeGuardian = [&](ObjectGuid::LowType guidLow, std::string const& name)
    {
        auto* guardian = new TestControllableGuardian(&props, Leader->GetGUID());
        guardian->ForceInitValues(guidLow, &guardianTmpl);
        guardian->SetName(name);
        guardian->SetMap(GetTestMap());
        GetTestMap()->GetObjectsStore().Insert<Creature>(guardian->GetGUID(), guardian);
        guardian->AddToWorld();
        return guardian;
    };

    TestControllableGuardian* guardian1 = makeGuardian(90921, "Water Elemental");
    TestControllableGuardian* guardian2 = makeGuardian(90922, "Spirit Wolf");

    struct GuardianGuard
    {
        TestPlayer* Owner;
        std::vector<TestControllableGuardian*> Guardians;
        Map* TestMapPtr;

        ~GuardianGuard()
        {
            for (TestControllableGuardian* guardian : Guardians)
            {
                guardian->FlushAuras();
                if (Owner->m_Controlled.count(guardian))
                    Owner->SetMinion(guardian, false);

                guardian->GetObjectVisibilityContainer().CleanVisibilityReferences();
                TestMapPtr->GetObjectsStore().Remove<Creature>(guardian->GetGUID());
                if (guardian->IsInWorld())
                    guardian->RemoveFromWorld();

                guardian->ResetMap();
                delete guardian;
            }
        }
    } guard{ Leader, { guardian1, guardian2 }, GetTestMap() };

    ASSERT_FALSE(guardian1->IsPet());
    ASSERT_TRUE(guardian1->IsControllableGuardian());

    Leader->SetMinion(guardian1, true);
    ASSERT_EQ(Leader->GetGroupPet(), guardian1);
    EXPECT_EQ(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_PET, uint32(GROUP_UPDATE_PET));
    ASSERT_NE(guardian1->AddAura(BuffA.get(), 1, guardian1), nullptr);

    ParsedPartyStats initial = BuildChangedStats(Leader);
    EXPECT_EQ(initial.PetGuid, guardian1->GetGUID());
    EXPECT_EQ(initial.PetName, "Water Elemental");
    EXPECT_EQ(initial.PetModelId, 18001u);
    EXPECT_EQ(initial.PetHealth, 8500u);
    EXPECT_EQ(initial.PetMaxHealth, 9000u);
    EXPECT_EQ(initial.PetPowerType, uint8(POWER_MANA));
    EXPECT_EQ(initial.PetPower, 4500u);
    EXPECT_EQ(initial.PetMaxPower, 6000u);
    EXPECT_EQ(initial.PetAuras[0], GUARDIAN_BUFF_A_ID);

    ParsedPartyStats fullInitial = RequestFullStats(MemberA, Leader);
    EXPECT_EQ(fullInitial.PetGuid, guardian1->GetGUID());
    EXPECT_EQ(fullInitial.PetName, "Water Elemental");
    EXPECT_EQ(fullInitial.PetHealth, 8500u);
    EXPECT_EQ(fullInitial.PetMaxHealth, 9000u);
    EXPECT_EQ(fullInitial.PetAuras[0], GUARDIAN_BUFF_A_ID);

    guardian1->SetHealth(6200);
    EXPECT_TRUE(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_CUR_HP);
    EXPECT_EQ(BuildChangedStats(Leader).PetHealth, 6200u);

    guardian1->SetMaxHealth(11000);
    EXPECT_TRUE(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_MAX_HP);
    EXPECT_EQ(BuildChangedStats(Leader).PetMaxHealth, 11000u);

    guardian1->SetPower(POWER_MANA, 2100);
    EXPECT_TRUE(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_CUR_POWER);
    EXPECT_EQ(BuildChangedStats(Leader).PetPower, 2100u);

    guardian1->SetMaxPower(POWER_MANA, 7500);
    EXPECT_TRUE(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_MAX_POWER);
    EXPECT_EQ(BuildChangedStats(Leader).PetMaxPower, 7500u);

    guardian1->setPowerType(POWER_ENERGY);
    EXPECT_TRUE(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_POWER_TYPE);
    EXPECT_EQ(BuildChangedStats(Leader).PetPowerType, uint8(POWER_ENERGY));

    guardian1->SetDisplayId(18002);
    EXPECT_TRUE(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_MODEL_ID);
    EXPECT_EQ(BuildChangedStats(Leader).PetModelId, 18002u);

    ASSERT_NE(guardian1->AddAura(BuffB.get(), 1, guardian1), nullptr);
    EXPECT_TRUE(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_AURAS);
    EXPECT_EQ(BuildChangedStats(Leader).PetAuras[1], GUARDIAN_BUFF_B_ID);

    // Second controllable guardian does not steal the active pet slot until the first is removed
    Leader->SetMinion(guardian2, true);
    EXPECT_EQ(Leader->GetGroupPet(), guardian1);
    EXPECT_EQ(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_PET, 0u);
    guardian2->SetHealth(5000);
    EXPECT_EQ(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_FLAG_PET_CUR_HP, 0u);

    // Removing the first promotes the second into the party pet fields
    Leader->SetMinion(guardian1, false);
    EXPECT_EQ(Leader->GetGroupPet(), guardian2);
    EXPECT_EQ(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_PET, uint32(GROUP_UPDATE_PET));
    ParsedPartyStats const promoted = BuildChangedStats(Leader);
    EXPECT_EQ(promoted.PetGuid, guardian2->GetGUID());
    EXPECT_EQ(promoted.PetName, "Spirit Wolf");
    EXPECT_EQ(promoted.PetHealth, 5000u);

    // Removing the last controllable guardian clears the party pet fields
    Leader->SetMinion(guardian2, false);
    EXPECT_EQ(Leader->GetGroupPet(), nullptr);
    EXPECT_EQ(Leader->GetGroupUpdateFlag() & GROUP_UPDATE_PET, uint32(GROUP_UPDATE_PET));
    EXPECT_TRUE(BuildChangedStats(Leader).PetGuid.IsEmpty());
    EXPECT_FALSE(RequestFullStats(MemberA, Leader).Mask & GROUP_UPDATE_FLAG_PET_GUID);
}

// Ready check requests, confirmations (including offline confirmations) and finished notices
// only reach members whose active group is this group, skipping members inside a BG/BF raid.
// cppcheck-suppress syntaxError
TEST_F(GroupLeaderAndStatsTest, ReadyCheckReachesOnlyActiveGroupMembers)
{
    TestGroup raid(GROUPTYPE_RAID, 90930, Leader);
    raid.AddCurrentMember(Leader);
    raid.AddCurrentMember(MemberA, MEMBER_FLAG_ASSISTANT);
    raid.AddCurrentMember(MemberB);
    raid.AddOfflineMember(ObjectGuid::Create<HighGuid::Player>(90999), "OfflineMember");

    TestGroup bfRaid(GROUPTYPE_BGRAID, 90931, Outsider, true);
    bfRaid.AddCurrentMember(Outsider);
    bfRaid.AddBattlegroundMember(MemberA);

    ASSERT_EQ(MemberA->GetGroup(), &bfRaid);
    ASSERT_EQ(MemberA->GetOriginalGroup(), &raid);

    // Start ready check from outside raid leader
    GroupStatsPacketCapture::Packets.clear();
    WorldPacket startPkt(MSG_RAID_READY_CHECK, 0);
    Leader->GetSession()->HandleRaidReadyCheckOpcode(startPkt);

    EXPECT_EQ(GroupStatsPacketCapture::ForSession(Leader->GetSession(), MSG_RAID_READY_CHECK).size(), 1u);
    EXPECT_EQ(GroupStatsPacketCapture::ForSession(MemberB->GetSession(), MSG_RAID_READY_CHECK).size(), 1u);
    EXPECT_TRUE(GroupStatsPacketCapture::ForSession(MemberA->GetSession(), MSG_RAID_READY_CHECK).empty());

    // Offline member confirmation goes to active raid leader, not assistant inside battlefield raid
    EXPECT_EQ(GroupStatsPacketCapture::ForSession(Leader->GetSession(), MSG_RAID_READY_CHECK_CONFIRM).size(), 1u);
    EXPECT_TRUE(GroupStatsPacketCapture::ForSession(MemberA->GetSession(), MSG_RAID_READY_CHECK_CONFIRM).empty());

    // Member answer reaches active raid leader, not assistant inside battlefield raid
    GroupStatsPacketCapture::Packets.clear();
    WorldPacket answerPkt(MSG_RAID_READY_CHECK, 1);
    answerPkt << uint8(1);
    MemberB->GetSession()->HandleRaidReadyCheckOpcode(answerPkt);

    EXPECT_EQ(GroupStatsPacketCapture::ForSession(Leader->GetSession(), MSG_RAID_READY_CHECK_CONFIRM).size(), 1u);
    EXPECT_TRUE(GroupStatsPacketCapture::ForSession(MemberA->GetSession(), MSG_RAID_READY_CHECK_CONFIRM).empty());
    EXPECT_TRUE(GroupStatsPacketCapture::ForSession(MemberB->GetSession(), MSG_RAID_READY_CHECK_CONFIRM).empty());

    // Ready check finished reaches the same active members
    GroupStatsPacketCapture::Packets.clear();
    WorldPacket finishPkt(MSG_RAID_READY_CHECK_FINISHED, 0);
    Leader->GetSession()->HandleRaidReadyCheckFinishedOpcode(finishPkt);

    EXPECT_EQ(GroupStatsPacketCapture::ForSession(Leader->GetSession(), MSG_RAID_READY_CHECK_FINISHED).size(), 1u);
    EXPECT_EQ(GroupStatsPacketCapture::ForSession(MemberB->GetSession(), MSG_RAID_READY_CHECK_FINISHED).size(), 1u);
    EXPECT_TRUE(GroupStatsPacketCapture::ForSession(MemberA->GetSession(), MSG_RAID_READY_CHECK_FINISHED).empty());
}
