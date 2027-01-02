-- Pool the chests of the Eastern Kingdoms, at most one chest per camp (Badlands excluded)
-- Camps and spawns ported from cMaNGOS classic-db, coordinates of the new spawns from cMaNGOS tbc-db or wotlk-db (height of 2162: classic-db)

-- Replaced pools
DELETE FROM `pool_template` WHERE `entry` IN (143, 11639, 11640, 11641, 11652, 11654, 11655, 11657);

-- Alterac Mountains
SET @OGUID := 9266;
SET @POOL := 11720;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2855, 2857, 105579) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 23;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2855, 0, 1, 1, 677.3720703125, -926.41241455078125, 171.8052825927734375, -0.73303824663162231, 0, 0, -0.358367919921875, 0.933580458164215087, 600, 100, 1), -- Alterac Mountains (Strahnbrad)
(@OGUID + 1, 2855, 0, 1, 1, 697.146728515625, -930.97442626953125, 171.8052825927734375, -1.81514191627502441, 0, 0, -0.7880105972290039, 0.615661680698394775, 600, 100, 1), -- Alterac Mountains (Strahnbrad)
(@OGUID + 2, 2855, 0, 1, 1, 689.11761474609375, -998.652587890625, 170.3624420166015625, 2.268925428390502929, 0, 0, 0.906307220458984375, 0.422619491815567016, 600, 100, 1), -- Alterac Mountains (Strahnbrad)
(@OGUID + 3, 2855, 0, 1, 1, 739.7926025390625, -972.2706298828125, 167.5871429443359375, 1.535889506340026855, 0, 0, 0.694658279418945312, 0.719339847564697265, 600, 100, 1), -- Alterac Mountains (Strahnbrad)
(@OGUID + 4, 2855, 0, 1, 1, 692.6484375, -981.781494140625, 165.5944976806640625, 3.43830275535583496, 0, 0, -0.98901557922363281, 0.147811368107795715, 600, 100, 1), -- Alterac Mountains (Strahnbrad)
(@OGUID + 5, 2855, 0, 1, 1, 647.08270263671875, -943.69097900390625, 166.407928466796875, 2.094393253326416015, 0, 0, 0.866024971008300781, 0.50000077486038208, 600, 100, 1), -- Alterac Mountains (Strahnbrad)
(@OGUID + 6, 2855, 0, 1, 1, 746.13958740234375, -938.87152099609375, 166.227996826171875, 4.572763919830322265, 0, 0, -0.75470924377441406, 0.656059443950653076, 600, 100, 1), -- Alterac Mountains (Strahnbrad)
(@OGUID + 7, 2855, 0, 1, 1, 752.1837158203125, -377.15863037109375, 141.79144287109375, 1.797689080238342285, 0, 0, 0.78260815143585205, 0.622514665126800537, 600, 100, 1), -- Alterac Mountains (Ruins of Alterac)
(@OGUID + 8, 2855, 0, 1, 1, 511.341583251953125, -333.54193115234375, 153.674468994140625, 0.925023794174194335, 0, 0, 0.446197509765625, 0.894934535026550292, 600, 100, 1), -- Alterac Mountains (Ruins of Alterac)
(@OGUID + 9, 2855, 0, 1, 1, 623.35211181640625, -295.8916015625, 152.886810302734375, 3.857182979583740234, 0, 0, -0.93667125701904296, 0.350209832191467285, 600, 100, 1), -- Alterac Mountains (Ruins of Alterac)
(@OGUID + 10, 2857, 0, 1, 1, 472.865142822265625, -227.96148681640625, 176.601898193359375, -2.61798930168151855, 0, 0, -0.96592521667480468, 0.258821308612823486, 600, 100, 1), -- Alterac Mountains (Ruins of Alterac)
(@OGUID + 11, 2857, 0, 1, 1, 457.387359619140625, -219.74859619140625, 152.521636962890625, 0.488691210746765136, 0, 0, 0.241921424865722656, 0.970295846462249755, 600, 100, 1), -- Alterac Mountains (Ruins of Alterac)
(@OGUID + 12, 2857, 0, 1, 1, 512.9522705078125, -213.590713500976562, 176.6027984619140625, 2.513273954391479492, 0, 0, 0.951056480407714843, 0.309017121791839599, 600, 100, 1), -- Alterac Mountains (Ruins of Alterac)
(@OGUID + 13, 2857, 0, 1, 1, 491.9482421875, -202.400985717773437, 167.73883056640625, 4.834563255310058593, 0, 0, -0.66261959075927734, 0.748956084251403808, 600, 100, 1), -- Alterac Mountains (Ruins of Alterac)
(@OGUID + 14, 2857, 0, 1, 1, 1108.173583984375, -719.5169677734375, 71.5193328857421875, 3.996806621551513671, 0, 0, -0.90996074676513671, 0.414694398641586303, 600, 100, 1), -- Alterac Mountains (The Uplands)
(@OGUID + 15, 2857, 0, 1, 1, 936.04229736328125, -850.61651611328125, 114.6486663818359375, 1.221729278564453125, 0, 0, 0.573575973510742187, 0.819152355194091796, 600, 100, 1), -- Alterac Mountains (The Uplands)
(@OGUID + 16, 2857, 0, 1, 1, 1218.2264404296875, -266.604827880859375, 34.65745925903320312, -1.13446295261383056, 0, 0, -0.53729915618896484, 0.843391716480255126, 600, 100, 1), -- Alterac Mountains (Dandred's Fold)
(@OGUID + 17, 2857, 0, 1, 1, 1115.3858642578125, -344.91748046875, 43.67309951782226562, 5.515241622924804687, 0, 0, -0.37460613250732421, 0.927184045314788818, 600, 100, 1), -- Alterac Mountains (Dandred's Fold)
(@OGUID + 18, 2857, 0, 1, 1, 1215.357421875, -326.467987060546875, 48.38275909423828125, 0.942476630210876464, 0, 0, 0.453989982604980468, 0.891006767749786376, 600, 100, 1), -- Alterac Mountains (Dandred's Fold)
(@OGUID + 19, 105579, 0, 1, 1, 443.8179931640625, 288.7686767578125, 42.48087310791015625, 5.724681377410888671, 0, 0, -0.27563667297363281, 0.961261868476867675, 600, 100, 1), -- Alterac Mountains (Dalaran)
(@OGUID + 20, 105579, 0, 1, 1, 96.92520141601562, 367.7590026855469, 43.922000885009766, 3.9793601036071777, 0, 0, -0.9135450124740601, 0.4067380130290985, 600, 100, 1), -- Alterac Mountains (Dalaran)
(@OGUID + 21, 105579, 0, 1, 1, 335.9540100097656, 185.7969970703125, 42.92729949951172, 4.694940090179443, 0, 0, -0.7132499814033508, 0.7009099721908569, 600, 100, 1), -- Alterac Mountains (Dalaran)
(@OGUID + 22, 105579, 0, 1, 1, 424.8280029296875, 221.7550048828125, 42.88800048828125, 0.6632230281829834, 0, 0, 0.32556700706481934, 0.945518970489502, 600, 100, 1), -- Alterac Mountains (Dalaran)
(@OGUID + 23, 105579, 0, 1, 1, 17.3519, 435.146, 43.7572, 6.14356, 0, 0, -0.0697556, 0.997564, 600, 100, 1); -- Alterac Mountains (Dalaran)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2855, 2857, 105579) AND `guid` IN (32213, 33181, 33193, 33200, 33206, 33207, 33208, 33304, 85779);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 4;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Alterac Mountains (Strahnbrad) - Chests'),
(@POOL + 1, 1, 'Alterac Mountains (Ruins of Alterac) - Chests'),
(@POOL + 2, 1, 'Alterac Mountains (The Uplands) - Chests'),
(@POOL + 3, 1, 'Alterac Mountains (Dandred''s Fold) - Chests'),
(@POOL + 4, 1, 'Alterac Mountains (Dalaran) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (32213, 33181, 33193, 33200, 33206, 33207, 33208, 33304, 85779) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 23;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(33206, @POOL + 0, 0, 'Alterac Mountains (Strahnbrad) - Solid Chest (2855)'),
(33207, @POOL + 0, 0, 'Alterac Mountains (Strahnbrad) - Solid Chest (2855)'),
(@OGUID + 0, @POOL + 0, 0, 'Alterac Mountains (Strahnbrad) - Solid Chest (2855)'),
(@OGUID + 1, @POOL + 0, 0, 'Alterac Mountains (Strahnbrad) - Solid Chest (2855)'),
(@OGUID + 2, @POOL + 0, 0, 'Alterac Mountains (Strahnbrad) - Solid Chest (2855)'),
(@OGUID + 3, @POOL + 0, 0, 'Alterac Mountains (Strahnbrad) - Solid Chest (2855)'),
(@OGUID + 4, @POOL + 0, 0, 'Alterac Mountains (Strahnbrad) - Solid Chest (2855)'),
(@OGUID + 5, @POOL + 0, 0, 'Alterac Mountains (Strahnbrad) - Solid Chest (2855)'),
(@OGUID + 6, @POOL + 0, 0, 'Alterac Mountains (Strahnbrad) - Solid Chest (2855)'),
(33304, @POOL + 1, 0, 'Alterac Mountains (Ruins of Alterac) - Solid Chest (2855)'),
(@OGUID + 7, @POOL + 1, 0, 'Alterac Mountains (Ruins of Alterac) - Solid Chest (2855)'),
(@OGUID + 8, @POOL + 1, 0, 'Alterac Mountains (Ruins of Alterac) - Solid Chest (2855)'),
(@OGUID + 9, @POOL + 1, 0, 'Alterac Mountains (Ruins of Alterac) - Solid Chest (2855)'),
(33200, @POOL + 1, 0, 'Alterac Mountains (Ruins of Alterac) - Solid Chest (2857)'),
(@OGUID + 10, @POOL + 1, 0, 'Alterac Mountains (Ruins of Alterac) - Solid Chest (2857)'),
(@OGUID + 11, @POOL + 1, 0, 'Alterac Mountains (Ruins of Alterac) - Solid Chest (2857)'),
(@OGUID + 12, @POOL + 1, 0, 'Alterac Mountains (Ruins of Alterac) - Solid Chest (2857)'),
(@OGUID + 13, @POOL + 1, 0, 'Alterac Mountains (Ruins of Alterac) - Solid Chest (2857)'),
(33193, @POOL + 2, 0, 'Alterac Mountains (The Uplands) - Solid Chest (2857)'),
(@OGUID + 14, @POOL + 2, 0, 'Alterac Mountains (The Uplands) - Solid Chest (2857)'),
(@OGUID + 15, @POOL + 2, 0, 'Alterac Mountains (The Uplands) - Solid Chest (2857)'),
(33208, @POOL + 3, 0, 'Alterac Mountains (Dandred''s Fold) - Solid Chest (2857)'),
(@OGUID + 16, @POOL + 3, 0, 'Alterac Mountains (Dandred''s Fold) - Solid Chest (2857)'),
(@OGUID + 17, @POOL + 3, 0, 'Alterac Mountains (Dandred''s Fold) - Solid Chest (2857)'),
(@OGUID + 18, @POOL + 3, 0, 'Alterac Mountains (Dandred''s Fold) - Solid Chest (2857)'),
(32213, @POOL + 4, 0, 'Alterac Mountains (Dalaran) - Tattered Chest (105579)'),
(33181, @POOL + 4, 0, 'Alterac Mountains (Dalaran) - Tattered Chest (105579)'),
(@OGUID + 19, @POOL + 4, 0, 'Alterac Mountains (Dalaran) - Tattered Chest (105579)'),
(85779, @POOL + 4, 0, 'Alterac Mountains (Dalaran) - Tattered Chest (105579)'),
(@OGUID + 20, @POOL + 4, 0, 'Alterac Mountains (Dalaran) - Tattered Chest (105579)'),
(@OGUID + 21, @POOL + 4, 0, 'Alterac Mountains (Dalaran) - Tattered Chest (105579)'),
(@OGUID + 22, @POOL + 4, 0, 'Alterac Mountains (Dalaran) - Tattered Chest (105579)'),
(@OGUID + 23, @POOL + 4, 0, 'Alterac Mountains (Dalaran) - Tattered Chest (105579)');

-- Arathi Highlands
SET @OGUID := 2660;
SET @POOL := 11725;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2855, 2857, 105578, 105579, 105581) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 28;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2855, 0, 1, 1, -1883.54931640625, -3068.63623046875, 57.88096237182617187, 4.345870018005371093, 0, 0, -0.82412624359130859, 0.566406130790710449, 600, 100, 1), -- Arathi Highlands (Witherbark Village)
(@OGUID + 1, 2855, 0, 1, 1, -1813.1492919921875, -3409.619873046875, 45.53078460693359375, 1.012289404869079589, 0, 0, 0.484808921813964843, 0.87462007999420166, 600, 100, 1), -- Arathi Highlands (Witherbark Village)
(@OGUID + 2, 2855, 0, 1, 1, -1762.34814453125, -3156.056884765625, 31.00006103515625, 0.087265998125076293, 0, 0, 0.043619155883789062, 0.999048233032226562, 600, 100, 1), -- Arathi Highlands (Witherbark Village)
(@OGUID + 3, 2855, 0, 1, 1, -2011.7977294921875, -3318.343994140625, 54.47972869873046875, 0.925023794174194335, 0, 0, 0.446197509765625, 0.894934535026550292, 600, 100, 1), -- Arathi Highlands (Witherbark Village)
(@OGUID + 4, 2855, 0, 1, 1, -1906.28, -3194.22, 56.5897, 5.74214, 0, 0, -0.267238, 0.963631, 600, 100, 1), -- Arathi Highlands (Witherbark Village)
(@OGUID + 5, 2855, 0, 1, 1, -793.024658203125, -2082.122802734375, 34.96959304809570312, 2.286378860473632812, 0, 0, 0.909960746765136718, 0.414694398641586303, 600, 100, 1), -- Arathi Highlands (Northfold Manor)
(@OGUID + 6, 2855, 0, 1, 1, -776.62945556640625, -2028.7681884765625, 34.1050262451171875, 1.064649581909179687, 0, 0, 0.507537841796875, 0.861629426479339599, 600, 100, 1), -- Arathi Highlands (Northfold Manor)
(@OGUID + 7, 2857, 0, 1, 1, -1712.672607421875, -1793.7135009765625, 101.7078704833984375, -2.42600250244140625, 0, 0, -0.93667125701904296, 0.350209832191467285, 600, 100, 1), -- Arathi Highlands (Stromgarde Keep)
(@OGUID + 8, 2857, 0, 1, 1, -1732.9603271484375, -1522.5133056640625, 55.13463211059570312, -1.95476889610290527, 0, 0, 0.829037606716156005, -0.55919283628463745, 600, 100, 1), -- Arathi Highlands (Stromgarde Keep)
(@OGUID + 9, 2857, 0, 1, 1, -1789.1014404296875, -1580.7601318359375, 52.856292724609375, 0.314158439636230468, 0, 0, 0.156434059143066406, 0.987688362598419189, 600, 100, 1), -- Arathi Highlands (Stromgarde Keep)
(@OGUID + 10, 2857, 0, 1, 1, -1677.6729736328125, -1769.3529052734375, 81.21492767333984375, -1.69296932220458984, 0, 0, -0.74895572662353515, 0.662620067596435546, 600, 100, 1), -- Arathi Highlands (Stromgarde Keep)
(@OGUID + 11, 2857, 0, 1, 1, -1690.8475341796875, -1662.1199951171875, 59.72335433959960937, 1.448621988296508789, 0, 0, 0.662619590759277343, 0.748956084251403808, 600, 100, 1), -- Arathi Highlands (Stromgarde Keep)
(@OGUID + 12, 2857, 0, 1, 1, -1641.209228515625, -1894.648681640625, 81.4397125244140625, 3.001946926116943359, 0, 0, 0.997563362121582031, 0.069766148924827575, 600, 100, 1), -- Arathi Highlands (Stromgarde Keep)
(@OGUID + 13, 105581, 0, 1, 1, -1509.780029296875, -1689.97998046875, 68.82170104980469, -1.3788100481033325, 0, 0, -0.6360780000686646, 0.7716249823570251, 600, 100, 1), -- Arathi Highlands (Stromgarde Keep)
(@OGUID + 14, 105581, 0, 1, 1, -1601.199951171875, -1644.989990234375, 68.10970306396484, 2.984499931335449, 0, 0, 0.9969170093536377, 0.07846640050411224, 600, 100, 1), -- Arathi Highlands (Stromgarde Keep)
(@OGUID + 15, 105581, 0, 1, 1, -1544.81005859375, -1751.47998046875, 68.16619873046875, 1.1170099973678589, 0, 0, 0.5299190282821655, 0.8480479717254639, 600, 100, 1), -- Arathi Highlands (Stromgarde Keep)
(@OGUID + 16, 2857, 0, 1, 1, -2169.96044921875, -1708.8658447265625, -46.6102256774902343, 1.186823248863220214, 0, 0, 0.559192657470703125, 0.829037725925445556, 600, 100, 1), -- Arathi Highlands (The Drowned Reef)
(@OGUID + 17, 2857, 0, 1, 1, -1950.47265625, -2803.634033203125, 80.76432037353515625, -2.44346022605895996, 0, 0, -0.93969249725341796, 0.34202045202255249, 600, 100, 1), -- Arathi Highlands (Boulderfist Hall)
(@OGUID + 18, 2857, 0, 1, 1, -1986.0797119140625, -2782.041015625, 81.525604248046875, 0.925023853778839111, 0, 0, 0.446197509765625, 0.894934535026550292, 600, 100, 1), -- Arathi Highlands (Boulderfist Hall)
(@OGUID + 19, 2857, 0, 1, 1, -2051.6953125, -2796.65966796875, 72.4766082763671875, 5.201082706451416015, 0, 0, -0.51503753662109375, 0.857167601585388183, 600, 100, 1), -- Arathi Highlands (Boulderfist Hall)
(@OGUID + 20, 2857, 0, 1, 1, -2092.362548828125, -2817.314697265625, 81.431640625, 0.174532115459442138, 0, 0, 0.087155342102050781, 0.996194720268249511, 600, 100, 1), -- Arathi Highlands (Boulderfist Hall)
(@OGUID + 21, 2857, 0, 1, 1, -934.74102783203125, -3846.9150390625, 147.7294921875, -0.34906521439552307, 0, 0, -0.17364788055419921, 0.984807789325714111, 600, 100, 1), -- Arathi Highlands (Drywhisker Gorge)
(@OGUID + 22, 2857, 0, 1, 1, -862.4578857421875, -3948.796142578125, 152.3443145751953125, -0.01745246164500713, 0, 0, -0.00872611999511718, 0.999961912631988525, 600, 100, 1), -- Arathi Highlands (Drywhisker Gorge)
(@OGUID + 23, 2857, 0, 1, 1, -825.55908203125, -3887.585205078125, 147.767730712890625, 5.515241622924804687, 0, 0, -0.37460613250732421, 0.927184045314788818, 600, 100, 1), -- Arathi Highlands (Drywhisker Gorge)
(@OGUID + 24, 105578, 0, 1, 1, -1542.4310302734375, -3033.217529296875, 12.98035240173339843, 6.230826377868652343, 0, 0, -0.02617645263671875, 0.999657332897186279, 600, 100, 1), -- Arathi Highlands (Go'Shek Farm)
(@OGUID + 25, 105578, 0, 1, 1, -1466.3040771484375, -3081.70263671875, 13.29387760162353515, 2.897245407104492187, 0, 0, 0.99254608154296875, 0.121869951486587524, 600, 100, 1), -- Arathi Highlands (Go'Shek Farm)
(@OGUID + 26, 105579, 0, 1, 1, -1007.02392578125, -2896.228271484375, 62.81363296508789062, -2.89724540710449218, 0, 0, -0.99254608154296875, 0.121869951486587524, 600, 100, 1), -- Arathi Highlands (Dabyrie's Farmstead)
(@OGUID + 27, 105579, 0, 1, 1, -1106.33984375, -2921.204345703125, 42.19701385498046875, 4.660029888153076171, 0, 0, -0.72537422180175781, 0.688354730606079101, 600, 100, 1), -- Arathi Highlands (Dabyrie's Farmstead)
(@OGUID + 28, 105579, 0, 1, 1, -1047.5953369140625, -2811.9775390625, 42.19701766967773437, 3.857182979583740234, 0, 0, -0.93667125701904296, 0.350209832191467285, 600, 100, 1); -- Arathi Highlands (Dabyrie's Farmstead)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2855, 2857, 105578, 105579, 105581) AND `guid` IN (16648, 16787, 16789, 16794, 16946, 16947, 16949, 16950, 16977, 16978, 16992, 85710, 85893, 87385, 100067, 100068, 100070);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 7;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Arathi Highlands (Witherbark Village) - Chests'),
(@POOL + 1, 1, 'Arathi Highlands (Northfold Manor) - Chests'),
(@POOL + 2, 1, 'Arathi Highlands (Stromgarde Keep) - Chests'),
(@POOL + 3, 1, 'Arathi Highlands (The Drowned Reef) - Chests'),
(@POOL + 4, 1, 'Arathi Highlands (Boulderfist Hall) - Chests'),
(@POOL + 5, 1, 'Arathi Highlands (Drywhisker Gorge) - Chests'),
(@POOL + 6, 1, 'Arathi Highlands (Go''Shek Farm) - Chests'),
(@POOL + 7, 1, 'Arathi Highlands (Dabyrie''s Farmstead) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (16648, 16787, 16789, 16794, 16946, 16947, 16949, 16950, 16977, 16978, 16992, 85710, 85893, 87385, 100067, 100068, 100070) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 28;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(16648, @POOL + 0, 0, 'Arathi Highlands (Witherbark Village) - Solid Chest (2855)'),
(16950, @POOL + 0, 0, 'Arathi Highlands (Witherbark Village) - Solid Chest (2855)'),
(100067, @POOL + 0, 0, 'Arathi Highlands (Witherbark Village) - Solid Chest (2855)'),
(@OGUID + 0, @POOL + 0, 0, 'Arathi Highlands (Witherbark Village) - Solid Chest (2855)'),
(@OGUID + 1, @POOL + 0, 0, 'Arathi Highlands (Witherbark Village) - Solid Chest (2855)'),
(@OGUID + 2, @POOL + 0, 0, 'Arathi Highlands (Witherbark Village) - Solid Chest (2855)'),
(@OGUID + 3, @POOL + 0, 0, 'Arathi Highlands (Witherbark Village) - Solid Chest (2855)'),
(@OGUID + 4, @POOL + 0, 0, 'Arathi Highlands (Witherbark Village) - Solid Chest (2855)'),
(16946, @POOL + 1, 0, 'Arathi Highlands (Northfold Manor) - Solid Chest (2855)'),
(100068, @POOL + 1, 0, 'Arathi Highlands (Northfold Manor) - Solid Chest (2855)'),
(@OGUID + 5, @POOL + 1, 0, 'Arathi Highlands (Northfold Manor) - Solid Chest (2855)'),
(@OGUID + 6, @POOL + 1, 0, 'Arathi Highlands (Northfold Manor) - Solid Chest (2855)'),
(16789, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Solid Chest (2857)'),
(16978, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Solid Chest (2857)'),
(@OGUID + 7, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Solid Chest (2857)'),
(@OGUID + 8, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Solid Chest (2857)'),
(100070, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Solid Chest (2857)'),
(@OGUID + 9, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Solid Chest (2857)'),
(@OGUID + 10, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Solid Chest (2857)'),
(@OGUID + 11, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Solid Chest (2857)'),
(@OGUID + 12, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Solid Chest (2857)'),
(16992, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Tattered Chest (105581)'),
(@OGUID + 13, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Tattered Chest (105581)'),
(@OGUID + 14, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Tattered Chest (105581)'),
(@OGUID + 15, @POOL + 2, 0, 'Arathi Highlands (Stromgarde Keep) - Tattered Chest (105581)'),
(85710, @POOL + 3, 0, 'Arathi Highlands (The Drowned Reef) - Solid Chest (2857)'),
(16794, @POOL + 3, 0, 'Arathi Highlands (The Drowned Reef) - Solid Chest (2857)'),
(87385, @POOL + 3, 0, 'Arathi Highlands (The Drowned Reef) - Solid Chest (2857)'),
(@OGUID + 16, @POOL + 3, 0, 'Arathi Highlands (The Drowned Reef) - Solid Chest (2857)'),
(16949, @POOL + 4, 0, 'Arathi Highlands (Boulderfist Hall) - Solid Chest (2857)'),
(@OGUID + 17, @POOL + 4, 0, 'Arathi Highlands (Boulderfist Hall) - Solid Chest (2857)'),
(@OGUID + 18, @POOL + 4, 0, 'Arathi Highlands (Boulderfist Hall) - Solid Chest (2857)'),
(@OGUID + 19, @POOL + 4, 0, 'Arathi Highlands (Boulderfist Hall) - Solid Chest (2857)'),
(@OGUID + 20, @POOL + 4, 0, 'Arathi Highlands (Boulderfist Hall) - Solid Chest (2857)'),
(16977, @POOL + 5, 0, 'Arathi Highlands (Drywhisker Gorge) - Solid Chest (2857)'),
(@OGUID + 21, @POOL + 5, 0, 'Arathi Highlands (Drywhisker Gorge) - Solid Chest (2857)'),
(@OGUID + 22, @POOL + 5, 0, 'Arathi Highlands (Drywhisker Gorge) - Solid Chest (2857)'),
(@OGUID + 23, @POOL + 5, 0, 'Arathi Highlands (Drywhisker Gorge) - Solid Chest (2857)'),
(16947, @POOL + 6, 0, 'Arathi Highlands (Go''Shek Farm) - Tattered Chest (105578)'),
(85893, @POOL + 6, 0, 'Arathi Highlands (Go''Shek Farm) - Tattered Chest (105578)'),
(@OGUID + 24, @POOL + 6, 0, 'Arathi Highlands (Go''Shek Farm) - Tattered Chest (105578)'),
(@OGUID + 25, @POOL + 6, 0, 'Arathi Highlands (Go''Shek Farm) - Tattered Chest (105578)'),
(16787, @POOL + 7, 0, 'Arathi Highlands (Dabyrie''s Farmstead) - Tattered Chest (105579)'),
(@OGUID + 26, @POOL + 7, 0, 'Arathi Highlands (Dabyrie''s Farmstead) - Tattered Chest (105579)'),
(@OGUID + 27, @POOL + 7, 0, 'Arathi Highlands (Dabyrie''s Farmstead) - Tattered Chest (105579)'),
(@OGUID + 28, @POOL + 7, 0, 'Arathi Highlands (Dabyrie''s Farmstead) - Tattered Chest (105579)');

-- Blasted Lands
SET @OGUID := 630;
SET @POOL := 11733;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (153451) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 3;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 153451, 0, 1, 1, -10834.8203125, -2728.31884765625, 7.77757883071899414, 2.094393253326416015, 0, 0, 0.866024971008300781, 0.50000077486038208, 600, 100, 1), -- Blasted Lands (Dreadmaul Hold)
(@OGUID + 1, 153451, 0, 1, 1, -10858.3115234375, -2645.97314453125, 8.745295524597167968, 4.1538848876953125, 0, 0, -0.8746194839477539, 0.484810054302215576, 600, 100, 1), -- Blasted Lands (Dreadmaul Hold)
(@OGUID + 2, 153451, 0, 1, 1, -11227.92578125, -3480.418212890625, 8.411176681518554687, 5.393068790435791015, 0, 0, -0.43051052093505859, 0.902585566043853759, 600, 100, 1), -- Blasted Lands (Serpent's Coil)
(@OGUID + 3, 153451, 0, 1, 1, -11331.94140625, -3332.497314453125, 8.617773056030273437, 2.548179388046264648, 0, 0, 0.956304550170898437, 0.292372345924377441, 600, 100, 1); -- Blasted Lands (Serpent's Coil)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (153451) AND `guid` IN (32134, 42439);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 1;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Blasted Lands (Dreadmaul Hold) - Chests'),
(@POOL + 1, 1, 'Blasted Lands (Serpent''s Coil) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (32134, 42439) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 3;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(@OGUID + 0, @POOL + 0, 0, 'Blasted Lands (Dreadmaul Hold) - Solid Chest (153451)'),
(@OGUID + 1, @POOL + 0, 0, 'Blasted Lands (Dreadmaul Hold) - Solid Chest (153451)'),
(42439, @POOL + 0, 0, 'Blasted Lands (Dreadmaul Hold) - Solid Chest (153451)'),
(@OGUID + 2, @POOL + 1, 0, 'Blasted Lands (Serpent''s Coil) - Solid Chest (153451)'),
(@OGUID + 3, @POOL + 1, 0, 'Blasted Lands (Serpent''s Coil) - Solid Chest (153451)'),
(32134, @POOL + 1, 0, 'Blasted Lands (Serpent''s Coil) - Solid Chest (153451)');

-- Burning Steppes
SET @OGUID := 1253;
SET @POOL := 11735;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (153453) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 9;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 153453, 0, 1, 1, -8225.1748046875, -1954.8004150390625, 142.5685577392578125, 0.645771682262420654, 0, 0, 0.317304611206054687, 0.948323667049407958, 600, 100, 1), -- Burning Steppes
(@OGUID + 1, 153453, 0, 1, 1, -8092.34375, -1403.265380859375, 130.9262542724609375, -1.86750221252441406, 0, 0, -0.80385684967041015, 0.594822824001312255, 600, 100, 1), -- Burning Steppes
(@OGUID + 2, 153453, 0, 1, 1, -7956.80224609375, -904.64825439453125, 131.5537872314453125, 0.383971005678176879, 0, 0, 0.190808296203613281, 0.981627285480499267, 600, 100, 1), -- Burning Steppes
(@OGUID + 3, 153453, 0, 1, 1, -7763.619140625, -1524.225830078125, 131.9315948486328125, 0.401424884796142578, 0, 0, 0.199367523193359375, 0.979924798011779785, 600, 100, 1), -- Burning Steppes (Blackrock Stronghold)
(@OGUID + 4, 153453, 0, 1, 1, -7932.05810546875, -2693.9072265625, 146.3666534423828125, 3.106652259826660156, 0, 0, 0.999847412109375, 0.017469281330704689, 600, 100, 1), -- Burning Steppes (Dreadmaul Rock)
(@OGUID + 5, 153453, 0, 1, 1, -7971.751953125, -1322.2628173828125, 132.9527740478515625, 4.223697185516357421, 0, 0, -0.85716724395751953, 0.515038192272186279, 600, 100, 1), -- Burning Steppes (Blackrock Mountain)
(@OGUID + 6, 153453, 0, 1, 1, -8080.28369140625, -1891.255615234375, 147.8633575439453125, -1.53588950634002685, 0, 0, -0.69465827941894531, 0.719339847564697265, 600, 100, 1), -- Burning Steppes (The Pillar of Ash)
(@OGUID + 7, 153453, 0, 1, 1, -7769.9072265625, -2852.649169921875, 133.438995361328125, -0.20943944156169891, 0, 0, -0.10452842712402343, 0.994521915912628173, 600, 100, 1), -- Burning Steppes (Terror Wing Path)
(@OGUID + 8, 153453, 0, 1, 1, -8073.49072265625, -2968.618408203125, 134.2509307861328125, 4.014260292053222656, 0, 0, -0.90630722045898437, 0.422619491815567016, 600, 100, 1), -- Burning Steppes (Terror Wing Path)
(@OGUID + 9, 153453, 0, 1, 1, -7550.2802734375, -2740.630615234375, 136.64666748046875, 3.211419343948364257, 0, 0, -0.9993906021118164, 0.034906134009361267, 600, 100, 1); -- Burning Steppes (Terror Wing Path)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (153453) AND `guid` IN (6827, 6835, 6837, 6868, 6871, 85790, 85794, 85897, 85898);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 5;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Burning Steppes - Chests'),
(@POOL + 1, 1, 'Burning Steppes (Blackrock Stronghold) - Chests'),
(@POOL + 2, 1, 'Burning Steppes (Dreadmaul Rock) - Chests'),
(@POOL + 3, 1, 'Burning Steppes (Blackrock Mountain) - Chests'),
(@POOL + 4, 1, 'Burning Steppes (The Pillar of Ash) - Chests'),
(@POOL + 5, 1, 'Burning Steppes (Terror Wing Path) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (6827, 6835, 6837, 6868, 6871, 85790, 85794, 85897, 85898) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 9;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(6835, @POOL + 0, 0, 'Burning Steppes - Solid Chest (153453)'),
(6868, @POOL + 0, 0, 'Burning Steppes - Solid Chest (153453)'),
(6871, @POOL + 0, 0, 'Burning Steppes - Solid Chest (153453)'),
(85898, @POOL + 0, 0, 'Burning Steppes - Solid Chest (153453)'),
(@OGUID + 0, @POOL + 0, 0, 'Burning Steppes - Solid Chest (153453)'),
(@OGUID + 1, @POOL + 0, 0, 'Burning Steppes - Solid Chest (153453)'),
(@OGUID + 2, @POOL + 0, 0, 'Burning Steppes - Solid Chest (153453)'),
(6827, @POOL + 1, 0, 'Burning Steppes (Blackrock Stronghold) - Solid Chest (153453)'),
(85897, @POOL + 1, 0, 'Burning Steppes (Blackrock Stronghold) - Solid Chest (153453)'),
(@OGUID + 3, @POOL + 1, 0, 'Burning Steppes (Blackrock Stronghold) - Solid Chest (153453)'),
(6837, @POOL + 2, 0, 'Burning Steppes (Dreadmaul Rock) - Solid Chest (153453)'),
(@OGUID + 4, @POOL + 2, 0, 'Burning Steppes (Dreadmaul Rock) - Solid Chest (153453)'),
(85790, @POOL + 2, 0, 'Burning Steppes (Dreadmaul Rock) - Solid Chest (153453)'),
(@OGUID + 5, @POOL + 3, 0, 'Burning Steppes (Blackrock Mountain) - Solid Chest (153453)'),
(@OGUID + 6, @POOL + 4, 0, 'Burning Steppes (The Pillar of Ash) - Solid Chest (153453)'),
(85794, @POOL + 4, 0, 'Burning Steppes (The Pillar of Ash) - Solid Chest (153453)'),
(@OGUID + 7, @POOL + 5, 0, 'Burning Steppes (Terror Wing Path) - Solid Chest (153453)'),
(@OGUID + 8, @POOL + 5, 0, 'Burning Steppes (Terror Wing Path) - Solid Chest (153453)'),
(@OGUID + 9, @POOL + 5, 0, 'Burning Steppes (Terror Wing Path) - Solid Chest (153453)');

-- Dun Morogh
SET @OGUID := 9387;
SET @POOL := 11741;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2843, 106318) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 23;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2843, 0, 1, 1, -6538.18017578125, 359.6700134277344, 371.1340026855469, 5.341800212860107, 0, 0, 0.4535050094127655, -0.8912540078163147, 600, 100, 1), -- Dun Morogh (Coldridge Valley Cave)
(@OGUID + 1, 2843, 0, 1, 1, -6541.68994140625, 362.1990051269531, 384.4639892578125, 1.2385200262069702, 0, 0, 0.5804340243339539, 0.8143069744110107, 600, 100, 1), -- Dun Morogh (Coldridge Valley Cave)
(@OGUID + 2, 2843, 0, 1, 1, -6516.5498046875, 288.02398681640625, 372.0610046386719, 0.760217010974884, 0, 0, 0.37102100253105164, 0.9286239743232727, 600, 100, 1), -- Dun Morogh (Coldridge Valley Cave)
(@OGUID + 3, 2843, 0, 1, 1, -6550.423828125, 351.92535400390625, 392.339447021484375, 2.356194972991943359, 0, 0, 0.923879623413085937, 0.382683247327804565, 600, 100, 1), -- Dun Morogh (Coldridge Valley Cave)
(@OGUID + 4, 2843, 0, 1, 1, -6524.90380859375, 336.04595947265625, 372.73602294921875, 6.195919513702392578, 0, 0, -0.04361915588378906, 0.999048233032226562, 600, 100, 1), -- Dun Morogh (Coldridge Valley Cave)
(@OGUID + 5, 2843, 0, 1, 1, -6396.81005859375, 784.3590087890625, 386.21600341796875, 5.192880153656006, 0, 0, 0.518546998500824, -0.8550490140914917, 600, 100, 1), -- Dun Morogh (Coldridge Valley)
(@OGUID + 6, 2843, 0, 1, 1, -6520.52001953125, 688.0750122070312, 387.61199951171875, 6.2124199867248535, 0, 0, 0.035374801605939865, -0.9993739724159241, 600, 100, 1), -- Dun Morogh (Coldridge Valley)
(@OGUID + 7, 2843, 0, 1, 1, -6493.89990234375, 502.3139953613281, 387.2460021972656, 0.9777370095252991, 0, 0, 0.4696269929409027, 0.8828650116920471, 600, 100, 1), -- Dun Morogh (Coldridge Valley)
(@OGUID + 8, 2843, 0, 1, 1, -6394.58447265625, 772.35076904296875, 386.2127685546875, 5.078907966613769531, 0, 0, -0.56640625, 0.824126183986663818, 600, 100, 1), -- Dun Morogh (Coldridge Valley)
(@OGUID + 9, 106318, 0, 1, 1, -5658.513671875, 657.26531982421875, 383.4482421875, 2.635444164276123046, 0, 0, 0.96814727783203125, 0.250381410121917724, 600, 100, 1), -- Dun Morogh (Frostmane Hold)
(@OGUID + 10, 106318, 0, 1, 1, -5581.7119140625, 731.79241943359375, 391.769195556640625, 2.897245407104492187, 0, 0, 0.99254608154296875, 0.121869951486587524, 600, 100, 1), -- Dun Morogh (Frostmane Hold)
(@OGUID + 11, 106318, 0, 1, 1, -5552.3349609375, 127.4089736938476562, 452.5394287109375, 6.12610626220703125, 0, 0, -0.07845878601074218, 0.996917366981506347, 600, 100, 1), -- Dun Morogh (Chill Breeze Valley)
(@OGUID + 12, 106318, 0, 1, 1, -5825.66162109375, -1594.9251708984375, 361.824310302734375, -3.10665369033813476, 0, 0, -0.999847412109375, 0.017469281330704689, 600, 100, 1), -- Dun Morogh (Gol'Bolar Quarry)
(@OGUID + 13, 106318, 0, 1, 1, -5867.875, -1521.5382080078125, 379.034820556640625, -1.9547656774520874, 0, 0, -0.82903671264648437, 0.559194147586822509, 600, 100, 1), -- Dun Morogh (Gol'Bolar Quarry)
(@OGUID + 14, 106318, 0, 1, 1, -5786.93017578125, -1941.0736083984375, 402.296783447265625, -1.53588950634002685, 0, 0, -0.69465827941894531, 0.719339847564697265, 600, 100, 1), -- Dun Morogh (Helm's Bed Lake)
(@OGUID + 15, 106318, 0, 1, 1, -5906.34033203125, -1873.7257080078125, 404.950439453125, 5.916667938232421875, 0, 0, -0.18223476409912109, 0.98325502872467041, 600, 100, 1), -- Dun Morogh (Ironband's Compound)
(@OGUID + 16, 106318, 0, 1, 1, -5299.7451171875, -105.226783752441406, 403.3951416015625, 1.623155713081359863, 0, 0, 0.725374221801757812, 0.688354730606079101, 600, 100, 1), -- Dun Morogh (Iceflow Lake)
(@OGUID + 17, 106318, 0, 1, 1, -5454.0654296875, -170.441360473632812, 349.799285888671875, 2.356194972991943359, 0, 0, 0.923879623413085937, 0.382683247327804565, 600, 100, 1), -- Dun Morogh (The Grizzled Den)
(@OGUID + 18, 106318, 0, 1, 1, -5423.45361328125, -307.8590087890625, 358.593780517578125, 1.658061861991882324, 0, 0, 0.737277030944824218, 0.67559051513671875, 600, 100, 1), -- Dun Morogh (The Grizzled Den)
(@OGUID + 19, 106318, 0, 1, 1, -5533.525390625, -1703.4390869140625, 342.486541748046875, -2.04203534126281738, 0, 0, 0.852640211582183837, -0.52249848842620849, 600, 100, 1), -- Dun Morogh (Gol'Bolar Quarry Mine)
(@OGUID + 20, 106318, 0, 1, 1, -5632.2060546875, -1793.3677978515625, 358.769439697265625, 1.308995485305786132, 0, 0, 0.608760833740234375, 0.793353796005249023, 600, 100, 1), -- Dun Morogh (Gol'Bolar Quarry Mine)
(@OGUID + 21, 106318, 0, 1, 1, -5576.89306640625, -1727.1343994140625, 353.110504150390625, 1.378809213638305664, 0, 0, 0.636077880859375, 0.771624863147735595, 600, 100, 1), -- Dun Morogh (Gol'Bolar Quarry Mine)
(@OGUID + 22, 106318, 0, 1, 1, -5055.85009765625, -264.971588134765625, 442.078887939453125, -2.23401761054992675, 0, 0, -0.89879322052001953, 0.438372820615768432, 600, 100, 1), -- Dun Morogh (Shimmer Ridge)
(@OGUID + 23, 106318, 0, 1, 1, -5335.97021484375, -238.182785034179687, 440.33062744140625, 1.640606880187988281, 0, 0, 0.731352806091308593, 0.6819993257522583, 600, 100, 1); -- Dun Morogh (Shimmer Ridge)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2843, 106318) AND `guid` IN (1397, 1454, 9477, 9932, 9940, 10048, 10850, 10856, 10870, 10891, 29334, 29343, 29633, 29638, 32370, 85764, 85766, 85816, 85817);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 11;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Dun Morogh (Coldridge Valley Cave) - Chests'),
(@POOL + 1, 1, 'Dun Morogh (Coldridge Valley) - Chests'),
(@POOL + 2, 1, 'Dun Morogh (Gnomeregan) - Chests'),
(@POOL + 3, 1, 'Dun Morogh (Frostmane Hold) - Chests'),
(@POOL + 4, 1, 'Dun Morogh (Chill Breeze Valley) - Chests'),
(@POOL + 5, 1, 'Dun Morogh (Gol''Bolar Quarry) - Chests'),
(@POOL + 6, 1, 'Dun Morogh (Helm''s Bed Lake) - Chests'),
(@POOL + 7, 1, 'Dun Morogh (Ironband''s Compound) - Chests'),
(@POOL + 8, 1, 'Dun Morogh (Iceflow Lake) - Chests'),
(@POOL + 9, 1, 'Dun Morogh (The Grizzled Den) - Chests'),
(@POOL + 10, 1, 'Dun Morogh (Gol''Bolar Quarry Mine) - Chests'),
(@POOL + 11, 1, 'Dun Morogh (Shimmer Ridge) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (1397, 1454, 9477, 9932, 9940, 10048, 10850, 10856, 10870, 10891, 29334, 29343, 29633, 29638, 32370, 85764, 85766, 85816, 85817) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 23;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(85817, @POOL + 0, 0, 'Dun Morogh (Coldridge Valley Cave) - Battered Chest (2843)'),
(@OGUID + 0, @POOL + 0, 0, 'Dun Morogh (Coldridge Valley Cave) - Battered Chest (2843)'),
(@OGUID + 1, @POOL + 0, 0, 'Dun Morogh (Coldridge Valley Cave) - Battered Chest (2843)'),
(@OGUID + 2, @POOL + 0, 0, 'Dun Morogh (Coldridge Valley Cave) - Battered Chest (2843)'),
(1454, @POOL + 0, 0, 'Dun Morogh (Coldridge Valley Cave) - Battered Chest (2843)'),
(@OGUID + 3, @POOL + 0, 0, 'Dun Morogh (Coldridge Valley Cave) - Battered Chest (2843)'),
(@OGUID + 4, @POOL + 0, 0, 'Dun Morogh (Coldridge Valley Cave) - Battered Chest (2843)'),
(85816, @POOL + 1, 0, 'Dun Morogh (Coldridge Valley) - Battered Chest (2843)'),
(@OGUID + 5, @POOL + 1, 0, 'Dun Morogh (Coldridge Valley) - Battered Chest (2843)'),
(@OGUID + 6, @POOL + 1, 0, 'Dun Morogh (Coldridge Valley) - Battered Chest (2843)'),
(@OGUID + 7, @POOL + 1, 0, 'Dun Morogh (Coldridge Valley) - Battered Chest (2843)'),
(1397, @POOL + 1, 0, 'Dun Morogh (Coldridge Valley) - Battered Chest (2843)'),
(@OGUID + 8, @POOL + 1, 0, 'Dun Morogh (Coldridge Valley) - Battered Chest (2843)'),
(9477, @POOL + 2, 0, 'Dun Morogh (Gnomeregan) - Battered Chest (106318)'),
(32370, @POOL + 2, 0, 'Dun Morogh (Gnomeregan) - Battered Chest (106318)'),
(9932, @POOL + 3, 0, 'Dun Morogh (Frostmane Hold) - Battered Chest (106318)'),
(9940, @POOL + 3, 0, 'Dun Morogh (Frostmane Hold) - Battered Chest (106318)'),
(@OGUID + 9, @POOL + 3, 0, 'Dun Morogh (Frostmane Hold) - Battered Chest (106318)'),
(@OGUID + 10, @POOL + 3, 0, 'Dun Morogh (Frostmane Hold) - Battered Chest (106318)'),
(@OGUID + 11, @POOL + 4, 0, 'Dun Morogh (Chill Breeze Valley) - Battered Chest (106318)'),
(10850, @POOL + 5, 0, 'Dun Morogh (Gol''Bolar Quarry) - Battered Chest (106318)'),
(@OGUID + 12, @POOL + 5, 0, 'Dun Morogh (Gol''Bolar Quarry) - Battered Chest (106318)'),
(@OGUID + 13, @POOL + 5, 0, 'Dun Morogh (Gol''Bolar Quarry) - Battered Chest (106318)'),
(10870, @POOL + 6, 0, 'Dun Morogh (Helm''s Bed Lake) - Battered Chest (106318)'),
(@OGUID + 14, @POOL + 6, 0, 'Dun Morogh (Helm''s Bed Lake) - Battered Chest (106318)'),
(85766, @POOL + 6, 0, 'Dun Morogh (Helm''s Bed Lake) - Battered Chest (106318)'),
(10891, @POOL + 7, 0, 'Dun Morogh (Ironband''s Compound) - Battered Chest (106318)'),
(@OGUID + 15, @POOL + 7, 0, 'Dun Morogh (Ironband''s Compound) - Battered Chest (106318)'),
(29638, @POOL + 8, 0, 'Dun Morogh (Iceflow Lake) - Battered Chest (106318)'),
(@OGUID + 16, @POOL + 8, 0, 'Dun Morogh (Iceflow Lake) - Battered Chest (106318)'),
(10048, @POOL + 9, 0, 'Dun Morogh (The Grizzled Den) - Battered Chest (106318)'),
(29334, @POOL + 9, 0, 'Dun Morogh (The Grizzled Den) - Battered Chest (106318)'),
(29633, @POOL + 9, 0, 'Dun Morogh (The Grizzled Den) - Battered Chest (106318)'),
(@OGUID + 17, @POOL + 9, 0, 'Dun Morogh (The Grizzled Den) - Battered Chest (106318)'),
(@OGUID + 18, @POOL + 9, 0, 'Dun Morogh (The Grizzled Den) - Battered Chest (106318)'),
(10856, @POOL + 10, 0, 'Dun Morogh (Gol''Bolar Quarry Mine) - Battered Chest (106318)'),
(29343, @POOL + 10, 0, 'Dun Morogh (Gol''Bolar Quarry Mine) - Battered Chest (106318)'),
(@OGUID + 19, @POOL + 10, 0, 'Dun Morogh (Gol''Bolar Quarry Mine) - Battered Chest (106318)'),
(@OGUID + 20, @POOL + 10, 0, 'Dun Morogh (Gol''Bolar Quarry Mine) - Battered Chest (106318)'),
(85764, @POOL + 10, 0, 'Dun Morogh (Gol''Bolar Quarry Mine) - Battered Chest (106318)'),
(@OGUID + 21, @POOL + 10, 0, 'Dun Morogh (Gol''Bolar Quarry Mine) - Battered Chest (106318)'),
(@OGUID + 22, @POOL + 11, 0, 'Dun Morogh (Shimmer Ridge) - Battered Chest (106318)'),
(@OGUID + 23, @POOL + 11, 0, 'Dun Morogh (Shimmer Ridge) - Battered Chest (106318)');

-- Duskwood
SET @OGUID := 2776;
SET @POOL := 11753;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2850, 2852) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 18;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2850, 0, 1, 1, -11014.0078125, 179.9828033447265625, 28.79092788696289062, 1.169368624687194824, 0, 0, 0.551936149597167968, 0.833886384963989257, 600, 100, 1), -- Duskwood (Addle's Stead)
(@OGUID + 1, 2850, 0, 1, 1, -10784.552734375, -586.091796875, 37.92493820190429687, -1.85004889965057373, 0, 0, 0.798635482788085937, -0.6018151044845581, 600, 100, 1), -- Duskwood
(@OGUID + 2, 2852, 0, 1, 1, -11012.33203125, -1101.5244140625, 41.871795654296875, 0.122172988951206207, 0, 0, 0.061048507690429687, 0.998134791851043701, 600, 100, 1), -- Duskwood
(@OGUID + 3, 2852, 0, 1, 1, -11013.8564453125, -1141.2735595703125, 39.86187362670898437, -2.28637886047363281, 0, 0, -0.90996074676513671, 0.414694398641586303, 600, 100, 1), -- Duskwood
(@OGUID + 4, 2852, 0, 1, 1, -10270.1689453125, -727.603515625, 46.28966140747070312, 0.401424884796142578, 0, 0, 0.199367523193359375, 0.979924798011779785, 600, 100, 1), -- Duskwood (Brightwood Grove)
(@OGUID + 5, 2852, 0, 1, 1, -11089.2490234375, -951.572265625, 65.3282928466796875, -2.53072285652160644, 0, 0, -0.95371627807617187, 0.300707906484603881, 600, 100, 1), -- Duskwood (The Rotting Orchard)
(@OGUID + 6, 2852, 0, 1, 1, -11030.6298828125, -901.2008056640625, 63.9517974853515625, -2.23401761054992675, 0, 0, -0.89879322052001953, 0.438372820615768432, 600, 100, 1), -- Duskwood (The Rotting Orchard)
(@OGUID + 7, 2852, 0, 1, 1, -10962.025390625, -945.14508056640625, 71.19248199462890625, 2.268925428390502929, 0, 0, 0.906307220458984375, 0.422619491815567016, 600, 100, 1), -- Duskwood (The Rotting Orchard)
(@OGUID + 8, 2852, 0, 1, 1, -11220.2177734375, -153.5087890625, 7.287587165832519531, -2.4085543155670166, 0, 0, -0.93358039855957031, 0.358368009328842163, 600, 100, 1), -- Duskwood (Vul'Gol Ogre Mound)
(@OGUID + 9, 2852, 0, 1, 1, -11116.9287109375, -172.41455078125, 16.40727615356445312, -2.89724540710449218, 0, 0, -0.99254608154296875, 0.121869951486587524, 600, 100, 1), -- Duskwood (Vul'Gol Ogre Mound)
(@OGUID + 10, 2852, 0, 1, 1, -11082.6591796875, -97.273712158203125, 16.95021438598632812, -0.43633157014846801, 0, 0, -0.21643924713134765, 0.976296067237854003, 600, 100, 1), -- Duskwood (Vul'Gol Ogre Mound)
(@OGUID + 11, 2852, 0, 1, 1, -11159.8173828125, -193.828399658203125, 13.36734962463378906, -0.57595729827880859, 0, 0, -0.28401470184326171, 0.958819925785064697, 600, 100, 1), -- Duskwood (Vul'Gol Ogre Mound)
(@OGUID + 12, 2852, 0, 1, 1, -11178.03125, -110.115829467773437, 7.677824020385742187, -3.12412333488464355, 0, 0, -0.99996185302734375, 0.008734640665352344, 600, 100, 1), -- Duskwood (Vul'Gol Ogre Mound)
(@OGUID + 13, 2852, 0, 1, 1, -11165.57421875, -163.1962890625, 9.353848457336425781, 1.413715124130249023, 0, 0, 0.649447441101074218, 0.760406434535980224, 600, 100, 1), -- Duskwood (Vul'Gol Ogre Mound)
(@OGUID + 14, 2850, 0, 1, 1, -10222.728515625, -49.3106575012207031, 31.857818603515625, -0.76794385910034179, 0, 0, -0.37460613250732421, 0.927184045314788818, 600, 100, 1), -- Duskwood (The Darkened Bank)
(@OGUID + 15, 2852, 0, 1, 1, -10358.1123046875, -1243.0164794921875, 35.48212432861328125, -0.10471932590007781, 0, 0, -0.05233573913574218, 0.998629570007324218, 600, 100, 1), -- Duskwood (Manor Mistmantle)
(@OGUID + 16, 2852, 0, 1, 1, -10374.720703125, -1254.462158203125, 35.88176345825195312, 6.265733242034912109, 0, 0, -0.00872611999511718, 0.999961912631988525, 600, 100, 1), -- Duskwood (Manor Mistmantle)
(@OGUID + 17, 2850, 0, 1, 1, -10516.3212890625, 437.67999267578125, 37.77287673950195312, -0.43633157014846801, 0, 0, -0.21643924713134765, 0.976296067237854003, 600, 100, 1), -- Duskwood (Raven Hill Cemetery)
(@OGUID + 18, 2852, 0, 1, 1, -10373.3564453125, 130.1200714111328125, 1.713719964027404785, 0.139626353979110717, 0, 0, 0.069756470620632171, 0.997564077377319335, 600, 100, 1); -- Duskwood (Raven Hill Cemetery)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2850, 2852) AND `guid` IN (15672, 16763, 16983, 16989, 17033, 17134, 18547, 18562, 18565, 18572, 18577, 33431, 33434, 33475, 85661, 85662, 85663, 85665, 85666, 85667, 85669, 85671, 85672, 85673, 85674, 85675, 85807, 85808, 85809, 85810, 85839, 85844, 85845, 85848);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 10;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Duskwood (Addle''s Stead) - Chests'),
(@POOL + 1, 1, 'Duskwood - Chests'),
(@POOL + 2, 1, 'Duskwood (Brightwood Grove) - Chests'),
(@POOL + 3, 1, 'Duskwood (The Yorgen Farmstead) - Chests'),
(@POOL + 4, 1, 'Duskwood (The Rotting Orchard) - Chests'),
(@POOL + 5, 1, 'Duskwood (Vul''Gol Ogre Mound) - Chests'),
(@POOL + 6, 1, 'Duskwood (Tranquil Gardens Cemetery) - Chests'),
(@POOL + 7, 1, 'Duskwood (The Darkened Bank) - Chests'),
(@POOL + 8, 1, 'Duskwood (Manor Mistmantle) - Chests'),
(@POOL + 9, 1, 'Duskwood (Raven Hill Cemetery) - Chests'),
(@POOL + 10, 1, 'Duskwood (Dawning Wood Catacombs) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (15672, 16763, 16983, 16989, 17033, 17134, 18547, 18562, 18565, 18572, 18577, 33431, 33434, 33475, 85661, 85662, 85663, 85665, 85666, 85667, 85669, 85671, 85672, 85673, 85674, 85675, 85807, 85808, 85809, 85810, 85839, 85844, 85845, 85848) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 18;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(16983, @POOL + 0, 0, 'Duskwood (Addle''s Stead) - Solid Chest (2850)'),
(@OGUID + 0, @POOL + 0, 0, 'Duskwood (Addle''s Stead) - Solid Chest (2850)'),
(85661, @POOL + 0, 0, 'Duskwood (Addle''s Stead) - Solid Chest (2850)'),
(17033, @POOL + 1, 0, 'Duskwood - Solid Chest (2850)'),
(18565, @POOL + 1, 0, 'Duskwood - Solid Chest (2850)'),
(18572, @POOL + 1, 0, 'Duskwood - Solid Chest (2850)'),
(33475, @POOL + 1, 0, 'Duskwood - Solid Chest (2850)'),
(@OGUID + 1, @POOL + 1, 0, 'Duskwood - Solid Chest (2850)'),
(85665, @POOL + 1, 0, 'Duskwood - Solid Chest (2850)'),
(85667, @POOL + 1, 0, 'Duskwood - Solid Chest (2850)'),
(85807, @POOL + 1, 0, 'Duskwood - Solid Chest (2850)'),
(85808, @POOL + 1, 0, 'Duskwood - Solid Chest (2850)'),
(85809, @POOL + 1, 0, 'Duskwood - Solid Chest (2850)'),
(85810, @POOL + 1, 0, 'Duskwood - Solid Chest (2850)'),
(17134, @POOL + 1, 0, 'Duskwood - Solid Chest (2852)'),
(@OGUID + 2, @POOL + 1, 0, 'Duskwood - Solid Chest (2852)'),
(@OGUID + 3, @POOL + 1, 0, 'Duskwood - Solid Chest (2852)'),
(18577, @POOL + 2, 0, 'Duskwood (Brightwood Grove) - Solid Chest (2850)'),
(85663, @POOL + 2, 0, 'Duskwood (Brightwood Grove) - Solid Chest (2850)'),
(85839, @POOL + 2, 0, 'Duskwood (Brightwood Grove) - Solid Chest (2850)'),
(33431, @POOL + 2, 0, 'Duskwood (Brightwood Grove) - Solid Chest (2852)'),
(@OGUID + 4, @POOL + 2, 0, 'Duskwood (Brightwood Grove) - Solid Chest (2852)'),
(85672, @POOL + 2, 0, 'Duskwood (Brightwood Grove) - Solid Chest (2852)'),
(85848, @POOL + 2, 0, 'Duskwood (Brightwood Grove) - Solid Chest (2852)'),
(16763, @POOL + 3, 0, 'Duskwood (The Yorgen Farmstead) - Solid Chest (2852)'),
(85669, @POOL + 3, 0, 'Duskwood (The Yorgen Farmstead) - Solid Chest (2852)'),
(16989, @POOL + 4, 0, 'Duskwood (The Rotting Orchard) - Solid Chest (2852)'),
(@OGUID + 5, @POOL + 4, 0, 'Duskwood (The Rotting Orchard) - Solid Chest (2852)'),
(@OGUID + 6, @POOL + 4, 0, 'Duskwood (The Rotting Orchard) - Solid Chest (2852)'),
(85845, @POOL + 4, 0, 'Duskwood (The Rotting Orchard) - Solid Chest (2852)'),
(@OGUID + 7, @POOL + 4, 0, 'Duskwood (The Rotting Orchard) - Solid Chest (2852)'),
(18547, @POOL + 5, 0, 'Duskwood (Vul''Gol Ogre Mound) - Solid Chest (2852)'),
(18562, @POOL + 5, 0, 'Duskwood (Vul''Gol Ogre Mound) - Solid Chest (2852)'),
(@OGUID + 8, @POOL + 5, 0, 'Duskwood (Vul''Gol Ogre Mound) - Solid Chest (2852)'),
(@OGUID + 9, @POOL + 5, 0, 'Duskwood (Vul''Gol Ogre Mound) - Solid Chest (2852)'),
(@OGUID + 10, @POOL + 5, 0, 'Duskwood (Vul''Gol Ogre Mound) - Solid Chest (2852)'),
(@OGUID + 11, @POOL + 5, 0, 'Duskwood (Vul''Gol Ogre Mound) - Solid Chest (2852)'),
(@OGUID + 12, @POOL + 5, 0, 'Duskwood (Vul''Gol Ogre Mound) - Solid Chest (2852)'),
(@OGUID + 13, @POOL + 5, 0, 'Duskwood (Vul''Gol Ogre Mound) - Solid Chest (2852)'),
(85675, @POOL + 5, 0, 'Duskwood (Vul''Gol Ogre Mound) - Solid Chest (2852)'),
(85844, @POOL + 5, 0, 'Duskwood (Vul''Gol Ogre Mound) - Solid Chest (2852)'),
(33434, @POOL + 6, 0, 'Duskwood (Tranquil Gardens Cemetery) - Solid Chest (2852)'),
(@OGUID + 14, @POOL + 7, 0, 'Duskwood (The Darkened Bank) - Solid Chest (2850)'),
(85662, @POOL + 7, 0, 'Duskwood (The Darkened Bank) - Solid Chest (2850)'),
(85666, @POOL + 7, 0, 'Duskwood (The Darkened Bank) - Solid Chest (2850)'),
(@OGUID + 15, @POOL + 8, 0, 'Duskwood (Manor Mistmantle) - Solid Chest (2852)'),
(85671, @POOL + 8, 0, 'Duskwood (Manor Mistmantle) - Solid Chest (2852)'),
(@OGUID + 16, @POOL + 8, 0, 'Duskwood (Manor Mistmantle) - Solid Chest (2852)'),
(@OGUID + 17, @POOL + 9, 0, 'Duskwood (Raven Hill Cemetery) - Solid Chest (2850)'),
(@OGUID + 18, @POOL + 9, 0, 'Duskwood (Raven Hill Cemetery) - Solid Chest (2852)'),
(15672, @POOL + 10, 0, 'Duskwood (Dawning Wood Catacombs) - Solid Chest (2852)'),
(85673, @POOL + 10, 0, 'Duskwood (Dawning Wood Catacombs) - Solid Chest (2852)'),
(85674, @POOL + 10, 0, 'Duskwood (Dawning Wood Catacombs) - Solid Chest (2852)');

-- Eastern Plaguelands
SET @OGUID := 4745;
SET @POOL := 11764;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (153453, 153454) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 10;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 153454, 0, 1, 1, 3459.30078125, -4918.52197265625, 170.455322265625, -1.69296932220458984, 0, 0, -0.74895572662353515, 0.662620067596435546, 600, 100, 1), -- Eastern Plaguelands (Zul'Mashar)
(@OGUID + 1, 153454, 0, 1, 1, 3333.818115234375, -5000.103515625, 168.7123260498046875, 4.363324165344238281, 0, 0, -0.81915187835693359, 0.573576688766479492, 600, 100, 1), -- Eastern Plaguelands (Zul'Mashar)
(@OGUID + 2, 153454, 0, 1, 1, 2506.88818359375, -3804.46875, 177.653778076171875, 1.623155713081359863, 0, 0, 0.725374221801757812, 0.688354730606079101, 600, 100, 1), -- Eastern Plaguelands (The Fungal Vale)
(@OGUID + 3, 153454, 0, 1, 1, 2416.022705078125, -3709.41015625, 177.67535400390625, 4.468043327331542968, 0, 0, -0.7880105972290039, 0.615661680698394775, 600, 100, 1), -- Eastern Plaguelands (The Fungal Vale)
(@OGUID + 4, 153454, 0, 1, 1, 2780.844970703125, -5550.97607421875, 160.70001220703125, 0.698131501674652099, 0, 0, 0.342020034790039062, 0.939692676067352294, 600, 100, 1), -- Eastern Plaguelands (The Noxious Glade)
(@OGUID + 5, 153454, 0, 1, 1, 2796.362548828125, -5403.23095703125, 162.92681884765625, 2.565631866455078125, 0, 0, 0.958819389343261718, 0.284016460180282592, 600, 100, 1), -- Eastern Plaguelands (The Noxious Glade)
(@OGUID + 6, 153454, 0, 1, 1, 1558.68359375, -5417.93603515625, 75.1969757080078125, 0.052359882742166519, 0, 0, 0.026176949962973594, 0.999657332897186279, 600, 100, 1), -- Eastern Plaguelands (Tyr's Hand)
(@OGUID + 7, 153454, 0, 1, 1, 1555.619384765625, -5595.1416015625, 111.1709365844726562, 6.248279094696044921, 0, 0, -0.01745223999023437, 0.999847710132598876, 600, 100, 1), -- Eastern Plaguelands (Tyr's Hand)
(@OGUID + 8, 153454, 0, 1, 1, 3021.770263671875, -4980.58056640625, 106.6563262939453125, 1.832594871520996093, 0, 0, 0.793353080749511718, 0.608761727809906005, 600, 100, 1), -- Eastern Plaguelands (Northdale)
(@OGUID + 9, 153453, 0, 1, 1, 1418.0533447265625, -3661.998291015625, 77.24599456787109375, -0.27925285696983337, 0, 0, 0.139173179864883422, -0.99026805162429809, 600, 100, 1), -- Eastern Plaguelands (Darrowshire)
(@OGUID + 10, 153454, 0, 1, 1, 2560.830078125, -4806.04345703125, 114.9838333129882812, 0.261798173189163208, 0, 0, 0.130525588989257812, 0.991444945335388183, 600, 100, 1); -- Eastern Plaguelands (Eastwall Tower)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (153453, 153454) AND `guid` IN (45734, 45735, 45910, 45915, 45931, 45933, 45938, 45949, 45950, 85791, 85792, 85793, 85795, 85797, 100086);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 10;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Eastern Plaguelands (Plaguewood) - Chests'),
(@POOL + 1, 1, 'Eastern Plaguelands (Crown Guard Tower) - Chests'),
(@POOL + 2, 1, 'Eastern Plaguelands (Corin''s Crossing) - Chests'),
(@POOL + 3, 1, 'Eastern Plaguelands (Zul''Mashar) - Chests'),
(@POOL + 4, 1, 'Eastern Plaguelands (The Fungal Vale) - Chests'),
(@POOL + 5, 1, 'Eastern Plaguelands (The Noxious Glade) - Chests'),
(@POOL + 6, 1, 'Eastern Plaguelands (Tyr''s Hand) - Chests'),
(@POOL + 7, 1, 'Eastern Plaguelands (Northdale) - Chests'),
(@POOL + 8, 1, 'Eastern Plaguelands (Darrowshire) - Chests'),
(@POOL + 9, 1, 'Eastern Plaguelands (The Undercroft) - Chests'),
(@POOL + 10, 1, 'Eastern Plaguelands (Eastwall Tower) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (45734, 45735, 45910, 45915, 45931, 45933, 45938, 45949, 45950, 85791, 85792, 85793, 85795, 85797, 100086) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 10;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(45735, @POOL + 0, 0, 'Eastern Plaguelands (Plaguewood) - Solid Chest (153453)'),
(85791, @POOL + 0, 0, 'Eastern Plaguelands (Plaguewood) - Solid Chest (153453)'),
(45949, @POOL + 1, 0, 'Eastern Plaguelands (Crown Guard Tower) - Solid Chest (153453)'),
(45950, @POOL + 2, 0, 'Eastern Plaguelands (Corin''s Crossing) - Solid Chest (153453)'),
(85792, @POOL + 2, 0, 'Eastern Plaguelands (Corin''s Crossing) - Solid Chest (153453)'),
(85795, @POOL + 2, 0, 'Eastern Plaguelands (Corin''s Crossing) - Solid Chest (153453)'),
(45910, @POOL + 3, 0, 'Eastern Plaguelands (Zul''Mashar) - Solid Chest (153454)'),
(@OGUID + 0, @POOL + 3, 0, 'Eastern Plaguelands (Zul''Mashar) - Solid Chest (153454)'),
(@OGUID + 1, @POOL + 3, 0, 'Eastern Plaguelands (Zul''Mashar) - Solid Chest (153454)'),
(45915, @POOL + 4, 0, 'Eastern Plaguelands (The Fungal Vale) - Solid Chest (153454)'),
(@OGUID + 2, @POOL + 4, 0, 'Eastern Plaguelands (The Fungal Vale) - Solid Chest (153454)'),
(@OGUID + 3, @POOL + 4, 0, 'Eastern Plaguelands (The Fungal Vale) - Solid Chest (153454)'),
(45931, @POOL + 5, 0, 'Eastern Plaguelands (The Noxious Glade) - Solid Chest (153454)'),
(@OGUID + 4, @POOL + 5, 0, 'Eastern Plaguelands (The Noxious Glade) - Solid Chest (153454)'),
(@OGUID + 5, @POOL + 5, 0, 'Eastern Plaguelands (The Noxious Glade) - Solid Chest (153454)'),
(45933, @POOL + 6, 0, 'Eastern Plaguelands (Tyr''s Hand) - Solid Chest (153454)'),
(45938, @POOL + 6, 0, 'Eastern Plaguelands (Tyr''s Hand) - Solid Chest (153454)'),
(85797, @POOL + 6, 0, 'Eastern Plaguelands (Tyr''s Hand) - Solid Chest (153454)'),
(@OGUID + 6, @POOL + 6, 0, 'Eastern Plaguelands (Tyr''s Hand) - Solid Chest (153454)'),
(100086, @POOL + 6, 0, 'Eastern Plaguelands (Tyr''s Hand) - Solid Chest (153454)'),
(@OGUID + 7, @POOL + 6, 0, 'Eastern Plaguelands (Tyr''s Hand) - Solid Chest (153454)'),
(45734, @POOL + 7, 0, 'Eastern Plaguelands (Northdale) - Solid Chest (153454)'),
(@OGUID + 8, @POOL + 7, 0, 'Eastern Plaguelands (Northdale) - Solid Chest (153454)'),
(@OGUID + 9, @POOL + 8, 0, 'Eastern Plaguelands (Darrowshire) - Solid Chest (153453)'),
(85793, @POOL + 9, 0, 'Eastern Plaguelands (The Undercroft) - Solid Chest (153453)'),
(@OGUID + 10, @POOL + 10, 0, 'Eastern Plaguelands (Eastwall Tower) - Solid Chest (153454)');

-- Elwynn Forest
SET @OGUID := 1371;
SET @POOL := 11775;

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

-- Hillsbrad Foothills
SET @OGUID := 2450;
SET @POOL := 11789;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2850, 2852, 2855, 3715, 4096) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 14;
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
(@OGUID + 14, 4096, 0, 1, 1, -871.0264892578125, 217.2234649658203125, 8.804251670837402343, 2.286378860473632812, 0, 0, 0.909960746765136718, 0.414694398641586303, 600, 100, 1); -- Hillsbrad Foothills (Azurelode Mine)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2850, 2852, 2855, 3715, 4096) AND `guid` IN (20885, 29292, 29647, 29650, 29653, 30018, 30032, 30033, 30036, 85660, 85664, 85676, 85692, 85804, 85830, 85831, 85846, 85849, 85851);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 6;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Hillsbrad Foothills (Durnholde Keep) - Chests'),
(@POOL + 1, 1, 'Hillsbrad Foothills (Western Strand) - Chests'),
(@POOL + 2, 1, 'Hillsbrad Foothills (Nethander Stead) - Chests'),
(@POOL + 3, 1, 'Hillsbrad Foothills (Darrow Hill) - Chests'),
(@POOL + 4, 1, 'Hillsbrad Foothills (Hillsbrad Fields) - Chests'),
(@POOL + 5, 1, 'Hillsbrad Foothills (Dun Garok) - Chests'),
(@POOL + 6, 1, 'Hillsbrad Foothills (Azurelode Mine) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (20885, 29292, 29647, 29650, 29653, 30018, 30032, 30033, 30036, 85660, 85664, 85676, 85692, 85804, 85830, 85831, 85846, 85849, 85851) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 14;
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
(@OGUID + 14, @POOL + 6, 0, 'Hillsbrad Foothills (Azurelode Mine) - Tattered Chest (4096)');

-- The Hinterlands
SET @OGUID := 2103;
SET @POOL := 11796;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (4149, 153451) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 15;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 4149, 0, 1, 1, -477.56488037109375, -2814.37939453125, 110.539306640625, -2.84488654136657714, 0, 0, 0.989015877246856689, -0.1478094458580017, 600, 100, 1), -- The Hinterlands (Shadra'Alor)
(@OGUID + 1, 4149, 0, 1, 1, -382.985137939453125, -3008.5322265625, 109.5626602172851562, 1.099557399749755859, 0, 0, 0.522498548030853271, 0.852640151977539062, 600, 100, 1), -- The Hinterlands (Shadra'Alor)
(@OGUID + 2, 153451, 0, 1, 1, -245.524856567382812, -4179.17822265625, 121.9455337524414062, -0.06981168687343597, 0, 0, -0.03489875793457031, 0.999390840530395507, 600, 100, 1), -- The Hinterlands (Jintha'Alor)
(@OGUID + 3, 153451, 0, 1, 1, -256.56683349609375, -3821.270751953125, 238.3511505126953125, -0.80285090208053588, 0, 0, -0.39073085784912109, 0.920504987239837646, 600, 100, 1), -- The Hinterlands (Jintha'Alor)
(@OGUID + 4, 153451, 0, 1, 1, -678.64227294921875, -4035.069091796875, 238.372528076171875, -1.71042275428771972, 0, 0, 0.754709601402282714, -0.65605896711349487, 600, 100, 1), -- The Hinterlands (Jintha'Alor)
(@OGUID + 5, 153451, 0, 1, 1, -204.854171752929687, -3964.755126953125, 195.57080078125, -0.89011663198471069, 0, 0, -0.43051052093505859, 0.902585566043853759, 600, 100, 1), -- The Hinterlands (Jintha'Alor)
(@OGUID + 6, 153451, 0, 1, 1, -281.373382568359375, -3918.599853515625, 215.86077880859375, -1.74532926082611083, 0, 0, 0.766044437885284423, -0.64278763532638549, 600, 100, 1), -- The Hinterlands (Jintha'Alor)
(@OGUID + 7, 153451, 0, 1, 1, -402.939361572265625, -3824.5, 238.3511505126953125, 2.565631628036499023, 0, 0, 0.958819389343261718, 0.284016460180282592, 600, 100, 1), -- The Hinterlands (Jintha'Alor)
(@OGUID + 8, 153451, 0, 1, 1, -417.436737060546875, -4015.41455078125, 195.1784820556640625, 4.084071159362792968, 0, 0, -0.8910064697265625, 0.453990638256072998, 600, 100, 1), -- The Hinterlands (Jintha'Alor)
(@OGUID + 9, 153451, 0, 1, 1, -161.006072998046875, -3784.67626953125, 239.553253173828125, 1.134462952613830566, 0, 0, 0.537299156188964843, 0.843391716480255126, 600, 100, 1), -- The Hinterlands (Jintha'Alor)
(@OGUID + 10, 153451, 0, 1, 1, -343.45550537109375, -4220.94140625, 152.0200653076171875, -0.13962635397911071, 0, 0, 0.069756470620632171, -0.99756407737731933, 600, 100, 1), -- The Hinterlands (Jintha'Alor)
(@OGUID + 11, 153451, 0, 1, 1, 213.6517486572265625, -4312.4541015625, 117.837982177734375, -1.37880921363830566, 0, 0, -0.636077880859375, 0.771624863147735595, 600, 100, 1), -- The Hinterlands
(@OGUID + 12, 153451, 0, 1, 1, 322.279937744140625, -4134.70654296875, 120.03497314453125, 0.523597955703735351, 0, 0, 0.258818626403808593, 0.965925931930541992, 600, 100, 1), -- The Hinterlands
(@OGUID + 13, 153451, 0, 1, 1, 445.376373291015625, -3321.573486328125, 120.8238372802734375, 1.012289404869079589, 0, 0, 0.484808921813964843, 0.87462007999420166, 600, 100, 1), -- The Hinterlands (Agol'watha)
(@OGUID + 14, 153451, 0, 1, 1, 98.60471343994140625, -3510.102294921875, 108.3628387451171875, 3.03687286376953125, 0, 0, 0.998629510402679443, 0.05233597382903099, 600, 100, 1), -- The Hinterlands (The Creeping Ruin)
(@OGUID + 15, 4149, 0, 1, 1, -43.0638008117675781, -2478.9501953125, 119.08746337890625, 2.251474618911743164, 0, 0, 0.902585268020629882, 0.430511146783828735, 600, 100, 1); -- The Hinterlands (Zun'watha)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (4149, 153451) AND `guid` IN (46268, 46292, 46316, 46345, 46346, 46370, 46387, 46430, 85719, 85780, 85876, 85894, 87387, 87389, 87392);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 10;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'The Hinterlands (Shadra''Alor) - Chests'),
(@POOL + 1, 1, 'The Hinterlands (Bogen''s Ledge) - Chests'),
(@POOL + 2, 1, 'The Hinterlands (The Altar of Zul) - Chests'),
(@POOL + 3, 1, 'The Hinterlands (Jintha''Alor) - Chests'),
(@POOL + 4, 1, 'The Hinterlands (Skulk Rock) - Chests'),
(@POOL + 5, 1, 'The Hinterlands - Chests'),
(@POOL + 6, 1, 'The Hinterlands (Agol''watha) - Chests'),
(@POOL + 7, 1, 'The Hinterlands (The Creeping Ruin) - Chests'),
(@POOL + 8, 1, 'The Hinterlands (Hiri''watha) - Chests'),
(@POOL + 9, 1, 'The Hinterlands (Valorwind Lake) - Chests'),
(@POOL + 10, 1, 'The Hinterlands (Zun''watha) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (46268, 46292, 46316, 46345, 46346, 46370, 46387, 46430, 85719, 85780, 85876, 85894, 87387, 87389, 87392) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 15;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(46268, @POOL + 0, 0, 'The Hinterlands (Shadra''Alor) - Solid Chest (4149)'),
(@OGUID + 0, @POOL + 0, 0, 'The Hinterlands (Shadra''Alor) - Solid Chest (4149)'),
(@OGUID + 1, @POOL + 0, 0, 'The Hinterlands (Shadra''Alor) - Solid Chest (4149)'),
(87387, @POOL + 0, 0, 'The Hinterlands (Shadra''Alor) - Solid Chest (4149)'),
(46316, @POOL + 1, 0, 'The Hinterlands (Bogen''s Ledge) - Solid Chest (4149)'),
(46387, @POOL + 2, 0, 'The Hinterlands (The Altar of Zul) - Solid Chest (4149)'),
(87389, @POOL + 2, 0, 'The Hinterlands (The Altar of Zul) - Solid Chest (4149)'),
(46292, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(46346, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(46370, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(@OGUID + 2, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(@OGUID + 3, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(@OGUID + 4, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(@OGUID + 5, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(@OGUID + 6, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(@OGUID + 7, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(85780, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(85894, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(87392, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(@OGUID + 8, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(@OGUID + 9, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(@OGUID + 10, @POOL + 3, 0, 'The Hinterlands (Jintha''Alor) - Solid Chest (153451)'),
(46345, @POOL + 4, 0, 'The Hinterlands (Skulk Rock) - Solid Chest (153451)'),
(46430, @POOL + 5, 0, 'The Hinterlands - Solid Chest (153451)'),
(@OGUID + 11, @POOL + 5, 0, 'The Hinterlands - Solid Chest (153451)'),
(@OGUID + 12, @POOL + 5, 0, 'The Hinterlands - Solid Chest (153451)'),
(@OGUID + 13, @POOL + 6, 0, 'The Hinterlands (Agol''watha) - Solid Chest (153451)'),
(@OGUID + 14, @POOL + 7, 0, 'The Hinterlands (The Creeping Ruin) - Solid Chest (153451)'),
(85719, @POOL + 8, 0, 'The Hinterlands (Hiri''watha) - Solid Chest (4149)'),
(85876, @POOL + 9, 0, 'The Hinterlands (Valorwind Lake) - Solid Chest (4149)'),
(@OGUID + 15, @POOL + 10, 0, 'The Hinterlands (Zun''watha) - Solid Chest (4149)');

-- Loch Modan
SET @OGUID := 2838;
SET @POOL := 11807;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2849, 106319) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 19;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2849, 0, 1, 1, -5485.15087890625, -3341.4267578125, 261.01904296875, 1.274088263511657714, 0, 0, 0.594821929931640625, 0.80385744571685791, 600, 100, 1), -- Loch Modan (The Loch)
(@OGUID + 1, 2849, 0, 1, 1, -5284.7880859375, -3250.974853515625, 235.5696563720703125, 1.972219824790954589, 0, 0, 0.83388519287109375, 0.55193793773651123, 600, 100, 1), -- Loch Modan (The Loch)
(@OGUID + 2, 2849, 0, 1, 1, -5636.3984375, -3893.673583984375, 329.954681396484375, 2.635444164276123046, 0, 0, 0.96814727783203125, 0.250381410121917724, 600, 100, 1), -- Loch Modan (Ironband's Excavation Site)
(@OGUID + 3, 2849, 0, 1, 1, -4826.64599609375, -3878.174560546875, 303.6025390625, 3.089183330535888671, 0, 0, 0.99965667724609375, 0.026201646775007247, 600, 100, 1), -- Loch Modan (Mo'grosh Stronghold)
(@OGUID + 4, 106319, 0, 1, 1, -6213.572265625, -2992.94384765625, 386.36944580078125, -1.13446295261383056, 0, 0, -0.53729915618896484, 0.843391716480255126, 600, 100, 1), -- Loch Modan (Stonesplinter Valley)
(@OGUID + 5, 106319, 0, 1, 1, -6075.439453125, -3031.93017578125, 401.728607177734375, 2.146752834320068359, 0, 0, 0.878816604614257812, 0.477159708738327026, 600, 100, 1), -- Loch Modan (Stonesplinter Valley)
(@OGUID + 6, 106319, 0, 1, 1, -5876.54248046875, -2857.964599609375, 366.134185791015625, -1.01228940486907958, 0, 0, -0.48480892181396484, 0.87462007999420166, 600, 100, 1), -- Loch Modan (Stonesplinter Valley)
(@OGUID + 7, 106319, 0, 1, 1, -6094.40185546875, -2773.765380859375, 415.757537841796875, 0, 0, 0, 0, 1, 600, 100, 1), -- Loch Modan (Stonesplinter Valley)
(@OGUID + 8, 106319, 0, 1, 1, -6043.67724609375, -2985.553955078125, 402.241302490234375, 6.265733242034912109, 0, 0, -0.00872611999511718, 0.999961912631988525, 600, 100, 1), -- Loch Modan (Stonesplinter Valley)
(@OGUID + 9, 106319, 0, 1, 1, -6145.1416015625, -2943.764892578125, 397.83905029296875, 5.044002056121826171, 0, 0, -0.58070278167724609, 0.814115643501281738, 600, 100, 1), -- Loch Modan (Stonesplinter Valley)
(@OGUID + 10, 2849, 0, 1, 1, -4734.88427734375, -3626.139404296875, 305.35369873046875, -2.89724540710449218, 0, 0, -0.99254608154296875, 0.121869951486587524, 600, 100, 1), -- Loch Modan
(@OGUID + 11, 106319, 0, 1, 1, -5545.9912109375, -2735.7705078125, 366.150390625, 0.523597955703735351, 0, 0, 0.258818626403808593, 0.965925931930541992, 600, 100, 1), -- Loch Modan
(@OGUID + 12, 106319, 0, 1, 1, -5395.5087890625, -2709.642333984375, 366.2972412109375, -0.837757408618927, 0, 0, -0.40673637390136718, 0.913545548915863037, 600, 100, 1), -- Loch Modan
(@OGUID + 13, 106319, 0, 1, 1, -4868.91162109375, -3318.008056640625, 305.732940673828125, 0.925023853778839111, 0, 0, 0.446197509765625, 0.894934535026550292, 600, 100, 1), -- Loch Modan
(@OGUID + 14, 106319, 0, 1, 1, -4965.29443359375, -3494.627197265625, 305.483642578125, 3.961898565292358398, 0, 0, -0.91705989837646484, 0.398749500513076782, 600, 100, 1), -- Loch Modan
(@OGUID + 15, 106319, 0, 1, 1, -5053.3115234375, -2681.5791015625, 320.146881103515625, 0.733038187026977539, 0, 0, 0.358367919921875, 0.933580458164215087, 600, 100, 1), -- Loch Modan
(@OGUID + 16, 106319, 0, 1, 1, -4786.31640625, -2979.213134765625, 323.45947265625, 2.635444164276123046, 0, 0, 0.96814727783203125, 0.250381410121917724, 600, 100, 1), -- Loch Modan (Silver Stream Mine)
(@OGUID + 17, 106319, 0, 1, 1, -4781.6787109375, -3033.980712890625, 301.63946533203125, 2.373644113540649414, 0, 0, 0.927183151245117187, 0.37460830807685852, 600, 100, 1), -- Loch Modan (Silver Stream Mine)
(@OGUID + 18, 106319, 0, 1, 1, -4935.92529296875, -2963.605224609375, 317.671783447265625, 5.742135047912597656, 0, 0, -0.26723766326904296, 0.96363067626953125, 600, 100, 1), -- Loch Modan (Silver Stream Mine)
(@OGUID + 19, 106319, 0, 1, 1, -4946.24853515625, -2975.3447265625, 321.7520751953125, 0.959929943084716796, 0, 0, 0.461748123168945312, 0.887011110782623291, 600, 100, 1); -- Loch Modan (Silver Stream Mine)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2849, 106319) AND `guid` IN (12796, 12877, 12909, 12926, 12998, 13197, 13209, 13246, 13248, 13426, 13437, 85833, 85834, 85885, 85886);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 6;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Loch Modan (The Loch) - Chests'),
(@POOL + 1, 1, 'Loch Modan (Ironband''s Excavation Site) - Chests'),
(@POOL + 2, 1, 'Loch Modan (Mo''grosh Stronghold) - Chests'),
(@POOL + 3, 1, 'Loch Modan (Stonesplinter Valley) - Chests'),
(@POOL + 4, 1, 'Loch Modan - Chests'),
(@POOL + 5, 1, 'Loch Modan (Silver Stream Mine) - Chests'),
(@POOL + 6, 1, 'Loch Modan (Stonewrought Dam) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (12796, 12877, 12909, 12926, 12998, 13197, 13209, 13246, 13248, 13426, 13437, 85833, 85834, 85885, 85886) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 19;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(12909, @POOL + 0, 0, 'Loch Modan (The Loch) - Battered Chest (2849)'),
(85833, @POOL + 0, 0, 'Loch Modan (The Loch) - Battered Chest (2849)'),
(@OGUID + 0, @POOL + 0, 0, 'Loch Modan (The Loch) - Battered Chest (2849)'),
(@OGUID + 1, @POOL + 0, 0, 'Loch Modan (The Loch) - Battered Chest (2849)'),
(12926, @POOL + 1, 0, 'Loch Modan (Ironband''s Excavation Site) - Battered Chest (2849)'),
(85834, @POOL + 1, 0, 'Loch Modan (Ironband''s Excavation Site) - Battered Chest (2849)'),
(@OGUID + 2, @POOL + 1, 0, 'Loch Modan (Ironband''s Excavation Site) - Battered Chest (2849)'),
(13197, @POOL + 2, 0, 'Loch Modan (Mo''grosh Stronghold) - Battered Chest (2849)'),
(13437, @POOL + 2, 0, 'Loch Modan (Mo''grosh Stronghold) - Battered Chest (2849)'),
(@OGUID + 3, @POOL + 2, 0, 'Loch Modan (Mo''grosh Stronghold) - Battered Chest (2849)'),
(12796, @POOL + 3, 0, 'Loch Modan (Stonesplinter Valley) - Battered Chest (106319)'),
(12998, @POOL + 3, 0, 'Loch Modan (Stonesplinter Valley) - Battered Chest (106319)'),
(13209, @POOL + 3, 0, 'Loch Modan (Stonesplinter Valley) - Battered Chest (106319)'),
(@OGUID + 4, @POOL + 3, 0, 'Loch Modan (Stonesplinter Valley) - Battered Chest (106319)'),
(@OGUID + 5, @POOL + 3, 0, 'Loch Modan (Stonesplinter Valley) - Battered Chest (106319)'),
(@OGUID + 6, @POOL + 3, 0, 'Loch Modan (Stonesplinter Valley) - Battered Chest (106319)'),
(@OGUID + 7, @POOL + 3, 0, 'Loch Modan (Stonesplinter Valley) - Battered Chest (106319)'),
(@OGUID + 8, @POOL + 3, 0, 'Loch Modan (Stonesplinter Valley) - Battered Chest (106319)'),
(@OGUID + 9, @POOL + 3, 0, 'Loch Modan (Stonesplinter Valley) - Battered Chest (106319)'),
(@OGUID + 10, @POOL + 4, 0, 'Loch Modan - Battered Chest (2849)'),
(12877, @POOL + 4, 0, 'Loch Modan - Battered Chest (106319)'),
(13246, @POOL + 4, 0, 'Loch Modan - Battered Chest (106319)'),
(@OGUID + 11, @POOL + 4, 0, 'Loch Modan - Battered Chest (106319)'),
(@OGUID + 12, @POOL + 4, 0, 'Loch Modan - Battered Chest (106319)'),
(@OGUID + 13, @POOL + 4, 0, 'Loch Modan - Battered Chest (106319)'),
(@OGUID + 14, @POOL + 4, 0, 'Loch Modan - Battered Chest (106319)'),
(@OGUID + 15, @POOL + 4, 0, 'Loch Modan - Battered Chest (106319)'),
(13248, @POOL + 5, 0, 'Loch Modan (Silver Stream Mine) - Battered Chest (106319)'),
(13426, @POOL + 5, 0, 'Loch Modan (Silver Stream Mine) - Battered Chest (106319)'),
(85885, @POOL + 5, 0, 'Loch Modan (Silver Stream Mine) - Battered Chest (106319)'),
(@OGUID + 16, @POOL + 5, 0, 'Loch Modan (Silver Stream Mine) - Battered Chest (106319)'),
(@OGUID + 17, @POOL + 5, 0, 'Loch Modan (Silver Stream Mine) - Battered Chest (106319)'),
(@OGUID + 18, @POOL + 5, 0, 'Loch Modan (Silver Stream Mine) - Battered Chest (106319)'),
(@OGUID + 19, @POOL + 5, 0, 'Loch Modan (Silver Stream Mine) - Battered Chest (106319)'),
(85886, @POOL + 6, 0, 'Loch Modan (Stonewrought Dam) - Battered Chest (106319)');

-- Redridge Mountains
SET @OGUID := 6316;
SET @POOL := 11814;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2849, 2850) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 24;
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
(@OGUID + 12, 2850, 0, 1, 1, -9373.0693359375, -3168.828125, 83.51155853271484375, 1.797688722610473632, 0, 0, 0.7826080322265625, 0.622514784336090087, 600, 100, 1), -- Redridge Mountains (Galardell Valley)
(@OGUID + 13, 2850, 0, 1, 1, -9278.630859375, -3312.232177734375, 125.9852828979492187, 2.583080768585205078, 0, 0, 0.961260795593261718, 0.275640487670898437, 600, 100, 1), -- Redridge Mountains (Galardell Valley)
(@OGUID + 14, 2850, 0, 1, 1, -9406.75, -3008.83203125, 136.68701171875, 0.08726600557565689, 0, 0, 0.043619155883789062, 0.999048233032226562, 600, 100, 1), -- Redridge Mountains (Stonewatch)
(@OGUID + 15, 2850, 0, 1, 1, -9355.0546875, -3053.42138671875, 136.68701171875, -0.52359795570373535, 0, 0, -0.25881862640380859, 0.965925931930541992, 600, 100, 1), -- Redridge Mountains (Stonewatch)
(@OGUID + 16, 2850, 0, 1, 1, -8720.1923828125, -2338.024658203125, 155.9163055419921875, 5.637413978576660156, 0, 0, -0.31730461120605468, 0.948323667049407958, 600, 100, 1), -- Redridge Mountains (Render's Camp)
(@OGUID + 17, 2850, 0, 1, 1, -9298.0048828125, -2937.328857421875, 163.846466064453125, 0.628316879272460937, 0, 0, 0.309016227722167968, 0.95105677843093872, 600, 100, 1), -- Redridge Mountains (Stonewatch Tower)
(@OGUID + 18, 2850, 0, 1, 1, -8792.59765625, -2175.8017578125, 146.435943603515625, 1.012289404869079589, 0, 0, 0.484808921813964843, 0.87462007999420166, 600, 100, 1), -- Redridge Mountains (Render's Rock)
(@OGUID + 19, 2850, 0, 1, 1, -8831.21484375, -2198.59228515625, 139.9498443603515625, 1.884953022003173828, 0, 0, 0.809016227722167968, 0.587786316871643066, 600, 100, 1), -- Redridge Mountains (Render's Rock)
(@OGUID + 20, 2850, 0, 1, 1, -8694.732421875, -2143.475341796875, 158.2552032470703125, -1.51843619346618652, 0, 0, -0.6883544921875, 0.725374460220336914, 600, 100, 1), -- Redridge Mountains (Render's Rock)
(@OGUID + 21, 2850, 0, 1, 1, -8686.611328125, -2301.042724609375, 156.813751220703125, -1.90240895748138427, 0, 0, -0.81411552429199218, 0.580702960491180419, 600, 100, 1), -- Redridge Mountains (Render's Rock)
(@OGUID + 22, 2850, 0, 1, 1, -9740.87890625, -3174.8759765625, 58.60884475708007812, -0.19198516011238098, 0, 0, -0.09584522247314453, 0.995396256446838378, 600, 100, 1), -- Redridge Mountains (Render's Valley)
(@OGUID + 23, 2849, 0, 1, 1, -8883.466796875, -2002.71484375, 134.5277862548828125, 2.076939344406127929, 0, 0, 0.861628532409667968, 0.50753939151763916, 600, 100, 1), -- Redridge Mountains (Rethban Caverns)
(@OGUID + 24, 2850, 0, 1, 1, -9373.0439453125, -3079.240478515625, 158.0719757080078125, -2.49581837654113769, 0, 0, -0.94832324981689453, 0.317305892705917358, 600, 100, 1); -- Redridge Mountains (Stonewatch Keep)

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

DELETE FROM `pool_gameobject` WHERE `guid` IN (18583, 18917, 20651, 20765, 20771, 20793, 20798, 28632, 29240, 31122, 31127, 31130, 31132, 42621, 85820, 85821, 85822, 85823, 85826, 85827, 85835) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 24;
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
(@OGUID + 14, @POOL + 6, 0, 'Redridge Mountains (Stonewatch) - Solid Chest (2850)'),
(85826, @POOL + 6, 0, 'Redridge Mountains (Stonewatch) - Solid Chest (2850)'),
(@OGUID + 15, @POOL + 6, 0, 'Redridge Mountains (Stonewatch) - Solid Chest (2850)'),
(29240, @POOL + 7, 0, 'Redridge Mountains (Render''s Camp) - Solid Chest (2850)'),
(85827, @POOL + 7, 0, 'Redridge Mountains (Render''s Camp) - Solid Chest (2850)'),
(@OGUID + 16, @POOL + 7, 0, 'Redridge Mountains (Render''s Camp) - Solid Chest (2850)'),
(31132, @POOL + 8, 0, 'Redridge Mountains (Stonewatch Tower) - Solid Chest (2850)'),
(@OGUID + 17, @POOL + 8, 0, 'Redridge Mountains (Stonewatch Tower) - Solid Chest (2850)'),
(20793, @POOL + 9, 0, 'Redridge Mountains (Render''s Rock) - Solid Chest (2850)'),
(@OGUID + 18, @POOL + 9, 0, 'Redridge Mountains (Render''s Rock) - Solid Chest (2850)'),
(@OGUID + 19, @POOL + 9, 0, 'Redridge Mountains (Render''s Rock) - Solid Chest (2850)'),
(@OGUID + 20, @POOL + 9, 0, 'Redridge Mountains (Render''s Rock) - Solid Chest (2850)'),
(@OGUID + 21, @POOL + 9, 0, 'Redridge Mountains (Render''s Rock) - Solid Chest (2850)'),
(@OGUID + 22, @POOL + 10, 0, 'Redridge Mountains (Render''s Valley) - Solid Chest (2850)'),
(85823, @POOL + 11, 0, 'Redridge Mountains (Alther''s Mill) - Battered Chest (2849)'),
(31122, @POOL + 12, 0, 'Redridge Mountains (Rethban Caverns) - Battered Chest (2849)'),
(@OGUID + 23, @POOL + 12, 0, 'Redridge Mountains (Rethban Caverns) - Battered Chest (2849)'),
(20771, @POOL + 13, 0, 'Redridge Mountains (Stonewatch Keep) - Solid Chest (2850)'),
(@OGUID + 24, @POOL + 13, 0, 'Redridge Mountains (Stonewatch Keep) - Solid Chest (2850)');

-- Searing Gorge
SET @OGUID := 641;
SET @POOL := 11828;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (4149) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 7;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 4149, 0, 1, 1, -6679.84130859375, -1169.0220947265625, 240.2241973876953125, 2.879789113998413085, 0, 0, 0.991444587707519531, 0.130528271198272705, 600, 100, 1), -- Searing Gorge
(@OGUID + 1, 4149, 0, 1, 1, -6831.51904296875, -1161.396484375, 241.08917236328125, 2.652894020080566406, 0, 0, 0.970294952392578125, 0.241925001144409179, 600, 100, 1), -- Searing Gorge (The Cauldron)
(@OGUID + 2, 4149, 0, 1, 1, -6918.89404296875, -1412.95263671875, 256.107269287109375, -2.74016189575195312, 0, 0, -0.97992420196533203, 0.199370384216308593, 600, 100, 1), -- Searing Gorge (The Cauldron)
(@OGUID + 3, 4149, 0, 1, 1, -6666.43212890625, -716.58355712890625, 238.183807373046875, 5.270895957946777343, 0, 0, -0.48480892181396484, 0.87462007999420166, 600, 100, 1), -- Searing Gorge (Firewatch Ridge)
(@OGUID + 4, 4149, 0, 1, 1, -6636.22412109375, -650.601806640625, 241.740234375, 2.932138919830322265, 0, 0, 0.994521141052246093, 0.104535527527332305, 600, 100, 1), -- Searing Gorge (Firewatch Ridge)
(@OGUID + 5, 4149, 0, 1, 1, -6602.923828125, -1312.2518310546875, 208.7430267333984375, -0.855210542678833, 0, 0, -0.41469287872314453, 0.909961462020874023, 600, 100, 1), -- Searing Gorge (The Slag Pit)
(@OGUID + 6, 4149, 0, 1, 1, -6414.119140625, -1253.5128173828125, 180.9387969970703125, 1.431168079376220703, 0, 0, 0.656058311462402343, 0.754710197448730468, 600, 100, 1), -- Searing Gorge (The Slag Pit)
(@OGUID + 7, 4149, 0, 1, 1, -6469.96875, -1368.053466796875, 212.1066131591796875, -0.03490625321865081, 0, 0, -0.01745223999023437, 0.999847710132598876, 600, 100, 1); -- Searing Gorge (The Slag Pit)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (4149) AND `guid` IN (10031, 10093, 10157, 10163, 10204, 85727, 85728, 85874);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 5;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Searing Gorge - Chests'),
(@POOL + 1, 1, 'Searing Gorge (The Cauldron) - Chests'),
(@POOL + 2, 1, 'Searing Gorge (The Sea of Cinders) - Chests'),
(@POOL + 3, 1, 'Searing Gorge (Firewatch Ridge) - Chests'),
(@POOL + 4, 1, 'Searing Gorge (Grimesilt Dig Site) - Chests'),
(@POOL + 5, 1, 'Searing Gorge (The Slag Pit) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (10031, 10093, 10157, 10163, 10204, 85727, 85728, 85874) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 7;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(10031, @POOL + 0, 0, 'Searing Gorge - Solid Chest (4149)'),
(@OGUID + 0, @POOL + 0, 0, 'Searing Gorge - Solid Chest (4149)'),
(10093, @POOL + 1, 0, 'Searing Gorge (The Cauldron) - Solid Chest (4149)'),
(@OGUID + 1, @POOL + 1, 0, 'Searing Gorge (The Cauldron) - Solid Chest (4149)'),
(@OGUID + 2, @POOL + 1, 0, 'Searing Gorge (The Cauldron) - Solid Chest (4149)'),
(85727, @POOL + 1, 0, 'Searing Gorge (The Cauldron) - Solid Chest (4149)'),
(10163, @POOL + 2, 0, 'Searing Gorge (The Sea of Cinders) - Solid Chest (4149)'),
(10204, @POOL + 3, 0, 'Searing Gorge (Firewatch Ridge) - Solid Chest (4149)'),
(85728, @POOL + 3, 0, 'Searing Gorge (Firewatch Ridge) - Solid Chest (4149)'),
(@OGUID + 3, @POOL + 3, 0, 'Searing Gorge (Firewatch Ridge) - Solid Chest (4149)'),
(@OGUID + 4, @POOL + 3, 0, 'Searing Gorge (Firewatch Ridge) - Solid Chest (4149)'),
(85874, @POOL + 4, 0, 'Searing Gorge (Grimesilt Dig Site) - Solid Chest (4149)'),
(10157, @POOL + 5, 0, 'Searing Gorge (The Slag Pit) - Solid Chest (4149)'),
(@OGUID + 5, @POOL + 5, 0, 'Searing Gorge (The Slag Pit) - Solid Chest (4149)'),
(@OGUID + 6, @POOL + 5, 0, 'Searing Gorge (The Slag Pit) - Solid Chest (4149)'),
(@OGUID + 7, @POOL + 5, 0, 'Searing Gorge (The Slag Pit) - Solid Chest (4149)');

-- Silverpine Forest
SET @OGUID := 2525;
SET @POOL := 11834;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2849, 106319, 111095) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 29;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2849, 0, 1, 1, 805.33404541015625, 165.8776092529296875, 33.94956207275390625, 1.85004889965057373, 0, 0, 0.798635482788085937, 0.60181504487991333, 600, 100, 1), -- Silverpine Forest (The Dawning Isles)
(@OGUID + 1, 2849, 0, 1, 1, 389.708648681640625, 645.38702392578125, 35.16868972778320312, 3.892086982727050781, 0, 0, -0.93041706085205078, 0.366502493619918823, 600, 100, 1), -- Silverpine Forest
(@OGUID + 2, 2849, 0, 1, 1, 273.659942626953125, 741.95843505859375, 45.90227127075195312, 5.044002056121826171, 0, 0, -0.58070278167724609, 0.814115643501281738, 600, 100, 1), -- Silverpine Forest
(@OGUID + 3, 106319, 0, 1, 1, 981.95440673828125, 1425.0130615234375, 38.36185836791992187, 0.226892471313476562, 0, 0, 0.113203048706054687, 0.993571877479553222, 600, 100, 1), -- Silverpine Forest
(@OGUID + 4, 2849, 0, 1, 1, 999.3660888671875, 699.26544189453125, 53.82065200805664062, 1.029743075370788574, 0, 0, 0.492423057556152343, 0.870355963706970214, 600, 100, 1), -- Silverpine Forest (Fenris Keep)
(@OGUID + 5, 2849, 0, 1, 1, 1007.4879150390625, 686.359619140625, 53.81806182861328125, 0.977383077144622802, 0, 0, 0.469470977783203125, 0.882947921752929687, 600, 100, 1), -- Silverpine Forest (Fenris Keep)
(@OGUID + 6, 2849, 0, 1, 1, 1024, 727.992, 59.3686, 0.733038, 0, 0, 0.358368, 0.93358, 600, 100, 1), -- Silverpine Forest (Fenris Keep)
(@OGUID + 7, 2849, 0, 1, 1, 987.957, 600.792, 54.9516, 2.56563, 0, 0, 0.958819, 0.284016, 600, 100, 1), -- Silverpine Forest (Fenris Keep)
(@OGUID + 8, 2849, 0, 1, 1, 1008.09808349609375, 689.7803955078125, 60.97503662109375, 5.532694816589355468, 0, 0, -0.3665008544921875, 0.93041771650314331, 600, 100, 1), -- Silverpine Forest (Fenris Keep)
(@OGUID + 9, 106319, 0, 1, 1, -437.123809814453125, 1549.4605712890625, 18.52113914489746093, -2.05948829650878906, 0, 0, -0.85716724395751953, 0.515038192272186279, 600, 100, 1), -- Silverpine Forest (Pyrewood Village)
(@OGUID + 10, 106319, 0, 1, 1, -336.078887939453125, 1516.017578125, 16.83087158203125, 5.078907966613769531, 0, 0, -0.56640625, 0.824126183986663818, 600, 100, 1), -- Silverpine Forest (Pyrewood Village)
(@OGUID + 11, 106319, 0, 1, 1, 1158.051025390625, 965.70880126953125, 32.30141448974609375, 3.071766138076782226, 0, 0, 0.999390602111816406, 0.034906134009361267, 600, 100, 1), -- Silverpine Forest (The Shining Strand)
(@OGUID + 12, 106319, 0, 1, 1, 1175.9644775390625, 931.9490966796875, 33.08832168579101562, 3.892086982727050781, 0, 0, -0.93041706085205078, 0.366502493619918823, 600, 100, 1), -- Silverpine Forest (The Shining Strand)
(@OGUID + 13, 106319, 0, 1, 1, 1208.58837890625, 896.66546630859375, 33.41742324829101562, 2.617989301681518554, 0, 0, 0.965925216674804687, 0.258821308612823486, 600, 100, 1), -- Silverpine Forest (The Shining Strand)
(@OGUID + 14, 106319, 0, 1, 1, 844.72674560546875, 1920.26220703125, -4.62496805191040039, 2.44346022605895996, 0, 0, 0.939692497253417968, 0.34202045202255249, 600, 100, 1), -- Silverpine Forest (North Tide's Hollow)
(@OGUID + 15, 106319, 0, 1, 1, 983.86004638671875, 1199.850341796875, 48.46821975708007812, 0.680676698684692382, 0, 0, 0.333806037902832031, 0.942641794681549072, 600, 100, 1), -- Silverpine Forest (Valgan's Field)
(@OGUID + 16, 106319, 0, 1, 1, 875.37152099609375, 1241.39599609375, 46.95807647705078125, -0.64577168226242065, 0, 0, -0.31730461120605468, 0.948323667049407958, 600, 100, 1), -- Silverpine Forest (Valgan's Field)
(@OGUID + 17, 106319, 0, 1, 1, 874.6812744140625, 1237.9603271484375, 52.60155868530273437, 6.003933906555175781, 0, 0, -0.13917255401611328, 0.990268170833587646, 600, 100, 1), -- Silverpine Forest (Valgan's Field)
(@OGUID + 18, 106319, 0, 1, 1, 996.03790283203125, 1571.19384765625, 28.78420639038085937, 1.117009282112121582, 0, 0, 0.529918670654296875, 0.84804844856262207, 600, 100, 1), -- Silverpine Forest (The Dead Field)
(@OGUID + 19, 106319, 0, 1, 1, 1007.3582763671875, 1566.836181640625, 28.985595703125, 1.32644820213317871, 0, 0, 0.615660667419433593, 0.788011372089385986, 600, 100, 1), -- Silverpine Forest (The Dead Field)
(@OGUID + 20, 106319, 0, 1, 1, 1036.5247802734375, 1620.6353759765625, 25.10193061828613281, 0.820303261280059814, 0, 0, 0.398748397827148437, 0.917060375213623046, 600, 100, 1), -- Silverpine Forest (The Dead Field)
(@OGUID + 21, 106319, 0, 1, 1, 110.101226806640625, 1446.4892578125, 114.6960601806640625, 4.869470596313476562, 0, 0, -0.64944744110107421, 0.760406434535980224, 600, 100, 1), -- Silverpine Forest (Olsen's Farthing)
(@OGUID + 22, 111095, 0, 1, 1, 62.70822525024414062, 789.3524169921875, 64.04370880126953125, 2.426007747650146484, 0, 0, 0.936672210693359375, 0.350207358598709106, 600, 100, 1), -- Silverpine Forest (Ambermill)
(@OGUID + 23, 111095, 0, 1, 1, 73.66135406494140625, 767.8790283203125, 63.64390182495117187, 4.886923789978027343, 0, 0, -0.64278697967529296, 0.766044974327087402, 600, 100, 1), -- Silverpine Forest (Ambermill)
(@OGUID + 24, 111095, 0, 1, 1, -83.420684814453125, 802.1358642578125, 63.78153610229492187, 5.323255538940429687, 0, 0, -0.46174812316894531, 0.887011110782623291, 600, 100, 1), -- Silverpine Forest (Ambermill)
(@OGUID + 25, 111095, 0, 1, 1, -71.463653564453125, 808.97296142578125, 64.887786865234375, 3.141592741012573242, 0, 0, -1, 0, 600, 100, 1), -- Silverpine Forest (Ambermill)
(@OGUID + 26, 111095, 0, 1, 1, 38.34429168701171875, 792.11175537109375, 64.94594573974609375, 6.161012649536132812, 0, 0, -0.06104850769042968, 0.998134791851043701, 600, 100, 1), -- Silverpine Forest (Ambermill)
(@OGUID + 27, 111095, 0, 1, 1, -151.099929809570312, 799.0704345703125, 63.90385055541992187, 1.972219824790954589, 0, 0, 0.83388519287109375, 0.55193793773651123, 600, 100, 1), -- Silverpine Forest (Ambermill)
(@OGUID + 28, 2849, 0, 1, 1, -348.764, 949.185, 129.781, 0.767944, 0, 0, 0.374606, 0.927184, 600, 100, 1), -- Silverpine Forest (Beren's Peril)
(@OGUID + 29, 111095, 0, 1, 1, -470.033111572265625, 826.4217529296875, 96.82477569580078125, 5.672322273254394531, 0, 0, -0.3007049560546875, 0.953717231750488281, 600, 100, 1); -- Silverpine Forest (Beren's Peril)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2849, 106319, 111095) AND `guid` IN (35436, 35447, 35449, 35481, 35483, 35484, 35487, 35489, 35569, 42067, 42068, 42069, 42077, 42957, 85775, 85776, 85806, 85819, 85884, 85888);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 10;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Silverpine Forest (The Dawning Isles) - Chests'),
(@POOL + 1, 1, 'Silverpine Forest - Chests'),
(@POOL + 2, 1, 'Silverpine Forest (Fenris Keep) - Chests'),
(@POOL + 3, 1, 'Silverpine Forest (Pyrewood Village) - Chests'),
(@POOL + 4, 1, 'Silverpine Forest (The Shining Strand) - Chests'),
(@POOL + 5, 1, 'Silverpine Forest (North Tide''s Hollow) - Chests'),
(@POOL + 6, 1, 'Silverpine Forest (Valgan''s Field) - Chests'),
(@POOL + 7, 1, 'Silverpine Forest (The Dead Field) - Chests'),
(@POOL + 8, 1, 'Silverpine Forest (Olsen''s Farthing) - Chests'),
(@POOL + 9, 1, 'Silverpine Forest (Ambermill) - Chests'),
(@POOL + 10, 1, 'Silverpine Forest (Beren''s Peril) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (35436, 35447, 35449, 35481, 35483, 35484, 35487, 35489, 35569, 42067, 42068, 42069, 42077, 42957, 85775, 85776, 85806, 85819, 85884, 85888) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 29;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(35436, @POOL + 0, 0, 'Silverpine Forest (The Dawning Isles) - Battered Chest (2849)'),
(@OGUID + 0, @POOL + 0, 0, 'Silverpine Forest (The Dawning Isles) - Battered Chest (2849)'),
(35447, @POOL + 1, 0, 'Silverpine Forest - Battered Chest (2849)'),
(@OGUID + 1, @POOL + 1, 0, 'Silverpine Forest - Battered Chest (2849)'),
(@OGUID + 2, @POOL + 1, 0, 'Silverpine Forest - Battered Chest (2849)'),
(@OGUID + 3, @POOL + 1, 0, 'Silverpine Forest - Battered Chest (106319)'),
(35484, @POOL + 2, 0, 'Silverpine Forest (Fenris Keep) - Battered Chest (2849)'),
(35487, @POOL + 2, 0, 'Silverpine Forest (Fenris Keep) - Battered Chest (2849)'),
(@OGUID + 4, @POOL + 2, 0, 'Silverpine Forest (Fenris Keep) - Battered Chest (2849)'),
(@OGUID + 5, @POOL + 2, 0, 'Silverpine Forest (Fenris Keep) - Battered Chest (2849)'),
(@OGUID + 6, @POOL + 2, 0, 'Silverpine Forest (Fenris Keep) - Battered Chest (2849)'),
(@OGUID + 7, @POOL + 2, 0, 'Silverpine Forest (Fenris Keep) - Battered Chest (2849)'),
(@OGUID + 8, @POOL + 2, 0, 'Silverpine Forest (Fenris Keep) - Battered Chest (2849)'),
(35483, @POOL + 3, 0, 'Silverpine Forest (Pyrewood Village) - Battered Chest (106319)'),
(@OGUID + 9, @POOL + 3, 0, 'Silverpine Forest (Pyrewood Village) - Battered Chest (106319)'),
(85819, @POOL + 3, 0, 'Silverpine Forest (Pyrewood Village) - Battered Chest (106319)'),
(@OGUID + 10, @POOL + 3, 0, 'Silverpine Forest (Pyrewood Village) - Battered Chest (106319)'),
(35569, @POOL + 4, 0, 'Silverpine Forest (The Shining Strand) - Battered Chest (106319)'),
(85884, @POOL + 4, 0, 'Silverpine Forest (The Shining Strand) - Battered Chest (106319)'),
(85888, @POOL + 4, 0, 'Silverpine Forest (The Shining Strand) - Battered Chest (106319)'),
(@OGUID + 11, @POOL + 4, 0, 'Silverpine Forest (The Shining Strand) - Battered Chest (106319)'),
(@OGUID + 12, @POOL + 4, 0, 'Silverpine Forest (The Shining Strand) - Battered Chest (106319)'),
(@OGUID + 13, @POOL + 4, 0, 'Silverpine Forest (The Shining Strand) - Battered Chest (106319)'),
(42067, @POOL + 5, 0, 'Silverpine Forest (North Tide''s Hollow) - Battered Chest (106319)'),
(@OGUID + 14, @POOL + 5, 0, 'Silverpine Forest (North Tide''s Hollow) - Battered Chest (106319)'),
(42068, @POOL + 6, 0, 'Silverpine Forest (Valgan''s Field) - Battered Chest (106319)'),
(42077, @POOL + 6, 0, 'Silverpine Forest (Valgan''s Field) - Battered Chest (106319)'),
(@OGUID + 15, @POOL + 6, 0, 'Silverpine Forest (Valgan''s Field) - Battered Chest (106319)'),
(@OGUID + 16, @POOL + 6, 0, 'Silverpine Forest (Valgan''s Field) - Battered Chest (106319)'),
(@OGUID + 17, @POOL + 6, 0, 'Silverpine Forest (Valgan''s Field) - Battered Chest (106319)'),
(42069, @POOL + 7, 0, 'Silverpine Forest (The Dead Field) - Battered Chest (106319)'),
(85775, @POOL + 7, 0, 'Silverpine Forest (The Dead Field) - Battered Chest (106319)'),
(@OGUID + 18, @POOL + 7, 0, 'Silverpine Forest (The Dead Field) - Battered Chest (106319)'),
(@OGUID + 19, @POOL + 7, 0, 'Silverpine Forest (The Dead Field) - Battered Chest (106319)'),
(@OGUID + 20, @POOL + 7, 0, 'Silverpine Forest (The Dead Field) - Battered Chest (106319)'),
(42957, @POOL + 8, 0, 'Silverpine Forest (Olsen''s Farthing) - Battered Chest (106319)'),
(85776, @POOL + 8, 0, 'Silverpine Forest (Olsen''s Farthing) - Battered Chest (106319)'),
(@OGUID + 21, @POOL + 8, 0, 'Silverpine Forest (Olsen''s Farthing) - Battered Chest (106319)'),
(35449, @POOL + 9, 0, 'Silverpine Forest (Ambermill) - Tattered Chest (111095)'),
(35481, @POOL + 9, 0, 'Silverpine Forest (Ambermill) - Tattered Chest (111095)'),
(35489, @POOL + 9, 0, 'Silverpine Forest (Ambermill) - Tattered Chest (111095)'),
(85806, @POOL + 9, 0, 'Silverpine Forest (Ambermill) - Tattered Chest (111095)'),
(@OGUID + 22, @POOL + 9, 0, 'Silverpine Forest (Ambermill) - Tattered Chest (111095)'),
(@OGUID + 23, @POOL + 9, 0, 'Silverpine Forest (Ambermill) - Tattered Chest (111095)'),
(@OGUID + 24, @POOL + 9, 0, 'Silverpine Forest (Ambermill) - Tattered Chest (111095)'),
(@OGUID + 25, @POOL + 9, 0, 'Silverpine Forest (Ambermill) - Tattered Chest (111095)'),
(@OGUID + 26, @POOL + 9, 0, 'Silverpine Forest (Ambermill) - Tattered Chest (111095)'),
(@OGUID + 27, @POOL + 9, 0, 'Silverpine Forest (Ambermill) - Tattered Chest (111095)'),
(@OGUID + 28, @POOL + 10, 0, 'Silverpine Forest (Beren''s Peril) - Battered Chest (2849)'),
(@OGUID + 29, @POOL + 10, 0, 'Silverpine Forest (Beren''s Peril) - Tattered Chest (111095)');

-- Stranglethorn Vale
SET @OGUID := 5515;
SET @POOL := 11845;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2855, 2857, 4149) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 28;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2855, 0, 1, 1, -11993.81640625, -521.21270751953125, 11.96822834014892578, -2.1118481159210205, 0, 0, -0.87035560607910156, 0.492423713207244873, 600, 100, 1), -- Stranglethorn Vale (Venture Co. Base Camp)
(@OGUID + 1, 2855, 0, 1, 1, -11596.3173828125, -614.14019775390625, 28.35975265502929687, -0.78539681434631347, 0, 0, -0.38268280029296875, 0.923879802227020263, 600, 100, 1), -- Stranglethorn Vale (Kurzen's Compound)
(@OGUID + 2, 2855, 0, 1, 1, -11640.30078125, -628.34356689453125, 31.461669921875, -1.81514191627502441, 0, 0, -0.7880105972290039, 0.615661680698394775, 600, 100, 1), -- Stranglethorn Vale (Kurzen's Compound)
(@OGUID + 3, 2857, 0, 1, 1, -11508.3818359375, 737.0123291015625, 61.41164016723632812, -2.51327395439147949, 0, 0, -0.95105648040771484, 0.309017121791839599, 600, 100, 1), -- Stranglethorn Vale (Ruins of Zul'Kunda)
(@OGUID + 4, 4149, 0, 1, 1, -13085.578125, -608.2381591796875, 54.72993850708007812, 0.122172988951206207, 0, 0, 0.061048507690429687, 0.998134791851043701, 600, 100, 1), -- Stranglethorn Vale (Ruins of Zul'Mamwe)
(@OGUID + 5, 4149, 0, 1, 1, -12938.68359375, -636.27325439453125, 53.28726577758789062, 2.687806606292724609, 0, 0, 0.974370002746582031, 0.224951311945915222, 600, 100, 1), -- Stranglethorn Vale (Ruins of Zul'Mamwe)
(@OGUID + 6, 4149, 0, 1, 1, -14607.9150390625, 335.261016845703125, 2.355026960372924804, -1.01228940486907958, 0, 0, -0.48480892181396484, 0.87462007999420166, 600, 100, 1), -- Stranglethorn Vale (Wild Shore)
(@OGUID + 7, 4149, 0, 1, 1, -14874.5126953125, 304.620452880859375, 0.425161987543106079, 0.174532115459442138, 0, 0, 0.087155342102050781, 0.996194720268249511, 600, 100, 1), -- Stranglethorn Vale (Wild Shore)
(@OGUID + 8, 4149, 0, 1, 1, -14920.6923828125, 68.78440093994140625, 0.245400995016098022, 1.570795774459838867, 0, 0, 0.707106590270996093, 0.707106947898864746, 600, 100, 1), -- Stranglethorn Vale (Wild Shore)
(@OGUID + 9, 4149, 0, 1, 1, -14977.5068359375, 262.128326416015625, 0.234813004732131958, 1.535889506340026855, 0, 0, 0.694658279418945312, 0.719339847564697265, 600, 100, 1), -- Stranglethorn Vale (Wild Shore)
(@OGUID + 10, 4149, 0, 1, 1, -14855.5380859375, 71.813262939453125, 1.163422942161560058, 1.012289404869079589, 0, 0, 0.484808921813964843, 0.87462007999420166, 600, 100, 1), -- Stranglethorn Vale (Wild Shore)
(@OGUID + 11, 4149, 0, 1, 1, -14610.4033203125, -363.51953125, 7.132303237915039062, 0.052359882742166519, 0, 0, 0.026176949962973594, 0.999657332897186279, 600, 100, 1), -- Stranglethorn Vale (Jaguero Isle)
(@OGUID + 12, 4149, 0, 1, 1, -14812.890625, -373.3507080078125, 6.514838218688964843, 1.134462952613830566, 0, 0, 0.537299156188964843, 0.843391716480255126, 600, 100, 1), -- Stranglethorn Vale (Jaguero Isle)
(@OGUID + 13, 4149, 0, 1, 1, -14595.4, -244.479, 24.9781, 3.45576, 0, 0, -0.987688, 0.156436, 600, 100, 1), -- Stranglethorn Vale (Jaguero Isle)
(@OGUID + 14, 4149, 0, 1, 1, -12386.1650390625, -1068.3531494140625, 3.540673017501831054, 0.61086350679397583, 0, 0, 0.3007049560546875, 0.953717231750488281, 600, 100, 1), -- Stranglethorn Vale (Mosh'Ogg Ogre Mound)
(@OGUID + 15, 4149, 0, 1, 1, -13141.333984375, -471.35894775390625, 53.06971359252929687, 0.733038246631622314, 0, 0, 0.358367919921875, 0.933580458164215087, 600, 100, 1), -- Stranglethorn Vale
(@OGUID + 16, 4149, 0, 1, 1, -13062.8408203125, -466.431976318359375, 44.75419235229492187, 1.570795774459838867, 0, 0, 0.707106590270996093, 0.707106947898864746, 600, 100, 1), -- Stranglethorn Vale
(@OGUID + 17, 4149, 0, 1, 1, -13214.361328125, -485.175445556640625, 4.630559921264648437, -1.65806186199188232, 0, 0, -0.73727703094482421, 0.67559051513671875, 600, 100, 1), -- Stranglethorn Vale (Crystalvein Mine)
(@OGUID + 18, 4149, 0, 1, 1, -13180.3349609375, -545.58953857421875, 4.642487049102783203, -2.9844982624053955, 0, 0, -0.99691677093505859, 0.078466430306434631, 600, 100, 1), -- Stranglethorn Vale (Crystalvein Mine)
(@OGUID + 19, 2855, 0, 1, 1, -12432.5087890625, 613.9686279296875, -100.411651611328125, -2.3910982608795166, 0, 0, -0.93041706085205078, 0.366502493619918823, 600, 100, 1), -- Stranglethorn Vale (The Vile Reef)
(@OGUID + 20, 2855, 0, 1, 1, -12148.2373046875, 626.384765625, -70.0408401489257812, 2.862335443496704101, 0, 0, 0.990267753601074218, 0.139175355434417724, 600, 100, 1), -- Stranglethorn Vale (The Vile Reef)
(@OGUID + 21, 2855, 0, 1, 1, -12223.6748046875, 665.63079833984375, -70.008575439453125, 4.415683269500732421, 0, 0, -0.80385684967041015, 0.594822824001312255, 600, 100, 1), -- Stranglethorn Vale (The Vile Reef)
(@OGUID + 22, 2857, 0, 1, 1, -12500.744140625, -138.633468627929687, 14.22709178924560546, -1.9198615550994873, 0, 0, -0.81915187835693359, 0.573576688766479492, 600, 100, 1), -- Stranglethorn Vale (Mizjah Ruins)
(@OGUID + 23, 2857, 0, 1, 1, -12479.0537109375, -178.102752685546875, 14.10621356964111328, 2.042035102844238281, 0, 0, 0.852640151977539062, 0.522498607635498046, 600, 100, 1), -- Stranglethorn Vale (Mizjah Ruins)
(@OGUID + 24, 2857, 0, 1, 1, -12682.8984375, -446.287017822265625, 32.59558868408203125, -2.3910982608795166, 0, 0, -0.93041706085205078, 0.366502493619918823, 600, 100, 1), -- Stranglethorn Vale (Ziata'jai Ruins)
(@OGUID + 25, 2857, 0, 1, 1, -11469.1005859375, -875.9122314453125, 36.38524246215820312, 2.129300594329833984, 0, 0, 0.874619483947753906, 0.484810054302215576, 600, 100, 1), -- Stranglethorn Vale (The Stockpile)
(@OGUID + 26, 2857, 0, 1, 1, -11504.671875, -945.7099609375, 29.22733497619628906, 1.134462952613830566, 0, 0, 0.537299156188964843, 0.843391716480255126, 600, 100, 1), -- Stranglethorn Vale (The Stockpile)
(@OGUID + 27, 2857, 0, 1, 1, -11401.2685546875, -788.46051025390625, 15.16980552673339843, -2.75761318206787109, 0, 0, -0.98162651062011718, 0.190812408924102783, 600, 100, 1), -- Stranglethorn Vale (The Stockpile)
(@OGUID + 28, 4149, 0, 1, 1, -13624.1728515625, -323.03375244140625, 9.131478309631347656, 2.495818138122558593, 0, 0, 0.948323249816894531, 0.317305892705917358, 600, 100, 1); -- Stranglethorn Vale (Ruins of Aboraz)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2855, 2857, 4149) AND `guid` IN (11651, 11676, 11691, 11693, 11695, 11704, 11806, 11970, 12048, 12049, 12054, 12119, 12157, 12169, 12185, 29256, 85693, 85694, 85695, 85696, 85708, 85711, 85723, 85724, 85725, 85726, 85730, 85732, 85860, 85873, 85875, 87384, 87388, 100069);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 22;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Stranglethorn Vale (Venture Co. Base Camp) - Chests'),
(@POOL + 1, 1, 'Stranglethorn Vale (Kurzen''s Compound) - Chests'),
(@POOL + 2, 1, 'Stranglethorn Vale (Ruins of Zul''Kunda) - Chests'),
(@POOL + 3, 1, 'Stranglethorn Vale (Kal''ai Ruins) - Chests'),
(@POOL + 4, 1, 'Stranglethorn Vale (Ruins of Zul''Mamwe) - Chests'),
(@POOL + 5, 1, 'Stranglethorn Vale (Wild Shore) - Chests'),
(@POOL + 6, 1, 'Stranglethorn Vale (Jaguero Isle) - Chests'),
(@POOL + 7, 1, 'Stranglethorn Vale (Mosh''Ogg Ogre Mound) - Chests'),
(@POOL + 8, 1, 'Stranglethorn Vale - Chests'),
(@POOL + 9, 1, 'Stranglethorn Vale (Ruins of Jubuwal) - Chests'),
(@POOL + 10, 1, 'Stranglethorn Vale (Nek''mani Wellspring) - Chests'),
(@POOL + 11, 1, 'Stranglethorn Vale (Crystalvein Mine) - Chests'),
(@POOL + 12, 1, 'Stranglethorn Vale (The Vile Reef) - Chests'),
(@POOL + 13, 1, 'Stranglethorn Vale (Mizjah Ruins) - Chests'),
(@POOL + 14, 1, 'Stranglethorn Vale (Ziata''jai Ruins) - Chests'),
(@POOL + 15, 1, 'Stranglethorn Vale (The Stockpile) - Chests'),
(@POOL + 16, 1, 'Stranglethorn Vale (Venture Co. Operations Center) - Chests'),
(@POOL + 17, 1, 'Stranglethorn Vale (Southern Savage Coast) - Chests'),
(@POOL + 18, 1, 'Stranglethorn Vale (Tkashi Ruins) - Chests'),
(@POOL + 19, 1, 'Stranglethorn Vale (Bal''lal Ruins) - Chests'),
(@POOL + 20, 1, 'Stranglethorn Vale (Zuuldaia Ruins) - Chests'),
(@POOL + 21, 1, 'Stranglethorn Vale (Balia''mah Ruins) - Chests'),
(@POOL + 22, 1, 'Stranglethorn Vale (Ruins of Aboraz) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (11651, 11676, 11691, 11693, 11695, 11704, 11806, 11970, 12048, 12049, 12054, 12119, 12157, 12169, 12185, 29256, 85693, 85694, 85695, 85696, 85708, 85711, 85723, 85724, 85725, 85726, 85730, 85732, 85860, 85873, 85875, 87384, 87388, 100069) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 28;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(11970, @POOL + 0, 0, 'Stranglethorn Vale (Venture Co. Base Camp) - Solid Chest (2855)'),
(@OGUID + 0, @POOL + 0, 0, 'Stranglethorn Vale (Venture Co. Base Camp) - Solid Chest (2855)'),
(12048, @POOL + 1, 0, 'Stranglethorn Vale (Kurzen''s Compound) - Solid Chest (2855)'),
(100069, @POOL + 1, 0, 'Stranglethorn Vale (Kurzen''s Compound) - Solid Chest (2855)'),
(@OGUID + 1, @POOL + 1, 0, 'Stranglethorn Vale (Kurzen''s Compound) - Solid Chest (2855)'),
(@OGUID + 2, @POOL + 1, 0, 'Stranglethorn Vale (Kurzen''s Compound) - Solid Chest (2855)'),
(12054, @POOL + 2, 0, 'Stranglethorn Vale (Ruins of Zul''Kunda) - Solid Chest (2855)'),
(11691, @POOL + 2, 0, 'Stranglethorn Vale (Ruins of Zul''Kunda) - Solid Chest (2857)'),
(@OGUID + 3, @POOL + 2, 0, 'Stranglethorn Vale (Ruins of Zul''Kunda) - Solid Chest (2857)'),
(85860, @POOL + 2, 0, 'Stranglethorn Vale (Ruins of Zul''Kunda) - Solid Chest (2857)'),
(12119, @POOL + 3, 0, 'Stranglethorn Vale (Kal''ai Ruins) - Solid Chest (2857)'),
(12169, @POOL + 4, 0, 'Stranglethorn Vale (Ruins of Zul''Mamwe) - Solid Chest (2857)'),
(11704, @POOL + 4, 0, 'Stranglethorn Vale (Ruins of Zul''Mamwe) - Solid Chest (4149)'),
(@OGUID + 4, @POOL + 4, 0, 'Stranglethorn Vale (Ruins of Zul''Mamwe) - Solid Chest (4149)'),
(@OGUID + 5, @POOL + 4, 0, 'Stranglethorn Vale (Ruins of Zul''Mamwe) - Solid Chest (4149)'),
(85732, @POOL + 4, 0, 'Stranglethorn Vale (Ruins of Zul''Mamwe) - Solid Chest (4149)'),
(11651, @POOL + 5, 0, 'Stranglethorn Vale (Wild Shore) - Solid Chest (4149)'),
(12157, @POOL + 5, 0, 'Stranglethorn Vale (Wild Shore) - Solid Chest (4149)'),
(@OGUID + 6, @POOL + 5, 0, 'Stranglethorn Vale (Wild Shore) - Solid Chest (4149)'),
(@OGUID + 7, @POOL + 5, 0, 'Stranglethorn Vale (Wild Shore) - Solid Chest (4149)'),
(@OGUID + 8, @POOL + 5, 0, 'Stranglethorn Vale (Wild Shore) - Solid Chest (4149)'),
(85730, @POOL + 5, 0, 'Stranglethorn Vale (Wild Shore) - Solid Chest (4149)'),
(@OGUID + 9, @POOL + 5, 0, 'Stranglethorn Vale (Wild Shore) - Solid Chest (4149)'),
(@OGUID + 10, @POOL + 5, 0, 'Stranglethorn Vale (Wild Shore) - Solid Chest (4149)'),
(11676, @POOL + 6, 0, 'Stranglethorn Vale (Jaguero Isle) - Solid Chest (4149)'),
(@OGUID + 11, @POOL + 6, 0, 'Stranglethorn Vale (Jaguero Isle) - Solid Chest (4149)'),
(@OGUID + 12, @POOL + 6, 0, 'Stranglethorn Vale (Jaguero Isle) - Solid Chest (4149)'),
(@OGUID + 13, @POOL + 6, 0, 'Stranglethorn Vale (Jaguero Isle) - Solid Chest (4149)'),
(11693, @POOL + 7, 0, 'Stranglethorn Vale (Mosh''Ogg Ogre Mound) - Solid Chest (4149)'),
(@OGUID + 14, @POOL + 7, 0, 'Stranglethorn Vale (Mosh''Ogg Ogre Mound) - Solid Chest (4149)'),
(85724, @POOL + 7, 0, 'Stranglethorn Vale (Mosh''Ogg Ogre Mound) - Solid Chest (4149)'),
(85875, @POOL + 7, 0, 'Stranglethorn Vale (Mosh''Ogg Ogre Mound) - Solid Chest (4149)'),
(85708, @POOL + 8, 0, 'Stranglethorn Vale - Solid Chest (2857)'),
(@OGUID + 15, @POOL + 8, 0, 'Stranglethorn Vale - Solid Chest (4149)'),
(87388, @POOL + 8, 0, 'Stranglethorn Vale - Solid Chest (4149)'),
(@OGUID + 16, @POOL + 8, 0, 'Stranglethorn Vale - Solid Chest (4149)'),
(11806, @POOL + 9, 0, 'Stranglethorn Vale (Ruins of Jubuwal) - Solid Chest (4149)'),
(85873, @POOL + 9, 0, 'Stranglethorn Vale (Ruins of Jubuwal) - Solid Chest (4149)'),
(12185, @POOL + 10, 0, 'Stranglethorn Vale (Nek''mani Wellspring) - Solid Chest (4149)'),
(85725, @POOL + 10, 0, 'Stranglethorn Vale (Nek''mani Wellspring) - Solid Chest (4149)'),
(11695, @POOL + 11, 0, 'Stranglethorn Vale (Crystalvein Mine) - Solid Chest (4149)'),
(29256, @POOL + 11, 0, 'Stranglethorn Vale (Crystalvein Mine) - Solid Chest (4149)'),
(@OGUID + 17, @POOL + 11, 0, 'Stranglethorn Vale (Crystalvein Mine) - Solid Chest (4149)'),
(@OGUID + 18, @POOL + 11, 0, 'Stranglethorn Vale (Crystalvein Mine) - Solid Chest (4149)'),
(@OGUID + 19, @POOL + 12, 0, 'Stranglethorn Vale (The Vile Reef) - Solid Chest (2855)'),
(@OGUID + 20, @POOL + 12, 0, 'Stranglethorn Vale (The Vile Reef) - Solid Chest (2855)'),
(85695, @POOL + 12, 0, 'Stranglethorn Vale (The Vile Reef) - Solid Chest (2855)'),
(@OGUID + 21, @POOL + 12, 0, 'Stranglethorn Vale (The Vile Reef) - Solid Chest (2855)'),
(@OGUID + 22, @POOL + 13, 0, 'Stranglethorn Vale (Mizjah Ruins) - Solid Chest (2857)'),
(@OGUID + 23, @POOL + 13, 0, 'Stranglethorn Vale (Mizjah Ruins) - Solid Chest (2857)'),
(@OGUID + 24, @POOL + 14, 0, 'Stranglethorn Vale (Ziata''jai Ruins) - Solid Chest (2857)'),
(12049, @POOL + 15, 0, 'Stranglethorn Vale (The Stockpile) - Solid Chest (2857)'),
(@OGUID + 25, @POOL + 15, 0, 'Stranglethorn Vale (The Stockpile) - Solid Chest (2857)'),
(@OGUID + 26, @POOL + 15, 0, 'Stranglethorn Vale (The Stockpile) - Solid Chest (2857)'),
(@OGUID + 27, @POOL + 15, 0, 'Stranglethorn Vale (The Stockpile) - Solid Chest (2857)'),
(85696, @POOL + 16, 0, 'Stranglethorn Vale (Venture Co. Operations Center) - Solid Chest (2855)'),
(85726, @POOL + 17, 0, 'Stranglethorn Vale (Southern Savage Coast) - Solid Chest (4149)'),
(85693, @POOL + 18, 0, 'Stranglethorn Vale (Tkashi Ruins) - Solid Chest (2855)'),
(85694, @POOL + 19, 0, 'Stranglethorn Vale (Bal''lal Ruins) - Solid Chest (2855)'),
(85711, @POOL + 20, 0, 'Stranglethorn Vale (Zuuldaia Ruins) - Solid Chest (2857)'),
(87384, @POOL + 21, 0, 'Stranglethorn Vale (Balia''mah Ruins) - Solid Chest (2857)'),
(85723, @POOL + 22, 0, 'Stranglethorn Vale (Ruins of Aboraz) - Solid Chest (4149)'),
(@OGUID + 28, @POOL + 22, 0, 'Stranglethorn Vale (Ruins of Aboraz) - Solid Chest (4149)');

-- Swamp of Sorrows
SET @OGUID := 2147;
SET @POOL := 11868;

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
(@OGUID + 15, 4149, 0, 1, 1, -10963.12109375, -3677.28076171875, 27.79, -2.16420578956604003, 0, 0, -0.88294696807861328, 0.469472706317901611, 600, 100, 1); -- Swamp of Sorrows (Stagalbog Cave)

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

-- Tirisfal Glades
SET @OGUID := 1348;
SET @POOL := 11874;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2843, 106318) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 9;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2843, 0, 1, 1, 1788.795166015625, 1345.5, 89.2825164794921875, 5.340708732604980468, 0, 0, -0.45398998260498046, 0.891006767749786376, 600, 100, 1), -- Tirisfal Glades (Deathknell)
(@OGUID + 1, 2843, 0, 1, 1, 2021.0799560546875, 1855.7900390625, 102.88600158691406, 4.557720184326172, 0, 0, 0.7596240043640137, -0.650363028049469, 600, 100, 1), -- Tirisfal Glades (Night Web's Hollow)
(@OGUID + 2, 2843, 0, 1, 1, 2036.5899658203125, 1916.5899658203125, 102.78299713134766, 6.23153018951416, 0, 0, 0.02582399919629097, -0.9996669888496399, 600, 100, 1), -- Tirisfal Glades (Night Web's Hollow)
(@OGUID + 3, 2843, 0, 1, 1, 2041.62890625, 1935.114990234375, 106.989837646484375, 4.677483558654785156, 0, 0, -0.71933937072753906, 0.694658815860748291, 600, 100, 1), -- Tirisfal Glades (Night Web's Hollow)
(@OGUID + 4, 106318, 0, 1, 1, 3026.86474609375, 373.430328369140625, -1.28391504287719726, 3.263772249221801757, 0, 0, -0.99813461303710937, 0.061051756143569946, 600, 100, 1), -- Tirisfal Glades (The North Coast)
(@OGUID + 5, 106318, 0, 1, 1, 2914.103515625, 377.418182373046875, 31.48216438293457031, 3.577930212020874023, 0, 0, -0.97629547119140625, 0.216442063450813293, 600, 100, 1), -- Tirisfal Glades (Garren's Haunt)
(@OGUID + 6, 106318, 0, 1, 1, 2762.719482421875, 788.5009765625, 114.366912841796875, 1.954769015312194824, 0, 0, 0.829037666320800781, 0.559192776679992675, 600, 100, 1), -- Tirisfal Glades (Agamand Mills)
(@OGUID + 7, 106318, 0, 1, 1, 3053.3974609375, 694.55792236328125, 66.45069122314453125, 2.391098499298095703, 0, 0, 0.930417060852050781, 0.366502493619918823, 600, 100, 1), -- Tirisfal Glades (Agamand Mills)
(@OGUID + 8, 106318, 0, 1, 1, 2155.44091796875, -510.988494873046875, 81.63901519775390625, -2.28637886047363281, 0, 0, -0.90996074676513671, 0.414694398641586303, 600, 100, 1), -- Tirisfal Glades (Crusader's Outpost)
(@OGUID + 9, 106318, 0, 1, 1, 2342.98876953125, 1319.2288818359375, 34.01108551025390625, 4.555310726165771484, 0, 0, -0.76040554046630859, 0.649448513984680175, 600, 100, 1); -- Tirisfal Glades (Solliden Farmstead)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2843, 106318) AND `guid` IN (45060, 45106, 45110, 45240, 45244, 45251, 45257, 85765, 85818, 85832, 85877, 85878);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 8;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Tirisfal Glades (Deathknell) - Chests'),
(@POOL + 1, 1, 'Tirisfal Glades (Night Web''s Hollow) - Chests'),
(@POOL + 2, 1, 'Tirisfal Glades (The North Coast) - Chests'),
(@POOL + 3, 1, 'Tirisfal Glades (Garren''s Haunt) - Chests'),
(@POOL + 4, 1, 'Tirisfal Glades (Agamand Mills) - Chests'),
(@POOL + 5, 1, 'Tirisfal Glades (Crusader''s Outpost) - Chests'),
(@POOL + 6, 1, 'Tirisfal Glades (Balnir Farmstead) - Chests'),
(@POOL + 7, 1, 'Tirisfal Glades (Whispering Shore) - Chests'),
(@POOL + 8, 1, 'Tirisfal Glades (Solliden Farmstead) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (45060, 45106, 45110, 45240, 45244, 45251, 45257, 85765, 85818, 85832, 85877, 85878) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 9;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(@OGUID + 0, @POOL + 0, 0, 'Tirisfal Glades (Deathknell) - Battered Chest (2843)'),
(85832, @POOL + 0, 0, 'Tirisfal Glades (Deathknell) - Battered Chest (2843)'),
(45106, @POOL + 0, 0, 'Tirisfal Glades (Deathknell) - Battered Chest (2843)'),
(85818, @POOL + 0, 0, 'Tirisfal Glades (Deathknell) - Battered Chest (2843)'),
(@OGUID + 1, @POOL + 1, 0, 'Tirisfal Glades (Night Web''s Hollow) - Battered Chest (2843)'),
(@OGUID + 2, @POOL + 1, 0, 'Tirisfal Glades (Night Web''s Hollow) - Battered Chest (2843)'),
(45110, @POOL + 1, 0, 'Tirisfal Glades (Night Web''s Hollow) - Battered Chest (2843)'),
(@OGUID + 3, @POOL + 1, 0, 'Tirisfal Glades (Night Web''s Hollow) - Battered Chest (2843)'),
(45060, @POOL + 2, 0, 'Tirisfal Glades (The North Coast) - Battered Chest (106318)'),
(@OGUID + 4, @POOL + 2, 0, 'Tirisfal Glades (The North Coast) - Battered Chest (106318)'),
(45244, @POOL + 3, 0, 'Tirisfal Glades (Garren''s Haunt) - Battered Chest (106318)'),
(@OGUID + 5, @POOL + 3, 0, 'Tirisfal Glades (Garren''s Haunt) - Battered Chest (106318)'),
(45257, @POOL + 4, 0, 'Tirisfal Glades (Agamand Mills) - Battered Chest (106318)'),
(85878, @POOL + 4, 0, 'Tirisfal Glades (Agamand Mills) - Battered Chest (106318)'),
(@OGUID + 6, @POOL + 4, 0, 'Tirisfal Glades (Agamand Mills) - Battered Chest (106318)'),
(@OGUID + 7, @POOL + 4, 0, 'Tirisfal Glades (Agamand Mills) - Battered Chest (106318)'),
(45240, @POOL + 5, 0, 'Tirisfal Glades (Crusader''s Outpost) - Battered Chest (106318)'),
(45251, @POOL + 5, 0, 'Tirisfal Glades (Crusader''s Outpost) - Battered Chest (106318)'),
(@OGUID + 8, @POOL + 5, 0, 'Tirisfal Glades (Crusader''s Outpost) - Battered Chest (106318)'),
(85765, @POOL + 6, 0, 'Tirisfal Glades (Balnir Farmstead) - Battered Chest (106318)'),
(85877, @POOL + 7, 0, 'Tirisfal Glades (Whispering Shore) - Battered Chest (106318)'),
(@OGUID + 9, @POOL + 8, 0, 'Tirisfal Glades (Solliden Farmstead) - Battered Chest (106318)');

-- Western Plaguelands
SET @OGUID := 5329;
SET @POOL := 11883;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (153453, 153463, 153468) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 10;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 153453, 0, 1, 1, 1271.732421875, -1386.6627197265625, 49.88219070434570312, -2.79251837730407714, 0, 0, -0.98480701446533203, 0.173652306199073791, 600, 100, 1), -- Western Plaguelands (Ruins of Andorhal)
(@OGUID + 1, 153453, 0, 1, 1, 1425.59228515625, -1697.2242431640625, 69.079254150390625, 0.820304811000823974, 0, 0, 0.398749083280563354, 0.917060077190399169, 600, 100, 1), -- Western Plaguelands (Ruins of Andorhal)
(@OGUID + 2, 153453, 0, 1, 1, 1459.3382568359375, -1589.0748291015625, 67.8359222412109375, 3.106686115264892578, 0, 0, 0.999847710132598876, 0.017452383413910865, 600, 100, 1), -- Western Plaguelands (Ruins of Andorhal)
(@OGUID + 3, 153453, 0, 1, 1, 2704.412841796875, -1942.5538330078125, 72.1500091552734375, 3.822272777557373046, 0, 0, -0.94264125823974609, 0.333807557821273803, 600, 100, 1), -- Western Plaguelands
(@OGUID + 4, 153463, 0, 1, 1, 2939.0185546875, -1376.044921875, 167.2373809814453125, -1.18682324886322021, 0, 0, -0.55919265747070312, 0.829037725925445556, 600, 100, 1), -- Western Plaguelands (Hearthglen)
(@OGUID + 5, 153463, 0, 1, 1, 2989.211669921875, -1601.66796875, 184.4490814208984375, 2.495818138122558593, 0, 0, 0.948323249816894531, 0.317305892705917358, 600, 100, 1), -- Western Plaguelands (Hearthglen)
(@OGUID + 6, 153463, 0, 1, 1, 2851.744873046875, -1403.158447265625, 148.906646728515625, 0.523597955703735351, 0, 0, 0.258818626403808593, 0.965925931930541992, 600, 100, 1), -- Western Plaguelands (Hearthglen)
(@OGUID + 7, 153468, 0, 1, 1, 2939.0185546875, -1376.044921875, 167.2373809814453125, -1.18682324886322021, 0, 0, -0.55919265747070312, 0.829037725925445556, 600, 100, 1), -- Western Plaguelands (Hearthglen)
(@OGUID + 8, 153468, 0, 1, 1, 2851.744873046875, -1403.158447265625, 148.906646728515625, 0.523597955703735351, 0, 0, 0.258818626403808593, 0.965925931930541992, 600, 100, 1), -- Western Plaguelands (Hearthglen)
(@OGUID + 9, 153453, 0, 1, 1, 1808.600341796875, -1214.37890625, 60.34270477294921875, -2.32128787040710449, 0, 0, 0.917060077190399169, -0.39874905347824096, 600, 100, 1), -- Western Plaguelands (Felstone Field)
(@OGUID + 10, 153453, 0, 1, 1, 1501.2369384765625, -1896.599853515625, 60.96014404296875, 2.356189966201782226, 0, 0, 0.923878669738769531, 0.38268551230430603, 600, 100, 1); -- Western Plaguelands (The Writhing Haunt)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (153453, 153468) AND `guid` IN (45484, 45485, 45486, 45488, 45492, 45548, 85789, 85899, 85900);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 7;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Western Plaguelands (Ruins of Andorhal) - Chests'),
(@POOL + 1, 1, 'Western Plaguelands (Gahrron''s Withering) - Chests'),
(@POOL + 2, 1, 'Western Plaguelands (Dalson''s Tears) - Chests'),
(@POOL + 3, 1, 'Western Plaguelands - Chests'),
(@POOL + 4, 1, 'Western Plaguelands (Hearthglen) - Chests'),
(@POOL + 5, 1, 'Western Plaguelands (Felstone Field) - Chests'),
(@POOL + 6, 1, 'Western Plaguelands (Northridge Lumber Camp) - Chests'),
(@POOL + 7, 1, 'Western Plaguelands (The Writhing Haunt) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (45484, 45485, 45486, 45488, 45492, 45548, 85789, 85899, 85900) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 10;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(45484, @POOL + 0, 0, 'Western Plaguelands (Ruins of Andorhal) - Solid Chest (153453)'),
(45492, @POOL + 0, 0, 'Western Plaguelands (Ruins of Andorhal) - Solid Chest (153453)'),
(@OGUID + 0, @POOL + 0, 0, 'Western Plaguelands (Ruins of Andorhal) - Solid Chest (153453)'),
(@OGUID + 1, @POOL + 0, 0, 'Western Plaguelands (Ruins of Andorhal) - Solid Chest (153453)'),
(@OGUID + 2, @POOL + 0, 0, 'Western Plaguelands (Ruins of Andorhal) - Solid Chest (153453)'),
(85789, @POOL + 0, 0, 'Western Plaguelands (Ruins of Andorhal) - Solid Chest (153453)'),
(45485, @POOL + 1, 0, 'Western Plaguelands (Gahrron''s Withering) - Solid Chest (153453)'),
(45488, @POOL + 2, 0, 'Western Plaguelands (Dalson''s Tears) - Solid Chest (153453)'),
(45548, @POOL + 3, 0, 'Western Plaguelands - Solid Chest (153453)'),
(@OGUID + 3, @POOL + 3, 0, 'Western Plaguelands - Solid Chest (153453)'),
(@OGUID + 4, @POOL + 4, 0, 'Western Plaguelands (Hearthglen) - Large Solid Chest (153463)'),
(@OGUID + 5, @POOL + 4, 0, 'Western Plaguelands (Hearthglen) - Large Solid Chest (153463)'),
(@OGUID + 6, @POOL + 4, 0, 'Western Plaguelands (Hearthglen) - Large Solid Chest (153463)'),
(@OGUID + 7, @POOL + 4, 0, 'Western Plaguelands (Hearthglen) - Large Mithril Bound Chest (153468)'),
(45486, @POOL + 4, 0, 'Western Plaguelands (Hearthglen) - Large Mithril Bound Chest (153468)'),
(@OGUID + 8, @POOL + 4, 0, 'Western Plaguelands (Hearthglen) - Large Mithril Bound Chest (153468)'),
(@OGUID + 9, @POOL + 5, 0, 'Western Plaguelands (Felstone Field) - Solid Chest (153453)'),
(85900, @POOL + 5, 0, 'Western Plaguelands (Felstone Field) - Solid Chest (153453)'),
(85899, @POOL + 6, 0, 'Western Plaguelands (Northridge Lumber Camp) - Solid Chest (153453)'),
(@OGUID + 10, @POOL + 7, 0, 'Western Plaguelands (The Writhing Haunt) - Solid Chest (153453)');

-- Westfall
SET @OGUID := 2796;
SET @POOL := 11891;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2849, 106319) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 26;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2849, 0, 1, 1, -11243.3, 1160.75, 89.0316, 2.02458, 0, 0, 0.848047, 0.529921, 600, 100, 1), -- Westfall (The Dagger Hills)
(@OGUID + 1, 2849, 0, 1, 1, -11033.6962890625, 1035.866455078125, 36.83147811889648437, 1.239183306694030761, 0, 0, 0.580702781677246093, 0.814115643501281738, 600, 100, 1), -- Westfall (The Dust Plains)
(@OGUID + 2, 2849, 0, 1, 1, -11138.796875, 1047.61328125, 34.5638275146484375, -1.98967242240905761, 0, 0, -0.8386697769165039, 0.544640243053436279, 600, 100, 1), -- Westfall (The Dust Plains)
(@OGUID + 3, 106319, 0, 1, 1, -11043.8837890625, 1426.5875244140625, 44.35968780517578125, -0.05235888436436653, 0, 0, -0.02617645263671875, 0.999657332897186279, 600, 100, 1), -- Westfall (Moonbrook)
(@OGUID + 4, 106319, 0, 1, 1, -11039.1064453125, 1460.1746826171875, 45.3210601806640625, -2.58308076858520507, 0, 0, -0.96126079559326171, 0.275640487670898437, 600, 100, 1), -- Westfall (Moonbrook)
(@OGUID + 5, 106319, 0, 1, 1, -10469.66015625, 1997.0379638671875, 8.384447097778320312, 4.677483558654785156, 0, 0, -0.71933937072753906, 0.694658815860748291, 600, 100, 1), -- Westfall (Gold Coast Quarry)
(@OGUID + 6, 106319, 0, 1, 1, -10430.5, 1929.7506103515625, 9.439476966857910156, 0.08726600557565689, 0, 0, 0.043619155883789062, 0.999048233032226562, 600, 100, 1), -- Westfall (Gold Coast Quarry)
(@OGUID + 7, 106319, 0, 1, 1, -10557.6787109375, 1990.0125732421875, -14.080780029296875, -3.03683829307556152, 0, 0, -0.99862861633300781, 0.052353221923112869, 600, 100, 1), -- Westfall (Gold Coast Quarry)
(@OGUID + 8, 106319, 0, 1, 1, -10537.48828125, 1995.8863525390625, -8.45718860626220703, 1.727874636650085449, 0, 0, 0.760405540466308593, 0.649448513984680175, 600, 100, 1), -- Westfall (Gold Coast Quarry)
(@OGUID + 9, 106319, 0, 1, 1, -10504.37890625, 1980.7301025390625, 10.77822780609130859, -1.15191638469696044, 0, 0, -0.54463863372802734, 0.838670849800109863, 600, 100, 1), -- Westfall (Gold Coast Quarry)
(@OGUID + 10, 106319, 0, 1, 1, -9847.326171875, 1409.700927734375, 38.832183837890625, -0.36651757359504699, 0, 0, -0.18223476409912109, 0.98325502872467041, 600, 100, 1), -- Westfall (Jangolode Mine)
(@OGUID + 11, 106319, 0, 1, 1, -9884.876953125, 1423.3138427734375, 39.9256591796875, 3.054326534271240234, 0, 0, 0.999048233032226562, 0.043619260191917419, 600, 100, 1), -- Westfall (Jangolode Mine)
(@OGUID + 12, 106319, 0, 1, 1, -10499.95703125, 1330.484375, 42.56850051879882812, -0.62831687927246093, 0, 0, -0.30901622772216796, 0.95105677843093872, 600, 100, 1), -- Westfall
(@OGUID + 13, 106319, 0, 1, 1, -10355.666015625, 1563.4036865234375, 41.759796142578125, 1.099556446075439453, 0, 0, 0.522498130798339843, 0.852640450000762939, 600, 100, 1), -- Westfall
(@OGUID + 14, 106319, 0, 1, 1, -10204.185546875, 1181.1656494140625, 37.54426193237304687, 0.645771682262420654, 0, 0, 0.317304611206054687, 0.948323667049407958, 600, 100, 1), -- Westfall
(@OGUID + 15, 106319, 0, 1, 1, -10300.4453125, 1402.6895751953125, 40.15492630004882812, 0.087265998125076293, 0, 0, 0.043619155883789062, 0.999048233032226562, 600, 100, 1), -- Westfall
(@OGUID + 16, 2849, 0, 1, 1, -11398.572265625, 1801.28125, 7.460518836975097656, 0, 0, 0, 0, 1, 600, 100, 1), -- Westfall (Longshore)
(@OGUID + 17, 106319, 0, 1, 1, -9579.9296875, 1445.7095947265625, 0.42791798710823059, -1.62315571308135986, 0, 0, -0.72537422180175781, 0.688354730606079101, 600, 100, 1), -- Westfall (Longshore)
(@OGUID + 18, 106319, 0, 1, 1, -9685.099609375, 1525.8175048828125, 13.34247112274169921, -0.45378503203392028, 0, 0, -0.22495079040527343, 0.974370121955871582, 600, 100, 1), -- Westfall (Longshore)
(@OGUID + 19, 106319, 0, 1, 1, -9576.98828125, 1069.086669921875, 1.296478033065795898, 1.710421562194824218, 0, 0, 0.754709243774414062, 0.656059443950653076, 600, 100, 1), -- Westfall (Longshore)
(@OGUID + 20, 106319, 0, 1, 1, -10720.4931640625, 1851.1121826171875, 34.37743377685546875, 1.186823248863220214, 0, 0, 0.559192657470703125, 0.829037725925445556, 600, 100, 1), -- Westfall (Alexston Farmstead)
(@OGUID + 21, 106319, 0, 1, 1, -9845.5009765625, 1040.1932373046875, 34.01093292236328125, -2.33873963356018066, 0, 0, -0.92050457000732421, 0.3907318115234375, 600, 100, 1), -- Westfall (The Jansen Stead)
(@OGUID + 22, 106319, 0, 1, 1, -9711.9736328125, 1043.75634765625, 35.49187469482421875, -0.50614458322525024, 0, 0, -0.25037956237792968, 0.968147754669189453, 600, 100, 1), -- Westfall (The Jansen Stead)
(@OGUID + 23, 106319, 0, 1, 1, -10820.53515625, 1320.304443359375, 34.28934478759765625, 2.949595451354980468, 0, 0, 0.995395660400390625, 0.095851235091686248, 600, 100, 1), -- Westfall (Stendel's Pond)
(@OGUID + 24, 2849, 0, 1, 1, -11186.4619140625, 1471.1630859375, 15.01102161407470703, -3.12412333488464355, 0, 0, -0.99996185302734375, 0.008734640665352344, 600, 100, 1), -- Westfall (The Deadmines)
(@OGUID + 25, 2849, 0, 1, 1, -11281.1884765625, 1515.82470703125, 37.9020538330078125, 1.308995485305786132, 0, 0, 0.608760833740234375, 0.793353796005249023, 600, 100, 1), -- Westfall (The Deadmines)
(@OGUID + 26, 2849, 0, 1, 1, -11325.4267578125, 1566.37109375, 26.49096107482910156, -3.08918333053588867, 0, 0, -0.99965667724609375, 0.026201646775007247, 600, 100, 1); -- Westfall (The Deadmines)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2849, 106319) AND `guid` IN (42680, 42681, 42684, 42718, 42719, 42734, 42736, 42738, 42739, 42748, 42749, 42788, 85773, 85774, 85828, 85887, 85889, 87391);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 12;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Westfall (The Dagger Hills) - Chests'),
(@POOL + 1, 1, 'Westfall (The Dust Plains) - Chests'),
(@POOL + 2, 1, 'Westfall (Moonbrook) - Chests'),
(@POOL + 3, 1, 'Westfall (Gold Coast Quarry) - Chests'),
(@POOL + 4, 1, 'Westfall (Jangolode Mine) - Chests'),
(@POOL + 5, 1, 'Westfall - Chests'),
(@POOL + 6, 1, 'Westfall (The Dead Acre) - Chests'),
(@POOL + 7, 1, 'Westfall (Longshore) - Chests'),
(@POOL + 8, 1, 'Westfall (Alexston Farmstead) - Chests'),
(@POOL + 9, 1, 'Westfall (The Jansen Stead) - Chests'),
(@POOL + 10, 1, 'Westfall (Stendel''s Pond) - Chests'),
(@POOL + 11, 1, 'Westfall (The Deadmines - Defias Hideout) - Chests'),
(@POOL + 12, 1, 'Westfall (The Deadmines) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (42680, 42681, 42684, 42718, 42719, 42734, 42736, 42738, 42739, 42748, 42749, 42788, 85773, 85774, 85828, 85887, 85889, 87391) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 26;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(42684, @POOL + 0, 0, 'Westfall (The Dagger Hills) - Battered Chest (2849)'),
(@OGUID + 0, @POOL + 0, 0, 'Westfall (The Dagger Hills) - Battered Chest (2849)'),
(@OGUID + 1, @POOL + 1, 0, 'Westfall (The Dust Plains) - Battered Chest (2849)'),
(42734, @POOL + 1, 0, 'Westfall (The Dust Plains) - Battered Chest (2849)'),
(@OGUID + 2, @POOL + 1, 0, 'Westfall (The Dust Plains) - Battered Chest (2849)'),
(42738, @POOL + 2, 0, 'Westfall (Moonbrook) - Battered Chest (106319)'),
(@OGUID + 3, @POOL + 2, 0, 'Westfall (Moonbrook) - Battered Chest (106319)'),
(85773, @POOL + 2, 0, 'Westfall (Moonbrook) - Battered Chest (106319)'),
(85889, @POOL + 2, 0, 'Westfall (Moonbrook) - Battered Chest (106319)'),
(@OGUID + 4, @POOL + 2, 0, 'Westfall (Moonbrook) - Battered Chest (106319)'),
(@OGUID + 5, @POOL + 3, 0, 'Westfall (Gold Coast Quarry) - Battered Chest (106319)'),
(@OGUID + 6, @POOL + 3, 0, 'Westfall (Gold Coast Quarry) - Battered Chest (106319)'),
(42680, @POOL + 3, 0, 'Westfall (Gold Coast Quarry) - Battered Chest (106319)'),
(@OGUID + 7, @POOL + 3, 0, 'Westfall (Gold Coast Quarry) - Battered Chest (106319)'),
(@OGUID + 8, @POOL + 3, 0, 'Westfall (Gold Coast Quarry) - Battered Chest (106319)'),
(@OGUID + 9, @POOL + 3, 0, 'Westfall (Gold Coast Quarry) - Battered Chest (106319)'),
(42718, @POOL + 4, 0, 'Westfall (Jangolode Mine) - Battered Chest (106319)'),
(42739, @POOL + 4, 0, 'Westfall (Jangolode Mine) - Battered Chest (106319)'),
(@OGUID + 10, @POOL + 4, 0, 'Westfall (Jangolode Mine) - Battered Chest (106319)'),
(85774, @POOL + 4, 0, 'Westfall (Jangolode Mine) - Battered Chest (106319)'),
(85887, @POOL + 4, 0, 'Westfall (Jangolode Mine) - Battered Chest (106319)'),
(@OGUID + 11, @POOL + 4, 0, 'Westfall (Jangolode Mine) - Battered Chest (106319)'),
(@OGUID + 12, @POOL + 5, 0, 'Westfall - Battered Chest (106319)'),
(42719, @POOL + 5, 0, 'Westfall - Battered Chest (106319)'),
(42788, @POOL + 5, 0, 'Westfall - Battered Chest (106319)'),
(@OGUID + 13, @POOL + 5, 0, 'Westfall - Battered Chest (106319)'),
(85828, @POOL + 5, 0, 'Westfall - Battered Chest (106319)'),
(@OGUID + 14, @POOL + 5, 0, 'Westfall - Battered Chest (106319)'),
(@OGUID + 15, @POOL + 5, 0, 'Westfall - Battered Chest (106319)'),
(42736, @POOL + 6, 0, 'Westfall (The Dead Acre) - Battered Chest (106319)'),
(@OGUID + 16, @POOL + 7, 0, 'Westfall (Longshore) - Battered Chest (2849)'),
(42749, @POOL + 7, 0, 'Westfall (Longshore) - Battered Chest (106319)'),
(@OGUID + 17, @POOL + 7, 0, 'Westfall (Longshore) - Battered Chest (106319)'),
(@OGUID + 18, @POOL + 7, 0, 'Westfall (Longshore) - Battered Chest (106319)'),
(@OGUID + 19, @POOL + 7, 0, 'Westfall (Longshore) - Battered Chest (106319)'),
(@OGUID + 20, @POOL + 8, 0, 'Westfall (Alexston Farmstead) - Battered Chest (106319)'),
(@OGUID + 21, @POOL + 9, 0, 'Westfall (The Jansen Stead) - Battered Chest (106319)'),
(@OGUID + 22, @POOL + 9, 0, 'Westfall (The Jansen Stead) - Battered Chest (106319)'),
(@OGUID + 23, @POOL + 10, 0, 'Westfall (Stendel''s Pond) - Battered Chest (106319)'),
(87391, @POOL + 10, 0, 'Westfall (Stendel''s Pond) - Battered Chest (106319)'),
(42681, @POOL + 11, 0, 'Westfall (The Deadmines - Defias Hideout) - Battered Chest (106319)'),
(@OGUID + 24, @POOL + 12, 0, 'Westfall (The Deadmines) - Battered Chest (2849)'),
(42748, @POOL + 12, 0, 'Westfall (The Deadmines) - Battered Chest (2849)'),
(@OGUID + 25, @POOL + 12, 0, 'Westfall (The Deadmines) - Battered Chest (2849)'),
(@OGUID + 26, @POOL + 12, 0, 'Westfall (The Deadmines) - Battered Chest (2849)');

-- Wetlands
SET @OGUID := 8779;
SET @POOL := 11904;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2850, 2852) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 25;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2850, 0, 1, 1, -2898.263427734375, -2577.739501953125, 33.86991500854492187, -2.9844982624053955, 0, 0, -0.99691677093505859, 0.078466430306434631, 600, 100, 1), -- Wetlands
(@OGUID + 1, 2850, 0, 1, 1, -3030.089111328125, -2259.145751953125, 9.470541000366210937, -0.19198516011238098, 0, 0, -0.09584522247314453, 0.995396256446838378, 600, 100, 1), -- Wetlands
(@OGUID + 2, 2850, 0, 1, 1, -4141.158203125, -2950.0439453125, 11.58263587951660156, -0.40142488479614257, 0, 0, -0.19936752319335937, 0.979924798011779785, 600, 100, 1), -- Wetlands
(@OGUID + 3, 2850, 0, 1, 1, -2977.376953125, -1955.3902587890625, 9.458234786987304687, -2.51327395439147949, 0, 0, -0.95105648040771484, 0.309017121791839599, 600, 100, 1), -- Wetlands
(@OGUID + 4, 2850, 0, 1, 1, -3104.200439453125, -2267.916748046875, 10.01335430145263671, 3.717553615570068359, 0, 0, -0.95881938934326171, 0.284016460180282592, 600, 100, 1), -- Wetlands
(@OGUID + 5, 2850, 0, 1, 1, -3886.185302734375, -3029.9287109375, 11.03227519989013671, 2.70525527000427246, 0, 0, 0.97629547119140625, 0.216442063450813293, 600, 100, 1), -- Wetlands
(@OGUID + 6, 2850, 0, 1, 1, -3751.489990234375, -2922.890380859375, 12.02020454406738281, 3.735006093978881835, 0, 0, -0.95630455017089843, 0.292372345924377441, 600, 100, 1), -- Wetlands (Mosshide Fen)
(@OGUID + 7, 2850, 0, 1, 1, -3778.292236328125, -3009.945556640625, 11.58630752563476562, 4.747295856475830078, 0, 0, -0.69465827941894531, 0.719339847564697265, 600, 100, 1), -- Wetlands (Mosshide Fen)
(@OGUID + 8, 2850, 0, 1, 1, -2991.618408203125, -1058.619140625, 8.8212432861328125, -2.23401761054992675, 0, 0, -0.89879322052001953, 0.438372820615768432, 600, 100, 1), -- Wetlands (Bluegill Marsh)
(@OGUID + 9, 2850, 0, 1, 1, -3199.66796875, -950.39483642578125, 8.940702438354492187, -1.98967242240905761, 0, 0, -0.8386697769165039, 0.544640243053436279, 600, 100, 1), -- Wetlands (Bluegill Marsh)
(@OGUID + 10, 2850, 0, 1, 1, -3212.392333984375, -1022.88641357421875, 9.326910972595214843, 1.204277276992797851, 0, 0, 0.56640625, 0.824126183986663818, 600, 100, 1), -- Wetlands (Bluegill Marsh)
(@OGUID + 11, 2850, 0, 1, 1, -3107.93310546875, -963.95587158203125, 8.523778915405273437, -1.15191638469696044, 0, 0, -0.54463863372802734, 0.838670849800109863, 600, 100, 1), -- Wetlands (Bluegill Marsh)
(@OGUID + 12, 2850, 0, 1, 1, -4307.18408203125, -2399.8916015625, 209.5875701904296875, 2.72271275520324707, 0, 0, 0.978147506713867187, 0.207912087440490722, 600, 100, 1), -- Wetlands (Dun Algaz)
(@OGUID + 13, 2852, 0, 1, 1, -3413.1884765625, -1982.009765625, 115.443817138671875, -2.9844982624053955, 0, 0, -0.99691677093505859, 0.078466430306434631, 600, 100, 1), -- Wetlands (Angerfang Encampment)
(@OGUID + 14, 2852, 0, 1, 1, -3339.369384765625, -2209.2958984375, 46.74441146850585937, -2.53072309494018554, 0, 0, -0.95371627807617187, 0.300707906484603881, 600, 100, 1), -- Wetlands (Angerfang Encampment)
(@OGUID + 15, 2852, 0, 1, 1, -3656.04736328125, -2609.744873046875, 51.9026031494140625, 0.488691210746765136, 0, 0, 0.241921424865722656, 0.970295846462249755, 600, 100, 1), -- Wetlands (Angerfang Encampment)
(@OGUID + 16, 2852, 0, 1, 1, -3418.881103515625, -2505.51904296875, 27.11575889587402343, 3.106652259826660156, 0, 0, 0.999847412109375, 0.017469281330704689, 600, 100, 1), -- Wetlands (Angerfang Encampment)
(@OGUID + 17, 2852, 0, 1, 1, -3321.837158203125, -2279.766845703125, 51.89861297607421875, 1.047197580337524414, 0, 0, 0.5, 0.866025388240814208, 600, 100, 1), -- Wetlands (Angerfang Encampment)
(@OGUID + 18, 2852, 0, 1, 1, -2939.757080078125, -2976.833251953125, 30.56662368774414062, 0.366517573595046997, 0, 0, 0.182234764099121093, 0.98325502872467041, 600, 100, 1), -- Wetlands (Direforge Hill)
(@OGUID + 19, 2852, 0, 1, 1, -2882.22412109375, -2947.10546875, 33.70460891723632812, 5.410521507263183593, 0, 0, -0.42261791229248046, 0.906307935714721679, 600, 100, 1), -- Wetlands (Direforge Hill)
(@OGUID + 20, 2852, 0, 1, 1, -2586.378173828125, -2383.60595703125, 79.88382720947265625, -1.65806186199188232, 0, 0, -0.73727703094482421, 0.67559051513671875, 600, 100, 1), -- Wetlands (Dun Modr)
(@OGUID + 21, 2852, 0, 1, 1, -2636.962158203125, -2397.31201171875, 89.152923583984375, 3.001946687698364257, 0, 0, 0.997563362121582031, 0.069766148924827575, 600, 100, 1), -- Wetlands (Dun Modr)
(@OGUID + 22, 2850, 0, 1, 1, -2995.482177734375, -2525.17626953125, 11.39209556579589843, 0.541050612926483154, 0, 0, 0.267237663269042968, 0.96363067626953125, 600, 100, 1), -- Wetlands (The Green Belt)
(@OGUID + 23, 2850, 0, 1, 1, -2970.030517578125, -1697.6392822265625, 9.530648231506347656, -2.32128691673278808, 0, 0, -0.91705989837646484, 0.398749500513076782, 600, 100, 1), -- Wetlands (Sundown Marsh)
(@OGUID + 24, 2850, 0, 1, 1, -3790.936767578125, -2454.598388671875, 24.17858695983886718, 2.216565132141113281, 0, 0, 0.894933700561523437, 0.44619917869567871, 600, 100, 1), -- Wetlands (Thelgen Rock)
(@OGUID + 25, 2852, 0, 1, 1, -3033.146484375, -3234.401123046875, 54.28576278686523437, 6.108653545379638671, 0, 0, -0.08715534210205078, 0.996194720268249511, 600, 100, 1); -- Wetlands (Raptor Ridge)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2850, 2852) AND `guid` IN (14653, 14660, 14861, 15050, 15084, 15098, 15142, 15146, 15147, 15149, 15153, 15207, 15212, 15213, 85824, 85825, 85838, 85840, 85841, 85847, 87379, 87380);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 11;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Wetlands - Chests'),
(@POOL + 1, 1, 'Wetlands (The Lost Fleet) - Chests'),
(@POOL + 2, 1, 'Wetlands (Mosshide Fen) - Chests'),
(@POOL + 3, 1, 'Wetlands (Bluegill Marsh) - Chests'),
(@POOL + 4, 1, 'Wetlands (Dun Algaz) - Chests'),
(@POOL + 5, 1, 'Wetlands (Angerfang Encampment) - Chests'),
(@POOL + 6, 1, 'Wetlands (Direforge Hill) - Chests'),
(@POOL + 7, 1, 'Wetlands (Dun Modr) - Chests'),
(@POOL + 8, 1, 'Wetlands (The Green Belt) - Chests'),
(@POOL + 9, 1, 'Wetlands (Sundown Marsh) - Chests'),
(@POOL + 10, 1, 'Wetlands (Thelgen Rock) - Chests'),
(@POOL + 11, 1, 'Wetlands (Raptor Ridge) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (14653, 14660, 14861, 15050, 15084, 15098, 15142, 15146, 15147, 15149, 15153, 15207, 15212, 15213, 85824, 85825, 85838, 85840, 85841, 85847, 87379, 87380) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 25;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(15050, @POOL + 0, 0, 'Wetlands - Solid Chest (2850)'),
(15084, @POOL + 0, 0, 'Wetlands - Solid Chest (2850)'),
(15142, @POOL + 0, 0, 'Wetlands - Solid Chest (2850)'),
(15146, @POOL + 0, 0, 'Wetlands - Solid Chest (2850)'),
(@OGUID + 0, @POOL + 0, 0, 'Wetlands - Solid Chest (2850)'),
(@OGUID + 1, @POOL + 0, 0, 'Wetlands - Solid Chest (2850)'),
(87379, @POOL + 0, 0, 'Wetlands - Solid Chest (2850)'),
(@OGUID + 2, @POOL + 0, 0, 'Wetlands - Solid Chest (2850)'),
(@OGUID + 3, @POOL + 0, 0, 'Wetlands - Solid Chest (2850)'),
(@OGUID + 4, @POOL + 0, 0, 'Wetlands - Solid Chest (2850)'),
(@OGUID + 5, @POOL + 0, 0, 'Wetlands - Solid Chest (2850)'),
(15147, @POOL + 1, 0, 'Wetlands (The Lost Fleet) - Solid Chest (2850)'),
(85840, @POOL + 1, 0, 'Wetlands (The Lost Fleet) - Solid Chest (2850)'),
(15149, @POOL + 2, 0, 'Wetlands (Mosshide Fen) - Solid Chest (2850)'),
(@OGUID + 6, @POOL + 2, 0, 'Wetlands (Mosshide Fen) - Solid Chest (2850)'),
(@OGUID + 7, @POOL + 2, 0, 'Wetlands (Mosshide Fen) - Solid Chest (2850)'),
(15207, @POOL + 3, 0, 'Wetlands (Bluegill Marsh) - Solid Chest (2850)'),
(@OGUID + 8, @POOL + 3, 0, 'Wetlands (Bluegill Marsh) - Solid Chest (2850)'),
(@OGUID + 9, @POOL + 3, 0, 'Wetlands (Bluegill Marsh) - Solid Chest (2850)'),
(85825, @POOL + 3, 0, 'Wetlands (Bluegill Marsh) - Solid Chest (2850)'),
(85838, @POOL + 3, 0, 'Wetlands (Bluegill Marsh) - Solid Chest (2850)'),
(87380, @POOL + 3, 0, 'Wetlands (Bluegill Marsh) - Solid Chest (2850)'),
(@OGUID + 10, @POOL + 3, 0, 'Wetlands (Bluegill Marsh) - Solid Chest (2850)'),
(@OGUID + 11, @POOL + 3, 0, 'Wetlands (Bluegill Marsh) - Solid Chest (2850)'),
(15213, @POOL + 4, 0, 'Wetlands (Dun Algaz) - Solid Chest (2850)'),
(@OGUID + 12, @POOL + 4, 0, 'Wetlands (Dun Algaz) - Solid Chest (2850)'),
(85824, @POOL + 4, 0, 'Wetlands (Dun Algaz) - Solid Chest (2850)'),
(14653, @POOL + 5, 0, 'Wetlands (Angerfang Encampment) - Solid Chest (2852)'),
(15153, @POOL + 5, 0, 'Wetlands (Angerfang Encampment) - Solid Chest (2852)'),
(@OGUID + 13, @POOL + 5, 0, 'Wetlands (Angerfang Encampment) - Solid Chest (2852)'),
(@OGUID + 14, @POOL + 5, 0, 'Wetlands (Angerfang Encampment) - Solid Chest (2852)'),
(85847, @POOL + 5, 0, 'Wetlands (Angerfang Encampment) - Solid Chest (2852)'),
(@OGUID + 15, @POOL + 5, 0, 'Wetlands (Angerfang Encampment) - Solid Chest (2852)'),
(@OGUID + 16, @POOL + 5, 0, 'Wetlands (Angerfang Encampment) - Solid Chest (2852)'),
(@OGUID + 17, @POOL + 5, 0, 'Wetlands (Angerfang Encampment) - Solid Chest (2852)'),
(14861, @POOL + 6, 0, 'Wetlands (Direforge Hill) - Solid Chest (2852)'),
(@OGUID + 18, @POOL + 6, 0, 'Wetlands (Direforge Hill) - Solid Chest (2852)'),
(@OGUID + 19, @POOL + 6, 0, 'Wetlands (Direforge Hill) - Solid Chest (2852)'),
(15098, @POOL + 7, 0, 'Wetlands (Dun Modr) - Solid Chest (2852)'),
(@OGUID + 20, @POOL + 7, 0, 'Wetlands (Dun Modr) - Solid Chest (2852)'),
(@OGUID + 21, @POOL + 7, 0, 'Wetlands (Dun Modr) - Solid Chest (2852)'),
(@OGUID + 22, @POOL + 8, 0, 'Wetlands (The Green Belt) - Solid Chest (2850)'),
(@OGUID + 23, @POOL + 9, 0, 'Wetlands (Sundown Marsh) - Solid Chest (2850)'),
(15212, @POOL + 10, 0, 'Wetlands (Thelgen Rock) - Solid Chest (2850)'),
(85841, @POOL + 10, 0, 'Wetlands (Thelgen Rock) - Solid Chest (2850)'),
(@OGUID + 24, @POOL + 10, 0, 'Wetlands (Thelgen Rock) - Solid Chest (2850)'),
(14660, @POOL + 11, 0, 'Wetlands (Raptor Ridge) - Solid Chest (2852)'),
(@OGUID + 25, @POOL + 11, 0, 'Wetlands (Raptor Ridge) - Solid Chest (2852)');
