-- DB update 2026_12_29_10 -> 2026_12_30_00
-- The Ashenvale Hunt: Warcaller Gorlach, Bluff Runner Windstrider and Jorn Skyseer's quests lead to Senani Thunderheart's (6383)
UPDATE `quest_template_addon` SET `BreadcrumbForQuestId` = 6383 WHERE `ID` IN (235, 742, 6382);
