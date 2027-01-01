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

#ifndef AZEROTHCORE_ACCOUNT_FLAGS_H
#define AZEROTHCORE_ACCOUNT_FLAGS_H

#include "Define.h"

#define MAX_ACCOUNT_FLAG 32
enum AccountFlag
{
    ACCOUNT_FLAG_GM                   = 0x1,        // Account is GM
    ACCOUNT_FLAG_NOKICK               = 0x2,        // Will not be logged out while AFK
    ACCOUNT_FLAG_COLLECTOR            = 0x4,        // Collector's Edition
    ACCOUNT_FLAG_TRIAL                = 0x8,        // Trial account
    ACCOUNT_FLAG_CANCELLED            = 0x10,       // NYI UNK
    ACCOUNT_FLAG_IGR                  = 0x20,       // NYI Internet Game Room (Internet cafe?)
    ACCOUNT_FLAG_WHOLESALER           = 0x40,       // NYI UNK
    ACCOUNT_FLAG_PRIVILEGED           = 0x80,       // NYI UNK
    ACCOUNT_FLAG_EU_FORBID_ELV        = 0x100,      // NYI UNK
    ACCOUNT_FLAG_EU_FORBID_BILLING    = 0x200,      // NYI UNK
    ACCOUNT_FLAG_RESTRICTED           = 0x400,      // NYI UNK
    ACCOUNT_FLAG_REFERRAL             = 0x800,      // NYI Recruit-A-Friend, either referer or referee
    ACCOUNT_FLAG_BLIZZARD             = 0x1000,     // NYI UNK
    ACCOUNT_FLAG_RECURRING_BILLING    = 0x2000,     // NYI UNK
    ACCOUNT_FLAG_NOELECTUP            = 0x4000,     // NYI UNK
    ACCOUNT_FLAG_KR_CERTIFICATE       = 0x8000,     // NYI Korean certificate?
    ACCOUNT_FLAG_EXPANSION_COLLECTOR  = 0x10000,    // NYI TBC Collector's Edition
    ACCOUNT_FLAG_DISABLE_VOICE        = 0x20000,    // NYI Can't join voice chat
    ACCOUNT_FLAG_DISABLE_VOICE_SPEAK  = 0x40000,    // NYI Can't speak in voice chat
    ACCOUNT_FLAG_REFERRAL_RESURRECT   = 0x80000,    // NYI Scroll of Resurrection
    ACCOUNT_FLAG_EU_FORBID_CC         = 0x100000,   // NYI UNK
    ACCOUNT_FLAG_OPENBETA_DELL        = 0x200000,   // NYI https://wowpedia.fandom.com/wiki/Dell_XPS_M1730_World_of_Warcraft_Edition
    ACCOUNT_FLAG_PROPASS              = 0x400000,   // NYI UNK
    ACCOUNT_FLAG_PROPASS_LOCK         = 0x800000,   // NYI Pro pass (arena tournament)
    ACCOUNT_FLAG_PENDING_UPGRADE      = 0x1000000,  // NYI UNK
    ACCOUNT_FLAG_RETAIL_FROM_TRIAL    = 0x2000000,  // NYI UNK
    ACCOUNT_FLAG_EXPANSION2_COLLECTOR = 0x4000000,  // NYI WotLK Collector's Edition
    ACCOUNT_FLAG_OVERMIND_LINKED      = 0x8000000,  // NYI Linked with Battle.net account
    ACCOUNT_FLAG_DEMOS                = 0x10000000, // NYI UNK
    ACCOUNT_FLAG_DEATH_KNIGHT_OK      = 0x20000000, // Allowed to create Death Knight (account met heroic level requirement on WotLK+)
    // Below might be StarCraft II related
    ACCOUNT_FLAG_S2_REQUIRE_IGR       = 0x40000000, // NYI UNK
    ACCOUNT_FLAG_S2_TRIAL             = 0x80000000, // NYI UNK
    // ACCOUNT_FLAG_S2_RESTRICTED        = 0xFFFFFFFF,  // NYI UNK
};

constexpr uint32 ACCOUNT_FLAGS_ALL =
    ACCOUNT_FLAG_GM | ACCOUNT_FLAG_NOKICK | ACCOUNT_FLAG_COLLECTOR |
    ACCOUNT_FLAG_TRIAL | ACCOUNT_FLAG_CANCELLED | ACCOUNT_FLAG_IGR |
    ACCOUNT_FLAG_WHOLESALER | ACCOUNT_FLAG_PRIVILEGED | ACCOUNT_FLAG_EU_FORBID_ELV |
    ACCOUNT_FLAG_EU_FORBID_BILLING | ACCOUNT_FLAG_RESTRICTED | ACCOUNT_FLAG_REFERRAL |
    ACCOUNT_FLAG_BLIZZARD | ACCOUNT_FLAG_RECURRING_BILLING | ACCOUNT_FLAG_NOELECTUP |
    ACCOUNT_FLAG_KR_CERTIFICATE | ACCOUNT_FLAG_EXPANSION_COLLECTOR | ACCOUNT_FLAG_DISABLE_VOICE |
    ACCOUNT_FLAG_DISABLE_VOICE_SPEAK | ACCOUNT_FLAG_REFERRAL_RESURRECT | ACCOUNT_FLAG_EU_FORBID_CC |
    ACCOUNT_FLAG_OPENBETA_DELL | ACCOUNT_FLAG_PROPASS | ACCOUNT_FLAG_PROPASS_LOCK |
    ACCOUNT_FLAG_PENDING_UPGRADE | ACCOUNT_FLAG_RETAIL_FROM_TRIAL | ACCOUNT_FLAG_EXPANSION2_COLLECTOR |
    ACCOUNT_FLAG_OVERMIND_LINKED | ACCOUNT_FLAG_DEMOS | ACCOUNT_FLAG_DEATH_KNIGHT_OK |
    ACCOUNT_FLAG_S2_REQUIRE_IGR | ACCOUNT_FLAG_S2_TRIAL;

struct AccountFlagName
{
    char const* Full;
    char const* ShortName;
};

AC_COMMON_API extern AccountFlagName const accountFlagNames[MAX_ACCOUNT_FLAG];

#endif
