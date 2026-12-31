-- DB update 2026_12_18_08 -> 2026_12_18_09
-- Stoic Mammoth (30260): add its own drops (mammoth trash, meat, one design) next to the world loot it already has
-- Chances from Wowhead WotLK Classic counts (16,548 kills), not from a sniff
-- The three grey items share one roll (GroupId 1): on most other mammoths their chances add up to about 100
DELETE FROM `creature_loot_template` WHERE `Entry` = 30260 AND `Item` IN (34736, 36806, 39562, 39563, 41818, 43013);
INSERT INTO `creature_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(30260, 34736, 0, 44.8, 0, 1, 0, 1, 1, 'Stoic Mammoth - Chunk o\' Mammoth'),
(30260, 36806, 0, 0.1, 0, 1, 1, 1, 1, 'Stoic Mammoth - Perfectly Rounded Foot'),
(30260, 39562, 0, 70.62, 0, 1, 1, 1, 1, 'Stoic Mammoth - Looped Tusk'),
(30260, 39563, 0, 17.61, 0, 1, 1, 1, 1, 'Stoic Mammoth - Stumpy Foot'),
(30260, 41818, 0, 0.52, 0, 1, 0, 1, 1, 'Stoic Mammoth - Design: Accurate Monarch Topaz'),
(30260, 43013, 0, 13.57, 0, 1, 0, 1, 1, 'Stoic Mammoth - Chilled Meat');

-- The design only drops for Jewelcrafting players, as on the other mammoths that have it (28379, 29402, 30448)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 1 AND `SourceGroup` = 30260 AND `SourceEntry` = 41818;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(1, 30260, 41818, 0, 0, 7, 0, 755, 1, 0, 0, 0, 0, '', 'Stoic Mammoth - Accurate Monarch Topaz requires Jewelcrafting');
