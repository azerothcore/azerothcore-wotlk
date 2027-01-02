-- DB update 2026_12_31_20 -> 2026_12_31_21
-- Transport crew RP ported from cmangos/wotlk-db (author Grz3s):
-- The Lady Mehley: https://github.com/cmangos/wotlk-db/commit/7219f3d9b0b7854f230da0ca02f8ea1cbef837d9
-- The Bravery: https://github.com/cmangos/wotlk-db/commit/0b626750446494cd4fdc213aac447fdea0996a1e
-- The Thundercaller / The Cloudkisser / The Zephyr / The Mighty Wind: https://github.com/cmangos/wotlk-db/commit/4922852bd0f93b2e1c6e937b4f2b7b0b739bbeb0
-- The Maiden's Fancy: https://github.com/cmangos/wotlk-db/commit/6b48dda11044d2c2ab4cdbacfa30af0940263a92
-- The Purple Princess: https://github.com/cmangos/wotlk-db/commit/2b58332331b0949e1bf73f79d4594d9e6660d29c
-- The Moonspray: https://github.com/cmangos/wotlk-db/commit/5dcd97593b8b324e55538abe9add4ae2ce9e7c05
--
-- Crew movement, waypoint and transport event scripts are ported in the companion crew movement update.
--
-- EventAI random-action emote events are ported as shared random timed actionlists so the
-- emote 0 branch still resets the looping emote state. Idle emotes are gated on standing.
-- The four shared actionlists use IDs 24834 * 100 + 0 through +3.

SET @ENTRY = 24834;
SET @AL_RESET = @ENTRY * 100;
SET @AL_EMOTE_133 = @AL_RESET + 1;
SET @AL_EMOTE_233 = @AL_RESET + 2;
SET @AL_EMOTE_92 = @AL_RESET + 3;

-- Restore the missing Crewman Gearspinner spawn on The Maiden's Fancy.
DELETE FROM `creature` WHERE `guid` = 142710 AND `id` = 25096;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(142710, 25096, 593, 0, 0, 1, 1, 0, -25.0502, -1.41349, 19.4437, 3.38594, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 0, 0, NULL);

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (24834, 25010, 25071, 25072, 25074, 25096, 25101, 25102, 25103, 25104, 31704, 31705, 31706, 31720, 31723, 31724, 34717, 34719);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (24834, 25010, 25071, 25072, 25074, 25096, 25101, 25102, 25103, 25104, 31704, 31705, 31706, 31720, 31723, 31724, 34717, 34719) AND `source_type` = 0;
DELETE FROM `smart_scripts` WHERE `source_type` = 9 AND `entryorguid` IN (@AL_RESET, @AL_EMOTE_133, @AL_EMOTE_233, @AL_EMOTE_92);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24834, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_RESET, @AL_EMOTE_133, 0, @AL_RESET, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Galley Chief Grace - Out of Combat - Random Emote (133 or reset)'),
(25010, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_RESET, @AL_EMOTE_92, 0, @AL_RESET, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Engineer Brightbuckle - Out of Combat - Random Emote (92 or reset)'),
(25071, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Rusthammer - Out of Combat - Random Emote (133, reset or 233)'),
(25072, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Quickfix - Out of Combat - Random Emote (133, reset or 233)'),
(25074, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Sparkfly - Out of Combat - Random Emote (133, reset or 233)'),
(25096, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 5, 25, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Gearspinner - Out of Combat - Play Emote 25 (EMOTE_ONESHOT_POINT)'),
(25101, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Cutpipe - Out of Combat - Random Emote (133, reset or 233)'),
(25102, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Spinshaft - Out of Combat - Random Emote (133, reset or 233)'),
(25103, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Boltshine - Out of Combat - Random Emote (133, reset or 233)'),
(25104, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_RESET, @AL_EMOTE_133, 0, @AL_RESET, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Navigator Hatch - Out of Combat - Random Emote (133 or reset)'),
(31704, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Spinwheel - Out of Combat - Random Emote (133, reset or 233)'),
(31705, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Coilspan - Out of Combat - Random Emote (133, reset or 233)'),
(31706, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Stembolt - Out of Combat - Random Emote (133, reset or 233)'),
(31720, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Shubbscoop - Out of Combat - Random Emote (133, reset or 233)'),
(31723, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Barrowswizzle - Out of Combat - Random Emote (133, reset or 233)'),
(31724, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Paltertop - Out of Combat - Random Emote (133, reset or 233)'),
(34717, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Pipewrench - Out of Combat - Random Emote (133, reset or 233)'),
(34719, 0, 0, 0, 1, 0, 100, 0, 3000, 15000, 16000, 31000, 0, 0, 87, @AL_EMOTE_133, @AL_RESET, 0, @AL_EMOTE_233, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crewman Grit - Out of Combat - Random Emote (133, reset or 233)'),
(@AL_RESET, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Transport Crew - OOC Random Emote - Reset Emote State'),
(@AL_EMOTE_133, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 17, 133, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Transport Crew - OOC Random Emote - Set Emote State 133'),
(@AL_EMOTE_233, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 17, 233, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Transport Crew - OOC Random Emote - Set Emote State 233'),
(@AL_EMOTE_92, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 92, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Transport Crew - OOC Random Emote - Play Emote 92');

-- Do not play the idle emote while the crew member is sitting, sleeping or kneeling.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceId` = 0 AND `SourceEntry` IN (24834,25010,25071,25072,25074,25096,25101,25102,25103,25104,31704,31705,31706,31720,31723,31724,34717,34719);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, 24834, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 25010, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 25071, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 25072, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 25074, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 25096, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 25101, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 25102, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 25103, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 25104, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 31704, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 31705, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 31706, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 31720, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 31723, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 31724, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 34717, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing'),
(22, 1, 34719, 0, 0, 42, 1, 0, 0, 0, 0, 0, 0, '', 'Transport crew idle emote only while standing');
