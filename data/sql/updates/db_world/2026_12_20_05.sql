-- DB update 2026_12_20_04 -> 2026_12_20_05
-- Spiritual Insight whispers are spoken by Toalu'u the Mystic
DELETE FROM `creature_text` WHERE `CreatureID` IN (26594, 26595);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(26595,0,0,'You\'ve successfully freed your spirit! You can serve as my eyes. Together we\'ll get to the bottom of this.',15,0,100,0,0,0,25811,0,'Toalu\'u the Mystic'),
(26595,1,0,'You\'re coming up on the village now. Keep your eyes peeled.',15,0,100,0,0,0,25813,0,'Toalu\'u the Mystic'),
(26595,2,0,'What\'s happened to the lake bed? Strange power is pouring out of it.',15,0,100,0,0,0,25815,0,'Toalu\'u the Mystic'),
(26595,3,0,'No... no! My people are all dead spirits or deranged!',15,0,100,0,0,0,25817,0,'Toalu\'u the Mystic'),
(26595,4,0,'Elder Mana\'loa, the statue there, sees you. This is a good sign!',15,0,100,0,0,0,25818,0,'Toalu\'u the Mystic'),
(26595,5,0,'Come back, $N. If you\'re out of your body for too long, you run the risk of not being able to return. We have much to discuss.',15,0,100,0,0,0,25819,0,'Toalu\'u the Mystic');

DELETE FROM `creature_text_locale` WHERE `CreatureID` = 26594;
