# i1918e: the recovery lane after a death or a wipe (item 1918, step 6)

Offline run: code, tests, archives. No party ran on this build. Base: `a84d91ee504` (`slice/i1903ea`, eleventh merge round); the
merge was a fast-forward, so no generated SQL changed and none is added.

The lane itself existed at the base: `53da8334c9d` had replaced `UpdateWipe` with `BotRecoveryOrders` / `BotRecoveryRules` and the
order kind `Recovery`. This step traces it, moves what was still in `BotDungeonMgr`, turns the inline decisions into rules, and
fixes what the archives show wrong.

## From a death to the next pull

Owner of every state is the recovery lane (`BotRecoveryOrders`, `Run::Recovery`, `Run::WipeWatch`) unless named.

| state | what happens | bound |
|---|---|---|
| death seen | `SyncRun` hands the death and the roster to the lane; `Group.recovery.start` | the tick |
| wipe latch | 3 dead now, or 3 deaths in the window (a raid: half) | window 30 s; the run ends after 600 s in the wipe or a third wipe |
| corpse, boss encounter | battle resurrection while ready with a charge; else waits for the encounter's end | 180 s from the death, then the carrier or the release |
| corpse, keystone trash fight | battle resurrection, any role; none ready: releases if the way back is 30 s or less, else waits for the carrier | 90 s from the death |
| corpse, trash fight without a keystone | waits for a carrier within 150 yd; none: releases | 90 s from the death, 20 s after the fight |
| corpse, wipe | releases (`BotAIDeath`) | jitter up to 4 s |
| battle resurrection order | battle resurrection lane (`PlanBattleResOrders`): tank, healer, damage dealer, then who died first | its order's deadline |
| resurrection after the fight | rotation (`TryResurrectPartyMember`) | the corpse's 20 s |
| stands up | `Player::GetDungeonEntrance`: the checkpoint, else the finder's point, the areatrigger, the lock | the teleport's ack |
| wipe hold | the released wait where they stand while a member fights or the pack goes home | 45 s for a fighting member, 90 s for the pack |
| run back | along the leader's cleared route; links through `BotCrossOrders` | no nearer for 6 s: next point; 20 s at a link or the goal: relocated |
| regroup | wipe: 30 yd of route before the wiped pull, clear of living creatures by their aggro range + 10 yd; else at the corpse | none while a member is dead |
| top-up | party buffs, health 90 %, healers' mana 80 % | 25 s after the last arrival |
| resume | orders closed, clocks reset; `BotPrepOrders::NoteResume` and `BotCarryOrders::NoteResume` | the whole recovery 240 s once nobody is dead |
| next pull | puller (`PullerPrelude`), the healers' hold asked again | healers' hold |

A tank's death differs in one point: `run.Tank` names a living member, so the route stops growing until the tank is back. Without
a keystone there is no battle resurrection in trash.

## Moved

| from | to |
|---|---|
| `BotDungeonMgr::IsWipeRecovery`, `EncounterInProgress` | `BotRecoveryOrders::Owns`, rule `OwnsMember` |
| `SyncRun`'s death window and roster count | `BotRecoveryOrders::NoteDeath`, `NoteRoster`, rule `PruneDeaths` |
| the wipe reset in `ApplyStagedGuideStart` | `BotRecoveryOrders::Reset` |
| inline in the lane: latch, run end, clear regroup point | rules `Wiped`, `WipeEndOf`, `ClearGoal` |

No recovery decision is left in `BotDungeonMgr`. The state structs stay on `Run`, as they move with the run between
controllers. Row names are unchanged; `Group.recovery.call` gains `run_back_s`, `Group.recovery.point` gains `route_from`.

`old-vs-new.cpp` compares the removed code (transcribed) with the rules on 2,000,000 random inputs: 0 differences outside the
listed fixes (`old-vs-new.txt`). Build: `g++ -std=c++20 -O2 -I<dir with a Define.h naming the integer types>
-I../../../src/server/game/Bots old-vs-new.cpp`.

## Fixes

| # | seen in the archives | cause | change |
|---|---|---|---|
| 1 | 20 s at the Ethereal Pyre, then a teleport (`relocated why=hop`), 131 relocations in 32 of 89 wipes | the hold asked the combat flag, which a far Starvation Effigy (245567) keeps up, so the follow layer also ran and spent the shared 1 s link probe before the run-back asked | `OwnsMember` asks whether the member fights; the run-back has its own probe clocks in `BotCrossOrders` |
| 2 | 20 of those at a gap of 21-22 yd near (4330, -4990) with no link | any route gap over 20 yd counted as a link | a gap is a hop only when a link joins it (`LinkJoins`) |
| 3 | the wipe hold ran to its 90 s bound in 51 of 78 | any wiped creature in combat held, also one that stands and cannot reach anyone | `StillResets`: it must evade, move, or have a living member within 50 yd |
| 4 | a damage dealer dead in keystone trash lay a median of 68 s (raised) or 96 s (released) with a charge unused (`calls.txt`); 87 of the 173 such waits had a charge and a battle resurrection ready | `PlanBattleResOrders` and `DecideDeath` allowed tank and healer only | every role |
| 5 | every release stood up at the hub | `GetDungeonEntrance` returned the finder's point or the areatrigger before the checkpoint the instance script sets | the script's checkpoint first, except in raids |
| 6 | no archive case | the clear test ran from the route's first point, so with a checkpoint a creature left alive before it would pull the party back | `ClearGoal` and `SafeIndexBefore` start at the release point |
| 7 | no archive case; found reading `BotCarryOrders::Decide` | `Run.Carry.Done` was never cleared after a wipe: the reset boss's carried pulls were not carried again | `BotCarryOrders::NoteResume` |

Fix 5 also applies to players: it is the release point the Den script documents. The staging's path clearing
(`BotStageMgr::ClearPathTrash`) reads the same function and so clears from the checkpoint.

**Note #2099 (stranded after the tank's death).** That run is older than the recovery lane; its members had no order to walk back.
The archives read here have no `Group.stuck.stuck` row. Nothing further changed for it.

**Regroup give-ups.** The 11 `Group.lead.regroup gave_up` rows are 45 s walk holds after a wipe or late in a run. One cause, a
member 0 yd away and 1.8 yd higher failing the sight test, is already fixed by `i1903ex`, which is in the base. The others were not
traced one by one.

**Checked, not changed.** Gate uses: a spent spawn is spent in the instance's world state too, so it stays spent. Overlap and
leftover state is already cleared at the resume (`BotPrepOrders::NoteResume`).

**The living party still waits for a runner.** Going on without a damage dealer looks cheaper than waiting, but the pull's own
gather hold waits for distant members, and that belongs to the puller (step 5).

## Retail against ours

Cached logs of five keystones +21 to +25 (`retail_deaths.py`): 8 deaths, a small sample.

| | retail | ours |
|---|---|---|
| battle resurrection | 7 of 8 deaths, 5 of them damage dealers; next cast 3.0-16.0 s after the death | 72; standing after a median of 2.0 s |
| release | 1: at the checkpoint within about 3 s, back in the fight at 13.6 s | 806; standing after a median of 5.8 s, at the hub |
| resurrection after the fight | none | 117; standing after a median of 17.7 s |

Retail counts to the next cast, ours to standing up. The one retail release stood near (4244, -5335); our `world_safe_locs` 912192
is authored at (4252, -5284), about 50 yd away, and was left as it is.

## Seconds to the next pull (projection)

`project.py`, over recoveries whose next pull is in the archive (`projection.txt`):

| median, s | before | after |
|---|---|---|
| wipe, first death to next pull (n = 49) | 214.2 | 155.4 |
| wipe, latch to next pull | 197.8 | 118.3 |
| no wipe, first death to next pull (n = 75) | 100.7 | 94.0 |

Mean saving per wipe: hold 29.8 s, way back 18.0 s, relocations 3.4 s. The way back uses straight lines x 1.3 at 7 yd/s, and takes
the place of the wipe as the sign of which checkpoint was active. Recoveries with no later pull (40 of 89 wipes) are left out.

## What this cannot show

* That a raised damage dealer changes the fight, or that charges run short for a later tank death: no charge is kept back.
* That a member released from (4252, -5284) finds its way: the route's nearest point is assumed walkable from there.
* That a creature which no longer holds the run-back stays away from the party when it comes back.
* Any of the numbers above on a party of this build.

## Checks

* `./dev-loop.sh --stack i1918e` at `0ecd049690d` (the C++ of this branch): built without a compiler warning, booted, running
  revision ok.
* Unit tests at `0ecd049690d`: `[recovery]` 17 cases, 115 assertions; `[bots]` 100 cases, 2190 assertions; the whole binary 496
  cases, 738139 assertions; all passed.
* `old-vs-new.cpp`: 0 differences outside the listed fixes.
* `DBErrors.log` against the base boot, GUID counters left out: no new line. The `Validate()` lines are the same.
* `wow-sql-migration check`: `verdict: ok`. No SQL and no configuration key is added.
* `tools/tests/bot-state-teardown.py --ref slice/i1918e`: 0 findings. `tools/tests/bot-event-log-schema.py`: ok.

## One later party run

One wave of the finder-formed Den keystone parties, then on its archive:

    python3 docs/evidence/i1918e/extract.py ...        # the usage is in its header
    python3 docs/evidence/i1918e/recoveries.py deaths.sqlite

| check | pass |
|---|---|
| `Group.recovery.relocated` with `why=hop` | none at the Ethereal Pyre |
| `Group.recovery.wipe_hold_end` `since_wipe_s` | below 90 unless a creature really walks home |
| `Group.recovery.call` of a damage dealer, `keystone`, charge and battle resurrection ready | `wait_battle_res`, then `resurrected_by_player` |
| `Combat.death.revived` after The Hoardmonger's death | `at_x`, `at_y` near (4252, -5284), not (4411, -4920) |
| first death to next pull, wipe and no wipe | against 214.2 s and 100.7 s |
