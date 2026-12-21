-- DB update 2026_12_20_13 -> 2026_12_21_00
-- Shade of Aran (16524): any early end of his Drink (30024) interrupts the drink phase.
DELETE FROM `spell_script_names` WHERE `spell_id` = 30024 AND `ScriptName` = 'spell_shade_of_aran_drink_aura';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(30024, 'spell_shade_of_aran_drink_aura');

-- Shade of Aran (16524): Dispel Blizzard (29970) stops the Blizzard NPC when the drink phase starts.
-- Phase 2 halts the casts while the 20s end timer keeps running, so the next Blizzard lasts its full time.
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13) AND (`SourceGroup` = 1) AND (`SourceEntry` = 29970);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 29970, 0, 0, 31, 0, 3, 17161, 0, 0, 0, 0, '', 'Dispel Blizzard (29970) can only target Blizzard (Shade of Aran) (17161)');

DELETE FROM `smart_scripts` WHERE (`entryorguid` = 17161) AND (`source_type` = 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(17161, 0, 0, 0, 8, 0, 100, 0, 29969, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Blizzard (Shade of Aran) - On Spellhit \'Summon Blizzard\' - Set Event Phase 1'),
(17161, 0, 1, 0, 60, 1, 100, 0, 1000, 1000, 2000, 2000, 0, 0, 11, 29951, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Blizzard (Shade of Aran) - On Update - Cast \'Blizzard\' (Phase 1)'),
(17161, 0, 2, 0, 60, 3, 100, 0, 20000, 20000, 20000, 20000, 0, 0, 22, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Blizzard (Shade of Aran) - On Update - Set Event Phase 0 (Phase 1 & 2)'),
(17161, 0, 3, 0, 8, 1, 100, 0, 29970, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Blizzard (Shade of Aran) - On Spellhit \'Dispel Blizzard\' - Set Event Phase 2 (Phase 1)');
