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

#include "Common.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "DatabaseEnv.h"
#include "GameObjectAI.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellDefines.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "TotemPackets.h"
#include "Unit.h"
#include "Vehicle.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace
{
constexpr float MAX_PROJECTILE_OFFSET = 5.0f;
constexpr float MAX_PROJECTILE_Z_OFFSET = 10.0f;

bool HasTrajectoryTarget(SpellInfo const* spellInfo)
{
    if (!spellInfo)
        return false;

    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
    {
        if (effect.IsEffect() &&
            (effect.TargetA.GetTarget() == TARGET_DEST_TRAJ || effect.TargetB.GetTarget() == TARGET_DEST_TRAJ))
            return true;
    }

    return false;
}

bool CanCancelAura(SpellInfo const* spellInfo)
{
    return !spellInfo->HasAttribute(SPELL_ATTR0_NO_AURA_CANCEL) &&
        spellInfo->IsPositive() &&
        !spellInfo->IsPassive();
}

bool IsScaleEffect(AuraEffect const* effect)
{
    return effect->GetAuraType() == SPELL_AURA_MOD_SCALE || effect->GetAuraType() == SPELL_AURA_MOD_SCALE_2;
}

// Stances allow every item; other forms only what their flags or the item's flag allow
bool CanUseItemInShapeshiftForm(Player const* player, ItemTemplate const* proto)
{
    SpellShapeshiftFormEntry const* form = sSpellShapeshiftFormStore.LookupEntry(player->GetShapeshiftForm());
    if (!form || (form->flags1 & (SHAPESHIFT_FLAG_STANCE | SHAPESHIFT_FLAG_CAN_USE_ITEMS)))
        return true;

    if ((form->flags1 & SHAPESHIFT_FLAG_CAN_USE_EQUIPPED_ITEMS) && proto->InventoryType != INVTYPE_NON_EQUIP)
        return true;

    return proto->HasFlag(ITEM_FLAG_USE_WHEN_SHAPESHIFTED);
}

// Items in arenas follow the rules of the client
bool CanUseItemInArena(ItemTemplate const* proto)
{
    if (proto->HasFlag(ITEM_FLAG_IGNORE_DEFAULT_ARENA_RESTRICTIONS))
        return true;

    if (proto->HasFlag(ITEM_FLAG_NOT_USEABLE_IN_ARENA) || proto->Bonding == BIND_QUEST_ITEM)
        return false;

    for (_Spell const& itemSpell : proto->Spells)
    {
        if (itemSpell.SpellId <= 0 || itemSpell.SpellTrigger != ITEM_SPELLTRIGGER_ON_USE)
            continue;

        if (itemSpell.SpellCharges < 0)
            return false;

        int32 cooldown = 0;
        int32 categoryCooldown = 0;
        if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(itemSpell.SpellId))
            SpellHistory::GetCooldownDurations(spellInfo, proto->ItemId, &cooldown, nullptr, &categoryCooldown);

        int32 constexpr maxCooldown = 15 * MINUTE * IN_MILLISECONDS;
        return cooldown <= maxCooldown && categoryCooldown <= maxCooldown;
    }

    return true;
}

// Ends the cast in the client without an error message. The client keeps every cast it sent pending, with its action
// button lit, until the server answers it.
void SendUnreportedCastFailure(Player* player, uint32 spellId, uint8 castCount)
{
    if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId))
        Spell::SendCastResult(player, spellInfo, castCount, SPELL_FAILED_DONT_REPORT);
}

bool IsPointOnTrajectory(Position const& srcPos, Position const& dstPos, float elevation, float x, float y, float z)
{
    float const dx = dstPos.GetPositionX() - srcPos.GetPositionX();
    float const dy = dstPos.GetPositionY() - srcPos.GetPositionY();
    float const segLenSq = dx * dx + dy * dy;

    float t = 0.0f;
    float projX = srcPos.GetPositionX();
    float projY = srcPos.GetPositionY();
    if (segLenSq > 0.0f)
    {
        t = std::clamp(((x - srcPos.GetPositionX()) * dx + (y - srcPos.GetPositionY()) * dy) / segLenSq, 0.0f, 1.0f);
        projX += t * dx;
        projY += t * dy;
    }

    float const distFromSeg2dSq = (x - projX) * (x - projX) + (y - projY) * (y - projY);
    if (distFromSeg2dSq > MAX_PROJECTILE_OFFSET * MAX_PROJECTILE_OFFSET)
        return false;

    float expectedZ = srcPos.GetPositionZ();
    if (segLenSq > 0.0f)
    {
        float const dist2d = std::sqrt(segLenSq);
        float const distAlong = t * dist2d;
        float const dz = dstPos.GetPositionZ() - srcPos.GetPositionZ();
        float const tanElev = std::tan(elevation);
        float const b = std::isfinite(tanElev) ? std::clamp(tanElev, -100000.0f, 100000.0f) : 0.0f;
        float const a = (dz - dist2d * b) / segLenSq;
        if (a <= 0.0f)
            expectedZ += distAlong * (a * distAlong + b);
        else
            expectedZ += t * dz;
    }

    return std::fabs(z - expectedZ) <= MAX_PROJECTILE_Z_OFFSET;
}
}

void WorldSession::HandleEmbeddedMovement(WorldPacket& recvPacket)
{
    uint32 opcode = recvPacket.read<uint32>();
    if (opcode != MSG_MOVE_STOP)
    {
        recvPacket.rfinish();
        return;
    }

    recvPacket.SetOpcode(MSG_MOVE_STOP);
    HandleMovementOpcodes(recvPacket);
}

void WorldSession::HandleClientCastFlags(WorldPacket& recvPacket, uint8 castFlags, SpellCastTargets& targets, SpellInfo const* spellInfo)
{
    // some spell cast packet including more data (for projectiles?)
    if (castFlags & 0x02)
    {
        // not sure about these two
        float elevation, speed;
        recvPacket >> elevation;
        recvPacket >> speed;

        if (HasTrajectoryTarget(spellInfo) && SpellCastTargets::IsValidTrajectory(elevation, speed))
        {
            targets.SetElevation(elevation);
            targets.SetSpeed(speed);
        }

        uint8 hasMovementData;
        recvPacket >> hasMovementData;
        if (hasMovementData)
            HandleEmbeddedMovement(recvPacket);
    }
}

void WorldSession::HandleUseItemOpcode(WorldPacket& recvPacket)
{
    /// @todo: add targets.read() check
    Player* pUser = _player;

    uint8 bagIndex, slot, castFlags;
    uint8 castCount;                                       // next cast if exists (single or not)
    ObjectGuid itemGUID;
    uint32 glyphIndex;                                      // something to do with glyphs?
    uint32 spellId;                                         // casted spell id

    recvPacket >> bagIndex >> slot >> castCount >> spellId >> itemGUID >> glyphIndex >> castFlags;

    // ignore for remote control state, except when driving a vehicle whose seat allows the spell
    if (pUser->m_mover != pUser)
    {
        Vehicle* vehicle = !pUser->m_mover->IsPlayer() ? pUser->m_mover->GetVehicleKit() : nullptr;
        VehicleSeatEntry const* seat = vehicle ? vehicle->GetSeatForPassenger(pUser) : nullptr;
        SpellInfo const* seatSpellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!seat || pUser->isPossessing() || !seatSpellInfo || !seatSpellInfo->IsAllowedInVehicleSeat(seat))
        {
            SendUnreportedCastFailure(pUser, spellId, castCount);
            recvPacket.rfinish(); // prevent spam at ignore packet
            return;
        }
    }

    if (glyphIndex >= MAX_GLYPH_SLOT_INDEX)
    {
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, nullptr, nullptr);
        return;
    }

    Item* pItem = pUser->GetUseableItemByPos(bagIndex, slot);
    if (!pItem || pItem->GetGUID() != itemGUID)
    {
        // A queued use can find its item moved. The client ends the use only for an error that names the item
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, pUser->GetItemByGuid(itemGUID), nullptr);
        return;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);

    if (!spellInfo)
    {
        LOG_ERROR("network.opcode", "WORLD: unknown spell id {}", spellId);
        recvPacket.rfinish(); // prevent spam at ignore packet
        return;
    }

    // try queue spell if it can't be executed right now
    if (!_player->CanExecutePendingSpellCastRequest(spellInfo, pItem->GetEntry()))
        if (_player->CanRequestSpellCast(spellInfo, pItem->GetEntry()))
        {
            WorldPacket packetCopy(recvPacket); // Copy the packet
            packetCopy.rpos(0); // Reset read position to the start of the buffer.
            _player->SpellQueue.emplace_back(
                spellId,
                spellInfo->GetCategory(),
                castCount,
                std::move(packetCopy), // Move ownership of copied packet
                true, // itemCast
                pItem->GetEntry()
            );
            return;
        }

    LOG_DEBUG("network", "WORLD: CMSG_USE_ITEM packet, bagIndex: {}, slot: {}, castCount: {}, spellId: {}, Item: {}, glyphIndex: {}, data length = {}", bagIndex, slot, castCount, spellId, pItem->GetEntry(), glyphIndex, (uint32)recvPacket.size());

    ItemTemplate const* proto = pItem->GetTemplate();
    if (!proto)
    {
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, pItem, nullptr);
        return;
    }

    if (OverrideSpellDataEntry const* overrideSpells = pUser->GetOverrideSpellData())
    {
        if (!(overrideSpells->flags & OVERRIDE_SPELL_DATA_FLAG_ALLOW_ITEMS))
        {
            pUser->SendEquipError(EQUIP_ERR_CANT_DO_RIGHT_NOW, pItem, nullptr);
            return;
        }
    }

    // some item classes can be used only in equipped state
    if (proto->InventoryType != INVTYPE_NON_EQUIP && !pItem->IsEquipped())
    {
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, pItem, nullptr);
        return;
    }

    InventoryResult msg = pUser->CanUseItem(pItem);
    if (msg != EQUIP_ERR_OK)
    {
        pUser->SendEquipError(msg, pItem, nullptr);
        return;
    }

    if (!CanUseItemInShapeshiftForm(pUser, proto))
    {
        Spell::SendCastResult(pUser, spellInfo, castCount, SPELL_FAILED_NO_ITEMS_WHILE_SHAPESHIFTED);
        return;
    }

    if (pUser->InArena() && !CanUseItemInArena(proto))
    {
        pUser->SendEquipError(EQUIP_ERR_NOT_DURING_ARENA_MATCH, pItem, nullptr);
        return;
    }

    if (pUser->IsInCombat())
    {
        for (int i = 0; i < MAX_ITEM_PROTO_SPELLS; ++i)
        {
            if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(proto->Spells[i].SpellId))
            {
                if (!spellInfo->CanBeUsedInCombat())
                {
                    pUser->SendEquipError(EQUIP_ERR_NOT_IN_COMBAT, pItem, nullptr);
                    return;
                }
            }
        }
    }

    // check also  BIND_WHEN_PICKED_UP and BIND_QUEST_ITEM for .additem or .additemset case by GM (not binded at adding to inventory)
    if (pItem->GetTemplate()->Bonding == BIND_WHEN_USE || pItem->GetTemplate()->Bonding == BIND_WHEN_PICKED_UP || pItem->GetTemplate()->Bonding == BIND_QUEST_ITEM)
    {
        if (!pItem->IsSoulBound())
        {
            pItem->SetState(ITEM_CHANGED, pUser);
            pItem->SetBinding(true);
        }
    }

    SpellInfo const* itemSpellInfo = nullptr;
    for (uint8 i = 0; i < MAX_ITEM_PROTO_SPELLS; ++i)
    {
        if (proto->Spells[i].SpellTrigger == ITEM_SPELLTRIGGER_ON_USE && proto->Spells[i].SpellId > 0 && static_cast<uint32>(proto->Spells[i].SpellId) == spellId)
        {
            itemSpellInfo = spellInfo;
            break;
        }
    }

    SpellCastTargets targets;
    targets.Read(recvPacket, pUser);
    HandleClientCastFlags(recvPacket, castFlags, targets, itemSpellInfo);

    // Note: If script stop casting it must send appropriate data to client to prevent stuck item in gray state.
    if (!sScriptMgr->OnItemUse(pUser, pItem, targets))
    {
        // no script or script not process request by self
        pUser->CastItemUseSpell(pItem, targets, castCount, glyphIndex);
    }
}

void WorldSession::HandleOpenItemOpcode(WorldPacket& recvPacket)
{
    LOG_DEBUG("network", "WORLD: CMSG_OPEN_ITEM packet, data length = {}", (uint32)recvPacket.size());

    Player* pUser = _player;

    uint8 bagIndex, slot;

    recvPacket >> bagIndex >> slot;

    LOG_DEBUG("network.opcode", "bagIndex: {}, slot: {}", bagIndex, slot);

    Item* item = pUser->GetItemByPos(bagIndex, slot);
    if (!item)
    {
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, nullptr, nullptr);
        return;
    }

    // The client also waits for the loot of the item after CMSG_OPEN_ITEM. With the error alone it can't loot
    // anything else anymore, so every refusal sends a release too

    // ignore for remote control state
    if (pUser->m_mover != pUser)
    {
        pUser->SendEquipError(EQUIP_ERR_CANT_DO_RIGHT_NOW, item, nullptr);
        pUser->SendLootRelease(item->GetGUID());
        return;
    }

    if (!pUser->IsAlive())
    {
        pUser->SendEquipError(EQUIP_ERR_YOU_ARE_DEAD, item, nullptr);
        pUser->SendLootRelease(item->GetGUID());
        return;
    }

    if (OverrideSpellDataEntry const* overrideSpells = pUser->GetOverrideSpellData())
    {
        if (!(overrideSpells->flags & OVERRIDE_SPELL_DATA_FLAG_ALLOW_ITEMS))
        {
            pUser->SendEquipError(EQUIP_ERR_CANT_DO_RIGHT_NOW, item, nullptr);
            pUser->SendLootRelease(item->GetGUID());
            return;
        }
    }

    ItemTemplate const* proto = item->GetTemplate();
    if (!proto)
    {
        pUser->SendEquipError(EQUIP_ERR_ITEM_NOT_FOUND, item, nullptr);
        pUser->SendLootRelease(item->GetGUID());
        return;
    }

    // Verify that the bag is an actual bag or wrapped item that can be used "normally"
    if (!proto->HasFlag(ITEM_FLAG_HAS_LOOT) && !item->IsWrapped())
    {
        pUser->SendEquipError(EQUIP_ERR_CANT_DO_RIGHT_NOW, item, nullptr);
        pUser->SendLootRelease(item->GetGUID());
        LOG_ERROR("network.opcode", "Possible hacking attempt: Player {} [{}] tried to open item [{}, entry: {}] which is not openable!",
                       pUser->GetName(), pUser->GetGUID().ToString(), item->GetGUID().ToString(), proto->ItemId);
        return;
    }

    // locked item
    uint32 lockId = proto->LockID;
    if (lockId)
    {
        LockEntry const* lockInfo = sLockStore.LookupEntry(lockId);

        if (!lockInfo)
        {
            pUser->SendEquipError(EQUIP_ERR_ITEM_LOCKED, item, nullptr);
            pUser->SendLootRelease(item->GetGUID());
            LOG_ERROR("network.opcode", "WORLD::OpenItem: item [{}] has an unknown lockId: {}!", item->GetGUID().ToString(), lockId);
            return;
        }

        // was not unlocked yet
        if (item->IsLocked())
        {
            pUser->SendEquipError(EQUIP_ERR_ITEM_LOCKED, item, nullptr);
            pUser->SendLootRelease(item->GetGUID());
            return;
        }
    }

    if (sScriptMgr->OnPlayerBeforeOpenItem(pUser, item))
    {
        if (item->IsWrapped())// wrapped?
        {
            CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_GIFT_BY_ITEM);
            stmt->SetData(0, item->GetGUID().GetCounter());
            _queryProcessor.AddCallback(CharacterDatabase.AsyncQuery(stmt)
                .WithPreparedCallback(std::bind(&WorldSession::HandleOpenWrappedItemCallback, this, bagIndex, slot, item->GetGUID().GetCounter(), std::placeholders::_1)));
        }
        else
        {
            pUser->SendLoot(item->GetGUID(), LOOT_CORPSE);
        }
    }
}

void WorldSession::HandleOpenWrappedItemCallback(uint8 bagIndex, uint8 slot, ObjectGuid::LowType itemLowGUID, PreparedQueryResult result)
{
    if (!GetPlayer())
        return;

    Item* item = GetPlayer()->GetItemByPos(bagIndex, slot);
    if (!item)
        return;

    if (item->GetGUID().GetCounter() != itemLowGUID || !item->IsWrapped()) // during getting result, gift was swapped with another item
        return;

    if (!result)
    {
        LOG_ERROR("network", "Wrapped item {} don't have record in character_gifts table and will deleted", item->GetGUID().ToString());
        GetPlayer()->DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
        return;
    }

    Field* fields = result->Fetch();
    uint32 entry = fields[0].Get<uint32>();
    uint32 flags = fields[1].Get<uint32>();

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(entry);
    if (!proto)
        return;

    InventoryResult msg = GetPlayer()->CanTakeMoreSimilarItems(entry, item->GetCount());
    if (msg != EQUIP_ERR_OK)
    {
        GetPlayer()->SendEquipError(msg, item, nullptr, entry);
        return;
    }

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

    item->SetGuidValue(ITEM_FIELD_GIFTCREATOR, ObjectGuid::Empty);
    item->SetEntry(entry);
    item->SetUInt32Value(ITEM_FIELD_FLAGS, flags);
    item->SetUInt32Value(ITEM_FIELD_MAXDURABILITY, proto->MaxDurability);

    if (item->IsRefundable())
        item->SetNotRefundable(GetPlayer(), false, &trans);

    item->SetState(ITEM_CHANGED, GetPlayer());
    GetPlayer()->SaveInventoryAndGoldToDB(trans);

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_GIFT);
    stmt->SetData(0, item->GetGUID().GetCounter());
    trans->Append(stmt);

    CharacterDatabase.CommitTransaction(trans);
}

void WorldSession::HandleGameObjectUseOpcode(WorldPacket& recvData)
{
    ObjectGuid guid;
    recvData >> guid;

    LOG_DEBUG("network", "WORLD: Recvd CMSG_GAMEOBJ_USE Message [{}]", guid.ToString());

    if (!GetPlayer()->CanUseGameObjectNow())
        return;

    if (GameObject* obj = GetPlayer()->GetMap()->GetGameObject(guid))
    {
        // despawned objects cannot be used (they are still visible and clickable for gamemasters)
        if (!obj->isSpawned())
            return;

        if (!obj->IsWithinDistInMap(GetPlayer(), obj->GetInteractionDistance()))
            return;

        // ignore for remote control state
        if (GetPlayer()->m_mover != GetPlayer())
            if (!(GetPlayer()->IsOnVehicle(GetPlayer()->m_mover) || GetPlayer()->IsMounted()) && !obj->GetGOInfo()->IsUsableMounted())
                return;

        if (!obj->CanBeUsedDirectlyBy(GetPlayer()))
            return;

        obj->Use(GetPlayer());
    }
}

void WorldSession::HandleGameobjectReportUse(WorldPacket& recvPacket)
{
    ObjectGuid guid;
    recvPacket >> guid;

    LOG_DEBUG("network", "WORLD: Recvd CMSG_GAMEOBJ_REPORT_USE Message [{}]", guid.ToString());

    // ignore for remote control state
    if (_player->m_mover != _player)
        return;

    if (!_player->CanUseGameObjectNow())
        return;

    GameObject* go = GetPlayer()->GetMap()->GetGameObject(guid);
    if (!go)
        return;

    // despawned objects cannot be used (they are still visible and clickable for gamemasters)
    if (!go->isSpawned())
        return;

    if (!go->IsWithinDistInMap(_player, INTERACTION_DISTANCE))
        return;

    if (!go->CanBeReportedUsedBy(_player))
        return;

    if (go->AI()->GossipHello(_player, true))
        return;

    _player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_USE_GAMEOBJECT, go->GetEntry());
}

void WorldSession::HandleCastSpellOpcode(WorldPacket& recvPacket)
{
    uint32 spellId;
    uint8  castCount, castFlags;

    if (recvPacket.empty())
        return;

    recvPacket >> castCount >> spellId >> castFlags;
    TriggerCastFlags triggerFlag = TRIGGERED_NONE;

    uint32 oldSpellId = spellId;

    LOG_DEBUG("network", "WORLD: got cast spell packet, castCount: {}, spellId: {}, castFlags: {}, data length = {}", castCount, spellId, castFlags, (uint32)recvPacket.size());

    // ignore for remote control state (for player case)
    Unit* mover = _player->m_mover;
    if (mover != _player && mover->IsPlayer())
    {
        SendUnreportedCastFailure(_player, spellId, castCount);
        recvPacket.rfinish(); // prevent spam at ignore packet
        return;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);

    if (!spellInfo)
    {
        LOG_ERROR("network.opcode", "WORLD: unknown spell id {}", spellId);
        recvPacket.rfinish(); // prevent spam at ignore packet
        return;
    }

    // try queue spell if it can't be executed right now
    if (!_player->CanExecutePendingSpellCastRequest(spellInfo))
    {
        if (_player->CanRequestSpellCast(spellInfo))
        {
            WorldPacket packetCopy(recvPacket); // Copy the packet
            packetCopy.rpos(0); // Reset read position to the start of the buffer.
            _player->SpellQueue.emplace_back(
                spellId,
                spellInfo->GetCategory(),
                castCount,
                std::move(packetCopy) // Move ownership of copied packet
            );
            return;
        }
    }

    // client provided targets
    SpellCastTargets targets;
    targets.Read(recvPacket, mover);
    HandleClientCastFlags(recvPacket, castFlags, targets, spellInfo);

    // not have spell in spellbook
    if (mover->IsPlayer())
    {
        // not have spell in spellbook or spell passive and not casted by client
        if (!mover->ToPlayer()->HasActiveSpell(spellId) || spellInfo->IsPassive())
        {
            // the spells of an override bar are not learned
            bool allow = !spellInfo->IsPassive() && mover->ToPlayer()->HasOverrideSpell(spellId);

            // allow casting of unknown spells for special lock cases
            if (GameObject* go = targets.GetGOTarget())
            {
                if (go->GetSpellForLock(mover->ToPlayer()) == spellInfo)
                {
                    allow = true;
                }
            }

            // allow casting of spells triggered by clientside periodic trigger auras
            if (!allow && !mover->IsCharmed() && mover->TryConsumeClientPeriodicTrigger(spellId))
            {
                allow = true;
                triggerFlag = CLIENT_PERIODIC_TRIGGER_CAST_FLAGS;
            }

            if (!allow)
            {
                SendUnreportedCastFailure(_player, spellId, castCount);
                return;
            }
        }
    }
    else
    {
        // pussywizard: casting player's spells from vehicle when seat allows it
        // if ANYTHING CHANGES in this function, INFORM ME BEFORE applying!!!
        if (Vehicle* veh = mover->GetVehicleKit())
            if (VehicleSeatEntry const* seat = veh->GetSeatForPassenger(_player))
                if (spellInfo->IsAllowedInVehicleSeat(seat) || spellInfo->Effects[EFFECT_0].Effect == SPELL_EFFECT_OPEN_LOCK /*allow looting from vehicle, but only if player has required spell (all necessary opening spells are in playercreateinfo_spell)*/)
                    if ((mover->IsCreature() && !mover->ToCreature()->HasSpell(spellId)) || spellInfo->IsPassive()) // the creature can't cast that spell, check player instead
                    {
                        if (!_player->HasActiveSpell(spellId) || spellInfo->IsPassive())
                        {
                            bool allow = !spellInfo->IsPassive() && _player->HasOverrideSpell(spellId);

                            if (GameObject* go = targets.GetGOTarget())
                                if (go->GetSpellForLock(_player) == spellInfo)
                                    allow = true;

                            if (!allow)
                            {
                                //cheater? kick? ban?
                                SendUnreportedCastFailure(_player, spellId, castCount);
                                recvPacket.rfinish(); // prevent spam at ignore packet
                                return;
                            }
                        }

                        // at this point, player is a valid caster
                        // swapping the mover will stop the check below at IsUnit, so everything works fine
                        mover = _player;
                        targets.Update(_player);            // items are looked up for a player only
                    }

        // not have spell in spellbook or spell passive and not casted by client
        if ((mover->IsCreature() && !mover->ToCreature()->HasSpell(spellId)) || spellInfo->IsPassive())
        {
            //cheater? kick? ban?
            SendUnreportedCastFailure(_player, spellId, castCount);
            recvPacket.rfinish(); // prevent spam at ignore packet
            return;
        }
    }

    if (mover == _player && triggerFlag == TRIGGERED_NONE)
    {
        if (OverrideSpellDataEntry const* overrideSpells = _player->GetOverrideSpellData())
        {
            bool const isAttackSpell = spellInfo->Effects[EFFECT_0].Effect == SPELL_EFFECT_ATTACK
                || spellInfo->HasAttribute(SPELL_ATTR0_USES_RANGED_SLOT)
                || spellInfo->HasAttribute(SPELL_ATTR2_AUTO_REPEAT);
            if (!isAttackSpell && !(overrideSpells->flags & OVERRIDE_SPELL_DATA_FLAG_ALLOW_OTHER_SPELLS)
                && std::ranges::find(overrideSpells->spellId, spellId) == std::ranges::end(overrideSpells->spellId))
            {
                Spell::SendCastResult(_player, spellInfo, castCount, SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW);
                return;
            }
        }
    }

    sScriptMgr->ValidateSpellAtCastSpell(_player, oldSpellId, spellId, castCount, castFlags);

    if (oldSpellId != spellId)
        spellInfo = sSpellMgr->GetSpellInfo(spellId);

    // Resending the active auto-repeat spell keeps it running and ends the pending cast quietly
    if (spellInfo->IsAutoRepeatRangedSpell() && _player->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL)
            && _player->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL)->m_spellInfo == spellInfo)
    {
        SendUnreportedCastFailure(_player, oldSpellId, castCount);
        recvPacket.rfinish();
        return;
    }

    // can't use our own spells when we're in possession of another unit,
    if (_player->isPossessing())
    {
        SendUnreportedCastFailure(_player, oldSpellId, castCount); // the spell the client sent
        return;
    }

    // pussywizard: HandleClientCastFlags calls HandleMovementOpcodes, which can result in pretty much anything. Caster not in map will crash at GetMap() for spell difficulty in Spell constructor.
    if (!mover->FindMap())
    {
        recvPacket.rfinish(); // prevent spam at ignore packet
        return;
    }

    // auto-selection buff level base at target level (in spellInfo)
    if (spellInfo->IsPositive())
        if (Unit* target = targets.GetUnitTarget())
            if (mover->IsFriendlyTo(target))
            {
                SpellInfo const* actualSpellInfo = spellInfo->GetAuraRankForLevel(target->GetLevelForAuraRank());

                // if rank not found then function return nullptr but in explicit cast case original spell can be casted and later failed with appropriate error message
                if (actualSpellInfo)
                    spellInfo = actualSpellInfo;
            }

    Spell* spell = new Spell(mover, spellInfo, triggerFlag, ObjectGuid::Empty, false);
    if (mover == _player)
        spell->SetFromClient();

    sScriptMgr->ValidateSpellAtCastSpellResult(_player, mover, spell, oldSpellId, spellId);

    spell->m_cast_count = castCount;                       // set count of casts
    spell->prepare(&targets);
}

void WorldSession::HandleCancelCastOpcode(WorldPacket& recvPacket)
{
    uint32 spellId;

    recvPacket.read_skip<uint8>();                          // counter, increments with every CANCEL packet, don't use for now
    recvPacket >> spellId;

    if (!spellId)
        return;

    _player->CancelSpellCastRequests();

    // a melee spell that already swung lands with its spell batch
    _player->InterruptSpell(CURRENT_MELEE_SPELL, true, true, false, false);

    constexpr std::array<CurrentSpellTypes, 3> cancelTypes =
    {
        CURRENT_GENERIC_SPELL,
        CURRENT_AUTOREPEAT_SPELL,
        CURRENT_CHANNELED_SPELL
    };
    for (CurrentSpellTypes type : cancelTypes)
    {
        Spell* spell = _player->GetCurrentSpell(type);
        if (spell && spell->m_spellInfo->Id == spellId && spell->getState() == SPELL_STATE_PREPARING)
            _player->InterruptSpell(type, false, false, true);
    }
}

void WorldSession::HandleCancelAuraOpcode(WorldPacket& recvPacket)
{
    uint32 spellId;
    recvPacket >> spellId;

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
        return;

    // not allow remove spells with attr SPELL_ATTR0_NO_AURA_CANCEL
    if (spellInfo->HasAttribute(SPELL_ATTR0_NO_AURA_CANCEL))
    {
        return;
    }

    // channeled spell case (it currently casted then)
    if (spellInfo->IsChanneled())
    {
        if (Spell* curSpell = _player->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            if (curSpell->m_spellInfo->Id == spellId)
                _player->InterruptSpell(CURRENT_CHANNELED_SPELL);
        return;
    }

    // non channeled case:
    // don't allow remove non positive spells
    // don't allow cancelling passive auras (some of them are visible)
    if (!CanCancelAura(spellInfo))
    {
        return;
    }

    // maybe should only remove one buff when there are multiple?
    _player->RemoveOwnedAura(spellId, ObjectGuid::Empty, 0, AURA_REMOVE_BY_CANCEL);
}

void WorldSession::HandlePetCancelAuraOpcode(WorldPacket& recvPacket)
{
    ObjectGuid guid;
    uint32 spellId;

    recvPacket >> guid;
    recvPacket >> spellId;

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
    {
        LOG_ERROR("network.opcode", "WORLD: unknown PET spell id {}", spellId);
        return;
    }

    Creature* pet = ObjectAccessor::GetCreatureOrPetOrVehicle(*_player, guid);

    if (!pet)
    {
        LOG_ERROR("network.opcode", "HandlePetCancelAura: Attempt to cancel an aura for non-existant pet {} by player {}", guid.ToString(), GetPlayer()->GetName());
        return;
    }

    if (pet != GetPlayer()->GetGuardianPet() && pet != GetPlayer()->GetCharm())
    {
        LOG_ERROR("network.opcode", "HandlePetCancelAura: Pet {} is not a pet of player {}", guid.ToString(), GetPlayer()->GetName());
        return;
    }

    if (!pet->IsAlive())
    {
        pet->SendPetActionFeedback(FEEDBACK_PET_DEAD);
        return;
    }

    if (!CanCancelAura(spellInfo))
        return;

    pet->RemoveOwnedAura(spellId, ObjectGuid::Empty, 0, AURA_REMOVE_BY_CANCEL);
}

void WorldSession::HandleCancelGrowthAuraOpcode(WorldPacket& /*recvPacket*/)
{
    // The player does not fit in here after growing, shrinking effects stay.
    // An aura with other effects, for example Heroism, only loses its size.
    for (auto const& [spellId, aura] : _player->GetOwnedAuras())
    {
        if (!CanCancelAura(aura->GetSpellInfo()))
            continue;

        bool hasOtherEffect = false;
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            if (AuraEffect const* effect = aura->GetEffect(i))
                hasOtherEffect |= !IsScaleEffect(effect);

        if (!hasOtherEffect)
            continue;

        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            if (AuraEffect* effect = aura->GetEffect(i); effect && IsScaleEffect(effect) && effect->GetAmount() > 0)
                effect->ChangeAmount(0);
    }

    _player->RemoveOwnedAuras([](Aura const* aura)
    {
        if (!CanCancelAura(aura->GetSpellInfo()))
            return false;

        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            if (AuraEffect const* effect = aura->GetEffect(i))
                if (IsScaleEffect(effect) && effect->GetAmount() > 0)
                    return true;

        return false;
    });
}

void WorldSession::HandleCancelAutoRepeatSpellOpcode(WorldPacket& /*recvPacket*/)
{
    // may be better send SMSG_CANCEL_AUTO_REPEAT?
    // cancel and prepare for deleting
    _player->InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
}

void WorldSession::HandleCancelChanneling(WorldPacket& recvData)
{
    uint32 spellID = 0;
    recvData >> spellID;

    // ignore for remote control state (for player case)
    Unit* mover = _player->m_mover;
    if (!mover)
    {
        return;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellID);
    if (!spellInfo)
    {
        return;
    }

    // not allow remove spells with attr SPELL_ATTR0_NO_AURA_CANCEL
    if (spellInfo->HasAttribute(SPELL_ATTR0_NO_AURA_CANCEL))
    {
        return;
    }

    Spell* spell = mover->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    if (!spell || spell->GetSpellInfo()->Id != spellInfo->Id)
    {
        return;
    }

    mover->InterruptSpell(CURRENT_CHANNELED_SPELL, true, true, true);
}

void WorldSession::HandleTotemDestroyed(WorldPackets::Totem::TotemDestroyed& totemDestroyed)
{
    // ignore for remote control state
    if (_player->m_mover != _player)
        return;

    if (totemDestroyed.Slot >= MAX_TOTEM_SLOT - SUMMON_SLOT_TOTEM_FIRE)
        return;

    // not only totems: a death knight's ghoul uses these slots too
    ObjectGuid summonGuid = _player->m_SummonSlot[SUMMON_SLOT_TOTEM_FIRE + totemDestroyed.Slot];
    if (!summonGuid)
        return;

    Creature* summon = _player->GetMap()->GetCreature(summonGuid);
    if (summon && summon->IsSummon())
        summon->ToTempSummon()->UnSummon();
}

void WorldSession::HandleSelfResOpcode(WorldPacket& /*recvData*/)
{
    LOG_DEBUG("network", "WORLD: CMSG_SELF_RES");                  // empty opcode

    if (_player->IsAlive() || _player->HasPlayerFlag(PLAYER_FLAGS_GHOST))
        return;

    if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(_player->GetUInt32Value(PLAYER_SELF_RES_SPELL)))
    {
        if (_player->HasPreventResurectionAura() && !spell->HasAttribute(SPELL_ATTR7_BYPASS_NO_RESURRECTION_AURA))
        {
            return; // silent return, client should display error by itself and not send this opcode
        }

        _player->CastSpell(_player, spell->Id);
        _player->SetUInt32Value(PLAYER_SELF_RES_SPELL, 0);
    }
}

void WorldSession::HandleSpellClick(WorldPacket& recvData)
{
    ObjectGuid guid;
    recvData >> guid;

    // this will get something not in world. crash
    Creature* unit = ObjectAccessor::GetCreatureOrPetOrVehicle(*_player, guid);

    if (!unit)
        return;

    /// @todo: Unit::SetCharmedBy: 28782 is not in world but 0 is trying to charm it! -> crash
    if (!unit->IsInWorld())
        return;

    // The client only clicks a unit with the spellclick flag that doesn't prevent it, within reach and in its phase.
    // Kept here, not in Unit::HandleSpellClick: core and scripts also board vehicles through that.
    if (!unit->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || unit->HasUnitFlag2(UNIT_FLAG2_PREVENT_SPELL_CLICK))
        return;

    if (!unit->IsWithinDistInMap(_player, INTERACTION_DISTANCE))
        return;

    unit->HandleSpellClick(_player);
}

void WorldSession::HandleMirrorImageDataRequest(WorldPacket& recvData)
{
    LOG_DEBUG("network", "WORLD: CMSG_GET_MIRRORIMAGE_DATA");
    ObjectGuid guid;
    recvData >> guid;

    // Get unit for which data is needed by client
    Unit* unit = ObjectAccessor::GetUnit(*_player, guid);
    if (!unit)
        return;

    if (!unit->HasCloneCasterAura())
        return;

    // Get creator of the unit (SPELL_AURA_CLONE_CASTER does not stack)
    Unit* creator = unit->GetAuraEffectsByType(SPELL_AURA_CLONE_CASTER).front()->GetCaster();
    if (!creator)
        return;

    uint32 const displayId = unit->GetDisplayId();

    WorldPackets::Spells::MirrorImageData mirrorImageData;
    mirrorImageData.UnitGUID = guid;
    mirrorImageData.DisplayID = displayId;

    if (Player const* player = creator->ToPlayer())
    {
        CreatureDisplayInfoExtraEntry const* displayExtra = nullptr;
        if (displayId != player->GetNativeDisplayId())
        {
            if (CreatureDisplayInfoEntry const* displayInfo = sCreatureDisplayInfoStore.LookupEntry(displayId))
                displayExtra = sCreatureDisplayInfoExtraStore.LookupEntry(displayInfo->ExtendedDisplayInfoID);
        }

        // Only the player's own model and racial illusions (Flags & 1) wear the player's gear
        if (displayId == player->GetNativeDisplayId() || (displayExtra && (displayExtra->Flags & 1)))
        {
            mirrorImageData.RaceID = displayExtra ? uint8(displayExtra->DisplayRaceID) : player->getRace();
            // getGender() follows the current display of the player
            mirrorImageData.Gender = displayExtra ? uint8(displayExtra->DisplaySexID)
                : player->GetByteValue(PLAYER_BYTES_3, PLAYER_BYTES_3_OFFSET_GENDER);
            mirrorImageData.ClassID = player->getClass();
            mirrorImageData.SkinColor = player->GetByteValue(PLAYER_BYTES, 0);
            mirrorImageData.Face = player->GetByteValue(PLAYER_BYTES, 1);
            mirrorImageData.HairStyle = player->GetByteValue(PLAYER_BYTES, 2);
            mirrorImageData.HairColor = player->GetByteValue(PLAYER_BYTES, 3);
            mirrorImageData.FacialHair = player->GetByteValue(PLAYER_BYTES_2, 0);
            mirrorImageData.GuildID = player->GetGuildId();

            static constexpr std::array itemSlots =
            {
                EQUIPMENT_SLOT_HEAD,
                EQUIPMENT_SLOT_SHOULDERS,
                EQUIPMENT_SLOT_BODY,
                EQUIPMENT_SLOT_CHEST,
                EQUIPMENT_SLOT_WAIST,
                EQUIPMENT_SLOT_LEGS,
                EQUIPMENT_SLOT_FEET,
                EQUIPMENT_SLOT_WRISTS,
                EQUIPMENT_SLOT_HANDS,
                EQUIPMENT_SLOT_BACK,
                EQUIPMENT_SLOT_TABARD
            };
            static_assert(itemSlots.size() == WorldPackets::Spells::MirrorImageData::VisibleItemCount);

            // Display items in visible slots
            for (std::size_t i = 0; i < itemSlots.size(); ++i)
            {
                EquipmentSlots const slot = itemSlots[i];
                if (slot == EQUIPMENT_SLOT_HEAD && player->HasPlayerFlag(PLAYER_FLAGS_HIDE_HELM))
                    mirrorImageData.ItemDisplayIDs[i] = 0;
                else if (slot == EQUIPMENT_SLOT_BACK && player->HasPlayerFlag(PLAYER_FLAGS_HIDE_CLOAK))
                    mirrorImageData.ItemDisplayIDs[i] = 0;
                else if (Item const* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                {
                    uint32 displayInfoId = item->GetTemplate()->DisplayInfoID;

                    sScriptMgr->OnGlobalMirrorImageDisplayItem(item, displayInfoId);

                    mirrorImageData.ItemDisplayIDs[i] = displayInfoId;
                }
            }
        }
    }

    SendPacket(mirrorImageData.Write());
}

void WorldSession::HandleUpdateProjectilePosition(WorldPacket& recvPacket)
{
    LOG_DEBUG("network", "WORLD: CMSG_UPDATE_PROJECTILE_POSITION");

    ObjectGuid casterGuid;
    uint32 spellId;
    uint8 castCount;
    float x, y, z;    // Position of missile hit

    recvPacket >> casterGuid;
    recvPacket >> spellId;
    recvPacket >> castCount;
    recvPacket >> x;
    recvPacket >> y;
    recvPacket >> z;

    if (!Acore::IsValidMapCoord(x, y, z))
        return;

    Unit* caster = ObjectAccessor::GetUnit(*_player, casterGuid);
    if (!caster || (caster != _player->m_mover && caster->GetCharmerOrOwnerOrOwnGUID() != _player->GetGUID()))
        return;

    Spell* spell = Spell::FindDelayedTrajectorySpell(caster, spellId, castCount);
    if (!spell)
        return;

    if (spell->HasUpdatedProjectilePosition())
        return;

    Position const& srcPos = spell->m_targets.HasSrc() ? *spell->m_targets.GetSrcPos() : caster->GetPosition();
    Position const& dstPos = *spell->m_targets.GetDstPos();
    if (!IsPointOnTrajectory(srcPos, dstPos, spell->m_targets.GetElevation(), x, y, z))
        return;

    spell->MarkProjectilePositionUpdated();

    Position pos = dstPos;
    pos.Relocate(x, y, z);
    spell->m_targets.ModDst(pos);

    // we changed dest, recalculate flight time
    spell->RecalculateDelayMomentForDst();

    WorldPacket data(SMSG_SET_PROJECTILE_POSITION, 21);
    data << casterGuid;
    data << uint8(castCount);
    data << float(x);
    data << float(y);
    data << float(z);
    caster->SendMessageToSet(&data, true);
}
