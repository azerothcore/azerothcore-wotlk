-- DB update 2026_12_05_02 -> 2026_12_05_03
--
-- Master Poisoner - increase crit chance: raises crit taken from every attacker, exclusive with Heart of the Crusader and Totem of Wrath
UPDATE `spell_dbc` SET `EffectAura_1` = 197 WHERE `ID` = 45176;

DELETE FROM `spell_group` WHERE `id` = 1058 AND `spell_id` = 45176;
INSERT INTO `spell_group` (`id`, `spell_id`) VALUES
(1058, 45176);
