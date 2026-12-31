-- DB update 2026_12_23_00 -> 2026_12_23_01
--
DELETE FROM `creature_immunities` WHERE `ID` IN (1972, 1973);
INSERT INTO `creature_immunities` (`ID`, `SchoolMask`, `DispelTypeMask`, `MechanicsMask`, `Effects`, `Auras`, `ImmuneAoE`, `ImmuneChain`, `Comment`) VALUES
(1972, 0, 0, 1301415482, '98,124,144,145', '', 0, 0, 'Immune to Charm+Daze+Disarm+Distract+Fear+Horror+Interrupt+Knockback+Polymorph+Sap+Shackle+Silence+Sleep+Turn'),
(1973, 0, 0, 1301415486, '98,124,144,145', '', 0, 0, 'Immune to Charm+Daze+Disarm+Disorient+Distract+Fear+Horror+Interrupt+Knockback+Polymorph+Sap+Shackle+Silence+Sleep+Turn');

UPDATE `creature_template` SET `CreatureImmunitiesId` = 1972 WHERE `entry` = 30084;
UPDATE `creature_template` SET `CreatureImmunitiesId` = 1973 WHERE `entry` = 32187;
