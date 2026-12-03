-- RBAC permission for `.mythicplus key <mapChallengeModeId> <level>` (creates a Mythic Keystone with its
-- challenge map, level and affix item modifiers). Local permission in the reserved 1000+ range, linked to the
-- administrator role (192) = security level 3.

DELETE FROM `rbac_permissions` WHERE `id` = 1032;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1032, 'Command: mythicplus');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1032;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1032);
