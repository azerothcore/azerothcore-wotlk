-- Grasp of the Emerald Dream: hitting the PvP flagged spirit (faction 250 assists players) must not PvP flag the player
DELETE FROM `spell_custom_attr` WHERE `spell_id` = 39601;
INSERT INTO `spell_custom_attr` (`spell_id`, `attributes`) VALUES
(39601, 128);

-- The idle spirit must stay invisible until the escort morphs it
UPDATE `creature_template_model` SET `Probability` = 0 WHERE `CreatureID` = 22916 AND `Idx` = 0;

DELETE FROM `creature_text` WHERE `CreatureID` = 22916 AND `GroupID` BETWEEN 1 AND 5;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(22916, 1, 0, 'A shadowy, sinister presence has invaded the Emerald Dream. Its power is poised to spill over into our world, $n. We must oppose it! That\'s why I cannot accompany you in person.', 12, 0, 100, 1, 0, 0, 20559, 0, 'Clintar Dreamwalker\'s Spirit - SAY_START'),
(22916, 2, 0, 'The Emerald Dream will never be yours!', 12, 0, 100, 0, 0, 0, 20568, 0, 'Clintar Dreamwalker\'s Spirit - SAY_AGGRO'),
(22916, 2, 1, 'Begone from this place!', 12, 0, 100, 0, 0, 0, 20567, 0, 'Clintar Dreamwalker\'s Spirit - SAY_AGGRO'),
(22916, 3, 0, 'That\'s the first relic, but there are still two more. Follow me, $n.', 12, 0, 100, 0, 0, 0, 20563, 0, 'Clintar Dreamwalker\'s Spirit - SAY_RELIC_1'),
(22916, 4, 0, 'I\'ve recovered the second relic. Take a moment to rest, and then we\'ll continue to the last reliquary.', 12, 0, 100, 0, 0, 0, 20564, 0, 'Clintar Dreamwalker\'s Spirit - SAY_RELIC_2'),
(22916, 5, 0, 'We have all three of the relics, but my energy is rapidly fading. We must make our way back to Dreamwarden Lurosa! He will let you know what to do next.', 12, 0, 100, 0, 0, 0, 20596, 0, 'Clintar Dreamwalker\'s Spirit - SAY_RELIC_3');

DELETE FROM `spell_script_names` WHERE `spell_id` = 39601 AND `ScriptName` = 'spell_grasp_of_the_emerald_dream';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(39601, 'spell_grasp_of_the_emerald_dream');

-- Clintar Dreamwalker: the spawned spirit is started by Grasp of the Emerald Dream, so no spirit is summoned on quest accept
DELETE FROM `smart_scripts` WHERE `entryorguid` = 22834 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(22834, 0, 0, 0, 20, 0, 100, 512, 10964, 0, 0, 0, 0, 0, 80, 2283400, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Clintar Dreamwalker - On Quest \'Waking the Sleeper\' Finished - Run Script'),
(22834, 0, 1, 0, 19, 0, 100, 0, 10965, 0, 0, 0, 0, 0, 69, 3, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 7459.47, -3122.79, 439.485, 5.84588, 'Clintar Dreamwalker - On Quest \'No Mere Dream\' Taken - Move To Position'),
(22834, 0, 2, 3, 34, 0, 100, 512, 8, 3, 0, 0, 0, 0, 90, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Clintar Dreamwalker - On Reached Point 3 - Set Flag Standstate Sleep'),
(22834, 0, 3, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Clintar Dreamwalker - On Reached Point 3 - Set Event Phase 0');
