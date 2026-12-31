-- DB update 2026_12_31_18 -> 2026_12_31_19
-- Death Knight Initiate (28406): talking to it pauses its whole script, not only its movement
DELETE FROM `smart_scripts` WHERE `entryorguid` = 28406 AND `source_type` = 0 AND `id` = 24;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(28406, 0, 24, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 244, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Death Knight Initiate - On Reset - Set Interaction Pause On');
