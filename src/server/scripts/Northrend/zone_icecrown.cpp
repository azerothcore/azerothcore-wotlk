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

#include "AreaDefines.h"
#include "CombatAI.h"
#include "CreatureScript.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameObjectScript.h"
#include "MoveSplineInit.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedEscortAI.h"
#include "ScriptedGossip.h"
#include "SmartScriptMgr.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

enum eBKG
{
    QUEST_BLACK_KNIGHT_CURSE            = 14016,

    NPC_CULT_ASSASSIN                   = 35127,
    NPC_CULT_SABOTEUR                   = 35116,
};

class npc_black_knight_graveyard : public CreatureScript
{
public:
    npc_black_knight_graveyard() : CreatureScript("npc_black_knight_graveyard") { }

    struct npc_black_knight_graveyardAI : public ScriptedAI
    {
        npc_black_knight_graveyardAI(Creature* creature) : ScriptedAI(creature)
        {
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (!who->IsPlayer() || me->GetDistance(who) > 8.0f || who->ToPlayer()->GetQuestStatus(QUEST_BLACK_KNIGHT_CURSE) != QUEST_STATUS_INCOMPLETE)
                return;

            if (me->FindNearestCreature(NPC_CULT_ASSASSIN, 30.0f))
                return;

            me->SummonCreature(NPC_CULT_ASSASSIN, 8452.50f, 459.08f, 596.08f, 0.93f, TEMPSUMMON_CORPSE_DESPAWN);
            me->SummonCreature(NPC_CULT_SABOTEUR, 8455.47f, 458.64f, 596.08f, 2.36f, TEMPSUMMON_CORPSE_DESPAWN);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_black_knight_graveyardAI(creature);
    }
};

enum valhalas
{
    QUEST_BFV_FALLEN_HEROES                     = 13214,
    QUEST_BFV_DARK_MASTER                       = 13215,
    QUEST_BFV_SIGRID                            = 13216,
    QUEST_BFV_CARNAGE                           = 13217,
    QUEST_BFV_THANE                             = 13218,
    QUEST_BFV_FINAL                             = 13219,

    EVENT_VALHALAS_FIRST                        = 1,
    EVENT_VALHALAS_SECOND                       = 2,
    EVENT_VALHALAS_THIRD                        = 3,
    EVENT_VALHALAS_CHECK_PLAYER                 = 4,
    EVENT_VALHALAS_THIRD_2                      = 5,

    // Fallen Heroes
    NPC_ELDRETH                                 = 31195,
    NPC_GENESS                                  = 31193,
    NPC_JHADRAS                                 = 31191,
    NPC_MASUD                                   = 31192,
    NPC_RITH                                    = 31196,
    NPC_TALLA                                   = 31194,

    NPC_DARK_MASTER                             = 31222,
    NPC_SIGRID                                  = 31242,
    NPC_CARNAGE                                 = 31271,
    NPC_THANE                                   = 31277,
    NPC_PRINCE                                  = 14688, // no mistake

    SAY_FALLEN_HEROES_ACCEPT                    = 0,
    SAY_FALLEN_HEROES_CHALLENGERS               = 1,
    SAY_FALLEN_HEROES_STAKES                    = 2,
    EMOTE_FALLEN_HEROES_ARRIVE                  = 3,
    SAY_FALLEN_HEROES_VICTORY                   = 4,

    SAY_DARK_MASTER_ACCEPT                      = 5,
    SAY_DARK_MASTER_CHALLENGERS                 = 6,
    EMOTE_DARK_MASTER_ARRIVE                    = 7,
    SAY_DARK_MASTER_VICTORY                     = 8,

    SAY_SIGRID_ACCEPT                           = 9,
    EMOTE_SIGRID_ARRIVE                         = 10,
    SAY_SIGRID_VICTORY                          = 11,

    SAY_CARNAGE_ACCEPT                          = 12,
    SAY_CARNAGE_CHALLENGERS                     = 13,
    EMOTE_CARNAGE_ARRIVE                        = 14,
    SAY_CARNAGE_VICTORY                         = 15,

    SAY_THANE_ACCEPT                            = 16,
    SAY_THANE_CHALLENGERS                       = 17,
    EMOTE_THANE_ARRIVE                          = 18,
    SAY_THANE_VICTORY                           = 19,

    SAY_FINAL_ACCEPT                            = 20,
    SAY_FINAL_CHALLENGERS                       = 21,
    SAY_FINAL_OPPONENT                          = 22,
    EMOTE_FINAL_ARRIVE                          = 23,
    SAY_FINAL_VICTORY                           = 24,
    SAY_FINAL_CHAMPION_1                        = 25,
    SAY_FINAL_CHAMPION_2                        = 26,
};

class npc_battle_at_valhalas : public CreatureScript
{
public:
    npc_battle_at_valhalas() : CreatureScript("npc_battle_at_valhalas") { }

    struct npc_battle_at_valhalasAI : public ScriptedAI
    {
        npc_battle_at_valhalasAI(Creature* creature) : ScriptedAI(creature), summons(me)
        {
        }

        EventMap events;
        SummonList summons;
        ObjectGuid playerGUID;
        uint32 currentQuest;

        void Reset() override
        {
            ResetData();
        }

        void JustReachedHome() override
        {
            me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
        }

        void ResetData()
        {
            events.Reset();
            summons.DespawnAll();
            playerGUID.Clear();
            currentQuest = 0;
            me->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER | UNIT_NPC_FLAG_GOSSIP);
        }

        void JustSummoned(Creature* creature) override
        {
            summons.Summon(creature);
            if (creature->GetEntry() != NPC_PRINCE)
                if (Player* player = ObjectAccessor::GetPlayer(*me, playerGUID))
                    creature->AI()->AttackStart(player);
        }

        void PrepareSummons()
        {
            switch (currentQuest)
            {
                case QUEST_BFV_FALLEN_HEROES:
                    me->SummonCreature(NPC_ELDRETH, 8245.5f, 3522.7f, 627.67f, 3.11f, TEMPSUMMON_MANUAL_DESPAWN, 30000);
                    me->SummonCreature(NPC_GENESS, 8217.45f, 3546.0f, 628.20f, 4.41f, TEMPSUMMON_MANUAL_DESPAWN, 30000);
                    me->SummonCreature(NPC_JHADRAS, 8179.99f, 3523.72f, 628.1f, 5.95f, TEMPSUMMON_MANUAL_DESPAWN, 30000);
                    me->SummonCreature(NPC_MASUD, 8184.97f, 3491.2f, 625.33f, 0.6f, TEMPSUMMON_MANUAL_DESPAWN, 30000);
                    me->SummonCreature(NPC_RITH, 8213.5f, 3478.5f, 626.79f, 1.56f, TEMPSUMMON_MANUAL_DESPAWN, 30000);
                    me->SummonCreature(NPC_TALLA, 8238.30f, 3485.5f, 628.5f, 2.157f, TEMPSUMMON_MANUAL_DESPAWN, 30000);
                    break;
                case QUEST_BFV_DARK_MASTER:
                    me->SummonCreature(NPC_DARK_MASTER, 8184.97f, 3491.2f, 625.33f, 0.6f, TEMPSUMMON_MANUAL_DESPAWN, 30000);
                    break;
                case QUEST_BFV_SIGRID:
                    me->SummonCreature(NPC_SIGRID, 8238.30f, 3485.5f, 628.5f, 2.157f, TEMPSUMMON_MANUAL_DESPAWN, 30000);
                    break;
                case QUEST_BFV_CARNAGE:
                    me->SummonCreature(NPC_CARNAGE, 8179.99f, 3523.72f, 628.1f, 5.95f, TEMPSUMMON_MANUAL_DESPAWN, 30000);
                    break;
                case QUEST_BFV_THANE:
                    me->SummonCreature(NPC_THANE, 8217.45f, 3546.0f, 628.20f, 4.41f, TEMPSUMMON_MANUAL_DESPAWN, 30000);
                    break;
                case QUEST_BFV_FINAL:
                    me->SummonCreature(NPC_PRINCE, 8245.5f, 3522.7f, 627.67f, 3.11f, TEMPSUMMON_MANUAL_DESPAWN, 30000);
                    break;
            }
        }

        void StartBattle(ObjectGuid guid, uint32 questId)
        {
            events.ScheduleEvent(EVENT_VALHALAS_FIRST, 6s);
            events.ScheduleEvent(EVENT_VALHALAS_CHECK_PLAYER, 30s);
            me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
            currentQuest = questId;
            playerGUID = guid;
        }

        void EndBattle()
        {
            ResetData();
            me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
            me->GetMotionMaster()->MoveTargetedHome();
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);
            switch (events.ExecuteEvent())
            {
                case EVENT_VALHALAS_FIRST:
                    {
                        Player* player = ObjectAccessor::GetPlayer(*me, playerGUID);
                        switch (currentQuest)
                        {
                            case QUEST_BFV_FALLEN_HEROES:
                                events.ScheduleEvent(EVENT_VALHALAS_SECOND, 8s);
                                Talk(SAY_FALLEN_HEROES_CHALLENGERS, player);
                                break;
                            case QUEST_BFV_DARK_MASTER:
                                events.ScheduleEvent(EVENT_VALHALAS_SECOND, 8s);
                                Talk(SAY_DARK_MASTER_CHALLENGERS, player);
                                break;
                            case QUEST_BFV_SIGRID:
                                PrepareSummons();
                                Talk(EMOTE_SIGRID_ARRIVE);
                                break;
                            case QUEST_BFV_CARNAGE:
                                events.ScheduleEvent(EVENT_VALHALAS_SECOND, 8s);
                                Talk(SAY_CARNAGE_CHALLENGERS, player);
                                break;
                            case QUEST_BFV_THANE:
                                events.ScheduleEvent(EVENT_VALHALAS_SECOND, 8s);
                                Talk(SAY_THANE_CHALLENGERS, player);
                                break;
                            case QUEST_BFV_FINAL:
                                events.ScheduleEvent(EVENT_VALHALAS_SECOND, 8s);
                                Talk(SAY_FINAL_CHALLENGERS, player);
                                break;
                        }

                        me->GetMotionMaster()->MovePoint(0, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 20.0f);
                        me->SetPosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 20.0f, me->GetOrientation());
                        break;
                    }
                case EVENT_VALHALAS_SECOND:
                    {
                        switch (currentQuest)
                        {
                            case QUEST_BFV_FALLEN_HEROES:
                                Talk(SAY_FALLEN_HEROES_STAKES, ObjectAccessor::GetPlayer(*me, playerGUID));
                                Talk(EMOTE_FALLEN_HEROES_ARRIVE);
                                break;
                            case QUEST_BFV_DARK_MASTER:
                                Talk(EMOTE_DARK_MASTER_ARRIVE);
                                break;
                            case QUEST_BFV_CARNAGE:
                                Talk(EMOTE_CARNAGE_ARRIVE);
                                break;
                            case QUEST_BFV_THANE:
                                Talk(EMOTE_THANE_ARRIVE);
                                break;
                            case QUEST_BFV_FINAL:
                                Talk(SAY_FINAL_OPPONENT);
                                Talk(EMOTE_FINAL_ARRIVE);
                                break;
                        }

                        PrepareSummons();
                        break;
                    }
                case EVENT_VALHALAS_THIRD:
                    {
                        if (Player* player = ObjectAccessor::GetPlayer(*me, playerGUID))
                            Talk(SAY_FINAL_CHAMPION_1, player);
                        events.ScheduleEvent(EVENT_VALHALAS_THIRD_2, 7s);
                        break;
                    }
                case EVENT_VALHALAS_THIRD_2:
                    {
                        if (Player* player = ObjectAccessor::GetPlayer(*me, playerGUID))
                            Talk(SAY_FINAL_CHAMPION_2, player);
                        EndBattle();
                        break;
                    }
                case EVENT_VALHALAS_CHECK_PLAYER:
                    {
                        Player* player = ObjectAccessor::GetPlayer(*me, playerGUID);
                        if (!player || me->GetDistance(player) >= 100.0f)
                        {
                            EndBattle();
                            break;
                        }

                        if (summons.IsAnyCreatureAlive())
                        {
                            if (!player->HasQuest(currentQuest))
                                EndBattle();
                            else
                                events.Repeat(5s);
                        }
                        else
                        {
                            switch (currentQuest)
                            {
                                case QUEST_BFV_FALLEN_HEROES:
                                    Talk(SAY_FALLEN_HEROES_VICTORY, player);
                                    break;
                                case QUEST_BFV_DARK_MASTER:
                                    Talk(SAY_DARK_MASTER_VICTORY, player);
                                    break;
                                case QUEST_BFV_SIGRID:
                                    Talk(SAY_SIGRID_VICTORY, player);
                                    break;
                                case QUEST_BFV_CARNAGE:
                                    Talk(SAY_CARNAGE_VICTORY, player);
                                    break;
                                case QUEST_BFV_THANE:
                                    Talk(SAY_THANE_VICTORY, player);
                                    break;
                                case QUEST_BFV_FINAL:
                                    Talk(SAY_FINAL_VICTORY, player);
                                    break;
                            }

                            player->GroupEventHappens(currentQuest, player);

                            if (currentQuest == QUEST_BFV_FINAL)
                                events.ScheduleEvent(EVENT_VALHALAS_THIRD, 7s);
                            else
                                EndBattle();
                        }
                        break;
                    }
            }
        }
    };

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        npc_battle_at_valhalasAI* vAI = CAST_AI(npc_battle_at_valhalas::npc_battle_at_valhalasAI, creature->AI());
        vAI->ResetData();

        creature->RemoveNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        if (vAI)
            vAI->StartBattle(player->GetGUID(), quest->GetQuestId());

        switch (quest->GetQuestId())
        {
            case QUEST_BFV_FALLEN_HEROES:
                creature->AI()->Talk(SAY_FALLEN_HEROES_ACCEPT, player);
                break;
            case QUEST_BFV_DARK_MASTER:
                creature->AI()->Talk(SAY_DARK_MASTER_ACCEPT, player);
                break;
            case QUEST_BFV_SIGRID:
                creature->AI()->Talk(SAY_SIGRID_ACCEPT, player);
                break;
            case QUEST_BFV_CARNAGE:
                creature->AI()->Talk(SAY_CARNAGE_ACCEPT);
                break;
            case QUEST_BFV_THANE:
                creature->AI()->Talk(SAY_THANE_ACCEPT);
                break;
            case QUEST_BFV_FINAL:
                creature->AI()->Talk(SAY_FINAL_ACCEPT, player);
                break;
        }

        return true;
    }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_battle_at_valhalasAI(creature);
    }
};

class npc_llod_generic : public CreatureScript
{
public:
    npc_llod_generic() : CreatureScript("npc_llod_generic") { }

    struct npc_llod_genericAI : public CombatAI
    {
        npc_llod_genericAI(Creature* pCreature) : CombatAI(pCreature) { attackTimer = 0; summonTimer = 1; }

        uint32 attackTimer;
        uint32 summonTimer;

        void Reset() override
        {
            summonTimer = 1;
            CombatAI::Reset();
        }

        void UpdateAI(uint32 diff) override
        {
            attackTimer += diff;
            if (attackTimer >= 1500)
            {
                if (!me->IsInCombat())
                    if (Unit* target = me->SelectNearbyTarget(nullptr, 20.0f))
                        AttackStart(target);
                attackTimer = 0;
            }

            if (summonTimer)
            {
                summonTimer += diff;
                if (summonTimer >= 8000)
                {
                    for (uint8 i = 0; i < 3; ++i)
                        me->SummonCreature(30593, me->GetPositionX() + irand(-5, 5), me->GetPositionY() + irand(-5, 5), me->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 15000);
                    if (roll_chance_i(10))
                        me->SummonCreature(30575, me->GetPositionX() + irand(-5, 5), me->GetPositionY() + irand(-5, 5), me->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 15000);
                    summonTimer = 0;
                }
            }

            CombatAI::UpdateAI(diff);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_llod_genericAI(creature);
    }
};

enum eLordArete
{
    SPELL_SOUL_WRACK                = 27765,
    SPELL_SOUL_COAX                 = 22966,
    SPELL_SUMMON_LANDGREN_SOUL      = 12600,
    SPELL_TELEPORT_EFFECT           = 52096,

    NPC_LANDGREN                    = 29542,
    NPC_LANDGREN_SOUL               = 29572,

    EVENT_START                     = 1,
    EVENT_SOUL_COAX                 = 2,
    EVENT_SUMMON_SOUL               = 3,
    EVENT_SOUL_FLY                  = 4,
    EVENT_SCENE_1                   = 5,
    EVENT_SCENE_2                   = 6,
    EVENT_SCENE_3                   = 7,
    EVENT_SCENE_4                   = 8,
    EVENT_SCENE_5                   = 9,
    EVENT_SCENE_6                   = 10,
    EVENT_SCENE_7                   = 11,
    EVENT_SCENE_8                   = 12,
    EVENT_SCENE_9                   = 13,
    EVENT_SCENE_10                  = 14,

    SAY_ARETE_0                     = 0,
    SAY_ARETE_1                     = 1,
    SAY_ARETE_2                     = 2,
    SAY_ARETE_3                     = 3,
    SAY_ARETE_4                     = 4,
    SAY_ARETE_5                     = 5,
    SAY_ARETE_6                     = 6,

    SAY_SOUL_0                      = 0,
    SAY_SOUL_1                      = 1,
    SAY_SOUL_2                      = 2,
    SAY_SOUL_3                      = 3,
    SAY_SOUL_4                      = 4,
};

class npc_lord_arete : public CreatureScript
{
public:
    npc_lord_arete(): CreatureScript("npc_lord_arete") {}

    struct npc_lord_areteAI : ScriptedAI
    {
        npc_lord_areteAI(Creature* creature) : ScriptedAI(creature) {}

        EventMap events;
        ObjectGuid _landgrenGUID;
        ObjectGuid _landgrenSoulGUID;

        void InitializeAI() override
        {
            _landgrenGUID.Clear();
            _landgrenSoulGUID.Clear();

            events.Reset();
            events.RescheduleEvent(EVENT_START, 1s);
            me->ReplaceAllNpcFlags(UNIT_NPC_FLAG_NONE);
            me->SetWalk(true);
            me->SetImmuneToAll(true);
            me->setActive(true);
            me->SetReactState(REACT_PASSIVE);
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);
            switch (events.ExecuteEvent())
            {
                case EVENT_START:
                    Talk(SAY_ARETE_0);
                    me->CastSpell(me, SPELL_TELEPORT_EFFECT, true);
                    if (Creature* cr = me->FindNearestCreature(NPC_LANDGREN, 100.0f, false))
                    {
                        _landgrenGUID = cr->GetGUID();

                        float o = cr->GetAngle(me);
                        me->GetMotionMaster()->MovePoint(1, cr->GetPositionX() + cos(o) * 3, cr->GetPositionY() + std::sin(o) * 3, cr->GetPositionZ());
                        events.RescheduleEvent(EVENT_SOUL_COAX, 5s);
                    }
                    else
                        me->DespawnOrUnsummon(1ms);
                    break;
                case EVENT_SOUL_COAX:
                    Talk(SAY_ARETE_1);
                    me->CastSpell(me, SPELL_SOUL_COAX, false);
                    events.ScheduleEvent(EVENT_SUMMON_SOUL, 8s);
                    break;
                case EVENT_SUMMON_SOUL:
                    if (Creature* cr = ObjectAccessor::GetCreature(*me, _landgrenGUID))
                        cr->CastSpell(cr, SPELL_SUMMON_LANDGREN_SOUL, true);
                    if (Creature* soul = me->FindNearestCreature(NPC_LANDGREN_SOUL, 100.0f))
                    {
                        _landgrenSoulGUID = soul->GetGUID();
                        soul->SetVisible(false);
                    }
                    events.ScheduleEvent(EVENT_SOUL_FLY, 3s);
                    break;
                case EVENT_SOUL_FLY:
                    if (Creature* soul = ObjectAccessor::GetCreature(*me, _landgrenSoulGUID))
                    {
                        soul->SetCanFly(true);
                        soul->SetVisible(true);
                        soul->CastSpell(soul, 64462, true); // Drown
                        soul->GetMotionMaster()->MovePoint(0, soul->GetPositionX(), soul->GetPositionY(), soul->GetPositionZ() + 5.0f, FORCED_MOVEMENT_NONE, 1.f);
                    }
                    events.ScheduleEvent(EVENT_SCENE_1, 6s);
                    break;
                case EVENT_SCENE_1:
                    if (Creature* soul = ObjectAccessor::GetCreature(*me, _landgrenSoulGUID))
                    {
                        soul->SetPosition(soul->GetPositionX(), soul->GetPositionY(), soul->GetPositionZ() + 5.0f, soul->GetOrientation());
                        soul->CastSpell(soul, 64462, true); // Drown
                        soul->AI()->Talk(SAY_SOUL_0);
                    }
                    events.ScheduleEvent(EVENT_SCENE_2, 5s);
                    break;
                case EVENT_SCENE_2:
                    Talk(SAY_ARETE_2);
                    events.ScheduleEvent(EVENT_SCENE_3, 5s);
                    break;
                case EVENT_SCENE_3:
                    if (Creature* soul = ObjectAccessor::GetCreature(*me, _landgrenSoulGUID))
                        soul->AI()->Talk(SAY_SOUL_1);
                    events.ScheduleEvent(EVENT_SCENE_4, 3s);
                    break;
                case EVENT_SCENE_4:
                    if (Creature* soul = ObjectAccessor::GetCreature(*me, _landgrenSoulGUID))
                        me->CastSpell(soul, SPELL_SOUL_WRACK, false);
                    Talk(SAY_ARETE_3);
                    events.ScheduleEvent(EVENT_SCENE_5, 6s);
                    break;
                case EVENT_SCENE_5:
                    if (Creature* soul = ObjectAccessor::GetCreature(*me, _landgrenSoulGUID))
                        soul->AI()->Talk(SAY_SOUL_2);
                    me->InterruptNonMeleeSpells(false);
                    events.ScheduleEvent(EVENT_SCENE_6, 4s);
                    break;
                case EVENT_SCENE_6:
                    Talk(SAY_ARETE_4);
                    events.ScheduleEvent(EVENT_SCENE_7, 4s);
                    break;
                case EVENT_SCENE_7:
                    if (Creature* soul = ObjectAccessor::GetCreature(*me, _landgrenSoulGUID))
                        soul->AI()->Talk(SAY_SOUL_3);
                    events.ScheduleEvent(EVENT_SCENE_8, 8s);
                    break;
                case EVENT_SCENE_8:
                    if (Creature* soul = ObjectAccessor::GetCreature(*me, _landgrenSoulGUID))
                        me->CastSpell(soul, SPELL_SOUL_WRACK, false);
                    Talk(SAY_ARETE_5);
                    events.ScheduleEvent(EVENT_SCENE_9, 6s);
                    break;
                case EVENT_SCENE_9:
                    if (Creature* soul = ObjectAccessor::GetCreature(*me, _landgrenSoulGUID))
                    {
                        soul->AI()->Talk(SAY_SOUL_4);
                        soul->DespawnOrUnsummon(2s);
                    }
                    events.ScheduleEvent(EVENT_SCENE_10, 3s);
                    break;
                case EVENT_SCENE_10:
                    me->ReplaceAllNpcFlags(UNIT_NPC_FLAG_QUESTGIVER);
                    Talk(SAY_ARETE_6);
                    me->DespawnOrUnsummon(60s);
                    break;
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_lord_areteAI(creature);
    }
};

class npc_boneguard_footman : public CreatureScript
{
public:
    npc_boneguard_footman(): CreatureScript("npc_boneguard_footman") {}

    struct npc_boneguard_footmanAI : ScriptedAI
    {
        npc_boneguard_footmanAI(Creature* creature) : ScriptedAI(creature)
        {
            checkTimer = 0;
        }

        uint32 checkTimer;

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            checkTimer += diff;
            if (checkTimer >= 500)
            {
                checkTimer = 0;
                if (Unit* victim = me->GetVictim())
                {
                    if (victim->GetEntry() == 33531 /*NPC_CAMPAIGN_WARHORSE*/ && me->GetDistance2d(victim) < 3.0f && victim->isMoving())
                    {
                        me->LowerPlayerDamageReq(me->GetMaxHealth());
                        Unit::Kill(victim, me);
                        return;
                    }
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_boneguard_footmanAI(creature);
    }
};

enum tirionsGambit
{
    ACTION_START_EVENT          = 1,
    ACTION_SUMMON_MOVE_STRAIGHT = 2,
    ACTION_SUMMON_EMOTE         = 3,
    ACTION_SUMMON_DESPAWN       = 4,
    ACTION_SUMMON_ORIENTATION   = 5,
    ACTION_SUMMON_TALK          = 6,
    ACTION_SUMMON_STAND_STATE   = 7,

    EVENT_START_SCENE           = 1,
    EVENT_SCENE_0               = 2,

    NPC_DISGUISED_CRUSADER      = 32241,
    NPC_GAMBIT_TIRION_FORDRING  = 32239,
    NPC_INVOKER_BASALEPH        = 32272,
    NPC_CHOSEN_ZEALOT           = 32175,
    NPC_TIRION_LICH_KING        = 32184,
    NPC_TIRION_EBON_KNIGHT      = 32309,
    NPC_TIRION_THASSARIAN       = 32310,
    NPC_TIRION_KOLTIRA          = 32311,
    NPC_TIRION_MOGRAINE         = 32312,

    GO_FROZEN_HEART             = 193794,
    GO_ESCAPE_PORTAL            = 193941,

    SPELL_TIRION_SMASH_HEART    = 60456,
    SPELL_HEART_EXPLOSION       = 60484,
    SPELL_HEART_EXPLOSION_EFF   = 60532,
    SPELL_LICH_KINGS_FURY       = 60536,
    SPELL_TIRIONS_GAMBIT_CREDIT = 61487,
};

class npc_tirions_gambit_tirion : public CreatureScript
{
public:
    npc_tirions_gambit_tirion(): CreatureScript("npc_tirions_gambit_tirion") {}

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32  /*action*/) override
    {
        CloseGossipMenuFor(player);
        creature->AI()->DoAction(ACTION_START_EVENT);
        return true;
    }

    struct npc_tirions_gambit_tirionAI : npc_escortAI
    {
        npc_tirions_gambit_tirionAI(Creature* creature) : npc_escortAI(creature), summons(me), _eventOver(false)
        {
        }

        EventMap events;
        SummonList summons;
        bool _eventOver;

        void Reset() override
        {
            me->setActive(false);
            me->SetStandState(UNIT_STAND_STATE_STAND);
            _eventOver = false;
        }

        void SetData(uint32 type, uint32 data) override
        {
            if (type == 1 && data == 1 && !_eventOver)
            {
                events.ScheduleEvent(EVENT_SCENE_0 + 30, 10s);
                _eventOver = true;
            }
        }

        void DoAction(int32 param) override
        {
            if (param == ACTION_START_EVENT)
            {
                me->setActive(true);

                Talk(0);
                events.Reset();
                summons.DespawnAll();
                me->SetWalk(true);
                Start(false);

                int8 i = -1;
                std::list<Creature*> cList;
                GetCreatureListWithEntryInGrid(cList, me, NPC_DISGUISED_CRUSADER, 15.0f);
                for (std::list<Creature*>::const_iterator itr = cList.begin(); itr != cList.end(); ++itr, ++i)
                {
                    (*itr)->SetWalk(true);
                    (*itr)->GetMotionMaster()->MoveFollow(me, 1.0f, Position::NormalizeOrientation(M_PI * i / 2.0f));
                    summons.Summon(*itr);
                }
            }
        }

        void JustSummoned(Creature* summon) override
        {
            summons.Summon(summon);
            if (summon->GetEntry() == NPC_CHOSEN_ZEALOT || summon->GetEntry() == NPC_TIRION_LICH_KING)
                summon->SetWalk(true);
            else if (summon->GetEntry() != NPC_INVOKER_BASALEPH)
            {
                summon->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_READY2H);
                summon->SetImmuneToAll(true);
                summon->GetMotionMaster()->MovePoint(4, 6135.97f, 2753.84f, 573.92f);
            }
        }

        void SummonedCreatureDespawn(Creature* summon) override
        {
            summons.Despawn(summon);
        }

        using CreatureAI::WaypointReached;
        void WaypointReached(uint32 pointId) override
        {
            switch (pointId)
            {
                case 6:
                    me->SummonCreature(NPC_INVOKER_BASALEPH, 6130.26f, 2764.83f, 573.92f, 5.19f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60000);
                    Talk(1);
                    break;
                case 15:
                    {
                        uint8 i = 1;
                        for (SummonList::const_iterator itr = summons.begin(); itr != summons.end(); ++itr, ++i)
                            if (Creature* summon = ObjectAccessor::GetCreature(*me, *itr))
                                if (summon->GetEntry() == NPC_DISGUISED_CRUSADER)
                                {
                                    summon->GetMotionMaster()->Clear(false);
                                    summon->GetMotionMaster()->MovePoint(1, 6165.3f + 3 * i, 2759.85f + 1.5f * i, 573.914f);
                                }
                        break;
                    }
                case 17:
                    SetEscortPaused(true);
                    events.ScheduleEvent(EVENT_START_SCENE, 7s);
                    break;
                case 19:
                    SetEscortPaused(true);
                    events.ScheduleEvent(EVENT_SCENE_0 + 8, 5s);
                    break;
            }
        }

        void DoSummonAction(uint32 entry, uint8 id, int32 param = 0)
        {
            for (SummonList::const_iterator itr = summons.begin(); itr != summons.end(); ++itr)
                if (Creature* summon = ObjectAccessor::GetCreature(*me, *itr))
                    if (summon->GetEntry() == entry)
                    {
                        switch (id)
                        {
                            case ACTION_SUMMON_MOVE_STRAIGHT:
                                summon->GetMotionMaster()->MovePoint(1, summon->GetPositionX() - param, summon->GetPositionY() + param * 2 + 3, summon->GetPositionZ());
                                break;
                            case ACTION_SUMMON_EMOTE:
                                summon->SetUInt32Value(UNIT_NPC_EMOTESTATE, param);
                                break;
                            case ACTION_SUMMON_DESPAWN:
                                summon->DespawnOrUnsummon(Milliseconds(param));
                                break;
                            case ACTION_SUMMON_ORIENTATION:
                                summon->SetFacingTo(param / 100.0f);
                                break;
                            case ACTION_SUMMON_TALK:
                                summon->AI()->Talk(param);
                                break;
                            case ACTION_SUMMON_STAND_STATE:
                                summon->SetStandState(param);
                                break;
                        }
                    }
        }

        void UpdateEscortAI(uint32 diff) override
        {
            events.Update(diff);
            switch (events.ExecuteEvent())
            {
                case EVENT_START_SCENE:
                    Talk(2);
                    DoSummonAction(NPC_DISGUISED_CRUSADER, ACTION_SUMMON_ORIENTATION, 200);

                    me->SummonCreature(NPC_CHOSEN_ZEALOT, 6160.74f, 2695.90f, 573.92f, 2.04f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60000);
                    me->SummonCreature(NPC_CHOSEN_ZEALOT, 6164.98f, 2697.90f, 573.92f, 2.04f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60000);
                    me->SummonCreature(NPC_CHOSEN_ZEALOT, 6161.26f, 2700.05f, 573.92f, 2.04f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60000);

                    DoSummonAction(NPC_CHOSEN_ZEALOT, ACTION_SUMMON_MOVE_STRAIGHT, 27);
                    events.ScheduleEvent(EVENT_SCENE_0, 30s);
                    break;
                case EVENT_SCENE_0:
                    DoSummonAction(NPC_CHOSEN_ZEALOT, ACTION_SUMMON_STAND_STATE, UNIT_STAND_STATE_KNEEL);
                    me->SummonGameObject(GO_FROZEN_HEART, 6132.38f, 2760.76f, 574.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 180);
                    events.ScheduleEvent(EVENT_SCENE_0 + 1, 10s);
                    break;
                case EVENT_SCENE_0+1:
                    DoSummonAction(NPC_CHOSEN_ZEALOT, ACTION_SUMMON_STAND_STATE, UNIT_STAND_STATE_STAND);
                    events.ScheduleEvent(EVENT_SCENE_0 + 2, 2s);
                    break;
                case EVENT_SCENE_0+2:
                    DoSummonAction(NPC_CHOSEN_ZEALOT, ACTION_SUMMON_MOVE_STRAIGHT, -27);
                    DoSummonAction(NPC_CHOSEN_ZEALOT, ACTION_SUMMON_DESPAWN, 20000);
                    events.ScheduleEvent(EVENT_SCENE_0 + 3, 2s);
                    break;
                case EVENT_SCENE_0+3:
                    Talk(3);
                    if (Creature* cr = me->SummonCreature(NPC_TIRION_LICH_KING, 6161.26f, 2700.05f, 573.92f, 2.04f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60000))
                        cr->GetMotionMaster()->MovePoint(2, 6131.93f, 2756.84f, 573.92f);
                    events.ScheduleEvent(EVENT_SCENE_0 + 4, 4s);
                    break;
                case EVENT_SCENE_0+4:
                    Talk(4);
                    me->SetFacingTo(4.42f);
                    events.ScheduleEvent(EVENT_SCENE_0 + 5, 25s);
                    break;
                case EVENT_SCENE_0+5:
                    DoSummonAction(NPC_TIRION_LICH_KING, ACTION_SUMMON_ORIENTATION, 11);
                    events.ScheduleEvent(EVENT_SCENE_0 + 6, 4s);
                    break;
                case EVENT_SCENE_0+6:
                    DoSummonAction(NPC_TIRION_LICH_KING, ACTION_SUMMON_TALK, 0);
                    me->LoadEquipment(2, true);
                    SetEscortPaused(false);
                    events.ScheduleEvent(EVENT_SCENE_0 + 7, 6s);
                    break;
                case EVENT_SCENE_0+7:
                    DoSummonAction(NPC_TIRION_LICH_KING, ACTION_SUMMON_TALK, 1);
                    break;
                case EVENT_SCENE_0+8:
                    Talk(5);
                    events.ScheduleEvent(EVENT_SCENE_0 + 9, 5s);
                    break;
                case EVENT_SCENE_0+9:
                    DoSummonAction(NPC_TIRION_LICH_KING, ACTION_SUMMON_TALK, 2);
                    events.ScheduleEvent(EVENT_SCENE_0 + 10, 11s);
                    break;
                case EVENT_SCENE_0+10:
                    Talk(6);
                    events.ScheduleEvent(EVENT_SCENE_0 + 11, 6s);
                    break;
                case EVENT_SCENE_0+11:
                    DoSummonAction(NPC_TIRION_LICH_KING, ACTION_SUMMON_TALK, 3);
                    events.ScheduleEvent(EVENT_SCENE_0 + 12, 7s);
                    break;
                case EVENT_SCENE_0+12:
                    DoSummonAction(NPC_TIRION_LICH_KING, ACTION_SUMMON_TALK, 4);
                    events.ScheduleEvent(EVENT_SCENE_0 + 13, 5s);
                    break;
                case EVENT_SCENE_0+13:
                    Talk(7);
                    events.ScheduleEvent(EVENT_SCENE_0 + 14, 14s);
                    break;
                case EVENT_SCENE_0+14:
                    Talk(8);
                    events.ScheduleEvent(EVENT_SCENE_0 + 15, 3s);
                    break;
                case EVENT_SCENE_0+15:
                    {
                        me->CastSpell(me, SPELL_TIRION_SMASH_HEART, true);
                        events.ScheduleEvent(EVENT_SCENE_0 + 16, 1200ms);
                        uint8 i = 0;
                        for (SummonList::iterator itr = summons.begin(); itr != summons.end(); ++itr, ++i)
                            if (Creature* summon = ObjectAccessor::GetCreature(*me, *itr))
                                if (summon->GetEntry() == NPC_DISGUISED_CRUSADER)
                                {
                                    summon->SetWalk(false);
                                    summon->GetMotionMaster()->MovePoint(2, 6132.38f + 4 * cos(2 * M_PI * (i / 3.0)), 2760.76f + 4 * std::sin(2 * M_PI * (i / 3.0)), me->GetPositionZ());
                                }
                        break;
                    }
                case EVENT_SCENE_0+16:
                    me->CastSpell(me, SPELL_HEART_EXPLOSION, true);
                    me->CastSpell(me, SPELL_HEART_EXPLOSION_EFF, true);
                    me->SetStandState(UNIT_STAND_STATE_DEAD);
                    DoSummonAction(NPC_TIRION_LICH_KING, ACTION_SUMMON_TALK, 5);
                    if (GameObject* go = me->FindNearestGameObject(GO_FROZEN_HEART, 20.0f))
                        go->Delete();
                    events.ScheduleEvent(EVENT_SCENE_0 + 17, 2s);
                    break;
                case EVENT_SCENE_0+17:
                    DoSummonAction(NPC_TIRION_LICH_KING, ACTION_SUMMON_STAND_STATE, UNIT_STAND_STATE_KNEEL);
                    events.ScheduleEvent(EVENT_SCENE_0 + 170, 3s);
                    break;
                case EVENT_SCENE_0+170:
                    DoSummonAction(NPC_DISGUISED_CRUSADER, ACTION_SUMMON_ORIENTATION, 500);
                    DoSummonAction(NPC_DISGUISED_CRUSADER, ACTION_SUMMON_EMOTE, EMOTE_STATE_READY2H);
                    if (Creature* cr = me->FindNearestCreature(NPC_DISGUISED_CRUSADER, 10.0f))
                        cr->AI()->Talk(0);
                    events.ScheduleEvent(EVENT_SCENE_0 + 18, 1s);
                    break;
                case EVENT_SCENE_0+18:
                    {
                        DoSummonAction(NPC_TIRION_LICH_KING, ACTION_SUMMON_TALK, 6);

                        std::list<Creature*> zealotList;
                        Position pos1 = {6160.0f, 2765.0f, 573.92f, 0.0f};
                        Position pos2 = {6115.0f, 2742.0f, 573.92f, 0.0f};
                        me->GetCreaturesWithEntryInRange(zealotList, 100.0f, NPC_CHOSEN_ZEALOT);
                        for (std::list<Creature*>::const_iterator itr = zealotList.begin(); itr != zealotList.end(); ++itr)
                        {
                            (*itr)->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_READY_UNARMED);
                            if ((*itr)->GetPositionX() > 6150.0f)
                            {
                                Position tpos = pos1;
                                (*itr)->MovePosition(tpos, frand(1.0f, 14.0f), frand(3.14f, 4.14f));
                                (*itr)->GetMotionMaster()->MovePoint(3, tpos.GetPositionX(), tpos.GetPositionY(), tpos.GetPositionZ());
                            }
                            else
                            {
                                Position tpos = pos2;
                                (*itr)->MovePosition(tpos, frand(1.0f, 14.0f), frand(0.0f, 1.0f));
                                (*itr)->GetMotionMaster()->MovePoint(3, tpos.GetPositionX(), tpos.GetPositionY(), tpos.GetPositionZ());
                            }
                        }

                        events.ScheduleEvent(EVENT_SCENE_0 + 19, 3s);
                        break;
                    }
                case EVENT_SCENE_0+19:
                    me->SummonCreatureGroup(1);
                    events.ScheduleEvent(EVENT_SCENE_0 + 20, 3700ms);
                    break;
                case EVENT_SCENE_0+20:
                    {
                        for (SummonList::const_iterator itr = summons.begin(); itr != summons.end(); ++itr)
                            if (Creature* summon = ObjectAccessor::GetCreature(*me, *itr))
                            {
                                summon->SetImmuneToAll(false);
                                if (summon->GetEntry() >= NPC_TIRION_EBON_KNIGHT && summon->GetEntry() <= NPC_TIRION_MOGRAINE)
                                {
                                    if (summon->GetEntry() == NPC_TIRION_MOGRAINE)
                                        summon->SetHomePosition(6135.97f, 2753.84f, 573.92f, 3.70f);
                                    else
                                        summon->SetHomePosition(6138.36f + frand(-2.0f, 2.0f), 2749.25f + frand(-2.0f, 2.0f), 573.92f, 2.03f);
                                }
                            }
                        DoSummonAction(NPC_TIRION_THASSARIAN, ACTION_SUMMON_TALK, 0);
                        std::list<Creature*> zealotList;
                        me->GetCreaturesWithEntryInRange(zealotList, 100.0f, NPC_CHOSEN_ZEALOT);
                        Unit* target = me->FindNearestCreature(NPC_TIRION_MOGRAINE, 100.0f);
                        for (std::list<Creature*>::const_iterator itr = zealotList.begin(); itr != zealotList.end(); ++itr)
                        {
                            if (!target)
                                target = (*itr)->SelectNearestTarget(40.0f);
                            if (target)
                                (*itr)->AI()->AttackStart(target);
                        }
                        break;
                    }
                case EVENT_SCENE_0+30:
                    for (SummonList::const_iterator itr = summons.begin(); itr != summons.end(); ++itr)
                        if (Creature* summon = ObjectAccessor::GetCreature(*me, *itr))
                            if (summon->GetEntry() >= NPC_TIRION_EBON_KNIGHT && summon->GetEntry() <= NPC_TIRION_MOGRAINE)
                            {
                                if (summon->GetEntry() == NPC_TIRION_MOGRAINE)
                                    summon->GetMotionMaster()->MovePoint(6, 6135.97f, 2753.84f, 573.92f);
                                else
                                    summon->GetMotionMaster()->MovePoint(6, 6138.36f + frand(-2.0f, 2.0f), 2749.25f + frand(-2.0f, 2.0f), 573.92f);
                            }

                    events.ScheduleEvent(EVENT_SCENE_0 + 310, 4s);
                    break;
                case EVENT_SCENE_0+310:
                    DoSummonAction(NPC_TIRION_MOGRAINE, ACTION_SUMMON_TALK, 0);
                    DoSummonAction(NPC_TIRION_LICH_KING, ACTION_SUMMON_STAND_STATE, UNIT_STAND_STATE_STAND);
                    me->SummonGameObject(GO_ESCAPE_PORTAL, 6133.83f, 2757.24f, 573.914f, 1.97f, 0.0f, 0.0f, 0.0f, 0.0f, 60);
                    me->CastSpell(me, SPELL_TIRIONS_GAMBIT_CREDIT, true);
                    events.ScheduleEvent(EVENT_SCENE_0 + 31, 6s);
                    DoSummonAction(NPC_DISGUISED_CRUSADER, ACTION_SUMMON_EMOTE, EMOTE_ONESHOT_NONE);
                    break;
                case EVENT_SCENE_0+31:
                    DoSummonAction(NPC_TIRION_THASSARIAN, ACTION_SUMMON_TALK, 1);
                    events.ScheduleEvent(EVENT_SCENE_0 + 32, 7s);
                    break;
                case EVENT_SCENE_0+32:
                    DoSummonAction(NPC_TIRION_MOGRAINE, ACTION_SUMMON_TALK, 1);
                    events.ScheduleEvent(EVENT_SCENE_0 + 33, 7s);
                    break;
                case EVENT_SCENE_0+33:
                    for (SummonList::const_iterator itr = summons.begin(); itr != summons.end(); ++itr)
                        if (Creature* summon = ObjectAccessor::GetCreature(*me, *itr))
                        {
                            if (summon->GetEntry() == NPC_TIRION_LICH_KING)
                                summon->CastSpell(summon, SPELL_LICH_KINGS_FURY, false);
                            summon->DespawnOrUnsummon(summon->GetEntry() == NPC_TIRION_LICH_KING ? 10s : 4s);
                        }
                    me->DespawnOrUnsummon(10s);
                    break;
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_tirions_gambit_tirionAI(creature);
    }
};

enum infraGreenBomberQuests
{
    SPELL_ENGINEERING           = 59193,
    SPELL_BOMBER_BAY            = 59194,
    SPELL_ANTI_AIR_TURRET       = 59196,

    SPELL_CHARGE_SHIELD         = 59061,
    SPELL_INFRA_GREEN_SHIELD    = 59288,

    SPELL_BURNING               = 61171,
    SPELL_COSMETIC_FIRE         = 51195,
    SPELL_EXTINGUISH_FIRE       = 61172,

    SPELL_WAITING_FOR_A_BOMBER  = 59563,
    SPELL_FLIGHT_ORDERS         = 61281,

    EVENT_TAKE_PASSENGER        = 1,
    EVENT_START_FLIGHT          = 2,
    EVENT_CHECK_PATH_REGEN_HEALTH_BURN_DAMAGE           = 3,
    EVENT_SYNCHRONIZE_SHIELDS   = 4,
    EVENT_SPREAD_FIRE           = 5,

    SEAT_BOMBER                 = 0,
    SEAT_TURRET                 = 1,
    SEAT_ENGINEERING            = 2
};

class spell_switch_infragreen_bomber_station : public SpellScript
{
    PrepareSpellScript(spell_switch_infragreen_bomber_station);

    uint8 GetSeatNumber(uint32 spellId)
    {
        if (spellId == SPELL_ENGINEERING)
            return 2;
        else if (spellId == SPELL_ANTI_AIR_TURRET)
            return 1;
        else
            return 0;
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        Vehicle* kit = GetCaster()->GetVehicle();
        Unit* charmer = GetCaster()->GetCharmer(); // Player controlling station
        if (!kit || !charmer)
            return;

        uint8 seatNumber = GetSeatNumber(GetSpellInfo()->Id);
        SeatMap::iterator itr = kit->GetSeatIteratorForPassenger(GetCaster());
        if (itr == kit->Seats.end())
            return;

        // Xinef: Same seat, no change required
        if (seatNumber == itr->first)
            return;

        if (Unit* station = kit->GetPassenger(seatNumber))
            station->HandleSpellClick(charmer, 0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_switch_infragreen_bomber_station::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_charge_shield_bomber : public SpellScript
{
    PrepareSpellScript(spell_charge_shield_bomber);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_INFRA_GREEN_SHIELD });
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        Unit* ship = GetCaster()->GetVehicleBase();
        if (!ship)
            return;

        ship->CastSpell(ship, SPELL_INFRA_GREEN_SHIELD, true);
        Aura* aura = ship->GetAura(SPELL_INFRA_GREEN_SHIELD);
        if (!aura)
            return;

        aura->ModStackAmount(GetEffectValue() - 1);
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_CHARGE_SHIELD)
        OnEffectHitTarget += SpellEffectFn(spell_charge_shield_bomber::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_charge_shield_bomber_aura : public AuraScript
{
    PrepareAuraScript(spell_charge_shield_bomber_aura);

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        // Set absorbtion amount to unlimited
        amount = -1;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        uint32 absorbPct = GetStackAmount() / 2;
        absorbAmount = CalculatePct(dmgInfo.GetDamage(), absorbPct);
        ModStackAmount(-1);
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_INFRA_GREEN_SHIELD)
        {
            DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_charge_shield_bomber_aura::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
            OnEffectAbsorb += AuraEffectAbsorbFn(spell_charge_shield_bomber_aura::Absorb, EFFECT_0);
        }
    }
};

class spell_fight_fire_bomber : public SpellScript
{
    PrepareSpellScript(spell_fight_fire_bomber);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_COSMETIC_FIRE, SPELL_EXTINGUISH_FIRE, SPELL_BURNING });
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        Vehicle* kit = GetCaster()->GetVehicle();
        if (!kit)
            return;

        bool extinguished = false;
        uint8 fireCount = 0;
        for (uint8 seat = 3; seat <= 5; ++seat)
            if (Unit* banner = kit->GetPassenger(seat))
                if (banner->HasAura(SPELL_COSMETIC_FIRE))
                {
                    if (!extinguished)
                    {
                        GetCaster()->CastSpell(banner, SPELL_EXTINGUISH_FIRE, true);
                        extinguished = true;
                        if (urand(0, 2))
                        {
                            banner->RemoveAurasDueToSpell(SPELL_COSMETIC_FIRE);
                            continue;
                        }
                    }
                    fireCount++;
                }

        if (fireCount == 0)
            GetCaster()->RemoveAurasDueToSpell(SPELL_BURNING);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_fight_fire_bomber::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_anti_air_rocket_bomber : public SpellScript
{
    PrepareSpellScript(spell_anti_air_rocket_bomber);

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        WorldLocation const* loc = GetExplTargetDest();
        GetCaster()->CastSpell(loc->GetPositionX(), loc->GetPositionY(), loc->GetPositionZ(), GetSpellInfo()->Effects[effIndex].CalcValue(), true);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_anti_air_rocket_bomber::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class npc_infra_green_bomber_generic : public CreatureScript
{
public:
    npc_infra_green_bomber_generic(): CreatureScript("npc_infra_green_bomber_generic") {}

    struct npc_infra_green_bomber_genericAI : NullCreatureAI
    {
        npc_infra_green_bomber_genericAI(Creature* creature) : NullCreatureAI(creature)
        {
            events.Reset();
        }

        Unit* GetSummoner()
        {
            if (TempSummon* tempSummon = me->ToTempSummon())
                return tempSummon->GetSummonerUnit();
            return nullptr;
        }

        void IsSummonedBy(WorldObject* summoner) override
        {
            if (!summoner)
                return;

            if (!summoner->IsPlayer())
                return;

            Player* player = summoner->ToPlayer();
            if (!player)
                return;

            player->CastSpell(player, SPELL_WAITING_FOR_A_BOMBER, true);
            player->CastSpell(player, SPELL_FLIGHT_ORDERS, true);
            events.ScheduleEvent(EVENT_START_FLIGHT, 0ms);
            events.ScheduleEvent(EVENT_TAKE_PASSENGER, 3s);
            me->SetCanFly(true);
            me->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
            me->SetSpeed(MOVE_FLIGHT, 0.1f);
            me->SetFaction(player->GetFaction());
        }

        void DamageTaken(Unit* who, uint32&, DamageEffectType, SpellSchoolMask) override
        {
            if (who != me)
                if (me->HealthBelowPct(80) && urand(0, 1))
                    SpreadFire(true);
        }

        void SpreadFire(bool init)
        {
            Vehicle* kit = me->GetVehicleKit();
            if (!kit)
                return;

            if (Unit* passenger = kit->GetPassenger(SEAT_ENGINEERING))
                if (init && !passenger->HasAura(SPELL_BURNING))
                {
                    me->TextEmote("Your Vehicle is burning!", GetSummoner(), true);
                    passenger->AddAura(SPELL_BURNING, passenger);
                }

            for (uint8 seat = 3; seat <= 5; ++seat)
                if (Unit* banner = kit->GetPassenger(seat))
                    if (!banner->HasAura(SPELL_COSMETIC_FIRE))
                    {
                        banner->AddAura(SPELL_COSMETIC_FIRE, banner);
                        break;
                    }
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);
            uint32 eventId = events.ExecuteEvent();
            switch (eventId)
            {
                case EVENT_TAKE_PASSENGER:
                    if (Unit* owner = GetSummoner())
                        if (Vehicle* kit = me->GetVehicleKit())
                            if (Unit* turret = kit->GetPassenger(SEAT_TURRET))
                            {
                                me->SetSpeed(MOVE_FLIGHT, 1.2f);
                                owner->RemoveAurasDueToSpell(SPELL_WAITING_FOR_A_BOMBER);
                                turret->HandleSpellClick(owner, 0);
                                return;
                            }
                    me->DespawnOrUnsummon(1ms);
                    break;
                case EVENT_START_FLIGHT:
                    {
                        me->GetMotionMaster()->MovePath(me->GetEntry(), FORCED_MOVEMENT_NONE, PathSource::SMART_WAYPOINT_MGR);
                        events.ScheduleEvent(EVENT_CHECK_PATH_REGEN_HEALTH_BURN_DAMAGE, 1min);
                        events.ScheduleEvent(EVENT_SYNCHRONIZE_SHIELDS, 5s);
                        break;
                    }
                case EVENT_CHECK_PATH_REGEN_HEALTH_BURN_DAMAGE:
                    {
                        // Check if path is finished
                        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != ESCORT_MOTION_TYPE)
                        {
                            me->DespawnOrUnsummon(1ms);
                            return;
                        }

                        // Check fire count
                        uint8 fireCount = 0;
                        if (Vehicle* kit = me->GetVehicleKit())
                            for (uint8 seat = 3; seat <= 5; ++seat)
                                if (Unit* banner = kit->GetPassenger(seat))
                                    if (banner->HasAura(SPELL_COSMETIC_FIRE))
                                        fireCount++;

                        if (fireCount)
                            Unit::DealDamage(me, me, 3000 * fireCount, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE);
                        else // Heal
                            me->ModifyHealth(2000);

                        events.ScheduleEvent(EVENT_CHECK_PATH_REGEN_HEALTH_BURN_DAMAGE, 4s);
                        break;
                    }
                case EVENT_SYNCHRONIZE_SHIELDS:
                    if (Vehicle* kit = me->GetVehicleKit())
                    {
                        // Xinef: check if we have player on any of the stations
                        bool playerPresent = false;
                        uint32 stackAmount = me->GetAuraCount(SPELL_INFRA_GREEN_SHIELD);
                        for (uint8 i = SEAT_BOMBER; i <= SEAT_ENGINEERING; ++i)
                            if (Unit* station = kit->GetPassenger(i))
                            {
                                if (Vehicle* stationKit = station->GetVehicleKit())
                                    if (stationKit->GetPassenger(0))
                                        playerPresent = true;

                                if (stackAmount)
                                    station->SetAuraStack(SPELL_INFRA_GREEN_SHIELD, station, stackAmount);
                                else
                                    station->RemoveAurasDueToSpell(SPELL_INFRA_GREEN_SHIELD);
                            }
                        if (!playerPresent)
                            me->DespawnOrUnsummon(1ms);
                    }
                    events.ScheduleEvent(EVENT_SYNCHRONIZE_SHIELDS, 1s);
                    break;
                case EVENT_SPREAD_FIRE:
                    break;
            }
        }

    private:
        EventMap events;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_infra_green_bomber_genericAI(creature);
    }
};

class spell_onslaught_or_call_bone_gryphon : public SpellScript
{
    PrepareSpellScript(spell_onslaught_or_call_bone_gryphon);

    void ChangeSummonPos(SpellEffIndex /*effIndex*/)
    {
        WorldLocation summonPos = *GetExplTargetDest();
        Position offset = { 0.0f, 0.0f, 3.0f, 0.0f };
        summonPos.RelocateOffset(offset);
        SetExplTargetDest(summonPos);
        GetHitDest()->RelocateOffset(offset);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_onslaught_or_call_bone_gryphon::ChangeSummonPos, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

enum OnslaughtGryphon
{
    SPELL_DELIVER_GRYPHON            = 54420,
    SPELL_ONSLAUGHT_GRYPHON          = 49641,

    NPC_CAPTURED_ONSLAUGHT_GRYPHON   = 29415,

    SEAT_PLAYER                      = 0
};

class spell_deliver_gryphon : public SpellScript
{
    PrepareSpellScript(spell_deliver_gryphon);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DELIVER_GRYPHON, SPELL_ONSLAUGHT_GRYPHON });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
        {
            if (Vehicle* gryphon = caster->GetVehicleKit())
            {
                if (Unit* player = gryphon->GetPassenger(SEAT_PLAYER))
                {
                    player->ExitVehicle();
                    player->RemoveAurasDueToSpell(VEHICLE_SPELL_PARACHUTE);
                    player->RemoveAurasDueToSpell(SPELL_ONSLAUGHT_GRYPHON);
                    player->SummonCreature(NPC_CAPTURED_ONSLAUGHT_GRYPHON, 7434.7f, 4213.3f, 316.52f, 3.88f, TEMPSUMMON_TIMED_DESPAWN, 1 * MINUTE * IN_MILLISECONDS);
                }
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_deliver_gryphon::HandleScriptEffect, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

/*######
## npc_guardian_pavilion
######*/

enum GuardianPavilion
{
    SPELL_TRESPASSER_H                            = 63987,
    SPELL_TRESPASSER_A                            = 63986,
};

class npc_guardian_pavilion : public CreatureScript
{
public:
    npc_guardian_pavilion() : CreatureScript("npc_guardian_pavilion") { }

    struct npc_guardian_pavilionAI : public ScriptedAI
    {
        npc_guardian_pavilionAI(Creature* creature) : ScriptedAI(creature)
        {
            me->SetCombatMovement(false);
        }

        void MoveInLineOfSight(Unit* who) override

        {
            if (me->GetAreaId() != AREA_SUNREAVER_PAVILION && me->GetAreaId() != AREA_SILVER_COVENANT_PAVILION)
                return;

            if (!who || !who->IsPlayer() || !me->IsHostileTo(who) || !me->isInBackInMap(who, 5.0f))
                return;

            if (who->HasAnyAuras(SPELL_TRESPASSER_H, SPELL_TRESPASSER_A))
                return;

            if (who->ToPlayer()->GetTeamId() == TEAM_ALLIANCE)
                who->CastSpell(who, SPELL_TRESPASSER_H, true);
            else
                who->CastSpell(who, SPELL_TRESPASSER_A, true);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_guardian_pavilionAI(creature);
    }
};

/*######
* npc_tournament_training_dummy
######*/
enum TournamentDummy
{
    NPC_CHARGE_TARGET         = 33272,
    NPC_MELEE_TARGET          = 33229,
    NPC_RANGED_TARGET         = 33243,

    SPELL_CHARGE_CREDIT       = 62658,
    SPELL_MELEE_CREDIT        = 62672,
    SPELL_RANGED_CREDIT       = 62673,

    SPELL_PLAYER_THRUST       = 62544,
    SPELL_PLAYER_BREAK_SHIELD = 62626,
    SPELL_PLAYER_CHARGE       = 62874,

    SPELL_RANGED_DEFEND       = 62719,
    SPELL_CHARGE_DEFEND       = 64100,
    SPELL_VULNERABLE          = 62665,

    SPELL_COUNTERATTACK       = 62709,

    EVENT_DUMMY_RECAST_DEFEND = 1,
    EVENT_DUMMY_RESET         = 2,
};

class npc_tournament_training_dummy : public CreatureScript
{
public:
    npc_tournament_training_dummy(): CreatureScript("npc_tournament_training_dummy") { }

    struct npc_tournament_training_dummyAI : ScriptedAI
    {
        npc_tournament_training_dummyAI(Creature* creature) : ScriptedAI(creature)
        {
            me->SetCombatMovement(false);
            me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        }

        EventMap events;
        bool isVulnerable;

        void Reset() override
        {
            // EnterEvadeMode override leaves UNIT_STATE_EVADE set; clear it so the dummy stays attackable
            me->ClearUnitState(UNIT_STATE_EVADE);
            me->SetControlled(true, UNIT_STATE_STUNNED);
            isVulnerable = false;

            // Cast Defend spells to max stack size
            switch (me->GetEntry())
            {
                case NPC_CHARGE_TARGET:
                    DoCast(SPELL_CHARGE_DEFEND);
                    break;
                case NPC_RANGED_TARGET:
                    me->CastCustomSpell(SPELL_RANGED_DEFEND, SPELLVALUE_AURA_STACK, 3, me);
                    break;
            }

            events.Reset();
            events.ScheduleEvent(EVENT_DUMMY_RECAST_DEFEND, 5s);
        }

        void EnterEvadeMode(EvadeReason why) override
        {
            if (!_EnterEvadeMode(why))
                return;

            Reset();
        }

        void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override
        {
            damage = 0;
            events.RescheduleEvent(EVENT_DUMMY_RESET, 10s);
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            switch (me->GetEntry())
            {
                case NPC_CHARGE_TARGET:
                    if (spell->Id == SPELL_PLAYER_CHARGE)
                        if (isVulnerable)
                            DoCast(caster, SPELL_CHARGE_CREDIT, true);
                    break;
                case NPC_MELEE_TARGET:
                    if (spell->Id == SPELL_PLAYER_THRUST)
                    {
                        DoCast(caster, SPELL_MELEE_CREDIT, true);

                        if (Unit* target = caster->GetVehicleBase())
                            DoCast(target, SPELL_COUNTERATTACK, true);
                    }
                    break;
                case NPC_RANGED_TARGET:
                    if (spell->Id == SPELL_PLAYER_BREAK_SHIELD)
                        if (isVulnerable)
                            DoCast(caster, SPELL_RANGED_CREDIT, true);
                    break;
            }

            if (spell->Id == SPELL_PLAYER_BREAK_SHIELD)
                if (!me->HasAura(SPELL_CHARGE_DEFEND) && !me->HasAura(SPELL_RANGED_DEFEND))
                    isVulnerable = true;
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);

            switch (events.ExecuteEvent())
            {
                case EVENT_DUMMY_RECAST_DEFEND:
                    switch (me->GetEntry())
                    {
                        case NPC_CHARGE_TARGET:
                            {
                                if (!me->HasAura(SPELL_CHARGE_DEFEND))
                                    DoCast(SPELL_CHARGE_DEFEND);
                                break;
                            }
                        case NPC_RANGED_TARGET:
                            {
                                Aura* defend = me->GetAura(SPELL_RANGED_DEFEND);
                                if (!defend || defend->GetStackAmount() < 3 || defend->GetDuration() <= 8000)
                                    DoCast(SPELL_RANGED_DEFEND);
                                break;
                            }
                    }
                    isVulnerable = false;
                    events.ScheduleEvent(EVENT_DUMMY_RECAST_DEFEND, 5s);
                    break;
                case EVENT_DUMMY_RESET:
                    if (UpdateVictim())
                    {
                        EnterEvadeMode(EVADE_REASON_OTHER);
                        events.ScheduleEvent(EVENT_DUMMY_RESET, 10s);
                    }
                    break;
            }

            if (!UpdateVictim())
                return;

            if (!me->HasUnitState(UNIT_STATE_STUNNED))
                me->SetControlled(true, UNIT_STATE_STUNNED);
        }

        void MoveInLineOfSight(Unit* /*who*/) override { }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_tournament_training_dummyAI(creature);
    }
};

// Battle for Crusaders' Pinnacle
enum BlessedBanner
{
    SPELL_BLESSING_OF_THE_CRUSADE       = 58026,
    SPELL_THREAT_PULSE                  = 58113,
    SPELL_CRUSADERS_SPIRE_VICTORY       = 58084,
    SPELL_TORCH                         = 58121,

    NPC_BLESSED_BANNER                  = 30891,
    NPC_CRUSADER_LORD_DALFORS           = 31003,
    NPC_ARGENT_BATTLE_PRIEST            = 30919,
    NPC_ARGENT_MASON                    = 30900,
    NPC_REANIMATED_CAPTAIN              = 30986,
    NPC_SCOURGE_DRUDGE                  = 30984,
    NPC_HIDEOUS_PLAGUEBRINGER           = 30987,
    NPC_HALOF_THE_DEATHBRINGER          = 30989,
    NPC_LK                              = 31013,

    BANNER_SAY                          = 0, // "The Blessed Banner of the Crusade has been planted.\n Defend the banner from all attackers!"
    DALFORS_SAY_PRE_1                   = 0, // "BY THE LIGHT! Those damned monsters! Look at what they've done to our people!"
    DALFORS_SAY_PRE_2                   = 1, // "Burn it down, boys. Burn it all down."
    DALFORS_SAY_START                   = 2, // "Let 'em come. They'll pay for what they've done!"
    DALFORS_YELL_FINISHED               = 3, // "We've done it, lads! We've taken the pinnacle from the Scourge! Report to Father Gustav at once and tell him the good news! We're gonna get to buildin' and settin' up! Go!"
    LK_TALK_1                           = 0, // "Leave no survivors!"
    LK_TALK_2                           = 1, // "Cower before my terrible creations!"
    LK_TALK_3                           = 2, // "Feast my children! Feast upon the flesh of the living!"
    LK_TALK_4                           = 3, // "Lay down your arms and surrender your souls!"

    EVENT_SPAWN                         = 1,
    EVENT_INTRO_1                       = 2,
    EVENT_INTRO_2                       = 3,
    EVENT_INTRO_3                       = 4,
    EVENT_MASON_ACTION                  = 5,
    EVENT_START_FIGHT                   = 6,
    EVENT_WAVE_SPAWN                    = 7,
    EVENT_HALOF                         = 8,
    EVENT_ENDED                         = 9,

    GROUP_WAVE_PLAGUEBRINGERS           = 0,
    GROUP_WAVE_CAPTAINS                 = 1,
    GROUP_WAVE_HALOF                    = 2,
};

Position const DalforsPos[3] =
{
    {6458.703f, 403.858f, 490.498f, 3.1205f}, // Dalfors spawn point
    {6422.950f, 423.335f, 510.451f, 0.0f}, // Dalfors intro pos
    {6426.343f, 420.515f, 508.650f, 0.0f}, // Dalfors fight pos
};

Position const Priest1Pos[2] =
{
    {6462.025f, 403.681f, 489.721f, 3.1007f}, // priest1 spawn point
    {6421.480f, 423.576f, 510.781f, 5.7421f}, // priest1 intro pos
};

Position const Priest2Pos[2] =
{
    {6463.969f, 407.198f, 489.240f, 2.2689f}, // priest2 spawn point
    {6419.778f, 421.404f, 510.972f, 5.7421f}, // priest2 intro pos
};

Position const Priest3Pos[2] =
{
    {6464.371f, 400.944f, 489.186f, 6.1610f}, // priest3 spawn point
    {6423.516f, 425.782f, 510.774f, 5.7421f}, // priest3 intro pos
};

Position const Mason1Pos[3] =
{
    {6462.929f, 409.826f, 489.392f, 3.0968f}, // mason1 spawn point
    {6428.163f, 421.960f, 508.297f, 0.0f}, // mason1 intro pos
    {6414.335f, 454.904f, 511.395f, 2.8972f}, // mason1 action pos
};

Position const Mason2Pos[3] =
{
    {6462.650f, 405.670f, 489.576f, 2.9414f}, // mason2 spawn point
    {6426.250f, 419.194f, 508.219f, 0.0f}, // mason2 intro pos
    {6415.014f, 446.849f, 511.395f, 3.1241f}, // mason2 action pos
};

Position const Mason3Pos[3] =
{
    {6462.646f, 401.218f, 489.601f, 2.7864f}, // mason3 spawn point
    {6423.855f, 416.598f, 508.305f, 0.0f}, // mason3 intro pos
    {6417.070f, 438.824f, 511.395f, 3.6651f}, // mason3 action pos
};

class npc_blessed_banner : public CreatureScript
{
public:
    npc_blessed_banner() : CreatureScript("npc_blessed_banner") { }

    struct npc_blessed_bannerAI : public ScriptedAI
    {
        npc_blessed_bannerAI(Creature* creature) : ScriptedAI(creature), Summons(me)
        {
            PhaseCount = 0;
            Summons.DespawnAll();

            me->SetCombatMovement(false);
        }

        EventMap events;

        uint32 PhaseCount;

        SummonList Summons;

        ObjectGuid guidDalfors;
        ObjectGuid guidPriest[3];
        ObjectGuid guidMason[3];
        ObjectGuid guidHalof;

        void Reset() override
        {
            me->SetRegeneratingHealth(false);
            DoCast(SPELL_THREAT_PULSE);
            Talk(BANNER_SAY);
            events.ScheduleEvent(EVENT_SPAWN, 3s);
        }

        void JustEngagedWith(Unit* /*who*/) override { }

        void MoveInLineOfSight(Unit* /*who*/) override { }

        void JustSummoned(Creature* summon) override
        {
            Summons.Summon(summon);
            if (summon->GetEntry() == NPC_HALOF_THE_DEATHBRINGER)
                guidHalof = summon->GetGUID();
        }

        void JustDied(Unit* /*killer*/) override
        {
            Summons.DespawnAll();
            me->DespawnOrUnsummon();
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);

            switch (events.ExecuteEvent())
            {
                case EVENT_SPAWN:
                    {
                        if (Creature* Dalfors = DoSummon(NPC_CRUSADER_LORD_DALFORS, DalforsPos[0]))
                        {
                            guidDalfors = Dalfors->GetGUID();
                            Dalfors->GetMotionMaster()->MovePoint(0, DalforsPos[1]);
                        }
                        if (Creature* Priest1 = DoSummon(NPC_ARGENT_BATTLE_PRIEST, Priest1Pos[0]))
                        {
                            guidPriest[0] = Priest1->GetGUID();
                            Priest1->GetMotionMaster()->MovePoint(0, Priest1Pos[1]);
                        }
                        if (Creature* Priest2 = DoSummon(NPC_ARGENT_BATTLE_PRIEST, Priest2Pos[0]))
                        {
                            guidPriest[1] = Priest2->GetGUID();
                            Priest2->GetMotionMaster()->MovePoint(0, Priest2Pos[1]);
                        }
                        if (Creature* Priest3 = DoSummon(NPC_ARGENT_BATTLE_PRIEST, Priest3Pos[0]))
                        {
                            guidPriest[2] = Priest3->GetGUID();
                            Priest3->GetMotionMaster()->MovePoint(0, Priest3Pos[1]);
                        }
                        if (Creature* Mason1 = DoSummon(NPC_ARGENT_MASON, Mason1Pos[0]))
                        {
                            guidMason[0] = Mason1->GetGUID();
                            Mason1->GetMotionMaster()->MovePoint(0, Mason1Pos[1]);
                        }
                        if (Creature* Mason2 = DoSummon(NPC_ARGENT_MASON, Mason2Pos[0]))
                        {
                            guidMason[1] = Mason2->GetGUID();
                            Mason2->GetMotionMaster()->MovePoint(0, Mason2Pos[1]);
                        }
                        if (Creature* Mason3 = DoSummon(NPC_ARGENT_MASON, Mason3Pos[0]))
                        {
                            guidMason[2] = Mason3->GetGUID();
                            Mason3->GetMotionMaster()->MovePoint(0, Mason3Pos[1]);
                        }
                        events.ScheduleEvent(EVENT_INTRO_1, 15s);
                    }
                    break;
                case EVENT_INTRO_1:
                    {
                        if (Creature* Dalfors = ObjectAccessor::GetCreature(*me, guidDalfors))
                            Dalfors->AI()->Talk(DALFORS_SAY_PRE_1);
                        events.ScheduleEvent(EVENT_INTRO_2, 5s);
                    }
                    break;
                case EVENT_INTRO_2:
                    {
                        if (Creature* Dalfors = ObjectAccessor::GetCreature(*me, guidDalfors))
                        {
                            Dalfors->SetFacingTo(6.215f);
                            Dalfors->AI()->Talk(DALFORS_SAY_PRE_2);
                        }
                        events.ScheduleEvent(EVENT_INTRO_3, 5s);
                    }
                    break;
                case EVENT_INTRO_3:
                    {
                        if (Creature* Dalfors = ObjectAccessor::GetCreature(*me, guidDalfors))
                        {
                            Dalfors->GetMotionMaster()->MovePoint(0, DalforsPos[2]);
                            Dalfors->SetHomePosition(DalforsPos[2]);
                        }
                        if (Creature* Priest1 = ObjectAccessor::GetCreature(*me, guidPriest[0]))
                        {
                            Priest1->SetFacingTo(5.7421f);
                            Priest1->SetHomePosition(Priest1Pos[1]);
                        }
                        if (Creature* Priest2 = ObjectAccessor::GetCreature(*me, guidPriest[1]))
                        {
                            Priest2->SetFacingTo(5.7421f);
                            Priest2->SetHomePosition(Priest2Pos[1]);
                        }
                        if (Creature* Priest3 = ObjectAccessor::GetCreature(*me, guidPriest[2]))
                        {
                            Priest3->SetFacingTo(5.7421f);
                            Priest3->SetHomePosition(Priest3Pos[1]);
                        }
                        if (Creature* Mason1 = ObjectAccessor::GetCreature(*me, guidMason[0]))
                        {
                            Mason1->GetMotionMaster()->MovePoint(0, Mason1Pos[2]);
                            Mason1->SetHomePosition(Mason1Pos[2]);
                        }
                        if (Creature* Mason2 = ObjectAccessor::GetCreature(*me, guidMason[1]))
                        {
                            Mason2->GetMotionMaster()->MovePoint(0, Mason2Pos[2]);
                            Mason2->SetHomePosition(Mason2Pos[2]);
                        }
                        if (Creature* Mason3 = ObjectAccessor::GetCreature(*me, guidMason[2]))
                        {
                            Mason3->GetMotionMaster()->MovePoint(0, Mason3Pos[2]);
                            Mason3->SetHomePosition(Mason3Pos[2]);
                        }
                        events.ScheduleEvent(EVENT_START_FIGHT, 5s);
                        events.ScheduleEvent(EVENT_MASON_ACTION, 15s);
                    }
                    break;
                case EVENT_MASON_ACTION:
                    {
                        if (Creature* Mason1 = ObjectAccessor::GetCreature(*me, guidMason[0]))
                        {
                            Mason1->SetFacingTo(2.8972f);
                            Mason1->AI()->SetData(1, 1); // triggers SAI actions on npc
                        }
                        if (Creature* Mason2 = ObjectAccessor::GetCreature(*me, guidMason[1]))
                        {
                            Mason2->SetFacingTo(3.1241f);
                            Mason2->AI()->SetData(1, 1); // triggers SAI actions on npc
                        }
                        if (Creature* Mason3 = ObjectAccessor::GetCreature(*me, guidMason[2]))
                        {
                            Mason3->SetFacingTo(3.6651f);
                            Mason3->AI()->SetData(1, 1); // triggers SAI actions on npc
                        }
                    }
                    break;
                case EVENT_START_FIGHT:
                    {
                        if (Creature* LK = GetClosestCreatureWithEntry(me, NPC_LK, 100))
                            LK->AI()->Talk(LK_TALK_1);
                        if (Creature* Dalfors = ObjectAccessor::GetCreature(*me, guidDalfors))
                            Dalfors->AI()->Talk(DALFORS_SAY_START);
                        events.ScheduleEvent(EVENT_WAVE_SPAWN, 1s);
                    }
                    break;
                case EVENT_WAVE_SPAWN:
                    {
                        if (PhaseCount == 3)
                        {
                            if (Creature* LK = GetClosestCreatureWithEntry(me, NPC_LK, 100))
                                LK->AI()->Talk(LK_TALK_2);
                        }
                        else if (PhaseCount == 6)
                        {
                            if (Creature* LK = GetClosestCreatureWithEntry(me, NPC_LK, 100))
                                LK->AI()->Talk(LK_TALK_3);
                        }
                        me->SummonCreatureGroup(urand(GROUP_WAVE_PLAGUEBRINGERS, GROUP_WAVE_CAPTAINS));

                        PhaseCount++;

                        if (PhaseCount < 8)
                            events.ScheduleEvent(EVENT_WAVE_SPAWN, 10s, 20s);
                        else
                            events.ScheduleEvent(EVENT_HALOF, 10s, 20s);
                    }
                    break;
                case EVENT_HALOF:
                    {
                        if (Creature* LK = GetClosestCreatureWithEntry(me, NPC_LK, 100))
                            LK->AI()->Talk(LK_TALK_4);
                        me->SummonCreatureGroup(GROUP_WAVE_HALOF);
                    }
                    break;
                case EVENT_ENDED:
                    {
                        Summons.DespawnAll();
                        me->DespawnOrUnsummon();
                    }
                    break;
            }

            if (PhaseCount == 8)
                if (Creature* Halof = ObjectAccessor::GetCreature(*me, guidHalof))
                    if (Halof->isDead())
                    {
                        DoCast(me, SPELL_CRUSADERS_SPIRE_VICTORY, true);
                        Summons.DespawnEntry(NPC_HIDEOUS_PLAGUEBRINGER);
                        Summons.DespawnEntry(NPC_REANIMATED_CAPTAIN);
                        Summons.DespawnEntry(NPC_SCOURGE_DRUDGE);
                        Summons.DespawnEntry(NPC_HALOF_THE_DEATHBRINGER);
                        if (Creature* Dalfors = ObjectAccessor::GetCreature(*me, guidDalfors))
                            Dalfors->AI()->Talk(DALFORS_YELL_FINISHED);
                        events.ScheduleEvent(EVENT_ENDED, 10s);
                    }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_blessed_bannerAI(creature);
    }
};

/*######
## Borrowed Technology - Id: 13291, The Solution Solution (daily) - Id: 13292, Volatility - Id: 13239, Volatiliy - Id: 13261 (daily)
######*/

enum BorrowedTechnologyAndVolatility
{
    // Spells
    SPELL_GRAB             = 59318,
    SPELL_PING_BUNNY       = 59375,
    SPELL_IMMOLATION       = 54690,
    SPELL_EXPLOSION        = 59335,
    SPELL_RIDE             = 56687,

    // Points
    POINT_GRAB_DECOY       = 1,
    POINT_FLY_AWAY         = 2,

    // Events
    EVENT_FLY_AWAY         = 1
};

class npc_frostbrood_skytalon : public CreatureScript
{
public:
    npc_frostbrood_skytalon() : CreatureScript("npc_frostbrood_skytalon") { }

    struct npc_frostbrood_skytalonAI : public VehicleAI
    {
        npc_frostbrood_skytalonAI(Creature* creature) : VehicleAI(creature) { }

        EventMap events;

        void IsSummonedBy(WorldObject* summoner) override
        {
            if (!summoner)
                return;

            me->GetMotionMaster()->MovePoint(POINT_GRAB_DECOY, summoner->GetPositionX(), summoner->GetPositionY(), summoner->GetPositionZ() + 3.0f);
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type != POINT_MOTION_TYPE)
                return;

            if (id == POINT_GRAB_DECOY)
                if (TempSummon* summon = me->ToTempSummon())
                    if (Unit* summoner = summon->GetSummonerUnit())
                        DoCast(summoner, SPELL_GRAB);
        }

        void UpdateAI(uint32 diff) override
        {
            VehicleAI::UpdateAI(diff);
            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                if (eventId == EVENT_FLY_AWAY)
                {
                    Position randomPosOnRadius;
                    randomPosOnRadius.m_positionZ = (me->GetPositionZ() + 40.0f);
                    me->GetNearPoint2D(randomPosOnRadius.m_positionX, randomPosOnRadius.m_positionY, 40.0f, me->GetAngle(me));
                    me->GetMotionMaster()->MovePoint(POINT_FLY_AWAY, randomPosOnRadius);
                }
            }
        }

        void SpellHit(Unit* /*caster*/, SpellInfo const* spell) override
        {
            switch (spell->Id)
            {
                case SPELL_EXPLOSION:
                    DoCast(me, SPELL_IMMOLATION);
                    break;
                case SPELL_RIDE:
                    DoCastAOE(SPELL_PING_BUNNY);
                    events.ScheduleEvent(EVENT_FLY_AWAY, 100ms);
                    break;
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_frostbrood_skytalonAI(creature);
    }
};

enum WaterTerror
{
    SPELL_WATER_TERROR_FROST_NOVA = 57668
};

// 57652 - Crashing Wave
class spell_crashing_wave : public SpellScript
{
    PrepareSpellScript(spell_crashing_wave);

    void RecalculateDamage()
    {
        if (Unit* target = GetHitUnit())
            if (target->HasAura(SPELL_WATER_TERROR_FROST_NOVA))
                SetHitDamage(GetHitDamage() * 2);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_crashing_wave::RecalculateDamage);
    }
};

/*######
## Quest 13279/13295 "Basic Chemistry" and its repeatables 13281/13297 "Neutralizing the Plague" -
## the plague cauldrons of Mord'rethar
######*/

enum BasicChemistry
{
    NPC_PLAGUE_CAULDRON_KC_BUNNY        = 31767,
    NPC_CAULDRON_TARGET_00              = 31773,
    NPC_CAULDRON_BUNNY_00               = 31880,
    NPC_PLAGUE_DRENCHED_GHOUL           = 32176,
    NPC_RAMPAGING_GHOUL                 = 32178,
    NPC_CAULDRON_TARGET_01              = 32427,
    NPC_CAULDRON_BUNNY_01               = 32431,
    NPC_CAULDRON_TARGET_02              = 32442,
    NPC_CAULDRON_BUNNY_02               = 32445,

    SPELL_PIERCE_ARMOR                  = 6016,
    SPELL_ORANGE_RADIATION              = 45797,
    SPELL_DISEASE_CLOUD                 = 50106,
    SPELL_NEUTRALIZING_DOSE_APPLIED     = 59659,
    SPELL_EVENT_TIMER_BUFF              = 59872,
    SPELL_FLUID_TIMER_BUFF              = 59873,
    SPELL_CAULDRON_EVENT_FAILED         = 59874,
    SPELL_CAULDRON_EVENT_COMPLETE       = 59875,
    SPELL_HUGE_GREEN_SPLASH             = 60059,
    SPELL_PLAGUE_BITE                   = 60678,
    SPELL_EMERGE                        = 66947,

    // creature_text of the cauldron targets
    SAY_CAULDRON_BOILS                  = 0,

    // creature_text of the cauldron bunnies
    SAY_WAVE_EMERGES                    = 0,
    SAY_WAVE_EMPTY                      = 1,
    SAY_EVENT_COMPLETE                  = 2,
    SAY_FLUID_LOW                       = 3,
    SAY_FLUID_CRITICAL                  = 4,
    SAY_EVENT_FAILED                    = 5,

    // creature_summon_groups of the cauldron bunnies
    GROUP_PLAGUE_SWARM                  = 0,
    GROUP_GHOUL_AND_PLAGUE              = 1,
    GROUP_GHOUL_PAIR                    = 2,
    GROUP_DRENCHED_GHOUL                = 3,
    GROUP_NOTHING                       = 4,

    ACTION_ADD_FLUID                    = 1,
    ACTION_EVENT_FAILED                 = 2,
    ACTION_EVENT_COMPLETE               = 3,

    DATA_GHOUL_JUMP                     = 1,

    POINT_GHOUL_LANDED                  = 1
};

// Identifies one ghoul spawn slot: which cauldron summoned it, which wave group, and which of that
// group's ghouls it is. The bunny stamps this on every ghoul it summons and the ghoul looks its own
// landing point up by it, so the jump follows the `creature_summon_groups` row - which means the
// two rows of the paired group have to stay in the order they are written in.
constexpr uint32 GhoulJumpId(uint32 summoner, uint32 group, uint32 slot)
{
    return summoner * 100 + group * 10 + slot;
}

struct GhoulJumpData
{
    uint32 id;
    Position landing;
    float height;   // arc apex in yards - the ghouls thrown off the sides of the road arc higher
};

// The landing point is a property of the slot and the pairing held across every activation in the
// sniff: at all three cauldrons the ghoul on the `+` side of the cauldron lands on the `+` side.
GhoulJumpData const GhoulJumps[] =
{
    { GhoulJumpId(NPC_CAULDRON_BUNNY_00, GROUP_GHOUL_AND_PLAGUE, 0), { 6777.94f, 1611.23f, 389.033f }, 5.0f },
    { GhoulJumpId(NPC_CAULDRON_BUNNY_00, GROUP_GHOUL_PAIR,       0), { 6765.83f, 1621.09f, 389.033f }, 5.0f },
    { GhoulJumpId(NPC_CAULDRON_BUNNY_00, GROUP_GHOUL_PAIR,       1), { 6794.71f, 1623.46f, 389.033f }, 6.0f },
    { GhoulJumpId(NPC_CAULDRON_BUNNY_00, GROUP_DRENCHED_GHOUL,   0), { 6777.03f, 1608.18f, 389.033f }, 5.0f },
    { GhoulJumpId(NPC_CAULDRON_BUNNY_01, GROUP_GHOUL_AND_PLAGUE, 0), { 6773.30f, 1583.22f, 389.033f }, 5.0f },
    { GhoulJumpId(NPC_CAULDRON_BUNNY_01, GROUP_GHOUL_PAIR,       0), { 6763.36f, 1567.51f, 389.033f }, 6.0f },
    { GhoulJumpId(NPC_CAULDRON_BUNNY_01, GROUP_GHOUL_PAIR,       1), { 6761.96f, 1600.88f, 389.033f }, 6.0f },
    { GhoulJumpId(NPC_CAULDRON_BUNNY_01, GROUP_DRENCHED_GHOUL,   0), { 6777.47f, 1583.80f, 389.033f }, 5.0f },
    { GhoulJumpId(NPC_CAULDRON_BUNNY_02, GROUP_GHOUL_AND_PLAGUE, 0), { 6777.73f, 1558.13f, 389.033f }, 5.0f },
    { GhoulJumpId(NPC_CAULDRON_BUNNY_02, GROUP_GHOUL_PAIR,       0), { 6764.14f, 1547.33f, 389.033f }, 6.0f },
    { GhoulJumpId(NPC_CAULDRON_BUNNY_02, GROUP_GHOUL_PAIR,       1), { 6792.88f, 1548.01f, 389.033f }, 6.0f },
    { GhoulJumpId(NPC_CAULDRON_BUNNY_02, GROUP_DRENCHED_GHOUL,   0), { 6776.98f, 1555.82f, 389.033f }, 5.0f }
};

GhoulJumpData const* GetGhoulJumpData(uint32 id)
{
    for (GhoulJumpData const& jump : GhoulJumps)
        if (jump.id == id)
            return &jump;

    return nullptr;
}

struct WaveChance
{
    uint8 group;
    uint8 chance;
};

// Could use more testing to figure out exact chances.
WaveChance const WaveChances[] =
{
    { GROUP_GHOUL_AND_PLAGUE, 30 },
    { GROUP_PLAGUE_SWARM,     20 },
    { GROUP_DRENCHED_GHOUL,   20 },
    { GROUP_GHOUL_PAIR,       20 },
    { GROUP_NOTHING,          10 }
};

struct npc_plague_cauldron_target : public ScriptedAI
{
    npc_plague_cauldron_target(Creature* creature) : ScriptedAI(creature) { }

    void SpellHit(Unit* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_NEUTRALIZING_DOSE_APPLIED)
            return;

        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player)
            return;

        // A dose landing while the event is up reschedules the waves and warnings
        if (Creature* bunny = me->FindNearestCreature(GetBunnyEntry(), 5.0f))
        {
            bunny->AI()->DoAction(ACTION_ADD_FLUID);
            return;
        }

        DoCastSelf(SPELL_ORANGE_RADIATION, true);
        Talk(SAY_CAULDRON_BOILS, player);

        if (Creature* bunny = me->SummonCreature(GetBunnyEntry(), me->GetPositionX(), me->GetPositionY(),
            me->GetPositionZ() + 0.0833f, me->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, 250 * IN_MILLISECONDS))
        {
            bunny->AI()->SetGUID(player->GetGUID());
        }
    }

    void SummonedCreatureDespawn(Creature* /*summon*/) override
    {
        me->RemoveAurasDueToSpell(SPELL_ORANGE_RADIATION);
    }

private:
    uint32 GetBunnyEntry() const
    {
        switch (me->GetEntry())
        {
            case NPC_CAULDRON_TARGET_01:
                return NPC_CAULDRON_BUNNY_01;
            case NPC_CAULDRON_TARGET_02:
                return NPC_CAULDRON_BUNNY_02;
            default:
                return NPC_CAULDRON_BUNNY_00;
        }
    }
};

struct npc_plague_cauldron_bunny : public ScriptedAI
{
    npc_plague_cauldron_bunny(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        _doserGUID = guid;
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_EVENT_TIMER_BUFF, true);
        AddFluid();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ADD_FLUID:
                AddFluid();
                break;
            case ACTION_EVENT_FAILED:
                DoCastSelf(SPELL_CAULDRON_EVENT_FAILED, true);
                Talk(SAY_EVENT_FAILED, GetDoser());
                EndEvent();
                break;
            case ACTION_EVENT_COMPLETE:
            {
                DoCastSelf(SPELL_CAULDRON_EVENT_COMPLETE, true);

                Player* doser = GetDoser();
                Talk(SAY_EVENT_COMPLETE, doser);

                if (doser)
                    doser->RewardPlayerAndGroupAtEvent(NPC_PLAGUE_CAULDRON_KC_BUNNY, me);

                EndEvent();
                break;
            }
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }

private:

    void EndEvent()
    {
        scheduler.CancelAll();
        me->DespawnOrUnsummon(500ms);
    }

    // Adding a dose schedules two waves and the warnings
    // Adding another dose during the event just re-schedules these
    void AddFluid()
    {
        DoCastSelf(SPELL_FLUID_TIMER_BUFF, true);

        scheduler.CancelAll();
        scheduler.Schedule(5s, [this](TaskContext /*context*/)
        {
            SummonWave();
        }).Schedule(30s, [this](TaskContext /*context*/)
        {
            SummonWave();
        }).Schedule(46s, [this](TaskContext /*context*/)
        {
            Talk(SAY_FLUID_LOW, GetDoser());
        }).Schedule(58s, [this](TaskContext /*context*/)
        {
            Talk(SAY_FLUID_CRITICAL, GetDoser());
        });
    }

    void SummonWave()
    {
        uint8 const group = RollWaveGroup();

        // A tick that rolls nothing is silent apart from the line
        if (group == GROUP_NOTHING)
        {
            Talk(SAY_WAVE_EMPTY, GetDoser());
            return;
        }

        DoCastSelf(SPELL_HUGE_GREEN_SPLASH);
        Talk(SAY_WAVE_EMERGES, GetDoser());

        std::list<TempSummon*> summons;
        me->SummonCreatureGroup(group, &summons);

        // No group mixes the two ghoul entries, so one counter walking the list in row order is
        // enough to tell a paired group's two ghouls apart.
        uint32 slot = 0;
        for (TempSummon* summon : summons)
            if (summon->GetEntry() == NPC_RAMPAGING_GHOUL || summon->GetEntry() == NPC_PLAGUE_DRENCHED_GHOUL)
                summon->AI()->SetData(DATA_GHOUL_JUMP, GhoulJumpId(me->GetEntry(), group, slot++));
    }

    uint8 RollWaveGroup() const
    {
        uint8 roll = urand(0, 99);
        for (WaveChance const& wave : WaveChances)
        {
            if (roll < wave.chance)
                return wave.group;

            roll -= wave.chance;
        }

        return GROUP_NOTHING;
    }

    Player* GetDoser() const
    {
        return ObjectAccessor::GetPlayer(*me, _doserGUID);
    }

    ObjectGuid _doserGUID;
};

struct npc_plague_cauldron_ghoul : public ScriptedAI
{
    npc_plague_cauldron_ghoul(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->AddUnitState(UNIT_STATE_NO_ENVIRONMENT_UPD);
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        DoCastSelf(SPELL_EMERGE);

        scheduler.Schedule(3200ms, [this](TaskContext /*context*/)
        {
            GhoulJumpData const* jump = GetGhoulJumpData(_jumpId);
            if (!jump)
            {
                Land();
                return;
            }

            if (me->GetEntry() == NPC_PLAGUE_DRENCHED_GHOUL)
                DoCastSelf(SPELL_DISEASE_CLOUD);

            me->ClearUnitState(UNIT_STATE_NO_ENVIRONMENT_UPD);
            me->GetMotionMaster()->MoveJump(jump->landing, 25.0f,
                std::sqrt(2.0f * float(Movement::gravity) * jump->height), POINT_GHOUL_LANDED);
        });
    }

    void Reset() override
    {
        scheduler.CancelAll();
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (id == DATA_GHOUL_JUMP)
            _jumpId = value;
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == EFFECT_MOTION_TYPE && pointId == POINT_GHOUL_LANDED)
            Land();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (me->GetEntry() == NPC_PLAGUE_DRENCHED_GHOUL)
            ScheduleTimedEvent(3800ms, 7s, [this] { DoCastVictim(SPELL_PLAGUE_BITE); }, 11s, 21s);
        else
            ScheduleTimedEvent(3800ms, 17s, [this] { DoCastVictim(SPELL_PIERCE_ARMOR); }, 21s, 41s);
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    void Land()
    {
        me->ClearUnitState(UNIT_STATE_NO_ENVIRONMENT_UPD);
        me->SetImmuneToAll(false);
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetHomePosition(me->GetPosition());
        me->GetMotionMaster()->MoveRandom(13.0f);
    }

    uint32 _jumpId = 0;
};

// 59872 - Event Timer Buff
class spell_cauldron_event_timer_aura : public AuraScript
{
    PrepareAuraScript(spell_cauldron_event_timer_aura);

    void HandleExpire(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Creature* bunny = GetTarget()->ToCreature();
        if (!bunny || !bunny->AI())
            return;

        // Surviving the four minutes is the win, as long as the batch never ran dry on the way.
        bunny->AI()->DoAction(bunny->HasAura(SPELL_FLUID_TIMER_BUFF) ? ACTION_EVENT_COMPLETE : ACTION_EVENT_FAILED);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_cauldron_event_timer_aura::HandleExpire, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 59873 - Fluid Timer Buff
class spell_cauldron_fluid_timer_aura : public AuraScript
{
    PrepareAuraScript(spell_cauldron_fluid_timer_aura);

    void HandleExpire(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Creature* bunny = GetTarget()->ToCreature())
            if (bunny->AI())
                bunny->AI()->DoAction(ACTION_EVENT_FAILED);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_cauldron_fluid_timer_aura::HandleExpire, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

/*######
## Banshee's Revenge (Quest 13142) - Overthane Balargarde outdoor encounter.
##
## The War Horn of Jotunheim owns the encounter: it summons Possessed Vardmadra, every participant registers with it,
## and they resolve each other through it rather than by proximity. Vardmadra dies mid-event, so she cannot own it.
## While the encounter runs the horn is not selectable, so a second player cannot start a second one beside it.
######*/
enum BansheesRevenge
{
    NPC_BALARGARDE                  = 31016,
    NPC_SAFIRDRANG                  = 31050,
    NPC_LICH_KING                   = 31083,
    NPC_LADY_NIGHTSWOOD             = 31087,
    NPC_HORN_BUNNY                  = 24110,

    SOUND_WAR_HORN_OF_JOTUNHEIM     = 14969,
    SOUND_LICH_KING_LAUGH           = 15714,
    SOUND_PROTO_DRAKE_ROAR          = 13753,

    EVENT_WAR_HORN_OF_JOTUNHEIM     = 20108,

    QUEST_BANSHEES_REVENGE          = 13142,

    SPELL_HEROIC_LEAP               = 60108,
    SPELL_WHIRLWIND                 = 61076,
    SPELL_FROSTBOLT                 = 15043,
    SPELL_BLIZZARD                  = 61085,
    SPELL_CAPTURE_GUID              = 52353,
    SPELL_ATTACK_CAPTURED_GUID      = 52354,

    SPELL_SAFIRDRANGS_CHILL         = 4020,
    SPELL_ETHEREAL_TELEPORT         = 34427,
    SPELL_ICEBOUND_VISAGE           = 53274,
    SPELL_SUICIDE                   = 51744,
    SPELL_LK_SPECIAL_2H             = 42904,
    SPELL_SUMMON_LADY_NIGHTSWOOD    = 58359,

    SAY_BALARGARDE_TO_SAFIRDRANG    = 1,
    SAY_BALARGARDE_TO_VARDMADRA_1   = 2,
    SAY_BALARGARDE_TO_VARDMADRA_2   = 3,
    SAY_BALARGARDE_CHILL            = 4,
    SAY_BALARGARDE_KNEEL            = 5,
    SAY_BALARGARDE_MY_LORD          = 6,
    SAY_BALARGARDE_DIE_DOGS         = 7,
    SAY_VARDMADRA_ARRIVE            = 0,
    SAY_VARDMADRA_CHALLENGE         = 1,
    SAY_VARDMADRA_MY_LORD           = 2,
    SAY_VARDMADRA_BUT               = 3,
    SAY_LK_HONOR_GUARD              = 0,
    SAY_LK_VARDMADRA                = 1,
    SAY_LK_DISGUISE                 = 2,
    SAY_LK_CONTINUE                 = 3,
    SAY_LK_FINISH_THEM              = 4,
    SAY_LK_BESTED                   = 5,
    SAY_LK_FROZEN_HEART             = 6,
    SAY_NIGHTSWOOD_EMOTE            = 0,

    // creature_summon_groups
    GROUP_HORN_VARDMADRA            = 0,
    GROUP_VARDMADRA_SAFIRDRANG      = 0,
    GROUP_BALARGARDE_LICH_KING      = 0,

    ACTION_START                    = 1,
    ACTION_SAFIRDRANG_CHILL         = 2,
    ACTION_SAFIRDRANG_DEPART        = 3,
    ACTION_BALARGARDE_EXIT_VEHICLE  = 4,
    ACTION_BALARGARDE_SALUTE        = 5,
    ACTION_BALARGARDE_RESUME        = 6,
    ACTION_LK_FINALE                = 7,
    ACTION_VARDMADRA_KNEEL          = 8,
    ACTION_VARDMADRA_REVEAL         = 9,
    ACTION_NIGHTSWOOD_WATCH         = 10,
    ACTION_NIGHTSWOOD_EXIT          = 11,
    ACTION_CLEANUP_ENCOUNTER        = 12,
    ACTION_WATCHERS_START           = 13,
    ACTION_WATCHERS_TURN            = 14,

    POINT_LK_CONFRONT               = 1,
    POINT_LK_RETURN                 = 2,
    POINT_LK_BODY                   = 3,
    POINT_NIGHTSWOOD_WATCH          = 4,
    POINT_SAFIRDRANG_ASCEND         = 5,
    POINT_VARDMADRA_LAND            = 6,
    POINT_VARDMADRA_INTRO           = 7,

    GROUP_COMBAT                    = 1,
    GROUP_WATCH                     = 2
};

// Registry slots on the horn, addressed through SetGUID / GetGUID.
enum BansheesData
{
    DATA_HORN                       = 1,
    DATA_SUMMONER                   = 2,
    DATA_VARDMADRA                  = 3,
    DATA_SAFIRDRANG                 = 4,
    DATA_BALARGARDE                 = 5,
    DATA_LICH_KING                  = 6,
    DATA_NIGHTSWOOD                 = 7,
    DATA_ADD_SUMMON                 = 8,
    DATA_ELITE_INDEX                = 9,
    DATA_WATCHER                    = 10
};

enum BansheesPaths
{
    PATH_SAFIRDRANG_INTRO           = 3105000,
    PATH_SAFIRDRANG_DEPART          = 3105001,
    PATH_LADY_NIGHTSWOOD            = 3108700,
    PATH_ELITE_BASE                 = 3103000
};

// Copy of the creature_summon_groups row (31016, group 0): the Lich King walks back to where he appeared.
Position const LichKingSpawnPos      = { 7088.768f, 4385.59f, 872.44836f, 4.468043f };
Position const LichKingConfrontPos   = { 7094.104f, 4331.2217f, 871.60175f };
Position const VardmadraIntroPos     = { 7094.5923f, 4326.246f, 879.7935f };
Position const VardmadraLandPos      = { 7094.5923f, 4326.246f, 871.53937f };
float const VardmadraIntroSpeed      = 12.0f;
float const VardmadraLandSpeed       = 6.0f;
Position const NightswoodWatchPos    = { 7079.6f, 4301.017f, 874.3565f, 1.500983f };
float const NightswoodWatchSpeed     = 16.0f;
// She is summoned out of sight, under the floor beneath the body, until she rises to watch the duel.
float const NightswoodSummonDepth    = 7.917f;
float const LichKingCorpseDistance   = 8.0f;
float const SafirdrangAscendHeight   = 10.0f;
// Where he lands (vehicle_seat_addon of seat 2423), and the longest his dismount jump may take (VehicleSeat.dbc).
Position const BalargardeLandPos     = { 7089.222f, 4354.0015f, 871.7763f, 4.563851f };
float const BalargardeDismountTime   = 1.0f;
// Long enough for one salute to play before his emote state is cleared.
Milliseconds const SaluteDuration    = 1500ms;
// Overthane's place on the saddle. The seat's own offset is zero (the client draws him on the saddle attachment),
// which would leave his server position inside the drake and start his dismount from there.
Position const BalargardeSeatOffset  = { 0.664071f, 0.1071015f, 10.393898f, 0.0f };
uint8 const EliteCount               = 6;
float const HornBunnyRange           = 10.0f;
// The arena itself. Decides who counts as taking part, so that a player passing overhead neither holds the
// encounter open nor gets dragged into it.
float const EncounterRadius          = 60.0f;
// Abandonment watchdog: no player this close for this many ticks, and the encounter tears itself down.
float const AbandonRadius            = 200.0f;
uint8 const AbandonTicksToCleanup    = 4;

// On the quest, or already fighting Overthane: a player taking part in the encounter rather than passing by.
static bool BansheesIsTakingPart(Player const* player, Creature const* balargarde)
{
    if (!player->IsAlive() || player->IsGameMaster())
        return false;

    return player->GetQuestStatus(QUEST_BANSHEES_REVENGE) == QUEST_STATUS_INCOMPLETE
        || (balargarde && player->IsInCombatWith(balargarde));
}

static Creature* BansheesGetParticipant(WorldObject const* me, ObjectGuid const& hornGuid, int32 id)
{
    if (GameObject* horn = ObjectAccessor::GetGameObject(*me, hornGuid))
        return ObjectAccessor::GetCreature(*me, horn->AI()->GetGUID(id));

    return nullptr;
}

/*######
## Banshee's Revenge: go_war_horn_of_jotunheim (193028) - starts and owns the encounter
######*/
struct go_war_horn_of_jotunheim : public GameObjectAI
{
    go_war_horn_of_jotunheim(GameObject* go) : GameObjectAI(go) { }

    bool GossipHello(Player* player, bool /*reportUse*/) override
    {
        if (_inProgress)
            return true;

        _summonerGuid = player->GetGUID();
        return false;
    }

    void EventInform(uint32 eventId) override
    {
        if (eventId != EVENT_WAR_HORN_OF_JOTUNHEIM || _inProgress)
            return;

        _inProgress = true;
        me->SetGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
        // The core only updates the horn while a player is near, but the watchdog has to count once they are all gone.
        me->setActive(true);

        // The horn blast plays from the bunny standing beside the horn.
        _scheduler.Schedule(400ms, [this](TaskContext /*context*/)
        {
            if (Creature* bunny = me->FindNearestCreature(NPC_HORN_BUNNY, HornBunnyRange))
                bunny->PlayDistanceSound(SOUND_WAR_HORN_OF_JOTUNHEIM);
        }).Schedule(800ms, [this](TaskContext /*context*/)
        {
            std::list<TempSummon*> summons;
            me->SummonCreatureGroup(GROUP_HORN_VARDMADRA, &summons);
            // Nothing else would make the horn usable again while players stay nearby.
            if (summons.empty())
            {
                CleanupEncounter();
                return;
            }

            for (TempSummon* vardmadra : summons)
            {
                Register(vardmadra, DATA_VARDMADRA);
                vardmadra->AI()->DoAction(ACTION_START);
            }
        });

        ScheduleAbandonWatchdog();
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        switch (id)
        {
            case DATA_VARDMADRA:  _vardmadraGuid = guid;        break;
            case DATA_SAFIRDRANG: _safirdrangGuid = guid;       break;
            case DATA_BALARGARDE: _balargardeGuid = guid;       break;
            case DATA_LICH_KING:  _lichKingGuid = guid;         break;
            case DATA_NIGHTSWOOD: _nightswoodGuid = guid;       break;
            case DATA_ADD_SUMMON: _summonGuids.push_back(guid); break;
            case DATA_WATCHER:    _watcherGuids.push_back(guid); break;
            default: break;
        }
    }

    ObjectGuid GetGUID(int32 id) const override
    {
        switch (id)
        {
            case DATA_HORN:       return me->GetGUID();
            case DATA_SUMMONER:   return _summonerGuid;
            case DATA_VARDMADRA:  return _vardmadraGuid;
            case DATA_SAFIRDRANG: return _safirdrangGuid;
            case DATA_BALARGARDE: return _balargardeGuid;
            case DATA_LICH_KING:  return _lichKingGuid;
            case DATA_NIGHTSWOOD: return _nightswoodGuid;
            default: break;
        }

        return ObjectGuid::Empty;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_CLEANUP_ENCOUNTER:
                CleanupEncounter();
                break;
            case ACTION_WATCHERS_START:
                // One clock for every onlooker, so they all turn together.
                _scheduler.Schedule(1700ms, GROUP_WATCH, [this](TaskContext context)
                {
                    TurnWatchers();
                    context.Repeat(3200ms);
                });
                break;
            case ACTION_WATCHERS_TURN:
                TurnWatchers();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    // File a participant under `id` (0 for the elites, only ever addressed as a group) and hand it the horn. Active,
    // because the flight paths and the Lich King interlude run well past the grids the players keep loaded.
    void Register(Creature* summon, int32 id)
    {
        if (id)
            SetGUID(summon->GetGUID(), id);

        SetGUID(summon->GetGUID(), DATA_ADD_SUMMON);
        summon->setActive(true);
        summon->AI()->SetGUID(me->GetGUID(), DATA_HORN);
    }

    // Balargarde holds the floor, except while the Lich King interrupts the duel and once Balargarde has fallen.
    // Onlookers still in flight, or kneeling, are left alone.
    void TurnWatchers()
    {
        Creature* balargarde = ObjectAccessor::GetCreature(*me, _balargardeGuid);
        Creature* lichKing = ObjectAccessor::GetCreature(*me, _lichKingGuid);
        Creature* target = balargarde;
        if (lichKing && (!balargarde || !balargarde->IsAlive() || balargarde->HasUnitFlag(UNIT_FLAG_IMMUNE)))
            target = lichKing;

        if (!target)
            return;

        for (ObjectGuid const& guid : _watcherGuids)
            if (Creature* watcher = ObjectAccessor::GetCreature(*me, guid))
                if (watcher->IsAlive() && !watcher->isMoving() && watcher->getStandState() == UNIT_STAND_STATE_STAND)
                    watcher->SetFacingToObject(target);
    }

    void CleanupEncounter()
    {
        _scheduler.CancelAll();

        for (ObjectGuid const& guid : _summonGuids)
            if (Creature* summon = ObjectAccessor::GetCreature(*me, guid))
            {
                summon->setActive(false);
                summon->DespawnOrUnsummon();
            }

        _summonGuids.clear();
        _watcherGuids.clear();
        _vardmadraGuid.Clear();
        _safirdrangGuid.Clear();
        _balargardeGuid.Clear();
        _lichKingGuid.Clear();
        _nightswoodGuid.Clear();
        _summonerGuid.Clear();

        me->RemoveGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
        me->ResetDoorOrButton();
        me->setActive(false);
        _inProgress = false;
    }

    // Nothing else tears the encounter down if the players simply walk away: Balargarde is immune to them for the
    // whole intro, so he never engages and never evades, and the summons carry no despawn timer of their own. Only
    // players taking part keep it alive, so someone merely passing nearby cannot hold the horn.
    void ScheduleAbandonWatchdog()
    {
        _abandonTicks = 0;
        _scheduler.Schedule(30s, [this](TaskContext context)
        {
            if (HasPlayerTakingPart())
                _abandonTicks = 0;
            else if (++_abandonTicks >= AbandonTicksToCleanup)
            {
                CleanupEncounter();
                return;
            }

            context.Repeat();
        });
    }

    bool HasPlayerTakingPart() const
    {
        Creature const* balargarde = ObjectAccessor::GetCreature(*me, _balargardeGuid);
        Map::PlayerList const& players = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            if (Player* player = itr->GetSource())
                if (me->IsWithinDistInMap(player, AbandonRadius) && BansheesIsTakingPart(player, balargarde))
                    return true;

        return false;
    }

    TaskScheduler _scheduler;
    ObjectGuid _summonerGuid;
    ObjectGuid _vardmadraGuid;
    ObjectGuid _safirdrangGuid;
    ObjectGuid _balargardeGuid;
    ObjectGuid _lichKingGuid;
    ObjectGuid _nightswoodGuid;
    GuidVector _summonGuids;
    GuidVector _watcherGuids;
    bool _inProgress = false;
    uint8 _abandonTicks = 0;
};

// Shared plumbing: which horn this creature belongs to, and how to reach the rest of the encounter.
struct BansheesParticipantAI : public ScriptedAI
{
    BansheesParticipantAI(Creature* creature) : ScriptedAI(creature) { }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == DATA_HORN)
            _hornGuid = guid;
    }

    ObjectGuid GetGUID(int32 id) const override
    {
        return id == DATA_HORN ? _hornGuid : ObjectGuid::Empty;
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }

protected:
    Creature* GetParticipant(int32 id) const { return BansheesGetParticipant(me, _hornGuid, id); }

    Player* GetSummoner() const
    {
        if (GameObject* horn = ObjectAccessor::GetGameObject(*me, _hornGuid))
            return ObjectAccessor::GetPlayer(*me, horn->AI()->GetGUID(DATA_SUMMONER));

        return nullptr;
    }

    void NotifyHorn(int32 action) const
    {
        if (GameObject* horn = ObjectAccessor::GetGameObject(*me, _hornGuid))
            horn->AI()->DoAction(action);
    }

    // Join the horn's shared facing clock.
    void JoinWatchers() const
    {
        if (GameObject* horn = ObjectAccessor::GetGameObject(*me, _hornGuid))
            horn->AI()->SetGUID(me->GetGUID(), DATA_WATCHER);
    }

    // File a summon with the horn under `id` (0 for the elites) and hand it the horn.
    void RegisterSummon(Creature* summon, int32 id = 0) const
    {
        GameObject* horn = ObjectAccessor::GetGameObject(*me, _hornGuid);
        if (!horn)
            return;

        if (id)
            horn->AI()->SetGUID(summon->GetGUID(), id);

        horn->AI()->SetGUID(summon->GetGUID(), DATA_ADD_SUMMON);
        summon->setActive(true);
        summon->AI()->SetGUID(_hornGuid, DATA_HORN);
    }

    void FaceParticipant(int32 id)
    {
        if (Creature* target = GetParticipant(id))
            me->SetFacingToObject(target);
    }

    // The onlookers keep turning to whoever holds the floor, roughly every three seconds.
    void StartWatching()
    {
        scheduler.Schedule(0s, [this](TaskContext context)
        {
            if (Creature* target = GetParticipant(GetWatchTarget()))
                me->SetFacingToObject(target);

            context.Repeat(3200ms);
        });
    }

    // Balargarde holds the floor, except while the Lich King interrupts the duel and once Balargarde has fallen.
    int32 GetWatchTarget() const
    {
        Creature* balargarde = GetParticipant(DATA_BALARGARDE);
        bool lichKingHasFloor = !balargarde || !balargarde->IsAlive() || balargarde->HasUnitFlag(UNIT_FLAG_IMMUNE);
        return lichKingHasFloor && GetParticipant(DATA_LICH_KING) ? DATA_LICH_KING : DATA_BALARGARDE;
    }

    ObjectGuid _hornGuid;
};

/*######
## Banshee's Revenge: npc_bansheesrevenge_vardmadra (31029) - announces the challenge, kneels to the Lich King
######*/
struct npc_bansheesrevenge_vardmadra : public BansheesParticipantAI
{
    npc_bansheesrevenge_vardmadra(Creature* creature) : BansheesParticipantAI(creature) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START:
                StartIntro();
                break;
            case ACTION_VARDMADRA_KNEEL:
                scheduler.CancelAll();
                FaceParticipant(DATA_LICH_KING);
                // The flying pose blends into the standing one on the way down (sniffed), so she can kneel on touchdown
                me->GetMotionMaster()->MoveLand(POINT_VARDMADRA_LAND, VardmadraLandPos, VardmadraLandSpeed);
                break;
            case ACTION_VARDMADRA_REVEAL:
                // The body stays until the Lich King leaves, well past the default corpse decay.
                me->SetCorpseDelay(DAY);
                DoCastSelf(SPELL_SUMMON_LADY_NIGHTSWOOD, true);
                Talk(SAY_VARDMADRA_BUT);
                DoCastSelf(SPELL_SUICIDE, true);
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        switch (summon->GetEntry())
        {
            case NPC_SAFIRDRANG:
                RegisterSummon(summon, DATA_SAFIRDRANG);
                summon->AI()->DoAction(ACTION_START);
                break;
            case NPC_LADY_NIGHTSWOOD:
                RegisterSummon(summon, DATA_NIGHTSWOOD);
                break;
            default:
                RegisterSummon(summon);
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_VARDMADRA_INTRO)
        {
            JoinWatchers();
            NotifyHorn(ACTION_WATCHERS_START);
        }
        else if (type == EFFECT_MOTION_TYPE && id == POINT_VARDMADRA_LAND)
        {
            me->SetDisableGravity(false);
            me->SetAnimTier(AnimTier::Ground);
            me->SetStandState(UNIT_STAND_STATE_KNEEL);
            // She faces the Lich King again on landing and holds it, kneeling, until she dies.
            FaceParticipant(DATA_LICH_KING);
        }
    }

private:
    void StartIntro()
    {
        me->GetMotionMaster()->MovePoint(POINT_VARDMADRA_INTRO, VardmadraIntroPos, FORCED_MOVEMENT_NONE,
            VardmadraIntroSpeed);
        me->SummonCreatureGroup(GROUP_VARDMADRA_SAFIRDRANG);
        LaunchElite(6);

        scheduler.Schedule(2500ms, [this](TaskContext /*context*/)
        {
            LaunchElite(1);
            LaunchElite(2);
        }).Schedule(4s, [this](TaskContext /*context*/)
        {
            LaunchElite(3);
            LaunchElite(4);
            Talk(SAY_VARDMADRA_ARRIVE);
        }).Schedule(12200ms, [this](TaskContext /*context*/)
        {
            LaunchElite(5);
        });
    }

    // Elite n is creature_summon_groups group n and flies path PATH_ELITE_BASE + n.
    void LaunchElite(uint8 index)
    {
        std::list<TempSummon*> summons;
        me->SummonCreatureGroup(index, &summons);
        for (TempSummon* elite : summons)
            elite->AI()->SetData(DATA_ELITE_INDEX, index);
    }
};

/*######
## Banshee's Revenge: npc_bansheesrevenge_overthane (31016)
######*/
struct npc_bansheesrevenge_overthane : public BansheesParticipantAI
{
    npc_bansheesrevenge_overthane(Creature* creature) : BansheesParticipantAI(creature)
    {
        scheduler.SetValidator([this]
        {
            return !me->HasUnitState(UNIT_STATE_CASTING);
        });
    }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        BansheesParticipantAI::InitializeAI();
    }

    void Reset() override
    {
        scheduler.CancelGroup(GROUP_COMBAT);
        _chillYelled = false;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START:
                if (Player* summoner = GetSummoner())
                    DoCast(summoner, SPELL_CAPTURE_GUID, true);
                break;
            case ACTION_BALARGARDE_EXIT_VEHICLE:
                // vehicle_seat_addon puts him on the arena floor.
                Dismount();
                Talk(SAY_BALARGARDE_TO_VARDMADRA_2);
                RunPreFight();
                break;
            case ACTION_BALARGARDE_SALUTE:
                // Retail sends a one-shot emote, which the 3.3.5a client does not play on a unit flagged immune; the
                // emote state it does play, so set it for one salute.
                _kneeling = false;
                me->SetStandState(UNIT_STAND_STATE_STAND);
                me->SetEmoteState(EMOTE_ONESHOT_SALUTE);
                _sceneScheduler.Schedule(SaluteDuration, [this](TaskContext /*context*/)
                {
                    me->ClearEmoteState();
                });
                break;
            case ACTION_BALARGARDE_RESUME:
                ResumeCombat();
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_LICH_KING)
            RegisterSummon(summon, DATA_LICH_KING);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        ScheduleCombatEvents(false);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/,
                     SpellSchoolMask /*damageSchoolMask*/) override
    {
        if (_interludeStarted)
            return;

        uint32 const minHealth = me->CountPctFromMaxHealth(50);
        if (me->GetHealth() > minHealth && damage >= me->GetHealth() - minHealth)
        {
            damage = me->GetHealth() - minHealth;
            StartInterlude();
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _phaseInterlude = false;
        scheduler.CancelAll();
        _sceneScheduler.CancelAll();

        if (Creature* lichKing = GetParticipant(DATA_LICH_KING))
            lichKing->AI()->DoAction(ACTION_LK_FINALE);

        NotifyHorn(ACTION_WATCHERS_TURN);

        if (Creature* safirdrang = GetParticipant(DATA_SAFIRDRANG))
            safirdrang->AI()->DoAction(ACTION_SAFIRDRANG_DEPART);

        if (Creature* nightswood = GetParticipant(DATA_NIGHTSWOOD))
            nightswood->AI()->DoAction(ACTION_NIGHTSWOOD_EXIT);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_phaseInterlude)
            return;

        // Pulling a target he can't reach again would leave him evading for good
        if (why != EVADE_REASON_NO_PATH && RepullNearbyPlayers())
            return;

        ScriptedAI::EnterEvadeMode(why);
        NotifyHorn(ACTION_CLEANUP_ENCOUNTER);
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
        _sceneScheduler.Update(diff);

        // Spells landing on him stand him up; he stays down until the salute.
        if (_kneeling && me->getStandState() != UNIT_STAND_STATE_KNEEL)
            me->SetStandState(UNIT_STAND_STATE_KNEEL);

        if (_phaseInterlude || !UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    // AC times the exit spline at his run speed, close to three seconds from the saddle. Retail's has no duration
    // and leaves the jump to the client, which the seat caps at a second: run fast enough for the exit spline to fit
    // that second, then back to his own speed.
    void Dismount()
    {
        float const speedRate = me->GetSpeedRate(MOVE_RUN);
        float const dismountSpeed = me->GetExactDist(&BalargardeLandPos) / BalargardeDismountTime;
        me->SetSpeedRate(MOVE_RUN, dismountSpeed / baseMoveSpeed[MOVE_RUN]);
        me->ExitVehicle(nullptr, true);
        me->SetSpeedRate(MOVE_RUN, speedRate);
    }

    void RunPreFight()
    {
        scheduler.Schedule(1600ms, [this](TaskContext /*context*/)
        {
            FaceParticipant(DATA_VARDMADRA);
        }).Schedule(4850ms, [this](TaskContext /*context*/)
        {
            me->HandleEmoteCommand(EMOTE_ONESHOT_TALK_NO_SHEATHE);
        }).Schedule(11350ms, [this](TaskContext /*context*/)
        {
            me->HandleEmoteCommand(EMOTE_ONESHOT_ROAR);
        }).Schedule(13400ms, [this](TaskContext /*context*/)
        {
            Engage();
        });
    }

    // 52354 attacks whoever 52353 captured on spawn: the player who blew the horn.
    void Engage()
    {
        DoCastSelf(SPELL_ATTACK_CAPTURED_GUID, true);
        me->SetHomePosition(me->GetPosition());
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);

        Player* target = GetSummoner();
        if (!target || !target->IsAlive() || !me->IsWithinDistInMap(target, EncounterRadius))
            target = me->SelectNearestPlayer(EncounterRadius);

        if (target)
            AttackStart(target);
    }

    void ScheduleCombatEvents(bool resumed)
    {
        scheduler.CancelGroup(GROUP_COMBAT);

        // First casts are the sniffed ranges, without one late Whirlwind (32.4 seconds). Whirlwind and Heroic Leap never
        // repeat in the sniffs, with up to 37.7 and 23 seconds of room: Whirlwind's repeat is a guess just past that,
        // Heroic Leap's is the spell's own cooldown.
        scheduler.Schedule(resumed ? 0ms : 11300ms, resumed ? 12400ms : 13s, GROUP_COMBAT, [this](TaskContext context)
        {
            DoCastSelf(SPELL_WHIRLWIND);
            context.Repeat(40s);
        }).Schedule(resumed ? 0ms : 25900ms, resumed ? 22500ms : 32400ms, GROUP_COMBAT, [this](TaskContext context)
        {
            // Only reaches a target 8 to 25 yards away: keep trying until one is
            if (DoCastVictim(SPELL_HEROIC_LEAP) == SPELL_CAST_OK)
                context.Repeat(45s);
            else
                context.Repeat(500ms);
        }).Schedule(resumed ? 0ms : 3200ms, resumed ? 9500ms : 13s, GROUP_COMBAT, [this](TaskContext context)
        {
            DoCastVictim(SPELL_FROSTBOLT);
            context.Repeat(16200ms, 24200ms);
        }).Schedule(resumed ? 0ms : 5600ms, resumed ? 11300ms : 19300ms, GROUP_COMBAT, [this](TaskContext context)
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0))
                DoCast(target, SPELL_BLIZZARD);

            context.Repeat(19400ms, 24200ms);
        }).Schedule(resumed ? 5600ms : 8s, resumed ? 6400ms : 22700ms, GROUP_COMBAT, [this](TaskContext context)
        {
            if (!_chillYelled)
            {
                _chillYelled = true;
                Talk(SAY_BALARGARDE_CHILL);
            }

            if (Creature* safirdrang = GetParticipant(DATA_SAFIRDRANG))
                safirdrang->AI()->DoAction(ACTION_SAFIRDRANG_CHILL);

            context.Repeat(13s, 14s);
        });
    }

    void StartInterlude()
    {
        _interludeStarted = true;
        _phaseInterlude = true;
        scheduler.CancelGroup(GROUP_COMBAT);

        // He drops everything at once and stands still (sniffed); only Whirlwind keeps spinning through the interlude.
        // A Heroic Leap in the air still lands: stopping it would leave him hanging there.
        bool const isLeaping = me->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_CONTROLLED) == EFFECT_MOTION_TYPE;
        me->AttackStop();
        me->InterruptNonMeleeSpells(false);
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveIdle();
        if (!isLeaping)
            me->StopMoving();

        me->SetReactState(REACT_PASSIVE);
        // The flag is what the client shows (sniffed); the school immunity is what makes him take no damage.
        me->SetUnitFlag(UNIT_FLAG_IMMUNE);
        me->ApplySpellImmune(0, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_ALL, true);
        Talk(SAY_BALARGARDE_KNEEL);

        std::list<TempSummon*> summons;
        me->SummonCreatureGroup(GROUP_BALARGARDE_LICH_KING, &summons);
        if (summons.empty())
        {
            // Without the Lich King nothing ever advances the interlude, and EnterEvadeMode short-circuits on it: the
            // boss would sit at 50% immune to everything. Undo it and carry on fighting instead.
            ResumeCombat();
            return;
        }

        for (TempSummon* lichKing : summons)
            lichKing->AI()->DoAction(ACTION_START);

        // He kneels to the Lich King and holds it until his salute (video from the era; the sniffs, from a later
        // client, stand him back up within a second). On its own scheduler: the combat one waits out any cast.
        _sceneScheduler.Schedule(2550ms, [this](TaskContext /*context*/)
        {
            FaceParticipant(DATA_LICH_KING);
            _kneeling = true;
            me->SetStandState(UNIT_STAND_STATE_KNEEL);
        });
    }

    void ResumeCombat()
    {
        _phaseInterlude = false;
        _kneeling = false;
        me->SetStandState(UNIT_STAND_STATE_STAND);
        me->RemoveUnitFlag(UNIT_FLAG_IMMUNE);
        me->ApplySpellImmune(0, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_ALL, false);
        me->SetReactState(REACT_AGGRESSIVE);
        Talk(SAY_BALARGARDE_DIE_DOGS);

        RepullNearbyPlayers();
        if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat, 0))
            AttackStart(target);

        ScheduleCombatEvents(true);
    }

    // Only players actually taking part keep the encounter alive. Anyone else in range - someone questing at
    // Jotunheim, a flyer passing over - would take threat and block the reset for good.
    bool RepullNearbyPlayers()
    {
        std::vector<Player*> participants;
        Map::PlayerList const& players = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            if (Player* player = itr->GetSource())
                if (me->IsWithinDistInMap(player, EncounterRadius) && BansheesIsTakingPart(player, me)
                    && me->CanCreatureAttack(player, true))
                    participants.push_back(player);

        if (participants.empty())
            return false;

        me->SetHomePosition(me->GetPosition());
        for (Player* player : participants)
            DoAddThreat(player, 5.0f);

        return true;
    }

    bool _interludeStarted = false;
    bool _phaseInterlude = false;
    bool _chillYelled = false;
    bool _kneeling = false;
    // The scripted scene, apart from the combat rotation and its wait on casts.
    TaskScheduler _sceneScheduler;
};

/*######
## Banshee's Revenge: npc_bansheesrevenge_safirdrang (31050) - proto-drake that carries Overthane
######*/
struct npc_bansheesrevenge_safirdrang : public BansheesParticipantAI
{
    npc_bansheesrevenge_safirdrang(Creature* creature) : BansheesParticipantAI(creature) { }

    void InitializeAI() override
    {
        // The free seat brings the spellclick flag back once Overthane has jumped off: players must not board
        me->SetUnitFlag2(UNIT_FLAG2_PREVENT_SPELL_CLICK);
        BansheesParticipantAI::InitializeAI();
    }

    // Overthane rides in as this vehicle's accessory; whichever of the two arrives last files him with the horn.
    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!apply || passenger->GetEntry() != NPC_BALARGARDE)
            return;

        passenger->m_movementInfo.transport.pos.Relocate(BalargardeSeatOffset);
        if (Vehicle* vehicle = me->GetVehicleKit())
            vehicle->RelocatePassengers();

        _balargardeGuid = passenger->GetGUID();
        RegisterBalargarde();
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        BansheesParticipantAI::SetGUID(guid, id);
        RegisterBalargarde();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START:
                if (Player* summoner = GetSummoner())
                    DoCast(summoner, SPELL_CAPTURE_GUID, true);

                scheduler.Schedule(7300ms, [this](TaskContext /*context*/)
                {
                    me->GetMotionMaster()->MoveWaypoint(PATH_SAFIRDRANG_INTRO, false);
                });
                break;
            case ACTION_SAFIRDRANG_CHILL:
                DoCastAOE(SPELL_SAFIRDRANGS_CHILL);
                break;
            case ACTION_SAFIRDRANG_DEPART:
                scheduler.CancelAll();
                me->PlayDistanceSound(SOUND_PROTO_DRAKE_ROAR);
                me->GetMotionMaster()->MoveWaypoint(PATH_SAFIRDRANG_DEPART, false);
                break;
            default:
                break;
        }
    }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId == PATH_SAFIRDRANG_INTRO)
            RunIntroDialogue();
        else if (pathId == PATH_SAFIRDRANG_DEPART)
            me->DespawnOrUnsummon();
    }

private:
    void RegisterBalargarde()
    {
        if (!_balargardeGuid || !_hornGuid)
            return;

        if (Creature* balargarde = ObjectAccessor::GetCreature(*me, _balargardeGuid))
        {
            RegisterSummon(balargarde, DATA_BALARGARDE);
            balargarde->AI()->DoAction(ACTION_START);
        }

        _balargardeGuid.Clear();
    }

    void RunIntroDialogue()
    {
        scheduler.Schedule(700ms, [this](TaskContext /*context*/)
        {
            if (Creature* balargarde = GetParticipant(DATA_BALARGARDE))
                balargarde->AI()->Talk(SAY_BALARGARDE_TO_SAFIRDRANG);
        }).Schedule(7600ms, [this](TaskContext /*context*/)
        {
            if (Creature* vardmadra = GetParticipant(DATA_VARDMADRA))
                vardmadra->AI()->Talk(SAY_VARDMADRA_CHALLENGE);
        }).Schedule(13600ms, [this](TaskContext /*context*/)
        {
            if (Creature* balargarde = GetParticipant(DATA_BALARGARDE))
                balargarde->AI()->Talk(SAY_BALARGARDE_TO_VARDMADRA_1);
        }).Schedule(20100ms, [this](TaskContext /*context*/)
        {
            if (Creature* balargarde = GetParticipant(DATA_BALARGARDE))
                balargarde->AI()->DoAction(ACTION_BALARGARDE_EXIT_VEHICLE);
        }).Schedule(25400ms, [this](TaskContext /*context*/)
        {
            me->GetMotionMaster()->MovePoint(POINT_SAFIRDRANG_ASCEND, me->GetPositionX(), me->GetPositionY(),
                me->GetPositionZ() + SafirdrangAscendHeight, FORCED_MOVEMENT_WALK);
            me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + SafirdrangAscendHeight,
                me->GetOrientation());
            StartWatching();
        });
    }

    ObjectGuid _balargardeGuid;
};

/*######
## Banshee's Revenge: npc_bansheesrevenge_elite (31030) - vrykul elite, flies up to watch the fight
######*/
struct npc_bansheesrevenge_elite : public BansheesParticipantAI
{
    npc_bansheesrevenge_elite(Creature* creature) : BansheesParticipantAI(creature) { }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_ELITE_INDEX && data >= 1 && data <= EliteCount)
            me->GetMotionMaster()->MoveWaypoint(PATH_ELITE_BASE + data, false);
    }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 /*pathId*/) override
    {
        JoinWatchers();
    }
};

/*######
## Banshee's Revenge: npc_bansheesrevenge_nightswood (31087) - the banshee unmasked, flees once Balargarde falls
######*/
struct npc_bansheesrevenge_nightswood : public BansheesParticipantAI
{
    npc_bansheesrevenge_nightswood(Creature* creature) : BansheesParticipantAI(creature) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_NIGHTSWOOD_WATCH:
                me->GetMotionMaster()->MovePoint(POINT_NIGHTSWOOD_WATCH, NightswoodWatchPos, FORCED_MOVEMENT_NONE,
                    NightswoodWatchSpeed);
                break;
            case ACTION_NIGHTSWOOD_EXIT:
                Talk(SAY_NIGHTSWOOD_EMOTE);
                scheduler.Schedule(2900ms, [this](TaskContext /*context*/)
                {
                    me->GetMotionMaster()->MoveWaypoint(PATH_LADY_NIGHTSWOOD, false);
                });
                break;
            default:
                break;
        }
    }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId == PATH_LADY_NIGHTSWOOD)
            me->DespawnOrUnsummon();
    }
};

/*######
## Banshee's Revenge: npc_bansheesrevenge_lich_king (31083) - drives the interlude and the closing scene
######*/
struct npc_bansheesrevenge_lich_king : public BansheesParticipantAI
{
    npc_bansheesrevenge_lich_king(Creature* creature) : BansheesParticipantAI(creature) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        BansheesParticipantAI::InitializeAI();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START:
                RunInterlude();
                break;
            case ACTION_LK_FINALE:
                RunFinale();
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_LK_BODY)
            RunOutro();
    }

private:
    void RunInterlude()
    {
        DoCastSelf(SPELL_ETHEREAL_TELEPORT, true);
        Talk(SAY_LK_HONOR_GUARD, 6300ms);
        Talk(SAY_LK_CONTINUE, 41950ms);
        Talk(SAY_LK_FINISH_THEM, 48450ms);

        scheduler.Schedule(950ms, [this](TaskContext /*context*/)
        {
            DoCastSelf(SPELL_ICEBOUND_VISAGE, true);
        }).Schedule(2750ms, [this](TaskContext /*context*/)
        {
            if (Creature* vardmadra = GetParticipant(DATA_VARDMADRA))
                vardmadra->AI()->DoAction(ACTION_VARDMADRA_KNEEL);

            NotifyHorn(ACTION_WATCHERS_TURN);
        }).Schedule(12800ms, [this](TaskContext /*context*/)
        {
            Talk(SAY_LK_VARDMADRA);
            me->GetMotionMaster()->MovePoint(POINT_LK_CONFRONT, LichKingConfrontPos, FORCED_MOVEMENT_WALK);
        }).Schedule(22550ms, [this](TaskContext /*context*/)
        {
            if (Creature* vardmadra = GetParticipant(DATA_VARDMADRA))
                vardmadra->AI()->Talk(SAY_VARDMADRA_MY_LORD);
        }).Schedule(25750ms, [this](TaskContext /*context*/)
        {
            FaceParticipant(DATA_VARDMADRA);
            Talk(SAY_LK_DISGUISE);
        }).Schedule(32250ms, [this](TaskContext /*context*/)
        {
            if (Creature* vardmadra = GetParticipant(DATA_VARDMADRA))
                DoCast(vardmadra, SPELL_LK_SPECIAL_2H, true);
        }).Schedule(33450ms, [this](TaskContext /*context*/)
        {
            if (Creature* vardmadra = GetParticipant(DATA_VARDMADRA))
                vardmadra->AI()->DoAction(ACTION_VARDMADRA_REVEAL);
        }).Schedule(37050ms, [this](TaskContext /*context*/)
        {
            me->HandleEmoteCommand(EMOTE_ONESHOT_LAUGH);
            me->PlayDistanceSound(SOUND_LICH_KING_LAUGH);
        }).Schedule(40350ms, [this](TaskContext /*context*/)
        {
            FaceParticipant(DATA_BALARGARDE);
        }).Schedule(45150ms, [this](TaskContext /*context*/)
        {
            if (Creature* balargarde = GetParticipant(DATA_BALARGARDE))
                balargarde->AI()->Talk(SAY_BALARGARDE_MY_LORD);
        }).Schedule(51700ms, [this](TaskContext /*context*/)
        {
            me->HandleEmoteCommand(EMOTE_ONESHOT_ROAR);
        }).Schedule(54900ms, [this](TaskContext /*context*/)
        {
            me->GetMotionMaster()->MovePoint(POINT_LK_RETURN, LichKingSpawnPos, FORCED_MOVEMENT_WALK);
        }).Schedule(59700ms, [this](TaskContext /*context*/)
        {
            if (Creature* nightswood = GetParticipant(DATA_NIGHTSWOOD))
                nightswood->AI()->DoAction(ACTION_NIGHTSWOOD_WATCH);

            if (Creature* balargarde = GetParticipant(DATA_BALARGARDE))
                balargarde->AI()->DoAction(ACTION_BALARGARDE_SALUTE);
        }).Schedule(62900ms, [this](TaskContext /*context*/)
        {
            if (Creature* balargarde = GetParticipant(DATA_BALARGARDE))
                balargarde->AI()->DoAction(ACTION_BALARGARDE_RESUME);
        });
    }

    // He walks to wherever Balargarde fell and stops short of the body.
    void RunFinale()
    {
        scheduler.CancelAll();

        Creature* corpse = GetParticipant(DATA_BALARGARDE);
        if (!corpse)
        {
            RunOutro();
            return;
        }

        Position pos = corpse->GetPosition();
        corpse->MovePosition(pos, LichKingCorpseDistance, corpse->GetRelativeAngle(me));
        me->GetMotionMaster()->MovePoint(POINT_LK_BODY, pos, FORCED_MOVEMENT_WALK);
    }

    void RunOutro()
    {
        if (Player* player = me->SelectNearestPlayer(EncounterRadius))
            me->SetFacingToObject(player);

        Talk(SAY_LK_BESTED);
        Talk(SAY_LK_FROZEN_HEART, 8050ms);
        scheduler.Schedule(16100ms, [this](TaskContext /*context*/)
        {
            DoCastSelf(SPELL_ETHEREAL_TELEPORT, true);
        }).Schedule(17800ms, [this](TaskContext /*context*/)
        {
            // The horn resets and despawns everything still standing, this creature included.
            NotifyHorn(ACTION_CLEANUP_ENCOUNTER);
        });
    }
};

// 4307 - Safirdrang's Chill: the frozen ground slows players only.
class spell_safirdrangs_chill_aura : public AuraScript
{
    PrepareAuraScript(spell_safirdrangs_chill_aura);

    bool CheckAreaTarget(Unit* target)
    {
        return target->IsPlayer();
    }

    void Register() override
    {
        DoCheckAreaTarget += AuraCheckAreaTargetFn(spell_safirdrangs_chill_aura::CheckAreaTarget);
    }
};

// 58359 - Banshee's Revenge: Summon Lady Nightswood
class spell_summon_lady_nightswood : public SpellScript
{
    PrepareSpellScript(spell_summon_lady_nightswood);

    void SetDest(SpellDestination& dest)
    {
        dest.RelocateOffset({ 0.0f, 0.0f, -NightswoodSummonDepth, 0.0f });
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_summon_lady_nightswood::SetDest, EFFECT_0,
            TARGET_DEST_CASTER);
    }
};

void AddSC_icecrown()
{
    new npc_black_knight_graveyard();
    new npc_battle_at_valhalas();
    new npc_llod_generic();
    new npc_lord_arete();
    new npc_boneguard_footman();
    new npc_tirions_gambit_tirion();
    RegisterSpellScript(spell_switch_infragreen_bomber_station);
    RegisterSpellAndAuraScriptPair(spell_charge_shield_bomber, spell_charge_shield_bomber_aura);
    RegisterSpellScript(spell_fight_fire_bomber);
    RegisterSpellScript(spell_anti_air_rocket_bomber);
    new npc_infra_green_bomber_generic();
    RegisterSpellScript(spell_onslaught_or_call_bone_gryphon);
    RegisterSpellScript(spell_deliver_gryphon);
    new npc_guardian_pavilion();
    new npc_tournament_training_dummy();
    new npc_blessed_banner();
    new npc_frostbrood_skytalon();
    RegisterSpellScript(spell_crashing_wave);
    RegisterCreatureAI(npc_plague_cauldron_target);
    RegisterCreatureAI(npc_plague_cauldron_bunny);
    RegisterCreatureAI(npc_plague_cauldron_ghoul);
    RegisterSpellScript(spell_cauldron_event_timer_aura);
    RegisterSpellScript(spell_cauldron_fluid_timer_aura);
    RegisterGameObjectAI(go_war_horn_of_jotunheim);
    RegisterCreatureAI(npc_bansheesrevenge_vardmadra);
    RegisterCreatureAI(npc_bansheesrevenge_overthane);
    RegisterCreatureAI(npc_bansheesrevenge_safirdrang);
    RegisterCreatureAI(npc_bansheesrevenge_elite);
    RegisterCreatureAI(npc_bansheesrevenge_nightswood);
    RegisterCreatureAI(npc_bansheesrevenge_lich_king);
    RegisterSpellScript(spell_safirdrangs_chill_aura);
    RegisterSpellScript(spell_summon_lady_nightswood);
}
