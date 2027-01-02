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

#include "ByteBuffer.h"
#include "CreatureData.h"
#include "DBCStores.h"
#include "Group.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptDefines/UnitScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "Unit.h"
#include "UpdateData.h"
#include "UpdateFieldFlags.h"
#include "UpdateFields.h"
#include "UpdateMask.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h" // last: it has a using namespace testing
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <gtest/gtest.h>
#include <memory>
#include <unordered_map>
#include <vector>

namespace
{
constexpr uint32 BV_FACTION_ALLIANCE = 90601;
constexpr uint32 BV_FACTION_HORDE = 90602;
constexpr uint32 BV_EMPATHY_SPELL = 90611;
constexpr uint32 BV_TEST_HELM_ENTRY = 90621;
constexpr uint32 BV_TEST_WEAPON_ENTRY = 90622;

class TestValuesCreature : public TestCreature
{
public:
    void SetCreatureTemplateForTest(CreatureTemplate const* tmpl) { m_creatureInfo = tmpl; }
    uint32 const* GetRawValuesForTest() const { return m_uint32Values; }
    float const* GetRawFloatValuesForTest() const { return m_floatValues; }
    UpdateMask const& GetChangesMaskForTest() const { return _changesMask; }
    uint16 GetFieldNotifyFlagsForTest() const { return _fieldNotifyFlags; }
};

class TestValuesPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    uint32 const* GetRawValuesForTest() const { return m_uint32Values; }
    float const* GetRawFloatValuesForTest() const { return m_floatValues; }
    UpdateMask const& GetChangesMaskForTest() const { return _changesMask; }
    uint16 GetFieldNotifyFlagsForTest() const { return _fieldNotifyFlags; }
    void SetEquippedItemForTest(uint8 slot, Item* item) { m_items[slot] = item; }
    void ClearEquippedItemForTest(uint8 slot) { m_items[slot] = nullptr; }
};

class ScopedValuesUpdateUnitScript : public UnitScript
{
public:
    ScopedValuesUpdateUnitScript(bool enableTrack, bool enablePatch)
        : UnitScript("ScopedValuesUpdateUnitScript", false), _enableTrack(enableTrack), _enablePatch(enablePatch)
    {
        ScriptRegistry<UnitScript>::InitEnabledHooksIfNeeded(UNITHOOK_END);
        if (_enableTrack)
            ScriptRegistry<UnitScript>::EnabledHooks[UNITHOOK_SHOULD_TRACK_VALUES_UPDATE_POS_BY_INDEX].push_back(this);

        if (_enablePatch)
            ScriptRegistry<UnitScript>::EnabledHooks[UNITHOOK_ON_PATCH_VALUES_UPDATE].push_back(this);
    }

    ~ScopedValuesUpdateUnitScript() override
    {
        auto removeSelf = [this](uint16 hook)
        {
            auto& vec = ScriptRegistry<UnitScript>::EnabledHooks[hook];
            vec.erase(std::remove(vec.begin(), vec.end(), static_cast<UnitScript*>(this)), vec.end());
        };

        if (_enableTrack)
            removeSelf(UNITHOOK_SHOULD_TRACK_VALUES_UPDATE_POS_BY_INDEX);

        if (_enablePatch)
            removeSelf(UNITHOOK_ON_PATCH_VALUES_UPDATE);
    }

    bool ShouldTrackValuesUpdatePosByIndex(Unit const* /*unit*/, uint8 /*updateType*/, uint16 index) override
    {
        ++TrackCallCount;
        return index == TrackedIndex;
    }

    void OnPatchValuesUpdate(Unit const* /*unit*/, ByteBuffer& valuesUpdateBuf, BuildValuesCachePosPointers& posPointers, Player* target) override
    {
        ++PatchCallCount;
        if (target == PatchOnlyTarget)
        {
            auto it = posPointers.other.find(TrackedIndex);
            if (it != posPointers.other.end())
            {
                valuesUpdateBuf.put<uint32>(it->second, PatchedValue);
                ++PatchedWriteCount;
            }
        }
    }

    uint16 TrackedIndex = PLAYER_VISIBLE_ITEM_1_ENTRYID;
    Player* PatchOnlyTarget = nullptr;
    uint32 PatchedValue = 0;
    uint32 TrackCallCount = 0;
    uint32 PatchCallCount = 0;
    uint32 PatchedWriteCount = 0;

private:
    bool _enableTrack;
    bool _enablePatch;
};

class ScopedDestroyPacketCapture : public ServerScript
{
public:
    explicit ScopedDestroyPacketCapture(WorldSession* session)
        : ServerScript("ScopedDestroyPacketCapture", { SERVERHOOK_ON_PACKET_SENT }), _session(session)
    {
    }

    ~ScopedDestroyPacketCapture() override
    {
        auto& hooks = ScriptRegistry<ServerScript>::EnabledHooks;
        if (hooks.size() > SERVERHOOK_ON_PACKET_SENT)
        {
            auto& vec = hooks[SERVERHOOK_ON_PACKET_SENT];
            vec.erase(std::remove(vec.begin(), vec.end(), static_cast<ServerScript*>(this)), vec.end());
        }

        auto& scripts = ScriptRegistry<ServerScript>::ScriptPointerList;
        for (auto it = scripts.begin(); it != scripts.end(); ++it)
        {
            if (it->second == this)
            {
                scripts.erase(it);
                sScriptMgr->DecreaseScriptCount();
                break;
            }
        }
    }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != _session || packet.GetOpcode() != SMSG_DESTROY_OBJECT)
            return;

        WorldPacket copy(packet);
        ObjectGuid guid;
        copy >> guid;
        DestroyedGuids.push_back(guid);
    }

    void SetSession(WorldSession* session) { _session = session; }
    void Clear() { DestroyedGuids.clear(); }

    std::vector<ObjectGuid> DestroyedGuids;

private:
    WorldSession* _session;
};

using FieldMap = std::unordered_map<uint16, uint32>;

FieldMap ParseSingleUpdateBlock(WorldPacket& packet, ObjectGuid expectedGuid, uint8 expectedUpdateType)
{
    uint32 blockCount = 0;
    uint8 updateType = 0;
    ObjectGuid guid;
    uint8 maskBlocks = 0;

    packet >> blockCount;
    EXPECT_EQ(blockCount, 1u);

    packet >> updateType;
    EXPECT_EQ(updateType, expectedUpdateType);

    packet >> guid.ReadAsPacked();
    EXPECT_EQ(guid, expectedGuid);

    packet >> maskBlocks;
    std::vector<uint32> mask(maskBlocks, 0);
    for (uint8 i = 0; i < maskBlocks; ++i)
        packet >> mask[i];

    FieldMap fields;
    for (uint16 index = 0; index < static_cast<uint16>(maskBlocks) * 32; ++index)
    {
        if (mask[index >> 5] & (1u << (index & 31)))
        {
            uint32 value = 0;
            packet >> value;
            fields[index] = value;
        }
    }

    EXPECT_EQ(packet.rpos(), packet.wpos());
    return fields;
}

FieldMap BuildAndReadValuesFields(Unit* source, Player* viewer)
{
    UpdateData data;
    source->BuildValuesUpdateBlockForPlayer(&data, viewer);

    WorldPacket packet;
    EXPECT_TRUE(data.BuildPacket(packet));
    return ParseSingleUpdateBlock(packet, source->GetGUID(), static_cast<uint8>(UPDATETYPE_VALUES));
}

// Reference linear scan mirroring the pre-optimization Unit::BuildValuesUpdate inclusion and raw encoding.
// Excludes dynamic post-patch overrides for fields verified separately, verifying exact mask + field encoding parity.
void BuildLinearReferenceMaskAndRawFields(Unit const* source, uint32 const* rawValues, float const* rawFloats,
    UpdateMask const& changesMask, uint16 fieldNotifyFlags, uint8 updateType, Player* target,
    UpdateMask& outMask, FieldMap& outFields)
{
    uint32 visibleFlag = UF_FLAG_PUBLIC;
    if (target == source)
        visibleFlag |= UF_FLAG_PRIVATE;

    Player* plr = source->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (source->GetOwnerGUID() == target->GetGUID())
        visibleFlag |= UF_FLAG_OWNER;

    if (source->HasDynamicFlag(UNIT_DYNFLAG_SPECIALINFO))
        if (source->HasAuraTypeWithCaster(SPELL_AURA_EMPATHY, target->GetGUID()))
            visibleFlag |= UF_FLAG_SPECIAL_INFO;

    if (plr && plr->IsInSameRaidWith(target))
        visibleFlag |= UF_FLAG_PARTY_MEMBER;

    uint16 const valuesCount = source->GetValuesCount();
    outMask.SetCount(valuesCount);
    outFields.clear();

    for (uint16 index = 0; index < valuesCount; ++index)
    {
        uint32 const flag = UnitUpdateFieldFlags[index];
        bool const include = (fieldNotifyFlags & flag) ||
            ((flag & visibleFlag) & UF_FLAG_SPECIAL_INFO) ||
            ((updateType == UPDATETYPE_VALUES ? changesMask.GetBit(index) : rawValues[index]) && (flag & visibleFlag)) ||
            (index == UNIT_FIELD_AURASTATE && source->HasFlag(UNIT_FIELD_AURASTATE, PER_CASTER_AURA_STATE_MASK));

        if (!include)
            continue;

        outMask.SetBit(index);

        if (index >= UNIT_FIELD_BASEATTACKTIME && index <= UNIT_FIELD_RANGEDATTACKTIME)
            outFields[index] = uint32(rawFloats[index] < 0 ? 0 : rawFloats[index]);
        else if ((index >= UNIT_FIELD_NEGSTAT0 && index <= UNIT_FIELD_NEGSTAT4) ||
                 (index >= UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE && index <= (UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE + 6)) ||
                 (index >= UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE && index <= (UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE + 6)) ||
                 (index >= UNIT_FIELD_POSSTAT0 && index <= UNIT_FIELD_POSSTAT4))
            outFields[index] = uint32(int32(rawFloats[index]));
        else
            outFields[index] = rawValues[index];
    }
}

class UnitBuildValuesCacheTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EnsureTestFactions();
        EnsureTestItemTemplates();
    }

    void TearDown() override
    {
        for (auto& [player, slot] : _equippedToClear)
            player->ClearEquippedItemForTest(slot);

        _equippedToClear.clear();

        for (Item* item : _itemsToDelete)
            delete item;

        _itemsToDelete.clear();

        for (TestValuesPlayer* player : _extraPlayers)
        {
            player->GetObjectVisibilityContainer().CleanVisibilityReferences();
            player->SetGroup(nullptr);
            ObjectAccessor::RemoveObject<Player>(player);
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }

        _extraPlayers.clear();

        for (TestValuesCreature* creature : _extraCreatures)
        {
            creature->GetObjectVisibilityContainer().CleanVisibilityReferences();
            creature->RemoveAllAuras();
            delete creature;
        }

        _extraCreatures.clear();

        IntegrationTestFixture::TearDown();
    }

    TestValuesPlayer* CreatePlayerWithSession(ObjectGuid::LowType guidLow, std::string const& name, uint32 accountId,
        AccountTypes security = SEC_PLAYER, uint32 faction = BV_FACTION_ALLIANCE)
    {
        auto* session = new WorldSession(accountId, std::string(name), 0, nullptr, security,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new TestValuesPlayer(session);
        player->ForceInitValues(guidLow);
        player->SetName(name);
        player->SetFaction(faction);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();
        ObjectAccessor::AddObject<Player>(player);
        _extraPlayers.push_back(player);
        return player;
    }

    TestValuesCreature* CreateCreatureWithTemplate(ObjectGuid::LowType guidLow, uint32 entry)
    {
        auto tmpl = std::make_unique<CreatureTemplate>();
        tmpl->Entry = entry;
        tmpl->faction = BV_FACTION_HORDE;
        tmpl->minlevel = 80;
        tmpl->maxlevel = 80;
        tmpl->unit_class = CLASS_WARRIOR;
        tmpl->type = CREATURE_TYPE_BEAST;
        tmpl->DamageModifier = 1.0f;
        tmpl->BaseAttackTime = 2000;
        tmpl->RangeAttackTime = 2000;
        tmpl->BaseVariance = 1.0f;
        tmpl->RangeVariance = 1.0f;
        tmpl->ModHealth = 1.0f;

        auto* creature = new TestValuesCreature();
        creature->ForceInitValues(guidLow, entry);
        creature->SetCreatureTemplateForTest(tmpl.get());
        creature->SetTestMap(GetTestMap());
        creature->SetInWorld(true);
        creature->SetAlive(true);
        creature->SetPhase(1);
        creature->SetFaction(BV_FACTION_HORDE);
        creature->SetLevel(80);
        creature->SetMaxHealth(10000);
        creature->SetHealth(10000);
        creature->InitializeThreatManager();

        _extraTemplates.push_back(std::move(tmpl));
        _extraCreatures.push_back(creature);
        return creature;
    }

    Item* CreateAndAttachEquippedItem(TestValuesPlayer* owner, uint8 slot, ObjectGuid::LowType guidLow, uint32 entry)
    {
        auto* item = new Item();
        EXPECT_TRUE(item->Create(guidLow, entry, owner));
        owner->SetEquippedItemForTest(slot, item);
        _equippedToClear.emplace_back(owner, slot);
        _itemsToDelete.push_back(item);
        return item;
    }

    SpellInfo* CreateEmpathySpell(uint32 id)
    {
        _spells.push_back(SpellInfoBuilder()
            .WithId(id)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_EMPATHY)
            .BuildUnique());
        return _spells.back().get();
    }

private:
    static void EnsureTestFactions()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;

        auto* alliance = new FactionTemplateEntry();
        std::memset(alliance, 0, sizeof(FactionTemplateEntry));
        alliance->ID = BV_FACTION_ALLIANCE;
        alliance->faction = BV_FACTION_ALLIANCE;
        alliance->ourMask = FACTION_MASK_PLAYER | FACTION_MASK_ALLIANCE;
        alliance->friendlyMask = FACTION_MASK_ALLIANCE;
        alliance->hostileMask = FACTION_MASK_HORDE;
        sFactionTemplateStore.SetEntry(BV_FACTION_ALLIANCE, alliance);

        auto* horde = new FactionTemplateEntry();
        std::memset(horde, 0, sizeof(FactionTemplateEntry));
        horde->ID = BV_FACTION_HORDE;
        horde->faction = BV_FACTION_HORDE;
        horde->ourMask = FACTION_MASK_PLAYER | FACTION_MASK_HORDE;
        horde->friendlyMask = FACTION_MASK_HORDE;
        horde->hostileMask = FACTION_MASK_ALLIANCE;
        sFactionTemplateStore.SetEntry(BV_FACTION_HORDE, horde);
    }

    static void EnsureTestItemTemplates()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;

        auto* store = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        static ItemTemplate helm = []()
        {
            ItemTemplate t{};
            t.ItemId = BV_TEST_HELM_ENTRY;
            t.Class = ITEM_CLASS_ARMOR;
            t.SubClass = ITEM_SUBCLASS_ARMOR_PLATE;
            t.InventoryType = INVTYPE_HEAD;
            t.Quality = ITEM_QUALITY_RARE;
            t.Stackable = 1;
            t.AllowableClass = -1;
            t.AllowableRace = -1;
            return t;
        }();
        static ItemTemplate weapon = []()
        {
            ItemTemplate t{};
            t.ItemId = BV_TEST_WEAPON_ENTRY;
            t.Class = ITEM_CLASS_WEAPON;
            t.SubClass = ITEM_SUBCLASS_WEAPON_SWORD;
            t.InventoryType = INVTYPE_WEAPONMAINHAND;
            t.Quality = ITEM_QUALITY_RARE;
            t.Stackable = 1;
            t.AllowableClass = -1;
            t.AllowableRace = -1;
            return t;
        }();

        if (store->size() <= BV_TEST_WEAPON_ENTRY)
            store->resize(BV_TEST_WEAPON_ENTRY + 1, nullptr);

        (*store)[BV_TEST_HELM_ENTRY] = &helm;
        (*store)[BV_TEST_WEAPON_ENTRY] = &weapon;
    }

    std::vector<TestValuesPlayer*> _extraPlayers;
    std::vector<TestValuesCreature*> _extraCreatures;
    std::vector<std::unique_ptr<CreatureTemplate>> _extraTemplates;
    std::vector<std::unique_ptr<SpellInfo>> _spells;
    std::vector<std::pair<TestValuesPlayer*, uint8>> _equippedToClear;
    std::vector<Item*> _itemsToDelete;
};
}

TEST(UpdateFieldFlagsInvariantTest, DynamicFlagsMatchSparseBitScanAssumptions)
{
    for (uint16 index = 0; index < PLAYER_END; ++index)
    {
        bool const hasDynamic = (UnitUpdateFieldFlags[index] & UF_FLAG_DYNAMIC) != 0;
        bool const expected = (index == UNIT_DYNAMIC_FLAGS || index == UNIT_NPC_FLAGS);
        EXPECT_EQ(hasDynamic, expected) << "Unexpected UF_FLAG_DYNAMIC at UnitUpdateFieldFlags[" << index << "]";
    }

    for (uint16 index = 0; index < CONTAINER_END; ++index)
        EXPECT_EQ(ItemUpdateFieldFlags[index] & UF_FLAG_DYNAMIC, 0u) << "Unexpected UF_FLAG_DYNAMIC at ItemUpdateFieldFlags[" << index << "]";

    for (uint16 index = 0; index < DYNAMICOBJECT_END; ++index)
        EXPECT_EQ(DynamicObjectUpdateFieldFlags[index] & UF_FLAG_DYNAMIC, 0u) << "Unexpected UF_FLAG_DYNAMIC at DynamicObjectUpdateFieldFlags[" << index << "]";
}

TEST_F(UnitBuildValuesCacheTest, SparseBitScanMatchesLinearReferenceAcrossObservers)
{
    TestValuesPlayer* subject = CreatePlayerWithSession(9601, "Subject", 9601, SEC_PLAYER, BV_FACTION_ALLIANCE);
    TestValuesPlayer* partyMate = CreatePlayerWithSession(9602, "PartyMate", 9602, SEC_PLAYER, BV_FACTION_ALLIANCE);
    TestValuesPlayer* friendly = CreatePlayerWithSession(9603, "Friendly", 9603, SEC_PLAYER, BV_FACTION_ALLIANCE);
    TestValuesPlayer* enemy = CreatePlayerWithSession(9604, "Enemy", 9604, SEC_PLAYER, BV_FACTION_HORDE);
    TestValuesPlayer* gm = CreatePlayerWithSession(9605, "GameMaster", 9605, SEC_GAMEMASTER, BV_FACTION_ALLIANCE);
    gm->SetGameMaster(true);

    Group group;
    subject->SetGroup(&group, 0);
    partyMate->SetGroup(&group, 0);

    subject->ClearUpdateMask(false);

    // Populate a sparse set spanning low Unit fields, float-to-int fields, dynamic fields, party fields, and high Player fields (> 1000).
    subject->SetUInt32Value(UNIT_FIELD_HEALTH, 12345);
    subject->SetFloatValue(UNIT_FIELD_BASEATTACKTIME, 1850.0f);
    subject->SetFloatValue(UNIT_FIELD_POSSTAT0, 42.0f);
    subject->SetFloatValue(UNIT_FIELD_NEGSTAT0, -15.0f);
    subject->SetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE, 25.0f);
    subject->SetUInt32Value(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    subject->SetUInt32Value(PLAYER_QUEST_LOG_1_1, 1337);
    subject->SetUInt32Value(PLAYER_VISIBLE_ITEM_1_ENTRYID, 49623);
    subject->SetUInt32Value(PLAYER_FIELD_COINAGE, 987654);
    subject->SetUInt32Value(PLAYER_FIELD_HONOR_CURRENCY, 4321);
    subject->SetUInt32Value(PLAYER_PET_SPELL_POWER, 777);

    // Verify self, party, friendly, enemy, and GM observers against linear reference.
    std::vector<TestValuesPlayer*> const viewers = { subject, partyMate, friendly, enemy, gm };
    for (TestValuesPlayer* viewer : viewers)
    {
        UpdateMask expectedMask;
        FieldMap expectedFields;
        BuildLinearReferenceMaskAndRawFields(subject, subject->GetRawValuesForTest(), subject->GetRawFloatValuesForTest(),
            subject->GetChangesMaskForTest(), subject->GetFieldNotifyFlagsForTest(), UPDATETYPE_VALUES, viewer,
            expectedMask, expectedFields);

        FieldMap actualFields = BuildAndReadValuesFields(subject, viewer);
        ASSERT_EQ(actualFields.size(), expectedFields.size()) << "Viewer " << viewer->GetName();

        for (auto const& [idx, expectedVal] : expectedFields)
        {
            ASSERT_TRUE(actualFields.contains(idx)) << "Missing field " << idx << " for viewer " << viewer->GetName();
            if (idx == UNIT_FIELD_FLAGS && viewer == gm)
            {
                EXPECT_EQ(actualFields.at(idx), expectedVal & ~UNIT_FLAG_NOT_SELECTABLE);
                continue;
            }

            if (idx == UNIT_DYNAMIC_FLAGS || idx == UNIT_NPC_FLAGS || idx == UNIT_FIELD_AURASTATE)
                continue;

            EXPECT_EQ(actualFields.at(idx), expectedVal) << "Mismatch at field " << idx << " for viewer " << viewer->GetName();
        }
    }

    // Also verify PER_CASTER_AURA_STATE_MASK forces UNIT_FIELD_AURASTATE even when not dirty in _changesMask.
    subject->ClearUpdateMask(false);
    subject->SetFlag(UNIT_FIELD_AURASTATE, PER_CASTER_AURA_STATE_MASK);
    subject->ClearUpdateMask(false);
    FieldMap auraStateFields = BuildAndReadValuesFields(subject, friendly);
    EXPECT_TRUE(auraStateFields.contains(UNIT_FIELD_AURASTATE));
    EXPECT_TRUE(auraStateFields.contains(UNIT_DYNAMIC_FLAGS));
    EXPECT_TRUE(auraStateFields.contains(UNIT_NPC_FLAGS));
    EXPECT_EQ(auraStateFields.size(), 3u);

    // Also verify Empathy (UF_FLAG_SPECIAL_INFO) fallback path includes special-info fields.
    TestValuesCreature* beast = CreateCreatureWithTemplate(9620, 9620);
    beast->SetFloatValue(UNIT_FIELD_MINDAMAGE, 50.0f);
    beast->SetFloatValue(UNIT_FIELD_MAXDAMAGE, 100.0f);
    beast->SetDynamicFlag(UNIT_DYNFLAG_SPECIALINFO);
    SpellInfo* empathySpell = CreateEmpathySpell(BV_EMPATHY_SPELL);
    ASSERT_NE(friendly->AddAura(empathySpell, MAX_EFFECT_MASK, beast), nullptr);
    beast->ClearUpdateMask(false);

    FieldMap empathyFields = BuildAndReadValuesFields(beast, friendly);
    EXPECT_TRUE(empathyFields.contains(UNIT_FIELD_MINDAMAGE));
    EXPECT_TRUE(empathyFields.contains(UNIT_FIELD_MAXDAMAGE));
    EXPECT_TRUE(empathyFields.contains(UNIT_FIELD_RESISTANCES));

    FieldMap nonEmpathyFields = BuildAndReadValuesFields(beast, enemy);
    EXPECT_FALSE(nonEmpathyFields.contains(UNIT_FIELD_MINDAMAGE));
    EXPECT_FALSE(nonEmpathyFields.contains(UNIT_FIELD_RESISTANCES));
}

TEST_F(UnitBuildValuesCacheTest, ValuesUpdateCacheSkipsPrivateOwnerSingleObserverAndClearsAfterBuildUpdate)
{
    TestValuesPlayer* subject = CreatePlayerWithSession(9631, "CacheSubject", 9631);
    TestValuesPlayer* obs1 = CreatePlayerWithSession(9632, "Observer1", 9632);
    TestValuesPlayer* obs2 = CreatePlayerWithSession(9633, "Observer2", 9633);
    TestValuesPlayer* obs3 = CreatePlayerWithSession(9634, "Observer3", 9634);

    EXPECT_FALSE(sScriptMgr->HasEnabledShouldTrackValuesUpdatePosByIndex());
    EXPECT_FALSE(sScriptMgr->HasEnabledOnPatchValuesUpdate());

    ScopedValuesUpdateUnitScript hook(true, true);
    hook.TrackedIndex = PLAYER_VISIBLE_ITEM_1_ENTRYID;
    hook.PatchOnlyTarget = obs2;
    hook.PatchedValue = 77777;

    EXPECT_TRUE(sScriptMgr->HasEnabledShouldTrackValuesUpdatePosByIndex());
    EXPECT_TRUE(sScriptMgr->HasEnabledOnPatchValuesUpdate());

    subject->ClearUpdateMask(false);
    subject->SetUInt32Value(PLAYER_VISIBLE_ITEM_1_ENTRYID, 11111);

    // 1. Self update (UF_FLAG_PRIVATE) must never populate or reuse _valuesUpdateCache even with >= 2 visible players.
    obs1->GetObjectVisibilityContainer().LinkWorldObjectVisibility(subject);
    obs2->GetObjectVisibilityContainer().LinkWorldObjectVisibility(subject);

    BuildAndReadValuesFields(subject, subject);
    uint32 const afterFirstSelf = hook.TrackCallCount;
    EXPECT_GT(afterFirstSelf, 0u);

    BuildAndReadValuesFields(subject, subject);
    EXPECT_EQ(hook.TrackCallCount, afterFirstSelf * 2u);

    // 2. Single-observer update (visiblePlayers.size() == 1) must skip _valuesUpdateCache.
    obs2->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(subject);
    hook.TrackCallCount = 0;

    BuildAndReadValuesFields(subject, obs1);
    uint32 const afterFirstSingle = hook.TrackCallCount;
    EXPECT_GT(afterFirstSingle, 0u);

    BuildAndReadValuesFields(subject, obs1);
    EXPECT_EQ(hook.TrackCallCount, afterFirstSingle * 2u);

    // 3. Owner update (UF_FLAG_OWNER) on a creature with >= 2 visible players must skip _valuesUpdateCache.
    TestValuesCreature* pet = CreateCreatureWithTemplate(9639, 9639);
    pet->SetOwnerGUID(obs1->GetGUID());
    obs1->GetObjectVisibilityContainer().LinkWorldObjectVisibility(pet);
    obs2->GetObjectVisibilityContainer().LinkWorldObjectVisibility(pet);
    pet->ClearUpdateMask(false);
    pet->SetUInt32Value(UNIT_FIELD_HEALTH, 5555);
    hook.TrackCallCount = 0;

    BuildAndReadValuesFields(pet, obs1);
    uint32 const afterFirstOwner = hook.TrackCallCount;
    EXPECT_GT(afterFirstOwner, 0u);

    BuildAndReadValuesFields(pet, obs1);
    EXPECT_EQ(hook.TrackCallCount, afterFirstOwner * 2u);

    // 4. Multi-observer Unit::BuildUpdate reuses cache for obs2/obs3, patches obs2 without corrupting obs3,
    //    and clears _valuesUpdateCache cleanly when BuildUpdate finishes.
    obs2->GetObjectVisibilityContainer().LinkWorldObjectVisibility(subject);
    obs3->GetObjectVisibilityContainer().LinkWorldObjectVisibility(subject);

    hook.TrackCallCount = 0;
    hook.PatchCallCount = 0;
    hook.PatchedWriteCount = 0;

    UpdateDataMapType dataMap;
    subject->BuildUpdate(dataMap);

    // Self (uncached) + 1st visible observer (cache miss) = 2 full builds; obs2 & obs3 hit cache (0 track calls).
    // Verify each observer got the exact expected item entry (obs2 patched to 77777, obs1 & obs3 remain 11111).
    ASSERT_TRUE(dataMap.contains(subject));
    ASSERT_TRUE(dataMap.contains(obs1));
    ASSERT_TRUE(dataMap.contains(obs2));
    ASSERT_TRUE(dataMap.contains(obs3));

    EXPECT_EQ(hook.PatchCallCount, 4u);
    EXPECT_EQ(hook.PatchedWriteCount, 1u);

    auto readFromMap = [&](Player* viewer) -> FieldMap
    {
        WorldPacket pkt;
        EXPECT_TRUE(dataMap.at(viewer).BuildPacket(pkt));
        return ParseSingleUpdateBlock(pkt, subject->GetGUID(), static_cast<uint8>(UPDATETYPE_VALUES));
    };

    EXPECT_EQ(readFromMap(obs1).at(PLAYER_VISIBLE_ITEM_1_ENTRYID), 11111u);
    EXPECT_EQ(readFromMap(obs2).at(PLAYER_VISIBLE_ITEM_1_ENTRYID), 77777u);
    EXPECT_EQ(readFromMap(obs3).at(PLAYER_VISIBLE_ITEM_1_ENTRYID), 11111u);

    // Track calls: 1 field (PLAYER_VISIBLE_ITEM_1_ENTRYID) for self + 1 for first visible observer = 2 total.
    EXPECT_EQ(hook.TrackCallCount, 2u);

    // After BuildUpdate(), _valuesUpdateCache must be empty: re-setting a field and building for obs1 must miss cache.
    subject->SetUInt32Value(PLAYER_VISIBLE_ITEM_1_ENTRYID, 22222);
    hook.TrackCallCount = 0;
    FieldMap postUpdate = BuildAndReadValuesFields(subject, obs1);
    EXPECT_EQ(hook.TrackCallCount, 1u);
    EXPECT_EQ(postUpdate.at(PLAYER_VISIBLE_ITEM_1_ENTRYID), 22222u);
}

TEST_F(UnitBuildValuesCacheTest, DestroyForPlayerSendsEquippedItemsOnlyToSelf)
{
    TestValuesPlayer* owner = CreatePlayerWithSession(9641, "EquippedOwner", 9641);
    TestValuesPlayer* observer = CreatePlayerWithSession(9642, "OtherObserver", 9642);

    Item* helm = CreateAndAttachEquippedItem(owner, EQUIPMENT_SLOT_HEAD, 96401, BV_TEST_HELM_ENTRY);
    Item* weapon = CreateAndAttachEquippedItem(owner, EQUIPMENT_SLOT_MAINHAND, 96402, BV_TEST_WEAPON_ENTRY);

    ScopedDestroyPacketCapture capture(observer->GetSession());

    // Despawning owner for another player must send ONLY the player's own SMSG_DESTROY_OBJECT (0 item packets).
    owner->DestroyForPlayer(observer);

    ASSERT_EQ(capture.DestroyedGuids.size(), 1u);
    EXPECT_EQ(capture.DestroyedGuids[0], owner->GetGUID());

    // Despawning owner for self must send the player's GUID plus both equipped items.
    capture.Clear();
    capture.SetSession(owner->GetSession());
    owner->DestroyForPlayer(owner);

    ASSERT_EQ(capture.DestroyedGuids.size(), 3u);
    EXPECT_EQ(capture.DestroyedGuids[0], owner->GetGUID());
    EXPECT_EQ(capture.DestroyedGuids[1], helm->GetGUID());
    EXPECT_EQ(capture.DestroyedGuids[2], weapon->GetGUID());
}

TEST_F(UnitBuildValuesCacheTest, HooklessMultiObserverCacheHitAndItemSparseBuildValuesParity)
{
    TestValuesPlayer* subject = CreatePlayerWithSession(9651, "HooklessSubject", 9651);
    TestValuesPlayer* obs1 = CreatePlayerWithSession(9652, "HooklessObs1", 9652);
    TestValuesPlayer* obs2 = CreatePlayerWithSession(9653, "HooklessObs2", 9653, SEC_GAMEMASTER);
    obs2->SetGameMaster(true);

    ASSERT_FALSE(sScriptMgr->HasEnabledShouldTrackValuesUpdatePosByIndex());
    ASSERT_FALSE(sScriptMgr->HasEnabledOnPatchValuesUpdate());

    obs1->GetObjectVisibilityContainer().LinkWorldObjectVisibility(subject);
    obs2->GetObjectVisibilityContainer().LinkWorldObjectVisibility(subject);

    subject->ClearUpdateMask(false);
    subject->SetUInt32Value(UNIT_FIELD_HEALTH, 8888);
    subject->SetUInt32Value(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    subject->SetUInt32Value(PLAYER_VISIBLE_ITEM_1_ENTRYID, 50001);

    UpdateDataMapType dataMap;
    subject->BuildUpdate(dataMap);

    WorldPacket pkt1;
    WorldPacket pkt2;
    ASSERT_TRUE(dataMap.at(obs1).BuildPacket(pkt1));
    ASSERT_TRUE(dataMap.at(obs2).BuildPacket(pkt2));

    FieldMap fields1 = ParseSingleUpdateBlock(pkt1, subject->GetGUID(), static_cast<uint8>(UPDATETYPE_VALUES));
    FieldMap fields2 = ParseSingleUpdateBlock(pkt2, subject->GetGUID(), static_cast<uint8>(UPDATETYPE_VALUES));

    EXPECT_EQ(fields1.at(UNIT_FIELD_HEALTH), 8888u);
    EXPECT_EQ(fields2.at(UNIT_FIELD_HEALTH), 8888u);
    EXPECT_EQ(fields1.at(PLAYER_VISIBLE_ITEM_1_ENTRYID), 50001u);
    EXPECT_EQ(fields2.at(PLAYER_VISIBLE_ITEM_1_ENTRYID), 50001u);
    // Cache hit must still apply per-target GM flag stripping without mutating the cached buffer.
    EXPECT_NE(fields1.at(UNIT_FIELD_FLAGS) & UNIT_FLAG_NOT_SELECTABLE, 0u);
    EXPECT_EQ(fields2.at(UNIT_FIELD_FLAGS) & UNIT_FLAG_NOT_SELECTABLE, 0u);

    // Item::BuildValuesUpdate sparse bit-scan path (Object::BuildValuesUpdate) parity.
    Item* item = CreateAndAttachEquippedItem(subject, EQUIPMENT_SLOT_HEAD, 96501, BV_TEST_HELM_ENTRY);
    item->ClearUpdateMask(false);
    item->SetUInt32Value(ITEM_FIELD_STACK_COUNT, 5);
    item->SetUInt32Value(ITEM_FIELD_DURABILITY, 45);
    item->SetUInt32Value(ITEM_FIELD_CREATE_PLAYED_TIME, 123456);

    UpdateData itemData;
    item->BuildValuesUpdateBlockForPlayer(&itemData, subject);
    WorldPacket itemPkt;
    ASSERT_TRUE(itemData.BuildPacket(itemPkt));
    FieldMap itemFields = ParseSingleUpdateBlock(itemPkt, item->GetGUID(), static_cast<uint8>(UPDATETYPE_VALUES));

    EXPECT_EQ(itemFields.size(), 3u);
    EXPECT_EQ(itemFields.at(ITEM_FIELD_STACK_COUNT), 5u);
    EXPECT_EQ(itemFields.at(ITEM_FIELD_DURABILITY), 45u);
    EXPECT_EQ(itemFields.at(ITEM_FIELD_CREATE_PLAYED_TIME), 123456u);

    // Non-owner sees only UF_FLAG_PUBLIC item fields, not UF_FLAG_OWNER/UF_FLAG_ITEM_OWNER fields.
    UpdateData otherItemData;
    item->BuildValuesUpdateBlockForPlayer(&otherItemData, obs1);
    WorldPacket otherItemPkt;
    ASSERT_TRUE(otherItemData.BuildPacket(otherItemPkt));
    FieldMap otherItemFields = ParseSingleUpdateBlock(otherItemPkt, item->GetGUID(), static_cast<uint8>(UPDATETYPE_VALUES));

    EXPECT_EQ(otherItemFields.size(), 1u);
    EXPECT_EQ(otherItemFields.at(ITEM_FIELD_CREATE_PLAYED_TIME), 123456u);
}
