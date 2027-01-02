-- Drakkari Skullcrusher (quest 12690 Fuel for the Fire), rebuilt from sniffs (builds 71317 and 71586)
-- 49 living spawns that wander 10 yd and 3 permanently dead ones (Permanent Feign Death 29266).
-- CreateObject 2: seen spawning. 1: never seen spawning, the sighting closest to the middle of the wander area.

-- Permanently dead
UPDATE `creature` SET `wander_distance` = 0, `MovementType` = 0, `unit_flags` = 537166080, `VerifiedBuild` = 71317, `CreateObject` = 1 WHERE `id` = 28844 AND `guid` IN (112203, 112204, 112205);

DELETE FROM `creature_addon` WHERE `guid` IN (112203, 112204, 112205);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(112203, 0, 0, 0, 1, 0, 0, '29266'),
(112204, 0, 0, 0, 1, 0, 0, '29266'),
(112205, 0, 0, 0, 1, 0, 0, '29266');

DELETE FROM `creature_movement_override` WHERE `SpawnId` IN (112203, 112204, 112205);
INSERT INTO `creature_movement_override` (`SpawnId`, `Ground`, `Swim`, `Flight`, `Rooted`, `Chase`, `Random`, `InteractionPauseTimer`) VALUES
(112203, NULL, NULL, NULL, 1, NULL, NULL, NULL),
(112204, NULL, NULL, NULL, 1, NULL, NULL, NULL),
(112205, NULL, NULL, NULL, 1, NULL, NULL, NULL);

-- Existing living spawns
UPDATE `creature` SET `position_x` = 6333.8696, `position_y` = -2387.2944, `position_z` = 297.81458, `orientation` = 6.0568576, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 1 WHERE `id` = 28844 AND `guid` = 112266;
UPDATE `creature` SET `position_x` = 6338.414, `position_y` = -2376.4192, `position_z` = 296.77188, `orientation` = 3.6099339, `wander_distance` = 10, `VerifiedBuild` = 71586, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112267;
UPDATE `creature` SET `position_x` = 6344.182, `position_y` = -2398.2407, `position_z` = 297.1289, `orientation` = 5.3772883, `wander_distance` = 10, `VerifiedBuild` = 71586, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112268;
UPDATE `creature` SET `position_x` = 6327.8843, `position_y` = -2380.232, `position_z` = 297.3959, `orientation` = 0.1840075, `wander_distance` = 10, `VerifiedBuild` = 71586, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112269;
UPDATE `creature` SET `position_x` = 6435.684, `position_y` = -2362.3733, `position_z` = 295.71072, `orientation` = 3.7155118, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112270;
UPDATE `creature` SET `position_x` = 6414.2915, `position_y` = -2319.4832, `position_z` = 293.21863, `orientation` = 2.1923428, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112271;
UPDATE `creature` SET `position_x` = 6481.772, `position_y` = -2271.1833, `position_z` = 293.23257, `orientation` = 5.0109596, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 1 WHERE `id` = 28844 AND `guid` = 112272;
UPDATE `creature` SET `position_x` = 6504.8105, `position_y` = -2281.5815, `position_z` = 294.9043, `orientation` = 0.1430186, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112273;
UPDATE `creature` SET `position_x` = 6347.145, `position_y` = -2346.1562, `position_z` = 291.78702, `orientation` = 0.0058593, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112274;
UPDATE `creature` SET `position_x` = 6430.3315, `position_y` = -2260.677, `position_z` = 287.766, `orientation` = 1.6823159, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112275;
UPDATE `creature` SET `position_x` = 6457.9165, `position_y` = -2302.5635, `position_z` = 294.644, `orientation` = 0.8380062, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112276;
UPDATE `creature` SET `position_x` = 6482.1045, `position_y` = -2261.726, `position_z` = 292.49692, `orientation` = 4.9692154, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112277;
UPDATE `creature` SET `position_x` = 6395.259, `position_y` = -2356.8054, `position_z` = 296.1606, `orientation` = 5.1202693, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112278;
UPDATE `creature` SET `position_x` = 6451.186, `position_y` = -2258.44, `position_z` = 290.00903, `orientation` = 4.3765736, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112279;
UPDATE `creature` SET `position_x` = 6411.828, `position_y` = -2397.8762, `position_z` = 294.5934, `orientation` = 1.7352911, `wander_distance` = 10, `VerifiedBuild` = 71586, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112280;
UPDATE `creature` SET `position_x` = 6426.699, `position_y` = -2377.7344, `position_z` = 294.94803, `orientation` = 0.4859341, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112281;
UPDATE `creature` SET `position_x` = 6364.596, `position_y` = -2325.0525, `position_z` = 291.08383, `orientation` = 1.7613007, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112282;
UPDATE `creature` SET `position_x` = 6399.1587, `position_y` = -2375.2402, `position_z` = 295.12955, `orientation` = 5.6993842, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112283;
UPDATE `creature` SET `position_x` = 6372.4087, `position_y` = -2346.0845, `position_z` = 294.0411, `orientation` = 0.9431617, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112284;
UPDATE `creature` SET `position_x` = 6414.5923, `position_y` = -2384.1523, `position_z` = 294.55704, `orientation` = 1.9311882, `wander_distance` = 10, `VerifiedBuild` = 71586, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112285;
UPDATE `creature` SET `position_x` = 6408.213, `position_y` = -2353.9583, `position_z` = 295.25067, `orientation` = 2.7606649, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112286;
UPDATE `creature` SET `position_x` = 6341.7036, `position_y` = -2329.9739, `position_z` = 289.90988, `orientation` = 0.0974683, `wander_distance` = 10, `VerifiedBuild` = 71586, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112287;
UPDATE `creature` SET `position_x` = 6474.5737, `position_y` = -2318.412, `position_z` = 295.4496, `orientation` = 3.8474641, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112288;
UPDATE `creature` SET `position_x` = 6499.05, `position_y` = -2237.8254, `position_z` = 294.81113, `orientation` = 4.8486209, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 1 WHERE `id` = 28844 AND `guid` = 112289;
UPDATE `creature` SET `position_x` = 6456.324, `position_y` = -2280.1108, `position_z` = 292.057, `orientation` = 4.4403963, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112290;
UPDATE `creature` SET `position_x` = 6507.866, `position_y` = -2267.873, `position_z` = 294.59802, `orientation` = 2.0835769, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112291;
UPDATE `creature` SET `position_x` = 6492.579, `position_y` = -2251.376, `position_z` = 293.25674, `orientation` = 0.135132, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112292;
UPDATE `creature` SET `position_x` = 6490.7764, `position_y` = -2290.4412, `position_z` = 295.6304, `orientation` = 5.9737802, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112293;
UPDATE `creature` SET `position_x` = 6503.181, `position_y` = -2253.6306, `position_z` = 293.97012, `orientation` = 5.5830426, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112294;
UPDATE `creature` SET `position_x` = 6466.1147, `position_y` = -2333.7446, `position_z` = 293.94955, `orientation` = 2.6735783, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112296;
UPDATE `creature` SET `position_x` = 6469.074, `position_y` = -2306.749, `position_z` = 295.35144, `orientation` = 3.3261611, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112298;
UPDATE `creature` SET `position_x` = 6487.136, `position_y` = -2278.4954, `position_z` = 294.11047, `orientation` = 5.4258528, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112300;
UPDATE `creature` SET `position_x` = 6444.233, `position_y` = -2316.5645, `position_z` = 293.76453, `orientation` = 4.714313, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112301;
UPDATE `creature` SET `position_x` = 6449.649, `position_y` = -2333.1665, `position_z` = 293.46323, `orientation` = 0.7110893, `wander_distance` = 10, `VerifiedBuild` = 71317, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112302;
UPDATE `creature` SET `position_x` = 6367.22, `position_y` = -2415.5493, `position_z` = 292.67575, `orientation` = 4.0436716, `wander_distance` = 10, `VerifiedBuild` = 71586, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112305;
UPDATE `creature` SET `position_x` = 6361.657, `position_y` = -2396.0405, `position_z` = 294.5882, `orientation` = 5.7730293, `wander_distance` = 10, `VerifiedBuild` = 71586, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112306;
UPDATE `creature` SET `position_x` = 6347.841, `position_y` = -2241.2305, `position_z` = 271.87955, `orientation` = 1.3414377, `wander_distance` = 10, `VerifiedBuild` = 71586, `CreateObject` = 2 WHERE `id` = 28844 AND `guid` = 112311;

-- Missing spawns
DELETE FROM `creature` WHERE `id` = 28844 AND `guid` IN (112210, 112218, 112221, 112225, 112226, 112227, 112228, 112295, 112297, 112299, 112303, 112304);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(112210, 28844, 571, 0, 0, 1, 1, 1, 6381.8525, -2217.111, 274.62784, 2.0728698, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71317, 2, NULL),
(112218, 28844, 571, 0, 0, 1, 1, 1, 6358.552, -2254.144, 280.5334, 5.7395859, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71317, 2, NULL),
(112221, 28844, 571, 0, 0, 1, 1, 1, 6437.462, -2413.1816, 298.23865, 5.9592738, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71317, 1, NULL),
(112225, 28844, 571, 0, 0, 1, 1, 1, 6411.408, -2410.6497, 295.51334, 5.4671593, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71586, 2, NULL),
(112226, 28844, 571, 0, 0, 1, 1, 1, 6436.683, -2407.4768, 297.54898, 0.188661, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71586, 2, NULL),
(112227, 28844, 571, 0, 0, 1, 1, 1, 6419.315, -2420.935, 296.72748, 5.9680195, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71586, 2, NULL),
(112228, 28844, 571, 0, 0, 1, 1, 1, 6428.4805, -2399.111, 295.83844, 0.9545851, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71586, 2, NULL),
(112295, 28844, 571, 0, 0, 1, 1, 1, 6410.239, -2275.1628, 287.6765, 3.6469545, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71317, 2, NULL),
(112297, 28844, 571, 0, 0, 1, 1, 1, 6418.0884, -2268.8303, 287.7529, 1.0749397, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71317, 2, NULL),
(112299, 28844, 571, 0, 0, 1, 1, 1, 6432.412, -2301.0657, 293.36414, 3.5282674, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71317, 2, NULL),
(112303, 28844, 571, 0, 0, 1, 1, 1, 6445.9688, -2293.8723, 293.16092, 3.6881866, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71317, 2, NULL),
(112304, 28844, 571, 0, 0, 1, 1, 1, 6418.794, -2287.2986, 290.23248, 0.7626278, 300, 10, 0, 10635, 0, 1, 0, 0, 0, '', 71317, 2, NULL);

-- Burst at the Seams (52510) skips the permanently dead ones
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceGroup` = 2 AND `SourceEntry` = 52510 AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 1 AND `ConditionTarget` = 0 AND `ConditionValue1` = 29266 AND `ConditionValue2` = 0 AND `ConditionValue3` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 2, 52510, 0, 0, 1, 0, 29266, 0, 0, 1, 0, 0, '', 'Spell Burst at the Seams does not target units with Permanent Feign Death');
