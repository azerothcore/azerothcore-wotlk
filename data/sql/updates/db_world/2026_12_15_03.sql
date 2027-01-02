-- DB update 2026_12_15_02 -> 2026_12_15_03
--
-- Plague Slime moves at ~2.0 yd/s in 3.4 Naxxramas sniffs
-- matching the 10-man entry's speed_run 0.28571 (7 * 0.28571 = 2.0).
UPDATE `creature_template` SET `speed_run` = 0.28571, `VerifiedBuild` = 46902 WHERE `entry` = 29575;
UPDATE `creature_template` SET `VerifiedBuild` = 46902 WHERE `entry` = 16243;
