# i1903gx: merge round B (Den of Nalorakk, map 2825)

Base `slice/i1903gv` at f023ca7f1b7. One smoke party was staged; no party wave.

## Branches, in merge order

| branch | head | holds |
|---|---|---|
| `slice/i1903gf` | 3664dbefbd9 | the dead wait while a living member fights the pack (0a8ec70a568); evidence of party run 2 |
| `slice/i1903go` | 9304468d962 | the stretch from route pull 12 to The Hoardmonger's pull |
| `slice/i1903gj` | ede1cc339eb | the way to the Sentinel of Winter and the boss at +20; `.bots afterboss` |
| `slice/i1903gr` | 2a1d726234f | the enemy forces lane (and `WithoutWalkedPast` of i1903fx) |
| `slice/i1903gs` | 6c374f0ae7d | the dealers' gap at the first gather; holds i1903gn |

## Conflicts

| merge | file | settled |
|---|---|---|
| gf | `docs/evidence/i1903gf/boot.check` | migration number 14 and the query of learned rows from the base; lines 3 and 4 ask `spike_stack` 0.17, the value of `2026_12_21_15` |
| gj | `BotCommands.cpp` | gj's `HandleBotsAfterBossCommand` added; `HandleBotsDungeonCommand` keeps gv's third argument |
| gr | `BotConfig.cpp`, `BotConfig.h` | `GatherMaxCreatures` and `KeystoneForces` both kept |

go and gs merged without a textual conflict. No two branches change one decision in contradicting ways.

gr merged without a conflict in the data but carries the shorter route (730 forces, from i1903fx). Kept from the base, the
present route (768 forces, 107 spawns): the encounter guide SQL `2026_12_18_02` (route rows of pulls 16, 18 and 20, so
spawns 12195014, 12195047-12195049, 12195091, 12195092 stay on the route), `i1903ea/guides/den-of-nalorakk.guide` and
`i1903ea/compile_dungeon_guide.tank_at.patch.txt`. No guide row was merged by hand. The code of `WithoutWalkedPast` is merged:
a gather does not draw or count a creature off the route.

The root repo's `dungeon_guides/den-of-nalorakk.guide` (sha256 cc240bff) is not the source of this SQL (header 76f9b722, equal to
`i1903ea/guides/den-of-nalorakk.guide`): the root file lacks the Sentinel of Winter block and the walked-past route rows, so
compiling from it would drop rows.

## Changes made in this round

| change | why |
|---|---|
| `Bot.Dungeon.ForcesLeaveOut` (default 0) gates `BotForcesOrders::Leave` | the lane leaves no route pull out; it still adds a pack when the forces are short, and still drops an added pack that is no longer needed |
| `.bots dungeon carry <character> on\|off` (`BotDungeonMgr::SetCarry`, `BotDungeonRoute::WithoutCarry`, unit test) | off: the run's route carries no pull into a boss. The carried pulls are 13 and 14 (into The Hoardmonger); they are fought where they stand. go's other rules (gather order, errands, regroup) stay |
| a comment in `2026_12_21_15` | 0a8ec70a568 changed `2026_12_21_14`, so a database that held 14 and 15 applied 14 alone again and ended with `spike_stack` 0.19, 0.10, 0, 0.11. The changed 15 is applied after it: 27 of 27 rows are 0.17 |

`carry off` is sent once a member of the party is in the instance, before the run's first pull: it reads the route again and
clears the carry's state. Rows: `Group.pull.carry` `result` `off`, `carry` false (the only carry row of such a run); a `carry` field
on `Group.pull.route` and on `boss_ready`, `boss_opening` and `boss_waits`.

Migrations new against the base: `2026_12_21_25` (world). No name is used twice; no number is used twice among the round's files.
The rotation SQL already carries the merged `.dsl` sources (`compile_dsl.py --migration`: 54 rows, unchanged).

Slice `configs/bots.d/bots.conf`: gv's keys with `Bot.Dungeon.KeystoneForces = 1` and `Bot.Dungeon.ForcesLeaveOut = 0`.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903gx` | builds, boots, `running revision ok` |
| boot: `Missing name`, FATAL | 0, 0 |
| `DBErrors.log` against i1903gv's boot (creature guids removed) | no new line; 3 fewer `couldn't load path` lines |
| offline tests, `nice -n 19` | 748135 assertions in 633 cases pass |
| `compile_dsl.py --verify-migrations`, `dslcheck.py`, `--check-engine`, `rotation-dsl-tree`, `dslcheck-pool`, `dslcheck-siblings`, `dslview-kits` | pass (`static.txt`) |
| `compile_dsl.py --check-spells` | 13 `no-owner` findings, as on gv |
| `wow-sql-migration check --stack i1903gx` | ok, 0 pending |
| `bot-state-teardown.py --ref slice/i1903gx` | 0 findings |
| `bot-event-log-schema.py --ref slice/i1903gx` | ok (nothing to compare against the merge base with `bots`) |
| `i1903gf/boot.check`, `i1903gp/boot.check`, `i1903ea/seventeenth-round.check` | 4 of 4, 6 of 6, 15 of 15 |
| `i1903gl/boot.check` | 8 of 9: line 6 asks 52 failed `Validate` lines, 47 are logged, as on gv |
| `i1903gr/i1903gr.check` | 4 of 6: lines 2 and 3 ask the shorter route (101 rows, none of the six spawns); the present route has 107 and 6 |
| `i1903dt/boot.check`, `i1918b/boot.check` (earlier rounds, listed by gs) | 5 of 6 (line 3 asks `other_spike` 1337000, the base has 1268000), 5 of 5 |

go, gj, gs and gv have no `.check` file.

## Smoke check (`smoke-key20.stage --suffix gx`, `.bots dungeon carry Viadokgx off`, `smoke.py` -> `smoke.txt`)

| asked | seen (seconds from the keystone's route load) |
|---|---|
| draws and kills the first gather | 17 of 17 chosen at 28 s; kills from 85 s, 16 of the 17 dead by 133 s, the fight's row at 135 s reads `reset`, 2 alive (one death at 90 s, a second at 117 s); the 17th, Curious Yearling 11000506, dies at 209 s |
| a forces row | `Group.forces.reading` at 0.1 s: have 0, need 729, planned 768, short 0, surplus 39, `left_out` 0 |
| `carry off` in the next carry row | 0.0 s: `result` `off`, `carry` false; the route row has `carry` false |

The second gather (17 creatures, +20) wiped the party at 273 s. The stack was taken down at about 320 s of the key. The party's
learned `bot_gather_incoming` rows and characters are on the slice's database: a run that must start from the seeds needs a new
stack on this branch.

## What this round's party run must show

"Set here" marks a take-back value no branch README gives. Half of the +24 parties run `.bots dungeon carry <tank> off`.

| from | observable | expected | take it back when |
|---|---|---|---|
| go | `Group.gate.use` of 11000478 | in the first minute or so | not used by 120 s (set here) |
| go | `Group.gate.pick` | 11000469, 11000492, 11000458, 11000498 before any urn; 11000453 not before `Group.pull.carry` `gather` (carry on) | an urn before a gather, or 453 before the carry's gather, in most parties (set here) |
| go | after that row | errands for all urns left, no `boss_pull_failed`, the boss pulled with the pack alive | `boss_pull_failed` in a party |
| go | regroup holds | none over 20 s with `gave_up`; `Group.follow.unstick` why `regroup` instead | one over 20 s with `gave_up` |
| go | +24, carry on against off: seconds from pull 12's last death to The Hoardmonger's pull, deaths in the boss fight | on: shorter (run 1 mean 495 s; replayed median saving 65-279 s) | on: parties die sooner at the boss than run 1's (turn the carry off first), or no time saved against off (set here) |
| gj | Harsh Winds 1252825 deaths | 0 (15 in party run 1) | any death under a `regroup` or `run_back` order (set here) |
| gj | Winter's Shroud hits per first Sentinel pull | 0-5 (run 1: 3-33) | 11 or more while the three dealers live (set here) |
| gj | walking parties at the Sentinel within 900 s of The Hoardmonger's death, first pull | reach it (wave 2: 2 of 4) and kill it (4 of 4 placed; 0 of 2 walked) | none reaches it, or melee dealers die on the walk to a core (set here) |
| gj | Raging Squall tornado hits a minute at the Sentinel | under run 1's 4.9; not shown to work | above 4.9 (set here) |
| gj | waits at a hazard area's edge, refused walks past wandering creatures | members reach the shelter in time | a member stands at an edge or a refused walk for 30 s with no hazard due (set here) |
| gr | `Group.forces.reading` | `left_out` 0 in every row; `planned` at or above 729 while nothing is missed | any `left_out` above 0 |
| gr | `Group.forces.plan` | only with `short` above 0; the fetched pack is killed; nothing is fetchable for pulls 23-28 | a fetch with `short` 0, or a wipe on a fetched pack (set here) |
| gr | forces at Nalorakk's death | 729 or more | a key short of forces with a pack it could have fetched (set here) |
| gs | Rotten Ground escapes under 0.15 s (`i1903gs/esc3.py`) | under 10% (was 42-59%) | 40% or more (set here) |
| gs | Rotten Ground ticks a minute of a dealer | below run 50's 1.5-3.6 | above 3.6 (set here) |
| gs | dealer gaps in the clean window (`outreach.py`), `Combat.target.reach` rows | 4-6 s a minute (was 7-10); rows for all three dealers | 7 s or more, or no rows (set here) |
| gs | Outlaw consecutive swings 0.02-0.19 s apart (`swing2.py`) | .2 and more | at .01, as run 50 (set here) |
| gs | Soothe by the Feral at three and more enemies | 0 while the Rogue lives | the enrage stays up because nobody removes it (set here) |
| gs | tank deaths in the first 20 s of a stand (`tdeath.py`) | at most one party in six | more: look first at the tank's escapes with the release margin |
