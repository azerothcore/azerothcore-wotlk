-- Winter Veil: Gifts runs from Dec 25 until the Feast of Winter Veil ends, following the holiday's dates
UPDATE `game_event` SET `end_time` = NULL, `holiday` = 141 WHERE `eventEntry` = 52;
