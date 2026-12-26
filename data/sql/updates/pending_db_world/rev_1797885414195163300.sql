-- Sands of Nasam (Valiance Keep beach)

-- Small Fire: lit by the Flamespitters' 'Cosmetic - Incinerate to Random Target' on a Coldarra Invisman, burns 21s
DELETE FROM `gameobject` WHERE `id`=190194 AND `guid` IN (61267, 61268, 61269, 61271, 61273, 61275, 61280, 61284, 61292, 61296);

DELETE FROM `smart_scripts` WHERE `entryorguid`=24771 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24771, 0, 0, 0, 38, 0, 100, 512, 1, 1, 0, 0, 0, 0, 80, 2477100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Coldarra Invisman - On Data Set 1 1 - Run Script (No Repeat)'),
(24771, 0, 1, 0, 8, 0, 100, 0, 45863, 0, 0, 0, 0, 0, 50, 190194, 21, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Coldarra Invisman - On Spellhit ''Cosmetic - Incinerate to Random Target'' - Summon Gameobject ''Small Fire''');
UPDATE `creature` SET `position_z`=9.3160925 WHERE `id`=24771 AND `guid`=114305; -- Coldarra Invisman (was 9.64778)
UPDATE `creature` SET `position_z`=27.453566 WHERE `id`=24771 AND `guid`=114306; -- Coldarra Invisman (was 27.6339)
UPDATE `creature` SET `position_z`=39.367924 WHERE `id`=24771 AND `guid`=114309; -- Coldarra Invisman (was 39.5058)
UPDATE `creature` SET `VerifiedBuild`=53788, `CreateObject`=1 WHERE `id`=24771 AND `guid` IN (114304); -- Coldarra Invisman
UPDATE `creature` SET `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=24771 AND `guid` IN (114305, 114306, 114307, 114308, 114309, 114310, 114311, 114312, 114326); -- Coldarra Invisman

-- Scourged Flamespitter
UPDATE `creature` SET `position_x`=2183.014, `position_y`=5395.029, `position_z`=20.503155, `orientation`=4.29351 WHERE `id`=25582 AND `guid`=118400; -- Scourged Flamespitter (was 2204.4, 5393.9, 39.3)
UPDATE `creature` SET `position_x`=2180.5347, `position_y`=5403.3896, `position_z`=17.565882, `orientation`=3.996804 WHERE `id`=25582 AND `guid`=118424; -- Scourged Flamespitter (was 2188.1, 5390.7, 36.8)
UPDATE `creature` SET `VerifiedBuild`=50664, `CreateObject`=1 WHERE `id`=25582 AND `guid` IN (118406); -- Scourged Flamespitter
UPDATE `creature` SET `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=25582 AND `guid` IN (118375, 118400, 118405, 118407, 118408, 118409, 118421, 118422, 118423, 118424, 118425, 118426, 118427, 118428, 118429); -- Scourged Flamespitter
DELETE FROM `creature_formations` WHERE `leaderGUID`=118406 AND `memberGUID` IN (118400, 118406, 118424);
UPDATE `creature_template` SET `flags_extra`=`flags_extra`|134217728 WHERE `entry`=25582; -- Scourged Flamespitter (load entry and guid SAI)
-- They spit in five groups of three: 118422 was in the wrong group, 118400 and 118424 are new
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-118400, -118422, -118424, 25582) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-118424, 0, 0, 0, 1, 0, 100, 512, 7000, 7000, 8000, 8000, 0, 0, 11, 45863, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourged Flamespitter - Out of Combat - Cast ''Cosmetic - Incinerate to Random Target'''),
(-118422, 0, 0, 0, 1, 0, 100, 512, 4000, 4000, 8000, 8000, 0, 0, 11, 45863, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourged Flamespitter - Out of Combat - Cast ''Cosmetic - Incinerate to Random Target'''),
(-118400, 0, 0, 0, 1, 0, 100, 512, 7000, 7000, 8000, 8000, 0, 0, 11, 45863, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourged Flamespitter - Out of Combat - Cast ''Cosmetic - Incinerate to Random Target'''),
(25582, 0, 1, 0, 0, 0, 100, 0, 0, 0, 3200, 6000, 0, 0, 11, 32707, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourged Flamespitter - In Combat - Cast ''Incinerate''');

-- Valiance Keep Footman: every beach Crawler summons one on the Generic Trigger LAB closest to it
UPDATE `spell_dbc` SET `DurationIndex`=21, `Effect_1`=28, `ImplicitTargetA_1`=46, `EffectMiscValue_1`=25313, `EffectMiscValueB_1`=64 WHERE `ID`=45704; -- Summon Hostile Footman
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=45704;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 45704, 0, 0, 31, 0, 3, 24042, 0, 0, 0, 0, '', 'Summon Hostile Footman - Target Generic Trigger LAB');
DELETE FROM `creature` WHERE `id`=25313 AND `guid` IN (117591, 117592, 117593, 117594, 117595, 117596, 117597, 117598, 117599, 117600, 117601, 117602,
117603, 117604, 117605, 117606, 117607, 117608, 117609, 117610, 117611, 117612, 117613);

UPDATE `creature_template` SET `flags_extra`=`flags_extra`|134217728 WHERE `entry`=25227; -- Crypt Crawler (load entry and guid SAI)
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (25228, 25313); -- Risen Crypt Lord, Valiance Keep Footman
UPDATE `creature_template_addon` SET `emote`=0 WHERE `entry`=25313; -- Valiance Keep Footman (was 333)
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (25227, 25313, -107445, -107446, -107447, -107448, -107449, -107450, -108733, -108734, -108737, -108739, -108740, -108742, -108743, -108744, -108745, -108746, -108749, -108750, -108753, -108754, -108755, -108756, -108757, -108758, -108759, -108760, -108761, -108762) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(25227, 0, 0, 0, 0, 0, 100, 0, 1000, 1000, 1000, 1000, 0, 0, 11, 31600, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - In Combat - Cast ''Crypt Scarabs'''),
(-107445, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-107446, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-107447, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-107448, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-107449, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-107450, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108733, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108734, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108737, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108739, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108740, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108742, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108743, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108744, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108745, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108746, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108749, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108750, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108753, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108754, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108755, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108756, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108757, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108758, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108759, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108760, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108761, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(-108762, 0, 1000, 0, 60, 0, 100, 256, 1000, 2000, 60300, 61200, 0, 0, 11, 45704, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Crawler - On Update - Cast ''Summon Hostile Footman'''),
(25313, 0, 0, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Valiance Keep Footman - On Just Summoned - Start Attacking Summoner'),
(25313, 0, 1, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 5700, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Valiance Keep Footman - On Just Died - Despawn In 5700 ms'),
(25313, 0, 2, 0, 7, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 5700, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Valiance Keep Footman - On Evade - Despawn In 5700 ms'),
(25313, 0, 3, 0, 1, 0, 100, 1, 7300, 11600, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Valiance Keep Footman - Out of Combat - Despawn Instant (No Repeat)');

-- Crypt Crawler: static on the beach, wandering on the hills
UPDATE `creature` SET `position_x`=2184.301, `position_y`=5664.581, `position_z`=39.04356, `orientation`=5.5634365, `wander_distance`=7 WHERE `id`=25227 AND `guid`=108724; -- Crypt Crawler
UPDATE `creature` SET `position_x`=2140.2996, `position_y`=5687.59, `position_z`=39.073563, `orientation`=1.2691928, `wander_distance`=8 WHERE `id`=25227 AND `guid`=108726; -- Crypt Crawler (was 2146.2, 5692.1, 41.8)
UPDATE `creature` SET `position_x`=2429.8462, `position_y`=5438.0757, `position_z`=22.217056, `orientation`=5.7595863, `wander_distance`=8 WHERE `id`=25227 AND `guid`=108732; -- Crypt Crawler (was 2427.3, 5436.8, 21.6)
UPDATE `creature` SET `position_x`=2209.9868, `position_y`=5530.19, `position_z`=6.8993654, `orientation`=4.8520155 WHERE `id`=25227 AND `guid`=108733; -- Crypt Crawler
UPDATE `creature` SET `wander_distance`=10 WHERE `id`=25227 AND `guid`=108736; -- Crypt Crawler
UPDATE `creature` SET `position_x`=2475.4746, `position_y`=5477.5273, `position_z`=29.02771, `orientation`=2.6529005, `wander_distance`=9 WHERE `id`=25227 AND `guid`=108741; -- Crypt Crawler (was 2477.1, 5478.1, 29.3)
UPDATE `creature` SET `position_x`=2165.9624, `position_y`=5525.4854, `position_z`=2.8404262, `orientation`=5.0440016 WHERE `id`=25227 AND `guid`=108742; -- Crypt Crawler (was 2164.3, 5529.2, 3.5)
UPDATE `creature` SET `position_x`=2162.2585, `position_y`=5624.8716, `position_z`=27.02549, `orientation`=2.3603382, `wander_distance`=10 WHERE `id`=25227 AND `guid`=108747; -- Crypt Crawler (was 2163.5, 5628.6, 28.4)
UPDATE `creature` SET `position_x`=2436.7756, `position_y`=5481.183, `position_z`=28.50502, `orientation`=5.969026, `wander_distance`=7 WHERE `id`=25227 AND `guid`=108748; -- Crypt Crawler (was 2435.1, 5486.3, 28.1)
UPDATE `creature` SET `position_x`=2496.2896, `position_y`=5411.533, `position_z`=27.777906, `orientation`=1.2740903, `wander_distance`=7 WHERE `id`=25227 AND `guid`=108751; -- Crypt Crawler (was 2494.9, 5414, 27)
UPDATE `creature` SET `position_x`=2471.1938, `position_y`=5436.982, `position_z`=27.195324, `orientation`=3.3335788, `wander_distance`=9 WHERE `id`=25227 AND `guid`=108752; -- Crypt Crawler (was 2472.4, 5434, 27.3)
UPDATE `creature` SET `position_x`=2341.0232, `position_y`=5383.9507, `position_z`=1.6027404, `orientation`=3.159046 WHERE `id`=25227 AND `guid`=108755; -- Crypt Crawler (was 2336.3, 5389.3, 1.7)
UPDATE `creature` SET `wander_distance`=0, `MovementType`=0 WHERE `id`=25227 AND `guid` IN (108733, 108734, 108737, 108739, 108740, 108742, 108743, 108744, 108745,
108746, 108749, 108750, 108753, 108754, 108755, 108756, 108757, 108758, 108759, 108760, 108761, 108762); -- Crypt Crawler (beach)
UPDATE `creature` SET `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25227 AND `guid` IN (108732, 108741, 108748, 108751, 108752); -- Crypt Crawler
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=25227 AND `guid` IN (108743); -- Crypt Crawler
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=25227 AND `guid` IN (108733, 108734, 108737, 108739, 108740, 108742, 108744, 108745, 108750, 108754, 108756, 108758, 108761); -- Crypt Crawler
UPDATE `creature` SET `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=25227 AND `guid` IN (108746, 108749, 108753, 108755, 108757, 108759, 108760, 108762); -- Crypt Crawler
UPDATE `creature` SET `VerifiedBuild`=69933, `CreateObject`=2 WHERE `id`=25227 AND `guid` IN (108724); -- Crypt Crawler
UPDATE `creature` SET `VerifiedBuild`=70961, `CreateObject`=2 WHERE `id`=25227 AND `guid` IN (108726, 108747); -- Crypt Crawler
DELETE FROM `creature` WHERE `id`=25227 AND `guid` IN (107445, 107446, 107447, 107448, 107449, 107450);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(107445, 25227, 571, 0, 0, 1, 1, 0, 2280.4563, 5403.382, 2.1962352, 3.5604715, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 53788, 2, NULL), -- Crypt Crawler
(107446, 25227, 571, 0, 0, 1, 1, 0, 2327.8118, 5430.246, 2.1463523, 3.4208453, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Crypt Crawler
(107447, 25227, 571, 0, 0, 1, 1, 0, 2243.7783, 5495.6914, 6.4274306, 5.096361, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Crypt Crawler
(107448, 25227, 571, 0, 0, 1, 1, 0, 2370.1118, 5411.7856, 2.4364433, 3.3859386, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 53788, 2, NULL), -- Crypt Crawler
(107449, 25227, 571, 0, 0, 1, 1, 0, 2155.202, 5500.656, 0.33579534, 5.1661744, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 2, NULL), -- Crypt Crawler
(107450, 25227, 571, 0, 0, 1, 1, 0, 2050.5166, 5473.7993, 0.33581233, 6.006532, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 52237, 1, NULL); -- Crypt Crawler

-- Risen Crypt Lord: leaves a burrow, runs to the bridge and stays there
UPDATE `creature` SET `position_x`=2113.3777, `position_y`=5679.86, `position_z`=31.77473, `orientation`=4.468043, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25228 AND `guid`=108835; -- Risen Crypt Lord (was 2248.2, 5445, 2.4)
UPDATE `creature` SET `position_x`=2471.9973, `position_y`=5413.893, `position_z`=22.591766, `orientation`=4.9741883, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25228 AND `guid`=108836; -- Risen Crypt Lord (was 2471.7, 5369.9, 23.9)
UPDATE `creature` SET `position_x`=2448.5762, `position_y`=5452.5483, `position_z`=17.6868, `orientation`=4.677482, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25228 AND `guid`=108837; -- Risen Crypt Lord (was 2442.4, 5454.4, 19.8)
UPDATE `creature` SET `position_x`=2121.6772, `position_y`=5637.759, `position_z`=30.86867, `orientation`=5.6374135, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25228 AND `guid`=108838; -- Risen Crypt Lord (was 2187.4, 5525.6, 6.7)
UPDATE `creature` SET `position_x`=2152.332, `position_y`=5664.492, `position_z`=31.864262, `orientation`=4.6076694, `spawntimesecs`=300, `wander_distance`=0, `MovementType`=0, `VerifiedBuild`=45770, `CreateObject`=2 WHERE `id`=25228 AND `guid`=108839; -- Risen Crypt Lord (was 2148.5, 5651, 29.2)
DELETE FROM `creature_addon` WHERE `guid` IN (108836, 108837, 108838, 108839);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-108835, -108836, -108837, -108838, -108839) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-108835, 0, 0, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1088350, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Risen Crypt Lord - On Respawn - Start Path 1088350'),
(-108836, 0, 0, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1088360, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Risen Crypt Lord - On Respawn - Start Path 1088360'),
(-108837, 0, 0, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1088370, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Risen Crypt Lord - On Respawn - Start Path 1088370'),
(-108838, 0, 0, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1088380, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Risen Crypt Lord - On Respawn - Start Path 1088380'),
(-108839, 0, 0, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 1088390, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Risen Crypt Lord - On Respawn - Start Path 1088390');
DELETE FROM `waypoint_data` WHERE `id` IN (1088350, 1088360, 1088370, 1088380, 1088390);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(1088350, 1, 2113.3777, 5679.86, 31.77473, NULL, 0, 18000, 0, 1, 0, 100, 0),
(1088350, 2, 2136.373, 5616.432, 33.30674, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 3, 2139.9387, 5598.6313, 17.931309, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 4, 2151.5305, 5574.7427, 5.3583097, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 5, 2163.971, 5565.104, 6.818455, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 6, 2171.6233, 5539.957, 6.919349, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 7, 2181.5322, 5528.2827, 6.585965, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 8, 2191.6113, 5520.6865, 5.4802523, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 9, 2206.7104, 5507.924, 3.472207, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 10, 2214.9622, 5492.7593, 3.0916276, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 11, 2225.2625, 5475.126, 2.7974381, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 12, 2232.2356, 5450.818, 2.4315934, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 13, 2248.2231, 5445.0327, 2.4425418, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088350, 14, 2252.6162, 5421.4365, 1.7145687, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088360, 1, 2471.9973, 5413.893, 22.591766, NULL, 0, 1300, 0, 1, 0, 100, 0),
(1088360, 2, 2454.0996, 5421.459, 25.275635, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088360, 3, 2449.516, 5417.81, 23.984253, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088360, 4, 2440.1804, 5409.511, 19.407227, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088360, 5, 2433.1985, 5396.3657, 11.618975, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088360, 6, 2419.8606, 5390.245, 4.2317677, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088360, 7, 2394.3967, 5400.557, 1.8970072, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088360, 8, 2360.764, 5417.569, 2.307856, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088360, 9, 2341.331, 5426.1597, 2.1162057, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088360, 10, 2316.7795, 5427.4663, 2.197699, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088360, 11, 2286.5657, 5425.8037, 1.5247694, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088360, 12, 2248.7031, 5419.5386, 1.7145687, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088370, 1, 2448.5762, 5452.5483, 17.6868, NULL, 0, 1300, 0, 1, 0, 100, 0),
(1088370, 2, 2436.553, 5423.541, 22.484741, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088370, 3, 2440.1804, 5409.511, 19.407227, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088370, 4, 2433.1985, 5396.3657, 11.618975, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088370, 5, 2419.8606, 5390.245, 4.2317677, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088370, 6, 2394.3967, 5400.557, 1.8970072, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088370, 7, 2360.764, 5417.569, 2.307856, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088370, 8, 2341.331, 5426.1597, 2.1162057, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088370, 9, 2316.7795, 5427.4663, 2.197699, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088370, 10, 2286.5657, 5425.8037, 1.5247694, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088370, 11, 2248.7031, 5419.5386, 1.7145687, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 1, 2121.6772, 5637.759, 30.86867, NULL, 0, 1300, 0, 1, 0, 100, 0),
(1088380, 2, 2136.373, 5616.432, 33.30674, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 3, 2139.9387, 5598.6313, 17.931309, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 4, 2151.5305, 5574.7427, 5.3583097, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 5, 2163.971, 5565.104, 6.818455, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 6, 2171.6233, 5539.957, 6.919349, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 7, 2181.5322, 5528.2827, 6.585965, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 8, 2191.6113, 5520.6865, 5.4802523, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 9, 2206.7104, 5507.924, 3.472207, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 10, 2214.9622, 5492.7593, 3.0916276, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 11, 2225.2625, 5475.126, 2.7974381, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 12, 2232.2356, 5450.818, 2.4315934, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 13, 2248.2231, 5445.0327, 2.4425418, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088380, 14, 2252.6162, 5421.4365, 1.7145687, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 1, 2152.332, 5664.492, 31.864262, NULL, 0, 20000, 0, 1, 0, 100, 0),
(1088390, 2, 2136.373, 5616.432, 33.30674, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 3, 2139.9387, 5598.6313, 17.931309, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 4, 2151.5305, 5574.7427, 5.3583097, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 5, 2163.971, 5565.104, 6.818455, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 6, 2171.6233, 5539.957, 6.919349, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 7, 2181.5322, 5528.2827, 6.585965, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 8, 2191.6113, 5520.6865, 5.4802523, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 9, 2206.7104, 5507.924, 3.472207, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 10, 2214.9622, 5492.7593, 3.0916276, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 11, 2225.2625, 5475.126, 2.7974381, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 12, 2232.2356, 5450.818, 2.4315934, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 13, 2248.2231, 5445.0327, 2.4425418, NULL, 0, 0, 0, 1, 0, 100, 0),
(1088390, 14, 2252.6162, 5421.4365, 1.7145687, NULL, 0, 0, 0, 1, 0, 100, 0);

-- Valiance Keep Rifleman
UPDATE `creature_template_addon` SET `emote`=214 WHERE `entry`=25311; -- Valiance Keep Rifleman (was 0)
UPDATE `creature` SET `position_x`=2306.869, `position_y`=5416.1323, `position_z`=2.1707702, `orientation`=0.54105204 WHERE `id`=25311 AND `guid`=56820; -- Valiance Keep Rifleman (was 2309.2, 5411.2, 1.7)
UPDATE `creature` SET `position_x`=2308.4636, `position_y`=5414.1084, `position_z`=2.0051184, `orientation`=0.36651915 WHERE `id`=25311 AND `guid`=56822; -- Valiance Keep Rifleman (was 2307.9, 5413.2, 1.9)
UPDATE `creature` SET `position_x`=2309.278, `position_y`=5409.169, `position_z`=1.7301698, `orientation`=6.161012 WHERE `id`=25311 AND `guid`=56823; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2309.8545, `position_y`=5406.4434, `position_z`=1.7301698, `orientation`=0.05235988 WHERE `id`=25311 AND `guid`=56825; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2309.2085, `position_y`=5403.156, `position_z`=1.6995953, `orientation`=6.0562925 WHERE `id`=25311 AND `guid`=56826; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2148.2158, `position_y`=5494.791, `position_z`=0.37745395, `orientation`=1.2042772 WHERE `id`=25311 AND `guid`=117208; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2172.884, `position_y`=5364.682, `position_z`=33.02438, `orientation`=1.225569 WHERE `id`=25311 AND `guid`=117234; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2171.1243, `position_y`=5365.3813, `position_z`=25.863642, `orientation`=1.1519173 WHERE `id`=25311 AND `guid`=117235; -- Valiance Keep Rifleman (was 2171.6, 5365.8, 24.3)
UPDATE `creature` SET `position_x`=2174.2795, `position_y`=5364.5605, `position_z`=25.605522, `orientation`=1.2042772 WHERE `id`=25311 AND `guid`=117236; -- Valiance Keep Rifleman (was 2176.4, 5364.3, 24.3)
UPDATE `creature` SET `position_x`=2182.069, `position_y`=5343.4487, `position_z`=48.246323, `orientation`=1.3439035 WHERE `id`=25311 AND `guid`=117237; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2176.7422, `position_y`=5363.862, `position_z`=33.133614, `orientation`=1.2225671 WHERE `id`=25311 AND `guid`=117272; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2140.3567, `position_y`=5495.7485, `position_z`=0.3359853, `orientation`=1.6057029 WHERE `id`=25311 AND `guid`=117273; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2159.8965, `position_y`=5454.2607, `position_z`=1.1236504, `orientation`=1.4660766 WHERE `id`=25311 AND `guid`=117276; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2347.2625, `position_y`=5435.9795, `position_z`=2.0942612, `orientation`=0.54105204 WHERE `id`=25311 AND `guid`=117278; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2344.9485, `position_y`=5439.582, `position_z`=1.7574694, `orientation`=0.47123888 WHERE `id`=25311 AND `guid`=117279; -- Valiance Keep Rifleman (was 2343.8, 5439.3, 1.7)
UPDATE `creature` SET `position_x`=2348.5378, `position_y`=5432.2075, `position_z`=2.2793043, `orientation`=0.5934119 WHERE `id`=25311 AND `guid`=117282; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2348.1047, `position_y`=5429.061, `position_z`=2.2946582, `orientation`=6.0388393 WHERE `id`=25311 AND `guid`=117283; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2347.786, `position_y`=5426.44, `position_z`=2.2487164, `orientation`=5.951573 WHERE `id`=25311 AND `guid`=117284; -- Valiance Keep Rifleman (was 2347.9, 5427.8, 2.2)
UPDATE `creature` SET `position_x`=2250.4827, `position_y`=5460.564, `position_z`=3.5308223, `orientation`=1.5882496 WHERE `id`=25311 AND `guid`=117286; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2252.809, `position_y`=5460.4595, `position_z`=3.5125053, `orientation`=1.6929693 WHERE `id`=25311 AND `guid`=117287; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2143.0156, `position_y`=5495.795, `position_z`=0.33610445, `orientation`=1.727876 WHERE `id`=25311 AND `guid`=117289; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2245.1953, `position_y`=5459.005, `position_z`=3.3227205, `orientation`=2.042035 WHERE `id`=25311 AND `guid`=117291; -- Valiance Keep Rifleman
UPDATE `creature` SET `position_x`=2247.261, `position_y`=5460.416, `position_z`=3.5050423, `orientation`=1.850049 WHERE `id`=25311 AND `guid`=117304; -- Valiance Keep Rifleman
UPDATE `creature` SET `VerifiedBuild`=50664, `CreateObject`=1 WHERE `id`=25311 AND `guid` IN (117207, 117208, 117273, 117280, 117286, 117287, 117289, 117291, 117303, 117304); -- Valiance Keep Rifleman
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=25311 AND `guid` IN (56820, 56822, 56823, 56826, 117209, 117210, 117211, 117276, 117277, 117278, 117279, 117282, 117283, 117284); -- Valiance Keep Rifleman
UPDATE `creature` SET `VerifiedBuild`=53788, `CreateObject`=1 WHERE `id`=25311 AND `guid` IN (56825, 117234, 117235, 117236, 117237, 117272); -- Valiance Keep Rifleman

-- Valiance Keep Cannoneer and triggers
UPDATE `creature` SET `VerifiedBuild`=53788, `CreateObject`=1 WHERE `id`=25306 AND `guid` IN (116847); -- Valiance Keep Cannoneer
UPDATE `creature` SET `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=25306 AND `guid` IN (116770, 116777); -- Valiance Keep Cannoneer
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24042 AND `guid` IN (117990, 117991, 117993, 117996, 118009, 118012, 118013, 118023, 118026); -- Generic Trigger LAB
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24042 AND `guid` IN (117988, 117992, 117994, 118015); -- Generic Trigger LAB
UPDATE `creature` SET `VerifiedBuild`=53788, `CreateObject`=1 WHERE `id`=24042 AND `guid` IN (117995, 118008, 118010, 118011, 118016, 118029); -- Generic Trigger LAB
UPDATE `creature` SET `VerifiedBuild`=53788, `CreateObject`=2 WHERE `id`=24042 AND `guid` IN (117989, 117997, 118014, 118017, 118022, 118024, 118025, 118027, 118028); -- Generic Trigger LAB
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=1 WHERE `id`=24921 AND `guid` IN (103933, 103934, 103935, 103937, 103938, 103943, 103944, 103947, 103948, 103949, 103964, 103965, 103968, 103969, 103979, 103980, 103981, 103988, 103989, 103990, 103991); -- Cosmetic Trigger - LAB
UPDATE `creature` SET `VerifiedBuild`=52237, `CreateObject`=2 WHERE `id`=24921 AND `guid` IN (103945); -- Cosmetic Trigger - LAB
UPDATE `creature` SET `VerifiedBuild`=53788, `CreateObject`=1 WHERE `id`=24921 AND `guid` IN (103936, 103942, 103946, 103962, 103963, 103966, 103967, 103982); -- Cosmetic Trigger - LAB
