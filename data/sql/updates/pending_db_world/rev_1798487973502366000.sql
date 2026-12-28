-- Pool the chests of Kalimdor, at most one chest per camp (Mulgore and Durotar already have camp pools)
-- Camps and spawns ported from cMaNGOS classic-db, coordinates of the new spawns from cMaNGOS tbc-db or wotlk-db (height of 2835: classic-db)

-- Replaced pools
DELETE FROM `pool_template` WHERE `entry` IN (376, 379, 11650, 11651, 11656, 11658, 11659);

-- Durotar: unpooled duplicate of 47729 at the same position
DELETE FROM `gameobject` WHERE `id` = 106318 AND `guid` = 12396;

-- Ashenvale
SET @OGUID := 3954;
SET @POOL := 16332;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2849, 2850, 2852, 3689) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 27;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2849, 1, 1, 1, 3450.3017578125, 1033.8548583984375, 0.674682974815368652, 3.036838293075561523, 0, 0, 0.998628616333007812, 0.052353221923112869, 600, 100, 1), -- Ashenvale (The Zoram Strand)
(@OGUID + 1, 2849, 1, 1, 1, 3469.900146484375, -141.07769775390625, 6.744212150573730468, 0.715584874153137207, 0, 0, 0.350207328796386718, 0.936672210693359375, 600, 100, 1), -- Ashenvale
(@OGUID + 2, 2850, 1, 1, 1, 2380.96435546875, -1179.098388671875, 91.47652435302734375, 3.473210096359252929, 0, 0, -0.98628520965576171, 0.165049895644187927, 600, 100, 1), -- Ashenvale
(@OGUID + 3, 2850, 1, 1, 1, 3198.293701171875, -273.749176025390625, 122.5214309692382812, 1.518436193466186523, 0, 0, 0.6883544921875, 0.725374460220336914, 600, 100, 1), -- Ashenvale
(@OGUID + 4, 2850, 1, 1, 1, 1994.6043701171875, -1234.6412353515625, 57.37238311767578125, 0.523597896099090576, 0, 0, 0.258818626403808593, 0.965925931930541992, 600, 100, 1), -- Ashenvale (Mystral Lake)
(@OGUID + 5, 2850, 1, 1, 1, 3288.890380859375, -586.27703857421875, 156.08489990234375, 0.680676698684692382, 0, 0, 0.333806037902832031, 0.942641794681549072, 600, 100, 1), -- Ashenvale (Thistlefur Village)
(@OGUID + 6, 2850, 1, 1, 1, 3374.502197265625, -485.56976318359375, 154.217742919921875, 1.169368624687194824, 0, 0, 0.551936149597167968, 0.833886384963989257, 600, 100, 1), -- Ashenvale (Thistlefur Village)
(@OGUID + 7, 2850, 1, 1, 1, 2203.016845703125, -1432.823974609375, 90.43059539794921875, 0.872663915157318115, 0, 0, 0.422617912292480468, 0.906307935714721679, 600, 100, 1), -- Ashenvale (Greenpaw Village)
(@OGUID + 8, 2850, 1, 1, 1, 2241.25048828125, -1544.3939208984375, 88.65997314453125, 0.820303261280059814, 0, 0, 0.398748397827148437, 0.917060375213623046, 600, 100, 1), -- Ashenvale (Greenpaw Village)
(@OGUID + 9, 2852, 1, 1, 1, 2500.616943359375, -2121.33642578125, 201.2129364013671875, 1.937312245368957519, 0, 0, 0.824125289916992187, 0.566407561302185058, 600, 100, 1), -- Ashenvale (Night Run)
(@OGUID + 10, 2852, 1, 1, 1, 2603.358154296875, -2135.83642578125, 194.9632110595703125, 2.303830623626708984, 0, 0, 0.913544654846191406, 0.406738430261611938, 600, 100, 1), -- Ashenvale (Night Run)
(@OGUID + 11, 2852, 1, 1, 1, 2934.89599609375, -2841.09423828125, 212.8518524169921875, 1.85004889965057373, 0, 0, 0.798635482788085937, 0.60181504487991333, 600, 100, 1), -- Ashenvale (Xavian)
(@OGUID + 12, 2852, 1, 1, 1, 2890.25, -2827.92, 208.831, 3.4383, 0, 0, -0.989016, 0.147811, 600, 100, 1), -- Ashenvale (Xavian)
(@OGUID + 13, 2852, 1, 1, 1, 1872.3348388671875, -2765.315673828125, 62.69365692138671875, 2.652894020080566406, 0, 0, 0.970294952392578125, 0.241925001144409179, 600, 100, 1), -- Ashenvale (The Dor'Danil Barrow Den)
(@OGUID + 14, 2852, 1, 1, 1, 1799.246826171875, -2696.54345703125, 41.01340103149414062, 0.226892471313476562, 0, 0, 0.113203048706054687, 0.993571877479553222, 600, 100, 1), -- Ashenvale (The Dor'Danil Barrow Den)
(@OGUID + 15, 2852, 1, 1, 1, 1876.3624267578125, -2794.266845703125, 37.59202957153320312, 4.625123500823974609, 0, 0, -0.73727703094482421, 0.67559051513671875, 600, 100, 1), -- Ashenvale (The Dor'Danil Barrow Den)
(@OGUID + 16, 3689, 1, 1, 1, 1817.3499755859375, -2628.760009765625, 61.12889862060547, 1.675510048866272, 0, 0, 0.7431439757347107, 0.6691319942474365, 600, 100, 1), -- Ashenvale (The Dor'Danil Barrow Den)
(@OGUID + 17, 3689, 1, 1, 1, 1914.780029296875, -2641.68994140625, 82.87349700927734, 0.2094389945268631, 0, 0, 0.10452800244092941, 0.994521975517273, 600, 100, 1), -- Ashenvale (The Dor'Danil Barrow Den)
(@OGUID + 18, 3689, 1, 1, 1, 1831.57, -2754.73, 82.8331, 4.92183, 0, 0, -0.62932, 0.777146, 600, 100, 1), -- Ashenvale (The Dor'Danil Barrow Den)
(@OGUID + 19, 3689, 1, 1, 1, 1789.23, -2747.89, 73.577, 0.994837, 0, 0, 0.477159, 0.878817, 600, 100, 1), -- Ashenvale (The Dor'Danil Barrow Den)
(@OGUID + 20, 3689, 1, 1, 1, 1822.49, -2647.19, 53.1286, 1.81514, 0, 0, 0.788011, 0.615662, 600, 100, 1), -- Ashenvale (The Dor'Danil Barrow Den)
(@OGUID + 21, 3689, 1, 1, 1, 1838.71, -2802.68, 52.0411, 5.86431, 0, 0, -0.207911, 0.978148, 600, 100, 1), -- Ashenvale (The Dor'Danil Barrow Den)
(@OGUID + 22, 2852, 1, 1, 1, 2747.484375, -2982.928466796875, 140.7941131591796875, -1.16936862468719482, 0, 0, -0.55193614959716796, 0.833886384963989257, 600, 100, 1), -- Ashenvale (Satyrnaar)
(@OGUID + 23, 2852, 1, 1, 1, 2774.580322265625, -3016.761962890625, 154.1246337890625, 0.855210542678833007, 0, 0, 0.414692878723144531, 0.909961462020874023, 600, 100, 1), -- Ashenvale (Satyrnaar)
(@OGUID + 24, 2852, 1, 1, 1, 2762.608154296875, -2939.741455078125, 143.1576690673828125, 2.321286916732788085, 0, 0, 0.917059898376464843, 0.398749500513076782, 600, 100, 1), -- Ashenvale (Satyrnaar)
(@OGUID + 25, 2850, 1, 1, 1, 3334.050048828125, -738.61859130859375, 165.4368896484375, 4.468043327331542968, 0, 0, -0.7880105972290039, 0.615661680698394775, 600, 100, 1), -- Ashenvale (Thistlefur Hold)
(@OGUID + 26, 2850, 1, 1, 1, 2343.71, 261.446, 153.828, 4.55531, 0, 0, -0.760406, 0.649449, 600, 100, 1), -- Ashenvale (Fire Scar Shrine)
(@OGUID + 27, 2850, 1, 1, 1, 2334.159423828125, 44.38097000122070312, 97.7758941650390625, 3.612837791442871093, 0, 0, -0.97236919403076171, 0.233448356389999389, 600, 100, 1); -- Ashenvale (Fire Scar Shrine)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2849, 2850, 2852, 3689) AND `guid` IN (47813, 47814, 47816, 47817, 47818, 47819, 47820, 47824, 47825, 47826, 47827, 47972, 47973, 85654);

-- Crates with more than one possible entry
DELETE FROM `spawn_entry` WHERE `spawnType` = 1 AND `spawnId` IN (47972, 47973, @OGUID + 16, @OGUID + 17, @OGUID + 18, @OGUID + 19, @OGUID + 20, @OGUID + 21);
INSERT INTO `spawn_entry` (`spawnType`, `spawnId`, `Idx`, `entry`, `Probability`) VALUES
(1, 47972, 0, 3689, 1), -- Weapon Crate
(1, 47972, 1, 3702, 1), -- Armor Crate
(1, 47973, 0, 3689, 1), -- Weapon Crate
(1, 47973, 1, 3702, 1), -- Armor Crate
(1, @OGUID + 16, 0, 3689, 1), -- Weapon Crate
(1, @OGUID + 16, 1, 3702, 1), -- Armor Crate
(1, @OGUID + 17, 0, 3689, 1), -- Weapon Crate
(1, @OGUID + 17, 1, 3702, 1), -- Armor Crate
(1, @OGUID + 18, 0, 3689, 1), -- Weapon Crate
(1, @OGUID + 18, 1, 3702, 1), -- Armor Crate
(1, @OGUID + 19, 0, 3689, 1), -- Weapon Crate
(1, @OGUID + 19, 1, 3702, 1), -- Armor Crate
(1, @OGUID + 20, 0, 3689, 1), -- Weapon Crate
(1, @OGUID + 20, 1, 3702, 1), -- Armor Crate
(1, @OGUID + 21, 0, 3689, 1), -- Weapon Crate
(1, @OGUID + 21, 1, 3702, 1); -- Armor Crate

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 11;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Ashenvale (The Zoram Strand) - Chests'),
(@POOL + 1, 1, 'Ashenvale - Chests'),
(@POOL + 2, 1, 'Ashenvale (Mystral Lake) - Chests'),
(@POOL + 3, 1, 'Ashenvale (Thistlefur Village) - Chests'),
(@POOL + 4, 1, 'Ashenvale (Greenpaw Village) - Chests'),
(@POOL + 5, 1, 'Ashenvale (The Ruins of Stardust) - Chests'),
(@POOL + 6, 1, 'Ashenvale (Night Run) - Chests'),
(@POOL + 7, 1, 'Ashenvale (Xavian) - Chests'),
(@POOL + 8, 1, 'Ashenvale (The Dor''Danil Barrow Den) - Chests'),
(@POOL + 9, 1, 'Ashenvale (Satyrnaar) - Chests'),
(@POOL + 10, 1, 'Ashenvale (Thistlefur Hold) - Chests'),
(@POOL + 11, 1, 'Ashenvale (Fire Scar Shrine) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (47813, 47814, 47816, 47817, 47818, 47819, 47820, 47824, 47825, 47826, 47827, 47972, 47973, 85654) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 27;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(47813, @POOL + 0, 0, 'Ashenvale (The Zoram Strand) - Battered Chest (2849)'),
(@OGUID + 0, @POOL + 0, 0, 'Ashenvale (The Zoram Strand) - Battered Chest (2849)'),
(47814, @POOL + 1, 0, 'Ashenvale - Battered Chest (2849)'),
(85654, @POOL + 1, 0, 'Ashenvale - Battered Chest (2849)'),
(@OGUID + 1, @POOL + 1, 0, 'Ashenvale - Battered Chest (2849)'),
(@OGUID + 2, @POOL + 1, 0, 'Ashenvale - Solid Chest (2850)'),
(@OGUID + 3, @POOL + 1, 0, 'Ashenvale - Solid Chest (2850)'),
(47816, @POOL + 2, 0, 'Ashenvale (Mystral Lake) - Solid Chest (2850)'),
(@OGUID + 4, @POOL + 2, 0, 'Ashenvale (Mystral Lake) - Solid Chest (2850)'),
(47817, @POOL + 3, 0, 'Ashenvale (Thistlefur Village) - Solid Chest (2850)'),
(@OGUID + 5, @POOL + 3, 0, 'Ashenvale (Thistlefur Village) - Solid Chest (2850)'),
(@OGUID + 6, @POOL + 3, 0, 'Ashenvale (Thistlefur Village) - Solid Chest (2850)'),
(47819, @POOL + 4, 0, 'Ashenvale (Greenpaw Village) - Solid Chest (2850)'),
(@OGUID + 7, @POOL + 4, 0, 'Ashenvale (Greenpaw Village) - Solid Chest (2850)'),
(@OGUID + 8, @POOL + 4, 0, 'Ashenvale (Greenpaw Village) - Solid Chest (2850)'),
(47820, @POOL + 5, 0, 'Ashenvale (The Ruins of Stardust) - Solid Chest (2850)'),
(47824, @POOL + 6, 0, 'Ashenvale (Night Run) - Solid Chest (2852)'),
(@OGUID + 9, @POOL + 6, 0, 'Ashenvale (Night Run) - Solid Chest (2852)'),
(@OGUID + 10, @POOL + 6, 0, 'Ashenvale (Night Run) - Solid Chest (2852)'),
(47825, @POOL + 7, 0, 'Ashenvale (Xavian) - Solid Chest (2852)'),
(@OGUID + 11, @POOL + 7, 0, 'Ashenvale (Xavian) - Solid Chest (2852)'),
(@OGUID + 12, @POOL + 7, 0, 'Ashenvale (Xavian) - Solid Chest (2852)'),
(47826, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Solid Chest (2852)'),
(@OGUID + 13, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Solid Chest (2852)'),
(@OGUID + 14, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Solid Chest (2852)'),
(@OGUID + 15, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Solid Chest (2852)'),
(47972, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Weapon Crate / Armor Crate (3689, 3702)'),
(47973, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Weapon Crate / Armor Crate (3689, 3702)'),
(@OGUID + 16, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Weapon Crate / Armor Crate (3689, 3702)'),
(@OGUID + 17, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Weapon Crate / Armor Crate (3689, 3702)'),
(@OGUID + 18, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Weapon Crate / Armor Crate (3689, 3702)'),
(@OGUID + 19, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Weapon Crate / Armor Crate (3689, 3702)'),
(@OGUID + 20, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Weapon Crate / Armor Crate (3689, 3702)'),
(@OGUID + 21, @POOL + 8, 0, 'Ashenvale (The Dor''Danil Barrow Den) - Weapon Crate / Armor Crate (3689, 3702)'),
(47827, @POOL + 9, 0, 'Ashenvale (Satyrnaar) - Solid Chest (2852)'),
(@OGUID + 22, @POOL + 9, 0, 'Ashenvale (Satyrnaar) - Solid Chest (2852)'),
(@OGUID + 23, @POOL + 9, 0, 'Ashenvale (Satyrnaar) - Solid Chest (2852)'),
(@OGUID + 24, @POOL + 9, 0, 'Ashenvale (Satyrnaar) - Solid Chest (2852)'),
(47818, @POOL + 10, 0, 'Ashenvale (Thistlefur Hold) - Solid Chest (2850)'),
(@OGUID + 25, @POOL + 10, 0, 'Ashenvale (Thistlefur Hold) - Solid Chest (2850)'),
(@OGUID + 26, @POOL + 11, 0, 'Ashenvale (Fire Scar Shrine) - Solid Chest (2850)'),
(@OGUID + 27, @POOL + 11, 0, 'Ashenvale (Fire Scar Shrine) - Solid Chest (2850)');

-- Azshara
SET @OGUID := 5979;
SET @POOL := 16344;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (153451, 153453) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 14;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 153451, 1, 1, 1, 3549.58984375, -4760.236328125, 110.6626968383789062, 0.698131501674652099, 0, 0, 0.342020034790039062, 0.939692676067352294, 600, 100, 1), -- Azshara
(@OGUID + 1, 153451, 1, 1, 1, 3328.428955078125, -5143.73486328125, 87.28472137451171875, 4.415683269500732421, 0, 0, -0.80385684967041015, 0.594822824001312255, 600, 100, 1), -- Azshara
(@OGUID + 2, 153453, 1, 1, 1, 3137.51806640625, -5671.8994140625, 34.39052200317382812, 4.555310726165771484, 0, 0, -0.76040554046630859, 0.649448513984680175, 600, 100, 1), -- Azshara
(@OGUID + 3, 153453, 1, 1, 1, 2957.7412109375, -6046.32275390625, -0.10249199718236923, 5.131268978118896484, 0, 0, -0.54463863372802734, 0.838670849800109863, 600, 100, 1), -- Azshara
(@OGUID + 4, 153453, 1, 1, 1, 2316.155517578125, -6893.6884765625, 123.0944137573242187, 3.054326534271240234, 0, 0, 0.999048233032226562, 0.043619260191917419, 600, 100, 1), -- Azshara
(@OGUID + 5, 153451, 1, 1, 1, 3570.11279296875, -5089.52197265625, 84.7940216064453125, -2.46091270446777343, 0, 0, -0.94264125823974609, 0.333807557821273803, 600, 100, 1), -- Azshara (Ruins of Eldarath)
(@OGUID + 6, 153453, 1, 1, 1, 2574.591552734375, -5485.853515625, 122.1676025390625, -1.41371667385101318, 0, 0, 0.649448037147521972, -0.76040601730346679, 600, 100, 1), -- Azshara (Lake Mennar)
(@OGUID + 7, 153453, 1, 1, 1, 2754.884765625, -5400.19140625, 116.2729034423828125, 5.811946868896484375, 0, 0, -0.2334451675415039, 0.972369968891143798, 600, 100, 1), -- Azshara (Lake Mennar)
(@OGUID + 8, 153453, 1, 1, 1, 4459.83447265625, -5529.16845703125, 109.13775634765625, 4.572763919830322265, 0, 0, -0.75470924377441406, 0.656059443950653076, 600, 100, 1), -- Azshara (Ursolan)
(@OGUID + 9, 153453, 1, 1, 1, 4322.74072265625, -5726.0654296875, 100.9225921630859375, 1.710421562194824218, 0, 0, 0.754709243774414062, 0.656059443950653076, 600, 100, 1), -- Azshara (Ursolan)
(@OGUID + 10, 153453, 1, 1, 1, 4703.36328125, -5873.57275390625, 110.6462783813476562, 2.740161895751953125, 0, 0, 0.979924201965332031, 0.199370384216308593, 600, 100, 1), -- Azshara (Legash Encampment)
(@OGUID + 11, 153451, 1, 1, 1, 3231.7587890625, -4316.57373046875, 131.0143280029296875, 2.548180580139160156, 0, 0, 0.956304728984832763, 0.292371779680252075, 600, 100, 1), -- Azshara (Haldarr Encampment)
(@OGUID + 12, 153451, 1, 1, 1, 3653.142822265625, -5367.07666015625, 111.5459823608398437, 2.478367090225219726, 0, 0, 0.94551849365234375, 0.325568377971649169, 600, 100, 1), -- Azshara (Temple of Zin-Malor)
(@OGUID + 13, 153453, 1, 1, 1, 4301.3759765625, -7222.6416015625, 24.71458816528320312, 1.274088263511657714, 0, 0, 0.594821929931640625, 0.80385744571685791, 600, 100, 1), -- Azshara (The Shattered Strand)
(@OGUID + 14, 153453, 1, 1, 1, 4376.9404296875, -6132.560546875, 122.3848037719726562, 1.867502212524414062, 0, 0, 0.803856849670410156, 0.594822824001312255, 600, 100, 1); -- Azshara (Thalassian Base Camp)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (153451, 153453) AND `guid` IN (48362, 48363, 48364, 48365, 48366, 48367, 48368, 48369, 48370, 48371, 85778, 85785, 85786, 85787, 85788);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 13;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Azshara - Chests'),
(@POOL + 1, 1, 'Azshara (Ruins of Eldarath) - Chests'),
(@POOL + 2, 1, 'Azshara (Bear''s Head) - Chests'),
(@POOL + 3, 1, 'Azshara (Temple of Arkkoran) - Chests'),
(@POOL + 4, 1, 'Azshara (Lake Mennar) - Chests'),
(@POOL + 5, 1, 'Azshara (Rethress Sanctum) - Chests'),
(@POOL + 6, 1, 'Azshara (Ursolan) - Chests'),
(@POOL + 7, 1, 'Azshara (Legash Encampment) - Chests'),
(@POOL + 8, 1, 'Azshara (Haldarr Encampment) - Chests'),
(@POOL + 9, 1, 'Azshara (Temple of Zin-Malor) - Chests'),
(@POOL + 10, 1, 'Azshara (Timbermaw Hold) - Chests'),
(@POOL + 11, 1, 'Azshara (Shadowsong Shrine) - Chests'),
(@POOL + 12, 1, 'Azshara (The Shattered Strand) - Chests'),
(@POOL + 13, 1, 'Azshara (Thalassian Base Camp) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (48362, 48363, 48364, 48365, 48366, 48367, 48368, 48369, 48370, 48371, 85778, 85785, 85786, 85787, 85788) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 14;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(48362, @POOL + 0, 0, 'Azshara - Solid Chest (153451)'),
(@OGUID + 0, @POOL + 0, 0, 'Azshara - Solid Chest (153451)'),
(85786, @POOL + 0, 0, 'Azshara - Solid Chest (153451)'),
(85787, @POOL + 0, 0, 'Azshara - Solid Chest (153451)'),
(@OGUID + 1, @POOL + 0, 0, 'Azshara - Solid Chest (153451)'),
(48366, @POOL + 0, 0, 'Azshara - Solid Chest (153453)'),
(@OGUID + 2, @POOL + 0, 0, 'Azshara - Solid Chest (153453)'),
(@OGUID + 3, @POOL + 0, 0, 'Azshara - Solid Chest (153453)'),
(@OGUID + 4, @POOL + 0, 0, 'Azshara - Solid Chest (153453)'),
(48363, @POOL + 1, 0, 'Azshara (Ruins of Eldarath) - Solid Chest (153451)'),
(48365, @POOL + 1, 0, 'Azshara (Ruins of Eldarath) - Solid Chest (153451)'),
(@OGUID + 5, @POOL + 1, 0, 'Azshara (Ruins of Eldarath) - Solid Chest (153451)'),
(48364, @POOL + 2, 0, 'Azshara (Bear''s Head) - Solid Chest (153451)'),
(85788, @POOL + 2, 0, 'Azshara (Bear''s Head) - Solid Chest (153451)'),
(48367, @POOL + 3, 0, 'Azshara (Temple of Arkkoran) - Solid Chest (153453)'),
(@OGUID + 6, @POOL + 4, 0, 'Azshara (Lake Mennar) - Solid Chest (153453)'),
(48368, @POOL + 4, 0, 'Azshara (Lake Mennar) - Solid Chest (153453)'),
(@OGUID + 7, @POOL + 4, 0, 'Azshara (Lake Mennar) - Solid Chest (153453)'),
(48369, @POOL + 5, 0, 'Azshara (Rethress Sanctum) - Solid Chest (153453)'),
(48370, @POOL + 6, 0, 'Azshara (Ursolan) - Solid Chest (153453)'),
(@OGUID + 8, @POOL + 6, 0, 'Azshara (Ursolan) - Solid Chest (153453)'),
(@OGUID + 9, @POOL + 6, 0, 'Azshara (Ursolan) - Solid Chest (153453)'),
(48371, @POOL + 7, 0, 'Azshara (Legash Encampment) - Solid Chest (153453)'),
(@OGUID + 10, @POOL + 7, 0, 'Azshara (Legash Encampment) - Solid Chest (153453)'),
(@OGUID + 11, @POOL + 8, 0, 'Azshara (Haldarr Encampment) - Solid Chest (153451)'),
(@OGUID + 12, @POOL + 9, 0, 'Azshara (Temple of Zin-Malor) - Solid Chest (153451)'),
(85778, @POOL + 10, 0, 'Azshara (Timbermaw Hold) - Solid Chest (153451)'),
(85785, @POOL + 11, 0, 'Azshara (Shadowsong Shrine) - Solid Chest (153451)'),
(@OGUID + 13, @POOL + 12, 0, 'Azshara (The Shattered Strand) - Solid Chest (153453)'),
(@OGUID + 14, @POOL + 13, 0, 'Azshara (Thalassian Base Camp) - Solid Chest (153453)');

-- The Barrens
SET @OGUID := 55979;
SET @POOL := 16358;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2849, 2850, 3660, 3661, 3689, 3715, 106319, 111095) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 56;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2849, 1, 1, 1, 532.81378173828125, -1432.29296875, 91.66666412353515625, 4.956737518310546875, 0, 0, -0.61566066741943359, 0.788011372089385986, 600, 100, 1), -- The Barrens (The Dry Hills)
(@OGUID + 1, 2849, 1, 1, 1, 731.00018310546875, -1265.5921630859375, 91.67324066162109375, 4.398232460021972656, 0, 0, -0.80901622772216796, 0.587786316871643066, 600, 100, 1), -- The Barrens (The Dry Hills)
(@OGUID + 2, 2849, 1, 1, 1, 508.97406005859375, -1187.506591796875, 91.6904296875, 4.852017402648925781, 0, 0, -0.65605831146240234, 0.754710197448730468, 600, 100, 1), -- The Barrens (The Dry Hills)
(@OGUID + 3, 2849, 1, 1, 1, -2109.406982421875, -1719.489990234375, 91.7508697509765625, 2.949595451354980468, 0, 0, 0.995395660400390625, 0.095851235091686248, 600, 100, 1), -- The Barrens (Agama'gor)
(@OGUID + 4, 2849, 1, 1, 1, -2030.240478515625, -1970.7139892578125, 91.66681671142578125, 0.383971005678176879, 0, 0, 0.190808296203613281, 0.981627285480499267, 600, 100, 1), -- The Barrens (Agama'gor)
(@OGUID + 5, 2849, 1, 1, 1, -1855.8621826171875, -1936.1651611328125, 92.8052825927734375, 3.43830275535583496, 0, 0, -0.98901557922363281, 0.147811368107795715, 600, 100, 1), -- The Barrens (Agama'gor)
(@OGUID + 6, 2849, 1, 1, 1, -2035.2650146484375, -2811.4541015625, 91.6679229736328125, -0.24434557557106018, 0, 0, -0.12186908721923828, 0.9925462007522583, 600, 100, 1), -- The Barrens (Bramblescar)
(@OGUID + 7, 2849, 1, 1, 1, -2270.66748046875, -2549.125732421875, 91.82833099365234375, 2.949595451354980468, 0, 0, 0.995395660400390625, 0.095851235091686248, 600, 100, 1), -- The Barrens (Bramblescar)
(@OGUID + 8, 2849, 1, 1, 1, 1333.154296875, -3657.514892578125, 92.00989532470703125, 3.543023586273193359, 0, 0, -0.97992420196533203, 0.199370384216308593, 600, 100, 1), -- The Barrens (Boulder Lode Mine)
(@OGUID + 9, 2850, 1, 1, 1, -4010.15234375, -1747.4273681640625, 97.6985321044921875, 0.191985160112380981, 0, 0, 0.095845222473144531, 0.995396256446838378, 600, 100, 1), -- The Barrens (Blackthorn Ridge)
(@OGUID + 10, 2850, 1, 1, 1, -3908.193115234375, -1627.8892822265625, 91.66666412353515625, 3.211419343948364257, 0, 0, -0.9993906021118164, 0.034906134009361267, 600, 100, 1), -- The Barrens (Blackthorn Ridge)
(@OGUID + 11, 106319, 1, 1, 1, -1296.6021728515625, -2839.759765625, 93.75411224365234375, 0.872663915157318115, 0, 0, 0.422617912292480468, 0.906307935714721679, 600, 100, 1), -- The Barrens (The Stagnant Oasis)
(@OGUID + 12, 3660, 1, 1, 1, -1443.0899658203125, -3652.760009765625, 92.26529693603516, 5.427979946136475, 0, 0, -0.4146929979324341, 0.909961998462677, 600, 100, 1), -- The Barrens
(@OGUID + 13, 3660, 1, 1, 1, -1441.3199462890625, -3645.929931640625, 92.15070343017578, 1.1170099973678589, 0, 0, 0.5299190282821655, 0.8480479717254639, 600, 100, 1), -- The Barrens
(@OGUID + 14, 3660, 1, 1, 1, -1385.77, -3590.06, 91.6753, 0.401425, 0, 0, 0.199368, 0.979925, 600, 100, 1), -- The Barrens
(@OGUID + 15, 106319, 1, 1, 1, -1485.2708740234375, -3045.1767578125, 91.67314910888671875, 1.588248729705810546, 0, 0, 0.713250160217285156, 0.700909554958343505, 600, 100, 1), -- The Barrens
(@OGUID + 16, 106319, 1, 1, 1, -1385.63916015625, -2732.875732421875, 91.68453216552734375, 4.031712055206298828, 0, 0, -0.90258502960205078, 0.430511653423309326, 600, 100, 1), -- The Barrens
(@OGUID + 17, 106319, 1, 1, 1, -1123.899658203125, -2786.773193359375, 91.68155670166015625, 0.069811686873435974, 0, 0, 0.034898757934570312, 0.999390840530395507, 600, 100, 1), -- The Barrens
(@OGUID + 18, 106319, 1, 1, 1, -1010.4921875, -2335.2568359375, 91.68651580810546875, 1.448621988296508789, 0, 0, 0.662619590759277343, 0.748956084251403808, 600, 100, 1), -- The Barrens
(@OGUID + 19, 106319, 1, 1, 1, -175.802627563476562, -1799.14501953125, 91.66666412353515625, 6.09120035171508789, 0, 0, -0.09584522247314453, 0.995396256446838378, 600, 100, 1), -- The Barrens
(@OGUID + 20, 106319, 1, 1, 1, -52.4683151245117187, -1644.2747802734375, 91.66666412353515625, 0, 0, 0, 0, 1, 600, 100, 1), -- The Barrens
(@OGUID + 21, 106319, 1, 1, 1, 892.03192138671875, -2694.975341796875, 100.2747116088867187, 3.263772249221801757, 0, 0, -0.99813461303710937, 0.061051756143569946, 600, 100, 1), -- The Barrens
(@OGUID + 22, 106319, 1, 1, 1, 72.53287506103515625, -2089.052734375, 91.69596099853515625, 1.117009282112121582, 0, 0, 0.529918670654296875, 0.84804844856262207, 600, 100, 1), -- The Barrens
(@OGUID + 23, 106319, 1, 1, 1, 533.8714599609375, -2135.8125, 92.5964813232421875, 2.809975385665893554, 0, 0, 0.986285209655761718, 0.165049895644187927, 600, 100, 1), -- The Barrens
(@OGUID + 24, 106319, 1, 1, 1, -245.361007690429687, -3332.406494140625, 92.4170989990234375, 4.084071159362792968, 0, 0, -0.8910064697265625, 0.453990638256072998, 600, 100, 1), -- The Barrens (Thorn Hill)
(@OGUID + 25, 106319, 1, 1, 1, -213.471359252929687, -3040.07666015625, 91.66666412353515625, 2.44346022605895996, 0, 0, 0.939692497253417968, 0.34202045202255249, 600, 100, 1), -- The Barrens (Thorn Hill)
(@OGUID + 26, 3660, 1, 1, 1, -1574.719970703125, -3902.169921875, 12.935199737548828, 3.5953800678253174, 0, 0, -0.974370002746582, 0.22495099902153015, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 27, 3660, 1, 1, 1, -1568.4100341796875, -3894.2099609375, 14.49940013885498, 0.40142500400543213, 0, 0, 0.1993670016527176, 0.9799249768257141, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 28, 3660, 1, 1, 1, -1493.2900390625, -3815.570068359375, 24.66790008544922, 5.864309787750244, 0, 0, -0.20791199803352356, 0.9781479835510254, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 29, 3660, 1, 1, 1, -1360.280029296875, -3913.570068359375, 9.116869926452637, 1.3788100481033325, 0, 0, 0.6360780000686646, 0.7716249823570251, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 30, 3660, 1, 1, 1, -1516.98, -3815.31, 22.7504, 3.45576, 0, 0, -0.987688, 0.156436, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 31, 3660, 1, 1, 1, -1726.4, -3830.48, 10.7884, 5.16618, 0, 0, -0.529919, 0.848048, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 32, 3689, 1, 1, 1, -1618.7900390625, -3956.7900390625, -0.229653999209404, 1.6929700374603271, 0, 0, 0.748956024646759, 0.6626200079917908, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 33, 3689, 1, 1, 1, -1850.050048828125, -3819.510009765625, -6.287710189819336, 5.026549816131592, 0, 0, -0.587785005569458, 0.80901700258255, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 34, 3689, 1, 1, 1, -1778.77001953125, -3946.77001953125, -5.787290096282959, 0.4188790023326874, 0, 0, 0.20791199803352356, 0.9781479835510254, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 35, 3689, 1, 1, 1, -1476.8399658203125, -3908.77001953125, -0.34895700216293335, 4.031710147857666, 0, 0, -0.9025850296020508, 0.430512011051178, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 36, 3689, 1, 1, 1, -1136.3800048828125, -4072.169921875, -87.63310241699219, 5.218540191650391, 0, 0, -0.5075380206108093, 0.8616290092468262, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 37, 3689, 1, 1, 1, -1037.300048828125, -3923.909912109375, -73.28119659423828, 1.3788100481033325, 0, 0, 0.6360780000686646, 0.7716249823570251, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 38, 3689, 1, 1, 1, -1035.8399658203125, -3986.77001953125, -75.33070373535156, 5.829400062561035, 0, 0, -0.22495099902153015, 0.974370002746582, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 39, 106319, 1, 1, 1, -1710.458740234375, -3836.7080078125, 11.26461219787597656, 0.558503925800323486, 0, 0, 0.275636672973632812, 0.961261868476867675, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 40, 106319, 1, 1, 1, -1505.7425537109375, -3811.72216796875, 23.423126220703125, 5.654868602752685546, 0, 0, -0.30901622772216796, 0.95105677843093872, 600, 100, 1), -- The Barrens (The Merchant Coast)
(@OGUID + 41, 3689, 1, 1, 1, -2120.47998046875, -3896.260009765625, -10.209500312805176, 1.0471999645233154, 0, 0, 0.5, 0.8660249710083008, 600, 100, 1), -- The Barrens (Northwatch Hold)
(@OGUID + 42, 3689, 1, 1, 1, -2008.1800537109375, -3819.330078125, -9.587860107421875, 2.4958200454711914, 0, 0, 0.9483230113983154, 0.3173060119152069, 600, 100, 1), -- The Barrens (Northwatch Hold)
(@OGUID + 43, 111095, 1, 1, 1, -2214.520751953125, -3689.7890625, 93.447052001953125, 5.497788906097412109, 0, 0, -0.38268280029296875, 0.923879802227020263, 600, 100, 1), -- The Barrens (Northwatch Hold)
(@OGUID + 44, 111095, 1, 1, 1, -2009.5281982421875, -3600.922607421875, 21.75934791564941406, 3.560472726821899414, 0, 0, -0.97814750671386718, 0.207912087440490722, 600, 100, 1), -- The Barrens (Northwatch Hold)
(@OGUID + 45, 106319, 1, 1, 1, 1019.2537841796875, -3119.54638671875, 80.768646240234375, 2.094393253326416015, 0, 0, 0.866024971008300781, 0.50000077486038208, 600, 100, 1), -- The Barrens (The Sludge Fen)
(@OGUID + 46, 3715, 1, 1, 1, -4113.85791015625, -2302.23681640625, 126.2615280151367187, -0.66322320699691772, 0, 0, -0.32556724548339843, 0.945518851280212402, 600, 100, 1), -- The Barrens (Bael Modan)
(@OGUID + 47, 3689, 1, 1, 1, -4049.889892578125, -2390.31005859375, 126.12999725341797, 3.0019500255584717, 0, 0, 0.9975630044937134, 0.0697660967707634, 600, 100, 1), -- The Barrens (Bael'dun Keep)
(@OGUID + 48, 3689, 1, 1, 1, -4070.11, -2380.71, 110.297, 2.04204, 0, 0, 0.85264, 0.522499, 600, 100, 1), -- The Barrens (Bael'dun Keep)
(@OGUID + 49, 3689, 1, 1, 1, -4065, -2404.03, 135.853, 5.72468, 0, 0, -0.275637, 0.961262, 600, 100, 1), -- The Barrens (Bael'dun Keep)
(@OGUID + 50, 3689, 1, 1, 1, -4081.57, -2407.94, 135.856, 1.23918, 0, 0, 0.580703, 0.814116, 600, 100, 1), -- The Barrens (Bael'dun Keep)
(@OGUID + 51, 3689, 1, 1, 1, -4069.14, -2354.85, 108.909, 4.66003, 0, 0, -0.725374, 0.688355, 600, 100, 1), -- The Barrens (Bael'dun Keep)
(@OGUID + 52, 3715, 1, 1, 1, -4040.54, -2384.23, 125.298, 1.95477, 0, 0, 0.829038, 0.559193, 600, 100, 1), -- The Barrens (Bael'dun Keep)
(@OGUID + 53, 3689, 1, 1, 1, -1278.5899658203125, -3934.919921875, -10.439000129699707, 4.223700046539307, 0, 0, -0.8571670055389404, 0.515038013458252, 600, 100, 1), -- The Barrens (The Tidus Stair)
(@OGUID + 54, 3661, 1, 1, 1, -483.76300048828125, -2601.679931640625, 127.86699676513672, 4.223700046539307, 0, 0, -0.8571670055389404, 0.515038013458252, 600, 100, 1), -- The Barrens (The Crossroads & Ratchet)
(@OGUID + 55, 3661, 1, 1, 1, -332.1520080566406, -2559.530029296875, 95.7874984741211, 2.199120044708252, 0, 0, 0.8910070061683655, 0.45399099588394165, 600, 100, 1), -- The Barrens (The Crossroads & Ratchet)
(@OGUID + 56, 3689, 1, 1, 1, -1053.1800537109375, -3788.830078125, -24.937599182128906, 4.415679931640625, 0, 0, -0.8038570284843445, 0.5948230028152466, 600, 100, 1); -- The Barrens (The Crossroads & Ratchet)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2849, 2850, 3660, 3661, 3689, 3715, 106319, 111095) AND `guid` IN (13066, 13068, 13071, 13073, 13074, 13079, 13305, 13309, 13310, 13327, 13338, 13339, 13345, 13346, 13347, 13348, 13349, 13435, 13438, 13439, 13528, 15748, 85777, 85836, 85837, 85842, 85890, 85891, 85892, 85901);

-- Crates with more than one possible entry
DELETE FROM `spawn_entry` WHERE `spawnType` = 1 AND `spawnId` IN (13309, @OGUID + 12, @OGUID + 13, @OGUID + 14, 13305, @OGUID + 26, @OGUID + 27, @OGUID + 28, @OGUID + 29, @OGUID + 30, @OGUID + 31, 13435, 13438, @OGUID + 47, @OGUID + 48, @OGUID + 49, @OGUID + 50, @OGUID + 51);
INSERT INTO `spawn_entry` (`spawnType`, `spawnId`, `Idx`, `entry`, `Probability`) VALUES
(1, 13309, 0, 3660, 1), -- Armor Crate
(1, 13309, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 12, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 12, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 13, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 13, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 14, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 14, 1, 3661, 1), -- Weapon Crate
(1, 13305, 0, 3660, 1), -- Armor Crate
(1, 13305, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 26, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 26, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 27, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 27, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 28, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 28, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 29, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 29, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 30, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 30, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 31, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 31, 1, 3661, 1), -- Weapon Crate
(1, 13435, 0, 3689, 1), -- Weapon Crate
(1, 13435, 1, 3702, 1), -- Armor Crate
(1, 13438, 0, 3689, 1), -- Weapon Crate
(1, 13438, 1, 3702, 1), -- Armor Crate
(1, @OGUID + 47, 0, 3689, 1), -- Weapon Crate
(1, @OGUID + 47, 1, 3702, 1), -- Armor Crate
(1, @OGUID + 48, 0, 3689, 1), -- Weapon Crate
(1, @OGUID + 48, 1, 3702, 1), -- Armor Crate
(1, @OGUID + 49, 0, 3689, 1), -- Weapon Crate
(1, @OGUID + 49, 1, 3702, 1), -- Armor Crate
(1, @OGUID + 50, 0, 3689, 1), -- Weapon Crate
(1, @OGUID + 50, 1, 3702, 1), -- Armor Crate
(1, @OGUID + 51, 0, 3689, 1), -- Weapon Crate
(1, @OGUID + 51, 1, 3695, 1), -- Food Crate
(1, @OGUID + 51, 2, 3702, 1); -- Armor Crate

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 17;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'The Barrens (The Dry Hills) - Chests'),
(@POOL + 1, 1, 'The Barrens (Agama''gor) - Chests'),
(@POOL + 2, 1, 'The Barrens (Bramblescar) - Chests'),
(@POOL + 3, 1, 'The Barrens (Boulder Lode Mine) - Chests'),
(@POOL + 4, 1, 'The Barrens (Blackthorn Ridge) - Chests'),
(@POOL + 5, 1, 'The Barrens (Dreadmist Peak) - Chests'),
(@POOL + 6, 1, 'The Barrens (The Stagnant Oasis) - Chests'),
(@POOL + 7, 1, 'The Barrens - Chests'),
(@POOL + 8, 1, 'The Barrens (Lushwater Oasis) - Chests'),
(@POOL + 9, 1, 'The Barrens (The Forgotten Pools) - Chests'),
(@POOL + 10, 1, 'The Barrens (Thorn Hill) - Chests'),
(@POOL + 11, 1, 'The Barrens (The Merchant Coast) - Chests'),
(@POOL + 12, 1, 'The Barrens (Northwatch Hold) - Chests'),
(@POOL + 13, 1, 'The Barrens (The Sludge Fen) - Chests'),
(@POOL + 14, 1, 'The Barrens (Bael Modan) - Chests'),
(@POOL + 15, 1, 'The Barrens (Bael''dun Keep) - Chests'),
(@POOL + 16, 1, 'The Barrens (The Tidus Stair) - Chests'),
(@POOL + 17, 1, 'The Barrens (The Crossroads & Ratchet) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (13066, 13068, 13071, 13073, 13074, 13079, 13305, 13309, 13310, 13327, 13338, 13339, 13345, 13346, 13347, 13348, 13349, 13435, 13438, 13439, 13528, 15748, 85777, 85836, 85837, 85842, 85890, 85891, 85892, 85901) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 56;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(13066, @POOL + 0, 0, 'The Barrens (The Dry Hills) - Battered Chest (2849)'),
(@OGUID + 0, @POOL + 0, 0, 'The Barrens (The Dry Hills) - Battered Chest (2849)'),
(@OGUID + 1, @POOL + 0, 0, 'The Barrens (The Dry Hills) - Battered Chest (2849)'),
(@OGUID + 2, @POOL + 0, 0, 'The Barrens (The Dry Hills) - Battered Chest (2849)'),
(13068, @POOL + 1, 0, 'The Barrens (Agama''gor) - Battered Chest (2849)'),
(13071, @POOL + 1, 0, 'The Barrens (Agama''gor) - Battered Chest (2849)'),
(85837, @POOL + 1, 0, 'The Barrens (Agama''gor) - Battered Chest (2849)'),
(@OGUID + 3, @POOL + 1, 0, 'The Barrens (Agama''gor) - Battered Chest (2849)'),
(@OGUID + 4, @POOL + 1, 0, 'The Barrens (Agama''gor) - Battered Chest (2849)'),
(@OGUID + 5, @POOL + 1, 0, 'The Barrens (Agama''gor) - Battered Chest (2849)'),
(13073, @POOL + 2, 0, 'The Barrens (Bramblescar) - Battered Chest (2849)'),
(@OGUID + 6, @POOL + 2, 0, 'The Barrens (Bramblescar) - Battered Chest (2849)'),
(@OGUID + 7, @POOL + 2, 0, 'The Barrens (Bramblescar) - Battered Chest (2849)'),
(85836, @POOL + 2, 0, 'The Barrens (Bramblescar) - Battered Chest (2849)'),
(13074, @POOL + 3, 0, 'The Barrens (Boulder Lode Mine) - Battered Chest (2849)'),
(@OGUID + 8, @POOL + 3, 0, 'The Barrens (Boulder Lode Mine) - Battered Chest (2849)'),
(13079, @POOL + 4, 0, 'The Barrens (Blackthorn Ridge) - Solid Chest (2850)'),
(85842, @POOL + 4, 0, 'The Barrens (Blackthorn Ridge) - Solid Chest (2850)'),
(@OGUID + 9, @POOL + 4, 0, 'The Barrens (Blackthorn Ridge) - Solid Chest (2850)'),
(@OGUID + 10, @POOL + 4, 0, 'The Barrens (Blackthorn Ridge) - Solid Chest (2850)'),
(13327, @POOL + 5, 0, 'The Barrens (Dreadmist Peak) - Battered Chest (106319)'),
(85891, @POOL + 5, 0, 'The Barrens (Dreadmist Peak) - Battered Chest (106319)'),
(13338, @POOL + 6, 0, 'The Barrens (The Stagnant Oasis) - Battered Chest (106319)'),
(@OGUID + 11, @POOL + 6, 0, 'The Barrens (The Stagnant Oasis) - Battered Chest (106319)'),
(13309, @POOL + 7, 0, 'The Barrens - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 12, @POOL + 7, 0, 'The Barrens - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 13, @POOL + 7, 0, 'The Barrens - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 14, @POOL + 7, 0, 'The Barrens - Armor Crate / Weapon Crate (3660, 3661)'),
(13339, @POOL + 7, 0, 'The Barrens - Battered Chest (106319)'),
(13346, @POOL + 7, 0, 'The Barrens - Battered Chest (106319)'),
(@OGUID + 15, @POOL + 7, 0, 'The Barrens - Battered Chest (106319)'),
(@OGUID + 16, @POOL + 7, 0, 'The Barrens - Battered Chest (106319)'),
(@OGUID + 17, @POOL + 7, 0, 'The Barrens - Battered Chest (106319)'),
(@OGUID + 18, @POOL + 7, 0, 'The Barrens - Battered Chest (106319)'),
(@OGUID + 19, @POOL + 7, 0, 'The Barrens - Battered Chest (106319)'),
(@OGUID + 20, @POOL + 7, 0, 'The Barrens - Battered Chest (106319)'),
(@OGUID + 21, @POOL + 7, 0, 'The Barrens - Battered Chest (106319)'),
(@OGUID + 22, @POOL + 7, 0, 'The Barrens - Battered Chest (106319)'),
(@OGUID + 23, @POOL + 7, 0, 'The Barrens - Battered Chest (106319)'),
(13345, @POOL + 8, 0, 'The Barrens (Lushwater Oasis) - Battered Chest (106319)'),
(85892, @POOL + 8, 0, 'The Barrens (Lushwater Oasis) - Battered Chest (106319)'),
(13347, @POOL + 9, 0, 'The Barrens (The Forgotten Pools) - Battered Chest (106319)'),
(13348, @POOL + 10, 0, 'The Barrens (Thorn Hill) - Battered Chest (106319)'),
(@OGUID + 24, @POOL + 10, 0, 'The Barrens (Thorn Hill) - Battered Chest (106319)'),
(@OGUID + 25, @POOL + 10, 0, 'The Barrens (Thorn Hill) - Battered Chest (106319)'),
(13305, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 26, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 27, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 28, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 29, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 30, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 31, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Armor Crate / Weapon Crate (3660, 3661)'),
(13439, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Weapon Crate (3689)'),
(@OGUID + 32, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Weapon Crate (3689)'),
(@OGUID + 33, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Weapon Crate (3689)'),
(@OGUID + 34, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Weapon Crate (3689)'),
(@OGUID + 35, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Weapon Crate (3689)'),
(@OGUID + 36, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Weapon Crate (3689)'),
(@OGUID + 37, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Weapon Crate (3689)'),
(@OGUID + 38, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Weapon Crate (3689)'),
(13349, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Battered Chest (106319)'),
(85777, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Battered Chest (106319)'),
(@OGUID + 39, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Battered Chest (106319)'),
(@OGUID + 40, @POOL + 11, 0, 'The Barrens (The Merchant Coast) - Battered Chest (106319)'),
(@OGUID + 41, @POOL + 12, 0, 'The Barrens (Northwatch Hold) - Weapon Crate (3689)'),
(@OGUID + 42, @POOL + 12, 0, 'The Barrens (Northwatch Hold) - Weapon Crate (3689)'),
(15748, @POOL + 12, 0, 'The Barrens (Northwatch Hold) - Tattered Chest (111095)'),
(@OGUID + 43, @POOL + 12, 0, 'The Barrens (Northwatch Hold) - Tattered Chest (111095)'),
(@OGUID + 44, @POOL + 12, 0, 'The Barrens (Northwatch Hold) - Tattered Chest (111095)'),
(85890, @POOL + 13, 0, 'The Barrens (The Sludge Fen) - Battered Chest (106319)'),
(@OGUID + 45, @POOL + 13, 0, 'The Barrens (The Sludge Fen) - Battered Chest (106319)'),
(@OGUID + 46, @POOL + 14, 0, 'The Barrens (Bael Modan) - Tattered Chest (3715)'),
(13435, @POOL + 15, 0, 'The Barrens (Bael''dun Keep) - Weapon Crate / Armor Crate (3689, 3702)'),
(13438, @POOL + 15, 0, 'The Barrens (Bael''dun Keep) - Weapon Crate / Armor Crate (3689, 3702)'),
(@OGUID + 47, @POOL + 15, 0, 'The Barrens (Bael''dun Keep) - Weapon Crate / Armor Crate (3689, 3702)'),
(@OGUID + 48, @POOL + 15, 0, 'The Barrens (Bael''dun Keep) - Weapon Crate / Armor Crate (3689, 3702)'),
(@OGUID + 49, @POOL + 15, 0, 'The Barrens (Bael''dun Keep) - Weapon Crate / Armor Crate (3689, 3702)'),
(@OGUID + 50, @POOL + 15, 0, 'The Barrens (Bael''dun Keep) - Weapon Crate / Armor Crate (3689, 3702)'),
(@OGUID + 51, @POOL + 15, 0, 'The Barrens (Bael''dun Keep) - Weapon Crate / Food Crate / Armor Crate (3689, 3695, 3702)'),
(13528, @POOL + 15, 0, 'The Barrens (Bael''dun Keep) - Tattered Chest (3715)'),
(85901, @POOL + 15, 0, 'The Barrens (Bael''dun Keep) - Tattered Chest (3715)'),
(@OGUID + 52, @POOL + 15, 0, 'The Barrens (Bael''dun Keep) - Tattered Chest (3715)'),
(@OGUID + 53, @POOL + 16, 0, 'The Barrens (The Tidus Stair) - Weapon Crate (3689)'),
(13310, @POOL + 17, 0, 'The Barrens (The Crossroads & Ratchet) - Weapon Crate (3661)'),
(@OGUID + 54, @POOL + 17, 0, 'The Barrens (The Crossroads & Ratchet) - Weapon Crate (3661)'),
(@OGUID + 55, @POOL + 17, 0, 'The Barrens (The Crossroads & Ratchet) - Weapon Crate (3661)'),
(@OGUID + 56, @POOL + 17, 0, 'The Barrens (The Crossroads & Ratchet) - Weapon Crate (3689)');

-- Darkshore
SET @OGUID := 7200;
SET @POOL := 16376;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2849, 3660, 106319) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 28;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2849, 1, 1, 1, 4547.064453125, 153.5538177490234375, 59.66144561767578125, 1.815141916275024414, 0, 0, 0.788010597229003906, 0.615661680698394775, 600, 100, 1), -- Darkshore (Twilight Vale)
(@OGUID + 1, 2849, 1, 1, 1, 4643.390625, 139.2725677490234375, 58.35699462890625, 0.366517573595046997, 0, 0, 0.182234764099121093, 0.98325502872467041, 600, 100, 1), -- Darkshore (Twilight Vale)
(@OGUID + 2, 2849, 1, 1, 1, 7194.4287109375, -718.40704345703125, 94.12323760986328125, -1.51843619346618652, 0, 0, -0.6883544921875, 0.725374460220336914, 600, 100, 1), -- Darkshore (Tower of Althalaxx)
(@OGUID + 3, 2849, 1, 1, 1, 7186.09765625, -746.37371826171875, 69.96671295166015625, -0.29670521616935729, 0, 0, -0.14780902862548828, 0.989015936851501464, 600, 100, 1), -- Darkshore (Tower of Althalaxx)
(@OGUID + 4, 2849, 1, 1, 1, 7357.41650390625, -1019.1875, 32.04030990600585937, 1.815141916275024414, 0, 0, 0.788010597229003906, 0.615661680698394775, 600, 100, 1), -- Darkshore (Ruins of Mathystra)
(@OGUID + 5, 2849, 1, 1, 1, 7644.4921875, -909.22100830078125, 18.49289321899414062, 5.166176319122314453, 0, 0, -0.52991867065429687, 0.84804844856262207, 600, 100, 1), -- Darkshore (Ruins of Mathystra)
(@OGUID + 6, 2849, 1, 1, 1, 7355.87353515625, -799.52984619140625, 8.239165306091308593, 6.248279094696044921, 0, 0, -0.01745223999023437, 0.999847710132598876, 600, 100, 1), -- Darkshore (Ruins of Mathystra)
(@OGUID + 7, 106319, 1, 1, 1, 5792.47119140625, 214.8956146240234375, 30.03948402404785156, 3.036838293075561523, 0, 0, 0.998628616333007812, 0.052353221923112869, 600, 100, 1), -- Darkshore (Ameth'Aran)
(@OGUID + 8, 106319, 1, 1, 1, 6744.828125, -207.430557250976562, 33.76746749877929687, 3.159062385559082031, 0, 0, -0.99996185302734375, 0.008734640665352344, 600, 100, 1), -- Darkshore (Bashal'Aran)
(@OGUID + 9, 106319, 1, 1, 1, 7214.8466796875, -386.904937744140625, -3.55926990509033203, 0.506144583225250244, 0, 0, 0.250379562377929687, 0.968147754669189453, 600, 100, 1), -- Darkshore (Cliffspring River)
(@OGUID + 10, 2849, 1, 1, 1, 4626.4150390625, 624.67779541015625, 6.105500221252441406, 5.969027042388916015, 0, 0, -0.1564340591430664, 0.987688362598419189, 600, 100, 1), -- Darkshore (Remtravel's Excavation)
(@OGUID + 11, 2849, 1, 1, 1, 4552.87255859375, 566.421875, 1.350736021995544433, 0.994837164878845214, 0, 0, 0.477158546447753906, 0.878817260265350341, 600, 100, 1), -- Darkshore (Remtravel's Excavation)
(@OGUID + 12, 2849, 1, 1, 1, 7443.6494140625, 49.55241012573242187, 1.679695010185241699, 4.014260292053222656, 0, 0, -0.90630722045898437, 0.422619491815567016, 600, 100, 1), -- Darkshore (Mist's Edge)
(@OGUID + 13, 3660, 1, 1, 1, 7046.27001953125, 407.3689880371094, -22.604000091552734, 2.0420401096343994, 0, 0, 0.8526399731636047, 0.5224990248680115, 600, 100, 1), -- Darkshore (Mist's Edge)
(@OGUID + 14, 3660, 1, 1, 1, 7133.91015625, 303.5660095214844, -40.987098693847656, 3.7699100971221924, 0, 0, -0.9510560035705566, 0.30901700258255005, 600, 100, 1), -- Darkshore (Mist's Edge)
(@OGUID + 15, 3660, 1, 1, 1, 7444.919921875, -227.19500732421875, -0.2146179974079132, 3.682650089263916, 0, 0, -0.9636300206184387, 0.2672410011291504, 600, 100, 1), -- Darkshore (Mist's Edge)
(@OGUID + 16, 3660, 1, 1, 1, 7558.18994140625, -376.2349853515625, -1.8743400573730469, 1.3788100481033325, 0, 0, 0.6360780000686646, 0.7716249823570251, 600, 100, 1), -- Darkshore (Mist's Edge)
(@OGUID + 17, 3660, 1, 1, 1, 8059.06982421875, -1012.4500122070312, -6.4479498863220215, 0.7679439783096313, 0, 0, 0.37460601329803467, 0.927183985710144, 600, 100, 1), -- Darkshore (Mist's Edge)
(@OGUID + 18, 3660, 1, 1, 1, 7131.98, 345.849, -41.7792, 5.65487, 0, 0, -0.309016, 0.951057, 600, 100, 1), -- Darkshore (Mist's Edge)
(@OGUID + 19, 3660, 1, 1, 1, 7457.84, -103.508, -0.007202, 6.02139, 0, 0, -0.130526, 0.991445, 600, 100, 1), -- Darkshore (Mist's Edge)
(@OGUID + 20, 3660, 1, 1, 1, 7439.02, 114.653, -0.157941, 1.79769, 0, 0, 0.782608, 0.622515, 600, 100, 1), -- Darkshore (Mist's Edge)
(@OGUID + 21, 106319, 1, 1, 1, 7549.9775390625, 315.377655029296875, -3.9637160301208496, 4.572763919830322265, 0, 0, -0.75470924377441406, 0.656059443950653076, 600, 100, 1), -- Darkshore (Mist's Edge)
(@OGUID + 22, 106319, 1, 1, 1, 6826.177734375, -703.0545654296875, 64.20369720458984375, 2.007128477096557617, 0, 0, 0.84339141845703125, 0.537299633026123046, 600, 100, 1), -- Darkshore (Cliffspring Falls)
(@OGUID + 23, 106319, 1, 1, 1, 6750.86865234375, -694.53485107421875, 89.588592529296875, 5.305802345275878906, 0, 0, -0.46947097778320312, 0.882947921752929687, 600, 100, 1), -- Darkshore (Cliffspring Falls)
(@OGUID + 24, 106319, 1, 1, 1, 6719.12255859375, -642.52593994140625, 69.52506256103515625, 5.6897735595703125, 0, 0, -0.29237174987792968, 0.956304728984832763, 600, 100, 1), -- Darkshore (Cliffspring Falls)
(@OGUID + 25, 3660, 1, 1, 1, 5470.4501953125, 583.1380004882812, -0.04548000171780586, 5.096360206604004, 0, 0, -0.5591930150985718, 0.8290380239486694, 600, 100, 1), -- Darkshore (Twilight Shore)
(@OGUID + 26, 3660, 1, 1, 1, 5566.7998046875, 575.27099609375, -1.7253199815750122, 5.218540191650391, 0, 0, -0.5075380206108093, 0.8616290092468262, 600, 100, 1), -- Darkshore (Twilight Shore)
(@OGUID + 27, 3660, 1, 1, 1, 5404.55, 534.358, 0.043727, 2.28638, 0, 0, 0.909961, 0.414694, 600, 100, 1), -- Darkshore (Twilight Shore)
(@OGUID + 28, 3660, 1, 1, 1, 6103.4599609375, 815.6329956054688, -33.419498443603516, 2.617990016937256, 0, 0, 0.9659249782562256, 0.2588210105895996, 600, 100, 1); -- Darkshore (The Long Wash)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2849, 3660, 3661, 106319) AND `guid` IN (48492, 48531, 48537, 48602, 48623, 48651, 48695, 48727, 48756, 48765, 48774, 85655, 85656, 85657, 85658, 85659, 85812, 85813);

-- Crates with more than one possible entry
DELETE FROM `spawn_entry` WHERE `spawnType` = 1 AND `spawnId` IN (48651, 48765, 48774, @OGUID + 13, @OGUID + 14, @OGUID + 15, @OGUID + 16, @OGUID + 17, @OGUID + 18, @OGUID + 19, @OGUID + 20, @OGUID + 25, @OGUID + 26, @OGUID + 27, @OGUID + 28);
INSERT INTO `spawn_entry` (`spawnType`, `spawnId`, `Idx`, `entry`, `Probability`) VALUES
(1, 48651, 0, 3660, 1), -- Armor Crate
(1, 48651, 1, 3661, 1), -- Weapon Crate
(1, 48765, 0, 3660, 1), -- Armor Crate
(1, 48765, 1, 3661, 1), -- Weapon Crate
(1, 48774, 0, 3660, 1), -- Armor Crate
(1, 48774, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 13, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 13, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 14, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 14, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 15, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 15, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 16, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 16, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 17, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 17, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 18, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 18, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 19, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 19, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 20, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 20, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 25, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 25, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 26, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 26, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 27, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 27, 1, 3661, 1), -- Weapon Crate
(1, @OGUID + 28, 0, 3660, 1), -- Armor Crate
(1, @OGUID + 28, 1, 3661, 1); -- Weapon Crate

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 11;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Darkshore (Twilight Vale) - Chests'),
(@POOL + 1, 1, 'Darkshore (The Master''s Glaive) - Chests'),
(@POOL + 2, 1, 'Darkshore (Tower of Althalaxx) - Chests'),
(@POOL + 3, 1, 'Darkshore (Ruins of Mathystra) - Chests'),
(@POOL + 4, 1, 'Darkshore (Ameth''Aran) - Chests'),
(@POOL + 5, 1, 'Darkshore (Bashal''Aran) - Chests'),
(@POOL + 6, 1, 'Darkshore (Cliffspring River) - Chests'),
(@POOL + 7, 1, 'Darkshore (Remtravel''s Excavation) - Chests'),
(@POOL + 8, 1, 'Darkshore (Mist''s Edge) - Chests'),
(@POOL + 9, 1, 'Darkshore (Cliffspring Falls) - Chests'),
(@POOL + 10, 1, 'Darkshore (Twilight Shore) - Chests'),
(@POOL + 11, 1, 'Darkshore (The Long Wash) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (48492, 48531, 48537, 48602, 48623, 48651, 48695, 48727, 48756, 48765, 48774, 85655, 85656, 85657, 85658, 85659, 85812, 85813) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 28;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(48492, @POOL + 0, 0, 'Darkshore (Twilight Vale) - Battered Chest (2849)'),
(@OGUID + 0, @POOL + 0, 0, 'Darkshore (Twilight Vale) - Battered Chest (2849)'),
(@OGUID + 1, @POOL + 0, 0, 'Darkshore (Twilight Vale) - Battered Chest (2849)'),
(48537, @POOL + 0, 0, 'Darkshore (Twilight Vale) - Battered Chest (106319)'),
(48531, @POOL + 1, 0, 'Darkshore (The Master''s Glaive) - Battered Chest (2849)'),
(48727, @POOL + 2, 0, 'Darkshore (Tower of Althalaxx) - Battered Chest (2849)'),
(@OGUID + 2, @POOL + 2, 0, 'Darkshore (Tower of Althalaxx) - Battered Chest (2849)'),
(@OGUID + 3, @POOL + 2, 0, 'Darkshore (Tower of Althalaxx) - Battered Chest (2849)'),
(48756, @POOL + 3, 0, 'Darkshore (Ruins of Mathystra) - Battered Chest (2849)'),
(@OGUID + 4, @POOL + 3, 0, 'Darkshore (Ruins of Mathystra) - Battered Chest (2849)'),
(85656, @POOL + 3, 0, 'Darkshore (Ruins of Mathystra) - Battered Chest (2849)'),
(85657, @POOL + 3, 0, 'Darkshore (Ruins of Mathystra) - Battered Chest (2849)'),
(85658, @POOL + 3, 0, 'Darkshore (Ruins of Mathystra) - Battered Chest (2849)'),
(85659, @POOL + 3, 0, 'Darkshore (Ruins of Mathystra) - Battered Chest (2849)'),
(@OGUID + 5, @POOL + 3, 0, 'Darkshore (Ruins of Mathystra) - Battered Chest (2849)'),
(@OGUID + 6, @POOL + 3, 0, 'Darkshore (Ruins of Mathystra) - Battered Chest (2849)'),
(48602, @POOL + 4, 0, 'Darkshore (Ameth''Aran) - Battered Chest (106319)'),
(@OGUID + 7, @POOL + 4, 0, 'Darkshore (Ameth''Aran) - Battered Chest (106319)'),
(48623, @POOL + 5, 0, 'Darkshore (Bashal''Aran) - Battered Chest (106319)'),
(@OGUID + 8, @POOL + 5, 0, 'Darkshore (Bashal''Aran) - Battered Chest (106319)'),
(@OGUID + 9, @POOL + 6, 0, 'Darkshore (Cliffspring River) - Battered Chest (106319)'),
(85655, @POOL + 7, 0, 'Darkshore (Remtravel''s Excavation) - Battered Chest (2849)'),
(@OGUID + 10, @POOL + 7, 0, 'Darkshore (Remtravel''s Excavation) - Battered Chest (2849)'),
(@OGUID + 11, @POOL + 7, 0, 'Darkshore (Remtravel''s Excavation) - Battered Chest (2849)'),
(85812, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Battered Chest (2849)'),
(@OGUID + 12, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Battered Chest (2849)'),
(48651, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Armor Crate / Weapon Crate (3660, 3661)'),
(48765, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Armor Crate / Weapon Crate (3660, 3661)'),
(48774, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 13, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 14, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 15, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 16, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 17, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 18, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 19, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 20, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Armor Crate / Weapon Crate (3660, 3661)'),
(85813, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Battered Chest (106319)'),
(@OGUID + 21, @POOL + 8, 0, 'Darkshore (Mist''s Edge) - Battered Chest (106319)'),
(48695, @POOL + 9, 0, 'Darkshore (Cliffspring Falls) - Battered Chest (106319)'),
(@OGUID + 22, @POOL + 9, 0, 'Darkshore (Cliffspring Falls) - Battered Chest (106319)'),
(@OGUID + 23, @POOL + 9, 0, 'Darkshore (Cliffspring Falls) - Battered Chest (106319)'),
(@OGUID + 24, @POOL + 9, 0, 'Darkshore (Cliffspring Falls) - Battered Chest (106319)'),
(@OGUID + 25, @POOL + 10, 0, 'Darkshore (Twilight Shore) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 26, @POOL + 10, 0, 'Darkshore (Twilight Shore) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 27, @POOL + 10, 0, 'Darkshore (Twilight Shore) - Armor Crate / Weapon Crate (3660, 3661)'),
(@OGUID + 28, @POOL + 11, 0, 'Darkshore (The Long Wash) - Armor Crate / Weapon Crate (3660, 3661)');

-- Desolace
SET @OGUID := 1917;
SET @POOL := 16388;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2855, 2857) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 11;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2855, 1, 1, 1, -794.72930908203125, 930.1612548828125, 90.75742340087890625, 2.164205551147460937, 0, 0, 0.882946968078613281, 0.469472706317901611, 600, 100, 1), -- Desolace (Kolkar Village)
(@OGUID + 1, 2855, 1, 1, 1, -961.2530517578125, 880.8018798828125, 91.5103302001953125, 2.164205789566040039, 0, 0, 0.882946968078613281, 0.469472706317901611, 600, 100, 1), -- Desolace (Kolkar Village)
(@OGUID + 2, 2855, 1, 1, 1, -1054.4442138671875, 1008.36871337890625, 90.52603912353515625, 1.570795774459838867, 0, 0, 0.707106590270996093, 0.707106947898864746, 600, 100, 1), -- Desolace (Kolkar Village)
(@OGUID + 3, 2855, 1, 1, 1, -403.130157470703125, 1876.429443359375, 128.4099273681640625, -1.44862210750579833, 0, 0, -0.66261959075927734, 0.748956084251403808, 600, 100, 1), -- Desolace (Thunder Axe Fortress)
(@OGUID + 4, 2855, 1, 1, 1, -127.377906799316406, 869.74176025390625, 119.0953369140625, 2.478367090225219726, 0, 0, 0.94551849365234375, 0.325568377971649169, 600, 100, 1), -- Desolace (Sargeron)
(@OGUID + 5, 2855, 1, 1, 1, -339.985687255859375, 838.23394775390625, 99.05867767333984375, 3.857182979583740234, 0, 0, -0.93667125701904296, 0.350209832191467285, 600, 100, 1), -- Desolace (Sargeron)
(@OGUID + 6, 2857, 1, 1, 1, -1364.1707763671875, 2916.202880859375, 127.2533111572265625, -1.79768872261047363, 0, 0, -0.7826080322265625, 0.622514784336090087, 600, 100, 1), -- Desolace (Valley of Spears)
(@OGUID + 7, 2857, 1, 1, 1, -1200.007080078125, 2761.32275390625, 111.421356201171875, 1.500982880592346191, 0, 0, 0.681998252868652343, 0.731353819370269775, 600, 100, 1), -- Desolace (Valley of Spears)
(@OGUID + 8, 2857, 1, 1, 1, -1191.4024658203125, 2860.778564453125, 139.0045928955078125, -0.7155848741531372, 0, 0, -0.35020732879638671, 0.936672210693359375, 600, 100, 1), -- Desolace (Valley of Spears)
(@OGUID + 9, 2857, 1, 1, 1, -1133.8511962890625, 2694.591796875, 111.4135589599609375, 2.932138919830322265, 0, 0, 0.994521141052246093, 0.104535527527332305, 600, 100, 1), -- Desolace (Valley of Spears)
(@OGUID + 10, 2857, 1, 1, 1, -1905.2044677734375, 998.87286376953125, 90.61100006103515625, 5.672322273254394531, 0, 0, -0.3007049560546875, 0.953717231750488281, 600, 100, 1), -- Desolace (Magram Village)
(@OGUID + 11, 2857, 1, 1, 1, -1902.3367919921875, 1107.6822509765625, 92.3415069580078125, 0.122172988951206207, 0, 0, 0.061048507690429687, 0.998134791851043701, 600, 100, 1); -- Desolace (Magram Village)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2855, 2857) AND `guid` IN (30169, 30170, 30171, 30178, 30182, 30183, 30184, 85697, 85712, 85713, 85852, 85853, 85861, 85862, 85863);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 6;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Desolace (Kolkar Village) - Chests'),
(@POOL + 1, 1, 'Desolace (Thunder Axe Fortress) - Chests'),
(@POOL + 2, 1, 'Desolace (Sargeron) - Chests'),
(@POOL + 3, 1, 'Desolace (Valley of Spears) - Chests'),
(@POOL + 4, 1, 'Desolace (Magram Village) - Chests'),
(@POOL + 5, 1, 'Desolace (Bolgan''s Hole) - Chests'),
(@POOL + 6, 1, 'Desolace (Gelkis Village) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (30169, 30170, 30171, 30178, 30182, 30183, 30184, 85697, 85712, 85713, 85852, 85853, 85861, 85862, 85863) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 11;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(30169, @POOL + 0, 0, 'Desolace (Kolkar Village) - Solid Chest (2855)'),
(@OGUID + 0, @POOL + 0, 0, 'Desolace (Kolkar Village) - Solid Chest (2855)'),
(@OGUID + 1, @POOL + 0, 0, 'Desolace (Kolkar Village) - Solid Chest (2855)'),
(@OGUID + 2, @POOL + 0, 0, 'Desolace (Kolkar Village) - Solid Chest (2855)'),
(30170, @POOL + 1, 0, 'Desolace (Thunder Axe Fortress) - Solid Chest (2855)'),
(@OGUID + 3, @POOL + 1, 0, 'Desolace (Thunder Axe Fortress) - Solid Chest (2855)'),
(85697, @POOL + 1, 0, 'Desolace (Thunder Axe Fortress) - Solid Chest (2855)'),
(85853, @POOL + 1, 0, 'Desolace (Thunder Axe Fortress) - Solid Chest (2855)'),
(30171, @POOL + 2, 0, 'Desolace (Sargeron) - Solid Chest (2855)'),
(85852, @POOL + 2, 0, 'Desolace (Sargeron) - Solid Chest (2855)'),
(@OGUID + 4, @POOL + 2, 0, 'Desolace (Sargeron) - Solid Chest (2855)'),
(@OGUID + 5, @POOL + 2, 0, 'Desolace (Sargeron) - Solid Chest (2855)'),
(30182, @POOL + 3, 0, 'Desolace (Valley of Spears) - Solid Chest (2857)'),
(30184, @POOL + 3, 0, 'Desolace (Valley of Spears) - Solid Chest (2857)'),
(85861, @POOL + 3, 0, 'Desolace (Valley of Spears) - Solid Chest (2857)'),
(@OGUID + 6, @POOL + 3, 0, 'Desolace (Valley of Spears) - Solid Chest (2857)'),
(@OGUID + 7, @POOL + 3, 0, 'Desolace (Valley of Spears) - Solid Chest (2857)'),
(@OGUID + 8, @POOL + 3, 0, 'Desolace (Valley of Spears) - Solid Chest (2857)'),
(@OGUID + 9, @POOL + 3, 0, 'Desolace (Valley of Spears) - Solid Chest (2857)'),
(30183, @POOL + 4, 0, 'Desolace (Magram Village) - Solid Chest (2857)'),
(85713, @POOL + 4, 0, 'Desolace (Magram Village) - Solid Chest (2857)'),
(85862, @POOL + 4, 0, 'Desolace (Magram Village) - Solid Chest (2857)'),
(@OGUID + 10, @POOL + 4, 0, 'Desolace (Magram Village) - Solid Chest (2857)'),
(@OGUID + 11, @POOL + 4, 0, 'Desolace (Magram Village) - Solid Chest (2857)'),
(30178, @POOL + 5, 0, 'Desolace (Bolgan''s Hole) - Solid Chest (2857)'),
(85712, @POOL + 5, 0, 'Desolace (Bolgan''s Hole) - Solid Chest (2857)'),
(85863, @POOL + 6, 0, 'Desolace (Gelkis Village) - Solid Chest (2857)');

-- Dustwallow Marsh
SET @OGUID := 2824;
SET @POOL := 16395;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2857, 4149) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 12;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2857, 1, 1, 1, -2609.920166015625, -4002.3525390625, 4.118601799011230468, 0.052358884364366531, 0, 0, 0.02617645263671875, 0.999657332897186279, 600, 100, 1), -- Dustwallow Marsh (Dreadmurk Shore)
(@OGUID + 1, 2857, 1, 1, 1, -2668.695068359375, -4211.16552734375, 0.174255996942520141, 3.019413232803344726, 0, 0, 0.998134613037109375, 0.061051756143569946, 600, 100, 1), -- Dustwallow Marsh (Dreadmurk Shore)
(@OGUID + 2, 4149, 1, 1, 1, -4246.85791015625, -3914.4453125, -10.1359109878540039, -1.34390127658843994, 0, 0, -0.6225137710571289, 0.78260880708694458, 600, 100, 1), -- Dustwallow Marsh (Tidefury Cove)
(@OGUID + 3, 4149, 1, 1, 1, -4232.9541015625, -3921.109375, -15.8423442840576171, -0.36651927232742309, 0, 0, 0.182235583662986755, -0.98325490951538085, 600, 100, 1), -- Dustwallow Marsh (Tidefury Cove)
(@OGUID + 4, 4149, 1, 1, 1, -4333.27197265625, -3228.57763671875, 34.59726715087890625, -1.04719769954681396, 0, 0, 0.500000059604644775, -0.8660253882408142, 600, 100, 1), -- Dustwallow Marsh (Stonemaul Ruins)
(@OGUID + 5, 4149, 1, 1, 1, -4374.52685546875, -3330.37353515625, 34.87257766723632812, 0.139626353979110717, 0, 0, 0.069756470620632171, 0.997564077377319335, 600, 100, 1), -- Dustwallow Marsh (Stonemaul Ruins)
(@OGUID + 6, 4149, 1, 1, 1, -4583.67529296875, -3553.670654296875, 30.10464096069335937, 0.837758004665374755, 0, 0, 0.406736642122268676, 0.913545429706573486, 600, 100, 1), -- Dustwallow Marsh (The Dragonmurk)
(@OGUID + 7, 4149, 1, 1, 1, -3633.95751953125, -4060.175048828125, -5.87566280364990234, 2.0245819091796875, 0, 0, 0.848048090934753417, 0.529919266700744628, 600, 100, 1), -- Dustwallow Marsh (Dustwallow Bay)
(@OGUID + 8, 4149, 1, 1, 1, -4294.94970703125, -3006.74755859375, 34.6152496337890625, 1.29154360294342041, 0, 0, 0.601814985275268554, 0.798635542392730712, 600, 100, 1), -- Dustwallow Marsh (The Den of Flame)
(@OGUID + 9, 2857, 1, 1, 1, -2817.18994140625, -2582.320068359375, 33.24359893798828, -0.4886910021305084, 0, 0, -0.24192099273204803, 0.9702960252761841, 600, 100, 1), -- Dustwallow Marsh (Darkmist Cavern)
(@OGUID + 10, 2857, 1, 1, 1, -2757.037353515625, -2596.206298828125, 28.89898109436035156, 5.811946868896484375, 0, 0, -0.2334451675415039, 0.972369968891143798, 600, 100, 1), -- Dustwallow Marsh (Darkmist Cavern)
(@OGUID + 11, 4149, 1, 1, 1, -4606.16015625, -3779.072509765625, 38.6056, 3.141592741012573242, 0, 0, -1, 0, 600, 100, 1), -- Dustwallow Marsh (Wyrmbog)
(@OGUID + 12, 4149, 1, 1, 1, -4470.8193359375, -2962.085205078125, 26.49689102172851562, 5.375615119934082031, 0, 0, -0.4383707046508789, 0.898794233798980712, 600, 100, 1); -- Dustwallow Marsh

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2857, 4149) AND `guid` IN (9096, 11755, 13632, 14618, 14619, 14931, 40758, 40772, 40796, 85706, 85709, 85714, 85718, 85721, 85722, 85734, 85735, 85864, 87386);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 9;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Dustwallow Marsh (Dreadmurk Shore) - Chests'),
(@POOL + 1, 1, 'Dustwallow Marsh (Tidefury Cove) - Chests'),
(@POOL + 2, 1, 'Dustwallow Marsh (Stonemaul Ruins) - Chests'),
(@POOL + 3, 1, 'Dustwallow Marsh (The Dragonmurk) - Chests'),
(@POOL + 4, 1, 'Dustwallow Marsh (Dustwallow Bay) - Chests'),
(@POOL + 5, 1, 'Dustwallow Marsh (The Den of Flame) - Chests'),
(@POOL + 6, 1, 'Dustwallow Marsh (Darkmist Cavern) - Chests'),
(@POOL + 7, 1, 'Dustwallow Marsh (Wyrmbog) - Chests'),
(@POOL + 8, 1, 'Dustwallow Marsh (Emberstrife''s Den) - Chests'),
(@POOL + 9, 1, 'Dustwallow Marsh - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (9096, 11755, 13632, 14618, 14619, 14931, 40758, 40772, 40796, 85706, 85709, 85714, 85718, 85721, 85722, 85734, 85735, 85864, 87386) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 12;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(9096, @POOL + 0, 0, 'Dustwallow Marsh (Dreadmurk Shore) - Solid Chest (2857)'),
(11755, @POOL + 0, 0, 'Dustwallow Marsh (Dreadmurk Shore) - Solid Chest (2857)'),
(13632, @POOL + 0, 0, 'Dustwallow Marsh (Dreadmurk Shore) - Solid Chest (2857)'),
(@OGUID + 0, @POOL + 0, 0, 'Dustwallow Marsh (Dreadmurk Shore) - Solid Chest (2857)'),
(85706, @POOL + 0, 0, 'Dustwallow Marsh (Dreadmurk Shore) - Solid Chest (2857)'),
(85709, @POOL + 0, 0, 'Dustwallow Marsh (Dreadmurk Shore) - Solid Chest (2857)'),
(85714, @POOL + 0, 0, 'Dustwallow Marsh (Dreadmurk Shore) - Solid Chest (2857)'),
(85864, @POOL + 0, 0, 'Dustwallow Marsh (Dreadmurk Shore) - Solid Chest (2857)'),
(87386, @POOL + 0, 0, 'Dustwallow Marsh (Dreadmurk Shore) - Solid Chest (2857)'),
(@OGUID + 1, @POOL + 0, 0, 'Dustwallow Marsh (Dreadmurk Shore) - Solid Chest (2857)'),
(14619, @POOL + 1, 0, 'Dustwallow Marsh (Tidefury Cove) - Solid Chest (4149)'),
(14931, @POOL + 1, 0, 'Dustwallow Marsh (Tidefury Cove) - Solid Chest (4149)'),
(@OGUID + 2, @POOL + 1, 0, 'Dustwallow Marsh (Tidefury Cove) - Solid Chest (4149)'),
(@OGUID + 3, @POOL + 1, 0, 'Dustwallow Marsh (Tidefury Cove) - Solid Chest (4149)'),
(85721, @POOL + 1, 0, 'Dustwallow Marsh (Tidefury Cove) - Solid Chest (4149)'),
(85722, @POOL + 1, 0, 'Dustwallow Marsh (Tidefury Cove) - Solid Chest (4149)'),
(40772, @POOL + 2, 0, 'Dustwallow Marsh (Stonemaul Ruins) - Solid Chest (4149)'),
(@OGUID + 4, @POOL + 2, 0, 'Dustwallow Marsh (Stonemaul Ruins) - Solid Chest (4149)'),
(@OGUID + 5, @POOL + 2, 0, 'Dustwallow Marsh (Stonemaul Ruins) - Solid Chest (4149)'),
(85735, @POOL + 2, 0, 'Dustwallow Marsh (Stonemaul Ruins) - Solid Chest (4149)'),
(@OGUID + 6, @POOL + 3, 0, 'Dustwallow Marsh (The Dragonmurk) - Solid Chest (4149)'),
(@OGUID + 7, @POOL + 4, 0, 'Dustwallow Marsh (Dustwallow Bay) - Solid Chest (4149)'),
(85718, @POOL + 4, 0, 'Dustwallow Marsh (Dustwallow Bay) - Solid Chest (4149)'),
(40796, @POOL + 5, 0, 'Dustwallow Marsh (The Den of Flame) - Solid Chest (4149)'),
(@OGUID + 8, @POOL + 5, 0, 'Dustwallow Marsh (The Den of Flame) - Solid Chest (4149)'),
(14618, @POOL + 6, 0, 'Dustwallow Marsh (Darkmist Cavern) - Solid Chest (2857)'),
(@OGUID + 9, @POOL + 6, 0, 'Dustwallow Marsh (Darkmist Cavern) - Solid Chest (2857)'),
(@OGUID + 10, @POOL + 6, 0, 'Dustwallow Marsh (Darkmist Cavern) - Solid Chest (2857)'),
(85734, @POOL + 7, 0, 'Dustwallow Marsh (Wyrmbog) - Solid Chest (4149)'),
(@OGUID + 11, @POOL + 7, 0, 'Dustwallow Marsh (Wyrmbog) - Solid Chest (4149)'),
(40758, @POOL + 8, 0, 'Dustwallow Marsh (Emberstrife''s Den) - Solid Chest (4149)'),
(@OGUID + 12, @POOL + 9, 0, 'Dustwallow Marsh - Solid Chest (4149)');

-- Stonetalon Mountains
SET @OGUID := 5847;
SET @POOL := 16405;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2849, 2850, 3715) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 17;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2849, 1, 1, 1, 5.112412929534912109, -692.70965576171875, -19.1304283142089843, 3.036838293075561523, 0, 0, 0.998628616333007812, 0.052353221923112869, 600, 100, 1), -- Stonetalon Mountains (Greatwood Vale)
(@OGUID + 1, 2849, 1, 1, 1, 998.705078125, -333.697052001953125, 0.770707011222839355, 4.729844093322753906, 0, 0, -0.70090866088867187, 0.713251054286956787, 600, 100, 1), -- Stonetalon Mountains (Windshear Mine)
(@OGUID + 2, 2849, 1, 1, 1, 1489.9388427734375, 756.8409423828125, 143.9406585693359375, 1.762782454490661621, 0, 0, 0.771624565124511718, 0.636078238487243652, 600, 100, 1), -- Stonetalon Mountains (Mirkfallon Lake)
(@OGUID + 3, 2849, 1, 1, 1, 1751.5980224609375, 623.2215576171875, 194.97222900390625, 5.410521507263183593, 0, 0, -0.42261791229248046, 0.906307935714721679, 600, 100, 1), -- Stonetalon Mountains (Mirkfallon Lake)
(@OGUID + 4, 2849, 1, 1, 1, 1415.53, 1044.07, 157.556, 0.331611, 0, 0, 0.165047, 0.986286, 600, 100, 1), -- Stonetalon Mountains (Mirkfallon Lake)
(@OGUID + 5, 2850, 1, 1, 1, 628.7391357421875, 1822.79296875, -10.3557024002075195, 3.961898565292358398, 0, 0, -0.91705989837646484, 0.398749500513076782, 600, 100, 1), -- Stonetalon Mountains (The Charred Vale)
(@OGUID + 6, 2850, 1, 1, 1, 676.75933837890625, 1439.353759765625, -7.96636581420898437, 5.515241622924804687, 0, 0, -0.37460613250732421, 0.927184045314788818, 600, 100, 1), -- Stonetalon Mountains (The Charred Vale)
(@OGUID + 7, 2850, 1, 1, 1, 1001.3270263671875, 1698.478271484375, -5.53388404846191406, 0.087265998125076293, 0, 0, 0.043619155883789062, 0.999048233032226562, 600, 100, 1), -- Stonetalon Mountains (The Charred Vale)
(@OGUID + 8, 2850, 1, 1, 1, 651.43096923828125, 1917.554931640625, -5.88194990158081054, 3.420850038528442382, 0, 0, -0.99026775360107421, 0.139175355434417724, 600, 100, 1), -- Stonetalon Mountains (The Charred Vale)
(@OGUID + 9, 3715, 1, 1, 1, 2419.4052734375, 1791.468994140625, 349.38043212890625, -3.10665225982666015, 0, 0, -0.999847412109375, 0.017469281330704689, 600, 100, 1), -- Stonetalon Mountains (The Talon Den)
(@OGUID + 10, 3715, 1, 1, 1, 2518.1279296875, 1982.361572265625, 348.044464111328125, 2.286378860473632812, 0, 0, 0.909960746765136718, 0.414694398641586303, 600, 100, 1), -- Stonetalon Mountains (The Talon Den)
(@OGUID + 11, 3715, 1, 1, 1, 2493.494140625, 1856.60595703125, 365.88519287109375, 2.862335443496704101, 0, 0, 0.990267753601074218, 0.139175355434417724, 600, 100, 1), -- Stonetalon Mountains (The Talon Den)
(@OGUID + 12, 3715, 1, 1, 1, 2529.927734375, 1941.295166015625, 348.084564208984375, 4.188792228698730468, 0, 0, -0.86602497100830078, 0.50000077486038208, 600, 100, 1), -- Stonetalon Mountains (The Talon Den)
(@OGUID + 13, 2849, 1, 1, 1, -66.700958251953125, -517.71331787109375, -46.1328659057617187, 1.48352813720703125, 0, 0, 0.675589561462402343, 0.737277925014495849, 600, 100, 1), -- Stonetalon Mountains (Camp Aparaje)
(@OGUID + 14, 2849, 1, 1, 1, 132.01324462890625, -349.79779052734375, 3.596426010131835937, 2.129300594329833984, 0, 0, 0.874619483947753906, 0.484810054302215576, 600, 100, 1), -- Stonetalon Mountains (Camp Aparaje)
(@OGUID + 15, 2849, 1, 1, 1, 1608.7828369140625, 141.9832916259765625, 104.8465805053710937, 5.305802345275878906, 0, 0, -0.46947097778320312, 0.882947921752929687, 600, 100, 1), -- Stonetalon Mountains (Cragpool Lake)
(@OGUID + 16, 2849, 1, 1, 1, 1434.8017578125, 3.883898019790649414, 25.13802337646484375, 6.14356088638305664, 0, 0, -0.06975555419921875, 0.997564136981964111, 600, 100, 1), -- Stonetalon Mountains (Cragpool Lake)
(@OGUID + 17, 2849, 1, 1, 1, 1262.8726806640625, -5.111328125, -5.45985698699951171, 4.310965538024902343, 0, 0, -0.83388519287109375, 0.55193793773651123, 600, 100, 1); -- Stonetalon Mountains (Windshear Crag)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2849, 2850, 3715) AND `guid` IN (40707, 40708, 40709, 40710, 40711, 40712, 40713, 47589, 47590, 85668, 85805, 85843);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 7;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Stonetalon Mountains (Greatwood Vale) - Chests'),
(@POOL + 1, 1, 'Stonetalon Mountains (Windshear Mine) - Chests'),
(@POOL + 2, 1, 'Stonetalon Mountains (Mirkfallon Lake) - Chests'),
(@POOL + 3, 1, 'Stonetalon Mountains (The Charred Vale) - Chests'),
(@POOL + 4, 1, 'Stonetalon Mountains (The Talon Den) - Chests'),
(@POOL + 5, 1, 'Stonetalon Mountains (Camp Aparaje) - Chests'),
(@POOL + 6, 1, 'Stonetalon Mountains (Cragpool Lake) - Chests'),
(@POOL + 7, 1, 'Stonetalon Mountains (Windshear Crag) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (40707, 40708, 40709, 40710, 40711, 40712, 40713, 47589, 47590, 85668, 85805, 85843) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 17;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(40707, @POOL + 0, 0, 'Stonetalon Mountains (Greatwood Vale) - Battered Chest (2849)'),
(@OGUID + 0, @POOL + 0, 0, 'Stonetalon Mountains (Greatwood Vale) - Battered Chest (2849)'),
(40708, @POOL + 1, 0, 'Stonetalon Mountains (Windshear Mine) - Battered Chest (2849)'),
(40709, @POOL + 1, 0, 'Stonetalon Mountains (Windshear Mine) - Battered Chest (2849)'),
(@OGUID + 1, @POOL + 1, 0, 'Stonetalon Mountains (Windshear Mine) - Battered Chest (2849)'),
(40710, @POOL + 2, 0, 'Stonetalon Mountains (Mirkfallon Lake) - Battered Chest (2849)'),
(@OGUID + 2, @POOL + 2, 0, 'Stonetalon Mountains (Mirkfallon Lake) - Battered Chest (2849)'),
(@OGUID + 3, @POOL + 2, 0, 'Stonetalon Mountains (Mirkfallon Lake) - Battered Chest (2849)'),
(@OGUID + 4, @POOL + 2, 0, 'Stonetalon Mountains (Mirkfallon Lake) - Battered Chest (2849)'),
(40712, @POOL + 3, 0, 'Stonetalon Mountains (The Charred Vale) - Solid Chest (2850)'),
(40713, @POOL + 3, 0, 'Stonetalon Mountains (The Charred Vale) - Solid Chest (2850)'),
(85668, @POOL + 3, 0, 'Stonetalon Mountains (The Charred Vale) - Solid Chest (2850)'),
(85843, @POOL + 3, 0, 'Stonetalon Mountains (The Charred Vale) - Solid Chest (2850)'),
(@OGUID + 5, @POOL + 3, 0, 'Stonetalon Mountains (The Charred Vale) - Solid Chest (2850)'),
(@OGUID + 6, @POOL + 3, 0, 'Stonetalon Mountains (The Charred Vale) - Solid Chest (2850)'),
(@OGUID + 7, @POOL + 3, 0, 'Stonetalon Mountains (The Charred Vale) - Solid Chest (2850)'),
(@OGUID + 8, @POOL + 3, 0, 'Stonetalon Mountains (The Charred Vale) - Solid Chest (2850)'),
(47589, @POOL + 4, 0, 'Stonetalon Mountains (The Talon Den) - Tattered Chest (3715)'),
(47590, @POOL + 4, 0, 'Stonetalon Mountains (The Talon Den) - Tattered Chest (3715)'),
(85805, @POOL + 4, 0, 'Stonetalon Mountains (The Talon Den) - Tattered Chest (3715)'),
(@OGUID + 9, @POOL + 4, 0, 'Stonetalon Mountains (The Talon Den) - Tattered Chest (3715)'),
(@OGUID + 10, @POOL + 4, 0, 'Stonetalon Mountains (The Talon Den) - Tattered Chest (3715)'),
(@OGUID + 11, @POOL + 4, 0, 'Stonetalon Mountains (The Talon Den) - Tattered Chest (3715)'),
(@OGUID + 12, @POOL + 4, 0, 'Stonetalon Mountains (The Talon Den) - Tattered Chest (3715)'),
(@OGUID + 13, @POOL + 5, 0, 'Stonetalon Mountains (Camp Aparaje) - Battered Chest (2849)'),
(@OGUID + 14, @POOL + 5, 0, 'Stonetalon Mountains (Camp Aparaje) - Battered Chest (2849)'),
(@OGUID + 15, @POOL + 6, 0, 'Stonetalon Mountains (Cragpool Lake) - Battered Chest (2849)'),
(@OGUID + 16, @POOL + 6, 0, 'Stonetalon Mountains (Cragpool Lake) - Battered Chest (2849)'),
(40711, @POOL + 7, 0, 'Stonetalon Mountains (Windshear Crag) - Battered Chest (2849)'),
(@OGUID + 17, @POOL + 7, 0, 'Stonetalon Mountains (Windshear Crag) - Battered Chest (2849)');

-- Tanaris
SET @OGUID := 528;
SET @POOL := 16413;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (4149, 153451) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 6;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 4149, 1, 1, 1, -7706.7568359375, -4706.06201171875, 8.876763343811035156, -1.60570323467254638, 0, 0, 0.719339907169342041, -0.69465827941894531, 600, 100, 1), -- Tanaris (Waterspring Field)
(@OGUID + 1, 4149, 1, 1, 1, -7414.26318359375, -4583.68212890625, 8.776513099670410156, -1.08210289478302001, 0, 0, -0.51503753662109375, 0.857167601585388183, 600, 100, 1), -- Tanaris (Waterspring Field)
(@OGUID + 2, 4149, 1, 1, 1, -7549.09619140625, -4266.46533203125, 8.879372596740722656, 2.129300832748413085, 0, 0, 0.874619483947753906, 0.484810054302215576, 600, 100, 1), -- Tanaris (Waterspring Field)
(@OGUID + 3, 153451, 1, 1, 1, -7901.72119140625, -5206.91259765625, 0.792424976825714111, 2.932138919830322265, 0, 0, 0.994521141052246093, 0.104535527527332305, 600, 100, 1), -- Tanaris (Lost Rigger Cove)
(@OGUID + 4, 153451, 1, 1, 1, -8320.3203125, -3131.55517578125, 8.643681526184082031, -0.89011794328689575, 0, 0, 0.430511116981506347, -0.90258526802062988, 600, 100, 1), -- Tanaris (Dunemaul Compound)
(@OGUID + 5, 153451, 1, 1, 1, -8497.9423828125, -3061.384033203125, 9.528533935546875, 0.994837701320648193, 0, 0, 0.47715875506401062, 0.878817141056060791, 600, 100, 1), -- Tanaris (Dunemaul Compound)
(@OGUID + 6, 153451, 1, 1, 1, -8383.0390625, -3083.964111328125, 8.624712944030761718, 2.234017848968505859, 0, 0, 0.898793220520019531, 0.438372820615768432, 600, 100, 1); -- Tanaris (Dunemaul Compound)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (4149, 153451) AND `guid` IN (17298, 17299, 17300, 17329, 17330, 17331, 85717, 85720, 85729, 85731, 85733, 85736, 85737, 85738, 85781, 85782, 85783, 85784, 85895, 85896);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 4;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Tanaris (Waterspring Field) - Chests'),
(@POOL + 1, 1, 'Tanaris (Lost Rigger Cove) - Chests'),
(@POOL + 2, 1, 'Tanaris (Dunemaul Compound) - Chests'),
(@POOL + 3, 1, 'Tanaris (Sandsorrow Watch) - Chests'),
(@POOL + 4, 1, 'Tanaris (Wavestrider Beach) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (17298, 17299, 17300, 17329, 17330, 17331, 85717, 85720, 85729, 85731, 85733, 85736, 85737, 85738, 85781, 85782, 85783, 85784, 85895, 85896) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 6;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(17298, @POOL + 0, 0, 'Tanaris (Waterspring Field) - Solid Chest (4149)'),
(17299, @POOL + 0, 0, 'Tanaris (Waterspring Field) - Solid Chest (4149)'),
(17300, @POOL + 0, 0, 'Tanaris (Waterspring Field) - Solid Chest (4149)'),
(@OGUID + 0, @POOL + 0, 0, 'Tanaris (Waterspring Field) - Solid Chest (4149)'),
(@OGUID + 1, @POOL + 0, 0, 'Tanaris (Waterspring Field) - Solid Chest (4149)'),
(@OGUID + 2, @POOL + 0, 0, 'Tanaris (Waterspring Field) - Solid Chest (4149)'),
(85731, @POOL + 0, 0, 'Tanaris (Waterspring Field) - Solid Chest (4149)'),
(85737, @POOL + 0, 0, 'Tanaris (Waterspring Field) - Solid Chest (4149)'),
(85738, @POOL + 0, 0, 'Tanaris (Waterspring Field) - Solid Chest (4149)'),
(17329, @POOL + 1, 0, 'Tanaris (Lost Rigger Cove) - Solid Chest (153451)'),
(17330, @POOL + 1, 0, 'Tanaris (Lost Rigger Cove) - Solid Chest (153451)'),
(85782, @POOL + 1, 0, 'Tanaris (Lost Rigger Cove) - Solid Chest (153451)'),
(85783, @POOL + 1, 0, 'Tanaris (Lost Rigger Cove) - Solid Chest (153451)'),
(85784, @POOL + 1, 0, 'Tanaris (Lost Rigger Cove) - Solid Chest (153451)'),
(85895, @POOL + 1, 0, 'Tanaris (Lost Rigger Cove) - Solid Chest (153451)'),
(85896, @POOL + 1, 0, 'Tanaris (Lost Rigger Cove) - Solid Chest (153451)'),
(@OGUID + 3, @POOL + 1, 0, 'Tanaris (Lost Rigger Cove) - Solid Chest (153451)'),
(17331, @POOL + 2, 0, 'Tanaris (Dunemaul Compound) - Solid Chest (153451)'),
(@OGUID + 4, @POOL + 2, 0, 'Tanaris (Dunemaul Compound) - Solid Chest (153451)'),
(85781, @POOL + 2, 0, 'Tanaris (Dunemaul Compound) - Solid Chest (153451)'),
(@OGUID + 5, @POOL + 2, 0, 'Tanaris (Dunemaul Compound) - Solid Chest (153451)'),
(@OGUID + 6, @POOL + 2, 0, 'Tanaris (Dunemaul Compound) - Solid Chest (153451)'),
(85717, @POOL + 3, 0, 'Tanaris (Sandsorrow Watch) - Solid Chest (4149)'),
(85720, @POOL + 3, 0, 'Tanaris (Sandsorrow Watch) - Solid Chest (4149)'),
(85736, @POOL + 3, 0, 'Tanaris (Sandsorrow Watch) - Solid Chest (4149)'),
(85729, @POOL + 4, 0, 'Tanaris (Wavestrider Beach) - Solid Chest (4149)'),
(85733, @POOL + 4, 0, 'Tanaris (Wavestrider Beach) - Solid Chest (4149)');

-- Teldrassil
SET @OGUID := 3983;
SET @POOL := 16418;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (106318) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 16;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 106318, 1, 1, 1, 10620.2724609375, 2089.35205078125, 1336.537841796875, 4.782202720642089843, 0, 0, -0.68199825286865234, 0.731353819370269775, 600, 100, 1), -- Teldrassil (The Oracle Glade)
(@OGUID + 1, 106318, 1, 1, 1, 10751.3115234375, 2214.464599609375, 1331.5113525390625, 4.694936752319335937, 0, 0, -0.71325016021728515, 0.700909554958343505, 600, 100, 1), -- Teldrassil (The Oracle Glade)
(@OGUID + 2, 106318, 1, 1, 1, 10890.4052734375, 1968.208740234375, 1321.7867431640625, 4.956737518310546875, 0, 0, -0.61566066741943359, 0.788011372089385986, 600, 100, 1), -- Teldrassil (The Oracle Glade)
(@OGUID + 3, 106318, 1, 1, 1, 9673.74609375, 454.109161376953125, 1309.8837890625, 1.640606880187988281, 0, 0, 0.731352806091308593, 0.6819993257522583, 600, 100, 1), -- Teldrassil
(@OGUID + 4, 106318, 1, 1, 1, 9183.7001953125, 1372.7894287109375, 1315.068359375, 3.595378875732421875, 0, 0, -0.97437000274658203, 0.224951311945915222, 600, 100, 1), -- Teldrassil
(@OGUID + 5, 106318, 1, 1, 1, 9631.6015625, 463.320098876953125, 1312.8011474609375, 2.67034769058227539, 0, 0, 0.972369194030761718, 0.233448356389999389, 600, 100, 1), -- Teldrassil
(@OGUID + 6, 106318, 1, 1, 1, 10371.857421875, 1923.328125, 1319.966552734375, 0.977383077144622802, 0, 0, 0.469470977783203125, 0.882947921752929687, 600, 100, 1), -- Teldrassil
(@OGUID + 7, 106318, 1, 1, 1, 10419.6533203125, 1908.990234375, 1321.2657470703125, 2.617989301681518554, 0, 0, 0.965925216674804687, 0.258821308612823486, 600, 100, 1), -- Teldrassil
(@OGUID + 8, 106318, 1, 1, 1, 9730.490234375, 1576.727783203125, 1269.4359130859375, 3.071766138076782226, 0, 0, 0.999390602111816406, 0.034906134009361267, 600, 100, 1), -- Teldrassil (Ban'ethil Barrow Den)
(@OGUID + 9, 106318, 1, 1, 1, 9800.5625, 1581.1583251953125, 1291.1978759765625, 5.654868602752685546, 0, 0, -0.30901622772216796, 0.95105677843093872, 600, 100, 1), -- Teldrassil (Ban'ethil Barrow Den)
(@OGUID + 10, 106318, 1, 1, 1, 9831.4326171875, 1533.489990234375, 1257.5048828125, 1.361356139183044433, 0, 0, 0.629320144653320312, 0.77714616060256958, 600, 100, 1), -- Teldrassil (Ban'ethil Barrow Den)
(@OGUID + 11, 106318, 1, 1, 1, 9776.05078125, 1547.3790283203125, 1299.4854736328125, 0.715584874153137207, 0, 0, 0.350207328796386718, 0.936672210693359375, 600, 100, 1), -- Teldrassil (Ban'ethil Barrow Den)
(@OGUID + 12, 106318, 1, 1, 1, 9749.2099609375, 1586.384765625, 1299.9820556640625, 1.919861555099487304, 0, 0, 0.819151878356933593, 0.573576688766479492, 600, 100, 1), -- Teldrassil (Ban'ethil Barrow Den)
(@OGUID + 13, 106318, 1, 1, 1, 9703.41015625, 1543.0289306640625, 1254.1004638671875, 2.495818138122558593, 0, 0, 0.948323249816894531, 0.317305892705917358, 600, 100, 1), -- Teldrassil (Ban'ethil Barrow Den)
(@OGUID + 14, 106318, 1, 1, 1, 10511.2021484375, 2002.39306640625, 1327.3753662109375, 0.27925160527229309, 0, 0, 0.139172554016113281, 0.990268170833587646, 600, 100, 1), -- Teldrassil (The Oracle Glade)
(@OGUID + 15, 106318, 1, 1, 1, 10652.5703125, 2016.0555419921875, 1326.4356689453125, 3.612837791442871093, 0, 0, -0.97236919403076171, 0.233448356389999389, 600, 100, 1), -- Teldrassil (The Oracle Glade)
(@OGUID + 16, 106318, 1, 1, 1, 10863.521484375, 2125.578857421875, 1327.0626220703125, 2.635444164276123046, 0, 0, 0.96814727783203125, 0.250381410121917724, 600, 100, 1); -- Teldrassil (The Oracle Glade)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2843, 106318) AND `guid` IN (49512, 49513, 49514, 49515, 49516, 49517, 49518, 49519, 49520, 49528, 49529, 49621, 49622, 49623, 49624, 49625, 49626, 49627, 49628);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 6;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Teldrassil (Shadowthread Cave) - Chests'),
(@POOL + 1, 1, 'Teldrassil (Shadowglen) - Chests'),
(@POOL + 2, 1, 'Teldrassil (The Oracle Glade) - Chests'),
(@POOL + 3, 1, 'Teldrassil - Chests'),
(@POOL + 4, 1, 'Teldrassil (Fel Rock) - Chests'),
(@POOL + 5, 1, 'Teldrassil (Ban''ethil Barrow Den) - Chests'),
(@POOL + 6, 1, 'Teldrassil (The Oracle Glade) 2 - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (49512, 49513, 49514, 49515, 49516, 49517, 49518, 49519, 49520, 49528, 49529, 49621, 49622, 49623, 49624, 49625, 49626, 49627, 49628) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 16;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(49515, @POOL + 0, 0, 'Teldrassil (Shadowthread Cave) - Battered Chest (2843)'),
(49519, @POOL + 0, 0, 'Teldrassil (Shadowthread Cave) - Battered Chest (2843)'),
(49528, @POOL + 0, 0, 'Teldrassil (Shadowthread Cave) - Battered Chest (2843)'),
(49516, @POOL + 0, 0, 'Teldrassil (Shadowthread Cave) - Battered Chest (2843)'),
(49518, @POOL + 1, 0, 'Teldrassil (Shadowglen) - Battered Chest (2843)'),
(49529, @POOL + 1, 0, 'Teldrassil (Shadowglen) - Battered Chest (2843)'),
(49517, @POOL + 1, 0, 'Teldrassil (Shadowglen) - Battered Chest (2843)'),
(49520, @POOL + 1, 0, 'Teldrassil (Shadowglen) - Battered Chest (2843)'),
(49621, @POOL + 2, 0, 'Teldrassil (The Oracle Glade) - Battered Chest (106318)'),
(49623, @POOL + 2, 0, 'Teldrassil (The Oracle Glade) - Battered Chest (106318)'),
(49625, @POOL + 2, 0, 'Teldrassil (The Oracle Glade) - Battered Chest (106318)'),
(@OGUID + 0, @POOL + 2, 0, 'Teldrassil (The Oracle Glade) - Battered Chest (106318)'),
(@OGUID + 1, @POOL + 2, 0, 'Teldrassil (The Oracle Glade) - Battered Chest (106318)'),
(@OGUID + 2, @POOL + 2, 0, 'Teldrassil (The Oracle Glade) - Battered Chest (106318)'),
(49622, @POOL + 3, 0, 'Teldrassil - Battered Chest (106318)'),
(49624, @POOL + 3, 0, 'Teldrassil - Battered Chest (106318)'),
(49626, @POOL + 3, 0, 'Teldrassil - Battered Chest (106318)'),
(@OGUID + 3, @POOL + 3, 0, 'Teldrassil - Battered Chest (106318)'),
(@OGUID + 4, @POOL + 3, 0, 'Teldrassil - Battered Chest (106318)'),
(@OGUID + 5, @POOL + 3, 0, 'Teldrassil - Battered Chest (106318)'),
(@OGUID + 6, @POOL + 3, 0, 'Teldrassil - Battered Chest (106318)'),
(@OGUID + 7, @POOL + 3, 0, 'Teldrassil - Battered Chest (106318)'),
(49628, @POOL + 4, 0, 'Teldrassil (Fel Rock) - Battered Chest (106318)'),
(49514, @POOL + 4, 0, 'Teldrassil (Fel Rock) - Battered Chest (106318)'),
(49627, @POOL + 5, 0, 'Teldrassil (Ban''ethil Barrow Den) - Battered Chest (106318)'),
(@OGUID + 8, @POOL + 5, 0, 'Teldrassil (Ban''ethil Barrow Den) - Battered Chest (106318)'),
(@OGUID + 9, @POOL + 5, 0, 'Teldrassil (Ban''ethil Barrow Den) - Battered Chest (106318)'),
(@OGUID + 10, @POOL + 5, 0, 'Teldrassil (Ban''ethil Barrow Den) - Battered Chest (106318)'),
(@OGUID + 11, @POOL + 5, 0, 'Teldrassil (Ban''ethil Barrow Den) - Battered Chest (106318)'),
(@OGUID + 12, @POOL + 5, 0, 'Teldrassil (Ban''ethil Barrow Den) - Battered Chest (106318)'),
(@OGUID + 13, @POOL + 5, 0, 'Teldrassil (Ban''ethil Barrow Den) - Battered Chest (106318)'),
(@OGUID + 14, @POOL + 6, 0, 'Teldrassil (The Oracle Glade) - Battered Chest (106318)'),
(@OGUID + 15, @POOL + 6, 0, 'Teldrassil (The Oracle Glade) - Battered Chest (106318)'),
(@OGUID + 16, @POOL + 6, 0, 'Teldrassil (The Oracle Glade) - Battered Chest (106318)'),
(49512, @POOL + 4, 0, 'Teldrassil (Fel Rock) - Battered Chest (106318)'),
(49513, @POOL + 4, 0, 'Teldrassil (Fel Rock) - Battered Chest (106318)');

-- Thousand Needles
SET @OGUID := 5497;
SET @POOL := 16425;

-- Missing spawns
DELETE FROM `gameobject` WHERE `id` IN (2852, 2855) AND `guid` BETWEEN @OGUID + 0 AND @OGUID + 12;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(@OGUID + 0, 2852, 1, 1, 1, -4591.1103515625, -1218.49267578125, -54.8419723510742187, -2.79251837730407714, 0, 0, -0.98480701446533203, 0.173652306199073791, 600, 100, 1), -- Thousand Needles (Camp E'thok)
(@OGUID + 1, 2852, 1, 1, 1, -5192.65087890625, -1209.2398681640625, 49.38632965087890625, 2.094393253326416015, 0, 0, 0.866024971008300781, 0.50000077486038208, 600, 100, 1), -- Thousand Needles (Highperch)
(@OGUID + 2, 2852, 1, 1, 1, -5048.75537109375, -942.560546875, -5.33798503875732421, 3.9793548583984375, 0, 0, -0.9135446548461914, 0.406738430261611938, 600, 100, 1), -- Thousand Needles (Highperch)
(@OGUID + 3, 2852, 1, 1, 1, -5063.345703125, -2291.9765625, -53.2818527221679687, 1.48352813720703125, 0, 0, 0.675589561462402343, 0.737277925014495849, 600, 100, 1), -- Thousand Needles (Splithoof Crag)
(@OGUID + 4, 2852, 1, 1, 1, -5046.38525390625, -2326.299560546875, -52.8082771301269531, 6.09120035171508789, 0, 0, -0.09584522247314453, 0.995396256446838378, 600, 100, 1), -- Thousand Needles (Splithoof Crag)
(@OGUID + 5, 2855, 1, 1, 1, -6518.509765625, -3304.45751953125, -92.9340744018554687, 5.93412017822265625, 0, 0, -0.17364788055419921, 0.984807789325714111, 600, 100, 1), -- Thousand Needles (The Rustmaul Dig Site)
(@OGUID + 6, 2855, 1, 1, 1, -6484.65869140625, -3499.59912109375, -70.0345611572265625, 6.108653545379638671, 0, 0, -0.08715534210205078, 0.996194720268249511, 600, 100, 1), -- Thousand Needles (The Rustmaul Dig Site)
(@OGUID + 7, 2855, 1, 1, 1, -6399.73291015625, -3446.074462890625, -77.6406478881835937, 0.541050612926483154, 0, 0, 0.267237663269042968, 0.96363067626953125, 600, 100, 1), -- Thousand Needles (The Rustmaul Dig Site)
(@OGUID + 8, 2852, 1, 1, 1, -5508.080078125, -1629.4273681640625, 25.30121040344238281, 0.855210542678833007, 0, 0, 0.414692878723144531, 0.909961462020874023, 600, 100, 1), -- Thousand Needles (Roguefeather Den)
(@OGUID + 9, 2852, 1, 1, 1, -5585.58349609375, -1629.4625244140625, 16.2050628662109375, 2.356194972991943359, 0, 0, 0.923879623413085937, 0.382683247327804565, 600, 100, 1), -- Thousand Needles (Roguefeather Den)
(@OGUID + 10, 2852, 1, 1, 1, -4942.82373046875, -2345.033447265625, -44.8814773559570312, -0.29670521616935729, 0, 0, -0.14780902862548828, 0.989015936851501464, 600, 100, 1), -- Thousand Needles (Splithoof Hold)
(@OGUID + 11, 2852, 1, 1, 1, -4896.5146484375, -2290.595947265625, -59.8060646057128906, 6.178466320037841796, 0, 0, -0.05233573913574218, 0.998629570007324218, 600, 100, 1), -- Thousand Needles (Splithoof Hold)
(@OGUID + 12, 2852, 1, 1, 1, -4952.89111328125, -2295.165283203125, -64.6407852172851562, 5.218535900115966796, 0, 0, -0.507537841796875, 0.861629426479339599, 600, 100, 1); -- Thousand Needles (Splithoof Hold)

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (2852, 2855) AND `guid` IN (16715, 16718, 16719, 16720, 16721, 16722, 85670, 87381);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 5;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Thousand Needles (Camp E''thok) - Chests'),
(@POOL + 1, 1, 'Thousand Needles (Highperch) - Chests'),
(@POOL + 2, 1, 'Thousand Needles (Splithoof Crag) - Chests'),
(@POOL + 3, 1, 'Thousand Needles (The Rustmaul Dig Site) - Chests'),
(@POOL + 4, 1, 'Thousand Needles (Roguefeather Den) - Chests'),
(@POOL + 5, 1, 'Thousand Needles (Splithoof Hold) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (16715, 16718, 16719, 16720, 16721, 16722, 85670, 87381) OR `guid` BETWEEN @OGUID + 0 AND @OGUID + 12;
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(16718, @POOL + 0, 0, 'Thousand Needles (Camp E''thok) - Solid Chest (2852)'),
(@OGUID + 0, @POOL + 0, 0, 'Thousand Needles (Camp E''thok) - Solid Chest (2852)'),
(87381, @POOL + 0, 0, 'Thousand Needles (Camp E''thok) - Solid Chest (2852)'),
(85670, @POOL + 0, 0, 'Thousand Needles (Camp E''thok) - Solid Chest (2852)'),
(16719, @POOL + 1, 0, 'Thousand Needles (Highperch) - Solid Chest (2852)'),
(@OGUID + 1, @POOL + 1, 0, 'Thousand Needles (Highperch) - Solid Chest (2852)'),
(@OGUID + 2, @POOL + 1, 0, 'Thousand Needles (Highperch) - Solid Chest (2852)'),
(16721, @POOL + 2, 0, 'Thousand Needles (Splithoof Crag) - Solid Chest (2852)'),
(@OGUID + 3, @POOL + 2, 0, 'Thousand Needles (Splithoof Crag) - Solid Chest (2852)'),
(@OGUID + 4, @POOL + 2, 0, 'Thousand Needles (Splithoof Crag) - Solid Chest (2852)'),
(16722, @POOL + 3, 0, 'Thousand Needles (The Rustmaul Dig Site) - Solid Chest (2855)'),
(@OGUID + 5, @POOL + 3, 0, 'Thousand Needles (The Rustmaul Dig Site) - Solid Chest (2855)'),
(@OGUID + 6, @POOL + 3, 0, 'Thousand Needles (The Rustmaul Dig Site) - Solid Chest (2855)'),
(@OGUID + 7, @POOL + 3, 0, 'Thousand Needles (The Rustmaul Dig Site) - Solid Chest (2855)'),
(16715, @POOL + 4, 0, 'Thousand Needles (Roguefeather Den) - Solid Chest (2852)'),
(@OGUID + 8, @POOL + 4, 0, 'Thousand Needles (Roguefeather Den) - Solid Chest (2852)'),
(@OGUID + 9, @POOL + 4, 0, 'Thousand Needles (Roguefeather Den) - Solid Chest (2852)'),
(16720, @POOL + 5, 0, 'Thousand Needles (Splithoof Hold) - Solid Chest (2852)'),
(@OGUID + 10, @POOL + 5, 0, 'Thousand Needles (Splithoof Hold) - Solid Chest (2852)'),
(@OGUID + 11, @POOL + 5, 0, 'Thousand Needles (Splithoof Hold) - Solid Chest (2852)'),
(@OGUID + 12, @POOL + 5, 0, 'Thousand Needles (Splithoof Hold) - Solid Chest (2852)');

-- Winterspring
SET @POOL := 16431;

-- Existing spawns
UPDATE `gameobject` SET `spawntimesecs` = 600 WHERE `id` IN (153454) AND `guid` IN (49088, 49089, 49090, 49091, 85796, 85798, 85799, 85800, 85801, 85802, 85803, 87393);

DELETE FROM `pool_template` WHERE `entry` BETWEEN @POOL + 0 AND @POOL + 5;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(@POOL + 0, 1, 'Winterspring (The Ruins of Kel''Theril) - Chests'),
(@POOL + 1, 1, 'Winterspring (Timbermaw Post) - Chests'),
(@POOL + 2, 1, 'Winterspring (Frostfire Hot Springs) - Chests'),
(@POOL + 3, 1, 'Winterspring (Winterfall Village) - Chests'),
(@POOL + 4, 1, 'Winterspring - Chests'),
(@POOL + 5, 1, 'Winterspring (Lake Kel''Theril) - Chests');

DELETE FROM `pool_gameobject` WHERE `guid` IN (49088, 49089, 49090, 49091, 85796, 85798, 85799, 85800, 85801, 85802, 85803, 87393);
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(49088, @POOL + 0, 0, 'Winterspring (The Ruins of Kel''Theril) - Solid Chest (153454)'),
(49089, @POOL + 1, 0, 'Winterspring (Timbermaw Post) - Solid Chest (153454)'),
(85796, @POOL + 1, 0, 'Winterspring (Timbermaw Post) - Solid Chest (153454)'),
(49090, @POOL + 2, 0, 'Winterspring (Frostfire Hot Springs) - Solid Chest (153454)'),
(85801, @POOL + 2, 0, 'Winterspring (Frostfire Hot Springs) - Solid Chest (153454)'),
(49091, @POOL + 3, 0, 'Winterspring (Winterfall Village) - Solid Chest (153454)'),
(85799, @POOL + 3, 0, 'Winterspring (Winterfall Village) - Solid Chest (153454)'),
(85798, @POOL + 3, 0, 'Winterspring (Winterfall Village) - Solid Chest (153454)'),
(85803, @POOL + 3, 0, 'Winterspring (Winterfall Village) - Solid Chest (153454)'),
(85800, @POOL + 4, 0, 'Winterspring - Solid Chest (153454)'),
(87393, @POOL + 4, 0, 'Winterspring - Solid Chest (153454)'),
(85802, @POOL + 5, 0, 'Winterspring (Lake Kel''Theril) - Solid Chest (153454)');
