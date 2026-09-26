--
-- RBAC permission for `.bots scaling` - the per-viewer creature scaling diagnostic
-- (roadmap item 45). A local (out-of-tree) permission in the reserved 1000+ range,
-- linked to the administrator role (192) = security level 3 (SEC_ADMINISTRATOR),
-- matching the other local commands. Console always has permission; the row exists
-- so the command is also usable in-game by an administrator.
--

DELETE FROM `rbac_permissions` WHERE `id` = 1014;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1014, 'Command: bots scaling');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1014;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1014);
