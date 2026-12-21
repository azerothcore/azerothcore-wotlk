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

#include "Cell.h"
#include "CellImpl.h"
#include "CombatAI.h"
#include "CreatureScript.h"
#include "GridNotifiers.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
/*
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "npc_pet_dk_".
 */

/// @todo: this import is not necessary for compilation and marked as unused by the IDE
//  however, for some reasons removing it would cause a damn linking issue
//  there is probably some underlying problem with imports which should properly addressed
//  see: https://github.com/azerothcore/azerothcore-wotlk/issues/9766
#include "GridNotifiersImpl.h"

enum DeathKnightSpells
{
    SPELL_DK_SUMMON_GARGOYLE_1      = 49206,
    SPELL_DK_SUMMON_GARGOYLE_2      = 50514,
    SPELL_DK_DISMISS_GARGOYLE       = 50515,
    SPELL_DK_SANCTUARY              = 54661,
    SPELL_DK_NIGHT_OF_THE_DEAD      = 62137,
    SPELL_DK_PET_SCALING            = 61017,
    // Risen Ally
    SPELL_DK_RAISE_ALLY             = 46619,
    SPELL_GHOUL_FRENZY              = 62218,
    // Gargoyle
    SPELL_GARGOYLE_STRIKE           = 51963,
    // Army of the Dead Ghoul
    SPELL_GHOUL_LEAP                = 47482,
};

static void FollowOwner(Creature* creature)
{
    creature->AttackStop();
    if (Unit* owner = creature->GetOwner())
        creature->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, creature->GetFollowAngle());
}

static void HoldPosition(Creature* creature)
{
    if (creature->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_CONTROLLED) != NULL_MOTION_TYPE)
        return;

    creature->StopMovingOnCurrentPos();
    creature->GetMotionMaster()->Clear(false);
    creature->GetMotionMaster()->MoveIdle();
}

struct npc_pet_dk_ebon_gargoyle : ScriptedAI
{
    npc_pet_dk_ebon_gargoyle(Creature* creature) : ScriptedAI(creature)
    {
        _despawnTimer = 36000; // 30 secs + 4 fly out + 2 initial attack timer
        _despawning = false;
        _initialSelection = true;
        _command = COMMAND_ATTACK;
        _targetGUID.Clear();
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == FOLLOW_MOTION_TYPE && _command == COMMAND_FOLLOW && point == me->GetOwnerGUID().GetCounter())
            _command = COMMAND_ATTACK;
    }

    void JustExitedCombat() override
    {
        EngagementOver();
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (!_EnterEvadeMode())
            return;

        me->ClearUnitState(UNIT_STATE_EVADE);

        if (_command == COMMAND_STAY)
            return;

        if (Unit* owner = me->GetOwner())
        {
            me->GetMotionMaster()->Clear(false);
            me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, me->GetFollowAngle(), MOTION_SLOT_ACTIVE);
        }
    }

    void InitializeAI() override
    {
        ScriptedAI::InitializeAI();
        Unit* owner = me->GetOwner();
        if (!owner)
            return;

        // Xinef: Night of the Dead avoidance
        if (Aura* aur = me->GetAura(SPELL_DK_NIGHT_OF_THE_DEAD))
            if (AuraEffect* aurEff = owner->GetAuraEffect(SPELL_AURA_ADD_FLAT_MODIFIER, SPELLFAMILY_DEATHKNIGHT, 2718, 0))
                if (aur->GetEffect(0))
                    aur->GetEffect(0)->SetAmount(-aurEff->GetSpellInfo()->Effects[EFFECT_2].CalcValue());

        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->AddUnitState(UNIT_STATE_NO_ENVIRONMENT_UPD);
        _selectionTimer = 2000;
        _initialCastTimer = 0;
        _decisionTimer = 0;
    }

    void MySelectNextTarget()
    {
        Unit* owner = me->GetOwner();
        if (owner && owner->IsPlayer() && (!me->GetVictim() || me->GetVictim()->IsImmunedToSpell(sSpellMgr->GetSpellInfo(SPELL_GARGOYLE_STRIKE)) || !me->IsValidAttackTarget(me->GetVictim()) || !owner->CanSeeOrDetect(me->GetVictim())))
        {
            Unit* selection = owner->ToPlayer()->GetSelectedUnit();
            if (selection && selection != me->GetVictim() && me->IsValidAttackTarget(selection))
            {
                me->GetMotionMaster()->Clear(false);
                SetGazeOn(selection);
            }

            else if (!me->GetVictim() || !owner->CanSeeOrDetect(me->GetVictim()))
            {
                me->CombatStop(true);
                me->GetMotionMaster()->Clear(false);
                if (_command != COMMAND_STAY)
                    me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, 0.0f);

                RemoveTargetAura();
            }
        }
    }

    void AttackStart(Unit* who) override
    {
        if (_command == COMMAND_FOLLOW)
            return;

        RemoveTargetAura();
        _targetGUID = who->GetGUID();
        me->AddAura(SPELL_DK_SUMMON_GARGOYLE_1, who);
        if (_command == COMMAND_STAY)
            me->Attack(who, false);
        else
            ScriptedAI::AttackStartCaster(who, 40);
    }

    void OwnerCommandedPet(CommandStates command, Unit* target) override
    {
        if (_despawning)
            return;

        if (command == COMMAND_STAY)
        {
            _command = COMMAND_STAY;
            HoldPosition(me);
        }
        else if (command == COMMAND_FOLLOW)
        {
            _command = COMMAND_FOLLOW;
            RemoveTargetAura();
            me->InterruptNonMeleeSpells(false);
            FollowOwner(me);
        }
        else if (command == COMMAND_ATTACK)
        {
            _command = COMMAND_ATTACK;
            if (target != me->GetVictim())
                SetGazeOn(target);
        }
    }

    void RemoveTargetAura()
    {
        if (Unit* target = ObjectAccessor::GetUnit(*me, _targetGUID))
            target->RemoveAura(SPELL_DK_SUMMON_GARGOYLE_1, me->GetGUID());
    }

    void Reset() override
    {
        _selectionTimer = 0;
        me->SetReactState(REACT_PASSIVE);
        MySelectNextTarget();
    }

    // Fly away when dismissed
    void FlyAway()
    {
        RemoveTargetAura();

        // Stop Fighting
        me->CombatStop(true);
        me->ApplyModFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE, true);

        // Sanctuary
        me->CastSpell(me, SPELL_DK_SANCTUARY, true);
        me->SetReactState(REACT_PASSIVE);

        me->SetSpeed(MOVE_FLIGHT, 1.0f, true);
        me->SetSpeed(MOVE_RUN, 1.0f, true);
        float x = me->GetPositionX() + 20 * cos(me->GetOrientation());
        float y = me->GetPositionY() + 20 * std::sin(me->GetOrientation());
        float z = me->GetPositionZ() + 40;
        me->DisableSpline();
        me->GetMotionMaster()->Clear(false);

        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->GetMotionMaster()->MoveCharge(x, y, z, 7.0f, 1);

        _despawning = true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_initialSelection)
        {
            _initialSelection = false;
            float x = me->GetPositionX();
            float y = me->GetPositionY();
            float z = me->GetPositionZ();
            if (Unit* owner = me->GetOwner())
                z = owner->GetPositionZ();

            z = me->GetMapHeight(x, y, z, true, MAX_FALL_DISTANCE);

            // Find victim of Summon Gargoyle spell
            std::list<Unit*> targets;
            Acore::AnyUnfriendlyUnitInObjectRangeCheck u_check(me, me, 50.0f);
            Acore::UnitListSearcher<Acore::AnyUnfriendlyUnitInObjectRangeCheck> searcher(me, targets, u_check);
            Cell::VisitObjects(me, searcher, 50.0f);
            for (auto const& target : targets)
                if (target->GetAura(SPELL_DK_SUMMON_GARGOYLE_1, me->GetOwnerGUID()))
                {
                    target->RemoveAura(SPELL_DK_SUMMON_GARGOYLE_1, me->GetOwnerGUID());
                    SetGazeOn(target);
                    _targetGUID = target->GetGUID();

                    float hoverZ = target->GetPositionZ() + 8.0f;
                    if (target->IsWithinLOS(target->GetPositionX(), target->GetPositionY(), hoverZ))
                    {
                        x = target->GetPositionX();
                        y = target->GetPositionY();
                        z = hoverZ;
                    }

                    break;
                }

            me->GetMotionMaster()->MoveCharge(x, y, z, 7.0f, 1);
        }
        if (_despawnTimer > 4000)
        {
            _despawnTimer -= diff;
            if (_command == COMMAND_FOLLOW)
                return;

            _decisionTimer -= diff;
            if (!UpdateVictimWithGaze())
            {
                // Re-engage if we still have a valid victim but lost engagement
                // (e.g., PvP combat reference expired during CC like Cyclone)
                if (Unit* victim = me->GetVictim())
                {
                    if (me->IsValidAttackTarget(victim))
                    {
                        me->EngageWithTarget(victim);
                        return;
                    }
                }
                MySelectNextTarget();
                return;
            }

            _initialCastTimer += diff;
            _selectionTimer += diff;
            if (_selectionTimer >= 1000)
            {
                MySelectNextTarget();
                _selectionTimer = 0;
            }

            if (_decisionTimer <= 0)
            {
                _decisionTimer += 400;
                if (_initialCastTimer >= 2000 && !me->HasUnitState(UNIT_STATE_CASTING | UNIT_STATE_LOST_CONTROL) && me->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_CONTROLLED) == NULL_MOTION_TYPE && rand_chance() > 20.0f)
                {
                    if (me->HasSilenceAura() || me->GetSpellHistory()->IsSchoolLocked(SPELL_SCHOOL_MASK_NATURE))
                    {
                        if (_command != COMMAND_STAY)
                            me->GetMotionMaster()->MoveChase(me->GetVictim());
                    }
                    else
                    {
                        if (_command != COMMAND_STAY)
                            me->GetMotionMaster()->MoveChase(me->GetVictim(), 40);

                        if (!me->IsWithinMeleeRange(me->GetVictim()))
                            DoCastVictim(SPELL_GARGOYLE_STRIKE);
                    }
                }
            }

            Unit* victim = me->GetVictim();
            if (victim && me->IsWithinMeleeRange(victim))
            {
                me->Attack(victim, true);
                DoMeleeAttackIfReady();
            }
        }
        else
        {
            if (!_despawning)
                FlyAway();

            if (_despawnTimer > diff)
                _despawnTimer -= diff;
            else
                me->DespawnOrUnsummon();
        }
    }

private:
    ObjectGuid _targetGUID;
    uint32 _despawnTimer;
    uint32 _selectionTimer;
    uint32 _initialCastTimer;
    int32 _decisionTimer;
    bool _despawning;
    bool _initialSelection;
    CommandStates _command;
};

struct npc_pet_dk_ghoul : public CombatAI
{
    npc_pet_dk_ghoul(Creature* c) : CombatAI(c) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (!summoner || !summoner->IsPlayer())
            return;

        // Remember the owner's target so we can attack it after the rising stun expires.
        if (Unit* victim = summoner->ToPlayer()->GetVictim())
            _summonTargetGUID = victim->GetGUID();
    }

    void UpdateAI(uint32 diff) override
    {
        // While stunned (rising animation), don't run CombatAI - just wait.
        if (me->HasUnitState(UNIT_STATE_STUNNED))
            return;

        // Once the stun expires, attack the saved target from summon time.
        if (!_summonTargetGUID.IsEmpty())
        {
            if (Unit* target = ObjectAccessor::GetUnit(*me, _summonTargetGUID))
            {
                if (target->IsAlive() && me->IsValidAttackTarget(target))
                    AttackStart(target);
            }
            _summonTargetGUID.Clear();
        }

        CombatAI::UpdateAI(diff);
    }

    void JustDied(Unit* /*who*/) override
    {
        if (me->IsGuardian() || me->IsSummon())
            me->ToTempSummon()->UnSummon();
    }

private:
    ObjectGuid _summonTargetGUID;
};

struct npc_pet_dk_risen_ally : public PossessedAI
{
    npc_pet_dk_risen_ally(Creature* c) : PossessedAI(c) { }

    void OnCharmed(bool apply) override
    {
        if (!apply)
            if (Unit* owner = me->GetCharmerOrOwner())
                if (Player* player = owner->ToPlayer())
                {
                    player->RemoveAurasDueToSpell(SPELL_DK_RAISE_ALLY); // Remove Raise Ally aura
                    player->RemoveAurasDueToSpell(SPELL_GHOUL_FRENZY); // Remove Frenzy aura
                    //player->ClearResurrectRequestData();
                }
    }
};

struct npc_pet_dk_army_of_the_dead : public CombatAI
{
    npc_pet_dk_army_of_the_dead(Creature* creature) : CombatAI(creature) { }

    void InitializeAI() override
    {
        CombatAI::InitializeAI();
        // Leap targets a friend or an enemy, so CombatAI would cast it on the ghoul itself.
        std::erase(spells, static_cast<uint32>(SPELL_GHOUL_LEAP));
    }

    void Reset() override
    {
        CombatAI::Reset();
        scheduler.CancelAll();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_DEFENSIVE);
    }

    void JustEngagedWith(Unit* who) override
    {
        CombatAI::JustEngagedWith(who);

        // Leap fails inside its 5 yard minimum range, so keep retrying while the ghoul is in melee.
        scheduler.Schedule(0s, [this](TaskContext context)
        {
            // A ghoul on Stay only fights what reaches it, so it must not leap off its position.
            if (_command != COMMAND_STAY && DoCastVictim(SPELL_GHOUL_LEAP) == SPELL_CAST_OK)
                context.Repeat(20s);
            else
                context.Repeat(1s);
        });
    }

    // Restrict MoveInLineOfSight aggro to targets already fighting our owner,
    // so ghouls don't pull extra packs on their own.
    bool CanAIAttack(Unit const* target) const override
    {
        if (!target)
            return false;
        Unit* owner = me->GetOwner();
        if (owner && !target->IsInCombatWith(owner))
            return false;
        return CombatAI::CanAIAttack(target);
    }

    void AttackStart(Unit* who) override
    {
        if (_command == COMMAND_FOLLOW)
            return;

        if (_command == COMMAND_STAY)
        {
            if (me->IsWithinMeleeRange(who))
                me->Attack(who, true);

            return;
        }

        CombatAI::AttackStart(who);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        CombatAI::EnterEvadeMode(why);

        if (_command == COMMAND_STAY)
            HoldPosition(me);
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == FOLLOW_MOTION_TYPE && _command == COMMAND_FOLLOW && point == me->GetOwnerGUID().GetCounter())
            _command = COMMAND_ATTACK;
    }

    // Owner started attacking a target — engage immediately.
    // We bypass OnOwnerCombatInteraction because CanStartAttack -> CanAIAttack
    // may reject the target before combat refs are established.
    void OwnerAttacked(Unit* target) override
    {
        if (!target || !me->IsAlive() || me->HasReactState(REACT_PASSIVE))
            return;
        if (me->IsValidAttackTarget(target))
            AttackStart(target);
    }

    // Owner was attacked — help defend.
    void OwnerAttackedBy(Unit* attacker) override
    {
        if (!attacker || !me->IsAlive() || me->HasReactState(REACT_PASSIVE))
            return;
        if (me->IsValidAttackTarget(attacker))
            AttackStart(attacker);
    }

    void OwnerCommandedPet(CommandStates command, Unit* target) override
    {
        if (command == COMMAND_STAY)
        {
            _command = COMMAND_STAY;
            HoldPosition(me);
        }
        else if (command == COMMAND_FOLLOW)
        {
            _command = COMMAND_FOLLOW;
            FollowOwner(me);
        }
        else if (command == COMMAND_ATTACK)
        {
            if (_command == COMMAND_ATTACK && target == me->GetVictim())
                return;

            _command = COMMAND_ATTACK;
            me->AttackStop();
            AttackStart(target);
        }
    }

    void OwnerChangedPetReactState(ReactStates state) override
    {
        me->SetReactState(state);
        if (state == REACT_PASSIVE)
            me->AttackStop();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_command == COMMAND_FOLLOW)
            return;

        if (me->HasReactState(REACT_PASSIVE))
        {
            Unit* victim = me->GetVictim();
            if (victim && me->IsValidAttackTarget(victim))
                DoMeleeAttackIfReady();
            else if (_command != COMMAND_STAY && !me->HasUnitState(UNIT_STATE_FOLLOW))
                FollowOwner(me);

            return;
        }

        if (!me->IsEngaged())
        {
            // Re-engage if we still have a valid victim but lost engagement
            // (e.g., combat reference expired during CC like knockback)
            if (Unit* victim = me->GetVictim())
                if (me->IsValidAttackTarget(victim))
                    me->EngageWithTarget(victim);
            return;
        }

        scheduler.Update(diff);
        CombatAI::UpdateAI(diff);
    }

private:
    CommandStates _command = COMMAND_ATTACK;
};

struct npc_pet_dk_dancing_rune_weapon : public NullCreatureAI
{
    npc_pet_dk_dancing_rune_weapon(Creature* creature) : NullCreatureAI(creature) { }

    void InitializeAI() override
    {
        me->AddAura(SPELL_HUNTER_PET_SCALING_04, me);
        if (Unit* owner = me->GetOwner())
            me->GetMotionMaster()->MoveFollow(owner, 0.01f, me->GetFollowAngle(), MOTION_SLOT_CONTROLLED);

        NullCreatureAI::InitializeAI();
    }
};

class spell_pet_dk_gargoyle_strike : public SpellScript
{
    PrepareSpellScript(spell_pet_dk_gargoyle_strike);

    void HandleDamageCalc(SpellEffIndex /*effIndex*/)
    {
        int32 damage = GetEffectValue();
        if (Unit* caster = GetCaster())
            if (caster->GetLevel() >= 60)
                damage += (caster->GetLevel() - 60) * 3;

        SetEffectValue(damage);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_pet_dk_gargoyle_strike::HandleDamageCalc, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

void AddSC_deathknight_pet_scripts()
{
    RegisterCreatureAI(npc_pet_dk_ebon_gargoyle);
    RegisterCreatureAI(npc_pet_dk_ghoul);
    RegisterCreatureAI(npc_pet_dk_risen_ally);
    RegisterCreatureAI(npc_pet_dk_army_of_the_dead);
    RegisterCreatureAI(npc_pet_dk_dancing_rune_weapon);
    RegisterSpellScript(spell_pet_dk_gargoyle_strike);
}
