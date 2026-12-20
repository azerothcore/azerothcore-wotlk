-- DB update 2026_12_08_01 -> 2026_12_08_02
-- Arena Season 8 (event 60): spawn the Stormwind and Orgrimmar season 8 vendors only in season 8
DELETE FROM `game_event_creature` WHERE `eventEntry` = 60 AND `guid` IN (125689,125691,125693,133917,133919,133920);
INSERT INTO `game_event_creature` (`eventEntry`, `guid`) VALUES
(60, 125689),
(60, 125691),
(60, 125693),
(60, 133917),
(60, 133919),
(60, 133920);
