-- DB update 2026_12_30_12 -> 2026_12_30_13
-- Brunnhildar Warbear, as a vehicle it ignores combat without an AI set here
UPDATE `creature_template` SET `AIName` = 'AggressorAI' WHERE `entry` = 29500;
