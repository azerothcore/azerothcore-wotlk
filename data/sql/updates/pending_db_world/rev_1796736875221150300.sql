--
UPDATE `creature_text` SET `Text` = 'The Iron Watcher loses its footing under the furious blow.', `BroadcastTextId` = 30970 WHERE `CreatureID` = 30142 AND `GroupID` = 1 AND `ID` = 0;

DELETE FROM `creature_text` WHERE `CreatureID` = 30142 AND `GroupID` = 2;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(30142, 2, 0, 'Creaking echoes off of the nearby structures as the Iron Watcher comes to life.', 16, 0, 100, 0, 0, 0, 30964, 0, 'Fervor of the Frostborn Quest');
