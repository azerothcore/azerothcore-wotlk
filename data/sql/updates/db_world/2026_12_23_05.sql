-- DB update 2026_12_23_04 -> 2026_12_23_05
-- Plans: Ironforge Chain (6734) and Plans: Ironforge Gauntlets (6736) teach their recipes and are consumed on use
UPDATE `item_template` SET `spellid_1` = 483, `spellcharges_1` = -1, `spelltrigger_2` = 6, `VerifiedBuild` = 0
WHERE `entry` IN (6734, 6736);
UPDATE `item_template` SET `spellid_2` = 8366, `description` = 'Teaches you how to make Ironforge Chain.'
WHERE `entry` = 6734;
UPDATE `item_template` SET `spellid_2` = 8368, `description` = 'Teaches you how to make Ironforge Gauntlets.'
WHERE `entry` = 6736;
