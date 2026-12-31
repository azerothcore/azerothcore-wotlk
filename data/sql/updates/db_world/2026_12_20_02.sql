-- DB update 2026_12_20_01 -> 2026_12_20_02
-- Black Blood of Draenor: at 25% health, run to an idle full-health Black Blood, which becomes a Draenor Blood Terror
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 23286;

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 23286) AND (`source_type` = 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(23286, 0, 0, 0, 2, 0, 100, 1, 0, 25, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 11, 23286, 30, 1, 0, 0, 0, 0, 0, 'Black Blood of Draenor - Between 0-25% Health - Set Data 1 1 (No Repeat)'),
(23286, 0, 1, 0, 38, 0, 100, 0, 1, 1, 0, 0, 0, 0, 45, 2, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Blood of Draenor - On Data Set 1 1 - Set Data 2 1'),
(23286, 0, 2, 3, 38, 0, 100, 1, 2, 1, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Blood of Draenor - On Data Set 2 1 - Store Targetlist (No Repeat)'),
(23286, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Blood of Draenor - On Link - Disable Combat Movement'),
(23286, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 0, 1, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Black Blood of Draenor - On Link - Move To Stored'),
(23286, 0, 5, 6, 34, 0, 100, 0, 8, 1, 0, 0, 0, 0, 45, 3, 1, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Black Blood of Draenor - On Reached Point 1 - Set Data 3 1 (Stored)'),
(23286, 0, 6, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 21, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Blood of Draenor - On Link - Enable Combat Movement'),
(23286, 0, 7, 8, 38, 0, 100, 0, 3, 1, 0, 0, 0, 0, 45, 4, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Blood of Draenor - On Data Set 3 1 - Set Data 4 1'),
(23286, 0, 8, 9, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 36, 23290, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Blood of Draenor - On Link - Update Template To \'Draenor Blood Terror\''),
(23286, 0, 9, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 142, 100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Blood of Draenor - On Link - Set Health 100%'),
(23286, 0, 10, 0, 38, 0, 100, 0, 4, 1, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Blood of Draenor - On Data Set 4 1 - Despawn Instant'),
(23286, 0, 11, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 21, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Black Blood of Draenor - On Reset - Enable Combat Movement');

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 22) AND (`SourceEntry` = 23286) AND (`SourceId` = 0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, 23286, 0, 0, 31, 1, 3, 23286, 0, 0, 0, 0, '', 'Black Blood of Draenor - Event 0: self is Black Blood of Draenor'),
(22, 2, 23286, 0, 0, 106, 1, 0, 0, 0, 1, 0, 0, '', 'Black Blood of Draenor - Event 1: self not in combat'),
(22, 2, 23286, 0, 0, 38, 1, 100, 0, 0, 0, 0, 0, '', 'Black Blood of Draenor - Event 1: self at 100% health'),
(22, 8, 23286, 0, 0, 36, 1, 0, 0, 0, 0, 0, 0, '', 'Black Blood of Draenor - Event 7: self alive'),
(22, 8, 23286, 0, 0, 31, 1, 3, 23286, 0, 0, 0, 0, '', 'Black Blood of Draenor - Event 7: self is Black Blood of Draenor'),
(22, 8, 23286, 0, 0, 35, 1, 0, 10, 4, 0, 0, 0, '', 'Black Blood of Draenor - Event 7: within 10 yards of the invoker');
