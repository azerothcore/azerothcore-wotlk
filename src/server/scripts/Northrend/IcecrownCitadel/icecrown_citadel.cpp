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

#include "icecrown_citadel.h"
#include "AreaDefines.h"
#include "AreaTriggerScript.h"
#include "Cell.h"
#include "CellImpl.h"
#include "CreatureScript.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "ScriptedEscortAI.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "SpellAuraEffects.h"
#include "SpellScriptLoader.h"
#include "Transport.h"

enum Texts
{
    // Highlord Tirion Fordring (at Light's Hammer)
    SAY_TIRION_INTRO_1              = 0,
    SAY_TIRION_INTRO_2              = 1,
    SAY_TIRION_INTRO_3              = 2,
    SAY_TIRION_INTRO_4              = 3,
    SAY_TIRION_INTRO_H_5            = 4,
    SAY_TIRION_INTRO_A_5            = 5,

    // The Lich King (at Light's Hammer)
    SAY_LK_INTRO_1                  = 0,
    SAY_LK_INTRO_2                  = 1,
    SAY_LK_INTRO_3                  = 2,
    SAY_LK_INTRO_4                  = 3,
    SAY_LK_INTRO_5                  = 4,

    // Highlord Bolvar Fordragon (at Light's Hammer)
    SAY_BOLVAR_INTRO_1              = 0,

    // High Overlord Saurfang (at Light's Hammer)
    SAY_SAURFANG_INTRO_1            = 15,
    SAY_SAURFANG_INTRO_2            = 16,
    SAY_SAURFANG_INTRO_3            = 17,
    SAY_SAURFANG_INTRO_4            = 18,

    // Muradin Bronzebeard (at Light's Hammer)
    SAY_MURADIN_INTRO_1             = 13,
    SAY_MURADIN_INTRO_2             = 14,
    SAY_MURADIN_INTRO_3             = 15,

    // Deathbound Ward
    SAY_TRAP_ACTIVATE               = 0,

    // Rotting Frost Giant
    EMOTE_DEATH_PLAGUE_WARNING      = 0,

    // Sister Svalna
    SAY_SVALNA_KILL_CAPTAIN         = 1, // happens when she kills a captain
    SAY_SVALNA_KILL                 = 4,
    SAY_SVALNA_CAPTAIN_DEATH        = 5, // happens when a captain resurrected by her dies
    SAY_SVALNA_DEATH                = 6,
    EMOTE_SVALNA_IMPALE             = 7,
    EMOTE_SVALNA_BROKEN_SHIELD      = 8,

    SAY_CROK_INTRO_1                = 0, // Ready your arms, my Argent Brothers. The Vrykul will protect the Frost Queen with their lives.
    SAY_ARNATH_INTRO_2              = 5, // Even dying here beats spending another day collecting reagents for that madman, Finklestein.
    SAY_CROK_INTRO_3                = 1, // Enough idle banter! Our champions have arrived - support them as we push our way through the hall!
    SAY_SVALNA_EVENT_START          = 0, // You may have once fought beside me, Crok, but now you are nothing more than a traitor. Come, your second death approaches!
    SAY_CROK_COMBAT_WP_0            = 2, // Draw them back to us, and we'll assist you.
    SAY_CROK_COMBAT_WP_1            = 3, // Quickly, push on!
    SAY_CROK_FINAL_WP               = 4, // Her reinforcements will arrive shortly, we must bring her down quickly!
    SAY_SVALNA_RESURRECT_CAPTAINS   = 2, // Foolish Crok. You brought my reinforcements with you. Arise, Argent Champions, and serve the Lich King in death!
    SAY_CROK_COMBAT_SVALNA          = 5, // I'll draw her attacks. Return our brothers to their graves, then help me bring her down!
    SAY_SVALNA_AGGRO                = 3, // Come, Scourgebane. I'll show the master which of us is truly worthy of the title of "Champion"!
    SAY_CAPTAIN_DEATH               = 0,
    SAY_CAPTAIN_RESURRECTED         = 1,
    SAY_CAPTAIN_KILL                = 2,
    SAY_CAPTAIN_SECOND_DEATH        = 3,
    SAY_CAPTAIN_SURVIVE_TALK        = 4,
    SAY_CROK_WEAKENING_GAUNTLET     = 6,
    SAY_CROK_WEAKENING_SVALNA       = 7,
    SAY_CROK_DEATH                  = 8,
};

enum Spells
{
    // Rotting Frost Giant
    SPELL_DEATH_PLAGUE              = 72879,
    SPELL_DEATH_PLAGUE_AURA         = 72865,
    SPELL_RECENTLY_INFECTED         = 72884,
    SPELL_DEATH_PLAGUE_KILL         = 72867,
    SPELL_STOMP                     = 64652,
    SPELL_ARCTIC_BREATH             = 72848,

    // Frost Freeze Trap
    SPELL_COLDFLAME_JETS            = 70460,

    // Alchemist Adrianna
    SPELL_HARVEST_BLIGHT_SPECIMEN   = 72155,
    SPELL_HARVEST_BLIGHT_SPECIMEN25 = 72162,

    // Crok Scourgebane
    SPELL_ICEBOUND_ARMOR            = 70714,
    SPELL_SCOURGE_STRIKE            = 71488,
    SPELL_DEATH_STRIKE              = 71489,

    // Sister Svalna
    SPELL_CARESS_OF_DEATH           = 70078,
    SPELL_IMPALING_SPEAR_KILL       = 70196,
    SPELL_REVIVE_CHAMPION           = 70053,
    SPELL_UNDEATH                   = 70089,
    SPELL_IMPALING_SPEAR            = 71443,
    SPELL_AETHER_SHIELD             = 71463,
    SPELL_HURL_SPEAR                = 71466,

    // Captain Arnath
    SPELL_DOMINATE_MIND             = 14515,
    SPELL_FLASH_HEAL_NORMAL         = 71595,
    SPELL_POWER_WORD_SHIELD_NORMAL  = 71548,
    SPELL_SMITE_NORMAL              = 71546,
    SPELL_FLASH_HEAL_UNDEAD         = 71782,
    SPELL_POWER_WORD_SHIELD_UNDEAD  = 71780,
    SPELL_SMITE_UNDEAD              = 71778,

    // Captain Brandon
    SPELL_CRUSADER_STRIKE           = 71549,
    SPELL_DIVINE_SHIELD             = 71550,
    SPELL_JUDGEMENT_OF_COMMAND      = 71551,
    SPELL_HAMMER_OF_BETRAYAL        = 71784,

    // Captain Grondel
    SPELL_CHARGE                    = 71553,
    SPELL_MORTAL_STRIKE             = 71552,
    SPELL_SUNDER_ARMOR              = 71554,
    SPELL_CONFLAGRATION             = 71785,

    // Captain Rupert
    SPELL_FEL_IRON_BOMB_NORMAL      = 71592,
    SPELL_MACHINE_GUN_NORMAL        = 71594,
    SPELL_ROCKET_LAUNCH_NORMAL      = 71590,
    SPELL_FEL_IRON_BOMB_UNDEAD      = 71787,
    SPELL_MACHINE_GUN_UNDEAD        = 71788,
    SPELL_ROCKET_LAUNCH_UNDEAD      = 71786,

    // Invisible Stalker (Float, Uninteractible, LargeAOI)
    SPELL_SOUL_MISSILE              = 72585,

    // Empowering Blood Orb
    SPELL_EMPOWERED_BLOOD_2         = 70232,
    SPELL_EMPOWERED_BLOOD_3         = 70304,
    SPELL_EMPOWERED_BLOOD_4         = 70320,
    SPELL_ORB_CONTROLLER_ACTIVE     = 70293,

    // Darkfallen Generic
    SPELL_BLOOD_ORB_VISUAL          = 72099,
    SPELL_SIPHON_ESSENCE            = 70299,

    // Darkfallen Blood Knight
    SPELL_VAMPIRIC_AURA             = 71736,
    SPELL_BLOOD_MIRROR              = 70450,
    SPELL_BLOOD_MIRROR_2            = 70451,
    SPELL_BLOOD_MIRROR_DAMAGE_SHARE = 70445,
    SPELL_UNHOLY_STRIKE             = 70437,

    // Darkfallen Noble
    SPELL_SHADOW_BOLT               = 72960,
    SPELL_CHAINS_OF_SHADOW          = 70645,

    // Darkfallen Archmage
    SPELL_FIREBALL                  = 70409,
    SPELL_AMPLIFY_MAGIC             = 70408,
    SPELL_BLAST_WAVE                = 70407,
    SPELL_POLYMORPH_ALLY            = 72106,
    SPELL_POLYMORPH                 = 70410,

    // Darkfallen Advisor
    SPELL_LICH_SLAP                 = 72057,
    SPELL_SHROUD_OF_SPELL_WARDING   = 72066,

    // Vampiric Fiend
    SPELL_DISEASE_CLOUD             = 41290,
    SPELL_LEECHING_ROOT             = 70671,

    // Darkfallen Tactician
    SPELL_SHADOWSTEP                = 70431,
    SPELL_BLOOD_SAP                 = 70432,

    // Nerub'ar Broodkeeper
    SPELL_DARK_MENDING              = 71020
};

// Helper defines
// Captain Arnath
#define SPELL_FLASH_HEAL        (IsUndead ? SPELL_FLASH_HEAL_UNDEAD : SPELL_FLASH_HEAL_NORMAL)
#define SPELL_POWER_WORD_SHIELD (IsUndead ? SPELL_POWER_WORD_SHIELD_UNDEAD : SPELL_POWER_WORD_SHIELD_NORMAL)
#define SPELL_SMITE             (IsUndead ? SPELL_SMITE_UNDEAD : SPELL_SMITE_NORMAL)

// Captain Rupert
#define SPELL_FEL_IRON_BOMB     (IsUndead ? SPELL_FEL_IRON_BOMB_UNDEAD : SPELL_FEL_IRON_BOMB_NORMAL)
#define SPELL_MACHINE_GUN       (IsUndead ? SPELL_MACHINE_GUN_UNDEAD : SPELL_MACHINE_GUN_NORMAL)
#define SPELL_ROCKET_LAUNCH     (IsUndead ? SPELL_ROCKET_LAUNCH_UNDEAD : SPELL_ROCKET_LAUNCH_NORMAL)

enum EventTypes
{
    // Highlord Tirion Fordring (at Light's Hammer)
    // The Lich King (at Light's Hammer)
    // Highlord Bolvar Fordragon (at Light's Hammer)
    // High Overlord Saurfang (at Light's Hammer)
    // Muradin Bronzebeard (at Light's Hammer)
    EVENT_TIRION_INTRO_2                = 1,
    EVENT_TIRION_INTRO_3                = 2,
    EVENT_TIRION_INTRO_4                = 3,
    EVENT_TIRION_INTRO_5                = 4,
    EVENT_LK_INTRO_1                    = 5,
    EVENT_TIRION_INTRO_6                = 6,
    EVENT_LK_INTRO_2                    = 7,
    EVENT_LK_INTRO_3                    = 8,
    EVENT_LK_INTRO_4                    = 9,
    EVENT_BOLVAR_INTRO_1                = 10,
    EVENT_LK_INTRO_5                    = 11,
    EVENT_SAURFANG_INTRO_1              = 12,
    EVENT_TIRION_INTRO_H_7              = 13,
    EVENT_SAURFANG_INTRO_2              = 14,
    EVENT_SAURFANG_INTRO_3              = 15,
    EVENT_SAURFANG_INTRO_4              = 16,
    EVENT_SAURFANG_RUN                  = 17,
    EVENT_MURADIN_INTRO_1               = 18,
    EVENT_MURADIN_INTRO_2               = 19,
    EVENT_MURADIN_INTRO_3               = 20,
    EVENT_TIRION_INTRO_A_7              = 21,
    EVENT_MURADIN_INTRO_4               = 22,
    EVENT_MURADIN_INTRO_5               = 23,
    EVENT_MURADIN_RUN                   = 24,

    // Rotting Frost Giant
    EVENT_DEATH_PLAGUE                  = 25,
    EVENT_STOMP                         = 26,
    EVENT_ARCTIC_BREATH                 = 27,

    // Frost Freeze Trap
    EVENT_ACTIVATE_TRAP                 = 28,

    // Crok Scourgebane
    EVENT_SCOURGE_STRIKE                = 29,
    EVENT_DEATH_STRIKE                  = 30,
    EVENT_HEALTH_CHECK                  = 31,
    EVENT_CROK_INTRO_3                  = 32,
    EVENT_START_PATHING                 = 33,

    // Sister Svalna
    EVENT_ARNATH_INTRO_2                = 34,
    EVENT_SVALNA_START                  = 35,
    EVENT_SVALNA_RESURRECT              = 36,
    EVENT_SVALNA_COMBAT                 = 37,
    EVENT_IMPALING_SPEAR                = 38,
    EVENT_AETHER_SHIELD                 = 39,

    // Captain Arnath
    EVENT_ARNATH_FLASH_HEAL             = 40,
    EVENT_ARNATH_PW_SHIELD              = 41,
    EVENT_ARNATH_SMITE                  = 42,
    EVENT_ARNATH_DOMINATE_MIND          = 43,

    // Captain Brandon
    EVENT_BRANDON_CRUSADER_STRIKE       = 44,
    EVENT_BRANDON_DIVINE_SHIELD         = 45,
    EVENT_BRANDON_JUDGEMENT_OF_COMMAND  = 46,
    EVENT_BRANDON_HAMMER_OF_BETRAYAL    = 47,

    // Captain Grondel
    EVENT_GRONDEL_CHARGE_CHECK          = 48,
    EVENT_GRONDEL_MORTAL_STRIKE         = 49,
    EVENT_GRONDEL_SUNDER_ARMOR          = 50,
    EVENT_GRONDEL_CONFLAGRATION         = 51,

    // Captain Rupert
    EVENT_RUPERT_FEL_IRON_BOMB          = 52,
    EVENT_RUPERT_MACHINE_GUN            = 53,
    EVENT_RUPERT_ROCKET_LAUNCH          = 54,

    // Invisible Stalker (Float, Uninteractible, LargeAOI)
    EVENT_SOUL_MISSILE                  = 55,
};

enum DataTypesICC
{
    DATA_DAMNED_KILLS       = 1,
    DATA_GUID
};

enum Actions
{
    // Sister Svalna
    ACTION_KILL_CAPTAIN         = 1,
    ACTION_START_GAUNTLET       = 2,
    ACTION_RESURRECT_CAPTAINS   = 3,
    ACTION_CAPTAIN_DIES         = 4,
    ACTION_RESET_EVENT          = 5,
    ACTION_SIPHON_INTERRUPTED   = 6,
    ACTION_EVADE                = 7,
    ACTION_COMBAT               = 8
};

enum EventIds
{
    EVENT_AWAKEN_WARD_1 = 22900,
    EVENT_AWAKEN_WARD_2 = 22907,
    EVENT_AWAKEN_WARD_3 = 22908,
    EVENT_AWAKEN_WARD_4 = 22909,
};

enum MovementPoints
{
    POINT_LAND  = 1,
};

enum CrimsonHallTrashGuids
{
    GUID_DARKFALLEN_ADVISOR      = 201479,
    GUID_DARKFALLEN_ARCHMAGE     = 201482,
    GUID_DARKFALLEN_BLOOD_KNIGHT = 201646,
    GUID_DARKFALLEN_NOBLE        = 201659
};

class FrostwingVrykulSearcher
{
public:
    FrostwingVrykulSearcher(Creature const* source, float range) : _source(source), _range(range) {}

    bool operator()(Unit* unit)
    {
        if (!unit->IsAlive())
            return false;

        switch (unit->GetEntry())
        {
            case NPC_YMIRJAR_BATTLE_MAIDEN:
            case NPC_YMIRJAR_DEATHBRINGER:
            case NPC_YMIRJAR_FROSTBINDER:
            case NPC_YMIRJAR_HUNTRESS:
            case NPC_YMIRJAR_WARLORD:
                break;
            default:
                return false;
        }

        if (!unit->IsWithinDist(_source, _range, false))
            return false;

        return true;
    }

private:
    Creature const* _source;
    float _range;
};

class FrostwingGauntletRespawner
{
public:
    void operator()(Creature* creature)
    {
        switch (creature->GetOriginalEntry())
        {
            case NPC_YMIRJAR_BATTLE_MAIDEN:
            case NPC_YMIRJAR_DEATHBRINGER:
            case NPC_YMIRJAR_FROSTBINDER:
            case NPC_YMIRJAR_HUNTRESS:
            case NPC_YMIRJAR_WARLORD:
                break;
            case NPC_CROK_SCOURGEBANE:
            case NPC_CAPTAIN_ARNATH:
            case NPC_CAPTAIN_BRANDON:
            case NPC_CAPTAIN_GRONDEL:
            case NPC_CAPTAIN_RUPERT:
                creature->AI()->DoAction(ACTION_RESET_EVENT);
                break;
            case NPC_SISTER_SVALNA: // she never dies or the event is over
                creature->AI()->DoAction(ACTION_RESET_EVENT);
                creature->AI()->EnterEvadeMode();
                creature->AI()->Reset();
                return;
            default:
                return;
        }

        uint32 corpseDelay = creature->GetCorpseDelay();
        uint32 respawnDelay = creature->GetRespawnDelay();
        creature->SetCorpseDelay(1);
        creature->SetRespawnDelay(2);

        if (CreatureData const* data = creature->GetCreatureData())
            creature->SetPosition(data->posX, data->posY, data->posZ, data->orientation);
        // Force the respawn timer: creatures already dead (captains speared by Svalna) keep the
        // m_respawnTime their long corpse delay set, which ForcedDespawn recomputes only when forced.
        // Under the default dynamic respawn mode RemoveCorpse keeps that stale time (it only ever
        // pushes it further out), so without the timer they would not come back for a full day.
        creature->DespawnOrUnsummon(0ms, 2s);

        creature->SetCorpseDelay(corpseDelay);
        creature->SetRespawnDelay(respawnDelay);
    }
};

class CaptainSurviveTalk : public BasicEvent
{
public:
    explicit CaptainSurviveTalk(Creature const& owner) : _owner(owner) { }

    bool Execute(uint64 /*currTime*/, uint32 /*diff*/) override
    {
        _owner.AI()->Talk(SAY_CAPTAIN_SURVIVE_TALK);
        return true;
    }

private:
    Creature const& _owner;
};

// at Light's Hammer
class npc_highlord_tirion_fordring_lh : public CreatureScript
{
public:
    npc_highlord_tirion_fordring_lh() : CreatureScript("npc_highlord_tirion_fordring_lh") { }

    struct npc_highlord_tirion_fordringAI : public ScriptedAI
    {
        npc_highlord_tirion_fordringAI(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
        {
        }

        void Reset() override
        {
            _events.Reset();
            _theLichKing.Clear();
            _bolvarFordragon.Clear();
            _factionNPC.Clear();
            _damnedKills = 0;
        }

        // IMPORTANT NOTE: This is triggered from per-GUID scripts
        // of The Damned SAI
        void SetData(uint32 type, uint32 data) override
        {
            if (type == DATA_DAMNED_KILLS && data == 1)
            {
                if (++_damnedKills == 2)
                {
                    if (Creature* theLichKing = me->FindNearestCreature(NPC_THE_LICH_KING_LH, 150.0f))
                    {
                        if (Creature* bolvarFordragon = me->FindNearestCreature(NPC_HIGHLORD_BOLVAR_FORDRAGON_LH, 150.0f))
                        {
                            if (Creature* factionNPC = me->FindNearestCreature(_instance->GetData(DATA_TEAMID_IN_INSTANCE) == TEAM_HORDE ? NPC_HIGH_OVERLORD_SAURFANG_DUMMY : NPC_MURADIN_BRONZEBEARD_DUMMY, 50.0f))
                            {
                                me->setActive(true);
                                _theLichKing = theLichKing->GetGUID();
                                theLichKing->setActive(true);
                                _bolvarFordragon = bolvarFordragon->GetGUID();
                                bolvarFordragon->setActive(true);
                                _factionNPC = factionNPC->GetGUID();
                                factionNPC->setActive(true);
                            }
                        }
                    }

                    if (!_bolvarFordragon || !_theLichKing || !_factionNPC)
                        return;

                    Talk(SAY_TIRION_INTRO_1);
                    _events.ScheduleEvent(EVENT_TIRION_INTRO_2, 4s);
                    _events.ScheduleEvent(EVENT_TIRION_INTRO_3, 14s);
                    _events.ScheduleEvent(EVENT_TIRION_INTRO_4, 18s);
                    _events.ScheduleEvent(EVENT_TIRION_INTRO_5, 31s);
                    _events.ScheduleEvent(EVENT_LK_INTRO_1, 35s);
                    _events.ScheduleEvent(EVENT_TIRION_INTRO_6, 49s);
                    _events.ScheduleEvent(EVENT_LK_INTRO_2, 58s);
                    _events.ScheduleEvent(EVENT_LK_INTRO_3, 74s);
                    _events.ScheduleEvent(EVENT_LK_INTRO_4, 86s); // sound last 21 seconds (five more)
                    _events.ScheduleEvent(EVENT_BOLVAR_INTRO_1, 107s);
                    _events.ScheduleEvent(EVENT_LK_INTRO_5, 113s);

                    if (_instance->GetData(DATA_TEAMID_IN_INSTANCE) == TEAM_HORDE)
                    {
                        _events.ScheduleEvent(EVENT_SAURFANG_INTRO_1, 125s);
                        _events.ScheduleEvent(EVENT_TIRION_INTRO_H_7, 134s);
                        _events.ScheduleEvent(EVENT_SAURFANG_INTRO_2, 144s);
                        _events.ScheduleEvent(EVENT_SAURFANG_INTRO_3, 155s);
                        _events.ScheduleEvent(EVENT_SAURFANG_INTRO_4, 167s);
                        _events.ScheduleEvent(EVENT_SAURFANG_RUN, 175s);
                    }
                    else
                    {
                        _events.ScheduleEvent(EVENT_MURADIN_INTRO_1, 125s);
                        _events.ScheduleEvent(EVENT_MURADIN_INTRO_2, 129s);
                        _events.ScheduleEvent(EVENT_MURADIN_INTRO_3, 132s);
                        _events.ScheduleEvent(EVENT_TIRION_INTRO_A_7, 141s);
                        _events.ScheduleEvent(EVENT_MURADIN_INTRO_4, 149s);
                        _events.ScheduleEvent(EVENT_MURADIN_INTRO_5, 156s);
                        _events.ScheduleEvent(EVENT_MURADIN_RUN, 162s);
                    }
                }
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (_damnedKills != 2)
                return;

            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_TIRION_INTRO_2:
                        me->HandleEmoteCommand(EMOTE_ONESHOT_EXCLAMATION);
                        break;
                    case EVENT_TIRION_INTRO_3:
                        Talk(SAY_TIRION_INTRO_2);
                        break;
                    case EVENT_TIRION_INTRO_4:
                        me->HandleEmoteCommand(EMOTE_ONESHOT_EXCLAMATION);
                        break;
                    case EVENT_TIRION_INTRO_5:
                        Talk(SAY_TIRION_INTRO_3);
                        break;
                    case EVENT_LK_INTRO_1:
                        me->HandleEmoteCommand(EMOTE_ONESHOT_POINT_NO_SHEATHE);
                        if (Creature* theLichKing = ObjectAccessor::GetCreature(*me, _theLichKing))
                            theLichKing->AI()->Talk(SAY_LK_INTRO_1);
                        break;
                    case EVENT_TIRION_INTRO_6:
                        Talk(SAY_TIRION_INTRO_4);
                        break;
                    case EVENT_LK_INTRO_2:
                        if (Creature* theLichKing = ObjectAccessor::GetCreature(*me, _theLichKing))
                            theLichKing->AI()->Talk(SAY_LK_INTRO_2);
                        break;
                    case EVENT_LK_INTRO_3:
                        if (Creature* theLichKing = ObjectAccessor::GetCreature(*me, _theLichKing))
                            theLichKing->AI()->Talk(SAY_LK_INTRO_3);
                        break;
                    case EVENT_LK_INTRO_4:
                        if (Creature* theLichKing = ObjectAccessor::GetCreature(*me, _theLichKing))
                            theLichKing->AI()->Talk(SAY_LK_INTRO_4);
                        break;
                    case EVENT_BOLVAR_INTRO_1:
                        if (Creature* bolvarFordragon = ObjectAccessor::GetCreature(*me, _bolvarFordragon))
                        {
                            bolvarFordragon->AI()->Talk(SAY_BOLVAR_INTRO_1);
                            bolvarFordragon->setActive(false);
                        }
                        break;
                    case EVENT_LK_INTRO_5:
                        if (Creature* theLichKing = ObjectAccessor::GetCreature(*me, _theLichKing))
                        {
                            theLichKing->AI()->Talk(SAY_LK_INTRO_5);
                            theLichKing->setActive(false);
                        }
                        break;
                    case EVENT_SAURFANG_INTRO_1:
                        if (Creature* saurfang = ObjectAccessor::GetCreature(*me, _factionNPC))
                            saurfang->AI()->Talk(SAY_SAURFANG_INTRO_1);
                        break;
                    case EVENT_TIRION_INTRO_H_7:
                        Talk(SAY_TIRION_INTRO_H_5);
                        break;
                    case EVENT_SAURFANG_INTRO_2:
                        if (Creature* saurfang = ObjectAccessor::GetCreature(*me, _factionNPC))
                            saurfang->AI()->Talk(SAY_SAURFANG_INTRO_2);
                        break;
                    case EVENT_SAURFANG_INTRO_3:
                        if (Creature* saurfang = ObjectAccessor::GetCreature(*me, _factionNPC))
                            saurfang->AI()->Talk(SAY_SAURFANG_INTRO_3);
                        break;
                    case EVENT_SAURFANG_INTRO_4:
                        if (Creature* saurfang = ObjectAccessor::GetCreature(*me, _factionNPC))
                            saurfang->AI()->Talk(SAY_SAURFANG_INTRO_4);
                        break;
                    case EVENT_MURADIN_RUN:
                    case EVENT_SAURFANG_RUN:
                        if (Creature* factionNPC = ObjectAccessor::GetCreature(*me, _factionNPC))
                        {
                            factionNPC->GetMotionMaster()->MoveWaypoint(factionNPC->GetSpawnId() * 10, false);
                            factionNPC->DespawnOrUnsummon(46500ms);
                            std::list<Creature*> followers;
                            factionNPC->GetCreaturesWithEntryInRange(followers, 30, _instance->GetData(DATA_TEAMID_IN_INSTANCE) == TEAM_HORDE ? NPC_KOR_KRON_GENERAL : NPC_ALLIANCE_COMMANDER);
                            for (Creature* follower : followers)
                            {
                                follower->DespawnOrUnsummon(46500ms);
                            }
                        }
                        me->setActive(false);
                        _damnedKills = 3;
                        break;
                    case EVENT_MURADIN_INTRO_1:
                        if (Creature* muradin = ObjectAccessor::GetCreature(*me, _factionNPC))
                            muradin->AI()->Talk(SAY_MURADIN_INTRO_1);
                        break;
                    case EVENT_MURADIN_INTRO_2:
                        if (Creature* muradin = ObjectAccessor::GetCreature(*me, _factionNPC))
                            muradin->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
                        break;
                    case EVENT_MURADIN_INTRO_3:
                        if (Creature* muradin = ObjectAccessor::GetCreature(*me, _factionNPC))
                            muradin->HandleEmoteCommand(EMOTE_ONESHOT_EXCLAMATION);
                        break;
                    case EVENT_TIRION_INTRO_A_7:
                        Talk(SAY_TIRION_INTRO_A_5);
                        break;
                    case EVENT_MURADIN_INTRO_4:
                        if (Creature* muradin = ObjectAccessor::GetCreature(*me, _factionNPC))
                            muradin->AI()->Talk(SAY_MURADIN_INTRO_2);
                        break;
                    case EVENT_MURADIN_INTRO_5:
                        if (Creature* muradin = ObjectAccessor::GetCreature(*me, _factionNPC))
                            muradin->AI()->Talk(SAY_MURADIN_INTRO_3);
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        EventMap _events;
        InstanceScript* const _instance;
        ObjectGuid _theLichKing;
        ObjectGuid _bolvarFordragon;
        ObjectGuid _factionNPC;
        uint16 _damnedKills;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_highlord_tirion_fordringAI>(creature);
    }
};

class npc_rotting_frost_giant : public CreatureScript
{
public:
    npc_rotting_frost_giant() : CreatureScript("npc_rotting_frost_giant") { }

    struct npc_rotting_frost_giantAI : public ScriptedAI
    {
        npc_rotting_frost_giantAI(Creature* creature) : ScriptedAI(creature)
        {
        }

        void Reset() override
        {
            _events.Reset();
            _events.ScheduleEvent(EVENT_DEATH_PLAGUE, 15s);
            _events.ScheduleEvent(EVENT_STOMP, 5s, 8s);
            _events.ScheduleEvent(EVENT_ARCTIC_BREATH, 10s, 15s);
        }

        void JustDied(Unit* /*killer*/) override
        {
            _events.Reset();
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            _events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_DEATH_PLAGUE:
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, false, -SPELL_RECENTLY_INFECTED))
                        {
                            Talk(EMOTE_DEATH_PLAGUE_WARNING, target);
                            DoCast(target, SPELL_DEATH_PLAGUE);
                        }
                        _events.ScheduleEvent(EVENT_DEATH_PLAGUE, 15s);
                        break;
                    case EVENT_STOMP:
                        DoCastVictim(SPELL_STOMP);
                        _events.ScheduleEvent(EVENT_STOMP, 15s, 18s);
                        break;
                    case EVENT_ARCTIC_BREATH:
                        DoCastVictim(SPELL_ARCTIC_BREATH);
                        _events.ScheduleEvent(EVENT_ARCTIC_BREATH, 26s, 33s);
                        break;
                    default:
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_rotting_frost_giantAI>(creature);
    }
};

class npc_frost_freeze_trap : public CreatureScript
{
public:
    npc_frost_freeze_trap() : CreatureScript("npc_frost_freeze_trap") { }

    struct npc_frost_freeze_trapAI: public NullCreatureAI
    {
        npc_frost_freeze_trapAI(Creature* creature) : NullCreatureAI(creature)
        {
            me->SetReactState(REACT_PASSIVE);
        }

        void DoAction(int32 action) override
        {
            switch (action)
            {
                case 1000:
                case 11000:
                    _events.ScheduleEvent(EVENT_ACTIVATE_TRAP, Milliseconds(action));
                    break;
                default:
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (me->IsInCombat())
                me->CombatStop(false);

            _events.Update(diff);

            if (_events.ExecuteEvent() == EVENT_ACTIVATE_TRAP)
                if (InstanceScript* instance = me->GetInstanceScript())
                    if (instance->GetData(DATA_COLDFLAME_JETS) == IN_PROGRESS)
                    {
                        DoCast(me, SPELL_COLDFLAME_JETS);
                        _events.ScheduleEvent(EVENT_ACTIVATE_TRAP, 22s);
                    }
        }

    private:
        EventMap _events;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_frost_freeze_trapAI>(creature);
    }
};

class npc_crok_scourgebane : public CreatureScript
{
public:
    npc_crok_scourgebane() : CreatureScript("npc_crok_scourgebane") { }

    struct npc_crok_scourgebaneAI : public npc_escortAI
    {
        npc_crok_scourgebaneAI(Creature* creature) : npc_escortAI(creature), _instance(creature->GetInstanceScript())
        {
            SetDespawnAtEnd(false);
            SetDespawnAtFar(false);
            _isEventDone = _instance->GetBossState(DATA_SISTER_SVALNA) == DONE;
        }

        void Reset() override
        {
            me->SetReactState(REACT_DEFENSIVE);
            _didUnderTenPercentText = false;
            _wipeCheckTimer = 1000;
            _handledWP4 = false;

            _events.Reset();
            _events.ScheduleEvent(EVENT_SCOURGE_STRIKE, 7500ms, 12s + 500ms);
            _events.ScheduleEvent(EVENT_DEATH_STRIKE, 25s, 30s);
        }

        void DoAction(int32 action) override
        {
            if (action == ACTION_START_GAUNTLET)
            {
                if (_isEventDone || me->isActiveObject() || !me->IsAlive())
                    return;

                me->setActive(true);
                me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                me->SetImmuneToAll(true);
                if (Creature* svalna = _instance->GetCreature(DATA_SISTER_SVALNA))
                    svalna->AI()->DoAction(ACTION_START_GAUNTLET);

                for (uint32 i = 0; i < 4; ++i)
                    if (Creature* crusader = _instance->GetCreature(DATA_CAPTAIN_ARNATH + i))
                        crusader->AI()->DoAction(ACTION_START_GAUNTLET);

                Talk(SAY_CROK_INTRO_1);
                _events.ScheduleEvent(EVENT_ARNATH_INTRO_2, 7s);
                _events.ScheduleEvent(EVENT_CROK_INTRO_3, 14s);
                _events.ScheduleEvent(EVENT_START_PATHING, 37s);
            }
            else if (action == ACTION_RESET_EVENT)
            {
                _isEventDone = _instance->GetBossState(DATA_SISTER_SVALNA) == DONE;
                me->setActive(false);
                _aliveTrash.clear();
                _currentWPid = 0;
                _handledWP4 = false;

                me->CombatStop();
                me->GetThreatMgr().ClearAllThreat();
            }
        }

        void SetGUID(ObjectGuid const& guid, int32 type/* = 0*/) override
        {
            if (type == ACTION_VRYKUL_DEATH)
            {
                _aliveTrash.erase(guid);
                if (_aliveTrash.empty())
                {
                    SetEscortPaused(false);
                    if (_currentWPid == 4 && !_handledWP4)
                    {
                        _handledWP4 = true;
                        Talk(SAY_CROK_FINAL_WP);
                        if (Creature* svalna = _instance->GetCreature(DATA_SISTER_SVALNA))
                            svalna->AI()->DoAction(ACTION_RESURRECT_CAPTAINS);
                    }
                }
            }
        }

        using CreatureAI::WaypointReached;
        void WaypointReached(uint32 waypointId) override
        {
            switch (waypointId)
            {
                // pause pathing until trash pack is cleared
                case 0:
                    Talk(SAY_CROK_COMBAT_WP_0);
                    if (!_aliveTrash.empty())
                        SetEscortPaused(true);
                    break;
                case 1:
                    Talk(SAY_CROK_COMBAT_WP_1);
                    if (!_aliveTrash.empty())
                        SetEscortPaused(true);
                    break;
                case 2:
                    if (!_aliveTrash.empty())
                        SetEscortPaused(true);
                    break;
                case 4:
                    if (_aliveTrash.empty() && !_handledWP4)
                    {
                        _handledWP4 = true;
                        Talk(SAY_CROK_FINAL_WP);
                        if (Creature* svalna = _instance->GetCreature(DATA_SISTER_SVALNA))
                            svalna->AI()->DoAction(ACTION_RESURRECT_CAPTAINS);
                    }
                    break;
                default:
                    break;
            }
        }

        void WaypointStart(uint32 waypointId) override
        {
            _currentWPid = waypointId;
            float minY = 0.0f;
            switch (waypointId)
            {
                case 0:
                    minY = 2600.0f;
                    break;
                case 1:
                    minY = 2550.0f;
                    if (Creature* svalna = _instance->GetCreature(DATA_SISTER_SVALNA))
                        svalna->AI()->DoAction(ACTION_KILL_CAPTAIN);

                    break;
                case 2:
                    minY = 2515.0f;
                    if (Creature* svalna = _instance->GetCreature(DATA_SISTER_SVALNA))
                        svalna->AI()->DoAction(ACTION_KILL_CAPTAIN);

                    break;
                case 4:
                    minY = 2475.0f;
                    break;
                default:
                    break;
            }

            if (minY)
            {
                // get all nearby vrykul
                std::list<Creature*> temp;
                FrostwingVrykulSearcher check(me, 150.0f);
                Acore::CreatureListSearcher<FrostwingVrykulSearcher> searcher(me, temp, check);
                Cell::VisitObjects(me, searcher, 150.0f);

                _aliveTrash.clear();
                for (std::list<Creature*>::iterator itr = temp.begin(); itr != temp.end(); ++itr)
                    if ((*itr)->GetHomePosition().GetPositionY() > minY)
                        _aliveTrash.insert((*itr)->GetGUID());
            }
        }

        void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override
        {
            if (!_wipeCheckTimer)
            {
                _wipeCheckTimer = 1000;
                Player* player = nullptr;
                Acore::AnyPlayerInObjectRangeCheck check(me, 60.0f);
                Acore::PlayerSearcher<Acore::AnyPlayerInObjectRangeCheck> searcher(me, player, check);
                Cell::VisitObjects(me, searcher, 60.0f);
                // wipe
                if (!player)
                {
                    damage *= 100;
                    if (damage >= me->GetHealth())
                    {
                        FrostwingGauntletRespawner respawner;
                        Acore::CreatureWorker<FrostwingGauntletRespawner> worker(me, respawner);
                        Cell::VisitObjects(me, worker, 333.0f);
                        return;
                    }
                }
            }

            if (HealthBelowPct(10))
            {
                if (!_didUnderTenPercentText)
                {
                    _didUnderTenPercentText = true;
                    if (me->GetVictim() && me->GetVictim()->GetEntry() == NPC_SISTER_SVALNA)
                        Talk(SAY_CROK_WEAKENING_SVALNA);
                    else
                        Talk(SAY_CROK_WEAKENING_GAUNTLET);
                }

                damage = 0;
                me->CastSpell(me, SPELL_ICEBOUND_ARMOR, true);
                _events.ScheduleEvent(EVENT_HEALTH_CHECK, 1s);
            }
        }

        void UpdateEscortAI(uint32 diff) override
        {
            if (_wipeCheckTimer <= diff)
                _wipeCheckTimer = 0;
            else
                _wipeCheckTimer -= diff;
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);

            if (!me->isActiveObject())
                return;

            UpdateVictim();

            _events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            switch (_events.ExecuteEvent())
            {
                case EVENT_ARNATH_INTRO_2:
                    if (Creature* arnath = _instance->GetCreature(DATA_CAPTAIN_ARNATH))
                        arnath->AI()->Talk(SAY_ARNATH_INTRO_2);

                    break;
                case EVENT_CROK_INTRO_3:
                    Talk(SAY_CROK_INTRO_3);
                    break;
                case EVENT_START_PATHING:
                    me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    me->SetImmuneToAll(false);
                    Start(true);
                    break;
                case EVENT_SCOURGE_STRIKE:
                    DoCastVictim(SPELL_SCOURGE_STRIKE);
                    _events.ScheduleEvent(EVENT_SCOURGE_STRIKE, 10s, 14s);
                    break;
                case EVENT_DEATH_STRIKE:
                    if (HealthBelowPct(20))
                        DoCastVictim(SPELL_DEATH_STRIKE);
                    _events.ScheduleEvent(EVENT_DEATH_STRIKE, 5s, 10s);
                    break;
                case EVENT_HEALTH_CHECK:
                    if (HealthAbovePct(25))
                    {
                        me->RemoveAurasDueToSpell(SPELL_ICEBOUND_ARMOR);
                        _didUnderTenPercentText = false;
                    }
                    else
                    {
                        Unit::DealHeal(me, me, me->CountPctFromMaxHealth(3));
                        _events.ScheduleEvent(EVENT_HEALTH_CHECK, 1s);
                    }
                    break;
                default:
                    break;
            }

            DoMeleeAttackIfReady();
        }

        bool CanAIAttack(Unit const* target) const override
        {
            // do not see targets inside Frostwing Halls when we are not there
            return (me->GetPositionY() > 2660.0f) == (target->GetPositionY() > 2660.0f);
        }

    private:
        EventMap _events;
        GuidSet _aliveTrash;
        InstanceScript* _instance;
        uint32 _currentWPid;
        uint32 _wipeCheckTimer;
        bool _handledWP4;
        bool _isEventDone;
        bool _didUnderTenPercentText;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_crok_scourgebaneAI>(creature);
    }
};

class boss_sister_svalna : public CreatureScript
{
public:
    boss_sister_svalna() : CreatureScript("boss_sister_svalna") { }

    struct boss_sister_svalnaAI : public BossAI
    {
        boss_sister_svalnaAI(Creature* creature) : BossAI(creature, DATA_SISTER_SVALNA),
            _isEventInProgress(false)
        {
        }

        void InitializeAI() override
        {
            if (!me->isDead())
                Reset();
            me->SetReactState(REACT_PASSIVE);
        }

        void Reset() override
        {
            _Reset();
            me->SetReactState(REACT_DEFENSIVE);
            _isEventInProgress = false;
        }

        void JustReachedHome() override
        {
            _JustReachedHome();
            me->SetReactState(REACT_PASSIVE);
            me->SetDisableGravity(false);
        }

        void JustDied(Unit* /*killer*/) override
        {
            _JustDied();
            Talk(SAY_SVALNA_DEATH);

            if (Creature* crok = instance->GetCreature(DATA_CROK_SCOURGEBANE)) // _isEventDone = true, setActive(false)
                crok->AI()->DoAction(ACTION_RESET_EVENT);

            Milliseconds delay = 6s;
            for (uint32 i = 0; i < 4; ++i)
                if (Creature* crusader = instance->GetCreature(DATA_CAPTAIN_ARNATH + i))
                    if (crusader->IsAlive())
                    {
                        if (crusader->GetEntry() == crusader->GetCreatureData()->id)
                        {
                            crusader->m_Events.AddEventAtOffset(new CaptainSurviveTalk(*crusader), delay);
                            delay += 6s;
                        }
                        else
                            Unit::Kill(crusader, crusader);
                    }
        }

        void JustEngagedWith(Unit* who) override
        {
            _JustEngagedWith(who);
            me->LowerPlayerDamageReq(me->GetMaxHealth());
            if (Creature* crok = instance->GetCreature(DATA_CROK_SCOURGEBANE))
            {
                crok->AI()->Talk(SAY_CROK_COMBAT_SVALNA);
                crok->AI()->AttackStart(me);
            }
            events.ScheduleEvent(EVENT_SVALNA_COMBAT, 9s);
            events.ScheduleEvent(EVENT_IMPALING_SPEAR, 15s, 20s);
        }

        void KilledUnit(Unit* victim) override
        {
            switch (victim->GetTypeId())
            {
                case TYPEID_PLAYER:
                    Talk(SAY_SVALNA_KILL);
                    break;
                /*case TYPEID_UNIT: // captains also say something on death and this causes spam
                    switch (victim->GetEntry())
                    {
                        case NPC_CAPTAIN_ARNATH:
                        case NPC_CAPTAIN_BRANDON:
                        case NPC_CAPTAIN_GRONDEL:
                        case NPC_CAPTAIN_RUPERT:
                            Talk(SAY_SVALNA_KILL_CAPTAIN);
                            break;
                        default:
                            break;
                    }
                    break;*/
                default:
                    break;
            }
        }

        void DoAction(int32 action) override
        {
            switch (action)
            {
                case ACTION_KILL_CAPTAIN:
                    if (me->IsAlive())
                        me->CastCustomSpell(SPELL_CARESS_OF_DEATH, SPELLVALUE_MAX_TARGETS, 1, me, true);
                    break;
                case ACTION_START_GAUNTLET:
                    me->setActive(true);
                    me->SetImmuneToAll(true);
                    _isEventInProgress = true;
                    events.ScheduleEvent(EVENT_SVALNA_START, 25s);
                    break;
                case ACTION_RESURRECT_CAPTAINS:
                    events.RescheduleEvent(EVENT_SVALNA_RESURRECT, 7s);
                    break;
                case ACTION_CAPTAIN_DIES:
                    Talk(SAY_SVALNA_CAPTAIN_DEATH);
                    break;
                case ACTION_RESET_EVENT:
                    me->setActive(false);
                    Reset();
                    break;
                default:
                    break;
            }
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            if (spell->Id == SPELL_HURL_SPEAR && me->HasAura(SPELL_AETHER_SHIELD))
            {
                me->RemoveAurasDueToSpell(SPELL_AETHER_SHIELD);
                Talk(EMOTE_SVALNA_BROKEN_SHIELD, caster);
            }
        }

        void JustExitedCombat() override
        {
            if (_isEventInProgress)
                return;
            CreatureAI::JustExitedCombat();
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type != EFFECT_MOTION_TYPE || id != POINT_LAND)
                return;
            _isEventInProgress = false;
            me->setActive(false);
            me->SetImmuneToAll(false);
            me->SetDisableGravity(false);
        }

        void SpellHitTarget(Unit* target, SpellInfo const* spell) override
        {
            switch (spell->Id)
            {
                case SPELL_IMPALING_SPEAR_KILL:
                    Unit::Kill(me, target);
                    break;
                case SPELL_IMPALING_SPEAR:
                    if (TempSummon* summon = target->SummonCreature(NPC_IMPALING_SPEAR, *target))
                    {
                        Talk(EMOTE_SVALNA_IMPALE, target);
                        summon->CastCustomSpell(VEHICLE_SPELL_RIDE_HARDCODED, SPELLVALUE_BASE_POINT0, 1, target, false);
                        summon->SetUnitFlag2(UNIT_FLAG2_HIDE_BODY | UNIT_FLAG2_ALLOW_ENEMY_INTERACT);
                    }
                    break;
                default:
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim() && !_isEventInProgress)
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_SVALNA_START:
                        Talk(SAY_SVALNA_EVENT_START);
                        break;
                    case EVENT_SVALNA_RESURRECT:
                        Talk(SAY_SVALNA_RESURRECT_CAPTAINS);
                        me->CastSpell(me, SPELL_REVIVE_CHAMPION, false);
                        break;
                    case EVENT_SVALNA_COMBAT:
                        me->SetReactState(REACT_DEFENSIVE);
                        Talk(SAY_SVALNA_AGGRO);
                        break;
                    case EVENT_IMPALING_SPEAR:
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, false, -SPELL_IMPALING_SPEAR))
                        {
                            DoCast(me, SPELL_AETHER_SHIELD);
                            me->AddAura(70203, me);
                            DoCast(target, SPELL_IMPALING_SPEAR);
                        }
                        events.ScheduleEvent(EVENT_IMPALING_SPEAR, 20s, 25s);
                        break;
                    default:
                        break;
                }

                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;
            }

            DoMeleeAttackIfReady();
        }

    private:
        bool _isEventInProgress;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<boss_sister_svalnaAI>(creature);
    }
};

struct npc_argent_captainAI : public ScriptedAI
{
public:
    npc_argent_captainAI(Creature* creature) : ScriptedAI(creature), instance(creature->GetInstanceScript())
    {
        FollowAngle = PET_FOLLOW_ANGLE;
        FollowDist = PET_FOLLOW_DIST;
    }

    void Reset() override
    {
        me->SetCorpseDelay(DAY); // leave corpse for a long time so svalna can resurrect
        IsUndead = (me->GetCreatureData() && me->GetCreatureData()->id != me->GetEntry());
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (IsUndead)
            Talk(SAY_CAPTAIN_SECOND_DEATH);
        else
            Talk(SAY_CAPTAIN_DEATH);

        IsUndead = false;
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_CAPTAIN_KILL);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_START_GAUNTLET)
        {
            if (Creature* crok = instance->GetCreature(DATA_CROK_SCOURGEBANE))
            {
                FollowAngle = me->GetAngle(crok) + me->GetOrientation();
                FollowDist = me->GetDistance2d(crok);
                me->GetMotionMaster()->MoveFollow(crok, FollowDist, FollowAngle, MOTION_SLOT_IDLE);
            }
        }
    }

    void JustEngagedWith(Unit* /*target*/) override
    {
        if (IsUndead)
            DoZoneInCombat();
    }

    bool CanAIAttack(Unit const* target) const override
    {
        // do not see targets inside Frostwing Halls when we are not there
        return (me->GetPositionY() > 2660.0f) == (target->GetPositionY() > 2660.0f) && (target->IsPlayer() || target->IsInCombat());
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (!_EnterEvadeMode(why))
            return;

        me->GetMotionMaster()->Clear(false);
        if (Creature* crok = instance->GetCreature(DATA_CROK_SCOURGEBANE))
        {
            // MoveFollow never clears the evade state _EnterEvadeMode sets, unlike MoveTargetedHome
            me->ClearUnitState(UNIT_STATE_EVADE);
            me->GetMotionMaster()->MoveFollow(crok, FollowDist, FollowAngle, MOTION_SLOT_IDLE);
        }
        else
            me->GetMotionMaster()->MoveTargetedHome();

        Reset();
    }

    void SpellHit(Unit* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_REVIVE_CHAMPION && !IsUndead)
        {
            me->setDeathState(DeathState::JustRespawned);
            uint32 newEntry = 0;
            switch (me->GetEntry())
            {
                case NPC_CAPTAIN_ARNATH:
                    newEntry = NPC_CAPTAIN_ARNATH_UNDEAD;
                    break;
                case NPC_CAPTAIN_BRANDON:
                    newEntry = NPC_CAPTAIN_BRANDON_UNDEAD;
                    break;
                case NPC_CAPTAIN_GRONDEL:
                    newEntry = NPC_CAPTAIN_GRONDEL_UNDEAD;
                    break;
                case NPC_CAPTAIN_RUPERT:
                    newEntry = NPC_CAPTAIN_RUPERT_UNDEAD;
                    break;
                default:
                    return;
            }

            Talk(SAY_CAPTAIN_RESURRECTED);
            me->UpdateEntry(newEntry, me->GetCreatureData());
            Reset(); // sets IsUndead from the new entry and schedules the undead-only spells
            DoCast(me, SPELL_UNDEATH, true);
            if (Player* p = me->SelectNearestPlayer(150.0f))
                AttackStart(p);
            me->SetInCombatWithZone();
        }
    }

protected:
    EventMap Events;
    InstanceScript* instance;
    float FollowAngle;
    float FollowDist;
    bool IsUndead;
};

class npc_captain_arnath : public CreatureScript
{
public:
    npc_captain_arnath() : CreatureScript("npc_captain_arnath") { }

    struct npc_captain_arnathAI : public npc_argent_captainAI
    {
        npc_captain_arnathAI(Creature* creature) : npc_argent_captainAI(creature)
        {
        }

        void Reset() override
        {
            npc_argent_captainAI::Reset();
            Events.Reset();
            Events.ScheduleEvent(EVENT_ARNATH_FLASH_HEAL, 4s, 7s);
            Events.ScheduleEvent(EVENT_ARNATH_PW_SHIELD, 8s, 14s);
            Events.ScheduleEvent(EVENT_ARNATH_SMITE, 3s, 6s);
            if (Is25ManRaid() && IsUndead)
                Events.ScheduleEvent(EVENT_ARNATH_DOMINATE_MIND, 22s, 27s);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            Events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            switch (Events.ExecuteEvent())
            {
                case EVENT_ARNATH_FLASH_HEAL:
                    if (Creature* target = FindFriendlyCreature())
                        DoCast(target, SPELL_FLASH_HEAL);
                    Events.ScheduleEvent(EVENT_ARNATH_FLASH_HEAL, 6s, 9s);
                    break;
                case EVENT_ARNATH_PW_SHIELD:
                    {
                        std::list<Creature*> targets = DoFindFriendlyMissingBuff(40.0f, SPELL_POWER_WORD_SHIELD);
                        if (!targets.empty())
                            DoCast(Acore::Containers::SelectRandomContainerElement(targets), SPELL_POWER_WORD_SHIELD);
                        Events.ScheduleEvent(EVENT_ARNATH_PW_SHIELD, 15s, 20s);
                        break;
                    }
                case EVENT_ARNATH_SMITE:
                    DoCastVictim(SPELL_SMITE);
                    Events.ScheduleEvent(EVENT_ARNATH_SMITE, 4s, 7s);
                    break;
                case EVENT_ARNATH_DOMINATE_MIND:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, false, -SPELL_DOMINATE_MIND))
                        DoCast(target, SPELL_DOMINATE_MIND);
                    Events.ScheduleEvent(EVENT_ARNATH_DOMINATE_MIND, 28s, 37s);
                    break;
                default:
                    break;
            }

            DoMeleeAttackIfReady();
        }

    private:
        Creature* FindFriendlyCreature() const
        {
            Creature* target = nullptr;
            Acore::MostHPMissingInRange u_check(me, 60.0f, 0);
            Acore::CreatureLastSearcher<Acore::MostHPMissingInRange> searcher(me, target, u_check);
            Cell::VisitObjects(me, searcher, 60.0f);
            return target;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_captain_arnathAI>(creature);
    }
};

class npc_captain_brandon : public CreatureScript
{
public:
    npc_captain_brandon() : CreatureScript("npc_captain_brandon") { }

    struct npc_captain_brandonAI : public npc_argent_captainAI
    {
        npc_captain_brandonAI(Creature* creature) : npc_argent_captainAI(creature)
        {
        }

        void Reset() override
        {
            npc_argent_captainAI::Reset();
            Events.Reset();
            Events.ScheduleEvent(EVENT_BRANDON_CRUSADER_STRIKE, 6s, 10s);
            Events.ScheduleEvent(EVENT_BRANDON_DIVINE_SHIELD, 500ms);
            Events.ScheduleEvent(EVENT_BRANDON_JUDGEMENT_OF_COMMAND, 8s, 13s);
            if (IsUndead)
                Events.ScheduleEvent(EVENT_BRANDON_HAMMER_OF_BETRAYAL, 25s, 30s);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            Events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = Events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_BRANDON_CRUSADER_STRIKE:
                        DoCastVictim(SPELL_CRUSADER_STRIKE);
                        Events.ScheduleEvent(EVENT_BRANDON_CRUSADER_STRIKE, 6s, 12s);
                        break;
                    case EVENT_BRANDON_DIVINE_SHIELD:
                        if (HealthBelowPct(20))
                            DoCast(me, SPELL_DIVINE_SHIELD);
                        Events.ScheduleEvent(EVENT_BRANDON_DIVINE_SHIELD, 500ms);
                        break;
                    case EVENT_BRANDON_JUDGEMENT_OF_COMMAND:
                        DoCastVictim(SPELL_JUDGEMENT_OF_COMMAND);
                        Events.ScheduleEvent(EVENT_BRANDON_JUDGEMENT_OF_COMMAND, 8s, 13s);
                        break;
                    case EVENT_BRANDON_HAMMER_OF_BETRAYAL:
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, false))
                            DoCast(target, SPELL_HAMMER_OF_BETRAYAL);
                        Events.ScheduleEvent(EVENT_BRANDON_HAMMER_OF_BETRAYAL, 45s, 60s);
                        break;
                    default:
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_captain_brandonAI>(creature);
    }
};

class npc_captain_grondel : public CreatureScript
{
public:
    npc_captain_grondel() : CreatureScript("npc_captain_grondel") { }

    struct npc_captain_grondelAI : public npc_argent_captainAI
    {
        npc_captain_grondelAI(Creature* creature) : npc_argent_captainAI(creature)
        {
        }

        void Reset() override
        {
            npc_argent_captainAI::Reset();
            Events.Reset();
            Events.ScheduleEvent(EVENT_GRONDEL_CHARGE_CHECK, 500ms);
            Events.ScheduleEvent(EVENT_GRONDEL_MORTAL_STRIKE, 8s, 14s);
            Events.ScheduleEvent(EVENT_GRONDEL_SUNDER_ARMOR, 3s, 12s);
            if (IsUndead)
                Events.ScheduleEvent(EVENT_GRONDEL_CONFLAGRATION, 12s, 17s);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            Events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = Events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_GRONDEL_CHARGE_CHECK:
                        DoCastVictim(SPELL_CHARGE);
                        Events.ScheduleEvent(EVENT_GRONDEL_CHARGE_CHECK, 500ms);
                        break;
                    case EVENT_GRONDEL_MORTAL_STRIKE:
                        DoCastVictim(SPELL_MORTAL_STRIKE);
                        Events.ScheduleEvent(EVENT_GRONDEL_MORTAL_STRIKE, 10s, 15s);
                        break;
                    case EVENT_GRONDEL_SUNDER_ARMOR:
                        DoCastVictim(SPELL_SUNDER_ARMOR);
                        Events.ScheduleEvent(EVENT_GRONDEL_SUNDER_ARMOR, 5s, 17s);
                        break;
                    case EVENT_GRONDEL_CONFLAGRATION:
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                            DoCast(target, SPELL_CONFLAGRATION);
                        Events.ScheduleEvent(EVENT_GRONDEL_CONFLAGRATION, 10s, 15s);
                        break;
                    default:
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_captain_grondelAI>(creature);
    }
};

class npc_captain_rupert : public CreatureScript
{
public:
    npc_captain_rupert() : CreatureScript("npc_captain_rupert") { }

    struct npc_captain_rupertAI : public npc_argent_captainAI
    {
        npc_captain_rupertAI(Creature* creature) : npc_argent_captainAI(creature)
        {
        }

        void Reset() override
        {
            npc_argent_captainAI::Reset();
            Events.Reset();
            Events.ScheduleEvent(EVENT_RUPERT_FEL_IRON_BOMB, 15s, 20s);
            Events.ScheduleEvent(EVENT_RUPERT_MACHINE_GUN, 25s, 30s);
            Events.ScheduleEvent(EVENT_RUPERT_ROCKET_LAUNCH, 10s, 15s);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            Events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = Events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_RUPERT_FEL_IRON_BOMB:
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0))
                            DoCast(target, SPELL_FEL_IRON_BOMB);
                        Events.ScheduleEvent(EVENT_RUPERT_FEL_IRON_BOMB, 15s, 20s);
                        break;
                    case EVENT_RUPERT_MACHINE_GUN:
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, false, false))
                            DoCast(target, SPELL_MACHINE_GUN);
                        Events.ScheduleEvent(EVENT_RUPERT_MACHINE_GUN, 25s, 30s);
                        break;
                    case EVENT_RUPERT_ROCKET_LAUNCH:
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, false, false))
                            DoCast(target, SPELL_ROCKET_LAUNCH);
                        Events.ScheduleEvent(EVENT_RUPERT_ROCKET_LAUNCH, 10s, 15s);
                        break;
                    default:
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_captain_rupertAI>(creature);
    }
};

enum FrostwingVrykl
{
    SPELL_SPIRIT_STREAM                 = 69929,

    NPC_INVISIBLE_STALKER_3_0           = 38310
};

class npc_frostwing_vrykul : public CreatureScript
{
public:
    npc_frostwing_vrykul() : CreatureScript("npc_frostwing_vrykul") { }

    struct npc_frostwing_vrykulAI : public ScriptedAI
    {
        npc_frostwing_vrykulAI(Creature* creature) : ScriptedAI(creature), summons(me)
        {
            if (me->GetEntry() == NPC_YMIRJAR_DEATHBRINGER || me->GetEntry() == NPC_YMIRJAR_FROSTBINDER || me->GetEntry() == NPC_YMIRJAR_HUNTRESS)
                isRanged = true;
            else
                isRanged = false;
        }

        EventMap events;
        EventMap events2;
        SummonList summons;
        bool isRanged;

        void AttackStart(Unit* victim) override
        {
            if (me->GetEntry() == NPC_YMIRJAR_FROSTBINDER)
                ScriptedAI::AttackStartNoMove(victim);
            else if (isRanged)
                ScriptedAI::AttackStartCaster(victim, 16.0f);
            else
                ScriptedAI::AttackStart(victim);
        }

        void JustEngagedWith(Unit* /*who*/) override
        {
            me->InterruptNonMeleeSpells(false);
            me->CallForHelp(8.5f);
            if (me->GetEntry() == NPC_YMIRJAR_FROSTBINDER)
                me->SetHover(true);
        }

        void JustSummoned(Creature* summon) override
        {
            summons.Summon(summon);
        }

        void Reset() override
        {
            summons.DespawnAll();
            events.Reset();
            events2.Reset();
            switch (me->GetEntry())
            {
                case NPC_YMIRJAR_HUNTRESS:
                    events.ScheduleEvent(1, 10s, 15s); // Ice Trap
                    events.ScheduleEvent(2, 8s, 12s); // Rapid Shot
                    events.ScheduleEvent(3, 6s, 10s); // Volley
                    if (me->GetMap()->Is25ManRaid())
                        events.ScheduleEvent(4, 5s); // Summon Warhawk
                    break;
                case NPC_YMIRJAR_WARLORD:
                    events.ScheduleEvent(11, 6s); // Whirlwind
                    break;
                case NPC_YMIRJAR_BATTLE_MAIDEN:
                    events.ScheduleEvent(21, 3s); // Barbaric Strike
                    events.ScheduleEvent(22, 8s, 12s); // Adrenaline Rush
                    break;
                case NPC_YMIRJAR_FROSTBINDER:
                    events.ScheduleEvent(31, 0ms); // Arctic Chill
                    events.ScheduleEvent(32, 15s, 25s); // Frozen Orb
                    events.ScheduleEvent(33, 15s, 30s); // Twisted Winds
                    events2.ScheduleEvent(100, 0ms); // Spirit Stream
                    me->SetHover(false);
                    break;
                case NPC_YMIRJAR_DEATHBRINGER:
                    events.ScheduleEvent(41, 2500ms); // Empowered Shadow Bolt
                    events.ScheduleEvent(42, 5s); // Summon Undead
                    events2.ScheduleEvent(100, 0ms); // Spirit Stream
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (!me->IsInCombat())
            {
                events2.Update(diff);
                switch (events2.ExecuteEvent())
                {
                    case 100:
                        if (Creature* stalker = me->FindNearestCreature(NPC_INVISIBLE_STALKER_3_0, 50.0f))
                            me->CastSpell(stalker, SPELL_SPIRIT_STREAM, false);
                        events2.ScheduleEvent(100, 33s);
                        break;
                }
            }

            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING) || me->HasFearAura() || me->isFrozen() || me->HasUnitState(UNIT_STATE_STUNNED) || me->HasUnitState(UNIT_STATE_CONFUSED) || ((me->GetEntry() == NPC_YMIRJAR_DEATHBRINGER || me->GetEntry() == NPC_YMIRJAR_FROSTBINDER) && me->HasUnitFlag(UNIT_FLAG_SILENCED)))
                return;

            switch (events.ExecuteEvent())
            {
                case 0:
                    break;
                case 1: // Ice Trap
                    me->CastSpell((Unit*)nullptr, 71249, false);
                    events.Repeat(35s, 40s);
                    break;
                case 2: // Rapid Shot
                    me->CastSpell(me->GetVictim(), 71251, false);
                    events.Repeat(25s, 30s);
                    break;
                case 3: // Volley
                    {
                        Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 35.0f, true);
                        if (target && me->GetDistance(target) > 10.0f)
                        {
                            me->CastSpell(target, 71252, false);
                            events.Repeat(25s, 35s);
                        }
                        else
                            events.Repeat(2500ms);
                    }
                    break;
                case 4: // Summon Warhawk
                    me->CastSpell(me, 71705, false);
                    break;
                case 11: // Whirlwind
                    me->CastSpell(me->GetVictim(), 41056, false);
                    events.Repeat(6s);
                    break;
                case 21: // Barbaric Strike
                    me->CastSpell(me->GetVictim(), 71257, false);
                    events.Repeat(3s);
                    break;
                case 22: // Adrenaline Rush
                    me->CastSpell(me, 71258, false);
                    events.Repeat(15s, 25s);
                    break;
                case 31: // Arctic Chill
                    me->CastSpell(me, 71270, true);
                    break;
                case 32: // Frozen Orb
                    if (Unit* target = SelectTarget(SelectTargetMethod::MinDistance, 0, 30.0f, true))
                        me->CastSpell(target, 71274, false);
                    events.Repeat(40s, 50s);
                    break;
                case 33: // Twisted Winds
                    me->CastSpell((Unit*)nullptr, 71306, false);
                    events.Repeat(35s, 50s);
                    break;
                case 41: // Empowered Shadow Bolt
                    me->CastSpell(me->GetVictim(), 69528, false);
                    events.Repeat(2500ms);
                    break;
                case 42: // Summon Undead
                    me->CastSpell(me->GetVictim(), 69516, false);
                    events.Repeat(45s);
                    break;
                default:
                    break;
            }

            if (me->GetEntry() == NPC_YMIRJAR_HUNTRESS && me->GetVictim() && me->GetDistance(me->GetVictim()) > 5.0f)
                DoSpellAttackIfReady(71253); // Shoot
            else
                DoMeleeAttackIfReady();
        }

        void SpellHitTarget(Unit* c, SpellInfo const* spell) override
        {
            if (spell->Id == 71306 && c->IsCreature()) // Twisted Winds
            {
                Position myPos = me->GetPosition();
                me->NearTeleportTo(c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(), c->GetOrientation());
                c->NearTeleportTo(myPos.GetPositionX(), myPos.GetPositionY(), myPos.GetPositionZ(), myPos.GetOrientation());

                // Store threat values before reset
                std::vector<std::pair<Unit*, float>> myThreats;
                std::vector<std::pair<Unit*, float>> targetThreats;

                for (ThreatReference const* ref : me->GetThreatMgr().GetUnsortedThreatList())
                    if (Unit* victim = ref->GetVictim())
                        myThreats.push_back({victim, ref->GetThreat()});

                for (ThreatReference const* ref : c->GetThreatMgr().GetUnsortedThreatList())
                    if (Unit* victim = ref->GetVictim())
                        targetThreats.push_back({victim, ref->GetThreat()});

                DoResetThreatList();
                for (auto const& pair : targetThreats)
                    me->GetThreatMgr().AddThreat(pair.first, pair.second);

                c->GetThreatMgr().ResetAllThreat();
                for (auto const& pair : myThreats)
                    c->GetThreatMgr().AddThreat(pair.first, pair.second);
            }
        }

        bool CanAIAttack(Unit const* target) const override
        {
            // do not see targets inside Frostwing Halls when we are not there
            return (me->GetPositionY() > 2660.0f) == (target->GetPositionY() > 2660.0f);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_frostwing_vrykulAI>(creature);
    }
};

class npc_impaling_spear : public CreatureScript
{
public:
    npc_impaling_spear() : CreatureScript("npc_impaling_spear") { }

    struct npc_impaling_spearAI : public NullCreatureAI
    {
        npc_impaling_spearAI(Creature* creature) : NullCreatureAI(creature)
        {
        }

        void Reset() override
        {
            me->SetReactState(REACT_PASSIVE);
            _vehicleCheckTimer = 500;
        }

        void UpdateAI(uint32 diff) override
        {
            if (_vehicleCheckTimer <= diff)
            {
                _vehicleCheckTimer = 500;
                if (!me->GetVehicle())
                    me->DespawnOrUnsummon(100ms);
            }
            else
                _vehicleCheckTimer -= diff;
        }

        uint32 _vehicleCheckTimer;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_impaling_spearAI>(creature);
    }
};

class npc_alchemist_adrianna : public CreatureScript
{
public:
    npc_alchemist_adrianna() : CreatureScript("npc_alchemist_adrianna") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (InstanceScript* instance = creature->GetInstanceScript())
            if (instance->GetBossState(DATA_ROTFACE) == DONE && instance->GetBossState(DATA_FESTERGUT) == DONE && !creature->FindCurrentSpellBySpellId(SPELL_HARVEST_BLIGHT_SPECIMEN) && !creature->FindCurrentSpellBySpellId(SPELL_HARVEST_BLIGHT_SPECIMEN25))
                if (player->HasAllAuras(SPELL_ORANGE_BLIGHT_RESIDUE, SPELL_GREEN_BLIGHT_RESIDUE))
                    creature->CastSpell(creature, SPELL_HARVEST_BLIGHT_SPECIMEN, false);
        return false;
    }
};

class npc_arthas_teleport_visual : public CreatureScript
{
public:
    npc_arthas_teleport_visual() : CreatureScript("npc_arthas_teleport_visual") { }

    struct npc_arthas_teleport_visualAI : public NullCreatureAI
    {
        npc_arthas_teleport_visualAI(Creature* creature) : NullCreatureAI(creature), _instance(creature->GetInstanceScript())
        {
        }

        void Reset() override
        {
            _events.Reset();
            if (_instance->GetBossState(DATA_PROFESSOR_PUTRICIDE) == DONE &&
                    _instance->GetBossState(DATA_BLOOD_QUEEN_LANA_THEL) == DONE &&
                    _instance->GetBossState(DATA_SINDRAGOSA) == DONE)
                _events.ScheduleEvent(EVENT_SOUL_MISSILE, 1s, 6s);
        }

        void UpdateAI(uint32 diff) override
        {
            if (_events.Empty())
                return;

            _events.Update(diff);

            if (_events.ExecuteEvent() == EVENT_SOUL_MISSILE)
            {
                DoCastAOE(SPELL_SOUL_MISSILE);
                _events.ScheduleEvent(EVENT_SOUL_MISSILE, 5s, 7s);
            }
        }

    private:
        InstanceScript* _instance;
        EventMap _events;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        // Distance from the center of the spire
        if (creature->GetExactDist2d(4357.052f, 2769.421f) < 100.0f && creature->GetHomePosition().GetPositionZ() < 315.0f)
            return GetIcecrownCitadelAI<npc_arthas_teleport_visualAI>(creature);

        // Default to no script
        return nullptr;
    }
};

// 10.0f was not a distance problem: GetDistance subtracts both combat reaches,
// so all four entrance darkfallen are 6.58 to 9.26 yd effective. The advisor
// (spawn 201479) was lost to cell granularity - Cell::VisitObjects falls back to
// the standing cell alone when the area collapses to one, and radius 10 leaves
// only cell (188, 214) while 201479 sits in (187, 214). 15.0f spans both.
// Do not raise it: the nearest non-pack creature is 18.76 yd after reaches, and
// the pack one floor up is 7.7 to 8.8 yd out in 2D, excluded only because
// GetDistance is 3D.
float const ORB_CONTROLLER_MINION_RANGE = 15.0f;

// Every darkfallen entry carried SMART_ACTION_CALL_FOR_HELP with param1 = 19.
float const CALL_FOR_HELP_RADIUS = 19.0f;

class ICCOrbControllerMinionSearch
{
public:
    ICCOrbControllerMinionSearch(Unit* owner, bool checkCasting, float range = 10.0f) : _owner(owner), _checkCasting(checkCasting), _range(range) {}

    bool operator()(Creature* target) const
    {
        if (!target->IsAlive() || (_checkCasting && target->HasUnitState(UNIT_STATE_CASTING)) || target->GetWaypointPath() || _owner->GetDistance(target) > _range)
            return false;

        switch (target->GetEntry())
        {
        case NPC_DARKFALLEN_BLOOD_KNIGHT:
        case NPC_DARKFALLEN_NOBLE:
        case NPC_DARKFALLEN_ARCHMAGE:
        case NPC_DARKFALLEN_ADVISOR:
        case NPC_DARKFALLEN_TACTICIAN:
            return true;
        default:
            return false;
        }
    }

private:
    // Need check to not use polymorph in a casting creature
    Unit* _owner;
    bool _checkCasting;
    float _range;
};

std::vector<uint32> DarkFallensEmotes =
{
    EMOTE_ONESHOT_TALK,
    EMOTE_ONESHOT_EXCLAMATION,
    EMOTE_ONESHOT_QUESTION,
    EMOTE_ONESHOT_LAUGH,
    EMOTE_ONESHOT_YES,
    EMOTE_ONESHOT_NO
};

// 38463 - Empowering Orb Visual Stalker
struct npc_icc_orb_controller : public ScriptedAI
{
    npc_icc_orb_controller(Creature* creature) : ScriptedAI(creature), _isInCombat(false), _isLongRepeat(false) {}

    void Reset() override
    {
        _scheduler.Schedule(1s, [this](TaskContext /*initialize*/)
            {
                std::vector<Creature*> creatures;
                ICCOrbControllerMinionSearch check(me, false, ORB_CONTROLLER_MINION_RANGE);
                Acore::CreatureListSearcher<ICCOrbControllerMinionSearch> searcher(me, creatures, check);
                Cell::VisitObjects(me, searcher, ORB_CONTROLLER_MINION_RANGE);

                if (creatures.empty())
                    return;

                for (Creature* creature : creatures)
                {
                    creature->AI()->SetGUID(me->GetGUID(), DATA_GUID);
                    _minionGuids.push_back(creature->GetGUID());
                }

                ScheduleVisualChannel(false);
            });
    }

    void ScheduleVisualChannel(bool evading)
    {
        _scheduler.Schedule(evading ? 5s : 1s, [this](TaskContext visual)
            {
                if (_minionGuids.empty())
                    return;

                ObjectGuid mGuid = Acore::Containers::SelectRandomContainerElement(_minionGuids);
                if (Unit* minion = ObjectAccessor::GetUnit(*me, mGuid))
                    minion->CastSpell(nullptr, SPELL_BLOOD_ORB_VISUAL);

                visual.Repeat(_isLongRepeat ? 21s : 3s);
                _isLongRepeat = !_isLongRepeat;
            });
    }

    void UpdateValidGuids()
    {
        for (GuidVector::iterator itr = _minionGuids.begin(); itr != _minionGuids.end();)
        {
            if (Unit* minion = ObjectAccessor::GetUnit(*me, (*itr)))
            {
                if (!minion->IsAlive())
                {
                    itr = _minionGuids.erase(itr);
                    continue;
                }

                ++itr;
            }
            // Is not in world anymore
            else
                itr = _minionGuids.erase(itr);
        }
    }

    void SpellHit(Unit* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_ORB_CONTROLLER_ACTIVE)
            if (GameObject* orb = me->FindNearestGameObject(GO_EMPOWERING_BLOOD_ORB, 5.0f))
                orb->AI()->SetGUID(caster->GetGUID(), DATA_GUID);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != ACTION_COMBAT || _isInCombat)
            return;

        Creature* darkfallen = ObjectAccessor::GetCreature(*me, guid);
        if (!darkfallen)
            return;

        _isInCombat = true;
        _scheduler.CancelAll();
        if (_minionGuids.empty())
            return;

        // CreatureAI::DoZoneInCombat() replaces "me" with the creature passed in,
        // so calling it with the puller only re-engaged the puller and left the
        // rest of the pack out of combat. Assist on its target instead, the same
        // way CallOfHelpCreatureInRangeDo does.
        Unit* target = darkfallen->GetVictim();
        if (!target)
            target = darkfallen->GetThreatMgr().GetAnyTarget();

        if (target)
        {
            for (ObjectGuid minionGuid : _minionGuids)
                if (Creature* minion = ObjectAccessor::GetCreature(*me, minionGuid))
                    if (minion->IsAIEnabled && !minion->IsInCombat())
                        minion->EngageWithTarget(target);
        }

        if (Unit* minion = ObjectAccessor::GetUnit(*me, Acore::Containers::SelectRandomContainerElement(_minionGuids)))
            minion->CastSpell(nullptr, SPELL_SIPHON_ESSENCE);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_EVADE && _isInCombat)
        {
            _isInCombat = false;
            UpdateValidGuids();
            ScheduleVisualChannel(true);
            if (GameObject* orb = me->FindNearestGameObject(GO_EMPOWERING_BLOOD_ORB, 5.0f))
                orb->SetGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (_isInCombat)
        {
            UpdateValidGuids();
            if (_minionGuids.empty())
                DoAction(ACTION_EVADE);
        }
    }

private:
    TaskScheduler _scheduler;
    GuidVector _minionGuids;
    bool _isInCombat;
    bool _isLongRepeat;
};

struct DarkFallenAI : public ScriptedAI
{
    DarkFallenAI(Creature* creature) : ScriptedAI(creature), IsDoingEmotes(true), AttackSpellId(0) {}

    virtual void ScheduleSpells() = 0;

    void Reset() override
    {
        IsDoingEmotes = me->GetWaypointPath() ? false : true;
        Scheduler.CancelAll();
        Scheduler.SetValidator([this]
            {
                return !me->HasUnitState(UNIT_STATE_CASTING);
            })
            .Schedule(1s, 10s, [this](TaskContext emote)
                {
                    if (!IsDoingEmotes)
                        return;

                    if (roll_chance_i(20))
                    {
                        std::vector<Creature*> creatures;
                        ICCOrbControllerMinionSearch check(me, true);
                        Acore::CreatureListSearcher<ICCOrbControllerMinionSearch> searcher(me, creatures, check);
                        Cell::VisitObjects(me, searcher, 10.0f);
                        if (!creatures.empty())
                        {
                            Creature* friendly = Acore::Containers::SelectRandomContainerElement(creatures);
                            DoCast(friendly, SPELL_POLYMORPH_ALLY);
                        }
                    }
                    Scheduler.Schedule(1s, [this](TaskContext /*emote*/)
                        {
                            me->HandleEmoteCommand(Acore::Containers::SelectRandomContainerElement(DarkFallensEmotes));
                        });
                    emote.Repeat(15s, 30s);
                });
    }

    void JustDied(Unit* /*killer*/) override
    {
        switch (me->GetSpawnId())
        {
        case GUID_DARKFALLEN_ADVISOR:
        case GUID_DARKFALLEN_ARCHMAGE:
        case GUID_DARKFALLEN_BLOOD_KNIGHT:
        case GUID_DARKFALLEN_NOBLE:
            if (InstanceScript* instance = me->GetInstanceScript())
                instance->SetData(DATA_BPC_TRASH_DIED, 1);
            break;
        default:
            break;
        }
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        IsDoingEmotes = false;
        Scheduler.CancelAll();
        ScheduleSpells();

        if (Unit* trigger = ObjectAccessor::GetUnit(*me, TriggerGuid))
            trigger->GetAI()->SetGUID(me->GetGUID(), ACTION_COMBAT);

        me->CallForHelp(CALL_FOR_HELP_RADIUS);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_SIPHON_INTERRUPTED)
            if (GameObject* orb = me->FindNearestGameObject(GO_EMPOWERING_BLOOD_ORB, 10.0f))
                orb->RemoveGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == DATA_GUID)
            TriggerGuid = guid;
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        ScriptedAI::EnterEvadeMode(why);
        if (Unit* trigger = ObjectAccessor::GetUnit(*me, TriggerGuid))
            trigger->GetAI()->DoAction(ACTION_EVADE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !IsDoingEmotes)
            return;

        Scheduler.Update(diff);

        if (AttackSpellId)
            DoSpellAttackIfReady(AttackSpellId);
        else
            DoMeleeAttackIfReady();
    }

protected:
    TaskScheduler Scheduler;
    ObjectGuid TriggerGuid;
    bool IsDoingEmotes;
    uint32 AttackSpellId;
};

struct npc_darkfallen_blood_knight : public DarkFallenAI
{
    npc_darkfallen_blood_knight(Creature* creature) : DarkFallenAI(creature) {}

    void ScheduleSpells() override
    {
        Scheduler.Schedule(500ms, [this](TaskContext /*context*/)
            {
                DoCastSelf(SPELL_VAMPIRIC_AURA);
            })
            .Schedule(8s, [this](TaskContext unholyStrike)
                {
                    DoCastVictim(SPELL_UNHOLY_STRIKE);
                    unholyStrike.Repeat(8s, 9s);
                })
            .Schedule(6s, [this](TaskContext bloodMirror)
                {
                    DoCastSelf(SPELL_BLOOD_MIRROR);
                    bloodMirror.Repeat(34s);
                });
    }
};

struct npc_darkfallen_noble : public DarkFallenAI
{
    npc_darkfallen_noble(Creature* creature) : DarkFallenAI(creature) {}

    void ScheduleSpells() override
    {
        AttackSpellId = SPELL_SHADOW_BOLT;
        Scheduler.Schedule(500ms, [this](TaskContext /*context*/)
            {
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, false, -SPELL_CHAINS_OF_SHADOW))
                    DoCast(target, SPELL_CHAINS_OF_SHADOW);
            })
            .Schedule(11s, [this](TaskContext summonVampiric)
                {
                    // Vampiric should be summoned by 70647 but i have no idea what is miscB of summon effect
                    if (Unit* target = me->GetVictim())
                        if (Creature* vampiric = me->SummonCreature(NPC_VAMPIRIC_FIEND, target->GetPosition(), TEMPSUMMON_CORPSE_DESPAWN))
                            vampiric->AI()->AttackStart(target);

                    summonVampiric.Repeat(30s);
                });
    }
};

struct npc_vampiric_fiend : public ScriptedAI
{
    npc_vampiric_fiend(Creature* creature) : ScriptedAI(creature) {}

    void JustEngagedWith(Unit* /*who*/) override
    {
        DoCastSelf(SPELL_DISEASE_CLOUD);
        _scheduler.Schedule(9s, [this](TaskContext /*leechingRoot*/)
            {
                DoCastVictim(SPELL_LEECHING_ROOT);
            })
            .Schedule(38s, [this](TaskContext /*leechingRoot*/)
                {
                    me->DespawnOrUnsummon();
                });
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _scheduler.CancelAll();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _scheduler.Update(diff);

        DoMeleeAttackIfReady();
    }

private:
    TaskScheduler _scheduler;
};

// 37664 - Darkfallen Archmage
struct npc_darkfallen_archmage : public DarkFallenAI
{
    npc_darkfallen_archmage(Creature* creature) : DarkFallenAI(creature) {}

    void ScheduleSpells() override
    {
        AttackSpellId = SPELL_FIREBALL;
        Scheduler.Schedule(1s, [this](TaskContext amplifyMagic)
            {
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0))
                    DoCast(target, SPELL_AMPLIFY_MAGIC);

                amplifyMagic.Repeat(15s, 24s);
            })
            .Schedule(10s, [this](TaskContext blastWave)
                {
                    DoCastSelf(SPELL_BLAST_WAVE);
                    blastWave.Repeat(25s, 30s);
                })
            .Schedule(17s, [this](TaskContext polymorph)
                {
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, false, -SPELL_POLYMORPH))
                        DoCast(target, SPELL_POLYMORPH);

                    polymorph.Repeat(25s, 35s);
                });
    }
};

// 37571 - Darkfallen Advisor
struct npc_darkfallen_advisor : public DarkFallenAI
{
    npc_darkfallen_advisor(Creature* creature) : DarkFallenAI(creature) {}

    void ScheduleSpells() override
    {
        Scheduler.Schedule(8s, [this](TaskContext lichSlap)
            {
                DoCastVictim(SPELL_LICH_SLAP);
                lichSlap.Repeat(12s);
            })
            .Schedule(50s, [this](TaskContext immunity)
                {
                    if (Unit* target = DoSelectLowestHpFriendly(40.0f))
                        DoCast(target, SPELL_SHROUD_OF_SPELL_WARDING);

                    immunity.Repeat(20s, 25s);
                });
    }
};

// 37666 - Darkfallen Tactician
struct npc_darkfallen_tactician : public DarkFallenAI
{
    npc_darkfallen_tactician(Creature* creature) : DarkFallenAI(creature) {}

    void ScheduleSpells() override
    {
        Scheduler.Schedule(8s, [this](TaskContext unholyStrike)
            {
                DoCastVictim(SPELL_UNHOLY_STRIKE);
                unholyStrike.Repeat(8s, 11s);
            })
            .Schedule(10s, [this](TaskContext shadowStep)
                {
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, false))
                    {
                        DoCast(target, SPELL_SHADOWSTEP);
                        DoCast(target, SPELL_BLOOD_SAP);
                    }
                    shadowStep.Repeat(20s);
                });
    }
};

// 201741 - Empowering Blood Orb
struct go_empowering_blood_orb : public GameObjectAI
{
    go_empowering_blood_orb(GameObject* go) : GameObjectAI(go) {}

    void Reset() override
    {
        if (Creature* trigger = ObjectAccessor::GetCreature(*me, _triggerGuid))
            trigger->DespawnOrUnsummon();

        if (Creature* trigger = me->SummonCreature(NPC_ORB_VISUAL_STALKER, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN))
            _triggerGuid = trigger->GetGUID();
        else
            _triggerGuid.Clear();
    }

    bool GossipHello(Player* player, bool /*reportUse*/) override
    {
        me->CastSpell(player, SPELL_EMPOWERED_BLOOD);
        HandleObjectUse();
        return true;
    }

    void HandleObjectUse()
    {
        me->SetGameObjectFlag(GO_FLAG_IN_USE);
        me->SetGoAnimProgress(255);
        me->SetGoState(GO_STATE_ACTIVE_ALTERNATIVE);

        if (Creature* trigger = ObjectAccessor::GetCreature(*me, _triggerGuid))
            trigger->DespawnOrUnsummon();

        _scheduler.Schedule(3s, [this](TaskContext /*context*/)
            {
                me->Delete();
            });
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == DATA_GUID)
        {
            if (Unit* target = ObjectAccessor::GetUnit(*me, guid))
                me->CastSpell(target, SPELL_EMPOWERED_BLOOD_3);

            HandleObjectUse();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _triggerGuid;
};

// 202220 - Lady Deathwhisper Elevator
struct go_lady_deathwhisper_elevator : public GameObjectAI
{
    go_lady_deathwhisper_elevator(GameObject* go) : GameObjectAI(go) {}

    void DoAction(int32 action) override
    {
        if (action != ACTION_START_DEATHWHISPER_ELEVATOR)
            return;

        _scheduler.CancelAll();
        _scheduler.Schedule(5s, [this](TaskContext /*context*/)
        {
            ReverseDirection();
        });
    }

    void JustReachedStopPoint() override
    {
        // Retail reverses every 20 seconds, so each stop lasts what the leg just ridden leaves of that
        StaticTransport const* transport = me->ToStaticTransport();
        uint32 const legTime = me->GetGoState() == GO_STATE_ACTIVE ? transport->GetPauseTime() : transport->GetPeriod() - transport->GetPauseTime();
        _scheduler.Schedule(20s - Milliseconds(legTime), [this](TaskContext /*context*/)
        {
            ReverseDirection();
        });
    }

    void ReverseDirection()
    {
        me->SetGoState(me->GetGoState() == GO_STATE_READY ? GO_STATE_ACTIVE : GO_STATE_READY);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 70227 - Empowered Blood
class spell_icc_empowered_blood : public AuraScript
{
    PrepareAuraScript(spell_icc_empowered_blood);

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_EMPOWERED_BLOOD_2 });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_EMPOWERED_BLOOD_2, true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_EMPOWERED_BLOOD_2);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_icc_empowered_blood::OnApply, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_icc_empowered_blood::OnRemove, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 70304 - Empowered Blood
class spell_icc_empowered_blood_3 : public AuraScript
{
    PrepareAuraScript(spell_icc_empowered_blood_3);

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_EMPOWERED_BLOOD_4 });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_EMPOWERED_BLOOD_4, true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_EMPOWERED_BLOOD_4);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_icc_empowered_blood_3::OnApply, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_icc_empowered_blood_3::OnRemove, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 70299 - Siphon Essence
class spell_icc_siphon_essence : public AuraScript
{
    PrepareAuraScript(spell_icc_siphon_essence);

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_CANCEL)
            return;

        if (UnitAI* ai = GetTarget()->GetAI())
            ai->DoAction(ACTION_SIPHON_INTERRUPTED);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_icc_siphon_essence::OnRemove, EFFECT_1, SPELL_AURA_MOD_ROOT, AURA_EFFECT_HANDLE_REAL);
    }
};

// 70450 - Blood Mirror
class spell_darkfallen_blood_mirror : public SpellScript
{
    PrepareSpellScript(spell_darkfallen_blood_mirror);

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_BLOOD_MIRROR_2, SPELL_BLOOD_MIRROR_DAMAGE_SHARE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
            {
                return !target->IsPlayer();
            });

        if (targets.size() < 2)
        {
            targets.clear();
            return;
        }

        Acore::Containers::RandomResize(targets, 2);
        _targets = targets;
    }

    void HandleMirror(SpellEffIndex /*effIndex*/)
    {
        if (_targets.empty())
            return;

        Unit* caster = GetCaster();
        Unit* target = _targets.front()->ToUnit();
        Unit* mirror = _targets.back()->ToUnit();

        if (!caster || !target || !mirror)
            return;

        caster->CastSpell(target, SPELL_BLOOD_MIRROR_2, true);
        target->CastSpell(mirror, SPELL_BLOOD_MIRROR_DAMAGE_SHARE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_darkfallen_blood_mirror::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectLaunch += SpellEffectFn(spell_darkfallen_blood_mirror::HandleMirror, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

private:
    std::list<WorldObject*> _targets;
};

// 72131 - Remove Empowered Blood
// 70939 - Blood Queen Lana'thel - Clear all Status Ailments
class spell_generic_remove_empowered_blood : public SpellScript
{
    PrepareSpellScript(spell_generic_remove_empowered_blood);

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_EMPOWERED_BLOOD });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->RemoveAurasDueToSpell(SPELL_EMPOWERED_BLOOD);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_generic_remove_empowered_blood::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_icc_stoneform_aura : public AuraScript
{
    PrepareAuraScript(spell_icc_stoneform_aura);

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* target = GetTarget()->ToCreature())
        {
            target->SetReactState(REACT_PASSIVE);
            target->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
            target->SetImmuneToPC(true);
            target->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_CUSTOM_SPELL_02);
        }
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* target = GetTarget()->ToCreature())
        {
            target->SetReactState(REACT_AGGRESSIVE);
            target->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
            target->SetImmuneToPC(false);
            target->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0);
        }
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_icc_stoneform_aura::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_icc_stoneform_aura::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_icc_sprit_alarm : public SpellScript
{
    PrepareSpellScript(spell_icc_sprit_alarm);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_STONEFORM });
    }

    void HandleEvent(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        uint32 trapId = 0;
        switch (GetSpellInfo()->Effects[effIndex].MiscValue)
        {
            case EVENT_AWAKEN_WARD_1:
                trapId = GO_SPIRIT_ALARM_1;
                break;
            case EVENT_AWAKEN_WARD_2:
                trapId = GO_SPIRIT_ALARM_2;
                break;
            case EVENT_AWAKEN_WARD_3:
                trapId = GO_SPIRIT_ALARM_3;
                break;
            case EVENT_AWAKEN_WARD_4:
                trapId = GO_SPIRIT_ALARM_4;
                break;
            default:
                return;
        }

        // the alarms are ownerless trap gameobjects casting on their own
        WorldObject* caster = GetCaster();
        if (!caster)
            caster = GetGObjCaster();
        if (!caster)
            return;

        if (GameObject* trap = caster->FindNearestGameObject(trapId, 5.0f))
        {
            trap->SetRespawnTime(trap->GetGOInfo()->GetAutoCloseTime() / IN_MILLISECONDS);
        }

        std::list<Creature*> wards;
        caster->GetCreatureListWithEntryInGrid(wards, NPC_DEATHBOUND_WARD, 150.0f);
        wards.sort(Acore::ObjectDistanceOrderPred(caster));
        for (std::list<Creature*>::iterator itr = wards.begin(); itr != wards.end(); ++itr)
        {
            if ((*itr)->IsAlive() && (*itr)->HasAura(SPELL_STONEFORM))
            {
                (*itr)->AI()->Talk(SAY_TRAP_ACTIVATE);
                (*itr)->RemoveAurasDueToSpell(SPELL_STONEFORM);
                (*itr)->AI()->SetData(1, 1);
                break;
            }
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_icc_sprit_alarm::HandleEvent, EFFECT_2, SPELL_EFFECT_SEND_EVENT);
    }
};

class spell_icc_geist_alarm : public SpellScript
{
    PrepareSpellScript(spell_icc_geist_alarm);

    void HandleEvent(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        // the alarms are ownerless trap gameobjects casting on their own
        WorldObject* caster = GetCaster();
        if (!caster)
            caster = GetGObjCaster();
        if (!caster)
            return;

        if (InstanceScript* instance = caster->GetInstanceScript())
        {
            Position p = {4356.77f, 2971.90f, 360.52f, M_PI / 2};
            if (Creature* l = instance->instance->SummonCreature(NPC_VENGEFUL_FLESHREAPER, p))
            {
                bool hasTarget = false;
                Unit* target = nullptr;
                if ((target = l->SelectNearestTarget(20.0f)))
                    hasTarget = true;
                else
                {
                    target = l->SelectNearestTarget(120.0f);
                    l->GetMotionMaster()->MoveJump(l->GetPositionX(), l->GetPositionY() + 55.0f, l->GetPositionZ(), 20.0f, 6.0f);
                }
                l->AI()->Talk(0);
                // The trap triggers on stealthed players the fleshreaper can't detect
                if (target)
                {
                    l->AI()->AttackStart(target);
                    l->AddThreat(target, 1.0f);
                }

                for (uint8 i = 0; i < 5; ++i)
                {
                    float dist = 2.0f + rand_norm() * 4.0f;
                    float angle = rand_norm() * 2 * M_PI;
                    Position pos(p);
                    l->MovePosition(pos, dist, angle);
                    if (Creature* c = l->SummonCreature(NPC_VENGEFUL_FLESHREAPER, pos, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 30 * MINUTE * IN_MILLISECONDS))
                    {
                        if (Unit* victim = l->GetVictim())
                        {
                            c->AI()->AttackStart(victim);
                            c->AddThreat(victim, 1.0f);
                        }

                        if (!hasTarget)
                            c->GetMotionMaster()->MoveJump(c->GetPositionX(), c->GetPositionY() + 55.0f, c->GetPositionZ(), 20.0f, 6.0f);
                    }
                }
            }
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_icc_geist_alarm::HandleEvent, EFFECT_2, SPELL_EFFECT_SEND_EVENT);
    }
};

class spell_frost_giant_death_plague : public SpellScript
{
    PrepareSpellScript(spell_frost_giant_death_plague);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DEATH_PLAGUE_AURA, SPELL_DEATH_PLAGUE_KILL, SPELL_RECENTLY_INFECTED });
    }

    // First effect
    void CountTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(Acore::ObjectTypeIdCheck(TYPEID_PLAYER, false));
        targets.remove_if(Acore::ObjectGUIDCheck(GetCaster()->GetGUID(), true));

        bool kill = true;
        for (std::list<WorldObject*>::const_iterator itr = targets.begin(); itr != targets.end(); ++itr)
            if (!(*itr)->ToUnit()->HasAura(SPELL_DEATH_PLAGUE_AURA))
            {
                kill = false;
                break;
            }
        if (kill)
            GetCaster()->CastSpell(GetCaster(), SPELL_DEATH_PLAGUE_KILL, true);
        else
        {
            GetCaster()->CastSpell(GetCaster(), SPELL_RECENTLY_INFECTED, true);
            targets.push_back(GetCaster());
        }
    }

    void HandleScript(SpellEffIndex  /*effIndex*/)
    {
        if (!GetHitUnit()->HasAura(SPELL_RECENTLY_INFECTED) && !GetHitUnit()->HasAura(SPELL_DEATH_PLAGUE_AURA))
            GetHitUnit()->CastSpell(GetHitUnit(), SPELL_DEATH_PLAGUE_AURA, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_frost_giant_death_plague::CountTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_frost_giant_death_plague::HandleScript, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

class spell_icc_harvest_blight_specimen : public SpellScript
{
    PrepareSpellScript(spell_icc_harvest_blight_specimen);

    void HandleScript(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        GetHitUnit()->RemoveAurasDueToSpell(uint32(GetEffectValue()));
    }

    void HandleQuestComplete(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->RemoveAurasDueToSpell(uint32(GetEffectValue()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_icc_harvest_blight_specimen::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        OnEffectHitTarget += SpellEffectFn(spell_icc_harvest_blight_specimen::HandleQuestComplete, EFFECT_1, SPELL_EFFECT_QUEST_COMPLETE);
    }
};

class AliveCheck
{
public:
    bool operator()(WorldObject* object) const
    {
        if (Unit* unit = object->ToUnit())
            return unit->IsAlive();
        return true;
    }
};

class spell_svalna_revive_champion : public SpellScript
{
    PrepareSpellScript(spell_svalna_revive_champion);

    void RemoveAliveTarget(std::list<WorldObject*>& targets)
    {
        targets.remove_if(AliveCheck());
        Acore::Containers::RandomResize(targets, 2);
    }

    void Land(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster)
            return;

        Position pos = caster->GetNearPosition(5.0f, 0.0f);
        pos.m_positionZ = caster->GetMap()->GetHeight(caster->GetPhaseMask(), pos.GetPositionX(), pos.GetPositionY(), caster->GetPositionZ(), true, 50.0f);
        pos.m_positionZ += 0.1f;
        caster->SendMeleeAttackStop(caster->GetVictim());
        caster->GetMotionMaster()->MoveLand(POINT_LAND, pos, 7.0f);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_svalna_revive_champion::RemoveAliveTarget, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHit += SpellEffectFn(spell_svalna_revive_champion::Land, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_svalna_remove_spear : public SpellScript
{
    PrepareSpellScript(spell_svalna_remove_spear);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_IMPALING_SPEAR });
    }

    void HandleScript(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (Creature* target = GetHitCreature())
        {
            if (Unit* vehicle = target->GetVehicleBase())
                vehicle->RemoveAurasDueToSpell(SPELL_IMPALING_SPEAR);
            target->DespawnOrUnsummon(1ms);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_svalna_remove_spear::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_icc_soul_missile : public SpellScript
{
    PrepareSpellScript(spell_icc_soul_missile);

    void RelocateDest()
    {
        static Position const offset = {0.0f, 0.0f, 200.0f, 0.0f};
        const_cast<WorldLocation*>(GetExplTargetDest())->RelocateOffset(offset);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_icc_soul_missile::RelocateDest);
    }
};

class at_icc_saurfang_portal : public AreaTriggerScript
{
public:
    at_icc_saurfang_portal() : AreaTriggerScript("at_icc_saurfang_portal") { }

    bool OnTrigger(Player* player, AreaTrigger const* /*areaTrigger*/) override
    {
        InstanceScript* instance = player->GetInstanceScript();
        if (!instance || instance->GetBossState(DATA_DEATHBRINGER_SAURFANG) != DONE)
            return true;

        Position destPos = {4126.35f, 2769.23f, 350.963f, 0.0f};

        if (instance->GetData(DATA_COLDFLAME_JETS) == NOT_STARTED)
        {
            // save original player position
            float x, y, z, o;
            player->GetPosition(x, y, z, o);

            // move player to preload grid and be able to select nearby npcs
            player->GetMap()->PlayerRelocation(player, destPos.GetPositionX(), destPos.GetPositionY(), destPos.GetPositionZ(), destPos.GetOrientation());

            instance->SetData(DATA_COLDFLAME_JETS, IN_PROGRESS);
            std::list<Creature*> traps;
            GetCreatureListWithEntryInGrid(traps, player, NPC_FROST_FREEZE_TRAP, 120.0f);
            traps.sort(Acore::ObjectDistanceOrderPred(player));
            bool instant = false;
            for (std::list<Creature*>::iterator itr = traps.begin(); itr != traps.end(); ++itr)
            {
                (*itr)->AI()->DoAction(instant ? 1000 : 11000);
                instant = !instant;
            }

            // restore original position
            player->GetMap()->PlayerRelocation(player, x, y, z, o);
        }

        player->TeleportTo(631, destPos.GetPositionX(), destPos.GetPositionY(), destPos.GetPositionZ(), destPos.GetOrientation());

        return true;
    }
};

class at_icc_shutdown_traps : public AreaTriggerScript
{
public:
    at_icc_shutdown_traps() : AreaTriggerScript("at_icc_shutdown_traps") { }

    bool OnTrigger(Player* player, AreaTrigger const* /*areaTrigger*/) override
    {
        if (InstanceScript* instance = player->GetInstanceScript())
            instance->SetData(DATA_COLDFLAME_JETS, DONE);
        return true;
    }
};

class at_icc_start_blood_quickening : public AreaTriggerScript
{
public:
    at_icc_start_blood_quickening() : AreaTriggerScript("at_icc_start_blood_quickening") { }

    bool OnTrigger(Player* player, AreaTrigger const* /*areaTrigger*/) override
    {
        if (InstanceScript* instance = player->GetInstanceScript())
            instance->SetData(DATA_BLOOD_QUICKENING_STATE, IN_PROGRESS);
        return true;
    }
};

class at_icc_start_frostwing_gauntlet : public AreaTriggerScript
{
public:
    at_icc_start_frostwing_gauntlet() : AreaTriggerScript("at_icc_start_frostwing_gauntlet") { }

    bool OnTrigger(Player* player, AreaTrigger const* /*areaTrigger*/) override
    {
        if (InstanceScript* instance = player->GetInstanceScript())
            if (instance->GetBossState(DATA_SISTER_SVALNA) != DONE)
                if (Creature* crok = instance->GetCreature(DATA_CROK_SCOURGEBANE))
                {
                    if (!crok->IsAlive())
                    {
                        FrostwingGauntletRespawner respawner;
                        Acore::CreatureWorker<FrostwingGauntletRespawner> worker(crok, respawner);
                        Cell::VisitObjects(crok, worker, 333.0f);
                        return true;
                    }
                    else
                        crok->AI()->DoAction(ACTION_START_GAUNTLET);
                }

        return true;
    }
};

// pussywizard below:

class spell_icc_web_wrap_aura : public AuraScript
{
    PrepareAuraScript(spell_icc_web_wrap_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ 71010 });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (!target->HasAura(71010))
            target->CastSpell(target, 71010, true);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_icc_web_wrap_aura::OnRemove, EFFECT_0, SPELL_AURA_MOD_ROOT, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_stinky_precious_decimate : public SpellScript
{
    PrepareSpellScript(spell_stinky_precious_decimate);

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (GetHitUnit()->GetHealthPct() > float(GetEffectValue()))
        {
            uint32 newHealth = GetHitUnit()->GetMaxHealth() * uint32(GetEffectValue()) / 100;
            GetHitUnit()->SetHealth(newHealth);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_stinky_precious_decimate::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_icc_yf_frozen_orb_aura : public AuraScript
{
    PrepareAuraScript(spell_icc_yf_frozen_orb_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ 71285 });
    }

    void HandleEffectPeriodic(AuraEffect const*   /*aurEff*/)
    {
        PreventDefaultAction();
        if (Unit* c = GetCaster())
            if (Unit* t = GetTarget())
                c->CastSpell(t->GetPositionX(), t->GetPositionY(), t->GetPositionZ(), 71285, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_icc_yf_frozen_orb_aura::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class spell_icc_yh_volley_aura : public AuraScript
{
    PrepareAuraScript(spell_icc_yh_volley_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ 41089 });
    }

    void HandleEffectPeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        if (Unit* c = GetCaster())
            if (Unit* t = GetTarget())
            {
                if ((aurEff->GetTickNumber() % 5) == 0)
                    c->SetFacingToObject(t);
                int32 basepoints1 = aurEff->GetAmount();
                c->CastCustomSpell(t, 41089, 0, &basepoints1, 0, true);
            }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_icc_yh_volley_aura::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE);
    }
};

class spell_icc_yd_summon_undead : public SpellScript
{
    PrepareSpellScript(spell_icc_yd_summon_undead);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ 71302 });
    }

    void HandleDummyLaunch(SpellEffIndex /*effIndex*/)
    {
        if (Unit* c = GetCaster())
            if (c->GetMapId() == MAP_ICECROWN_CITADEL)
                for (uint8 i = 0; i < 5; ++i)
                    c->CastSpell(c, 71302, true);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_icc_yd_summon_undead::HandleDummyLaunch, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_icc_shattered_bones : public SpellScript
{
    PrepareSpellScript(spell_icc_shattered_bones);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ 70963 });
    }

    void HandleDummy()
    {
        for (uint8 i = 0; i < 10; ++i)
            GetCaster()->CastSpell((Unit*)nullptr, 70963, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_icc_shattered_bones::HandleDummy);
    }
};

class npc_icc_skybreaker_hierophant : public CreatureScript
{
public:
    npc_icc_skybreaker_hierophant() : CreatureScript("npc_icc_skybreaker_hierophant") { }

    struct npc_icc_skybreaker_hierophantAI : public ScriptedAI
    {
        npc_icc_skybreaker_hierophantAI(Creature* creature) : ScriptedAI(creature) {}
        EventMap events;

        void Reset() override { events.Reset(); }
        void AttackStart(Unit* who) override { AttackStartCaster(who, 20.0f); }

        void JustEngagedWith(Unit*  /*who*/) override
        {
            events.Reset();
            events.ScheduleEvent(1, 5s, 15s);
            events.ScheduleEvent(2, 5s, 15s);
            events.ScheduleEvent(3, 5s, 15s);
            events.ScheduleEvent(4, 1s, 3s);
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
                case 0:
                    break;
                case 1:
                    if (Unit* target = DoSelectLowestHpFriendly(35.0f, 5000))
                        me->CastSpell(target, 69899, false);
                    events.Repeat(10s, 20s);
                    break;
                case 2:
                    if (Unit* target = DoSelectLowestHpFriendly(35.0f, 5000))
                        me->CastSpell(target, 69882, false);
                    events.Repeat(10s, 20s);
                    break;
                case 3:
                    if (Unit* target = DoSelectLowestHpFriendly(35.0f, 5000))
                        me->CastSpell(target, 69898, false);
                    events.Repeat(10s, 20s);
                    break;
                case 4:
                    me->CastSpell(me->GetVictim(), 69968, false);
                    events.Repeat(2s, 3s);
                    break;
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_icc_skybreaker_hierophantAI>(creature);
    }
};

class npc_icc_skybreaker_marksman : public CreatureScript
{
public:
    npc_icc_skybreaker_marksman() : CreatureScript("npc_icc_skybreaker_marksman") { }

    struct npc_icc_skybreaker_marksmanAI : public ScriptedAI
    {
        npc_icc_skybreaker_marksmanAI(Creature* creature) : ScriptedAI(creature) {}
        EventMap events;

        void Reset() override { events.Reset(); }
        void AttackStart(Unit* who) override { AttackStartCaster(who, 20.0f); }

        void JustEngagedWith(Unit*  /*who*/) override
        {
            events.Reset();
            events.ScheduleEvent(1, 5s, 10s);
            events.ScheduleEvent(2, 5s, 15s);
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
                case 0:
                    break;
                case 1:
                    me->CastSpell(me->GetVictim(), 69989, false);
                    events.Repeat(5s, 10s);
                    break;
                case 2:
                    me->CastSpell(me->GetVictim(), 69975, false);
                    events.Repeat(10s, 15s);
                    break;
            }

            DoSpellAttackIfReady(69974);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_icc_skybreaker_marksmanAI>(creature);
    }
};

class npc_icc_skybreaker_vicar : public CreatureScript
{
public:
    npc_icc_skybreaker_vicar() : CreatureScript("npc_icc_skybreaker_vicar") { }

    struct npc_icc_skybreaker_vicarAI : public ScriptedAI
    {
        npc_icc_skybreaker_vicarAI(Creature* creature) : ScriptedAI(creature) {}
        EventMap events;

        void Reset() override { events.Reset(); }
        void AttackStart(Unit* who) override { AttackStartCaster(who, 20.0f); }

        void JustEngagedWith(Unit*  /*who*/) override
        {
            events.Reset();
            events.ScheduleEvent(1, 5s, 15s);
            events.ScheduleEvent(2, 5s, 15s);
            events.ScheduleEvent(3, 1s, 3s);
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
                case 0:
                    break;
                case 1:
                    if (Unit* target = DoSelectLowestHpFriendly(35.0f, 5000))
                        me->CastSpell(target, 69963, false);
                    events.Repeat(10s, 20s);
                    break;
                case 2:
                    if (Unit* target = DoSelectLowestHpFriendly(35.0f, 5000))
                        me->CastSpell(target, 69910, false);
                    events.Repeat(10s, 20s);
                    break;
                case 3:
                    me->CastSpell(me->GetVictim(), 69967, false);
                    events.Repeat(2s, 3s);
                    break;
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_icc_skybreaker_vicarAI>(creature);
    }
};

class npc_icc_skybreaker_luminary : public CreatureScript
{
public:
    npc_icc_skybreaker_luminary() : CreatureScript("npc_icc_skybreaker_luminary") { }

    struct npc_icc_skybreaker_luminaryAI : public ScriptedAI
    {
        npc_icc_skybreaker_luminaryAI(Creature* creature) : ScriptedAI(creature) {}
        EventMap events;

        void Reset() override { events.Reset(); }
        void AttackStart(Unit* who) override { AttackStartCaster(who, 20.0f); }

        void JustEngagedWith(Unit*  /*who*/) override
        {
            events.Reset();
            events.ScheduleEvent(1, 5s, 15s);
            events.ScheduleEvent(2, 5s, 15s);
            events.ScheduleEvent(3, 5s, 15s);
            events.ScheduleEvent(4, 1s, 3s);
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
                case 0:
                    break;
                case 1:
                    if (Unit* target = DoSelectLowestHpFriendly(35.0f, 5000))
                        me->CastSpell(target, 69923, false);
                    events.Repeat(10s, 20s);
                    break;
                case 2:
                    if (Unit* target = DoSelectLowestHpFriendly(35.0f, 5000))
                        me->CastSpell(target, 69926, false);
                    events.Repeat(20s, 30s);
                    break;
                case 3:
                    if (Unit* target = DoSelectLowestHpFriendly(35.0f, 5000))
                        me->CastSpell(target, 69958, false);
                    events.Repeat(10s, 20s);
                    break;
                case 4:
                    me->CastSpell(me->GetVictim(), 69970, false);
                    events.Repeat(3s, 4s);
                    break;
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_icc_skybreaker_luminaryAI>(creature);
    }
};

class npc_icc_valkyr_herald : public CreatureScript
{
public:
    npc_icc_valkyr_herald() : CreatureScript("npc_icc_valkyr_herald") { }

    struct npc_icc_valkyr_heraldAI : public ScriptedAI
    {
        npc_icc_valkyr_heraldAI(Creature* creature) : ScriptedAI(creature), summons(me) {}
        EventMap events;
        SummonList summons;

        void Reset() override { events.Reset(); summons.DespawnAll(); }

        void JustEngagedWith(Unit* /*who*/) override
        {
            events.Reset();
            summons.DespawnAll();
            me->setActive(true);
            events.ScheduleEvent(1, 10s);
            me->SetInCombatWithZone();
        }

        void JustReachedHome() override
        {
            me->setActive(false);
        }

        void JustSummoned(Creature* s) override
        {
            summons.Summon(s);
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (me->IsAlive() && !me->IsInCombat() && who->IsPlayer() && who->GetExactDist2d(me) < 35.0f)
                AttackStart(who);
        }

        void SummonedCreatureDespawn(Creature* s) override
        {
            summons.Despawn(s);
        }

        bool CanAIAttack(Unit const* target) const override
        {
            return target->GetExactDist(4357.0f, 2769.0f, 356.0f) < 170.0f;
        }

        void SpellHitTarget(Unit* target, SpellInfo const* spell) override
        {
            if (spell->Id == 71906 || spell->Id == 71942)
            {
                if (Creature* c = me->SummonCreature(38410, *target, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 30000))
                {
                    c->AI()->AttackStart(target);
                    DoZoneInCombat(c);
                    if (!target->IsClass(CLASS_DRUID))
                        if (Player* p = target->ToPlayer())
                        {
                            if (Item* i = p->GetWeaponForAttack(BASE_ATTACK))
                                c->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID + 0, i->GetEntry());
                            if (Item* i = p->GetWeaponForAttack(OFF_ATTACK))
                                c->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID + 1, i->GetEntry());
                            if (Item* i = p->GetWeaponForAttack(RANGED_ATTACK))
                                c->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID + 2, i->GetEntry());

                            target->CastSpell(c, 60352, true); // Mirror Image, clone visual appearance
                        }
                    c->AI()->DoAction(target->getClass());
                }
            }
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
                case 0:
                    break;
                case 1:
                    {
                        uint8 count = me->GetMap()->Is25ManRaid() ? 4 : 2;
                        bool casted = false;
                        for (uint8 i = 0; i < count; ++i)
                            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 37.5f, true))
                            {
                                casted = true;
                                me->CastSpell(target, 71906, true); // Severed Essence
                            }
                        events.Repeat(casted ? 25s : 5s);
                    }
                    break;
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_icc_valkyr_heraldAI>(creature);
    }
};

class SeveredEssenceSpellInfo
{
public:
    uint8 Class;
    uint32 id;
    Milliseconds cooldown_ms;
    uint8 targetType;
    float range;
};

SeveredEssenceSpellInfo sesi_spells[] =
{
    { CLASS_SHAMAN, 71938, 5s, 1, 0.0f },
    { CLASS_PALADIN, 57767, 8s, 2, 30.0f },
    { CLASS_WARLOCK, 71937, 10s, 1, 0.0f },
    { CLASS_DEATH_KNIGHT, 49576, 15s, 1, 30.0f },
    { CLASS_ROGUE, 71933, 8s, 1, 0.0f },
    { CLASS_MAGE, 71928, 4s, 1, 40.0f },
    { CLASS_PALADIN, 71930, 5s, 2, 40.0f },
    { CLASS_ROGUE, 71955, 40s, 1, 30.0f },
    { CLASS_PRIEST, 71931, 5s, 2, 40.0f },
    { CLASS_SHAMAN, 71934, 7s, 1, 0.0f },
    { CLASS_DRUID, 71925, 5s, 1, 0.0f },
    { CLASS_DEATH_KNIGHT, 71951, 8s, 1, 0.0f },
    { CLASS_DEATH_KNIGHT, 71924, 8s, 1, 0.0f },
    { CLASS_WARLOCK, 71965, 20s, 0, 0.0f },
    { CLASS_PRIEST, 71932, 8s, 2, 40.0f },
    { CLASS_DRUID, 71926, 10s, 1, 0.0f },
    { CLASS_WARLOCK, 71936, 9s, 1, 0.0f },
    { CLASS_ROGUE, 57640, 3s, 1, 0.0f },
    { CLASS_WARRIOR, 71961, 5s, 1, 0.0f },
    { CLASS_MAGE, 71929, 10s, 1, 0.0f },
    { CLASS_WARRIOR, 53395, 5s, 1, 0.0f },
    { CLASS_WARRIOR, 71552, 5s, 1, 0.0f },
    { CLASS_HUNTER, 36984, 7s, 1, 0.0f },
    { CLASS_HUNTER, 29576, 5s, 1, 0.0f },
    { 0, 0, 0ms, 0, 0.0f }
};

class npc_icc_severed_essence : public CreatureScript
{
public:
    npc_icc_severed_essence() : CreatureScript("npc_icc_severed_essence") { }

    struct npc_icc_severed_essenceAI : public ScriptedAI
    {
        npc_icc_severed_essenceAI(Creature* creature) : ScriptedAI(creature) {}
        EventMap events;
        uint8 Class;

        void DoAction(int32 a) override
        {
            switch (a)
            {
                case CLASS_PALADIN:
                    me->CastSpell(me, 71953, true);
                    break;
                case CLASS_DRUID:
                    //me->CastSpell(me, 57655, true);
                    me->SetNativeDisplayId(1933);
                    me->SetDisplayId(1933);
                    break;
            }

            Class = a;

            for (uint8 i = 0; ; ++i)
            {
                if (sesi_spells[i].id)
                {
                    if (Class == sesi_spells[i].Class)
                        events.ScheduleEvent(i + 1, Milliseconds(sesi_spells[i].cooldown_ms / 4));
                }
                else
                    break;
            }
        }

        bool CanAIAttack(Unit const* target) const override
        {
            return target->GetExactDist(4357.0f, 2769.0f, 356.0f) < 170.0f;
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 e = events.ExecuteEvent())
            {
                Unit* target = nullptr;
                if (sesi_spells[e - 1].targetType == 1)
                    target = me->GetVictim();
                else
                    target = DoSelectLowestHpFriendly(sesi_spells[e - 1].range - 3.0f);

                if (target)
                    me->CastSpell(target, sesi_spells[e - 1].id, TRIGGERED_IGNORE_SHAPESHIFT);

                events.Repeat(sesi_spells[e - 1].cooldown_ms);
            }

            if (Class == CLASS_HUNTER)
            {
                if (me->isAttackReady() && !me->HasUnitState(UNIT_STATE_CASTING))
                {
                    me->CastSpell(me->GetVictim(), 71927, true);
                    me->resetAttackTimer();
                }
            }
            else
                DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_icc_severed_essenceAI>(creature);
    }
};

enum SpireFrostwyrm
{
    SPELL_BLIZZARD    = 70362,
    SPELL_CLEAVE      = 70361,
    SPELL_FROSTBREATH = 70116,

    HORDE_AREATRIGGER = 5630
};

struct npc_icc_spire_frostwyrm : public ScriptedAI
{
    npc_icc_spire_frostwyrm(Creature* creature) : ScriptedAI(creature)
    {
        _scheduler.SetValidator([this]
        {
            return !me->HasUnitState(UNIT_STATE_CASTING);
        });

        _canResetFlyingEffects = true;
    }

    void Reset() override
    {
        _scheduler.CancelAll();

        if (!_canResetFlyingEffects)
        {
            me->SetCanFly(false);
            me->SetDisableGravity(false);
            me->SetAnimTier(AnimTier::Ground);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        }
    }

    void JustEngagedWith(Unit* /*victim*/) override
    {
        _scheduler.Schedule(15s, 25s, [this](TaskContext context)
        {
            DoCastRandomTarget(SPELL_BLIZZARD);
            context.Repeat(25s, 35s);
        }).Schedule(5s, [this](TaskContext context)
        {
            DoCastVictim(SPELL_CLEAVE);
            context.Repeat();
        }).Schedule(10s, 15s, [this](TaskContext context)
        {
            DoCastVictim(SPELL_FROSTBREATH);
            context.Repeat();
        });

        _canResetFlyingEffects = false;
    }

    void DoAction(int32 action) override
    {
        const Position posHordeMove = { -433.667084f, 2080.347412f, 191.253860f, 3.825093f };
        const Position posAllianceMove = { -433.589508f, 2344.564697f, 191.253616f, 2.543328f };

        bool hordeSide = action == HORDE_AREATRIGGER || action == HORDE_AREATRIGGER + 1;
        Position landingPosition = hordeSide ? posHordeMove : posAllianceMove;

        me->SetAnimTier(AnimTier::Fly);
        me->GetMotionMaster()->MovePoint(1, landingPosition);
        me->SetHomePosition(landingPosition);

        Talk(0);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == 1)
        {
            me->SetCanFly(false);
            me->SetDisableGravity(false);
            me->SetAnimTier(AnimTier::Ground);
            _canResetFlyingEffects = false;
        }
    }

    void JustReachedHome() override
    {
        ScriptedAI::JustReachedHome();
        if (!_canResetFlyingEffects)
        {
            me->SetCanFly(false);
            me->SetDisableGravity(false);
            me->SetAnimTier(AnimTier::Ground);
        }
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return me->GetPositionZ() < 225.0f && me->GetHomePosition().GetExactDist(target) < 200.0f;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _scheduler.Update(diff,
            std::bind(&ScriptedAI::DoMeleeAttackIfReady, this));
    }

    private:
        TaskScheduler _scheduler;
        bool _canResetFlyingEffects;
};

#define VENGEFUL_WP_COUNT 8
const Position VengefulWP[VENGEFUL_WP_COUNT] =
{
    {4432.21f, 3041.5f, 372.783f, 0.0f},
    {4408.67f, 3041.81f, 372.48f, 0.0f},
    {4370.50f, 3042.00f, 372.80f, 0.0f},
    {4370.37f, 3059.16f, 371.69f, 0.0f},
    {4342.53f, 3058.97f, 371.68f, 0.0f},
    {4342.51f, 3041.24f, 372.80f, 0.0f},
    {4304.75f, 3041.57f, 372.43f, 0.0f},
    {4281.30f, 3041.77f, 372.78f, 0.0f},
};

class npc_icc_vengeful_fleshreaper : public CreatureScript
{
public:
    npc_icc_vengeful_fleshreaper() : CreatureScript("npc_icc_vengeful_fleshreaper") { }

    struct npc_icc_vengeful_fleshreaperAI : public ScriptedAI
    {
        npc_icc_vengeful_fleshreaperAI(Creature* creature) : ScriptedAI(creature)
        {
            currPipeWP = VENGEFUL_WP_COUNT;
            forward = true;
            needMove = false;
            Position homePos = me->GetHomePosition();
            if (homePos.GetPositionZ() > 365.0f)
            {
                currPipeWP = (homePos.GetPositionX() > 4400.0f ? 0 : 1);
                needMove = true;
            }
        }

        uint8 currPipeWP;
        bool forward;
        bool needMove;
        EventMap events;

        void Reset() override
        {
            me->SetWalk(false);
            events.Reset();
            events.ScheduleEvent(1, 3s, 6s); // leaping face maul
            if (currPipeWP != VENGEFUL_WP_COUNT)
                needMove = true;
        }

        void JustReachedHome() override
        {
            if (currPipeWP != VENGEFUL_WP_COUNT)
                needMove = true;
            me->SetWalk(false);
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (currPipeWP != VENGEFUL_WP_COUNT && (type == POINT_MOTION_TYPE || type == EFFECT_MOTION_TYPE) && id)
                needMove = true;
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (currPipeWP == VENGEFUL_WP_COUNT)
                ScriptedAI::MoveInLineOfSight(who);
            else
            {
                if (!me->IsInCombat() && who->IsPlayer() && me->GetExactDist2dSq(who) < 25.0f * 25.0f && me->CanSeeOrDetect(who) && me->IsValidAttackTarget(who))
                    AttackStart(who);
            }
        }

        void AttackStart(Unit* who) override
        {
            ScriptedAI::AttackStart(who);

            if (currPipeWP != VENGEFUL_WP_COUNT)
            {
                Position pos = who->GetPosition();
                float angle = who->GetAngle(me);
                float dist = 3.0f;
                pos.m_positionX += cos(angle) * dist;
                pos.m_positionY += std::sin(angle) * dist;
                me->GetMotionMaster()->MoveJump(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), 10.0f, 6.0f, 0);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (needMove)
            {
                needMove = false;
                if (forward)
                {
                    if (currPipeWP == VENGEFUL_WP_COUNT - 1)
                    {
                        forward = false;
                        --currPipeWP;
                    }
                    else
                        ++currPipeWP;
                }
                else
                {
                    if (currPipeWP == 0)
                    {
                        forward = true;
                        ++currPipeWP;
                    }
                    else
                        --currPipeWP;
                }
                me->SetHomePosition(VengefulWP[currPipeWP].GetPositionX(), VengefulWP[currPipeWP].GetPositionY(), VengefulWP[currPipeWP].GetPositionZ(), me->GetOrientation());
                if ((forward && currPipeWP == 4) || (!forward && currPipeWP == 3))
                    me->GetMotionMaster()->MoveJump(VengefulWP[currPipeWP].GetPositionX(), VengefulWP[currPipeWP].GetPositionY(), VengefulWP[currPipeWP].GetPositionZ(), 10.0f, 6.0f, 1);
                else
                    me->GetMotionMaster()->MovePoint(1, VengefulWP[currPipeWP].GetPositionX(), VengefulWP[currPipeWP].GetPositionY(), VengefulWP[currPipeWP].GetPositionZ());
            }

            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            switch (events.ExecuteEvent())
            {
                case 1:
                    if (me->GetVictim() && !me->GetVictim()->HasAura(71163) && me->GetVictim()->GetDistance(me) > 5.0f && me->GetVictim()->GetDistance(me) < 30.0f)
                    {
                        me->CastSpell(me->GetVictim(), 71164, false);
                        events.Repeat(15s, 20s);
                    }
                    else
                        events.Repeat(3s);
                    break;
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_icc_vengeful_fleshreaperAI>(creature);
    }
};

class npc_icc_buff_switcher : public CreatureScript
{
public:
    npc_icc_buff_switcher() : CreatureScript("npc_icc_buff_switcher") { }

    bool OnGossipSelect(Player* player, Creature* creature, uint32  /*sender*/, uint32  /*action*/) override
    {
        if ((creature->GetEntry() == NPC_GARROSH_HELLSCREAM && player->PlayerTalkClass->GetGossipMenu().GetMenuId() == 11206) || (creature->GetEntry() == NPC_KING_VARIAN_WRYNN && player->PlayerTalkClass->GetGossipMenu().GetMenuId() == 11204))
        {
            if (!player->GetGroup() || !player->GetGroup()->isRaidGroup() || !player->GetGroup()->IsLeader(player->GetGUID()))
            {
                CloseGossipMenuFor(player);
                ChatHandler(player->GetSession()).PSendSysMessage("Only the raid leader can turn off the buff.");
                return true;
            }
            if (InstanceScript* inst = creature->GetInstanceScript())
                if (inst->GetData(DATA_BUFF_AVAILABLE))
                    inst->SetData(DATA_BUFF_AVAILABLE, 0);
            if (creature->GetEntry() == NPC_GARROSH_HELLSCREAM)
            {
                CloseGossipMenuFor(player);
                return true;
            }
        }
        return false;
    }
};

class npc_icc_nerubar_broodkeeper : public CreatureScript
{
public:
    npc_icc_nerubar_broodkeeper() : CreatureScript("npc_icc_nerubar_broodkeeper") { }

    struct npc_icc_nerubar_broodkeeperAI : public ScriptedAI
    {
        npc_icc_nerubar_broodkeeperAI(Creature* creature) : ScriptedAI(creature)
        {
            me->SetDisableGravity(true);
            _didWebBeam = false;
            me->m_SightDistance = 100.0f; // for MoveInLineOfSight distance
        }

        EventMap events;
        bool _didWebBeam;

        void InitializeAI() override
        {
            me->SetDisableGravity(true);
            me->SetImmuneToAll(true);
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_CUSTOM_SPELL_03);
        }

        void Reset() override
        {
            events.Reset();
            events.ScheduleEvent(1, 3s, 10s); // Crypt Scarabs
            events.ScheduleEvent(2, 15s, 25s); // Dark Mending
            events.ScheduleEvent(3, 8s, 15s); // Web Wrap
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (!_didWebBeam && who->IsPlayer() && me->GetExactDist2d(who) < 70.0f)
            {
                _didWebBeam = true;
                float nx = me->GetPositionX();
                float ny = me->GetPositionY();
                float nz = me->GetFloorZ();
                DoCastSelf(SPELL_WEB_BEAM);
                me->SetHomePosition(nx, ny, nz, me->GetOrientation());
                me->GetMotionMaster()->MoveLand(POINT_LAND, nx, ny, nz, false);
                me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_NONE);
                return;
            }

            if (me->IsLevitating())
                return;

            ScriptedAI::MoveInLineOfSight(who);
        }

        void JustEngagedWith(Unit* /*who*/) override
        {
            me->CallForHelp(15.0f);
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type == EFFECT_MOTION_TYPE && id == POINT_LAND)
            {
                me->SetImmuneToAll(false);
                me->SetDisableGravity(false);
            }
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
                case 0:
                    break;
                case 1:
                    me->CastSpell(me->GetVictim(), 70965, false);
                    events.Repeat(20s, 30s);
                    break;
                case 2:
                    if (Unit* target = DoSelectLowestHpFriendly(40.0f))
                        DoCast(target, SPELL_DARK_MENDING);

                    events.Repeat(20s, 30s);
                    break;
                case 3:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 40.0f, true))
                        me->CastSpell(target, 70980, false);
                    events.Repeat(20s, 30s);
                    break;
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_icc_nerubar_broodkeeperAI>(creature);
    }
};

enum gauntletEvents
{
    SAY_INIT                    = 0,
    POINT_ENTER_COMBAT          = 1,

    EVENT_CHECK_FIGHT           = 1,
    EVENT_GAUNTLET_PHASE1       = 2,
    EVENT_GAUNTLET_PHASE2       = 3,
    EVENT_GAUNTLET_PHASE3       = 4,
    EVENT_SUMMON_BROODLING      = 5
};

class npc_icc_gauntlet_controller : public CreatureScript
{
public:
    npc_icc_gauntlet_controller() : CreatureScript("npc_icc_gauntlet_controller") { }

    struct npc_icc_gauntlet_controllerAI : public NullCreatureAI
    {
        npc_icc_gauntlet_controllerAI(Creature* creature) : NullCreatureAI(creature), summons(me)
        {
            instance = creature->GetInstanceScript();
        }

        SummonList summons;
        InstanceScript* instance;
        EventMap events;

        void ScheduleBroodlings()
        {
            for (uint8 i = 0; i < 30; ++i)
                events.ScheduleEvent(EVENT_SUMMON_BROODLING, Milliseconds(10000 + i * 350));
        }

        void SummonBroodling()
        {
            float dist = frand(18.0f, 39.0f);
            float o = rand_norm() * 2 * M_PI;
            if (Creature* broodling = me->SummonCreature(NPC_NERUBAR_BROODLING, me->GetPositionX() + cos(o) * dist, me->GetPositionY() + std::sin(o) * dist, 250.0f, Position::NormalizeOrientation(o - M_PI)))
            {
                broodling->CastSpell(broodling, SPELL_WEB_BEAM2, false);
                broodling->GetMotionMaster()->MovePoint(POINT_ENTER_COMBAT, broodling->GetPositionX(), broodling->GetPositionY(), 213.03f, FORCED_MOVEMENT_NONE, 0.f, 0.f, false);
            }
        }

        void SummonFrostwardens()
        {
            for (uint8 i = 0; i < 3; ++i)
            {
                me->SummonCreature(i == 1 ? NPC_FROSTWARDEN_SORCERESS : NPC_FROSTWARDEN_WARRIOR, 4173.94f + i * 7.0f, 2409.15f, 211.033f, 1.56f);
                me->SummonCreature(i == 1 ? NPC_FROSTWARDEN_SORCERESS : NPC_FROSTWARDEN_WARRIOR, 4173.94f + i * 7.0f, 2556.71f, 211.033f, 4.712f);
            }
        }

        void SummonSpiders()
        {
            me->SummonCreature(NPC_NERUBAR_CHAMPION, 4207.30f, 2532.00f, 256.0, 4.253f);
            me->SummonCreature(NPC_NERUBAR_WEBWEAVER, 4228.79f, 2510.36f, 256.0f, 3.577f);
            me->SummonCreature(NPC_NERUBAR_CHAMPION, 4228.34f, 2458.20f, 256.0f, 2.642f);
            me->SummonCreature(NPC_NERUBAR_WEBWEAVER, 4207.54f, 2437.18f, 256.0f, 2.073f);
            me->SummonCreature(NPC_NERUBAR_CHAMPION, 4156.20f, 2436.80f, 256.0f, 1.083f);
            me->SummonCreature(NPC_NERUBAR_WEBWEAVER, 4133.50f, 2459.28f, 256.0f, 0.483f);
            me->SummonCreature(NPC_NERUBAR_CHAMPION, 4134.28f, 2509.71f, 256.0f, 5.788f);
            me->SummonCreature(NPC_NERUBAR_WEBWEAVER, 4156.29f, 2532.19f, 256.0f, 5.187f);
        }

        void SpidersMoveDown()
        {
            for (SummonList::const_iterator itr = summons.begin(); itr != summons.end(); ++itr)
                if (Creature* spider = ObjectAccessor::GetCreature(*me, *itr))
                    if (spider->GetPositionZ() > 220.0f)
                    {
                        spider->CastSpell(spider, SPELL_WEB_BEAM2, false);
                        spider->GetMotionMaster()->MoveLand(POINT_ENTER_COMBAT, spider->GetPositionX(), spider->GetPositionY(), 213.03f, false);
                    }
        }

        void DoAction(int32 param) override
        {
            if (param == ACTION_START_GAUNTLET)
            {
                Talk(SAY_INIT);
                me->setActive(true);
                events.Reset();
                events.SetPhase(0);
                events.ScheduleEvent(EVENT_CHECK_FIGHT, 1s);
                events.ScheduleEvent(EVENT_GAUNTLET_PHASE1, 0ms);
                instance->SetBossState(DATA_SINDRAGOSA_GAUNTLET, IN_PROGRESS);
            }
        }

        void Reset() override
        {
            events.Reset();
            summons.DespawnAll();
            if (instance->GetBossState(DATA_SINDRAGOSA_GAUNTLET) != DONE)
            {
                instance->SetBossState(DATA_SINDRAGOSA_GAUNTLET, NOT_STARTED);
                SummonSpiders();
            }
        }

        void JustReachedHome() override
        {
            me->setActive(false);
        }

        void JustDied(Unit*) override
        {
            instance->SetBossState(DATA_SINDRAGOSA_GAUNTLET, DONE);
        }

        void JustSummoned(Creature* summon) override
        {
            summons.Summon(summon);
            if (summon->GetPositionZ() > 220.0f)
            {
                summon->SetDisableGravity(true);
                summon->SetWalk(true);
            }
        }

        void SummonedCreatureDies(Creature* summon, Unit*) override
        {
            summons.Despawn(summon);
            if (summon->GetEntry() != NPC_NERUBAR_BROODLING && summons.GetEntryCount(NPC_NERUBAR_BROODLING) == summons.size())
            {
                if (events.GetPhaseMask() == 0)
                {
                    events.SetPhase(1);
                    events.ScheduleEvent(EVENT_GAUNTLET_PHASE2, 0ms);
                }
                else if (events.GetPhaseMask() == 1)
                {
                    events.SetPhase(2);
                    events.ScheduleEvent(EVENT_GAUNTLET_PHASE3, 0ms);
                }
                else
                    me->KillSelf();
            }
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);
            switch (events.ExecuteEvent())
            {
                case EVENT_CHECK_FIGHT:
                    {
                        Map::PlayerList const& pList = me->GetMap()->GetPlayers();
                        for (Map::PlayerList::const_iterator itr = pList.begin(); itr != pList.end(); ++itr)
                        {
                            if (me->GetDistance(itr->GetSource()) > 100.0f || !itr->GetSource()->IsAlive() || itr->GetSource()->IsGameMaster())
                                continue;

                            events.ScheduleEvent(EVENT_CHECK_FIGHT, 1s);
                            return;
                        }

                        CreatureAI::EnterEvadeMode();
                        return;
                    }
                case EVENT_GAUNTLET_PHASE1:
                    ScheduleBroodlings();
                    SpidersMoveDown();
                    break;
                case EVENT_GAUNTLET_PHASE2:
                    ScheduleBroodlings();
                    SummonFrostwardens();
                    break;
                case EVENT_GAUNTLET_PHASE3:
                    ScheduleBroodlings();
                    SummonSpiders();
                    SpidersMoveDown();
                    break;
                case EVENT_SUMMON_BROODLING:
                    SummonBroodling();
                    break;
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_icc_gauntlet_controllerAI>(creature);
    }
};

class npc_icc_putricades_trap : public CreatureScript
{
public:
    npc_icc_putricades_trap() : CreatureScript("npc_icc_putricades_trap") { }

    struct npc_icc_putricades_trapAI : public NullCreatureAI
    {
        npc_icc_putricades_trapAI(Creature* creature) : NullCreatureAI(creature), summons(me)
        {
            instance = creature->GetInstanceScript();
        }

        SummonList summons;
        InstanceScript* instance;
        EventMap events;

        void DoAction(int32 param) override
        {
            if (param == ACTION_START_GAUNTLET)
            {
                me->setActive(true);
                events.Reset();
                events.ScheduleEvent(EVENT_CHECK_FIGHT, 1s);
                instance->SetData(DATA_PUTRICIDE_TRAP_STATE, IN_PROGRESS);
                me->CastSpell(me, SPELL_GIANT_INSECT_SWARM, true);

                for (uint8 i = 0; i < 60; ++i)
                    events.ScheduleEvent(EVENT_GAUNTLET_PHASE1, Seconds(i));
                events.ScheduleEvent(EVENT_GAUNTLET_PHASE2, 1min);
            }
        }

        void Reset() override
        {
            events.Reset();
            summons.DespawnAll();
            if (instance->GetData(DATA_PUTRICIDE_TRAP_STATE) != DONE)
                instance->SetData(DATA_PUTRICIDE_TRAP_STATE, NOT_STARTED);
        }

        void JustReachedHome() override
        {
            me->setActive(false);
        }

        void JustSummoned(Creature* summon) override
        {
            summons.Summon(summon);
            summon->CastSpell(summon, SPELL_LEAP_TO_A_RANDOM_LOCATION, true);
        }

        void SummonedCreatureDies(Creature* summon, Unit*) override
        {
            summons.Despawn(summon);
        }

        void UpdateAI(uint32 diff) override
        {
            events.Update(diff);
            switch (events.ExecuteEvent())
            {
                case EVENT_CHECK_FIGHT:
                    {
                        Map::PlayerList const& pList = me->GetMap()->GetPlayers();
                        for (Map::PlayerList::const_iterator itr = pList.begin(); itr != pList.end(); ++itr)
                        {
                            if (me->GetDistance(itr->GetSource()) > 100.0f || !itr->GetSource()->IsAlive() || itr->GetSource()->IsGameMaster())
                                continue;

                            events.ScheduleEvent(EVENT_CHECK_FIGHT, 1s);
                            return;
                        }

                        CreatureAI::EnterEvadeMode();
                        return;
                    }
                case EVENT_GAUNTLET_PHASE1:
                    {
                        std::list<Creature*> clist;
                        me->GetCreaturesWithEntryInRange(clist, 80.0f, NPC_INVISIBLE_STALKER);
                        // xinef: spell: 70484, some hack would be required, skip
                        for (std::list<Creature*>::const_iterator itr = clist.begin(); itr != clist.end(); ++itr)
                            me->SummonCreature(NPC_FLASH_EATING_INSECT, **itr, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 15000);
                        break;
                    }
                case EVENT_GAUNTLET_PHASE2:
                    instance->SetData(DATA_PUTRICIDE_TRAP_STATE, DONE);
                    me->RemoveAllAuras();
                    me->RemoveAllDynObjects();
                    break;
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetIcecrownCitadelAI<npc_icc_putricades_trapAI>(creature);
    }
};

class at_icc_gauntlet_event : public AreaTriggerScript
{
public:
    at_icc_gauntlet_event() : AreaTriggerScript("at_icc_gauntlet_event") { }

    bool OnTrigger(Player* player, AreaTrigger const* /*areaTrigger*/) override
    {
        if (InstanceScript* instance = player->GetInstanceScript())
            if (instance->GetBossState(DATA_SINDRAGOSA_GAUNTLET) == NOT_STARTED)
                if (Creature* gauntlet = instance->GetCreature(DATA_SINDRAGOSA_GAUNTLET_NPC))
                    gauntlet->AI()->DoAction(ACTION_START_GAUNTLET);

        return true;
    }
};

class at_icc_putricide_trap : public AreaTriggerScript
{
public:
    at_icc_putricide_trap() : AreaTriggerScript("at_icc_putricide_trap") { }

    bool OnTrigger(Player* player, AreaTrigger const* /*areaTrigger*/) override
    {
        if (InstanceScript* instance = player->GetInstanceScript())
            if (instance->GetData(DATA_PUTRICIDE_TRAP_STATE) == NOT_STARTED)
                if (Creature* trap = instance->GetCreature(DATA_PUTRICIDE_TRAP))
                    trap->AI()->DoAction(ACTION_START_GAUNTLET);

        return true;
    }
};

class at_icc_spire_frostwyrm : public OnlyOnceAreaTriggerScript
{
public:
    at_icc_spire_frostwyrm() : OnlyOnceAreaTriggerScript("at_icc_spire_frostwyrm") { }

    bool _OnTrigger(Player* player, AreaTrigger const* areaTrigger) override
    {
        if (player->GetInstanceScript()->GetPersistentData(DATA_SPIRE_FROSTWYRM) != DONE)
        {
            player->GetInstanceScript()->StorePersistentData(DATA_SPIRE_FROSTWYRM, DONE);
            const Position posHordeWyrm = { -375.538879f, 2120.774658f, 242.256775f, 3.714352f };
            const Position posAllianceWyrm = { -361.154358f, 2305.821289f, 244.771713f, 2.704335f };

            bool hordeSide = areaTrigger->entry == HORDE_AREATRIGGER || areaTrigger->entry == HORDE_AREATRIGGER + 1;

            if (Creature* frostwyrm = player->SummonCreature(NPC_SPIRE_FROSTWYRM, hordeSide ? posHordeWyrm : posAllianceWyrm))
            {
                frostwyrm->AI()->DoAction(areaTrigger->entry);
            }
        }

        return true;
    }
};

void AddSC_icecrown_citadel()
{
    new npc_highlord_tirion_fordring_lh();
    new npc_rotting_frost_giant();
    new npc_frost_freeze_trap();
    new npc_alchemist_adrianna();
    new boss_sister_svalna();
    new npc_crok_scourgebane();
    new npc_captain_arnath();
    new npc_captain_brandon();
    new npc_captain_grondel();
    new npc_captain_rupert();
    new npc_frostwing_vrykul();
    new npc_impaling_spear();
    new npc_arthas_teleport_visual();
    RegisterIcecrownCitadelCreatureAI(npc_icc_orb_controller);
    RegisterIcecrownCitadelCreatureAI(npc_darkfallen_blood_knight);
    RegisterIcecrownCitadelCreatureAI(npc_darkfallen_noble);
    RegisterIcecrownCitadelCreatureAI(npc_vampiric_fiend);
    RegisterIcecrownCitadelCreatureAI(npc_darkfallen_archmage);
    RegisterIcecrownCitadelCreatureAI(npc_darkfallen_advisor);
    RegisterIcecrownCitadelCreatureAI(npc_darkfallen_tactician);
    RegisterGameObjectAI(go_empowering_blood_orb);
    RegisterGameObjectAI(go_lady_deathwhisper_elevator);
    RegisterSpellScript(spell_icc_empowered_blood);
    RegisterSpellScript(spell_icc_empowered_blood_3);
    RegisterSpellScript(spell_icc_siphon_essence);
    RegisterSpellScript(spell_darkfallen_blood_mirror);
    RegisterSpellScript(spell_generic_remove_empowered_blood);
    RegisterSpellScript(spell_icc_stoneform_aura);
    RegisterSpellScript(spell_icc_sprit_alarm);
    RegisterSpellScript(spell_icc_geist_alarm);
    RegisterSpellScript(spell_frost_giant_death_plague);
    RegisterSpellScript(spell_icc_harvest_blight_specimen);
    RegisterSpellScriptWithArgs(spell_trigger_spell_from_caster, "spell_svalna_caress_of_death", SPELL_IMPALING_SPEAR_KILL);

    RegisterSpellScript(spell_svalna_revive_champion);
    RegisterSpellScript(spell_svalna_remove_spear);
    RegisterSpellScript(spell_icc_soul_missile);
    new at_icc_saurfang_portal();
    new at_icc_shutdown_traps();
    new at_icc_start_blood_quickening();
    new at_icc_start_frostwing_gauntlet();

    // pussywizard below:
    RegisterSpellScript(spell_icc_web_wrap_aura);
    RegisterSpellScript(spell_stinky_precious_decimate);
    RegisterSpellScript(spell_icc_yf_frozen_orb_aura);
    RegisterSpellScript(spell_icc_yh_volley_aura);
    RegisterSpellScript(spell_icc_yd_summon_undead);
    RegisterSpellScript(spell_icc_shattered_bones);
    new npc_icc_skybreaker_hierophant();
    new npc_icc_skybreaker_marksman();
    new npc_icc_skybreaker_vicar();
    new npc_icc_skybreaker_luminary();
    new npc_icc_valkyr_herald();
    new npc_icc_severed_essence();
    RegisterIcecrownCitadelCreatureAI(npc_icc_spire_frostwyrm);
    new npc_icc_vengeful_fleshreaper();
    new npc_icc_buff_switcher();
    new npc_icc_nerubar_broodkeeper();
    new npc_icc_gauntlet_controller();
    new npc_icc_putricades_trap();
    new at_icc_gauntlet_event();
    new at_icc_putricide_trap();
    new at_icc_spire_frostwyrm();
}
