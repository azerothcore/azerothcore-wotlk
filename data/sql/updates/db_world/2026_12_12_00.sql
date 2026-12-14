-- DB update 2026_12_10_01 -> 2026_12_12_00
-- The Black Knight's Fall (13664): The Black Knight (33785) is attackable right after being summoned
-- and can be killed before his on-foot phase starts. He also evaded in phase 2 once he went 16 s without
-- taking damage, because his leash home position was still Squire Cavin's summon spot, out of leash range.

-- Spawn line: "Enough of this insolence! Prepare to die!" (a say in the sniff)
DELETE FROM `creature_text` WHERE `CreatureID` = 33785 AND `GroupID` = 2;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(33785, 2, 0, 'Enough of this insolence! Prepare to die!', 12, 0, 100, 0, 0, 0, 33807, 0, 'The Black Knight - On reaching the ring - Say');

-- Reaching the ring after spawn starts actionlist 3378502; walking back to it in phase 2 starts 3378503
DELETE FROM `smart_scripts` WHERE `entryorguid` = 33785 AND `source_type` = 0 AND `id` IN (10, 11);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(33785, 0, 10, 0, 34, 0, 100, 0, 8, 1, 0, 0, 0, 0, 80, 3378502, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Reached Point 1 - Run Script'),
(33785, 0, 11, 0, 34, 0, 100, 0, 8, 2, 0, 0, 0, 0, 80, 3378503, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Reached Point 2 - Run Script');

-- Phase 2 (25% health) stays passive like TrinityCore and walks back to the ring before attacking; spawn (3378501) and ring arrival (3378502) follow the sniff
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (3378500, 3378501, 3378502, 3378503) AND `source_type` = 9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(3378500, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Reactstate Passive'),
(3378500, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Say Line 0'),
(3378500, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 43, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Dismount'),
(3378500, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 51, 0, 0, 0, 0, 0, 0, 19, 33782, 30, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Kill Player Mount'),
(3378500, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 64505, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Cast Dark Shield'),
(3378500, 9, 5, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Event Phase 0'),
(3378500, 9, 6, 0, 0, 0, 100, 0, 6000, 6000, 0, 0, 0, 0, 11, 64490, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Cast Black Knight Transform'),
(3378500, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 25840, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Cast Full Heal'),
(3378500, 9, 8, 0, 0, 0, 100, 0, 1000, 1000, 0, 0, 0, 0, 11, 64498, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Cast Increase Max Health'),
(3378500, 9, 9, 0, 0, 0, 100, 0, 1000, 1000, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Say Line 1'),
(3378500, 9, 10, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 2, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 8420.239, 968.177, 544.675, 0, 'The Black Knight - On Script - Move To Point 2'),
(3378501, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Flags Immune To Players & NPCs'),
(3378501, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 42, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Invincibility HP 1'),
(3378501, 9, 2, 0, 0, 0, 100, 0, 3000, 3000, 0, 0, 0, 0, 69, 1, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 8426.15, 962.308, 544.675, 6.27371, 'The Black Knight - On Script - Move To Point 1'),
(3378502, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 101, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Home Position'),
(3378502, 9, 1, 0, 0, 0, 100, 0, 3000, 3000, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Say Line 2'),
(3378502, 9, 2, 0, 0, 0, 100, 0, 3000, 3000, 0, 0, 0, 0, 19, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Remove Flags Immune To Players & NPCs'),
(3378502, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 19, 33782, 25, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Start Attack'),
(3378503, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Reactstate Aggressive'),
(3378503, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 42, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Remove Invincibility'),
(3378503, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 21, 15, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Start Attack');
