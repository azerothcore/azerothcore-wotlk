-- DB update 2026_12_31_14 -> 2026_12_31_15
--
-- Darkspine Siren, Thundering Exile and Gordunni Ogre Mage stood still when a cast failed, for example while silenced.
-- SMARTCAST_COMBAT_MOVE (64) on their main spell makes them close to melee when that spell is silenced, interrupted or
-- out of mana, and replaces their range and mana movement rows.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (2762, 5237, 25073);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2762, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3300, 6600, 0, 0, 11, 9532, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Thundering Exile - In Combat - Cast ''Lightning Bolt'''),
(2762, 0, 1, 0, 0, 0, 100, 0, 1600, 15100, 18900, 25400, 0, 0, 11, 11824, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Thundering Exile - In Combat - Cast ''Shock'''),
(2762, 0, 2, 0, 8, 0, 100, 512, 4132, 0, 0, 0, 0, 0, 41, 500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thundering Exile - On Spellhit ''Banish Thundering Exile'' - Despawn In 500 ms'),
(5237, 0, 0, 0, 0, 0, 100, 0, 0, 0, 2400, 3800, 0, 0, 11, 9532, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Gordunni Ogre Mage - In Combat - Cast ''Lightning Bolt'''),
(5237, 0, 1, 0, 2, 0, 100, 1, 0, 30, 0, 0, 0, 0, 11, 6742, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Gordunni Ogre Mage - Between 0-30% Health - Cast ''Bloodlust'' (No Repeat)'),
(25073, 0, 0, 0, 1, 0, 100, 0, 1000, 1000, 1800000, 1800000, 0, 0, 11, 12544, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Darkspine Siren - Out of Combat - Cast ''Frost Armor'''),
(25073, 0, 1, 0, 0, 0, 100, 0, 0, 0, 3400, 5400, 0, 0, 11, 9672, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Darkspine Siren - In Combat - Cast ''Frostbolt'''),
(25073, 0, 2, 0, 0, 0, 100, 0, 20000, 50000, 80000, 120000, 0, 0, 11, 3589, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Darkspine Siren - In Combat - Cast ''Deafening Screech'''),
(25073, 0, 3, 0, 106, 0, 100, 0, 13000, 18000, 5000, 25000, 0, 10, 11, 38033, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Darkspine Siren - Unit Within 0-10 Range - Cast ''Frost Nova'''),
(25073, 0, 4, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Darkspine Siren - Between 0-15% Health - Flee For Assist (No Repeat)');
