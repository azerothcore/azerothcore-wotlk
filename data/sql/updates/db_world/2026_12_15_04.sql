-- DB update 2026_12_15_03 -> 2026_12_15_04
-- Monstrous Kaliri (23051): remove potions, food, Mana Thistle, Golden Draenite and two recipes
-- (as TrinityCore fa2f42b596), keep the Giant Kaliri Wing quest row, add Brilliant Feather and
-- Savage Talon (Wowhead WotLK Classic rates) plus World Loot Level 70
DELETE FROM `creature_loot_template` WHERE `Entry` = 23051 AND `Item` <> 33838;
INSERT INTO `creature_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(23051, 1, 1100070, 0, 0, 1, 5, 1, 1, 'Monstrous Kaliri - World Loot Level 70'),
(23051, 25426, 0, 76.85, 0, 1, 0, 1, 1, 'Monstrous Kaliri - Brilliant Feather'),
(23051, 25428, 0, 19.29, 0, 1, 0, 1, 1, 'Monstrous Kaliri - Savage Talon');
