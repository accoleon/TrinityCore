--
-- RBAC permissions for the server-side player bot commands (.bots login/logout).
-- These are local (out-of-tree) permissions, allocated from the 1000+ range
-- reserved for custom permissions. They are linked to the administrator role
-- (192), which corresponds to security level 3 (SEC_ADMINISTRATOR).
--

DELETE FROM `rbac_permissions` WHERE `id` IN (1000, 1001);
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1000, 'Command: bots login'),
(1001, 'Command: bots logout');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` IN (1000, 1001);
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1000),
(192, 1001);
