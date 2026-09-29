--
-- RBAC permission for the per-bot combat strategy override (`.bots strategy`,
-- roadmap item 221). Local (out-of-tree) permissions in the reserved 1000+ range,
-- linked to the administrator role (192) = security level 3 (SEC_ADMINISTRATOR),
-- matching every other `.bots` command.
--

DELETE FROM `rbac_permissions` WHERE `id` = 1017;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1017, 'Command: bots strategy');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1017;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1017);
