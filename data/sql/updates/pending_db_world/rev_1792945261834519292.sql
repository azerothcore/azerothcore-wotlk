--
DELETE FROM `spell_custom_attr` WHERE `spell_id` IN (62311, 62457, 62576, 62597, 62602, 62605, 64596, 65370, 69425, 70827);
UPDATE `spell_custom_attr` SET `attributes` = `attributes` & ~512 WHERE `spell_id` = 64619;
