-- RBAC permission for `.bots resume <name|all>` - clear a bot's guide-step stop (roadmap item 775).
-- Local permission in the reserved 1000+ range, linked to the administrator role (192).

DELETE FROM `rbac_permissions` WHERE `id` = 1024;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1024, 'Command: bots resume');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1024;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1024);
