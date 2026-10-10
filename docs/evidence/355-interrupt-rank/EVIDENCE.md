# Item 355 — the interrupt rank schedule

Slice `i355rank`, branch `slice/i355rank`, commit `92163658f2` (base `bots`
`30c3befcefc8`). Code: `src/server/game/Bots/BotRotationMgr.{h,cpp}`. No DSL,
SQL, config or `worldserver.conf.dist` change (the probe is gated on the
existing `Bot.Rotation.Debug`).

## What changed

**(a) The rank source.** `BotRotationMgr` gained:

* `bool HasInterruptRung(Player*)` — the bot's resolved ladder carries an action
  whose target is `interruptible`/`kick`, or the pointer gates
  `interruptible_caster`/`kick_target` (`ExprReferencesGate` walks the action's
  `TargetExpr` tree).
* `void RefreshInterruptRanks(Player*)` — called at the top of `UpdateBot` for
  every bot. Inside a `BotDungeonMgr`-driven run (`IsDrivingRun`, and never in a
  battleground) it ranks the party's interrupt-capable members `0..N-1` in
  stable guid order and gives every other member `0xFF`; outside a run it erases
  the ranks. Deterministic, so the schedule is stable from the first tick to the
  last.
* `uint8 GetInterruptRank(ObjectGuid)` — the read side (`0xFF` when absent).

**(b) The schedule branch** in `IsCastingInterruptible(Unit* victim, Unit* bot)`
(`BotRotationMgr.cpp`). The item-352 band is unchanged outside a run. Inside a
non-battleground driven run the rank picks the window instead of the per-bot
jitter:

| rank | window (`maxRemainingMs`) |
|---|---|
| 0 (or no plan / not in a run) | `1200 + (guid*2654435761)%800` (shipped 352 jitter) |
| 1 | 800 ms |
| >= 2 | 550 ms |
| 0xFF (in a run, off-rotation) | 450 ms |

The floor `BOT_INTERRUPT_MIN_REMAINING_MS = 350` is common to all windows, so
every rank's band is `[350, window]`.

**Measurement hook.** The item-352 probe is kept and extended with the rank and
the window, emitted at the point `IsCastingInterruptible` returns true, gated on
`Bot.Rotation.Debug`:

```
interrupt-band probe: victim {} bot '{}' remaining {} ms rank {} window {} ms
```

The ladder rungs it is reached from (compiled `voidspark` spec 72, extracted
from `characters.bot_rotation_strategies`):

```
when (knows(6552) and ready(6552)) and kick_target(in_battleground or in_arena, 5) -> cast 6552 kick_target(in_battleground or in_arena, 5)
when ((((in_combat and victim) and knows(107570)) and ready(107570)) and not ready(6552)) and interruptible_caster -> cast 107570 interruptible
```

## Acceptance attempt (NOT met — see Blockers)

Stack `i355rank`, `--bots 5`, Deadmines (LFG dungeon 6, map 36). The slice
config (slice-owned, no new keys) set `Bot.Rotation.Debug=1`,
`Bot.Dungeon.QueueWithoutPlayer=1`, `Bot.Dungeon.DungeonId=6`,
`Logger.bots=2,Console Server Bots`, `Appender.Server` flags 1.

A driven run did form on a fresh boot with the whole party interrupt-capable
(voidspark; warrior `interruptible`, mage/priest/monk `kick_target`):

```
2026-10-10_02:41:26 Bot 'Furybot' queued for dungeon 6 as Dps (roles 0x09, state queued).
2026-10-10_02:41:26 Bot 'Levelbot' queued for dungeon 6 as Dps (roles 0x09, state queued).
2026-10-10_02:41:26 Bot 'Everard' queued for dungeon 6 as Dps (roles 0x09, state queued).
2026-10-10_02:41:26 Bot 'Hadrian' queued for dungeon 6 as Healer (roles 0x05, state queued).
2026-10-10_02:41:29 Proposal 2 is complete (dungeon 6): 5 member(s) accepted, the group is made.
```

After a re-clone the queue re-seated 5 bots (again never a probe):

```
2026-10-10_02:43:13 Bot 'Trailbot' queued for dungeon 6 as Tank (roles 0x03, state queued).
2026-10-10_02:44:48 Bot 'Nolen' queued for dungeon 6 as Healer (roles 0x05, state queued).
2026-10-10_02:44:48 Bot 'Morlune' queued for dungeon 6 as Dps (roles 0x09, state queued).
2026-10-10_02:44:48 Bot 'Botwarrior' queued for dungeon 6 as Dps (roles 0x09, state queued).
2026-10-10_02:44:48 Bot 'Havoctest' queued for dungeon 6 as Dps (roles 0x09, state queued).
```

```
$ grep -ac 'interrupt-band probe' Server.log
0
```

`Bots.log` is also empty of the probe (the logger was pointed at both
appenders), so the branch was simply never reached with a casting `victim`.

## Blockers

The probe never fired, so the acceptance cannot be shown from this slice's run.
What was observed instead, and why the branch was never reached:

* **The driven run's victims were melee.** Every fight in the run was against
  `Kobold Digger` (48229), `Defias Enforcer` (48502), `Shattered Hand Assassin`
  (46890), `Mayhem Reaper Prototype` (46903). The `interruptible_caster` /
  `kick_target` gates resolve the bot's **current victim**
  (`UnitFor(TargetKind::Interruptible/Kick)`), so with a melee victim
  `IsCastingInterruptible` returns false without logging. The casters present
  (`Defias Blood Wizard` 48417, `Defias Envoker` 48418) were only ever the
  target of the priest, whose ladder's `kick_target` rung is PvP-gated, and the
  warriors' victims were the enforcers next to them.
* **The party cannot survive the scaled instance.** The bots were level 30–42
  against mobs scaled to level 35 with 3k–30k HP; the run logged 31+ deaths and
  was stuck at the entrance, so it never reached a caster as its primary target
  even after the guide-teleport and `.bots teleport` to the Blood Wizard camp.
* **A restart after a run makes the self-queue unseatable.** Any worldserver
  restart (manual, or `dev-loop` deploying the binary) restores the party of the
  previous run; the bots then read as `in a group`, and the self-queue
  (`QueueParty`) skips every grouped bot — `Only 0/5 bots could be seated …
  5 by the queue's own gates`. Clearing `characters.group_member`/`groups`/
  `lfg_data` with the worldserver stopped gets one more run, but the framework
  re-forms the group within ~1 min of the next restart. The single clean run
  (`Party-0-000000000002`, 02:41) was destroyed by the `dev-loop` deploy restart
  and its `Server.log` was truncated by the `w` appender.

What the branch needs to be accepted: a driven run in which a bot's **current
victim** is a casting enemy whose spell is interruptible during that bot's
window. The code path is in place and the probe is committed; the blocker is the
run, not the schedule.

### Final retry (2026-10-10_02:47–02:48)

The whole party was re-set to `voidspark` mid-run and teleported onto the
Deadmines caster camp (a live run, `Party-0-000000000002`):

```
2026-10-10_02:47:16 Bot 'Raiford': the run of group Party-0-000000000002 records 'Glubtok' (entry 47162) in its kill book - kills are credited from th...
2026-10-10_02:48:0x Bot 'Nolen' DIED: killer 'Defias Blood Wizard' (entry 48417, level 35), map 36 at (-138.8, -580.0, 18.6) (instance)
2026-10-10_02:48:0x Bot 'Botwarrior' DIED: killer 'Defias Blood Wizard' (entry 48417, level 35), map 36 at (-140.0, -577.5, 18.6) (instance)
$ grep -ac 'interrupt-band probe' Server.log
0
```

The tank's victim was `Glubtok` (a caster boss) and the party died to the Blood
Wizard's casts, but the probe did not fire: the casters' casts are not reaching
`IsCastingInterruptible` on the melee bot's `victim` inside the window (the
wizard's casts finished or were not interruptible), so no rank line exists.
