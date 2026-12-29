-- DB update 2026_12_29_01 -> 2026_12_29_02
-- Druid (TrainerId 33): Bear Form (5487) and Cat Form (768) prerequisites
-- matching spell_required so the trainer window displays the requirement and keeps these spells unavailable
UPDATE `trainer_spell` SET `ReqAbility1` = 5487 WHERE `TrainerId` = 33 AND `SpellId` IN (99, 779, 5209, 5211, 5229, 22842, 33745, 62600);
UPDATE `trainer_spell` SET `ReqAbility1` = 768 WHERE `TrainerId` = 33 AND `SpellId` IN (1079, 1082, 1822, 1850, 5215, 5217, 5221, 5225, 6785, 8998, 9005, 20719, 22568, 22570, 52610, 62078);

-- Warrior (TrainerId 1): Defensive Stance (71) and Berserker Stance (2458) prerequisites
UPDATE `trainer_spell` SET `ReqAbility1` = 71, `VerifiedBuild` = 51943 WHERE `TrainerId` = 1 AND `SpellId` IN (676, 871, 2565, 6572);
UPDATE `trainer_spell` SET `ReqAbility1` = 2458, `VerifiedBuild` = 51943 WHERE `TrainerId` = 1 AND `SpellId` IN (1680, 1719, 6552, 20252);

-- Warlock (TrainerId 31): Drain Soul Rank 1 (1120) prerequisite for Soul Shard spells
UPDATE `trainer_spell` SET `ReqAbility1` = 1120, `VerifiedBuild` = 51943 WHERE `TrainerId` = 31 AND `SpellId` IN (693, 2362, 6201, 6366, 29858, 29893);

-- Hunter (TrainerId 7): Tame Beast (1515) for Mend Pet (Rank 1), Aspect of the Hawk Rank 8 (27044) for Aspect of the Dragonhawk (Rank 1)
UPDATE `trainer_spell` SET `ReqAbility1` = 1515, `VerifiedBuild` = 54261 WHERE `TrainerId` = 7 AND `SpellId` = 136;
UPDATE `trainer_spell` SET `ReqAbility1` = 27044, `VerifiedBuild` = 54261 WHERE `TrainerId` = 7 AND `SpellId` = 61846;

-- Mage (TrainerId 16): Arcane Intellect Rank 5 (10157) for Arcane Brilliance (Rank 1),
-- Conjure Food Rank 8 (33717) for Conjure Refreshment (Rank 1),
-- Conjure Water Rank 9 (27090) and Conjure Food Rank 8 (33717) for Ritual of Refreshment (Rank 1)
UPDATE `trainer_spell` SET `ReqAbility1` = 10157, `VerifiedBuild` = 46158 WHERE `TrainerId` = 16 AND `SpellId` = 23028;
UPDATE `trainer_spell` SET `ReqAbility1` = 33717, `VerifiedBuild` = 46158 WHERE `TrainerId` = 16 AND `SpellId` = 42955;
UPDATE `trainer_spell` SET `ReqAbility1` = 27090, `ReqAbility2` = 33717, `VerifiedBuild` = 46158 WHERE `TrainerId` = 16 AND `SpellId` = 43987;

-- Armorsmith (TrainerId 104, 124): previous tier BoP recipe prerequisites for TBC armor upgrades
UPDATE `trainer_spell` SET `ReqAbility2` = 34529, `VerifiedBuild` = 46248 WHERE `TrainerId` IN (104, 124) AND `SpellId` = 34530;
UPDATE `trainer_spell` SET `ReqAbility2` = 34533, `VerifiedBuild` = 46248 WHERE `TrainerId` IN (104, 124) AND `SpellId` = 34534;
UPDATE `trainer_spell` SET `ReqAbility2` = 34530, `VerifiedBuild` = 46248 WHERE `TrainerId` IN (104, 124) AND `SpellId` = 36256;
UPDATE `trainer_spell` SET `ReqAbility2` = 34534, `VerifiedBuild` = 46248 WHERE `TrainerId` IN (104, 124) AND `SpellId` = 36257;
