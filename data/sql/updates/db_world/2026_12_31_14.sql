-- DB update 2026_12_31_13 -> 2026_12_31_14
--
-- Casters in Zangarmarsh, Blade's Edge Mountains, Nagrand and Azuremyst Isle stood still when a cast failed, for
-- example while silenced. SMARTCAST_COMBAT_MOVE (64) on their main spell makes them close to melee when that spell is
-- silenced, interrupted or out of mana, and replaces their range and mana movement rows.
-- Wyrmcult Blackwhelp is rooted while netted, so the silence of the net does not make it close to melee.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (17150, 17191, 17612, 18114, 18658, 19732, 21387, 22243, 22254, 23247);
DELETE FROM `smart_scripts` WHERE `source_type` = 9 AND `entryorguid` = 2138700;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(17150, 0, 0, 0, 0, 0, 100, 0, 0, 0, 300000, 300000, 0, 0, 11, 33839, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vir''aani Arcanist - In Combat - Cast ''Vir''aani Concentration'''),
(17150, 0, 1, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 13901, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Vir''aani Arcanist - In Combat - Cast ''Arcane Bolt'''),
(17150, 0, 2, 0, 3, 0, 100, 513, 0, 15, 0, 0, 0, 0, 11, 14514, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Vir''aani Arcanist - Between 0-15% Mana - Cast ''Blink'' (No Repeat)'),
(17150, 0, 3, 0, 0, 0, 100, 0, 13400, 36100, 13400, 36100, 0, 0, 11, 22938, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Vir''aani Arcanist - In Combat - Cast ''Arcane Explosion'''),
(17150, 0, 4, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Vir''aani Arcanist - Between 0-15% Health - Flee For Assist (No Repeat)'),
(17191, 0, 0, 0, 1, 0, 100, 0, 0, 0, 605000, 605000, 0, 0, 11, 12550, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Siltfin Oracle - Out of Combat - Cast ''Lightning Shield'''),
(17191, 0, 1, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 9739, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Siltfin Oracle - In Combat - Cast ''Wrath'''),
(17191, 0, 2, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Siltfin Oracle - Between 0-15% Health - Flee For Assist (No Repeat)'),
(17612, 0, 0, 0, 0, 0, 100, 0, 0, 0, 4000, 5000, 0, 0, 11, 11921, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Quel''dorei Magewraith - In Combat - Cast ''Fireball'''),
(17612, 0, 1, 0, 9, 0, 100, 0, 0, 0, 9000, 13000, 0, 40, 11, 31595, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Quel''dorei Magewraith - Within 0-40 Range - Cast ''Arcane Bolt'''),
(17612, 0, 2, 0, 0, 0, 100, 0, 3000, 6000, 7000, 11000, 0, 0, 11, 31604, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Quel''dorei Magewraith - In Combat - Cast ''Arcane Weakness'''),
(17612, 0, 3, 0, 9, 0, 100, 0, 0, 0, 16000, 20000, 0, 30, 11, 11436, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Quel''dorei Magewraith - Within 0-30 Range - Cast ''Slow'''),
(17612, 0, 4, 0, 105, 0, 25, 0, 11000, 18000, 11000, 18000, 0, 30, 11, 31596, 4, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Quel''dorei Magewraith - Player Casting Within 0-30 Range - Cast ''Counterspell'''),
(17612, 0, 5, 0, 6, 0, 100, 513, 0, 0, 0, 0, 0, 0, 15, 9595, 0, 0, 0, 0, 0, 16, 0, 0, 0, 0, 0, 0, 0, 0, 'Quel''dorei Magewraith - On Just Died - Quest Credit ''Control'' (No Repeat)'),
(18114, 0, 0, 0, 4, 0, 100, 1, 0, 0, 0, 0, 0, 0, 11, 12550, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Feralfen Mystic - On Aggro - Cast ''Lightning Shield'' (No Repeat)'),
(18114, 0, 1, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 9532, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Feralfen Mystic - In Combat - Cast ''Lightning Bolt'''),
(18114, 0, 2, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Feralfen Mystic - Between 0-15% Health - Flee For Assist (No Repeat)'),
(18658, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 9613, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Kil''sorrow Ritualist - In Combat - Cast ''Shadow Bolt'''),
(18658, 0, 1, 0, 0, 0, 100, 0, 5000, 8000, 35000, 45000, 0, 0, 11, 32063, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Kil''sorrow Ritualist - In Combat - Cast ''Corruption'''),
(18658, 0, 2, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Kil''sorrow Ritualist - Between 0-15% Health - Flee For Assist (No Repeat)'),
(19732, 0, 0, 1, 1, 0, 100, 513, 0, 0, 0, 0, 0, 0, 31, 1, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ango''rosh Warlock - Out of Combat - Set Random Phase 1-2 (No Repeat)'),
(19732, 0, 1, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 11, 13787, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ango''rosh Warlock - Out of Combat - Cast ''Demon Armor'' (No Repeat)'),
(19732, 0, 2, 0, 1, 1, 100, 513, 0, 1000, 0, 0, 0, 0, 11, 8722, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ango''rosh Warlock - Out of Combat - Cast ''Summon Succubus'' (Phase 1) (No Repeat)'),
(19732, 0, 3, 0, 1, 2, 100, 513, 0, 1000, 0, 0, 0, 0, 11, 11939, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ango''rosh Warlock - Out of Combat - Cast ''Summon Imp'' (Phase 2) (No Repeat)'),
(19732, 0, 4, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 20825, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Ango''rosh Warlock - In Combat - Cast ''Shadow Bolt'''),
(21387, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3500, 5200, 0, 0, 11, 19816, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmcult Blackwhelp - In Combat - Cast ''Fireball'''),
(21387, 0, 1, 0, 8, 0, 100, 513, 38177, 0, 0, 0, 0, 0, 80, 2138700, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmcult Blackwhelp - On Spellhit ''Blackwhelp Net'' - Run Script (No Repeat)'),
(22243, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 34446, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Bash''ir Arcanist - In Combat - Cast ''Arcane Missiles'''),
(22243, 0, 1, 0, 0, 0, 100, 0, 9000, 14000, 14000, 20000, 0, 0, 11, 36508, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Bash''ir Arcanist - In Combat - Cast ''Energy Surge'''),
(22254, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 9613, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Wrath Corruptor - In Combat - Cast ''Shadow Bolt'''),
(22254, 0, 1, 0, 0, 0, 100, 0, 2700, 4200, 26000, 30000, 0, 0, 11, 32063, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Wrath Corruptor - In Combat - Cast ''Corruption'''),
(22254, 0, 2, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Wrath Corruptor - Between 0-15% Health - Flee For Assist (No Repeat)'),
(23247, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 15232, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Bash''ir Subprimal - In Combat - Cast ''Shadow Bolt'''),
(23247, 0, 1, 0, 0, 0, 100, 0, 9000, 14000, 11000, 18000, 0, 0, 11, 36097, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Bash''ir Subprimal - In Combat - Cast ''Blink'''),
(2138700, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 90, 7, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmcult Blackwhelp - On Script - Set Flag Standstate Dead'),
(2138700, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 18, 663552, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmcult Blackwhelp - On Script - Set Flags Silenced & Pacified & In Combat'),
(2138700, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 103, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmcult Blackwhelp - On Script - Set Rooted On'),
(2138700, 9, 3, 0, 0, 0, 100, 0, 5000, 5000, 0, 0, 0, 0, 11, 38178, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmcult Blackwhelp - On Script - Cast ''Create Wyrmcult Blackwhelp Item'''),
(2138700, 9, 4, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 47, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmcult Blackwhelp - On Script - Set Visibility Off'),
(2138700, 9, 5, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 19, 663552, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmcult Blackwhelp - On Script - Remove Flags Silenced & Pacified & In Combat'),
(2138700, 9, 6, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 91, 7, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmcult Blackwhelp - On Script - Remove Flag Standstate Dead'),
(2138700, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 103, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmcult Blackwhelp - On Script - Set Rooted Off'),
(2138700, 9, 8, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 100, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wyrmcult Blackwhelp - On Script - Despawn In 100 ms');
