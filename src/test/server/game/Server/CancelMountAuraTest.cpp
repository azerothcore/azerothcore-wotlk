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

#include "Common.h"
#include "Define.h"
#include "IntegrationTestFixture.h"
#include "Language.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "TestPlayer.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <gtest/gtest.h>
#include <vector>

namespace
{
class CancelMountAuraPacketCapture : public ServerScript
{
public:
    CancelMountAuraPacketCapture()
        : ServerScript("CancelMountAuraPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != _session)
            return;

        _sentOpcodes.push_back(packet.GetOpcode());
    }

    static void Start(WorldSession* session)
    {
        if (!_instance)
            _instance = new CancelMountAuraPacketCapture();

        _session = session;
        _sentOpcodes.clear();
    }

    static void Stop()
    {
        _session = nullptr;
        _sentOpcodes.clear();
    }

    static std::vector<uint16> const& GetSentOpcodes() { return _sentOpcodes; }

private:
    inline static CancelMountAuraPacketCapture* _instance = nullptr;
    inline static WorldSession* _session = nullptr;
    inline static std::vector<uint16> _sentOpcodes;
};

class CancelMountAuraTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        sObjectMgr->AddAcoreStringForTest(LANG_CHAR_NON_MOUNTED, LOCALE_enUS,
            "You are not mounted so you can't dismount.");
        sObjectMgr->AddAcoreStringForTest(LANG_YOU_IN_FLIGHT, LOCALE_enUS, "You are in flight.");

        _player = CreateTestPlayer(1, "MountTester");
        CancelMountAuraPacketCapture::Start(_player->GetSession());
    }

    void TearDown() override
    {
        CancelMountAuraPacketCapture::Stop();
        sObjectMgr->RemoveAcoreStringForTest(LANG_CHAR_NON_MOUNTED);
        sObjectMgr->RemoveAcoreStringForTest(LANG_YOU_IN_FLIGHT);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* GetPlayer() { return _player; }

private:
    TestPlayer* _player = nullptr;
};
}

TEST_F(CancelMountAuraTest, UnmountedPlayerReceivesNoPacket)
{
    ASSERT_FALSE(GetPlayer()->IsMounted());

    WorldPacket pkt(CMSG_CANCEL_MOUNT_AURA, 0);
    GetPlayer()->GetSession()->HandleCancelMountAuraOpcode(pkt);

    EXPECT_TRUE(CancelMountAuraPacketCapture::GetSentOpcodes().empty());
}

TEST_F(CancelMountAuraTest, InFlightPlayerReceivesNoPacketAndStaysMounted)
{
    GetPlayer()->SetUnitFlag(UNIT_FLAG_MOUNT);
    GetPlayer()->AddUnitState(UNIT_STATE_IN_FLIGHT);
    ASSERT_TRUE(GetPlayer()->IsMounted());
    ASSERT_TRUE(GetPlayer()->IsInFlight());

    WorldPacket pkt(CMSG_CANCEL_MOUNT_AURA, 0);
    GetPlayer()->GetSession()->HandleCancelMountAuraOpcode(pkt);

    EXPECT_TRUE(CancelMountAuraPacketCapture::GetSentOpcodes().empty());
    EXPECT_TRUE(GetPlayer()->IsMounted());
}
