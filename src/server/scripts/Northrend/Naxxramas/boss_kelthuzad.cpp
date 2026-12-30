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

#include "CreatureScript.h"
#include "GameObject.h"
#include "GameTime.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "naxxramas.h"

enum Yells
{
    SAY_ANSWER_REQUEST                      = 3,
    SAY_TAUNT                               = 6,
    SAY_AGGRO                               = 7,
    SAY_SLAY                                = 8,
    SAY_DEATH                               = 9,
    SAY_CHAIN                               = 10,
    // groups 11 (Frost Blast) and 15 (Detonate Mana) are never said in the sniffs
    SAY_REQUEST_AID                         = 12,
    EMOTE_PHASE_TWO                         = 13,
    SAY_SUMMON_MINIONS                      = 14,

    EMOTE_GUARDIAN_FLEE                     = 0,
    EMOTE_GUARDIAN_APPEAR                   = 1,

    EMOTE_ABOMINATION_FRENZY                = 0
};

enum Spells
{
    // Kel'Thzuad
    SPELL_FROST_BOLT_SINGLE                 = 28478,
    SPELL_FROST_BOLT_MULTI                  = 28479,
    SPELL_SHADOW_FISURE                     = 27810,
    SPELL_VOID_BLAST                        = 27812,
    SPELL_DETONATE_MANA                     = 27819,
    SPELL_MANA_DETONATION_DAMAGE            = 27820,
    SPELL_FROST_BLAST                       = 27808,
    SPELL_CHAINS_OF_KELTHUZAD_SCRIPT        = 28408,
    SPELL_CHAINS_OF_KELTHUZAD               = 28410,
    SPELL_BERSERK                           = 28498,
    SPELL_KELTHUZAD_CHANNEL                 = 29423,
    SPELL_TRANSFORM_VISUAL                  = 24085,

    // Minions
    SPELL_FRENZY                            = 28468,
    SPELL_MORTAL_WOUND                      = 28467,
    SPELL_BLOOD_TAP                         = 28470,
    SPELL_CLEAR_ALL                         = 28471
};

enum Misc
{
    NPC_SOLDIER_OF_THE_FROZEN_WASTES        = 16427,
    NPC_UNSTOPPABLE_ABOMINATION             = 16428,
    NPC_SOUL_WEAVER                         = 16429,
    NPC_GUARDIAN_OF_ICECROWN                = 16441,

    // phase 1 packs in the alcoves
    NPC_PACK_SOLDIER_OF_THE_FROZEN_WASTES   = 23561,
    NPC_PACK_UNSTOPPABLE_ABOMINATION        = 23562,
    NPC_PACK_SOUL_WEAVER                    = 23563,

    ACTION_SECOND_PHASE                     = 3,
    ACTION_GUARDIANS_OFF                    = 4,

    GROUP_PACKS                             = 1
};

enum Event
{
    // Kel'Thuzad
    EVENT_SUMMON_SOLDIER                    = 1,
    EVENT_SUMMON_UNSTOPPABLE_ABOMINATION    = 2,
    EVENT_SUMMON_SOUL_WEAVER                = 3,
    EVENT_PHASE_2                           = 4,
    EVENT_FROST_BOLT_SINGLE                 = 5,
    EVENT_FROST_BOLT_MULTI                  = 6,
    EVENT_DETONATE_MANA                     = 7,
    EVENT_PHASE_3                           = 8,
    EVENT_P3_LICH_KING_SAY                  = 9,
    EVENT_SHADOW_FISSURE                    = 10,
    EVENT_FROST_BLAST                       = 11,
    EVENT_CHAINS                            = 12,
    EVENT_SUMMON_GUARDIAN_OF_ICECROWN       = 13,
    EVENT_FLOOR_CHANGE                      = 14,
    EVENT_ENRAGE                            = 15,
    EVENT_AGGRO_YELL                        = 16,

    // Minions
    EVENT_MINION_FRENZY                     = 17,
    EVENT_MINION_MORTAL_WOUND               = 18,
    EVENT_MINION_BLOOD_TAP                  = 19
};

// The 6 alcoves and the gate, where the phase 1 waves come in
Position const WaveSpawnPositions[7] =
{
    {3768.8533f, -5071.804f,  143.362f,   1.5358897f},
    {3729.4475f, -5043.6807f, 143.56613f, 4.4777617f},
    {3682.8013f, -5053.784f,  143.40967f, 5.2786970f},
    {3653.5088f, -5093.391f,  143.51831f, 6.1316462f},
    {3664.2449f, -5140.7153f, 143.35222f, 1.8325957f},
    {3703.9653f, -5170.636f,  143.56581f, 1.4083306f},
    {3751.1172f, -5159.2383f, 143.38483f, 2.2400470f}
};

Position const GuardianSpawnPositions[4] =
{
    {3759.6204f, -5172.7856f, 143.91783f, 5.1487212f},
    {3777.2131f, -5066.177f,  143.72453f, 4.0936856f},
    {3700.7004f, -5182.3716f, 144.00056f, 1.4947373f},
    {3732.5977f, -5028.0303f, 144.11754f, 4.5832615f}
};

static constexpr uint8 WaveSoldierCount       = 71;
// creature_summon_groups 1-21: 7 alcoves x (soldiers, abominations, weaver)
static constexpr uint8 PackSummonGroupCount   = 21;
// the packs come on a 5.25 s spawner tick: 7 groups on each of the first 3 ticks, sometimes the last one on the 4th
static constexpr uint8 PackGroupsPerBatch     = 7;
static constexpr Milliseconds PackTick        = 5250ms;
// a wiped group comes back on the first tick at least this long after its last add died
static constexpr Milliseconds PackRefillDelay = 9200ms;

// Gap after each wave soldier, the same in every sniffed kill:
// 7 x 5 s, 4.45 s, 9 x 4 s, 3.45 s, 12 x 3 s, 3.45 s, then 2 s
static Milliseconds GetSoldierGap(uint8 soldiersSummoned)
{
    if (soldiersSummoned <= 7)
        return 5000ms;
    if (soldiersSummoned == 8)
        return 4450ms;
    if (soldiersSummoned <= 17)
        return 4000ms;
    if (soldiersSummoned == 18)
        return 3450ms;
    if (soldiersSummoned <= 30)
        return 3000ms;
    if (soldiersSummoned == 31)
        return 3450ms;
    return 2000ms;
}

// Abominations and Soul Weavers: each on its own timer, first one of these after the first soldier,
// then the gaps below, the last one repeating until the aggro yell
std::array<Milliseconds, 7> const AbominationWeaverFirst =
{
    9200ms, 14500ms, 19700ms, 25000ms, 30300ms, 35500ms, 40800ms
};
std::array<Milliseconds, 8> const AbominationWeaverGaps =
{
    30000ms, 30000ms, 20600ms, 20000ms, 20000ms, 20000ms, 16000ms, 15000ms
};

// Abominations roll for their Frenzy and their first Mortal Wound on this tick
static constexpr Milliseconds AbominationTick = 1620ms;
static constexpr int32 AbominationTickChance  = 28;

// Start to start: nothing for 2.43 s, then a 24% chance every 1.215 s
static Milliseconds GetFrostBoltGap()
{
    Milliseconds gap = 2430ms;
    while (!roll_chance_i(24))
        gap += 1215ms;
    return gap;
}

class boss_kelthuzad : public CreatureScript
{
public:
    boss_kelthuzad() : CreatureScript("boss_kelthuzad") { }

    CreatureAI* GetAI(Creature* pCreature) const override
    {
        return GetNaxxramasAI<boss_kelthuzadAI>(pCreature);
    }

    struct boss_kelthuzadAI : public BossAI
    {
        explicit boss_kelthuzadAI(Creature* c) : BossAI(c, BOSS_KELTHUZAD)
        {
            // the packs come in while he channels all through phase 1
            scheduler.ClearValidator();
        }

        void SummonWaveAdd(uint32 entry)
        {
            Position const& pos = WaveSpawnPositions[urand(0, 6)];
            if (Creature* cr = me->SummonCreature(entry, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3000))
                if (Player* target = GetNearestPlayer(cr))
                    cr->AI()->AttackStart(target);
        }

        // the waves go for whoever is nearest, from then on normal threat decides
        Player* GetNearestPlayer(Creature* summon) const
        {
            Player* nearest = nullptr;
            me->GetMap()->DoForAllPlayers([&](Player* player)
            {
                if (!player->IsAlive() || player->IsGameMaster() || !summon->IsWithinDistInMap(player, 100.0f))
                    return;

                if (!nearest || summon->GetDistance(player) < summon->GetDistance(nearest))
                    nearest = player;
            });
            return nearest;
        }

        // Pulling one pack add brings its whole group, but neither the other groups of the alcove nor other alcoves
        void PullPackGroup(ObjectGuid const& guid, Unit* target)
        {
            auto pulled = _packGroups.find(guid);
            if (pulled == _packGroups.end())
                return;

            for (auto const& [memberGuid, group] : _packGroups)
                if (group == pulled->second)
                    if (Creature* member = ObjectAccessor::GetCreature(*me, memberGuid))
                        if (member->IsAlive() && !member->IsEngaged())
                            member->AI()->AttackStart(target);
        }

        void SummonPack(uint8 group)
        {
            std::list<TempSummon*> pack;
            me->SummonCreatureGroup(group, &pack);
            _packAlive[group - 1] = uint8(pack.size());
            for (TempSummon* summon : pack)
                _packGroups[summon->GetGUID()] = group;
        }

        // his instants go off during his Frostbolt without cutting it short
        SpellCastResult CastInstant(Unit* target, uint32 spellId)
        {
            return me->CastSpell(target, spellId, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
        }

        // Shadow Fissure, Frost Blast and Chains wait until 6 s after a Shadow Fissure or Frost Blast and 8.4 s after
        // a Frostbolt Volley, as in the sniffs
        Milliseconds GetSpacingWait() const
        {
            Milliseconds const now = GameTime::GetGameTimeMS();
            Milliseconds const ready = std::max(_lastFissureOrFrostBlast + 6s, _lastVolley + 8400ms);
            return ready > now ? ready - now : 0ms;
        }

        void Reset() override
        {
            BossAI::Reset();
            _phaseTwo = false;
            _firstPackTick = 0ms;
            _soldiersSummoned = 0;
            _abominationsSummoned = 0;
            _weaversSummoned = 0;
            _guardiansSummoned = 0;
            _lastFissureOrFrostBlast = 0ms;
            _lastVolley = 0ms;
            _packGroups.clear();
            _packAlive.fill(0);
            // can't be targeted or attacked until phase 2
            me->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
            me->SetImmuneToPC(true);
            me->SetReactState(REACT_PASSIVE);
            if (GameObject* go = instance->GetGameObject(DATA_KELTHUZAD_FLOOR))
            {
                go->SetPhaseMask(1, true);
                go->SetGoState(GO_STATE_READY);
            }

            if (GameObject* go = instance->GetGameObject(DATA_KELTHUZAD_PORTAL_1))
                go->SetGoState(GO_STATE_READY);

            if (GameObject* go = instance->GetGameObject(DATA_KELTHUZAD_PORTAL_2))
                go->SetGoState(GO_STATE_READY);

            if (GameObject* go = instance->GetGameObject(DATA_KELTHUZAD_PORTAL_3))
                go->SetGoState(GO_STATE_READY);

            if (GameObject* go = instance->GetGameObject(DATA_KELTHUZAD_PORTAL_4))
                go->SetGoState(GO_STATE_READY);
        }

        void KilledUnit(Unit* who) override
        {
            if (!who->IsPlayer())
                return;

            Talk(SAY_SLAY);
            instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
        }

        void JustDied(Unit*  killer) override
        {
            // every Guardian flees; take them off the summon list so they aren't despawned with the rest
            auto isGuardian = [](ObjectGuid const& guid) { return guid.GetEntry() == NPC_GUARDIAN_OF_ICECROWN; };
            summons.DoAction(ACTION_GUARDIANS_OFF, isGuardian);
            summons.RemoveIf(isGuardian);
            BossAI::JustDied(killer);
            Talk(SAY_DEATH);
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (!me->IsEngaged() && who->IsPlayer() && who->IsAlive() && me->GetDistance(who) <= 50.0f)
                DoZoneInCombat();
        }

        // Immune to players until phase 2, so the threat list alone never starts the fight
        void JustEnteredCombat(Unit* who) override
        {
            if (!IsEngaged())
                EngagementStart(who);
        }

        void JustEngagedWith(Unit* who) override
        {
            BossAI::JustEngagedWith(who);
            Talk(SAY_SUMMON_MINIONS);
            me->CastSpell(me, SPELL_KELTHUZAD_CHANNEL, false);
            events.ScheduleEvent(EVENT_SUMMON_SOLDIER, 5s, 23500ms);
            events.ScheduleEvent(EVENT_ENRAGE, 15min);

            Milliseconds const firstBatch = randtime(200ms, 5s);
            _firstPackTick = GameTime::GetGameTimeMS() + firstBatch;
            std::array<uint8, PackSummonGroupCount> groups;
            for (uint8 i = 0; i < PackSummonGroupCount; ++i)
                groups[i] = i + 1;

            Acore::Containers::RandomShuffle(groups);
            for (uint8 i = 0; i < PackSummonGroupCount; ++i)
            {
                uint8 batch = i / PackGroupsPerBatch;
                if (i == PackSummonGroupCount - 1 && roll_chance_i(75))
                    batch = PackSummonGroupCount / PackGroupsPerBatch;

                uint8 const group = groups[i];
                scheduler.Schedule(firstBatch + PackTick * batch, GROUP_PACKS, [this, group](TaskContext /*context*/)
                {
                    SummonPack(group);
                });
            }

            if (GameObject* go = instance->GetGameObject(DATA_KELTHUZAD_FLOOR))
            {
                events.ScheduleEvent(EVENT_FLOOR_CHANGE, 15s);
                go->SetGoState(GO_STATE_ACTIVE);
            }
        }

        void JustSummoned(Creature* cr) override
        {
            summons.Summon(cr);
            switch (cr->GetEntry())
            {
                case NPC_PACK_SOLDIER_OF_THE_FROZEN_WASTES:
                case NPC_PACK_UNSTOPPABLE_ABOMINATION:
                case NPC_PACK_SOUL_WEAVER:
                    cr->GetMotionMaster()->MoveRandom(5.0f);
                    break;
                case NPC_GUARDIAN_OF_ICECROWN:
                    cr->SetHomePosition(cr->GetPosition());
                    break;
                // each wave soldier and abomination runs at its own speed. The core goes back to the database speed,
                // the middle of the range, after a slow and below 30% health
                case NPC_SOLDIER_OF_THE_FROZEN_WASTES:
                    cr->SetSpeed(MOVE_RUN, frand(2.5f, 3.5f) / 7.0f, true);
                    break;
                case NPC_UNSTOPPABLE_ABOMINATION:
                    cr->SetSpeed(MOVE_RUN, frand(4.5f, 5.5f) / 7.0f, true);
                    break;
                default:
                    break;
            }
        }

        void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
        {
            auto itr = _packGroups.find(summon->GetGUID());
            if (itr == _packGroups.end())
                return;

            uint8 const group = itr->second;
            _packGroups.erase(itr);
            // once a whole group is dead, it comes back in full
            if (--_packAlive[group - 1] != 0)
                return;

            Milliseconds const now = GameTime::GetGameTimeMS();
            Milliseconds const earliest = now + PackRefillDelay - _firstPackTick;
            int64 const ticks = (earliest.count() + PackTick.count() - 1) / PackTick.count();
            Milliseconds const refill = _firstPackTick + PackTick * ticks;
            scheduler.Schedule(refill - now, GROUP_PACKS, [this, group](TaskContext /*context*/)
            {
                SummonPack(group);
            });
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);
            scheduler.Update(diff);

            // his instants don't wait for his Frostbolt (see CastInstant), so nothing here waits for a cast to end
            switch (events.ExecuteEvent())
            {
                case EVENT_FLOOR_CHANGE:
                    if (GameObject* go = instance->GetGameObject(DATA_KELTHUZAD_FLOOR))
                    {
                        events.ScheduleEvent(EVENT_FLOOR_CHANGE, 15s);
                        go->SetGoState(GO_STATE_READY);
                        go->SetPhaseMask(2, true);
                    }
                    break;
                case EVENT_SUMMON_SOLDIER:
                    SummonWaveAdd(NPC_SOLDIER_OF_THE_FROZEN_WASTES);
                    if (++_soldiersSummoned == 1)
                    {
                        events.ScheduleEvent(EVENT_SUMMON_UNSTOPPABLE_ABOMINATION,
                            Acore::Containers::SelectRandomContainerElement(AbominationWeaverFirst));
                        events.ScheduleEvent(EVENT_SUMMON_SOUL_WEAVER,
                            Acore::Containers::SelectRandomContainerElement(AbominationWeaverFirst));
                    }

                    if (_soldiersSummoned < WaveSoldierCount)
                        events.Repeat(GetSoldierGap(_soldiersSummoned));
                    else
                        events.ScheduleEvent(EVENT_AGGRO_YELL, 900ms, 1200ms);
                    break;
                case EVENT_SUMMON_UNSTOPPABLE_ABOMINATION:
                    SummonWaveAdd(NPC_UNSTOPPABLE_ABOMINATION);
                    events.Repeat(AbominationWeaverGaps[std::min<std::size_t>(_abominationsSummoned++,
                        AbominationWeaverGaps.size() - 1)]);
                    break;
                case EVENT_SUMMON_SOUL_WEAVER:
                    SummonWaveAdd(NPC_SOUL_WEAVER);
                    events.Repeat(AbominationWeaverGaps[std::min<std::size_t>(_weaversSummoned++,
                        AbominationWeaverGaps.size() - 1)]);
                    break;
                case EVENT_AGGRO_YELL:
                    Talk(SAY_AGGRO);
                    events.CancelEvent(EVENT_SUMMON_UNSTOPPABLE_ABOMINATION);
                    events.CancelEvent(EVENT_SUMMON_SOUL_WEAVER);
                    scheduler.CancelGroup(GROUP_PACKS);
                    // packs that were pulled stay and fight on
                    summons.DespawnMatching([this](ObjectGuid const& guid)
                    {
                        if (!_packGroups.contains(guid))
                            return false;

                        Creature* packAdd = ObjectAccessor::GetCreature(*me, guid);
                        return packAdd && !packAdd->IsEngaged();
                    });
                    _packGroups.clear();
                    events.ScheduleEvent(EVENT_PHASE_2, 14800ms, 16000ms);
                    break;
                case EVENT_PHASE_2:
                    Talk(EMOTE_PHASE_TWO);
                    events.Reset();
                    summons.DoAction(ACTION_SECOND_PHASE);
                    _phaseTwo = true;
                    me->RemoveAura(SPELL_KELTHUZAD_CHANNEL);
                    me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    me->SetImmuneToPC(false);
                    me->SetReactState(REACT_AGGRESSIVE);
                    events.ScheduleEvent(EVENT_FROST_BOLT_SINGLE, RAID_MODE(5600ms, 6000ms),
                        RAID_MODE(15400ms, 11000ms));
                    events.ScheduleEvent(EVENT_FROST_BOLT_MULTI, 15800ms);
                    events.ScheduleEvent(EVENT_DETONATE_MANA, RAID_MODE(31500ms, 20600ms), RAID_MODE(54200ms, 35200ms));
                    events.ScheduleEvent(EVENT_PHASE_3, 1s);
                    events.ScheduleEvent(EVENT_SHADOW_FISSURE, 10500ms, 14100ms);
                    events.ScheduleEvent(EVENT_FROST_BLAST, RAID_MODE(37200ms, 30400ms), RAID_MODE(49300ms, 68000ms));
                    if (Is25ManRaid())
                    {
                        events.ScheduleEvent(EVENT_CHAINS, 24200ms, 94700ms);
                    }
                    break;
                case EVENT_ENRAGE:
                    me->CastSpell(me, SPELL_BERSERK, true);
                    break;
                case EVENT_FROST_BOLT_SINGLE:
                    DoCastVictim(SPELL_FROST_BOLT_SINGLE);
                    events.Repeat(GetFrostBoltGap());
                    break;
                case EVENT_FROST_BOLT_MULTI:
                    // on a fixed cadence, but skipped when Shadow Fissure or Frost Blast went out in the last 6 s
                    if (GameTime::GetGameTimeMS() - _lastFissureOrFrostBlast >= 6s
                        && CastInstant(me, SPELL_FROST_BOLT_MULTI) == SPELL_CAST_OK)
                        _lastVolley = GameTime::GetGameTimeMS();
                    events.Repeat(15800ms);
                    break;
                case EVENT_SHADOW_FISSURE:
                    if (Milliseconds const wait = GetSpacingWait(); wait > 0ms)
                    {
                        events.Repeat(wait);
                        break;
                    }

                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                    {
                        CastInstant(target, SPELL_SHADOW_FISURE);
                        _lastFissureOrFrostBlast = GameTime::GetGameTimeMS();
                    }
                    events.Repeat(10900ms, 19400ms);
                    break;
                case EVENT_FROST_BLAST:
                    if (Milliseconds const wait = GetSpacingWait(); wait > 0ms)
                    {
                        events.Repeat(wait);
                        break;
                    }

                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0, true, false))
                    {
                        CastInstant(target, SPELL_FROST_BLAST);
                        _lastFissureOrFrostBlast = GameTime::GetGameTimeMS();
                    }
                    events.Repeat(30300ms, RAID_MODE(46000ms, 66800ms));
                    break;
                case EVENT_CHAINS:
                    if (Milliseconds const wait = GetSpacingWait(); wait > 0ms)
                    {
                        events.Repeat(wait);
                        break;
                    }

                    if (CastInstant(me, SPELL_CHAINS_OF_KELTHUZAD_SCRIPT) == SPELL_CAST_OK)
                        Talk(SAY_CHAIN);
                    events.Repeat(64300ms, 146900ms);
                    break;
                case EVENT_DETONATE_MANA:
                    {
                        std::vector<Unit*> unitList;
                        for (ThreatReference const* ref : me->GetThreatMgr().GetUnsortedThreatList())
                        {
                            if (Unit* target = ref->GetVictim())
                            {
                                if (target->IsPlayer()
                                        && target->getPowerType() == POWER_MANA
                                        && target->GetPower(POWER_MANA))
                                {
                                    unitList.push_back(target);
                                }
                            }
                        }
                        if (!unitList.empty())
                        {
                            auto itr = unitList.begin();
                            advance(itr, urand(0, unitList.size() - 1));
                            CastInstant(*itr, SPELL_DETONATE_MANA);
                        }
                        events.Repeat(RAID_MODE(30300ms, 20600ms), RAID_MODE(44900ms, 35200ms));
                        break;
                    }
                case EVENT_PHASE_3:
                    if (me->HealthBelowPct(45))
                    {
                        CastInstant(me, SPELL_TRANSFORM_VISUAL);
                        Talk(SAY_REQUEST_AID);
                        events.ScheduleEvent(EVENT_P3_LICH_KING_SAY, 3200ms, 4700ms);
                        if (GameObject* go = instance->GetGameObject(DATA_KELTHUZAD_PORTAL_1))
                            go->SetGoState(GO_STATE_ACTIVE);

                        if (GameObject* go = instance->GetGameObject(DATA_KELTHUZAD_PORTAL_2))
                            go->SetGoState(GO_STATE_ACTIVE);

                        if (GameObject* go = instance->GetGameObject(DATA_KELTHUZAD_PORTAL_3))
                            go->SetGoState(GO_STATE_ACTIVE);

                        if (GameObject* go = instance->GetGameObject(DATA_KELTHUZAD_PORTAL_4))
                            go->SetGoState(GO_STATE_ACTIVE);

                        break;
                    }
                    events.Repeat(1s);
                    break;
                case EVENT_P3_LICH_KING_SAY:
                    if (Creature* cr = instance->GetCreature(DATA_LICH_KING_BOSS))
                        cr->AI()->Talk(SAY_ANSWER_REQUEST);

                    events.ScheduleEvent(EVENT_SUMMON_GUARDIAN_OF_ICECROWN, RAID_MODE(7100ms, 5000ms),
                        RAID_MODE(11400ms, 9300ms));
                    break;
                case EVENT_SUMMON_GUARDIAN_OF_ICECROWN:
                {
                    Position const& pos = GuardianSpawnPositions[urand(0, 3)];
                    if (Creature* cr = me->SummonCreature(NPC_GUARDIAN_OF_ICECROWN, pos))
                    {
                        cr->AI()->Talk(EMOTE_GUARDIAN_APPEAR);
                        cr->AI()->AttackStart(me->GetVictim());
                    }

                    if (++_guardiansSummoned < RAID_MODE(2, 4))
                        events.Repeat(6050ms, 6700ms);
                    break;
                }
            }

            if (_phaseTwo)
                DoMeleeAttackIfReady();
        }

    private:
        bool _phaseTwo;
        uint8 _soldiersSummoned;
        uint8 _abominationsSummoned;
        uint8 _weaversSummoned;
        uint8 _guardiansSummoned;
        Milliseconds _lastFissureOrFrostBlast;
        Milliseconds _lastVolley;
        Milliseconds _firstPackTick;
        std::unordered_map<ObjectGuid, uint8> _packGroups;
        std::array<uint8, PackSummonGroupCount> _packAlive;
    };
};

class boss_kelthuzad_minion : public CreatureScript
{
public:
    boss_kelthuzad_minion() : CreatureScript("boss_kelthuzad_minion") { }

    CreatureAI* GetAI(Creature* pCreature) const override
    {
        return GetNaxxramasAI<boss_kelthuzad_minionAI>(pCreature);
    }

    struct boss_kelthuzad_minionAI : public ScriptedAI
    {
        explicit boss_kelthuzad_minionAI(Creature* c) : ScriptedAI(c) { }

        EventMap events;
        bool _mortalWoundUsed{};

        bool IsAbomination() const
        {
            return me->GetEntry() == NPC_UNSTOPPABLE_ABOMINATION || me->GetEntry() == NPC_PACK_UNSTOPPABLE_ABOMINATION;
        }

        void Reset() override
        {
            me->SetNoCallAssistance(true);
            events.Reset();
            _mortalWoundUsed = false;
        }

        void DoAction(int32 param) override
        {
            if (param == ACTION_SECOND_PHASE)
            {
                if (!me->IsInCombat())
                {
                    me->DespawnOrUnsummon(500ms);
                }
            }
            if (param == ACTION_GUARDIANS_OFF && me->IsAlive())
            {
                // flees to where it came in, then vanishes
                me->RemoveAllAuras();
                DoCastSelf(SPELL_CLEAR_ALL, true);
                Talk(EMOTE_GUARDIAN_FLEE);
                me->SetReactState(REACT_PASSIVE);
                me->SetImmuneToPC(true);
                me->GetMotionMaster()->MovePoint(0, me->GetHomePosition());
                me->DespawnOrUnsummon(7s);
            }
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (!who->IsPlayer() && !who->IsPet())
                return;

            ScriptedAI::MoveInLineOfSight(who);
        }

        void JustDied(Unit* /*killer*/) override
        {
            if (IsAbomination())
                me->GetInstanceScript()->SetData(DATA_ABOMINATION_KILLED, 0);
        }

        bool IsPackAdd() const
        {
            return me->GetEntry() == NPC_PACK_SOLDIER_OF_THE_FROZEN_WASTES || me->GetEntry() == NPC_PACK_SOUL_WEAVER ||
                me->GetEntry() == NPC_PACK_UNSTOPPABLE_ABOMINATION;
        }

        void JustEngagedWith(Unit* who) override
        {
            if (IsPackAdd())
                if (Creature* kelthuzad = me->GetInstanceScript()->GetCreature(DATA_KELTHUZAD_BOSS))
                    CAST_AI(boss_kelthuzad::boss_kelthuzadAI, kelthuzad->AI())->PullPackGroup(me->GetGUID(), who);

            me->SetInCombatWithZone();
            if (IsAbomination())
            {
                events.ScheduleEvent(EVENT_MINION_FRENZY, AbominationTick);
                events.ScheduleEvent(EVENT_MINION_MORTAL_WOUND, 0ms);
            }
            else if (me->GetEntry() == NPC_GUARDIAN_OF_ICECROWN)
            {
                events.ScheduleEvent(EVENT_MINION_BLOOD_TAP, 1s, 11s);
            }
        }

        void KilledUnit(Unit* who) override
        {
            if (who->IsPlayer())
                me->GetInstanceScript()->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            switch (events.ExecuteEvent())
            {
                case EVENT_MINION_MORTAL_WOUND:
                    if (!me->IsWithinMeleeRange(me->GetVictim()))
                    {
                        events.Repeat(250ms);
                        break;
                    }

                    if (!_mortalWoundUsed && !roll_chance_i(AbominationTickChance))
                    {
                        events.Repeat(AbominationTick);
                        break;
                    }

                    _mortalWoundUsed = true;
                    me->CastSpell(me->GetVictim(), SPELL_MORTAL_WOUND, false);
                    events.Repeat(8100ms, 12700ms);
                    break;
                case EVENT_MINION_FRENZY:
                    // 6 of 338 sniffed Abominations got to it, all of them below 1%
                    if (me->HealthBelowPct(1) && roll_chance_i(AbominationTickChance))
                    {
                        me->CastSpell(me, SPELL_FRENZY, true);
                        Talk(EMOTE_ABOMINATION_FRENZY);
                        break;
                    }
                    events.Repeat(AbominationTick);
                    break;
                case EVENT_MINION_BLOOD_TAP:
                    me->CastSpell(me->GetVictim(), SPELL_BLOOD_TAP, false);
                    events.Repeat(RAID_MODE(16100ms, 15500ms), RAID_MODE(27500ms, 20700ms));
                    break;
            }
            DoMeleeAttackIfReady();
        }
    };
};

// 28408 - Chains of Kel'Thuzad
class spell_kelthuzad_chains_of_kelthuzad : public SpellScript
{
    PrepareSpellScript(spell_kelthuzad_chains_of_kelthuzad);

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_CHAINS_OF_KELTHUZAD });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled)
            return;

        // two players, never the tank
        std::list<Unit*> targets;
        caster->AI()->SelectTargetList(targets, 2, SelectTargetMethod::Random, 0, 200.0f, true, false, -SPELL_CHAINS_OF_KELTHUZAD);
        for (Unit* target : targets)
            caster->CastSpell(target, SPELL_CHAINS_OF_KELTHUZAD, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_kelthuzad_chains_of_kelthuzad::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_kelthuzad_frost_blast : public SpellScript
{
    PrepareSpellScript(spell_kelthuzad_frost_blast);

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_FROST_BLAST });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->ToCreature())
            return;

        std::list<WorldObject*> tmplist;
        for (auto& target : targets)
        {
            if (!target->ToUnit()->HasAura(SPELL_FROST_BLAST))
            {
                tmplist.push_back(target);
            }
        }
        targets.clear();
        for (auto& itr : tmplist)
        {
            targets.push_back(itr);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kelthuzad_frost_blast::FilterTargets, EFFECT_ALL, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

class spell_kelthuzad_detonate_mana_aura : public AuraScript
{
    PrepareAuraScript(spell_kelthuzad_detonate_mana_aura);

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_MANA_DETONATION_DAMAGE });
    }

    void HandleScript(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        if (auto mana = int32(target->GetMaxPower(POWER_MANA) / 10))
        {
            mana = target->ModifyPower(POWER_MANA, -mana);
            target->CastCustomSpell(SPELL_MANA_DETONATION_DAMAGE, SPELLVALUE_BASE_POINT0, -mana * 10, target, true, nullptr, aurEff);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_kelthuzad_detonate_mana_aura::HandleScript, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class spell_kelthuzad_void_blast : public SpellScript
{
    PrepareSpellScript(spell_kelthuzad_void_blast);

    void HandleAfterHit()
    {
        Player* player = GetHitPlayer();
        if (!player)
            return;

        if (player->IsAlive())
            return;

        if (InstanceScript* instance = player->GetInstanceScript())
            instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_kelthuzad_void_blast::HandleAfterHit);
    }
};

void AddSC_boss_kelthuzad()
{
    new boss_kelthuzad();
    new boss_kelthuzad_minion();
    RegisterSpellScript(spell_kelthuzad_chains_of_kelthuzad);
    RegisterSpellScript(spell_kelthuzad_frost_blast);
    RegisterSpellScript(spell_kelthuzad_detonate_mana_aura);
    RegisterSpellScript(spell_kelthuzad_void_blast);
}
