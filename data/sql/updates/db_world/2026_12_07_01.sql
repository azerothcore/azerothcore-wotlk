-- DB update 2026_12_07_00 -> 2026_12_07_01
-- Torloth the Magnificent (22076): Battle of the Crimson Watch (10781) dialogue
DELETE FROM `creature_text` WHERE `CreatureID` = 22076 AND `GroupID` IN (0, 1, 2);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(22076, 0, 0, 'At your command, my liege...', 12, 0, 100, 0, 0, 0, 19774, 0, 'Torloth the Magnificent - Battle of the Crimson Watch - Kneel'),
(22076, 1, 0, 'As you desire, Lord Illidan.', 12, 0, 100, 0, 0, 0, 19785, 0, 'Torloth the Magnificent - Battle of the Crimson Watch - Answer'),
(22076, 2, 0, 'For Lord Illidan, I would sacrifice even this magnificent physique. On this day, you will fall - another victim of Torloth...', 12, 0, 100, 0, 0, 0, 19788, 0, 'Torloth the Magnificent - Battle of the Crimson Watch - Attack');
