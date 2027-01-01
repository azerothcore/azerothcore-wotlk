-- DB update 2026_12_31_15 -> 2026_12_31_16
-- Borean Tundra: Wooly Mammoth and Wooly Rhino herds, rebuilt from sniffs
-- A Mammoth herd is 2 Wooly Mammoths and 3 Calves, a Rhino herd is a Matriarch and 4 Calves. One adult walks a fixed
-- loop (most loops rest ~28 s at both ends) and the others roam around it; the whole herd joins a fight. Bulls spawn
-- alone and wander ~20 yd. Four Rhino herds lie dead on the ground (Permanent Feign Death 29266).
-- CreateObject 2: seen spawning. 1: seen only later (4 herds: the earliest sighting, 5 Bulls: the sighting closest to
-- the middle of their wander area, and the 4 dead herds, which never respawn in view).

-- Existing spawns
UPDATE `creature` SET `position_x`=4491.641, `position_y`=4847.1807, `position_z`=26.580584, `orientation`=4.080218, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99236; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4445.8833, `position_y`=4885.018, `position_z`=24.69645, `orientation`=2.3689866, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99237; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4451.455, `position_y`=4907.843, `position_z`=25.41287, `orientation`=3.476931, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99238; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4364.4126, `position_y`=4856.357, `position_z`=25.096264, `orientation`=6.253897, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99239; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4366.7485, `position_y`=4920.387, `position_z`=26.768906, `orientation`=1.1658313, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99240; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4378.0527, `position_y`=4911.4653, `position_z`=27.58606, `orientation`=1.2726319, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99241; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4347.4185, `position_y`=4914.9272, `position_z`=25.49044, `orientation`=0.76271147, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99242; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4241.7573, `position_y`=5961.391, `position_z`=49.389835, `orientation`=0.9462346, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99244; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3774.5, `position_y`=5721.2, `position_z`=56.478, `orientation`=1.45446, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45942, `CreateObject`=1 WHERE `id`=24613 AND `guid`=99245; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3707.5608, `position_y`=5353.6626, `position_z`=37.119514, `orientation`=2.8738947, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99247; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3719.1711, `position_y`=5370.109, `position_z`=37.350376, `orientation`=3.5049102, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99248; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3718.079, `position_y`=5357.757, `position_z`=36.84367, `orientation`=3.1083694, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99249; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3805.994, `position_y`=5541.8438, `position_z`=41.88978, `orientation`=4.4018583, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99250; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3804.419, `position_y`=5475.2734, `position_z`=41.040447, `orientation`=4.094864, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99251; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3809.2466, `position_y`=5464.195, `position_z`=38.73336, `orientation`=3.6393032, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99252; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4229.0435, `position_y`=5972.268, `position_z`=48.634357, `orientation`=0.030264195, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99253; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4231.0083, `position_y`=5962.4683, `position_z`=49.995445, `orientation`=0.5012173, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99254; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4364.759, `position_y`=4866.1187, `position_z`=25.651125, `orientation`=5.6930165, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99255; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4372.3164, `position_y`=4869.1353, `position_z`=26.359613, `orientation`=5.2386584, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99256; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4481.7314, `position_y`=4850.434, `position_z`=25.456167, `orientation`=5.5329385, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99257; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4486.784, `position_y`=4849.694, `position_z`=25.706068, `orientation`=5.068162, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99258; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4467.042, `position_y`=4897.6235, `position_z`=25.97205, `orientation`=3.066319, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99259; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4175.998, `position_y`=5824.3516, `position_z`=63.10244, `orientation`=1.4019535, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99260; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4158.117, `position_y`=5820.1255, `position_z`=64.42206, `orientation`=1.0603762, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99261; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4187.602, `position_y`=5853.8784, `position_z`=63.84346, `orientation`=3.9795015, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99262; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3800.72, `position_y`=5748.2, `position_z`=66.0666, `orientation`=5.36041, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46368, `CreateObject`=1 WHERE `id`=24613 AND `guid`=99263; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3809.5442, `position_y`=5567.4785, `position_z`=46.045334, `orientation`=4.350876, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99264; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3811.8599, `position_y`=5553.18, `position_z`=43.824806, `orientation`=4.6104627, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99265; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3773.47, `position_y`=5715.53, `position_z`=55.9206, `orientation`=2.00176, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45942, `CreateObject`=1 WHERE `id`=24613 AND `guid`=99266; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3900.9604, `position_y`=5368.1914, `position_z`=23.813713, `orientation`=1.6213555, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99267; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3879.7275, `position_y`=5359.062, `position_z`=25.724745, `orientation`=0.9884832, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99268; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3574.4385, `position_y`=5215.3877, `position_z`=29.834166, `orientation`=2.546548, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99269; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3554.4758, `position_y`=5214.967, `position_z`=26.196018, `orientation`=0.35202563, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99270; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3570.7258, `position_y`=5208.509, `position_z`=29.4163, `orientation`=1.8208566, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99271; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3770.44, `position_y`=5211.12, `position_z`=25.6389, `orientation`=4.32043, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99272; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3759.03, `position_y`=5222.93, `position_z`=25.3607, `orientation`=4.77513, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99273; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3756.54, `position_y`=5206.33, `position_z`=26.6033, `orientation`=4.97016, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99274; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3685.94, `position_y`=5212.99, `position_z`=30.3447, `orientation`=5.65851, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99275; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3693.23, `position_y`=5197.68, `position_z`=25.4937, `orientation`=5.80727, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99276; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3699.38, `position_y`=5210.16, `position_z`=29.8963, `orientation`=5.04889, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99277; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3584.8914, `position_y`=5161.441, `position_z`=28.651846, `orientation`=4.564473, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99278; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3599.229, `position_y`=5174.3706, `position_z`=25.475542, `orientation`=4.017297, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99279; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3592.0803, `position_y`=5161.1123, `position_z`=28.366236, `orientation`=4.098427, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99280; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3703.2842, `position_y`=5150.3022, `position_z`=28.258608, `orientation`=4.108945, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99281; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3698.6885, `position_y`=5142.8384, `position_z`=29.025047, `orientation`=3.0506675, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99282; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3704.8179, `position_y`=5134.126, `position_z`=27.25711, `orientation`=2.8084192, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99283; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3479.544, `position_y`=5194.645, `position_z`=26.309341, `orientation`=1.5102053, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99284; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3501.721, `position_y`=5208.021, `position_z`=28.955866, `orientation`=2.716824, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99286; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3614.4443, `position_y`=5352.3125, `position_z`=32.45599, `orientation`=4.7994237, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99287; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3624.3835, `position_y`=5330.806, `position_z`=30.118055, `orientation`=2.854439, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99288; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3561.824, `position_y`=5292.466, `position_z`=27.296535, `orientation`=3.259089, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99289; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3553.8481, `position_y`=5312.919, `position_z`=26.340965, `orientation`=4.1718025, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99290; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3579.7637, `position_y`=5308.5664, `position_z`=25.420916, `orientation`=3.5810242, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99291; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3880.3552, `position_y`=5364.0015, `position_z`=24.713343, `orientation`=0.92123705, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99306; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4119.595, `position_y`=5469.6787, `position_z`=25.274748, `orientation`=5.7359796, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99313; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3826.049, `position_y`=5479.3643, `position_z`=40.051575, `orientation`=3.7554786, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99314; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3802.64, `position_y`=5757.02, `position_z`=67.4086, `orientation`=1.12679, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46368, `CreateObject`=1 WHERE `id`=24613 AND `guid`=99315; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3769.7, `position_y`=5719.35, `position_z`=57.609, `orientation`=2.24028, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45942, `CreateObject`=1 WHERE `id`=24613 AND `guid`=99316; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3801.74, `position_y`=5752.59, `position_z`=66.7687, `orientation`=0.335968, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46368, `CreateObject`=1 WHERE `id`=24613 AND `guid`=99317; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3307.3975, `position_y`=5441.3735, `position_z`=54.636406, `orientation`=1.5473574, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99318; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3323.2349, `position_y`=5457.3477, `position_z`=57.42308, `orientation`=2.444058, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99319; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3440.8892, `position_y`=5474.013, `position_z`=65.149635, `orientation`=2.2698448, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99320; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3423.7322, `position_y`=5473.0327, `position_z`=66.71485, `orientation`=1.5706743, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99321; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3351.73, `position_y`=5487.96, `position_z`=61.9083, `orientation`=5.3417, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46248, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99322; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3364.02, `position_y`=5475.78, `position_z`=62.7231, `orientation`=5.23188, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46248, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99323; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3479.0435, `position_y`=5305.9766, `position_z`=40.364655, `orientation`=4.95287, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99324; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3479.2302, `position_y`=5297.2397, `position_z`=39.63231, `orientation`=5.1231785, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99325; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3300.6082, `position_y`=5343.0728, `position_z`=42.414566, `orientation`=0.14010173, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99326; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3314.7483, `position_y`=5346.52, `position_z`=41.320015, `orientation`=0.036152374, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99327; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3318.5012, `position_y`=5466.0347, `position_z`=57.226337, `orientation`=2.7748656, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99329; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3378.44, `position_y`=5469.8, `position_z`=63.0425, `orientation`=4.51384, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46248, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99330; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4124.02, `position_y`=5482.699, `position_z`=27.240849, `orientation`=5.2201514, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99331; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4140.5415, `position_y`=5481.8633, `position_z`=25.9315, `orientation`=4.570354, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99332; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4031.3982, `position_y`=5534.3506, `position_z`=39.761833, `orientation`=4.616526, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99333; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4079.47, `position_y`=5567.07, `position_z`=36.6321, `orientation`=3.52699, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54901, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99334; -- Mammoth Calf
UPDATE `creature` SET `position_x`=4062.6, `position_y`=5563.92, `position_z`=37.8651, `orientation`=3.72662, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54901, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99335; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3321.421, `position_y`=5355.654, `position_z`=41.771038, `orientation`=5.405127, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99336; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3429.081, `position_y`=5453.523, `position_z`=61.984352, `orientation`=1.8730263, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24613 AND `guid`=99337; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3303.25, `position_y`=5274.42, `position_z`=37.4629, `orientation`=0.672437, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24613 AND `guid`=132642; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3335.666, `position_y`=5251.4, `position_z`=34.68533, `orientation`=1.3383553, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=132643; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3354.9978, `position_y`=5266.7812, `position_z`=34.928333, `orientation`=2.5367894, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24613 AND `guid`=132644; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3302.66, `position_y`=5275.89, `position_z`=37.4866, `orientation`=1.29295, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24613 AND `guid`=132645; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3299.6, `position_y`=5271.5, `position_z`=37.3334, `orientation`=3.63187, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24613 AND `guid`=132646; -- Mammoth Calf
UPDATE `creature` SET `position_x`=3788.593, `position_y`=5452.9746, `position_z`=34.47832, `orientation`=2.8402498, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99373; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=4270.81, `position_y`=5484.313, `position_z`=42.135395, `orientation`=1.9921165, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99374; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=4275.2983, `position_y`=5502.677, `position_z`=38.488174, `orientation`=4.472857, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99375; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=4250.064, `position_y`=5972.909, `position_z`=45.751316, `orientation`=0.36237976, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99376; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=4373.3037, `position_y`=4938.0283, `position_z`=26.846785, `orientation`=0.12932344, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99377; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=4353.362, `position_y`=4931.6265, `position_z`=25.849623, `orientation`=0.31083778, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99378; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=4430.0923, `position_y`=4900.4087, `position_z`=26.994713, `orientation`=5.871297, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99379; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=4445.4644, `position_y`=4901.041, `position_z`=25.18474, `orientation`=3.1827493, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99380; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=4380.005, `position_y`=4855.9, `position_z`=25.916866, `orientation`=0.57595867, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99381; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=4355.3564, `position_y`=4876.2446, `position_z`=25.570679, `orientation`=5.593074, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99382; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=4489.04, `position_y`=4843.6235, `position_z`=25.701815, `orientation`=2.391891, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99383; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=4485.1274, `position_y`=4845.258, `position_z`=25.382013, `orientation`=5.887374, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99384; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=4180.6025, `position_y`=5835.774, `position_z`=64.03463, `orientation`=3.3851507, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99385; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3788.22, `position_y`=5780.41, `position_z`=67.7426, `orientation`=2.02134, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=46368, `CreateObject`=1 WHERE `id`=24614 AND `guid`=99386; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3809.3694, `position_y`=5522.197, `position_z`=41.134773, `orientation`=2.275969, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99387; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3810.5735, `position_y`=5549.5806, `position_z`=43.157917, `orientation`=4.668318, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99388; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=4229.9644, `position_y`=5951.12, `position_z`=51.736725, `orientation`=0.82614964, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99389; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=4157.3374, `position_y`=5851.204, `position_z`=61.434917, `orientation`=5.721998, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99390; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3775.03, `position_y`=5241.38, `position_z`=27.8628, `orientation`=4.45468, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99392; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3761.18, `position_y`=5188.71, `position_z`=28.1029, `orientation`=3.02681, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99393; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3700.7722, `position_y`=5362.854, `position_z`=37.28443, `orientation`=3.48519, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99394; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3579.9668, `position_y`=5147.5767, `position_z`=25.975388, `orientation`=1.055892, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99395; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3604.9458, `position_y`=5154.7563, `position_z`=28.1912, `orientation`=3.4218037, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99396; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3714.14, `position_y`=5192.12, `position_z`=28.5303, `orientation`=1.48348, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99397; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3716.5498, `position_y`=5149.644, `position_z`=24.543678, `orientation`=3.4922667, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99398; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3480.9348, `position_y`=5217.4224, `position_z`=28.798815, `orientation`=3.067379, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99399; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3567.8254, `position_y`=5219.866, `position_z`=29.021946, `orientation`=5.125559, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99400; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3557.8337, `position_y`=5204.1943, `position_z`=27.707151, `orientation`=1.002569, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99401; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3616.1028, `position_y`=5333.252, `position_z`=29.673578, `orientation`=1.9833181, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99402; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3689.1875, `position_y`=5358.7085, `position_z`=37.031914, `orientation`=3.0759492, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99403; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3546.1348, `position_y`=5289.641, `position_z`=28.587912, `orientation`=3.099584, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99404; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3540.0422, `position_y`=5289.8945, `position_z`=28.902409, `orientation`=4.188381, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99405; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3491.0078, `position_y`=5201.435, `position_z`=26.053503, `orientation`=2.1331673, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99428; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3887.646, `position_y`=5373.372, `position_z`=23.625233, `orientation`=0.92773336, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99429; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3899.8716, `position_y`=5389.692, `position_z`=26.72854, `orientation`=0.90134895, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99430; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3703.39, `position_y`=5221.17, `position_z`=31.4302, `orientation`=4.60208, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99431; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3779.11, `position_y`=5712.62, `position_z`=54.1423, `orientation`=5.57657, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=45942, `CreateObject`=1 WHERE `id`=24614 AND `guid`=99432; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3777.67, `position_y`=5713.43, `position_z`=54.5347, `orientation`=0.163902, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45942, `CreateObject`=1 WHERE `id`=24614 AND `guid`=99433; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3807.72, `position_y`=5755.09, `position_z`=67.4985, `orientation`=0.532714, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46368, `CreateObject`=1 WHERE `id`=24614 AND `guid`=99434; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3308.0813, `position_y`=5470.0415, `position_z`=55.90294, `orientation`=1.1354458, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99435; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3318.2922, `position_y`=5444.3125, `position_z`=55.83646, `orientation`=1.948878, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99436; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3376.57, `position_y`=5453.84, `position_z`=60.635, `orientation`=4.24459, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=46248, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99437; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3422.4802, `position_y`=5484.654, `position_z`=69.080444, `orientation`=1.8997643, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99438; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3413.0325, `position_y`=5481.456, `position_z`=67.034355, `orientation`=0.32611328, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99439; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=4026.8328, `position_y`=5502.838, `position_z`=36.634872, `orientation`=2.4814916, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99440; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=4072.0234, `position_y`=5382.4497, `position_z`=29.08189, `orientation`=4.825904, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99441; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=4122.483, `position_y`=5454.7646, `position_z`=25.714275, `orientation`=0.27481347, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99442; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=4137.2476, `position_y`=5458.9233, `position_z`=27.480057, `orientation`=4.3886905, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99443; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=4048.11, `position_y`=5554.34, `position_z`=40.6654, `orientation`=4.75682, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=54901, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99444; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=4062.58, `position_y`=5544.84, `position_z`=39.4606, `orientation`=2.56057, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54901, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99445; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=3361.1, `position_y`=5464.38, `position_z`=61.2515, `orientation`=5.68509, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46248, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99446; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=4074.8079, `position_y`=5358.0815, `position_z`=27.20964, `orientation`=1.5582268, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=24614 AND `guid`=99447; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3298.67, `position_y`=5265.07, `position_z`=37.0295, `orientation`=4.38529, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24614 AND `guid`=132647; -- Wooly Mammoth (leader)
UPDATE `creature` SET `position_x`=3297.78, `position_y`=5274.08, `position_z`=37.4365, `orientation`=2.48023, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24614 AND `guid`=132648; -- Wooly Mammoth
UPDATE `creature` SET `position_x`=2196.65, `position_y`=6467, `position_z`=37.9017, `orientation`=1.90241, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=45772, `CreateObject`=1 WHERE `id`=25487 AND `guid`=109009; -- Wooly Rhino Matriarch (dead)
UPDATE `creature` SET `position_x`=2164.96, `position_y`=6299.88, `position_z`=55.617, `orientation`=4.04916, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25487 AND `guid`=109011; -- Wooly Rhino Matriarch (dead)
UPDATE `creature` SET `position_x`=2091.32, `position_y`=6313.99, `position_z`=60.9087, `orientation`=0.959931, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25487 AND `guid`=109012; -- Wooly Rhino Matriarch (dead)
UPDATE `creature` SET `position_x`=2250.3354, `position_y`=5720.0044, `position_z`=58.683395, `orientation`=0.3131403, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109036; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2182.1597, `position_y`=5781.511, `position_z`=64.20555, `orientation`=6.2701674, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109038; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2019.2343, `position_y`=6013.7573, `position_z`=42.63054, `orientation`=2.8463955, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109044; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2091.9036, `position_y`=5809.9775, `position_z`=52.13041, `orientation`=5.4064083, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109070; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2054.8801, `position_y`=5748.9585, `position_z`=41.802616, `orientation`=1.7634035, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109071; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=3321.0876, `position_y`=5881.1216, `position_z`=84.65118, `orientation`=5.0409093, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109086; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=3333.941, `position_y`=5983.1313, `position_z`=76.401054, `orientation`=5.60429, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109088; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=3218.7139, `position_y`=6097.4697, `position_z`=70.54841, `orientation`=5.8239045, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109111; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=3224.0837, `position_y`=6192.768, `position_z`=71.12478, `orientation`=0.29453668, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109113; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=3314.2144, `position_y`=6042.1304, `position_z`=75.76161, `orientation`=4.8241787, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109114; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=3278.237, `position_y`=6084.1943, `position_z`=76.62482, `orientation`=0.825248, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109115; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2383.83, `position_y`=6230.66, `position_z`=51.3939, `orientation`=4.60669, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=45854, `CreateObject`=1 WHERE `id`=25487 AND `guid`=109116; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2251.3997, `position_y`=6280.735, `position_z`=48.753536, `orientation`=0.91378593, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109117; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=3356.03, `position_y`=5912.72, `position_z`=79.7328, `orientation`=1.95599, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109118; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=3250.49, `position_y`=5906.01, `position_z`=93.7897, `orientation`=1.47166, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109119; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2016.7645, `position_y`=6143.4395, `position_z`=33.56857, `orientation`=1.581614, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109120; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2166.1086, `position_y`=5878.4106, `position_z`=62.44458, `orientation`=1.8461415, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109125; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2066.3171, `position_y`=5900.3105, `position_z`=47.981136, `orientation`=2.5288067, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109126; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2168.1272, `position_y`=5965.8813, `position_z`=60.985756, `orientation`=1.175063, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109127; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2157.5867, `position_y`=6054.055, `position_z`=56.646557, `orientation`=3.5292342, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109128; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2185.9604, `position_y`=6218.369, `position_z`=57.260918, `orientation`=1.7204145, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109129; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2104.7698, `position_y`=6248.5415, `position_z`=49.982506, `orientation`=3.7965255, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109131; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2082.5452, `position_y`=6183.9697, `position_z`=45.193367, `orientation`=0.43438554, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109132; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2275.6973, `position_y`=5623.4897, `position_z`=39.452103, `orientation`=1.7630174, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109133; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2067.6787, `position_y`=6116.0254, `position_z`=46.506256, `orientation`=4.612623, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109134; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2000.2227, `position_y`=6080.724, `position_z`=36.303432, `orientation`=0.19662929, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109135; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2074.5354, `position_y`=6055.075, `position_z`=46.209732, `orientation`=6.0043497, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109137; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=3247.957, `position_y`=6019.5356, `position_z`=82.53623, `orientation`=1.0201646, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25487 AND `guid`=109138; -- Wooly Rhino Matriarch (leader)
UPDATE `creature` SET `position_x`=2205.6, `position_y`=6417.19, `position_z`=45.5775, `orientation`=2.00713, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109162; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2156.88, `position_y`=6414.32, `position_z`=44.9489, `orientation`=2.33874, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=45772, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109163; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2169.86, `position_y`=6454.94, `position_z`=35.1515, `orientation`=5.70723, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=45772, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109164; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2198.31, `position_y`=6398.54, `position_z`=46.1948, `orientation`=5.27089, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109165; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2180.78, `position_y`=6322.73, `position_z`=51.8135, `orientation`=4.18879, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109170; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2190.44, `position_y`=6290.35, `position_z`=51.7225, `orientation`=4.03171, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109171; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2158.58, `position_y`=6320.36, `position_z`=54.0431, `orientation`=4.03171, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109172; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2149.46, `position_y`=6292.6, `position_z`=57.7995, `orientation`=0.750492, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109173; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2102.74, `position_y`=6320.29, `position_z`=60.8094, `orientation`=6.07375, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109174; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2096.15, `position_y`=6300.25, `position_z`=57.9113, `orientation`=2.04204, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109175; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2088.34, `position_y`=6324.28, `position_z`=61.2834, `orientation`=5.93412, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109176; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2086.08, `position_y`=6318.29, `position_z`=60.9067, `orientation`=3.14159, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `unit_flags`=537166080, `dynamicflags`=32, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109177; -- Wooly Rhino Calf (dead)
UPDATE `creature` SET `position_x`=2235.1147, `position_y`=5725.8604, `position_z`=59.69903, `orientation`=5.915879, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109238; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2253.497, `position_y`=5648.2236, `position_z`=45.080242, `orientation`=5.4293823, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109251; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2187.8184, `position_y`=5773.8477, `position_z`=64.96428, `orientation`=2.2064853, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109276; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2201.7192, `position_y`=5770.4277, `position_z`=66.64406, `orientation`=2.6259587, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109277; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2190.8525, `position_y`=5790.747, `position_z`=65.411736, `orientation`=3.9571261, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109278; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2191.452, `position_y`=5764.8296, `position_z`=64.72079, `orientation`=2.07897, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109279; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2096.1165, `position_y`=5791.935, `position_z`=55.035435, `orientation`=1.8004403, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109310; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2090.347, `position_y`=5823.1943, `position_z`=51.360165, `orientation`=4.8297596, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109311; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2080.543, `position_y`=5816.5547, `position_z`=48.919994, `orientation`=5.758345, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109312; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2084.1855, `position_y`=5790.8735, `position_z`=52.76499, `orientation`=1.1870222, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109313; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2039.9323, `position_y`=5752.79, `position_z`=38.447487, `orientation`=5.978728, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109314; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2045.1667, `position_y`=5742.286, `position_z`=41.169773, `orientation`=0.5270199, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109315; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2052.2402, `position_y`=5759.5537, `position_z`=41.453213, `orientation`=4.95287, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109316; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2058.339, `position_y`=5738.892, `position_z`=44.36899, `orientation`=1.9144772, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109317; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2254.9368, `position_y`=5737.031, `position_z`=64.68991, `orientation`=4.4487057, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109318; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2262.9353, `position_y`=5718.23, `position_z`=59.78744, `orientation`=3.0014908, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109329; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3249.6184, `position_y`=6041.721, `position_z`=79.84644, `orientation`=4.6191535, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109332; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3328.4795, `position_y`=5858.331, `position_z`=79.92418, `orientation`=1.8845173, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109340; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3331.0898, `position_y`=5871.351, `position_z`=81.78992, `orientation`=2.3684502, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109341; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3313.6216, `position_y`=5860.1714, `position_z`=81.65313, `orientation`=1.2286594, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109342; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3336.2876, `position_y`=5861.265, `position_z`=79.29865, `orientation`=2.2238712, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109343; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3330.2256, `position_y`=6005.474, `position_z`=74.643135, `orientation`=4.877297, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109344; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3203.878, `position_y`=6107.901, `position_z`=68.721985, `orientation`=5.662142, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109371; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3242.451, `position_y`=6089.867, `position_z`=74.208206, `orientation`=6.126247, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109372; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3223.025, `position_y`=6103.99, `position_z`=70.237465, `orientation`=4.008937, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109373; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3211.3208, `position_y`=6111.7476, `position_z`=68.84414, `orientation`=5.153323, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109374; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3217.7568, `position_y`=6206.368, `position_z`=72.68343, `orientation`=5.1480722, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109375; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3235.0574, `position_y`=6201.118, `position_z`=69.21392, `orientation`=3.7919297, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109376; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3232.6892, `position_y`=6180.2217, `position_z`=70.26592, `orientation`=2.1720772, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109377; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3212.1738, `position_y`=6180.9897, `position_z`=70.34417, `orientation`=0.7798734, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109378; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3252.2522, `position_y`=6084.625, `position_z`=75.468216, `orientation`=6.2665834, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109379; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3264.0427, `position_y`=6092.989, `position_z`=75.9249, `orientation`=5.7284713, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109380; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3216.85, `position_y`=6122.918, `position_z`=68.30542, `orientation`=4.752446, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109381; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2380.57, `position_y`=6228.19, `position_z`=50.3361, `orientation`=3.14275, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45854, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109386; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2379.75, `position_y`=6229.97, `position_z`=50.8185, `orientation`=4.4625, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45854, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109387; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2381.83, `position_y`=6232.84, `position_z`=51.7219, `orientation`=5.47156, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45854, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109388; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2381.83, `position_y`=6229.73, `position_z`=50.8571, `orientation`=5.03353, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45854, `CreateObject`=1 WHERE `id`=25488 AND `guid`=109389; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2252.9028, `position_y`=6305.419, `position_z`=51.131134, `orientation`=4.651582, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109391; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2274.3555, `position_y`=6283.1553, `position_z`=51.79378, `orientation`=3.2463164, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109392; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2270.3003, `position_y`=6308.866, `position_z`=51.234783, `orientation`=4.1208653, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109393; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2248.5488, `position_y`=6314.2046, `position_z`=49.857185, `orientation`=4.7975187, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109394; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3348.04, `position_y`=5926.55, `position_z`=81.4309, `orientation`=5.23717, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109395; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3351.1, `position_y`=5927.84, `position_z`=81.0404, `orientation`=5.02785, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109396; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3326.06, `position_y`=5919.11, `position_z`=84.3849, `orientation`=6.07281, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109397; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3336.73, `position_y`=5911.87, `position_z`=81.4456, `orientation`=0.0444369, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109398; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3275.5, `position_y`=5901.05, `position_z`=90.6122, `orientation`=2.94614, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109399; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3268.98, `position_y`=5911.24, `position_z`=90.2698, `orientation`=3.41684, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109400; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3263.68, `position_y`=5892.27, `position_z`=92.331, `orientation`=2.33566, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109401; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3331.8958, `position_y`=5995.9404, `position_z`=76.17796, `orientation`=4.8711553, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109413; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2027.0332, `position_y`=6139.473, `position_z`=38.72962, `orientation`=2.7733316, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109414; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2027.2798, `position_y`=6157.946, `position_z`=36.601223, `orientation`=4.084992, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109415; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2012.8068, `position_y`=6145.548, `position_z`=31.673285, `orientation`=5.798954, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109416; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2019.0801, `position_y`=6156.6953, `position_z`=33.396275, `orientation`=4.5396967, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109417; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2184.3606, `position_y`=5892.241, `position_z`=65.371216, `orientation`=3.7900567, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109419; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2152.3655, `position_y`=5869.835, `position_z`=58.66551, `orientation`=0.5576678, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109420; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2186.2524, `position_y`=5878.098, `position_z`=65.89377, `orientation`=3.125969, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109421; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2163.337, `position_y`=5889.738, `position_z`=61.874737, `orientation`=4.9519215, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109422; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2080.3608, `position_y`=5909.598, `position_z`=50.581745, `orientation`=3.7262435, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109423; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2081.2903, `position_y`=5891.8657, `position_z`=50.43336, `orientation`=2.628412, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109424; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2062.0625, `position_y`=5912.6445, `position_z`=47.29563, `orientation`=5.0446396, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109425; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2053.76, `position_y`=5889.963, `position_z`=46.085846, `orientation`=0.6893126, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109426; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2163.148, `position_y`=5976.9233, `position_z`=59.822098, `orientation`=5.135866, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109427; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2183.545, `position_y`=5959.154, `position_z`=60.669907, `orientation`=2.7301672, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109428; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2154.1543, `position_y`=5962.7163, `position_z`=60.17133, `orientation`=0.2228508, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109429; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2181.235, `position_y`=5978.5054, `position_z`=60.72508, `orientation`=3.9076564, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109430; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2161.3257, `position_y`=6036.5435, `position_z`=55.36714, `orientation`=1.7812868, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109431; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2153.2087, `position_y`=6063.087, `position_z`=54.69459, `orientation`=5.164461, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109432; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2172.467, `position_y`=6058.9526, `position_z`=54.775497, `orientation`=3.4595594, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109433; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2161.6338, `position_y`=6021.676, `position_z`=55.475624, `orientation`=1.6951648, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109434; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2174.99, `position_y`=6221.344, `position_z`=56.280357, `orientation`=6.0181007, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109435; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2194.97, `position_y`=6227.3545, `position_z`=57.44828, `orientation`=3.925648, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109436; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2174.9531, `position_y`=6211.584, `position_z`=56.45705, `orientation`=0.55197483, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109437; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2182.8015, `position_y`=6203.4067, `position_z`=57.094067, `orientation`=1.3627496, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109438; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2088.8904, `position_y`=6229.028, `position_z`=43.5296, `orientation`=0.8873185, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109439; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2098.0156, `position_y`=6243.08, `position_z`=46.34404, `orientation`=0.68023205, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109440; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2098.9387, `position_y`=6224.5356, `position_z`=47.82142, `orientation`=1.3323345, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109441; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2076.1917, `position_y`=6185.8735, `position_z`=43.401764, `orientation`=5.891623, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109442; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2109.3767, `position_y`=6229.339, `position_z`=50.181076, `orientation`=1.8062738, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109443; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2078.9348, `position_y`=6169.3203, `position_z`=45.17152, `orientation`=1.3772306, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109444; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2061.7102, `position_y`=6161.957, `position_z`=44.71549, `orientation`=0.8242698, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109445; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2072.8032, `position_y`=6176.5835, `position_z`=43.975636, `orientation`=0.66635317, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109446; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2233.4338, `position_y`=5736.987, `position_z`=61.450073, `orientation`=5.4950247, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109447; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2255.253, `position_y`=5623.7236, `position_z`=38.911182, `orientation`=6.2274704, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109448; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2252.1687, `position_y`=5637.987, `position_z`=43.10316, `orientation`=5.7065644, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109449; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2263.1453, `position_y`=5640.1313, `position_z`=43.529495, `orientation`=5.339678, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109450; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2060.0183, `position_y`=6101.021, `position_z`=47.16549, `orientation`=1.1181736, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109451; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2054.343, `position_y`=6107.6816, `position_z`=45.46465, `orientation`=0.60560644, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109452; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2058.057, `position_y`=6116.08, `position_z`=45.121178, `orientation`=0.09092507, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109453; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2072.508, `position_y`=6106.521, `position_z`=47.950798, `orientation`=1.9964544, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109454; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2013.5522, `position_y`=6090.4443, `position_z`=39.665485, `orientation`=3.7499177, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109455; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2012.5743, `position_y`=6076.082, `position_z`=39.279255, `orientation`=2.816444, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109456; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=1993.5338, `position_y`=6088.0156, `position_z`=35.552856, `orientation`=5.3717184, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109457; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2007.6172, `position_y`=6090.3545, `position_z`=38.423798, `orientation`=4.0106483, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109458; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2023.7665, `position_y`=6025.61, `position_z`=42.62048, `orientation`=4.4208803, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109459; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2012.6986, `position_y`=6026.223, `position_z`=39.246723, `orientation`=5.240253, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109460; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2026.7866, `position_y`=6014.6436, `position_z`=43.596466, `orientation`=3.3133235, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109461; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2015.7758, `position_y`=6041.675, `position_z`=38.977654, `orientation`=4.8653355, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109462; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2068.4917, `position_y`=6061.527, `position_z`=43.961308, `orientation`=5.41413, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109463; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2078.9473, `position_y`=6061.3633, `position_z`=46.545525, `orientation`=4.0043983, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109464; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2078.2483, `position_y`=6048.3213, `position_z`=48.614872, `orientation`=2.1433656, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109465; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2060.543, `position_y`=6055.045, `position_z`=43.219086, `orientation`=0.019528767, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109466; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3251.7063, `position_y`=6020.9434, `position_z`=82.066086, `orientation`=0.5998846, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109467; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3235.5034, `position_y`=6030.068, `position_z`=80.63093, `orientation`=5.5254045, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109468; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3260.6877, `position_y`=6073.988, `position_z`=75.9559, `orientation`=0.52678114, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109469; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3289.9143, `position_y`=5955.706, `position_z`=81.46724, `orientation`=2.9905772, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109470; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=3271.1772, `position_y`=5951.6763, `position_z`=85.193245, `orientation`=0.4431175, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25488 AND `guid`=109471; -- Wooly Rhino Calf
UPDATE `creature` SET `position_x`=2208.2522, `position_y`=5752.513, `position_z`=64.081245, `orientation`=6.1988745, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109553; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2025.58, `position_y`=5697.27, `position_z`=42.0741, `orientation`=5.121, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=49345, `CreateObject`=1 WHERE `id`=25489 AND `guid`=109588; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2303.5232, `position_y`=5708.874, `position_z`=59.151962, `orientation`=0.14027661, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109589; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2104.744, `position_y`=5740.296, `position_z`=52.85072, `orientation`=5.620343, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109590; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2411.48, `position_y`=6239.94, `position_z`=54.1259, `orientation`=4.13008, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=45772, `CreateObject`=1 WHERE `id`=25489 AND `guid`=109600; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2254.2327, `position_y`=6345.9033, `position_z`=49.93407, `orientation`=2.0431771, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109604; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2287.0044, `position_y`=6283.741, `position_z`=52.254528, `orientation`=3.7604327, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109605; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2224.9348, `position_y`=5638.156, `position_z`=39.572212, `orientation`=2.2273853, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109613; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2526.4111, `position_y`=6298.672, `position_z`=78.37024, `orientation`=2.9767652, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109616; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2059.1116, `position_y`=5798.8604, `position_z`=44.042282, `orientation`=0.4946691, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109617; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=3300.9722, `position_y`=5917.1074, `position_z`=87.292366, `orientation`=3.566954, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109618; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=3345.8157, `position_y`=5970.853, `position_z`=74.85608, `orientation`=4.007151, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109619; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2062.9983, `position_y`=5889.065, `position_z`=47.21131, `orientation`=3.6826446, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109620; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2189.3564, `position_y`=5923.7676, `position_z`=61.567757, `orientation`=0.7197487, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109621; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2157.845, `position_y`=6202.6313, `position_z`=54.34009, `orientation`=5.9257927, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109622; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2036.0189, `position_y`=6170.71, `position_z`=39.593952, `orientation`=0.44313484, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109623; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=2032.8856, `position_y`=6059.701, `position_z`=42.541042, `orientation`=5.1869535, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109624; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=3279.5952, `position_y`=6054.636, `position_z`=79.142044, `orientation`=0.0015110294, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25489 AND `guid`=109625; -- Wooly Rhino Bull
UPDATE `creature` SET `position_x`=3689.56, `position_y`=5372.17, `position_z`=36.1536, `orientation`=1.92157, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109046; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3771.29, `position_y`=5733.2, `position_z`=59.7503, `orientation`=0.696238, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=53622, `CreateObject`=1 WHERE `id`=25743 AND `guid`=109064; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3766.83, `position_y`=5280.06, `position_z`=30.4368, `orientation`=4.64018, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109085; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3789.91, `position_y`=5638.17, `position_z`=49.8704, `orientation`=3.54841, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=50664, `CreateObject`=1 WHERE `id`=25743 AND `guid`=109087; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3658.83, `position_y`=5202.16, `position_z`=27.4944, `orientation`=0.366519, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109089; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3832.3801, `position_y`=5496.354, `position_z`=40.161472, `orientation`=1.0494655, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109090; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=4102.927, `position_y`=5537.5327, `position_z`=31.666346, `orientation`=0.46583098, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109121; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3466.83, `position_y`=5278.9, `position_z`=36.1546, `orientation`=0.254689, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=50250, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109122; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3521.3, `position_y`=5207.23, `position_z`=29.6116, `orientation`=1.46219, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109123; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=4029.1335, `position_y`=5473.1274, `position_z`=33.04534, `orientation`=3.6892161, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=70783, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109124; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3792.45, `position_y`=5808.77, `position_z`=67.6499, `orientation`=5.47343, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=25743 AND `guid`=109130; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3840.33, `position_y`=5373.19, `position_z`=24.3972, `orientation`=0.683559, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109136; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3336.75, `position_y`=5437.92, `position_z`=55.4148, `orientation`=5.82576, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109139; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3349.1428, `position_y`=5513.444, `position_z`=59.212776, `orientation`=1.727312, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109140; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3412.74, `position_y`=5445.97, `position_z`=60.3997, `orientation`=1.22629, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109141; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3293.8208, `position_y`=5362.1704, `position_z`=42.036377, `orientation`=4.9692154, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25743 AND `guid`=109142; -- Wooly Mammoth Bull
UPDATE `creature` SET `position_x`=3025.1028, `position_y`=5439.921, `position_z`=58.85527, `orientation`=2.3859253, `spawntimesecs`=300, `wander_distance`=20, `MovementType`=1, `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25743 AND `guid`=132779; -- Wooly Mammoth Bull

-- Missing spawns
DELETE FROM `creature` WHERE `id`=24613 AND `guid` IN (16198, 16199, 16201, 16206, 16223, 25792, 25793, 25954, 25957, 25997, 26009, 26192, 26193, 26194, 26195, 26208, 26232, 26233, 26579);
DELETE FROM `creature` WHERE `id`=24614 AND `guid` IN (16202, 16203, 16204, 16205, 16221, 16222, 16225, 25791, 25794, 25795, 25796, 25970, 26214, 26231);
DELETE FROM `creature` WHERE `id`=25487 AND `guid` IN (1552, 1742, 2090, 6439, 7727, 12410, 12580, 12714, 12782, 12856, 13418, 15014, 26580, 34025, 34030, 38511);
DELETE FROM `creature` WHERE `id`=25488 AND `guid` IN (1555, 1557, 1561, 1723, 1886, 2032, 2070, 2080, 2093, 3453, 3641, 6090, 6519, 6520, 6747, 7400, 7987, 9411, 10997, 12396, 12455, 12456, 12467, 12579, 12581, 12595, 12597, 12598, 12715, 12716, 12718, 12781, 12818, 12833, 12834, 12835, 12853, 12854, 12855, 12857, 12858, 12892, 12894, 13236, 13255, 13316, 13393, 13429, 13774, 14147, 14856, 14869, 15013, 15015, 15016, 16192, 16193, 16194, 16195, 16196, 16197, 26581, 26582, 26583, 28458, 34026, 34031, 34038, 34055, 38476);
DELETE FROM `creature` WHERE `id`=25489 AND `guid` IN (28649, 28786, 28800, 29060, 29061, 29096, 29099, 29117, 29119, 29395);
DELETE FROM `creature` WHERE `id`=25743 AND `guid` IN (32076, 34024);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(1552, 25487, 571, 0, 0, 1, 1, 0, 2035, 5949.11, 45.1462, 3.47166, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 45770, 2, NULL), -- Wooly Rhino Matriarch (leader)
(1555, 25488, 571, 0, 0, 1, 1, 0, 2021.54, 5947.63, 42.6916, 0.109586, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 45770, 2, NULL), -- Wooly Rhino Calf
(1557, 25488, 571, 0, 0, 1, 1, 0, 2033.79, 5951.01, 45.0353, 5.27927, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 45770, 2, NULL), -- Wooly Rhino Calf
(1561, 25488, 571, 0, 0, 1, 1, 0, 2036.42, 5952.7, 45.4753, 4.33381, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 45770, 2, NULL), -- Wooly Rhino Calf
(1723, 25488, 571, 0, 0, 1, 1, 0, 2042.86, 5947.6, 46.2753, 2.9509, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 45770, 2, NULL), -- Wooly Rhino Calf
(1742, 25487, 571, 0, 0, 1, 1, 0, 3049.73, 6081.28, 128.932, 1.30903, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 51739, 2, NULL), -- Wooly Rhino Matriarch (leader)
(1886, 25488, 571, 0, 0, 1, 1, 0, 3032.42, 6074.4, 132.594, 0.377605, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 51739, 2, NULL), -- Wooly Rhino Calf
(2032, 25488, 571, 0, 0, 1, 1, 0, 3041.1, 6090.69, 133.755, 5.45476, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 51739, 2, NULL), -- Wooly Rhino Calf
(2070, 25488, 571, 0, 0, 1, 1, 0, 3047.4, 6056.32, 122.22, 1.4781, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 51739, 2, NULL), -- Wooly Rhino Calf
(2080, 25488, 571, 0, 0, 1, 1, 0, 3056.46, 6084.32, 126.659, 3.56653, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 51739, 2, NULL), -- Wooly Rhino Calf
(2090, 25487, 571, 0, 0, 1, 1, 0, 3081.705, 6017.0527, 112.92984, 3.0034254, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Matriarch (leader)
(2093, 25488, 571, 0, 0, 1, 1, 0, 3077.8218, 6020.433, 114.20587, 5.654533, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(3453, 25488, 571, 0, 0, 1, 1, 0, 3080.084, 6023.79, 114.94803, 5.0696735, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(3641, 25488, 571, 0, 0, 1, 1, 0, 3089.56, 6024.202, 114.597206, 3.953228, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(6090, 25488, 571, 0, 0, 1, 1, 0, 3089.7576, 6009.522, 111.073395, 2.33686, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(6439, 25487, 571, 0, 0, 1, 1, 0, 3051.49, 5950.9, 106.71, 1.44165, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 54261, 2, NULL), -- Wooly Rhino Matriarch (leader)
(6519, 25488, 571, 0, 0, 1, 1, 0, 3050.82, 5957.72, 108.084, 4.80943, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Wooly Rhino Calf
(6520, 25488, 571, 0, 0, 1, 1, 0, 3058.56, 5963.99, 108.418, 4.21675, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Wooly Rhino Calf
(6747, 25488, 571, 0, 0, 1, 1, 0, 3059.71, 5943.4, 103.735, 2.4021, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Wooly Rhino Calf
(7400, 25488, 571, 0, 0, 1, 1, 0, 3063.63, 5952.99, 104.812, 3.31234, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 54261, 2, NULL), -- Wooly Rhino Calf
(7727, 25487, 571, 0, 0, 1, 1, 0, 3067.37, 5900.37, 98.4221, 6.22551, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 53622, 2, NULL), -- Wooly Rhino Matriarch (leader)
(7987, 25488, 571, 0, 0, 1, 1, 0, 3062.02, 5905.61, 100.186, 5.50763, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 53622, 2, NULL), -- Wooly Rhino Calf
(9411, 25488, 571, 0, 0, 1, 1, 0, 3069.14, 5914.69, 98.2988, 4.59003, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 53622, 2, NULL), -- Wooly Rhino Calf
(10997, 25488, 571, 0, 0, 1, 1, 0, 3074.35, 5891.72, 97.1886, 2.25019, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 53622, 2, NULL), -- Wooly Rhino Calf
(12396, 25488, 571, 0, 0, 1, 1, 0, 3076.32, 5909.69, 96.8511, 3.94735, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 53622, 2, NULL), -- Wooly Rhino Calf
(12410, 25487, 571, 0, 0, 1, 1, 0, 3063.4368, 5831.946, 90.69238, 0.6698622, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Matriarch (leader)
(12455, 25488, 571, 0, 0, 1, 1, 0, 3064.9502, 5823.398, 89.018135, 1.8458749, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12456, 25488, 571, 0, 0, 1, 1, 0, 3072.0305, 5840.2983, 91.9446, 3.904895, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12467, 25488, 571, 0, 0, 1, 1, 0, 3074.771, 5824.097, 87.809235, 2.5996654, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12579, 25488, 571, 0, 0, 1, 1, 0, 3086.8408, 5834.957, 89.3885, 3.289368, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12580, 25487, 571, 0, 0, 1, 1, 0, 3085.892, 6081.55, 119.90584, 3.4747663, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Matriarch (leader)
(12581, 25488, 571, 0, 0, 1, 1, 0, 3089.0767, 6073.5776, 120.44558, 1.8419582, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12595, 25488, 571, 0, 0, 1, 1, 0, 3094.3518, 6092.0703, 120.365814, 4.074227, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12597, 25488, 571, 0, 0, 1, 1, 0, 3096.4153, 6070.641, 119.96846, 2.280164, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12598, 25488, 571, 0, 0, 1, 1, 0, 3099.6064, 6083.5034, 119.90135, 3.2688541, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12714, 25487, 571, 0, 0, 1, 1, 0, 3119.177, 5953.812, 95.69223, 0.049957365, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Matriarch (leader)
(12715, 25488, 571, 0, 0, 1, 1, 0, 3127.1487, 5930.6504, 89.40599, 1.9021233, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12716, 25488, 571, 0, 0, 1, 1, 0, 3128.7812, 5939.714, 90.19802, 2.169362, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12718, 25488, 571, 0, 0, 1, 1, 0, 3137.5276, 5965.1543, 96.20448, 3.6949115, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12781, 25488, 571, 0, 0, 1, 1, 0, 3140.1108, 5952.859, 94.14136, 3.0956817, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12782, 25487, 571, 0, 0, 1, 1, 0, 3129.5542, 5862.1323, 95.20509, 0.99333084, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Matriarch (leader)
(12818, 25488, 571, 0, 0, 1, 1, 0, 3127.7083, 5875.0615, 96.6139, 4.854364, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12833, 25488, 571, 0, 0, 1, 1, 0, 3136.7456, 5870.46, 96.02291, 4.000359, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12834, 25488, 571, 0, 0, 1, 1, 0, 3140.0127, 5872.474, 95.98841, 3.921466, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12835, 25488, 571, 0, 0, 1, 1, 0, 3143.3958, 5859.5415, 93.21819, 2.9561472, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(34025, 25487, 571, 0, 0, 1, 1, 0, 3162.5322, 5922.5454, 95.2616, 1.0395904, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Matriarch (leader)
(34026, 25488, 571, 0, 0, 1, 1, 0, 3166.9246, 5936.801, 95.97725, 4.413511, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12853, 25488, 571, 0, 0, 1, 1, 0, 3173.7798, 5936.571, 96.486496, 4.0365524, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12854, 25488, 571, 0, 0, 1, 1, 0, 3174.4465, 5921.0415, 96.91291, 3.0162687, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12855, 25488, 571, 0, 0, 1, 1, 0, 3182.1125, 5920.48, 97.77884, 3.036869, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12856, 25487, 571, 0, 0, 1, 1, 0, 3180.4011, 5861.4395, 94.935776, 3.2878513, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Matriarch (leader)
(12857, 25488, 571, 0, 0, 1, 1, 0, 3178.388, 5880.4106, 97.9083, 4.8180842, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12858, 25488, 571, 0, 0, 1, 1, 0, 3185.4138, 5847.0947, 90.2421, 1.9070565, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12892, 25488, 571, 0, 0, 1, 1, 0, 3186.709, 5872.3857, 97.39573, 4.189729, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(12894, 25488, 571, 0, 0, 1, 1, 0, 3190.218, 5859.8745, 94.620316, 2.9833963, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(34030, 25487, 571, 0, 0, 1, 1, 0, 3183.7778, 5978.219, 93.95334, 4.832469, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Matriarch (leader)
(34031, 25488, 571, 0, 0, 1, 1, 0, 3178.0906, 6000.634, 87.8503, 4.960919, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(34038, 25488, 571, 0, 0, 1, 1, 0, 3192.8938, 6004.224, 85.00547, 4.3748846, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(34055, 25488, 571, 0, 0, 1, 1, 0, 3203.4282, 5989.6167, 90.39923, 3.6672778, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(38476, 25488, 571, 0, 0, 1, 1, 0, 3210.9631, 6005.112, 87.18537, 3.9215806, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(38511, 25487, 571, 0, 0, 1, 1, 0, 3214, 5886.94, 97.1019, 3.40337, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 49345, 2, NULL), -- Wooly Rhino Matriarch (leader)
(13236, 25488, 571, 0, 0, 1, 1, 0, 3211.39, 5902.83, 98.1537, 4.87521, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 49345, 2, NULL), -- Wooly Rhino Calf
(13255, 25488, 571, 0, 0, 1, 1, 0, 3220.36, 5900.69, 97.4766, 4.27944, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 49345, 2, NULL), -- Wooly Rhino Calf
(13316, 25488, 571, 0, 0, 1, 1, 0, 3228.64, 5875.57, 95.4262, 2.48157, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 49345, 2, NULL), -- Wooly Rhino Calf
(13393, 25488, 571, 0, 0, 1, 1, 0, 3229.82, 5888.29, 96.188, 3.22678, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 49345, 2, NULL), -- Wooly Rhino Calf
(13418, 25487, 571, 0, 0, 1, 1, 0, 3219.0903, 5951.106, 91.092094, 3.8959022, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Matriarch (leader)
(13429, 25488, 571, 0, 0, 1, 1, 0, 3227.7234, 5944.2817, 91.54407, 2.388664, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(13774, 25488, 571, 0, 0, 1, 1, 0, 3233.1648, 5941.4526, 91.822815, 2.4863734, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(14147, 25488, 571, 0, 0, 1, 1, 0, 3234.134, 5962.072, 87.3322, 3.7653623, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(14856, 25488, 571, 0, 0, 1, 1, 0, 3239.6868, 5952.508, 89.037834, 3.1796975, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(14869, 25488, 571, 0, 0, 1, 1, 0, 3222.5479, 6022.295, 83.55159, 6.1411505, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(15013, 25488, 571, 0, 0, 1, 1, 0, 3277.49, 5890.06, 90.1619, 2.6081, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 49345, 2, NULL), -- Wooly Rhino Calf
(15014, 25487, 571, 0, 0, 1, 1, 0, 3281.3708, 5957.386, 82.0731, 2.5760612, 300, 0, 0, 6986, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Matriarch (leader)
(15015, 25488, 571, 0, 0, 1, 1, 0, 3280.7693, 5979.127, 84.30413, 4.774951, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(15016, 25488, 571, 0, 0, 1, 1, 0, 3295.7437, 5973.0728, 83.63989, 4.014334, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(16192, 25488, 571, 0, 0, 1, 1, 0, 3297.9453, 6044.8022, 78.155464, 6.1205263, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(16193, 25488, 571, 0, 0, 1, 1, 0, 3299.707, 6035.3975, 76.53591, 0.43438554, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(16194, 25488, 571, 0, 0, 1, 1, 0, 3312.0796, 6052.304, 76.23052, 4.88412, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(16195, 25488, 571, 0, 0, 1, 1, 0, 3327.7114, 6053.9062, 71.98052, 4.13847, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(16196, 25488, 571, 0, 0, 1, 1, 0, 3324.732, 5987.134, 78.35734, 5.8734865, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(16197, 25488, 571, 0, 0, 1, 1, 0, 3340.9834, 5991.3213, 74.17271, 4.001644, 300, 0, 0, 3728, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Calf
(16198, 24613, 571, 0, 0, 1, 1, 0, 3177.36, 5429.91, 56.3368, 5.89125, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Mammoth Calf
(16199, 24613, 571, 0, 0, 1, 1, 0, 3189.12, 5423.25, 55.8405, 5.98677, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Mammoth Calf
(16201, 24613, 571, 0, 0, 1, 1, 0, 3189.88, 5434.32, 54.3432, 5.67944, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Mammoth Calf
(16202, 24614, 571, 0, 0, 1, 1, 0, 3168.39, 5451.83, 54.6817, 5.63678, 300, 0, 0, 7984, 0, 0, 0, 0, 0, '', 50664, 2, NULL), -- Wooly Mammoth
(16203, 24614, 571, 0, 0, 1, 1, 0, 3209.81, 5420.58, 54.4234, 5.5648, 300, 0, 0, 7984, 0, 2, 0, 0, 0, '', 50664, 2, NULL), -- Wooly Mammoth (leader)
(16204, 24614, 571, 0, 0, 1, 1, 0, 3321.3645, 5335.3193, 38.018055, 1.016647, 300, 0, 0, 7984, 0, 0, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Mammoth
(16205, 24614, 571, 0, 0, 1, 1, 0, 3328.5981, 5347.0103, 40.494335, 2.0906734, 300, 0, 0, 7984, 0, 2, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Mammoth (leader)
(16206, 24613, 571, 0, 0, 1, 1, 0, 3488.489, 5294.9556, 38.937733, 4.166108, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70783, 2, NULL), -- Mammoth Calf
(16221, 24614, 571, 0, 0, 1, 1, 0, 3483.6794, 5287.0386, 38.997257, 3.4928493, 300, 0, 0, 7984, 0, 2, 0, 0, 0, '', 70783, 2, NULL), -- Wooly Mammoth (leader)
(16222, 24614, 571, 0, 0, 1, 1, 0, 3488.5776, 5282.123, 38.059723, 2.3548133, 300, 0, 0, 7984, 0, 0, 0, 0, 0, '', 70783, 2, NULL), -- Wooly Mammoth
(16223, 24613, 571, 0, 0, 1, 1, 0, 3358.2412, 5249.5693, 31.787106, 1.8124583, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70783, 2, NULL), -- Mammoth Calf
(16225, 24614, 571, 0, 0, 1, 1, 0, 3342.6895, 5272.3857, 35.458652, 0.65873134, 300, 0, 0, 7984, 0, 2, 0, 0, 0, '', 70783, 2, NULL), -- Wooly Mammoth (leader)
(25791, 24614, 571, 0, 0, 1, 1, 0, 3344.1687, 5261.3447, 34.67732, 1.7802533, 300, 0, 0, 7984, 0, 0, 0, 0, 0, '', 70783, 2, NULL), -- Wooly Mammoth
(25792, 24613, 571, 0, 0, 1, 1, 0, 3497.0603, 5218.039, 29.035095, 3.1796975, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70783, 2, NULL), -- Mammoth Calf
(25793, 24613, 571, 0, 0, 1, 1, 0, 3626.076, 5340.572, 29.781672, 3.7745516, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70783, 2, NULL), -- Mammoth Calf
(25794, 24614, 571, 0, 0, 1, 1, 0, 3622.9084, 5358.661, 31.496847, 4.4505916, 300, 0, 0, 7984, 0, 2, 0, 0, 0, '', 70783, 2, NULL), -- Wooly Mammoth (leader)
(25795, 24614, 571, 0, 0, 1, 1, 0, 3827.912, 5471.372, 39.903603, 3.5793757, 300, 0, 0, 7984, 0, 0, 0, 0, 0, '', 70783, 2, NULL), -- Wooly Mammoth
(25796, 24614, 571, 0, 0, 1, 1, 0, 3690.8123, 5140.311, 28.908772, 0.42476857, 300, 0, 0, 7984, 0, 2, 0, 0, 0, '', 70783, 2, NULL), -- Wooly Mammoth (leader)
(25954, 24613, 571, 0, 0, 1, 1, 0, 3985.5547, 5513.38, 30.2955, 5.978728, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70783, 2, NULL), -- Mammoth Calf
(25957, 24613, 571, 0, 0, 1, 1, 0, 4013.1978, 5513.75, 35.99725, 5.950935, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70783, 2, NULL), -- Mammoth Calf
(25970, 24614, 571, 0, 0, 1, 1, 0, 4000.4968, 5520.175, 32.397003, 5.698704, 300, 0, 0, 7984, 0, 0, 0, 0, 0, '', 70783, 2, NULL), -- Wooly Mammoth
(25997, 24613, 571, 0, 0, 1, 1, 0, 4051.6975, 5388.685, 28.515337, 5.700148, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70961, 2, NULL), -- Mammoth Calf
(26009, 24613, 571, 0, 0, 1, 1, 0, 4057.8628, 5385.5405, 28.871878, 5.1985292, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70961, 2, NULL), -- Mammoth Calf
(26192, 24613, 571, 0, 0, 1, 1, 0, 4063.4263, 5372.8647, 28.907104, 5.249403, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70961, 2, NULL), -- Mammoth Calf
(26193, 24613, 571, 0, 0, 1, 1, 0, 4084.88, 5552.51, 37.5363, 3.09177, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 54901, 2, NULL), -- Mammoth Calf
(26194, 24613, 571, 0, 0, 1, 1, 0, 4228.7856, 5643.3906, 52.803474, 3.494535, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70961, 2, NULL), -- Mammoth Calf
(26195, 24613, 571, 0, 0, 1, 1, 0, 4231.971, 5660.0557, 54.518124, 3.7014337, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70961, 2, NULL), -- Mammoth Calf
(26208, 24613, 571, 0, 0, 1, 1, 0, 4239.367, 5670.317, 56.005756, 4.3396215, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70961, 2, NULL), -- Mammoth Calf
(26214, 24614, 571, 0, 0, 1, 1, 0, 4215.1025, 5669.1567, 52.100876, 4.846554, 300, 0, 0, 7984, 0, 0, 0, 0, 0, '', 70961, 2, NULL), -- Wooly Mammoth
(26231, 24614, 571, 0, 0, 1, 1, 0, 4219.355, 5641.3774, 50.660698, 1.1438456, 300, 0, 0, 7984, 0, 2, 0, 0, 0, '', 70961, 2, NULL), -- Wooly Mammoth (leader)
(26232, 24613, 571, 0, 0, 1, 1, 0, 4253.0835, 5504.325, 37.8958, 5.437652, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70961, 2, NULL), -- Mammoth Calf
(26233, 24613, 571, 0, 0, 1, 1, 0, 4264.047, 5518.919, 37.98436, 4.9049964, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70961, 2, NULL), -- Mammoth Calf
(26579, 24613, 571, 0, 0, 1, 1, 0, 4270.494, 5492.8486, 39.404892, 4.7495174, 300, 0, 0, 6986, 0, 0, 0, 0, 0, '', 70961, 2, NULL), -- Mammoth Calf
(26580, 25487, 571, 0, 0, 1, 1, 0, 3053.73, 5751.44, 82.6144, 3.75246, 300, 0, 0, 6986, 0, 0, 0, 570720512, 32, '', 46368, 1, NULL), -- Wooly Rhino Matriarch (dead)
(26581, 25488, 571, 0, 0, 1, 1, 0, 3022.1, 5762.11, 84.4698, 5.74213, 300, 0, 0, 3728, 0, 0, 0, 570720512, 32, '', 46368, 1, NULL), -- Wooly Rhino Calf (dead)
(26582, 25488, 571, 0, 0, 1, 1, 0, 3030.06, 5742.69, 82.8835, 4.39823, 300, 0, 0, 3728, 0, 0, 0, 570720512, 32, '', 46368, 1, NULL), -- Wooly Rhino Calf (dead)
(26583, 25488, 571, 0, 0, 1, 1, 0, 3079.02, 5780.19, 78.8796, 1.95477, 300, 0, 0, 3728, 0, 0, 0, 570720512, 32, '', 46368, 1, NULL), -- Wooly Rhino Calf (dead)
(28458, 25488, 571, 0, 0, 1, 1, 0, 3084.79, 5760.88, 79.0872, 3.56047, 300, 0, 0, 3728, 0, 0, 0, 570720512, 32, '', 46368, 1, NULL), -- Wooly Rhino Calf (dead)
(28649, 25489, 571, 0, 0, 1, 1, 0, 2066.411, 5975.811, 51.665493, 1.1765223, 300, 20, 0, 7984, 0, 1, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Bull
(28786, 25489, 571, 0, 0, 1, 1, 0, 3062.2422, 6106.0386, 130.36397, 2.280164, 300, 20, 0, 7984, 0, 1, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Bull
(28800, 25489, 571, 0, 0, 1, 1, 0, 3066.702, 5987.017, 112.6369, 5.903042, 300, 20, 0, 7984, 0, 1, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Bull
(29060, 25489, 571, 0, 0, 1, 1, 0, 3070.1501, 6020.3857, 116.68477, 5.7072268, 300, 20, 0, 7984, 0, 1, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Bull
(29061, 25489, 571, 0, 0, 1, 1, 0, 3092.7483, 6052.086, 118.715485, 3.2747734, 300, 20, 0, 7984, 0, 1, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Bull
(29096, 25489, 571, 0, 0, 1, 1, 0, 3099.269, 5900.337, 94.48436, 1.0512264, 300, 20, 0, 7984, 0, 1, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Bull
(29099, 25489, 571, 0, 0, 1, 1, 0, 3166.4958, 5955.54, 96.363014, 1.7040424, 300, 20, 0, 7984, 0, 1, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Bull
(29117, 25489, 571, 0, 0, 1, 1, 0, 3197.76, 5884.68, 98.5913, 3.31896, 300, 20, 0, 7984, 0, 1, 0, 0, 0, '', 50250, 2, NULL), -- Wooly Rhino Bull
(29119, 25489, 571, 0, 0, 1, 1, 0, 3232.619, 5924.7695, 95.18268, 4.0669346, 300, 20, 0, 7984, 0, 1, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Bull
(29395, 25489, 571, 0, 0, 1, 1, 0, 3236.376, 5992.05, 88.079475, 5.6691794, 300, 20, 0, 7984, 0, 1, 0, 0, 0, '', 69933, 2, NULL), -- Wooly Rhino Bull
(32076, 25743, 571, 0, 0, 1, 1, 0, 3386.5066, 5254.7075, 29.695974, 6.008372, 300, 20, 0, 17964, 0, 1, 0, 0, 0, '', 70783, 2, NULL), -- Wooly Mammoth Bull
(34024, 25743, 571, 0, 0, 1, 1, 0, 4094.31, 5436.39, 25.5788, 5.77198, 300, 20, 0, 17964, 0, 1, 0, 0, 0, '', 46902, 2, NULL); -- Wooly Mammoth Bull

-- Leader paths and the dead Rhinos' aura
DELETE FROM `creature_addon` WHERE `guid` IN (1552, 1742, 2090, 6439, 7727, 12410, 12580, 12714, 12782, 12856, 13418, 15014, 16203, 16205, 16221, 16225, 25794, 25796, 26231, 26580, 26581, 26582, 26583, 28458, 34025, 34030, 38511, 99373, 99374, 99376, 99377, 99379, 99381, 99383, 99385, 99386, 99387, 99393, 99395, 99397, 99399, 99400, 99403, 99405, 99430, 99432, 99435, 99437, 99438, 99440, 99443, 99444, 99447, 109009, 109011, 109012, 109036, 109038, 109044, 109070, 109071, 109086, 109088, 109111, 109113, 109114, 109115, 109116, 109117, 109118, 109119, 109120, 109125, 109126, 109127, 109128, 109129, 109131, 109132, 109133, 109134, 109135, 109137, 109138, 109162, 109163, 109164, 109165, 109170, 109171, 109172, 109173, 109174, 109175, 109176, 109177, 132647);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(1552, 15520, 0, 0, 1, 0, 0, NULL),
(1742, 17420, 0, 0, 1, 0, 0, NULL),
(2090, 20900, 0, 0, 1, 0, 0, NULL),
(6439, 64390, 0, 0, 1, 0, 0, NULL),
(7727, 77270, 0, 0, 1, 0, 0, NULL),
(12410, 124100, 0, 0, 1, 0, 0, NULL),
(12580, 125800, 0, 0, 1, 0, 0, NULL),
(12714, 127140, 0, 0, 1, 0, 0, NULL),
(12782, 127820, 0, 0, 1, 0, 0, NULL),
(34025, 340250, 0, 0, 1, 0, 0, NULL),
(12856, 128560, 0, 0, 1, 0, 0, NULL),
(34030, 340300, 0, 0, 1, 0, 0, NULL),
(38511, 385110, 0, 0, 1, 0, 0, NULL),
(13418, 134180, 0, 0, 1, 0, 0, NULL),
(15014, 150140, 0, 0, 1, 0, 0, NULL),
(16203, 162030, 0, 0, 1, 0, 0, NULL),
(16205, 162050, 0, 0, 1, 0, 0, NULL),
(16221, 162210, 0, 0, 1, 0, 0, NULL),
(16225, 162250, 0, 0, 1, 0, 0, NULL),
(25794, 257940, 0, 0, 1, 0, 0, NULL),
(25796, 257960, 0, 0, 1, 0, 0, NULL),
(26231, 262310, 0, 0, 1, 0, 0, NULL),
(26580, 0, 0, 0, 1, 0, 0, '29266'),
(26581, 0, 0, 0, 1, 0, 0, '29266'),
(26582, 0, 0, 0, 1, 0, 0, '29266'),
(26583, 0, 0, 0, 1, 0, 0, '29266'),
(28458, 0, 0, 0, 1, 0, 0, '29266'),
(99373, 993730, 0, 0, 1, 0, 0, NULL),
(99374, 993740, 0, 0, 1, 0, 0, NULL),
(99376, 993760, 0, 0, 1, 0, 0, NULL),
(99377, 993770, 0, 0, 1, 0, 0, NULL),
(99379, 993790, 0, 0, 1, 0, 0, NULL),
(99381, 993810, 0, 0, 1, 0, 0, NULL),
(99383, 993830, 0, 0, 1, 0, 0, NULL),
(99385, 993850, 0, 0, 1, 0, 0, NULL),
(99386, 993860, 0, 0, 1, 0, 0, NULL),
(99387, 993870, 0, 0, 1, 0, 0, NULL),
(99393, 993930, 0, 0, 1, 0, 0, NULL),
(99395, 993950, 0, 0, 1, 0, 0, NULL),
(99397, 993970, 0, 0, 1, 0, 0, NULL),
(99399, 993990, 0, 0, 1, 0, 0, NULL),
(99400, 994000, 0, 0, 1, 0, 0, NULL),
(99403, 994030, 0, 0, 1, 0, 0, NULL),
(99405, 994050, 0, 0, 1, 0, 0, NULL),
(99430, 994300, 0, 0, 1, 0, 0, NULL),
(99432, 994320, 0, 0, 1, 0, 0, NULL),
(99435, 994350, 0, 0, 1, 0, 0, NULL),
(99437, 994370, 0, 0, 1, 0, 0, NULL),
(99438, 994380, 0, 0, 1, 0, 0, NULL),
(99440, 994400, 0, 0, 1, 0, 0, NULL),
(99443, 994430, 0, 0, 1, 0, 0, NULL),
(99444, 994440, 0, 0, 1, 0, 0, NULL),
(99447, 994470, 0, 0, 1, 0, 0, NULL),
(109009, 0, 0, 0, 1, 0, 0, '29266'),
(109011, 0, 0, 0, 1, 0, 0, '29266'),
(109012, 0, 0, 0, 1, 0, 0, '29266'),
(109036, 1090360, 0, 0, 1, 0, 0, NULL),
(109038, 1090380, 0, 0, 1, 0, 0, NULL),
(109044, 1090440, 0, 0, 1, 0, 0, NULL),
(109070, 1090700, 0, 0, 1, 0, 0, NULL),
(109071, 1090710, 0, 0, 1, 0, 0, NULL),
(109086, 1090860, 0, 0, 1, 0, 0, NULL),
(109088, 1090880, 0, 0, 1, 0, 0, NULL),
(109111, 1091110, 0, 0, 1, 0, 0, NULL),
(109113, 1091130, 0, 0, 1, 0, 0, NULL),
(109114, 1091140, 0, 0, 1, 0, 0, NULL),
(109115, 1091150, 0, 0, 1, 0, 0, NULL),
(109116, 1091160, 0, 0, 1, 0, 0, NULL),
(109117, 1091170, 0, 0, 1, 0, 0, NULL),
(109118, 1091180, 0, 0, 1, 0, 0, NULL),
(109119, 1091190, 0, 0, 1, 0, 0, NULL),
(109120, 1091200, 0, 0, 1, 0, 0, NULL),
(109125, 1091250, 0, 0, 1, 0, 0, NULL),
(109126, 1091260, 0, 0, 1, 0, 0, NULL),
(109127, 1091270, 0, 0, 1, 0, 0, NULL),
(109128, 1091280, 0, 0, 1, 0, 0, NULL),
(109129, 1091290, 0, 0, 1, 0, 0, NULL),
(109131, 1091310, 0, 0, 1, 0, 0, NULL),
(109132, 1091320, 0, 0, 1, 0, 0, NULL),
(109133, 1091330, 0, 0, 1, 0, 0, NULL),
(109134, 1091340, 0, 0, 1, 0, 0, NULL),
(109135, 1091350, 0, 0, 1, 0, 0, NULL),
(109137, 1091370, 0, 0, 1, 0, 0, NULL),
(109138, 1091380, 0, 0, 1, 0, 0, NULL),
(109162, 0, 0, 0, 1, 0, 0, '29266'),
(109163, 0, 0, 0, 1, 0, 0, '29266'),
(109164, 0, 0, 0, 1, 0, 0, '29266'),
(109165, 0, 0, 0, 1, 0, 0, '29266'),
(109170, 0, 0, 0, 1, 0, 0, '29266'),
(109171, 0, 0, 0, 1, 0, 0, '29266'),
(109172, 0, 0, 0, 1, 0, 0, '29266'),
(109173, 0, 0, 0, 1, 0, 0, '29266'),
(109174, 0, 0, 0, 1, 0, 0, '29266'),
(109175, 0, 0, 0, 1, 0, 0, '29266'),
(109176, 0, 0, 0, 1, 0, 0, '29266'),
(109177, 0, 0, 0, 1, 0, 0, '29266'),
(132647, 1326470, 0, 0, 1, 0, 0, NULL);

-- Herd loops. A delay is the rest measured there.
-- Wooly Rhino Matriarch 1552: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=15520;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(15520, 1, 2042.38, 5944.37, 45.9642, NULL, 0, 30000, 0, 0, 0, 100, 0),
(15520, 2, 2043.84, 5951.69, 46.7557, NULL, 0, 0, 0, 0, 0, 100, 0),
(15520, 3, 2052.73, 5957.42, 48.5105, NULL, 0, 0, 0, 0, 0, 100, 0),
(15520, 4, 2059.56, 5962.17, 50.1095, NULL, 0, 0, 0, 0, 0, 100, 0),
(15520, 5, 2071.04, 5969.7, 52.666, NULL, 0, 30000, 0, 0, 0, 100, 0),
(15520, 6, 2064.96, 5965.44, 51.4242, NULL, 0, 0, 0, 0, 0, 100, 0),
(15520, 7, 2053.48, 5955.86, 48.538, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 1742: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=17420;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(17420, 1, 3043.16, 6070.89, 128.185, NULL, 0, 0, 0, 0, 0, 100, 0),
(17420, 2, 3037.65, 6051.96, 125.945, NULL, 0, 0, 0, 0, 0, 100, 0),
(17420, 3, 3030.57, 6045.66, 130.183, NULL, 0, 29000, 0, 0, 0, 100, 0),
(17420, 4, 3025.25, 6053.43, 133.812, NULL, 0, 0, 0, 0, 0, 100, 0),
(17420, 5, 3036.76, 6056.34, 127.139, NULL, 0, 0, 0, 0, 0, 100, 0),
(17420, 6, 3049.17, 6062, 122.348, NULL, 0, 0, 0, 0, 0, 100, 0),
(17420, 7, 3053.09, 6083.35, 127.897, NULL, 0, 29000, 0, 0, 0, 100, 0),
(17420, 8, 3050.16, 6085.56, 129.653, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 2090: 9 nodes
DELETE FROM `waypoint_data` WHERE `id`=20900;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(20900, 1, 3065.82, 6014.25, 117.446, NULL, 0, 0, 0, 0, 0, 100, 0),
(20900, 2, 3053.83, 6004.34, 118.147, NULL, 0, 0, 0, 0, 0, 100, 0),
(20900, 3, 3036.32, 6002.93, 117.744, NULL, 0, 25000, 0, 0, 0, 100, 0),
(20900, 4, 3033.78, 6009.39, 119.626, NULL, 0, 0, 0, 0, 0, 100, 0),
(20900, 5, 3042.5, 6010.33, 119.909, NULL, 0, 0, 0, 0, 0, 100, 0),
(20900, 6, 3054.66, 6010.15, 119.273, NULL, 0, 0, 0, 0, 0, 100, 0),
(20900, 7, 3063.15, 6010.67, 117.753, NULL, 0, 0, 0, 0, 0, 100, 0),
(20900, 8, 3078.79, 6011.98, 112.96, NULL, 0, 25000, 0, 0, 0, 100, 0),
(20900, 9, 3076.78, 6015, 113.724, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 6439: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=64390;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(64390, 1, 3063.69, 5949.84, 104.05, NULL, 0, 0, 0, 0, 0, 100, 0),
(64390, 2, 3077.27, 5960.53, 104.852, NULL, 0, 0, 0, 0, 0, 100, 0),
(64390, 3, 3085.66, 5976.16, 107.969, NULL, 0, 34000, 0, 0, 0, 100, 0),
(64390, 4, 3078.39, 5982.65, 110.297, NULL, 0, 0, 0, 0, 0, 100, 0),
(64390, 5, 3065.04, 5981.2, 111.663, NULL, 0, 0, 0, 0, 0, 100, 0),
(64390, 6, 3055.3, 5974.03, 110.776, NULL, 0, 0, 0, 0, 0, 100, 0),
(64390, 7, 3046.2, 5952.71, 107.469, NULL, 0, 34000, 0, 0, 0, 100, 0),
(64390, 8, 3054.3, 5946.9, 105.384, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 7727: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=77270;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(77270, 1, 3074.53, 5888.6, 96.8756, NULL, 0, 0, 0, 0, 0, 100, 0),
(77270, 2, 3064.88, 5901.91, 99.0367, NULL, 0, 0, 0, 0, 0, 100, 0),
(77270, 3, 3051.57, 5918.14, 102.36, NULL, 0, 31000, 0, 0, 0, 100, 0),
(77270, 4, 3053.06, 5915.58, 102.025, NULL, 0, 0, 0, 0, 0, 100, 0),
(77270, 5, 3075.01, 5914.31, 96.8841, NULL, 0, 0, 0, 0, 0, 100, 0),
(77270, 6, 3083.11, 5897.88, 96.4015, NULL, 0, 0, 0, 0, 0, 100, 0),
(77270, 7, 3087.99, 5881.78, 95.9377, NULL, 0, 31000, 0, 0, 0, 100, 0),
(77270, 8, 3083.39, 5883.53, 96.0627, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 12410: 9 nodes
DELETE FROM `waypoint_data` WHERE `id`=124100;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(124100, 1, 3063.72, 5833.13, 90.7989, NULL, 0, 0, 0, 0, 0, 100, 0),
(124100, 2, 3055.87, 5822.14, 90.1729, NULL, 0, 0, 0, 0, 0, 100, 0),
(124100, 3, 3053.22, 5816.48, 89.5136, NULL, 0, 28000, 0, 0, 0, 100, 0),
(124100, 4, 3052.39, 5817.27, 89.749, NULL, 0, 0, 0, 0, 0, 100, 0),
(124100, 5, 3060.34, 5826.67, 90.3715, NULL, 0, 0, 0, 0, 0, 100, 0),
(124100, 6, 3069.26, 5836.95, 91.2032, NULL, 0, 0, 0, 0, 0, 100, 0),
(124100, 7, 3081, 5847.69, 93.7428, NULL, 0, 28000, 0, 0, 0, 100, 0),
(124100, 8, 3081.11, 5851.18, 94.3213, NULL, 0, 0, 0, 0, 0, 100, 0),
(124100, 9, 3071.17, 5840.75, 92.0909, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 12580: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=125800;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(125800, 1, 3094.73, 6076.01, 120.505, NULL, 0, 0, 0, 0, 0, 100, 0),
(125800, 2, 3105.44, 6063.13, 117.909, NULL, 0, 0, 0, 0, 0, 100, 0),
(125800, 3, 3117.81, 6045.62, 113.199, NULL, 0, 29000, 0, 0, 0, 100, 0),
(125800, 4, 3114.55, 6053.4, 115.022, NULL, 0, 0, 0, 0, 0, 100, 0),
(125800, 5, 3097.32, 6057.55, 118.563, NULL, 0, 0, 0, 0, 0, 100, 0),
(125800, 6, 3088.8, 6070.59, 120.481, NULL, 0, 0, 0, 0, 0, 100, 0),
(125800, 7, 3086.31, 6082.7, 119.989, NULL, 0, 29000, 0, 0, 0, 100, 0),
(125800, 8, 3087.35, 6084.16, 120.203, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 12714: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=127140;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(127140, 1, 3116.07, 5967.63, 99.9464, NULL, 0, 0, 0, 0, 0, 100, 0),
(127140, 2, 3114.67, 5987.48, 103.432, NULL, 0, 29000, 0, 0, 0, 100, 0),
(127140, 3, 3125.25, 5985.36, 99.8066, NULL, 0, 0, 0, 0, 0, 100, 0),
(127140, 4, 3135.78, 5977.66, 97.9304, NULL, 0, 0, 0, 0, 0, 100, 0),
(127140, 5, 3139.82, 5959.22, 95.3976, NULL, 0, 0, 0, 0, 0, 100, 0),
(127140, 6, 3136.18, 5946.52, 92.3039, NULL, 0, 0, 0, 0, 0, 100, 0),
(127140, 7, 3127.89, 5931.32, 89.2186, NULL, 0, 29000, 0, 0, 0, 100, 0),
(127140, 8, 3112.78, 5952.75, 97.8402, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 12782: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=127820;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(127820, 1, 3133.5, 5871.98, 96.2113, NULL, 0, 0, 0, 0, 0, 100, 0),
(127820, 2, 3149.34, 5880.7, 96.3856, NULL, 0, 0, 0, 0, 0, 100, 0),
(127820, 3, 3158.12, 5886.18, 96.5538, NULL, 0, 29000, 0, 0, 0, 100, 0),
(127820, 4, 3152.34, 5885.85, 96.3393, NULL, 0, 0, 0, 0, 0, 100, 0),
(127820, 5, 3141.95, 5871.13, 95.8864, NULL, 0, 0, 0, 0, 0, 100, 0),
(127820, 6, 3131.91, 5861.39, 94.8929, NULL, 0, 0, 0, 0, 0, 100, 0),
(127820, 7, 3121.92, 5856.41, 93.7822, NULL, 0, 29000, 0, 0, 0, 100, 0),
(127820, 8, 3122.56, 5855.29, 93.4658, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 34025: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=340250;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(340250, 1, 3167.35, 5931.72, 96.003, NULL, 0, 0, 0, 0, 0, 100, 0),
(340250, 2, 3175.7, 5950.64, 96.2715, NULL, 0, 0, 0, 0, 0, 100, 0),
(340250, 3, 3184.8, 5953.17, 95.8733, NULL, 0, 27000, 0, 0, 0, 100, 0),
(340250, 4, 3178.57, 5943.1, 96.522, NULL, 0, 0, 0, 0, 0, 100, 0),
(340250, 5, 3173.92, 5930.88, 96.7016, NULL, 0, 0, 0, 0, 0, 100, 0),
(340250, 6, 3162.66, 5919.52, 95.1635, NULL, 0, 0, 0, 0, 0, 100, 0),
(340250, 7, 3154.54, 5917.34, 93.2492, NULL, 0, 27000, 0, 0, 0, 100, 0),
(340250, 8, 3161.41, 5920.87, 94.9159, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 12856: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=128560;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(128560, 1, 3178.13, 5878.91, 97.7527, NULL, 0, 0, 0, 0, 0, 100, 0),
(128560, 2, 3179.36, 5888.12, 98.4712, NULL, 0, 0, 0, 0, 0, 100, 0),
(128560, 3, 3167.49, 5903.97, 96.6986, NULL, 0, 31000, 0, 0, 0, 100, 0),
(128560, 4, 3175.61, 5890.51, 98.1189, NULL, 0, 0, 0, 0, 0, 100, 0),
(128560, 5, 3178.99, 5865.18, 95.6184, NULL, 0, 0, 0, 0, 0, 100, 0),
(128560, 6, 3178.99, 5852.18, 92.5485, NULL, 0, 31000, 0, 0, 0, 100, 0),
(128560, 7, 3179.43, 5861.99, 94.8946, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 34030: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=340300;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(340300, 1, 3192.37, 5988.1, 90.7319, NULL, 0, 0, 0, 0, 0, 100, 0),
(340300, 2, 3202.55, 5999.12, 87.5126, NULL, 0, 0, 0, 0, 0, 100, 0),
(340300, 3, 3210.83, 6004.82, 87.2066, NULL, 0, 27000, 0, 0, 0, 100, 0),
(340300, 4, 3211.14, 6011.15, 86.1075, NULL, 0, 0, 0, 0, 0, 100, 0),
(340300, 5, 3204.94, 5996.61, 88.5787, NULL, 0, 0, 0, 0, 0, 100, 0),
(340300, 6, 3200.71, 5991.03, 89.9226, NULL, 0, 0, 0, 0, 0, 100, 0),
(340300, 7, 3181.58, 5984.37, 92.5036, NULL, 0, 27000, 0, 0, 0, 100, 0),
(340300, 8, 3183.33, 5980.82, 93.2802, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 38511: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=385110;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(385110, 1, 3213.1, 5905.82, 98.03, NULL, 0, 0, 0, 0, 0, 100, 0),
(385110, 2, 3217.48, 5915.27, 97.6349, NULL, 0, 0, 0, 0, 0, 100, 0),
(385110, 3, 3220.45, 5920.81, 97.2635, NULL, 0, 23000, 0, 0, 0, 100, 0),
(385110, 4, 3217.71, 5914.68, 97.7058, NULL, 0, 0, 0, 0, 0, 100, 0),
(385110, 5, 3217.91, 5896.78, 97.3914, NULL, 0, 0, 0, 0, 0, 100, 0),
(385110, 6, 3218.06, 5878.45, 95.8365, NULL, 0, 23000, 0, 0, 0, 100, 0),
(385110, 7, 3213.59, 5885, 96.9054, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 13418: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=134180;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(134180, 1, 3226.39, 5976.65, 89.3034, NULL, 0, 0, 0, 0, 0, 100, 0),
(134180, 2, 3245.05, 5986.29, 86.4107, NULL, 0, 26000, 0, 0, 0, 100, 0),
(134180, 3, 3243.81, 5974.51, 86.466, NULL, 0, 0, 0, 0, 0, 100, 0),
(134180, 4, 3241.17, 5953.81, 88.9696, NULL, 0, 0, 0, 0, 0, 100, 0),
(134180, 5, 3228.23, 5950.76, 89.3407, NULL, 0, 0, 0, 0, 0, 100, 0),
(134180, 6, 3215.66, 5948.96, 92.3422, NULL, 0, 26000, 0, 0, 0, 100, 0),
(134180, 7, 3220.14, 5953.56, 90.1416, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 15014: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=150140;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(150140, 1, 3281.44, 5954.03, 81.8673, NULL, 0, 0, 0, 0, 0, 100, 0),
(150140, 2, 3284.18, 5969.27, 83.105, NULL, 0, 0, 0, 0, 0, 100, 0),
(150140, 3, 3283.71, 5981.7, 84.1253, NULL, 0, 0, 0, 0, 0, 100, 0),
(150140, 4, 3275.06, 5990.04, 83.5079, NULL, 0, 28000, 0, 0, 0, 100, 0),
(150140, 5, 3278.73, 5984.79, 84.0297, NULL, 0, 0, 0, 0, 0, 100, 0),
(150140, 6, 3285.44, 5972.61, 83.685, NULL, 0, 0, 0, 0, 0, 100, 0),
(150140, 7, 3285.28, 5951.11, 81.1951, NULL, 0, 28000, 0, 0, 0, 100, 0);
-- Wooly Mammoth 16203: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=162030;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(162030, 1, 3206.41, 5420.71, 54.4836, NULL, 0, 0, 0, 0, 0, 100, 0),
(162030, 2, 3185.41, 5421.21, 56.5232, NULL, 0, 0, 0, 0, 0, 100, 0),
(162030, 3, 3153.78, 5448.2, 55.3004, NULL, 0, 25000, 0, 0, 0, 100, 0),
(162030, 4, 3156.86, 5451.76, 55.0504, NULL, 0, 0, 0, 0, 0, 100, 0),
(162030, 5, 3176.06, 5434.46, 55.7283, NULL, 0, 0, 0, 0, 0, 100, 0),
(162030, 6, 3196.92, 5421.15, 55.0044, NULL, 0, 25000, 0, 0, 0, 100, 0);
-- Wooly Mammoth 16205: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=162050;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(162050, 1, 3300.36, 5341.13, 42.1164, NULL, 0, 0, 0, 0, 0, 100, 0),
(162050, 2, 3281.34, 5338.37, 43.7562, NULL, 0, 26000, 0, 0, 0, 100, 0),
(162050, 3, 3285.93, 5341.42, 43.6628, NULL, 0, 0, 0, 0, 0, 100, 0),
(162050, 4, 3307.18, 5344.75, 41.8585, NULL, 0, 0, 0, 0, 0, 100, 0),
(162050, 5, 3328.09, 5348.8, 40.7107, NULL, 0, 26000, 0, 0, 0, 100, 0),
(162050, 6, 3323.39, 5352.27, 41.4351, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 16221: 13 nodes
DELETE FROM `waypoint_data` WHERE `id`=162210;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(162210, 1, 3432.49, 5305.38, 39.3531, NULL, 0, 0, 0, 0, 0, 100, 0),
(162210, 2, 3400.85, 5293.44, 38.0744, NULL, 0, 0, 0, 0, 0, 100, 0),
(162210, 3, 3359.42, 5290.96, 35.5475, NULL, 0, 0, 0, 0, 0, 100, 0),
(162210, 4, 3324.21, 5286.26, 36.4146, NULL, 0, 24000, 0, 0, 0, 100, 0),
(162210, 5, 3311.81, 5266.55, 37.4323, NULL, 0, 0, 0, 0, 0, 100, 0),
(162210, 6, 3335.98, 5242.64, 33.3171, NULL, 0, 0, 0, 0, 0, 100, 0),
(162210, 7, 3369.84, 5238.11, 29.6429, NULL, 0, 0, 0, 0, 0, 100, 0),
(162210, 8, 3410.61, 5219.32, 27.0805, NULL, 0, 0, 0, 0, 0, 100, 0),
(162210, 9, 3444.68, 5212.86, 27.0959, NULL, 0, 0, 0, 0, 0, 100, 0),
(162210, 10, 3469.1, 5231.1, 31.2963, NULL, 0, 0, 0, 0, 0, 100, 0),
(162210, 11, 3489.24, 5258.39, 33.8239, NULL, 0, 0, 0, 0, 0, 100, 0),
(162210, 12, 3505.62, 5283.67, 36.9622, NULL, 0, 24000, 0, 0, 0, 100, 0),
(162210, 13, 3466.25, 5305.78, 40.607, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 16225: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=162250;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(162250, 1, 3332.45, 5270.61, 35.9259, NULL, 0, 0, 0, 0, 0, 100, 0),
(162250, 2, 3341.04, 5256.75, 34.5782, NULL, 0, 0, 0, 0, 0, 100, 0),
(162250, 3, 3348.9, 5252.64, 33.266, NULL, 0, 28000, 0, 0, 0, 100, 0),
(162250, 4, 3360.12, 5254.54, 32.5048, NULL, 0, 0, 0, 0, 0, 100, 0),
(162250, 5, 3348.9, 5264.61, 35.0081, NULL, 0, 0, 0, 0, 0, 100, 0),
(162250, 6, 3333.9, 5277.55, 35.9569, NULL, 0, 0, 0, 0, 0, 100, 0),
(162250, 7, 3320.01, 5279.97, 36.8493, NULL, 0, 28000, 0, 0, 0, 100, 0),
(162250, 8, 3324.05, 5278.74, 36.5596, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 25794: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=257940;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(257940, 1, 3618.32, 5360.73, 33.6013, NULL, 0, 0, 0, 0, 0, 100, 0),
(257940, 2, 3611.71, 5339.21, 29.6272, NULL, 0, 0, 0, 0, 0, 100, 0),
(257940, 3, 3606.63, 5324.85, 26.7194, NULL, 0, 28000, 0, 0, 0, 100, 0),
(257940, 4, 3609.6, 5323.46, 26.5124, NULL, 0, 0, 0, 0, 0, 100, 0),
(257940, 5, 3610.23, 5341.98, 29.7284, NULL, 0, 0, 0, 0, 0, 100, 0),
(257940, 6, 3614.98, 5362.95, 35.0669, NULL, 0, 28000, 0, 0, 0, 100, 0);
-- Wooly Mammoth 25796: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=257960;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(257960, 1, 3708.83, 5137.4, 26.8999, NULL, 0, 0, 0, 0, 0, 100, 0),
(257960, 2, 3720.32, 5143.19, 26.1518, NULL, 0, 0, 0, 0, 0, 100, 0),
(257960, 3, 3731.72, 5149.59, 24.2778, NULL, 0, 26000, 0, 0, 0, 100, 0),
(257960, 4, 3734.76, 5150.13, 24.2915, NULL, 0, 0, 0, 0, 0, 100, 0),
(257960, 5, 3713.83, 5142.48, 26.3259, NULL, 0, 0, 0, 0, 0, 100, 0),
(257960, 6, 3691.82, 5129.39, 28.4944, NULL, 0, 26000, 0, 0, 0, 100, 0),
(257960, 7, 3690.47, 5133.28, 29.246, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 26231: 5 nodes
DELETE FROM `waypoint_data` WHERE `id`=262310;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(262310, 1, 4243.45, 5674.63, 55.9724, NULL, 0, 26000, 0, 0, 0, 100, 0),
(262310, 2, 4235.42, 5657.07, 54.9266, NULL, 0, 0, 0, 0, 0, 100, 0),
(262310, 3, 4225.81, 5644.82, 51.7659, NULL, 0, 0, 0, 0, 0, 100, 0),
(262310, 4, 4222.34, 5633.61, 51.2716, NULL, 0, 26000, 0, 0, 0, 100, 0),
(262310, 5, 4225.12, 5638.23, 51.8141, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99373: 30 nodes
DELETE FROM `waypoint_data` WHERE `id`=993730;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993730, 1, 3789.07, 5474.53, 40.1084, NULL, 0, 28000, 0, 0, 0, 100, 0),
(993730, 2, 3759.7, 5483.83, 41.4285, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 3, 3732.81, 5486.18, 42.4065, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 4, 3704.07, 5479.26, 37.827, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 5, 3685.89, 5474.95, 39.0918, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 6, 3682.32, 5452.94, 37.0749, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 7, 3688.35, 5441.68, 38.1744, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 8, 3729.75, 5443.95, 39.1093, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 9, 3751.8, 5440.31, 35.9184, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 10, 3798.44, 5443.84, 34.8304, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 11, 3818.91, 5456.27, 38.3443, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 12, 3854.36, 5473.47, 37.7468, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 13, 3873.2, 5485.87, 37.4988, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 14, 3874.51, 5499.27, 37.7235, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 15, 3860.63, 5493.65, 37.0951, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 16, 3839.17, 5481.84, 40.3291, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 17, 3860.63, 5493.65, 37.0951, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 18, 3874.51, 5499.27, 37.7235, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 19, 3873.2, 5485.87, 37.4988, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 20, 3854.36, 5473.47, 37.7468, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 21, 3818.91, 5456.27, 38.3443, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 22, 3798.44, 5443.84, 34.8304, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 23, 3751.8, 5440.31, 35.9184, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 24, 3729.75, 5443.95, 39.1093, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 25, 3688.35, 5441.68, 38.1744, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 26, 3682.32, 5452.94, 37.0749, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 27, 3685.89, 5474.95, 39.0918, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 28, 3704.07, 5479.26, 37.827, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 29, 3732.81, 5486.18, 42.4065, NULL, 0, 0, 0, 0, 0, 100, 0),
(993730, 30, 3759.7, 5483.83, 41.4285, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99374: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=993740;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993740, 1, 4258.96, 5502.25, 36.5193, NULL, 0, 0, 0, 0, 0, 100, 0),
(993740, 2, 4263.04, 5515.8, 37.7259, NULL, 0, 0, 0, 0, 0, 100, 0),
(993740, 3, 4271.81, 5534.35, 38.8579, NULL, 0, 32000, 0, 0, 0, 100, 0),
(993740, 4, 4266.88, 5541.53, 41.769, NULL, 0, 0, 0, 0, 0, 100, 0),
(993740, 5, 4275.76, 5527.79, 37.4708, NULL, 0, 0, 0, 0, 0, 100, 0),
(993740, 6, 4275.37, 5499.45, 38.9545, NULL, 0, 0, 0, 0, 0, 100, 0),
(993740, 7, 4274.82, 5487.62, 42.3572, NULL, 0, 32000, 0, 0, 0, 100, 0),
(993740, 8, 4270.19, 5489.74, 40.2737, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99376: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=993760;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993760, 1, 4230.87, 5962.66, 50.0466, NULL, 0, 0, 0, 0, 0, 100, 0),
(993760, 2, 4197.21, 5952.07, 55.159, NULL, 0, 28000, 0, 0, 0, 100, 0),
(993760, 3, 4204.26, 5955.73, 53.2305, NULL, 0, 0, 0, 0, 0, 100, 0),
(993760, 4, 4224.59, 5962.73, 50.6851, NULL, 0, 0, 0, 0, 0, 100, 0),
(993760, 5, 4240.39, 5974.72, 48.2244, NULL, 0, 28000, 0, 0, 0, 100, 0),
(993760, 6, 4240.21, 5969.87, 48.6392, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99377: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=993770;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993770, 1, 4373.75, 4906.08, 27.2651, NULL, 0, 0, 0, 0, 0, 100, 0),
(993770, 2, 4343.41, 4884.91, 25.6494, NULL, 0, 27000, 0, 0, 0, 100, 0),
(993770, 3, 4352.05, 4888.92, 25.7744, NULL, 0, 0, 0, 0, 0, 100, 0),
(993770, 4, 4374.66, 4908.75, 27.5986, NULL, 0, 0, 0, 0, 0, 100, 0),
(993770, 5, 4382.11, 4940.64, 26.5442, NULL, 0, 27000, 0, 0, 0, 100, 0),
(993770, 6, 4377.59, 4932.76, 26.8382, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99379: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=993790;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993790, 1, 4443.16, 4900.53, 25.3238, NULL, 0, 0, 0, 0, 0, 100, 0),
(993790, 2, 4420.31, 4899.74, 27.603, NULL, 0, 26000, 0, 0, 0, 100, 0),
(993790, 3, 4425.03, 4899.58, 27.1429, NULL, 0, 0, 0, 0, 0, 100, 0),
(993790, 4, 4443.16, 4900.53, 25.3238, NULL, 0, 0, 0, 0, 0, 100, 0),
(993790, 5, 4459.95, 4899.09, 25.6647, NULL, 0, 0, 0, 0, 0, 100, 0),
(993790, 6, 4471.9, 4900.25, 26.4619, NULL, 0, 26000, 0, 0, 0, 100, 0),
(993790, 7, 4476, 4901.6, 26.6248, NULL, 0, 0, 0, 0, 0, 100, 0),
(993790, 8, 4455.78, 4898.48, 25.4148, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99381: 5 nodes
DELETE FROM `waypoint_data` WHERE `id`=993810;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993810, 1, 4364.36, 4867.09, 25.6856, NULL, 0, 0, 0, 0, 0, 100, 0),
(993810, 2, 4326.61, 4885.1, 25.6739, NULL, 0, 25000, 0, 0, 0, 100, 0),
(993810, 3, 4338.06, 4860.83, 25.307, NULL, 0, 0, 0, 0, 0, 100, 0),
(993810, 4, 4369.85, 4850.52, 24.9412, NULL, 0, 25000, 0, 0, 0, 100, 0),
(993810, 5, 4380.3, 4853.58, 25.61, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99383: 5 nodes
DELETE FROM `waypoint_data` WHERE `id`=993830;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993830, 1, 4461.06, 4846.21, 23.9491, NULL, 0, 0, 0, 0, 0, 100, 0),
(993830, 2, 4420.07, 4851.7, 23.6965, NULL, 0, 35000, 0, 0, 0, 100, 0),
(993830, 3, 4434, 4851.21, 23.1439, NULL, 0, 0, 0, 0, 0, 100, 0),
(993830, 4, 4454.72, 4848.95, 23.7863, NULL, 0, 0, 0, 0, 0, 100, 0),
(993830, 5, 4483.58, 4847.75, 25.3778, NULL, 0, 35000, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99385: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=993850;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993850, 1, 4160.16, 5826.23, 63.9397, NULL, 0, 0, 0, 0, 0, 100, 0),
(993850, 2, 4136.86, 5838.51, 66.0263, NULL, 0, 25000, 0, 0, 0, 100, 0),
(993850, 3, 4136.37, 5823.21, 67.1698, NULL, 0, 0, 0, 0, 0, 100, 0),
(993850, 4, 4156.36, 5828.46, 63.9712, NULL, 0, 0, 0, 0, 0, 100, 0),
(993850, 5, 4177.25, 5840.78, 64.1431, NULL, 0, 25000, 0, 0, 0, 100, 0),
(993850, 6, 4173.98, 5827.3, 63.4661, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99386: 30 nodes
DELETE FROM `waypoint_data` WHERE `id`=993860;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993860, 1, 3788.22, 5780.41, 67.7426, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 2, 3788.29, 5734.55, 61.0043, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 3, 3794.58, 5704.98, 51.2318, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 4, 3815.93, 5692.46, 54.0664, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 5, 3827.73, 5665.71, 55.8361, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 6, 3830.96, 5642.78, 53.9568, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 7, 3829.11, 5607.87, 51.3966, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 8, 3823.76, 5579.19, 47.9512, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 9, 3826.89, 5552.53, 44.0491, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 10, 3825.67, 5514.44, 38.0933, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 11, 3815.81, 5496.56, 40.0478, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 12, 3797.62, 5481.94, 42.3649, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 13, 3773.57, 5474.21, 37.9289, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 14, 3747.12, 5489.95, 42.9285, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 15, 3731.13, 5486.39, 42.3559, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 16, 3711.95, 5474.78, 38.3744, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 17, 3684.06, 5451.19, 37.0749, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 18, 3707.09, 5443.37, 41.3286, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 19, 3734.27, 5439.38, 39.2442, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 20, 3777.44, 5435.65, 35.5247, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 21, 3805.3, 5439.74, 35.6542, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 22, 3815.03, 5460.44, 38.6544, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 23, 3814.76, 5493.86, 40.575, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 24, 3824.44, 5520.48, 40.0129, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 25, 3829.45, 5557.31, 44.5651, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 26, 3830.8486, 5650.706, 54.742165, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 27, 3825.95, 5676.65, 56.6941, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 28, 3818.27, 5703.33, 55.8967, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 29, 3799.35, 5725.84, 59.979, NULL, 0, 0, 0, 0, 0, 100, 0),
(993860, 30, 3789.96, 5733.47, 61.0338, NULL, 0, 28000, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99387: 9 nodes
DELETE FROM `waypoint_data` WHERE `id`=993870;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993870, 1, 3816.12, 5545.3, 43.2181, NULL, 0, 0, 0, 0, 0, 100, 0),
(993870, 2, 3810.11, 5560.47, 44.5098, NULL, 0, 0, 0, 0, 0, 100, 0),
(993870, 3, 3804.79, 5570.02, 46.2028, NULL, 0, 0, 0, 0, 0, 100, 0),
(993870, 4, 3790.74, 5575.28, 47.1649, NULL, 0, 27000, 0, 0, 0, 100, 0),
(993870, 5, 3790.38, 5573.43, 46.5859, NULL, 0, 0, 0, 0, 0, 100, 0),
(993870, 6, 3805.86, 5564.38, 44.9378, NULL, 0, 0, 0, 0, 0, 100, 0),
(993870, 7, 3815.44, 5533.26, 41.9683, NULL, 0, 0, 0, 0, 0, 100, 0),
(993870, 8, 3813.85, 5517.85, 40.2974, NULL, 0, 27000, 0, 0, 0, 100, 0),
(993870, 9, 3811.88, 5519.67, 40.48, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99393: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=993930;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993930, 1, 3773.29, 5214.63, 25.357, NULL, 0, 0, 0, 0, 0, 100, 0),
(993930, 2, 3779.78, 5240.89, 26.386, NULL, 0, 30000, 0, 0, 0, 100, 0),
(993930, 3, 3778.41, 5250.24, 26.3325, NULL, 0, 0, 0, 0, 0, 100, 0),
(993930, 4, 3759.68, 5229.15, 25.4053, NULL, 0, 0, 0, 0, 0, 100, 0),
(993930, 5, 3755.1, 5199.67, 28.0746, NULL, 0, 0, 0, 0, 0, 100, 0),
(993930, 6, 3753.44, 5190.74, 29.3246, NULL, 0, 30000, 0, 0, 0, 100, 0),
(993930, 7, 3760.84, 5191.85, 28.224, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99395: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=993950;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993950, 1, 3593.62, 5174.67, 25.9566, NULL, 0, 0, 0, 0, 0, 100, 0),
(993950, 2, 3597.3, 5194.93, 26.9697, NULL, 0, 0, 0, 0, 0, 100, 0),
(993950, 3, 3604.37, 5209.89, 25.9664, NULL, 0, 28000, 0, 0, 0, 100, 0),
(993950, 4, 3613.91, 5185.92, 27.8937, NULL, 0, 0, 0, 0, 0, 100, 0),
(993950, 5, 3603.25, 5171.08, 24.97, NULL, 0, 0, 0, 0, 0, 100, 0),
(993950, 6, 3592.21, 5155.71, 27.5748, NULL, 0, 28000, 0, 0, 0, 100, 0),
(993950, 7, 3585.52, 5160.79, 28.6563, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99397: 15 nodes
DELETE FROM `waypoint_data` WHERE `id`=993970;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993970, 1, 3717.55, 5231.03, 31.5427, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 2, 3736.29, 5259.17, 33.2867, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 3, 3752.44, 5276.16, 32.7476, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 4, 3766.85, 5290.68, 29.1635, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 5, 3796.36, 5305.75, 27.6869, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 6, 3822.44, 5328.84, 26.6611, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 7, 3849.21, 5349.5, 26.8925, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 8, 3856.3, 5377.18, 24.2044, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 9, 3827.06, 5380.54, 26.3033, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 10, 3790.97, 5367.09, 26.5994, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 11, 3754.16, 5338.54, 33.6666, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 12, 3718.21, 5325.07, 31.2204, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 13, 3703.18, 5291.83, 30.8897, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 14, 3695.18, 5261.06, 32.5868, NULL, 0, 0, 0, 0, 0, 100, 0),
(993970, 15, 3695.22, 5237.33, 33.7687, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99399: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=993990;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(993990, 1, 3486.39, 5197.21, 25.4089, NULL, 0, 0, 0, 0, 0, 100, 0),
(993990, 2, 3503.83, 5187, 24.4541, NULL, 0, 0, 0, 0, 0, 100, 0),
(993990, 3, 3516.99, 5181.3, 26.1123, NULL, 0, 28000, 0, 0, 0, 100, 0),
(993990, 4, 3513.76, 5190.07, 25.6005, NULL, 0, 0, 0, 0, 0, 100, 0),
(993990, 5, 3507.51, 5199.11, 26.6364, NULL, 0, 0, 0, 0, 0, 100, 0),
(993990, 6, 3502.07, 5210.3, 29.6862, NULL, 0, 0, 0, 0, 0, 100, 0),
(993990, 7, 3482.85, 5221.42, 29.5269, NULL, 0, 28000, 0, 0, 0, 100, 0),
(993990, 8, 3477.36, 5210.75, 28.6807, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99400: 21 nodes
DELETE FROM `waypoint_data` WHERE `id`=994000;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994000, 1, 3560.69, 5182.39, 24.3864, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 2, 3571.14, 5169.2, 25.7996, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 3, 3591.6, 5149.6, 26.2204, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 4, 3605.91, 5139.24, 24.7785, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 5, 3626.1, 5144.3, 23.9201, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 6, 3623.51, 5183.22, 25.8775, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 7, 3640.77, 5210.13, 25.5463, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 8, 3652.4, 5236.62, 32.3379, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 9, 3659.96, 5269.1, 33.2107, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 10, 3674.08, 5288.03, 30.3157, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 11, 3684.36, 5310.2, 29.9686, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 12, 3675.64, 5341.95, 34.3425, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 13, 3659.05, 5366.27, 32.1122, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 14, 3642.73, 5372.12, 31.3284, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 15, 3611.32, 5360.64, 35.3864, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 16, 3596.53, 5351.18, 30.6758, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 17, 3593.97, 5324.64, 25.4865, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 18, 3582.82, 5288.05, 28.1658, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 19, 3564.63, 5265.8, 28.419, NULL, 0, 0, 0, 0, 0, 100, 0),
(994000, 20, 3555.83, 5227.58, 28.9368, NULL, 0, 30000, 0, 0, 0, 100, 0),
(994000, 21, 3564.22, 5203.44, 28.8145, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99403: 9 nodes
DELETE FROM `waypoint_data` WHERE `id`=994030;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994030, 1, 3704.77, 5368.8, 36.5939, NULL, 0, 0, 0, 0, 0, 100, 0),
(994030, 2, 3714.49, 5370.82, 37.1597, NULL, 0, 0, 0, 0, 0, 100, 0),
(994030, 3, 3730.31, 5369.45, 36.3734, NULL, 0, 26000, 0, 0, 0, 100, 0),
(994030, 4, 3739.72, 5366.06, 36.1499, NULL, 0, 0, 0, 0, 0, 100, 0),
(994030, 5, 3726.86, 5367.5, 36.9343, NULL, 0, 0, 0, 0, 0, 100, 0),
(994030, 6, 3715.34, 5365.04, 37.5585, NULL, 0, 0, 0, 0, 0, 100, 0),
(994030, 7, 3696.84, 5365.88, 36.6232, NULL, 0, 0, 0, 0, 0, 100, 0),
(994030, 8, 3684.73, 5363.35, 36.7164, NULL, 0, 26000, 0, 0, 0, 100, 0),
(994030, 9, 3688.74, 5356.93, 37.0914, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99405: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=994050;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994050, 1, 3573.97, 5295.77, 27.6743, NULL, 0, 0, 0, 0, 0, 100, 0),
(994050, 2, 3581.04, 5307.78, 25.6509, NULL, 0, 0, 0, 0, 0, 100, 0),
(994050, 3, 3584.58, 5316.35, 25.1472, NULL, 0, 34000, 0, 0, 0, 100, 0),
(994050, 4, 3580.99, 5314.96, 25.1472, NULL, 0, 0, 0, 0, 0, 100, 0),
(994050, 5, 3560.21, 5301.42, 25.5491, NULL, 0, 0, 0, 0, 0, 100, 0),
(994050, 6, 3551.42, 5285.71, 29.4105, NULL, 0, 34000, 0, 0, 0, 100, 0),
(994050, 7, 3550.74, 5287.09, 29.2338, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99430: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=994300;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994300, 1, 3891.26, 5378.02, 23.8606, NULL, 0, 0, 0, 0, 0, 100, 0),
(994300, 2, 3863.24, 5355.86, 26.5282, NULL, 0, 25000, 0, 0, 0, 100, 0),
(994300, 3, 3842.3, 5341.13, 26.4996, NULL, 0, 0, 0, 0, 0, 100, 0),
(994300, 4, 3864.98, 5371.21, 24.5058, NULL, 0, 0, 0, 0, 0, 100, 0),
(994300, 5, 3880.79, 5390.19, 24.9642, NULL, 0, 25000, 0, 0, 0, 100, 0),
(994300, 6, 3916.39, 5390.75, 28.2426, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99432: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=994320;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994320, 1, 3782.46, 5713.45, 54.1047, NULL, 0, 28000, 0, 0, 0, 100, 0),
(994320, 2, 3784.01, 5708.42, 52.6491, NULL, 0, 0, 0, 0, 0, 100, 0),
(994320, 3, 3792.6, 5684.24, 49.4155, NULL, 0, 0, 0, 0, 0, 100, 0),
(994320, 4, 3810.76, 5652.54, 52.2116, NULL, 0, 28000, 0, 0, 0, 100, 0),
(994320, 5, 3812.09, 5647.36, 52.2595, NULL, 0, 0, 0, 0, 0, 100, 0),
(994320, 6, 3795.84, 5677.07, 49.5422, NULL, 0, 0, 0, 0, 0, 100, 0),
(994320, 7, 3780.24, 5700.53, 52.1189, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99435: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=994350;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994350, 1, 3314.73, 5452.9, 56.4021, NULL, 0, 0, 0, 0, 0, 100, 0),
(994350, 2, 3316.37, 5425.62, 51.5524, NULL, 0, 26000, 0, 0, 0, 100, 0),
(994350, 3, 3321.43, 5418.45, 48.7317, NULL, 0, 0, 0, 0, 0, 100, 0),
(994350, 4, 3318.29, 5445.58, 56.1365, NULL, 0, 0, 0, 0, 0, 100, 0),
(994350, 5, 3300.79, 5464.36, 54.9753, NULL, 0, 26000, 0, 0, 0, 100, 0),
(994350, 6, 3304.69, 5464.63, 55.5047, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99437: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=994370;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994370, 1, 3380.83, 5453.88, 60.7719, NULL, 0, 0, 0, 0, 0, 100, 0),
(994370, 2, 3364.95, 5467.06, 61.893, NULL, 0, 0, 0, 0, 0, 100, 0),
(994370, 3, 3356.12, 5482.46, 62.2709, NULL, 0, 27000, 0, 0, 0, 100, 0),
(994370, 4, 3354.34, 5482.46, 62.0647, NULL, 0, 0, 0, 0, 0, 100, 0),
(994370, 5, 3364.96, 5468.57, 62.0933, NULL, 0, 0, 0, 0, 0, 100, 0),
(994370, 6, 3385.64, 5450.67, 60.4641, NULL, 0, 27000, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99438: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=994380;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994380, 1, 3427.35, 5464.1, 64.4264, NULL, 0, 0, 0, 0, 0, 100, 0),
(994380, 2, 3441.18, 5444.57, 58.7238, NULL, 0, 32000, 0, 0, 0, 100, 0),
(994380, 3, 3442.68, 5449.25, 59.2023, NULL, 0, 0, 0, 0, 0, 100, 0),
(994380, 4, 3427.57, 5456.9, 62.7922, NULL, 0, 0, 0, 0, 0, 100, 0),
(994380, 5, 3416.74, 5476.16, 66.8289, NULL, 0, 32000, 0, 0, 0, 100, 0),
(994380, 6, 3419.03, 5480.63, 68.0582, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99440: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=994400;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994400, 1, 4006.22, 5513.89, 34.1471, NULL, 0, 0, 0, 0, 0, 100, 0),
(994400, 2, 3983, 5518.6, 33.0233, NULL, 0, 28000, 0, 0, 0, 100, 0),
(994400, 3, 3995.06, 5517.26, 31.6047, NULL, 0, 0, 0, 0, 0, 100, 0),
(994400, 4, 4008.44, 5513.78, 35.0318, NULL, 0, 0, 0, 0, 0, 100, 0),
(994400, 5, 4022.06, 5498.84, 35.0634, NULL, 0, 28000, 0, 0, 0, 100, 0),
(994400, 6, 4025.2, 5502.85, 36.2985, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99443: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=994430;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994430, 1, 4127.83, 5470.42, 26.3412, NULL, 0, 0, 0, 0, 0, 100, 0),
(994430, 2, 4120, 5485.42, 27.4681, NULL, 0, 29000, 0, 0, 0, 100, 0),
(994430, 3, 4121.47, 5479.65, 26.746, NULL, 0, 0, 0, 0, 0, 100, 0),
(994430, 4, 4139.55, 5470.13, 27.9186, NULL, 0, 0, 0, 0, 0, 100, 0),
(994430, 5, 4147.63, 5434.26, 28.8093, NULL, 0, 29000, 0, 0, 0, 100, 0),
(994430, 6, 4144.36, 5453.35, 28.7511, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99444: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=994440;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994440, 1, 4075.22, 5558.98, 38.0171, NULL, 0, 0, 0, 0, 0, 100, 0),
(994440, 2, 4092.29, 5574.8, 35.8007, NULL, 0, 28000, 0, 0, 0, 100, 0),
(994440, 3, 4093.28, 5570.93, 35.4164, NULL, 0, 0, 0, 0, 0, 100, 0),
(994440, 4, 4070, 5557.25, 38.2686, NULL, 0, 0, 0, 0, 0, 100, 0),
(994440, 5, 4051.31, 5553.76, 40.3159, NULL, 0, 28000, 0, 0, 0, 100, 0),
(994440, 6, 4055.13, 5555.22, 39.632, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 99447: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=994470;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(994470, 1, 4049.11, 5405.27, 30.0337, NULL, 0, 28000, 0, 0, 0, 100, 0),
(994470, 2, 4055.13, 5405.98, 29.3428, NULL, 0, 0, 0, 0, 0, 100, 0),
(994470, 3, 4072.51, 5380.37, 28.6842, NULL, 0, 0, 0, 0, 0, 100, 0),
(994470, 4, 4074.49, 5368.98, 27.2386, NULL, 0, 0, 0, 0, 0, 100, 0),
(994470, 5, 4077.96, 5360.38, 27.0599, NULL, 0, 28000, 0, 0, 0, 100, 0),
(994470, 6, 4076.55, 5357.69, 27.1323, NULL, 0, 0, 0, 0, 0, 100, 0),
(994470, 7, 4064.2, 5377.31, 29.081, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109036: 5 nodes
DELETE FROM `waypoint_data` WHERE `id`=1090360;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1090360, 1, 2266.93, 5716.29, 60.1243, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090360, 2, 2283.57, 5699.02, 55.0996, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090360, 3, 2303.28, 5688.89, 52.8864, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1090360, 4, 2285.73, 5704.32, 57.7237, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090360, 5, 2272.01, 5720.51, 63.0522, NULL, 0, 28000, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109038: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=1090380;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1090380, 1, 2176.58, 5794.76, 63.5916, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090380, 2, 2168.65, 5808.02, 60.6049, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090380, 3, 2161.58, 5820.86, 59.0671, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1090380, 4, 2168.08, 5812.08, 59.8549, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090380, 5, 2173.8, 5791.44, 62.9879, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090380, 6, 2182.57, 5776.09, 64.0933, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090380, 7, 2191.53, 5764.72, 64.7403, NULL, 0, 28000, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109044: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=1090440;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1090440, 1, 2017.62, 6027, 40.6573, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090440, 2, 2019.21, 6038.16, 40.0896, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090440, 3, 2019.61, 6048.5, 40.9494, NULL, 0, 30000, 0, 0, 0, 100, 0),
(1090440, 4, 2018.74, 6045.12, 40.5265, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090440, 5, 2018.56, 6034.93, 39.8563, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090440, 6, 2021.2, 6019.49, 42.5943, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090440, 7, 2020.29, 6008.91, 43.0257, NULL, 0, 30000, 0, 0, 0, 100, 0),
(1090440, 8, 2018.47, 6015.03, 42.4731, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109070: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=1090700;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1090700, 1, 2075.56, 5810.2, 48.6919, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090700, 2, 2052.1, 5809.79, 44.4352, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090700, 3, 2045.74, 5810.78, 42.9109, NULL, 0, 29000, 0, 0, 0, 100, 0),
(1090700, 4, 2051.81, 5812.71, 44.6074, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090700, 5, 2060.25, 5811.96, 45.8779, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090700, 6, 2069.71, 5812.24, 47.3697, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090700, 7, 2085.45, 5811.97, 50.2153, NULL, 0, 29000, 0, 0, 0, 100, 0),
(1090700, 8, 2089.86, 5810.23, 51.453, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109071: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=1090710;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1090710, 1, 2059.61, 5753.88, 43.6214, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090710, 2, 2077.06, 5776.15, 49.12, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090710, 3, 2085.86, 5785.42, 53.0115, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1090710, 4, 2083.85, 5782.87, 52.1723, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090710, 5, 2075.72, 5769.75, 47.8057, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090710, 6, 2067.45, 5761.85, 46.1068, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090710, 7, 2054.46, 5748.39, 41.8751, NULL, 0, 28000, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109086: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=1090860;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1090860, 1, 3328.8, 5859.97, 80.1467, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090860, 2, 3334.39, 5846.67, 76.7785, NULL, 0, 26000, 0, 0, 0, 100, 0),
(1090860, 3, 3338.82, 5854.11, 77.986, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090860, 4, 3326.72, 5864.05, 81.2276, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090860, 5, 3319.4, 5879.06, 84.588, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090860, 6, 3314.18, 5890.9, 85.8101, NULL, 0, 26000, 0, 0, 0, 100, 0),
(1090860, 7, 3316.01, 5876.3, 84.5117, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109088: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=1090880;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1090880, 1, 3329.41, 5990.52, 77.2508, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090880, 2, 3322.41, 6010.24, 74.4219, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090880, 3, 3314.52, 6018.96, 74.6598, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1090880, 4, 3314.72, 6018.17, 74.6951, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090880, 5, 3325.18, 6004.6, 74.7032, NULL, 0, 0, 0, 0, 0, 100, 0),
(1090880, 6, 3340.64, 5981.4, 74.9244, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1090880, 7, 3338.54, 5980.34, 75.4081, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109111: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091110;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091110, 1, 3218.55, 6112.21, 69.3911, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091110, 2, 3219.35, 6138.71, 67.5145, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091110, 3, 3220.36, 6144.04, 68.1131, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091110, 4, 3219.7, 6123.58, 68.4258, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091110, 5, 3219.16, 6100.87, 70.2106, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091110, 6, 3215.89, 6087.54, 71.3755, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091110, 7, 3216.15, 6094.57, 70.5622, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109113: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091130;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091130, 1, 3221.33, 6206.5, 72.174, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091130, 2, 3215.55, 6225.91, 71.5604, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091130, 3, 3219.61, 6221.12, 70.8638, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091130, 4, 3224.32, 6192.61, 71.0834, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091130, 5, 3222.86, 6179.26, 70.6894, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091130, 6, 3227.03, 6190.47, 70.5084, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109114: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091140;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091140, 1, 3296.73, 6035.3, 77.1581, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091140, 2, 3281.87, 6021.5, 79.5102, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091140, 3, 3277.41, 6015.37, 80.1478, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091140, 4, 3281, 6017.97, 79.9119, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091140, 5, 3283.54, 6040.26, 79.9379, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091140, 6, 3305.15, 6052.34, 77.3309, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091140, 7, 3317.05, 6055.11, 75.113, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091140, 8, 3312.6, 6040.42, 75.7248, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109115: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091150;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091150, 1, 3284.98, 6079.47, 77.354, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091150, 2, 3261, 6079.44, 75.7582, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091150, 3, 3247.9, 6084.96, 74.9733, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091150, 4, 3252.4, 6080.6, 75.2639, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091150, 5, 3273.64, 6076.99, 76.6284, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091150, 6, 3287.07, 6077.6, 77.491, NULL, 0, 28000, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109116: 3 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091160;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091160, 1, 2378.88, 6249.23, 54.7852, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091160, 2, 2363.02, 6224.92, 46.2788, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091160, 3, 2354.28, 6214.53, 42.0839, NULL, 0, 28000, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109117: 5 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091170;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091170, 1, 2244.78, 6315.19, 49.52, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091170, 2, 2248.36, 6310.31, 50.72, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091170, 3, 2255.08, 6291.5, 50.01, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091170, 4, 2275.36, 6272.44, 50.36, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091170, 5, 2250.9, 6283.13, 48.53, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109118: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091180;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091180, 1, 3329.59, 5921.62, 83.7813, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091180, 2, 3315.03, 5933.87, 84.9474, NULL, 0, 29000, 0, 0, 0, 100, 0),
(1091180, 3, 3310, 5938.7, 84.7177, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091180, 4, 3316.06, 5922.59, 85.7534, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091180, 5, 3336.19, 5915.48, 82.0618, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091180, 6, 3351.4, 5911.68, 79.7511, NULL, 0, 29000, 0, 0, 0, 100, 0),
(1091180, 7, 3355.06, 5914.79, 80.0095, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109119: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091190;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091190, 1, 3273.96, 5908.48, 90.074, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091190, 2, 3281.09, 5897.91, 89.8917, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091190, 3, 3280.22, 5882.7, 88.6063, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091190, 4, 3271.58, 5886.63, 90.718, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091190, 5, 3257.56, 5887.06, 92.5947, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091190, 6, 3249.91, 5894.41, 94.2861, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091190, 7, 3246.88, 5910.13, 93.8248, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091190, 8, 3254.4, 5912.17, 92.4396, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109120: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091200;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091200, 1, 2012.7053, 6143.4995, 32.134315, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091200, 2, 2021.2, 6149.08, 33.3142, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091200, 3, 2008.7, 6134.17, 33.3, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091200, 4, 2001.09, 6121.25, 33.82, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091200, 5, 1988.01, 6118.44, 33.1, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091200, 6, 1991.44, 6122.92, 33.0961, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091200, 7, 2001.6237, 6128.905, 33.14079, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109125: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091250;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091250, 1, 2175.62, 5882.69, 64.6217, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091250, 2, 2164.27, 5881.53, 62.04, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091250, 3, 2153, 5875.36, 58.9908, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091250, 4, 2156.39, 5880.3, 59.8025, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091250, 5, 2167.34, 5880.61, 62.8658, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091250, 6, 2177.48, 5883.1, 65.099, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091250, 7, 2189.19, 5883.45, 66.1277, NULL, 0, 28000, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109126: 9 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091260;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091260, 1, 2058.44, 5907.07, 46.4818, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091260, 2, 2065.34, 5901.13, 47.7862, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091260, 3, 2077.94, 5889.11, 49.5331, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091260, 4, 2085.77, 5880.02, 50.0597, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091260, 5, 2077.52, 5891.29, 49.66, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091260, 6, 2069.67, 5895.53, 48.4223, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091260, 7, 2062.25, 5903.56, 47.4174, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091260, 8, 2052.02, 5915.08, 43.6751, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091260, 9, 2052.09, 5916.48, 43.7544, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109127: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091270;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091270, 1, 2172.69, 5972.6, 61.1543, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091270, 2, 2164.48, 5964.19, 60.4546, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091270, 3, 2150.01, 5950.75, 60.0566, NULL, 0, 31000, 0, 0, 0, 100, 0),
(1091270, 4, 2157.81, 5954.87, 60.6324, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091270, 5, 2168.35, 5959.78, 60.5823, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091270, 6, 2175.9, 5969.98, 61.3931, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091270, 7, 2186.95, 5981.54, 59.3931, NULL, 0, 31000, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109128: 5 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091280;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091280, 1, 2158.23, 6026.62, 55.3328, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091280, 2, 2156.66, 6014.13, 56.2008, NULL, 0, 33000, 0, 0, 0, 100, 0),
(1091280, 3, 2154.17, 6028.78, 55.9671, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091280, 4, 2145.88, 6044.87, 57.7653, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091280, 5, 2152.93, 6052.54, 57.1078, NULL, 0, 33000, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109129: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091290;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091290, 1, 2177.8, 6217.07, 56.55, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091290, 2, 2166.99, 6213.81, 55.66, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091290, 3, 2151.17, 6199.33, 52.62, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091290, 4, 2155.33, 6196.57, 52.87, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091290, 5, 2156.37, 6205.22, 54.68, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091290, 6, 2164.11, 6212.42, 55.73, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109131: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091310;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091310, 1, 2080.89, 6226.71, 41.6365, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091310, 2, 2063.51, 6220.47, 35.8099, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091310, 3, 2051.69, 6218.45, 32.5269, NULL, 0, 27000, 0, 0, 0, 100, 0),
(1091310, 4, 2068.89, 6221.39, 37.8747, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091310, 5, 2089.78, 6228.2, 44.005, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091310, 6, 2099.39, 6241.9, 46.9553, NULL, 0, 27000, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109132: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091320;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091320, 1, 2058.55, 6155.28, 44.8813, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091320, 2, 2046.42, 6146.06, 43.6221, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091320, 3, 2053.64, 6153.13, 44.2982, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091320, 4, 2062.7, 6168.27, 44.6515, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091320, 5, 2072.25, 6178.5, 43.7634, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091320, 6, 2080.26, 6183.24, 44.6496, NULL, 0, 28000, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109133: 3 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091330;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091330, 1, 2258.05, 5623.52, 39.2088, NULL, 0, 30000, 0, 0, 0, 100, 0),
(1091330, 2, 2265.07, 5561.07, 27.266, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091330, 3, 2262.05, 5599.67, 30.5228, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109134: 8 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091340;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091340, 1, 2063.41, 6106.79, 47.1525, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091340, 2, 2055.37, 6093.45, 46.8065, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091340, 3, 2047.31, 6082.04, 45.2464, NULL, 0, 27000, 0, 0, 0, 100, 0),
(1091340, 4, 2056.06, 6092.37, 46.889, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091340, 5, 2061.15, 6104.01, 47.2592, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091340, 6, 2072.84, 6111.74, 47.6657, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091340, 7, 2079.86, 6113.28, 48.3328, NULL, 0, 27000, 0, 0, 0, 100, 0),
(1091340, 8, 2073.33, 6111.51, 47.7512, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109135: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091350;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091350, 1, 2013.6, 6088.66, 39.9305, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091350, 2, 2022.38, 6095.3, 41.1174, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091350, 3, 2020.02, 6090.66, 41.2079, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091350, 4, 2009.03, 6080.77, 38.664, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091350, 5, 1995.77, 6079.95, 35.1067, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091350, 6, 1986.36, 6083.87, 34.0895, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091350, 7, 2003.46, 6085.34, 37.699, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109137: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091370;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091370, 1, 2073.72, 6028.38, 49.6083, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091370, 2, 2068.25, 6009.28, 48.2442, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091370, 3, 2065.66, 6009.87, 47.4308, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091370, 4, 2066.96, 6023.5, 47.0738, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091370, 5, 2070.13, 6040.37, 47.4806, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091370, 6, 2073.73, 6049.2, 46.589, NULL, 0, 28000, 0, 0, 0, 100, 0);
-- Wooly Rhino Matriarch 109138: 7 nodes
DELETE FROM `waypoint_data` WHERE `id`=1091380;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1091380, 1, 3237.01, 6034.5, 79.5856, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091380, 2, 3225.72, 6045.79, 78.454, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091380, 3, 3222.72, 6047.68, 78.3261, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091380, 4, 3241.38, 6038.24, 79.1838, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091380, 5, 3247.94, 6021.52, 82.0637, NULL, 0, 0, 0, 0, 0, 100, 0),
(1091380, 6, 3245.73, 6010.36, 84.4419, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1091380, 7, 3246.7, 6017.24, 83.0473, NULL, 0, 0, 0, 0, 0, 100, 0);
-- Wooly Mammoth 132647: 6 nodes
DELETE FROM `waypoint_data` WHERE `id`=1326470;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1326470, 1, 3298.89, 5265.69, 37.0638, NULL, 0, 0, 0, 0, 0, 100, 0),
(1326470, 2, 3290.92, 5242.25, 33.5847, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1326470, 3, 3286.95, 5243.98, 33.9161, NULL, 0, 0, 0, 0, 0, 100, 0),
(1326470, 4, 3296.07, 5257.86, 36.7347, NULL, 0, 0, 0, 0, 0, 100, 0),
(1326470, 5, 3312.5, 5278.96, 37.2204, NULL, 0, 28000, 0, 0, 0, 100, 0),
(1326470, 6, 3303.83, 5276.26, 37.4946, NULL, 0, 0, 0, 0, 0, 100, 0);

-- Herds: the members follow their leader and all of them fight together (515). Real herds drift around their leader, so
-- each gets one layout it was sniffed walking in: the one closest to all its others. Six herds with too few sightings
-- take the layout of another herd of their kind. Three long Mammoth patrols keep a strict V: 10 and 20 yd back at 45
-- degrees, one herd 7 and 14 yd.
DELETE FROM `creature_formations` WHERE `memberGUID` IN (1552, 1555, 1557, 1561, 1723, 1742, 1886, 2032, 2070, 2080, 2090, 2093, 3453, 3641, 6090, 6439, 6519, 6520, 6747, 7400, 7727, 7987, 9411, 10997, 12396, 12410, 12455, 12456, 12467, 12579, 12580, 12581, 12595, 12597, 12598, 12714, 12715, 12716, 12718, 12781, 12782, 12818, 12833, 12834, 12835, 12853, 12854, 12855, 12856, 12857, 12858, 12892, 12894, 13236, 13255, 13316, 13393, 13418, 13429, 13774, 14147, 14856, 14869, 15013, 15014, 15015, 15016, 16192, 16193, 16194, 16195, 16196, 16197, 16198, 16199, 16201, 16202, 16203, 16204, 16205, 16206, 16221, 16222, 16223, 16225, 25791, 25792, 25793, 25794, 25795, 25796, 25954, 25957, 25970, 25997, 26009, 26192, 26193, 26194, 26195, 26208, 26214, 26231, 26232, 26233, 26579, 34025, 34026, 34030, 34031, 34038, 34055, 38476, 38511, 99236, 99237, 99238, 99239, 99240, 99241, 99242, 99244, 99245, 99247, 99248, 99249, 99250, 99251, 99252, 99253, 99254, 99255, 99256, 99257, 99258, 99259, 99260, 99261, 99262, 99263, 99264, 99265, 99266, 99267, 99268, 99269, 99270, 99271, 99272, 99273, 99274, 99275, 99276, 99277, 99278, 99279, 99280, 99281, 99282, 99283, 99284, 99286, 99287, 99288, 99289, 99290, 99291, 99306, 99313, 99314, 99315, 99316, 99317, 99318, 99319, 99320, 99321, 99322, 99323, 99324, 99325, 99326, 99327, 99329, 99330, 99331, 99332, 99333, 99334, 99335, 99336, 99337, 99373, 99374, 99375, 99376, 99377, 99378, 99379, 99380, 99381, 99382, 99383, 99384, 99385, 99386, 99387, 99388, 99389, 99390, 99392, 99393, 99394, 99395, 99396, 99397, 99398, 99399, 99400, 99401, 99402, 99403, 99404, 99405, 99428, 99429, 99430, 99431, 99432, 99433, 99434, 99435, 99436, 99437, 99438, 99439, 99440, 99441, 99442, 99443, 99444, 99445, 99446, 99447, 109036, 109038, 109044, 109070, 109071, 109086, 109088, 109111, 109113, 109114, 109115, 109116, 109117, 109118, 109119, 109120, 109125, 109126, 109127, 109128, 109129, 109131, 109132, 109133, 109134, 109135, 109137, 109138, 109238, 109251, 109276, 109277, 109278, 109279, 109310, 109311, 109312, 109313, 109314, 109315, 109316, 109317, 109318, 109329, 109332, 109340, 109341, 109342, 109343, 109344, 109371, 109372, 109373, 109374, 109375, 109376, 109377, 109378, 109379, 109380, 109381, 109386, 109387, 109388, 109389, 109391, 109392, 109393, 109394, 109395, 109396, 109397, 109398, 109399, 109400, 109401, 109413, 109414, 109415, 109416, 109417, 109419, 109420, 109421, 109422, 109423, 109424, 109425, 109426, 109427, 109428, 109429, 109430, 109431, 109432, 109433, 109434, 109435, 109436, 109437, 109438, 109439, 109440, 109441, 109442, 109443, 109444, 109445, 109446, 109447, 109448, 109449, 109450, 109451, 109452, 109453, 109454, 109455, 109456, 109457, 109458, 109459, 109460, 109461, 109462, 109463, 109464, 109465, 109466, 109467, 109468, 109469, 109470, 109471, 132642, 132643, 132644, 132645, 132646, 132647, 132648);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`, `point_1`, `point_2`) VALUES
(1552, 1552, 0, 0, 515, 0, 0),
(1552, 1555, 14, 260, 515, 0, 0),
(1552, 1557, 12, 187, 515, 0, 0),
(1552, 1561, 13, 113, 515, 0, 0),
(1552, 1723, 4, 7, 515, 0, 0),
(1742, 1742, 0, 0, 515, 0, 0),
(1742, 1886, 12, 268, 515, 0, 0),
(1742, 2032, 20, 219, 515, 0, 0),
(1742, 2070, 3, 149, 515, 0, 0),
(1742, 2080, 18, 176, 515, 0, 0),
(2090, 2090, 0, 0, 515, 0, 0),
(2090, 2093, 4, 41, 515, 0, 0),
(2090, 3453, 13, 254, 515, 0, 0),
(2090, 3641, 15, 187, 515, 0, 0),
(2090, 6090, 15, 124, 515, 0, 0),
(6439, 6439, 0, 0, 515, 0, 0),
(6439, 6519, 18, 155, 515, 0, 0),
(6439, 6520, 15, 103, 515, 0, 0),
(6439, 6747, 10, 212, 515, 0, 0),
(6439, 7400, 5, 30, 515, 0, 0),
(7727, 7727, 0, 0, 515, 0, 0),
(7727, 7987, 15, 227, 515, 0, 0),
(7727, 9411, 20, 176, 515, 0, 0),
(7727, 10997, 8, 306, 515, 0, 0),
(7727, 12396, 7, 145, 515, 0, 0),
(12410, 12410, 0, 0, 515, 0, 0),
(12410, 12455, 18, 159, 515, 0, 0),
(12410, 12456, 5, 352, 515, 0, 0),
(12410, 12467, 11, 215, 515, 0, 0),
(12410, 12579, 12, 107, 515, 0, 0),
(12580, 12580, 0, 0, 515, 0, 0),
(12580, 12581, 15, 197, 515, 0, 0),
(12580, 12595, 17, 106, 515, 0, 0),
(12580, 12597, 6, 163, 515, 0, 0),
(12580, 12598, 21, 150, 515, 0, 0),
(12714, 12714, 0, 0, 515, 0, 0),
(12714, 12715, 7, 115, 515, 0, 0),
(12714, 12716, 15, 194, 515, 0, 0),
(12714, 12718, 9, 333, 515, 0, 0),
(12714, 12781, 13, 259, 515, 0, 0),
(12782, 12782, 0, 0, 515, 0, 0),
(12782, 12818, 8, 85, 515, 0, 0),
(12782, 12833, 18, 136, 515, 0, 0),
(12782, 12834, 7, 262, 515, 0, 0),
(12782, 12835, 15, 186, 515, 0, 0),
(34025, 34025, 0, 0, 515, 0, 0),
(34025, 34026, 14, 105, 515, 0, 0),
(34025, 12853, 5, 16, 515, 0, 0),
(34025, 12854, 13, 181, 515, 0, 0),
(34025, 12855, 12, 257, 515, 0, 0),
(12856, 12856, 0, 0, 515, 0, 0),
(12856, 12857, 6, 115, 515, 0, 0),
(12856, 12858, 18, 168, 515, 0, 0),
(12856, 12892, 9, 284, 515, 0, 0),
(12856, 12894, 16, 220, 515, 0, 0),
(34030, 34030, 0, 0, 515, 0, 0),
(34030, 34031, 14, 142, 515, 0, 0),
(34030, 34038, 6, 49, 515, 0, 0),
(34030, 34055, 13, 303, 515, 0, 0),
(34030, 38476, 11, 222, 515, 0, 0),
(38511, 38511, 0, 0, 515, 0, 0),
(38511, 13236, 13, 98, 515, 0, 0),
(38511, 13255, 8, 3, 515, 0, 0),
(38511, 13316, 12, 174, 515, 0, 0),
(38511, 13393, 11, 255, 515, 0, 0),
(13418, 13418, 0, 0, 515, 0, 0),
(13418, 13429, 6, 110, 515, 0, 0),
(13418, 13774, 15, 196, 515, 0, 0),
(13418, 14147, 11, 350, 515, 0, 0),
(13418, 14856, 11, 265, 515, 0, 0),
(15014, 15014, 0, 0, 515, 0, 0),
(15014, 15015, 10, 186, 515, 0, 0),
(15014, 15016, 13, 97, 515, 0, 0),
(15014, 109470, 14, 27, 515, 0, 0),
(15014, 109471, 7, 309, 515, 0, 0),
(16203, 16203, 0, 0, 515, 0, 0),
(16203, 16198, 17, 150, 515, 0, 0),
(16203, 16199, 9, 48, 515, 0, 0),
(16203, 16201, 18, 224, 515, 0, 0),
(16203, 16202, 16, 298, 515, 0, 0),
(16205, 16205, 0, 0, 515, 0, 0),
(16205, 16204, 15, 284, 515, 0, 0),
(16205, 99326, 19, 96, 515, 0, 0),
(16205, 99327, 12, 15, 515, 0, 0),
(16205, 99336, 10, 183, 515, 0, 0),
(16221, 16221, 0, 0, 515, 0, 0),
(16221, 16206, 10, 225, 515, 0, 0),
(16221, 16222, 20, 135, 515, 0, 0),
(16221, 99324, 10, 135, 515, 0, 0),
(16221, 99325, 20, 225, 515, 0, 0),
(16225, 16225, 0, 0, 515, 0, 0),
(16225, 16223, 10, 153, 515, 0, 0),
(16225, 25791, 5, 175, 515, 0, 0),
(16225, 132643, 10, 115, 515, 0, 0),
(16225, 132644, 10, 181, 515, 0, 0),
(25794, 25794, 0, 0, 515, 0, 0),
(25794, 25793, 22, 203, 515, 0, 0),
(25794, 99287, 18, 262, 515, 0, 0),
(25794, 99288, 19, 145, 515, 0, 0),
(25794, 99402, 5, 23, 515, 0, 0),
(25796, 25796, 0, 0, 515, 0, 0),
(25796, 99281, 17, 108, 515, 0, 0),
(25796, 99282, 15, 188, 515, 0, 0),
(25796, 99283, 12, 281, 515, 0, 0),
(25796, 99398, 13, 25, 515, 0, 0),
(26231, 26231, 0, 0, 515, 0, 0),
(26231, 26194, 9, 175, 515, 0, 0),
(26231, 26195, 10, 339, 515, 0, 0),
(26231, 26208, 17, 51, 515, 0, 0),
(26231, 26214, 18, 280, 515, 0, 0),
(99373, 99373, 0, 0, 515, 0, 0),
(99373, 25795, 10, 160, 515, 0, 0),
(99373, 99251, 7, 145, 515, 0, 0),
(99373, 99252, 8, 201, 515, 0, 0),
(99373, 99314, 14, 180, 515, 0, 0),
(99374, 99374, 0, 0, 515, 0, 0),
(99374, 26232, 18, 331, 515, 0, 0),
(99374, 26233, 23, 276, 515, 0, 0),
(99374, 26579, 13, 215, 515, 0, 0),
(99374, 99375, 8, 72, 515, 0, 0),
(99376, 99376, 0, 0, 515, 0, 0),
(99376, 99244, 14, 113, 515, 0, 0),
(99376, 99253, 6, 350, 515, 0, 0),
(99376, 99254, 21, 164, 515, 0, 0),
(99376, 99389, 16, 232, 515, 0, 0),
(99377, 99377, 0, 0, 515, 0, 0),
(99377, 99240, 19, 222, 515, 0, 0),
(99377, 99241, 12, 143, 515, 0, 0),
(99377, 99242, 20, 283, 515, 0, 0),
(99377, 99378, 9, 0, 515, 0, 0),
(99379, 99379, 0, 0, 515, 0, 0),
(99379, 99237, 11, 312, 515, 0, 0),
(99379, 99238, 17, 70, 515, 0, 0),
(99379, 99259, 13, 153, 515, 0, 0),
(99379, 99380, 4, 242, 515, 0, 0),
(99381, 99381, 0, 0, 515, 0, 0),
(99381, 99239, 16, 87, 515, 0, 0),
(99381, 99255, 8, 332, 515, 0, 0),
(99381, 99256, 19, 246, 515, 0, 0),
(99381, 99382, 14, 172, 515, 0, 0),
(99383, 99383, 0, 0, 515, 0, 0),
(99383, 99236, 16, 152, 515, 0, 0),
(99383, 99257, 11, 319, 515, 0, 0),
(99383, 99258, 14, 67, 515, 0, 0),
(99383, 99384, 17, 229, 515, 0, 0),
(99385, 99385, 0, 0, 515, 0, 0),
(99385, 99260, 4, 30, 515, 0, 0),
(99385, 99261, 13, 292, 515, 0, 0),
(99385, 99262, 16, 201, 515, 0, 0),
(99385, 99390, 14, 87, 515, 0, 0),
(99386, 99386, 0, 0, 515, 0, 0),
(99386, 99263, 19, 256, 515, 0, 0),
(99386, 99315, 14, 87, 515, 0, 0),
(99386, 99317, 11, 338, 515, 0, 0),
(99386, 99434, 13, 180, 515, 0, 0),
(99387, 99387, 0, 0, 515, 0, 0),
(99387, 99250, 17, 142, 515, 0, 0),
(99387, 99264, 6, 3, 515, 0, 0),
(99387, 99265, 13, 231, 515, 0, 0),
(99387, 99388, 18, 72, 515, 0, 0),
(99393, 99393, 0, 0, 515, 0, 0),
(99393, 99272, 19, 193, 515, 0, 0),
(99393, 99273, 19, 163, 515, 0, 0),
(99393, 99274, 11, 146, 515, 0, 0),
(99393, 99392, 9, 200, 515, 0, 0),
(99395, 99395, 0, 0, 515, 0, 0),
(99395, 99278, 5, 94, 515, 0, 0),
(99395, 99279, 15, 245, 515, 0, 0),
(99395, 99280, 21, 168, 515, 0, 0),
(99395, 99396, 23, 104, 515, 0, 0),
(99397, 99397, 0, 0, 515, 0, 0),
(99397, 99275, 10, 225, 515, 0, 0),
(99397, 99276, 10, 135, 515, 0, 0),
(99397, 99277, 20, 225, 515, 0, 0),
(99397, 99431, 20, 135, 515, 0, 0),
(99399, 99399, 0, 0, 515, 0, 0),
(99399, 25792, 22, 142, 515, 0, 0),
(99399, 99284, 5, 190, 515, 0, 0),
(99399, 99286, 11, 113, 515, 0, 0),
(99399, 99428, 22, 160, 515, 0, 0),
(99400, 99400, 0, 0, 515, 0, 0),
(99400, 99269, 7, 226, 515, 0, 0),
(99400, 99270, 14, 226, 515, 0, 0),
(99400, 99271, 7, 140, 515, 0, 0),
(99400, 99401, 14, 140, 515, 0, 0),
(99403, 99403, 0, 0, 515, 0, 0),
(99403, 99247, 19, 256, 515, 0, 0),
(99403, 99248, 14, 87, 515, 0, 0),
(99403, 99249, 11, 338, 515, 0, 0),
(99403, 99394, 13, 180, 515, 0, 0),
(99405, 99405, 0, 0, 515, 0, 0),
(99405, 99289, 21, 255, 515, 0, 0),
(99405, 99290, 11, 118, 515, 0, 0),
(99405, 99291, 17, 206, 515, 0, 0),
(99405, 99404, 9, 328, 515, 0, 0),
(99430, 99430, 0, 0, 515, 0, 0),
(99430, 99267, 10, 44, 515, 0, 0),
(99430, 99268, 21, 216, 515, 0, 0),
(99430, 99306, 13, 283, 515, 0, 0),
(99430, 99429, 15, 151, 515, 0, 0),
(99432, 99432, 0, 0, 515, 0, 0),
(99432, 99245, 14, 67, 515, 0, 0),
(99432, 99266, 11, 319, 515, 0, 0),
(99432, 99316, 16, 152, 515, 0, 0),
(99432, 99433, 17, 229, 515, 0, 0),
(99435, 99435, 0, 0, 515, 0, 0),
(99435, 99318, 22, 277, 515, 0, 0),
(99435, 99319, 14, 64, 515, 0, 0),
(99435, 99329, 5, 256, 515, 0, 0),
(99435, 99436, 19, 167, 515, 0, 0),
(99437, 99437, 0, 0, 515, 0, 0),
(99437, 99322, 3, 128, 515, 0, 0),
(99437, 99323, 12, 116, 515, 0, 0),
(99437, 99330, 10, 295, 515, 0, 0),
(99437, 99446, 12, 213, 515, 0, 0),
(99438, 99438, 0, 0, 515, 0, 0),
(99438, 99320, 10, 140, 515, 0, 0),
(99438, 99321, 19, 223, 515, 0, 0),
(99438, 99337, 10, 313, 515, 0, 0),
(99438, 99439, 22, 106, 515, 0, 0),
(99440, 99440, 0, 0, 515, 0, 0),
(99440, 25954, 16, 87, 515, 0, 0),
(99440, 25957, 8, 332, 515, 0, 0),
(99440, 25970, 14, 172, 515, 0, 0),
(99440, 99333, 19, 246, 515, 0, 0),
(99443, 99443, 0, 0, 515, 0, 0),
(99443, 99313, 13, 95, 515, 0, 0),
(99443, 99331, 17, 180, 515, 0, 0),
(99443, 99332, 22, 241, 515, 0, 0),
(99443, 99442, 7, 306, 515, 0, 0),
(99444, 99444, 0, 0, 515, 0, 0),
(99444, 26193, 12, 281, 515, 0, 0),
(99444, 99334, 17, 108, 515, 0, 0),
(99444, 99335, 15, 188, 515, 0, 0),
(99444, 99445, 13, 25, 515, 0, 0),
(99447, 99447, 0, 0, 515, 0, 0),
(99447, 25997, 15, 117, 515, 0, 0),
(99447, 26009, 9, 283, 515, 0, 0),
(99447, 26192, 17, 8, 515, 0, 0),
(99447, 99441, 12, 86, 515, 0, 0),
(109036, 109036, 0, 0, 515, 0, 0),
(109036, 109238, 3, 179, 515, 0, 0),
(109036, 109318, 24, 95, 515, 0, 0),
(109036, 109329, 13, 73, 515, 0, 0),
(109036, 109447, 16, 136, 515, 0, 0),
(109038, 109038, 0, 0, 515, 0, 0),
(109038, 109276, 6, 105, 515, 0, 0),
(109038, 109277, 19, 204, 515, 0, 0),
(109038, 109278, 10, 258, 515, 0, 0),
(109038, 109279, 17, 156, 515, 0, 0),
(109044, 109044, 0, 0, 515, 0, 0),
(109044, 109459, 11, 295, 515, 0, 0),
(109044, 109460, 15, 149, 515, 0, 0),
(109044, 109461, 12, 210, 515, 0, 0),
(109044, 109462, 5, 73, 515, 0, 0),
(109070, 109070, 0, 0, 515, 0, 0),
(109070, 109310, 14, 144, 515, 0, 0),
(109070, 109311, 16, 200, 515, 0, 0),
(109070, 109312, 5, 270, 515, 0, 0),
(109070, 109313, 11, 80, 515, 0, 0),
(109071, 109071, 0, 0, 515, 0, 0),
(109071, 109314, 14, 131, 515, 0, 0),
(109071, 109315, 15, 191, 515, 0, 0),
(109071, 109316, 5, 52, 515, 0, 0),
(109071, 109317, 11, 257, 515, 0, 0),
(109086, 109086, 0, 0, 515, 0, 0),
(109086, 109340, 18, 200, 515, 0, 0),
(109086, 109341, 6, 142, 515, 0, 0),
(109086, 109342, 15, 248, 515, 0, 0),
(109086, 109343, 21, 158, 515, 0, 0),
(109088, 109088, 0, 0, 515, 0, 0),
(109088, 16196, 14, 82, 515, 0, 0),
(109088, 16197, 15, 277, 515, 0, 0),
(109088, 109344, 6, 355, 515, 0, 0),
(109088, 109413, 7, 173, 515, 0, 0),
(109111, 109111, 0, 0, 515, 0, 0),
(109111, 109371, 15, 119, 515, 0, 0),
(109111, 109373, 12, 255, 515, 0, 0),
(109111, 109374, 4, 44, 515, 0, 0),
(109111, 109381, 14, 180, 515, 0, 0),
(109113, 109113, 0, 0, 515, 0, 0),
(109113, 109375, 3, 290, 515, 0, 0),
(109113, 109376, 18, 265, 515, 0, 0),
(109113, 109377, 17, 215, 515, 0, 0),
(109113, 109378, 13, 156, 515, 0, 0),
(109114, 109114, 0, 0, 515, 0, 0),
(109114, 16192, 7, 317, 515, 0, 0),
(109114, 16193, 10, 88, 515, 0, 0),
(109114, 16194, 14, 231, 515, 0, 0),
(109114, 16195, 13, 161, 515, 0, 0),
(109115, 109115, 0, 0, 515, 0, 0),
(109115, 109372, 13, 195, 515, 0, 0),
(109115, 109379, 12, 43, 515, 0, 0),
(109115, 109380, 4, 158, 515, 0, 0),
(109115, 109469, 12, 316, 515, 0, 0),
(109116, 109116, 0, 0, 515, 0, 0),
(109116, 109386, 14, 141, 515, 0, 0),
(109116, 109387, 8, 63, 515, 0, 0),
(109116, 109388, 9, 314, 515, 0, 0),
(109116, 109389, 11, 214, 515, 0, 0),
(109117, 109117, 0, 0, 515, 0, 0),
(109117, 109391, 9, 45, 515, 0, 0),
(109117, 109392, 16, 194, 515, 0, 0),
(109117, 109393, 8, 188, 515, 0, 0),
(109117, 109394, 15, 117, 515, 0, 0),
(109118, 109118, 0, 0, 515, 0, 0),
(109118, 109395, 8, 187, 515, 0, 0),
(109118, 109396, 15, 254, 515, 0, 0),
(109118, 109397, 19, 152, 515, 0, 0),
(109118, 109398, 10, 60, 515, 0, 0),
(109119, 109119, 0, 0, 515, 0, 0),
(109119, 15013, 13, 259, 515, 0, 0),
(109119, 109399, 7, 348, 515, 0, 0),
(109119, 109400, 8, 153, 515, 0, 0),
(109119, 109401, 18, 207, 515, 0, 0),
(109120, 109120, 0, 0, 515, 0, 0),
(109120, 109414, 7, 123, 515, 0, 0),
(109120, 109415, 12, 229, 515, 0, 0),
(109120, 109416, 8, 97, 515, 0, 0),
(109120, 109417, 5, 207, 515, 0, 0),
(109125, 109125, 0, 0, 515, 0, 0),
(109125, 109419, 10, 83, 515, 0, 0),
(109125, 109420, 15, 215, 515, 0, 0),
(109125, 109421, 7, 292, 515, 0, 0),
(109125, 109422, 15, 154, 515, 0, 0),
(109126, 109126, 0, 0, 515, 0, 0),
(109126, 109423, 19, 242, 515, 0, 0),
(109126, 109424, 16, 192, 515, 0, 0),
(109126, 109425, 5, 277, 515, 0, 0),
(109126, 109426, 11, 129, 515, 0, 0),
(109127, 109127, 0, 0, 515, 0, 0),
(109127, 109427, 13, 101, 515, 0, 0),
(109127, 109428, 12, 238, 515, 0, 0),
(109127, 109429, 15, 165, 515, 0, 0),
(109127, 109430, 5, 359, 515, 0, 0),
(109128, 109128, 0, 0, 515, 0, 0),
(109128, 109431, 5, 26, 515, 0, 0),
(109128, 109432, 15, 190, 515, 0, 0),
(109128, 109433, 14, 123, 515, 0, 0),
(109128, 109434, 10, 260, 515, 0, 0),
(109129, 109129, 0, 0, 515, 0, 0),
(109129, 109435, 14, 243, 515, 0, 0),
(109129, 109436, 13, 172, 515, 0, 0),
(109129, 109437, 4, 354, 515, 0, 0),
(109129, 109438, 14, 102, 515, 0, 0),
(109131, 109131, 0, 0, 515, 0, 0),
(109131, 109439, 8, 246, 515, 0, 0),
(109131, 109440, 20, 205, 515, 0, 0),
(109131, 109441, 7, 106, 515, 0, 0),
(109131, 109443, 18, 161, 515, 0, 0),
(109132, 109132, 0, 0, 515, 0, 0),
(109132, 109442, 12, 220, 515, 0, 0),
(109132, 109444, 14, 79, 515, 0, 0),
(109132, 109445, 9, 144, 515, 0, 0),
(109132, 109446, 21, 160, 515, 0, 0),
(109133, 109133, 0, 0, 515, 0, 0),
(109133, 109251, 15, 246, 515, 0, 0),
(109133, 109448, 19, 141, 515, 0, 0),
(109133, 109449, 5, 4, 515, 0, 0),
(109133, 109450, 8, 169, 515, 0, 0),
(109134, 109134, 0, 0, 515, 0, 0),
(109134, 109451, 5, 51, 515, 0, 0),
(109134, 109452, 11, 278, 515, 0, 0),
(109134, 109453, 12, 192, 515, 0, 0),
(109134, 109454, 15, 126, 515, 0, 0),
(109135, 109135, 0, 0, 515, 0, 0),
(109135, 109455, 13, 217, 515, 0, 0),
(109135, 109456, 12, 287, 515, 0, 0),
(109135, 109457, 15, 152, 515, 0, 0),
(109135, 109458, 8, 34, 515, 0, 0),
(109137, 109137, 0, 0, 515, 0, 0),
(109137, 109463, 11, 214, 515, 0, 0),
(109137, 109464, 14, 141, 515, 0, 0),
(109137, 109465, 8, 63, 515, 0, 0),
(109137, 109466, 9, 314, 515, 0, 0),
(109138, 109138, 0, 0, 515, 0, 0),
(109138, 14869, 11, 147, 515, 0, 0),
(109138, 109332, 11, 244, 515, 0, 0),
(109138, 109467, 19, 211, 515, 0, 0),
(109138, 109468, 5, 39, 515, 0, 0),
(132647, 132647, 0, 0, 515, 0, 0),
(132647, 132642, 12, 143, 515, 0, 0),
(132647, 132645, 19, 222, 515, 0, 0),
(132647, 132646, 20, 283, 515, 0, 0),
(132647, 132648, 9, 0, 515, 0, 0);
