-- DB update 2026_12_24_07 -> 2026_12_24_08
-- Naxxramas: Anub'Rekhan and Grand Widow Faerlina entrance greetings
DELETE FROM `areatrigger_scripts` WHERE `entry` IN (4115, 4119);
INSERT INTO `areatrigger_scripts` (`entry`, `ScriptName`) VALUES
(4115, 'at_faerlina_entrance'),
(4119, 'at_anubrekhan_entrance');
