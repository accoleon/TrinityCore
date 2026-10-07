# Roadmap item 218, decision w1 — the wipe trigger becomes a windowed death rate

Slice `slice-wipe218`, branch `slice/slice-wipe218` (base `bots` @ `dc257819b1`).
Binary banner of the tested build:

```
TrinityCore rev. 4763d9b0030f+ 2026-10-06 20:40:59 -0700 (slice/slice-wipe218 branch) (Linux, x86_64, Release, Static)
```

(`4763d9b003` is this branch's commit; the `+` is the flap fix below, committed with this file.)
Raw logs live in the slice (`logs/worldserver/`): the wipe cascade is on the `bots` logger, which
writes **`Bots.log`**, not `Server.log`.

## The change (C++, `src/server/game/Bots/BotDungeonMgr.{h,cpp}`)

* `BOT_DUNGEON_WIPE_RECOVERY_SECONDS` 90 -> **600**; new `BOT_DUNGEON_WIPE_WINDOW_SECONDS = 30`.
* `Run::DeathTimes` (`std::deque<uint32>`, timestamps in ms) records every death transition in
  `SyncRun` and is pruned to `Bot.Dungeon.WipeWindowSeconds * 1000` there.
* `UpdateWipe` reads `Bot.Dungeon.WipeWindowSeconds` (default 30), prunes again and computes
  `windowDeaths = run.DeathTimes.size()`. The latch-open test becomes
  `members >= 3 && (run.DeadOnMap >= threshold || windowDeaths >= threshold)`; window 0 leaves
  `windowDeaths` at 0 (the pre-w1 count-only behaviour).
* The detection line names the window and both counts.
* `run.DeathTimes` is cleared with the other resets when `wipeDeaths <= 0`.
* The latch **close stays** `run.DeadOnMap == 0 && WipeReformed(...)`, and R8's out-of-time /
  out-of-wipes logic is unchanged.

### The one addition the contract did not name: the window is consumed when the wipe is over

Live on the first build the windowed trigger flapped. `WipeRecoveries` reached **3726** in ~3 min and
R8's out-of-wipes bound stood the run down (`3726 wipe(s) of the run, over Bot.Dungeon.WipeMaxRecoveries = 2`),
with **3726** `wipe detection` / **3725** `the wipe ... is over` lines and no completed regroup after
the first. Cause: the deaths that open the latch stay on `DeathTimes` for the whole 30 s window, so
the tick the latch closes (nobody down) the same batch re-opens it — `run.DeadOnMap == 0` is true the
moment the 4 s corpse recovery stands the dispersed corpses up.

Fix: `run.DeathTimes.clear()` in the latch-close block (alongside the existing resets) — a closed wipe
consumes the deaths that opened it; the next wipe needs fresh deaths inside the window. The close
*condition* and R8 are untouched.

## Configuration in effect (shipped revive-on)

```
Bot.CorpseRecovery.InDungeons   = 1
Death.DungeonReviveAtEntrance   = 1
Bot.Dungeon.WipeDeaths          = 3
Bot.Dungeon.WipeWindowSeconds   = 30
Bot.Dungeon.WipeRecoverySeconds = 600
Bot.Dungeon.WipeMaxRecoveries   = 2
Bot.Dungeon.QueueWithoutPlayer  = 1     (slice-local, to stage the all-bot run)
Bot.Dungeon.DungeonId           = 12    (Stormwind Stockade; LFGDungeons.db2 id 12, map 34)
```

The five bots were moved to the era that carries the Classic bit (`.bots chromietime <bot> cata`);
the manager then seated 1 tank / 1 healer / 3 damage, the proposal completed and all five were
teleported into map 34. The run was driven by the compiled guide
`Dungeon Guides\Classic Dungeons\The Stormwind Stockade (47 step(s))`.

## The live run (all-bot LFG, shipped revive-on config)

```
Bot 'Trailbot': the ending phase of the run of group Party-0-000000000001 is over - the last pack is credited, logged and looted, so its 5 member(s) leave the finder group and are sent out of instance map 34.
instance run: 8 pull(s), 9 death(s) - group Party-0-000000000001 on LFG dungeon 12 map 34, 469 s, 65 creature(s) killed (the run's own book declared the dungeon a *full clear* - every boss encounter the map's instance script knows is DONE (3 of 3, the 0 the script summons excluded as event-summoned for map 34: no row for this map: every boss its instance script knows has a static spawn)); the party is out of the run
```

Two wipes, both completed recoveries (the pre-change binary produced **no** `wipe detection` in this
config — the 2026-09-29 A/B only reproduced a wipe with the in-dungeon revive off):

```
Bot 'Furybot' wipe detection: 3 of 5 member(s) are dead on map 34, and 3 died within Bot.Dungeon.WipeWindowSeconds = 30 s, encounter=0 (Bot.Dungeon.WipeDeaths = 3) - the run holds the pull and the party re-forms at the run's entrance (wipe 1 of the run)
Bot 'Everard' regroups at the instance entrance (66.8, 0.8, -23.0) map 34: 3 of 5 member(s) are dead on the map and no encounter is in progress - 68 yd to go, arriving within 10 yd (wipe 1 of the run)
Bot 'Everard': the wipe of the run of group Party-0-000000000001 is over after 8 s - nobody is dead on map 34 any more and the party is back at its entrance (within 10 yd); 1 wipe(s) of the run so far
Bot 'Furybot' wipe detection: 3 of 5 member(s) are dead on map 34, and 3 died within Bot.Dungeon.WipeWindowSeconds = 30 s, encounter=1 (Bot.Dungeon.WipeDeaths = 3) - the run holds the pull and the party stops feeding the fight (wipe 2 of the run)
Bot 'Everard' wipe disengage: 3 of 5 member(s) are dead on map 34 while an encounter is in progress - the party stops attacking instead of feeding it (0 s in the wipe, 2 of the run)
Bot 'Levelbot': the wipe of the run of group Party-0-000000000001 is over after 6 s - nobody is dead on map 34 any more and the party is back at its entrance (within 10 yd); 2 wipe(s) of the run so far
```

Deaths 1-3 open wipe 1; the party regroups and is back at the entrance 8 s later. Deaths 5-7 open
wipe 2 mid-encounter (`encounter=1`) → disengage; it is over 6 s later. 9 deaths over the 469 s run,
no R8 stand-down, full clear.

## Report

| metric | value |
|---|---|
| `wipe detection` | 2 |
| `wipe disengage` | 1 |
| `regroups at the instance entrance` | 1 |
| `the wipe ... is over` | 2 (after 8 s and 6 s) |
| `stood down on its wipe policy` | 0 |
| `died in the dungeon run` | 9 |
| run length | 469 s |
| `RestartCount` | builder 0, worldserver 0, db 0 |
| assertion lines (`grep -ci assert`) | 0 in `Server.log`, 0 in `Bots.log`, 0 in `DBErrors.log` |
| binary | `TrinityCore rev. 4763d9b0030f+ 2026-10-06 20:40:59 -0700 (slice/slice-wipe218 branch)` |

Acceptance met: with the shipped revive-on config the run emits `wipe detection` lines and a wipe
completes a regroup (`the wipe ... is over`) instead of the run ending on the old 90 s bound.
