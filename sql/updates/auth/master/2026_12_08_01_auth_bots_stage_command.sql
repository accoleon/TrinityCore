-- RBAC permission for `.bots stage <file>|status` (the stage-file runner: a file of `.bots` lines run on the
-- world update). Local permission in the reserved 1000+ range, linked to the administrator role (192).

DELETE FROM `rbac_permissions` WHERE `id` = 1036;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1036, 'Command: bots stage');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1036;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1036);
