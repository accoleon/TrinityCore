-- RBAC permission for `.bots delete <name>` - erase a bot character and its bot state (roadmap item 844).
-- Local permission in the reserved 1000+ range, linked to the administrator role (192).

DELETE FROM `rbac_permissions` WHERE `id` = 1025;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1025, 'Command: bots delete');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1025;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1025);
