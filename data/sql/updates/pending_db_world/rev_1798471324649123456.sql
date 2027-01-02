-- --------------------------------------------------------------------------------------------
-- Icecrown (Northrend, map 571)
-- Not-So-Honorable Combat (Quest 13137): Possessed Iskalder, Vardmadra and Lady Nightswood
-- NPC Updates, summons, waypoints, etc
-- -------------------------------------------
-- Battlescar Signal Fire (Entry 193024, GUID 42853)
DELETE FROM `event_scripts` WHERE (`id` = 20069);

DELETE FROM `event_script_names` WHERE (`Id` = 20069);
INSERT INTO `event_script_names` (`Id`, `ScriptName`) VALUES
(20069, 'SmartEventTrigger');

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 20069) AND (`source_type` = 3);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(20069, 3, 0, 0, 87, 0, 100, 0, 716, 0, 0, 0, 0, 0, 12, 30924, 1, 180000, 0, 0, 2, 8, 0, 0, 0, 0, 7229.436, 3642.27, 809.01746, 0, 'Battlescar Signal Fire - On Event 20069 (716ms) - Summon Creature \'Possessed Iskalder\'');
-- Possessed Iskalder (Entry 30924)
UPDATE `creature_template` SET `VerifiedBuild` = 46368 WHERE (`entry` = 30924);
UPDATE `creature_template_model` SET `VerifiedBuild` = 46368 WHERE (`CreatureID` = 30924) AND (`Idx` = 0);

UPDATE `creature_template_addon` SET `auras` = '' WHERE (`entry` = 30924);

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 30924) AND (`source_type` = 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(30924, 0, 0, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 58102, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - On Just Summoned - Cast \'Possession\''),
(30924, 0, 1, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - On Just Summoned - Say Line 0'),
(30924, 0, 2, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 3092400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - On Just Summoned - Run Script'),
(30924, 0, 3, 0, 0, 0, 100, 0, 0, 11300, 25000, 25000, 0, 0, 11, 60121, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - In Combat - Cast \'Ancient Curse\''),
(30924, 0, 4, 0, 0, 0, 100, 0, 6500, 13000, 14500, 16700, 0, 0, 11, 15496, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - In Combat - Cast \'Cleave\''),
(30924, 0, 5, 0, 0, 0, 100, 0, 9700, 21100, 11200, 15800, 0, 0, 11, 57846, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - In Combat - Cast \'Heroic Strike\''),
(30924, 0, 6, 0, 6, 2, 100, 0, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - On Just Died - Do Action ID 1 (Vardmadra)'),
(30924, 0, 7, 8, 7, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 2, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - On Evade - Do Action ID 2 (Vardmadra)'),
(30924, 0, 8, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - On Link - Despawn Instant'),
(30924, 0, 9, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - On Just Summoned - Set Event Phase 1'),
(30924, 0, 10, 0, 6, 1, 100, 0, 0, 0, 0, 0, 0, 0, 12, 30945, 3, 600000, 0, 0, 0, 8, 0, 0, 0, 0, 7175.035, 3642.1997, 854.94275, 0.154008, 'Possessed Iskalder - On Just Died - Summon Creature \'Vardmadra\' (Phase 1)'),
(30924, 0, 11, 0, 17, 0, 100, 0, 30945, 0, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - On Summoned Unit \'Vardmadra\' - Store Target'),
(30924, 0, 12, 0, 35, 0, 100, 0, 30945, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - On Summoned Unit \'Vardmadra\' Despawned - Set Event Phase 1'),
(30924, 0, 13, 8, 1, 0, 100, 1, 175000, 175000, 0, 0, 0, 0, 223, 2, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - Out of Combat - Do Action ID 2 (Vardmadra) (No Repeat)'),
(30924, 0, 14, 0, 9, 0, 100, 0, 13000, 13000, 45000, 45000, 8, 25, 11, 60108, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - Within 8-25 Range - Cast \'Heroic Leap\'');

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 3092400) AND (`source_type` = 9);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(3092400, 9, 0, 0, 0, 0, 100, 0, 4422, 4422, 0, 0, 0, 0, 19, 256, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - Actionlist - Remove Flag Immune To Players'),
(3092400, 9, 1, 0, 0, 0, 100, 0, 1631, 1631, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Possessed Iskalder - Actionlist - Set Event Phase 2'),
(3092400, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 30945, 3, 600000, 0, 0, 0, 8, 0, 0, 0, 0, 7175.035, 3642.1997, 854.94275, 0.154008, 'Possessed Iskalder - Actionlist - Summon Creature \'Vardmadra\'');
-- Vardmadra (Entry 30945)
UPDATE `creature_template` SET `VerifiedBuild` = 46368 WHERE (`entry` = 30945);
UPDATE `creature_template_model` SET `VerifiedBuild` = 46368 WHERE (`CreatureID` = 30945) AND (`Idx` = 0);

UPDATE `creature_text` SET `Sound` = 13825 WHERE (`CreatureID` = 30945) AND (`GroupID` = 3) AND (`ID` = 0);

DELETE FROM `creature_text` WHERE (`CreatureID` = 30945) AND (`GroupID` = 5);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(30945, 5, 0, 'Very well. Finish these lesser beings and let us be about our business.', 14, 0, 100, 457, 0, 13824, 31529, 0, 'Vardmadra');

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 30945) AND (`source_type` = 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(30945, 0, 0, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 3094501, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Just Summoned - Start Path 3094501'),
(30945, 0, 1, 0, 109, 1, 100, 0, 0, 3094501, 0, 0, 0, 0, 1, 0, 5000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Path 3094501 Finished - Say Line 0 (Phase 1)'),
(30945, 0, 2, 0, 72, 4, 100, 0, 1, 0, 0, 0, 0, 0, 80, 3094500, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Action 1 Done - Run Script (Phase 3)'),
(30945, 0, 3, 0, 72, 0, 100, 0, 3, 0, 0, 0, 0, 0, 80, 3094501, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Action 3 Done - Run Script'),
(30945, 0, 4, 0, 8, 0, 100, 0, 25745, 0, 0, 0, 0, 0, 80, 3094502, 2, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Spellhit \'Possession\' - Run Script'),
(30945, 0, 5, 0, 109, 0, 100, 0, 0, 3094503, 0, 0, 0, 0, 41, 400, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Path 3094503 Finished - Despawn In 400 ms'),
(30945, 0, 6, 0, 72, 0, 100, 0, 2, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Action 2 Done - Despawn Instant'),
(30945, 0, 7, 0, 52, 4, 100, 0, 0, 30945, 0, 0, 0, 0, 1, 5, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Text 0 Over - Say Line 5 (Phase 3)'),
(30945, 0, 8, 0, 34, 2, 100, 0, 8, 2, 0, 0, 0, 0, 67, 1, 290, 470, 0, 0, 100, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Point 2 Reached - Create Timed Event (Phase 2)'),
(30945, 0, 9, 0, 109, 0, 100, 0, 0, 3094501, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Path 3094501 Finished - Set Orientation Summoner'),
(30945, 0, 10, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Just Summoned - Set Event Phase 1 (Possessed Iskalder Alive)'),
(30945, 0, 11, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Just Summoned - Set Event Phase 2 (Possessed Iskalder Dead)'),
(30945, 0, 12, 0, 109, 2, 100, 0, 0, 3094501, 0, 0, 0, 0, 80, 3094500, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Path 3094501 Finished - Run Script (Phase 2)'),
(30945, 0, 13, 0, 34, 0, 100, 0, 8, 1, 0, 0, 0, 0, 80, 3094503, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Point 1 Reached - Run Script'),
(30945, 0, 14, 0, 109, 1, 100, 0, 0, 3094501, 0, 0, 0, 0, 22, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Path 3094501 Finished - Set Event Phase 3 (Phase 1)'),
(30945, 0, 15, 0, 72, 1, 100, 0, 1, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Action 1 Done - Set Event Phase 2 (Phase 1)'),
(30945, 0, 16, 0, 59, 2, 100, 0, 1, 0, 0, 0, 0, 0, 87, 3094504, 3094505, 3094506, 3094507, 3094508, 3094509, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - On Timed Event 1 Triggered - Run Random Script (Phase 2)');

DELETE FROM `smart_scripts` WHERE (`entryorguid` BETWEEN 3094500 AND 3094509) AND (`source_type` = 9);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(3094500, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Set Event Phase 2'),
(3094500, 9, 1, 0, 0, 0, 100, 0, 2850, 2850, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Say Line 1'),
(3094500, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Set Run On'),
(3094500, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, -6.3113, 0.5562, 4.8849, 0, 'Vardmadra - Actionlist - Move To Point 1 (Possessed Iskalder\'s Corpse)'),
(3094501, 9, 0, 0, 0, 0, 100, 0, 100, 100, 0, 0, 0, 0, 1, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Say Line 3'),
(3094501, 9, 1, 0, 0, 0, 100, 0, 200, 200, 0, 0, 0, 0, 67, 1, 100, 100, 0, 0, 100, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Create Timed Event'),
(3094502, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Set Event Phase 4'),
(3094502, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 4, 0, 1, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Say Line 4 (Invoker)'),
(3094502, 9, 2, 0, 0, 0, 100, 0, 3282, 3282, 0, 0, 0, 0, 232, 3094503, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Start Path 3094503'),
(3094503, 9, 0, 0, 0, 0, 100, 0, 824, 824, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Set Orientation Summoner'),
(3094503, 9, 1, 0, 0, 0, 100, 0, 1656, 1656, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Say Line 2'),
(3094503, 9, 2, 0, 0, 0, 100, 0, 3240, 3240, 0, 0, 0, 0, 11, 25715, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Cast \'Not-So-Honorable Combat: Summon Lady Nightswood\'s Moveto Target Bunny\''),
(3094503, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 25727, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Cast \'Not-So-Honorable Combat: Summon Lady Nightswood\''),
(3094503, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 28, 58102, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Vardmadra - Actionlist - Remove Aura \'Possession\' (Summoner)'),
(3094504, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 4.8, 0, 0, 0, 'Vardmadra - Actionlist - Move To Point 2 (Self Offset, 4.8 yd)'),
(3094505, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 4.8, 8.3138, 0, 0, 'Vardmadra - Actionlist - Move To Point 2 (Self Offset, 9.6 yd)'),
(3094506, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, -6.25, 10.8253, 0, 0, 'Vardmadra - Actionlist - Move To Point 2 (Self Offset, 12.5 yd)'),
(3094507, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, -6.4, 0, 0, 0, 'Vardmadra - Actionlist - Move To Point 2 (Self Offset, 6.4 yd)'),
(3094508, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, -4.25, -7.3612, 0, 0, 'Vardmadra - Actionlist - Move To Point 2 (Self Offset, 8.5 yd)'),
(3094509, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 6.95, -12.0378, 0, 0, 'Vardmadra - Actionlist - Move To Point 2 (Self Offset, 13.9 yd)');

DELETE FROM `waypoint_data` WHERE (`id` IN (3094501, 3094502, 3094503));
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(3094501, 1, 7192.8506, 3644.9653, 842.15234, NULL, 0, 0, 1, 1, 0, 100, 0),
(3094501, 2, 7206.3696, 3649.0457, 824.20764, NULL, 0, 0, 1, 1, 0, 100, 0),
(3094503, 1, 7252.2563, 3635.3394, 818.6564, NULL, 10.41666, 0, 1, 1, 0, 100, 0),
(3094503, 2, 7293.499, 3616.164, 818.6564, NULL, 10.41666, 0, 1, 1, 0, 100, 0),
(3094503, 3, 7321.106, 3605.053, 803.68445, NULL, 10.41666, 0, 1, 1, 0, 100, 0),
(3094503, 4, 7367.3306, 3588.9036, 771.3236, NULL, 10.41666, 0, 1, 1, 0, 100, 0);
-- Lady Nightswood (Entry 30955)
UPDATE `creature_template` SET `unit_flags` = `unit_flags` | 33536, `unit_flags2` = `unit_flags2` | 32, `VerifiedBuild` = 46368 WHERE (`entry` = 30955);
UPDATE `creature_template_model` SET `VerifiedBuild` = 46368 WHERE (`CreatureID` = 30955) AND (`Idx` = 0);

UPDATE `creature_text` SET `Emote` = 0, `Sound` = 1168 WHERE (`CreatureID` = 30955) AND (`GroupID` = 0) AND (`ID` = 0);

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 30955) AND (`source_type` = 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(30955, 0, 0, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 3095500, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - On Just Summoned - Run Script');

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 3095500) AND (`source_type` = 9);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(3095500, 9, 0, 0, 0, 0, 100, 0, 1605, 1605, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - Actionlist - Set Run Off'),
(3095500, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 9, 0, 'Lady Nightswood - Actionlist - Move To Point 1 (Self Z + 9)'),
(3095500, 9, 2, 0, 0, 0, 100, 0, 3259, 3259, 0, 0, 0, 0, 212, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - Actionlist - Stop Motion'),
(3095500, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - Actionlist - Set Orientation Summoner'),
(3095500, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - Actionlist - Say Line 0 (Summoner)'),
(3095500, 9, 5, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 223, 3, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - Actionlist - Do Action ID 3 (Summoner)'),
(3095500, 9, 6, 0, 0, 0, 100, 0, 3234, 3234, 0, 0, 0, 0, 136, 1, 1, 7142857, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - Actionlist - Set Run Speed To 12'),
(3095500, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - Actionlist - Set Run On'),
(3095500, 9, 8, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 2, 0, 0, 1, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - Actionlist - Move To Point 2 (4 yd from Summoner)'),
(3095500, 9, 9, 0, 0, 0, 100, 0, 360, 360, 0, 0, 0, 0, 69, 3, 0, 0, 1, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - Actionlist - Move To Point 3 (4 yd from Summoner)'),
(3095500, 9, 10, 0, 0, 0, 100, 0, 40, 1240, 0, 0, 0, 0, 11, 25745, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - Actionlist - Cast \'Possession\''),
(3095500, 9, 11, 0, 0, 0, 100, 0, 226, 226, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood - Actionlist - Despawn Instant');
-- Lady Nightswood's Moveto Target Bunny (Entry 30959)
UPDATE `creature_template` SET `unit_flags` = `unit_flags` | 33555200, `VerifiedBuild` = 46368 WHERE (`entry` = 30959);
UPDATE `creature_template_model` SET `CreatureDisplayID` = 1126, `Probability` = 0, `VerifiedBuild` = 46368 WHERE (`CreatureID` = 30959) AND (`Idx` = 0);
UPDATE `creature_template_model` SET `VerifiedBuild` = 46368 WHERE (`CreatureID` = 30959) AND (`Idx` = 1);

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 30959) AND (`source_type` = 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(30959, 0, 0, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 8098, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Nightswood\'s Moveto Target Bunny - On Just Summoned - Despawn In 8098 ms');

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 3095900) AND (`source_type` = 9);
-- Spells: Not-So-Honorable Combat summons (25715, 25727) and Possession (25745)
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13) AND (`SourceGroup` = 1) AND (`SourceEntry` IN (25715, 25727, 25745));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 25715, 0, 0, 31, 0, 3, 30924, 0, 0, 0, 0, '', 'Not-So-Honorable Combat: Summon Lady Nightswood\'s Moveto Target Bunny - Target Possessed Iskalder'),
(13, 1, 25727, 0, 0, 31, 0, 3, 30924, 0, 0, 0, 0, '', 'Not-So-Honorable Combat: Summon Lady Nightswood - Target Possessed Iskalder'),
(13, 1, 25745, 0, 0, 31, 0, 3, 30945, 0, 0, 0, 0, '', 'Possession - Target Vardmadra');
DELETE FROM `spell_script_names` WHERE (`spell_id` IN (25715, 25727, 25745));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(25715, 'spell_not_so_honorable_combat_summon_bunny'),
(25727, 'spell_not_so_honorable_combat_summon_lady_nightswood'),
(25745, 'spell_not_so_honorable_combat_possession');
-- Vardmadra (Entry 30945): event phase from her summoner's state when she spawns
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 22) AND (`SourceEntry` = 30945) AND (`SourceId` = 0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 11, 30945, 0, 0, 36, 0, 0, 0, 0, 0, 0, 0, '', 'Vardmadra - Set Event Phase 1 only if her summoner is alive'),
(22, 12, 30945, 0, 0, 36, 0, 0, 0, 0, 1, 0, 0, '', 'Vardmadra - Set Event Phase 2 only if her summoner is dead');
