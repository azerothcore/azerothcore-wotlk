-- These choices open a reply page, but the script closed the window right before it
-- Lady Jaina Proudmoore
DELETE FROM `smart_scripts` WHERE `entryorguid` = 4968 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(4968, 0, 0, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 5882, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Jaina Proudmoore - On Aggro - Play Sound 5882'),
(4968, 0, 1, 0, 0, 0, 100, 0, 0, 0, 2000, 3500, 0, 0, 11, 20692, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Jaina Proudmoore - In Combat - Cast \'Fireball\''),
(4968, 0, 2, 0, 0, 0, 100, 0, 4000, 5000, 45000, 55000, 0, 0, 11, 20681, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Jaina Proudmoore - In Combat - Cast \'Summon Water Elementals\''),
(4968, 0, 3, 0, 0, 0, 100, 0, 5000, 9000, 15000, 17000, 0, 0, 11, 20679, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Jaina Proudmoore - In Combat - Cast \'Fire Blast\''),
(4968, 0, 4, 0, 0, 0, 100, 0, 8000, 12000, 25000, 28000, 0, 0, 11, 20680, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Jaina Proudmoore - In Combat - Cast \'Blizzard\''),
(4968, 0, 5, 0, 2, 0, 100, 0, 0, 50, 14000, 21000, 0, 0, 11, 20682, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Jaina Proudmoore - Between 0-50% Health - Cast \'Teleport\''),
(4968, 0, 6, 0, 20, 0, 100, 512, 11142, 0, 0, 0, 0, 0, 80, 496800, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Jaina Proudmoore - On Quest \'Survey Alcaz Island\' Finished - Run Script'),
(4968, 0, 7, 0, 62, 0, 100, 0, 2465, 0, 0, 0, 0, 0, 11, 23122, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Jaina Proudmoore - On Gossip Option 0 Selected - Cast \'Jaina\'s Autograph\'');

-- Lunaclaw Spirit: the script also sent the reply page itself, the choice already opens it
DELETE FROM `smart_scripts` WHERE `entryorguid` = 12144 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(12144, 0, 0, 0, 62, 0, 100, 512, 3862, 0, 0, 0, 0, 0, 15, 6001, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lunaclaw Spirit - On Gossip Option 0 Selected - Credit Quest \'Body and Heart - Alliance\''),
(12144, 0, 1, 0, 62, 0, 100, 512, 3862, 1, 0, 0, 0, 0, 15, 6002, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lunaclaw Spirit - On Gossip Option 1 Selected - Credit Quest \'Body and Heart - Horde\'');

-- Erozion
DELETE FROM `smart_scripts` WHERE `entryorguid` = 18723 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(18723, 0, 0, 2, 62, 0, 100, 512, 7769, 0, 0, 0, 0, 0, 56, 25853, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Erozion - On Gossip Option 0 Selected - Add Item \'Pack of Incendiary Bombs\''),
(18723, 0, 2, 4, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Erozion - On Gossip Option 0 Selected - Store Targetlist'),
(18723, 0, 3, 4, 19, 0, 100, 512, 10283, 0, 0, 0, 0, 0, 64, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Erozion - On Quest \'Taretha\'s Diversion\' Taken - Store Targetlist'),
(18723, 0, 4, 5, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 100, 1, 0, 0, 0, 0, 0, 19, 18725, 20, 0, 0, 0, 0, 0, 0, 'Erozion - On Gossip Option 0 Selected - Send Target 1'),
(18723, 0, 5, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 19, 18725, 20, 0, 0, 0, 0, 0, 0, 'Erozion - On Gossip Option 0 Selected - Set Data 1 1');

-- Agent Skully
DELETE FROM `smart_scripts` WHERE `entryorguid` = 27350 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(27350, 0, 0, 0, 62, 0, 100, 0, 9501, 0, 0, 0, 0, 0, 134, 48762, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Agent Skully - Offer cover renewal during A Fall from Grace');

-- Wyrmrest Defender
DELETE FROM `smart_scripts` WHERE `entryorguid` = 27629 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(27629, 0, 0, 0, 25, 0, 100, 512, 0, 0, 0, 0, 0, 0, 60, 1, 350, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmrest Defender - On Reset - Set Fly On'),
(27629, 0, 1, 0, 62, 0, 100, 512, 9568, 0, 0, 0, 0, 0, 134, 49207, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmrest Defender - On Gossip Option Selected - Invoker Cast \'Defending Wyrmrest Temple: Summon Wyrmrest Defender\''),
(27629, 0, 3, 0, 29, 0, 100, 512, 0, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmrest Defender - On Charmed - Disable Combat Movement'),
(27629, 0, 4, 0, 5, 0, 25, 512, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmrest Defender - On Killed Unit - Say Line 1'),
(27629, 0, 5, 0, 27, 0, 100, 512, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmrest Defender - On Passenger Boarded - Say Line 0'),
(27629, 0, 6, 0, 2, 0, 100, 512, 0, 30, 60000, 60000, 0, 0, 1, 2, 0, 1, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmrest Defender - Between 0-30% Health - Say Line 2');

-- Northern, Western and Eastern Crystal Pylon
DELETE FROM `smart_scripts` WHERE `entryorguid` = 164955 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(164955, 1, 0, 0, 62, 0, 100, 0, 2177, 0, 0, 0, 0, 0, 15, 4285, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Northern Crystal Pylon - On Gossip Option 0 Selected - Quest Credit \'The Northern Pylon\'');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 164956 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(164956, 1, 0, 0, 62, 0, 100, 0, 2179, 0, 0, 0, 0, 0, 15, 4288, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Western Crystal Pylon - On Gossip Option 0 Selected - Quest Credit \'The Western Pylon\'');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 164957 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(164957, 1, 0, 0, 62, 0, 100, 0, 2178, 0, 0, 0, 0, 0, 15, 4287, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Eastern Crystal Pylon - On Gossip Option 0 Selected - Quest Credit \'The Eastern Pylon\'');

-- Witch Doctor Mau'ari, Raelorasz: the next menu of the choice (2705, 9259) does not exist and showed a plain greeting
UPDATE `gossip_menu_option` SET `ActionMenuID` = 0 WHERE `MenuID` = 2703 AND `OptionID` = 2;
UPDATE `gossip_menu_option` SET `ActionMenuID` = 0 WHERE `MenuID` = 9253 AND `OptionID` = 1;
-- Ambassador Sunsorrow: his script sends the reply page (10378), the next menu 8312 does not exist
UPDATE `gossip_menu_option` SET `ActionMenuID` = 0 WHERE `MenuID` = 7178 AND `OptionID` = 0;
-- Greer Orehammer: the flight to Wintergarde Keep opened the reply that belongs to the bombs
UPDATE `gossip_menu_option` SET `ActionMenuID` = 0 WHERE `MenuID` = 9546 AND `OptionID` = 2;
