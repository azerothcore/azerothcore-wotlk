-- --------------------------------------------------------------------------------------------
-- Naxxramas (Northrend, map 533)
-- Frostwyrm Lair Improvements Part 1: Kel'Thuzad and Sapphiron
-- NPC Updates, spells, summon groups
-- -------------------------------------------
-- Shadow Fissure (Entry 16129)
-- One Void Blast, 4.8-5.3 s after spawning
UPDATE `creature_template` SET `AIName` = 'SmartAI', `ScriptName` = '', `VerifiedBuild` = 47168 WHERE (`entry` = 16129);

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 16129) AND (`source_type` = 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16129, 0, 0, 0, 60, 0, 100, 0, 4800, 5300, 0, 0, 0, 0, 11, 27812, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shadow Fissure - On Update - Cast \'Void Blast\'');
-- Kel'Thuzad (Entry 15990)
-- Phase 1 alcove packs: 7 alcoves x (10 soldiers, 3 abominations, 1 weaver), one summon group per alcove and type
DELETE FROM `creature_summon_groups` WHERE (`summonerId` = 15990) AND (`summonerType` = 0);
INSERT INTO `creature_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `summonType`, `summonTime`, `Comment`) VALUES
(15990, 0, 1, 23561, 3760.1199, -5071.032, 143.25453, 4.049163818359375, 6, 3000, 'Kel''Thuzad - Alcove 1 - Soldier of the Frozen Wastes'),
(15990, 0, 1, 23561, 3763.589, -5077.779, 143.26129, 3.263765573501586914, 6, 3000, 'Kel''Thuzad - Alcove 1 - Soldier of the Frozen Wastes'),
(15990, 0, 1, 23561, 3765.2004, -5066.542, 143.59106, 5.969026088714599609, 6, 3000, 'Kel''Thuzad - Alcove 1 - Soldier of the Frozen Wastes'),
(15990, 0, 1, 23561, 3767.4475, -5085.221, 143.32037, 1.099557399749755859, 6, 3000, 'Kel''Thuzad - Alcove 1 - Soldier of the Frozen Wastes'),
(15990, 0, 1, 23561, 3768.994, -5072.4487, 143.29204, 1.221730470657348632, 6, 3000, 'Kel''Thuzad - Alcove 1 - Soldier of the Frozen Wastes'),
(15990, 0, 1, 23561, 3769.1116, -5080.867, 143.41219, 3.473205089569091796, 6, 3000, 'Kel''Thuzad - Alcove 1 - Soldier of the Frozen Wastes'),
(15990, 0, 1, 23561, 3772.3772, -5065.624, 143.5756, 3.59537816047668457, 6, 3000, 'Kel''Thuzad - Alcove 1 - Soldier of the Frozen Wastes'),
(15990, 0, 1, 23561, 3777.016, -5076.336, 143.69308, 2.443460941314697265, 6, 3000, 'Kel''Thuzad - Alcove 1 - Soldier of the Frozen Wastes'),
(15990, 0, 1, 23561, 3777.3801, -5061.7925, 143.77219, 3.246312379837036132, 6, 3000, 'Kel''Thuzad - Alcove 1 - Soldier of the Frozen Wastes'),
(15990, 0, 1, 23561, 3778.3108, -5070.9243, 143.66975, 0.383972436189651489, 6, 3000, 'Kel''Thuzad - Alcove 1 - Soldier of the Frozen Wastes'),
(15990, 0, 2, 23562, 3760.1992, -5065.4463, 143.64392, 3.837900638580322265, 6, 3000, 'Kel''Thuzad - Alcove 1 - Unstoppable Abomination'),
(15990, 0, 2, 23562, 3768.8196, -5068.979, 143.40714, 5.306736469268798828, 6, 3000, 'Kel''Thuzad - Alcove 1 - Unstoppable Abomination'),
(15990, 0, 2, 23562, 3770.3079, -5079.318, 143.49881, 3.832334280014038085, 6, 3000, 'Kel''Thuzad - Alcove 1 - Unstoppable Abomination'),
(15990, 0, 3, 23563, 3769.4893, -5073.8555, 143.35458, 5.25344085693359375, 6, 3000, 'Kel''Thuzad - Alcove 1 - Soul Weaver'),
(15990, 0, 4, 23561, 3721.843, -5044.5103, 143.69884, 0.478500843048095703, 6, 3000, 'Kel''Thuzad - Alcove 2 - Soldier of the Frozen Wastes'),
(15990, 0, 4, 23561, 3725.0618, -5036.629, 143.7767, 0.702133595943450927, 6, 3000, 'Kel''Thuzad - Alcove 2 - Soldier of the Frozen Wastes'),
(15990, 0, 4, 23561, 3727.0972, -5048.3716, 143.4038, 1.614675641059875488, 6, 3000, 'Kel''Thuzad - Alcove 2 - Soldier of the Frozen Wastes'),
(15990, 0, 4, 23561, 3727.9995, -5031.103, 143.89636, 2.128822803497314453, 6, 3000, 'Kel''Thuzad - Alcove 2 - Soldier of the Frozen Wastes'),
(15990, 0, 4, 23561, 3728.7063, -5043.684, 143.45267, 5.218087673187255859, 6, 3000, 'Kel''Thuzad - Alcove 2 - Soldier of the Frozen Wastes'),
(15990, 0, 4, 23561, 3732.6472, -5051.03, 143.55295, 4.1402130126953125, 6, 3000, 'Kel''Thuzad - Alcove 2 - Soldier of the Frozen Wastes'),
(15990, 0, 4, 23561, 3732.7874, -5045.659, 143.5814, 1.93731546401977539, 6, 3000, 'Kel''Thuzad - Alcove 2 - Soldier of the Frozen Wastes'),
(15990, 0, 4, 23561, 3733.721, -5032.9956, 143.8625, 6.021385669708251953, 6, 3000, 'Kel''Thuzad - Alcove 2 - Soldier of the Frozen Wastes'),
(15990, 0, 4, 23561, 3737.4192, -5052.975, 143.76036, 1.169370532035827636, 6, 3000, 'Kel''Thuzad - Alcove 2 - Soldier of the Frozen Wastes'),
(15990, 0, 4, 23561, 3737.4387, -5041.7812, 143.77396, 4.928698539733886718, 6, 3000, 'Kel''Thuzad - Alcove 2 - Soldier of the Frozen Wastes'),
(15990, 0, 5, 23562, 3718.4246, -5046.1685, 143.79982, 5.480333805084228515, 6, 3000, 'Kel''Thuzad - Alcove 2 - Unstoppable Abomination'),
(15990, 0, 5, 23562, 3729.2366, -5039.866, 143.5873, 4.607669353485107421, 6, 3000, 'Kel''Thuzad - Alcove 2 - Unstoppable Abomination'),
(15990, 0, 5, 23562, 3735.6584, -5045.499, 143.70135, 3.59537816047668457, 6, 3000, 'Kel''Thuzad - Alcove 2 - Unstoppable Abomination'),
(15990, 0, 6, 23563, 3730.4875, -5043.493, 143.49553, 0.541052043437957763, 6, 3000, 'Kel''Thuzad - Alcove 2 - Soul Weaver'),
(15990, 0, 7, 23561, 3673.5464, -5053.107, 143.63683, 3.59537816047668457, 6, 3000, 'Kel''Thuzad - Alcove 3 - Soldier of the Frozen Wastes'),
(15990, 0, 7, 23561, 3678.1484, -5062.0767, 143.3822, 0.663225114345550537, 6, 3000, 'Kel''Thuzad - Alcove 3 - Soldier of the Frozen Wastes'),
(15990, 0, 7, 23561, 3679.336, -5055.3647, 143.39061, 4.118977069854736328, 6, 3000, 'Kel''Thuzad - Alcove 3 - Soldier of the Frozen Wastes'),
(15990, 0, 7, 23561, 3681.005, -5062.944, 143.25517, 5.131268024444580078, 6, 3000, 'Kel''Thuzad - Alcove 3 - Soldier of the Frozen Wastes'),
(15990, 0, 7, 23561, 3681.3555, -5048.8643, 143.5021, 6.195918560028076171, 6, 3000, 'Kel''Thuzad - Alcove 3 - Soldier of the Frozen Wastes'),
(15990, 0, 7, 23561, 3682.6953, -5052.478, 143.37077, 4.293509960174560546, 6, 3000, 'Kel''Thuzad - Alcove 3 - Soldier of the Frozen Wastes'),
(15990, 0, 7, 23561, 3683.4348, -5059.3438, 143.26428, 3.979350566864013671, 6, 3000, 'Kel''Thuzad - Alcove 3 - Soldier of the Frozen Wastes'),
(15990, 0, 7, 23561, 3686.9214, -5045.933, 143.73723, 2.373647689819335937, 6, 3000, 'Kel''Thuzad - Alcove 3 - Soldier of the Frozen Wastes'),
(15990, 0, 7, 23561, 3687.6267, -5053.0767, 143.45248, 5.951572895050048828, 6, 3000, 'Kel''Thuzad - Alcove 3 - Soldier of the Frozen Wastes'),
(15990, 0, 7, 23561, 3689.501, -5058.241, 143.25618, 2.251474618911743164, 6, 3000, 'Kel''Thuzad - Alcove 3 - Soldier of the Frozen Wastes'),
(15990, 0, 8, 23562, 3676.0696, -5064.142, 143.51634, 6.266484260559082031, 6, 3000, 'Kel''Thuzad - Alcove 3 - Unstoppable Abomination'),
(15990, 0, 8, 23562, 3682.8438, -5058.0522, 143.26564, 4.814105510711669921, 6, 3000, 'Kel''Thuzad - Alcove 3 - Unstoppable Abomination'),
(15990, 0, 8, 23562, 3691.3152, -5055.122, 143.31793, 2.230737686157226562, 6, 3000, 'Kel''Thuzad - Alcove 3 - Unstoppable Abomination'),
(15990, 0, 9, 23563, 3683.8677, -5047.447, 143.59842, 3.176499128341674804, 6, 3000, 'Kel''Thuzad - Alcove 3 - Soul Weaver'),
(15990, 0, 10, 23561, 3645.2695, -5095.1987, 143.5504, 5.044001579284667968, 6, 3000, 'Kel''Thuzad - Alcove 4 - Soldier of the Frozen Wastes'),
(15990, 0, 10, 23561, 3648.554, -5088.838, 143.53581, 2.914699792861938476, 6, 3000, 'Kel''Thuzad - Alcove 4 - Soldier of the Frozen Wastes'),
(15990, 0, 10, 23561, 3649.6245, -5084.568, 143.76285, 5.899212837219238281, 6, 3000, 'Kel''Thuzad - Alcove 4 - Soldier of the Frozen Wastes'),
(15990, 0, 10, 23561, 3652.059, -5098.2563, 143.6083, 0.48869219422340393, 6, 3000, 'Kel''Thuzad - Alcove 4 - Soldier of the Frozen Wastes'),
(15990, 0, 10, 23561, 3652.5234, -5094.3535, 143.44234, 5.270894527435302734, 6, 3000, 'Kel''Thuzad - Alcove 4 - Soldier of the Frozen Wastes'),
(15990, 0, 10, 23561, 3653.7852, -5104.2935, 143.82549, 0.314159274101257324, 6, 3000, 'Kel''Thuzad - Alcove 4 - Soldier of the Frozen Wastes'),
(15990, 0, 10, 23561, 3654.2805, -5085.585, 143.77454, 3.787364482879638671, 6, 3000, 'Kel''Thuzad - Alcove 4 - Soldier of the Frozen Wastes'),
(15990, 0, 10, 23561, 3657.8862, -5092.163, 143.48592, 5.201081275939941406, 6, 3000, 'Kel''Thuzad - Alcove 4 - Soldier of the Frozen Wastes'),
(15990, 0, 10, 23561, 3659.4375, -5098.578, 143.474, 0.890117883682250976, 6, 3000, 'Kel''Thuzad - Alcove 4 - Soldier of the Frozen Wastes'),
(15990, 0, 10, 23561, 3660.487, -5089.28, 143.60396, 3.071779489517211914, 6, 3000, 'Kel''Thuzad - Alcove 4 - Soldier of the Frozen Wastes'),
(15990, 0, 11, 23562, 3653.7627, -5092.3555, 143.48883, 2.306190729141235351, 6, 3000, 'Kel''Thuzad - Alcove 4 - Unstoppable Abomination'),
(15990, 0, 11, 23562, 3655.7517, -5101.8228, 143.68666, 1.500983119010925292, 6, 3000, 'Kel''Thuzad - Alcove 4 - Unstoppable Abomination'),
(15990, 0, 11, 23562, 3660.3977, -5085.4463, 143.77908, 6.06596994400024414, 6, 3000, 'Kel''Thuzad - Alcove 4 - Unstoppable Abomination'),
(15990, 0, 12, 23563, 3648.2622, -5095.5894, 143.52335, 4.880532264709472656, 6, 3000, 'Kel''Thuzad - Alcove 4 - Soul Weaver'),
(15990, 0, 13, 23561, 3658.0251, -5142.3423, 143.50806, 5.824866294860839843, 6, 3000, 'Kel''Thuzad - Alcove 5 - Soldier of the Frozen Wastes'),
(15990, 0, 13, 23561, 3661.139, -5135.6973, 143.57437, 3.896925926208496093, 6, 3000, 'Kel''Thuzad - Alcove 5 - Soldier of the Frozen Wastes'),
(15990, 0, 13, 23561, 3663.0127, -5138.8145, 143.36937, 2.194909334182739257, 6, 3000, 'Kel''Thuzad - Alcove 5 - Soldier of the Frozen Wastes'),
(15990, 0, 13, 23561, 3664.3108, -5132.388, 143.33727, 2.39110112190246582, 6, 3000, 'Kel''Thuzad - Alcove 5 - Soldier of the Frozen Wastes'),
(15990, 0, 13, 23561, 3664.3281, -5145.0513, 143.43748, 4.231955528259277343, 6, 3000, 'Kel''Thuzad - Alcove 5 - Soldier of the Frozen Wastes'),
(15990, 0, 13, 23561, 3665.9658, -5146.6406, 143.5444, 6.195918560028076171, 6, 3000, 'Kel''Thuzad - Alcove 5 - Soldier of the Frozen Wastes'),
(15990, 0, 13, 23561, 3667.8052, -5142.171, 143.26274, 3.019419670104980468, 6, 3000, 'Kel''Thuzad - Alcove 5 - Soldier of the Frozen Wastes'),
(15990, 0, 13, 23561, 3669.5596, -5134.7466, 143.25975, 2.850223779678344726, 6, 3000, 'Kel''Thuzad - Alcove 5 - Soldier of the Frozen Wastes'),
(15990, 0, 13, 23561, 3670.6875, -5145.027, 143.41454, 0.487613886594772338, 6, 3000, 'Kel''Thuzad - Alcove 5 - Soldier of the Frozen Wastes'),
(15990, 0, 13, 23561, 3672.5703, -5140.8286, 143.25665, 2.43963479995727539, 6, 3000, 'Kel''Thuzad - Alcove 5 - Soldier of the Frozen Wastes'),
(15990, 0, 14, 23562, 3657.2544, -5134.812, 143.73001, 3.696171760559082031, 6, 3000, 'Kel''Thuzad - Alcove 5 - Unstoppable Abomination'),
(15990, 0, 14, 23562, 3668.4465, -5147.539, 143.64032, 1.919862151145935058, 6, 3000, 'Kel''Thuzad - Alcove 5 - Unstoppable Abomination'),
(15990, 0, 14, 23562, 3668.8894, -5138.345, 143.26596, 1.487052440643310546, 6, 3000, 'Kel''Thuzad - Alcove 5 - Unstoppable Abomination'),
(15990, 0, 15, 23563, 3657.3672, -5146.0938, 143.54706, 4.537856101989746093, 6, 3000, 'Kel''Thuzad - Alcove 5 - Soul Weaver'),
(15990, 0, 16, 23561, 3697.2288, -5170.5903, 143.67899, 1.963621258735656738, 6, 3000, 'Kel''Thuzad - Alcove 6 - Soldier of the Frozen Wastes'),
(15990, 0, 16, 23561, 3699.03, -5176.6035, 143.7459, 1.226112961769104003, 6, 3000, 'Kel''Thuzad - Alcove 6 - Soldier of the Frozen Wastes'),
(15990, 0, 16, 23561, 3699.6824, -5163.227, 143.56636, 3.689319372177124023, 6, 3000, 'Kel''Thuzad - Alcove 6 - Soldier of the Frozen Wastes'),
(15990, 0, 16, 23561, 3700.8325, -5172.231, 143.58643, 4.634804725646972656, 6, 3000, 'Kel''Thuzad - Alcove 6 - Soldier of the Frozen Wastes'),
(15990, 0, 16, 23561, 3703.4487, -5161.482, 143.38577, 5.439378738403320312, 6, 3000, 'Kel''Thuzad - Alcove 6 - Soldier of the Frozen Wastes'),
(15990, 0, 16, 23561, 3704.382, -5182.113, 143.88188, 5.195062160491943359, 6, 3000, 'Kel''Thuzad - Alcove 6 - Soldier of the Frozen Wastes'),
(15990, 0, 16, 23561, 3705.2114, -5171.76, 143.54948, 4.931149482727050781, 6, 3000, 'Kel''Thuzad - Alcove 6 - Soldier of the Frozen Wastes'),
(15990, 0, 16, 23561, 3705.8113, -5165.041, 143.41591, 2.212912797927856445, 6, 3000, 'Kel''Thuzad - Alcove 6 - Soldier of the Frozen Wastes'),
(15990, 0, 16, 23561, 3709.7375, -5173.312, 143.71877, 3.385938644409179687, 6, 3000, 'Kel''Thuzad - Alcove 6 - Soldier of the Frozen Wastes'),
(15990, 0, 16, 23561, 3711.2239, -5164.672, 143.6237, 6.127171039581298828, 6, 3000, 'Kel''Thuzad - Alcove 6 - Soldier of the Frozen Wastes'),
(15990, 0, 17, 23562, 3692.4688, -5163.6763, 143.89738, 4.188794136047363281, 6, 3000, 'Kel''Thuzad - Alcove 6 - Unstoppable Abomination'),
(15990, 0, 17, 23562, 3701.6528, -5167.655, 143.49933, 3.26423501968383789, 6, 3000, 'Kel''Thuzad - Alcove 6 - Unstoppable Abomination'),
(15990, 0, 17, 23562, 3713.2349, -5169.0063, 143.79985, 6.274236679077148437, 6, 3000, 'Kel''Thuzad - Alcove 6 - Unstoppable Abomination'),
(15990, 0, 18, 23563, 3704.658, -5178.262, 143.7575, 5.895214080810546875, 6, 3000, 'Kel''Thuzad - Alcove 6 - Soul Weaver'),
(15990, 0, 19, 23561, 3743.0981, -5161.342, 143.55476, 2.71881866455078125, 6, 3000, 'Kel''Thuzad - Alcove 7 - Soldier of the Frozen Wastes'),
(15990, 0, 19, 23561, 3744.3572, -5156.203, 143.25839, 4.947091102600097656, 6, 3000, 'Kel''Thuzad - Alcove 7 - Soldier of the Frozen Wastes'),
(15990, 0, 19, 23561, 3746.5247, -5152.0337, 143.26414, 2.393325567245483398, 6, 3000, 'Kel''Thuzad - Alcove 7 - Soldier of the Frozen Wastes'),
(15990, 0, 19, 23561, 3749.9465, -5158.7163, 143.26831, 0.557352662086486816, 6, 3000, 'Kel''Thuzad - Alcove 7 - Soldier of the Frozen Wastes'),
(15990, 0, 19, 23561, 3751.198, -5167.764, 143.63687, 5.593857288360595703, 6, 3000, 'Kel''Thuzad - Alcove 7 - Soldier of the Frozen Wastes'),
(15990, 0, 19, 23561, 3753.8442, -5153.0938, 143.37166, 3.904908418655395507, 6, 3000, 'Kel''Thuzad - Alcove 7 - Soldier of the Frozen Wastes'),
(15990, 0, 19, 23561, 3756.0847, -5155.7764, 143.57132, 3.009217262268066406, 6, 3000, 'Kel''Thuzad - Alcove 7 - Soldier of the Frozen Wastes'),
(15990, 0, 19, 23561, 3756.3833, -5148.479, 143.48767, 0.24592350423336029, 6, 3000, 'Kel''Thuzad - Alcove 7 - Soldier of the Frozen Wastes'),
(15990, 0, 19, 23561, 3757.3606, -5169.438, 143.69229, 6.158371448516845703, 6, 3000, 'Kel''Thuzad - Alcove 7 - Soldier of the Frozen Wastes'),
(15990, 0, 19, 23561, 3757.9744, -5164.038, 143.60634, 3.63738250732421875, 6, 3000, 'Kel''Thuzad - Alcove 7 - Soldier of the Frozen Wastes'),
(15990, 0, 20, 23562, 3744.7913, -5162.3066, 143.60262, 2.732643842697143554, 6, 3000, 'Kel''Thuzad - Alcove 7 - Unstoppable Abomination'),
(15990, 0, 20, 23562, 3753.1848, -5160.274, 143.37161, 3.382213354110717773, 6, 3000, 'Kel''Thuzad - Alcove 7 - Unstoppable Abomination'),
(15990, 0, 20, 23562, 3757.4424, -5152.1367, 143.66374, 2.565634012222290039, 6, 3000, 'Kel''Thuzad - Alcove 7 - Unstoppable Abomination'),
(15990, 0, 21, 23563, 3750.655, -5162.9395, 143.43379, 4.689489364624023437, 6, 3000, 'Kel''Thuzad - Alcove 7 - Soul Weaver');
-- Soldier of the Frozen Wastes, Unstoppable Abomination, Soul Weaver (Entry 23561, 23562, 23563)
-- Alcove packs use the phase 1 minion script; soldiers and weavers carry Dark Blast and Wail of Souls
UPDATE `creature_template` SET `ScriptName` = 'boss_kelthuzad_minion' WHERE (`entry` IN (23561, 23562, 23563));

DELETE FROM `creature_template_addon` WHERE (`entry` IN (23561, 23563, 30016, 30047));
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(23561, 0, 0, 0, 0, 0, 0, '28458'),
(23563, 0, 0, 0, 0, 0, 0, '28460'),
(30016, 0, 0, 0, 0, 0, 0, '55713'),
(30047, 0, 0, 0, 0, 0, 0, '55717');
-- Chains of Kel'Thuzad (Spell 28408)
-- Lands on two players
DELETE FROM `spell_script_names` WHERE (`spell_id` = 28408) AND (`ScriptName` = 'spell_kelthuzad_chains_of_kelthuzad');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(28408, 'spell_kelthuzad_chains_of_kelthuzad');
-- Blizzard (Entry 16474)
-- Summoned by Summon Blizzard, follows someone in the fight
UPDATE `creature_template` SET `ScriptName` = 'npc_sapphiron_blizzard' WHERE (`entry` = 16474);
-- Summon Blizzard, Sapphiron Achievement Check (Spell 28560, 60539)
DELETE FROM `spell_script_names` WHERE (`spell_id` = 28560) AND (`ScriptName` = 'spell_sapphiron_summon_blizzard');
DELETE FROM `spell_script_names` WHERE (`spell_id` = 60539) AND (`ScriptName` = 'spell_sapphiron_achievement_check');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(28560, 'spell_sapphiron_summon_blizzard'),
(60539, 'spell_sapphiron_achievement_check');
-- Chill (Spell 28547)
-- In 25-man the first Chill of a Blizzard is the 10-man version. With this row the core would always swap it for 55699
DELETE FROM `spelldifficulty_dbc` WHERE (`ID` = 28547);
-- Sapphiron's Wing Buffet (Entry 17025)
-- Knocks players back at every liftoff
UPDATE `creature_template` SET `unit_flags` = 33554944, `ScriptName` = 'npc_sapphiron_wing_buffet', `VerifiedBuild` = 47168 WHERE (`entry` = 17025);

DELETE FROM `spell_script_names` WHERE (`spell_id` = 29328) AND (`ScriptName` = 'spell_sapphiron_wing_buffet');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(29328, 'spell_sapphiron_wing_buffet');
-- 25-man speeds: the same as in 10-man
-- Sapphiron, Blizzard, Guardian of Icecrown (Entry 29991, 30000, 30057)
UPDATE `creature_template` SET `speed_walk` = 1, `speed_run` = 2.14286, `VerifiedBuild` = 47168 WHERE (`entry` = 29991);
UPDATE `creature_template` SET `speed_walk` = 1.2, `speed_run` = 0.42857, `VerifiedBuild` = 47168 WHERE (`entry` = 30000);
UPDATE `creature_template` SET `speed_walk` = 4.8, `speed_run` = 1.71429, `VerifiedBuild` = 47168 WHERE (`entry` = 30057);
-- Alcove packs: Soldier of the Frozen Wastes, Unstoppable Abomination, Soul Weaver (Entry 30016, 30049, 30047)
UPDATE `creature_template` SET `speed_walk` = 1, `speed_run` = 0.42857, `VerifiedBuild` = 47168 WHERE (`entry` = 30016);
UPDATE `creature_template` SET `speed_walk` = 1, `speed_run` = 0.71429, `VerifiedBuild` = 47168 WHERE (`entry` = 30049);
UPDATE `creature_template` SET `speed_walk` = 0.28, `speed_run` = 0.1, `VerifiedBuild` = 47168 WHERE (`entry` = 30047);
-- Waves: Soldier of the Frozen Wastes, Unstoppable Abomination, Soul Weaver (Entry 16427, 16428, 30018)
-- Soldiers and abominations: the middle of the sniffed range, the script picks one for each add
UPDATE `creature_template` SET `speed_walk` = 0.4, `speed_run` = 0.42857, `VerifiedBuild` = 47168 WHERE (`entry` IN (16427, 30015));
UPDATE `creature_template` SET `speed_walk` = 0.4, `speed_run` = 0.71429, `VerifiedBuild` = 47168 WHERE (`entry` IN (16428, 30048));
UPDATE `creature_template` SET `speed_walk` = 0.4, `speed_run` = 0.1, `VerifiedBuild` = 47168 WHERE (`entry` = 30018);
-- Unstoppable Abomination, waves and alcove packs (Entry 16428, 23562)
-- Emote for the Frenzy below 1% health
DELETE FROM `creature_text` WHERE (`CreatureID` IN (16428, 23562));
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(16428, 0, 0, '%s goes into a frenzy!', 16, 0, 100, 0, 0, 0, 38630, 0, 'Unstoppable Abomination EMOTE_ABOMINATION_FRENZY'),
(23562, 0, 0, '%s goes into a frenzy!', 16, 0, 100, 0, 0, 0, 38630, 0, 'Unstoppable Abomination EMOTE_ABOMINATION_FRENZY');
