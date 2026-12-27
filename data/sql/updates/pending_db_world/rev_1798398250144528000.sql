-- Efrem the Faithful: target self when setting and restoring the faction
DELETE FROM `smart_scripts` WHERE `entryorguid` = 30081 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(30081, 0, 0, 0, 1, 0, 100, 0, 500, 1000, 600000, 600000, 0, 0, 11, 17232, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cast Devotion Aura on Spawn'),
(30081, 0, 1, 0, 2, 0, 100, 1, 0, 50, 0, 0, 0, 0, 11, 17233, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cast Lay on Hands at 50% HP'),
(30081, 0, 2, 0, 0, 0, 100, 0, 3300, 5500, 16000, 17600, 0, 0, 11, 14518, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Cast Crusader Strike'),
(30081, 0, 3, 0, 0, 0, 80, 0, 9900, 9900, 21000, 32000, 0, 0, 11, 13005, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Cast Hammer of Justice'),
(30081, 0, 4, 5, 62, 0, 100, 512, 9869, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'On gossip select - Close gossip'),
(30081, 0, 5, 6, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 42, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On link - Set invincible'),
(30081, 0, 6, 7, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 19, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On link - Remove flags 256+512'),
(30081, 0, 7, 8, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On link - Set faction hostile'),
(30081, 0, 8, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On link - Talk'),
(30081, 0, 9, 10, 2, 0, 100, 512, 0, 1, 0, 0, 0, 0, 33, 30081, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'On 1 hp - Give killcredit'),
(30081, 0, 10, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On link - Evade'),
(30081, 0, 11, 0, 7, 0, 100, 512, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On Evade - Restore faction');
-- Sigrid Iceborn: target self when setting and restoring the faction
DELETE FROM `smart_scripts` WHERE `entryorguid` = 30086 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(30086, 0, 0, 0, 4, 0, 100, 513, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Set Phase 1 on Aggro'),
(30086, 0, 1, 0, 4, 1, 100, 513, 0, 0, 0, 0, 0, 0, 21, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stop Moving on Aggro'),
(30086, 0, 2, 0, 4, 1, 100, 1, 0, 0, 0, 0, 0, 0, 11, 61168, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Cast Throw on Aggro'),
(30086, 0, 3, 0, 9, 1, 100, 0, 0, 0, 3500, 4100, 5, 30, 11, 61168, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Cast Throw'),
(30086, 0, 4, 0, 9, 1, 100, 512, 0, 0, 0, 0, 30, 100, 21, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Start Moving when not in Throw Range'),
(30086, 0, 5, 0, 9, 1, 100, 512, 0, 0, 0, 0, 9, 15, 21, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stop Moving at 15 Yards'),
(30086, 0, 6, 0, 9, 1, 100, 512, 0, 0, 0, 0, 0, 5, 21, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Start Moving when not in Throw Range'),
(30086, 0, 7, 0, 9, 1, 100, 512, 0, 0, 0, 0, 5, 30, 21, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stop Moving when in Throw Range'),
(30086, 0, 8, 0, 0, 1, 100, 0, 3000, 7000, 13000, 16700, 0, 0, 11, 61164, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Cast Impale'),
(30086, 0, 9, 0, 13, 1, 100, 0, 12000, 18000, 0, 0, 0, 0, 11, 57635, 0, 0, 0, 0, 0, 6, 1, 0, 0, 0, 0, 0, 0, 0, 'Cast Disengage on Target Spellcast'),
(30086, 0, 10, 0, 1, 0, 100, 0, 500, 1000, 600000, 600000, 0, 0, 11, 61165, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Cast Frostbite Weapon on Spawn'),
(30086, 0, 11, 12, 62, 0, 100, 512, 9870, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'On gossip select - Close gossip'),
(30086, 0, 12, 13, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 42, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On link - Set invincible'),
(30086, 0, 13, 14, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 19, 768, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On link - Remove flags 256+512'),
(30086, 0, 14, 15, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 2, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On link - Set faction hostile'),
(30086, 0, 15, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On link - Talk'),
(30086, 0, 16, 17, 2, 0, 100, 512, 0, 1, 0, 0, 0, 0, 33, 30086, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'On 1 hp - Give killcredit'),
(30086, 0, 17, 18, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On link - Talk'),
(30086, 0, 18, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On link - Evade'),
(30086, 0, 19, 0, 7, 0, 100, 512, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'On Evade - Restore faction');
