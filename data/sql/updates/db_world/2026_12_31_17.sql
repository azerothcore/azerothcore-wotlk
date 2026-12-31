-- DB update 2026_12_31_16 -> 2026_12_31_17
-- Lake Kum'uya, Borean Tundra: Loot Crazed Divers, Loot Crazed Hunters and Coldrock Clams

-- Loot Crazed Diver
DELETE FROM `creature` WHERE `id`=25836 AND `guid` IN (118152, 118160, 118162, 118174, 118202, 118203, 118204, 118205, 118206, 118207, 118208, 118209, 118210, 118211, 118212, 118213, 118214, 118215, 118216, 118217, 118218, 118219, 118220, 118242, 118260, 118264, 118270, 118292, 118293, 118294, 133088);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(118152, 25836, 571, 0, 0, 1, 1, 1, 3192.8, 5485.39, 46.8415, 3.89247, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver (new)
(118160, 25836, 571, 0, 0, 1, 1, 1, 3155.42, 5529.25, 44.8424, 4.17023, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver (new)
(118162, 25836, 571, 0, 0, 1, 1, 1, 3098.08, 5507.16, 53.186, 0.0887369, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Diver (new)
(118174, 25836, 571, 0, 0, 1, 1, 1, 3107.38, 5540.52, 44.4195, 3.20937, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Diver (new)
(118202, 25836, 571, 0, 0, 1, 1, 1, 3175.37, 5671.78, 40.2368, 2.43524, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Diver (was 3164.9, 5660.5, 37.0)
(118203, 25836, 571, 0, 0, 1, 1, 1, 3193.75, 5677.48, 41.0475, 5.83822, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver (was 3194.7, 5660.8, 39.8)
(118204, 25836, 571, 0, 0, 1, 1, 1, 3204.5, 5651.05, 39.1134, 2.67474, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver (was 3197.2, 5656.6, 39.3)
(118205, 25836, 571, 0, 0, 1, 1, 1, 3191.41, 5565.14, 36.6777, 5.01672, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 50664, 2, NULL), -- Loot Crazed Diver (was 3183.2, 5577.2, 37.3)
(118206, 25836, 571, 0, 0, 1, 1, 1, 3248.19, 5545.73, 40.8748, 2.65833, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 51666, 2, NULL), -- Loot Crazed Diver (was 3243.3, 5530.4, 41.9)
(118207, 25836, 571, 0, 0, 1, 1, 1, 3226.88, 5586.24, 35.6651, 4.30351, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 51666, 2, NULL), -- Loot Crazed Diver (was 3221.6, 5594.2, 36.1)
(118208, 25836, 571, 0, 0, 1, 1, 1, 3198.08, 5598.89, 35.3887, 3.98865, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver (was 3183.5, 5582.8, 37.0)
(118209, 25836, 571, 0, 0, 1, 1, 1, 3160.43, 5587.59, 43.094, 0.524371, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver (was 3168.6, 5600.5, 37.1)
(118210, 25836, 571, 0, 0, 1, 1, 1, 3120.63, 5487.68, 45.2905, 2.26058, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 49345, 2, NULL), -- Loot Crazed Diver (new)
(118211, 25836, 571, 0, 0, 1, 1, 1, 3154.25, 5474.57, 52.9695, 5.72273, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Diver (new)
(118212, 25836, 571, 0, 0, 1, 1, 1, 3196.2, 5627.11, 37.3903, 3.92171, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver (was 3190.0, 5626.6, 36.7)
(118213, 25836, 571, 0, 0, 1, 1, 1, 3212.43, 5624.69, 37.5207, 4.23679, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver
(118214, 25836, 571, 0, 0, 1, 1, 1, 3175.89, 5615.72, 33.9729, 0.229372, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver
(118215, 25836, 571, 0, 0, 1, 1, 1, 3154.17, 5647.69, 35.035, 4.26193, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Diver (was 3160.9, 5656.2, 36.2)
(118216, 25836, 571, 0, 0, 1, 1, 1, 3182.02, 5648.24, 36.9203, 4.61938, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver (was 3191.6, 5657.1, 39.2)
(118217, 25836, 571, 0, 0, 1, 1, 1, 3244.94, 5472.98, 47.5002, 1.22095, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 51666, 2, NULL), -- Loot Crazed Diver (was 3242.1, 5524.9, 42.5)
(118218, 25836, 571, 0, 0, 1, 1, 1, 3227.58, 5494.74, 46.5101, 3.12112, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 51666, 2, NULL), -- Loot Crazed Diver (was 3240.6, 5525.1, 42.3)
(118219, 25836, 571, 0, 0, 1, 1, 1, 3223.04, 5550.52, 37.5863, 3.52875, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver (was 3221.1, 5551.7, 37.4)
(118220, 25836, 571, 0, 0, 1, 1, 1, 3083, 5620.45, 40.6254, 1.70863, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Diver (new)
(118242, 25836, 571, 0, 0, 1, 1, 1, 3045.55, 5628.13, 47.452, 3.44516, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 50664, 2, NULL), -- Loot Crazed Diver (new)
(118260, 25836, 571, 0, 0, 1, 1, 1, 3108.76, 5595.89, 41.9164, 1.99364, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Diver (new)
(118264, 25836, 571, 0, 0, 1, 1, 1, 3091.65, 5577.06, 40.7766, 2.94569, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Diver (new)
(118270, 25836, 571, 0, 0, 1, 1, 1, 3134.87, 5620.63, 34.3544, 0.313104, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Diver (new)
(118292, 25836, 571, 0, 0, 1, 1, 1, 3132.4, 5655.23, 37.6014, 1.40099, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Diver (new)
(118293, 25836, 571, 0, 0, 1, 1, 1, 3104.23, 5636.19, 38.0326, 0.724048, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Diver (new)
(118294, 25836, 571, 0, 0, 1, 1, 1, 3214.76, 5455.75, 49.3524, 4.15344, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Diver (new)
(133088, 25836, 571, 0, 0, 1, 1, 1, 3044.66, 5549.51, 48.4481, 4.13475, 60, 10, 0, 0, 0, 1, 0, 0, 0, '', 54261, 2, NULL); -- Loot Crazed Diver (was 3066.3, 5557.2, 42.6)

-- Loot Crazed Hunter
DELETE FROM `creature` WHERE `id`=25979 AND `guid` IN (107255, 107257, 107259, 107260, 107294, 107295, 107296, 107297, 107299, 107300, 118295, 118296, 118297, 118298);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(107255, 25979, 571, 0, 0, 1, 1, 1, 3315.95, 5606.87, 52.1817, 3.7001, 300, 0, 0, 0, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Loot Crazed Hunter (sitting)
(107257, 25979, 571, 0, 0, 1, 1, 1, 3317.78, 5592.11, 53.5116, 2.00713, 300, 0, 0, 0, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Loot Crazed Hunter (sitting)
(107259, 25979, 571, 0, 0, 1, 1, 1, 3324.23, 5710.78, 61.0955, 2.82743, 300, 0, 0, 0, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Loot Crazed Hunter (sitting)
(107260, 25979, 571, 0, 0, 1, 1, 1, 3317.42, 5657.76, 53.4732, 3.49066, 300, 0, 0, 0, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Loot Crazed Hunter (sleeping)
(107294, 25979, 571, 0, 0, 1, 1, 1, 3173.63, 5758.37, 50.8677, 4.53786, 300, 0, 0, 0, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Loot Crazed Hunter (sleeping)
(107295, 25979, 571, 0, 0, 1, 1, 1, 3195.11, 5766.53, 51.0554, 3.7001, 300, 0, 0, 0, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Loot Crazed Hunter (works at two spots)
(107296, 25979, 571, 0, 0, 1, 1, 1, 3157.21, 5743.88, 51.8328, 5.74213, 300, 0, 0, 0, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Loot Crazed Hunter (sitting; was 3166.8, 5732.3, 50.8)
(107297, 25979, 571, 0, 0, 1, 1, 1, 3269.71, 5691.43, 53.2364, 0.139359, 300, 15, 0, 0, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Loot Crazed Hunter (walks the camp; was 3272.0, 5692.5, 53.7)
(107299, 25979, 571, 0, 0, 1, 1, 1, 3319.95, 5701.67, 60.7571, 6.14356, 60, 0, 0, 0, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Loot Crazed Hunter (campfire talker)
(107300, 25979, 571, 0, 0, 1, 1, 1, 3298.06, 5570.05, 52.0047, 3.28122, 300, 0, 0, 0, 0, 2, 0, 0, 0, '', 45770, 2, NULL), -- Loot Crazed Hunter (eastern patrol; was 3289.2, 5620.4, 51.1)
(118295, 25979, 571, 0, 0, 1, 1, 1, 3098.99, 5696.14, 51.6081, 3.78736, 300, 0, 0, 0, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Loot Crazed Hunter (sitting; new)
(118296, 25979, 571, 0, 0, 1, 1, 1, 3087.98, 5690.13, 51.5885, 5.75959, 300, 0, 0, 0, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Loot Crazed Hunter (works at two spots; new)
(118297, 25979, 571, 0, 0, 1, 1, 1, 3140.21, 5718.68, 49.4239, 4.14551, 300, 15, 0, 0, 0, 1, 0, 0, 0, '', 69933, 2, NULL), -- Loot Crazed Hunter (walks the camp; new)
(118298, 25979, 571, 0, 0, 1, 1, 1, 3070.1, 5670.74, 50.1282, 5.86431, 300, 0, 0, 0, 0, 2, 0, 0, 0, '', 57294, 2, NULL); -- Loot Crazed Hunter (western patrol; new)

-- Stand states and routes
DELETE FROM `creature_addon` WHERE `guid` IN (107255, 107257, 107259, 107260, 107294, 107295, 107296, 107297, 107299, 107300, 118152, 118160, 118162, 118174, 118202, 118203, 118204, 118205, 118206, 118207, 118208, 118209, 118210, 118211, 118212, 118213, 118214, 118215, 118216, 118217, 118218, 118219, 118220, 118242, 118260, 118264, 118270, 118292, 118293, 118294, 118295, 118296, 118297, 118298, 133088);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(107255, 0, 0, 1, 1, 0, 0, ''),
(107257, 0, 0, 1, 1, 0, 0, ''),
(107259, 0, 0, 1, 1, 0, 0, ''),
(107260, 0, 0, 3, 1, 0, 0, ''),
(107294, 0, 0, 3, 1, 0, 0, ''),
(107295, 1072950, 0, 0, 1, 0, 0, ''),
(107296, 0, 0, 1, 1, 0, 0, ''),
(107297, 0, 0, 0, 1, 0, 0, ''),
(107299, 0, 0, 0, 1, 0, 0, ''),
(107300, 1073000, 0, 0, 1, 0, 0, ''),
(118295, 0, 0, 1, 1, 0, 0, ''),
(118296, 1182960, 0, 0, 1, 0, 0, ''),
(118297, 0, 0, 0, 1, 0, 0, ''),
(118298, 1182980, 0, 0, 1, 0, 0, '');
DELETE FROM `waypoint_data` WHERE `id` IN (1072950, 1073000, 1182960, 1182980);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1072950, 1, 3195.1077, 5766.528, 50.971848, 3.700098, 0, 1, 0, 0, 0, 100, 0),
(1072950, 2, 3187.1086, 5760.085, 49.613182, NULL, 0, 0, 0, 0, 0, 100, 0),
(1072950, 3, 3177.127, 5752.0425, 50.843426, NULL, 0, 0, 0, 0, 0, 100, 0),
(1072950, 4, 3170.9844, 5750.6855, 51.528828, 2.338741, 0, 1, 0, 0, 0, 100, 0),
(1073000, 1, 3289.1284, 5590.683, 50.769142, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073000, 2, 3289.1838, 5620.43, 50.89762, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073000, 3, 3285.0715, 5647.899, 51.876953, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073000, 4, 3279.0364, 5666.0083, 52.532505, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073000, 5, 3280.844, 5686.3774, 55.20445, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073000, 6, 3310.2102, 5713.963, 60.387375, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073000, 7, 3280.844, 5686.3774, 55.20445, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073000, 8, 3279.0364, 5666.0083, 52.532505, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073000, 9, 3285.0715, 5647.899, 51.876953, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073000, 10, 3289.1838, 5620.43, 50.89762, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182960, 1, 3087.976, 5690.1333, 51.505142, 5.7595863, 0, 1, 0, 0, 0, 100, 0),
(1182960, 2, 3085.0442, 5677.1313, 50.573654, 5.096361, 0, 1, 0, 0, 0, 100, 0),
(1182980, 1, 3071.1165, 5671.213, 50.125595, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 2, 3093.4924, 5683.4907, 50.684525, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 3, 3111.2485, 5690.1274, 49.112267, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 4, 3128.4841, 5696.475, 49.33648, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 5, 3141.4548, 5718.3354, 49.338394, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 6, 3144.4714, 5730.111, 50.70831, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 7, 3171.826, 5732.7856, 50.207943, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 8, 3205.893, 5751.0864, 49.33454, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 9, 3218.4475, 5761.896, 49.123512, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 10, 3205.893, 5751.0864, 49.33454, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 11, 3171.826, 5732.7856, 50.207943, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 12, 3144.4714, 5730.111, 50.70831, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 13, 3141.4548, 5718.3354, 49.338394, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 14, 3128.4841, 5696.475, 49.33648, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 15, 3111.2485, 5690.1274, 49.112267, NULL, 0, 0, 0, 0, 0, 100, 0),
(1182980, 16, 3093.4924, 5683.4907, 50.684525, NULL, 0, 0, 0, 0, 0, 100, 0);

-- Coldrock Clam: closed until a Diver opens one (state 0 is open)
DELETE FROM `gameobject` WHERE `id`=187909 AND `guid` IN (50077, 50078, 50079, 50160, 50161, 55082, 55083, 55084, 55085, 55086, 55087, 55088, 55089, 55092);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `VerifiedBuild`, `Comment`) VALUES
(50077, 187909, 571, 0, 0, 1, 1, 3159.86, 5539.14, 41.3031, 5.23599, 0, 0, -0.5, 0.866025, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam (new)
(50078, 187909, 571, 0, 0, 1, 1, 3127.19, 5635.83, 34.6094, 5.63741, 0, 0, -0.317305, 0.948324, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam (new)
(50079, 187909, 571, 0, 0, 1, 1, 3116.42, 5617.36, 35.8324, 3.3685, 0, 0, -0.993571, 0.113208, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam (new)
(50160, 187909, 571, 0, 0, 1, 1, 3078.99, 5561.98, 39.1935, 3.14159, 0, 0, -1, 0, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam (new)
(50161, 187909, 571, 0, 0, 1, 1, 3093.14, 5603.15, 37.6687, 0.680677, 0, 0, 0.333806, 0.942642, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam (new)
(55082, 187909, 571, 0, 0, 1, 1, 3218.18, 5551.26, 36.948, 1.76278, 0, 0, 0.771625, 0.636078, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam
(55083, 187909, 571, 0, 0, 1, 1, 3223.83, 5608.84, 38.4933, 5.06146, 0, 0, -0.573576, 0.819152, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam
(55084, 187909, 571, 0, 0, 1, 1, 3241.82, 5527.78, 41.7125, 6.12611, 0, 0, -0.0784588, 0.996917, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam
(55085, 187909, 571, 0, 0, 1, 1, 3194.46, 5657.84, 39.2855, 4.7822, 0, 0, -0.681998, 0.731354, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam
(55086, 187909, 571, 0, 0, 1, 1, 3215.79, 5642.52, 40.4104, 3.50812, 0, 0, -0.983254, 0.182238, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam
(55087, 187909, 571, 0, 0, 1, 1, 3169.71, 5602.89, 35.5727, 0.872664, 0, 0, 0.422618, 0.906308, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam
(55088, 187909, 571, 0, 0, 1, 1, 3162.77, 5658.54, 36.1614, 1.01229, 0, 0, 0.484809, 0.87462, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam
(55089, 187909, 571, 0, 0, 1, 1, 3182.41, 5580.06, 37.2204, 3.15906, 0, 0, -0.999962, 0.00873464, 300, 100, 1, '', 54261, NULL), -- Coldrock Clam
(55092, 187909, 571, 0, 0, 1, 1, 3187.88, 5628.45, 35.7651, 3.49067, 0, 0, -0.984807, 0.173652, 300, 100, 1, '', 54261, NULL); -- Coldrock Clam

-- Hunter lines: 0 = on aggro, 1 = at the campfire, 2 = seen in some fights, trigger unknown
DELETE FROM `creature_text` WHERE `CreatureID`=25979;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(25979, 0, 0, 'I wonder what Nesingwary will give me for your hide!', 12, 0, 100, 0, 0, 0, 25016, 0, 'Loot Crazed Hunter'),
(25979, 0, 1, 'I''m sure ol'' Hemet can do something with your bones!', 12, 0, 100, 0, 0, 0, 25017, 0, 'Loot Crazed Hunter'),
(25979, 0, 2, 'Just fifty more hooves and I''ll have the new gun!', 12, 0, 100, 0, 0, 0, 25018, 0, 'Loot Crazed Hunter'),
(25979, 0, 3, 'KILL KILL KILL!!!!!!!', 12, 0, 100, 0, 0, 0, 25019, 0, 'Loot Crazed Hunter'),
(25979, 1, 0, 'Thirty caribou hooves for a rifle that has a scope?! Sign me up!', 12, 0, 100, 0, 0, 0, 25113, 0, 'Loot Crazed Hunter'),
(25979, 1, 1, 'I don''t know about you guys, but that clam meat helmet for turning in ten pearls is looking mighty good!', 12, 0, 100, 0, 0, 0, 25114, 0, 'Loot Crazed Hunter'),
(25979, 1, 2, 'So let me get this straight: I give Lane fifteen mammoth trunks and he gives me a set of daggers that I can use as steak knives? How does he do it? How does he make such amazing deals??', 12, 0, 100, 0, 0, 0, 25115, 0, 'Loot Crazed Hunter'),
(25979, 1, 3, 'No way! Rhino head helmet for the low, low price of thirty rhino heads? I''ll take two at those prices!', 12, 0, 100, 0, 0, 0, 25116, 0, 'Loot Crazed Hunter'),
(25979, 1, 4, 'Nesingwary is going to go broke if he keeps this up! Lane probably has no idea what he''s doing!', 12, 0, 100, 0, 0, 0, 25117, 0, 'Loot Crazed Hunter'),
(25979, 1, 5, 'He calls himself the Fur Baron - I call him a sucker! I get a brand new set of winter socks made of rat fur for merely killing and skinning fifty caribou fawns?', 12, 0, 100, 0, 0, 0, 25118, 0, 'Loot Crazed Hunter'),
(25979, 2, 0, 'Horns, antlers, hooves, tails, fur, hide, skin, WHATEVER!', 12, 0, 100, 0, 0, 0, 25021, 0, 'Loot Crazed Hunter'),
(25979, 2, 1, 'Now THIS is a sport!', 12, 0, 100, 0, 0, 0, 25022, 0, 'Loot Crazed Hunter'),
(25979, 2, 2, 'Give it up, little beast!', 12, 0, 100, 0, 0, 0, 25023, 0, 'Loot Crazed Hunter');
-- Never read: every line has a broadcast text
DELETE FROM `creature_text_locale` WHERE `CreatureID`=25979;

-- Diver: visits the closest clam, which opens for it
DELETE FROM `smart_scripts` WHERE `entryorguid`=25836 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25836, 0, 0, 0, 0, 0, 100, 1, 6100, 13000, 0, 0, 0, 0, 11, 5915, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - In Combat - Cast ''Crazed'' (No Repeat)'),
(25836, 0, 1, 2, 1, 0, 100, 0, 75000, 91000, 75000, 91000, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - Out of Combat - Set Run Off'),
(25836, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 3, 0, 0, 20, 187909, 100, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - Out of Combat - Move To Closest Gameobject ''Coldrock Clam'''),
(25836, 0, 3, 0, 34, 0, 100, 0, 8, 1, 0, 0, 0, 0, 80, 2583600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - On Reached Point 1 - Run Script'),
(25836, 0, 4, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2583601, 2, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - On Aggro - Run Script');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2583600, 2583601) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2583600, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 30000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - Actionlist - Pause Movement'),
(2583600, 9, 1, 0, 0, 0, 100, 0, 0, 1500, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 20, 187909, 10, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - Actionlist - Set Data 1 1 (Coldrock Clam)'),
(2583600, 9, 2, 0, 0, 0, 100, 0, 1200, 2400, 0, 0, 0, 0, 5, 5, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - Actionlist - Play Emote 5'),
(2583600, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - Actionlist - Say Line 0'),
(2583600, 9, 4, 0, 0, 0, 100, 0, 3200, 4100, 0, 0, 0, 0, 17, 133, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - Actionlist - Set Emote State 133'),
(2583600, 9, 5, 0, 0, 0, 100, 0, 6000, 6500, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - Actionlist - Set Emote State 0'),
(2583600, 9, 6, 0, 0, 0, 100, 0, 800, 1600, 0, 0, 0, 0, 235, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - Actionlist - Pause Movement (ends the first pause)'),
(2583601, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Diver - Actionlist - Set Emote State 0');
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=187909;
DELETE FROM `smart_scripts` WHERE `entryorguid`=187909 AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(187909, 1, 0, 0, 38, 0, 100, 0, 1, 1, 0, 0, 0, 0, 80, 18790900, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Coldrock Clam - On Data Set 1 1 - Run Script');
DELETE FROM `smart_scripts` WHERE `entryorguid`=18790900 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(18790900, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 118, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Coldrock Clam - Actionlist - Set GO State Active'),
(18790900, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 105, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Coldrock Clam - Actionlist - Add Gameobject Flag In Use'),
(18790900, 9, 2, 0, 0, 0, 100, 0, 10600, 10800, 0, 0, 0, 0, 118, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Coldrock Clam - Actionlist - Set GO State Ready'),
(18790900, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 106, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Coldrock Clam - Actionlist - Remove Gameobject Flag In Use');

-- Hunter: one line on every aggro. 0x08000000 = DONT_OVERRIDE_ENTRY_SAI, three spawns add their own rows
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|134217728 WHERE `entry`=25979;
DELETE FROM `smart_scripts` WHERE `entryorguid`=25979 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25979, 0, 0, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - On Aggro - Say Line 0');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-107295, -107299, -118296) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-107295, 0, 1000, 1001, 108, 0, 100, 0, 1, 1072950, 0, 0, 0, 0, 235, 28000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - On Waypoint 1 Reached - Pause Movement'),
(-107295, 0, 1001, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2597901, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - On Waypoint 1 Reached - Run Script'),
(-107295, 0, 1002, 1003, 108, 0, 100, 0, 4, 1072950, 0, 0, 0, 0, 235, 28000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - On Waypoint 4 Reached - Pause Movement'),
(-107295, 0, 1003, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2597902, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - On Waypoint 4 Reached - Run Script'),
(-107295, 0, 1004, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2597903, 2, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - On Aggro - Run Script'),
(-107299, 0, 1000, 0, 1, 0, 100, 0, 45000, 161000, 45000, 161000, 0, 0, 80, 2597900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - Out of Combat - Run Script'),
(-118296, 0, 1000, 1001, 108, 0, 100, 0, 1, 1182960, 0, 0, 0, 0, 235, 28000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - On Waypoint 1 Reached - Pause Movement'),
(-118296, 0, 1001, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2597901, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - On Waypoint 1 Reached - Run Script'),
(-118296, 0, 1002, 1003, 108, 0, 100, 0, 2, 1182960, 0, 0, 0, 0, 235, 28000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - On Waypoint 2 Reached - Pause Movement'),
(-118296, 0, 1003, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2597902, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - On Waypoint 2 Reached - Run Script'),
(-118296, 0, 1004, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2597903, 2, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - On Aggro - Run Script');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2597900, 2597901, 2597902, 2597903) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2597900, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - Actionlist - Play Emote 1'),
(2597900, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - Actionlist - Say Line 1'),
(2597900, 9, 2, 0, 0, 0, 100, 0, 3200, 3700, 0, 0, 0, 0, 5, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - Actionlist - Play Emote 1'),
(2597901, 9, 0, 0, 0, 0, 100, 0, 1100, 2000, 0, 0, 0, 0, 17, 69, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - Actionlist - Set Emote State 69'),
(2597901, 9, 1, 0, 0, 0, 100, 0, 15800, 25900, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - Actionlist - Set Emote State 0'),
(2597901, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 236, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - Actionlist - Resume Movement'),
(2597902, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 17, 69, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - Actionlist - Set Emote State 69'),
(2597902, 9, 1, 0, 0, 0, 100, 0, 15800, 25900, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - Actionlist - Set Emote State 0'),
(2597902, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 236, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - Actionlist - Resume Movement'),
(2597903, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loot Crazed Hunter - Actionlist - Set Emote State 0');
