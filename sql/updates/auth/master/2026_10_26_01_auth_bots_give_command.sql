-- RBAC permission for `.bots give <botname> <itemId> [count]` (roadmap item 666): hands an online bot
-- an item through the normal bag path (staged-acceptance helper). Local permission in the reserved
-- 1000+ range, linked to the administrator role (192).

DELETE FROM `rbac_permissions` WHERE `id` = 1027;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1027, 'Command: bots give');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1027;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1027);
