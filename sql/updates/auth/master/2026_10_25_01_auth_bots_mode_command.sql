-- RBAC permission for `.bots mode <name> [auto|staged]` (roadmap item 599).
-- Local permission in the reserved 1000+ range, linked to the administrator role (192).

DELETE FROM `rbac_permissions` WHERE `id` = 1026;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1026, 'Command: bots mode');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1026;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1026);
