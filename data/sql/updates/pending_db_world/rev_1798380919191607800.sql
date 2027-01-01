-- Wild Sparrowhawk (To Catch A Sparrowhawk): never attack, flee in combat and evade when the flee ends
DELETE FROM `creature_text` WHERE `CreatureID` = 22979;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(22979, 0, 0, '%s senses danger and flees.', 16, 0, 100, 0, 0, 0, 20692, 0, 'Wild Sparrowhawk');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 22979 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(22979, 0, 1, 2, 8, 0, 100, 0, 39810, 0, 0, 0, 0, 0, 134, 39812, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Spellhit \'Sparrowhawk Net\' - Invoker Cast \'Captured Sparrowhawk\''),
(22979, 0, 2, 3, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 47, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Spellhit \'Sparrowhawk Net\' - Set Visibility Off'),
(22979, 0, 3, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 41, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Spellhit \'Sparrowhawk Net\' - Despawn Instant'),
(22979, 0, 4, 0, 25, 0, 100, 0, 0, 0, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Reset - Disable Auto Attack'),
(22979, 0, 5, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Aggro - Set Event Phase 1'),
(22979, 0, 6, 0, 0, 1, 100, 0, 0, 0, 250, 250, 0, 0, 223, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - In Combat - Do Action ID 1 (Phase 1)'),
(22979, 0, 7, 0, 72, 1, 100, 0, 1, 0, 0, 0, 0, 0, 11, 31365, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Action 1 Done - Cast \'Self Fear\' (Phase 1)'),
(22979, 0, 8, 9, 72, 1, 100, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Action 1 Done - Say Line 0 (Phase 1)'),
(22979, 0, 9, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Action 1 Done - Set Event Phase 2 (Phase 1)'),
(22979, 0, 10, 0, 0, 2, 100, 0, 12500, 12500, 12500, 12500, 0, 0, 223, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - In Combat - Do Action ID 2 (Phase 2)'),
(22979, 0, 11, 0, 72, 2, 100, 0, 2, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Action 2 Done - Evade (Phase 2)'),
(22979, 0, 12, 13, 72, 2, 100, 0, 2, 0, 0, 0, 0, 0, 28, 31365, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Action 2 Done - Remove Aura \'Self Fear\' (Phase 2)'),
(22979, 0, 13, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wild Sparrowhawk - On Action 2 Done - Set Event Phase 1 (Phase 2)');

-- Checked through an action: a timed event with failed conditions is only retried after 5 seconds
-- 3080 = UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED, 128 = UNIT_STATE_FLEEING, 3208 = all four
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 22979 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 8, 22979, 0, 0, 21, 1, 3208, 0, 0, 1, 0, 0, '', 'Wild Sparrowhawk - Only flee if not stunned, rooted, confused or fleeing'),
(22, 8, 22979, 0, 0, 102, 1, 92, 0, 0, 1, 0, 0, '', 'Wild Sparrowhawk - Only flee without an aura that prevents fleeing'),
(22, 9, 22979, 0, 0, 1, 1, 31365, 0, 0, 0, 0, 0, '', 'Wild Sparrowhawk - Only say line 0 with aura \'Self Fear\''),
(22, 12, 22979, 0, 0, 21, 1, 3080, 0, 0, 1, 0, 0, '', 'Wild Sparrowhawk - Only evade if not stunned, rooted or confused'),
(22, 13, 22979, 0, 0, 21, 1, 3080, 0, 0, 0, 0, 0, '', 'Wild Sparrowhawk - Only prepare the next flee if stunned, rooted or confused');

-- Fly-only creatures get no ground path, and fleeing rejects the straight line they get instead, so they stand still
-- Sniffed sparrowhawks follow the terrain without any flying, hover or gravity flag
UPDATE `creature_template_movement` SET `Ground` = 1, `Flight` = 0 WHERE `CreatureId` = 22979;

-- Sniffed sparrowhawks wander around their spawn points
UPDATE `creature` SET `wander_distance` = 15, `MovementType` = 1 WHERE `guid` BETWEEN 90500 AND 90504 AND `id` = 22979;

-- This spawn hovered 17.7 yards above the ground (228.11), out of reach of the ground path
UPDATE `creature` SET `position_z` = 228.11 WHERE `guid` = 90500 AND `id` = 22979;
