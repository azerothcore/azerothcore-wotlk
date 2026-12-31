-- DB update 2026_12_18_05 -> 2026_12_18_06
--
-- .reload spawn_group also reloads spawn_group_entry, and keeps the entry of members still spawned
UPDATE `command` SET `help` = 'Syntax: .reload spawn_group\r\nReloads the spawn_group_template, spawn_group and spawn_group_entry tables. Members still spawned keep their entry, the rest roll again.' WHERE `name` = 'reload spawn_group';
