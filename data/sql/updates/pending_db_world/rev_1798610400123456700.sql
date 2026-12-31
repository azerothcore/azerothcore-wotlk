-- ----------------------------------------------------------------------------------------------------
-- Naxxramas, Construct Quarter (Abomination Wing): spawns, packs, patrols, spells and timers for 10 and
-- 25 man, from sniffs
--
-- spawnMask: 1 = 10-man, 2 = 25-man, 3 = both sizes. New spawns use GUIDs 174000 to 174053.
-- Build 48019 (3.4.1): Blizzard moved these eight, two of the Scientists stood inside each other before.
-- ----------------------------------------------------------------------------------------------------

-- Patchwork Golem (16017): eight in 10-man, sixteen in 25-man, spells
DELETE FROM `creature` WHERE `id` = 16017 AND `guid` IN (128067, 128068, 128069, 128070, 128071, 128072, 128073, 128074, 174000, 174001, 174002, 174003, 174004, 174005, 174006, 174007, 174008, 174009, 174010, 174011);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128067, 16017, 533, 3, 1, 0, 3136.6143, -3353.2908, 294.0508, 2.4609, 3600, 0, 143363, 0, 1, 46368),
(128068, 16017, 533, 1, 1, 0, 3020.1733, -3177.851, 294.1591, 0, 3600, 3, 143363, 1, 1, 46368),
(128069, 16017, 533, 1, 1, 0, 3009.2617, -3178.2722, 294.1591, 0, 3600, 3, 143363, 1, 1, 46368),
(128070, 16017, 533, 2, 1, 0, 3159.187, -3270.7896, 294.8397, 3.9794, 3600, 0, 143363, 0, 1, 46368),
(128071, 16017, 533, 3, 1, 0, 3168.3162, -3280.8213, 294.9196, 4.0666, 3600, 0, 143363, 0, 1, 46368),
(128072, 16017, 533, 3, 1, 0, 3088.1401, -3305.5005, 294.025, 5.5676, 3600, 0, 143363, 0, 1, 46368),
(128073, 16017, 533, 3, 1, 0, 3074.64, -3353.2715, 298.4011, 4.0666, 3600, 0, 143363, 0, 1, 46368),
(128074, 16017, 533, 3, 1, 0, 3087.4521, -3367.5667, 298.401, 3.8921, 3600, 0, 143363, 0, 1, 46368),
(174000, 16017, 533, 2, 1, 0, 3054.9229, -3356.802, 298.4013, 4.7298, 3600, 0, 143363, 0, 1, 46368),
(174001, 16017, 533, 2, 1, 0, 3086.0386, -3386.8052, 298.4013, 3.1765, 3600, 0, 143363, 0, 1, 46368),
(174002, 16017, 533, 2, 1, 0, 3109.138, -3284.1982, 294.0352, 5.6374, 3600, 0, 143363, 0, 1, 46368),
(174003, 16017, 533, 2, 1, 0, 3149.682, -3265.6992, 294.5758, 4.2237, 3600, 0, 143363, 0, 1, 46368),
(174004, 16017, 533, 2, 1, 0, 3157.5933, -3332.373, 294.0485, 2.5482, 3600, 0, 143363, 0, 1, 46368),
(174005, 16017, 533, 3, 1, 0, 3174.1426, -3291.9263, 294.7139, 3.8048, 3600, 0, 143363, 0, 1, 46368),
(174006, 16017, 533, 1, 1, 0, 3023.0574, -3187.8027, 294.1591, 0, 3600, 3, 143363, 1, 1, 46368),
(174007, 16017, 533, 2, 1, 0, 3023.0574, -3187.8027, 294.1591, 0, 3600, 3, 143363, 1, 1, 46368),
(174008, 16017, 533, 1, 1, 0, 3011.5674, -3189.0425, 294.1591, 0, 3600, 3, 143363, 1, 1, 46368),
(174009, 16017, 533, 2, 1, 0, 3011.5674, -3189.0425, 294.1591, 0, 3600, 3, 143363, 1, 1, 46368),
(174010, 16017, 533, 2, 1, 0, 3009.2617, -3178.2722, 294.1591, 0, 3600, 3, 143363, 1, 1, 46368),
(174011, 16017, 533, 2, 1, 0, 3020.1733, -3177.851, 294.1591, 0, 3600, 3, 143363, 1, 1, 46368);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16017 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16017, 0, 0, 0, 0, 0, 100, 0, 8100, 20000, 16200, 19400, 0, 0, 11, 27758, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Patchwork Golem - In Combat - Cast ''War Stomp'''),
(16017, 0, 1, 0, 0, 0, 100, 0, 5000, 15000, 11100, 19200, 0, 0, 11, 27794, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Patchwork Golem - In Combat - Cast ''Cleave''');

-- Bile Retcher (16018): two do not exist, two stand on other spots in 25-man, plague and spells
DELETE FROM `creature` WHERE `id` = 16018 AND `guid` IN (128075, 128078, 128079, 128084);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128075, 16018, 533, 1, 1, 0, 3157.5933, -3332.373, 294.0485, 2.5482, 3600, 0, 175946, 0, 1, 46368),
(128078, 16018, 533, 2, 1, 0, 3096.716, -3292.5107, 294.5972, 5.6025, 3600, 0, 175946, 0, 1, 46368),
(128079, 16018, 533, 2, 1, 0, 3149.0403, -3345.1182, 294.5925, 2.4609, 3600, 0, 175946, 0, 1, 46368),
(128084, 16018, 533, 1, 1, 0, 3109.138, -3284.1982, 294.0352, 5.6374, 3600, 0, 175946, 0, 1, 46368);
UPDATE `creature_template_addon` SET `bytes2` = 1 WHERE `entry` IN (16018, 29353);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16018 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16018, 0, 0, 0, 0, 0, 100, 0, 6200, 15000, 12900, 21000, 0, 0, 11, 27807, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Bile Retcher - In Combat - Cast ''Bile Vomit'''),
(16018, 0, 1, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 56443, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bile Retcher - On Reset - Cast ''Retching Plague''');

-- Sludge Belcher (16029): spells and one Bile Sludge per fight
DELETE FROM `creature_text` WHERE `CreatureID` = 16029;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(16029, 0, 0, '%s belches out a disgusting Bile Sludge!', 16, 0, 100, 0, 0, 0, 12347, 0, 'Sludge Belcher - Bile Sludge');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16029 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16029, 0, 0, 0, 0, 0, 100, 0, 4700, 16000, 5900, 11300, 0, 0, 11, 27891, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Sludge Belcher - In Combat - Cast ''Acidic Sludge'''),
(16029, 0, 1, 2, 0, 0, 100, 1, 3100, 9300, 0, 0, 0, 0, 11, 27889, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sludge Belcher - In Combat - Cast ''Spawn Bile Sludge'' (No Repeat)'),
(16029, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sludge Belcher - In Combat - Say Line 0 (No Repeat)'),
(16029, 0, 3, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 28362, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sludge Belcher - On Reset - Cast ''Disease Cloud''');

-- Bile Sludge (16142): sniffed faction and speed, attacks at once, casts nothing
UPDATE `creature_template` SET `faction` = 21, `speed_run` = 0.14286, `VerifiedBuild` = 46368 WHERE `entry` IN (16142, 29357);
UPDATE `creature_template` SET `AIName` = '' WHERE `entry` = 16142;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16142 AND `source_type` = 0;

-- Retcher and Belcher patrols: which of the two walks is random on eight of the nine routes
DELETE FROM `spawn_entry` WHERE `spawnType` = 0 AND `spawnId` IN (97718, 97724, 97736, 97747, 128080, 128082, 128083, 128136);
INSERT INTO `spawn_entry` (`spawnType`, `spawnId`, `Idx`, `entry`, `Probability`, `VerifiedBuild`) VALUES
(0, 97718, 0, 16018, 1, 46368),
(0, 97718, 1, 16029, 1, 46368),
(0, 97724, 0, 16018, 1, 46368),
(0, 97724, 1, 16029, 1, 46368),
(0, 97736, 0, 16018, 1, 46368),
(0, 97736, 1, 16029, 1, 46368),
(0, 97747, 0, 16018, 1, 46368),
(0, 97747, 1, 16029, 1, 46368),
(0, 128080, 0, 16018, 1, 46368),
(0, 128080, 1, 16029, 1, 46368),
(0, 128082, 0, 16018, 1, 46368),
(0, 128082, 1, 16029, 1, 46368),
(0, 128083, 0, 16018, 1, 46368),
(0, 128083, 1, 16029, 1, 46368),
(0, 128136, 0, 16018, 1, 46368),
(0, 128136, 1, 16029, 1, 46368);
-- The auras differ per creature, so they come from its script
UPDATE `creature_addon` SET `auras` = '' WHERE `guid` IN (97718, 97724, 97736, 97747, 128136);
DELETE FROM `creature_addon` WHERE `guid` IN (128075, 128078, 128079, 128084);

-- Mad Scientist (16020): six in 10-man, twelve in 25-man, Mana Burn
DELETE FROM `creature` WHERE `id` = 16020 AND `guid` IN (128085, 128086, 128087, 128088, 128089, 128090, 174012, 174013, 174014, 174015, 174016, 174017);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128085, 16020, 533, 2, 1, 0, 3005.4414, -3248.7556, 294.1461, 2.8972, 3600, 0, 78198, 0, 1, 46368),
(128086, 16020, 533, 3, 1, 0, 3004.783, -3246.9844, 294.1461, 4.119, 3600, 0, 78198, 0, 1, 48019),
(128087, 16020, 533, 2, 1, 0, 3031.0278, -3140.4846, 294.1605, 2.8274, 3600, 0, 78198, 0, 1, 46368),
(128088, 16020, 533, 3, 1, 0, 3028.8997, -3145.0554, 294.1602, 2.3736, 3600, 0, 78198, 0, 1, 46368),
(128089, 16020, 533, 2, 1, 0, 3100.3196, -3086.6848, 294.16, 0.3142, 3600, 0, 78198, 0, 1, 46368),
(128090, 16020, 533, 3, 1, 0, 3102.7522, -3089.388, 294.1606, 1.1868, 3600, 0, 78198, 0, 1, 46368),
(174012, 16020, 533, 2, 1, 0, 3001.3118, -3244.8682, 294.1461, 4.7473, 3600, 0, 78198, 0, 1, 46368),
(174013, 16020, 533, 3, 1, 0, 3003.092, -3245.75, 294.1461, 3.8746, 3600, 0, 78198, 0, 1, 48019),
(174014, 16020, 533, 2, 1, 0, 3026.3247, -3146.593, 294.1609, 1.8151, 3600, 0, 78198, 0, 1, 46368),
(174015, 16020, 533, 3, 1, 0, 3030.386, -3142.8572, 294.16, 2.5656, 3600, 0, 78198, 0, 1, 46368),
(174016, 16020, 533, 3, 1, 0, 3101.2053, -3088.2568, 294.1601, 0.8203, 3600, 0, 78198, 0, 1, 46368),
(174017, 16020, 533, 2, 1, 0, 3104.5513, -3090.4001, 294.1604, 1.5359, 3600, 0, 78198, 0, 1, 46368);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16020 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16020, 0, 0, 0, 0, 0, 100, 0, 7000, 18000, 9700, 14000, 0, 0, 11, 28301, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Mad Scientist - In Combat - Cast ''Mana Burn''');

-- Living Monstrosity (16021): spells
DELETE FROM `creature` WHERE `id` = 16021 AND `guid` IN (128091, 128092, 128093);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128091, 16021, 533, 3, 1, 0, 3000.558, -3248.1528, 294.1461, 0.3491, 3600, 0, 188734, 0, 1, 48019),
(128092, 16021, 533, 3, 1, 0, 3025.9402, -3139.967, 294.1628, 5.3582, 3600, 0, 188734, 0, 1, 46368),
(128093, 16021, 533, 3, 1, 0, 3105.273, -3085.3567, 294.1627, 3.7525, 3600, 0, 188734, 0, 1, 46368);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16021 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16021, 0, 0, 0, 0, 0, 100, 0, 7200, 20000, 13800, 17800, 0, 0, 11, 28293, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Living Monstrosity - In Combat - Cast ''Chain Lightning'''),
(16021, 0, 1, 0, 0, 0, 100, 0, 6600, 19500, 17800, 27900, 0, 0, 11, 28294, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Living Monstrosity - In Combat - Cast ''Lightning Totem''');

-- Surgical Assistant (16022): nine in 10-man, fifteen in 25-man, Mind Flay on anyone but the tank
DELETE FROM `creature` WHERE `id` = 16022 AND `guid` IN (128094, 128095, 128096, 128097, 128098, 128099, 128100, 128101, 128102, 174018, 174019, 174020, 174021, 174022, 174023);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128094, 16022, 533, 3, 1, 0, 2999.6423, -3244.7551, 294.1461, 4.852, 3600, 0, 31500, 0, 1, 48019),
(128095, 16022, 533, 3, 1, 0, 3002.6206, -3252.269, 294.1461, 1.8151, 3600, 0, 31500, 0, 1, 48019),
(128096, 16022, 533, 2, 1, 0, 3006.073, -3250.0469, 294.1461, 3.0369, 3600, 0, 31500, 0, 1, 46368),
(128097, 16022, 533, 2, 1, 0, 2997.8699, -3245.6235, 294.1461, 5.8119, 3600, 0, 31500, 0, 1, 46368),
(128098, 16022, 533, 3, 1, 0, 3023.323, -3146.4458, 294.1621, 1.3963, 3600, 0, 31500, 0, 1, 46368),
(128099, 16022, 533, 2, 1, 0, 3031.1753, -3137.424, 294.1612, 3.3685, 3600, 0, 31500, 0, 1, 46368),
(128100, 16022, 533, 3, 1, 0, 3004.4446, -3251.566, 294.1461, 2.0944, 3600, 0, 31500, 0, 1, 48019),
(128101, 16022, 533, 3, 1, 0, 3106.5986, -3090.173, 294.1608, 2.0071, 3600, 0, 31500, 0, 1, 46368),
(128102, 16022, 533, 2, 1, 0, 3099.3057, -3084.864, 294.1599, 6.1785, 3600, 0, 31500, 0, 1, 46368),
(174018, 16022, 533, 3, 1, 0, 3020.337, -3145.3225, 294.1632, 0.8901, 3600, 0, 31500, 0, 1, 46368),
(174019, 16022, 533, 2, 1, 0, 3027.1177, -3132.7922, 294.163, 4.5029, 3600, 0, 31500, 0, 1, 46368),
(174020, 16022, 533, 3, 1, 0, 3029.8398, -3135.2095, 294.1618, 3.9794, 3600, 0, 31500, 0, 1, 46368),
(174021, 16022, 533, 3, 1, 0, 3099.757, -3082.676, 294.161, 5.8818, 3600, 0, 31500, 0, 1, 46368),
(174022, 16022, 533, 3, 1, 0, 3101.2227, -3080.412, 294.1628, 5.3058, 3600, 0, 31500, 0, 1, 46368),
(174023, 16022, 533, 2, 1, 0, 3108.879, -3088.712, 294.1612, 2.234, 3600, 0, 31500, 0, 1, 46368);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16022 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16022, 0, 0, 0, 0, 0, 100, 0, 3200, 11300, 5800, 9700, 0, 0, 11, 28310, 0, 0, 0, 0, 0, 6, 40, 1, 0, 0, 0, 0, 0, 0, 'Surgical Assistant - In Combat - Cast ''Mind Flay''');

-- Embalming Slime (16024): 10-man picks eight of ten spots in each of two groups, 25-man has all twenty.
-- They come back after three minutes, also when Patchwerk is dead
DELETE FROM `creature` WHERE `id` = 16024 AND `guid` IN (128103, 128104, 128105, 128106, 128107, 128108, 128109, 128110, 128111, 128112, 128113, 128114, 128115, 128116, 128117, 128118, 174024, 174025, 174026, 174027, 174028, 174029, 174030, 174031, 174032, 174033, 174034, 174035, 174036, 174037, 174038, 174039, 174040, 174041, 174042, 174043, 174044, 174045, 174046, 174047);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128103, 16024, 533, 1, 1, 0, 3126.481, -3202.908, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128104, 16024, 533, 1, 1, 0, 3141.5713, -3229.408, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128105, 16024, 533, 1, 1, 0, 3142.1667, -3222.179, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128106, 16024, 533, 1, 1, 0, 3138.9548, -3209.5676, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128107, 16024, 533, 1, 1, 0, 3150.6267, -3203.054, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128108, 16024, 533, 1, 1, 0, 3152.4705, -3212.6094, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128109, 16024, 533, 1, 1, 0, 3148.7466, -3224.5051, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128110, 16024, 533, 1, 1, 0, 3142.6267, -3195.054, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128111, 16024, 533, 1, 1, 0, 3137.369, -3233.0886, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128112, 16024, 533, 1, 1, 0, 3126.2327, -3224.908, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128113, 16024, 533, 1, 1, 0, 3146.388, -3214.6736, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128114, 16024, 533, 1, 1, 0, 3116.2822, -3204.8108, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128115, 16024, 533, 1, 1, 0, 3113.7292, -3214.7205, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128116, 16024, 533, 1, 1, 0, 3124.1536, -3212.6807, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128117, 16024, 533, 1, 1, 0, 3130.4253, -3190.519, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(128118, 16024, 533, 1, 1, 0, 3135.889, -3217.4932, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174024, 16024, 533, 2, 1, 0, 3116.2822, -3204.8108, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174025, 16024, 533, 2, 1, 0, 3142.1667, -3222.179, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174026, 16024, 533, 2, 1, 0, 3148.7466, -3224.5051, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174027, 16024, 533, 1, 1, 0, 3133.3003, -3204.4097, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174028, 16024, 533, 2, 1, 0, 3133.3003, -3204.4097, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174029, 16024, 533, 2, 1, 0, 3124.1536, -3212.6807, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174030, 16024, 533, 2, 1, 0, 3137.369, -3233.0886, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174031, 16024, 533, 2, 1, 0, 3141.5713, -3229.408, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174032, 16024, 533, 1, 1, 0, 3135.7761, -3197.8247, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174033, 16024, 533, 2, 1, 0, 3135.7761, -3197.8247, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174034, 16024, 533, 2, 1, 0, 3135.889, -3217.4932, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174035, 16024, 533, 2, 1, 0, 3150.6267, -3203.054, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174036, 16024, 533, 2, 1, 0, 3113.7292, -3214.7205, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174037, 16024, 533, 1, 1, 0, 3130.052, -3218.2031, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174038, 16024, 533, 2, 1, 0, 3130.052, -3218.2031, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174039, 16024, 533, 2, 1, 0, 3130.4253, -3190.519, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174040, 16024, 533, 2, 1, 0, 3146.388, -3214.6736, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174041, 16024, 533, 1, 1, 0, 3143.5754, -3202.4739, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174042, 16024, 533, 2, 1, 0, 3143.5754, -3202.4739, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174043, 16024, 533, 2, 1, 0, 3138.9548, -3209.5676, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174044, 16024, 533, 2, 1, 0, 3126.2327, -3224.908, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174045, 16024, 533, 2, 1, 0, 3152.4705, -3212.6094, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174046, 16024, 533, 2, 1, 0, 3126.481, -3202.908, 294.1591, 0, 180, 3, 20160, 1, 1, 46368),
(174047, 16024, 533, 2, 1, 0, 3142.6267, -3195.054, 294.1591, 0, 180, 3, 20160, 1, 1, 46368);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16024 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16024, 0, 0, 0, 0, 0, 100, 4, 1000, 10000, 3200, 3600, 0, 0, 11, 28322, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Embalming Slime - In Combat - Cast ''Embalming Cloud'' (25-Man)');

-- Stitched Giant (16025): a seventh one in 25-man, spells
DELETE FROM `creature` WHERE `id` = 16025 AND `guid` IN (128119, 128120, 128121, 128122, 128123, 128124, 174048);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128119, 16025, 533, 3, 1, 0, 3291.2053, -3360.7808, 292.6784, 1.8326, 3600, 0, 215696, 0, 1, 46368),
(128120, 16025, 533, 3, 1, 0, 3262.9417, -3358.0435, 292.6784, 1.2217, 3600, 0, 215696, 0, 1, 46368),
(128121, 16025, 533, 3, 1, 0, 3202.6562, -3282.632, 292.6784, 0.2967, 3600, 0, 215696, 0, 1, 48019),
(128122, 16025, 533, 3, 1, 0, 3202.7083, -3306.6223, 292.6784, 6.2657, 3600, 0, 215696, 0, 1, 46368),
(128123, 16025, 533, 3, 1, 0, 3332.3706, -3324.5188, 292.6784, 2.5656, 3600, 0, 215696, 0, 1, 46368),
(128124, 16025, 533, 3, 1, 0, 3331.97, -3300.3154, 292.6784, 2.8449, 3600, 0, 215696, 0, 1, 46368),
(174048, 16025, 533, 2, 1, 0, 3202.4592, -3330.165, 292.6784, 0.0873, 3600, 0, 215696, 0, 1, 48019);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16025 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16025, 0, 0, 0, 0, 0, 100, 0, 6200, 20000, 18900, 30700, 0, 0, 11, 28405, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Stitched Giant - In Combat - Cast ''Knockback'''),
(16025, 0, 1, 0, 2, 0, 100, 1, 0, 35, 0, 0, 0, 0, 11, 54356, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stitched Giant - Between 0-35% Health - Cast ''Unstoppable Enrage'' (No Repeat)');

-- Stitched Colossus (30071): two of them roam, the others rest at the end of their route
UPDATE `creature` SET `position_x` = 3453.572, `position_y` = -3340.9387, `position_z` = 267.6763, `wander_distance` = 20, `MovementType` = 1, `CreateObject` = 1, `VerifiedBuild` = 46368 WHERE `id` = 30071 AND `guid` = 128055;
UPDATE `creature` SET `position_x` = 3102.5964, `position_y` = -2986.9766, `position_z` = 267.6762, `wander_distance` = 20, `MovementType` = 1, `CreateObject` = 1, `VerifiedBuild` = 46368 WHERE `id` = 30071 AND `guid` = 128059;
UPDATE `waypoint_data` SET `delay` = 17800 WHERE `id` = 1280540 AND `point` = 1;
UPDATE `waypoint_data` SET `delay` = 19200 WHERE `id` = 1280580 AND `point` = 1;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 30071 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(30071, 0, 0, 0, 0, 0, 100, 0, 10100, 19400, 16200, 17800, 0, 0, 11, 55821, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stitched Colossus - In Combat - Cast ''Massive Stomp'''),
(30071, 0, 1, 0, 2, 0, 100, 1, 0, 30, 0, 0, 0, 0, 11, 54356, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stitched Colossus - Between 0-30% Health - Cast ''Unstoppable Enrage'' (No Repeat)');
-- Two of them stroll for about 70 s at the far end of their route, then walk it again. CREATURE_FLAG_EXTRA_DONT_OVERRIDE_ENTRY_SAI keeps their entry script running too
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x08000000 WHERE `entry` IN (30071, 30075);
DELETE FROM `waypoint_data` WHERE (`id` = 1280560 AND `point` > 20) OR (`id` = 1280570 AND `point` > 21);
UPDATE `waypoint_data` SET `delay` = 5000 WHERE `id` = 1280560 AND `point` = 20;
DELETE FROM `smart_scripts` WHERE `entryorguid` = -128056 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-128056, 0, 1000, 0, 108, 0, 100, 0, 20, 1280560, 0, 0, 0, 0, 80, 12805600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stitched Colossus - On Point 20 of Path 1280560 Reached - Run Script');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 12805600 AND `source_type` = 9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(12805600, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 89, 20, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stitched Colossus - Actionlist - Start Random Movement'),
(12805600, 9, 1, 0, 0, 0, 100, 0, 63000, 79000, 0, 0, 0, 0, 232, 1280560, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stitched Colossus - Actionlist - Start Path 1280560');
UPDATE `waypoint_data` SET `delay` = 5000 WHERE `id` = 1280570 AND `point` = 21;
DELETE FROM `smart_scripts` WHERE `entryorguid` = -128057 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-128057, 0, 1000, 0, 108, 0, 100, 0, 21, 1280570, 0, 0, 0, 0, 80, 12805700, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stitched Colossus - On Point 21 of Path 1280570 Reached - Run Script');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 12805700 AND `source_type` = 9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(12805700, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 89, 20, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stitched Colossus - Actionlist - Start Random Movement'),
(12805700, 9, 1, 0, 0, 0, 100, 0, 63000, 79000, 0, 0, 0, 0, 232, 1280570, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stitched Colossus - Actionlist - Start Path 1280570');

-- Marauding Geist (30083): three leaders on their own routes, each with nine geists in a ring of 4 yards
DELETE FROM `creature` WHERE `id` = 30083 AND `guid` IN (134935, 134936, 134937, 134938, 134939, 134940, 134941, 134942, 134943, 134944, 134945, 134946, 134947, 134948, 134949, 134950, 134951, 134952, 134953, 134954, 134955, 134956, 134957, 134958, 134959, 174049, 174050, 174051, 174052, 174053);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(134935, 30083, 533, 3, 1, 0, 3423.4395, -3131.6382, 294.7591, 5.3224, 7200, 0, 156396, 2, 1, 46368),
(134936, 30083, 533, 3, 1, 0, 3425.7312, -3134.9167, 294.7591, 5.3224, 7200, 0, 156396, 0, 1, 46368),
(134937, 30083, 533, 3, 1, 0, 3427.3024, -3132.6766, 294.7591, 5.3224, 7200, 0, 156396, 0, 1, 46368),
(134938, 30083, 533, 3, 1, 0, 3427.0661, -3129.9507, 294.7591, 5.3224, 7200, 0, 156396, 0, 1, 46368),
(134939, 30083, 533, 3, 1, 0, 3425.1329, -3128.0143, 294.7591, 5.3224, 7200, 0, 156396, 0, 1, 46368),
(134940, 30083, 533, 3, 1, 0, 3422.4073, -3127.7737, 294.7591, 5.3224, 7200, 0, 156396, 0, 1, 46368),
(134941, 30083, 533, 3, 1, 0, 3420.1647, -3129.3412, 294.7591, 5.3224, 7200, 0, 156396, 0, 1, 46368),
(134942, 30083, 533, 3, 1, 0, 3419.4544, -3131.9836, 294.7591, 5.3224, 7200, 0, 156396, 0, 1, 46368),
(134943, 30083, 533, 3, 1, 0, 3420.6088, -3134.4643, 294.7591, 5.3224, 7200, 0, 156396, 0, 1, 46368),
(134944, 30083, 533, 3, 1, 0, 3435.6785, -3317.9922, 267.7591, 0.962, 7200, 0, 156396, 2, 1, 46368),
(134945, 30083, 533, 3, 1, 0, 3423.0877, -3135.6227, 294.7591, 5.3224, 7200, 0, 156396, 0, 1, 46368),
(134946, 30083, 533, 3, 1, 0, 3437.9659, -3314.7108, 267.7591, 0.962, 7200, 0, 156396, 0, 1, 46368),
(134947, 30083, 533, 3, 1, 0, 3435.3215, -3314.0082, 267.7591, 0.962, 7200, 0, 156396, 0, 1, 46368),
(134948, 30083, 533, 3, 1, 0, 3432.8442, -3315.1697, 267.7591, 0.962, 7200, 0, 156396, 0, 1, 46368),
(134949, 30083, 533, 3, 1, 0, 3431.693, -3317.6519, 267.7591, 0.962, 7200, 0, 156396, 0, 1, 46368),
(134950, 30083, 533, 3, 1, 0, 3432.4067, -3320.2934, 267.7591, 0.962, 7200, 0, 156396, 0, 1, 46368),
(134951, 30083, 533, 3, 1, 0, 3434.6513, -3321.8581, 267.7591, 0.962, 7200, 0, 156396, 0, 1, 46368),
(134952, 30083, 533, 3, 1, 0, 3230.4148, -2987.3408, 287.6547, 0.3369, 7200, 0, 156396, 2, 1, 46368),
(134953, 30083, 533, 3, 1, 0, 3437.3766, -3321.6139, 267.7591, 0.962, 7200, 0, 156396, 0, 1, 46368),
(134954, 30083, 533, 3, 1, 0, 3439.3073, -3319.6751, 267.7591, 0.962, 7200, 0, 156396, 0, 1, 46368),
(134955, 30083, 533, 3, 1, 0, 3439.54, -3316.9488, 267.7591, 0.962, 7200, 0, 156396, 0, 1, 46368),
(134956, 30083, 533, 3, 1, 0, 3234.1899, -2986.0186, 287.6547, 0.3369, 7200, 0, 156396, 0, 1, 46368),
(134957, 30083, 533, 3, 1, 0, 3232.4568, -2983.9013, 287.6547, 0.3369, 7200, 0, 156396, 0, 1, 46368),
(134958, 30083, 533, 3, 1, 0, 3229.7682, -2983.3934, 287.6547, 0.3369, 7200, 0, 156396, 0, 1, 46368),
(134959, 30083, 533, 3, 1, 0, 3227.3822, -2984.7325, 287.6547, 0.3369, 7200, 0, 156396, 0, 1, 46368),
(174049, 30083, 533, 3, 1, 0, 3226.4151, -2987.2921, 287.6547, 0.3369, 7200, 0, 156396, 0, 1, 46368),
(174050, 30083, 533, 3, 1, 0, 3227.3195, -2989.8745, 287.6547, 0.3369, 7200, 0, 156396, 0, 1, 46368),
(174051, 30083, 533, 3, 1, 0, 3229.6723, -2991.2713, 287.6547, 0.3369, 7200, 0, 156396, 0, 1, 46368),
(174052, 30083, 533, 3, 1, 0, 3232.3725, -2990.829, 287.6547, 0.3369, 7200, 0, 156396, 0, 1, 46368),
(174053, 30083, 533, 3, 1, 0, 3234.1566, -2988.7545, 287.6547, 0.3369, 7200, 0, 156396, 0, 1, 46368);
DELETE FROM `waypoint_data` WHERE `id` IN (134935, 134944, 134952);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`) VALUES
(134935, 1, 3423.4395, -3131.6382, 294.7591, NULL, 0, 1),
(134935, 2, 3439.4932, -3154.6047, 294.7591, NULL, 0, 1),
(134935, 3, 3462.8096, -3157.7812, 294.7591, NULL, 0, 1),
(134935, 4, 3478.6946, -3146.0703, 294.7591, NULL, 0, 1),
(134935, 5, 3483.3284, -3124.469, 294.7591, NULL, 0, 1),
(134935, 6, 3475.3545, -3107.5615, 294.7591, NULL, 0, 1),
(134935, 7, 3461.8232, -3100.5005, 294.7591, NULL, 0, 1),
(134935, 8, 3448.3452, -3099.8196, 294.7591, NULL, 0, 1),
(134935, 9, 3435.0635, -3097.629, 294.7591, NULL, 0, 1),
(134935, 10, 3417.0479, -3090.7373, 294.7591, NULL, 0, 1),
(134935, 11, 3401.575, -3076.112, 294.7591, NULL, 0, 1),
(134935, 12, 3386.64, -3061.6208, 294.7591, NULL, 0, 1),
(134935, 13, 3366.7415, -3041.6245, 294.7591, NULL, 0, 1),
(134935, 14, 3353.1145, -3024.6973, 294.7591, NULL, 0, 1),
(134935, 15, 3344.6777, -3009.12, 294.7591, NULL, 0, 1),
(134935, 16, 3340.6614, -2990.09, 294.7591, NULL, 0, 1),
(134935, 17, 3332.7744, -2970.339, 294.7591, NULL, 0, 1),
(134935, 18, 3319.0518, -2961.7986, 294.7591, NULL, 0, 1),
(134935, 19, 3301.6072, -2961.9119, 294.7591, NULL, 0, 1),
(134935, 20, 3287.0486, -2971.4297, 294.7591, NULL, 0, 1),
(134935, 21, 3280.6812, -2987.9216, 294.7591, NULL, 0, 1),
(134935, 22, 3285.973, -3007.2378, 294.7591, NULL, 0, 1),
(134935, 23, 3301.4966, -3018.6482, 294.7591, NULL, 0, 1),
(134935, 24, 3319.8633, -3018.0955, 294.7591, NULL, 0, 1),
(134935, 25, 3333.3174, -3021.7969, 294.7591, NULL, 0, 1),
(134935, 26, 3347.9944, -3029.986, 294.7591, NULL, 0, 1),
(134935, 27, 3365.0105, -3043.14, 294.7591, NULL, 0, 1),
(134935, 28, 3385.5747, -3062.7183, 294.7591, NULL, 0, 1),
(134935, 29, 3400.6782, -3077.1846, 294.7591, NULL, 0, 1),
(134935, 30, 3415.395, -3092.115, 294.7591, NULL, 0, 1),
(134935, 31, 3423.8455, -3107.7295, 294.7591, NULL, 0, 1),
(134944, 1, 3435.6785, -3317.9922, 267.7591, NULL, 0, 1),
(134944, 2, 3448.7373, -3299.259, 267.7591, NULL, 0, 1),
(134944, 3, 3457.8435, -3268.343, 267.7591, NULL, 0, 1),
(134944, 4, 3463.097, -3237.924, 272.5033, NULL, 0, 1),
(134944, 5, 3457.8105, -3214.851, 284.7342, NULL, 0, 1),
(134944, 6, 3454.3591, -3198.5664, 292.0682, NULL, 0, 1),
(134944, 7, 3444.3472, -3168.4294, 294.7591, NULL, 0, 1),
(134944, 8, 3434.7266, -3151.4036, 294.7591, NULL, 0, 1),
(134944, 9, 3424.2097, -3124.6487, 294.7591, NULL, 0, 1),
(134944, 10, 3434.871, -3106.1414, 294.7591, NULL, 0, 1),
(134944, 11, 3456.727, -3099.6624, 294.7591, NULL, 0, 1),
(134944, 12, 3480.2822, -3116.1714, 294.7591, NULL, 0, 1),
(134944, 13, 3483.0813, -3134.4285, 294.7591, NULL, 0, 1),
(134944, 14, 3475.0964, -3150.7617, 294.7591, NULL, 0, 1),
(134944, 15, 3458.9045, -3167.456, 294.7591, NULL, 0, 1),
(134944, 16, 3451.7463, -3194.888, 293.7842, NULL, 0, 1),
(134944, 17, 3448.8013, -3214.6765, 284.8241, NULL, 0, 1),
(134944, 18, 3444.6702, -3238.126, 272.3993, NULL, 0, 1),
(134944, 19, 3451.3494, -3268.265, 267.7591, NULL, 0, 1),
(134944, 20, 3460.8625, -3299.6094, 267.7591, NULL, 0, 1),
(134944, 21, 3478.746, -3324.8674, 267.7591, NULL, 0, 1),
(134944, 22, 3479.1838, -3349.1418, 267.7591, NULL, 0, 1),
(134944, 23, 3467.632, -3365.2153, 267.7591, NULL, 0, 1),
(134944, 24, 3450.4111, -3368.7454, 267.7591, NULL, 0, 1),
(134944, 25, 3430.0906, -3357.345, 267.7591, NULL, 0, 1),
(134944, 26, 3423.9934, -3336.1692, 267.7591, NULL, 0, 1),
(134952, 1, 3230.4148, -2987.3408, 287.6547, NULL, 0, 0),
(134952, 2, 3241.721, -2983.3809, 292.4987, NULL, 0, 0),
(134952, 3, 3262.4287, -2976.329, 294.7591, NULL, 0, 0),
(134952, 4, 3285.2239, -2974.584, 294.7591, NULL, 0, 0),
(134952, 5, 3312.9614, -2960.4377, 294.7591, NULL, 0, 0),
(134952, 6, 3331.603, -2968.4043, 294.7591, NULL, 0, 0),
(134952, 7, 3339.7065, -2985.0825, 294.7591, NULL, 0, 0),
(134952, 8, 3336.5461, -3004.0657, 294.7591, NULL, 0, 0),
(134952, 9, 3323.798, -3016.3967, 294.7591, NULL, 0, 0),
(134952, 10, 3304.625, -3019.6033, 294.7591, NULL, 0, 0),
(134952, 11, 3288.9746, -3011.7573, 294.7591, NULL, 0, 0),
(134952, 12, 3281.0176, -2995.6963, 294.7591, NULL, 0, 0),
(134952, 13, 3262.9604, -2988.0388, 294.7591, NULL, 0, 0),
(134952, 14, 3241.859, -2986.9963, 292.592, NULL, 0, 0),
(134952, 15, 3217.1946, -2981.8953, 280.8079, NULL, 0, 0),
(134952, 16, 3198.1353, -2978.0376, 270.7783, NULL, 0, 0),
(134952, 17, 3168.7554, -2980.558, 267.7591, NULL, 0, 0),
(134952, 18, 3146.0024, -2985.7688, 267.7591, NULL, 0, 0),
(134952, 19, 3129.0168, -2994.347, 267.7591, NULL, 0, 0),
(134952, 20, 3119.5269, -3008.5618, 267.7591, NULL, 0, 0),
(134952, 21, 3109.3706, -3014.1423, 267.7591, NULL, 0, 0),
(134952, 22, 3081.7922, -3008.99, 267.7591, NULL, 0, 0),
(134952, 23, 3070.7097, -2991.3, 267.7591, NULL, 0, 0),
(134952, 24, 3077.0637, -2966.0586, 267.7591, NULL, 0, 0),
(134952, 25, 3097.9983, -2955.9978, 267.7591, NULL, 0, 0),
(134952, 26, 3114.4192, -2959.2979, 267.7591, NULL, 0, 0),
(134952, 27, 3130.467, -2972.5806, 267.7591, NULL, 0, 0),
(134952, 28, 3145.0715, -2982.2703, 267.7591, NULL, 0, 0),
(134952, 29, 3165.507, -2988.7761, 267.7591, NULL, 0, 0),
(134952, 30, 3199.9727, -2994.1057, 271.9663, NULL, 0, 0),
(134952, 31, 3216.439, -2990.9375, 280.441, NULL, 0, 0);

-- Toxic Tunnel (16400): the gas in the pipe drifts along its route
UPDATE `creature` SET `MovementType` = 2, `VerifiedBuild` = 46368 WHERE `id` = 16400 AND `guid` IN (127631, 127632, 127633, 127634, 127635, 127636, 127637);

-- Patchwerk (16028): shortest rest at both ends of his route, his script adds 0, 15 or 30 s
UPDATE `waypoint_data` SET `delay` = 18000 WHERE `id` = 1281350 AND `point` = 1;
UPDATE `waypoint_data` SET `delay` = 15500 WHERE `id` = 1281350 AND `point` = 8;

-- Grobbulus (15931): keeps facing forward while he rests in his room, and takes the corner before the stairs
DELETE FROM `waypoint_data` WHERE `id` = 1277810;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`) VALUES
(1277810, 1, 3228.7236, -3363.8735, 304.6009, NULL, 0, 0),
(1277810, 2, 3228.5793, -3342.2566, 293.2708, NULL, 0, 0),
(1277810, 3, 3228.1501, -3327.913, 292.7591, NULL, 0, 0),
(1277810, 4, 3232.3887, -3309.2087, 292.7591, NULL, 0, 0),
(1277810, 5, 3252.0356, -3310.1777, 292.7591, 0.069813, 57500, 0),
(1277810, 6, 3230.9749, -3315.273, 292.7591, NULL, 0, 0),
(1277810, 7, 3229.008, -3330.2444, 292.7591, NULL, 0, 0),
(1277810, 8, 3228.2908, -3352.3665, 298.5472, NULL, 0, 0),
(1277810, 9, 3228.8503, -3367.8674, 306.8339, NULL, 0, 0),
(1277810, 10, 3229.2314, -3377.5984, 311.3591, NULL, 0, 0),
(1277810, 11, 3222.9575, -3389.2512, 311.359, NULL, 0, 0),
(1277810, 12, 3211.568, -3389.3943, 311.3591, NULL, 0, 0),
(1277810, 13, 3205.0593, -3380.8472, 311.3591, NULL, 0, 0),
(1277810, 14, 3205.2688, -3368.4514, 313.7305, NULL, 0, 0),
(1277810, 15, 3205.238, -3346.5781, 319.1005, NULL, 0, 0),
(1277810, 16, 3209.5403, -3326.247, 320.4823, NULL, 0, 0),
(1277810, 17, 3209.0703, -3313.9998, 320.3665, NULL, 0, 0),
(1277810, 18, 3200.3867, -3306.8977, 320.3591, NULL, 0, 0),
(1277810, 19, 3186.1077, -3306.752, 320.3591, NULL, 0, 0),
(1277810, 20, 3174.501, -3306.841, 319.6804, NULL, 52300, 0),
(1277810, 21, 3188.372, -3305.9956, 320.3591, NULL, 0, 0),
(1277810, 22, 3201.2666, -3305.6206, 320.3591, NULL, 0, 0),
(1277810, 23, 3208.7852, -3314.2156, 320.3693, NULL, 0, 0),
(1277810, 24, 3211.1802, -3328.4475, 320.4989, NULL, 0, 0),
(1277810, 25, 3203.8909, -3342.4875, 320.1085, NULL, 0, 0),
(1277810, 26, 3204.1943, -3365.3313, 314.4342, NULL, 0, 0),
(1277810, 27, 3204.9497, -3382.0752, 311.3591, NULL, 0, 0),
(1277810, 28, 3211.5708, -3388.5793, 311.3591, NULL, 0, 0),
(1277810, 29, 3223.5803, -3387.8635, 311.359, NULL, 0, 0),
(1277810, 30, 3227.571, -3378.3164, 311.3591, NULL, 0, 0);
UPDATE `spell_target_position` SET `PositionX` = 3125.44, `PositionY` = -3309.74, `PositionZ` = 293.251, `VerifiedBuild` = 46368 WHERE `ID` = 28280 AND `EffectIndex` = 0;
DELETE FROM `creature_text` WHERE `CreatureID` = 15931 AND `GroupID` = 1;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(15931, 1, 0, '%s injects you with a mutagen!', 42, 0, 100, 0, 0, 0, 32319, 0, 'Grobbulus - mutating injection');

-- Fallout Slime (16290): 10-man had an aura of another creature
UPDATE `creature_template_addon` SET `auras` = '54367' WHERE `entry` = 16290;
UPDATE `creature_template` SET `BaseAttackTime` = 1800, `VerifiedBuild` = 46368 WHERE `entry` IN (16290, 29388);

-- Zombie Chow (16360): sniffed faction and attack speed
UPDATE `creature_template` SET `faction` = 233, `BaseAttackTime` = 3000, `VerifiedBuild` = 46368 WHERE `entry` IN (16360, 30303);

-- Sewage Slime (16375): Disease Cloud and Grow about 3 s after it lands
UPDATE `creature_template_addon` SET `auras` = '' WHERE `entry` = 29354;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16375 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16375, 0, 0, 1, 60, 0, 100, 1, 2800, 2800, 0, 0, 0, 0, 11, 28156, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sewage Slime - On Update - Cast ''Disease Cloud'' (No Repeat)'),
(16375, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 54244, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sewage Slime - On Update - Cast ''Grow'' (No Repeat)');

-- Gluth (15932): 28404, which ate every zombie at once, is not used
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceGroup` = 1 AND `SourceEntry` = 28404 AND `SourceId` = 0;

-- 25-man speeds: the same as in 10-man
UPDATE `creature_template` SET `speed_run` = 1.42857, `VerifiedBuild` = 46368 WHERE `entry` IN (29347, 29353, 29356, 29359, 29362, 29363, 29371, 30424);
UPDATE `creature_template` SET `speed_run` = 1.71429, `VerifiedBuild` = 46368 WHERE `entry` IN (29324, 29373, 29417, 30075, 30087);

-- 25-man versions of the trash spells
DELETE FROM `spelldifficulty_dbc` WHERE `ID` IN (27758, 27807, 27891, 28293, 28297, 28301, 28310, 55821, 56443);
INSERT INTO `spelldifficulty_dbc` (`ID`, `DifficultySpellID_1`, `DifficultySpellID_2`, `DifficultySpellID_3`, `DifficultySpellID_4`) VALUES
(27758, 27758, 56427, 0, 0),
(27807, 27807, 54326, 0, 0),
(27891, 27891, 54331, 0, 0),
(28293, 28293, 54334, 0, 0),
(28297, 28297, 54333, 0, 0),
(28301, 28301, 54338, 0, 0),
(28310, 28310, 54339, 0, 0),
(55821, 55821, 55826, 0, 0),
(56443, 56443, 30079, 0, 0);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16385 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16385, 0, 0, 0, 0, 0, 100, 0, 1100, 1100, 1600, 1600, 0, 0, 11, 28297, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lightning Totem - In Combat - Cast ''Shock''');

-- Packs: all members join the fight together
DELETE FROM `creature_formations` WHERE `memberGUID` IN (128067, 128068, 128069, 128070, 128071, 128072, 128073, 128074, 128075, 128078, 128079, 128084, 128085, 128086, 128087, 128088, 128089, 128090, 128091, 128092, 128093, 128094, 128095, 128096, 128097, 128098, 128099, 128100, 128101, 128102, 128103, 128104, 128105, 128106, 128107, 128108, 128109, 128110, 128111, 128112, 128113, 128114, 128115, 128116, 128117, 128118, 128119, 128120, 128121, 128122, 128123, 128124, 134935, 134936, 134937, 134938, 134939, 134940, 134941, 134942, 134943, 134944, 134945, 134946, 134947, 134948, 134949, 134950, 134951, 134952, 134953, 134954, 134955, 134956, 134957, 134958, 134959, 174000, 174001, 174002, 174003, 174004, 174005, 174006, 174007, 174008, 174009, 174010, 174011, 174012, 174013, 174014, 174015, 174016, 174017, 174018, 174019, 174020, 174021, 174022, 174023, 174024, 174025, 174026, 174027, 174028, 174029, 174030, 174031, 174032, 174033, 174034, 174035, 174036, 174037, 174038, 174039, 174040, 174041, 174042, 174043, 174044, 174045, 174046, 174047, 174048, 174049, 174050, 174051, 174052, 174053);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`) VALUES
(128073, 128073, 0, 0, 3),
(128073, 128074, 0, 0, 3),
(128073, 174000, 0, 0, 3),
(128073, 174001, 0, 0, 3),
(128072, 128072, 0, 0, 3),
(128072, 128078, 0, 0, 3),
(128072, 128084, 0, 0, 3),
(128072, 174002, 0, 0, 3),
(128067, 128067, 0, 0, 3),
(128067, 128075, 0, 0, 3),
(128067, 128079, 0, 0, 3),
(128067, 174004, 0, 0, 3),
(128071, 128071, 0, 0, 3),
(128071, 128070, 0, 0, 3),
(128071, 174003, 0, 0, 3),
(128071, 174005, 0, 0, 3),
(128086, 128086, 0, 0, 3),
(128086, 128085, 0, 0, 3),
(128086, 128091, 0, 0, 3),
(128086, 128094, 0, 0, 3),
(128086, 128095, 0, 0, 3),
(128086, 128096, 0, 0, 3),
(128086, 128097, 0, 0, 3),
(128086, 128100, 0, 0, 3),
(128086, 174012, 0, 0, 3),
(128086, 174013, 0, 0, 3),
(128088, 128088, 0, 0, 3),
(128088, 128087, 0, 0, 3),
(128088, 128092, 0, 0, 3),
(128088, 128098, 0, 0, 3),
(128088, 128099, 0, 0, 3),
(128088, 174014, 0, 0, 3),
(128088, 174015, 0, 0, 3),
(128088, 174018, 0, 0, 3),
(128088, 174019, 0, 0, 3),
(128088, 174020, 0, 0, 3),
(174016, 174016, 0, 0, 3),
(174016, 128089, 0, 0, 3),
(174016, 128090, 0, 0, 3),
(174016, 128093, 0, 0, 3),
(174016, 128101, 0, 0, 3),
(174016, 128102, 0, 0, 3),
(174016, 174017, 0, 0, 3),
(174016, 174021, 0, 0, 3),
(174016, 174022, 0, 0, 3),
(174016, 174023, 0, 0, 3),
(128121, 128121, 0, 0, 3),
(128121, 128122, 0, 0, 3),
(128121, 174048, 0, 0, 3),
(128120, 128120, 0, 0, 3),
(128120, 128119, 0, 0, 3),
(128124, 128124, 0, 0, 3),
(128124, 128123, 0, 0, 3),
(128068, 128068, 0, 0, 3),
(128068, 128069, 0, 0, 3),
(128068, 174006, 0, 0, 3),
(128068, 174007, 0, 0, 3),
(128068, 174008, 0, 0, 3),
(128068, 174009, 0, 0, 3),
(128068, 174010, 0, 0, 3),
(128068, 174011, 0, 0, 3),
(128103, 128103, 0, 0, 3),
(128103, 128104, 0, 0, 3),
(128103, 128105, 0, 0, 3),
(128103, 128106, 0, 0, 3),
(128103, 128107, 0, 0, 3),
(128103, 128108, 0, 0, 3),
(128103, 128109, 0, 0, 3),
(128103, 128110, 0, 0, 3),
(128103, 128111, 0, 0, 3),
(128103, 128112, 0, 0, 3),
(128103, 128113, 0, 0, 3),
(128103, 128114, 0, 0, 3),
(128103, 128115, 0, 0, 3),
(128103, 128116, 0, 0, 3),
(128103, 128117, 0, 0, 3),
(128103, 128118, 0, 0, 3),
(128103, 174024, 0, 0, 3),
(128103, 174025, 0, 0, 3),
(128103, 174026, 0, 0, 3),
(128103, 174027, 0, 0, 3),
(128103, 174028, 0, 0, 3),
(128103, 174029, 0, 0, 3),
(128103, 174030, 0, 0, 3),
(128103, 174031, 0, 0, 3),
(128103, 174032, 0, 0, 3),
(128103, 174033, 0, 0, 3),
(128103, 174034, 0, 0, 3),
(128103, 174035, 0, 0, 3),
(128103, 174036, 0, 0, 3),
(128103, 174037, 0, 0, 3),
(128103, 174038, 0, 0, 3),
(128103, 174039, 0, 0, 3),
(128103, 174040, 0, 0, 3),
(128103, 174041, 0, 0, 3),
(128103, 174042, 0, 0, 3),
(128103, 174043, 0, 0, 3),
(128103, 174044, 0, 0, 3),
(128103, 174045, 0, 0, 3),
(128103, 174046, 0, 0, 3),
(128103, 174047, 0, 0, 3),
(134935, 134935, 0, 0, 3),
(134935, 134936, 4, 0, 515),
(134935, 134937, 4, 40, 515),
(134935, 134938, 4, 80, 515),
(134935, 134939, 4, 120, 515),
(134935, 134940, 4, 160, 515),
(134935, 134941, 4, 200, 515),
(134935, 134942, 4, 240, 515),
(134935, 134943, 4, 280, 515),
(134935, 134945, 4, 320, 515),
(134944, 134944, 0, 0, 3),
(134944, 134946, 4, 0, 515),
(134944, 134947, 4, 40, 515),
(134944, 134948, 4, 80, 515),
(134944, 134949, 4, 120, 515),
(134944, 134950, 4, 160, 515),
(134944, 134951, 4, 200, 515),
(134944, 134953, 4, 240, 515),
(134944, 134954, 4, 280, 515),
(134944, 134955, 4, 320, 515),
(134952, 134952, 0, 0, 3),
(134952, 134956, 4, 0, 515),
(134952, 134957, 4, 40, 515),
(134952, 134958, 4, 80, 515),
(134952, 134959, 4, 120, 515),
(134952, 174049, 4, 160, 515),
(134952, 174050, 4, 200, 515),
(134952, 174051, 4, 240, 515),
(134952, 174052, 4, 280, 515),
(134952, 174053, 4, 320, 515);

-- 10-man: which spots are used is random
DELETE FROM `pool_template` WHERE `entry` IN (5330, 5331, 5332);
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(5330, 2, 'Naxxramas - Wandering Patchwork Golems (10-man), 2 of 4'),
(5331, 8, 'Naxxramas - Embalming Slimes, group 1 (10-man), 8 of 10'),
(5332, 8, 'Naxxramas - Embalming Slimes, group 2 (10-man), 8 of 10');
DELETE FROM `pool_creature` WHERE `guid` IN (128068, 128069, 128103, 128104, 128105, 128106, 128107, 128108, 128109, 128110, 128111, 128112, 128113, 128114, 128115, 128116, 128117, 128118, 174006, 174008, 174027, 174032, 174037, 174041);
INSERT INTO `pool_creature` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(128068, 5330, 0, 'Naxxramas - Patchwork Golem'),
(128069, 5330, 0, 'Naxxramas - Patchwork Golem'),
(174006, 5330, 0, 'Naxxramas - Patchwork Golem'),
(174008, 5330, 0, 'Naxxramas - Patchwork Golem'),
(128103, 5331, 0, 'Naxxramas - Embalming Slime'),
(128104, 5331, 0, 'Naxxramas - Embalming Slime'),
(128105, 5331, 0, 'Naxxramas - Embalming Slime'),
(128106, 5331, 0, 'Naxxramas - Embalming Slime'),
(128107, 5331, 0, 'Naxxramas - Embalming Slime'),
(128108, 5331, 0, 'Naxxramas - Embalming Slime'),
(128109, 5331, 0, 'Naxxramas - Embalming Slime'),
(128110, 5331, 0, 'Naxxramas - Embalming Slime'),
(174032, 5331, 0, 'Naxxramas - Embalming Slime'),
(174037, 5331, 0, 'Naxxramas - Embalming Slime'),
(128111, 5332, 0, 'Naxxramas - Embalming Slime'),
(128112, 5332, 0, 'Naxxramas - Embalming Slime'),
(128113, 5332, 0, 'Naxxramas - Embalming Slime'),
(128114, 5332, 0, 'Naxxramas - Embalming Slime'),
(128115, 5332, 0, 'Naxxramas - Embalming Slime'),
(128116, 5332, 0, 'Naxxramas - Embalming Slime'),
(128117, 5332, 0, 'Naxxramas - Embalming Slime'),
(128118, 5332, 0, 'Naxxramas - Embalming Slime'),
(174027, 5332, 0, 'Naxxramas - Embalming Slime'),
(174041, 5332, 0, 'Naxxramas - Embalming Slime');

-- Trash stays dead once the boss of its section is dead, except for the Embalming Slimes
DELETE FROM `linked_respawn` WHERE `linkType` = 0 AND `guid` IN (97718, 97724, 97736, 97747, 128103, 128104, 128105, 128106, 128107, 128108, 128109, 128110, 128111, 128112, 128113, 128114, 128115, 128116, 128117, 128118, 174000, 174001, 174002, 174003, 174004, 174005, 174006, 174007, 174008, 174009, 174010, 174011, 174012, 174013, 174014, 174015, 174016, 174017, 174018, 174019, 174020, 174021, 174022, 174023, 174048);
INSERT INTO `linked_respawn` (`guid`, `linkedGuid`, `linkType`) VALUES
(97718, 128135, 0),
(97724, 128135, 0),
(97736, 128135, 0),
(97747, 128135, 0),
(174000, 128135, 0),
(174001, 128135, 0),
(174002, 128135, 0),
(174003, 128135, 0),
(174004, 128135, 0),
(174005, 128135, 0),
(174006, 128135, 0),
(174007, 128135, 0),
(174008, 128135, 0),
(174009, 128135, 0),
(174010, 128135, 0),
(174011, 128135, 0),
(174012, 128135, 0),
(174013, 128135, 0),
(174014, 128135, 0),
(174015, 128135, 0),
(174016, 128135, 0),
(174017, 128135, 0),
(174018, 128135, 0),
(174019, 128135, 0),
(174020, 128135, 0),
(174021, 128135, 0),
(174022, 128135, 0),
(174023, 128135, 0),
(174048, 127781, 0);

-- Magnetic Pull: Feugen casts 54517 on both adds, each tank casts 54485 on the add they fly to
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceGroup` = 3 AND `SourceEntry` = 54517 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 3, 54517, 0, 0, 31, 0, 3, 15929, 0, 0, 0, 0, '', 'Magnetic Pull - Target Stalagg'),
(13, 3, 54517, 0, 1, 31, 0, 3, 15930, 0, 0, 0, 0, '', 'Magnetic Pull - Target Feugen');
DELETE FROM `spell_script_names` WHERE `spell_id` = 54485 AND `ScriptName` = 'spell_thaddius_magnetic_pull_jump';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(54485, 'spell_thaddius_magnetic_pull_jump');

-- Thaddius (15928), Feugen (15930), Stalagg (15929), Fallout Slime (16290): 25-man speeds, the same as in 10-man
UPDATE `creature_template` SET `speed_run` = 1.42857, `VerifiedBuild` = 46368 WHERE `entry` = 29448;
UPDATE `creature_template` SET `speed_walk` = 0.8, `VerifiedBuild` = 46368 WHERE `entry` IN (29446, 29447);
UPDATE `creature_template` SET `speed_walk` = 1, `VerifiedBuild` = 46368 WHERE `entry` = 29388;

-- Vigilant Shade (30085, GUID 128126, 128127): two patrols in the outer ring instead of random movement
-- Each walks one half of the ring, the halves are mirrored. The points are sniffed, but not all in this wing: the four
-- rings have the same layout, so points seen in one wing are turned onto the others and centered on the ramps here.
UPDATE `creature` SET `position_x` = 3448.53, `position_y` = -3273.27, `position_z` = 267.76, `orientation` = 1.5594, `wander_distance` = 0, `MovementType` = 2 WHERE `guid` = 128126 AND `id` = 30085;
UPDATE `creature` SET `position_x` = 3328.2, `position_y` = -3022.1, `position_z` = 294.77, `orientation` = 5.8476, `wander_distance` = 0, `MovementType` = 2 WHERE `guid` = 128127 AND `id` = 30085;
DELETE FROM `creature_addon` WHERE `guid` IN (128126, 128127);
INSERT INTO `creature_addon` (`guid`, `path_id`, `bytes2`, `visibilityDistanceType`, `auras`) VALUES
(128126, 1281260, 1, 3, '18950'),
(128127, 1281270, 1, 3, '18950');
DELETE FROM `waypoint_data` WHERE `id` IN (1281260, 1281270);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`) VALUES
(1281260, 1, 3448.85, -3245.25, 268.579, NULL, 0, 0),
(1281260, 2, 3449.07, -3207.12, 287.651, NULL, 0, 0),
(1281260, 3, 3450.447, -3180.128, 294.77, NULL, 0, 0),
(1281260, 4, 3445.887, -3165.038, 294.77, NULL, 0, 0),
(1281260, 5, 3436.247, -3153.058, 294.77, NULL, 0, 0),
(1281260, 6, 3425.847, -3137.868, 294.77, NULL, 0, 0),
(1281260, 7, 3417.137, -3111.037, 294.77, NULL, 0, 0),
(1281260, 8, 3407.037, -3089.337, 294.77, NULL, 0, 0),
(1281260, 9, 3390.065, -3073.111, 294.77, NULL, 0, 0),
(1281260, 10, 3390.275, -3059.351, 294.77, NULL, 0, 0),
(1281260, 11, 3416.416, -3084.173, 294.77, NULL, 0, 0),
(1281260, 12, 3436.592, -3094.545, 294.77, NULL, 0, 0),
(1281260, 13, 3455.76, -3099.025, 294.77, NULL, 0, 0),
(1281260, 14, 3477.082, -3110.553, 294.77, NULL, 0, 0),
(1281260, 15, 3483.419, -3125.608, 294.77, NULL, 0, 0),
(1281260, 16, 3484.275, -3130.676, 294.77, NULL, 0, 0),
(1281260, 17, 3478.257, -3145.982, 294.77, NULL, 0, 0),
(1281260, 18, 3461.91, -3164.7, 294.77, NULL, 0, 0),
(1281260, 19, 3458.35, -3186.16, 294.77, NULL, 0, 0),
(1281260, 20, 3458.35, -3206.93, 287.746, NULL, 0, 0),
(1281260, 21, 3458.35, -3293.1, 267.76, NULL, 0, 0),
(1281260, 22, 3469.05, -3310.9, 267.76, NULL, 0, 0),
(1281260, 23, 3470.987, -3362.828, 267.76, NULL, 0, 0),
(1281260, 24, 3446.907, -3366.707, 267.76, NULL, 0, 0),
(1281260, 25, 3429.766, -3355.253, 267.76, NULL, 0, 0),
(1281260, 26, 3423.392, -3339.543, 267.76, NULL, 0, 0),
(1281260, 27, 3427.198, -3325.24, 267.76, NULL, 0, 0),
(1281260, 28, 3434.399, -3316.005, 267.76, NULL, 0, 0),
(1281260, 29, 3448.17, -3292.19, 267.76, NULL, 0, 0),
(1281260, 30, 3448.53, -3273.27, 267.76, NULL, 0, 0),
(1281270, 1, 3349.9, -3032.2, 294.77, NULL, 0, 0),
(1281270, 2, 3366.127, -3049.173, 294.77, NULL, 0, 0),
(1281270, 3, 3379.886, -3048.962, 294.77, NULL, 0, 0),
(1281270, 4, 3355.065, -3022.821, 294.77, NULL, 0, 0),
(1281270, 5, 3344.693, -3002.645, 294.77, NULL, 0, 0),
(1281270, 6, 3340.212, -2983.477, 294.77, NULL, 0, 0),
(1281270, 7, 3328.684, -2962.155, 294.77, NULL, 0, 0),
(1281270, 8, 3313.629, -2955.818, 294.77, NULL, 0, 0),
(1281270, 9, 3308.561, -2954.963, 294.77, NULL, 0, 0),
(1281270, 10, 3293.255, -2960.981, 294.77, NULL, 0, 0),
(1281270, 11, 3274.537, -2977.328, 294.77, NULL, 0, 0),
(1281270, 12, 3253.077, -2980.888, 294.77, NULL, 0, 0),
(1281270, 13, 3232.307, -2980.888, 287.746, NULL, 0, 0),
(1281270, 14, 3146.137, -2980.888, 267.76, NULL, 0, 0),
(1281270, 15, 3128.337, -2970.188, 267.76, NULL, 0, 0),
(1281270, 16, 3076.41, -2968.25, 267.76, NULL, 0, 0),
(1281270, 17, 3072.53, -2992.33, 267.76, NULL, 0, 0),
(1281270, 18, 3083.985, -3009.471, 267.76, NULL, 0, 0),
(1281270, 19, 3099.694, -3015.845, 267.76, NULL, 0, 0),
(1281270, 20, 3113.997, -3012.039, 267.76, NULL, 0, 0),
(1281270, 21, 3123.232, -3004.839, 267.76, NULL, 0, 0),
(1281270, 22, 3147.047, -2991.068, 267.76, NULL, 0, 0),
(1281270, 23, 3165.967, -2990.707, 267.76, NULL, 0, 0),
(1281270, 24, 3193.987, -2990.388, 268.579, NULL, 0, 0),
(1281270, 25, 3232.117, -2990.168, 287.651, NULL, 0, 0),
(1281270, 26, 3259.11, -2988.79, 294.77, NULL, 0, 0),
(1281270, 27, 3274.2, -2993.35, 294.77, NULL, 0, 0),
(1281270, 28, 3286.18, -3002.99, 294.77, NULL, 0, 0),
(1281270, 29, 3301.37, -3013.39, 294.77, NULL, 0, 0),
(1281270, 30, 3328.2, -3022.1, 294.77, NULL, 0, 0);
-- In-between points with a fixed height: the server's own path drops to the floor below in some places
DELETE FROM `waypoint_data_addon` WHERE `PathID` IN (1281260, 1281270);
INSERT INTO `waypoint_data_addon` (`PathID`, `PointID`, `SplinePointIndex`, `PositionX`, `PositionY`, `PositionZ`) VALUES
(1281260, 1, 0, 3448.831, -3246.888, 267.76),
(1281260, 2, 0, 3449.06, -3208.909, 286.756),
(1281260, 3, 0, 3449.796, -3192.888, 294.77),
(1281260, 4, 0, 3446.466, -3166.952, 294.77),
(1281260, 5, 0, 3437.501, -3154.616, 294.77),
(1281260, 6, 0, 3426.977, -3139.518, 294.77),
(1281260, 7, 0, 3417.755, -3112.94, 294.77),
(1281260, 8, 0, 3407.881, -3091.151, 294.77),
(1281260, 9, 0, 3391.511, -3074.493, 294.77),
(1281260, 10, 0, 3390.245, -3061.351, 294.77),
(1281260, 11, 0, 3414.966, -3082.795, 294.77),
(1281260, 12, 0, 3434.814, -3093.63, 294.77),
(1281260, 13, 0, 3453.813, -3098.57, 294.77),
(1281260, 14, 0, 3475.323, -3109.602, 294.77),
(1281260, 15, 0, 3482.644, -3123.765, 294.77),
(1281260, 16, 0, 3483.942, -3128.704, 294.77),
(1281260, 17, 0, 3478.989, -3144.121, 294.77),
(1281260, 18, 0, 3463.226, -3163.194, 294.77),
(1281260, 19, 0, 3458.677, -3184.187, 294.77),
(1281260, 20, 0, 3458.35, -3192.888, 294.77),
(1281260, 21, 0, 3458.35, -3246.888, 267.76),
(1281260, 22, 0, 3468.02, -3309.186, 267.76),
(1281260, 23, 0, 3470.913, -3360.829, 267.76),
(1281260, 24, 0, 3448.882, -3366.389, 267.76),
(1281260, 25, 0, 3431.429, -3356.364, 267.76),
(1281260, 26, 0, 3424.144, -3341.396, 267.76),
(1281260, 27, 0, 3426.684, -3327.173, 267.76),
(1281260, 28, 0, 3433.169, -3317.582, 267.76),
(1281260, 29, 0, 3447.169, -3293.921, 267.76),
(1281260, 30, 0, 3448.492, -3275.27, 267.76),
(1281270, 1, 0, 3348.087, -3031.356, 294.77),
(1281270, 2, 0, 3364.745, -3047.727, 294.77),
(1281270, 3, 0, 3377.886, -3048.993, 294.77),
(1281270, 4, 0, 3356.442, -3024.271, 294.77),
(1281270, 5, 0, 3345.607, -3004.424, 294.77),
(1281270, 6, 0, 3340.667, -2985.425, 294.77),
(1281270, 7, 0, 3329.635, -2963.914, 294.77),
(1281270, 8, 0, 3315.473, -2956.594, 294.77),
(1281270, 9, 0, 3310.534, -2955.296, 294.77),
(1281270, 10, 0, 3295.117, -2960.249, 294.77),
(1281270, 11, 0, 3276.044, -2976.012, 294.77),
(1281270, 12, 0, 3255.051, -2980.56, 294.77),
(1281270, 13, 0, 3246.35, -2980.888, 294.77),
(1281270, 14, 0, 3192.35, -2980.888, 267.76),
(1281270, 15, 0, 3130.052, -2971.218, 267.76),
(1281270, 16, 0, 3078.409, -2968.325, 267.76),
(1281270, 17, 0, 3072.848, -2990.355, 267.76),
(1281270, 18, 0, 3082.873, -3007.808, 267.76),
(1281270, 19, 0, 3097.841, -3015.093, 267.76),
(1281270, 20, 0, 3112.064, -3012.554, 267.76),
(1281270, 21, 0, 3121.655, -3006.068, 267.76),
(1281270, 22, 0, 3145.316, -2992.069, 267.76),
(1281270, 23, 0, 3163.968, -2990.746, 267.76),
(1281270, 24, 0, 3192.35, -2990.406, 267.76),
(1281270, 25, 0, 3230.329, -2990.178, 286.756),
(1281270, 26, 0, 3246.35, -2989.441, 294.77),
(1281270, 27, 0, 3272.286, -2992.771, 294.77),
(1281270, 28, 0, 3284.622, -3001.736, 294.77),
(1281270, 29, 0, 3299.72, -3012.26, 294.77),
(1281270, 30, 0, 3326.298, -3021.482, 294.77);
-- Vigilant Shade (30085), all four wings: seen from 10 yards, volleys in sniffed intervals, 25-man version by raid size
UPDATE `creature_template_addon` SET `bytes2` = 1, `auras` = '18950' WHERE `entry` IN (30085, 30087);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 30085 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(30085, 0, 0, 0, 1, 0, 100, 512, 1000, 1000, 5000, 5000, 0, 0, 75, 55848, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vigilant Shade - Out of Combat - Add Aura ''Invisibility'''),
(30085, 0, 1, 0, 101, 0, 100, 512, 1, 10, 1000, 1000, 1000, 0, 28, 55848, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vigilant Shade - On 1 or More Players in Range - Remove Aura ''Invisibility'''),
(30085, 0, 2, 0, 0, 0, 100, 0, 1600, 9700, 6500, 11500, 0, 0, 11, 55850, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vigilant Shade - In Combat - Cast ''Shadow Bolt Volley''');
DELETE FROM `spelldifficulty_dbc` WHERE `ID` = 55850;
INSERT INTO `spelldifficulty_dbc` (`ID`, `DifficultySpellID_1`, `DifficultySpellID_2`, `DifficultySpellID_3`, `DifficultySpellID_4`) VALUES
(55850, 55850, 55851, 0, 0);
