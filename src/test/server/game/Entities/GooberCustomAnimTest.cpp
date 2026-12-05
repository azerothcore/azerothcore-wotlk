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

#include "GameObject.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "WorldPacket.h"
#include <algorithm>
#include <iterator>
#include <vector>

namespace
{
// A goober that keeps the packets it would send to its surroundings (the test map has no grid).
class TestGoober : public GameObject
{
public:
    using GameObject::SendMessageToSet;

    void Init(ObjectGuid::LowType guidLow, GameObjectTemplate const* goInfo, uint8 animProgress)
    {
        Object::_Create(guidLow, goInfo->entry, HighGuid::GameObject);
        m_goInfo = goInfo;
        SetGoType(GAMEOBJECT_TYPE_GOOBER);
        SetGoAnimProgress(animProgress);
    }

    void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override
    {
        Sent.push_back(*data);
    }

    mutable std::vector<WorldPacket> Sent;
};

class GooberCustomAnimTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        // Bubbling Fissure (3737): a goober with customAnim and no autoclose, spawned with animprogress 100
        GoInfo.entry = 3737;
        GoInfo.type = GAMEOBJECT_TYPE_GOOBER;
        std::fill(std::begin(GoInfo.raw.data), std::end(GoInfo.raw.data), 0u);
    }

    GameObjectTemplate GoInfo{};
};
}

// customAnim 1-4 names the model's Custom0-Custom3 animation; the client plays GO_ANIM_STATE_CUSTOM0 + index for an
// index below 4 and ignores anything else. Retail sends 0 for customAnim 1, whatever the spawn's animprogress.
TEST_F(GooberCustomAnimTest, UseSendsCustomAnimIndex)
{
    TestCreature* user = CreateTestCreature(1, 1, TEST_FACTION_HOSTILE_TO_ALL);

    struct Case { uint32 customAnim; uint8 animProgress; uint32 expectedAnim; };
    Case const cases[] = { { 1, 100, 0 }, { 1, 255, 0 }, { 1, 0, 0 }, { 2, 100, 1 }, { 4, 100, 3 } };
    for (Case const& c : cases)
    {
        GoInfo.goober.customAnim = c.customAnim;
        TestGoober goober;
        goober.Init(1, &GoInfo, c.animProgress);

        goober.Use(user);

        ASSERT_EQ(goober.Sent.size(), 1u)
            << "customAnim " << c.customAnim << " animprogress " << uint32(c.animProgress);
        WorldPacket& packet = goober.Sent[0];
        EXPECT_EQ(packet.GetOpcode(), SMSG_GAMEOBJECT_CUSTOM_ANIM);
        ASSERT_EQ(packet.size(), 12u);

        ObjectGuid guid;
        uint32 anim = 0;
        packet >> guid >> anim;
        EXPECT_EQ(guid, goober.GetGUID());
        EXPECT_EQ(anim, c.expectedAnim) << "customAnim " << c.customAnim << " animprogress " << uint32(c.animProgress);
    }
}
