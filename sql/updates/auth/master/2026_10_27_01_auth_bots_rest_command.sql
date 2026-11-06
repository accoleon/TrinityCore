-- RBAC permission for `.bots rest <botname> [seconds]` (roadmap item 668): opens and holds a rest window on
-- an online bot (staged-acceptance helper for the conjure rules). Local permission in the reserved 1000+
-- range, linked to the administrator role (192).

DELETE FROM `rbac_permissions` WHERE `id` = 1028;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1028, 'Command: bots rest');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1028;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1028);
