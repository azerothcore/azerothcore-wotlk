-- DB update 2026_12_17_06 -> 2026_12_17_07
-- spell_cone does not support negative ConeDegrees: the arc math read -60 as 300 degrees, so the rear
-- cones hit the sides and back, and Backward Lunge (-180) became a 180 degree front cone.
-- Rear cones use a positive angle plus SPELL_ATTR0_CU_CONE_BACK.
-- Kalecgos, Tail Lash (rear cone from SpellVisual 3879)
UPDATE `spell_cone` SET `ConeDegrees` = 60 WHERE `ID` = 45122;
-- Tail Sweep (rear cone from SpellVisual 3879)
UPDATE `spell_cone` SET `ConeDegrees` = 82 WHERE `ID` = 71369;
-- Romulo, Backward Lunge: 180 degree cone behind the caster
UPDATE `spell_cone` SET `ConeDegrees` = 180 WHERE `ID` = 30815;
DELETE FROM `spell_custom_attr` WHERE `spell_id` = 30815;
INSERT INTO `spell_custom_attr` (`spell_id`, `attributes`) VALUES
(30815, 2); -- SPELL_ATTR0_CU_CONE_BACK
