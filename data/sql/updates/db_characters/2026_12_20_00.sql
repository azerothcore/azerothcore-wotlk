-- DB update 2026_11_27_00 -> 2026_12_20_00
--
-- A spell cooldown can now be owned by the item entry that grants it, so two items granting one spell hold their own
-- cooldown at the same time. `character_spell_cooldown` therefore keys a row by the item as well as by the spell.
-- Reversal: delete the rows sharing (guid, spell), then
-- ALTER TABLE `character_spell_cooldown` DROP PRIMARY KEY, ADD PRIMARY KEY (`guid`, `spell`);
--
ALTER TABLE `character_spell_cooldown` DROP PRIMARY KEY, ADD PRIMARY KEY (`guid`, `spell`, `item`);
