-- DB update 2026_12_29_00 -> 2026_12_29_01
-- Guard and PvP flagged creature deaths are announced by the core, so these scripts no longer need to send it
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (3502, 4624, 9460, 11190, 15184, 30737));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(3502, 0, 0, 0, 0, 0, 100, 0, 0, 3000, 15000, 20000, 0, 0, 11, 38661, 32, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Ratchet Bruiser - In Combat - Cast Net'),
(4624, 0, 0, 0, 0, 0, 100, 0, 0, 3000, 15000, 20000, 0, 0, 11, 12024, 32, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Booty Bay Bruiser - In Combat - Cast Net'),
(9460, 0, 0, 0, 0, 0, 100, 0, 0, 3000, 15000, 20000, 0, 0, 11, 38661, 32, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Gadgetzan Bruiser - In Combat - Cast Net'),
(11190, 0, 0, 0, 0, 0, 100, 0, 0, 3000, 15000, 20000, 0, 0, 11, 38661, 32, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Everlook Bruiser - In Combat - Cast Net'),
(15184, 0, 0, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Cenarion Hold Infantry - On Aggro - Say Line 0'),
(15184, 0, 2, 0, 0, 0, 100, 0, 3000, 7000, 6000, 12000, 0, 0, 11, 30223, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Cenarion Hold Infantry - In Combat - Cast Cleave'),
(15184, 0, 3, 0, 14, 0, 100, 0, 10000, 10000, 0, 0, 0, 0, 11, 27620, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Cenarion Hold Infantry - Victim Casting - Cast Snap Kick'),
(30737, 0, 1, 0, 0, 0, 100, 0, 0, 0, 2300, 3900, 0, 0, 11, 16100, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Nesingwary Game Warden - In Combat - Cast Shoot'),
(30737, 0, 2, 0, 9, 0, 100, 0, 0, 0, 9000, 13000, 0, 20, 11, 6533, 1, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Nesingwary Game Warden - 0-20 Range - Cast Net'),
(30737, 0, 3, 0, 9, 0, 100, 0, 0, 0, 8000, 10000, 5, 30, 11, 31942, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Nesingwary Game Warden - 5-30 Range - Cast Multi-Shot');

-- No longer used: tower and Halaa captures are sent as defense messages
DELETE FROM `acore_string` WHERE (`entry` BETWEEN 10001 AND 10048) OR (`entry` = 10074);
DELETE FROM `acore_string_locale` WHERE (`entry` BETWEEN 10001 AND 10048) OR (`entry` = 10074);
