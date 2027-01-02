-- DB update 2027_01_01_08 -> 2027_01_01_09
-- Hidden Shrine (19024): summon six temporary wisps when 'Raene's Cleansing' (1028) is turned in
DELETE FROM `gameobject_summon_groups` WHERE `summonerId` = 19024 AND `summonerType` = 1;
INSERT INTO `gameobject_summon_groups` (`summonerId`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `respawnTime`, `Comment`) VALUES
(19024, 1, 0, 19538, 2779.462646484375, -1552.0814208984375, 265.366546630859375, 5.201082706451416015, 0, 0, -0.51503753662109375, 0.857167601585388183, 17, 'Hidden Shrine - Small Wisp'),
(19024, 1, 0, 19538, 2780.1142578125, -1552.7923583984375, 266.250152587890625, 0.663223206996917724, 0, 0, 0.325567245483398437, 0.945518851280212402, 17, 'Hidden Shrine - Small Wisp'),
(19024, 1, 0, 19539, 2779.81689453125, -1552.46875, 263.936492919921875, 4.852017402648925781, 0, 0, -0.65605831146240234, 0.754710197448730468, 12, 'Hidden Shrine - Medium Wisp'),
(19024, 1, 0, 19539, 2781.135986328125, -1553.9073486328125, 267.73992919921875, 4.537858963012695312, 0, 0, -0.76604366302490234, 0.642788589000701904, 12, 'Hidden Shrine - Medium Wisp'),
(19024, 1, 0, 19540, 2780.243896484375, -1552.93408203125, 264.4173583984375, 4.834563255310058593, 0, 0, -0.66261959075927734, 0.748956084251403808, 9, 'Hidden Shrine - Large Wisp'),
(19024, 1, 0, 19540, 2782.03076171875, -1554.467041015625, 266.996063232421875, 5.375615119934082031, 0, 0, -0.4383707046508789, 0.898794233798980712, 9, 'Hidden Shrine - Large Wisp');

UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 19024;

DELETE FROM `smart_scripts` WHERE `entryorguid` = 19024 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(19024, 1, 0, 0, 20, 0, 100, 0, 1028, 0, 0, 0, 0, 0, 241, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Hidden Shrine - On Quest \'Raene\'s Cleansing\' Finished - Summon Gameobject Group 0 \'Wisps\'');
