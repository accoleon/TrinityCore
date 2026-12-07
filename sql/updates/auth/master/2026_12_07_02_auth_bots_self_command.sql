-- RBAC permission for `.bots self on|off [name]` (the framework's bot AI drives a logged-in client's own
-- character). Local permission in the reserved 1000+ range, linked to the administrator role (192).

DELETE FROM `rbac_permissions` WHERE `id` = 1035;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1035, 'Command: bots self');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1035;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1035);
