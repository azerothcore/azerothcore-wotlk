-- Illustration of the Dragon Soul: proc when a spell is cast, not per target hit, DoT or HoT tick or item use
DELETE FROM `spell_proc` WHERE `SpellId` = 60485;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(60485, 0, 0, 0, 0, 0, 0x14000, 0, 1, 0, 0x100, 0, 0, 0, 0, 0);
