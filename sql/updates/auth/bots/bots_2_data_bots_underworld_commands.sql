-- RBAC permissions for `.bots underworld [online]` (read-only scan of the bot roster for characters under the

INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1029, 'Command: bots underworld'),
(1030, 'Command: bots place') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;

DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId` IN (1029, 1030);
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1029),
(192, 1030);
