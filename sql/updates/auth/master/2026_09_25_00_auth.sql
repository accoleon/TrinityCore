--
-- RBAC permission for the `.bots rotation` command.
-- Local (out-of-tree) permission in the reserved 1000+ range, linked to the
-- administrator role (192) = security level 3 (SEC_ADMINISTRATOR), matching
-- the other .bots commands.
--

DELETE FROM `rbac_permissions` WHERE `id` = 1006;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1006, 'Command: bots rotation');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1006;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1006);
