-- leasharms261 fixture (auth DB): let the human's own client place her, so the
-- arm "she comes back inside the radius" does not need the Dungeon Finder panel
-- and not a pixel-accurate walk.  Account 1 (1#1) already has SecurityLevel 3
-- (account_access), whose default role 192 carries every `.bots` command but
-- not `Command: go`; this grants exactly that one permission to that account.
-- Nothing in the run under test reads RBAC: this only decides whether the
-- `.go xyz` the fixture types into her chat is answered.
INSERT INTO rbac_account_permissions (accountId, permissionId, granted, realmId)
SELECT 1, id, 1, -1 FROM rbac_permissions WHERE name = 'Command: go';
