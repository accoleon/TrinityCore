# i1873a: BotRotationMgr::UpdateBot cost (rotation_update_bot)

Branch `slice/i1873a`, based on `bots` 77b78255ec.

| commit | what |
|---|---|
| 2a56795a29 | BotPerf sub-timers in `BotRotationMgr::UpdateBot` and `RunDslRotation` (the "base" build of every side below) |
| 6f33bbd036 | the fix (the "after" build) |

## Staging (identical on both sides)

- slice `bots.conf`: `Bot.AutoLogin.Min = Max = 0` (no pool), `Bot.Stage.SkipFinderItemLevel = 1` (the Den party's finder
  entry); everything else as live (`Bot.Perf.Enable = 1`, `Bot.Perf.WindowSeconds = 60`).
- perf load, staged in this order on a fresh slice: `questing-mixed.stage` (80 questing bots, levels 15/20/25/30),
  `den.stage` (the level-90 Den of Nalorakk finder party, dungeon 3051), `raids-3470-3421.stage` (two raid finder
  groups of 25 on map 3004). 136 bots online.
- Den rotation copies: `den.stage --suffix a..p` on slices with no pool.

| slice | build | role |
|---|---|---|
| i1873a | 2a56795a29 | base: perf load (staged 09:31:44 PST), Den run 1 |
| i1873b | 2a56795a29 | base: Den copies a-h (09:37), i-p (10:15) |
| i1873c | 6f33bbd036 | after: perf load (staged 09:46:01 PST), Den run 1 |
| i1873d | 6f33bbd036 | after: Den copies a-h (09:47), i-p (10:15) |

Perf windows: staging + 10 min to staging + 25 min. Base 09:42:00-09:57:00, after 09:56:01-10:11:01 PST. Both contain
the same load events at the same offsets (raid kills: Nek'zali + Twin Fangs at +3 min, Twin Fangs again at +13 min;
the Den party's run). The two windows ran under different host load (other slices' Den copies and staging), which
moves every timer, the untouched ones included (below).

## The cost split (base build, `botperf-base.tsv`)

% of one core over the 15-minute window, mean us per call:

| timer | calls/min | mean us | core % |
|---|---|---|---|
| rotation_update_bot (whole) | 658 659 | 12.61 | 13.84 |
| rotation_dsl (RunDslRotation, past the NextActionMs throttle) | 37 760 | 79.52 | 5.00 |
| - rotation_guard_match (Program::Match, early + step) | 1 598 318 | 1.10 | 2.94 |
| - rotation_cast_issue (CastSpell + bookkeeping) | 1 001 | 832 | 1.39 |
| - rotation_target_resolve | 53 213 | 4.06 | 0.36 |
| - rotation_cast_gates | 2 251 | 13.72 | 0.05 |
| - rotation_enemy_scan (enemies_within / target_enemies_within grid search) | 4 619 | 2.00 | 0.015 |
| - rotation_spell_lookup | 57 564 | 0.11 | 0.011 |
| - rotation_strike_hazard (grid search) | 211 | 16.6 | 0.006 |
| rotation_interrupt_ranks (RefreshInterruptRanks + ReleaseStaleInterruptClaims) | 658 659 | 4.55 | 4.99 |
| rotation_resolve (GetRotationSpec, ResolveStrategy, ResolveRotationProgram) | 635 152 | 0.66 | 0.70 |
| rotation_orders (engaged party: kick assignments, Run*Orders) | 69 605 | 5.86 | 0.68 |
| rotation_resurrect (TryResurrectPartyMember) | 658 659 | 0.45 | 0.49 |
| rotation_out_of_melee / verify_casts / heal_swap | 658 659 | 0.26 / 0.25 / 0.15 | 0.28 / 0.28 / 0.16 |
| rotation_casting (casting branch, cancel_channel rules) | 23 508 | 3.62 | 0.14 |
| rotation_pre_dsl (victim upkeep, auto shot, encounter tactics) | 37 760 | 1.83 | 0.12 |

In an early window with both raids engaged (09:32-09:33) `rotation_interrupt_ranks` was 12.3 % of a core of the 19.3 %
(9.9 us mean): every member of a 25-player raid rebuilt the party's ranks on every tick, calling
`RotationHasInterrupt` (spec, strategy and program lookups plus a walk of every rule's expressions) for all 25 members.

## Changes (6f33bbd036)

1. `RefreshInterruptRanks` writes a party's ranks once per world tick: a stamp (GameTime ms, run state) per party on the
   kick board; a member whose refresh would repeat the last write of the same tick returns. A sequence of refreshes keeps
   its final state (only consecutive identical writes are skipped). An ungrouped bot erases its rank entry once
   (`BotRotationState::InterruptRankMayHold`) instead of locking the board on every tick.
2. `RotationHasInterrupt` reads `Program::HasInterruptRule()`, set at load from the same rule walk
   (`ProgramHasInterruptRule`).
3. `ReleaseStaleInterruptClaims` sweeps each board once per world tick (controller board stamp; the process-wide board
   behind an atomic stamp and its mutex). A claim past its expiry is released at most one world tick later than before.
4. `BotRotationState::Resolved`: the bot's spec, strategy, rotation owner and program, resolved again when
   `_resolveGeneration` (bumped by every write to `_storedRotation` / `_storedStrategy`) or the bot's class, level or primary
   specialization changes. `UpdateBot`'s casting branch and main path and `RunDslRotation` read it.
5. The casting branch matches only the `cancel_channel` rules (`Program::CancelChannelRules()`, kept by `AddRule`).
6. `TryResurrectPartyMember` returns before `ResurrectRange` and `BattleResOrderTarget` when no other member on the
   bot's map is dead (the member walk below skips every living one).
7. `BotRotationState` is fetched once per `UpdateBot`; `RunDslRotation` no longer copies the strategy name per walk.

Not done, and why (the split):
- Per-walk enemies_within cache with a counting searcher: 0.015 % of a core (4.6 k grid searches/min, 2 us each).
- SpellInfo bound at load for literal spell nodes: `rotation_spell_lookup` 0.011 %; the `ready()`/`affordable()` gate
  lookups are inside `rotation_guard_match`, whose cost is the core's spell history and override lookups.
- Guard Match run twice: the step match runs for 3.5 % of the rules (57 k step lookups vs 1.6 M matches), so the early
  match is the cost; nothing to save by sharing.
- A per-interval (200-500 ms) split of the group walks: the per-world-tick party stamp takes the same cost out without
  changing the timing, so no timer was added.
- The rotation walk itself (rotation_dsl 5.0 %, guard match 2.9 %): the remaining largest part. No profiler is usable on
  the host (perf_event_paranoid 2 refuses the container's process), and a per-gate timer would cost more than a gate;
  it needs a gate-level split first.
- `rotation_cast_issue` is `Player::CastSpell` (core spell code).
- The per-tick `sConfigMgr` reads (`Bot.Rotation.Debug`, `Bot.Rotation.Enabled`, `Bot.Resurrect.Enabled`, ...): left for
  the BotConfig item.

## Before / after (`botperf-base.tsv`, `botperf-after.tsv`, `windows-*.tsv`)

15 one-minute windows each; p99 = the median window's log2 bucket bound; 136 bots on both sides.

| timer | calls/min base / after | mean us base / after | p99 us base / after | max us base / after | core % base / after |
|---|---|---|---|---|---|
| ai_update | 659 382 / 772 924 | 34.91 / 23.12 | 256 / 256 | 562 364 / 378 428 | 38.36 / 29.78 |
| rotation_update_bot | 658 659 / 772 246 | 12.61 / 5.24 | 64 / 128 | 495 224 / 143 608 | 13.84 / 6.74 |
| rotation_interrupt_ranks | 658 659 / 772 246 | 4.55 / 0.26 | 16 / 2 | 24 304 / 3420 | 4.99 / 0.33 |
| rotation_resolve | 635 152 / 744 058 | 0.66 / 0.15 | 4 / 2 | 6563 / 2725 | 0.70 / 0.19 |
| rotation_resurrect | 658 659 / 772 246 | 0.45 / 0.15 | 4 / 2 | 7366 / 4924 | 0.49 / 0.19 |
| rotation_casting | 23 508 / 28 189 | 3.62 / 2.69 | 16 / 16 | 3627 / 5995 | 0.14 / 0.13 |
| rotation_dsl (untouched) | 37 760 / 38 739 | 79.52 / 54.89 | 256 / 512 | 495 064 / 18 966 | 5.00 / 3.54 |
| rotation_guard_match (untouched) | 1 598 318 / 1 638 294 | 1.10 / 0.91 | 4 / 8 | 32 044 / 18 768 | 2.94 / 2.48 |
| rotation_cast_issue (untouched) | 1001 / 910 | 832 / 358 | 2048 / 2048 | 494 774 / 14 917 | 1.39 / 0.54 |

rotation_update_bot: -58 % mean, -51 % core. The untouched timers (the DSL walk, guard match, CastSpell) are 17-57 %
lower on the after side and the world ticked 17 % more often (calls/min): the base window ran under more host load.
The changed parts alone: interrupt ranks -94 % mean, resolution -77 %, resurrect -67 %; summed over their calls they
were 3.72 s of CPU per minute before (6.2 % of a core) and 0.43 s after (0.7 %), about 40 % of the base
rotation_update_bot.

Equal-load control (`botperf-concurrent-*.tsv`): both perf slices at once, 10:20-10:35 PST, after the content (raids and
Den party idle): rotation_update_bot 4.01 / 3.90 us mean (5.35 / 5.25 %), rotation_resolve 0.53 / 0.14 us, every other
sub-timer within noise. With no party in a run, `RefreshInterruptRanks` takes the cheap erase path on both sides; its
saving is the in-run cost above.

## Regression

Questing (`regress-base.tsv`, `regress-after.tsv`, the perf windows): `Guide.quest.turned_in` 560 / 608 per hour
(140 / 152, 18 / 19 bots, +8.6 %); over 20 minutes (staging + 10 to + 30) 594 / 615 per hour (+3.5 %).
`Guide.step.stuck` 0 / 0, `Pool.park.parked` 3 / 0.

Den of Nalorakk (`den-runs.tsv`, one row per party; 17 runs per side):

| side | runs finished | bosses killed | deaths | wipes | interrupts landed per run (sd) | kicks per run | resurrects | run seconds median | pulls mean |
|---|---|---|---|---|---|---|---|---|---|
| base | 17 / 17 | 51 / 51 | 0 | 0 | 36.6 (2.8) | 36.1 | 0 | 1326 | 30.6 |
| after | 17 / 17 | 51 / 51 | 0 | 0 | 36.1 (2.3) | 35.8 | 0 | 1308 | 30.4 |

No member died in a Den run, so the Den runs raise nobody on either side; the after perf slice logged one
`Combat.rotation.resurrect` `raised` (and the base slices none: no death).

Rotation leg (`rotation-runs.tsv`, `rotation-welch.tsv`; per run the three boss kills pooled by duration, Welch t on the
per-run dps):

| spec | base dps (sd) | after dps | dps delta | cpm base / after (delta) | Welch t |
|---|---|---|---|---|---|
| DeathKnight-Frost | 52 822 (14 %) | 53 220 | +0.8 % | 57.4 / 56.7 (-1.2 %) | +0.14 |
| Druid-Guardian | 66 064 (11 %) | 67 060 | +1.5 % | 77.8 / 78.5 (+0.9 %) | +0.37 |
| Druid-Restoration | 14 096 (8 %) | 13 988 | -0.8 % | 41.9 / 41.9 (-0.1 %) | -0.21 |
| Hunter-BeastMastery | 117 567 (8 %) | 115 009 | -2.2 % | 47.7 / 47.7 (+0.1 %) | -0.78 |
| Mage-Arcane | 100 525 (20 %) | 101 964 | +1.4 % | 43.7 / 42.7 (-2.2 %) | +0.23 |

The first wave alone (9 runs per side, `rotation-welch-wave1.tsv`) missed two cells: Hunter-BeastMastery damage -7.5 %
(Welch t -2.20) with casts per minute unchanged (47.6 / 47.6), and Mage-Arcane casts per minute -5.7 % (damage t -0.95).
The second wave (8 runs per side, `rotation-welch-wave2.tsv`) moved the other way (BeastMastery +4.2 %, Arcane +12.7 %
damage, cpm +0.5 % / +1.9 %), and the 17-run pool is inside every bound. The code path of both specs is the same before and
after except the timing-free changes above; the first wave's two cells are run-to-run variance of 16-36 s kills.

## Checks

- Build: `./dev-loop.sh --stack i1873a` (and i1873c/i1873d at 6f33bbd036): green.
- `SRC=<tree> ./check.sh --fast`: ALL OK, 88 passed.
- `SRC=<tree>` `tools/tests/rotation-dsl-tree.py` (dslcheck --check-engine, compile_dsl --verify-migrations),
  `dslcheck-pool.py`, `dslcheck-siblings.py`: ok.

## Files

Stage files; `botperf_summary.py`, `botperf_windows.py`, `regress.py`, `rotation_runs.py` (from i1872a), `den_runs.py`,
`rotation_welch.py`; the TSVs above; `encounters/<side>-<slice>[-<copy>]-encounter-<id>.{txt,json}` (telemetry encounter
reports of the 102 Den boss kills); `RAW-WINDOWS.md`.
