-- DB update 2026_12_23_06 -> 2026_12_23_07
--
-- Edge of Madness: each boss is up for 14 days in a 56 day cycle, with no gap and no overlap.
-- The first starts are in July and August because no time zone changes its clock between them, so they stay exactly
-- 14 days apart whatever time zone the database session uses.
UPDATE `game_event` SET `start_time` = '2008-07-14 12:00:00', `occurence` = 80640, `length` = 20160 WHERE `eventEntry` = 27;
UPDATE `game_event` SET `start_time` = '2008-07-28 12:00:00', `occurence` = 80640, `length` = 20160 WHERE `eventEntry` = 28;
UPDATE `game_event` SET `start_time` = '2008-08-11 12:00:00', `occurence` = 80640, `length` = 20160 WHERE `eventEntry` = 29;
UPDATE `game_event` SET `start_time` = '2008-08-25 12:00:00', `occurence` = 80640, `length` = 20160 WHERE `eventEntry` = 30;
