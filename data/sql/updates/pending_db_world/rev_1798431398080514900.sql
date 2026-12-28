-- --------------------------------------------------------------------------------------------
-- Icecrown (Northrend, map 571)
-- Banshee's Revenge (Quest 13142): Overthane Balargarde encounter
-- NPC Updates, summons, waypoints, etc
-- -------------------------------------------
-- War Horn of Jotunheim (Entry 193028, GUID 62011)
UPDATE `gameobject_template` SET `AIName` = '', `ScriptName` = 'go_war_horn_of_jotunheim' WHERE (`entry` = 193028);

DELETE FROM `event_scripts` WHERE (`id` = 20108);

DELETE FROM `creature_summon_groups` WHERE (`summonerId` = 193028) AND (`summonerType` = 1);
INSERT INTO `creature_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `summonType`, `summonTime`, `Comment`) VALUES
(193028, 1, 0, 31029, 7119.259, 4306.5005, 883.8568, 2.466545, 8, 0, 'War Horn of Jotunheim - Group 0 - Possessed Vardmadra');
-- Overthane Balargarde (Entry 31016)
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_bansheesrevenge_overthane', `faction` = 1885, `unit_flags` = `unit_flags`|320, `VerifiedBuild` = 46902 WHERE (`entry` = 31016);

UPDATE `creature_template` SET `ManaModifier` = 2 WHERE (`entry` = 31016);

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 31016) AND (`source_type` = 0);

UPDATE `creature_template_addon` SET `auras` = '61081' WHERE (`entry` = 31016);

DELETE FROM `creature_summon_groups` WHERE (`summonerId` = 31016) AND (`summonerType` = 0);
INSERT INTO `creature_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `summonType`, `summonTime`, `Comment`) VALUES
(31016, 0, 0, 31083, 7088.768, 4385.59, 872.44836, 4.468043, 8, 0, 'Overthane Balargarde - Group 0 - The Lich King');
-- Possessed Vardmadra (Entry 31029)
UPDATE `creature_template` SET `ScriptName` = 'npc_bansheesrevenge_vardmadra', `unit_flags` = `unit_flags`|768, `VerifiedBuild` = 46902 WHERE (`entry` = 31029);

DELETE FROM `creature_template_addon` WHERE (`entry` = 31029);
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(31029, 0, 0, 50331648, 0, 0, 3, '58102');

DELETE FROM `creature_summon_groups` WHERE (`summonerId` = 31029) AND (`summonerType` = 0);
INSERT INTO `creature_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `summonType`, `summonTime`, `Comment`) VALUES
(31029, 0, 0, 31050, 7097.2925, 4416.5806, 831.8486, 4.485496, 8, 0, 'Possessed Vardmadra - Group 0 - Safirdrang'),
(31029, 0, 1, 31030, 7108.2295, 4428.539, 837.9857, 4.556786, 8, 0, 'Possessed Vardmadra - Group 1 - Balargarde Elite'),
(31029, 0, 2, 31030, 7092.1455, 4431.81, 836.628, 4.354050, 8, 0, 'Possessed Vardmadra - Group 2 - Balargarde Elite'),
(31029, 0, 3, 31030, 7118.4204, 4432.5977, 837.95544, 4.707606, 8, 0, 'Possessed Vardmadra - Group 3 - Balargarde Elite'),
(31029, 0, 4, 31030, 7083.883, 4438.466, 834.9834, 1.284262, 8, 0, 'Possessed Vardmadra - Group 4 - Balargarde Elite'),
(31029, 0, 5, 31030, 7111.272, 4445.1714, 838.50653, 4.266037, 8, 0, 'Possessed Vardmadra - Group 5 - Balargarde Elite'),
(31029, 0, 6, 31030, 7095.5024, 4448.508, 837.2615, 3.464866, 8, 0, 'Possessed Vardmadra - Group 6 - Balargarde Elite');
-- Balargarde Elite (Entry 31030)
UPDATE `creature_template` SET `ScriptName` = 'npc_bansheesrevenge_elite', `unit_flags` = `unit_flags`|768, `VerifiedBuild` = 46902 WHERE (`entry` = 31030);

UPDATE `creature_template_addon` SET `bytes1` = 50331648 WHERE (`entry` = 31030);

DELETE FROM `waypoint_data` WHERE (`id` BETWEEN 3103001 AND 3103006);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(3103001, 1, 7106.6772, 4418.644, 890.25555, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103001, 2, 7105.1323, 4316.933, 890.25555, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103002, 1, 7088.7065, 4422.6274, 890.45074, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103002, 2, 7042.402, 4334.1953, 890.45074, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103003, 1, 7118.3394, 4415.6523, 891.2397, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103003, 2, 7116.4233, 4360.689, 891.2397, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103004, 1, 7084.1245, 4439.286, 835.0841, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103004, 2, 7078.1157, 4422.1025, 891.00055, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103004, 3, 7052.6484, 4376.112, 891.00055, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103005, 1, 7097.1934, 4415.753, 886.41986, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103005, 2, 7091.205, 4393.4727, 886.41986, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103006, 1, 7052.521, 4434.108, 838.8722, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103006, 2, 7003.175, 4398.9287, 844.0392, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103006, 3, 6988.518, 4335.1104, 856.90015, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103006, 4, 7018.119, 4279.6294, 875.78845, NULL, 0, 0, 1, 1, 0, 100, 0),
(3103006, 5, 7067.4746, 4300.5127, 892.5076, NULL, 0, 0, 1, 1, 0, 100, 0);
-- Safirdrang (Entry 31050)
UPDATE `creature_template` SET `ScriptName` = 'npc_bansheesrevenge_safirdrang', `speed_walk` = 6, `speed_run` = 3.14286, `unit_flags` = `unit_flags`|256, `VerifiedBuild` = 46902 WHERE (`entry` = 31050);

UPDATE `creature_template` SET `ManaModifier` = 2 WHERE (`entry` = 31050);

UPDATE `creature_template_addon` SET `bytes1` = 50331648 WHERE (`entry` = 31050);

DELETE FROM `npc_spellclick_spells` WHERE (`npc_entry` = 31050);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(31050, 46598, 1, 0);

DELETE FROM `vehicle_template_accessory` WHERE (`entry` = 31050);
INSERT INTO `vehicle_template_accessory` (`entry`, `accessory_entry`, `seat_id`, `minion`, `description`, `summontype`, `summontimer`) VALUES
(31050, 31016, 0, 0, 'Safirdrang - Overthane Balargarde', 8, 0);

DELETE FROM `vehicle_seat_addon` WHERE (`SeatEntry` = 2423);
INSERT INTO `vehicle_seat_addon` (`SeatEntry`, `SeatOrientation`, `ExitParamX`, `ExitParamY`, `ExitParamZ`, `ExitParamO`, `ExitParamValue`) VALUES
(2423, 0, 7089.222, 4354.0015, 871.7763, 4.563851, 2);

DELETE FROM `waypoint_data` WHERE (`id` IN (3105000, 3105001));
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(3105000, 1, 7097.8765, 4416.2935, 832.2352, NULL, 0, 0, 1, 0, 0, 100, 0),
(3105000, 2, 7096.6704, 4412.85, 892.09625, NULL, 0, 0, 1, 0, 0, 100, 0),
(3105000, 3, 7083.7197, 4365.534, 886.1511, NULL, 0, 0, 1, 0, 0, 100, 0),
(3105001, 1, 7053.9365, 4377.317, 901.5513, NULL, 33, 0, 1, 1, 0, 100, 0),
(3105001, 2, 7020.9126, 4415.733, 938.7733, NULL, 33, 0, 1, 1, 0, 100, 0),
(3105001, 3, 7014.4907, 4475.2275, 933.1346, NULL, 33, 0, 1, 1, 0, 100, 0),
(3105001, 4, 7053.163, 4507.731, 899.1902, NULL, 33, 0, 1, 1, 0, 100, 0);
-- Safirdrang's Chill Target (Entry 31077)
UPDATE `creature_template` SET `AIName` = 'SmartAI', `unit_flags` = `unit_flags`|33555200, `VerifiedBuild` = 46902 WHERE (`entry` = 31077);

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 31077) AND (`source_type` = 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(31077, 0, 0, 0, 8, 0, 100, 0, 4020, 0, 0, 0, 0, 0, 11, 4307, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Safirdrang\'s Chill Target - On Spellhit \'Safirdrang\'s Chill\' - Cast \'Safirdrang\'s Chill\'');

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13) AND (`SourceEntry` = 4020);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 4020, 0, 0, 31, 0, 3, 31077, 0, 0, 0, 0, '', 'Safirdrang\'s Chill - Target Safirdrang\'s Chill Target');

DELETE FROM `spell_script_names` WHERE (`spell_id` = 4307);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(4307, 'spell_safirdrangs_chill_aura');

UPDATE `creature` SET `wander_distance` = 0, `MovementType` = 0, `VerifiedBuild` = 46902 WHERE (`id` = 31077) AND (`guid` IN (122466, 122467, 122468, 122469, 122470, 122471, 122472, 122475, 122476, 122477, 122478, 122479, 122480, 122481));

DELETE FROM `creature` WHERE (`guid` BETWEEN 100236 AND 100239) AND (`id` = 31077);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`) VALUES
(100236, 31077, 571, 0, 0, 1, 1, 0, 7105.507, 4331.751, 871.8961, 5.270894, 300, 0, 0, 42, 0, 0, 0, 0, 0, '', 46902),
(100237, 31077, 571, 0, 0, 1, 1, 0, 7097.221, 4343.9087, 871.829, 4.241150, 300, 0, 0, 42, 0, 0, 0, 0, 0, '', 46902),
(100238, 31077, 571, 0, 0, 1, 1, 0, 7107.956, 4349.7563, 872.16595, 3.316126, 300, 0, 0, 42, 0, 0, 0, 0, 0, '', 46902),
(100239, 31077, 571, 0, 0, 1, 1, 0, 7103.3496, 4365.286, 872.24963, 2.792527, 300, 0, 0, 42, 0, 0, 0, 0, 0, '', 46902);
-- The Lich King (Entry 31083)
UPDATE `creature_template` SET `ScriptName` = 'npc_bansheesrevenge_lich_king', `unit_flags` = `unit_flags`|768, `VerifiedBuild` = 46902 WHERE (`entry` = 31083);
-- Lady Nightswood (Entry 31087)
UPDATE `creature_template` SET `ScriptName` = 'npc_bansheesrevenge_nightswood', `unit_flags` = `unit_flags`|768, `VerifiedBuild` = 46902 WHERE (`entry` = 31087);

DELETE FROM `spell_script_names` WHERE (`spell_id` = 58359);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(58359, 'spell_summon_lady_nightswood');

DELETE FROM `creature_text` WHERE (`CreatureID` = 31087);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(31087, 0, 0, '%s smiles and flies off to return to possessing The Bone Witch.', 16, 0, 100, 0, 0, 0, 31697, 0, 'Lady Nightswood');

DELETE FROM `waypoint_data` WHERE (`id` = 3108700);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(3108700, 1, 7082.3735, 4283.685, 878.2528, NULL, 0, 0, 1, 1, 0, 100, 0),
(3108700, 2, 7093.2686, 4251.247, 855.1418, NULL, 0, 0, 1, 1, 0, 100, 0);
