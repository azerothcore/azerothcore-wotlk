-- DB update 2026_12_27_02 -> 2026_12_27_03
-- Injured Night Elf Priestess: sits up, then falls back into a coma
DELETE FROM `smart_scripts` WHERE `entryorguid` = 17117 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(17117, 0, 0, 0, 38, 0, 100, 512, 1, 1, 0, 0, 0, 0, 90, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Injured Night Elf Priestess - On Data Set 1 1 - Set Flag Standstate Sit Down'),
(17117, 0, 1, 0, 38, 0, 100, 512, 2, 2, 0, 0, 0, 0, 90, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Injured Night Elf Priestess - On Data Set 2 2 - Set Flag Standstate Sleep'),
(17117, 0, 2, 3, 54, 0, 100, 512, 0, 0, 0, 0, 0, 0, 91, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Injured Night Elf Priestess - On Just Summoned - Remove Flag Standstate Sleep'),
(17117, 0, 3, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 17, 10, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Injured Night Elf Priestess - On Just Summoned - Set Emote State 10');

-- R-3D0: lies dead again after the talk
DELETE FROM `smart_scripts` WHERE `entryorguid` = 2169000 AND `source_type` = 9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2169000, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 7, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'R-3D0 - Actionlist - Remove Flag Standstate Dead'),
(2169000, 9, 1, 0, 0, 0, 100, 0, 2000, 2000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'R-3D0 - Actionlist - Say Line 0'),
(2169000, 9, 2, 0, 0, 0, 100, 0, 6000, 6000, 0, 0, 0, 0, 90, 7, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'R-3D0 - Actionlist - Set Flag Standstate Dead');
