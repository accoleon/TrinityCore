# Roadmap item 367 — nav-link loader + crossing (slice `slice-navlink367`)

Branch `slice/slice-navlink367` (commit `b6aa22c320`, from `bots`). Source of raw
lines: `stacks/active/slice-navlink367/logs/worldserver/Bots.log` (the `bots`
log channel; not copied into the tree).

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
-- INSERT INTO bot_nav_link (...) VALUES (33, 100,100,100, 110,110,110, 5, 1, 'test', 'slice reload probe', 1, 'slice-navlink367')
[NavLinks] loaded 2 verified traversal link(s) over 1 map(s)
Map 33: 2 verified traversal link(s).
  link 1: A (-253.7, 2130.9, 75.3) <-> B (-256.1, 2117.1, 81.3), radius 10.0, bidirectional, kind 'climb'
  link 2: A (100.0, 100.0, 100.0) <-> B (110.0, 110.0, 110.0), radius 5.0, bidirectional, kind 'test'

-- DELETE FROM bot_nav_link WHERE comment = 'slice reload probe';
[NavLinks] loaded 1 verified traversal link(s) over 1 map(s)
Map 33: 1 verified traversal link(s).
  link 1: A (-253.7, 2130.9, 75.3) <-> B (-256.1, 2117.1, 81.3), radius 10.0, bidirectional, kind 'climb'
```

`grep -c 'Missing name' Server.log` = 0. The auth migration applied at boot:
`Applying update "2026_10_08_02_auth_bot_navlinks_command.sql" 'A8ED247'`.
`wow_sql_migration check --tree ...` verdict `ok`; the id `2026_10_08_02` was free.

## Phase 2 — the crossing — CODE IN PLACE, HOP NOT OBSERVED (blocker)

The SFK run started after `.bots chromietime <bot> cata` for all five bots
(self-queue of dungeon 8, map 33). The march reached guide step 3
(`Baron Ashbury`, entry 46962) at `(-256.2, 2117.3)` — the link's far mouth B
`(-256.1, 2117.1)` — and the puller walked there on foot, i.e. the on-mesh path
was *usable* in this run. The puller then stalled 12–13 yd from Baron Ashbury
(the "bot stepper lip-truncates" the row documents):

```
Bot 'Trailbot' walks the party to guide step 3 ('Baron Ashbury', kill floor 1) at (-256.2, 2117.3) - 25 yd to go ...
Bot 'Trailbot' pulling 'Baron Ashbury' (entry 46962) with 5 in the pack, at (-256.1, 2117.1) map 33 - pull 4 of the run
Bot 'Trailbot' gives up the pull after 144 s: it never closed on the pack ('Baron Ashbury' is still 12 yd away) ...
```

Deliberate placement at mouth A (`.bots teleport Trailbot -253.7 2130.9 75.3 33`),
twice. The hop did not fire (`grep -c '\[nav_link\]' Bots.log` = 0) because the
march's walk emit sites (`WalkToGuideStep` / `AdvanceRoute`) and `PickNextPack`
never ran while the puller stood in the mouth: this SFK run keeps the puller in
combat continuously, so `UpdatePuller` chased instead of walking:

```
Bot 'Trailbot' teleported to (-253.7, 2130.9, 75.3) map 33
Bot 'Trailbot' assists 'Levelbot': attacking 'Corpse Eater' (entry 47134) - it is attacking a party member and no tank holds it yet
Bot 'Trailbot' is in melee range of 'Baron Ashbury' (entry 46962): 13.0 yd (its melee reach 5.0), threat 0.0
```

So the crossing condition (bot in a mouth ∧ the march probing an unreachable
target) did not coincide. No `[nav_link]` hop line, arrival line or timeout line
was produced.

**Control arm not run** (same). `RestartCount` = 0 for both
`wow-slice-navlink367-worldserver` and `wow-slice-navlink367-db`; neither
container restarted during the run.

## Config keys added to the slice conf

`stacks/active/slice-navlink367/configs/bots.d/bots.conf` (slice copy; the root
conf is the live one and was not touched):

```
Bot.Dungeon.QueueWithoutPlayer = 1
Bot.Dungeon.DungeonId = 8
Bot.Dungeon.NavLink.Enabled = 1
Bot.Dungeon.NavLink.CooldownSeconds = 15
```

## What is verified / what is not

- Loader, hot reload, `.bots navlinks list|reload`, RBAC + auth migration,
  startup load, config keys — verified live.
- The crossing (`TryNavLinkCross` / `UpdateCross`, the three march call sites,
  the follow gate) compiles and ships in `b6aa22c320`; its trigger was **not**
  observed in an SFK run, so the live hop remains unproven in this slice.
