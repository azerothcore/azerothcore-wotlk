-- DB update 2026_12_23_02 -> 2026_12_23_03
UPDATE `spell_proc` SET `ProcFlags` = `ProcFlags` | 0x4000 WHERE `SpellId` = 63320;
