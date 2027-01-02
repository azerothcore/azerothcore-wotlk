-- DB update 2027_01_01_07 -> 2027_01_01_08
-- Vehicles ignore combat without an AI set here: Bloodmist, Stormcrest Eagle, Icefury, Plaguehoof
UPDATE `creature_template` SET `AIName` = 'AggressorAI' WHERE `entry` IN (26585, 30013, 31224, 31225);

-- Cockroach, also a vehicle, should run away like other critters
UPDATE `creature_template` SET `AIName` = 'CritterAI' WHERE `entry` = 26525;
