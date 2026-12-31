-- DB update 2026_12_31_08 -> 2026_12_31_09
--
-- Netherstorm casters stood still when a cast failed, for example while silenced. SMARTCAST_COMBAT_MOVE (64) on
-- their main spell makes them close to melee when a cast fails and replaces their range and mana movement rows.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (19593, 19657, 19830, 19881, 20134, 20135, 20139, 20163);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(19593, 0, 0, 0, 1, 0, 100, 0, 1000, 1000, 600000, 600000, 0, 0, 11, 35917, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spellbinder Maryana - Out of Combat - Cast ''Fiery Intellect'''),
(19593, 0, 1, 0, 0, 0, 100, 0, 0, 0, 4500, 6000, 0, 0, 11, 35927, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Spellbinder Maryana - In Combat - Cast ''Arcane Blast'''),
(19593, 0, 2, 0, 106, 0, 100, 0, 15000, 18000, 15000, 18000, 0, 8, 11, 15091, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Spellbinder Maryana - Within 0-8 Range - Cast ''Blast Wave'''),
(19657, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 19816, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Summoner Kanthin - In Combat - Cast ''Fireball'''),
(19657, 0, 1, 0, 106, 0, 100, 0, 12000, 16000, 12000, 16000, 0, 8, 11, 11831, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Summoner Kanthin - Within 0-8 Range - Cast ''Frost Nova'''),
(19657, 0, 2, 0, 0, 0, 100, 0, 10000, 14000, 18000, 21000, 0, 0, 11, 17273, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Summoner Kanthin - In Combat - Cast ''Pyroblast'''),
(19830, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 35853, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Arcanist Ardonis - In Combat - Cast ''Chain Fireball'''),
(19830, 0, 1, 0, 106, 0, 100, 0, 12000, 15000, 12000, 15000, 0, 8, 11, 33860, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Arcanist Ardonis - Within 0-8 Range - Cast ''Arcane Explosion'''),
(19881, 0, 0, 0, 25, 0, 100, 1, 0, 0, 0, 0, 0, 0, 11, 33900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Severed Spirit - On Reset - Cast ''Shroud of Death'' (No Repeat)'),
(19881, 0, 1, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20822, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Severed Spirit - In Combat - Cast ''Frostbolt'''),
(19881, 0, 2, 0, 106, 0, 100, 0, 12000, 15000, 12000, 15000, 0, 8, 11, 11831, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Severed Spirit - Within 0-8 Range - Cast ''Frost Nova'''),
(19881, 0, 3, 0, 2, 0, 100, 1, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Severed Spirit - Between 0-15% Health - Flee For Assist (No Repeat)'),
(20134, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 34446, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Sunfury Arcanist - In Combat - Cast ''Arcane Missiles'''),
(20134, 0, 1, 0, 0, 0, 100, 0, 6000, 11000, 35000, 42000, 0, 0, 11, 35778, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sunfury Arcanist - In Combat - Cast ''Bloodcrystal Surge'''),
(20134, 0, 2, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Sunfury Arcanist - Between 0-15% Health - Flee For Assist (No Repeat)'),
(20134, 0, 3, 0, 1, 0, 50, 0, 10000, 20000, 15000, 30000, 0, 0, 11, 34397, 0, 0, 0, 0, 0, 19, 19421, 30, 0, 0, 0, 0, 0, 0, 'Sunfury Arcanist - Out of Combat - Cast ''Red Beam'''),
(20135, 0, 0, 0, 1, 0, 100, 0, 1000, 1000, 600000, 600000, 0, 0, 11, 35917, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sunfury Arch Mage - Out of Combat - Cast ''Fiery Intellect'''),
(20135, 0, 1, 0, 0, 0, 100, 0, 0, 0, 4500, 6000, 0, 0, 11, 20823, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Sunfury Arch Mage - In Combat - Cast ''Fireball'''),
(20135, 0, 2, 0, 106, 0, 100, 0, 11000, 15000, 11000, 15000, 0, 8, 11, 11831, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sunfury Arch Mage - Within 0-8 Range - Cast ''Frost Nova'''),
(20139, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 9672, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Sunfury Conjurer - In Combat - Cast ''Frostbolt'''),
(20139, 0, 1, 0, 0, 0, 100, 0, 9000, 14000, 12000, 16000, 0, 0, 11, 11829, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Sunfury Conjurer - In Combat - Cast ''Flamestrike'''),
(20139, 0, 2, 0, 0, 0, 100, 0, 7000, 9000, 30000, 45000, 0, 0, 11, 35778, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Sunfury Conjurer - In Combat - Cast ''Bloodcrystal Surge'''),
(20139, 0, 3, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Sunfury Conjurer - Between 0-15% Health - Flee For Assist (No Repeat)'),
(20139, 0, 4, 0, 1, 0, 50, 0, 10000, 20000, 15000, 30000, 0, 0, 11, 34397, 0, 0, 0, 0, 0, 19, 19421, 30, 0, 0, 0, 0, 0, 0, 'Sunfury Conjurer - Out of Combat - Cast ''Red Beam'''),
(20163, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 9053, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Ambassador Solannas - In Combat - Cast ''Fireball'''),
(20163, 0, 1, 0, 106, 0, 100, 0, 9000, 15000, 9000, 15000, 0, 8, 11, 11831, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ambassador Solannas - Within 0-8 Range - Cast ''Frost Nova'''),
(20163, 0, 2, 3, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 34427, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ambassador Solannas - On Just Summoned - Cast ''Ethereal Teleport'''),
(20163, 0, 3, 4, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Ambassador Solannas - On Just Summoned - Set Run Off'),
(20163, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 69, 1, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 4119.2725, 2932.0938, 354.5161, 0, 'Ambassador Solannas - On Just Summoned - Move To Position'),
(20163, 0, 5, 0, 38, 0, 100, 0, 1, 1, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Ambassador Solannas - On Data Set 1 1 - Attack Stored Target');
