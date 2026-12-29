--
-- Shattered Sun Pendant of Restoration: heals over time count too, as in the spell data (0x44000)
UPDATE `spell_proc` SET `ProcFlags` = 0 WHERE `SpellId` = 45484;
