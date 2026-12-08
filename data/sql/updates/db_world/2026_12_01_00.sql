-- DB update 2026_11_30_02 -> 2026_12_01_00
--
-- Faerie Fire and Faerie Fire (Feral) are already exclusive through Minor Armor Debuffs (1019) and Spell Hit Debuffs (1051).
-- A same-effect rule on 1016 claimed either their armor or their spell hit effect, letting it stack with the other group's debuffs.
DELETE FROM `spell_group_stack_rules` WHERE `group_id` = 1016;
