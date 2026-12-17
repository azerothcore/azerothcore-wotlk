-- DB update 2026_12_17_01 -> 2026_12_17_02
-- Ember Clutch (Howling Fjord) rebuilt from sniffs: the Ember Clutch Ancients fighting the Proto-Whelps, the hovering
-- Proto-Whelps, the missing whelp and egg spawns, two Proto-Drake loops, the Dragonflayer Handlers' work spots and
-- routes, and the Talonshrike's flight speed.
-- Sources: WotLK Classic 3.4.0-3.4.3 (40-57 sniffs per entry) and Retail 12.0.1.66044.

-- Talonshrike 24518: same 10-node loop as AC, but flown at run speed (24.15 s per lap, every sniff). Spawn is the CO2
-- point (15 sniffs); point 1 is the first node it flies to after spawning.
UPDATE `creature` SET `position_x`=1583.1354, `position_y`=-3920.486, `position_z`=180.14352, `orientation`=0.572743, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24518 AND `guid`=114713; -- Talonshrike (was 1655.63, -3908.88, 188.081)
DELETE FROM `waypoint_data` WHERE `id` IN (1147130);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1147130, 1, 1585.05, -3919.25, 188.081, NULL, 0, 0, 1, 1, 0, 100, 0),
(1147130, 2, 1556.43, -3898.1, 188.081, NULL, 0, 0, 1, 1, 0, 100, 0),
(1147130, 3, 1560.99, -3856.69, 188.081, NULL, 0, 0, 1, 1, 0, 100, 0),
(1147130, 4, 1581.64, -3826.71, 188.081, NULL, 0, 0, 1, 1, 0, 100, 0),
(1147130, 5, 1611.48, -3808.57, 188.081, NULL, 0, 0, 1, 1, 0, 100, 0),
(1147130, 6, 1647.58, -3817.99, 188.081, NULL, 0, 0, 1, 1, 0, 100, 0),
(1147130, 7, 1678.26, -3841, 188.081, NULL, 0, 0, 1, 1, 0, 100, 0),
(1147130, 8, 1676.16, -3882.28, 188.081, NULL, 0, 0, 1, 1, 0, 100, 0),
(1147130, 9, 1655.63, -3908.88, 188.081, NULL, 0, 0, 1, 1, 0, 100, 0),
(1147130, 10, 1626.55, -3918.44, 188.081, NULL, 0, 0, 1, 1, 0, 100, 0);

-- Proto-Drake 23689: 108151's path began at its spawn lead-in and lacked the loop node 1032.82, -3799.84 (43 sniffs).
-- 108155's path matches no sniff; it now flies the one loop AC lacked (41 sniffs). Both spawn at their CO2 points.
-- The other four loops (108150, 108152, 108156, 108158) already match the sniffs.
UPDATE `creature` SET `position_x`=1034.97, `position_y`=-3811.57, `position_z`=224.33, `orientation`=5.678, `VerifiedBuild`=46902, `CreateObject`=2 WHERE `id`=23689 AND `guid`=108151; -- Proto-Drake (was 999.618, -3766.79, 223.646)
UPDATE `creature` SET `position_x`=1200.32, `position_y`=-3669.94, `position_z`=202.38, `orientation`=4.7004, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23689 AND `guid`=108155; -- Proto-Drake (was 1171.85, -3640.36, 215.809)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23689 AND `guid` IN (108150, 108152, 108156, 108158); -- Proto-Drake (was 0, 0)
DELETE FROM `waypoint_data` WHERE `id` IN (1081510, 1081550);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1081510, 1, 1066.64, -3833.47, 223.646, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 2, 1099.58, -3866.69, 216.785, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 3, 1132.91, -3866.57, 206.118, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 4, 1166.7, -3866.12, 206.368, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 5, 1199.9, -3833.02, 209.757, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 6, 1201.34, -3800.69, 209.479, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 7, 1199.56, -3767.25, 210.118, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 8, 1167.07, -3733.28, 206.951, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 9, 1133.86, -3700.11, 208.09, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 10, 1100.48, -3684.79, 213.007, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 11, 1062.01, -3682.49, 213.757, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 12, 1022.38, -3695.44, 220.701, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 13, 1000.38, -3733.49, 223.646, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 14, 999.618, -3766.79, 223.646, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081510, 15, 1032.82, -3799.84, 223.646, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 1, 1199.54, -3733.19, 202.318, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 2, 1200, -3766.67, 193.095, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 3, 1187.93, -3795.62, 189.179, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 4, 1155.36, -3824.43, 192.04, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 5, 1113.23, -3844.4, 194.679, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 6, 1079.29, -3868.33, 200.929, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 7, 1080.24, -3897.21, 191.984, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 8, 1096.47, -3924.84, 194.151, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 9, 1127.08, -3926.56, 189.179, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 10, 1146.94, -3904.99, 191.762, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 11, 1149.78, -3868.7, 187.734, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 12, 1123.93, -3850.41, 191.095, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 13, 1100.18, -3833.08, 202.318, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 14, 1066.54, -3799.92, 202.318, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 15, 1033.45, -3766.58, 209.595, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 16, 1030.23, -3727.15, 207.595, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 17, 1047.2, -3689.83, 198.095, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 18, 1067.05, -3666.67, 209.734, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 19, 1104.34, -3640.67, 202.318, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 20, 1133.66, -3633.69, 202.318, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 21, 1166.2, -3633.47, 202.318, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 22, 1199.14, -3665.61, 202.318, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081550, 23, 1199.96, -3700.06, 202.318, NULL, 0, 0, 1, 1, 0, 100, 0);

-- Proto-Whelp 23688: hovers (MovementFlags Hover and AnimTier 2 on 34 of 37 WotLK Classic creates).
DELETE FROM `creature_template_movement` WHERE `CreatureId` = 23688;
INSERT INTO `creature_template_movement` (`CreatureId`, `Ground`, `Swim`, `Flight`, `Rooted`, `Chase`, `Random`, `InteractionPauseTimer`) VALUES
(23688, 2, 1, 0, 0, 0, 0, NULL);
DELETE FROM `creature_template_addon` WHERE `entry` = 23688;
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(23688, 0, 0, 33554432, 0, 0, 0, '');

-- Proto-Whelp 23688: half of the 1,054 WotLK Classic sightings lie more than 12 yd from any AC whelp. These are the
-- 12 wander centres seen in 11-31 sniffs; three are CO2 points.
DELETE FROM `creature` WHERE `id`=23688 AND `guid` IN (52456, 52457, 52458, 52459, 52460, 52461, 52462, 52463, 52464, 52465, 52466, 52467);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52456, 23688, 571, 0, 0, 1, 1, 0, 1081.91, -3816.44, 160.35, 5.00909, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 45772, 2, NULL), -- Proto-Whelp
(52457, 23688, 571, 0, 0, 1, 1, 0, 1121.32, -3588.67, 170.004, 5.5807, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 53788, 1, NULL), -- Proto-Whelp
(52458, 23688, 571, 0, 0, 1, 1, 0, 1221.76, -3621.76, 155.35, 5.34613, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 45772, 1, NULL), -- Proto-Whelp
(52459, 23688, 571, 0, 0, 1, 1, 0, 1111.16, -3846.57, 154.972, 5.84095, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 49345, 1, NULL), -- Proto-Whelp
(52460, 23688, 571, 0, 0, 1, 1, 0, 1185.47, -3649.96, 152.384, 3.47321, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Proto-Whelp
(52461, 23688, 571, 0, 0, 1, 1, 0, 1189.63, -3574.27, 164.787, 3.4655, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 46779, 1, NULL), -- Proto-Whelp
(52462, 23688, 571, 0, 0, 1, 1, 0, 1082.89, -3614.84, 166.454, 5.77704, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Proto-Whelp
(52463, 23688, 571, 0, 0, 1, 1, 0, 1015.83, -3617.36, 179.368, 3.7373, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 51739, 1, NULL), -- Proto-Whelp
(52464, 23688, 571, 0, 0, 1, 1, 0, 1054.58, -3586.76, 176.815, 0.571748, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 52237, 1, NULL), -- Proto-Whelp
(52465, 23688, 571, 0, 0, 1, 1, 0, 1091.13, -3556.82, 176.434, 5.6719, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 51739, 1, NULL), -- Proto-Whelp
(52466, 23688, 571, 0, 0, 1, 1, 0, 1142.08, -3876.39, 150.951, 4.38926, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 52237, 1, NULL), -- Proto-Whelp, by the south Ancient
(52467, 23688, 571, 0, 0, 1, 1, 0, 1155.28, -3617.07, 160.296, 6.20662, 300, 10, 0, 7984, 0, 1, 0, 0, 0, '', 49345, 1, NULL); -- Proto-Whelp, by the north-east Ancient

-- Proto-Drake Egg 23777: all 54 AC eggs sit on sniffed spots (19-39 WotLK Classic sniffs each, CO2 seen at 26); these
-- 11 northern spots were missing (18-34 WotLK Classic sniffs each, plus 3-5 Retail).
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23777 AND `guid` IN (117534, 117537, 117539, 117540, 117541, 117545, 117547, 117550, 117551, 117552, 117556, 117558, 117559, 117561, 117565, 117566, 117567, 117568, 117569, 117570, 117571, 117574, 117576, 117577, 117584, 117586); -- Proto-Drake Egg (was 0, 0)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23777 AND `guid` IN (117528, 117530, 117531, 117532, 117533, 117536, 117542, 117543, 117544, 117546, 117548, 117553, 117554, 117555, 117557, 117562, 117563, 117564, 117572, 117573, 117575, 117578, 117579, 117580, 117581, 117582, 117583, 117585); -- Proto-Drake Egg (was 0, 0)
DELETE FROM `creature` WHERE `id`=23777 AND `guid` IN (48405, 48406, 48407, 48408, 48409, 48410, 48411, 48412, 48413, 48414, 48415);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(48405, 23777, 571, 0, 0, 1, 1, 0, 1140.61, -3645.05, 155.768, 3.49066, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Proto-Drake Egg
(48406, 23777, 571, 0, 0, 1, 1, 0, 1108.74, -3637.06, 160.448, 3.54302, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Proto-Drake Egg
(48407, 23777, 571, 0, 0, 1, 1, 0, 1113.56, -3605.21, 166.228, 3.90954, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Proto-Drake Egg
(48408, 23777, 571, 0, 0, 1, 1, 0, 1206.98, -3637.84, 153.2, 3.78736, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Proto-Drake Egg
(48409, 23777, 571, 0, 0, 1, 1, 0, 1081.83, -3622.86, 165.346, 5.39307, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Proto-Drake Egg
(48410, 23777, 571, 0, 0, 1, 1, 0, 1071.43, -3626, 165.622, 3.40339, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Proto-Drake Egg
(48411, 23777, 571, 0, 0, 1, 1, 0, 1115.6, -3599.45, 166.949, 3.63028, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Proto-Drake Egg
(48412, 23777, 571, 0, 0, 1, 1, 0, 1130.67, -3630.5, 159.912, 2.49582, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Proto-Drake Egg
(48413, 23777, 571, 0, 0, 1, 1, 0, 1131.53, -3624.48, 161.168, 0.663225, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Proto-Drake Egg
(48414, 23777, 571, 0, 0, 1, 1, 0, 1064.93, -3618.77, 167.796, 4.4855, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Proto-Drake Egg
(48415, 23777, 571, 0, 0, 1, 1, 0, 1036.37, -3648.43, 173.262, 0.977384, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54261, 2, NULL); -- Proto-Drake Egg

-- Ember Clutch Ancient 23870: wears Smoke 42470 from creation. Its faction (959) and the whelps' (960) are enemies, so
-- it fights any Proto-Whelp that wanders into range; nothing is summoned. In the fight: Fire 42469 on itself at once
-- (31 of 31 fights), npcflags off, Stomp 12612 (first 8.5-16.2 s, then 17.4-23.1 s; 80% windows, n=20/26). The Fire
-- aura comes off when the fight ends, in the same packet as its Rejuvenation 42544; npcflags return.
-- Three Ancients wander about 10 yd; AC lacked the north-east one (28 WotLK Classic sightings).
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=23870;
DELETE FROM `creature_template_addon` WHERE `entry` = 23870;
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(23870, 0, 0, 0, 0, 0, 0, '42470');
UPDATE `creature` SET `position_x`=1125.9, `position_y`=-3890.07, `position_z`=149.602, `orientation`=5.6518, `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=1 WHERE `id`=23870 AND `guid`=101802; -- Ember Clutch Ancient (was 1130.14, -3890.18, 149.393, no wander)
UPDATE `creature` SET `wander_distance`=10, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23870 AND `guid`=101803; -- Ember Clutch Ancient (was no wander, 0, 0)
DELETE FROM `creature` WHERE `id`=23870 AND `guid` IN (48417);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(48417, 23870, 571, 0, 0, 1, 1, 0, 1156.73, -3608.18, 160.844, 1.06199, 300, 10, 0, 42540, 3561, 1, 0, 0, 0, '', 50664, 1, NULL); -- Ember Clutch Ancient, north-east
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 23870);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23870, 0, 0, 1, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 42469, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ember Clutch Ancient - On Aggro - Cast \'Ember Clutch Ancient: Fire\''),
(23870, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 83, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ember Clutch Ancient - On Aggro - Remove Npc Flags Gossip & Questgiver'),
(23870, 0, 2, 0, 0, 0, 100, 0, 8500, 16200, 17400, 23100, 0, 0, 11, 12612, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ember Clutch Ancient - In Combat - Cast \'Stomp\''),
(23870, 0, 3, 4, 7, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 42544, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ember Clutch Ancient - On Evade - Cast \'Rejuvenation\''),
(23870, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 82, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ember Clutch Ancient - On Evade - Add Npc Flags Gossip & Questgiver');

-- Dragonflayer Handler 23871: most Handlers shuttle between a work spot and a rest spot (1,155 walk segments, 40
-- sniffs). At the work spot they face a fixed way, start emote state 69 1.6 s after stopping, stop it 3.2 s before
-- leaving and leave 94-174 s after arriving (80% window, n=71). Each rest stop lasts that spot's median (45-79 s).
-- 101945 walks a five-node route, 101948 a three-node one; 101947 and 101952 keep their non-stop patrols. The work
-- routine runs from guid scripts on the 12 working Handlers; flags_extra 0x08000000 keeps the entry's combat rows.
-- 101958 doubled the 101952 patrol (never two walkers at once) and now works the free 997.11, -3836.46 spot;
-- 48416 works the other spot AC lacked. Combat: Net 6533 (first 8.5-14.8 s), Cleave 15496 (first 9.3-16.2 s,
-- then 16-18 s); the Net repeat (~28 s) rests on one cast.
UPDATE `creature_template` SET `AIName`='SmartAI', `flags_extra`=`flags_extra`|0x08000000 WHERE `entry`=23871;
UPDATE `creature` SET `position_x`=975.588, `position_y`=-3968.33, `position_z`=163.468, `orientation`=3.05433, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23871 AND `guid`=101945; -- Dragonflayer Handler (was 975.511, -3966.15, 164.46)
UPDATE `creature` SET `position_x`=956.211, `position_y`=-3958.29, `position_z`=166.617, `orientation`=5.44543, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23871 AND `guid`=101946; -- Dragonflayer Handler (was 927.9, -3969.9)
UPDATE `creature` SET `position_x`=940.882, `position_y`=-3877.79, `position_z`=172.727, `orientation`=3.00197, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23871 AND `guid`=101948; -- Dragonflayer Handler (was wander 5)
UPDATE `creature` SET `position_x`=924.419, `position_y`=-3934.7, `position_z`=176.062, `orientation`=4.04916, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23871 AND `guid`=101949; -- Dragonflayer Handler (was wander 5)
UPDATE `creature` SET `position_x`=934.731, `position_y`=-3846.45, `position_z`=175.34, `orientation`=0.0872665, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23871 AND `guid`=101950; -- Dragonflayer Handler (was wander 5)
UPDATE `creature` SET `position_x`=975.832, `position_y`=-3809.3, `position_z`=171.508, `orientation`=1.75151, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23871 AND `guid`=101951; -- Dragonflayer Handler (was 979.8, -3850.2)
UPDATE `creature` SET `position_x`=1056.54, `position_y`=-3880.41, `position_z`=157.811, `orientation`=4.31456, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23871 AND `guid`=101956; -- Dragonflayer Handler (was 1058.3, -3876.6)
UPDATE `creature` SET `position_x`=997.111, `position_y`=-3836.46, `position_z`=171.033, `orientation`=4.22768, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23871 AND `guid`=101958; -- Dragonflayer Handler (was 964.8, -3990.8, wander 5)
UPDATE `creature` SET `position_x`=1043.19, `position_y`=-3938.89, `position_z`=155.547, `orientation`=3.50811, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23871 AND `guid`=101959; -- Dragonflayer Handler (was wander 5)
UPDATE `creature` SET `position_x`=1008.84, `position_y`=-3951.28, `position_z`=157.793, `orientation`=3.05433, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=46158, `CreateObject`=2 WHERE `id`=23871 AND `guid`=101960; -- Dragonflayer Handler (was 1037.4, -3984.7, wander 5)
UPDATE `creature` SET `position_x`=1085.38, `position_y`=-3908.58, `position_z`=153.125, `orientation`=5.37561, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23871 AND `guid`=101961; -- Dragonflayer Handler (was 1099.3, -3867.7, wander 5)
DELETE FROM `creature` WHERE `id`=23871 AND `guid` IN (48416);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(48416, 23871, 571, 0, 0, 1, 1, 1, 1014.29, -3855.31, 168.559, 4.41568, 300, 0, 0, 7984, 0, 2, 0, 0, 0, '', 53622, 2, NULL); -- Dragonflayer Handler
DELETE FROM `creature_addon` WHERE `guid` IN (101945, 101946, 101948, 101949, 101950, 101951, 101956, 101958, 101959, 101960, 101961, 48416);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(101945, 1019450, 0, 0, 1, 0, 0, ''),
(101946, 1019460, 0, 0, 1, 0, 0, ''),
(101948, 1019480, 0, 0, 1, 0, 0, ''),
(101949, 1019490, 0, 0, 1, 0, 0, ''),
(101950, 1019500, 0, 0, 1, 0, 0, ''),
(101951, 1019510, 0, 0, 1, 0, 0, ''),
(101956, 1019560, 0, 0, 1, 0, 0, ''),
(101958, 1019580, 0, 0, 1, 0, 0, ''),
(101959, 1019590, 0, 0, 1, 0, 0, ''),
(101960, 1019600, 0, 0, 1, 0, 0, ''),
(101961, 1019610, 0, 0, 1, 0, 0, ''),
(48416, 484160, 0, 0, 1, 0, 0, '');
DELETE FROM `waypoint_data` WHERE `id` IN (1019450, 1019460, 1019480, 1019490, 1019500, 1019510, 1019560, 1019580, 1019590, 1019600, 1019610, 484160);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1019450, 1, 975.588, -3968.33, 163.468, 3.05433, 0, 1600, 0, 0, 0, 100, 0),
(1019450, 2, 975.435, -3952.46, 165.411, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019450, 3, 963.849, -3938.62, 168.009, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019450, 4, 953.01, -3922.39, 171.623, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019450, 5, 964.733, -3910.68, 174.713, NULL, 0, 58000, 0, 0, 0, 100, 0),
(1019460, 1, 956.211, -3958.29, 166.617, 5.44543, 0, 1600, 0, 0, 0, 100, 0),
(1019460, 2, 923.069, -3972.05, 171.367, NULL, 0, 65000, 0, 0, 0, 100, 0),
(1019480, 1, 940.882, -3877.79, 172.727, 3.00197, 0, 1600, 0, 0, 0, 100, 0),
(1019480, 2, 971.031, -3886.97, 176.101, NULL, 0, 0, 0, 0, 0, 100, 0),
(1019480, 3, 979.794, -3889.97, 177.14, NULL, 0, 45000, 0, 0, 0, 100, 0),
(1019490, 1, 924.419, -3934.7, 176.062, 4.04916, 0, 1600, 0, 0, 0, 100, 0),
(1019490, 2, 907.312, -3894.76, 178.935, NULL, 0, 73000, 0, 0, 0, 100, 0),
(1019500, 1, 934.731, -3846.45, 175.34, 0.0872665, 0, 1600, 0, 0, 0, 100, 0),
(1019500, 2, 898.504, -3845.69, 182.507, NULL, 0, 66000, 0, 0, 0, 100, 0),
(1019510, 1, 975.832, -3809.3, 171.508, 1.75151, 0, 1600, 0, 0, 0, 100, 0),
(1019510, 2, 981.709, -3852.54, 172.524, NULL, 0, 63000, 0, 0, 0, 100, 0),
(1019560, 1, 1056.54, -3880.41, 157.811, 4.31456, 0, 1600, 0, 0, 0, 100, 0),
(1019560, 2, 1072.09, -3843.26, 161.029, NULL, 0, 66000, 0, 0, 0, 100, 0),
(1019580, 1, 997.111, -3836.46, 171.033, 4.22768, 0, 1600, 0, 0, 0, 100, 0),
(1019580, 2, 1014.45, -3803.2, 168.728, NULL, 0, 64000, 0, 0, 0, 100, 0),
(1019590, 1, 1043.19, -3938.89, 155.547, 3.50811, 0, 1600, 0, 0, 0, 100, 0),
(1019590, 2, 1088.8, -3948.74, 151.739, NULL, 0, 79000, 0, 0, 0, 100, 0),
(1019600, 1, 1008.84, -3951.28, 157.793, 3.05433, 0, 1600, 0, 0, 0, 100, 0),
(1019600, 2, 1037.4, -3984.67, 159.641, NULL, 0, 74000, 0, 0, 0, 100, 0),
(1019610, 1, 1085.38, -3908.58, 153.125, 5.37561, 0, 1600, 0, 0, 0, 100, 0),
(1019610, 2, 1099.35, -3867.65, 155.17, NULL, 0, 58000, 0, 0, 0, 100, 0),
(484160, 1, 1014.29, -3855.31, 168.559, 4.41568, 0, 1600, 0, 0, 0, 100, 0),
(484160, 2, 1014.78, -3815.58, 167.868, NULL, 0, 61000, 0, 0, 0, 100, 0);
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (23871, -48416, -101945, -101946, -101948, -101949, -101950, -101951, -101956, -101958, -101959, -101960, -101961)) OR (`source_type` = 9 AND `entryorguid` IN (2387100));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23871, 0, 0, 0, 0, 0, 100, 0, 8500, 14800, 25000, 30000, 0, 0, 11, 6533, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - In Combat - Cast \'Net\''),
(23871, 0, 1, 0, 0, 0, 100, 0, 9300, 16200, 16000, 18000, 0, 0, 11, 15496, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - In Combat - Cast \'Cleave\''),
(-48416, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(-101945, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(-101946, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(-101948, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(-101949, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(-101950, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(-101951, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(-101956, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(-101958, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(-101959, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(-101960, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(-101961, 0, 1000, 0, 108, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2387100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - On Point 1 of Path Any Reached - Run Script'),
(2387100, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - Actionlist - Pause Movement'),
(2387100, 9, 1, 0, 0, 0, 100, 0, 1600, 1600, 0, 0, 0, 0, 17, 69, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - Actionlist - Set Emote State 69'),
(2387100, 9, 2, 0, 0, 0, 100, 0, 89000, 169000, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - Actionlist - Set Emote State 0'),
(2387100, 9, 3, 0, 0, 0, 100, 0, 3200, 3200, 0, 0, 0, 0, 236, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Handler - Actionlist - Resume Movement');
