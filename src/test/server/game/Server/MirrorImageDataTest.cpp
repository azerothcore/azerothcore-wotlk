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

#include "DBCfmt.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/GlobalScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
// After game headers: IntegrationTestFixture.h pulls in using namespace testing (clashes with Field).
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 SPELL_TEST_CLONE_CASTER = 99402;
constexpr uint32 CREATURE_MIRROR_ENTRY   = 31216;
constexpr uint32 CREATURE_CREATOR_ENTRY  = 68;

constexpr uint32 DISPLAY_HUMAN_MALE      = 49;
constexpr uint32 DISPLAY_BEAR_FORM       = 2281;
constexpr uint32 DISPLAY_PIRATE_MALE     = 4620;
constexpr uint32 DISPLAY_CREATURE_GUARD  = 3167;
constexpr uint32 DISPLAY_GNOME_ILLUSION  = 20581;

constexpr uint32 TEST_GUILD_ID           = 777;
constexpr uint8  TEST_SKIN               = 2;
constexpr uint8  TEST_FACE               = 3;
constexpr uint8  TEST_HAIR_STYLE         = 4;
constexpr uint8  TEST_HAIR_COLOR         = 5;
constexpr uint8  TEST_FACIAL_HAIR        = 6;

constexpr uint32 TEST_HELM_ENTRY         = 904901;
constexpr uint32 TEST_CHEST_ENTRY        = 904902;
constexpr uint32 TEST_CLOAK_ENTRY        = 904903;
constexpr uint32 TEST_HELM_DISPLAY       = 11101;
constexpr uint32 TEST_CHEST_DISPLAY      = 11102;
constexpr uint32 TEST_CHEST_OVERRIDE     = 22202;
constexpr uint32 TEST_CLOAK_DISPLAY      = 11103;
constexpr uint32 TEST_ILLUSION_EXTRA_ID  = 9049;

class MirrorImageItemOverride : public GlobalScript
{
public:
    MirrorImageItemOverride()
        : GlobalScript("MirrorImageItemOverride", { GLOBALHOOK_ON_MIRRORIMAGE_DISPLAY_ITEM }) { }

    void OnMirrorImageDisplayItem(Item const* item, uint32& display) override
    {
        if (TargetEntry && item && item->GetEntry() == TargetEntry)
            display = OverrideDisplay;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MirrorImageItemOverride();
    }

    inline static MirrorImageItemOverride* Instance = nullptr;
    inline static uint32 TargetEntry = 0;
    inline static uint32 OverrideDisplay = 0;
};

class MirrorImageCapture : public ServerScript
{
public:
    MirrorImageCapture() : ServerScript("MirrorImageCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_MIRRORIMAGE_DATA)
            return;

        Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MirrorImageCapture();
    }

    inline static MirrorImageCapture* Instance = nullptr;
    inline static WorldSession const* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

class MirrorImageDataTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        MirrorImageCapture::EnsureRegistered();
        MirrorImageItemOverride::EnsureRegistered();
        MirrorImageItemOverride::TargetEntry = 0;
        MirrorImageItemOverride::OverrideDisplay = 0;

        _cloneSpell = SpellInfoBuilder()
            .WithId(SPELL_TEST_CLONE_CASTER)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_CLONE_CASTER)
            .BuildUnique();

        _durationEntry = {};
        _durationEntry.Duration[0] = -1;
        _durationEntry.Duration[1] = -1;
        _durationEntry.Duration[2] = -1;
        _cloneSpell->DurationEntry = &_durationEntry;

        Viewer = CreateTestPlayer(10, "Viewer");
        Caster = CreateTestPlayer(11, "MageCaster");
        Caster->SetRaceForTest(RACE_HUMAN);
        Caster->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Caster->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);
        Caster->SetByteValue(UNIT_FIELD_BYTES_0, 2, GENDER_MALE);
        Caster->SetByteValue(PLAYER_BYTES, 0, TEST_SKIN);
        Caster->SetByteValue(PLAYER_BYTES, 1, TEST_FACE);
        Caster->SetByteValue(PLAYER_BYTES, 2, TEST_HAIR_STYLE);
        Caster->SetByteValue(PLAYER_BYTES, 3, TEST_HAIR_COLOR);
        Caster->SetByteValue(PLAYER_BYTES_2, 0, TEST_FACIAL_HAIR);
        Caster->SetByteValue(PLAYER_BYTES_3, PLAYER_BYTES_3_OFFSET_GENDER, GENDER_MALE);
        Caster->SetUInt32Value(PLAYER_GUILDID, TEST_GUILD_ID);
        Caster->SetNativeDisplayId(DISPLAY_HUMAN_MALE);
        Caster->SetDisplayId(DISPLAY_HUMAN_MALE);
        ObjectAccessor::AddObject<Player>(Caster);
        _casterRegistered = true;

        Clone = CreateTestCreature(100, CREATURE_MIRROR_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Clone->SetNativeDisplayId(DISPLAY_CREATURE_GUARD);
        Clone->SetDisplayId(DISPLAY_CREATURE_GUARD);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Clone->GetGUID(), Clone);

        MirrorImageCapture::Session = Viewer->GetSession();
        MirrorImageCapture::Sent.clear();
    }

    void TearDown() override
    {
        MirrorImageCapture::Session = nullptr;
        MirrorImageCapture::Sent.clear();
        MirrorImageItemOverride::TargetEntry = 0;
        MirrorImageItemOverride::OverrideDisplay = 0;

        if (Clone)
        {
            Clone->RemoveAllAuras();
            GetTestMap()->GetObjectsStore().Remove<Creature>(Clone->GetGUID());
        }

        if (_npcCreator)
        {
            GetTestMap()->GetObjectsStore().Remove<Creature>(_npcCreator->GetGUID());
            _npcCreator = nullptr;
        }

        if (Caster && _casterRegistered)
        {
            ObjectAccessor::RemoveObject<Player>(Caster);
            _casterRegistered = false;
        }

        for (uint32 displayId : _loadedDisplayIds)
            sCreatureDisplayInfoStore.SetEntry(displayId, nullptr);

        for (uint32 extraId : _loadedExtraIds)
            sCreatureDisplayInfoExtraStore.SetEntry(extraId, nullptr);

        _loadedDisplayIds.clear();
        _loadedExtraIds.clear();

        IntegrationTestFixture::TearDown();

        if (!_registeredItemEntries.empty())
        {
            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            for (uint32 entry : _registeredItemEntries)
                (*templates)[entry] = nullptr;

            templates->resize(_oldTemplateSize);
            _registeredItemEntries.clear();
            _ownedItemTemplates.clear();
        }
    }

    bool LoadDisplayDbcEntries(std::vector<uint32> const& displayIds)
    {
        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            return false;

        std::string const dbcDir = std::string(dataDir) + "/dbc/";
        if (!_displays.Load((dbcDir + "CreatureDisplayInfo.dbc").c_str())
            || !_extras.Load((dbcDir + "CreatureDisplayInfoExtra.dbc").c_str()))
            return false;

        for (uint32 displayId : displayIds)
        {
            CreatureDisplayInfoEntry const* display = _displays.AssertEntry(displayId);
            sCreatureDisplayInfoStore.SetEntry(displayId, new CreatureDisplayInfoEntry(*display));
            _loadedDisplayIds.push_back(displayId);

            if (display->ExtendedDisplayInfoID)
            {
                CreatureDisplayInfoExtraEntry const* extra = _extras.AssertEntry(display->ExtendedDisplayInfoID);
                sCreatureDisplayInfoExtraStore.SetEntry(
                    display->ExtendedDisplayInfoID, new CreatureDisplayInfoExtraEntry(*extra));
                _loadedExtraIds.push_back(display->ExtendedDisplayInfoID);
            }
        }

        return true;
    }

    void ApplyCloneAura(Unit* creator, Unit* target)
    {
        ASSERT_NE(creator->AddAura(_cloneSpell.get(), 0x1, target), nullptr);
    }

    void RequestMirrorImageData(ObjectGuid targetGuid)
    {
        MirrorImageCapture::Sent.clear();
        WorldPacket req(CMSG_GET_MIRRORIMAGE_DATA, 8);
        req << targetGuid;
        Viewer->GetSession()->HandleMirrorImageDataRequest(req);
    }

    TestCreature* CreateRegisteredNpcCreator(uint32 displayId)
    {
        _npcCreator = CreateTestCreature(101, CREATURE_CREATOR_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _npcCreator->SetNativeDisplayId(displayId);
        _npcCreator->SetDisplayId(displayId);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_npcCreator->GetGUID(), _npcCreator);
        return _npcCreator;
    }

    void RemoveCasterFromWorld()
    {
        ASSERT_NE(Caster, nullptr);
        // RemoveFromWorld drops the player from Map::_playersByGuid (used by ObjectAccessor::GetUnit).
        if (Caster->IsInWorld())
            Caster->RemoveFromWorld();

        if (_casterRegistered)
        {
            ObjectAccessor::RemoveObject<Player>(Caster);
            _casterRegistered = false;
        }

        ASSERT_EQ(ObjectAccessor::GetUnit(*Clone, Caster->GetGUID()), nullptr);
    }

    void RemoveNpcCreatorFromWorld()
    {
        ASSERT_NE(_npcCreator, nullptr);
        ObjectGuid const guid = _npcCreator->GetGUID();
        GetTestMap()->GetObjectsStore().Remove<Creature>(guid);
        _npcCreator = nullptr;
        ASSERT_EQ(ObjectAccessor::GetUnit(*Clone, guid), nullptr);
    }

    void EquipTestItem(uint32 entry, uint32 invType, EquipmentSlots slot, uint32 displayId)
    {
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        if (_registeredItemEntries.empty())
            _oldTemplateSize = templates->size();

        if (templates->size() <= entry)
            templates->resize(entry + 1);

        auto tmpl = std::make_unique<ItemTemplate>();
        tmpl->ItemId = entry;
        tmpl->Class = ITEM_CLASS_ARMOR;
        tmpl->SubClass = ITEM_SUBCLASS_ARMOR_MISC;
        tmpl->InventoryType = invType;
        tmpl->DisplayInfoID = displayId;
        tmpl->Quality = ITEM_QUALITY_NORMAL;
        tmpl->Stackable = 1;
        tmpl->AllowableClass = -1;
        tmpl->AllowableRace = -1;
        tmpl->Bonding = NO_BIND;

        (*templates)[entry] = tmpl.get();
        _ownedItemTemplates.push_back(std::move(tmpl));
        _registeredItemEntries.push_back(entry);

        Item* item = Item::CreateItem(entry, 1, Caster);
        ASSERT_NE(item, nullptr);
        ASSERT_NE(Caster->EquipItem(uint16((INVENTORY_SLOT_BAG_0 << 8) | slot), item, true), nullptr);
    }

    void RegisterSyntheticRacialIllusion(uint32 displayId, uint32 extraId, uint32 raceId, uint32 sexId)
    {
        auto* display = new CreatureDisplayInfoEntry{};
        display->Displayid = displayId;
        display->ExtendedDisplayInfoID = extraId;
        sCreatureDisplayInfoStore.SetEntry(displayId, display);
        _loadedDisplayIds.push_back(displayId);

        auto* extra = new CreatureDisplayInfoExtraEntry{};
        extra->DisplayRaceID = raceId;
        extra->DisplaySexID = sexId;
        extra->Flags = 1;
        sCreatureDisplayInfoExtraStore.SetEntry(extraId, extra);
        _loadedExtraIds.push_back(extraId);
    }

    static std::vector<WorldPacket> const& SentPackets() { return MirrorImageCapture::Sent; }

    TestPlayer* Viewer = nullptr;
    TestPlayer* Caster = nullptr;
    TestCreature* Clone = nullptr;

private:
    TestCreature* _npcCreator = nullptr;
    bool _casterRegistered = false;
    std::unique_ptr<SpellInfo> _cloneSpell;
    SpellDurationEntry _durationEntry{};
    DBCStorage<CreatureDisplayInfoEntry> _displays{ CreatureDisplayInfofmt };
    DBCStorage<CreatureDisplayInfoExtraEntry> _extras{ CreatureDisplayInfoExtrafmt };
    std::vector<uint32> _loadedDisplayIds;
    std::vector<uint32> _loadedExtraIds;
    std::size_t _oldTemplateSize = 0;
    std::vector<std::unique_ptr<ItemTemplate>> _ownedItemTemplates;
    std::vector<uint32> _registeredItemEntries;
};
}

// cppcheck-suppress syntaxError
TEST_F(MirrorImageDataTest, CreatureCloneSendsShortPacket)
{
    TestCreature* npcCreator = CreateRegisteredNpcCreator(DISPLAY_CREATURE_GUARD);

    ApplyCloneAura(npcCreator, Clone);
    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket packet(SentPackets()[0]);
    ASSERT_EQ(packet.size(), 13u);
    EXPECT_EQ(packet.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(packet.read<uint32>(), DISPLAY_CREATURE_GUARD);
    EXPECT_EQ(packet.read<uint8>(), 0u);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// cppcheck-suppress syntaxError
TEST_F(MirrorImageDataTest, DivergedCasterDisplayUsesCloneDisplayId)
{
    ApplyCloneAura(Caster, Clone);
    ASSERT_EQ(Clone->GetDisplayId(), DISPLAY_HUMAN_MALE);

    // The caster changes form after the clone was created, the gender of the form replaces the one in the unit field
    Caster->SetDisplayId(DISPLAY_BEAR_FORM);
    Caster->SetByteValue(UNIT_FIELD_BYTES_0, 2, GENDER_FEMALE);

    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket packet(SentPackets()[0]);
    ASSERT_EQ(packet.size(), 68u);
    EXPECT_EQ(packet.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(packet.read<uint32>(), DISPLAY_HUMAN_MALE);
    EXPECT_EQ(packet.read<uint8>(), RACE_HUMAN);
    EXPECT_EQ(packet.read<uint8>(), GENDER_MALE);
    EXPECT_EQ(packet.read<uint8>(), CLASS_MAGE);
    EXPECT_EQ(packet.read<uint8>(), TEST_SKIN);
    EXPECT_EQ(packet.read<uint8>(), TEST_FACE);
    EXPECT_EQ(packet.read<uint8>(), TEST_HAIR_STYLE);
    EXPECT_EQ(packet.read<uint8>(), TEST_HAIR_COLOR);
    EXPECT_EQ(packet.read<uint8>(), TEST_FACIAL_HAIR);
    EXPECT_EQ(packet.read<uint32>(), TEST_GUILD_ID);
    for (int i = 0; i < 11; ++i)
        EXPECT_EQ(packet.read<uint32>(), 0u);

    EXPECT_EQ(packet.rpos(), packet.size());
}

// cppcheck-suppress syntaxError
TEST_F(MirrorImageDataTest, PlayerCreatureFormSendsShortPacket)
{
    if (!LoadDisplayDbcEntries({ DISPLAY_BEAR_FORM }))
        GTEST_SKIP() << "AC_DATA_DIR client DBCs not available";

    Caster->SetDisplayId(DISPLAY_BEAR_FORM);
    ApplyCloneAura(Caster, Clone);

    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket packet(SentPackets()[0]);
    ASSERT_EQ(packet.size(), 13u);
    EXPECT_EQ(packet.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(packet.read<uint32>(), DISPLAY_BEAR_FORM);
    EXPECT_EQ(packet.read<uint8>(), 0u);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// cppcheck-suppress syntaxError
TEST_F(MirrorImageDataTest, PlayerNpcCostumeSendsShortPacket)
{
    if (!LoadDisplayDbcEntries({ DISPLAY_PIRATE_MALE }))
        GTEST_SKIP() << "AC_DATA_DIR client DBCs not available";

    Caster->SetDisplayId(DISPLAY_PIRATE_MALE);
    ApplyCloneAura(Caster, Clone);

    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket packet(SentPackets()[0]);
    ASSERT_EQ(packet.size(), 13u);
    EXPECT_EQ(packet.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(packet.read<uint32>(), DISPLAY_PIRATE_MALE);
    EXPECT_EQ(packet.read<uint8>(), 0u);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// cppcheck-suppress syntaxError
TEST_F(MirrorImageDataTest, PlayerCostumeKeepsLookAfterCostumeEnds)
{
    if (!LoadDisplayDbcEntries({ DISPLAY_PIRATE_MALE }))
        GTEST_SKIP() << "AC_DATA_DIR client DBCs not available";

    Caster->SetDisplayId(DISPLAY_PIRATE_MALE);
    ApplyCloneAura(Caster, Clone);
    ASSERT_EQ(Clone->GetDisplayId(), DISPLAY_PIRATE_MALE);

    // Costume ends on the caster while the clone stays in the pirate display.
    Caster->SetDisplayId(DISPLAY_HUMAN_MALE);

    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket packet(SentPackets()[0]);
    ASSERT_EQ(packet.size(), 13u);
    EXPECT_EQ(packet.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(packet.read<uint32>(), DISPLAY_PIRATE_MALE);
    EXPECT_EQ(packet.read<uint8>(), 0u);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// cppcheck-suppress syntaxError
TEST_F(MirrorImageDataTest, PlayerRacialIllusionUsesDisplayExtraRaceAndSex)
{
    if (!LoadDisplayDbcEntries({ DISPLAY_GNOME_ILLUSION }))
        GTEST_SKIP() << "AC_DATA_DIR client DBCs not available";

    Caster->SetDisplayId(DISPLAY_GNOME_ILLUSION);
    ApplyCloneAura(Caster, Clone);

    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket packet(SentPackets()[0]);
    ASSERT_EQ(packet.size(), 68u);
    EXPECT_EQ(packet.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(packet.read<uint32>(), DISPLAY_GNOME_ILLUSION);
    EXPECT_EQ(packet.read<uint8>(), RACE_GNOME);
    EXPECT_EQ(packet.read<uint8>(), GENDER_FEMALE);
    EXPECT_EQ(packet.read<uint8>(), CLASS_MAGE);
    EXPECT_EQ(packet.read<uint8>(), TEST_SKIN);
    EXPECT_EQ(packet.read<uint8>(), TEST_FACE);
    EXPECT_EQ(packet.read<uint8>(), TEST_HAIR_STYLE);
    EXPECT_EQ(packet.read<uint8>(), TEST_HAIR_COLOR);
    EXPECT_EQ(packet.read<uint8>(), TEST_FACIAL_HAIR);
    EXPECT_EQ(packet.read<uint32>(), TEST_GUILD_ID);
    for (int i = 0; i < 11; ++i)
        EXPECT_EQ(packet.read<uint32>(), 0u);

    EXPECT_EQ(packet.rpos(), packet.size());
}

// cppcheck-suppress syntaxError
TEST_F(MirrorImageDataTest, OfflineCreatorUsesSnapshotAppearanceAndItems)
{
    EquipTestItem(TEST_HELM_ENTRY, INVTYPE_HEAD, EQUIPMENT_SLOT_HEAD, TEST_HELM_DISPLAY);
    EquipTestItem(TEST_CHEST_ENTRY, INVTYPE_CHEST, EQUIPMENT_SLOT_CHEST, TEST_CHEST_DISPLAY);
    EquipTestItem(TEST_CLOAK_ENTRY, INVTYPE_CLOAK, EQUIPMENT_SLOT_BACK, TEST_CLOAK_DISPLAY);
    Caster->SetPlayerFlag(PLAYER_FLAGS_HIDE_HELM);
    MirrorImageItemOverride::TargetEntry = TEST_CHEST_ENTRY;
    MirrorImageItemOverride::OverrideDisplay = TEST_CHEST_OVERRIDE;

    ApplyCloneAura(Caster, Clone);
    ASSERT_EQ(Clone->GetDisplayId(), DISPLAY_HUMAN_MALE);

    RemoveCasterFromWorld();
    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket packet(SentPackets()[0]);
    ASSERT_EQ(packet.size(), 68u);
    EXPECT_EQ(packet.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(packet.read<uint32>(), DISPLAY_HUMAN_MALE);
    EXPECT_EQ(packet.read<uint8>(), RACE_HUMAN);
    EXPECT_EQ(packet.read<uint8>(), GENDER_MALE);
    EXPECT_EQ(packet.read<uint8>(), CLASS_MAGE);
    EXPECT_EQ(packet.read<uint8>(), TEST_SKIN);
    EXPECT_EQ(packet.read<uint8>(), TEST_FACE);
    EXPECT_EQ(packet.read<uint8>(), TEST_HAIR_STYLE);
    EXPECT_EQ(packet.read<uint8>(), TEST_HAIR_COLOR);
    EXPECT_EQ(packet.read<uint8>(), TEST_FACIAL_HAIR);
    EXPECT_EQ(packet.read<uint32>(), TEST_GUILD_ID);
    EXPECT_EQ(packet.read<uint32>(), 0u);                  // Head hidden by PLAYER_FLAGS_HIDE_HELM
    EXPECT_EQ(packet.read<uint32>(), 0u);                  // Shoulders
    EXPECT_EQ(packet.read<uint32>(), 0u);                  // Shirt
    EXPECT_EQ(packet.read<uint32>(), TEST_CHEST_OVERRIDE); // Chest overridden by GlobalScript hook
    EXPECT_EQ(packet.read<uint32>(), 0u);                  // Waist
    EXPECT_EQ(packet.read<uint32>(), 0u);                  // Legs
    EXPECT_EQ(packet.read<uint32>(), 0u);                  // Feet
    EXPECT_EQ(packet.read<uint32>(), 0u);                  // Wrists
    EXPECT_EQ(packet.read<uint32>(), 0u);                  // Hands
    EXPECT_EQ(packet.read<uint32>(), TEST_CLOAK_DISPLAY);  // Back
    EXPECT_EQ(packet.read<uint32>(), 0u);                  // Tabard
    EXPECT_EQ(packet.rpos(), packet.size());

    // Temporary display change on the clone sends a short packet, and restoring returns to the snapshot.
    Clone->SetDisplayId(DISPLAY_BEAR_FORM);
    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket shortPacket(SentPackets()[0]);
    ASSERT_EQ(shortPacket.size(), 13u);
    EXPECT_EQ(shortPacket.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(shortPacket.read<uint32>(), DISPLAY_BEAR_FORM);
    EXPECT_EQ(shortPacket.read<uint8>(), 0u);
    EXPECT_EQ(shortPacket.rpos(), shortPacket.size());

    Clone->RestoreDisplayId();
    EXPECT_EQ(Clone->GetDisplayId(), DISPLAY_HUMAN_MALE);

    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket restoredPacket(SentPackets()[0]);
    ASSERT_EQ(restoredPacket.size(), 68u);
    EXPECT_EQ(restoredPacket.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(restoredPacket.read<uint32>(), DISPLAY_HUMAN_MALE);
    EXPECT_EQ(restoredPacket.read<uint8>(), RACE_HUMAN);
}

// cppcheck-suppress syntaxError
TEST_F(MirrorImageDataTest, OfflineCreatorRacialIllusionUsesSnapshotRaceAndSex)
{
    RegisterSyntheticRacialIllusion(DISPLAY_GNOME_ILLUSION, TEST_ILLUSION_EXTRA_ID, RACE_GNOME, GENDER_FEMALE);

    Caster->SetDisplayId(DISPLAY_GNOME_ILLUSION);
    ApplyCloneAura(Caster, Clone);
    RemoveCasterFromWorld();

    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket packet(SentPackets()[0]);
    ASSERT_EQ(packet.size(), 68u);
    EXPECT_EQ(packet.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(packet.read<uint32>(), DISPLAY_GNOME_ILLUSION);
    EXPECT_EQ(packet.read<uint8>(), RACE_GNOME);
    EXPECT_EQ(packet.read<uint8>(), GENDER_FEMALE);
    EXPECT_EQ(packet.read<uint8>(), CLASS_MAGE);
    EXPECT_EQ(packet.read<uint8>(), TEST_SKIN);
    EXPECT_EQ(packet.read<uint8>(), TEST_FACE);
    EXPECT_EQ(packet.read<uint8>(), TEST_HAIR_STYLE);
    EXPECT_EQ(packet.read<uint8>(), TEST_HAIR_COLOR);
    EXPECT_EQ(packet.read<uint8>(), TEST_FACIAL_HAIR);
    EXPECT_EQ(packet.read<uint32>(), TEST_GUILD_ID);
    for (int i = 0; i < 11; ++i)
        EXPECT_EQ(packet.read<uint32>(), 0u);

    EXPECT_EQ(packet.rpos(), packet.size());
}

// cppcheck-suppress syntaxError
TEST_F(MirrorImageDataTest, OfflineCreatureCreatorSendsShortPacketAndRestoresDisplay)
{
    TestCreature* npcCreator = CreateRegisteredNpcCreator(DISPLAY_CREATURE_GUARD);
    Clone->SetNativeDisplayId(DISPLAY_HUMAN_MALE);

    ApplyCloneAura(npcCreator, Clone);

    RemoveNpcCreatorFromWorld();
    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket packet(SentPackets()[0]);
    ASSERT_EQ(packet.size(), 13u);
    EXPECT_EQ(packet.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(packet.read<uint32>(), DISPLAY_CREATURE_GUARD);
    EXPECT_EQ(packet.read<uint8>(), 0u);
    EXPECT_EQ(packet.rpos(), packet.size());

    Clone->SetDisplayId(DISPLAY_BEAR_FORM);
    Clone->RestoreDisplayId();
    EXPECT_EQ(Clone->GetDisplayId(), DISPLAY_CREATURE_GUARD);
}

// cppcheck-suppress syntaxError
TEST_F(MirrorImageDataTest, OnlineCreatorChangesKeepCreationLookAndDisplay)
{
    EquipTestItem(TEST_CHEST_ENTRY, INVTYPE_CHEST, EQUIPMENT_SLOT_CHEST, TEST_CHEST_DISPLAY);
    EquipTestItem(TEST_CLOAK_ENTRY, INVTYPE_CLOAK, EQUIPMENT_SLOT_BACK, TEST_CLOAK_DISPLAY);

    ApplyCloneAura(Caster, Clone);
    ASSERT_EQ(Clone->GetDisplayId(), DISPLAY_HUMAN_MALE);

    // Creator equips a helm, hides cloak, changes guild and shifts form while still on the map
    EquipTestItem(TEST_HELM_ENTRY, INVTYPE_HEAD, EQUIPMENT_SLOT_HEAD, TEST_HELM_DISPLAY);
    Caster->SetPlayerFlag(PLAYER_FLAGS_HIDE_CLOAK);
    Caster->SetUInt32Value(PLAYER_GUILDID, TEST_GUILD_ID + 1);
    Caster->SetDisplayId(DISPLAY_BEAR_FORM);

    Clone->SetDisplayId(DISPLAY_CREATURE_GUARD);
    Clone->RestoreDisplayId();
    EXPECT_EQ(Clone->GetDisplayId(), DISPLAY_HUMAN_MALE);

    RequestMirrorImageData(Clone->GetGUID());

    ASSERT_EQ(SentPackets().size(), 1u);
    WorldPacket packet(SentPackets()[0]);
    ASSERT_EQ(packet.size(), 68u);
    EXPECT_EQ(packet.read<ObjectGuid>(), Clone->GetGUID());
    EXPECT_EQ(packet.read<uint32>(), DISPLAY_HUMAN_MALE);
    EXPECT_EQ(packet.read<uint8>(), RACE_HUMAN);
    EXPECT_EQ(packet.read<uint8>(), GENDER_MALE);
    EXPECT_EQ(packet.read<uint8>(), CLASS_MAGE);
    EXPECT_EQ(packet.read<uint8>(), TEST_SKIN);
    EXPECT_EQ(packet.read<uint8>(), TEST_FACE);
    EXPECT_EQ(packet.read<uint8>(), TEST_HAIR_STYLE);
    EXPECT_EQ(packet.read<uint8>(), TEST_HAIR_COLOR);
    EXPECT_EQ(packet.read<uint8>(), TEST_FACIAL_HAIR);
    EXPECT_EQ(packet.read<uint32>(), TEST_GUILD_ID);
    EXPECT_EQ(packet.read<uint32>(), 0u);                 // Head was empty when cloned
    EXPECT_EQ(packet.read<uint32>(), 0u);                 // Shoulders
    EXPECT_EQ(packet.read<uint32>(), 0u);                 // Shirt
    EXPECT_EQ(packet.read<uint32>(), TEST_CHEST_DISPLAY); // Chest
    EXPECT_EQ(packet.read<uint32>(), 0u);                 // Waist
    EXPECT_EQ(packet.read<uint32>(), 0u);                 // Legs
    EXPECT_EQ(packet.read<uint32>(), 0u);                 // Feet
    EXPECT_EQ(packet.read<uint32>(), 0u);                 // Wrists
    EXPECT_EQ(packet.read<uint32>(), 0u);                 // Hands
    EXPECT_EQ(packet.read<uint32>(), TEST_CLOAK_DISPLAY); // Back was visible when cloned
    EXPECT_EQ(packet.read<uint32>(), 0u);                 // Tabard
    EXPECT_EQ(packet.rpos(), packet.size());
}
