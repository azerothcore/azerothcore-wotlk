-- DB update 2026_12_21_01 -> 2026_12_21_02
-- Duskwither Spire: Orbs of Translocation teleport ghosts that walk into them
DELETE FROM `areatrigger_scripts` WHERE `entry` IN (4233, 4267);
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(4233, 'at_duskwither_spire_orb'),
(4267, 'at_duskwither_spire_orb');
