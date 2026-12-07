-- DB update 2026_11_22_00 -> 2026_11_29_00
--
DELETE FROM `rbac_permissions` WHERE `id` IN (947, 948, 949);
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(947, 'Command: bg template list'),
(948, 'Command: bg template show'),
(949, 'Command: bg template set');

DELETE FROM `rbac_linked_permissions` WHERE `linkedId` IN (947, 948, 949);
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(197, 947),
(197, 948),
(196, 949);
