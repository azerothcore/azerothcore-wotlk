-- DB update 2027_01_01_06 -> 2027_01_01_07
--
-- Mragesh and Proto-Drake Handler stood still when a cast failed, for example while silenced.
-- SMARTCAST_COMBAT_MOVE (64) on their main spell makes them close to melee when that spell is silenced or interrupted,
-- or when their target is too close for it, and replaces their range, mana, auto attack and sheath rows.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (18286, 24082);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(18286, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 35316, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Mragesh - In Combat - Cast ''Frostbolt'''),
(18286, 0, 1, 0, 9, 0, 100, 0, 0, 0, 20000, 24000, 0, 5, 11, 35317, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Mragesh - Within 0-5 Range - Cast ''Chilled Blood'''),
(24082, 0, 0, 0, 0, 0, 100, 2, 0, 0, 2300, 5000, 0, 0, 11, 54983, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Proto-Drake Handler - In Combat - Cast ''Throw'' (Normal Dungeon)'),
(24082, 0, 1, 0, 0, 0, 100, 4, 0, 0, 2300, 5000, 0, 0, 11, 59696, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Proto-Drake Handler - In Combat - Cast ''Throw'' (Heroic Dungeon)'),
(24082, 0, 2, 0, 0, 0, 100, 2, 2000, 3000, 8000, 9500, 0, 0, 11, 38621, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Proto-Drake Handler - In Combat - Cast ''Debilitating Strike'' (Normal Dungeon)'),
(24082, 0, 3, 0, 0, 0, 100, 4, 2000, 3000, 8000, 9500, 0, 0, 11, 59695, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Proto-Drake Handler - In Combat - Cast ''Debilitating Strike'' (Heroic Dungeon)'),
(24082, 0, 4, 0, 16, 0, 100, 2, 43664, 100, 15000, 21000, 0, 0, 11, 43664, 32, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Proto-Drake Handler - On Friendly Unit Missing Buff ''Unholy Rage'' - Cast ''Unholy Rage'' (Normal Dungeon)'),
(24082, 0, 5, 0, 16, 0, 100, 4, 59694, 100, 15000, 21000, 0, 0, 11, 59694, 32, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Proto-Drake Handler - On Friendly Unit Missing Buff ''Unholy Rage'' - Cast ''Unholy Rage'' (Heroic Dungeon)');
