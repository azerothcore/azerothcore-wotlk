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

#include "TradeData.h"
#include "Item.h"
#include "Player.h"
#include "SharedDefines.h"
#include "WorldSession.h"

TradeData* TradeData::GetTraderData() const
{
    return _trader->GetTradeData();
}

Item* TradeData::GetItem(TradeSlots slot) const
{
    return m_items[slot] ? _player->GetItemByGuid(m_items[slot]) : nullptr;
}

bool TradeData::HasItem(ObjectGuid itemGuid) const
{
    for (uint8 i = 0; i < TRADE_SLOT_COUNT; ++i)
        if (m_items[i] == itemGuid)
            return true;

    return false;
}

TradeSlots TradeData::GetTradeSlotForItem(ObjectGuid itemGuid) const
{
    for (uint8 i = 0; i < TRADE_SLOT_COUNT; ++i)
        if (m_items[i] == itemGuid)
            return TradeSlots(i);

    return TRADE_SLOT_INVALID;
}

Item* TradeData::GetSpellCastItem() const
{
    return m_spellCastItem ? _player->GetItemByGuid(m_spellCastItem) : nullptr;
}

void TradeData::SetItem(TradeSlots slot, Item* item)
{
    ObjectGuid const itemGuid = item ? item->GetGUID() : ObjectGuid::Empty;
    bool const slotChanged = m_items[slot] != itemGuid;
    m_items[slot] = itemGuid;

    // The client resets acceptance on the offer update; no status message is needed.
    ClearAccepted();
    GetTraderData()->ClearAccepted();

    ++_serverStateIndex;
    Update(true);
    Update(false);

    if (!slotChanged)
        return;

    // need remove possible trader spell applied to changed item
    if (slot == TRADE_SLOT_NONTRADED)
        GetTraderData()->SetSpell(0);

    // need remove possible player spell applied (possible move reagent)
    SetSpell(0);
}

void TradeData::SetSpell(uint32 spell_id, Item* castItem /*= nullptr*/)
{
    ObjectGuid itemGuid = castItem ? castItem->GetGUID() : ObjectGuid::Empty;

    if (m_spell == spell_id && m_spellCastItem == itemGuid)
        return;

    m_spell = spell_id;
    m_spellCastItem = itemGuid;

    ClearAccepted();
    GetTraderData()->ClearAccepted();

    ++_serverStateIndex;
    Update(true);                                           // send spell info to item owner
    Update(false);                                          // send spell info to caster self
}

void TradeData::SetMoney(uint32 money)
{
    if (!_player->HasEnoughMoney(money))
    {
        TradeStatusInfo info;
        info.Status = TRADE_STATUS_CLOSE_WINDOW;
        info.Result = EQUIP_ERR_NOT_ENOUGH_MONEY;
        _player->GetSession()->SendTradeStatus(info);
        _player->TradeCancel(false);                        // deletes this
        return;
    }

    _money = money;

    ClearAccepted();
    GetTraderData()->ClearAccepted();

    ++_serverStateIndex;
    Update(true);
    Update(false);
}

void TradeData::Update(bool forTarget /*= true*/)
{
    if (forTarget)
        _trader->GetSession()->SendUpdateTrade(true);      // player state for trader
    else
        _player->GetSession()->SendUpdateTrade(false);     // player state for player
}

void TradeData::SetAccepted(bool state, bool forTrader /*= false*/)
{
    _accepted = state;

    if (!state)
    {
        TradeStatusInfo info;
        info.Status = forTrader ? TRADE_STATUS_TRADE_REJECTED : TRADE_STATUS_BACK_TO_TRADE;
        if (forTrader)
            _trader->GetSession()->SendTradeStatus(info);
        else
            _player->GetSession()->SendTradeStatus(info);
    }
}

void TradeData::RecordSentSlot(TradeSlots slot, Item const* item)
{
    if (slot < 0 || slot >= TRADE_SLOT_COUNT)
        return;

    _sentSlots[slot] = item ? SentSlot{ item->GetEntry(), item->GetCount() } : SentSlot{};
}

bool TradeData::HasSentOfferChanged() const
{
    for (uint8 i = 0; i < TRADE_SLOT_COUNT; ++i)
    {
        Item const* item = GetItem(TradeSlots(i));
        uint32 entry = item ? item->GetEntry() : 0;
        uint32 count = item ? item->GetCount() : 0;
        if (_sentSlots[i].Entry != entry || _sentSlots[i].Count != count)
            return true;
    }

    return false;
}

bool TradeData::ClearMissingItems()
{
    bool anyCleared = false;
    bool traderSpellCleared = false;
    for (uint8 i = 0; i < TRADE_SLOT_COUNT; ++i)
    {
        if (m_items[i] && !GetItem(TradeSlots(i)))
        {
            m_items[i].Clear();
            anyCleared = true;
            if (i == TRADE_SLOT_NONTRADED)
            {
                if (TradeData* traderData = GetTraderData(); traderData && traderData->GetSpell())
                {
                    traderData->ClearSpell();
                    traderSpellCleared = true;
                }
            }
        }
    }

    if (anyCleared && m_spell)
        ClearSpell();

    return traderSpellCleared;
}
