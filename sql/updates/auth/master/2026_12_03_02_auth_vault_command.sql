-- RBAC permission for `.vault info [name]` and `.vault reset [name]` (the Great Vault progress and choices of a
-- character; the weekly generation run for one character now). Local permission in the reserved 1000+ range, linked
-- to the administrator role (192) = security level 3.

DELETE FROM `rbac_permissions` WHERE `id` = 1033;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1033, 'Command: vault');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1033;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1033);
