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
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "naxxramas.h"

enum Yells
{
    EMOTE_AIR_PHASE         = 0,
    EMOTE_GROUND_PHASE      = 1,
    EMOTE_BREATH            = 2,
    EMOTE_ENRAGE            = 3
};

enum Spells
{
    // Fight
    SPELL_FROST_AURA                = 28531,
    SPELL_CLEAVE                    = 19983,
    SPELL_TAIL_SWEEP                = 55697,
    SPELL_SUMMON_BLIZZARD           = 28560,
    SPELL_LIFE_DRAIN                = 28542,
    SPELL_BERSERK                   = 26662,
    SPELL_ACHIEVEMENT_CHECK         = 60539,

    // Ice block
    SPELL_ICEBOLT_CAST              = 28526,
    SPELL_ICEBOLT_TRIGGER           = 28522,
    SPELL_ICEBOLT_IMMUNITY          = 31800,
    SPELL_FROST_MISSILE             = 30101,
    SPELL_FROST_EXPLOSION           = 28524,
    SPELL_FROST_BREATH_ANTICHEAT    = 29318,

    SPELL_WING_BUFFET               = 29328,
    SPELL_CHILL                     = 28547,

    // Visuals
    SPELL_SAPPHIRON_DIES            = 29357
};

enum Misc
{
    GO_ICE_BLOCK                    = 181247,
    NPC_BLIZZARD                    = 16474,
    NPC_WING_BUFFET                 = 17025,

    POINT_CENTER                    = 1
};

enum Events
{
    EVENT_BERSERK                   = 1,
    EVENT_CLEAVE                    = 2,
    EVENT_TAIL_SWEEP                = 3,
    EVENT_LIFE_DRAIN                = 4,
    EVENT_BLIZZARD                  = 5,
    EVENT_FLIGHT_START              = 6,
    EVENT_FLIGHT_LIFTOFF            = 7,
    EVENT_FLIGHT_ICEBOLT            = 8,
    EVENT_FLIGHT_BREATH             = 9,
    EVENT_FLIGHT_SPELL_EXPLOSION    = 10,
    EVENT_LAND                      = 11,
    EVENT_GROUND                    = 12,
    EVENT_HUNDRED_CLUB              = 13,
    EVENT_FLIGHT_AIR_EMOTE          = 14,
    EVENT_FLIGHT_BREATH_EMOTE       = 15
};

Position const WingBuffetPosition = { 3521.13f, -5236.96f, 138.2f, 0.0f };

class boss_sapphiron : public CreatureScript
{
public:
    boss_sapphiron() : CreatureScript("boss_sapphiron") { }

    CreatureAI* GetAI(Creature* pCreature) const override
    {
        return GetNaxxramasAI<boss_sapphironAI>(pCreature);
    }

    struct boss_sapphironAI : public BossAI
    {
        explicit boss_sapphironAI(Creature* c) : BossAI(c, BOSS_SAPPHIRON)
        {
            // ice blocks form while she casts the next Icebolt
            scheduler.ClearValidator();
        }

        uint8 iceboltCount{};
        uint32 spawnTimer{};
        uint32 birthDelay{};
        GuidList blockList;

        void InitializeAI() override
        {
            // already killed: no birth when the instance is loaded again
            if (instance->GetBossState(BOSS_SAPPHIRON) == DONE)
            {
                ScriptedAI::InitializeAI();
                return;
            }

            me->SummonGameObject(GO_SAPPHIRON_BIRTH, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 0, 0, 0, 0, 0, 0);
            me->SetVisible(false);
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetReactState(REACT_PASSIVE);
            ScriptedAI::InitializeAI();
        }

        bool IsInRoom()
        {
            if (me->GetExactDist(3523.5f, -5235.3f, 137.6f) > 100.0f)
            {
                EnterEvadeMode();
                return false;
            }
            return true;
        }

        void Reset() override
        {
            BossAI::Reset();
            if (me->IsVisible())
                me->SetReactState(REACT_AGGRESSIVE);

            iceboltCount = 0;
            spawnTimer = 0;
            blockList.clear();
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ICEBOLT_IMMUNITY);

            std::list<GameObject*> iceBlocks;
            me->GetGameObjectListWithEntryInGrid(iceBlocks, GO_ICE_BLOCK, SIZE_OF_GRIDS);
            for (GameObject* iceBlock : iceBlocks)
                me->RemoveGameObject(iceBlock, true);

            me->SetAnimTier(AnimTier::Fly);
        }

        void EnterEvadeMode(EvadeReason why = EVADE_REASON_OTHER) override
        {
            if (me->IsHovering())
            {
                me->SetDisableGravity(false);
                me->SetHover(false);
            }

            BossAI::EnterEvadeMode(why);
        }

        void EnterCombatSelfFunction()
        {
            Map::PlayerList const& PlList = me->GetMap()->GetPlayers();
            if (PlList.IsEmpty())
                return;

            for (auto const& i : PlList)
            {
                if (Player* player = i.GetSource())
                {
                    if (player->IsGameMaster())
                        continue;

                    if (player->IsAlive() && me->GetDistance(player) < 80.0f)
                    {
                        me->SetInCombatWith(player);
                        player->SetInCombatWith(me);
                        me->AddThreat(player, 0.0f);
                    }
                }
            }
        }

        void JustEngagedWith(Unit* who) override
        {
            BossAI::JustEngagedWith(who);
            EnterCombatSelfFunction();
            me->CastSpell(me, SPELL_FROST_AURA, true);
            events.ScheduleEvent(EVENT_BERSERK, 15min);
            events.ScheduleEvent(EVENT_CLEAVE, 5700ms, 7500ms);
            events.ScheduleEvent(EVENT_TAIL_SWEEP, RAID_MODE(5300ms, 6200ms), RAID_MODE(11600ms, 14200ms));
            events.ScheduleEvent(EVENT_LIFE_DRAIN, RAID_MODE(10000ms, 11300ms), RAID_MODE(11700ms, 12300ms));
            events.ScheduleEvent(EVENT_BLIZZARD, RAID_MODE(16100ms, 10100ms), RAID_MODE(16500ms, 11100ms));
            // the liftoff emote comes 47.1-52.4 s (10) / 47.8-52.6 s (25) after the pull. Taken off here:
            // the walk to the center (0-1.9 s, 0.6 s on average) and 1.9 s from there to the emote
            events.ScheduleEvent(EVENT_FLIGHT_START, RAID_MODE(44600ms, 45300ms), RAID_MODE(49900ms, 50100ms));
            events.ScheduleEvent(EVENT_HUNDRED_CLUB, 5000ms, 6500ms);
        }

        void JustDied(Unit*  killer) override
        {
            BossAI::JustDied(killer);
            me->CastSpell(me, SPELL_SAPPHIRON_DIES, true);
        }

        void DoAction(int32 param) override
        {
            if (param == ACTION_SAPPHIRON_BIRTH)
            {
                spawnTimer = 1;
                birthDelay = urand(19700, 24700);
            }
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type == POINT_MOTION_TYPE && id == POINT_CENTER)
            {
                events.ScheduleEvent(EVENT_FLIGHT_LIFTOFF, 1600ms);
            }
        }

        void SpellHitTarget(Unit* target, SpellInfo const* spellInfo) override
        {
            if (spellInfo->Id == SPELL_ICEBOLT_CAST)
            {
                me->CastSpell(target, SPELL_ICEBOLT_TRIGGER, true);
                // the ice block forms a moment after the hit
                ObjectGuid const targetGUID = target->GetGUID();
                scheduler.Schedule(1700ms, 2000ms, [this, targetGUID](TaskContext /*context*/)
                {
                    if (Unit* frozen = ObjectAccessor::GetUnit(*me, targetGUID))
                    {
                        frozen->CastSpell(frozen, SPELL_ICEBOLT_IMMUNITY, true);
                        me->SummonGameObject(GO_ICE_BLOCK, frozen->GetPositionX(), frozen->GetPositionY(),
                            frozen->GetPositionZ(), frozen->GetOrientation(), 0.0f, 0.0f, 0.0f, 0.0f, 0);
                    }
                });
            }
        }

        void KilledUnit(Unit* who) override
        {
            if (who->IsPlayer())
                instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
        }

        void UpdateAI(uint32 diff) override
        {
            if (spawnTimer)
            {
                spawnTimer += diff;
                if (spawnTimer >= birthDelay)
                {
                    me->SetVisible(true);
                    me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    me->SetReactState(REACT_AGGRESSIVE);
                    spawnTimer = 0;
                }
                return;
            }

            if (!IsInRoom())
                return;

            if (!UpdateVictim())
                return;

            events.Update(diff);
            scheduler.Update(diff);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            switch (events.ExecuteEvent())
            {
                case EVENT_BERSERK:
                    Talk(EMOTE_ENRAGE);
                    me->CastSpell(me, SPELL_BERSERK, true);
                    return;
                case EVENT_CLEAVE:
                    me->CastSpell(me->GetVictim(), SPELL_CLEAVE, false);
                    events.Repeat(RAID_MODE(6400ms, 6000ms), RAID_MODE(9700ms, 8500ms));
                    return;
                case EVENT_TAIL_SWEEP:
                    me->CastSpell(me, SPELL_TAIL_SWEEP, false);
                    events.Repeat(RAID_MODE(6400ms, 8500ms), RAID_MODE(11300ms, 11000ms));
                    return;
                case EVENT_LIFE_DRAIN:
                    me->CastCustomSpell(SPELL_LIFE_DRAIN, SPELLVALUE_MAX_TARGETS, RAID_MODE(2, 5), me, false);
                    events.Repeat(20600ms, RAID_MODE(29100ms, 26700ms));
                    return;
                case EVENT_BLIZZARD:
                    DoCastAOE(SPELL_SUMMON_BLIZZARD);
                    events.Repeat(RAID_MODE(21000ms, 15800ms));
                    return;
                case EVENT_FLIGHT_START:
                    if (me->HealthBelowPct(11))
                    {
                        return;
                    }
                    // the ground spells start over after landing
                    events.CancelEvent(EVENT_CLEAVE);
                    events.CancelEvent(EVENT_TAIL_SWEEP);
                    events.CancelEvent(EVENT_LIFE_DRAIN);
                    events.CancelEvent(EVENT_BLIZZARD);
                    events.CancelEvent(EVENT_HUNDRED_CLUB);
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    float x, y, z, o;
                    me->GetHomePosition(x, y, z, o);
                    me->GetMotionMaster()->MovePoint(POINT_CENTER, x, y, z, FORCED_MOVEMENT_NONE, 0.f, o);
                    return;
                case EVENT_FLIGHT_LIFTOFF:
                    me->GetMotionMaster()->MoveIdle();
                    me->SendMeleeAttackStop(me->GetVictim());
                    me->HandleEmoteCommand(EMOTE_ONESHOT_LIFTOFF);
                    me->SetDisableGravity(true);
                    me->SetHover(true);
                    me->SummonCreature(NPC_WING_BUFFET, WingBuffetPosition, TEMPSUMMON_TIMED_DESPAWN, 20500);
                    events.ScheduleEvent(EVENT_FLIGHT_AIR_EMOTE, 300ms);
                    return;
                case EVENT_FLIGHT_AIR_EMOTE:
                    Talk(EMOTE_AIR_PHASE);
                    events.ScheduleEvent(EVENT_FLIGHT_ICEBOLT, RAID_MODE(3000ms, 3450ms));
                    iceboltCount = RAID_MODE(2, 3);
                    return;
                case EVENT_FLIGHT_ICEBOLT:
                    {
                        std::vector<Unit*> targets;
                        auto i = me->GetThreatMgr().GetUnsortedThreatList().begin();
                        for (; i != me->GetThreatMgr().GetUnsortedThreatList().end(); ++i)
                        {
                            if ((*i)->GetVictim()->IsPlayer())
                            {
                                bool inList = false;
                                if (!blockList.empty())
                                {
                                    for (GuidList::const_iterator itr = blockList.begin(); itr != blockList.end(); ++itr)
                                    {
                                        if ((*i)->GetVictim()->GetGUID() == *itr)
                                        {
                                            inList = true;
                                            break;
                                        }
                                    }
                                }
                                if (!inList)
                                {
                                    targets.push_back((*i)->GetVictim());
                                }
                            }
                        }

                        if (!targets.empty() && iceboltCount)
                        {
                            auto itr = targets.begin();
                            advance(itr, urand(0, targets.size() - 1));
                            me->CastSpell(*itr, SPELL_ICEBOLT_CAST, false);
                            blockList.push_back((*itr)->GetGUID());
                            --iceboltCount;
                        }

                        if (!targets.empty() && iceboltCount)
                            events.ScheduleEvent(EVENT_FLIGHT_ICEBOLT, RAID_MODE(3230ms, 3640ms));
                        else
                            events.ScheduleEvent(EVENT_FLIGHT_BREATH_EMOTE, RAID_MODE(3300ms, 3600ms),
                                RAID_MODE(4700ms, 3900ms));
                        return;
                    }
                case EVENT_FLIGHT_BREATH_EMOTE:
                    Talk(EMOTE_BREATH);
                    events.ScheduleEvent(EVENT_FLIGHT_BREATH, RAID_MODE(3000ms, 2200ms));
                    return;
                case EVENT_FLIGHT_BREATH:
                    me->CastSpell(me, SPELL_FROST_MISSILE, false);
                    events.ScheduleEvent(EVENT_FLIGHT_SPELL_EXPLOSION, RAID_MODE(8100ms, 7300ms));
                    return;
                case EVENT_FLIGHT_SPELL_EXPLOSION:
                    me->CastSpell(me, SPELL_FROST_EXPLOSION, true);
                    DoCastAOE(SPELL_FROST_BREATH_ANTICHEAT, true);
                    if (!blockList.empty())
                    {
                        for (GuidList::const_iterator itr = blockList.begin(); itr != blockList.end(); ++itr)
                        {
                            if (Unit* block = ObjectAccessor::GetUnit(*me, *itr))
                            {
                                block->RemoveAurasDueToSpell(SPELL_ICEBOLT_TRIGGER);
                                block->RemoveAurasDueToSpell(SPELL_ICEBOLT_IMMUNITY);
                            }
                        }
                    }
                    blockList.clear();
                    me->RemoveAllGameObjects();
                    events.ScheduleEvent(EVENT_LAND, 3250ms);
                    // lands 3.25 s after the explosion and fights again 6.7 s (10) / 7.5 s (25) after it
                    events.ScheduleEvent(EVENT_GROUND, RAID_MODE(6700ms, 7500ms));
                    return;
                case EVENT_LAND:
                    me->HandleEmoteCommand(EMOTE_ONESHOT_LAND);
                    me->SetDisableGravity(false);
                    me->SetHover(false);
                    return;
                case EVENT_GROUND:
                    DoCastAOE(SPELL_SUMMON_BLIZZARD);
                    Talk(EMOTE_GROUND_PHASE);
                    me->SetReactState(REACT_AGGRESSIVE);
                    me->SetInCombatWithZone();
                    events.ScheduleEvent(EVENT_CLEAVE, 0ms, 3s);
                    events.ScheduleEvent(EVENT_TAIL_SWEEP, 0ms, 4600ms);
                    events.ScheduleEvent(EVENT_LIFE_DRAIN, 0ms, 3s);
                    events.ScheduleEvent(EVENT_BLIZZARD, RAID_MODE(21000ms, 15800ms));
                    events.ScheduleEvent(EVENT_HUNDRED_CLUB, 1000ms, 1400ms);
                    // the liftoff emote comes 60.1-66.7 s (10) / 58.3-62.1 s (25) after this Blizzard.
                    // She rarely leaves the center, so only the 1.9 s before the emote are taken off
                    events.ScheduleEvent(EVENT_FLIGHT_START, RAID_MODE(58200ms, 56400ms), RAID_MODE(64800ms, 60200ms));
                    return;
                case EVENT_HUNDRED_CLUB:
                    DoCastAOE(SPELL_ACHIEVEMENT_CHECK, true);
                    events.Repeat(30300ms, 31200ms);
                    return;
            }
            DoMeleeAttackIfReady();
        }
    };
};

class spell_sapphiron_frost_explosion : public SpellScript
{
    PrepareSpellScript(spell_sapphiron_frost_explosion);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        float x, y, z;
        GetExplTargetDest()->GetPosition(x, y, z);
        targets.remove_if([caster, x, y, z](WorldObject* target) -> bool
        {
            Unit* unit = target->ToUnit();
            if (unit && unit->HasUnitState(UNIT_STATE_MELEE_ATTACKING) && unit->IsWithinMeleeRange(caster))
                return false;

            return !target->IsWithinLOS(x, y, z, VMAP::ModelIgnoreFlags::M2);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sapphiron_frost_explosion::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

struct npc_sapphiron_blizzard : public ScriptedAI
{
    npc_sapphiron_blizzard(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _summonerGUID = summoner->GetGUID();
        // Chill at once, then every 3 s. The first one is the 10-man version in both sizes
        DoCastSelf(SPELL_CHILL);
        _scheduler.Schedule(3s, [this](TaskContext context)
        {
            DoCastSelf(me->m_spells[0]);
            context.Repeat();
        });
        // follows someone in the fight, and switches to someone else every so often
        _scheduler.Schedule(1800ms, 9800ms, [this](TaskContext context)
        {
            if (Creature* sapphiron = ObjectAccessor::GetCreature(*me, _summonerGUID))
                if (sapphiron->IsAIEnabled)
                    if (Unit* target = sapphiron->AI()->SelectTarget(SelectTargetMethod::Random, 0, 0.0f, false))
                        me->GetMotionMaster()->MoveFollow(target, 0.0f, 0.0f);
            context.Repeat(1800ms, 9800ms);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    ObjectGuid _summonerGUID;
    TaskScheduler _scheduler;
};

// 17025 - Sapphiron's Wing Buffet
struct npc_sapphiron_wing_buffet : public NullCreatureAI
{
    npc_sapphiron_wing_buffet(Creature* creature) : NullCreatureAI(creature)
    {
        // knocks back everyone near the center 20 times, once a second
        _scheduler.Schedule(1100ms, [this](TaskContext context)
        {
            DoCastSelf(SPELL_WING_BUFFET, true);
            if (context.GetRepeatCounter() < 19)
                context.Repeat(1s);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 29328 - Sapphiron's Wing Buffet
class spell_sapphiron_wing_buffet : public SpellScript
{
    PrepareSpellScript(spell_sapphiron_wing_buffet);

    // its area target takes everyone in range, Sapphiron included
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([this, caster](WorldObject* target) -> bool
        {
            Unit* unit = target->ToUnit();
            return !unit || !caster->IsValidAttackTarget(unit, GetSpellInfo());
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sapphiron_wing_buffet::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 28560 - Summon Blizzard
class spell_sapphiron_summon_blizzard : public SpellScript
{
    PrepareSpellScript(spell_sapphiron_summon_blizzard);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Acore::Containers::RandomResize(targets, 1);
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        if (Creature* blizzard = GetCaster()->SummonCreature(NPC_BLIZZARD, *target, TEMPSUMMON_TIMED_DESPAWN,
            urand(30300, 31400)))
            blizzard->GetMotionMaster()->MoveFollow(target, 0.0f, 0.0f);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sapphiron_summon_blizzard::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sapphiron_summon_blizzard::HandleScript, EFFECT_0,
            SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 60539 - Sapphiron Achievement Check
class spell_sapphiron_achievement_check : public SpellScript
{
    PrepareSpellScript(spell_sapphiron_achievement_check);

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetHitPlayer();
        if (!player || player->GetResistance(SPELL_SCHOOL_FROST) <= 100)
            return;

        if (InstanceScript* instance = player->GetInstanceScript())
            instance->SetData(DATA_HUNDRED_CLUB, 0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sapphiron_achievement_check::HandleScript, EFFECT_0,
            SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

void AddSC_boss_sapphiron()
{
    new boss_sapphiron();
    RegisterNaxxramasCreatureAI(npc_sapphiron_blizzard);
    RegisterNaxxramasCreatureAI(npc_sapphiron_wing_buffet);
    RegisterSpellScript(spell_sapphiron_frost_explosion);
    RegisterSpellScript(spell_sapphiron_wing_buffet);
    RegisterSpellScript(spell_sapphiron_summon_blizzard);
    RegisterSpellScript(spell_sapphiron_achievement_check);
}
