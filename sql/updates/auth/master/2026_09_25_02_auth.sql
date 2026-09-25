--
-- RBAC permission for the `.bots gear` command.
-- Local (out-of-tree) permission in the reserved 1000+ range, linked to the
-- administrator role (192) = security level 3 (SEC_ADMINISTRATOR), matching
-- the other .bots commands.
--

DELETE FROM `rbac_permissions` WHERE `id` = 1008;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1008, 'Command: bots gear');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1008;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1008);
