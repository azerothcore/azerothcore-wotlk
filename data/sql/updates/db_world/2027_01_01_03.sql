-- DB update 2027_01_01_02 -> 2027_01_01_03
-- Wintergrasp workshops: these Horde banners belong to the Horde workshop phase (16), not to the Alliance keep phase (128)
UPDATE `gameobject` SET `phaseMask` = 16 WHERE `guid` IN (75185, 75193) AND `id` IN (192440, 192452);
