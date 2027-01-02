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

#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "DBCStore.h"
#include "DBCStructure.h"
#include "Define.h"
#include "MapMgr.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <vector>

extern DBCStorage<PvPDifficultyEntry> sPvPDifficultyStore;

namespace
{
constexpr uint32 TEST_WSG_MAP_ID = 489;
constexpr uint32 TEST_BRACKET_70_ID = 90901;
constexpr uint32 TEST_BRACKET_80_ID = 90902;

std::vector<uint32> ReadBattlegroundListIds(Player* player, BattlegroundTypeId bgTypeId)
{
    WorldPacket data;
    sBattlegroundMgr->BuildBattlegroundListPacket(&data, ObjectGuid::Empty, player, bgTypeId, 0);
    EXPECT_EQ(data.GetOpcode(), SMSG_BATTLEFIELD_LIST);

    uint64 guid = 0;
    uint8 fromWhere = 0;
    uint32 typeId = 0;
    uint8 minLevel = 0;
    uint8 maxLevel = 0;
    uint8 hasWin = 0;
    uint32 winHonor = 0;
    uint32 winArena = 0;
    uint32 lossHonor = 0;
    uint8 isRandom = 0;
    uint32 count = 0;

    data >> guid >> fromWhere >> typeId >> minLevel >> maxLevel;
    data >> hasWin >> winHonor >> winArena >> lossHonor >> isRandom;
    EXPECT_EQ(isRandom, 0u);
    data >> count;

    std::vector<uint32> ids;
    ids.reserve(count);
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 id = 0;
        data >> id;
        ids.push_back(id);
    }

    EXPECT_EQ(data.rpos(), data.size());
    return ids;
}

class BattlegroundClientInstanceIdTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ScriptRegistry<AllBattlegroundScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);

        sBattlegroundMgr->DeleteAllBattlegrounds();

        // Advance past instance ID 0 so created instances do not collide with the template entry.
        (void)sMapMgr->GenerateInstanceId();

        _hadNoneFactory = BattlegroundMgr::bgTypeToTemplate.find(BATTLEGROUND_TYPE_NONE) !=
            BattlegroundMgr::bgTypeToTemplate.end();
        if (_hadNoneFactory)
            _savedNoneFactory = BattlegroundMgr::bgTypeToTemplate[BATTLEGROUND_TYPE_NONE];

        BattlegroundMgr::bgTypeToTemplate[BATTLEGROUND_TYPE_NONE] = [](Battleground* bgTemplate) -> Battleground*
        {
            return new Battleground(*bgTemplate);
        };

        auto* noneTemplate = new Battleground();
        noneTemplate->SetBgTypeID(BATTLEGROUND_TYPE_NONE);
        noneTemplate->SetInstanceID(0);
        noneTemplate->SetMapId(TEST_WSG_MAP_ID);
        sBattlegroundMgr->AddBattleground(noneTemplate);

        auto* wsTemplate = new Battleground();
        wsTemplate->SetBgTypeID(BATTLEGROUND_WS);
        wsTemplate->SetInstanceID(0);
        wsTemplate->SetMapId(TEST_WSG_MAP_ID);
        sBattlegroundMgr->AddBattleground(wsTemplate);

        sPvPDifficultyStore.SetEntry(TEST_BRACKET_70_ID, new PvPDifficultyEntry(TEST_WSG_MAP_ID, 6, 70, 79, 0));
        sPvPDifficultyStore.SetEntry(TEST_BRACKET_80_ID, new PvPDifficultyEntry(TEST_WSG_MAP_ID, 7, 80, 80, 0));
    }

    void TearDown() override
    {
        sBattlegroundMgr->DeleteAllBattlegrounds();

        if (_hadNoneFactory)
            BattlegroundMgr::bgTypeToTemplate[BATTLEGROUND_TYPE_NONE] = _savedNoneFactory;
        else
            BattlegroundMgr::bgTypeToTemplate.erase(BATTLEGROUND_TYPE_NONE);

        sPvPDifficultyStore.SetEntry(TEST_BRACKET_70_ID, nullptr);
        sPvPDifficultyStore.SetEntry(TEST_BRACKET_80_ID, nullptr);

        IntegrationTestFixture::TearDown();
    }

    static Battleground* CreateActiveBg(BattlegroundTypeId bgTypeId, PvPDifficultyEntry const& bracket)
    {
        Battleground* bg = sBattlegroundMgr->CreateNewBattleground(bgTypeId, &bracket, 0, false);
        if (!bg)
            return nullptr;

        // Keep the instance alive across BattlegroundMgr::Update ticks until released.
        bg->IncreaseInvitedCount(TEAM_ALLIANCE);
        sBattlegroundMgr->AddBattleground(bg);
        return bg;
    }

    static void ReleaseAndDeleteBg(Battleground* bg)
    {
        bg->DecreaseInvitedCount(TEAM_ALLIANCE);
        sBattlegroundMgr->Update(BATTLEGROUND_UPDATE_INTERVAL);
    }

private:
    bool _hadNoneFactory = false;
    bgRef _savedNoneFactory = nullptr;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(BattlegroundClientInstanceIdTest, ConcurrentInstancesReceiveDistinctSequentialIds)
{
    PvPDifficultyEntry const* bracket = sPvPDifficultyStore.LookupEntry(TEST_BRACKET_80_ID);
    ASSERT_NE(bracket, nullptr);

    Battleground* bg1 = CreateActiveBg(BATTLEGROUND_WS, *bracket);
    Battleground* bg2 = CreateActiveBg(BATTLEGROUND_WS, *bracket);
    Battleground* bg3 = CreateActiveBg(BATTLEGROUND_WS, *bracket);
    Battleground* bg4 = CreateActiveBg(BATTLEGROUND_WS, *bracket);
    ASSERT_NE(bg1, nullptr);
    ASSERT_NE(bg2, nullptr);
    ASSERT_NE(bg3, nullptr);
    ASSERT_NE(bg4, nullptr);

    EXPECT_EQ(bg1->GetClientInstanceID(), 1u);
    EXPECT_EQ(bg2->GetClientInstanceID(), 2u);
    EXPECT_EQ(bg3->GetClientInstanceID(), 3u);
    EXPECT_EQ(bg4->GetClientInstanceID(), 4u);

    EXPECT_EQ(sBattlegroundMgr->GetBattlegroundThroughClientInstance(1, BATTLEGROUND_WS), bg1);
    EXPECT_EQ(sBattlegroundMgr->GetBattlegroundThroughClientInstance(2, BATTLEGROUND_WS), bg2);
    EXPECT_EQ(sBattlegroundMgr->GetBattlegroundThroughClientInstance(3, BATTLEGROUND_WS), bg3);
    EXPECT_EQ(sBattlegroundMgr->GetBattlegroundThroughClientInstance(4, BATTLEGROUND_WS), bg4);

    TestPlayer* player = CreateTestPlayer(90901, "BgListViewer");
    player->SetLevel(80);
    std::vector<uint32> expected = { 1, 2, 3, 4 };
    EXPECT_EQ(ReadBattlegroundListIds(player, BATTLEGROUND_WS), expected);
}

// cppcheck-suppress syntaxError
TEST_F(BattlegroundClientInstanceIdTest, FreedMiddleAndLowestIdsAreReused)
{
    PvPDifficultyEntry const* bracket = sPvPDifficultyStore.LookupEntry(TEST_BRACKET_80_ID);
    ASSERT_NE(bracket, nullptr);

    Battleground* bg1 = CreateActiveBg(BATTLEGROUND_WS, *bracket);
    Battleground* bg2 = CreateActiveBg(BATTLEGROUND_WS, *bracket);
    Battleground* bg3 = CreateActiveBg(BATTLEGROUND_WS, *bracket);
    ASSERT_NE(bg1, nullptr);
    ASSERT_NE(bg2, nullptr);
    ASSERT_NE(bg3, nullptr);

    EXPECT_EQ(bg1->GetClientInstanceID(), 1u);
    EXPECT_EQ(bg2->GetClientInstanceID(), 2u);
    EXPECT_EQ(bg3->GetClientInstanceID(), 3u);

    TestPlayer* player = CreateTestPlayer(90902, "BgReuseViewer");
    player->SetLevel(80);

    ReleaseAndDeleteBg(bg2);
    std::vector<uint32> afterMiddleFree = { 1, 3 };
    EXPECT_EQ(ReadBattlegroundListIds(player, BATTLEGROUND_WS), afterMiddleFree);

    Battleground* bg4 = CreateActiveBg(BATTLEGROUND_WS, *bracket);
    ASSERT_NE(bg4, nullptr);
    EXPECT_EQ(bg4->GetClientInstanceID(), 2u);

    ReleaseAndDeleteBg(bg1);
    Battleground* bg5 = CreateActiveBg(BATTLEGROUND_WS, *bracket);
    ASSERT_NE(bg5, nullptr);
    EXPECT_EQ(bg5->GetClientInstanceID(), 1u);

    std::vector<uint32> allThree = { 1, 2, 3 };
    EXPECT_EQ(ReadBattlegroundListIds(player, BATTLEGROUND_WS), allThree);
}

// cppcheck-suppress syntaxError
TEST_F(BattlegroundClientInstanceIdTest, SeparateBracketsAllocateSmallestIdsIndependently)
{
    PvPDifficultyEntry const* bracket70 = sPvPDifficultyStore.LookupEntry(TEST_BRACKET_70_ID);
    PvPDifficultyEntry const* bracket80 = sPvPDifficultyStore.LookupEntry(TEST_BRACKET_80_ID);
    ASSERT_NE(bracket70, nullptr);
    ASSERT_NE(bracket80, nullptr);

    Battleground* bg70First = CreateActiveBg(BATTLEGROUND_WS, *bracket70);
    Battleground* bg70Second = CreateActiveBg(BATTLEGROUND_WS, *bracket70);
    Battleground* bg80First = CreateActiveBg(BATTLEGROUND_WS, *bracket80);
    Battleground* bg80Second = CreateActiveBg(BATTLEGROUND_WS, *bracket80);
    ASSERT_NE(bg70First, nullptr);
    ASSERT_NE(bg70Second, nullptr);
    ASSERT_NE(bg80First, nullptr);
    ASSERT_NE(bg80Second, nullptr);

    EXPECT_EQ(bg70First->GetClientInstanceID(), 1u);
    EXPECT_EQ(bg70Second->GetClientInstanceID(), 2u);
    EXPECT_EQ(bg80First->GetClientInstanceID(), 1u);
    EXPECT_EQ(bg80Second->GetClientInstanceID(), 2u);
}
