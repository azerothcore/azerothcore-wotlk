-- DB update 2026_12_04_01 -> 2026_12_05_00
--
DELETE FROM `disables` WHERE `sourceType` = 7 AND `entry` IN (178364, 178365, 178925, 178927, 178940, 178943, 178955, 179044, 179064, 179286, 179287, 179424, 179425, 179435, 179436, 179446, 180418, 184380, 184381, 184382, 191311, 195131, 195439);
INSERT INTO `disables` (`sourceType`, `entry`, `flags`, `params_0`, `params_1`, `comment`) VALUES
(7, 178364, 0, '', '', 'Alterac Valley: Horde Banner (graveyard) - ignore LoS'),
(7, 178365, 0, '', '', 'Alterac Valley: Alliance Banner (graveyard) - ignore LoS'),
(7, 178925, 0, '', '', 'Alterac Valley: Alliance Banner (tower) - ignore LoS'),
(7, 178927, 0, '', '', 'Alterac Valley: Alliance Tower Banner (big) - ignore LoS'),
(7, 178940, 0, '', '', 'Alterac Valley: Contested Banner (Alliance tower) - ignore LoS'),
(7, 178943, 0, '', '', 'Alterac Valley: Horde Banner (tower) - ignore LoS'),
(7, 178955, 0, '', '', 'Alterac Valley: Horde Tower Banner (big) - ignore LoS'),
(7, 179044, 0, '', '', 'Alterac Valley: Snowfall Alliance Banner - ignore LoS'),
(7, 179064, 0, '', '', 'Alterac Valley: Snowfall Horde Banner - ignore LoS'),
(7, 179286, 0, '', '', 'Alterac Valley: Contested Banner (Alliance graveyard) - ignore LoS'),
(7, 179287, 0, '', '', 'Alterac Valley: Contested Banner (Horde graveyard) - ignore LoS'),
(7, 179424, 0, '', '', 'Alterac Valley: Snowfall Alliance Pre-Banner - ignore LoS'),
(7, 179425, 0, '', '', 'Alterac Valley: Snowfall Horde Pre-Banner - ignore LoS'),
(7, 179435, 0, '', '', 'Alterac Valley: Contested Banner (Horde tower) - ignore LoS'),
(7, 179436, 0, '', '', 'Alterac Valley: Horde Tower Pre-Banner - ignore LoS'),
(7, 179446, 0, '', '', 'Alterac Valley: Alliance Tower Pre-Banner - ignore LoS'),
(7, 180418, 0, '', '', 'Alterac Valley: Snowfall Banner - ignore LoS'),
(7, 184380, 0, '', '', 'Eye of the Storm: Visual Banner (Horde) - ignore LoS'),
(7, 184381, 0, '', '', 'Eye of the Storm: Visual Banner (Alliance) - ignore LoS'),
(7, 184382, 0, '', '', 'Eye of the Storm: Visual Banner (Neutral) - ignore LoS'),
(7, 191311, 0, '', '', 'Strand of the Ancients: Flagpole - ignore LoS'),
(7, 195131, 0, '', '', 'Isle of Conquest: Flagpole - ignore LoS'),
(7, 195439, 0, '', '', 'Isle of Conquest: Flagpole - ignore LoS');
