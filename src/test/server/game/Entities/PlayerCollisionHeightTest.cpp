/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "DBCStores.h"
#include "DBCfmt.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellAuras.h"
#include "WorldPacket.h"
#include "WorldSession.h"
// After game headers: IntegrationTestFixture.h pulls in using namespace testing (clashes with Field).
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr uint32 DISPLAY_HUMAN_MALE    = 49;
constexpr uint32 DISPLAY_HUMAN_FEMALE  = 50;
constexpr uint32 DISPLAY_TAUREN_FEMALE = 60;

constexpr uint32 MOUNT_HORSE          = 2404;
constexpr uint32 MOUNT_WARHORSE       = 14583;
constexpr uint32 MOUNT_WOLF           = 14776;
constexpr uint32 MOUNT_GRYPHON        = 17694;
constexpr uint32 MOUNT_FLYING_MACHINE = 22719;
constexpr uint32 MOUNT_MECHANO_HOG    = 25871;

constexpr uint32 SPELL_TEST_GROWTH = 99641;
constexpr float HEIGHT_TOLERANCE = 0.0005f;

class CollisionHeightCapture : public ServerScript
{
public:
    CollisionHeightCapture() : ServerScript("CollisionHeightCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_MOVE_SET_COLLISION_HGT)
            return;

        WorldPacket copy(packet);
        ObjectGuid guid;
        copy >> guid.ReadAsPacked();
        copy.read_skip<uint32>(); // movement counter
        Heights.push_back(copy.read<float>());
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CollisionHeightCapture();
    }

    inline static CollisionHeightCapture* Instance = nullptr;
    inline static WorldSession const* Session = nullptr;
    inline static std::vector<float> Heights;
};

// Needs CreatureDisplayInfo.dbc and CreatureModelData.dbc from the client data (AC_DATA_DIR, set in CI)
class PlayerCollisionHeightTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        char const* dataDir = std::getenv("AC_DATA_DIR");
        if (!dataDir)
            GTEST_SKIP() << "AC_DATA_DIR is not set";

        std::string const dbcDir = std::string(dataDir) + "/dbc/";
        if (!_displays.Load((dbcDir + "CreatureDisplayInfo.dbc").c_str())
            || !_models.Load((dbcDir + "CreatureModelData.dbc").c_str()))
            GTEST_SKIP() << "no client data in " << dbcDir;

        for (uint32 displayId : { DISPLAY_HUMAN_MALE, DISPLAY_HUMAN_FEMALE, DISPLAY_TAUREN_FEMALE, MOUNT_HORSE,
                                  MOUNT_WARHORSE, MOUNT_WOLF, MOUNT_GRYPHON, MOUNT_FLYING_MACHINE, MOUNT_MECHANO_HOG })
        {
            CreatureDisplayInfoEntry const* display = _displays.AssertEntry(displayId);
            CreatureModelDataEntry const* model = _models.AssertEntry(display->ModelId);
            sCreatureDisplayInfoStore.SetEntry(displayId, new CreatureDisplayInfoEntry(*display));
            sCreatureModelDataStore.SetEntry(display->ModelId, new CreatureModelDataEntry(*model));
            _displayIds.push_back(displayId);
            _modelIds.push_back(display->ModelId);
        }

        CollisionHeightCapture::EnsureRegistered();
        Rider = CreateTestPlayer(9821, "Rider");
        Rider->SetMaxHealth(1000);
        Rider->SetHealth(1000);
        Rider->SetObjectScale(1.0f);
        Rider->SetNativeDisplayId(DISPLAY_HUMAN_MALE);
        Rider->SetDisplayId(DISPLAY_HUMAN_MALE);
        CollisionHeightCapture::Session = Rider->GetSession();
        CollisionHeightCapture::Heights.clear();
    }

    void TearDown() override
    {
        CollisionHeightCapture::Session = nullptr;
        CollisionHeightCapture::Heights.clear();

        if (Rider)
            Rider->RemoveAllAuras();

        for (uint32 displayId : _displayIds)
            sCreatureDisplayInfoStore.SetEntry(displayId, nullptr);
        for (uint32 modelId : _modelIds)
            sCreatureModelDataStore.SetEntry(modelId, nullptr);

        IntegrationTestFixture::TearDown();
    }

    float MountedHeight(uint32 riderDisplay, uint32 mountDisplay)
    {
        Rider->SetNativeDisplayId(riderDisplay);
        Rider->SetUnitFlag(UNIT_FLAG_MOUNT);
        Rider->SetUInt32Value(UNIT_FIELD_MOUNTDISPLAYID, mountDisplay);
        return Rider->GetCollisionHeight();
    }

    // Grows the player by 30%, like Bloodlust
    void Grow()
    {
        _growth = SpellInfoBuilder()
            .WithId(SPELL_TEST_GROWTH)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_SCALE)
            .WithEffectBasePoints(0, 30)
            .BuildUnique();
        _duration.Duration[0] = 40000;
        _duration.Duration[2] = 40000;
        _growth->DurationEntry = &_duration;
        ASSERT_NE(Rider->AddAura(_growth.get(), 0x1, Rider), nullptr);
    }

    static std::vector<float> const& SentHeights() { return CollisionHeightCapture::Heights; }

    TestPlayer* Rider = nullptr;

private:
    DBCStorage<CreatureDisplayInfoEntry> _displays{ CreatureDisplayInfofmt };
    DBCStorage<CreatureModelDataEntry> _models{ CreatureModelDatafmt };
    std::vector<uint32> _displayIds;
    std::vector<uint32> _modelIds;
    std::unique_ptr<SpellInfo> _growth;
    SpellDurationEntry _duration{};
};
}

// The client uses the same heights when it sets the box of a mounted player itself.
// cppcheck-suppress syntaxError
TEST_F(PlayerCollisionHeightTest, MountedHeightMatchesTheClient)
{
    // values 3.3.5a servers sent
    EXPECT_NEAR(MountedHeight(DISPLAY_HUMAN_FEMALE, MOUNT_HORSE), 2.82222f, HEIGHT_TOLERANCE);
    EXPECT_NEAR(MountedHeight(DISPLAY_HUMAN_FEMALE, MOUNT_GRYPHON), 2.524121f, HEIGHT_TOLERANCE);
    EXPECT_NEAR(MountedHeight(DISPLAY_HUMAN_MALE, MOUNT_WARHORSE), 2.88122f, HEIGHT_TOLERANCE);

    // a wolf is drawn at 1.2 times its model size
    EXPECT_NEAR(MountedHeight(DISPLAY_HUMAN_MALE, MOUNT_WOLF), 2.69443f, HEIGHT_TOLERANCE);
    // and a female tauren at 1.25 times
    EXPECT_NEAR(MountedHeight(DISPLAY_TAUREN_FEMALE, MOUNT_WOLF), 3.41804f, HEIGHT_TOLERANCE);
}

TEST_F(PlayerCollisionHeightTest, LowMountDoesNotShrinkThePlayer)
{
    EXPECT_NEAR(MountedHeight(DISPLAY_HUMAN_MALE, MOUNT_FLYING_MACHINE), 2.031f, HEIGHT_TOLERANCE);
    EXPECT_NEAR(MountedHeight(DISPLAY_HUMAN_MALE, MOUNT_MECHANO_HOG), 2.031f, HEIGHT_TOLERANCE);
}

TEST_F(PlayerCollisionHeightTest, SmallPlayerKeepsItsHeight)
{
    Rider->SetObjectScale(0.5f);
    EXPECT_NEAR(Rider->GetCollisionHeight(), 2.031f, HEIGHT_TOLERANCE);
}

TEST_F(PlayerCollisionHeightTest, ScaleChangeSendsTheNewHeight)
{
    Grow();
    ASSERT_EQ(SentHeights().size(), 1u);
    EXPECT_NEAR(SentHeights()[0], 1.3f * 2.031f, HEIGHT_TOLERANCE);

    Rider->RemoveAurasDueToSpell(SPELL_TEST_GROWTH);
    ASSERT_EQ(SentHeights().size(), 2u);
    EXPECT_NEAR(SentHeights()[1], 2.031f, HEIGHT_TOLERANCE);
}
