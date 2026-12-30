-- DB update 2026_12_30_07 -> 2026_12_30_08
-- started by the Concert Controller, on respawn the band would show up without music
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (23830, 23845, 23852, 23853, 23854, 23855);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23830, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2383000, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC FX Controller - On Action 1 Done - Run Script'),
(23845, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2384500, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Bergrisst Controller - On Action 1 Done - Run Script'),
(23852, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2385200, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Mai\'Kyl Controller - On Action 1 Done - Run Script'),
(23853, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2385300, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Samuro Controller - On Action 1 Done - Run Script'),
(23854, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2385400, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Sig Controller - On Action 1 Done - Run Script'),
(23855, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2385500, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Chief Thunder-Skins Controller - On Action 1 Done - Run Script');

DELETE FROM `smart_scripts` WHERE `source_type` = 9 AND `entryorguid` = 2385000;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2385000, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 50, 186312, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Concert Controller - Actionlist - Summon Gameobject \'L70ETC Music Doodad\''),
(2385000, 9, 1, 0, 0, 0, 100, 0, 10, 10, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 11, 23830, 21, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Concert Controller - Actionlist - Do Action ID 1'),
(2385000, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 11, 23853, 21, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Concert Controller - Actionlist - Do Action ID 1'),
(2385000, 9, 3, 0, 0, 0, 100, 0, 3221, 3221, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 11, 23852, 21, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Concert Controller - Actionlist - Do Action ID 1'),
(2385000, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 11, 23854, 21, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Concert Controller - Actionlist - Do Action ID 1'),
(2385000, 9, 5, 0, 0, 0, 100, 0, 11343, 11343, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 11, 23855, 21, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Concert Controller - Actionlist - Do Action ID 1'),
(2385000, 9, 6, 0, 0, 0, 100, 0, 3241, 3241, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 11, 23845, 21, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Concert Controller - Actionlist - Do Action ID 1'),
(2385000, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 11, 28206, 10, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Concert Controller - Actionlist - Despawn Instant'),
(2385000, 9, 8, 0, 0, 0, 100, 0, 253803, 253803, 0, 0, 0, 0, 70, 0, 0, 0, 0, 0, 0, 10, 12563, 28206, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Concert Controller - Actionlist - Respawn Closest Creature \'[DND] L70ETC Drums\''),
(2385000, 9, 9, 0, 0, 0, 100, 0, 2000, 2000, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 15, 186312, 10, 0, 0, 0, 0, 0, 0, '[DNT] L70ETC Concert Controller - Actionlist - Despawn Instant');

-- the concert script respawns the Grim Guzzler drums, only works while they stay in memory
DELETE FROM `spawn_group` WHERE `spawnType` = 0 AND `spawnId` = 12563;
INSERT INTO `spawn_group` (`groupId`, `spawnType`, `spawnId`) VALUES
(1, 0, 12563);

-- Saul walks about 8 minutes before the show starts on the hour
UPDATE `game_event` SET `start_time` = '2008-01-02 01:52:00' WHERE `eventEntry` = 82;
-- daily at 8 PM
UPDATE `game_event` SET `start_time` = '2008-01-02 20:00:00' WHERE `eventEntry` = 81;
