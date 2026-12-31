-- DB update 2026_12_31_04 -> 2026_12_31_05
--
-- Hellfire Peninsula and Shadowmoon Valley casters stood still when a cast failed, for example while silenced.
-- SMARTCAST_COMBAT_MOVE (64) on their main spell makes them close to melee when that spell is silenced, interrupted or
-- out of mana, and replaces their range and mana movement rows.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (16873, 19136, 19413, 19434, 19701, 19826, 20872, 20887, 21385, 21718);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16873, 0, 0, 0, 1, 0, 100, 0, 1000, 1000, 1800000, 1800000, 0, 0, 11, 12550, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bleeding Hollow Dark Shaman - Out of Combat - Cast ''Lightning Shield'''),
(16873, 0, 1, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 20825, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Bleeding Hollow Dark Shaman - In Combat - Cast ''Shadow Bolt'''),
(16873, 0, 2, 0, 2, 0, 100, 1, 0, 30, 0, 0, 0, 0, 11, 6742, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bleeding Hollow Dark Shaman - Between 0-30% Health - Cast ''Bloodlust'' (No Repeat)'),
(16873, 0, 3, 0, 0, 0, 100, 0, 4000, 8000, 30000, 45000, 0, 0, 11, 32062, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bleeding Hollow Dark Shaman - In Combat - Cast ''Fire Nova Totem'''),
(16873, 0, 4, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Bleeding Hollow Dark Shaman - Between 0-15% Health - Flee For Assist (No Repeat)'),
(16873, 0, 5, 0, 5, 0, 100, 1, 0, 0, 0, 0, 0, 0, 11, 34013, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Bleeding Hollow Dark Shaman - On Killed Unit - Cast ''Raise Soul'' (No Repeat)'),
(19136, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 9053, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Flamewaker Imp - In Combat - Cast ''Fireball'''),
(19413, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 14034, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Shattered Hand Mage - In Combat - Cast ''Fireball'''),
(19413, 0, 1, 0, 106, 0, 100, 0, 6000, 9000, 12000, 16000, 0, 10, 11, 11831, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Shattered Hand Mage - Within 0-10 Range - Cast ''Frost Nova'''),
(19413, 0, 2, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Shattered Hand Mage - Between 0-15% Health - Flee For Assist (No Repeat)'),
(19434, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 32666, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dreadcaller - In Combat - Cast ''Shadow Bolt'''),
(19434, 0, 1, 0, 0, 0, 100, 0, 4000, 9000, 18100, 24000, 0, 0, 11, 11443, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dreadcaller - In Combat - Cast ''Cripple'''),
(19701, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 9053, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Bonechewer Evoker - In Combat - Cast ''Fireball'''),
(19701, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Bonechewer Evoker - Between 0-15% Health - Flee For Assist (No Repeat)'),
(19826, 0, 0, 0, 25, 0, 100, 1, 0, 0, 0, 0, 0, 0, 11, 33900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Conclave Shadowmancer - On Reset - Cast ''Shroud of Death'' (No Repeat)'),
(19826, 0, 1, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 9613, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Conclave Shadowmancer - In Combat - Cast ''Shadow Bolt'''),
(19826, 0, 2, 0, 0, 0, 100, 0, 9000, 16000, 12000, 20000, 0, 0, 11, 27641, 0, 0, 0, 0, 0, 6, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Conclave Shadowmancer - In Combat - Cast ''Fear'''),
(19826, 0, 3, 0, 2, 0, 100, 1, 0, 40, 0, 0, 0, 0, 11, 16588, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Conclave Shadowmancer - Between 0-40% Health - Cast ''Dark Mending'' (No Repeat)'),
(19826, 0, 4, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Conclave Shadowmancer - Between 0-15% Health - Flee For Assist (No Repeat)'),
(20872, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 9613, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Deathforge Summoner - In Combat - Cast ''Shadow Bolt'''),
(20872, 0, 1, 0, 0, 0, 100, 0, 7000, 9000, 17000, 24000, 0, 0, 11, 37628, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Deathforge Summoner - In Combat - Cast ''Fel Immolate'''),
(20887, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 36227, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Deathforge Imp - In Combat - Cast ''Firebolt'''),
(21385, 0, 0, 0, 25, 0, 100, 1, 0, 0, 0, 0, 0, 0, 11, 33900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Conclave Scorncrow - On Reset - Cast ''Shroud of Death'' (No Repeat)'),
(21385, 0, 1, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 9672, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Conclave Scorncrow - In Combat - Cast ''Frostbolt'''),
(21385, 0, 2, 0, 106, 0, 100, 0, 7000, 12000, 14000, 18000, 0, 10, 11, 15531, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Conclave Scorncrow - Within 0-10 Range - Cast ''Frost Nova'''),
(21718, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 9613, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonmaw Subjugator - In Combat - Cast ''Shadow Bolt'''),
(21718, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonmaw Subjugator - Between 0-15% Health - Flee For Assist (No Repeat)'),
(21718, 0, 2, 0, 6, 0, 100, 513, 0, 0, 0, 0, 0, 0, 33, 22197, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonmaw Subjugator - On Just Died - Quest Credit ''Infiltrating Dragonmaw Fortress'' (No Repeat)');
