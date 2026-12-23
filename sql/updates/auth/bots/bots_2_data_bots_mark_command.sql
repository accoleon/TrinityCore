-- RBAC permission for `.bots mark <bot> <icon> <creature spawn guid|clear>` (raid target icon staging) -
-- Local permission in the reserved 1000+ range, linked to the administrator role (192).

INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1031, 'Command: bots mark') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;

DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1031;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1031);
