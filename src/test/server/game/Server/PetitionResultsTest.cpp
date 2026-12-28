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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "ArenaTeam.h"
#include "DatabaseEnv.h"
#include "Guild.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "PetitionMgr.h"
#include "Player.h"
#include "ScriptDefines/ArenaTeamScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstdint>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_ARENA_ORGANIZER_ENTRY = 900950;

struct CapturedPetitionPacket
{
    WorldSession* Session = nullptr;
    WorldPacket Packet;
};

class PetitionPacketCapture : public ServerScript
{
public:
    PetitionPacketCapture() : ServerScript("PetitionResultsPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_PETITION_SHOWLIST && opcode != SMSG_PETITION_SIGN_RESULTS &&
            opcode != SMSG_GUILD_COMMAND_RESULT && opcode != SMSG_ARENA_TEAM_COMMAND_RESULT)
            return;

        Sent.push_back({ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new PetitionPacketCapture();
    }

    inline static PetitionPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPetitionPacket> Sent;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class PetitionResultsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        PetitionPacketCapture::EnsureRegistered();
        ScriptRegistry<ArenaTeamScript>::InitEnabledHooksIfNeeded(ARENATEAMHOOK_END);

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_ARENA)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GUILD)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_TRIAL_RESTRICTION_GUILD)).WillByDefault(Return(false));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(80));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MIN_PETITION_SIGNS)).WillByDefault(Return(9));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHARTER_COST_ARENA_2v2)).WillByDefault(Return(800000));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHARTER_COST_ARENA_3v3)).WillByDefault(Return(1200000));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHARTER_COST_ARENA_5v5)).WillByDefault(Return(2000000));

        Owner = CreateNamedPlayer(91201, "CharterOwner");
        Owner->SetLevel(80);
        Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Owner->Relocate(100.0f, 100.0f, 0.0f, 0.0f);

        Target = CreateNamedPlayer(91202, "CharterTarget");
        Target->SetLevel(80);
        Target->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Target->Relocate(102.0f, 100.0f, 0.0f, 0.0f);

        GuildPetitionGuid = ObjectGuid::Create<HighGuid::Item>(91210);
        sPetitionMgr->AddPetition(GuildPetitionGuid, Owner->GetGUID(), "TestGuild", GUILD_CHARTER_TYPE, 91210);

        ArenaPetitionGuid = ObjectGuid::Create<HighGuid::Item>(91211);
        sPetitionMgr->AddPetition(ArenaPetitionGuid, Owner->GetGUID(), "TestArena", ARENA_TEAM_CHARTER_2v2_TYPE, 91211);

        PetitionPacketCapture::Sent.clear();
        PetitionPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        PetitionPacketCapture::Capturing = false;
        PetitionPacketCapture::Sent.clear();

        if (Organizer)
            GetTestMap()->GetObjectsStore().Remove<Creature>(Organizer->GetGUID());

        sPetitionMgr->RemovePetition(ArenaPetitionGuid);
        sPetitionMgr->RemovePetition(GuildPetitionGuid);

        for (TestPlayer* player : _added)
            ObjectAccessor::RemoveObject<Player>(player);
        _added.clear();

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateNamedPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        ObjectAccessor::AddObject<Player>(player);
        _added.push_back(player);
        return player;
    }

    static WorldPacket MakeOfferPetition(ObjectGuid petitionGuid, ObjectGuid targetGuid)
    {
        WorldPacket packet(CMSG_OFFER_PETITION, 4 + 8 + 8);
        packet << uint32(0) << petitionGuid << targetGuid;
        return packet;
    }

    static WorldPacket MakeSignPetition(ObjectGuid petitionGuid)
    {
        WorldPacket packet(CMSG_PETITION_SIGN, 8 + 1);
        packet << petitionGuid << uint8(0);
        return packet;
    }

    TestPlayer* Owner = nullptr;
    TestPlayer* Target = nullptr;
    TestCreature* Organizer = nullptr;
    ObjectGuid GuildPetitionGuid;
    ObjectGuid ArenaPetitionGuid;

private:
    std::vector<TestPlayer*> _added;
};
}

// Arena organizer charter rows must use charter type 1 and team size minus one required signatures
// cppcheck-suppress syntaxError
TEST_F(PetitionResultsTest, ArenaShowListUsesArenaCharterTypeAndTeamSizeMinusOne)
{
    Organizer = CreateTestCreature(91250, TEST_ARENA_ORGANIZER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
    Organizer->SetNpcFlag(UNIT_NPC_FLAG_PETITIONER);
    Organizer->Relocate(101.0f, 100.0f, 0.0f, 0.0f);
    GetTestMap()->GetObjectsStore().Insert<Creature>(Organizer->GetGUID(), Organizer);

    Owner->GetSession()->SendPetitionShowList(Organizer->GetGUID());

    ASSERT_EQ(PetitionPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(PetitionPacketCapture::Sent[0].Session, Owner->GetSession());
    EXPECT_EQ(PetitionPacketCapture::Sent[0].Packet.GetOpcode(), SMSG_PETITION_SHOWLIST);

    WorldPacket response(PetitionPacketCapture::Sent[0].Packet);
    ObjectGuid vendorGuid;
    uint8 count = 0;
    response >> vendorGuid >> count;
    EXPECT_EQ(vendorGuid, Organizer->GetGUID());
    ASSERT_EQ(count, 3u);

    uint32 const expectedItems[3] = { ARENA_TEAM_CHARTER_2v2, ARENA_TEAM_CHARTER_3v3, ARENA_TEAM_CHARTER_5v5 };
    uint32 const expectedSigns[3] = { 1u, 2u, 4u };
    for (uint32 i = 0; i < 3; ++i)
    {
        uint32 index = 0;
        uint32 itemEntry = 0;
        uint32 displayId = 0;
        uint32 cost = 0;
        uint32 charterType = 0;
        uint32 requiredSigns = 0;
        response >> index >> itemEntry >> displayId >> cost >> charterType >> requiredSigns;

        EXPECT_EQ(index, i + 1);
        EXPECT_EQ(itemEntry, expectedItems[i]);
        EXPECT_EQ(charterType, 1u);
        EXPECT_EQ(requiredSigns, expectedSigns[i]);
    }
}

// Offering a charter to an ineligible target must report the target's name in the player slot
// cppcheck-suppress syntaxError
TEST_F(PetitionResultsTest, OfferErrorsNameTargetInPlayerSlot)
{
    // 1. Arena charter to low-level target
    Target->SetLevel(70);
    WorldPacket offerLow = MakeOfferPetition(ArenaPetitionGuid, Target->GetGUID());
    Owner->GetSession()->HandleOfferPetitionOpcode(offerLow);
    Target->SetLevel(80);

    // 2. Arena charter to target already in a 2v2 team
    Target->SetInArenaTeam(42, ArenaTeam::GetSlotByType(ARENA_TEAM_CHARTER_2v2_TYPE), ARENA_TEAM_CHARTER_2v2_TYPE);
    WorldPacket offerInTeam = MakeOfferPetition(ArenaPetitionGuid, Target->GetGUID());
    Owner->GetSession()->HandleOfferPetitionOpcode(offerInTeam);
    Target->SetInArenaTeam(0, ArenaTeam::GetSlotByType(ARENA_TEAM_CHARTER_2v2_TYPE), 0);

    // 3. Arena charter to target already invited to an arena team
    Target->SetArenaTeamIdInvited(43);
    WorldPacket offerArenaInv = MakeOfferPetition(ArenaPetitionGuid, Target->GetGUID());
    Owner->GetSession()->HandleOfferPetitionOpcode(offerArenaInv);
    Target->SetArenaTeamIdInvited(0);

    // 4. Guild charter to target already in a guild
    Target->SetInGuild(77);
    WorldPacket offerInGuild = MakeOfferPetition(GuildPetitionGuid, Target->GetGUID());
    Owner->GetSession()->HandleOfferPetitionOpcode(offerInGuild);
    Target->SetInGuild(0);

    // 5. Guild charter to target already invited to a guild
    Target->SetGuildIdInvited(78);
    WorldPacket offerGuildInv = MakeOfferPetition(GuildPetitionGuid, Target->GetGUID());
    Owner->GetSession()->HandleOfferPetitionOpcode(offerGuildInv);
    Target->SetGuildIdInvited(0);

    ASSERT_EQ(PetitionPacketCapture::Sent.size(), 5u);

    uint32 const expectedArenaErrors[3] =
    {
        ERR_ARENA_TEAM_TARGET_TOO_LOW_S,
        ERR_ALREADY_IN_ARENA_TEAM_S,
        ERR_ALREADY_INVITED_TO_ARENA_TEAM_S
    };
    for (size_t i = 0; i < 3; ++i)
    {
        EXPECT_EQ(PetitionPacketCapture::Sent[i].Session, Owner->GetSession());
        EXPECT_EQ(PetitionPacketCapture::Sent[i].Packet.GetOpcode(), SMSG_ARENA_TEAM_COMMAND_RESULT);

        WorldPacket pkt(PetitionPacketCapture::Sent[i].Packet);
        uint32 cmd = 0;
        std::string teamName;
        std::string playerName;
        uint32 err = 0;
        pkt >> cmd >> teamName >> playerName >> err;
        EXPECT_EQ(teamName, "");
        EXPECT_EQ(playerName, Target->GetName());
        EXPECT_EQ(err, expectedArenaErrors[i]);
    }

    uint32 const expectedGuildErrors[2] = { ERR_ALREADY_IN_GUILD_S, ERR_ALREADY_INVITED_TO_GUILD_S };
    for (size_t i = 0; i < 2; ++i)
    {
        auto const& captured = PetitionPacketCapture::Sent[3 + i];
        EXPECT_EQ(captured.Session, Owner->GetSession());
        EXPECT_EQ(captured.Packet.GetOpcode(), SMSG_GUILD_COMMAND_RESULT);

        WorldPacket pkt(captured.Packet);
        uint32 cmd = 0;
        std::string name;
        uint32 err = 0;
        pkt >> cmd >> name >> err;
        EXPECT_EQ(name, Target->GetName());
        EXPECT_EQ(err, expectedGuildErrors[i]);
    }
}

// Signing a guild charter while already in a guild replies with PETITION_SIGN_ALREADY_IN_GUILD
// cppcheck-suppress syntaxError
TEST_F(PetitionResultsTest, SigningGuildCharterWhileInGuildSendsAlreadyInGuildSignResult)
{
    Target->SetInGuild(99);
    WorldPacket signPkt = MakeSignPetition(GuildPetitionGuid);
    Target->GetSession()->HandlePetitionSignOpcode(signPkt);

    ASSERT_EQ(PetitionPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(PetitionPacketCapture::Sent[0].Session, Target->GetSession());
    EXPECT_EQ(PetitionPacketCapture::Sent[0].Packet.GetOpcode(), SMSG_PETITION_SIGN_RESULTS);

    WorldPacket pkt(PetitionPacketCapture::Sent[0].Packet);
    ObjectGuid petitionGuid;
    ObjectGuid signerGuid;
    uint32 result = 0;
    pkt >> petitionGuid >> signerGuid >> result;
    EXPECT_EQ(petitionGuid, GuildPetitionGuid);
    EXPECT_EQ(signerGuid, Target->GetGUID());
    EXPECT_EQ(result, uint32(PETITION_SIGN_ALREADY_IN_GUILD));
}

// A refused same-account signature notifies only the signer so the owner does not see a phantom signature
// cppcheck-suppress syntaxError
TEST_F(PetitionResultsTest, RefusedSameAccountSignatureIsSentOnlyToSigner)
{
    ObjectGuid altGuid = ObjectGuid::Create<HighGuid::Player>(91299);
    sPetitionMgr->AddSignature(GuildPetitionGuid, Target->GetSession()->GetAccountId(), altGuid);

    WorldPacket signPkt = MakeSignPetition(GuildPetitionGuid);
    Target->GetSession()->HandlePetitionSignOpcode(signPkt);

    ASSERT_EQ(PetitionPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(PetitionPacketCapture::Sent[0].Session, Target->GetSession());
    EXPECT_EQ(PetitionPacketCapture::Sent[0].Packet.GetOpcode(), SMSG_PETITION_SIGN_RESULTS);

    WorldPacket pkt(PetitionPacketCapture::Sent[0].Packet);
    ObjectGuid petitionGuid;
    ObjectGuid signerGuid;
    uint32 result = 0;
    pkt >> petitionGuid >> signerGuid >> result;
    EXPECT_EQ(petitionGuid, GuildPetitionGuid);
    EXPECT_EQ(signerGuid, Target->GetGUID());
    EXPECT_EQ(result, uint32(PETITION_SIGN_ALREADY_SIGNED));
}

// A 2v2 arena charter caps at one signature (team size minus captain) and replies PETITION_SIGN_FULL
// cppcheck-suppress syntaxError
TEST_F(PetitionResultsTest, ArenaPetitionCapsAtTeamSizeMinusOneAndRepliesFull)
{
    ObjectGuid firstSigner = ObjectGuid::Create<HighGuid::Player>(91298);
    sPetitionMgr->AddSignature(ArenaPetitionGuid, 91298, firstSigner);

    WorldPacket signPkt = MakeSignPetition(ArenaPetitionGuid);
    Target->GetSession()->HandlePetitionSignOpcode(signPkt);

    Signatures const* sigs = sPetitionMgr->GetSignature(ArenaPetitionGuid);
    ASSERT_NE(sigs, nullptr);
    EXPECT_EQ(sigs->signatureMap.size(), 1u);

    ASSERT_EQ(PetitionPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(PetitionPacketCapture::Sent[0].Session, Target->GetSession());
    EXPECT_EQ(PetitionPacketCapture::Sent[0].Packet.GetOpcode(), SMSG_PETITION_SIGN_RESULTS);

    WorldPacket pkt(PetitionPacketCapture::Sent[0].Packet);
    ObjectGuid petitionGuid;
    ObjectGuid signerGuid;
    uint32 result = 0;
    pkt >> petitionGuid >> signerGuid >> result;
    EXPECT_EQ(petitionGuid, ArenaPetitionGuid);
    EXPECT_EQ(signerGuid, Target->GetGUID());
    EXPECT_EQ(result, uint32(PETITION_SIGN_FULL));
}

// A guild charter has room for nine signatures
// cppcheck-suppress syntaxError
TEST_F(PetitionResultsTest, FullGuildPetitionRepliesFull)
{
    for (uint32 i = 0; i < 9; ++i)
        sPetitionMgr->AddSignature(GuildPetitionGuid, 91300 + i, ObjectGuid::Create<HighGuid::Player>(91300 + i));

    WorldPacket signPkt = MakeSignPetition(GuildPetitionGuid);
    Target->GetSession()->HandlePetitionSignOpcode(signPkt);

    Signatures const* sigs = sPetitionMgr->GetSignature(GuildPetitionGuid);
    ASSERT_NE(sigs, nullptr);
    EXPECT_EQ(sigs->signatureMap.size(), 9u);

    ASSERT_EQ(PetitionPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(PetitionPacketCapture::Sent[0].Session, Target->GetSession());
    EXPECT_EQ(PetitionPacketCapture::Sent[0].Packet.GetOpcode(), SMSG_PETITION_SIGN_RESULTS);

    WorldPacket pkt(PetitionPacketCapture::Sent[0].Packet);
    ObjectGuid petitionGuid;
    ObjectGuid signerGuid;
    uint32 result = 0;
    pkt >> petitionGuid >> signerGuid >> result;
    EXPECT_EQ(petitionGuid, GuildPetitionGuid);
    EXPECT_EQ(signerGuid, Target->GetGUID());
    EXPECT_EQ(result, uint32(PETITION_SIGN_FULL));
    EXPECT_EQ(uint32(PETITION_SIGN_NOT_SERVER), 5u);
}
