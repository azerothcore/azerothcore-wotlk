-- Badlands: pool the Solid Chests (2857, 4149), at most one chest per camp and three in the zone
-- Spawns, pools and respawn time ported from cMaNGOS wotlk-db (Tobschinski):
-- https://github.com/cmangos/wotlk-db/commit/05c2b16766
-- https://github.com/cmangos/wotlk-db/commit/c2edf1e7dd
SET @OGUID := 17157;
SET @POOL := 11660;
SET @MASTER := @POOL + 7;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2857, 4149) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 9;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2857, 0, 1, 1, -6381.3203125, -3413.036865234375, 241.6661834716796875, 3.001946926116943359, 0, 0, 0.997563, 0.0697661, 300, 100, 1), -- Hammertoe's Digsite, rotation from VMaNGOS (cMaNGOS has the one of Camp Wurg)
(@OGUID + 1, 2857, 0, 1, 1, -6324.55126953125, -3111.325439453125, 300.27862548828125, 3.490667104721069335, 0, 0, -0.98480701446533203, 0.173652306199073791, 300, 100, 1), -- Angor Fortress
(@OGUID + 2, 2857, 0, 1, 1, -6321.1953125, -3088.821533203125, 301.112823486328125, 5.654868602752685546, 0, 0, -0.30901622772216796, 0.95105677843093872, 300, 100, 1), -- Angor Fortress
(@OGUID + 3, 2857, 0, 1, 1, -6368.06494140625, -3135.1044921875, 283.889251708984375, 1.466075778007507324, 0, 0, 0.669130325317382812, 0.74314504861831665, 300, 100, 1), -- Angor Fortress
(@OGUID + 4, 2857, 0, 1, 1, -7018.642578125, -3341.542724609375, 241.6666717529296875, 6.195919513702392578, 0, 0, -0.04361915588378906, 0.999048233032226562, 300, 100, 1), -- Agmond's End
(@OGUID + 5, 2857, 0, 1, 1, -6823.494140625, -2813.374267578125, 242.6319122314453125, 2.844882726669311523, 0, 0, 0.989015579223632812, 0.147811368107795715, 300, 100, 1), -- Camp Wurg
(@OGUID + 6, 2857, 0, 1, 1, -7055.18115234375, -3638.6826171875, 241.6666717529296875, 1.291541695594787597, 0, 0, 0.60181427001953125, 0.798636078834533691, 300, 100, 1), -- Camp Boff
(@OGUID + 7, 4149, 0, 1, 1, -7311.2431640625, -2277.51806640625, 245.9141387939453125, 0.558503925800323486, 0, 0, 0.275636672973632812, 0.961261868476867675, 300, 100, 1), -- Dustbelch Grotto
(@OGUID + 8, 4149, 0, 1, 1, -7483.7099609375, -2268.1962890625, 233.71612548828125, 0.069811686873435974, 0, 0, 0.034898757934570312, 0.999390840530395507, 300, 100, 1), -- Dustbelch Grotto
(@OGUID + 9, 4149, 0, 1, 1, -7387.1875, -2237.20458984375, 233.9271392822265625, 3.857182979583740234, 0, 0, -0.93667125701904296, 0.350209832191467285, 300, 100, 1); -- Dustbelch Grotto

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 300 WHERE `id` IN (2857, 4149) AND `guid` IN (11440, 11479, 11501, 11503);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 7;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Badlands (Hammertoe''s Digsite) - Solid Chest'),
(@POOL + 1, 1, 'Badlands (Angor Fortress) - Solid Chest'),
(@POOL + 2, 1, 'Badlands (Agmond''s End) - Solid Chest'),
(@POOL + 3, 1, 'Badlands (Camp Wurg) - Solid Chest'),
(@POOL + 4, 1, 'Badlands (Camp Boff) - Solid Chest'),
(@POOL + 5, 1, 'Badlands (Camp Cagg) - Solid Chest'),
(@POOL + 6, 1, 'Badlands (Dustbelch Grotto) - Solid Chest'),
(@MASTER, 3, 'Badlands - Solid Chest Master Pool');

DELETE FROM `pool_pool` WHERE `pool_id` BETWEEN @POOL + 0 AND @POOL + 6;
INSERT INTO `pool_pool` (`pool_id`, `mother_pool`, `chance`, `description`) VALUES
(@POOL + 0, @MASTER, 0, 'Badlands (Hammertoe''s Digsite) - Solid Chest'),
(@POOL + 1, @MASTER, 0, 'Badlands (Angor Fortress) - Solid Chest'),
(@POOL + 2, @MASTER, 0, 'Badlands (Agmond''s End) - Solid Chest'),
(@POOL + 3, @MASTER, 0, 'Badlands (Camp Wurg) - Solid Chest'),
(@POOL + 4, @MASTER, 0, 'Badlands (Camp Boff) - Solid Chest'),
(@POOL + 5, @MASTER, 0, 'Badlands (Camp Cagg) - Solid Chest'),
(@POOL + 6, @MASTER, 0, 'Badlands (Dustbelch Grotto) - Solid Chest');

DELETE FROM `pool_gameobject` WHERE `guid` IN (11440, 11479, 11501, 11503) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 9;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(@OGUID + 0, @POOL + 0, 0, 'Badlands (Hammertoe''s Digsite) - Solid Chest (2857)'),
(11440, @POOL + 0, 0, 'Badlands (Hammertoe''s Digsite) - Solid Chest (2857)'),
(@OGUID + 1, @POOL + 1, 0, 'Badlands (Angor Fortress) - Solid Chest (2857)'),
(@OGUID + 2, @POOL + 1, 0, 'Badlands (Angor Fortress) - Solid Chest (2857)'),
(@OGUID + 3, @POOL + 1, 0, 'Badlands (Angor Fortress) - Solid Chest (2857)'),
(11501, @POOL + 1, 0, 'Badlands (Angor Fortress) - Solid Chest (2857)'),
(@OGUID + 4, @POOL + 2, 0, 'Badlands (Agmond''s End) - Solid Chest (2857)'),
(@OGUID + 5, @POOL + 3, 0, 'Badlands (Camp Wurg) - Solid Chest (2857)'),
(@OGUID + 6, @POOL + 4, 0, 'Badlands (Camp Boff) - Solid Chest (2857)'),
(11503, @POOL + 5, 0, 'Badlands (Camp Cagg) - Solid Chest (2857)'),
(11479, @POOL + 6, 0, 'Badlands (Dustbelch Grotto) - Solid Chest (4149)'),
(@OGUID + 7, @POOL + 6, 0, 'Badlands (Dustbelch Grotto) - Solid Chest (4149)'),
(@OGUID + 8, @POOL + 6, 0, 'Badlands (Dustbelch Grotto) - Solid Chest (4149)'),
(@OGUID + 9, @POOL + 6, 0, 'Badlands (Dustbelch Grotto) - Solid Chest (4149)');
