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

#ifndef AZEROTHCORE_ARENASPECTATOR_H
#define AZEROTHCORE_ARENASPECTATOR_H

#include "Chat.h"
#include "Common.h"
#include "ObjectDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"

class Aura;
class Battleground;
class Player;
class Map;
class WorldPacket;

namespace WorldPackets::Commentator
{
    struct InstanceKey;
}

#define SPECTATOR_ADDON_VERSION 27
#define SPECTATOR_BUFFER_LEN 150
#define SPECTATOR_ADDON_PREFIX "ASSUN\x09"
#define SPECTATOR_COOLDOWN_MIN 20
#define SPECTATOR_COOLDOWN_MAX 900
#define SPECTATOR_SPELL_BINDSIGHT 6277
#define SPECTATOR_SPELL_SPEED 1557

namespace ArenaSpectator
{
    template<class T>
    AC_GAME_API void SendPacketTo(T const* object, std::string&& message);

    template<class T, typename Format, typename... Args>
    inline void SendCommand(T* o, Format&& fmt, Args&& ... args)
    {
        SendPacketTo(o, Acore::StringFormat(std::forward<Format>(fmt), std::forward<Args>(args)...));
    }

    template<class T>
    inline void SendCommand_String(T* o, ObjectGuid targetGUID, char const* prefix, char const* c)
    {
        if (!targetGUID.IsPlayer())
            return;

        SendCommand(o, "%s0x%016llX;%s=%s;", SPECTATOR_ADDON_PREFIX, targetGUID.GetRawValue(), prefix, c);
    }

    template<class T>
    inline void SendCommand_UInt32Value(T* o, ObjectGuid targetGUID, char const* prefix, uint32 t)
    {
        if (!targetGUID.IsPlayer())
            return;

        SendCommand(o, "%s0x%016llX;%s=%u;", SPECTATOR_ADDON_PREFIX, targetGUID.GetRawValue(), prefix, t);
    }

    template<class T>
    inline void SendCommand_GUID(T* o, ObjectGuid targetGUID, char const* prefix, ObjectGuid t)
    {
        if (!targetGUID.IsPlayer())
            return;

        SendCommand(o, "%s0x%016llX;%s=0x%016llX;", SPECTATOR_ADDON_PREFIX, targetGUID.GetRawValue(), prefix, t.GetRawValue());
    }

    template<class T>
    inline void SendCommand_Spell(T* o, ObjectGuid targetGUID, char const* prefix, uint32 id, int32 casttime)
    {
        if (!targetGUID.IsPlayer())
            return;

        SendCommand(o, "%s0x%016llX;%s=%u,%i;", SPECTATOR_ADDON_PREFIX, targetGUID.GetRawValue(), prefix, id, casttime);
    }

    template<class T>
    inline void SendCommand_Cooldown(T* o, ObjectGuid targetGUID, char const* prefix, uint32 id, uint32 dur, uint32 maxdur)
    {
        if (!targetGUID.IsPlayer())
            return;

        if (SpellInfo const* si = sSpellMgr->GetSpellInfo(id))
            if (si->SpellIconID == 1)
                return;

        SendCommand(o, "%s0x%016llX;%s=%u,%u,%u;", SPECTATOR_ADDON_PREFIX, targetGUID.GetRawValue(), prefix, id, dur, maxdur);
    }

    template<class T>
    inline void SendCommand_Aura(T* o, ObjectGuid targetGUID, char const* prefix, ObjectGuid caster, uint32 id, bool isDebuff, uint32 dispel, int32 dur, int32 maxdur, uint32 stack, bool remove)
    {
        if (!targetGUID.IsPlayer())
            return;

        SendCommand(o, "%s0x%016llX;%s=%u,%u,%i,%i,%u,%u,%u,0x%016llX;", SPECTATOR_ADDON_PREFIX, targetGUID.GetRawValue(), prefix, remove ? 1 : 0, stack, dur, maxdur, id, dispel, isDebuff ? 1 : 0, caster.GetRawValue());
    }

    AC_GAME_API bool HandleSpectatorSpectateCommand(ChatHandler* handler, std::string const& name);
    // Teleports the handler's player into spectate's arena as a spectator, with the checks of .spect spectate.
    AC_GAME_API bool SpectatePlayer(ChatHandler* handler, Player* spectate);
    AC_GAME_API bool HandleSpectatorWatchCommand(ChatHandler* handler, std::string const& name);
    AC_GAME_API void CreatePacket(WorldPacket& data, std::string const& message);
    AC_GAME_API void HandleResetCommand(Player* player);
    AC_GAME_API bool ShouldSendAura(Aura* aura, uint8 effMask, ObjectGuid targetGUID, bool remove);

    // Client arena commentator mode (Arena.Commentator.Enable)
    AC_GAME_API void SetCommentatorMode(Player* player, bool on, bool uber = false);
    // Sends SMSG_COMMENTATOR_STATE_CHANGED when the updated player flags were already sent (e.g. on map change).
    AC_GAME_API void SendCommentatorStateChanged(Player* player, bool enabled);
    // Arena in WAIT_JOIN or IN_PROGRESS matching the commentator map and key, or nullptr.
    AC_GAME_API Battleground* FindCommentatorArena(uint32 mapId, WorldPackets::Commentator::InstanceKey const& key);
    // Lists the running arenas; the client selects current (may be nullptr).
    AC_GAME_API void SendCommentatorMapInfo(Player* player, Battleground const* current);
    // Needs a previous SendCommentatorMapInfo listing bg: the client drops the roster of an unknown arena.
    AC_GAME_API void SendCommentatorPlayerInfo(Player* player, Battleground const* bg);
}

#endif
