-- Lunar Festival spawns in Moonglade, event 7 already has them
DELETE FROM `creature` WHERE (`id` = 15906) AND (`guid` BETWEEN 420160 AND 420164);
DELETE FROM `game_event_creature` WHERE (`eventEntry` = 72) AND (`guid` BETWEEN 420160 AND 420164);

-- Brewfest table in Ironforge, event 24 already has it
DELETE FROM `gameobject` WHERE (`id` = 180698) AND (`guid` = 420017);
DELETE FROM `game_event_gameobject` WHERE (`eventEntry` = 72) AND (`guid` = 420017);
