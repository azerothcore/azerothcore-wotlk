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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCStructure.h"
#include "GameTime.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "Spell.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TradeData.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_TARGET_ITEM_ENTRY = 900451;
constexpr uint32 TEST_REAGENT_ITEM_ENTRY = 900452;
constexpr uint32 TEST_STAGE_SPELL_ID = 900451;
constexpr uint32 TEST_REAGENT_SPELL_ID = 900452;
constexpr int32 TEST_CAST_TIME_MS = 1500;
constexpr uint8 TEST_CAST_COUNT = 7;

struct CapturedTradeStatus
{
    WorldSession* Session = nullptr;
    uint32 Status = 0;
    uint32 Result = 0;
};

struct CapturedCastFailed
{
    WorldSession* Session = nullptr;
    uint8 CastCount = 0;
    uint32 SpellId = 0;
    uint8 Reason = 0;
    bool HasMisc1 = false;
    uint32 Misc1 = 0;
};

struct CapturedSpellFailedOther
{
    WorldSession* Session = nullptr;
    ObjectGuid Caster;
    uint8 CastCount = 0;
    uint32 SpellId = 0;
    uint8 Reason = 0;
};

class TradeWindowPacketCapture : public ServerScript
{
public:
    TradeWindowPacketCapture() : ServerScript("TradeWindowSpellsPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        WorldPacket copy(packet);
        switch (copy.GetOpcode())
        {
            case SMSG_TRADE_STATUS:
            {
                CapturedTradeStatus ev;
                ev.Session = session;
                copy >> ev.Status;
                if (ev.Status == TRADE_STATUS_CLOSE_WINDOW)
                    copy >> ev.Result;

                Statuses.push_back(ev);
                break;
            }
            case SMSG_CAST_FAILED:
            {
                CapturedCastFailed ev;
                ev.Session = session;
                copy >> ev.CastCount >> ev.SpellId >> ev.Reason;
                if (copy.rpos() + sizeof(uint32) <= copy.size())
                {
                    ev.HasMisc1 = true;
                    copy >> ev.Misc1;
                }

                CastFailed.push_back(ev);
                break;
            }
            case SMSG_SPELL_FAILURE:
                SpellFailureSessions.push_back(session);
                break;
            case SMSG_SPELL_FAILED_OTHER:
            {
                CapturedSpellFailedOther ev;
                ev.Session = session;
                copy >> ev.Caster.ReadAsPacked() >> ev.CastCount >> ev.SpellId >> ev.Reason;
                SpellFailedOther.push_back(ev);
                break;
            }
            default:
                break;
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TradeWindowPacketCapture();
    }

    static void Clear()
    {
        Statuses.clear();
        CastFailed.clear();
        SpellFailureSessions.clear();
        SpellFailedOther.clear();
    }

    static CapturedTradeStatus const* LastStatus(WorldSession const* session, uint32 status)
    {
        for (auto it = Statuses.rbegin(); it != Statuses.rend(); ++it)
            if (it->Session == session && it->Status == status)
                return &(*it);

        return nullptr;
    }

    static std::size_t CountStatuses(WorldSession const* session, uint32 status)
    {
        std::size_t count = 0;
        for (auto const& ev : Statuses)
            if (ev.Session == session && ev.Status == status)
                ++count;

        return count;
    }

    static std::size_t CountSpellFailures(WorldSession const* session)
    {
        std::size_t count = 0;
        for (WorldSession const* s : SpellFailureSessions)
            if (s == session)
                ++count;

        return count;
    }

    static std::vector<CapturedCastFailed> CastFailedFor(WorldSession const* session)
    {
        std::vector<CapturedCastFailed> result;
        for (auto const& ev : CastFailed)
            if (ev.Session == session)
                result.push_back(ev);

        return result;
    }

    static std::vector<CapturedSpellFailedOther> SpellFailedOtherFor(WorldSession const* session)
    {
        std::vector<CapturedSpellFailedOther> result;
        for (auto const& ev : SpellFailedOther)
            if (ev.Session == session)
                result.push_back(ev);

        return result;
    }

    inline static TradeWindowPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedTradeStatus> Statuses;
    inline static std::vector<CapturedCastFailed> CastFailed;
    inline static std::vector<WorldSession*> SpellFailureSessions;
    inline static std::vector<CapturedSpellFailedOther> SpellFailedOther;
};

ItemTemplate MakeItemTemplate(uint32 entry)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_TRADE_GOODS;
    tmpl.SubClass = 0;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Stackable = 20;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    return tmpl;
}

class TradeWindowSpellsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();
        TradeWindowPacketCapture::EnsureRegistered();

        _castTimeEntry.CastTime = TEST_CAST_TIME_MS;

        SpellInfo* stageInfo = SpellInfoBuilder()
            .WithId(TEST_STAGE_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .Build();
        stageInfo->CastTimeEntry = &_castTimeEntry;
        sSpellMgr->SetSpellInfoForTest(TEST_STAGE_SPELL_ID, stageInfo);

        SpellInfo* reagentInfo = SpellInfoBuilder()
            .WithId(TEST_REAGENT_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .Build();
        reagentInfo->Reagent[0] = int32(TEST_REAGENT_ITEM_ENTRY);
        reagentInfo->ReagentCount[0] = 1;
        sSpellMgr->SetSpellInfoForTest(TEST_REAGENT_SPELL_ID, reagentInfo);

        _targetTemplate = MakeItemTemplate(TEST_TARGET_ITEM_ENTRY);
        _reagentTemplate = MakeItemTemplate(TEST_REAGENT_ITEM_ENTRY);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_REAGENT_ITEM_ENTRY)
            templates->resize(TEST_REAGENT_ITEM_ENTRY + 1);

        (*templates)[TEST_TARGET_ITEM_ENTRY] = &_targetTemplate;
        (*templates)[TEST_REAGENT_ITEM_ENTRY] = &_reagentTemplate;

        PlayerA = CreateTestPlayer(9551, "TradeSpellA");
        PlayerB = CreateTestPlayer(9552, "TradeSpellB");
        ConfigurePlayer(PlayerA, "TradeSpellA");
        ConfigurePlayer(PlayerB, "TradeSpellB");

        SocialA = sSocialMgr->LoadFromDB(nullptr, PlayerA->GetGUID());
        SocialB = sSocialMgr->LoadFromDB(nullptr, PlayerB->GetGUID());
        PlayerA->SetSocialForTest(SocialA);
        PlayerB->SetSocialForTest(SocialB);

        TradeWindowPacketCapture::Clear();
        TradeWindowPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        TradeWindowPacketCapture::Capturing = false;
        TradeWindowPacketCapture::Clear();

        if (PlayerA && PlayerA->GetTradeData())
            PlayerA->TradeCancel(false);

        for (TestPlayer* player : { PlayerA, PlayerB })
        {
            if (!player)
                continue;

            player->InterruptNonMeleeSpells(true);
            player->m_Events.KillAllEvents(true);
            player->GetObjectVisibilityContainer().CleanVisibilityReferences();
            player->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(player->GetGUID());
            ObjectAccessor::RemoveObject<Player>(player);
        }

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_TARGET_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_REAGENT_ITEM_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();

        sSpellMgr->SetSpellInfoForTest(TEST_STAGE_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_REAGENT_SPELL_ID, nullptr);
    }

    void ConfigurePlayer(TestPlayer* player, std::string const& name)
    {
        player->SetName(name);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->setTeamId(TEAM_ALLIANCE);
        player->SetLevel(20);
        player->SetFloatValue(UNIT_FIELD_COMBATREACH, DEFAULT_COMBAT_REACH);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(player);
    }

    Item* AddItemToBackpack(TestPlayer* player, uint32 entry, uint32 count)
    {
        ItemPosCountVec dest;
        if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count) != EQUIP_ERR_OK)
            return nullptr;

        return player->StoreNewItem(dest, entry, true);
    }

    void SendInitiateTrade(TestPlayer* from, TestPlayer* to)
    {
        WorldPacket pkt(CMSG_INITIATE_TRADE, 8);
        pkt << to->GetGUID();
        from->GetSession()->HandleInitiateTradeOpcode(pkt);
    }

    void SendBeginTrade(TestPlayer* player)
    {
        WorldPacket pkt(CMSG_BEGIN_TRADE, 0);
        player->GetSession()->HandleBeginTradeOpcode(pkt);
    }

    void SendSetTradeItem(TestPlayer* player, uint8 tradeSlot, Item* item)
    {
        WorldPacket pkt(CMSG_SET_TRADE_ITEM, 3);
        pkt << tradeSlot << item->GetBagSlot() << item->GetSlot();
        player->GetSession()->HandleSetTradeItemOpcode(pkt);
    }

    void SendAcceptTrade(TestPlayer* player, uint32 acceptSeq)
    {
        WorldPacket pkt(CMSG_ACCEPT_TRADE, 4);
        pkt << acceptSeq;
        player->GetSession()->HandleAcceptTradeOpcode(pkt);
    }

    void OpenTrade(TestPlayer* initiator, TestPlayer* target)
    {
        SendInitiateTrade(initiator, target);
        SendBeginTrade(target);
        TradeWindowPacketCapture::Clear();
    }

    TestPlayer* PlayerA = nullptr;
    TestPlayer* PlayerB = nullptr;
    PlayerSocial* SocialA = nullptr;
    PlayerSocial* SocialB = nullptr;

private:
    SpellCastTimesEntry _castTimeEntry{};
    ItemTemplate _targetTemplate{};
    ItemTemplate _reagentTemplate{};
    size_t _oldTemplateSize = 0;
};
}

// Trade initiation and acceptance enforce 3D center-to-center range without combat reach inflation.
// cppcheck-suppress syntaxError
TEST_F(TradeWindowSpellsTest, TradeRangeUses3DCenterDistance)
{
    // 12.5 yd horizontally is beyond TRADE_DISTANCE (11.11 yd) even though combat reach adds 3 yd.
    PlayerB->Relocate(12.5f, 0.0f, 0.0f, 0.0f);
    SendInitiateTrade(PlayerA, PlayerB);
    EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
    EXPECT_NE(TradeWindowPacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_TARGET_TO_FAR), nullptr);

    // 12.5 yd vertically is also out of 3D trade range.
    TradeWindowPacketCapture::Clear();
    PlayerB->Relocate(0.0f, 0.0f, 12.5f, 0.0f);
    SendInitiateTrade(PlayerA, PlayerB);
    EXPECT_EQ(PlayerA->GetTradeData(), nullptr);
    EXPECT_NE(TradeWindowPacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_TARGET_TO_FAR), nullptr);

    // Within 11.11 yd opens normally, then moving out of 3D range rejects accept.
    PlayerB->Relocate(11.0f, 0.0f, 0.0f, 0.0f);
    OpenTrade(PlayerA, PlayerB);
    ASSERT_NE(PlayerA->GetTradeData(), nullptr);

    PlayerB->Relocate(12.5f, 0.0f, 0.0f, 0.0f);
    SendAcceptTrade(PlayerA, PlayerB->GetTradeData()->GetServerStateIndex());
    EXPECT_FALSE(PlayerA->GetTradeData()->IsAccepted());
    EXPECT_NE(TradeWindowPacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_TARGET_TO_FAR), nullptr);

    TradeWindowPacketCapture::Clear();
    PlayerB->Relocate(0.0f, 0.0f, 12.5f, 0.0f);
    SendAcceptTrade(PlayerA, PlayerB->GetTradeData()->GetServerStateIndex());
    EXPECT_FALSE(PlayerA->GetTradeData()->IsAccepted());
    EXPECT_NE(TradeWindowPacketCapture::LastStatus(PlayerA->GetSession(), TRADE_STATUS_TARGET_TO_FAR), nullptr);

    TradeWindowPacketCapture::Clear();
    PlayerB->Relocate(11.0f, 0.0f, 0.0f, 0.0f);
    SendAcceptTrade(PlayerA, PlayerB->GetTradeData()->GetServerStateIndex());
    EXPECT_TRUE(PlayerA->GetTradeData()->IsAccepted());
}

// Staging a cast-time spell in trade ends the cast quietly for other viewers without sending SMSG_SPELL_FAILURE.
// cppcheck-suppress syntaxError
TEST_F(TradeWindowSpellsTest, TradeSpellStagingNotifiesViewersQuietly)
{
    Item* targetItem = AddItemToBackpack(PlayerB, TEST_TARGET_ITEM_ENTRY, 1);
    ASSERT_NE(targetItem, nullptr);

    PlayerB->GetObjectVisibilityContainer().LinkWorldObjectVisibility(PlayerA);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerB, TRADE_SLOT_NONTRADED, targetItem);

    SpellCastTargets targets;
    targets.SetTradeItemTarget(PlayerA);
    Spell* spell = new Spell(PlayerA, sSpellMgr->GetSpellInfo(TEST_STAGE_SPELL_ID), TRIGGERED_NONE);
    spell->m_cast_count = TEST_CAST_COUNT;
    ASSERT_EQ(spell->prepare(&targets), SPELL_CAST_OK);

    PlayerA->m_Events.Update(1);
    TradeWindowPacketCapture::Clear();
    PlayerA->m_Events.Update(TEST_CAST_TIME_MS);

    EXPECT_EQ(PlayerA->GetTradeData()->GetSpell(), TEST_STAGE_SPELL_ID);

    auto casterCastFailed = TradeWindowPacketCapture::CastFailedFor(PlayerA->GetSession());
    ASSERT_EQ(casterCastFailed.size(), 1u);
    EXPECT_EQ(casterCastFailed[0].CastCount, TEST_CAST_COUNT);
    EXPECT_EQ(casterCastFailed[0].SpellId, TEST_STAGE_SPELL_ID);
    EXPECT_EQ(casterCastFailed[0].Reason, uint8(SPELL_FAILED_DONT_REPORT));
    EXPECT_EQ(TradeWindowPacketCapture::CountSpellFailures(PlayerA->GetSession()), 0u);
    EXPECT_TRUE(TradeWindowPacketCapture::SpellFailedOtherFor(PlayerA->GetSession()).empty());

    EXPECT_EQ(TradeWindowPacketCapture::CountSpellFailures(PlayerB->GetSession()), 0u);
    auto viewerFailedOther = TradeWindowPacketCapture::SpellFailedOtherFor(PlayerB->GetSession());
    ASSERT_EQ(viewerFailedOther.size(), 1u);
    EXPECT_EQ(viewerFailedOther[0].Caster, PlayerA->GetGUID());
    EXPECT_EQ(viewerFailedOther[0].CastCount, TEST_CAST_COUNT);
    EXPECT_EQ(viewerFailedOther[0].SpellId, TEST_STAGE_SPELL_ID);
    EXPECT_EQ(viewerFailedOther[0].Reason, uint8(SPELL_FAILED_DONT_REPORT));
}

// Failing the final spell check on trade accept reports the real cast error instead of SPELL_FAILED_DONT_REPORT.
// cppcheck-suppress syntaxError
TEST_F(TradeWindowSpellsTest, AcceptTradeSpellCheckReportsMissingReagent)
{
    Item* reagentItem = AddItemToBackpack(PlayerA, TEST_REAGENT_ITEM_ENTRY, 1);
    Item* targetItem = AddItemToBackpack(PlayerB, TEST_TARGET_ITEM_ENTRY, 1);
    ASSERT_NE(reagentItem, nullptr);
    ASSERT_NE(targetItem, nullptr);

    OpenTrade(PlayerA, PlayerB);
    SendSetTradeItem(PlayerB, TRADE_SLOT_NONTRADED, targetItem);
    SendSetTradeItem(PlayerA, 0, reagentItem);

    // Caster accepts second (my_spell path).
    PlayerA->GetTradeData()->SetSpell(TEST_REAGENT_SPELL_ID);
    TradeWindowPacketCapture::Clear();
    SendAcceptTrade(PlayerB, PlayerA->GetTradeData()->GetServerStateIndex());
    SendAcceptTrade(PlayerA, PlayerB->GetTradeData()->GetServerStateIndex());

    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerA->GetTradeData()->GetSpell(), 0u);
    auto mySpellErrors = TradeWindowPacketCapture::CastFailedFor(PlayerA->GetSession());
    ASSERT_EQ(mySpellErrors.size(), 1u);
    EXPECT_EQ(mySpellErrors[0].SpellId, TEST_REAGENT_SPELL_ID);
    EXPECT_EQ(mySpellErrors[0].Reason, uint8(SPELL_FAILED_REAGENTS));
    EXPECT_TRUE(mySpellErrors[0].HasMisc1);
    EXPECT_EQ(mySpellErrors[0].Misc1, TEST_REAGENT_ITEM_ENTRY);

    // Partner accepts second (his_spell path).
    PlayerA->GetTradeData()->SetSpell(TEST_REAGENT_SPELL_ID);
    TradeWindowPacketCapture::Clear();
    SendAcceptTrade(PlayerA, PlayerB->GetTradeData()->GetServerStateIndex());
    SendAcceptTrade(PlayerB, PlayerA->GetTradeData()->GetServerStateIndex());

    ASSERT_NE(PlayerA->GetTradeData(), nullptr);
    EXPECT_EQ(PlayerA->GetTradeData()->GetSpell(), 0u);
    auto hisSpellErrors = TradeWindowPacketCapture::CastFailedFor(PlayerA->GetSession());
    ASSERT_EQ(hisSpellErrors.size(), 1u);
    EXPECT_EQ(hisSpellErrors[0].SpellId, TEST_REAGENT_SPELL_ID);
    EXPECT_EQ(hisSpellErrors[0].Reason, uint8(SPELL_FAILED_REAGENTS));
    EXPECT_TRUE(hisSpellErrors[0].HasMisc1);
    EXPECT_EQ(hisSpellErrors[0].Misc1, TEST_REAGENT_ITEM_ENTRY);
}
