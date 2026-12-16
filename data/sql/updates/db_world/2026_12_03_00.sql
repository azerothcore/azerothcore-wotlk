-- DB update 2026_12_02_00 -> 2026_12_03_00
-- Again Into the Great Ossuary (Shaman): moved from Lord Grayson Shadowbreaker to Sagorne Creststrider
DELETE FROM `creature_queststarter` WHERE `quest` = 7669 AND `id` IN (928, 13417);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(13417, 7669);

DELETE FROM `creature_questender` WHERE `quest` = 7669 AND `id` IN (928, 13417);
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(13417, 7669);

-- Requires The Darkreaver Menace (Horde Shaman), repeatable
UPDATE `quest_template_addon` SET `PrevQuestID` = 8258, `SpecialFlags` = `SpecialFlags` | 1 WHERE `ID` = 7669;

DELETE FROM `quest_offer_reward` WHERE `ID` = 7669;
INSERT INTO `quest_offer_reward` (`ID`, `RewardText`, `VerifiedBuild`) VALUES
(7669, 'Are you headed back into the Scholomance, $N? You\'ve already paid such a great price for the use of the Divination Scryer - perhaps you\'d like to take another one with you. With it, you\'d be able to face the perils of the Great Ossuary once more.$b$bBy all means, have it. You\'ve certainly earned it.', 0);
