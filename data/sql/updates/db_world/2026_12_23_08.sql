-- DB update 2026_12_23_07 -> 2026_12_23_08
-- Owlkin Frenzy: ignore the leftover Mage family mask in the client data, so spell damage can proc it
DELETE FROM `spell_proc` WHERE `SpellId` = -48389;
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(-48389, 0, 0, 0, 0, 0, 0, 0x1, 0, 0, 0, 0, 0, 0, 0, 0);
