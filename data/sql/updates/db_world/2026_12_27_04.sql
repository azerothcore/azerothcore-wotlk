-- DB update 2026_12_27_03 -> 2026_12_27_04
-- The graveyard inside Acherus is used in Acherus only, the zone keeps the one on the ground below it
DELETE FROM `graveyard_zone` WHERE `ID` = 1405 AND `GhostZone` IN (139, 4281);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Faction`, `Comment`) VALUES
(1405, 4281, 0, 'Eastern Plaguelands: Acherus - Acherus: The Ebon Hold');
