-- DB update 2026_12_27_01 -> 2026_12_28_00
-- The declined forms of a pet name can be longer than the name itself
ALTER TABLE `character_pet_declinedname`
    MODIFY COLUMN `genitive` VARCHAR(15) NOT NULL DEFAULT '',
    MODIFY COLUMN `dative` VARCHAR(15) NOT NULL DEFAULT '',
    MODIFY COLUMN `accusative` VARCHAR(15) NOT NULL DEFAULT '',
    MODIFY COLUMN `instrumental` VARCHAR(15) NOT NULL DEFAULT '',
    MODIFY COLUMN `prepositional` VARCHAR(15) NOT NULL DEFAULT '';
