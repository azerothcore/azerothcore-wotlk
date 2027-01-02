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
#include "Creature.h"
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <string>
#include <tuple>
#include <utility>
#include <vector>

/*
 * The client chooses the buff rank before sending CMSG_CAST_SPELL: it skips only SPELL_ATTR0_AURA_IS_DEBUFF and
 * SPELL_ATTR2_ALLOW_LOW_LEVEL_BUFF, and for summoned units it uses the summoner's level. Server rank selection and
 * aura scaling have to agree with that so the cast succeeds with the requested rank and does not leak a pending cast.
 */

namespace
{
    constexpr uint32 RANK4_BUFF_ID = 99511;
    constexpr uint32 RANK5_BUFF_ID = 99512;
    constexpr uint32 HIGH_R1_BUFF_ID = 99513;

    using SpellGoEntry = std::pair<uint8 /*castCount*/, uint32 /*spellId*/>;
    using CastFailedEntry = std::tuple<uint8 /*castCount*/, uint32 /*spellId*/, uint8 /*reason*/>;

    class CastPacketCapture : public ServerScript
    {
    public:
        CastPacketCapture() : ServerScript("AuraRankForLevelPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            WorldPacket copy(packet);
            if (packet.GetOpcode() == SMSG_SPELL_GO)
            {
                ObjectGuid castItemOrCaster;
                ObjectGuid casterUnit;
                uint8 castCount = 0;
                uint32 spellId = 0;
                copy >> castItemOrCaster.ReadAsPacked();
                copy >> casterUnit.ReadAsPacked();
                copy >> castCount >> spellId;
                SpellGos.emplace_back(castCount, spellId);
            }
            else if (packet.GetOpcode() == SMSG_CAST_FAILED)
            {
                uint8 castCount = 0;
                uint32 spellId = 0;
                uint8 reason = 0;
                copy >> castCount >> spellId >> reason;
                CastFailures.emplace_back(castCount, spellId, reason);
            }
        }

        static void Reset(bool capturing)
        {
            Capturing = capturing;
            SpellGos.clear();
            CastFailures.clear();
        }

        inline static bool Capturing = false;
        inline static std::vector<SpellGoEntry> SpellGos;
        inline static std::vector<CastFailedEntry> CastFailures;
    };

    class RankTestPlayer : public TestPlayer
    {
    public:
        using TestPlayer::TestPlayer;

        void LearnActiveSpellForTest(uint32 spellId)
        {
            auto* spell = new PlayerSpell();
            spell->State = PLAYERSPELL_UNCHANGED;
            spell->Active = true;
            spell->specMask = uint8(1u << GetActiveSpec());
            GetSpellMap()[spellId] = spell;
        }
    };

    class AuraRankForLevelTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            GameTime::UpdateGameTimers();

            static CastPacketCapture* capture = new CastPacketCapture();
            (void)capture;

            _duration.ID = 99501;
            _duration.Duration[0] = 60000;
            _duration.Duration[1] = 0;
            _duration.Duration[2] = 60000;

            _range.ID = 99501;
            _range.RangeMin[0] = 0.0f;
            _range.RangeMin[1] = 0.0f;
            _range.RangeMax[0] = 40.0f;
            _range.RangeMax[1] = 40.0f;
            _range.Flags = SPELL_RANGE_DEFAULT;

            Rank4 = BuildFriendlyBuff(RANK4_BUFF_ID, 36);
            Rank5 = BuildFriendlyBuff(RANK5_BUFF_ID, 48);
            _rank4Chain = { nullptr, Rank5, Rank4, Rank5, 4 };
            _rank5Chain = { Rank4, nullptr, Rank4, Rank5, 5 };
            Rank4->ChainEntry = &_rank4Chain;
            Rank5->ChainEntry = &_rank5Chain;

            HighRank1 = BuildFriendlyBuff(HIGH_R1_BUFF_ID, 30, true);

            sSpellMgr->SetSpellInfoForTest(RANK4_BUFF_ID, Rank4);
            sSpellMgr->SetSpellInfoForTest(RANK5_BUFF_ID, Rank5);
            sSpellMgr->SetSpellInfoForTest(HIGH_R1_BUFF_ID, HighRank1);

            Caster = CreateRankPlayer(99521, "Buffcaster", 80);
            Owner = CreateRankPlayer(99522, "Petowner", 40);
            Caster->LearnActiveSpellForTest(RANK4_BUFF_ID);
            Caster->LearnActiveSpellForTest(RANK5_BUFF_ID);
            Caster->LearnActiveSpellForTest(HIGH_R1_BUFF_ID);

            OwnedPet = CreateTestCreature(99523, 99523, TEST_FACTION_HOSTILE_TO_MONSTERS);
            OwnedPet->SetLevel(35);
            OwnedPet->SetOwnerGUID(Owner->GetGUID());
            GetTestMap()->GetObjectsStore().Insert<Creature>(OwnedPet->GetGUID(), OwnedPet);

            CastPacketCapture::Reset(true);
        }

        void TearDown() override
        {
            CastPacketCapture::Reset(false);

            if (OwnedPet)
            {
                OwnedPet->RemoveAllAuras();
                GetTestMap()->GetObjectsStore().Remove<Creature>(OwnedPet->GetGUID());
            }

            for (RankTestPlayer* player : _rankPlayers)
            {
                player->InterruptSpell(CURRENT_GENERIC_SPELL);
                player->m_Events.KillAllEvents(true);
                ObjectAccessor::RemoveObject<Player>(player);
                player->RemoveFromWorld();
            }
            _rankPlayers.clear();

            IntegrationTestFixture::TearDown();

            for (uint32 spellId : { RANK4_BUFF_ID, RANK5_BUFF_ID, HIGH_R1_BUFF_ID })
                sSpellMgr->SetSpellInfoForTest(spellId, nullptr);
        }

        SpellInfo* BuildFriendlyBuff(uint32 id, uint32 spellLevel, bool twoAuraEffects = false)
        {
            SpellInfoBuilder builder;
            builder.WithId(id)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STAT)
                .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ALLY)
                .WithEffectBasePoints(EFFECT_0, 20);
            if (twoAuraEffects)
            {
                builder.WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
                    .WithEffectImplicitTargets(EFFECT_1, TARGET_UNIT_TARGET_ALLY);
            }

            SpellInfo* info = builder.Build();
            info->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
            info->SpellLevel = spellLevel;
            info->DurationEntry = &_duration;
            info->RangeEntry = &_range;
            info->_InitializeExplicitTargetMask();
            return info;
        }

        RankTestPlayer* CreateRankPlayer(ObjectGuid::LowType guidLow, std::string const& name, uint8 level)
        {
            auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
                EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
            session->InitRBACDataForTest();

            auto* player = new RankTestPlayer(session);
            player->ForceInitValues(guidLow);
            session->SetPlayer(player);
            player->SetSession(session);
            player->SetMap(GetTestMap());
            player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
            player->SetMaxHealth(5000);
            player->SetHealth(5000);
            player->SetLevel(level);
            player->AddToWorld();
            ObjectAccessor::AddObject<Player>(player);
            _rankPlayers.push_back(player);
            return player;
        }

        void SendCastOnUnit(uint8 castCount, uint32 spellId, Unit const* target)
        {
            WorldPacket packet(CMSG_CAST_SPELL, 1 + 4 + 1 + 4 + 9);
            packet << castCount << spellId << uint8(0) << uint32(TARGET_FLAG_UNIT);
            packet << target->GetPackGUID();
            Caster->GetSession()->HandleCastSpellOpcode(packet);
            Caster->m_Events.Update(1);
        }

        SpellInfo* Rank4 = nullptr;
        SpellInfo* Rank5 = nullptr;
        SpellInfo* HighRank1 = nullptr;
        RankTestPlayer* Caster = nullptr;
        RankTestPlayer* Owner = nullptr;
        TestCreature* OwnedPet = nullptr;

    private:
        SpellDurationEntry _duration{};
        SpellRangeEntry _range{};
        SpellChainNode _rank4Chain{};
        SpellChainNode _rank5Chain{};
        std::vector<RankTestPlayer*> _rankPlayers;
    };
}

// cppcheck-suppress syntaxError
TEST_F(AuraRankForLevelTest, CooldownOnEventDoesNotSkipDownranking)
{
    Rank5->Attributes |= SPELL_ATTR0_COOLDOWN_ON_EVENT;

    EXPECT_EQ(Rank5->GetAuraRankForLevel(35), Rank4);
}

TEST_F(AuraRankForLevelTest, AuraIsDebuffSkipsDownrankingEvenWhenMarkedPositive)
{
    Rank5->Attributes |= SPELL_ATTR0_AURA_IS_DEBUFF;
    Rank5->AttributesCu |= SPELL_ATTR0_CU_POSITIVE | SPELL_ATTR0_CU_POSITIVE_EFF0;

    EXPECT_EQ(Rank5->GetAuraRankForLevel(35), Rank5);
}

TEST_F(AuraRankForLevelTest, Attr3OnlyProcOnCasterDoesNotSkipDownranking)
{
    Rank5->AttributesEx3 |= SPELL_ATTR3_ONLY_PROC_ON_CASTER;

    EXPECT_EQ(Rank5->GetAuraRankForLevel(35), Rank4);
}

TEST_F(AuraRankForLevelTest, HandleCastSpellUsesOwnersLevelForSummonedTarget)
{
    SendCastOnUnit(7, RANK5_BUFF_ID, OwnedPet);

    ASSERT_EQ(CastPacketCapture::SpellGos.size(), 1u);
    EXPECT_EQ(CastPacketCapture::SpellGos[0].first, 7u);
    EXPECT_EQ(CastPacketCapture::SpellGos[0].second, RANK5_BUFF_ID);
    EXPECT_TRUE(OwnedPet->HasAura(RANK5_BUFF_ID));
    EXPECT_FALSE(OwnedPet->HasAura(RANK4_BUFF_ID));
}

TEST_F(AuraRankForLevelTest, SpellTargetSelectionUsesOwnersLevelForLowLevelCheck)
{
    Owner->SetLevel(20);
    OwnedPet->SetLevel(15);

    SendCastOnUnit(9, HIGH_R1_BUFF_ID, OwnedPet);

    EXPECT_TRUE(CastPacketCapture::CastFailures.empty());
    ASSERT_EQ(CastPacketCapture::SpellGos.size(), 1u);
    EXPECT_EQ(CastPacketCapture::SpellGos[0].second, HIGH_R1_BUFF_ID);
    EXPECT_TRUE(OwnedPet->HasAura(HIGH_R1_BUFF_ID));
}

TEST_F(AuraRankForLevelTest, SpellAuraScalingAppliesOwnersRankDirectly)
{
    SpellCastTargets targets;
    targets.SetUnitTarget(OwnedPet);

    Spell* spell = new Spell(Caster, Rank5, TRIGGERED_NONE, ObjectGuid::Empty, false);
    ASSERT_EQ(spell->prepare(&targets), SPELL_CAST_OK);
    Caster->m_Events.Update(1);

    EXPECT_TRUE(OwnedPet->HasAura(RANK5_BUFF_ID));
    EXPECT_FALSE(OwnedPet->HasAura(RANK4_BUFF_ID));
}

TEST_F(AuraRankForLevelTest, AuraIsDebuffHasNoLowestLevel)
{
    HighRank1->Attributes |= SPELL_ATTR0_AURA_IS_DEBUFF;
    HighRank1->AttributesCu |= SPELL_ATTR0_CU_POSITIVE;
    Owner->SetLevel(10);
    OwnedPet->SetLevel(5);

    SendCastOnUnit(11, HIGH_R1_BUFF_ID, OwnedPet);

    EXPECT_TRUE(CastPacketCapture::CastFailures.empty());
    EXPECT_EQ(CastPacketCapture::SpellGos.size(), 1u);
}
