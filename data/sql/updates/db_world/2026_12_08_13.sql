-- DB update 2026_12_08_12 -> 2026_12_08_13
-- Remove stray spell 530 (no SkillLineAbility entry, not listed by the client) from pet trainer 125
DELETE FROM `trainer_spell` WHERE `TrainerId` = 125 AND `SpellId` = 530;
