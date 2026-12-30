-- ----------------------------------------------------------------------------
-- Naxxramas, Arachnid Quarter: the adds of Anub'Rekhan and Grand Widow Faerlina, and Maexxna's spells
-- Timers and the Frenzy health come from sniffs, 10-man and 25-man apart.
-- ----------------------------------------------------------------------------

-- Crypt Guard (16573): spells and timers
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16573 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16573, 0, 0, 0, 0, 0, 100, 2, 3700, 11300, 6000, 8100, 0, 0, 11, 40504, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - In Combat - Cast ''Cleave'' (10-man)'),
(16573, 0, 1, 0, 0, 0, 100, 4, 3400, 8400, 6000, 8500, 0, 0, 11, 40504, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - In Combat - Cast ''Cleave'' (25-man)'),
(16573, 0, 2, 0, 0, 0, 100, 2, 3200, 3200, 2200, 4900, 0, 0, 11, 28969, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - In Combat - Cast ''Acid Spit'' (10-man)'),
(16573, 0, 3, 0, 0, 0, 100, 4, 1900, 3100, 2300, 4800, 0, 0, 11, 56098, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - In Combat - Cast ''Acid Spit'' (25-man)'),
(16573, 0, 4, 0, 2, 0, 100, 0, 0, 50, 120000, 120000, 0, 0, 11, 8269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - Between 0-50% Health - Cast ''Frenzy'''),
(16573, 0, 5, 0, 2, 0, 100, 0, 0, 50, 120000, 120000, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - Between 0-50% Health - Say Line 0'),
(16573, 0, 6, 0, 5, 0, 100, 512, 0, 0, 1, 0, 0, 0, 34, 119, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - On Killed Unit - Set Instance Data 119 to 0'),
(16573, 0, 7, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 39, 60, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - On Aggro - Call For Help');

-- Naxxramas Follower (16505): spells and timers
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16505 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16505, 0, 0, 0, 0, 0, 100, 0, 5000, 15000, 13000, 20000, 0, 0, 11, 56107, 0, 0, 0, 0, 0, 17, 7, 40, 1, 0, 0, 0, 0, 0, 'Naxxramas Follower - In Combat - Cast ''Berserker Charge'''),
(16505, 0, 1, 0, 0, 0, 100, 0, 8300, 18500, 18200, 30000, 0, 0, 11, 54093, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Naxxramas Follower - In Combat - Cast ''Silence'''),
(16505, 0, 2, 0, 5, 0, 100, 512, 0, 0, 1, 0, 0, 0, 34, 119, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Naxxramas Follower - On Killed Unit - Set Instance Data 119 to 0'),
(16505, 0, 3, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 39, 15, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Naxxramas Follower - On Aggro - Call For Help');

-- Naxxramas Worshipper (16506): spells and timers
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16506 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16506, 0, 0, 0, 0, 0, 100, 0, 3200, 5000, 3200, 3700, 0, 0, 11, 54095, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Naxxramas Worshipper - In Combat - Cast ''Fireball'''),
(16506, 0, 1, 0, 6, 0, 100, 2, 0, 0, 0, 0, 0, 0, 11, 28732, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Naxxramas Worshipper - On Just Died - Cast ''Widow''s Embrace'' (10-man)'),
(16506, 0, 2, 0, 29, 0, 100, 0, 1, 0, 0, 0, 0, 0, 11, 28727, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Naxxramas Worshipper - On Charmed Removed - Cast ''Mind Exhaustion'''),
(16506, 0, 3, 0, 5, 0, 100, 512, 0, 0, 1, 0, 0, 0, 34, 119, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Naxxramas Worshipper - On Killed Unit - Set Instance Data 119 to 0'),
(16506, 0, 4, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 39, 15, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Naxxramas Worshipper - On Aggro - Call For Help');

-- Grand Widow Faerlina (15953): any of the four lines on aggro and on Frenzy
DELETE FROM `creature_text` WHERE `CreatureID` = 15953 AND `GroupID` IN (1, 6);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(15953, 1, 0, 'Slay them in the master''s name!', 14, 0, 100, 0, 0, 8794, 12856, 0, 'faerlina SAY_AGGRO'),
(15953, 1, 1, 'You cannot hide from me!', 14, 0, 100, 0, 0, 8795, 12857, 0, 'faerlina SAY_AGGRO'),
(15953, 1, 2, 'Kneel before me, worm!', 14, 0, 100, 0, 0, 8796, 12858, 0, 'faerlina SAY_AGGRO'),
(15953, 1, 3, 'Run while you still can!', 14, 0, 100, 0, 0, 8797, 61582, 0, 'faerlina SAY_AGGRO'),
(15953, 6, 0, 'Slay them in the master''s name!', 14, 0, 100, 0, 0, 8794, 12856, 0, 'faerlina SAY_FRENZY'),
(15953, 6, 1, 'You cannot hide from me!', 14, 0, 100, 0, 0, 8795, 12857, 0, 'faerlina SAY_FRENZY'),
(15953, 6, 2, 'Kneel before me, worm!', 14, 0, 100, 0, 0, 8796, 12858, 0, 'faerlina SAY_FRENZY'),
(15953, 6, 3, 'Run while you still can!', 14, 0, 100, 0, 0, 8797, 61582, 0, 'faerlina SAY_FRENZY');

-- Maexxna (15952): her script picks Poison Shock (28741, 54122) and Necrotic Poison (54121, 28776) itself,
-- because in 25-man she uses the 10-man versions during Frenzy
DELETE FROM `spelldifficulty_dbc` WHERE `ID` IN (28741, 54121);

-- Maexxna (15952): Web Wrap, 10-man and 25-man
DELETE FROM `spelldifficulty_dbc` WHERE `ID` = 28673;
INSERT INTO `spelldifficulty_dbc` (`ID`, `DifficultySpellID_1`, `DifficultySpellID_2`, `DifficultySpellID_3`, `DifficultySpellID_4`) VALUES
(28673, 28673, 54127, 0, 0);
