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

#include "DatabaseEnv.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "IntegrationTestFixture.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_BANK_ITEM_ENTRY = 999001;

class GuildScriptInit : public GuildScript
{
public:
    GuildScriptInit() : GuildScript("GuildBankTabSyncScriptInit", {}) { }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildScriptInit();
    }

    inline static GuildScriptInit* Instance = nullptr;
};

class GuildBankPacketCapture : public ServerScript
{
public:
    struct BankListPacket
    {
        WorldSession* Session = nullptr;
        uint8 TabId = 0;
        int32 WithdrawalsRemaining = 0;
        uint8 FullUpdate = 0;
    };

    GuildBankPacketCapture() : ServerScript("GuildBankTabSyncPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != SMSG_GUILD_BANK_LIST)
            return;

        WorldPacket copy(packet);
        uint64 money = 0;
        BankListPacket entry;
        entry.Session = session;
        copy >> money >> entry.TabId >> entry.WithdrawalsRemaining >> entry.FullUpdate;
        BankLists.push_back(entry);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GuildBankPacketCapture();
    }

    static void Clear()
    {
        BankLists.clear();
    }

    static size_t CountBankList(WorldSession* session, uint8 tabId)
    {
        size_t count = 0;
        for (BankListPacket const& entry : BankLists)
            if (entry.Session == session && entry.TabId == tabId)
                ++count;

        return count;
    }

    inline static GuildBankPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<BankListPacket> BankLists;
};

class TestGuild : public Guild
{
public:
    explicit TestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_name = "TestGuild";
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

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class GuildBankTabSyncTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        GuildScriptInit::EnsureRegistered();
        GuildBankPacketCapture::EnsureRegistered();
        GuildBankPacketCapture::Clear();
        GuildBankPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));

        BankItemTemplate.ItemId = TEST_BANK_ITEM_ENTRY;
        BankItemTemplate.Class = ITEM_CLASS_TRADE_GOODS;
        BankItemTemplate.InventoryType = INVTYPE_NON_EQUIP;
        BankItemTemplate.Quality = ITEM_QUALITY_NORMAL;
        BankItemTemplate.Stackable = 20;
        BankItemTemplate.AllowableClass = -1;
        BankItemTemplate.AllowableRace = -1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        OldTemplateSize = templates->size();
        if (templates->size() <= TEST_BANK_ITEM_ENTRY)
            templates->resize(TEST_BANK_ITEM_ENTRY + 1);

        (*templates)[TEST_BANK_ITEM_ENTRY] = &BankItemTemplate;

        Leader = CreatePlayerInAccessor(9901, "GbLeader");
        Member = CreatePlayerInAccessor(9902, "GbMember");
    }

    void TearDown() override
    {
        GuildBankPacketCapture::Capturing = false;
        GuildBankPacketCapture::Clear();

        for (uint32 guildId : RegisteredGuilds)
            sGuildMgr->RemoveGuild(guildId);
        RegisteredGuilds.clear();

        for (TestPlayer* player : AddedPlayers)
        {
            ObjectAccessor::RemoveObject<Player>(player);
            player->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(player->GetGUID());
        }
        AddedPlayers.clear();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_BANK_ITEM_ENTRY] = nullptr;
        templates->resize(OldTemplateSize);

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayerInAccessor(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetSocialForTest(sSocialMgr->LoadFromDB(nullptr, player->GetGUID()));
        ObjectAccessor::AddObject<Player>(player);
        AddedPlayers.push_back(player);
        return player;
    }

    void SetUpGuild(TestGuild& guild)
    {
        guild.AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
        guild.AddRankForTest(GR_OFFICER, "Officer", GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK);
        guild.AddBankTabForTest("Tab 1");
        guild.AddBankTabForTest("Tab 2");
        guild.SetRankTabRightsAndSlotsForTest(GR_GUILDMASTER, 0, GUILD_BANK_RIGHT_FULL, GUILD_WITHDRAW_SLOT_UNLIMITED);
        guild.SetRankTabRightsAndSlotsForTest(GR_GUILDMASTER, 1, GUILD_BANK_RIGHT_FULL, GUILD_WITHDRAW_SLOT_UNLIMITED);
        guild.SetRankTabRightsAndSlotsForTest(GR_OFFICER, 0, GUILD_BANK_RIGHT_DEPOSIT_ITEM, 5);
        guild.SetRankTabRightsAndSlotsForTest(GR_OFFICER, 1, GUILD_BANK_RIGHT_DEPOSIT_ITEM, 5);
        guild.AddMemberForTest(Leader, GR_GUILDMASTER);
        guild.AddMemberForTest(Member, GR_OFFICER);
        Leader->SetInGuild(guild.GetId());
        Member->SetInGuild(guild.GetId());
        guild.PlaceItemInTabForTest(0, 0, Item::CreateItem(TEST_BANK_ITEM_ENTRY, 1, nullptr));
        guild.PlaceItemInTabForTest(1, 0, Item::CreateItem(TEST_BANK_ITEM_ENTRY, 1, nullptr));
        sGuildMgr->AddGuild(&guild);
        RegisteredGuilds.push_back(guild.GetId());
        DrainQueuedCharacterOperations();
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Member = nullptr;
    ItemTemplate BankItemTemplate{};
    std::size_t OldTemplateSize = 0;
    std::vector<TestPlayer*> AddedPlayers;
    std::vector<uint32> RegisteredGuilds;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(GuildBankTabSyncTest, PartialUpdateSkipsUnsyncedTabAndReachesSyncedTab)
{
    TestGuild guild(961);
    SetUpGuild(guild);

    // Member opens the bank (tab 0 synced) without ever opening tab 1.
    guild.SendBankTabsInfo(Member->GetSession(), true);
    GuildBankPacketCapture::Clear();

    // Leader moves an item inside tab 1: Member has not received tab 1 yet.
    guild.SwapItems(Leader, 1, 0, 1, 1, 0);
    EXPECT_EQ(GuildBankPacketCapture::CountBankList(Member->GetSession(), 1), 0u);

    // Once Member requests tab 1 in full, subsequent partial updates on tab 1 are delivered.
    guild.SendBankTabData(Member->GetSession(), 1, true);
    GuildBankPacketCapture::Clear();

    guild.SwapItems(Leader, 1, 1, 1, 2, 0);
    EXPECT_EQ(GuildBankPacketCapture::CountBankList(Member->GetSession(), 1), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(GuildBankTabSyncTest, PermissionsQueryKeepsLiveBankUpdates)
{
    TestGuild guild(962);
    SetUpGuild(guild);

    guild.SendBankTabsInfo(Member->GetSession(), true);
    guild.SendBankTabData(Member->GetSession(), 1, true);

    // Rank edits and promotions make the client query permissions while keeping cached bank tabs.
    guild.SendPermissions(Member->GetSession());
    GuildBankPacketCapture::Clear();

    guild.SwapItems(Leader, 0, 0, 0, 1, 0);
    guild.SwapItems(Leader, 1, 0, 1, 1, 0);

    EXPECT_EQ(GuildBankPacketCapture::CountBankList(Member->GetSession(), 0), 1u);
    EXPECT_EQ(GuildBankPacketCapture::CountBankList(Member->GetSession(), 1), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(GuildBankTabSyncTest, SyncMaskClearsOnWorldEntry)
{
    TestGuild guild(963);
    SetUpGuild(guild);

    // The client asks for this when it enters the world and after a UI reload.
    guild.SendBankTabsInfo(Member->GetSession(), true);
    WorldPacket statusPacket(CMSG_BATTLEFIELD_STATUS, 0);
    Member->GetSession()->HandleBattlefieldStatusOpcode(statusPacket);
    GuildBankPacketCapture::Clear();

    guild.SwapItems(Leader, 0, 0, 0, 1, 0);
    EXPECT_EQ(GuildBankPacketCapture::CountBankList(Member->GetSession(), 0), 0u);
}
