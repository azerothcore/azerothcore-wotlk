-- DB update 2026_12_27_05 -> 2026_12_27_06
-- Zangarmarsh: Zabra'jin belongs to the Horde and Telredor to the Alliance
DELETE FROM `graveyard_zone` WHERE `GhostZone` = 3521 AND `ID` IN (928, 970);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Faction`, `Comment`) VALUES
(928, 3521, 67, 'Zangarmarsh, Zabra\'jin GY - Zangarmarsh'),
(970, 3521, 469, 'Zangarmarsh, Telredor GY - Zangarmarsh');

-- Crystalsong Forest: the Horde graveyard belongs to the Horde
DELETE FROM `graveyard_zone` WHERE `GhostZone` = 2817 AND `ID` = 1392;
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Faction`, `Comment`) VALUES
(1392, 2817, 67, 'Crystalsong Forest, Horde GY - Crystalsong Forest');

-- Tirisfal Glades: Faol's Rest instead of the test location
DELETE FROM `graveyard_zone` WHERE `GhostZone` = 85 AND `ID` IN (429, 629);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Faction`, `Comment`) VALUES
(429, 85, 0, 'Tirisfal Glades, Faol\'s Rest - Tirisfal Glades');

-- Links to locations of other maps and zones: Scholomance, Sunken Temple, City, Western Plaguelands, Deadmines
DELETE FROM `graveyard_zone` WHERE `GhostZone` = 2057 AND `ID` IN (429, 629);
DELETE FROM `graveyard_zone` WHERE `GhostZone` = 1477 AND `ID` = 309;
DELETE FROM `graveyard_zone` WHERE `GhostZone` = 3459 AND `ID` = 969;
DELETE FROM `graveyard_zone` WHERE `GhostZone` = 28 AND `ID` = 829;
DELETE FROM `graveyard_zone` WHERE `GhostZone` = 1581 AND `ID` = 389;

-- Twisting Nether: the graveyards along the edge of Outland instead of the corpse locations
DELETE FROM `graveyard_zone` WHERE `GhostZone` = 3540;
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Faction`, `Comment`) VALUES
(919, 3540, 67, 'Hellfire Peninsula, Thrallmar - Twisting Nether'),
(920, 3540, 469, 'Hellfire Peninsula, Honor Hold - Twisting Nether'),
(928, 3540, 67, 'Zangarmarsh, Zabra\'jin GY - Twisting Nether'),
(930, 3540, 0, 'Nagrand, SE Graveyard - Twisting Nether'),
(970, 3540, 469, 'Zangarmarsh, Telredor GY - Twisting Nether'),
(992, 3540, 0, 'Nagrand, Northwind Cleft - Twisting Nether'),
(994, 3540, 0, 'Terokkar Forest, Shattrath GY - Twisting Nether'),
(1037, 3540, 0, 'Nagrand, Portal Plateau - Twisting Nether'),
(1041, 3540, 0, 'Hellfire Peninsula, Dark Portal - Twisting Nether'),
(1045, 3540, 0, 'Netherstorm, Stormspire GY - Twisting Nether'),
(1046, 3540, 0, 'Netherstorm, Area 52 GY - Twisting Nether'),
(1047, 3540, 67, 'Shadowmoon Valley, Shadowmoon Village GY - Twisting Nether'),
(1048, 3540, 469, 'Shadowmoon Valley, Wildhammer GY - Twisting Nether'),
(1242, 3540, 0, 'Blade\'s Edge, North Ridge GY - Twisting Nether'),
(1243, 3540, 0, 'Blade\'s Edge, West Ridge GY - Twisting Nether'),
(1247, 3540, 0, 'Netherstorm, Cosmowrench GY - Twisting Nether');
