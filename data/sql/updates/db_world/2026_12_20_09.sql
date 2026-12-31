-- DB update 2026_12_20_08 -> 2026_12_20_09
--
-- Highlord Tirion Fordring: tribute chest line after Anub'arak (broadcast text 36134)
UPDATE `creature_text` SET `Text` = 'Champions, you''ve defeated the Trial of the Grand Crusader! Only the most battle tested adventurers could ever hope to complete this Trial. I present to you this tribute chest as a well deserved reward! May the contents serve you well in our upcoming campaign against Arthas in the heart of Icecrown Citadel!', `BroadcastTextId` = 36134 WHERE `CreatureID` = 34996 AND `GroupID` = 18 AND `ID` = 0;
-- Translations of the old text; the broadcast text carries its own
DELETE FROM `creature_text_locale` WHERE `CreatureID` = 34996 AND `GroupID` = 18 AND `ID` = 0;
