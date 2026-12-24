-- DB update 2026_12_24_04 -> 2026_12_24_05
--
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 512 WHERE `entry` = 27829;
