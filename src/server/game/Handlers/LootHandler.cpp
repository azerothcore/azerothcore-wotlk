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

#include "Corpse.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "Group.h"
#include "ItemRecovery.h"
#include "LootItemStorage.h"
#include "LootMgr.h"
#include "Map.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "ObjectDefines.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>

namespace
{
constexpr uint32 SPELL_REMOVE_INSIGNIA = 22027;

// Remove Insignia opens the loot of a corpse, so the loot can be taken from everywhere the spell can be used
bool IsWithinCorpseLootRange(Player const* player, Corpse const* corpse)
{
    SpellInfo const* removeInsignia = sSpellMgr->GetSpellInfo(SPELL_REMOVE_INSIGNIA);
    if (!removeInsignia)
        return player->IsWithinDistInMap(corpse, INTERACTION_DISTANCE);

    // the tolerance and the leeway of Spell::CheckRange
    float range = removeInsignia->GetMaxRange(false);
    range += std::min(3.0f, range * 0.1f) + LEEWAY_BONUS_RANGE;

    // the spell uses the reach of the dead player, the corpse itself is smaller
    return player->IsWithinDistInMap(corpse, range + DEFAULT_COMBAT_REACH, true, true, false);
}

// Only closes the window, the loot stays as it is
void CloseLootWindow(Player* player, ObjectGuid guid)
{
    player->SetLootGUID(ObjectGuid::Empty);
    player->SendLootRelease(guid);
    player->RemoveUnitFlag(UNIT_FLAG_LOOTING);
}

void ReleaseCreatureLootWindow(WorldSession* session, Player* player, Creature* creature, ObjectGuid guid)
{
    if (creature && creature->loot.HasLooter(player->GetGUID()))
    {
        session->DoLootRelease(guid);
        return;
    }

    CloseLootWindow(player, guid);
}
} // namespace

void WorldSession::HandleAutostoreLootItemOpcode(WorldPacket& recvData)
{
    LOG_DEBUG("network", "WORLD: CMSG_AUTOSTORE_LOOT_ITEM");
    Player* player = GetPlayer();
    ObjectGuid lguid = player->GetLootGUID();
    Loot* loot = nullptr;
    uint8 lootSlot = 0;

    recvData >> lootSlot;

    if (!lguid)
        return;

    // full CAIS restriction blocks item pickup from every loot source (GO/gather/item/corpse),
    // not just the creature-corpse window guarded in HandleLootOpcode
    if (player->HasPlayerFlag(PLAYER_FLAGS_NO_PLAY_TIME))
    {
        player->SendLootError(lguid, LOOT_ERROR_PLAY_TIME_EXCEEDED);
        return;
    }

    if (lguid.IsGameObject())
    {
        GameObject* go = player->GetMap()->GetGameObject(lguid);
        // xinef: cheating protection
        //if (player->GetGroup() && player->GetGroup()->GetLootMethod() == MASTER_LOOT && player->GetGUID() != player->GetGroup()->GetMasterLooterGuid())
        //    go = nullptr;

        // not check distance for GO in case owned GO (fishing bobber case, for example) or Fishing hole GO
        if (!go || ((go->GetOwnerGUID() != _player->GetGUID() && go->GetGoType() != GAMEOBJECT_TYPE_FISHINGHOLE) && !go->IsWithinDistInMap(_player)))
        {
            DoLootRelease(lguid);
            return;
        }

        loot = &go->loot;
    }
    else if (lguid.IsItem())
    {
        Item* pItem = player->GetItemByGuid(lguid);

        if (!pItem)
        {
            DoLootRelease(lguid);
            return;
        }

        loot = &pItem->loot;
    }
    else if (lguid.IsCorpse())
    {
        Corpse* bones = ObjectAccessor::GetCorpse(*player, lguid);
        if (!bones || !IsWithinCorpseLootRange(player, bones))
        {
            CloseLootWindow(player, lguid);
            return;
        }

        loot = &bones->loot;
    }
    else
    {
        Creature* creature = GetPlayer()->GetMap()->GetCreature(lguid);

        bool lootAllowed = creature && creature->IsAlive() == (player->IsClass(CLASS_ROGUE, CLASS_CONTEXT_ABILITY) && creature->loot.loot_type == LOOT_PICKPOCKETING);
        lootAllowed = lootAllowed && creature->loot.HasLooter(player->GetGUID());
        if (!lootAllowed || !creature->IsWithinDistInMap(_player, INTERACTION_DISTANCE))
        {
            ReleaseCreatureLootWindow(this, player, creature, lguid);
            return;
        }

        loot = &creature->loot;
    }

    sScriptMgr->OnPlayerAfterCreatureLoot(player);

    InventoryResult msg;
    CharacterDatabaseTransaction trans = lguid.IsItem() ? CharacterDatabase.BeginTransaction() : nullptr;
    LootItem* lootItem = player->StoreLootItem(lootSlot, loot, msg, trans);
    if (!lootItem)
    {
        // The player can't have the item. Hide only that one: auto-loot asks for all items at once, and the client
        // closes the window by itself when nothing is left
        if (msg != EQUIP_ERR_ALREADY_LOOTED)
            player->SendNotifyLootItemRemoved(lootSlot);

        return;
    }

    if (msg != EQUIP_ERR_OK && lguid.IsItem() && loot->loot_type != LOOT_CORPSE)
    {
        lootItem->is_looted = true;
        loot->NotifyItemRemoved(lootItem->itemIndex);
        loot->LowerUnlootedCount(*lootItem);

        player->SendItemRetrievalMail(lootItem->itemid, lootItem->count);
    }

    // If player is removing the last LootItem, delete the empty container.
    if (loot->isLooted() && lguid.IsItem())
        DoLootRelease(lguid);

    if (trans && trans->GetSize() > 0)
    {
        player->SaveInventoryAndGoldToDB(trans);
        CharacterDatabase.CommitTransaction(trans);
    }
}

void WorldSession::HandleLootMoneyOpcode(WorldPacket& /*recvData*/)
{
    LOG_DEBUG("network", "WORLD: CMSG_LOOT_MONEY");

    Player* player = GetPlayer();
    ObjectGuid guid = player->GetLootGUID();
    if (!guid)
        return;

    Loot* loot = nullptr;
    WorldObject* lootSource = nullptr;
    bool shareMoney = true;

    switch (guid.GetHigh())
    {
        case HighGuid::GameObject:
            {
                GameObject* go = GetPlayer()->GetMap()->GetGameObject(guid);

                // do not check distance for GO if player is the owner of it (ex. fishing bobber) or Fishing hole GO
                if (go && ((go->GetOwnerGUID() == player->GetGUID() ||
                    go->GetGoType() == GAMEOBJECT_TYPE_FISHINGHOLE || go->IsWithinDistInMap(player))))
                {
                    loot = &go->loot;
                    lootSource = go;
                }
                else
                    DoLootRelease(guid);

                break;
            }
        case HighGuid::Corpse:                               // remove insignia ONLY in BG
            {
                Corpse* bones = ObjectAccessor::GetCorpse(*player, guid);

                if (bones && IsWithinCorpseLootRange(player, bones))
                {
                    loot = &bones->loot;
                    shareMoney = false;
                }
                else
                    CloseLootWindow(player, guid);

                break;
            }
        case HighGuid::Item:
            {
                if (Item* item = player->GetItemByGuid(guid))
                {
                    loot = &item->loot;
                    shareMoney = false;
                }
                else
                    DoLootRelease(guid);

                break;
            }
        case HighGuid::Unit:
        case HighGuid::Vehicle:
            {
                Creature* creature = player->GetMap()->GetCreature(guid);
                bool lootAllowed = creature && creature->IsAlive() == (player->IsClass(CLASS_ROGUE, CLASS_CONTEXT_ABILITY) && creature->loot.loot_type == LOOT_PICKPOCKETING);
                lootAllowed = lootAllowed && creature->loot.HasLooter(player->GetGUID());
                if (lootAllowed && creature->IsWithinDistInMap(player, INTERACTION_DISTANCE))
                {
                    loot = &creature->loot;
                    lootSource = creature;
                    if (creature->IsAlive())
                        shareMoney = false;
                }
                else
                    ReleaseCreatureLootWindow(this, player, creature, guid);

                break;
            }
        default:
            return;                                         // unlootable type
    }

    if (loot)
    {
        // the money is zeroed and dropped from storage below no matter who is paid, so a fully
        // restricted looter would destroy it rather than receive it. Bail before that teardown;
        // reachable for windows not opened through HandleLootOpcode, e.g. chests and lockboxes.
        if (player->HasPlayerFlag(PLAYER_FLAGS_NO_PLAY_TIME))
        {
            player->SendLootError(guid, LOOT_ERROR_PLAY_TIME_EXCEEDED);
            return;
        }

        Group* group = shareMoney ? player->GetGroup() : nullptr;
        std::vector<Player*> playersNear;
        if (group)
        {
            for (GroupReference* itr = group->GetFirstMember(); itr != nullptr; itr = itr->next())
            {
                Player* member = itr->GetSource();
                if (!member)
                    continue;

                if (member->IsAtLootRewardDistance(lootSource))
                    playersNear.push_back(member);
            }

            if (playersNear.empty())
            {
                DoLootRelease(guid);
                return;
            }
        }

        uint32 const originalGold = loot->gold;
        sScriptMgr->OnPlayerBeforeLootMoney(player, loot);

        bool anyPaid = false;
        bool anyCapFailed = false;
        if (group)      //item, pickpocket and players can be looted only single player
        {
            uint32 goldPerPlayer = uint32((loot->gold) / (playersNear.size()));

            for (Player* member : playersNear)
            {
                uint32 finalGold = goldPerPlayer;

                if (member->HasPlayerFlag(PLAYER_FLAGS_NO_PLAY_TIME))
                    continue;

                if (member->HasPlayerFlag(PLAYER_FLAGS_PARTIAL_PLAY_TIME))
                {
                    finalGold /= 2;

                    // a halved share that rounds down to nothing is not worth announcing
                    if (!finalGold)
                        continue;
                }

                if (!member->ModifyMoney(finalGold))
                {
                    anyCapFailed = true;
                    continue;
                }

                anyPaid = true;
                member->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LOOT_MONEY, finalGold);

                WorldPacket data(SMSG_LOOT_MONEY_NOTIFY, 4 + 1);
                data << uint32(finalGold);
                data << uint8(playersNear.size() > 1 ? 0 : 1); // 0 is "Your share is...", 1 is "You loot..."
                member->SendDirectMessage(&data);
            }
        }
        else
        {
            uint32 finalGold = loot->gold;
            bool award = true; // full restriction already returned above

            if (player->HasPlayerFlag(PLAYER_FLAGS_PARTIAL_PLAY_TIME))
            {
                finalGold /= 2;

                // a halved amount that rounds down to nothing is not worth announcing
                award = finalGold != 0;
            }

            if (award)
            {
                if (player->ModifyMoney(finalGold))
                {
                    anyPaid = true;
                    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LOOT_MONEY, finalGold);

                    WorldPacket data(SMSG_LOOT_MONEY_NOTIFY, 4 + 1);
                    data << uint32(finalGold);
                    data << uint8(1);   // "You loot..."
                    SendPacket(&data);
                }
                else
                    anyCapFailed = true;
            }

            // fire the hook regardless of the CAIS reduction, matching OnLootMoney below
            if (!anyCapFailed)
                sScriptMgr->OnPlayerAfterCreatureLootMoney(player);
        }

        if (!anyPaid && anyCapFailed)
        {
            loot->gold = originalGold;
            return;
        }

        loot->NotifyMoneyRemoved();

        // reports the amount that dropped, not the CAIS-reduced amount actually awarded;
        // a script that grants money from this hook bypasses the play time restriction
        sScriptMgr->OnLootMoney(player, loot->gold);

        loot->gold = 0;

        // Delete the money loot record from the DB
        if (loot->containerGUID)
        {
            CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
            sLootItemStorage->RemoveStoredLootMoney(loot->containerGUID, loot, trans);

            // Delete container if empty
            if (loot->isLooted() && guid.IsItem())
                DoLootRelease(guid);

            if (trans->GetSize() > 0)
            {
                player->SaveInventoryAndGoldToDB(trans);
                CharacterDatabase.CommitTransaction(trans);
            }
        }
        else if (loot->isLooted() && guid.IsItem())
            DoLootRelease(guid);
    }
}

void WorldSession::HandleLootOpcode(WorldPacket& recvData)
{
    LOG_DEBUG("network", "WORLD: CMSG_LOOT");

    ObjectGuid guid;
    recvData >> guid;

    Player* player = GetPlayer();

    // Check possible cheat
    if (!guid.IsCreatureOrVehicle() && !guid.IsCorpse())
        return;

    if (!player->IsAlive())
    {
        player->SendLootRelease(guid);
        return;
    }

    if (player->HasUnitFlag(UNIT_FLAG_STUNNED))
    {
        player->SendLootError(guid, LOOT_ERROR_STUNNED);
        return;
    }

    if (player->IsCharmed() || player->HasUnitState(UNIT_STATE_FLEEING | UNIT_STATE_CONFUSED) ||
        player->m_mover != player || player->Unit::IsFalling())
    {
        player->SendLootRelease(guid);
        return;
    }

    if (player->HasPlayerFlag(PLAYER_FLAGS_NO_PLAY_TIME))
    {
        player->SendLootError(guid, LOOT_ERROR_PLAY_TIME_EXCEEDED);
        return;
    }

    // interrupt cast
    if (player->IsNonMeleeSpellCast(false))
        player->InterruptNonMeleeSpells(false);

    player->SendLoot(guid, LOOT_CORPSE);
}

void WorldSession::HandleLootReleaseOpcode(WorldPacket& recvData)
{
    LOG_DEBUG("network", "WORLD: CMSG_LOOT_RELEASE");

    // cheaters can modify lguid to prevent correct apply loot release code and re-loot
    // use internal stored guid
    ObjectGuid guid;
    recvData >> guid;

    if (ObjectGuid lguid = GetPlayer()->GetLootGUID())
        if (lguid == guid)
            DoLootRelease(lguid);
}

void WorldSession::DoLootRelease(ObjectGuid lguid)
{
    Player*  player = GetPlayer();
    Loot*    loot;

    player->SetLootGUID(ObjectGuid::Empty);
    player->SendLootRelease(lguid);

    player->RemoveUnitFlag(UNIT_FLAG_LOOTING);

    if (!player->IsInWorld())
        return;

    if (lguid.IsGameObject())
    {
        GameObject* go = GetPlayer()->GetMap()->GetGameObject(lguid);

        // not check distance for GO in case owned GO (fishing bobber case, for example) or Fishing hole GO
        if (!go || ((go->GetOwnerGUID() != _player->GetGUID() && go->GetGoType() != GAMEOBJECT_TYPE_FISHINGHOLE) && !go->IsWithinDistInMap(_player)))
        {
            if (go)
                go->loot.RemoveLooter(player->GetGUID());

            return;
        }

        loot = &go->loot;

        if (go->GetGoType() == GAMEOBJECT_TYPE_CHEST)
            loot->CountItemsForGroup(player->GetGroup(), go);

        if (go->GetGoType() == GAMEOBJECT_TYPE_DOOR)
        {
            // locked doors are opened with spelleffect openlock, prevent remove its as looted
            go->UseDoorOrButton();
        }
        else if (go->GetGoType() == GAMEOBJECT_TYPE_CHEST && !go->GetGOInfo()->IsDespawnAtAction() &&
                 go->GetGOInfo()->chest.chestRestockTime > 0 && loot->loot_type == LOOT_NONE)
        {
            // The loot is already cleared, deactivating the chest again would restart the restock timer
        }
        else if (loot->isLooted() || go->GetGoType() == GAMEOBJECT_TYPE_FISHINGNODE)
        {
            if (go->GetGoType() == GAMEOBJECT_TYPE_FISHINGHOLE)
            {
                // The fishing hole used once more
                go->AddUse();                               // if the max usage is reached, will be despawned in next tick
                if (go->GetUseCount() >= go->GetGOValue()->FishingHole.MaxOpens)
                    go->SetLootState(GO_JUST_DEACTIVATED);
                else
                    go->SetLootState(GO_READY);
            }
            else
            {
                go->SetLootState(GO_JUST_DEACTIVATED);

                // Xinef: moved event execution to loot release (after everything is looted)
                // Xinef: 99% sure that this worked like this on blizz
                // Xinef: prevents exploits with just opening GO and spawning bilions of npcs, which can crash core if you know what you're doin ;)
                if (go->GetGoType() == GAMEOBJECT_TYPE_CHEST && go->GetGOInfo()->chest.eventId)
                {
                    LOG_DEBUG("spells.aura", "Chest ScriptStart id {} for GO {}", go->GetGOInfo()->chest.eventId, go->GetSpawnId());
                    player->GetMap()->TriggerEvent(go->GetGOInfo()->chest.eventId, player, go);
                }
            }

            loot->clear();
        }
        else
        {
            // not fully looted object
            go->SetLootState(GO_ACTIVATED, player);

            // if the round robin player release, reset it.
            if (player->GetGUID() == loot->roundRobinPlayer)
                loot->roundRobinPlayer.Clear();
        }
    }
    else if (lguid.IsCorpse())        // ONLY remove insignia at BG
    {
        Corpse* corpse = ObjectAccessor::GetCorpse(*player, lguid);
        if (!corpse)
            return;

        loot = &corpse->loot;

        // Xinef: Buggs client? (Opening loot after closing)
        //if (loot->isLooted())
        {
            loot->clear();
            corpse->lootRecipient.Clear();
            corpse->RemoveFlag(CORPSE_FIELD_DYNAMIC_FLAGS, CORPSE_DYNFLAG_LOOTABLE);
        }
    }
    else if (lguid.IsItem())
    {
        Item* pItem = player->GetItemByGuid(lguid);
        if (!pItem)
            return;

        loot = &pItem->loot;
        ItemTemplate const* proto = pItem->GetTemplate();

        // destroy only 5 items from stack in case prospecting and milling
        if (proto->Flags & (ITEM_FLAG_IS_PROSPECTABLE | ITEM_FLAG_IS_MILLABLE))
        {
            pItem->m_lootGenerated = false;
            pItem->loot.clear();

            uint32 count = pItem->GetCount();

            // >=5 checked in spell code, but will work for cheating cases also with removing from another stacks.
            if (count > 5)
                count = 5;

            player->DestroyItemCount(pItem, count, true);
        }
        else if (pItem->loot.isLooted() || !proto->HasFlag(ITEM_FLAG_HAS_LOOT))
        {
            if (loot->loot_type == LOOT_DISENCHANTING && sWorld->getBoolConfig(CONFIG_ITEMDELETE_DISENCHANT))
            {
                // Materials left in the loot window vanish with the item, so only looted ones are owed back
                RecoveryItemLoot looted;
                for (LootItem const& lootItem : loot->items)
                    if (lootItem.is_looted)
                        looted.emplace_back(lootItem.itemid, lootItem.count);

                ItemRecovery::Save(pItem, pItem->GetCount(), RECOVERY_ITEM_SOURCE_DISENCHANTED, 0, looted);
            }

            player->DestroyItem(pItem->GetBagSlot(), pItem->GetSlot(), true);
            return;
        }
    }
    else
    {
        Creature* creature = GetPlayer()->GetMap()->GetCreature(lguid);

        bool lootAllowed = creature && creature->IsAlive() == (player->IsClass(CLASS_ROGUE, CLASS_CONTEXT_ABILITY) && creature->loot.loot_type == LOOT_PICKPOCKETING);
        if (!lootAllowed || !creature->IsWithinDistInMap(_player, INTERACTION_DISTANCE))
        {
            if (creature)
                creature->loot.RemoveLooter(player->GetGUID());

            return;
        }

        loot = &creature->loot;
        if (loot->loot_type == LOOT_CORPSE)
            loot->CountItemsForGroup(creature->GetLootRecipientGroup(), creature);

        if (loot->isLooted())
        {
            // skip a corpse that is already finished, or its decay time is shortened again
            // check the flag too: loot_type is LOOT_NONE until the corpse is opened
            if (loot->loot_type != LOOT_NONE || creature->HasDynamicFlag(UNIT_DYNFLAG_LOOTABLE))
            {
                // skip pickpocketing loot for speed, skinning timer reduction is no-op in fact
                if (!creature->IsAlive())
                    creature->AllLootRemovedFromCorpse();

                creature->RemoveDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
                loot->clear();
            }
        }
        else
        {
            // if the round robin player release, reset it.
            if (player->GetGUID() == loot->roundRobinPlayer)
            {
                loot->roundRobinPlayer.Clear();

                if (Group* group = player->GetGroup())
                    group->SendLooter(creature, nullptr);
            }
            // force dynflag update to update looter and lootable info
            creature->ForceValuesUpdateAtIndex(UNIT_DYNAMIC_FLAGS);
        }
    }

    //Player is not looking at loot list, he doesn't need to see updates on the loot list
    if (!lguid.IsItem())
    {
        loot->RemoveLooter(player->GetGUID());
    }
}

void WorldSession::HandleLootMasterGiveOpcode(WorldPacket& recvData)
{
    uint8 slotid;
    ObjectGuid lootguid, target_playerguid;

    recvData >> lootguid >> slotid >> target_playerguid;

    if (!lootguid || _player->GetLootGUID() != lootguid)
        return;

    Group* group = _player->GetGroup();
    if (!group || group->GetMasterLooterGuid() != _player->GetGUID() || group->GetLootMethod() != MASTER_LOOT)
    {
        // LOOT_ERROR_DIDNT_KILL is for a corpse that doesn't open, an open window would stay on the screen
        _player->SendLootError(lootguid, LOOT_ERROR_MASTER_OTHER);
        return;
    }

    Player* target = ObjectAccessor::GetPlayer(*_player, target_playerguid);
    if (!target)
    {
        _player->SendLootError(lootguid, LOOT_ERROR_PLAYER_NOT_FOUND);
        return;
    }

    LOG_DEBUG("network", "WorldSession::HandleLootMasterGiveOpcode (CMSG_LOOT_MASTER_GIVE, 0x02A3) Target = [{}].", target->GetName());

    if (!_player->IsInRaidWith(target) || target->HasPlayerFlag(PLAYER_FLAGS_NO_PLAY_TIME))
    {
        _player->SendLootError(lootguid, LOOT_ERROR_MASTER_OTHER);
        //LOG_DEBUG("network", "MasterLootItem: Player {} tried to give an item to ineligible player {} !", GetPlayer()->GetName(), target->GetName());
        return;
    }

    Loot* loot = nullptr;
    WorldObject* lootSource = nullptr;

    if (GetPlayer()->GetLootGUID().IsCreatureOrVehicle())
    {
        Creature* creature = GetPlayer()->GetMap()->GetCreature(lootguid);
        if (!creature || !creature->loot.HasLooter(_player->GetGUID()))
            return;

        loot = &creature->loot;
        lootSource = creature;
    }
    else if (GetPlayer()->GetLootGUID().IsGameObject())
    {
        GameObject* pGO = GetPlayer()->GetMap()->GetGameObject(lootguid);
        if (!pGO)
            return;

        loot = &pGO->loot;
        lootSource = pGO;
    }

    if (!loot)
        return;

    if (!group->IsMasterLootCandidate(target, lootSource))
    {
        _player->SendLootError(lootguid, LOOT_ERROR_MASTER_OTHER);
        return;
    }

    QuestItem* qitem = nullptr;
    QuestItem* ffaitem = nullptr;
    QuestItem* conditem = nullptr;
    LootItem* item = loot->LootItemInSlot(slotid, _player, &qitem, &ffaitem, &conditem, false);
    if (!item || item->is_looted || item->freeforall || item->rollWinnerGUID ||
        (!qitem && !conditem && !item->is_blocked))
    {
        _player->SendLootError(lootguid, LOOT_ERROR_MASTER_OTHER);
        return;
    }

    // Not from Group::GetRolls, which may not have all the rolls of this loot
    if (loot->IsRolledFor(qitem ? loot->items.size() + qitem->index : slotid))
    {
        _player->SendLootError(lootguid, LOOT_ERROR_MASTER_OTHER);
        return;
    }

    ItemPosCountVec dest;
    InventoryResult msg = target->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, item->itemid, item->count);
    if (!item->AllowedForPlayer(target, loot->sourceWorldObjectGUID))
        msg = EQUIP_ERR_YOU_CAN_NEVER_USE_THAT_ITEM;

    if (msg != EQUIP_ERR_OK)
    {
        if (msg == EQUIP_ERR_CANT_CARRY_MORE_OF_THIS)
            _player->SendLootError(lootguid, LOOT_ERROR_MASTER_UNIQUE_ITEM);
        else if (msg == EQUIP_ERR_INVENTORY_FULL)
            _player->SendLootError(lootguid, LOOT_ERROR_MASTER_INV_FULL);
        else
            _player->SendLootError(lootguid, LOOT_ERROR_MASTER_OTHER);

        return;
    }

    // list of players allowed to receive this item in trade
    AllowedLooterSet looters = item->GetAllowedLooters();

    // not move item from loot to target inventory
    Item* newitem = target->StoreNewItem(dest, item->itemid, true, item->randomPropertyId, looters);
    target->SendNewItem(newitem, uint32(item->count), false, false, true);
    target->UpdateLootAchievements(item, loot);

    // mark as looted
    item->count = 0;
    item->is_looted = true;

    if (qitem)
    {
        qitem->is_looted = true;
        loot->NotifyQuestItemRemoved(qitem->index);
    }
    else
    {
        if (conditem)
            conditem->is_looted = true;

        loot->NotifyItemRemoved(slotid);
    }

    loot->LowerUnlootedCount(*item);
}
