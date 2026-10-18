-- RBAC permission for `.bots aura <bot> <spellId>` - read one aura on an online bot (roadmap item 662).
-- Local permission in the reserved 1000+ range, linked to the administrator role (192).

DELETE FROM `rbac_permissions` WHERE `id` = 1023;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1023, 'Command: bots aura');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1023;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1023);
