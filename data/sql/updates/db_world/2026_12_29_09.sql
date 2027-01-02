-- DB update 2026_12_29_08 -> 2026_12_29_09
-- Coreiel (21474) and Aldraan (21485), Halaa: one weapon every 10 minutes, so the 3 are back in 30 minutes
UPDATE `npc_vendor` SET `incrtime` = 600 WHERE `entry` = 21474 AND `item` IN (30568, 30570) AND `ExtendedCost` = 0;
UPDATE `npc_vendor` SET `incrtime` = 600 WHERE `entry` = 21485 AND `item` IN (30597, 30599) AND `ExtendedCost` = 0;
