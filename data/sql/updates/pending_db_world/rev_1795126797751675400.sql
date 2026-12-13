-- Howling Fjord: Shoveltusk (23690), Shoveltusk Calf (24791) and Shoveltusk Stag (23691) from the Retail CO2 farm
-- (12.0.1.65940 / 12.0.1.66044, four sniffs over the zone). Retail CO2 is read from the guid spawn time.
-- Herds: 4 or 5 Shoveltusks and Calves spawn together; an adult Shoveltusk leads a wide wander and the rest trail it
-- 8-16 yd behind, and the herd fights together. Four herds were seen only after they had spawned (Nifflevar, Twin
-- Shores, The Ancient Lift, west of New Agamand): their youngest sighting stands in, CreateObject 1.
-- Stags spawn alone, wander up to ~50 yd, roar every 11-31 s and now and then charge off; two Stags within 40 yd
-- spar for 30 s (Hate Monster (Spar) 44526 / (Spar Buddy) 44527) and then go back to wandering.

-- Rows no sniffed spawn needs
DELETE FROM `creature` WHERE `id`=23690 AND `guid` IN (108286, 108287, 108299, 108341, 108344, 108367, 108377, 108380, 108396, 108398, 108404, 108440, 108463);
DELETE FROM `creature` WHERE `id`=23691 AND `guid` IN (108573, 108593, 108606, 108609, 108611, 108618, 108625, 108633, 108673, 108676, 108695, 108702, 108710, 108717);
DELETE FROM `creature` WHERE `id`=24791 AND `guid` IN (116331, 116350, 116365, 116386, 116412, 116462, 116499);

-- Existing spawns: sniffed spawn point
UPDATE `creature` SET `position_x`=748.07, `position_y`=-5550.95, `position_z`=227.892, `orientation`=2.8884, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108204; -- Shoveltusk
UPDATE `creature` SET `position_x`=743.42, `position_y`=-5547.61, `position_z`=228.679, `orientation`=2.9174, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108205; -- Shoveltusk
UPDATE `creature` SET `position_x`=1301.2, `position_y`=-5485.83, `position_z`=191.838, `orientation`=5.4556, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108209; -- Shoveltusk
UPDATE `creature` SET `position_x`=1316.61, `position_y`=-5495.32, `position_z`=193.73, `orientation`=2.7777, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108210; -- Shoveltusk
UPDATE `creature` SET `position_x`=984.56, `position_y`=-5784.61, `position_z`=244.352, `orientation`=2.4747, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108212; -- Shoveltusk
UPDATE `creature` SET `position_x`=991.59, `position_y`=-5781.95, `position_z`=244.2, `orientation`=3.5029, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108213; -- Shoveltusk
UPDATE `creature` SET `position_x`=1255.2, `position_y`=-5694.25, `position_z`=230.739, `orientation`=3.6838, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108214; -- Shoveltusk
UPDATE `creature` SET `position_x`=1148.58, `position_y`=-5720.16, `position_z`=226.491, `orientation`=2.462, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108215; -- Shoveltusk
UPDATE `creature` SET `position_x`=1155.67, `position_y`=-5726.22, `position_z`=227.021, `orientation`=2.4309, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108216; -- Shoveltusk
UPDATE `creature` SET `position_x`=751.9, `position_y`=-5556.25, `position_z`=228.767, `orientation`=2.1967, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108217; -- Shoveltusk
UPDATE `creature` SET `position_x`=1118.62, `position_y`=-5588.21, `position_z`=205.654, `orientation`=4.4144, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108218; -- Shoveltusk
UPDATE `creature` SET `position_x`=1114.89, `position_y`=-5578.1, `position_z`=204.155, `orientation`=4.9381, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108219; -- Shoveltusk
UPDATE `creature` SET `position_x`=1125.49, `position_y`=-5594.92, `position_z`=208.327, `orientation`=2.4378, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108220; -- Shoveltusk
UPDATE `creature` SET `position_x`=1178.27, `position_y`=-5544.74, `position_z`=201.312, `orientation`=5.4999, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108221; -- Shoveltusk
UPDATE `creature` SET `position_x`=1188.42, `position_y`=-5556.29, `position_z`=203.442, `orientation`=2.2227, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108222; -- Shoveltusk
UPDATE `creature` SET `position_x`=1183.86, `position_y`=-5550.31, `position_z`=201.63, `orientation`=2.3612, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108223; -- Shoveltusk
UPDATE `creature` SET `position_x`=1326.44, `position_y`=-5624.49, `position_z`=218.816, `orientation`=0.5133, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108224; -- Shoveltusk
UPDATE `creature` SET `position_x`=1326.27, `position_y`=-5627.93, `position_z`=220.214, `orientation`=1.8598, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108225; -- Shoveltusk
UPDATE `creature` SET `position_x`=1317.49, `position_y`=-5783.83, `position_z`=271.725, `orientation`=3.3219, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108226; -- Shoveltusk
UPDATE `creature` SET `position_x`=1319.26, `position_y`=-5788.08, `position_z`=272.327, `orientation`=1.9654, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108227; -- Shoveltusk
UPDATE `creature` SET `position_x`=1309.95, `position_y`=-5778.13, `position_z`=271.693, `orientation`=5.6371, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108228; -- Shoveltusk
UPDATE `creature` SET `position_x`=1306.32, `position_y`=-5491.39, `position_z`=193.211, `orientation`=3.8005, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108229; -- Shoveltusk
UPDATE `creature` SET `position_x`=1320.98, `position_y`=-6010.75, `position_z`=284.915, `orientation`=3.855, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108231; -- Shoveltusk
UPDATE `creature` SET `position_x`=1319.74, `position_y`=-6024.62, `position_z`=283.64, `orientation`=2.0642, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108232; -- Shoveltusk
UPDATE `creature` SET `position_x`=1315.04, `position_y`=-6015.9, `position_z`=284.365, `orientation`=3.1942, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108233; -- Shoveltusk
UPDATE `creature` SET `position_x`=1069.41, `position_y`=-5749.1, `position_z`=233.093, `orientation`=5.9617, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108234; -- Shoveltusk
UPDATE `creature` SET `position_x`=1064.6, `position_y`=-5750.66, `position_z`=233.749, `orientation`=2.9496, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108235; -- Shoveltusk
UPDATE `creature` SET `position_x`=1152.31, `position_y`=-5889.59, `position_z`=274.51, `orientation`=2.0798, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108236; -- Shoveltusk
UPDATE `creature` SET `position_x`=1149.22, `position_y`=-5884.05, `position_z`=272.214, `orientation`=1.6502, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108237; -- Shoveltusk
UPDATE `creature` SET `position_x`=647.57, `position_y`=-5753.21, `position_z`=281.184, `orientation`=0.1709, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108238; -- Shoveltusk
UPDATE `creature` SET `position_x`=652.7, `position_y`=-5750.84, `position_z`=282.414, `orientation`=5.4812, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108239; -- Shoveltusk
UPDATE `creature` SET `position_x`=1423.19, `position_y`=-5722.23, `position_z`=255.442, `orientation`=2.4046, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108240; -- Shoveltusk
UPDATE `creature` SET `position_x`=1413.31, `position_y`=-5710.71, `position_z`=248.211, `orientation`=5.1787, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108241; -- Shoveltusk
UPDATE `creature` SET `position_x`=1416.03, `position_y`=-5715.76, `position_z`=250.635, `orientation`=2.3693, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108242; -- Shoveltusk
UPDATE `creature` SET `position_x`=1484.39, `position_y`=-5783.79, `position_z`=264.776, `orientation`=3.8861, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108243; -- Shoveltusk
UPDATE `creature` SET `position_x`=1489.11, `position_y`=-5790.32, `position_z`=266.386, `orientation`=2.1954, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108244; -- Shoveltusk
UPDATE `creature` SET `position_x`=1477.36, `position_y`=-5778.17, `position_z`=264.828, `orientation`=5.6099, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108245; -- Shoveltusk
UPDATE `creature` SET `position_x`=1249.88, `position_y`=-5916.65, `position_z`=283.304, `orientation`=2.6888, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108246; -- Shoveltusk
UPDATE `creature` SET `position_x`=1256.79, `position_y`=-5921.1, `position_z`=283.189, `orientation`=2.5694, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108247; -- Shoveltusk
UPDATE `creature` SET `position_x`=682.86, `position_y`=-5817.14, `position_z`=285.179, `orientation`=2.3081, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108248; -- Shoveltusk
UPDATE `creature` SET `position_x`=687.48, `position_y`=-5823.1, `position_z`=285.586, `orientation`=2.2295, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108249; -- Shoveltusk
UPDATE `creature` SET `position_x`=1261.05, `position_y`=-5694.03, `position_z`=232.001, `orientation`=4.2935, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108250; -- Shoveltusk
UPDATE `creature` SET `position_x`=1250.9, `position_y`=-5696.48, `position_z`=230.827, `orientation`=0.4712, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108251; -- Shoveltusk
UPDATE `creature` SET `position_x`=781.9, `position_y`=-5858.04, `position_z`=279.312, `orientation`=3.6377, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108252; -- Shoveltusk
UPDATE `creature` SET `position_x`=773.77, `position_y`=-5851.83, `position_z`=280.101, `orientation`=5.631, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108253; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=408.04, `position_y`=-6050.76, `position_z`=324.37, `orientation`=0.5837, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108254; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=416.75, `position_y`=-6050.74, `position_z`=325.58, `orientation`=0.186, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108255; -- Shoveltusk
UPDATE `creature` SET `position_x`=846.66, `position_y`=-5679.7, `position_z`=230.296, `orientation`=3.5502, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=23690 AND `guid`=108256; -- Shoveltusk
UPDATE `creature` SET `position_x`=835.58, `position_y`=-5678.26, `position_z`=232.348, `orientation`=5.7632, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=23690 AND `guid`=108257; -- Shoveltusk
UPDATE `creature` SET `position_x`=1215.96, `position_y`=-5458.15, `position_z`=188.92, `orientation`=1.1577, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108259; -- Shoveltusk
UPDATE `creature` SET `position_x`=1219.98, `position_y`=-5448.97, `position_z`=187.693, `orientation`=3.9939, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108260; -- Shoveltusk
UPDATE `creature` SET `position_x`=545.37, `position_y`=-5547.82, `position_z`=272.915, `orientation`=4.0352, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108261; -- Shoveltusk
UPDATE `creature` SET `position_x`=479.67, `position_y`=-5523.52, `position_z`=278.346, `orientation`=0.9796, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108262; -- Shoveltusk
UPDATE `creature` SET `position_x`=475.67, `position_y`=-5517.56, `position_z`=278.486, `orientation`=5.3042, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108263; -- Shoveltusk
UPDATE `creature` SET `position_x`=624.6, `position_y`=-5587.85, `position_z`=275.176, `orientation`=2.2689, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108264; -- Shoveltusk
UPDATE `creature` SET `position_x`=620.17, `position_y`=-5582.58, `position_z`=274.448, `orientation`=3.1451, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108265; -- Shoveltusk
UPDATE `creature` SET `position_x`=515.28, `position_y`=-5416.76, `position_z`=260.984, `orientation`=2.6203, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108266; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=518.9, `position_y`=-5413.86, `position_z`=258.278, `orientation`=2.5657, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108267; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=511.26, `position_y`=-5420.83, `position_z`=263.993, `orientation`=0.656, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108268; -- Shoveltusk
UPDATE `creature` SET `position_x`=250.29, `position_y`=-5483.91, `position_z`=333.874, `orientation`=5.9962, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108269; -- Shoveltusk
UPDATE `creature` SET `position_x`=244.41, `position_y`=-5482.44, `position_z`=334.852, `orientation`=6.0385, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108270; -- Shoveltusk
UPDATE `creature` SET `position_x`=543.87, `position_y`=-5782.52, `position_z`=295.641, `orientation`=0.6927, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108271; -- Shoveltusk
UPDATE `creature` SET `position_x`=538.98, `position_y`=-5777.76, `position_z`=296.002, `orientation`=5.5115, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108272; -- Shoveltusk
UPDATE `creature` SET `position_x`=550.91, `position_y`=-5649.91, `position_z`=284.432, `orientation`=3.3356, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108273; -- Shoveltusk
UPDATE `creature` SET `position_x`=556.07, `position_y`=-5653.93, `position_z`=284.42, `orientation`=2.4793, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108274; -- Shoveltusk
UPDATE `creature` SET `position_x`=621.73, `position_y`=-5490.41, `position_z`=251.924, `orientation`=2.2414, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108275; -- Shoveltusk
UPDATE `creature` SET `position_x`=615.45, `position_y`=-5482.49, `position_z`=252.615, `orientation`=1.0362, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108276; -- Shoveltusk
UPDATE `creature` SET `position_x`=613.71, `position_y`=-5578.65, `position_z`=273.302, `orientation`=5.7363, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108277; -- Shoveltusk
UPDATE `creature` SET `position_x`=312.84, `position_y`=-5371.21, `position_z`=302.011, `orientation`=5.2833, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108278; -- Shoveltusk
UPDATE `creature` SET `position_x`=316.8, `position_y`=-5377.36, `position_z`=301.147, `orientation`=1.3717, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108279; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=315.74, `position_y`=-5384.16, `position_z`=301.75, `orientation`=1.4155, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108280; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=415.42, `position_y`=-6046.67, `position_z`=325.586, `orientation`=6.1479, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108281; -- Shoveltusk
UPDATE `creature` SET `position_x`=1245.65, `position_y`=-5377.1, `position_z`=178.53, `orientation`=5.3598, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108283; -- Shoveltusk
UPDATE `creature` SET `position_x`=1256.5, `position_y`=-5388.79, `position_z`=177.457, `orientation`=2.4265, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108284; -- Shoveltusk
UPDATE `creature` SET `position_x`=1250.63, `position_y`=-5383.68, `position_z`=177.274, `orientation`=3.3572, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108285; -- Shoveltusk
UPDATE `creature` SET `position_x`=384.23, `position_y`=-4913.44, `position_z`=247.027, `orientation`=1.0364, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=23690 AND `guid`=108288; -- Shoveltusk
UPDATE `creature` SET `position_x`=362.81, `position_y`=-4918.22, `position_z`=248.657, `orientation`=0.2192, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=23690 AND `guid`=108289; -- Shoveltusk
UPDATE `creature` SET `position_x`=278.88, `position_y`=-4887.63, `position_z`=262.108, `orientation`=1.0739, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108290; -- Shoveltusk
UPDATE `creature` SET `position_x`=281.82, `position_y`=-4882.23, `position_z`=260.521, `orientation`=3.2994, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108291; -- Shoveltusk
UPDATE `creature` SET `position_x`=250.4, `position_y`=-4749.9, `position_z`=247.756, `orientation`=3.6306, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108292; -- Shoveltusk
UPDATE `creature` SET `position_x`=245.35, `position_y`=-4747.96, `position_z`=249.112, `orientation`=0.8029, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108293; -- Shoveltusk
UPDATE `creature` SET `position_x`=350.67, `position_y`=-4718.7, `position_z`=224.558, `orientation`=4.9084, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108294; -- Shoveltusk
UPDATE `creature` SET `position_x`=347.31, `position_y`=-4713.61, `position_z`=223.757, `orientation`=5.2979, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108295; -- Shoveltusk
UPDATE `creature` SET `position_x`=385.87, `position_y`=-4820.13, `position_z`=227.871, `orientation`=1.0996, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108296; -- Shoveltusk
UPDATE `creature` SET `position_x`=382.74, `position_y`=-4817.45, `position_z`=228.939, `orientation`=0.0841, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108297; -- Shoveltusk
UPDATE `creature` SET `position_x`=377.53, `position_y`=-4811.16, `position_z`=230.777, `orientation`=5.4049, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108298; -- Shoveltusk
UPDATE `creature` SET `position_x`=455.41, `position_y`=-4779.98, `position_z`=214.529, `orientation`=3.7909, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108300; -- Shoveltusk
UPDATE `creature` SET `position_x`=449.8, `position_y`=-4784.24, `position_z`=214.772, `orientation`=6.1568, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108301; -- Shoveltusk
UPDATE `creature` SET `position_x`=550.57, `position_y`=-4718.16, `position_z`=206.548, `orientation`=1.8805, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108302; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=720.38, `position_y`=-4656.53, `position_z`=192.476, `orientation`=2.2691, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108303; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=623.53, `position_y`=-4677.79, `position_z`=201.823, `orientation`=3.8692, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108304; -- Shoveltusk
UPDATE `creature` SET `position_x`=708.81, `position_y`=-4657.64, `position_z`=192.971, `orientation`=0.7752, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108305; -- Shoveltusk
UPDATE `creature` SET `position_x`=715.66, `position_y`=-4650.91, `position_z`=192.823, `orientation`=4.233, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108306; -- Shoveltusk
UPDATE `creature` SET `position_x`=688.73, `position_y`=-4557.3, `position_z`=201.52, `orientation`=2.2822, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108307; -- Shoveltusk
UPDATE `creature` SET `position_x`=684.15, `position_y`=-4552, `position_z`=200.126, `orientation`=2.0762, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108308; -- Shoveltusk
UPDATE `creature` SET `position_x`=714.29, `position_y`=-4452.61, `position_z`=194.526, `orientation`=2.889, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108309; -- Shoveltusk
UPDATE `creature` SET `position_x`=707.74, `position_y`=-4452.6, `position_z`=195.131, `orientation`=6.2827, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108310; -- Shoveltusk
UPDATE `creature` SET `position_x`=777.62, `position_y`=-3823.56, `position_z`=220.864, `orientation`=1.119, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108313; -- Shoveltusk
UPDATE `creature` SET `position_x`=785.07, `position_y`=-3811.54, `position_z`=217.005, `orientation`=4.0197, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108314; -- Shoveltusk
UPDATE `creature` SET `position_x`=823.45, `position_y`=-5788.64, `position_z`=262.077, `orientation`=1.9033, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108319; -- Shoveltusk
UPDATE `creature` SET `position_x`=814.54, `position_y`=-5781.49, `position_z`=262.402, `orientation`=0.1138, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108320; -- Shoveltusk
UPDATE `creature` SET `position_x`=216.98, `position_y`=-5321.67, `position_z`=316.995, `orientation`=1.6333, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108321; -- Shoveltusk
UPDATE `creature` SET `position_x`=220.65, `position_y`=-5327.47, `position_z`=316.852, `orientation`=2.1344, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108322; -- Shoveltusk
UPDATE `creature` SET `position_x`=122.48, `position_y`=-4477.13, `position_z`=257.19, `orientation`=3.6303, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108323; -- Shoveltusk
UPDATE `creature` SET `position_x`=125.61, `position_y`=-4472.35, `position_z`=256.424, `orientation`=0.6357, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108324; -- Shoveltusk
UPDATE `creature` SET `position_x`=123.77, `position_y`=-4468.64, `position_z`=255.406, `orientation`=5.3058, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108325; -- Shoveltusk
UPDATE `creature` SET `position_x`=884.18, `position_y`=-4155.48, `position_z`=171.992, `orientation`=0.8529, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108326; -- Shoveltusk
UPDATE `creature` SET `position_x`=883.53, `position_y`=-4149.79, `position_z`=171.831, `orientation`=2.2161, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108327; -- Shoveltusk
UPDATE `creature` SET `position_x`=348.49, `position_y`=-4216.75, `position_z`=252.899, `orientation`=2.1121, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108331; -- Shoveltusk
UPDATE `creature` SET `position_x`=344.79, `position_y`=-4211.8, `position_z`=253.814, `orientation`=5.3552, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108332; -- Shoveltusk
UPDATE `creature` SET `position_x`=525.56, `position_y`=-4011.83, `position_z`=257.737, `orientation`=4.2942, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=23690 AND `guid`=108333; -- Shoveltusk
UPDATE `creature` SET `position_x`=534.75, `position_y`=-3994.19, `position_z`=258.991, `orientation`=4.233, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=23690 AND `guid`=108334; -- Shoveltusk
UPDATE `creature` SET `position_x`=24.21, `position_y`=-4673.97, `position_z`=280.963, `orientation`=4.3808, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108335; -- Shoveltusk
UPDATE `creature` SET `position_x`=1249.53, `position_y`=-3848.97, `position_z`=136.529, `orientation`=0.3428, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108336; -- Shoveltusk
UPDATE `creature` SET `position_x`=1252.64, `position_y`=-3852.73, `position_z`=136.258, `orientation`=3.543, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108337; -- Shoveltusk
UPDATE `creature` SET `position_x`=585.3, `position_y`=-4517.25, `position_z`=204.617, `orientation`=5.4782, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108339; -- Shoveltusk
UPDATE `creature` SET `position_x`=590.67, `position_y`=-4521.8, `position_z`=204.623, `orientation`=2.4394, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108340; -- Shoveltusk
UPDATE `creature` SET `position_x`=387.51, `position_y`=-5309.18, `position_z`=282.419, `orientation`=4.4784, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108342; -- Shoveltusk
UPDATE `creature` SET `position_x`=385.8, `position_y`=-5316.32, `position_z`=283.47, `orientation`=2.3003, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108343; -- Shoveltusk
UPDATE `creature` SET `position_x`=218.34, `position_y`=-4422.58, `position_z`=247.19, `orientation`=1.9619, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108345; -- Shoveltusk
UPDATE `creature` SET `position_x`=215.94, `position_y`=-4416.75, `position_z`=247.146, `orientation`=1.0602, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108346; -- Shoveltusk
UPDATE `creature` SET `position_x`=550.27, `position_y`=-4148.48, `position_z`=231.359, `orientation`=0.9047, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108347; -- Shoveltusk
UPDATE `creature` SET `position_x`=133.62, `position_y`=-4285.71, `position_z`=254.068, `orientation`=2.0581, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=23690 AND `guid`=108348; -- Shoveltusk
UPDATE `creature` SET `position_x`=133.35, `position_y`=-4298.7, `position_z`=255.887, `orientation`=4.2051, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=23690 AND `guid`=108349; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=141.4, `position_y`=-4290.08, `position_z`=254.613, `orientation`=0.814, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=23690 AND `guid`=108350; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=1218.42, `position_y`=-5785.23, `position_z`=277.298, `orientation`=0.4679, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108351; -- Shoveltusk
UPDATE `creature` SET `position_x`=1213.48, `position_y`=-5779.96, `position_z`=277.099, `orientation`=0.5805, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108352; -- Shoveltusk
UPDATE `creature` SET `position_x`=921.12, `position_y`=-4247.92, `position_z`=168.749, `orientation`=3.6339, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108353; -- Shoveltusk
UPDATE `creature` SET `position_x`=915.5, `position_y`=-4250.94, `position_z`=170.437, `orientation`=3.5954, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108354; -- Shoveltusk
UPDATE `creature` SET `position_x`=1323.26, `position_y`=-5870.37, `position_z`=288.821, `orientation`=5.0965, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108355; -- Shoveltusk
UPDATE `creature` SET `position_x`=1325.29, `position_y`=-5873.32, `position_z`=289.309, `orientation`=1.975, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108356; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=1325.13, `position_y`=-5869.44, `position_z`=289.163, `orientation`=5.0048, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108357; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=746.85, `position_y`=-4255.03, `position_z`=190.171, `orientation`=0.7125, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108358; -- Shoveltusk
UPDATE `creature` SET `position_x`=751.53, `position_y`=-4250.99, `position_z`=189.74, `orientation`=4.0387, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108359; -- Shoveltusk
UPDATE `creature` SET `position_x`=1151.65, `position_y`=-4216.4, `position_z`=146.433, `orientation`=3.3395, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108360; -- Shoveltusk
UPDATE `creature` SET `position_x`=1154.65, `position_y`=-4220.22, `position_z`=147.977, `orientation`=2.2462, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108361; -- Shoveltusk
UPDATE `creature` SET `position_x`=1243.43, `position_y`=-4411.51, `position_z`=159.11, `orientation`=5.5386, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108362; -- Shoveltusk
UPDATE `creature` SET `position_x`=1249.31, `position_y`=-4416.92, `position_z`=158.949, `orientation`=1.2837, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108363; -- Shoveltusk
UPDATE `creature` SET `position_x`=1010.24, `position_y`=-4120.14, `position_z`=156.544, `orientation`=0.4636, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108364; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=1019.63, `position_y`=-4112.17, `position_z`=156.134, `orientation`=4.1096, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108365; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=1016.19, `position_y`=-4117.17, `position_z`=156.142, `orientation`=4.7981, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108366; -- Shoveltusk
UPDATE `creature` SET `position_x`=1249.55, `position_y`=-4282.62, `position_z`=146.539, `orientation`=2.2017, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108368; -- Shoveltusk
UPDATE `creature` SET `position_x`=1253.11, `position_y`=-4289.48, `position_z`=145.939, `orientation`=2.0497, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108369; -- Shoveltusk
UPDATE `creature` SET `position_x`=1354.4, `position_y`=-4579.69, `position_z`=182.995, `orientation`=4.2062, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108370; -- Shoveltusk
UPDATE `creature` SET `position_x`=1349.91, `position_y`=-4583.65, `position_z`=182.839, `orientation`=0.8163, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108371; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=1345.59, `position_y`=-4578.35, `position_z`=182.831, `orientation`=5.397, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108372; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=1403.5, `position_y`=-4685.37, `position_z`=184.638, `orientation`=1.041, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108373; -- Shoveltusk
UPDATE `creature` SET `position_x`=1407.94, `position_y`=-4683.97, `position_z`=183.738, `orientation`=1.6755, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108374; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=21.43, `position_y`=-4668.18, `position_z`=280.909, `orientation`=5.161, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108375; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=19.29, `position_y`=-4676.78, `position_z`=279.947, `orientation`=0.8901, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108376; -- Shoveltusk
UPDATE `creature` SET `position_x`=53.53, `position_y`=-4754.37, `position_z`=295.77, `orientation`=2.3885, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108378; -- Shoveltusk
UPDATE `creature` SET `position_x`=49.54, `position_y`=-4750.64, `position_z`=294.8, `orientation`=2.6247, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108379; -- Shoveltusk
UPDATE `creature` SET `position_x`=209.16, `position_y`=-4644.35, `position_z`=248.882, `orientation`=0.1278, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108381; -- Shoveltusk
UPDATE `creature` SET `position_x`=1482.06, `position_y`=-4649.82, `position_z`=181.463, `orientation`=4.8109, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108382; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=1488.43, `position_y`=-4655.84, `position_z`=180.255, `orientation`=2.3838, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108383; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=185.65, `position_y`=-4520.09, `position_z`=257.417, `orientation`=5.42, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108384; -- Shoveltusk
UPDATE `creature` SET `position_x`=191.8, `position_y`=-4513.93, `position_z`=256.182, `orientation`=3.9277, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108385; -- Shoveltusk
UPDATE `creature` SET `position_x`=1255.58, `position_y`=-3479.28, `position_z`=170.488, `orientation`=4.0827, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108386; -- Shoveltusk
UPDATE `creature` SET `position_x`=1250.64, `position_y`=-3482.59, `position_z`=170.341, `orientation`=4.3478, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108387; -- Shoveltusk
UPDATE `creature` SET `position_x`=211.46, `position_y`=-4246.86, `position_z`=244.963, `orientation`=0.6109, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108388; -- Shoveltusk
UPDATE `creature` SET `position_x`=206.85, `position_y`=-4241.73, `position_z`=244.397, `orientation`=5.4439, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108389; -- Shoveltusk
UPDATE `creature` SET `position_x`=412.26, `position_y`=-4091.72, `position_z`=263.439, `orientation`=4.2749, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108390; -- Shoveltusk
UPDATE `creature` SET `position_x`=407.3, `position_y`=-4093.04, `position_z`=264.767, `orientation`=0.4903, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108391; -- Shoveltusk
UPDATE `creature` SET `position_x`=1510.67, `position_y`=-3719.7, `position_z`=146.663, `orientation`=0.4205, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108392; -- Shoveltusk
UPDATE `creature` SET `position_x`=1516.64, `position_y`=-3717.03, `position_z`=147.209, `orientation`=2.7634, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108393; -- Shoveltusk
UPDATE `creature` SET `position_x`=883.77, `position_y`=-3784.51, `position_z`=190.665, `orientation`=1.6608, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108394; -- Shoveltusk
UPDATE `creature` SET `position_x`=878.58, `position_y`=-3788.77, `position_z`=191.919, `orientation`=0.688, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108395; -- Shoveltusk
UPDATE `creature` SET `position_x`=1517.45, `position_y`=-3482.93, `position_z`=169.652, `orientation`=5.3597, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108397; -- Shoveltusk
UPDATE `creature` SET `position_x`=449.08, `position_y`=-4183.08, `position_z`=244.791, `orientation`=2.2149, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108399; -- Shoveltusk
UPDATE `creature` SET `position_x`=446.9, `position_y`=-4178.88, `position_z`=245.822, `orientation`=5.1138, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108400; -- Shoveltusk
UPDATE `creature` SET `position_x`=1381.09, `position_y`=-3542.99, `position_z`=159.101, `orientation`=1.3342, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108401; -- Shoveltusk
UPDATE `creature` SET `position_x`=1385.51, `position_y`=-3546.83, `position_z`=158.567, `orientation`=1.2217, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108402; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=1386.09, `position_y`=-3538.39, `position_z`=161.56, `orientation`=3.8862, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108403; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=1383.44, `position_y`=-3851.59, `position_z`=124.45, `orientation`=5.7319, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108405; -- Shoveltusk
UPDATE `creature` SET `position_x`=1379.28, `position_y`=-3845.17, `position_z`=124.886, `orientation`=5.288, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108406; -- Shoveltusk
UPDATE `creature` SET `position_x`=1316.94, `position_y`=-3608.48, `position_z`=145.565, `orientation`=4.6658, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108407; -- Shoveltusk
UPDATE `creature` SET `position_x`=1316.61, `position_y`=-3615.68, `position_z`=144.342, `orientation`=2.3438, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108408; -- Shoveltusk
UPDATE `creature` SET `position_x`=1453.85, `position_y`=-3777.56, `position_z`=132.69, `orientation`=1.0094, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108409; -- Shoveltusk
UPDATE `creature` SET `position_x`=1451.02, `position_y`=-3782.33, `position_z`=131.696, `orientation`=3.9469, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108410; -- Shoveltusk
UPDATE `creature` SET `position_x`=1347.35, `position_y`=-3753.12, `position_z`=128.931, `orientation`=3.927, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108411; -- Shoveltusk
UPDATE `creature` SET `position_x`=1351.43, `position_y`=-3749.7, `position_z`=129.406, `orientation`=4.4367, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108412; -- Shoveltusk
UPDATE `creature` SET `position_x`=618.8, `position_y`=-4413.91, `position_z`=205.571, `orientation`=5.7931, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108413; -- Shoveltusk
UPDATE `creature` SET `position_x`=614.49, `position_y`=-4410.02, `position_z`=206.898, `orientation`=0.9774, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108414; -- Shoveltusk
UPDATE `creature` SET `position_x`=1418.59, `position_y`=-4055.34, `position_z`=122.213, `orientation`=2.123, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108415; -- Shoveltusk
UPDATE `creature` SET `position_x`=1414.99, `position_y`=-4049.51, `position_z`=122.409, `orientation`=3.6748, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108416; -- Shoveltusk
UPDATE `creature` SET `position_x`=1411.72, `position_y`=-4044.67, `position_z`=122.815, `orientation`=1.9722, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108417; -- Shoveltusk
UPDATE `creature` SET `position_x`=477.78, `position_y`=-4444.75, `position_z`=207.533, `orientation`=5.4106, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108418; -- Shoveltusk
UPDATE `creature` SET `position_x`=482.52, `position_y`=-4450.39, `position_z`=207.316, `orientation`=4.6609, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108419; -- Shoveltusk
UPDATE `creature` SET `position_x`=313.18, `position_y`=-4454.23, `position_z`=238.727, `orientation`=0.7081, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108420; -- Shoveltusk
UPDATE `creature` SET `position_x`=317.85, `position_y`=-4450.25, `position_z`=237.856, `orientation`=5.4259, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108421; -- Shoveltusk
UPDATE `creature` SET `position_x`=320.68, `position_y`=-4444.43, `position_z`=237.499, `orientation`=4.2596, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108422; -- Shoveltusk
UPDATE `creature` SET `position_x`=1284.44, `position_y`=-3984.59, `position_z`=136.234, `orientation`=1.7717, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108423; -- Shoveltusk
UPDATE `creature` SET `position_x`=1290.48, `position_y`=-3988.09, `position_z`=136.215, `orientation`=2.6172, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108424; -- Shoveltusk
UPDATE `creature` SET `position_x`=1252.73, `position_y`=-3677.79, `position_z`=146.013, `orientation`=4.2353, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108425; -- Shoveltusk
UPDATE `creature` SET `position_x`=1249.82, `position_y`=-3683.41, `position_z`=144.509, `orientation`=4.834, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108426; -- Shoveltusk
UPDATE `creature` SET `position_x`=216.2, `position_y`=-4850.52, `position_z`=272, `orientation`=3.6558, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108427; -- Shoveltusk
UPDATE `creature` SET `position_x`=216.87, `position_y`=-4844.4, `position_z`=269.926, `orientation`=4.6043, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108428; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=947.23, `position_y`=-4055.46, `position_z`=169.497, `orientation`=1.8972, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108429; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=943.33, `position_y`=-4047.84, `position_z`=168.297, `orientation`=5.9342, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108430; -- Shoveltusk
UPDATE `creature` SET `position_x`=950.01, `position_y`=-4050.26, `position_z`=168.925, `orientation`=5.5227, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108431; -- Shoveltusk
UPDATE `creature` SET `position_x`=746.45, `position_y`=-3953.23, `position_z`=220.336, `orientation`=0.7363, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108432; -- Shoveltusk
UPDATE `creature` SET `position_x`=751.03, `position_y`=-3949.08, `position_z`=219.857, `orientation`=2.785, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108433; -- Shoveltusk
UPDATE `creature` SET `position_x`=283.26, `position_y`=-4582.72, `position_z`=238.22, `orientation`=6.0287, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108435; -- Shoveltusk
UPDATE `creature` SET `position_x`=280.79, `position_y`=-4577.07, `position_z`=238.394, `orientation`=5.1243, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108436; -- Shoveltusk
UPDATE `creature` SET `position_x`=482.38, `position_y`=-5716.24, `position_z`=294.943, `orientation`=0.1746, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108437; -- Shoveltusk
UPDATE `creature` SET `position_x`=477.46, `position_y`=-5709.26, `position_z`=294.823, `orientation`=5.3265, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108438; -- Shoveltusk
UPDATE `creature` SET `position_x`=554.85, `position_y`=-4715.35, `position_z`=206.046, `orientation`=1.8675, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108439; -- Shoveltusk
UPDATE `creature` SET `position_x`=87.76, `position_y`=-5453.03, `position_z`=383.439, `orientation`=2.3213, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108441; -- Shoveltusk
UPDATE `creature` SET `position_x`=150.13, `position_y`=-5551.63, `position_z`=378.753, `orientation`=6.0129, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108442; -- Shoveltusk
UPDATE `creature` SET `position_x`=144.11, `position_y`=-5544.73, `position_z`=378.724, `orientation`=5.4295, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108443; -- Shoveltusk
UPDATE `creature` SET `position_x`=1416, `position_y`=-4484.88, `position_z`=160.349, `orientation`=4.5299, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108444; -- Shoveltusk
UPDATE `creature` SET `position_x`=1411.06, `position_y`=-4487.51, `position_z`=160.394, `orientation`=5.2011, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108445; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=1386.25, `position_y`=-4421.33, `position_z`=151.572, `orientation`=2.1827, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108446; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=1382.28, `position_y`=-4415.67, `position_z`=151.567, `orientation`=4.4269, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108447; -- Shoveltusk
UPDATE `creature` SET `position_x`=1386.12, `position_y`=-4409.46, `position_z`=150.88, `orientation`=4.1596, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108448; -- Shoveltusk
UPDATE `creature` SET `position_x`=309.64, `position_y`=-5546.55, `position_z`=314.439, `orientation`=5.6338, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108449; -- Shoveltusk
UPDATE `creature` SET `position_x`=317.32, `position_y`=-5553.74, `position_z`=311.485, `orientation`=2.3387, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108450; -- Shoveltusk
UPDATE `creature` SET `position_x`=381.01, `position_y`=-5617.23, `position_z`=295.443, `orientation`=3.6297, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108451; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=378.61, `position_y`=-5620.5, `position_z`=296.406, `orientation`=2.8729, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108452; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=385.42, `position_y`=-5620, `position_z`=295.562, `orientation`=2.4614, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108453; -- Shoveltusk
UPDATE `creature` SET `position_x`=447.25, `position_y`=-5750.14, `position_z`=302.448, `orientation`=4.7473, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108454; -- Shoveltusk
UPDATE `creature` SET `position_x`=451.45, `position_y`=-5749.21, `position_z`=302.762, `orientation`=5.8907, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108455; -- Shoveltusk
UPDATE `creature` SET `position_x`=541.32, `position_y`=-5552.86, `position_z`=274.559, `orientation`=0.0098, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108456; -- Shoveltusk
UPDATE `creature` SET `position_x`=483.89, `position_y`=-5850.53, `position_z`=305.815, `orientation`=2.0389, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108457; -- Shoveltusk
UPDATE `creature` SET `position_x`=479.39, `position_y`=-5844.92, `position_z`=305.413, `orientation`=5.3886, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108458; -- Shoveltusk
UPDATE `creature` SET `position_x`=649.09, `position_y`=-6016.91, `position_z`=302.021, `orientation`=5.6091, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108459; -- Shoveltusk
UPDATE `creature` SET `position_x`=643.82, `position_y`=-6014.54, `position_z`=302.278, `orientation`=3.5507, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108460; -- Shoveltusk
UPDATE `creature` SET `position_x`=718.09, `position_y`=-5916.12, `position_z`=287.466, `orientation`=5.4496, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108461; -- Shoveltusk
UPDATE `creature` SET `position_x`=723.13, `position_y`=-5922.73, `position_z`=288.276, `orientation`=2.2227, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108462; -- Shoveltusk
UPDATE `creature` SET `position_x`=549.44, `position_y`=-6016.91, `position_z`=312.524, `orientation`=0.2703, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108464; -- Shoveltusk
UPDATE `creature` SET `position_x`=555.66, `position_y`=-6025.26, `position_z`=313.043, `orientation`=2.2108, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108465; -- Shoveltusk
UPDATE `creature` SET `position_x`=882.21, `position_y`=-5883.62, `position_z`=279.606, `orientation`=0.2111, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108466; -- Shoveltusk
UPDATE `creature` SET `position_x`=887.5, `position_y`=-5890.61, `position_z`=280.194, `orientation`=2.2186, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108467; -- Shoveltusk
UPDATE `creature` SET `id`=24791, `curhealth`=6986, `position_x`=884.43, `position_y`=-5878.6, `position_z`=277.832, `orientation`=5.044, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108468; -- Shoveltusk Calf (was Shoveltusk)
UPDATE `creature` SET `position_x`=980.69, `position_y`=-5881.91, `position_z`=277.591, `orientation`=2.7253, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108469; -- Shoveltusk
UPDATE `creature` SET `position_x`=983.9, `position_y`=-5887.98, `position_z`=279.454, `orientation`=2.0567, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108470; -- Shoveltusk
UPDATE `creature` SET `position_x`=1091.01, `position_y`=-6049.57, `position_z`=270.729, `orientation`=4.0336, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108471; -- Shoveltusk
UPDATE `creature` SET `position_x`=1092.97, `position_y`=-6044.21, `position_z`=270.997, `orientation`=3.735, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108472; -- Shoveltusk
UPDATE `creature` SET `position_x`=1121.08, `position_y`=-5946.94, `position_z`=275.653, `orientation`=4.0314, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108473; -- Shoveltusk
UPDATE `creature` SET `position_x`=1116.79, `position_y`=-5952.23, `position_z`=274.344, `orientation`=2.4822, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108474; -- Shoveltusk
UPDATE `creature` SET `position_x`=1415.7, `position_y`=-5985.07, `position_z`=281.326, `orientation`=2.6906, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108475; -- Shoveltusk
UPDATE `creature` SET `position_x`=1409, `position_y`=-5978.81, `position_z`=282.332, `orientation`=5.5309, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108476; -- Shoveltusk
UPDATE `creature` SET `position_x`=1419.67, `position_y`=-5988.96, `position_z`=281.016, `orientation`=2.3672, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108477; -- Shoveltusk
UPDATE `creature` SET `position_x`=1416.41, `position_y`=-5817.01, `position_z`=276.119, `orientation`=1.0074, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108480; -- Shoveltusk
UPDATE `creature` SET `position_x`=1423.03, `position_y`=-5811.13, `position_z`=274.253, `orientation`=3.8677, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108481; -- Shoveltusk
UPDATE `creature` SET `position_x`=1408.01, `position_y`=-5823.66, `position_z`=279.15, `orientation`=0.6701, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108482; -- Shoveltusk
UPDATE `creature` SET `position_x`=1308.26, `position_y`=-6178.34, `position_z`=265.127, `orientation`=1.4255, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108483; -- Shoveltusk
UPDATE `creature` SET `position_x`=1313.2, `position_y`=-6181.19, `position_z`=266.441, `orientation`=4.8962, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108484; -- Shoveltusk
UPDATE `creature` SET `position_x`=1315.63, `position_y`=-6191.33, `position_z`=267.516, `orientation`=1.8058, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23690 AND `guid`=108485; -- Shoveltusk
UPDATE `creature` SET `position_x`=1284.9, `position_y`=-6016.36, `position_z`=282.625, `orientation`=4.232, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108522; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=183.66, `position_y`=-5417.01, `position_z`=337.483, `orientation`=2.5125, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108525; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=166.51, `position_y`=-5582.7, `position_z`=376.991, `orientation`=2.6467, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108527; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1150.02, `position_y`=-5748.29, `position_z`=229.818, `orientation`=0.8023, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108536; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1016.63, `position_y`=-5816.83, `position_z`=256.085, `orientation`=3.1023, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108537; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=950.62, `position_y`=-5833.06, `position_z`=261.131, `orientation`=0.8002, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108538; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=88.45, `position_y`=-5550.72, `position_z`=391.927, `orientation`=4.3093, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108540; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=650.48, `position_y`=-5984.87, `position_z`=299.875, `orientation`=0.8527, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108543; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1120.08, `position_y`=-5632.62, `position_z`=215.19, `orientation`=5.9171, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108544; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1125.48, `position_y`=-5549.86, `position_z`=202.757, `orientation`=1.0818, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108545; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1350.85, `position_y`=-5651.32, `position_z`=227.1, `orientation`=4.6135, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108546; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1318.17, `position_y`=-5751.38, `position_z`=263.304, `orientation`=5.1343, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108547; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1379.01, `position_y`=-5715.83, `position_z`=248.108, `orientation`=2.9151, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108548; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1282.75, `position_y`=-5484.39, `position_z`=190.625, `orientation`=2.3372, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108549; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1236.82, `position_y`=-5948.33, `position_z`=285.126, `orientation`=0.4484, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108550; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1119.02, `position_y`=-5851.71, `position_z`=258.066, `orientation`=4.9569, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108551; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1083.6, `position_y`=-5783.95, `position_z`=238.425, `orientation`=4.2498, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108552; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1482.1, `position_y`=-5750.5, `position_z`=262.485, `orientation`=3.8846, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108553; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1517.32, `position_y`=-5817.46, `position_z`=272.72, `orientation`=2.329, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108554; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1448.87, `position_y`=-5850.13, `position_z`=278.244, `orientation`=4.3688, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108555; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1218.08, `position_y`=-5883.88, `position_z`=275.066, `orientation`=3.0634, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108556; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1282.19, `position_y`=-5851.72, `position_z`=279.703, `orientation`=5.3679, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108557; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1281.06, `position_y`=-5682.14, `position_z`=234.615, `orientation`=2.278, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108558; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1231.6, `position_y`=-5731.35, `position_z`=234.691, `orientation`=1.3839, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108559; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1212.32, `position_y`=-6029.4, `position_z`=273.557, `orientation`=5.9412, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108560; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=750.33, `position_y`=-4582.16, `position_z`=197.839, `orientation`=1.5013, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108561; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1185.02, `position_y`=-5582.8, `position_z`=208.069, `orientation`=1.773, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108564; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=752.43, `position_y`=-5617.06, `position_z`=229.7, `orientation`=3.6564, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108565; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=815.56, `position_y`=-5730.17, `position_z`=250.057, `orientation`=0.7904, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108566; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=646.16, `position_y`=-5582.2, `position_z`=269.826, `orientation`=2.035, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108568; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=484.02, `position_y`=-5500.17, `position_z`=275.031, `orientation`=4.8027, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108569; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=425.15, `position_y`=-5461.67, `position_z`=284.251, `orientation`=0.6414, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108570; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=547.34, `position_y`=-5482.22, `position_z`=266.887, `orientation`=2.0834, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108571; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=465.94, `position_y`=-5413.56, `position_z`=275.54, `orientation`=2.4907, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108572; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=133.92, `position_y`=-5441.39, `position_z`=367.535, `orientation`=1.3874, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108574; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=218.59, `position_y`=-5517.34, `position_z`=337.392, `orientation`=0.1059, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108575; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1033.43, `position_y`=-4005.36, `position_z`=162.406, `orientation`=0.8475, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108578; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=333.18, `position_y`=-5332.53, `position_z`=298.759, `orientation`=3.3941, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108579; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=385.67, `position_y`=-5398.36, `position_z`=284.429, `orientation`=3.6358, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108580; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1250.31, `position_y`=-5416.01, `position_z`=179.636, `orientation`=4.0474, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108581; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=716.82, `position_y`=-5550.18, `position_z`=230.766, `orientation`=1.0218, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108582; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=516.75, `position_y`=-6049.58, `position_z`=320.542, `orientation`=0.7877, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108583; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1107.97, `position_y`=-6164.58, `position_z`=262.451, `orientation`=0.7885, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108584; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=620.52, `position_y`=-5913.9, `position_z`=297.406, `orientation`=0.7909, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108585; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1016.52, `position_y`=-4183.7, `position_z`=160.566, `orientation`=2.7803, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108587; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=684.33, `position_y`=-4349.29, `position_z`=202.162, `orientation`=5.4418, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108588; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=581.49, `position_y`=-4652.12, `position_z`=203.273, `orientation`=0.8609, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108589; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1248.97, `position_y`=-6261.72, `position_z`=266.636, `orientation`=3.7868, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108590; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=348.78, `position_y`=-4883.43, `position_z`=247.973, `orientation`=2.8749, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108591; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=417.11, `position_y`=-4849.76, `position_z`=226.282, `orientation`=5.2314, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108592; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=283.29, `position_y`=-4750.74, `position_z`=237.068, `orientation`=3.8674, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108594; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=316.25, `position_y`=-4816.68, `position_z`=244.616, `orientation`=0.7624, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108595; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=485, `position_y`=-4812.96, `position_z`=217.429, `orientation`=0.742, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108596; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=514.82, `position_y`=-4717.12, `position_z`=202.714, `orientation`=1.4883, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108597; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=615.18, `position_y`=-4720.15, `position_z`=208.359, `orientation`=1.4275, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108598; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=647.13, `position_y`=-4615.9, `position_z`=202.708, `orientation`=3.0002, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108599; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=252.02, `position_y`=-4149.25, `position_z`=253.709, `orientation`=1.1349, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108601; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=651.34, `position_y`=-4447.47, `position_z`=201.154, `orientation`=0.7495, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108602; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=782.59, `position_y`=-3785.62, `position_z`=211.586, `orientation`=3.6585, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108603; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=849.21, `position_y`=-3816.82, `position_z`=197.042, `orientation`=3.4697, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108604; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=416.42, `position_y`=-5332.9, `position_z`=275.166, `orientation`=2.3582, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108605; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=218.4, `position_y`=-5360.16, `position_z`=322.167, `orientation`=5.4441, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108607; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=452.38, `position_y`=-4750.59, `position_z`=208.547, `orientation`=6.1521, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108608; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=916.39, `position_y`=-4154.73, `position_z`=165.961, `orientation`=2.1627, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108610; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=126.57, `position_y`=-4288.68, `position_z`=253.497, `orientation`=4.0296, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108614; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=684.16, `position_y`=-4517.11, `position_z`=198.681, `orientation`=2.9172, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108615; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=381.16, `position_y`=-4782.29, `position_z`=228.396, `orientation`=1.1428, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108616; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=297.8, `position_y`=-4297.38, `position_z`=247.775, `orientation`=1.9979, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108617; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=648.86, `position_y`=-5815.83, `position_z`=288.195, `orientation`=1.0512, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108620; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=16.28, `position_y`=-4783.91, `position_z`=298.159, `orientation`=3.5556, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108621; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=816.33, `position_y`=-5650.16, `position_z`=227.408, `orientation`=2.8008, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108622; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=616.56, `position_y`=-4550.99, `position_z`=204.155, `orientation`=3.6142, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108623; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=583.94, `position_y`=-4481.8, `position_z`=204.104, `orientation`=4.2082, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108624; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=251.71, `position_y`=-4349.06, `position_z`=249.397, `orientation`=3.9241, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108626; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=191.36, `position_y`=-4391.91, `position_z`=249.53, `orientation`=3.5772, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108627; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1251.37, `position_y`=-5801.52, `position_z`=274.744, `orientation`=3.4677, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108628; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=949.94, `position_y`=-4219.24, `position_z`=160.085, `orientation`=3.6767, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108629; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1316.99, `position_y`=-5917.68, `position_z`=294.568, `orientation`=5.4299, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108630; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1052.4, `position_y`=-4247.18, `position_z`=163.834, `orientation`=3.9388, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108631; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=677.18, `position_y`=-4760.08, `position_z`=209.086, `orientation`=1.0062, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108632; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1150.65, `position_y`=-4283.64, `position_z`=158.304, `orientation`=4.7943, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108634; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1247.01, `position_y`=-4316.76, `position_z`=145.745, `orientation`=3.157, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108635; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1216.33, `position_y`=-4248.97, `position_z`=149.546, `orientation`=5.2449, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108636; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=782.82, `position_y`=-4220.89, `position_z`=182.749, `orientation`=3.8313, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108637; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=717.11, `position_y`=-4248.84, `position_z`=195.382, `orientation`=0.363, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108638; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1119.03, `position_y`=-4215.09, `position_z`=155.105, `orientation`=5.335, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108639; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=983.1, `position_y`=-4131.06, `position_z`=163.34, `orientation`=0.9066, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108640; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1272.16, `position_y`=-4399.31, `position_z`=152.508, `orientation`=1.8115, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108641; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1321.95, `position_y`=-6108.24, `position_z`=266.488, `orientation`=3.4573, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108642; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1214.04, `position_y`=-4417.16, `position_z`=167.441, `orientation`=3.8719, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108643; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1184.75, `position_y`=-4348.54, `position_z`=161.773, `orientation`=1.7744, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108644; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=141.99, `position_y`=-4654.53, `position_z`=292.145, `orientation`=0.5252, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108645; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1283.45, `position_y`=-3616.99, `position_z`=149.468, `orientation`=5.4114, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108646; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1459.53, `position_y`=-3648.54, `position_z`=144.423, `orientation`=4.6821, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108647; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=216.99, `position_y`=-4580.57, `position_z`=249.018, `orientation`=4.6738, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108648; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1485.51, `position_y`=-3585.21, `position_z`=160.905, `orientation`=3.8468, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108649; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1481.89, `position_y`=-4584.07, `position_z`=176.597, `orientation`=3.9437, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108650; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1515.92, `position_y`=-4648.72, `position_z`=177.619, `orientation`=1.3161, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108651; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1479.74, `position_y`=-4714.57, `position_z`=179.416, `orientation`=3.3383, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108652; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=916.58, `position_y`=-4016.51, `position_z`=170.521, `orientation`=2.832, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108653; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=210.85, `position_y`=-4461.87, `position_z`=248.837, `orientation`=3.6351, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108654; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=248.73, `position_y`=-4515.71, `position_z`=248.174, `orientation`=0.211, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108655; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=220.04, `position_y`=-4217.72, `position_z`=242.641, `orientation`=5.4176, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108656; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1251.88, `position_y`=-3513.28, `position_z`=167.988, `orientation`=0.5373, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108657; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=310.2, `position_y`=-4108.87, `position_z`=268.824, `orientation`=0.5825, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108658; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=382.51, `position_y`=-4099.44, `position_z`=264.691, `orientation`=2.3504, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108659; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1281.76, `position_y`=-4015.73, `position_z`=137.452, `orientation`=2.3163, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108660; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1293.49, `position_y`=-3950.88, `position_z`=134.721, `orientation`=4.0016, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108661; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=512.47, `position_y`=-4130.62, `position_z`=235.987, `orientation`=4.7488, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108662; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1313.9, `position_y`=-3549.13, `position_z`=157.279, `orientation`=2.1459, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108663; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1516.46, `position_y`=-3682.7, `position_z`=151.03, `orientation`=1.363, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108664; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=583.38, `position_y`=-4149.3, `position_z`=226.656, `orientation`=5.7183, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108665; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=514.04, `position_y`=-4150.29, `position_z`=232.361, `orientation`=5.1604, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108666; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1458.21, `position_y`=-3533.49, `position_z`=162.272, `orientation`=4.3786, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108667; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=749.95, `position_y`=-3851.75, `position_z`=230.988, `orientation`=3.6049, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108668; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=483.05, `position_y`=-4215.99, `position_z`=234.94, `orientation`=5.5345, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108669; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1517.43, `position_y`=-3517.27, `position_z`=170.67, `orientation`=5.7186, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108670; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1450.73, `position_y`=-3849.03, `position_z`=130.339, `orientation`=0.336, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108671; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=618.76, `position_y`=-4383.53, `position_z`=206.74, `orientation`=2.4072, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108672; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1384.95, `position_y`=-3883.77, `position_z`=123.299, `orientation`=5.4436, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108674; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=513.76, `position_y`=-5447.68, `position_z`=265.579, `orientation`=5.6346, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108675; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1444.41, `position_y`=-4017.51, `position_z`=119.541, `orientation`=5.6643, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108677; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=451.69, `position_y`=-4449.26, `position_z`=212.993, `orientation`=4.2928, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108678; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1416.11, `position_y`=-4111.84, `position_z`=125.166, `orientation`=2.4581, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108679; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=549.96, `position_y`=-4418.66, `position_z`=205.531, `orientation`=5.4372, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108680; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1381.56, `position_y`=-4051.07, `position_z`=128.123, `orientation`=3.6406, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108681; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1416.16, `position_y`=-3949.9, `position_z`=124.786, `orientation`=0.1373, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108682; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1315.57, `position_y`=-3714.13, `position_z`=129.446, `orientation`=2.8174, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108683; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=480.24, `position_y`=-4383.64, `position_z`=213.069, `orientation`=3.9355, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108684; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=782.62, `position_y`=-5917.68, `position_z`=283.612, `orientation`=0.8013, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108685; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=250.99, `position_y`=-4850.13, `position_z`=261.022, `orientation`=0.102, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108686; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=315.16, `position_y`=-4382.08, `position_z`=237.969, `orientation`=5.9583, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108687; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=216.46, `position_y`=-4782.36, `position_z`=258.668, `orientation`=3.0019, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108688; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=417.62, `position_y`=-4348.54, `position_z`=224.868, `orientation`=2.41, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108689; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1151.1, `position_y`=-5918.12, `position_z`=278.339, `orientation`=4.001, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108690; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=782.5, `position_y`=-3948.53, `position_z`=211.993, `orientation`=1.501, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108691; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=812.69, `position_y`=-3885.18, `position_z`=208.357, `orientation`=5.7435, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108692; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=615.07, `position_y`=-5748.59, `position_z`=282.586, `orientation`=3.8759, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108693; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=702.06, `position_y`=-5748.53, `position_z`=281.037, `orientation`=5.9386, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108694; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=484.97, `position_y`=-5650.5, `position_z`=285.84, `orientation`=3.8643, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108696; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=550.42, `position_y`=-4583.87, `position_z`=204.548, `orientation`=5.8877, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108697; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=613.96, `position_y`=-5515.09, `position_z`=263.445, `orientation`=2.7158, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108698; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1449, `position_y`=-4518.65, `position_z`=170.688, `orientation`=0.4265, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108700; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=82.11, `position_y`=-5483.06, `position_z`=389.918, `orientation`=1.7882, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108701; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=147.26, `position_y`=-5516.81, `position_z`=378.15, `orientation`=1.2325, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108703; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1416.31, `position_y`=-4453.26, `position_z`=154.627, `orientation`=3.8197, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108704; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1383.01, `position_y`=-4382.81, `position_z`=148.289, `orientation`=2.5721, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108705; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=345.62, `position_y`=-5519.68, `position_z`=300.337, `orientation`=2.9496, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108706; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=415, `position_y`=-5617.42, `position_z`=292.723, `orientation`=4.0941, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108707; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=390.9, `position_y`=-5690.55, `position_z`=300.318, `orientation`=5.5309, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108708; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=450.16, `position_y`=-5851.65, `position_z`=301.882, `orientation`=1.3405, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108709; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=447.47, `position_y`=-5715.79, `position_z`=297.532, `orientation`=2.3896, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108711; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=385.01, `position_y`=-6018.83, `position_z`=325.714, `orientation`=5.3551, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108712; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=584.27, `position_y`=-6015.41, `position_z`=313.282, `orientation`=3.9541, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108713; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=581.89, `position_y`=-5849.81, `position_z`=291.617, `orientation`=0.3991, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108714; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1051.93, `position_y`=-5884.26, `position_z`=269.282, `orientation`=3.9724, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108715; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=885.68, `position_y`=-5916.51, `position_z`=281.46, `orientation`=3.8888, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108716; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=418.51, `position_y`=-5785.4, `position_z`=301.664, `orientation`=1.171, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108718; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1015.34, `position_y`=-5973.39, `position_z`=285.165, `orientation`=5.7024, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108719; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1078.11, `position_y`=-5949.57, `position_z`=277.204, `orientation`=5.6306, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108720; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1100.15, `position_y`=-6080.3, `position_z`=265.746, `orientation`=5.2533, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108721; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1114.6, `position_y`=-6015.64, `position_z`=272.816, `orientation`=5.64, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108722; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1417.66, `position_y`=-5949.14, `position_z`=283.699, `orientation`=5.9123, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108723; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1346.49, `position_y`=-5981.86, `position_z`=288.578, `orientation`=5.5491, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108725; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1380.03, `position_y`=-5883.04, `position_z`=290.082, `orientation`=3.6904, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108727; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1350.59, `position_y`=-5817.87, `position_z`=281.543, `orientation`=4.6458, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108728; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1366.14, `position_y`=-6074.35, `position_z`=277.311, `orientation`=4.412, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108729; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1285.89, `position_y`=-6182.88, `position_z`=259.636, `orientation`=0.8276, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108730; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=1417.75, `position_y`=-5783.18, `position_z`=266.773, `orientation`=1.1861, `wander_distance`=50, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=23691 AND `guid`=108731; -- Shoveltusk Stag
UPDATE `creature` SET `position_x`=745.18, `position_y`=-5557.28, `position_z`=229.526, `orientation`=1.1432, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116286; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=977.79, `position_y`=-5788.68, `position_z`=246.419, `orientation`=0.5415, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116299; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=991.46, `position_y`=-5791.4, `position_z`=247.993, `orientation`=2.3644, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116300; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=687.14, `position_y`=-5810.41, `position_z`=284.122, `orientation`=4.1454, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116301; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=656.25, `position_y`=-5755.56, `position_z`=283.811, `orientation`=2.2539, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116302; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=654.69, `position_y`=-6012.88, `position_z`=300.312, `orientation`=3.7654, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116303; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1147.88, `position_y`=-5725.63, `position_z`=227.068, `orientation`=1.2784, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116305; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1156.05, `position_y`=-5715.33, `position_z`=226.268, `orientation`=3.8236, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116306; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=679.33, `position_y`=-5823.12, `position_z`=286.881, `orientation`=1.0379, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116308; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=754.36, `position_y`=-5544.9, `position_z`=226.515, `orientation`=3.9074, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116309; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1126, `position_y`=-5580.96, `position_z`=204.474, `orientation`=3.9845, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116310; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1112.58, `position_y`=-5595.93, `position_z`=208.853, `orientation`=1.1333, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116311; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1178.01, `position_y`=-5555.66, `position_z`=203.042, `orientation`=0.7404, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116312; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1188.42, `position_y`=-5545.44, `position_z`=201.724, `orientation`=3.9607, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116313; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1330.22, `position_y`=-5627.4, `position_z`=219.696, `orientation`=2.5395, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116314; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1326.32, `position_y`=-5621.88, `position_z`=217.759, `orientation`=4.5048, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116315; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1312.73, `position_y`=-5785.94, `position_z`=271.902, `orientation`=0.416, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116316; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1319.78, `position_y`=-5778.43, `position_z`=270.99, `orientation`=4.3117, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116317; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1304.75, `position_y`=-5499.56, `position_z`=195.097, `orientation`=1.3824, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116318; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1313.1, `position_y`=-5483.42, `position_z`=193.521, `orientation`=4.0076, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116319; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1311.59, `position_y`=-6022.14, `position_z`=283.455, `orientation`=1.0658, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116320; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1321.85, `position_y`=-6018.53, `position_z`=284.261, `orientation`=2.772, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116321; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1069.47, `position_y`=-5744.04, `position_z`=232.063, `orientation`=4.6987, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116322; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1069.02, `position_y`=-5754.84, `position_z`=234.405, `orientation`=3.0543, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116323; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1146.57, `position_y`=-5882.78, `position_z`=271.763, `orientation`=0.6109, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116324; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1145.98, `position_y`=-5887.18, `position_z`=273.096, `orientation`=3.6303, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116325; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1409.8, `position_y`=-5721.96, `position_z`=251.804, `orientation`=0.8788, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116326; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1423.83, `position_y`=-5711.57, `position_z`=252.072, `orientation`=3.5515, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116327; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1477.19, `position_y`=-5790.56, `position_z`=266.476, `orientation`=0.7551, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116328; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1489.75, `position_y`=-5778.78, `position_z`=265.333, `orientation`=3.8938, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116329; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1256.01, `position_y`=-5910.79, `position_z`=284.337, `orientation`=3.9029, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116330; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1247.3, `position_y`=-5920.31, `position_z`=283.657, `orientation`=5.5327, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116332; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1256.62, `position_y`=-5700.53, `position_z`=232.785, `orientation`=1.7916, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116333; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1255.11, `position_y`=-5688.86, `position_z`=229.581, `orientation`=3.927, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116334; -- Shoveltusk Calf
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=785.45, `position_y`=-5866.27, `position_z`=280.573, `orientation`=1.9785, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116335; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `position_x`=788.1, `position_y`=-5852.87, `position_z`=278.647, `orientation`=3.8363, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116336; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=776.06, `position_y`=-5864.09, `position_z`=280.639, `orientation`=0.8028, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116337; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=408.87, `position_y`=-6042.81, `position_z`=324.214, `orientation`=5.6952, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116338; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=787.14, `position_y`=-5645.26, `position_z`=230.824, `orientation`=4.0322, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116339; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=839.48, `position_y`=-5689.72, `position_z`=235.243, `orientation`=1.2868, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=24791 AND `guid`=116340; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=846.66, `position_y`=-5682, `position_z`=230.662, `orientation`=3.1023, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=24791 AND `guid`=116341; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1226.92, `position_y`=-5455.84, `position_z`=189.15, `orientation`=2.3618, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116344; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=537.83, `position_y`=-5547.1, `position_z`=273.246, `orientation`=5.258, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116345; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=538.17, `position_y`=-5556.76, `position_z`=274.792, `orientation`=6.2483, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116347; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=476.58, `position_y`=-5527.11, `position_z`=279.469, `orientation`=0.8601, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116348; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=483.06, `position_y`=-5519.27, `position_z`=277.452, `orientation`=4.0392, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116349; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=623.64, `position_y`=-5577.32, `position_z`=273.688, `orientation`=4.1286, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116351; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=617.69, `position_y`=-5589.86, `position_z`=276.279, `orientation`=1.2422, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116352; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=518.53, `position_y`=-5421.83, `position_z`=259.01, `orientation`=2.6903, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116353; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=512.57, `position_y`=-5414.23, `position_z`=261.555, `orientation`=3.1828, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116354; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=250.11, `position_y`=-5478.22, `position_z`=334.336, `orientation`=1.7802, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116356; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=250.17, `position_y`=-5492.42, `position_z`=332.639, `orientation`=1.5576, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116357; -- Shoveltusk Calf
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=254.22, `position_y`=-5485.72, `position_z`=332.534, `orientation`=3.8921, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116358; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `position_x`=540.66, `position_y`=-5786.12, `position_z`=294.944, `orientation`=3.0718, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116359; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=545.69, `position_y`=-5778.28, `position_z`=296.084, `orientation`=1.6232, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116360; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=558.04, `position_y`=-5643.28, `position_z`=285.508, `orientation`=3.8907, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116361; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=548.99, `position_y`=-5655.68, `position_z`=284.495, `orientation`=1.2493, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116362; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=622.9, `position_y`=-5478.7, `position_z`=250.277, `orientation`=3.6121, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116363; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=611.5, `position_y`=-5491.44, `position_z`=257.792, `orientation`=1.1546, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116364; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=544.83, `position_y`=-5555.82, `position_z`=275.595, `orientation`=4.1713, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116372; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=321.66, `position_y`=-5373.2, `position_z`=301.359, `orientation`=3.8494, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116373; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=323.52, `position_y`=-5383.71, `position_z`=299.513, `orientation`=2.3842, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116374; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=484.72, `position_y`=-5710.82, `position_z`=295.063, `orientation`=3.543, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116375; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1245.74, `position_y`=-5389.4, `position_z`=177.833, `orientation`=0.8655, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116376; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1256.6, `position_y`=-5379.29, `position_z`=177.76, `orientation`=3.7748, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116377; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=648.33, `position_y`=-5746.74, `position_z`=280.811, `orientation`=5.542, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116378; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=875.92, `position_y`=-4152.65, `position_z`=172.567, `orientation`=0.3592, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116379; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=886.77, `position_y`=-4145.16, `position_z`=172.516, `orientation`=3.006, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116380; -- Shoveltusk Calf
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=877.53, `position_y`=-4144.39, `position_z`=172.367, `orientation`=5.5488, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116381; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `position_x`=418.13, `position_y`=-6042.81, `position_z`=325.911, `orientation`=4.9613, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116382; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=352.38, `position_y`=-4913.38, `position_z`=250.829, `orientation`=6.2812, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=24791 AND `guid`=116383; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=354.49, `position_y`=-4922.5, `position_z`=250.803, `orientation`=0.2957, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=24791 AND `guid`=116384; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=285.99, `position_y`=-4886.86, `position_z`=260.664, `orientation`=2.3052, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116385; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=278.86, `position_y`=-4880.17, `position_z`=260.566, `orientation`=5.8294, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116387; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=252.85, `position_y`=-4745.24, `position_z`=245.196, `orientation`=1.7802, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116388; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=248.6, `position_y`=-4753.77, `position_z`=249.707, `orientation`=4.7822, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116389; -- Shoveltusk Calf
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=259.14, `position_y`=-4750.96, `position_z`=245.697, `orientation`=3.0219, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116390; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `position_x`=343.11, `position_y`=-4723.42, `position_z`=227.734, `orientation`=0.5582, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116391; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=376.46, `position_y`=-4821.69, `position_z`=231.232, `orientation`=0.5942, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116393; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=455.43, `position_y`=-4786.71, `position_z`=215.018, `orientation`=2.7279, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116395; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=445.03, `position_y`=-4778.22, `position_z`=214.167, `orientation`=5.3828, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116396; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=611.6, `position_y`=-4676.52, `position_z`=201.656, `orientation`=5.1309, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116397; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=620.42, `position_y`=-4689.24, `position_z`=202.312, `orientation`=2.4453, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116398; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=721.77, `position_y`=-4646.62, `position_z`=193.681, `orientation`=3.7553, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116399; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=709.42, `position_y`=-4644.66, `position_z`=192.7, `orientation`=5.4972, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116400; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=680.23, `position_y`=-4545.82, `position_z`=199.288, `orientation`=5.2794, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116401; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=678.66, `position_y`=-4555.57, `position_z`=200.849, `orientation`=0.5758, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116402; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=710.73, `position_y`=-4447.19, `position_z`=194.537, `orientation`=5.293, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116403; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=709.78, `position_y`=-4457.2, `position_z`=194.982, `orientation`=0.7939, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116404; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=785.51, `position_y`=-3822.29, `position_z`=217.203, `orientation`=2.1919, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116405; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=775.74, `position_y`=-3812.61, `position_z`=219.544, `orientation`=5.6954, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116406; -- Shoveltusk Calf
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=781.18, `position_y`=-3816.23, `position_z`=218.488, `orientation`=2.4429, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116407; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `position_x`=817.41, `position_y`=-5786.68, `position_z`=263.068, `orientation`=1.0582, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116408; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=816.15, `position_y`=-5778.18, `position_z`=261.184, `orientation`=1.8151, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116409; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=210.24, `position_y`=-5323.84, `position_z`=319.43, `orientation`=0.3115, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116410; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=221.91, `position_y`=-5318, `position_z`=314.787, `orientation`=3.7825, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116411; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=121.3, `position_y`=-4472.03, `position_z`=256.169, `orientation`=0.5236, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116413; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=127.63, `position_y`=-4476.75, `position_z`=257.231, `orientation`=4.6775, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116414; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=143.71, `position_y`=-4294.09, `position_z`=254.902, `orientation`=6.2766, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=24791 AND `guid`=116415; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=354.23, `position_y`=-4222.58, `position_z`=251.967, `orientation`=2.3479, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116416; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=355.24, `position_y`=-4212.08, `position_z`=252.427, `orientation`=3.7477, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116417; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=341.64, `position_y`=-4222.8, `position_z`=253.335, `orientation`=0.7235, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116418; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=534.15, `position_y`=-3993.55, `position_z`=259.491, `orientation`=4.2723, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=24791 AND `guid`=116419; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=533.38, `position_y`=-3993.59, `position_z`=259.697, `orientation`=4.309, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=24791 AND `guid`=116420; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=53.99, `position_y`=-4746.54, `position_z`=294.314, `orientation`=3.8852, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116421; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1252.15, `position_y`=-3843.13, `position_z`=136.176, `orientation`=4.291, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116422; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1244.02, `position_y`=-3852.24, `position_z`=137.513, `orientation`=0.5351, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116423; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1244.3, `position_y`=-3842.77, `position_z`=137.461, `orientation`=5.4136, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116424; -- Shoveltusk Calf
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=578.86, `position_y`=-4512.01, `position_z`=205.039, `orientation`=5.6, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116425; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `position_x`=587.93, `position_y`=-4512.41, `position_z`=204.925, `orientation`=2.042, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116426; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=583.1, `position_y`=-4521.38, `position_z`=204.612, `orientation`=1.8326, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116427; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=379.53, `position_y`=-5306.36, `position_z`=284.969, `orientation`=5.2747, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116428; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=379.52, `position_y`=-5315.2, `position_z`=285.127, `orientation`=6.1069, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116429; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=213.18, `position_y`=-4422.87, `position_z`=247.135, `orientation`=1.1471, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116430; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=208.74, `position_y`=-4417.27, `position_z`=247.64, `orientation`=0.0722, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116431; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=219.42, `position_y`=-4413.21, `position_z`=247.173, `orientation`=5.0091, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116432; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=136.32, `position_y`=-4291.31, `position_z`=255.003, `orientation`=2.6919, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=1 WHERE `id`=24791 AND `guid`=116433; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1224.48, `position_y`=-5789.65, `position_z`=276.778, `orientation`=2.5128, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116434; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1211.23, `position_y`=-5789.51, `position_z`=277.216, `orientation`=0.5368, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116435; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=911.49, `position_y`=-4247.41, `position_z`=170.236, `orientation`=2.6354, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116436; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=920.57, `position_y`=-4254.98, `position_z`=169.951, `orientation`=2.4681, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116437; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1320.64, `position_y`=-5867.17, `position_z`=288.348, `orientation`=5.1944, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116438; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1321.51, `position_y`=-5873.66, `position_z`=288.857, `orientation`=1.3941, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116439; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=747.59, `position_y`=-4247.13, `position_z`=190.128, `orientation`=4.7029, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116440; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=756.17, `position_y`=-4247.37, `position_z`=188.348, `orientation`=3.8044, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116441; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1147.15, `position_y`=-4220.74, `position_z`=149.038, `orientation`=0.7659, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116442; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1248.87, `position_y`=-4409.28, `position_z`=158.358, `orientation`=4.7689, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116444; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1020.74, `position_y`=-4122.24, `position_z`=156.344, `orientation`=2.3022, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116445; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1010.38, `position_y`=-4114.37, `position_z`=156.555, `orientation`=5.8347, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116446; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1191.32, `position_y`=-4478.17, `position_z`=171.682, `orientation`=3.9077, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116447; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1243.24, `position_y`=-4287.04, `position_z`=147.219, `orientation`=0.6091, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116448; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1254.13, `position_y`=-4277.72, `position_z`=147.271, `orientation`=3.9609, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116449; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1344.68, `position_y`=-4586.3, `position_z`=184.101, `orientation`=3.0194, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116450; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1352.58, `position_y`=-4587.82, `position_z`=183.426, `orientation`=5.7421, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116451; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1400.54, `position_y`=-4680.75, `position_z`=185.049, `orientation`=2.0769, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116452; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1404.72, `position_y`=-4690.95, `position_z`=184.683, `orientation`=3.735, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116453; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=32.11, `position_y`=-4679.66, `position_z`=282.229, `orientation`=2.5168, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116454; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=30.05, `position_y`=-4671.72, `position_z`=282.267, `orientation`=3.5092, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116455; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=46.08, `position_y`=-4755.72, `position_z`=295.447, `orientation`=0.9729, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116456; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=213.25, `position_y`=-4639.7, `position_z`=246.07, `orientation`=3.9906, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116457; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=204.49, `position_y`=-4639.49, `position_z`=251.564, `orientation`=5.479, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116458; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1478.23, `position_y`=-4654.36, `position_z`=180.992, `orientation`=0.8727, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116459; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1488.18, `position_y`=-4645.95, `position_z`=181.015, `orientation`=3.7047, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116460; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=192.08, `position_y`=-4521.52, `position_z`=256.417, `orientation`=2.9237, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116461; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=182.1, `position_y`=-4513.57, `position_z`=256.914, `orientation`=5.2112, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116463; -- Shoveltusk Calf
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=1245.29, `position_y`=-3487.42, `position_z`=171.33, `orientation`=0.7336, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116464; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `position_x`=1245.03, `position_y`=-3479.41, `position_z`=169.183, `orientation`=5.768, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116465; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1255.04, `position_y`=-3486.82, `position_z`=170.961, `orientation`=2.3775, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116466; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=205.68, `position_y`=-4249.57, `position_z`=245.231, `orientation`=0.4374, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116467; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=217.33, `position_y`=-4241.86, `position_z`=245.95, `orientation`=3.8479, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116468; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=212.38, `position_y`=-4253.94, `position_z`=245.91, `orientation`=1.7003, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116469; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=408.79, `position_y`=-4086.94, `position_z`=264.841, `orientation`=4.1364, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116470; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=413.12, `position_y`=-4093.91, `position_z`=262.644, `orientation`=3.1518, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116471; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1512.41, `position_y`=-3711.46, `position_z`=148.033, `orientation`=5.3611, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116472; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1520.48, `position_y`=-3723.36, `position_z`=147.016, `orientation`=2.296, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116473; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=887.21, `position_y`=-3789.14, `position_z`=189.489, `orientation`=0.6399, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116474; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=876.98, `position_y`=-3778.96, `position_z`=192.842, `orientation`=5.5986, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116475; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1512.35, `position_y`=-3480.31, `position_z`=170.495, `orientation`=6.2657, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116476; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1512.97, `position_y`=-3486.46, `position_z`=169.19, `orientation`=1.0297, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116477; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=453.19, `position_y`=-4178.64, `position_z`=245.545, `orientation`=3.9657, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116478; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=453.74, `position_y`=-4188.59, `position_z`=243.295, `orientation`=2.273, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116479; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=445.93, `position_y`=-4187.21, `position_z`=243.763, `orientation`=5.4105, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116480; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1376.87, `position_y`=-3546.57, `position_z`=157.753, `orientation`=0.6283, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116481; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1378.88, `position_y`=-3539.26, `position_z`=160.18, `orientation`=2.7053, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116482; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1377.83, `position_y`=-3854.95, `position_z`=123.927, `orientation`=0.539, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116483; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1387.43, `position_y`=-3845.73, `position_z`=125.254, `orientation`=4.1151, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116484; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1310.65, `position_y`=-3611.62, `position_z`=145.266, `orientation`=5.6857, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116485; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1310.75, `position_y`=-3619.74, `position_z`=143.942, `orientation`=0.6047, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116486; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1323.14, `position_y`=-3611.2, `position_z`=143.603, `orientation`=3.7439, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116487; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1447.7, `position_y`=-3779.59, `position_z`=131.665, `orientation`=5.2687, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116488; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1453.89, `position_y`=-3786.77, `position_z`=131.602, `orientation`=2.9996, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116489; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1357.53, `position_y`=-3746.48, `position_z`=130.149, `orientation`=3.6269, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116490; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1354.49, `position_y`=-3756.9, `position_z`=131.017, `orientation`=1.9728, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116491; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1347.08, `position_y`=-3743.17, `position_z`=129.023, `orientation`=5.3002, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116492; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=612.79, `position_y`=-4419.52, `position_z`=205.32, `orientation`=0.751, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116493; -- Shoveltusk Calf
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=621.95, `position_y`=-4417.58, `position_z`=204.861, `orientation`=2.5307, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116494; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `position_x`=623.92, `position_y`=-4408.07, `position_z`=205.785, `orientation`=3.9927, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116495; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1410.56, `position_y`=-4053.79, `position_z`=123.29, `orientation`=0.7687, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116496; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1418.04, `position_y`=-4046.39, `position_z`=121.869, `orientation`=3.9746, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116497; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=489.36, `position_y`=-4445.12, `position_z`=206.045, `orientation`=3.7991, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116498; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=477.23, `position_y`=-4455.08, `position_z`=208.325, `orientation`=0.725, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116500; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=312.32, `position_y`=-4445.48, `position_z`=238.416, `orientation`=5.5725, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116501; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=322.36, `position_y`=-4454.04, `position_z`=238.069, `orientation`=0.0524, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116502; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1279.39, `position_y`=-3988.2, `position_z`=136.5, `orientation`=0.6209, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116503; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1288.87, `position_y`=-3976.37, `position_z`=136.074, `orientation`=4.2173, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116504; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1246.25, `position_y`=-3686.72, `position_z`=144.769, `orientation`=1.1868, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116505; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1256.61, `position_y`=-3686.99, `position_z`=143.179, `orientation`=2.6559, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116506; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=211.25, `position_y`=-4843.84, `position_z`=271.535, `orientation`=5.3509, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116507; -- Shoveltusk Calf
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=210.12, `position_y`=-4854.74, `position_z`=274.349, `orientation`=0.607, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116508; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `position_x`=219.79, `position_y`=-4854.89, `position_z`=272.736, `orientation`=6.1502, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116509; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=950.45, `position_y`=-4040.38, `position_z`=169.265, `orientation`=4.6684, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116510; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=954.82, `position_y`=-4054.82, `position_z`=168.567, `orientation`=2.3823, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116511; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=746.42, `position_y`=-3945.27, `position_z`=221.804, `orientation`=5.5924, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116512; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=753.84, `position_y`=-3944.3, `position_z`=219.665, `orientation`=1.6988, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116513; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=288.84, `position_y`=-4581, `position_z`=237.705, `orientation`=3.4407, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116514; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=278.47, `position_y`=-4586.2, `position_z`=237.363, `orientation`=0.6283, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116515; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=476.5, `position_y`=-5721.2, `position_z`=295.695, `orientation`=0.6999, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116516; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=548.02, `position_y`=-4714.3, `position_z`=205.397, `orientation`=5.6025, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116517; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=547.66, `position_y`=-4722.32, `position_z`=207.428, `orientation`=0, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116518; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=554, `position_y`=-4722.25, `position_z`=208.159, `orientation`=0.4363, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116519; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=78.95, `position_y`=-5454.85, `position_z`=387.252, `orientation`=0.7041, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116520; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=84.44, `position_y`=-5447.2, `position_z`=383.178, `orientation`=3.4907, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116521; -- Shoveltusk Calf
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=83.61, `position_y`=-5450.89, `position_z`=384.397, `orientation`=0.4491, `wander_distance`=60, `MovementType`=1, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116522; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=155.14, `position_y`=-5556, `position_z`=378.095, `orientation`=2.4236, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116523; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `position_x`=144.74, `position_y`=-5556, `position_z`=379.81, `orientation`=0.6804, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116524; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=153.83, `position_y`=-5545.97, `position_z`=378.174, `orientation`=4.1342, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116525; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1413.25, `position_y`=-4478.9, `position_z`=159.183, `orientation`=5.1426, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116526; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1419.81, `position_y`=-4480.61, `position_z`=159.94, `orientation`=0.9774, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116527; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1418.7, `position_y`=-4488.84, `position_z`=161.275, `orientation`=4.3982, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116528; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1378.34, `position_y`=-4411.19, `position_z`=151.515, `orientation`=2.0629, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116529; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1376.67, `position_y`=-4422.8, `position_z`=152.719, `orientation`=0.9033, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116530; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=317.19, `position_y`=-5547.26, `position_z`=310.892, `orientation`=3.9095, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116531; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=309.76, `position_y`=-5554.31, `position_z`=314.4, `orientation`=0.6615, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116532; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=386.82, `position_y`=-5613.66, `position_z`=294.721, `orientation`=3.3582, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116533; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=378.3, `position_y`=-5612.94, `position_z`=295.437, `orientation`=4.1331, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116534; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=451.75, `position_y`=-5745.07, `position_z`=302.764, `orientation`=5.1138, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116535; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=453.34, `position_y`=-5753.98, `position_z`=303.535, `orientation`=0.6458, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116536; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=485.82, `position_y`=-5845.75, `position_z`=305.864, `orientation`=2.6005, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116537; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=487.94, `position_y`=-5854.05, `position_z`=306.365, `orientation`=5.1836, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116538; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=645.02, `position_y`=-6022.83, `position_z`=302.9, `orientation`=0.9688, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116539; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=723.32, `position_y`=-5910.33, `position_z`=287.814, `orientation`=3.9774, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116540; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=712.74, `position_y`=-5923.32, `position_z`=287.849, `orientation`=0.9315, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116541; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=555.75, `position_y`=-6011.56, `position_z`=312.134, `orientation`=3.8442, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116542; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=546.76, `position_y`=-6024.78, `position_z`=313.533, `orientation`=1.243, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116543; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=544.6, `position_y`=-6011.76, `position_z`=310.901, `orientation`=5.4678, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116544; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=874.92, `position_y`=-5873.7, `position_z`=277.385, `orientation`=5.3456, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116545; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=875.45, `position_y`=-5890.66, `position_z`=281.251, `orientation`=0.805, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116546; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=975.17, `position_y`=-5878.27, `position_z`=277.6, `orientation`=5.6997, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116547; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=979.31, `position_y`=-5887.08, `position_z`=278.017, `orientation`=6.1252, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116548; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=984.22, `position_y`=-5877.82, `position_z`=278.23, `orientation`=0.1396, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116549; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1094.2, `position_y`=-6053.6, `position_z`=270.706, `orientation`=5.777, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116550; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1087.25, `position_y`=-6045.3, `position_z`=271.304, `orientation`=2.5831, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116551; -- Shoveltusk Calf
UPDATE `creature` SET `id`=23690, `curhealth`=6986, `position_x`=1086.04, `position_y`=-6052.21, `position_z`=270.687, `orientation`=5.5152, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116552; -- Shoveltusk (was Shoveltusk Calf)
UPDATE `creature` SET `position_x`=1111.87, `position_y`=-5947.58, `position_z`=274.568, `orientation`=5.5254, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116553; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1121.92, `position_y`=-5956.32, `position_z`=274.76, `orientation`=2.4689, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116554; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1407.66, `position_y`=-5991.7, `position_z`=281.379, `orientation`=0.6899, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116555; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1419.45, `position_y`=-5977.44, `position_z`=281.055, `orientation`=4.2549, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116556; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1410.35, `position_y`=-5811.69, `position_z`=274.459, `orientation`=5.5641, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116557; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1422.6, `position_y`=-5824.72, `position_z`=278.818, `orientation`=2.2478, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116558; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1305.84, `position_y`=-6192.03, `position_z`=265.073, `orientation`=0.9753, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116559; -- Shoveltusk Calf
UPDATE `creature` SET `position_x`=1318.28, `position_y`=-6176.45, `position_z`=267.267, `orientation`=3.8938, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=24791 AND `guid`=116560; -- Shoveltusk Calf

-- Missing spawns
DELETE FROM `creature` WHERE `id`=23690 AND `guid` IN (165111, 165112, 165120, 165121, 165122, 165123, 165131, 165132, 165133, 165146, 165147, 165151, 165152, 165154, 165155, 165159, 165160, 165166, 165167, 165171, 165172, 165174, 165175, 165176, 165181, 165185, 165186, 165187, 165188, 165191, 165192, 165195, 165196, 165197, 165202, 165204, 165207, 165212, 165215, 165217, 165219, 165222, 165227, 165234, 165235, 165236, 165240, 165242, 165251, 165252, 165254, 165256, 165258, 165260, 165264, 165265, 165267, 165270, 165271, 165274, 165276, 165278, 165279, 165281, 165282, 165284);
DELETE FROM `creature` WHERE `id`=24791 AND `guid` IN (165110, 165113, 165114, 165119, 165124, 165125, 165126, 165128, 165130, 165134, 165135, 165137, 165138, 165139, 165141, 165143, 165145, 165148, 165149, 165150, 165156, 165158, 165168, 165169, 165177, 165178, 165179, 165182, 165183, 165184, 165193, 165194, 165198, 165199, 165203, 165206, 165209, 165210, 165211, 165213, 165221, 165223, 165226, 165228, 165229, 165231, 165232, 165233, 165237, 165241, 165245, 165247, 165248, 165249, 165253, 165255, 165259, 165261, 165263, 165269, 165272, 165275, 165277, 165280, 165285);
DELETE FROM `creature` WHERE `id`=23691 AND `guid` IN (165115, 165116, 165117, 165118, 165127, 165129, 165136, 165140, 165142, 165144, 165153, 165157, 165161, 165162, 165163, 165164, 165165, 165170, 165173, 165180, 165189, 165190, 165200, 165201, 165205, 165208, 165214, 165216, 165218, 165220, 165224, 165225, 165230, 165238, 165239, 165243, 165244, 165246, 165250, 165257, 165262, 165266, 165268, 165273, 165283);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(165110, 24791, 571, 0, 0, 1, 1, 0, 111.18, -4336.56, 258.973, 5.6898, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165111, 23690, 571, 0, 0, 1, 1, 0, 111.2, -4328.69, 257.846, 5.3891, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165112, 23690, 571, 0, 0, 1, 1, 0, 114.94, -4333.35, 258.884, 2.593, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165113, 24791, 571, 0, 0, 1, 1, 0, 118.61, -4337.98, 259.59, 2.8449, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165114, 24791, 571, 0, 0, 1, 1, 0, 120.77, -4330.3, 258.571, 3.6234, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165115, 23691, 571, 0, 0, 1, 1, 0, 229.65, -5601.4, 339.703, 5.7992, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165116, 23691, 571, 0, 0, 1, 1, 0, 247.51, -5451.26, 329.55, 5.6131, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165117, 23691, 571, 0, 0, 1, 1, 0, 281.7, -5547.17, 323.464, 2.0741, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165118, 23691, 571, 0, 0, 1, 1, 0, 284.74, -4449.08, 242.392, 4.0124, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165119, 24791, 571, 0, 0, 1, 1, 0, 312.82, -4356, 239.984, 0.7533, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165120, 23690, 571, 0, 0, 1, 1, 0, 313.89, -4347.25, 239.937, 0.0524, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165121, 23690, 571, 0, 0, 1, 1, 0, 314.76, -5550.42, 311.809, 2.1985, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165122, 23690, 571, 0, 0, 1, 1, 0, 317.8, -4351.33, 238.801, 1.7959, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165123, 23690, 571, 0, 0, 1, 1, 0, 320.31, -4354.9, 238.468, 0.7505, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165124, 24791, 571, 0, 0, 1, 1, 0, 321.75, -4347.7, 238.581, 5.2883, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165125, 24791, 571, 0, 0, 1, 1, 0, 352.49, -4723.09, 226.156, 3.2289, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165126, 24791, 571, 0, 0, 1, 1, 0, 355.17, -4714.53, 223.095, 3.8884, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165127, 23691, 571, 0, 0, 1, 1, 0, 380.52, -4414.89, 227.257, 3.0849, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165128, 24791, 571, 0, 0, 1, 1, 0, 386.34, -4812.63, 228.223, 4.0719, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165129, 23691, 571, 0, 0, 1, 1, 0, 390.19, -5946.58, 314.23, 0.9128, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165130, 24791, 571, 0, 0, 1, 1, 0, 410.94, -4322.5, 228.749, 0.7803, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165131, 23690, 571, 0, 0, 1, 1, 0, 412, -4310.6, 232.989, 5.4285, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165132, 23690, 571, 0, 0, 1, 1, 0, 417.07, -4316.42, 230.089, 5.3582, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165133, 23690, 571, 0, 0, 1, 1, 0, 418.07, -4088.09, 263.466, 3.6656, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165134, 24791, 571, 0, 0, 1, 1, 0, 421.57, -4323.28, 228.715, 2.1522, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165135, 24791, 571, 0, 0, 1, 1, 0, 423.52, -4310.86, 230.929, 3.8518, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165136, 23691, 571, 0, 0, 1, 1, 0, 449.71, -4282.23, 232.938, 4.7491, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165137, 24791, 571, 0, 0, 1, 1, 0, 458.38, -5747.79, 304.002, 3.344, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165138, 24791, 571, 0, 0, 1, 1, 0, 478.34, -5855.5, 305.331, 0.7313, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165139, 24791, 571, 0, 0, 1, 1, 0, 487.24, -5719.77, 295.655, 2.5129, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165140, 23691, 571, 0, 0, 1, 1, 0, 516.81, -4315.77, 212.748, 6.1045, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165141, 24791, 571, 0, 0, 1, 1, 0, 546.27, -4150.02, 231.219, 0.4855, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165142, 23691, 571, 0, 0, 1, 1, 0, 547.81, -5948.48, 308.711, 2.1754, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165143, 24791, 571, 0, 0, 1, 1, 0, 547.91, -4144.31, 231.601, 5.495, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165144, 23691, 571, 0, 0, 1, 1, 0, 550.39, -4246.64, 223.021, 0.7051, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165145, 24791, 571, 0, 0, 1, 1, 0, 554.21, -4152.87, 231.265, 5.1313, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165146, 23690, 571, 0, 0, 1, 1, 0, 554.64, -4144.73, 231.747, 2.8449, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165147, 23690, 571, 0, 0, 1, 1, 0, 576.12, -5877.62, 293.656, 5.5791, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165148, 24791, 571, 0, 0, 1, 1, 0, 577.88, -4286.02, 210.546, 0.463, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165149, 24791, 571, 0, 0, 1, 1, 0, 577.97, -5890.95, 295.091, 0.9688, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165150, 24791, 571, 0, 0, 1, 1, 0, 578.71, -4277.38, 213.53, 5.4, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165151, 23690, 571, 0, 0, 1, 1, 0, 583.08, -5883.53, 293.348, 2.5665, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165152, 23690, 571, 0, 0, 1, 1, 0, 583.51, -4283.21, 211.408, 5.9167, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165153, 23691, 571, 0, 0, 1, 1, 0, 587.68, -5684.8, 283.841, 4.907, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165154, 23690, 571, 0, 0, 1, 1, 0, 587.88, -5891.4, 294.539, 2.118, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165155, 23690, 571, 0, 0, 1, 1, 0, 587.99, -4276.68, 213.467, 4.1109, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165156, 24791, 571, 0, 0, 1, 1, 0, 589.03, -4288.31, 210.004, 2.395, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165157, 23691, 571, 0, 0, 1, 1, 0, 589.7, -4318.54, 208.549, 2.699, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165158, 24791, 571, 0, 0, 1, 1, 0, 589.78, -5877.56, 292.589, 3.8698, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165159, 23690, 571, 0, 0, 1, 1, 0, 608.98, -4687.31, 202.65, 0.3403, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165160, 23690, 571, 0, 0, 1, 1, 0, 615.4, -4685.04, 202.302, 4.7006, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165161, 23691, 571, 0, 0, 1, 1, 0, 617.03, -4115.21, 221.697, 0.6604, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165162, 23691, 571, 0, 0, 1, 1, 0, 617.58, -4216.7, 217.38, 5.4736, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165163, 23691, 571, 0, 0, 1, 1, 0, 649.89, -4282.43, 202.029, 2.7583, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165164, 23691, 571, 0, 0, 1, 1, 0, 651.58, -4112.7, 220.08, 5.4384, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165165, 23691, 571, 0, 0, 1, 1, 0, 653.35, -4051.41, 226.317, 2.5935, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165166, 23690, 571, 0, 0, 1, 1, 0, 653.63, -6022.86, 302.761, 2.2229, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165167, 23690, 571, 0, 0, 1, 1, 0, 678.08, -4147.34, 207.57, 5.7136, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165168, 24791, 571, 0, 0, 1, 1, 0, 678.41, -4155.4, 207.066, 0.919, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165169, 24791, 571, 0, 0, 1, 1, 0, 679.77, -4052.98, 217.66, 4.1888, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165170, 23691, 571, 0, 0, 1, 1, 0, 681.03, -4179.98, 205.799, 2.4201, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165171, 23690, 571, 0, 0, 1, 1, 0, 681.11, -4045.91, 218.44, 1.7802, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165172, 23690, 571, 0, 0, 1, 1, 0, 682.44, -4150.13, 206.978, 0.1249, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165173, 23691, 571, 0, 0, 1, 1, 0, 683.09, -4683.85, 198.838, 1.7907, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165174, 23690, 571, 0, 0, 1, 1, 0, 683.35, -4050.2, 216.491, 3.6357, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165175, 23690, 571, 0, 0, 1, 1, 0, 686.18, -4054.53, 215.048, 2.9322, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165176, 23690, 571, 0, 0, 1, 1, 0, 686.74, -4156.6, 205.544, 2.1584, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165177, 24791, 571, 0, 0, 1, 1, 0, 686.93, -4046.6, 216.04, 0.6981, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165178, 24791, 571, 0, 0, 1, 1, 0, 687.78, -4146.17, 206.531, 3.7802, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165179, 24791, 571, 0, 0, 1, 1, 0, 689.12, -4547.72, 199.475, 3.8527, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165180, 23691, 571, 0, 0, 1, 1, 0, 716.05, -5951.17, 292.749, 3.9664, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165181, 23690, 571, 0, 0, 1, 1, 0, 717.55, -4458.53, 194.86, 2.0747, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165182, 24791, 571, 0, 0, 1, 1, 0, 754.25, -3956.82, 217.36, 1.9648, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165183, 24791, 571, 0, 0, 1, 1, 0, 758.17, -4254.91, 188.781, 2.6086, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165184, 24791, 571, 0, 0, 1, 1, 0, 780.3, -5654.32, 231.565, 0.9589, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165185, 23690, 571, 0, 0, 1, 1, 0, 780.49, -5646.22, 230.387, 4.5929, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165186, 23690, 571, 0, 0, 1, 1, 0, 782.4, -5651.01, 231.831, 3.6586, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165187, 23690, 571, 0, 0, 1, 1, 0, 787.99, -5655.81, 234.165, 2.1683, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165188, 23690, 571, 0, 0, 1, 1, 0, 820.74, -5780.78, 260.765, 0.9293, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165189, 23691, 571, 0, 0, 1, 1, 0, 851.12, -4182.8, 174.069, 4.0545, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165190, 23691, 571, 0, 0, 1, 1, 0, 886.18, -3733.86, 191.595, 3.0932, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165191, 23690, 571, 0, 0, 1, 1, 0, 887.68, -3781.1, 189.854, 3.3336, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165192, 23690, 571, 0, 0, 1, 1, 0, 913.34, -4256.51, 171.346, 1.2007, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165193, 24791, 571, 0, 0, 1, 1, 0, 976.67, -5781.7, 243.473, 5.9299, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165194, 24791, 571, 0, 0, 1, 1, 0, 1043, -3519.25, 185.233, 0.3991, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165195, 23690, 571, 0, 0, 1, 1, 0, 1044.2, -3510.89, 186.06, 5.4204, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165196, 23690, 571, 0, 0, 1, 1, 0, 1049.14, -3516.66, 184.877, 5.6025, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165197, 23690, 571, 0, 0, 1, 1, 0, 1052, -3522.31, 184.117, 2.0388, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165198, 24791, 571, 0, 0, 1, 1, 0, 1053.85, -3511.54, 185.579, 3.9695, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165199, 24791, 571, 0, 0, 1, 1, 0, 1076.98, -5747.61, 232.463, 3.3344, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Calf
(165200, 23691, 571, 0, 0, 1, 1, 0, 1083.96, -3515.36, 181.423, 0.54, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165201, 23691, 571, 0, 0, 1, 1, 0, 1085.49, -4152.01, 153.974, 4.0357, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165202, 23690, 571, 0, 0, 1, 1, 0, 1110.68, -4118.51, 150.015, 0.54, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165203, 24791, 571, 0, 0, 1, 1, 0, 1111.85, -4113.25, 149.328, 3.6303, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165204, 23690, 571, 0, 0, 1, 1, 0, 1115.71, -4115.49, 148.952, 1.178, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165205, 23691, 571, 0, 0, 1, 1, 0, 1116.94, -3451.8, 183.062, 5.5324, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165206, 24791, 571, 0, 0, 1, 1, 0, 1120.06, -4119.61, 148.737, 2.383, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165207, 23690, 571, 0, 0, 1, 1, 0, 1144.02, -5720.28, 226.559, 6.1908, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk
(165208, 23691, 571, 0, 0, 1, 1, 0, 1149.63, -4450.88, 174.31, 1.5298, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165209, 24791, 571, 0, 0, 1, 1, 0, 1154.3, -5879.08, 271.812, 3.9158, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Calf
(165210, 24791, 571, 0, 0, 1, 1, 0, 1156.81, -4211.91, 146.541, 3.858, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165211, 24791, 571, 0, 0, 1, 1, 0, 1172.94, -3417.1, 182.777, 5.9088, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165212, 23690, 571, 0, 0, 1, 1, 0, 1176.12, -3424.26, 182.228, 0.4266, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165213, 24791, 571, 0, 0, 1, 1, 0, 1180.35, -4487.58, 175.035, 0.6506, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165214, 23691, 571, 0, 0, 1, 1, 0, 1182.54, -3481.07, 174.417, 2.3563, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165215, 23690, 571, 0, 0, 1, 1, 0, 1183.08, -3421.09, 182.493, 2.0668, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165216, 23691, 571, 0, 0, 1, 1, 0, 1183.4, -4508.74, 178.193, 0.5301, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165217, 23690, 571, 0, 0, 1, 1, 0, 1184.07, -4479.33, 171.642, 4.3808, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165218, 23691, 571, 0, 0, 1, 1, 0, 1184.49, -4198.28, 147.146, 1.8568, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165219, 23690, 571, 0, 0, 1, 1, 0, 1186.02, -4483.27, 172.928, 3.7942, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165220, 23691, 571, 0, 0, 1, 1, 0, 1186.73, -5982.34, 282.99, 1.102, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Stag
(165221, 24791, 571, 0, 0, 1, 1, 0, 1187.81, -3426.66, 182.735, 2.2749, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165222, 23690, 571, 0, 0, 1, 1, 0, 1189.2, -3416.16, 182.892, 3.8197, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165223, 24791, 571, 0, 0, 1, 1, 0, 1214.43, -5442.2, 186.14, 5.3989, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165224, 23691, 571, 0, 0, 1, 1, 0, 1215.31, -5516.39, 197.586, 5.334, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165225, 23691, 571, 0, 0, 1, 1, 0, 1217.46, -3416.89, 180.968, 5.0684, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165226, 24791, 571, 0, 0, 1, 1, 0, 1220.91, -5779.09, 276.916, 4.3259, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Calf
(165227, 23690, 571, 0, 0, 1, 1, 0, 1227.14, -5441.11, 186.675, 3.9742, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165228, 24791, 571, 0, 0, 1, 1, 0, 1242.16, -4421.41, 160.286, 0.5609, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165229, 24791, 571, 0, 0, 1, 1, 0, 1243.75, -3679.34, 146.979, 5.692, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165230, 23691, 571, 0, 0, 1, 1, 0, 1249.51, -4483.95, 164.763, 0.5056, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165231, 24791, 571, 0, 0, 1, 1, 0, 1250.1, -4423.56, 160.243, 1.6905, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165232, 24791, 571, 0, 0, 1, 1, 0, 1277.6, -4117.72, 142.013, 5.9887, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165233, 24791, 571, 0, 0, 1, 1, 0, 1279.91, -4127.03, 143.082, 1.0416, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165234, 23690, 571, 0, 0, 1, 1, 0, 1280.5, -3978.5, 136.105, 5.2865, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165235, 23690, 571, 0, 0, 1, 1, 0, 1284.18, -4119.72, 142.046, 4.8082, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165236, 23690, 571, 0, 0, 1, 1, 0, 1288.16, -4126.19, 142.166, 2.1221, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165237, 24791, 571, 0, 0, 1, 1, 0, 1288.35, -4114.79, 141.7, 4.0097, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165238, 23691, 571, 0, 0, 1, 1, 0, 1299.87, -4558.53, 182.029, 4.1867, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165239, 23691, 571, 0, 0, 1, 1, 0, 1313.58, -4081.45, 140.158, 2.4179, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165240, 23690, 571, 0, 0, 1, 1, 0, 1343.42, -4181.5, 141.015, 5.4596, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165241, 24791, 571, 0, 0, 1, 1, 0, 1344.83, -4190.01, 140.384, 0.7309, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165242, 23690, 571, 0, 0, 1, 1, 0, 1348.36, -4186.84, 139.557, 2.2351, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165243, 23691, 571, 0, 0, 1, 1, 0, 1350.39, -4149.11, 141.799, 0.7881, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165244, 23691, 571, 0, 0, 1, 1, 0, 1350.86, -3648.49, 134.417, 0.8218, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165245, 24791, 571, 0, 0, 1, 1, 0, 1351.7, -4190.61, 139.005, 2.2958, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165246, 23691, 571, 0, 0, 1, 1, 0, 1352.39, -3985.87, 128.296, 5.3836, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165247, 24791, 571, 0, 0, 1, 1, 0, 1354.2, -4185.82, 138.673, 0.0033, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165248, 24791, 571, 0, 0, 1, 1, 0, 1377.23, -3944.9, 127.006, 5.5778, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165249, 24791, 571, 0, 0, 1, 1, 0, 1377.99, -3955.64, 127.346, 0.8515, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165250, 23691, 571, 0, 0, 1, 1, 0, 1382.18, -4218.4, 134.036, 5.1154, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165251, 23690, 571, 0, 0, 1, 1, 0, 1383.05, -3949.85, 126.791, 4.5821, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165252, 23690, 571, 0, 0, 1, 1, 0, 1385.85, -3956.03, 127.099, 1.9965, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165253, 24791, 571, 0, 0, 1, 1, 0, 1387.3, -3942.52, 126.497, 4.1868, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165254, 23690, 571, 0, 0, 1, 1, 0, 1399.62, -4686.83, 185.19, 1.9199, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165255, 24791, 571, 0, 0, 1, 1, 0, 1412.91, -4321.32, 134.679, 0.8373, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165256, 23690, 571, 0, 0, 1, 1, 0, 1413.3, -4311.23, 133.347, 5.4301, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165257, 23691, 571, 0, 0, 1, 1, 0, 1416.69, -4283.07, 128.653, 3.0397, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165258, 23690, 571, 0, 0, 1, 1, 0, 1417.59, -4316.14, 132.37, 3.6595, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165259, 24791, 571, 0, 0, 1, 1, 0, 1420.52, -4311.34, 130.511, 5.9865, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165260, 23690, 571, 0, 0, 1, 1, 0, 1420.55, -4321.55, 131.492, 2.0713, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165261, 24791, 571, 0, 0, 1, 1, 0, 1443.84, -3787.5, 130.464, 0.6234, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165262, 23691, 571, 0, 0, 1, 1, 0, 1449.97, -4350.65, 126.199, 4.1336, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165263, 24791, 571, 0, 0, 1, 1, 0, 1475.68, -5953.25, 276.575, 0.2527, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Calf
(165264, 23690, 571, 0, 0, 1, 1, 0, 1477.31, -4644.5, 181.363, 5.4416, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165265, 23690, 571, 0, 0, 1, 1, 0, 1477.59, -5944.25, 278.073, 5.4698, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk
(165266, 23691, 571, 0, 0, 1, 1, 0, 1481.5, -5917.15, 281.644, 5.7883, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Stag
(165267, 23690, 571, 0, 0, 1, 1, 0, 1484.04, -5951.09, 275.868, 3.7122, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk
(165268, 23691, 571, 0, 0, 1, 1, 0, 1485.68, -3916.43, 131.051, 0.5857, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165269, 24791, 571, 0, 0, 1, 1, 0, 1488.54, -5943.41, 275.848, 4.1828, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Calf
(165270, 23690, 571, 0, 0, 1, 1, 0, 1492.1, -5950.41, 274.363, 3.226, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk
(165271, 23690, 571, 0, 0, 1, 1, 0, 1510.76, -5876.4, 277.116, 5.3651, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk
(165272, 24791, 571, 0, 0, 1, 1, 0, 1512.26, -5889.55, 278.07, 0.8869, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Calf
(165273, 23691, 571, 0, 0, 1, 1, 0, 1516.23, -3816.51, 134.767, 0.7663, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165274, 23690, 571, 0, 0, 1, 1, 0, 1516.67, -5884.13, 276.96, 3.9022, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk
(165275, 24791, 571, 0, 0, 1, 1, 0, 1520.59, -3477.98, 170.18, 1.9024, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165276, 23690, 571, 0, 0, 1, 1, 0, 1520.96, -5888.58, 276.568, 2.3369, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk
(165277, 24791, 571, 0, 0, 1, 1, 0, 1520.99, -5875.69, 274.696, 4.24, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Calf
(165278, 23690, 571, 0, 0, 1, 1, 0, 1521.8, -3713.1, 148.185, 3.7917, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165279, 23690, 571, 0, 0, 1, 1, 0, 1523.82, -3487.13, 168.799, 2.5584, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165280, 24791, 571, 0, 0, 1, 1, 0, 1540.22, -3855.33, 136.177, 0.6495, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Calf
(165281, 23690, 571, 0, 0, 1, 1, 0, 1546.17, -3850.81, 136.086, 4.0342, 300, 60, 0, 6986, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165282, 23690, 571, 0, 0, 1, 1, 0, 1546.64, -3844.89, 135.516, 3.8372, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165283, 23691, 571, 0, 0, 1, 1, 0, 1547.42, -3883.68, 134.724, 4.3494, 300, 50, 0, 7984, 0, 1, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk Stag
(165284, 23690, 571, 0, 0, 1, 1, 0, 1551.5, -3856.14, 136.142, 2.3555, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL), -- Shoveltusk
(165285, 24791, 571, 0, 0, 1, 1, 0, 1551.51, -3851.34, 135.868, 3.424, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 66044, 2, NULL); -- Shoveltusk Calf

-- Herd formations: leader first, members trail at the distance and angle sniffed for their slot
DELETE FROM `creature_formations` WHERE `memberGUID` IN (108204, 108205, 108209, 108210, 108212, 108213, 108214, 108215, 108216, 108217, 108218, 108219, 108220, 108221, 108222, 108223, 108224, 108225, 108226, 108227, 108228, 108229, 108231, 108232, 108233, 108234, 108235, 108236, 108237, 108238, 108239, 108240, 108241, 108242, 108243, 108244, 108245, 108246, 108247, 108248, 108249, 108250, 108251, 108252, 108253, 108254, 108255, 108256, 108257, 108259, 108260, 108261, 108262, 108263, 108264, 108265, 108266, 108267, 108268, 108269, 108270, 108271, 108272, 108273, 108274, 108275, 108276, 108277, 108278, 108279, 108280, 108281, 108283, 108284, 108285, 108288, 108289, 108290, 108291, 108292, 108293, 108294, 108295, 108296, 108297, 108298, 108300, 108301, 108302, 108303, 108304, 108305, 108306, 108307, 108308, 108309, 108310, 108313, 108314, 108319, 108320, 108321, 108322, 108323, 108324, 108325, 108326, 108327, 108331, 108332, 108333, 108334, 108335, 108336, 108337, 108339, 108340, 108342, 108343, 108345, 108346, 108347, 108348, 108349, 108350, 108351, 108352, 108353, 108354, 108355, 108356, 108357, 108358, 108359, 108360, 108361, 108362, 108363, 108364, 108365, 108366, 108368, 108369, 108370, 108371, 108372, 108373, 108374, 108375, 108376, 108378, 108379, 108381, 108382, 108383, 108384, 108385, 108386, 108387, 108388, 108389, 108390, 108391, 108392, 108393, 108394, 108395, 108397, 108399, 108400, 108401, 108402, 108403, 108405, 108406, 108407, 108408, 108409, 108410, 108411, 108412, 108413, 108414, 108415, 108416, 108417, 108418, 108419, 108420, 108421, 108422, 108423, 108424, 108425, 108426, 108427, 108428, 108429, 108430, 108431, 108432, 108433, 108435, 108436, 108437, 108438, 108439, 108441, 108442, 108443, 108444, 108445, 108446, 108447, 108448, 108449, 108450, 108451, 108452, 108453, 108454, 108455, 108456, 108457, 108458, 108459, 108460, 108461, 108462, 108464, 108465, 108466, 108467, 108468, 108469, 108470, 108471, 108472, 108473, 108474, 108475, 108476, 108477, 108480, 108481, 108482, 108483, 108484, 108485, 116286, 116299, 116300, 116301, 116302, 116303, 116305, 116306, 116308, 116309, 116310, 116311, 116312, 116313, 116314, 116315, 116316, 116317, 116318, 116319, 116320, 116321, 116322, 116323, 116324, 116325, 116326, 116327, 116328, 116329, 116330, 116332, 116333, 116334, 116335, 116336, 116337, 116338, 116339, 116340, 116341, 116344, 116345, 116347, 116348, 116349, 116351, 116352, 116353, 116354, 116356, 116357, 116358, 116359, 116360, 116361, 116362, 116363, 116364, 116372, 116373, 116374, 116375, 116376, 116377, 116378, 116379, 116380, 116381, 116382, 116383, 116384, 116385, 116387, 116388, 116389, 116390, 116391, 116393, 116395, 116396, 116397, 116398, 116399, 116400, 116401, 116402, 116403, 116404, 116405, 116406, 116407, 116408, 116409, 116410, 116411, 116413, 116414, 116415, 116416, 116417, 116418, 116419, 116420, 116421, 116422, 116423, 116424, 116425, 116426, 116427, 116428, 116429, 116430, 116431, 116432, 116433, 116434, 116435, 116436, 116437, 116438, 116439, 116440, 116441, 116442, 116444, 116445, 116446, 116447, 116448, 116449, 116450, 116451, 116452, 116453, 116454, 116455, 116456, 116457, 116458, 116459, 116460, 116461, 116463, 116464, 116465, 116466, 116467, 116468, 116469, 116470, 116471, 116472, 116473, 116474, 116475, 116476, 116477, 116478, 116479, 116480, 116481, 116482, 116483, 116484, 116485, 116486, 116487, 116488, 116489, 116490, 116491, 116492, 116493, 116494, 116495, 116496, 116497, 116498, 116500, 116501, 116502, 116503, 116504, 116505, 116506, 116507, 116508, 116509, 116510, 116511, 116512, 116513, 116514, 116515, 116516, 116517, 116518, 116519, 116520, 116521, 116522, 116523, 116524, 116525, 116526, 116527, 116528, 116529, 116530, 116531, 116532, 116533, 116534, 116535, 116536, 116537, 116538, 116539, 116540, 116541, 116542, 116543, 116544, 116545, 116546, 116547, 116548, 116549, 116550, 116551, 116552, 116553, 116554, 116555, 116556, 116557, 116558, 116559, 116560, 165110, 165111, 165112, 165113, 165114, 165119, 165120, 165121, 165122, 165123, 165124, 165125, 165126, 165128, 165130, 165131, 165132, 165133, 165134, 165135, 165137, 165138, 165139, 165141, 165143, 165145, 165146, 165147, 165148, 165149, 165150, 165151, 165152, 165154, 165155, 165156, 165158, 165159, 165160, 165166, 165167, 165168, 165169, 165171, 165172, 165174, 165175, 165176, 165177, 165178, 165179, 165181, 165182, 165183, 165184, 165185, 165186, 165187, 165188, 165191, 165192, 165193, 165194, 165195, 165196, 165197, 165198, 165199, 165202, 165203, 165204, 165206, 165207, 165209, 165210, 165211, 165212, 165213, 165215, 165217, 165219, 165221, 165222, 165223, 165226, 165227, 165228, 165229, 165231, 165232, 165233, 165234, 165235, 165236, 165237, 165240, 165241, 165242, 165245, 165247, 165248, 165249, 165251, 165252, 165253, 165254, 165255, 165256, 165258, 165259, 165260, 165261, 165263, 165264, 165265, 165267, 165269, 165270, 165271, 165272, 165274, 165275, 165276, 165277, 165278, 165279, 165280, 165281, 165282, 165284, 165285);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`, `point_1`, `point_2`) VALUES
(108204, 108204, 0, 0, 515, 0, 0),
(108204, 108205, 15, 183, 515, 0, 0),
(108204, 108217, 12, 191, 515, 0, 0),
(108204, 116286, 7, 200, 515, 0, 0),
(108204, 116309, 12, 167, 515, 0, 0),
(108212, 108212, 0, 0, 515, 0, 0),
(108212, 108213, 11, 195, 515, 0, 0),
(108212, 116299, 8, 136, 515, 0, 0),
(108212, 116300, 11, 113, 515, 0, 0),
(108212, 165193, 11, 165, 515, 0, 0),
(108214, 108214, 0, 0, 515, 0, 0),
(108214, 108250, 13, 174, 515, 0, 0),
(108214, 108251, 8, 151, 515, 0, 0),
(108214, 116333, 12, 178, 515, 0, 0),
(108214, 116334, 11, 165, 515, 0, 0),
(108215, 108215, 0, 0, 515, 0, 0),
(108215, 108216, 11, 184, 515, 0, 0),
(108215, 116305, 11, 165, 515, 0, 0),
(108215, 116306, 11, 203, 515, 0, 0),
(108215, 165207, 11, 195, 515, 0, 0),
(108219, 108219, 0, 0, 515, 0, 0),
(108219, 108218, 11, 150, 515, 0, 0),
(108219, 108220, 11, 210, 515, 0, 0),
(108219, 116310, 11, 165, 515, 0, 0),
(108219, 116311, 11, 195, 515, 0, 0),
(108223, 108223, 0, 0, 515, 0, 0),
(108223, 108221, 10, 207, 515, 0, 0),
(108223, 108222, 7, 243, 515, 0, 0),
(108223, 116312, 12, 208, 515, 0, 0),
(108223, 116313, 11, 165, 515, 0, 0),
(108224, 108224, 0, 0, 515, 0, 0),
(108224, 108225, 18, 193, 515, 0, 0),
(108224, 116314, 18, 171, 515, 0, 0),
(108224, 116315, 11, 195, 515, 0, 0),
(108226, 108226, 0, 0, 515, 0, 0),
(108226, 108227, 11, 150, 515, 0, 0),
(108226, 108228, 11, 165, 515, 0, 0),
(108226, 116316, 11, 210, 515, 0, 0),
(108226, 116317, 11, 195, 515, 0, 0),
(108229, 108229, 0, 0, 515, 0, 0),
(108229, 108209, 11, 150, 515, 0, 0),
(108229, 108210, 8, 167, 515, 0, 0),
(108229, 116318, 11, 165, 515, 0, 0),
(108229, 116319, 11, 195, 515, 0, 0),
(108233, 108233, 0, 0, 515, 0, 0),
(108233, 108231, 11, 165, 515, 0, 0),
(108233, 108232, 8, 162, 515, 0, 0),
(108233, 116320, 12, 176, 515, 0, 0),
(108233, 116321, 9, 159, 515, 0, 0),
(108234, 108234, 0, 0, 515, 0, 0),
(108234, 108235, 11, 165, 515, 0, 0),
(108234, 116322, 11, 210, 515, 0, 0),
(108234, 116323, 11, 195, 515, 0, 0),
(108234, 165199, 11, 150, 515, 0, 0),
(108237, 108237, 0, 0, 515, 0, 0),
(108237, 108236, 10, 70, 515, 0, 0),
(108237, 116324, 7, 88, 515, 0, 0),
(108237, 116325, 9, 165, 515, 0, 0),
(108237, 165209, 11, 166, 515, 0, 0),
(108239, 108239, 0, 0, 515, 0, 0),
(108239, 108238, 9, 206, 515, 0, 0),
(108239, 116302, 12, 162, 515, 0, 0),
(108239, 116378, 11, 165, 515, 0, 0),
(108242, 108242, 0, 0, 515, 0, 0),
(108242, 108240, 2, 41, 515, 0, 0),
(108242, 108241, 3, 352, 515, 0, 0),
(108242, 116326, 7, 110, 515, 0, 0),
(108242, 116327, 10, 151, 515, 0, 0),
(108243, 108243, 0, 0, 515, 0, 0),
(108243, 108244, 11, 165, 515, 0, 0),
(108243, 108245, 14, 196, 515, 0, 0),
(108243, 116328, 11, 195, 515, 0, 0),
(108243, 116329, 9, 182, 515, 0, 0),
(108246, 108246, 0, 0, 515, 0, 0),
(108246, 108247, 11, 165, 515, 0, 0),
(108246, 116330, 11, 195, 515, 0, 0),
(108246, 116332, 11, 150, 515, 0, 0),
(108248, 108248, 0, 0, 515, 0, 0),
(108248, 108249, 11, 165, 515, 0, 0),
(108248, 116301, 11, 150, 515, 0, 0),
(108248, 116308, 11, 195, 515, 0, 0),
(108252, 108252, 0, 0, 515, 0, 0),
(108252, 108253, 11, 195, 515, 0, 0),
(108252, 116335, 11, 165, 515, 0, 0),
(108252, 116336, 7, 180, 515, 0, 0),
(108252, 116337, 11, 170, 515, 0, 0),
(108256, 108256, 0, 0, 515, 0, 0),
(108256, 108257, 11, 195, 515, 0, 0),
(108256, 116340, 11, 165, 515, 0, 0),
(108256, 116341, 11, 150, 515, 0, 0),
(108260, 108260, 0, 0, 515, 0, 0),
(108260, 108259, 9, 190, 515, 0, 0),
(108260, 116344, 12, 146, 515, 0, 0),
(108260, 165223, 14, 218, 515, 0, 0),
(108260, 165227, 19, 184, 515, 0, 0),
(108262, 108262, 0, 0, 515, 0, 0),
(108262, 108263, 12, 183, 515, 0, 0),
(108262, 116348, 11, 165, 515, 0, 0),
(108262, 116349, 9, 165, 515, 0, 0),
(108265, 108265, 0, 0, 515, 0, 0),
(108265, 108264, 11, 165, 515, 0, 0),
(108265, 108277, 12, 199, 515, 0, 0),
(108265, 116351, 10, 193, 515, 0, 0),
(108265, 116352, 10, 189, 515, 0, 0),
(108266, 108266, 0, 0, 515, 0, 0),
(108266, 108267, 11, 150, 515, 0, 0),
(108266, 108268, 9, 213, 515, 0, 0),
(108266, 116353, 11, 165, 515, 0, 0),
(108266, 116354, 11, 195, 515, 0, 0),
(108269, 108269, 0, 0, 515, 0, 0),
(108269, 108270, 15, 170, 515, 0, 0),
(108269, 116356, 13, 183, 515, 0, 0),
(108269, 116357, 11, 181, 515, 0, 0),
(108269, 116358, 11, 165, 515, 0, 0),
(108271, 108271, 0, 0, 515, 0, 0),
(108271, 108272, 11, 195, 515, 0, 0),
(108271, 116359, 11, 165, 515, 0, 0),
(108271, 116360, 11, 178, 515, 0, 0),
(108273, 108273, 0, 0, 515, 0, 0),
(108273, 108274, 9, 150, 515, 0, 0),
(108273, 116361, 11, 152, 515, 0, 0),
(108273, 116362, 11, 165, 515, 0, 0),
(108276, 108276, 0, 0, 515, 0, 0),
(108276, 108275, 9, 174, 515, 0, 0),
(108276, 116363, 11, 208, 515, 0, 0),
(108276, 116364, 7, 193, 515, 0, 0),
(108279, 108279, 0, 0, 515, 0, 0),
(108279, 108278, 11, 176, 515, 0, 0),
(108279, 108280, 13, 192, 515, 0, 0),
(108279, 116373, 11, 195, 515, 0, 0),
(108279, 116374, 11, 165, 515, 0, 0),
(108281, 108281, 0, 0, 515, 0, 0),
(108281, 108254, 11, 195, 515, 0, 0),
(108281, 108255, 11, 165, 515, 0, 0),
(108281, 116338, 12, 198, 515, 0, 0),
(108281, 116382, 11, 175, 515, 0, 0),
(108285, 108285, 0, 0, 515, 0, 0),
(108285, 108283, 11, 165, 515, 0, 0),
(108285, 108284, 10, 201, 515, 0, 0),
(108285, 116376, 13, 179, 515, 0, 0),
(108285, 116377, 9, 191, 515, 0, 0),
(108289, 108289, 0, 0, 515, 0, 0),
(108289, 108288, 11, 195, 515, 0, 0),
(108289, 116383, 11, 165, 515, 0, 0),
(108289, 116384, 11, 150, 515, 0, 0),
(108291, 108291, 0, 0, 515, 0, 0),
(108291, 108290, 11, 191, 515, 0, 0),
(108291, 116385, 11, 165, 515, 0, 0),
(108291, 116387, 11, 195, 515, 0, 0),
(108292, 108292, 0, 0, 515, 0, 0),
(108292, 108293, 12, 197, 515, 0, 0),
(108292, 116388, 11, 165, 515, 0, 0),
(108292, 116389, 15, 199, 515, 0, 0),
(108292, 116390, 8, 210, 515, 0, 0),
(108294, 108294, 0, 0, 515, 0, 0),
(108294, 108295, 10, 188, 515, 0, 0),
(108294, 116391, 7, 150, 515, 0, 0),
(108294, 165125, 11, 195, 515, 0, 0),
(108294, 165126, 11, 165, 515, 0, 0),
(108297, 108297, 0, 0, 515, 0, 0),
(108297, 108296, 12, 171, 515, 0, 0),
(108297, 108298, 9, 213, 515, 0, 0),
(108297, 116393, 8, 176, 515, 0, 0),
(108297, 165128, 17, 203, 515, 0, 0),
(108301, 108301, 0, 0, 515, 0, 0),
(108301, 108300, 9, 152, 515, 0, 0),
(108301, 116395, 15, 189, 515, 0, 0),
(108301, 116396, 19, 143, 515, 0, 0),
(108302, 108302, 0, 0, 515, 0, 0),
(108302, 108439, 9, 136, 515, 0, 0),
(108302, 116517, 11, 165, 515, 0, 0),
(108302, 116518, 11, 195, 515, 0, 0),
(108302, 116519, 12, 131, 515, 0, 0),
(108306, 108306, 0, 0, 515, 0, 0),
(108306, 108303, 11, 165, 515, 0, 0),
(108306, 108305, 11, 195, 515, 0, 0),
(108306, 116399, 11, 157, 515, 0, 0),
(108306, 116400, 11, 176, 515, 0, 0),
(108308, 108308, 0, 0, 515, 0, 0),
(108308, 108307, 11, 165, 515, 0, 0),
(108308, 116401, 9, 163, 515, 0, 0),
(108308, 116402, 9, 148, 515, 0, 0),
(108308, 165179, 11, 195, 515, 0, 0),
(108309, 108309, 0, 0, 515, 0, 0),
(108309, 108310, 8, 196, 515, 0, 0),
(108309, 116403, 11, 150, 515, 0, 0),
(108309, 116404, 11, 195, 515, 0, 0),
(108309, 165181, 11, 165, 515, 0, 0),
(108321, 108321, 0, 0, 515, 0, 0),
(108321, 108322, 10, 170, 515, 0, 0),
(108321, 116410, 11, 165, 515, 0, 0),
(108321, 116411, 12, 177, 515, 0, 0),
(108324, 108324, 0, 0, 515, 0, 0),
(108324, 108323, 11, 165, 515, 0, 0),
(108324, 108325, 8, 187, 515, 0, 0),
(108324, 116413, 12, 195, 515, 0, 0),
(108324, 116414, 11, 195, 515, 0, 0),
(108327, 108327, 0, 0, 515, 0, 0),
(108327, 108326, 13, 231, 515, 0, 0),
(108327, 116379, 17, 195, 515, 0, 0),
(108327, 116380, 5, 216, 515, 0, 0),
(108327, 116381, 13, 169, 515, 0, 0),
(108331, 108331, 0, 0, 515, 0, 0),
(108331, 108332, 8, 205, 515, 0, 0),
(108331, 116416, 6, 167, 515, 0, 0),
(108331, 116417, 10, 191, 515, 0, 0),
(108331, 116418, 8, 212, 515, 0, 0),
(108334, 108334, 0, 0, 515, 0, 0),
(108334, 108333, 11, 150, 515, 0, 0),
(108334, 116419, 11, 165, 515, 0, 0),
(108334, 116420, 11, 195, 515, 0, 0),
(108335, 108335, 0, 0, 515, 0, 0),
(108335, 108375, 15, 173, 515, 0, 0),
(108335, 108376, 14, 177, 515, 0, 0),
(108335, 116454, 15, 190, 515, 0, 0),
(108335, 116455, 12, 186, 515, 0, 0),
(108336, 108336, 0, 0, 515, 0, 0),
(108336, 108337, 10, 169, 515, 0, 0),
(108336, 116422, 11, 150, 515, 0, 0),
(108336, 116423, 11, 165, 515, 0, 0),
(108336, 116424, 11, 195, 515, 0, 0),
(108339, 108339, 0, 0, 515, 0, 0),
(108339, 108340, 11, 195, 515, 0, 0),
(108339, 116425, 10, 194, 515, 0, 0),
(108339, 116426, 12, 172, 515, 0, 0),
(108339, 116427, 11, 165, 515, 0, 0),
(108343, 108343, 0, 0, 515, 0, 0),
(108343, 108342, 11, 165, 515, 0, 0),
(108343, 116428, 11, 195, 515, 0, 0),
(108343, 116429, 7, 213, 515, 0, 0),
(108346, 108346, 0, 0, 515, 0, 0),
(108346, 108345, 11, 195, 515, 0, 0),
(108346, 116430, 11, 165, 515, 0, 0),
(108346, 116431, 11, 150, 515, 0, 0),
(108346, 116432, 8, 175, 515, 0, 0),
(108347, 108347, 0, 0, 515, 0, 0),
(108347, 165141, 12, 162, 515, 0, 0),
(108347, 165143, 12, 187, 515, 0, 0),
(108347, 165145, 11, 155, 515, 0, 0),
(108347, 165146, 17, 170, 515, 0, 0),
(108348, 108348, 0, 0, 515, 0, 0),
(108348, 108349, 11, 210, 515, 0, 0),
(108348, 108350, 11, 195, 515, 0, 0),
(108348, 116415, 11, 150, 515, 0, 0),
(108348, 116433, 11, 165, 515, 0, 0),
(108351, 108351, 0, 0, 515, 0, 0),
(108351, 108352, 11, 150, 515, 0, 0),
(108351, 116434, 11, 195, 515, 0, 0),
(108351, 116435, 11, 165, 515, 0, 0),
(108351, 165226, 10, 199, 515, 0, 0),
(108354, 108354, 0, 0, 515, 0, 0),
(108354, 108353, 10, 226, 515, 0, 0),
(108354, 116436, 11, 150, 515, 0, 0),
(108354, 116437, 11, 195, 515, 0, 0),
(108354, 165192, 11, 165, 515, 0, 0),
(108355, 108355, 0, 0, 515, 0, 0),
(108355, 108356, 11, 187, 515, 0, 0),
(108355, 108357, 9, 213, 515, 0, 0),
(108355, 116438, 8, 190, 515, 0, 0),
(108355, 116439, 13, 188, 515, 0, 0),
(108359, 108359, 0, 0, 515, 0, 0),
(108359, 108358, 12, 134, 515, 0, 0),
(108359, 116440, 4, 136, 515, 0, 0),
(108359, 116441, 14, 173, 515, 0, 0),
(108359, 165183, 14, 201, 515, 0, 0),
(108360, 108360, 0, 0, 515, 0, 0),
(108360, 108361, 11, 193, 515, 0, 0),
(108360, 116442, 9, 204, 515, 0, 0),
(108360, 165210, 11, 165, 515, 0, 0),
(108363, 108363, 0, 0, 515, 0, 0),
(108363, 108362, 11, 165, 515, 0, 0),
(108363, 116444, 9, 171, 515, 0, 0),
(108363, 165228, 12, 158, 515, 0, 0),
(108363, 165231, 12, 181, 515, 0, 0),
(108366, 108366, 0, 0, 515, 0, 0),
(108366, 108364, 11, 165, 515, 0, 0),
(108366, 108365, 14, 193, 515, 0, 0),
(108366, 116445, 8, 171, 515, 0, 0),
(108366, 116446, 10, 232, 515, 0, 0),
(108368, 108368, 0, 0, 515, 0, 0),
(108368, 108369, 12, 165, 515, 0, 0),
(108368, 116448, 13, 185, 515, 0, 0),
(108368, 116449, 9, 203, 515, 0, 0),
(108371, 108371, 0, 0, 515, 0, 0),
(108371, 108370, 9, 168, 515, 0, 0),
(108371, 108372, 17, 159, 515, 0, 0),
(108371, 116450, 20, 188, 515, 0, 0),
(108371, 116451, 12, 214, 515, 0, 0),
(108373, 108373, 0, 0, 515, 0, 0),
(108373, 108374, 16, 181, 515, 0, 0),
(108373, 116452, 9, 172, 515, 0, 0),
(108373, 116453, 12, 184, 515, 0, 0),
(108373, 165254, 9, 202, 515, 0, 0),
(108379, 108379, 0, 0, 515, 0, 0),
(108379, 108378, 11, 188, 515, 0, 0),
(108379, 116421, 12, 183, 515, 0, 0),
(108379, 116456, 13, 209, 515, 0, 0),
(108381, 108381, 0, 0, 515, 0, 0),
(108381, 116457, 11, 165, 515, 0, 0),
(108381, 116458, 6, 199, 515, 0, 0),
(108382, 108382, 0, 0, 515, 0, 0),
(108382, 108383, 13, 196, 515, 0, 0),
(108382, 116459, 11, 165, 515, 0, 0),
(108382, 116460, 13, 200, 515, 0, 0),
(108382, 165264, 12, 189, 515, 0, 0),
(108384, 108384, 0, 0, 515, 0, 0),
(108384, 108385, 9, 161, 515, 0, 0),
(108384, 116461, 10, 169, 515, 0, 0),
(108384, 116463, 11, 165, 515, 0, 0),
(108387, 108387, 0, 0, 515, 0, 0),
(108387, 108386, 11, 165, 515, 0, 0),
(108387, 116464, 13, 182, 515, 0, 0),
(108387, 116465, 13, 193, 515, 0, 0),
(108387, 116466, 8, 192, 515, 0, 0),
(108388, 108388, 0, 0, 515, 0, 0),
(108388, 108389, 15, 172, 515, 0, 0),
(108388, 116467, 21, 198, 515, 0, 0),
(108388, 116468, 9, 192, 515, 0, 0),
(108388, 116469, 16, 199, 515, 0, 0),
(108390, 108390, 0, 0, 515, 0, 0),
(108390, 108391, 11, 195, 515, 0, 0),
(108390, 116470, 11, 165, 515, 0, 0),
(108390, 116471, 11, 210, 515, 0, 0),
(108390, 165133, 11, 150, 515, 0, 0),
(108393, 108393, 0, 0, 515, 0, 0),
(108393, 108392, 12, 165, 515, 0, 0),
(108393, 116472, 6, 225, 515, 0, 0),
(108393, 116473, 19, 185, 515, 0, 0),
(108393, 165278, 15, 222, 515, 0, 0),
(108394, 108394, 0, 0, 515, 0, 0),
(108394, 108395, 9, 187, 515, 0, 0),
(108394, 116474, 13, 162, 515, 0, 0),
(108394, 116475, 15, 216, 515, 0, 0),
(108394, 165191, 18, 182, 515, 0, 0),
(108397, 108397, 0, 0, 515, 0, 0),
(108397, 116476, 11, 195, 515, 0, 0),
(108397, 116477, 6, 158, 515, 0, 0),
(108397, 165275, 11, 165, 515, 0, 0),
(108397, 165279, 13, 169, 515, 0, 0),
(108399, 108399, 0, 0, 515, 0, 0),
(108399, 108400, 13, 169, 515, 0, 0),
(108399, 116478, 10, 156, 515, 0, 0),
(108399, 116479, 12, 176, 515, 0, 0),
(108399, 116480, 17, 171, 515, 0, 0),
(108401, 108401, 0, 0, 515, 0, 0),
(108401, 108402, 16, 196, 515, 0, 0),
(108401, 108403, 13, 224, 515, 0, 0),
(108401, 116481, 11, 207, 515, 0, 0),
(108401, 116482, 8, 195, 515, 0, 0),
(108405, 108405, 0, 0, 515, 0, 0),
(108405, 108406, 10, 151, 515, 0, 0),
(108405, 116483, 20, 168, 515, 0, 0),
(108405, 116484, 14, 194, 515, 0, 0),
(108408, 108408, 0, 0, 515, 0, 0),
(108408, 108407, 8, 213, 515, 0, 0),
(108408, 116485, 7, 223, 515, 0, 0),
(108408, 116486, 7, 152, 515, 0, 0),
(108408, 116487, 11, 179, 515, 0, 0),
(108410, 108410, 0, 0, 515, 0, 0),
(108410, 108409, 10, 148, 515, 0, 0),
(108410, 116488, 20, 135, 515, 0, 0),
(108410, 116489, 15, 208, 515, 0, 0),
(108410, 165261, 20, 163, 515, 0, 0),
(108412, 108412, 0, 0, 515, 0, 0),
(108412, 108411, 16, 189, 515, 0, 0),
(108412, 116490, 13, 210, 515, 0, 0),
(108412, 116491, 16, 204, 515, 0, 0),
(108412, 116492, 12, 195, 515, 0, 0),
(108413, 108413, 0, 0, 515, 0, 0),
(108413, 108414, 14, 173, 515, 0, 0),
(108413, 116493, 15, 167, 515, 0, 0),
(108413, 116494, 21, 183, 515, 0, 0),
(108413, 116495, 21, 163, 515, 0, 0),
(108416, 108416, 0, 0, 515, 0, 0),
(108416, 108415, 10, 201, 515, 0, 0),
(108416, 108417, 11, 183, 515, 0, 0),
(108416, 116496, 11, 194, 515, 0, 0),
(108416, 116497, 11, 165, 515, 0, 0),
(108419, 108419, 0, 0, 515, 0, 0),
(108419, 108418, 7, 158, 515, 0, 0),
(108419, 116498, 11, 165, 515, 0, 0),
(108419, 116500, 12, 157, 515, 0, 0),
(108422, 108422, 0, 0, 515, 0, 0),
(108422, 108420, 6, 208, 515, 0, 0),
(108422, 108421, 11, 165, 515, 0, 0),
(108422, 116501, 13, 228, 515, 0, 0),
(108422, 116502, 13, 147, 515, 0, 0),
(108423, 108423, 0, 0, 515, 0, 0),
(108423, 108424, 11, 165, 515, 0, 0),
(108423, 116503, 11, 195, 515, 0, 0),
(108423, 116504, 15, 172, 515, 0, 0),
(108423, 165234, 10, 211, 515, 0, 0),
(108426, 108426, 0, 0, 515, 0, 0),
(108426, 108425, 11, 195, 515, 0, 0),
(108426, 116505, 6, 151, 515, 0, 0),
(108426, 116506, 11, 165, 515, 0, 0),
(108426, 165229, 11, 171, 515, 0, 0),
(108427, 108427, 0, 0, 515, 0, 0),
(108427, 108428, 11, 213, 515, 0, 0),
(108427, 116507, 14, 216, 515, 0, 0),
(108427, 116508, 11, 195, 515, 0, 0),
(108427, 116509, 11, 165, 515, 0, 0),
(108431, 108431, 0, 0, 515, 0, 0),
(108431, 108429, 18, 194, 515, 0, 0),
(108431, 108430, 13, 180, 515, 0, 0),
(108431, 116510, 8, 195, 515, 0, 0),
(108431, 116511, 14, 242, 515, 0, 0),
(108433, 108433, 0, 0, 515, 0, 0),
(108433, 108432, 11, 187, 515, 0, 0),
(108433, 116512, 12, 165, 515, 0, 0),
(108433, 116513, 11, 165, 515, 0, 0),
(108433, 165182, 11, 195, 515, 0, 0),
(108435, 108435, 0, 0, 515, 0, 0),
(108435, 108436, 7, 144, 515, 0, 0),
(108435, 116514, 12, 159, 515, 0, 0),
(108435, 116515, 11, 165, 515, 0, 0),
(108437, 108437, 0, 0, 515, 0, 0),
(108437, 108438, 9, 158, 515, 0, 0),
(108437, 116375, 11, 150, 515, 0, 0),
(108437, 116516, 11, 195, 515, 0, 0),
(108437, 165139, 11, 165, 515, 0, 0),
(108442, 108442, 0, 0, 515, 0, 0),
(108442, 108443, 13, 139, 515, 0, 0),
(108442, 116523, 9, 192, 515, 0, 0),
(108442, 116524, 16, 187, 515, 0, 0),
(108442, 116525, 7, 152, 515, 0, 0),
(108444, 108444, 0, 0, 515, 0, 0),
(108444, 108445, 9, 184, 515, 0, 0),
(108444, 116526, 12, 198, 515, 0, 0),
(108444, 116527, 5, 212, 515, 0, 0),
(108444, 116528, 8, 169, 515, 0, 0),
(108447, 108447, 0, 0, 515, 0, 0),
(108447, 108446, 14, 188, 515, 0, 0),
(108447, 108448, 13, 230, 515, 0, 0),
(108447, 116529, 6, 224, 515, 0, 0),
(108447, 116530, 11, 192, 515, 0, 0),
(108451, 108451, 0, 0, 515, 0, 0),
(108451, 108452, 12, 175, 515, 0, 0),
(108451, 108453, 9, 173, 515, 0, 0),
(108451, 116533, 11, 165, 515, 0, 0),
(108451, 116534, 11, 195, 515, 0, 0),
(108455, 108455, 0, 0, 515, 0, 0),
(108455, 108454, 15, 167, 515, 0, 0),
(108455, 116535, 12, 209, 515, 0, 0),
(108455, 116536, 16, 170, 515, 0, 0),
(108455, 165137, 17, 195, 515, 0, 0),
(108456, 108456, 0, 0, 515, 0, 0),
(108456, 108261, 11, 195, 515, 0, 0),
(108456, 116345, 10, 163, 515, 0, 0),
(108456, 116347, 11, 165, 515, 0, 0),
(108456, 116372, 10, 155, 515, 0, 0),
(108457, 108457, 0, 0, 515, 0, 0),
(108457, 108458, 11, 165, 515, 0, 0),
(108457, 116537, 13, 182, 515, 0, 0),
(108457, 116538, 13, 190, 515, 0, 0),
(108457, 165138, 11, 195, 515, 0, 0),
(108459, 108459, 0, 0, 515, 0, 0),
(108459, 108460, 17, 216, 515, 0, 0),
(108459, 116303, 13, 184, 515, 0, 0),
(108459, 116539, 11, 223, 515, 0, 0),
(108459, 165166, 8, 188, 515, 0, 0),
(108461, 108461, 0, 0, 515, 0, 0),
(108461, 108462, 11, 195, 515, 0, 0),
(108461, 116540, 11, 165, 515, 0, 0),
(108461, 116541, 6, 158, 515, 0, 0),
(108464, 108464, 0, 0, 515, 0, 0),
(108464, 108465, 8, 204, 515, 0, 0),
(108464, 116542, 13, 185, 515, 0, 0),
(108464, 116543, 11, 165, 515, 0, 0),
(108464, 116544, 10, 195, 515, 0, 0),
(108467, 108467, 0, 0, 515, 0, 0),
(108467, 108466, 11, 165, 515, 0, 0),
(108467, 108468, 11, 195, 515, 0, 0),
(108467, 116545, 11, 150, 515, 0, 0),
(108467, 116546, 11, 210, 515, 0, 0),
(108469, 108469, 0, 0, 515, 0, 0),
(108469, 108470, 6, 158, 515, 0, 0),
(108469, 116547, 15, 191, 515, 0, 0),
(108469, 116548, 12, 208, 515, 0, 0),
(108469, 116549, 11, 157, 515, 0, 0),
(108471, 108471, 0, 0, 515, 0, 0),
(108471, 108472, 9, 152, 515, 0, 0),
(108471, 116550, 11, 165, 515, 0, 0),
(108471, 116551, 13, 165, 515, 0, 0),
(108471, 116552, 11, 195, 515, 0, 0),
(108474, 108474, 0, 0, 515, 0, 0),
(108474, 108473, 11, 165, 515, 0, 0),
(108474, 116553, 9, 194, 515, 0, 0),
(108474, 116554, 8, 187, 515, 0, 0),
(108475, 108475, 0, 0, 515, 0, 0),
(108475, 108476, 11, 165, 515, 0, 0),
(108475, 108477, 12, 210, 515, 0, 0),
(108475, 116555, 10, 196, 515, 0, 0),
(108475, 116556, 11, 195, 515, 0, 0),
(108480, 108480, 0, 0, 515, 0, 0),
(108480, 108481, 20, 166, 515, 0, 0),
(108480, 108482, 8, 144, 515, 0, 0),
(108480, 116557, 13, 182, 515, 0, 0),
(108480, 116558, 17, 138, 515, 0, 0),
(108484, 108484, 0, 0, 515, 0, 0),
(108484, 108483, 14, 149, 515, 0, 0),
(108484, 108485, 19, 203, 515, 0, 0),
(108484, 116559, 13, 182, 515, 0, 0),
(108484, 116560, 9, 201, 515, 0, 0),
(116407, 116407, 0, 0, 515, 0, 0),
(116407, 108313, 16, 185, 515, 0, 0),
(116407, 108314, 15, 155, 515, 0, 0),
(116407, 116405, 10, 197, 515, 0, 0),
(116407, 116406, 12, 170, 515, 0, 0),
(116522, 116522, 0, 0, 515, 0, 0),
(116522, 108441, 11, 195, 515, 0, 0),
(116522, 116520, 11, 165, 515, 0, 0),
(116522, 116521, 11, 150, 515, 0, 0),
(165112, 165112, 0, 0, 515, 0, 0),
(165112, 165110, 12, 204, 515, 0, 0),
(165112, 165111, 15, 167, 515, 0, 0),
(165112, 165113, 11, 165, 515, 0, 0),
(165112, 165114, 12, 159, 515, 0, 0),
(165121, 165121, 0, 0, 515, 0, 0),
(165121, 108449, 10, 199, 515, 0, 0),
(165121, 108450, 11, 165, 515, 0, 0),
(165121, 116531, 11, 195, 515, 0, 0),
(165121, 116532, 12, 203, 515, 0, 0),
(165122, 165122, 0, 0, 515, 0, 0),
(165122, 165119, 11, 172, 515, 0, 0),
(165122, 165120, 9, 191, 515, 0, 0),
(165122, 165123, 11, 189, 515, 0, 0),
(165122, 165124, 14, 178, 515, 0, 0),
(165132, 165132, 0, 0, 515, 0, 0),
(165132, 165130, 11, 165, 515, 0, 0),
(165132, 165131, 12, 189, 515, 0, 0),
(165132, 165134, 11, 212, 515, 0, 0),
(165132, 165135, 7, 204, 515, 0, 0),
(165151, 165151, 0, 0, 515, 0, 0),
(165151, 165147, 13, 188, 515, 0, 0),
(165151, 165149, 9, 201, 515, 0, 0),
(165151, 165154, 6, 175, 515, 0, 0),
(165151, 165158, 8, 219, 515, 0, 0),
(165152, 165152, 0, 0, 515, 0, 0),
(165152, 165148, 11, 165, 515, 0, 0),
(165152, 165150, 11, 150, 515, 0, 0),
(165152, 165155, 11, 169, 515, 0, 0),
(165152, 165156, 11, 195, 515, 0, 0),
(165160, 165160, 0, 0, 515, 0, 0),
(165160, 108304, 11, 151, 515, 0, 0),
(165160, 116397, 11, 165, 515, 0, 0),
(165160, 116398, 13, 156, 515, 0, 0),
(165160, 165159, 13, 171, 515, 0, 0),
(165172, 165172, 0, 0, 515, 0, 0),
(165172, 165167, 11, 195, 515, 0, 0),
(165172, 165168, 11, 165, 515, 0, 0),
(165172, 165176, 12, 166, 515, 0, 0),
(165172, 165178, 8, 149, 515, 0, 0),
(165174, 165174, 0, 0, 515, 0, 0),
(165174, 165169, 10, 222, 515, 0, 0),
(165174, 165171, 9, 223, 515, 0, 0),
(165174, 165175, 11, 165, 515, 0, 0),
(165174, 165177, 12, 200, 515, 0, 0),
(165186, 165186, 0, 0, 515, 0, 0),
(165186, 116339, 12, 146, 515, 0, 0),
(165186, 165184, 14, 208, 515, 0, 0),
(165186, 165185, 15, 168, 515, 0, 0),
(165186, 165187, 7, 161, 515, 0, 0),
(165188, 165188, 0, 0, 515, 0, 0),
(165188, 108319, 11, 165, 515, 0, 0),
(165188, 108320, 9, 167, 515, 0, 0),
(165188, 116408, 10, 159, 515, 0, 0),
(165188, 116409, 11, 179, 515, 0, 0),
(165196, 165196, 0, 0, 515, 0, 0),
(165196, 165194, 11, 176, 515, 0, 0),
(165196, 165195, 11, 150, 515, 0, 0),
(165196, 165197, 11, 165, 515, 0, 0),
(165196, 165198, 11, 195, 515, 0, 0),
(165204, 165204, 0, 0, 515, 0, 0),
(165204, 165202, 12, 202, 515, 0, 0),
(165204, 165203, 7, 224, 515, 0, 0),
(165204, 165206, 11, 165, 515, 0, 0),
(165215, 165215, 0, 0, 515, 0, 0),
(165215, 165211, 13, 224, 515, 0, 0),
(165215, 165212, 8, 189, 515, 0, 0),
(165215, 165221, 12, 186, 515, 0, 0),
(165215, 165222, 13, 154, 515, 0, 0),
(165219, 165219, 0, 0, 515, 0, 0),
(165219, 116447, 8, 218, 515, 0, 0),
(165219, 165213, 11, 165, 515, 0, 0),
(165219, 165217, 12, 189, 515, 0, 0),
(165235, 165235, 0, 0, 515, 0, 0),
(165235, 165232, 14, 165, 515, 0, 0),
(165235, 165233, 15, 142, 515, 0, 0),
(165235, 165236, 23, 185, 515, 0, 0),
(165235, 165237, 14, 201, 515, 0, 0),
(165242, 165242, 0, 0, 515, 0, 0),
(165242, 165240, 8, 206, 515, 0, 0),
(165242, 165241, 7, 168, 515, 0, 0),
(165242, 165245, 7, 157, 515, 0, 0),
(165242, 165247, 13, 193, 515, 0, 0),
(165251, 165251, 0, 0, 515, 0, 0),
(165251, 165248, 9, 203, 515, 0, 0),
(165251, 165249, 17, 190, 515, 0, 0),
(165251, 165252, 14, 202, 515, 0, 0),
(165251, 165253, 13, 211, 515, 0, 0),
(165258, 165258, 0, 0, 515, 0, 0),
(165258, 165255, 11, 185, 515, 0, 0),
(165258, 165256, 14, 193, 515, 0, 0),
(165258, 165259, 13, 188, 515, 0, 0),
(165258, 165260, 12, 181, 515, 0, 0),
(165267, 165267, 0, 0, 515, 0, 0),
(165267, 165263, 11, 165, 515, 0, 0),
(165267, 165265, 8, 197, 515, 0, 0),
(165267, 165269, 11, 195, 515, 0, 0),
(165267, 165270, 11, 150, 515, 0, 0),
(165274, 165274, 0, 0, 515, 0, 0),
(165274, 165271, 8, 189, 515, 0, 0),
(165274, 165272, 11, 195, 515, 0, 0),
(165274, 165276, 11, 165, 515, 0, 0),
(165274, 165277, 9, 198, 515, 0, 0),
(165281, 165281, 0, 0, 515, 0, 0),
(165281, 165280, 11, 195, 515, 0, 0),
(165281, 165282, 8, 166, 515, 0, 0),
(165281, 165284, 11, 165, 515, 0, 0),
(165281, 165285, 15, 164, 515, 0, 0);

-- Shoveltusk Stag: roars, solo charges and the spar. The partner is the first Stag in 40 yd to answer the offer;
-- Set Data carries the caller as invoker (Do Action does not). Both stop, face each other and roar, and attack
-- 1.2 s later (the aggro Charge fires then). The aura ends the fight after 30 s: the factions turn friendly and both
-- evade. A hit from anything but a Stag ends the spar for that Stag at once (Retail: aura gone as the player's hit
-- lands); it then fights on against the player, and tells its partner to drop its aura too. A Stag whose aura is
-- gone before the 1.2 s attack (hit during the wind-up) skips it. The spar list overrides a running roar list.
-- Sparring Stags damage each other, so a Stag a player finishes off could fail the player damage requirement
UPDATE `creature_template` SET `AIName`='SmartAI', `flags_extra`=`flags_extra`|2097152 WHERE `entry`=23691;
DELETE FROM `smart_scripts` WHERE (`source_type`=0 AND `entryorguid`=23691);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23691, 0, 0, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 55860, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Aggro - Cast \'Shoveltusk Charge\''),
(23691, 0, 1, 0, 0, 0, 100, 0, 8000, 12000, 20000, 30000, 0, 0, 11, 32019, 32, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - In Combat - Cast \'Gore\''),
(23691, 0, 2, 0, 1, 0, 100, 0, 11000, 31000, 11000, 31000, 0, 0, 80, 2369100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Out of Combat - Run Script (Roar)'),
(23691, 0, 3, 0, 1, 0, 100, 0, 360000, 1080000, 360000, 1080000, 0, 0, 80, 2369101, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Out of Combat - Run Script (Roar and Charge)'),
(23691, 0, 4, 0, 1, 0, 100, 0, 15000, 60000, 15000, 60000, 0, 0, 45, 1, 1, 0, 0, 0, 0, 9, 23691, 0, 40, 1, 0, 0, 0, 0, 'Shoveltusk Stag - Out of Combat - Set Data 1 1 (Offer Spar)'),
(23691, 0, 5, 0, 38, 0, 100, 0, 1, 1, 0, 0, 0, 0, 45, 1, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 1 - Set Data 1 2 (Accept Spar)'),
(23691, 0, 6, 0, 38, 0, 100, 0, 1, 2, 0, 0, 0, 0, 45, 1, 3, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 2 - Set Data 1 3 (Pick Partner)'),
(23691, 0, 7, 8, 38, 0, 100, 0, 1, 3, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 3 - Store Targetlist'),
(23691, 0, 8, 9, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 44527, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 3 - Cast \'Hate Monster (Spar Buddy) (30 sec)\''),
(23691, 0, 9, 10, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 4, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 3 - Set Data 1 4 (Spar Accepted)'),
(23691, 0, 10, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2369103, 2, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 3 - Run Script (Spar)'),
(23691, 0, 11, 12, 38, 0, 100, 0, 1, 4, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 4 - Store Targetlist'),
(23691, 0, 12, 13, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 44526, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 4 - Cast \'Hate Monster (Spar) (30 sec)\''),
(23691, 0, 13, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 2369102, 2, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 4 - Run Script (Spar)'),
(23691, 0, 14, 15, 32, 1, 100, 0, 1, 100000, 0, 0, 0, 0, 28, 44526, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Damaged - Remove Aura \'Hate Monster (Spar) (30 sec)\''),
(23691, 0, 15, 16, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 28, 44527, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Damaged - Remove Aura \'Hate Monster (Spar Buddy) (30 sec)\''),
(23691, 0, 16, 17, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Damaged - Set Event Phase 0'),
(23691, 0, 17, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 45, 1, 5, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Damaged - Set Data 1 5 (Spar Broken)'),
(23691, 0, 18, 19, 38, 1, 100, 0, 1, 5, 0, 0, 0, 0, 28, 44526, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 5 - Remove Aura \'Hate Monster (Spar) (30 sec)\''),
(23691, 0, 19, 20, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 28, 44527, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 5 - Remove Aura \'Hate Monster (Spar Buddy) (30 sec)\''),
(23691, 0, 20, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - On Data Set 1 5 - Set Event Phase 0');
DELETE FROM `smart_scripts` WHERE (`source_type`=9 AND `entryorguid` IN (2369100, 2369101, 2369102, 2369103));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2369100, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 2400, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Pause Movement'),
(2369100, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 53, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Play Emote 53'),
(2369101, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 1200, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Pause Movement'),
(2369101, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 53, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Play Emote 53'),
(2369101, 9, 2, 0, 0, 0, 100, 0, 1200, 1200, 0, 0, 0, 0, 11, 55860, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Cast \'Shoveltusk Charge\''),
(2369102, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Set Event Phase 1'),
(2369102, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 1200, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Pause Movement'),
(2369102, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Set Orientation Stored Target'),
(2369102, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 53, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Play Emote 53'),
(2369102, 9, 4, 0, 0, 0, 100, 0, 1200, 1200, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Start Attacking Stored Target'),
(2369103, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Set Event Phase 1'),
(2369103, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 1200, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Pause Movement'),
(2369103, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Set Orientation Stored Target'),
(2369103, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 53, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Play Emote 53'),
(2369103, 9, 4, 0, 0, 0, 100, 0, 1200, 1200, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Stag - Actionlist - Start Attacking Stored Target');

-- Spar handshake: only a Stag that is free (out of combat, not sparring) answers, and only to a caller in 40 yd
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=23691 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 6, 23691, 0, 0, 106, 1, 0, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 5: not in combat'),
(22, 6, 23691, 0, 0, 1, 1, 44526, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 5: has no aura \'Hate Monster (Spar) (30 sec)\''),
(22, 6, 23691, 0, 0, 1, 1, 44527, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 5: has no aura \'Hate Monster (Spar Buddy) (30 sec)\''),
(22, 7, 23691, 0, 0, 106, 1, 0, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 6: not in combat'),
(22, 7, 23691, 0, 0, 1, 1, 44526, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 6: has no aura \'Hate Monster (Spar) (30 sec)\''),
(22, 7, 23691, 0, 0, 1, 1, 44527, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 6: has no aura \'Hate Monster (Spar Buddy) (30 sec)\''),
(22, 8, 23691, 0, 0, 106, 1, 0, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 7: not in combat'),
(22, 8, 23691, 0, 0, 1, 1, 44526, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 7: has no aura \'Hate Monster (Spar) (30 sec)\''),
(22, 8, 23691, 0, 0, 1, 1, 44527, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 7: has no aura \'Hate Monster (Spar Buddy) (30 sec)\''),
(22, 12, 23691, 0, 0, 106, 1, 0, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 11: not in combat'),
(22, 12, 23691, 0, 0, 1, 1, 44526, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 11: has no aura \'Hate Monster (Spar) (30 sec)\''),
(22, 12, 23691, 0, 0, 1, 1, 44527, 0, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 11: has no aura \'Hate Monster (Spar Buddy) (30 sec)\''),
(22, 6, 23691, 0, 0, 35, 0, 1, 40, 4, 0, 0, 0, '', 'Shoveltusk Stag - Event 5: caller within 40 yd'),
(22, 15, 23691, 0, 0, 31, 0, 3, 23691, 0, 1, 0, 0, '', 'Shoveltusk Stag - Event 14: attacker is not a Shoveltusk Stag');

-- Spar wind-up: a Stag whose spar was broken before the attack (its aura gone) does not turn on its partner
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (2369102, 2369103) AND `SourceId`=9;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 5, 2369102, 9, 0, 1, 1, 44526, 0, 0, 0, 0, 0, '', 'Shoveltusk Stag - Actionlist 2369102 action 4: has aura \'Hate Monster (Spar) (30 sec)\''),
(22, 5, 2369103, 9, 0, 1, 1, 44527, 0, 0, 0, 0, 0, '', 'Shoveltusk Stag - Actionlist 2369103 action 4: has aura \'Hate Monster (Spar Buddy) (30 sec)\'');

-- Hate Monster (Spar) / (Spar Buddy): Retail keeps the aura the full 30 s while the two Stags hit each other, but
-- AC would use its single charge on the first blow (proc 30023 on damage taken; AC's 30023 is an unrelated
-- serverside spell). An explicit row replaces AC's generated mask (effects 0 and 1 off), so all three effects must
-- be off or the faction effects proc and spend the charge. The SAI ends the spar on a hit from anything but a Stag.
DELETE FROM `spell_proc` WHERE `SpellId` IN (44526, 44527);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(44526, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0), -- Hate Monster (Spar) (30 sec)
(44527, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0); -- Hate Monster (Spar Buddy) (30 sec)

-- Shoveltusk Forager (29479) from the same Retail CO2 farm, thirteen sniffs 12.0.0.65512 to 12.0.1.66044. Foragers
-- spawn alone, respawn on the same spot and wander up to 30 yd. One spawn (1838, -5427) was only seen hours after
-- it had spawned: that sighting stands in, CreateObject 1.
DELETE FROM `creature` WHERE `id`=29479 AND `guid` IN (99679); -- duplicate of the spawn 5 yd away
UPDATE `creature` SET `position_x`=2195.08, `position_y`=-4890.46, `position_z`=232.232, `orientation`=5.2716, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99451; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1723.39, `position_y`=-5164.02, `position_z`=174.844, `orientation`=1.9723, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99452; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1813.87, `position_y`=-4646.57, `position_z`=185.028, `orientation`=2.5658, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99453; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1854.41, `position_y`=-4382.82, `position_z`=192.747, `orientation`=1.1502, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99454; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1979.26, `position_y`=-4747.35, `position_z`=196.512, `orientation`=0.0342, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99455; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2041.89, `position_y`=-4295.57, `position_z`=215.728, `orientation`=4.7296, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99456; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1913.15, `position_y`=-4361.77, `position_z`=199.656, `orientation`=5.6498, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99457; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1829.72, `position_y`=-4565.68, `position_z`=184.388, `orientation`=2.0631, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99458; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1881.11, `position_y`=-4742.15, `position_z`=187.436, `orientation`=4.4029, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99459; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1777.57, `position_y`=-4402.73, `position_z`=182.701, `orientation`=3.7525, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99460; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1615.44, `position_y`=-5521.43, `position_z`=206.427, `orientation`=0.3491, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99461; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1650.79, `position_y`=-4349.48, `position_z`=188.533, `orientation`=1.2464, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99462; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1749.99, `position_y`=-4449.02, `position_z`=177.178, `orientation`=3.9906, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99463; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1909.93, `position_y`=-4656.83, `position_z`=188.572, `orientation`=4.5689, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99464; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1786.47, `position_y`=-4352.48, `position_z`=183.107, `orientation`=3.3982, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99465; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2044.87, `position_y`=-4345.76, `position_z`=204.96, `orientation`=6.2695, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99466; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2139.03, `position_y`=-4472.17, `position_z`=216.871, `orientation`=5.5329, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99467; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2022.66, `position_y`=-4694.77, `position_z`=204.884, `orientation`=3.3505, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99468; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1861.1, `position_y`=-4337.99, `position_z`=200.856, `orientation`=0.7095, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99469; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2151.15, `position_y`=-4214.26, `position_z`=232.748, `orientation`=1.7684, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99470; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1965.68, `position_y`=-4654.91, `position_z`=199.952, `orientation`=3.0886, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99471; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1836.01, `position_y`=-4601.77, `position_z`=185.124, `orientation`=5.1981, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99472; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2080.77, `position_y`=-4287.82, `position_z`=213.374, `orientation`=5.0808, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99473; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2125.61, `position_y`=-4606.55, `position_z`=222.769, `orientation`=6.0693, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99474; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1717.28, `position_y`=-5127.88, `position_z`=177.411, `orientation`=2.4462, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99475; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2341.73, `position_y`=-4832.19, `position_z`=240.402, `orientation`=6.0123, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99476; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1719.26, `position_y`=-4544.02, `position_z`=175.668, `orientation`=0.8103, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99477; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1817.34, `position_y`=-4449.27, `position_z`=178.552, `orientation`=5.4556, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99478; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2008.03, `position_y`=-5029.16, `position_z`=212.244, `orientation`=5.2314, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99479; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2254.05, `position_y`=-3684.64, `position_z`=189.681, `orientation`=5.4025, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99480; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2258.44, `position_y`=-4532.2, `position_z`=216.068, `orientation`=0.8606, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99482; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2150.17, `position_y`=-4530.1, `position_z`=215.891, `orientation`=4.4546, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99483; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2237.83, `position_y`=-4573.3, `position_z`=214.769, `orientation`=5.7683, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99484; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2104.27, `position_y`=-4387.57, `position_z`=214.243, `orientation`=4.9674, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99485; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2073.95, `position_y`=-4406.11, `position_z`=213.715, `orientation`=3.0789, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99486; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2024.89, `position_y`=-4383.35, `position_z`=211.546, `orientation`=5.2014, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99487; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1974.13, `position_y`=-4416.42, `position_z`=205.411, `orientation`=6.1834, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99488; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1909.04, `position_y`=-4713.18, `position_z`=189.935, `orientation`=5.5501, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99490; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2186.85, `position_y`=-3751.18, `position_z`=202.085, `orientation`=0.583, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99492; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2009.66, `position_y`=-5098.16, `position_z`=209.095, `orientation`=3.8158, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99493; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1966.95, `position_y`=-5136.38, `position_z`=195.813, `orientation`=4.403, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99494; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2003.39, `position_y`=-5162.25, `position_z`=206.956, `orientation`=0.7526, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99495; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2053.02, `position_y`=-5133.27, `position_z`=223.191, `orientation`=3.2458, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99496; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2006.62, `position_y`=-5132.48, `position_z`=206.376, `orientation`=5.3345, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99497; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1653.03, `position_y`=-5202.52, `position_z`=179.449, `orientation`=3.623, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99498; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2216.84, `position_y`=-4218.31, `position_z`=225.089, `orientation`=5.6197, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99499; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2075.4, `position_y`=-3702.19, `position_z`=173.587, `orientation`=5.6859, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99500; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1709.54, `position_y`=-4389.27, `position_z`=184.143, `orientation`=4.6216, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99501; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1717.06, `position_y`=-4448, `position_z`=177.545, `orientation`=2.7572, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99502; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1710.57, `position_y`=-4486.71, `position_z`=174.403, `orientation`=2.6666, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99503; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1734.54, `position_y`=-4351.57, `position_z`=183.721, `orientation`=0.5304, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99504; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1666.33, `position_y`=-4409.87, `position_z`=180.768, `orientation`=2.2449, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99505; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1686.97, `position_y`=-4442.07, `position_z`=178.584, `orientation`=0.0298, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99506; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2361.52, `position_y`=-4291.26, `position_z`=234.727, `orientation`=0.9829, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99507; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2199.26, `position_y`=-4355.31, `position_z`=223.639, `orientation`=2.8196, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99508; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2312.16, `position_y`=-4512.2, `position_z`=215.3, `orientation`=5.2416, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99509; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2245.56, `position_y`=-4402.59, `position_z`=221.021, `orientation`=3.8973, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99510; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2040.95, `position_y`=-4833.55, `position_z`=207.95, `orientation`=3.9184, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99511; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1971.36, `position_y`=-4807.24, `position_z`=186.26, `orientation`=2.9131, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99512; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2078.39, `position_y`=-4812.31, `position_z`=216.427, `orientation`=2.5656, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99513; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2047.38, `position_y`=-4758.39, `position_z`=206.668, `orientation`=5.0192, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99514; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1876.92, `position_y`=-4816.58, `position_z`=175.996, `orientation`=1.5318, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99515; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1912.58, `position_y`=-4777.68, `position_z`=185.741, `orientation`=2.8299, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99516; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2000.91, `position_y`=-4845.84, `position_z`=192.592, `orientation`=1.6886, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99517; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1844.03, `position_y`=-4963.47, `position_z`=172.84, `orientation`=5.034, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99518; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1943.59, `position_y`=-4832.84, `position_z`=178.868, `orientation`=3.4409, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99519; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1904.95, `position_y`=-4923.92, `position_z`=171.375, `orientation`=2.3929, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99520; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1828.08, `position_y`=-5006.34, `position_z`=175.07, `orientation`=4.1202, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99521; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1881.34, `position_y`=-4970.02, `position_z`=174.695, `orientation`=2.2544, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99522; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1809, `position_y`=-5115.78, `position_z`=173.421, `orientation`=1.9891, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99523; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1866.06, `position_y`=-5021.94, `position_z`=174.287, `orientation`=3.1613, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99524; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1916.43, `position_y`=-4978.96, `position_z`=177.297, `orientation`=2.6369, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99525; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1800.15, `position_y`=-5192, `position_z`=176.947, `orientation`=1.6646, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99526; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1788.73, `position_y`=-5069.38, `position_z`=172.923, `orientation`=3.947, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99527; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1750.49, `position_y`=-5214.15, `position_z`=177.912, `orientation`=4.684, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99528; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1774.68, `position_y`=-5235.62, `position_z`=180.555, `orientation`=4.5979, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99529; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1775.37, `position_y`=-5507.58, `position_z`=203.102, `orientation`=3.6091, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99530; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1745.48, `position_y`=-5306.28, `position_z`=187.442, `orientation`=3.8498, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99531; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1837.88, `position_y`=-5426.76, `position_z`=185.458, `orientation`=1.9897, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=1 WHERE `id`=29479 AND `guid`=99532; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1734.12, `position_y`=-5255.23, `position_z`=182.026, `orientation`=0.5074, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99533; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1875.71, `position_y`=-5387.22, `position_z`=183.821, `orientation`=5.4012, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99534; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1845.83, `position_y`=-5479, `position_z`=193.157, `orientation`=2.1262, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99535; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1869.83, `position_y`=-5323.92, `position_z`=182.746, `orientation`=0.6953, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99536; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1714.03, `position_y`=-5540.96, `position_z`=213.03, `orientation`=5.6689, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99537; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1880.24, `position_y`=-5238.96, `position_z`=184.014, `orientation`=2.3423, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99538; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1883.75, `position_y`=-5277.25, `position_z`=187.194, `orientation`=0.3388, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99539; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1752.16, `position_y`=-5576.44, `position_z`=219.282, `orientation`=1.3751, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99540; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1872.14, `position_y`=-3537.55, `position_z`=148.195, `orientation`=5.4291, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99541; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1757.33, `position_y`=-3585.61, `position_z`=158.837, `orientation`=5.1875, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99542; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1896.3, `position_y`=-3641.9, `position_z`=158.945, `orientation`=2.1858, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99543; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1694.17, `position_y`=-3522.49, `position_z`=150.92, `orientation`=2.6404, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99544; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1812.1, `position_y`=-3637.27, `position_z`=156.746, `orientation`=0.0349, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99545; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1680.16, `position_y`=-3311.24, `position_z`=145.526, `orientation`=2.6734, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99546; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1719.35, `position_y`=-3830.69, `position_z`=148.846, `orientation`=1.2577, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99547; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2041.34, `position_y`=-3622.8, `position_z`=164.519, `orientation`=2.6659, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99548; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1748.18, `position_y`=-3353.68, `position_z`=145.814, `orientation`=3.878, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99549; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1767.02, `position_y`=-3274.56, `position_z`=144.809, `orientation`=1.6706, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99550; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2079.32, `position_y`=-3515.79, `position_z`=147.148, `orientation`=1.4916, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99551; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2129.81, `position_y`=-3598.03, `position_z`=165.981, `orientation`=5.7419, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99552; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1946.64, `position_y`=-3529.19, `position_z`=144.366, `orientation`=4.1027, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99554; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2558.52, `position_y`=-4459.94, `position_z`=235.304, `orientation`=2.1615, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99555; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1736.7, `position_y`=-5441.85, `position_z`=194.658, `orientation`=0.3346, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99556; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1792.29, `position_y`=-5419.97, `position_z`=187.426, `orientation`=1.117, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99557; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1633.49, `position_y`=-5627.6, `position_z`=228.881, `orientation`=5.8303, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99558; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1690.9, `position_y`=-5597.09, `position_z`=222.693, `orientation`=0.5375, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99559; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1826.74, `position_y`=-5367.12, `position_z`=184.21, `orientation`=4.4456, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99560; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1704.41, `position_y`=-5496.56, `position_z`=204.449, `orientation`=1.6972, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99561; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1667.79, `position_y`=-5532.3, `position_z`=211.64, `orientation`=0.6602, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99562; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2513.47, `position_y`=-4417.92, `position_z`=235.334, `orientation`=4.3054, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99563; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2445.38, `position_y`=-4409.12, `position_z`=233.757, `orientation`=2.8483, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99564; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2438.02, `position_y`=-4461.09, `position_z`=225.264, `orientation`=5.9489, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99565; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2394.19, `position_y`=-4451.09, `position_z`=218.689, `orientation`=0.2149, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99566; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2487.55, `position_y`=-4490.04, `position_z`=231.285, `orientation`=2.2893, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99567; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1923.64, `position_y`=-3781.58, `position_z`=166.988, `orientation`=1.9513, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99575; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1785.65, `position_y`=-3780.96, `position_z`=151.752, `orientation`=0.7096, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99576; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1870.29, `position_y`=-3058.03, `position_z`=146.859, `orientation`=5.7837, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99577; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1976.58, `position_y`=-3031.41, `position_z`=148.182, `orientation`=1.695, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99578; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1879.05, `position_y`=-3159.78, `position_z`=149.984, `orientation`=5.9423, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99579; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1966.14, `position_y`=-3124.54, `position_z`=149.199, `orientation`=3.9988, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99580; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1802.45, `position_y`=-3685.7, `position_z`=153.274, `orientation`=5.484, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99581; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1869.84, `position_y`=-3749.11, `position_z`=156.225, `orientation`=1.7154, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99582; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1973.68, `position_y`=-3746.73, `position_z`=174.223, `orientation`=1.7582, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99583; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2009.47, `position_y`=-3817.59, `position_z`=181.353, `orientation`=5.9758, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99584; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2054.93, `position_y`=-3815.97, `position_z`=191.842, `orientation`=4.0199, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99585; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2312.08, `position_y`=-4358.67, `position_z`=227.953, `orientation`=6.1371, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99586; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2225.97, `position_y`=-4321.34, `position_z`=225.756, `orientation`=3.9699, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99587; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2289.34, `position_y`=-4313.09, `position_z`=227.443, `orientation`=3.3477, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99588; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2245.68, `position_y`=-4254.87, `position_z`=229.107, `orientation`=4.7162, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99589; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2181.82, `position_y`=-4250.96, `position_z`=223.326, `orientation`=3.2208, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99590; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2322.17, `position_y`=-4270.83, `position_z`=232.36, `orientation`=5.5975, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99591; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1740.06, `position_y`=-3901.71, `position_z`=167.316, `orientation`=3.8946, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65535, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99592; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1787.38, `position_y`=-3515.85, `position_z`=146.077, `orientation`=4.1755, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99593; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2355.71, `position_y`=-4340.99, `position_z`=234.166, `orientation`=0.9651, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99594; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2512.82, `position_y`=-4512.35, `position_z`=232.296, `orientation`=6.2451, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99595; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2202.43, `position_y`=-4182.78, `position_z`=226.883, `orientation`=2.1625, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99596; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1792.08, `position_y`=-4589.19, `position_z`=181.603, `orientation`=0.1189, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65560, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99597; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2075.71, `position_y`=-4650.27, `position_z`=218.735, `orientation`=4.192, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99600; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2064.57, `position_y`=-4708.93, `position_z`=215.993, `orientation`=2.0241, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99601; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2230.28, `position_y`=-4765.58, `position_z`=224.397, `orientation`=2.3833, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99602; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2152.68, `position_y`=-4744.05, `position_z`=222.656, `orientation`=5.1429, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99603; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2223.59, `position_y`=-4924.47, `position_z`=233.902, `orientation`=2.5785, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99605; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1954.56, `position_y`=-3054.39, `position_z`=148.332, `orientation`=2.6139, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99606; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1892.91, `position_y`=-3488.45, `position_z`=141.236, `orientation`=1.2291, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99608; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1865.43, `position_y`=-3455.37, `position_z`=139.288, `orientation`=3.5178, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99609; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1930.77, `position_y`=-3446.6, `position_z`=139.125, `orientation`=0.7024, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99610; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1847.42, `position_y`=-3281.99, `position_z`=141.334, `orientation`=1.1361, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99611; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1819.97, `position_y`=-3367.15, `position_z`=140.569, `orientation`=0.0997, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99612; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1915.32, `position_y`=-3300.2, `position_z`=137.158, `orientation`=5.9566, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99613; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=1886.74, `position_y`=-3381.47, `position_z`=138.024, `orientation`=5.893, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99614; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2519.32, `position_y`=-2876.96, `position_z`=92.299, `orientation`=3.0681, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99615; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2468.39, `position_y`=-2904.11, `position_z`=103.114, `orientation`=0.6699, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99616; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2099.48, `position_y`=-3048.65, `position_z`=142.029, `orientation`=1.4962, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99619; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2194.43, `position_y`=-3019.26, `position_z`=139.587, `orientation`=1.022, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99620; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2146.94, `position_y`=-3172.15, `position_z`=142.308, `orientation`=2.5973, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99622; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2093.95, `position_y`=-3140.75, `position_z`=144.531, `orientation`=1.41, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99623; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2216.45, `position_y`=-3181.9, `position_z`=144.614, `orientation`=2.9509, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99624; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2254.47, `position_y`=-3767, `position_z`=220.015, `orientation`=4.2521, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99625; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2296.37, `position_y`=-4804.13, `position_z`=238.199, `orientation`=1.4407, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99639; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2267.87, `position_y`=-4856.45, `position_z`=239.729, `orientation`=2.1568, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65655, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99640; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2046.66, `position_y`=-5074.2, `position_z`=223.816, `orientation`=5.1288, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65940, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99642; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2354.24, `position_y`=-2979.46, `position_z`=128.08, `orientation`=4.89, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99663; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2335.59, `position_y`=-3054.66, `position_z`=141.881, `orientation`=6.0339, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99664; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2446.36, `position_y`=-2954.37, `position_z`=119.164, `orientation`=3.6765, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99665; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2294.6, `position_y`=-3081.04, `position_z`=139.119, `orientation`=2.2785, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99680; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2247.63, `position_y`=-3014.27, `position_z`=134.625, `orientation`=4.241, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99681; -- Shoveltusk Forager
UPDATE `creature` SET `position_x`=2181.1, `position_y`=-3082.15, `position_z`=137.49, `orientation`=5.7619, `wander_distance`=30, `MovementType`=1, `VerifiedBuild`=65512, `CreateObject`=2 WHERE `id`=29479 AND `guid`=99682; -- Shoveltusk Forager
DELETE FROM `creature` WHERE `id`=29479 AND `guid` IN (165286, 165287, 165288, 165289, 165290, 165291, 165292, 165293, 165294, 165295, 165296, 165297, 165298, 165299, 165300, 165301);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(165286, 29479, 571, 0, 0, 1, 1, 0, 1827.87, -3874, 166.238, 4.9572, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65535, 2, NULL), -- Shoveltusk Forager
(165287, 29479, 571, 0, 0, 1, 1, 0, 1861.63, -3821.43, 164.115, 3.8211, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65535, 2, NULL), -- Shoveltusk Forager
(165288, 29479, 571, 0, 0, 1, 1, 0, 1863.11, -4770.93, 187.784, 1.8224, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65655, 2, NULL), -- Shoveltusk Forager
(165289, 29479, 571, 0, 0, 1, 1, 0, 1907.85, -3909.17, 180.209, 5.8715, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65535, 2, NULL), -- Shoveltusk Forager
(165290, 29479, 571, 0, 0, 1, 1, 0, 1951.44, -3851.69, 175.007, 3.8324, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65535, 2, NULL), -- Shoveltusk Forager
(165291, 29479, 571, 0, 0, 1, 1, 0, 1963.32, -4917.56, 189.369, 5.2996, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65655, 2, NULL), -- Shoveltusk Forager
(165292, 29479, 571, 0, 0, 1, 1, 0, 2012.23, -3907.01, 198.39, 5.186, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65535, 2, NULL), -- Shoveltusk Forager
(165293, 29479, 571, 0, 0, 1, 1, 0, 2018.09, -4964.35, 211.96, 0.7952, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Forager
(165294, 29479, 571, 0, 0, 1, 1, 0, 2050.79, -4983.58, 226.226, 2.4833, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Forager
(165295, 29479, 571, 0, 0, 1, 1, 0, 2060.18, -4918, 220.6, 0.2125, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Forager
(165296, 29479, 571, 0, 0, 1, 1, 0, 2072.01, -5015.75, 233.291, 1.1875, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Forager
(165297, 29479, 571, 0, 0, 1, 1, 0, 2115.99, -4952.18, 236.477, 4.4948, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Forager
(165298, 29479, 571, 0, 0, 1, 1, 0, 2121.42, -4686.95, 217.718, 6.2418, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65655, 2, NULL), -- Shoveltusk Forager
(165299, 29479, 571, 0, 0, 1, 1, 0, 2124.68, -4895.31, 229.207, 2.1031, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Forager
(165300, 29479, 571, 0, 0, 1, 1, 0, 2148.27, -4921.2, 238.371, 4.6811, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65940, 2, NULL), -- Shoveltusk Forager
(165301, 29479, 571, 0, 0, 1, 1, 0, 2253.68, -4711.99, 220.292, 3.7918, 300, 30, 0, 7984, 0, 1, 0, 0, 0, '', 65655, 2, NULL); -- Shoveltusk Forager

-- Shoveltusk Forager: Charge on aggro and Gore as before. Out of combat they stop to eat (OneShotEat) 60-90 s after
-- spawning and every 60-90 s after that, and stand still about 16 s each time.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=29479;
DELETE FROM `smart_scripts` WHERE (`source_type`=0 AND `entryorguid`=29479);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(29479, 0, 0, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 55860, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Forager - On Aggro - Cast \'Shoveltusk Charge\''),
(29479, 0, 1, 0, 0, 0, 100, 0, 8000, 12000, 20000, 30000, 0, 0, 11, 32019, 32, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Forager - In Combat - Cast \'Gore\''),
(29479, 0, 2, 0, 1, 0, 100, 0, 60000, 90000, 60000, 90000, 0, 0, 80, 2947900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Forager - Out of Combat - Run Script (Eat)');
DELETE FROM `smart_scripts` WHERE (`source_type`=9 AND `entryorguid`=2947900);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2947900, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 16000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Forager - Actionlist - Pause Movement'),
(2947900, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 5, 7, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shoveltusk Forager - Actionlist - Play Emote 7');
