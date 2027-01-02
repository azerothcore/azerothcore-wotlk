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

#ifndef __TRADE_DATA_H__
#define __TRADE_DATA_H__

#include "Define.h"
#include "ObjectGuid.h"

class Item;
class Player;

enum TradeSlots
{
    TRADE_SLOT_COUNT            = 7,
    TRADE_SLOT_TRADED_COUNT     = 6,
    TRADE_SLOT_NONTRADED        = 6,
    TRADE_SLOT_INVALID          = -1,
};

class AC_GAME_API TradeData
{
public:                                                 // constructors
    TradeData(Player* player, Player* trader, bool isInitiator = false) :
        _player(player), _trader(trader), _accepted(false), m_acceptProccess(false),
        _isInitiator(isInitiator), _windowOpen(false), _money(0), m_spell(0),
        _clientStateIndex(1), _serverStateIndex(1) { }

    [[nodiscard]] Player* GetTrader() const { return _trader; }
    [[nodiscard]] TradeData* GetTraderData() const;

    [[nodiscard]] Item* GetItem(TradeSlots slot) const;
    [[nodiscard]] bool HasItem(ObjectGuid itemGuid) const;
    [[nodiscard]] TradeSlots GetTradeSlotForItem(ObjectGuid itemGuid) const;
    void SetItem(TradeSlots slot, Item* item);

    [[nodiscard]] uint32 GetSpell() const { return m_spell; }
    void SetSpell(uint32 spell_id, Item* castItem = nullptr);

    [[nodiscard]] Item*  GetSpellCastItem() const;
    [[nodiscard]] bool HasSpellCastItem() const { return m_spellCastItem; }

    [[nodiscard]] uint32 GetMoney() const { return _money; }
    void SetMoney(uint32 money);

    [[nodiscard]] bool IsAccepted() const { return _accepted; }
    void SetAccepted(bool state, bool forTrader = false);

    [[nodiscard]] bool IsInAcceptProcess() const { return m_acceptProccess; }
    void SetInAcceptProcess(bool state) { m_acceptProccess = state; }

    [[nodiscard]] bool IsInitiator() const { return _isInitiator; }

    [[nodiscard]] bool IsWindowOpen() const { return _windowOpen; }
    void SetWindowOpen() { _windowOpen = true; }

    // Mirrors the client's update sequence: 1 when the window opens, +1 for every change the player sends.
    [[nodiscard]] uint32 GetClientStateIndex() const { return _clientStateIndex; }
    void UpdateClientStateIndex() { ++_clientStateIndex; }

    // Monotonic version of this side's offer: 1 when the window opens, +1 on every offer change sent to the partner.
    [[nodiscard]] uint32 GetServerStateIndex() const { return _serverStateIndex; }
    void UpdateServerStateIndex() { ++_serverStateIndex; }

    void RecordSentSlot(TradeSlots slot, Item const* item);
    [[nodiscard]] bool HasSentOfferChanged() const;
    bool ClearMissingItems();

private:                                                // internal functions
    void Update(bool for_trader = true);
    void ClearAccepted() { _accepted = false; }
    void ClearSpell() { m_spell = 0; m_spellCastItem.Clear(); }

private:                                                // fields
    struct SentSlot
    {
        uint32 Entry = 0;
        uint32 Count = 0;
    };

    Player*    _player;                                // Player who own of this TradeData
    Player*    _trader;                                // Player who trade with m_player

    bool       _accepted;                              // m_player press accept for trade list
    bool       m_acceptProccess;                        // one from player/trader press accept and this processed
    bool       _isInitiator;                           // true for the side that sent CMSG_INITIATE_TRADE
    bool       _windowOpen;                            // true once TRADE_STATUS_OPEN_WINDOW has been sent

    uint32     _money;                                 // m_player place money to trade

    uint32     m_spell;                                 // m_player apply spell to non-traded slot item
    ObjectGuid m_spellCastItem;                         // applied spell casted by item use

    ObjectGuid m_items[TRADE_SLOT_COUNT];               // traded itmes from m_player side including non-traded slot
    SentSlot   _sentSlots[TRADE_SLOT_COUNT] = {};      // entry and stack count last sent to the partner per slot

    uint32     _clientStateIndex;                      // m_player changes (item set/cleared, gold set) since open, plus 1
    uint32     _serverStateIndex;                      // offer version echoed back in CMSG_ACCEPT_TRADE
};

#endif
