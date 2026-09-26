--
-- RBAC permissions for the Chromie Time (Timewalking Campaigns) commands:
-- `.chromietime` (a player's timeline, in-game) and `.bots chromietime`
-- (a bot's timeline, console-capable).
-- Local (out-of-tree) permissions in the reserved 1000+ range, linked to the
-- administrator role (192) = security level 3 (SEC_ADMINISTRATOR), matching
-- the other local commands.
--

DELETE FROM `rbac_permissions` WHERE `id` IN (1012, 1013);
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1012, 'Command: chromietime'),
(1013, 'Command: bots chromietime');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` IN (1012, 1013);
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1012),
(192, 1013);
