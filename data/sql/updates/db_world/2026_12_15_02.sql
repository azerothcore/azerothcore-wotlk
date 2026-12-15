-- DB update 2026_12_15_01 -> 2026_12_15_02
-- Northrend tier tokens (T7-T10) drop Vanquisher : Protector : Conqueror at 4:3:3, matching the 4/3/3 class split.
-- Wowhead WotLK Classic drop statistics show Vanquisher about 1.29x as often as each other family.
-- Vanquisher rows get an explicit chance; the zero-chance Protector/Conqueror rows share the rest equally.
-- Naxxramas 10: Thaddius, Kel'Thuzad, Loatheb
UPDATE `creature_loot_template` SET `Chance` = 40 WHERE (`Entry`, `Item`) IN ((15928, 40621), (15990, 40618),
    (16011, 40624));
-- Naxxramas 10: Gluth (9-token group)
UPDATE `creature_loot_template` SET `Chance` = 13.3333 WHERE (`Entry`, `Item`) IN ((15932, 40612), (15932, 40621),
    (15932, 40624));
-- Naxxramas 10: Four Horsemen Chest
UPDATE `gameobject_loot_template` SET `Chance` = 40 WHERE (`Entry`, `Item`) IN ((25192, 40612));
-- Sartharion 10/25, Naxxramas 25, Ulduar (T8/T8.5), Trial of the Crusader (T9), Icecrown Citadel (T10)
UPDATE `reference_loot_template` SET `Chance` = 40 WHERE (`Entry`, `Item`) IN ((35087, 40615), (34377, 40630),
    (34382, 40627), (34133, 40633), (34380, 40636), (34381, 40639), (12026, 45646), (12027, 45655), (12028, 45652),
    (12029, 45634), (12030, 45649), (12031, 45643), (12032, 45661), (12033, 45640), (12034, 45637), (12035, 45658),
    (34293, 47559), (34278, 52025), (34279, 52028));
-- Naxxramas 25: Gluth (9-token group)
UPDATE `reference_loot_template` SET `Chance` = 13.3333 WHERE (`Entry`, `Item`) IN ((34383, 40627), (34383, 40636),
    (34383, 40639));
