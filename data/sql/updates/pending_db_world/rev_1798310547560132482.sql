-- Zeppelin event AI moved from GameObjectAI and event_scripts to SmartAI event scripts
-- The Zephyr Sky-Captain dialogue follows cmangos/wotlk-db relays 21010/21011 (author Grz3s):
-- https://github.com/cmangos/wotlk-db/commit/c159514263bbd918768c272caa4d39dc1263027f
-- Triggered by cmangos/mangos-wotlk relay support (author Grz3s):
-- https://github.com/cmangos/mangos-wotlk/commit/7dd81248a0ff96ed86f02cd9bc16b24dd3b90f9a
UPDATE `gameobject_template` SET `ScriptName` = '' WHERE `entry` IN (164871, 175080, 176495, 186371);

-- Horn sound rows are replaced by SmartAI event scripts
DELETE FROM `event_scripts` WHERE `command` = 16 AND `id` IN (15312, 15314, 15318, 15320, 15322, 15324, 15430, 15431, 19126, 19127, 19137, 19139, 21868, 21870);

DELETE FROM `event_script_names` WHERE `Id` IN (15312, 15313, 15314, 15315, 15318, 15319, 15320, 15321, 15322, 15323, 15324, 15325, 15430, 15431, 19126, 19127, 19137, 19139, 21868, 21870);
INSERT INTO `event_script_names` (`Id`, `ScriptName`) VALUES
(15312, 'SmartEventTrigger'),
(15313, 'SmartEventTrigger'),
(15314, 'SmartEventTrigger'),
(15315, 'SmartEventTrigger'),
(15318, 'SmartEventTrigger'),
(15319, 'SmartEventTrigger'),
(15320, 'SmartEventTrigger'),
(15321, 'SmartEventTrigger'),
(15322, 'SmartEventTrigger'),
(15323, 'SmartEventTrigger'),
(15324, 'SmartEventTrigger'),
(15325, 'SmartEventTrigger'),
(15430, 'SmartEventTrigger'),
(15431, 'SmartEventTrigger'),
(19126, 'SmartEventTrigger'),
(19127, 'SmartEventTrigger'),
(19137, 'SmartEventTrigger'),
(19139, 'SmartEventTrigger'),
(21868, 'SmartEventTrigger'),
(21870, 'SmartEventTrigger');

DELETE FROM `smart_scripts` WHERE `source_type` = 3 AND `entryorguid` IN (15312, 15313, 15314, 15315, 15318, 15319, 15320, 15321, 15322, 15323, 15324, 15325, 15430, 15431, 19126, 19127, 19137, 19139, 21868, 21870);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(15312, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 3150, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Purple Princess - On Event 15312 - Talk (group 0)'),
(15312, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Purple Princess - On Event 15312 - Play Sound 11804 (Radius 24)'),
(15312, 3, 2, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 176495, 15312, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Purple Princess - On Event 15312 - Set WorldStateCondition 176495 = 15312'),
(15313, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 176495, 15313, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Purple Princess - On Event 15313 - Set WorldStateCondition 176495 = 15313'),
(15314, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 12137, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Purple Princess - On Event 15314 - Talk (group 0)'),
(15314, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Purple Princess - On Event 15314 - Play Sound 11804 (Radius 24)'),
(15314, 3, 2, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 176495, 15314, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Purple Princess - On Event 15314 - Set WorldStateCondition 176495 = 15314'),
(15315, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 176495, 15315, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Purple Princess - On Event 15315 - Set WorldStateCondition 176495 = 15315'),
(15318, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 9564, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Thundercaller - On Event 15318 - Talk (group 0)'),
(15318, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Thundercaller - On Event 15318 - Play Sound 11804 (Radius 24)'),
(15318, 3, 2, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 164871, 15318, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Thundercaller - On Event 15318 - Set WorldStateCondition 164871 = 15318'),
(15319, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 164871, 15319, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Thundercaller - On Event 15319 - Set WorldStateCondition 164871 = 15319'),
(15320, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 9566, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Thundercaller - On Event 15320 - Talk (group 0)'),
(15320, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Thundercaller - On Event 15320 - Play Sound 11804 (Radius 24)'),
(15320, 3, 2, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 164871, 15320, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Thundercaller - On Event 15320 - Set WorldStateCondition 164871 = 15320'),
(15321, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 19, 9566, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Thundercaller - On Event 15321 - Talk (group 1)'),
(15321, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 164871, 15321, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Thundercaller - On Event 15321 - Set WorldStateCondition 164871 = 15321'),
(15322, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 12136, 150, 0, 0, 0, 0, 0, 0, 'Zeppelin Iron Eagle - On Event 15322 - Talk (group 0)'),
(15322, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Iron Eagle - On Event 15322 - Play Sound 11804 (Radius 24)'),
(15322, 3, 2, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 175080, 15322, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Iron Eagle - On Event 15322 - Set WorldStateCondition 175080 = 15322'),
(15323, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 175080, 15323, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Iron Eagle - On Event 15323 - Set WorldStateCondition 175080 = 15323'),
(15324, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 3149, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Iron Eagle - On Event 15324 - Talk (group 0)'),
(15324, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Iron Eagle - On Event 15324 - Play Sound 11804 (Radius 24)'),
(15324, 3, 2, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 175080, 15324, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Iron Eagle - On Event 15324 - Set WorldStateCondition 175080 = 15324'),
(15325, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 243, 175080, 15325, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Iron Eagle - On Event 15325 - Set WorldStateCondition 175080 = 15325'),
(15430, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Westguard - On Event 15430 - Play Sound 11804 (Radius 24)'),
(15431, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 23823, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Westguard - On Event 15431 - Talk (group 0)'),
(15431, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Westguard - On Event 15431 - Play Sound 11804 (Radius 24)'),
(15431, 3, 2, 0, 87, 0, 100, 0, 60000, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 19, 23823, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Westguard - On Event 15431 (60s) - Talk (group 1)'),
(19126, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 26540, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Cloudkisser - On Event 19126 - Talk (group 0)'),
(19126, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Cloudkisser - On Event 19126 - Play Sound 11804 (Radius 24)'),
(19127, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 26539, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Cloudkisser - On Event 19127 - Talk (group 0)'),
(19127, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Cloudkisser - On Event 19127 - Play Sound 11804 (Radius 24)'),
(19137, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 26537, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Mighty Wind - On Event 19137 - Talk (group 0)'),
(19137, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Mighty Wind - On Event 19137 - Play Sound 11804 (Radius 24)'),
(19139, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 26538, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Mighty Wind - On Event 19139 - Talk (group 0)'),
(19139, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Mighty Wind - On Event 19139 - Play Sound 11804 (Radius 24)'),
(21868, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 34765, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Zephyr - On Event 21868 - Talk (group 0)'),
(21868, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Zephyr - On Event 21868 - Play Sound 11804 (Radius 24)'),
(21868, 3, 2, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 34715, 100, 0, 0, 0, 0, 0, 0, 'Zeppelin Zephyr - On Event 21868 - Sky-Captain Blastnut Talk (group 0)'),
(21868, 3, 3, 0, 87, 0, 100, 0, 60000, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 19, 34715, 100, 0, 0, 0, 0, 0, 0, 'Zeppelin Zephyr - On Event 21868 (60s) - Sky-Captain Blastnut Talk (group 1)'),
(21870, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 34766, 32, 0, 0, 0, 0, 0, 0, 'Zeppelin Zephyr - On Event 21870 - Talk (group 0)'),
(21870, 3, 1, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 4, 11804, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zeppelin Zephyr - On Event 21870 - Play Sound 11804 (Radius 24)'),
(21870, 3, 2, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 19, 34715, 100, 0, 0, 0, 0, 0, 0, 'Zeppelin Zephyr - On Event 21870 - Sky-Captain Blastnut Talk (group 2)'),
(21870, 3, 3, 0, 87, 0, 100, 0, 60000, 0, 0, 0, 0, 0, 1, 3, 0, 0, 0, 0, 0, 19, 34715, 100, 0, 0, 0, 0, 0, 0, 'Zeppelin Zephyr - On Event 21870 (60s) - Sky-Captain Blastnut Talk (group 3)');
