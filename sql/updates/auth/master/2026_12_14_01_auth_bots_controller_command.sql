-- RBAC permission for `.bots controller strategy [auto|boss|split] [instanceId]` (the walking-add strategy of an
-- instance controller's target lane). Local permission in the reserved 1000+ range, linked to the administrator role
-- (192) = security level 3.

DELETE FROM `rbac_permissions` WHERE `id` = 1037;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1037, 'Command: bots controller');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1037;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1037);
