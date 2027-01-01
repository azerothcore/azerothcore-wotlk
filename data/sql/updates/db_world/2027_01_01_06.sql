-- DB update 2027_01_01_05 -> 2027_01_01_06
--
-- 7th Legion Cleric and Thel'zan the Duskbringer stood still when a cast failed, for example while silenced.
-- SMARTCAST_COMBAT_MOVE (64) on their main spell makes them close to melee when that spell is silenced, interrupted or
-- out of mana, and replaces their range and mana movement rows. Phase 1 stays: it holds the main spell back until the
-- speech of Thel'zan ends. He goes back to phase 1 when he returns home, or he would never cast it again. The condition
-- of 7th Legion Cleric on source group 2 still points to its On Aggro row (id 1). Terrifying Countenance runs once
-- per spawn: the scripts remove its stun only during the event, so a second pull would stun players for two minutes.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (26780, 27383);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(26780, 0, 0, 0, 0, 1, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 25054, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, '7th Legion Cleric - In Combat - Cast ''Holy Smite'' (Phase 1)'),
(26780, 0, 1, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '7th Legion Cleric - On Aggro - Set Event Phase 1'),
(26780, 0, 2, 0, 38, 0, 100, 0, 1, 1, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, '7th Legion Cleric - On Data Set 1 1 - Set Event Phase 1'),
(26780, 0, 3, 0, 14, 0, 100, 0, 7000, 40, 17000, 24000, 0, 0, 11, 31739, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '7th Legion Cleric - Friendly At 7000 Health - Cast ''Heal'''),
(26780, 0, 4, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '7th Legion Cleric - Between 0-15% Health - Flee For Assist (No Repeat)'),
(27383, 0, 0, 0, 11, 0, 100, 512, 0, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Respawn - Disable Combat Movement'),
(27383, 0, 1, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 31256, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Respawn - Cast ''Frost Armor'''),
(27383, 0, 2, 0, 0, 1, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 42719, 64, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - In Combat - Cast ''Frostbolt'' (Phase 1)'),
(27383, 0, 3, 0, 4, 0, 100, 257, 0, 0, 0, 0, 0, 0, 11, 49735, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Aggro - Cast ''Terrifying Countenance'' (No Repeat) (Dont Reset)'),
(27383, 0, 4, 0, 2, 0, 100, 1, 0, 50, 0, 0, 0, 0, 11, 50497, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - Between 0-50% Health - Cast ''Scream of Chaos'' (No Repeat)'),
(27383, 0, 5, 0, 2, 0, 100, 1, 0, 15, 0, 0, 0, 0, 11, 50497, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - Between 0-15% Health - Cast ''Scream of Chaos'' (No Repeat)'),
(27383, 0, 6, 0, 106, 1, 100, 0, 15000, 20000, 15000, 20000, 0, 10, 11, 22643, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - Unit Within 0-10 Range - Cast ''Frostbolt Volley'' (Phase 1)'),
(27383, 0, 7, 0, 0, 1, 100, 0, 7000, 11000, 14000, 18000, 0, 0, 11, 39268, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - In Combat - Cast ''Chains of Ice'' (Phase 1)'),
(27383, 0, 8, 9, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Respawn - Say Line 0'),
(27383, 0, 9, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 53, 1, 27383, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Respawn - Start Waypoint Path 27383'),
(27383, 0, 10, 11, 40, 0, 100, 512, 1, 27383, 0, 0, 0, 0, 19, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Point 1 of Path 27383 Reached - Remove Flags Immune To Players & Immune To NPC''s'),
(27383, 0, 11, 12, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 19, 27713, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Point 1 of Path 27383 Reached - Start Attacking'),
(27383, 0, 12, 13, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 19, 27857, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Point 1 of Path 27383 Reached - Set Data 1 1'),
(27383, 0, 13, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 80, 2738300, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Point 1 of Path 27383 Reached - Run Script'),
(27383, 0, 14, 0, 7, 0, 100, 512, 0, 0, 0, 0, 0, 0, 19, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Evade - Remove Flags Immune To Players & Immune To NPC''s'),
(27383, 0, 15, 0, 21, 0, 100, 0, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Reached Home - Set Event Phase 1'),
(27383, 0, 16, 17, 6, 0, 100, 512, 0, 0, 0, 0, 0, 0, 15, 12473, 0, 0, 0, 0, 0, 17, 0, 100, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Just Died - Quest Credit ''An End And A Beginning'''),
(27383, 0, 17, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 45, 3, 3, 0, 0, 0, 0, 19, 27857, 0, 0, 0, 0, 0, 0, 0, 'Thel''zan the Duskbringer - On Just Died - Set Data 3 3');
