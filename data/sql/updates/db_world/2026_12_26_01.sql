-- DB update 2026_12_26_00 -> 2026_12_26_01
-- Lightning Shield (Sjonnir the Ironshaper, normal and heroic): 2 sec internal cooldown
DELETE FROM `spell_proc` WHERE `SpellId` IN (50831, 59845);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(50831, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 2000, 0),
(59845, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 2000, 0);
