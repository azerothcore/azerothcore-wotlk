-- DB update 2026_12_18_06 -> 2026_12_18_07
--
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 20232;

DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 20232);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(20232, 0, 0, 0, 20, 0, 100, 0, 10344, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Wing Commander Gryphongar - On Quest ''Wing Commander Gryphongar'' Finished - Say Line 0');
