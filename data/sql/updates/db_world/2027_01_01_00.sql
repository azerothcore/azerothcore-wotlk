-- DB update 2026_12_31_23 -> 2027_01_01_00
-- Kill credit for a single player and boat docking bells. No quest uses the credit of 13584, so it is only deleted
DELETE FROM `event_scripts` WHERE `id` IN (11424, 11674, 11675, 12650, 13584, 16398, 16522, 16929, 17084, 17364, 19030, 19031, 19032, 19033, 19123, 19124);

DELETE FROM `event_script_names` WHERE `Id` IN (11424, 11674, 11675, 12650, 16398, 16522, 16929, 17084, 17364, 19030, 19031, 19032, 19033, 19123, 19124);
INSERT INTO `event_script_names` (`Id`, `ScriptName`) VALUES
(11424, 'SmartEventTrigger'),
(11674, 'SmartEventTrigger'),
(11675, 'SmartEventTrigger'),
(12650, 'SmartEventTrigger'),
(16398, 'SmartEventTrigger'),
(16522, 'SmartEventTrigger'),
(16929, 'SmartEventTrigger'),
(17084, 'SmartEventTrigger'),
(17364, 'SmartEventTrigger'),
(19030, 'SmartEventTrigger'),
(19031, 'SmartEventTrigger'),
(19032, 'SmartEventTrigger'),
(19033, 'SmartEventTrigger'),
(19123, 'SmartEventTrigger'),
(19124, 'SmartEventTrigger');

DELETE FROM `smart_scripts` WHERE `source_type` = 3 AND `entryorguid` IN (11424, 11674, 11675, 12650, 16398, 16522, 16929, 17084, 17364, 19030, 19031, 19032, 19033, 19123, 19124);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(11424, 3, 0, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 180, 0, 0, 0, 0, 0, 14, 6781, 182164, 0, 0, 0, 0, 0, 0, 'Summon Murloc Cage - On Event 11424 (1s) - Respawn Gameobject \'Murloc Cage\''),
(11424, 3, 1, 0, 87, 0, 100, 0, 3000, 0, 0, 0, 0, 0, 12, 19656, 1, 10000, 0, 0, 2, 8, 0, 0, 0, 0, 1176.53, 8130.83, 20.13, 1.86, 'Summon Murloc Cage - On Event 11424 (3s) - Summon Creature \'Invisible Location Trigger\''),
(11424, 3, 2, 0, 87, 0, 100, 0, 5000, 0, 0, 0, 0, 0, 33, 18152, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Summon Murloc Cage - On Event 11424 (5s) - Quest Credit \'Have You Ever Seen One of These?\' (Only Player)'),
(11674, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 33, 18393, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Plant Kil\'sorrow Banner - On Event 11674 - Quest Credit \'Returning the Favor\' (Only Player)'),
(11675, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 33, 18395, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Making Smoke Signals - On Event 11675 - Quest Credit \'Body of Evidence\' (Only Player)'),
(12650, 3, 0, 0, 87, 0, 100, 0, 15000, 0, 0, 0, 0, 0, 33, 18384, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Place Ceremonial Incense - On Event 12650 (15s) - Quest Credit \'Welcoming the Wolf Spirit\' (Only Player)'),
(16398, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 5495, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Maiden\'s Fancy - On Event 16398 - Play Sound 5495'),
(16522, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 5495, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sister Mercy - On Event 16522 - Play Sound 5495'),
(16929, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 25742, 1, 180000, 0, 0, 2, 8, 0, 0, 0, 0, 3517.29, 4538.78, -12.9837, 4.42876, 'Summon Alluvius - On Event 16929 - Summon Creature \'Alluvius\''),
(16929, 3, 1, 0, 87, 0, 100, 0, 7000, 0, 0, 0, 0, 0, 33, 25742, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Summon Alluvius - On Event 16929 (7s) - Quest Credit \'The Collapse\' (Only Player)'),
(16929, 3, 2, 0, 87, 0, 100, 0, 7000, 0, 0, 0, 0, 0, 12, 25652, 1, 360000, 0, 0, 2, 8, 0, 0, 0, 0, 3507.67, 4509.3, -14.7929, 0.94582, 'Summon Alluvius - On Event 16929 (7s) - Summon Creature \'Nerub\'ar Scarab\''),
(16929, 3, 3, 0, 87, 0, 100, 0, 7000, 0, 0, 0, 0, 0, 12, 25652, 1, 360000, 0, 0, 2, 8, 0, 0, 0, 0, 3505.95, 4506.93, -14.8176, 0.94582, 'Summon Alluvius - On Event 16929 (7s) - Summon Creature \'Nerub\'ar Scarab\''),
(16929, 3, 4, 0, 87, 0, 100, 0, 7000, 0, 0, 0, 0, 0, 12, 25652, 1, 360000, 0, 0, 2, 8, 0, 0, 0, 0, 3505.3, 4506.02, -14.8372, 0.94582, 'Summon Alluvius - On Event 16929 (7s) - Summon Creature \'Nerub\'ar Scarab\''),
(16929, 3, 5, 0, 87, 0, 100, 0, 7000, 0, 0, 0, 0, 0, 12, 25652, 1, 360000, 0, 0, 2, 8, 0, 0, 0, 0, 3504.33, 4504.68, -14.8372, 0.94582, 'Summon Alluvius - On Event 16929 (7s) - Summon Creature \'Nerub\'ar Scarab\''),
(16929, 3, 6, 0, 87, 0, 100, 0, 13000, 0, 0, 0, 0, 0, 12, 25629, 1, 180000, 0, 0, 2, 8, 0, 0, 0, 0, 3454.72, 4511.48, -12.9969, 1.45063, 'Summon Alluvius - On Event 16929 (13s) - Summon Creature \'Lord Kryxix\''),
(17084, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 25794, 1, 180000, 0, 0, 2, 8, 0, 0, 0, 0, 3521.26, 4550.4, -12.8893, 3.95449, 'Summon Shake-n-Quake - On Event 17084 - Summon Creature \'Shake-n-Quake 5000\''),
(17084, 3, 1, 0, 87, 0, 100, 0, 10000, 0, 0, 0, 0, 0, 33, 25794, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Summon Shake-n-Quake - On Event 17084 (10s) - Quest Credit \'Deploy the Shake-n-Quake!\' (Only Player)'),
(17084, 3, 2, 0, 87, 0, 100, 0, 15000, 0, 0, 0, 0, 0, 12, 25629, 1, 180000, 0, 0, 2, 8, 0, 0, 0, 0, 3454.72, 4511.48, -12.9969, 1.45063, 'Summon Shake-n-Quake - On Event 17084 (15s) - Summon Creature \'Lord Kryxix\''),
(17364, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 33, 26105, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Activate Interdimensional Refabricator - On Event 17364 - Quest Credit \'Postponing the Inevitable\' (Only Player)'),
(19030, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 5495, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Bravery - On Event 19030 - Play Sound 5495'),
(19031, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 5495, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Bravery - On Event 19031 - Play Sound 5495'),
(19032, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 5495, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stormwind\'s Pride - On Event 19032 - Play Sound 5495'),
(19033, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 5495, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stormwind\'s Pride - On Event 19033 - Play Sound 5495'),
(19123, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 5495, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Northspear - On Event 19123 - Play Sound 5495'),
(19124, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 5495, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Northspear - On Event 19124 - Play Sound 5495');
