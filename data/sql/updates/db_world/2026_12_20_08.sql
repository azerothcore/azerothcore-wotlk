-- DB update 2026_12_20_07 -> 2026_12_20_08
--
-- Baelgun's Excavation Site, the seal beach below it and Ivald's Ruin (Howling Fjord): spawns and paths from WotLK
-- Classic, Cata Classic and Retail sniffs.
-- Iron Rune Workers, Steelguards and Runemasters stand on fixed spots (every capture puts them on the same point, with
-- the same weapon and emote); a spot counts when three or more captures show it, or the Retail spawn time proves it.
-- Rows no capture shows move to the sniffed spots AC lacked. The emote is the same on every spot of an entry, so it
-- moves to the template: Workers mine (233), Steelguards and Runemasters stand ready (375), all with weapons out.
UPDATE `creature` SET `position_x`=271.69016, `position_y`=-5824.948, `position_z`=84.19583, `orientation`=0.15707964, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107035; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=104.15929, `position_y`=-5763.427, `position_z`=29.934788, `orientation`=2.1642082, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107039; -- Iron Rune Worker (was 75.8, -5794.4, 6.5)
UPDATE `creature` SET `position_x`=241.6945, `position_y`=-5732, `position_z`=194.27335, `orientation`=6.1784654, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107043; -- Iron Rune Worker (was 247.6, -5728.7, 214.5)
UPDATE `creature` SET `position_x`=259.6061, `position_y`=-5811.4185, `position_z`=86.14465, `orientation`=1.1868238, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107044; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=238.89226, `position_y`=-5735.1914, `position_z`=161.60199, `orientation`=0.47123888, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107045; -- Iron Rune Worker (was 253.4, -5761.1, 144.8)
UPDATE `creature` SET `position_x`=206.0491, `position_y`=-5692.2607, `position_z`=143.9637, `orientation`=2.4783676, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107046; -- Iron Rune Worker (was 200, -5722.9, 112.5)
UPDATE `creature` SET `position_x`=186.04704, `position_y`=-5700.354, `position_z`=193.23701, `orientation`=1.7802358, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107047; -- Iron Rune Worker (was 185.4, -5727, 108)
UPDATE `creature` SET `position_x`=188.47662, `position_y`=-5717.895, `position_z`=144.70598, `orientation`=2.3212879, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107048; -- Iron Rune Worker (was 183.6, -5722.3, 135.1)
UPDATE `creature` SET `position_x`=251.35602, `position_y`=-5747.477, `position_z`=170.00826, `orientation`=0.6981317, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107050; -- Iron Rune Worker (was 252.7, -5766.3, 150)
UPDATE `creature` SET `position_x`=206.53741, `position_y`=-5697.6816, `position_z`=193.24722, `orientation`=1.3613569, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107051; -- Iron Rune Worker (was 205.5, -5705.5, 193.3)
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107052; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=349.2296, `position_y`=-5764.385, `position_z`=269.3092, `orientation`=0.7853982, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107053; -- Iron Rune Worker (was 365.1, -5789.4, 280.4)
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107055; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=248.49669, `position_y`=-5824.2905, `position_z`=44.21124, `orientation`=0.2268928, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107056; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=150.75372, `position_y`=-5708.774, `position_z`=189.87544, `orientation`=2.3212879, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107057; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=235.73155, `position_y`=-5694.868, `position_z`=284.14243, `orientation`=1.4486233, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107058; -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107059; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=256.02762, `position_y`=-5728.751, `position_z`=228.39885, `orientation`=0.36651915, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107060; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=276.38928, `position_y`=-5734.5767, `position_z`=260.21466, `orientation`=1.1693705, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107061; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=223.2818, `position_y`=-5700.2915, `position_z`=242.25038, `orientation`=1.8151424, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107062; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=254.85226, `position_y`=-5722.0225, `position_z`=251.21138, `orientation`=1.6057029, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107063; -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107068; -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107069; -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107070; -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107071; -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107072; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=133.24641, `position_y`=-5744.809, `position_z`=40.89311, `orientation`=1.6057029, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107073; -- Iron Rune Worker (was 130.4, -5748, 40.1)
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107074; -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107075; -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107076; -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107077; -- Iron Rune Worker
UPDATE `creature` SET `position_x`=165.87239, `position_y`=-5696.9688, `position_z`=285.86227, `orientation`=1.6057029, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107078; -- Iron Rune Worker (was 167.1, -5696.5, 285.8)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107079; -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23672 AND `guid`=107080; -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23672 AND `guid`=107081; -- Iron Rune Worker
DELETE FROM `creature` WHERE `id`=23672 AND `guid` IN (140373, 140374, 140375, 140376, 140377, 140378, 140379, 140380, 140381, 140382, 140383, 140384, 140385);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(140373, 23672, 571, 0, 0, 1, 1, 1, 253.08127, -5746.232, 194.53804, 0.75049156, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Worker
(140374, 23672, 571, 0, 0, 1, 1, 1, 267.11148, -5918.864, 81.040794, 5.061455, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Worker
(140375, 23672, 571, 0, 0, 1, 1, 1, 256.926, -5854.61, 58.788486, 0.41887903, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Worker
(140376, 23672, 571, 0, 0, 1, 1, 1, 285.0016, -5955.2305, 155.2023, 0.54105204, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Rune Worker
(140377, 23672, 571, 0, 0, 1, 1, 1, 263.4591, -5766.904, 178.38852, 0.41887903, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Worker
(140378, 23672, 571, 0, 0, 1, 1, 1, 185.39906, -5690.616, 286.6282, 1.850049, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Iron Rune Worker
(140379, 23672, 571, 0, 0, 1, 1, 1, 298.5231, -5929.452, 169.64642, 0.2617994, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Rune Worker
(140380, 23672, 571, 0, 0, 1, 1, 1, 299.1326, -5911.426, 162.04507, 5.8293996, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Rune Worker
(140381, 23672, 571, 0, 0, 1, 1, 1, 266.64005, -5852.355, 83.07966, 5.51524, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Iron Rune Worker
(140382, 23672, 571, 0, 0, 1, 1, 1, 290.10352, -5972.826, 146.0584, 0.6806784, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Rune Worker
(140383, 23672, 571, 0, 0, 1, 1, 1, 269.22452, -5878.744, 83.07624, 0.6632251, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Rune Worker
(140384, 23672, 571, 0, 0, 1, 1, 1, 119.33627, -5753.5264, 39.07234, 2.7052603, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Worker
(140385, 23672, 571, 0, 0, 1, 1, 1, 265.08908, -5863.6997, 82.983, 6.091199, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL); -- Iron Rune Worker
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23673 AND `guid`=107141; -- Iron Rune Steelguard
UPDATE `creature` SET `position_x`=384.88196, `position_y`=-5874.8506, `position_z`=300.13586, `orientation`=0.9250245, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23673 AND `guid`=107142; -- Iron Rune Steelguard
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107143; -- Iron Rune Steelguard
UPDATE `creature` SET `position_x`=363.1111, `position_y`=-5866.7065, `position_z`=291.2633, `orientation`=0.05235988, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23673 AND `guid`=107144; -- Iron Rune Steelguard
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23673 AND `guid`=107145; -- Iron Rune Steelguard
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23673 AND `guid`=107146; -- Iron Rune Steelguard
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23673 AND `guid`=107147; -- Iron Rune Steelguard
UPDATE `creature` SET `position_x`=360.3212, `position_y`=-5735.7656, `position_z`=315.775, `orientation`=0.99483764, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107148; -- Iron Rune Steelguard (was 389.8, -5695.8, 301.5)
UPDATE `creature` SET `position_x`=383.9861, `position_y`=-5772.684, `position_z`=297.66992, `orientation`=0.10471976, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107149; -- Iron Rune Steelguard
UPDATE `creature` SET `position_x`=353.98785, `position_y`=-5726.316, `position_z`=326.0415, `orientation`=1.012291, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107150; -- Iron Rune Steelguard (was 346.5, -5722.6, 327.6)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23673 AND `guid`=107151; -- Iron Rune Steelguard
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107152; -- Iron Rune Steelguard
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107153; -- Iron Rune Steelguard
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107154; -- Iron Rune Steelguard
UPDATE `creature` SET `position_x`=380.1771, `position_y`=-5750.4463, `position_z`=314.38232, `orientation`=0.7330383, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107155; -- Iron Rune Steelguard (was 393.6, -5693.2, 299.9)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107157; -- Iron Rune Steelguard
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107158; -- Iron Rune Steelguard
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107159; -- Iron Rune Steelguard
UPDATE `creature` SET `position_x`=315, `position_y`=-5699.526, `position_z`=319.5073, `orientation`=0.62831855, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107160; -- Iron Rune Steelguard (was 323.4, -5705.8, 322.3)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107161; -- Iron Rune Steelguard
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107162; -- Iron Rune Steelguard
UPDATE `creature` SET `position_x`=377.28647, `position_y`=-5802.6113, `position_z`=298.62433, `orientation`=0.2268928, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23673 AND `guid`=107163; -- Iron Rune Steelguard (was 365.7, -5789.1, 280.6)
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23673 AND `guid`=107165; -- Iron Rune Steelguard
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23673 AND `guid`=107166; -- Iron Rune Steelguard
DELETE FROM `creature` WHERE `id`=23673 AND `guid` IN (140386, 140387, 140388);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(140386, 23673, 571, 0, 0, 1, 1, 1, 339.03125, -5715.3247, 326.2902, 0.6632251, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Rune Steelguard
(140387, 23673, 571, 0, 0, 1, 1, 1, 371.91147, -5921.144, 312.7472, 5.4454274, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Iron Rune Steelguard
(140388, 23673, 571, 0, 0, 1, 1, 1, 382.80557, -5909.5923, 309.64627, 5.9864793, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL); -- Iron Rune Steelguard
UPDATE `creature` SET `position_x`=204.05396, `position_y`=-5726.964, `position_z`=200.58939, `orientation`=0.9075712, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107209; -- Iron Rune Runemaster (was 184.2, -5705.6, 193.2)
UPDATE `creature` SET `position_x`=220.3193, `position_y`=-5829.6045, `position_z`=28.88758, `orientation`=1.6580628, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107210; -- Iron Rune Runemaster
UPDATE `creature` SET `position_x`=272.43658, `position_y`=-5828.174, `position_z`=84.21335, `orientation`=4.0142574, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107211; -- Iron Rune Runemaster (was 250.1, -5812.3, 74.8)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107212; -- Iron Rune Runemaster
UPDATE `creature` SET `position_x`=129.48543, `position_y`=-5787.478, `position_z`=25.414772, `orientation`=6.161012, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107213; -- Iron Rune Runemaster (was 144.7, -5762.9, -220)
UPDATE `creature` SET `position_x`=254.59763, `position_y`=-5840.7993, `position_z`=83.82928, `orientation`=3.054326, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107215; -- Iron Rune Runemaster (was 244.3, -5805.7, 70.7)
UPDATE `creature` SET `position_x`=250.67484, `position_y`=-5744.541, `position_z`=228.40082, `orientation`=3.8048177, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23675 AND `guid`=107216; -- Iron Rune Runemaster (was 247.3, -5721.3, 210.5)
UPDATE `creature` SET `position_x`=201.8366, `position_y`=-5678.214, `position_z`=294.041, `orientation`=4.363323, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23675 AND `guid`=107217; -- Iron Rune Runemaster
UPDATE `creature` SET `position_x`=203.21468, `position_y`=-5785.27, `position_z`=46.178795, `orientation`=0.57595867, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107218; -- Iron Rune Runemaster
UPDATE `creature` SET `position_x`=205.80824, `position_y`=-5816.614, `position_z`=69.780876, `orientation`=3.3684855, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107219; -- Iron Rune Runemaster (was 221.6, -5791.9, 64.4)
UPDATE `creature` SET `position_x`=154.58217, `position_y`=-5712.86, `position_z`=285.43085, `orientation`=4.2586036, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23675 AND `guid`=107221; -- Iron Rune Runemaster
UPDATE `creature` SET `position_x`=302.26572, `position_y`=-5778.738, `position_z`=83.939575, `orientation`=3.769911, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107223; -- Iron Rune Runemaster
UPDATE `creature` SET `position_x`=205.94308, `position_y`=-5689.238, `position_z`=286.602, `orientation`=4.5902157, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23675 AND `guid`=107225; -- Iron Rune Runemaster (was 123.1, -5724.6, 282.9)
UPDATE `creature` SET `position_x`=281.01508, `position_y`=-5756.496, `position_z`=268.5396, `orientation`=0.6632251, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23675 AND `guid`=107226; -- Iron Rune Runemaster (was 284.4, -5739.6, 249.5)
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107227; -- Iron Rune Runemaster
UPDATE `creature` SET `position_x`=188.99944, `position_y`=-5709.8145, `position_z`=286.602, `orientation`=4.4505897, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23675 AND `guid`=107228; -- Iron Rune Runemaster
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107229; -- Iron Rune Runemaster
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23675 AND `guid`=107230; -- Iron Rune Runemaster
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23675 AND `guid`=107231; -- Iron Rune Runemaster
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23675 AND `guid`=107241; -- Iron Rune Runemaster
UPDATE `creature` SET `position_x`=129.9889, `position_y`=-5772.102, `position_z`=38.528473, `orientation`=5.096361, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107243; -- Iron Rune Runemaster (was 127.7, -5761.3, 38.5)
UPDATE `creature` SET `position_x`=86.925514, `position_y`=-5779.543, `position_z`=21.451742, `orientation`=5.0265484, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23675 AND `guid`=107244; -- Iron Rune Runemaster (was 87.1, -5801.4, 6.8)
UPDATE `creature` SET `position_x`=337.2717, `position_y`=-5878.95, `position_z`=267.43457, `orientation`=1.7802358, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=23675 AND `guid`=107245; -- Iron Rune Runemaster (was 342.1, -5878.9, 267.4)
DELETE FROM `creature` WHERE `id`=23675 AND `guid` IN (140389, 140390, 140391, 140392, 140393, 140394, 140395, 140396, 140397, 140398, 140399, 140400, 140401);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(140389, 23675, 571, 0, 0, 1, 1, 1, 270.8896, -5791.093, 187.26913, 3.9793506, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Runemaster
(140390, 23675, 571, 0, 0, 1, 1, 1, 236.85338, -5754.3716, 194.53804, 4.049164, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Runemaster
(140391, 23675, 571, 0, 0, 1, 1, 1, 271.9992, -5932.1323, 164.14978, 3.054326, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Runemaster
(140392, 23675, 571, 0, 0, 1, 1, 1, 271.9623, -5866.188, 257.52466, 3.159046, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Rune Runemaster
(140393, 23675, 571, 0, 0, 1, 1, 1, 252.34009, -5864.039, 83.029655, 3.106686, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Runemaster
(140394, 23675, 571, 0, 0, 1, 1, 1, 191.97855, -5727.94, 144.64163, 4.363323, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Runemaster
(140395, 23675, 571, 0, 0, 1, 1, 1, 233.71077, -5727.243, 250.7025, 3.8397243, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Iron Rune Runemaster
(140396, 23675, 571, 0, 0, 1, 1, 1, 189.97858, -5717.484, 144.83011, 4.7996554, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Runemaster
(140397, 23675, 571, 0, 0, 1, 1, 1, 239.93816, -5912.3687, 74.70899, 3.159046, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Runemaster
(140398, 23675, 571, 0, 0, 1, 1, 1, 161.44545, -5759.2256, 44.941685, 5.2883477, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Rune Runemaster
(140399, 23675, 571, 0, 0, 1, 1, 1, 294.94525, -5899.7134, 256.7333, 3.2637656, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Rune Runemaster
(140400, 23675, 571, 0, 0, 1, 1, 1, 307.3234, -5962.97, 179.74962, 2.024582, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Rune Runemaster
(140401, 23675, 571, 0, 0, 1, 1, 1, 272.77347, -5973.8525, 146.0584, 3.106686, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL); -- Iron Rune Runemaster
DELETE FROM `creature_addon` WHERE `guid` IN (107035, 107039, 107043, 107044, 107045, 107046, 107047, 107048, 107050, 107051, 107052, 107053, 107055, 107056, 107057, 107058, 107059, 107060, 107061, 107062, 107063, 107068, 107069, 107070, 107071, 107072, 107073, 107074, 107075, 107076, 107077, 107078, 107079, 107080, 107081, 107141, 107142, 107143, 107144, 107145, 107146, 107147, 107148, 107149, 107150, 107151, 107152, 107153, 107154, 107155, 107157, 107158, 107159, 107160, 107161, 107162, 107163, 107165, 107166, 107209, 107210, 107211, 107212, 107213, 107215, 107216, 107217, 107218, 107219, 107221, 107223, 107225, 107226, 107227, 107228, 107229, 107230, 107231, 107241, 107243, 107244, 107245, 140373, 140374, 140375, 140376, 140377, 140378, 140379, 140380, 140381, 140382, 140383, 140384, 140385, 140386, 140387, 140388, 140389, 140390, 140391, 140392, 140393, 140394, 140395, 140396, 140397, 140398, 140399, 140400, 140401);
DELETE FROM `creature_template_addon` WHERE `entry` IN (23672, 23673, 23675);
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(23672, 0, 0, 0, 1, 233, 0, ''),
(23673, 0, 0, 0, 1, 375, 0, ''),
(23675, 0, 0, 0, 1, 375, 0, '');

-- Iron Dwarf Relics sit on 78 spots, but any capture that saw the whole site shows about half of them at once: a
-- collected relic comes back on another spot. All 78 go into one pool that keeps 40 up (AC's old count).
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119405; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119406; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=51739, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119416; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119417; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119418; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119419; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119420; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119421; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119422; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119423; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119424; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119425; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119426; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119427; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119428; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119445; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119446; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119448; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119449; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119450; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119453; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119454; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119457; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119458; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119459; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119463; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119464; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119467; -- Iron Dwarf Relic
UPDATE `creature` SET `position_x`=123.64388, `position_y`=-5793.833, `position_z`=13.060701, `orientation`=5.061455, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119470; -- Iron Dwarf Relic (was 129.6, -5791.2, 25.3)
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119471; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119472; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119473; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119477; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119478; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119479; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119480; -- Iron Dwarf Relic
UPDATE `creature` SET `position_x`=263.8979, `position_y`=-5690.765, `position_z`=118.98437, `orientation`=0.7679449, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119481; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119482; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119483; -- Iron Dwarf Relic
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24824 AND `guid`=119484; -- Iron Dwarf Relic
DELETE FROM `creature` WHERE `id`=24824 AND `guid` IN (140402, 140403, 140404, 140405, 140406, 140407, 140408, 140409, 140410, 140411, 140412, 140413, 140414, 140415, 140416, 140417, 140418, 140419, 140420, 140421, 140422, 140423, 140424, 140425, 140426, 140427, 140428, 140429, 140430, 140431, 140432, 140433, 140434, 140435, 140436, 140437, 140438, 140439);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(140402, 24824, 571, 0, 0, 1, 1, 0, 212.21289, -5695.428, 286.68048, 0.5934119, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140403, 24824, 571, 0, 0, 1, 1, 0, 258.83267, -5928.8643, 164.15129, 2.9670596, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Dwarf Relic
(140404, 24824, 571, 0, 0, 1, 1, 0, 206.89714, -5780.847, 46.17879, 5.3407073, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140405, 24824, 571, 0, 0, 1, 1, 0, 240.93565, -5920.8354, 74.708984, 1.4660766, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140406, 24824, 571, 0, 0, 1, 1, 0, 302.75208, -5779.5728, 83.816536, 2.268928, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Iron Dwarf Relic
(140407, 24824, 571, 0, 0, 1, 1, 0, 222.22966, -5736.635, 193.66182, 2.1816616, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Iron Dwarf Relic
(140408, 24824, 571, 0, 0, 1, 1, 0, 244.43571, -5817.3306, 69.780876, 5.8293996, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140409, 24824, 571, 0, 0, 1, 1, 0, 269.1923, -5820.3237, 84.227005, 4.886922, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140410, 24824, 571, 0, 0, 1, 1, 0, 224.52437, -5836.1816, 16.679241, 4.1887903, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140411, 24824, 571, 0, 0, 1, 1, 0, 231.4451, -5724.733, 250.70253, 5.4628806, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140412, 24824, 571, 0, 0, 1, 1, 0, 298.98697, -5905.265, 256.7333, 2.7052603, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140413, 24824, 571, 0, 0, 1, 1, 0, 256.15115, -5893.191, 83.07624, 0.10471976, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Iron Dwarf Relic
(140414, 24824, 571, 0, 0, 1, 1, 0, 254.09273, -5881.4673, 255.6641, 0.08726646, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140415, 24824, 571, 0, 0, 1, 1, 0, 165.60396, -5717.0776, 286.27255, 0.9773844, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140416, 24824, 571, 0, 0, 1, 1, 0, 308.9764, -5955.3984, 179.69632, 4.939282, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140417, 24824, 571, 0, 0, 1, 1, 0, 240.64421, -5737.565, 228.40082, 5.6548667, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140418, 24824, 571, 0, 0, 1, 1, 0, 279.6254, -5737.102, 260.21466, 4.764749, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140419, 24824, 571, 0, 0, 1, 1, 0, 206.82379, -5819.4355, 69.780876, 3.1939526, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140420, 24824, 571, 0, 0, 1, 1, 0, 267.62653, -5847.983, 84.26003, 5.2359877, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140421, 24824, 571, 0, 0, 1, 1, 0, 304.53506, -5963.8286, 179.70906, 0.7330383, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140422, 24824, 571, 0, 0, 1, 1, 0, 273.89264, -5978.016, 146.0584, 3.8397243, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140423, 24824, 571, 0, 0, 1, 1, 0, 302.60757, -5906.8755, 163.88304, 3.2637656, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140424, 24824, 571, 0, 0, 1, 1, 0, 287.4967, -5767.7646, 260.0978, 1.9024088, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140425, 24824, 571, 0, 0, 1, 1, 0, 182.91856, -5882.173, 5.6094036, 0.017453292, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140426, 24824, 571, 0, 0, 1, 1, 0, 148.47115, -5845.527, 7.5766716, 1.1693705, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140427, 24824, 571, 0, 0, 1, 1, 0, 206.9376, -5828.5513, 10.873694, 0.31415927, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140428, 24824, 571, 0, 0, 1, 1, 0, 300.7689, -5798.7397, 82.20884, 5.1661744, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140429, 24824, 571, 0, 0, 1, 1, 0, 294.4899, -5744.865, 95.61351, 5.794493, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140430, 24824, 571, 0, 0, 1, 1, 0, 254.71017, -5747.11, 228.90082, 5.6199603, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140431, 24824, 571, 0, 0, 1, 1, 0, 200.08089, -5813.42, 11.043921, 5.550147, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140432, 24824, 571, 0, 0, 1, 1, 0, 114.74088, -5859.541, 7.9028816, 0.6806784, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140433, 24824, 571, 0, 0, 1, 1, 0, 138.90256, -5834.269, 8.369625, 4.4331365, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140434, 24824, 571, 0, 0, 1, 1, 0, 205.96788, -5706.8145, 242.25038, 5.2708945, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 51739, 1, NULL), -- Iron Dwarf Relic
(140435, 24824, 571, 0, 0, 1, 1, 0, 312.53006, -5816.143, 82.46411, 5.951573, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140436, 24824, 571, 0, 0, 1, 1, 0, 218.25337, -5826.6875, 29.083195, 0.9773844, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL), -- Iron Dwarf Relic
(140437, 24824, 571, 0, 0, 1, 1, 0, 157.64996, -5841.887, 7.2072616, 4.6251225, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140438, 24824, 571, 0, 0, 1, 1, 0, 156.12923, -5770.7783, 26.42279, 2.6354473, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 1, NULL), -- Iron Dwarf Relic
(140439, 24824, 571, 0, 0, 1, 1, 0, 333.24847, -5747.3027, 273.86465, 2.7750735, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 47720, 1, NULL); -- Iron Dwarf Relic
DELETE FROM `pool_template` WHERE `entry`=300;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(300, 40, 'Baelgun''s Excavation Site - Iron Dwarf Relic');
DELETE FROM `pool_creature` WHERE `guid` IN (119405, 119406, 119416, 119417, 119418, 119419, 119420, 119421, 119422, 119423, 119424, 119425, 119426, 119427, 119428, 119445, 119446, 119448, 119449, 119450, 119453, 119454, 119457, 119458, 119459, 119463, 119464, 119467, 119470, 119471, 119472, 119473, 119477, 119478, 119479, 119480, 119481, 119482, 119483, 119484, 140402, 140403, 140404, 140405, 140406, 140407, 140408, 140409, 140410, 140411, 140412, 140413, 140414, 140415, 140416, 140417, 140418, 140419, 140420, 140421, 140422, 140423, 140424, 140425, 140426, 140427, 140428, 140429, 140430, 140431, 140432, 140433, 140434, 140435, 140436, 140437, 140438, 140439);
INSERT INTO `pool_creature` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(119405, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119406, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119416, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119417, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119418, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119419, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119420, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119421, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119422, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119423, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119424, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119425, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119426, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119427, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119428, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119445, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119446, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119448, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119449, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119450, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119453, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119454, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119457, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119458, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119459, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119463, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119464, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119467, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119470, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119471, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119472, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119473, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119477, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119478, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119479, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119480, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119481, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119482, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119483, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(119484, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140402, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140403, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140404, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140405, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140406, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140407, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140408, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140409, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140410, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140411, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140412, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140413, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140414, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140415, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140416, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140417, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140418, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140419, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140420, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140421, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140422, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140423, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140424, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140425, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140426, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140427, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140428, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140429, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140430, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140431, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140432, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140433, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140434, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140435, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140436, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140437, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140438, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic'),
(140439, 300, 0, 'Baelgun''s Excavation Site - Iron Dwarf Relic');

-- Iron Rune Golems: 14 stand on fixed spots. The other 13 walk back and forth between the dig levels on their own
-- paths (three walk loops); each path is the nodes every capture repeats, and the patrollers spawn where the Retail
-- spawn time puts them, else on a sniffed sighting. They turn at each end without a pause. Fights with the
-- elementals are not scripted: the elementals' faction is hostile to the Iron Dwarves, so they start on their own.
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115298; -- Iron Rune Golem
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115380; -- Iron Rune Golem
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115381; -- Iron Rune Golem
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115382; -- Iron Rune Golem
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115383; -- Iron Rune Golem
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115384; -- Iron Rune Golem
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115385; -- Iron Rune Golem
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115386; -- Iron Rune Golem
UPDATE `creature` SET `position_x`=259.3858, `position_y`=-5879.9824, `position_z`=83.07624, `orientation`=6.007002, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115405; -- Iron Rune Golem (was 255.1, -5819, 69.8), patrol
UPDATE `creature` SET `position_x`=224.71213, `position_y`=-5715.515, `position_z`=194.1003, `orientation`=5.4502163, `VerifiedBuild`=54901, `CreateObject`=1 WHERE `id`=24271 AND `guid`=115406; -- Iron Rune Golem (was 227.7, -5716.3, 194.7), patrol
UPDATE `creature` SET `position_x`=204.43674, `position_y`=-5705.229, `position_z`=142.70679, `orientation`=0.91357, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115426; -- Iron Rune Golem (was 239.7, -5681.2, 129.8), patrol
UPDATE `creature` SET `position_x`=301.99344, `position_y`=-5766.381, `position_z`=260.0978, `orientation`=2.2946253, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115430; -- Iron Rune Golem (was 172.1, -5698.6, 286.3), patrol
UPDATE `creature` SET `position_x`=331.10037, `position_y`=-5773.266, `position_z`=266.5308, `orientation`=2.375586, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=24271 AND `guid`=115446; -- Iron Rune Golem (was 334, -5775.9, 267.1), patrol
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115447; -- Iron Rune Golem
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115448; -- Iron Rune Golem
UPDATE `creature` SET `position_x`=99.766685, `position_y`=-5780.93, `position_z`=14.888068, `orientation`=0.2208544, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115450; -- Iron Rune Golem (was 137.9, -5750.4, 37), patrol
UPDATE `creature` SET `position_x`=212.79205, `position_y`=-5794.6113, `position_z`=38.244762, `orientation`=2.2908256, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115451; -- Iron Rune Golem (was 167.5, -5770.8, 42), patrol
UPDATE `creature` SET `position_x`=138.38885, `position_y`=-5867.554, `position_z`=6.559148, `orientation`=2.7926548, `MovementType`=2, `VerifiedBuild`=68887, `CreateObject`=1 WHERE `id`=24271 AND `guid`=115453; -- Iron Rune Golem (was 73.7, -5817.1, 5.9), patrol
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115454; -- Iron Rune Golem
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115456; -- Iron Rune Golem
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115457; -- Iron Rune Golem
UPDATE `creature` SET `position_x`=218.61719, `position_y`=-5837.931, `position_z`=16.67711, `orientation`=1.9598235, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115458; -- Iron Rune Golem (was 220, -5839.2, 17.1), patrol
UPDATE `creature` SET `position_x`=109.49311, `position_y`=-5830.4434, `position_z`=5.5015945, `orientation`=0.5016613, `MovementType`=2, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115459; -- Iron Rune Golem, patrol
UPDATE `creature` SET `position_x`=303.86655, `position_y`=-5825.5107, `position_z`=192.31752, `orientation`=2.3479075, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24271 AND `guid`=115460; -- Iron Rune Golem (was 287.6, -5792.9, 192.4), patrol
DELETE FROM `creature` WHERE `id`=24271 AND `guid` IN (140440, 140441, 140442);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(140440, 24271, 571, 0, 0, 1, 1, 0, 270.5119, -5702.3804, 282.4927, 4.782723, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 66044, 1, NULL), -- Iron Rune Golem, patrol
(140441, 24271, 571, 0, 0, 1, 1, 0, 325.55203, -5824.8706, 261.87747, 1.7758913, 300, 0, 0, 1, 0, 2, 0, 0, 0, '', 66044, 1, NULL), -- Iron Rune Golem, patrol
(140442, 24271, 571, 0, 0, 1, 1, 0, 147.22942, -5793.0063, 8.300831, 4.904375, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL); -- Iron Rune Golem
DELETE FROM `creature_addon` WHERE `guid` IN (115405, 115406, 115426, 115430, 115446, 115450, 115451, 115453, 115458, 115459, 115460, 140440, 140441);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(115405, 1154050, 0, 0, 1, 0, 0, ''),
(115406, 1154060, 0, 0, 1, 0, 0, ''),
(115426, 1154260, 0, 0, 1, 0, 0, ''),
(115430, 1154300, 0, 0, 1, 0, 0, ''),
(115446, 1154460, 0, 0, 1, 0, 0, ''),
(115450, 1154500, 0, 0, 1, 0, 0, ''),
(115451, 1154510, 0, 0, 1, 0, 0, ''),
(115453, 1154530, 0, 0, 1, 0, 0, ''),
(115458, 1154580, 0, 0, 1, 0, 0, ''),
(115459, 1154590, 0, 0, 1, 0, 0, ''),
(115460, 1154600, 0, 0, 1, 0, 0, ''),
(140440, 1404400, 0, 0, 1, 0, 0, ''),
(140441, 1404410, 0, 0, 1, 0, 0, '');
DELETE FROM `waypoint_data` WHERE `id` IN (1154050, 1154060, 1154260, 1154300, 1154460, 1154500, 1154510, 1154530, 1154580, 1154590, 1154600, 1404400, 1404410);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1154050, 1, 264.8106, -5877.01, 82.97623, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 2, 268.63022, -5882.6025, 83.095245, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 3, 270.0747, -5892.7646, 74.957794, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 4, 264.3367, -5893.727, 74.76738, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 5, 259.21902, -5881.078, 70.25343, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 6, 252.43414, -5873.182, 63.119675, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 7, 254.99414, -5850.3164, 55.848293, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 8, 252.5816, -5835.1323, 62.20607, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 9, 255.12978, -5819.0103, 69.69209, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 10, 211.39133, -5816.4746, 69.69209, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 11, 211.12022, -5802.284, 70.436714, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 12, 212.86188, -5789.4814, 64.36397, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 13, 235.93517, -5791.4067, 64.36397, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 14, 245.4534, -5797.0596, 67.19838, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 15, 250.82812, -5812.8105, 75.4805, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 16, 261.54102, -5823.762, 84.095764, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 17, 257.9788, -5846.7104, 83.03807, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154050, 18, 259.31235, -5869.889, 82.92248, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 1, 224.71213, -5715.515, 194.1003, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 2, 215.09517, -5704.9976, 193.39229, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 3, 200.06277, -5699.7573, 193.16084, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 4, 183.34163, -5704.6284, 193.15237, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 5, 173.82048, -5705.77, 188.4351, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 6, 171.68674, -5712.9644, 187.51468, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 7, 147.40234, -5710.8203, 187.94644, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 8, 171.68674, -5712.9644, 187.51468, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 9, 173.82048, -5705.77, 188.4351, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 10, 183.34163, -5704.6284, 193.15237, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 11, 200.06277, -5699.7573, 193.16084, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 12, 215.09517, -5704.9976, 193.39229, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 13, 224.71213, -5715.515, 194.1003, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 14, 222.62848, -5728.678, 193.42665, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 15, 233.93555, -5735.4604, 194.20805, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 16, 251.33876, -5751.7114, 194.6009, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 17, 271.3314, -5764.2324, 191.26752, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 18, 284.2673, -5771.4346, 193.27222, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 19, 295.21875, -5780.6035, 194.54805, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 20, 306.21964, -5781.077, 197.0643, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 21, 300.87192, -5791.4917, 204.39523, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 22, 298.18777, -5799.4062, 204.39522, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 23, 300.87192, -5791.4917, 204.39523, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 24, 306.21964, -5781.077, 197.0643, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 25, 295.21875, -5780.6035, 194.54805, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 26, 284.2673, -5771.4346, 193.27222, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 27, 271.3314, -5764.2324, 191.26752, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 28, 251.33876, -5751.7114, 194.6009, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 29, 233.93555, -5735.4604, 194.20805, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154060, 30, 222.62848, -5728.678, 193.42665, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 1, 199.58186, -5711.1973, 143.25354, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 2, 212.13394, -5695.267, 143.90318, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 3, 239.45433, -5681.1, 129.60597, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 4, 252.08252, -5684.2583, 124.928604, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 5, 266.5676, -5705.1846, 113.18493, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 6, 273.99777, -5712.0425, 110.80959, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 7, 304.75314, -5705.069, 102.66621, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 8, 309.13684, -5715.2485, 98.684906, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 9, 288.20303, -5732.78, 96.41767, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 10, 286.97, -5755.559, 89.70255, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 11, 300.52213, -5793.759, 81.99729, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 12, 309.8487, -5808.7783, 82.092125, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 13, 304.7255, -5828.94, 82.98307, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 14, 280.04742, -5837.8716, 84.588165, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 15, 304.7255, -5828.94, 82.98307, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 16, 309.8487, -5808.7783, 82.092125, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 17, 300.52213, -5793.759, 81.99729, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 18, 286.97, -5755.559, 89.70255, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 19, 288.20303, -5732.78, 96.41767, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 20, 309.13684, -5715.2485, 98.684906, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 21, 304.75314, -5705.069, 102.66621, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 22, 273.99777, -5712.0425, 110.80959, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 23, 266.5676, -5705.1846, 113.18493, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 24, 252.08252, -5684.2583, 124.928604, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 25, 239.45433, -5681.1, 129.60597, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154260, 26, 212.13394, -5695.267, 143.90318, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 1, 301.64612, -5765.8115, 260.00458, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 2, 291.17563, -5754.1416, 268.44208, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 3, 285.61096, -5746.579, 268.44208, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 4, 276.63077, -5738.8423, 260.12958, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 5, 267.43967, -5735.059, 260.12958, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 6, 256.85727, -5728.2476, 251.07988, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 7, 232.90169, -5722.2188, 250.614, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 8, 224.74788, -5713.3105, 242.16084, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 9, 208.66786, -5702.483, 242.16086, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 10, 230.93062, -5708.6006, 242.16086, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 11, 241.78, -5715.894, 235.4073, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 12, 249.20265, -5727.971, 229.08765, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 13, 265.01096, -5743.319, 228.3171, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 14, 274.39886, -5755.0146, 222.33865, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 15, 283.132, -5765.486, 217.20766, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 16, 308.01797, -5784.352, 213.66113, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 17, 283.132, -5765.486, 217.20766, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 18, 274.39886, -5755.0146, 222.33865, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 19, 265.01096, -5743.319, 228.3171, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 20, 249.20265, -5727.971, 229.08765, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 21, 241.78, -5715.894, 235.4073, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 22, 230.93062, -5708.6006, 242.16086, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 23, 208.66786, -5702.483, 242.16086, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 24, 224.74788, -5713.3105, 242.16084, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 25, 232.90169, -5722.2188, 250.614, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 26, 256.85727, -5728.2476, 251.07988, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 27, 267.43967, -5735.059, 260.12958, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 28, 276.63077, -5738.8423, 260.12958, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 29, 285.61096, -5746.579, 268.44208, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154300, 30, 291.17563, -5754.1416, 268.44208, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 1, 333.9965, -5776.0522, 266.4626, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 2, 365.8738, -5783.057, 278.40448, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 3, 394.4373, -5796.9805, 296.78375, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 4, 365.8738, -5783.057, 278.40448, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 5, 333.9965, -5776.0522, 266.4626, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 6, 302.61127, -5745.9004, 268.72668, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 7, 286.8341, -5721.2856, 279.79642, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 8, 244.14914, -5703.499, 283.02182, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 9, 210.93983, -5688.631, 286.7363, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 10, 198.47054, -5701.293, 286.53583, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 11, 172.86421, -5702.814, 286.17645, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 12, 146.64182, -5704.43, 285.7702, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 13, 172.86421, -5702.814, 286.17645, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 14, 198.47054, -5701.293, 286.53583, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 15, 210.93983, -5688.631, 286.7363, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 16, 244.14914, -5703.499, 283.02182, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 17, 286.8341, -5721.2856, 279.79642, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154460, 18, 302.61127, -5745.9004, 268.72668, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 1, 96.70888, -5776.226, 14.746808, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 2, 107.36415, -5779.2246, 14.692092, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 3, 106.75727, -5770.014, 14.692092, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 4, 85.84017, -5774.18, 21.363968, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 5, 83.32954, -5765.468, 21.363968, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 6, 102.48687, -5764.135, 29.848343, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 7, 101.65907, -5774.5356, 29.848343, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 8, 112.21322, -5772.885, 38.259476, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 9, 119.21951, -5765.085, 38.442093, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 10, 128.05067, -5762.307, 38.442093, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 11, 129.20183, -5749.196, 39.638474, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 12, 136.96658, -5749.634, 37.67924, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 13, 147.25314, -5760.104, 26.300884, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 14, 136.96658, -5749.634, 37.67924, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 15, 129.20183, -5749.196, 39.638474, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 16, 128.05067, -5762.307, 38.442093, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 17, 119.21951, -5765.085, 38.442093, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 18, 112.21322, -5772.885, 38.259476, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 19, 101.65907, -5774.5356, 29.848343, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 20, 102.48687, -5764.135, 29.848343, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 21, 83.32954, -5765.468, 21.363968, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 22, 85.84017, -5774.18, 21.363968, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 23, 106.75727, -5770.014, 14.692092, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154500, 24, 107.36415, -5779.2246, 14.692092, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 1, 215.15994, -5793.4253, 38.160843, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 2, 205.25716, -5786.021, 38.676468, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 3, 183.0384, -5797.636, 38.414406, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 4, 171.78157, -5782.3423, 37.930008, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 5, 164.52881, -5787.2363, 32.31859, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 6, 159.28976, -5785.74, 32.149548, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 7, 151.10861, -5774.3066, 26.13093, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 8, 155.49567, -5770.3057, 26.348225, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 9, 151.72917, -5765.8027, 26.371494, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 10, 140.7445, -5774.1807, 18.65168, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 11, 132.94304, -5779.97, 18.63697, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 12, 126.270515, -5784.94, 12.932308, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 13, 117.67524, -5791.0884, 12.983558, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 14, 126.270515, -5784.94, 12.932308, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 15, 132.94304, -5779.97, 18.63697, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 16, 140.7445, -5774.1807, 18.65168, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 17, 151.72917, -5765.8027, 26.371494, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 18, 155.49567, -5770.3057, 26.348225, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 19, 151.10861, -5774.3066, 26.13093, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 20, 159.28976, -5785.74, 32.149548, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 21, 164.52881, -5787.2363, 32.31859, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 22, 171.78157, -5782.3423, 37.930008, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 23, 183.0384, -5797.636, 38.414406, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154510, 24, 205.25716, -5786.021, 38.676468, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154530, 1, 142.01357, -5871.9697, 6.2602663, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154530, 2, 178.69089, -5871.585, 6.771954, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154530, 3, 142.01357, -5871.9697, 6.2602663, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154530, 4, 104.57628, -5877.884, 6.6319647, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154530, 5, 87.126305, -5869.1807, 4.282331, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154530, 6, 85.55184, -5859.901, 4.202551, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154530, 7, 80.59641, -5830.9966, 4.7189293, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154530, 8, 85.55184, -5859.901, 4.202551, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154530, 9, 87.126305, -5869.1807, 4.282331, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154530, 10, 104.57628, -5877.884, 6.6319647, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 1, 219.17393, -5837.803, 16.58906, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 2, 212.01231, -5821.819, 22.256744, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 3, 205.25618, -5801.9336, 29.973343, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 4, 207.6824, -5798.6235, 29.967093, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 5, 217.76129, -5805.5767, 29.473923, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 6, 230.36697, -5803.287, 29.744957, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 7, 234.83838, -5815.3115, 35.531933, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 8, 239.30026, -5826.1133, 41.057503, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 9, 248.84543, -5836.4155, 40.366005, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 10, 233.41689, -5856.28, 25.031364, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 11, 219.08876, -5861.9604, 15.88789, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 12, 215.55469, -5853.6816, 13.307158, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154580, 13, 221.39133, -5845.834, 12.577044, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154590, 1, 113.83543, -5826.725, 5.640876, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154590, 2, 126.95543, -5820.895, 6.780827, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154590, 3, 149.58496, -5812.41, 6.8748736, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154590, 4, 178.24767, -5826.068, 8.9923525, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154590, 5, 179.81075, -5845.738, 9.5659275, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154590, 6, 172.49376, -5867, 7.469677, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154590, 7, 150.73248, -5872.045, 6.5154915, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154590, 8, 128.22038, -5863.88, 7.024271, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154590, 9, 115.21191, -5847.7896, 8.364695, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 1, 299.36914, -5820.961, 190.9964, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 2, 309.26807, -5830.86, 195.88397, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 3, 299.36914, -5820.961, 190.9964, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 4, 289.5945, -5807.495, 191.9358, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 5, 288.12576, -5793.75, 191.63513, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 6, 278.28983, -5787.0713, 187.17647, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 7, 271.455, -5779.736, 187.17648, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 8, 263.7228, -5772.6235, 178.30148, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 9, 257.5982, -5765.5786, 178.30148, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 10, 249.92665, -5758.7017, 169.98897, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 11, 245.73128, -5749.685, 169.98897, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 12, 238.4595, -5743.2803, 161.58084, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 13, 232.93294, -5732.3843, 161.59834, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 14, 223.97151, -5728.7715, 153.1921, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 15, 213.68045, -5731.1035, 153.1921, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 16, 203.92513, -5729.546, 144.83698, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 17, 186.09853, -5719.8076, 144.6094, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 18, 203.92513, -5729.546, 144.83698, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 19, 213.68045, -5731.1035, 153.1921, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 20, 223.97151, -5728.7715, 153.1921, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 21, 232.93294, -5732.3843, 161.59834, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 22, 238.4595, -5743.2803, 161.58084, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 23, 245.73128, -5749.685, 169.98897, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 24, 249.92665, -5758.7017, 169.98897, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 25, 257.5982, -5765.5786, 178.30148, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 26, 263.7228, -5772.6235, 178.30148, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 27, 271.455, -5779.736, 187.17648, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 28, 278.28983, -5787.0713, 187.17647, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 29, 288.12576, -5793.75, 191.63513, NULL, 0, 0, 0, 0, 0, 100, 0),
(1154600, 30, 289.5945, -5807.495, 191.9358, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404400, 1, 270.66544, -5704.5415, 281.7515, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404400, 2, 269.4121, -5686.7695, 289.61026, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404400, 3, 282.00656, -5658.433, 305.7957, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404400, 4, 269.4121, -5686.7695, 289.61026, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404400, 5, 270.66544, -5704.5415, 281.7515, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404400, 6, 283.58267, -5710.068, 280.1561, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404400, 7, 305.42188, -5736.2812, 269.2252, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404400, 8, 328.5789, -5767.6646, 266.7354, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404400, 9, 305.42188, -5736.2812, 269.2252, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404400, 10, 283.58267, -5710.068, 280.1561, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404410, 1, 325.99252, -5826.9883, 261.64453, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404410, 2, 320.63077, -5800.238, 265.42142, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404410, 3, 325.99252, -5826.9883, 261.64453, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404410, 4, 331.0957, -5856.342, 260.79474, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404410, 5, 318.92612, -5867.9985, 257.0921, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404410, 6, 309.3521, -5878.251, 255.44148, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404410, 7, 303.77237, -5903.885, 256.6385, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404410, 8, 309.3521, -5878.251, 255.44148, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404410, 9, 318.92612, -5867.9985, 257.0921, NULL, 0, 0, 0, 0, 0, 100, 0),
(1404410, 10, 331.0957, -5856.342, 260.79474, NULL, 0, 0, 0, 0, 0, 100, 0);

-- Rampaging Earth Elementals: 34 spawns, each seen in three or more captures; two neighbouring spots count as one
-- spawn unless a capture shows both alive at once. The ground-level ones wander about their spawn (the radius covers
-- nine in ten of their sniffed walks, 5-10 yd); the ones up on the dig levels never walk out of combat.
UPDATE `creature` SET `position_x`=216.49132, `position_y`=-5790.408, `position_z`=64.398865, `orientation`=2.9439056, `wander_distance`=10, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24340 AND `guid`=97990; -- Rampaging Earth Elemental (was 253.1, -5793, 75)
UPDATE `creature` SET `position_x`=259.1857, `position_y`=-5771.928, `position_z`=178.3885, `orientation`=0.36944768, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24340 AND `guid`=97994; -- Rampaging Earth Elemental (was 263, -5766.2, 164.2)
UPDATE `creature` SET `position_x`=197.76851, `position_y`=-5725.934, `position_z`=144.8798, `orientation`=3.655982, `wander_distance`=6, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=97996; -- Rampaging Earth Elemental (was 202, -5712.5, 143.5)
UPDATE `creature` SET `position_x`=304.69144, `position_y`=-5826.2344, `position_z`=192.8188, `orientation`=3.9076352, `MovementType`=1, `wander_distance`=5, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24340 AND `guid`=97998; -- Rampaging Earth Elemental (was 309.6, -5817.2, 199.8)
UPDATE `creature` SET `position_x`=174.57722, `position_y`=-5693.789, `position_z`=286.17645, `orientation`=4.9522247, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=97999; -- Rampaging Earth Elemental (was 169.3, -5695.8, 286.3)
UPDATE `creature` SET `position_x`=298.302, `position_y`=-5765.7246, `position_z`=260.09778, `orientation`=3.7618337, `wander_distance`=9, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98000; -- Rampaging Earth Elemental (was 285.9, -5766.5, 260.1)
UPDATE `creature` SET `position_x`=340.934, `position_y`=-5880.1694, `position_z`=263.21762, `orientation`=5.971854, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24340 AND `guid`=98001; -- Rampaging Earth Elemental (was 341.8, -5879.7, 266.7)
UPDATE `creature` SET `position_x`=246.24089, `position_y`=-5748.152, `position_z`=194.53802, `orientation`=5.0440016, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98002; -- Rampaging Earth Elemental (was 261.5, -5753.8, 191.5)
UPDATE `creature` SET `position_x`=115.34654, `position_y`=-5902.184, `position_z`=3.8896012, `orientation`=3.7281446, `wander_distance`=10, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98003; -- Rampaging Earth Elemental (was 110, -5898.3, 3.7)
UPDATE `creature` SET `position_x`=125.52007, `position_y`=-5749.082, `position_z`=41.04433, `orientation`=0.6476832, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98004; -- Rampaging Earth Elemental (was 122.1, -5751.5, 40.7)
UPDATE `creature` SET `position_x`=116.44759, `position_y`=-5959.7017, `position_z`=5.8016396, `orientation`=3.549113, `wander_distance`=10, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98005; -- Rampaging Earth Elemental (was 117.1, -5957.2, 5.8)
UPDATE `creature` SET `position_x`=85.27528, `position_y`=-5849.4507, `position_z`=3.7898014, `orientation`=6.222354, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98006; -- Rampaging Earth Elemental (was 83.9, -5855.2, 3.8)
UPDATE `creature` SET `position_x`=59.90945, `position_y`=-5885.723, `position_z`=1.9121944, `orientation`=1.0195843, `wander_distance`=10, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98007; -- Rampaging Earth Elemental (was 67.7, -5898.3, 4.7)
UPDATE `creature` SET `position_x`=179.82137, `position_y`=-5819.8003, `position_z`=9.454935, `orientation`=4.3928275, `wander_distance`=10, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98008; -- Rampaging Earth Elemental (was 185, -5819, 9.8)
UPDATE `creature` SET `position_x`=241.9224, `position_y`=-5719.854, `position_z`=250.7025, `orientation`=3.498544, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98009; -- Rampaging Earth Elemental (was 251.2, -5721.4, 251.2)
UPDATE `creature` SET `position_x`=186.80301, `position_y`=-5893.0396, `position_z`=6.9977336, `orientation`=5.723389, `wander_distance`=9, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98010; -- Rampaging Earth Elemental (was 192.5, -5894.7, 6.6)
UPDATE `creature` SET `position_x`=86.594345, `position_y`=-5919.4707, `position_z`=5.5630236, `orientation`=0.007816993, `wander_distance`=6, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98011; -- Rampaging Earth Elemental (was 88.9, -5915.6, 6.1)
UPDATE `creature` SET `position_x`=141.86705, `position_y`=-5933.996, `position_z`=6.6325617, `orientation`=5.3551645, `wander_distance`=10, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98012; -- Rampaging Earth Elemental (was 145.7, -5935.7, 7)
UPDATE `creature` SET `position_x`=304.6038, `position_y`=-5827.3657, `position_z`=83.01206, `orientation`=1.516523, `wander_distance`=10, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98013; -- Rampaging Earth Elemental (was 297.4, -5839.9, 84.2)
UPDATE `creature` SET `position_x`=183.51921, `position_y`=-5777.4355, `position_z`=7.7335286, `orientation`=5.6572876, `MovementType`=1, `wander_distance`=10, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98014; -- Rampaging Earth Elemental
UPDATE `creature` SET `position_x`=294.13287, `position_y`=-5707.124, `position_z`=279.9548, `orientation`=4.245625, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98015; -- Rampaging Earth Elemental (was 297.4, -5710.9, 279.2)
UPDATE `creature` SET `position_x`=234.34502, `position_y`=-5795.5674, `position_z`=32.750225, `orientation`=4.0364265, `wander_distance`=9, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98016; -- Rampaging Earth Elemental (was 236.8, -5794, 34.2)
UPDATE `creature` SET `position_x`=159.80563, `position_y`=-5710.6465, `position_z`=189.2555, `orientation`=2.1536198, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=24340 AND `guid`=98017; -- Rampaging Earth Elemental (was 164.9, -5711.7, 189.2)
DELETE FROM `creature` WHERE `id`=24340 AND `guid` IN (140443, 140444, 140445, 140446, 140447, 140448, 140449, 140450, 140451, 140452, 140453);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(140443, 24340, 571, 0, 0, 1, 1, 0, 340.91238, -5788.099, 270.71152, 2.8386323, 300, 9, 0, 1, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Rampaging Earth Elemental
(140444, 24340, 571, 0, 0, 1, 1, 0, 235.05614, -5740.602, 161.59834, 1.9707425, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Rampaging Earth Elemental
(140445, 24340, 571, 0, 0, 1, 1, 0, 328.88025, -5854.5376, 259.92697, 0.8607965, 300, 9, 0, 1, 0, 1, 0, 0, 0, '', 52237, 1, NULL), -- Rampaging Earth Elemental
(140446, 24340, 571, 0, 0, 1, 1, 0, 277.62933, -5755.6475, 221.4274, 4.542581, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Rampaging Earth Elemental
(140447, 24340, 571, 0, 0, 1, 1, 0, 240.79318, -5847.592, 32.056892, 2.1174057, 300, 8, 0, 1, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Rampaging Earth Elemental
(140448, 24340, 571, 0, 0, 1, 1, 0, 226.70465, -5714.4297, 194.53307, 5.280174, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Rampaging Earth Elemental
(140449, 24340, 571, 0, 0, 1, 1, 0, 262.77588, -5924.525, 83.78878, 1.1161063, 300, 7, 0, 1, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Rampaging Earth Elemental
(140450, 24340, 571, 0, 0, 1, 1, 0, 260.75626, -5876.2856, 82.9706, 2.0348244, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Rampaging Earth Elemental
(140451, 24340, 571, 0, 0, 1, 1, 0, 153.53255, -5783.617, 8.631684, 5.162974, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Rampaging Earth Elemental
(140452, 24340, 571, 0, 0, 1, 1, 0, 332.62857, -5889.08, 255.59247, 3.4007757, 300, 10, 0, 1, 0, 1, 0, 0, 0, '', 51739, 1, NULL), -- Rampaging Earth Elemental
(140453, 24340, 571, 0, 0, 1, 1, 0, 86.48243, -5784.7603, 8.774385, 5.105227, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL); -- Rampaging Earth Elemental

-- Lion Seals on the beach below the dig: each spawn is where the Retail spawn time puts it, and all of them wander. AC
-- picks a random point at half to full range, so the range is the radius nine in ten sniffed walks stay within
-- (3-10 yd). Every AC row lands on a sniffed spawn; the spawns AC lacked are added.
UPDATE `creature` SET `position_x`=187.14307, `position_y`=-6075.2305, `position_z`=5.8063254, `orientation`=3.1670878, `wander_distance`=6, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102751; -- Bull Lion Seal
UPDATE `creature` SET `position_x`=247.08589, `position_y`=-6109.1914, `position_z`=1.4956794, `orientation`=1.0085266, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102752; -- Bull Lion Seal
UPDATE `creature` SET `position_x`=241.65897, `position_y`=-6222.3, `position_z`=1.1309874, `orientation`=4.109909, `wander_distance`=4, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102754; -- Bull Lion Seal (was 241, -6223.5, 1)
UPDATE `creature` SET `position_x`=237.90425, `position_y`=-6186.773, `position_z`=2.1490703, `orientation`=1.6656221, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102755; -- Bull Lion Seal (was 238, -6188.1, 2.2)
UPDATE `creature` SET `position_x`=276.1504, `position_y`=-6234.5537, `position_z`=1.1971334, `orientation`=0.62831855, `wander_distance`=4, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102762; -- Bull Lion Seal (was 277.1, -6234.9, 1)
UPDATE `creature` SET `position_x`=120.37153, `position_y`=-6182.8438, `position_z`=2.5125873, `orientation`=3.3822544, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102763; -- Bull Lion Seal
UPDATE `creature` SET `position_x`=75.12381, `position_y`=-6112.0234, `position_z`=1.4284924, `orientation`=5.7228665, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102764; -- Bull Lion Seal (was 73.9, -6113.3, 1.5)
UPDATE `creature` SET `position_x`=91.19401, `position_y`=-6071.7847, `position_z`=0.34522235, `orientation`=6.0903435, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102765; -- Bull Lion Seal
UPDATE `creature` SET `position_x`=122.43652, `position_y`=-6110.721, `position_z`=2.2886682, `orientation`=0.7208195, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102766; -- Bull Lion Seal (was 122.3, -6107.8, 2.4)
UPDATE `creature` SET `position_x`=49.03266, `position_y`=-6073.8296, `position_z`=2.2381492, `orientation`=6.1765647, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102767; -- Bull Lion Seal
UPDATE `creature` SET `position_x`=24.251194, `position_y`=-6053.0537, `position_z`=1.0264024, `orientation`=1.8455757, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102768; -- Bull Lion Seal (was 23.8, -6051.1, 1.5)
UPDATE `creature` SET `position_x`=195.34082, `position_y`=-6169.694, `position_z`=4.2037687, `orientation`=1.4152025, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102769; -- Bull Lion Seal (was 193, -6168.4, 4.3)
UPDATE `creature` SET `position_x`=294.1806, `position_y`=-6168.971, `position_z`=2.5181663, `orientation`=0.62958664, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23886 AND `guid`=102770; -- Bull Lion Seal (was 295.7, -6167.7, 3.1)
DELETE FROM `creature` WHERE `id`=23886 AND `guid` IN (140454, 140455, 140456, 140457);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(140454, 23886, 571, 0, 0, 1, 1, 0, 7.765734, -5996.1064, 0.6539753, 5.4971375, 300, 4, 0, 1, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Bull Lion Seal
(140455, 23886, 571, 0, 0, 1, 1, 0, 28.615885, -5928.776, 1.2148113, 3.9583068, 300, 5, 0, 1, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Bull Lion Seal
(140456, 23886, 571, 0, 0, 1, 1, 0, 27.351236, -5900.3423, 0.92781633, 0.25926933, 300, 4, 0, 1, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Bull Lion Seal
(140457, 23886, 571, 0, 0, 1, 1, 0, 22.575413, -5963.147, 1.2342004, 5.478843, 300, 10, 0, 1, 0, 1, 0, 0, 0, '', 52237, 2, NULL); -- Bull Lion Seal
UPDATE `creature` SET `position_x`=249.69943, `position_y`=-6116.189, `position_z`=0.68532133, `orientation`=1.0896467, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102856; -- Lion Seal (was 251, -6114.2, 1.4)
UPDATE `creature` SET `position_x`=178.44504, `position_y`=-6084.871, `position_z`=4.9926643, `orientation`=1.1858068, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102866; -- Lion Seal (was 180.4, -6085.4, 5.1)
UPDATE `creature` SET `position_x`=243.29199, `position_y`=-6106.316, `position_z`=0.9057883, `orientation`=6.071499, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102890; -- Lion Seal (was 239.5, -6106.4, 0.1)
UPDATE `creature` SET `position_x`=288.30475, `position_y`=-6173.1235, `position_z`=2.4218013, `orientation`=1.3741095, `wander_distance`=4, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102895; -- Lion Seal
UPDATE `creature` SET `position_x`=199.4586, `position_y`=-6082.7305, `position_z`=2.6316893, `orientation`=2.1947944, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102903; -- Lion Seal
UPDATE `creature` SET `position_x`=89.57943, `position_y`=-6108.0337, `position_z`=0.5886383, `orientation`=4.9363337, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102928; -- Lion Seal (was 88.6, -6105.9, 0.5)
UPDATE `creature` SET `position_x`=69.363716, `position_y`=-6110.807, `position_z`=0.9450703, `orientation`=2.1604671, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102929; -- Lion Seal (was 70.9, -6108.6, 0.7)
UPDATE `creature` SET `position_x`=289.96255, `position_y`=-6191.6504, `position_z`=1.5594164, `orientation`=1.1069986, `wander_distance`=3, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102951; -- Lion Seal
UPDATE `creature` SET `position_x`=166.95128, `position_y`=-6208.3257, `position_z`=0.57505935, `orientation`=1.692298, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102952; -- Lion Seal (was 167.6, -6206.8, 0.6)
UPDATE `creature` SET `position_x`=192.00641, `position_y`=-6139.635, `position_z`=3.8223383, `orientation`=5.951573, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102953; -- Lion Seal (was 194.5, -6136.1, 3.3)
UPDATE `creature` SET `position_x`=184.86035, `position_y`=-6207.4634, `position_z`=1.5010424, `orientation`=1.1170107, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102954; -- Lion Seal (was 187.6, -6203.9, 1.4)
UPDATE `creature` SET `position_x`=169.15875, `position_y`=-6147.586, `position_z`=2.7506492, `orientation`=4.513306, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102955; -- Lion Seal (was 169.2, -6145.3, 2.3)
UPDATE `creature` SET `position_x`=169.15936, `position_y`=-6174.2935, `position_z`=2.3691995, `orientation`=1.7394751, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102956; -- Lion Seal (was 168, -6173.5, 2.3)
UPDATE `creature` SET `position_x`=179.7275, `position_y`=-6171.432, `position_z`=3.8200383, `orientation`=5.00347, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102957; -- Lion Seal (was 177.6, -6172.7, 3.7)
UPDATE `creature` SET `position_x`=181.8643, `position_y`=-6225.696, `position_z`=0.356139, `orientation`=5.6029534, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102958; -- Lion Seal (was 178.1, -6225.9, 0.4)
UPDATE `creature` SET `position_x`=202.37239, `position_y`=-6208.0273, `position_z`=0.35850435, `orientation`=3.96887, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102959; -- Lion Seal (was 202.8, -6206.6, 0.4)
UPDATE `creature` SET `position_x`=132.44966, `position_y`=-6177.0483, `position_z`=1.7194943, `orientation`=0.82129145, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102960; -- Lion Seal
UPDATE `creature` SET `position_x`=212.89876, `position_y`=-6152.276, `position_z`=3.4623013, `orientation`=4.1709986, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102961; -- Lion Seal (was 211.5, -6154.9, 3.5)
UPDATE `creature` SET `position_x`=118.37739, `position_y`=-6102.4307, `position_z`=2.3109393, `orientation`=5.807159, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102962; -- Lion Seal
UPDATE `creature` SET `position_x`=107.8877, `position_y`=-6142.6304, `position_z`=2.0248382, `orientation`=2.6957211, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102963; -- Lion Seal (was 106.1, -6141.9, 2.1)
UPDATE `creature` SET `position_x`=117.22147, `position_y`=-6151.152, `position_z`=2.5837662, `orientation`=5.584053, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102964; -- Lion Seal (was 119.5, -6148.6, 1.8)
UPDATE `creature` SET `position_x`=113.23991, `position_y`=-6207.4043, `position_z`=1.6154134, `orientation`=0.044256296, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102965; -- Lion Seal
UPDATE `creature` SET `position_x`=93.39323, `position_y`=-6062.8354, `position_z`=0.6237183, `orientation`=2.4282804, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102966; -- Lion Seal (was 94.7, -6063.2, 0.7)
UPDATE `creature` SET `position_x`=83.52778, `position_y`=-6122.2144, `position_z`=2.1028984, `orientation`=0.45919916, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102967; -- Lion Seal (was 84.4, -6120.2, 2)
UPDATE `creature` SET `position_x`=43.77984, `position_y`=-6076.4985, `position_z`=1.2660754, `orientation`=2.5129018, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102968; -- Lion Seal (was 42.7, -6077.9, 0.6)
UPDATE `creature` SET `position_x`=89.11567, `position_y`=-6077.004, `position_z`=0.21469334, `orientation`=1.2855883, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102969; -- Lion Seal (was 89.2, -6075.8, 0.2)
UPDATE `creature` SET `position_x`=141.21333, `position_y`=-6096.6836, `position_z`=0.83997333, `orientation`=1.340257, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102970; -- Lion Seal
UPDATE `creature` SET `position_x`=63.715908, `position_y`=-6068.882, `position_z`=0.40144968, `orientation`=0.8519991, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102971; -- Lion Seal (was 66.3, -6072.1, 0)
UPDATE `creature` SET `position_x`=105.21669, `position_y`=-6078.1313, `position_z`=0.9082343, `orientation`=1.0520487, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102972; -- Lion Seal (was 102.7, -6078.4, 0.7)
UPDATE `creature` SET `position_x`=117.49208, `position_y`=-6116.1763, `position_z`=1.2631193, `orientation`=1.2079359, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102973; -- Lion Seal (was 118.8, -6115, 1.5)
UPDATE `creature` SET `position_x`=27.401367, `position_y`=-6040.539, `position_z`=2.5785394, `orientation`=5.1879206, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102974; -- Lion Seal (was 27.4, -6038.5, 2.6)
UPDATE `creature` SET `position_x`=30.72754, `position_y`=-6047.629, `position_z`=1.6845723, `orientation`=0.72633535, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23887 AND `guid`=102975; -- Lion Seal (was 29.8, -6047.3, 1.9)
DELETE FROM `creature` WHERE `id`=23887 AND `guid` IN (140458, 140459, 140460, 140461, 140462, 140463, 140464, 140465, 140466);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(140458, 23887, 571, 0, 0, 1, 1, 0, 19.531141, -6008.3467, 1.4729533, 3.8311877, 300, 3, 0, 1, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Lion Seal
(140459, 23887, 571, 0, 0, 1, 1, 0, 4.453451, -5994.03, 0.74364734, 4.5544024, 300, 5, 0, 1, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Lion Seal
(140460, 23887, 571, 0, 0, 1, 1, 0, 6.910156, -6010.3926, 0.21536833, 3.4880297, 300, 4, 0, 1, 0, 1, 0, 0, 0, '', 54261, 2, NULL), -- Lion Seal
(140461, 23887, 571, 0, 0, 1, 1, 0, 25.708498, -5930.1094, 0.909243, 4.3983793, 300, 5, 0, 1, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Lion Seal
(140462, 23887, 571, 0, 0, 1, 1, 0, 14.906575, -5958.8657, 2.8210032, 1.3533641, 300, 3, 0, 1, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Lion Seal
(140463, 23887, 571, 0, 0, 1, 1, 0, 22.74772, -5904.6934, 1.1979474, 4.893366, 300, 4, 0, 1, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Lion Seal
(140464, 23887, 571, 0, 0, 1, 1, 0, 11.507596, -5977.943, 0.9361233, 3.6623347, 300, 4, 0, 1, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Lion Seal
(140465, 23887, 571, 0, 0, 1, 1, 0, 24.839626, -5969.8135, 1.4180284, 2.663836, 300, 4, 0, 1, 0, 1, 0, 0, 0, '', 52237, 2, NULL), -- Lion Seal
(140466, 23887, 571, 0, 0, 1, 1, 0, 11.898221, -5990.6157, 0.8885933, 2.423237, 300, 4, 0, 1, 0, 1, 0, 0, 0, '', 52237, 2, NULL); -- Lion Seal
UPDATE `creature` SET `position_x`=242.28624, `position_y`=-6125.721, `position_z`=-0.8087927, `orientation`=0.73025876, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106964; -- Lion Seal Whelp (was 244.3, -6123.2, -0.7)
UPDATE `creature` SET `position_x`=8.89095, `position_y`=-5998.6626, `position_z`=0.68679434, `orientation`=5.705044, `wander_distance`=6, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106966; -- Lion Seal Whelp (was 107.3, -6207.4, 1.2)
UPDATE `creature` SET `position_x`=110.24339, `position_y`=-6208.8906, `position_z`=1.0511043, `orientation`=5.271209, `wander_distance`=6, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106967; -- Lion Seal Whelp (was 110.1, -6211.3, 0.1)
UPDATE `creature` SET `position_x`=293.42133, `position_y`=-6196.659, `position_z`=1.2310793, `orientation`=0.78391767, `wander_distance`=4, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106968; -- Lion Seal Whelp (was 296.7, -6200, 0.5)
UPDATE `creature` SET `position_x`=281.18695, `position_y`=-6235.01, `position_z`=0.8335983, `orientation`=3.623788, `wander_distance`=4, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106969; -- Lion Seal Whelp (was 280, -6235.5, 0.9)
UPDATE `creature` SET `position_x`=271.83313, `position_y`=-6233.7036, `position_z`=1.4049684, `orientation`=5.0090947, `wander_distance`=4, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106970; -- Lion Seal Whelp (was 270.7, -6237.6, 1.1)
UPDATE `creature` SET `position_x`=259.092, `position_y`=-6238.128, `position_z`=0.8930303, `orientation`=2.2280881, `wander_distance`=4, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106971; -- Lion Seal Whelp (was 257.3, -6236.5, 0.9)
UPDATE `creature` SET `position_x`=240.90988, `position_y`=-6175.725, `position_z`=3.3315942, `orientation`=2.6411533, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106972; -- Lion Seal Whelp (was 239.5, -6176.8, 2.9)
UPDATE `creature` SET `position_x`=242.87462, `position_y`=-6231.806, `position_z`=0.64381033, `orientation`=4.0477076, `wander_distance`=4, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106973; -- Lion Seal Whelp
UPDATE `creature` SET `position_x`=235.90755, `position_y`=-6193.8853, `position_z`=1.6816334, `orientation`=0.33065197, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106974; -- Lion Seal Whelp (was 235.5, -6192.9, 1.7)
UPDATE `creature` SET `position_x`=233.59326, `position_y`=-6210.3325, `position_z`=0.8116743, `orientation`=4.328528, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106975; -- Lion Seal Whelp (was 232.5, -6212.5, 0.6)
UPDATE `creature` SET `position_x`=9.986546, `position_y`=-6005.3184, `position_z`=0.9257173, `orientation`=2.5325909, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106976; -- Lion Seal Whelp (was 173.2, -6151.9, 4.1)
UPDATE `creature` SET `position_x`=169.08394, `position_y`=-6149.6245, `position_z`=3.0891652, `orientation`=6.0401125, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106977; -- Lion Seal Whelp (was 169.2, -6147.6, 2.8)
UPDATE `creature` SET `position_x`=133.8354, `position_y`=-6173.6665, `position_z`=1.8237224, `orientation`=3.7197917, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106978; -- Lion Seal Whelp (was 134.8, -6174.2, 1.5)
UPDATE `creature` SET `position_x`=128.86589, `position_y`=-6170.882, `position_z`=2.7425783, `orientation`=4.151683, `wander_distance`=6, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106979; -- Lion Seal Whelp (was 127.3, -6174.9, 2.5)
UPDATE `creature` SET `position_x`=68.233185, `position_y`=-6115.705, `position_z`=1.4066074, `orientation`=4.390949, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106980; -- Lion Seal Whelp (was 69.2, -6118.7, 1.6)
UPDATE `creature` SET `position_x`=169.4713, `position_y`=-6207.9297, `position_z`=0.8718223, `orientation`=4.305976, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106981; -- Lion Seal Whelp (was 170.5, -6207.5, 0.9)
UPDATE `creature` SET `position_x`=23.999435, `position_y`=-5933.432, `position_z`=0.6241192, `orientation`=4.9757695, `wander_distance`=3, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106982; -- Lion Seal Whelp (was 188.2, -6205.4, 1.4)
UPDATE `creature` SET `position_x`=23.042643, `position_y`=-5927.5337, `position_z`=1.0321673, `orientation`=1.5972719, `wander_distance`=4, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106983; -- Lion Seal Whelp (was 179.4, -6221.5, 0.9)
UPDATE `creature` SET `position_x`=171.97043, `position_y`=-6176.713, `position_z`=2.8172302, `orientation`=1.2006878, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106984; -- Lion Seal Whelp
UPDATE `creature` SET `position_x`=178.9669, `position_y`=-6174.218, `position_z`=3.5526032, `orientation`=1.0884926, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106985; -- Lion Seal Whelp (was 182.4, -6171.8, 3.9)
UPDATE `creature` SET `position_x`=21.924805, `position_y`=-5970.3975, `position_z`=1.3583133, `orientation`=1.8552033, `wander_distance`=4, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106986; -- Lion Seal Whelp (was 165.9, -6213.3, 0.6)
UPDATE `creature` SET `position_x`=197.20703, `position_y`=-6209.086, `position_z`=0.5588962, `orientation`=3.8573651, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=29559 AND `guid`=106987; -- Lion Seal Whelp (was 197.7, -6207.8, 0.8)
UPDATE `creature` SET `position_x`=5.2676954, `position_y`=-5997.13, `position_z`=0.33091375, `orientation`=1.2957008, `wander_distance`=4, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=29559 AND `guid`=106988; -- Lion Seal Whelp (was 176.5, -6168.2, 3.9)
UPDATE `creature` SET `position_x`=85.14627, `position_y`=-6128.1416, `position_z`=2.2949083, `orientation`=2.9429624, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106989; -- Lion Seal Whelp (was 86.6, -6128.7, 2.3)
UPDATE `creature` SET `position_x`=87.59017, `position_y`=-6114.112, `position_z`=1.2584924, `orientation`=4.6771007, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106990; -- Lion Seal Whelp (was 86.2, -6114.4, 1.3)
UPDATE `creature` SET `position_x`=191.36736, `position_y`=-6142.3477, `position_z`=4.1869345, `orientation`=0.62831855, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106991; -- Lion Seal Whelp (was 190.8, -6145.4, 4.4)
UPDATE `creature` SET `position_x`=183.4942, `position_y`=-6225.2305, `position_z`=0.39509678, `orientation`=3.493513, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106992; -- Lion Seal Whelp (was 186.4, -6222.8, 0.5)
UPDATE `creature` SET `position_x`=166.19098, `position_y`=-6173.4165, `position_z`=1.5559593, `orientation`=3.9462948, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106993; -- Lion Seal Whelp (was 165.4, -6172.5, 1.4)
UPDATE `creature` SET `position_x`=186.96843, `position_y`=-6208.712, `position_z`=1.3902614, `orientation`=0.98364824, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106994; -- Lion Seal Whelp
UPDATE `creature` SET `position_x`=203.3864, `position_y`=-6205.0767, `position_z`=0.51579833, `orientation`=1.226473, `wander_distance`=6, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106995; -- Lion Seal Whelp (was 207.6, -6206.8, -0.1)
UPDATE `creature` SET `position_x`=188.51031, `position_y`=-6137.8145, `position_z`=3.1780941, `orientation`=2.5815868, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106996; -- Lion Seal Whelp
UPDATE `creature` SET `position_x`=108.8686, `position_y`=-6085.3364, `position_z`=0.8466673, `orientation`=5.0440016, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106997; -- Lion Seal Whelp (was 106.2, -6081.2, 0.8)
UPDATE `creature` SET `position_x`=97.36881, `position_y`=-6073.8467, `position_z`=1.4420104, `orientation`=6.052027, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106998; -- Lion Seal Whelp (was 98.7, -6074.7, 1.5)
UPDATE `creature` SET `position_x`=16.98188, `position_y`=-6004.297, `position_z`=1.3539524, `orientation`=3.8847456, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=106999; -- Lion Seal Whelp (was 126.4, -6148.9, 0.7)
UPDATE `creature` SET `position_x`=81.241, `position_y`=-6068.764, `position_z`=2.6366682, `orientation`=4.303879, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107000; -- Lion Seal Whelp (was 86.5, -6067.7, 0.3)
UPDATE `creature` SET `position_x`=114.32607, `position_y`=-6077.095, `position_z`=1.1927654, `orientation`=4.644503, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107001; -- Lion Seal Whelp (was 116.8, -6076.8, 1.2)
UPDATE `creature` SET `position_x`=122.82042, `position_y`=-6146.1562, `position_z`=0.5865273, `orientation`=3.004889, `wander_distance`=6, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107002; -- Lion Seal Whelp (was 121.3, -6145.5, 0.7)
UPDATE `creature` SET `position_x`=77.83876, `position_y`=-6101.5415, `position_z`=1.8719814, `orientation`=0.60889053, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107003; -- Lion Seal Whelp (was 80.7, -6098.4, 0.1)
UPDATE `creature` SET `position_x`=135.7092, `position_y`=-6095.931, `position_z`=1.9672164, `orientation`=3.1537967, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107004; -- Lion Seal Whelp (was 137, -6093.8, 1.7)
UPDATE `creature` SET `position_x`=38.475697, `position_y`=-6046.838, `position_z`=1.2357234, `orientation`=4.097746, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107005; -- Lion Seal Whelp
UPDATE `creature` SET `position_x`=114.63889, `position_y`=-6104.559, `position_z`=1.5744873, `orientation`=3.7263594, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107006; -- Lion Seal Whelp (was 114.6, -6107, 1.6)
UPDATE `creature` SET `position_x`=70.849174, `position_y`=-6068.4956, `position_z`=0.17683034, `orientation`=5.436225, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107007; -- Lion Seal Whelp (was 67.1, -6067.2, 0.3)
UPDATE `creature` SET `position_x`=124.17264, `position_y`=-6104.307, `position_z`=2.6777842, `orientation`=4.729842, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107008; -- Lion Seal Whelp (was 124.2, -6106.6, 2.6)
UPDATE `creature` SET `position_x`=102.32075, `position_y`=-6065.5967, `position_z`=0.88359034, `orientation`=0.707935, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107009; -- Lion Seal Whelp (was 100.8, -6069.5, 0.7)
UPDATE `creature` SET `position_x`=23.755533, `position_y`=-6037.295, `position_z`=2.7604651, `orientation`=2.589889, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107010; -- Lion Seal Whelp (was 21.3, -6034.2, 2.5)
UPDATE `creature` SET `position_x`=27.5931, `position_y`=-6051.193, `position_z`=1.4844774, `orientation`=4.022807, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107011; -- Lion Seal Whelp (was 24.2, -6051.3, 1.4)
UPDATE `creature` SET `position_x`=53.004017, `position_y`=-6071.582, `position_z`=2.1999512, `orientation`=2.3038347, `wander_distance`=3, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107012; -- Lion Seal Whelp (was 51.7, -6070.6, 2.6)
UPDATE `creature` SET `position_x`=41.03982, `position_y`=-6072.923, `position_z`=1.3905784, `orientation`=4.176921, `wander_distance`=4, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=29559 AND `guid`=107013; -- Lion Seal Whelp (was 38.9, -6073.2, 0.7)
DELETE FROM `creature` WHERE `id`=29559 AND `guid` IN (140467);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(140467, 29559, 571, 0, 0, 1, 1, 0, 21.977865, -5902.8477, 1.0651003, 0.7513383, 300, 5, 0, 1, 0, 1, 0, 0, 0, '', 52237, 2, NULL); -- Lion Seal Whelp

-- Fjord Hawk Matriarchs: the six flight loops are the sniffed ones. AC repeated each loop's first point at its end
-- (a zero-length leg every lap), flew one leg of 115836's loop at walk speed, and left out 115844's climb from 217 to
-- 245 yd at the loop's south end. They fly at run speed with smooth turns all the way round, as sniffed.
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24787 AND `guid`=115835; -- Fjord Hawk Matriarch
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24787 AND `guid`=115836; -- Fjord Hawk Matriarch
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24787 AND `guid`=115837; -- Fjord Hawk Matriarch
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24787 AND `guid`=115843; -- Fjord Hawk Matriarch
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24787 AND `guid`=115844; -- Fjord Hawk Matriarch
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=24787 AND `guid`=115845; -- Fjord Hawk Matriarch
DELETE FROM `waypoint_data` WHERE `id` IN (1158350, 1158360, 1158370, 1158430, 1158440, 1158450);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1158350, 1, 491.59738, -6158.39, 144.10419, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 2, 509.5939, -6162.6294, 111.27087, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 3, 526.57404, -6162.7847, 95.60418, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 4, 574.47906, -6163.997, 95.60418, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 5, 603.0228, -6169.1353, 135.15976, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 6, 621.69653, -6158.3423, 152.59625, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 7, 637.60004, -6155.4985, 154.63542, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 8, 663.0421, -6125.6934, 179.41318, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 9, 656.72003, -6138.1147, 215.4652, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 10, 639.1322, -6143.215, 215.4652, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 11, 618.77325, -6150.3496, 208.02077, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 12, 588.9388, -6145.3267, 208.02077, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 13, 554.6487, -6152.367, 187.52078, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 14, 528.24133, -6138.1235, 166.65968, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 15, 497.93695, -6157.0576, 187.52078, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158350, 16, 482.70612, -6146.3765, 174.68745, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 1, 520.6224, -6137.8403, 169.30223, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 2, 539.83844, -6131.2324, 149.19118, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 3, 520.70905, -6158.9165, 160.41336, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 4, 485.87674, -6155.685, 160.41336, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 5, 438.8145, -6158.2866, 160.41336, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 6, 419.32065, -6156.742, 160.41336, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 7, 390.65463, -6143.1646, 160.41336, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 8, 377.2733, -6114.9805, 160.41336, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 9, 383.08978, -6128.9985, 185.82999, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 10, 417.49063, -6154.904, 185.82999, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 11, 452.24283, -6147.803, 185.82999, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158360, 12, 497.46548, -6150.6743, 185.82999, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158370, 1, 596.8774, -6114.975, 271.13434, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158370, 2, 595.4591, -6109.405, 278.37482, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158370, 3, 571.27765, -6109.743, 290.40253, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158370, 4, 556.7193, -6108.8145, 297.35657, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158370, 5, 517.0029, -6104.8438, 297.35657, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158370, 6, 503.92145, -6117.692, 297.35657, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158370, 7, 466.33133, -6107.8013, 271.13434, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158370, 8, 475.63748, -6120.5234, 271.13434, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158370, 9, 500.40332, -6130.5435, 271.13434, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158370, 10, 542.15216, -6114.9204, 271.13434, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158370, 11, 567.1166, -6129.5244, 271.13434, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 1, 290.89447, -6070.151, 84.36917, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 2, 273.07596, -6034.6284, 84.36917, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 3, 268.35754, -6009.7104, 121.82208, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 4, 282.77356, -6034.701, 150.64685, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 5, 297.92102, -6060.3003, 111.11907, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 6, 324.44327, -6101.1733, 115.00803, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 7, 351.71744, -6115.6255, 115.00803, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 8, 380.05902, -6146.51, 102.45248, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 9, 381.592, -6162.2334, 80.369156, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 10, 363.2276, -6145.9126, 80.369156, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 11, 338.3981, -6105.44, 80.369156, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158430, 12, 319.21643, -6096.7144, 84.36917, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158440, 1, 389.949, -6113.9263, 217.15569, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158440, 2, 390.56558, -6113.422, 245.21832, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158440, 3, 365.97266, -6083.048, 249.12788, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158440, 4, 348.95035, -6058.7974, 249.12788, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158440, 5, 334.4755, -6041.2393, 249.12788, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158440, 6, 306.46793, -6010.0767, 240.82231, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158440, 7, 305.47424, -6011.148, 217.15569, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158440, 8, 308.02435, -6019.7134, 217.15569, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158440, 9, 331.70844, -6052.974, 217.15569, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158440, 10, 350.93478, -6071.5625, 217.15569, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158440, 11, 371.71332, -6102.678, 217.15569, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 1, 360.91565, -6061.682, 302.8403, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 2, 389.24698, -6078.495, 302.8403, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 3, 392.20367, -6094.839, 296.00702, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 4, 374.58902, -6096.534, 288.5903, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 5, 358.6935, -6082.393, 274.92368, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 6, 338.89493, -6049.7607, 274.92368, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 7, 320.34952, -6021.407, 274.92368, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 8, 306.02756, -5998.132, 285.25702, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 9, 313.48843, -5983.751, 285.2291, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 10, 320.7385, -5972.1514, 286.1277, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 11, 330.68277, -6007.996, 302.8403, NULL, 0, 0, 1, 1, 0, 100, 0),
(1158450, 12, 349.4529, -6033.62, 302.8403, NULL, 0, 0, 1, 1, 0, 100, 0);

-- Ivald's Ruin: Iron Rune Destroyers stand guard (375) and Laborers mine (233) on fixed spots; Sages stand by with
-- weapons out. Ten of them walk back and forth on the ruin's terraces, one Sage in a one-way loop; each path is the
-- nodes the captures repeat, and the walker spawns where the Retail spawn time puts it, at one end of its line. AC
-- paths that stopped short of those ends are rewritten. A Laborer and a Sage whose walks no capture repeats keep
-- their AC paths. Three Destroyers on the west terrace and one Laborer stand idle. Donny kneels by the dig.
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107304; -- Iron Rune Destroyer
UPDATE `creature` SET `position_x`=1166.741, `position_y`=-6216.2056, `position_z`=242.47562, `orientation`=2.8448865, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107306; -- Iron Rune Destroyer (was 1155.7, -6198, 242.2), patrol
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107311; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107317; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107318; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107319; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107320; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107329; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107331; -- Iron Rune Destroyer
UPDATE `creature` SET `position_x`=1143.053, `position_y`=-6175.3276, `position_z`=259.12717, `orientation`=3.8571777, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107332; -- Iron Rune Destroyer (was 1170.7, -6216, 241.8)
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107333; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107334; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107335; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107336; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107337; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107338; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107339; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107340; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107341; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107342; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107343; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=1 WHERE `id`=23676 AND `guid`=107344; -- Iron Rune Destroyer
UPDATE `creature` SET `position_x`=1266.7217, `position_y`=-6108.548, `position_z`=238.76033, `orientation`=4.707509, `MovementType`=2, `wander_distance`=0, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107345; -- Iron Rune Destroyer (was 1266.9, -6106.8, 239.6), patrol
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107346; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107347; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107348; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107349; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107350; -- Iron Rune Destroyer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23676 AND `guid`=107351; -- Iron Rune Destroyer

-- Iron Rune Laborers:
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110840; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110842; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110843; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110845; -- Iron Rune Laborer
UPDATE `creature` SET `position_x`=1197.5062, `position_y`=-6142.545, `position_z`=219.09862, `orientation`=4.956735, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110846; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110850; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110857; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=1 WHERE `id`=23711 AND `guid`=110858; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110859; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110869; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110870; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110889; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110890; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=1 WHERE `id`=23711 AND `guid`=110913; -- Iron Rune Laborer
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110928; -- Iron Rune Laborer
UPDATE `creature` SET `position_x`=1212.4948, `position_y`=-6204.935, `position_z`=232.28708, `orientation`=1.6080092, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110929; -- Iron Rune Laborer (was 1211.4, -6177.7, 232.3), patrol
UPDATE `creature` SET `position_x`=1161.398, `position_y`=-6151.174, `position_z`=232.39558, `orientation`=5.345462, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110930; -- Iron Rune Laborer (was 1227.2, -6151.4, 232.7), patrol
UPDATE `creature` SET `position_x`=1219.0516, `position_y`=-6163.519, `position_z`=219.67802, `orientation`=2.6179938, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=68887, `CreateObject`=1 WHERE `id`=23711 AND `guid`=110931; -- Iron Rune Laborer (was 1253.1, -6151.3, 232.5)
UPDATE `creature` SET `position_x`=1252.8917, `position_y`=-6151.5083, `position_z`=232.55203, `orientation`=3.4137278, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110932; -- Iron Rune Laborer (was 1180.3, -6128.8, 232.3), patrol
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23711 AND `guid`=110933; -- Iron Rune Laborer
DELETE FROM `creature` WHERE `id`=23711 AND `guid` IN (140468);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(140468, 23711, 571, 0, 0, 1, 1, 1, 1229.4277, -6097.1816, 232.1722, 4.6969743, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 68887, 2, NULL); -- Iron Rune Laborer

-- Iron Rune Sages:
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107173; -- Iron Rune Sage
UPDATE `creature` SET `position_x`=1114.5497, `position_y`=-6110.0957, `position_z`=260.20874, `orientation`=0.097818226, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107174; -- Iron Rune Sage (was 1124.2, -6172.3, 259.9), patrol
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107176; -- Iron Rune Sage
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107177; -- Iron Rune Sage
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107178; -- Iron Rune Sage
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107179; -- Iron Rune Sage
UPDATE `creature` SET `position_x`=1199.9526, `position_y`=-6080.884, `position_z`=256.1355, `orientation`=0.64164597, `MovementType`=2, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107181; -- Iron Rune Sage (was 1239.3, -6100.1, 251.8), patrol
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107183; -- Iron Rune Sage
UPDATE `creature` SET `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107184; -- Iron Rune Sage
UPDATE `creature` SET `position_x`=1279.6504, `position_y`=-6205.418, `position_z`=262.9348, `orientation`=4.124387, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107185; -- Iron Rune Sage (was 1265.2, -6227, 264.8), patrol
UPDATE `creature` SET `position_x`=1222.2693, `position_y`=-6134.1304, `position_z`=220.90158, `orientation`=2.0673714, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107186; -- Iron Rune Sage (was 1179, -6148.8, 221.7), patrol
UPDATE `creature` SET `position_x`=1262.109, `position_y`=-6183.5854, `position_z`=261.80786, `orientation`=4.917471, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107187; -- Iron Rune Sage (was 1278.5, -6179, 256)
UPDATE `creature` SET `position_x`=1231.1652, `position_y`=-6215.975, `position_z`=267.44086, `orientation`=3.50864, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107188; -- Iron Rune Sage (was 1221, -6219.1, 267.3)
UPDATE `creature` SET `position_x`=1141.266, `position_y`=-6174.0415, `position_z`=266.19266, `orientation`=4.049164, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107189; -- Iron Rune Sage (was 1127, -6108.9, 257.3)
UPDATE `creature` SET `position_x`=1170.1416, `position_y`=-6168.5127, `position_z`=231.771, `orientation`=5.7072268, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107190; -- Iron Rune Sage
UPDATE `creature` SET `position_x`=1133.9115, `position_y`=-6084.4966, `position_z`=259.42465, `orientation`=3.054326, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=23674 AND `guid`=107191; -- Iron Rune Sage (was 1222.9, -6083, 252.2), patrol
UPDATE `creature` SET `position_x`=1167.3617, `position_y`=-6182.818, `position_z`=229.17822, `orientation`=4.129591, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54901, `CreateObject`=1 WHERE `id`=23674 AND `guid`=107192; -- Iron Rune Sage (was 1246.4, -6064.7, 268.8)
DELETE FROM `creature_addon` WHERE `guid` IN (107173, 107174, 107176, 107177, 107178, 107179, 107181, 107183, 107184, 107185, 107186, 107187, 107188, 107189, 107190, 107191, 107192, 107304, 107306, 107311, 107317, 107318, 107319, 107320, 107329, 107331, 107332, 107333, 107334, 107335, 107336, 107337, 107338, 107339, 107340, 107341, 107342, 107343, 107344, 107345, 107346, 107347, 107348, 107349, 107350, 107351, 110840, 110842, 110843, 110845, 110846, 110850, 110857, 110858, 110859, 110869, 110870, 110889, 110890, 110913, 110928, 110929, 110930, 110931, 110932, 110933, 140468);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(107174, 1071740, 0, 0, 1, 0, 0, ''),
(107181, 1071810, 0, 0, 1, 0, 0, ''),
(107185, 1071850, 0, 0, 1, 0, 0, ''),
(107186, 1071860, 0, 0, 1, 0, 0, ''),
(107191, 1071910, 0, 0, 1, 0, 0, ''),
(107304, 0, 0, 0, 1, 0, 0, ''),
(107306, 1073060, 0, 0, 1, 0, 0, ''),
(107311, 0, 0, 0, 1, 0, 0, ''),
(107332, 0, 0, 0, 1, 0, 0, ''),
(107345, 1073450, 0, 0, 1, 0, 0, ''),
(110929, 1109290, 0, 0, 1, 0, 0, ''),
(110930, 1109300, 0, 0, 1, 0, 0, ''),
(110932, 1109320, 0, 0, 1, 0, 0, ''),
(140468, 0, 0, 0, 1, 0, 0, '');
DELETE FROM `creature_template_addon` WHERE `entry` IN (23674, 23676, 23711, 24811);
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(23674, 0, 0, 0, 1, 0, 0, ''),
(23676, 0, 0, 0, 1, 375, 0, ''),
(23711, 0, 0, 0, 1, 233, 0, ''),
(24811, 0, 0, 8, 1, 0, 0, '');
DELETE FROM `waypoint_data` WHERE `id` IN (1071740, 1071810, 1071850, 1071860, 1071910, 1073060, 1073450, 1109290, 1109300, 1109320);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1071740, 1, 1114.6182, -6110.1, 260.12036, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 2, 1127.015, -6108.8696, 256.9583, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 3, 1139.2625, -6123.5747, 255.13898, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 4, 1132.1472, -6137.5234, 256.83353, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 5, 1129.7614, -6153.863, 259.60052, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 6, 1122.8264, -6158.93, 260.29312, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 7, 1124.3179, -6172.4365, 259.76886, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 8, 1135.3567, -6201.475, 251.67484, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 9, 1165.9308, -6225.666, 248.67691, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 10, 1135.3567, -6201.475, 251.67484, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 11, 1124.3179, -6172.4365, 259.76886, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 12, 1122.8264, -6158.93, 260.29312, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 13, 1129.7614, -6153.863, 259.60052, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 14, 1132.1472, -6137.5234, 256.83353, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 15, 1139.2625, -6123.5747, 255.13898, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071740, 16, 1127.015, -6108.8696, 256.9583, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 1, 1200.4143, -6080.9976, 255.93338, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 2, 1215.4062, -6069.3086, 265.42722, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 3, 1228.677, -6064.0503, 266.5671, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 4, 1246.425, -6064.7134, 268.66367, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 5, 1259.4025, -6085.022, 265.7049, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 6, 1266.8656, -6076.6294, 266.61737, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 7, 1290.1465, -6078.004, 264.72943, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 8, 1266.8656, -6076.6294, 266.61737, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 9, 1259.4025, -6085.022, 265.7049, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 10, 1246.425, -6064.7134, 268.66367, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 11, 1228.677, -6064.0503, 266.5671, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071810, 12, 1215.4062, -6069.3086, 265.42722, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 1, 1277.0101, -6204.7695, 261.89093, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 2, 1265.0304, -6227.3296, 264.59378, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 3, 1251.2844, -6244.3247, 265.27264, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 4, 1224.29, -6244.816, 261.6874, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 5, 1223.603, -6217.815, 259.77487, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 6, 1211.8643, -6214.6665, 256.906, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 7, 1199.5638, -6208.5693, 254.6186, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 8, 1195.4691, -6223.505, 256.33838, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 9, 1192.6981, -6237.847, 257.46832, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 10, 1187.0774, -6243.3105, 256.7566, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 11, 1192.6981, -6237.847, 257.46832, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 12, 1195.4691, -6223.505, 256.33838, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 13, 1199.5638, -6208.5693, 254.6186, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 14, 1211.8643, -6214.6665, 256.906, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 15, 1223.603, -6217.815, 259.77487, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 16, 1224.29, -6244.816, 261.6874, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 17, 1251.2844, -6244.3247, 265.27264, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071850, 18, 1265.0304, -6227.3296, 264.59378, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071860, 1, 1219.4174, -6128.867, 220.72754, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071860, 2, 1199.5192, -6126.5063, 219.59952, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071860, 3, 1185.3044, -6133.1133, 220.04745, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071860, 4, 1178.1868, -6150.4453, 221.51341, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071860, 5, 1187.2911, -6174.7173, 222.74966, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071860, 6, 1198.0568, -6180.557, 222.43549, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071860, 7, 1217.4967, -6179.607, 220.67387, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071860, 8, 1226.3881, -6161.3086, 220.12811, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071860, 9, 1228.9828, -6141.054, 221.6174, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071910, 1, 1134.834, -6083.6777, 259.4773, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071910, 2, 1160.8691, -6066.8457, 261.00427, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071910, 3, 1185.4941, -6071.211, 260.09277, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071910, 4, 1205.6276, -6085.2373, 253.02246, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071910, 5, 1222.7493, -6083.1313, 251.78438, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071910, 6, 1240.2935, -6093.6763, 251.58737, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071910, 7, 1222.7493, -6083.1313, 251.78438, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071910, 8, 1205.6276, -6085.2373, 253.02246, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071910, 9, 1185.4941, -6071.211, 260.09277, NULL, 0, 0, 0, 0, 0, 100, 0),
(1071910, 10, 1160.8691, -6066.8457, 261.00427, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073060, 1, 1170.6991, -6215.9785, 241.59135, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073060, 2, 1154.2686, -6196.5967, 243.03706, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073450, 1, 1266.8721, -6106.8965, 239.56657, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073450, 2, 1266.5925, -6132.8975, 238.79314, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073450, 3, 1266.8168, -6156.9443, 239.1064, NULL, 0, 0, 0, 0, 0, 100, 0),
(1073450, 4, 1266.5925, -6132.8975, 238.79314, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 1, 1212.4907, -6204.555, 232.19423, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 2, 1211.4845, -6177.796, 232.19965, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 3, 1187.7208, -6174.509, 232.38374, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 4, 1180.4462, -6147.0767, 232.33736, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 5, 1182.0238, -6126.8374, 232.1655, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 6, 1211.8738, -6132.74, 232.22855, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 7, 1211.0385, -6104.1406, 232.23021, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 8, 1211.8738, -6132.74, 232.22855, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 9, 1182.0238, -6126.8374, 232.1655, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 10, 1180.4462, -6147.0767, 232.33736, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 11, 1187.7208, -6174.509, 232.38374, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109290, 12, 1211.4845, -6177.796, 232.19965, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 1, 1161.4062, -6151.0923, 232.33736, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 2, 1181.1488, -6151.9272, 232.3898, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 3, 1185.2863, -6176.1655, 232.36942, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 4, 1202.9943, -6179.291, 231.82173, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 5, 1221.3872, -6173.952, 232.21027, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 6, 1226.89, -6151.45, 232.44672, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 7, 1253.4098, -6155.904, 232.44673, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 8, 1226.89, -6151.45, 232.44672, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 9, 1221.3872, -6173.952, 232.21027, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 10, 1202.9943, -6179.291, 231.82173, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 11, 1185.2863, -6176.1655, 232.36942, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109300, 12, 1181.1488, -6151.9272, 232.3898, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 1, 1253.1083, -6151.3257, 232.44673, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 2, 1225.7229, -6151.2603, 232.49045, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 3, 1219.3901, -6134.7446, 232.2342, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 4, 1202.658, -6130.4175, 231.978, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 5, 1180.1353, -6128.6855, 232.1655, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 6, 1182.0303, -6146.005, 232.33736, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 7, 1156.639, -6145.5625, 232.33736, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 8, 1182.0303, -6146.005, 232.33736, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 9, 1180.1353, -6128.6855, 232.1655, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 10, 1202.658, -6130.4175, 231.978, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 11, 1219.3901, -6134.7446, 232.2342, NULL, 0, 0, 0, 0, 0, 100, 0),
(1109320, 12, 1225.7229, -6151.2603, 232.49045, NULL, 0, 0, 0, 0, 0, 100, 0);
UPDATE `creature` SET `position_x`=1146.7146, `position_y`=-6162.389, `position_z`=266.22464, `orientation`=0.17453292, `VerifiedBuild`=68887, `CreateObject`=2 WHERE `id`=24811 AND `guid`=118065; -- Donny
