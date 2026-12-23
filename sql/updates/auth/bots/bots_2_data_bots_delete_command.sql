-- RBAC permission for `.bots delete <name>` - erase a bot character and its bot state.
-- Local permission in the reserved 1000+ range, linked to the administrator role (192).

INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1025, 'Command: bots delete') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;

DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1025;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1025);
