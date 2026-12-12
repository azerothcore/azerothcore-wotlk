-- DB update 2026_12_12_01 -> 2026_12_12_02
-- The Rescue (498): Drull and Tog'thar say their lines when freed (ported from TrinityCore de592697c1)

-- Locked ball and chain
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN (1721, 1722);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (1721, 1722) AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(1721, 1, 0, 0, 71, 0, 100, 0, 312, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 19, 2239, 10, 0, 0, 0, 0, 0, 0, 'Locked ball and chain - On Event 312 Inform - Do Action 1 on Closest Creature \'Drull\''),
(1722, 1, 0, 0, 71, 0, 100, 0, 313, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 19, 2238, 10, 0, 0, 0, 0, 0, 0, 'Locked ball and chain - On Event 313 Inform - Do Action 1 on Closest Creature \'Tog\'thar\'');

-- Tog'thar, Drull
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (2238, 2239);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2238, 2239) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2238, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 223800, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tog\'thar - On Action 1 Done - Run Script'),
(2239, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 223900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Drull - On Action 1 Done - Run Script');

-- Actionlists
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (223800, 223900) AND `source_type` = 9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(223800, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tog\'thar - Actionlist - Say Line 0'),
(223800, 9, 1, 0, 0, 0, 100, 0, 4000, 4000, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Tog\'thar - Actionlist - Say Line 1'),
(223900, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Drull - Actionlist - Say Line 0'),
(223900, 9, 1, 0, 0, 0, 100, 0, 6000, 6000, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Drull - Actionlist - Say Line 1');
