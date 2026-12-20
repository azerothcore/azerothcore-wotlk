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
-- existed; the Runeseeking Pick's kill credit comes from the spell itself and goes to the whole group, so the first
-- hit makes the corpse unselectable (every later pick fails its target check) and despawns it 2 s later.
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|134217728 WHERE `entry`=23725; -- Stone Giant
UPDATE `creature_template` SET `AIName`='' WHERE `entry`=24329; -- Runed Stone Giant (no spawn left; walkers run the Stone Giant script)
DELETE FROM `smart_scripts` WHERE `entryorguid`=24329 AND `source_type`=0;
DELETE FROM `creature` WHERE `id`=24329 AND `guid` IN (112345, 112346, 112347, 112348, 112349, 112350);
DELETE FROM `creature` WHERE `guid` IN (127340, 127341, 127342, 127343, 127344, 127345, 127346, 127347) AND `id`=23725;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(127340, 23725, 571, 0, 0, 1, 1, 0, 2086.389, -5513.7915, 228.5102, 1.5359, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 46779, 2, NULL), -- Stone Giant, walker A (27 nodes, 612 yd)
(127341, 23725, 571, 0, 0, 1, 1, 0, 2112.8708, -5419.4307, 239.6612, 4.7997, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Stone Giant, walker B (30 nodes, 705 yd)
(127342, 23725, 571, 0, 0, 1, 1, 0, 1984.6836, -5546.937, 216.1114, 1.5184, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Stone Giant, walker C (31 nodes, 806 yd)
(127343, 23725, 571, 0, 0, 1, 1, 0, 2014.003, -5646.6313, 218.026, 2.9845, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 46779, 2, NULL), -- Stone Giant, walker D (29 nodes, 725 yd)
(127344, 23725, 571, 0, 0, 1, 1, 0, 2247.1611, -5613.886, 237.8951, 2.8972, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 47800, 2, NULL), -- Stone Giant, walker E (22 nodes, 477 yd)
(127345, 23725, 571, 0, 0, 1, 1, 0, 2053.4927, -5755.215, 222.7145, 5.5152, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 47800, 2, NULL), -- Stone Giant, walker F (26 nodes, 503 yd)
(127346, 23725, 571, 0, 0, 1, 1, 0, 2187.2627, -5846.5723, 230.9808, 1.4312, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Stone Giant, walker G (24 nodes, 458 yd)
(127347, 23725, 571, 0, 0, 1, 1, 0, 2319.3572, -5784.9756, 248.33, 0.3316, 130, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 2, NULL); -- Stone Giant, walker H (13 nodes, 292 yd)
-- Stone Giant walker A: 27 nodes, waits 16.1 s at node 6 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273400;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273400, 1, 2089.6, -5505.6, 229.69, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 2, 2093.8, -5499.9, 230.564, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 3, 2103.6, -5502.6, 229.746, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 4, 2122.3, -5506.1, 231.804, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 5, 2140.2, -5506.6, 237.542, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 6, 2152.2, -5507.9, 239.618, 0.646, 0, 16100, 0, 0, 0, 100, 0),
(1273400, 7, 2153.9, -5521.8, 237.502, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 8, 2157.9, -5536.6, 234.184, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 9, 2162.9, -5560.4, 229.228, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 10, 2167, -5586.5, 226.846, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 11, 2171.4, -5611.5, 226.494, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 12, 2176.2, -5634.9, 224.613, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 13, 2179.4, -5662.4, 223.481, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 14, 2187.8, -5689.4, 228.086, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 15, 2225.7, -5714.6, 227.894, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 16, 2251.8, -5705, 233.182, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 17, 2286.6, -5705.3, 239.715, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 18, 2301.5, -5707.4, 244.277, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 19, 2311.8, -5707.3, 246.614, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 20, 2334.9, -5711.4, 250.773, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 21, 2352.3, -5707.4, 255.509, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 22, 2375.7, -5704.9, 262.063, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 23, 2393.6, -5702.2, 267.126, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 24, 2436.2, -5695.9, 275.681, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 25, 2454.7, -5690.3, 280.26, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 26, 2488.1, -5678.2, 290.619, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273400, 27, 2518, -5655.5, 300.007, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker B: 30 nodes, waits 16.1 s at node 4 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273410;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273410, 1, 2115.4, -5427.5, 239.253, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 2, 2121.1, -5435.5, 238.293, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 3, 2137.3, -5447.6, 239.429, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 4, 2148.4, -5455.3, 240.529, 5.201, 0, 16100, 0, 0, 0, 100, 0),
(1273410, 5, 2148.2, -5468.3, 240.676, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 6, 2149, -5479.6, 240.013, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 7, 2137, -5492.9, 236.695, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 8, 2128.7, -5506.2, 234.196, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 9, 2131.4, -5523, 231.963, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 10, 2147.3, -5546, 229.238, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 11, 2156.2, -5558.2, 227.724, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 12, 2168, -5589.5, 227.051, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 13, 2168.9, -5608.7, 226.293, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 14, 2174.8, -5644.9, 222.614, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 15, 2178.2, -5660.2, 223.121, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 16, 2177, -5679.3, 225.757, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 17, 2189, -5693.8, 228.086, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 18, 2211.5, -5711.3, 228.086, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 19, 2236.4, -5728.6, 229.189, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 20, 2264.2, -5742.2, 235.439, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 21, 2297.6, -5747.3, 241.743, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 22, 2316.8, -5750.6, 243.864, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 23, 2343.5, -5759.1, 252.516, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 24, 2369.2, -5763, 258.946, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 25, 2395.6, -5759.1, 265.118, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 26, 2423.4, -5775.2, 267.507, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 27, 2445.2, -5791.8, 275.2, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 28, 2470.2, -5806.9, 280.531, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 29, 2516.9, -5816.2, 283.19, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273410, 30, 2548.7, -5812.9, 290.44, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker C: 31 nodes, waits 16.1 s at node 4 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273420;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273420, 1, 1982.2, -5529.7, 213.7, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 2, 1974.8, -5515.6, 211.1, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 3, 1963.2, -5514.9, 209.795, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 4, 1945.8, -5514.3, 208.098, 2.269, 0, 16100, 0, 0, 0, 100, 0),
(1273420, 5, 1943.3, -5530.8, 209.92, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 6, 1946, -5546.7, 212.112, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 7, 1959, -5562.7, 215.24, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 8, 1972.6, -5571.1, 218.202, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 9, 1994.6, -5576.3, 220.366, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 10, 2010.3, -5592.2, 221.126, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 11, 2042.3, -5614.5, 216.802, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 12, 2065.7, -5614.7, 219.633, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 13, 2093, -5622.7, 219.645, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 14, 2124.9, -5650.9, 222.723, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 15, 2147.9, -5678.3, 223.947, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 16, 2162.8, -5696.5, 224.885, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 17, 2173.6, -5721.1, 226.445, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 18, 2202, -5738.9, 226.52, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 19, 2242.1, -5737.5, 230.106, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 20, 2273.8, -5743.1, 237.079, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 21, 2301, -5749.2, 242.686, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 22, 2328.1, -5758.3, 247.601, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 23, 2350, -5765.1, 254.511, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 24, 2368.4, -5763, 258.592, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 25, 2395.8, -5764.7, 263.645, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 26, 2428.3, -5774.6, 269.402, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 27, 2444.7, -5785, 276.023, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 28, 2470.3, -5801.6, 281.472, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 29, 2487.1, -5811.2, 280.999, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 30, 2528.6, -5821.5, 284.133, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273420, 31, 2560.9, -5822.5, 291.605, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker D: 29 nodes, waits 16.1 s at node 4 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273430;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273430, 1, 2001.5, -5648.1, 217.59, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 2, 1986.9, -5650.8, 215.883, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 3, 1971.8, -5653.1, 214.106, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 4, 1951.5, -5657.1, 212.467, 3.334, 0, 16100, 0, 0, 0, 100, 0),
(1273430, 5, 1981.1, -5655.7, 214.984, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 6, 1995.2, -5659.4, 216.375, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 7, 2019.3, -5670.7, 217.769, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 8, 2038.1, -5677.8, 219.121, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 9, 2066.1, -5686, 219.551, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 10, 2092.6, -5685.1, 219.719, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 11, 2120.9, -5679, 222.709, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 12, 2149.6, -5677.4, 223.887, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 13, 2170.2, -5668.3, 223.872, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 14, 2193, -5667.5, 226.609, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 15, 2216.7, -5666.6, 227.175, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 16, 2239.5, -5662.3, 225.533, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 17, 2268.4, -5657.1, 235.631, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 18, 2287, -5656.8, 240.629, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 19, 2309.2, -5661.4, 247.007, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 20, 2352, -5662.8, 257.731, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 21, 2364.1, -5674.1, 261.285, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 22, 2377.2, -5685, 263.008, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 23, 2393.9, -5693.5, 266.604, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 24, 2426.9, -5704.5, 272.878, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 25, 2453.9, -5714.8, 280.707, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 26, 2481.4, -5727.7, 288.595, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 27, 2504.4, -5738.7, 295.729, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 28, 2535.7, -5745.6, 299.197, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273430, 29, 2583.7, -5746.2, 305.996, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker E: 22 nodes, waits 16.1 s at node 5 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273440;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273440, 1, 2235.4, -5612.4, 236.488, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 2, 2221.8, -5611.9, 232.304, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 3, 2208.4, -5611.4, 229.988, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 4, 2200.2, -5611.2, 228.663, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 5, 2189.6, -5609.4, 227.834, 3.054, 0, 16100, 0, 0, 0, 100, 0),
(1273440, 6, 2207.3, -5600.3, 229.882, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 7, 2223.3, -5592.8, 232.692, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 8, 2235.4, -5589.5, 237.275, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 9, 2252.1, -5584.8, 242.145, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 10, 2262.3, -5595.7, 240.982, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 11, 2271.9, -5606.2, 239.574, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 12, 2288.5, -5612.4, 241.753, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 13, 2308.4, -5615.1, 245.963, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 14, 2329.4, -5616.2, 250.022, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 15, 2356.1, -5624, 256.74, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 16, 2374, -5641.3, 264.104, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 17, 2401.9, -5661.7, 267.344, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 18, 2429.7, -5676.4, 275.229, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 19, 2472.9, -5693.6, 285.669, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 20, 2484.9, -5674.6, 290.142, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 21, 2509, -5650.7, 297.883, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273440, 22, 2545.4, -5630.5, 306.479, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker F: 26 nodes, waits 16.1 s at node 4 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273450;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273450, 1, 2067.1, -5764.2, 221.997, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 2, 2079.3, -5770.9, 222.592, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 3, 2090, -5775.1, 223.152, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 4, 2099.6, -5780.3, 223.157, 4.66, 0, 16100, 0, 0, 0, 100, 0),
(1273450, 5, 2114.8, -5777.5, 223.251, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 6, 2127.5, -5769.5, 221.376, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 7, 2143.8, -5754.8, 221.372, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 8, 2159.5, -5731.6, 222.806, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 9, 2172.5, -5712.9, 227.765, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 10, 2190, -5701.1, 228.086, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 11, 2204.9, -5707.2, 228.086, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 12, 2221.3, -5713.4, 227.917, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 13, 2236.6, -5709.3, 229.909, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 14, 2251.4, -5704.6, 233.096, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 15, 2279.4, -5705.3, 238.056, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 16, 2292.3, -5704.4, 241.239, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 17, 2312.9, -5703.5, 246.745, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 18, 2352.4, -5707.2, 255.578, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 19, 2367.8, -5704.8, 260.383, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 20, 2379.4, -5702.3, 263.133, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 21, 2396.2, -5699.7, 267.703, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 22, 2409.8, -5698.1, 270.363, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 23, 2427.8, -5692.9, 273.492, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 24, 2455.7, -5687.6, 280.66, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 25, 2473.4, -5678.3, 286.759, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273450, 26, 2499.3, -5654.7, 294.412, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker G: 24 nodes, waits 16.1 s at node 5 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273460;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273460, 1, 2188.7, -5834.2, 229.159, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 2, 2184.2, -5823.2, 226.868, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 3, 2175.3, -5813.9, 225.154, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 4, 2165.4, -5807.2, 223.214, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 5, 2156.1, -5799.4, 222.742, 2.147, 0, 16100, 0, 0, 0, 100, 0),
(1273460, 6, 2171.8, -5800.2, 223.869, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 7, 2184.3, -5792.3, 225.006, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 8, 2195.7, -5781, 225.108, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 9, 2212.2, -5763.5, 226.977, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 10, 2228, -5755.6, 228.366, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 11, 2250, -5755.9, 233.082, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 12, 2262.2, -5747.3, 234.806, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 13, 2282.3, -5745.1, 238.274, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 14, 2299.9, -5747, 242.531, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 15, 2320.2, -5748.7, 244.951, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 16, 2340.3, -5759.5, 251.698, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 17, 2366.9, -5766.3, 258.132, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 18, 2377.6, -5764.9, 261.479, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 19, 2405.1, -5765.8, 264.962, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 20, 2420.7, -5771, 267.553, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 21, 2433.5, -5762.7, 273.636, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 22, 2452.5, -5750.1, 283.473, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 23, 2480.9, -5733.3, 288.619, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273460, 24, 2511.7, -5712.9, 299.194, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Stone Giant walker H: 13 nodes, waits 16.1 s at node 4 facing its Binder
DELETE FROM `waypoint_data` WHERE `id`=1273470;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273470, 1, 2336.3, -5784.8, 248.91, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 2, 2354.9, -5791, 253.795, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 3, 2368, -5799.2, 257.236, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 4, 2375.1, -5815.5, 257.304, 1.012, 0, 16100, 0, 0, 0, 100, 0),
(1273470, 5, 2392.7, -5805.1, 260.522, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 6, 2413.3, -5804.3, 263.451, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 7, 2435.2, -5812.5, 269.965, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 8, 2451.1, -5817.7, 274.127, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 9, 2479.8, -5825.8, 275.251, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 10, 2516.8, -5836.6, 277.48, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 11, 2541.6, -5843.2, 282.779, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 12, 2564.6, -5849.1, 288.148, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273470, 13, 2587.5, -5849.5, 293.842, NULL, 0, 0, 0, 0, 0, 100, 0);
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
(23725, 0, 3, 6, 8, 0, 100, 1, 43666, 0, 0, 0, 0, 0, 18, 33554432, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - On Spellhit ''Deactivate Runes'' - Set Flags Not Selectable'),
(23725, 0, 4, 0, 0, 0, 100, 0, 2600, 12700, 15400, 33600, 0, 0, 11, 49675, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - In Combat - Cast ''Stone Stomp'' (Runed Stone Giant only)'),
(23725, 0, 5, 0, 0, 0, 100, 0, 6100, 16000, 25900, 63300, 0, 0, 11, 49717, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - In Combat - Cast ''Rune Fist'' (Runed Stone Giant only)'),
(23725, 0, 6, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 2000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stone Giant - On Link - Despawn In 2000 ms'),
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
-- (first 4.5-11.2 s in, again about 12.6 s later) and Rune of Binding once (4.8-11.2 s in), and flee at 15% health.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=23796; -- Iron Rune Binder
DELETE FROM `creature` WHERE `guid` IN (127348) AND `id`=23796;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(127348, 23796, 571, 0, 0, 1, 1, 0, 1939.9653, -5506.189, 207.9153, 5.3756, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL); -- Iron Rune Binder, binds walker C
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
DELETE FROM `creature` WHERE `guid` IN (127349, 127350, 127351) AND `id`=24212;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(127349, 24212, 571, 0, 0, 1, 1, 0, 1923.4857, -5604.5005, 217.1398, 4.0492, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Iron Rune Guardian
(127350, 24212, 571, 0, 0, 1, 1, 0, 1941.3435, -5490.7603, 206.9164, 5.5676, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Iron Rune Guardian
(127351, 24212, 571, 0, 0, 1, 1, 0, 1949.6068, -5488.8896, 206.9153, 4.311, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL); -- Iron Rune Guardian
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
-- Each Guardian holds the same weapon and emote state in every capture (both branches): pick and mining, or a
-- two-handed sword with or without the two-handed ready stance. AC rolled the weapon and gave some a wood-chop emote.
-- The addon rows keep the weapon drawn (bytes2 1), as sniffed and as AC does for spawns without an addon.
UPDATE `creature` SET `equipment_id`=1 WHERE `id`=24212 AND `guid` IN (109796, 109797, 109798, 109805, 109806, 109807, 109809, 109810, 109815, 109816, 109817, 109818, 109829, 109832, 109833, 109834, 109835, 109836, 109837, 109838, 127350, 127351); -- Iron Rune Guardian, two-handed sword
UPDATE `creature` SET `equipment_id`=2 WHERE `id`=24212 AND `guid` IN (109799, 109800, 109808, 109812, 109819, 109820, 109823, 109824, 109825, 109826, 109827, 109828, 109830, 109831, 127349); -- Iron Rune Guardian, pick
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
-- The channel runs from guid scripts on the static casters; the shared combat rows stay on the entry.
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|134217728 WHERE `entry`=24030; -- Iron Rune Stonecaller
DELETE FROM `creature` WHERE `guid` IN (127352, 127353, 127354, 127355, 127356) AND `id`=24030;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(127352, 24030, 571, 0, 0, 1, 1, 0, 1975.8325, -5539.978, 216.4154, 5.3931, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Stonecaller, channels at spawn point C
(127353, 24030, 571, 0, 0, 1, 1, 0, 1993.6002, -5540.0156, 216.9269, 4.1713, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Stonecaller, channels at spawn point C
(127354, 24030, 571, 0, 0, 1, 1, 0, 2009.5553, -5651.245, 217.577, 0.4538, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Stonecaller, channels at spawn point D
(127355, 24030, 571, 0, 0, 1, 1, 0, 2009.426, -5640.578, 218.0195, 5.4978, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Stonecaller, channels at spawn point D
(127356, 24030, 571, 0, 0, 1, 1, 0, 1942.813, -5482.592, 206.8301, 4.5334, 300, 10, 0, 1, 0, 1, 0, 0, 0, '', 46158, 2, NULL); -- Iron Rune Stonecaller, wanders
UPDATE `creature` SET `position_x`=2012.6423, `position_y`=-5734.349, `position_z`=220.2862, `orientation`=4.1594, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=47800, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117167; -- Iron Rune Stonecaller, wanders (was 8.2 yd away, was static)
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117171; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117172; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=50664, `CreateObject`=1 WHERE `id`=24030 AND `guid`=117173; -- Iron Rune Stonecaller, wanders (was wander 5)
UPDATE `creature` SET `position_x`=2143.1924, `position_y`=-5882.889, `position_z`=225.8035, `orientation`=1.8802, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117174; -- Iron Rune Stonecaller, wanders (was 3.8 yd away, was wander 5)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117175; -- Iron Rune Stonecaller, talks
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117176; -- Iron Rune Stonecaller, talks
UPDATE `creature` SET `position_x`=2082.5955, `position_y`=-5508.1997, `position_z`=228.4597, `orientation`=4.9044, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117178; -- Iron Rune Stonecaller, channels (was 1.9 yd away)
UPDATE `creature` SET `position_x`=2112.231, `position_y`=-5825.1147, `position_z`=223.8881, `orientation`=4.3465, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117179; -- Iron Rune Stonecaller, wanders (was 3.8 yd away, was wander 5)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117180; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117181; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `position_x`=2190.758, `position_y`=-5685.9126, `position_z`=228.1696, `orientation`=4.9072, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117182; -- Iron Rune Stonecaller, wanders (was 2.1 yd away, was wander 5)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117183; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117184; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24030 AND `guid`=117185; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `position_x`=1955.982, `position_y`=-5698.123, `position_z`=215.9167, `orientation`=0.6293, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117186; -- Iron Rune Stonecaller, wanders (was 2.6 yd away, was wander 5)
UPDATE `creature` SET `position_x`=2198.9531, `position_y`=-5574.2397, `position_z`=230.6026, `orientation`=3.7901, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117187; -- Iron Rune Stonecaller, wanders (was 6.9 yd away, was wander 5)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117188; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117189; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117190; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117191; -- Iron Rune Stonecaller, channels
UPDATE `creature` SET `position_x`=2171.6824, `position_y`=-5484.4756, `position_z`=242.2237, `orientation`=2.5603, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24030 AND `guid`=117192; -- Iron Rune Stonecaller, wanders (was 0.5 yd away, was wander 5)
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

-- Iron Rune Sentinel 24316: 14 patrols (one Sentinel each) and one that stands guard (CO2s in 3.4.x and 12.0.1).
-- AC paths are replaced with the sniffed ones: 12 walk back and forth, two loop one way. Four patrols and the guard
-- were missing (one of them was a wanderer). Rune Detonation comes 6.4-10.1 s in, then every 17.8-21.1 s, with
-- "A rune on %s begins to glow brightly!" (26 of 33 casts in builds that parse chat, 0.1 s after the cast).
DELETE FROM `creature` WHERE `guid` IN (127357, 127358, 127359, 127360) AND `id`=24316;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(127357, 24316, 571, 0, 0, 1, 1, 0, 1903.9202, -5494.453, 204.6544, 5.3506, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Sentinel, patrol, 6 nodes back and forth
(127358, 24316, 571, 0, 0, 1, 1, 0, 1955.2213, -5615.2905, 220.6946, 0.0211, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Sentinel, patrol, 7 nodes back and forth
(127359, 24316, 571, 0, 0, 1, 1, 0, 1968.3984, -5504.753, 209.499, 0.3443, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Sentinel, patrol, 8 nodes back and forth
(127360, 24316, 571, 0, 0, 1, 1, 0, 2125.5977, -5882.578, 225.5039, 1.693, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL); -- Iron Rune Sentinel, stands guard
UPDATE `creature` SET `position_x`=1884.3091, `position_y`=-5646.7236, `position_z`=217.4087, `orientation`=0.761, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120140; -- Iron Rune Sentinel, patrol, 6 nodes back and forth
UPDATE `creature` SET `position_x`=2021.4939, `position_y`=-5719.9795, `position_z`=220.3212, `orientation`=1.433, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120137; -- Iron Rune Sentinel, patrol, 8 nodes back and forth
UPDATE `creature` SET `position_x`=2027.6133, `position_y`=-5777.35, `position_z`=222.4029, `orientation`=6.066, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120147; -- Iron Rune Sentinel, patrol, 9 nodes back and forth
UPDATE `creature` SET `position_x`=2058.5166, `position_y`=-5526.549, `position_z`=221.8908, `orientation`=5.351, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120136; -- Iron Rune Sentinel, patrol, 8 nodes back and forth
UPDATE `creature` SET `position_x`=2092.4585, `position_y`=-5546.129, `position_z`=224.8588, `orientation`=4.046, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120142; -- Iron Rune Sentinel, patrol, 5 nodes back and forth
UPDATE `creature` SET `position_x`=2087.5615, `position_y`=-5731.994, `position_z`=220.4368, `orientation`=5.058, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120152; -- Iron Rune Sentinel, patrol, 10 nodes loop
UPDATE `creature` SET `position_x`=2109.9817, `position_y`=-5490.652, `position_z`=232.3733, `orientation`=5.239, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120151; -- Iron Rune Sentinel, patrol, 6 nodes back and forth
UPDATE `creature` SET `position_x`=2121.0635, `position_y`=-5645.7446, `position_z`=221.9493, `orientation`=5.211, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120150; -- Iron Rune Sentinel, patrol, 7 nodes back and forth
UPDATE `creature` SET `position_x`=2194.703, `position_y`=-5891.0796, `position_z`=230.8107, `orientation`=0.652, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120132; -- Iron Rune Sentinel, patrol, 8 nodes back and forth
UPDATE `creature` SET `position_x`=2211.655, `position_y`=-5736.5522, `position_z`=226.2936, `orientation`=6.237, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24316 AND `guid`=120149; -- Iron Rune Sentinel, patrol, 6 nodes back and forth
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
(1201400, 1, 1884.309, -5646.724, 217.409, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 2, 1892.559, -5638.872, 217.364, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 3, 1909.928, -5639.129, 215.775, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 4, 1922.754, -5645.516, 215.333, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 5, 1938.019, -5630.865, 216.973, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 6, 1946.287, -5616.023, 220.131, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 7, 1938.019, -5630.865, 216.973, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 8, 1922.754, -5645.516, 215.333, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 9, 1909.928, -5639.129, 215.775, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201400, 10, 1892.559, -5638.872, 217.364, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201370;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201370, 1, 2021.494, -5719.98, 220.321, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 2, 2023.803, -5703.35, 219.115, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 3, 2029.179, -5686.149, 218.912, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 4, 2039.333, -5678.125, 219.051, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 5, 2047.06, -5682.412, 219.301, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 6, 2058.667, -5693.407, 219.426, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 7, 2070.527, -5706.605, 219.757, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 8, 2080.978, -5718.099, 220.507, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 9, 2070.527, -5706.605, 219.757, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 10, 2058.667, -5693.407, 219.426, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 11, 2047.06, -5682.412, 219.301, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 12, 2039.333, -5678.125, 219.051, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 13, 2029.179, -5686.149, 218.912, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201370, 14, 2023.803, -5703.35, 219.115, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201470;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201470, 1, 2027.613, -5777.35, 222.403, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 2, 2046.465, -5781.517, 223.048, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 3, 2065.599, -5785.372, 222.127, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 4, 2080.92, -5797.256, 223.17, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 5, 2102.013, -5801.183, 223.551, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 6, 2120.661, -5798.352, 223.126, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 7, 2135.953, -5812.694, 223.758, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 8, 2148.781, -5831.233, 226.606, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 9, 2157.521, -5852.807, 228.052, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 10, 2148.781, -5831.233, 226.606, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 11, 2135.953, -5812.694, 223.758, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 12, 2120.661, -5798.352, 223.126, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 13, 2102.013, -5801.183, 223.551, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 14, 2080.92, -5797.256, 223.17, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 15, 2065.599, -5785.372, 222.127, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201470, 16, 2046.465, -5781.517, 223.048, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201360;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201360, 1, 2058.517, -5526.549, 221.891, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 2, 2069.434, -5541.25, 221.142, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 3, 2074.679, -5557.421, 221.118, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 4, 2070.852, -5571.776, 222.448, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 5, 2079.905, -5589.138, 221.239, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 6, 2089.06, -5614.234, 219.885, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 7, 2095.927, -5639.45, 220.256, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 8, 2121.196, -5641.171, 221.552, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 9, 2095.927, -5639.45, 220.256, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 10, 2089.06, -5614.234, 219.885, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 11, 2079.905, -5589.138, 221.239, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 12, 2070.852, -5571.776, 222.448, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 13, 2074.679, -5557.421, 221.118, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201360, 14, 2069.434, -5541.25, 221.142, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201420;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201420, 1, 2092.459, -5546.129, 224.859, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 2, 2079.331, -5562.839, 222.224, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 3, 2071.025, -5584.282, 221.697, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 4, 2083.356, -5599.272, 219.898, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 5, 2078.546, -5616.569, 220.01, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 6, 2083.356, -5599.272, 219.898, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 7, 2071.025, -5584.282, 221.697, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201420, 8, 2079.331, -5562.839, 222.224, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201520;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201520, 1, 2087.561, -5731.994, 220.437, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 2, 2095.204, -5753.251, 222.2, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 3, 2118.872, -5771.05, 222.388, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 4, 2142.402, -5766.316, 222.009, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 5, 2155.296, -5747.432, 221.384, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 6, 2154.072, -5724.277, 222.823, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 7, 2137.546, -5711.46, 222.504, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 8, 2119.894, -5707.616, 221.257, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 9, 2101.357, -5712.303, 219.695, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201520, 10, 2093.581, -5721.915, 220.041, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201510;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201510, 1, 2109.982, -5490.652, 232.373, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 2, 2121.162, -5509.884, 231.513, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 3, 2129.522, -5523.546, 231.356, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 4, 2136.907, -5543.983, 228.99, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 5, 2142.755, -5558.065, 225.36, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 6, 2157.298, -5574.71, 224.688, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 7, 2142.755, -5558.065, 225.36, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 8, 2136.907, -5543.983, 228.99, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 9, 2129.522, -5523.546, 231.356, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201510, 10, 2121.162, -5509.884, 231.513, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201500;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201500, 1, 2121.064, -5645.745, 221.949, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 2, 2128.224, -5658.902, 223.689, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 3, 2133.803, -5675.182, 224.33, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 4, 2152.261, -5679.823, 223.673, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 5, 2165.624, -5697.669, 225.697, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 6, 2168.608, -5717.014, 226.496, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 7, 2160.351, -5747.284, 221.814, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 8, 2168.608, -5717.014, 226.496, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 9, 2165.624, -5697.669, 225.697, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 10, 2152.261, -5679.823, 223.673, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 11, 2133.803, -5675.182, 224.33, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201500, 12, 2128.224, -5658.902, 223.689, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201320;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201320, 1, 2194.703, -5891.08, 230.811, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 2, 2205.242, -5883.042, 233.891, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 3, 2214.582, -5867.418, 234.289, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 4, 2235.673, -5835.96, 232.502, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 5, 2251.354, -5816.033, 234.38, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 6, 2273.879, -5816.688, 239.174, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 7, 2295.339, -5816.553, 245.179, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 8, 2320.89, -5817.752, 251.47, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 9, 2295.339, -5816.553, 245.179, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 10, 2273.879, -5816.688, 239.174, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 11, 2251.354, -5816.033, 234.38, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 12, 2235.673, -5835.96, 232.502, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 13, 2214.582, -5867.418, 234.289, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201320, 14, 2205.242, -5883.042, 233.891, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201490;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201490, 1, 2211.655, -5736.552, 226.294, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 2, 2245.385, -5738.096, 230.996, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 3, 2262.183, -5751.482, 235.267, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 4, 2284.9, -5752.731, 238.76, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 5, 2304.686, -5749.803, 243.731, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 6, 2318.365, -5752.46, 244.263, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 7, 2304.686, -5749.803, 243.731, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 8, 2284.9, -5752.731, 238.76, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 9, 2262.183, -5751.482, 235.267, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201490, 10, 2245.385, -5738.096, 230.996, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1201480;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1201480, 1, 2197.984, -5656.155, 224.298, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 2, 2203.406, -5641.092, 227.216, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 3, 2213.914, -5629.866, 231.114, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 4, 2228.832, -5634.044, 233.443, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 5, 2249.085, -5634.144, 235.41, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 6, 2269.208, -5642.438, 236.995, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 7, 2292.734, -5652.284, 241.899, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 8, 2298.945, -5677.035, 244.073, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 9, 2290.389, -5702.401, 240.81, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 10, 2276.851, -5704.459, 237.46, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 11, 2257.893, -5700.384, 233.853, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 12, 2242.66, -5694.673, 231.263, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 13, 2223.412, -5683.846, 227.963, NULL, 0, 0, 0, 0, 0, 100, 0),
(1201480, 14, 2210.268, -5666.672, 226.841, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1273570;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273570, 1, 1903.92, -5494.453, 204.654, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 2, 1913.868, -5507.864, 205.925, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 3, 1908.95, -5539.804, 209.138, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 4, 1907.256, -5562.448, 214.406, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 5, 1911.459, -5574.446, 214.57, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 6, 1912.557, -5589.958, 215.368, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 7, 1911.459, -5574.446, 214.57, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 8, 1907.256, -5562.448, 214.406, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 9, 1908.95, -5539.804, 209.138, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273570, 10, 1913.868, -5507.864, 205.925, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1273580;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273580, 1, 1955.221, -5615.291, 220.695, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 2, 1981.171, -5614.742, 221.348, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 3, 1992.123, -5599.499, 222.85, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 4, 2007.048, -5595.349, 222.041, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 5, 2016.283, -5588.715, 220.091, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 6, 2020.915, -5575.803, 219.358, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 7, 2031.922, -5566.52, 218.386, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 8, 2020.915, -5575.803, 219.358, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 9, 2016.283, -5588.715, 220.091, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 10, 2007.048, -5595.349, 222.041, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 11, 1992.123, -5599.499, 222.85, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273580, 12, 1981.171, -5614.742, 221.348, NULL, 0, 0, 0, 0, 0, 100, 0);
DELETE FROM `waypoint_data` WHERE `id`=1273590;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1273590, 1, 1968.398, -5504.753, 209.499, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 2, 1990.762, -5496.733, 212.627, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 3, 2009.208, -5497.027, 216.998, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 4, 2027.685, -5492.618, 221.192, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 5, 2035.679, -5481.997, 222.305, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 6, 2045.18, -5461.144, 221.979, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 7, 2053.325, -5447.91, 222.009, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 8, 2068.724, -5447.588, 225.342, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 9, 2053.325, -5447.91, 222.009, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 10, 2045.18, -5461.144, 221.979, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 11, 2035.679, -5481.997, 222.305, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 12, 2027.685, -5492.618, 221.192, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 13, 2009.208, -5497.027, 216.998, NULL, 0, 0, 0, 0, 0, 100, 0),
(1273590, 14, 1990.762, -5496.733, 212.627, NULL, 0, 0, 0, 0, 0, 100, 0);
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
-- fights) and Flame Shock 4.7-14.4 s in; no fight lasted long enough for a second Flame Shock, so it repeats on the
-- Binders' 12-15 s.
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
-- vanish about 0.5 s after their last node. AC had Megalith 1.4 yd off, the giants on other spots, the lines 2-5 s
-- early with no emotes, and all four walking 130 yd to one point. Both images, the orb and the captive are faction
-- 634 in every sniff; the giants are also unselectable. Start Closest Path walks them as an escort, which skips node
-- delays, so the later pair pauses 1.7 s on escort start; each giant also despawns on a timer ~1 s after its walk.
UPDATE `event_scripts` SET `x`=2405.6333, `y`=-5737.7373, `z`=274.0469, `o`=1.0996 WHERE `id`=15939 AND `command`=10; -- Image of Megalith (was 2406.49 -5739 274.02 o0.7039)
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
(2438100, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 24385, 3, 25600, 0, 0, 0, 8, 0, 0, 0, 0, 2416.1318, -5736.0425, 273.1699, 3.1067, 'Image of Megalith - Actionlist - Summon Creature ''Image of Stone Giant'' (Despawn In 25600 ms)'),
(2438100, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 24385, 3, 28900, 0, 0, 0, 8, 0, 0, 0, 0, 2413.1868, -5731.1294, 271.9522, 3.7525, 'Image of Megalith - Actionlist - Summon Creature ''Image of Stone Giant'' (Despawn In 28900 ms)'),
(2438100, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 24385, 3, 28400, 0, 0, 0, 8, 0, 0, 0, 0, 2409.0608, -5726.6694, 270.8319, 4.1539, 'Image of Megalith - Actionlist - Summon Creature ''Image of Stone Giant'' (Despawn In 28400 ms)'),
(2438100, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 24385, 3, 31100, 0, 0, 0, 8, 0, 0, 0, 0, 2404.3325, -5724.3213, 269.8547, 4.468, 'Image of Megalith - Actionlist - Summon Creature ''Image of Stone Giant'' (Despawn In 31100 ms)'),
(2438100, 9, 4, 0, 0, 0, 100, 0, 4500, 4500, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Say Line 0'),
(2438100, 9, 5, 0, 0, 0, 100, 0, 4900, 4900, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Say Line 1'),
(2438100, 9, 6, 0, 0, 0, 100, 0, 6400, 6400, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Say Line 2'),
(2438100, 9, 7, 0, 0, 0, 100, 0, 3000, 3000, 0, 0, 0, 0, 223, 45, 0, 0, 0, 0, 0, 204, 24385, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Do Action ID 45'),
(2438100, 9, 8, 0, 0, 0, 100, 0, 1700, 1700, 0, 0, 0, 0, 11, 43693, 0, 0, 0, 0, 0, 21, 40, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Cast ''Image of Megalith Kill Credit'''),
(2438100, 9, 9, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Say Line 3'),
(2438100, 9, 10, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Megalith - Actionlist - Despawn Instant');
DELETE FROM `smart_scripts` WHERE `entryorguid`=24385 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=2438500 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24385, 0, 0, 0, 72, 0, 100, 0, 45, 0, 0, 0, 0, 0, 113, 2438510, 2438513, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Stone Giant - On Action 45 Done - Start Closest Path'),
(24385, 0, 1, 0, 39, 0, 100, 0, 0, 2438511, 0, 0, 0, 0, 54, 1700, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Stone Giant - On Escort Start - Pause Escort 1700 ms'),
(24385, 0, 2, 0, 39, 0, 100, 0, 0, 2438513, 0, 0, 0, 0, 54, 1700, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Stone Giant - On Escort Start - Pause Escort 1700 ms'),
(24385, 0, 3, 0, 58, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Image of Stone Giant - On Escort Ended - Despawn In 500 ms');
DELETE FROM `waypoint_data` WHERE `id` IN (2438510, 2438511, 2438512, 2438513);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(2438510, 1, 2416.132, -5736.042, 273.17, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438510, 2, 2424.748, -5734.793, 275.235, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438510, 3, 2430.271, -5736.522, 276.753, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438511, 1, 2413.187, -5731.129, 271.952, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438511, 2, 2419.939, -5729.839, 273.527, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438511, 3, 2426.463, -5728.92, 275.049, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438511, 4, 2431.434, -5728.393, 276.394, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438512, 1, 2409.061, -5726.669, 270.832, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438512, 2, 2416.601, -5723.936, 272.253, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438512, 3, 2422.226, -5721.244, 273.11, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438512, 4, 2428.8, -5718.343, 274.069, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438513, 1, 2404.332, -5724.321, 269.855, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438513, 2, 2412.517, -5721.053, 271.397, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438513, 3, 2418.266, -5717.537, 272.394, NULL, 0, 0, 0, 0, 0, 100, 0),
(2438513, 4, 2420.434, -5709.468, 271.607, NULL, 0, 0, 0, 0, 0, 100, 0);
