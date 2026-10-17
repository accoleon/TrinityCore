--
-- RBAC permission for `.bots summon <botname> <entry> [<hpPct>]` - staged-acceptance helper
-- (roadmap items 471/626). Local permission in the reserved 1000+ range, linked to the
-- administrator role (192). Console always has permission.
--

DELETE FROM `rbac_permissions` WHERE `id` = 1022;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(1022, 'Command: bots summon');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 192 AND `linkedId` = 1022;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1022);
