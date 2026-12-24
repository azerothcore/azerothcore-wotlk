-- DB update 2026_12_24_00 -> 2026_12_24_01
--
UPDATE `game_event` SET `holidayStage` = 1 WHERE `eventEntry` = 72;
