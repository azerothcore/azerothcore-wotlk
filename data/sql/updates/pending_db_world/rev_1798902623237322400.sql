-- Windyreed Village huts: the sniffs show Living Fire (31927) hitting one Windyreed Spell Focus per hut
UPDATE `gameobject` SET `id` = 182140 WHERE `guid` = 99918 AND `id` = 300077;
UPDATE `gameobject` SET `id` = 182141 WHERE `guid` = 99919 AND `id` = 300077;
UPDATE `gameobject` SET `id` = 182142 WHERE `guid` = 99920 AND `id` = 300077;
UPDATE `gameobject` SET `id` = 182143 WHERE `guid` = 99921 AND `id` = 300077;

-- TEMP Legion Antenna: nothing casts the spells that need this focus (33644, 33742)
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99928 AND 99934 AND `id` = 300085;

-- Drop-Off Point: duplicate of 180659 (guid 268871) at the same position
DELETE FROM `gameobject` WHERE `guid` = 259239 AND `id` = 401007;

-- Remove the custom templates, including the unspawned second Activate Tram (194438)
DELETE FROM `gameobject_template` WHERE `entry` IN (194438, 300077, 300085, 401007);
DELETE FROM `gameobject_template_addon` WHERE `entry` IN (194438, 300077, 300085, 401007);
DELETE FROM `gameobject_template_locale` WHERE `entry` IN (194438, 300077, 300085, 401007);

-- Dalaran Forge Spell Focus: players smelt up to about 11 yards away in the sniffs, 10 is the usual forge range (estimate)
UPDATE `gameobject_template` SET `Data1` = 10 WHERE `entry` = 30;
