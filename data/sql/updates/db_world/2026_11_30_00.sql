-- DB update 2026_11_29_05 -> 2026_11_30_00
-- koKR locale rows for texts with a BroadcastTextId: the core reads the broadcast text locale instead, so these are never used
DELETE `ctl` FROM `creature_text_locale` `ctl`
INNER JOIN `creature_text` `ct` ON `ct`.`CreatureID` = `ctl`.`CreatureID` AND `ct`.`GroupID` = `ctl`.`GroupID` AND `ct`.`ID` = `ctl`.`ID`
WHERE `ctl`.`Locale` = 'koKR' AND `ct`.`BroadcastTextId` <> 0;

UPDATE `npc_text_locale` `l` INNER JOIN `npc_text` `t` ON `t`.`ID` = `l`.`ID` SET
`l`.`Text0_0` = IF(`t`.`BroadcastTextID0` = 0, `l`.`Text0_0`, NULL), `l`.`Text0_1` = IF(`t`.`BroadcastTextID0` = 0, `l`.`Text0_1`, NULL),
`l`.`Text1_0` = IF(`t`.`BroadcastTextID1` = 0, `l`.`Text1_0`, NULL), `l`.`Text1_1` = IF(`t`.`BroadcastTextID1` = 0, `l`.`Text1_1`, NULL),
`l`.`Text2_0` = IF(`t`.`BroadcastTextID2` = 0, `l`.`Text2_0`, NULL), `l`.`Text2_1` = IF(`t`.`BroadcastTextID2` = 0, `l`.`Text2_1`, NULL),
`l`.`Text3_0` = IF(`t`.`BroadcastTextID3` = 0, `l`.`Text3_0`, NULL), `l`.`Text3_1` = IF(`t`.`BroadcastTextID3` = 0, `l`.`Text3_1`, NULL),
`l`.`Text4_0` = IF(`t`.`BroadcastTextID4` = 0, `l`.`Text4_0`, NULL), `l`.`Text4_1` = IF(`t`.`BroadcastTextID4` = 0, `l`.`Text4_1`, NULL),
`l`.`Text5_0` = IF(`t`.`BroadcastTextID5` = 0, `l`.`Text5_0`, NULL), `l`.`Text5_1` = IF(`t`.`BroadcastTextID5` = 0, `l`.`Text5_1`, NULL),
`l`.`Text6_0` = IF(`t`.`BroadcastTextID6` = 0, `l`.`Text6_0`, NULL), `l`.`Text6_1` = IF(`t`.`BroadcastTextID6` = 0, `l`.`Text6_1`, NULL),
`l`.`Text7_0` = IF(`t`.`BroadcastTextID7` = 0, `l`.`Text7_0`, NULL), `l`.`Text7_1` = IF(`t`.`BroadcastTextID7` = 0, `l`.`Text7_1`, NULL)
WHERE `l`.`Locale` = 'koKR';

DELETE FROM `npc_text_locale` WHERE `Locale` = 'koKR'
AND `Text0_0` IS NULL AND `Text0_1` IS NULL AND `Text1_0` IS NULL AND `Text1_1` IS NULL
AND `Text2_0` IS NULL AND `Text2_1` IS NULL AND `Text3_0` IS NULL AND `Text3_1` IS NULL
AND `Text4_0` IS NULL AND `Text4_1` IS NULL AND `Text5_0` IS NULL AND `Text5_1` IS NULL
AND `Text6_0` IS NULL AND `Text6_1` IS NULL AND `Text7_0` IS NULL AND `Text7_1` IS NULL;

UPDATE `gossip_menu_option_locale` `l` INNER JOIN `gossip_menu_option` `o` ON `o`.`MenuID` = `l`.`MenuID` AND `o`.`OptionID` = `l`.`OptionID` SET
`l`.`OptionText` = IF(`o`.`OptionBroadcastTextID` = 0, `l`.`OptionText`, NULL),
`l`.`BoxText` = IF(`o`.`BoxBroadcastTextID` = 0, `l`.`BoxText`, NULL)
WHERE `l`.`Locale` = 'koKR';

DELETE FROM `gossip_menu_option_locale` WHERE `Locale` = 'koKR' AND `OptionText` IS NULL AND `BoxText` IS NULL;
