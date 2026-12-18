-- RBAC permissions for the voice chat commands (previously SEC_ADMINISTRATOR).
DELETE FROM `rbac_permissions` WHERE `id` BETWEEN 950 AND 953;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(950, 'Command: voicechat disconnect'),
(951, 'Command: voicechat disable'),
(952, 'Command: voicechat enable'),
(953, 'Command: voicechat stats');

-- Link each command permission to its role: 196 = Administrator role.
DELETE FROM `rbac_linked_permissions` WHERE `id` = 196 AND `linkedId` BETWEEN 950 AND 953;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(196, 950),
(196, 951),
(196, 952),
(196, 953);
