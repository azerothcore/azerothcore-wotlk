-- DB update 2026_12_22_02 -> 2026_12_23_00
-- Kronk's Grab Bag (32777): one Darkrune or Darkrune Fragment per bag, plus a separate roll for 1 Apexis Shard
DELETE FROM `item_loot_template` WHERE (`Entry` = 32777);
INSERT INTO `item_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(32777, 32569, 0, 87.35, 0, 1, 0, 1, 1, 'Kronk\'s Grab Bag - Apexis Shard'),
(32777, 32643, 0, 24.7, 0, 1, 1, 1, 1, 'Kronk\'s Grab Bag - Darkrune'),
(32777, 33784, 0, 75.3, 0, 1, 1, 1, 1, 'Kronk\'s Grab Bag - Darkrune Fragment');
