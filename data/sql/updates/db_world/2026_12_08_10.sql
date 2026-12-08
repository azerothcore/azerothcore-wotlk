-- DB update 2026_12_08_09 -> 2026_12_08_10
--
-- Svala Sorrowgrave (26668, heroic 30810), Utgarde Pinnacle
UPDATE `creature_template_movement` SET `Flight` = 0 WHERE `CreatureId` IN (26668, 30810);

-- UNIT_FIELD_HOVERHEIGHT 1
UPDATE `creature_template` SET `HoverHeight` = 1 WHERE `entry` IN (29281, 30809);
