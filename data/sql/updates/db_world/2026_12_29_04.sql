-- DB update 2026_12_29_03 -> 2026_12_29_04
--
-- Shattered Sun Pendant of Restoration: heals over time count too, as in the spell data (0x44000)
UPDATE `spell_proc` SET `ProcFlags` = 0 WHERE `SpellId` = 45484;
