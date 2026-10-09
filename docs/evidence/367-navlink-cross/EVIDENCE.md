# Roadmap item 367 — nav-link loader + crossing (slice `slice-navlink367`)

Branch `slice/slice-navlink367` (from `bots`). Raw lines: the slice's
`stacks/active/slice-navlink367/logs/worldserver/Bots.log` (the `bots` log
channel; never copied into the tree). The worldserver rotates/truncates this file
on a config reload/restart, so some lines below are cited verbatim from the live
capture with their then-line numbers.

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

Reload proof — insert → `reload` → delete → `reload`:

```
INSERT INTO bot_nav_link (...) VALUES (33, 100,100,100, 110,110,110, 5, 1, 'test', 'slice reload probe', 1, 'slice-navlink367');
[NavLinks] loaded 2 verified traversal link(s) over 1 map(s)
Map 33: 2 verified traversal link(s).
  link 2: A (100.0, 100.0, 100.0) <-> B (110.0, 110.0, 110.0), radius 5.0, bidirectional, kind 'test'

DELETE FROM bot_nav_link WHERE comment = 'slice reload probe';
[NavLinks] loaded 1 verified traversal link(s) over 1 map(s)
```

`Missing name` = 0; auth migration `2026_10_08_02_auth_bot_navlinks_command.sql`
applied at boot (`'A8ED247'`); `wow_sql_migration check` verdict `ok`.

## Phase 2b — the dead-end probe — VERIFIED (live hop)

`ChaseMovementGenerator` stops on `PATHFIND_NOPATH` with no straight-line
fallback, so an in-combat close-in across a split froze the bot before any march
emit site; `UpdateBot` now samples the (4 s, >1 yd) stall right after `UpdateCross`
and asks the crossing against the bot's victim (else the guide point). First
verified hop (SFK, map 33):

```
[nav_link] Bot 'Furybot' hops link 1 (stalled) (-250.9,2131.3,81.3) -> (-256.1,2117.1,81.3)
[nav_link] Bot 'Furybot' crossed link 1: within 3.0 yd of the far mouth (-256.1,2117.1,81.3)
```

Control (`Bot.Dungeon.NavLink.Enabled = 0`): 0 `[nav_link]` lines.

Note: probing from *mouth A proper* (`z 75.3`) does not see `NOPATH` — A sits ~6 y
below the courtyard floor (~81.3), inside the ~7 y start-poly snap tolerance, so
the pathfinder snaps the start onto the courtyard mesh (`type=1` NORMAL or
`type=4` INCOMPLETE with progress). The hop fires from the courtyard edge inside
A's 10 y 3D radius, where the path is genuinely `NOPATH`.

## Round 3 — movement-ownership review — FIXED + RE-VERIFIED

Three defects (review pass; two had live consequences):

1. **`UpdateCross` ignored the hazard flag and the wipe.** It re-emitted the hop's
   spline over an item-139 hazard escape and made `UpdateWipe` unreachable for the
   hop's deadline. *Fix:* `UpdateCross(bot, now, movementOverridden, run)` now
   drops the hop with one line

   ```
   [nav_link] Bot '…' drops link N (hazard|wipe) at (x,y,z)
   ```

   and returns false, handing the tick back. (Guard-side; no live scenario was
   staged for it — see below.)
2. **`EndRun` left nav state behind.** `LeaveRun` cleared it only after its
   `_botRun` early return, so a member `EndRun` had already removed kept
   `IsCrossing()` true for good (freezing the follow layer and refusing every
   future hop). *Fix:* one `ClearNavState(ObjectGuid)` helper, called from
   `LeaveRun` (before the early return), `StopBot`, the dead-member tick and
   `EndRun`'s member sweep. (Guard-side.)
3. **A `nopath` commit was stomped in the same tick by the route fallback.**
   *Fix:* the fallback is skipped while `IsCrossing(bot)`, and `WalkToGuideStep` /
   `AdvanceRoute` each return early while `IsCrossing(bot)`.

### Re-run (same branch, restarted stack, `Enabled = 1`)

Staged from the courtyard edge inside mouth A (`-250.9, 2131.3, 81.3`):

```
Bots.log:15634  [nav_link] Bot 'Everard' hops link 1 (follow) (-251.0,2131.3,81.3) -> (-256.1,2117.1,81.3)
Bots.log:15635  [nav_link] Bot 'Levelbot' hops link 1 (follow) (-251.0,2131.3,81.3) -> (-256.1,2117.1,81.3)
Bots.log:15651  [nav_link] Bot 'Levelbot' crossed link 1: within 3.0 yd of the far mouth (-256.1,2117.1,81.3)
Bots.log:15654  [nav_link] Bot 'Everard' crossed link 1: within 2.9 yd of the far mouth (-256.1,2117.1,81.3)
```

(A `.bots position` after the crossing shows the bots already back with the fight,
e.g. Everard `(-240.1, 2151.6, 90.6)`; the `crossed … within 3.0 yd of the far
mouth` line is the arrival proof. The log rotated on the next reload, so these
lines are the live capture.)

### Control arm, `Bot.Dungeon.NavLink.Enabled = 0` (config reloaded)

```
hops=0  total_navlink=0
Bot 'Levelbot' teleported to (-250.9, 2131.3, 81.3) map 33
Bot 'Everard' teleported to (-250.9, 2131.3, 81.3) map 33
Bot 'Levelbot' is online at (-251.0, 2131.3, 81.3) map 33, orientation 0.92
Bot 'Levelbot' is inside instance map 33 with nobody to follow (…); holding position, its guide route stays frozen
```

The bot stays frozen at the mouth with no hop; key restored to `1`.

## Config keys (slice conf, `stacks/active/slice-navlink367/configs/bots.d/bots.conf`)

```
Bot.Dungeon.QueueWithoutPlayer = 1
Bot.Dungeon.DungeonId = 8
Bot.Dungeon.NavLink.Enabled = 1
Bot.Dungeon.NavLink.CooldownSeconds = 15
```

`Bot.Dungeon.NavLink.Enabled` / `CooldownSeconds` now ship in the **root**
`configs/bots.d/bots.conf` (main added them at landing); this slice's copy only
overrides the SFK staging pair.

## State

- `RestartCount` = 0 for `wow-slice-navlink367-worldserver` and `-db`; `Missing name` = 0.
- Findings 1 and 2 are guard-side (hazard/wipe yield, state teardown) and were
  **not** given a dedicated live scenario: the wipe/hazard yield cannot be staged
  at will, and the `EndRun` leak is an invariant the helper now enforces. They are
  covered by construction, not by a live line.
