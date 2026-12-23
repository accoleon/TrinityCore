-- RBAC permission for `.bots perf` - the last completed BotPerf metrics window
-- A local (out-of-tree) permission in the reserved 1000+
-- range, linked to the administrator role (192) = security level 3, matching
-- the other local commands. Console always has permission.

INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1020, 'Command: bots perf') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;

DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1020;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1020);
