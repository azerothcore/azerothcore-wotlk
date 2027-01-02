-- DB update 2026_12_19_00 -> 2026_12_19_01
--
-- Schematic: Spellpower Goggles Xtreme joins the Vanilla Patterns 36-50 tree
DELETE FROM `reference_loot_template` WHERE `Entry` = 1083650 AND `Item` = 10605;
INSERT INTO `reference_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(1083650, 10605, 0, 0, 0, 1, 1, 1, 1, 'Schematic: Spellpower Goggles Xtreme');

-- Old per-creature rows on creatures that already link a World Loot root
DELETE FROM `creature_loot_template` WHERE `Item` = 10605 AND `Reference` = 0 AND `Entry` IN (4290, 4292, 4294, 4295, 4298, 4299, 4300, 4302, 4540, 4850, 4852, 4853, 4855, 4860, 4861, 5277, 5648, 5649, 5650, 7022, 7030, 7078, 7246, 7247, 7269, 7320, 7346, 7347, 7396, 7405, 8311, 8912, 8921, 11790, 11791, 11792, 11793, 12206, 12216, 12218, 12219, 12220, 12221, 13141, 13323, 13599);
