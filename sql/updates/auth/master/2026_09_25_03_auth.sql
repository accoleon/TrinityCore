--
-- RBAC permissions for the bot transport helper (`.bots teleport`,
-- `.bots position`, `.bots save`).
-- Local (out-of-tree) permissions in the reserved 1000+ range, linked to the
-- administrator role (192) = security level 3 (SEC_ADMINISTRATOR), matching
-- the other .bots commands.
--

DELETE FROM `rbac_permissions` WHERE `id` IN (1009, 1010, 1011);
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1009, 'Command: bots teleport'),
(1010, 'Command: bots position'),
(1011, 'Command: bots save');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` IN (1009, 1010, 1011);
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1009),
(192, 1010),
(192, 1011);
