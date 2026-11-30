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

#include "dire_maul.h"
#include "CreatureScript.h"
#include "GameObjectAI.h"
#include "GameObjectScript.h"
#include "InstanceScript.h"
#include "Optional.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "TaskScheduler.h"
#include <algorithm>
#include <array>

enum DreadsteedTexts
{
    // J'eevee, groups 0-3 belong to the Scholomance event
    SAY_JEEVEE_FREEDOM          = 4,
    SAY_JEEVEE_BELL             = 5,
    SAY_JEEVEE_WHEEL            = 6,
    SAY_JEEVEE_CANDLE           = 7,
    SAY_JEEVEE_DUTIES_COMPLETE  = 8,

    // Xorothian Imp, Dread Guard
    EMOTE_PULLED_BACK           = 0
};

enum DreadsteedSpells
{
    SPELL_SPIRIT_SPAWN_OUT      = 17680,
    SPELL_FIX_RITUAL_NODE       = 23061,
    SPELL_RITUAL_BELL_AURA      = 23117,
    SPELL_BLACK_MARCH_BLESSING  = 23120,
    SPELL_JEEVEE_SUMMONS_OBJECT = 23140,
    SPELL_RITUAL_CANDLE_AURA    = 23226,
    SPELL_TELEPORT              = 29216
};

enum DreadsteedMisc
{
    PATH_JEEVEE_RITUAL          = 1450010,
    POINT_PEDESTAL              = 1,
    MAX_RITUAL_WAVES            = 9
};

static Position const RitualStartPos = { -37.9392f, 812.805f, -29.4525f, 4.81711f };
static Position const PedestalPos    = { -38.5f, 811.8f, -29.5f, 0.0f };
static Position const DreadsteedPos  = { -35.712f, 796.486f, -29.5359f, 1.90495f };

// The ritual gameobjects are DB spawns with a negative spawntimesecs: they only show while a respawn timer runs.
static void SpawnRitualObject(GameObject* go, uint32 duration)
{
    if (go->isSpawned())
        return;

    go->SetLootState(GO_READY);
    go->SetRespawnTime(duration);
}

static void DespawnRitualObject(GameObject* go)
{
    if (!go->isSpawned())
        return;

    // GO_JUST_DEACTIVATED only removes an unspawned-by-default object while it has a respawn delay
    go->SetRespawnDelay(1);

    if (go->getLootState() == GO_ACTIVATED)
        go->ResetDoorOrButton();
    else
        go->SetLootState(GO_JUST_DEACTIVATED);
}

static void DespawnRitualObjects(WorldObject* searcher, std::vector<uint32> const& entries)
{
    std::list<GameObject*> objects;
    searcher->GetGameObjectListWithEntryInGrid(objects, entries, 100.0f);

    for (GameObject* go : objects)
        DespawnRitualObject(go);
}

// The ring portals stand above the floor; the one on the circle floor opens for the Xorothian Dreadsteed only
static bool IsFloorPortal(GameObject const* portal)
{
    return portal->GetPositionZ() <= -29.0f;
}

struct npc_jeevee_dire_maul : public ScriptedAI
{
    npc_jeevee_dire_maul(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _summonerGUID = summoner->GetGUID();
        me->GetMotionMaster()->MoveWaypoint(PATH_JEEVEE_RITUAL, false);

        scheduler.Schedule(40s, [this](TaskContext context)
        {
            Talk(SAY_JEEVEE_DUTIES_COMPLETE, ObjectAccessor::GetPlayer(*me, _summonerGUID));

            context.Schedule(1s, [this](TaskContext /*context*/)
            {
                if (Player* player = ObjectAccessor::GetPlayer(*me, _summonerGUID))
                    me->SetFacingToObject(player);
            });
        });
    }

    void WaypointReached(uint32 nodeId, uint32 pathId) override
    {
        if (pathId != PATH_JEEVEE_RITUAL)
            return;

        switch (nodeId)
        {
            case 1:
                scheduler.Schedule(2s, [this](TaskContext /*context*/)
                {
                    Talk(SAY_JEEVEE_FREEDOM);
                }).Schedule(7s, [this](TaskContext /*context*/)
                {
                    Talk(SAY_JEEVEE_BELL);
                });
                break;
            case 2:
                PlaceRitualObject(GO_BELL_OF_DETHMOORA, 410, SAY_JEEVEE_WHEEL);
                break;
            case 3:
                PlaceRitualObject(GO_WHEEL_OF_THE_BLACK_MARCH, 900, SAY_JEEVEE_CANDLE);
                break;
            case 4:
                PlaceRitualObject(GO_DOOMSDAY_CANDLE, 900);
                break;
            case 5:
                scheduler.Schedule(5s, [this](TaskContext /*context*/)
                {
                    DoCastSelf(SPELL_SPIRIT_SPAWN_OUT);
                }).Schedule(6s, [this](TaskContext /*context*/)
                {
                    me->DespawnOrUnsummon();
                });
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }

private:
    void PlaceRitualObject(uint32 entry, uint32 duration, Optional<uint8> textId = {})
    {
        scheduler.Schedule(1s, [this](TaskContext /*context*/)
        {
            DoCastSelf(SPELL_JEEVEE_SUMMONS_OBJECT);
        }).Schedule(3s, [this, entry, duration](TaskContext /*context*/)
        {
            if (GameObject* go = me->FindNearestGameObject(entry, 30.0f))
            {
                SpawnRitualObject(go, duration);
                // Keeps the object spawned when the ritual deactivates it; it is despawned when the ritual ends
                go->SetRespawnDelay(0);
            }
        }).Schedule(4s, [this, entry](TaskContext /*context*/)
        {
            if (GameObject* go = me->FindNearestGameObject(entry, 30.0f))
                go->Use(me);
        });

        if (textId)
        {
            scheduler.Schedule(5s, [this, textId](TaskContext /*context*/)
            {
                Talk(*textId);
            });
        }
    }

    ObjectGuid _summonerGUID;
};

struct npc_warlock_mount_ritual : public ScriptedAI
{
    npc_warlock_mount_ritual(Creature* creature) : ScriptedAI(creature), _summons(creature), _wave(0) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);

        scheduler.Schedule(48s, [this](TaskContext /*context*/)
        {
            if (GameObject* circle = me->FindNearestGameObject(GO_WARLOCK_RITUAL_CIRCLE, 10.0f))
                SpawnRitualObject(circle, 900);

            std::list<GameObject*> portals;
            me->GetGameObjectListWithEntryInGrid(portals, GO_DREADSTEED_PORTAL, 100.0f);
            for (GameObject* portal : portals)
            {
                if (!IsFloorPortal(portal))
                    SpawnRitualObject(portal, 380);
            }
        }).Schedule(49s, [this](TaskContext context)
        {
            SummonWave();

            if (_wave < MAX_RITUAL_WAVES)
                context.Repeat(45s);
            else
            {
                context.Schedule(17500ms, [this](TaskContext /*context*/)
                {
                    FinishRitual();
                });
            }
        }).Schedule(70s, [this](TaskContext context)
        {
            DeactivateRitualObject();
            context.Repeat(30s, 45s);
        }).Schedule(1s, [this](TaskContext context)
        {
            if (HasRitualFailed())
            {
                FailRitual();
                return;
            }

            context.Repeat(1s);
        });
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == NPC_JEEVEE)
            _jeeveeGUID = guid;
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        summon->SetHomePosition(PedestalPos);
        summon->SetWanderDistance(15.0f);
        summon->SetDefaultMovementType(RANDOM_MOTION_TYPE);
        summon->GetMotionMaster()->MovePoint(POINT_PEDESTAL, PedestalPos);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void SummonMovementInform(Creature* summon, uint32 motionType, uint32 point) override
    {
        if (motionType == POINT_MOTION_TYPE && point == POINT_PEDESTAL)
            summon->GetMotionMaster()->MoveRandom(15.0f);
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }

private:
    void SummonWave()
    {
        ++_wave;
        me->SummonCreatureGroup(_wave);

        std::list<GameObject*> symbolList;
        me->GetGameObjectListWithEntryInGrid(symbolList, { GO_MOUNT_QUEST_SYMBOL_1, GO_MOUNT_QUEST_SYMBOL_2, GO_MOUNT_QUEST_SYMBOL_3 }, 30.0f);

        std::vector<GameObject*> symbols(symbolList.begin(), symbolList.end());
        std::sort(symbols.begin(), symbols.end(), [](GameObject const* a, GameObject const* b)
        {
            return a->GetSpawnId() < b->GetSpawnId();
        });

        if (_wave <= symbols.size())
            SpawnRitualObject(symbols[_wave - 1], 900);
    }

    std::array<GameObject*, 3> GetRitualObjects() const
    {
        return { me->FindNearestGameObject(GO_BELL_OF_DETHMOORA, 30.0f),
                 me->FindNearestGameObject(GO_WHEEL_OF_THE_BLACK_MARCH, 30.0f),
                 me->FindNearestGameObject(GO_DOOMSDAY_CANDLE, 30.0f) };
    }

    void DeactivateRitualObject()
    {
        std::array<GameObject*, 3> objects = GetRitualObjects();

        // Start from a random object and fall through to the next one still active
        uint32 start = urand(0, 2);
        for (uint32 i = 0; i < objects.size(); ++i)
        {
            GameObject* go = objects[(start + i) % objects.size()];
            if (go && go->getLootState() == GO_ACTIVATED)
            {
                go->ResetDoorOrButton();
                break;
            }
        }
    }

    bool HasRitualFailed() const
    {
        // While J'eevee sets up the circle the ritual only fails when every player has left
        if (Creature* jeevee = ObjectAccessor::GetCreature(*me, _jeeveeGUID))
            if (jeevee->IsAlive())
                return !me->GetMap()->GetPlayersCountExceptGMs();

        std::array<GameObject*, 3> objects = GetRitualObjects();
        return std::all_of(objects.begin(), objects.end(), [](GameObject const* go)
        {
            return go && go->getLootState() != GO_ACTIVATED;
        });
    }

    void FailRitual()
    {
        scheduler.CancelAll();
        _summons.DespawnAll();

        // Otherwise J'eevee keeps walking her path and relights the objects
        if (Creature* jeevee = ObjectAccessor::GetCreature(*me, _jeeveeGUID))
            jeevee->DespawnOrUnsummon();

        DespawnRitualObjects(me, { GO_WARLOCK_RITUAL_CIRCLE, GO_MOUNT_QUEST_SYMBOL_1, GO_MOUNT_QUEST_SYMBOL_2,
            GO_MOUNT_QUEST_SYMBOL_3, GO_WHEEL_OF_THE_BLACK_MARCH, GO_DOOMSDAY_CANDLE, GO_BELL_OF_DETHMOORA,
            GO_DREADSTEED_PORTAL });

        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(TYPE_DREADSTEED, FAIL);

        me->DespawnOrUnsummon();
    }

    void FinishRitual()
    {
        scheduler.CancelAll();

        _summons.DoForAllSummons([](WorldObject* summon)
        {
            if (Creature* demon = summon->ToCreature())
            {
                if (!demon->IsAlive())
                    return;

                demon->CastSpell(demon, SPELL_TELEPORT, true);
                demon->AI()->Talk(EMOTE_PULLED_BACK);
                demon->DespawnOrUnsummon(1s);
            }
        });

        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(TYPE_DREADSTEED, SPECIAL);

        me->DespawnOrUnsummon();
    }

    SummonList _summons;
    ObjectGuid _jeeveeGUID;
    uint8 _wave;
};

// 179672 - Wheel of the Black March, 179673 - Doomsday Candle, 179674 - Bell of Dethmoora
struct go_dreadsteed_ritual_object : public GameObjectAI
{
    go_dreadsteed_ritual_object(GameObject* go) : GameObjectAI(go) { }

    void OnStateChanged(uint32 state, Unit* /*unit*/) override
    {
        if (state == GO_ACTIVATED)
        {
            _scheduler.Schedule(1ms, [this](TaskContext context)
            {
                me->CastSpell(nullptr, GetRitualSpell());
                context.Repeat(6s);
            });
        }
        else if (state == GO_JUST_DEACTIVATED)
            _scheduler.CancelAll();
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    uint32 GetRitualSpell() const
    {
        switch (me->GetEntry())
        {
            case GO_BELL_OF_DETHMOORA:
                return SPELL_RITUAL_BELL_AURA;
            case GO_WHEEL_OF_THE_BLACK_MARCH:
                return SPELL_BLACK_MARCH_BLESSING;
            default:
                return SPELL_RITUAL_CANDLE_AURA;
        }
    }

    TaskScheduler _scheduler;
};

// 23136 - Release J'eevee
class spell_dire_maul_release_jeevee : public SpellScript
{
    PrepareSpellScript(spell_dire_maul_release_jeevee);

    SpellCastResult CheckCast()
    {
        InstanceScript* instance = GetCaster()->GetInstanceScript();
        if (!instance)
            return SPELL_FAILED_NOT_HERE;

        uint32 state = instance->GetData(TYPE_DREADSTEED);
        if (state != NOT_STARTED && state != FAIL)
            return SPELL_FAILED_NOT_READY;

        return SPELL_CAST_OK;
    }

    void HandleSendEvent(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* caster = GetCaster();
        InstanceScript* instance = caster->GetInstanceScript();
        if (!instance)
            return;

        Creature* ritual = caster->SummonCreature(NPC_WARLOCK_MOUNT_RITUAL, RitualStartPos, TEMPSUMMON_DEAD_DESPAWN);
        Creature* jeevee = caster->SummonCreature(NPC_JEEVEE, RitualStartPos, TEMPSUMMON_DEAD_DESPAWN);
        if (ritual && jeevee)
            ritual->AI()->SetGUID(jeevee->GetGUID(), NPC_JEEVEE);

        instance->SetData(TYPE_DREADSTEED, IN_PROGRESS);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dire_maul_release_jeevee::CheckCast);
        OnEffectHit += SpellEffectFn(spell_dire_maul_release_jeevee::HandleSendEvent, EFFECT_0, SPELL_EFFECT_SEND_EVENT);
    }
};

// 23152 - Summon Xorothian Dreadsteed
class spell_dire_maul_summon_xorothian_dreadsteed : public SpellScript
{
    PrepareSpellScript(spell_dire_maul_summon_xorothian_dreadsteed);

    SpellCastResult CheckCast()
    {
        InstanceScript* instance = GetCaster()->GetInstanceScript();
        if (!instance)
            return SPELL_FAILED_NOT_HERE;

        if (instance->GetData(TYPE_DREADSTEED) != SPECIAL)
            return SPELL_FAILED_NOT_READY;

        return SPELL_CAST_OK;
    }

    void HandleSendEvent(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* caster = GetCaster();
        InstanceScript* instance = caster->GetInstanceScript();
        if (!instance)
            return;

        std::list<GameObject*> portals;
        caster->GetGameObjectListWithEntryInGrid(portals, GO_DREADSTEED_PORTAL, 100.0f);
        auto itr = std::find_if(portals.begin(), portals.end(), IsFloorPortal);
        if (itr == portals.end())
            return;

        GameObject* portal = *itr;

        instance->SetData(TYPE_DREADSTEED, DONE);
        SpawnRitualObject(portal, 15);

        portal->m_Events.AddEventAtOffset([portal]
        {
            DespawnRitualObjects(portal, { GO_WARLOCK_RITUAL_CIRCLE, GO_WHEEL_OF_THE_BLACK_MARCH, GO_DOOMSDAY_CANDLE,
                GO_BELL_OF_DETHMOORA });
        }, 1s);

        portal->m_Events.AddEventAtOffset([portal]
        {
            portal->SummonCreature(NPC_XOROTHIAN_DREADSTEED, DreadsteedPos, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 9000000);
        }, 6s);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dire_maul_summon_xorothian_dreadsteed::CheckCast);
        OnEffectHit += SpellEffectFn(spell_dire_maul_summon_xorothian_dreadsteed::HandleSendEvent, EFFECT_0, SPELL_EFFECT_SEND_EVENT);
    }
};

// 23061 - Fix Ritual Node
class spell_dire_maul_fix_ritual_node : public SpellScript
{
    PrepareSpellScript(spell_dire_maul_fix_ritual_node);

    void HandleOpenLock(SpellEffIndex effIndex)
    {
        // Reactivates the Bell, Wheel or Candle instead of opening a loot window
        PreventHitDefaultEffect(effIndex);

        if (GameObject* go = GetHitGObj())
            go->Use(GetCaster());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dire_maul_fix_ritual_node::HandleOpenLock, EFFECT_0, SPELL_EFFECT_OPEN_LOCK);
    }
};

// 23226 - Ritual Candle Aura
class spell_dire_maul_ritual_candle_aura : public SpellScript
{
    PrepareSpellScript(spell_dire_maul_ritual_candle_aura);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The candle only burns the demons attacking the circle, never the players or the ritual controller
        targets.remove_if([](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            if (!unit || unit->HasUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED))
                return true;

            Creature const* creature = unit->ToCreature();
            return creature && creature->IsTrigger();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dire_maul_ritual_candle_aura::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

void AddSC_dire_maul()
{
    RegisterDireMaulCreatureAI(npc_jeevee_dire_maul);
    RegisterDireMaulCreatureAI(npc_warlock_mount_ritual);
    RegisterGameObjectAI(go_dreadsteed_ritual_object);
    RegisterSpellScript(spell_dire_maul_release_jeevee);
    RegisterSpellScript(spell_dire_maul_summon_xorothian_dreadsteed);
    RegisterSpellScript(spell_dire_maul_fix_ritual_node);
    RegisterSpellScript(spell_dire_maul_ritual_candle_aura);
}
