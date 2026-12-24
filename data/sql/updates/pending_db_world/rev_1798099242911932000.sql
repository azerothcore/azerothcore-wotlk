--
DELETE FROM `reference_loot_template` WHERE `Entry` = 35037 AND `Item` = 37109;
DELETE FROM `reference_loot_template` WHERE `Entry` = 34170 AND `Item` IN (47229, 47560);
DELETE FROM `reference_loot_template` WHERE `Entry` = 34204 AND `Item` IN (40848, 41848);
DELETE FROM `reference_loot_template` WHERE `Entry` = 34205 AND `Item` = 40811;
DELETE FROM `reference_loot_template` WHERE `Entry` = 34208 AND `Item` = 42027;
DELETE FROM `reference_loot_template` WHERE `Entry` = 34209 AND `Item` IN (39601, 39603, 41079, 41648);
DELETE FROM `reference_loot_template` WHERE `Entry` = 34215 AND `Item` = 40848;
INSERT INTO `reference_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(35037, 37109, 0, 0, 0, 1, 1, 1, 1, 'Discarded Silver Hand Spaulders'),
(34170, 47229, 0, 0, 0, 1, 1, 1, 1, 'Girdle of Arrogant Downfall'),
(34204, 40848, 0, 0, 0, 1, 1, 1, 1, 'Furious Gladiator\'s Dreadplate Legguards'),
(34205, 40811, 0, 0, 0, 1, 1, 1, 1, 'Relentless Gladiator\'s Dreadplate Gauntlets'),
(34208, 42027, 0, 0, 0, 1, 1, 1, 1, 'Deadly Gladiator\'s Pendant of Triumph'),
(34209, 39601, 0, 0, 0, 1, 1, 1, 1, 'Heroes\' Earthshatter Grips'),
(34209, 39603, 0, 0, 0, 1, 1, 1, 1, 'Heroes\' Earthshatter War-Kilt'),
(34209, 41079, 0, 0, 0, 1, 1, 1, 1, 'Hateful Gladiator\'s Linked Armor'),
(34209, 41648, 0, 0, 0, 1, 1, 1, 1, 'Hateful Gladiator\'s Leather Tunic'),
(34215, 40848, 0, 0, 0, 1, 1, 1, 1, 'Furious Gladiator\'s Dreadplate Legguards');

DELETE FROM `creature_loot_template` WHERE `Entry` = 35013 AND `Item` = 2;
DELETE FROM `creature_loot_template` WHERE `Entry` = 21537 AND `Item` IN (21907, 21910);
INSERT INTO `creature_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(35013, 2, 34203, 1, 0, 1, 0, 1, 1, 'Koralon the Flame Watcher - (ReferenceTable)'),
(21537, 21907, 0, 10, 0, 1, 6, 1, 1, 'Pathaleon the Calculator (1) - Pattern: Arcanoweave Robe');

DELETE FROM `npc_vendor` WHERE `entry` = 33553 AND `item` = 46757;
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `VerifiedBuild`) VALUES
(33553, 29, 46757, 0, 0, 2671, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 1 AND `SourceGroup` = 21537 AND `SourceEntry` IN (21907, 21910);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 23 AND `SourceGroup` IN (33553, 33653, 33657) AND `SourceEntry` IN (46749, 46757);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(1, 21537, 21907, 0, 0, 7, 0, 197, 1, 0, 0, 0, 0, '', 'Pattern: Arcanoweave Robe requires Tailoring to drop'),
(23, 33553, 46749, 0, 0, 16, 0, 2, 0, 0, 0, 0, 0, '', 'Only Sell to Orc'),
(23, 33553, 46757, 0, 0, 16, 0, 2, 0, 0, 1, 0, 0, '', 'Only Sell to Non Orc');

UPDATE `creature_loot_template` SET `MinCount` = 1, `MaxCount` = 1 WHERE `Entry` IN (33190, 33692, 33693, 36476, 36494, 36497, 36498, 36502, 36658, 36938, 37613, 37627, 37677, 38112, 38113, 38599, 38603) AND `Item` = 47241 AND `Reference` = 0 AND `GroupId` = 0;
DELETE FROM `creature_loot_template` WHERE `Entry` IN (33288, 33955) AND `Reference` = 34349 AND `LootMode` = 8;

UPDATE `gameobject_loot_template` SET `MinCount` = 2, `MaxCount` = 2 WHERE `Entry` = 26956 AND `Item` = 47241;
UPDATE `gameobject_loot_template` SET `MinCount` = 3, `MaxCount` = 3 WHERE `Entry` IN (26959, 26960) AND `Item` = 47241;
UPDATE `gameobject_loot_template` SET `MinCount` = 4, `MaxCount` = 4 WHERE `Entry` IN (27080, 27081) AND `Item` = 47241;
UPDATE `gameobject_loot_template` SET `MinCount` = 5, `MaxCount` = 5 WHERE `Entry` IN (27078, 27079) AND `Item` = 47241;
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (26950, 27069, 27985, 27993) AND `Item` = 47241;
INSERT INTO `gameobject_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(26950, 47241, 0, 100, 0, 1, 0, 1, 1, 'Rare Cache of Winter - Emblem of Triumph'),
(27069, 47241, 0, 100, 0, 1, 0, 1, 1, 'Rare Cache of Winter - Emblem of Triumph'),
(27985, 47241, 0, 100, 0, 1, 0, 1, 1, 'The Captain\'s Chest - Emblem of Triumph'),
(27993, 47241, 0, 100, 0, 1, 0, 1, 1, 'The Captain\'s Chest - Emblem of Triumph');
