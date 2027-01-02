-- DB update 2026_12_31_17 -> 2026_12_31_18
-- Coldrock Quarry (Borean Tundra), rebuilt from sniffs
-- CreateObject 2: seen spawning there. 1: only seen standing there.

-- The platform fires are not static: every Gnomish Grenade that hits a platform lights 1 large and 11 small fires,
-- which burn for ~62 s. Grenades in quick succession stack fires.
DELETE FROM `gameobject` WHERE `id`=187675 AND `guid`=56241;
DELETE FROM `gameobject` WHERE `id`=187676 AND `guid` IN (56269, 56270, 56271, 56272, 56273, 56274, 56275, 56276, 56277, 56278, 56279);

DELETE FROM `gameobject_summon_groups` WHERE `summonerId` IN (25441, 25442, 25443) AND `summonerType`=0;
INSERT INTO `gameobject_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `respawnTime`, `Comment`) VALUES
(25441, 0, 1, 187675, 3671.1138, 5557.069, 64.80222, 2.9146895, 0, 0, 0.9935713, 0.11320835, 62, 'North Platform - Group 1 - Large Fire'),
(25441, 0, 1, 187676, 3654.9932, 5558.207, 64.13891, 5.6723223, 0, 0, -0.30070496, 0.95371723, 62, 'North Platform - Group 1 - Small Fire'),
(25441, 0, 1, 187676, 3661.4006, 5560.138, 64.96195, 1.6580619, 0, 0, 0.73727703, 0.6755905, 62, 'North Platform - Group 1 - Small Fire'),
(25441, 0, 1, 187676, 3663.644, 5541.9697, 64.89585, 6.143561, 0, 0, -0.069755554, 0.99756414, 62, 'North Platform - Group 1 - Small Fire'),
(25441, 0, 1, 187676, 3664.616, 5555.103, 54.64268, 3.0194132, 0, 0, 0.9981346, 0.061051756, 62, 'North Platform - Group 1 - Small Fire'),
(25441, 0, 1, 187676, 3666.1316, 5557.599, 55.32725, 3.0194132, 0, 0, 0.9981346, 0.061051756, 62, 'North Platform - Group 1 - Small Fire'),
(25441, 0, 1, 187676, 3669.9463, 5550.141, 54.61301, 4.1713376, 0, 0, -0.8703556, 0.4924237, 62, 'North Platform - Group 1 - Small Fire'),
(25441, 0, 1, 187676, 3670.2996, 5575.2407, 65.010376, 0.9250238, 0, 0, 0.4461975, 0.89493454, 62, 'North Platform - Group 1 - Small Fire'),
(25441, 0, 1, 187676, 3671.8237, 5537.213, 65.92398, 4.6425757, 0, 0, -0.73135376, 0.6819983, 62, 'North Platform - Group 1 - Small Fire'),
(25441, 0, 1, 187676, 3680.523, 5549.3643, 65.07307, 2.932139, 0, 0, 0.99452114, 0.10453553, 62, 'North Platform - Group 1 - Small Fire'),
(25441, 0, 1, 187676, 3681.6924, 5564.71, 65.093895, 2.5481794, 0, 0, 0.95630455, 0.29237235, 62, 'North Platform - Group 1 - Small Fire'),
(25441, 0, 1, 187676, 3686.9514, 5561.0244, 65.02781, 4.7996573, 0, 0, -0.67558956, 0.7372779, 62, 'North Platform - Group 1 - Small Fire'),
(25442, 0, 1, 187675, 3567.0283, 5530.725, 86.75361, 3.368496, 0, 0, -0.9935713, 0.11320835, 62, 'East Platform - Group 1 - Large Fire'),
(25442, 0, 1, 187676, 3547.85, 5525.5786, 83.44276, 2.3910985, 0, 0, 0.93041706, 0.3665025, 62, 'East Platform - Group 1 - Small Fire'),
(25442, 0, 1, 187676, 3551.8152, 5537.208, 85.85419, 0.5934101, 0, 0, 0.2923708, 0.956305, 62, 'East Platform - Group 1 - Small Fire'),
(25442, 0, 1, 187676, 3558.709, 5530.077, 75.47846, 2.8274298, 0, 0, 0.98768806, 0.15643623, 62, 'East Platform - Group 1 - Small Fire'),
(25442, 0, 1, 187676, 3560.7566, 5544.268, 87.7508, 5.777041, 0, 0, -0.25037956, 0.96814775, 62, 'East Platform - Group 1 - Small Fire'),
(25442, 0, 1, 187676, 3562.4211, 5538.395, 75.21444, 4.729844, 0, 0, -0.70090866, 0.71325105, 62, 'East Platform - Group 1 - Small Fire'),
(25442, 0, 1, 187676, 3565.8655, 5514.692, 85.72919, 2.0594883, 0, 0, 0.85716724, 0.5150382, 62, 'East Platform - Group 1 - Small Fire'),
(25442, 0, 1, 187676, 3571.3157, 5533.095, 74.983826, 5.044002, 0, 0, -0.5807028, 0.81411564, 62, 'East Platform - Group 1 - Small Fire'),
(25442, 0, 1, 187676, 3571.7874, 5544.1997, 87.26057, 0.383971, 0, 0, 0.1908083, 0.9816273, 62, 'East Platform - Group 1 - Small Fire'),
(25442, 0, 1, 187676, 3573.2527, 5517.9443, 86.92722, 2.0245788, 0, 0, 0.84804726, 0.5299206, 62, 'East Platform - Group 1 - Small Fire'),
(25442, 0, 1, 187676, 3580.3938, 5536.6504, 86.5073, 1.134463, 0, 0, 0.53729916, 0.8433917, 62, 'East Platform - Group 1 - Small Fire'),
(25442, 0, 1, 187676, 3581.925, 5524.272, 86.659744, 1.3962618, 0, 0, 0.642787, 0.766045, 62, 'East Platform - Group 1 - Small Fire'),
(25443, 0, 1, 187675, 3590.9917, 5631.12, 75.53494, 1.1868232, 0, 0, 0.55919266, 0.8290377, 62, 'West Platform - Group 1 - Large Fire'),
(25443, 0, 1, 187676, 3575.896, 5629.07, 75.416885, 4.2760572, 0, 0, -0.8433914, 0.53729963, 62, 'West Platform - Group 1 - Small Fire'),
(25443, 0, 1, 187676, 3579.3901, 5642.362, 77.593735, 5.270896, 0, 0, -0.48480892, 0.8746201, 62, 'West Platform - Group 1 - Small Fire'),
(25443, 0, 1, 187676, 3580.7747, 5620.292, 75.610756, 1.0646496, 0, 0, 0.50753784, 0.8616294, 62, 'West Platform - Group 1 - Small Fire'),
(25443, 0, 1, 187676, 3586.4172, 5635.2773, 65.31032, 1.8151419, 0, 0, 0.7880106, 0.6156617, 62, 'West Platform - Group 1 - Small Fire'),
(25443, 0, 1, 187676, 3591.9214, 5646.2275, 75.15994, 2.042035, 0, 0, 0.85264015, 0.5224986, 62, 'West Platform - Group 1 - Small Fire'),
(25443, 0, 1, 187676, 3592.143, 5614.8867, 75.2258, 2.8623354, 0, 0, 0.99026775, 0.13917536, 62, 'West Platform - Group 1 - Small Fire'),
(25443, 0, 1, 187676, 3594.7212, 5637.1313, 65.02226, 0.95992994, 0, 0, 0.46174812, 0.8870111, 62, 'West Platform - Group 1 - Small Fire'),
(25443, 0, 1, 187676, 3595.7122, 5626.9375, 65.27551, 3.1590624, 0, 0, -0.99996185, 0.008734641, 62, 'West Platform - Group 1 - Small Fire'),
(25443, 0, 1, 187676, 3601.01, 5642.2656, 75.64725, 1.4835281, 0, 0, 0.67558956, 0.7372779, 62, 'West Platform - Group 1 - Small Fire'),
(25443, 0, 1, 187676, 3601.6887, 5621.2256, 75.404594, 5.061456, 0, 0, -0.573576, 0.81915236, 62, 'West Platform - Group 1 - Small Fire'),
(25443, 0, 1, 187676, 3607.263, 5631.0605, 75.13552, 5.183629, 0, 0, -0.52249813, 0.85264045, 62, 'West Platform - Group 1 - Small Fire');

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (25441, 25442, 25443) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25441, 0, 0, 1, 8, 0, 100, 512, 45583, 0, 0, 0, 0, 0, 33, 25441, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'North Platform - On Spellhit ''Throw Gnomish Grenade'' - Quest Credit ''Hampering Their Escape'''),
(25441, 0, 1, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 241, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Platform - On Link - Summon Gameobject Group 1'),
(25442, 0, 0, 1, 8, 0, 100, 512, 45583, 0, 0, 0, 0, 0, 33, 25442, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'East Platform - On Spellhit ''Throw Gnomish Grenade'' - Quest Credit ''Hampering Their Escape'''),
(25442, 0, 1, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 241, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'East Platform - On Link - Summon Gameobject Group 1'),
(25443, 0, 0, 1, 8, 0, 100, 512, 45583, 0, 0, 0, 0, 0, 33, 25443, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'West Platform - On Spellhit ''Throw Gnomish Grenade'' - Quest Credit ''Hampering Their Escape'''),
(25443, 0, 1, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 241, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'West Platform - On Link - Summon Gameobject Group 1');

-- The platforms are invisible targets and do not wander
UPDATE `creature` SET `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25441 AND `guid`=104528; -- North Platform
UPDATE `creature` SET `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25442 AND `guid`=104643; -- East Platform
UPDATE `creature` SET `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25443 AND `guid`=104734; -- West Platform

-- They float at platform height
DELETE FROM `creature_template_movement` WHERE `CreatureId` IN (25441, 25442, 25443);
INSERT INTO `creature_template_movement` (`CreatureId`, `Ground`, `Swim`, `Flight`, `Rooted`, `Chase`, `Random`, `InteractionPauseTimer`) VALUES
(25441, 0, 0, 1, 0, 0, 0, NULL),
(25442, 0, 0, 1, 0, 0, 0, NULL),
(25443, 0, 0, 1, 0, 0, 0, NULL);

-- Beryl Treasure Hunter: 34 homes (was 37 spawns)
UPDATE `creature` SET `position_x`=3747.7903, `position_y`=5635.115, `position_z`=42.08304, `orientation`=4.7822022, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97276; -- Beryl Treasure Hunter (patrol)
UPDATE `creature` SET `position_x`=3738.2683, `position_y`=5517.0215, `position_z`=40.973866, `orientation`=0.06981317, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97279; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3582.6055, `position_y`=5688.3213, `position_z`=67.80884, `orientation`=2.1447153, `wander_distance`=17, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97285; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3734.9749, `position_y`=5646.776, `position_z`=41.30221, `orientation`=1.9198622, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97286; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3646.9934, `position_y`=5668.2446, `position_z`=66.326385, `orientation`=4.677482, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97287; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3764.9075, `position_y`=5547.2197, `position_z`=44.65734, `orientation`=5.0440016, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97293; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3730.1953, `position_y`=5604.5723, `position_z`=37.19838, `orientation`=0.7853982, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97295; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3548.8484, `position_y`=5567.6675, `position_z`=49.20177, `orientation`=5.6374135, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97297; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3721.8489, `position_y`=5574.069, `position_z`=36.45138, `orientation`=5.916666, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97300; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3585.798, `position_y`=5429.651, `position_z`=40.8839, `orientation`=1.612893, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97301; -- Beryl Treasure Hunter (patrol)
UPDATE `creature` SET `position_x`=3594.6594, `position_y`=5472.1357, `position_z`=33.047447, `orientation`=5.3407073, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97302; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3614.8523, `position_y`=5493.1343, `position_z`=33.27778, `orientation`=5.497787, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=49936, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97303; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3559.5823, `position_y`=5498.0337, `position_z`=27.464855, `orientation`=1.553343, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97305; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3523.3828, `position_y`=5662.5796, `position_z`=60.25556, `orientation`=4.363323, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97307; -- Beryl Treasure Hunter (patrol)
UPDATE `creature` SET `position_x`=3521.072, `position_y`=5570.609, `position_z`=63.45952, `orientation`=5.67232, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97310; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3660.227, `position_y`=5514.2144, `position_z`=33.831112, `orientation`=1.9251865, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97313; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3706.9062, `position_y`=5654.4062, `position_z`=32.349854, `orientation`=0.5061455, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97314; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3662.822, `position_y`=5632.182, `position_z`=32.76096, `orientation`=2.8099802, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97315; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3547.6829, `position_y`=5430.158, `position_z`=39.580765, `orientation`=5.72468, `wander_distance`=17, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97316; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3607.727, `position_y`=5570.4043, `position_z`=29.058456, `orientation`=5.0090947, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97317; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3592.9583, `position_y`=5587.6885, `position_z`=30.265528, `orientation`=4.1437044, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97318; -- Beryl Treasure Hunter (patrol)
UPDATE `creature` SET `position_x`=3523.8027, `position_y`=5522.1597, `position_z`=65.64708, `orientation`=4.0982895, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97319; -- Beryl Treasure Hunter (patrol)
UPDATE `creature` SET `position_x`=3598.7314, `position_y`=5517.039, `position_z`=27.167229, `orientation`=3.822271, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97320; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3571.75, `position_y`=5540.4795, `position_z`=27.15254, `orientation`=4.310963, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97321; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3554.4849, `position_y`=5451.5957, `position_z`=34.509033, `orientation`=1.2242575, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97322; -- Beryl Treasure Hunter (patrol)
UPDATE `creature` SET `position_x`=3570.3035, `position_y`=5520.09, `position_z`=28.109325, `orientation`=2.5481806, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=46158, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97323; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3655.4224, `position_y`=5563.2383, `position_z`=33.080177, `orientation`=3.3161256, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97324; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3504.7964, `position_y`=5634.4585, `position_z`=64.066154, `orientation`=1.4710548, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97326; -- Beryl Treasure Hunter (patrol)
UPDATE `creature` SET `position_x`=3700.089, `position_y`=5500.2485, `position_z`=43.08843, `orientation`=1.4835298, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=46902, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97327; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3622.8816, `position_y`=5544.1494, `position_z`=27.22196, `orientation`=3.9793506, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97329; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3648.9324, `position_y`=5525.815, `position_z`=32.87474, `orientation`=1.7104226, `wander_distance`=17, `MovementType`=1, `VerifiedBuild`=46902, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97330; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3688.0635, `position_y`=5521.1064, `position_z`=40.612762, `orientation`=1.2261962, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97331; -- Beryl Treasure Hunter (patrol)
UPDATE `creature` SET `position_x`=3648.9119, `position_y`=5621.1235, `position_z`=33.76311, `orientation`=4.732035, `wander_distance`=5, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97332; -- Beryl Treasure Hunter
UPDATE `creature` SET `position_x`=3678.2817, `position_y`=5701.468, `position_z`=64.714584, `orientation`=4.363323, `wander_distance`=17, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25353 AND `guid`=97333; -- Beryl Treasure Hunter
DELETE FROM `creature` WHERE `id`=25353 AND `guid` IN (97278, 97325, 97328);

-- Beryl Hound: 19 homes (was 22 spawns)
UPDATE `creature` SET `position_x`=3768.742, `position_y`=5667.127, `position_z`=55.22176, `orientation`=2.8409452, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=46368, `CreateObject`=1 WHERE `id`=25355 AND `guid`=97461; -- Beryl Hound
UPDATE `creature` SET `position_x`=3695.9016, `position_y`=5712.8145, `position_z`=65.864586, `orientation`=1.1519173, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97462; -- Beryl Hound
UPDATE `creature` SET `position_x`=3502.607, `position_y`=5606.9253, `position_z`=63.115273, `orientation`=3.3859386, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97465; -- Beryl Hound
UPDATE `creature` SET `position_x`=3555.1743, `position_y`=5680.1035, `position_z`=65.979836, `orientation`=4.871183, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97471; -- Beryl Hound
UPDATE `creature` SET `position_x`=3595.7256, `position_y`=5690.792, `position_z`=66.53516, `orientation`=4.6251225, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97483; -- Beryl Hound
UPDATE `creature` SET `position_x`=3720.4731, `position_y`=5501.1274, `position_z`=44.274513, `orientation`=1.8849555, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97484; -- Beryl Hound
UPDATE `creature` SET `position_x`=3630.2698, `position_y`=5574.708, `position_z`=31.638151, `orientation`=2.6703537, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=49936, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97485; -- Beryl Hound
UPDATE `creature` SET `position_x`=3731.234, `position_y`=5554.647, `position_z`=36.967365, `orientation`=5.497787, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=50250, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97488; -- Beryl Hound
UPDATE `creature` SET `position_x`=3764.506, `position_y`=5523.565, `position_z`=48.097584, `orientation`=4.5637946, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97490; -- Beryl Hound
UPDATE `creature` SET `position_x`=3622.5305, `position_y`=5505.858, `position_z`=33.6605, `orientation`=5.6548667, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97491; -- Beryl Hound
UPDATE `creature` SET `position_x`=3727.6362, `position_y`=5628.127, `position_z`=36.64643, `orientation`=3.6019654, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97493; -- Beryl Hound
UPDATE `creature` SET `position_x`=3694.4224, `position_y`=5603.6475, `position_z`=34.28984, `orientation`=0.06981317, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97494; -- Beryl Hound
UPDATE `creature` SET `position_x`=3692.3794, `position_y`=5632.3066, `position_z`=32.775627, `orientation`=4.310963, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97495; -- Beryl Hound
UPDATE `creature` SET `position_x`=3666.0312, `position_y`=5613.3145, `position_z`=32.646057, `orientation`=0.06981317, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97496; -- Beryl Hound
UPDATE `creature` SET `position_x`=3562.3875, `position_y`=5475.1836, `position_z`=30.001215, `orientation`=2.3911011, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97497; -- Beryl Hound
UPDATE `creature` SET `position_x`=3678.4146, `position_y`=5572.1294, `position_z`=34.64166, `orientation`=5.72468, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97498; -- Beryl Hound
UPDATE `creature` SET `position_x`=3526.975, `position_y`=5545.0176, `position_z`=64.762054, `orientation`=1.4280365, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97499; -- Beryl Hound (patrol)
UPDATE `creature` SET `position_x`=3688.7114, `position_y`=5543.244, `position_z`=38.040974, `orientation`=1.553343, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97500; -- Beryl Hound
UPDATE `creature` SET `position_x`=3732.6177, `position_y`=5713.733, `position_z`=60.69554, `orientation`=3.897657, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25355 AND `guid`=97502; -- Beryl Hound
DELETE FROM `creature` WHERE `id`=25355 AND `guid` IN (97460, 97492, 97501);

-- Curator Insivius wanders the upper level
UPDATE `creature` SET `position_x`=3646.264, `position_y`=5683.1694, `position_z`=66.326385, `orientation`=5.67232, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25448 AND `guid`=105355; -- Curator Insivius

-- Beryl Reclaimer: 42 homes (was 44 spawns), all of them working
UPDATE `creature` SET `position_x`=3715.6785, `position_y`=5533.018, `position_z`=57.61897, `orientation`=4.6425757, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25449 AND `guid`=105357; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3595.5132, `position_y`=5537.0376, `position_z`=47.172367, `orientation`=3.8920841, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105430; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3562.011, `position_y`=5617.8306, `position_z`=45.788303, `orientation`=5.7072268, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105431; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3743.9214, `position_y`=5535.7153, `position_z`=38.283066, `orientation`=0.17453292, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105432; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3674.386, `position_y`=5717.39, `position_z`=65.284424, `orientation`=2.4783676, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105433; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3714.7188, `position_y`=5727.3394, `position_z`=62.082565, `orientation`=2.5830872, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105434; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3709.626, `position_y`=5703.8345, `position_z`=61.668617, `orientation`=2.6354473, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105435; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3607.1418, `position_y`=5466.8174, `position_z`=31.04846, `orientation`=0.34906584, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105436; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3750.7874, `position_y`=5616.682, `position_z`=39.19657, `orientation`=5.934119, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105441; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3722.2292, `position_y`=5659.612, `position_z`=33.229153, `orientation`=1.6580628, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105442; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3717.3315, `position_y`=5667.7407, `position_z`=32.349854, `orientation`=6.213372, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105443; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3732.2896, `position_y`=5582.8345, `position_z`=37.42066, `orientation`=5.846853, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105444; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3705.182, `position_y`=5640.0273, `position_z`=32.68575, `orientation`=6.126106, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105445; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3742.682, `position_y`=5603.4595, `position_z`=39.296333, `orientation`=4.939282, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105446; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3547.5317, `position_y`=5483.1875, `position_z`=28.82171, `orientation`=1.1519173, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105447; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3552.2166, `position_y`=5577.014, `position_z`=48.97126, `orientation`=0.7853982, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105448; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3612.7202, `position_y`=5696.803, `position_z`=67.72755, `orientation`=1.2740903, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105449; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3507.2644, `position_y`=5569.999, `position_z`=65.83777, `orientation`=3.054326, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105450; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3767.3538, `position_y`=5630.623, `position_z`=47.101807, `orientation`=4.9916415, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105451; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3502.0486, `position_y`=5668.2676, `position_z`=59.000805, `orientation`=2.7750735, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105453; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3503.078, `position_y`=5650.2812, `position_z`=62.535263, `orientation`=4.3807764, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105454; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3486.9316, `position_y`=5624.065, `position_z`=65.23792, `orientation`=4.729842, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105455; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3540.3901, `position_y`=5458.759, `position_z`=33.999825, `orientation`=3.2986722, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105456; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3574.9844, `position_y`=5460.8125, `position_z`=31.906916, `orientation`=6.0039325, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105458; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3739.7808, `position_y`=5553.2603, `position_z`=37.37904, `orientation`=5.8293996, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105459; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3572.629, `position_y`=5447.1685, `position_z`=34.98582, `orientation`=5.969026, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105460; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3557.0574, `position_y`=5517.5713, `position_z`=27.199804, `orientation`=3.5604715, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105461; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3571.0066, `position_y`=5553.151, `position_z`=30.407902, `orientation`=1.5707964, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105462; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3514.7588, `position_y`=5591.3506, `position_z`=63.5539, `orientation`=3.0019662, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105463; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3569.9119, `position_y`=5613.9624, `position_z`=32.6948, `orientation`=2.5132742, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105464; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3531.707, `position_y`=5612.3833, `position_z`=54.49508, `orientation`=3.996804, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105465; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3661.3196, `position_y`=5546.9585, `position_z`=33.070507, `orientation`=1.012291, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105466; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3651.8586, `position_y`=5642.041, `position_z`=34.668648, `orientation`=2.6005406, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105467; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3668.2786, `position_y`=5521.752, `position_z`=33.00524, `orientation`=5.77704, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105468; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3654.345, `position_y`=5507.585, `position_z`=33.1171, `orientation`=3.4382987, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105469; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3623.384, `position_y`=5637.002, `position_z`=30.123072, `orientation`=4.049164, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105470; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3635.975, `position_y`=5642.515, `position_z`=34.668648, `orientation`=0.75049156, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105471; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3577.4336, `position_y`=5582.676, `position_z`=36.16524, `orientation`=3.3859386, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105472; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3577.9478, `position_y`=5560.8105, `position_z`=30.57898, `orientation`=3.822271, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105473; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3562.5596, `position_y`=5534.0947, `position_z`=27.912853, `orientation`=2.687807, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105474; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3524.0488, `position_y`=5532.518, `position_z`=66.36374, `orientation`=3.8397243, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105475; -- Beryl Reclaimer
UPDATE `creature` SET `position_x`=3500.9524, `position_y`=5642.2007, `position_z`=62.835808, `orientation`=1.7627826, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25449 AND `guid`=105476; -- Beryl Reclaimer
DELETE FROM `creature` WHERE `id`=25449 AND `guid` IN (105452, 105457);

-- The trapped spirits and the Hunters' channel targets already stand where the sniffs show them
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25321 AND `guid` IN (117964, 117965, 117966, 117967, 117969, 117971, 117972, 117973, 117974, 117975, 117976); -- Kaskala Craftsman
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25321 AND `guid` IN (117968, 117970); -- Kaskala Craftsman
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25322 AND `guid` IN (118057, 118058, 118060, 118061, 118062, 118063); -- Kaskala Shaman
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25322 AND `guid`=118059; -- Kaskala Shaman
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24862 AND `guid` IN (98797, 98805, 98813, 98817, 98818, 98821, 98822, 98823); -- Mage Hunter Target

-- Idle states: Reclaimers work with their picks, trapped Craftsmen work or sit
DELETE FROM `creature_template_addon` WHERE `entry`=25449;
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(25449, 0, 0, 0, 1, 233, 0, '');
DELETE FROM `creature_addon` WHERE `guid` IN (97276, 97278, 97285, 97286, 97287, 97293, 97301, 97302, 97305, 97307, 97310, 97314, 97317, 97318, 97319, 97320, 97321, 97322, 97323, 97326, 97327, 97328, 97331, 97499, 105357, 105430, 105431, 105432, 105433, 105434, 105435, 105436, 105441, 105442, 105443, 105444, 105445, 105446, 105447, 105448, 105449, 105450, 105451, 105452, 105453, 105454, 105455, 105456, 105457, 105458, 105459, 105460, 105461, 105462, 105463, 105464, 105465, 105466, 105467, 105468, 105469, 105470, 105471, 105472, 105473, 105474, 105475, 105476, 117964, 117966, 117967, 117968, 117969, 117970, 117971, 117972, 117973, 117974, 117975, 117976);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(97276, 972760, 0, 0, 0, 0, 0, ''),
(97301, 973010, 0, 0, 0, 0, 0, ''),
(97307, 973070, 0, 0, 0, 0, 0, ''),
(97318, 973180, 0, 0, 0, 0, 0, ''),
(97319, 973190, 0, 0, 0, 0, 0, ''),
(97322, 973220, 0, 0, 0, 0, 0, ''),
(97326, 973260, 0, 0, 0, 0, 0, ''),
(97331, 973310, 0, 0, 0, 0, 0, ''),
(97499, 974990, 0, 0, 1, 0, 0, '50637'),
(117964, 0, 0, 0, 1, 69, 0, ''),
(117966, 0, 0, 0, 1, 173, 0, ''),
(117967, 0, 0, 1, 1, 0, 0, ''),
(117968, 0, 0, 0, 1, 173, 0, ''),
(117969, 0, 0, 0, 1, 69, 0, ''),
(117970, 0, 0, 0, 1, 173, 0, ''),
(117971, 0, 0, 1, 1, 0, 0, ''),
(117972, 0, 0, 0, 1, 173, 0, ''),
(117973, 0, 0, 1, 1, 0, 0, ''),
(117974, 0, 0, 1, 1, 0, 0, ''),
(117975, 0, 0, 1, 1, 0, 0, ''),
(117976, 0, 0, 0, 1, 69, 0, '');

-- Patrols, walked back and forth. Point 1 is the first point walked to after a spawn.
DELETE FROM `waypoint_data` WHERE `id`=972760;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(972760, 1, 3735.6233, 5627.295, 37.904884, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 2, 3727.0708, 5621.008, 35.360157, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 3, 3716.102, 5613.9805, 33.349705, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 4, 3708.0173, 5615.569, 32.854954, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 5, 3702.5642, 5621.85, 32.729954, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 6, 3697.0894, 5631.3706, 32.76652, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 7, 3698.5344, 5644.6743, 32.5727, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 8, 3706.4736, 5658.97, 32.38537, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 9, 3698.5344, 5644.6743, 32.5727, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 10, 3697.0894, 5631.3706, 32.76652, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 11, 3702.5642, 5621.85, 32.729954, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 12, 3708.0173, 5615.569, 32.854954, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 13, 3716.102, 5613.9805, 33.349705, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 14, 3727.0708, 5621.008, 35.360157, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 15, 3735.6233, 5627.295, 37.904884, NULL, 0, 0, 0, 0, 0, 100, 0),
(972760, 16, 3744.9258, 5633.081, 40.989113, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=973010;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(973010, 1, 3585.395, 5444.673, 39.85649, NULL, 0, 0, 0, 0, 0, 100, 0),
(973010, 2, 3585.8564, 5453.2485, 38.05815, NULL, 0, 0, 0, 0, 0, 100, 0),
(973010, 3, 3586.3743, 5461.8633, 35.408127, NULL, 0, 0, 0, 0, 0, 100, 0),
(973010, 4, 3585.8564, 5453.2485, 38.05815, NULL, 0, 0, 0, 0, 0, 100, 0),
(973010, 5, 3585.395, 5444.673, 39.85649, NULL, 0, 0, 0, 0, 0, 100, 0),
(973010, 6, 3585.6155, 5433.987, 40.459885, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=973070;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(973070, 1, 3527.3096, 5655.7646, 58.772564, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 2, 3530.0872, 5637.9756, 54.392193, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 3, 3534.6084, 5627.963, 53.575935, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 4, 3539.9807, 5619.0293, 53.436775, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 5, 3546.2002, 5609.5947, 51.524666, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 6, 3550.7021, 5602.6533, 49.200935, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 7, 3560.6536, 5603.6885, 41.43934, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 8, 3567.5864, 5605.285, 35.66488, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 9, 3573.586, 5605.285, 32.70199, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 10, 3581.634, 5597.9746, 31.18537, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 11, 3587.999, 5591.561, 31.307196, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 12, 3596.1738, 5584.1914, 29.254827, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 13, 3587.999, 5591.561, 31.307196, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 14, 3581.634, 5597.9746, 31.18537, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 15, 3573.586, 5605.285, 32.70199, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 16, 3567.5864, 5605.285, 35.66488, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 17, 3560.6536, 5603.6885, 41.43934, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 18, 3550.7021, 5602.6533, 49.200935, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 19, 3546.2002, 5609.5947, 51.524666, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 20, 3539.9807, 5619.0293, 53.436775, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 21, 3534.6084, 5627.963, 53.575935, NULL, 0, 0, 0, 0, 0, 100, 0),
(973070, 22, 3530.0872, 5637.9756, 54.392193, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=973180;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(973180, 1, 3586.8057, 5593.127, 31.129827, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 2, 3578.9387, 5601.566, 31.54183, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 3, 3564.6072, 5602.5376, 37.98487, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 4, 3555.003, 5601.3696, 45.997078, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 5, 3548.6287, 5599.8247, 50.497856, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 6, 3543.4573, 5613.289, 52.618904, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 7, 3535.345, 5628.0996, 53.575935, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 8, 3526.872, 5643.9727, 55.897564, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 9, 3535.345, 5628.0996, 53.575935, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 10, 3543.4573, 5613.289, 52.618904, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 11, 3548.6287, 5599.8247, 50.497856, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 12, 3555.003, 5601.3696, 45.997078, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 13, 3564.6072, 5602.5376, 37.98487, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 14, 3578.9387, 5601.566, 31.54183, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 15, 3586.8057, 5593.127, 31.129827, NULL, 0, 0, 0, 0, 0, 100, 0),
(973180, 16, 3592.6128, 5587.148, 30.277533, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=973190;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(973190, 1, 3517.615, 5510.972, 65.02867, NULL, 0, 0, 0, 0, 0, 100, 0),
(973190, 2, 3517.0703, 5501.99, 63.428577, NULL, 0, 0, 0, 0, 0, 100, 0),
(973190, 3, 3518.1223, 5485.3794, 59.057228, NULL, 0, 0, 0, 0, 0, 100, 0),
(973190, 4, 3522.7874, 5476, 55.887794, NULL, 0, 0, 0, 0, 0, 100, 0),
(973190, 5, 3518.1223, 5485.3794, 59.057228, NULL, 0, 0, 0, 0, 0, 100, 0),
(973190, 6, 3517.0703, 5501.99, 63.428577, NULL, 0, 0, 0, 0, 0, 100, 0),
(973190, 7, 3517.615, 5510.972, 65.02867, NULL, 0, 0, 0, 0, 0, 100, 0),
(973190, 8, 3521.3096, 5518.6274, 65.481674, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=973220;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(973220, 1, 3557.958, 5461.25, 32.605106, NULL, 0, 0, 0, 0, 0, 100, 0),
(973220, 2, 3561.386, 5473.793, 30.197773, NULL, 0, 0, 0, 0, 0, 100, 0),
(973220, 3, 3564.1218, 5486.1284, 28.06792, NULL, 0, 0, 0, 0, 0, 100, 0),
(973220, 4, 3570.3608, 5499.623, 26.98113, NULL, 0, 0, 0, 0, 0, 100, 0),
(973220, 5, 3575.2825, 5511.9414, 26.94109, NULL, 0, 0, 0, 0, 0, 100, 0),
(973220, 6, 3582.943, 5519.652, 26.94337, NULL, 0, 0, 0, 0, 0, 100, 0),
(973220, 7, 3597.3792, 5520.971, 26.93758, NULL, 0, 0, 0, 0, 0, 100, 0),
(973220, 8, 3582.943, 5519.652, 26.94337, NULL, 0, 0, 0, 0, 0, 100, 0),
(973220, 9, 3575.2825, 5511.9414, 26.94109, NULL, 0, 0, 0, 0, 0, 100, 0),
(973220, 10, 3570.3608, 5499.623, 26.98113, NULL, 0, 0, 0, 0, 0, 100, 0),
(973220, 11, 3564.1218, 5486.1284, 28.06792, NULL, 0, 0, 0, 0, 0, 100, 0),
(973220, 12, 3561.386, 5473.793, 30.197773, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=973260;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(973260, 1, 3505.9387, 5645.901, 62.452007, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 2, 3505.9954, 5635.619, 63.935772, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 3, 3503.6418, 5628.4805, 64.50734, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 4, 3502.5093, 5621.2095, 64.63185, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 5, 3505.6807, 5611.7715, 63.60695, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 6, 3513.8762, 5606.8535, 63.14174, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 7, 3520.9583, 5599.072, 62.425835, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 8, 3526.8562, 5589.065, 61.96807, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 9, 3526.894, 5567.2285, 62.803864, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 10, 3528.5386, 5553.2046, 63.56326, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 11, 3530.6484, 5540.2803, 65.35821, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 12, 3527.6338, 5519.506, 64.78806, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 13, 3530.6484, 5540.2803, 65.35821, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 14, 3528.5386, 5553.2046, 63.56326, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 15, 3526.894, 5567.2285, 62.803864, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 16, 3526.8562, 5589.065, 61.96807, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 17, 3520.9583, 5599.072, 62.425835, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 18, 3513.8762, 5606.8535, 63.14174, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 19, 3505.6807, 5611.7715, 63.60695, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 20, 3502.5093, 5621.2095, 64.63185, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 21, 3503.6418, 5628.4805, 64.50734, NULL, 0, 0, 0, 0, 0, 100, 0),
(973260, 22, 3505.9954, 5635.619, 63.935772, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=973310;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(973310, 1, 3690.0986, 5526.772, 39.823822, NULL, 0, 0, 0, 0, 0, 100, 0),
(973310, 2, 3685.9072, 5546.087, 38.100586, NULL, 0, 0, 0, 0, 0, 100, 0),
(973310, 3, 3678.8604, 5555.5425, 36.48816, NULL, 0, 0, 0, 0, 0, 100, 0),
(973310, 4, 3674.716, 5568.044, 34.702503, NULL, 0, 0, 0, 0, 0, 100, 0),
(973310, 5, 3674.3682, 5584.944, 32.810833, NULL, 0, 0, 0, 0, 0, 100, 0),
(973310, 6, 3664.7712, 5602.22, 32.70761, NULL, 0, 0, 0, 0, 0, 100, 0),
(973310, 7, 3652.7378, 5615.2295, 33.319443, NULL, 0, 0, 0, 0, 0, 100, 0),
(973310, 8, 3664.7712, 5602.22, 32.70761, NULL, 0, 0, 0, 0, 0, 100, 0),
(973310, 9, 3674.3682, 5584.944, 32.810833, NULL, 0, 0, 0, 0, 0, 100, 0),
(973310, 10, 3674.716, 5568.044, 34.702503, NULL, 0, 0, 0, 0, 0, 100, 0),
(973310, 11, 3678.8604, 5555.5425, 36.48816, NULL, 0, 0, 0, 0, 0, 100, 0),
(973310, 12, 3685.9072, 5546.087, 38.100586, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=974990;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(974990, 1, 3522.518, 5556.9556, 64.00821, NULL, 0, 0, 0, 0, 0, 100, 0),
(974990, 2, 3523.1125, 5570.0054, 63.081955, NULL, 0, 0, 0, 0, 0, 100, 0),
(974990, 3, 3524.456, 5582.712, 62.732285, NULL, 0, 0, 0, 0, 0, 100, 0),
(974990, 4, 3525.538, 5593.2944, 61.991264, NULL, 0, 0, 0, 0, 0, 100, 0),
(974990, 5, 3520.2708, 5601.1255, 62.511856, NULL, 0, 0, 0, 0, 0, 100, 0),
(974990, 6, 3525.538, 5593.2944, 61.991264, NULL, 0, 0, 0, 0, 0, 100, 0),
(974990, 7, 3524.456, 5582.712, 62.732285, NULL, 0, 0, 0, 0, 0, 100, 0),
(974990, 8, 3523.1125, 5570.0054, 63.081955, NULL, 0, 0, 0, 0, 0, 100, 0),
(974990, 9, 3522.518, 5556.9556, 64.00821, NULL, 0, 0, 0, 0, 0, 100, 0),
(974990, 10, 3527.5356, 5548.9165, 64.266846, NULL, 0, 0, 0, 0, 0, 100, 0);

-- Spawns with their own rows run them on top of the entry script (CREATURE_FLAG_EXTRA_DONT_OVERRIDE_ENTRY_SAI)
UPDATE `creature_template` SET `AIName`='SmartAI', `flags_extra`=`flags_extra`|134217728 WHERE `entry` IN (25353, 25355);

-- Hunters spawn with their weapon away and keep it drawn once they have fought.
-- Only those posted near a Mage Hunter Target channel into it.
DELETE FROM `smart_scripts` WHERE `entryorguid`=25353 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25353, 0, 0, 0, 0, 0, 100, 0, 0, 1000, 12500, 15500, 0, 0, 11, 50658, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - In Combat - Cast ''Focus Beam'''),
(25353, 0, 1, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - On Respawn - Set Sheath Unarmed'),
(25353, 0, 2, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - On Aggro - Set Sheath Melee');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-97279, -97286, -97287, -97297, -97300, -97302, -97303, -97305, -97314, -97315, -97317, -97320, -97321, -97323, -97329, -97332) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-97279, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97286, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97287, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97297, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97300, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97302, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97303, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97305, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97314, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97315, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97317, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97320, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97321, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97323, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97329, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel'''),
(-97332, 0, 1000, 0, 1, 0, 100, 0, 15000, 20000, 16000, 20000, 0, 0, 11, 45465, 0, 0, 0, 0, 0, 19, 24862, 60, 0, 0, 0, 0, 0, 0, 'Beryl Treasure Hunter - Out of Combat - Cast ''Mage Hunter Channel''');

-- Hounds walk up to a trapped spirit every ~25 s and swipe at it; the patrolling one stops on its path and swipes
DELETE FROM `smart_scripts` WHERE `entryorguid`=25355 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25355, 0, 0, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Beryl Hound - On Reset - Set Run Off'),
(25355, 0, 1, 0, 34, 0, 100, 0, 8, 1, 0, 0, 0, 0, 80, 2535500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Beryl Hound - On Reached Point 1 - Run Script');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-97484, -97485, -97488, -97491, -97493, -97494, -97495, -97496, -97498, -97499, -97500) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-97484, 0, 1000, 0, 1, 0, 100, 0, 20000, 30000, 21000, 31000, 0, 0, 69, 1, 0, 0, 2, 0, 0, 19, 25321, 45, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Out of Combat - Move To Closest Creature ''Kaskala Craftsman'''),
(-97485, 0, 1000, 0, 1, 0, 100, 0, 20000, 30000, 21000, 31000, 0, 0, 69, 1, 0, 0, 2, 0, 0, 19, 25321, 45, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Out of Combat - Move To Closest Creature ''Kaskala Craftsman'''),
(-97488, 0, 1000, 0, 1, 0, 100, 0, 20000, 30000, 21000, 31000, 0, 0, 69, 1, 0, 0, 2, 0, 0, 19, 25321, 45, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Out of Combat - Move To Closest Creature ''Kaskala Craftsman'''),
(-97491, 0, 1000, 0, 1, 0, 100, 0, 20000, 30000, 21000, 31000, 0, 0, 69, 1, 0, 0, 2, 0, 0, 19, 25322, 45, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Out of Combat - Move To Closest Creature ''Kaskala Shaman'''),
(-97493, 0, 1000, 0, 1, 0, 100, 0, 20000, 30000, 21000, 31000, 0, 0, 69, 1, 0, 0, 2, 0, 0, 19, 25321, 45, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Out of Combat - Move To Closest Creature ''Kaskala Craftsman'''),
(-97494, 0, 1000, 0, 1, 0, 100, 0, 20000, 30000, 21000, 31000, 0, 0, 69, 1, 0, 0, 2, 0, 0, 19, 25322, 45, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Out of Combat - Move To Closest Creature ''Kaskala Shaman'''),
(-97495, 0, 1000, 0, 1, 0, 100, 0, 20000, 30000, 21000, 31000, 0, 0, 69, 1, 0, 0, 2, 0, 0, 19, 25321, 45, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Out of Combat - Move To Closest Creature ''Kaskala Craftsman'''),
(-97496, 0, 1000, 0, 1, 0, 100, 0, 20000, 30000, 21000, 31000, 0, 0, 69, 1, 0, 0, 2, 0, 0, 19, 25321, 45, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Out of Combat - Move To Closest Creature ''Kaskala Craftsman'''),
(-97498, 0, 1000, 0, 1, 0, 100, 0, 20000, 30000, 21000, 31000, 0, 0, 69, 1, 0, 0, 2, 0, 0, 19, 25321, 45, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Out of Combat - Move To Closest Creature ''Kaskala Craftsman'''),
(-97499, 0, 1000, 0, 1, 0, 100, 0, 20000, 30000, 21000, 31000, 0, 0, 80, 2535501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Out of Combat - Run Script'),
(-97500, 0, 1000, 0, 1, 0, 100, 0, 20000, 30000, 21000, 31000, 0, 0, 69, 1, 0, 0, 2, 0, 0, 19, 25321, 45, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Out of Combat - Move To Closest Creature ''Kaskala Craftsman''');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2535500, 2535501) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2535500, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 7500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Actionlist - Pause Movement'),
(2535500, 9, 1, 0, 0, 0, 100, 0, 2700, 4600, 0, 0, 0, 0, 5, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Actionlist - Play Emote 35'),
(2535501, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 6400, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Actionlist - Pause Movement'),
(2535501, 9, 1, 0, 0, 0, 100, 0, 1600, 1600, 0, 0, 0, 0, 5, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Beryl Hound - Actionlist - Play Emote 35');

-- Trapped Shamans channel while they wait
DELETE FROM `smart_scripts` WHERE `entryorguid`=25322 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25322, 0, 0, 0, 25, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Kaskala Shaman - On Reset - Set Event Phase 1'),
(25322, 0, 1, 0, 8, 1, 100, 512, 45504, 0, 0, 0, 0, 0, 80, 2532200, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Kaskala Shaman - On Spellhit ''Free Kaskala Spirit'' - Run Script'),
(25322, 0, 2, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 28892, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Kaskala Shaman - On Reset - Cast ''Nature Channeling''');

-- Tuskarr Ritual Objects: every spot spawns either model, so each spot is a pool of the two
UPDATE `gameobject` SET `VerifiedBuild`=54261 WHERE `id`=187670 AND `guid` IN (56047, 56048, 56049, 56050, 56051, 56052, 56053, 56054, 56056, 56057, 56058, 56063);
UPDATE `gameobject` SET `VerifiedBuild`=53788 WHERE `id`=187670 AND `guid` IN (56055, 56060);
UPDATE `gameobject` SET `VerifiedBuild`=53622 WHERE `id`=187670 AND `guid`=56059;
UPDATE `gameobject` SET `VerifiedBuild`=54261 WHERE `id`=187671 AND `guid` IN (56080, 56081, 56082, 56083, 56084, 56085, 56086, 56088, 56089, 56090, 56091, 56092, 56093, 56094, 56095, 56096, 56097);
UPDATE `gameobject` SET `VerifiedBuild`=53788 WHERE `id`=187671 AND `guid`=56087;
DELETE FROM `gameobject` WHERE `id`=187670 AND `guid` IN (50159, 50166, 50167, 50195, 50197, 50199, 50200, 50203, 50204, 50208, 50209, 50210, 50211, 50212, 50217, 50218, 50221);
DELETE FROM `gameobject` WHERE `id`=187671 AND `guid` IN (50162, 50163, 50164, 50165, 50194, 50196, 50198, 50201, 50202, 50205, 50213, 50216, 50219, 50220);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `VerifiedBuild`, `Comment`) VALUES
(50159, 187670, 571, 0, 0, 1, 1, 3491.778, 5641.196, 64.31138, 6.003934, 0, 0, -0.13917255, 0.9902682, 300, 100, 1, '', 54261, NULL),
(50220, 187671, 571, 0, 0, 1, 1, 3496.4392, 5676.1943, 60.704388, 0.5235979, 0, 0, 0.25881863, 0.96592593, 300, 100, 1, '', 54261, NULL),
(50221, 187670, 571, 0, 0, 1, 1, 3508.2573, 5619.4424, 64.42379, 3.47321, 0, 0, -0.9862852, 0.1650499, 300, 100, 1, '', 54261, NULL),
(50162, 187671, 571, 0, 0, 1, 1, 3527.2354, 5482.359, 55.60384, 3.735006, 0, 0, -0.95630455, 0.29237235, 300, 100, 1, '', 54261, NULL),
(50163, 187671, 571, 0, 0, 1, 1, 3541.0898, 5549.351, 64.45671, 1.6929693, 0, 0, 0.7489557, 0.66262007, 300, 100, 1, '', 54261, NULL),
(50164, 187671, 571, 0, 0, 1, 1, 3544.1296, 5481.481, 28.622484, 4.904376, 0, 0, -0.6360779, 0.77162486, 300, 100, 1, '', 54261, NULL),
(50165, 187671, 571, 0, 0, 1, 1, 3549.1367, 5524.1377, 26.947323, 2.0769393, 0, 0, 0.86162853, 0.5075394, 300, 100, 1, '', 54261, NULL),
(50166, 187670, 571, 0, 0, 1, 1, 3562.3486, 5689.443, 68.28248, 5.375615, 0, 0, -0.4383707, 0.89879423, 300, 100, 1, '', 54261, NULL),
(50167, 187670, 571, 0, 0, 1, 1, 3574.4978, 5614.4243, 31.624857, 5.270896, 0, 0, -0.48480892, 0.8746201, 300, 100, 1, '', 54261, NULL),
(50194, 187671, 571, 0, 0, 1, 1, 3583.0334, 5567.062, 26.937586, 6.073746, 0, 0, -0.10452843, 0.9945219, 300, 100, 1, '', 54261, NULL),
(50195, 187670, 571, 0, 0, 1, 1, 3587.464, 5490.471, 27.979624, 3.2986872, 0, 0, -0.9969168, 0.07846643, 300, 100, 1, '', 53788, NULL),
(50196, 187671, 571, 0, 0, 1, 1, 3588.0032, 5528.82, 26.945429, 5.4279747, 0, 0, -0.41469288, 0.90996146, 300, 100, 1, '', 53788, NULL),
(50197, 187670, 571, 0, 0, 1, 1, 3604.2915, 5553.496, 27.083055, 2.740162, 0, 0, 0.9799242, 0.19937038, 300, 100, 1, '', 53788, NULL),
(50198, 187671, 571, 0, 0, 1, 1, 3609.4834, 5697.264, 68.123474, 3.892087, 0, 0, -0.93041706, 0.3665025, 300, 100, 1, '', 54261, NULL),
(50199, 187670, 571, 0, 0, 1, 1, 3616.754, 5546.52, 27.721354, 0.2967052, 0, 0, 0.14780903, 0.98901594, 300, 100, 1, '', 53788, NULL),
(50200, 187670, 571, 0, 0, 1, 1, 3617.4563, 5512.385, 32.734634, 0.31415844, 0, 0, 0.15643406, 0.98768836, 300, 100, 1, '', 54261, NULL),
(50201, 187671, 571, 0, 0, 1, 1, 3629.1667, 5633.739, 30.039738, 0.5410506, 0, 0, 0.26723766, 0.9636307, 300, 100, 1, '', 54261, NULL),
(50202, 187671, 571, 0, 0, 1, 1, 3631.2961, 5591.4507, 33.43255, 6.1261063, 0, 0, -0.078458786, 0.99691737, 300, 100, 1, '', 54261, NULL),
(50203, 187670, 571, 0, 0, 1, 1, 3642.5244, 5694.0444, 66.25266, 4.3284197, 0, 0, -0.8290367, 0.55919415, 300, 100, 1, '', 53788, NULL),
(50204, 187670, 571, 0, 0, 1, 1, 3657.1282, 5507.589, 33.28687, 2.5481794, 0, 0, 0.95630455, 0.29237235, 300, 100, 1, '', 54261, NULL),
(50205, 187671, 571, 0, 0, 1, 1, 3659.3582, 5605.3857, 34.13671, 5.4803343, 0, 0, -0.39073086, 0.920505, 300, 100, 1, '', 54261, NULL),
(50208, 187670, 571, 0, 0, 1, 1, 3668.0813, 5540.9595, 32.78952, 4.6949368, 0, 0, -0.71325016, 0.70090955, 300, 100, 1, '', 54261, NULL),
(50209, 187670, 571, 0, 0, 1, 1, 3673.2856, 5716.436, 65.19155, 4.3284197, 0, 0, -0.8290367, 0.55919415, 300, 100, 1, '', 54261, NULL),
(50210, 187670, 571, 0, 0, 1, 1, 3696.1775, 5656.2285, 32.54824, 5.497789, 0, 0, -0.3826828, 0.9238798, 300, 100, 1, '', 53788, NULL),
(50211, 187670, 571, 0, 0, 1, 1, 3696.3577, 5552.007, 36.066807, 0.78539675, 0, 0, 0.3826828, 0.9238798, 300, 100, 1, '', 53622, NULL),
(50212, 187670, 571, 0, 0, 1, 1, 3697.222, 5607.519, 34.250362, 0.22689247, 0, 0, 0.11320305, 0.9935719, 300, 100, 1, '', 53622, NULL),
(50213, 187671, 571, 0, 0, 1, 1, 3713.9458, 5729.068, 62.172657, 3.42085, 0, 0, -0.99026775, 0.13917536, 300, 100, 1, '', 54261, NULL),
(50216, 187671, 571, 0, 0, 1, 1, 3722.3555, 5673.473, 32.26652, 4.537859, 0, 0, -0.76604366, 0.6427886, 300, 100, 1, '', 54261, NULL),
(50217, 187670, 571, 0, 0, 1, 1, 3736.862, 5652.499, 41.580257, 0.13962449, 0, 0, 0.069755554, 0.99756414, 300, 100, 1, '', 54261, NULL),
(50218, 187670, 571, 0, 0, 1, 1, 3741.5356, 5524.6704, 39.697697, 1.9198616, 0, 0, 0.8191519, 0.5735767, 300, 100, 1, '', 53788, NULL),
(50219, 187671, 571, 0, 0, 1, 1, 3745.0872, 5604.4077, 39.385574, 2.2689254, 0, 0, 0.9063072, 0.4226195, 300, 100, 1, '', 54261, NULL);
DELETE FROM `pool_template` WHERE `entry` IN (1551, 1552, 1553, 1554, 1555, 1556, 1557, 1558, 1559, 1560, 1561, 1562, 1563, 1564, 1565, 1566, 1567, 1568, 1569, 1570, 1571, 1572, 1573, 1574, 1575, 1576, 1577, 1578, 1579, 1580, 1581, 1582);
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(1551, 1, 'Coldrock Quarry - Tuskarr Ritual Object 1/32'),
(1552, 1, 'Coldrock Quarry - Tuskarr Ritual Object 2/32'),
(1553, 1, 'Coldrock Quarry - Tuskarr Ritual Object 3/32'),
(1554, 1, 'Coldrock Quarry - Tuskarr Ritual Object 4/32'),
(1555, 1, 'Coldrock Quarry - Tuskarr Ritual Object 5/32'),
(1556, 1, 'Coldrock Quarry - Tuskarr Ritual Object 6/32'),
(1557, 1, 'Coldrock Quarry - Tuskarr Ritual Object 7/32'),
(1558, 1, 'Coldrock Quarry - Tuskarr Ritual Object 8/32'),
(1559, 1, 'Coldrock Quarry - Tuskarr Ritual Object 9/32'),
(1560, 1, 'Coldrock Quarry - Tuskarr Ritual Object 10/32'),
(1561, 1, 'Coldrock Quarry - Tuskarr Ritual Object 11/32'),
(1562, 1, 'Coldrock Quarry - Tuskarr Ritual Object 12/32'),
(1563, 1, 'Coldrock Quarry - Tuskarr Ritual Object 13/32'),
(1564, 1, 'Coldrock Quarry - Tuskarr Ritual Object 14/32'),
(1565, 1, 'Coldrock Quarry - Tuskarr Ritual Object 15/32'),
(1566, 1, 'Coldrock Quarry - Tuskarr Ritual Object 16/32'),
(1567, 1, 'Coldrock Quarry - Tuskarr Ritual Object 17/32'),
(1568, 1, 'Coldrock Quarry - Tuskarr Ritual Object 18/32'),
(1569, 1, 'Coldrock Quarry - Tuskarr Ritual Object 19/32'),
(1570, 1, 'Coldrock Quarry - Tuskarr Ritual Object 20/32'),
(1571, 1, 'Coldrock Quarry - Tuskarr Ritual Object 21/32'),
(1572, 1, 'Coldrock Quarry - Tuskarr Ritual Object 22/32'),
(1573, 1, 'Coldrock Quarry - Tuskarr Ritual Object 23/32'),
(1574, 1, 'Coldrock Quarry - Tuskarr Ritual Object 24/32'),
(1575, 1, 'Coldrock Quarry - Tuskarr Ritual Object 25/32'),
(1576, 1, 'Coldrock Quarry - Tuskarr Ritual Object 26/32'),
(1577, 1, 'Coldrock Quarry - Tuskarr Ritual Object 27/32'),
(1578, 1, 'Coldrock Quarry - Tuskarr Ritual Object 28/32'),
(1579, 1, 'Coldrock Quarry - Tuskarr Ritual Object 29/32'),
(1580, 1, 'Coldrock Quarry - Tuskarr Ritual Object 30/32'),
(1581, 1, 'Coldrock Quarry - Tuskarr Ritual Object 31/32'),
(1582, 1, 'Coldrock Quarry - Tuskarr Ritual Object 32/32');
DELETE FROM `pool_gameobject` WHERE `guid` IN (50159, 50162, 50163, 50164, 50165, 50166, 50167, 50194, 50195, 50196, 50197, 50198, 50199, 50200, 50201, 50202, 50203, 50204, 50205, 50208, 50209, 50210, 50211, 50212, 50213, 50216, 50217, 50218, 50219, 50220, 50221, 56047, 56048, 56049, 56050, 56051, 56052, 56053, 56054, 56055, 56056, 56057, 56058, 56059, 56060, 56063, 56080, 56081, 56082, 56083, 56084, 56085, 56086, 56087, 56088, 56089, 56090, 56091, 56092, 56093, 56094, 56095, 56096, 56097);
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(50159, 1551, 0, 'Tuskarr Ritual Object (187670)'),
(56095, 1551, 0, 'Tuskarr Ritual Object (187671)'),
(56050, 1552, 0, 'Tuskarr Ritual Object (187670)'),
(50220, 1552, 0, 'Tuskarr Ritual Object (187671)'),
(50221, 1553, 0, 'Tuskarr Ritual Object (187670)'),
(56096, 1553, 0, 'Tuskarr Ritual Object (187671)'),
(56059, 1554, 0, 'Tuskarr Ritual Object (187670)'),
(50162, 1554, 0, 'Tuskarr Ritual Object (187671)'),
(56060, 1555, 0, 'Tuskarr Ritual Object (187670)'),
(50163, 1555, 0, 'Tuskarr Ritual Object (187671)'),
(56052, 1556, 0, 'Tuskarr Ritual Object (187670)'),
(50164, 1556, 0, 'Tuskarr Ritual Object (187671)'),
(56056, 1557, 0, 'Tuskarr Ritual Object (187670)'),
(50165, 1557, 0, 'Tuskarr Ritual Object (187671)'),
(50166, 1558, 0, 'Tuskarr Ritual Object (187670)'),
(56084, 1558, 0, 'Tuskarr Ritual Object (187671)'),
(50167, 1559, 0, 'Tuskarr Ritual Object (187670)'),
(56094, 1559, 0, 'Tuskarr Ritual Object (187671)'),
(56058, 1560, 0, 'Tuskarr Ritual Object (187670)'),
(50194, 1560, 0, 'Tuskarr Ritual Object (187671)'),
(50195, 1561, 0, 'Tuskarr Ritual Object (187670)'),
(56091, 1561, 0, 'Tuskarr Ritual Object (187671)'),
(56057, 1562, 0, 'Tuskarr Ritual Object (187670)'),
(50196, 1562, 0, 'Tuskarr Ritual Object (187671)'),
(50197, 1563, 0, 'Tuskarr Ritual Object (187670)'),
(56093, 1563, 0, 'Tuskarr Ritual Object (187671)'),
(56049, 1564, 0, 'Tuskarr Ritual Object (187670)'),
(50198, 1564, 0, 'Tuskarr Ritual Object (187671)'),
(50199, 1565, 0, 'Tuskarr Ritual Object (187670)'),
(56092, 1565, 0, 'Tuskarr Ritual Object (187671)'),
(50200, 1566, 0, 'Tuskarr Ritual Object (187670)'),
(56087, 1566, 0, 'Tuskarr Ritual Object (187671)'),
(56053, 1567, 0, 'Tuskarr Ritual Object (187670)'),
(50201, 1567, 0, 'Tuskarr Ritual Object (187671)'),
(56055, 1568, 0, 'Tuskarr Ritual Object (187670)'),
(50202, 1568, 0, 'Tuskarr Ritual Object (187671)'),
(50203, 1569, 0, 'Tuskarr Ritual Object (187670)'),
(56097, 1569, 0, 'Tuskarr Ritual Object (187671)'),
(50204, 1570, 0, 'Tuskarr Ritual Object (187670)'),
(56080, 1570, 0, 'Tuskarr Ritual Object (187671)'),
(56054, 1571, 0, 'Tuskarr Ritual Object (187670)'),
(50205, 1571, 0, 'Tuskarr Ritual Object (187671)'),
(50208, 1572, 0, 'Tuskarr Ritual Object (187670)'),
(56088, 1572, 0, 'Tuskarr Ritual Object (187671)'),
(50209, 1573, 0, 'Tuskarr Ritual Object (187670)'),
(56083, 1573, 0, 'Tuskarr Ritual Object (187671)'),
(50210, 1574, 0, 'Tuskarr Ritual Object (187670)'),
(56086, 1574, 0, 'Tuskarr Ritual Object (187671)'),
(50211, 1575, 0, 'Tuskarr Ritual Object (187670)'),
(56090, 1575, 0, 'Tuskarr Ritual Object (187671)'),
(50212, 1576, 0, 'Tuskarr Ritual Object (187670)'),
(56089, 1576, 0, 'Tuskarr Ritual Object (187671)'),
(56063, 1577, 0, 'Tuskarr Ritual Object (187670)'),
(56082, 1577, 0, 'Tuskarr Ritual Object (187671)'),
(56048, 1578, 0, 'Tuskarr Ritual Object (187670)'),
(50213, 1578, 0, 'Tuskarr Ritual Object (187671)'),
(56047, 1579, 0, 'Tuskarr Ritual Object (187670)'),
(50216, 1579, 0, 'Tuskarr Ritual Object (187671)'),
(50217, 1580, 0, 'Tuskarr Ritual Object (187670)'),
(56085, 1580, 0, 'Tuskarr Ritual Object (187671)'),
(50218, 1581, 0, 'Tuskarr Ritual Object (187670)'),
(56081, 1581, 0, 'Tuskarr Ritual Object (187671)'),
(56051, 1582, 0, 'Tuskarr Ritual Object (187670)'),
(50219, 1582, 0, 'Tuskarr Ritual Object (187671)');
