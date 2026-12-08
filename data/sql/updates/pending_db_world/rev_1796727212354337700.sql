-- The Black Knight's Fall (13664): The Black Knight (33785) is attackable right after being summoned
-- and can be killed before his on-foot phase starts.

-- Spawn line: "Enough of this insolence! Prepare to die!"
DELETE FROM `creature_text` WHERE `CreatureID` = 33785 AND `GroupID` = 2;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(33785, 2, 0, 'Enough of this insolence! Prepare to die!', 14, 0, 100, 0, 0, 0, 33807, 0, 'The Black Knight - On spawn - Yell');

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (3378500, 3378501) AND `source_type` = 9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
-- Phase 2 (25% health): dismount the player, shield up, then fight on foot and become killable
(3378500, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Reactstate Defensive'),
(3378500, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Say Line 0'),
(3378500, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 43, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Dismount'),
(3378500, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 51, 0, 0, 0, 0, 0, 0, 19, 33782, 30, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Kill Player Mount'),
(3378500, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 64505, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Cast Dark Shield'),
(3378500, 9, 5, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Event Phase 0'),
(3378500, 9, 6, 0, 0, 0, 100, 0, 6000, 6000, 0, 0, 0, 0, 11, 64490, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Cast Black Knight Transform'),
(3378500, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 25840, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Cast Full Heal'),
(3378500, 9, 8, 0, 0, 0, 100, 0, 1000, 1000, 0, 0, 0, 0, 11, 64498, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Cast Increase Max Health'),
(3378500, 9, 9, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Reactstate Aggressive'),
(3378500, 9, 10, 0, 0, 0, 100, 0, 1000, 1000, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Say Line 1'),
(3378500, 9, 11, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 42, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Remove Invincibility'),
(3378500, 9, 12, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 21, 15, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Start Attack'),
-- Just summoned: unattackable and passive while he rides to the ring, cannot die before phase 2
(3378501, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 256, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Flag Immune To Players'),
(3378501, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Reactstate Passive'),
(3378501, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 42, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Invincibility HP 1'),
(3378501, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 8426.15, 962.308, 544.675, 6.27371, 'The Black Knight - On Script - Move To Position'),
(3378501, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Say Line 2'),
(3378501, 9, 5, 0, 0, 0, 100, 0, 10000, 10000, 0, 0, 0, 0, 19, 256, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Remove Flag Immune To Players'),
(3378501, 9, 6, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 8, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Set Reactstate Aggressive'),
(3378501, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 19, 33782, 25, 0, 0, 0, 0, 0, 0, 'The Black Knight - On Script - Start Attack');
