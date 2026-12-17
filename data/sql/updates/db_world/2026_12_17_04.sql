-- DB update 2026_12_17_03 -> 2026_12_17_04
-- Spotted Hippogryph Down: stamp the 53 existing spawns, add the 64 missing sniffed points, pool all 117 with 80 up at a time
UPDATE `gameobject` SET `VerifiedBuild` = 52237 WHERE `id` = 186591 AND `guid` IN (60886, 60888, 60890, 60892, 60893, 60897, 60905, 60912, 60913, 60914, 60916, 60917);
UPDATE `gameobject` SET `VerifiedBuild` = 53788 WHERE `id` = 186591 AND `guid` IN (60887);
UPDATE `gameobject` SET `VerifiedBuild` = 54261 WHERE `id` = 186591 AND `guid` IN (60873, 60875, 60877, 60878, 60879, 60880, 60881, 60882, 60883, 60884, 60885, 60889, 60891, 60894, 60895, 60896, 60898, 60899, 60900, 60901, 60902, 60903, 60904, 60906, 60907, 60908, 60909, 60910, 60911, 60915, 60918, 60919, 60920, 60921, 60922, 60923, 60924, 60925, 60926, 60927);

DELETE FROM `gameobject` WHERE `id` = 186591 AND `guid` IN (4008, 4009, 4010, 4011, 4012, 4013, 4014, 4015, 4016, 4017, 4018, 4019, 4020, 4021, 4022, 4023, 4024, 4025, 4026, 4027, 4028, 4029, 4030, 4031, 4032, 4033, 4034, 4035, 4036, 4037, 4038, 4039, 4040, 4041, 4042, 4043, 4044, 4045, 4046, 4047, 4048, 4049, 4050, 4051, 4052, 4053, 4054, 4055, 4056, 4057, 4058, 4059, 4060, 4061, 4062, 4063, 4064, 4065, 4066, 4067, 4068, 4069, 4070, 4071);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `VerifiedBuild`) VALUES
(4008, 186591, 571, 0, 0, 1, 1, 2250.04, -3298.76, 151.456, 1.01229, 0, 0, 0.484809, 0.87462, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4009, 186591, 571, 0, 0, 1, 1, 2251.93, -3405.52, 152.469, 3.50812, 0, 0, -0.983254, 0.182238, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4010, 186591, 571, 0, 0, 1, 1, 2202.99, -3430.68, 154.267, 6.26573, 0, 0, -0.00872612, 0.999962, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4011, 186591, 571, 0, 0, 1, 1, 2266.23, -3449.82, 155.088, 0.541051, 0, 0, 0.267238, 0.963631, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4012, 186591, 571, 0, 0, 1, 1, 2494.29, -4208.27, 262.551, 3.73501, 0, 0, -0.956305, 0.292372, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4013, 186591, 571, 0, 0, 1, 1, 3117.23, -4330.61, 331.502, 6.07375, 0, 0, -0.104528, 0.994522, 300, 100, 1, 53788), -- Spotted Hippogryph Down
(4014, 186591, 571, 0, 0, 1, 1, 3163.52, -4348.23, 327.797, 4.06662, 0, 0, -0.894934, 0.446199, 300, 100, 1, 50664), -- Spotted Hippogryph Down
(4015, 186591, 571, 0, 0, 1, 1, 3040.26, -4353.66, 323.372, 3.01941, 0, 0, 0.998135, 0.0610518, 300, 100, 1, 53788), -- Spotted Hippogryph Down
(4016, 186591, 571, 0, 0, 1, 1, 3009.33, -4404.27, 318.936, 6.12611, 0, 0, -0.0784588, 0.996917, 300, 100, 1, 53788), -- Spotted Hippogryph Down
(4017, 186591, 571, 0, 0, 1, 1, 3105.72, -4410.56, 331.225, 3.26377, 0, 0, -0.998135, 0.0610518, 300, 100, 1, 50664), -- Spotted Hippogryph Down
(4018, 186591, 571, 0, 0, 1, 1, 2913.02, -4435.26, 285.942, 0.244346, 0, 0, 0.121869, 0.992546, 300, 100, 1, 52237), -- Spotted Hippogryph Down
(4019, 186591, 571, 0, 0, 1, 1, 2235.88, -4437.29, 218.232, 5.60251, 0, 0, -0.333807, 0.942641, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4020, 186591, 571, 0, 0, 1, 1, 3071.74, -4441.38, 333.046, 1.48353, 0, 0, 0.67559, 0.737278, 300, 100, 1, 53788), -- Spotted Hippogryph Down
(4021, 186591, 571, 0, 0, 1, 1, 2673.86, -4473.72, 250.936, 3.00195, 0, 0, 0.997563, 0.0697661, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4022, 186591, 571, 0, 0, 1, 1, 2881.72, -4502.36, 277.34, 0.488691, 0, 0, 0.241921, 0.970296, 300, 100, 1, 53788), -- Spotted Hippogryph Down
(4023, 186591, 571, 0, 0, 1, 1, 2803.3, -4516.83, 273.506, 2.07694, 0, 0, 0.861629, 0.507539, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4024, 186591, 571, 0, 0, 1, 1, 3017.63, -4517.17, 310.509, 6.00393, 0, 0, -0.139173, 0.990268, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4025, 186591, 571, 0, 0, 1, 1, 2616.62, -4528.54, 247.525, 4.15388, 0, 0, -0.874619, 0.48481, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4026, 186591, 571, 0, 0, 1, 1, 2298.24, -4528.99, 219.654, 0.680677, 0, 0, 0.333806, 0.942642, 300, 100, 1, 52237), -- Spotted Hippogryph Down
(4027, 186591, 571, 0, 0, 1, 1, 2715.27, -4556.01, 258.661, 2.14675, 0, 0, 0.878817, 0.47716, 300, 100, 1, 52237), -- Spotted Hippogryph Down
(4028, 186591, 571, 0, 0, 1, 1, 2667.17, -4558.11, 254.168, 1.36136, 0, 0, 0.62932, 0.777146, 300, 100, 1, 52237), -- Spotted Hippogryph Down
(4029, 186591, 571, 0, 0, 1, 1, 3135.89, -4568.14, 329.47, 0.541051, 0, 0, 0.267238, 0.963631, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4030, 186591, 571, 0, 0, 1, 1, 2632.07, -4580.44, 254.152, 3.07177, 0, 0, 0.999391, 0.0349061, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4031, 186591, 571, 0, 0, 1, 1, 2304.6, -4588.61, 219.354, 3.90954, 0, 0, -0.927183, 0.374608, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4032, 186591, 571, 0, 0, 1, 1, 2555.33, -4598.13, 251.891, 3.78737, 0, 0, -0.948323, 0.317306, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4033, 186591, 571, 0, 0, 1, 1, 3056.44, -4603.07, 311.363, 3.87463, 0, 0, -0.93358, 0.358368, 300, 100, 1, 52237), -- Spotted Hippogryph Down
(4034, 186591, 571, 0, 0, 1, 1, 2516.25, -4604.92, 239.551, 2.60054, 0, 0, 0.96363, 0.267241, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4035, 186591, 571, 0, 0, 1, 1, 2663.82, -4615.98, 253.341, 4.04917, 0, 0, -0.898793, 0.438373, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4036, 186591, 571, 0, 0, 1, 1, 2168.77, -4644.66, 213.863, 2.47837, 0, 0, 0.945518, 0.325568, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4037, 186591, 571, 0, 0, 1, 1, 2594.82, -4656.21, 248.336, 1.20428, 0, 0, 0.566406, 0.824126, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4038, 186591, 571, 0, 0, 1, 1, 2717.73, -4660.44, 261.337, 3.17653, 0, 0, -0.999847, 0.0174693, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4039, 186591, 571, 0, 0, 1, 1, 3140.37, -4660.47, 322.324, 0, 0, 0, 0, 1, 300, 100, 1, 52237), -- Spotted Hippogryph Down
(4040, 186591, 571, 0, 0, 1, 1, 3098.3, -4667.88, 315.088, 5.20108, 0, 0, -0.515038, 0.857168, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4041, 186591, 571, 0, 0, 1, 1, 3206.2, -4673.05, 333.532, 0.0523589, 0, 0, 0.0261765, 0.999657, 300, 100, 1, 52237), -- Spotted Hippogryph Down
(4042, 186591, 571, 0, 0, 1, 1, 2364.16, -4679.18, 231.762, 3.99681, 0, 0, -0.909961, 0.414694, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4043, 186591, 571, 0, 0, 1, 1, 2344.03, -4709.12, 232.958, 0.157079, 0, 0, 0.0784588, 0.996917, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4044, 186591, 571, 0, 0, 1, 1, 3012.26, -4720.29, 326.708, 5.49779, 0, 0, -0.382683, 0.92388, 300, 100, 1, 52237), -- Spotted Hippogryph Down
(4045, 186591, 571, 0, 0, 1, 1, 2201.31, -4732.43, 220.105, 4.55531, 0, 0, -0.760406, 0.649449, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4046, 186591, 571, 0, 0, 1, 1, 2892.61, -4736.91, 323.253, 2.42601, 0, 0, 0.936672, 0.350207, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4047, 186591, 571, 0, 0, 1, 1, 2386.28, -4740.78, 230.984, 0.628317, 0, 0, 0.309016, 0.951057, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4048, 186591, 571, 0, 0, 1, 1, 2627.96, -4751.23, 256.384, 0.226892, 0, 0, 0.113203, 0.993572, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4049, 186591, 571, 0, 0, 1, 1, 2341.27, -4753.39, 234.709, 0.715585, 0, 0, 0.350207, 0.936672, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4050, 186591, 571, 0, 0, 1, 1, 3119.89, -4775.98, 342.421, 5.18363, 0, 0, -0.522498, 0.85264, 300, 100, 1, 52237), -- Spotted Hippogryph Down
(4051, 186591, 571, 0, 0, 1, 1, 2271.8, -4973.41, 245.202, 5.51524, 0, 0, -0.374606, 0.927184, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4052, 186591, 571, 0, 0, 1, 1, 2245.36, -4986.52, 241.296, 3.68265, 0, 0, -0.96363, 0.267241, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4053, 186591, 571, 0, 0, 1, 1, 2175.71, -4998, 247.666, 5.86431, 0, 0, -0.207911, 0.978148, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4054, 186591, 571, 0, 0, 1, 1, 2265.88, -5035.96, 252.04, 3.94445, 0, 0, -0.920505, 0.390732, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4055, 186591, 571, 0, 0, 1, 1, 2189.58, -5045.86, 240.644, 5.68977, 0, 0, -0.292372, 0.956305, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4056, 186591, 571, 0, 0, 1, 1, 2234.01, -5066.78, 245.081, 4.60767, 0, 0, -0.743144, 0.669131, 300, 100, 1, 53788), -- Spotted Hippogryph Down
(4057, 186591, 571, 0, 0, 1, 1, 2233.85, -5096.1, 240.596, 5.60251, 0, 0, -0.333807, 0.942641, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4058, 186591, 571, 0, 0, 1, 1, 2289.81, -5110.14, 253.608, 3.4034, 0, 0, -0.991445, 0.130528, 300, 100, 1, 53788), -- Spotted Hippogryph Down
(4059, 186591, 571, 0, 0, 1, 1, 2530.27, -5135.67, 309.665, 4.50295, 0, 0, -0.777145, 0.629321, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4060, 186591, 571, 0, 0, 1, 1, 2257.12, -5173.45, 254.733, 2.86234, 0, 0, 0.990268, 0.139175, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4061, 186591, 571, 0, 0, 1, 1, 2190.55, -5212.04, 245.408, 4.53786, 0, 0, -0.766044, 0.642789, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4062, 186591, 571, 0, 0, 1, 1, 2716.21, -5414.98, 407.848, 3.76991, 0, 0, -0.951056, 0.309017, 300, 100, 1, 52237), -- Spotted Hippogryph Down
(4063, 186591, 571, 0, 0, 1, 1, 2632.09, -5434.26, 319.718, 3.80482, 0, 0, -0.945518, 0.325568, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4064, 186591, 571, 0, 0, 1, 1, 2414.17, -5477.81, 285.918, 2.09439, 0, 0, 0.866025, 0.500001, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4065, 186591, 571, 0, 0, 1, 1, 2268.87, -5573.89, 250.182, 6.05629, 0, 0, -0.113203, 0.993572, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4066, 186591, 571, 0, 0, 1, 1, 2403.43, -5625.53, 295.18, 4.31097, 0, 0, -0.833885, 0.551938, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4067, 186591, 571, 0, 0, 1, 1, 2344.81, -5657.73, 256.369, 5.98648, 0, 0, -0.147809, 0.989016, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4068, 186591, 571, 0, 0, 1, 1, 2415.35, -5704.1, 270.714, 0.733038, 0, 0, 0.358368, 0.93358, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4069, 186591, 571, 0, 0, 1, 1, 2493.46, -5708.13, 293.368, 1.67551, 0, 0, 0.743144, 0.669131, 300, 100, 1, 50664), -- Spotted Hippogryph Down
(4070, 186591, 571, 0, 0, 1, 1, 2366.41, -5709.46, 260.225, 3.61284, 0, 0, -0.972369, 0.233448, 300, 100, 1, 54261), -- Spotted Hippogryph Down
(4071, 186591, 571, 0, 0, 1, 1, 2642.01, -5740.09, 312.576, 0.0349062, 0, 0, 0.0174522, 0.999848, 300, 100, 1, 54261); -- Spotted Hippogryph Down

DELETE FROM `pool_template` WHERE `entry` = 299;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(299, 80, 'Howling Fjord - Spotted Hippogryph Down');

DELETE FROM `pool_gameobject` WHERE `guid` IN (4008, 4009, 4010, 4011, 4012, 4013, 4014, 4015, 4016, 4017, 4018, 4019, 4020, 4021, 4022, 4023, 4024, 4025, 4026, 4027, 4028, 4029, 4030, 4031, 4032, 4033, 4034, 4035, 4036, 4037, 4038, 4039, 4040, 4041, 4042, 4043, 4044, 4045, 4046, 4047, 4048, 4049, 4050, 4051, 4052, 4053, 4054, 4055, 4056, 4057, 4058, 4059, 4060, 4061, 4062, 4063, 4064, 4065, 4066, 4067, 4068, 4069, 4070, 4071, 60873, 60875, 60877, 60878, 60879, 60880, 60881, 60882, 60883, 60884, 60885, 60886, 60887, 60888, 60889, 60890, 60891, 60892, 60893, 60894, 60895, 60896, 60897, 60898, 60899, 60900, 60901, 60902, 60903, 60904, 60905, 60906, 60907, 60908, 60909, 60910, 60911, 60912, 60913, 60914, 60915, 60916, 60917, 60918, 60919, 60920, 60921, 60922, 60923, 60924, 60925, 60926, 60927);
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(4008, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4009, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4010, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4011, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4012, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4013, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4014, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4015, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4016, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4017, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4018, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4019, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4020, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4021, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4022, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4023, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4024, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4025, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4026, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4027, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4028, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4029, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4030, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4031, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4032, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4033, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4034, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4035, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4036, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4037, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4038, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4039, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4040, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4041, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4042, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4043, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4044, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4045, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4046, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4047, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4048, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4049, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4050, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4051, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4052, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4053, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4054, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4055, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4056, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4057, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4058, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4059, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4060, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4061, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4062, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4063, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4064, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4065, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4066, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4067, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4068, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4069, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4070, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(4071, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60873, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60875, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60877, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60878, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60879, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60880, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60881, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60882, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60883, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60884, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60885, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60886, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60887, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60888, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60889, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60890, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60891, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60892, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60893, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60894, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60895, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60896, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60897, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60898, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60899, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60900, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60901, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60902, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60903, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60904, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60905, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60906, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60907, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60908, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60909, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60910, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60911, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60912, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60913, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60914, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60915, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60916, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60917, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60918, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60919, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60920, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60921, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60922, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60923, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60924, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60925, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60926, 299, 0, 'Spotted Hippogryph Down'), -- Spotted Hippogryph Down
(60927, 299, 0, 'Spotted Hippogryph Down'); -- Spotted Hippogryph Down
