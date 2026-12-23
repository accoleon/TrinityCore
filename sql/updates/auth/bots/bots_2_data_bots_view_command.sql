-- RBAC permission for `.bots view <botname>|off` (the invoking GM's client camera rides a bot through
-- Player::SetViewpoint, following it across map changes). Local permission in the reserved 1000+ range, linked
-- to the administrator role (192) = security level 3.

INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1034, 'Command: bots view') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;

DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1034;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1034);
