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

// Game headers before the fixture: its `using namespace testing` makes Field and Optional ambiguous in them
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameObjectAIFactory.h"
#include "GameTime.h"
#include "ItemTemplate.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Pet.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_CAT_POTION      = 4;
constexpr uint32 TEST_CAT_TUBER       = 1153;
constexpr uint32 TEST_CAT_RITUAL      = 1177;
constexpr uint32 TEST_CAT_MASTERY     = 1202;
constexpr uint32 TEST_CAT_PET_MIXED   = 1203;

constexpr uint32 TEST_SPELL_CAT_ONLY  = 99401;
constexpr uint32 TEST_SPELL_CAT_PEER  = 99402;
constexpr uint32 TEST_SPELL_OWN_ONLY  = 99403;
constexpr uint32 TEST_SPELL_TUBER     = 99404;
constexpr uint32 TEST_SPELL_RITUAL    = 99405;
constexpr uint32 TEST_SPELL_PET_PROWL = 99406;
constexpr uint32 TEST_SPELL_PET_NORM  = 99407;
constexpr uint32 TEST_SPELL_PET_HELD  = 99408;
constexpr uint32 TEST_SPELL_CD_MOD    = 99409;

constexpr uint32 TEST_ITEM_TUBER      = 59424;
constexpr uint32 TEST_NPC_PET_ENTRY   = 99431;
constexpr uint32 TEST_RITUAL_GO_ENTRY = 99451;
constexpr uint32 TEST_GO_DISPLAY_ID   = 99452;

struct InitialCooldownWire
{
    uint32 SpellId = 0;
    uint16 ItemId = 0;
    uint16 CategoryId = 0;
    uint32 Cooldown = 0;
    uint32 CategoryCooldown = 0;
};

struct PetCooldownWire
{
    uint32 SpellId = 0;
    uint16 CategoryId = 0;
    uint32 Cooldown = 0;
    uint32 CategoryCooldown = 0;
};

std::vector<InitialCooldownWire> ReadPlayerCooldownPacket(SpellHistory const& history)
{
    WorldPacket packet;
    history.WritePacket<Player>(packet);
    packet.rpos(0);

    uint16 count = 0;
    packet >> count;
    std::vector<InitialCooldownWire> out;
    out.reserve(count);
    for (uint16 i = 0; i < count; ++i)
    {
        InitialCooldownWire row;
        packet >> row.SpellId >> row.ItemId >> row.CategoryId >> row.Cooldown >> row.CategoryCooldown;
        out.push_back(row);
    }

    return out;
}

std::vector<PetCooldownWire> ReadPetCooldownPacket(SpellHistory const& history)
{
    WorldPacket packet;
    history.WritePacket<Pet>(packet);
    packet.rpos(0);

    uint8 count = 0;
    packet >> count;
    std::vector<PetCooldownWire> out;
    out.reserve(count);
    for (uint8 i = 0; i < count; ++i)
    {
        PetCooldownWire row;
        packet >> row.SpellId >> row.CategoryId >> row.Cooldown >> row.CategoryCooldown;
        out.push_back(row);
    }

    return out;
}

struct SpellCooldownWire
{
    uint8 Flags = 0;
    std::map<uint32, uint32> Durations;
};

// Collects the messages about cooldowns (the test sessions have no socket)
class CooldownPacketCapture : public ServerScript
{
public:
    CooldownPacketCapture() : ServerScript("CooldownPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (packet.GetOpcode() == SMSG_COOLDOWN_EVENT || packet.GetOpcode() == SMSG_CLEAR_COOLDOWN)
        {
            Sent.push_back(packet.GetOpcode());
            return;
        }

        if (packet.GetOpcode() != SMSG_SPELL_COOLDOWN)
            return;

        WorldPacket copy(packet);
        SpellCooldownWire wire;
        copy.read_skip<uint64>();
        copy >> wire.Flags;
        while (copy.rpos() < copy.size())
        {
            uint32 spellId = 0;
            uint32 duration = 0;
            copy >> spellId >> duration;
            wire.Durations[spellId] = duration;
        }

        CooldownPackets.push_back(std::move(wire));
    }

    static void Start()
    {
        if (!Instance)
            Instance = new CooldownPacketCapture();

        Sent.clear();
        CooldownPackets.clear();
    }

    inline static CooldownPacketCapture* Instance = nullptr;
    inline static std::vector<uint16> Sent;
    inline static std::vector<SpellCooldownWire> CooldownPackets;
};

class SpellCooldownOnHoldTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        if (!sGameObjectAIRegistry->HasItem("NullGameObjectAI"))
            (new GameObjectAIFactory<NullGameObjectAI>("NullGameObjectAI"))->RegisterSelf();

        RegisterDisplayModel();

        _player = CreateTestPlayer(99401, "CooldownTester");
        _player->SetNativeDisplayId(1);
        _player->SetDisplayId(1);
        _player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(_player);

        RegisterCategory(TEST_CAT_POTION, SPELL_CATEGORY_FLAG_COOLDOWN_STARTS_ON_EVENT);
        RegisterCategory(TEST_CAT_TUBER, 0);
        RegisterCategory(TEST_CAT_RITUAL, 0);
        RegisterCategory(TEST_CAT_MASTERY, 0);
        RegisterCategory(TEST_CAT_PET_MIXED, 0);

        RegisterSpell(MakeSpell(TEST_SPELL_CAT_ONLY, SPELLFAMILY_SHAMAN, SPELL_ATTR0_COOLDOWN_ON_EVENT, 0,
            TEST_CAT_MASTERY, 180000));
        RegisterSpell(MakeSpell(TEST_SPELL_CAT_PEER, SPELLFAMILY_SHAMAN, SPELL_ATTR0_COOLDOWN_ON_EVENT, 0,
            TEST_CAT_MASTERY, 120000));
        RegisterSpell(MakeSpell(TEST_SPELL_OWN_ONLY, SPELLFAMILY_WARLOCK, SPELL_ATTR0_COOLDOWN_ON_EVENT, 10000, 0, 0));
        RegisterSpell(MakeSpell(TEST_SPELL_TUBER, SPELLFAMILY_GENERIC, 0, 0, TEST_CAT_POTION, 10000));
        RegisterSpell(MakeSpell(TEST_SPELL_PET_PROWL, SPELLFAMILY_HUNTER, SPELL_ATTR0_COOLDOWN_ON_EVENT, 0,
            TEST_CAT_PET_MIXED, 10000));
        RegisterSpell(MakeSpell(TEST_SPELL_PET_NORM, SPELLFAMILY_HUNTER, 0, 0, TEST_CAT_PET_MIXED, 10000));
        RegisterSpell(MakeSpell(TEST_SPELL_PET_HELD, SPELLFAMILY_HUNTER, SPELL_ATTR0_COOLDOWN_ON_EVENT, 10000,
            TEST_CAT_PET_MIXED, 0));

        SpellInfo* cdModSpell = SpellInfoBuilder()
            .WithId(TEST_SPELL_CD_MOD)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_COOLDOWN)
            .WithEffectBasePoints(EFFECT_0, 9)
            .WithEffectDieSides(EFFECT_0, 1)
            .Build();
        cdModSpell->DurationEntry = &_ritualDuration;
        RegisterSpell(cdModSpell);

        RegisterCategorySpell(TEST_CAT_PET_MIXED, TEST_SPELL_PET_PROWL);
        RegisterCategorySpell(TEST_CAT_PET_MIXED, TEST_SPELL_PET_NORM);
        RegisterCategorySpell(TEST_CAT_PET_MIXED, TEST_SPELL_PET_HELD);

        SpellInfo* ritualSpell = MakeSpell(TEST_SPELL_RITUAL, SPELLFAMILY_MAGE, SPELL_ATTR0_COOLDOWN_ON_EVENT, 0,
            TEST_CAT_RITUAL, 300000);
        ritualSpell->AttributesEx = SPELL_ATTR1_IS_CHANNELED;
        ritualSpell->DurationEntry = &_ritualDuration;
        ritualSpell->Effects[EFFECT_0].Effect = SPELL_EFFECT_TRANS_DOOR;
        ritualSpell->Effects[EFFECT_0].MiscValue = int32(TEST_RITUAL_GO_ENTRY);
        ritualSpell->Effects[EFFECT_0].TargetA = SpellImplicitTargetInfo(TARGET_DEST_CASTER_FRONT);
        RegisterSpell(ritualSpell);

        RegisterItem(TEST_ITEM_TUBER, ITEM_CLASS_CONSUMABLE, ITEM_SUBCLASS_FOOD, TEST_SPELL_TUBER, 120000,
            TEST_CAT_TUBER, 120000);
        RegisterRitualGameObjectTemplate();
    }

    void TearDown() override
    {
        _player->RemoveAllAuras();
        _player->InterruptNonMeleeSpells(true);
        _player->m_Events.KillAllEvents(true);
        _player->RemoveAllGameObjects();

        for (uint32 spellId : _learnedPlayerSpells)
        {
            auto itr = _player->GetSpellMap().find(spellId);
            if (itr != _player->GetSpellMap().end())
            {
                delete itr->second;
                _player->GetSpellMap().erase(itr);
            }
        }

        ObjectAccessor::RemoveObject<Player>(_player);

        for (auto const& [catId, spellId] : _registeredCategorySpells)
        {
            auto itr = sSpellsByCategoryStore.find(catId);
            if (itr != sSpellsByCategoryStore.end())
            {
                itr->second.erase({ false, spellId });
                if (itr->second.empty())
                    sSpellsByCategoryStore.erase(itr);
            }
        }

        for (uint32 spellId : _registeredSpells)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        auto* itemTemplates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (auto const& [itemId, prev] : _savedItems)
            (*itemTemplates)[itemId] = prev;
        itemTemplates->resize(_oldItemStoreSize);

        auto* goTemplates = const_cast<GameObjectTemplateContainer*>(sObjectMgr->GetGameObjectTemplates());
        goTemplates->erase(TEST_RITUAL_GO_ENTRY);

        sGameObjectDisplayInfoStore.SetEntry(TEST_GO_DISPLAY_ID,
            _savedGoDisplay ? new GameObjectDisplayInfoEntry(*_savedGoDisplay) : nullptr);

        for (auto const& [id, prev] : _savedCategories)
            sSpellCategoryStore.SetEntry(id, prev ? new SpellCategoryEntry(*prev) : nullptr);

        sCreatureDisplayInfoStore.SetEntry(1,
            _savedDisplayInfo ? new CreatureDisplayInfoEntry(*_savedDisplayInfo) : nullptr);
        sCreatureModelDataStore.SetEntry(1,
            _savedModelData ? new CreatureModelDataEntry(*_savedModelData) : nullptr);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* GetPlayer() const { return _player; }

    void LearnPlayerSpell(uint32 spellId)
    {
        _player->GetSpellMap()[spellId] = new PlayerSpell{ PLAYERSPELL_UNCHANGED, true, SPEC_MASK_ALL };
        _learnedPlayerSpells.push_back(spellId);
    }

    void RegisterCategorySpell(uint32 categoryId, uint32 spellId)
    {
        sSpellsByCategoryStore[categoryId].insert({ false, spellId });
        _registeredCategorySpells.emplace_back(categoryId, spellId);
    }

    Spell* StartRitualChannel()
    {
        SpellInfo const* ritualSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_RITUAL);
        SpellCastTargets targets;
        targets.SetDst(*_player);
        Spell* spell = new Spell(_player, ritualSpell, TRIGGERED_NONE);
        EXPECT_EQ(spell->prepare(&targets), SPELL_CAST_OK);
        _player->m_Events.Update(1);
        return _player->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    }

private:
    void RegisterDisplayModel()
    {
        if (CreatureModelDataEntry const* existing = sCreatureModelDataStore.LookupEntry(1))
            _savedModelData = *existing;

        auto* model = new CreatureModelDataEntry{};
        model->Id = 1;
        model->Scale = 1.0f;
        model->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(1, model);

        if (CreatureDisplayInfoEntry const* existing = sCreatureDisplayInfoStore.LookupEntry(1))
            _savedDisplayInfo = *existing;

        auto* display = new CreatureDisplayInfoEntry{};
        display->Displayid = 1;
        display->ModelId = 1;
        display->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(1, display);
    }

    SpellInfo* MakeSpell(uint32 id, uint32 family, uint32 attr0, uint32 rec, uint32 catId, uint32 catRec)
    {
        SpellInfo* info = SpellInfoBuilder()
            .WithId(id)
            .WithSpellFamilyName(family)
            .WithAttributes(attr0)
            .Build();
        info->RecoveryTime = rec;
        info->CategoryRecoveryTime = catRec;
        info->CategoryEntry = catId ? sSpellCategoryStore.LookupEntry(catId) : nullptr;
        info->RangeEntry = &_anyRange;
        return info;
    }

    void RegisterSpell(SpellInfo* info)
    {
        sSpellMgr->SetSpellInfoForTest(info->Id, info);
        _registeredSpells.push_back(info->Id);
    }

    void RegisterCategory(uint32 id, uint32 flags)
    {
        std::optional<SpellCategoryEntry> prev;
        if (SpellCategoryEntry const* existing = sSpellCategoryStore.LookupEntry(id))
            prev = *existing;

        _savedCategories.emplace_back(id, prev);
        auto* entry = new SpellCategoryEntry{};
        entry->Id = id;
        entry->Flags = flags;
        sSpellCategoryStore.SetEntry(id, entry);
    }

    void RegisterItem(uint32 entry, uint32 itemClass, uint32 subClass, uint32 spellId, int32 cooldown,
        uint32 category, int32 categoryCooldown)
    {
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        if (_savedItems.empty())
            _oldItemStoreSize = templates->size();

        if (templates->size() <= entry)
            templates->resize(entry + 1, nullptr);

        _savedItems.emplace_back(entry, (*templates)[entry]);

        auto tmpl = std::make_unique<ItemTemplate>();
        tmpl->ItemId = entry;
        tmpl->Class = itemClass;
        tmpl->SubClass = subClass;
        tmpl->MaxCount = 20;
        tmpl->Stackable = 20;
        tmpl->Spells[0].SpellId = int32(spellId);
        tmpl->Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
        tmpl->Spells[0].SpellCooldown = cooldown;
        tmpl->Spells[0].SpellCategory = category;
        tmpl->Spells[0].SpellCategoryCooldown = categoryCooldown;
        (*templates)[entry] = tmpl.get();
        _ownedItemTemplates.push_back(std::move(tmpl));
    }

    void RegisterRitualGameObjectTemplate()
    {
        if (GameObjectDisplayInfoEntry const* existing = sGameObjectDisplayInfoStore.LookupEntry(TEST_GO_DISPLAY_ID))
            _savedGoDisplay = *existing;

        auto* display = new GameObjectDisplayInfoEntry{};
        display->Displayid = TEST_GO_DISPLAY_ID;
        sGameObjectDisplayInfoStore.SetEntry(TEST_GO_DISPLAY_ID, display);

        auto* goTemplates = const_cast<GameObjectTemplateContainer*>(sObjectMgr->GetGameObjectTemplates());
        GameObjectTemplate& tmpl = (*goTemplates)[TEST_RITUAL_GO_ENTRY];
        tmpl = GameObjectTemplate{};
        tmpl.entry = TEST_RITUAL_GO_ENTRY;
        tmpl.type = GAMEOBJECT_TYPE_SUMMONING_RITUAL;
        tmpl.displayId = TEST_GO_DISPLAY_ID;
        tmpl.size = 1.0f;
        tmpl.summoningRitual.reqParticipants = 2;
        tmpl.summoningRitual.ritualPersistent = 0;
        tmpl.summoningRitual.castersGrouped = 0;
    }

    TestPlayer* _player = nullptr;
    SpellRangeEntry _anyRange{ 1, { 0.0f, 0.0f }, { 0.0f, 0.0f }, 0 };
    SpellDurationEntry _ritualDuration{ 2, { 60000, 0, 60000 } };
    std::vector<uint32> _registeredSpells;
    std::vector<uint32> _learnedPlayerSpells;
    std::vector<std::pair<uint32, uint32>> _registeredCategorySpells;
    std::vector<std::pair<uint32, std::optional<SpellCategoryEntry>>> _savedCategories;
    std::optional<GameObjectDisplayInfoEntry> _savedGoDisplay;
    std::optional<CreatureModelDataEntry> _savedModelData;
    std::optional<CreatureDisplayInfoEntry> _savedDisplayInfo;
    std::vector<std::pair<uint32, ItemTemplate*>> _savedItems;
    std::vector<std::unique_ptr<ItemTemplate>> _ownedItemTemplates;
    std::size_t _oldItemStoreSize = 0;
};
}

// The client drops the category cooldown of a spell on hold if the value next to the hold bit is 0
TEST_F(SpellCooldownOnHoldTest, PlayerPacketKeepsCategoryCooldownOnHold)
{
    SpellHistory* history = GetPlayer()->GetSpellHistory();
    history->StartCooldown(sSpellMgr->AssertSpellInfo(TEST_SPELL_CAT_ONLY), 0, nullptr, true);
    history->StartCooldown(sSpellMgr->AssertSpellInfo(TEST_SPELL_OWN_ONLY), 0, nullptr, true);

    std::vector<InitialCooldownWire> const rows = ReadPlayerCooldownPacket(*history);
    ASSERT_EQ(rows.size(), 2u);
    for (InitialCooldownWire const& row : rows)
        EXPECT_EQ(row.CategoryCooldown, row.SpellId == TEST_SPELL_CAT_ONLY ? 0x80000001u : 0x80000000u);
}

TEST_F(SpellCooldownOnHoldTest, PetPacketKeepsCategoryCooldownOnHold)
{
    TestCreature* pet = CreateTestCreature(99499, TEST_NPC_PET_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
    SpellHistory* history = pet->GetSpellHistory();
    history->StartCooldown(sSpellMgr->AssertSpellInfo(TEST_SPELL_CAT_ONLY), 0, nullptr, true);

    std::vector<PetCooldownWire> const rows = ReadPetCooldownPacket(*history);
    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows[0].CategoryCooldown, 0x80000001u);
}

TEST_F(SpellCooldownOnHoldTest, ModifyCooldownAlsoChangesCategoryCooldown)
{
    SpellHistory* history = GetPlayer()->GetSpellHistory();
    history->StartCooldown(sSpellMgr->AssertSpellInfo(TEST_SPELL_CAT_ONLY), 0);
    history->ModifyCooldown(TEST_SPELL_CAT_ONLY, -30000);

    // the other spell of the category has no cooldown of its own
    EXPECT_NEAR(history->GetRemainingCooldown(sSpellMgr->AssertSpellInfo(TEST_SPELL_CAT_PEER)), 150000u, 500u);
}

// Whipper Root Tuber: the spell has the category of potions, the item replaces it
TEST_F(SpellCooldownOnHoldTest, ItemWithOtherCategoryIsNoPotion)
{
    TestPlayer* player = GetPlayer();
    SpellInfo const* tuberSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_TUBER);

    player->GetSpellHistory()->HandleCooldowns(tuberSpell, TEST_ITEM_TUBER);

    EXPECT_EQ(player->GetLastPotionId(), 0u);
    EXPECT_NEAR(player->GetSpellHistory()->GetRemainingCooldown(tuberSpell, TEST_ITEM_TUBER), 120000u, 500u);
}

// The portal of a ritual nobody finished started the cooldown when it despawned
TEST_F(SpellCooldownOnHoldTest, UnfinishedRitualLeavesNoPortalAndNoCooldown)
{
    TestPlayer* player = GetPlayer();
    CooldownPacketCapture::Start();
    Spell* channel = StartRitualChannel();
    ASSERT_NE(channel, nullptr);
    ASSERT_NE(player->GetGameObject(TEST_SPELL_RITUAL), nullptr);

    channel->finish(true);

    EXPECT_EQ(player->GetGameObject(TEST_SPELL_RITUAL), nullptr);
    EXPECT_FALSE(player->GetSpellHistory()->HasCooldown(sSpellMgr->AssertSpellInfo(TEST_SPELL_RITUAL)));
    ASSERT_FALSE(CooldownPacketCapture::Sent.empty());
    EXPECT_EQ(CooldownPacketCapture::Sent.back(), SMSG_CLEAR_COOLDOWN);

    // with all participants the portal completes the ritual some seconds later, also without the channel
    channel = StartRitualChannel();
    ASSERT_NE(channel, nullptr);
    GameObject* portal = player->GetGameObject(TEST_SPELL_RITUAL);
    ASSERT_NE(portal, nullptr);
    const_cast<GameObjectTemplate*>(portal->GetGOInfo())->summoningRitual.reqParticipants = portal->GetUniqueUseCount();
    CooldownPacketCapture::Sent.clear();

    channel->finish(true);

    EXPECT_EQ(player->GetGameObject(TEST_SPELL_RITUAL), portal);
    EXPECT_TRUE(CooldownPacketCapture::Sent.empty());

    player->RemoveGameObject(portal, true);
    EXPECT_EQ(CooldownPacketCapture::Sent, std::vector<uint16>{ SMSG_COOLDOWN_EVENT });
    EXPECT_TRUE(player->GetSpellHistory()->HasCooldown(sSpellMgr->AssertSpellInfo(TEST_SPELL_RITUAL)));
}

// Unit::_UpdateSpells deletes a portal whose time is over without a cooldown message, this also ends the channel
TEST_F(SpellCooldownOnHoldTest, ExpiredRitualReleasesClientCooldown)
{
    TestPlayer* player = GetPlayer();
    CooldownPacketCapture::Start();
    ASSERT_NE(StartRitualChannel(), nullptr);

    player->RemoveGameObject(TEST_SPELL_RITUAL, true);

    EXPECT_FALSE(player->GetSpellHistory()->HasCooldown(sSpellMgr->AssertSpellInfo(TEST_SPELL_RITUAL)));
    EXPECT_EQ(CooldownPacketCapture::Sent, std::vector<uint16>{ SMSG_CLEAR_COOLDOWN });
}

// Releasing a pet event cooldown sends only SMSG_COOLDOWN_EVENT; a trailing SMSG_SPELL_COOLDOWN without flag 0x2
// re-arms the hold on the client
TEST_F(SpellCooldownOnHoldTest, PetCooldownEventDoesNotSendSpellCooldownPacket)
{
    TestCreature* pet = CreateTestCreature(99498, TEST_NPC_PET_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
    pet->SetOwnerGUID(GetPlayer()->GetGUID());
    pet->m_spells[0] = TEST_SPELL_PET_PROWL;

    SpellInfo const* prowl = sSpellMgr->AssertSpellInfo(TEST_SPELL_PET_PROWL);
    pet->GetSpellHistory()->StartCooldown(prowl, 0, nullptr, true);

    CooldownPacketCapture::Start();
    pet->GetSpellHistory()->SendCooldownEvent(prowl);

    EXPECT_EQ(CooldownPacketCapture::Sent, std::vector<uint16>{ SMSG_COOLDOWN_EVENT });
    EXPECT_TRUE(CooldownPacketCapture::CooldownPackets.empty());
    EXPECT_NEAR(pet->GetSpellHistory()->GetRemainingCooldown(prowl), 10000u, 500u);
}

// When SPELL_AURA_MOD_COOLDOWN modifies an event cooldown as it starts, SMSG_SPELL_COOLDOWN must carry flag 0x2
// so the client starts the modified duration instead of locking the spell on hold
TEST_F(SpellCooldownOnHoldTest, ModCooldownEventPacketIncludesEventFlag)
{
    TestPlayer* player = GetPlayer();
    LearnPlayerSpell(TEST_SPELL_OWN_ONLY);
    ASSERT_NE(player->AddAura(sSpellMgr->AssertSpellInfo(TEST_SPELL_CD_MOD), MAX_EFFECT_MASK, player), nullptr);

    SpellInfo const* eventSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_OWN_ONLY);
    player->GetSpellHistory()->StartCooldown(eventSpell, 0, nullptr, true);

    CooldownPacketCapture::Start();
    player->GetSpellHistory()->SendCooldownEvent(eventSpell);

    EXPECT_EQ(CooldownPacketCapture::Sent, std::vector<uint16>{ SMSG_COOLDOWN_EVENT });
    ASSERT_EQ(CooldownPacketCapture::CooldownPackets.size(), 1u);
    EXPECT_EQ(CooldownPacketCapture::CooldownPackets[0].Flags, uint8(SPELL_COOLDOWN_FLAG_INCLUDE_EVENT_COOLDOWNS));
    ASSERT_TRUE(CooldownPacketCapture::CooldownPackets[0].Durations.contains(TEST_SPELL_OWN_ONLY));
    EXPECT_EQ(CooldownPacketCapture::CooldownPackets[0].Durations.at(TEST_SPELL_OWN_ONLY), 20000u);
}

// A normal creature spell sharing a category with event-cooldown siblings must send flag 0x2 for the non-held
// sibling and skip any sibling whose cooldown is currently on hold
TEST_F(SpellCooldownOnHoldTest, CreatureCategoryCooldownIncludesEventFlagAndSkipsHeldSibling)
{
    TestCreature* pet = CreateTestCreature(99497, TEST_NPC_PET_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
    pet->SetOwnerGUID(GetPlayer()->GetGUID());
    pet->m_spells[0] = TEST_SPELL_PET_NORM;
    pet->m_spells[1] = TEST_SPELL_PET_PROWL;
    pet->m_spells[2] = TEST_SPELL_PET_HELD;

    SpellInfo const* normalSpell = sSpellMgr->AssertSpellInfo(TEST_SPELL_PET_NORM);
    SpellInfo const* heldSibling = sSpellMgr->AssertSpellInfo(TEST_SPELL_PET_HELD);
    pet->GetSpellHistory()->StartCooldown(heldSibling, 0, nullptr, true);

    CooldownPacketCapture::Start();
    pet->GetSpellHistory()->HandleCooldowns(normalSpell, uint32(0));

    ASSERT_EQ(CooldownPacketCapture::CooldownPackets.size(), 1u);
    SpellCooldownWire const& wire = CooldownPacketCapture::CooldownPackets[0];
    EXPECT_EQ(wire.Flags, uint8(SPELL_COOLDOWN_FLAG_INCLUDE_EVENT_COOLDOWNS));
    ASSERT_TRUE(wire.Durations.contains(TEST_SPELL_PET_NORM));
    ASSERT_TRUE(wire.Durations.contains(TEST_SPELL_PET_PROWL));
    EXPECT_NEAR(wire.Durations.at(TEST_SPELL_PET_NORM), 10000u, 500u);
    EXPECT_NEAR(wire.Durations.at(TEST_SPELL_PET_PROWL), 10000u, 500u);
    EXPECT_FALSE(wire.Durations.contains(TEST_SPELL_PET_HELD));
}
