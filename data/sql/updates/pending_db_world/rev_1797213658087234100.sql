-- Scalawag Point (Howling Fjord) from sniffs: the Sister Mercy's crew, brooms and cannons; "Mad" Jonah Sterling
-- and Hozzer; Juniper; the bears, frogs, sheep, pirates, duelists and tavern NPCs around the inn.

-- Sister Mercy (Garvan's Reef ship, transport map 594): crew positions are ship-relative in every capture.
-- 23 Cursed Sea Dogs (AC had 13) and 8 Mutinous Sea Dogs (AC had 9), the same spots and roles in the 3.4.0,
-- 3.4.1 and 3.4.2 captures: 9 on the starboard rail shoot at Sorlof, 6 eat, 6 work (emote state 69), one dances,
-- and one runs a fixed loop over the decks. Below deck, seven stand and one walks the centre line.
DELETE FROM `creature` WHERE `id` IN (24911, 25026) AND `guid` IN (52520, 52521, 52522, 52523, 52524, 52525, 52526, 52527, 52528, 142800, 142801, 142802, 142803, 142804, 142805, 142806, 142807, 142808, 142809, 142810, 142811, 142812, 142814, 142815, 142816, 142817, 142818, 142819, 142820, 142821, 142822);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52520, 24911, 594, 0, 0, 1, 1, 1, -21.546, 1.979, 5.472, 3.122, 120, 0, 0, 1, 0, 2, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, runs the deck (new)
(52521, 24911, 594, 0, 0, 1, 1, 1, 11.27, 3.517, 8.81, 5.445, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, eats (new)
(52522, 24911, 594, 0, 0, 1, 1, 1, 8.747, -2.555, 14.468, 3.368, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, works (new)
(52523, 24911, 594, 0, 0, 1, 1, 1, 11.287, 0.212, 8.81, 1.833, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, eats (new)
(52524, 24911, 594, 0, 0, 1, 1, 1, 9.33, 3.805, 14.456, 4.59, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, works (new)
(52525, 24911, 594, 0, 0, 1, 1, 1, 15.515, -8.44, 8.81, 0.332, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, eats (new)
(52526, 24911, 594, 0, 0, 1, 1, 1, 30.978, 0.39, 13.861, 5.236, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, works (new)
(52527, 24911, 594, 0, 0, 1, 1, 1, 5.907, -8.613, 8.81, 3.473, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, eats (new)
(52528, 24911, 594, 0, 0, 1, 1, 1, 18.73, -7.301, 8.81, 5.306, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, works (new)
(142800, 24911, 594, 0, 0, 1, 1, 1, -3.948, 11.979, 8.58, 1.449, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, shoots at Sorlof (was -3.1, 11.2, 8.6)
(142801, 24911, 594, 0, 0, 1, 1, 1, -3.603, -0.63, 8.809, 0.524, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, works (was -3, -1.4, 8.7)
(142802, 24911, 594, 0, 0, 1, 1, 1, 27.882, 5.102, 19.366, 1.745, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, shoots at Sorlof (was 29.1, 6, 19.5)
(142803, 24911, 594, 0, 0, 1, 1, 1, -12.317, 6.807, 8.809, 3.438, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, works (was -11.9, 6.8, 8.7)
(142804, 24911, 594, 0, 0, 1, 1, 1, 19.165, -9.754, 14.845, 5.009, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, eats (was 19.1, -9.7, 14.8)
(142805, 24911, 594, 0, 0, 1, 1, 1, 5.826, 11.079, 14.178, 1.431, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, shoots at Sorlof (was 5.6, 10.7, 14.1)
(142806, 24911, 594, 0, 0, 1, 1, 1, 5.862, -10.938, 14.175, 4.573, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, dances (was 5.5, -10.9, 14.1)
(142807, 24911, 594, 0, 0, 1, 1, 1, 19.229, 9.61, 14.847, 1.85, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, shoots at Sorlof (was 19.2, 9.7, 14.8)
(142808, 24911, 594, 0, 0, 1, 1, 1, -12.008, 6.715, 20.79, 1.396, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, shoots at Sorlof (was -10.9, 6.4, 20.6)
(142809, 24911, 594, 0, 0, 1, 1, 1, -1.882, 10.843, 8.743, 1.623, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, shoots at Sorlof (was -1.5, 10, 8.7)
(142810, 24911, 594, 0, 0, 1, 1, 1, -19.691, 7.483, 22.073, 1.676, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, shoots at Sorlof (was -15.1, 6.8, 21)
(142811, 24911, 594, 0, 0, 1, 1, 1, 0.878, 11.834, 8.734, 1.292, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, shoots at Sorlof (was 0.6, 10.8, 8.7)
(142812, 24911, 594, 0, 0, 1, 1, 1, -16.678, 7.551, 21.435, 1.501, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Cursed Sea Dog, shoots at Sorlof (was -16.5, 7, 21.4)
(142814, 25026, 594, 0, 0, 1, 1, 1, 1.909, 3.191, 1.479, 1.641, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Mutinous Sea Dog, stands (was 5.5, 5.2, 1.4)
(142815, 25026, 594, 0, 0, 1, 1, 1, 0.84, -3.176, 1.479, 4.485, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Mutinous Sea Dog, stands (was -3.3, -4.9, 1.4)
(142816, 25026, 594, 0, 0, 1, 1, 1, -11.02, 3.578, 1.486, 6.056, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Mutinous Sea Dog, stands (was -2.6, 5.5, 1.4)
(142817, 25026, 594, 0, 0, 1, 1, 1, 10.827, 2.488, 1.479, 1.78, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Mutinous Sea Dog, stands (was 6.5, 0.5, 1.4)
(142818, 25026, 594, 0, 0, 1, 1, 1, 18.268, -2.187, 1.479, 4.765, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Mutinous Sea Dog, stands (was 23.1, -2.7, 1.4)
(142819, 25026, 594, 0, 0, 1, 1, 1, 32.535, -0.112, 1.869, 3.077, 120, 0, 0, 1, 0, 2, 0, 0, 0, '', 50664, 2, NULL), -- Mutinous Sea Dog, walks the lower deck (was 15.3, 6.4, 1.4)
(142820, 25026, 594, 0, 0, 1, 1, 1, 19.711, 2.975, 1.479, 1.484, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Mutinous Sea Dog, stands (was 24.9, 4.1, 1.4)
(142821, 25026, 594, 0, 0, 1, 1, 1, 10.186, -3.972, 1.479, 4.73, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Mutinous Sea Dog, stands (was 14.4, -6.4, 1.4)
(142822, 24911, 594, 0, 0, 1, 1, 1, 4.153, -6.148, 8.81, 5.044, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL); -- Cursed Sea Dog, eats (was Mutinous Sea Dog 5.5, -5.3, 1.4)
-- Every Sea Dog holds its weapon out (sheath state 1 on every create, 3.4.0-3.4.3 and Cata): AC sheathed the
-- Cursed Sea Dogs.
-- Cursed Sea Dog rows keep the large visibility range of the template addon they override.
UPDATE `creature_template_addon` SET `bytes2`=1 WHERE `entry`=24911;
DELETE FROM `creature_addon` WHERE `guid` IN (52520, 52522, 52524, 52526, 52528, 142801, 142803, 142806, 142819);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(52520, 525200, 0, 0, 1, 0, 3, NULL),
(52522, 0, 0, 0, 1, 69, 3, NULL),
(52524, 0, 0, 0, 1, 69, 3, NULL),
(52526, 0, 0, 0, 1, 69, 3, NULL),
(52528, 0, 0, 0, 1, 69, 3, NULL),
(142801, 0, 0, 0, 1, 69, 3, NULL),
(142803, 0, 0, 0, 1, 69, 3, NULL),
(142806, 0, 0, 0, 1, 10, 3, NULL),
(142819, 1428190, 0, 0, 1, 0, 0, NULL);
-- Ship paths in transport coordinates. The runner's loop keeps the points it steers through (stairs and the
-- mast), since waypoint moves on a transport are straight lines; the walker paces the lower deck at walk speed,
-- ~1.5 s at each end.
DELETE FROM `waypoint_data` WHERE `id` IN (525200, 1428190);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(525200, 1, -14.357, 1.95, 8.849, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 2, -10.857, 1.7, 8.849, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 3, -4.857, -3.55, 8.849, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 4, -3.667, -5.08, 8.727, NULL, 0, 500, 0, 1, 0, 100, 0),
(525200, 5, 1.894, -4.467, 14.169, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 6, 19.894, -5.217, 14.919, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 7, 23.144, -5.217, 18.669, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 8, 24.455, -5.355, 18.611, NULL, 0, 850, 0, 1, 0, 100, 0),
(525200, 9, 23.185, -5.149, 18.597, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 10, 19.685, -4.899, 15.347, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 11, 2.414, -4.442, 14.084, NULL, 0, 250, 0, 1, 0, 100, 0),
(525200, 12, 1.184, -4.232, 14.028, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 13, -3.316, -4.732, 9.028, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 14, -10.816, 1.768, 9.028, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 15, -14.316, 1.768, 9.028, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 16, -20.066, 2.018, 5.778, NULL, 0, 0, 0, 1, 0, 100, 0),
(525200, 17, -21.546, 1.979, 5.472, NULL, 0, 1100, 0, 1, 0, 100, 0),
(1428190, 1, -4.165, 0.101, 1.396, NULL, 0, 1450, 0, 0, 0, 100, 0),
(1428190, 2, -13.012, 0.55, 1.401, NULL, 0, 0, 0, 0, 0, 100, 0),
(1428190, 3, -4.165, 0.101, 1.396, NULL, 0, 0, 0, 0, 0, 100, 0),
(1428190, 4, 30.74, 0.004, 1.779, NULL, 0, 1450, 0, 0, 0, 100, 0);

-- Cursed Sea Dog SAI by guid: only the 9 shooters shoot (every 2.4-4 s, 80% of 336 gaps), and they yell only
-- when Sorlof falls (all nine at once, with a cheer, then cheers ~2-3.5 s and 3.2 s later: 3.4.0, 3.4.1 and 3.4.2
-- captures). AC yelled after every shot, hit or not. The 6 eaters eat every 4.8-6.5 s.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=25026;
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (24911, -142800, -142802, -142805, -142807, -142808, -142809, -142810, -142811, -142812, -52521, -52523, -52525, -52527, -142804, -142822));
DELETE FROM `smart_scripts` WHERE (`source_type` = 9 AND `entryorguid` = 2491100);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-142800, 0, 0, 0, 60, 0, 100, 0, 2400, 4000, 2400, 4000, 0, 0, 11, 44961, 0, 0, 0, 0, 0, 10, 103278, 24914, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Update - Cast \'Shoot\' on Sorlof'),
(-142800, 0, 1, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2491100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Action 1 Done - Run Script'),
(-142802, 0, 0, 0, 60, 0, 100, 0, 2400, 4000, 2400, 4000, 0, 0, 11, 44961, 0, 0, 0, 0, 0, 10, 103278, 24914, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Update - Cast \'Shoot\' on Sorlof'),
(-142802, 0, 1, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2491100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Action 1 Done - Run Script'),
(-142805, 0, 0, 0, 60, 0, 100, 0, 2400, 4000, 2400, 4000, 0, 0, 11, 44961, 0, 0, 0, 0, 0, 10, 103278, 24914, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Update - Cast \'Shoot\' on Sorlof'),
(-142805, 0, 1, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2491100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Action 1 Done - Run Script'),
(-142807, 0, 0, 0, 60, 0, 100, 0, 2400, 4000, 2400, 4000, 0, 0, 11, 44961, 0, 0, 0, 0, 0, 10, 103278, 24914, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Update - Cast \'Shoot\' on Sorlof'),
(-142807, 0, 1, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2491100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Action 1 Done - Run Script'),
(-142808, 0, 0, 0, 60, 0, 100, 0, 2400, 4000, 2400, 4000, 0, 0, 11, 44961, 0, 0, 0, 0, 0, 10, 103278, 24914, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Update - Cast \'Shoot\' on Sorlof'),
(-142808, 0, 1, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2491100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Action 1 Done - Run Script'),
(-142809, 0, 0, 0, 60, 0, 100, 0, 2400, 4000, 2400, 4000, 0, 0, 11, 44961, 0, 0, 0, 0, 0, 10, 103278, 24914, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Update - Cast \'Shoot\' on Sorlof'),
(-142809, 0, 1, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2491100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Action 1 Done - Run Script'),
(-142810, 0, 0, 0, 60, 0, 100, 0, 2400, 4000, 2400, 4000, 0, 0, 11, 44961, 0, 0, 0, 0, 0, 10, 103278, 24914, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Update - Cast \'Shoot\' on Sorlof'),
(-142810, 0, 1, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2491100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Action 1 Done - Run Script'),
(-142811, 0, 0, 0, 60, 0, 100, 0, 2400, 4000, 2400, 4000, 0, 0, 11, 44961, 0, 0, 0, 0, 0, 10, 103278, 24914, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Update - Cast \'Shoot\' on Sorlof'),
(-142811, 0, 1, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2491100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Action 1 Done - Run Script'),
(-142812, 0, 0, 0, 60, 0, 100, 0, 2400, 4000, 2400, 4000, 0, 0, 11, 44961, 0, 0, 0, 0, 0, 10, 103278, 24914, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Update - Cast \'Shoot\' on Sorlof'),
(-142812, 0, 1, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2491100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - On Action 1 Done - Run Script'),
(-52521, 0, 0, 0, 1, 0, 100, 0, 0, 4800, 4800, 6500, 0, 0, 5, 92, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - Out of Combat - Play Emote \'OneShotEatNoSheathe\''),
(-52523, 0, 0, 0, 1, 0, 100, 0, 0, 4800, 4800, 6500, 0, 0, 5, 92, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - Out of Combat - Play Emote \'OneShotEatNoSheathe\''),
(-52525, 0, 0, 0, 1, 0, 100, 0, 0, 4800, 4800, 6500, 0, 0, 5, 92, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - Out of Combat - Play Emote \'OneShotEatNoSheathe\''),
(-52527, 0, 0, 0, 1, 0, 100, 0, 0, 4800, 4800, 6500, 0, 0, 5, 92, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - Out of Combat - Play Emote \'OneShotEatNoSheathe\''),
(-142804, 0, 0, 0, 1, 0, 100, 0, 0, 4800, 4800, 6500, 0, 0, 5, 92, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - Out of Combat - Play Emote \'OneShotEatNoSheathe\''),
(-142822, 0, 0, 0, 1, 0, 100, 0, 0, 4800, 4800, 6500, 0, 0, 5, 92, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - Out of Combat - Play Emote \'OneShotEatNoSheathe\''),
(2491100, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - Actionlist - Say Line 0'),
(2491100, 9, 1, 0, 0, 0, 100, 0, 2000, 3500, 0, 0, 0, 0, 5, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - Actionlist - Play Emote \'OneShotCheer\''),
(2491100, 9, 2, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 5, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cursed Sea Dog - Actionlist - Play Emote \'OneShotCheer\'');

-- Sister Mercy: three Brooms sweep fixed loops (top, middle and lower deck) and four cannons stand on the port side
-- in every capture (3.4.0, 3.4.1, 3.4.2); AC spawned neither. The lower-deck cannons fire a broadside at Sorlof
-- (see The Big Gun below); the upper-deck one never fires.
DELETE FROM `creature` WHERE `id` IN (17213, 24913) AND `guid` IN (52529, 52530, 52531, 52532, 52533, 52534, 52536);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52529, 17213, 594, 0, 0, 1, 1, 0, 29.675, -1.858, 19.682, 1.5001, 120, 0, 0, 1, 0, 2, 0, 0, 0, '', 50664, 1, NULL), -- Broom, top deck (new)
(52530, 17213, 594, 0, 0, 1, 1, 0, 20.135, 4.453, 14.817, 2.7508, 120, 0, 0, 1, 0, 2, 0, 0, 0, '', 50664, 1, NULL), -- Broom, middle deck (new)
(52531, 17213, 594, 0, 0, 1, 1, 0, 16.595, -2.146, 8.728, 0.8911, 120, 0, 0, 1, 0, 2, 0, 0, 0, '', 50664, 1, NULL), -- Broom, lower deck (new)
(52532, 24913, 594, 0, 0, 1, 1, 0, 19.938, 12.131, 3.79, 4.869, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Sister Mercy Cannon, lower deck (new)
(52533, 24913, 594, 0, 0, 1, 1, 0, 10.381, 11.982, 3.887, 4.677, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Sister Mercy Cannon, lower deck (new)
(52534, 24913, 594, 0, 0, 1, 1, 0, 0.642, 12.693, 3.639, 1.99, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Sister Mercy Cannon, lower deck (new)
(52536, 24913, 594, 0, 0, 1, 1, 0, -14.621, 7.242, 22.003, 1.361, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL); -- Sister Mercy Cannon, upper deck (new)
DELETE FROM `creature_addon` WHERE `guid` IN (52529, 52530, 52531);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(52529, 525290, 0, 0, 1, 0, 0, NULL),
(52530, 525300, 0, 0, 1, 0, 0, NULL),
(52531, 525310, 0, 0, 1, 0, 0, NULL);
-- Broom loops at walk speed, with the stops measured in the captures (0.4-1.5 s); the points they steer through
-- around deck clutter are kept, since waypoint moves are straight lines.
DELETE FROM `waypoint_data` WHERE `id` IN (525290, 525300, 525310);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(525290, 1, 30.022, 3.042, 19.737, NULL, 0, 1250, 0, 0, 0, 100, 0),
(525290, 2, 29.675, -1.858, 19.682, NULL, 0, 1250, 0, 0, 0, 100, 0),
(525300, 1, 18.642, 7.098, 14.849, NULL, 0, 0, 0, 0, 0, 100, 0),
(525300, 2, 12.15, 7.743, 14.381, NULL, 0, 1000, 0, 0, 0, 100, 0),
(525300, 3, 5.221, 8.226, 14.106, NULL, 0, 450, 0, 0, 0, 100, 0),
(525300, 4, 5.215, 6.344, 14.252, NULL, 0, 0, 0, 0, 0, 100, 0),
(525300, 5, 10.709, 4.961, 14.397, NULL, 0, 0, 0, 0, 0, 100, 0),
(525300, 6, 11.392, -3.902, 14.438, NULL, 0, 1300, 0, 0, 0, 100, 0),
(525300, 7, 6.292, -6.025, 14.263, NULL, 0, 0, 0, 0, 0, 100, 0),
(525300, 8, 5.693, -9.148, 14.089, NULL, 0, 1300, 0, 0, 0, 100, 0),
(525300, 9, 10.287, -7.607, 14.57, NULL, 0, 0, 0, 0, 0, 100, 0),
(525300, 10, 15.381, -8.065, 14.551, NULL, 0, 850, 0, 0, 0, 100, 0),
(525300, 11, 19.439, -7.237, 14.912, NULL, 0, 0, 0, 0, 0, 100, 0),
(525300, 12, 18.998, -3.408, 14.773, NULL, 0, 1500, 0, 0, 0, 100, 0),
(525300, 13, 16.816, 0.273, 14.795, NULL, 0, 0, 0, 0, 0, 100, 0),
(525300, 14, 17.816, 1.023, 15.045, NULL, 0, 0, 0, 0, 0, 100, 0),
(525300, 15, 20.135, 4.453, 14.817, NULL, 0, 950, 0, 0, 0, 100, 0),
(525310, 1, 14.846, 1.568, 8.976, NULL, 0, 0, 0, 0, 0, 100, 0),
(525310, 2, 22.597, 5.281, 8.724, NULL, 0, 1250, 0, 0, 0, 100, 0),
(525310, 3, 27.269, 4.473, 8.975, NULL, 0, 0, 0, 0, 0, 100, 0),
(525310, 4, 35.44, 0.165, 8.727, NULL, 0, 900, 0, 0, 0, 100, 0),
(525310, 5, 35.339, 2.358, 8.977, NULL, 0, 0, 0, 0, 0, 100, 0),
(525310, 6, 25.239, 4.551, 8.728, NULL, 0, 1450, 0, 0, 0, 100, 0),
(525310, 7, 21.677, 6.277, 8.977, NULL, 0, 0, 0, 0, 0, 100, 0),
(525310, 8, 8.615, 5.503, 8.726, NULL, 0, 1250, 0, 0, 0, 100, 0),
(525310, 9, 7.612, 5.298, 8.976, NULL, 0, 0, 0, 0, 0, 100, 0),
(525310, 10, 8.108, -7.407, 8.727, NULL, 0, 850, 0, 0, 0, 100, 0),
(525310, 11, 15.172, -6.398, 8.727, NULL, 0, 400, 0, 0, 0, 100, 0),
(525310, 12, 20.883, -5.272, 8.978, NULL, 0, 0, 0, 0, 0, 100, 0),
(525310, 13, 16.595, -2.146, 8.728, NULL, 0, 400, 0, 0, 0, 100, 0);

-- Mutinous Sea Dog 25026: Rip 2-8.5 s into the fight, then every 19-24 s (WotLK Classic, 72 fights). AC had no spells.
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 25026);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25026, 0, 0, 0, 0, 0, 100, 0, 2000, 8500, 19100, 24400, 0, 0, 11, 33912, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Mutinous Sea Dog - In Combat - Cast \'Rip\'');

-- The Big Gun 24992: Sorlof's death (npc_sorlof sets data 1 1) also tells the shooting Sea Dogs to cheer.
-- A player's Big Gun Assault (45013, which hits the gun) also starts a broadside: the three lower-deck cannons fire
-- Cannon Assault at Sorlof fore to aft, 0.4-0.7 s after the shot and then ~1.5 s apart, at most once per ~10 s (the
-- shots 8.9 s after a broadside did not start one, the shot 11.1 s after did; 3.4.0, 3.4.1 and 3.4.2 captures).
-- Retail fires them from the gun's event 16500, which AC does not handle. Like the gun's own shot, the broadside
-- needs Sorlof within 200 yd of the gun.
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 24992);
DELETE FROM `smart_scripts` WHERE (`source_type` = 9 AND `entryorguid` = 2499200);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24992, 0, 0, 1, 38, 0, 100, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Big Gun - On Data Set 1 1 - Say Line 0'),
(24992, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 9, 24911, 0, 100, 0, 0, 0, 0, 0, 'The Big Gun - On Link - Do Action 1 on Cursed Sea Dog'),
(24992, 0, 2, 0, 8, 0, 100, 0, 45013, 0, 10000, 10000, 0, 0, 80, 2499200, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Big Gun - On Spellhit \'Big Gun Assault\' - Run Script (Broadside)'),
(2499200, 9, 0, 0, 0, 0, 100, 0, 400, 700, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 10, 52532, 24913, 0, 0, 0, 0, 0, 0, 'The Big Gun - Actionlist - Do Action 1 on Fore Cannon'),
(2499200, 9, 1, 0, 0, 0, 100, 0, 1450, 1750, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 10, 52533, 24913, 0, 0, 0, 0, 0, 0, 'The Big Gun - Actionlist - Do Action 1 on Middle Cannon'),
(2499200, 9, 2, 0, 0, 0, 100, 0, 1100, 1650, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 10, 52534, 24913, 0, 0, 0, 0, 0, 0, 'The Big Gun - Actionlist - Do Action 1 on Aft Cannon');
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 22) AND (`SourceGroup` = 3) AND (`SourceEntry` = 24992) AND (`SourceId` = 0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 3, 24992, 0, 0, 29, 1, 24914, 200, 0, 0, 0, 0, '', 'The Big Gun - Broadside only with Sorlof within 200 yd');

-- Cursed Sea Dog yells: one row per line, each with the cheer the 3.4.2 capture shows at the yell. The four rows
-- with the eating emote are dropped. Their locale rows go: every line has a BroadcastTextId, which supplies them.
DELETE FROM `creature_text` WHERE `CreatureID` = 24911;
DELETE FROM `creature_text_locale` WHERE `CreatureID` = 24911;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(24911, 0, 0, 'Yo-ho-ho, and a bottle of gnomish spirits!', 14, 0, 100, 4, 0, 0, 24044, 0, 'Cursed Sea Dog'),
(24911, 0, 1, 'Thar she blows!', 14, 0, 100, 4, 0, 0, 24045, 0, 'Cursed Sea Dog'),
(24911, 0, 2, 'Rum and wenches for all!', 14, 0, 100, 4, 0, 0, 24046, 0, 'Cursed Sea Dog'),
(24911, 0, 3, 'Take that, landlubber!', 14, 0, 100, 4, 0, 0, 24047, 0, 'Cursed Sea Dog'),
(24911, 0, 4, 'The booty be ours!', 14, 0, 100, 4, 0, 0, 24048, 0, 'Cursed Sea Dog');

-- The Jig is Up (11471): "Mad" Jonah Sterling and Hozzer, as in the 3.4.1 and 3.4.2 captures (identical moves).
-- At 25% Jonah turns immune, runs to the edge of his platform, yells and jumps down beside his sleeping bear. Hozzer
-- (immune while asleep) wakes, runs to him and feeds on him ~1 s after arriving; Jonah despawns 1.6 s later.
-- Retail puts Hozzer in combat at the feed and has him target Jonah's attacker 0.7-3.2 s later; AC adds threat
-- then, as an attack alone is not combat. Retail respawns the two together (both CO2 within a second in 6
-- captures); AC cannot tie them on a continent (linked_respawn needs an instanceable map), so Hozzer respawns after
-- 60 s to be back before Jonah. AC's jump used no position, and the feed was cast by the player.
-- Jonah stays in combat, passive, until he despawns, as in retail (his combat flag never drops). Not in the
-- captures: Jonah cannot drop below 25% (one big hit used to skip the whole event) or evade once the run starts,
-- and despawns 30 s after his jump if Hozzer never fed on him; Hozzer despawns if he evades. Hozzer's home moves to
-- the feed spot before he goes after the attacker. Known issue: his walk up to a player waiting on the platform
-- outlasts AC's leash timer (~16 s without damage), so he evades and despawns before he gets there; retail varies
-- the leash per entry, AC cannot yet.
UPDATE `creature` SET `position_x`=-30.323, `position_y`=-3441.139, `position_z`=4.729, `orientation`=1.676, `VerifiedBuild`=53622, `CreateObject`=2 WHERE `id`=24742 AND `guid`=111683; -- "Mad" Jonah Sterling (was -31.7, -3443.2)
UPDATE `creature` SET `position_x`=-49.743, `position_y`=-3393.537, `position_z`=-8.1, `orientation`=3.7, `spawntimesecs`=60, `VerifiedBuild`=53622, `CreateObject`=2 WHERE `id`=24547 AND `guid`=117725; -- Hozzer (was -73.8, -3435.6, respawn 300)
UPDATE `creature_template` SET `AIName`='SmartAI', `unit_flags`=`unit_flags`|256, `VerifiedBuild`=53622 WHERE `entry`=24547;
DELETE FROM `creature_addon` WHERE `guid` = 117725;
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(117725, 0, 0, 3, 1, 0, 0, NULL);
DELETE FROM `waypoints` WHERE `entry` = 24742;
DELETE FROM `waypoint_data` WHERE `id` = 1177250;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1177250, 1, -31.824, -3401.093, -14.362, NULL, 0, 0, 0, 1, 0, 100, 0),
(1177250, 2, -30.874, -3411.618, -15.198, NULL, 0, 0, 0, 1, 0, 100, 0),
(1177250, 3, -35.871, -3419.122, -14.271, NULL, 0, 0, 0, 1, 0, 100, 0);
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13) AND (`SourceEntry` = 44458);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 44458, 0, 0, 31, 0, 3, 24742, 0, 0, 0, 0, '', 'Hozzer Feeds - Target "Mad" Jonah Sterling');
DELETE FROM `creature_text` WHERE `CreatureID` IN (24742, 24547);
DELETE FROM `creature_text_locale` WHERE `CreatureID` IN (24742, 24547);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(24742, 0, 0, 'Yarrrrrrr!  Ye\'ll never get me spyglass, bilgesucker!', 14, 0, 100, 0, 0, 0, 23705, 0, '"Mad" Jonah Sterling'),
(24742, 1, 0, 'Is this how you repay your master, you fleabag?  Arrrrrgghh!!', 14, 0, 100, 0, 0, 0, 23851, 0, '"Mad" Jonah Sterling to Hozzer'),
(24547, 0, 0, '%s devours his master\'s body.', 16, 0, 100, 0, 0, 0, 23854, 0, 'Hozzer');
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (24742, 24547));
DELETE FROM `smart_scripts` WHERE (`source_type` = 9 AND `entryorguid` IN (2474200, 2454700, 2454701));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24742, 0, 0, 0, 0, 0, 100, 0, 4800, 9800, 16200, 19400, 0, 0, 11, 50188, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - In Combat - Cast \'Wildly Flailing\''),
(24742, 0, 1, 0, 2, 0, 100, 1, 0, 25, 0, 0, 0, 0, 80, 2474200, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - Between 0-25% Health - Run Script (No Repeat)'),
(24742, 0, 2, 3, 34, 0, 100, 0, 8, 1, 0, 0, 0, 0, 97, 10, 14, 0, 0, 0, 0, 1, 0, 0, 0, 0, -41, -3417.85, -14.921, 0, '"Mad" Jonah Sterling - On Point 1 Reached - Jump To Pos'),
(24742, 0, 3, 7, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 19, 24547, 100, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - On Link - Do Action 1 on Hozzer'),
(24742, 0, 4, 5, 8, 0, 100, 0, 44458, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - On Spellhit \'Hozzer Feeds\' - Say Line 1'),
(24742, 0, 5, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 1600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - On Link - Despawn In 1600 ms'),
(24742, 0, 6, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 42, 0, 25, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - On Reset - Set Invincibility HP 25%'),
(24742, 0, 7, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - On Link - Set Event Phase 1'),
(24742, 0, 8, 0, 60, 1, 100, 0, 30000, 30000, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - On Update (Phase 1) - Despawn If Hozzer Never Fed'),
(2474200, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 256, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - Actionlist - Set Flag Immune To Players'),
(2474200, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - Actionlist - Store Victim'),
(2474200, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 100, 1, 0, 0, 0, 0, 0, 19, 24547, 100, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - Actionlist - Send Stored Victim to Hozzer'),
(2474200, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - Actionlist - Set Reactstate Passive'),
(2474200, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 117, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - Actionlist - Disable Evade'),
(2474200, 9, 5, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - Actionlist - Set Run On'),
(2474200, 9, 6, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, -35.074, -3428.405, 6.319, 0, '"Mad" Jonah Sterling - Actionlist - Move To Platform Edge'),
(2474200, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Mad" Jonah Sterling - Actionlist - Say Line 0'),
(24547, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2454700, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hozzer - On Action 1 Done - Run Script'),
(24547, 0, 1, 0, 109, 0, 100, 0, 0, 1177250, 0, 0, 0, 0, 80, 2454701, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hozzer - On Path 1177250 Finished - Run Script'),
(24547, 0, 2, 0, 0, 0, 100, 0, 9700, 15500, 11300, 17800, 0, 0, 11, 34298, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Hozzer - In Combat - Cast \'Maul\''),
(24547, 0, 3, 0, 0, 0, 100, 0, 21000, 32500, 27500, 27500, 0, 0, 11, 64319, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Hozzer - In Combat - Cast \'Knockback\''),
(24547, 0, 4, 0, 7, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hozzer - On Evade - Despawn'),
(2454700, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hozzer - Actionlist - Remove Stand State Sleep'),
(2454700, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1177250, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hozzer - Actionlist - Start Path 1177250'),
(2454701, 9, 0, 0, 0, 0, 100, 0, 1000, 1000, 0, 0, 0, 0, 11, 44458, 0, 0, 0, 0, 0, 19, 24742, 30, 0, 0, 0, 0, 0, 0, 'Hozzer - Actionlist - Cast \'Hozzer Feeds\''),
(2454701, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 19, 24742, 30, 0, 0, 0, 0, 0, 0, 'Hozzer - Actionlist - Say Line 0'),
(2454701, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 19, 256, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hozzer - Actionlist - Remove Flag Immune To Players'),
(2454701, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 101, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hozzer - Actionlist - Set Home Position'),
(2454701, 9, 4, 0, 0, 0, 100, 0, 700, 3200, 0, 0, 0, 0, 123, 1, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Hozzer - Actionlist - Add Threat to Stored Target'),
(2454701, 9, 5, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Hozzer - Actionlist - Start Attacking Stored Target');

-- Juniper 24956 wanders within ~5 yd of the middle of her pen (bursts of short moves, then a 6-12 s rest; 23
-- WotLK Classic sniffs) instead of walking a 12-node path; AC's spawn point sat ~7 yd east of the pen's middle.
UPDATE `creature` SET `position_x`=108.854, `position_y`=-3704.166, `position_z`=1.148, `orientation`=1.571, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24956 AND `guid`=203125; -- Juniper (was 115.7, -3702.1, path)
DELETE FROM `creature_addon` WHERE `guid` = 203125;
DELETE FROM `waypoint_data` WHERE `id` = 2031250;

-- Rabid Brown Bear 24633: the 17 AC spawns sit 1-16 yd off the sniffed spots (15 CO2 points in WotLK Classic,
-- two movement centres seen in 26-32 captures). Retail wanders them up to 14.5-14.8 yd from the spawn: wander 15.
UPDATE `creature` SET `position_x`=-48.14, `position_y`=-3556.24, `position_z`=37.121, `orientation`=2.2885, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101099; -- Rabid Brown Bear (was -44.8, -3562.9, wander 5)
UPDATE `creature` SET `position_x`=-41.439, `position_y`=-3513.29, `position_z`=32.756, `orientation`=5.7247, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101102; -- Rabid Brown Bear (was -37.8, -3511.6, wander 5)
UPDATE `creature` SET `position_x`=-85.738, `position_y`=-3443.37, `position_z`=33.129, `orientation`=4.5136, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101101; -- Rabid Brown Bear (was -83.5, -3436.8, wander 5)
UPDATE `creature` SET `position_x`=-51.446, `position_y`=-3471.28, `position_z`=34.609, `orientation`=2.3312, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101106; -- Rabid Brown Bear (was -54.8, -3477.8, wander 5)
UPDATE `creature` SET `position_x`=-17.314, `position_y`=-3557.84, `position_z`=34.496, `orientation`=3.9642, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101032; -- Rabid Brown Bear (was -14.9, -3560.6, wander 5)
UPDATE `creature` SET `position_x`=-112.491, `position_y`=-3410.42, `position_z`=42.014, `orientation`=3.5135, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101100; -- Rabid Brown Bear (was -120.9, -3415.1, wander 5)
UPDATE `creature` SET `position_x`=-135.488, `position_y`=-3447.53, `position_z`=37.436, `orientation`=4.7997, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101104; -- Rabid Brown Bear (was -135.9, -3439, wander 5)
UPDATE `creature` SET `position_x`=77.552, `position_y`=-3352.41, `position_z`=1.193, `orientation`=2.7402, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101039; -- Rabid Brown Bear (was 76, -3352.7, wander 5)
UPDATE `creature` SET `position_x`=19.012, `position_y`=-3350.07, `position_z`=8.652, `orientation`=4.1369, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101040; -- Rabid Brown Bear (was 22.7, -3351.6, wander 5)
UPDATE `creature` SET `position_x`=52.744, `position_y`=-3298.5, `position_z`=2.11, `orientation`=5.6447, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101038; -- Rabid Brown Bear (was 45.8, -3296.1, wander 5)
UPDATE `creature` SET `position_x`=46.382, `position_y`=-3487.08, `position_z`=40.373, `orientation`=5.4151, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101042; -- Rabid Brown Bear (was 46.3, -3488, wander 5)
UPDATE `creature` SET `position_x`=24.167, `position_y`=-3458.73, `position_z`=36.954, `orientation`=5.5243, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101041; -- Rabid Brown Bear (was 20.7, -3449.7, wander 5)
UPDATE `creature` SET `position_x`=-8.376, `position_y`=-3531.65, `position_z`=35.847, `orientation`=3.3483, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101098; -- Rabid Brown Bear (was -15.5, -3520.8, wander 5)
UPDATE `creature` SET `position_x`=41.984, `position_y`=-3403.6, `position_z`=29.887, `orientation`=6.2341, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101037; -- Rabid Brown Bear (was 40.9, -3398.2, wander 5)
UPDATE `creature` SET `position_x`=-188.921, `position_y`=-3425.34, `position_z`=23.334, `orientation`=4.6426, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24633 AND `guid`=101105; -- Rabid Brown Bear (was -187.6, -3415.5, wander 5)
UPDATE `creature` SET `position_x`=73.116, `position_y`=-3479.553, `position_z`=44.289, `orientation`=4.2246, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24633 AND `guid`=101036; -- Rabid Brown Bear (was 60.8, -3479.7, wander 5)
UPDATE `creature` SET `position_x`=-145.154, `position_y`=-3386.759, `position_z`=28.821, `orientation`=2.5689, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24633 AND `guid`=101103; -- Rabid Brown Bear (was -147.5, -3386.6, wander 5)

-- Scalawag Frog 26503: moved onto their CO2 points (0.7-3.6 yd), plus the second frog of the pair at -132,-3570
-- (two alive at once in 15 of 30 captures; AC had one). Wander 5 stays: retail tops out at exactly 5.0 yd.
UPDATE `creature` SET `position_x`=-132.186, `position_y`=-3566.47, `position_z`=3.554, `orientation`=3.3066, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=26503 AND `guid`=108085; -- Scalawag Frog (was -131.4, -3563.7)
UPDATE `creature` SET `position_x`=-110.533, `position_y`=-3509.11, `position_z`=4.49, `orientation`=4.1129, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=26503 AND `guid`=108052; -- Scalawag Frog (was -110.8, -3507.7)
UPDATE `creature` SET `position_x`=-182.248, `position_y`=-3545.21, `position_z`=2.947, `orientation`=3.4662, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=26503 AND `guid`=108056; -- Scalawag Frog (was -181.6, -3544.2)
UPDATE `creature` SET `position_x`=-176.346, `position_y`=-3549.86, `position_z`=2.647, `orientation`=6.1785, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=26503 AND `guid`=108058; -- Scalawag Frog (was -178, -3548.9)
UPDATE `creature` SET `position_x`=-177.761, `position_y`=-3552.81, `position_z`=2.263, `orientation`=4.2188, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=26503 AND `guid`=108082; -- Scalawag Frog (was -177.2, -3552.3)
UPDATE `creature` SET `position_x`=-141.322, `position_y`=-3574.16, `position_z`=2.526, `orientation`=5.9235, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=26503 AND `guid`=108084; -- Scalawag Frog (was -140.6, -3574)
UPDATE `creature` SET `position_x`=-93.686, `position_y`=-3584.16, `position_z`=3.315, `orientation`=1.7158, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=26503 AND `guid`=108077; -- Scalawag Frog (was -92.7, -3580.8)
DELETE FROM `creature` WHERE `id` = 26503 AND `guid` IN (52537);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52537, 26503, 571, 0, 0, 1, 1, 0, -132.555, -3573.06, 3.345, 1.95, 300, 5, 0, 1, 0, 1, 0, 0, 0, '', 54261, 2, NULL); -- Scalawag Frog (new)

-- Sheep 1933: the four in the pen by Jonah's platform never stray more than ~2.4 yd (33 captures): wander 2.5.
UPDATE `creature` SET `wander_distance`=2.5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=1933 AND `guid` IN (108910, 108911, 108912, 108913); -- Sheep (was wander 5)

-- Drunken Northsea Pirate 24642: three of the ten sit in every capture (stand state 6); one of those sat 2 yd from
-- its AC row and was set to wander. None of them moves. Weapons stay out (sheath state 1), as with no addon.
UPDATE `creature` SET `position_x`=-116.977, `position_y`=-3537.176, `position_z`=3.511, `orientation`=3.438, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24642 AND `guid`=102104; -- Drunken Northsea Pirate (was -119, -3537.5, 3.7, wander)
UPDATE `creature` SET `position_x`=-105.965, `position_y`=-3615.558, `position_z`=1.215, `orientation`=2.958, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24642 AND `guid`=102077; -- Drunken Northsea Pirate (was -106.8, -3614.7, 1.3)
UPDATE `creature` SET `position_x`=-139.043, `position_y`=-3613.601, `position_z`=1.122, `orientation`=6.266, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24642 AND `guid`=102076; -- Drunken Northsea Pirate (was -137.8, -3613.9, 1.3)
UPDATE `creature` SET `position_x`=-120.465, `position_y`=-3596.661, `position_z`=2.699, `orientation`=4.049, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24642 AND `guid`=102103; -- Drunken Northsea Pirate (was -120.5, -3596.7, 2.9)
DELETE FROM `creature_addon` WHERE `guid` IN (102104, 102077, 102076);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(102104, 0, 0, 6, 1, 0, 0, NULL),
(102077, 0, 0, 6, 1, 0, 0, NULL),
(102076, 0, 0, 6, 1, 0, 0, NULL);

-- Paths: the Seasoned Buccaneer patrols, Annie Bonn paces, Big Roy swims the sniffed loop. Scoodles' AC path already
-- is the sniffed loop; Scoodles and Big Roy only move to their CO2 points.
UPDATE `creature` SET `position_x`=-244.838, `position_y`=-3570.41, `position_z`=18.357, `orientation`=5.8854, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24714 AND `guid`=108258; -- Seasoned Buccaneer (was -235.4, -3573.4, wander)
UPDATE `creature` SET `position_x`=-86.784, `position_y`=-3534.839, `position_z`=16.002, `orientation`=1.915, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24741 AND `guid`=111428; -- Annie Bonn (was -85.4, -3538.6)
UPDATE `creature` SET `position_x`=-50.87, `position_y`=-3269.06, `position_z`=-3.621, `orientation`=5.9646, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24785 AND `guid`=203496; -- Big Roy (was -25.5, -3303)
UPDATE `creature` SET `position_x`=-358.734, `position_y`=-3745.39, `position_z`=-4.69, `orientation`=0.1794, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24899 AND `guid`=102219; -- "Scoodles" (was -360.5, -3641)
DELETE FROM `creature_addon` WHERE `guid` IN (108258, 111428);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(108258, 1082580, 0, 0, 1, 0, 0, NULL),
(111428, 1114280, 0, 0, 1, 0, 0, NULL);
DELETE FROM `waypoint_data` WHERE `id` IN (1082580, 1114280, 2034960);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1082580, 1, -234.18, -3573.89, 13.351, NULL, 0, 0, 0, 0, 0, 100, 0),
(1082580, 2, -220.421, -3581.27, 13.401, NULL, 0, 1500, 0, 0, 0, 100, 0),
(1082580, 3, -234.18, -3573.89, 13.351, NULL, 0, 0, 0, 0, 0, 100, 0),
(1082580, 4, -240.506, -3571.23, 17.993, NULL, 0, 0, 0, 0, 0, 100, 0),
(1082580, 5, -244.838, -3570.41, 18.357, NULL, 0, 1500, 0, 0, 0, 100, 0),
(1114280, 1, -83.676, -3543.519, 16.002, NULL, 0, 1200, 0, 0, 0, 100, 0),
(1114280, 2, -86.784, -3534.839, 16.002, NULL, 0, 1200, 0, 0, 0, 100, 0),
(2034960, 1, -23.185, -3287.081, -3.201, NULL, 0, 0, 0, 0, 0, 100, 0),
(2034960, 2, -27.876, -3306.276, -3.868, NULL, 0, 0, 0, 0, 0, 100, 0),
(2034960, 3, -41.369, -3311.332, -4.007, NULL, 0, 0, 0, 0, 0, 100, 0),
(2034960, 4, -68.502, -3304.218, -3.784, NULL, 0, 0, 0, 0, 0, 100, 0),
(2034960, 5, -75.773, -3292.346, -3.507, NULL, 0, 0, 0, 0, 0, 100, 0),
(2034960, 6, -69.856, -3276.637, -3.395, NULL, 0, 0, 0, 0, 0, 100, 0),
(2034960, 7, -31.814, -3275.342, -3.395, NULL, 0, 0, 0, 0, 0, 100, 0);

-- Zeh'gehn 24525 dances (emote state 10) in 20 of 21 creates (3.4.0, 3.4.1, 3.4.2), weapon out (sheath state 1).
DELETE FROM `creature_addon` WHERE `guid` = 115139;
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(115139, 0, 0, 0, 1, 10, 0, NULL);
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24525 AND `guid`=115139; -- Zeh'gehn

-- Sister Mercy Cannon 24913: unselectable in every capture (AC: flags 0, a hostile target on deck). On the gun's
-- signal it fires Cannon Assault, which picks Sorlof by condition like the gun's own 45008.
UPDATE `creature_template` SET `AIName`='SmartAI', `unit_flags`=33555200, `VerifiedBuild`=50664 WHERE `entry`=24913;
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 24913);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24913, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 44939, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sister Mercy Cannon - On Action 1 Done - Cast \'Cannon Assault\'');
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13) AND (`SourceEntry` = 44939);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 44939, 0, 0, 31, 0, 3, 24914, 0, 0, 0, 0, '', 'Cannon Assault - Target Sorlof');

-- Rabid Brown Bear 24633: Maul 2.9-9.8 s into the fight, then every 1.6-11.4 s (212 fights). AC had no spells.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=24633;
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 24633);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24633, 0, 0, 0, 0, 0, 100, 0, 2900, 9800, 1600, 11400, 0, 0, 11, 34298, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Rabid Brown Bear - In Combat - Cast \'Maul\'');

-- "Scoodles" 24899: Powerful Bite and Flipper Thwack (18 fights). AC had no spells.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=24899;
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 24899);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24899, 0, 0, 0, 0, 0, 100, 0, 3200, 8000, 10900, 16200, 0, 0, 11, 48287, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, '"Scoodles" - In Combat - Cast \'Powerful Bite\''),
(24899, 0, 1, 0, 0, 0, 100, 0, 4800, 8100, 8100, 12900, 0, 0, 11, 50169, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, '"Scoodles" - In Combat - Cast \'Flipper Thwack\'');

-- "Crowleg" Dan 24713: Thrash Kick 3.2-4.9 s into the fight, then every 6.5-9.7 s, and he flees in fear (emote in
-- 9 captures). The flee health is not in the captures: 15%.
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 24713);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24713, 0, 0, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 82, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Crowleg" Dan - On Reset - Add Npc Flags Gossip'),
(24713, 0, 1, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 2, 1888, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Crowleg" Dan - On Reset - Set Faction 1888'),
(24713, 0, 2, 0, 62, 0, 100, 0, 9335, 0, 0, 0, 0, 0, 80, 2471300, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Crowleg" Dan - On Gossip Option Selected - Run Script'),
(24713, 0, 3, 0, 0, 0, 100, 0, 3200, 4900, 6500, 9700, 0, 0, 11, 50311, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, '"Crowleg" Dan - In Combat - Cast \'Thrash Kick\''),
(24713, 0, 4, 0, 2, 0, 100, 1, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Crowleg" Dan - Between 0-15% Health - Flee For Assist (No Repeat)');

-- "Silvermoon" Harry 24539: Scorch opens the fight and repeats every 1.6-4.9 s (20 fights); AC waited 2.5-4 s and
-- repeated every 4-5 s. The rest of his block is unchanged.
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 24539);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24539, 0, 0, 0, 0, 0, 100, 0, 3000, 6000, 15000, 22000, 0, 0, 11, 15091, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '\'Silvermoon\' Harry - In Combat - Cast \'Blast Wave\''),
(24539, 0, 1, 0, 0, 0, 100, 0, 0, 0, 1600, 4900, 0, 0, 11, 50183, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, '\'Silvermoon\' Harry - In Combat - Cast \'Scorch\''),
(24539, 0, 2, 0, 62, 0, 100, 0, 9010, 0, 0, 0, 0, 0, 80, 2453900, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Silvermoon" Harry - On Gossip Option "Taruk sent me to collect" Selected - Run Script: Attack'),
(24539, 0, 3, 4, 62, 0, 100, 0, 9011, 0, 0, 0, 0, 0, 56, 34115, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '"Silvermoon" Harry - On Gossip Option "Pay up, Harry!" Selected - Add Item \'"Silvermoon" Harry\'s Debt\' 1 Time'),
(24539, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '"Silvermoon" Harry - On Gossip Option 0 Selected - Close Gossip'),
(24539, 0, 5, 0, 2, 0, 100, 0, 0, 50, 30000, 30000, 0, 0, 80, 2453901, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Silvermoon" Harry - Between 0-50% Health - Run Script: Give Up Fight'),
(24539, 0, 7, 0, 32, 0, 100, 0, 0, 1000000, 15000, 15000, 0, 0, 42, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Silvermoon" Harry - On Damaged by Condition: Player in Quest - Set Invincibility'),
(24539, 0, 8, 0, 32, 0, 100, 0, 0, 1000000, 15000, 15000, 0, 0, 42, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Silvermoon" Harry - On Damaged by Condition: Player NOT in Quest - Remove Invincibility'),
(24539, 0, 9, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 240, 9010, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Silvermoon" Harry - Actionlist - Reset GossipMenuID to 9010'),
(24539, 0, 10, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 2, 1888, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '"Silvermoon" Harry - Actionlist - Reset Faction');

-- Northsea Duelist 24628 and Gautter 24629 spar in every capture (31 and 32): each strikes the other with a cosmetic
-- attack (0 damage) every 3.2-4.9 s (2,000+ gaps each) and throws a rude gesture on about one strike in nine.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (24628, 24629);
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (24628, 24629));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24628, 0, 0, 0, 1, 0, 100, 0, 1600, 4900, 3200, 4900, 0, 0, 11, 44079, 0, 0, 0, 0, 0, 19, 24629, 5, 0, 0, 0, 0, 0, 0, 'Northsea Duelist - Out of Combat - Cast \'Cosmetic - Combat Special Attack 1H\' on Gautter'),
(24628, 0, 1, 0, 1, 0, 11, 0, 3200, 4900, 3200, 4900, 0, 0, 5, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Northsea Duelist - Out of Combat - Play Emote \'OneShotRude\''),
(24629, 0, 0, 0, 1, 0, 100, 0, 1600, 4900, 3200, 4900, 0, 0, 11, 44079, 0, 0, 0, 0, 0, 19, 24628, 5, 0, 0, 0, 0, 0, 0, 'Gautter - Out of Combat - Cast \'Cosmetic - Combat Special Attack 1H\' on Northsea Duelist'),
(24629, 0, 1, 0, 1, 0, 11, 0, 3200, 4900, 3200, 4900, 0, 0, 5, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Gautter - Out of Combat - Play Emote \'OneShotRude\'');
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24628 AND `guid`=100752; -- Northsea Duelist
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24629 AND `guid`=100751; -- Gautter

-- Drunken Northsea Pirate 24642: every pirate plays one gesture exactly every 11.3-11.4 s (1,375 gaps in the 3.4.0,
-- 3.4.1 and 3.4.2 captures): Question, Laugh and Shout about equally (447, 444, 411) and Talk about half as often
-- (205). Every line heard (43) came with the Talk gesture. AC said a line every 45-90 s and repeated each line once
-- per emote; group 0 is now one row per line, with Talk. Groups 1 and 2 (the Swabbin' Soap reactions) are unchanged.
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 24642);
DELETE FROM `smart_scripts` WHERE (`source_type` = 9 AND `entryorguid` IN (2464200, 2464201, 2464202, 2464203, 2464204, 2464205, 2464206));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24642, 0, 0, 0, 1, 0, 100, 0, 0, 11300, 11300, 11400, 0, 0, 88, 2464200, 2464206, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Drunken Northsea Pirate - Out of Combat - Run Random Script'),
(2464200, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 6, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Drunken Northsea Pirate - Actionlist - Play Emote \'OneShotQuestion\''),
(2464201, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 6, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Drunken Northsea Pirate - Actionlist - Play Emote \'OneShotQuestion\''),
(2464202, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Drunken Northsea Pirate - Actionlist - Play Emote \'OneShotLaughNoSheathe\''),
(2464203, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Drunken Northsea Pirate - Actionlist - Play Emote \'OneShotLaughNoSheathe\''),
(2464204, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 22, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Drunken Northsea Pirate - Actionlist - Play Emote \'OneShotShout\''),
(2464205, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 22, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Drunken Northsea Pirate - Actionlist - Play Emote \'OneShotShout\''),
(2464206, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Drunken Northsea Pirate - Actionlist - Say Line 0');
DELETE FROM `creature_text` WHERE `CreatureID` = 24642 AND `GroupID` = 0;
DELETE FROM `creature_text_locale` WHERE `CreatureID` = 24642 AND `GroupID` = 0;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(24642, 0, 0, 'Whatcha lookin\' at, ye bilge rat?  Har, har.... just kiddin\' with ye, mate!', 12, 0, 100, 1, 0, 0, 23656, 0, 'Drunken Northsea Pirate'),
(24642, 0, 1, 'Nothin\' finer than enjoying a fine beverage and the company of some fine buckos... hic!', 12, 0, 100, 1, 0, 0, 23657, 0, 'Drunken Northsea Pirate'),
(24642, 0, 2, '"Yaaaaaaaaaarrr... it\'s driving me insane!"  Wait... that\'s not quite how it goes...', 12, 0, 100, 1, 0, 0, 23658, 0, 'Drunken Northsea Pirate'),
(24642, 0, 3, 'Grab a seat and \'ave a drink, mate!  Grab me one while yer at it!', 12, 0, 100, 1, 0, 0, 23659, 0, 'Drunken Northsea Pirate'),
(24642, 0, 4, '...that scurvy dog had two peg legs, a hook for a left hand, two glass eyes and a wooden nose!', 12, 0, 100, 1, 0, 0, 23660, 0, 'Drunken Northsea Pirate'),
(24642, 0, 5, '...so he says "Of course I\'m not seeing double!  I\'ve only got one eye!"', 12, 0, 100, 1, 0, 0, 23665, 0, 'Drunken Northsea Pirate'),
(24642, 0, 6, 'Kiss the gunner\'s daughter?  Why I haven\'t ever met the lass...', 12, 0, 100, 1, 0, 0, 23670, 0, 'Drunken Northsea Pirate'),
(24642, 0, 7, 'I \'eard Terry fenced one of \'em pictures for a thousand gold.  Maybe I can get in some of that artwork dealin\' too!', 12, 0, 100, 1, 0, 0, 23671, 0, 'Drunken Northsea Pirate');

-- Captain Ellis 24910: "Aim for the keester!" is one of his four yells (4 captures); AC had three.
DELETE FROM `creature_text` WHERE `CreatureID` = 24910 AND `GroupID` = 0 AND `ID` = 3;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(24910, 0, 3, 'Aim for the keester!', 14, 0, 100, 0, 0, 0, 24027, 0, 'Captain Ellis');
