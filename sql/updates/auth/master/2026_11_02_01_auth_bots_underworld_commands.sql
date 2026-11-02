-- RBAC permissions for `.bots underworld [online]` (read-only scan of the bot roster for characters under the
-- world) and `.bots place <bot> <map> <x> <y> <z>` (exact-point staging teleport) - roadmap item 827. Local
-- permissions in the reserved 1000+ range, linked to the administrator role (192).

DELETE FROM `rbac_permissions` WHERE `id` IN (1029, 1030);
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1029, 'Command: bots underworld'),
(1030, 'Command: bots place');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` IN (1029, 1030);
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1029),
(192, 1030);
