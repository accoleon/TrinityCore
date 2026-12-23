-- RBAC permission for `.bots resume <name|all>` - clear a bot's guide-step stop.
-- Local permission in the reserved 1000+ range, linked to the administrator role (192).

INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1024, 'Command: bots resume') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;

DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1024;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1024);
