-- DB update 2027_01_01_18 -> 2027_01_01_19
--
-- Random suffix groups 161-163 (item level 18 drops of Fenissa the Assassin and Dr. Whitherlimb)
-- used the "(<60)" versions of "of the Moon" (79), "of the Wild" (80) and "of the Sun" (83).
-- Their lower Stamina share rounds down to +0 on the weapons, so use the regular versions.
DELETE FROM `item_enchantment_template` WHERE `entry` IN (161, 162, 163);
INSERT INTO `item_enchantment_template` (`entry`, `ench`, `chance`) VALUES
(161, 58, 48.65), -- of the Sun
(161, 59, 51.35), -- of the Moon
(162, 58, 51.35), -- of the Sun
(162, 60, 48.65), -- of the Wild
(163, 58, 55.4), -- of the Sun
(163, 60, 44.6); -- of the Wild
