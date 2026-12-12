-- DB update 2026_12_12_03 -> 2026_12_12_04
-- Chicken: replace npc_chicken_cluck with SmartAI
UPDATE `creature_template` SET `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` = 620;

DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 620);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(620, 0, 0, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 2, 31, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chicken - On Reset - Set Faction 31'),
(620, 0, 1, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 83, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chicken - On Reset - Remove Npc Flag Questgiver'),
(620, 0, 2, 4, 22, 0, 4, 0, 22, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chicken - On Received Emote \'Chicken\' (Quest \'Cluck!\' None) - Say Line 0'),
(620, 0, 3, 4, 22, 0, 100, 0, 21, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chicken - On Received Emote \'Cheer\' (Quest \'Cluck!\' Complete) - Say Line 2'),
(620, 0, 4, 5, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 82, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chicken - On Link - Add Npc Flag Questgiver'),
(620, 0, 5, 6, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chicken - On Link - Set Faction 35'),
(620, 0, 6, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chicken - On Link - Set Event Phase 1'),
(620, 0, 7, 8, 60, 1, 100, 0, 120000, 120000, 120000, 120000, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chicken - Every 120 Seconds (Phase 1) - Evade'),
(620, 0, 8, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 78, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chicken - On Link - Call Script Reset'),
(620, 0, 9, 0, 19, 0, 100, 0, 3861, 0, 0, 0, 0, 0, 78, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chicken - On Quest \'Cluck!\' Taken - Call Script Reset'),
(620, 0, 10, 0, 20, 0, 100, 0, 3861, 0, 0, 0, 0, 0, 78, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Chicken - On Quest \'Cluck!\' Rewarded - Call Script Reset');

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 22) AND (`SourceEntry` = 620) AND (`SourceId` = 0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 3, 620, 0, 0, 14, 0, 3861, 0, 0, 0, 0, 0, '', 'Chicken - Group 0: Action invoker has no quest \'Cluck!\''),
(22, 4, 620, 0, 0, 28, 0, 3861, 0, 0, 0, 0, 0, '', 'Chicken - Group 0: Action invoker has quest \'Cluck!\' complete but not rewarded');
