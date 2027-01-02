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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "DBCStructure.h"
#include "Define.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameObjectData.h"
#include "GameTime.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "LootStore.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllGameObjectScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <cstddef>
#include <ctime>
#include <iterator>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_BOBBER_ENTRY = 900801;
constexpr uint32 TEST_FISH_ITEM_ID = 900802;
constexpr uint32 TEST_FISHING_ZONE = 900803;
constexpr uint32 TEST_FISHING_SPELL_ID = 900804;

class BobberAIScript : public AllGameObjectScript
{
public:
    BobberAIScript() : AllGameObjectScript("FishingBobberTestAIScript") { }

    GameObjectAI* GetGameObjectAI(GameObject* go) const override
    {
        return go->GetEntry() == TEST_BOBBER_ENTRY ? new NullGameObjectAI(go) : nullptr;
    }

    static void EnsureRegistered()
    {
        static auto* instance = new BobberAIScript();
        (void)instance;
    }
};

class BobberPacketCapture : public ServerScript
{
public:
    BobberPacketCapture() : ServerScript("FishingBobberTestPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Capturing && session == TargetSession)
            Packets.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new BobberPacketCapture();
    }

    static void Arm(WorldSession* session)
    {
        TargetSession = session;
        Packets.clear();
        Capturing = true;
    }

    static void Disarm()
    {
        Capturing = false;
        TargetSession = nullptr;
        Packets.clear();
    }

    inline static BobberPacketCapture* Instance = nullptr;
    inline static WorldSession* TargetSession = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Packets;
};

class TestFishingBobber : public GameObject
{
public:
    using GameObject::SendMessageToSet;

    void Init(ObjectGuid::LowType guidLow, GameObjectTemplate const* goInfo, Map* map, Player* owner, LootState state)
    {
        BobberAIScript::EnsureRegistered();
        Object::_Create(guidLow, goInfo->entry, HighGuid::GameObject);
        SetEntry(goInfo->entry);
        m_goInfo = goInfo;
        SetMap(map);
        Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        SetPhaseMask(1, false);
        _zoneId = TEST_FISHING_ZONE;
        _areaId = TEST_FISHING_ZONE;
        _updatePositionData = false;
        SetGoType(GAMEOBJECT_TYPE_FISHINGNODE);
        SetGoState(GO_STATE_READY);
        SetGoAnimProgress(0);
        ReplaceAllGameObjectFlags(GameObjectFlags(0));
        SetSpawnedByDefault(false);
        SetSpellId(TEST_FISHING_SPELL_ID);
        AIM_Initialize();
        SetLootState(state);
        Object::AddToWorld();
        map->GetObjectsStore().Insert<GameObject>(GetGUID(), this);
        owner->AddGameObject(this);
    }

    void SetRespawnAt(time_t timestamp) { m_respawnTime = timestamp; }

    void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override
    {
        SentToSet.push_back(*data);
    }

    void Cleanup(Map* map, Player* owner)
    {
        loot.clear();
        if (GetOwnerGUID() == owner->GetGUID())
            owner->RemoveGameObject(this, false);

        if (map && map->GetGameObject(GetGUID()) == this)
            map->GetObjectsStore().Remove<GameObject>(GetGUID());

        if (IsInWorld())
            Object::RemoveFromWorld();
    }

    mutable std::vector<WorldPacket> SentToSet;
};
} // namespace

class FishingBobberTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();
        BobberAIScript::EnsureRegistered();
        BobberPacketCapture::EnsureRegistered();

        ON_CALL(*GetWorldMock(), getFloatConfig(RATE_FISHING_DROP_AMOUNT)).WillByDefault(Return(1.0f));

        _goInfo = GameObjectTemplate{};
        _goInfo.entry = TEST_BOBBER_ENTRY;
        _goInfo.type = GAMEOBJECT_TYPE_FISHINGNODE;
        std::fill(std::begin(_goInfo.raw.data), std::end(_goInfo.raw.data), 0u);

        _fishTemplate = ItemTemplate{};
        _fishTemplate.ItemId = TEST_FISH_ITEM_ID;
        _fishTemplate.Class = ITEM_CLASS_TRADE_GOODS;
        _fishTemplate.InventoryType = INVTYPE_NON_EQUIP;
        _fishTemplate.Quality = ITEM_QUALITY_NORMAL;
        _fishTemplate.Stackable = 20;
        _fishTemplate.AllowableClass = -1;
        _fishTemplate.AllowableRace = -1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_FISH_ITEM_ID)
            templates->resize(TEST_FISH_ITEM_ID + 1, nullptr);

        _savedFishTemplate = (*templates)[TEST_FISH_ITEM_ID];
        (*templates)[TEST_FISH_ITEM_ID] = &_fishTemplate;

        auto* lootTemplate = new LootTemplate();
        lootTemplate->AddEntry(new LootStoreItem(TEST_FISH_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1));
        LootTemplates_Fishing._lootTemplates[TEST_FISHING_ZONE] = lootTemplate;

        Fisher = CreateTestPlayer(9801, "Fisher");
        Fisher->SetLevel(80);
        Fisher->SetPhaseMask(1, false);
        Fisher->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        Fisher->SetZoneAndAreaForTest(TEST_FISHING_ZONE, TEST_FISHING_ZONE);
        Fisher->GetSkillStatusMap().emplace(SKILL_FISHING, SkillStatusData(0, SKILL_UNCHANGED));
        Fisher->SetUInt32Value(PLAYER_SKILL_INDEX(0), MAKE_PAIR32(SKILL_FISHING, 0));
        Fisher->SetUInt32Value(PLAYER_SKILL_VALUE_INDEX(0), MAKE_SKILL_VALUE(450, 450));
        Fisher->SetUInt32Value(PLAYER_SKILL_BONUS_INDEX(0), 0);
        ObjectAccessor::AddObject<Player>(Fisher);

        BobberPacketCapture::Arm(Fisher->GetSession());
    }

    void TearDown() override
    {
        BobberPacketCapture::Disarm();

        for (std::unique_ptr<TestFishingBobber>& bobber : _bobbers)
            bobber->Cleanup(GetTestMap(), Fisher);

        _bobbers.clear();

        ObjectAccessor::RemoveObject<Player>(Fisher);

        auto itr = LootTemplates_Fishing._lootTemplates.find(TEST_FISHING_ZONE);
        if (itr != LootTemplates_Fishing._lootTemplates.end())
        {
            delete itr->second;
            LootTemplates_Fishing._lootTemplates.erase(itr);
        }

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_FISH_ITEM_ID] = _savedFishTemplate;
        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    TestFishingBobber* CreateBobber(ObjectGuid::LowType guidLow, LootState state)
    {
        auto bobber = std::make_unique<TestFishingBobber>();
        bobber->Init(guidLow, &_goInfo, GetTestMap(), Fisher, state);
        TestFishingBobber* raw = bobber.get();
        _bobbers.push_back(std::move(bobber));
        return raw;
    }

    static std::size_t CountPackets(uint16 opcode)
    {
        return static_cast<std::size_t>(std::count_if(
            BobberPacketCapture::Packets.begin(), BobberPacketCapture::Packets.end(),
            [opcode](WorldPacket const& pkt) { return pkt.GetOpcode() == opcode; }));
    }

    TestPlayer* Fisher = nullptr;

private:
    GameObjectTemplate _goInfo{};
    ItemTemplate _fishTemplate{};
    ItemTemplate* _savedFishTemplate = nullptr;
    std::size_t _oldTemplateSize = 0;
    std::vector<std::unique_ptr<TestFishingBobber>> _bobbers;
};

TEST_F(FishingBobberTest, SplashSendsCustomAnimWithoutChangingStateOrFlags)
{
    TestFishingBobber* bobber = CreateBobber(1, GO_NOT_READY);
    bobber->SetRespawnAt(GameTime::GetGameTime().count() + FISHING_BOBBER_READY_TIME - 1);
    BobberPacketCapture::Packets.clear();

    bobber->Update(50);

    EXPECT_EQ(bobber->getLootState(), GO_READY);
    EXPECT_EQ(bobber->GetGoState(), GO_STATE_READY);
    EXPECT_EQ(bobber->GetGameObjectFlags(), 0u);
    EXPECT_EQ(CountPackets(SMSG_UPDATE_OBJECT), 0u);

    ASSERT_EQ(bobber->SentToSet.size(), 1u);
    WorldPacket& animPacket = bobber->SentToSet[0];
    EXPECT_EQ(animPacket.GetOpcode(), SMSG_GAMEOBJECT_CUSTOM_ANIM);
    ASSERT_EQ(animPacket.size(), 12u);

    ObjectGuid guid;
    uint32 anim = 99;
    animPacket >> guid >> anim;
    EXPECT_EQ(guid, bobber->GetGUID());
    EXPECT_EQ(anim, 0u);
}

TEST_F(FishingBobberTest, UseOnReadyActivatesStateWithoutFlagsAndOpensLoot)
{
    TestFishingBobber* bobber = CreateBobber(2, GO_READY);
    BobberPacketCapture::Packets.clear();

    bobber->Use(Fisher);

    EXPECT_EQ(bobber->getLootState(), GO_ACTIVATED);
    EXPECT_EQ(bobber->GetGoState(), GO_STATE_ACTIVE);
    EXPECT_EQ(bobber->GetGameObjectFlags(), 0u);
    EXPECT_EQ(bobber->loot.items.size(), 1u);
    EXPECT_EQ(CountPackets(SMSG_LOOT_RESPONSE), 1u);
    EXPECT_EQ(CountPackets(SMSG_FISH_NOT_HOOKED), 0u);
}

TEST_F(FishingBobberTest, SecondClickWhileLootOpenIsIgnoredAndKeepsLoot)
{
    TestFishingBobber* bobber = CreateBobber(3, GO_READY);
    BobberPacketCapture::Packets.clear();

    bobber->Use(Fisher);
    ASSERT_EQ(bobber->getLootState(), GO_ACTIVATED);
    ASSERT_EQ(bobber->loot.items.size(), 1u);

    BobberPacketCapture::Packets.clear();
    bobber->Use(Fisher);
    bobber->Update(50);

    EXPECT_EQ(bobber->getLootState(), GO_ACTIVATED);
    EXPECT_EQ(bobber->GetOwnerGUID(), Fisher->GetGUID());
    EXPECT_EQ(bobber->loot.items.size(), 1u);
    EXPECT_EQ(CountPackets(SMSG_FISH_NOT_HOOKED), 0u);

    // Clicking a bobber before it splashes still reports no fish hooked.
    TestFishingBobber* earlyBobber = CreateBobber(4, GO_NOT_READY);
    BobberPacketCapture::Packets.clear();

    earlyBobber->Use(Fisher);

    EXPECT_EQ(earlyBobber->getLootState(), GO_JUST_DEACTIVATED);
    EXPECT_EQ(CountPackets(SMSG_FISH_NOT_HOOKED), 1u);
}
