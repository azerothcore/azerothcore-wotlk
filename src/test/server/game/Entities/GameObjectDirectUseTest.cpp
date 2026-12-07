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

#include "DBCStores.h"
#include "GameObject.h"
#include "IntegrationTestFixture.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/AllGameObjectScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <cstring>
#include <iterator>
#include <vector>

namespace
{
constexpr uint32 TEST_KEY_ITEM_ID = 900401;
constexpr uint32 TEST_SPELL_KEY_ITEM_ID = 900402;
constexpr uint32 TEST_OPEN_LOCK_SPELL_ID = 90410;

constexpr uint32 TEST_LOCK_KEY_AND_SKILL = 90401;
constexpr uint32 TEST_LOCK_SKILL_ONLY = 90402;
constexpr uint32 TEST_LOCK_SPELL_ONLY = 90403;
constexpr uint32 TEST_LOCK_EMPTY = 90404;
constexpr uint32 TEST_LOCK_KEY_ONLY = 90405;
constexpr uint32 TEST_LOCK_SPELL_KEY = 90406;

class DirectUseCaptureScript : public AllGameObjectScript
{
public:
    DirectUseCaptureScript() : AllGameObjectScript("DirectUseCaptureScript") { }

    [[nodiscard]] bool CanGameObjectGossipHello(Player* /*player*/, GameObject* go) override
    {
        if (!Capturing || go != Target)
            return false;

        ++UseCount;
        return true;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new DirectUseCaptureScript();
    }

    static void Arm(GameObject* target)
    {
        Target = target;
        UseCount = 0;
        Capturing = true;
    }

    static void Disarm()
    {
        Capturing = false;
        Target = nullptr;
    }

    inline static DirectUseCaptureScript* Instance = nullptr;
    inline static GameObject* Target = nullptr;
    inline static bool Capturing = false;
    inline static uint32 UseCount = 0;
};

class TestGameObject : public GameObject
{
public:
    void Init(ObjectGuid::LowType guidLow, GameObjectTemplate const* goInfo, Map* map, uint32 faction = 0)
    {
        Object::_Create(guidLow, goInfo->entry, HighGuid::GameObject);
        m_goInfo = goInfo;
        SetMap(map);
        Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        SetPhaseMask(1, false);
        SetGoType(GameobjectTypes(goInfo->type));
        SetGoState(GO_STATE_READY);
        SetUInt32Value(GAMEOBJECT_FACTION, faction);
        SetSpawnedByDefault(true);
        m_respawnTime = 0;
        m_respawnDelayTime = 0;
        Object::AddToWorld();
    }

    void Cleanup()
    {
        if (IsInWorld())
            Object::RemoveFromWorld();
    }

    void SetLootRecipientForTest(ObjectGuid guid) { m_lootRecipient = guid; }
};

LockEntry* MakeLockEntry(uint32 id)
{
    auto* entry = new LockEntry();
    std::memset(entry, 0, sizeof(LockEntry));
    entry->ID = id;
    return entry;
}

class GameObjectDirectUseTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        DirectUseCaptureScript::EnsureRegistered();
        EnsureLocks();

        _keyItemTemplate = ItemTemplate{};
        _keyItemTemplate.ItemId = TEST_KEY_ITEM_ID;
        _keyItemTemplate.Class = ITEM_CLASS_MISC;
        _keyItemTemplate.InventoryType = INVTYPE_NON_EQUIP;
        _keyItemTemplate.Quality = ITEM_QUALITY_NORMAL;
        _keyItemTemplate.Stackable = 1;
        _keyItemTemplate.AllowableClass = -1;
        _keyItemTemplate.AllowableRace = -1;

        _spellKeyItemTemplate = _keyItemTemplate;
        _spellKeyItemTemplate.ItemId = TEST_SPELL_KEY_ITEM_ID;
        _spellKeyItemTemplate.Spells[0].SpellId = TEST_OPEN_LOCK_SPELL_ID;
        _spellKeyItemTemplate.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_SPELL_KEY_ITEM_ID)
            templates->resize(TEST_SPELL_KEY_ITEM_ID + 1);

        (*templates)[TEST_KEY_ITEM_ID] = &_keyItemTemplate;
        (*templates)[TEST_SPELL_KEY_ITEM_ID] = &_spellKeyItemTemplate;

        User = CreateTestPlayer(9501, "GoUser");
        User->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        User->SetPhaseMask(1, false);
        User->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(User);
    }

    void TearDown() override
    {
        DirectUseCaptureScript::Disarm();

        for (TestPlayer* extra : _registeredPlayers)
            ObjectAccessor::RemoveObject<Player>(extra);
        _registeredPlayers.clear();

        ObjectAccessor::RemoveObject<Player>(User);

        for (TestGameObject* go : _spawnedObjects)
        {
            GetTestMap()->GetObjectsStore().Remove<GameObject>(go->GetGUID());
            go->Cleanup();
            delete go;
        }
        _spawnedObjects.clear();

        for (GameObjectTemplate* tmpl : _ownedTemplates)
            delete tmpl;
        _ownedTemplates.clear();

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_KEY_ITEM_ID] = nullptr;
        (*templates)[TEST_SPELL_KEY_ITEM_ID] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    TestGameObject* SpawnObject(GameobjectTypes type, uint32 lockId = 0, uint32 faction = 0, uint32 flags = 0)
    {
        auto* tmpl = new GameObjectTemplate();
        tmpl->entry = 900500 + uint32(_ownedTemplates.size());
        tmpl->type = type;
        tmpl->displayId = 0;
        std::fill(std::begin(tmpl->raw.data), std::end(tmpl->raw.data), 0u);
        switch (type)
        {
            case GAMEOBJECT_TYPE_DOOR:
                tmpl->door.lockId = lockId;
                break;
            case GAMEOBJECT_TYPE_BUTTON:
                tmpl->button.lockId = lockId;
                break;
            case GAMEOBJECT_TYPE_QUESTGIVER:
                tmpl->questgiver.lockId = lockId;
                break;
            case GAMEOBJECT_TYPE_CHEST:
                tmpl->chest.lockId = lockId;
                break;
            case GAMEOBJECT_TYPE_TRAP:
                tmpl->trap.lockId = lockId;
                break;
            case GAMEOBJECT_TYPE_GOOBER:
                tmpl->goober.lockId = lockId;
                break;
            case GAMEOBJECT_TYPE_FLAGSTAND:
                tmpl->flagstand.lockId = lockId;
                break;
            case GAMEOBJECT_TYPE_FISHINGHOLE:
                tmpl->fishinghole.lockId = lockId;
                break;
            default:
                break;
        }
        _ownedTemplates.push_back(tmpl);

        auto* go = new TestGameObject();
        go->Init(9500 + uint32(_spawnedObjects.size()) + 1, tmpl, GetTestMap(), faction);
        if (flags)
            go->SetGameObjectFlag(GameObjectFlags(flags));

        GetTestMap()->GetObjectsStore().Insert<GameObject>(go->GetGUID(), go);
        _spawnedObjects.push_back(go);
        return go;
    }

    uint32 SendDirectUse(TestPlayer* player, GameObject* go)
    {
        DirectUseCaptureScript::Arm(go);

        WorldPacket packet(CMSG_GAMEOBJ_USE, 8);
        packet << go->GetGUID();
        player->GetSession()->HandleGameObjectUseOpcode(packet);

        uint32 count = DirectUseCaptureScript::UseCount;
        DirectUseCaptureScript::Disarm();
        return count;
    }

    void GiveKeyItem(TestPlayer* player, uint32 itemId = TEST_KEY_ITEM_ID)
    {
        ItemPosCountVec dest;
        ASSERT_EQ(player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1), EQUIP_ERR_OK);
        ASSERT_NE(player->StoreNewItem(dest, itemId, true), nullptr);
    }

    TestPlayer* CreateRegisteredPlayer(ObjectGuid::LowType guidLow, std::string const& name, uint32 faction)
    {
        TestPlayer* p = CreateTestPlayer(guidLow, name);
        p->SetFaction(faction);
        p->SetPhaseMask(1, false);
        p->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(p);
        _registeredPlayers.push_back(p);
        return p;
    }

    TestPlayer* User = nullptr;

private:
    static void EnsureLocks()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;

        auto* openLockSpell = new SpellEntry{};
        openLockSpell->Id = TEST_OPEN_LOCK_SPELL_ID;
        openLockSpell->Effect[0] = SPELL_EFFECT_OPEN_LOCK;
        sSpellStore.SetEntry(TEST_OPEN_LOCK_SPELL_ID, openLockSpell);

        LockEntry* keyAndSkill = MakeLockEntry(TEST_LOCK_KEY_AND_SKILL);
        keyAndSkill->Type[0] = LOCK_KEY_ITEM;
        keyAndSkill->Index[0] = TEST_KEY_ITEM_ID;
        keyAndSkill->Type[1] = LOCK_KEY_SKILL;
        keyAndSkill->Index[1] = LOCKTYPE_PICKLOCK;
        keyAndSkill->Skill[1] = 175;
        sLockStore.SetEntry(TEST_LOCK_KEY_AND_SKILL, keyAndSkill);

        LockEntry* skillOnly = MakeLockEntry(TEST_LOCK_SKILL_ONLY);
        skillOnly->Type[0] = LOCK_KEY_SKILL;
        skillOnly->Index[0] = LOCKTYPE_SLOW_OPEN;
        sLockStore.SetEntry(TEST_LOCK_SKILL_ONLY, skillOnly);

        LockEntry* spellOnly = MakeLockEntry(TEST_LOCK_SPELL_ONLY);
        spellOnly->Type[0] = LOCK_KEY_SPELL;
        spellOnly->Index[0] = 1843;
        sLockStore.SetEntry(TEST_LOCK_SPELL_ONLY, spellOnly);

        LockEntry* emptyLock = MakeLockEntry(TEST_LOCK_EMPTY);
        sLockStore.SetEntry(TEST_LOCK_EMPTY, emptyLock);

        LockEntry* keyOnly = MakeLockEntry(TEST_LOCK_KEY_ONLY);
        keyOnly->Type[0] = LOCK_KEY_ITEM;
        keyOnly->Index[0] = TEST_KEY_ITEM_ID;
        sLockStore.SetEntry(TEST_LOCK_KEY_ONLY, keyOnly);

        LockEntry* spellKey = MakeLockEntry(TEST_LOCK_SPELL_KEY);
        spellKey->Type[0] = LOCK_KEY_ITEM;
        spellKey->Index[0] = TEST_SPELL_KEY_ITEM_ID;
        sLockStore.SetEntry(TEST_LOCK_SPELL_KEY, spellKey);
    }

    ItemTemplate _keyItemTemplate{};
    ItemTemplate _spellKeyItemTemplate{};
    std::size_t _oldTemplateSize = 0;
    std::vector<TestPlayer*> _registeredPlayers;
    std::vector<GameObjectTemplate*> _ownedTemplates;
    std::vector<TestGameObject*> _spawnedObjects;
};
}

TEST_F(GameObjectDirectUseTest, UnlockedNeutralDoorIsAllowed)
{
    TestGameObject* door = SpawnObject(GAMEOBJECT_TYPE_DOOR);
    EXPECT_EQ(SendDirectUse(User, door), 1u);
}

TEST_F(GameObjectDirectUseTest, LockedDoorWithoutKeyIsRefused)
{
    TestGameObject* door = SpawnObject(GAMEOBJECT_TYPE_DOOR, TEST_LOCK_KEY_AND_SKILL, 0, GO_FLAG_LOCKED);
    EXPECT_EQ(SendDirectUse(User, door), 0u);
}

TEST_F(GameObjectDirectUseTest, LockedDoorWithKeyItemIsAllowed)
{
    GiveKeyItem(User);
    TestGameObject* door = SpawnObject(GAMEOBJECT_TYPE_DOOR, TEST_LOCK_KEY_AND_SKILL, 0, GO_FLAG_LOCKED);
    EXPECT_EQ(SendDirectUse(User, door), 1u);
}

TEST_F(GameObjectDirectUseTest, SkillLockedFlagStandIsRefused)
{
    TestGameObject* flagStand = SpawnObject(GAMEOBJECT_TYPE_FLAGSTAND, TEST_LOCK_SKILL_ONLY);
    EXPECT_EQ(SendDirectUse(User, flagStand), 0u);
}

TEST_F(GameObjectDirectUseTest, SpellLockedObjectIsRefused)
{
    TestGameObject* goober = SpawnObject(GAMEOBJECT_TYPE_GOOBER, TEST_LOCK_SPELL_ONLY);
    EXPECT_EQ(SendDirectUse(User, goober), 0u);
}

TEST_F(GameObjectDirectUseTest, EmptyLockNeutralDoorIsAllowed)
{
    TestGameObject* door = SpawnObject(GAMEOBJECT_TYPE_DOOR, TEST_LOCK_EMPTY);
    EXPECT_EQ(SendDirectUse(User, door), 1u);
}

TEST_F(GameObjectDirectUseTest, HostileFactionDoorIsRefused)
{
    TestGameObject* door = SpawnObject(GAMEOBJECT_TYPE_DOOR, TEST_LOCK_EMPTY, TEST_FACTION_HOSTILE_TO_ALL);
    EXPECT_EQ(SendDirectUse(User, door), 0u);
}

TEST_F(GameObjectDirectUseTest, InUseFlagIsRefused)
{
    TestGameObject* button = SpawnObject(GAMEOBJECT_TYPE_BUTTON, 0, 0, GO_FLAG_IN_USE);
    EXPECT_EQ(SendDirectUse(User, button), 0u);
}

TEST_F(GameObjectDirectUseTest, InteractCondWithoutQuestActivationIsRefused)
{
    TestGameObject* goober = SpawnObject(GAMEOBJECT_TYPE_GOOBER, 0, 0, GO_FLAG_INTERACT_COND);
    EXPECT_EQ(SendDirectUse(User, goober), 0u);
}

TEST_F(GameObjectDirectUseTest, InteractCondGooberAllowedForGM)
{
    TestPlayer* gm = CreateTestPlayer(9502, "GoGM", SEC_GAMEMASTER);
    gm->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
    gm->SetPhaseMask(1, false);
    gm->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    gm->SetGameMaster(true);

    TestGameObject* goober = SpawnObject(GAMEOBJECT_TYPE_GOOBER, 0, 0, GO_FLAG_INTERACT_COND);
    EXPECT_EQ(SendDirectUse(gm, goober), 1u);
}

TEST_F(GameObjectDirectUseTest, InteractCondDoorRefusedEvenForGM)
{
    TestPlayer* gm = CreateTestPlayer(9503, "GoGMDoor", SEC_GAMEMASTER);
    gm->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
    gm->SetPhaseMask(1, false);
    gm->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    gm->SetGameMaster(true);

    TestGameObject* door = SpawnObject(GAMEOBJECT_TYPE_DOOR, 0, 0, GO_FLAG_INTERACT_COND);
    EXPECT_EQ(SendDirectUse(gm, door), 0u);
}

TEST_F(GameObjectDirectUseTest, FishingHoleDirectUseIsRefused)
{
    TestGameObject* pool = SpawnObject(GAMEOBJECT_TYPE_FISHINGHOLE);
    EXPECT_EQ(SendDirectUse(User, pool), 0u);
}

TEST_F(GameObjectDirectUseTest, FishingHoleInternalUseStillWorks)
{
    TestGameObject* pool = SpawnObject(GAMEOBJECT_TYPE_FISHINGHOLE);
    DirectUseCaptureScript::Arm(pool);
    pool->Use(User);
    uint32 count = DirectUseCaptureScript::UseCount;
    DirectUseCaptureScript::Disarm();

    EXPECT_EQ(count, 1u);
}

TEST_F(GameObjectDirectUseTest, UnlockedTrapDirectUseIsRefused)
{
    TestGameObject* buff = SpawnObject(GAMEOBJECT_TYPE_TRAP);
    EXPECT_EQ(SendDirectUse(User, buff), 0u);
}

TEST_F(GameObjectDirectUseTest, NonHostileLockedTrapDirectUseIsRefused)
{
    TestGameObject* trap = SpawnObject(GAMEOBJECT_TYPE_TRAP, TEST_LOCK_EMPTY);
    EXPECT_EQ(SendDirectUse(User, trap), 0u);
}

TEST_F(GameObjectDirectUseTest, HostileTrapWithEmptyLockIsAllowed)
{
    TestGameObject* trap = SpawnObject(GAMEOBJECT_TYPE_TRAP, TEST_LOCK_EMPTY, TEST_FACTION_HOSTILE_TO_ALL);
    EXPECT_EQ(SendDirectUse(User, trap), 1u);
}

TEST_F(GameObjectDirectUseTest, HostileTrapWithKeyLockRequiresKey)
{
    TestGameObject* trap = SpawnObject(GAMEOBJECT_TYPE_TRAP, TEST_LOCK_KEY_ONLY, TEST_FACTION_HOSTILE_TO_ALL);
    EXPECT_EQ(SendDirectUse(User, trap), 0u);

    GiveKeyItem(User);
    EXPECT_EQ(SendDirectUse(User, trap), 1u);
}

TEST_F(GameObjectDirectUseTest, HostileTrapWithSkillLockIsRefused)
{
    TestGameObject* trap = SpawnObject(GAMEOBJECT_TYPE_TRAP, TEST_LOCK_SKILL_ONLY, TEST_FACTION_HOSTILE_TO_ALL);
    EXPECT_EQ(SendDirectUse(User, trap), 0u);
}

TEST_F(GameObjectDirectUseTest, TrapInternalUseStillWorks)
{
    TestGameObject* buff = SpawnObject(GAMEOBJECT_TYPE_TRAP);
    DirectUseCaptureScript::Arm(buff);
    buff->Use(User);
    uint32 count = DirectUseCaptureScript::UseCount;
    DirectUseCaptureScript::Disarm();

    EXPECT_EQ(count, 1u);
}

TEST_F(GameObjectDirectUseTest, NonUsableGameObjectTypesAreRefused)
{
    GameobjectTypes const refusedTypes[] =
    {
        GAMEOBJECT_TYPE_GENERIC,
        GAMEOBJECT_TYPE_SPELL_FOCUS,
        GAMEOBJECT_TYPE_TRANSPORT,
        GAMEOBJECT_TYPE_MAP_OBJECT,
        GAMEOBJECT_TYPE_MO_TRANSPORT,
        GAMEOBJECT_TYPE_DUEL_ARBITER,
        GAMEOBJECT_TYPE_DO_NOT_USE,
        GAMEOBJECT_TYPE_GUARDPOST,
        GAMEOBJECT_TYPE_DO_NOT_USE_2,
        GAMEOBJECT_TYPE_CAPTURE_POINT,
        GAMEOBJECT_TYPE_AURA_GENERATOR,
        GAMEOBJECT_TYPE_DUNGEON_DIFFICULTY,
        GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING,
        GAMEOBJECT_TYPE_TRAPDOOR
    };

    for (GameobjectTypes type : refusedTypes)
    {
        TestGameObject* go = SpawnObject(type);
        EXPECT_EQ(SendDirectUse(User, go), 0u) << "GameObject type " << uint32(type);
    }
}

TEST_F(GameObjectDirectUseTest, KeyItemWithOpenLockSpellRefusesDirectUse)
{
    GiveKeyItem(User, TEST_SPELL_KEY_ITEM_ID);
    TestGameObject* door = SpawnObject(GAMEOBJECT_TYPE_DOOR, TEST_LOCK_SPELL_KEY, 0, GO_FLAG_LOCKED);
    EXPECT_EQ(SendDirectUse(User, door), 0u);
}

TEST_F(GameObjectDirectUseTest, OwnedFactionZeroObjectUsesOwnerReaction)
{
    TestPlayer* enemyOwner = CreateRegisteredPlayer(9504, "EnemyOwner", TEST_FACTION_HOSTILE_TO_ALL);

    TestGameObject* enemyFeast = SpawnObject(GAMEOBJECT_TYPE_SPELLCASTER, 0, 0);
    enemyFeast->SetOwnerGUID(enemyOwner->GetGUID());
    EXPECT_EQ(SendDirectUse(User, enemyFeast), 0u);

    TestGameObject* ownFeast = SpawnObject(GAMEOBJECT_TYPE_SPELLCASTER, 0, 0);
    ownFeast->SetOwnerGUID(User->GetGUID());
    EXPECT_EQ(SendDirectUse(User, ownFeast), 1u);
}

TEST_F(GameObjectDirectUseTest, PlayerOwnedLockedTrapRequiresPvPOrDuel)
{
    TestPlayer* enemyOwner = CreateRegisteredPlayer(9505, "TrapOwner", TEST_FACTION_HOSTILE_TO_ALL);
    TestGameObject* trap = SpawnObject(GAMEOBJECT_TYPE_TRAP, TEST_LOCK_EMPTY, 0);
    trap->SetOwnerGUID(enemyOwner->GetGUID());

    EXPECT_EQ(SendDirectUse(User, trap), 0u);

    enemyOwner->SetPvP(true);
    EXPECT_EQ(SendDirectUse(User, trap), 1u);
}

TEST_F(GameObjectDirectUseTest, GroupLootChestRefusedForNonRecipient)
{
    TestPlayer* recipient = CreateRegisteredPlayer(9506, "ChestOwner", TEST_FACTION_HOSTILE_TO_MONSTERS);
    TestGameObject* chest = SpawnObject(GAMEOBJECT_TYPE_CHEST);
    const_cast<GameObjectTemplate*>(chest->GetGOInfo())->chest.groupLootRules = 1;
    chest->SetLootRecipientForTest(recipient->GetGUID());

    EXPECT_EQ(SendDirectUse(User, chest), 0u);
    EXPECT_EQ(SendDirectUse(recipient, chest), 1u);
}
