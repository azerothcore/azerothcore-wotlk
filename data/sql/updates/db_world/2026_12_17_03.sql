-- DB update 2026_12_17_02 -> 2026_12_17_03
-- Halgrind (Howling Fjord): spawns, poses, paths and SAI from WotLK Classic sniffs (3.4.0-3.4.3) and the
-- Retail 12.0.1.66044 Plaguebringer respawns (CO2 from the guid spawn time).

-- Plagued Dragonflayer Tribesman 23564: 29 spots seen in 19-36 sniffs each, none of them moving (largest
-- radius 10 yd, combat only). The two path walkers become static on spots AC lacked; 97534 moves 4.3 yd onto its
-- CO2 spot; 7 spots are new. Each spot holds its own pose (sit 1, lying 7, kneel 8), the same in WotLK and Retail.
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23564 AND `guid` IN (97517, 97518, 97520, 97521, 97522, 97523, 97524, 97526, 97527, 97528, 97529, 97531, 97532, 97537, 97538, 97540, 97541); -- Plagued Dragonflayer Tribesman (was 0, 0)
UPDATE `creature` SET `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=23564 AND `guid` IN (97535, 97539); -- Plagued Dragonflayer Tribesman (was 0, 0)
UPDATE `creature` SET `position_x`=878.8111, `position_y`=-4446.4287, `position_z`=141.04121, `orientation`=2.687807083129883, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=23564 AND `guid`=97534; -- Plagued Dragonflayer Tribesman (was 874.464, -4446.45, 141.434, 2.24693, 0, 0)
UPDATE `creature` SET `position_x`=1014.18, `position_y`=-4463.31, `position_z`=168.14, `orientation`=3.45575, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23564 AND `guid`=97519; -- Plagued Dragonflayer Tribesman (was 1015.25, -4453.98, 167.764, path 975190, 0, 0)
UPDATE `creature` SET `position_x`=948.233, `position_y`=-4387.23, `position_z`=143.111, `orientation`=0.872665, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23564 AND `guid`=97530; -- Plagued Dragonflayer Tribesman (was 1024.08, -4388.79, 155.089, path 975300, 0, 0)
DELETE FROM `waypoint_data` WHERE `id` IN (975190, 975300);

-- Plagued Dragonflayer Handler 24199: 8 spots in 20-33 sniffs, static. 108079 sat on no sniffed spot; it moves to
-- one AC lacked, and 2 are new.
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24199 AND `guid` IN (108057, 108069, 108076, 108080, 108081); -- Plagued Dragonflayer Handler (was 0, 0)
UPDATE `creature` SET `position_x`=857.1927, `position_y`=-4493.549, `position_z`=147.83797, `orientation`=2.391101121902466, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24199 AND `guid`=108079; -- Plagued Dragonflayer Handler (was 875.469, -4438.86, 140.546, 4.16246, 0, 0)

-- Forsaken Plaguebringer 23760: the Retail 12.0.1.66044 respawns give the spawn points of every wanderer (age
-- 1-2 s at create; that WPP build stamped them CO1). 115569's point is also a Retail 9.1.5.42010 CO2. Four
-- south-west spawns are new (also seen as CO1 in 10-14 WotLK sniffs). Wander 8: 80th percentile of the per-guid
-- radius is 8.6 yd (500 WotLK guids). The east end has no CO2 for any Plaguebringer: 115568 stays as it is.
UPDATE `creature` SET `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid` IN (115562, 115572, 115580, 115581); -- Forsaken Plaguebringer (was 0, 0)
UPDATE `creature` SET `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115565; -- Forsaken Plaguebringer (was 0, 0)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23760 AND `guid` IN (115566, 115567, 115570); -- Forsaken Plaguebringer (was 0, 0)
UPDATE `creature` SET `position_x`=970.637, `position_y`=-4260.88, `position_z`=166.574, `orientation`=4.7822, `wander_distance`=8, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115563; -- Forsaken Plaguebringer (was 968.103, -4260.23, 166.789, 4.72464, 5, 0, 0)
UPDATE `creature` SET `position_x`=781.444, `position_y`=-4505.09, `position_z`=190.501, `orientation`=1.0472, `wander_distance`=8, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115564; -- Forsaken Plaguebringer (was 786.033, -4506.73, 188.611, 0.222636, 5, 0, 0)
UPDATE `creature` SET `position_x`=997.45575, `position_y`=-4297.621, `position_z`=171.50887, `orientation`=0.9948376417160034, `wander_distance`=8, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115569; -- Forsaken Plaguebringer (was 997.966, -4300.98, 171.586, 4.69024, 5, 0, 0)
UPDATE `creature` SET `position_x`=975.812, `position_y`=-4284.73, `position_z`=170.537, `orientation`=0.383972, `wander_distance`=8, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115571; -- Forsaken Plaguebringer (was 974.126, -4284.39, 170.328, 2.22076, 5, 0, 0)
UPDATE `creature` SET `position_x`=861.59,`position_y`=-4295.82, `position_z`=177.158, `orientation`=2.37365, `wander_distance`=8, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115573; -- Forsaken Plaguebringer (was 861.98, -4295.89, 177.22, 5.57365, 5, 0, 0)
UPDATE `creature` SET `position_x`=1014.31, `position_y`=-4270.47, `position_z`=165.878, `orientation`=4.31096, `wander_distance`=8, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115574; -- Forsaken Plaguebringer (was 1007.77, -4274.64, 166.825, 3.3364, 5, 0, 0)
UPDATE `creature` SET `position_x`=947.23267, `position_y`=-4272.899, `position_z`=169.31834, `orientation`=3.281219005584717, `wander_distance`=8, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115575; -- Forsaken Plaguebringer (was 941.367, -4271.86, 169.181, 2.91923, 5, 0, 0)
UPDATE `creature` SET `position_x`=870.783, `position_y`=-4321.49, `position_z`=178.117, `orientation`=1.15192, `wander_distance`=8, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115576; -- Forsaken Plaguebringer (was 869.075, -4321.78, 177.9, 4.85619, 5, 0, 0)
UPDATE `creature` SET `position_x`=840.363, `position_y`=-4274.91, `position_z`=176.671, `orientation`=1.6057, `wander_distance`=8, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115577; -- Forsaken Plaguebringer (was 836.006, -4276.9, 179.436, 6.00006, 5, 0, 0)
UPDATE `creature` SET `position_x`=868.63196, `position_y`=-4267.309, `position_z`=175.11597, `orientation`=3.83972430229187, `wander_distance`=8, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115578; -- Forsaken Plaguebringer (was 871.694, -4267.88, 175.614, 1.29837, 5, 0, 0)
UPDATE `creature` SET `position_x`=858.41345, `position_y`=-4316.4106, `position_z`=178.56375, `orientation`=5.410520553588867, `wander_distance`=8, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23760 AND `guid`=115579; -- Forsaken Plaguebringer (was 861.919, -4314.18, 178.036, 3.74584, 5, 0, 0)

-- Maggot 16030: three swarms of 5 in 34-37 sniffs (916,-4467; 897,-4437; 929,-4405); the fourth AC swarm
-- (944-951,-4428..-4440) is never seen. Its 3 maggots move to the first swarm and 3 are new. One maggot of the first
-- swarm sits still on the same spot in all 37 sniffs. The wanderers sit on their wander centres: the per-swarm
-- clusters of each maggot's median destination (one per sniff, 23-37 sniffs, spread ~1 yd). Wander 5: 80th
-- percentile of the per-guid radius is 5.2 yd.
UPDATE `creature` SET `position_x`=921.493, `position_y`=-4467.4, `position_z`=145.559, `orientation`=4.81711, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110739; -- Maggot (was 916.537, -4465.55, 143.548, 3.60092, 8, 1, 0, 0)
UPDATE `creature` SET `position_x`=913.17, `position_y`=-4466.5, `position_z`=144.29, `wander_distance`=5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110738; -- Maggot (was 944.027, -4427.79, 135.33, 8, 0, 0)
UPDATE `creature` SET `position_x`=913.37, `position_y`=-4468.22, `position_z`=144.88, `wander_distance`=5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110740; -- Maggot (was 948.902, -4438.43, 140.52, 8, 0, 0)
UPDATE `creature` SET `position_x`=919.7, `position_y`=-4464.57, `position_z`=143.54, `wander_distance`=5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110748; -- Maggot (was 950.838, -4439.69, 142.489, 8, 0, 0)
UPDATE `creature` SET `position_x`=895.64, `position_y`=-4435.48, `position_z`=138.95, `wander_distance`=5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110749; -- Maggot (was 896.074, -4435.7, 138.987, 8, 0, 0)
UPDATE `creature` SET `position_x`=898.55, `position_y`=-4436.28, `position_z`=138.52, `wander_distance`=5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110750; -- Maggot (was 897.575, -4437.25, 138.737, 8, 0, 0)
UPDATE `creature` SET `position_x`=935.4, `position_y`=-4403.35, `position_z`=137.5, `wander_distance`=5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110763; -- Maggot (was 935.47, -4403.32, 137.495, 8, 0, 0)
UPDATE `creature` SET `position_x`=893.91, `position_y`=-4439.12, `position_z`=139.13, `wander_distance`=5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110764; -- Maggot (was 895.265, -4440.25, 139.112, 8, 0, 0)
UPDATE `creature` SET `position_x`=895.65, `position_y`=-4438.12, `position_z`=138.98, `wander_distance`=5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110765; -- Maggot (was 895.744, -4438.84, 138.958, 8, 0, 0)
UPDATE `creature` SET `position_x`=928.58, `position_y`=-4405.49, `position_z`=137.79, `wander_distance`=5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110771; -- Maggot (was 929.921, -4406.86, 137.119, 8, 0, 0)
UPDATE `creature` SET `position_x`=931.86, `position_y`=-4407.15, `position_z`=136.54, `wander_distance`=5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110773; -- Maggot (was 929.167, -4409.38, 136.119, 8, 0, 0)
UPDATE `creature` SET `position_x`=924.21, `position_y`=-4404.39, `position_z`=138.7, `wander_distance`=5, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=16030 AND `guid`=110774; -- Maggot (was 921.232, -4402.45, 139.119, 8, 0, 0)

-- New spawns (free gap 52480-52495)
DELETE FROM `creature` WHERE `guid` IN (52480, 52481, 52482, 52483, 52484, 52485, 52486, 52487, 52488, 52489, 52490, 52491, 52492, 52493, 52494, 52495) AND `id` IN (23564, 24199, 23760, 16030);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52480, 23564, 571, 0, 0, 1, 1, 1, 849.751, -4430.71, 141.745, 5.67232, 300, 0, 0, 2395, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Plagued Dragonflayer Tribesman
(52481, 23564, 571, 0, 0, 1, 1, 1, 874.98267, -4472.9517, 143.28767, 1.6580628156661987, 300, 0, 0, 2395, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Plagued Dragonflayer Tribesman
(52482, 23564, 571, 0, 0, 1, 1, 1, 875.0536, -4430.119, 140.13745, 4.031710624694824, 300, 0, 0, 2395, 0, 0, 0, 0, 0, '', 49345, 2, NULL), -- Plagued Dragonflayer Tribesman
(52483, 23564, 571, 0, 0, 1, 1, 1, 878.2356, -4449.951, 141.52312, 3.0368728637695312, 300, 0, 0, 2395, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Plagued Dragonflayer Tribesman
(52484, 23564, 571, 0, 0, 1, 1, 1, 919.587, -4511.52, 156.383, 2.86234, 300, 0, 0, 2395, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Plagued Dragonflayer Tribesman
(52485, 23564, 571, 0, 0, 1, 1, 1, 929.028, -4521.01, 158.138, 1.18682, 300, 0, 0, 2395, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Plagued Dragonflayer Tribesman
(52486, 23564, 571, 0, 0, 1, 1, 1, 995.668, -4505.52, 167.428, 0.802851, 300, 0, 0, 2395, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Plagued Dragonflayer Tribesman
(52487, 24199, 571, 0, 0, 1, 1, 0, 891.3342, -4501.4297, 149.3893, 1.2217304706573486, 300, 0, 0, 2395, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Plagued Dragonflayer Handler
(52488, 24199, 571, 0, 0, 1, 1, 0, 892.56, -4395.96, 139.631, 4.81711, 300, 0, 0, 2395, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Plagued Dragonflayer Handler
(52489, 23760, 571, 0, 0, 1, 1, 1, 746.2847, -4541.191, 198.07315, 5.811946392059326, 300, 8, 0, 8982, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Forsaken Plaguebringer
(52490, 23760, 571, 0, 0, 1, 1, 1, 770.60266, -4522.1196, 192.21451, 4.747295379638672, 300, 8, 0, 8982, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Forsaken Plaguebringer
(52491, 23760, 571, 0, 0, 1, 1, 1, 780.045, -4559.6, 196.387, 3.40339, 300, 8, 0, 8982, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Forsaken Plaguebringer
(52492, 23760, 571, 0, 0, 1, 1, 1, 792.717, -4533.01, 192.59, 3.76991, 300, 8, 0, 8982, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Forsaken Plaguebringer
(52493, 16030, 571, 0, 0, 1, 1, 0, 918.27, -4469.21, 145.47, 4.01748, 300, 5, 0, 8, 0, 1, 0, 0, 0, '', 54261, 1, NULL), -- Maggot
(52494, 16030, 571, 0, 0, 1, 1, 0, 895.59, -4432.82, 138.98, 5.68604, 300, 5, 0, 8, 0, 1, 0, 0, 0, '', 54261, 1, NULL), -- Maggot
(52495, 16030, 571, 0, 0, 1, 1, 0, 929.35, -4403.64, 138.15, 2.17208, 300, 5, 0, 8, 0, 1, 0, 0, 0, '', 54261, 1, NULL); -- Maggot

-- Poses (bytes1 = stand state) per spawn; bytes2 and Radiation 21862 as in the template addon
DELETE FROM `creature_addon` WHERE `guid` IN (97517, 97518, 97519, 97520, 97521, 97522, 97523, 97524, 97526, 97527, 97528, 97529, 97530, 97531, 97532, 97534, 97535, 97537, 97538, 97539, 97540, 97541, 52480, 52481, 52482, 52483, 52484, 52485, 52486, 108057, 108069, 108076, 108079, 108080, 108081, 52487, 52488);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(97535, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (kneel)
(97529, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (sit)
(97538, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (sit)
(52480, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (kneel)
(97539, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (kneel)
(97526, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (sit)
(97537, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (kneel)
(52481, 0, 0, 7, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (lying)
(52482, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (kneel)
(52483, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (kneel)
(97534, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (kneel)
(97541, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (sit)
(97540, 0, 0, 7, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (lying)
(52484, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (sit)
(52485, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (sit)
(97531, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (sit)
(97528, 0, 0, 7, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (lying)
(97530, 0, 0, 7, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (lying; was path 975300)
(97524, 0, 0, 7, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (lying)
(97521, 0, 0, 7, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (lying)
(97532, 0, 0, 7, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (lying)
(97517, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (kneel)
(97527, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (kneel)
(52486, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (kneel)
(97523, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (kneel)
(97518, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (sit)
(97519, 0, 0, 7, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (lying; was path 975190)
(97522, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (sit)
(97520, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Tribesman (sit)
(108069, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Handler (sit)
(108080, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Handler (sit)
(108079, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Handler (kneel)
(108081, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Handler (sit)
(52487, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Handler (sit)
(52488, 0, 0, 1, 1, 0, 0, '21862'), -- Plagued Dragonflayer Handler (sit)
(108076, 0, 0, 8, 1, 0, 0, '21862'), -- Plagued Dragonflayer Handler (kneel)
(108057, 0, 0, 8, 1, 0, 0, '21862'); -- Plagued Dragonflayer Handler (kneel)

-- Plagued Dragonflayer Rune-Caster 24198: five spawns, one per route, never two on a route at once (no guid seen on two
-- routes; 25-33 sniffs each). One static (862,-4444, 25 sniffs) and four walkers going back and forth on the nodes of
-- their 1-point walk moves (no stop at mid nodes, ~1 s at the ends: delay 1000). The path AC had for 108040 is a
-- hand-made 55-node copy of the middle route, cut short at both ends; 108040 moves 0.4 yd onto its route node. 108042
-- takes the west route from its WotLK Classic 3.4.1.49345 CO2 point (age 0, stamped CO1); 108041 (never seen where AC
-- has it) takes the static spot; the two north-east routes get new spawns.
UPDATE `creature` SET `position_x`=862.189, `position_y`=-4444.26, `position_z`=141.967, `orientation`=0.942478, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24198 AND `guid`=108041; -- Plagued Dragonflayer Rune-Caster (was 882.611, -4432.8, 139.828, 3.9671, 0, 0)
UPDATE `creature` SET `position_x`=816.266, `position_y`=-4399.29, `position_z`=149.549, `orientation`=2.62681, `MovementType`=2, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=24198 AND `guid`=108042; -- Plagued Dragonflayer Rune-Caster (was 812.773, -4386.62, 151.819, 1.95912, 0, 0, 0)

UPDATE `creature` SET `position_x`=955.803, `position_y`=-4457.84, `position_z`=152.493, `orientation`=4.375469, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24198 AND `guid`=108040; -- Plagued Dragonflayer Rune-Caster (was 956.149, -4457.6, 152.558, 4.19837, 0, 0)

DELETE FROM `creature` WHERE `guid` IN (52518, 52519) AND `id`=24198;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52518, 24198, 571, 0, 0, 1, 1, 1, 898.071, -4409.23, 138.943, 0.683865, 300, 0, 0, 1916, 7031, 2, 0, 0, 0, '', 54261, 1, NULL), -- Plagued Dragonflayer Rune-Caster
(52519, 24198, 571, 0, 0, 1, 1, 1, 1050.32, -4429.71, 168.431, 3.391821, 300, 0, 0, 1916, 7031, 2, 0, 0, 0, '', 54261, 1, NULL); -- Plagued Dragonflayer Rune-Caster

DELETE FROM `creature_addon` WHERE `guid` IN (108042, 52518, 52519);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(108042, 1080420, 0, 0, 1, 0, 0, '21862'), -- Plagued Dragonflayer Rune-Caster
(52518, 525180, 0, 0, 1, 0, 0, '21862'), -- Plagued Dragonflayer Rune-Caster
(52519, 525190, 0, 0, 1, 0, 0, '21862'); -- Plagued Dragonflayer Rune-Caster

DELETE FROM `waypoint_data` WHERE `id` IN (1080400, 1080420, 525180, 525190);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1080400, 1, 950.069, -4474.21, 152.585, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080400, 2, 943.795, -4486.82, 155.459, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080400, 3, 936.442, -4499.7, 157.899, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080400, 4, 930.493, -4517.18, 158.369, NULL, 0, 1000, 0, 0, 0, 100, 0),
(1080400, 5, 936.442, -4499.7, 157.899, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080400, 6, 943.795, -4486.82, 155.459, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080400, 7, 950.069, -4474.21, 152.585, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080400, 8, 955.803, -4457.84, 152.493, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080400, 9, 966.048, -4443.14, 152.239, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080400, 10, 974.725, -4427.77, 152.163, NULL, 0, 1000, 0, 0, 0, 100, 0),
(1080400, 11, 966.048, -4443.14, 152.239, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080400, 12, 955.803, -4457.84, 152.493, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080420, 1, 811.631, -4396.66, 150.949, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080420, 2, 803.579, -4381.38, 154.812, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080420, 3, 795.282, -4365.41, 160.902, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080420, 4, 796.324, -4343.33, 168.188, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080420, 5, 805.912, -4325.95, 172.179, NULL, 0, 1000, 0, 0, 0, 100, 0),
(1080420, 6, 796.324, -4343.33, 168.188, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080420, 7, 795.282, -4365.41, 160.902, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080420, 8, 803.579, -4381.38, 154.812, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080420, 9, 811.631, -4396.66, 150.949, NULL, 0, 0, 0, 0, 0, 100, 0),
(1080420, 10, 818.564, -4400.58, 149.041, NULL, 0, 1000, 0, 0, 0, 100, 0),
(525180, 1, 921.21, -4390.37, 140.43, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 2, 940.824, -4386.27, 142.587, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 3, 951.949, -4379.48, 144.492, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 4, 970.833, -4376.88, 146.825, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 5, 991.065, -4383.99, 149.875, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 6, 999.326, -4388.2, 150.657, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 7, 1013.13, -4388.03, 152.933, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 8, 1026.32, -4388.82, 155.356, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 9, 1037.38, -4394.91, 159.542, NULL, 0, 1000, 0, 0, 0, 100, 0),
(525180, 10, 1026.32, -4388.82, 155.356, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 11, 1013.13, -4388.03, 152.933, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 12, 999.326, -4388.2, 150.657, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 13, 991.065, -4383.99, 149.875, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 14, 970.833, -4376.88, 146.825, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 15, 951.949, -4379.48, 144.492, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 16, 940.824, -4386.27, 142.587, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 17, 921.21, -4390.37, 140.43, NULL, 0, 0, 0, 0, 0, 100, 0),
(525180, 18, 898.071, -4409.23, 138.943, NULL, 0, 1000, 0, 0, 0, 100, 0),
(525190, 1, 1039.13, -4432.57, 168.378, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 2, 1025.15, -4443.9, 168.401, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 3, 1015.84, -4454.01, 167.417, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 4, 1003.76, -4461.99, 166.924, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 5, 989.896, -4474.35, 167.836, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 6, 978.996, -4492.37, 163.461, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 7, 968.406, -4492.45, 160.457, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 8, 954.057, -4484.27, 154.694, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 9, 944.049, -4468.6, 151.723, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 10, 925.727, -4473.03, 147.423, NULL, 0, 1000, 0, 0, 0, 100, 0),
(525190, 11, 944.049, -4468.6, 151.723, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 12, 954.057, -4484.27, 154.694, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 13, 968.406, -4492.45, 160.457, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 14, 978.996, -4492.37, 163.461, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 15, 989.896, -4474.35, 167.836, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 16, 1003.76, -4461.99, 166.924, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 17, 1015.84, -4454.01, 167.417, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 18, 1025.15, -4443.9, 168.401, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 19, 1039.13, -4432.57, 168.378, NULL, 0, 0, 0, 0, 0, 100, 0),
(525190, 20, 1050.32, -4429.71, 168.431, NULL, 0, 1000, 0, 0, 0, 100, 0);

-- Plagued Proto-Dragon 23680: two dragons, each flying its own loop (creation splines: 106 on AC's 19-node loop,
-- which matches to the point, and 97 on a 15-node loop AC lacked; 33-34 sniffs each, never two on one loop). The
-- spline layout repeats its first points at the end, so the loop is the first 15. No CO2: the new one spawns on its
-- last node and flies to the first, as 107626 does. smoothTransition 1, as on 107626's loop.
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23680 AND `guid`=107626; -- Plagued Proto-Dragon (was 0, 0)
DELETE FROM `creature` WHERE `guid`=52497 AND `id`=23680;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52497, 23680, 571, 0, 0, 1, 1, 0, 974.081, -4460.74, 176.829, 0.282568, 300, 0, 0, 8982, 0, 2, 0, 0, 0, '', 54261, 1, NULL); -- Plagued Proto-Dragon

DELETE FROM `creature_addon` WHERE `guid`=52497;
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(52497, 524970, 0, 50331648, 1, 0, 0, ''); -- Plagued Proto-Dragon

DELETE FROM `waypoint_data` WHERE `id`=524970;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(524970, 1, 1013.64, -4449.25, 179.495, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 2, 1041.18, -4412.63, 183.023, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 3, 1038.19, -4402.21, 183.023, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 4, 1022.6, -4388.08, 183.023, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 5, 993.795, -4390.82, 183.023, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 6, 970.817, -4414.12, 183.023, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 7, 965.207, -4437.41, 183.023, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 8, 951.151, -4476.98, 183.023, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 9, 927.36, -4489.01, 183.023, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 10, 897.295, -4490.89, 176.023, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 11, 870.373, -4470.64, 159.912, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 12, 865.372, -4445.25, 158.718, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 13, 900.453, -4437.89, 162.523, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 14, 944.301, -4457.84, 162.523, NULL, 0, 0, 1, 1, 0, 100, 0),
(524970, 15, 974.081, -4460.74, 176.829, NULL, 0, 0, 1, 1, 0, 100, 0);

-- Snake 2914: one snake in each of three spots per sniff (33-38 sniffs; never elsewhere in the village). Centre:
-- median of the per-sniff median destinations. Wander 15: 80th percentile of the per-guid robust radius is 15.4-17 yd.
UPDATE `creature` SET `position_x`=878.19, `position_y`=-4432.62, `position_z`=140.04, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=2914 AND `guid`=104700; -- Snake (was 854.588, -4437.08, 141.825, 5, 0, 0)
UPDATE `creature` SET `position_x`=988.26, `position_y`=-4429.51, `position_z`=152.66, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=2914 AND `guid`=104695; -- Snake (was 916.516, -4465.46, 143.486, 5, 0, 0)
UPDATE `creature` SET `position_x`=909.88, `position_y`=-4511.39, `position_z`=153.67, `wander_distance`=15, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=2914 AND `guid`=104701; -- Snake (was 897.792, -4506.33, 151.582, 5, 0, 0)

-- SAI (WotLK Classic creature_combat / spell casts, 80% windows):
-- Tribesman and Handler: Plague Blight 43506 on self at aggro (0 s, n=222), again after 30.8-32.4 s (n=9; aura
-- lasts 30 s); Vomit 43327 out of combat every 30.8-74.4 s (Tribesman, n=88) / 38.8-87.4 s (Handler, n=41).
-- Tribesman: Cleave 15496 first 7.1-12.2 s (n=70), repeat 14.5-22.3 s (n=19); Mortal Strike 32736 first
-- 4.8-14.6 s (n=48), repeat 17.4-24.3 s (n=10).
-- Rune-Caster: Flame Shock 15616 first 2.8-7.8 s (n=16), repeat 5.2-9.8 s (n=8); Corruption 47782 first 2.4-9.4 s,
-- once per fight (n=19, never recast in fights up to 44 s); Mass Dispel - Cosmetic 43241 out of combat every
-- 38.9-53.4 s (n=10), cast only by the static one (26 casts; the four walkers 0 in ~21 h in view): guid SAI on
-- 108041, flags_extra 0x08000000 keeps the entry rows.
-- Plaguebringer: Shoot Plague 44005 (5-30 yd) at aggro and every 3.2-4.9 s (n=59) as its ranged attack;
-- Wandering Plague 3436 first 17.9-19.4 s (n=3, repeat unsniffed: kept). Out-of-combat Shoot Plague 43333 at the
-- triggers comes only from the 8 static Plaguebringers (703 casts); the wanderers never cast it (497 guids,
-- ~110 h in view), so it runs from guid scripts on those 8; flags_extra 0x08000000 keeps the entry rows.
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (23564, 24198, 24199, 23760));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23564, 0, 0, 0, 25, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - On Reset - Set Event Phase 1'),
(23564, 0, 1, 2, 8, 1, 100, 512, 43381, 0, 0, 0, 0, 0, 33, 24281, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - On Spellhit \'Plague Spray\' - Quest Credit \'Plagued Dragonflayer Spray Credit\' (Phase 1)'),
(23564, 0, 2, 3, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 21, 40, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - On Link - Start Attacking Closest Player'),
(23564, 0, 3, 4, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - On Link - Say Line 0'),
(23564, 0, 4, 0, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - On Link - Set Event Phase 2'),
(23564, 0, 5, 6, 8, 0, 100, 512, 42166, 0, 0, 0, 0, 0, 11, 43399, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - On Spellhit \'Plagued Blood Explosion\' - Cast \'Plagued Vrykul Force Credit\' on Invoker'),
(23564, 0, 6, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 37, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - On Link - Die'),
(23564, 0, 7, 0, 0, 0, 100, 0, 0, 0, 30800, 32400, 0, 0, 11, 43506, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - In Combat - Cast \'Plague Blight\''),
(23564, 0, 8, 0, 0, 0, 100, 0, 7100, 12200, 14500, 22300, 0, 0, 11, 15496, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - In Combat - Cast \'Cleave\''),
(23564, 0, 9, 0, 0, 0, 100, 0, 4800, 14600, 17400, 24300, 0, 0, 11, 32736, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - In Combat - Cast \'Mortal Strike\''),
(23564, 0, 10, 0, 1, 0, 100, 0, 30800, 74400, 30800, 74400, 0, 0, 11, 43327, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - Out of Combat - Cast \'Vomit\''),
(23564, 0, 11, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 7, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Tribesman - On Aggro - Remove Flag Standstate Dead'),
(24198, 0, 0, 0, 25, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Rune-Caster - On Reset - Set Event Phase 1'),
(24198, 0, 1, 2, 8, 1, 100, 512, 43381, 0, 0, 0, 0, 0, 33, 24281, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Rune-Caster - On Spellhit \'Plague Spray\' - Quest Credit \'Plagued Dragonflayer Spray Credit\' (Phase 1)'),
(24198, 0, 2, 3, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 21, 40, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Rune-Caster - On Link - Start Attacking Closest Player'),
(24198, 0, 3, 4, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Rune-Caster - On Link - Say Line 0'),
(24198, 0, 4, 0, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Rune-Caster - On Link - Set Event Phase 2'),
(24198, 0, 5, 6, 8, 0, 100, 512, 42166, 0, 0, 0, 0, 0, 11, 43399, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Rune-Caster - On Spellhit \'Plagued Blood Explosion\' - Cast \'Plagued Vrykul Force Credit\' on Invoker'),
(24198, 0, 6, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 37, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Rune-Caster - On Link - Die'),
(24198, 0, 7, 0, 0, 0, 100, 0, 2800, 7800, 5200, 9800, 0, 0, 11, 15616, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Rune-Caster - In Combat - Cast \'Flame Shock\''),
(24198, 0, 8, 0, 0, 0, 100, 1, 2400, 9400, 0, 0, 0, 0, 11, 47782, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Rune-Caster - In Combat - Cast \'Corruption\' (No Repeat)'),
(24199, 0, 0, 0, 25, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Handler - On Reset - Set Event Phase 1'),
(24199, 0, 1, 2, 8, 1, 100, 512, 43381, 0, 0, 0, 0, 0, 33, 24281, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Handler - On Spellhit \'Plague Spray\' - Quest Credit \'Plagued Dragonflayer Spray Credit\' (Phase 1)'),
(24199, 0, 2, 3, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 21, 40, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Handler - On Link - Start Attacking Closest Player'),
(24199, 0, 3, 4, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Handler - On Link - Say Line 0'),
(24199, 0, 4, 0, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Handler - On Link - Set Event Phase 2'),
(24199, 0, 5, 6, 8, 0, 100, 512, 42166, 0, 0, 0, 0, 0, 11, 43399, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Handler - On Spellhit \'Plagued Blood Explosion\' - Cast \'Plagued Vrykul Force Credit\' on Invoker'),
(24199, 0, 6, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 37, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Handler - On Link - Die'),
(24199, 0, 7, 0, 0, 0, 100, 0, 0, 0, 30800, 32400, 0, 0, 11, 43506, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Handler - In Combat - Cast \'Plague Blight\''),
(24199, 0, 8, 0, 1, 0, 100, 0, 38800, 87400, 38800, 87400, 0, 0, 11, 43327, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Handler - Out of Combat - Cast \'Vomit\''),
(23760, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3200, 4900, 0, 0, 11, 44005, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Plaguebringer - In Combat - Cast \'Shoot Plague\''),
(23760, 0, 1, 0, 0, 0, 100, 0, 17900, 19400, 40000, 50000, 0, 0, 11, 3436, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Plaguebringer - In Combat - Cast \'Wandering Plague\''),
(23760, 0, 2, 0, 105, 0, 25, 0, 4000, 12000, 12000, 18000, 0, 5, 11, 11978, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Plaguebringer - On Enemy Casting Within 5 yd - Cast \'Kick\'');

UPDATE `creature_template` SET `flags_extra`=`flags_extra`|0x08000000 WHERE `entry` IN (23760, 24198);

DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` IN (-115562, -115565, -115566, -115567, -115570, -115572, -115580, -115581));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-115562, 0, 1000, 0, 1, 0, 100, 0, 6000, 11000, 6000, 11000, 0, 0, 11, 43333, 0, 0, 0, 0, 0, 19, 24042, 40, 0, 0, 0, 0, 0, 0, 'Forsaken Plaguebringer - Out of Combat - Cast \'Shoot Plague\''),
(-115565, 0, 1000, 0, 1, 0, 100, 0, 6000, 11000, 6000, 11000, 0, 0, 11, 43333, 0, 0, 0, 0, 0, 19, 24042, 40, 0, 0, 0, 0, 0, 0, 'Forsaken Plaguebringer - Out of Combat - Cast \'Shoot Plague\''),
(-115566, 0, 1000, 0, 1, 0, 100, 0, 6000, 11000, 6000, 11000, 0, 0, 11, 43333, 0, 0, 0, 0, 0, 19, 24042, 40, 0, 0, 0, 0, 0, 0, 'Forsaken Plaguebringer - Out of Combat - Cast \'Shoot Plague\''),
(-115567, 0, 1000, 0, 1, 0, 100, 0, 6000, 11000, 6000, 11000, 0, 0, 11, 43333, 0, 0, 0, 0, 0, 19, 24042, 40, 0, 0, 0, 0, 0, 0, 'Forsaken Plaguebringer - Out of Combat - Cast \'Shoot Plague\''),
(-115570, 0, 1000, 0, 1, 0, 100, 0, 6000, 11000, 6000, 11000, 0, 0, 11, 43333, 0, 0, 0, 0, 0, 19, 24042, 40, 0, 0, 0, 0, 0, 0, 'Forsaken Plaguebringer - Out of Combat - Cast \'Shoot Plague\''),
(-115572, 0, 1000, 0, 1, 0, 100, 0, 6000, 11000, 6000, 11000, 0, 0, 11, 43333, 0, 0, 0, 0, 0, 19, 24042, 40, 0, 0, 0, 0, 0, 0, 'Forsaken Plaguebringer - Out of Combat - Cast \'Shoot Plague\''),
(-115580, 0, 1000, 0, 1, 0, 100, 0, 6000, 11000, 6000, 11000, 0, 0, 11, 43333, 0, 0, 0, 0, 0, 19, 24042, 40, 0, 0, 0, 0, 0, 0, 'Forsaken Plaguebringer - Out of Combat - Cast \'Shoot Plague\''),
(-115581, 0, 1000, 0, 1, 0, 100, 0, 6000, 11000, 6000, 11000, 0, 0, 11, 43333, 0, 0, 0, 0, 0, 19, 24042, 40, 0, 0, 0, 0, 0, 0, 'Forsaken Plaguebringer - Out of Combat - Cast \'Shoot Plague\'');

DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = -108041);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-108041, 0, 1000, 0, 1, 0, 100, 0, 38900, 53400, 38900, 53400, 0, 0, 11, 43241, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Dragonflayer Rune-Caster - Out of Combat - Cast \'Mass Dispel - Cosmetic\'');
