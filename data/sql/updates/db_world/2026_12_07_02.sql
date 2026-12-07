-- DB update 2026_12_07_01 -> 2026_12_07_02
--
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 3984);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(3984, 0, 0, 0, 21, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Reached Home - Set Event Phase 1'),
(3984, 0, 1, 0, 11, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Respawn - Set Event Phase 1'),
(3984, 0, 2, 0, 1, 1, 100, 0, 60000, 180000, 180000, 180000, 0, 0, 1, 0, 3000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Out of Combat - Say Line 0 (Phase 1)'),
(3984, 0, 3, 0, 52, 1, 100, 0, 0, 3984, 0, 0, 0, 0, 1, 0, 3000, 0, 0, 0, 0, 19, 3985, 6, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Text 0 Over - Say Line 0 (Phase 1)'),
(3984, 0, 4, 0, 52, 1, 100, 0, 0, 3985, 0, 0, 0, 0, 1, 1, 3000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Text 0 Over - Say Line 1 (Phase 1)'),
(3984, 0, 5, 0, 52, 1, 100, 0, 1, 3984, 0, 0, 0, 0, 1, 1, 3000, 0, 0, 0, 0, 19, 3985, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Text 1 Over - Say Line 1 (Phase 1)'),
(3984, 0, 6, 0, 52, 1, 100, 0, 1, 3985, 0, 0, 0, 0, 1, 2, 3000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Text 1 Over - Say Line 2 (Phase 1)'),
(3984, 0, 7, 0, 52, 1, 100, 512, 2, 0, 0, 0, 0, 0, 53, 1, 3984, 0, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Text 2 Over - Start Waypoint (Phase 1)'),
(3984, 0, 8, 0, 40, 1, 100, 512, 3, 0, 0, 0, 0, 0, 54, 15000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Waypoint 3 Reached - Pause Waypoint (Phase 1)'),
(3984, 0, 9, 0, 40, 1, 100, 0, 3, 0, 0, 0, 0, 0, 1, 3, 3000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Waypoint 3 Reached - Say Line 3 (Phase 1)'),
(3984, 0, 10, 0, 56, 0, 100, 0, 3, 0, 0, 0, 0, 0, 1, 4, 2500, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Waypoint Resumed - Say Line 4'),
(3984, 0, 11, 0, 40, 0, 100, 512, 5, 0, 0, 0, 0, 0, 70, 900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Waypoint 5 Reached - Respawn Self'),
(3984, 0, 12, 0, 40, 0, 100, 512, 5, 0, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 1.08982, 'Nancy Vishas - On Waypoint 5 Reached - Set Orientation 1.08982'),
(3984, 0, 13, 0, 2, 1, 100, 1, 1, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Between 1-15% Health - Flee For Assist (Phase 1) (No Repeat)');
