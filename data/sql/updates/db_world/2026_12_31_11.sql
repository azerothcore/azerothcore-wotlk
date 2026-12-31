-- DB update 2026_12_31_10 -> 2026_12_31_11
--
-- Seven more Dragonblight casters stood still when a cast failed, for example while silenced. SMARTCAST_COMBAT_MOVE
-- (64) on their main spell makes them close to melee when a cast fails and replaces their range and mana movement rows.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (26336, 26705, 27246, 27357, 27678, 27762, 27898);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(26336, 0, 0, 0, 0, 0, 100, 0, 0, 0, 7000, 9000, 0, 0, 11, 51787, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Indu''le Mystic - In Combat - Cast ''Mystical Bolt'''),
(26336, 0, 1, 2, 25, 0, 100, 512, 0, 0, 0, 0, 0, 0, 75, 32423, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Indu''le Mystic - On Reset - Add Aura ''Blue Radiation'''),
(26336, 0, 2, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 11, 39550, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Indu''le Mystic - On Reset - Cast ''Arcane Channeling'''),
(26705, 0, 0, 0, 0, 0, 100, 0, 0, 0, 4000, 5000, 0, 0, 11, 61730, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Snowplain Disciple - In Combat - Cast ''Frostbolt'''),
(26705, 0, 1, 0, 14, 0, 100, 0, 1000, 20, 13000, 16000, 0, 0, 11, 52011, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Snowplain Disciple - Friendly At 1000 Health - Cast ''Renewing Beam'''),
(26705, 0, 2, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Snowplain Disciple - Between 0-15% Health - Flee For Assist (No Repeat)'),
(27246, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20820, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Bishop Street - In Combat - Cast ''Holy Smite'''),
(27246, 0, 1, 0, 0, 0, 100, 0, 12000, 16000, 45000, 55000, 0, 0, 11, 11974, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bishop Street - In Combat - Cast ''Power Word: Shield'''),
(27246, 0, 2, 0, 10, 0, 100, 0, 0, 40, 45000, 55000, 0, 0, 1, 0, 7000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bishop Street - Out of Combat LoS - Say Line 0'),
(27246, 0, 3, 0, 52, 0, 100, 0, 0, 27246, 0, 0, 0, 0, 1, 1, 7000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bishop Street - On Text 0 Over - Say Line 1'),
(27246, 0, 4, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 2, 7000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bishop Street - On Aggro - Say Line 2'),
(27357, 0, 0, 0, 0, 0, 100, 0, 0, 0, 6000, 8500, 0, 0, 11, 50740, 64, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Onslaught Raven Archon - In Combat - Cast ''Raven Flock'''),
(27357, 0, 1, 0, 2, 0, 100, 0, 0, 30, 19000, 23000, 0, 0, 11, 50743, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Onslaught Raven Archon - Between 0-30% Health - Cast ''Unholy Frenzy'''),
(27678, 0, 0, 0, 0, 0, 100, 0, 0, 0, 6000, 8000, 0, 0, 11, 39945, 64, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Shaman - In Combat - Cast ''Chain Lightning'''),
(27678, 0, 1, 0, 0, 0, 100, 0, 2000, 4000, 600000, 600000, 0, 0, 11, 34827, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Shaman - In Combat - Cast ''Water Shield'''),
(27678, 0, 2, 0, 0, 0, 100, 0, 8000, 14000, 11000, 15000, 0, 0, 11, 25025, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Shaman - In Combat - Cast ''Earth Shock'''),
(27678, 0, 3, 0, 0, 0, 100, 0, 8000, 13000, 25000, 31000, 0, 0, 11, 33560, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Shaman - In Combat - Cast ''Magma Flow Totem'''),
(27678, 0, 4, 0, 14, 0, 100, 0, 5000, 40, 15000, 18000, 0, 0, 11, 49309, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Shaman - Friendly At 5000 Health - Cast ''Lesser Healing Wave'''),
(27678, 0, 5, 0, 14, 0, 100, 0, 3000, 40, 12000, 15000, 0, 0, 11, 16367, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Shaman - Friendly At 3000 Health - Cast ''Chain Heal'''),
(27762, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 22414, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'High Shaman Bloodpaw - In Combat - Cast ''Lightning Bolt'''),
(27762, 0, 1, 0, 0, 0, 100, 0, 9000, 12000, 9000, 12000, 0, 0, 11, 22355, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'High Shaman Bloodpaw - In Combat - Cast ''Chain Lightning'''),
(27762, 0, 2, 0, 0, 0, 100, 0, 2000, 5000, 9000, 12000, 0, 0, 11, 19133, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'High Shaman Bloodpaw - In Combat - Cast ''Frost Shock'''),
(27762, 0, 3, 0, 2, 0, 100, 0, 0, 30, 14000, 21000, 0, 0, 11, 28902, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'High Shaman Bloodpaw - Between 0-30% Health - Cast ''Bloodlust'''),
(27898, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4700, 0, 0, 11, 9613, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Infinite Chrono-Magus - In Combat - Cast ''Shadow Bolt'''),
(27898, 0, 1, 0, 0, 0, 100, 0, 8000, 8000, 12000, 14000, 0, 0, 11, 38085, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Infinite Chrono-Magus - In Combat - Cast ''Shadow Blast''');
