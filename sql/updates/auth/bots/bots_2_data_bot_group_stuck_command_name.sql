-- RBAC permission 1018 names the group stuck ledger command `.bots stuck group`.

INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1018, 'Command: bots stuck group') AS n
ON DUPLICATE KEY UPDATE `name`=n.`name`;
