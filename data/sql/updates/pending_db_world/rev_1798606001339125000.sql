-- ----------------------------------------------------------------------------------------------------
-- Naxxramas, Plague Quarter: spawns, packs, patrols, spells and timers for 10 and 25 man, from sniffs
--
-- spawnMask: 2 = 25-man, 3 = both sizes. New spawns use GUIDs 170000 to 170006.
-- ----------------------------------------------------------------------------------------------------

-- Noth the Plaguebringer (15954): where he teleports to and where his adds rise
UPDATE `spell_target_position` SET `PositionX` = 2633.49, `PositionY` = -3529.56, `PositionZ` = 274.111, `Orientation` = 6.27271, `VerifiedBuild` = 46368 WHERE `ID` = 29216 AND `EffectIndex` = 0;
UPDATE `spell_target_position` SET `PositionX` = 2685.06, `PositionY` = -3502.37, `PositionZ` = 261.315, `VerifiedBuild` = 46368 WHERE `ID` = 29231 AND `EffectIndex` = 0;
UPDATE `spell_target_position` SET `PositionX` = 2646.37, `PositionY` = -3466.23, `PositionZ` = 263.181, `Orientation` = 5.51524, `VerifiedBuild` = 46368 WHERE `ID` = 29217 AND `EffectIndex` = 0;
UPDATE `spell_target_position` SET `PositionX` = 2646.37, `PositionY` = -3466.23, `PositionZ` = 263.181, `Orientation` = 5.51524, `VerifiedBuild` = 46368 WHERE `ID` = 29247 AND `EffectIndex` = 0;
UPDATE `spell_target_position` SET `PositionX` = 2704.86, `PositionY` = -3458.79, `PositionZ` = 264.15, `Orientation` = 4.55531, `VerifiedBuild` = 46368 WHERE `ID` = 29224 AND `EffectIndex` = 0;
UPDATE `spell_target_position` SET `PositionX` = 2704.86, `PositionY` = -3458.79, `PositionZ` = 264.15, `Orientation` = 4.55531, `VerifiedBuild` = 46368 WHERE `ID` = 29248 AND `EffectIndex` = 0;
UPDATE `spell_target_position` SET `PositionX` = 2724.76, `PositionY` = -3514.27, `PositionZ` = 263.15, `Orientation` = 2.93215, `VerifiedBuild` = 46368 WHERE `ID` = 29249 AND `EffectIndex` = 0;
UPDATE `spell_target_position` SET `PositionX` = 2725.71, `PositionY` = -3463.45, `PositionZ` = 263.498, `Orientation` = 3.68265, `VerifiedBuild` = 46368 WHERE `ID` = 29225 AND `EffectIndex` = 0;
UPDATE `spell_target_position` SET `PositionX` = 2727.58, `PositionY` = -3535.23, `PositionZ` = 263.095, `Orientation` = 2.94961, `VerifiedBuild` = 46368 WHERE `ID` = 29262 AND `EffectIndex` = 0;

-- Noth the Plaguebringer (15954): despawns on a wipe, he can be on the balcony then (CREATURE_FLAG_EXTRA_HARD_RESET)
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x80000000 WHERE `entry` IN (15954, 29615);

-- Plagued Warrior (16984): Cleave timer
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16984 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16984, 0, 0, 0, 0, 0, 100, 0, 7000, 18000, 7000, 17000, 0, 0, 11, 15496, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Warrior - In Combat - Cast ''Cleave'''),
(16984, 0, 1, 0, 5, 0, 100, 512, 0, 0, 1, 0, 0, 0, 34, 119, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Warrior - On Killed Unit - Set Instance Data 119 to 0');

-- Plagued Champion (16983): spell timers
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16983 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16983, 0, 0, 0, 0, 0, 100, 0, 4400, 13400, 9000, 11000, 0, 0, 11, 32736, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Champion - In Combat - Cast ''Mortal Strike'''),
(16983, 0, 1, 0, 0, 0, 100, 0, 3600, 13400, 9700, 10900, 0, 0, 11, 30138, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Champion - In Combat - Cast ''Shadow Shock'''),
(16983, 0, 2, 0, 5, 0, 100, 512, 0, 0, 1, 0, 0, 0, 34, 119, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Champion - On Killed Unit - Set Instance Data 119 to 0');

-- Plagued Guardian (16981): one row for both sizes, timers not sniffed
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16981 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16981, 0, 0, 0, 0, 0, 100, 0, 2000, 5000, 8000, 11000, 0, 0, 11, 54890, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Guardian - In Combat - Cast ''Arcane Explosion'''),
(16981, 0, 1, 0, 5, 0, 100, 512, 0, 0, 1, 0, 0, 0, 34, 119, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Guardian - On Killed Unit - Set Instance Data 119 to 0');

-- Heigan the Unclean (15936): teleport spot, Eruption script and texts
UPDATE `spell_target_position` SET `PositionX` = 2794.61, `PositionY` = -3707.68, `PositionZ` = 276.552, `Orientation` = 2.27626, `VerifiedBuild` = 46368 WHERE `ID` = 30211 AND `EffectIndex` = 0;
DELETE FROM `spell_script_names` WHERE `spell_id` = 29371 AND `ScriptName` = 'spell_heigan_eruption';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(29371, 'spell_heigan_eruption');
UPDATE `creature_text` SET `Text` = 'I see you...', `BroadcastTextId` = 13042 WHERE `CreatureID` = 15936 AND `GroupID` = 0 AND `ID` = 1;
UPDATE `creature_text` SET `comment` = 'heigan SAY_SLEEP' WHERE `CreatureID` = 15936 AND `GroupID` = 1 AND `ID` = 0;

-- Loatheb (16011): permanent aura and Necrotic Aura warnings
UPDATE `creature_template_addon` SET `auras` = '59531' WHERE `entry` IN (16011, 29718);
DELETE FROM `spell_script_names` WHERE `spell_id` IN (59481, 60929) AND `ScriptName` = 'spell_loatheb_necrotic_aura_warning';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(59481, 'spell_loatheb_necrotic_aura_warning'),
(60929, 'spell_loatheb_necrotic_aura_warning');

-- Spore (16286): sniffed faction
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (16286, 30068);

-- Eye Stalk (16236): 20 spots instead of 17, scripted cycle of about 26 s up and 49 s gone
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_naxxramas_eye_stalk' WHERE `entry` = 16236;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16236 AND `source_type` = 0;
UPDATE `creature_template_movement` SET `Flight` = 1 WHERE `CreatureId` IN (16236, 29613);
UPDATE `creature_addon` SET `auras` = '' WHERE `guid` = 128002;
DELETE FROM `creature` WHERE `id` = 16236 AND `guid` IN (128002, 128003, 128004, 128005, 128006, 128007, 128008, 128009, 128010, 128011, 128012, 128013, 128014, 128015, 128016, 128017, 128018, 170004, 170005, 170006);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128002, 16236, 533, 3, 1, 0, 2798.058, -3788.952, 274.9828, 1.51844, 48, 0, 13033, 0, 1, 46368),
(128003, 16236, 533, 3, 1, 0, 2804.246, -3757.4375, 274.9828, 3.64774, 48, 0, 13033, 0, 1, 46368),
(128004, 16236, 533, 3, 1, 0, 2867.3516, -3778.539, 274.9828, 2.47837, 48, 0, 13033, 0, 1, 46368),
(128005, 16236, 533, 3, 1, 0, 2895.1167, -3779.7354, 274.9828, 2.6529, 48, 0, 13033, 0, 1, 46368),
(128006, 16236, 533, 3, 1, 0, 2830.6973, -3777.0325, 274.9828, 2.9147, 48, 0, 13033, 0, 1, 46368),
(128007, 16236, 533, 3, 1, 0, 2851.9165, -3776.4375, 274.9828, 2.53073, 48, 0, 13033, 0, 1, 46368),
(128008, 16236, 533, 3, 1, 0, 2789.6165, -3752.5347, 274.9828, 2.61799, 48, 0, 13033, 0, 1, 46368),
(128009, 16236, 533, 3, 1, 0, 2843.3398, -3767.7388, 274.9828, 3.31613, 48, 0, 13033, 0, 1, 46368),
(128010, 16236, 533, 3, 1, 0, 2797.9368, -3776.8074, 274.9828, 2.35619, 48, 0, 13033, 0, 1, 46368),
(128011, 16236, 533, 3, 1, 0, 2834.597, -3751.337, 274.9828, 4.20624, 48, 0, 13033, 0, 1, 46368),
(128012, 16236, 533, 3, 1, 0, 2862.2747, -3758.3398, 274.9828, 3.36849, 48, 0, 13033, 0, 1, 46368),
(128013, 16236, 533, 3, 1, 0, 2813.235, -3780.7617, 274.9828, 2.49582, 48, 0, 13033, 0, 1, 46368),
(128014, 16236, 533, 3, 1, 0, 2881.5474, -3782.26, 274.9828, 2.47837, 48, 0, 13033, 0, 1, 46368),
(128015, 16236, 533, 3, 1, 0, 2791.8354, -3762.3516, 274.9828, 3.35103, 48, 0, 13033, 0, 1, 46368),
(128016, 16236, 533, 3, 1, 0, 2877.971, -3761.8215, 274.9828, 3.64774, 48, 0, 13033, 0, 1, 46368),
(128017, 16236, 533, 3, 1, 0, 2770.1042, -3782.592, 274.9828, 1.02974, 48, 0, 13033, 0, 1, 46368),
(128018, 16236, 533, 3, 1, 0, 2846.5173, -3789.072, 274.9828, 2.23402, 48, 0, 13033, 0, 1, 46368),
(170004, 16236, 533, 3, 1, 0, 2761.4353, -3765.0034, 274.9828, 0.71558, 48, 0, 13033, 0, 1, 46368), -- missing before
(170005, 16236, 533, 3, 1, 0, 2821.632, -3760.0647, 274.9828, 2.98451, 48, 0, 13033, 0, 1, 46368), -- missing before
(170006, 16236, 533, 3, 1, 0, 2894.476, -3757.664, 274.9828, 3.68264, 48, 0, 13033, 0, 1, 46368); -- missing before

-- Stoneskin Gargoyle (16168): the missing twelfth one, spells, and two sleeping pairs that wake at 30 yards
DELETE FROM `creature` WHERE `id` = 16168 AND `guid` IN (127770, 127771, 127772, 127773, 127774, 127775, 127776, 127777, 127778, 127779, 127780, 170003);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(127770, 16168, 533, 3, 1, 0, 2777.7163, -3497.5784, 274.1181, 1.5708, 3600, 0, 338858, 0, 1, 46368),
(127771, 16168, 533, 3, 1, 0, 2777.77, -3482.4263, 274.1186, 4.69494, 3600, 0, 338858, 0, 1, 46368),
(127772, 16168, 533, 3, 1, 0, 2864.62, -3468.97, 297.87, 3.73394, 3600, 0, 338858, 2, 1, 46368),
(127773, 16168, 533, 3, 1, 0, 2840.7292, -3499.9055, 297.9405, 1.25664, 3600, 0, 338858, 0, 1, 46368),
(127774, 16168, 533, 3, 1, 0, 2840.6284, -3479.599, 297.9501, 5.02655, 3600, 0, 338858, 0, 1, 46368),
(127775, 16168, 533, 3, 1, 0, 2854.79, -3489.83, 297.886, 6.28235, 3600, 0, 338858, 2, 1, 46368),
(127776, 16168, 533, 3, 1, 0, 2560.109, -3609.4114, 267.7509, 4.7174, 3600, 0, 338858, 2, 0, 0), -- circuit A, leads
(127777, 16168, 533, 3, 1, 0, 2729.2751, -3877.4197, 294.6737, 2.22615, 3600, 0, 338858, 2, 0, 0), -- circuit B, leads
(127778, 16168, 533, 3, 1, 0, 2732.0176, -3880.9874, 294.6737, 2.22615, 3600, 0, 338858, 0, 0, 0), -- circuit B, follows
(127779, 16168, 533, 3, 1, 0, 2560.0865, -3604.9115, 267.7509, 4.7174, 3600, 0, 338858, 0, 0, 0), -- circuit A, follows
(127780, 16168, 533, 3, 1, 0, 2715.06, -3857.3472, 294.6737, 3.02047, 3600, 0, 338858, 2, 0, 0), -- circuit C, leads
(170003, 16168, 533, 3, 1, 0, 2719.527, -3857.8909, 294.6737, 3.02047, 3600, 0, 338858, 0, 0, 0); -- circuit C, follows
UPDATE `creature_addon` SET `auras` = '18950' WHERE `guid` IN (127770, 127771, 127772, 127773, 127774, 127775);
UPDATE `creature_template_addon` SET `auras` = '18950' WHERE `entry` IN (16168, 29576);
DELETE FROM `creature_text` WHERE `CreatureID` = 16168;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(16168, 0, 0, '%s emits a strange noise.', 16, 0, 100, 0, 0, 0, 10755, 0, 'Stoneskin Gargoyle - Stoneskin');
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x08000000 WHERE `entry` IN (16168, 29576);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` IN (5, 6) AND `SourceEntry` = 16168 AND `SourceId` = 0;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16168 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16168, 0, 0, 0, 0, 0, 100, 0, 1400, 6500, 7100, 9000, 0, 0, 11, 29325, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - In Combat - Cast ''Acid Volley'''),
(16168, 0, 1, 2, 2, 0, 100, 0, 0, 33, 16000, 28000, 0, 0, 11, 28995, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - Between 0-33% Health - Cast ''Stoneskin'''),
(16168, 0, 2, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - Between 0-33% Health - Say Line 0');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (-127770, -127771, -127773, -127774) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-127770, 0, 1000, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 33554432, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Flags Not Selectable'),
(-127770, 0, 1001, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Flag Standstate Submerged'),
(-127770, 0, 1002, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 75, 29153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Add Aura ''Gargoyle Stoneform Visual'''),
(-127770, 0, 1003, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Event Phase 1'),
(-127770, 0, 1004, 0, 101, 1, 100, 0, 1, 30, 1600, 1600, 1600, 0, 49, 0, 0, 0, 0, 0, 0, 21, 30, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On 1 or More Players in Range - Start Attacking (Phase 1)'),
(-127770, 0, 1005, 1006, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Set Event Phase 0'),
(-127770, 0, 1006, 1007, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 19, 33554432, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove Flags Not Selectable'),
(-127770, 0, 1007, 1008, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove FlagStandstate Submerged'),
(-127770, 0, 1008, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 28, 29153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove Aura ''Gargoyle Stoneform Visual'''),
(-127771, 0, 1000, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 33554432, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Flags Not Selectable'),
(-127771, 0, 1001, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Flag Standstate Submerged'),
(-127771, 0, 1002, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 75, 29153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Add Aura ''Gargoyle Stoneform Visual'''),
(-127771, 0, 1003, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Event Phase 1'),
(-127771, 0, 1004, 0, 101, 1, 100, 0, 1, 30, 1600, 1600, 1600, 0, 49, 0, 0, 0, 0, 0, 0, 21, 30, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On 1 or More Players in Range - Start Attacking (Phase 1)'),
(-127771, 0, 1005, 1006, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Set Event Phase 0'),
(-127771, 0, 1006, 1007, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 19, 33554432, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove Flags Not Selectable'),
(-127771, 0, 1007, 1008, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove FlagStandstate Submerged'),
(-127771, 0, 1008, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 28, 29153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove Aura ''Gargoyle Stoneform Visual'''),
(-127773, 0, 1000, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 33554432, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Flags Not Selectable'),
(-127773, 0, 1001, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Flag Standstate Submerged'),
(-127773, 0, 1002, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 75, 29153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Add Aura ''Gargoyle Stoneform Visual'''),
(-127773, 0, 1003, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Event Phase 1'),
(-127773, 0, 1004, 0, 101, 1, 100, 0, 1, 30, 1600, 1600, 1600, 0, 49, 0, 0, 0, 0, 0, 0, 21, 30, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On 1 or More Players in Range - Start Attacking (Phase 1)'),
(-127773, 0, 1005, 1006, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Set Event Phase 0'),
(-127773, 0, 1006, 1007, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 19, 33554432, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove Flags Not Selectable'),
(-127773, 0, 1007, 1008, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove FlagStandstate Submerged'),
(-127773, 0, 1008, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 28, 29153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove Aura ''Gargoyle Stoneform Visual'''),
(-127774, 0, 1000, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 33554432, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Flags Not Selectable'),
(-127774, 0, 1001, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Flag Standstate Submerged'),
(-127774, 0, 1002, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 75, 29153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Add Aura ''Gargoyle Stoneform Visual'''),
(-127774, 0, 1003, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Reset - Set Event Phase 1'),
(-127774, 0, 1004, 0, 101, 1, 100, 0, 1, 30, 1600, 1600, 1600, 0, 49, 0, 0, 0, 0, 0, 0, 21, 30, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On 1 or More Players in Range - Start Attacking (Phase 1)'),
(-127774, 0, 1005, 1006, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Set Event Phase 0'),
(-127774, 0, 1006, 1007, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 19, 33554432, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove Flags Not Selectable'),
(-127774, 0, 1007, 1008, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 9, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove FlagStandstate Submerged'),
(-127774, 0, 1008, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 28, 29153, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stoneskin Gargoyle - On Aggro - Remove Aura ''Gargoyle Stoneform Visual''');

-- Infectious Ghoul (16244): three more in 25-man, spells
DELETE FROM `creature` WHERE `id` = 16244 AND `guid` IN (128042, 128043, 128044, 128045, 128046, 128047, 128048, 128049, 128050, 128051, 128052, 128053, 170000, 170001, 170002);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128042, 16244, 533, 3, 1, 0, 2866.2332, -3547.932, 297.9473, 0.41888, 3600, 0, 156396, 0, 1, 46368),
(128043, 16244, 533, 3, 1, 0, 2868.3582, -3555.3079, 297.9448, 1.22173, 3600, 0, 156396, 0, 1, 46368),
(128044, 16244, 533, 3, 1, 0, 2888.0078, -3486.664, 297.7037, 3.92699, 3600, 0, 156396, 0, 1, 46368),
(128045, 16244, 533, 3, 1, 0, 2894.2344, -3474.811, 297.718, 3.735, 3600, 0, 156396, 0, 1, 46368),
(128046, 16244, 533, 3, 1, 0, 2932.0374, -3521.4675, 297.4228, 2.58309, 3600, 0, 156396, 0, 1, 46368),
(128047, 16244, 533, 3, 1, 0, 2939.5598, -3513.2256, 297.7116, 1.06465, 3600, 0, 156396, 0, 1, 46368),
(128048, 16244, 533, 3, 1, 0, 2559.702, -3588.437, 267.8671, 1.60752, 3600, 0, 156396, 2, 0, 0), -- circuit A, leads
(128049, 16244, 533, 3, 1, 0, 2555.7047, -3588.5839, 267.8671, 1.60752, 3600, 0, 156396, 0, 0, 0), -- circuit A, follows
(128050, 16244, 533, 3, 1, 0, 2686.2827, -3856.8247, 294.6737, 2.69873, 3600, 0, 156396, 2, 0, 0), -- circuit B, leads
(128051, 16244, 533, 3, 1, 0, 2684.5686, -3860.4388, 294.6737, 2.69873, 3600, 0, 156396, 0, 0, 0), -- circuit B, follows
(128052, 16244, 533, 3, 1, 0, 2696.64, -3853.433, 294.6737, 6.05617, 3600, 0, 156396, 2, 0, 0), -- circuit C, leads
(128053, 16244, 533, 3, 1, 0, 2697.5403, -3849.5356, 294.6737, 6.05617, 3600, 0, 156396, 0, 0, 0), -- circuit C, follows
(170000, 16244, 533, 2, 1, 0, 2899.315, -3481.3257, 297.9493, 3.66519, 3600, 0, 156396, 0, 1, 46368), -- 25-man only
(170001, 16244, 533, 2, 1, 0, 2931.7554, -3513.6145, 297.8059, 2.25147, 3600, 0, 156396, 0, 1, 46368), -- 25-man only
(170002, 16244, 533, 2, 1, 0, 2875.7236, -3547.3198, 297.6977, 0.92502, 3600, 0, 156396, 0, 1, 46368); -- 25-man only
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16244 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16244, 0, 0, 0, 0, 0, 100, 0, 5000, 20000, 9300, 15000, 0, 0, 11, 29915, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Infectious Ghoul - In Combat - Cast ''Flesh Rot'''),
(16244, 0, 1, 0, 0, 0, 100, 0, 4700, 17000, 8900, 16000, 0, 0, 11, 54703, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Infectious Ghoul - In Combat - Cast ''Rend'''),
(16244, 0, 2, 3, 2, 0, 100, 1, 0, 50, 0, 0, 0, 0, 11, 54701, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Infectious Ghoul - Between 0-50% Health - Cast ''Frenzy'' (No Repeat)'),
(16244, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Infectious Ghoul - Between 0-50% Health - Say Line 0 (No Repeat)');

-- Plagued Ghoul (16447): follows the Infectious Ghouls
DELETE FROM `creature` WHERE `id` = 16447 AND `guid` IN (127783, 127784, 127785, 127786, 127787, 127788);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(127783, 16447, 533, 3, 1, 0, 2557.8318, -3592.0081, 267.8671, 1.60752, 3600, 0, 43968, 0, 0, 0), -- circuit A, follows
(127784, 16447, 533, 3, 1, 0, 2561.8291, -3591.8612, 267.8671, 1.60752, 3600, 0, 43968, 0, 0, 0), -- circuit A, follows
(127785, 16447, 533, 3, 1, 0, 2688.588, -3860.1316, 294.6737, 2.69873, 3600, 0, 43968, 0, 0, 0), -- circuit B, follows
(127786, 16447, 533, 3, 1, 0, 2690.3021, -3856.5175, 294.6737, 2.69873, 3600, 0, 43968, 0, 0, 0), -- circuit B, follows
(127787, 16447, 533, 3, 1, 0, 2693.6799, -3850.6966, 294.6737, 6.05617, 3600, 0, 43968, 0, 0, 0), -- circuit C, follows
(127788, 16447, 533, 3, 1, 0, 2692.7797, -3854.5939, 294.6737, 6.05617, 3600, 0, 43968, 0, 0, 0); -- circuit C, follows
UPDATE `creature_template_addon` SET `auras` = '19818' WHERE `entry` = 30097;

-- Corridor patrols: three circuits, each with a ghoul group (walks) and a gargoyle pair (runs)
DELETE FROM `creature_addon` WHERE `guid` IN (128048, 127776, 128050, 127777, 128052, 127780);
INSERT INTO `creature_addon` (`guid`, `path_id`, `bytes2`, `visibilityDistanceType`, `auras`) VALUES
(128048, 1280480, 1, 3, ''),
(127776, 1277760, 1, 3, '18950'),
(128050, 1280500, 1, 3, ''),
(127777, 1277770, 1, 3, '18950'),
(128052, 1280520, 1, 3, ''),
(127780, 1277800, 1, 3, '18950');
DELETE FROM `waypoint_data` WHERE `id` IN (1280480, 1277760, 1280500, 1277770, 1280520, 1277800);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`) VALUES
(1280480, 1, 2559.702, -3588.437, 267.867, NULL, 0, 0),
(1280480, 2, 2558.996, -3569.22, 267.751, NULL, 0, 0),
(1280480, 3, 2562.007, -3559.241, 267.751, NULL, 0, 0),
(1280480, 4, 2570.811, -3555.155, 267.751, NULL, 0, 0),
(1280480, 5, 2578.907, -3549.211, 267.751, NULL, 0, 0),
(1280480, 6, 2585.903, -3533.638, 267.751, NULL, 0, 0),
(1280480, 7, 2583.508, -3518.898, 267.751, NULL, 0, 0),
(1280480, 8, 2574.302, -3506.127, 267.751, NULL, 0, 0),
(1280480, 9, 2559.913, -3500.1, 267.751, NULL, 0, 0),
(1280480, 10, 2542.036, -3503.588, 267.751, NULL, 0, 0),
(1280480, 11, 2530.289, -3516.012, 267.751, NULL, 0, 0),
(1280480, 12, 2527.152, -3535.26, 267.751, NULL, 0, 0),
(1280480, 13, 2534.721, -3550.911, 267.751, NULL, 0, 0),
(1280480, 14, 2551.195, -3558.92, 267.751, NULL, 0, 0),
(1280480, 15, 2554.385, -3569.164, 267.751, NULL, 0, 0),
(1280480, 16, 2553.911, -3588.509, 267.837, NULL, 0, 0),
(1280480, 17, 2553.614, -3610.253, 267.751, NULL, 0, 0),
(1280480, 18, 2553.416, -3626.182, 270.206, NULL, 0, 0),
(1280480, 19, 2553.316, -3636.412, 275.596, NULL, 0, 0),
(1280480, 20, 2552.839, -3645.161, 280.207, NULL, 0, 0),
(1280480, 21, 2552.711, -3656, 285.916, NULL, 0, 0),
(1280480, 22, 2552.341, -3668.95, 291.505, NULL, 0, 0),
(1280480, 23, 2552.174, -3681.4, 294.751, NULL, 0, 0),
(1280480, 24, 2551.691, -3694.826, 294.751, NULL, 0, 0),
(1280480, 25, 2543.766, -3709.065, 294.751, NULL, 0, 0),
(1280480, 26, 2534.186, -3719.224, 294.751, NULL, 0, 0),
(1280480, 27, 2527.418, -3732.992, 294.751, NULL, 0, 0),
(1280480, 28, 2530.403, -3752.894, 294.829, NULL, 0, 0),
(1280480, 29, 2539.598, -3763.783, 294.829, NULL, 0, 0),
(1280480, 30, 2555.458, -3769.322, 294.829, NULL, 0, 0),
(1280480, 31, 2567.251, -3767.115, 294.829, NULL, 0, 0),
(1280480, 32, 2580.134, -3758.215, 294.829, NULL, 0, 0),
(1280480, 33, 2585.691, -3743.661, 294.829, NULL, 0, 0),
(1280480, 34, 2582.421, -3725.249, 294.751, NULL, 0, 0),
(1280480, 35, 2568.527, -3710.872, 294.751, NULL, 0, 0),
(1280480, 36, 2558.613, -3694.334, 294.751, NULL, 0, 0),
(1280480, 37, 2558.794, -3682.137, 294.751, NULL, 0, 0),
(1280480, 38, 2559.705, -3669.885, 291.944, NULL, 0, 0),
(1280480, 39, 2560.026, -3656.62, 286.241, NULL, 0, 0),
(1280480, 40, 2560.201, -3645.999, 280.647, NULL, 0, 0),
(1280480, 41, 2559.959, -3637.536, 276.189, NULL, 0, 0),
(1280480, 42, 2559.675, -3626.722, 270.493, NULL, 0, 0),
(1280480, 43, 2559.473, -3610.669, 267.751, NULL, 0, 0),
(1277760, 1, 2560.109, -3609.411, 267.751, NULL, 0, 1),
(1277760, 2, 2560.235, -3634.635, 274.661, NULL, 0, 1),
(1277760, 3, 2559.706, -3657.348, 286.624, NULL, 0, 1),
(1277760, 4, 2559.881, -3678.411, 294.751, NULL, 0, 1),
(1277760, 5, 2560.337, -3688.529, 294.751, NULL, 0, 1),
(1277760, 6, 2563.976, -3701.365, 294.751, NULL, 0, 1),
(1277760, 7, 2575.278, -3715.903, 294.751, NULL, 0, 1),
(1277760, 8, 2585.981, -3736.551, 294.829, NULL, 0, 1),
(1277760, 9, 2584.489, -3749.961, 294.829, NULL, 0, 1),
(1277760, 10, 2576.084, -3762.127, 294.829, NULL, 0, 1),
(1277760, 11, 2560.441, -3769.435, 294.829, NULL, 0, 1),
(1277760, 12, 2546.362, -3767.478, 294.829, NULL, 0, 1),
(1277760, 13, 2530.286, -3754.439, 294.829, NULL, 0, 1),
(1277760, 14, 2526.248, -3739.621, 294.829, NULL, 0, 1),
(1277760, 15, 2533.173, -3720.421, 294.751, NULL, 0, 1),
(1277760, 16, 2548.499, -3701.771, 294.751, NULL, 0, 1),
(1277760, 17, 2554.529, -3688.647, 294.751, NULL, 0, 1),
(1277760, 18, 2554.347, -3678.636, 294.751, NULL, 0, 1),
(1277760, 19, 2554.352, -3657.488, 286.699, NULL, 0, 1),
(1277760, 20, 2553.874, -3635.089, 274.9, NULL, 0, 1),
(1277760, 21, 2553, -3608.86, 267.751, NULL, 0, 1),
(1277760, 22, 2552.552, -3592.119, 267.774, NULL, 0, 1),
(1277760, 23, 2548.935, -3563.445, 267.751, NULL, 0, 1),
(1277760, 24, 2537.753, -3553.466, 267.751, NULL, 0, 1),
(1277760, 25, 2527.942, -3537.473, 267.751, NULL, 0, 1),
(1277760, 26, 2529.896, -3516.394, 267.751, NULL, 0, 1),
(1277760, 27, 2545.195, -3501.905, 267.751, NULL, 0, 1),
(1277760, 28, 2564.896, -3501.857, 267.751, NULL, 0, 1),
(1277760, 29, 2579.934, -3511.865, 267.751, NULL, 0, 1),
(1277760, 30, 2585.43, -3534.511, 267.751, NULL, 0, 1),
(1277760, 31, 2577.467, -3551.898, 267.751, NULL, 0, 1),
(1277760, 32, 2562.076, -3563.663, 267.751, NULL, 0, 1),
(1277760, 33, 2560.581, -3592.238, 267.83, NULL, 0, 1),
(1280500, 1, 2686.283, -3856.825, 294.674, NULL, 0, 0),
(1280500, 2, 2669.165, -3848.706, 294.674, NULL, 0, 0),
(1280500, 3, 2651.843, -3830.888, 294.829, NULL, 0, 0),
(1280500, 4, 2632.785, -3811.698, 294.829, NULL, 0, 0),
(1280500, 5, 2615.059, -3793.902, 294.829, NULL, 0, 0),
(1280500, 6, 2600.426, -3778.983, 294.829, NULL, 0, 0),
(1280500, 7, 2590.439, -3768.572, 294.829, NULL, 0, 0),
(1280500, 8, 2584.402, -3749.279, 294.829, NULL, 0, 0),
(1280500, 9, 2584.553, -3730.064, 294.751, NULL, 0, 0),
(1280500, 10, 2569.253, -3712.678, 294.751, NULL, 0, 0),
(1280500, 11, 2547.53, -3711.228, 294.751, NULL, 0, 0),
(1280500, 12, 2532.043, -3722.146, 294.751, NULL, 0, 0),
(1280500, 13, 2525.849, -3738.865, 294.829, NULL, 0, 0),
(1280500, 14, 2533.092, -3758.112, 294.829, NULL, 0, 0),
(1280500, 15, 2547.538, -3768.187, 294.829, NULL, 0, 0),
(1280500, 16, 2563.272, -3768.498, 294.829, NULL, 0, 0),
(1280500, 17, 2585.023, -3772.955, 294.829, NULL, 0, 0),
(1280500, 18, 2596.231, -3783.573, 294.829, NULL, 0, 0),
(1280500, 19, 2611.21, -3797.911, 294.829, NULL, 0, 0),
(1280500, 20, 2629.379, -3816.045, 294.829, NULL, 0, 0),
(1280500, 21, 2648.238, -3834.847, 294.829, NULL, 0, 0),
(1280500, 22, 2665.862, -3852.525, 294.829, NULL, 0, 0),
(1280500, 23, 2673.364, -3869.95, 294.674, NULL, 0, 0),
(1280500, 24, 2670.265, -3887.381, 294.674, NULL, 0, 0),
(1280500, 25, 2678.069, -3904.602, 294.674, NULL, 0, 0),
(1280500, 26, 2699.431, -3913.473, 294.674, NULL, 0, 0),
(1280500, 27, 2720.574, -3905.243, 294.674, NULL, 0, 0),
(1280500, 28, 2730.674, -3882.514, 294.674, NULL, 0, 0),
(1280500, 29, 2721.007, -3861.216, 294.674, NULL, 0, 0),
(1280500, 30, 2703.385, -3853.106, 294.674, NULL, 0, 0),
(1277770, 1, 2729.275, -3877.42, 294.674, NULL, 0, 1),
(1277770, 2, 2712.702, -3855.859, 294.674, NULL, 0, 1),
(1277770, 3, 2689.786, -3854.743, 294.674, NULL, 0, 1),
(1277770, 4, 2676.461, -3850.868, 294.674, NULL, 0, 1),
(1277770, 5, 2654.056, -3832.472, 294.829, NULL, 0, 1),
(1277770, 6, 2621.433, -3802.295, 294.829, NULL, 0, 1),
(1277770, 7, 2594.415, -3776.271, 294.829, NULL, 0, 1),
(1277770, 8, 2587.46, -3760.633, 294.829, NULL, 0, 1),
(1277770, 9, 2586.071, -3735.536, 294.829, NULL, 0, 1),
(1277770, 10, 2575.816, -3716.412, 294.751, NULL, 0, 1),
(1277770, 11, 2554.749, -3709.919, 294.751, NULL, 0, 1),
(1277770, 12, 2534.636, -3717.836, 294.751, NULL, 0, 1),
(1277770, 13, 2527.47, -3732.339, 294.751, NULL, 0, 1),
(1277770, 14, 2527.965, -3748.675, 294.829, NULL, 0, 1),
(1277770, 15, 2535.142, -3761.521, 294.829, NULL, 0, 1),
(1277770, 16, 2553.609, -3769.727, 294.829, NULL, 0, 1),
(1277770, 17, 2575.762, -3772.103, 294.829, NULL, 0, 1),
(1277770, 18, 2591.934, -3778.713, 294.829, NULL, 0, 1),
(1277770, 19, 2618.256, -3805.398, 294.829, NULL, 0, 1),
(1277770, 20, 2650.024, -3838.136, 294.829, NULL, 0, 1),
(1277770, 21, 2667.26, -3860.208, 294.674, NULL, 0, 1),
(1277770, 22, 2669.955, -3886.891, 294.674, NULL, 0, 1),
(1277770, 23, 2685.791, -3909.052, 294.674, NULL, 0, 1),
(1277770, 24, 2706.328, -3912.169, 294.674, NULL, 0, 1),
(1277770, 25, 2724.425, -3900.598, 294.674, NULL, 0, 1),
(1280520, 1, 2696.64, -3853.433, 294.674, NULL, 0, 0),
(1280520, 2, 2716.939, -3858.122, 294.674, NULL, 0, 0),
(1280520, 3, 2726.489, -3869.544, 294.674, NULL, 0, 0),
(1280520, 4, 2738.079, -3877.548, 294.674, NULL, 0, 0),
(1280520, 5, 2761.809, -3880.2, 294.674, NULL, 0, 0),
(1280520, 6, 2782.365, -3879.83, 286.492, NULL, 0, 0),
(1280520, 7, 2799.424, -3868.711, 277.549, NULL, 0, 0),
(1280520, 8, 2828.33, -3870.73, 267.674, NULL, 0, 0),
(1280520, 9, 2828.178, -3883.66, 267.674, NULL, 0, 0),
(1280520, 10, 2828.221, -3897.792, 267.674, NULL, 0, 0),
(1280520, 11, 2798.611, -3899.789, 277.901, NULL, 0, 0),
(1280520, 12, 2782.085, -3885.972, 286.628, NULL, 0, 0),
(1280520, 13, 2762.047, -3886.102, 294.674, NULL, 0, 0),
(1280520, 14, 2737.973, -3891.948, 294.674, NULL, 0, 0),
(1280520, 15, 2721.817, -3904.445, 294.674, NULL, 0, 0),
(1280520, 16, 2705.827, -3912.134, 294.674, NULL, 0, 0),
(1280520, 17, 2685.748, -3909.207, 294.674, NULL, 0, 0),
(1280520, 18, 2670.519, -3889.084, 294.674, NULL, 0, 0),
(1280520, 19, 2672.765, -3871.527, 294.674, NULL, 0, 0),
(1280520, 20, 2682.789, -3858.108, 294.674, NULL, 0, 0),
(1277800, 1, 2715.06, -3857.347, 294.674, NULL, 0, 1),
(1277800, 2, 2690.925, -3854.409, 294.674, NULL, 0, 1),
(1277800, 3, 2675.014, -3865.684, 294.674, NULL, 0, 1),
(1277800, 4, 2671.021, -3890.148, 294.674, NULL, 0, 1),
(1277800, 5, 2683.307, -3908.085, 294.674, NULL, 0, 1),
(1277800, 6, 2703.977, -3912.517, 294.674, NULL, 0, 1),
(1277800, 7, 2723.939, -3900.437, 294.674, NULL, 0, 1),
(1277800, 8, 2734.264, -3890.905, 294.674, NULL, 0, 1),
(1277800, 9, 2760.546, -3885.887, 294.674, NULL, 0, 1),
(1277800, 10, 2782.712, -3885.93, 286.295, NULL, 0, 1),
(1277800, 11, 2811.486, -3885.893, 271.102, NULL, 0, 1),
(1277800, 12, 2847.447, -3882.003, 267.674, NULL, 0, 1),
(1277800, 13, 2811.049, -3878.753, 271.335, NULL, 0, 1),
(1277800, 14, 2782.662, -3879.237, 286.335, NULL, 0, 1),
(1277800, 15, 2760.458, -3878.644, 294.674, NULL, 0, 1),
(1277800, 16, 2732.663, -3867.94, 294.674, NULL, 0, 1);

-- Vigilant Shade (30085, GUID 128063, 128064): two patrols in the outer ring instead of random movement
-- Each walks one half of the ring, the halves are mirrored. The points are sniffed, but not all in this wing: the four
-- rings have the same layout, so points seen in one wing are turned onto the others and centered on the ramps here.
-- 128064 turns around at the foot of the ramp: the room behind it lies right under the bridge the raid walks on.
UPDATE `creature` SET `position_x` = 2561.18, `position_y` = -3661.405, `position_z` = 287.6, `orientation` = 4.6614, `wander_distance` = 0, `MovementType` = 2 WHERE `guid` = 128063 AND `id` = 30085;
UPDATE `creature` SET `position_x` = 2630.364, `position_y` = -3819.563, `position_z` = 294.7, `orientation` = 5.4719, `wander_distance` = 0, `MovementType` = 2 WHERE `guid` = 128064 AND `id` = 30085;
DELETE FROM `creature_addon` WHERE `guid` IN (128063, 128064);
INSERT INTO `creature_addon` (`guid`, `path_id`, `bytes2`, `visibilityDistanceType`, `auras`) VALUES
(128063, 1280630, 1, 3, '18950'),
(128064, 1280640, 1, 3, '18950');
DELETE FROM `waypoint_data` WHERE `id` IN (1280630, 1280640);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `move_type`) VALUES
(1280630, 1, 2559.802, -3688.398, 294.7, NULL, 0, 0),
(1280630, 2, 2564.363, -3703.487, 294.7, NULL, 0, 0),
(1280630, 3, 2574.003, -3715.467, 294.7, NULL, 0, 0),
(1280630, 4, 2584.403, -3730.657, 294.7, NULL, 0, 0),
(1280630, 5, 2593.112, -3757.488, 294.7, NULL, 0, 0),
(1280630, 6, 2603.212, -3779.188, 294.7, NULL, 0, 0),
(1280630, 7, 2620.185, -3795.414, 294.7, NULL, 0, 0),
(1280630, 8, 2619.975, -3809.174, 294.7, NULL, 0, 0),
(1280630, 9, 2593.833, -3784.352, 294.7, NULL, 0, 0),
(1280630, 10, 2573.657, -3773.98, 294.7, NULL, 0, 0),
(1280630, 11, 2554.49, -3769.5, 294.7, NULL, 0, 0),
(1280630, 12, 2533.168, -3757.972, 294.7, NULL, 0, 0),
(1280630, 13, 2526.831, -3742.917, 294.7, NULL, 0, 0),
(1280630, 14, 2525.975, -3737.849, 294.7, NULL, 0, 0),
(1280630, 15, 2531.993, -3722.543, 294.7, NULL, 0, 0),
(1280630, 16, 2548.34, -3703.825, 294.7, NULL, 0, 0),
(1280630, 17, 2551.9, -3682.365, 294.7, NULL, 0, 0),
(1280630, 18, 2551.9, -3661.595, 287.694, NULL, 0, 0),
(1280630, 19, 2551.9, -3575.425, 267.76, NULL, 0, 0),
(1280630, 20, 2541.2, -3557.625, 267.76, NULL, 0, 0),
(1280630, 21, 2539.262, -3505.697, 267.76, NULL, 0, 0),
(1280630, 22, 2563.343, -3501.818, 267.76, NULL, 0, 0),
(1280630, 23, 2580.483, -3513.272, 267.76, NULL, 0, 0),
(1280630, 24, 2586.858, -3528.982, 267.76, NULL, 0, 0),
(1280630, 25, 2583.052, -3543.285, 267.76, NULL, 0, 0),
(1280630, 26, 2575.851, -3552.52, 267.76, NULL, 0, 0),
(1280630, 27, 2562.08, -3576.335, 267.76, NULL, 0, 0),
(1280630, 28, 2561.72, -3595.255, 267.76, NULL, 0, 0),
(1280630, 29, 2561.4, -3623.275, 268.577, NULL, 0, 0),
(1280630, 30, 2561.18, -3661.405, 287.6, NULL, 0, 0),
(1280640, 1, 2655.185, -3845.704, 294.7, NULL, 0, 0),
(1280640, 2, 2665.557, -3865.88, 294.7, NULL, 0, 0),
(1280640, 3, 2670.038, -3885.048, 294.7, NULL, 0, 0),
(1280640, 4, 2681.566, -3906.37, 294.7, NULL, 0, 0),
(1280640, 5, 2696.621, -3912.707, 294.7, NULL, 0, 0),
(1280640, 6, 2701.689, -3913.562, 294.7, NULL, 0, 0),
(1280640, 7, 2716.994, -3907.544, 294.7, NULL, 0, 0),
(1280640, 8, 2735.713, -3891.197, 294.7, NULL, 0, 0),
(1280640, 9, 2757.173, -3887.637, 294.7, NULL, 0, 0),
(1280640, 10, 2777.943, -3887.637, 287.694, NULL, 0, 0),
(1280640, 11, 2844.282, -3887.637, 267.76, NULL, 0, 0),
(1280640, 12, 2844.282, -3877.818, 267.76, NULL, 0, 0),
(1280640, 13, 2816.262, -3878.137, 268.577, NULL, 0, 0),
(1280640, 14, 2778.133, -3878.358, 287.6, NULL, 0, 0),
(1280640, 15, 2751.14, -3879.735, 294.7, NULL, 0, 0),
(1280640, 16, 2736.05, -3875.175, 294.7, NULL, 0, 0),
(1280640, 17, 2724.07, -3865.535, 294.7, NULL, 0, 0),
(1280640, 18, 2708.88, -3855.135, 294.7, NULL, 0, 0),
(1280640, 19, 2682.05, -3846.425, 294.7, NULL, 0, 0),
(1280640, 20, 2660.35, -3836.325, 294.7, NULL, 0, 0),
(1280640, 21, 2644.123, -3819.352, 294.7, NULL, 0, 0),
(1280640, 22, 2630.364, -3819.563, 294.7, NULL, 0, 0);
-- In-between points with a fixed height: the server's own path drops to the floor below in some places
DELETE FROM `waypoint_data_addon` WHERE `PathID` IN (1280630, 1280640);
INSERT INTO `waypoint_data_addon` (`PathID`, `PointID`, `SplinePointIndex`, `PositionX`, `PositionY`, `PositionZ`) VALUES
(1280630, 1, 0, 2560.454, -3675.637, 294.7),
(1280630, 2, 0, 2563.784, -3701.573, 294.7),
(1280630, 3, 0, 2572.749, -3713.909, 294.7),
(1280630, 4, 0, 2583.273, -3729.007, 294.7),
(1280630, 5, 0, 2592.495, -3755.585, 294.7),
(1280630, 6, 0, 2602.369, -3777.374, 294.7),
(1280630, 7, 0, 2618.739, -3794.032, 294.7),
(1280630, 8, 0, 2620.005, -3807.174, 294.7),
(1280630, 9, 0, 2595.284, -3785.73, 294.7),
(1280630, 10, 0, 2575.436, -3774.895, 294.7),
(1280630, 11, 0, 2556.437, -3769.955, 294.7),
(1280630, 12, 0, 2534.927, -3758.923, 294.7),
(1280630, 13, 0, 2527.606, -3744.76, 294.7),
(1280630, 14, 0, 2526.308, -3739.821, 294.7),
(1280630, 15, 0, 2531.261, -3724.404, 294.7),
(1280630, 16, 0, 2547.024, -3705.331, 294.7),
(1280630, 17, 0, 2551.573, -3684.338, 294.7),
(1280630, 18, 0, 2551.9, -3675.637, 294.7),
(1280630, 19, 0, 2551.9, -3621.637, 267.76),
(1280630, 20, 0, 2542.23, -3559.339, 267.76),
(1280630, 21, 0, 2539.337, -3507.696, 267.76),
(1280630, 22, 0, 2561.368, -3502.136, 267.76),
(1280630, 23, 0, 2578.821, -3512.161, 267.76),
(1280630, 24, 0, 2586.106, -3527.129, 267.76),
(1280630, 25, 0, 2583.566, -3541.352, 267.76),
(1280630, 26, 0, 2577.081, -3550.943, 267.76),
(1280630, 27, 0, 2563.081, -3574.604, 267.76),
(1280630, 28, 0, 2561.758, -3593.255, 267.76),
(1280630, 29, 0, 2561.419, -3621.637, 267.76),
(1280630, 30, 0, 2561.19, -3659.615, 286.707),
(1280640, 1, 0, 2653.808, -3844.254, 294.7),
(1280640, 2, 0, 2664.643, -3864.101, 294.7),
(1280640, 3, 0, 2669.583, -3883.1, 294.7),
(1280640, 4, 0, 2680.615, -3904.611, 294.7),
(1280640, 5, 0, 2694.777, -3911.931, 294.7),
(1280640, 6, 0, 2699.716, -3913.229, 294.7),
(1280640, 7, 0, 2715.133, -3908.276, 294.7),
(1280640, 8, 0, 2734.206, -3892.513, 294.7),
(1280640, 9, 0, 2755.199, -3887.965, 294.7),
(1280640, 10, 0, 2763.9, -3887.637, 294.7),
(1280640, 11, 0, 2817.9, -3887.637, 267.76),
(1280640, 12, 0, 2844.282, -3879.818, 267.76),
(1280640, 13, 0, 2817.9, -3878.119, 267.76),
(1280640, 14, 0, 2779.922, -3878.347, 286.707),
(1280640, 15, 0, 2763.9, -3879.084, 294.7),
(1280640, 16, 0, 2737.964, -3875.754, 294.7),
(1280640, 17, 0, 2725.628, -3866.789, 294.7),
(1280640, 18, 0, 2710.53, -3856.265, 294.7),
(1280640, 19, 0, 2683.952, -3847.043, 294.7),
(1280640, 20, 0, 2662.163, -3837.169, 294.7),
(1280640, 21, 0, 2645.505, -3820.798, 294.7),
(1280640, 22, 0, 2632.364, -3819.532, 294.7);
-- Vigilant Shade (30085), all four wings: seen from 10 yards, volleys in sniffed intervals, 25-man version by raid size
UPDATE `creature_template_addon` SET `bytes2` = 1, `auras` = '18950' WHERE `entry` IN (30085, 30087);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 30085 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(30085, 0, 0, 0, 1, 0, 100, 512, 1000, 1000, 5000, 5000, 0, 0, 75, 55848, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vigilant Shade - Out of Combat - Add Aura ''Invisibility'''),
(30085, 0, 1, 0, 101, 0, 100, 512, 1, 10, 1000, 1000, 1000, 0, 28, 55848, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vigilant Shade - On 1 or More Players in Range - Remove Aura ''Invisibility'''),
(30085, 0, 2, 0, 0, 0, 100, 0, 1600, 9700, 6500, 11500, 0, 0, 11, 55850, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vigilant Shade - In Combat - Cast ''Shadow Bolt Volley''');
DELETE FROM `spelldifficulty_dbc` WHERE `ID` = 55850;
INSERT INTO `spelldifficulty_dbc` (`ID`, `DifficultySpellID_1`, `DifficultySpellID_2`, `DifficultySpellID_3`, `DifficultySpellID_4`) VALUES
(55850, 55850, 55851, 0, 0);

-- Plague Slime (16243): starts Black, then changes to Blue, Red and Green in a fight
UPDATE `creature_template_addon` SET `auras` = '7743 28987' WHERE `entry` IN (16243, 29575);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16243 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16243, 0, 0, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - On Aggro - Set Event Phase 1'),
(16243, 0, 1, 2, 0, 1, 100, 1, 12800, 32500, 0, 0, 0, 0, 28, 7743, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Remove Aura ''Immunity: Shadow'' (Phase 1) (No Repeat)'),
(16243, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 7940, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Cast ''Immunity: Frost'''),
(16243, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Set Event Phase 2'),
(16243, 0, 4, 5, 0, 2, 100, 1, 1600, 1600, 0, 0, 0, 0, 28, 28987, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Remove Aura ''Plague Slime (Black)'' (Phase 2) (No Repeat)'),
(16243, 0, 5, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 28988, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Cast ''Plague Slime (Blue)'''),
(16243, 0, 6, 7, 0, 2, 100, 1, 7500, 30800, 0, 0, 0, 0, 28, 7940, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Remove Aura ''Immunity: Frost'' (Phase 2) (No Repeat)'),
(16243, 0, 7, 8, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 7942, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Cast ''Immunity: Fire'''),
(16243, 0, 8, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Set Event Phase 3'),
(16243, 0, 9, 10, 0, 4, 100, 1, 1600, 1600, 0, 0, 0, 0, 28, 28988, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Remove Aura ''Plague Slime (Blue)'' (Phase 3) (No Repeat)'),
(16243, 0, 10, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 28990, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Cast ''Plague Slime (Red)'''),
(16243, 0, 11, 12, 0, 4, 100, 1, 14600, 17800, 0, 0, 0, 0, 28, 7942, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Remove Aura ''Immunity: Fire'' (Phase 3) (No Repeat)'),
(16243, 0, 12, 13, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 7941, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Cast ''Immunity: Nature'''),
(16243, 0, 13, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Set Event Phase 4'),
(16243, 0, 14, 15, 0, 8, 100, 1, 1600, 1600, 0, 0, 0, 0, 28, 28990, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Remove Aura ''Plague Slime (Red)'' (Phase 4) (No Repeat)'),
(16243, 0, 15, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 28989, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Slime - In Combat - Cast ''Plague Slime (Green)''');

-- Plague Beast (16034): nine roam the corridors, spells
UPDATE `creature` SET `wander_distance` = 30, `MovementType` = 1, `CreateObject` = 1, `VerifiedBuild` = 46368 WHERE `id` = 16034 AND `guid` IN (128171, 128172, 128173, 128174, 128175, 128176, 128180, 128181, 128182);
UPDATE `creature_template_addon` SET `auras` = '30110' WHERE `entry` IN (16034, 29609);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16034 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16034, 0, 0, 0, 0, 0, 100, 0, 3200, 9300, 10600, 12000, 0, 0, 11, 54780, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Plague Beast - In Combat - Cast ''Plague Splash''');

-- Frenzied Bat (16036): dives once at the pull
DELETE FROM `creature` WHERE `id` = 16036 AND `guid` IN (128186, 128187, 128188, 128189, 128190, 128191, 128192, 128193, 128194, 128195, 128196, 128197, 128198, 128199, 128200, 128201, 128202, 128203, 128204, 128205, 128206, 128207, 128208, 128209, 128210, 128211, 128212, 128213, 128214, 128215, 128216, 128217, 128218, 128219);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128186, 16036, 533, 3, 1, 0, 2851.0754, -3693.5344, 281.4451, 4.01426, 3600, 3, 18900, 1, 1, 46368),
(128187, 16036, 533, 3, 1, 0, 2852.4482, -3718.9902, 286.6029, 2.80998, 3600, 3, 18900, 1, 1, 46368),
(128188, 16036, 533, 3, 1, 0, 2861.834, -3583.787, 262.4592, 1.18682, 3600, 3, 18900, 1, 1, 46368),
(128189, 16036, 533, 3, 1, 0, 2847.9238, -3600, 261.9401, 3.51231, 3600, 3, 18900, 1, 1, 46368),
(128190, 16036, 533, 3, 1, 0, 2838.0757, -3585.054, 256.5456, 1.6057, 3600, 3, 18900, 1, 1, 46368),
(128191, 16036, 533, 3, 1, 0, 2887.2139, -3633.7427, 273.9329, 0.75049, 3600, 3, 18900, 1, 1, 46368),
(128192, 16036, 533, 3, 1, 0, 2893.3875, -3653.6987, 277.1493, 1.94322, 3600, 3, 18900, 1, 1, 46368),
(128193, 16036, 533, 3, 1, 0, 2899.6104, -3693.0786, 285.5591, 4.1049, 3600, 3, 18900, 1, 1, 46368),
(128194, 16036, 533, 3, 1, 0, 2914.51, -3690.7651, 286.4256, 2.77507, 3600, 3, 18900, 1, 1, 46368),
(128195, 16036, 533, 3, 1, 0, 2895.1562, -3707.2559, 286.1587, 2.32811, 3600, 3, 18900, 1, 1, 46368),
(128196, 16036, 533, 3, 1, 0, 2696.7646, -3600, 261.4145, 5.35413, 3600, 3, 18900, 1, 1, 46368),
(128197, 16036, 533, 3, 1, 0, 2719.043, -3576.173, 260.1578, 3.61875, 3600, 3, 18900, 1, 1, 46368),
(128198, 16036, 533, 3, 1, 0, 2698.6477, -3584.6018, 260.9356, 2.62, 3600, 3, 18900, 1, 1, 46368),
(128199, 16036, 533, 3, 1, 0, 2705.6555, -3572.007, 261.4085, 0.22282, 3600, 3, 18900, 1, 1, 46368),
(128200, 16036, 533, 3, 1, 0, 2833.7715, -3555.3613, 253.259, 1.71028, 3600, 3, 18900, 1, 1, 46368),
(128201, 16036, 533, 3, 1, 0, 2814.1282, -3572.9958, 253.4791, 5.99961, 3600, 3, 18900, 1, 1, 46368),
(128202, 16036, 533, 3, 1, 0, 2815.541, -3585.0723, 255.2611, 5.30591, 3600, 3, 18900, 1, 1, 46368),
(128203, 16036, 533, 3, 1, 0, 2678.3008, -3598.1543, 261.5663, 2.80998, 3600, 3, 18900, 1, 1, 46368),
(128204, 16036, 533, 3, 1, 0, 2659.8633, -3604.0762, 262.4326, 0.99783, 3600, 3, 18900, 1, 1, 46368),
(128205, 16036, 533, 3, 1, 0, 2690.6943, -3608.6992, 262.2405, 4.81711, 3600, 3, 18900, 1, 1, 46368),
(128206, 16036, 533, 3, 1, 0, 2672.3777, -3626.0322, 266.3553, 6.11305, 3600, 3, 18900, 1, 1, 46368),
(128207, 16036, 533, 3, 1, 0, 2766.364, -3610.8293, 255.7227, 3.17478, 3600, 3, 18900, 1, 1, 46368),
(128208, 16036, 533, 3, 1, 0, 2721.0479, -3615.26, 260.1971, 4.24115, 3600, 3, 18900, 1, 1, 46368),
(128209, 16036, 533, 3, 1, 0, 2750.4626, -3613.719, 256.7622, 3.26377, 3600, 3, 18900, 1, 1, 46368),
(128210, 16036, 533, 3, 1, 0, 2827.4336, -3625.0996, 260.8658, 4.19724, 3600, 3, 18900, 1, 1, 46368),
(128211, 16036, 533, 3, 1, 0, 2799.823, -3622.7148, 256.2072, 5.08971, 3600, 3, 18900, 1, 1, 46368),
(128212, 16036, 533, 3, 1, 0, 2800.001, -3609.7246, 256.1803, 1.0821, 3600, 3, 18900, 1, 1, 46368),
(128213, 16036, 533, 3, 1, 0, 2765.9004, -3539.5664, 253.543, 5.0091, 3600, 3, 18900, 1, 1, 46368),
(128214, 16036, 533, 3, 1, 0, 2747.606, -3572.3591, 255.6685, 0.05298, 3600, 3, 18900, 1, 1, 46368),
(128215, 16036, 533, 3, 1, 0, 2910.1643, -3581.5178, 274.1714, 2.82743, 3600, 3, 18900, 1, 1, 46368),
(128216, 16036, 533, 3, 1, 0, 2908.1338, -3596.334, 275.1531, 0.20944, 3600, 3, 18900, 1, 1, 46368),
(128217, 16036, 533, 3, 1, 0, 2895.2246, -3581.6636, 272.6947, 0.27946, 3600, 3, 18900, 1, 1, 46368),
(128218, 16036, 533, 3, 1, 0, 2868.288, -3643.6985, 272.5541, 6.0912, 3600, 3, 18900, 1, 1, 46368),
(128219, 16036, 533, 3, 1, 0, 2846.3682, -3629.3247, 264.0462, 0.66322, 3600, 3, 18900, 1, 1, 46368);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16036 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16036, 0, 0, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 54781, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Frenzied Bat - On Aggro - Cast ''Frenzied Dive''');

-- Plagued Bat (16037)
DELETE FROM `creature` WHERE `id` = 16037 AND `guid` IN (128220, 128221, 128222, 128223, 128224, 128225, 128226, 128227, 128228, 128229, 128230, 128231, 128232, 128233, 128234, 128235, 128236, 128237, 128238, 128239, 128240, 128241, 128242, 128243, 128244, 128245, 128246, 128247, 128248, 128249, 128250, 128251, 128252, 128253, 128254, 128255, 128256, 128257);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128220, 16037, 533, 3, 1, 0, 2881.4465, -3723.3079, 284.7, 0.66322, 3600, 3, 18900, 1, 1, 46368),
(128221, 16037, 533, 3, 1, 0, 2876.1204, -3701.309, 284.5721, 0.87267, 3600, 3, 18900, 1, 1, 46368),
(128222, 16037, 533, 3, 1, 0, 2868.9385, -3719.295, 284.1528, 0.13963, 3600, 3, 18900, 1, 1, 46368),
(128223, 16037, 533, 3, 1, 0, 2862.63, -3701.0098, 283.1727, 1.90939, 3600, 3, 18900, 1, 1, 46368),
(128224, 16037, 533, 3, 1, 0, 2840.9697, -3601.423, 260.3534, 4.59583, 3600, 3, 18900, 1, 1, 46368),
(128225, 16037, 533, 3, 1, 0, 2846.7856, -3576.005, 256.7242, 4.01426, 3600, 3, 18900, 1, 1, 46368),
(128226, 16037, 533, 3, 1, 0, 2861.8828, -3596.4863, 264.7463, 1.01229, 3600, 3, 18900, 1, 1, 46368),
(128227, 16037, 533, 3, 1, 0, 2910.6, -3645.0999, 276.5092, 5.57511, 3600, 3, 18900, 1, 1, 46368),
(128228, 16037, 533, 3, 1, 0, 2915.778, -3663.6736, 278.6292, 3.12807, 3600, 3, 18900, 1, 1, 46368),
(128229, 16037, 533, 3, 1, 0, 2902.4814, -3624.9473, 276.3449, 4.99541, 3600, 3, 18900, 1, 1, 46368),
(128230, 16037, 533, 3, 1, 0, 2882.0881, -3666.3098, 278.387, 5.75694, 3600, 3, 18900, 1, 1, 46368),
(128231, 16037, 533, 3, 1, 0, 2907.4534, -3716.5852, 284.8828, 0.50614, 3600, 3, 18900, 1, 1, 46368),
(128232, 16037, 533, 3, 1, 0, 2898.5251, -3677.4285, 281.7881, 0.66322, 3600, 3, 18900, 1, 1, 46368),
(128233, 16037, 533, 3, 1, 0, 2882.5227, -3683.0989, 281.9747, 4.06662, 3600, 3, 18900, 1, 1, 46368),
(128234, 16037, 533, 3, 1, 0, 2713.6104, -3599.9739, 260.289, 5.06927, 3600, 3, 18900, 1, 1, 46368),
(128235, 16037, 533, 3, 1, 0, 2728.026, -3593.5276, 258.9431, 4.00729, 3600, 3, 18900, 1, 1, 46368),
(128236, 16037, 533, 3, 1, 0, 2827.7097, -3545.1648, 253.8285, 4.55531, 3600, 3, 18900, 1, 1, 46368),
(128237, 16037, 533, 3, 1, 0, 2796.7322, -3566.9216, 252.1552, 3.64687, 3600, 3, 18900, 1, 1, 46368),
(128238, 16037, 533, 3, 1, 0, 2798.3113, -3550.7517, 250.483, 2.75509, 3600, 3, 18900, 1, 1, 46368),
(128239, 16037, 533, 3, 1, 0, 2694.8008, -3624.4004, 262.888, 2.44346, 3600, 3, 18900, 1, 1, 46368),
(128240, 16037, 533, 3, 1, 0, 2680.9004, -3610.5254, 262.6591, 1.3881, 3600, 3, 18900, 1, 1, 46368),
(128241, 16037, 533, 3, 1, 0, 2735.0022, -3608.3743, 258.9112, 4.03171, 3600, 3, 18900, 1, 1, 46368),
(128242, 16037, 533, 3, 1, 0, 2746.8328, -3596.9097, 257.6024, 1.25121, 3600, 3, 18900, 1, 1, 46368),
(128243, 16037, 533, 3, 1, 0, 2756.8374, -3593.1335, 257.2272, 0.89012, 3600, 3, 18900, 1, 1, 46368),
(128244, 16037, 533, 3, 1, 0, 2812.39, -3601.024, 258.0217, 4.18879, 3600, 3, 18900, 1, 1, 46368),
(128245, 16037, 533, 3, 1, 0, 2820.9072, -3611.1152, 259.0047, 3.69206, 3600, 3, 18900, 1, 1, 46368),
(128246, 16037, 533, 3, 1, 0, 2804.5547, -3590.2285, 255.2859, 2.30383, 3600, 3, 18900, 1, 1, 46368),
(128247, 16037, 533, 3, 1, 0, 2773.8918, -3553.9336, 250.953, 1.65806, 3600, 3, 18900, 1, 1, 46368),
(128248, 16037, 533, 3, 1, 0, 2773.6975, -3570.05, 253.341, 4.97419, 3600, 3, 18900, 1, 1, 46368),
(128249, 16037, 533, 3, 1, 0, 2753.106, -3554.8525, 255.3874, 3.89208, 3600, 3, 18900, 1, 1, 46368),
(128250, 16037, 533, 3, 1, 0, 2759.6562, -3575.943, 255.8008, 4.60335, 3600, 3, 18900, 1, 1, 46368),
(128251, 16037, 533, 3, 1, 0, 2885.2344, -3590.9668, 270.3434, 4.81711, 3600, 3, 18900, 1, 1, 46368),
(128252, 16037, 533, 3, 1, 0, 2895.6099, -3610.247, 273.3418, 2.2864, 3600, 3, 18900, 1, 1, 46368),
(128253, 16037, 533, 3, 1, 0, 2882.4316, -3608.3066, 269.559, 1.4284, 3600, 3, 18900, 1, 1, 46368),
(128254, 16037, 533, 3, 1, 0, 2846.028, -3673.73, 275.5426, 6.05707, 3600, 3, 18900, 1, 1, 46368),
(128255, 16037, 533, 3, 1, 0, 2866.2397, -3666.8066, 276.532, 2.27217, 3600, 3, 18900, 1, 1, 46368),
(128256, 16037, 533, 3, 1, 0, 2857.1206, -3626.4067, 266.0747, 4.7865, 3600, 3, 18900, 1, 1, 46368),
(128257, 16037, 533, 3, 1, 0, 2855.7625, -3654.5503, 272.8716, 1.68892, 3600, 3, 18900, 1, 1, 46368);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16037 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16037, 0, 0, 0, 0, 0, 100, 0, 2000, 9000, 3200, 5000, 0, 0, 11, 30113, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Plagued Bat - In Combat - Cast ''Putrid Bite''');

-- Bats: which of the two stands on a spot is random
DELETE FROM `spawn_entry` WHERE `spawnType` = 0 AND `spawnId` IN (128186, 128187, 128188, 128189, 128190, 128191, 128192, 128193, 128194, 128195, 128196, 128197, 128198, 128199, 128200, 128201, 128202, 128203, 128204, 128205, 128206, 128207, 128208, 128209, 128210, 128211, 128212, 128213, 128214, 128215, 128216, 128217, 128218, 128219, 128220, 128221, 128222, 128223, 128224, 128225, 128226, 128227, 128228, 128229, 128230, 128231, 128232, 128233, 128234, 128235, 128236, 128237, 128238, 128239, 128240, 128241, 128242, 128243, 128244, 128245, 128246, 128247, 128248, 128249, 128250, 128251, 128252, 128253, 128254, 128255, 128256, 128257);
INSERT INTO `spawn_entry` (`spawnType`, `spawnId`, `Idx`, `entry`, `Probability`, `VerifiedBuild`) VALUES
(0, 128186, 0, 16036, 1, 46368),
(0, 128186, 1, 16037, 1, 46368),
(0, 128187, 0, 16036, 1, 46368),
(0, 128187, 1, 16037, 1, 46368),
(0, 128188, 0, 16036, 1, 46368),
(0, 128188, 1, 16037, 1, 46368),
(0, 128189, 0, 16036, 1, 46368),
(0, 128189, 1, 16037, 1, 46368),
(0, 128190, 0, 16036, 1, 46368),
(0, 128190, 1, 16037, 1, 46368),
(0, 128191, 0, 16036, 1, 46368),
(0, 128191, 1, 16037, 1, 46368),
(0, 128192, 0, 16036, 1, 46368),
(0, 128192, 1, 16037, 1, 46368),
(0, 128193, 0, 16036, 1, 46368),
(0, 128193, 1, 16037, 1, 46368),
(0, 128194, 0, 16036, 1, 46368),
(0, 128194, 1, 16037, 1, 46368),
(0, 128195, 0, 16036, 1, 46368),
(0, 128195, 1, 16037, 1, 46368),
(0, 128196, 0, 16036, 1, 46368),
(0, 128196, 1, 16037, 1, 46368),
(0, 128197, 0, 16036, 1, 46368),
(0, 128197, 1, 16037, 1, 46368),
(0, 128198, 0, 16036, 1, 46368),
(0, 128198, 1, 16037, 1, 46368),
(0, 128199, 0, 16036, 1, 46368),
(0, 128199, 1, 16037, 1, 46368),
(0, 128200, 0, 16036, 1, 46368),
(0, 128200, 1, 16037, 1, 46368),
(0, 128201, 0, 16036, 1, 46368),
(0, 128201, 1, 16037, 1, 46368),
(0, 128202, 0, 16036, 1, 46368),
(0, 128202, 1, 16037, 1, 46368),
(0, 128203, 0, 16036, 1, 46368),
(0, 128203, 1, 16037, 1, 46368),
(0, 128204, 0, 16036, 1, 46368),
(0, 128204, 1, 16037, 1, 46368),
(0, 128205, 0, 16036, 1, 46368),
(0, 128205, 1, 16037, 1, 46368),
(0, 128206, 0, 16036, 1, 46368),
(0, 128206, 1, 16037, 1, 46368),
(0, 128207, 0, 16036, 1, 46368),
(0, 128207, 1, 16037, 1, 46368),
(0, 128208, 0, 16036, 1, 46368),
(0, 128208, 1, 16037, 1, 46368),
(0, 128209, 0, 16036, 1, 46368),
(0, 128209, 1, 16037, 1, 46368),
(0, 128210, 0, 16036, 1, 46368),
(0, 128210, 1, 16037, 1, 46368),
(0, 128211, 0, 16036, 1, 46368),
(0, 128211, 1, 16037, 1, 46368),
(0, 128212, 0, 16036, 1, 46368),
(0, 128212, 1, 16037, 1, 46368),
(0, 128213, 0, 16036, 1, 46368),
(0, 128213, 1, 16037, 1, 46368),
(0, 128214, 0, 16036, 1, 46368),
(0, 128214, 1, 16037, 1, 46368),
(0, 128215, 0, 16036, 1, 46368),
(0, 128215, 1, 16037, 1, 46368),
(0, 128216, 0, 16036, 1, 46368),
(0, 128216, 1, 16037, 1, 46368),
(0, 128217, 0, 16036, 1, 46368),
(0, 128217, 1, 16037, 1, 46368),
(0, 128218, 0, 16036, 1, 46368),
(0, 128218, 1, 16037, 1, 46368),
(0, 128219, 0, 16036, 1, 46368),
(0, 128219, 1, 16037, 1, 46368),
(0, 128220, 0, 16037, 1, 46368),
(0, 128220, 1, 16036, 1, 46368),
(0, 128221, 0, 16037, 1, 46368),
(0, 128221, 1, 16036, 1, 46368),
(0, 128222, 0, 16037, 1, 46368),
(0, 128222, 1, 16036, 1, 46368),
(0, 128223, 0, 16037, 1, 46368),
(0, 128223, 1, 16036, 1, 46368),
(0, 128224, 0, 16037, 1, 46368),
(0, 128224, 1, 16036, 1, 46368),
(0, 128225, 0, 16037, 1, 46368),
(0, 128225, 1, 16036, 1, 46368),
(0, 128226, 0, 16037, 1, 46368),
(0, 128226, 1, 16036, 1, 46368),
(0, 128227, 0, 16037, 1, 46368),
(0, 128227, 1, 16036, 1, 46368),
(0, 128228, 0, 16037, 1, 46368),
(0, 128228, 1, 16036, 1, 46368),
(0, 128229, 0, 16037, 1, 46368),
(0, 128229, 1, 16036, 1, 46368),
(0, 128230, 0, 16037, 1, 46368),
(0, 128230, 1, 16036, 1, 46368),
(0, 128231, 0, 16037, 1, 46368),
(0, 128231, 1, 16036, 1, 46368),
(0, 128232, 0, 16037, 1, 46368),
(0, 128232, 1, 16036, 1, 46368),
(0, 128233, 0, 16037, 1, 46368),
(0, 128233, 1, 16036, 1, 46368),
(0, 128234, 0, 16037, 1, 46368),
(0, 128234, 1, 16036, 1, 46368),
(0, 128235, 0, 16037, 1, 46368),
(0, 128235, 1, 16036, 1, 46368),
(0, 128236, 0, 16037, 1, 46368),
(0, 128236, 1, 16036, 1, 46368),
(0, 128237, 0, 16037, 1, 46368),
(0, 128237, 1, 16036, 1, 46368),
(0, 128238, 0, 16037, 1, 46368),
(0, 128238, 1, 16036, 1, 46368),
(0, 128239, 0, 16037, 1, 46368),
(0, 128239, 1, 16036, 1, 46368),
(0, 128240, 0, 16037, 1, 46368),
(0, 128240, 1, 16036, 1, 46368),
(0, 128241, 0, 16037, 1, 46368),
(0, 128241, 1, 16036, 1, 46368),
(0, 128242, 0, 16037, 1, 46368),
(0, 128242, 1, 16036, 1, 46368),
(0, 128243, 0, 16037, 1, 46368),
(0, 128243, 1, 16036, 1, 46368),
(0, 128244, 0, 16037, 1, 46368),
(0, 128244, 1, 16036, 1, 46368),
(0, 128245, 0, 16037, 1, 46368),
(0, 128245, 1, 16036, 1, 46368),
(0, 128246, 0, 16037, 1, 46368),
(0, 128246, 1, 16036, 1, 46368),
(0, 128247, 0, 16037, 1, 46368),
(0, 128247, 1, 16036, 1, 46368),
(0, 128248, 0, 16037, 1, 46368),
(0, 128248, 1, 16036, 1, 46368),
(0, 128249, 0, 16037, 1, 46368),
(0, 128249, 1, 16036, 1, 46368),
(0, 128250, 0, 16037, 1, 46368),
(0, 128250, 1, 16036, 1, 46368),
(0, 128251, 0, 16037, 1, 46368),
(0, 128251, 1, 16036, 1, 46368),
(0, 128252, 0, 16037, 1, 46368),
(0, 128252, 1, 16036, 1, 46368),
(0, 128253, 0, 16037, 1, 46368),
(0, 128253, 1, 16036, 1, 46368),
(0, 128254, 0, 16037, 1, 46368),
(0, 128254, 1, 16036, 1, 46368),
(0, 128255, 0, 16037, 1, 46368),
(0, 128255, 1, 16036, 1, 46368),
(0, 128256, 0, 16037, 1, 46368),
(0, 128256, 1, 16036, 1, 46368),
(0, 128257, 0, 16037, 1, 46368),
(0, 128257, 1, 16036, 1, 46368);

-- Diseased Maggot (16056): comes back about 50 s after its death
DELETE FROM `creature` WHERE `id` = 16056 AND `guid` IN (128272, 128273, 128274, 128275, 128276, 128277, 128278, 128279, 128280, 128281, 128282, 128283, 128284, 128285, 128286, 128287, 128288);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128272, 16056, 533, 3, 1, 0, 2898.7334, -3755.2344, 273.6737, 1.72788, 48, 3, 18900, 1, 1, 46368),
(128273, 16056, 533, 3, 1, 0, 2806.4875, -3787.337, 273.6737, 3.15905, 48, 3, 18900, 1, 1, 46368),
(128274, 16056, 533, 3, 1, 0, 2805.798, -3777.391, 273.6737, 1.17751, 48, 3, 18900, 1, 1, 46368),
(128275, 16056, 533, 3, 1, 0, 2790.4004, -3757.334, 273.6737, 2.75762, 48, 3, 18900, 1, 1, 46368),
(128276, 16056, 533, 3, 1, 0, 2784.845, -3761.6528, 273.6737, 1.01229, 48, 3, 18900, 1, 1, 46368),
(128277, 16056, 533, 3, 1, 0, 2783.8682, -3748.2974, 273.6737, 2.75799, 48, 3, 18900, 1, 1, 46368),
(128278, 16056, 533, 3, 1, 0, 2844.8843, -3775.0012, 273.6737, 4.22983, 48, 3, 18900, 1, 1, 46368),
(128279, 16056, 533, 3, 1, 0, 2851.834, -3784.1348, 273.6737, 0.22825, 48, 3, 18900, 1, 1, 46368),
(128280, 16056, 533, 3, 1, 0, 2896.0195, -3787.386, 273.6737, 2.82743, 48, 3, 18900, 1, 1, 46368),
(128281, 16056, 533, 3, 1, 0, 2876.1406, -3788.7324, 273.6737, 4.95674, 48, 3, 18900, 1, 1, 46368),
(128282, 16056, 533, 3, 1, 0, 2887.1213, -3776.8057, 273.6737, 0.64577, 48, 3, 18900, 1, 1, 46368),
(128283, 16056, 533, 3, 1, 0, 2857.6926, -3748.9224, 273.6737, 2.31062, 48, 3, 18900, 1, 1, 46368),
(128284, 16056, 533, 3, 1, 0, 2872.5388, -3754.7644, 273.6737, 1.25664, 48, 3, 18900, 1, 1, 46368),
(128285, 16056, 533, 3, 1, 0, 2837.1338, -3753.9355, 273.6737, 2.46651, 48, 3, 18900, 1, 1, 46368),
(128286, 16056, 533, 3, 1, 0, 2821.22, -3751.8481, 273.6737, 5.98648, 48, 3, 18900, 1, 1, 46368),
(128287, 16056, 533, 3, 1, 0, 2762.2686, -3774.9463, 273.7692, 2.26594, 48, 3, 18900, 1, 1, 46368),
(128288, 16056, 533, 3, 1, 0, 2750.7002, -3760.2861, 273.838, 3.10669, 48, 3, 18900, 1, 1, 46368);

-- Rotting Maggot (16057): comes back about 50 s after its death
DELETE FROM `creature` WHERE `id` = 16057 AND `guid` IN (128289, 128290, 128291, 128292, 128293, 128294, 128295, 128296, 128297, 128298, 128299, 128300, 128301, 128302, 128303, 128304, 128305, 128306, 128307, 128308, 128309, 128310);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128289, 16057, 533, 3, 1, 0, 2885.7612, -3753.3938, 273.6737, 1.93731, 48, 3, 18900, 1, 1, 46368),
(128290, 16057, 533, 3, 1, 0, 2892.7043, -3752.3176, 273.6737, 5.044, 48, 3, 18900, 1, 1, 46368),
(128291, 16057, 533, 3, 1, 0, 2892.0015, -3760.6096, 273.6737, 5.67232, 48, 3, 18900, 1, 1, 46368),
(128292, 16057, 533, 3, 1, 0, 2802.2798, -3783.5227, 273.6737, 3.85718, 48, 3, 18900, 1, 1, 46368),
(128293, 16057, 533, 3, 1, 0, 2793.8008, -3782.9355, 273.6737, 3.45575, 48, 3, 18900, 1, 1, 46368),
(128294, 16057, 533, 3, 1, 0, 2792.5964, -3786.4514, 273.6737, 2.79253, 48, 3, 18900, 1, 1, 46368),
(128295, 16057, 533, 3, 1, 0, 2797.9004, -3762.168, 273.6737, 2.3911, 48, 3, 18900, 1, 1, 46368),
(128296, 16057, 533, 3, 1, 0, 2796.9224, -3749.6902, 273.6737, 0.95993, 48, 3, 18900, 1, 1, 46368),
(128297, 16057, 533, 3, 1, 0, 2845.299, -3782.3762, 273.6737, 4.39823, 48, 3, 18900, 1, 1, 46368),
(128298, 16057, 533, 3, 1, 0, 2855.341, -3771.933, 273.6737, 3.99611, 48, 3, 18900, 1, 1, 46368),
(128299, 16057, 533, 3, 1, 0, 2840.1238, -3785.3564, 273.6737, 2.3911, 48, 3, 18900, 1, 1, 46368),
(128300, 16057, 533, 3, 1, 0, 2888.8157, -3785.9792, 273.6737, 1.62009, 48, 3, 18900, 1, 1, 46368),
(128301, 16057, 533, 3, 1, 0, 2899.0625, -3779.4355, 273.6737, 2.60373, 48, 3, 18900, 1, 1, 46368),
(128302, 16057, 533, 3, 1, 0, 2868.6626, -3761.0696, 273.6737, 2.77547, 48, 3, 18900, 1, 1, 46368),
(128303, 16057, 533, 3, 1, 0, 2866.294, -3749.3147, 273.6737, 2.44116, 48, 3, 18900, 1, 1, 46368),
(128304, 16057, 533, 3, 1, 0, 2879.1338, -3752.2344, 273.6737, 5.32325, 48, 3, 18900, 1, 1, 46368),
(128305, 16057, 533, 3, 1, 0, 2828.9336, -3757.1348, 273.6737, 0.29671, 48, 3, 18900, 1, 1, 46368),
(128306, 16057, 533, 3, 1, 0, 2815.0574, -3762.4749, 273.6737, 1.8326, 48, 3, 18900, 1, 1, 46368),
(128307, 16057, 533, 3, 1, 0, 2811.4446, -3755.817, 273.6737, 3.21141, 48, 3, 18900, 1, 1, 46368),
(128308, 16057, 533, 3, 1, 0, 2765.5, -3759.5332, 273.6737, 2.32129, 48, 3, 18900, 1, 1, 46368),
(128309, 16057, 533, 3, 1, 0, 2754.8032, -3751.1992, 273.7061, 2.60817, 48, 3, 18900, 1, 1, 46368),
(128310, 16057, 533, 3, 1, 0, 2756.4158, -3769.0989, 273.7894, 1.15192, 48, 3, 18900, 1, 1, 46368);

-- Maggots: which of the two stands on a spot is random, and the corpse is gone after 2 s
DELETE FROM `spawn_entry` WHERE `spawnType` = 0 AND `spawnId` IN (128272, 128273, 128274, 128275, 128276, 128277, 128278, 128279, 128280, 128281, 128282, 128283, 128284, 128285, 128286, 128287, 128288, 128289, 128290, 128291, 128292, 128293, 128294, 128295, 128296, 128297, 128298, 128299, 128300, 128301, 128302, 128303, 128304, 128305, 128306, 128307, 128308, 128309, 128310);
INSERT INTO `spawn_entry` (`spawnType`, `spawnId`, `Idx`, `entry`, `Probability`, `VerifiedBuild`) VALUES
(0, 128272, 0, 16056, 1, 46368),
(0, 128272, 1, 16057, 1, 46368),
(0, 128273, 0, 16056, 1, 46368),
(0, 128273, 1, 16057, 1, 46368),
(0, 128274, 0, 16056, 1, 46368),
(0, 128274, 1, 16057, 1, 46368),
(0, 128275, 0, 16056, 1, 46368),
(0, 128275, 1, 16057, 1, 46368),
(0, 128276, 0, 16056, 1, 46368),
(0, 128276, 1, 16057, 1, 46368),
(0, 128277, 0, 16056, 1, 46368),
(0, 128277, 1, 16057, 1, 46368),
(0, 128278, 0, 16056, 1, 46368),
(0, 128278, 1, 16057, 1, 46368),
(0, 128279, 0, 16056, 1, 46368),
(0, 128279, 1, 16057, 1, 46368),
(0, 128280, 0, 16056, 1, 46368),
(0, 128280, 1, 16057, 1, 46368),
(0, 128281, 0, 16056, 1, 46368),
(0, 128281, 1, 16057, 1, 46368),
(0, 128282, 0, 16056, 1, 46368),
(0, 128282, 1, 16057, 1, 46368),
(0, 128283, 0, 16056, 1, 46368),
(0, 128283, 1, 16057, 1, 46368),
(0, 128284, 0, 16056, 1, 46368),
(0, 128284, 1, 16057, 1, 46368),
(0, 128285, 0, 16056, 1, 46368),
(0, 128285, 1, 16057, 1, 46368),
(0, 128286, 0, 16056, 1, 46368),
(0, 128286, 1, 16057, 1, 46368),
(0, 128287, 0, 16056, 1, 46368),
(0, 128287, 1, 16057, 1, 46368),
(0, 128288, 0, 16056, 1, 46368),
(0, 128288, 1, 16057, 1, 46368),
(0, 128289, 0, 16057, 1, 46368),
(0, 128289, 1, 16056, 1, 46368),
(0, 128290, 0, 16057, 1, 46368),
(0, 128290, 1, 16056, 1, 46368),
(0, 128291, 0, 16057, 1, 46368),
(0, 128291, 1, 16056, 1, 46368),
(0, 128292, 0, 16057, 1, 46368),
(0, 128292, 1, 16056, 1, 46368),
(0, 128293, 0, 16057, 1, 46368),
(0, 128293, 1, 16056, 1, 46368),
(0, 128294, 0, 16057, 1, 46368),
(0, 128294, 1, 16056, 1, 46368),
(0, 128295, 0, 16057, 1, 46368),
(0, 128295, 1, 16056, 1, 46368),
(0, 128296, 0, 16057, 1, 46368),
(0, 128296, 1, 16056, 1, 46368),
(0, 128297, 0, 16057, 1, 46368),
(0, 128297, 1, 16056, 1, 46368),
(0, 128298, 0, 16057, 1, 46368),
(0, 128298, 1, 16056, 1, 46368),
(0, 128299, 0, 16057, 1, 46368),
(0, 128299, 1, 16056, 1, 46368),
(0, 128300, 0, 16057, 1, 46368),
(0, 128300, 1, 16056, 1, 46368),
(0, 128301, 0, 16057, 1, 46368),
(0, 128301, 1, 16056, 1, 46368),
(0, 128302, 0, 16057, 1, 46368),
(0, 128302, 1, 16056, 1, 46368),
(0, 128303, 0, 16057, 1, 46368),
(0, 128303, 1, 16056, 1, 46368),
(0, 128304, 0, 16057, 1, 46368),
(0, 128304, 1, 16056, 1, 46368),
(0, 128305, 0, 16057, 1, 46368),
(0, 128305, 1, 16056, 1, 46368),
(0, 128306, 0, 16057, 1, 46368),
(0, 128306, 1, 16056, 1, 46368),
(0, 128307, 0, 16057, 1, 46368),
(0, 128307, 1, 16056, 1, 46368),
(0, 128308, 0, 16057, 1, 46368),
(0, 128308, 1, 16056, 1, 46368),
(0, 128309, 0, 16057, 1, 46368),
(0, 128309, 1, 16056, 1, 46368),
(0, 128310, 0, 16057, 1, 46368),
(0, 128310, 1, 16056, 1, 46368);
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (16056, 16057);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16056 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16056, 0, 0, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 116, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Diseased Maggot - On Reset - Set Corpse Delay 2 Seconds');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16057 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16057, 0, 0, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 116, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Rotting Maggot - On Reset - Set Corpse Delay 2 Seconds');

-- Larva (16068): roams 12 yards, back after about 14 minutes (780 s plus 60 s as a corpse)
DELETE FROM `creature` WHERE `id` = 16068 AND `guid` IN (128319, 128320, 128321, 128322, 128323, 128324, 128325, 128326, 128327, 128328, 128329, 128330, 128331, 128332, 128333, 128334, 128335, 128336, 128337, 128338, 128339, 128340, 128341, 128342, 128343, 128344, 128345, 128346, 128347, 128348, 128349, 128350);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128319, 16068, 533, 3, 1, 0, 2849.37, -3690.28, 280.1156, 4.76567, 780, 12, 8, 1, 1, 46368),
(128320, 16068, 533, 3, 1, 0, 2855.77, -3673.61, 276.6998, 1.73453, 780, 12, 8, 1, 1, 46368),
(128321, 16068, 533, 3, 1, 0, 2750.35, -3598.06, 257.1485, 6.0064, 780, 12, 8, 1, 1, 46368),
(128322, 16068, 533, 3, 1, 0, 2835.08, -3544.8, 255.3941, 1.05746, 780, 12, 8, 1, 1, 46368),
(128323, 16068, 533, 3, 1, 0, 2763.86, -3586.94, 256.4055, 3.78032, 780, 12, 8, 1, 1, 46368),
(128324, 16068, 533, 3, 1, 0, 2888.09, -3620.74, 272.1327, 2.11469, 780, 12, 8, 1, 1, 46368),
(128325, 16068, 533, 3, 1, 0, 2779.28, -3552.43, 250.5931, 5.44874, 780, 12, 8, 1, 1, 46368),
(128326, 16068, 533, 3, 1, 0, 2780.55, -3620.11, 254.7481, 2.82547, 780, 12, 8, 1, 1, 46368),
(128327, 16068, 533, 3, 1, 0, 2881.77, -3673.66, 279.916, 4.25105, 780, 12, 8, 1, 1, 46368),
(128328, 16068, 533, 3, 1, 0, 2736.3, -3593.81, 258.1845, 0.8078, 780, 12, 8, 1, 1, 46368),
(128329, 16068, 533, 3, 1, 0, 2808.46, -3584.78, 254.7468, 2.63119, 780, 12, 8, 1, 1, 46368),
(128330, 16068, 533, 3, 1, 0, 2873.83, -3653.92, 275.0633, 0.10067, 780, 12, 8, 1, 1, 46368),
(128331, 16068, 533, 3, 1, 0, 2884.3, -3615.64, 270.7522, 0.24424, 780, 12, 8, 1, 1, 46368),
(128332, 16068, 533, 3, 1, 0, 2910.18, -3589.53, 274.4278, 1.10071, 780, 12, 8, 1, 1, 46368),
(128333, 16068, 533, 3, 1, 0, 2894.38, -3706.52, 286.1206, 0.09002, 780, 12, 8, 1, 1, 46368),
(128334, 16068, 533, 3, 1, 0, 2881.23, -3691.15, 283.0212, 4.89036, 780, 12, 8, 1, 1, 46368),
(128335, 16068, 533, 3, 1, 0, 2676.99, -3631.71, 267.9821, 2.16559, 780, 12, 8, 1, 1, 46368),
(128336, 16068, 533, 3, 1, 0, 2869.2, -3646.39, 272.9916, 3.87341, 780, 12, 8, 1, 1, 46368),
(128337, 16068, 533, 3, 1, 0, 2856.88, -3698.23, 282.7302, 4.24212, 780, 12, 8, 1, 1, 46368),
(128338, 16068, 533, 3, 1, 0, 2814.05, -3580.96, 254.4213, 4.81057, 780, 12, 8, 1, 1, 46368),
(128339, 16068, 533, 3, 1, 0, 2862.47, -3653.98, 273.6082, 0.45896, 780, 12, 8, 1, 1, 46368),
(128340, 16068, 533, 3, 1, 0, 2901.07, -3657.02, 277.8074, 0.31337, 780, 12, 8, 1, 1, 46368),
(128341, 16068, 533, 3, 1, 0, 2903.84, -3678.16, 282.613, 0.59482, 780, 12, 8, 1, 1, 46368),
(128342, 16068, 533, 3, 1, 0, 2903.87, -3579.44, 273.7734, 2.09725, 780, 12, 8, 1, 1, 46368),
(128343, 16068, 533, 3, 1, 0, 2847.15, -3615.58, 261.9476, 0.57987, 780, 12, 8, 1, 1, 46368),
(128344, 16068, 533, 3, 1, 0, 2793.35, -3584.7, 253.8231, 1.4536, 780, 12, 8, 1, 1, 46368),
(128345, 16068, 533, 3, 1, 0, 2884.3, -3656.57, 276.5844, 1.83488, 780, 12, 8, 1, 1, 46368),
(128346, 16068, 533, 3, 1, 0, 2705.75, -3610.56, 261.0973, 1.0333, 780, 12, 8, 1, 1, 46368),
(128347, 16068, 533, 3, 1, 0, 2678.59, -3590.7, 261.5194, 5.88405, 780, 12, 8, 1, 1, 46368),
(128348, 16068, 533, 3, 1, 0, 2870.8, -3705.29, 284.473, 3.04009, 780, 12, 8, 1, 1, 46368),
(128349, 16068, 533, 3, 1, 0, 2874.93, -3595.44, 267.6162, 1.27594, 780, 12, 8, 1, 1, 46368),
(128350, 16068, 533, 3, 1, 0, 2877.5, -3601.65, 268.2514, 1.45662, 780, 12, 8, 1, 1, 46368);

-- Mutated Grub (16297): roams 5 yards
DELETE FROM `creature` WHERE `id` = 16297 AND `guid` IN (128258, 128259, 128260, 128261, 128262, 128263, 128264, 128265, 128266, 128267, 128268, 128269, 128270, 128271);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `curhealth`, `MovementType`, `CreateObject`, `VerifiedBuild`) VALUES
(128258, 16297, 533, 3, 1, 0, 2859.833, -3683.3794, 279.3835, 5.84685, 3600, 5, 39099, 1, 1, 46368),
(128259, 16297, 533, 3, 1, 0, 2841.5393, -3686.1106, 278.2625, 1.09956, 3600, 5, 39099, 1, 1, 46368),
(128260, 16297, 533, 3, 1, 0, 2899.994, -3685.2266, 284.5136, 5.61996, 3600, 5, 39099, 1, 1, 46368),
(128261, 16297, 533, 3, 1, 0, 2886.0234, -3665.8848, 278.6626, 2.00713, 3600, 5, 39099, 1, 1, 46368),
(128262, 16297, 533, 3, 1, 0, 2733.995, -3600, 258.6354, 1.88565, 3600, 5, 39099, 1, 1, 46368),
(128263, 16297, 533, 3, 1, 0, 2712.6885, -3607.7793, 260.5752, 5.14872, 3600, 5, 39099, 1, 1, 46368),
(128264, 16297, 533, 3, 1, 0, 2833.7344, -3591.7676, 257.8684, 3.61283, 3600, 5, 39099, 1, 1, 46368),
(128265, 16297, 533, 3, 1, 0, 2839.1455, -3615.1125, 260.447, 0.89992, 3600, 5, 39099, 1, 1, 46368),
(128266, 16297, 533, 3, 1, 0, 2763.291, -3579.8242, 255.8607, 0.80285, 3600, 5, 39099, 1, 1, 46368),
(128267, 16297, 533, 3, 1, 0, 2785.1086, -3584.6428, 253.5959, 2.05949, 3600, 5, 39099, 1, 1, 46368),
(128268, 16297, 533, 3, 1, 0, 2678.6946, -3570.4763, 261.9574, 5.88176, 3600, 5, 39099, 1, 1, 46368),
(128269, 16297, 533, 3, 1, 0, 2689.7239, -3579.7988, 261.3081, 4.55531, 3600, 5, 39099, 1, 1, 46368),
(128270, 16297, 533, 3, 1, 0, 2878.4336, -3582.8672, 268.1578, 2.68781, 3600, 5, 39099, 1, 1, 46368),
(128271, 16297, 533, 3, 1, 0, 2874.1306, -3606.335, 267.5439, 1.58825, 3600, 5, 39099, 1, 1, 46368);
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16297 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16297, 0, 0, 0, 0, 0, 100, 0, 3300, 8500, 3200, 8500, 0, 0, 11, 30109, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Mutated Grub - In Combat - Cast ''Slime Burst''');

-- 25-man speeds: the same as in 10-man
UPDATE `creature_template` SET `speed_run` = 1.28571 WHERE `entry` = 29576;
UPDATE `creature_template` SET `speed_run` = 1.42857 WHERE `entry` IN (29574, 29609);
UPDATE `creature_template` SET `speed_run` = 0.57143 WHERE `entry` IN (29612, 31542);
UPDATE `creature_template` SET `speed_run` = 1 WHERE `entry` = 29613;
UPDATE `creature_template` SET `speed_run` = 0.28571 WHERE `entry` = 30068;
UPDATE `creature_template` SET `speed_run` = 2 WHERE `entry` = 29718;
UPDATE `creature_template` SET `speed_run` = 1.71429 WHERE `entry` = 29701;

-- 25-man versions of the trash spells
DELETE FROM `spelldifficulty_dbc` WHERE `ID` IN (28995, 29325, 29407, 29915, 30109, 30113, 30138, 54703, 54780, 54890);
INSERT INTO `spelldifficulty_dbc` (`ID`, `DifficultySpellID_1`, `DifficultySpellID_2`, `DifficultySpellID_3`, `DifficultySpellID_4`) VALUES
(28995, 28995, 54722, 0, 0),
(29325, 29325, 54714, 0, 0),
(29407, 29407, 54805, 0, 0),
(29915, 29915, 54709, 0, 0),
(30109, 30109, 54769, 0, 0),
(30113, 30113, 54772, 0, 0),
(30138, 30138, 54889, 0, 0),
(54703, 54703, 54708, 0, 0),
(54780, 54780, 56538, 0, 0),
(54890, 54890, 54891, 0, 0);

-- Packs: all members join the fight together
DELETE FROM `creature_formations` WHERE `memberGUID` IN (127770, 127771, 127773, 127774, 127776, 127777, 127778, 127779, 127780, 127783, 127784, 127785, 127786, 127787, 127788, 128036, 128037, 128038, 128039, 128040, 128041, 128042, 128043, 128044, 128045, 128046, 128047, 128048, 128049, 128050, 128051, 128052, 128053, 128186, 128187, 128188, 128189, 128190, 128191, 128192, 128193, 128194, 128195, 128196, 128197, 128198, 128199, 128200, 128201, 128202, 128203, 128204, 128205, 128206, 128207, 128208, 128209, 128210, 128211, 128212, 128213, 128214, 128215, 128216, 128217, 128218, 128219, 128220, 128221, 128222, 128223, 128224, 128225, 128226, 128227, 128228, 128229, 128230, 128231, 128232, 128233, 128234, 128235, 128236, 128237, 128238, 128239, 128240, 128241, 128242, 128243, 128244, 128245, 128246, 128247, 128248, 128249, 128250, 128251, 128252, 128253, 128254, 128255, 128256, 128257, 128258, 128259, 128260, 128261, 128262, 128263, 128264, 128265, 128266, 128267, 128268, 128269, 128270, 128271, 128272, 128273, 128274, 128275, 128276, 128277, 128278, 128279, 128280, 128281, 128282, 128283, 128284, 128285, 128286, 128287, 128288, 128289, 128290, 128291, 128292, 128293, 128294, 128295, 128296, 128297, 128298, 128299, 128300, 128301, 128302, 128303, 128304, 128305, 128306, 128307, 128308, 128309, 128310, 170000, 170001, 170002, 170003);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`) VALUES
(127770, 127770, 0, 0, 3),
(127770, 127771, 0, 0, 3),
(127773, 127773, 0, 0, 3),
(127773, 127774, 0, 0, 3),
(128186, 128186, 0, 0, 3),
(128186, 128187, 0, 0, 3),
(128186, 128220, 0, 0, 3),
(128186, 128221, 0, 0, 3),
(128186, 128222, 0, 0, 3),
(128186, 128223, 0, 0, 3),
(128188, 128188, 0, 0, 3),
(128188, 128189, 0, 0, 3),
(128188, 128190, 0, 0, 3),
(128188, 128224, 0, 0, 3),
(128188, 128225, 0, 0, 3),
(128188, 128226, 0, 0, 3),
(128191, 128191, 0, 0, 3),
(128191, 128192, 0, 0, 3),
(128191, 128227, 0, 0, 3),
(128191, 128228, 0, 0, 3),
(128191, 128229, 0, 0, 3),
(128191, 128230, 0, 0, 3),
(128196, 128196, 0, 0, 3),
(128196, 128197, 0, 0, 3),
(128196, 128198, 0, 0, 3),
(128196, 128199, 0, 0, 3),
(128196, 128234, 0, 0, 3),
(128196, 128235, 0, 0, 3),
(128203, 128203, 0, 0, 3),
(128203, 128204, 0, 0, 3),
(128203, 128205, 0, 0, 3),
(128203, 128206, 0, 0, 3),
(128203, 128239, 0, 0, 3),
(128203, 128240, 0, 0, 3),
(128207, 128207, 0, 0, 3),
(128207, 128208, 0, 0, 3),
(128207, 128209, 0, 0, 3),
(128207, 128241, 0, 0, 3),
(128207, 128242, 0, 0, 3),
(128207, 128243, 0, 0, 3),
(128210, 128210, 0, 0, 3),
(128210, 128211, 0, 0, 3),
(128210, 128212, 0, 0, 3),
(128210, 128244, 0, 0, 3),
(128210, 128245, 0, 0, 3),
(128210, 128246, 0, 0, 3),
(128218, 128218, 0, 0, 3),
(128218, 128219, 0, 0, 3),
(128218, 128254, 0, 0, 3),
(128218, 128255, 0, 0, 3),
(128218, 128256, 0, 0, 3),
(128218, 128257, 0, 0, 3),
(128258, 128258, 0, 0, 3),
(128258, 128259, 0, 0, 3),
(128262, 128262, 0, 0, 3),
(128262, 128263, 0, 0, 3),
(128264, 128264, 0, 0, 3),
(128264, 128265, 0, 0, 3),
(128213, 128213, 0, 0, 3),
(128213, 128214, 0, 0, 3),
(128213, 128247, 0, 0, 3),
(128213, 128248, 0, 0, 3),
(128213, 128249, 0, 0, 3),
(128213, 128250, 0, 0, 3),
(128266, 128266, 0, 0, 3),
(128266, 128267, 0, 0, 3),
(128268, 128268, 0, 0, 3),
(128268, 128269, 0, 0, 3),
(128215, 128215, 0, 0, 3),
(128215, 128216, 0, 0, 3),
(128215, 128217, 0, 0, 3),
(128215, 128251, 0, 0, 3),
(128215, 128252, 0, 0, 3),
(128215, 128253, 0, 0, 3),
(128270, 128270, 0, 0, 3),
(128270, 128271, 0, 0, 3),
(128272, 128272, 0, 0, 3),
(128272, 128289, 0, 0, 3),
(128272, 128290, 0, 0, 3),
(128272, 128291, 0, 0, 3),
(128273, 128273, 0, 0, 3),
(128273, 128274, 0, 0, 3),
(128273, 128292, 0, 0, 3),
(128273, 128293, 0, 0, 3),
(128273, 128294, 0, 0, 3),
(128275, 128275, 0, 0, 3),
(128275, 128276, 0, 0, 3),
(128275, 128277, 0, 0, 3),
(128275, 128295, 0, 0, 3),
(128275, 128296, 0, 0, 3),
(128278, 128278, 0, 0, 3),
(128278, 128279, 0, 0, 3),
(128278, 128297, 0, 0, 3),
(128278, 128298, 0, 0, 3),
(128278, 128299, 0, 0, 3),
(128280, 128280, 0, 0, 3),
(128280, 128281, 0, 0, 3),
(128280, 128282, 0, 0, 3),
(128280, 128300, 0, 0, 3),
(128280, 128301, 0, 0, 3),
(128283, 128283, 0, 0, 3),
(128283, 128284, 0, 0, 3),
(128283, 128302, 0, 0, 3),
(128283, 128303, 0, 0, 3),
(128283, 128304, 0, 0, 3),
(128285, 128285, 0, 0, 3),
(128285, 128286, 0, 0, 3),
(128285, 128305, 0, 0, 3),
(128285, 128306, 0, 0, 3),
(128285, 128307, 0, 0, 3),
(128287, 128287, 0, 0, 3),
(128287, 128288, 0, 0, 3),
(128287, 128308, 0, 0, 3),
(128287, 128309, 0, 0, 3),
(128287, 128310, 0, 0, 3),
(128038, 128038, 0, 0, 3),
(128038, 128039, 0, 0, 3),
(128038, 128044, 0, 0, 3),
(128038, 128045, 0, 0, 3),
(128038, 170000, 0, 0, 3),
(128040, 128040, 0, 0, 3),
(128040, 128041, 0, 0, 3),
(128040, 128046, 0, 0, 3),
(128040, 128047, 0, 0, 3),
(128040, 170001, 0, 0, 3),
(128200, 128200, 0, 0, 3),
(128200, 128201, 0, 0, 3),
(128200, 128202, 0, 0, 3),
(128200, 128236, 0, 0, 3),
(128200, 128237, 0, 0, 3),
(128200, 128238, 0, 0, 3),
(128193, 128193, 0, 0, 3),
(128193, 128194, 0, 0, 3),
(128193, 128195, 0, 0, 3),
(128193, 128231, 0, 0, 3),
(128193, 128232, 0, 0, 3),
(128193, 128233, 0, 0, 3),
(128260, 128260, 0, 0, 3),
(128260, 128261, 0, 0, 3),
(128036, 128036, 0, 0, 3),
(128036, 128037, 0, 0, 3),
(128036, 128042, 0, 0, 3),
(128036, 128043, 0, 0, 3),
(128036, 170002, 0, 0, 3),
(128048, 128048, 0, 0, 3),
(128048, 128049, 4, 90, 514),
(128048, 127783, 4.031, 150.26, 514),
(128048, 127784, 4.031, 209.74, 514),
(127776, 127776, 0, 0, 3),
(127776, 127779, 4.5, 180, 514),
(128050, 128050, 0, 0, 3),
(128050, 128051, 4, 90, 514),
(128050, 127785, 4.031, 150.26, 514),
(128050, 127786, 4.031, 209.74, 514),
(127777, 127777, 0, 0, 3),
(127777, 127778, 4.5, 180, 514),
(128052, 128052, 0, 0, 3),
(128052, 128053, 4, 90, 514),
(128052, 127787, 4.031, 150.26, 514),
(128052, 127788, 4.031, 209.74, 514),
(127780, 127780, 0, 0, 3),
(127780, 170003, 4.5, 180, 514);

-- Trash stays dead once the boss of its section is dead
DELETE FROM `linked_respawn` WHERE `guid` IN (128012, 128183, 128200, 128203, 128215, 128216, 128217, 128236, 128239, 128248, 128249, 128251, 128264, 128270, 170000, 170001, 170002, 170004, 170005, 170006) AND `linkType` = 0;
INSERT INTO `linked_respawn` (`guid`, `linkedGuid`, `linkType`) VALUES
(128012, 128066, 0),
(128183, 127789, 0),
(128200, 127789, 0),
(128203, 127789, 0),
(128215, 127789, 0),
(128216, 127789, 0),
(128217, 127789, 0),
(128236, 127789, 0),
(128239, 127789, 0),
(128248, 127789, 0),
(128249, 127789, 0),
(128251, 127789, 0),
(128264, 127789, 0),
(128270, 127789, 0),
(170000, 127801, 0),
(170001, 127801, 0),
(170002, 127801, 0),
(170004, 128066, 0),
(170005, 128066, 0),
(170006, 128066, 0);
