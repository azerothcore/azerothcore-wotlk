-- Scarlet Ivy 23763: every one of 1540 sightings is a Chill Nymph summon (42388), never a fixed spawn
DELETE FROM `creature` WHERE `id`=23763 AND `guid` IN (115848, 115849, 115850, 115851, 115852, 115853, 115854, 115855, 115856, 115857, 115858, 115859, 115860, 115861, 115862, 115863, 115864, 115865, 115866, 115867, 115868, 115869, 115870, 115871, 115872, 115873, 115874, 115875, 115876, 115877, 115878);

-- Chill Nymph 23678: 24 Retail CO2 spawn points (AC 23, 1-22 yd off; 24 alive at once); roams up to 20 yd (80% of lives within 19.9 yd)
UPDATE `creature` SET `position_x`=1945.745, `position_y`=-4517.746, `position_z`=207.524, `orientation`=3.2068, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107527; -- Chill Nymph, Retail CO2 spawn point (2 spawns seen) (was 1958.3, -4508.2, wander 5)
UPDATE `creature` SET `position_x`=1948.74, `position_y`=-4552.414, `position_z`=207.318, `orientation`=4.1419, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107539; -- Chill Nymph, Retail CO2 spawn point (1 spawn seen) (was 1947.4, -4553.6, wander 5)
UPDATE `creature` SET `position_x`=1953.834, `position_y`=-4485.225, `position_z`=205.604, `orientation`=1.9373, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107526; -- Chill Nymph, Retail CO2 spawn point (1 spawn seen) (was 1954.0, -4490.6, wander 5)
UPDATE `creature` SET `position_x`=1955.874, `position_y`=-4580.235, `position_z`=206.09, `orientation`=5.8434, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107537; -- Chill Nymph, Retail CO2 spawn point (1 spawn seen) (was 1956.9, -4577.9, wander 5)
UPDATE `creature` SET `position_x`=1976.855, `position_y`=-4561.336, `position_z`=208.46, `orientation`=1.3832, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107544; -- Chill Nymph, Retail CO2 spawn point (2 spawns seen) (was 2004.5, -4570.3, wander 5)
UPDATE `creature` SET `position_x`=1978.669, `position_y`=-4513.956, `position_z`=208.256, `orientation`=6.2134, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107548; -- Chill Nymph, Retail CO2 spawn point (2 spawns seen) (was 2011.2, -4562.4, wander 5)
UPDATE `creature` SET `position_x`=1980.917, `position_y`=-4451.368, `position_z`=206.743, `orientation`=5.0281, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107534; -- Chill Nymph, Retail CO2 spawn point (1 spawn seen) (was 1979.2, -4438.3, wander 5)
UPDATE `creature` SET `position_x`=1981.219, `position_y`=-4582.473, `position_z`=208.058, `orientation`=3.1825, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107535; -- Chill Nymph, Retail CO2 spawn point (1 spawn seen) (was 1978.4, -4581.6, wander 5)
UPDATE `creature` SET `position_x`=1984.038, `position_y`=-4482.565, `position_z`=208.373, `orientation`=1.7279, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107524; -- Chill Nymph, Retail CO2 spawn point (1 spawn seen) (was 1978.5, -4477.6, wander 5)
UPDATE `creature` SET `position_x`=1984.352, `position_y`=-4608.18, `position_z`=208.325, `orientation`=4.3982, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107536; -- Chill Nymph, Retail CO2 spawn point (2 spawns seen) (was 1989.2, -4610.5, wander 5)
UPDATE `creature` SET `position_x`=2006.082, `position_y`=-4532.644, `position_z`=206.564, `orientation`=3.0543, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107549; -- Chill Nymph, Retail CO2 spawn point (2 spawns seen) (was 2010.9, -4537.7, wander 5)
UPDATE `creature` SET `position_x`=2015.179, `position_y`=-4449.907, `position_z`=212.979, `orientation`=2.4784, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107533; -- Chill Nymph, Retail CO2 spawn point (3 spawns seen) (was 2014.7, -4448.9, wander 5)
UPDATE `creature` SET `position_x`=2015.402, `position_y`=-4584.151, `position_z`=211.579, `orientation`=5.1205, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107542; -- Chill Nymph, Retail CO2 spawn point (2 spawns seen) (was 2019.2, -4593.7, wander 5)
UPDATE `creature` SET `position_x`=2016.833, `position_y`=-4489.307, `position_z`=206.821, `orientation`=1.7604, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107531; -- Chill Nymph, Retail CO2 spawn point (2 spawns seen) (was 2007.0, -4491.5, wander 5)
UPDATE `creature` SET `position_x`=2030.613, `position_y`=-4511.218, `position_z`=207.653, `orientation`=1.8151, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107541; -- Chill Nymph, Retail CO2 spawn point (2 spawns seen) (was 2042.6, -4510.4, wander 5)
UPDATE `creature` SET `position_x`=2049.372, `position_y`=-4451.289, `position_z`=209.931, `orientation`=4.7596, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107530; -- Chill Nymph, Retail CO2 spawn point (3 spawns seen) (was 2044.8, -4448.1, wander 5)
UPDATE `creature` SET `position_x`=2049.55, `position_y`=-4550.623, `position_z`=209.819, `orientation`=5.6615, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107543; -- Chill Nymph, Retail CO2 spawn point (4 spawns seen) (was 2043.8, -4544.9, wander 5)
UPDATE `creature` SET `position_x`=2051.992, `position_y`=-4587.944, `position_z`=213.381, `orientation`=5.5902, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107545; -- Chill Nymph, Retail CO2 spawn point (3 spawns seen) (was 2053.8, -4594.4, wander 5)
UPDATE `creature` SET `position_x`=2054.028, `position_y`=-4480.268, `position_z`=209.548, `orientation`=0.9623, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107532; -- Chill Nymph, Retail CO2 spawn point (3 spawns seen) (was 2059.1, -4479.9, wander 5)
UPDATE `creature` SET `position_x`=2074.376, `position_y`=-4458.807, `position_z`=212.067, `orientation`=2.4099, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107540; -- Chill Nymph, Retail CO2 spawn point (1 spawn seen) (was 2011.6, -4437.6, wander 5)
UPDATE `creature` SET `position_x`=2082.609, `position_y`=-4546.999, `position_z`=213.181, `orientation`=2.9539, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107546; -- Chill Nymph, Retail CO2 spawn point (3 spawns seen) (was 2066.5, -4543.5, wander 5)
UPDATE `creature` SET `position_x`=2082.967, `position_y`=-4480.057, `position_z`=212.28, `orientation`=2.4254, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107547; -- Chill Nymph, Retail CO2 spawn point (3 spawns seen) (was 2078.1, -4488.5, wander 5)
UPDATE `creature` SET `position_x`=2083.706, `position_y`=-4516.422, `position_z`=212.974, `orientation`=3.1531, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23678 AND `guid`=107550; -- Chill Nymph, Retail CO2 spawn point (2 spawns seen) (was 2080.8, -4509.0, wander 5)
DELETE FROM `creature` WHERE `id`=23678 AND `guid` IN (136455);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(136455, 23678, 571, 0, 0, 1, 1, 0, 2058.439, -4518.289, 209.943, 2.6269, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65655, 2, NULL); -- Chill Nymph, Retail CO2 spawn point (2 spawns seen) (new)

-- Frost Nymph 23677: 8 Retail CO2 spawn points (AC 6; 8 alive at once); roams up to 20 yd
UPDATE `creature` SET `position_x`=2138.185, `position_y`=-5123.755, `position_z`=236.523, `orientation`=1.6393, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23677 AND `guid`=107420; -- Frost Nymph, Retail CO2 spawn point (1 spawn seen) (was 2164.7, -5107.7, wander 5)
UPDATE `creature` SET `position_x`=2150.342, `position_y`=-5148.418, `position_z`=238.143, `orientation`=5.9137, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23677 AND `guid`=107406; -- Frost Nymph, Retail CO2 spawn point (3 spawns seen) (was 2143.4, -5143.4, wander 5)
UPDATE `creature` SET `position_x`=2150.471, `position_y`=-5116.11, `position_z`=236.735, `orientation`=1.709, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23677 AND `guid`=107418; -- Frost Nymph, Retail CO2 spawn point (2 spawns seen) (was 2155.8, -5117.7, wander 5)
UPDATE `creature` SET `position_x`=2151.87, `position_y`=-5083.792, `position_z`=236.488, `orientation`=0.9386, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23677 AND `guid`=107409; -- Frost Nymph, Retail CO2 spawn point (2 spawns seen) (was 2157.7, -5089.0, wander 5)
UPDATE `creature` SET `position_x`=2184.816, `position_y`=-5154.662, `position_z`=242.529, `orientation`=6.0982, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23677 AND `guid`=107419; -- Frost Nymph, Retail CO2 spawn point (2 spawns seen) (was 2186.9, -5155.6, wander 5)
UPDATE `creature` SET `position_x`=2215.41, `position_y`=-5149.467, `position_z`=244.463, `orientation`=2.4135, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23677 AND `guid`=107421; -- Frost Nymph, Retail CO2 spawn point (2 spawns seen) (was 2200.1, -5146.9, wander 5)
DELETE FROM `creature` WHERE `id`=23677 AND `guid` IN (136456, 136457);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(136456, 23677, 571, 0, 0, 1, 1, 0, 2195.726, -5085.156, 236.199, 6.2187, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Frost Nymph, Retail CO2 spawn point (1 spawn seen) (new)
(136457, 23677, 571, 0, 0, 1, 1, 0, 2221.53, -5114.84, 238.495, 4.9291, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL); -- Frost Nymph, Retail CO2 spawn point (2 spawns seen) (new)

-- Thornvine Creeper 23874: 36 Retail CO2 spawn points (AC 17; up to 30 alive at once in view); roams up to 20 yd (p99 20.9)
UPDATE `creature` SET `position_x`=2300.865, `position_y`=-4662.621, `position_z`=220.88, `orientation`=1.3171, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102121; -- Thornvine Creeper, Retail CO2 spawn point (3 spawns seen) (was 2303.2, -4661.7, wander 5)
UPDATE `creature` SET `position_x`=2316.811, `position_y`=-4616.939, `position_z`=217.396, `orientation`=1.8224, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102112; -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (was 2320.3, -4618.0, wander 5)
UPDATE `creature` SET `position_x`=2327.815, `position_y`=-4567.27, `position_z`=220.838, `orientation`=0.444, `wander_distance`=20, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102111; -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (was 2327.0, -4568.2, wander 5)
UPDATE `creature` SET `position_x`=2352.14, `position_y`=-4684.296, `position_z`=234.205, `orientation`=4.411, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102120; -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (was 2353.6, -4663.9, wander 5)
UPDATE `creature` SET `position_x`=2352.617, `position_y`=-4650.643, `position_z`=226.817, `orientation`=5.3438, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102118; -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (was 2355.4, -4661.1, wander 5)
UPDATE `creature` SET `position_x`=2353.182, `position_y`=-4582.792, `position_z`=221.291, `orientation`=1.1709, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102115; -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (was 2358.6, -4576.2, wander 5)
UPDATE `creature` SET `position_x`=2353.243, `position_y`=-4617.801, `position_z`=225.742, `orientation`=5.6692, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102122; -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (was 2351.6, -4619.0, wander 5)
UPDATE `creature` SET `position_x`=2378.376, `position_y`=-4544.717, `position_z`=216.05, `orientation`=5.021, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102114; -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (was 2379.0, -4541.8, wander 5)
UPDATE `creature` SET `position_x`=2384.75, `position_y`=-4585.498, `position_z`=224.053, `orientation`=6.1598, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102116; -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (was 2392.8, -4580.0, wander 5)
UPDATE `creature` SET `position_x`=2401.639, `position_y`=-4618.592, `position_z`=227.447, `orientation`=0.2935, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102117; -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (was 2408.7, -4630.3, wander 5)
UPDATE `creature` SET `position_x`=2403.391, `position_y`=-4655.379, `position_z`=226.386, `orientation`=2.1364, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102119; -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (was 2407.5, -4654.2, wander 5)
UPDATE `creature` SET `position_x`=2411.553, `position_y`=-4580.337, `position_z`=225.049, `orientation`=5.7226, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102113; -- Thornvine Creeper, Retail CO2 spawn point (3 spawns seen) (was 2416.4, -4570.8, wander 5)
UPDATE `creature` SET `position_x`=2419.517, `position_y`=-4550.901, `position_z`=221.018, `orientation`=1.0866, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102108; -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (was 2422.1, -4556.6, wander 5)
UPDATE `creature` SET `position_x`=2448.716, `position_y`=-4582.015, `position_z`=232.97, `orientation`=1.5913, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102107; -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (was 2440.1, -4573.8, wander 5)
UPDATE `creature` SET `position_x`=2449.277, `position_y`=-4617.305, `position_z`=231.725, `orientation`=3.2723, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102109; -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (was 2445.6, -4616.8, wander 5)
UPDATE `creature` SET `position_x`=2479.876, `position_y`=-4583.122, `position_z`=236.58, `orientation`=1.8757, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102106; -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (was 2482.7, -4577.3, wander 5)
UPDATE `creature` SET `position_x`=2504.453, `position_y`=-4552.995, `position_z`=237.042, `orientation`=0.5327, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23874 AND `guid`=102095; -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (was 2499.6, -4553.0, wander 5)
DELETE FROM `creature` WHERE `id`=23874 AND `guid` IN (136458, 136459, 136460, 136461, 136462, 136463, 136464, 136465, 136466, 136467, 136468, 136469, 136470, 136471, 136472, 136473, 136474, 136475, 136476);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(136458, 23874, 571, 0, 0, 1, 1, 0, 2319.18, -4687.079, 226.747, 5.7564, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (new)
(136459, 23874, 571, 0, 0, 1, 1, 0, 2345.904, -4751.854, 234.182, 2.7614, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (new)
(136460, 23874, 571, 0, 0, 1, 1, 0, 2350.712, -4717.465, 232.244, 4.352, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (new)
(136461, 23874, 571, 0, 0, 1, 1, 0, 2377.59, -4651.457, 230.37, 4.0857, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (new)
(136462, 23874, 571, 0, 0, 1, 1, 0, 2381.025, -4682.896, 229.891, 1.3439, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (new)
(136463, 23874, 571, 0, 0, 1, 1, 0, 2383.734, -4746.577, 232.236, 5.4752, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (3 spawns seen) (new)
(136464, 23874, 571, 0, 0, 1, 1, 0, 2405.62, -4693.487, 227.114, 0.8718, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (new)
(136465, 23874, 571, 0, 0, 1, 1, 0, 2407.027, -4696.361, 226.983, 5.8064, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (new)
(136466, 23874, 571, 0, 0, 1, 1, 0, 2417.302, -4715.496, 226.583, 0.9981, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (3 spawns seen) (new)
(136467, 23874, 571, 0, 0, 1, 1, 0, 2419.606, -4750.702, 237.408, 3.1238, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65655, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (new)
(136468, 23874, 571, 0, 0, 1, 1, 0, 2438.139, -4663.008, 226.433, 2.2154, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (new)
(136469, 23874, 571, 0, 0, 1, 1, 0, 2447.706, -4718.042, 229.398, 1.6215, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (new)
(136470, 23874, 571, 0, 0, 1, 1, 0, 2450.156, -4746.58, 234.308, 5.9586, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65655, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (new)
(136471, 23874, 571, 0, 0, 1, 1, 0, 2452.646, -4685.233, 227.799, 0.8552, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (3 spawns seen) (new)
(136472, 23874, 571, 0, 0, 1, 1, 0, 2455.23, -4646.841, 228.7, 1.7733, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (3 spawns seen) (new)
(136473, 23874, 571, 0, 0, 1, 1, 0, 2482.514, -4617.038, 234.783, 0.4264, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (new)
(136474, 23874, 571, 0, 0, 1, 1, 0, 2485.345, -4682.651, 228.705, 0.6935, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65655, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (new)
(136475, 23874, 571, 0, 0, 1, 1, 0, 2498.801, -4647.372, 232.273, 2.7308, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Thornvine Creeper, Retail CO2 spawn point (2 spawns seen) (new)
(136476, 23874, 571, 0, 0, 1, 1, 0, 2523.501, -4622.833, 238.037, 5.4643, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL); -- Thornvine Creeper, Retail CO2 spawn point (1 spawn seen) (new)

-- Ice Elemental 23919: 36 Retail CO2 spawn points (AC 19; up to 30 alive at once in view); roams up to 20 yd (p99 20)
UPDATE `creature` SET `position_x`=2090.425, `position_y`=-5224.583, `position_z`=232.9, `orientation`=2.7059, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106208; -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (was 2090.5, -5222.9, wander 5)
UPDATE `creature` SET `position_x`=2092.325, `position_y`=-5166.746, `position_z`=233.13, `orientation`=5.1451, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106221; -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (was 2095.3, -5183.6, wander 5)
UPDATE `creature` SET `position_x`=2100.769, `position_y`=-5114.18, `position_z`=237.483, `orientation`=0.5055, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106231; -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (was wander 0, MovementType 0)
UPDATE `creature` SET `position_x`=2113.61, `position_y`=-5221.758, `position_z`=239.389, `orientation`=2.7446, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106224; -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (was 2115.2, -5213.5, wander 5)
UPDATE `creature` SET `position_x`=2114.545, `position_y`=-5186.6, `position_z`=239.47, `orientation`=5.4617, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106227; -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (was 2110.7, -5184.4, wander 5)
UPDATE `creature` SET `position_x`=2117.448, `position_y`=-5150.474, `position_z`=240.325, `orientation`=0.2848, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106217; -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (was 2117.9, -5150.7, wander 5)
UPDATE `creature` SET `position_x`=2118.208, `position_y`=-5087.788, `position_z`=239.132, `orientation`=6.1268, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106215; -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (was 2117.6, -5090.4, wander 5)
UPDATE `creature` SET `position_x`=2150.215, `position_y`=-5179.248, `position_z`=241.29, `orientation`=5.9053, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106220; -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (was 2093.9, -5205.6, wander 5)
UPDATE `creature` SET `position_x`=2151.763, `position_y`=-5245.849, `position_z`=245.817, `orientation`=4.4192, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106230; -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (was 2152.7, -5245.4, wander 5)
UPDATE `creature` SET `position_x`=2152.146, `position_y`=-5218.091, `position_z`=245.299, `orientation`=5.674, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106226; -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (was 2156.5, -5227.1, wander 5)
UPDATE `creature` SET `position_x`=2182.035, `position_y`=-5181.592, `position_z`=244.606, `orientation`=2.7057, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106213; -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (was 2180.6, -5175.7, wander 5)
UPDATE `creature` SET `position_x`=2186.305, `position_y`=-5217.279, `position_z`=244.8, `orientation`=1.9199, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106232; -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (was 2176.1, -5222.5, wander 5)
UPDATE `creature` SET `position_x`=2186.552, `position_y`=-5248.382, `position_z`=249.85, `orientation`=0.0357, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106229; -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (was 2190.1, -5243.9, wander 5)
UPDATE `creature` SET `position_x`=2219.936, `position_y`=-5186.522, `position_z`=250.369, `orientation`=5.6495, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106219; -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (was 2207.2, -5193.3, wander 5)
UPDATE `creature` SET `position_x`=2221.49, `position_y`=-5249.202, `position_z`=251.96, `orientation`=1.1934, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106214; -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (was 2220.3, -5259.2, wander 5)
UPDATE `creature` SET `position_x`=2222.415, `position_y`=-5216.549, `position_z`=249.705, `orientation`=6.1796, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106233; -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (was 2224.4, -5220.5, wander 5)
UPDATE `creature` SET `position_x`=2246.314, `position_y`=-5166.28, `position_z`=252.989, `orientation`=1.9975, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106223; -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (was 2243.8, -5171.7, wander 5)
UPDATE `creature` SET `position_x`=2253.628, `position_y`=-5185.277, `position_z`=254.735, `orientation`=4.1102, `wander_distance`=20, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106225; -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (was 2268.0, -5187.5, wander 5)
UPDATE `creature` SET `position_x`=2277.874, `position_y`=-5141.726, `position_z`=253.298, `orientation`=1.8888, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23919 AND `guid`=106216; -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (was 2270.1, -5206.3, wander 0, MovementType 0)
DELETE FROM `creature` WHERE `id`=23919 AND `guid` IN (136477, 136478, 136479, 136480, 136481, 136482, 136483, 136484, 136485, 136486, 136487, 136488, 136489, 136490, 136491, 136492, 136493);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(136477, 23919, 571, 0, 0, 1, 1, 0, 2121.657, -5057.627, 237.033, 5.6264, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (new)
(136478, 23919, 571, 0, 0, 1, 1, 0, 2152.15, -5053.291, 237.507, 6.25, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (new)
(136479, 23919, 571, 0, 0, 1, 1, 0, 2156.957, -5025.174, 244.792, 0.5349, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (new)
(136480, 23919, 571, 0, 0, 1, 1, 0, 2179.484, -5051.111, 240.736, 5.0269, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (new)
(136481, 23919, 571, 0, 0, 1, 1, 0, 2182.8, -5015.377, 245.603, 2.3989, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (new)
(136482, 23919, 571, 0, 0, 1, 1, 0, 2195.939, -4983.867, 244.168, 4.4465, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (new)
(136483, 23919, 571, 0, 0, 1, 1, 0, 2213.02, -5017.992, 245.849, 1.2624, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (3 spawns seen) (new)
(136484, 23919, 571, 0, 0, 1, 1, 0, 2218.104, -5052.163, 241.597, 5.5761, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (new)
(136485, 23919, 571, 0, 0, 1, 1, 0, 2249.331, -5038.96, 249.625, 1.394, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (new)
(136486, 23919, 571, 0, 0, 1, 1, 0, 2249.999, -5018.69, 247.425, 0.6978, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (new)
(136487, 23919, 571, 0, 0, 1, 1, 0, 2250.491, -5118.127, 242.084, 0.2289, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (new)
(136488, 23919, 571, 0, 0, 1, 1, 0, 2251.008, -5084.362, 244.463, 4.2542, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (new)
(136489, 23919, 571, 0, 0, 1, 1, 0, 2252.445, -4984.553, 242.909, 0.567, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (new)
(136490, 23919, 571, 0, 0, 1, 1, 0, 2278.71, -5053.895, 255.135, 0.7754, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (2 spawns seen) (new)
(136491, 23919, 571, 0, 0, 1, 1, 0, 2287.051, -5080.805, 254.524, 1.2979, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (new)
(136492, 23919, 571, 0, 0, 1, 1, 0, 2289.247, -4983.441, 248.792, 4.1154, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (new)
(136493, 23919, 571, 0, 0, 1, 1, 0, 2289.469, -5115.997, 253.437, 2.1194, 300, 20, 0, 1, 0, 1, 0, 0, 0, '', 65940, 2, NULL); -- Ice Elemental, Retail CO2 spawn point (1 spawn seen) (new)

-- Spore 23876: 29 fixed sites (AC 15, all exact); respawn 50-71 s in 10 Retail observations (was 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23876 AND `guid`=102303; -- Spore, seen here in 35 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23876 AND `guid`=102294; -- Spore, seen here in 31 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23876 AND `guid`=102302; -- Spore, seen here in 46 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23876 AND `guid`=102304; -- Spore, seen here in 44 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23876 AND `guid`=102305; -- Spore, seen here in 43 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23876 AND `guid`=102297; -- Spore, seen here in 45 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23876 AND `guid`=102295; -- Spore, seen here in 43 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23876 AND `guid`=102277; -- Spore, seen here in 44 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23876 AND `guid`=102306; -- Spore, seen here in 45 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23876 AND `guid`=102296; -- Spore, seen here in 45 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23876 AND `guid`=102298; -- Spore, seen here in 47 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23876 AND `guid`=102299; -- Spore, seen here in 46 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23876 AND `guid`=102287; -- Spore, seen here in 45 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23876 AND `guid`=102288; -- Spore, seen here in 47 captures (was respawn 300)
UPDATE `creature` SET `spawntimesecs`=60, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23876 AND `guid`=102286; -- Spore, seen here in 46 captures (was respawn 300)
DELETE FROM `creature` WHERE `id`=23876 AND `guid` IN (136494, 136495, 136496, 136497, 136498, 136499, 136500, 136501, 136502, 136503, 136504, 136505, 136506, 136507);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(136494, 23876, 571, 0, 0, 1, 1, 0, 2358.014, -4703.054, 232.471, 3.8572, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Spore, seen here in 49 captures (new)
(136495, 23876, 571, 0, 0, 1, 1, 0, 2374.946, -4739.198, 230.027, 2.9322, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Spore, seen here in 51 captures (new)
(136496, 23876, 571, 0, 0, 1, 1, 0, 2392.184, -4686.914, 229.038, 0.576, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Spore, seen here in 49 captures (new)
(136497, 23876, 571, 0, 0, 1, 1, 0, 2402.111, -4756.907, 232.083, 3.9095, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Spore, seen here in 55 captures (new)
(136498, 23876, 571, 0, 0, 1, 1, 0, 2404.961, -4713.151, 227.088, 2.1642, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Spore, seen here in 51 captures (new)
(136499, 23876, 571, 0, 0, 1, 1, 0, 2416.825, -4666.351, 225.812, 4.7124, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Spore, seen here in 48 captures (new)
(136500, 23876, 571, 0, 0, 1, 1, 0, 2426.582, -4649.581, 225.213, 3.5954, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Spore, seen here in 47 captures (new)
(136501, 23876, 571, 0, 0, 1, 1, 0, 2429.316, -4720.559, 227.856, 5.3233, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Spore, seen here in 48 captures (new)
(136502, 23876, 571, 0, 0, 1, 1, 0, 2443.215, -4696.401, 226.859, 2.7053, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Spore, seen here in 50 captures (new)
(136503, 23876, 571, 0, 0, 1, 1, 0, 2450.529, -4672.101, 226.886, 5.6374, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Spore, seen here in 49 captures (new)
(136504, 23876, 571, 0, 0, 1, 1, 0, 2466.932, -4626.697, 232.06, 0.5934, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Spore, seen here in 49 captures (new)
(136505, 23876, 571, 0, 0, 1, 1, 0, 2476.192, -4607.465, 235.105, 0.0349, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Spore, seen here in 47 captures (new)
(136506, 23876, 571, 0, 0, 1, 1, 0, 2490.231, -4659.674, 228.597, 3.159, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Spore, seen here in 49 captures (new)
(136507, 23876, 571, 0, 0, 1, 1, 0, 2490.413, -4636.36, 233.834, 3.0194, 60, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL); -- Spore, seen here in 50 captures (new)

-- Lurielle 24117: same spot in 47 captures
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24117 AND `guid`=100784; -- Lurielle (same spot)

-- Keeper Witherleaf 24638: Retail CO2 at the west end of her walk; she walks three arms out from a hub in turn, no stops (was wander 5, 41 yd away)
UPDATE `creature` SET `position_x`=2367.32, `position_y`=-4619.27, `position_z`=227.245, `orientation`=5.3215, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24638 AND `guid`=101930; -- Keeper Witherleaf (was 2392.4, -4652.0, wander 5)

DELETE FROM `creature_addon` WHERE `guid` IN (101930);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(101930, 1019300, 0, 0, 1, 0, 0, ''); -- Keeper Witherleaf

-- Keeper Witherleaf 36-node walk (17 sniffed nodes)
DELETE FROM `waypoint_data` WHERE `id`=1019300;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1019300, 1, 2381.744, -4639.928, 229.473, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 2, 2392.43, -4651.981, 228.965, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 3, 2408.689, -4656.227, 225.393, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 4, 2417.036, -4674.13, 224.791, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 5, 2431.093, -4673.237, 225.293, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 6, 2444.913, -4660.799, 227.154, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 7, 2461.468, -4655.304, 228.389, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 8, 2490.959, -4658.047, 228.895, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 9, 2461.468, -4655.304, 228.389, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 10, 2444.913, -4660.799, 227.154, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 11, 2421.213, -4646.195, 225.083, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 12, 2410.937, -4630.861, 227.1, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 13, 2399.369, -4608.989, 227.441, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 14, 2417.198, -4643.653, 225.581, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 15, 2407.108, -4660.696, 225.392, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 16, 2416.135, -4678.543, 224.821, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 17, 2397.151, -4701.747, 228.504, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 18, 2419.904, -4731.354, 231.272, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 19, 2397.151, -4701.747, 228.504, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 20, 2416.135, -4678.543, 224.821, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 21, 2407.108, -4660.696, 225.392, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 22, 2417.198, -4643.653, 225.581, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 23, 2399.369, -4608.989, 227.441, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 24, 2410.937, -4630.861, 227.1, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 25, 2421.213, -4646.195, 225.083, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 26, 2444.913, -4660.799, 227.154, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 27, 2461.468, -4655.304, 228.389, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 28, 2490.959, -4658.047, 228.895, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 29, 2461.468, -4655.304, 228.389, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 30, 2444.913, -4660.799, 227.154, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 31, 2431.093, -4673.237, 225.293, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 32, 2417.036, -4674.13, 224.791, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 33, 2408.689, -4656.227, 225.393, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 34, 2392.43, -4651.981, 228.965, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 35, 2381.744, -4639.928, 229.473, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019300, 36, 2367.126, -4620.096, 227.134, NULL, 0, 0, 0, 0, 0, 100, 0);

-- Blacksouled Keeper 23875: AC had none; 2 Retail CO2 spawn points, each starts a walk; respawn 121 s (both observations)
DELETE FROM `creature` WHERE `id`=23875 AND `guid` IN (136508, 136509);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(136508, 23875, 571, 0, 0, 1, 1, 0, 2432.967, -4733.315, 231.954, 1.8675, 120, 0, 0, 1, 0, 2, 0, 0, 0, '', 65655, 2, NULL), -- Blacksouled Keeper, Retail CO2 spawn point (1 spawn seen) (new)
(136509, 23875, 571, 0, 0, 1, 1, 0, 2454.342, -4588.73, 233.926, 5.5404, 120, 0, 0, 1, 0, 2, 0, 0, 0, '', 65940, 2, NULL); -- Blacksouled Keeper, Retail CO2 spawn point (2 spawns seen) (new)

DELETE FROM `creature_addon` WHERE `guid` IN (136509, 136508);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(136509, 1365090, 0, 0, 1, 0, 0, ''), -- Blacksouled Keeper
(136508, 1365080, 0, 0, 1, 0, 0, ''); -- Blacksouled Keeper

-- Blacksouled Keeper, north: one-way loop of 15 nodes, no stops
DELETE FROM `waypoint_data` WHERE `id`=1365090;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1365090, 1, 2470.773, -4603.827, 234.772, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 2, 2492.95, -4636.785, 234.153, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 3, 2498.296, -4655.403, 230.805, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 4, 2482.89, -4685.684, 229.015, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 5, 2459.693, -4696.042, 229.245, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 6, 2444.84, -4701.081, 226.754, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 7, 2424.979, -4718.69, 227.156, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 8, 2404.789, -4716.14, 227.009, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 9, 2380.367, -4683.579, 229.87, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 10, 2376.664, -4651.025, 230.332, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 11, 2369.229, -4628.657, 227.58, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 12, 2373.302, -4601.216, 226.807, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 13, 2400.327, -4588.67, 225.293, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 14, 2428.546, -4570.897, 227.194, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365090, 15, 2454.715, -4589.214, 233.918, NULL, 0, 0, 0, 0, 0, 100, 0);

-- Blacksouled Keeper, south: back and forth along 15 nodes, no stops
DELETE FROM `waypoint_data` WHERE `id`=1365080;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1365080, 1, 2455.245, -4720.486, 230.333, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 2, 2463.187, -4703.93, 229.995, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 3, 2473.666, -4692.324, 230.444, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 4, 2481.846, -4701.113, 234.287, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 5, 2489.027, -4723.714, 235.908, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 6, 2472.57, -4736.8, 233.505, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 7, 2456.154, -4750.898, 235.205, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 8, 2434.31, -4752.708, 236.237, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 9, 2405.752, -4764.285, 232.798, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 10, 2391.757, -4742.108, 231.354, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 11, 2372.682, -4741.788, 230.868, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 12, 2356.64, -4758.077, 235.233, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 13, 2337.407, -4743.486, 235.024, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 14, 2343.209, -4712.823, 233.029, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 15, 2337.407, -4743.486, 235.024, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 16, 2356.64, -4758.077, 235.233, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 17, 2372.682, -4741.788, 230.868, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 18, 2391.757, -4742.108, 231.354, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 19, 2405.752, -4764.285, 232.798, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 20, 2434.31, -4752.708, 236.237, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 21, 2456.154, -4750.898, 235.205, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 22, 2472.57, -4736.8, 233.505, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 23, 2489.027, -4723.714, 235.908, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 24, 2481.846, -4701.113, 234.287, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 25, 2473.666, -4692.324, 230.444, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 26, 2463.187, -4703.93, 229.995, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 27, 2455.245, -4720.486, 230.333, NULL, 0, 0, 0, 0, 0, 100, 0),
(1365080, 28, 2439.726, -4731.941, 231.415, NULL, 0, 0, 0, 0, 0, 100, 0);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (23677, 23763, 23875, 23919, 24117);

-- Chill Nymph: Summon Scarlet Bud 42388 out of combat 3-12.7 s after spawn, again every 314-362 s (the bud lasts 6 min; the timer does not restart on reset, so pulling a nymph again and again does not summon more); Wrath 9739 first 5.2-12.1 s, repeat 4.8-11.3 s (was 2-3 s, 75%); quest rows unchanged, comments in Keira3 wording
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 23678);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23678, 0, 0, 0, 2, 0, 100, 1, 0, 30, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chill Nymph - Between 0-30% Health - Say Line 0 (No Repeat)'),
(23678, 0, 1, 0, 0, 0, 100, 0, 5200, 12100, 4800, 11300, 0, 0, 11, 9739, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Chill Nymph - In Combat - Cast ''Wrath'''),
(23678, 0, 2, 3, 8, 0, 100, 512, 43340, 0, 30000, 30000, 0, 0, 66, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Chill Nymph - On Spellhit ''Lurielle''s Pendant'' - Set Orientation Invoker'),
(23678, 0, 3, 4, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 33, 24117, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Chill Nymph - On Spellhit ''Lurielle''s Pendant'' - Quest Credit ''The Fallen Sisters'''),
(23678, 0, 4, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 80, 2367800, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chill Nymph - On Spellhit ''Lurielle''s Pendant'' - Run Script'),
(23678, 0, 5, 0, 40, 0, 100, 512, 1, 23678, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chill Nymph - On Waypoint 1 Reached - Despawn Instant'),
(23678, 0, 6, 0, 1, 0, 100, 256, 3000, 12700, 314000, 362000, 0, 0, 11, 42388, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chill Nymph - Out of Combat - Cast ''Summon Scarlet Bud''');

-- Scarlet Ivy: summoned by Chill Nymphs; roams up to ~20 yd around where it appeared (p90 22 yd); Thorns 33907 once, 11.7-19.1 s into combat
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 23763);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23763, 0, 0, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 89, 20, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scarlet Ivy - On Reset - Start Random Movement'),
(23763, 0, 1, 0, 0, 0, 100, 1, 11700, 19100, 0, 0, 0, 0, 11, 33907, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scarlet Ivy - In Combat - Cast ''Thorns''');

-- Lurielle starts the snowball rounds: in 58 sniffed rounds every Frost Nymph in view starts throwing within ~2 s (p90 9 s) of the others, with nothing seen setting a round off; rounds come 183-300 s apart
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 24117);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24117, 0, 0, 0, 1, 0, 100, 0, 180000, 300000, 180000, 300000, 0, 0, 223, 1, 0, 0, 0, 0, 0, 9, 23677, 0, 100, 1, 0, 0, 0, 0, 'Lurielle - Out of Combat - Do Action 1');

-- Frost Nymph: joins each snowball round; Frost Shock 12548 first 7.9-12.8 s, repeat 8-8.1 s
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 23677);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23677, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2367700, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Nymph - On Action 1 Done - Run Script'),
(23677, 0, 1, 0, 0, 0, 100, 0, 7900, 12800, 8000, 8100, 0, 0, 11, 12548, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Nymph - In Combat - Cast ''Frost Shock''');

-- Frost Nymph snowball round, as sniffed: stands, throws, +3.3 s throws, +2.8 s laughs, +3.7 s throws, +2.7 s laughs, walks on ~1.7 s later. Snowball needs no target: its script hits one random Frost Nymph or Lurielle within 50 yd. Paused, not rooted: Cast skips a rooted caster aiming at itself
DELETE FROM `smart_scripts` WHERE (`source_type` = 9 AND `entryorguid` = 2367700);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2367700, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Nymph - Actionlist - Pause Movement'),
(2367700, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 42447, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Nymph - Actionlist - Cast ''Snowball'''),
(2367700, 9, 2, 0, 0, 0, 100, 0, 3300, 3300, 0, 0, 0, 0, 11, 42447, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Nymph - Actionlist - Cast ''Snowball'''),
(2367700, 9, 3, 0, 0, 0, 100, 0, 2800, 2800, 0, 0, 0, 0, 5, 153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Nymph - Actionlist - Play Emote 153'),
(2367700, 9, 4, 0, 0, 0, 100, 0, 3700, 3700, 0, 0, 0, 0, 11, 42447, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Nymph - Actionlist - Cast ''Snowball'''),
(2367700, 9, 5, 0, 0, 0, 100, 0, 2700, 2700, 0, 0, 0, 0, 5, 153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Nymph - Actionlist - Play Emote 153'),
(2367700, 9, 6, 0, 0, 0, 100, 0, 1700, 1700, 0, 0, 0, 0, 236, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Nymph - Actionlist - Resume Movement');

-- Snowball 42447: one random Frost Nymph or Lurielle within 50 yd per throw (812 sniffed throws: 648 at nymphs, 161 at Lurielle, always one target)
DELETE FROM `spell_script_names` WHERE `spell_id` = 42447 AND `ScriptName` = 'spell_frozen_glade_snowball';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(42447, 'spell_frozen_glade_snowball');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 42447;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 42447, 0, 0, 31, 0, 3, 23677, 0, 0, 0, 0, '', 'Snowball only targets Frost Nymphs and Lurielle'),
(13, 1, 42447, 0, 1, 31, 0, 3, 24117, 0, 0, 0, 0, '', 'Snowball only targets Frost Nymphs and Lurielle');

-- Thornvine Creeper: Thorns 33907 0-7.3 s after spawn and again when it lapses (10 min), also in combat when missing (first 1.6-14.7 s); Entangling Roots 31287 first 4.6-12.8 s, repeat 13-19.4 s
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 23874);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23874, 0, 0, 0, 1, 0, 100, 0, 0, 7300, 4000, 6000, 0, 0, 11, 33907, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thornvine Creeper - Out of Combat - Cast ''Thorns'''),
(23874, 0, 1, 0, 0, 0, 100, 0, 4600, 12800, 13000, 19400, 0, 0, 11, 31287, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Thornvine Creeper - In Combat - Cast ''Entangling Roots'''),
(23874, 0, 2, 0, 0, 0, 100, 0, 1600, 14700, 4000, 6000, 0, 0, 11, 33907, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thornvine Creeper - In Combat - Cast ''Thorns''');

-- Spore: Spore Cloud 42526 always, in and out of combat, ~1 s after spawn then every 4.8-4.9 s (was in combat only, 23-28 s); quest rows unchanged
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 23876);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23876, 0, 0, 0, 60, 0, 100, 0, 1000, 1100, 4800, 4900, 0, 0, 11, 42526, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spore - Update - Cast ''Spore Cloud'''),
(23876, 0, 1, 0, 6, 0, 100, 513, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spore - On Just Died - Set Event Phase 1'),
(23876, 0, 2, 0, 8, 1, 100, 513, 43354, 0, 0, 0, 0, 0, 33, 24235, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Spore - On Spellhit ''Enchanted Ice Core'' - Quest Credit ''Seeds of the Blacksouled Keepers''');

-- Blacksouled Keeper: Wrath 43619 first 5.2-10.1 s, repeat 3.2-8.1 s
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 23875);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23875, 0, 0, 0, 0, 0, 100, 0, 5200, 10100, 3200, 8100, 0, 0, 11, 43619, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Blacksouled Keeper - In Combat - Cast ''Wrath''');

-- Keeper Witherleaf: Wrath 43619 first 4.8-11.7 s, repeat 2.9-6.5 s (was 4-12 s)
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 24638);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24638, 0, 0, 0, 0, 0, 100, 0, 4800, 11700, 2900, 6500, 0, 0, 11, 43619, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Keeper Witherleaf - In Combat - Cast ''Wrath''');

-- Ice Elemental: Vertex Color Lt. Blue 42617 on itself at spawn; Throw Ice 43543 first 5-13.3 s (fights end a median 6.9 s later; the 2 repeats came 8.1 and 29.2 s on)
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 23919);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23919, 0, 0, 0, 63, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 42617, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ice Elemental - On Just Created - Cast ''Vertex Color Lt. Blue'''),
(23919, 0, 1, 0, 0, 0, 100, 0, 5000, 13300, 8100, 29200, 0, 0, 11, 43543, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Ice Elemental - In Combat - Cast ''Throw Ice''');
