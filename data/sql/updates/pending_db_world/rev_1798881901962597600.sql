-- Alexi Barov (11022) and Weldon Barov (11023): line at the turn-in of 'Barov Family Fortune' and yell on aggro (issue #8343)
-- Source: https://github.com/TrinityCore/TrinityCore/commit/01cde200275c843463ef8824bb568a6405402bca (without its combat spells)

-- The turn-in line is a say, not a yell
UPDATE `creature_text` SET `Type` = 12 WHERE `CreatureID` IN (11022, 11023) AND `GroupID` = 0 AND `ID` = 0;

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (11022, 11023);

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (11022, 11023) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(11022, 0, 0, 0, 20, 0, 100, 0, 5341, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Alexi Barov - On Quest \'Barov Family Fortune\' Finished - Say Line 0'),
(11022, 0, 1, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Alexi Barov - On Aggro - Say Line 1'),
(11023, 0, 0, 0, 20, 0, 100, 0, 5343, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Weldon Barov - On Quest \'Barov Family Fortune\' Finished - Say Line 0'),
(11023, 0, 1, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Weldon Barov - On Aggro - Say Line 1');
