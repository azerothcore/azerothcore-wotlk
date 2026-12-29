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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Optional clashes with them
#include "Corpse.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Group.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/AllGameObjectScript.h"
#include "ScriptDefines/LootScript.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_CONTAINER_ITEM_ID = 900850;
constexpr uint32 TEST_LOOT_ITEM_ID = 900851;
constexpr uint32 TEST_CHEST_ENTRY = 900852;

struct MoneyNotifyEvent
{
    WorldSession* Session = nullptr;
    uint32 Amount = 0;
    uint8 SoleLooter = 0;
};

struct LootResponseEvent
{
    WorldSession* Session = nullptr;
    ObjectGuid LootGuid;
    uint8 LootType = 0;
    uint8 Error = 0;
};

struct EquipErrorEvent
{
    WorldSession* Session = nullptr;
    uint8 Result = 0;
};

class LootMoneyPacketCapture : public ServerScript
{
public:
    LootMoneyPacketCapture() : ServerScript("LootMoneyPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        if (std::find(Sessions.begin(), Sessions.end(), session) == Sessions.end())
            return;

        WorldPacket copy(packet);
        switch (packet.GetOpcode())
        {
            case SMSG_LOOT_MONEY_NOTIFY:
            {
                uint32 amount = 0;
                uint8 sole = 0;
                copy >> amount >> sole;
                MoneyNotifies.push_back({ session, amount, sole });
                break;
            }
            case SMSG_LOOT_CLEAR_MONEY:
                ClearMoneySessions.push_back(session);
                break;
            case SMSG_LOOT_RELEASE_RESPONSE:
            {
                ObjectGuid guid;
                uint8 released = 0;
                copy >> guid >> released;
                if (released)
                    Releases.push_back({ session, guid });

                break;
            }
            case SMSG_LOOT_RESPONSE:
            {
                ObjectGuid guid;
                uint8 lootType = 0;
                uint8 error = 0;
                copy >> guid >> lootType;
                if (lootType == LOOT_NONE && copy.rpos() < copy.size())
                    copy >> error;

                Responses.push_back({ session, guid, lootType, error });
                break;
            }
            case SMSG_INVENTORY_CHANGE_FAILURE:
            {
                uint8 result = 0;
                copy >> result;
                EquipErrors.push_back({ session, result });
                break;
            }
            default:
                break;
        }
    }

    static void Start(std::vector<WorldSession*> sessions)
    {
        static auto* instance = new LootMoneyPacketCapture();
        (void)instance;
        Sessions = std::move(sessions);
        Clear();
        Capturing = true;
    }

    static void Clear()
    {
        MoneyNotifies.clear();
        ClearMoneySessions.clear();
        Releases.clear();
        Responses.clear();
        EquipErrors.clear();
    }

    static void Stop()
    {
        Capturing = false;
        Sessions.clear();
        Clear();
    }

    inline static bool Capturing = false;
    inline static std::vector<WorldSession*> Sessions;
    inline static std::vector<MoneyNotifyEvent> MoneyNotifies;
    inline static std::vector<WorldSession*> ClearMoneySessions;
    inline static std::vector<std::pair<WorldSession*, ObjectGuid>> Releases;
    inline static std::vector<LootResponseEvent> Responses;
    inline static std::vector<EquipErrorEvent> EquipErrors;
};

class LootMoneyHookProbe : public PlayerScript, public LootScript
{
public:
    LootMoneyHookProbe()
        : PlayerScript("LootMoneyHookProbePlayer", { PLAYERHOOK_ON_BEFORE_LOOT_MONEY }),
          LootScript("LootMoneyHookProbeLoot", { LOOTHOOK_ON_LOOT_MONEY })
    { }

    void OnPlayerBeforeLootMoney(Player* /*player*/, Loot* loot) override
    {
        if (!Active)
            return;

        ++BeforeCount;
        if (BonusGold)
            loot->gold += BonusGold;
    }

    void OnLootMoney(Player* /*player*/, uint32 gold) override
    {
        if (!Active)
            return;

        ++AfterCount;
        LastGold = gold;
    }

    static void Start(uint32 bonusGold = 0)
    {
        static auto* instance = new LootMoneyHookProbe();
        (void)instance;
        BeforeCount = 0;
        AfterCount = 0;
        LastGold = 0;
        BonusGold = bonusGold;
        Active = true;
    }

    static void Stop()
    {
        Active = false;
        BeforeCount = 0;
        AfterCount = 0;
        LastGold = 0;
        BonusGold = 0;
    }

    inline static bool Active = false;
    inline static uint32 BeforeCount = 0;
    inline static uint32 AfterCount = 0;
    inline static uint32 LastGold = 0;
    inline static uint32 BonusGold = 0;
};

class TestLootMoneyGroup : public Group
{
public:
    explicit TestLootMoneyGroup(std::vector<Player*> const& members)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(900850);
        m_leaderGuid = members.front()->GetGUID();
        m_groupType = GROUPTYPE_NORMAL;
        m_lootMethod = FREE_FOR_ALL;

        for (Player* member : members)
        {
            m_memberSlots.push_back({ member->GetGUID(), member->GetName(), 0, 0, 0 });
            member->SetGroup(this, 0);
        }
    }
};

class TestLootChestAIScript : public AllGameObjectScript
{
public:
    TestLootChestAIScript() : AllGameObjectScript("TestLootChestAIScript") { }

    GameObjectAI* GetGameObjectAI(GameObject* go) const override
    {
        return go->GetEntry() == TEST_CHEST_ENTRY ? new NullGameObjectAI(go) : nullptr;
    }

    static void EnsureRegistered()
    {
        static auto* instance = new TestLootChestAIScript();
        (void)instance;
    }
};

class TestLootChest : public GameObject
{
public:
    void Init(ObjectGuid::LowType guidLow, GameObjectTemplate const* goInfo, Map* map)
    {
        TestLootChestAIScript::EnsureRegistered();
        Object::_Create(guidLow, goInfo->entry, HighGuid::GameObject);
        SetEntry(goInfo->entry);
        m_goInfo = goInfo;
        SetMap(map);
        Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        SetPhaseMask(1, false);
        SetGoType(GAMEOBJECT_TYPE_CHEST);
        SetGoState(GO_STATE_READY);
        m_lootState = GO_ACTIVATED;
        SetSpawnedByDefault(true);
        AIM_Initialize();
        Object::AddToWorld();
    }

    void Cleanup()
    {
        loot.clear();
        if (IsInWorld())
            Object::RemoveFromWorld();
    }
};

class LootMoneyTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_GROUP_XP_DISTANCE)).WillByDefault(Return(74.0f));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_TRIAL_MONEY_CAP)).WillByDefault(Return(0));

        _containerTemplate = ItemTemplate{};
        _containerTemplate.ItemId = TEST_CONTAINER_ITEM_ID;
        _containerTemplate.Class = ITEM_CLASS_MISC;
        _containerTemplate.InventoryType = INVTYPE_NON_EQUIP;
        _containerTemplate.Quality = ITEM_QUALITY_NORMAL;
        _containerTemplate.Stackable = 1;
        _containerTemplate.Flags = ITEM_FLAG_HAS_LOOT;
        _containerTemplate.AllowableClass = -1;
        _containerTemplate.AllowableRace = -1;

        _lootItemTemplate = ItemTemplate{};
        _lootItemTemplate.ItemId = TEST_LOOT_ITEM_ID;
        _lootItemTemplate.Class = ITEM_CLASS_MISC;
        _lootItemTemplate.InventoryType = INVTYPE_NON_EQUIP;
        _lootItemTemplate.Quality = ITEM_QUALITY_NORMAL;
        _lootItemTemplate.Stackable = 20;
        _lootItemTemplate.AllowableClass = -1;
        _lootItemTemplate.AllowableRace = -1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_LOOT_ITEM_ID)
            templates->resize(TEST_LOOT_ITEM_ID + 1, nullptr);

        (*templates)[TEST_CONTAINER_ITEM_ID] = &_containerTemplate;
        (*templates)[TEST_LOOT_ITEM_ID] = &_lootItemTemplate;

        _chestTemplate = GameObjectTemplate{};
        _chestTemplate.entry = TEST_CHEST_ENTRY;
        _chestTemplate.type = GAMEOBJECT_TYPE_CHEST;
        _chestTemplate.name = "Test Chest";
        _chestTemplate.chest.groupLootRules = 1;

        Looter = CreateMember(908501, "Looter");
        Member = CreateMember(908502, "Member");
        ThirdMember = CreateMember(908503, "ThirdMember");

        Target = CreateTestCreature(908510, 15209, TEST_FACTION_HOSTILE_TO_ALL);
        Target->SetAlive(false);
        Target->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        Target->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
        Target->loot.loot_type = LOOT_CORPSE;
        GetTestMap()->GetObjectsStore().Insert<Creature>(Target->GetGUID(), Target);

        LootMoneyPacketCapture::Start({ Looter->GetSession(), Member->GetSession(), ThirdMember->GetSession() });
    }

    void TearDown() override
    {
        LootMoneyHookProbe::Stop();
        LootMoneyPacketCapture::Stop();

        RemoveCorpseFor(Member);
        RemoveCorpseFor(ThirdMember);

        if (Chest)
        {
            GetTestMap()->GetObjectsStore().Remove<GameObject>(Chest->GetGUID());
            Chest->Cleanup();
            Chest.reset();
        }

        GroupObj.reset();

        Target->loot.clear();
        GetTestMap()->GetObjectsStore().Remove<Creature>(Target->GetGUID());

        for (TestPlayer* player : { Looter, Member, ThirdMember })
        {
            player->SetGroup(nullptr);
            ObjectAccessor::RemoveObject<Player>(player);
        }

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_CONTAINER_ITEM_ID] = nullptr;
        (*templates)[TEST_LOOT_ITEM_ID] = nullptr;
        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateMember(ObjectGuid::LowType guidLow, char const* name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetLevel(80);
        player->SetMoney(0);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    void FormGroup(std::vector<Player*> const& members)
    {
        GroupObj = std::make_unique<TestLootMoneyGroup>(members);
    }

    void MakeReleasedDeadNearLoot(TestPlayer* player, ObjectGuid::LowType corpseGuidLow)
    {
        player->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        auto* corpse = new Corpse(CORPSE_RESURRECTABLE_PVE);
        ASSERT_TRUE(corpse->Create(corpseGuidLow, player));
        GetTestMap()->AddCorpse(corpse);
        corpse->AddToWorld();

        player->setDeathState(DeathState::Dead);
        player->SetHealth(1);
        player->SetPlayerFlag(PLAYER_FLAGS_GHOST);
        player->Relocate(200.0f, 0.0f, 0.0f, 0.0f);
    }

    void RemoveCorpseFor(TestPlayer* player)
    {
        if (!player || !GetTestMap())
            return;

        if (Corpse* corpse = GetTestMap()->GetCorpseByPlayer(player->GetGUID()))
        {
            GetTestMap()->RemoveCorpse(corpse);
            delete corpse;
        }
    }

    TestLootChest* SpawnChest(ObjectGuid::LowType guidLow, uint32 gold)
    {
        Chest = std::make_unique<TestLootChest>();
        Chest->Init(guidLow, &_chestTemplate, GetTestMap());
        Chest->loot.gold = gold;
        GetTestMap()->GetObjectsStore().Insert<GameObject>(Chest->GetGUID(), Chest.get());
        return Chest.get();
    }

    Item* GiveMoneyOnlyContainer(TestPlayer* owner, ObjectGuid::LowType guidLow, uint32 gold)
    {
        Item* container = new Item();
        EXPECT_TRUE(container->Create(guidLow, TEST_CONTAINER_ITEM_ID, owner));
        container->SetCount(1);
        owner->VisualizeItem(INVENTORY_SLOT_ITEM_START, container);

        container->m_lootGenerated = true;
        container->loot.clear();
        container->loot.loot_type = LOOT_CORPSE;
        container->loot.gold = gold;
        return container;
    }

    static void SendLootMoney(TestPlayer* player)
    {
        WorldPacket pkt(CMSG_LOOT_MONEY, 0);
        player->GetSession()->HandleLootMoneyOpcode(pkt);
    }

    static void SendAutostoreLootItem(TestPlayer* player, uint8 slot)
    {
        WorldPacket pkt(CMSG_AUTOSTORE_LOOT_ITEM, 1);
        pkt << slot;
        player->GetSession()->HandleAutostoreLootItemOpcode(pkt);
    }

    TestPlayer* Looter = nullptr;
    TestPlayer* Member = nullptr;
    TestPlayer* ThirdMember = nullptr;
    TestCreature* Target = nullptr;
    std::unique_ptr<TestLootMoneyGroup> GroupObj;
    std::unique_ptr<TestLootChest> Chest;

private:
    ItemTemplate _containerTemplate{};
    ItemTemplate _lootItemTemplate{};
    GameObjectTemplate _chestTemplate{};
    std::size_t _oldTemplateSize = 0;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, ReleasedMemberNearLootReceivesShare)
{
    FormGroup({ Looter, Member });
    MakeReleasedDeadNearLoot(Member, 908520);

    Target->loot.gold = 100;
    Target->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(Target->GetGUID());

    SendLootMoney(Looter);

    EXPECT_EQ(Target->loot.gold, 0u);
    EXPECT_EQ(Looter->GetMoney(), 50u);
    EXPECT_EQ(Member->GetMoney(), 50u);

    ASSERT_EQ(LootMoneyPacketCapture::MoneyNotifies.size(), 2u);
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[0].Amount, 50u);
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[0].SoleLooter, 0u);
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[1].Amount, 50u);
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[1].SoleLooter, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, MemberOutsideAllowedLootersReceivesNoShare)
{
    FormGroup({ Looter, Member });
    Target->AddAllowedLooter(Looter->GetGUID());
    Target->loot.gold = 100;
    Target->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(Target->GetGUID());

    LootMoneyHookProbe::Start(20);
    SendLootMoney(Looter);

    EXPECT_EQ(LootMoneyHookProbe::BeforeCount, 1u);
    EXPECT_EQ(LootMoneyHookProbe::AfterCount, 1u);
    EXPECT_EQ(LootMoneyHookProbe::LastGold, 120u);
    EXPECT_EQ(Target->loot.gold, 0u);
    EXPECT_EQ(Looter->GetMoney(), 120u);
    EXPECT_EQ(Member->GetMoney(), 0u);

    ASSERT_EQ(LootMoneyPacketCapture::MoneyNotifies.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[0].Session, Looter->GetSession());
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[0].Amount, 120u);
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[0].SoleLooter, 1u);
}

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, MemberWithPendingBindReceivesNoShare)
{
    FormGroup({ Looter, Member });
    Member->SetPendingBind(1, 60000);
    Target->loot.gold = 100;
    Target->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(Target->GetGUID());

    SendLootMoney(Looter);

    EXPECT_EQ(Target->loot.gold, 0u);
    EXPECT_EQ(Looter->GetMoney(), 100u);
    EXPECT_EQ(Member->GetMoney(), 0u);

    ASSERT_EQ(LootMoneyPacketCapture::MoneyNotifies.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[0].Session, Looter->GetSession());
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[0].SoleLooter, 1u);
}

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, UnrestrictedChestSharesWithReleasedMemberAndSkipsPendingBind)
{
    FormGroup({ Looter, Member, ThirdMember });
    MakeReleasedDeadNearLoot(Member, 908521);
    ThirdMember->SetPendingBind(1, 60000);

    TestLootChest* chest = SpawnChest(908530, 100);
    ASSERT_TRUE(chest->GetAllowedLooters().empty());
    chest->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(chest->GetGUID());

    SendLootMoney(Looter);

    EXPECT_EQ(chest->loot.gold, 0u);
    EXPECT_EQ(Looter->GetMoney(), 50u);
    EXPECT_EQ(Member->GetMoney(), 50u);
    EXPECT_EQ(ThirdMember->GetMoney(), 0u);
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies.size(), 2u);
}

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, PendingBindCannotOpenCorpseOrGroupLootChest)
{
    Looter->SetPendingBind(1, 60000);
    TestLootChest* chest = SpawnChest(908531, 100);

    EXPECT_FALSE(chest->IsLootAllowedFor(Looter));

    Looter->SendLoot(chest->GetGUID(), LOOT_SKINNING);
    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    ASSERT_EQ(LootMoneyPacketCapture::Responses.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::Responses[0].LootType, LOOT_NONE);
    EXPECT_EQ(LootMoneyPacketCapture::Responses[0].Error, LOOT_ERROR_DIDNT_KILL);

    LootMoneyPacketCapture::Clear();
    Target->SetLootRecipient(Looter, false);
    Target->loot.loot_type = LOOT_NONE;
    Looter->SendLoot(Target->GetGUID(), LOOT_CORPSE);
    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_EQ(Target->loot.loot_type, LOOT_NONE);
    ASSERT_EQ(LootMoneyPacketCapture::Responses.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::Responses[0].LootType, LOOT_NONE);
    EXPECT_EQ(LootMoneyPacketCapture::Responses[0].Error, LOOT_ERROR_DIDNT_KILL);
}

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, MoneyStaysWhenNobodyMayLoot)
{
    FormGroup({ Looter, Member });
    Looter->SetPendingBind(1, 60000);
    Member->SetPendingBind(1, 60000);

    Target->loot.gold = 100;
    Target->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(Target->GetGUID());

    LootMoneyHookProbe::Start();
    SendLootMoney(Looter);

    EXPECT_EQ(Target->loot.gold, 100u);
    EXPECT_EQ(Looter->GetMoney(), 0u);
    EXPECT_EQ(Member->GetMoney(), 0u);
    EXPECT_EQ(LootMoneyHookProbe::BeforeCount, 0u);
    EXPECT_EQ(LootMoneyHookProbe::AfterCount, 0u);
    EXPECT_TRUE(LootMoneyPacketCapture::MoneyNotifies.empty());
    EXPECT_TRUE(LootMoneyPacketCapture::ClearMoneySessions.empty());
    ASSERT_EQ(LootMoneyPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].first, Looter->GetSession());
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].second, Target->GetGUID());
    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_FALSE(Target->loot.HasLooter(Looter->GetGUID()));
}

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, GoldCapKeepsLootMoneyAndContainerSolo)
{
    uint32 const startGold = MAX_MONEY_AMOUNT - 50;
    Looter->SetMoney(startGold);

    Item* container = GiveMoneyOnlyContainer(Looter, 908540, 100);
    ObjectGuid const containerGuid = container->GetGUID();
    Looter->SetLootGUID(containerGuid);

    LootMoneyHookProbe::Start();
    SendLootMoney(Looter);

    EXPECT_EQ(Looter->GetMoney(), startGold);
    EXPECT_EQ(LootMoneyHookProbe::AfterCount, 0u);
    EXPECT_TRUE(LootMoneyPacketCapture::MoneyNotifies.empty());
    EXPECT_TRUE(LootMoneyPacketCapture::ClearMoneySessions.empty());
    ASSERT_EQ(LootMoneyPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::EquipErrors[0].Result, EQUIP_ERR_TOO_MUCH_GOLD);
    ASSERT_EQ(Looter->GetItemByGuid(containerGuid), container);
    EXPECT_EQ(container->loot.gold, 100u);
}

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, GoldCapGroupSkipsCappedMemberNotifyAndKeepsMoneyWhenAllCapped)
{
    FormGroup({ Looter, Member });
    uint32 const capStart = MAX_MONEY_AMOUNT - 10;
    Looter->SetMoney(capStart);
    Member->SetMoney(capStart);

    Target->loot.gold = 100;
    Target->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(Target->GetGUID());

    SendLootMoney(Looter);

    EXPECT_EQ(Target->loot.gold, 100u);
    EXPECT_EQ(Looter->GetMoney(), capStart);
    EXPECT_EQ(Member->GetMoney(), capStart);
    EXPECT_TRUE(LootMoneyPacketCapture::MoneyNotifies.empty());
    EXPECT_TRUE(LootMoneyPacketCapture::ClearMoneySessions.empty());
    EXPECT_EQ(LootMoneyPacketCapture::EquipErrors.size(), 2u);

    // When another eligible member can carry their share, the capped member still gets no loot chat.
    LootMoneyPacketCapture::Clear();
    Member->SetMoney(0);

    SendLootMoney(Looter);

    EXPECT_EQ(Target->loot.gold, 0u);
    EXPECT_EQ(Looter->GetMoney(), capStart);
    EXPECT_EQ(Member->GetMoney(), 50u);
    ASSERT_EQ(LootMoneyPacketCapture::MoneyNotifies.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[0].Session, Member->GetSession());
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[0].Amount, 50u);
    EXPECT_EQ(LootMoneyPacketCapture::MoneyNotifies[0].SoleLooter, 0u);
    ASSERT_EQ(LootMoneyPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::EquipErrors[0].Session, Looter->GetSession());
    EXPECT_EQ(LootMoneyPacketCapture::EquipErrors[0].Result, EQUIP_ERR_TOO_MUCH_GOLD);
    EXPECT_EQ(LootMoneyPacketCapture::ClearMoneySessions.size(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, OutOfRangeCreatureReleasesOpenLootWindow)
{
    Looter->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
    Target->SetAlive(true);
    Target->loot.loot_type = LOOT_PICKPOCKETING;
    Target->loot.gold = 100;
    LootItem item{};
    item.itemid = TEST_LOOT_ITEM_ID;
    item.count = 1;
    Target->loot.items.push_back(item);
    Target->loot.unlootedCount = 1;
    Target->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(Target->GetGUID());

    Target->Relocate(20.0f, 0.0f, 0.0f, 0.0f);
    SendLootMoney(Looter);

    EXPECT_EQ(Target->loot.gold, 100u);
    EXPECT_TRUE(LootMoneyPacketCapture::Responses.empty());
    ASSERT_EQ(LootMoneyPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].second, Target->GetGUID());
    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_FALSE(Target->loot.HasLooter(Looter->GetGUID()));

    LootMoneyPacketCapture::Clear();
    Target->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(Target->GetGUID());
    SendAutostoreLootItem(Looter, 0);

    EXPECT_TRUE(LootMoneyPacketCapture::Responses.empty());
    ASSERT_EQ(LootMoneyPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].second, Target->GetGUID());
    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_FALSE(Target->loot.HasLooter(Looter->GetGUID()));
}

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, GoldCapRestoresHookModifiedGoldAcrossRepeatedClicks)
{
    uint32 const capStart = MAX_MONEY_AMOUNT - 50;
    Looter->SetMoney(capStart);
    Target->loot.gold = 100;
    Target->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(Target->GetGUID());

    LootMoneyHookProbe::Start(20);
    SendLootMoney(Looter);
    EXPECT_EQ(Target->loot.gold, 100u);
    EXPECT_EQ(Looter->GetMoney(), capStart);

    SendLootMoney(Looter);
    EXPECT_EQ(Target->loot.gold, 100u);
    EXPECT_EQ(Looter->GetMoney(), capStart);
    EXPECT_EQ(LootMoneyHookProbe::BeforeCount, 2u);
    EXPECT_EQ(LootMoneyHookProbe::AfterCount, 0u);
    EXPECT_TRUE(LootMoneyPacketCapture::MoneyNotifies.empty());
    EXPECT_TRUE(LootMoneyPacketCapture::ClearMoneySessions.empty());

    // Once the player can carry the gold, the hook applies once to the uninflated amount.
    Looter->SetMoney(0);
    SendLootMoney(Looter);
    EXPECT_EQ(Target->loot.gold, 0u);
    EXPECT_EQ(Looter->GetMoney(), 120u);
    EXPECT_EQ(LootMoneyHookProbe::AfterCount, 1u);
    EXPECT_EQ(LootMoneyHookProbe::LastGold, 120u);
}

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, OutOfRangeChestAndMissingItemReleaseOpenLootWindow)
{
    TestLootChest* chest = SpawnChest(908532, 100);
    chest->Relocate(20.0f, 0.0f, 0.0f, 0.0f);
    chest->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(chest->GetGUID());

    SendLootMoney(Looter);
    EXPECT_EQ(chest->loot.gold, 100u);
    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_FALSE(chest->loot.HasLooter(Looter->GetGUID()));
    ASSERT_EQ(LootMoneyPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].second, chest->GetGUID());

    LootMoneyPacketCapture::Clear();
    chest->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(chest->GetGUID());
    SendAutostoreLootItem(Looter, 0);
    EXPECT_EQ(chest->loot.gold, 100u);
    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_FALSE(chest->loot.HasLooter(Looter->GetGUID()));
    ASSERT_EQ(LootMoneyPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].second, chest->GetGUID());

    ObjectGuid const missingItemGuid = ObjectGuid::Create<HighGuid::Item>(908599);
    LootMoneyPacketCapture::Clear();
    Looter->SetLootGUID(missingItemGuid);
    SendLootMoney(Looter);
    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    ASSERT_EQ(LootMoneyPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].second, missingItemGuid);

    LootMoneyPacketCapture::Clear();
    Looter->SetLootGUID(missingItemGuid);
    SendAutostoreLootItem(Looter, 0);
    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    ASSERT_EQ(LootMoneyPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].second, missingItemGuid);
}

// cppcheck-suppress syntaxError
TEST_F(LootMoneyTest, NonLooterClickClosesOwnWindowWithoutChangingActiveLoot)
{
    // Active looter still has the window open on a finished loot; a second player's old window must not clear it.
    Target->loot.loot_type = LOOT_CORPSE;
    Target->loot.gold = 0;
    Target->loot.unlootedCount = 0;
    Target->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
    Target->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(Target->GetGUID());

    Member->SetLootGUID(Target->GetGUID());
    Member->SetUnitFlag(UNIT_FLAG_LOOTING);
    SendAutostoreLootItem(Member, 0);

    EXPECT_TRUE(Member->GetLootGUID().IsEmpty());
    EXPECT_FALSE(Member->HasUnitFlag(UNIT_FLAG_LOOTING));
    ASSERT_EQ(LootMoneyPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].first, Member->GetSession());
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].second, Target->GetGUID());
    EXPECT_TRUE(Target->HasDynamicFlag(UNIT_DYNFLAG_LOOTABLE));
    EXPECT_EQ(Target->loot.loot_type, LOOT_CORPSE);
    EXPECT_TRUE(Target->loot.HasLooter(Looter->GetGUID()));

    // A non-looter money click must also leave round-robin ownership and remaining loot untouched.
    LootMoneyPacketCapture::Clear();
    Target->loot.gold = 100;
    Target->loot.roundRobinPlayer = Member->GetGUID();
    Member->SetLootGUID(Target->GetGUID());
    Member->SetUnitFlag(UNIT_FLAG_LOOTING);
    SendLootMoney(Member);

    EXPECT_TRUE(Member->GetLootGUID().IsEmpty());
    EXPECT_FALSE(Member->HasUnitFlag(UNIT_FLAG_LOOTING));
    ASSERT_EQ(LootMoneyPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].first, Member->GetSession());
    EXPECT_EQ(LootMoneyPacketCapture::Releases[0].second, Target->GetGUID());
    EXPECT_EQ(Target->loot.gold, 100u);
    EXPECT_EQ(Target->loot.roundRobinPlayer, Member->GetGUID());
    EXPECT_TRUE(Target->loot.HasLooter(Looter->GetGUID()));
}
