-- DB update 2026_12_23_05 -> 2026_12_23_06
--
-- Val'kyr Shadowguard (10N/25N/10H/25H): sniffed walk 5 yd/s (2 * 2.5) and run 12 yd/s (1.71429 * 7).
UPDATE `creature_template` SET `speed_walk` = 2, `speed_run` = 1.71429, `VerifiedBuild` = 52237
    WHERE `entry` IN (36609, 39120, 39121, 39122);
