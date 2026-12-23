-- RBAC permission for `.wth get|eval` - the GM-console -> client addon-message RPC bridge
-- Local permission in the reserved 1000+ range, linked to the
-- administrator role (192). Console always has permission.

INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1021, 'Command: wth') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;

DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1021;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1021);
