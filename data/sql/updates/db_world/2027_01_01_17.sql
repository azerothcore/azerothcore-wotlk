-- DB update 2027_01_01_16 -> 2027_01_01_17
-- Summons that are skipped while the creature is there, the Zol'Maz Gate and the water wells
DELETE FROM `event_scripts` WHERE `id` IN (466, 467, 468, 747, 3839, 10554, 11206, 15014, 16103, 18014, 18940, 19410, 20723, 21997);

DELETE FROM `event_script_names` WHERE `Id` IN (466, 467, 468, 747, 3839, 10554, 11206, 15014, 16103, 18014, 18940, 19410, 20723, 21997);
INSERT INTO `event_script_names` (`Id`, `ScriptName`) VALUES
(466, 'SmartEventTrigger'),
(467, 'SmartEventTrigger'),
(468, 'SmartEventTrigger'),
(747, 'SmartEventTrigger'),
(3839, 'SmartEventTrigger'),
(10554, 'SmartEventTrigger'),
(11206, 'SmartEventTrigger'),
(15014, 'SmartEventTrigger'),
(16103, 'SmartEventTrigger'),
(18014, 'SmartEventTrigger'),
(18940, 'SmartEventTrigger'),
(19410, 'SmartEventTrigger'),
(20723, 'SmartEventTrigger'),
(21997, 'SmartEventTrigger');

DELETE FROM `smart_scripts` WHERE `source_type` = 3 AND `entryorguid` IN (466, 467, 468, 747, 3839, 10554, 11206, 15014, 16103, 18014, 18940, 19410, 20723, 21997);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(466, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 70, 0, 0, 0, 0, 0, 0, 14, 46424, 2904, 0, 0, 0, 0, 0, 0, 'Cleanse Winterhoof Well - On Event 466 - Respawn Gameobject \'Water Well Cleansing Aura\''),
(467, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 70, 0, 0, 0, 0, 0, 0, 14, 46425, 2904, 0, 0, 0, 0, 0, 0, 'Cleanse Thunderhorn Well - On Event 467 - Respawn Gameobject \'Water Well Cleansing Aura\''),
(468, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 70, 0, 0, 0, 0, 0, 0, 14, 46429, 2904, 0, 0, 0, 0, 0, 0, 'Cleanse Wildmane Well - On Event 468 - Respawn Gameobject \'Water Well Cleansing Aura\''),
(747, 3, 0, 0, 87, 0, 100, 0, 5000, 0, 0, 0, 0, 0, 12, 4490, 1, 900000, 0, 0, 2, 8, 0, 0, 0, 0, -5589.63, -1575.89, 11.75, 6.02, 'Harpy Foodstuffs - On Event 747 (5s) - Summon Creature \'Grenka Bloodscreech\''),
(3839, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 9598, 1, 2000000, 0, 0, 2, 8, 0, 0, 0, 0, 5998.7, -1208, 377.75, 0.36, 'Summon Ancient Spirits - On Event 3839 - Summon Creature \'Arei\''),
(10554, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 17207, 1, 3000000, 0, 0, 2, 8, 0, 0, 0, 0, -12132.446289, 964.982422, 5.194236, 5.130559, 'Summon Naias - On Event 10554 - Summon Creature \'Naias\''),
(11206, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 17915, 1, 3000000, 0, 0, 2, 8, 0, 0, 0, 0, 3678, -3639, 140, 0, 'Douse Eternal Flame - On Event 11206 - Summon Creature \'[PH] Invis Paladin Quest Credit\''),
(11206, 3, 1, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 900, 0, 0, 0, 0, 0, 14, 50472, 182072, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Large Chapel Fire\''),
(11206, 3, 2, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 900, 0, 0, 0, 0, 0, 14, 50471, 182072, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Large Chapel Fire\''),
(11206, 3, 3, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 900, 0, 0, 0, 0, 0, 14, 50470, 182072, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Large Chapel Fire\''),
(11206, 3, 4, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50469, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 5, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50468, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 6, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50467, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 7, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50466, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 8, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50465, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 9, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50464, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 10, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50463, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 11, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50462, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 12, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50461, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 13, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50460, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 14, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50459, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 15, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50457, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 16, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50456, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(11206, 3, 17, 0, 87, 0, 100, 0, 1000, 0, 0, 0, 0, 0, 70, 1200, 0, 0, 0, 0, 0, 14, 50455, 182071, 0, 0, 0, 0, 0, 0, 'Douse Eternal Flame - On Event 11206 (1s) - Respawn Gameobject \'Small Chapel Fire\''),
(15014, 3, 0, 0, 87, 0, 100, 0, 4000, 0, 0, 0, 0, 0, 12, 21838, 1, 600000, 0, 0, 2, 8, 0, 0, 0, 0, -3788.8564, 3507.526, 286.88455, 3.159045934677124, 'Summon Terokk - On Event 15014 (4s) - Summon Creature \'Terokk\''),
(16103, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 24500, 1, 300000, 0, 0, 2, 8, 0, 0, 0, 0, 2321.08, -5260.12, 221.109, 0.24883, 'Fresh Barbfish Bait - On Event 16103 - Summon Creature \'Frostfin\''),
(18014, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 27476, 1, 600000, 0, 0, 2, 8, 0, 0, 0, 0, 3098.4, -1253.4, 11.44, 2.21, 'Orik\'s Song - On Event 18014 - Summon Creature \'Captain Luc Valonforth\''),
(18940, 3, 0, 0, 87, 0, 100, 0, 6000, 0, 0, 0, 0, 0, 9, 0, 180000, 0, 0, 0, 0, 14, 57571, 190784, 0, 0, 0, 0, 0, 0, 'Tiki Dervish Ceremony - On Event 18940 (6s) - Activate Gameobject \'Zol\'Maz Gate\''),
(19410, 3, 0, 0, 87, 0, 100, 0, 2000, 0, 0, 0, 0, 0, 12, 29775, 1, 600000, 0, 0, 2, 8, 0, 0, 0, 0, 7991.81, -827.6, 968.263, 2.897, 'Charged Disk - On Event 19410 (2s) - Summon Creature \'Archivist Mechaton\''),
(20723, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 32588, 1, 180000, 0, 0, 2, 8, 0, 0, 0, 0, 6351.499, 2306.3413, 475.05063, 1.1115311, 'Arthas 2 - On Event 20723 - Summon Creature \'Illidan Stormrage\''),
(21997, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 34965, 1, 180000, 0, 0, 2, 8, 0, 0, 0, 0, 10182, 1183.42, 76.2, 5.93, 'Summon the Mistcaller - On Event 21997 - Summon Creature \'Mistcaller Yngvar\'');

-- Warlord Zol'Maz
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 28902;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(28902, 0, 0, 0, 38, 0, 100, 0, 0, 1, 0, 0, 0, 0, 1, 1, 7000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - On Data Set 0 1 - Say Line 1'),
(28902, 0, 1, 2, 52, 0, 100, 0, 1, 28902, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - On Text 1 Over - Say Line 2'),
(28902, 0, 2, 3, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 19, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - On Text 1 Over - Remove Unit Flags'),
(28902, 0, 3, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - On Text 1 Over - Start Attacking'),
(28902, 0, 5, 0, 6, 0, 100, 512, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0, 14, 57571, 190784, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - On Just Died - Reset Gameobject'),
(28902, 0, 6, 0, 25, 0, 100, 512, 0, 0, 0, 0, 0, 0, 18, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - On Reset - Set Unit Flags'),
(28902, 0, 7, 0, 21, 0, 100, 512, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0, 14, 57571, 190784, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - On Reached Home - Reset Gameobject'),
(28902, 0, 10, 0, 9, 0, 100, 0, 0, 0, 0, 0, 8, 25, 11, 32323, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - Within Range 8-25yd - Cast Charge'),
(28902, 0, 11, 12, 2, 0, 100, 1, 0, 20, 0, 0, 0, 0, 11, 8599, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - Between 0-20% Health - Cast Enrage'),
(28902, 0, 12, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - Between 0-20% Health - Say Line 0'),
(28902, 0, 13, 0, 0, 0, 100, 0, 12000, 12000, 20000, 20000, 0, 0, 11, 54670, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - In Combat - Cast Decapitate'),
(28902, 0, 14, 0, 2, 0, 100, 1, 0, 35, 0, 0, 0, 0, 11, 40546, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Warlord Zol\'Maz - Between Health 0-35% - Cast Retaliation');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 3 AND `SourceEntry` IN (747, 3839, 11206, 15014, 16103, 18014, 19410, 20723, 21997);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, 747, 3, 0, 29, 1, 4490, 60, 0, 1, 0, 0, '', 'Event 747 - Summon \'Grenka Bloodscreech\' only if none is alive within 60 yards'),
(22, 1, 3839, 3, 0, 29, 1, 9598, 60, 0, 1, 0, 0, '', 'Event 3839 - Summon \'Arei\' only if none is alive within 60 yards'),
(22, 1, 11206, 3, 0, 29, 1, 17915, 60, 0, 1, 0, 0, '', 'Event 11206 - Summon \'[PH] Invis Paladin Quest Credit\' only if none is alive within 60 yards'),
(22, 1, 15014, 3, 0, 29, 0, 21838, 60, 0, 1, 0, 0, '', 'Event 15014 - Summon \'Terokk\' only if none is alive within 60 yards'),
(22, 1, 16103, 3, 0, 29, 1, 24500, 60, 0, 1, 0, 0, '', 'Event 16103 - Summon \'Frostfin\' only if none is alive within 60 yards'),
(22, 1, 18014, 3, 0, 29, 1, 27476, 60, 0, 1, 0, 0, '', 'Event 18014 - Summon \'Captain Luc Valonforth\' only if none is alive within 60 yards'),
(22, 1, 19410, 3, 0, 30, 0, 191762, 60, 0, 0, 0, 0, '', 'Event 19410 - Summon \'Archivist Mechaton\' only within 60 yards of \'Floor Glyph\''),
(22, 1, 19410, 3, 0, 29, 0, 29775, 60, 0, 1, 0, 0, '', 'Event 19410 - Summon \'Archivist Mechaton\' only if none is alive within 60 yards'),
(22, 1, 20723, 3, 0, 29, 0, 32588, 60, 0, 1, 0, 0, '', 'Event 20723 - Summon \'Illidan Stormrage\' only if none is alive within 60 yards'),
(22, 1, 21997, 3, 0, 29, 1, 34965, 60, 0, 1, 0, 0, '', 'Event 21997 - Summon \'Mistcaller Yngvar\' only if none is alive within 60 yards');
