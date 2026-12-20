-- DB update 2026_12_20_10 -> 2026_12_20_11
-- Vengeance Landing coast (Howling Fjord): Fjord Crows and Wild Worgs scavenging the Alliance and Forsaken corpses,
-- from WotLK Classic (3.4.x) and Retail (9.1.5, 12.0.1) sniffs.

-- Alliance Corpse 24009 / Forsaken Corpse 24010: in every sniffed create they play dead with Permanent Feign Death
-- (29266), stand state 0, sheath state 1, unit_flags2 2049 and no weapons, not with the dead stand state and emote.
-- Burn Body makes the corpse cast Fallen Combatant Credit (43297) on the burner, which credits the group, and it
-- despawns about 18 s later (16.8-19.3 s, 146 burns); it is back about 30 s after that (first CO2 47-53 s after the
-- burn). 23 spots, all seen as CO2: AC had 19, the four new ones are three Alliance and one Forsaken corpse.
UPDATE `creature_template` SET `unit_flags2`=2049, `VerifiedBuild`=54261 WHERE `entry` IN (24009, 24010); -- (was 2048)
DELETE FROM `creature_template_addon` WHERE `entry` IN (24009, 24010);
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(24009, 0, 0, 0, 1, 0, 0, '29266'), -- Alliance Corpse (was bytes1 7, bytes2 0, emote 65)
(24010, 0, 0, 0, 1, 0, 0, '29266'); -- Forsaken Corpse (was bytes1 7, bytes2 0, emote 65)
DELETE FROM `creature_equip_template` WHERE `CreatureID` IN (24009, 24010) AND `ID`=1;
INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`, `ItemID2`, `ItemID3`, `VerifiedBuild`) VALUES
(24009, 1, 0, 0, 0, 52237), -- Alliance Corpse (was 1899, 1984)
(24010, 1, 0, 0, 0, 52237); -- Forsaken Corpse (was 25160)
UPDATE `creature` SET `position_x`=1870.1619, `position_y`=-5918.999, `position_z`=6.8383, `orientation`=1.2741, `spawntimesecs`=30, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24009 AND `guid`=114782; -- Alliance Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1818.4479, `position_y`=-5906.8735, `position_z`=6.4703, `orientation`=0.2618, `spawntimesecs`=30, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24010 AND `guid`=114783; -- Forsaken Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1842.9015, `position_y`=-5919.4795, `position_z`=6.693, `orientation`=0.2967, `spawntimesecs`=30, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24010 AND `guid`=114784; -- Forsaken Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1905.3405, `position_y`=-5931.7134, `position_z`=5.5385, `orientation`=1.7453, `spawntimesecs`=30, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24009 AND `guid`=114785; -- Alliance Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1885.3683, `position_y`=-5951.13, `position_z`=8.8005, `orientation`=5.5327, `spawntimesecs`=30, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24009 AND `guid`=114786; -- Alliance Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1737.2815, `position_y`=-5994.711, `position_z`=7.2651, `orientation`=2.8274, `spawntimesecs`=30, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24009 AND `guid`=114787; -- Alliance Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1749.398, `position_y`=-5936.7764, `position_z`=6.7691, `orientation`=6.2308, `spawntimesecs`=30, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24009 AND `guid`=114788; -- Alliance Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1722.7764, `position_y`=-5906.397, `position_z`=7.222, `orientation`=1.2915, `spawntimesecs`=30, `VerifiedBuild`=46368, `CreateObject`=2 WHERE `id`=24010 AND `guid`=114789; -- Forsaken Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1757.0316, `position_y`=-5972.5005, `position_z`=6.074, `orientation`=5.8643, `spawntimesecs`=30, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24009 AND `guid`=114790; -- Alliance Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1784.7418, `position_y`=-5917.284, `position_z`=7.1095, `orientation`=0.2269, `spawntimesecs`=30, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24009 AND `guid`=114791; -- Alliance Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1832.9902, `position_y`=-5890.447, `position_z`=7.0496, `orientation`=3.2812, `spawntimesecs`=30, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24010 AND `guid`=114792; -- Forsaken Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1770.2363, `position_y`=-5896.441, `position_z`=6.8042, `orientation`=3.4907, `spawntimesecs`=30, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24009 AND `guid`=114793; -- Alliance Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1765.6658, `position_y`=-5876.804, `position_z`=7.6377, `orientation`=0.6283, `spawntimesecs`=30, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24010 AND `guid`=114794; -- Forsaken Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1769.0156, `position_y`=-6004.4062, `position_z`=6.6024, `orientation`=1.9373, `spawntimesecs`=30, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24009 AND `guid`=114795; -- Alliance Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1809.7318, `position_y`=-5856.5825, `position_z`=5.1626, `orientation`=0.1222, `spawntimesecs`=30, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24010 AND `guid`=114796; -- Forsaken Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1748.7968, `position_y`=-5917.129, `position_z`=6.6571, `orientation`=4.6775, `spawntimesecs`=30, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24009 AND `guid`=114797; -- Alliance Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1697.6697, `position_y`=-5940.516, `position_z`=6.958, `orientation`=3.8746, `spawntimesecs`=30, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24009 AND `guid`=114798; -- Alliance Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1802.1243, `position_y`=-5970.229, `position_z`=7.6505, `orientation`=0.0175, `spawntimesecs`=30, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24010 AND `guid`=114799; -- Forsaken Corpse (was spawntimesecs 60)
UPDATE `creature` SET `position_x`=1701.7662, `position_y`=-5925.273, `position_z`=6.3428, `orientation`=3.543, `spawntimesecs`=30, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24010 AND `guid`=114800; -- Forsaken Corpse (was spawntimesecs 60)
DELETE FROM `creature` WHERE `guid` IN (52687, 52688, 52689, 52690) AND `id` IN (24009, 24010);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52687, 24009, 571, 0, 0, 1, 1, 1, 1728.4572, -5945.8633, 5.2827, 4.9742, 30, 0, 0, 4979, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Alliance Corpse
(52688, 24009, 571, 0, 0, 1, 1, 1, 1845.9263, -5943.2256, 8.4566, 4.5553, 30, 0, 0, 4979, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Alliance Corpse
(52689, 24009, 571, 0, 0, 1, 1, 1, 1865.6884, -5988.6035, 8.5626, 0.7679, 30, 0, 0, 4979, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Alliance Corpse
(52690, 24010, 571, 0, 0, 1, 1, 1, 1859.0935, -5969.6313, 10.1651, 1.693, 30, 0, 0, 9958, 0, 0, 0, 0, 0, '', 54261, 2, NULL); -- Forsaken Corpse

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (24009, 24010) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24009, 0, 0, 1, 8, 0, 100, 0, 42793, 0, 20000, 20000, 0, 0, 11, 43297, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Alliance Corpse - On Spellhit ''Burn Body'' - Cast ''Fallen Combatant Credit'''),
(24009, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Alliance Corpse - On Spellhit ''Burn Body'' - Despawn In 18000 ms'),
(24010, 0, 0, 1, 8, 0, 100, 0, 42793, 0, 20000, 20000, 0, 0, 11, 43297, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Corpse - On Spellhit ''Burn Body'' - Cast ''Fallen Combatant Credit'''),
(24010, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Corpse - On Spellhit ''Burn Body'' - Despawn In 18000 ms');

-- Burn Body summons its fire (Small Chapel Fire 182071) at the nearest corpse its effect 0 target search finds. The
-- search checked the caster (ConditionTarget 1), so it never found one and the fire landed in front of the player;
-- every sniffed Burn Body destination is a corpse spot.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=42793 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 42793, 0, 0, 31, 0, 3, 24009, 0, 0, 0, 0, '', 'Burn Body - Fire on the nearest Alliance Corpse'),
(13, 1, 42793, 0, 1, 31, 0, 3, 24010, 0, 0, 0, 0, '', 'Burn Body - or Forsaken Corpse');

-- Wild Worg 24128: wanders around its spawn point (90% of its moves end within 15-20 yd). Every so often it walks to
-- a corpse (63-145 s between meals, median 91 s), waits about 4 s, eats for 11.3 s (emote state 416; 129 of 253 meals
-- lasted 11.3 s) and walks straight back to its spawn point, facing its spawn orientation. It picks the nearest
-- corpse most of the time; from where it starts the walk that corpse is 17 yd away (median, 90% within 29 yd), and two
-- spawn points are 31 yd from their nearest corpse, hence the 35 yd search. A random Alliance or Forsaken corpse
-- script runs; one with no corpse of its kind in range does nothing, which the shorter timer makes up for.
-- It stops at the edge of the body, 2.5 yd from its centre (corpse combat reach 1.5 plus contact distance 1). Phase 1
-- lets it pick a corpse; it is in phase 2 from its arrival at the corpse until it is home again (or reset).
-- Spawns: the spot each walk home ends at; Retail CO2s confirm all 11 (AC had 9). Powerful Bite: first cast
-- 1-13 s into the fight, then every 10-13 s (WotLK Classic and Retail).
UPDATE `creature_template` SET `AIName`='SmartAI', `flags_extra`=`flags_extra`|134217728 WHERE `entry`=24128; -- CREATURE_FLAG_EXTRA_DONT_OVERRIDE_ENTRY_SAI
UPDATE `creature` SET `position_x`=1797.2562, `position_y`=-5828.2344, `position_z`=3.6347, `orientation`=0.0524, `wander_distance`=18, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24128 AND `guid`=101979; -- Wild Worg (was wander 5)
UPDATE `creature` SET `position_x`=1852.8158, `position_y`=-5935.6, `position_z`=7.6563, `orientation`=3.2114, `wander_distance`=18, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24128 AND `guid`=101997; -- Wild Worg (was wander 5)
UPDATE `creature` SET `position_x`=1710.8279, `position_y`=-5884.0957, `position_z`=6.726, `orientation`=5.8643, `wander_distance`=18, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24128 AND `guid`=101998; -- Wild Worg (was wander 5)
UPDATE `creature` SET `position_x`=1712.248, `position_y`=-5912.373, `position_z`=7.1654, `orientation`=6.1087, `wander_distance`=18, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24128 AND `guid`=101999; -- Wild Worg (was wander 5)
UPDATE `creature` SET `position_x`=1794.3694, `position_y`=-5902.4136, `position_z`=7.4695, `orientation`=5.1836, `wander_distance`=18, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24128 AND `guid`=102000; -- Wild Worg (was wander 5)
UPDATE `creature` SET `position_x`=1751.6897, `position_y`=-5994.6724, `position_z`=7.1789, `orientation`=0.5236, `wander_distance`=18, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24128 AND `guid`=102001; -- Wild Worg (was wander 5)
UPDATE `creature` SET `position_x`=1743.8606, `position_y`=-5855.0156, `position_z`=6.8672, `orientation`=1.4835, `wander_distance`=18, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24128 AND `guid`=102003; -- Wild Worg (was wander 5)
UPDATE `creature` SET `position_x`=1828.346, `position_y`=-5878.184, `position_z`=7.6182, `orientation`=0.9599, `wander_distance`=18, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24128 AND `guid`=102004; -- Wild Worg (was wander 5)
UPDATE `creature` SET `position_x`=1741.0292, `position_y`=-5914.329, `position_z`=5.8689, `orientation`=5.7421, `wander_distance`=18, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24128 AND `guid`=102005; -- Wild Worg (was wander 5)
DELETE FROM `creature_addon` WHERE `guid`=102003; -- Wild Worg (was 416, eating all the time)
DELETE FROM `creature` WHERE `guid` IN (52685, 52686) AND `id`=24128;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52685, 24128, 571, 0, 0, 1, 1, 0, 1757.1953, -5949.5664, 5.2601, 2.9496, 300, 18, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Wild Worg
(52686, 24128, 571, 0, 0, 1, 1, 0, 1776.62, -5877.579, 7.1739, 5.8992, 300, 18, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL); -- Wild Worg

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (24128) AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-52685, -52686, -101979, -101997, -101998, -101999, -102000, -102001, -102003, -102004, -102005) AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2412800, 2412801, 2412802, 2412803) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24128, 0, 0, 0, 0, 0, 100, 0, 1000, 13000, 10000, 13000, 0, 0, 11, 48287, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - In Combat - Cast ''Powerful Bite'''),
(24128, 0, 1, 0, 1, 1, 100, 0, 10000, 80000, 30000, 80000, 0, 0, 87, 2412800, 2412801, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - Out of Combat - Run Random Script (Phase 1)'),
(24128, 0, 2, 0, 34, 0, 100, 0, 8, 1, 0, 0, 0, 0, 80, 2412802, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - On Point 1 Reached - Run Script'),
(24128, 0, 3, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2412803, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - On Aggro - Run Script'),
(24128, 0, 4, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - On Reset - Set Event Phase 1'),
(24128, 0, 5, 0, 34, 0, 100, 0, 8, 2, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - On Point 2 Reached - Set Event Phase 1'),
(2412800, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - Actionlist - Set Walk'),
(2412800, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 1, 0, 0, 19, 24009, 35, 0, 0, 0, 0, 0, 0, 'Wild Worg - Actionlist - Move To Closest Creature ''Alliance Corpse'''),
(2412801, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - Actionlist - Set Walk'),
(2412801, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 1, 0, 0, 19, 24010, 35, 0, 0, 0, 0, 0, 0, 'Wild Worg - Actionlist - Move To Closest Creature ''Forsaken Corpse'''),
(2412802, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - Actionlist - Set Event Phase 2'),
(2412802, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 16000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - Actionlist - Pause Movement'),
(2412802, 9, 2, 0, 0, 0, 100, 0, 4000, 4000, 0, 0, 0, 0, 17, 416, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - Actionlist - Set Emote State 416'),
(2412802, 9, 3, 0, 0, 0, 100, 0, 11300, 11300, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - Actionlist - Set Emote State 0'),
(2412802, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - Actionlist - Do Action 1'),
(2412803, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Worg - Actionlist - Set Emote State 0'),
(-102005, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1741.0292, -5914.329, 5.8689, 5.7421, 'Wild Worg - On Action 1 Done - Move To Spawn Point'),
(-102004, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1828.346, -5878.184, 7.6182, 0.9599, 'Wild Worg - On Action 1 Done - Move To Spawn Point'),
(-102003, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1743.8606, -5855.0156, 6.8672, 1.4835, 'Wild Worg - On Action 1 Done - Move To Spawn Point'),
(-102001, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1751.6897, -5994.6724, 7.1789, 0.5236, 'Wild Worg - On Action 1 Done - Move To Spawn Point'),
(-102000, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1794.3694, -5902.4136, 7.4695, 5.1836, 'Wild Worg - On Action 1 Done - Move To Spawn Point'),
(-101999, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1712.248, -5912.373, 7.1654, 6.1087, 'Wild Worg - On Action 1 Done - Move To Spawn Point'),
(-101998, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1710.8279, -5884.0957, 6.726, 5.8643, 'Wild Worg - On Action 1 Done - Move To Spawn Point'),
(-101997, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1852.8158, -5935.6, 7.6563, 3.2114, 'Wild Worg - On Action 1 Done - Move To Spawn Point'),
(-101979, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1797.2562, -5828.2344, 3.6347, 0.0524, 'Wild Worg - On Action 1 Done - Move To Spawn Point'),
(-52686, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1776.62, -5877.579, 7.1739, 5.8992, 'Wild Worg - On Action 1 Done - Move To Spawn Point'),
(-52685, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 1757.1953, -5949.5664, 5.2601, 2.9496, 'Wild Worg - On Action 1 Done - Move To Spawn Point');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=2 AND `SourceEntry`=24128 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 2, 24128, 0, 0, 29, 1, 24009, 35, 0, 0, 0, 0, '', 'Wild Worg - Run random script only with an Alliance Corpse within 35 yd'),
(22, 2, 24128, 0, 1, 29, 1, 24010, 35, 0, 0, 0, 0, '', 'Wild Worg - or a Forsaken Corpse within 35 yd');

-- Fjord Crow 23945: each flies its own cyclic loop at run speed (the creation spline every sighting carries; 15 loops,
-- AC had 14 crows on random movement). Every so often one leaves its loop, flies at walk speed to a corpse and hovers
-- beside it, pecks once (one-shot emote 35, 1.7 s after arriving, in all 33 visits) and rejoins its loop 33-35 s
-- after arriving; visits start 34-131 s apart. From where it leaves the loop the corpse is 33 yd away (median,
-- 3D), hence the 40 yd search. Spawns: the CO2 point each loop spline starts at. Eye Peck: first cast 2-13 s into the
-- fight, then every 2-10 s. The visit script runs until the crow rejoins its loop, so no new visit starts meanwhile.
DELETE FROM `creature` WHERE `guid`=52684 AND `id`=23945;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52684, 23945, 571, 0, 0, 1, 1, 0, 1797.1583, -6023.268, 7.2945, 3.664, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 50664, 2, NULL); -- Fjord Crow
UPDATE `creature` SET `position_x`=1723.0382, `position_y`=-5827.8716, `position_z`=63.9853, `orientation`=5.5262, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108143; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1731.503, `position_y`=-5841.164, `position_z`=5.6427, `orientation`=6.1573, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108144; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1767.3654, `position_y`=-6010.904, `position_z`=7.0276, `orientation`=6.022, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108153; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1838.8541, `position_y`=-5965.6025, `position_z`=54.4393, `orientation`=0.4509, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108157; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1834.4913, `position_y`=-5929.9653, `position_z`=15.5002, `orientation`=4.3403, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108159; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1831.5491, `position_y`=-6054.3354, `position_z`=8.9694, `orientation`=1.7965, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108160; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1743.5756, `position_y`=-5951.349, `position_z`=10.2631, `orientation`=4.6378, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108161; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1709.2604, `position_y`=-5893.0312, `position_z`=51.2792, `orientation`=6.1179, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=46158, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108163; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1786.849, `position_y`=-5913.6196, `position_z`=9.6369, `orientation`=2.5445, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108164; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1862.3055, `position_y`=-5953.9688, `position_z`=8.3572, `orientation`=3.8728, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108165; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1705.8083, `position_y`=-5863.3813, `position_z`=6.0488, `orientation`=0.2226, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108166; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1735.3351, `position_y`=-6000.0503, `position_z`=44.1362, `orientation`=0.5903, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108167; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1827.4497, `position_y`=-5871.7812, `position_z`=16.4827, `orientation`=3.95, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108168; -- Fjord Crow (was wander 20)
UPDATE `creature` SET `position_x`=1723.8577, `position_y`=-5899.7603, `position_z`=14.0425, `orientation`=0.9935, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23945 AND `guid`=108169; -- Fjord Crow (was wander 20)
DELETE FROM `creature_addon` WHERE `guid` IN (52684, 108143, 108144, 108153, 108157, 108159, 108160, 108161, 108163, 108164, 108165, 108166, 108167, 108168, 108169);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(52684, 526840, 0, 0, 1, 0, 0, ''),
(108143, 1081430, 0, 0, 1, 0, 0, ''),
(108144, 1081440, 0, 0, 1, 0, 0, ''),
(108153, 1081530, 0, 0, 1, 0, 0, ''),
(108157, 1081570, 0, 0, 1, 0, 0, ''),
(108159, 1081590, 0, 0, 1, 0, 0, ''),
(108160, 1081600, 0, 0, 1, 0, 0, ''),
(108161, 1081610, 0, 0, 1, 0, 0, ''),
(108163, 1081630, 0, 0, 1, 0, 0, ''),
(108164, 1081640, 0, 0, 1, 0, 0, ''),
(108165, 1081650, 0, 0, 1, 0, 0, ''),
(108166, 1081660, 0, 0, 1, 0, 0, ''),
(108167, 1081670, 0, 0, 1, 0, 0, ''),
(108168, 1081680, 0, 0, 1, 0, 0, ''),
(108169, 1081690, 0, 0, 1, 0, 0, '');
DELETE FROM `waypoint_data` WHERE `id` IN (526840, 1081430, 1081440, 1081530, 1081570, 1081590, 1081600, 1081610, 1081630, 1081640, 1081650, 1081660, 1081670, 1081680, 1081690);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(526840, 1, 1781.4344, -6032.3223, 12.1605, NULL, 0, 0, 1, 1, 0, 100, 0),
(526840, 2, 1764.042, -6036.658, 12.1605, NULL, 0, 0, 1, 1, 0, 100, 0),
(526840, 3, 1744.3782, -6020.791, 15.6883, NULL, 0, 0, 1, 1, 0, 100, 0),
(526840, 4, 1759.9329, -5976.3013, 20.1049, NULL, 0, 0, 1, 1, 0, 100, 0),
(526840, 5, 1794.868, -5980.198, 29.0216, NULL, 0, 0, 1, 1, 0, 100, 0),
(526840, 6, 1815.5719, -5993.727, 32.8272, NULL, 0, 0, 1, 1, 0, 100, 0),
(526840, 7, 1811.5709, -6016.9927, 12.1605, NULL, 0, 0, 1, 1, 0, 100, 0),
(526840, 8, 1798.3131, -6025.5225, 12.1605, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 1, 1738.0426, -5842.0454, 79.9239, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 2, 1755.8629, -5869.2466, 90.035, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 3, 1770.2634, -5900.2217, 91.7573, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 4, 1755.4797, -5920.6587, 87.1461, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 5, 1737.0912, -5921.499, 74.3684, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 6, 1713.8685, -5889.875, 59.7017, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 7, 1707.9937, -5842.9736, 44.4517, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 8, 1739.7324, -5812.7847, 35.3406, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 9, 1774.7543, -5812.9795, 35.3406, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 10, 1802.1459, -5828.509, 35.3406, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 11, 1817.2008, -5848.972, 21.6739, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 12, 1821.4635, -5862.2197, 17.4239, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 13, 1810.8218, -5887.364, 16.3433, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 14, 1792.4454, -5888.393, 18.2044, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 15, 1767.026, -5882.8774, 20.6489, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 16, 1739.9105, -5869.371, 34.1489, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 17, 1707.4606, -5849.1626, 65.2044, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 18, 1696.562, -5836.518, 79.1489, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 19, 1689.0999, -5813.774, 79.1489, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 20, 1706.5199, -5800.823, 79.1489, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 21, 1726.7651, -5814.766, 79.1489, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081430, 22, 1734.6409, -5827.966, 79.1489, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 1, 1754.3856, -5844.061, 11.6789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 2, 1763.9626, -5842.793, 13.7067, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 3, 1788.7874, -5837.553, 13.7067, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 4, 1814.1194, -5849.518, 13.7067, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 5, 1843.4629, -5871.5483, 23.6511, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 6, 1874.1094, -5888.4595, 23.6511, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 7, 1887.2609, -5904.7437, 23.6511, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 8, 1884.4084, -5933.902, 23.6511, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 9, 1868.0767, -5941.0376, 23.6511, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 10, 1853.4581, -5937.21, 23.6511, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 11, 1828.2955, -5912.031, 21.5122, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 12, 1807.5767, -5882.792, 21.3178, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 13, 1769.4023, -5883.362, 17.2067, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 14, 1737.7021, -5864.756, 12.3178, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081440, 15, 1745.2577, -5847.689, 12.2344, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 1, 1785.2955, -6015.696, 13.214, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 2, 1809.4036, -6024.2915, 14.6408, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 3, 1831.3451, -6019.988, 17.1686, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 4, 1848.3798, -5997.679, 12.9186, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 5, 1845.4045, -5974.462, 12.9186, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 6, 1826.1217, -5953.1113, 11.8908, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 7, 1798.4662, -5942.8203, 14.3074, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 8, 1773.0234, -5952.4326, 14.5297, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 9, 1767.4457, -5976.824, 17.5574, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 10, 1787.316, -6000.5156, 24.0574, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 11, 1821.3242, -5998.787, 25.7241, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 12, 1827.069, -5966.253, 12.9186, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 13, 1817.9211, -5925.9487, 12.9186, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 14, 1786.4832, -5919.94, 12.9186, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 15, 1770.7745, -5934.3027, 12.9186, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 16, 1776.0431, -5970.6665, 12.9186, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 17, 1800.6333, -5982.743, 12.9186, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 18, 1827.4701, -5972.2456, 15.9741, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 19, 1848.4308, -5944.668, 17.7519, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 20, 1847.4894, -5914.517, 19.5852, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 21, 1833.5697, -5894.481, 24.3969, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 22, 1813.0752, -5882.202, 25.1191, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 23, 1783.377, -5885.6826, 25.1191, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 24, 1762.7358, -5915.4375, 25.1191, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 25, 1756.1744, -5942.4653, 22.6746, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 26, 1761.1962, -5974.324, 19.4524, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081530, 27, 1764.8082, -5996.3696, 15.9247, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 1, 1842.9545, -5963.617, 56.4253, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 2, 1840.9166, -5925.6553, 41.0087, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 3, 1826.6805, -5890.358, 25.092, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 4, 1805.5781, -5868.823, 17.7309, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 5, 1793.9469, -5869.3096, 17.9254, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 6, 1782.5126, -5879.542, 20.5365, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 7, 1782.0957, -5892.3345, 21.3698, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 8, 1790.6448, -5911.5903, 21.092, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 9, 1810.9537, -5936.142, 27.4809, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 10, 1830.4395, -5953.158, 35.9531, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 11, 1861.9801, -5971.2065, 49.0087, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 12, 1900.5024, -6001.6177, 52.0087, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 13, 1921.5504, -6034.05, 57.9531, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 14, 1919.5935, -6059.0635, 62.5642, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 15, 1910.1682, -6073.116, 65.3698, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 16, 1892.9581, -6074.357, 65.6754, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 17, 1881.4763, -6070.1016, 63.9254, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 18, 1874.849, -6064.4434, 60.5087, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 19, 1870.6615, -6056.6953, 57.9531, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 20, 1869.2017, -6046.2524, 57.9531, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 21, 1868.4171, -6029.9204, 57.9531, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 22, 1866.4288, -6021.896, 57.9531, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 23, 1862.8937, -6009.511, 57.9531, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 24, 1853.0837, -5989.7607, 57.9531, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081570, 25, 1849.0853, -5980.7627, 57.9531, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 1, 1830.1671, -5941.0444, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 2, 1813.2802, -5948.9717, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 3, 1804.4401, -5960.4434, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 4, 1782.444, -5975.294, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 5, 1762.0424, -5975.969, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 6, 1736.7332, -5962.9873, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 7, 1706.2524, -5954.7715, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 8, 1684.7129, -5970.041, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 9, 1679.5448, -5991.5586, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 10, 1695.2471, -6002.5264, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 11, 1716.4423, -6004.625, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 12, 1728.5948, -5997.7993, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 13, 1761.7902, -5982.9478, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 14, 1788.0436, -5979.6353, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 15, 1834.0856, -5985.302, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 16, 1847.3405, -5982.546, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 17, 1857.2457, -5975.5586, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 18, 1860.6344, -5952.0293, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081590, 19, 1842.5747, -5939.03, 21.4227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081600, 1, 1828.7107, -6041.9766, 18.3803, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081600, 2, 1790.4188, -6014.8623, 18.3803, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081600, 3, 1767.0455, -5971.4194, 26.6303, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081600, 4, 1769.6587, -5945.2656, 28.6581, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081600, 5, 1799.759, -5956.335, 26.4081, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081600, 6, 1829.8909, -5980.739, 20.9359, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081600, 7, 1856.7283, -6018.083, 18.3803, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081600, 8, 1862.548, -6037.2114, 18.3803, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081600, 9, 1854.409, -6048.04, 18.3803, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081600, 10, 1839.9158, -6046.515, 17.9714, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 1, 1742.9419, -5959.833, 11.7099, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 2, 1736.7004, -5975.6763, 13.6096, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 3, 1719.3423, -5988.6206, 13.9915, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 4, 1698.6117, -5991.347, 15.436, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 5, 1683.7838, -5978.3223, 16.9082, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 6, 1683.4763, -5953.2754, 20.4638, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 7, 1683.5288, -5939.173, 23.3526, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 8, 1683.7194, -5912.9604, 26.8249, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 9, 1689.6603, -5893.151, 26.5193, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 10, 1702.5137, -5882.8345, 28.9082, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 11, 1718.583, -5877.8877, 34.8526, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 12, 1741.6011, -5875.711, 36.9637, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 13, 1781.1615, -5877.362, 36.9637, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 14, 1805.4991, -5864.737, 36.9637, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 15, 1806.415, -5833.395, 36.9637, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 16, 1785.3224, -5815.83, 36.9637, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 17, 1740.1952, -5821.47, 32.436, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 18, 1722.8448, -5860.178, 25.5193, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 19, 1732.2412, -5891.5576, 17.7415, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 20, 1747.7977, -5926.113, 12.1027, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081610, 21, 1746.9459, -5946.898, 11.7693, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 1, 1726.2139, -5895.86, 58.3016, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 2, 1766.3618, -5902.586, 58.3016, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 3, 1808.4755, -5912.897, 58.3016, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 4, 1835.293, -5935.789, 26.996, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 5, 1840.2595, -5969.636, 20.3293, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 6, 1819.5682, -6000.028, 20.496, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 7, 1779.6327, -5999.6274, 20.2182, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 8, 1743.9208, -5992.751, 40.496, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 9, 1705.9958, -5979.181, 69.9782, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 10, 1678.3168, -5963.596, 72.3949, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 11, 1663.997, -5934.412, 68.9227, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 12, 1674.2145, -5898.2837, 61.0893, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081630, 13, 1702.0635, -5891.933, 58.6726, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 1, 1782.442, -5910.6235, 11.1014, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 2, 1771.1354, -5901.194, 11.1014, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 3, 1759.6997, -5880.4507, 11.1014, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 4, 1755.855, -5856.9756, 11.1014, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 5, 1765.8635, -5839.694, 11.1014, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 6, 1791.245, -5834.0327, 11.1014, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 7, 1807.6019, -5841.024, 11.1014, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 8, 1824.0912, -5865.0156, 11.1014, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 9, 1837.6975, -5901.2334, 11.1014, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 10, 1835.6111, -5934.6445, 11.657, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 11, 1839.2773, -5961.4946, 11.8792, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 12, 1847.4922, -5975.6016, 12.1292, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 13, 1851.1033, -5988.475, 12.8792, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 14, 1861.5602, -6000.432, 14.907, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 15, 1885.4369, -6008.899, 19.4735, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 16, 1911.2739, -5993.772, 24.1124, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 17, 1918.0167, -5974.5728, 20.2791, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 18, 1914.0938, -5963.3105, 12.6957, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 19, 1909.2778, -5954.8994, 12.2791, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 20, 1894.8954, -5948.164, 11.8069, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 21, 1865.5753, -5944.001, 12.168, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 22, 1845.7213, -5939.8403, 12.1402, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081640, 23, 1809.9119, -5928.011, 13.1957, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 1, 1847.7145, -5967.0596, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 2, 1827.8359, -5972.0454, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 3, 1812.559, -5978.6577, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 4, 1787.8123, -5984.0586, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 5, 1770.1007, -5983.982, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 6, 1736.0974, -5983.6885, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 7, 1715.1431, -5992.873, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 8, 1701.7496, -5998.4834, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 9, 1682.9042, -5994.2812, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 10, 1675.3698, -5965.318, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 11, 1682.4952, -5937.5728, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 12, 1698.4888, -5927.7266, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 13, 1730.398, -5923.1924, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 14, 1769.1034, -5942.496, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 15, 1784.3354, -5958.75, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 16, 1789.752, -5964.6484, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 17, 1814.9247, -5989.133, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 18, 1824.9288, -5997.9785, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 19, 1850.3278, -6008.414, 19.5089, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 20, 1872.931, -5996.634, 23.2867, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 21, 1869.9028, -5975.502, 17.9812, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081650, 22, 1853.918, -5965.8735, 17.0367, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 1, 1713.3595, -5861.6724, 10.071, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 2, 1723.9813, -5849.318, 12.8766, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 3, 1728.9921, -5835.4565, 15.9599, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 4, 1731.9297, -5818.6655, 21.9321, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 5, 1737.6721, -5807.1963, 27.7377, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 6, 1760.9194, -5803.7764, 39.0988, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 7, 1772.4408, -5813.714, 39.0988, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 8, 1768.2932, -5829.894, 39.0988, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 9, 1750.2096, -5842.552, 42.6822, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 10, 1736.4877, -5836.2583, 50.2099, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 11, 1716.1654, -5829.7437, 58.0433, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 12, 1687.7141, -5826.8657, 58.0433, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 13, 1668.9568, -5840.92, 58.0433, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 14, 1678.9108, -5867.4346, 63.4322, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 15, 1697.506, -5872.082, 62.7099, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 16, 1711.5573, -5862.646, 58.0433, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 17, 1716.2577, -5843.085, 45.571, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 18, 1707.9359, -5823.9497, 37.0989, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 19, 1693.4645, -5825.1206, 34.6266, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 20, 1684.3915, -5841.6035, 29.3211, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 21, 1684.9197, -5870.645, 22.4877, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 22, 1687.3461, -5893.6406, 12.9322, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 23, 1693.4456, -5898.5728, 12.3211, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 24, 1700.9962, -5900.215, 12.5988, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 25, 1706.9895, -5897.755, 11.9322, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 26, 1712.6835, -5890.3296, 11.5155, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081660, 27, 1713.1715, -5882.328, 11.0155, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 1, 1738.8635, -5997.6865, 38.8818, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 2, 1759.2789, -5977.945, 33.4929, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 3, 1794.2428, -5942.844, 26.0207, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 4, 1836.0753, -5916.5728, 20.7152, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 5, 1838.5745, -5873.4478, 21.6318, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 6, 1808.7594, -5836.5195, 23.6596, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 7, 1776.5011, -5815.663, 30.743, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 8, 1748.4966, -5823.1274, 45.6041, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 9, 1720.5994, -5839.7866, 47.493, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 10, 1711.3457, -5851.8267, 49.3818, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 11, 1702.7991, -5875.5254, 54.4652, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 12, 1692.7593, -5895.995, 54.4652, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 13, 1684.3627, -5915.061, 54.4652, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 14, 1664.0612, -5960.54, 54.4652, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 15, 1666.4967, -5988.84, 54.4652, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 16, 1682.6985, -6007.979, 55.4652, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 17, 1699.9401, -6010.2104, 54.4652, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 18, 1713.6265, -6009.47, 50.4374, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081670, 19, 1730.8119, -6007.4087, 40.9374, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 1, 1816.3248, -5883.429, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 2, 1804.2603, -5879.155, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 3, 1788.189, -5883.4204, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 4, 1770.5399, -5894.45, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 5, 1757.5527, -5918.9497, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 6, 1766.3933, -5944.1133, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 7, 1788.1165, -5964.5264, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 8, 1812.1984, -5965.5483, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 9, 1838.4631, -5958.992, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 10, 1860.2598, -5953.2007, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 11, 1889.1799, -5954.702, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 12, 1917.4861, -5979.0205, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 13, 1923.3678, -6001.9023, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 14, 1916.127, -6012.466, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 15, 1902.8619, -6023.5493, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 16, 1884.51, -6023.3457, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 17, 1862.8083, -6013.5483, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 18, 1847.6643, -5992.3438, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 19, 1847.0831, -5973.488, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 20, 1849.4431, -5943.9917, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 21, 1849.0045, -5919.7197, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081680, 22, 1831.6669, -5897.85, 20.2789, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 1, 1728.0221, -5893.366, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 2, 1734.6157, -5881.488, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 3, 1742.4039, -5864.2393, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 4, 1756.174, -5842.6533, 22.5549, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 5, 1771.3428, -5820.28, 29.8605, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 6, 1794.4436, -5807.6323, 43.0827, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 7, 1812.6598, -5823.8965, 42.2771, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 8, 1810.7555, -5845.847, 32.6661, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 9, 1796.7263, -5870.6025, 25.8049, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 10, 1783.0656, -5885.3306, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 11, 1768.1638, -5908.891, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 12, 1765.3918, -5938.7144, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 13, 1773.6, -5965.595, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 14, 1762.0199, -5985.6006, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 15, 1741.1532, -5981.6313, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 16, 1729.2683, -5960.358, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 17, 1728.4075, -5942.9785, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 18, 1726.7986, -5924.2036, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0),
(1081690, 19, 1726.8987, -5913.4116, 17.0271, NULL, 0, 0, 1, 1, 0, 100, 0);

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (23945) AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2394500, 2394501, 2394502, 2394503) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23945, 0, 0, 0, 8, 0, 100, 0, 42767, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Fjord Crow - On Spellhit ''Sic''em'' - Start Attacking'),
(23945, 0, 1, 0, 0, 0, 100, 0, 2000, 13000, 2000, 10000, 0, 0, 11, 49865, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Fjord Crow - In Combat - Cast ''Eye Peck'''),
(23945, 0, 2, 0, 1, 0, 100, 0, 20000, 60000, 20000, 60000, 0, 0, 87, 2394500, 2394501, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Fjord Crow - Out of Combat - Run Random Script'),
(23945, 0, 3, 0, 34, 0, 100, 0, 8, 1, 0, 0, 0, 0, 80, 2394502, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Fjord Crow - On Point 1 Reached - Run Script'),
(23945, 0, 4, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2394503, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Fjord Crow - On Aggro - Run Script'),
(2394500, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Fjord Crow - Actionlist - Set Walk'),
(2394500, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 1, 0, 0, 19, 24009, 40, 0, 0, 0, 0, 1, 0, 'Fjord Crow - Actionlist - Move To Closest Creature ''Alliance Corpse'''),
(2394501, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Fjord Crow - Actionlist - Set Walk'),
(2394501, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 1, 0, 0, 19, 24010, 40, 0, 0, 0, 0, 1, 0, 'Fjord Crow - Actionlist - Move To Closest Creature ''Forsaken Corpse'''),
(2394502, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 33500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Fjord Crow - Actionlist - Pause Movement'),
(2394502, 9, 1, 0, 0, 0, 100, 0, 1700, 1700, 0, 0, 0, 0, 5, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Fjord Crow - Actionlist - Play Emote 35'),
(2394502, 9, 2, 0, 0, 0, 100, 0, 31800, 31800, 0, 0, 0, 0, 236, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Fjord Crow - Actionlist - Resume Movement'),
(2394503, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 236, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Fjord Crow - Actionlist - Resume Movement');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=3 AND `SourceEntry`=23945 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 3, 23945, 0, 0, 29, 1, 24009, 40, 0, 0, 0, 0, '', 'Fjord Crow - Run random script only with an Alliance Corpse within 40 yd'),
(22, 3, 23945, 0, 1, 29, 1, 24010, 40, 0, 0, 0, 0, '', 'Fjord Crow - or a Forsaken Corpse within 40 yd');
