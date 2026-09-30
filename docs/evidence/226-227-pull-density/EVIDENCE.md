# Items 226 + 227 — the density-paced pull and the bounded gather hold (slice `pull226`)

Branch `slice/pull226`, worktree `stacks/pull226/tree`. Server-side only, no client.
Binary of the measured run: `TrinityCore rev. 48ef2669a8c8+ 2026-09-29 21:10:03 -0700 (slice/pull226 branch)`
(built in-slice: `wow_stack op=build slice=pull226`, incremental 13 s, five objects rebuilt including
`Bots/BotDungeonMgr.cpp`; **no compiler warning was printed for any of them** — the build's own output is
the record and it carries no `warning:` line).

## 1. What changed

`src/server/game/Bots/BotDungeonMgr.{h,cpp}`, `src/server/worldserver/worldserver.conf.dist` (the four
new keys) and the slice's live `configs/worldserver.conf` (same four values — the live conf lives
*outside* the worktree, so it is not part of the branch commit; the values are `Bot.Dungeon.PullMaxEngaged
= 3`, `PullMaxNearby = 12`, `PullMinHealthPct = 35`, `GatherTimeoutSeconds = 45`).

**226 — one density gate over both pull paths.** `BotDungeonMgr::PullDensity` (`MeasurePullDensity` +
`Refusal`) is measured once per pull decision and asked by **both** paths: `PickNextPack` (the proximity
finder, per candidate) and `PickGuideTarget` (the compiled guide's own target). The room skip is gone as
a *reason to pass over*: `pack.size() > MaxPackSize` no longer refuses a pull — `MaxPackSize` now bounds
the pack a pull **commits** to (the nearest N of the cluster, anchor included). What refuses a candidate
now is live engagement:

| key | default | what it caps | where the number comes from |
|---|---|---|---|
| `Bot.Dungeon.PullMaxEngaged` | 3 | fightable creatures **already fighting the party** | the reference mine's own pull segmentation (`Voidspark/State_Idle.cpp`: `pack_clear_0c = fightable_attackers_count() < 3 && near_real_hostiles_0c < 4 && hp_pct() > 35`) |
| `Bot.Dungeon.PullMaxNearby` | 12 | **un-engaged** fightable hostiles within `Bot.Dungeon.PackRadius` of the candidate | the pass-over histogram the room skip produced: clusters of 7/8/9/10/11 seen 289/399/470/938/819×, 13/14 seen 190/1233×; 7-11 are the honest rooms (Randolph Moloch's is 7, Hogger's 6), 12 the top of that range |
| `Bot.Dungeon.PullMinHealthPct` | 35 | the puller's own health | the same reference (`hp_pct() > 35`) |

Both caps and the health are re-read every tick, so the gate opens *later* rather than never — which is
exactly what the room skip could not do. `passes over '<name>' (entry N): <reason>` stays the one
counter, with the reason naming the count and the key that set it.

**The measured correction inside 226 (this is the design fact the run taught).** The first live window of
this slice opened **0 pulls**: 16 425 `passes over` lines, every one of them `11 creature(s) are already
fighting the party, at Bot.Dungeon.PullMaxEngaged = 3`, because the Stockade's entrance blob aggros the
party on sight — so every candidate in range was an ongoing fight and the puller refused all of it for
ever. The cap therefore paces **new** engagement only: a candidate that is *itself* one of the engaged
creatures is the fight the run is already committed to (the assist holds it whatever the puller decides)
and is never refused. That one window is the reason the rule is not a bare `Engaged < 3`.

**227 — the bounded gather hold.** `Bot.Dungeon.GatherTimeoutSeconds` (default 45): when it is spent the
pull proceeds **without** the straggler, the run says so once, naming the member and its distance, and
the clock stays spent until the party gathers again (so one hold gives up once). The *existing* hold line
now also names the bound it is under; the watchdog's other behaviour (patch 0204) is untouched. 45 s =
three re-statements of the hold's own 15 s relog, more than an honest walk-back (~7 s for 50 yd) and more
than the corpse hold it may be waiting on (`BOT_DUNGEON_RECOVERY_HOLD_MS` = 8 s), and under the guide
step's own 60 s bound so a held gather never costs the run its step.

## 2. The run (the recipe of `docs/evidence/221-strategy-ab/ARM-RECIPE.md`, verbatim commands)

```
# roster + keys, before the boot (the recipe's defect: a per-bot row is read at login)
wow_stack op=db slice=pull226 database=characters \
  query="UPDATE character_bot_roster SET enabled = 0; UPDATE character_bot_roster SET enabled = 1 WHERE guid IN (6, 11, 24, 27, 31);"
# slice configs/worldserver.conf: Bot.Dungeon.Enabled = 1, QueueWithoutPlayer = 1, DungeonId = 12,
#   PartySize = 5, MaxLevelDelta = 3, ChromieTime.Expansion = "cata", and the four new keys
wow_stack op=build slice=pull226                       # 13 s incremental, deploy + restart
wow_stack op=console slice=pull226 command="saveall"
wow_stack op=db slice=pull226 query="DELETE FROM lfg_data; DELETE FROM \`groups\`; DELETE FROM group_member;"
wow_stack op=down ; wow_stack op=up                    # fresh instance, log appender truncates -> the log IS the window
# one attach carries all five (the era gate refuses a Classic dungeon without it)
console: .bots chromietime Trailbot cata ; .bots chromietime Hadrian cata ; .bots chromietime Kuthbert cata ;
         .bots chromietime Thibault cata ; .bots chromietime Jeremiah cata
# -> Bot 'X' queued for dungeon 12 as Tank/Healer/Dps
```

**Boot, verbatim** (the loader lines for the new keys; `Missing name` must not appear for them):

```
TrinityCore rev. 48ef2669a8c8+ 2026-09-29 21:10:03 -0700 (slice/pull226 branch) (Linux, x86_64, Release, Static) (worldserver-daemon) ready...
Bot 'Jeremiah' is in a dungeon run driven by the compiled dungeon guide 'Dungeon Guides\Classic Dungeons\The Stormwind Stockade' on map 34 (53 step(s)): the guide's boss order and coordinates take the party, the role-tagged tactics go to the members holding that role
```

`grep -c 'Missing name' logs/worldserver/Server.log` → **0** (the four keys are in the slice's
`configs/worldserver.conf`; the dist carries them too, in this branch's commit).

## 3. The counts (window: the boot that started the run, 3843 log lines, ~4 min; `runmetrics.sh` extended with the `PASS` line)

```
grep -cE 'pull [0-9]+ of the run'   = 2
grep -cE 'kill [0-9]+ of the run'   = 14
grep -cE 'death [0-9]+ of the run'  = 5
grep -cE 'wipe [0-9]+ of the run'   = 3
grep -c  'passes over'              = 0        <-- baseline at cap 6: 95 693 in one 951 s run
grep -c  'already fighting the party'          = 0
grep -c  'un-engaged hostile(s) stand within'  = 0
grep -cE 'holds the pull for the party'        = 2
grep -cE 'waited [0-9]+ s for the party'       = 1
grep -cE 'walks the party to guide step'       = 3
grep -cE 'holds the run'                       = 0
grep -c  'threat 0.0'                          = 9
```

Stack health for the whole measurement: `RestartCount 0` on both containers, no assertion, no segfault
(the worldserver was restarted cleanly twice with a run in flight — item 208's old crash did not
reproduce). The run was still live at capture, so no `instance run:` summary line exists.

**`passes over` is 0 vs 95 693.** The reason is the correction above and it is the honest reading: in this
instance the party aggros the corridor as it walks, so the candidate the puller picks is *already* one of
the creatures fighting the party, which the gate always allows. The density half
(`PullMaxNearby`) consequently **did not fire in this window** — an unfired path is a reportable fact, not
a pass. What the gate does still refuse (in the first window, before the correction) is documented in §1.

## 4. Item 227, verbatim

```
Bot 'Trailbot' holds the pull for the party: 2 of 5 member(s) within 30 yd ('Thibault' is 69 yd back) - the hold gives up after 45 s
Bot 'Trailbot' holds the pull for the party: 2 of 5 member(s) within 30 yd ('Hadrian' is recovering from corpse recovery, 68 yd back) - the hold gives up after 45 s
Bot 'Trailbot' waited 45 s for the party: 1 of 5 member(s) within 30 yd (Thibault is 67 yd back) - the pull opens without it and the assist re-acquires whoever catches up (Bot.Dungeon.GatherTimeoutSeconds = 45)
Bot 'Trailbot' pulling 'Shifty Thief' (entry 46381) with 5 in the pack, at (135.4, 0.2) map 34 - pull 1 of the run
```

The timeout fired **once**, named the straggler (`Thibault`) **and its distance** (67 yd back), and the
pull opened on the **very next line** — the pull proceeded without the straggler. Two holds were entered
and both were bounded; no window shows the item-211 wedge (119 re-statements over ~30 minutes); the whole
run is 2 holds and 1 give-up. The later `pull 2 of the run` (line 3741) shows the run still pulling
afterwards, and the party's own fights continued around it (the assist is independent of the hold).

## 5. Guide cursor and the walk (the 253 observation, reported only — not chased)

```
Bot 'Trailbot' walks the party to guide step 1 ('objective', objective floor 1) at (145.5, 0.7) - 8 yd to go (0 step(s) of the guide's order followed so far)
Bot 'Trailbot' walks the party to guide step 1 ('objective', objective floor 1) at (145.5, 0.7) - 79 yd to go (1 step(s) of the guide's order followed so far)
Bot 'Trailbot' walks the party to guide step 1 ('objective', objective floor 1) at (145.5, 0.7) - 79 yd to go (2 step(s) of the guide's order followed so far)
Bot 'Trailbot' pulling 'Shifty Thief' (entry 46381) with 5 in the pack, at (135.4, 0.2) map 34 - pull 1 of the run
```

**The 253 pattern reproduces on this binary**: the cursor sits on a *guide* step while the tank has
`threat 0.0` on the mobs the party meets —

```
Bot 'Hadrian' fights 'Vicious Thug' (entry 46379) from range (24.0-30.0 yd): 9.1 yd, threat 0.0
Bot 'Jeremiah' is in melee range of 'Vicious Thug' (entry 46379): 61.9 yd (its melee reach 5.0), threat 0.0
Bot 'Trailbot' is in melee range of 'Petty Criminal' (entry 46382): 3.1 yd (its melee reach 5.0), threat 0.0
Bot 'Trailbot' is in melee range of 'Rowdy Troublemaker' (entry 46375): 63.5 yd (its melee reach 5.0), threat 0.0
```

**Does the new pacing gate apply to the walk-to-guide path? No — only to a pull decision.** In the code,
`WalkToGuideStep` is called *before* any candidate is chosen (`BotDungeonMgr::UpdatePuller`, the guided
branch: `if (WalkToGuideStep(...)) return;` precedes `PickGuideTarget` / `PickNextPack`), so the gate is
never consulted while the party walks: the party still walks the guide's corridor while the assist opens
on whatever meets it, and the tank's own threat on those creatures stays 0.0 (it opens only on the pull's
own victim). Item **253 is therefore its own item, not a by-product of 226** — the missing rule is "pull
as you go" (or a walk that stops for an engagement), which this slice does not add.

## 6. What is committed

* `src/server/game/Bots/BotDungeonMgr.h` — `PullDensity` (+ its `Refusal`), `MeasurePullDensity`,
  `LogPullRefusal`, the new `Run` fields (`GatherHoldSinceMs`, `GatherTimedOut`), the changed signatures.
* `src/server/game/Bots/BotDungeonMgr.cpp` — the gate, the trimmed pack, the bounded hold, the two new
  cap-comment blocks (constants + measured defaults).
* `src/server/worldserver/worldserver.conf.dist` — the four keys with their defaults and the measurement
  that picked each; `MaxPackSize` / `PartyGatherRadius` / `Goal.Enabled` docs corrected to what the code
  now does.
* `docs/evidence/221-strategy-ab/runmetrics.sh` — the `PASS` line (`passes over` + both reasons + the
  gather give-up count).
* this file, and `run-window.log` (the raw window the numbers above came from).
