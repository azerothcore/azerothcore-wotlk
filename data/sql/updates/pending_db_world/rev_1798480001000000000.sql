-- Pool the chests of four zones in the Eastern Kingdoms, at most one chest per camp
-- Camps and spawns ported from cMaNGOS classic-db, coordinates of the new spawns from cMaNGOS tbc-db where it has the spot

-- Elwynn Forest (issue #6460)
SET @OGUID := 5548;
SET @POOL := 11720;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2843, 106318) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 8;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2843, 0, 1, 1, -8613.7998046875, -176.18099975585938, 86.22640228271484, 0.8305140137672424, 0, 0, 0.403425008058548, 0.9150130152702332, 600, 100, 1), -- Elwynn Forest (Echo Ridge Mine)
(@OGUID + 1, 2843, 0, 1, 1, -8564.6220703125, -212.032760620117187, 85.30100250244140625, 2.478367090225219726, 0, 0, 0.94551849365234375, 0.325568377971649169, 600, 100, 1), -- Elwynn Forest (Echo Ridge Mine)
(@OGUID + 2, 2843, 0, 1, 1, -8955.380859375, -439.216705322265625, 64.795501708984375, -2.8623354434967041, 0, 0, -0.99026775360107421, 0.139175355434417724, 600, 100, 1), -- Elwynn Forest (Northshire Valley)
(@OGUID + 3, 106318, 0, 1, 1, -8894.474609375, -717.69097900390625, 69.72101593017578125, 0.296705216169357299, 0, 0, 0.147809028625488281, 0.989015936851501464, 600, 100, 1), -- Elwynn Forest (Stone Cairn Lake)
(@OGUID + 4, 106318, 0, 1, 1, -8835.62890625, -886.66973876953125, 73.93109130859375, -2.51327395439147949, 0, 0, -0.95105648040771484, 0.309017121791839599, 600, 100, 1), -- Elwynn Forest (Stone Cairn Lake)
(@OGUID + 5, 106318, 0, 1, 1, -9240.5732421875, -720.32598876953125, 62.87396240234375, 1.745326876640319824, 0, 0, 0.766043663024902343, 0.642788589000701904, 600, 100, 1), -- Elwynn Forest (Jasperlode Mine)
(@OGUID + 6, 106318, 0, 1, 1, -9021.7470703125, -606.64605712890625, 56.40907669067382812, 2.617989301681518554, 0, 0, 0.965925216674804687, 0.258821308612823486, 600, 100, 1), -- Elwynn Forest (Jasperlode Mine)
(@OGUID + 7, 106318, 0, 1, 1, -9304.9580078125, 708.61614990234375, 130.918792724609375, -0.54105061292648315, 0, 0, -0.26723766326904296, 0.96363067626953125, 600, 100, 1), -- Elwynn Forest (Thunder Falls)
(@OGUID + 8, 106318, 0, 1, 1, -9436.060546875, 468.5865478515625, 53.37482070922851562, 0, 0, 0, 0, 1, 600, 100, 1); -- Elwynn Forest (Mirror Lake Orchard)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2843, 106318) AND `guid` IN (26234, 26716, 26749, 26756, 26814, 26865, 26886, 26895, 26916, 26974, 26978, 26995, 27000, 27006, 30704, 30714, 30782, 30934, 30950, 32466, 33421, 33492, 33616, 34032, 34797, 34798, 85653, 85745, 85746, 85747, 85751, 85756, 85759, 85761, 85762, 85763, 85770, 85771, 85879, 85880, 87390);

-- Replaced pools
DELETE FROM `pool_template` WHERE `entry` IN (143, 11640);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 13;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Elwynn Forest (Echo Ridge Mine) - Chests'),
(@POOL + 1, 1, 'Elwynn Forest (Northshire Vineyards) - Chests'),
(@POOL + 2, 1, 'Elwynn Forest - Chests'),
(@POOL + 3, 1, 'Elwynn Forest (Northshire Valley) - Chests'),
(@POOL + 4, 1, 'Elwynn Forest (Crystal Lake) - Chests'),
(@POOL + 5, 1, 'Elwynn Forest (Forest''s Edge) - Chests'),
(@POOL + 6, 1, 'Elwynn Forest (Jerod''s Landing) - Chests'),
(@POOL + 7, 1, 'Elwynn Forest (Brackwell Pumpkin Patch) - Chests'),
(@POOL + 8, 1, 'Elwynn Forest (Stone Cairn Lake) - Chests'),
(@POOL + 9, 1, 'Elwynn Forest (Heroes'' Vigil) - Chests'),
(@POOL + 10, 1, 'Elwynn Forest (Jasperlode Mine) - Chests'),
(@POOL + 11, 1, 'Elwynn Forest (Fargodeep Mine) - Chests'),
(@POOL + 12, 1, 'Elwynn Forest (Thunder Falls) - Chests'),
(@POOL + 13, 1, 'Elwynn Forest (Mirror Lake Orchard) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (26234, 26716, 26749, 26756, 26814, 26865, 26886, 26895, 26916, 26974, 26978, 26995, 27000, 27006, 30704, 30714, 30782, 30934, 30950, 32466, 33421, 33492, 33616, 34032, 34797, 34798, 85653, 85745, 85746, 85747, 85751, 85756, 85759, 85761, 85762, 85763, 85770, 85771, 85879, 85880, 87390) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 8;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(26749, @POOL + 0, 0, 'Elwynn Forest (Echo Ridge Mine) - Battered Chest (2843)'),
(@OGUID + 0, @POOL + 0, 0, 'Elwynn Forest (Echo Ridge Mine) - Battered Chest (2843)'),
(34797, @POOL + 0, 0, 'Elwynn Forest (Echo Ridge Mine) - Battered Chest (2843)'),
(@OGUID + 1, @POOL + 0, 0, 'Elwynn Forest (Echo Ridge Mine) - Battered Chest (2843)'),
(34798, @POOL + 1, 0, 'Elwynn Forest (Northshire Vineyards) - Battered Chest (2843)'),
(26756, @POOL + 1, 0, 'Elwynn Forest (Northshire Vineyards) - Battered Chest (2843)'),
(85653, @POOL + 1, 0, 'Elwynn Forest (Northshire Vineyards) - Battered Chest (2843)'),
(26716, @POOL + 2, 0, 'Elwynn Forest - Battered Chest (106318)'),
(26814, @POOL + 2, 0, 'Elwynn Forest - Battered Chest (106318)'),
(27006, @POOL + 2, 0, 'Elwynn Forest - Battered Chest (106318)'),
(33492, @POOL + 2, 0, 'Elwynn Forest - Battered Chest (106318)'),
(85762, @POOL + 2, 0, 'Elwynn Forest - Battered Chest (106318)'),
(85763, @POOL + 2, 0, 'Elwynn Forest - Battered Chest (106318)'),
(@OGUID + 2, @POOL + 3, 0, 'Elwynn Forest (Northshire Valley) - Battered Chest (2843)'),
(26234, @POOL + 4, 0, 'Elwynn Forest (Crystal Lake) - Battered Chest (106318)'),
(26978, @POOL + 4, 0, 'Elwynn Forest (Crystal Lake) - Battered Chest (106318)'),
(33616, @POOL + 4, 0, 'Elwynn Forest (Crystal Lake) - Battered Chest (106318)'),
(85761, @POOL + 4, 0, 'Elwynn Forest (Crystal Lake) - Battered Chest (106318)'),
(26865, @POOL + 5, 0, 'Elwynn Forest (Forest''s Edge) - Battered Chest (106318)'),
(34032, @POOL + 5, 0, 'Elwynn Forest (Forest''s Edge) - Battered Chest (106318)'),
(85747, @POOL + 5, 0, 'Elwynn Forest (Forest''s Edge) - Battered Chest (106318)'),
(26895, @POOL + 6, 0, 'Elwynn Forest (Jerod''s Landing) - Battered Chest (106318)'),
(85746, @POOL + 6, 0, 'Elwynn Forest (Jerod''s Landing) - Battered Chest (106318)'),
(87390, @POOL + 6, 0, 'Elwynn Forest (Jerod''s Landing) - Battered Chest (106318)'),
(26916, @POOL + 7, 0, 'Elwynn Forest (Brackwell Pumpkin Patch) - Battered Chest (106318)'),
(85745, @POOL + 7, 0, 'Elwynn Forest (Brackwell Pumpkin Patch) - Battered Chest (106318)'),
(85756, @POOL + 7, 0, 'Elwynn Forest (Brackwell Pumpkin Patch) - Battered Chest (106318)'),
(85879, @POOL + 7, 0, 'Elwynn Forest (Brackwell Pumpkin Patch) - Battered Chest (106318)'),
(26995, @POOL + 8, 0, 'Elwynn Forest (Stone Cairn Lake) - Battered Chest (106318)'),
(30714, @POOL + 8, 0, 'Elwynn Forest (Stone Cairn Lake) - Battered Chest (106318)'),
(33421, @POOL + 8, 0, 'Elwynn Forest (Stone Cairn Lake) - Battered Chest (106318)'),
(85759, @POOL + 8, 0, 'Elwynn Forest (Stone Cairn Lake) - Battered Chest (106318)'),
(85880, @POOL + 8, 0, 'Elwynn Forest (Stone Cairn Lake) - Battered Chest (106318)'),
(@OGUID + 3, @POOL + 8, 0, 'Elwynn Forest (Stone Cairn Lake) - Battered Chest (106318)'),
(@OGUID + 4, @POOL + 8, 0, 'Elwynn Forest (Stone Cairn Lake) - Battered Chest (106318)'),
(27000, @POOL + 9, 0, 'Elwynn Forest (Heroes'' Vigil) - Battered Chest (106318)'),
(@OGUID + 5, @POOL + 10, 0, 'Elwynn Forest (Jasperlode Mine) - Battered Chest (106318)'),
(26974, @POOL + 10, 0, 'Elwynn Forest (Jasperlode Mine) - Battered Chest (106318)'),
(30704, @POOL + 10, 0, 'Elwynn Forest (Jasperlode Mine) - Battered Chest (106318)'),
(30782, @POOL + 10, 0, 'Elwynn Forest (Jasperlode Mine) - Battered Chest (106318)'),
(@OGUID + 6, @POOL + 10, 0, 'Elwynn Forest (Jasperlode Mine) - Battered Chest (106318)'),
(85751, @POOL + 10, 0, 'Elwynn Forest (Jasperlode Mine) - Battered Chest (106318)'),
(26886, @POOL + 11, 0, 'Elwynn Forest (Fargodeep Mine) - Battered Chest (106318)'),
(30934, @POOL + 11, 0, 'Elwynn Forest (Fargodeep Mine) - Battered Chest (106318)'),
(30950, @POOL + 11, 0, 'Elwynn Forest (Fargodeep Mine) - Battered Chest (106318)'),
(32466, @POOL + 11, 0, 'Elwynn Forest (Fargodeep Mine) - Battered Chest (106318)'),
(85770, @POOL + 11, 0, 'Elwynn Forest (Fargodeep Mine) - Battered Chest (106318)'),
(85771, @POOL + 11, 0, 'Elwynn Forest (Fargodeep Mine) - Battered Chest (106318)'),
(@OGUID + 7, @POOL + 12, 0, 'Elwynn Forest (Thunder Falls) - Battered Chest (106318)'),
(@OGUID + 8, @POOL + 13, 0, 'Elwynn Forest (Mirror Lake Orchard) - Battered Chest (106318)');

-- Redridge Mountains (issue #7839)
SET @OGUID := 8877;
SET @POOL := 11740;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2849, 2850) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 25;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2850, 0, 1, 1, -9324.9228515625, -2830.859375, 69.00981903076171875, -1.25663590431213378, 0, 0, -0.5877847671508789, 0.809017360210418701, 600, 100, 1), -- Redridge Mountains (Lake Everstill)
(@OGUID + 1, 2849, 0, 1, 1, -9602.6982421875, -2524.008544921875, 60.53268814086914062, 0.61086350679397583, 0, 0, 0.3007049560546875, 0.953717231750488281, 600, 100, 1), -- Redridge Mountains (Lakeridge Highway)
(@OGUID + 2, 2849, 0, 1, 1, -9799.302734375, -2215.5751953125, 58.66006088256835937, -0.64577174186706542, 0, 0, -0.31730461120605468, 0.948323667049407958, 600, 100, 1), -- Redridge Mountains (Lakeridge Highway)
(@OGUID + 3, 2849, 0, 1, 1, -8966.2470703125, -2076.493408203125, 132.4444427490234375, -0.89011663198471069, 0, 0, -0.43051052093505859, 0.902585566043853759, 600, 100, 1), -- Redridge Mountains (Redridge Canyons)
(@OGUID + 4, 2849, 0, 1, 1, -8985.033203125, -2179.1015625, 132.6205902099609375, -0.94247663021087646, 0, 0, -0.45398998260498046, 0.891006767749786376, 600, 100, 1), -- Redridge Mountains (Redridge Canyons)
(@OGUID + 5, 2849, 0, 1, 1, -8884.3046875, -2160.68359375, 132.4445343017578125, -0.05235888436436653, 0, 0, -0.02617645263671875, 0.999657332897186279, 600, 100, 1), -- Redridge Mountains (Redridge Canyons)
(@OGUID + 6, 2850, 0, 1, 1, -9417.3203125, -3387.52001953125, 88.85700225830078, 0.03490599989891052, 0, 0, 0.017452100291848183, 0.9998480081558228, 600, 100, 1), -- Redridge Mountains (Stonewatch Falls)
(@OGUID + 7, 2850, 0, 1, 1, -9542.216796875, -3255.591064453125, 48.84639358520507812, 3.577930212020874023, 0, 0, -0.97629547119140625, 0.216442063450813293, 600, 100, 1), -- Redridge Mountains (Stonewatch Falls)
(@OGUID + 8, 2850, 0, 1, 1, -9302.4609375, -3193.2490234375, 103.9135971069335937, -0.19198516011238098, 0, 0, -0.09584522247314453, 0.995396256446838378, 600, 100, 1), -- Redridge Mountains (Galardell Valley)
(@OGUID + 9, 2850, 0, 1, 1, -9261.13671875, -3212.764404296875, 101.6743621826171875, -1.44862210750579833, 0, 0, -0.66261959075927734, 0.748956084251403808, 600, 100, 1), -- Redridge Mountains (Galardell Valley)
(@OGUID + 10, 2850, 0, 1, 1, -9246.90234375, -3418.0341796875, 109.5378189086914062, -2.26892542839050292, 0, 0, -0.90630722045898437, 0.422619491815567016, 600, 100, 1), -- Redridge Mountains (Galardell Valley)
(@OGUID + 11, 2850, 0, 1, 1, -9117.5966796875, -3225.17041015625, 100.7857666015625, 3.682650327682495117, 0, 0, -0.96362972259521484, 0.26724100112915039, 600, 100, 1), -- Redridge Mountains (Galardell Valley)
(@OGUID + 12, 2850, 0, 1, 1, -9223.849609375, -3300.39990234375, 101.31999969482422, 6.265729904174805, 0, 0, -0.008726119995117188, 0.9999619722366333, 600, 100, 1), -- Redridge Mountains (Galardell Valley)
(@OGUID + 13, 2850, 0, 1, 1, -9373.0693359375, -3168.828125, 83.51155853271484375, 1.797688722610473632, 0, 0, 0.7826080322265625, 0.622514784336090087, 600, 100, 1), -- Redridge Mountains (Galardell Valley)
(@OGUID + 14, 2850, 0, 1, 1, -9278.630859375, -3312.232177734375, 125.9852828979492187, 2.583080768585205078, 0, 0, 0.961260795593261718, 0.275640487670898437, 600, 100, 1), -- Redridge Mountains (Galardell Valley)
(@OGUID + 15, 2850, 0, 1, 1, -9406.75, -3008.83203125, 136.68701171875, 0.08726600557565689, 0, 0, 0.043619155883789062, 0.999048233032226562, 600, 100, 1), -- Redridge Mountains (Stonewatch)
(@OGUID + 16, 2850, 0, 1, 1, -9355.0546875, -3053.42138671875, 136.68701171875, -0.52359795570373535, 0, 0, -0.25881862640380859, 0.965925931930541992, 600, 100, 1), -- Redridge Mountains (Stonewatch)
(@OGUID + 17, 2850, 0, 1, 1, -8720.1923828125, -2338.024658203125, 155.9163055419921875, 5.637413978576660156, 0, 0, -0.31730461120605468, 0.948323667049407958, 600, 100, 1), -- Redridge Mountains (Render's Camp)
(@OGUID + 18, 2850, 0, 1, 1, -9298.0048828125, -2937.328857421875, 163.846466064453125, 0.628316879272460937, 0, 0, 0.309016227722167968, 0.95105677843093872, 600, 100, 1), -- Redridge Mountains (Stonewatch Tower)
(@OGUID + 19, 2850, 0, 1, 1, -8792.59765625, -2175.8017578125, 146.435943603515625, 1.012289404869079589, 0, 0, 0.484808921813964843, 0.87462007999420166, 600, 100, 1), -- Redridge Mountains (Render's Rock)
(@OGUID + 20, 2850, 0, 1, 1, -8831.21484375, -2198.59228515625, 139.9498443603515625, 1.884953022003173828, 0, 0, 0.809016227722167968, 0.587786316871643066, 600, 100, 1), -- Redridge Mountains (Render's Rock)
(@OGUID + 21, 2850, 0, 1, 1, -8694.732421875, -2143.475341796875, 158.2552032470703125, -1.51843619346618652, 0, 0, -0.6883544921875, 0.725374460220336914, 600, 100, 1), -- Redridge Mountains (Render's Rock)
(@OGUID + 22, 2850, 0, 1, 1, -8686.611328125, -2301.042724609375, 156.813751220703125, -1.90240895748138427, 0, 0, -0.81411552429199218, 0.580702960491180419, 600, 100, 1), -- Redridge Mountains (Render's Rock)
(@OGUID + 23, 2850, 0, 1, 1, -9740.87890625, -3174.8759765625, 58.60884475708007812, -0.19198516011238098, 0, 0, -0.09584522247314453, 0.995396256446838378, 600, 100, 1), -- Redridge Mountains (Render's Valley)
(@OGUID + 24, 2849, 0, 1, 1, -8883.466796875, -2002.71484375, 134.5277862548828125, 2.076939344406127929, 0, 0, 0.861628532409667968, 0.50753939151763916, 600, 100, 1), -- Redridge Mountains (Rethban Caverns)
(@OGUID + 25, 2850, 0, 1, 1, -9373.0439453125, -3079.240478515625, 158.0719757080078125, -2.49581837654113769, 0, 0, -0.94832324981689453, 0.317305892705917358, 600, 100, 1); -- Redridge Mountains (Stonewatch Keep)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2849, 2850) AND `guid` IN (18583, 18917, 20651, 20765, 20771, 20793, 20798, 28632, 29240, 31122, 31127, 31130, 31132, 42621, 85820, 85821, 85822, 85823, 85826, 85827, 85835);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 13;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Redridge Mountains (Lake Everstill) - Chests'),
(@POOL + 1, 1, 'Redridge Mountains (Lakeridge Highway) - Chests'),
(@POOL + 2, 1, 'Redridge Mountains (Redridge Canyons) - Chests'),
(@POOL + 3, 1, 'Redridge Mountains (Three Corners) - Chests'),
(@POOL + 4, 1, 'Redridge Mountains (Stonewatch Falls) - Chests'),
(@POOL + 5, 1, 'Redridge Mountains (Galardell Valley) - Chests'),
(@POOL + 6, 1, 'Redridge Mountains (Stonewatch) - Chests'),
(@POOL + 7, 1, 'Redridge Mountains (Render''s Camp) - Chests'),
(@POOL + 8, 1, 'Redridge Mountains (Stonewatch Tower) - Chests'),
(@POOL + 9, 1, 'Redridge Mountains (Render''s Rock) - Chests'),
(@POOL + 10, 1, 'Redridge Mountains (Render''s Valley) - Chests'),
(@POOL + 11, 1, 'Redridge Mountains (Alther''s Mill) - Chests'),
(@POOL + 12, 1, 'Redridge Mountains (Rethban Caverns) - Chests'),
(@POOL + 13, 1, 'Redridge Mountains (Stonewatch Keep) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (18583, 18917, 20651, 20765, 20771, 20793, 20798, 28632, 29240, 31122, 31127, 31130, 31132, 42621, 85820, 85821, 85822, 85823, 85826, 85827, 85835) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 25;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(20651, @POOL + 0, 0, 'Redridge Mountains (Lake Everstill) - Battered Chest (2849)'),
(@OGUID + 0, @POOL + 0, 0, 'Redridge Mountains (Lake Everstill) - Solid Chest (2850)'),
(20798, @POOL + 1, 0, 'Redridge Mountains (Lakeridge Highway) - Battered Chest (2849)'),
(@OGUID + 1, @POOL + 1, 0, 'Redridge Mountains (Lakeridge Highway) - Battered Chest (2849)'),
(@OGUID + 2, @POOL + 1, 0, 'Redridge Mountains (Lakeridge Highway) - Battered Chest (2849)'),
(85821, @POOL + 1, 0, 'Redridge Mountains (Lakeridge Highway) - Battered Chest (2849)'),
(28632, @POOL + 2, 0, 'Redridge Mountains (Redridge Canyons) - Battered Chest (2849)'),
(31130, @POOL + 2, 0, 'Redridge Mountains (Redridge Canyons) - Battered Chest (2849)'),
(@OGUID + 3, @POOL + 2, 0, 'Redridge Mountains (Redridge Canyons) - Battered Chest (2849)'),
(@OGUID + 4, @POOL + 2, 0, 'Redridge Mountains (Redridge Canyons) - Battered Chest (2849)'),
(85822, @POOL + 2, 0, 'Redridge Mountains (Redridge Canyons) - Battered Chest (2849)'),
(@OGUID + 5, @POOL + 2, 0, 'Redridge Mountains (Redridge Canyons) - Battered Chest (2849)'),
(31127, @POOL + 3, 0, 'Redridge Mountains (Three Corners) - Battered Chest (2849)'),
(85820, @POOL + 3, 0, 'Redridge Mountains (Three Corners) - Battered Chest (2849)'),
(85835, @POOL + 3, 0, 'Redridge Mountains (Three Corners) - Battered Chest (2849)'),
(18583, @POOL + 4, 0, 'Redridge Mountains (Stonewatch Falls) - Solid Chest (2850)'),
(42621, @POOL + 4, 0, 'Redridge Mountains (Stonewatch Falls) - Solid Chest (2850)'),
(@OGUID + 6, @POOL + 4, 0, 'Redridge Mountains (Stonewatch Falls) - Solid Chest (2850)'),
(@OGUID + 7, @POOL + 4, 0, 'Redridge Mountains (Stonewatch Falls) - Solid Chest (2850)'),
(18917, @POOL + 5, 0, 'Redridge Mountains (Galardell Valley) - Solid Chest (2850)'),
(20765, @POOL + 5, 0, 'Redridge Mountains (Galardell Valley) - Solid Chest (2850)'),
(@OGUID + 8, @POOL + 5, 0, 'Redridge Mountains (Galardell Valley) - Solid Chest (2850)'),
(@OGUID + 9, @POOL + 5, 0, 'Redridge Mountains (Galardell Valley) - Solid Chest (2850)'),
(@OGUID + 10, @POOL + 5, 0, 'Redridge Mountains (Galardell Valley) - Solid Chest (2850)'),
(@OGUID + 11, @POOL + 5, 0, 'Redridge Mountains (Galardell Valley) - Solid Chest (2850)'),
(@OGUID + 12, @POOL + 5, 0, 'Redridge Mountains (Galardell Valley) - Solid Chest (2850)'),
(@OGUID + 13, @POOL + 5, 0, 'Redridge Mountains (Galardell Valley) - Solid Chest (2850)'),
(@OGUID + 14, @POOL + 5, 0, 'Redridge Mountains (Galardell Valley) - Solid Chest (2850)'),
(@OGUID + 15, @POOL + 6, 0, 'Redridge Mountains (Stonewatch) - Solid Chest (2850)'),
(85826, @POOL + 6, 0, 'Redridge Mountains (Stonewatch) - Solid Chest (2850)'),
(@OGUID + 16, @POOL + 6, 0, 'Redridge Mountains (Stonewatch) - Solid Chest (2850)'),
(29240, @POOL + 7, 0, 'Redridge Mountains (Render''s Camp) - Solid Chest (2850)'),
(85827, @POOL + 7, 0, 'Redridge Mountains (Render''s Camp) - Solid Chest (2850)'),
(@OGUID + 17, @POOL + 7, 0, 'Redridge Mountains (Render''s Camp) - Solid Chest (2850)'),
(31132, @POOL + 8, 0, 'Redridge Mountains (Stonewatch Tower) - Solid Chest (2850)'),
(@OGUID + 18, @POOL + 8, 0, 'Redridge Mountains (Stonewatch Tower) - Solid Chest (2850)'),
(20793, @POOL + 9, 0, 'Redridge Mountains (Render''s Rock) - Solid Chest (2850)'),
(@OGUID + 19, @POOL + 9, 0, 'Redridge Mountains (Render''s Rock) - Solid Chest (2850)'),
(@OGUID + 20, @POOL + 9, 0, 'Redridge Mountains (Render''s Rock) - Solid Chest (2850)'),
(@OGUID + 21, @POOL + 9, 0, 'Redridge Mountains (Render''s Rock) - Solid Chest (2850)'),
(@OGUID + 22, @POOL + 9, 0, 'Redridge Mountains (Render''s Rock) - Solid Chest (2850)'),
(@OGUID + 23, @POOL + 10, 0, 'Redridge Mountains (Render''s Valley) - Solid Chest (2850)'),
(85823, @POOL + 11, 0, 'Redridge Mountains (Alther''s Mill) - Battered Chest (2849)'),
(31122, @POOL + 12, 0, 'Redridge Mountains (Rethban Caverns) - Battered Chest (2849)'),
(@OGUID + 24, @POOL + 12, 0, 'Redridge Mountains (Rethban Caverns) - Battered Chest (2849)'),
(20771, @POOL + 13, 0, 'Redridge Mountains (Stonewatch Keep) - Solid Chest (2850)'),
(@OGUID + 25, @POOL + 13, 0, 'Redridge Mountains (Stonewatch Keep) - Solid Chest (2850)');

-- Hillsbrad Foothills (issue #5533)
SET @OGUID := 5684;
SET @POOL := 11770;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2850, 2852, 2855, 3715, 4096) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 15;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2850, 0, 1, 1, -483.284393310546875, -1343.4644775390625, 53.69676589965820312, 2.094393253326416015, 0, 0, 0.866024971008300781, 0.50000077486038208, 600, 100, 1), -- Hillsbrad Foothills (Durnholde Keep)
(@OGUID + 1, 2855, 0, 1, 1, -1036.1400146484375, -370.84967041015625, 2.568792104721069335, -1.15191638469696044, 0, 0, -0.54463863372802734, 0.838670849800109863, 600, 100, 1), -- Hillsbrad Foothills (Western Strand)
(@OGUID + 2, 2855, 0, 1, 1, -1068.2099609375, -78.6024322509765625, 1.357496023178100585, 1.431168079376220703, 0, 0, 0.656058311462402343, 0.754710197448730468, 600, 100, 1), -- Hillsbrad Foothills (Western Strand)
(@OGUID + 3, 2852, 0, 1, 1, -890.01116943359375, -1052.2489013671875, 31.26925277709960937, 4.694936752319335937, 0, 0, -0.71325016021728515, 0.700909554958343505, 600, 100, 1), -- Hillsbrad Foothills (Nethander Stead)
(@OGUID + 4, 2855, 0, 1, 1, -191.32183837890625, -330.403717041015625, 53.12753677368164062, -0.34906521439552307, 0, 0, -0.17364788055419921, 0.984807789325714111, 600, 100, 1), -- Hillsbrad Foothills (Darrow Hill)
(@OGUID + 5, 2855, 0, 1, 1, -243.951385498046875, -378.06109619140625, 47.67357254028320312, 1.623155713081359863, 0, 0, 0.725374221801757812, 0.688354730606079101, 600, 100, 1), -- Hillsbrad Foothills (Darrow Hill)
(@OGUID + 6, 3715, 0, 1, 1, -396.27374267578125, -61.4485664367675781, 54.47694778442382812, 3.24634718894958496, 0, 0, -0.99862861633300781, 0.052353221923112869, 600, 100, 1), -- Hillsbrad Foothills (Hillsbrad Fields)
(@OGUID + 7, 3715, 0, 1, 1, -526.99786376953125, 100.357452392578125, 56.8403472900390625, 4.223697185516357421, 0, 0, -0.85716724395751953, 0.515038192272186279, 600, 100, 1), -- Hillsbrad Foothills (Hillsbrad Fields)
(@OGUID + 8, 3715, 0, 1, 1, -566.7322998046875, 32.3075103759765625, 49.8842926025390625, 2.530723094940185546, 0, 0, 0.953716278076171875, 0.300707906484603881, 600, 100, 1), -- Hillsbrad Foothills (Hillsbrad Fields)
(@OGUID + 9, 3715, 0, 1, 1, -488.52093505859375, 109.9807662963867187, 60.41828155517578125, 6.230826377868652343, 0, 0, -0.02617645263671875, 0.999657332897186279, 600, 100, 1), -- Hillsbrad Foothills (Hillsbrad Fields)
(@OGUID + 10, 3715, 0, 1, 1, -336.640411376953125, 32.69829559326171875, 55.42116546630859375, 2.635444164276123046, 0, 0, 0.96814727783203125, 0.250381410121917724, 600, 100, 1), -- Hillsbrad Foothills (Hillsbrad Fields)
(@OGUID + 11, 4096, 0, 1, 1, -1290.2545166015625, -1224.90478515625, 22.95701026916503906, 5.009094715118408203, 0, 0, -0.59482288360595703, 0.80385679006576538, 600, 100, 1), -- Hillsbrad Foothills (Dun Garok)
(@OGUID + 12, 4096, 0, 1, 1, -1296.3409423828125, -1172.9820556640625, 38.00413894653320312, 1.570795774459838867, 0, 0, 0.707106590270996093, 0.707106947898864746, 600, 100, 1), -- Hillsbrad Foothills (Dun Garok)
(@OGUID + 13, 4096, 0, 1, 1, -801.11456298828125, 65.31809234619140625, 8.892019271850585937, 0.785396754741668701, 0, 0, 0.38268280029296875, 0.923879802227020263, 600, 100, 1), -- Hillsbrad Foothills (Azurelode Mine)
(@OGUID + 14, 4096, 0, 1, 1, -871.0264892578125, 217.2234649658203125, 8.804251670837402343, 2.286378860473632812, 0, 0, 0.909960746765136718, 0.414694398641586303, 600, 100, 1), -- Hillsbrad Foothills (Azurelode Mine)
(@OGUID + 15, 2855, 0, 1, 1, -1340.1, 582.887, 103.529, -1.48353, 0, 0, 0.67559, -0.737277, 600, 100, 1); -- Hillsbrad Foothills (Purgation Isle)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2850, 2852, 2855, 3715, 4096) AND `guid` IN (20885, 29292, 29647, 29650, 29653, 30018, 30032, 30033, 30036, 85660, 85664, 85676, 85692, 85804, 85830, 85831, 85846, 85849, 85851);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 7;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Hillsbrad Foothills (Durnholde Keep) - Chests'),
(@POOL + 1, 1, 'Hillsbrad Foothills (Western Strand) - Chests'),
(@POOL + 2, 1, 'Hillsbrad Foothills (Nethander Stead) - Chests'),
(@POOL + 3, 1, 'Hillsbrad Foothills (Darrow Hill) - Chests'),
(@POOL + 4, 1, 'Hillsbrad Foothills (Hillsbrad Fields) - Chests'),
(@POOL + 5, 1, 'Hillsbrad Foothills (Dun Garok) - Chests'),
(@POOL + 6, 1, 'Hillsbrad Foothills (Azurelode Mine) - Chests'),
(@POOL + 7, 1, 'Hillsbrad Foothills (Purgation Isle) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (20885, 29292, 29647, 29650, 29653, 30018, 30032, 30033, 30036, 85660, 85664, 85676, 85692, 85804, 85830, 85831, 85846, 85849, 85851) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 15;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(30018, @POOL + 0, 0, 'Hillsbrad Foothills (Durnholde Keep) - Solid Chest (2850)'),
(85660, @POOL + 0, 0, 'Hillsbrad Foothills (Durnholde Keep) - Solid Chest (2850)'),
(85664, @POOL + 0, 0, 'Hillsbrad Foothills (Durnholde Keep) - Solid Chest (2850)'),
(@OGUID + 0, @POOL + 0, 0, 'Hillsbrad Foothills (Durnholde Keep) - Solid Chest (2850)'),
(29292, @POOL + 1, 0, 'Hillsbrad Foothills (Western Strand) - Solid Chest (2852)'),
(85676, @POOL + 1, 0, 'Hillsbrad Foothills (Western Strand) - Solid Chest (2852)'),
(85849, @POOL + 1, 0, 'Hillsbrad Foothills (Western Strand) - Solid Chest (2852)'),
(29653, @POOL + 1, 0, 'Hillsbrad Foothills (Western Strand) - Solid Chest (2855)'),
(@OGUID + 1, @POOL + 1, 0, 'Hillsbrad Foothills (Western Strand) - Solid Chest (2855)'),
(85851, @POOL + 1, 0, 'Hillsbrad Foothills (Western Strand) - Solid Chest (2855)'),
(@OGUID + 2, @POOL + 1, 0, 'Hillsbrad Foothills (Western Strand) - Solid Chest (2855)'),
(29647, @POOL + 2, 0, 'Hillsbrad Foothills (Nethander Stead) - Solid Chest (2852)'),
(85846, @POOL + 2, 0, 'Hillsbrad Foothills (Nethander Stead) - Solid Chest (2852)'),
(@OGUID + 3, @POOL + 2, 0, 'Hillsbrad Foothills (Nethander Stead) - Solid Chest (2852)'),
(30033, @POOL + 3, 0, 'Hillsbrad Foothills (Darrow Hill) - Solid Chest (2855)'),
(@OGUID + 4, @POOL + 3, 0, 'Hillsbrad Foothills (Darrow Hill) - Solid Chest (2855)'),
(85692, @POOL + 3, 0, 'Hillsbrad Foothills (Darrow Hill) - Solid Chest (2855)'),
(@OGUID + 5, @POOL + 3, 0, 'Hillsbrad Foothills (Darrow Hill) - Solid Chest (2855)'),
(20885, @POOL + 4, 0, 'Hillsbrad Foothills (Hillsbrad Fields) - Tattered Chest (3715)'),
(30036, @POOL + 4, 0, 'Hillsbrad Foothills (Hillsbrad Fields) - Tattered Chest (3715)'),
(85804, @POOL + 4, 0, 'Hillsbrad Foothills (Hillsbrad Fields) - Tattered Chest (3715)'),
(@OGUID + 6, @POOL + 4, 0, 'Hillsbrad Foothills (Hillsbrad Fields) - Tattered Chest (3715)'),
(@OGUID + 7, @POOL + 4, 0, 'Hillsbrad Foothills (Hillsbrad Fields) - Tattered Chest (3715)'),
(@OGUID + 8, @POOL + 4, 0, 'Hillsbrad Foothills (Hillsbrad Fields) - Tattered Chest (3715)'),
(@OGUID + 9, @POOL + 4, 0, 'Hillsbrad Foothills (Hillsbrad Fields) - Tattered Chest (3715)'),
(@OGUID + 10, @POOL + 4, 0, 'Hillsbrad Foothills (Hillsbrad Fields) - Tattered Chest (3715)'),
(30032, @POOL + 5, 0, 'Hillsbrad Foothills (Dun Garok) - Tattered Chest (4096)'),
(85830, @POOL + 5, 0, 'Hillsbrad Foothills (Dun Garok) - Tattered Chest (4096)'),
(@OGUID + 11, @POOL + 5, 0, 'Hillsbrad Foothills (Dun Garok) - Tattered Chest (4096)'),
(@OGUID + 12, @POOL + 5, 0, 'Hillsbrad Foothills (Dun Garok) - Tattered Chest (4096)'),
(29650, @POOL + 6, 0, 'Hillsbrad Foothills (Azurelode Mine) - Tattered Chest (4096)'),
(85831, @POOL + 6, 0, 'Hillsbrad Foothills (Azurelode Mine) - Tattered Chest (4096)'),
(@OGUID + 13, @POOL + 6, 0, 'Hillsbrad Foothills (Azurelode Mine) - Tattered Chest (4096)'),
(@OGUID + 14, @POOL + 6, 0, 'Hillsbrad Foothills (Azurelode Mine) - Tattered Chest (4096)'),
(@OGUID + 15, @POOL + 7, 0, 'Hillsbrad Foothills (Purgation Isle) - Solid Chest (2855)');

-- Swamp of Sorrows (issue #5531)
SET @OGUID := 7098;
SET @POOL := 11780;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2857, 4149) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 15;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2857, 0, 1, 1, -9985.9189453125, -3625.969970703125, 22.37901115417480468, -1.90240895748138427, 0, 0, -0.81411552429199218, 0.580702960491180419, 600, 100, 1), -- Swamp of Sorrows (Fallow Sanctuary)
(@OGUID + 1, 2857, 0, 1, 1, -9942.6689453125, -3645.36376953125, 23.61888694763183593, 1.518436431884765625, 0, 0, 0.688354551792144775, 0.725374400615692138, 600, 100, 1), -- Swamp of Sorrows (Fallow Sanctuary)
(@OGUID + 2, 2857, 0, 1, 1, -9977.3935546875, -3658.884033203125, 21.83572006225585937, 1.361356139183044433, 0, 0, 0.629320144653320312, 0.77714616060256958, 600, 100, 1), -- Swamp of Sorrows (Fallow Sanctuary)
(@OGUID + 3, 2857, 0, 1, 1, -10002.0126953125, -3529.927001953125, 22.36107826232910156, 2.722713708877563476, 0, 0, 0.978147625923156738, 0.207911655306816101, 600, 100, 1), -- Swamp of Sorrows (Fallow Sanctuary)
(@OGUID + 4, 2857, 0, 1, 1, -9901.6328125, -3731.317626953125, 22.16193771362304687, 2.426007747650146484, 0, 0, 0.936672210693359375, 0.350207358598709106, 600, 100, 1), -- Swamp of Sorrows
(@OGUID + 5, 4149, 0, 1, 1, -11101.2, -3831.97, 3.0087, 3.14159, 0, 0, -1, 0, 600, 100, 1), -- Swamp of Sorrows
(@OGUID + 6, 4149, 0, 1, 1, -10550.66015625, -4400.33740234375, 0.416397005319595336, -2.61798930168151855, 0, 0, -0.96592521667480468, 0.258821308612823486, 600, 100, 1), -- Swamp of Sorrows (Misty Reed Strand)
(@OGUID + 7, 4149, 0, 1, 1, -10037.548828125, -4313.46337890625, 0.25465598702430725, -1.79768872261047363, 0, 0, -0.7826080322265625, 0.622514784336090087, 600, 100, 1), -- Swamp of Sorrows (Misty Reed Strand)
(@OGUID + 8, 4149, 0, 1, 1, -10819.509765625, -4266.5439453125, -4.39960718154907226, 2.059488296508789062, 0, 0, 0.857167243957519531, 0.515038192272186279, 600, 100, 1), -- Swamp of Sorrows (Misty Reed Strand)
(@OGUID + 9, 4149, 0, 1, 1, -10906.5966796875, -4208.0302734375, 1.010478973388671875, 0.802850902080535888, 0, 0, 0.390730857849121093, 0.920504987239837646, 600, 100, 1), -- Swamp of Sorrows (Misty Reed Strand)
(@OGUID + 10, 4149, 0, 1, 1, -10314.052734375, -4401.572265625, 0.398093998432159423, 1.343901276588439941, 0, 0, 0.622513771057128906, 0.78260880708694458, 600, 100, 1), -- Swamp of Sorrows (Misty Reed Strand)
(@OGUID + 11, 4149, 0, 1, 1, -10426.7236328125, -4390.78466796875, 5.122471809387207031, 0.890116631984710693, 0, 0, 0.430510520935058593, 0.902585566043853759, 600, 100, 1), -- Swamp of Sorrows (Misty Reed Strand)
(@OGUID + 12, 4149, 0, 1, 1, -11054.106, -4122.135, 0.538078, 5.5676007, 0, 0, -0.35020733, 0.9366722, 600, 100, 1), -- Swamp of Sorrows (Misty Reed Strand)
(@OGUID + 13, 2857, 0, 1, 1, -10105.2451171875, -2333.808837890625, 29.01365852355957031, -1.62315571308135986, 0, 0, -0.72537422180175781, 0.688354730606079101, 600, 100, 1), -- Swamp of Sorrows (Misty Valley)
(@OGUID + 14, 2857, 0, 1, 1, -10143.9033203125, -2490.888671875, 24.68321418762207031, 3.90954136848449707, 0, 0, -0.92718315124511718, 0.37460830807685852, 600, 100, 1), -- Swamp of Sorrows (Misty Valley)
(@OGUID + 15, 4149, 0, 1, 1, -10963.12109375, -3677.28076171875, 24.18764495849609375, -2.16420578956604003, 0, 0, -0.88294696807861328, 0.469472706317901611, 600, 100, 1); -- Swamp of Sorrows (Stagalbog Cave)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2857, 4149) AND `guid` IN (13978, 13979, 30992, 31014, 31016, 31044, 31045, 85707, 85859);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 5;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Swamp of Sorrows (Fallow Sanctuary) - Chests'),
(@POOL + 1, 1, 'Swamp of Sorrows (Itharius''s Cave) - Chests'),
(@POOL + 2, 1, 'Swamp of Sorrows - Chests'),
(@POOL + 3, 1, 'Swamp of Sorrows (Misty Reed Strand) - Chests'),
(@POOL + 4, 1, 'Swamp of Sorrows (Misty Valley) - Chests'),
(@POOL + 5, 1, 'Swamp of Sorrows (Stagalbog Cave) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (13978, 13979, 30992, 31014, 31016, 31044, 31045, 85707, 85859) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 15;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(30992, @POOL + 0, 0, 'Swamp of Sorrows (Fallow Sanctuary) - Solid Chest (2857)'),
(31014, @POOL + 0, 0, 'Swamp of Sorrows (Fallow Sanctuary) - Solid Chest (2857)'),
(@OGUID + 0, @POOL + 0, 0, 'Swamp of Sorrows (Fallow Sanctuary) - Solid Chest (2857)'),
(@OGUID + 1, @POOL + 0, 0, 'Swamp of Sorrows (Fallow Sanctuary) - Solid Chest (2857)'),
(85859, @POOL + 0, 0, 'Swamp of Sorrows (Fallow Sanctuary) - Solid Chest (2857)'),
(@OGUID + 2, @POOL + 0, 0, 'Swamp of Sorrows (Fallow Sanctuary) - Solid Chest (2857)'),
(@OGUID + 3, @POOL + 0, 0, 'Swamp of Sorrows (Fallow Sanctuary) - Solid Chest (2857)'),
(31016, @POOL + 1, 0, 'Swamp of Sorrows (Itharius''s Cave) - Solid Chest (2857)'),
(85707, @POOL + 1, 0, 'Swamp of Sorrows (Itharius''s Cave) - Solid Chest (2857)'),
(@OGUID + 4, @POOL + 2, 0, 'Swamp of Sorrows - Solid Chest (2857)'),
(13979, @POOL + 2, 0, 'Swamp of Sorrows - Solid Chest (4149)'),
(@OGUID + 5, @POOL + 2, 0, 'Swamp of Sorrows - Solid Chest (4149)'),
(31044, @POOL + 3, 0, 'Swamp of Sorrows (Misty Reed Strand) - Solid Chest (4149)'),
(31045, @POOL + 3, 0, 'Swamp of Sorrows (Misty Reed Strand) - Solid Chest (4149)'),
(@OGUID + 6, @POOL + 3, 0, 'Swamp of Sorrows (Misty Reed Strand) - Solid Chest (4149)'),
(@OGUID + 7, @POOL + 3, 0, 'Swamp of Sorrows (Misty Reed Strand) - Solid Chest (4149)'),
(@OGUID + 8, @POOL + 3, 0, 'Swamp of Sorrows (Misty Reed Strand) - Solid Chest (4149)'),
(@OGUID + 9, @POOL + 3, 0, 'Swamp of Sorrows (Misty Reed Strand) - Solid Chest (4149)'),
(@OGUID + 10, @POOL + 3, 0, 'Swamp of Sorrows (Misty Reed Strand) - Solid Chest (4149)'),
(@OGUID + 11, @POOL + 3, 0, 'Swamp of Sorrows (Misty Reed Strand) - Solid Chest (4149)'),
(@OGUID + 12, @POOL + 3, 0, 'Swamp of Sorrows (Misty Reed Strand) - Solid Chest (4149)'),
(@OGUID + 13, @POOL + 4, 0, 'Swamp of Sorrows (Misty Valley) - Solid Chest (2857)'),
(@OGUID + 14, @POOL + 4, 0, 'Swamp of Sorrows (Misty Valley) - Solid Chest (2857)'),
(13978, @POOL + 5, 0, 'Swamp of Sorrows (Stagalbog Cave) - Solid Chest (4149)'),
(@OGUID + 15, @POOL + 5, 0, 'Swamp of Sorrows (Stagalbog Cave) - Solid Chest (4149)');
