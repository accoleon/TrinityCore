-- RBAC permission for `.bots wedge` - the group-wedge triage ledger of the
-- read-only group wedge watchdog. A local (out-of-tree)
-- permission in the reserved 1000+ range, linked to the administrator role (192)
-- = security level 3 (SEC_ADMINISTRATOR), matching the other local commands.
-- Console always has permission; the row exists so the command is also usable
-- in-game by an administrator.

DELETE FROM `rbac_linked_permissions` WHERE `id`=192 AND `linkedId`=1018;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(192, 1018);
