-- DB update 2026_11_30_01 -> 2026_11_30_02
-- Vectus and Marduk Blackpool turn hostile along with the students when Dawn's Gambit goes off
DELETE FROM `smart_scripts` WHERE (`entryorguid` = 10432) AND (`source_type` = 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(10432, 0, 0, 7, 38, 0, 100, 0, 2, 4, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vectus - On Data Set - Say Line 1'),
(10432, 0, 1, 0, 1, 0, 100, 0, 6000, 20000, 30000, 50000, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vectus - Out of Combat - Say Line 0'),
(10432, 0, 2, 0, 0, 0, 100, 0, 3000, 9000, 7000, 12000, 0, 0, 11, 18399, 0, 0, 0, 0, 0, 5, 20, 0, 0, 0, 0, 0, 0, 0, 'Vectus - In Combat - Cast Flamestrike'),
(10432, 0, 3, 0, 106, 0, 100, 0, 3000, 12000, 11000, 22000, 0, 10, 11, 17277, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vectus - In Combat - Cast Blast Wave'),
(10432, 0, 4, 5, 4, 0, 100, 512, 0, 0, 0, 0, 0, 0, 45, 3, 3, 0, 0, 0, 0, 11, 10475, 100, 1, 0, 0, 0, 0, 0, 'Vectus - On Aggro - Set Data'),
(10432, 0, 5, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 45, 3, 3, 0, 0, 0, 0, 19, 10433, 100, 0, 0, 0, 0, 0, 0, 'Vectus - On Aggro - Set Data'),
(10432, 0, 6, 0, 38, 0, 100, 0, 3, 3, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Vectus - On Data Set - Attack Start'),
(10432, 0, 7, 8, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 2, 21, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vectus - On Data Set - Set Faction Undead, Scourge'),
(10432, 0, 8, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 2, 21, 0, 0, 0, 0, 0, 19, 10433, 100, 0, 0, 0, 0, 0, 0, 'Vectus - On Data Set - Set Faction Undead, Scourge on Marduk Blackpool');
