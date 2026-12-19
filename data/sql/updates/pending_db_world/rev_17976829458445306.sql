-- Templates: SmartAI for the scripted NPCs; guid scripts on Skald, Bringer and Defender run on top of the entry script
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (23653, 23655, 23657, 23865, 23884, 24027);
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|0x08000000 WHERE `entry` IN (23657, 23865, 24015);
-- Bjorn Halgurdsson: his creates on the drake carry the drake speeds (walk 1, run 2.571429); on foot every create shows walk 0.85, run 0.971429
UPDATE `creature_template` SET `speed_walk`=0.85, `speed_run`=0.971429, `VerifiedBuild`=52237 WHERE `entry`=24238; -- Bjorn Halgurdsson (was 1, 1.7435)

-- Battle south of Baleheim. Vengeance Bringer posts: emote 375 (ready two-handed) at the front, 0 at the rear
UPDATE `creature` SET `position_x`=1563.135, `position_y`=-5664.923, `position_z`=243.01772, `orientation`=1.972222089767456, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101035; -- Vengeance Bringer, stands at the front, ready two-handed
UPDATE `creature` SET `position_x`=1543.007, `position_y`=-5665.884, `position_z`=244.65018, `orientation`=1.5009831190109253, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101064; -- Vengeance Bringer, stands at the front, ready two-handed
UPDATE `creature` SET `position_x`=1538.8036, `position_y`=-5666.327, `position_z`=244.5306, `orientation`=1.780235767364502, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101054; -- Vengeance Bringer, stands at the front, ready two-handed
UPDATE `creature` SET `position_x`=1568.1532, `position_y`=-5665.0806, `position_z`=242.17258, `orientation`=1.1519173383712769, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101055; -- Vengeance Bringer, stands at the front, ready two-handed
UPDATE `creature` SET `position_x`=1545.1573, `position_y`=-5696.5063, `position_z`=250.00334, `orientation`=2.0071287155151367, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=46779, `CreateObject`=1 WHERE `id`=23865 AND `guid`=101001; -- Vengeance Bringer, stands at the rear
DELETE FROM `creature` WHERE `id`=23865 AND `guid` IN (100989, 101056, 101057, 101058, 101060, 101061, 101070, 101071, 101085, 101086);
DELETE FROM `creature_addon` WHERE `guid` IN (100989, 101056, 101057, 101058, 101060, 101061, 101070, 101071, 101085, 101086);
UPDATE `creature_addon` SET `emote`=375 WHERE `guid` IN (101035, 101064, 101054, 101055);

-- Two Bringers keep running from the east rise into the Defender line; each respawns about 10 s after it dies
UPDATE `creature` SET `position_x`=1588.7765, `position_y`=-5714.5, `position_z`=244.97392, `orientation`=1.3788100481033325, `MovementType`=2, `wander_distance`=0, `spawntimesecs`=10, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101033; -- Vengeance Bringer, runs a loop into the Defender line
UPDATE `creature` SET `position_x`=1586.8229, `position_y`=-5713.463, `position_z`=245.70285, `orientation`=3.6826446056365967, `MovementType`=2, `wander_distance`=0, `spawntimesecs`=10, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101026; -- Vengeance Bringer, runs a loop into the Defender line
UPDATE `creature_addon` SET `path_id`=1010330 WHERE `guid` IN (101033, 101026);
DELETE FROM `waypoint_data` WHERE `id`=1010330;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`, `action`, `action_chance`) VALUES
(1010330, 1, 1590.3, -5707.0, 242.9, NULL, 0, 1, 0, 100),
(1010330, 2, 1593.0, -5698.9, 240.5, NULL, 0, 1, 0, 100),
(1010330, 3, 1600.0, -5680.4, 237.3, NULL, 0, 1, 0, 100),
(1010330, 4, 1601.0, -5662.7, 238.9, NULL, 0, 1, 0, 100),
(1010330, 5, 1587.9, -5646.4, 238.3, NULL, 0, 1, 0, 100),
(1010330, 6, 1570.2, -5638.3, 237.1, NULL, 0, 1, 0, 100),
(1010330, 7, 1545.7, -5620.9, 228.5, NULL, 0, 1, 0, 100),
(1010330, 8, 1528.9, -5609.7, 225.9, NULL, 0, 1, 0, 100); -- Vengeance Bringer, east loop (both runners share it)

-- Winterskorn Defender posts hold the line, ready two-handed
DELETE FROM `creature_addon` WHERE `guid` IN (115422, 115445, 115452, 115455, 115461, 115462, 115463, 115465, 115467, 115468, 115469, 115471, 115477);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(115422, 0, 0, 0, 1, 375, 0, NULL),
(115445, 0, 0, 0, 1, 375, 0, NULL),
(115452, 0, 0, 0, 1, 375, 0, NULL),
(115455, 0, 0, 0, 1, 375, 0, NULL),
(115461, 0, 0, 0, 1, 375, 0, NULL),
(115462, 0, 0, 0, 1, 375, 0, NULL),
(115463, 0, 0, 0, 1, 375, 0, NULL),
(115465, 0, 0, 0, 1, 375, 0, NULL),
(115467, 0, 0, 0, 1, 375, 0, NULL),
(115468, 0, 0, 0, 1, 375, 0, NULL),
(115469, 0, 0, 0, 1, 375, 0, NULL),
(115471, 0, 0, 0, 1, 375, 0, NULL),
(115477, 0, 0, 0, 1, 375, 0, NULL);

-- Four Defenders charge down into the Bringer posts once per life (about 4 min between death and respawn)
UPDATE `creature` SET `position_x`=1566.4369, `position_y`=-5571.5767, `position_z`=226.63152, `orientation`=4.349405765533447, `MovementType`=0, `wander_distance`=0, `spawntimesecs`=180, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115464; -- Winterskorn Defender, charges into the Bringers
UPDATE `creature` SET `position_x`=1519.7628, `position_y`=-5549.0576, `position_z`=210.31158, `orientation`=4.717213153839111, `MovementType`=0, `wander_distance`=0, `spawntimesecs`=180, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115472; -- Winterskorn Defender, charges into the Bringers
UPDATE `creature` SET `position_x`=1482.7628, `position_y`=-5597.4307, `position_z`=228.69878, `orientation`=5.8947672843933105, `MovementType`=0, `wander_distance`=0, `spawntimesecs`=180, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115474; -- Winterskorn Defender, charges into the Bringers
UPDATE `creature` SET `position_x`=1625.2037, `position_y`=-5623.534, `position_z`=228.59306, `orientation`=4.113761901855469, `MovementType`=0, `wander_distance`=0, `spawntimesecs`=180, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115476; -- Winterskorn Defender, charges into the Bringers
DELETE FROM `creature` WHERE `id`=24015 AND `guid` IN (115466, 115470, 115478, 115479, 115480);
DELETE FROM `waypoint_data` WHERE `id`=1154640;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`, `action`, `action_chance`) VALUES
(1154640, 1, 1564.1, -5601.8, 227.2, NULL, 0, 1, 0, 100),
(1154640, 2, 1550.3, -5632.4, 233.7, NULL, 0, 1, 0, 100),
(1154640, 3, 1546.5, -5640.8, 236.7, NULL, 0, 1, 0, 100),
(1154640, 4, 1540.0, -5657.0, 241.9, NULL, 0, 1, 0, 100),
(1154640, 5, 1537.6, -5685.7, 248.0, NULL, 0, 1, 0, 100),
(1154640, 6, 1541.0, -5691.1, 248.8, NULL, 0, 1, 0, 100); -- Winterskorn Defender, charge (started from its guid script, no repeat)
DELETE FROM `waypoint_data` WHERE `id`=1154720;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`, `action`, `action_chance`) VALUES
(1154720, 1, 1523.5, -5582.8, 221.1, NULL, 0, 1, 0, 100),
(1154720, 2, 1523.0, -5596.4, 224.3, NULL, 0, 1, 0, 100),
(1154720, 3, 1530.7, -5615.8, 226.4, NULL, 0, 1, 0, 100),
(1154720, 4, 1528.0, -5639.7, 234.7, NULL, 0, 1, 0, 100),
(1154720, 5, 1517.4, -5665.1, 243.2, NULL, 0, 1, 0, 100),
(1154720, 6, 1517.1, -5671.0, 245.3, NULL, 0, 1, 0, 100); -- Winterskorn Defender, charge (started from its guid script, no repeat)
DELETE FROM `waypoint_data` WHERE `id`=1154740;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`, `action`, `action_chance`) VALUES
(1154740, 1, 1509.9, -5623.1, 228.7, NULL, 0, 1, 0, 100),
(1154740, 2, 1517.7, -5647.7, 238.5, NULL, 0, 1, 0, 100),
(1154740, 3, 1535.7, -5666.7, 244.4, NULL, 0, 1, 0, 100),
(1154740, 4, 1537.9, -5672.3, 246.1, NULL, 0, 1, 0, 100),
(1154740, 5, 1550.1, -5695.2, 249.8, NULL, 0, 1, 0, 100); -- Winterskorn Defender, charge (started from its guid script, no repeat)
DELETE FROM `waypoint_data` WHERE `id`=1154760;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`, `action`, `action_chance`) VALUES
(1154760, 1, 1598.4, -5657.8, 239.3, NULL, 0, 1, 0, 100),
(1154760, 2, 1588.6, -5659.1, 240.0, NULL, 0, 1, 0, 100),
(1154760, 3, 1575.7, -5658.9, 240.3, NULL, 0, 1, 0, 100),
(1154760, 4, 1566.0, -5663.7, 242.4, NULL, 0, 1, 0, 100); -- Winterskorn Defender, charge (started from its guid script, no repeat)

-- Baleheim village. Winterskorn Spearman posts missing in AC
DELETE FROM `creature` WHERE `id` IN (23653, 23655, 23657) AND `guid` IN (52938, 52939, 52940, 52941, 52942, 52943, 52944, 52945, 52946, 52947, 52948, 52949, 52950, 52951);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52938, 23653, 571, 0, 0, 1, 1, 1, 1391.8457, -5280.853, 187.45023, 2.7052602767944336, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 49345, 1, NULL), -- Winterskorn Spearman, stands guard
(52939, 23653, 571, 0, 0, 1, 1, 1, 1508.3363, -5469.783, 193.57367, 5.026548385620117, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 45772, 2, NULL), -- Winterskorn Spearman, stands guard
(52940, 23653, 571, 0, 0, 1, 1, 1, 1545.394, -5446.82, 191.27673, 5.113814830780029, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Winterskorn Spearman, stands guard
(52941, 23653, 571, 0, 0, 1, 1, 1, 1563.3544, -5432.826, 191.05579, 5.742133140563965, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 49345, 1, NULL), -- Winterskorn Spearman, stands guard
(52942, 23653, 571, 0, 0, 1, 1, 1, 1588.3181, -5386.8403, 189.03053, 5.707226753234863, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Winterskorn Spearman, stands guard
(52943, 23653, 571, 0, 0, 1, 1, 1, 1604.4861, -5277.587, 199.218, 0.6457718014717102, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Winterskorn Spearman, stands guard
(52944, 23653, 571, 0, 0, 1, 1, 1, 1600.3375, -5249.0244, 195.6409, 0.10471975803375244, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL), -- Winterskorn Spearman, stands guard
(52945, 23653, 571, 0, 0, 1, 1, 1, 1599.3035, -5218.3296, 190.0836, 6.161012172698975, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Winterskorn Spearman, stands guard
(52946, 23655, 571, 0, 0, 1, 1, 1, 1532.4071, -5274.678, 202.62193, 6.108652114868164, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Winterskorn Bonegrinder, stands
(52947, 23655, 571, 0, 0, 1, 1, 1, 1534.0745, -5252.992, 201.93953, 5.899212837219238, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Winterskorn Bonegrinder, stands
(52948, 23655, 571, 0, 0, 1, 1, 1, 1413.8628, -5323.7476, 198.67749, 5.7970476150512695, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 52237, 2, NULL), -- Winterskorn Bonegrinder, walks the middle of the village
(52949, 23655, 571, 0, 0, 1, 1, 1, 1551.2, -5154.0, 190.2, 4.6053, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 54261, 1, NULL), -- Winterskorn Bonegrinder, walks the north-east of the village
(52950, 23657, 571, 0, 0, 1, 1, 1, 1510.0747, -5445.031, 196.68423, 1.9373154640197754, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Winterskorn Skald, stands
(52951, 23657, 571, 0, 0, 1, 1, 1, 1590.42, -5298.49, 200.59926, 5.305388927459717, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 50664, 1, NULL); -- Winterskorn Skald, kneels
DELETE FROM `creature_addon` WHERE `guid` IN (52948, 52949, 52951);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(52948, 529480, 0, 0, 1, 0, 0, NULL),
(52949, 529490, 0, 0, 1, 0, 0, NULL),
(52951, 0, 0, 8, 1, 0, 0, NULL);
DELETE FROM `waypoint_data` WHERE `id`=529480;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`, `action`, `action_chance`) VALUES
(529480, 1, 1433.5, -5332.4, 197.0, NULL, 0, 0, 0, 100),
(529480, 2, 1449.3, -5341.7, 196.2, NULL, 0, 0, 0, 100),
(529480, 3, 1463.4, -5345.5, 195.2, NULL, 0, 0, 0, 100),
(529480, 4, 1480.5, -5348.8, 192.6, NULL, 0, 0, 0, 100),
(529480, 5, 1499.2, -5366.9, 189.2, NULL, 0, 0, 0, 100),
(529480, 6, 1504.0, -5371.4, 189.0, NULL, 0, 0, 0, 100),
(529480, 7, 1513.0, -5401.2, 189.1, NULL, 0, 0, 0, 100),
(529480, 8, 1521.6, -5411.7, 189.2, NULL, 0, 0, 0, 100),
(529480, 9, 1539.1, -5423.2, 189.5, NULL, 0, 0, 0, 100),
(529480, 10, 1555.6, -5434.4, 189.8, NULL, 0, 0, 0, 100),
(529480, 11, 1563.7, -5444.7, 190.1, NULL, 0, 0, 0, 100),
(529480, 12, 1546.1, -5457.1, 191.0, NULL, 0, 0, 0, 100),
(529480, 13, 1532.0, -5465.7, 191.8, NULL, 0, 0, 0, 100),
(529480, 14, 1520.6, -5470.3, 193.0, NULL, 0, 0, 0, 100),
(529480, 15, 1532.0, -5465.7, 191.8, NULL, 0, 0, 0, 100),
(529480, 16, 1546.1, -5457.1, 191.0, NULL, 0, 0, 0, 100),
(529480, 17, 1563.7, -5444.7, 190.1, NULL, 0, 0, 0, 100),
(529480, 18, 1555.6, -5434.4, 189.8, NULL, 0, 0, 0, 100),
(529480, 19, 1539.1, -5423.2, 189.5, NULL, 0, 0, 0, 100),
(529480, 20, 1521.6, -5411.7, 189.2, NULL, 0, 0, 0, 100),
(529480, 21, 1513.0, -5401.2, 189.1, NULL, 0, 0, 0, 100),
(529480, 22, 1504.0, -5371.4, 189.0, NULL, 0, 0, 0, 100),
(529480, 23, 1499.2, -5366.9, 189.2, NULL, 0, 0, 0, 100),
(529480, 24, 1480.5, -5348.8, 192.6, NULL, 0, 0, 0, 100),
(529480, 25, 1463.4, -5345.5, 195.2, NULL, 0, 0, 0, 100),
(529480, 26, 1449.3, -5341.7, 196.2, NULL, 0, 0, 0, 100),
(529480, 27, 1433.5, -5332.4, 197.0, NULL, 0, 0, 0, 100),
(529480, 28, 1415.8, -5324.8, 199.1, NULL, 0, 0, 0, 100); -- Winterskorn Bonegrinder, middle of the village (out and back)
DELETE FROM `waypoint_data` WHERE `id`=529490;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`, `action`, `action_chance`) VALUES
(529490, 1, 1547.9, -5184.7, 191.4, NULL, 0, 0, 0, 100),
(529490, 2, 1568.2, -5201.0, 191.4, NULL, 0, 0, 0, 100),
(529490, 3, 1583.2, -5225.5, 195.4, NULL, 0, 0, 0, 100),
(529490, 4, 1569.7, -5260.1, 202.0, NULL, 0, 0, 0, 100),
(529490, 5, 1596.4, -5282.1, 200.8, NULL, 0, 0, 0, 100),
(529490, 6, 1625.1, -5293.4, 191.7, NULL, 0, 0, 0, 100),
(529490, 7, 1596.4, -5282.1, 200.8, NULL, 0, 0, 0, 100),
(529490, 8, 1569.7, -5260.1, 202.0, NULL, 0, 0, 0, 100),
(529490, 9, 1583.2, -5225.5, 195.4, NULL, 0, 0, 0, 100),
(529490, 10, 1568.2, -5201.0, 191.4, NULL, 0, 0, 0, 100),
(529490, 11, 1547.9, -5184.7, 191.4, NULL, 0, 0, 0, 100),
(529490, 12, 1551.2, -5154.0, 190.2, NULL, 0, 0, 0, 100); -- Winterskorn Bonegrinder, north-east of the village (out and back)

-- Bonegrinder routes already in AC: the south one runs to both ends, the centre loop pauses at its two corners
DELETE FROM `waypoint_data` WHERE `id`=1051840;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`, `action`, `action_chance`) VALUES
(1051840, 1, 1564.6, -5388.0, 189.2, NULL, 0, 0, 0, 100),
(1051840, 2, 1584.6, -5368.0, 190.0, NULL, 0, 0, 0, 100),
(1051840, 3, 1564.6, -5388.0, 189.2, NULL, 0, 0, 0, 100),
(1051840, 4, 1535.8, -5408.0, 190.2, NULL, 0, 0, 0, 100),
(1051840, 5, 1502.7, -5425.7, 192.3, NULL, 0, 0, 0, 100),
(1051840, 6, 1477.7, -5432.6, 190.0, NULL, 0, 0, 0, 100),
(1051840, 7, 1451.6, -5422.3, 188.7, NULL, 0, 0, 0, 100),
(1051840, 8, 1435.3, -5407.2, 189.4, NULL, 0, 0, 0, 100),
(1051840, 9, 1451.6, -5422.3, 188.7, NULL, 0, 0, 0, 100),
(1051840, 10, 1477.7, -5432.6, 190.0, NULL, 0, 0, 0, 100),
(1051840, 11, 1502.7, -5425.7, 192.3, NULL, 0, 0, 0, 100),
(1051840, 12, 1535.8, -5408.0, 190.2, NULL, 0, 0, 0, 100); -- Winterskorn Bonegrinder, south of the village (out and back)
UPDATE `creature` SET `position_x`=1564.4497, `position_y`=-5290.038, `position_z`=202.89937, `orientation`=4.572762489318848, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23655 AND `guid`=105187; -- Winterskorn Bonegrinder, walks the centre loop
DELETE FROM `waypoint_data` WHERE `id`=1051870;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`, `action`, `action_chance`) VALUES
(1051870, 1, 1554.6, -5266.9, 200.4, NULL, 0, 0, 0, 100),
(1051870, 2, 1529.8, -5261.2, 202.6, NULL, 0, 0, 0, 100),
(1051870, 3, 1513.1, -5237.2, 207.5, NULL, 17000, 0, 0, 100),
(1051870, 4, 1528.5, -5262.2, 202.8, NULL, 0, 0, 0, 100),
(1051870, 5, 1565.2, -5272.9, 202.7, NULL, 0, 0, 0, 100),
(1051870, 6, 1564.4, -5290.1, 202.9, NULL, 18000, 0, 0, 100); -- Winterskorn Bonegrinder, centre loop

-- Winterskorn Skald: the bonfire walker paces between three points; the long walker waits at its eastern end
UPDATE `creature` SET `position_x`=1486.4908, `position_y`=-5230.039, `position_z`=205.88736, `orientation`=3.7873644828796387, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=46779, `CreateObject`=2 WHERE `id`=23657 AND `guid`=105415; -- Winterskorn Skald, paces by the bonfire
UPDATE `creature_addon` SET `path_id`=1054150 WHERE `guid`=105415;
DELETE FROM `waypoint_data` WHERE `id`=1054150;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`, `action`, `action_chance`) VALUES
(1054150, 1, 1476.4, -5232.4, 205.9, NULL, 1000, 0, 0, 100),
(1054150, 2, 1484.1, -5228.9, 206.7, NULL, 0, 0, 0, 100),
(1054150, 3, 1491.1, -5238.9, 206.1, NULL, 1000, 0, 0, 100),
(1054150, 4, 1484.1, -5228.9, 206.7, NULL, 0, 0, 0, 100); -- Winterskorn Skald, bonfire
UPDATE `waypoint_data` SET `delay`=13000 WHERE `id`=1054270 AND `point`=2;

-- Static spawns already on their sniffed spot: stamp the build that confirms them
UPDATE `creature` SET `position_x`=1574.039, `position_y`=-5159.4067, `position_z`=193.19144, `orientation`=0.05235987901687622, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23653 AND `guid`=105036; -- Winterskorn Spearman, on its sniffed spot
UPDATE `creature` SET `position_x`=1416.7291, `position_y`=-5166.3403, `position_z`=183.32877, `orientation`=3.857177734375, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=23653 AND `guid`=105079; -- Winterskorn Spearman, on its sniffed spot
UPDATE `creature` SET `position_x`=1309.634, `position_y`=-5258.971, `position_z`=175.16711, `orientation`=5.270894527435303, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23653 AND `guid`=105080; -- Winterskorn Spearman, on its sniffed spot
UPDATE `creature` SET `position_x`=1401.5259, `position_y`=-5247.952, `position_z`=188.00296, `orientation`=3.1241393089294434, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=23653 AND `guid`=105081; -- Winterskorn Spearman, on its sniffed spot
UPDATE `creature` SET `position_x`=1402.5554, `position_y`=-5203.221, `position_z`=187.84886, `orientation`=3.1066861152648926, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=23653 AND `guid`=105089; -- Winterskorn Spearman, on its sniffed spot
UPDATE `creature` SET `position_x`=1396.2874, `position_y`=-5375.8823, `position_z`=192.17976, `orientation`=3.752457857131958, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23653 AND `guid`=105090; -- Winterskorn Spearman, on its sniffed spot
UPDATE `creature` SET `position_x`=1432.637, `position_y`=-5437.206, `position_z`=189.39421, `orientation`=3.8222711086273193, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=46902, `CreateObject`=2 WHERE `id`=23653 AND `guid`=105091; -- Winterskorn Spearman, on its sniffed spot
UPDATE `creature` SET `position_x`=1454.858, `position_y`=-5462.3613, `position_z`=191.52446, `orientation`=3.577924966812134, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=45772, `CreateObject`=2 WHERE `id`=23653 AND `guid`=105092; -- Winterskorn Spearman, on its sniffed spot
UPDATE `creature` SET `position_x`=1411.2906, `position_y`=-5411.517, `position_z`=188.22635, `orientation`=3.6302847862243652, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=46902, `CreateObject`=2 WHERE `id`=23653 AND `guid`=105093; -- Winterskorn Spearman, on its sniffed spot
UPDATE `creature` SET `position_x`=1383.4299, `position_y`=-5339.811, `position_z`=188.1059, `orientation`=3.455751895904541, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23653 AND `guid`=105094; -- Winterskorn Spearman, on its sniffed spot
UPDATE `creature` SET `position_x`=1607.5348, `position_y`=-5321.8506, `position_z`=192.71028, `orientation`=0.0872664600610733, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23653 AND `guid`=105095; -- Winterskorn Spearman, on its sniffed spot
UPDATE `creature` SET `position_x`=1440.6545, `position_y`=-5253.066, `position_z`=207.0384, `orientation`=3.2114057540893555, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23655 AND `guid`=105182; -- Winterskorn Bonegrinder, on its sniffed spot
UPDATE `creature` SET `position_x`=1468.3914, `position_y`=-5316.9556, `position_z`=196.16551, `orientation`=5.742133140563965, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=23655 AND `guid`=105183; -- Winterskorn Bonegrinder, on its sniffed spot
UPDATE `creature` SET `position_x`=1510.3549, `position_y`=-5323.215, `position_z`=197.15555, `orientation`=2.268928050994873, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=23655 AND `guid`=105185; -- Winterskorn Bonegrinder, on its sniffed spot
UPDATE `creature` SET `position_x`=1458.9603, `position_y`=-5248.2603, `position_z`=210.97748, `orientation`=0.3141592741012573, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=23657 AND `guid`=105414; -- Winterskorn Skald, on its sniffed spot
UPDATE `creature` SET `position_x`=1430.0859, `position_y`=-5185.625, `position_z`=191.61098, `orientation`=3.176499128341675, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=23657 AND `guid`=105416; -- Winterskorn Skald, on its sniffed spot
UPDATE `creature` SET `position_x`=1443.4576, `position_y`=-5315.7056, `position_z`=198.4423, `orientation`=0.8552113175392151, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23657 AND `guid`=105428; -- Winterskorn Skald, on its sniffed spot
UPDATE `creature` SET `position_x`=1528.1743, `position_y`=-5693.266, `position_z`=249.87584, `orientation`=1.9024088382720947, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=48120, `CreateObject`=2 WHERE `id`=23865 AND `guid`=100980; -- Vengeance Bringer, (was 1528.3, -5693.2)
UPDATE `creature` SET `position_x`=1554.4364, `position_y`=-5695.9844, `position_z`=249.87036, `orientation`=1.3439035415649414, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=48120, `CreateObject`=2 WHERE `id`=23865 AND `guid`=100981; -- Vengeance Bringer, (was 1554.3, -5695.8)
UPDATE `creature` SET `position_x`=1568.083, `position_y`=-5699.0757, `position_z`=249.55867, `orientation`=1.4486232995986938, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=46902, `CreateObject`=2 WHERE `id`=23865 AND `guid`=100999; -- Vengeance Bringer, on its sniffed spot
UPDATE `creature` SET `position_x`=1501.3766, `position_y`=-5683.8687, `position_z`=246.82904, `orientation`=0.9599310755729675, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=23865 AND `guid`=101003; -- Vengeance Bringer, on its sniffed spot
UPDATE `creature` SET `position_x`=1513.9032, `position_y`=-5694.729, `position_z`=248.98085, `orientation`=0.20943951606750488, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=46902, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101015; -- Vengeance Bringer, (was 1513.8, -5694.9)
UPDATE `creature` SET `position_x`=1506.6083, `position_y`=-5684.55, `position_z`=247.15071, `orientation`=1.7278759479522705, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=23865 AND `guid`=101027; -- Vengeance Bringer, on its sniffed spot
UPDATE `creature` SET `position_x`=1582.5016, `position_y`=-5708.189, `position_z`=246.76064, `orientation`=1.7104226350784302, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=1 WHERE `id`=23865 AND `guid`=101034; -- Vengeance Bringer, on its sniffed spot
UPDATE `creature` SET `position_x`=1511.7578, `position_y`=-5663.6772, `position_z`=243.08646, `orientation`=2.3212878704071045, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101043; -- Vengeance Bringer, on its sniffed spot
UPDATE `creature` SET `position_x`=1515.7142, `position_y`=-5663.077, `position_z`=242.71416, `orientation`=1.972222089767456, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101051; -- Vengeance Bringer, on its sniffed spot
UPDATE `creature` SET `position_x`=1559.0024, `position_y`=-5665.443, `position_z`=243.53474, `orientation`=1.483529806137085, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101063; -- Vengeance Bringer, on its sniffed spot
UPDATE `creature` SET `position_x`=1630.7263, `position_y`=-5642.631, `position_z`=233.3417, `orientation`=3.0368728637695312, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115422; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1593.4559, `position_y`=-5570.528, `position_z`=226.31668, `orientation`=5.113814830780029, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115445; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1461.5115, `position_y`=-5613.3506, `position_z`=226.017, `orientation`=4.852015495300293, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115452; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1477.6505, `position_y`=-5637.431, `position_z`=235.65237, `orientation`=5.6723198890686035, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115455; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1535.49, `position_y`=-5544.649, `position_z`=209.72308, `orientation`=2.1467549800872803, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115461; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1492.6989, `position_y`=-5558.9067, `position_z`=209.29745, `orientation`=1.780235767364502, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115462; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1518.778, `position_y`=-5613.8184, `position_z`=226.54054, `orientation`=4.590215682983398, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115463; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1576.969, `position_y`=-5620.445, `position_z`=233.04936, `orientation`=4.869468688964844, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115465; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1534.6207, `position_y`=-5581.843, `position_z`=226.17899, `orientation`=4.537856101989746, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115467; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1497.12, `position_y`=-5611.047, `position_z`=227.09862, `orientation`=5.061454772949219, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115468; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1505.5903, `position_y`=-5583.4775, `position_z`=225.56268, `orientation`=4.956735134124756, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115469; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1547.447, `position_y`=-5609.418, `position_z`=226.3438, `orientation`=5.201081275939941, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115471; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1562.8553, `position_y`=-5586.904, `position_z`=226.65858, `orientation`=5.09636116027832, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=24015 AND `guid`=115477; -- Winterskorn Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1557.4598, `position_y`=-5682.5547, `position_z`=249.28882, `orientation`=1.9024088382720947, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=48632, `CreateObject`=2 WHERE `id`=23883 AND `guid`=102611; -- Forsaken Crossbowman, on its sniffed spot
UPDATE `creature` SET `position_x`=1533.8761, `position_y`=-5688.729, `position_z`=249.45592, `orientation`=1.7104226350784302, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=46902, `CreateObject`=2 WHERE `id`=23883 AND `guid`=102614; -- Forsaken Crossbowman, (was 1533.9, -5688.6)
UPDATE `creature` SET `position_x`=1559.7416, `position_y`=-5682.612, `position_z`=249.28882, `orientation`=1.7453292608261108, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=46902, `CreateObject`=2 WHERE `id`=23883 AND `guid`=102615; -- Forsaken Crossbowman, on its sniffed spot
UPDATE `creature` SET `position_x`=1570.4313, `position_y`=-5686.468, `position_z`=249.36368, `orientation`=1.5882495641708374, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=48632, `CreateObject`=2 WHERE `id`=23883 AND `guid`=102616; -- Forsaken Crossbowman, on its sniffed spot
UPDATE `creature` SET `position_x`=1545.8607, `position_y`=-5690.2773, `position_z`=249.21104, `orientation`=1.9373154640197754, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=48120, `CreateObject`=2 WHERE `id`=23883 AND `guid`=102617; -- Forsaken Crossbowman, on its sniffed spot
UPDATE `creature` SET `position_x`=1523.4736, `position_y`=-5680.692, `position_z`=249.95306, `orientation`=1.6929693222045898, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=48120, `CreateObject`=2 WHERE `id`=23883 AND `guid`=102623; -- Forsaken Crossbowman, on its sniffed spot
UPDATE `creature` SET `position_x`=1520.7262, `position_y`=-5680.3613, `position_z`=250.0329, `orientation`=1.849365234375, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=48120, `CreateObject`=2 WHERE `id`=23883 AND `guid`=102624; -- Forsaken Crossbowman, (was 1520.8, -5680.4)
UPDATE `creature` SET `position_x`=1541.2806, `position_y`=-5697.2686, `position_z`=250.05884, `orientation`=1.6340596675872803, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=48120, `CreateObject`=2 WHERE `id`=24027 AND `guid`=116918; -- Sergeant Gorth, on its sniffed spot
UPDATE `creature` SET `position_x`=1224.1422, `position_y`=-5289.7354, `position_z`=179.33165, `orientation`=5.462880611419678, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=23739 AND `guid`=113630; -- Valgarde Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1220.5762, `position_y`=-5293.282, `position_z`=179.32535, `orientation`=5.445427417755127, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=23739 AND `guid`=113631; -- Valgarde Defender, on its sniffed spot
UPDATE `creature` SET `position_x`=1223.9681, `position_y`=-5293.326, `position_z`=179.42557, `orientation`=5.55014705657959, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=24634 AND `guid`=101129; -- Lieutenant Icehammer, on its sniffed spot

-- Winterskorn corpses west of the village: each spot rolls a Berserker, Rune-Seer or Elder at equal odds
-- (WotLK Classic: 30 / 42 / 40 of 112 spawns over the five spots)
UPDATE `creature` SET `position_x`=1212.2349, `position_y`=-5282.1934, `position_z`=178.76924, `orientation`=6.091198921203613, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=23666 AND `guid`=106509; -- Winterskorn Berserker, corpse on its sniffed spot
UPDATE `creature` SET `position_x`=1247.4696, `position_y`=-5301.1455, `position_z`=178.55887, `orientation`=2.8972465991973877, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=23666 AND `guid`=106611; -- Winterskorn Berserker, corpse on its sniffed spot
UPDATE `creature` SET `position_x`=1241.3195, `position_y`=-5319.0176, `position_z`=177.47768, `orientation`=0.890117883682251, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=23666 AND `guid`=106612; -- Winterskorn Berserker, corpse on its sniffed spot
UPDATE `creature` SET `position_x`=1252.2603, `position_y`=-5307.5938, `position_z`=177.48703, `orientation`=0.8377580642700195, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=23666 AND `guid`=106613; -- Winterskorn Berserker, corpse on its sniffed spot
UPDATE `creature` SET `position_x`=1226.8584, `position_y`=-5312.659, `position_z`=179.46478, `orientation`=3.961897373199463, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=23666 AND `guid`=106879; -- Winterskorn Berserker, corpse on its sniffed spot
DELETE FROM `spawn_entry` WHERE `spawnType`=0 AND `spawnId` IN (106509, 106611, 106612, 106613, 106879);
INSERT INTO `spawn_entry` (`spawnType`, `spawnId`, `Idx`, `entry`, `Probability`, `VerifiedBuild`) VALUES
(0, 106509, 0, 23666, 1, 54261), -- Winterskorn Berserker
(0, 106509, 1, 23667, 1, 53788), -- Winterskorn Rune-Seer
(0, 106509, 2, 23670, 1, 52237), -- Winterskorn Elder
(0, 106611, 0, 23666, 1, 53788), -- Winterskorn Berserker
(0, 106611, 1, 23667, 1, 54261), -- Winterskorn Rune-Seer
(0, 106611, 2, 23670, 1, 52237), -- Winterskorn Elder
(0, 106612, 0, 23666, 1, 52237), -- Winterskorn Berserker
(0, 106612, 1, 23667, 1, 48632), -- Winterskorn Rune-Seer
(0, 106612, 2, 23670, 1, 54261), -- Winterskorn Elder
(0, 106613, 0, 23666, 1, 54261), -- Winterskorn Berserker
(0, 106613, 1, 23667, 1, 52237), -- Winterskorn Rune-Seer
(0, 106613, 2, 23670, 1, 53788), -- Winterskorn Elder
(0, 106879, 0, 23666, 1, 54261), -- Winterskorn Berserker
(0, 106879, 1, 23667, 1, 52237), -- Winterskorn Rune-Seer
(0, 106879, 2, 23670, 1, 53788); -- Winterskorn Elder

-- Bjorn Halgurdsson hovers on his drake with the hover anim tier until insulted
UPDATE `creature_addon` SET `bytes1`=33554432 WHERE `guid`=112513;

-- Sergeant Gorth: battle yells out of combat, a line on aggro (Orcish)
DELETE FROM `creature_text` WHERE `CreatureID` IN (24027, 23657);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(24027, 0, 0, 'Kill vrykul scum!  For Sylvanas!', 14, 1, 100, 0, 0, 0, 22625, 0, 'Sergeant Gorth - Yell out of combat'),
(24027, 0, 1, 'Hold positions!  Keep vrykul men back!', 14, 1, 100, 0, 0, 0, 22624, 0, 'Sergeant Gorth - Yell out of combat'),
(24027, 0, 2, 'Don''t let vrykul come through!  Kill all!', 14, 1, 100, 0, 0, 0, 22626, 0, 'Sergeant Gorth - Yell out of combat'),
(24027, 0, 3, 'Crush them!  Crush their faces!', 14, 1, 100, 0, 0, 0, 22623, 0, 'Sergeant Gorth - Yell out of combat'),
(24027, 1, 0, 'You no match for Gorth!', 12, 1, 100, 0, 0, 0, 22628, 0, 'Sergeant Gorth - Aggro'),
(24027, 1, 1, 'Some things Gorth has to do himself!', 12, 1, 100, 0, 0, 0, 22627, 0, 'Sergeant Gorth - Aggro'),
(24027, 1, 2, 'Gorth no care if he die!  Gorth get put back together!', 12, 1, 100, 0, 0, 0, 22629, 0, 'Sergeant Gorth - Aggro'),
(23657, 0, 0, 'Your spirit shall find no rest in these lands!', 12, 0, 100, 0, 0, 0, 23474, 0, 'Winterskorn Skald - Aggro'),
(23657, 0, 1, 'The cold darkness awaits your soul!', 12, 0, 100, 0, 0, 0, 23475, 0, 'Winterskorn Skald - Aggro'),
(23657, 0, 2, 'I shall end your life and bind you to his service!', 12, 0, 100, 0, 0, 0, 23476, 0, 'Winterskorn Skald - Aggro');
-- Winterskorn Defender: the three challenge yells come with a shout
UPDATE `creature_text` SET `Emote`=22 WHERE `CreatureID`=24015 AND `GroupID`=0;

-- Combat timers: aggro to first cast and repeat gaps from WotLK Classic fights, 80% windows
DELETE FROM `smart_scripts` WHERE `entryorguid`=23653 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23653, 0, 0, 0, 9, 0, 100, 0, 0, 2000, 4900, 10200, 8, 40, 11, 55217, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Spearman - Within 8-40 Range - Cast ''Throw Spear'''),
(23653, 0, 1, 0, 0, 0, 100, 1, 8200, 16200, 0, 0, 0, 0, 11, 32908, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Spearman - In Combat - Cast ''Wing Clip'' (No Repeat)'),
(23653, 0, 2, 0, 0, 0, 100, 1, 8000, 23900, 0, 0, 0, 0, 11, 43414, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Spearman - In Combat - Cast ''Freezing Trap'' (No Repeat)');
DELETE FROM `smart_scripts` WHERE `entryorguid`=23655 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23655, 0, 0, 0, 0, 0, 100, 0, 6400, 12700, 14500, 21000, 0, 0, 11, 43951, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Bonegrinder - In Combat - Cast ''Bonegrinder''');
DELETE FROM `smart_scripts` WHERE `entryorguid`=23657 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23657, 0, 0, 0, 4, 0, 15, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - On Aggro - Say Line 0'),
(23657, 0, 1, 0, 0, 0, 100, 1, 400, 6500, 0, 0, 0, 0, 11, 37844, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - In Combat - Cast ''Fire Ward'' (No Repeat)'),
(23657, 0, 2, 0, 0, 0, 100, 0, 4600, 8100, 3200, 8300, 0, 0, 11, 9053, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - In Combat - Cast ''Fireball'''),
(23657, 0, 3, 0, 0, 0, 100, 0, 9700, 19300, 26000, 32000, 0, 0, 11, 11829, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - In Combat - Cast ''Flamestrike''');
-- Skalds by the longhouses sit, kneel or stand up about once a minute
DELETE FROM `smart_scripts` WHERE `entryorguid`=-105414 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-105414, 0, 1000, 0, 1, 0, 100, 0, 35000, 70000, 35000, 70000, 0, 0, 88, 2365700, 2365702, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - Out of Combat - Run Random Script');
DELETE FROM `smart_scripts` WHERE `entryorguid`=-105416 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-105416, 0, 1000, 0, 1, 0, 100, 0, 35000, 70000, 35000, 70000, 0, 0, 88, 2365700, 2365702, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - Out of Combat - Run Random Script');
DELETE FROM `smart_scripts` WHERE `entryorguid`=-105428 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-105428, 0, 1000, 0, 1, 0, 100, 0, 35000, 70000, 35000, 70000, 0, 0, 88, 2365700, 2365702, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - Out of Combat - Run Random Script');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2365700, 2365701, 2365702) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2365700, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - Actionlist - Remove Stand State (Stand)'),
(2365701, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - Actionlist - Remove Stand State'),
(2365701, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - Actionlist - Set Stand State Sit'),
(2365702, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - Actionlist - Remove Stand State'),
(2365702, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 8, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Skald - Actionlist - Set Stand State Kneel');
DELETE FROM `smart_scripts` WHERE `entryorguid`=23865 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23865, 0, 0, 0, 0, 0, 100, 0, 0, 7700, 1500, 8100, 0, 0, 11, 32064, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - In Combat - Cast ''Battle Shout'''),
(23865, 0, 1, 0, 0, 0, 100, 0, 0, 8900, 6500, 14600, 0, 0, 11, 32736, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - In Combat - Cast ''Mortal Strike''');
DELETE FROM `smart_scripts` WHERE `entryorguid`=-101033 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-101033, 0, 1000, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 5000, 5, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 5000 ms (Respawn 5 s)');
DELETE FROM `smart_scripts` WHERE `entryorguid`=-101026 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-101026, 0, 1000, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 5000, 5, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 5000 ms (Respawn 5 s)');
DELETE FROM `smart_scripts` WHERE `entryorguid`=24015 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24015, 0, 0, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Defender - On Just Summoned - Say Line 0'),
(24015, 0, 1, 0, 0, 0, 100, 0, 4300, 14600, 7100, 21400, 0, 0, 11, 15496, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Defender - In Combat - Cast ''Cleave'''),
(24015, 0, 2, 0, 0, 0, 100, 0, 4500, 13300, 12900, 25900, 0, 0, 11, 18812, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Defender - In Combat - Cast ''Knockdown'''),
(24015, 0, 3, 0, 0, 0, 100, 0, 6200, 16600, 27000, 42600, 0, 0, 11, 13730, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Defender - In Combat - Cast ''Demoralizing Shout''');
DELETE FROM `smart_scripts` WHERE `entryorguid`=-115464 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-115464, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1154640, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Defender - On Respawn - Start Path (No Repeat)');
DELETE FROM `smart_scripts` WHERE `entryorguid`=-115472 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-115472, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1154720, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Defender - On Respawn - Start Path (No Repeat)');
DELETE FROM `smart_scripts` WHERE `entryorguid`=-115474 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-115474, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1154740, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Defender - On Respawn - Start Path (No Repeat)');
DELETE FROM `smart_scripts` WHERE `entryorguid`=-115476 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-115476, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1154760, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Winterskorn Defender - On Respawn - Start Path (No Repeat)');
DELETE FROM `smart_scripts` WHERE `entryorguid`=23883 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23883, 0, 0, 0, 8, 0, 100, 0, 43056, 0, 0, 0, 0, 0, 11, 45254, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - On Spellhit ''Vampire Soul Retrieve Channel'' - Cast ''Suicide'''),
(23883, 0, 1, 0, 1, 0, 100, 0, 3000, 30000, 19500, 32400, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - Out of Combat - Cast ''Shoot Flame Arrow'''),
(23883, 0, 2, 0, 0, 0, 100, 0, 2900, 16200, 3100, 8200, 0, 0, 11, 6660, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - In Combat - Cast ''Shoot'''),
(23883, 0, 3, 0, 0, 0, 100, 0, 4900, 22600, 6400, 13000, 0, 0, 11, 18802, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - In Combat - Cast ''Frost Shot''');
DELETE FROM `smart_scripts` WHERE `entryorguid`=23884 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23884, 0, 0, 0, 8, 0, 100, 0, 42530, 0, 0, 0, 0, 0, 11, 42532, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Landing Crossbow Trigger - On Spellhit ''Shoot Flame Arrow'' - Cast ''Explosion''');
DELETE FROM `smart_scripts` WHERE `entryorguid`=24027 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24027, 0, 0, 0, 1, 0, 100, 0, 10000, 48000, 48000, 90000, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sergeant Gorth - Out of Combat - Say Line 0'),
(24027, 0, 1, 0, 4, 0, 33, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Sergeant Gorth - On Aggro - Say Line 1'),
(24027, 0, 2, 0, 0, 0, 100, 0, 6200, 8100, 12000, 16000, 0, 0, 11, 22427, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Sergeant Gorth - In Combat - Cast ''Concussion Blow''');
-- Bjorn: anim tier 2 (hover) with the drake, 0 once he jumps off; repeat timers from the WotLK Classic fights
DELETE FROM `smart_scripts` WHERE `entryorguid`=24238 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24238, 0, 0, 0, 1, 0, 100, 0, 10000, 15000, 45000, 60000, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - Out of Combat - Say Line 2'),
(24238, 0, 1, 2, 8, 0, 100, 0, 43315, 0, 0, 0, 0, 0, 84, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Spellhit ''Vrykul Insult'' - Say Line 0'),
(24238, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Spellhit ''Vrykul Insult'' - Say Line 1'),
(24238, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 43, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Spellhit ''Vrykul Insult'' - Dismount'),
(24238, 0, 4, 5, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 207, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Spellhit ''Vrykul Insult'' - Set Hover Off'),
(24238, 0, 5, 6, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 60, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Spellhit ''Vrykul Insult'' - Set Fly Off'),
(24238, 0, 6, 7, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Spellhit ''Vrykul Insult'' - Set Reactstate Aggressive'),
(24238, 0, 7, 8, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 19, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Spellhit ''Vrykul Insult'' - Remove Flags Not Attackable'),
(24238, 0, 8, 16, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 239, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Spellhit ''Vrykul Insult'' - Set Anim Tier Ground'),
(24238, 0, 9, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 43371, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Just Died - Cast ''Bjorn Kill Credit'''),
(24238, 0, 10, 0, 0, 0, 100, 0, 5000, 10000, 9700, 16200, 0, 0, 11, 32736, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - In Combat - Cast ''Mortal Strike'''),
(24238, 0, 11, 0, 0, 0, 100, 0, 0, 5000, 4900, 12600, 0, 0, 11, 33661, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - In Combat - Cast ''Crush Armor'''),
(24238, 0, 12, 13, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 60, 1, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Reset - Set Fly On'),
(24238, 0, 13, 14, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 207, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Reset - Set Hover On'),
(24238, 0, 14, 15, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Reset - Set Reactstate Passive'),
(24238, 0, 15, 17, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Reset - Set Flags Not Attackable'),
(24238, 0, 16, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Spellhit ''Vrykul Insult'' - Start Attacking'),
(24238, 0, 17, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 239, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bjorn Halgurdsson - On Reset - Set Anim Tier Hover');

-- Shoot Flame Arrow hits one crossbow trigger (one target is capped in SpellInfoCorrections)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=42530;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 42530, 0, 0, 31, 0, 3, 23884, 0, 0, 0, 0, '', 'Shoot Flame Arrow - target Vengeance Landing Crossbow Trigger');
