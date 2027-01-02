-- DB update 2026_12_24_03 -> 2026_12_24_04
--
DELETE FROM `smart_scripts` WHERE (`entryorguid` = 12818) AND (`source_type` = 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(12818,0,0,0,19,0,100,512,6482,0,0,0,0,0,9,0,0,0,0,0,0,14,48166,178147,0,0,0,0,0,0,'Ruul Snowhoof - On Quest \'Freedom to Ruul\' Taken - Activate Gameobject'),
(12818,0,1,0,19,0,100,512,6482,0,0,0,0,0,8,2,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Ruul Snowhoof - On Quest \'Freedom to Ruul\' Taken - Set Reactstate Aggressive'),
(12818,0,2,0,19,0,100,512,6482,0,0,0,0,0,22,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Ruul Snowhoof - On Quest \'Freedom to Ruul\' Taken - Set Event Phase 1'),
(12818,0,3,0,19,0,100,512,6482,0,0,0,0,0,59,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Ruul Snowhoof - On Quest \'Freedom to Ruul\' Taken - Set Run Off'),
(12818,0,4,0,1,1,100,513,100,100,0,0,0,0,53,1,12818,0,6482,10000,2,0,0,0,0,0,0,0,0,0,'Ruul Snowhoof - Out of Combat - Start Waypoint (Phase 1) (No Repeat)'),
(12818,0,5,0,1,1,100,513,3100,3100,0,0,0,0,54,3000,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Ruul Snowhoof - Out of Combat - Pause Waypoint (Phase 1) (No Repeat)'),
(12818,0,6,0,1,1,100,513,3100,3100,0,0,0,0,66,0,0,0,0,0,0,8,0,0,0,0,3339.1,-693.613,162.218,1.14192,'Ruul Snowhoof - Out of Combat - Set Orientation 1.14192 (Phase 1) (No Repeat)'),
(12818,0,7,0,1,1,100,1,3150,3150,0,0,0,0,1,0,1000,0,0,0,0,0,0,0,0,0,0,0,0,0,'Ruul Snowhoof - Out of Combat - Say Line 0 (Phase 1) (No Repeat)'),
(12818,0,8,0,1,1,100,513,5000,5000,0,0,0,0,3,0,29421,0,0,0,0,1,0,0,0,0,0,0,0,0,'Ruul Snowhoof - Out of Combat - Morph To Model 29421 (Phase 1) (No Repeat)'),
(12818,0,9,0,1,1,100,513,5000,5000,0,0,0,0,59,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Ruul Snowhoof - Out of Combat - Set Run On (Phase 1) (No Repeat)'),
(12818,0,10,0,60,1,100,1,50000,50000,0,0,0,0,12,3921,7,60000,1,1,0,18,10,0,0,0,0,0,0,0,'Ruul Snowhoof - On Update - Summon Creature \'Thistlefur Ursa\' (Phase 1) (No Repeat)'),
(12818,0,11,0,60,1,100,1,54000,54000,0,0,0,0,12,3922,7,60000,1,1,0,18,10,0,0,0,0,0,0,0,'Ruul Snowhoof - On Update - Summon Creature \'Thistlefur Totemic\' (Phase 1) (No Repeat)'),
(12818,0,12,0,60,1,100,1,58000,58000,0,0,0,0,12,3926,7,60000,1,1,0,18,10,0,0,0,0,0,0,0,'Ruul Snowhoof - On Update - Summon Creature \'Thistlefur Pathfinder\' (Phase 1) (No Repeat)'),
(12818,0,13,0,60,1,100,1,120000,120000,0,0,0,0,12,3921,7,60000,1,1,0,18,10,0,0,0,0,0,0,0,'Ruul Snowhoof - On Update - Summon Creature \'Thistlefur Ursa\' (Phase 1) (No Repeat)'),
(12818,0,14,0,60,1,100,1,124000,124000,0,0,0,0,12,3922,7,60000,1,1,0,18,10,0,0,0,0,0,0,0,'Ruul Snowhoof - On Update - Summon Creature \'Thistlefur Totemic\' (Phase 1) (No Repeat)'),
(12818,0,15,0,60,1,100,1,128000,128000,0,0,0,0,12,3926,7,60000,1,1,0,18,10,0,0,0,0,0,0,0,'Ruul Snowhoof - On Update - Summon Creature \'Thistlefur Pathfinder\' (Phase 1) (No Repeat)'),
(12818,0,16,17,58,1,100,1,15,0,0,0,0,0,1,1,2000,0,0,0,0,0,0,0,0,0,0,0,0,0,'Ruul Snowhoof - On Waypoint Finished - Say Line 1 (Phase 1) (No Repeat)'),
(12818,0,17,18,61,0,100,512,0,0,0,0,0,0,3,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Ruul Snowhoof - On Waypoint Finished - Demorph (Phase 1) (No Repeat)'),
(12818,0,18,0,61,0,100,512,0,0,0,0,0,0,26,6482,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Ruul Snowhoof - On Waypoint Finished - Quest Complete'),
(12818,0,19,0,11,0,100,512,0,0,0,0,0,0,8,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Ruul Snowhoof - On Respawn - Set Reactstate Passive'),
(12818,0,20,0,19,0,100,512,6482,0,0,0,0,0,2,33,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Ruul Snowhoof - On Quest \'Freedom to Ruul\' Taken - Set Faction 33'),
(12818,0,21,0,58,1,100,1,15,0,0,0,0,0,2,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Ruul Snowhoof - On Waypoint Finished - Set Faction Default (Phase 1) (No Repeat)'),
(12818,0,22,0,25,0,100,512,0,0,0,0,0,0,2,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,'Ruul Snowhoof - On Reset - Set Faction Default');
