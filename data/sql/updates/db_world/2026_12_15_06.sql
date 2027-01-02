-- DB update 2026_12_15_05 -> 2026_12_15_06
--
DELETE FROM `creature_text` WHERE `CreatureID` IN (7439, 10738) AND `GroupID` = 0;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(7439, 0, 0, '%s paces back and forth nervously.', 16, 0, 100, 0, 0, 0, 6168, 0, 'Winterfall Shaman'),
(10738, 0, 0, '%s paces back and forth nervously.', 16, 0, 100, 0, 0, 0, 6168, 0, 'High Chief Winterfall');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 10738 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(10738, 0, 0, 0, 1, 0, 100, 0, 4000, 4000, 4000, 4000, 0, 0, 11, 17205, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'High Chief Winterfall - OOC - Cast \'Winterfall Firewater\''),
(10738, 0, 1, 0, 0, 0, 100, 0, 1000, 2000, 8000, 9000, 0, 0, 11, 15793, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'High Chief Winterfall - In Combat - Cast \'Maul\''),
(10738, 0, 2, 0, 0, 0, 100, 0, 6000, 7000, 14000, 17000, 0, 0, 11, 12548, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'High Chief Winterfall - In Combat - Cast \'Frost Shock\''),
(10738, 0, 3, 4, 34, 0, 100, 0, 2, 3, 423150, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'High Chief Winterfall - On Reached Point 3 - Say Line 0'),
(10738, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 11, 7439, 10, 1, 0, 0, 0, 0, 0, 'High Chief Winterfall - On Reached Point 3 - Say Line 0 (Winterfall Shaman)'),
(10738, 0, 5, 6, 34, 0, 100, 0, 2, 1, 423150, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'High Chief Winterfall - On Reached Point 1 - Say Line 0'),
(10738, 0, 6, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 11, 7439, 10, 1, 0, 0, 0, 0, 0, 'High Chief Winterfall - On Reached Point 1 - Say Line 0 (Winterfall Shaman)');
