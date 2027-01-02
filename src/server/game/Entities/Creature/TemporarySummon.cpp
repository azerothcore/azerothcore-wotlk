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

#include "TemporarySummon.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Pet.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "ScriptMgr.h"
#include "TotemPackets.h"

TempSummon::TempSummon(SummonPropertiesEntry const* properties, ObjectGuid owner) :
    Creature(), m_Properties(properties), m_type(TEMPSUMMON_MANUAL_DESPAWN),
    m_timer(0), m_lifetime(0), _visibleBySummonerOnly(false)
{
    if (owner)
    {
        m_summonerGUID = owner;
    }

    m_unitTypeMask |= UNIT_MASK_SUMMON;
}

WorldObject* TempSummon::GetSummoner() const
{
    return m_summonerGUID ? ObjectAccessor::GetWorldObject(*this, m_summonerGUID) : nullptr;
}

Unit* TempSummon::GetSummonerUnit() const
{
    if (WorldObject* summoner = GetSummoner())
    {
        return summoner->ToUnit();
    }

    return nullptr;
}

Creature* TempSummon::GetSummonerCreatureBase() const
{
    return m_summonerGUID ? ObjectAccessor::GetCreature(*this, m_summonerGUID) : nullptr;
}

GameObject* TempSummon::GetSummonerGameObject() const
{
    if (WorldObject* summoner = GetSummoner())
        return summoner->ToGameObject();
    return nullptr;
}

// a summon whose time is up stays until its hits that wait for the spell batch have landed (see SpellBatching.h)
void TempSummon::UnSummonAfterBatch()
{
    if (!HasBatchedSpells())
        UnSummon();
}

void TempSummon::Update(uint32 diff)
{
    Creature::Update(diff);

    if (m_deathState == DeathState::Dead)
    {
        UnSummonAfterBatch();
        return;
    }
    switch (m_type)
    {
        case TEMPSUMMON_MANUAL_DESPAWN:
        case TEMPSUMMON_DESPAWNED:
            break;
        case TEMPSUMMON_TIMED_DESPAWN:
            {
                if (m_timer <= diff)
                {
                    UnSummonAfterBatch();
                    return;
                }

                m_timer -= diff;
                break;
            }
        case TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT:
            {
                if (!IsInCombat())
                {
                    if (m_timer <= diff)
                    {
                        UnSummonAfterBatch();
                        return;
                    }

                    m_timer -= diff;
                }
                else if (m_timer != m_lifetime)
                    m_timer = m_lifetime;

                break;
            }
        case TEMPSUMMON_TIMED_DESPAWN_OOC_ALIVE:
            {
                if (!IsInCombat() && m_deathState != DeathState::Corpse)
                {
                    if (m_timer <= diff)
                    {
                        UnSummonAfterBatch();
                        return;
                    }

                    m_timer -= diff;
                }
                else if (m_timer != m_lifetime)
                    m_timer = m_lifetime;

                break;
            }
        case TEMPSUMMON_CORPSE_TIMED_DESPAWN:
            {
                if (m_deathState == DeathState::Corpse)
                {
                    if (m_timer <= diff)
                    {
                        UnSummonAfterBatch();
                        return;
                    }

                    m_timer -= diff;
                }
                break;
            }
        case TEMPSUMMON_CORPSE_DESPAWN:
            {
                // if m_deathState is DEAD, CORPSE was skipped
                if (m_deathState == DeathState::Corpse)
                {
                    UnSummonAfterBatch();
                    return;
                }

                break;
            }
        case TEMPSUMMON_DEAD_DESPAWN:
            {
                break;
            }
        case TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN:
            {
                // if m_deathState is DEAD, CORPSE was skipped
                if (m_deathState == DeathState::Corpse)
                {
                    UnSummonAfterBatch();
                    return;
                }

                if (!IsInCombat())
                {
                    if (m_timer <= diff)
                    {
                        UnSummonAfterBatch();
                        return;
                    }
                    else
                        m_timer -= diff;
                }
                else if (m_timer != m_lifetime)
                    m_timer = m_lifetime;
                break;
            }
        case TEMPSUMMON_TIMED_OR_DEAD_DESPAWN:
            {
                if (!IsInCombat() && IsAlive())
                {
                    if (m_timer <= diff)
                    {
                        UnSummonAfterBatch();
                        return;
                    }
                    else
                        m_timer -= diff;
                }
                else if (m_timer != m_lifetime)
                    m_timer = m_lifetime;
                break;
            }
        default:
            UnSummon();
            LOG_ERROR("entities.unit", "Temporary summoned creature (entry: {}) have unknown type {} of ", GetEntry(), m_type);
            break;
    }
}

void TempSummon::InitStats(uint32 duration)
{
    ASSERT(!IsPet());

    Unit* owner = GetSummonerUnit();
    if (owner)
        if (Player* player = owner->ToPlayer())
            sScriptMgr->OnPlayerBeforeTempSummonInitStats(player, this, duration);

    m_timer = duration;
    m_lifetime = duration;

    if (m_type == TEMPSUMMON_MANUAL_DESPAWN)
        m_type = (duration == 0) ? TEMPSUMMON_DEAD_DESPAWN : TEMPSUMMON_TIMED_DESPAWN;

    if (owner)
    {
        if (IsTrigger() && m_spells[0])
        {
            SetFaction(owner->GetFaction());
            SetLevel(owner->GetLevel());
            if (owner->IsPlayer())
                m_ControlledByPlayer = true;
        }

        if (owner->IsPlayer())
            m_CreatedByPlayer = true;
    }

    if (!m_Properties)
        return;

    if (owner)
    {
        if (uint32 slot = m_Properties->Slot)
        {
            // a totem reports itself, with the duration it really uses
            if (owner->IsPlayer() && slot >= SUMMON_SLOT_TOTEM_FIRE && slot < MAX_TOTEM_SLOT && !IsTotem())
                SendTotemCreated(owner->ToPlayer(), duration);

            if (owner->m_SummonSlot[slot] && owner->m_SummonSlot[slot] != GetGUID())
            {
                Creature* oldSummon = GetMap()->GetCreature(owner->m_SummonSlot[slot]);
                if (oldSummon && oldSummon->IsSummon())
                    oldSummon->ToTempSummon()->UnSummon();
            }
            owner->m_SummonSlot[slot] = GetGUID();
        }
    }

    if (m_Properties->Faction)
        SetFaction(m_Properties->Faction);
    else if (m_Properties->Flags & SUMMON_PROP_FLAG_USE_SUMMONER_FACTION)
    {
        if (owner)
            SetFaction(owner->GetFaction());
    }
    else if (IsVehicle() && owner) // properties should be vehicle
        SetFaction(owner->GetFaction());
}

// The client shows every summon in a totem slot on its totem frame, such as a death knight's ghoul. It needs the packet
// before the summon is added to the world and before the old summon of the slot is removed.
void TempSummon::SendTotemCreated(Player* owner, uint32 duration) const
{
    WorldPackets::Totem::TotemCreated data;
    data.Totem = GetGUID();
    data.Slot = m_Properties->Slot - SUMMON_SLOT_TOTEM_FIRE;
    data.Duration = duration;
    data.SpellID = GetUInt32Value(UNIT_CREATED_BY_SPELL);
    owner->SendDirectMessage(data.Write());
}

void TempSummon::InitSummon()
{
    WorldObject* owner = GetSummoner();
    if (owner)
    {
        if (owner->IsCreature())
        {
            if (owner->ToCreature()->IsAIEnabled)
            {
                owner->ToCreature()->AI()->JustSummoned(this);
            }
        }
        else if (owner->IsGameObject())
        {
            if (owner->ToGameObject()->AI())
            {
                owner->ToGameObject()->AI()->JustSummoned(this);
            }
        }

        if (IsAIEnabled)
            AI()->IsSummonedBy(owner);
    }
}

void TempSummon::UpdateObjectVisibilityOnCreate()
{
    WorldObject::UpdateObjectVisibility(true);
}

void TempSummon::SetTempSummonType(TempSummonType type)
{
    m_type = type;
}

void TempSummon::UnSummon(Milliseconds msTime)
{
    if (msTime > 0ms)
    {
        ForcedUnsummonDelayEvent* pEvent = new ForcedUnsummonDelayEvent(*this);
        m_Events.AddEventAtOffset(pEvent, msTime);
        return;
    }

    // Dont allow to call this function twice (possible)
    if (m_type == TEMPSUMMON_DESPAWNED)
        return;
    SetTempSummonType(TEMPSUMMON_DESPAWNED);

    //ASSERT(!IsPet());
    if (IsPet())
    {
        ToPet()->Remove(PET_SAVE_NOT_IN_SLOT);
        ASSERT(!IsInWorld());
        return;
    }

    if (WorldObject* owner = GetSummoner())
    {
        if (owner->IsCreature() && owner->ToCreature()->IsAIEnabled)
            owner->ToCreature()->AI()->SummonedCreatureDespawn(this);
        else if (owner->IsGameObject() && owner->ToGameObject()->AI())
            owner->ToGameObject()->AI()->SummonedCreatureDespawn(this);
    }

    AddObjectToRemoveList();
}

bool ForcedUnsummonDelayEvent::Execute(uint64 /*e_time*/, uint32 /*p_time*/)
{
    // its hits that wait for the spell batch land first (see SpellBatching.h)
    if (m_owner.HasBatchedSpells())
    {
        m_owner.m_Events.AddEvent(this, m_owner.m_Events.CalculateTime(1), false);
        return false;
    }

    m_owner.UnSummon();
    return true;
}

void TempSummon::RemoveFromWorld()
{
    if (!IsInWorld())
        return;

    if (m_Properties)
        if (uint32 slot = m_Properties->Slot)
            if (Unit* owner = GetSummonerUnit())
                if (owner->m_SummonSlot[slot] == GetGUID())
                    owner->m_SummonSlot[slot].Clear();

    //if (GetOwnerGUID())
    //    LOG_ERROR("entities.unit", "Unit {} has owner guid when removed from world", GetEntry());

    Creature::RemoveFromWorld();
}

std::string TempSummon::GetDebugInfo() const
{
    std::stringstream sstr;
    sstr << Creature::GetDebugInfo() << "\n"
        << std::boolalpha
        << "TempSummonType : " << std::to_string(GetSummonType()) << " Summoner: " << GetSummonerGUID().ToString();
    return sstr.str();
}

Minion::Minion(SummonPropertiesEntry const* properties, ObjectGuid owner) : TempSummon(properties, owner)
    , m_owner(owner)
{
    ASSERT(m_owner);
    m_unitTypeMask |= UNIT_MASK_MINION;
    m_followAngle = PET_FOLLOW_ANGLE;
}

void Minion::InitStats(uint32 duration)
{
    TempSummon::InitStats(duration);

    SetReactState(REACT_PASSIVE);

    if (Unit* owner = GetOwner())
    {
        SetCreatorGUID(owner->GetGUID());
        SetFaction(owner->GetFaction());
        owner->SetMinion(this, true);
    }
}

void Minion::RemoveFromWorld()
{
    if (!IsInWorld())
        return;

    if (Unit* owner = GetOwner())
    {
        // the autocast state the player chose has to outlive the summon, so record it while it still exists
        SavePetAutocast(owner->ToPlayer(), this);

        owner->SetMinion(this, false);
    }

    TempSummon::RemoveFromWorld();
}

Unit* Minion::GetOwner() const
{
    return ObjectAccessor::GetUnit(*this, m_owner);
}

bool Minion::IsGuardianPet() const
{
    return IsPet() || (m_Properties && m_Properties->Category == SUMMON_CATEGORY_PET);
}

void Minion::setDeathState(DeathState s, bool despawn)
{
    Creature::setDeathState(s, despawn);
    if (s == DeathState::JustDied && IsGuardianPet())
        if (Unit* owner = GetOwner())
            if (Player* player = owner->ToPlayer())
            {
                if (player->GetMinionGUID() == GetGUID())
                {
                    for (Unit* controlled : player->m_Controlled)
                    {
                        if (controlled->IsAlive() && controlled->GetEntry() == GetEntry())
                        {
                            player->SetMinionGUID(controlled->GetGUID());
                            player->SetPetGUID(controlled->GetGUID());
                            if (!player->GetCharmGUID())
                            {
                                player->CharmSpellInitialize();
                                player->ResendGroupPet();
                            }

                            break;
                        }
                    }
                }
                else if (!player->GetCharmGUID() && HasUnitTypeMask(UNIT_MASK_CONTROLLABLE_GUARDIAN))
                {
                    if (Unit* first = player->GetFirstControlled(); first && first->GetEntry() == GetEntry())
                        player->SendPetGUIDs();
                }
            }
}

std::string Minion::GetDebugInfo() const
{
    std::stringstream sstr;
    sstr << TempSummon::GetDebugInfo() << "\n"
        << std::boolalpha
        << "Owner: " << (GetOwner() ? GetOwner()->GetGUID().ToString() : "");
    return sstr.str();
}

Guardian::Guardian(SummonPropertiesEntry const* properties, ObjectGuid owner) : Minion(properties, owner)
{
    m_unitTypeMask |= UNIT_MASK_GUARDIAN;
    if (properties && (properties->Type == SUMMON_TYPE_PET || properties->Category == SUMMON_CATEGORY_PET))
    {
        m_unitTypeMask |= UNIT_MASK_CONTROLLABLE_GUARDIAN;
        InitCharmInfo();
    }
}

void Guardian::InitStats(uint32 duration)
{
    Minion::InitStats(duration);

    if (Unit* m_owner = GetOwner())
    {
        InitStatsForLevel(m_owner->GetLevel());

        if (m_owner->IsPlayer() && HasUnitTypeMask(UNIT_MASK_CONTROLLABLE_GUARDIAN))
        {
            m_charmInfo->InitCharmCreateSpells();
            ApplySavedPetAutocast(m_owner->ToPlayer(), this);
        }
    }

    SetReactState(REACT_AGGRESSIVE);
}

void Guardian::InitSummon()
{
    TempSummon::InitSummon();

    if (Unit* owner = GetOwner())
    {
        if (Player* player = owner->ToPlayer(); player && !player->GetCharmGUID())
        {
            if (player->GetMinionGUID() == GetGUID())
                player->CharmSpellInitialize();
            else if (HasUnitTypeMask(UNIT_MASK_CONTROLLABLE_GUARDIAN))
                if (Unit* first = player->GetFirstControlled(); first && first->GetEntry() == GetEntry())
                    player->SendPetGUIDs();
        }
    }
}

std::string Guardian::GetDebugInfo() const
{
    std::stringstream sstr;
    sstr << Minion::GetDebugInfo();
    return sstr.str();
}

Puppet::Puppet(SummonPropertiesEntry const* properties, ObjectGuid owner) : Minion(properties, owner), m_owner(owner)
{
    ASSERT(owner.IsPlayer());
    m_unitTypeMask |= UNIT_MASK_PUPPET;
}

void Puppet::InitStats(uint32 duration)
{
    Minion::InitStats(duration);
    SetLevel(GetOwner()->GetLevel());
    SetReactState(REACT_PASSIVE);
}

void Puppet::InitSummon()
{
    Minion::InitSummon();
    if (!SetCharmedBy(GetOwner(), CHARM_TYPE_POSSESS))
    {
        if (Player* p = GetOwner())
            LOG_INFO("misc", "Puppet::InitSummon (A1) - {}, {}, {}, {}, {}, {}, {}, {}", p->GetGUID().ToString(), p->GetMapId(), p->GetInstanceId(), p->FindMap()->GetId(), p->IsInWorld() ? 1 : 0, p->IsDuringRemoveFromWorld() ? 1 : 0, p->GetMovementMgr().IsBeingTeleported() ? 1 : 0, p->isBeingLoaded() ? 1 : 0);
        else
        {
            LOG_INFO("misc", "Puppet::InitSummon (B1)");
            //ABORT();
        }
    }
}

void Puppet::Update(uint32 time)
{
    Minion::Update(time);
    //check if caster is channelling?
    if (IsInWorld())
    {
        if (!IsAlive())
        {
            UnSummon();
            /// @todo: why long distance .die does not remove it
        }
    }
}

void Puppet::RemoveFromWorld()
{
    if (!IsInWorld())
        return;

    RemoveCharmedBy(nullptr);
    Minion::RemoveFromWorld();
}

Player* Puppet::GetOwner() const
{
    return ObjectAccessor::GetPlayer(*this, m_owner);
}
