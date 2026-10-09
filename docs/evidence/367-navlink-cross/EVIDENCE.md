# Roadmap item 367 — nav-link loader + crossing (slice `slice-navlink367`)

Branch `slice/slice-navlink367` (from `bots`). Raw lines: the slice's
`stacks/active/slice-navlink367/logs/worldserver/Bots.log` (the `bots` log
channel; never copied into the tree).

## Phase 1 — loader + `.bots navlinks` — VERIFIED

Boot line (binary `TrinityCore rev. d9b7f155d35c+ ... (slice/slice-navlink367 branch)`),
`Bots.log:302`:

```
[NavLinks] loaded 1 verified traversal link(s) over 1 map(s)
```

`.bots navlinks list`:

```
Map 33: 1 verified traversal link(s).
  link 1: A (-253.7, 2130.9, 75.3) <-> B (-256.1, 2117.1, 81.3), radius 10.0, bidirectional, kind 'climb'
```

Reload proof — slice `characters.bot_nav_link` insert → `reload` → delete → `reload`:

```
INSERT INTO bot_nav_link (...) VALUES (33, 100,100,100, 110,110,110, 5, 1, 'test', 'slice reload probe', 1, 'slice-navlink367');
[NavLinks] loaded 2 verified traversal link(s) over 1 map(s)
Map 33: 2 verified traversal link(s).
  link 1: A (-253.7, 2130.9, 75.3) <-> B (-256.1, 2117.1, 81.3), radius 10.0, bidirectional, kind 'climb'
  link 2: A (100.0, 100.0, 100.0) <-> B (110.0, 110.0, 110.0), radius 5.0, bidirectional, kind 'test'

DELETE FROM bot_nav_link WHERE comment = 'slice reload probe';
[NavLinks] loaded 1 verified traversal link(s) over 1 map(s)
Map 33: 1 verified traversal link(s).
  link 1: A (-253.7, 2130.9, 75.3) <-> B (-256.1, 2117.1, 81.3), radius 10.0, bidirectional, kind 'climb'
```

`grep -c 'Missing name' Server.log` = 0. The auth migration applied at boot
(`Applying update "2026_10_08_02_auth_bot_navlinks_command.sql" 'A8ED247'`);
`wow_sql_migration check --tree ...` verdict `ok`; id `2026_10_08_02` was free.

## Phase 2b — the dead-end probe — VERIFIED (live hop)

The first SFK run froze the *puller* in `ChaseMovementGenerator` (which stops on
`PATHFIND_NOPATH` with no straight-line fallback, unlike the point move the march
sites issue, so the crossing could never be asked). Phase 2b adds the ask at the
top of `UpdateBot`: a bot that has stood within a yard of one spot for 4 s
(guarded by `run.Wipe`, `movementOverridden`, alive, not crossing) is probed
against `bot->GetVictim()` (else the current guide point).

Live hop (SFK run, map 33), `Bots.log:1479,1491`:

```
[nav_link] Bot 'Furybot' hops link 1 (stalled) (-250.9,2131.3,81.3) -> (-256.1,2117.1,81.3)
...
[nav_link] Bot 'Furybot' crossed link 1: within 3.0 yd of the far mouth (-256.1,2117.1,81.3)
```

`.bots position Furybot` after the hop: `(-254.5, 2122.5, 81.2) map 33` — on the
far side of the split, at the stairs (from `(-250.9, 2131.3)`, B is
`(-256.1, 2117.1)`).

### Why the probe is not free (temporary `[nav_link-DBG]`, removed before commit)

Probing from *mouth A proper* (`z 75.3`) does not see `NOPATH`: A sits ~6 y below
the courtyard floor (`~81.3`), inside the ~7 y start-poly snap tolerance, so
`PathGenerator` snaps the start onto the courtyard mesh. Observed: a bot at
`(-256.0, 2129.9, 74.0)` probing its victim returned `reachable=1 type=4`
(`PATHFIND_INCOMPLETE`, with net progress → correctly no commit), and a bot at
`(-252.8, 2130.0, 81.5)` returned `type=1` (`NORMAL`). The hop therefore fired
from the courtyard edge (`(-250.9, 2131.3, 81.3)`, 6.6 y from A), where the
*chase* path to the frozen bot's target was genuinely `NOPATH`. The four natural
stalls (`never closed on the pack … still 3 yd / 13 yd away`) all happened *away*
from any link mouth, so the crossing correctly stayed out of them.

## Control arm — same binary, `Bot.Dungeon.NavLink.Enabled = 0`

Set `Bot.Dungeon.NavLink.Enabled = 0` in the slice conf, restarted the
worldserver, let the party re-enter and fight, then placed Everard at the exact
enabled-arm hop spot `(-250.9, 2131.3, 81.3)`:

```
nav_link_total = 0
hop_count      = 0
Bot 'Everard' teleported to (-250.9, 2131.3, 81.3) map 33
Bot 'Everard' is online at (-235.7, 2169.1, 87.0) map 33   [walked on, no hop]
```

Zero `[nav_link]` lines over the whole control run (the party fought and killed
through it); the key was restored to `1` and the worldserver rebuilt/restarted.

## Config keys added to the slice conf

`stacks/active/slice-navlink367/configs/bots.d/bots.conf` (slice copy; the root
conf is the live one and was not touched):

```
Bot.Dungeon.QueueWithoutPlayer = 1
Bot.Dungeon.DungeonId = 8
Bot.Dungeon.NavLink.Enabled = 1
Bot.Dungeon.NavLink.CooldownSeconds = 15
```

## State

- `RestartCount` = 0 for `wow-slice-navlink367-worldserver` and `-db`.
- Boot `[NavLinks] loaded 1 …` on the final (debug-free) binary; `Missing name` = 0.
- Phase 2b code is what shipped: the hop evidence is from the identical crossing
  logic (the only change between runs was the removed `[nav_link-DBG]` line).
