-- DB update 2026_12_31_00 -> 2026_12_31_01
-- Scourge Deathcharger, as a vehicle it ignores combat without an AI set here
UPDATE `creature_template` SET `AIName` = 'AggressorAI' WHERE `entry` = 32490;
