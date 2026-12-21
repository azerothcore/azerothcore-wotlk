--
-- Val'kyr Shadowguard (10N/25N/10H/25H): 7 * 0.642857 = 4.5 yd/s.
-- Ported from TrinityCore, not sniffed; heroic speed unconfirmed.
UPDATE `creature_template` SET `speed_run` = 0.642857 WHERE `entry` IN (36609, 39120, 39121, 39122);
