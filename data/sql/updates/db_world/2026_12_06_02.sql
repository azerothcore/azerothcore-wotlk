-- DB update 2026_12_06_01 -> 2026_12_06_02
-- Necrosis and Blood-Caked Blade also proc from Rune Strike (Patch 3.3.3)
UPDATE `spell_proc` SET `SpellFamilyName` = 15, `SpellFamilyMask1` = 0x20000000, `ProcFlags` = 0x4 | 0x10, `SpellPhaseMask` = 0x2 WHERE `SpellId` IN (-51459, -49219);
