-- Warsong Farms, Borean Tundra. Spawns, paths and timers from sniffs (builds 45772 to 70961)

-- Kodos, Necrolords, caged Prisoners and Infested Prisoners: existing spawns are on their sniffed points
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=25596 AND `guid`=120128; -- Infected Kodo Beast
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25596 AND `guid` IN (120125, 120126, 120127, 120129, 120130, 120133, 120135, 120173, 120182, 120251, 120253); -- Infected Kodo Beast
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25596 AND `guid` IN (120134, 120171, 120172, 120178, 120179, 120180, 120238, 120244, 120254, 120255); -- Infected Kodo Beast
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25609 AND `guid`=97281; -- En'kilah Necrolord
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25609 AND `guid` IN (97270, 97271, 97272, 97277, 97298); -- En'kilah Necrolord
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25609 AND `guid` IN (97288, 97289, 97290, 97291, 97292, 97294, 97296, 97299, 97304, 97306, 97308, 97309, 97312); -- En'kilah Necrolord
UPDATE `creature` SET `spawntimesecs`=120, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=25610 AND `guid`=97416; -- Scourge Prisoner
UPDATE `creature` SET `spawntimesecs`=120, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25610 AND `guid` IN (97399, 97412, 97420, 97425); -- Scourge Prisoner
UPDATE `creature` SET `spawntimesecs`=120, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25610 AND `guid` IN (97397, 97400, 97409, 97410, 97411, 97413, 97414, 97415, 97421, 97422, 97423, 97424, 97426, 97427); -- Scourge Prisoner
UPDATE `creature` SET `spawntimesecs`=25, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25624 AND `guid` IN (1975411, 1975412, 1975413, 1975414, 1975415, 1975416, 1975417, 1975418, 1975419, 1975420, 1975421, 1975422, 1975423, 1975424, 1975425, 1975426, 1975427, 1975428, 1975429, 1975430, 1975431, 1975432, 1975433, 1975434, 1975435, 1975436, 1975437, 1975438, 1975439, 1975440); -- Infested Prisoner
UPDATE `creature` SET `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25609 AND `guid`=97311; -- En'kilah Necrolord (walks around the bodies)

-- Unliving Swine: 46 homes (was 44 spawns), each wanders 10 yd around its own
UPDATE `creature` SET `position_x`=3016.0925, `position_y`=6582.6543, `position_z`=58.752083, `orientation`=3.9793506, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95432; -- Unliving Swine
UPDATE `creature` SET `position_x`=2784.65, `position_y`=6468.018, `position_z`=72.113976, `orientation`=0.2443461, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95439; -- Unliving Swine
UPDATE `creature` SET `position_x`=3084.3457, `position_y`=6251.385, `position_z`=97.83513, `orientation`=0.388483, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95440; -- Unliving Swine
UPDATE `creature` SET `position_x`=2786.6143, `position_y`=6515.2144, `position_z`=57.375385, `orientation`=2.8099802, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95448; -- Unliving Swine
UPDATE `creature` SET `position_x`=2849.0735, `position_y`=6516.563, `position_z`=68.96895, `orientation`=1.2566371, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95449; -- Unliving Swine
UPDATE `creature` SET `position_x`=2848.9229, `position_y`=6614.943, `position_z`=49.63294, `orientation`=5.3592114, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95450; -- Unliving Swine
UPDATE `creature` SET `position_x`=3111.5273, `position_y`=6315.526, `position_z`=91.91048, `orientation`=1.43117, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95451; -- Unliving Swine
UPDATE `creature` SET `position_x`=2951.6416, `position_y`=6350.272, `position_z`=103.1693, `orientation`=2.146755, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95452; -- Unliving Swine
UPDATE `creature` SET `position_x`=3021.7354, `position_y`=6280.046, `position_z`=99.29051, `orientation`=3.98117, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95453; -- Unliving Swine
UPDATE `creature` SET `position_x`=3080.4067, `position_y`=6351.152, `position_z`=93.38506, `orientation`=0.47369102, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95455; -- Unliving Swine
UPDATE `creature` SET `position_x`=2980.6167, `position_y`=6547.9663, `position_z`=68.44979, `orientation`=5.096361, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95456; -- Unliving Swine
UPDATE `creature` SET `position_x`=2850.4458, `position_y`=6481.7974, `position_z`=79.21593, `orientation`=2.2514746, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95459; -- Unliving Swine
UPDATE `creature` SET `position_x`=3013.032, `position_y`=6416.5063, `position_z`=89.275696, `orientation`=3.0635538, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95465; -- Unliving Swine
UPDATE `creature` SET `position_x`=2981.9207, `position_y`=6382.954, `position_z`=96.97292, `orientation`=5.3871937, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45942, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95466; -- Unliving Swine
UPDATE `creature` SET `position_x`=3142.1057, `position_y`=6362.143, `position_z`=87.83041, `orientation`=1.6284622, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95467; -- Unliving Swine
UPDATE `creature` SET `position_x`=2784.8293, `position_y`=6614.939, `position_z`=48.152412, `orientation`=4.2845497, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95468; -- Unliving Swine
UPDATE `creature` SET `position_x`=2912.9812, `position_y`=6596.669, `position_z`=49.227734, `orientation`=3.8940005, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45942, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95503; -- Unliving Swine
UPDATE `creature` SET `position_x`=2967.626, `position_y`=6614.0137, `position_z`=51.80622, `orientation`=2.2739136, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45942, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95506; -- Unliving Swine
UPDATE `creature` SET `position_x`=2947.8425, `position_y`=6584.491, `position_z`=54.73043, `orientation`=3.4040654, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=49936, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95507; -- Unliving Swine
UPDATE `creature` SET `position_x`=3017.0417, `position_y`=6351.4614, `position_z`=97.42122, `orientation`=3.3183017, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=53788, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95511; -- Unliving Swine
UPDATE `creature` SET `position_x`=3080.3655, `position_y`=6413.3384, `position_z`=86.903305, `orientation`=3.479662, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95512; -- Unliving Swine
UPDATE `creature` SET `position_x`=3050.163, `position_y`=6478.4517, `position_z`=82.752945, `orientation`=4.5902157, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95513; -- Unliving Swine
UPDATE `creature` SET `position_x`=3017.2766, `position_y`=6512.2524, `position_z`=78.921684, `orientation`=3.2463124, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45942, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95516; -- Unliving Swine
UPDATE `creature` SET `position_x`=3074.0615, `position_y`=6551.214, `position_z`=79.586464, `orientation`=3.455752, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95517; -- Unliving Swine
UPDATE `creature` SET `position_x`=3049.1094, `position_y`=6547.6587, `position_z`=72.60646, `orientation`=3.8955224, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=48120, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95520; -- Unliving Swine
UPDATE `creature` SET `position_x`=2899.804, `position_y`=6444.0337, `position_z`=81.5586, `orientation`=0.13962634, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=49936, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95521; -- Unliving Swine
UPDATE `creature` SET `position_x`=3086.5205, `position_y`=6448.449, `position_z`=86.66961, `orientation`=0.060591105, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95529; -- Unliving Swine
UPDATE `creature` SET `position_x`=2985.6404, `position_y`=6318.9795, `position_z`=108.08232, `orientation`=0.6042481, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=53788, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95549; -- Unliving Swine
UPDATE `creature` SET `position_x`=2950.707, `position_y`=6416.261, `position_z`=90.123146, `orientation`=0.2443461, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45942, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95550; -- Unliving Swine
UPDATE `creature` SET `position_x`=2851.8962, `position_y`=6456.295, `position_z`=79.21593, `orientation`=5.375614, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95552; -- Unliving Swine
UPDATE `creature` SET `position_x`=2916.635, `position_y`=6516.3154, `position_z`=78.94785, `orientation`=1.9722221, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95558; -- Unliving Swine
UPDATE `creature` SET `position_x`=2883.4106, `position_y`=6514.8257, `position_z`=78.42185, `orientation`=0.29670596, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95578; -- Unliving Swine
UPDATE `creature` SET `position_x`=2785.9497, `position_y`=6590.9277, `position_z`=49.106094, `orientation`=5.585524, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45942, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95580; -- Unliving Swine
UPDATE `creature` SET `position_x`=2951.8096, `position_y`=6485.1855, `position_z`=78.04246, `orientation`=6.195178, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95581; -- Unliving Swine
UPDATE `creature` SET `position_x`=2850.9104, `position_y`=6550.914, `position_z`=62.48628, `orientation`=5.8119464, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95583; -- Unliving Swine
UPDATE `creature` SET `position_x`=2817.5298, `position_y`=6585.5703, `position_z`=49.123917, `orientation`=3.2433014, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=53788, `CreateObject`=1 WHERE `id`=25600 AND `guid`=95584; -- Unliving Swine
UPDATE `creature` SET `position_x`=2800.0579, `position_y`=6549.7573, `position_z`=51.794285, `orientation`=5.358161, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95585; -- Unliving Swine
UPDATE `creature` SET `position_x`=2914.834, `position_y`=6545.6904, `position_z`=66.63989, `orientation`=2.565634, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45942, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95586; -- Unliving Swine
UPDATE `creature` SET `position_x`=2986.8499, `position_y`=6488.8496, `position_z`=77.301125, `orientation`=0.94247776, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95594; -- Unliving Swine
UPDATE `creature` SET `position_x`=2982.464, `position_y`=6452.5874, `position_z`=82.73184, `orientation`=3.5255651, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95595; -- Unliving Swine
UPDATE `creature` SET `position_x`=2883.112, `position_y`=6581.56, `position_z`=57.531155, `orientation`=1.3439035, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95596; -- Unliving Swine
UPDATE `creature` SET `position_x`=3114.487, `position_y`=6383.438, `position_z`=86.52696, `orientation`=5.8114915, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95597; -- Unliving Swine
UPDATE `creature` SET `position_x`=3051.236, `position_y`=6384.9, `position_z`=93.4509, `orientation`=5.550473, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95598; -- Unliving Swine
UPDATE `creature` SET `position_x`=3048.4463, `position_y`=6322.212, `position_z`=98.2694, `orientation`=6.143559, `spawntimesecs`=300, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25600 AND `guid`=95610; -- Unliving Swine

-- Warsong Aberration: 10 routes with one walker each (was 7 spawns)
UPDATE `creature` SET `position_x`=2866.0203, `position_y`=6441.2397, `position_z`=83.54774, `orientation`=3.5946555, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=49936, `CreateObject`=2 WHERE `id`=25611 AND `guid`=97487; -- Warsong Aberration
UPDATE `creature` SET `position_x`=2820.5579, `position_y`=6618.0044, `position_z`=47.84408, `orientation`=5.349742, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54737, `CreateObject`=2 WHERE `id`=25611 AND `guid`=57031; -- Warsong Aberration
UPDATE `creature` SET `position_x`=2997.8042, `position_y`=6436.118, `position_z`=86.022026, `orientation`=1.9498061, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=45942, `CreateObject`=2 WHERE `id`=25611 AND `guid`=57032; -- Warsong Aberration
UPDATE `creature` SET `position_x`=3069.5947, `position_y`=6391.3457, `position_z`=89.57981, `orientation`=5.215104, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=25611 AND `guid`=97459; -- Warsong Aberration
UPDATE `creature` SET `position_x`=3151.904, `position_y`=6402.8896, `position_z`=85.34798, `orientation`=0.4054366, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54737, `CreateObject`=2 WHERE `id`=25611 AND `guid`=97472; -- Warsong Aberration
UPDATE `creature` SET `position_x`=2993.436, `position_y`=6508.5366, `position_z`=76.59674, `orientation`=0.28652012, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=45942, `CreateObject`=2 WHERE `id`=25611 AND `guid`=97486; -- Warsong Aberration
UPDATE `creature` SET `position_x`=2736.5488, `position_y`=6540.134, `position_z`=50.41355, `orientation`=1.6917845, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=25611 AND `guid`=97489; -- Warsong Aberration

-- Outpost NPCs, quest credit triggers, Varidus and Getry
UPDATE `creature` SET `position_x`=2874.5793, `position_y`=6375.62, `position_z`=94.9633, `orientation`=3.10723, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25437 AND `guid`=104236; -- Shadowstalker Ickoris
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25438 AND `guid`=104356; -- Shadowstalker Canarius
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25607 AND `guid`=42652; -- Farmer Torp
UPDATE `creature` SET `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25669 AND `guid`=102334; -- Warsong Grainery Credit
UPDATE `creature` SET `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25671 AND `guid`=102422; -- Torp's Farm Credit
UPDATE `creature` SET `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25672 AND `guid`=102490; -- Warsong Slaughterhouse Credit
UPDATE `creature` SET `position_x`=3136.1638, `position_y`=6529.777, `position_z`=80.12328, `orientation`=4.3525887, `spawntimesecs`=60, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25618 AND `guid`=131324; -- Varidus the Flenser
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25729 AND `guid`=202772; -- Shadowstalker Getry

-- New spawns
DELETE FROM `creature` WHERE `id`=25596 AND `guid` IN (138525, 138526, 138527, 138528, 138529, 138530, 138531, 138532, 138533);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(138525, 25596, 571, 0, 0, 1, 1, 0, 2827.4883, 6435.4463, 85.080696, 3.7524579, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infected Kodo Beast
(138526, 25596, 571, 0, 0, 1, 1, 0, 2892.1052, 6444.3853, 81.931, 5.5676003, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infected Kodo Beast
(138527, 25596, 571, 0, 0, 1, 1, 0, 2979.5872, 6353.2456, 98.38389, 2.86234, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infected Kodo Beast
(138528, 25596, 571, 0, 0, 1, 1, 0, 2981.957, 6439.235, 85.2323, 0.05235988, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infected Kodo Beast
(138529, 25596, 571, 0, 0, 1, 1, 0, 2995.8215, 6415.1157, 89.19124, 4.415683, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infected Kodo Beast
(138530, 25596, 571, 0, 0, 1, 1, 0, 3021.8967, 6385.1753, 94.68274, 6.0039325, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infected Kodo Beast
(138531, 25596, 571, 0, 0, 1, 1, 0, 3143.5247, 6454.515, 83.84195, 4.3284163, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Infected Kodo Beast
(138532, 25596, 571, 0, 0, 1, 1, 0, 3146.1296, 6526.1123, 81.11098, 0.13962634, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Infected Kodo Beast
(138533, 25596, 571, 0, 0, 1, 1, 0, 3157.2373, 6423.737, 86.559265, 1.9722221, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL); -- Infected Kodo Beast
DELETE FROM `creature` WHERE `id`=25600 AND `guid` IN (138553, 138554);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(138553, 25600, 571, 0, 0, 1, 1, 0, 3147.2246, 6417.126, 86.54225, 3.1464756, 300, 10, 0, 1, 0, 1, 0, 0, 0, '', 50664, 1, NULL), -- Unliving Swine
(138554, 25600, 571, 0, 0, 1, 1, 0, 3159.358, 6475.981, 82.43882, 0.963281, 300, 10, 0, 1, 0, 1, 0, 0, 0, '', 45772, 1, NULL); -- Unliving Swine
DELETE FROM `creature` WHERE `id`=25609 AND `guid`=138534;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(138534, 25609, 571, 0, 0, 1, 1, 1, 3122.198, 6442.486, 84.7479, 3.6302848, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL); -- En'kilah Necrolord
DELETE FROM `creature` WHERE `id`=25610 AND `guid` IN (138535, 138548, 138549, 138550, 138551, 138552);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(138535, 25610, 571, 0, 0, 1, 1, 0, 3119.3489, 6440.627, 84.826866, 0.47123888, 120, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Scourge Prisoner
(138548, 25610, 571, 0, 0, 1, 1, 0, 3077.694, 6305.4966, 94.37986, 1.6755161, 30, 0, 0, 1, 0, 0, 0, 33555200, 0, '', 54261, 1, NULL), -- Scourge Prisoner (dead)
(138549, 25610, 571, 0, 0, 1, 1, 0, 3074.5178, 6302.187, 94.54217, 0.08726646, 30, 0, 0, 1, 0, 0, 0, 33555200, 0, '', 54261, 1, NULL), -- Scourge Prisoner (dead)
(138550, 25610, 571, 0, 0, 1, 1, 0, 3070.5698, 6302.4624, 94.70068, 2.042035, 30, 0, 0, 1, 0, 0, 0, 33555200, 0, '', 54261, 1, NULL), -- Scourge Prisoner (dead)
(138551, 25610, 571, 0, 0, 1, 1, 0, 3074.5068, 6306.154, 94.458725, 1.5184364, 30, 0, 0, 1, 0, 0, 0, 33555200, 0, '', 54261, 1, NULL), -- Scourge Prisoner (dead)
(138552, 25610, 571, 0, 0, 1, 1, 0, 3071.7427, 6298.868, 94.89539, 3.6826446, 30, 0, 0, 1, 0, 0, 0, 33555200, 0, '', 54261, 1, NULL); -- Scourge Prisoner (dead)
DELETE FROM `creature` WHERE `id`=25611 AND `guid` IN (138555, 138556, 138557);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(138555, 25611, 571, 0, 0, 1, 1, 0, 2994.353, 6585.2266, 60.531452, 4.363323, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 45772, 2, NULL), -- Warsong Aberration
(138556, 25611, 571, 0, 0, 1, 1, 0, 2845.2378, 6574.1562, 53.886116, 0.6339154, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 54737, 2, NULL), -- Warsong Aberration
(138557, 25611, 571, 0, 0, 1, 1, 0, 2979.2703, 6484.3154, 76.56286, 0.89455646, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 45942, 2, NULL); -- Warsong Aberration
DELETE FROM `creature` WHERE `id`=25624 AND `guid` IN (138536, 138537, 138538, 138539, 138540, 138541, 138542, 138543, 138544, 138545, 138546, 138547);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(138536, 25624, 571, 0, 0, 1, 1, 0, 3087.6033, 6536.683, 81.36699, 4.1887903, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infested Prisoner
(138537, 25624, 571, 0, 0, 1, 1, 0, 3089.2004, 6526.2256, 81.77282, 1.9024088, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infested Prisoner
(138538, 25624, 571, 0, 0, 1, 1, 0, 3090.3904, 6541.8745, 81.064445, 3.054326, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infested Prisoner
(138539, 25624, 571, 0, 0, 1, 1, 0, 3091.309, 6532.723, 81.414764, 4.502949, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infested Prisoner
(138540, 25624, 571, 0, 0, 1, 1, 0, 3092.1362, 6516.0386, 82.06012, 5.1836276, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infested Prisoner
(138541, 25624, 571, 0, 0, 1, 1, 0, 3093.038, 6547.074, 80.75952, 5.899213, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infested Prisoner
(138542, 25624, 571, 0, 0, 1, 1, 0, 3093.2449, 6538.7427, 81.06524, 3.455752, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infested Prisoner
(138543, 25624, 571, 0, 0, 1, 1, 0, 3093.876, 6522.219, 81.79565, 0.017453292, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infested Prisoner
(138544, 25624, 571, 0, 0, 1, 1, 0, 3095.7556, 6528.2974, 81.4939, 4.4331365, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infested Prisoner
(138545, 25624, 571, 0, 0, 1, 1, 0, 3096.1167, 6544.481, 80.7102, 1.6057029, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infested Prisoner
(138546, 25624, 571, 0, 0, 1, 1, 0, 3096.4622, 6535.528, 81.13345, 4.9218283, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Infested Prisoner
(138547, 25624, 571, 0, 0, 1, 1, 0, 3099.2996, 6541.3667, 80.77256, 4.7996554, 25, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL); -- Infested Prisoner

DELETE FROM `creature_addon` WHERE `guid` IN (57031, 57032, 97311, 97459, 97472, 97486, 97487, 97489, 104236, 131324, 138534, 138548, 138549, 138550, 138551, 138552, 138555, 138556, 138557);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(57031, 570310, 0, 0, 1, 0, 0, NULL),
(57032, 570320, 0, 0, 1, 0, 0, NULL),
(97311, 973110, 0, 0, 1, 0, 0, NULL),
(97459, 974590, 0, 0, 1, 0, 0, NULL),
(97472, 974720, 0, 0, 1, 0, 0, NULL),
(97486, 974860, 0, 0, 1, 0, 0, NULL),
(97487, 974870, 0, 0, 1, 0, 0, NULL),
(97489, 974890, 0, 0, 1, 0, 0, NULL),
(104236, 1042360, 0, 0, 1, 0, 0, NULL),
(131324, 1313240, 0, 0, 1, 0, 0, '45908'),
(138534, 0, 0, 0, 1, 69, 0, NULL),
(138548, 0, 0, 0, 1, 0, 0, '45801'),
(138549, 0, 0, 0, 1, 0, 0, '45801'),
(138550, 0, 0, 0, 1, 0, 0, '45801'),
(138551, 0, 0, 0, 1, 0, 0, '45801'),
(138552, 0, 0, 0, 1, 0, 0, '45801'),
(138555, 1385550, 0, 0, 1, 0, 0, NULL),
(138556, 1385560, 0, 0, 1, 0, 0, NULL),
(138557, 1385570, 0, 0, 1, 0, 0, NULL);

-- Scourge Cages: the missing one, and stamps for the rest
DELETE FROM `gameobject` WHERE `id`=187861 AND `guid`=60596;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `VerifiedBuild`, `Comment`) VALUES
(60596, 187861, 571, 0, 0, 1, 1, 3119.3315, 6440.6616, 84.74261, 0.4712385, 0, 0, 0.23344517, 0.97236997, 300, 100, 1, '', 54261, NULL); -- Scourge Cage
UPDATE `gameobject` SET `VerifiedBuild`=52237 WHERE `id` IN (187865) AND `guid` IN (60641); -- Scourge Cage
UPDATE `gameobject` SET `VerifiedBuild`=54261 WHERE `id` IN (187854, 187855, 187856, 187857, 187858, 187859, 187860, 187862, 187863, 187864, 187866, 187867, 187868, 187870, 187871, 187872, 187873, 187874) AND `guid` IN (60489, 60510, 60522, 60546, 60555, 60567, 60581, 60606, 60618, 60632, 60679, 60717, 60777, 60866, 60872, 60954, 60968, 60972); -- Scourge Cage

-- Paths: Necrolord, Aberrations, Ickoris, Varidus (+1: quest spot), Getry (down, +1: up), raised
-- Aberrations leaving, Bane, Saurfang (in, +10: out)
DELETE FROM `waypoint_data` WHERE `id` IN (570310, 570320, 973110, 974590, 974720, 974860, 974870, 974890, 1042360, 1313240, 1313241, 1385550, 1385560, 1385570, 2027720, 2027721, 2562500, 2565500, 2573000, 2573010);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(570310, 1, 2828.2205, 6607.6675, 49.679058, NULL, 0, 0, 0, 0, 0, 100, 0),
(570310, 2, 2831.1753, 6594.2964, 50.461693, NULL, 0, 0, 0, 0, 0, 100, 0),
(570310, 3, 2824.0813, 6580.772, 51.08889, NULL, 0, 0, 0, 0, 0, 100, 0),
(570310, 4, 2810.4373, 6576.0034, 49.650787, NULL, 0, 0, 0, 0, 0, 100, 0),
(570310, 5, 2796.167, 6573.2954, 48.981094, NULL, 0, 0, 0, 0, 0, 100, 0),
(570310, 6, 2790.131, 6579.9775, 48.981094, NULL, 0, 0, 0, 0, 0, 100, 0),
(570310, 7, 2793.1892, 6598.3657, 48.981094, NULL, 0, 0, 0, 0, 0, 100, 0),
(570310, 8, 2787.6245, 6606.1313, 49.220337, NULL, 0, 0, 0, 0, 0, 100, 0),
(570310, 9, 2798.446, 6622.0938, 47.193676, NULL, 0, 0, 0, 0, 0, 100, 0),
(570310, 10, 2815.9172, 6623.8364, 46.241974, NULL, 0, 0, 0, 0, 0, 100, 0),
(570310, 11, 2824.627, 6618.467, 48.20968, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 1, 2996.3694, 6439.7183, 85.77909, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 2, 2987.1582, 6447.4062, 84.59343, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 3, 2971.4797, 6447.0913, 81.88179, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 4, 2955.5715, 6439.3164, 82.28799, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 5, 2940.3718, 6424.019, 85.778946, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 6, 2936.9275, 6405.78, 89.44563, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 7, 2949.6458, 6393.601, 92.84079, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 8, 2964.8591, 6381.409, 97.61354, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 9, 2989.5154, 6373.558, 97.71657, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 10, 3002.7188, 6377.7627, 96.623566, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 11, 3012.9705, 6390.5625, 93.99125, NULL, 0, 0, 0, 0, 0, 100, 0),
(570320, 12, 3007.4736, 6415.2046, 89.39819, NULL, 0, 0, 0, 0, 0, 100, 0),
(973110, 1, 3070.7302, 6293.934, 95.17673, NULL, 0, 0, 0, 0, 0, 100, 0),
(973110, 2, 3079.174, 6298.6216, 94.628426, NULL, 0, 0, 0, 0, 0, 100, 0),
(973110, 3, 3082.8398, 6304.865, 94.57974, NULL, 0, 0, 0, 0, 0, 100, 0),
(973110, 4, 3079.174, 6298.6216, 94.628426, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 1, 3071.6042, 6387.691, 89.74147, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 2, 3082.2043, 6376.7334, 89.423004, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 3, 3097.6125, 6361.001, 89.940704, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 4, 3111.0645, 6355.8965, 87.97337, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 5, 3127.0793, 6361.1016, 87.25879, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 6, 3140.3428, 6371.1304, 86.549904, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 7, 3150.7708, 6384.1973, 85.36269, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 8, 3154.8484, 6404.276, 85.68709, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 9, 3148.4246, 6418.331, 86.927826, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 10, 3140.0059, 6428.324, 86.72478, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 11, 3125.2124, 6448.524, 84.641624, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 12, 3114.9353, 6455.5913, 84.24028, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 13, 3096.997, 6452.684, 86.17572, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 14, 3092.3743, 6429.1387, 86.04636, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 15, 3090.8806, 6416.7285, 86.4216, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 16, 3080.7756, 6419.928, 86.64827, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 17, 3066.8894, 6416.858, 87.220955, NULL, 0, 0, 0, 0, 0, 100, 0),
(974590, 18, 3066.4944, 6400.239, 89.06284, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 1, 3154.2537, 6403.8994, 85.56976, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 2, 3151.4639, 6377.2085, 86.33913, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 3, 3144.9817, 6365.4253, 87.74788, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 4, 3131.8394, 6350.851, 89.97807, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 5, 3134.9333, 6326.5234, 93.02344, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 6, 3136.5713, 6308.3325, 93.6384, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 7, 3125.4856, 6295.198, 94.19148, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 8, 3136.5713, 6308.3325, 93.6384, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 9, 3134.9333, 6326.5234, 93.02344, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 10, 3131.8394, 6350.851, 89.97807, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 11, 3144.9817, 6365.4253, 87.74788, NULL, 0, 0, 0, 0, 0, 100, 0),
(974720, 12, 3151.4639, 6377.2085, 86.33913, NULL, 0, 0, 0, 0, 0, 100, 0),
(974860, 1, 3001.5166, 6510.9185, 77.0088, NULL, 0, 0, 0, 0, 0, 100, 0),
(974860, 2, 3011.6628, 6516.3574, 77.38203, NULL, 0, 0, 0, 0, 0, 100, 0),
(974860, 3, 3017.484, 6527.257, 75.91698, NULL, 0, 0, 0, 0, 0, 100, 0),
(974860, 4, 3019.1724, 6543.3438, 72.24834, NULL, 0, 0, 0, 0, 0, 100, 0),
(974860, 5, 3012.884, 6555.7075, 68.78906, NULL, 0, 0, 0, 0, 0, 100, 0),
(974860, 6, 3000.3176, 6558.426, 68.20805, NULL, 0, 0, 0, 0, 0, 100, 0),
(974860, 7, 2989.7734, 6552.1113, 68.300705, NULL, 0, 0, 0, 0, 0, 100, 0),
(974860, 8, 2988.7434, 6539.6826, 71.46533, NULL, 0, 0, 0, 0, 0, 100, 0),
(974860, 9, 2971.8503, 6538.9272, 70.70297, NULL, 0, 0, 0, 0, 0, 100, 0),
(974860, 10, 2963.7578, 6522.5996, 73.145134, NULL, 0, 0, 0, 0, 0, 100, 0),
(974860, 11, 2986.047, 6512.9067, 75.24826, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 1, 2863.1736, 6439.854, 83.791595, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 2, 2848.9683, 6437.575, 83.69553, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 3, 2834.6077, 6443.772, 81.33332, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 4, 2828.9316, 6454.5415, 79.644875, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 5, 2828.173, 6467.7124, 78.49799, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 6, 2830.4238, 6479.771, 77.88325, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 7, 2834.6365, 6490.322, 77.90136, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 8, 2842.7527, 6498.431, 78.166565, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 9, 2854.0713, 6499.9453, 76.69207, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 10, 2863.978, 6493.317, 79.069084, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 11, 2867.1868, 6478.2144, 79.13259, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 12, 2867.2258, 6461.0024, 79.13259, NULL, 0, 0, 0, 0, 0, 100, 0),
(974870, 13, 2867.9192, 6443.6665, 82.57538, NULL, 0, 0, 0, 0, 0, 100, 0),
(974890, 1, 2736.5488, 6540.134, 50.41355, NULL, 0, 0, 0, 0, 0, 100, 0),
(974890, 2, 2734.9878, 6552.973, 49.89929, NULL, 0, 0, 0, 0, 0, 100, 0),
(974890, 3, 2737.7053, 6573.4795, 48.835403, NULL, 0, 0, 0, 0, 0, 100, 0),
(974890, 4, 2749.3984, 6588.42, 49.0205, NULL, 0, 0, 0, 0, 0, 100, 0),
(974890, 5, 2764.2715, 6590.5405, 48.980186, NULL, 0, 0, 0, 0, 0, 100, 0),
(974890, 6, 2783.1094, 6578.9175, 48.981094, NULL, 0, 0, 0, 0, 0, 100, 0),
(974890, 7, 2789.635, 6560.767, 49.651733, NULL, 0, 0, 0, 0, 0, 100, 0),
(974890, 8, 2790.3665, 6540.4814, 51.811832, NULL, 0, 0, 0, 0, 0, 100, 0),
(974890, 9, 2778.7957, 6521.76, 52.995247, NULL, 0, 0, 0, 0, 0, 100, 0),
(974890, 10, 2758.2258, 6514.2793, 52.708664, NULL, 0, 0, 0, 0, 0, 100, 0),
(974890, 11, 2743.422, 6524.5947, 52.0773, NULL, 0, 0, 0, 0, 0, 100, 0),
(1042360, 1, 2885.7637, 6375.2363, 96.054276, NULL, 0, 0, 0, 0, 0, 100, 0),
(1042360, 2, 2874.5793, 6375.62, 94.9633, NULL, 0, 0, 0, 0, 0, 100, 0),
(1313240, 1, 3106.752, 6549.6494, 80.09918, NULL, 0, 0, 0, 0, 0, 100, 0),
(1313240, 2, 3134.679, 6525.8296, 79.95394, NULL, 0, 0, 0, 0, 0, 100, 0),
(1313241, 1, 3129.6694, 6536.2495, 80.15883, NULL, 0, 0, 0, 0, 0, 100, 0),
(1313241, 2, 3119.973, 6539.042, 80.11712, 4.0317106, 0, 1, 0, 0, 0, 100, 0),
(1385550, 1, 2989.0647, 6578.5454, 61.772835, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385550, 2, 2981.0657, 6570.0796, 63.09671, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385550, 3, 2969.9805, 6559.5156, 65.1397, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385550, 4, 2956.4111, 6549.495, 67.18764, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385550, 5, 2937.8162, 6551.282, 65.77217, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385550, 6, 2930.4702, 6568.003, 61.591812, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385550, 7, 2935.3926, 6589.3696, 52.270306, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385550, 8, 2945.955, 6597.921, 50.451572, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385550, 9, 2967.955, 6598.243, 56.277344, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385550, 10, 2983.4358, 6596.456, 57.763485, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385550, 11, 2990.3276, 6591.222, 58.85222, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 1, 2846.0627, 6574.7627, 54.0547, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 2, 2866.593, 6569.542, 57.90798, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 3, 2882.814, 6563.149, 60.880497, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 4, 2903.6003, 6557.107, 64.184235, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 5, 2919.7327, 6550.6064, 65.58484, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 6, 2940.5837, 6533.8345, 69.2704, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 7, 2954.5347, 6523.195, 71.74969, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 8, 2979.639, 6498.4614, 75.643, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 9, 2954.5347, 6523.195, 71.74969, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 10, 2940.5837, 6533.8345, 69.2704, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 11, 2919.7327, 6550.6064, 65.58484, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 12, 2903.6003, 6557.107, 64.184235, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 13, 2882.814, 6563.149, 60.880497, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385560, 14, 2866.593, 6569.542, 57.90798, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385570, 1, 2980.1, 6485.3496, 76.48351, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385570, 2, 2961.716, 6471.399, 76.76469, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385570, 3, 2944.5325, 6459.475, 77.73358, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385570, 4, 2915.1775, 6445.044, 80.036835, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385570, 5, 2895.0603, 6438.106, 82.220055, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385570, 6, 2875.0305, 6434.7856, 83.76965, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385570, 7, 2895.0603, 6438.106, 82.220055, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385570, 8, 2915.1775, 6445.044, 80.036835, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385570, 9, 2944.5325, 6459.475, 77.73358, NULL, 0, 0, 0, 0, 0, 100, 0),
(1385570, 10, 2961.716, 6471.399, 76.76469, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 1, 3110.2231, 6583.3916, 93.25095, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 2, 3108.8037, 6586.4805, 91.63384, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 3, 3111.2615, 6590.859, 91.48422, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 4, 3115.573, 6594.912, 91.48422, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 5, 3122.2773, 6594.3574, 91.48422, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 6, 3124.9197, 6589.9995, 91.48422, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 7, 3125.1965, 6581.922, 88.88775, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 8, 3117.9668, 6582.8022, 86.28424, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 9, 3118.6194, 6589.587, 83.542114, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 10, 3127.2212, 6589.028, 79.92244, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 11, 3127.328, 6585.4165, 77.741066, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 12, 3127.3333, 6584.159, 77.796974, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 13, 3122.8691, 6578.715, 78.051, NULL, 0, 600, 0, 0, 0, 100, 0),
(2027720, 14, 3123.3088, 6560.647, 78.61833, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 15, 3123.8765, 6553.6934, 79.0656, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027720, 16, 3122.2085, 6549.245, 79.64079, NULL, 0, 0, 0, 0, 0, 100, 0),
(2027721, 1, 3118.3914, 6571.1177, 79.62498, NULL, 0, 0, 0, 1, 0, 100, 0),
(2027721, 2, 3127.3052, 6585.34, 77.741066, NULL, 0, 0, 0, 1, 0, 100, 0),
(2027721, 3, 3127.5632, 6589.9297, 79.81102, NULL, 0, 0, 0, 1, 0, 100, 0),
(2027721, 4, 3118.3582, 6582.522, 86.44909, NULL, 0, 0, 0, 1, 0, 100, 0),
(2027721, 5, 3124.4998, 6582.5337, 88.92819, NULL, 0, 0, 0, 1, 0, 100, 0),
(2027721, 6, 3120.1853, 6594.075, 91.48422, NULL, 0, 0, 0, 1, 0, 100, 0),
(2027721, 7, 3109.7886, 6588.4473, 91.48422, NULL, 0, 0, 0, 1, 0, 100, 0),
(2027721, 8, 3112.0806, 6579.0703, 95.96472, NULL, 0, 0, 0, 1, 0, 100, 0),
(2027721, 9, 3113.411, 6577.4434, 97.09201, NULL, 0, 0, 0, 1, 0, 100, 0),
(2027721, 10, 3113.4226, 6576.8125, 97.300514, 4.7309628, 0, 1, 0, 1, 0, 100, 0),
(2562500, 1, 3103.7961, 6557.916, 79.90416, NULL, 0, 0, 0, 1, 0, 100, 0),
(2562500, 2, 3088.843, 6561.404, 79.577354, NULL, 0, 0, 0, 1, 0, 100, 0),
(2562500, 3, 3063.0596, 6557.491, 72.58345, NULL, 0, 0, 0, 1, 0, 100, 0),
(2565500, 1, 3054.318, 6354.928, 95.09958, NULL, 0, 0, 0, 0, 0, 100, 0),
(2565500, 2, 3057.6243, 6378.2573, 94.0063, NULL, 0, 0, 0, 0, 0, 100, 0),
(2565500, 3, 3071.0076, 6402.119, 87.7036, NULL, 0, 0, 0, 0, 0, 100, 0),
(2565500, 4, 3087.7578, 6430.83, 86.086334, NULL, 0, 0, 0, 0, 0, 100, 0),
(2565500, 5, 3100.3555, 6458.047, 85.82315, NULL, 0, 0, 0, 0, 0, 100, 0),
(2565500, 6, 3122.4407, 6467.8896, 82.75835, NULL, 0, 0, 0, 0, 0, 100, 0),
(2565500, 7, 3142.6985, 6499.4985, 80.787575, NULL, 0, 0, 0, 0, 0, 100, 0),
(2565500, 8, 3141.1558, 6521.923, 80.118996, NULL, 0, 7100, 0, 0, 0, 100, 0),
(2565500, 9, 3128.2168, 6525.6743, 80.1676, NULL, 0, 0, 0, 0, 0, 100, 0),
(2565500, 10, 3106.4946, 6546.893, 80.22938, NULL, 0, 0, 0, 0, 0, 100, 0),
(2565500, 11, 3091.0847, 6558.9697, 79.801735, NULL, 0, 0, 0, 0, 0, 100, 0),
(2565500, 12, 3060.551, 6565.025, 67.5809, NULL, 0, 0, 0, 0, 0, 100, 0),
(2573000, 1, 3132.9172, 6537.894, 80.292854, NULL, 0, 0, 0, 0, 0, 100, 0),
(2573000, 2, 3120.8828, 6542.9946, 79.956276, NULL, 0, 0, 0, 0, 0, 100, 0),
(2573010, 1, 3153.5, 6489.538, 82.38694, NULL, 0, 0, 0, 1, 0, 100, 0),
(2573010, 2, 3150.3762, 6440.794, 85.367714, NULL, 0, 0, 0, 1, 0, 100, 0);
DELETE FROM `waypoints` WHERE `entry` IN (25625, 25729);

-- Varidus summons Bane after his yell (group 1) and the disguised Saurfang during the quest (group 2)
DELETE FROM `creature_summon_groups` WHERE `summonerId`=25618 AND `summonerType`=0 AND `groupId` IN (1, 2);
INSERT INTO `creature_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `summonType`, `summonTime`, `Comment`) VALUES
(25618, 0, 1, 25655, 3066.8784, 6313.484, 94.918594, 5.0265484, 6, 60000, 'Varidus the Flenser - Group 1 - Bane'),
(25618, 0, 2, 25730, 3138.0432, 6531.926, 80.41414, 2.2804189, 4, 300000, 'Varidus the Flenser - Group 2 - En''kilah Necrolord');

UPDATE `creature_template` SET `unit_flags` = `unit_flags` & ~2 WHERE `entry`=25618; -- Varidus the Flenser: UNIT_FLAG_NON_ATTACKABLE is not in sniffs

-- Texts
DELETE FROM `creature_text` WHERE `CreatureID`=25600 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(25600, 0, 0, '%s feasts on the helpless kodo.', 16, 0, 100, 0, 0, 0, 24786, 0, 'Unliving Swine');
DELETE FROM `creature_text` WHERE `CreatureID`=25610 AND `GroupID`=0 AND `ID`=3;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(25610, 0, 3, 'Should I ever escape this prison...', 12, 1, 100, 1, 0, 0, 24830, 0, 'Scourge Prisoner'); -- (was a second copy of line 0)
DELETE FROM `creature_text` WHERE `CreatureID`=25618 AND `GroupID` IN (11, 12, 13, 14);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(25618, 11, 0, 'I will reanimate them all as servants of the Lich King! Bring them here...', 14, 0, 100, 0, 0, 0, 24836, 0, 'Varidus the Flenser'),
(25618, 11, 1, 'I require more bodies! Bring them to me at once!', 14, 0, 100, 0, 0, 0, 24835, 0, 'Varidus the Flenser'),
(25618, 11, 2, 'Bring the Flenser the fallen Horde! They will be reanimated as soldiers of the Lich King!', 14, 0, 100, 0, 0, 0, 24837, 0, 'Varidus the Flenser'),
(25618, 12, 0, 'Excellent...', 12, 0, 100, 11, 0, 0, 24838, 0, 'Varidus the Flenser'),
(25618, 13, 0, 'Rise, my soldiers! Rise and fight once more!', 12, 0, 100, 0, 0, 0, 13067, 0, 'Varidus the Flenser'),
(25618, 14, 0, 'Yes... Report to the Plains of Nasam, my children...', 12, 0, 100, 5, 0, 0, 24839, 0, 'Varidus the Flenser');
DELETE FROM `creature_text` WHERE `CreatureID`=25655 AND `GroupID`=0;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(25655, 0, 0, 'More bodies for the master...', 12, 0, 100, 0, 0, 0, 24814, 0, 'Bane');
UPDATE `creature_text` SET `Emote`=1 WHERE `CreatureID`=25729 AND `GroupID`=3 AND `ID`=0; -- Shadowstalker Getry (was 0)
UPDATE `creature_text` SET `Emote`=3 WHERE `CreatureID`=25729 AND `GroupID`=4 AND `ID`=0; -- Shadowstalker Getry (was 0)
UPDATE `creature_text` SET `Emote`=397 WHERE `CreatureID`=25749 AND `GroupID`=7 AND `ID`=0; -- High Overlord Saurfang (was 0)

-- Spell targets: Infected Bite = Kodos, Chains of Anguish = dead Prisoners, Release Aberration = Infested Prisoners
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry` IN (45774, 45788, 45805) AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 45774, 0, 0, 31, 0, 3, 25596, 0, 0, 0, 0, '', 'Infected Bite - Requires Infected Kodo Beast'),
(13, 1, 45788, 0, 0, 31, 0, 3, 25610, 0, 0, 0, 0, '', 'Chains of Anguish - Requires Scourge Prisoner'),
(13, 1, 45788, 0, 0, 1, 0, 45801, 0, 0, 0, 0, 0, '', 'Chains of Anguish - Requires aura Dead Soldier'),
(13, 1, 45805, 0, 0, 31, 0, 3, 25624, 0, 0, 0, 0, '', 'Release Aberration - Requires Infested Prisoner');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup` IN (1, 4) AND `SourceEntry`=25610 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, 25610, 0, 0, 9, 0, 11676, 0, 0, 1, 0, 0, '', 'SAI - Help Text Only if Player in Range Have No Quest'),
(22, 1, 25610, 0, 0, 1, 1, 45801, 0, 0, 1, 0, 0, '', 'SAI - Help Text Only if not a dead soldier'),
(22, 4, 25610, 0, 0, 1, 1, 45801, 0, 0, 0, 0, 0, '', 'SAI - Stop Following Only if a dead soldier');

-- Unliving Swine
DELETE FROM `smart_scripts` WHERE `entryorguid`=25600 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25600, 0, 0, 0, 0, 0, 100, 0, 2000, 8000, 50000, 60000, 0, 0, 11, 50303, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Unliving Swine - In Combat - Cast ''Swine Flu'''),
(25600, 0, 1, 2, 1, 0, 65, 0, 30000, 41000, 30000, 41000, 0, 0, 59, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Unliving Swine - Out of Combat - Set Run On'),
(25600, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 3, 0, 0, 19, 25596, 50, 0, 0, 0, 0, 0, 0, 'Unliving Swine - Out of Combat - Move To Closest Creature ''Infected Kodo Beast'''),
(25600, 0, 3, 0, 34, 0, 100, 0, 8, 1, 0, 0, 0, 0, 80, 2560000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Unliving Swine - On Reached Point 1 - Run Script');
DELETE FROM `smart_scripts` WHERE `entryorguid`=2560000 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2560000, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Unliving Swine - Actionlist - Pause Movement'),
(2560000, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Unliving Swine - Actionlist - Set Run Off'),
(2560000, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 19, 25596, 10, 0, 0, 0, 0, 0, 0, 'Unliving Swine - Actionlist - Face Closest Creature ''Infected Kodo Beast'''),
(2560000, 9, 3, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Unliving Swine - Actionlist - Say Line 0'),
(2560000, 9, 4, 0, 0, 0, 100, 0, 1500, 1500, 0, 0, 0, 0, 11, 45773, 0, 0, 0, 0, 0, 19, 25596, 10, 0, 0, 0, 0, 0, 0, 'Unliving Swine - Actionlist - Cast ''Infected Bite'''),
(2560000, 9, 5, 0, 0, 0, 100, 0, 10000, 10000, 0, 0, 0, 0, 235, 3000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Unliving Swine - Actionlist - Pause Movement For 3000 ms');

-- En'kilah Necrolord
DELETE FROM `smart_scripts` WHERE `entryorguid`=25609 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25609, 0, 0, 0, 0, 0, 100, 0, 1500, 9500, 14500, 17500, 0, 0, 11, 50324, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - In Combat - Cast ''Bone Armor'''),
(25609, 0, 1, 0, 0, 0, 100, 0, 3000, 8000, 6400, 10200, 0, 0, 11, 50323, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - In Combat - Cast ''Sharpened Bone''');

-- Warsong Aberration
DELETE FROM `smart_scripts` WHERE `entryorguid`=25611 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25611, 0, 0, 0, 0, 0, 100, 0, 3000, 9500, 12500, 19500, 0, 0, 80, 2561100, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - In Combat - Run Script');
DELETE FROM `smart_scripts` WHERE `entryorguid`=2561100 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2561100, 9, 0, 0, 0, 0, 100, 0, 1000, 1000, 0, 0, 0, 0, 11, 50306, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - Actionlist - Cast ''Thrash Kick'''),
(2561100, 9, 1, 0, 0, 0, 100, 0, 1000, 1000, 0, 0, 0, 0, 11, 50306, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - Actionlist - Cast ''Thrash Kick'''),
(2561100, 9, 2, 0, 0, 0, 100, 0, 1000, 1000, 0, 0, 0, 0, 11, 50306, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - Actionlist - Cast ''Thrash Kick''');

-- Scourge Prisoner
DELETE FROM `smart_scripts` WHERE `entryorguid`=25610 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25610, 0, 0, 0, 10, 0, 100, 0, 1, 15, 100000, 120000, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Prisoner - Within 1-15 Range Out of Combat LoS - Say Line 0'),
(25610, 0, 1, 0, 38, 0, 100, 0, 1, 1, 0, 0, 0, 0, 80, 2561002, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Prisoner - On Data Set 1 1 - Run Script'),
(25610, 0, 2, 0, 8, 0, 100, 0, 45788, 0, 0, 0, 0, 0, 29, 11, 180, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Prisoner - On Spellhit ''Chains of Anguish'' - Follow Bane'),
(25610, 0, 3, 4, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 29, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Prisoner - On Action 1 Done - Stop Follow'),
(25610, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2561000, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Prisoner - On Action 1 Done - Run Script'),
(25610, 0, 5, 0, 72, 0, 100, 0, 2, 0, 0, 0, 0, 0, 80, 2561001, 2, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Prisoner - On Action 2 Done - Run Script');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2561000, 2561001, 2561002) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2561000, 9, 0, 0, 0, 0, 100, 0, 60000, 60000, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Prisoner - Actionlist - Despawn Instant'),
(2561001, 9, 0, 0, 0, 0, 100, 0, 1700, 1700, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Prisoner - Actionlist - Despawn Instant'),
(2561002, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 21, 15, 0, 0, 0, 0, 0, 0, 0, 'Scourge Prisoner - Actionlist - Face Closest Player'),
(2561002, 9, 1, 0, 0, 0, 100, 0, 2000, 2000, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 21, 15, 0, 0, 0, 0, 0, 0, 0, 'Scourge Prisoner - Actionlist - Say Line 1'),
(2561002, 9, 2, 0, 0, 0, 100, 0, 4700, 4700, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Prisoner - Actionlist - Despawn Instant');

-- Infested Prisoner
DELETE FROM `smart_scripts` WHERE `entryorguid`=25624 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25624, 0, 0, 1, 8, 0, 100, 0, 45949, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Infested Prisoner - On Spellhit ''Release Aberration'' - Set Event Phase 1'),
(25624, 0, 1, 6, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 45802, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Infested Prisoner - On Spellhit ''Release Aberration'' - Cast ''Summoned Aberration'''),
(25624, 0, 2, 3, 8, 0, 100, 0, 45805, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Infested Prisoner - On Spellhit ''Release Aberration'' - Set Event Phase 2'),
(25624, 0, 3, 6, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 45802, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Infested Prisoner - On Spellhit ''Release Aberration'' - Cast ''Summoned Aberration'''),
(25624, 0, 4, 0, 17, 1, 100, 0, 25625, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Infested Prisoner - On Summoned Unit - Do Action ID 1 (Phase 1)'),
(25624, 0, 5, 0, 17, 2, 100, 0, 25625, 0, 0, 0, 0, 0, 223, 2, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Infested Prisoner - On Summoned Unit - Do Action ID 2 (Phase 2)'),
(25624, 0, 6, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 17000, 12, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Infested Prisoner - On Spellhit ''Release Aberration'' - Despawn In 17000 ms');

-- Warsong Aberration
DELETE FROM `smart_scripts` WHERE `entryorguid`=25625 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25625, 0, 0, 1, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 59, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - On Action 1 Done - Set Run On'),
(25625, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 2, 0, 0, 1, 0, 0, 19, 25618, 100, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - On Action 1 Done - Move To Closest Creature ''Varidus the Flenser'''),
(25625, 0, 2, 3, 72, 0, 100, 0, 2, 0, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - On Action 2 Done - Set Run Off'),
(25625, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 1, 0, 0, 19, 25618, 100, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - On Action 2 Done - Move To Closest Creature ''Varidus the Flenser'''),
(25625, 0, 4, 0, 34, 0, 100, 0, 8, 1, 0, 0, 0, 0, 80, 2562500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - On Reached Point 1 - Run Script'),
(25625, 0, 5, 0, 109, 0, 100, 0, 0, 2562500, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - On Path 2562500 Finished - Despawn Instant');
DELETE FROM `smart_scripts` WHERE `entryorguid`=2562500 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2562500, 9, 0, 0, 0, 0, 100, 0, 3500, 4600, 0, 0, 0, 0, 59, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - Actionlist - Set Run On'),
(2562500, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 2562500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warsong Aberration - Actionlist - Start Path 2562500');

-- Bane
DELETE FROM `smart_scripts` WHERE `entryorguid`=25655 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25655, 0, 0, 0, 0, 0, 100, 0, 2000, 5000, 15000, 20000, 0, 0, 11, 50332, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bane - In Combat - Cast ''Fool''s Bane'''),
(25655, 0, 1, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2565500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bane - On Just Summoned - Run Script'),
(25655, 0, 2, 0, 108, 0, 100, 0, 7, 2565500, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 11, 25610, 40, 0, 0, 0, 0, 0, 0, 'Bane - On Point 7 of Path 2565500 Reached - Do Action ID 1 (Prisoners Stop)'),
(25655, 0, 3, 0, 108, 0, 100, 0, 8, 2565500, 0, 0, 0, 0, 80, 2565501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bane - On Point 8 of Path 2565500 Reached - Run Script'),
(25655, 0, 4, 0, 109, 0, 100, 0, 0, 2565500, 0, 0, 0, 0, 41, 1600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bane - On Path 2565500 Finished - Despawn In 1600 ms'),
(25655, 0, 5, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 11, 25610, 40, 0, 0, 0, 0, 0, 0, 'Bane - On Just Died - Do Action ID 1 (Prisoners Stop)');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2565500, 2565501) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2565500, 9, 0, 0, 0, 0, 100, 0, 2800, 2800, 0, 0, 0, 0, 11, 45788, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bane - Actionlist - Cast ''Chains of Anguish'''),
(2565500, 9, 1, 0, 0, 0, 100, 0, 3300, 3300, 0, 0, 0, 0, 232, 2565500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bane - Actionlist - Start Path 2565500'),
(2565501, 9, 0, 0, 0, 0, 100, 0, 2200, 2200, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 19, 25618, 60, 0, 0, 0, 0, 0, 0, 'Bane - Actionlist - Face Closest Creature ''Varidus the Flenser'''),
(2565501, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bane - Actionlist - Say Line 0'),
(2565501, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 19, 25618, 60, 0, 0, 0, 0, 0, 0, 'Bane - Actionlist - Do Action ID 1 on Varidus');

-- Varidus the Flenser
DELETE FROM `smart_scripts` WHERE `entryorguid`=25618 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25618, 0, 0, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Reset - Set Event Phase 1'),
(25618, 0, 1, 0, 1, 1, 100, 0, 300000, 360000, 300000, 360000, 0, 0, 1, 11, 4500, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Out of Combat - Say Line 11 (Phase 1)'),
(25618, 0, 2, 0, 52, 1, 100, 0, 11, 25618, 0, 0, 0, 0, 107, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Text 11 Over - Summon Creature Group 1 (Phase 1)'),
(25618, 0, 3, 0, 72, 1, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2561801, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Action 1 Done - Run Script (Phase 1)'),
(25618, 0, 4, 0, 34, 1, 100, 0, 8, 1, 0, 0, 0, 0, 80, 2561802, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Reached Point 1 - Run Script (Phase 1)'),
(25618, 0, 5, 6, 72, 1, 100, 0, 2, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Action 2 Done - Set Event Phase 2 (Phase 1)'),
(25618, 0, 6, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2561800, 2, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Action 2 Done - Run Script (Phase 1)'),
(25618, 0, 7, 16, 72, 2, 100, 0, 3, 0, 0, 0, 0, 0, 22, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Action 3 Done - Set Event Phase 3 (Phase 2)'),
(25618, 0, 8, 0, 0, 0, 100, 0, 3000, 10000, 13000, 18000, 0, 0, 11, 32711, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - In Combat - Cast ''Shadow Nova'''),
(25618, 0, 9, 0, 0, 0, 100, 0, 3000, 8000, 13000, 20000, 0, 0, 11, 50329, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - In Combat - Cast ''Shield of Suffering'''),
(25618, 0, 10, 11, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 15, 11705, 0, 0, 0, 0, 0, 18, 60, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Just Died - Quest Credit ''Foolish Endeavors'''),
(25618, 0, 11, 15, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 2, 0, 0, 0, 0, 0, 19, 25729, 60, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Just Died - Do Action ID 2 on Getry'),
(25618, 0, 12, 13, 7, 6, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 12, 0, 0, 0, 0, 19, 25729, 100, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Evade - Despawn Getry (Phases 2 & 3)'),
(25618, 0, 13, 14, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 19, 25749, 100, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Evade - Despawn Saurfang (Phases 2 & 3)'),
(25618, 0, 14, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 12, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Evade - Despawn Instant (Phases 2 & 3)'),
(25618, 0, 15, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 3000, 45, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Just Died - Despawn In 3000 ms'),
(25618, 0, 16, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2561803, 2, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - On Action 3 Done - Run Script (Phase 2)');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2561800, 2561801, 2561802, 2561803) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2561800, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 8, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Remove Flag Standstate Kneel'),
(2561800, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Set Run Off'),
(2561800, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1313241, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Start Path 1313241'),
(2561800, 9, 3, 0, 0, 0, 100, 0, 120000, 120000, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Set Event Phase 1'),
(2561800, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1313240, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Start Path 1313240'),
(2561801, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Pause Movement'),
(2561801, 9, 1, 0, 0, 0, 100, 0, 1300, 1300, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Set Run Off'),
(2561801, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 3136.27, 6515.03, 80.31, 0, 'Varidus the Flenser - Actionlist - Move To Position'),
(2561802, 9, 0, 0, 0, 0, 100, 0, 2400, 2400, 0, 0, 0, 0, 90, 8, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Set Flag Standstate Kneel'),
(2561802, 9, 1, 0, 0, 0, 100, 0, 1600, 1600, 0, 0, 0, 0, 1, 12, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 12'),
(2561802, 9, 2, 0, 0, 0, 100, 0, 4800, 4800, 0, 0, 0, 0, 91, 8, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Remove Flag Standstate Kneel'),
(2561802, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 3122.84, 6536.04, 80.19, 0, 'Varidus the Flenser - Actionlist - Move To Position'),
(2561802, 9, 4, 0, 0, 0, 100, 0, 4900, 4900, 0, 0, 0, 0, 69, 3, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 3119.98, 6533.03, 80.32, 0, 'Varidus the Flenser - Actionlist - Move To Position'),
(2561802, 9, 5, 0, 0, 0, 100, 0, 3100, 3100, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 4.066617, 'Varidus the Flenser - Actionlist - Set Orientation 4.066617'),
(2561802, 9, 6, 0, 0, 0, 100, 0, 3300, 3300, 0, 0, 0, 0, 11, 45805, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Cast ''Release Aberration'''),
(2561802, 9, 7, 0, 0, 0, 100, 0, 200, 200, 0, 0, 0, 0, 1, 13, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 13'),
(2561802, 9, 8, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 2, 0, 0, 0, 0, 0, 11, 25610, 60, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Do Action ID 2 on Dead Prisoners'),
(2561802, 9, 9, 0, 0, 0, 100, 0, 6300, 6300, 0, 0, 0, 0, 1, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 14'),
(2561802, 9, 10, 0, 0, 0, 100, 0, 8100, 8100, 0, 0, 0, 0, 236, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Resume Movement'),
(2561803, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 0'),
(2561803, 9, 1, 0, 0, 0, 100, 0, 2800, 2800, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Face Closest Player'),
(2561803, 9, 2, 0, 0, 0, 100, 0, 2100, 2100, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 1'),
(2561803, 9, 3, 0, 0, 0, 100, 0, 2800, 2800, 0, 0, 0, 0, 11, 45923, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Cast ''Shadow Prison'''),
(2561803, 9, 4, 0, 0, 0, 100, 0, 500, 500, 0, 0, 0, 0, 107, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Summon Creature Group 2'),
(2561803, 9, 5, 0, 0, 0, 100, 0, 9600, 9600, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 2'),
(2561803, 9, 6, 0, 0, 0, 100, 0, 4500, 4500, 0, 0, 0, 0, 1, 3, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 3'),
(2561803, 9, 7, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 1, 4, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 4'),
(2561803, 9, 8, 0, 0, 0, 100, 0, 3300, 3300, 0, 0, 0, 0, 1, 5, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 5'),
(2561803, 9, 9, 0, 0, 0, 100, 0, 6400, 6400, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 19, 25730, 30, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Face Closest Creature ''En''kilah Necrolord'''),
(2561803, 9, 10, 0, 0, 0, 100, 0, 1700, 1700, 0, 0, 0, 0, 1, 6, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 6'),
(2561803, 9, 11, 0, 0, 0, 100, 0, 8100, 8100, 0, 0, 0, 0, 1, 7, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 7'),
(2561803, 9, 12, 0, 0, 0, 100, 0, 22900, 22900, 0, 0, 0, 0, 1, 8, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 8'),
(2561803, 9, 13, 0, 0, 0, 100, 0, 6300, 6300, 0, 0, 0, 0, 5, 11, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Play Emote 11'),
(2561803, 9, 14, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 1, 9, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 9'),
(2561803, 9, 15, 0, 0, 0, 100, 0, 3100, 3100, 0, 0, 0, 0, 11, 45949, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Cast ''Release Aberration'''),
(2561803, 9, 16, 0, 0, 0, 100, 0, 200, 200, 0, 0, 0, 0, 1, 10, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Say Line 10'),
(2561803, 9, 17, 0, 0, 0, 100, 0, 3100, 3100, 0, 0, 0, 0, 19, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Remove Flags Immune To Players & Immune To NPC''s'),
(2561803, 9, 18, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 28, 45908, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Remove Aura ''Shield of Suffering'''),
(2561803, 9, 19, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 19, 25749, 30, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Start Attacking Saurfang'),
(2561803, 9, 20, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 19, 25729, 30, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Do Action ID 1 on Getry'),
(2561803, 9, 21, 0, 0, 0, 100, 0, 240000, 240000, 0, 0, 0, 0, 41, 0, 12, 0, 0, 0, 0, 19, 25729, 100, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Despawn Getry'),
(2561803, 9, 22, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 19, 25749, 100, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Despawn Saurfang'),
(2561803, 9, 23, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 12, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varidus the Flenser - Actionlist - Despawn Instant');

-- Shadowstalker Getry
DELETE FROM `smart_scripts` WHERE `entryorguid`=25729 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25729, 0, 0, 1, 19, 0, 100, 0, 11705, 0, 0, 0, 0, 0, 11, 45924, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Quest ''Foolish Endeavors'' Taken - Cast ''On Getry''s Quest'''),
(25729, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2572900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Quest ''Foolish Endeavors'' Taken - Run Script'),
(25729, 0, 2, 3, 108, 0, 100, 0, 13, 2027720, 0, 0, 0, 0, 11, 34189, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Point 13 of Path 2027720 Reached - Cast ''Stealth'''),
(25729, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Point 13 of Path 2027720 Reached - Set Reactstate Passive'),
(25729, 0, 4, 0, 108, 0, 100, 0, 14, 2027720, 0, 0, 0, 0, 223, 3, 0, 0, 0, 0, 0, 19, 25618, 60, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Point 14 of Path 2027720 Reached - Do Action ID 3 on Varidus'),
(25729, 0, 5, 0, 109, 0, 100, 0, 0, 2027720, 0, 0, 0, 0, 80, 2572902, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Path 2027720 Finished - Run Script'),
(25729, 0, 6, 7, 8, 0, 100, 0, 45923, 0, 0, 0, 0, 0, 28, 34189, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Spellhit ''Shadow Prison'' - Remove Aura ''Stealth'''),
(25729, 0, 7, 8, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 101, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Spellhit ''Shadow Prison'' - Set Home Position'),
(25729, 0, 8, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 45922, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Spellhit ''Shadow Prison'' - Cast ''Shadow Prison'''),
(25729, 0, 9, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 19, 25618, 30, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Action 1 Done - Start Attacking Varidus'),
(25729, 0, 10, 0, 72, 0, 100, 0, 2, 0, 0, 0, 0, 0, 80, 2572901, 2, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Action 2 Done - Run Script'),
(25729, 0, 11, 12, 109, 0, 100, 0, 0, 2027721, 0, 0, 0, 0, 101, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Path 2027721 Finished - Set Home Position'),
(25729, 0, 12, 13, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Path 2027721 Finished - Reset Faction'),
(25729, 0, 13, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Path 2027721 Finished - Set Reactstate Aggressive'),
(25729, 0, 14, 0, 108, 0, 100, 0, 7, 2027720, 0, 0, 0, 0, 223, 2, 0, 0, 0, 0, 0, 19, 25618, 150, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - On Point 7 of Path 2027720 Reached - Do Action ID 2 on Varidus');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2572900, 2572901, 2572902) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2572900, 9, 0, 0, 0, 0, 100, 0, 1400, 1400, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Face Invoker'),
(2572900, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 2, 1980, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Set Faction 1980'),
(2572900, 9, 2, 0, 0, 0, 100, 0, 200, 200, 0, 0, 0, 0, 223, 2, 0, 0, 0, 0, 0, 19, 25618, 150, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Do Action ID 2 on Varidus'),
(2572900, 9, 3, 0, 0, 0, 100, 0, 1500, 1500, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Say Line 0'),
(2572900, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 4.694936, 'Shadowstalker Getry - Actionlist - Set Orientation 4.694936'),
(2572900, 9, 5, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 5, 25, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Play Emote 25'),
(2572900, 9, 6, 0, 0, 0, 100, 0, 1600, 1600, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Set Run Off'),
(2572900, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 2027720, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Start Path 2027720'),
(2572900, 9, 8, 0, 0, 0, 100, 0, 100, 100, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Say Line 1'),
(2572901, 9, 0, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 19, 25749, 40, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Face Saurfang'),
(2572901, 9, 1, 0, 0, 0, 100, 0, 1800, 1800, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Say Line 2'),
(2572901, 9, 2, 0, 0, 0, 100, 0, 3100, 3100, 0, 0, 0, 0, 5, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Play Emote 2'),
(2572901, 9, 3, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Face Closest Player'),
(2572901, 9, 4, 0, 0, 0, 100, 0, 1600, 1600, 0, 0, 0, 0, 1, 3, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Say Line 3'),
(2572901, 9, 5, 0, 0, 0, 100, 0, 300, 300, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 19, 25749, 40, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Do Action ID 1 on Saurfang'),
(2572901, 9, 6, 0, 0, 0, 100, 0, 6200, 6200, 0, 0, 0, 0, 1, 5, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Say Line 5'),
(2572901, 9, 7, 0, 0, 0, 100, 0, 3300, 3300, 0, 0, 0, 0, 1, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Say Line 4'),
(2572901, 9, 8, 0, 0, 0, 100, 0, 3100, 3100, 0, 0, 0, 0, 59, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Set Run On'),
(2572901, 9, 9, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 2027721, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Start Path 2027721'),
(2572902, 9, 0, 0, 0, 0, 100, 0, 180000, 180000, 0, 0, 0, 0, 41, 0, 12, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadowstalker Getry - Actionlist - Despawn Instant');

-- En'kilah Necrolord
DELETE FROM `smart_scripts` WHERE `entryorguid`=25730 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25730, 0, 0, 0, 37, 0, 100, 512, 0, 0, 0, 0, 0, 0, 80, 2573000, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - On Initialize - Run Script'),
(25730, 0, 1, 0, 0, 0, 100, 0, 5000, 5000, 10000, 10000, 0, 0, 11, 24573, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - In Combat - Cast ''Mortal Strike'''),
(25730, 0, 2, 0, 0, 0, 100, 0, 2000, 2000, 11000, 11000, 0, 0, 11, 16044, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - In Combat - Cast ''Cleave'''),
(25730, 0, 3, 0, 0, 0, 100, 0, 10000, 10000, 30000, 40000, 0, 0, 11, 41097, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - In Combat - Cast ''Whirlwind'''),
(25730, 0, 4, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2573001, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - On Action 1 Done - Run Script'),
(25730, 0, 5, 0, 109, 0, 100, 0, 0, 2573010, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - On Path 2573010 Finished - Despawn Instant');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2573000, 2573001) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2573000, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Set Faction 14'),
(2573000, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Set Flags Immune To Players & Immune To NPC''s'),
(2573000, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Set Run Off'),
(2573000, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 2573000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Start Path 2573000'),
(2573000, 9, 4, 0, 0, 0, 100, 0, 9200, 9200, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Face Closest Player'),
(2573000, 9, 5, 0, 0, 0, 100, 0, 26000, 26000, 0, 0, 0, 0, 5, 7, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Play Emote 7'),
(2573000, 9, 6, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 36, 25749, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Update Template To ''High Overlord Saurfang'''),
(2573000, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Set Flags Immune To Players & Immune To NPC''s'),
(2573000, 9, 8, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 2, 1980, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Set Faction 1980'),
(2573000, 9, 9, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 19, 25618, 40, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Face Varidus'),
(2573000, 9, 10, 0, 0, 0, 100, 0, 1600, 1600, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Say Line 0'),
(2573000, 9, 11, 0, 0, 0, 100, 0, 3100, 3100, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Face Closest Player'),
(2573000, 9, 12, 0, 0, 0, 100, 0, 1800, 1800, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 21, 50, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Say Line 1'),
(2573000, 9, 13, 0, 0, 0, 100, 0, 3100, 3100, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 19, 25618, 40, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Face Varidus'),
(2573000, 9, 14, 0, 0, 0, 100, 0, 1700, 1700, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Say Line 2'),
(2573000, 9, 15, 0, 0, 0, 100, 0, 4900, 4900, 0, 0, 0, 0, 1, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Say Line 3'),
(2573000, 9, 16, 0, 0, 0, 100, 0, 1500, 1500, 0, 0, 0, 0, 5, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Play Emote 1'),
(2573000, 9, 17, 0, 0, 0, 100, 0, 1700, 1700, 0, 0, 0, 0, 5, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Play Emote 1'),
(2573000, 9, 18, 0, 0, 0, 100, 0, 1600, 1600, 0, 0, 0, 0, 5, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Play Emote 1'),
(2573000, 9, 19, 0, 0, 0, 100, 0, 1600, 1600, 0, 0, 0, 0, 5, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Play Emote 1'),
(2573000, 9, 20, 0, 0, 0, 100, 0, 1700, 1700, 0, 0, 0, 0, 5, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Play Emote 1'),
(2573000, 9, 21, 0, 0, 0, 100, 0, 3400, 3400, 0, 0, 0, 0, 1, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Say Line 4'),
(2573000, 9, 22, 0, 0, 0, 100, 0, 2900, 2900, 0, 0, 0, 0, 5, 5, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Play Emote 5'),
(2573000, 9, 23, 0, 0, 0, 100, 0, 6500, 6500, 0, 0, 0, 0, 11, 45950, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Cast ''Saurfang`s Rage'''),
(2573000, 9, 24, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 19, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Remove Flags Immune To Players & Immune To NPC''s'),
(2573000, 9, 25, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 101, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Set Home Position'),
(2573001, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 19, 25729, 40, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Face Getry'),
(2573001, 9, 1, 0, 0, 0, 100, 0, 1300, 1300, 0, 0, 0, 0, 1, 7, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Say Line 7'),
(2573001, 9, 2, 0, 0, 0, 100, 0, 4500, 4500, 0, 0, 0, 0, 59, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Set Run On'),
(2573001, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 2573010, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'En''kilah Necrolord - Actionlist - Start Path 2573010');

-- Scourge Cage: all 20 share one actionlist (was one each) and close again after 121 seconds (was 65)
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (187854, 187855, 187856, 187857, 187858, 187859, 187860, 187861, 187862, 187863, 187864, 187865, 187866, 187867, 187868, 187870, 187871, 187872, 187873, 187874) AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(187854, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187854, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187854, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187855, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187855, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187855, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187856, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187856, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187856, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187857, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187857, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187857, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187858, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187858, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187858, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187859, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187859, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187859, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187860, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187860, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187860, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187861, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187861, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187861, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187862, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187862, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187862, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187863, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187863, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187863, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187864, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187864, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187864, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187865, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187865, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187865, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187866, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187866, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187866, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187867, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187867, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187867, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187868, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187868, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187868, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187870, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187870, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187870, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187871, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187871, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187871, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187872, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187872, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187872, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187873, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187873, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187873, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script'),
(187874, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 33, 25610, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Quest Credit ''Merciful Freedom'''),
(187874, 1, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 25610, 5, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Set Data 1 1'),
(187874, 1, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18785400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - On Gameobject State Changed - Run Script');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (18785400, 18785500, 18785600, 18785700, 18785800, 18785900, 18786000, 18786100, 18786200, 18786300, 18786400, 18786500, 18786600, 18786700, 18786800, 18787000, 18787100, 18787200, 18787300, 18787400) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(18785400, 9, 0, 0, 0, 0, 100, 0, 121000, 121000, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Cage - Actionlist - Reset Gameobject');
