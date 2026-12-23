-- RBAC permissions for the server-side player bot commands (.bots login/logout).
-- These are local (out-of-tree) permissions, allocated from the 1000+ range
-- reserved for custom permissions. They are linked to the administrator role
-- (192), which corresponds to security level 3 (SEC_ADMINISTRATOR).
-- RBAC permission for the `.bots invite` command.
-- Local (out-of-tree) permission in the reserved 1000+ range, linked to the
-- administrator role (192) = security level 3 (SEC_ADMINISTRATOR), matching
-- the other .bots commands.
-- RBAC permissions for the `.bots create` and `.bots list` commands.
-- Local (out-of-tree) permissions in the reserved 1000+ range, linked to the
-- RBAC permission for the `.bots goal` command.
-- RBAC permission for the `.bots rotation` command.
-- RBAC permission for the `.bots problems` command.
-- RBAC permission for the `.bots gear` command.
-- RBAC permissions for the bot transport helper (`.bots teleport`,
-- `.bots position`, `.bots save`).
-- RBAC permissions for the Chromie Time (Timewalking Campaigns) commands:
-- `.chromietime` (a player's timeline, in-game) and `.bots chromietime`
-- (a bot's timeline, console-capable).
-- the other local commands.
-- RBAC permission for `.bots scaling` - the per-viewer creature scaling diagnostic
-- A local (out-of-tree) permission in the reserved 1000+ range,
-- linked to the administrator role (192) = security level 3 (SEC_ADMINISTRATOR),
-- matching the other local commands. Console always has permission; the row exists
-- so the command is also usable in-game by an administrator.
-- RBAC permission for `.bots dungeon` - the Dungeon Finder observer for the bot
-- party. A local (out-of-tree) permission in the reserved 1000+
-- range, linked to the administrator role (192) = security level 3
-- (SEC_ADMINISTRATOR), matching the other local commands. Console always has
-- permission; the row exists so the command is also usable in-game by an
-- administrator.
-- RBAC permission for `.bots spec` - show a bot's specialization, or set it
-- (the damage-spec policy's operator override). A local (out-of-tree) permission
-- in the reserved 1000+ range, linked to the administrator role (192) = security
-- level 3 (SEC_ADMINISTRATOR), matching the other local commands. Console always
-- has permission; the row exists so the command is also usable in-game by an
-- RBAC permission for the per-bot combat strategy override (`.bots strategy`,
-- ). Local (out-of-tree) permissions in the reserved 1000+ range,
-- matching every other `.bots` command.

INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1000, 'Command: bots login'),
(1001, 'Command: bots logout') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1002, 'Command: bots invite') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1003, 'Command: bots create'),
(1004, 'Command: bots list') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1005, 'Command: bots goal') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1006, 'Command: bots rotation') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1007, 'Command: bots problems') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1008, 'Command: bots gear') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1009, 'Command: bots teleport'),
(1010, 'Command: bots position'),
(1011, 'Command: bots save') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1012, 'Command: chromietime'),
(1013, 'Command: bots chromietime') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1014, 'Command: bots scaling') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1015, 'Command: bots dungeon') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1016, 'Command: bots spec') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1017, 'Command: bots strategy') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;

DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId` IN (1000, 1001);
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1000),
(192, 1001);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1002;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1002);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId` IN (1003, 1004);
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1003),
(192, 1004);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1005;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1005);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1006;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1006);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1007;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1007);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1008;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1008);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId` IN (1009, 1010, 1011);
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1009),
(192, 1010),
(192, 1011);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId` IN (1012, 1013);
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1012),
(192, 1013);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1014;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1014);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1015;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1015);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1016;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1016);
DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1017;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1017);
