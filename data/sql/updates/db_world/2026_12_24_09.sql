-- DB update 2026_12_24_08 -> 2026_12_24_09
-- Heroic Strike (Rank 2): flat threat
UPDATE `spell_threat` SET `flatMod` = 28 WHERE `entry` = 284;
