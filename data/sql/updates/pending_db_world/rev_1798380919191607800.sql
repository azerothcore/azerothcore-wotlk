-- Wild Sparrowhawk (To Catch A Sparrowhawk): flee when entering combat and evade when the flee ends
DELETE FROM `creature_text` WHERE `CreatureID` = 22979;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(22979, 0, 0, '%s senses danger and flees.', 16, 0, 100, 0, 0, 0, 20692, 0, 'Wild Sparrowhawk');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 22979 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(22979, 0, 0, 0, 13, 0, 100, 0, 0, 0, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - Target Casting - Flee For Assist'),
(22979, 0, 1, 2, 8, 0, 100, 0, 39810, 0, 0, 0, 0, 0, 134, 39812, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Spellhit \'Sparrowhawk Net\' - Invoker Cast \'Captured Sparrowhawk\''),
(22979, 0, 2, 3, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 47, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Spellhit \'Sparrowhawk Net\' - Set Visibility Off'),
(22979, 0, 3, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 41, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Spellhit \'Sparrowhawk Net\' - Despawn Instant'),
(22979, 0, 4, 5, 0, 0, 100, 1, 0, 0, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - In Combat - Flee For Assist (No Repeat)'),
(22979, 0, 5, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - In Combat - Say Line 0 (No Repeat)'),
(22979, 0, 6, 0, 34, 0, 100, 0, 13, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Movement Inform \'TIMED_FLEEING_MOTION_TYPE\' - Evade');
