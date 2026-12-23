-- DB update 2026_12_17_07 -> 2026_12_17_08
-- Isle of Spears (Howling Fjord) rebuilt from sniffs: Kamagua Turtle Riders, the bridge Slaver, the Refugees,
-- Frostwing Chimaeras, Island Shoveltusks and the Spearfang Worgs' hunt, Forlorn Souls and Black Conrad's Ghost.

-- Kamagua Turtle Rider 29966: two stand on the Kamagua pier; one rides out and back through the village
-- (16 nodes, ~1 s turn at each end, one rider at a time; 137 WotLK Classic 3.4.x sniffs).
UPDATE `creature` SET `position_x`=712.87, `position_y`=-2904.63, `position_z`=8.55, `orientation`=3.5053, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=29966 AND `guid`=97656; -- Kamagua Turtle Rider (was 695, -2917, wander 5)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=29966 AND `guid`=97658; -- Kamagua Turtle Rider (was 767, -2969, wander 0)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=29966 AND `guid`=97659; -- Kamagua Turtle Rider (was 788, -2964, wander 0)

-- Northsea Slaver 104868 walks the rope bridge end to end (~1 s turn at each end) instead of wandering on it.
UPDATE `creature` SET `position_x`=408.14, `position_y`=-3148.5, `position_z`=64.69, `orientation`=4.9661, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24676 AND `guid`=104868; -- Northsea Slaver (was 422, -3211, wander 5)

-- Refugee 24754: three stand inside the shore building. A file of three spawns together on the hill (CO2 every
-- 135-167 s) and walks down into that building: all three start at once, stop ~13.7 s at the top of the slope
-- (leader at the edge, the others ~5 and ~9 yd behind), enter the building at ~57-60 s and walk around in it.
-- When the leader's walk ends (~78 s) it despawns all three, so they respawn together. Each walker has its own
-- sniffed track (WotLK Classic 3.4.x, ~190 walks); the leader's sparse nodes are filled in with the points the
-- others steer through, so no leg cuts the slope or the doorway. The three wanderers AC had in the building and
-- the one on the slope do not exist.
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24754 AND `guid`=112717; -- Refugee (was 783, -2985, wander 0)
UPDATE `creature` SET `position_x`=779.644, `position_y`=-2992.75, `position_z`=19.3409, `orientation`=1.0123, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24754 AND `guid`=112718; -- Refugee (was 781, -2978, wander 5)
UPDATE `creature` SET `position_x`=779.234, `position_y`=-3002.29, `position_z`=22.2942, `orientation`=1.1345, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24754 AND `guid`=112721; -- Refugee (was 773, -2962, wander 5)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24754 AND `guid`=112688; -- Refugee (was 703, -2929, wander 0)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24754 AND `guid`=112689; -- Refugee (was 697, -2936, wander 0)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24754 AND `guid`=112690; -- Refugee (was 736, -2923, wander 0)
DELETE FROM `creature` WHERE `id`=24754 AND `guid` IN (112714, 112715, 112716, 112722);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=24754;
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (-112717, -112718, -112721));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-112717, 0, 0, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1127170, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Refugee - On Respawn - Start Path 1127170'),
(-112717, 0, 1, 2, 109, 0, 100, 0, 0, 1127170, 0, 0, 0, 0, 41, 1000, 73, 0, 0, 0, 0, 10, 112718, 24754, 0, 0, 0, 0, 0, 0, 'Refugee - On Path 1127170 Finished - Despawn Refugee 112718 In 1000 ms (Respawn 73 s)'),
(-112717, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 1000, 73, 0, 0, 0, 0, 10, 112721, 24754, 0, 0, 0, 0, 0, 0, 'Refugee - On Link - Despawn Refugee 112721 In 1000 ms (Respawn 73 s)'),
(-112717, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 1000, 73, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Refugee - On Link - Despawn Self In 1000 ms (Respawn 73 s)'),
(-112718, 0, 0, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1127180, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Refugee - On Respawn - Start Path 1127180'),
(-112721, 0, 0, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1127210, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Refugee - On Respawn - Start Path 1127210');

-- Frostwing Chimaera 24673: AC had all 33 wandering. Sniffs (12.0.x, 9.1.5 and 3.4.x) show 11 flying a closed
-- loop (~5 yd/s; the creation spline every sighting carries), 6 patrolling out and back at walk speed
-- (3.5 yd/s, flying; one of them on a small closed loop), and 17 wandering (wander centres = CO2 points, or the
-- median of each spawn's move destinations where no CO2 was seen). One wanderer has no AC spawn.
UPDATE `creature` SET `position_x`=897.45, `position_y`=-3012.54, `position_z`=46.1, `orientation`=3.4412, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24673 AND `guid`=104598; -- Frostwing Chimaera (was 886, -3011, wander 5)
UPDATE `creature` SET `position_x`=1005.61, `position_y`=-3122.78, `position_z`=64.02, `orientation`=1.6391, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24673 AND `guid`=104599; -- Frostwing Chimaera (was 1026, -3111, wander 5)
UPDATE `creature` SET `position_x`=494.58, `position_y`=-3045.22, `position_z`=99.03, `orientation`=4.1698, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24673 AND `guid`=104531; -- Frostwing Chimaera (was 492, -3056, wander 5)
UPDATE `creature` SET `position_x`=500.999, `position_y`=-2987.95, `position_z`=33.8748, `orientation`=2.81, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104601; -- Frostwing Chimaera (was 914, -3189, wander 5)
UPDATE `creature` SET `position_x`=284.92, `position_y`=-3089.5, `position_z`=55.69, `orientation`=2.0178, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24673 AND `guid`=104530; -- Frostwing Chimaera (was 285, -3090, wander 5)
UPDATE `creature` SET `position_x`=349.58, `position_y`=-3013.27, `position_z`=95.47, `orientation`=2.2851, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24673 AND `guid`=104583; -- Frostwing Chimaera (was 349, -3014, wander 5)
UPDATE `creature` SET `position_x`=960.2, `position_y`=-2969.99, `position_z`=91.45, `orientation`=4.4289, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=53788, `CreateObject`=1 WHERE `id`=24673 AND `guid`=104582; -- Frostwing Chimaera (was 971, -2949, wander 5)
UPDATE `creature` SET `position_x`=311.1, `position_y`=-3041.87, `position_z`=34.7584, `orientation`=1.582, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104594; -- Frostwing Chimaera (was 277, -3069, wander 5)
UPDATE `creature` SET `position_x`=1014.55, `position_y`=-2992.34, `position_z`=84.16, `orientation`=5.5709, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24673 AND `guid`=104580; -- Frostwing Chimaera (was 1013, -2973, wander 5)
UPDATE `creature` SET `position_x`=964.714, `position_y`=-2929.37, `position_z`=60.5366, `orientation`=0.8729, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104579; -- Frostwing Chimaera (was 1036, -2981, wander 5)
UPDATE `creature` SET `position_x`=922.601, `position_y`=-3203.32, `position_z`=34.0376, `orientation`=4.305, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104597; -- Frostwing Chimaera (was 917, -3183, wander 5)
UPDATE `creature` SET `position_x`=480.542, `position_y`=-2994.58, `position_z`=34.0575, `orientation`=5.62, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104612; -- Frostwing Chimaera (was 486, -3001, wander 5)
UPDATE `creature` SET `position_x`=368.99, `position_y`=-2994.9, `position_z`=67.5243, `orientation`=5.2412, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104589; -- Frostwing Chimaera (was 376, -3007, wander 5)
UPDATE `creature` SET `position_x`=455.893, `position_y`=-3077.46, `position_z`=61.4122, `orientation`=0.2302, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104581; -- Frostwing Chimaera (was 473, -3067, wander 5)
UPDATE `creature` SET `position_x`=341.647, `position_y`=-3096.49, `position_z`=55.0875, `orientation`=0.7205, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104595; -- Frostwing Chimaera (was 342, -3079, wander 5)
UPDATE `creature` SET `position_x`=981.308, `position_y`=-3051.93, `position_z`=58.0665, `orientation`=5.604, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=49822, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104608; -- Frostwing Chimaera (was 1012, -3076, wander 5)
UPDATE `creature` SET `position_x`=304.585, `position_y`=-3085.75, `position_z`=34.8075, `orientation`=5.6159, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104592; -- Frostwing Chimaera (was 323, -3120, wander 5)
UPDATE `creature` SET `position_x`=374.846, `position_y`=-3178.65, `position_z`=25.2758, `orientation`=5.4699, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104586; -- Frostwing Chimaera (was 380, -3169, wander 5)
UPDATE `creature` SET `position_x`=433.056, `position_y`=-3081.32, `position_z`=69.3138, `orientation`=0.8937, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104584; -- Frostwing Chimaera (was 424, -3091, wander 5)
UPDATE `creature` SET `position_x`=350.284, `position_y`=-3039.2, `position_z`=74.7062, `orientation`=5.5603, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104588; -- Frostwing Chimaera (was 351, -3040, wander 5)
UPDATE `creature` SET `position_x`=374.233, `position_y`=-3096.06, `position_z`=69.6127, `orientation`=4.0691, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104596; -- Frostwing Chimaera (was 368, -3093, wander 5)
UPDATE `creature` SET `position_x`=416.31, `position_y`=-3029.37, `position_z`=74.6671, `orientation`=5.7521, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104585; -- Frostwing Chimaera (was 427, -3030, wander 5)
UPDATE `creature` SET `position_x`=867.518, `position_y`=-3084.17, `position_z`=28.3633, `orientation`=0.8395, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104606; -- Frostwing Chimaera (was 865, -3083, wander 5)
UPDATE `creature` SET `position_x`=882.365, `position_y`=-3166.87, `position_z`=31.0724, `orientation`=0.8229, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104605; -- Frostwing Chimaera (was 881, -3178, wander 5)
UPDATE `creature` SET `position_x`=884.234, `position_y`=-3040.36, `position_z`=31.1766, `orientation`=1.6177, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104607; -- Frostwing Chimaera (was 880, -3039, wander 5)
UPDATE `creature` SET `position_x`=899.443, `position_y`=-3127.58, `position_z`=29.852, `orientation`=1.2138, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104609; -- Frostwing Chimaera (was 897, -3135, wander 5)
UPDATE `creature` SET `position_x`=918.222, `position_y`=-3086.97, `position_z`=36.6001, `orientation`=5.3625, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104610; -- Frostwing Chimaera (was 924, -3081, wander 5)
UPDATE `creature` SET `position_x`=923.282, `position_y`=-2991.98, `position_z`=59.5508, `orientation`=0.4211, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104603; -- Frostwing Chimaera (was 926, -2994, wander 5)
UPDATE `creature` SET `position_x`=977.127, `position_y`=-3103.23, `position_z`=38.526, `orientation`=1.6736, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104590; -- Frostwing Chimaera (was 975, -3103, wander 5)
UPDATE `creature` SET `position_x`=988.512, `position_y`=-2966.44, `position_z`=59.2847, `orientation`=4.0305, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=49822, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104604; -- Frostwing Chimaera (was 979, -2970, wander 5)
UPDATE `creature` SET `position_x`=1001.1, `position_y`=-3020.79, `position_z`=59.5112, `orientation`=2.5831, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=46158, `CreateObject`=2 WHERE `id`=24673 AND `guid`=104611; -- Frostwing Chimaera (was 1007, -3012, wander 5)
UPDATE `creature` SET `position_x`=328.81, `position_y`=-3162.2, `position_z`=24.45, `orientation`=5.8397, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24673 AND `guid`=104593; -- Frostwing Chimaera (was 329, -3165, wander 5)
UPDATE `creature` SET `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24673 AND `guid`=104602; -- Frostwing Chimaera (was 922, -2920, wander 5)

-- Island Shoveltusk 24681: herds of three wandering ~6 yd from their CO2 points, plus a herd of eight near
-- Kamagua (all eight spawned in the same instant). AC had 12, all but two standing still, and no spawns in the
-- two herds west of Kamagua.
UPDATE `creature` SET `position_x`=436.613, `position_y`=-3372.36, `position_z`=53.0055, `orientation`=0.9534, `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24681 AND `guid`=105421; -- Island Shoveltusk (was 432, -3375, wander 0)
UPDATE `creature` SET `position_x`=444.852, `position_y`=-3362.58, `position_z`=52.4459, `orientation`=4.0293, `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24681 AND `guid`=105420; -- Island Shoveltusk (was 432, -3359, wander 5)
UPDATE `creature` SET `position_x`=447.263, `position_y`=-3371.06, `position_z`=52.2578, `orientation`=4.3284, `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=53622, `CreateObject`=2 WHERE `id`=24681 AND `guid`=105424; -- Island Shoveltusk (was 461, -3370, wander 5)
UPDATE `creature` SET `position_x`=489.241, `position_y`=-3130.41, `position_z`=25.2688, `orientation`=3.9968, `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=53622, `CreateObject`=2 WHERE `id`=24681 AND `guid`=105438; -- Island Shoveltusk (was 496, -3131, wander 0)
UPDATE `creature` SET `position_x`=512.394, `position_y`=-3132.97, `position_z`=25.2686, `orientation`=3.3113, `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24681 AND `guid`=105437; -- Island Shoveltusk (was 494, -3139, wander 0)
UPDATE `creature` SET `position_x`=618.886, `position_y`=-3251.81, `position_z`=25.5245, `orientation`=1.1694, `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=46158, `CreateObject`=2 WHERE `id`=24681 AND `guid`=105422; -- Island Shoveltusk (was 623, -3251, wander 0)
UPDATE `creature` SET `position_x`=625.926, `position_y`=-3266.82, `position_z`=25.3651, `orientation`=1.8326, `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24681 AND `guid`=105423; -- Island Shoveltusk (was 625, -3258, wander 0)
UPDATE `creature` SET `position_x`=713.881, `position_y`=-3260.9, `position_z`=25.216, `orientation`=5.6405, `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24681 AND `guid`=105419; -- Island Shoveltusk (was 721, -3252, wander 0)
UPDATE `creature` SET `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24681 AND `guid`=105425; -- Island Shoveltusk (was 725, -3248, wander 0)
UPDATE `creature` SET `position_x`=747.029, `position_y`=-3160.42, `position_z`=27.5397, `orientation`=4.1271, `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=53622, `CreateObject`=2 WHERE `id`=24681 AND `guid`=105439; -- Island Shoveltusk (was 742, -3161, wander 0)
UPDATE `creature` SET `position_x`=759.447, `position_y`=-3150.16, `position_z`=26.7795, `orientation`=3.4208, `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=53622, `CreateObject`=2 WHERE `id`=24681 AND `guid`=105440; -- Island Shoveltusk (was 750, -3156, wander 0)
UPDATE `creature` SET `wander_distance`=6, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24681 AND `guid`=105426; -- Island Shoveltusk (was 602, -3274, wander 0)

-- Spearfang Worg 24677: 19 spawn points (CO2, mostly from one 12.0.0 capture of the whole island), each worg
-- wandering ~10 yd. AC had 16, two of them standing on the Shoveltusk spot on the southern plateau.
UPDATE `creature` SET `position_x`=327.603, `position_y`=-3215.51, `position_z`=19.0428, `orientation`=0.8657, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105099; -- Spearfang Worg (was 318, -3200, wander 5)
UPDATE `creature` SET `position_x`=345.223, `position_y`=-3308.6, `position_z`=19.2088, `orientation`=4.3906, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105048; -- Spearfang Worg (was 409, -3330, wander 5)
UPDATE `creature` SET `position_x`=440.175, `position_y`=-3134.86, `position_z`=26.771, `orientation`=4.0936, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=53622, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105104; -- Spearfang Worg (was 440, -3140, wander 5)
UPDATE `creature` SET `position_x`=474.841, `position_y`=-3335.53, `position_z`=50.9313, `orientation`=5.4124, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105084; -- Spearfang Worg (was 435, -3357, wander 0)
UPDATE `creature` SET `position_x`=499.083, `position_y`=-3221.1, `position_z`=26.7537, `orientation`=3.8501, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105083; -- Spearfang Worg (was 491, -3226, wander 5)
UPDATE `creature` SET `position_x`=500.549, `position_y`=-3383.99, `position_z`=41.4215, `orientation`=2.141, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105082; -- Spearfang Worg (was 432, -3375, wander 0)
UPDATE `creature` SET `position_x`=533.238, `position_y`=-3135.76, `position_z`=25.2686, `orientation`=3.8847, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105105; -- Spearfang Worg (was 494, -3138, wander 0)
UPDATE `creature` SET `position_x`=568.692, `position_y`=-3242.66, `position_z`=25.9664, `orientation`=5.7391, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105085; -- Spearfang Worg (was 721, -3248, wander 5)
UPDATE `creature` SET `position_x`=584.458, `position_y`=-3336.2, `position_z`=25.9675, `orientation`=0.2225, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105078; -- Spearfang Worg (was 613, -3345, wander 5)
UPDATE `creature` SET `position_x`=660.909, `position_y`=-3119.55, `position_z`=41.2748, `orientation`=5.126, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105100; -- Spearfang Worg (was 665, -3116, wander 5)
UPDATE `creature` SET `position_x`=722.551, `position_y`=-3182.31, `position_z`=26.4733, `orientation`=1.2406, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105103; -- Spearfang Worg (was 734, -3153, wander 0)
UPDATE `creature` SET `position_x`=755.448, `position_y`=-3249.47, `position_z`=23.849, `orientation`=3.8121, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105077; -- Spearfang Worg (was 739, -3256, wander 5)
UPDATE `creature` SET `position_x`=774.623, `position_y`=-3085.77, `position_z`=25.2791, `orientation`=5.2109, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=46158, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105102; -- Spearfang Worg (was 751, -3156, wander 5)
UPDATE `creature` SET `position_x`=803.154, `position_y`=-3138.85, `position_z`=25.8733, `orientation`=5.5495, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105106; -- Spearfang Worg (was 753, -3157, wander 5)
UPDATE `creature` SET `position_x`=803.63, `position_y`=-3229.71, `position_z`=22.9602, `orientation`=0.5355, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105101; -- Spearfang Worg (was 784, -3220, wander 5)
UPDATE `creature` SET `position_x`=817.367, `position_y`=-3082.8, `position_z`=27.0947, `orientation`=0.7881, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=24677 AND `guid`=105016; -- Spearfang Worg (was 818, -3082, wander 5)

-- Forlorn Soul 24789: seven wander ~7 yd around their CO2 points on the plateau (12.0.0); AC had three.
UPDATE `creature` SET `position_x`=621.19, `position_y`=-3375.68, `position_z`=68.4916, `orientation`=4.4616, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24789 AND `guid`=116019; -- Forlorn Soul (was 621, -3379, wander 5)
UPDATE `creature` SET `position_x`=656.539, `position_y`=-3408.3, `position_z`=68.031, `orientation`=2.0276, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24789 AND `guid`=116036; -- Forlorn Soul (was 651, -3411, wander 5)
UPDATE `creature` SET `position_x`=675.172, `position_y`=-3332.7, `position_z`=66.7162, `orientation`=3.3322, `wander_distance`=7, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=24789 AND `guid`=116131; -- Forlorn Soul (was 680, -3346, wander 0)

-- New spawns (free low guids).
DELETE FROM `creature` WHERE `id`=24673 AND `guid` IN (54538);
DELETE FROM `creature` WHERE `id`=24681 AND `guid` IN (54539, 54540, 54541, 54542, 54543, 54544, 54545, 54546, 54547, 54548, 54549, 54550, 54551, 54552);
DELETE FROM `creature` WHERE `id`=24677 AND `guid` IN (54553, 54554, 54555);
DELETE FROM `creature` WHERE `id`=24789 AND `guid` IN (54556, 54557, 54558, 54559);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(54538, 24673, 571, 0, 0, 1, 1, 0, 518.71, -3043.36, 25.71, 0, 300, 7, 0, 8982, 0, 1, 0, 0, 0, '', 54261, 1, NULL), -- Frostwing Chimaera
(54539, 24681, 571, 0, 0, 1, 1, 0, 499.973, -3118.55, 26.0796, 4.8508, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Island Shoveltusk
(54540, 24681, 571, 0, 0, 1, 1, 0, 622.404, -2994.74, 25.8166, 2.426, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 45772, 2, NULL), -- Island Shoveltusk
(54541, 24681, 571, 0, 0, 1, 1, 0, 636.297, -2982.65, 25.9398, 2.7576, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 45772, 2, NULL), -- Island Shoveltusk
(54542, 24681, 571, 0, 0, 1, 1, 0, 639.652, -2993.85, 25.4379, 5.8818, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 49822, 2, NULL), -- Island Shoveltusk
(54543, 24681, 571, 0, 0, 1, 1, 0, 646.352, -2971.91, 25.44, 6.1086, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 45772, 2, NULL), -- Island Shoveltusk
(54544, 24681, 571, 0, 0, 1, 1, 0, 650.2, -2984.53, 25.2437, 5.5186, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 49822, 2, NULL), -- Island Shoveltusk
(54545, 24681, 571, 0, 0, 1, 1, 0, 652.367, -2990.96, 25.3585, 5.7945, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 49822, 2, NULL), -- Island Shoveltusk
(54546, 24681, 571, 0, 0, 1, 1, 0, 658.353, -2974.92, 24.8127, 0.576, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 49822, 2, NULL), -- Island Shoveltusk
(54547, 24681, 571, 0, 0, 1, 1, 0, 665.944, -2988.18, 25.1926, 1.9548, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 49822, 2, NULL), -- Island Shoveltusk
(54548, 24681, 571, 0, 0, 1, 1, 0, 647.123, -3055.73, 27.8469, 1.3963, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 49822, 2, NULL), -- Island Shoveltusk
(54549, 24681, 571, 0, 0, 1, 1, 0, 658.936, -3036.82, 26.7893, 3.9602, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Island Shoveltusk
(54550, 24681, 571, 0, 0, 1, 1, 0, 675.531, -3043.83, 26.1659, 1.4906, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 53788, 2, NULL), -- Island Shoveltusk
(54551, 24681, 571, 0, 0, 1, 1, 0, 736.596, -3260.69, 24.429, 5.2534, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 50664, 2, NULL), -- Island Shoveltusk
(54552, 24681, 571, 0, 0, 1, 1, 0, 756.281, -3170.96, 26.5491, 5.1699, 300, 6, 0, 8982, 0, 1, 0, 0, 0, '', 53622, 2, NULL), -- Island Shoveltusk
(54553, 24677, 571, 0, 0, 1, 1, 0, 578.787, -3070.39, 25.8201, 5.2534, 300, 10, 0, 8982, 0, 1, 0, 0, 0, '', 41793, 2, NULL), -- Spearfang Worg
(54554, 24677, 571, 0, 0, 1, 1, 0, 604.148, -3020.53, 26.3395, 5.5568, 300, 10, 0, 8982, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Spearfang Worg
(54555, 24677, 571, 0, 0, 1, 1, 0, 656.388, -3007.62, 25.4812, 5.7663, 300, 10, 0, 8982, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Spearfang Worg
(54556, 24789, 571, 0, 0, 1, 1, 0, 682.857, -3371.44, 67.748, 0.3401, 300, 7, 0, 8982, 3155, 1, 0, 0, 0, '', 65535, 2, NULL), -- Forlorn Soul
(54557, 24789, 571, 0, 0, 1, 1, 0, 697.211, -3416.55, 68.4661, 2.5267, 300, 7, 0, 8982, 3155, 1, 0, 0, 0, '', 65535, 2, NULL), -- Forlorn Soul
(54558, 24789, 571, 0, 0, 1, 1, 0, 720.945, -3338.02, 68.0575, 0.6758, 300, 7, 0, 8982, 3155, 1, 0, 0, 0, '', 65535, 2, NULL), -- Forlorn Soul
(54559, 24789, 571, 0, 0, 1, 1, 0, 721.743, -3382.6, 68.0679, 5.6808, 300, 7, 0, 8982, 3155, 1, 0, 0, 0, '', 65535, 2, NULL); -- Forlorn Soul

DELETE FROM `creature_addon` WHERE `guid` IN (97656, 104868, 104598, 104599, 104531, 104601, 104530, 104583, 104582, 104594, 104580, 104579, 104597, 104612, 104589, 104581, 104595, 104608, 104592);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(97656, 976560, 17158, 0, 1, 0, 0, ''),
(104868, 1048680, 0, 0, 1, 0, 0, ''),
(104598, 1045980, 0, 0, 1, 0, 0, ''),
(104599, 1045990, 0, 0, 1, 0, 0, ''),
(104531, 1045310, 0, 0, 1, 0, 0, ''),
(104601, 1046010, 0, 0, 1, 0, 0, ''),
(104530, 1045300, 0, 0, 1, 0, 0, ''),
(104583, 1045830, 0, 0, 1, 0, 0, ''),
(104582, 1045820, 0, 0, 1, 0, 0, ''),
(104594, 1045940, 0, 0, 1, 0, 0, ''),
(104580, 1045800, 0, 0, 1, 0, 0, ''),
(104579, 1045790, 0, 0, 1, 0, 0, ''),
(104597, 1045970, 0, 0, 1, 0, 0, ''),
(104612, 1046120, 0, 0, 1, 0, 0, ''),
(104589, 1045890, 0, 0, 1, 0, 0, ''),
(104581, 1045810, 0, 0, 1, 0, 0, ''),
(104595, 1045950, 0, 0, 1, 0, 0, ''),
(104608, 1046080, 0, 0, 1, 0, 0, ''),
(104592, 1045920, 0, 0, 1, 0, 0, '');

DELETE FROM `waypoint_data` WHERE `id` IN (976560, 1048680, 1127170, 1127180, 1127210, 1045980, 1045990, 1045310, 1046010, 1045300, 1045830, 1045820, 1045940, 1045800, 1045790, 1045970, 1046120, 1045890, 1045810, 1045950, 1046080, 1045920);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(976560, 1, 699.84, -2909.59, 9.31, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 2, 687.71, -2929.12, 16.43, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 3, 691.95, -2951, 21.05, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 4, 706.78, -2964.51, 21.38, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 5, 722.8, -2976.12, 23.95, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 6, 723.26, -2990.19, 24.99, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 7, 734.92, -2997.62, 25.65, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 8, 751.54, -2994.61, 25.22, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 9, 791.16, -3004.82, 21.9, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 10, 806.77, -3001.67, 23.16, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 11, 823.27, -3005.6, 27.36, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 12, 839.79, -2994.35, 26.14, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 13, 839.69, -2982.19, 24.63, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 14, 847.1, -2949.01, 14.05, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 15, 834.1, -2932.51, 9.3, NULL, 0, 1000, 0, 0, 0, 100, 0),
(976560, 16, 847.1, -2949.01, 14.05, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 17, 839.69, -2982.19, 24.63, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 18, 839.79, -2994.35, 26.14, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 19, 823.27, -3005.6, 27.36, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 20, 806.77, -3001.67, 23.16, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 21, 791.16, -3004.82, 21.9, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 22, 751.54, -2994.61, 25.22, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 23, 734.92, -2997.62, 25.65, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 24, 723.26, -2990.19, 24.99, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 25, 722.8, -2976.12, 23.95, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 26, 706.78, -2964.51, 21.38, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 27, 691.95, -2951, 21.05, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 28, 687.71, -2929.12, 16.43, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 29, 699.84, -2909.59, 9.31, NULL, 0, 0, 1, 0, 0, 100, 0),
(976560, 30, 712.87, -2904.63, 8.55, NULL, 0, 1000, 0, 0, 0, 100, 0),
(1048680, 1, 411.15, -3160.11, 61.45, NULL, 0, 0, 1, 0, 0, 100, 0),
(1048680, 2, 417.81, -3192.73, 55.92, NULL, 0, 0, 1, 0, 0, 100, 0),
(1048680, 3, 427.45, -3237.1, 64.36, NULL, 0, 0, 1, 0, 0, 100, 0),
(1048680, 4, 428.73, -3242.47, 64.03, NULL, 0, 1000, 0, 0, 0, 100, 0),
(1048680, 5, 427.45, -3237.1, 64.36, NULL, 0, 0, 1, 0, 0, 100, 0),
(1048680, 6, 417.81, -3192.73, 55.92, NULL, 0, 0, 1, 0, 0, 100, 0),
(1048680, 7, 411.15, -3160.11, 61.45, NULL, 0, 0, 1, 0, 0, 100, 0),
(1048680, 8, 408.14, -3148.5, 64.69, NULL, 0, 1000, 0, 0, 0, 100, 0),
(1127170, 1, 781.51, -2978.15, 13.17, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 2, 779.79, -2973.46, 11.61, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 3, 777.85, -2970.14, 10.72, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 4, 775.8, -2966.64, 9.89, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 5, 773.77, -2963.15, 9.25, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 6, 771.81, -2959.81, 8.89, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 7, 770.34, -2955.76, 8.4, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 8, 767.8, -2952.95, 8.14, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 9, 764.94, -2949.78, 8.07, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 10, 762.49, -2946.82, 7.79, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 11, 759.55, -2943.81, 7.54, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 12, 750.97, -2935.08, 7.29, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 13, 746.07, -2933.45, 7.29, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 14, 741.13, -2930.09, 7.26, NULL, 0, 13700, 0, 0, 0, 100, 0),
(1127170, 15, 738.48, -2926.49, 7.26, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 16, 734.93, -2927.27, 7.5, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 17, 731.45, -2928.04, 7.28, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 18, 728.04, -2928.79, 5.44, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 19, 724.7, -2929.53, 3.56, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 20, 721.45, -2930.51, 1.92, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 21, 717.91, -2931.09, -0.54, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 22, 713.89, -2931.55, -2.6, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 23, 711.16, -2932.21, -2.83, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 24, 704.72, -2933.76, -2.65, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 25, 701.83, -2936.79, -2.69, NULL, 0, 3500, 0, 0, 0, 100, 0),
(1127170, 26, 706.3, -2940.58, -2.46, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 27, 707.5, -2943.74, -2.86, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 28, 705.88, -2940.25, -2.75, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 29, 707.63, -2941.96, -2.9, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 30, 708.44, -2936.58, -2.48, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 31, 707.12, -2943.45, -2.9, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127170, 32, 704, -2938.04, -2.38, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 1, 784.25, -2986.2, 16.35, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 2, 783.23, -2983.14, 15.09, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 3, 781.94, -2979.53, 13.85, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 4, 781.09, -2975.71, 12.22, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 5, 779.09, -2972.26, 11.35, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 6, 777.08, -2968.81, 10.36, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 7, 775.11, -2965.45, 9.52, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 8, 773.58, -2962.84, 9.27, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 9, 771.47, -2959.24, 8.82, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 10, 770.01, -2955.39, 8.35, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 11, 767.31, -2952.4, 8.14, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 12, 764.61, -2949.41, 8.03, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 13, 762.04, -2946.34, 7.78, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 14, 759.22, -2943.48, 7.54, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 15, 756.36, -2940.56, 7.29, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 16, 754.45, -2936.24, 7.29, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 17, 750.05, -2936.16, 7.29, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 18, 745.26, -2932.91, 7.26, NULL, 0, 11500, 0, 0, 0, 100, 0),
(1127180, 19, 741.42, -2929.66, 7.26, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 20, 738.48, -2926.49, 7.26, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 21, 734.93, -2927.27, 7.5, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 22, 731.45, -2928.04, 7.28, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 23, 728.04, -2928.79, 5.44, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 24, 724.7, -2929.53, 3.56, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 25, 721.45, -2930.51, 1.92, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 26, 717.91, -2931.09, -0.54, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 27, 713.89, -2931.55, -2.6, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 28, 710.06, -2932.47, -2.81, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 29, 705.79, -2932.64, -2.9, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 30, 702.13, -2931.32, -2.43, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 31, 705.58, -2932.91, -2.9, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 32, 707.25, -2930.77, -2.8, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 33, 700.64, -2932.42, -2.57, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 34, 699.17, -2932.65, -2.69, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 35, 701.79, -2931.69, -2.33, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127180, 36, 703.05, -2928.85, -2.9, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 1, 785.96, -2990.86, 18.24, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 2, 784.93, -2988.17, 17.23, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 3, 783.68, -2984.44, 15.81, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 4, 782.28, -2977.75, 12.97, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 5, 780.25, -2974.25, 11.89, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 6, 778.24, -2970.81, 10.84, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 7, 776.2, -2967.32, 10.01, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 8, 774.24, -2963.99, 9.39, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 9, 772.9, -2958.59, 8.58, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 10, 770.25, -2955.68, 8.39, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 11, 767.52, -2952.61, 8.14, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 12, 765.07, -2949.42, 8.03, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 13, 762.33, -2946.65, 7.79, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 14, 759.4, -2943.66, 7.54, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 15, 758.57, -2937.61, 7.29, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 16, 753.65, -2938.61, 7.29, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 17, 749.4, -2935.72, 7.29, NULL, 0, 8500, 0, 0, 0, 100, 0),
(1127210, 18, 745.66, -2932.31, 7.26, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 19, 743.37, -2925.42, 7.26, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 20, 739.91, -2926.18, 7.26, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 21, 736.36, -2926.96, 7.26, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 22, 732.96, -2927.71, 8.02, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 23, 729.6, -2928.45, 6.3, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 24, 726.4, -2929.69, 4.66, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 25, 722.84, -2930.28, 2.55, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 26, 718.74, -2930.38, -0.01, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 27, 715.91, -2931.07, -1.82, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 28, 709.24, -2929.04, -2.69, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 29, 710.69, -2931.84, -2.83, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 30, 710.28, -2936.09, -2.9, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 31, 709.19, -2929.87, -2.88, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 32, 709.5, -2937.3, -2.7, NULL, 0, 0, 0, 0, 0, 100, 0),
(1127210, 33, 707.43, -2932.26, -2.82, NULL, 0, 0, 0, 0, 0, 100, 0),
(1045980, 1, 839.11, -3030.56, 47.77, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045980, 2, 866.06, -3069.59, 47.77, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045980, 3, 900.34, -3112.19, 50.6, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045980, 4, 953.64, -3074.63, 64.08, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045980, 5, 897.45, -3012.54, 46.1, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045990, 1, 1002.53, -3077.79, 70.86, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045990, 2, 1031.2, -3052.56, 69.05, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045990, 3, 1042.43, -3090.64, 67.16, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045990, 4, 1005.61, -3122.78, 64.02, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 1, 474.82, -3077.99, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 2, 430.41, -3084.31, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 3, 383.4, -3070.03, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 4, 349.73, -3057.89, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 5, 322.76, -3074.47, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 6, 324.23, -3111.75, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 7, 363.82, -3122.38, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 8, 386.87, -3102.64, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 9, 393.52, -3061.55, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 10, 391.95, -3049.57, 98.86, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 11, 401, -3034.17, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 12, 415.19, -3016.31, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 13, 435.85, -3012.44, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 14, 475.44, -3013.52, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045310, 15, 494.58, -3045.22, 99.03, NULL, 5, 0, 1, 0, 0, 100, 0),
(1046010, 1, 510.53, -2977.33, 49.31, NULL, 5, 0, 1, 0, 0, 100, 0),
(1046010, 2, 516.12, -2946.23, 43.72, NULL, 5, 0, 1, 0, 0, 100, 0),
(1046010, 3, 484.37, -2920.87, 43.72, NULL, 5, 0, 1, 0, 0, 100, 0),
(1046010, 4, 439.82, -2941.63, 48.83, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045300, 1, 267.55, -3053.26, 50.72, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045300, 2, 239.62, -3079.82, 44.61, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045300, 3, 282.24, -3144.18, 49.8, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045300, 4, 284.92, -3089.5, 55.69, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045830, 1, 329.18, -2989.74, 82.14, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045830, 2, 296.28, -3023.81, 82.14, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045830, 3, 308.55, -3050.4, 88.19, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045830, 4, 349.58, -3013.27, 95.47, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 1, 947.11, -3014.92, 96.59, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 2, 925.69, -3043.16, 91.73, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 3, 910.93, -3073.91, 85.28, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 4, 934.32, -3094.11, 83.48, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 5, 965.42, -3088.52, 87.56, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 6, 987.23, -3065.81, 88.17, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 7, 969.47, -3014.1, 91.11, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 8, 955.25, -2984, 91.78, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 9, 905.49, -2920.38, 90.23, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 10, 925.75, -2886.17, 91.7, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 11, 958.57, -2887.77, 90.59, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 12, 978.02, -2927.49, 89.81, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045820, 13, 960.2, -2969.99, 91.45, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045940, 1, 311, -3032.86, 43.74, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045940, 2, 295.13, -2986.97, 40.77, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045940, 3, 248.7, -3013.07, 40.77, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045940, 4, 277.96, -3068.97, 48.08, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045800, 1, 1051.38, -3024.14, 72.66, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045800, 2, 1065.67, -2971.09, 69.74, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045800, 3, 1025.5, -2920.7, 73.52, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045800, 4, 1014.55, -2992.34, 84.16, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045790, 1, 989.01, -2900.41, 67.38, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045790, 2, 1011.13, -2924.56, 65.83, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045790, 3, 1040.5, -3002.69, 66.83, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045790, 4, 979.86, -2976.29, 78.16, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045970, 1, 922.51, -3176.59, 44.58, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045970, 2, 911.55, -3228.93, 43.06, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045970, 3, 962.78, -3213.01, 34, NULL, 5, 0, 1, 0, 0, 100, 0),
(1045970, 4, 989.54, -3173.85, 34, NULL, 5, 0, 1, 0, 0, 100, 0),
(1046120, 1, 485.89, -3001.42, 34.51, NULL, 3.5, 1000, 0, 0, 0, 100, 0),
(1046120, 2, 465.51, -2977.7, 34.98, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1046120, 3, 436.51, -2974.02, 38.37, NULL, 3.5, 7000, 0, 0, 0, 100, 0),
(1046120, 4, 465.51, -2977.7, 34.98, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045890, 1, 368.39, -2989.37, 65.49, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045890, 2, 375.96, -3006.81, 72.31, NULL, 3.5, 1000, 0, 0, 0, 100, 0),
(1045890, 3, 368.39, -2989.37, 65.49, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045890, 4, 383.92, -2974.13, 59.85, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045890, 5, 406.8, -2970.17, 49.48, NULL, 3.5, 1000, 0, 0, 0, 100, 0),
(1045890, 6, 383.92, -2974.13, 59.85, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045810, 1, 453.26, -3076.71, 63.53, NULL, 3.5, 1400, 0, 0, 0, 100, 0),
(1045810, 2, 469.29, -3074.32, 55.36, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045810, 3, 473.74, -3065.25, 51.92, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045810, 4, 487.42, -3054.22, 53.15, NULL, 3.5, 1000, 0, 0, 0, 100, 0),
(1045810, 5, 473.74, -3065.25, 51.92, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045810, 6, 469.29, -3074.32, 55.36, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045950, 1, 341.7, -3078.57, 53.6, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045950, 2, 355.36, -3084.44, 63.49, NULL, 3.5, 1000, 0, 0, 0, 100, 0),
(1045950, 3, 341.7, -3078.57, 53.6, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045950, 4, 321.5, -3068.1, 42.39, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045950, 5, 307, -3050.59, 36.3, NULL, 3.5, 1000, 0, 0, 0, 100, 0),
(1045950, 6, 321.5, -3068.1, 42.39, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1046080, 1, 978.08, -3052.21, 58.71, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1046080, 2, 1011.56, -3076.35, 59.61, NULL, 3.5, 6000, 0, 0, 0, 100, 0),
(1046080, 3, 978.08, -3052.21, 58.71, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1046080, 4, 940.36, -3052.92, 48.09, NULL, 3.5, 1000, 0, 0, 0, 100, 0),
(1045920, 1, 311.06, -3090.85, 35.66, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045920, 2, 323.58, -3119.8, 35.65, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045920, 3, 307.65, -3117.45, 35.65, NULL, 3.5, 0, 1, 0, 0, 100, 0),
(1045920, 4, 297.42, -3087.99, 35.65, NULL, 3.5, 0, 1, 0, 0, 100, 0);

-- Spearfang Worg 24677 hunting an Island Shoveltusk 24681 (WotLK Classic 3.4.2 sniff of several hunts): the Worg
-- casts Predator Pursuit Dummy on it (first 1.6-9.7 s, then every 30.3-34.7 s) and the Shoveltusk breaks off and
-- runs for ~1.5-3 s; Ravaging Bite kills it 6.5-21.1 s into the fight. The Worg then stays at the kill for ~17 s
-- (Anchor Here New and Bloody Explosion Breath at +1.6 s, Bloody Explosion Breath every 3.2 s) and walks back.
-- Evade is off for that stay, as AC would otherwise evade on the tick after the kill, and the Worg is Defensive so
-- passing critters (same faction as the Shoveltusks) do not pull it off the kill. It then turns Aggressive again,
-- evades in place and wanders back to its spawn area. Maim Flesh: first 1.6-11.3 s, then every 6.4-13 s.
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 24677);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24677, 0, 0, 0, 0, 0, 100, 0, 1600, 11300, 6400, 13000, 0, 0, 11, 50075, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - In Combat - Cast \'Maim Flesh\''),
(24677, 0, 1, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - On Aggro - Set Event Phase 1 (Island Shoveltusk)'),
(24677, 0, 2, 0, 0, 1, 100, 0, 1600, 9700, 30300, 34700, 0, 0, 11, 44367, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - In Combat - Cast \'Predator Pursuit Dummy\' (Phase 1)'),
(24677, 0, 3, 0, 31, 0, 100, 0, 44367, 0, 0, 0, 0, 0, 122, 2000, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - On Target Spellhit \'Predator Pursuit Dummy\' - Target Flees For 2 s'),
(24677, 0, 4, 0, 0, 1, 100, 0, 6500, 21100, 6500, 21100, 0, 0, 11, 44313, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - In Combat - Cast \'Ravaging Bite\' (Phase 1)'),
(24677, 0, 5, 6, 5, 0, 100, 0, 0, 0, 0, 24681, 0, 0, 117, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - On Killed Island Shoveltusk - Disable Evade'),
(24677, 0, 6, 7, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 101, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - On Link - Set Home Position'),
(24677, 0, 7, 8, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 17000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - On Link - Pause Movement 17 s'),
(24677, 0, 8, 9, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2467700, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - On Link - Run Script'),
(24677, 0, 9, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - On Link - Set Reactstate Defensive'),
(24677, 0, 10, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 117, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - On Respawn - Enable Evade');

DELETE FROM `smart_scripts` WHERE (`source_type` = 9 AND `entryorguid` = 2467700);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2467700, 9, 0, 0, 0, 0, 100, 0, 1600, 1600, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - Actionlist - Face Invoker'),
(2467700, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 53415, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - Actionlist - Cast \'Anchor Here New\''),
(2467700, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 56840, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - Actionlist - Cast \'Bloody Explosion Breath\''),
(2467700, 9, 3, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 11, 56840, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - Actionlist - Cast \'Bloody Explosion Breath\''),
(2467700, 9, 4, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 11, 56840, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - Actionlist - Cast \'Bloody Explosion Breath\''),
(2467700, 9, 5, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 11, 56840, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - Actionlist - Cast \'Bloody Explosion Breath\''),
(2467700, 9, 6, 0, 0, 0, 100, 0, 5000, 5000, 0, 0, 0, 0, 8, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - Actionlist - Set Reactstate Aggressive'),
(2467700, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 117, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - Actionlist - Enable Evade'),
(2467700, 9, 8, 0, 0, 0, 100, 0, 2000, 2000, 0, 0, 0, 0, 101, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spearfang Worg - Actionlist - Set Home Position To Spawn');

-- Island Shoveltusk 24681 had no spells. Sniffed (509 fights, WotLK Classic 3.4.x): Gore on its victim 1.6-9.6 s
-- after aggro (10th-90th percentile), again only in fights that last past 30.8-37.6 s.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=24681;
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 24681);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24681, 0, 0, 0, 0, 0, 100, 0, 1600, 9600, 30800, 37600, 0, 0, 11, 32019, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Island Shoveltusk - In Combat - Cast \'Gore\'');

-- The hunt spells and the Worg's Predator Dummy aura (Shoveltusks near a Worg run 50% faster, as sniffed) only
-- hit Island Shoveltusks; the hunt only runs when the Worg's fight started on one. Dreadsaber 28001 carries the
-- same aura and hunts Longneck Grazers 28129, so its pulse keeps working on them.
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13 AND `SourceEntry` IN (44313, 44365, 44367)) OR (`SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 2 AND `SourceEntry` = 24677 AND `SourceId` = 0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 44313, 0, 0, 31, 0, 3, 24681, 0, 0, 0, 0, '', 'Ravaging Bite - Target Island Shoveltusk'),
(13, 1, 44365, 0, 0, 31, 1, 3, 24677, 0, 0, 0, 0, '', 'Howling Fjord - Quest - Predator Dummy - LAB - Caster Spearfang Worg'),
(13, 1, 44365, 0, 0, 31, 0, 3, 24681, 0, 0, 0, 0, '', 'Howling Fjord - Quest - Predator Dummy - LAB - Target Island Shoveltusk'),
(13, 1, 44365, 0, 1, 31, 1, 3, 28001, 0, 0, 0, 0, '', 'Howling Fjord - Quest - Predator Dummy - LAB - Or Caster Dreadsaber'),
(13, 1, 44365, 0, 1, 31, 0, 3, 28129, 0, 0, 0, 0, '', 'Howling Fjord - Quest - Predator Dummy - LAB - Target Longneck Grazer'),
(13, 1, 44367, 0, 0, 31, 0, 3, 24681, 0, 0, 0, 0, '', 'Predator Pursuit Dummy - Target Island Shoveltusk'),
(22, 2, 24677, 0, 0, 31, 0, 3, 24681, 0, 0, 0, 0, '', 'Spearfang Worg - Set Event Phase 1 only if aggroed on Island Shoveltusk');

-- Black Conrad's Ghost 24790 is not a spawn: digging up the Dirt Mound 186944 (no AC spawn; seen in 3.4.x, 4.4.x
-- and 12.0.0) for Dead Man's Debt raises him and two Spectral Sailors 24796 (WotLK Classic 3.4.2 and 3.4.3).
-- He shouts at once; the sailors attack after ~4 s and the Ghost after ~14 s (one capture).
DELETE FROM `creature` WHERE `id`=24790 AND `guid`=116177;
DELETE FROM `gameobject` WHERE `id`=186944 AND `guid`=62;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `VerifiedBuild`, `Comment`) VALUES
(62, 186944, 571, 0, 0, 1, 1, 689.564, -3374.71, 67.9706, 4.4855, 0, 0, -0.782608, 0.622515, 60, 255, 1, '', 54261, NULL); -- Dirt Mound
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=186944;
DELETE FROM `smart_scripts` WHERE (`source_type` = 1 AND `entryorguid` = 186944);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(186944, 1, 0, 0, 71, 0, 100, 0, 16326, 0, 0, 0, 0, 0, 107, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dirt Mound - On Event 16326 - Summon Creature Group 0');
DELETE FROM `creature_summon_groups` WHERE `summonerId`=186944 AND `summonerType`=1;
INSERT INTO `creature_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `summonType`, `summonTime`, `Comment`) VALUES
(186944, 1, 0, 24790, 688.912, -3377.737, 67.8759, 1.29154, 4, 60000, 'Dirt Mound - Group 0 - Black Conrad\'s Ghost'),
(186944, 1, 0, 24796, 687.27, -3374.881, 67.9214, 1.0472, 4, 60000, 'Dirt Mound - Group 0 - Spectral Sailor'),
(186944, 1, 0, 24796, 691.5706, -3375.863, 68.0995, 1.309, 4, 60000, 'Dirt Mound - Group 0 - Spectral Sailor');

DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (24790, 24796));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24790, 0, 0, 1, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 256, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Conrad\'s Ghost - On Respawn - Set Flag Immune To Players'),
(24790, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Conrad\'s Ghost - On Link - Say Line 0'),
(24790, 0, 2, 3, 1, 0, 100, 0, 14000, 14000, 0, 0, 0, 0, 19, 256, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Conrad\'s Ghost - Out of Combat - Remove Flag Immune To Players'),
(24790, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 21, 40, 0, 0, 0, 0, 0, 0, 0, 'Black Conrad\'s Ghost - On Link - Start Attacking Closest Player'),
(24790, 0, 4, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 51211, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Conrad\'s Ghost - On Aggro - Cast \'Blade Flurry\''),
(24790, 0, 5, 0, 9, 0, 100, 0, 0, 0, 10000, 15000, 0, 5, 11, 31022, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Conrad\'s Ghost - Within 0-5 Range - Cast \'Ghostly Strike\''),
(24790, 0, 6, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Conrad\'s Ghost - On Death - Say Line 1'),
(24796, 0, 0, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spectral Sailor - On Aggro - Say Line 0'),
(24796, 0, 1, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 256, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spectral Sailor - On Respawn - Set Flag Immune To Players'),
(24796, 0, 2, 3, 1, 0, 100, 0, 4000, 4000, 0, 0, 0, 0, 19, 256, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spectral Sailor - Out of Combat - Remove Flag Immune To Players'),
(24796, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 21, 40, 0, 0, 0, 0, 0, 0, 0, 'Spectral Sailor - On Link - Start Attacking Closest Player');
