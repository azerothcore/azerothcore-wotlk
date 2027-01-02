-- Add the texts of the scene after "The Key to the Focusing Iris" (13372) and its heroic version (13375)
DELETE FROM `creature_text` WHERE (`CreatureID` = 26917) AND (`GroupID` = 1);
DELETE FROM `creature_text` WHERE (`CreatureID` = 27990) AND (`GroupID` = 9);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(26917, 1, 0, 'It is done. You may now open the focusing iris.', 12, 0, 100, 0, 0, 0, 32911, 0, 'Alexstrasza the Life-Binder - Focusing Iris quests rewarded'),
(27990, 9, 0, '$n, we must speak when the queen is done with you.', 15, 0, 100, 0, 0, 0, 32910, 0, 'Krasus - Focusing Iris quests rewarded');
