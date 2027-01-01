-- DB update 2026_12_31_05 -> 2026_12_31_06
-- Duskwing Eagle, as a vehicle it ignores combat without an AI set here
UPDATE `creature_template` SET `AIName` = 'AggressorAI' WHERE `entry` = 23693;
