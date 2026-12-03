-- DB update 2026_12_03_01 -> 2026_12_03_02
-- Solakar Flamewreath (10264): restore the missing spawn yell.
DELETE FROM `creature_text` WHERE `CreatureID` = 10264 AND `GroupID` = 0 AND `ID` = 0;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(10264, 0, 0, 'I am here!  Now, puny little worms, you will pay for your intrusion!', 14, 0, 100, 0, 0, 0, 5547, 0, 'Solakar Flamewreath - SAY_SUMMON');
