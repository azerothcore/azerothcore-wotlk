-- DB update 2026_12_29_05 -> 2026_12_29_06
-- Blood Guard Zar'shi (Orgrimmar) and Knight-Lieutenant Moonstrike (Stormwind) for Arena Seasons 6 and 7, on the same spots as in Season 5
DELETE FROM `creature` WHERE `guid` IN (208452, 208453, 208454, 208455) AND `id` IN (34061, 34062, 34082, 34083);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(208452, 34061, 1, 0, 0, 1, 1, 1, 1670.17, -4199.26, 56.3827, 3.98664, 25, 0, 0, 11828, 0, 0, 0, 0, 0, '', 0, 0, NULL),
(208453, 34082, 0, 0, 0, 1, 1, 1, -8775.85, 423.96, 105.233, 5.73298, 180, 0, 0, 11828, 0, 0, 0, 0, 0, '', 0, 0, NULL),
(208454, 34062, 1, 0, 0, 1, 1, 1, 1670.17, -4199.26, 56.3827, 3.98664, 25, 0, 0, 11828, 0, 0, 0, 0, 0, '', 0, 0, NULL),
(208455, 34083, 0, 0, 0, 1, 1, 1, -8775.85, 423.96, 105.233, 5.73298, 180, 0, 0, 11828, 0, 0, 0, 0, 0, '', 0, 0, NULL);

DELETE FROM `game_event_creature` WHERE `guid` IN (208452, 208453, 208454, 208455) AND `eventEntry` IN (58, 59);
INSERT INTO `game_event_creature` (`eventEntry`, `guid`) VALUES
(58, 208452),
(58, 208453),
(59, 208454),
(59, 208455);
