# i1903gv: merge round for the party run after i1903gf (Den of Nalorakk, map 2825)

Base `slice/i1903ea` (efc9c516ba8). One smoke party was staged; no party wave.

## Branches, in merge order

| branch | head | holds |
|---|---|---|
| `slice/i1903gp` | a6e2bc2e3b7 | i1903gf c15222a5c2b, i1903gi 1c6c809fa24, the measured-drop gather projection |
| `slice/i1903gm` | 28543c52ae7 | loose creatures and Effigies |
| `slice/i1903gl` | 7f29226a511 | Rotten Supplies spread, one Rotten Ground pool a member, 1 s after the hit |
| `slice/i1903gn` | acbd639fb9a | one priority enemy a stand, Feral at two enemies |

Not merged: `slice/i1903gf` 0a8ec70a568 (the dead wait while a living member still fights the pack at any distance). It is one
commit past the c15222a5c2b that gp holds.

## Conflicts

| merge | file | settled |
|---|---|---|
| gp | `BotGatherCapacity.cpp` `FitsBeside` | `ProjectBeside(drawn, ..., &*at, ...)`: gp's drawn model with the base's optional fight place |
| gp | `BotGatherProjection.h` | both includes, `<map>` and `<optional>` |
| gp, gm | generated rotation SQL | the branch's side taken in the merge, then `compile_dsl.py --migration` after all merges (54 rows, `--verify-migrations` ok) |

gl and gn merged without conflict. New migrations are `2026_12_21_14` and `_15` (characters); no number is used twice among them.

## Added

`Bot.Dungeon.GatherMaxCreatures` (default 0): in a keystone run `BotGatherCapacity::Choose` ends the gather before it holds more
creatures, those still fought counted by the share of their health; the first candidate is always taken. A run's own value:
`.bots dungeon gathermax <character> <creatures>` (0: no bound), sent once a member of the party is in the instance; it lasts as
long as the run. Row `Group.pull.capacity` `decide`: field `gather_max`, reason `gather_max` when the bound ended a passing gather.
Test in `tests/game/BotDungeonPrepRules.cpp`.

Slice `bots.conf`: `Bot.Dungeon.WalkOnLeftoverSeconds = 4`, `Bot.Dungeon.OverlapPullYards = 80`, `Bot.Dungeon.GatherMaxCreatures = 0`.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903gv` | builds, boots, `running revision ok` (f39c4046f126) |
| boot: `Missing name`, FATAL | 0, 0 |
| `DBErrors.log` against i1903ea's last boot | 4660 lines against 4664; no new line, only fewer `couldn't load path` lines |
| `tests/run-offline-tests.sh /tmp/i1903gv-t` | 748005 assertions in 611 cases pass |
| `rotation-dsl-tree`, `dslcheck-pool`, `dslcheck-siblings`, `dslview-kits`, `dslcheck.py`, `--check-engine` | pass |
| `compile_dsl.py --check-spells` | 13 `no-owner` findings, as on i1903gn |
| `wow-sql-migration check --stack i1903gv` | ok, 0 pending |
| `bot-state-teardown.py --ref slice/i1903gv` | 0 findings |
| `bot-event-log-schema.py --ref slice/i1903gv` | ok |
| `i1903gp/boot.check` | 6 of 6 |
| `i1903ea/seventeenth-round.check` | 15 of 15 |
| `i1903gl/boot.check` | 8 of 9: line 6 asks 52 failed `Validate` lines, the base has 47 |
| `i1903gf/boot.check` | 2 of 4: lines 3 and 4 ask `spike_stack` 0 (241816) and 0.11 (245855); gp's `2026_12_21_15` sets 0.17 on every row |

gi, gm and gn have no `.check` file.

## Smoke check (`smoke-key20.stage --suffix gv`, `gathermax Viadokgv 6`, `smoke.py` -> `smoke.txt`)

| asked | seen |
|---|---|
| pool about 1 s after a Rotten Supplies hit, where the member stood | 17 hits; a standing pool at the hit spot is first seen 1.01-1.02 s later in 11 of the 14 with a row (1.50-1.59 s in 3: the row is written when a bot next decides) |
| `priority_enemy` row | 5 |
| `gather_max` in the decision row | decision 1: 6 chosen of 17; decision 2: 3 beside 1; both `gather_max` 6 |

No death. Of the Rotten Ground ticks, one member-half-second holds two rows, both misses; no member took two damaging ticks at once.

**State left on the slice:** the smoke party wrote 7 `learned` rows of `bot_gather_incoming` at key level 20 into this slice's
database, and its bots (suffix `gv`) and telemetry are on the stack. A run that must start from the seeds needs a new stack on
this branch.

## What this round's party run must show

"Set here" marks a take-back value no branch README gives.

| from | observable | expected | take it back when |
|---|---|---|---|
| gf | deaths right after a revive or an entrance arrival, to a creature still at the revival point (run 1: 1-15 s after, several parties) | none | the dead stand up into a fight, or lie past 45 s after the last death with nobody at the revival point (set here). The fix for a fight far from the entrance, 0a8ec70a568, is not in this round |
| gf | Glacial Tombs 246591 hit but not killed (run 1, +20: 52 of 297, median 5.8 s, 90% 16.3 s) | fewer, sooner | share or median not below run 1 (set here) |
| gf, gp | learned `bot_gather_incoming` rows: one creature's figures, `other_drop` at +24 Spirit 800-950k, Striker and Gatherer about 500k | those | values near 1000k: every gather with a Spirit is refused |
| gp | first gather at +24 | 9-14 creatures, no Spirit of Hunger | a Spirit in it, or a decision of 4 or fewer in most parties (set here) |
| gp | first death in a gather the projection let through at +24 (recordings: 1-3 creatures 4%, 4-7 13%, 8-11 32%, 12+ 3 of 4) | not above those rates; 8 and more is not safe | gathers of 12-13 with a Spirit still end in a death |
| gi | `Group.pull.leftover` overlaps, at most 11 creatures; refusals carry their conditions | more overlaps than run 1; route pull 12 dead about 40 s sooner at +24 (simulated 392 -> 352 s, +20 224 -> 220 s) | members die within 30 s of an overlap more often than in run 1, simulated 2.0 expected deaths to pull 12 (set here) |
| gi | first gather's stand at +24 against the Spirit's patrol (path 24585500) | stand moved clear; Spirit does not join at 56-65 s | the Spirit still walks into the first stand |
| gm | creatures that begin their fight on a member (run 1: 86 of 681, 44 by a rune) | about half or fewer; no rune or item proc on an enemy the caster's spell did not act on | not fewer than run 1 (set here) |
| gm | swings on anyone but the tank (run 1: +20 126 of 5,675, +24 111 of 7,342) | fewer | not fewer (set here) |
| gm | idle members (wait for the tank's first hit), long ways round unpulled packs, target orders after a revive | a few seconds at most | a member stands or walks round long enough to miss a stand, or all target orders lapse (tc of run 1: 23.8 s) |
| gl | pool 1 s after a Rotten Supplies hit; pools ticking on one member (before 2-4 in 83 of 356 ticks) | 1.0 s; 1 | two damaging ticks on one member at once |
| gl | two Gatherers within 0.1 s on the same member (before 51%, logs 12%); ticks a throw (logs 0.38) | about 12%; about 0.4 | near 51% |
| gn | single-target casts on the Spirit while in reach, Arms / Outlaw / Feral | above 70% | orders still guard or Effigy first (set here) |
| gn | Spirit of Hunger's life, stands without a wipe (68-77 s) | 57-65 s | not below 68 s (set here) |
| gn | Effigies beside the party finishing a second cast (0.2-0.3 a stand) | not more | more |
| gn | Feral at two enemies, Shred / Swipe / Primal Wrath (6 / 38 / 17%) | about 33 / 16 / 5% | unchanged |
| gn | casts a minute at 10+ enemies, Arms 39, Feral 48, Outlaw 48, Brewmaster 50 | unchanged | lower |
| gn | finished Earthwhisper Tender casts 1241214, 1297696 (6% guarded, 30% unguarded) | well under 30% | near 30%: take the guard change back |
| gv | `decide` rows of the bounded parties (`.bots dungeon gathermax <tank> 11`, half of the +24 parties, the other half the rule's sizes) | `gather_max` 11, chosen + beside at most 11 except a first candidate | a bounded party's row without it |

gf has no README in the branch: its rows come from the commit messages of c15222a5c2b and 0a8ec70a568 and the run-1 readers.
