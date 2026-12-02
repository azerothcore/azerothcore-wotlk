-- DB update 2026_12_01_01 -> 2026_12_02_00
-- Victorious (32216): spell_warr_victory_rush removes it on cast; a charge drop on the Victory Rush
-- hit also strips the Victorious its own killing blow just granted.
DELETE FROM `spell_proc` WHERE `SpellId` = 32216;
