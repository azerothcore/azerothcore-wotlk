-- DB update 2026_12_20_12 -> 2026_12_20_13
--
-- Giants' Run march (WotLK Classic 3.4.0-3.4.3, Retail 12.0.1). A Stone Giant spawns at one of eight fixed points
-- (CO2s, no summoner) while the nearest Iron Rune Stonecaller casts Summon Stone Giant. After 10.9 s it turns into a
-- Runed Stone Giant (entry, display and faction change on the same unit), walks off at 14.5 s to its Iron Rune
-- Binder and faces it. The Binder casts Bind Stone Giant at once and points about 10 s later, saying "Go now! Do the
-- bidding of your masters!" in 2 of 39 binds. 16.1 s after arriving the giant walks its route north-east to the
-- ridge (290-810 yd) and is gone 0.2-0.4 s after the last node. It is back 122-142 s later (spawntimesecs 130).
-- The six Runed Stone Giants AC had wandering along the routes go; the walkers replace them.
-- The walkers' guid scripts only start the paths: CREATURE_FLAG_EXTRA_DONT_OVERRIDE_ENTRY_SAI loads the Stone Giant
-- entry script on top, and its Runed Stone Giant rows check the current entry. Stone Stomp and Rune Fist intervals
-- are the sniffed 10th-90th percentiles. The Runed Stone Giant's own script called actionlist 2432901, which never
-- existed. The Runeseeking Pick's kill credit comes from the spell itself and goes to the whole group, so the first
-- hit now despawns the corpse at once (master waited 2 s) and no second pick can land on it.
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|134217728 WHERE `entry`=23725; -- Stone Giant
UPDATE `creature_template` SET `AIName`='' WHERE `entry`=24329; -- Runed Stone Giant (no spawn left; walkers run the Stone Giant script)
DELETE FROM `smart_scripts` WHERE `entryorguid`=24329 AND `source_type`=0;
DELETE FROM `creature` WHERE `id`=24329 AND `guid` IN (112345, 112346, 112347, 112348, 112349, 112350);
DELETE FROM `creature` WHERE `guid` IN (127340, 127341, 127342, 127343, 127344, 127345, 127346, 127347) AND `id`=23725;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(127340, 23725, 571, 0, 0, 1, 1, 0, 2086.389, -5513.7915, 228.51015, 1.5358897, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 46779, 2, NULL), -- Stone Giant, walker A (27 nodes, 612 yd)
(127341, 23725, 571, 0, 0, 1, 1, 0, 2112.8708, -5419.4307, 239.66116, 4.7996554, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Stone Giant, walker B (30 nodes, 705 yd)
(127342, 23725, 571, 0, 0, 1, 1, 0, 1984.6836, -5546.937, 216.11142, 1.5184364, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Stone Giant, walker C (31 nodes, 806 yd)
(127343, 23725, 571, 0, 0, 1, 1, 0, 2014.003, -5646.6313, 218.02603, 2.984513, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 46779, 2, NULL), -- Stone Giant, walker D (29 nodes, 725 yd)
(127344, 23725, 571, 0, 0, 1, 1, 0, 2247.1611, -5613.886, 237.8951, 2.8972466, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 47800, 2, NULL), -- Stone Giant, walker E (22 nodes, 477 yd)
(127345, 23725, 571, 0, 0, 1, 1, 0, 2053.4927, -5755.215, 222.7145, 5.51524, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 47800, 2, NULL), -- Stone Giant, walker F (26 nodes, 503 yd)
(127346, 23725, 571, 0, 0, 1, 1, 0, 2187.2627, -5846.5723, 230.98082, 1.43117, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Stone Giant, walker G (24 nodes, 458 yd)
(127347, 23725, 571, 0, 0, 1, 1, 0, 2319.3572, -5784.9756, 248.33002, 0.33161256, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 2, NULL); -- Stone Giant, walker H (13 nodes, 292 yd)
-- Stone Giant walker A: 27 nodes, waits 16.1 s at node 6 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273400;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273400, 1, 2089.5837, -5505.6333, 229.6901, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 2, 2093.77, -5499.9253, 230.5636, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 3, 2103.6487, -5502.64, 229.74597, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 4, 2122.333, -5506.0547, 231.80367, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 5, 2140.1582, -5506.6123, 237.54233, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 6, 2152.1797, -5507.8804, 239.61789, 0.646, 0, 16100, 0, 0, 0, 100, 0),
(1273400, 7, 2153.9055, -5521.7573, 237.50159, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 8, 2157.8962, -5536.6206, 234.18422, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 9, 2162.858, -5560.3623, 229.22784, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 10, 2166.9604, -5586.545, 226.84616, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 11, 2171.4314, -5611.483, 226.49373, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 12, 2176.1646, -5634.8716, 224.6135, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 13, 2179.398, -5662.396, 223.48132, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 14, 2187.8428, -5689.431, 228.08626, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 15, 2225.7024, -5714.604, 227.8945, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 16, 2251.8494, -5704.9756, 233.18216, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 17, 2286.629, -5705.3164, 239.71506, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 18, 2301.4824, -5707.426, 244.27664, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 19, 2311.8215, -5707.262, 246.6138, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 20, 2334.9036, -5711.3823, 250.7728, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 21, 2352.2773, -5707.395, 255.50911, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 22, 2375.6833, -5704.946, 262.0629, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 23, 2393.6414, -5702.2173, 267.1263, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 24, 2436.1797, -5695.918, 275.68124, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 25, 2454.6692, -5690.2695, 280.2598, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 26, 2488.113, -5678.2495, 290.61917, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 27, 2518.0261, -5655.5396, 300.00677, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker B: 30 nodes, waits 16.1 s at node 4 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273410;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273410, 1, 2115.4287, -5427.5435, 239.25311, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 2, 2121.1223, -5435.4966, 238.2931, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 3, 2137.2605, -5447.552, 239.42897, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 4, 2148.3843, -5455.2603, 240.52914, 5.201, 0, 16100, 0, 0, 0, 100, 0),
(1273410, 5, 2148.23, -5468.3447, 240.67616, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 6, 2148.9827, -5479.633, 240.01326, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 7, 2136.9846, -5492.94, 236.69534, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 8, 2128.7131, -5506.2427, 234.1955, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 9, 2131.431, -5522.9517, 231.96306, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 10, 2147.3254, -5545.9844, 229.23761, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 11, 2156.2253, -5558.1865, 227.72449, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 12, 2168.0278, -5589.538, 227.05142, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 13, 2168.8982, -5608.7476, 226.29282, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 14, 2174.7996, -5644.8696, 222.61385, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 15, 2178.2444, -5660.2334, 223.12094, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 16, 2177.0408, -5679.3384, 225.7568, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 17, 2188.9653, -5693.7705, 228.08627, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 18, 2211.5166, -5711.272, 228.08624, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 19, 2236.3716, -5728.582, 229.18933, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 20, 2264.2227, -5742.205, 235.43903, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 21, 2297.6284, -5747.3066, 241.743, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 22, 2316.797, -5750.5967, 243.86403, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 23, 2343.457, -5759.127, 252.51588, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 24, 2369.1777, -5762.9863, 258.9464, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 25, 2395.5613, -5759.1484, 265.11755, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 26, 2423.4385, -5775.193, 267.5067, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 27, 2445.2244, -5791.8164, 275.1996, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 28, 2470.1858, -5806.87, 280.5311, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 29, 2516.9268, -5816.243, 283.19022, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 30, 2548.7393, -5812.9316, 290.43958, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker C: 31 nodes, waits 16.1 s at node 4 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273420;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273420, 1, 1982.2244, -5529.7295, 213.70021, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 2, 1974.7715, -5515.5723, 211.10016, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 3, 1963.1819, -5514.8535, 209.79468, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 4, 1945.7539, -5514.3496, 208.09775, 2.269, 0, 16100, 0, 0, 0, 100, 0),
(1273420, 5, 1943.3125, -5530.754, 209.91951, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 6, 1946.0076, -5546.711, 212.11215, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 7, 1959.0491, -5562.687, 215.2399, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 8, 1972.6202, -5571.0654, 218.20197, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 9, 1994.6367, -5576.324, 220.36551, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 10, 2010.2611, -5592.2363, 221.12561, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 11, 2042.277, -5614.547, 216.80211, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 12, 2065.7483, -5614.7065, 219.63266, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 13, 2092.994, -5622.6816, 219.64459, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 14, 2124.8564, -5650.9087, 222.72256, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 15, 2147.8586, -5678.3115, 223.94699, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 16, 2162.7517, -5696.4634, 224.88455, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 17, 2173.6416, -5721.1426, 226.44536, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 18, 2202.0125, -5738.8735, 226.52, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 19, 2242.0566, -5737.5215, 230.10583, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 20, 2273.812, -5743.067, 237.07877, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 21, 2301.0261, -5749.1543, 242.68565, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 22, 2328.136, -5758.281, 247.60129, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 23, 2349.985, -5765.071, 254.51059, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 24, 2368.385, -5763.0405, 258.59192, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 25, 2395.7668, -5764.74, 263.6454, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 26, 2428.3389, -5774.5684, 269.40155, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 27, 2444.6562, -5784.9844, 276.02304, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 28, 2470.2766, -5801.6196, 281.47223, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 29, 2487.0947, -5811.249, 280.99878, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 30, 2528.6477, -5821.5063, 284.13345, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 31, 2560.9316, -5822.494, 291.6053, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker D: 29 nodes, waits 16.1 s at node 4 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273430;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273430, 1, 2001.5438, -5648.1313, 217.59012, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 2, 1986.9006, -5650.762, 215.88287, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 3, 1971.8292, -5653.1216, 214.10594, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 4, 1951.5009, -5657.1035, 212.46703, 3.334, 0, 16100, 0, 0, 0, 100, 0),
(1273430, 5, 1981.1174, -5655.695, 214.98358, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 6, 1995.1584, -5659.414, 216.3753, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 7, 2019.253, -5670.6606, 217.7687, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 8, 2038.1398, -5677.845, 219.12059, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 9, 2066.0781, -5686.0293, 219.55122, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 10, 2092.5784, -5685.113, 219.71866, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 11, 2120.9268, -5678.996, 222.7095, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 12, 2149.6272, -5677.407, 223.88712, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 13, 2170.1711, -5668.318, 223.87234, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 14, 2192.9639, -5667.488, 226.60933, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 15, 2216.6958, -5666.614, 227.17487, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 16, 2239.52, -5662.33, 225.53343, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 17, 2268.4338, -5657.076, 235.63121, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 18, 2287.046, -5656.75, 240.62886, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 19, 2309.2043, -5661.4443, 247.0074, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 20, 2351.9978, -5662.8345, 257.7307, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 21, 2364.1191, -5674.1045, 261.2846, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 22, 2377.1514, -5685.0273, 263.00766, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 23, 2393.9202, -5693.487, 266.6036, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 24, 2426.886, -5704.546, 272.8778, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 25, 2453.9087, -5714.8345, 280.70688, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 26, 2481.3599, -5727.7163, 288.59546, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 27, 2504.4014, -5738.671, 295.7286, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 28, 2535.6948, -5745.617, 299.1967, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 29, 2583.6953, -5746.1797, 305.99576, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker E: 22 nodes, waits 16.1 s at node 5 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273440;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273440, 1, 2235.3525, -5612.4067, 236.4885, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 2, 2221.7864, -5611.9126, 232.30446, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 3, 2208.39, -5611.386, 229.98804, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 4, 2200.207, -5611.152, 228.66266, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 5, 2189.5889, -5609.423, 227.83418, 3.054, 0, 16100, 0, 0, 0, 100, 0),
(1273440, 6, 2207.3186, -5600.283, 229.88203, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 7, 2223.2793, -5592.795, 232.69214, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 8, 2235.4446, -5589.475, 237.27545, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 9, 2252.1235, -5584.776, 242.14516, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 10, 2262.279, -5595.745, 240.98195, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 11, 2271.9023, -5606.1934, 239.57407, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 12, 2288.501, -5612.4316, 241.75258, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 13, 2308.3618, -5615.071, 245.96283, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 14, 2329.3555, -5616.237, 250.02249, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 15, 2356.101, -5623.9946, 256.73993, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 16, 2373.9636, -5641.338, 264.10376, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 17, 2401.9082, -5661.7246, 267.34427, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 18, 2429.7273, -5676.359, 275.22867, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 19, 2472.888, -5693.617, 285.669, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 20, 2484.9067, -5674.6294, 290.14194, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 21, 2509.0117, -5650.6562, 297.88345, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 22, 2545.3574, -5630.534, 306.47897, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker F: 26 nodes, waits 16.1 s at node 4 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273450;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273450, 1, 2067.1064, -5764.166, 221.99686, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 2, 2079.3425, -5770.9453, 222.59221, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 3, 2089.9797, -5775.0825, 223.15222, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 4, 2099.5808, -5780.327, 223.15698, 4.66, 0, 16100, 0, 0, 0, 100, 0),
(1273450, 5, 2114.8025, -5777.4795, 223.25122, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 6, 2127.4736, -5769.451, 221.37622, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 7, 2143.8103, -5754.78, 221.37196, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 8, 2159.52, -5731.6445, 222.80582, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 9, 2172.4805, -5712.9395, 227.76457, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 10, 2190.02, -5701.1367, 228.08627, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 11, 2204.8516, -5707.2476, 228.08626, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 12, 2221.312, -5713.443, 227.91658, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 13, 2236.5579, -5709.333, 229.90921, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 14, 2251.3694, -5704.643, 233.09604, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 15, 2279.3691, -5705.299, 238.05634, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 16, 2292.3438, -5704.4355, 241.23882, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 17, 2312.9177, -5703.497, 246.74529, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 18, 2352.356, -5707.209, 255.5776, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 19, 2367.8088, -5704.8335, 260.38327, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 20, 2379.3713, -5702.286, 263.13287, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 21, 2396.1719, -5699.7305, 267.7031, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 22, 2409.8057, -5698.101, 270.36255, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 23, 2427.7776, -5692.853, 273.4922, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 24, 2455.7017, -5687.568, 280.65985, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 25, 2473.4023, -5678.2993, 286.7589, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 26, 2499.2764, -5654.715, 294.41245, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker G: 24 nodes, waits 16.1 s at node 5 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273460;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273460, 1, 2188.6846, -5834.1587, 229.15921, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 2, 2184.2043, -5823.226, 226.86783, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 3, 2175.264, -5813.913, 225.15417, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 4, 2165.4148, -5807.1846, 223.21432, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 5, 2156.1233, -5799.394, 222.74185, 2.147, 0, 16100, 0, 0, 0, 100, 0),
(1273460, 6, 2171.826, -5800.195, 223.86935, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 7, 2184.3223, -5792.326, 225.00642, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 8, 2195.6736, -5781.0117, 225.10779, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 9, 2212.2336, -5763.541, 226.9771, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 10, 2227.9648, -5755.6045, 228.36636, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 11, 2250.0051, -5755.921, 233.082, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 12, 2262.2087, -5747.3413, 234.80554, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 13, 2282.3494, -5745.071, 238.27434, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 14, 2299.8694, -5746.96, 242.53142, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 15, 2320.229, -5748.6807, 244.95055, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 16, 2340.3013, -5759.5093, 251.6984, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 17, 2366.9294, -5766.28, 258.13168, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 18, 2377.5813, -5764.8906, 261.47876, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 19, 2405.1487, -5765.8164, 264.9618, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 20, 2420.6572, -5770.951, 267.55322, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 21, 2433.5078, -5762.695, 273.63596, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 22, 2452.472, -5750.1367, 283.47318, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 23, 2480.8633, -5733.3145, 288.61905, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 24, 2511.6672, -5712.86, 299.19373, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker H: 13 nodes, waits 16.1 s at node 4 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273470;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273470, 1, 2336.2722, -5784.846, 248.91035, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 2, 2354.8652, -5791.0215, 253.7954, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 3, 2367.976, -5799.164, 257.23587, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 4, 2375.0754, -5815.53, 257.30408, 1.012, 0, 16100, 0, 0, 0, 100, 0),
(1273470, 5, 2392.7427, -5805.0522, 260.52216, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 6, 2413.2693, -5804.313, 263.4514, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 7, 2435.1501, -5812.499, 269.96466, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 8, 2451.1377, -5817.7017, 274.12662, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 9, 2479.7957, -5825.804, 275.25143, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 10, 2516.801, -5836.6, 277.47955, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 11, 2541.595, -5843.2095, 282.77893, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 12, 2564.6438, -5849.118, 288.14795, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 13, 2587.5254, -5849.4546, 293.8425, NULL, 0, 0, 0, 0, 0, 100, 0);
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23725 AND `guid`=112321; -- Stone Giant, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23725 AND `guid`=112341; -- Stone Giant, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=23725 AND `guid`=112342; -- Stone Giant, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23725 AND `guid`=112343; -- Stone Giant, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23725 AND `guid`=112344; -- Stone Giant, on its sniffed spot
DELETE FROM `smart_scripts` WHERE `entryorguid`=23725 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-127340, -127341, -127342, -127343, -127344, -127345, -127346, -127347) AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2372500, 2372501) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23725, 0, 0, 1, 8, 0, 100, 0, 49859, 0, 0, 0, 0, 0, 11, 43564, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - On Spellhit ''Rune of Command'' - Cast ''Captive Stone Giant Kill Credit'''),
(23725, 0, 1, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - On Link - Evade'),
(23725, 0, 2, 0, 109, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - On Path Ended - Despawn'),
(23725, 0, 3, 0, 8, 0, 100, 1, 43666, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - On Spellhit ''Deactivate Runes'' - Despawn Instant'),
(23725, 0, 4, 0, 0, 0, 100, 0, 2600, 12700, 15400, 33600, 0, 0, 11, 49675, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - In Combat - Cast ''Stone Stomp'' (Runed Stone Giant only)'),
(23725, 0, 5, 0, 0, 0, 100, 0, 6100, 16000, 25900, 63300, 0, 0, 11, 49717, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - In Combat - Cast ''Rune Fist'' (Runed Stone Giant only)'),
(-127340, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2372500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant A - On Respawn - Run Script'),
(-127340, 0, 1001, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 232, 1273400, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant A - On Action 1 Done - Start Path 1273400'),
(-127340, 0, 1002, 0, 108, 0, 100, 0, 6, 1273400, 0, 0, 0, 0, 80, 2372501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant A - On Point 6 of Path 1273400 Reached - Run Script'),
(-127341, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2372500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant B - On Respawn - Run Script'),
(-127341, 0, 1001, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 232, 1273410, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant B - On Action 1 Done - Start Path 1273410'),
(-127341, 0, 1002, 0, 108, 0, 100, 0, 4, 1273410, 0, 0, 0, 0, 80, 2372501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant B - On Point 4 of Path 1273410 Reached - Run Script'),
(-127342, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2372500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant C - On Respawn - Run Script'),
(-127342, 0, 1001, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 232, 1273420, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant C - On Action 1 Done - Start Path 1273420'),
(-127342, 0, 1002, 0, 108, 0, 100, 0, 4, 1273420, 0, 0, 0, 0, 80, 2372501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant C - On Point 4 of Path 1273420 Reached - Run Script'),
(-127343, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2372500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant D - On Respawn - Run Script'),
(-127343, 0, 1001, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 232, 1273430, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant D - On Action 1 Done - Start Path 1273430'),
(-127343, 0, 1002, 0, 108, 0, 100, 0, 4, 1273430, 0, 0, 0, 0, 80, 2372501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant D - On Point 4 of Path 1273430 Reached - Run Script'),
(-127344, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2372500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant E - On Respawn - Run Script'),
(-127344, 0, 1001, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 232, 1273440, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant E - On Action 1 Done - Start Path 1273440'),
(-127344, 0, 1002, 0, 108, 0, 100, 0, 5, 1273440, 0, 0, 0, 0, 80, 2372501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant E - On Point 5 of Path 1273440 Reached - Run Script'),
(-127345, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2372500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant F - On Respawn - Run Script'),
(-127345, 0, 1001, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 232, 1273450, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant F - On Action 1 Done - Start Path 1273450'),
(-127345, 0, 1002, 0, 108, 0, 100, 0, 4, 1273450, 0, 0, 0, 0, 80, 2372501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant F - On Point 4 of Path 1273450 Reached - Run Script'),
(-127346, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2372500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant G - On Respawn - Run Script'),
(-127346, 0, 1001, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 232, 1273460, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant G - On Action 1 Done - Start Path 1273460'),
(-127346, 0, 1002, 0, 108, 0, 100, 0, 5, 1273460, 0, 0, 0, 0, 80, 2372501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant G - On Point 5 of Path 1273460 Reached - Run Script'),
(-127347, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2372500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant H - On Respawn - Run Script'),
(-127347, 0, 1001, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 232, 1273470, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant H - On Action 1 Done - Start Path 1273470'),
(-127347, 0, 1002, 0, 108, 0, 100, 0, 4, 1273470, 0, 0, 0, 0, 80, 2372501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant H - On Point 4 of Path 1273470 Reached - Run Script'),
(2372500, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 19, 24030, 30, 0, 0, 0, 0, 0, 0, 'Stone Giant - Actionlist - Do Action 1 (Closest ''Iron Rune Stonecaller'')'),
(2372500, 9, 1, 0, 0, 0, 100, 0, 10900, 10900, 0, 0, 0, 0, 36, 24329, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - Actionlist - Update Template To ''Runed Stone Giant'''),
(2372500, 9, 2, 0, 0, 0, 100, 0, 3600, 3600, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - Actionlist - Do Action 1 (Self)'),
(2372501, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 19, 23796, 20, 0, 0, 0, 0, 0, 0, 'Stone Giant - Actionlist - Do Action 1 (Closest ''Iron Rune Binder'')');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup` IN (5, 6) AND `SourceEntry`=23725 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 5, 23725, 0, 0, 31, 1, 3, 24329, 0, 0, 0, 0, '', 'Stone Giant: Stone Stomp only as Runed Stone Giant'),
(22, 6, 23725, 0, 0, 31, 1, 3, 24329, 0, 0, 0, 0, '', 'Stone Giant: Rune Fist only as Runed Stone Giant');

-- Iron Rune Binder 23796: the eighth Binder, at the C route's stop, was missing. In combat Binders cast Flame Shock
-- (first 4.5-11.2 s in) and Rune of Binding once (4.8-11.2 s in), and flee at 15% health. Only one fight lasted for
-- a second Flame Shock (12.6 s after the first), so its 12-15 s repeat is an estimate around that gap.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=23796; -- Iron Rune Binder
DELETE FROM `creature` WHERE `guid` IN (127348) AND `id`=23796;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(127348, 23796, 571, 0, 0, 1, 1, 0, 1939.9653, -5506.189, 207.91528, 5.375614, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL); -- Iron Rune Binder, binds walker C
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23796 AND `guid`=118815; -- Iron Rune Binder, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23796 AND `guid`=118820; -- Iron Rune Binder, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23796 AND `guid`=118821; -- Iron Rune Binder, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23796 AND `guid`=118823; -- Iron Rune Binder, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23796 AND `guid`=118824; -- Iron Rune Binder, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23796 AND `guid`=118825; -- Iron Rune Binder, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23796 AND `guid`=118808; -- Iron Rune Binder, on its sniffed spot
DELETE FROM `creature_text` WHERE `CreatureID`=23796;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(23796, 0, 0, 'Go now! Do the bidding of your masters!', 12, 0, 100, 0, 0, 0, 23163, 0, 'Iron Rune Binder');
DELETE FROM `smart_scripts` WHERE `entryorguid`=23796 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=2379600 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23796, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2379600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Binder - On Action 1 Done - Run Script'),
(23796, 0, 1, 0, 0, 0, 100, 0, 4500, 11200, 12000, 15000, 0, 0, 11, 15039, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Binder - In Combat - Cast ''Flame Shock'''),
(23796, 0, 2, 0, 0, 0, 100, 0, 4800, 11200, 0, 0, 0, 0, 11, 48599, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Binder - In Combat - Cast ''Rune of Binding'''),
(23796, 0, 3, 0, 2, 0, 100, 1, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Binder - Between 0-15% Health - Flee For Assist'),
(2379600, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 43270, 0, 0, 0, 0, 0, 19, 24329, 20, 0, 0, 0, 0, 0, 0, 'Iron Rune Binder - Actionlist - Cast ''Bind Stone Giant'' (Closest ''Runed Stone Giant'')'),
(2379600, 9, 1, 0, 0, 0, 100, 0, 10100, 10100, 0, 0, 0, 0, 5, 25, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Binder - Actionlist - Play Emote 25'),
(2379600, 9, 2, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Binder - Actionlist - Say Line 0');

-- Iron Rune Guardian 24212: three spots were missing (two at the new Binder). Guardians cast Guardian Rune when they
-- enter combat (82 of 84 fights) and Guardian Strike 1.6-9.7 s in, then every 1.5-6.5 s.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=24212; -- Iron Rune Guardian
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24212 AND `guid`=109796; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24212 AND `guid`=109797; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24212 AND `guid`=109798; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109799; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109800; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109805; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109806; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109807; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109808; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109809; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109810; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109812; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109815; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109816; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109817; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109818; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=51831, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109819; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109820; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109823; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109824; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109825; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109826; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109827; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109828; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109829; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109830; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109831; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109832; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109833; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109834; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109835; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109836; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109837; -- Iron Rune Guardian, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24212 AND `guid`=109838; -- Iron Rune Guardian, on its sniffed spot
DELETE FROM `creature` WHERE `guid` IN (127349, 127350, 127351) AND `id`=24212;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(127349, 24212, 571, 0, 0, 1, 1, 2, 1923.4857, -5604.5005, 217.1398, 4.049164, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Iron Rune Guardian, pick
(127350, 24212, 571, 0, 0, 1, 1, 1, 1941.3435, -5490.7603, 206.91638, 5.5676003, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Iron Rune Guardian, two-handed sword
(127351, 24212, 571, 0, 0, 1, 1, 1, 1949.6068, -5488.8896, 206.91531, 4.310963, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL); -- Iron Rune Guardian, two-handed sword
-- Each Guardian holds the same weapon and emote state in every capture (both branches): pick and mining, or a
-- two-handed sword with or without the two-handed ready stance. AC rolled the weapon and gave some a wood-chop emote.
-- The addon rows keep the weapon drawn (bytes2 1), as sniffed and as AC does for spawns without an addon.
UPDATE `creature` SET `equipment_id`=1 WHERE `id`=24212 AND `guid` IN (109796, 109797, 109798, 109805, 109806, 109807, 109809, 109810, 109815, 109816, 109817, 109818, 109829, 109832, 109833, 109834, 109835, 109836, 109837, 109838); -- Iron Rune Guardian, two-handed sword
UPDATE `creature` SET `equipment_id`=2 WHERE `id`=24212 AND `guid` IN (109799, 109800, 109808, 109812, 109819, 109820, 109823, 109824, 109825, 109826, 109827, 109828, 109830, 109831); -- Iron Rune Guardian, pick
DELETE FROM `creature_addon` WHERE `guid` IN (109799, 109800, 109805, 109806, 109807, 109808, 109809, 109810, 109812, 109819, 109820, 109823, 109824, 109825, 109826, 109827, 109828, 109830, 109831, 127349);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(109799, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining
(109800, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining
(109805, 0, 0, 0, 1, 375, 0, ''), -- Iron Rune Guardian, two-handed ready
(109806, 0, 0, 0, 1, 375, 0, ''), -- Iron Rune Guardian, two-handed ready
(109807, 0, 0, 0, 1, 375, 0, ''), -- Iron Rune Guardian, two-handed ready
(109808, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining
(109809, 0, 0, 0, 1, 375, 0, ''), -- Iron Rune Guardian, two-handed ready
(109810, 0, 0, 0, 1, 375, 0, ''), -- Iron Rune Guardian, two-handed ready
(109812, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining
(109819, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining
(109820, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining
(109823, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining (was wood-chop)
(109824, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining (was wood-chop)
(109825, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining (was wood-chop)
(109826, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining (was wood-chop)
(109827, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining
(109828, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining (was wood-chop)
(109830, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining (was wood-chop)
(109831, 0, 0, 0, 1, 233, 0, ''), -- Iron Rune Guardian, mining (was wood-chop)
(127349, 0, 0, 0, 1, 233, 0, ''); -- Iron Rune Guardian, mining
DELETE FROM `smart_scripts` WHERE `entryorguid`=24212 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24212, 0, 0, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 49643, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Guardian - On Aggro - Cast ''Guardian Rune'''),
(24212, 0, 1, 0, 0, 0, 100, 0, 1600, 9700, 1500, 6500, 0, 0, 11, 49644, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Guardian - In Combat - Cast ''Guardian Strike''');

-- Iron Rune Stonecaller 24030: the casters stand in pairs at each giant spawn point and cast Summon Stone Giant every
-- 45-46 s; the C and D pairs were missing. Nine others wander up to 10 yd (90% of 3.4.x moves end within 9 yd of home);
-- one of them was missing and AC had one as static. The pair by the northern camp talks (random emote every 3.6-11.4
-- s, 303 gaps) and never casts. In combat they cast Fireball (first 2.9-9.6 s in, every 8.1-13 s) and Summon Fissure
-- (2.9-9.8 s in, every 17.8-22.7 s) with "A crack begins to open beneath your feet." Rows near a CO2 move onto it.
-- The channel runs from guid scripts on the static casters; the shared combat rows stay on the entry. A caster in
-- a fight skips the cast for a spawning walker (4 of 863 sniffed Summon Stone Giant casts fall in a fight).
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|134217728 WHERE `entry`=24030; -- Iron Rune Stonecaller
DELETE FROM `creature` WHERE `guid` IN (127352, 127353, 127354, 127355, 127356) AND `id`=24030;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(127352, 24030, 571, 0, 0, 1, 1, 0, 1975.8325, -5539.978, 216.41542, 5.3930674, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Stonecaller, channels at spawn point C
(127353, 24030, 571, 0, 0, 1, 1, 0, 1993.6002, -5540.0156, 216.92688, 4.1713367, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Stonecaller, channels at spawn point C
(127354, 24030, 571, 0, 0, 1, 1, 0, 2009.5553, -5651.245, 217.57703, 0.4537856, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Stonecaller, channels at spawn point D
(127355, 24030, 571, 0, 0, 1, 1, 0, 2009.426, -5640.578, 218.01947, 5.497787, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Stonecaller, channels at spawn point D
(127356, 24030, 571, 0, 0, 1, 1, 0, 1942.813, -5482.592, 206.83008, 4.533388, 300, 10, 0, 1, 0, 1, 0, 0, 0, '', 46158, 2, NULL); -- Iron Rune Stonecaller, wanders
UPDATE `creature` SET `position_x`=2012.6423, `position_y`=-5734.349, `position_z`=220.2862, `orientation`=4.1593986, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=47800, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117167; -- Iron Rune Stonecaller, wanders (was 8.2 yd away, was static)
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117171; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117172; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=50664, `CreateObject`=1 WHERE `id`=24030 AND `guid`=117173; -- Iron Rune Stonecaller, wanders (was wander 5)
UPDATE `creature` SET `position_x`=2143.1924, `position_y`=-5882.889, `position_z`=225.80354, `orientation`=1.8801721, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117174; -- Iron Rune Stonecaller, wanders (was 3.8 yd away, was wander 5)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117175; -- Iron Rune Stonecaller, talks
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117176; -- Iron Rune Stonecaller, talks
UPDATE `creature` SET `position_x`=2082.5955, `position_y`=-5508.1997, `position_z`=228.45966, `orientation`=4.904375, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117178; -- Iron Rune Stonecaller, channels (was 1.9 yd away)
UPDATE `creature` SET `position_x`=2112.231, `position_y`=-5825.1147, `position_z`=223.88808, `orientation`=4.346513, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117179; -- Iron Rune Stonecaller, wanders (was 3.8 yd away, was wander 5)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117180; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117181; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `position_x`=2190.758, `position_y`=-5685.9126, `position_z`=228.16959, `orientation`=4.9072123, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117182; -- Iron Rune Stonecaller, wanders (was 2.1 yd away, was wander 5)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117183; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117184; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24030 AND `guid`=117185; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `position_x`=1955.982, `position_y`=-5698.123, `position_z`=215.91673, `orientation`=0.6293013, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117186; -- Iron Rune Stonecaller, wanders (was 2.6 yd away, was wander 5)
UPDATE `creature` SET `position_x`=2198.9531, `position_y`=-5574.2397, `position_z`=230.60258, `orientation`=3.7900877, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117187; -- Iron Rune Stonecaller, wanders (was 6.9 yd away, was wander 5)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117188; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117189; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117190; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117191; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `position_x`=2171.6824, `position_y`=-5484.4756, `position_z`=242.22368, `orientation`=2.5603156, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117192; -- Iron Rune Stonecaller, wanders (was 0.5 yd away, was wander 5)
DELETE FROM `creature_text` WHERE `CreatureID`=24030;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(24030, 0, 0, 'A crack begins to open beneath your feet.', 16, 0, 100, 0, 0, 0, 27117, 0, 'Iron Rune Stonecaller');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (24030, -117171, -117172, -117175, -117176, -117178, -117180, -117181, -117183, -117184, -117185, -117188, -117189, -117190, -117191, -127352, -127353, -127354, -127355) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24030, 0, 1, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 43269, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - On Action 1 Done - Cast ''Summon Stone Giant'''),
(24030, 0, 2, 0, 0, 0, 100, 0, 2900, 9600, 8100, 13000, 0, 0, 11, 9053, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - In Combat - Cast ''Fireball'''),
(24030, 0, 3, 4, 0, 0, 100, 0, 2900, 9800, 17800, 22700, 0, 0, 11, 49649, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - In Combat - Cast ''Summon Fissure'''),
(24030, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - On Link - Say Line 0'),
(-117171, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-117172, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-117175, 0, 1000, 0, 1, 0, 100, 0, 3600, 11400, 3600, 11400, 0, 0, 10, 273, 274, 6, 396, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Play Random Emote'),
(-117176, 0, 1000, 0, 1, 0, 100, 0, 3600, 11400, 3600, 11400, 0, 0, 10, 273, 274, 6, 396, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Play Random Emote'),
(-117178, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-117180, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-117181, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-117183, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-117184, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-117185, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-117188, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-117189, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-117190, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-117191, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-127352, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-127353, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-127354, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant'''),
(-127355, 0, 1000, 0, 1, 0, 100, 0, 1000, 45000, 45000, 46000, 0, 0, 11, 43269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Stonecaller - Out of Combat - Cast ''Summon Stone Giant''');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=2 AND `SourceEntry`=24030 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 2, 24030, 0, 0, 106, 1, 0, 0, 0, 1, 0, 0, '', 'Iron Rune Stonecaller: summons a walker only out of combat');

-- Iron Rune Sentinel 24316: 14 patrols (one Sentinel each) and one that stands guard (CO2s in 3.4.x and 12.0.1).
-- AC paths are replaced with the sniffed ones: 12 walk back and forth, two loop one way. Four patrols and the guard
-- were missing (one of them was a wanderer). Rune Detonation comes 6.4-10.1 s in, then every 17.8-21.1 s, with
-- "A rune on %s begins to glow brightly!" (26 of 33 casts in builds that parse chat, 0.1 s after the cast).
DELETE FROM `creature` WHERE `guid` IN (127357, 127358, 127359, 127360) AND `id`=24316;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(127357, 24316, 571, 0, 0, 1, 1, 0, 1903.9202, -5494.453, 204.65437, 5.351, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Sentinel, patrol, 6 nodes back and forth
(127358, 24316, 571, 0, 0, 1, 1, 0, 1955.2213, -5615.2905, 220.69461, 0.021, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Sentinel, patrol, 7 nodes back and forth
(127359, 24316, 571, 0, 0, 1, 1, 0, 1968.3984, -5504.753, 209.49898, 0.344, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Sentinel, patrol, 8 nodes back and forth
(127360, 24316, 571, 0, 0, 1, 1, 0, 2125.5977, -5882.578, 225.50388, 1.6929693, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL); -- Iron Rune Sentinel, stands guard
UPDATE `creature` SET `position_x`=1884.3091, `position_y`=-5646.7236, `position_z`=217.32631, `orientation`=0.761, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120140; -- Iron Rune Sentinel, patrol, 6 nodes back and forth
UPDATE `creature` SET `position_x`=2021.4939, `position_y`=-5719.9795, `position_z`=220.32124, `orientation`=1.433, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120137; -- Iron Rune Sentinel, patrol, 8 nodes back and forth
UPDATE `creature` SET `position_x`=2027.6133, `position_y`=-5777.35, `position_z`=222.40291, `orientation`=6.066, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120147; -- Iron Rune Sentinel, patrol, 9 nodes back and forth
UPDATE `creature` SET `position_x`=2058.5166, `position_y`=-5526.549, `position_z`=221.89078, `orientation`=5.351, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120136; -- Iron Rune Sentinel, patrol, 8 nodes back and forth
UPDATE `creature` SET `position_x`=2092.4585, `position_y`=-5546.129, `position_z`=224.85881, `orientation`=4.046, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120142; -- Iron Rune Sentinel, patrol, 5 nodes back and forth
UPDATE `creature` SET `position_x`=2087.5615, `position_y`=-5731.994, `position_z`=220.43681, `orientation`=5.058, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120152; -- Iron Rune Sentinel, patrol, 10 nodes loop
UPDATE `creature` SET `position_x`=2109.9817, `position_y`=-5490.652, `position_z`=232.37329, `orientation`=5.239, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120151; -- Iron Rune Sentinel, patrol, 6 nodes back and forth
UPDATE `creature` SET `position_x`=2121.0635, `position_y`=-5645.7446, `position_z`=221.94934, `orientation`=5.211, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120150; -- Iron Rune Sentinel, patrol, 7 nodes back and forth
UPDATE `creature` SET `position_x`=2194.703, `position_y`=-5891.0796, `position_z`=230.81065, `orientation`=0.652, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120132; -- Iron Rune Sentinel, patrol, 8 nodes back and forth
UPDATE `creature` SET `position_x`=2211.655, `position_y`=-5736.5522, `position_z`=226.29362, `orientation`=6.237, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120149; -- Iron Rune Sentinel, patrol, 6 nodes back and forth
UPDATE `creature` SET `position_x`=2197.9844, `position_y`=-5656.1553, `position_z`=224.2975, `orientation`=1.225, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120148; -- Iron Rune Sentinel, patrol, 14 nodes loop (was wander 5)
DELETE FROM `creature_addon` WHERE `guid` IN (120140, 120137, 120147, 120136, 120142, 120152, 120151, 120150, 120132, 120149, 120148, 127357, 127358, 127359);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(120140, 1201400, 0, 0, 1, 0, 0, ''),
(120137, 1201370, 0, 0, 1, 0, 0, ''),
(120147, 1201470, 0, 0, 1, 0, 0, ''),
(120136, 1201360, 0, 0, 1, 0, 0, ''),
(120142, 1201420, 0, 0, 1, 0, 0, ''),
(120152, 1201520, 0, 0, 1, 0, 0, ''),
(120151, 1201510, 0, 0, 1, 0, 0, ''),
(120150, 1201500, 0, 0, 1, 0, 0, ''),
(120132, 1201320, 0, 0, 1, 0, 0, ''),
(120149, 1201490, 0, 0, 1, 0, 0, ''),
(120148, 1201480, 0, 0, 1, 0, 0, ''),
(127357, 1273570, 0, 0, 1, 0, 0, ''),
(127358, 1273580, 0, 0, 1, 0, 0, ''),
(127359, 1273590, 0, 0, 1, 0, 0, '');
DELETE FROM `waypoint_data` WHERE `id`=1201400;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201400, 1, 1884.3091, -5646.7236, 217.32631, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 2, 1892.5592, -5638.8716, 217.32422, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 3, 1909.9275, -5639.1294, 215.77533, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 4, 1922.7539, -5645.5156, 215.24063, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 5, 1938.0192, -5630.8647, 216.97281, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 6, 1946.2871, -5616.0234, 220.13052, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 7, 1938.0192, -5630.8647, 216.97281, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 8, 1922.7539, -5645.5156, 215.24063, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 9, 1909.9275, -5639.1294, 215.77533, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 10, 1892.5592, -5638.8716, 217.32422, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201370;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201370, 1, 2021.4939, -5719.9795, 220.32124, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 2, 2023.8025, -5703.3496, 219.11507, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 3, 2029.1786, -5686.1494, 218.91219, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 4, 2039.3329, -5678.125, 219.05122, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 5, 2047.0603, -5682.412, 219.30122, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 6, 2058.6672, -5693.4067, 219.42622, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 7, 2070.5273, -5706.6055, 219.75676, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 8, 2080.9778, -5718.0986, 220.50676, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 9, 2070.5273, -5706.6055, 219.75676, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 10, 2058.6672, -5693.4067, 219.42622, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 11, 2047.0603, -5682.412, 219.30122, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 12, 2039.3329, -5678.125, 219.05122, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 13, 2029.1786, -5686.1494, 218.91219, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 14, 2023.8025, -5703.3496, 219.11507, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201470;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201470, 1, 2027.6133, -5777.35, 222.40291, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 2, 2046.4648, -5781.5166, 223.04834, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 3, 2065.5986, -5785.3716, 222.12732, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 4, 2080.9197, -5797.2563, 223.16975, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 5, 2102.0134, -5801.183, 223.55093, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 6, 2120.6606, -5798.3516, 223.12622, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 7, 2135.9531, -5812.694, 223.75818, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 8, 2148.7808, -5831.2334, 226.60596, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 9, 2157.5212, -5852.807, 228.05223, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 10, 2148.7808, -5831.2334, 226.60596, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 11, 2135.9531, -5812.694, 223.75818, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 12, 2120.6606, -5798.3516, 223.12622, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 13, 2102.0134, -5801.183, 223.55093, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 14, 2080.9197, -5797.2563, 223.16975, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 15, 2065.5986, -5785.3716, 222.12732, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 16, 2046.4648, -5781.5166, 223.04834, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201360;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201360, 1, 2058.5166, -5526.549, 221.89078, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 2, 2069.4336, -5541.25, 221.14153, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 3, 2074.6792, -5557.421, 221.11845, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 4, 2070.8523, -5571.7764, 222.44797, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 5, 2079.9055, -5589.1377, 221.13672, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 6, 2089.0603, -5614.2344, 219.88542, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 7, 2095.9268, -5639.45, 220.25578, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 8, 2121.196, -5641.171, 221.55249, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 9, 2095.9268, -5639.45, 220.25578, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 10, 2089.0603, -5614.2344, 219.88542, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 11, 2079.9055, -5589.1377, 221.13672, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 12, 2070.8523, -5571.7764, 222.44797, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 13, 2074.6792, -5557.421, 221.11845, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 14, 2069.4336, -5541.25, 221.14153, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201420;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201420, 1, 2092.4585, -5546.129, 224.85881, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 2, 2079.331, -5562.839, 222.2238, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 3, 2071.025, -5584.2817, 221.69724, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 4, 2083.356, -5599.272, 219.8984, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 5, 2078.5464, -5616.569, 220.01042, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 6, 2083.356, -5599.272, 219.8984, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 7, 2071.025, -5584.2817, 221.69724, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 8, 2079.331, -5562.839, 222.2238, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201520;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201520, 1, 2087.5615, -5731.994, 220.43681, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 2, 2095.204, -5753.251, 222.19974, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 3, 2118.8716, -5771.0503, 222.38782, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 4, 2142.4023, -5766.3164, 222.00905, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 5, 2155.296, -5747.432, 221.38405, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 6, 2154.0715, -5724.277, 222.82344, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 7, 2137.5464, -5711.46, 222.50386, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 8, 2119.8945, -5707.6157, 221.25746, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 9, 2101.3574, -5712.303, 219.69496, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 10, 2093.5806, -5721.9146, 220.04097, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201510;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201510, 1, 2109.9817, -5490.652, 232.37329, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 2, 2121.1619, -5509.8843, 231.51323, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 3, 2129.5217, -5523.546, 231.35576, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 4, 2136.9075, -5543.983, 228.98952, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 5, 2142.755, -5558.0654, 225.35963, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 6, 2157.298, -5574.7104, 224.68762, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 7, 2142.755, -5558.0654, 225.35963, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 8, 2136.9075, -5543.983, 228.98952, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 9, 2129.5217, -5523.546, 231.35576, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 10, 2121.1619, -5509.8843, 231.51323, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201500;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201500, 1, 2121.0635, -5645.7446, 221.94934, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 2, 2128.2239, -5658.9023, 223.68945, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 3, 2133.8035, -5675.1816, 224.33029, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 4, 2152.2612, -5679.823, 223.68063, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 5, 2165.6245, -5697.6694, 225.69748, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 6, 2168.6082, -5717.0137, 226.49597, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 7, 2160.3508, -5747.2837, 221.81361, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 8, 2168.6082, -5717.0137, 226.49597, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 9, 2165.6245, -5697.6694, 225.69748, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 10, 2152.2612, -5679.823, 223.68063, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 11, 2133.8035, -5675.1816, 224.33029, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 12, 2128.2239, -5658.9023, 223.68945, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201320;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201320, 1, 2194.703, -5891.0796, 230.81065, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 2, 2205.2417, -5883.0425, 233.89078, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 3, 2214.582, -5867.4185, 234.28922, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 4, 2235.6733, -5835.96, 232.50156, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 5, 2251.3535, -5816.033, 234.38017, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 6, 2273.8787, -5816.688, 239.17361, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 7, 2295.339, -5816.5527, 245.17899, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 8, 2320.8901, -5817.752, 251.47025, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 9, 2295.339, -5816.5527, 245.17899, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 10, 2273.8787, -5816.688, 239.17361, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 11, 2251.3535, -5816.033, 234.38017, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 12, 2235.6733, -5835.96, 232.50156, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 13, 2214.582, -5867.4185, 234.28922, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 14, 2205.2417, -5883.0425, 233.89078, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201490;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201490, 1, 2211.655, -5736.5522, 226.29362, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 2, 2245.385, -5738.096, 230.99579, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 3, 2262.1829, -5751.482, 235.2674, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 4, 2284.9001, -5752.7314, 238.88542, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 5, 2304.6855, -5749.8027, 243.73058, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 6, 2318.365, -5752.4604, 244.26329, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 7, 2304.6855, -5749.8027, 243.73058, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 8, 2284.9001, -5752.7314, 238.88542, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 9, 2262.1829, -5751.482, 235.2674, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 10, 2245.385, -5738.096, 230.99579, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201480;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201480, 1, 2197.9844, -5656.1553, 224.2975, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 2, 2203.4062, -5641.092, 227.21628, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 3, 2213.9136, -5629.866, 231.11421, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 4, 2228.832, -5634.0444, 233.44272, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 5, 2249.0852, -5634.1436, 235.40979, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 6, 2269.2083, -5642.438, 236.99487, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 7, 2292.7344, -5652.284, 241.89893, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 8, 2298.9446, -5677.035, 244.07292, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 9, 2290.3887, -5702.401, 240.8095, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 10, 2276.851, -5704.4595, 237.45988, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 11, 2257.8933, -5700.3843, 233.85309, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 12, 2242.6602, -5694.6733, 231.26263, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 13, 2223.412, -5683.846, 227.96332, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 14, 2210.2683, -5666.6724, 226.84076, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1273570;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273570, 1, 1903.9202, -5494.453, 204.65437, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 2, 1913.8678, -5507.864, 205.92545, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 3, 1908.9497, -5539.804, 209.13799, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 4, 1907.2565, -5562.448, 214.40556, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 5, 1911.4587, -5574.446, 214.57016, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 6, 1912.5569, -5589.9575, 215.36752, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 7, 1911.4587, -5574.446, 214.57016, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 8, 1907.2565, -5562.448, 214.40556, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 9, 1908.9497, -5539.804, 209.13799, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 10, 1913.8678, -5507.864, 205.92545, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1273580;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273580, 1, 1955.2213, -5615.2905, 220.69461, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 2, 1981.171, -5614.742, 221.34833, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 3, 1992.1228, -5599.499, 222.85011, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 4, 2007.0482, -5595.3486, 222.04121, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 5, 2016.2834, -5588.715, 220.06393, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 6, 2020.9154, -5575.803, 219.29495, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 7, 2031.9224, -5566.52, 218.38585, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 8, 2020.9154, -5575.803, 219.29495, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 9, 2016.2834, -5588.715, 220.06393, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 10, 2007.0482, -5595.3486, 222.04121, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 11, 1992.1228, -5599.499, 222.85011, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 12, 1981.171, -5614.742, 221.34833, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1273590;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273590, 1, 1968.3984, -5504.753, 209.49898, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 2, 1990.762, -5496.733, 212.62695, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 3, 2009.2084, -5497.0273, 216.99788, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 4, 2027.6853, -5492.618, 221.19173, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 5, 2035.6786, -5481.9966, 222.305, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 6, 2045.1797, -5461.144, 221.9792, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 7, 2053.3254, -5447.9097, 222.00862, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 8, 2068.7239, -5447.5884, 225.3418, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 9, 2053.3254, -5447.9097, 222.00862, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 10, 2045.1797, -5461.144, 221.9792, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 11, 2035.6786, -5481.9966, 222.305, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 12, 2027.6853, -5492.618, 221.19173, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 13, 2009.2084, -5497.0273, 216.99788, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 14, 1990.762, -5496.733, 212.62695, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `creature_text` WHERE `CreatureID`=24316;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(24316, 0, 0, 'A rune on %s begins to glow brightly!', 16, 0, 100, 0, 0, 0, 26406, 0, 'Iron Rune Sentinel');
DELETE FROM `smart_scripts` WHERE `entryorguid`=24316 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24316, 0, 0, 1, 0, 0, 100, 0, 6400, 10100, 17800, 21100, 0, 0, 11, 48416, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Sentinel - In Combat - Cast ''Rune Detonation'''),
(24316, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Sentinel - On Link - Say Line 0');

-- Binder Murdis 24334 and his captive: the Captive Stone Giant carries Murdis Channel in every sniff (90 of 90), not
-- Elemental Prison; that aura and White Banish State sit on the Runed Orb beside them (99 of 99). Neither changes when
-- Murdis dies (66 deaths in view). Murdis fights like the other Binders: Rune of Binding 6.5-11.2 s in (8 of 10
-- fights) and Flame Shock 4.7-14.4 s in; no fight lasted long enough for a second Flame Shock, so it takes the
-- Binders' estimated 12-15 s repeat.
UPDATE `creature_template` SET `faction`=634, `VerifiedBuild`=54261 WHERE `entry` IN (24335, 24345); -- Runed Orb, Captive Stone Giant (was 14)
DELETE FROM `creature_addon` WHERE `guid` IN (97715, 98173);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(97715, 0, 0, 0, 1, 0, 0, '35709 43312'), -- Runed Orb
(98173, 0, 0, 0, 1, 0, 0, '43531'); -- Captive Stone Giant (was Elemental Prison)
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=24334; -- Binder Murdis
DELETE FROM `smart_scripts` WHERE `entryorguid`=24334 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24334, 0, 0, 0, 0, 0, 100, 0, 4700, 14400, 12000, 15000, 0, 0, 11, 15039, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Binder Murdis - In Combat - Cast ''Flame Shock'''),
(24334, 0, 1, 0, 0, 0, 100, 0, 6500, 11200, 0, 0, 0, 0, 11, 48599, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Binder Murdis - In Combat - Cast ''Rune of Binding''');

-- Summon Fissure Trigger 27832 is what the Stonecallers' Summon Fissure creates mid-fight (122 sightings, all
-- destroyed within seconds). None was ever seen at the lone static one AC spawns.
DELETE FROM `creature` WHERE `id`=27832 AND `guid` IN (113340);

-- The Lodestone: comparing the Rune Sample at the Broken Tablet. Seven sniffs agree to the tenth of a second: the Image
-- of Megalith and four Images of Stone Giant appear together on fixed spots. Megalith speaks four lines with a thrown
-- or unarmed attack before each (4.5, 9.4, 15.8 s), credits the player with the last line (20.5 s) and is gone at
-- 23.7 s. Two of the giants walk off at 18.8 s, the other two at 20.5 s, each on its own short path north-east, and
-- vanish about 0.5 s after their last node. AC had Megalith 1.5 yd off, the giants on other spots, the lines 2-5 s
-- early with no emotes, and all four walking about 120 yd to one point. Both images, the orb and the captive are
-- faction 634 in every sniff; the giants are also unselectable. Megalith pings his images (Set Data) after each
-- summon, so each one's ping count gives its slot as an event phase (first summoned: phase 4). On Megalith's signal
-- each walks its own waypoint path; the later pair's first node holds 1.7 s. Each also despawns on a timer ~1 s
-- after its walk.
UPDATE `event_scripts` SET `x`=2405.6333, `y`=-5737.7373, `z`=274.0469, `o`=1.0995574 WHERE `id`=15939 AND `command`=10; -- Image of Megalith (was 2406.49 -5739 274.02 o0.7039)
UPDATE `creature_template` SET `faction`=634, `VerifiedBuild`=54261 WHERE `entry`=24381; -- Image of Megalith (was 14)
UPDATE `creature_template` SET `faction`=634, `unit_flags`=`unit_flags`|33554432, `VerifiedBuild`=54261 WHERE `entry`=24385; -- Image of Stone Giant (was 14; adds UNIT_FLAG_NOT_SELECTABLE)
DELETE FROM `creature_text` WHERE `CreatureID`=24381;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(24381, 0, 0, 'Arise from the earth, my brothers!', 12, 0, 100, 61, 0, 0, 23311, 0, 'Image of Megalith'),
(24381, 1, 0, 'Our iron masters have a mission for us!', 12, 0, 100, 61, 0, 0, 23312, 0, 'Image of Megalith'),
(24381, 2, 0, 'Follow me into the mountains to carry out the plan of the masters!', 12, 0, 100, 35, 0, 0, 23315, 0, 'Image of Megalith'),
(24381, 3, 0, 'We will not fail!', 12, 0, 100, 35, 0, 0, 23332, 0, 'Image of Megalith');
DELETE FROM `smart_scripts` WHERE `entryorguid`=2438100 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2438100, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 24385, 3, 25600, 0, 0, 0, 8, 0, 0, 0, 0, 2416.1318, -5736.0425, 273.1699, 3.106686, 'Image of Megalith - Actionlist - Summon Creature ''Image of Stone Giant'' (Despawn In 25600 ms)'),
(2438100, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 204, 24385, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Set Data 1 1'),
(2438100, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 24385, 3, 28900, 0, 0, 0, 8, 0, 0, 0, 0, 2413.1868, -5731.1294, 271.95224, 3.7524579, 'Image of Megalith - Actionlist - Summon Creature ''Image of Stone Giant'' (Despawn In 28900 ms)'),
(2438100, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 204, 24385, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Set Data 1 1'),
(2438100, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 24385, 3, 28400, 0, 0, 0, 8, 0, 0, 0, 0, 2409.0608, -5726.6694, 270.83194, 4.1538835, 'Image of Megalith - Actionlist - Summon Creature ''Image of Stone Giant'' (Despawn In 28400 ms)'),
(2438100, 9, 5, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 204, 24385, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Set Data 1 1'),
(2438100, 9, 6, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 24385, 3, 31100, 0, 0, 0, 8, 0, 0, 0, 0, 2404.3325, -5724.3213, 269.8547, 4.468043, 'Image of Megalith - Actionlist - Summon Creature ''Image of Stone Giant'' (Despawn In 31100 ms)'),
(2438100, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 204, 24385, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Set Data 1 1'),
(2438100, 9, 8, 0, 0, 0, 100, 0, 4500, 4500, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Say Line 0'),
(2438100, 9, 9, 0, 0, 0, 100, 0, 4900, 4900, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Say Line 1'),
(2438100, 9, 10, 0, 0, 0, 100, 0, 6400, 6400, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Say Line 2'),
(2438100, 9, 11, 0, 0, 0, 100, 0, 3000, 3000, 0, 0, 0, 0, 223, 45, 0, 0, 0, 0, 0, 204, 24385, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Do Action ID 45'),
(2438100, 9, 12, 0, 0, 0, 100, 0, 1700, 1700, 0, 0, 0, 0, 11, 43693, 0, 0, 0, 0, 0, 21, 40, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Cast ''Image of Megalith Kill Credit'''),
(2438100, 9, 13, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Say Line 3'),
(2438100, 9, 14, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Despawn Instant');
DELETE FROM `smart_scripts` WHERE `entryorguid`=24385 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=2438500 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24385, 0, 0, 0, 38, 0, 100, 0, 1, 1, 0, 0, 0, 0, 23, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Stone Giant - On Data Set 1 1 - Increment Phase'),
(24385, 0, 1, 0, 72, 8, 100, 0, 45, 0, 0, 0, 0, 0, 232, 2438510, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Stone Giant - On Action 45 Done - Start Path 2438510 (Phase 4)'),
(24385, 0, 2, 0, 72, 4, 100, 0, 45, 0, 0, 0, 0, 0, 232, 2438511, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Stone Giant - On Action 45 Done - Start Path 2438511 (Phase 3)'),
(24385, 0, 3, 0, 72, 2, 100, 0, 45, 0, 0, 0, 0, 0, 232, 2438512, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Stone Giant - On Action 45 Done - Start Path 2438512 (Phase 2)'),
(24385, 0, 4, 0, 72, 1, 100, 0, 45, 0, 0, 0, 0, 0, 232, 2438513, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Stone Giant - On Action 45 Done - Start Path 2438513 (Phase 1)'),
(24385, 0, 5, 0, 109, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Stone Giant - On Path Ended - Despawn In 500 ms');
DELETE FROM `waypoint_data` WHERE `id` IN (2438510, 2438511, 2438512, 2438513);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(2438510, 1, 2416.1318, -5736.0425, 273.1699, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438510, 2, 2424.748, -5734.7935, 275.2351, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438510, 3, 2430.2712, -5736.522, 276.75293, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438511, 1, 2413.1868, -5731.1294, 271.95224, NULL, 0, 1700, 0, 0, 0, 100, 0),
(2438511, 2, 2419.9385, -5729.839, 273.5269, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438511, 3, 2426.4626, -5728.92, 275.0486, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438511, 4, 2431.4336, -5728.3926, 276.3936, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438512, 1, 2409.0608, -5726.6694, 270.83194, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438512, 2, 2416.6008, -5723.936, 272.25272, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438512, 3, 2422.2263, -5721.244, 273.11014, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438512, 4, 2428.8, -5718.3433, 274.06912, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438513, 1, 2404.3325, -5724.3213, 269.8547, NULL, 0, 1700, 0, 0, 0, 100, 0),
(2438513, 2, 2412.5166, -5721.053, 271.3975, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438513, 3, 2418.2656, -5717.5366, 272.3936, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438513, 4, 2420.434, -5709.4683, 271.60684, NULL, 0, 0, 0, 0, 0, 100, 0);
