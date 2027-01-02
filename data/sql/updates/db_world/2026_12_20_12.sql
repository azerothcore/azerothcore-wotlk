-- DB update 2026_12_20_11 -> 2026_12_20_12
--
-- Giant Tidecrawler 23929: 60 spawn points from Retail 12.0.1 CO2s, spaced on a ~33 yd grid along the shore and
-- out under the water; they wander up to 15 yd (median 13 yd, 75% within 14.5 yd in WotLK Classic and Retail).
-- AC rows within 25 yd of a CO2 move onto it; AC rows stacked on another one move to the CO2s AC lacked; the six
-- rows the CO2 farm never reached stay where they are. One more stacked row goes.
UPDATE `creature` SET `position_x`=2064.1243, `position_y`=-6154.4556, `position_z`=2.0935, `orientation`=0.9361, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143153; -- Giant Tidecrawler (was 3 yd away, wander 5)
UPDATE `creature` SET `position_x`=2037.2444, `position_y`=-6195.8535, `position_z`=-3.1477, `orientation`=0.3088, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143154; -- Giant Tidecrawler (was 4 yd away, wander 5)
UPDATE `creature` SET `position_x`=1851.316, `position_y`=-6349.4077, `position_z`=-15.6623, `orientation`=4.2796, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143155; -- Giant Tidecrawler (was 264 yd away, wander 5)
UPDATE `creature` SET `position_x`=2076.2534, `position_y`=-6120.213, `position_z`=5.1077, `orientation`=5.5327, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143156; -- Giant Tidecrawler (was 1 yd away, wander 5)
UPDATE `creature` SET `position_x`=2114.4114, `position_y`=-6213.8145, `position_z`=-4.3649, `orientation`=5.062, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143157; -- Giant Tidecrawler (was 1 yd away, wander 5)
UPDATE `creature` SET `position_x`=2118.5261, `position_y`=-6152.2466, `position_z`=1.0178, `orientation`=4.9489, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143158; -- Giant Tidecrawler (was 8 yd away, wander 5)
UPDATE `creature` SET `position_x`=2091.8733, `position_y`=-6257.5103, `position_z`=-10.2849, `orientation`=5.4412, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143159; -- Giant Tidecrawler (was 8 yd away, wander 5)
UPDATE `creature` SET `position_x`=2119.91, `position_y`=-6120.5083, `position_z`=4.3408, `orientation`=4.24, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143160; -- Giant Tidecrawler (was 2 yd away, wander 5)
UPDATE `creature` SET `position_x`=1911.4646, `position_y`=-6339.233, `position_z`=-28.1372, `orientation`=0.8843, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143162; -- Giant Tidecrawler (was 274 yd away, wander 5)
UPDATE `creature` SET `position_x`=2087.0903, `position_y`=-6284.757, `position_z`=-11.5075, `orientation`=1.1037, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143163; -- Giant Tidecrawler (was 106 yd away, wander 5)
UPDATE `creature` SET `position_x`=1815.825, `position_y`=-6249.984, `position_z`=0.9573, `orientation`=2.2851, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143164; -- Giant Tidecrawler (was 7 yd away, wander 5)
UPDATE `creature` SET `position_x`=1782.7075, `position_y`=-6283.874, `position_z`=-7.8894, `orientation`=5.3286, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143165; -- Giant Tidecrawler (was 7 yd away, wander 5)
UPDATE `creature` SET `position_x`=1751.4817, `position_y`=-6317.3135, `position_z`=-11.0095, `orientation`=2.2776, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143166; -- Giant Tidecrawler (was 1 yd away, wander 5)
UPDATE `creature` SET `position_x`=1816.4987, `position_y`=-6317.5503, `position_z`=-13.3809, `orientation`=3.6454, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143167; -- Giant Tidecrawler (was 2 yd away, wander 5)
UPDATE `creature` SET `position_x`=1718.5763, `position_y`=-6348.553, `position_z`=-22.4491, `orientation`=0.0608, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143168; -- Giant Tidecrawler (was 6 yd away, wander 5)
UPDATE `creature` SET `position_x`=1782.653, `position_y`=-6352.504, `position_z`=-14.9732, `orientation`=3.4989, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143169; -- Giant Tidecrawler (was 5 yd away, wander 5)
UPDATE `creature` SET `position_x`=2075.9375, `position_y`=-6208.729, `position_z`=-4.8582, `orientation`=5.2459, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143171; -- Giant Tidecrawler (was 8 yd away, wander 5)
UPDATE `creature` SET `position_x`=2116.0676, `position_y`=-6251.5728, `position_z`=-12.3584, `orientation`=5.2766, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143172; -- Giant Tidecrawler (was 104 yd away, wander 5)
UPDATE `creature` SET `position_x`=2214.1821, `position_y`=-6280.3228, `position_z`=-32.669, `orientation`=2.9727, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143173; -- Giant Tidecrawler (was 213 yd away, wander 5)
UPDATE `creature` SET `position_x`=2282.5676, `position_y`=-6283.887, `position_z`=-28.3695, `orientation`=5.5644, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143174; -- Giant Tidecrawler (was 205 yd away, wander 5)
UPDATE `creature` SET `position_x`=2349.7432, `position_y`=-6283.387, `position_z`=-26.2311, `orientation`=3.5404, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143175; -- Giant Tidecrawler (was 275 yd away, wander 5)
UPDATE `creature` SET `position_x`=2150.1511, `position_y`=-6117.205, `position_z`=3.8283, `orientation`=2.162, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143176; -- Giant Tidecrawler (was 1 yd away, wander 5)
UPDATE `creature` SET `position_x`=2161.5745, `position_y`=-6078.8843, `position_z`=6.4354, `orientation`=5.4956, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143177; -- Giant Tidecrawler (was 7 yd away, wander 5)
UPDATE `creature` SET `position_x`=2183.3352, `position_y`=-6150.108, `position_z`=-2.3085, `orientation`=5.436, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143178; -- Giant Tidecrawler (was 11 yd away, wander 5)
UPDATE `creature` SET `position_x`=2151.1282, `position_y`=-6180.394, `position_z`=-2.9067, `orientation`=4.8614, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143179; -- Giant Tidecrawler (was 3 yd away, wander 5)
UPDATE `creature` SET `position_x`=2219.8542, `position_y`=-6094.612, `position_z`=1.2208, `orientation`=5.47, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143180; -- Giant Tidecrawler (was 5 yd away, wander 5)
UPDATE `creature` SET `position_x`=2206.619, `position_y`=-6148.605, `position_z`=-3.9978, `orientation`=0.1465, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143181; -- Giant Tidecrawler (was 15 yd away, wander 5)
UPDATE `creature` SET `position_x`=2216.7656, `position_y`=-6118.099, `position_z`=-0.0377, `orientation`=5.884, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143182; -- Giant Tidecrawler (was 3 yd away, wander 5)
UPDATE `creature` SET `position_x`=2240.4148, `position_y`=-6172.4736, `position_z`=-2.4259, `orientation`=1.0821, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143183; -- Giant Tidecrawler (was 5 yd away, wander 5)
UPDATE `creature` SET `position_x`=2267.2644, `position_y`=-6148.9165, `position_z`=0.7261, `orientation`=0.8393, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143184; -- Giant Tidecrawler (was 1 yd away, wander 5)
UPDATE `creature` SET `position_x`=2250.3477, `position_y`=-6124.4106, `position_z`=-2.1332, `orientation`=6.031, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143185; -- Giant Tidecrawler (was 10 yd away, wander 5)
UPDATE `creature` SET `position_x`=2251.2588, `position_y`=-6085.1807, `position_z`=-0.5853, `orientation`=5.6157, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143186; -- Giant Tidecrawler (was 7 yd away, wander 5)
UPDATE `creature` SET `position_x`=2282.375, `position_y`=-6119.752, `position_z`=-1.8943, `orientation`=3.7583, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143187; -- Giant Tidecrawler (was 12 yd away, wander 5)
UPDATE `creature` SET `position_x`=2314.684, `position_y`=-6083.146, `position_z`=-3.6568, `orientation`=2.2322, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143188; -- Giant Tidecrawler (was 4 yd away, wander 5)
UPDATE `creature` SET `position_x`=2283.731, `position_y`=-6051.252, `position_z`=1.2959, `orientation`=2.0375, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143189; -- Giant Tidecrawler (was 3 yd away, wander 5)
UPDATE `creature` SET `position_x`=2349.5833, `position_y`=-6050.9204, `position_z`=1.7062, `orientation`=4.4906, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143190; -- Giant Tidecrawler (was 9 yd away, wander 5)
UPDATE `creature` SET `position_x`=2341.6125, `position_y`=-6082.633, `position_z`=1.4981, `orientation`=2.2092, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143191; -- Giant Tidecrawler (was 7 yd away, wander 5)
UPDATE `creature` SET `position_x`=2350.0261, `position_y`=-6116.5034, `position_z`=-4.8873, `orientation`=0.9063, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143192; -- Giant Tidecrawler (was 2 yd away, wander 5)
UPDATE `creature` SET `position_x`=2382.54, `position_y`=-6020.799, `position_z`=1.4725, `orientation`=1.2509, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143193; -- Giant Tidecrawler (was 9 yd away, wander 5)
UPDATE `creature` SET `position_x`=2383.9277, `position_y`=-6065.944, `position_z`=0.6697, `orientation`=0.624, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143194; -- Giant Tidecrawler (was 3 yd away, wander 5)
UPDATE `creature` SET `position_x`=2381.9565, `position_y`=-6086.797, `position_z`=-0.8044, `orientation`=4.641, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143195; -- Giant Tidecrawler (was 6 yd away, wander 5)
UPDATE `creature` SET `position_x`=2414.8577, `position_y`=-6051.5693, `position_z`=-2.7973, `orientation`=5.9969, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143196; -- Giant Tidecrawler (was 11 yd away, wander 5)
UPDATE `creature` SET `position_x`=2445.5122, `position_y`=-6089.25, `position_z`=-9.6997, `orientation`=2.0871, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143198; -- Giant Tidecrawler (was 9 yd away, wander 5)
UPDATE `creature` SET `position_x`=2439.552, `position_y`=-6130.088, `position_z`=1.682, `orientation`=2.6692, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143199; -- Giant Tidecrawler (was 1 yd away, wander 5)
UPDATE `creature` SET `position_x`=2422.1042, `position_y`=-6116.2637, `position_z`=1.5693, `orientation`=0.6281, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143200; -- Giant Tidecrawler (was 9 yd away, wander 5)
UPDATE `creature` SET `position_x`=2448.3977, `position_y`=-6150.8784, `position_z`=-12.8799, `orientation`=2.4799, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143201; -- Giant Tidecrawler (was 8 yd away, wander 5)
UPDATE `creature` SET `position_x`=2482.6423, `position_y`=-6117.205, `position_z`=-16.0646, `orientation`=2.6668, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143202; -- Giant Tidecrawler (was 2 yd away, wander 5)
UPDATE `creature` SET `position_x`=2416.2102, `position_y`=-6181.0503, `position_z`=-9.8816, `orientation`=3.9817, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143203; -- Giant Tidecrawler (was 1 yd away, wander 5)
UPDATE `creature` SET `position_x`=2520.5088, `position_y`=-6187.3125, `position_z`=-13.9702, `orientation`=3.208, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143204; -- Giant Tidecrawler (was 5 yd away, wander 5)
UPDATE `creature` SET `position_x`=2485.1216, `position_y`=-6218.7085, `position_z`=-11.3293, `orientation`=3.2716, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143205; -- Giant Tidecrawler (was 6 yd away, wander 5)
UPDATE `creature` SET `position_x`=2350.29, `position_y`=-6181.028, `position_z`=-2.9746, `orientation`=0.6826, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143206; -- Giant Tidecrawler (was 11 yd away, wander 5)
UPDATE `creature` SET `position_x`=2450.7432, `position_y`=-6251.8438, `position_z`=-23.6188, `orientation`=5.1542, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143207; -- Giant Tidecrawler (was 1 yd away, wander 5)
UPDATE `creature` SET `position_x`=2313.8445, `position_y`=-6168.468, `position_z`=1.7192, `orientation`=2.6198, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143208; -- Giant Tidecrawler (was 12 yd away, wander 5)
UPDATE `creature` SET `position_x`=2282.5383, `position_y`=-6182.8193, `position_z`=-2.9722, `orientation`=0.9523, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143209; -- Giant Tidecrawler (was 10 yd away, wander 5)
UPDATE `creature` SET `position_x`=2148.7327, `position_y`=-6217.455, `position_z`=-8.5677, `orientation`=0.0822, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143210; -- Giant Tidecrawler (was 3 yd away, wander 5)
UPDATE `creature` SET `position_x`=2415.3843, `position_y`=-6281.3896, `position_z`=-28.5117, `orientation`=3.9844, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143211; -- Giant Tidecrawler (was 302 yd away, wander 5)
UPDATE `creature` SET `position_x`=2183.2761, `position_y`=-6251.009, `position_z`=-15.6964, `orientation`=5.0279, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143212; -- Giant Tidecrawler (was 2 yd away, wander 5)
UPDATE `creature` SET `position_x`=1850.7048, `position_y`=-6283.9775, `position_z`=-3.3047, `orientation`=5.6381, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143213; -- Giant Tidecrawler (was 4 yd away, wander 5)
UPDATE `creature` SET `position_x`=1918.9022, `position_y`=-6285.242, `position_z`=-29.8558, `orientation`=2.4122, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143218; -- Giant Tidecrawler (was 4 yd away, wander 5)
UPDATE `creature` SET `position_x`=1882.6641, `position_y`=-6318.1255, `position_z`=-18.2396, `orientation`=2.6884, `wander_distance`=15, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=23929 AND `guid`=143219; -- Giant Tidecrawler (was 9 yd away, wander 5)
UPDATE `creature` SET `wander_distance`=15 WHERE `id`=23929 AND `guid` IN (143161, 143197, 143214, 143215, 143216, 143217); -- Giant Tidecrawler (was wander 5)
DELETE FROM `creature` WHERE `id`=23929 AND `guid` IN (143170);

-- Derelict Strand ships: Forsaken Deckhands board the two Alliance ships and fight the North Fleet Marines without
-- end (WotLK Classic and Retail). Deckhands spawn already fighting the nearest Marine, Kidney Shot it about every 13 s
-- (9.7-22.6 s, first 8-9 s in) and die to the Marines after about 224 s; the body goes 18 s after death and a new
-- Deckhand spawns 5 s later (23 s after death; was 300 s). Marines wait with weapons ready, attack 2.8-6.5 s after
-- spawning and Shoot about every 3.3 s (3.2-6.5 s) when far enough. They rarely die and come back after 4-5 minutes,
-- which AC already gives them. The 20 Deckhands on the west wreck are corpses (Permanent Feign Death, unit_flags
-- 0x20040300, unit_flags2 2049); the others fight, so the corpse look moves from the template to those 20 rows.
UPDATE `creature_template` SET `unit_flags`=0, `AIName`='SmartAI', `VerifiedBuild`=54261 WHERE `entry`=23982; -- Forsaken Deckhand (was unit_flags 537133824)
UPDATE `creature_template` SET `AIName`='SmartAI', `VerifiedBuild`=54261 WHERE `entry`=23983; -- North Fleet Marine
DELETE FROM `creature_template_addon` WHERE `entry` IN (23982, 23983);
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(23982, 0, 0, 0, 1, 333, 0, ''), -- Forsaken Deckhand (was bytes1 1, aura 29266)
(23983, 0, 0, 0, 1, 333, 0, ''); -- North Fleet Marine
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88486; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88487; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88488; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88489; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88490; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88491; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88492; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88493; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88494; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88495; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88496; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88497; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88498; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88499; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88500; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88501; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88502; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88503; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88504; -- Forsaken Deckhand, corpse on the west wreck
UPDATE `creature` SET `unit_flags`=537133824, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88505; -- Forsaken Deckhand, corpse on the west wreck
DELETE FROM `creature_addon` WHERE `guid` IN (88486, 88487, 88488, 88489, 88490, 88491, 88492, 88493, 88494, 88495, 88496, 88497, 88498, 88499, 88500, 88501, 88502, 88503, 88504, 88505);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(88486, 0, 0, 0, 1, 0, 0, '29266'),
(88487, 0, 0, 0, 1, 0, 0, '29266'),
(88488, 0, 0, 0, 1, 0, 0, '29266'),
(88489, 0, 0, 0, 1, 0, 0, '29266'),
(88490, 0, 0, 0, 1, 0, 0, '29266'),
(88491, 0, 0, 0, 1, 0, 0, '29266'),
(88492, 0, 0, 0, 1, 0, 0, '29266'),
(88493, 0, 0, 0, 1, 0, 0, '29266'),
(88494, 0, 0, 0, 1, 0, 0, '29266'),
(88495, 0, 0, 0, 1, 0, 0, '29266'),
(88496, 0, 0, 0, 1, 0, 0, '29266'),
(88497, 0, 0, 0, 1, 0, 0, '29266'),
(88498, 0, 0, 0, 1, 0, 0, '29266'),
(88499, 0, 0, 0, 1, 0, 0, '29266'),
(88500, 0, 0, 0, 1, 0, 0, '29266'),
(88501, 0, 0, 0, 1, 0, 0, '29266'),
(88502, 0, 0, 0, 1, 0, 0, '29266'),
(88503, 0, 0, 0, 1, 0, 0, '29266'),
(88504, 0, 0, 0, 1, 0, 0, '29266'),
(88505, 0, 0, 0, 1, 0, 0, '29266'); -- Forsaken Deckhand corpses, Permanent Feign Death
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88506; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88507; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88508; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88509; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88510; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88511; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88512; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88513; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88514; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88515; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88516; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88517; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88518; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88519; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88520; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88521; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88522; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88523; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88524; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88525; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88526; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88527; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88528; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88529; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88530; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88531; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88532; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23982 AND `guid`=88533; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88534; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88535; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88536; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88537; -- Forsaken Deckhand, on its sniffed spot
UPDATE `creature` SET `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23982 AND `guid`=88538; -- Forsaken Deckhand, on its sniffed spot
DELETE FROM `creature` WHERE `guid` IN (52708) AND `id`=23982;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52708, 23982, 571, 0, 0, 1, 1, 1, 1672.2458, -6490.9634, 11.5566, 4.119, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL); -- Forsaken Deckhand, fights the Marine beside it
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=86931; -- North Fleet Marine (was MovementType 1, wander 5)
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23983 AND `guid`=87051; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23983 AND `guid`=88079; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23983 AND `guid`=88080; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88081; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23983 AND `guid`=88082; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88083; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88084; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88085; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88086; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88087; -- North Fleet Marine (was MovementType 1, wander 5)
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88088; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23983 AND `guid`=88089; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88090; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23983 AND `guid`=88091; -- North Fleet Marine
UPDATE `creature` SET `position_x`=1631.2334, `position_y`=-6476.651, `position_z`=5.9046, `orientation`=0.2094, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88092; -- North Fleet Marine (was 6.7 yd away, never seen there)
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88093; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88094; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88095; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88096; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88097; -- North Fleet Marine
UPDATE `creature` SET `position_x`=1656.9661, `position_y`=-6504.2886, `position_z`=14.2765, `orientation`=3.9968, `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88098; -- North Fleet Marine (was 2.5 yd away, never seen there)
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88099; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88100; -- North Fleet Marine
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88101; -- North Fleet Marine (was MovementType 1, wander 5)
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23983 AND `guid`=88102; -- North Fleet Marine
DELETE FROM `creature_addon` WHERE `guid` IN (86931, 88081, 88088); -- North Fleet Marine emote 333 is on the template now
DELETE FROM `creature` WHERE `guid` IN (52709, 52710, 52711, 52712, 52713, 52714) AND `id`=23983;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52709, 23983, 571, 0, 0, 1, 1, 1, 1679.5918, -6485.943, 7.8256, 2.5656, 180, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL),
(52710, 23983, 571, 0, 0, 1, 1, 1, 1682.1139, -6489.2896, 0.4993, 5.6549, 180, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL),
(52711, 23983, 571, 0, 0, 1, 1, 1, 1662.4988, -6508.3457, 0.4954, 4.3284, 180, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL),
(52712, 23983, 571, 0, 0, 1, 1, 1, 1692.0803, -6478.714, 4.5694, 5.1487, 180, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL),
(52713, 23983, 571, 0, 0, 1, 1, 1, 1671.2902, -6491.719, 12.8767, 0.6458, 180, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL),
(52714, 23983, 571, 0, 0, 1, 1, 1, 1650.5233, -6516.266, 0.8827, 2.7402, 180, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL); -- North Fleet Marine
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (23982, 23983) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23982, 0, 0, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 19, 23983, 30, 0, 0, 0, 0, 0, 0, 'Forsaken Deckhand - On Respawn - Start Attacking Closest North Fleet Marine'),
(23982, 0, 1, 0, 1, 0, 100, 0, 2000, 4000, 4000, 4000, 0, 0, 49, 0, 0, 0, 0, 0, 0, 19, 23983, 30, 0, 0, 0, 0, 0, 0, 'Forsaken Deckhand - Out of Combat - Start Attacking Closest North Fleet Marine'),
(23982, 0, 2, 0, 0, 0, 100, 0, 8000, 9000, 9700, 22600, 0, 0, 11, 49616, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Deckhand - In Combat - Cast ''Kidney Shot'''),
(23982, 0, 3, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 5, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Deckhand - On Just Died - Despawn In 18000 ms (Respawn 5 s)'),
(23983, 0, 0, 0, 1, 0, 100, 0, 2800, 6500, 3000, 6000, 0, 0, 49, 0, 0, 0, 0, 0, 0, 19, 23982, 30, 0, 0, 0, 0, 0, 0, 'North Fleet Marine - Out of Combat - Start Attacking Closest Forsaken Deckhand'),
(23983, 0, 1, 0, 0, 0, 100, 0, 3200, 6500, 3200, 6500, 0, 0, 11, 15547, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Marine - In Combat - Cast ''Shoot''');
-- Captain Harker yells one of four lines every 90-180 s (38 gaps, WotLK Classic and Retail)
DELETE FROM `creature_text` WHERE `CreatureID`=24037;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(24037, 0, 0, 'Don''t let them take the Windrunner you worthless mutts!  Stand your ground!', 14, 0, 100, 0, 0, 0, 22653, 0, 'Captain Harker'),
(24037, 0, 1, 'Kick these Alliance mongrels off our ships!', 14, 0, 100, 0, 0, 0, 22655, 0, 'Captain Harker'),
(24037, 0, 2, 'Defend our cannons at all costs!', 14, 0, 100, 0, 0, 0, 22656, 0, 'Captain Harker'),
(24037, 0, 3, 'I''m going to gut the lookouts that scouted these reefs!  We walked right into their blasted trap!', 14, 0, 100, 0, 0, 0, 22654, 0, 'Captain Harker');
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=24037;
DELETE FROM `smart_scripts` WHERE `entryorguid`=24037 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24037, 0, 0, 0, 1, 0, 100, 0, 90000, 180000, 90000, 180000, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Captain Harker - Out of Combat - Say Line 0');

-- North Fleet Reservist 24120: 86 spawn points from Retail 12.0.1 CO2s (respawns land on the same point to 0.1 yd;
-- every WotLK Classic sniff of the camp sees 86-87 of them). They spawn standing and wander up to 7 yd (90% of moves
-- in WotLK Classic), not lying dead. A Plague Vial hit makes one cast its kill credit on the player, lie down dead
-- (stand state 7) and yell in about 12% of hits. In both WotLK Classic and Retail it then stays down for good,
-- which leaves the camp empty for everyone after it; here it despawns 5 s later and is back 31 s after that, the
-- respawn the Retail CO2s show after a kill (death to CO2 median 31 s). Killed ones leave their body 31 s.
UPDATE `creature_template_addon` SET `bytes1`=0 WHERE `entry`=24120; -- North Fleet Reservist (was 7, dead)
UPDATE `creature` SET `position_x`=618.33, `position_y`=-6754.4595, `position_z`=5.3676, `orientation`=2.8389, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85326; -- North Fleet Reservist (was 6.7 yd away, standing still)
UPDATE `creature` SET `position_x`=731.7759, `position_y`=-6836.8423, `position_z`=18.2352, `orientation`=0.9813, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85327; -- North Fleet Reservist (was 3.1 yd away, standing still)
UPDATE `creature` SET `position_x`=593.3162, `position_y`=-6871.2104, `position_z`=12.2271, `orientation`=4.0143, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85328; -- North Fleet Reservist (was 8.7 yd away, standing still)
UPDATE `creature` SET `position_x`=577.5436, `position_y`=-6773.5747, `position_z`=17.8223, `orientation`=5.1165, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85329; -- North Fleet Reservist (was 2.9 yd away, standing still)
UPDATE `creature` SET `position_x`=554.9874, `position_y`=-6876.9995, `position_z`=16.8615, `orientation`=4.2761, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85330; -- North Fleet Reservist (was 5.8 yd away, standing still)
UPDATE `creature` SET `position_x`=770.3513, `position_y`=-6717.386, `position_z`=11.1533, `orientation`=1.4493, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85331; -- North Fleet Reservist (was 6.4 yd away, standing still)
UPDATE `creature` SET `position_x`=752.7073, `position_y`=-6837.7993, `position_z`=11.6251, `orientation`=3.1038, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85332; -- North Fleet Reservist (was 6.9 yd away, standing still)
UPDATE `creature` SET `position_x`=847.0003, `position_y`=-6561.1636, `position_z`=18.9393, `orientation`=4.1699, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85333; -- North Fleet Reservist (was 8.6 yd away, standing still)
UPDATE `creature` SET `position_x`=571.725, `position_y`=-6877.258, `position_z`=11.2066, `orientation`=4.4454, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85334; -- North Fleet Reservist (was 0.6 yd away, standing still)
UPDATE `creature` SET `position_x`=592.5037, `position_y`=-6761.5923, `position_z`=11.3743, `orientation`=0.5154, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85335; -- North Fleet Reservist (was 2.7 yd away, standing still)
UPDATE `creature` SET `position_x`=626.0598, `position_y`=-6763.94, `position_z`=5.3685, `orientation`=2.8879, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85336; -- North Fleet Reservist (was 6.8 yd away, standing still)
UPDATE `creature` SET `position_x`=787.0912, `position_y`=-6818.12, `position_z`=17.8387, `orientation`=3.8467, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85337; -- North Fleet Reservist (was 5.6 yd away, standing still)
UPDATE `creature` SET `position_x`=919.2211, `position_y`=-6629.3135, `position_z`=5.482, `orientation`=2.0969, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85338; -- North Fleet Reservist (was 5.2 yd away, standing still)
UPDATE `creature` SET `position_x`=755.5136, `position_y`=-6720.003, `position_z`=15.8684, `orientation`=0.0428, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85339; -- North Fleet Reservist (was 2.8 yd away, standing still)
UPDATE `creature` SET `position_x`=878.6218, `position_y`=-6772.372, `position_z`=16.4425, `orientation`=2.8267, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85340; -- North Fleet Reservist (was 5.0 yd away, standing still)
UPDATE `creature` SET `position_x`=797.2494, `position_y`=-6703.2354, `position_z`=16.8813, `orientation`=0.9653, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85341; -- North Fleet Reservist (was 1.9 yd away, standing still)
UPDATE `creature` SET `position_x`=598.7422, `position_y`=-6877.2866, `position_z`=5.2939, `orientation`=3.4809, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85342; -- North Fleet Reservist (was 0.8 yd away, standing still)
UPDATE `creature` SET `position_x`=780.9868, `position_y`=-6820.842, `position_z`=16.2641, `orientation`=0.3283, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85343; -- North Fleet Reservist (was 1.4 yd away, standing still)
UPDATE `creature` SET `position_x`=914.1401, `position_y`=-6758.8335, `position_z`=5.3716, `orientation`=3.7419, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85344; -- North Fleet Reservist (was 3.0 yd away, standing still)
UPDATE `creature` SET `position_x`=583.5436, `position_y`=-6877.2725, `position_z`=10.7125, `orientation`=3.3804, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85345; -- North Fleet Reservist (was 5.4 yd away, standing still)
UPDATE `creature` SET `position_x`=775.5219, `position_y`=-6825.5835, `position_z`=9.3687, `orientation`=3.718, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85346; -- North Fleet Reservist (was 2.2 yd away, standing still)
UPDATE `creature` SET `position_x`=926.3852, `position_y`=-6622.6357, `position_z`=16.5294, `orientation`=3.6994, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85347; -- North Fleet Reservist (was 14.1 yd away, standing still)
UPDATE `creature` SET `position_x`=741.3304, `position_y`=-6837.491, `position_z`=16.4073, `orientation`=3.2413, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85348; -- North Fleet Reservist (was 5.4 yd away, standing still)
UPDATE `creature` SET `position_x`=748.2805, `position_y`=-6826.5156, `position_z`=11.6822, `orientation`=0.2579, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85349; -- North Fleet Reservist (was 3.8 yd away, standing still)
UPDATE `creature` SET `position_x`=768.7122, `position_y`=-6822.4263, `position_z`=7.6616, `orientation`=4.3499, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85350; -- North Fleet Reservist (was 0.8 yd away, standing still)
UPDATE `creature` SET `position_x`=563.5141, `position_y`=-6877.9507, `position_z`=10.3449, `orientation`=2.6504, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85351; -- North Fleet Reservist (was 1.1 yd away, standing still)
UPDATE `creature` SET `position_x`=892.0403, `position_y`=-6765.6465, `position_z`=11.3007, `orientation`=1.0767, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85352; -- North Fleet Reservist (was 6.2 yd away, standing still)
UPDATE `creature` SET `position_x`=561.5981, `position_y`=-6869.28, `position_z`=15.4878, `orientation`=5.5243, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85353; -- North Fleet Reservist (was 2.3 yd away, standing still)
UPDATE `creature` SET `position_x`=785.8914, `position_y`=-6707.9053, `position_z`=12.2586, `orientation`=2.9731, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85354; -- North Fleet Reservist (was 4.5 yd away, standing still)
UPDATE `creature` SET `position_x`=584.2347, `position_y`=-6767.1597, `position_z`=16.1042, `orientation`=1.8298, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85355; -- North Fleet Reservist (was 2.2 yd away, standing still)
UPDATE `creature` SET `position_x`=901.1002, `position_y`=-6624.5034, `position_z`=11.0886, `orientation`=6.2585, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85356; -- North Fleet Reservist (was 6.4 yd away, standing still)
UPDATE `creature` SET `position_x`=921.7652, `position_y`=-6749.211, `position_z`=17.0476, `orientation`=3.3778, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85357; -- North Fleet Reservist (was 2.4 yd away, standing still)
UPDATE `creature` SET `position_x`=607.1682, `position_y`=-6865.882, `position_z`=17.2887, `orientation`=3.4509, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85358; -- North Fleet Reservist (was 1.8 yd away, standing still)
UPDATE `creature` SET `position_x`=616.4816, `position_y`=-6761.79, `position_z`=11.6215, `orientation`=0.4223, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85359; -- North Fleet Reservist (was 3.3 yd away, standing still)
UPDATE `creature` SET `position_x`=683.0916, `position_y`=-6655.5327, `position_z`=16.1584, `orientation`=5.0485, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85360; -- North Fleet Reservist (was 0.0 yd away, standing still)
UPDATE `creature` SET `position_x`=896.3922, `position_y`=-6633.865, `position_z`=11.43, `orientation`=1.1502, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85361; -- North Fleet Reservist (was 2.3 yd away, standing still)
UPDATE `creature` SET `position_x`=677.3486, `position_y`=-6650.4673, `position_z`=17.0088, `orientation`=0.6414, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85362; -- North Fleet Reservist (was 7.8 yd away, standing still)
UPDATE `creature` SET `position_x`=789.966, `position_y`=-6711.1216, `position_z`=5.3939, `orientation`=3.4509, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85363; -- North Fleet Reservist (was 0.6 yd away, standing still)
UPDATE `creature` SET `position_x`=900.5864, `position_y`=-6764.7026, `position_z`=10.9209, `orientation`=5.0873, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85364; -- North Fleet Reservist (was 5.2 yd away, standing still)
UPDATE `creature` SET `position_x`=570.3527, `position_y`=-6866.9985, `position_z`=11.2274, `orientation`=4.2077, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85365; -- North Fleet Reservist (was 9.5 yd away, standing still)
UPDATE `creature` SET `position_x`=588.9731, `position_y`=-6774.1753, `position_z`=15.7093, `orientation`=5.6542, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85366; -- North Fleet Reservist (was 11.4 yd away, standing still)
UPDATE `creature` SET `position_x`=757.576, `position_y`=-6831.127, `position_z`=11.4508, `orientation`=0.0849, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85367; -- North Fleet Reservist (was 5.8 yd away, standing still)
UPDATE `creature` SET `position_x`=777.501, `position_y`=-6818.999, `position_z`=5.665, `orientation`=2.7509, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85368; -- North Fleet Reservist (was 1.0 yd away, standing still)
UPDATE `creature` SET `position_x`=795.3112, `position_y`=-6576.0044, `position_z`=16.7632, `orientation`=3.5177, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85369; -- North Fleet Reservist (was 7.5 yd away, standing still)
UPDATE `creature` SET `position_x`=631.5455, `position_y`=-6758.3066, `position_z`=17.1048, `orientation`=3.18, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85371; -- North Fleet Reservist (was 0.7 yd away, standing still)
UPDATE `creature` SET `position_x`=834.5393, `position_y`=-6563.6274, `position_z`=5.841, `orientation`=2.5318, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85376; -- North Fleet Reservist (was 1.3 yd away, standing still)
UPDATE `creature` SET `position_x`=593.596, `position_y`=-6864.7446, `position_z`=5.2936, `orientation`=6.2033, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85377; -- North Fleet Reservist (was 7.0 yd away, standing still)
UPDATE `creature` SET `position_x`=753.063, `position_y`=-6712.9062, `position_z`=15.8412, `orientation`=1.3946, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85452; -- North Fleet Reservist (was 2.0 yd away, standing still)
UPDATE `creature` SET `position_x`=717.7622, `position_y`=-6647.9023, `position_z`=5.8297, `orientation`=0.55, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85453; -- North Fleet Reservist (was 185.8 yd away, standing still)
UPDATE `creature` SET `position_x`=771.5925, `position_y`=-6830.2603, `position_z`=11.4681, `orientation`=0.4326, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85454; -- North Fleet Reservist (was 4.6 yd away, standing still)
UPDATE `creature` SET `position_x`=844.7208, `position_y`=-6568.008, `position_z`=18.0137, `orientation`=0.712, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85455; -- North Fleet Reservist (was 2.3 yd away, standing still)
UPDATE `creature` SET `position_x`=914.1688, `position_y`=-6620.306, `position_z`=5.4819, `orientation`=5.619, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85456; -- North Fleet Reservist (was 7.6 yd away, standing still)
UPDATE `creature` SET `position_x`=601.9872, `position_y`=-6874.6226, `position_z`=15.9351, `orientation`=0.8609, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85457; -- North Fleet Reservist (was 8.9 yd away, standing still)
UPDATE `creature` SET `position_x`=582.1585, `position_y`=-6864.748, `position_z`=10.7268, `orientation`=3.6129, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85458; -- North Fleet Reservist (was 0.5 yd away, standing still)
UPDATE `creature` SET `position_x`=763.7909, `position_y`=-6708.931, `position_z`=11.2741, `orientation`=5.9615, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85459; -- North Fleet Reservist (was 2.3 yd away, standing still)
UPDATE `creature` SET `position_x`=903.3148, `position_y`=-6748.4097, `position_z`=5.373, `orientation`=0.812, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85460; -- North Fleet Reservist (was 3.3 yd away, standing still)
UPDATE `creature` SET `position_x`=879.9662, `position_y`=-6762.5674, `position_z`=15.4238, `orientation`=3.7651, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85461; -- North Fleet Reservist (was 4.6 yd away, standing still)
UPDATE `creature` SET `position_x`=603.3572, `position_y`=-6757.762, `position_z`=10.9034, `orientation`=6.0671, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85462; -- North Fleet Reservist (was 5.3 yd away, standing still)
UPDATE `creature` SET `position_x`=836.3292, `position_y`=-6562.403, `position_z`=16.4023, `orientation`=0.1685, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85463; -- North Fleet Reservist (was 6.4 yd away, standing still)
UPDATE `creature` SET `position_x`=617.3096, `position_y`=-6769.6836, `position_z`=5.3692, `orientation`=6.2715, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85464; -- North Fleet Reservist (was 1.9 yd away, standing still)
UPDATE `creature` SET `position_x`=916.5413, `position_y`=-6748.727, `position_z`=15.9535, `orientation`=4.6399, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85465; -- North Fleet Reservist (was 7.4 yd away, standing still)
UPDATE `creature` SET `position_x`=786.0383, `position_y`=-6826.6294, `position_z`=17.0193, `orientation`=0.7297, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85466; -- North Fleet Reservist (was 2.3 yd away, standing still)
UPDATE `creature` SET `position_x`=933.2741, `position_y`=-6616.6274, `position_z`=18.5556, `orientation`=4.8837, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85467; -- North Fleet Reservist (was 5.3 yd away, standing still)
UPDATE `creature` SET `position_x`=883.9331, `position_y`=-6634.8975, `position_z`=16.2121, `orientation`=1.0409, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85468; -- North Fleet Reservist (was 4.7 yd away, standing still)
UPDATE `creature` SET `position_x`=814.6971, `position_y`=-6568.622, `position_z`=11.4645, `orientation`=0.8695, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85469; -- North Fleet Reservist (was 3.8 yd away, standing still)
UPDATE `creature` SET `position_x`=601.9026, `position_y`=-6771.002, `position_z`=11.1525, `orientation`=3.4932, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85470; -- North Fleet Reservist (was 1.2 yd away, standing still)
UPDATE `creature` SET `position_x`=745.3331, `position_y`=-6720.0146, `position_z`=17.7757, `orientation`=4.9226, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85471; -- North Fleet Reservist (was 8.1 yd away, standing still)
UPDATE `creature` SET `position_x`=887.2902, `position_y`=-6759.6025, `position_z`=11.3172, `orientation`=3.3093, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85472; -- North Fleet Reservist (was 0.1 yd away, standing still)
UPDATE `creature` SET `position_x`=806.461, `position_y`=-6580.7544, `position_z`=11.8913, `orientation`=3.1289, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85473; -- North Fleet Reservist (was 6.2 yd away, standing still)
UPDATE `creature` SET `position_x`=760.3772, `position_y`=-6823.6914, `position_z`=11.1807, `orientation`=5.5028, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85474; -- North Fleet Reservist (was 4.4 yd away, standing still)
UPDATE `creature` SET `position_x`=761.3422, `position_y`=-6836.008, `position_z`=11.2551, `orientation`=6.1453, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85475; -- North Fleet Reservist (was 3.3 yd away, standing still)
UPDATE `creature` SET `position_x`=736.8216, `position_y`=-6831.4546, `position_z`=16.9543, `orientation`=0.8313, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85476; -- North Fleet Reservist (was 3.7 yd away, standing still)
UPDATE `creature` SET `position_x`=829.5436, `position_y`=-6571.7285, `position_z`=12.4872, `orientation`=3.8466, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85477; -- North Fleet Reservist (was 0.5 yd away, standing still)
UPDATE `creature` SET `position_x`=626.3757, `position_y`=-6752.1113, `position_z`=16.4568, `orientation`=3.9712, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85479; -- North Fleet Reservist (was 4.2 yd away, standing still)
UPDATE `creature` SET `position_x`=773.1118, `position_y`=-6834.637, `position_z`=5.6657, `orientation`=2.1097, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85480; -- North Fleet Reservist (was 7.7 yd away, standing still)
UPDATE `creature` SET `position_x`=813.7267, `position_y`=-6576.1943, `position_z`=11.5946, `orientation`=0.5938, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85481; -- North Fleet Reservist (was 3.3 yd away, standing still)
UPDATE `creature` SET `position_x`=923.5761, `position_y`=-6754.0547, `position_z`=16.9562, `orientation`=3.655, `MovementType`=1, `wander_distance`=7, `VerifiedBuild`=66044, `CreateObject`=2 WHERE `id`=24120 AND `guid`=85482; -- North Fleet Reservist (was 3.2 yd away, standing still)
DELETE FROM `creature` WHERE `guid` IN (52715, 52716, 52717, 52718, 52719, 52721, 52722, 52839, 52840) AND `id`=24120;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52715, 24120, 571, 0, 0, 1, 1, 1, 798.6874, -6580.5713, 16.306, 5.1138, 180, 7, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52716, 24120, 571, 0, 0, 1, 1, 1, 699.7864, -6638.7515, 11.2959, 5.8785, 180, 7, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52717, 24120, 571, 0, 0, 1, 1, 1, 693.4945, -6646.592, 11.7347, 3.9521, 180, 7, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52718, 24120, 571, 0, 0, 1, 1, 1, 703.5202, -6651.469, 11.2867, 3.8459, 180, 7, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52719, 24120, 571, 0, 0, 1, 1, 1, 688.9216, -6654.8447, 11.9138, 4.3784, 180, 7, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52721, 24120, 571, 0, 0, 1, 1, 1, 712.3079, -6645.6426, 12.2895, 0.6229, 180, 7, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52722, 24120, 571, 0, 0, 1, 1, 1, 724.6155, -6639.8174, 17.3313, 1.8574, 180, 7, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52839, 24120, 571, 0, 0, 1, 1, 1, 731.3436, -6640.1836, 18.8692, 2.5157, 180, 7, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52840, 24120, 571, 0, 0, 1, 1, 1, 707.6504, -6634.5225, 5.8301, 4.8596, 180, 7, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL); -- North Fleet Reservist
DELETE FROM `creature_text` WHERE `CreatureID`=24120;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(24120, 0, 0, 'Someone shoot that bat down!', 14, 0, 100, 0, 0, 0, 22835, 0, 'North Fleet Reservist'),
(24120, 0, 1, 'That liquid... it reeks!', 14, 0, 100, 0, 0, 0, 22837, 0, 'North Fleet Reservist'),
(24120, 0, 2, 'I don''t feel so good...', 14, 0, 100, 0, 0, 0, 22836, 0, 'North Fleet Reservist'),
(24120, 0, 3, 'Help!  My eyes!', 14, 0, 100, 0, 0, 0, 22834, 0, 'North Fleet Reservist'),
(24120, 1, 0, 'It was awful... I dreamt I was fighting against my friends.', 12, 0, 100, 0, 0, 0, 35293, 0, 'North Fleet Reservist'); -- the last line is never heard on a vial hit (was in group 0)
DELETE FROM `creature_text_locale` WHERE `CreatureID`=24120;
INSERT INTO `creature_text_locale` (`CreatureID`, `GroupID`, `ID`, `Locale`, `Text`) VALUES
(24120, 0, 0, 'koKR', '아무나 저 박쥐 좀 추락시켜!'),
(24120, 0, 1, 'koKR', '무슨 액체지... 악취가 나!'),
(24120, 0, 2, 'koKR', '기분이 이상해...'),
(24120, 0, 3, 'koKR', '아악! 눈이 아파!'),
(24120, 1, 0, 'koKR', '끔찍했어요... 꿈에서 저는 친구들의 적이 되어 싸웠었어요.'),
(24120, 0, 0, 'zhCN', '谁把那只蝙蝠给我打下来！'),
(24120, 0, 1, 'zhCN', '这液体……真是难闻！'),
(24120, 0, 2, 'zhCN', '感觉有点不对劲…'),
(24120, 0, 3, 'zhCN', '这是怎么了！'),
(24120, 1, 0, 'zhCN', '这真可怕……我梦见我正在和自己的朋友作战。');
DELETE FROM `smart_scripts` WHERE `entryorguid`=24120 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24120, 0, 0, 1, 8, 1, 100, 0, 43115, 0, 0, 0, 0, 0, 11, 43138, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Reservist - On Spellhit ''Plague Vial'' - Cast ''North Fleet Reservist Kill Credit'''),
(24120, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Reservist - On Spellhit - Set Event Phase 2'),
(24120, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 235, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Reservist - On Spellhit - Pause Movement'),
(24120, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 7, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Reservist - On Spellhit - Set Flag Standstate Dead'),
(24120, 0, 4, 5, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 5000, 31, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Reservist - On Spellhit - Despawn In 5000 ms (Respawn 31 s)'),
(24120, 0, 5, 0, 61, 0, 12, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Reservist - On Spellhit - Say Line 0'),
(24120, 0, 6, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Reservist - On Reset - Set Event Phase 1'),
(24120, 0, 7, 0, 0, 0, 100, 0, 2000, 2000, 0, 0, 0, 0, 11, 15496, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Reservist - In Combat - Cast ''Cleave'' (once)'),
(24120, 0, 8, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 31000, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Reservist - On Just Died - Despawn In 31000 ms (Respawn 1 s)');

-- Daggercap Hammerhead 23785: 7-8 sharks per WotLK Classic sniff (8-13 in Retail) swim the waters off Bleeding Vale
-- and the Derelict Strand; AC had none here. Each keeps to its own stretch of water (legs about 20 yd). Four spawn
-- at Retail 12.0.1 CO2s; the other four sit at the centre of the stretches the sightings cluster into, with the
-- wander radius 75% of that stretch's sightings fall within.
DELETE FROM `creature` WHERE `guid` IN (52841, 52842, 52843, 52844, 52845, 52846, 52847, 52848) AND `id`=23785;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(52841, 23785, 571, 0, 0, 1, 1, 0, 2516.8604, -6236.9116, -32.1795, 2.0113, 300, 40, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52842, 23785, 571, 0, 0, 1, 1, 0, 2275.0747, -6288.858, -29.1967, 0.167, 300, 40, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52843, 23785, 571, 0, 0, 1, 1, 0, 1671.4674, -6305.5034, -6.49, 0.3208, 300, 10, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52844, 23785, 571, 0, 0, 1, 1, 0, 1919.6632, -6340.8975, -30.7322, 2.3911, 300, 40, 0, 1, 0, 1, 0, 0, 0, '', 66044, 2, NULL),
(52845, 23785, 571, 0, 0, 1, 1, 0, 1486.3212, -6434.4602, -11.7545, 0, 300, 30, 0, 1, 0, 1, 0, 0, 0, '', 0, 0, NULL),
(52846, 23785, 571, 0, 0, 1, 1, 0, 1308.9695, -6519.5693, -68.3, 0, 300, 50, 0, 1, 0, 1, 0, 0, 0, '', 0, 0, NULL),
(52847, 23785, 571, 0, 0, 1, 1, 0, 1772.4471, -6345.8115, -15.3496, 0, 300, 40, 0, 1, 0, 1, 0, 0, 0, '', 0, 0, NULL),
(52848, 23785, 571, 0, 0, 1, 1, 0, 1427.6046, -6498.4191, -22.8855, 0, 300, 45, 0, 1, 0, 1, 0, 0, 0, '', 0, 0, NULL); -- Daggercap Hammerhead
-- Vengeful Kvaldir Spirit 25224: the 7 spawn points from WotLK Classic and Retail CO2s (AC had two rows sharing one)
UPDATE `creature` SET `position_x`=101.1127, `position_y`=-6352.9077, `position_z`=7.411, `orientation`=0.761, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=25224 AND `guid`=86764; -- Vengeful Kvaldir Spirit (was 1.7 yd away)
UPDATE `creature` SET `position_x`=71.622, `position_y`=-6336.018, `position_z`=3.5188, `orientation`=3.432, `VerifiedBuild`=50250, `CreateObject`=2 WHERE `id`=25224 AND `guid`=86765; -- Vengeful Kvaldir Spirit (was 5.5 yd away)
UPDATE `creature` SET `position_x`=86.8945, `position_y`=-6302.498, `position_z`=3.201, `orientation`=2.5213, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25224 AND `guid`=86766; -- Vengeful Kvaldir Spirit (was 5.8 yd away)
UPDATE `creature` SET `position_x`=121.5608, `position_y`=-6355.3457, `position_z`=13.5055, `orientation`=1.5734, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25224 AND `guid`=86767; -- Vengeful Kvaldir Spirit (was 3.0 yd away)
UPDATE `creature` SET `position_x`=101.4066, `position_y`=-6376.0806, `position_z`=18.9119, `orientation`=1.0923, `VerifiedBuild`=49345, `CreateObject`=2 WHERE `id`=25224 AND `guid`=86768; -- Vengeful Kvaldir Spirit (was 3.9 yd away)
UPDATE `creature` SET `position_x`=137.6305, `position_y`=-6348.2793, `position_z`=18.5033, `orientation`=2.9671, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25224 AND `guid`=86769; -- Vengeful Kvaldir Spirit (was 5.7 yd away)
UPDATE `creature` SET `position_x`=133.0782, `position_y`=-6345.6, `position_z`=0.4718, `orientation`=3.8823, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=25224 AND `guid`=86770; -- Vengeful Kvaldir Spirit (was 37.4 yd away)

-- Vengeance Landing cannons (WotLK Classic and Retail). The controller high above the field (guid 120323) fires
-- Vengeance Landing Cannonfire at one of the nine Cannon Triggers on the beach about every 2.4 s (95% within 8.1 s);
-- the other two controllers only fire for Guide Our Sights. None of the three ever moves. The four Cannon Source
-- Triggers on the Westguard ships fire Cannon Fire at one of the five water triggers every 7.2-19.4 s (median 13.3).
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (23805, 23917, 23963, 23885);
UPDATE `creature` SET `MovementType`=0, `wander_distance`=0 WHERE `id`=23805 AND `guid` IN (120323, 120353, 120360); -- Vengeance Landing Cannon Controller (was wander 5)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=42442;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 42442, 0, 0, 31, 0, 3, 23803, 0, 0, 0, 0, '', 'Vengeance Landing Cannonfire - target Vengeance Landing Cannon Trigger');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=42616;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 42616, 0, 0, 31, 0, 3, 23916, 0, 0, 0, 0, '', 'Cannon Fire - target Westguard Cannon Trigger (Water)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=42534;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 42534, 0, 0, 31, 0, 3, 23885, 0, 0, 0, 0, '', 'Shoot Flame Arrow - target Lyana Trigger');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=43078;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 43078, 0, 0, 31, 0, 3, 23957, 0, 0, 0, 0, '', 'Vengeance Landing Cannonfire - target Westguard Cannon Credit Trigger East');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=43079;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 43079, 0, 0, 31, 0, 3, 23972, 0, 0, 0, 0, '', 'Vengeance Landing Cannonfire - target Westguard Cannon Credit Trigger West');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=2 AND `SourceEntry`=43080;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 2, 43080, 0, 0, 31, 0, 3, 23866, 0, 0, 0, 0, '', 'Guide Our Sights FX Master - knock back North Fleet Sailor'),
(13, 2, 43080, 0, 1, 31, 0, 3, 23946, 0, 0, 0, 0, '', 'Guide Our Sights FX Master - knock back North Fleet Marksman'),
(13, 2, 43080, 0, 2, 32, 0, 16, 0, 0, 0, 0, 0, '', 'Guide Our Sights FX Master - knock back players');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=4 AND `SourceEntry`=43080;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 4, 43080, 0, 0, 31, 0, 5, 186391, 0, 0, 0, 0, '', 'Guide Our Sights FX Master - activate Westguard Cannon');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-120323, -120353, -120360) AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2380500, 2380501) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-120323, 0, 1000, 0, 1, 0, 100, 0, 100, 5000, 100, 5000, 0, 0, 11, 42442, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Landing Cannon Controller - Out of Combat - Cast ''Vengeance Landing Cannonfire'''),
(-120360, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2380500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Landing Cannon Controller - On Action 1 Done - Run Script (Guide Our Sights East)'),
(-120353, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2380501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Landing Cannon Controller - On Action 1 Done - Run Script (Guide Our Sights West)'),
(2380500, 9, 0, 0, 0, 0, 100, 0, 4100, 5700, 0, 0, 0, 0, 11, 43078, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Landing Cannon Controller - Actionlist - Cast ''Vengeance Landing Cannonfire'' (East)'),
(2380501, 9, 0, 0, 0, 0, 100, 0, 5200, 6600, 0, 0, 0, 0, 11, 43079, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Landing Cannon Controller - Actionlist - Cast ''Vengeance Landing Cannonfire'' (West)');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (23917, 23963, 23885) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23917, 0, 0, 0, 1, 0, 100, 0, 7200, 19400, 7200, 19400, 0, 0, 11, 42616, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cannon Source Trigger - Out of Combat - Cast ''Cannon Fire'''),
(23963, 0, 0, 0, 1, 0, 100, 0, 46000, 134000, 46000, 134000, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sergeant Lorric - Out of Combat - Say Line 0'),
(23885, 0, 0, 0, 8, 0, 100, 0, 42534, 0, 0, 0, 0, 0, 11, 42532, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lyana Trigger - On Spellhit ''Shoot Flame Arrow'' - Cast ''Explosion''');
-- Sergeant Lorric yells "Fire!" every 46-134 s (median 73 s, 107 gaps); the ship cannons go off within 6 s of it.
-- Guide Our Sights: marking a credit trigger makes it emote and its controller fire 4.1-5.7 s (East) or 5.2-6.6 s
-- (West) later; the shot knocks back the Sailors, Marksmen and players near the Westguard Cannon and sets it off.
DELETE FROM `creature_text` WHERE `CreatureID` IN (23957, 23972);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(23957, 0, 0, 'Cannonfire rings off in the distance, followed by the sound of a whistling cannonball coming from above.', 16, 0, 100, 0, 0, 0, 22784, 0, 'Westguard Cannon Credit Trigger East'),
(23972, 0, 0, 'Cannonfire rings off in the distance, followed by the sound of a whistling cannonball coming from above.', 16, 0, 100, 0, 0, 0, 22784, 0, 'Westguard Cannon Credit Trigger West');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (23957, 23972) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23957, 0, 0, 1, 8, 0, 100, 512, 43076, 0, 0, 0, 0, 0, 33, 23957, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger East - On Spellhit ''Mark Cannon'' - Quest Credit ''Guide Our Sights'''),
(23957, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger East - On Spellhit - Say Line 0'),
(23957, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 10, 120360, 23805, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger East - On Spellhit - Do Action 1 on Vengeance Landing Cannon Controller'),
(23957, 0, 3, 4, 8, 0, 100, 0, 43078, 0, 0, 0, 0, 0, 11, 43080, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger East - On Spellhit ''Vengeance Landing Cannonfire'' - Cast ''Guide Our Sights FX Master'''),
(23957, 0, 4, 5, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 43081, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger East - On Spellhit - Cast ''Random Circumference Point Cannon 01'''),
(23957, 0, 5, 6, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 43082, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger East - On Spellhit - Cast ''Random Circumference Point Cannon 02'''),
(23957, 0, 6, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 43082, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger East - On Spellhit - Cast ''Random Circumference Point Cannon 02'''),
(23972, 0, 0, 1, 8, 0, 100, 512, 43076, 0, 0, 0, 0, 0, 33, 23972, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger West - On Spellhit ''Mark Cannon'' - Quest Credit ''Guide Our Sights'''),
(23972, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger West - On Spellhit - Say Line 0'),
(23972, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 10, 120353, 23805, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger West - On Spellhit - Do Action 1 on Vengeance Landing Cannon Controller'),
(23972, 0, 3, 4, 8, 0, 100, 0, 43079, 0, 0, 0, 0, 0, 11, 43080, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger West - On Spellhit ''Vengeance Landing Cannonfire'' - Cast ''Guide Our Sights FX Master'''),
(23972, 0, 4, 5, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 43081, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger West - On Spellhit - Cast ''Random Circumference Point Cannon 01'''),
(23972, 0, 5, 6, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 43082, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger West - On Spellhit - Cast ''Random Circumference Point Cannon 02'''),
(23972, 0, 6, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 43082, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Westguard Cannon Credit Trigger West - On Spellhit - Cast ''Random Circumference Point Cannon 02''');
-- Plague Container 186390: 28 spots in the sniffs and exactly 12 of them up at first sight in each of 15 WotLK
-- Classic sniffs; AC had 12 fixed ones. All 28 go in a pool that keeps 12 up.
DELETE FROM `gameobject` WHERE `guid` IN (12213, 12214, 12215, 12216, 12217, 12218, 12219, 12220, 12221, 12222, 12223, 12224, 12225, 12226, 12227, 12228) AND `id`=186390;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `VerifiedBuild`, `Comment`) VALUES
(12213, 186390, 571, 0, 0, 1, 1, 1707.32, -6287.73, 8.9619, 5.7421, 0, 0, -0.267238, 0.963631, 180, 100, 1, '', 53788, NULL),
(12214, 186390, 571, 0, 0, 1, 1, 1661.83, -6279.12, -1.3922, 4.7473, 0, 0, -0.694658, 0.71934, 180, 100, 1, '', 53788, NULL),
(12215, 186390, 571, 0, 0, 1, 1, 1686.6, -6300.45, 5.4825, 5.3233, 0, 0, -0.461748, 0.887011, 180, 100, 1, '', 54261, NULL),
(12216, 186390, 571, 0, 0, 1, 1, 1673.73, -6308.96, 10.9492, 4.6426, 0, 0, -0.731354, 0.681998, 180, 100, 1, '', 52237, NULL),
(12217, 186390, 571, 0, 0, 1, 1, 1673.11, -6297.49, 6.5268, 1.0472, 0, 0, 0.5, 0.866025, 180, 100, 1, '', 54261, NULL),
(12218, 186390, 571, 0, 0, 1, 1, 1671.97, -6301.66, 10.5064, 1.5882, 0, 0, 0.71325, 0.70091, 180, 100, 1, '', 53788, NULL),
(12219, 186390, 571, 0, 0, 1, 1, 1701.53, -6279.06, 9.0107, 5.4629, 0, 0, -0.398748, 0.91706, 180, 100, 1, '', 54261, NULL),
(12220, 186390, 571, 0, 0, 1, 1, 1685.02, -6285.07, 4.9567, 2.4784, 0, 0, 0.945518, 0.325568, 180, 100, 1, '', 54261, NULL),
(12221, 186390, 571, 0, 0, 1, 1, 1666.85, -6298.54, 11.1314, 4.8695, 0, 0, -0.649447, 0.760406, 180, 100, 1, '', 54261, NULL),
(12222, 186390, 571, 0, 0, 1, 1, 1712.66, -6274.59, 11.1384, 6.1261, 0, 0, -0.078459, 0.996917, 180, 100, 1, '', 54261, NULL),
(12223, 186390, 571, 0, 0, 1, 1, 1688.93, -6283.62, -0.6106, 3.8746, 0, 0, -0.93358, 0.358368, 180, 100, 1, '', 54261, NULL),
(12224, 186390, 571, 0, 0, 1, 1, 1694.12, -6295.02, -0.6558, 3.9444, 0, 0, -0.920505, 0.390732, 180, 100, 1, '', 54261, NULL),
(12225, 186390, 571, 0, 0, 1, 1, 1679.25, -6293.33, 5.8402, 3.9095, 0, 0, -0.927183, 0.374608, 180, 100, 1, '', 54261, NULL),
(12226, 186390, 571, 0, 0, 1, 1, 1707.08, -6289.4, -1.384, 5.6723, 0, 0, -0.300705, 0.953717, 180, 100, 1, '', 54261, NULL),
(12227, 186390, 571, 0, 0, 1, 1, 1678.28, -6305.53, 6.4149, 2.1642, 0, 0, 0.882947, 0.469473, 180, 100, 1, '', 53788, NULL),
(12228, 186390, 571, 0, 0, 1, 1, 1671.12, -6308.07, -6.3647, 1.5184, 0, 0, 0.688354, 0.725374, 180, 100, 1, '', 53788, NULL); -- Plague Container
UPDATE `gameobject` SET `VerifiedBuild`=54261 WHERE `id`=186390 AND `guid`=65147; -- Plague Container, on its sniffed spot
UPDATE `gameobject` SET `VerifiedBuild`=54261 WHERE `id`=186390 AND `guid`=65148; -- Plague Container, on its sniffed spot
UPDATE `gameobject` SET `VerifiedBuild`=54261 WHERE `id`=186390 AND `guid`=65153; -- Plague Container, on its sniffed spot
UPDATE `gameobject` SET `VerifiedBuild`=54261 WHERE `id`=186390 AND `guid`=65154; -- Plague Container, on its sniffed spot
UPDATE `gameobject` SET `VerifiedBuild`=53788 WHERE `id`=186390 AND `guid`=65163; -- Plague Container, on its sniffed spot
UPDATE `gameobject` SET `VerifiedBuild`=54261 WHERE `id`=186390 AND `guid`=65191; -- Plague Container, on its sniffed spot
UPDATE `gameobject` SET `VerifiedBuild`=52237 WHERE `id`=186390 AND `guid`=65193; -- Plague Container, on its sniffed spot
UPDATE `gameobject` SET `VerifiedBuild`=54261 WHERE `id`=186390 AND `guid`=65197; -- Plague Container, on its sniffed spot
UPDATE `gameobject` SET `VerifiedBuild`=54261 WHERE `id`=186390 AND `guid`=65235; -- Plague Container, on its sniffed spot
UPDATE `gameobject` SET `VerifiedBuild`=54261 WHERE `id`=186390 AND `guid`=65238; -- Plague Container, on its sniffed spot
UPDATE `gameobject` SET `VerifiedBuild`=52237 WHERE `id`=186390 AND `guid`=65248; -- Plague Container, on its sniffed spot
UPDATE `gameobject` SET `VerifiedBuild`=53788 WHERE `id`=186390 AND `guid`=65288; -- Plague Container, on its sniffed spot
DELETE FROM `pool_template` WHERE `entry`=1168;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
(1168, 12, 'Vengeance Landing - Plague Container');
DELETE FROM `pool_gameobject` WHERE `guid` IN (65147, 65148, 65153, 65154, 65163, 65191, 65193, 65197, 65235, 65238, 65248, 65288, 12213, 12214, 12215, 12216, 12217, 12218, 12219, 12220, 12221, 12222, 12223, 12224, 12225, 12226, 12227, 12228);
INSERT INTO `pool_gameobject` (`guid`, `pool_entry`, `chance`, `description`) VALUES
(65147, 1168, 0, 'Vengeance Landing - Plague Container'),
(65148, 1168, 0, 'Vengeance Landing - Plague Container'),
(65153, 1168, 0, 'Vengeance Landing - Plague Container'),
(65154, 1168, 0, 'Vengeance Landing - Plague Container'),
(65163, 1168, 0, 'Vengeance Landing - Plague Container'),
(65191, 1168, 0, 'Vengeance Landing - Plague Container'),
(65193, 1168, 0, 'Vengeance Landing - Plague Container'),
(65197, 1168, 0, 'Vengeance Landing - Plague Container'),
(65235, 1168, 0, 'Vengeance Landing - Plague Container'),
(65238, 1168, 0, 'Vengeance Landing - Plague Container'),
(65248, 1168, 0, 'Vengeance Landing - Plague Container'),
(65288, 1168, 0, 'Vengeance Landing - Plague Container'),
(12213, 1168, 0, 'Vengeance Landing - Plague Container'),
(12214, 1168, 0, 'Vengeance Landing - Plague Container'),
(12215, 1168, 0, 'Vengeance Landing - Plague Container'),
(12216, 1168, 0, 'Vengeance Landing - Plague Container'),
(12217, 1168, 0, 'Vengeance Landing - Plague Container'),
(12218, 1168, 0, 'Vengeance Landing - Plague Container'),
(12219, 1168, 0, 'Vengeance Landing - Plague Container'),
(12220, 1168, 0, 'Vengeance Landing - Plague Container'),
(12221, 1168, 0, 'Vengeance Landing - Plague Container'),
(12222, 1168, 0, 'Vengeance Landing - Plague Container'),
(12223, 1168, 0, 'Vengeance Landing - Plague Container'),
(12224, 1168, 0, 'Vengeance Landing - Plague Container'),
(12225, 1168, 0, 'Vengeance Landing - Plague Container'),
(12226, 1168, 0, 'Vengeance Landing - Plague Container'),
(12227, 1168, 0, 'Vengeance Landing - Plague Container'),
(12228, 1168, 0, 'Vengeance Landing - Plague Container');

-- Bleeding Vale battle (WotLK Classic 3.4.0-3.4.3 and Retail 9.1.5/12.0.1).
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (23776, 23794, 23865, 23884, 23934, 23946, 23962);
-- CREATURE_FLAG_EXTRA_DONT_OVERRIDE_ENTRY_SAI: the guid scripts below run on top of these entries' scripts
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|0x08000000 WHERE `entry` IN (23793, 23794, 23865, 23866, 23883, 23946);
UPDATE `creature_template` SET `DamageModifier`=1.55, `VerifiedBuild`=54261 WHERE `entry`=23776; -- Dark Ranger (was 4.6; 3 unbuffed WotLK Classic hits)
-- Vengeance Bringer: a tenth of a normal level 68-69 hit (WotLK Classic, 1287 unbuffed swings: 31.2 and 33.7 average,
-- 25-41 range); the same row as in the Baleheim rebuild
UPDATE `creature_template` SET `DamageModifier`=0.1, `VerifiedBuild`=54261 WHERE `entry`=23865; -- Vengeance Bringer (was 1)
-- Vengeance Bringer 23865: in the vale they spawn at 15 points east of the line (CO2s in 7-16 sniffs each), run at the
-- Alliance at once and are dead after a median 46 s. Corpses go after a median 17 s and the next one appears about
-- 30 s after the death. AC had 21 static rows here, 2 of them on a spawn point; the rest are moved onto the points
-- or removed. The 4 miners at Razael use a Mining Pick in every sniff.
-- The nearest Alliance fighter is 13-29 yd from each spawn point, so the detection range goes from 20 to 30 yd.
UPDATE `creature_template` SET `detection_range`=30 WHERE `entry`=23865; -- Vengeance Bringer (was 20)
UPDATE `creature` SET `position_x`=1673.8063, `position_y`=-6147.314, `position_z`=7.621, `orientation`=0.052, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101044; -- Vengeance Bringer (was 23.1 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1629.6912, `position_y`=-6147.5664, `position_z`=7.8018, `orientation`=3.944, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101045; -- Vengeance Bringer (was 25.0 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1632.779, `position_y`=-6162.3584, `position_z`=8.5433, `orientation`=3.718, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101046; -- Vengeance Bringer (was 17.5 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1641.145, `position_y`=-6152.7603, `position_z`=7.6702, `orientation`=3.752, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101047; -- Vengeance Bringer (was 11.0 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1633.1495, `position_y`=-6151.6235, `position_z`=8.0283, `orientation`=3.892, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101059; -- Vengeance Bringer (was 19.1 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1666.1498, `position_y`=-6126.3687, `position_z`=6.1296, `orientation`=3.421, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101068; -- Vengeance Bringer (was 16.9 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1613.2592, `position_y`=-6178.151, `position_z`=9.3257, `orientation`=3.281, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101072; -- Vengeance Bringer (was 18.3 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1671.9828, `position_y`=-6159.6094, `position_z`=5.7435, `orientation`=4.625, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=50664, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101073; -- Vengeance Bringer (was 15.0 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1637.113, `position_y`=-6195.854, `position_z`=6.441, `orientation`=3.543, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101079; -- Vengeance Bringer (was 19.8 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1637.4807, `position_y`=-6203.635, `position_z`=6.3318, `orientation`=4.259, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101080; -- Vengeance Bringer (was 17.7 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1651.3884, `position_y`=-6216.3745, `position_z`=4.9234, `orientation`=4.468, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101081; -- Vengeance Bringer (was 21.6 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1660.8668, `position_y`=-6228.497, `position_z`=3.0697, `orientation`=4.119, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101082; -- Vengeance Bringer (was 25.4 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1629.7506, `position_y`=-6158.406, `position_z`=8.7931, `orientation`=3.822, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101084; -- Vengeance Bringer (was 1.7 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1580.4586, `position_y`=-6127.544, `position_z`=6.9348, `orientation`=0.332, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101088; -- Vengeance Bringer (was 0.0 yd away, respawn 300)
UPDATE `creature` SET `position_x`=1570.9305, `position_y`=-6128.465, `position_z`=7.0144, `orientation`=3.822, `spawntimesecs`=30, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=54261, `CreateObject`=2 WHERE `id`=23865 AND `guid`=101089; -- Vengeance Bringer (was 0.0 yd away, respawn 300)
DELETE FROM `creature` WHERE `guid` IN (101065, 101066, 101067, 101076, 101078, 101083) AND `id`=23865;
DELETE FROM `creature_addon` WHERE `guid` IN (101065, 101066, 101067, 101076, 101078, 101083);
DELETE FROM `creature_equip_template` WHERE `CreatureID`=23865 AND `ID`=2;
INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`, `ItemID2`, `ItemID3`, `VerifiedBuild`) VALUES
(23865, 2, 2901, 0, 0, 54261); -- Vengeance Bringer, Mining Pick
UPDATE `creature` SET `equipment_id`=2 WHERE `id`=23865 AND `guid` IN (100976, 100977, 100978, 100979); -- Vengeance Bringer (was Vengeance Blade)
DELETE FROM `creature_text` WHERE `CreatureID`=23865;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(23865, 0, 0, 'Their defenses are down!  Attack!', 14, 0, 100, 0, 0, 0, 22993, 0, 'Vengeance Bringer');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-101044, -101045, -101046, -101047, -101059, -101068, -101072, -101073, -101079, -101080, -101081, -101082, -101084, -101088, -101089) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-101044, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101045, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101046, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101046, 0, 1004, 0, 11, 0, 8, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Respawn - Say Line 0'),
(-101047, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101059, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101068, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101072, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101073, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101079, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101080, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101081, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101082, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101084, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101088, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)'),
(-101089, 0, 1003, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 18000, 10, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Bringer - On Just Died - Despawn In 18000 ms (Respawn 10 s)');
-- North Fleet Sailor 23866: the woodworkers hold a Carpenter's Mallet and chop on and off (about 26 s each way); four
-- others work at standing height the same way. Two woodworker spots were missing. Shield Slam and Cleave intervals
-- are the sniffed 10th-90th percentiles.
DELETE FROM `creature` WHERE `guid` IN (53012, 53013) AND `id`=23866;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(53012, 23866, 571, 0, 0, 1, 1, 2, 1486.2028, -6192.359, 5.3091, 0.995, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL),
(53013, 23866, 571, 0, 0, 1, 1, 2, 1583.1267, -6280.4116, 8.2368, 0.436, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL); -- North Fleet Sailor
DELETE FROM `creature_equip_template` WHERE `CreatureID`=23866 AND `ID`=2;
INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`, `ItemID2`, `ItemID3`, `VerifiedBuild`) VALUES
(23866, 2, 1415, 0, 0, 54261); -- North Fleet Sailor, Carpenter's Mallet
UPDATE `creature` SET `equipment_id`=2, `VerifiedBuild`=54261 WHERE `id`=23866 AND `guid` IN (101305, 101306, 101311, 101308, 101319, 101302, 101314); -- North Fleet Sailor (was sword and shield)
UPDATE `creature_addon` SET `emote`=0 WHERE `guid` IN (101302, 101306, 101308, 101310, 101311, 101314, 101317, 101319, 101326); -- (was 234, 333 or 69 all the time)
DELETE FROM `smart_scripts` WHERE `entryorguid`=23866 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2386600, 2386601) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23866, 0, 0, 0, 1, 0, 100, 0, 10000, 10000, 10000, 10000, 0, 0, 49, 0, 0, 0, 0, 0, 0, 19, 23865, 10, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Start Attacking Closest Vengeance Bringer'),
(23866, 0, 1, 0, 0, 0, 100, 0, 3200, 13000, 8000, 32800, 0, 0, 11, 49863, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - In Combat - Cast ''Shield Slam'''),
(23866, 0, 2, 0, 0, 0, 100, 0, 2000, 10900, 9700, 34600, 0, 0, 11, 15496, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - In Combat - Cast ''Cleave'''),
(2386600, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 17, 234, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Actionlist - Set Emote State 234'),
(2386600, 9, 1, 0, 0, 0, 100, 0, 21000, 29000, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Actionlist - Set Emote State 0'),
(2386601, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 17, 69, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Actionlist - Set Emote State 69'),
(2386601, 9, 1, 0, 0, 0, 100, 0, 21000, 29000, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Actionlist - Set Emote State 0');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-101305, -101306, -101311, -101308, -101319, -101302, -101314, -53012, -53013, -101326, -101329, -101321, -101327) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-101305, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (chop wood)'),
(-101306, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (chop wood)'),
(-101311, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (chop wood)'),
(-101308, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (chop wood)'),
(-101319, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (chop wood)'),
(-101302, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (chop wood)'),
(-101314, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (chop wood)'),
(-53012, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (chop wood)'),
(-53013, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386600, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (chop wood)'),
(-101326, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386601, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (use standing)'),
(-101329, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386601, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (use standing)'),
(-101321, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386601, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (use standing)'),
(-101327, 0, 1000, 0, 1, 0, 100, 0, 1000, 25000, 46000, 58000, 0, 0, 80, 2386601, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Sailor - Out of Combat - Run Script (use standing)');
-- North Fleet Soldier 23793: the front line stands ready (emote 333) in every sniff; two spots were missing. In the
-- camps soldiers and medics stand, sit or kneel for 30-63 s at a time; four of the soldiers also salute, nod, shake
-- their heads, ask or talk now and then (one emote per about 200 s). Soldiers and medics flee at 15% health.
DELETE FROM `creature` WHERE `guid` IN (53014, 53015) AND `id`=23793;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(53014, 23793, 571, 0, 0, 1, 1, 1, 1589.74, -6247.231, 5.9443, 0.541, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL),
(53015, 23793, 571, 0, 0, 1, 1, 1, 1616.7367, -6271.487, 5.6387, 0.942, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL); -- North Fleet Soldier
UPDATE `creature_addon` SET `emote`=333 WHERE `guid` IN (118609, 118612); -- North Fleet Soldier (was 27)
DELETE FROM `creature_addon` WHERE `guid` IN (118604, 118605, 118606, 118607, 118610, 118611, 118613, 118619, 53014, 53015);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(118604, 0, 0, 0, 1, 333, 0, ''),
(118605, 0, 0, 0, 1, 333, 0, ''),
(118606, 0, 0, 0, 1, 333, 0, ''),
(118607, 0, 0, 0, 1, 333, 0, ''),
(118610, 0, 0, 0, 1, 333, 0, ''),
(118611, 0, 0, 0, 1, 333, 0, ''),
(118613, 0, 0, 0, 1, 333, 0, ''),
(118619, 0, 0, 0, 1, 333, 0, ''),
(53014, 0, 0, 0, 1, 333, 0, ''),
(53015, 0, 0, 0, 1, 333, 0, '');
UPDATE `creature_addon` SET `bytes1`=0 WHERE `guid`=118717; -- North Fleet Medic (was 8; the cycle sets it)
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (23793, 23794) AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (2379300, 2379301, 2379302, 2379400, 2379401, 2379402) AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2379300, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Actionlist - Remove Flag Standstate Sit and Kneel'),
(2379301, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Actionlist - Remove Flag Standstate Sit and Kneel'),
(2379301, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Actionlist - Set Flag Standstate Sit'),
(2379302, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Actionlist - Remove Flag Standstate Sit and Kneel'),
(2379302, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 8, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Actionlist - Set Flag Standstate Kneel'),
(2379400, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Medic - Actionlist - Remove Flag Standstate Sit and Kneel'),
(2379401, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Medic - Actionlist - Remove Flag Standstate Sit and Kneel'),
(2379401, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Medic - Actionlist - Set Flag Standstate Sit'),
(2379402, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Medic - Actionlist - Remove Flag Standstate Sit and Kneel'),
(2379402, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 8, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Medic - Actionlist - Set Flag Standstate Kneel'),
(23793, 0, 0, 0, 0, 0, 100, 0, 0, 14600, 1600, 16200, 0, 0, 11, 32736, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - In Combat - Cast ''Mortal Strike'''),
(23793, 0, 1, 0, 0, 0, 100, 0, 0, 14600, 1600, 24400, 0, 0, 11, 12054, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - In Combat - Cast ''Rend'''),
(23793, 0, 2, 0, 2, 0, 100, 1, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Between 0-15% Health - Flee For Assist'),
(23794, 0, 0, 0, 0, 0, 100, 0, 800, 17100, 8000, 17000, 0, 0, 11, 9734, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Medic - In Combat - Cast ''Holy Smite'''),
(23794, 0, 1, 0, 0, 0, 100, 0, 4900, 24400, 15000, 25000, 0, 0, 11, 11640, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Medic - In Combat - Cast ''Renew'''),
(23794, 0, 2, 0, 2, 0, 100, 1, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Medic - Between 0-15% Health - Flee For Assist');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-118614, -118615, -118616, -118617, -118618, -118717, -118718, -118719) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-118614, 0, 1000, 0, 1, 0, 100, 0, 30000, 63000, 30000, 63000, 0, 0, 87, 2379300, 2379301, 2379302, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Out of Combat - Run Random Script (stand, sit or kneel)'),
(-118614, 0, 1001, 0, 1, 0, 100, 0, 60000, 300000, 120000, 280000, 0, 0, 10, 66, 6, 273, 274, 396, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Out of Combat - Play Random Emote'),
(-118615, 0, 1000, 0, 1, 0, 100, 0, 30000, 63000, 30000, 63000, 0, 0, 87, 2379300, 2379301, 2379302, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Out of Combat - Run Random Script (stand, sit or kneel)'),
(-118615, 0, 1001, 0, 1, 0, 100, 0, 60000, 300000, 120000, 280000, 0, 0, 10, 66, 6, 273, 274, 396, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Out of Combat - Play Random Emote'),
(-118616, 0, 1000, 0, 1, 0, 100, 0, 30000, 63000, 30000, 63000, 0, 0, 87, 2379300, 2379301, 2379302, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Out of Combat - Run Random Script (stand, sit or kneel)'),
(-118616, 0, 1001, 0, 1, 0, 100, 0, 60000, 300000, 120000, 280000, 0, 0, 10, 66, 6, 273, 274, 396, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Out of Combat - Play Random Emote'),
(-118617, 0, 1000, 0, 1, 0, 100, 0, 30000, 63000, 30000, 63000, 0, 0, 87, 2379300, 2379301, 2379302, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Out of Combat - Run Random Script (stand, sit or kneel)'),
(-118617, 0, 1001, 0, 1, 0, 100, 0, 60000, 300000, 120000, 280000, 0, 0, 10, 66, 6, 273, 274, 396, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Out of Combat - Play Random Emote'),
(-118618, 0, 1000, 0, 1, 0, 100, 0, 30000, 63000, 30000, 63000, 0, 0, 87, 2379300, 2379301, 2379302, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Soldier - Out of Combat - Run Random Script (stand, sit or kneel)'),
(-118717, 0, 1000, 0, 1, 0, 100, 0, 30000, 63000, 30000, 63000, 0, 0, 87, 2379400, 2379401, 2379402, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Medic - Out of Combat - Run Random Script (stand, sit or kneel)'),
(-118718, 0, 1000, 0, 1, 0, 100, 0, 30000, 63000, 30000, 63000, 0, 0, 87, 2379400, 2379401, 2379402, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Medic - Out of Combat - Run Random Script (stand, sit or kneel)'),
(-118719, 0, 1000, 0, 1, 0, 100, 0, 30000, 63000, 30000, 63000, 0, 0, 87, 2379400, 2379401, 2379402, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Medic - Out of Combat - Run Random Script (stand, sit or kneel)');
-- North Fleet Marksman 23946: two riflemen with the rifle drawn (emote 214) were missing; 108488 and 108489 do too.
DELETE FROM `creature` WHERE `guid` IN (53016, 53017) AND `id`=23946;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(53016, 23946, 571, 0, 0, 1, 1, 1, 1600, -6236.033, 5.788, 1.802, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL),
(53017, 23946, 571, 0, 0, 1, 1, 1, 1606.3671, -6241.608, 6.2387, 1.225, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 54261, 2, NULL); -- North Fleet Marksman
DELETE FROM `creature_addon` WHERE `guid` IN (108488, 108489, 53016, 53017);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(108488, 0, 0, 0, 2, 214, 0, ''),
(108489, 0, 0, 0, 2, 214, 0, ''),
(53016, 0, 0, 0, 2, 214, 0, ''),
(53017, 0, 0, 0, 2, 214, 0, '');
-- The four riflemen also fire a Shoot that only shows the shot (dummy) at a living Bringer within 100 yd, every
-- 3.2-19.4 s (median 11.3 s, 1033 casts), in or out of combat. Retail picks the Bringer with a script effect (42661)
-- AC does not handle, so the shot is cast directly at one random Bringer.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-108488, -108489, -53016, -53017) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-108488, 0, 1000, 0, 60, 0, 100, 0, 3200, 19400, 3200, 19400, 0, 0, 11, 61512, 0, 0, 1, 0, 0, 9, 23865, 0, 100, 1, 0, 0, 0, 0, 'North Fleet Marksman - On Update - Cast ''Shoot'' on Random Vengeance Bringer'),
(-108489, 0, 1000, 0, 60, 0, 100, 0, 3200, 19400, 3200, 19400, 0, 0, 11, 61512, 0, 0, 1, 0, 0, 9, 23865, 0, 100, 1, 0, 0, 0, 0, 'North Fleet Marksman - On Update - Cast ''Shoot'' on Random Vengeance Bringer'),
(-53016, 0, 1000, 0, 60, 0, 100, 0, 3200, 19400, 3200, 19400, 0, 0, 11, 61512, 0, 0, 1, 0, 0, 9, 23865, 0, 100, 1, 0, 0, 0, 0, 'North Fleet Marksman - On Update - Cast ''Shoot'' on Random Vengeance Bringer'),
(-53017, 0, 1000, 0, 60, 0, 100, 0, 3200, 19400, 3200, 19400, 0, 0, 11, 61512, 0, 0, 1, 0, 0, 9, 23865, 0, 100, 1, 0, 0, 0, 0, 'North Fleet Marksman - On Update - Cast ''Shoot'' on Random Vengeance Bringer');
-- North Fleet Salvager 23934 respawns a median 31 s after a death (AC 180 s plus the corpse); Captain Olster
-- casts Mortal Strike every 8.1-31.3 s and Concussion Blow once per fight (no second cast within 60 s in the sniffs).
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (23946, 23934, 23962) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23946, 0, 0, 0, 0, 0, 100, 0, 2000, 6000, 3200, 24700, 0, 0, 11, 15547, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Marksman - In Combat - Cast ''Shoot'''),
(23946, 0, 1, 0, 0, 0, 100, 0, 5100, 16400, 13000, 38900, 0, 0, 11, 38370, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Marksman - In Combat - Cast ''Aimed Shot'''),
(23946, 0, 2, 0, 0, 0, 100, 0, 2400, 40800, 16200, 42100, 0, 0, 11, 30933, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Marksman - In Combat - Cast ''Volley'''),
(23934, 0, 0, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 30000, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'North Fleet Salvager - On Just Died - Despawn In 30000 ms (Respawn 1 s)'),
(23962, 0, 0, 0, 0, 0, 100, 0, 3200, 8400, 8100, 31300, 0, 0, 11, 16856, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Captain Olster - In Combat - Cast ''Mortal Strike'''),
(23962, 0, 1, 0, 0, 0, 100, 0, 7100, 12100, 0, 0, 0, 0, 11, 32588, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Captain Olster - In Combat - Cast ''Concussion Blow''');
-- Forsaken Crossbowman 23883: the line of ten fires Shoot Flame Arrow at the beach together, every 6.0-9.8 s, first
-- volley about 5 s in. The three in Vengeance Landing shoot their own archery target every 9.7 s.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-102635, -102636, -102637, -102638, -102639, -102640, -102641, -102642, -102643, -102644, -102612, -102618, -102620) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-102635, 0, 1000, 1001, 1, 0, 100, 0, 5000, 5000, 6000, 9800, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - Out of Combat - Cast ''Shoot Flame Arrow'''),
(-102635, 0, 1001, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 9, 23883, 0, 30, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - Out of Combat - Do Action 1 on Forsaken Crossbowman'),
(-102636, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - On Action 1 Done - Cast ''Shoot Flame Arrow'''),
(-102637, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - On Action 1 Done - Cast ''Shoot Flame Arrow'''),
(-102638, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - On Action 1 Done - Cast ''Shoot Flame Arrow'''),
(-102639, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - On Action 1 Done - Cast ''Shoot Flame Arrow'''),
(-102640, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - On Action 1 Done - Cast ''Shoot Flame Arrow'''),
(-102641, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - On Action 1 Done - Cast ''Shoot Flame Arrow'''),
(-102642, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - On Action 1 Done - Cast ''Shoot Flame Arrow'''),
(-102643, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - On Action 1 Done - Cast ''Shoot Flame Arrow'''),
(-102644, 0, 1000, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - On Action 1 Done - Cast ''Shoot Flame Arrow'''),
(-102612, 0, 1000, 0, 1, 0, 100, 0, 1000, 9700, 9700, 9700, 0, 0, 11, 42131, 0, 0, 0, 0, 0, 10, 103258, 5202, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - Out of Combat - Cast ''Shoot'' on Archery Target'),
(-102618, 0, 1000, 0, 1, 0, 100, 0, 1000, 9700, 9700, 9700, 0, 0, 11, 42131, 0, 0, 0, 0, 0, 10, 103260, 5202, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - Out of Combat - Cast ''Shoot'' on Archery Target'),
(-102620, 0, 1000, 0, 1, 0, 100, 0, 1000, 9700, 9700, 9700, 0, 0, 11, 42611, 0, 0, 0, 0, 0, 10, 103262, 5202, 0, 0, 0, 0, 0, 0, 'Forsaken Crossbowman - Out of Combat - Cast ''Shoot'' on Archery Target');
-- Shoot Flame Arrow hits one Vengeance Landing Crossbow Trigger, which plays the explosion (one target is capped in
-- SpellInfoCorrections); the same rows as in the Baleheim rebuild
DELETE FROM `smart_scripts` WHERE `entryorguid`=23884 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23884, 0, 0, 0, 8, 0, 100, 0, 42530, 0, 0, 0, 0, 0, 11, 42532, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vengeance Landing Crossbow Trigger - On Spellhit ''Shoot Flame Arrow'' - Cast ''Explosion''');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=42530;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 42530, 0, 0, 31, 0, 3, 23884, 0, 0, 0, 0, '', 'Shoot Flame Arrow - target Vengeance Landing Crossbow Trigger');
-- Dark Ranger Lyana 23778: she stands in front of the crossbow line and fires Shoot Flame Arrow every 8.0-8.6 s. About
-- every 150-200 s she runs down to the beach and back (about 20 s), shooting four flame arrows at the Lyana Triggers on
-- the way, and yells one of her lines once home. AC had her 48 yd away, saying a line every 90-180 s.
UPDATE `creature` SET `position_x`=1619.7316, `position_y`=-6154.6494, `position_z`=9.2102, `orientation`=3.962, `VerifiedBuild`=54261, `CreateObject`=1 WHERE `id`=23778 AND `guid`=117636; -- Dark Ranger Lyana (was 48.0 yd away)
DELETE FROM `waypoint_data` WHERE `id`=1176360;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`) VALUES
(1176360, 1, 1629.48, -6174.53, 8.55, NULL, 0, 1),
(1176360, 2, 1644.25, -6190.44, 5.62, NULL, 0, 1),
(1176360, 3, 1656, -6202.4, 5.92, NULL, 0, 1),
(1176360, 4, 1665.58, -6219.76, 3.86, NULL, 0, 1),
(1176360, 5, 1659.21, -6200.6, 5.67, NULL, 0, 1),
(1176360, 6, 1650.24, -6188.86, 5.49, NULL, 0, 1),
(1176360, 7, 1637.18, -6175.12, 7.22, NULL, 0, 1),
(1176360, 8, 1629.3, -6167.76, 8.8, NULL, 0, 1),
(1176360, 9, 1619.7316, -6154.6494, 9.2102, 3.962, 1000, 1);
DELETE FROM `smart_scripts` WHERE `entryorguid`=23778 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=2377800 AND `source_type`=9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23778, 0, 0, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - On Reset - Set Event Phase 1'),
(23778, 0, 1, 0, 62, 0, 100, 512, 8879, 0, 0, 0, 0, 0, 33, 23778, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - On Gossip Option 0 Selected - Quest Credit'),
(23778, 0, 2, 0, 1, 1, 100, 0, 5000, 8000, 8000, 8600, 0, 0, 11, 42530, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - Out of Combat - Cast ''Shoot Flame Arrow'''),
(23778, 0, 3, 0, 1, 1, 100, 0, 30000, 150000, 148000, 200000, 0, 0, 80, 2377800, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - Out of Combat - Run Script'),
(23778, 0, 4, 5, 109, 2, 100, 0, 0, 1176360, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - On Path 1176360 Finished - Say Line 0'),
(23778, 0, 5, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - On Path 1176360 Finished - Set Event Phase 1'),
(2377800, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - Actionlist - Set Event Phase 2'),
(2377800, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1176360, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - Actionlist - Start Path'),
(2377800, 9, 2, 0, 0, 0, 100, 0, 6000, 6000, 0, 0, 0, 0, 11, 42534, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - Actionlist - Cast ''Shoot Flame Arrow'''),
(2377800, 9, 3, 0, 0, 0, 100, 0, 6000, 6000, 0, 0, 0, 0, 11, 42534, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - Actionlist - Cast ''Shoot Flame Arrow'''),
(2377800, 9, 4, 0, 0, 0, 100, 0, 5000, 5000, 0, 0, 0, 0, 11, 42534, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - Actionlist - Cast ''Shoot Flame Arrow'''),
(2377800, 9, 5, 0, 0, 0, 100, 0, 5000, 5000, 0, 0, 0, 0, 11, 42534, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger Lyana - Actionlist - Cast ''Shoot Flame Arrow''');
-- Dark Ranger 23776: every 300 s a pair spawns in Vengeance Landing and walks down to the lower gate, where it
-- vanishes (WotLK Classic CO2s in three sniffs). They walk at AC's 2.5 yd/s, so the respawn is cut by the walk time.
DELETE FROM `creature` WHERE `guid` IN (53018, 53019) AND `id`=23776;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(53018, 23776, 571, 0, 0, 1, 1, 1, 1961.7592, -6259.089, 13.7189, 0.384, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL),
(53019, 23776, 571, 0, 0, 1, 1, 1, 1968.5876, -6261.4688, 13.7192, 0.593, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL); -- Dark Ranger
DELETE FROM `creature_addon` WHERE `guid` IN (53018, 53019);
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(53018, 0, 0, 0, 2, 0, 0, ''),
(53019, 0, 0, 0, 2, 0, 0, '');
DELETE FROM `waypoint_data` WHERE `id` IN (530180, 530190);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`) VALUES
(530180, 1, 1814.8, -6182.8, 6.5, NULL, 0, 0),
(530190, 1, 1803.1, -6184, 5.6, NULL, 0, 0);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-53018, -53019) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-53018, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 530180, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger - On Respawn - Start Path'),
(-53018, 0, 1001, 0, 109, 0, 100, 0, 0, 530180, 0, 0, 0, 0, 41, 0, 234, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger - On Path Finished - Despawn (Respawn 234 s)'),
(-53019, 0, 1000, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 530190, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger - On Respawn - Start Path'),
(-53019, 0, 1001, 0, 109, 0, 100, 0, 0, 530190, 0, 0, 0, 0, 41, 0, 227, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Ranger - On Path Finished - Despawn (Respawn 227 s)');

-- Forsaken Recruit 29422: four recruits wait on the dock below Deathguard Hemil, then march in a column up the ramp,
-- salute Hemil, walk north through Vengeance Landing and vanish past the inn, and four more appear on the dock.
-- WotLK Classic and Retail 12.0.1 sniffs show the same route and timings; one sniff has two groups 305 s apart.
-- They are only ever created at rest on the four dock spots; AC had them wandering by Hemil and on the bridge.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=29422; -- Forsaken Recruit (was '')
UPDATE `creature` SET `position_x`=1981.3766, `position_y`=-6250.1323, `position_z`=1.3367, `orientation`=3.4208, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46158, `CreateObject`=1 WHERE `id`=29422 AND `guid`=118402; -- Forsaken Recruit (was wandering 5 yd by Hemil)
UPDATE `creature` SET `position_x`=1979.1677, `position_y`=-6252.6167, `position_z`=1.3367, `orientation`=6.2657, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46158, `CreateObject`=1 WHERE `id`=29422 AND `guid`=118403; -- Forsaken Recruit (was wandering 5 yd by Hemil)
UPDATE `creature` SET `position_x`=1975.6914, `position_y`=-6251.5464, `position_z`=1.3367, `orientation`=3.7699, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46158, `CreateObject`=1 WHERE `id`=29422 AND `guid`=118404; -- Forsaken Recruit (was wandering 5 yd by Hemil)
UPDATE `creature` SET `position_x`=1968.5234, `position_y`=-6256.4663, `position_z`=1.3367, `orientation`=4.2586, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46158, `CreateObject`=1 WHERE `id`=29422 AND `guid`=118401; -- Forsaken Recruit (was wandering 5 yd on the bridge)
-- The column keeps 2 yd between recruits; the recruit nearest the ramp leads.
DELETE FROM `creature_formations` WHERE `leaderGUID`=118402;
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`, `point_1`, `point_2`) VALUES
(118402, 118402, 0, 0, 515, 0, 0),
(118402, 118403, 2, 180, 515, 0, 0),
(118402, 118404, 4, 180, 515, 0, 0),
(118402, 118401, 6, 180, 515, 0, 0);
DELETE FROM `waypoint_data` WHERE `id`=1184020;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`) VALUES
(1184020, 1, 1995.6033, -6242.258, 1.7368, NULL, 0, 0),
(1184020, 2, 2009.3533, -6236.008, 5.4868, NULL, 0, 0),
(1184020, 3, 2010.8533, -6238.758, 5.4868, NULL, 0, 0),
(1184020, 4, 2002.3533, -6242.508, 8.7368, NULL, 0, 0),
(1184020, 5, 1992.6033, -6239.008, 8.7368, NULL, 0, 0),
(1184020, 6, 1987.6033, -6235.508, 8.7368, NULL, 0, 0),
(1184020, 7, 1985.3298, -6229.8833, 8.1369, 1.9578, 16600, 0),
(1184020, 8, 1985.9304, -6220.796, 8.2077, NULL, 0, 0),
(1184020, 9, 2011.4304, -6206.546, 8.2077, NULL, 0, 0),
(1184020, 10, 2015.1804, -6195.796, 11.7077, NULL, 0, 0),
(1184020, 11, 2015.4304, -6179.296, 15.7077, NULL, 0, 0),
(1184020, 12, 2014.1804, -6153.796, 11.7077, NULL, 0, 0),
(1184020, 13, 2013.1804, -6126.296, 6.4577, NULL, 0, 0),
(1184020, 14, 2010.6804, -6102.796, 7.2077, NULL, 0, 0),
(1184020, 15, 2001.1804, -6082.546, 10.2077, NULL, 0, 0),
(1184020, 16, 1985.9304, -6075.546, 13.9577, NULL, 0, 0),
(1184020, 17, 1966.9304, -6075.546, 17.7077, NULL, 0, 0),
(1184020, 18, 1958.9304, -6074.796, 17.7077, NULL, 0, 0),
(1184020, 19, 1952.9304, -6063.796, 15.9577, NULL, 0, 0),
(1184020, 20, 1952.4304, -6050.796, 14.4577, NULL, 0, 0),
(1184020, 21, 1966.5309, -6039.708, 13.2785, NULL, 0, 0);
-- The march takes 146 s; with the 5 s respawn and the 154 s wait on the dock, a group sets off every 305 s.
DELETE FROM `smart_scripts` WHERE (`entryorguid`=-118402 AND `source_type`=0) OR (`entryorguid`=2942200 AND `source_type`=9);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-118402, 0, 1000, 0, 1, 0, 100, 0, 154000, 154000, 0, 0, 0, 0, 232, 1184020, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Recruit - Out of Combat - Start Path (once)'),
(-118402, 0, 1001, 0, 108, 0, 100, 0, 7, 1184020, 0, 0, 0, 0, 80, 2942200, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Recruit - On Point 7 of Path 1184020 Reached - Run Script'),
(-118402, 0, 1002, 0, 109, 0, 100, 0, 0, 1184020, 0, 0, 0, 0, 41, 0, 5, 0, 0, 0, 0, 206, 2, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Recruit - On Path 1184020 Finished - Despawn Formation (Respawn 5 s)'),
(2942200, 9, 0, 0, 0, 0, 100, 0, 10300, 10300, 0, 0, 0, 0, 5, 66, 0, 0, 0, 0, 0, 206, 2, 0, 0, 0, 0, 0, 0, 0, 'Forsaken Recruit - Actionlist - Formation Play Emote 66');

-- Vengeance Landing Deathguard 23779: the two wanderers are a patrol pair walking one loop around Vengeance Landing,
-- the second 3.6 yd to the left of the first (median of 2435 follower moves). The loop takes 124.6-128.7 s
-- in WotLK Classic and Retail 12.0.1 (126 s here). Rare stops at the north end (0.5-159 s, no pattern) are left out.
UPDATE `creature` SET `position_x`=1980.57, `position_y`=-6180.26, `position_z`=23.79, `orientation`=0.3065, `wander_distance`=0, `MovementType`=2, `VerifiedBuild`=46158, `CreateObject`=1 WHERE `id`=23779 AND `guid`=117673; -- Vengeance Landing Deathguard (was wandering 5 yd)
UPDATE `creature` SET `position_x`=1979.4839, `position_y`=-6176.8278, `position_z`=23.79, `orientation`=0.3065, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=46158, `CreateObject`=1 WHERE `id`=23779 AND `guid`=117674; -- Vengeance Landing Deathguard (was wandering 5 yd)
DELETE FROM `creature_addon` WHERE `guid`=117673;
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(117673, 1176730, 0, 0, 1, 0, 0, '');
DELETE FROM `creature_formations` WHERE `leaderGUID`=117673;
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`, `point_1`, `point_2`) VALUES
(117673, 117673, 0, 0, 515, 0, 0),
(117673, 117674, 3.6, 90, 515, 0, 0);
DELETE FROM `waypoint_data` WHERE `id`=1176730;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`) VALUES
(1176730, 1, 1994.19, -6175.95, 20.64, NULL, 0, 0),
(1176730, 2, 2014.55, -6174.74, 15.4, NULL, 0, 0),
(1176730, 3, 2015.88, -6167.56, 15.53, NULL, 0, 0),
(1176730, 4, 2015.83, -6153.03, 11.32, NULL, 0, 0),
(1176730, 5, 2013.47, -6141.3, 7.48, NULL, 0, 0),
(1176730, 6, 2012.72, -6107.68, 6.66, NULL, 0, 0),
(1176730, 7, 2004.42, -6084.76, 8.87, NULL, 0, 0),
(1176730, 8, 1993.06, -6078.56, 12.08, NULL, 0, 0),
(1176730, 9, 1973.64, -6074.6, 16.52, NULL, 0, 0),
(1176730, 10, 1962.56, -6076.99, 17.94, NULL, 0, 0),
(1176730, 11, 1954.33, -6083.35, 19.69, NULL, 0, 0),
(1176730, 12, 1939.61, -6099.42, 20.59, NULL, 0, 0),
(1176730, 13, 1938.71, -6111.65, 22.58, NULL, 0, 0),
(1176730, 14, 1935.67, -6126.02, 23.36, NULL, 0, 0),
(1176730, 15, 1934.05, -6133.67, 23.23, NULL, 0, 0),
(1176730, 16, 1942.32, -6145.56, 23.84, NULL, 0, 0),
(1176730, 17, 1943.7, -6159.92, 23.7, NULL, 0, 0),
(1176730, 18, 1958.56, -6175.59, 24.22, NULL, 0, 0),
(1176730, 19, 1980.57, -6180.26, 23.79, NULL, 0, 0);

-- Fiend 23939 plays an unarmed attack at the Combat Dummy every 12.9-13.0 s (902 emotes in WotLK Classic; Retail
-- 12.0.1 has 10.9 s). Pontius 23938 cheers every 33.9-121.5 s (93 gaps in view, spread evenly), and 8 of his 155 cheers
-- come with a line 0.1 s later. 43511 on quest turn-in is left to the existing despawn.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=23939; -- Fiend (was '')
DELETE FROM `creature_text` WHERE `CreatureID`=23938;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(23938, 0, 0, 'Get him, Fiend!', 12, 1, 100, 0, 0, 0, 22466, 0, 'Pontius'),
(23938, 0, 1, 'That''s it!  Bite the sword arm!', 12, 1, 100, 0, 0, 0, 22467, 0, 'Pontius'),
(23938, 0, 2, 'Easy, boy!  Don''t ruin the dummy now!', 12, 1, 100, 0, 0, 0, 22468, 0, 'Pontius');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (23938, 23939) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23938, 0, 0, 0, 20, 0, 100, 512, 11227, 0, 0, 0, 0, 0, 41, 1500, 0, 0, 0, 0, 0, 9, 23943, 0, 10, 0, 0, 0, 0, 0, 'Pontius - On Quest ''Let Them Eat Crow'' Rewarded - Despawn Creature ''Hungry Plaguehound'' In 1500 ms'),
(23938, 0, 1, 2, 1, 0, 100, 0, 3000, 121500, 34000, 121500, 0, 0, 5, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Pontius - Out of Combat - Play Emote 4'),
(23938, 0, 2, 0, 61, 0, 5, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Pontius - Out of Combat - Say Line 0'),
(23939, 0, 0, 0, 1, 0, 100, 0, 1000, 13000, 12900, 13000, 0, 0, 5, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Fiend - Out of Combat - Play Emote 35');
