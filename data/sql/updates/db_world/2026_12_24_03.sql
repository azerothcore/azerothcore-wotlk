-- DB update 2026_12_24_02 -> 2026_12_24_03
--
UPDATE `trainer_spell` SET `ReqAbility1` = 33388 WHERE `SpellId` = 33391 AND `TrainerId` IN (35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46);
UPDATE `trainer_spell` SET `ReqAbility1` = 33391 WHERE `SpellId` = 34090 AND `TrainerId` IN (35, 36);
UPDATE `trainer_spell` SET `ReqAbility1` = 34090 WHERE `SpellId` = 34091 AND `TrainerId` IN (35, 36);
UPDATE `trainer_spell` SET `ReqAbility1` = 34090 WHERE `SpellId` = 54197 AND `TrainerId` = 36;
