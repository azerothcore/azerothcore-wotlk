-- Tricks of the Trade: only damaging spells consume the threat redirect
DELETE FROM `spell_proc` WHERE `SpellId` = 57934;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(57934, 0, 0, 0, 0, 0, 0, 0x1, 0x2, 0, 0, 0, 0, 0, 0, 0);
