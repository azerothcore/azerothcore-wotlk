-- Iron Rune-Smith
DELETE FROM `smart_scripts` WHERE `entryorguid` = 26408 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(26408, 0, 0, 0, 0, 0, 100, 0, 1000, 3000, 33000, 36000, 0, 0, 11, 52701, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune-Smith - In Combat - Cast \'Lightning Charged\' (Phase 1) (No Repeat)'),
(26408, 0, 1, 0, 0, 0, 100, 0, 5000, 8000, 9000, 13000, 0, 0, 11, 52699, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune-Smith - In Combat - Cast \'Smelt Rune\' (Phase 1) (No Repeat)'),
(26408, 0, 2, 0, 6, 0, 100, 513, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune-Smith - On Just Died - Set Event Phase 1 (Phase 1) (No Repeat)'),
(26408, 0, 3, 4, 8, 1, 100, 1, 48046, 0, 0, 0, 0, 0, 11, 48047, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune-Smith - On Spellhit \'Use Camera\' - Cast \'Iron Dwarf Snapshot Credit\' (Phase 1) (No Repeat)'),
(26408, 0, 4, 0, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 41, 2000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune-Smith - On Spellhit \'Use Camera\' - Despawn In 2000 ms (Phase 1) (No Repeat)');

-- Runic Lightning Gunner
DELETE FROM `smart_scripts` WHERE `entryorguid` = 26414 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(26414, 0, 0, 1, 1, 0, 100, 513, 0, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Out of Combat - Disable Combat Movement (No Repeat)'),
(26414, 0, 1, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Out of Combat - Stop Attacking (No Repeat)'),
(26414, 0, 2, 3, 4, 0, 100, 1, 0, 0, 0, 0, 0, 0, 11, 46982, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - On Aggro - Cast \'Lightning Gun Shot\' (No Repeat)'),
(26414, 0, 3, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 23, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - On Aggro - Increment Phase By 1 (No Repeat)'),
(26414, 0, 4, 5, 9, 1, 100, 0, 0, 0, 4000, 6000, 5, 30, 11, 46982, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 5-30 Range - Cast \'Lightning Gun Shot\' (Phase 1)'),
(26414, 0, 5, 0, 61, 1, 100, 0, 0, 0, 0, 0, 0, 0, 40, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 5-30 Range - Set Sheath Ranged (Phase 1)'),
(26414, 0, 6, 7, 9, 1, 100, 512, 0, 0, 0, 0, 25, 80, 21, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 25-80 Range - Enable Combat Movement (Phase 1)'),
(26414, 0, 7, 0, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 20, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 25-80 Range - Start Attacking (Phase 1)'),
(26414, 0, 8, 9, 9, 1, 100, 512, 0, 0, 0, 0, 0, 5, 21, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 0-5 Range - Enable Combat Movement (Phase 1)'),
(26414, 0, 9, 10, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 40, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 0-5 Range - Set Sheath Melee (Phase 1)'),
(26414, 0, 10, 0, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 20, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 0-5 Range - Start Attacking (Phase 1)'),
(26414, 0, 11, 12, 9, 1, 100, 512, 0, 0, 0, 0, 5, 15, 21, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 5-15 Range - Disable Combat Movement (Phase 1)'),
(26414, 0, 12, 0, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - Within 5-15 Range - Stop Attacking (Phase 1)'),
(26414, 0, 13, 0, 7, 0, 100, 1, 0, 0, 0, 0, 0, 0, 40, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - On Evade - Set Sheath Melee (Phase 1)'),
(26414, 0, 14, 0, 6, 0, 100, 513, 0, 0, 0, 0, 0, 0, 22, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - On Just Died - Set Event Phase 3 (Phase 1)'),
(26414, 0, 15, 16, 8, 0, 100, 1, 48046, 0, 0, 0, 0, 0, 11, 48047, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - On Spellhit \'Use Camera\' - Cast \'Iron Dwarf Snapshot Credit\' (No Repeat)'),
(26414, 0, 16, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 41, 2000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Runic Lightning Gunner - On Spellhit \'Use Camera\' - Despawn In 2000 ms (No Repeat)');

-- Iron Rune Overseer
DELETE FROM `smart_scripts` WHERE `entryorguid` = 27177 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(27177, 0, 0, 0, 1, 0, 100, 513, 0, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - Out of Combat - Disable Combat Movement (Phase 1)'),
(27177, 0, 1, 2, 4, 0, 100, 1, 0, 0, 0, 0, 0, 0, 11, 32018, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - On Aggro - Cast \'Call Lightning\' (No Repeat)'),
(27177, 0, 2, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 23, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - On Aggro - Increment Phase By 1 (No Repeat)'),
(27177, 0, 3, 0, 9, 1, 100, 0, 0, 0, 3400, 4800, 0, 30, 11, 32018, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - Within 0-30 Range - Cast \'Call Lightning\' (No Repeat)'),
(27177, 0, 4, 5, 3, 1, 100, 513, 0, 7, 0, 0, 0, 0, 21, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - Between 0-7% Mana - Enable Combat Movement (Phase 1) (No Repeat)'),
(27177, 0, 5, 0, 61, 1, 100, 512, 0, 0, 0, 0, 0, 0, 23, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - Between 0-7% Mana - Increment Phase By 1 (Phase 1) (No Repeat)'),
(27177, 0, 6, 0, 9, 1, 100, 513, 0, 0, 0, 0, 25, 80, 21, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - Within 25-80 Range - Enable Combat Movement (Phase 1) (No Repeat)'),
(27177, 0, 7, 0, 9, 1, 100, 513, 0, 0, 0, 0, 5, 15, 21, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - Within 5-15 Range - Disable Combat Movement (Phase 1) (No Repeat)'),
(27177, 0, 8, 0, 9, 1, 100, 513, 0, 0, 0, 0, 0, 5, 21, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - Within 0-5 Range - Enable Combat Movement (Phase 1) (No Repeat)'),
(27177, 0, 9, 0, 3, 2, 100, 512, 15, 100, 100, 100, 0, 0, 23, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - Between 15-100% Mana - Decrement Phase By 1 (Phase 1) (No Repeat)'),
(27177, 0, 10, 11, 8, 0, 100, 1, 48046, 0, 0, 0, 0, 0, 11, 48047, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - On Spellhit \'Use Camera\' - Cast \'Iron Dwarf Snapshot Credit\' (No Repeat)'),
(27177, 0, 11, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 41, 2000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Overseer - On Spellhit \'Use Camera\' - Despawn In 2000 ms (No Repeat)');
