-- RBAC permission for `.bots lfg join <character> <dungeonId> [tank|healer|damage]` and `.bots lfg leave <character>`
-- (the finder queue of an online player's character from the console). Local permission in the reserved 1000+ range,
-- linked to the administrator role (192) = security level 3.

INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1038, 'Command: bots lfg') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;

DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1038;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1038);
