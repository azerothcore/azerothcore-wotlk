-- DB update 2026_12_30_03 -> 2026_12_30_04
-- Statue of Queen Azshara (181964): the statue itself summons Atoph the Bloodcursed (17715), so it learns of his death or despawn
DELETE FROM `event_scripts` WHERE `id` = 11027;

DELETE FROM `smart_scripts` WHERE `entryorguid` = 181964 AND `source_type` = 1;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 18196400 AND `source_type` = 9;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 17715 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(181964, 1, 0, 1, 70, 0, 100, 0, 2, 0, 0, 0, 0, 0, 105, 16, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Statue of Queen Azshara - On Gameobject State Changed - Add Gameobject Flags Not Selectable'),
(181964, 1, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 18196400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Statue of Queen Azshara - On Gameobject State Changed - Run Script'),
(181964, 1, 2, 4, 82, 0, 100, 0, 17715, 0, 0, 0, 0, 0, 106, 16, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Statue of Queen Azshara - On Summon Atoph the Bloodcursed Dies - Remove Gameobject Flags Not Selectable'),
(181964, 1, 3, 4, 35, 0, 100, 0, 17715, 0, 0, 0, 0, 0, 106, 16, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Statue of Queen Azshara - On Summon Atoph the Bloodcursed Despawned - Remove Gameobject Flags Not Selectable'),
(181964, 1, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 0, 1, 0, 0, 0, 13, 181965, 0, 30, 0, 0, 0, 0, 0, 'Statue of Queen Azshara - On Summon Atoph the Bloodcursed Dies or Despawned - Remove Statue Fires From World'),
(18196400, 9, 0, 0, 0, 0, 100, 0, 2000, 2000, 0, 0, 0, 0, 50, 181965, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, -1943.62, -12878.9, 88.3187, 3.8366, 'Statue of Queen Azshara - Actionlist - Summon Gameobject \'Statue Fire\''),
(18196400, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 50, 181965, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, -1945.27, -12881.7, 91.1005, 3.73761, 'Statue of Queen Azshara - Actionlist - Summon Gameobject \'Statue Fire\''),
(18196400, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 50, 181965, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, -1944.73, -12887.7, 88.1748, 2.81869, 'Statue of Queen Azshara - Actionlist - Summon Gameobject \'Statue Fire\''),
(18196400, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 50, 181965, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, -1951.88, -12881.8, 88.8753, 0.304646, 'Statue of Queen Azshara - Actionlist - Summon Gameobject \'Statue Fire\''),
(18196400, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 50, 181965, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, -1944.95, -12882.5, 99.2512, 4.0282, 'Statue of Queen Azshara - Actionlist - Summon Gameobject \'Statue Fire\''),
(18196400, 9, 5, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 17715, 1, 60000, 0, 0, 0, 8, 0, 0, 0, 0, -1896.13, -12861.1, 87.1412, 3.5412, 'Statue of Queen Azshara - Actionlist - Summon Creature \'Atoph the Bloodcursed\''),
(17715, 0, 0, 1, 63, 0, 100, 512, 0, 0, 0, 0, 0, 0, 46, 30, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Atoph the Bloodcursed - On Just Created - Move Forward 30 Yards'),
(17715, 0, 1, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 1, 0, 4000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Atoph the Bloodcursed - On Just Created - Say Line 0'),
(17715, 0, 2, 0, 6, 0, 100, 512, 0, 0, 0, 0, 0, 0, 41, 30000, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Atoph the Bloodcursed - On Just Died - Despawn In 30000 ms');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 181964 AND `SourceId` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 4, 181964, 1, 0, 36, 0, 0, 0, 0, 0, 0, 0, '', 'Statue of Queen Azshara - Unlock on despawn only if Atoph the Bloodcursed is alive');
