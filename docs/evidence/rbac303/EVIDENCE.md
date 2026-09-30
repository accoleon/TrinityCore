# slab-rbac303 — `.bots` RBAC ids from a **client** session (branch tip `691947ff6d`)

Slice `rbac303` (one client, `--with-client`; the pool came up at the shared `bots.d` default of 23 bots,
not `1` — see "notch" below), reflinked auth DB, branch `slice/rbac303` @ `691947ff6d` (the commit under
test, = the `bots` branch at the time of the run).

**Worldserver banner (live process, `server info` on the slice console):**

```
TrinityCore rev. 691947ff6d05 2026-09-30 14:26:02 -0700 (bots branch) (Linux, x86_64, Release, Static)
```

## The SQL (slice `auth` DB, account 1 = `1#1`, SecurityLevel 3, realm -1)

```sql
-- acceptance configuration: 1004 granted, 1017 refused
INSERT INTO rbac_account_permissions (accountId, permissionId, granted, realmId) VALUES (1, 1004, 1, -1);
INSERT INTO rbac_account_permissions (accountId, permissionId, granted, realmId) VALUES (1, 1017, 0, -1);

-- the control that separates the account row from the role link (then restored to granted = 1)
UPDATE rbac_account_permissions SET granted = 0 WHERE accountId = 1 AND permissionId = 1004;
```

Final state left in the slice: `(1, 1004, 1, -1)` and `(1, 1017, 0, -1)`.

## Result — same client session (`test@test` → game account 1 → character *Amelia*)

| # | command sent from the client's chat box | client's own reply |
|---|---|---|
| 1 | `.bots list` | the bot table, e.g. `Garth \| Player-1-0000001D \| #23 \| none \| fury \| in world`, `Jayson … #24 none fury in world`, `Jeremiah … #25 questing arms in world`, `Logain Intro@51#159 … #26 none arms in world`, `Shank … #27 none assassination`, `Sparky … #28`, `Quiver … #29` (rows scrolled; the frame shows the tail of the table) |
| 2 | `.bots strategy` | **refused**: `### USAGE: .bots …` + `Subcommands:` + the visible list — `bots list`, `bots login`, `bots logout`, `bots lootscale`, `bots position`, `bots problems`, `bots rotation`, `bots save`, `bots scaling`, `bots sim …`, `bots spec`, `bots teleport`. `bots strategy` is **not** in it: the token does not match a visible node, so the parser falls back to the `.bots` node instead of invoking the handler. |

Screenshots (`stacks/rbac303/client-evidence/`, kept by `stack.sh rm`):

* `20260930-143934-05-granted-1004-bots-list.png` — `.bots list` answering with the table
* `20260930-143939-06-denied-1017-bots-strategy.png` — `.bots strategy` refused
* `20260930-144128-07-denied-1004-bots-list-control.png` — the third session, `1004` denied: the reply
  **no longer offers `bots list`** and no table comes back (the flip is the same reply shape, so the
  *presence/absence of the entry* and the *table* are what the flip moves)
* `20260930-143447-03-bots-list.png`, `20260930-143500-04-bots-strategy-control.png` — the first session
  (before the role-link finding, see below)

### The contrast that makes arm 2 a *refusal* and not a "missing argument"

The console bypasses RBAC (`Console::Yes`), so the same commands there show what a **permitted** caller
sees:

```
TC> .bots strategy Quiver
Bot 'Quiver' strategy: native (the config default)
  policy: ceiling config, wait config; tank held no, out-of-melee ladder no
  loaded: native, voidspark (default 'native'); '.bots strategy Quiver <name|auto>'

TC> .bots strategy
### USAGE: .bots strategy ...
There is no detailed usage information associated with 'bots strategy'.
This should never occur for stock TrinityCore commands - if it does, report this as a bug.
If this is a custom command, use `trinity_string` to specify it. Look at cs_achievement.cpp for example usage.
```

A permitted no-arg `.bots strategy` names the **`bots strategy`** node (`SendCommandHelp` prints
`LANG_CMD_HELP_GENERIC`/`LANG_CMD_NO_HELP_AVAILABLE` only when `IsInvokerVisible` is true). The client's
reply names **`.bots`** and lists subcommands — `ChatCommandNode::TryExecuteCommand`'s
`FilteredCommandListIterator` skips nodes whose `IsInvokerVisible` is false
(`ChatCommand.cpp:242`, `:472`), so the refusal is exactly the permission gate failing.

## Finding: the premise "a GM-3 client is denied every `.bots` command" does not hold in this DB

`rbac_default_permissions` holds **one row per secId** and the sec-3 row is the role, not the 18 ids:

```sql
SELECT secId, permissionId FROM rbac_default_permissions;   -- one row per secId (0, 1, 2, 3)
-- secId 3 -> permissionId 192, name = 'Role: Sec Level Administrator' (rbac_permissions.id = 192)
SELECT id, linkedId FROM rbac_linked_permissions WHERE id BETWEEN 1000 AND 1017 OR linkedId BETWEEN 1000 AND 1017;
-- 18 rows, all id = 192, linkedId = 1000 … 1017
```

`RBACData::CalculateNewPermissions` (`RBAC.cpp:236`) expands the *granted* set through the linked sets
and then subtracts the expanded *denied* set — so an `rbac_account_permissions` row is the only lever
that can *refuse* one of these ids for an account whose security level carries 192. The measured
client-side effect was narrower than the raw link would suggest (`bots create`, `bots dungeon`,
`bots gear`, `bots goal`, `bots chromietime` and `bots invite` were invisible even when granted=1 for
1004/1017 — i.e. the session's effective set is 10 of the 18 ids, and it also *shifted* between sessions:
shot 06 lists `bots list` and not `bots invite`, shot 07 lists `bots invite` and not `bots list`). That
part is **not explained** by the DB rows above and is worth a second look with the `rbac` debug logger
(`WorldSession::HasPermission` logs at `TC_LOG_DEBUG("rbac")`, `WorldSession.cpp:1504`; the logger is
off in the shipped config).

First session (screenshots 03/04) was run with only `(1,1004,1,-1)` inserted: `.bots list` returned the
table, and `.bots strategy` returned the *permitted* no-arg usage — consistent with 1017 arriving through
the role link, which is why the 1017 **deny** row was needed to build the control arm.

## Notches worth carrying

* `stack.sh new` copied the **live** `Bot.AutoLogin.Min/Max` (20/40) because the pool size is tuned by
  `sed` in `configs/bots.d/bots.conf`; a `--bots 1` slice still brings 23 bots up. (At the time of the
  `new`, `stack.sh` still sed-ed the pre-5750426 path `configs/bots.conf` — reported to the main agent,
  fixed there while this slice ran; this slice was created with the old path plus a throwaway
  `stacks/rbac303/configs/bots.conf` that nothing reads.)
* **Config move (item 303) as observed in this slice:** the pool line read
  `Bot pool enabled (Bot.AutoLogin.Min = 20, Max = 40); roster holds 29 bot(s)`, values that exist only
  in `configs/bots.d/bots.conf` (`configs/worldserver.conf` carries **0** `Bot.*` keys), and the
  container's command is `-c /configs/worldserver.conf --config-dir /configs/bots.d` — so the additional
  file **is** loaded. Zero `Missing name Bot.*` warnings in `Server.log`. The
  `Loaded additional config file /configs/bots.d/bots.conf` line is **not** in `Server.log`: it is a
  `printf` to stdout (`src/server/worldserver/Main.cpp:212-215`), before `sLog->Initialize`, so it only
  ever appears on the container's stdout. One unrelated line does appear:
  `Missing name ExtendedAccountNameLengthLimit in config file /configs/worldserver.conf` (an upstream key
  absent from the live conf, nothing to do with the move).
* The headless launcher **parks any addon that is not the test harness** at every `launch`
  (`addons: parked 1 third-party addon(s) -> Interface/AddOns.disabled`). A slice-local chat-capturing
  addon installed while the client ran was therefore never loaded, which is why the chat text here is
  transcribed from the screenshots rather than from a SavedVariables dump.
* Client input: `launch`'s Return did not take at character select in this slice (twice); a
  `click 640,646` on the **Enter World** button did (`characters.online = 1` for *Amelia*).
