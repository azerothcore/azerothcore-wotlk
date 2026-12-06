-- DB update 2026_12_05_06 -> 2026_12_06_00
-- Bone Storm (Lord Marrowgar): SPELL_ATTR0_CU_IGNORE_ARMOR
DELETE FROM `spell_custom_attr` WHERE `spell_id` IN (69075, 70834, 70835, 70836);
INSERT INTO `spell_custom_attr` (`spell_id`, `attributes`) VALUES
(69075, 32768),
(70834, 32768),
(70835, 32768),
(70836, 32768);
