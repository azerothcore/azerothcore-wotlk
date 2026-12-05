-- Conflagration (42380): effect 0 deals a percentage of maximum health
DELETE FROM `spell_dbc` WHERE `ID` = 42380;
INSERT INTO `spell_dbc` (`ID`, `EffectAura_1`) VALUES
(42380, 89);
