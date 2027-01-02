## 18.0.0-dev.10 | Commit: [a684fa76db041f37f3d5a12da9bbde0a79e19bd0](https://github.com/azerothcore/azerothcore-wotlk/commit/a684fa76db041f37f3d5a12da9bbde0a79e19bd0)

### Changed

- Removed 25 prepared statements that nothing in the core uses: 13 from `CharacterDatabase`, 9 from `LoginDatabase`
  and 3 from `WorldDatabase`.

### How to upgrade

If a module or custom code no longer compiles because one of these is missing, use the replacement:

- `CHAR_SEL_DATA_BY_NAME`, `CHAR_SEL_DATA_BY_GUID` → `sCharacterCache->GetCharacterCacheByName()`,
  `GetCharacterCacheByGuid()`. Both can also return a deleted character that is still in the database; its `Name` is
  empty.
- `CHAR_SEL_ACCOUNT_BY_NAME` → `sCharacterCache->GetCharacterAccountIdByName()`
- `LOGIN_SEL_ACCOUNT_ID_BY_NAME` → `LOGIN_GET_ACCOUNT_ID_BY_USERNAME` or `AccountMgr::GetId()`

The others have no direct replacement. Run the SQL from your own code instead: `Query()` or `AsyncQuery()` for the
`_SEL_` statements, `Execute()` for the `_DEL_` and `_UPD_` ones, on the same database:

- `CHAR_SEL_CHARACTER_MAILCOUNT_UNREAD`, `CHAR_SEL_CHARACTER_MAILCOUNT_UNREAD_SYNCH`, `CHAR_DEL_GUILD_MEMBERS`,
  `CHAR_UPD_GUILD_BANK_EVENTLOG_TAB`, `CHAR_DEL_GUILD_MEMBER_WITHDRAW`, `CHAR_SEL_CHARACTER_AURA_FROZEN`,
  `CHAR_SEL_CHARACTER_AT_LOGIN`, `CHAR_SEL_CHAR_CLASS_LVL_AT_LOGIN`, `CHAR_SEL_NEXT_MAIL_DELIVERYTIME`,
  `CHAR_SEL_PVPSTATS_FACTIONS_OVERALL`
- `LOGIN_SEL_IP_BANNED`, `LOGIN_SEL_FAILEDLOGINS`, `LOGIN_SEL_NUM_CHARS_ON_REALM`, `LOGIN_SEL_ACCOUNT_RECRUITER`,
  `LOGIN_SEL_BANS`, `LOGIN_SEL_LAST_ATTEMPT_IP`, `LOGIN_SEL_LAST_IP`, `LOGIN_SEL_AUTOBROADCAST_LOCALE_BY_ID`
- `WORLD_SEL_ITEM_TEMPLATE_BY_NAME`, `WORLD_SEL_GAME_EVENT_ARENA_SEASON`, `WORLD_SEL_GAMEOBJECT_TARGET` (the last one
  never had a query)

## 18.0.0-dev.9 | Commit: [a684fa76db041f37f3d5a12da9bbde0a79e19bd0](https://github.com/azerothcore/azerothcore-wotlk/commit/a684fa76db041f37f3d5a12da9bbde0a79e19bd0)

### Changed

- `Player::UpdateZone` with `force` no longer calls `OutdoorPvP::HandlePlayerLeaveZone` and `HandlePlayerEnterZone` when the player stays in the same zone.

### How to upgrade

- If your outdoor PvP script gives a buff in `HandlePlayerEnterZone` that a resurrected player should get again, give it in `HandlePlayerResurrects` too.

## 18.0.0-dev.8 | Commit: [26b36865a9342318d0d8b46dbc11d02119d1cf36](https://github.com/azerothcore/azerothcore-wotlk/commit/26b36865a9342318d0d8b46dbc11d02119d1cf36)

### Changed

- Removed 217 `acore_string` entries that the core does not use, with their `acore_string_locale` translations.
- Removed the 182 `LANG_*` constants in `Language.h` that nothing in the core uses.

### How to upgrade

- If a module or custom code no longer compiles because a `LANG_*` constant is missing, give it its own text in
  `module_string`, or its own constant and `acore_string` row with an id the core does not use.
- Ids used as plain numbers still compile, but now show `No entry for acore_string (<id>) in DB.` Check custom code,
  SmartAI action 220 (`SMART_ACTION_PLAYER_TALK`) and `DungeonAccessRequirements.OptionalStringID` in
  `worldserver.conf`. The SQL update in this change lists the removed ids.
- SQL that adds `acore_string_locale` rows for the removed ids, without adding the `acore_string` rows too, still runs,
  but the server skips those rows and logs an error for each at startup. Remove them.

## 18.0.0-dev.7 | Commit: [e953c082b4e5ea02651c673673e5150d25daf64b](https://github.com/azerothcore/azerothcore-wotlk/commit/e953c082b4e5ea02651c673673e5150d25daf64b)

### Changed

- The loot table classes moved from `LootMgr.h` to the new header `LootStore.h`: `LootStore`, `LootTemplate`, `LootTemplateMap`, `LootIdSet`, the `LootTemplates_*` stores, the `LoadLootTemplates_*()` functions and `LoadLootTables()`. Their names and behavior are unchanged.
- `LootMgr.h` does not include `LootStore.h`. It keeps `LootStoreItem`, `LootStoreItemList`, `LootItem`, `Loot` and the loot enums.

### How to upgrade

- If a file uses one of the moved names, add `#include "LootStore.h"`. It includes `LootMgr.h` too.
- A script hook that only takes a `LootStore const&` or a `LootTemplate const*` and does not use it needs no change.
- To support older cores as well, guard the include:

```cpp
#include "LootMgr.h"
#if __has_include("LootStore.h")
#include "LootStore.h"
#endif
```

## 18.0.0-dev.6 | Commit: [e9542231d4c9411b69271d49969d0d74f5d92422](https://github.com/azerothcore/azerothcore-wotlk/commit/e9542231d4c9411b69271d49969d0d74f5d92422)

### Removed

- The creature script hook `OnQuestComplete` (`CreatureScript::OnQuestComplete` and `ScriptMgr::OnQuestComplete`). The core never called it.

### How to upgrade

- If your own code calls `ScriptMgr::OnQuestComplete`, move what the override does into that code first.
- Delete any override of `CreatureScript::OnQuestComplete`. The core never ran it.
- To run code when a player turns in a quest to a creature, override `CreatureScript::OnQuestReward` instead.
- An override without the `override` keyword still compiles, but nothing calls it.

## 18.0.0-dev.5 | Commit: [7ac90fa9dd5915ed79d042fd0b2d9b7a7b37a0cf](https://github.com/azerothcore/azerothcore-wotlk/commit/7ac90fa9dd5915ed79d042fd0b2d9b7a7b37a0cf)

### Changed

The account flags moved from `Common.h` to the new header `AccountFlags.h`. Values and types are unchanged:

- `AccountFlag` and its `ACCOUNT_FLAG_*` values
- `ACCOUNT_FLAGS_ALL`
- `MAX_ACCOUNT_FLAG`
- `AccountFlagName` and `accountFlagNames`

The members of `AccountFlagName` are renamed.

### How to upgrade

- If a file uses one of these names and no longer compiles, add `#include "AccountFlags.h"` to it.
  `Common.h` does not include the new header.
- `AccountFlagName::full` → `AccountFlagName::Full`
- `AccountFlagName::shortName` → `AccountFlagName::ShortName`

## 18.0.0-dev.4 | Commit: [baa1b24d5351d9ecc70c76a00b27b5717a7c42d8](https://github.com/azerothcore/azerothcore-wotlk/commit/baa1b24d5351d9ecc70c76a00b27b5717a7c42d8)

### Changed

- `ScriptMgr.h` no longer includes `InstanceScript.h`. It includes `Creature.h` instead. `CreatureAI.h`, `UnitAI.h`, `ZoneScript.h`, `AreaBoundary.h`, `EventMap.h` and `TaskScheduler.h` came along with `InstanceScript.h` and are gone from it too.
- `InstanceScript.h` no longer includes `Log.h`.
- The `OUT_SAVE_INST_DATA*` and `OUT_LOAD_INST_DATA*` macros now call member functions of `InstanceScript`. The log output is the same.

### How to upgrade

- If a file no longer compiles, add the header of what it uses:
  - `InstanceScript` members, or encounter states such as `DONE`: `#include "InstanceScript.h"`
  - `creature->AI()->...`: `#include "CreatureAI.h"`
  - `EventMap`: `#include "EventMap.h"`
  - `TaskScheduler`: `#include "TaskScheduler.h"`
  - `LOG_*`: `#include "Log.h"`
- A C-style cast such as `(ZoneScript*)player->GetInstanceScript()` still compiles without `InstanceScript.h`, but it is then an unchecked cast. Add the include there too.
- The `OUT_*_INST_DATA*` macros only work inside a class that derives from `InstanceScript`. Elsewhere, use `LOG_DEBUG` or `LOG_ERROR` directly.

## 18.0.0-dev.3 | Commit: [09cd582fc1b01f092fdb664c29082ec62cdebcf0](https://github.com/azerothcore/azerothcore-wotlk/commit/09cd582fc1b01f092fdb664c29082ec62cdebcf0)

### Changed

- These headers no longer include `DatabaseEnv.h`
  ([#29670](https://github.com/azerothcore/azerothcore-wotlk/pull/29670)):
  `AchievementMgr.h`, `AuctionHouseMgr.h`, `CalendarMgr.h`, `Corpse.h`, `CreatureData.h`, `Guild.h`,
  `InstanceSaveMgr.h`, `Item.h`, `ObjectMgr.h`, `QuestDef.h`, `RaceMgr.h`, `SocialMgr.h` and `WorldSession.h`.
  Headers that include them, such as `Player.h` and `ScriptMgr.h`, no longer bring it in either.

### How to upgrade

If a file uses `CharacterDatabase`, `LoginDatabase`, `WorldDatabase` or their prepared statement ids (`CHAR_*`,
`LOGIN_*`, `WORLD_*`) and no longer compiles, add the include to it:

```cpp
#include "DatabaseEnv.h"
```

## 18.0.0-dev.2 | Commit: [8e8c3209cdacca6de043133153b0b69eb301ee9b](https://github.com/azerothcore/azerothcore-wotlk/commit/8e8c3209cdacca6de043133153b0b69eb301ee9b)

### Changed

- `Chat.h` (through `ChatCommand.h` and `ChatCommandHelpers.h`) and `ReputationMgr.h` no longer include `Language.h`.
- `AcoreStrings` now has the fixed underlying type `uint32`, so headers can forward-declare it with `enum AcoreStrings : uint32;`.
- `ReputationRankStrIndex` is no longer `constexpr`. Its name, type and values are unchanged.

### How to upgrade

- If a file uses `LANG_*` texts or `BROADCAST_TEXT_*` ids and no longer compiles, add `#include "Language.h"` to it.
- `ReputationRankStrIndex` can no longer be used in constant expressions (e.g. `static_assert` or a `constexpr` variable). Use the `LANG_REP_*` values directly there.

## 18.0.0-dev.1 | Commit: [5243c7827deeaceb1653cf355ccefd1993b0ea3b](https://github.com/azerothcore/azerothcore-wotlk/commit/5243c7827deeaceb1653cf355ccefd1993b0ea3b)

### Changed

- The player's teleport, summon offer, fall, `.recall` position and movement acknowledgement functions moved from `Player`
  to the new `PlayerMovementMgr` class ([#29651](https://github.com/azerothcore/azerothcore-wotlk/pull/29651)).
  They no longer exist on `Player`, so code calling them there stops compiling. What they do has not changed.

### How to upgrade

Include `PlayerMovementMgr.h` and call the functions through `player->GetMovementMgr()`. Names and parameters are the same:

```cpp
// Before
player->TeleportTo(mapId, x, y, z, o);

// After
#include "PlayerMovementMgr.h"

player->GetMovementMgr().TeleportTo(mapId, x, y, z, o);
```

The ones modules use most are `TeleportTo`, `TeleportToEntryPoint`, `IsBeingTeleported`, `IsBeingTeleportedNear`,
`IsBeingTeleportedFar`, `GetTeleportDest`, `SetSummonPoint`, `SummonIfPossible`, `SaveRecallPosition` and
`SetFallInformation`. `PlayerMovementMgr.h` has the full list.

These need more than the new call:

- `m_recallMap`, `m_recallX`, `m_recallY`, `m_recallZ` and `m_recallO` are gone. Read the position with
  `player->GetMovementMgr().GetRecallPosition()`, which returns a `WorldLocation`, and set it to the player's current
  position with `SaveRecallPosition()`.
- `NEAR_TELEPORT_ACK_TIMEOUT`, `ROOT_ACK_GRACE_MS` and `ROOT_LANDING_GRACE_MS` are now constants of `PlayerMovementMgr`
  instead of `Player`.
- `SendTeleportAckPacket` is now private and has no replacement. `TeleportTo` sends the packet itself.

`Player::IsFalling`, the homebind functions, `SetEntryPoint`, `SetMover` and `SetClientControl` stay on `Player`.

## 17.0.0-dev.0 | Commit: [b024cdb089c565ffb1c636e31a123f8f88c48478
](https://github.com/azerothcore/azerothcore-wotlk/commit/b024cdb089c565ffb1c636e31a123f8f88c48478


`playercreateinfo`, `playercreateinfo_action` and `playercreateinfo_item` now select rows with a
race/class bitmask, matching `playercreateinfo_skills`, `playercreateinfo_cast_spell` and
`playercreateinfo_spell_custom`, which already did. The `race` and `class` columns are replaced by
`raceMask` and `classMask`, so one row can now cover several races and classes.

### How to upgrade

Existing rows, custom ones included, are converted in place by the migration. Nothing needs
re-entering, and start positions that a realm has moved are kept.

**Race and class ids above 32 cannot be converted**, because a mask is 32 bits and there is no bit
to hold them. The update checks for them before it changes anything and stops with

> A race or class id above 32 does not fit a 32 bit mask. Remap or remove those rows, then re-run.

leaving all three tables as they were. Find them with

```sql
SELECT * FROM playercreateinfo WHERE race > 32 OR class > 32;
```

and the same on `playercreateinfo_action` and `playercreateinfo_item`, then remap or remove them and
run the update again. Nothing needs undoing first.

SQL that **writes** these tables does need updating. Race and class ids are 1-based, so an id `n`
becomes `1 << (n - 1)`: race 3 (Dwarf) becomes `raceMask` 4, class 3 (Hunter) becomes `classMask` 4.
Anything reading `playercreateinfo.race` or `.class` needs the new column names.

A stored 0 keeps meaning "all" in `playercreateinfo_action` and `playercreateinfo_item`.
`playercreateinfo` is the exception: it now refuses an empty mask and logs an `sql.sql` error,
because that table creates the race/class pairs rather than decorating existing ones, so "all" there
would invent pairs the game does not have, such as a human shaman, and offer them at character
creation. Every row there has to name its races and its classes.

Positional inserts are the dangerous case, because they keep working while meaning something else.
A statement like `INSERT INTO playercreateinfo VALUES (3, 1, ...)` meant dwarf warrior and now means
human plus orc warrior, and the row count is unchanged so nothing reports a problem.

Two modules are affected:

- **mod-arac** ([heyitsbench/mod-arac](https://github.com/heyitsbench/mod-arac)) inserts
  positionally into both `playercreateinfo` and `playercreateinfo_action`. Applied after this
  change, every row lands without error while covering the wrong combinations: 100 race/class
  combinations become 65, with 16 covered by more than one row. Characters belonging to a
  combination that is no longer defined stop appearing in the character list and cannot be loaded.
- **mod-worgoblin** ([heyitsbench/mod-worgoblin](https://github.com/heyitsbench/mod-worgoblin))
  names the column in every statement that touches these tables, both its `DELETE`s and its
  `INSERT`s, so applying it to a converted database fails immediately with
  `Unknown column 'race'` and changes nothing. Loud and harmless, but it still needs updating.

Update either module before applying this.

One row class is dropped by the migration: a `playercreateinfo_action` row with `race` or `class`
set to 0. Such a row did nothing before, because it resolved to a race or class that does not exist,
but as a mask 0 means "all" and the row would suddenly apply to every character. The shipped data
has none; this only affects custom rows.

Overlapping masks are now representable, where one row per race/class pair made them impossible.
All three loaders log an `sql.sql` error when two rows cover the same pair.

## 7.0.0-dev.1 | Commit: [0c4feb674444210da295751a0c4e5eefb9c771f1
](https://github.com/azerothcore/azerothcore-wotlk/commit/0c4feb674444210da295751a0c4e5eefb9c771f1


### How to upgrade

Motd is removed from config file

Motd is can now be found in auth database table `motd`

`realmid` = Realm ID or -1 for all realms.
`text` = Text for Motd

Specified realmId is prioritized over -1 (All Realms)

For example:

You have realm 1, 2, 3

(-1, "This Motd will show for 2, 3")
(1, "This Motd will show for 1")

## 6.0.0-dev.3 | Commit: [44b7a0666c78dc99ab0bbc94045abb6685b3ad86
](https://github.com/azerothcore/azerothcore-wotlk/commit/44b7a0666c78dc99ab0bbc94045abb6685b3ad86


### Added

- New hook for OnQuestComputeXP(). The intended use is to change the XP values for certain quests programmatically. The hook is triggered after XP calculation and before rewarding XP or gold to the player.

### How to upgrade

- No special changes needed. The new hook is available for use and should not interfere with any existing hooks or logic.

## 6.0.0-dev.2 | Commit: [680e60c68b1864596bf23d427e9f4742c6437b86
](https://github.com/azerothcore/azerothcore-wotlk/commit/680e60c68b1864596bf23d427e9f4742c6437b86


### Changed
Removed Rate.XP.BattlegroundKill, added one rate config for each bg.

### How to upgrade

Delete Rate.XP.BattlegroundKill, and then set all the battlegroundkill rate for each bg.
Rate.XP.BattlegroundKillAV   = 1
Rate.XP.BattlegroundKillWSG  = 1
Rate.XP.BattlegroundKillAB   = 1
Rate.XP.BattlegroundKillEOTS = 1
Rate.XP.BattlegroundKillSOTA = 1
Rate.XP.BattlegroundKillIC   = 1


## 6.0.0-dev.1 | Commit: [de13bf426e162ee10cbd5470cec74122d1d4afa0
](https://github.com/azerothcore/azerothcore-wotlk/commit/de13bf426e162ee10cbd5470cec74122d1d4afa0


## How to upgrade
- `PrepareStatment`

```diff
- setNull(...)
+ SetData(...)
```
```diff
- setBool(...)
+ SetData(...)
```
```diff
- setUInt8(...)
+ SetData(...)
```
```diff
- setInt8(...)
+ SetData(...)
```
```diff
- setUInt16(...)
+ SetData(...)
```
```diff
- setInt16(...)
+ SetData(...)
```
```diff
- setUInt32(...)
+ SetData(...)
```
```diff
- setUInt64(...)
+ SetData(...)
```
```diff
- setInt64(...)
+ SetData(...)
```
```diff
- setFloat(...)
+ SetData(...)
```
```diff
- setDouble(...)
+ SetData(...)
```
```diff
- setString(...)
+ SetData(...)
```
```diff
- setStringView(...)
+ SetData(...)
```
```diff
- setBinary(...)
+ SetData(...)
```

- `Fields`

```diff
- GetBool()
+ Get<bool>()
```
```diff
- GetUInt8()
+ Get<uint8>()
```
```diff
- GetInt8()
+ Get<int8>()
```
```diff
- GetUInt16()
+ Get<uint16>()
```
```diff
- GetInt16()
+ Get<int16>()
```
```diff
- GetUInt32()
+ Get<uint32>()
```
```diff
- GetInt32()
+ Get<int32>()
```
```diff
- GetUInt64()
+ Get<uint64>()
```
```diff
- GetInt64()
+ Get<int64>()
```
```diff
- GetFloat()
+ Get<float>()
```
```diff
- GetDouble()
+ Get<double>()
```
```diff
- GetString()
+ Get<std::string>()
```
```diff
- GetStringView()
+ Get<std::string_view>()
```
```diff
- GetBinary()
+ Get<Binary>()
```

## 5.0.0-dev.1 | Commit: [8b7df23f064f8c1c41aea222342b53f109c4e3b9
](https://github.com/azerothcore/azerothcore-wotlk/commit/8b7df23f064f8c1c41aea222342b53f109c4e3b9


### How to upgrade

```diff
- time(nullptr)
+ GameTime::GetGameTime().count()
```
```diff
- sWorld->GetGameTime()
+ GameTime::GetGameTime().count()
```
```diff
- World::GetGameTimeMS()
+ GameTime::GetGameTimeMS().count()
```

## 5.0.0-dev.0 | Commit: [2fd8b00d7bac1f9c9b565916453cf490fb069df0
](https://github.com/azerothcore/azerothcore-wotlk/commit/2fd8b00d7bac1f9c9b565916453cf490fb069df0


We suggest that you always use the latest version of our master branch.
https://github.com/azerothcore/azerothcore-wotlk/tree/master

### How to upgrade

For server administrators: instructions about how to upgrade existing servers are available [here](http://www.azerothcore.org/wiki/Upgrade-from-pre-2.0.0-to-latest-master).

## Release notes

This PR removes the modelId column from creature table to allow us to move to a dual entry spawn system.

If this causes an issue for in game or custom spawns the following line of SAI can update the modelId.

(#entryorguid,0,0,0,11,0,100,0,0,0,0,0,0,3,0,#modelId,0,0,0,0,1,0,0,0,0,0,0,0,0,"Creature Name - On Spawn - Change Model to #modelId"),

Special thanks to @Shin @Kitzunu @M'Dic for assistance.

## 4.0.0-dev.13 | Commit: [bc82f36f1ff46bb21d32e1cfdaec8271dde08af1
](https://github.com/azerothcore/azerothcore-wotlk/commit/bc82f36f1ff46bb21d32e1cfdaec8271dde08af1


### Added

```cpp
// Unit.cpp
    virtual void Talk(std::string_view text, ChatMsg msgType, Language language, float textRange, WorldObject const* target);
    virtual void Say(std::string_view text, Language language, WorldObject const* target = nullptr);
    virtual void Yell(std::string_view text, Language language, WorldObject const* target = nullptr);
    virtual void TextEmote(std::string_view text, WorldObject const* target = nullptr, bool isBossEmote = false);
    virtual void Whisper(std::string_view text, Language language, Player* target, bool isBossWhisper = false);
    virtual void Talk(uint32 textId, ChatMsg msgType, float textRange, WorldObject const* target);
    virtual void Say(uint32 textId, WorldObject const* target = nullptr);
    virtual void Yell(uint32 textId, WorldObject const* target = nullptr);
    virtual void TextEmote(uint32 textId, WorldObject const* target = nullptr, bool isBossEmote = false);
    virtual void Whisper(uint32 textId, Player* target, bool isBossWhisper = false);
```

### Removed

```cpp
// Object.cpp
    void MonsterSay(const char* text, uint32 language, WorldObject const* target);
    void MonsterYell(const char* text, uint32 language, WorldObject const* target);
    void MonsterTextEmote(const char* text, WorldObject const* target, bool IsBossEmote = false);
    void MonsterWhisper(const char* text, Player const* target, bool IsBossWhisper = false);
    void MonsterSay(int32 textId, uint32 language, WorldObject const* target);
    void MonsterYell(int32 textId, uint32 language, WorldObject const* target);
    void MonsterTextEmote(int32 textId, WorldObject const* target, bool IsBossEmote = false);
    void MonsterWhisper(int32 textId, Player const* target, bool IsBossWhisper = false);

    void SendPlaySound(uint32 Sound, bool OnlySelf);
```

### How to upgrade

```diff
- creature->MonsterSay(text, LANG_XXX, nullptr);
+ creature->Say(text, LANG_XXX);

- creature->MonsterTextEmote(text, 0);
+ creature->TextEmote(text);

- creature->MonsterWhisper(text, receiver);
+ creature->Whisper(text, LANG_XXX, receiver);

- creature->MonsterYell(text, LANG_XXX, NULL);
+ creature->Yell(text, LANG_XXX);

- creature->MonsterWhisper(text, target, isBossWhisper);
+ creature->Whisper(text, LANG_XXX, target, isBossWhisper);

- SendPlaySound(uint32 Sound, bool OnlySelf);
 PlayDirectSound(uint32 sound_id, Player* target = nullptr);
```

## 4.0.0-dev.12 | Commit: [bcec4191e43de8a7b57a4219d6baaa7c5e3dfaf1
](https://github.com/azerothcore/azerothcore-wotlk/commit/bcec4191e43de8a7b57a4219d6baaa7c5e3dfaf1



### Added

- Added `OnPlayerPVPFlagChange` hook, it will be executed after the pvp flag from a player gets changed.



## 4.0.0-dev.11 | Commit: [d18545263fda54e19c875d22adfb28ae4072ec01
](https://github.com/azerothcore/azerothcore-wotlk/commit/d18545263fda54e19c875d22adfb28ae4072ec01


### Added

- Added `OnBeforeFinalizePlayerWorldSession ` that can be used to modify the cache version that is sent to the client via modules.
## 4.0.0-dev.10 | Commit: [0897705a6814fc19007e5f88fbcb98b3689880c9
](https://github.com/azerothcore/azerothcore-wotlk/commit/0897705a6814fc19007e5f88fbcb98b3689880c9


### How to upgrade

Upgrade your Boost version to 1.74 or higher.

## 4.0.0-dev.9 | Commit: [edfc2a8db48a17bf3e9ace0b36edc819aa0e5e23
](https://github.com/azerothcore/azerothcore-wotlk/commit/edfc2a8db48a17bf3e9ace0b36edc819aa0e5e23


Changelog for commit "[feature(Core/Spells): Allow to learn all spells for characters on creation](https://github.com/azerothcore/azerothcore-wotlk/commit/06ee4ea7c46a5c0494dd7502a7646e84f83dab89)"

### Added

- All abilities for classes up to TBC into playercreateinfo_spell_custom
- Config option PlayerStart.AllSpells - If enabled, players will start with all their class spells (not talents). You must populate playercreateinfo_spell_custom table with the spells you want, or this will not work! The table has data for all classes / races up to TBC expansion.

### Removed

- Config option PlayerStart.CustomSpells

### How to upgrade

- Update the worldserver.conf file with the new PlayerStart.AllSpells if you want to change it to "ON". Otherwise it will go with the default option "OFF" from the worldserver.conf.dist file.

## 4.0.0-dev.8 | Commit: [edfc2a8db48a17bf3e9ace0b36edc819aa0e5e23
](https://github.com/azerothcore/azerothcore-wotlk/commit/edfc2a8db48a17bf3e9ace0b36edc819aa0e5e23


Changelog for commit "[fix(Core/Player): Use SkillLineAbility.dbc to determine player initial spells - skill assignment done in a new table `playercreateinfo_skills`](https://github.com/azerothcore/azerothcore-wotlk/commit/1be561e03b56dc396270335886e59eddad9fa0c6)"

### Added

- playercreateinfo_skills - New Database table for skill assignment.

### Removed

- playercreateinfo_spells

### Changed

- Use SkillLineAbility.dbc to determine player initial spells.
- Renamed SkillLineAbilityEntry fields

### How to upgrade

```diff
-    uint32    id;                                           // 0        m_ID
-    uint32    skillId;                                      // 1        m_skillLine
-    uint32    spellId;                                      // 2        m_spell
-    uint32    racemask;                                     // 3        m_raceMask
-    uint32    classmask;                                    // 4        m_classMask
-    //uint32    racemaskNot;                                // 5        m_excludeRace
-    //uint32    classmaskNot;                               // 6        m_excludeClass
-    uint32    req_skill_value;                              // 7        m_minSkillLineRank
-    uint32    forward_spellid;                              // 8        m_supercededBySpell
-    uint32    learnOnGetSkill;                              // 9        m_acquireMethod
-    uint32    max_value;                                    // 10       m_trivialSkillLineRankHigh
-    uint32    min_value;                                    // 11       m_trivialSkillLineRankLow
-    //uint32    characterPoints[2];                         // 12-13    m_characterPoints[2]
+    uint32 ID;                                              // 0
+    uint32 SkillLine;                                       // 1
+    uint32 Spell;                                           // 2
+    uint32 RaceMask;                                        // 3
+    uint32 ClassMask;                                       // 4
+    //uint32 ExcludeRace;                                   // 5
+    //uint32 ExcludeClass;                                  // 6
+    uint32 MinSkillLineRank;                                // 7
+    uint32 SupercededBySpell;                               // 8
+    uint32 AcquireMethod;                                   // 9
+    uint32 TrivialSkillLineRankHigh;                        // 10
+    uint32 TrivialSkillLineRankLow;                         // 11
+    //uint32 CharacterPoints[2];                            // 12-13
```

- for example skillLine->forward_spellid will become skillLine->SupercededBySpell

## 4.0.0-dev.7 | Commit: [59a3912a3b3bd4dd2d8e2b1c2cdd225b9c4d6244
](https://github.com/azerothcore/azerothcore-wotlk/commit/59a3912a3b3bd4dd2d8e2b1c2cdd225b9c4d6244


### Removed
- Old gossips api [#5414](https://github.com/azerothcore/azerothcore-wotlk/pull/5414)

### How to upgrade
- `player->ADD_GOSSIP_ITEM(whatever)` -> `AddGossipItemFor(player, whatever)`
- `player->ADD_GOSSIP_ITEM_DB(whatever)` -> `AddGossipItemFor(player, whatever)`
- `player->ADD_GOSSIP_ITEM_EXTENDED(whatever)` -> `AddGossipItemFor(player, whatever)`
- `player->CLOSE_GOSSIP_MENU()` -> `CloseGossipMenuFor(player)`
- `player->SEND_GOSSIP_MENU(textid, creature->GetGUID())` -> `SendGossipMenuFor(player, textid, creature->GetGUID())`

You also need  `#include "ScriptedGossip.h"` in your cpp files

## 4.0.0-dev.6 | Commit: [59a3912a3b3bd4dd2d8e2b1c2cdd225b9c4d6244
](https://github.com/azerothcore/azerothcore-wotlk/commit/59a3912a3b3bd4dd2d8e2b1c2cdd225b9c4d6244


### Changed
- New options for loading scripts `static dynamic minimal-static minimal-dynamic` [#5346](https://github.com/azerothcore/azerothcore-wotlk/pull/5346)
```
static - Build statically. Default option. for all scripts (As it was before)
dynamic - Build dynamically. After start support Dynamic Linking Library (DLL) can make separated library for each script. Now don't support
minimal-static - builds commands and spells statically
minimal-dynamic - builds commands and spells dynamically. Now don't support
```
- Also the default value which is provided by the `SCRIPTS` variable is overwriteable through the `SCRIPTS_COMMANDS, SCRIPTS_SPELLS...` variable.
- Each subdirectory contains it's own translation unit now which is responsible for loading it's directory
- If module using deprecated script loader api, you get error message.
```cmake
> Module (mod-ah-bot) using deprecated loader api
```

### How to upgrade
- For most modules, the `CMakeLists.txt' file is no longer needed
- Need change script loader file.
```
1. Rename extension in file to `.cpp`
2. Rename general loading function to `Add(module name with replace all whitespace to '_')Scripts()`.
3. Delete macros `AC_ADD_SCRIPT_LOADER` from `CMakeLists.txt`
```
- Example loader script for modules:
```cpp
/*
 * Copyright (C) 2016+ AzerothCore <www.azerothcore.org>
 */

// From SC
void AddSC_ServerAutoShutdown();

// Add all scripts
void Addmod_server_auto_shutdownScripts()
{
    AddSC_ServerAutoShutdown();
}
```
- List modules support new script loader api:
https://github.com/azerothcore/mod-server-auto-shutdown

## 4.0.0-dev.5 | Commit: [59a3912a3b3bd4dd2d8e2b1c2cdd225b9c4d6244
](https://github.com/azerothcore/azerothcore-wotlk/commit/59a3912a3b3bd4dd2d8e2b1c2cdd225b9c4d6244


### Added
- New cmake option `WITH_STRICT_DATABASE_TYPE_CHECKS` [#5611](https://github.com/azerothcore/azerothcore-wotlk/pull/5611)

### Changed
- Prevent mixing databases with query holders [#5611](https://github.com/azerothcore/azerothcore-wotlk/pull/5611)
- Prevent using prepared statements on wrong database [#5611](https://github.com/azerothcore/azerothcore-wotlk/pull/5611)
- Prevent committing transactions started on a different database [#5611](https://github.com/azerothcore/azerothcore-wotlk/pull/5611)
- Convert async queries to new query callbacks [#5611](https://github.com/azerothcore/azerothcore-wotlk/pull/5611)

### How to upgrade
- `PreparedStatement`
```diff
- PreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_UPD_LOGONPROOF);
+ LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_UPD_LOGONPROOF);
```
- `SQLTransaction`
```diff
- SQLTransaction trans = CharacterDatabase.BeginTransaction();
+ CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
```
## 4.0.0-dev.4 | Commit: [fbad1f3d6c27a5d3eea22483913c67a827ab01be
](https://github.com/azerothcore/azerothcore-wotlk/commit/fbad1f3d6c27a5d3eea22483913c67a827ab01be


### Added
- new hook `OnBeforeSendJoinMessageArenaQueue` and `OnBeforeSendExitMessageArenaQueue`

### Changed
- Rename `CanExitJoinMessageArenaQueue` to `OnBeforeSendExitMessageArenaQueue`
- Rename `CanSendJoinMessageArenaQueue` to `OnBeforeSendJoinMessageArenaQueue`

### How to upgrade
- Just rename all hooks from `CanExitJoinMessageArenaQueue` and `CanSendMessageArenaQueue`, to `OnBeforeSendExitMessageArenaQueue`
- Just rename all hooks from `CanSendJoinMessageArenaQueue` and `OnBeforeSendJoinMessageArenaQueue`

## 4.0.0-dev.3 | Commit: [c35dde6fae732269357b78fb796fba21956b83fc
](https://github.com/azerothcore/azerothcore-wotlk/commit/c35dde6fae732269357b78fb796fba21956b83fc


Changelog for commit "[refactor(Collision): Update some methods to UpperCamelCase](https://github.com/azerothcore/azerothcore-wotlk/commit/b84f9b8a4b334632cb37dcebbb2dd4e087f65610)"

### Changes

```diff
- getPosition
- getBounds
- getBounds2
- getInstanceMapTree
- getModelInstances
- getPosInfo
- getMeshData
- getGroupModels
- getIntersectionTime
- getObjectHitPos
- getAreaInfo
+ GetPosition
+ GetBounds
+ GetBounds2
+ GetInstanceMapTree
+ GetModelInstances
+ GetPosInfo
+ GetMeshData
+ GetGroupModels
+ GetIntersectionTime
+ GetObjectHitPos
+ GetAreaInfo
```

### How to upgrade

If you are using any of those methods, simply rename it by changing the first letter of the method from lowercase to uppercase.

Example: `getAreaInfo` -> `GetAreaInfo`

## 4.0.0-dev.2 | Commit: [3f70d0b80ff483f142ffbebf8960aeb503913a35](https://github.com/azerothcore/azerothcore-wotlk/commit/3f70d0b80ff483f142ffbebf8960aeb503913a35)


### Added
- Created new changelog system.

### How to upgrade

To create a new changelog please follow the instructions on our [wiki page](https://www.azerothcore.org/wiki/how-to-use-changelog)


