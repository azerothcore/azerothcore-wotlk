-- DB update 2026_12_19_03 -> 2026_12_19_04
-- Shrink 43350: a server-side aura with no effect in AC; every sniffed Scarlet Ivy carries it and has Scale 0.5
UPDATE `spell_dbc` SET `Effect_1`=6, `EffectDieSides_1`=1, `EffectBasePoints_1`=-51, `ImplicitTargetA_1`=1, `EffectAura_1`=61 WHERE `ID`=43350; -- Shrink

-- Scarlet Ivy: Shrink is on it from the moment it is summoned (never cast)
DELETE FROM `creature_template_addon` WHERE `entry`=23763;
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(23763, 0, 0, 0, 0, 0, 0, '43350'); -- Scarlet Ivy
