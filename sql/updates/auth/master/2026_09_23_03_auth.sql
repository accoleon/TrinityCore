--
-- RBAC permissions for the `.bots create` and `.bots list` commands.
-- Local (out-of-tree) permissions in the reserved 1000+ range, linked to the
-- administrator role (192) = security level 3 (SEC_ADMINISTRATOR), matching
-- the other .bots commands.
--

DELETE FROM `rbac_permissions` WHERE `id` IN (1003, 1004);
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1003, 'Command: bots create'),
(1004, 'Command: bots list');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` IN (1003, 1004);
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1003),
(192, 1004);
