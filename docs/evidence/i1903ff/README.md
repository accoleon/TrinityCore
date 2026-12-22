# i1903ff: the fights and walks before The Hoardmonger that the references do not have

Offline work: no party ran on this code. The branch holds c38aad0972a (`slice/i1903ea`, seventh merge round) and `slice/i1903ex`
(f8ea86c6472). "Recorded" is i1903dd run 5 (18 parties at +24); i1903ex's clock and tables are used as they are.

| point | cause | change | seconds saved, projected mean per party |
|---|---|---|---|
| 1 patrol 11000565 | 7 of the 14 joins are on a walk across its path, 6 at route pull 11's eastern creatures, 1 at route pull 12 | the walk waits until the patrol is by | about 6; the 6 joins at the pack are open |
| 2 Striker 245752 | the Berry Bush may be used at most 40 yd off the party's way; from the first gather's stand it is 93 | 120 yd while a pull is drawn | 27 (33 alone, about 6 as a fifth creature), if the use happens |
| 3 pack at Barrel 11000453 | the boss must be awake before its carried pack is gathered, and the offering stands in that pack | the pack is gathered for the last uses | 40-47 of 62, if the gather is allowed and the uses succeed |
| 4 Spirit 11000593 | the merged choice still takes Salmon Pool 11000498 in 23-32 of 2238 states, the common order among them | a spawn guarded by an off-route creature is last | 60, already counted by i1903ex as i1903dt's |
| 5 the way | see below | 1-4 | see below |

## 1. The patrol

The +21 to +25 references never fight it: i1903dc found no run at +16 to +25 that does, they hold route pulls 10-12 at (4130, -5124), 32 yd west of its path.
Where ours woke it (`Group.pull.engaged`, spawn 11000565, and the rows of the 75 s before): on the walk to route pull 11 (ye, yh, yi), on the walk to an
offering after route pull 12 (xe, xf, xg, ye a second time), at the creatures round 11000608 at (4160-4167, -5153..-5158), 22 yd from the path's turn
(xc, xd, ya, yb, yd, yg), and at route pull 12 (xa).

- `BotPatrolRules::WalkDelay` (pure), `BotPatrolOrders::WalkHolds`: before a pull's walk and on the gate's walk the puller compares its way with the patrol's course and
  stands up to 20 s when that lets the patrol pass. Only patrols the keystone route leaves out count. The overlap does not take a pull whose way meets one.
- `PatrolGate`: such a patrol is no longer pulled first on purpose (recorded twice), and its wait ends when the patrol turns away.
- `patrol-pass.txt`, over every second of its 77 s lap: four ways across the path meet it at 36-62% of starts without the rule and 1-38% with it, for a mean wait of 3-5 s.
- **Not built: waiting before the fight at 11000608.** The patrol is within reach of members there for most of its lap. For a 45 s fight a mean wait of 8.5 s takes the
  joins from 96% to 74% of starts, and for 60 s from 100% to 100%. What helps is a stand away from the path. That is open.

## 2. The Berry Bush

All 24 stored runs use bush 11000478, the timed ones at 21-22 s. `BotGateRules::DetourBound` gives a use that calls a creature the longer way while a pull is drawn, and
the distance of 60 yd counts from the puller or the gather's stand. The user brings the Striker to that fight. `carry-fit.txt`: four Gatherers and the
Striker pass the projection in every draw and die in 74 s instead of 68. **With Spirit 11000504 there too they pass in none**, and in the recorded parties that Spirit
walks into this fight after about 45 s. The server does not ask the projection before this use. A member in combat does not start it, so it can also come too late.

## 3. The offerings that need no extra fight, and the carried pack

After route pull 11: Barrels 11000492 and 11000469 and Pool 11000458 are clear, Bush 11000478 calls only its Striker. Two more are needed of 11000453 (route pull 13 and
one Tender), 11000479 (Tender 11000566, Gatherers 11000553 and 11000558), 11000498 (Spirit 11000593) and 11000480 (Yearling 11000537 at 20.8 yd; no
stored run uses it). Order: 478, 492, 469, 458, then 453 and 479 while the carried pack is drawn.

- The references do this: at +24 the pack is hit from 35 s before the boss, 479 is used at 240 s, the urns are filled at 241-253 s, the boss is pulled at 270 s.
  Three of the other four use 453 (+21, +22, +25; +23's has no position). Fishing is not logged, so their sixth offering is not known.
- `BotGateOrders::GathersPack` and `Run.Carry.Opening`: once the way to no spawn left is clear and the carried pack stands at as many as are wanted, or only urns are left, the
  boss counts as ready for its gather, if `BotGatherCapacity::FitsBeside` projects that the party lives through the pack. Members no creature attacks use the
  barrels and urns meanwhile. The puller stands before the boss for at most 20 s; after that the pack is fought there as one fight.
- `den-of-nalorakk.guide.diff` puts 479's three creatures into route pull 13. **Only the +24 reference takes its two Gatherers along**; the line applies from +20 up.
  Without the diff 479's pack is a fight of its own (58 s), which i1903ex's projection does not count.
- `carry-fit.txt`: 453, 479 and route pull 14 together (10 creatures, 227M health) pass in every draw and die in 96 s. The boss is not in that projection.

## 4. Spirit 11000593

`spirit-states.txt`: every set of up to five used offerings, from every used offering and six stands, for reaches of 13 to 26 yd (2238 states each).

| rule | picks the pool | wakes the Spirit on the straight way to another spawn |
|---|---|---|
| merged (i1903dt) | 23-32 | 0 |
| guarded spawns last (`BotGateRules::Unguarded`) | 0 | 18-70 |
| the same, with the guide diff and the gather of point 3 | 0 | 2 (reach up to 18.5 yd), 10-16 (23.5-26 yd) |

So the pool is never picked, but the claim "in every state" does **not** hold for the ways. The states left have 453 and 479 used before 492 or 469 and walk back west past the
Spirit, against the order above. The ways are straight lines; the server walks the navmesh. If the projection refuses the gather, the second row applies. A first
version that weighed every off-route creature on the way made it worse (50-96 picks of the pool) and was taken out.

## 5. From route pull 12 to the boss

| s | recorded | i1903ex | this branch |
|---|---|---|---|
| fighting | 176 | 0-60 + the pack at 453 | 0 when all four points work |
| nobody fights | 198 | 140-162 | 130-160 |
| together | 374 | 206-338, middle 260 | 153-338, middle 210 |

The middle takes 45 s (point 3) and 6 s (point 1) off i1903ex's middle; the Striker and the Spirit are in it already. The +24 reference needs 51 s from route pull 12 dead (219 s) to the boss
(270 s), 13 of them with nobody fighting. The rest, about 160 s at the middle:

- walking after the route: the reference gathers the pool and the barrels while the tank ends its last pull or draws the next. Ours start in a fight only in the
  carried gather; an errand during a route pull stays within 40 yd of detour.
- incense 18 s recorded: the reference burns it at 27-34 s, during the first gather.
- loot, the walk to the pack and holds between pulls, about 40 s recorded. Members left behind: no regroup give-up before the boss without a wipe (i1903ex).

## 6. Pure rules with tests

`BotDungeonPrepRules`: `BesideOf` and `PickBeside` (the choice among the next route pulls), `ComesWith` (the pack that comes), `JoinsPack` (two packs as one).
`NextBeside` and `UpdateLeftover` call them. New tests also for `BotPatrolRules` and the new `BotGateRules`. `FitsBeside`, `GathersPack`'s reading of the map and the boss's
opening state are server code without a test.

## Projection

| s | The Hoardmonger pulled |
|---|---|
| recorded median | 1105 |
| i1903ex | 690 (590-865) |
| this branch | 640 (540-865) |
| goal | 638 |

429 s for route pull 12 dead (i1903ex, not simulated again) and the table above. **The middle only reaches the goal, without margin, and the upper end has not moved**: each point may fail
to happen. The range adds the ends of both parts and is no confidence interval. i1903ex's simulation counts neither the patrol nor deaths.

## What this cannot show

- Whether the bots carry out the opening gather: the drag, the urns beside it, the boss waking within 20 s.
- Whether our party lives through The Hoardmonger with nine or ten carried creatures. The +24 reference does with eight.
- Whether a dealer missing from the first draw costs more than the Striker's fight.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903ff` | builds, boots, runs the tree |
| `tests/run-offline-tests.sh` in the builder | 719825 assertions in 465 cases pass |
| `wow-sql-migration check --tree ... --stack i1903ff` | `verdict: ok`; no new SQL, no generated SQL reported stale |
| `DBErrors.log` against this slice's boot of the merge alone, GUID counters removed | no new line |
| `did not pass Validate` lines of `Server.log` | 53, as on the boot of the merge alone |
| `Missing name` | 0, with `Bot.Dungeon.WalkOnLeftoverSeconds = 4` and `Bot.Dungeon.OverlapPullYards = 80` in the slice's `bots.conf` |
| `tools/tests/bot-state-teardown.py --ref slice/i1903ff` | 0 findings |
| guide diff on top of i1903ey's | `git apply --check` passes; the compiler was only run `--offline` |

## What one combined party run can check

`DB` is its bots-events database, `RUN` its run id, parties from the key start, the guide diff compiled in.

| number | i1903dd run 5 | expected | command |
|---|---|---|---|
| The Hoardmonger pulled; route pull 12 to the boss | 1105; 374 | 540-865; 153-338 | `cd ../i1903ex && python3 after12.py DB RUN` |
| parties that engage 11000565 / 11000593 | 13 / 18 of 18 | at most 9 / at most 1 | `sqlite3 DB "select json_extract(payload,'$.spawn_id'), count(distinct guid) from event where run_id=RUN and feature='pull' and type='engaged' and json_extract(payload,'$.entry')=245855 group by 1"` |
| waits for the patrol | none | a few a party, none over 20 s | `sqlite3 DB "select json_extract(payload,'$.result'), json_extract(payload,'$.walk'), count(*), max(json_extract(payload,'$.waited_ms')) from event where run_id=RUN and type='patrol_pass' group by 1,2"` |
| the bush's use, seconds after the key start | after the route | under 60 s | `sqlite3 DB "select guid, t from event where run_id=RUN and feature='gate' and type='errand' and json_extract(payload,'$.use_entry')=244941"` |
| the opening gather | none | `boss_opening`, `gather`, `boss_ready`, `boss_pulled`; `boss_pull_failed` means the gate was too slow | `sqlite3 DB "select json_extract(payload,'$.result'), count(*) from event where run_id=RUN and feature='pull' and type='carry' group by 1"` |
