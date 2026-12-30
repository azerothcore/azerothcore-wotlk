-- DB update 2026_11_29_00 -> 2026_12_30_00
--
DELETE FROM `rbac_permissions` WHERE `id` = 950;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(950, 'Command: reload spell_batching');

DELETE FROM `rbac_linked_permissions` WHERE `linkedId` = 950;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(196, 950);
