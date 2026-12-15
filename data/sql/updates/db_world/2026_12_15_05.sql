-- DB update 2026_12_15_04 -> 2026_12_15_05
-- Ossirian the Unscarred: one Qiraji token per kill (hilts 40%, rings 10%) and one item from each of two lists.
-- Token chances and item lists from cMaNGOS classic-db. 21457 Bracers of Brutality is kept in the first list so it
-- keeps a loot source (no cMaNGOS drop).
DELETE FROM `creature_loot_template` WHERE `Entry` = 15339 AND `Item` IN (20884, 20886, 20888, 20890, 34025, 21452,
21453, 21454, 21456, 21457, 21458, 21459, 21460, 21461, 21462, 21463, 21464, 21715);
DELETE FROM `reference_loot_template` WHERE `Entry` = 34025;
INSERT INTO `creature_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(15339, 20884, 0, 10, 0, 1, 1, 1, 1, 'Ossirian the Unscarred - Qiraji Magisterial Ring'),
(15339, 20886, 0, 40, 0, 1, 1, 1, 1, 'Ossirian the Unscarred - Qiraji Spiked Hilt'),
(15339, 20888, 0, 10, 0, 1, 1, 1, 1, 'Ossirian the Unscarred - Qiraji Ceremonial Ring'),
(15339, 20890, 0, 40, 0, 1, 1, 1, 1, 'Ossirian the Unscarred - Qiraji Ornate Hilt'),
(15339, 21452, 0, 0, 0, 1, 2, 1, 1, 'Ossirian the Unscarred - Staff of the Ruins'),
(15339, 21453, 0, 0, 0, 1, 2, 1, 1, 'Ossirian the Unscarred - Mantle of the Horusath'),
(15339, 21454, 0, 0, 0, 1, 2, 1, 1, 'Ossirian the Unscarred - Runic Stone Shoulders'),
(15339, 21456, 0, 0, 0, 1, 2, 1, 1, 'Ossirian the Unscarred - Sandstorm Cloak'),
(15339, 21457, 0, 0, 0, 1, 2, 1, 1, 'Ossirian the Unscarred - Bracers of Brutality'),
(15339, 21458, 0, 0, 0, 1, 2, 1, 1, 'Ossirian the Unscarred - Gauntlets of New Life'),
(15339, 21459, 0, 10, 0, 1, 3, 1, 1, 'Ossirian the Unscarred - Crossbow of Imminent Doom'),
(15339, 21460, 0, 0, 0, 1, 3, 1, 1, 'Ossirian the Unscarred - Helm of Domination'),
(15339, 21461, 0, 0, 0, 1, 3, 1, 1, 'Ossirian the Unscarred - Leggings of the Black Blizzard'),
(15339, 21462, 0, 0, 0, 1, 3, 1, 1, 'Ossirian the Unscarred - Gloves of Dark Wisdom'),
(15339, 21463, 0, 0, 0, 1, 3, 1, 1, 'Ossirian the Unscarred - Ossirian\'s Binding'),
(15339, 21464, 0, 0, 0, 1, 3, 1, 1, 'Ossirian the Unscarred - Shackles of the Unscarred'),
(15339, 21715, 0, 10, 0, 1, 2, 1, 1, 'Ossirian the Unscarred - Sand Polished Hammer');
