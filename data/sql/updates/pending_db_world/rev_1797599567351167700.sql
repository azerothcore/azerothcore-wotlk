-- Iron Rune-Smith
DELETE FROM `smart_scripts` WHERE `entryorguid` = 26408 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(26408, 0, 0, 0, 0, 0, 100, 0, 1000, 3000, 33000, 36000, 0, 0, 11, 52701, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune-Smith - In Combat - Cast \'Lightning Charged\''),
(26408, 0, 1, 0, 0, 0, 100, 0, 5000, 8000, 9000, 13000, 0, 0, 11, 52699, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune-Smith - In Combat - Cast \'Smelt Rune\''),
(26408, 0, 2, 0, 6, 0, 100, 513, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune-Smith - On Just Died - Set Event Phase 1 (No Repeat)'),
(26408, 0, 3, 0, 8, 1, 100, 1, 48046, 0, 0, 0, 0, 0, 11, 48047, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune-Smith - On Spellhit \'Use Camera\' - Cast \'Iron Dwarf Snapshot Credit\' (Phase 1) (No Repeat)');

-- Rune-Smith Durar
DELETE FROM `smart_scripts` WHERE `entryorguid` = 26409 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(26409, 0, 0, 0, 0, 0, 100, 0, 1000, 3000, 33000, 36000, 0, 0, 11, 52710, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Rune-Smith Durar - In Combat - Cast \'Lightning Charged\''),
(26409, 0, 1, 0, 8, 0, 100, 1, 48046, 0, 0, 0, 0, 0, 11, 48047, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Rune-Smith Durar - On Spellhit \'Use Camera\' - Cast \'Iron Dwarf Snapshot Credit\' (No Repeat)');

-- Rune-Smith Kathorn
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 26410;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 26410 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(26410, 0, 0, 0, 8, 0, 100, 1, 48046, 0, 0, 0, 0, 0, 11, 48047, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Rune-Smith Kathorn - On Spellhit \'Use Camera\' - Cast \'Iron Dwarf Snapshot Credit\' (No Repeat)');

-- Runic Lightning Gunner
DELETE FROM `smart_scripts` WHERE `entryorguid` = 26414 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(26414, 0, 0, 1, 9, 0, 100, 0, 0, 0, 4000, 6000, 5, 80, 11, 46982, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 5-80 Range - Cast \'Lightning Gun Shot\''),
(26414, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 40, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 5-80 Range - Set Sheath Ranged'),
(26414, 0, 2, 0, 9, 0, 100, 513, 0, 0, 0, 0, 0, 5, 40, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 0-5 Range - Set Sheath Melee (No Repeat)'),
(26414, 0, 3, 0, 7, 0, 100, 1, 0, 0, 0, 0, 0, 0, 40, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - On Evade - Set Sheath Melee (No Repeat)'),
(26414, 0, 4, 0, 8, 0, 100, 1, 48046, 0, 0, 0, 0, 0, 11, 48047, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - On Spellhit \'Use Camera\' - Cast \'Iron Dwarf Snapshot Credit\' (No Repeat)');

-- Iron Rune Overseer
DELETE FROM `smart_scripts` WHERE `entryorguid` = 27177 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(27177, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 32018, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - In Combat - Cast \'Call Lightning\''),
(27177, 0, 1, 0, 8, 0, 100, 1, 48046, 0, 0, 0, 0, 0, 11, 48047, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - On Spellhit \'Use Camera\' - Cast \'Iron Dwarf Snapshot Credit\' (No Repeat)');

-- Use Camera also works on Rune-Smith Durar and Rune-Smith Kathorn
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 17 AND `SourceGroup` = 0 AND `SourceEntry` = 48046 AND `SourceId` = 0 AND `ElseGroup` IN (3, 4);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(17, 0, 48046, 0, 3, 31, 1, 3, 26409, 0, 0, 0, 0, '', 'Use Camera targets Rune-Smith Durar'),
(17, 0, 48046, 0, 3, 36, 1, 0, 0, 0, 1, 0, 0, '', 'Target must be dead'),
(17, 0, 48046, 0, 4, 31, 1, 3, 26410, 0, 0, 0, 0, '', 'Use Camera targets Rune-Smith Kathorn'),
(17, 0, 48046, 0, 4, 36, 1, 0, 0, 0, 1, 0, 0, '', 'Target must be dead');
