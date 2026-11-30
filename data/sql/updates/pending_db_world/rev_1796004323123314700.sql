--
-- Faerie Fire and Faerie Fire (Feral) are already exclusive through Minor Armor Debuffs (1019).
-- A second same-effect group for the same aura let Faerie Fire's armor reduction stack with Sting, Curse of Weakness and Spore Cloud.
DELETE FROM `spell_group_stack_rules` WHERE `group_id` = 1016;
