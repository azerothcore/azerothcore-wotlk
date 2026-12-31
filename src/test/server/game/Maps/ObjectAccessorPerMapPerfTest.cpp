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
#include "ByteBuffer.h"
#include "Channel.h"
#include "ChannelMgr.h"
#include "DBCStores.h"
#include "Group.h"
#include "Language.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Pet.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellAuraDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <atomic>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace
{
    constexpr uint32 TEST_BUFF_SPELL_ID = 91401;
    constexpr uint32 TEST_BUFF_SPELL_ID_B = 91402;
    constexpr uint32 TEST_PET_BUFF_SPELL_ID_A = 91403;
    constexpr uint32 TEST_PET_BUFF_SPELL_ID_B = 91404;
    constexpr uint32 TEST_CH_GENERAL = 1;
    constexpr uint32 TEST_CH_TRADE = 2;
    constexpr uint32 TEST_CH_LOCAL_DEFENSE = 22;
    constexpr uint32 TEST_CH_WORLD_DEFENSE = 23;
    constexpr uint32 TEST_CH_HIGH = 35;

    constexpr uint32 TEST_ZONE_ELWYNN = 12;
    constexpr uint32 TEST_ZONE_WESTFALL = 40;
    constexpr uint32 TEST_ZONE_STORMWIND = 1519;
    constexpr uint32 TEST_ZONE_ARENA = 3698;

    struct CapturedPacket
    {
        WorldSession* Session = nullptr;
        uint16 Opcode = 0;
        std::vector<uint8> Bytes;
    };

    class PerfPacketCapture : public ServerScript
    {
    public:
        PerfPacketCapture() : ServerScript("PerfPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            uint16 const opcode = packet.GetOpcode();
            if (opcode != SMSG_GROUP_LIST && opcode != SMSG_PARTY_MEMBER_STATS && opcode != SMSG_CHANNEL_NOTIFY)
                return;

            CapturedPacket entry;
            entry.Session = session;
            entry.Opcode = opcode;
            if (!packet.empty())
                entry.Bytes.assign(packet.contents(), packet.contents() + packet.size());

            Packets.push_back(std::move(entry));
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new PerfPacketCapture();
        }

        static void Reset(bool capture)
        {
            Packets.clear();
            Capturing = capture;
        }

        inline static PerfPacketCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<CapturedPacket> Packets;
    };

    class PerfTestPet : public Pet
    {
    public:
        explicit PerfTestPet(Player* owner) : Pet(owner, SUMMON_PET) { }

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

        void FlushAuras()
        {
            RemoveAllAuras();
            _DeleteRemovedAuras();
        }
    };

    class PerfTestGroup : public Group
    {
    public:
        ~PerfTestGroup()
        {
            for (Player* player : _linked)
                if (player->GetGroup() == this)
                    player->SetGroup(nullptr);
        }

        void SetGroupMetadata(ObjectGuid guid, GroupType type, LootMethod lootMethod, ObjectGuid masterLooter,
            ItemQualities lootThreshold, Difficulty dungeonDiff, Difficulty raidDiff, uint32 counter)
        {
            m_guid = guid;
            m_groupType = type;
            m_lootMethod = lootMethod;
            m_masterLooterGuid = masterLooter;
            m_lootThreshold = lootThreshold;
            m_dungeonDifficulty = dungeonDiff;
            m_raidDifficulty = raidDiff;
            m_counter = counter;
        }

        void AddSlot(ObjectGuid guid, std::string const& name, uint8 subGroup, uint8 flags, uint8 roles,
            Player* linkedPlayer = nullptr, bool setAsGroup = true)
        {
            if (m_memberSlots.empty())
            {
                m_leaderGuid = guid;
                m_leaderName = name;
            }

            MemberSlot slot;
            slot.guid = guid;
            slot.name = name;
            slot.group = subGroup;
            slot.flags = flags;
            slot.roles = roles;
            m_memberSlots.push_back(slot);

            if (linkedPlayer && setAsGroup)
            {
                linkedPlayer->SetGroup(this, subGroup);
                _linked.push_back(linkedPlayer);
            }
        }

        uint32 GetCounterForTest() const { return m_counter; }

        // Exact reference implementation of the legacy O(N^2) Group::SendUpdateToPlayer wire layout.
        std::vector<uint8> BuildLegacyGroupListBytes(MemberSlot const& targetSlot, uint32 counter) const
        {
            uint32 const memberCount = GetMembersCount();
            ByteBuffer data;
            data << uint8(m_groupType);
            data << uint8(targetSlot.group);
            data << uint8(targetSlot.flags);
            data << uint8(targetSlot.roles);
            data << m_guid;
            data << uint32(counter);
            data << uint32(memberCount - 1);

            for (MemberSlot const& slot : m_memberSlots)
            {
                if (targetSlot.guid == slot.guid)
                    continue;

                Player* member = ObjectAccessor::FindConnectedPlayer(slot.guid);
                uint8 onlineState = (member && !member->GetSession()->PlayerLogout())
                    ? MEMBER_STATUS_ONLINE
                    : MEMBER_STATUS_OFFLINE;
                onlineState |= (isBGGroup() || isBFGroup()) ? MEMBER_STATUS_PVP : 0;

                data << slot.name;
                data << slot.guid;
                data << uint8(onlineState);
                data << uint8(slot.group);
                data << uint8(slot.flags);
                data << uint8(slot.roles);
            }

            data << m_leaderGuid;
            if (memberCount - 1)
            {
                data << uint8(m_lootMethod);
                if (m_lootMethod == MASTER_LOOT)
                    data << m_masterLooterGuid;
                else
                    data << uint64(0);

                data << uint8(m_lootThreshold);
                data << uint8(m_dungeonDifficulty);
                data << uint8(m_raidDifficulty);
                data << uint8(m_raidDifficulty >= RAID_DIFFICULTY_10MAN_HEROIC);
            }

            return std::vector<uint8>(data.contents(), data.contents() + data.size());
        }

    private:
        std::vector<Player*> _linked;
    };

    ChatChannelsEntry* MakeChatChannelEntry(uint32 id, uint32 flags, char const* patternEn)
    {
        auto* entry = new ChatChannelsEntry();
        std::memset(entry, 0, sizeof(ChatChannelsEntry));
        entry->ChannelID = id;
        entry->flags = flags;
        entry->pattern[LOCALE_enUS] = patternEn;
        return entry;
    }

    AreaTableEntry* MakeAreaEntry(uint32 id, uint32 flags, char const* nameEn)
    {
        auto* entry = new AreaTableEntry();
        std::memset(entry, 0, sizeof(AreaTableEntry));
        entry->ID = id;
        entry->flags = flags;
        entry->area_name[LOCALE_enUS] = nameEn;
        return entry;
    }

    struct ScopedMapSwitch
    {
        TestPlayer* PlayerPtr;
        Map* OriginalMap;

        ScopedMapSwitch(TestPlayer* player, Map* newMap) : PlayerPtr(player), OriginalMap(player->GetMap())
        {
            PlayerPtr->RemoveFromWorld();
            PlayerPtr->ResetMap();
            PlayerPtr->SetMap(newMap);
            PlayerPtr->AddToWorld();
        }

        ~ScopedMapSwitch()
        {
            if (PlayerPtr->FindMap() != OriginalMap)
            {
                if (PlayerPtr->IsInWorld())
                    PlayerPtr->RemoveFromWorld();

                PlayerPtr->ResetMap();
                PlayerPtr->SetMap(OriginalMap);
                PlayerPtr->AddToWorld();
            }
        }
    };

    class ObjectAccessorPerMapPerfTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            PerfPacketCapture::EnsureRegistered();
            PerfPacketCapture::Reset(false);
        }

        void TearDown() override
        {
            PerfPacketCapture::Reset(false);

            for (Player* player : _registeredPlayers)
                ObjectAccessor::RemoveObject<Player>(player);

            _registeredPlayers.clear();
            IntegrationTestFixture::TearDown();
            _ownedSpellInfos.clear();
        }

        SpellInfo* AddOwnedSpellInfo(std::unique_ptr<SpellInfo> info)
        {
            _ownedSpellInfos.push_back(std::move(info));
            return _ownedSpellInfos.back().get();
        }

        TestPlayer* CreateRegisteredPlayer(ObjectGuid::LowType guidLow, std::string const& name)
        {
            TestPlayer* player = CreateTestPlayer(guidLow, name);
            player->SetName(name);
            player->setTeamId(TEAM_ALLIANCE);
            ObjectAccessor::AddObject<Player>(player);
            _registeredPlayers.push_back(player);
            return player;
        }

    private:
        std::vector<Player*> _registeredPlayers;
        std::vector<std::unique_ptr<SpellInfo>> _ownedSpellInfos;
    };
}

TEST_F(ObjectAccessorPerMapPerfTest, PerMapLookupHitsMissesNullAndTransfers)
{
    TestMap otherMap;
    TestPlayer* playerA = CreateRegisteredPlayer(95001, "MapLookupA");
    TestPlayer* playerB = CreateRegisteredPlayer(95002, "MapLookupB");

    EXPECT_EQ(GetTestMap()->GetPlayer(playerA->GetGUID()), playerA);
    EXPECT_EQ(ObjectAccessor::GetPlayer(GetTestMap(), playerA->GetGUID()), playerA);
    EXPECT_EQ(ObjectAccessor::GetPlayer(*playerB, playerA->GetGUID()), playerA);
    EXPECT_EQ(ObjectAccessor::GetUnit(*playerB, playerA->GetGUID()), playerA);
    EXPECT_EQ(ObjectAccessor::GetWorldObject(*playerB, playerA->GetGUID()), playerA);

    // Null map, wrong map, empty GUID, non-player GUID, and unknown player GUID all return nullptr
    EXPECT_EQ(ObjectAccessor::GetPlayer(static_cast<Map const*>(nullptr), playerA->GetGUID()), nullptr);
    EXPECT_EQ(otherMap.GetPlayer(playerA->GetGUID()), nullptr);
    EXPECT_EQ(ObjectAccessor::GetPlayer(&otherMap, playerA->GetGUID()), nullptr);
    EXPECT_EQ(GetTestMap()->GetPlayer(ObjectGuid::Empty), nullptr);
    EXPECT_EQ(ObjectAccessor::GetPlayer(GetTestMap(), ObjectGuid::Empty), nullptr);

    ObjectGuid const creatureGuid = ObjectGuid::Create<HighGuid::Unit>(1234, 5678);
    EXPECT_EQ(GetTestMap()->GetPlayer(creatureGuid), nullptr);
    EXPECT_EQ(ObjectAccessor::GetPlayer(GetTestMap(), creatureGuid), nullptr);

    ObjectGuid const unknownPlayerGuid = ObjectGuid::Create<HighGuid::Player>(999999);
    EXPECT_EQ(GetTestMap()->GetPlayer(unknownPlayerGuid), nullptr);

    // Leaving world removes the player from the map store; re-entering restores it
    playerA->RemoveFromWorld();
    EXPECT_EQ(GetTestMap()->GetPlayer(playerA->GetGUID()), nullptr);
    EXPECT_EQ(ObjectAccessor::GetPlayer(GetTestMap(), playerA->GetGUID()), nullptr);

    // Moving to another map transfers lookup ownership cleanly
    playerA->ResetMap();
    playerA->SetMap(&otherMap);
    playerA->AddToWorld();
    EXPECT_EQ(GetTestMap()->GetPlayer(playerA->GetGUID()), nullptr);
    EXPECT_EQ(otherMap.GetPlayer(playerA->GetGUID()), playerA);
    EXPECT_EQ(ObjectAccessor::GetPlayer(&otherMap, playerA->GetGUID()), playerA);

    // Restore back to GetTestMap() before TearDown
    playerA->RemoveFromWorld();
    playerA->ResetMap();
    playerA->SetMap(GetTestMap());
    playerA->AddToWorld();
    EXPECT_EQ(GetTestMap()->GetPlayer(playerA->GetGUID()), playerA);
    EXPECT_EQ(otherMap.GetPlayer(playerA->GetGUID()), nullptr);
}

TEST_F(ObjectAccessorPerMapPerfTest, PerMapLookupConcurrentReadersAndWriters)
{
    TestMap mapA;
    TestMap mapB;

    std::vector<TestPlayer*> playersA;
    std::vector<TestPlayer*> playersB;
    for (uint32 i = 0; i < 16; ++i)
    {
        TestPlayer* pA = CreateTestPlayer(95100 + i, "ConcA" + std::to_string(i));
        pA->RemoveFromWorld();
        pA->ResetMap();
        pA->SetMap(&mapA);
        pA->AddToWorld();
        playersA.push_back(pA);

        TestPlayer* pB = CreateTestPlayer(95200 + i, "ConcB" + std::to_string(i));
        pB->RemoveFromWorld();
        pB->ResetMap();
        pB->SetMap(&mapB);
        pB->AddToWorld();
        playersB.push_back(pB);
    }

    std::atomic<bool> stop{ false };
    std::atomic<uint64> hits{ 0 };

    auto readerFn = [&](Map const* map, std::vector<TestPlayer*> const& players)
    {
        while (!stop.load(std::memory_order_relaxed))
        {
            for (TestPlayer* p : players)
            {
                Player* found = ObjectAccessor::GetPlayer(map, p->GetGUID());
                if (found)
                {
                    EXPECT_EQ(found, p);
                    hits.fetch_add(1, std::memory_order_relaxed);
                }
            }
        }
    };

    std::thread readerA1(readerFn, &mapA, std::cref(playersA));
    std::thread readerA2(readerFn, &mapA, std::cref(playersA));
    std::thread readerB1(readerFn, &mapB, std::cref(playersB));
    std::thread readerB2(readerFn, &mapB, std::cref(playersB));

    // Mutate players on both maps concurrently while readers look them up
    std::thread writerA([&]()
    {
        for (int iter = 0; iter < 500; ++iter)
        {
            TestPlayer* p = playersA[iter % playersA.size()];
            p->RemoveFromWorld();
            p->AddToWorld();
        }
    });

    std::thread writerB([&]()
    {
        for (int iter = 0; iter < 500; ++iter)
        {
            TestPlayer* p = playersB[iter % playersB.size()];
            p->RemoveFromWorld();
            p->AddToWorld();
        }
    });

    writerA.join();
    writerB.join();
    stop.store(true, std::memory_order_relaxed);
    readerA1.join();
    readerA2.join();
    readerB1.join();
    readerB2.join();

    EXPECT_GT(hits.load(), 0u);

    for (TestPlayer* p : playersA)
    {
        EXPECT_EQ(mapA.GetPlayer(p->GetGUID()), p);
        p->RemoveFromWorld();
        p->ResetMap();
        p->SetMap(GetTestMap());
        p->AddToWorld();
    }

    for (TestPlayer* p : playersB)
    {
        EXPECT_EQ(mapB.GetPlayer(p->GetGUID()), p);
        p->RemoveFromWorld();
        p->ResetMap();
        p->SetMap(GetTestMap());
        p->AddToWorld();
    }
}

TEST_F(ObjectAccessorPerMapPerfTest, UpdatePlayerOutOfRangeLazilyBuildsPacket)
{
    TestMap otherMap;
    SpellInfo* buff = AddOwnedSpellInfo(SpellInfoBuilder()
        .WithId(TEST_BUFF_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .BuildUnique());

    TestPlayer* mover = CreateRegisteredPlayer(95301, "OorMover");
    TestPlayer* nearMember = CreateRegisteredPlayer(95302, "OorNear");
    TestPlayer* farMember = CreateRegisteredPlayer(95303, "OorFar");
    TestPlayer* crossMapMember = CreateRegisteredPlayer(95304, "OorCross");

    mover->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    nearMember->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
    farMember->Relocate(500.0f, 0.0f, 0.0f, 0.0f);
    ScopedMapSwitch crossMapGuard(crossMapMember, &otherMap);

    // Case 1: Only in-range member present -> 0 packets sent (lazy skip) while SentPartyAuras stays synced
    PerfTestGroup nearGroup;
    nearGroup.AddSlot(mover->GetGUID(), mover->GetName(), 0, 0, 0, mover);
    nearGroup.AddSlot(nearMember->GetGUID(), nearMember->GetName(), 0, 0, 0, nearMember);

    mover->AddAura(buff, 1, mover);
    mover->SetGroupUpdateFlag(GROUP_UPDATE_FLAG_AURAS | GROUP_UPDATE_FLAG_CUR_HP);

    PerfPacketCapture::Reset(true);
    nearGroup.UpdatePlayerOutOfRange(mover);
    PerfPacketCapture::Capturing = false;

    EXPECT_TRUE(PerfPacketCapture::Packets.empty());
    EXPECT_EQ(mover->GetSentPartyAuras()[0].SpellId, TEST_BUFF_SPELL_ID);

    // Case 2: GROUP_UPDATE_FLAG_NONE with out-of-range members -> 0 packets sent
    mover->SetGroup(nullptr);
    nearMember->SetGroup(nullptr);

    PerfTestGroup mixedGroup;
    mixedGroup.AddSlot(mover->GetGUID(), mover->GetName(), 0, 0, 0, mover);
    mixedGroup.AddSlot(nearMember->GetGUID(), nearMember->GetName(), 0, 0, 0, nearMember);
    mixedGroup.AddSlot(farMember->GetGUID(), farMember->GetName(), 0, 0, 0, farMember);
    mixedGroup.AddSlot(crossMapMember->GetGUID(), crossMapMember->GetName(), 0, 0, 0, crossMapMember);

    mover->SendUpdateToOutOfRangeGroupMembers(); // clears flags
    PerfPacketCapture::Reset(true);
    mixedGroup.UpdatePlayerOutOfRange(mover);
    PerfPacketCapture::Capturing = false;
    EXPECT_TRUE(PerfPacketCapture::Packets.empty());

    // Case 3: Out-of-range + cross-map members present -> identical packet to both, 0 to self/near
    mover->SetGroupUpdateFlag(GROUP_UPDATE_FLAG_CUR_HP | GROUP_UPDATE_FLAG_AURAS);
    PerfPacketCapture::Reset(true);
    mixedGroup.UpdatePlayerOutOfRange(mover);
    PerfPacketCapture::Capturing = false;

    ASSERT_EQ(PerfPacketCapture::Packets.size(), 2u);
    EXPECT_EQ(PerfPacketCapture::Packets[0].Opcode, SMSG_PARTY_MEMBER_STATS);
    EXPECT_EQ(PerfPacketCapture::Packets[1].Opcode, SMSG_PARTY_MEMBER_STATS);
    EXPECT_EQ(PerfPacketCapture::Packets[0].Bytes, PerfPacketCapture::Packets[1].Bytes);

    bool sawFar = false;
    bool sawCross = false;
    for (CapturedPacket const& pkt : PerfPacketCapture::Packets)
    {
        EXPECT_NE(pkt.Session, mover->GetSession());
        EXPECT_NE(pkt.Session, nearMember->GetSession());
        if (pkt.Session == farMember->GetSession())
            sawFar = true;
        else if (pkt.Session == crossMapMember->GetSession())
            sawCross = true;
    }

    EXPECT_TRUE(sawFar);
    EXPECT_TRUE(sawCross);
}

TEST_F(ObjectAccessorPerMapPerfTest, UpdatePlayerOutOfRangeKeepsAuraBaselineAcrossInRangeCycle)
{
    SpellInfo* buffA = AddOwnedSpellInfo(SpellInfoBuilder()
        .WithId(TEST_BUFF_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .BuildUnique());
    SpellInfo* buffB = AddOwnedSpellInfo(SpellInfoBuilder()
        .WithId(TEST_BUFF_SPELL_ID_B)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .BuildUnique());
    SpellInfo* petBuffA = AddOwnedSpellInfo(SpellInfoBuilder()
        .WithId(TEST_PET_BUFF_SPELL_ID_A)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .BuildUnique());
    SpellInfo* petBuffB = AddOwnedSpellInfo(SpellInfoBuilder()
        .WithId(TEST_PET_BUFF_SPELL_ID_B)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .BuildUnique());

    TestPlayer* caster = CreateRegisteredPlayer(95351, "AuraCycleCaster");
    TestPlayer* memberX = CreateRegisteredPlayer(95352, "AuraCycleMemX");
    TestPlayer* memberY = CreateRegisteredPlayer(95353, "AuraCycleMemY");

    CreatureTemplate petTmpl{};
    petTmpl.Entry = 95359;
    petTmpl.faction = TEST_FACTION_HOSTILE_TO_MONSTERS;
    petTmpl.minlevel = 80;
    petTmpl.maxlevel = 80;
    petTmpl.unit_class = CLASS_WARRIOR;
    petTmpl.DamageModifier = 1.0f;
    petTmpl.BaseAttackTime = 2000;
    petTmpl.RangeAttackTime = 2000;
    petTmpl.BaseVariance = 1.0f;
    petTmpl.RangeVariance = 1.0f;
    petTmpl.ModHealth = 1.0f;

    auto* pet = new PerfTestPet(caster);
    pet->ForceInitValues(95359, &petTmpl);
    pet->SetMap(GetTestMap());
    GetTestMap()->GetObjectsStore().Insert<Creature>(pet->GetGUID(), pet);
    pet->AddToWorld();
    caster->SetMinion(pet, true);

    struct PetCleanupGuard
    {
        TestPlayer* Owner;
        PerfTestPet* PetPtr;
        Map* TestMapPtr;

        ~PetCleanupGuard()
        {
            PetPtr->FlushAuras();
            if (Owner->GetPetGUID() == PetPtr->GetGUID())
                Owner->SetMinion(PetPtr, false);

            TestMapPtr->GetObjectsStore().Remove<Creature>(PetPtr->GetGUID());
            if (PetPtr->IsInWorld())
                PetPtr->RemoveFromWorld();

            PetPtr->ResetMap();
            delete PetPtr;
        }
    } petGuard{ caster, pet, GetTestMap() };

    PerfTestGroup group;
    group.AddSlot(caster->GetGUID(), caster->GetName(), 0, 0, 0, caster);
    group.AddSlot(memberX->GetGUID(), memberX->GetName(), 0, 0, 0, memberX);
    group.AddSlot(memberY->GetGUID(), memberY->GetName(), 0, 0, 0, memberY);

    // Tick 1: memberX is out of range; player & pet have buff B -> baseline becomes B
    caster->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    memberX->Relocate(500.0f, 0.0f, 0.0f, 0.0f);
    memberY->Relocate(5.0f, 0.0f, 0.0f, 0.0f);

    caster->AddAura(buffB, 1, caster);
    pet->AddAura(petBuffB, 1, pet);
    caster->SetGroupUpdateFlag(GROUP_UPDATE_FLAG_AURAS | GROUP_UPDATE_FLAG_PET_AURAS);
    caster->SendUpdateToOutOfRangeGroupMembers();
    EXPECT_EQ(caster->GetSentPartyAuras()[0].SpellId, TEST_BUFF_SPELL_ID_B);
    EXPECT_EQ(caster->GetSentPartyPetAuras()[0].SpellId, TEST_PET_BUFF_SPELL_ID_B);

    // Tick 2: everyone is in range; auras switch B -> A -> 0 packets sent, baseline updated to A
    memberX->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
    caster->RemoveAurasDueToSpell(TEST_BUFF_SPELL_ID_B);
    caster->AddAura(buffA, 1, caster);
    pet->RemoveAurasDueToSpell(TEST_PET_BUFF_SPELL_ID_B);
    pet->AddAura(petBuffA, 1, pet);
    caster->SetGroupUpdateFlag(GROUP_UPDATE_FLAG_AURAS | GROUP_UPDATE_FLAG_PET_AURAS);

    PerfPacketCapture::Reset(true);
    caster->SendUpdateToOutOfRangeGroupMembers();
    PerfPacketCapture::Capturing = false;
    EXPECT_TRUE(PerfPacketCapture::Packets.empty());
    EXPECT_EQ(caster->GetSentPartyAuras()[0].SpellId, TEST_BUFF_SPELL_ID);
    EXPECT_EQ(caster->GetSentPartyPetAuras()[0].SpellId, TEST_PET_BUFF_SPELL_ID_A);

    // Tick 3: memberY moves out of range (holding A); auras switch A -> B -> delta MUST include slot 0 = B
    memberY->Relocate(500.0f, 0.0f, 0.0f, 0.0f);
    caster->RemoveAurasDueToSpell(TEST_BUFF_SPELL_ID);
    caster->AddAura(buffB, 1, caster);
    pet->RemoveAurasDueToSpell(TEST_PET_BUFF_SPELL_ID_A);
    pet->AddAura(petBuffB, 1, pet);
    caster->SetGroupUpdateFlag(GROUP_UPDATE_FLAG_AURAS | GROUP_UPDATE_FLAG_PET_AURAS);

    PerfPacketCapture::Reset(true);
    caster->SendUpdateToOutOfRangeGroupMembers();
    PerfPacketCapture::Capturing = false;

    ASSERT_EQ(PerfPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(PerfPacketCapture::Packets[0].Session, memberY->GetSession());
    EXPECT_EQ(PerfPacketCapture::Packets[0].Opcode, SMSG_PARTY_MEMBER_STATS);

    ByteBuffer pkt;
    pkt.append(PerfPacketCapture::Packets[0].Bytes.data(), PerfPacketCapture::Packets[0].Bytes.size());
    ObjectGuid packedGuid;
    pkt >> packedGuid.ReadAsPacked();
    uint32 const updateMask = pkt.read<uint32>();
    EXPECT_EQ(updateMask, uint32(GROUP_UPDATE_FLAG_AURAS | GROUP_UPDATE_FLAG_PET_AURAS));

    uint64 const playerAuraMask = pkt.read<uint64>();
    ASSERT_TRUE((playerAuraMask & 1ULL) != 0);
    EXPECT_EQ(pkt.read<uint32>(), TEST_BUFF_SPELL_ID_B);
    pkt.read_skip<uint8>();

    uint64 const petAuraMask = pkt.read<uint64>();
    ASSERT_TRUE((petAuraMask & 1ULL) != 0);
    EXPECT_EQ(pkt.read<uint32>(), TEST_PET_BUFF_SPELL_ID_B);
    pkt.read_skip<uint8>();
    EXPECT_EQ(pkt.rpos(), pkt.size());
}

TEST_F(ObjectAccessorPerMapPerfTest, GroupSendUpdateSingleMemberAndAllOffline)
{
    TestPlayer* solo = CreateRegisteredPlayer(95401, "SoloPlayer");

    PerfTestGroup soloGroup;
    soloGroup.SetGroupMetadata(ObjectGuid::Create<HighGuid::Group>(1001), GROUPTYPE_NORMAL,
        GROUP_LOOT, ObjectGuid::Empty, ITEM_QUALITY_UNCOMMON, DUNGEON_DIFFICULTY_NORMAL,
        RAID_DIFFICULTY_10MAN_NORMAL, 7);
    soloGroup.AddSlot(solo->GetGUID(), solo->GetName(), 0, 0, 0, solo);

    std::vector<uint8> const expected = soloGroup.BuildLegacyGroupListBytes(soloGroup.GetMemberSlots().front(), 7);

    PerfPacketCapture::Reset(true);
    soloGroup.SendUpdate();
    PerfPacketCapture::Capturing = false;

    ASSERT_EQ(PerfPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(PerfPacketCapture::Packets[0].Session, solo->GetSession());
    EXPECT_EQ(PerfPacketCapture::Packets[0].Bytes, expected);
    EXPECT_EQ(soloGroup.GetCounterForTest(), 8u);

    // All-offline group sends nothing and leaves counter untouched
    PerfTestGroup offlineGroup;
    offlineGroup.SetGroupMetadata(ObjectGuid::Create<HighGuid::Group>(1002), GROUPTYPE_RAID,
        MASTER_LOOT, ObjectGuid::Create<HighGuid::Player>(95499), ITEM_QUALITY_RARE,
        DUNGEON_DIFFICULTY_HEROIC, RAID_DIFFICULTY_25MAN_HEROIC, 42);
    offlineGroup.AddSlot(ObjectGuid::Create<HighGuid::Player>(95498), "OfflineOne", 0, 0, 0);
    offlineGroup.AddSlot(ObjectGuid::Create<HighGuid::Player>(95499), "OfflineTwo", 1, MEMBER_FLAG_ASSISTANT, 2);

    PerfPacketCapture::Reset(true);
    offlineGroup.SendUpdate();
    PerfPacketCapture::Capturing = false;

    EXPECT_TRUE(PerfPacketCapture::Packets.empty());
    EXPECT_EQ(offlineGroup.GetCounterForTest(), 42u);
}

TEST_F(ObjectAccessorPerMapPerfTest, GroupSendUpdateFiveManAndFortyManRaidParity)
{
    // 40-man raid with online, offline, BG-overridden (GetGroup() != this), roles, subgroups 0..7, MASTER_LOOT
    PerfTestGroup raid;
    PerfTestGroup bgOverrideGroup;
    ObjectGuid const masterLooter = ObjectGuid::Create<HighGuid::Player>(95502);
    raid.SetGroupMetadata(ObjectGuid::Create<HighGuid::Group>(2001), GROUPTYPE_RAID,
        MASTER_LOOT, masterLooter, ITEM_QUALITY_EPIC, DUNGEON_DIFFICULTY_HEROIC,
        RAID_DIFFICULTY_25MAN_HEROIC, 100);

    std::vector<TestPlayer*> onlinePlayers;
    for (uint32 i = 0; i < 40; ++i)
    {
        ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(95500 + i);
        std::string const name = "RaidMember" + std::to_string(i);
        uint8 const subGroup = static_cast<uint8>(i / 5);
        uint8 flags = 0;
        if (i == 1 || i == 10)
            flags |= MEMBER_FLAG_ASSISTANT;
        else if (i == 2)
            flags |= MEMBER_FLAG_MAINTANK;
        else if (i == 3)
            flags |= MEMBER_FLAG_MAINASSIST;

        uint8 const roles = static_cast<uint8>((i % 4) * 2);

        if (i % 5 == 4)
        {
            // Offline member (not registered in ObjectAccessor)
            raid.AddSlot(guid, name, subGroup, flags, roles, nullptr, false);
        }
        else if (i == 17)
        {
            // Connected member currently in a different group (e.g., BG raid override)
            TestPlayer* bgPlayer = CreateRegisteredPlayer(95500 + i, name);
            bgOverrideGroup.AddSlot(guid, name, 0, 0, 0, bgPlayer, true);
            raid.AddSlot(guid, name, subGroup, flags, roles, bgPlayer, false);
        }
        else
        {
            TestPlayer* player = CreateRegisteredPlayer(95500 + i, name);
            raid.AddSlot(guid, name, subGroup, flags, roles, player, true);
            onlinePlayers.push_back(player);
        }
    }

    // Compute exact expected wire packets using the legacy O(N^2) reference layout
    std::unordered_map<WorldSession*, std::vector<uint8>> expectedBySession;
    uint32 expectedCounter = 100;
    for (Group::MemberSlot const& slot : raid.GetMemberSlots())
    {
        Player* player = ObjectAccessor::FindConnectedPlayer(slot.guid);
        if (!player || player->GetGroup() != &raid)
            continue;

        expectedBySession[player->GetSession()] = raid.BuildLegacyGroupListBytes(slot, expectedCounter++);
    }

    PerfPacketCapture::Reset(true);
    raid.SendUpdate();
    PerfPacketCapture::Capturing = false;

    ASSERT_EQ(PerfPacketCapture::Packets.size(), expectedBySession.size());
    EXPECT_EQ(PerfPacketCapture::Packets.size(), onlinePlayers.size());
    EXPECT_EQ(raid.GetCounterForTest(), expectedCounter);

    for (CapturedPacket const& pkt : PerfPacketCapture::Packets)
    {
        EXPECT_EQ(pkt.Opcode, SMSG_GROUP_LIST);
        auto itr = expectedBySession.find(pkt.Session);
        ASSERT_NE(itr, expectedBySession.end());
        EXPECT_EQ(pkt.Bytes, itr->second);
    }

    // Also verify single-recipient SendUpdateToPlayer parity
    TestPlayer* singleTarget = onlinePlayers[5];
    Group::MemberSlot const* targetSlot = nullptr;
    for (Group::MemberSlot const& slot : raid.GetMemberSlots())
        if (slot.guid == singleTarget->GetGUID())
            targetSlot = &slot;

    ASSERT_NE(targetSlot, nullptr);
    uint32 const singleCounter = raid.GetCounterForTest();
    std::vector<uint8> const expectedSingle = raid.BuildLegacyGroupListBytes(*targetSlot, singleCounter);

    PerfPacketCapture::Reset(true);
    raid.SendUpdateToPlayer(singleTarget->GetGUID());
    PerfPacketCapture::Capturing = false;

    ASSERT_EQ(PerfPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(PerfPacketCapture::Packets[0].Session, singleTarget->GetSession());
    EXPECT_EQ(PerfPacketCapture::Packets[0].Bytes, expectedSingle);
    EXPECT_EQ(raid.GetCounterForTest(), singleCounter + 1);
}

TEST_F(ObjectAccessorPerMapPerfTest, UpdateLocalChannelsFastPathAndParity)
{
    sChatChannelsStore.SetEntry(TEST_CH_GENERAL,
        MakeChatChannelEntry(TEST_CH_GENERAL,
            CHANNEL_DBC_FLAG_INITIAL | CHANNEL_DBC_FLAG_ZONE_DEP | CHANNEL_DBC_FLAG_UNK1,
            "General - %s"));
    sChatChannelsStore.SetEntry(TEST_CH_TRADE,
        MakeChatChannelEntry(TEST_CH_TRADE,
            CHANNEL_DBC_FLAG_INITIAL | CHANNEL_DBC_FLAG_ZONE_DEP | CHANNEL_DBC_FLAG_TRADE |
            CHANNEL_DBC_FLAG_CITY_ONLY | CHANNEL_DBC_FLAG_CITY_ONLY2,
            "Trade - %s"));
    sChatChannelsStore.SetEntry(TEST_CH_LOCAL_DEFENSE,
        MakeChatChannelEntry(TEST_CH_LOCAL_DEFENSE,
            CHANNEL_DBC_FLAG_INITIAL | CHANNEL_DBC_FLAG_ZONE_DEP | CHANNEL_DBC_FLAG_DEFENSE,
            "LocalDefense - %s"));
    sChatChannelsStore.SetEntry(TEST_CH_WORLD_DEFENSE,
        MakeChatChannelEntry(TEST_CH_WORLD_DEFENSE,
            CHANNEL_DBC_FLAG_GLOBAL | CHANNEL_DBC_FLAG_DEFENSE,
            "WorldDefense"));
    sChatChannelsStore.SetEntry(TEST_CH_HIGH,
        MakeChatChannelEntry(TEST_CH_HIGH,
            CHANNEL_DBC_FLAG_ZONE_DEP,
            "HighChan - %s"));

    sAreaTableStore.SetEntry(TEST_ZONE_ELWYNN, MakeAreaEntry(TEST_ZONE_ELWYNN, 0, "Elwynn Forest"));
    sAreaTableStore.SetEntry(TEST_ZONE_WESTFALL, MakeAreaEntry(TEST_ZONE_WESTFALL, 0, "Westfall"));
    sAreaTableStore.SetEntry(TEST_ZONE_STORMWIND,
        MakeAreaEntry(TEST_ZONE_STORMWIND, AREA_FLAG_SLAVE_CAPITAL | AREA_FLAG_CAPITAL, "Stormwind City"));
    sAreaTableStore.SetEntry(TEST_ZONE_ARENA,
        MakeAreaEntry(TEST_ZONE_ARENA, AREA_FLAG_ARENA_INSTANCE, "Nagrand Arena"));

    TestPlayer* player = CreateRegisteredPlayer(95601, "ChanPerfPlayer");
    player->SetZoneAndAreaForTest(TEST_ZONE_ELWYNN, TEST_ZONE_ELWYNN);

    struct ChannelCleanupGuard
    {
        TestPlayer* PlayerPtr;
        ~ChannelCleanupGuard()
        {
            PlayerPtr->CleanupChannels();
            sChatChannelsStore.SetEntry(TEST_CH_GENERAL, nullptr);
            sChatChannelsStore.SetEntry(TEST_CH_TRADE, nullptr);
            sChatChannelsStore.SetEntry(TEST_CH_LOCAL_DEFENSE, nullptr);
            sChatChannelsStore.SetEntry(TEST_CH_WORLD_DEFENSE, nullptr);
            sChatChannelsStore.SetEntry(TEST_CH_HIGH, nullptr);
            sAreaTableStore.SetEntry(TEST_ZONE_ELWYNN, nullptr);
            sAreaTableStore.SetEntry(TEST_ZONE_WESTFALL, nullptr);
            sAreaTableStore.SetEntry(TEST_ZONE_STORMWIND, nullptr);
            sAreaTableStore.SetEntry(TEST_ZONE_ARENA, nullptr);
        }
    } cleanupGuard{ player };

    // 1. No built-in channels joined -> early-out with zero notifications
    PerfPacketCapture::Reset(true);
    player->UpdateLocalChannels(TEST_ZONE_STORMWIND);
    PerfPacketCapture::Capturing = false;
    EXPECT_TRUE(PerfPacketCapture::Packets.empty());

    // 2. Join General, Trade, WorldDefense, and a high (>32) zone channel in Stormwind
    std::string const cityExt = sObjectMgr->GetAcoreStringForDBCLocale(LANG_CHANNEL_CITY);
    std::string const tradeName = "Trade - " + cityExt;

    player->SetZoneAndAreaForTest(TEST_ZONE_STORMWIND, TEST_ZONE_STORMWIND);
    Channel* generalSw = sChannelMgr.GetOrCreateChannel(TEAM_ALLIANCE, "General - Stormwind City", TEST_CH_GENERAL);
    Channel* tradeCity = sChannelMgr.GetOrCreateChannel(TEAM_ALLIANCE, tradeName, TEST_CH_TRADE);
    Channel* worldDef = sChannelMgr.GetOrCreateChannel(TEAM_ALLIANCE, "WorldDefense", TEST_CH_WORLD_DEFENSE);
    Channel* highSw = sChannelMgr.GetOrCreateChannel(TEAM_ALLIANCE, "HighChan - Stormwind City", TEST_CH_HIGH);
    generalSw->JoinChannel(player, "");
    tradeCity->JoinChannel(player, "");
    worldDef->JoinChannel(player, "");
    highSw->JoinChannel(player, "");

    // Move Stormwind -> Elwynn: Trade suspends, General & HighChan switch to Elwynn, WorldDefense stays
    PerfPacketCapture::Reset(true);
    player->UpdateLocalChannels(TEST_ZONE_ELWYNN);
    PerfPacketCapture::Capturing = false;
    EXPECT_FALSE(PerfPacketCapture::Packets.empty());

    EXPECT_TRUE(player->HasBuiltInChannelJoined(TEST_CH_TRADE));
    Channel* generalElwynn = sChannelMgr.GetChannel(TEAM_ALLIANCE, "General - Elwynn Forest");
    Channel* highElwynn = sChannelMgr.GetChannel(TEAM_ALLIANCE, "HighChan - Elwynn Forest");
    ASSERT_NE(generalElwynn, nullptr);
    ASSERT_NE(highElwynn, nullptr);
    EXPECT_EQ(generalElwynn->GetNumPlayers(), 1u);
    EXPECT_EQ(generalSw->GetNumPlayers(), 0u);
    EXPECT_EQ(tradeCity->GetNumPlayers(), 0u);
    EXPECT_EQ(worldDef->GetNumPlayers(), 1u);
    EXPECT_EQ(highElwynn->GetNumPlayers(), 1u);
    EXPECT_EQ(highSw->GetNumPlayers(), 0u);

    // Move Elwynn -> Stormwind: Trade automatically rejoins from _builtInChannelMask
    player->UpdateLocalChannels(TEST_ZONE_STORMWIND);
    EXPECT_EQ(tradeCity->GetNumPlayers(), 1u);
    EXPECT_EQ(generalSw->GetNumPlayers(), 1u);
    EXPECT_EQ(generalElwynn->GetNumPlayers(), 0u);

    // Move Stormwind -> Arena: zone-dependent channels leave, WorldDefense stays
    player->UpdateLocalChannels(TEST_ZONE_ARENA);
    EXPECT_EQ(generalSw->GetNumPlayers(), 0u);
    EXPECT_EQ(tradeCity->GetNumPlayers(), 0u);
    EXPECT_EQ(worldDef->GetNumPlayers(), 1u);
}
