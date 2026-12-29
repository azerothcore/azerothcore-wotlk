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

#include "ByteBuffer.h"
#include "Corpse.h"
#include "IntegrationTestFixture.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "UpdateData.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <unordered_map>
#include <vector>

namespace
{
using FieldMap = std::unordered_map<uint16, uint32>;

struct BonesLootResponse
{
    ObjectGuid LootGuid;
    uint8 LootType;
    uint8 Error;
};

class BonesLootPacketCapture : public ServerScript
{
public:
    BonesLootPacketCapture() : ServerScript("BonesLootPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != Session)
            return;

        if (packet.GetOpcode() == SMSG_LOOT_RESPONSE)
        {
            WorldPacket copy(packet);
            ObjectGuid guid;
            uint8 lootType = 0;
            copy >> guid >> lootType;
            uint8 error = 0;
            if (lootType == LOOT_NONE && copy.rpos() < copy.size())
                copy >> error;

            Responses.push_back({ guid, lootType, error });
        }
        else if (packet.GetOpcode() == SMSG_LOOT_RELEASE_RESPONSE)
        {
            WorldPacket copy(packet);
            ObjectGuid guid;
            uint8 released = 0;
            copy >> guid >> released;
            if (released)
                Releases.push_back(guid);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new BonesLootPacketCapture();
    }

    static void Reset(WorldSession* session)
    {
        EnsureRegistered();
        Session = session;
        Responses.clear();
        Releases.clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
        Session = nullptr;
        Responses.clear();
        Releases.clear();
    }

    inline static BonesLootPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<BonesLootResponse> Responses;
    inline static std::vector<ObjectGuid> Releases;
};

FieldMap DecodeValuesBuffer(ByteBuffer& buf)
{
    uint8 maskBlocks = 0;
    buf >> maskBlocks;

    std::vector<uint32> mask(maskBlocks, 0);
    for (uint8 i = 0; i < maskBlocks; ++i)
        buf >> mask[i];

    FieldMap fields;
    for (uint16 index = 0; index < static_cast<uint16>(maskBlocks) * 32; ++index)
    {
        if (mask[index >> 5] & (1u << (index & 31)))
        {
            uint32 value = 0;
            buf >> value;
            fields[index] = value;
        }
    }

    EXPECT_EQ(buf.rpos(), buf.wpos());
    return fields;
}

FieldMap ReadCorpseValuesUpdate(Corpse* corpse, Player* viewer, uint8 updateType)
{
    ByteBuffer buf;
    corpse->BuildValuesUpdate(updateType, &buf, viewer);
    return DecodeValuesBuffer(buf);
}

class CorpseLootVisibilityTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Looter = CreateTestPlayer(9501, "BonesLooter");
        Looter->Relocate(100.0f, 100.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Looter);

        Bystander = CreateTestPlayer(9502, "BonesBystander");
        Bystander->Relocate(101.0f, 100.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Bystander);

        Bones = new Corpse(CORPSE_BONES);
        Bones->Create(9503);
        Bones->SetGuidValue(CORPSE_FIELD_OWNER, ObjectGuid::Create<HighGuid::Player>(9599));
        Bones->SetFlag(CORPSE_FIELD_FLAGS, CORPSE_FLAG_BONES);
        Bones->SetFlag(CORPSE_FIELD_DYNAMIC_FLAGS, CORPSE_DYNFLAG_LOOTABLE);
        Bones->Relocate(102.0f, 100.0f, 0.0f, 0.0f);
        Bones->SetMap(GetTestMap());
        Bones->AddToWorld();
        Bones->lootRecipient = Looter->GetGUID();
        Bones->loot.loot_type = LOOT_SKINNING;
        Bones->loot.gold = 25;
    }

    void TearDown() override
    {
        BonesLootPacketCapture::Stop();

        if (Bones)
        {
            Bones->loot.clear();
            if (Bones->IsInWorld())
                Bones->RemoveFromWorld();

            Bones->ResetMap();
            delete Bones;
            Bones = nullptr;
        }

        ObjectAccessor::RemoveObject<Player>(Bystander);
        ObjectAccessor::RemoveObject<Player>(Looter);

        IntegrationTestFixture::TearDown();
    }

    static void SendLootCorpse(TestPlayer* player, ObjectGuid guid)
    {
        WorldPacket pkt(CMSG_LOOT, 8);
        pkt << guid;
        player->GetSession()->HandleLootOpcode(pkt);
    }

    TestPlayer* Looter = nullptr;
    TestPlayer* Bystander = nullptr;
    Corpse* Bones = nullptr;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(CorpseLootVisibilityTest, CorpseValuesUpdateMasksLootableFlagForBystanders)
{
    for (uint8 updateType : { static_cast<uint8>(UPDATETYPE_VALUES), static_cast<uint8>(UPDATETYPE_CREATE_OBJECT) })
    {
        FieldMap looterFields = ReadCorpseValuesUpdate(Bones, Looter, updateType);
        ASSERT_NE(looterFields.find(CORPSE_FIELD_DYNAMIC_FLAGS), looterFields.end());
        EXPECT_NE(looterFields[CORPSE_FIELD_DYNAMIC_FLAGS] & CORPSE_DYNFLAG_LOOTABLE, 0u);

        FieldMap bystanderFields = ReadCorpseValuesUpdate(Bones, Bystander, updateType);
        ASSERT_NE(bystanderFields.find(CORPSE_FIELD_DYNAMIC_FLAGS), bystanderFields.end());
        EXPECT_EQ(bystanderFields[CORPSE_FIELD_DYNAMIC_FLAGS] & CORPSE_DYNFLAG_LOOTABLE, 0u);
    }

    Bones->lootRecipient.Clear();
    FieldMap noRecipientFields = ReadCorpseValuesUpdate(Bones, Looter, UPDATETYPE_VALUES);
    ASSERT_NE(noRecipientFields.find(CORPSE_FIELD_DYNAMIC_FLAGS), noRecipientFields.end());
    EXPECT_EQ(noRecipientFields[CORPSE_FIELD_DYNAMIC_FLAGS] & CORPSE_DYNFLAG_LOOTABLE, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(CorpseLootVisibilityTest, HandleLootOnCorpseBonesChecksRecipientRangeAndAnswers)
{
    // A bystander within range receives a permission error and does not alter the bones' loot.
    BonesLootPacketCapture::Reset(Bystander->GetSession());
    SendLootCorpse(Bystander, Bones->GetGUID());
    EXPECT_TRUE(Bystander->GetLootGUID().IsEmpty());
    ASSERT_EQ(BonesLootPacketCapture::Responses.size(), 1u);
    EXPECT_EQ(BonesLootPacketCapture::Responses[0].LootGuid, Bones->GetGUID());
    EXPECT_EQ(BonesLootPacketCapture::Responses[0].LootType, LOOT_NONE);
    EXPECT_EQ(BonesLootPacketCapture::Responses[0].Error, LOOT_ERROR_DIDNT_KILL);
    EXPECT_EQ(Bones->loot.loot_type, LOOT_SKINNING);
    EXPECT_EQ(Bones->loot.gold, 25u);

    // The recipient out of interaction range receives a loot release instead of opening loot.
    Looter->Relocate(120.0f, 100.0f, 0.0f, 0.0f);
    BonesLootPacketCapture::Reset(Looter->GetSession());
    SendLootCorpse(Looter, Bones->GetGUID());
    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_TRUE(BonesLootPacketCapture::Responses.empty());
    ASSERT_EQ(BonesLootPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(BonesLootPacketCapture::Releases[0], Bones->GetGUID());

    // The recipient within range can open the bones' loot window.
    Looter->Relocate(100.0f, 100.0f, 0.0f, 0.0f);
    BonesLootPacketCapture::Reset(Looter->GetSession());
    SendLootCorpse(Looter, Bones->GetGUID());
    EXPECT_EQ(Looter->GetLootGUID(), Bones->GetGUID());
    ASSERT_EQ(BonesLootPacketCapture::Responses.size(), 1u);
    EXPECT_EQ(BonesLootPacketCapture::Responses[0].LootGuid, Bones->GetGUID());
    EXPECT_EQ(BonesLootPacketCapture::Responses[0].LootType, LOOT_CORPSE);

    // Releasing clears the lootable flag and recipient; a follow-up request still gets a release.
    Looter->GetSession()->DoLootRelease(Bones->GetGUID());
    EXPECT_TRUE(Bones->lootRecipient.IsEmpty());
    EXPECT_FALSE(Bones->HasFlag(CORPSE_FIELD_DYNAMIC_FLAGS, CORPSE_DYNFLAG_LOOTABLE));

    BonesLootPacketCapture::Reset(Looter->GetSession());
    SendLootCorpse(Looter, Bones->GetGUID());
    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    EXPECT_TRUE(BonesLootPacketCapture::Responses.empty());
    ASSERT_EQ(BonesLootPacketCapture::Releases.size(), 1u);
    EXPECT_EQ(BonesLootPacketCapture::Releases[0], Bones->GetGUID());
}
