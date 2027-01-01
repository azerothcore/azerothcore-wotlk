-- DB update 2027_01_01_15 -> 2027_01_01_16
-- Adds S7 off piece vendors to creature table, and then adds them to S7 event.
DELETE FROM `creature` WHERE (`guid` IN (208513, 208514, 208515, 208516) AND `id` IN (34037, 34059, 34074, 34077));
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(208513, 34037, 1, 0, 0, 1, 1, 1, 1669.09, -4196.78, 56.3827, 4.10416, 25, 0, 0, 11828, 0, 0, 0, 0, 0, '', 0, 0, NULL),
(208514, 34059, 1, 0, 0, 1, 1, 0, 1673.07, -4201.89, 56.3826, 3.62927, 25, 0, 0, 55888, 0, 0, 0, 0, 0, '', 0, 0, NULL),
(208515, 34074, 0, 0, 0, 1, 1, 1, -8781.18, 419.883, 105.233, 6.18459, 180, 0, 0, 7048, 0, 0, 0, 0, 0, '', 0, 0, NULL),
(208516, 34077, 0, 0, 0, 1, 1, 1, -8773.78, 425.804, 105.233, 4.80621, 180, 0, 0, 11828, 0, 0, 0, 0, 0, '', 0, 0, NULL);

DELETE FROM `game_event_creature` WHERE (`guid` IN (208513, 208514, 208515, 208516) AND `eventEntry` = 59);
INSERT INTO `game_event_creature` (`guid`, `eventEntry`) VALUES
(208513, 59),
(208514, 59),
(208515, 59),
(208516, 59);
