-- DB update 2026_12_08_02 -> 2026_12_08_03
-- Sartharion 10-man (28860) paid one Emblem of Triumph whatever the number of drakes left alive.
-- The script adds loot mode 2, 4 and 8 for the first, second and third drake still up, but only
-- the 25-man loot (31311) links those modes to the per-drake emblem reference (34349).
-- Mirror the 25-man rows so 10-man also pays one extra emblem per drake (4 with three drakes).
DELETE FROM `creature_loot_template` WHERE `Entry` = 28860 AND `Item` IN (6, 7, 8);
INSERT INTO `creature_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(28860, 6, 34349, 100, 0, 2, 0, 1, 1, 'Sartharion - Emblem of Triumph (one drake alive)'),
(28860, 7, 34349, 100, 0, 4, 0, 1, 1, 'Sartharion - Emblem of Triumph (two drakes alive)'),
(28860, 8, 34349, 100, 0, 8, 0, 1, 1, 'Sartharion - Emblem of Triumph (three drakes alive)');
