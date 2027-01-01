-- DB update 2027_01_01_00 -> 2027_01_01_01
-- New Year's Eve: party and quests run all day
UPDATE `game_event` SET `start_time` = '2026-12-31 06:00:00', `length` = 1440 WHERE `eventEntry` = 6;

-- fireworks only at night, shows play on the full hour from 18:00 to 05:00
DELETE FROM `game_event` WHERE `eventEntry` = 201;
INSERT INTO `game_event` (`eventEntry`, `start_time`, `end_time`, `occurence`, `length`, `holiday`, `holidayStage`, `description`, `world_event`, `announce`) VALUES
(201, '2026-12-31 17:55:00', '2030-12-31 12:00:00', 525600, 695, 0, 0, 'New Year\'s Eve Fireworks', 0, 2);

-- firework show controllers, shared with Fireworks Spectacular (event 72)
DELETE FROM `game_event_gameobject` WHERE (`eventEntry` = 201) AND (`guid` IN (64630, 64634, 64640, 64641, 64645, 64650, 64651, 64660, 64664, 64670));
INSERT INTO `game_event_gameobject` (`eventEntry`, `guid`) VALUES
(201, 64630),
(201, 64634),
(201, 64640),
(201, 64641),
(201, 64645),
(201, 64650),
(201, 64651),
(201, 64660),
(201, 64664),
(201, 64670);
