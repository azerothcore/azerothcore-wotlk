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
#include "GameObjectAI.h"
#include "GameObjectAIFactory.h"
#include "GossipDef.h"
#include "IntegrationTestFixture.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/AllGameObjectScript.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <cstring>
#include <iterator>
#include <vector>

namespace
{
constexpr uint32 VALIDATION_KEY_ITEM_ID = 900601;
constexpr uint32 VALIDATION_SPELL_KEY_ITEM_ID = 900602;
constexpr uint32 VALIDATION_OPEN_LOCK_SPELL_ID = 90610;
constexpr uint32 VALIDATION_SLOW_OPEN_SPELL_ID = 90611;

constexpr uint32 VALIDATION_LOCK_KEY_AND_SKILL = 90601;
constexpr uint32 VALIDATION_LOCK_SKILL_ONLY = 90602;
constexpr uint32 VALIDATION_LOCK_SPELL_ONLY = 90603;
constexpr uint32 VALIDATION_LOCK_EMPTY = 90604;
constexpr uint32 VALIDATION_LOCK_KEY_ONLY = 90605;
constexpr uint32 VALIDATION_LOCK_SPELL_KEY = 90606;
constexpr uint32 VALIDATION_LOCK_PICKLOCK_175 = 90607;

constexpr uint32 VALIDATION_GOSSIP_MENU_ID = 10389;
constexpr char const* VALIDATION_GO_AI_NAME = "ValidationGameObjectAI";

class ValidationUseCaptureScript : public AllGameObjectScript
{
public:
    ValidationUseCaptureScript() : AllGameObjectScript("ValidationUseCaptureScript") { }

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
            Instance = new ValidationUseCaptureScript();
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

    inline static ValidationUseCaptureScript* Instance = nullptr;
    inline static GameObject* Target = nullptr;
    inline static bool Capturing = false;
    inline static uint32 UseCount = 0;
};

class ValidationGossipCloseCapture : public ServerScript
{
public:
    ValidationGossipCloseCapture() : ServerScript("ValidationGossipCloseCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == SMSG_GOSSIP_COMPLETE)
            ++CloseCount;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ValidationGossipCloseCapture();
    }

    static void Arm(WorldSession* session)
    {
        Session = session;
        CloseCount = 0;
    }

    static void Disarm()
    {
        Session = nullptr;
    }

    inline static ValidationGossipCloseCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static uint32 CloseCount = 0;
};

class ValidationGameObjectAI : public GameObjectAI
{
public:
    explicit ValidationGameObjectAI(GameObject* go) : GameObjectAI(go) { }

    static int32 Permissible(GameObject const* /*go*/) { return PERMIT_BASE_NO; }

    bool GossipHello(Player* /*player*/, bool reportUse) override
    {
        if (reportUse)
        {
            ++ReportUseCount;
            return true;
        }

        return ConsumeDirectUse;
    }

    bool GossipSelect(Player* /*player*/, uint32 /*sender*/, uint32 /*action*/) override
    {
        ++GossipSelectCount;
        return true;
    }

    bool ConsumeDirectUse = true;
    uint32 ReportUseCount = 0;
    uint32 GossipSelectCount = 0;
};

void EnsureValidationGameObjectAIRegistered()
{
    static bool registered = false;
    if (registered)
        return;

    registered = true;
    (new GameObjectAIFactory<ValidationGameObjectAI>(VALIDATION_GO_AI_NAME))->RegisterSelf();
}

class ValidationTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void SetDeathStateForTest(DeathState state) { m_deathState = state; }

    void SetSpectatorFlagForTest(bool on)
    {
        if (on)
            m_ExtraFlags |= PLAYER_EXTRA_SPECTATOR_ON;
        else
            m_ExtraFlags &= ~PLAYER_EXTRA_SPECTATOR_ON;
    }

    void SetSkillForTest(uint32 skill, uint16 value)
    {
        mSkillStatus.insert_or_assign(skill, SkillStatusData(0, SKILL_UNCHANGED));
        SetUInt32Value(PLAYER_SKILL_INDEX(0), MAKE_PAIR32(skill, 0));
        SetUInt32Value(PLAYER_SKILL_VALUE_INDEX(0), MAKE_PAIR32(value, value));
        SetUInt32Value(PLAYER_SKILL_BONUS_INDEX(0), 0);
    }

    void AddSpellForTest(uint32 spellId)
    {
        auto* spell = new PlayerSpell();
        spell->State = PLAYERSPELL_UNCHANGED;
        spell->Active = true;
        spell->specMask = 1;
        m_spells[spellId] = spell;
    }
};

class ValidationTestGameObject : public GameObject
{
public:
    void Init(ObjectGuid::LowType guidLow, GameObjectTemplate const* goInfo, Map* map, uint32 faction = 0)
    {
        Object::_Create(guidLow, goInfo->entry, HighGuid::GameObject);
        SetEntry(goInfo->entry);
        m_goInfo = goInfo;
        SetMap(map);
        Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        SetPhaseMask(1, false);
        SetGoType(GameobjectTypes(goInfo->type));
        SetGoState(GO_STATE_READY);
        SetUInt32Value(GAMEOBJECT_FACTION, faction);
        SetSpawnedByDefault(true);
        m_lootState = GO_READY;
        m_respawnTime = 0;
        m_respawnDelayTime = 0;
        LastUsedScriptID = GetScriptId();
        Object::AddToWorld();
        AIM_Initialize();
    }

    void DespawnForTest()
    {
        m_respawnDelayTime = 60;
        m_respawnTime = 60;
    }

    void Cleanup()
    {
        if (IsInWorld())
            Object::RemoveFromWorld();
    }
};

LockEntry* MakeValidationLock(uint32 id)
{
    auto* entry = new LockEntry();
    std::memset(entry, 0, sizeof(LockEntry));
    entry->ID = id;
    return entry;
}

class GameObjectUseValidationTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ValidationUseCaptureScript::EnsureRegistered();
        ValidationGossipCloseCapture::EnsureRegistered();
        EnsureValidationGameObjectAIRegistered();
        EnsureDbcEntries();

        _keyItemTemplate = ItemTemplate{};
        _keyItemTemplate.ItemId = VALIDATION_KEY_ITEM_ID;
        _keyItemTemplate.Class = ITEM_CLASS_MISC;
        _keyItemTemplate.InventoryType = INVTYPE_NON_EQUIP;
        _keyItemTemplate.Quality = ITEM_QUALITY_NORMAL;
        _keyItemTemplate.Stackable = 1;
        _keyItemTemplate.AllowableClass = -1;
        _keyItemTemplate.AllowableRace = -1;

        _spellKeyItemTemplate = _keyItemTemplate;
        _spellKeyItemTemplate.ItemId = VALIDATION_SPELL_KEY_ITEM_ID;
        _spellKeyItemTemplate.Spells[0].SpellId = VALIDATION_OPEN_LOCK_SPELL_ID;
        _spellKeyItemTemplate.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= VALIDATION_SPELL_KEY_ITEM_ID)
            templates->resize(VALIDATION_SPELL_KEY_ITEM_ID + 1);

        (*templates)[VALIDATION_KEY_ITEM_ID] = &_keyItemTemplate;
        (*templates)[VALIDATION_SPELL_KEY_ITEM_ID] = &_spellKeyItemTemplate;

        User = CreateValidationPlayer(9601, "GoStateUser");
    }

    void TearDown() override
    {
        ValidationUseCaptureScript::Disarm();
        ValidationGossipCloseCapture::Disarm();

        for (ValidationTestPlayer* player : _validationPlayers)
        {
            ObjectAccessor::RemoveObject<Player>(player);
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }
        _validationPlayers.clear();

        for (ValidationTestGameObject* go : _spawnedObjects)
        {
            GetTestMap()->GetObjectsStore().Remove<GameObject>(go->GetGUID());
            go->Cleanup();
            delete go;
        }
        _spawnedObjects.clear();

        auto* goTemplates = const_cast<GameObjectTemplateContainer*>(sObjectMgr->GetGameObjectTemplates());
        for (uint32 entry : _ownedTemplateEntries)
            goTemplates->erase(entry);
        _ownedTemplateEntries.clear();

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[VALIDATION_KEY_ITEM_ID] = nullptr;
        (*templates)[VALIDATION_SPELL_KEY_ITEM_ID] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    ValidationTestPlayer* CreateValidationPlayer(ObjectGuid::LowType guidLow, std::string const& name,
        uint32 faction = TEST_FACTION_HOSTILE_TO_MONSTERS)
    {
        auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new ValidationTestPlayer(session);
        player->ForceInitValues(guidLow);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->SetFaction(faction);
        player->SetPhaseMask(1, false);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        player->AddToWorld();
        ObjectAccessor::AddObject<Player>(player);
        _validationPlayers.push_back(player);
        return player;
    }

    ValidationTestGameObject* SpawnObject(GameobjectTypes type, uint32 lockId = 0, uint32 faction = 0, uint32 flags = 0, uint32 autoCloseTime = 0)
    {
        uint32 entry = 900700 + uint32(_ownedTemplateEntries.size());
        auto* goTemplates = const_cast<GameObjectTemplateContainer*>(sObjectMgr->GetGameObjectTemplates());
        GameObjectTemplate& tmpl = (*goTemplates)[entry];
        tmpl = GameObjectTemplate{};
        tmpl.entry = entry;
        tmpl.type = type;
        tmpl.displayId = 0;
        tmpl.AIName = VALIDATION_GO_AI_NAME;
        std::fill(std::begin(tmpl.raw.data), std::end(tmpl.raw.data), 0u);
        switch (type)
        {
            case GAMEOBJECT_TYPE_DOOR:
                tmpl.door.lockId = lockId;
                tmpl.door.autoCloseTime = autoCloseTime;
                break;
            case GAMEOBJECT_TYPE_BUTTON:
                tmpl.button.lockId = lockId;
                tmpl.button.autoCloseTime = autoCloseTime;
                break;
            case GAMEOBJECT_TYPE_QUESTGIVER:
                tmpl.questgiver.lockId = lockId;
                break;
            case GAMEOBJECT_TYPE_CHEST:
                tmpl.chest.lockId = lockId;
                break;
            case GAMEOBJECT_TYPE_TRAP:
                tmpl.trap.lockId = lockId;
                break;
            case GAMEOBJECT_TYPE_GOOBER:
                tmpl.goober.lockId = lockId;
                tmpl.goober.autoCloseTime = autoCloseTime;
                break;
            case GAMEOBJECT_TYPE_FLAGSTAND:
                tmpl.flagstand.lockId = lockId;
                break;
            case GAMEOBJECT_TYPE_FISHINGHOLE:
                tmpl.fishinghole.lockId = lockId;
                break;
            default:
                break;
        }
        _ownedTemplateEntries.push_back(entry);

        auto* go = new ValidationTestGameObject();
        go->Init(9600 + uint32(_spawnedObjects.size()) + 1, &tmpl, GetTestMap(), faction);
        if (flags)
            go->SetGameObjectFlag(GameObjectFlags(flags));

        GetTestMap()->GetObjectsStore().Insert<GameObject>(go->GetGUID(), go);
        _spawnedObjects.push_back(go);
        return go;
    }

    uint32 SendDirectUse(ValidationTestPlayer* player, GameObject* go)
    {
        ValidationUseCaptureScript::Arm(go);

        WorldPacket packet(CMSG_GAMEOBJ_USE, 8);
        packet << go->GetGUID();
        player->GetSession()->HandleGameObjectUseOpcode(packet);

        uint32 count = ValidationUseCaptureScript::UseCount;
        ValidationUseCaptureScript::Disarm();
        return count;
    }

    uint32 SendReportUse(ValidationTestPlayer* player, ValidationTestGameObject* go)
    {
        auto* ai = dynamic_cast<ValidationGameObjectAI*>(go->AI());
        if (!ai)
            return 0u;

        uint32 before = ai->ReportUseCount;

        WorldPacket packet(CMSG_GAMEOBJ_REPORT_USE, 8);
        packet << go->GetGUID();
        player->GetSession()->HandleGameobjectReportUse(packet);

        return ai->ReportUseCount - before;
    }

    void PrepareGossipMenu(ValidationTestPlayer* player, ObjectGuid senderGuid)
    {
        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->GetGossipMenu().SetSenderGUID(senderGuid);
        player->PlayerTalkClass->GetGossipMenu().SetMenuId(VALIDATION_GOSSIP_MENU_ID);
        player->PlayerTalkClass->GetGossipMenu().AddMenuItem(0, GOSSIP_ICON_CHAT, "Teleport", 1, 1, "", 0);
    }

    uint32 SendGossipSelect(ValidationTestPlayer* player, ValidationTestGameObject* go, uint32& closeCount,
        uint32 menuId = VALIDATION_GOSSIP_MENU_ID)
    {
        auto* ai = dynamic_cast<ValidationGameObjectAI*>(go->AI());
        uint32 before = ai ? ai->GossipSelectCount : 0u;

        ValidationGossipCloseCapture::Arm(player->GetSession());

        WorldPacket packet(CMSG_GOSSIP_SELECT_OPTION, 16);
        packet << go->GetGUID() << menuId << uint32(0);
        player->GetSession()->HandleGossipSelectOptionOpcode(packet);

        closeCount = ValidationGossipCloseCapture::CloseCount;
        ValidationGossipCloseCapture::Disarm();
        return ai ? (ai->GossipSelectCount - before) : 0u;
    }

    void GiveKeyItem(ValidationTestPlayer* player, uint32 itemId = VALIDATION_KEY_ITEM_ID)
    {
        ItemPosCountVec dest;
        ASSERT_EQ(player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1), EQUIP_ERR_OK);
        ASSERT_NE(player->StoreNewItem(dest, itemId, true), nullptr);
    }

    ValidationTestPlayer* User = nullptr;

private:
    static void EnsureDbcEntries()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;

        auto* openLockSpell = new SpellEntry{};
        openLockSpell->Id = VALIDATION_OPEN_LOCK_SPELL_ID;
        openLockSpell->Effect[0] = SPELL_EFFECT_OPEN_LOCK;
        sSpellStore.SetEntry(VALIDATION_OPEN_LOCK_SPELL_ID, openLockSpell);

        auto* slowOpenSpell = new SpellEntry{};
        slowOpenSpell->Id = VALIDATION_SLOW_OPEN_SPELL_ID;
        slowOpenSpell->Effect[0] = SPELL_EFFECT_OPEN_LOCK;
        slowOpenSpell->EffectMiscValue[0] = LOCKTYPE_SLOW_OPEN;
        sSpellStore.SetEntry(VALIDATION_SLOW_OPEN_SPELL_ID, slowOpenSpell);

        LockEntry* keyAndSkill = MakeValidationLock(VALIDATION_LOCK_KEY_AND_SKILL);
        keyAndSkill->Type[0] = LOCK_KEY_ITEM;
        keyAndSkill->Index[0] = VALIDATION_KEY_ITEM_ID;
        keyAndSkill->Type[1] = LOCK_KEY_SKILL;
        keyAndSkill->Index[1] = LOCKTYPE_PICKLOCK;
        keyAndSkill->Skill[1] = 175;
        sLockStore.SetEntry(VALIDATION_LOCK_KEY_AND_SKILL, keyAndSkill);

        LockEntry* skillOnly = MakeValidationLock(VALIDATION_LOCK_SKILL_ONLY);
        skillOnly->Type[0] = LOCK_KEY_SKILL;
        skillOnly->Index[0] = LOCKTYPE_SLOW_OPEN;
        sLockStore.SetEntry(VALIDATION_LOCK_SKILL_ONLY, skillOnly);

        LockEntry* spellOnly = MakeValidationLock(VALIDATION_LOCK_SPELL_ONLY);
        spellOnly->Type[0] = LOCK_KEY_SPELL;
        spellOnly->Index[0] = VALIDATION_OPEN_LOCK_SPELL_ID;
        sLockStore.SetEntry(VALIDATION_LOCK_SPELL_ONLY, spellOnly);

        LockEntry* emptyLock = MakeValidationLock(VALIDATION_LOCK_EMPTY);
        sLockStore.SetEntry(VALIDATION_LOCK_EMPTY, emptyLock);

        LockEntry* keyOnly = MakeValidationLock(VALIDATION_LOCK_KEY_ONLY);
        keyOnly->Type[0] = LOCK_KEY_ITEM;
        keyOnly->Index[0] = VALIDATION_KEY_ITEM_ID;
        sLockStore.SetEntry(VALIDATION_LOCK_KEY_ONLY, keyOnly);

        LockEntry* spellKey = MakeValidationLock(VALIDATION_LOCK_SPELL_KEY);
        spellKey->Type[0] = LOCK_KEY_ITEM;
        spellKey->Index[0] = VALIDATION_SPELL_KEY_ITEM_ID;
        sLockStore.SetEntry(VALIDATION_LOCK_SPELL_KEY, spellKey);

        LockEntry* picklock175 = MakeValidationLock(VALIDATION_LOCK_PICKLOCK_175);
        picklock175->Type[0] = LOCK_KEY_SKILL;
        picklock175->Index[0] = LOCKTYPE_PICKLOCK;
        picklock175->Skill[0] = 175;
        sLockStore.SetEntry(VALIDATION_LOCK_PICKLOCK_175, picklock175);
    }

    ItemTemplate _keyItemTemplate{};
    ItemTemplate _spellKeyItemTemplate{};
    std::size_t _oldTemplateSize = 0;
    std::vector<ValidationTestPlayer*> _validationPlayers;
    std::vector<uint32> _ownedTemplateEntries;
    std::vector<ValidationTestGameObject*> _spawnedObjects;
};
}

// --- Player state checks on CMSG_GAMEOBJ_USE and GetGameObjectIfCanInteractWith ---

TEST_F(GameObjectUseValidationTest, DirectUseRefusedWhenDeadOrGhost)
{
    ValidationTestGameObject* door = SpawnObject(GAMEOBJECT_TYPE_DOOR);

    User->SetDeathStateForTest(DeathState::Dead);
    EXPECT_EQ(SendDirectUse(User, door), 0u);

    User->SetDeathStateForTest(DeathState::Corpse);
    EXPECT_EQ(SendDirectUse(User, door), 0u);

    User->SetDeathStateForTest(DeathState::Alive);
    EXPECT_EQ(SendDirectUse(User, door), 1u);
}

TEST_F(GameObjectUseValidationTest, DirectUseRefusedWhenSpectatorCharmedControlledOrInFlight)
{
    ValidationTestGameObject* door = SpawnObject(GAMEOBJECT_TYPE_DOOR);

    User->SetSpectatorFlagForTest(true);
    EXPECT_EQ(SendDirectUse(User, door), 0u);
    User->SetSpectatorFlagForTest(false);

    User->SetCharmerGUID(ObjectGuid::Create<HighGuid::Player>(9999));
    EXPECT_EQ(SendDirectUse(User, door), 0u);
    User->SetCharmerGUID(ObjectGuid::Empty);

    for (UnitState state : { UNIT_STATE_STUNNED, UNIT_STATE_FLEEING, UNIT_STATE_CONFUSED, UNIT_STATE_IN_FLIGHT })
    {
        User->AddUnitState(state);
        EXPECT_EQ(SendDirectUse(User, door), 0u) << "UnitState " << uint32(state);
        User->ClearUnitState(state);
    }

    EXPECT_EQ(SendDirectUse(User, door), 1u);
}

TEST_F(GameObjectUseValidationTest, DirectUseAllowedDuringFeignDeath)
{
    ValidationTestGameObject* door = SpawnObject(GAMEOBJECT_TYPE_DOOR);
    User->AddUnitState(UNIT_STATE_DIED);
    EXPECT_EQ(SendDirectUse(User, door), 1u);
}

TEST_F(GameObjectUseValidationTest, GetGameObjectIfCanInteractWithRequiresLivingFreePlayer)
{
    ValidationTestGameObject* mailbox = SpawnObject(GAMEOBJECT_TYPE_MAILBOX);
    ValidationTestGameObject* guildBank = SpawnObject(GAMEOBJECT_TYPE_GUILD_BANK);
    ValidationTestGameObject* questGiver = SpawnObject(GAMEOBJECT_TYPE_QUESTGIVER);

    EXPECT_EQ(User->GetGameObjectIfCanInteractWith(mailbox->GetGUID(), GAMEOBJECT_TYPE_MAILBOX), mailbox);
    EXPECT_EQ(User->GetGameObjectIfCanInteractWith(guildBank->GetGUID(), GAMEOBJECT_TYPE_GUILD_BANK), guildBank);
    EXPECT_EQ(User->GetGameObjectIfCanInteractWith(questGiver->GetGUID(), GAMEOBJECT_TYPE_QUESTGIVER), questGiver);

    User->SetDeathStateForTest(DeathState::Corpse);
    EXPECT_EQ(User->GetGameObjectIfCanInteractWith(mailbox->GetGUID(), GAMEOBJECT_TYPE_MAILBOX), nullptr);
    EXPECT_EQ(User->GetGameObjectIfCanInteractWith(guildBank->GetGUID(), GAMEOBJECT_TYPE_GUILD_BANK), nullptr);
    EXPECT_EQ(User->GetGameObjectIfCanInteractWith(questGiver->GetGUID(), GAMEOBJECT_TYPE_QUESTGIVER), nullptr);
    User->SetDeathStateForTest(DeathState::Alive);

    User->SetSpectatorFlagForTest(true);
    EXPECT_EQ(User->GetGameObjectIfCanInteractWith(mailbox->GetGUID(), GAMEOBJECT_TYPE_MAILBOX), nullptr);
    User->SetSpectatorFlagForTest(false);

    User->SetCharmerGUID(ObjectGuid::Create<HighGuid::Player>(9999));
    EXPECT_EQ(User->GetGameObjectIfCanInteractWith(mailbox->GetGUID(), GAMEOBJECT_TYPE_MAILBOX), nullptr);
    User->SetCharmerGUID(ObjectGuid::Empty);

    for (UnitState state : { UNIT_STATE_STUNNED, UNIT_STATE_FLEEING, UNIT_STATE_CONFUSED, UNIT_STATE_IN_FLIGHT })
    {
        User->AddUnitState(state);
        EXPECT_EQ(User->GetGameObjectIfCanInteractWith(mailbox->GetGUID(), GAMEOBJECT_TYPE_MAILBOX), nullptr)
            << "UnitState " << uint32(state);
        User->ClearUnitState(state);
    }

    EXPECT_EQ(User->GetGameObjectIfCanInteractWith(mailbox->GetGUID(), GAMEOBJECT_TYPE_MAILBOX), mailbox);
}

// --- CMSG_GAMEOBJ_REPORT_USE validation ---

TEST_F(GameObjectUseValidationTest, ReportUseAllowedForLivingFreePlayerOnUsableObject)
{
    ValidationTestGameObject* goober = SpawnObject(GAMEOBJECT_TYPE_GOOBER);
    EXPECT_EQ(SendReportUse(User, goober), 1u);
}

TEST_F(GameObjectUseValidationTest, ReportUseRefusedForInvalidPlayerState)
{
    ValidationTestGameObject* goober = SpawnObject(GAMEOBJECT_TYPE_GOOBER);

    User->SetDeathStateForTest(DeathState::Corpse);
    EXPECT_EQ(SendReportUse(User, goober), 0u);
    User->SetDeathStateForTest(DeathState::Alive);

    User->SetSpectatorFlagForTest(true);
    EXPECT_EQ(SendReportUse(User, goober), 0u);
    User->SetSpectatorFlagForTest(false);

    User->SetCharmerGUID(ObjectGuid::Create<HighGuid::Player>(9999));
    EXPECT_EQ(SendReportUse(User, goober), 0u);
    User->SetCharmerGUID(ObjectGuid::Empty);

    for (UnitState state : { UNIT_STATE_STUNNED, UNIT_STATE_FLEEING, UNIT_STATE_CONFUSED, UNIT_STATE_IN_FLIGHT })
    {
        User->AddUnitState(state);
        EXPECT_EQ(SendReportUse(User, goober), 0u) << "UnitState " << uint32(state);
        User->ClearUnitState(state);
    }

    EXPECT_EQ(SendReportUse(User, goober), 1u);
}

TEST_F(GameObjectUseValidationTest, ReportUseRefusedForNonUsableTypes)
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
        GAMEOBJECT_TYPE_FISHINGHOLE,
        GAMEOBJECT_TYPE_DO_NOT_USE_2,
        GAMEOBJECT_TYPE_CAPTURE_POINT,
        GAMEOBJECT_TYPE_AURA_GENERATOR,
        GAMEOBJECT_TYPE_DUNGEON_DIFFICULTY,
        GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING,
        GAMEOBJECT_TYPE_TRAPDOOR
    };

    for (GameobjectTypes type : refusedTypes)
    {
        ValidationTestGameObject* go = SpawnObject(type);
        EXPECT_EQ(SendReportUse(User, go), 0u) << "GameObject type " << uint32(type);
    }
}

TEST_F(GameObjectUseValidationTest, ReportUseRefusesUnlockedOrNonHostileTrapAndAllowsHostileLockedTrap)
{
    ValidationTestGameObject* unlockedTrap = SpawnObject(GAMEOBJECT_TYPE_TRAP);
    EXPECT_EQ(SendReportUse(User, unlockedTrap), 0u);

    ValidationTestGameObject* neutralLockedTrap = SpawnObject(GAMEOBJECT_TYPE_TRAP, VALIDATION_LOCK_EMPTY);
    EXPECT_EQ(SendReportUse(User, neutralLockedTrap), 0u);

    ValidationTestGameObject* hostileLockedTrap = SpawnObject(GAMEOBJECT_TYPE_TRAP, VALIDATION_LOCK_EMPTY, TEST_FACTION_HOSTILE_TO_ALL);
    EXPECT_EQ(SendReportUse(User, hostileLockedTrap), 1u);
}

TEST_F(GameObjectUseValidationTest, ReportUseRefusesHostileNotSelectableAndUnactivatedInteractCond)
{
    ValidationTestGameObject* hostileDoor = SpawnObject(GAMEOBJECT_TYPE_DOOR, 0, TEST_FACTION_HOSTILE_TO_ALL);
    EXPECT_EQ(SendReportUse(User, hostileDoor), 0u);

    ValidationTestGameObject* notSelectableButton = SpawnObject(GAMEOBJECT_TYPE_BUTTON, 0, 0, GO_FLAG_NOT_SELECTABLE);
    EXPECT_EQ(SendReportUse(User, notSelectableButton), 0u);

    ValidationTestGameObject* interactCondGoober = SpawnObject(GAMEOBJECT_TYPE_GOOBER, 0, 0, GO_FLAG_INTERACT_COND);
    EXPECT_EQ(SendReportUse(User, interactCondGoober), 0u);
}

TEST_F(GameObjectUseValidationTest, ReportUseAllowedAfterDirectUseSetsInUse)
{
    ValidationTestGameObject* goober = SpawnObject(GAMEOBJECT_TYPE_GOOBER, 0, 0, 0, 8000);
    auto* gooberAI = dynamic_cast<ValidationGameObjectAI*>(goober->AI());
    ASSERT_NE(gooberAI, nullptr);
    gooberAI->ConsumeDirectUse = false;

    WorldPacket useGoober(CMSG_GAMEOBJ_USE, 8);
    useGoober << goober->GetGUID();
    User->GetSession()->HandleGameObjectUseOpcode(useGoober);

    EXPECT_TRUE(goober->HasGameObjectFlag(GO_FLAG_IN_USE));
    EXPECT_EQ(SendDirectUse(User, goober), 0u);
    EXPECT_EQ(SendReportUse(User, goober), 1u);

    ValidationTestGameObject* button = SpawnObject(GAMEOBJECT_TYPE_BUTTON, 0, 0, 0, 3000);
    auto* buttonAI = dynamic_cast<ValidationGameObjectAI*>(button->AI());
    ASSERT_NE(buttonAI, nullptr);
    buttonAI->ConsumeDirectUse = false;

    WorldPacket useButton(CMSG_GAMEOBJ_USE, 8);
    useButton << button->GetGUID();
    User->GetSession()->HandleGameObjectUseOpcode(useButton);

    EXPECT_TRUE(button->HasGameObjectFlag(GO_FLAG_IN_USE));
    EXPECT_EQ(SendDirectUse(User, button), 0u);
    EXPECT_EQ(SendReportUse(User, button), 1u);
}

TEST_F(GameObjectUseValidationTest, ReportUseAllowsPlainLockWithoutLockedFlag)
{
    ValidationTestGameObject* plainSkillDoor = SpawnObject(GAMEOBJECT_TYPE_DOOR, VALIDATION_LOCK_PICKLOCK_175);
    EXPECT_EQ(SendReportUse(User, plainSkillDoor), 1u);

    ValidationTestGameObject* plainKeyDoor = SpawnObject(GAMEOBJECT_TYPE_DOOR, VALIDATION_LOCK_KEY_ONLY);
    EXPECT_EQ(SendReportUse(User, plainKeyDoor), 1u);
}

TEST_F(GameObjectUseValidationTest, ReportUseChecksLockedFlagLockRequirements)
{
    ValidationTestGameObject* lockedDoor = SpawnObject(GAMEOBJECT_TYPE_DOOR, VALIDATION_LOCK_KEY_AND_SKILL, 0, GO_FLAG_LOCKED);
    EXPECT_EQ(SendReportUse(User, lockedDoor), 0u);

    GiveKeyItem(User, VALIDATION_KEY_ITEM_ID);
    EXPECT_EQ(SendReportUse(User, lockedDoor), 1u);

    ValidationTestGameObject* spellKeyDoor = SpawnObject(GAMEOBJECT_TYPE_DOOR, VALIDATION_LOCK_SPELL_KEY, 0, GO_FLAG_LOCKED);
    EXPECT_EQ(SendReportUse(User, spellKeyDoor), 0u);

    GiveKeyItem(User, VALIDATION_SPELL_KEY_ITEM_ID);
    EXPECT_EQ(SendReportUse(User, spellKeyDoor), 1u);

    ValidationTestGameObject* spellLockDoor = SpawnObject(GAMEOBJECT_TYPE_DOOR, VALIDATION_LOCK_SPELL_ONLY, 0, GO_FLAG_LOCKED);
    EXPECT_EQ(SendReportUse(User, spellLockDoor), 1u);
}

TEST_F(GameObjectUseValidationTest, ReportUseChecksSkillAndSpellbookForLockedFlagSkillLock)
{
    ValidationTestGameObject* picklockDoor = SpawnObject(GAMEOBJECT_TYPE_DOOR, VALIDATION_LOCK_PICKLOCK_175, 0, GO_FLAG_LOCKED);
    EXPECT_EQ(SendReportUse(User, picklockDoor), 0u);

    User->SetSkillForTest(SKILL_LOCKPICKING, 100);
    EXPECT_EQ(SendReportUse(User, picklockDoor), 0u);

    User->SetSkillForTest(SKILL_LOCKPICKING, 175);
    EXPECT_EQ(SendReportUse(User, picklockDoor), 1u);

    ValidationTestGameObject* slowOpenDoor = SpawnObject(GAMEOBJECT_TYPE_DOOR, VALIDATION_LOCK_SKILL_ONLY, 0, GO_FLAG_LOCKED);
    EXPECT_EQ(SendReportUse(User, slowOpenDoor), 0u);

    User->AddSpellForTest(VALIDATION_SLOW_OPEN_SPELL_ID);
    EXPECT_EQ(SendReportUse(User, slowOpenDoor), 1u);
}

// --- CMSG_GOSSIP_SELECT_OPTION game object range and player-state checks ---

TEST_F(GameObjectUseValidationTest, GossipSelectAllowedInRangeForLivingFreePlayer)
{
    ValidationTestGameObject* teleporter = SpawnObject(GAMEOBJECT_TYPE_GOOBER);
    PrepareGossipMenu(User, teleporter->GetGUID());

    uint32 closeCount = 0;
    EXPECT_EQ(SendGossipSelect(User, teleporter, closeCount), 1u);
    EXPECT_EQ(closeCount, 0u);
}

TEST_F(GameObjectUseValidationTest, GossipSelectRefusedOutOfRangeAndClosesGossip)
{
    ValidationTestGameObject* teleporter = SpawnObject(GAMEOBJECT_TYPE_GOOBER);
    PrepareGossipMenu(User, teleporter->GetGUID());

    User->Relocate(100.0f, 0.0f, 0.0f, 0.0f);

    uint32 closeCount = 0;
    EXPECT_EQ(SendGossipSelect(User, teleporter, closeCount), 0u);
    EXPECT_EQ(closeCount, 1u);
}

TEST_F(GameObjectUseValidationTest, GossipSelectRefusedWhenDeadOrControlledAndClosesGossip)
{
    ValidationTestGameObject* teleporter = SpawnObject(GAMEOBJECT_TYPE_GOOBER);

    User->SetDeathStateForTest(DeathState::Corpse);
    PrepareGossipMenu(User, teleporter->GetGUID());
    uint32 closeCount = 0;
    EXPECT_EQ(SendGossipSelect(User, teleporter, closeCount), 0u);
    EXPECT_EQ(closeCount, 1u);
    User->SetDeathStateForTest(DeathState::Alive);

    User->SetSpectatorFlagForTest(true);
    PrepareGossipMenu(User, teleporter->GetGUID());
    EXPECT_EQ(SendGossipSelect(User, teleporter, closeCount), 0u);
    EXPECT_EQ(closeCount, 1u);
    User->SetSpectatorFlagForTest(false);

    User->SetCharmerGUID(ObjectGuid::Create<HighGuid::Player>(9999));
    PrepareGossipMenu(User, teleporter->GetGUID());
    EXPECT_EQ(SendGossipSelect(User, teleporter, closeCount), 0u);
    EXPECT_EQ(closeCount, 1u);
    User->SetCharmerGUID(ObjectGuid::Empty);

    for (UnitState state : { UNIT_STATE_STUNNED, UNIT_STATE_FLEEING, UNIT_STATE_CONFUSED, UNIT_STATE_IN_FLIGHT })
    {
        User->AddUnitState(state);
        PrepareGossipMenu(User, teleporter->GetGUID());
        EXPECT_EQ(SendGossipSelect(User, teleporter, closeCount), 0u) << "UnitState " << uint32(state);
        EXPECT_EQ(closeCount, 1u) << "UnitState " << uint32(state);
        User->ClearUnitState(state);
    }
}

TEST_F(GameObjectUseValidationTest, GossipSelectRefusedWhenDespawnedOrMissingAndClosesGossip)
{
    ValidationTestGameObject* teleporter = SpawnObject(GAMEOBJECT_TYPE_GOOBER);
    teleporter->DespawnForTest();
    ASSERT_FALSE(teleporter->isSpawned());
    PrepareGossipMenu(User, teleporter->GetGUID());

    uint32 closeCount = 0;
    EXPECT_EQ(SendGossipSelect(User, teleporter, closeCount), 0u);
    EXPECT_EQ(closeCount, 1u);

    GetTestMap()->GetObjectsStore().Remove<GameObject>(teleporter->GetGUID());
    PrepareGossipMenu(User, teleporter->GetGUID());
    EXPECT_EQ(SendGossipSelect(User, teleporter, closeCount), 0u);
    EXPECT_EQ(closeCount, 1u);
}

TEST_F(GameObjectUseValidationTest, GossipSelectAllowedDuringFeignDeath)
{
    ValidationTestGameObject* teleporter = SpawnObject(GAMEOBJECT_TYPE_GOOBER);
    User->AddUnitState(UNIT_STATE_DIED);
    PrepareGossipMenu(User, teleporter->GetGUID());

    uint32 closeCount = 0;
    EXPECT_EQ(SendGossipSelect(User, teleporter, closeCount), 1u);
    EXPECT_EQ(closeCount, 0u);
}

TEST_F(GameObjectUseValidationTest, GossipSelectForAnotherMenuIdRefused)
{
    ValidationTestGameObject* teleporter = SpawnObject(GAMEOBJECT_TYPE_GOOBER);
    PrepareGossipMenu(User, teleporter->GetGUID());

    uint32 closeCount = 0;
    EXPECT_EQ(SendGossipSelect(User, teleporter, closeCount, VALIDATION_GOSSIP_MENU_ID + 1), 0u);
}
