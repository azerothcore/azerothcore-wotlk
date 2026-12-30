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

#include "AuctionHouseMgr.h"
#include "AuctionHouseSearcher.h"
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "IntegrationTestFixture.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <chrono>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 ENTRY_SLOT0_CHARGES        = 905601;
constexpr uint32 ENTRY_SLOT1_CHARGES        = 905602;
constexpr uint32 ENTRY_SLOT1_EMPTY0_NEG     = 905603;
constexpr uint32 ENTRY_SLOT1_TRIGGER5_NEG   = 905604;
constexpr uint32 ENTRY_SLOT2_CHARGES        = 905605;
constexpr uint32 ENTRY_SLOT2_NEG_CHARGES    = 905606;
constexpr uint32 ENTRY_NO_SPELLS            = 905607;
constexpr uint32 ENTRY_NON_ON_USE_ONLY      = 905608;
constexpr uint32 ENTRY_MAX                  = ENTRY_NON_ON_USE_ONLY;

constexpr int32 SPELL_ON_EQUIP              = 18029;
constexpr int32 SPELL_NO_DELAY              = 53768;
constexpr int32 SPELL_ON_USE                = 31025;

ItemTemplate MakeItemTemplate(uint32 entry, std::string name)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Name1 = std::move(name);
    tmpl.Class = ITEM_CLASS_ARMOR;
    tmpl.InventoryType = INVTYPE_NECK;
    tmpl.Quality = ITEM_QUALITY_RARE;
    tmpl.Stackable = 1;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    return tmpl;
}

class ChargesGuildScriptInit : public GuildScript
{
public:
    ChargesGuildScriptInit() : GuildScript("ItemOnUseChargesGuildScriptInit", {}) { }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ChargesGuildScriptInit();
    }

    inline static ChargesGuildScriptInit* Instance = nullptr;
};

class ChargesPacketCapture : public ServerScript
{
public:
    ChargesPacketCapture() : ServerScript("ItemOnUseChargesPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_AUCTION_OWNER_LIST_RESULT
            || opcode == SMSG_GUILD_BANK_LIST
            || opcode == SMSG_MAIL_LIST_RESULT
            || opcode == SMSG_TRADE_STATUS_EXTENDED)
            Packets.emplace_back(session, WorldPacket(packet));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ChargesPacketCapture();
    }

    static void Clear()
    {
        Packets.clear();
    }

    static WorldPacket const* FindPacket(WorldSession const* session, uint16 opcode)
    {
        for (auto it = Packets.rbegin(); it != Packets.rend(); ++it)
            if (it->first == session && it->second.GetOpcode() == opcode)
                return &it->second;

        return nullptr;
    }

    inline static ChargesPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<std::pair<WorldSession*, WorldPacket>> Packets;
};

class ChargesTestGuild : public Guild
{
public:
    explicit ChargesTestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_name = "ChargesGuild";
        m_bankMoney = 0;
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, 0);
    }

    void SetRankTabRightsAndSlotsForTest(uint8 rankId, uint8 tabId, uint8 rights, uint32 slots)
    {
        m_ranks[rankId].SetBankTabSlotsAndRights(GuildBankRightsAndSlots(tabId, rights, slots), false);
    }

    void AddMemberForTest(Player* player, uint8 rankId)
    {
        ObjectGuid const guid = player->GetGUID();
        auto itr = m_members.emplace(std::piecewise_construct, std::forward_as_tuple(guid.GetCounter()),
            std::forward_as_tuple(m_id, guid, rankId)).first;
        itr->second.SetStats(player);
        itr->second.UpdateLogoutTime();

        if (rankId == GR_GUILDMASTER)
            m_leaderGuid = guid;
    }

    void AddBankTabForTest(std::string_view name)
    {
        uint8 const tabId = uint8(m_bankTabs.size());
        m_bankTabs.emplace_back(m_id, tabId);
        m_bankTabs.back().SetInfo(name, "INV_Misc_QuestionMark");
    }

    void PlaceItemInTabForTest(uint8 tabId, uint8 slotId, Item* item)
    {
        ASSERT_NE(item, nullptr);
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        ASSERT_TRUE(m_bankTabs[tabId].SetItem(trans, slotId, item));
        CharacterDatabase.CommitTransaction(trans);
    }
};

void DrainCharacterQueue()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class ItemOnUseSpellChargesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ChargesGuildScriptInit::EnsureRegistered();
        ChargesPacketCapture::EnsureRegistered();
        ChargesPacketCapture::Clear();
        ChargesPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterQueue();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));

        _tmplSlot0 = MakeItemTemplate(ENTRY_SLOT0_CHARGES, "Slot0Charged");
        _tmplSlot0.Spells[0].SpellId = SPELL_ON_USE;
        _tmplSlot0.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
        _tmplSlot0.Spells[0].SpellCharges = 5;
        _tmplSlot0.Spells[2].SpellId = SPELL_ON_USE;
        _tmplSlot0.Spells[2].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
        _tmplSlot0.Spells[2].SpellCharges = 7;

        _tmplSlot1 = MakeItemTemplate(ENTRY_SLOT1_CHARGES, "Slot1Charged");
        _tmplSlot1.Spells[0].SpellId = SPELL_ON_EQUIP;
        _tmplSlot1.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_EQUIP;
        _tmplSlot1.Spells[0].SpellCharges = 0;
        _tmplSlot1.Spells[1].SpellId = SPELL_ON_USE;
        _tmplSlot1.Spells[1].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
        _tmplSlot1.Spells[1].SpellCharges = 10;

        _tmplSlot1Empty0Neg = MakeItemTemplate(ENTRY_SLOT1_EMPTY0_NEG, "Slot1Empty0Neg");
        _tmplSlot1Empty0Neg.Spells[1].SpellId = SPELL_ON_USE;
        _tmplSlot1Empty0Neg.Spells[1].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
        _tmplSlot1Empty0Neg.Spells[1].SpellCharges = -1;

        _tmplSlot1Trigger5Neg = MakeItemTemplate(ENTRY_SLOT1_TRIGGER5_NEG, "Slot1Trigger5Neg");
        _tmplSlot1Trigger5Neg.Spells[0].SpellId = SPELL_NO_DELAY;
        _tmplSlot1Trigger5Neg.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_NO_DELAY_USE;
        _tmplSlot1Trigger5Neg.Spells[0].SpellCharges = 0;
        _tmplSlot1Trigger5Neg.Spells[1].SpellId = SPELL_ON_USE;
        _tmplSlot1Trigger5Neg.Spells[1].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
        _tmplSlot1Trigger5Neg.Spells[1].SpellCharges = -1;

        _tmplSlot2 = MakeItemTemplate(ENTRY_SLOT2_CHARGES, "Slot2Charged");
        _tmplSlot2.Spells[0].SpellId = SPELL_ON_EQUIP;
        _tmplSlot2.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_EQUIP;
        _tmplSlot2.Spells[1].SpellId = SPELL_ON_EQUIP;
        _tmplSlot2.Spells[1].SpellTrigger = ITEM_SPELLTRIGGER_ON_EQUIP;
        _tmplSlot2.Spells[2].SpellId = SPELL_ON_USE;
        _tmplSlot2.Spells[2].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
        _tmplSlot2.Spells[2].SpellCharges = 10;

        _tmplSlot2Neg = MakeItemTemplate(ENTRY_SLOT2_NEG_CHARGES, "Slot2NegCharged");
        _tmplSlot2Neg.Spells[0].SpellId = SPELL_ON_EQUIP;
        _tmplSlot2Neg.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_EQUIP;
        _tmplSlot2Neg.Spells[2].SpellId = SPELL_ON_USE;
        _tmplSlot2Neg.Spells[2].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
        _tmplSlot2Neg.Spells[2].SpellCharges = -5;

        _tmplNoSpells = MakeItemTemplate(ENTRY_NO_SPELLS, "NoSpells");
        _tmplNoSpells.Spells[0].SpellCharges = -4;

        _tmplNonOnUse = MakeItemTemplate(ENTRY_NON_ON_USE_ONLY, "NonOnUseOnly");
        _tmplNonOnUse.Spells[0].SpellId = SPELL_NO_DELAY;
        _tmplNonOnUse.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_NO_DELAY_USE;
        _tmplNonOnUse.Spells[0].SpellCharges = -1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= ENTRY_MAX)
            templates->resize(ENTRY_MAX + 1);

        (*templates)[ENTRY_SLOT0_CHARGES] = &_tmplSlot0;
        (*templates)[ENTRY_SLOT1_CHARGES] = &_tmplSlot1;
        (*templates)[ENTRY_SLOT1_EMPTY0_NEG] = &_tmplSlot1Empty0Neg;
        (*templates)[ENTRY_SLOT1_TRIGGER5_NEG] = &_tmplSlot1Trigger5Neg;
        (*templates)[ENTRY_SLOT2_CHARGES] = &_tmplSlot2;
        (*templates)[ENTRY_SLOT2_NEG_CHARGES] = &_tmplSlot2Neg;
        (*templates)[ENTRY_NO_SPELLS] = &_tmplNoSpells;
        (*templates)[ENTRY_NON_ON_USE_ONLY] = &_tmplNonOnUse;

        PlayerA = CreateConfiguredPlayer(9701, "ChargesPlayerA");
        PlayerB = CreateConfiguredPlayer(9702, "ChargesPlayerB");
    }

    void TearDown() override
    {
        ChargesPacketCapture::Capturing = false;
        ChargesPacketCapture::Clear();

        if (PlayerA && PlayerA->GetTradeData())
            PlayerA->TradeCancel(false);

        for (uint32 guildId : _registeredGuilds)
            sGuildMgr->RemoveGuild(guildId);
        _registeredGuilds.clear();

        for (TestPlayer* player : _addedPlayers)
        {
            sCharacterCache->DeleteCharacterCacheEntry(player->GetGUID(), player->GetName());
            player->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(player->GetGUID());
            ObjectAccessor::RemoveObject<Player>(player);
        }
        _addedPlayers.clear();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 entry = ENTRY_SLOT0_CHARGES; entry <= ENTRY_MAX; ++entry)
            (*templates)[entry] = nullptr;
        templates->resize(_oldTemplateSize);

        DrainCharacterQueue();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateConfiguredPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->setTeamId(TEAM_ALLIANCE);
        player->SetLevel(80);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        player->SetSocialForTest(sSocialMgr->LoadFromDB(nullptr, player->GetGUID()));
        ObjectAccessor::AddObject<Player>(player);
        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), player->GetSession()->GetAccountId(),
            name, GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);
        _addedPlayers.push_back(player);
        return player;
    }

    Item* AddItemToBackpack(TestPlayer* player, uint32 entry)
    {
        ItemPosCountVec dest;
        if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) != EQUIP_ERR_OK)
            return nullptr;

        return player->StoreNewItem(dest, entry, true);
    }

    TestPlayer* PlayerA = nullptr;
    TestPlayer* PlayerB = nullptr;

private:
    ItemTemplate _tmplSlot0{};
    ItemTemplate _tmplSlot1{};
    ItemTemplate _tmplSlot1Empty0Neg{};
    ItemTemplate _tmplSlot1Trigger5Neg{};
    ItemTemplate _tmplSlot2{};
    ItemTemplate _tmplSlot2Neg{};
    ItemTemplate _tmplNoSpells{};
    ItemTemplate _tmplNonOnUse{};
    std::size_t _oldTemplateSize = 0;
    std::vector<TestPlayer*> _addedPlayers;
    std::vector<uint32> _registeredGuilds;

protected:
    void RegisterGuild(ChargesTestGuild& guild)
    {
        sGuildMgr->AddGuild(&guild);
        _registeredGuilds.push_back(guild.GetId());
    }
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(ItemOnUseSpellChargesTest, GetOnUseSpellChargesReadsFirstOnUseSlot)
{
    std::unique_ptr<Item> slot0(Item::CreateItem(ENTRY_SLOT0_CHARGES, 1, nullptr));
    std::unique_ptr<Item> slot1(Item::CreateItem(ENTRY_SLOT1_CHARGES, 1, nullptr));
    std::unique_ptr<Item> slot1Empty0(Item::CreateItem(ENTRY_SLOT1_EMPTY0_NEG, 1, nullptr));
    std::unique_ptr<Item> slot1Trigger5(Item::CreateItem(ENTRY_SLOT1_TRIGGER5_NEG, 1, nullptr));
    std::unique_ptr<Item> slot2(Item::CreateItem(ENTRY_SLOT2_CHARGES, 1, nullptr));
    std::unique_ptr<Item> noSpells(Item::CreateItem(ENTRY_NO_SPELLS, 1, nullptr));
    std::unique_ptr<Item> nonOnUse(Item::CreateItem(ENTRY_NON_ON_USE_ONLY, 1, nullptr));

    ASSERT_NE(slot0, nullptr);
    ASSERT_NE(slot1, nullptr);
    ASSERT_NE(slot1Empty0, nullptr);
    ASSERT_NE(slot1Trigger5, nullptr);
    ASSERT_NE(slot2, nullptr);
    ASSERT_NE(noSpells, nullptr);
    ASSERT_NE(nonOnUse, nullptr);

    EXPECT_EQ(slot0->GetOnUseSpellCharges(), 5);
    EXPECT_EQ(slot1->GetOnUseSpellCharges(), 10);
    EXPECT_EQ(slot1Empty0->GetOnUseSpellCharges(), -1);
    EXPECT_EQ(slot1Trigger5->GetOnUseSpellCharges(), -1);
    EXPECT_EQ(slot2->GetOnUseSpellCharges(), 10);
    EXPECT_EQ(noSpells->GetOnUseSpellCharges(), 0);
    EXPECT_EQ(nonOnUse->GetOnUseSpellCharges(), 0);

    slot1->SetSpellCharges(1, 0);
    EXPECT_EQ(slot1->GetOnUseSpellCharges(), 0);
}

// cppcheck-suppress syntaxError
TEST_F(ItemOnUseSpellChargesTest, AuctionListSendsOnUseSpellChargesFromLaterSlot)
{
    std::unique_ptr<Item> item(Item::CreateItem(ENTRY_SLOT1_CHARGES, 1, PlayerA));
    ASSERT_NE(item, nullptr);

    sAuctionMgr->AddAItem(item.get());

    AuctionEntry entry{};
    entry.Id = 90561;
    entry.houseId = AuctionHouseId::Alliance;
    entry.item_guid = item->GetGUID();
    entry.item_template = ENTRY_SLOT1_CHARGES;
    entry.owner = PlayerA->GetGUID();
    entry.startbid = 100;
    entry.buyout = 500;
    entry.expire_time = GameTime::GetGameTime().count() + HOUR;

    // After the first use of sAuctionMgr: its own searcher must not start a thread for the rest of the tests
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_AUCTIONHOUSE_WORKERTHREADS)).WillByDefault(Return(1));
    AuctionHouseSearcher searcher;
    searcher.AddAuction(&entry);
    searcher.QueueSearchRequest(new AuctionSearchOwnerListRequest(AuctionHouseFaction::Alliance, PlayerA->GetGUID()));

    WorldPacket const* pkt = nullptr;
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!pkt && std::chrono::steady_clock::now() < deadline)
    {
        searcher.Update();
        pkt = ChargesPacketCapture::FindPacket(PlayerA->GetSession(), SMSG_AUCTION_OWNER_LIST_RESULT);
        if (!pkt)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    sAuctionMgr->RemoveAItem(item->GetGUID(), false);
    ASSERT_NE(pkt, nullptr);

    WorldPacket copy(*pkt);
    uint32 count = 0;
    uint32 auctionId = 0;
    uint32 itemEntry = 0;
    copy >> count >> auctionId >> itemEntry;
    ASSERT_EQ(count, 1u);
    EXPECT_EQ(itemEntry, ENTRY_SLOT1_CHARGES);

    for (uint8 slot = 0; slot < MAX_INSPECTED_ENCHANTMENT_SLOT; ++slot)
    {
        uint32 enchId = 0;
        uint32 enchDur = 0;
        uint32 enchCharges = 0;
        copy >> enchId >> enchDur >> enchCharges;
    }

    int32 randomProp = 0;
    uint32 suffixFactor = 0;
    uint32 stackCount = 0;
    uint32 spellCharges = 0;
    copy >> randomProp >> suffixFactor >> stackCount >> spellCharges;
    EXPECT_EQ(int32(spellCharges), 10);
}

// cppcheck-suppress syntaxError
TEST_F(ItemOnUseSpellChargesTest, GuildBankListSendsAbsOnUseSpellChargesFromLaterSlot)
{
    ChargesTestGuild guild(971);
    guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
    guild.AddBankTabForTest("Tab 1");
    guild.SetRankTabRightsAndSlotsForTest(GR_GUILDMASTER, 0, GUILD_BANK_RIGHT_FULL, GUILD_WITHDRAW_SLOT_UNLIMITED);
    guild.AddMemberForTest(PlayerA, GR_GUILDMASTER);
    PlayerA->SetInGuild(guild.GetId());
    guild.PlaceItemInTabForTest(0, 0, Item::CreateItem(ENTRY_SLOT1_CHARGES, 1, nullptr));
    guild.PlaceItemInTabForTest(0, 1, Item::CreateItem(ENTRY_SLOT2_NEG_CHARGES, 1, nullptr));
    RegisterGuild(guild);
    DrainCharacterQueue();

    ChargesPacketCapture::Clear();
    guild.SendBankTabData(PlayerA->GetSession(), 0, true);

    WorldPacket const* pkt = ChargesPacketCapture::FindPacket(PlayerA->GetSession(), SMSG_GUILD_BANK_LIST);
    ASSERT_NE(pkt, nullptr);

    WorldPacket copy(*pkt);
    uint64 money = 0;
    uint8 tab = 0;
    int32 withdrawals = 0;
    uint8 fullUpdate = 0;
    uint8 tabCount = 0;
    copy >> money >> tab >> withdrawals >> fullUpdate >> tabCount;
    for (uint8 i = 0; i < tabCount; ++i)
    {
        std::string tabName;
        std::string tabIcon;
        copy >> tabName >> tabIcon;
    }

    uint8 itemCount = 0;
    copy >> itemCount;
    ASSERT_EQ(itemCount, 2u);

    std::vector<uint8> chargesBySlot(2, 0);
    for (uint8 i = 0; i < itemCount; ++i)
    {
        uint8 slot = 0;
        uint32 itemId = 0;
        int32 flags = 0;
        int32 randProp = 0;
        int32 count = 0;
        int32 enchantId = 0;
        uint8 charges = 0;
        uint8 socketCount = 0;
        copy >> slot >> itemId >> flags >> randProp >> count >> enchantId >> charges >> socketCount;
        ASSERT_LT(slot, 2u);
        chargesBySlot[slot] = charges;
    }

    EXPECT_EQ(chargesBySlot[0], 10u);
    EXPECT_EQ(chargesBySlot[1], 5u);
}

// cppcheck-suppress syntaxError
TEST_F(ItemOnUseSpellChargesTest, MailListSendsSignedOnUseSpellChargesFromLaterSlot)
{
    Item* posItem = Item::CreateItem(ENTRY_SLOT1_CHARGES, 1, PlayerA);
    Item* negItem = Item::CreateItem(ENTRY_SLOT2_NEG_CHARGES, 1, PlayerA);
    ASSERT_NE(posItem, nullptr);
    ASSERT_NE(negItem, nullptr);

    PlayerA->AddMItem(posItem);
    PlayerA->AddMItem(negItem);

    time_t const now = GameTime::GetGameTime().count();
    Mail* mail = new Mail();
    mail->messageID = 90562;
    mail->messageType = MAIL_NORMAL;
    mail->stationery = MAIL_STATIONERY_DEFAULT;
    mail->sender = PlayerB->GetGUID().GetCounter();
    mail->receiver = PlayerA->GetGUID().GetCounter();
    mail->subject = "Neck";
    mail->body = "";
    mail->expire_time = now + 30 * DAY;
    mail->deliver_time = now - 10;
    mail->state = MAIL_STATE_UNCHANGED;
    mail->AddItem(posItem->GetGUID().GetCounter(), ENTRY_SLOT1_CHARGES);
    mail->AddItem(negItem->GetGUID().GetCounter(), ENTRY_SLOT2_NEG_CHARGES);
    PlayerA->AddMail(mail);

    ChargesPacketCapture::Clear();
    PlayerA->GetSession()->SendMailList(false);

    WorldPacket const* pkt = ChargesPacketCapture::FindPacket(PlayerA->GetSession(), SMSG_MAIL_LIST_RESULT);
    ASSERT_NE(pkt, nullptr);

    WorldPacket copy(*pkt);
    uint32 realCount = 0;
    uint8 mailsCount = 0;
    uint16 msgSize = 0;
    uint32 msgId = 0;
    uint8 msgType = 0;
    ObjectGuid senderGuid;
    uint32 cod = 0;
    uint32 unk = 0;
    uint32 stationery = 0;
    uint32 money = 0;
    uint32 checked = 0;
    float timeLeft = 0.0f;
    uint32 mailTemplateId = 0;
    std::string subject;
    std::string body;
    uint8 itemCount = 0;

    copy >> realCount >> mailsCount >> msgSize >> msgId >> msgType >> senderGuid >> cod >> unk >> stationery >> money
         >> checked >> timeLeft >> mailTemplateId >> subject >> body >> itemCount;
    ASSERT_EQ(mailsCount, 1u);
    ASSERT_EQ(itemCount, 2u);

    std::vector<int32> parsedCharges;
    for (uint8 i = 0; i < itemCount; ++i)
    {
        uint8 index = 0;
        uint32 guidLow = 0;
        uint32 entry = 0;
        copy >> index >> guidLow >> entry;
        for (uint8 j = 0; j < MAX_INSPECTED_ENCHANTMENT_SLOT; ++j)
        {
            uint32 enchId = 0;
            uint32 enchDur = 0;
            uint32 enchCharges = 0;
            copy >> enchId >> enchDur >> enchCharges;
        }

        int32 randProp = 0;
        uint32 suffixFactor = 0;
        uint32 stackCount = 0;
        uint32 charges = 0;
        uint32 maxDur = 0;
        uint32 dur = 0;
        uint8 unkByte = 0;
        copy >> randProp >> suffixFactor >> stackCount >> charges >> maxDur >> dur >> unkByte;
        parsedCharges.push_back(int32(charges));
    }

    EXPECT_EQ(parsedCharges[0], 10);
    EXPECT_EQ(parsedCharges[1], -5);
}

// cppcheck-suppress syntaxError
TEST_F(ItemOnUseSpellChargesTest, TradeUpdateSendsSignedOnUseSpellChargesFromLaterSlot)
{
    Item* posItem = AddItemToBackpack(PlayerA, ENTRY_SLOT1_CHARGES);
    Item* negItem = AddItemToBackpack(PlayerA, ENTRY_SLOT1_EMPTY0_NEG);
    ASSERT_NE(posItem, nullptr);
    ASSERT_NE(negItem, nullptr);

    WorldPacket initPkt(CMSG_INITIATE_TRADE, 8);
    initPkt << PlayerB->GetGUID();
    PlayerA->GetSession()->HandleInitiateTradeOpcode(initPkt);

    WorldPacket beginPkt(CMSG_BEGIN_TRADE, 0);
    PlayerB->GetSession()->HandleBeginTradeOpcode(beginPkt);
    ChargesPacketCapture::Clear();

    WorldPacket setSlot0(CMSG_SET_TRADE_ITEM, 3);
    setSlot0 << uint8(0) << posItem->GetBagSlot() << posItem->GetSlot();
    PlayerA->GetSession()->HandleSetTradeItemOpcode(setSlot0);

    WorldPacket setSlot1(CMSG_SET_TRADE_ITEM, 3);
    setSlot1 << uint8(1) << negItem->GetBagSlot() << negItem->GetSlot();
    PlayerA->GetSession()->HandleSetTradeItemOpcode(setSlot1);

    WorldPacket const* pkt = ChargesPacketCapture::FindPacket(PlayerB->GetSession(), SMSG_TRADE_STATUS_EXTENDED);
    ASSERT_NE(pkt, nullptr);

    WorldPacket copy(*pkt);
    uint8 traderData = 0;
    uint32 tradeId = 0;
    uint32 clientSeq = 0;
    uint32 serverSeq = 0;
    uint32 money = 0;
    uint32 spell = 0;
    copy >> traderData >> tradeId >> clientSeq >> serverSeq >> money >> spell;
    ASSERT_EQ(traderData, 1u);

    std::vector<int32> slotCharges(TRADE_SLOT_COUNT, 0);
    for (uint8 i = 0; i < TRADE_SLOT_COUNT; ++i)
    {
        uint8 slot = 0;
        uint32 entry = 0;
        uint32 displayId = 0;
        uint32 count = 0;
        uint32 wrapped = 0;
        ObjectGuid giftCreator;
        uint32 permEnchant = 0;
        uint32 gem0 = 0;
        uint32 gem1 = 0;
        uint32 gem2 = 0;
        ObjectGuid creator;
        uint32 charges = 0;
        uint32 suffixFactor = 0;
        int32 randProp = 0;
        uint32 lockId = 0;
        uint32 maxDur = 0;
        uint32 dur = 0;
        copy >> slot >> entry >> displayId >> count >> wrapped >> giftCreator >> permEnchant
             >> gem0 >> gem1 >> gem2 >> creator >> charges >> suffixFactor >> randProp >> lockId >> maxDur >> dur;
        slotCharges[slot] = int32(charges);
    }

    EXPECT_EQ(slotCharges[0], 10);
    EXPECT_EQ(slotCharges[1], -1);
}
