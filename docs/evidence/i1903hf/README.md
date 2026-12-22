# i1903hf: slice/i1903hb and slice/i1903gt merged onto merge round B with gh (item 1903)

Base `4f97f733ee9` (on `slice/i1903he`). Map 2825. A new slice database from the template; `bot_gather_incoming` holds only the seed rows (`source` `wcl:...`).
Run on build `1c328363832` (the later commits are evidence only).

## The merge

| merge | file | settled |
|---|---|---|
| hb | `BotPullApproachOrders.cpp` | the pull chain is lane `BotPullChainOrders`: `PartyWait` sits behind hb's `MembersClose` gate, `StandAt` is the lane's |
| hb | rotation SQL | regenerated (`compile_dsl.py --migration`) |
| hb | `3f64d0e96a9` | `tag-step-height.diff.txt` applied to `BotPullChainOrders::TagStep` (no `ChainTagStep` exists in this tree) |
| gt | `BotAI.h`, `BotAIEncounter.cpp` | `LastingGround` (gh) and `MoveIntoSoak`'s start distance (gt) both |
| gt | `BotDungeonMgrGuideWalk.cpp` | gt's loop (below) with the lane name `BotPullerOrders::RunRoute` |
| gt | `BotAIAssist.cpp`, `BotAssistRules.h`, its test | the base's (the same change as gt's first commit) |
| gt | `535379fa169` | `DescendLedges` and its call left out, the `[land:off_mesh]` lines restored |

`1c328363832` is written in the merge: `LastingGround` leaves out the area of a whole-party circle, as the hazard escape does (gt). No run row shows it acting.
Slice `configs/bots.d/bots.conf` got `Bot.Dungeon.{WalkOnLeftoverSeconds, OverlapPullYards, GatherMaxCreatures, KeystoneForces, ForcesLeaveOut}`, which the base reads.

## Where two branches change one decision

| decision | one side | the other | merged rule |
|---|---|---|---|
| guide walk after a fight | base: at most 3 waypoints ahead | gt: the farthest waypoint already passed | gt's |
| who moves a soaker | gh: a live soak claim refuses every chase but the kick; the walk goes round lasting ground in legs | gt: in a whole-party circle or under a strike the soaker runs the hazard escape inside `ExecuteSoakOrder`; the walk waits for a strike or a wanderer | all of it: the escape is called by the soak executor itself, so the claim does not refuse it; the wanderer test reads the straight line, not gh's leg round ground (not changed) |
| area of a whole-party circle | gh: a walk goes round lasting ground | gt: the circle's own area is no hazard | neither a hazard nor ground to go round (`1c328363832`) |
| hazard escape | gh: an effect being left stays its cause until radius + release margin | gt: in a whole-party circle its edge is the arena | both; no run row shows them together |
| a soak that keeps a member out of the whole-party circle | gh: cancelled (`KeptOut`) | gt: the whole-party circle is planned ahead of its cast | `KeptOut` reads the planned circle too |
| when a wipe's hold ends | gw: once no living member fights and no creature of the pack still resets | gt: a member whose fight changes no health for 15 s does not fight | both; the reset wait is unchanged |
| melee chase and wanderers | gh: legs round ground areas | gt: waits where every spot lies past a wanderer or a pending impact | as settled in the base |
| puller's walk back | hb: no stop for a loose creature | gt: `WalkGuard` (boon errand only) | no contact |

## Checks

| check | result |
|---|---|
| offline tests (`checks.txt`) | 748423 assertions in 670 cases pass, the +24 reference test included |
| `./dev-loop.sh --stack i1903hf` | builds, `running revision ok` 1c328363832 |
| boot | `Missing name` 0, FATAL 0 (5 `Missing name` on the first boot, before the conf keys) |
| `DBErrors.log` against `i1903he` (runs the base) | 4659 lines against 4671; no line of ours is missing there but `couldn't load path` rows; theirs has 2 deadlocks and 2 `character_battleground_data` rows more |
| `compile_dsl.py --verify-migrations`, `dslcheck.py`, `--check-engine`, the four tree tests | pass; 13 `no-owner` findings as before |
| `wow-sql-migration check`, `bot-state-teardown.py`, `bot-event-log-schema.py` | ok, 0 pending; 0 findings; ok |

## Gathers: four +24 parties, `gathermax 11` (`den-key24.stage --suffix ga..gd`, `gathers.py` -> `gathers.txt`)

Seconds from the key's start for turn back and stand; losses in percent of maximum health. h5 is hb's wave with the same 9 creatures, n1 is i1903gy's.

| | ga | gb | gc | gd | median | h5 median | n1 median |
|---|---|---|---|---|---|---|---|
| creatures chosen / met by stand+30 s | 9 / 13 | 9 / 15 | 9 / 14 | 9 / 14 | 9 | 9 | 9 |
| turn back / stand, s | 30.3 / 35.0 | 30.4 / 37.7 | 33.3 / 40.9 | 30.4 / 34.1 | 30.4 / 36.4 | 30.9 / 35.4 | 30.3 / 34.1 |
| draw, s | 14.7 | 15.0 | 16.8 | 14.8 | 14.9 | 14.3 | 14.7 |
| lost in the draw | 39 | 53 | 72 | 27 | 46 | 31 | 32 |
| lost in the 5 s after the turn back | 33 | 94 | 93 | 40 | **66** | 21 | 3 |
| swings in those 5 s (from behind) | 3 (0) | 9 (6) | 9 (9) | 5 (0) | | h5 1,0,1,10 | n1 0,1,1,0 |
| first member at the stand ahead of the puller, s | 0 | 0.1 | 10.6 | 0 | 0 | 0 | 2.2 |
| deaths to stand+30 s | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

- **The loss after the turn back** is swings, with Stagger ticks the rest. In gb and gc they come from behind: the pack reaches the tank on the walk back (5 and 6 creatures within reach after 5 s),
  the tank walking 26-30 yd in those 5 s (ga, gd 38-43). They used Roll and Tiger's Lust 3-5 s before the turn back, ga and gd 1-3 s before it, and ga, gd and most n1 walks go at 9-11 yd/s.
  The tank of gb and gc walks 4-7 yd/s; what slows it was not looked for. In ga and gd the swings are from the front, at the end of the walk. Not caused by the merge as far as read: no branch changes the tank's movement abilities.
- **gc's Feral 10.6 s ahead** had fetched a boon (`boon.use` beside the stand) and then took an escort order on an Earthwhisper Tender.
- **Tagger:** 0 tags in all four plans (9 creatures), so no `tag`, `tagged` or `tag_skip` row: `3f64d0e96a9` has not run in the server.
- **Left behind:** one `defer` row (ga, Thornclaw Gatherer 11000513); no `skip`.
- No Acid Rain hit of a totem in any draw.

## Sentinel of Winter: four +20 parties put at the boss (`sentinel.py` -> `sentinel.txt`)

Valid pulls: se, sg, sh, si. **sa** and **sf** are left out as staging faults: sa's `atboss` ran before its keystone was running (74.7M boss health, not 121.8M); sf's placement was undone for four members
by a brazier teleport under way (navlink 975 `hop` 2 s before `atboss`). sb, sc and sd had no keystone in at `atboss` either and are not in the tables.

| | se | sg | sh | si | gt walking, 7 + 4 pulls | gj put at the boss |
|---|---|---|---|---|---|---|
| result, s | wipe 285 | wipe 160 | wipe 199 | **kill 265** | wave 1: 3 of 7 first pulls; wave 2: 0 of 4 | 4 kills of 4 (203-261) |
| boss damage, of 121.8M | 119.1 | 61.9 | 121.8 | 121.8 | | |
| deaths | 6 | 5 | 1 then wipe | 0 | | |
| Raging Squall impact 1235635 | 0 | 0 | 1 | 0 | 16 in 7 pulls, 8 in 4 | |
| touch 1235641 | 6 | 4 | 6 | 12 | 4-13 a pull | |
| Frozen Tempest outside 1297749 | 4 | 0 | 18 | 0 | 0-27 a pull; arena only: 1 in 30 storms, 3 in 17 | |
| Glacial Torment dot 1235549 | 64 | 38 | 50 | 55 | 40-86 | |
| Winter's Shroud 1235829 | 44 | 27 | 10 | 15 | | run 1: 3-33 |

gt's reader calls 1235549 `shroud`; it is Glacial Torment's dot.

- **Deaths by cause:** se: Frozen Tempest outside (Arms, Outlaw at +247 s), Glacial Torment (Resto), Fractured Shivercore's Winter's Shroud and swings (the rest). sg: Squall touch on the healer (+123 s), then Glacial Torment 400k+ ticks on the three dealers within 2 s, Squall touch on the tank. sh: the healer by the Squall touch after a storm spent outside (+188 s).
- **The storm spent outside (sh, +180-188 s):** Arms, Outlaw and Resto held soak orders, stood still 16, 16 and 12 yd from the Sentinel (radius 10) through the channel and took 6 ticks each. No row names the wait. The one rule that holds a soaker still with time left is gt's `WalkMeetsWanderer` test in `ExecuteSoakOrder`: for a channel `LandMs` is its end, so the test "the time left still covers the walk" passes while the storm already ticks. The Raging Squall wanders there. This is gt's rule as it is on its own branch; not changed here.
- **Time without damage** (gaps over 3 s, of the seconds alive): Outlaw 13-37 s, Feral 4-15, Resto 0-22, Arms 0-13, tank 0. Melee chase `wander_wait` rows: 31-71 a pull over the three melee. `encounter.wanderer` rows 12-35 a pull, of them `wait` 0-6 (the tank).
- One kill in four against gj's four in four. Four parties do not give a rate, and no row ties the difference to the merge.

## Not exercised

The tagger patch, `1c328363832`, the guide walk after a fight and the walking way to the Sentinel (the parties were placed). A whole-key party run shows them.

## Seen beside the task

A brazier teleport under way undoes `atboss` (also gj's party xh).

## What round B's party run must show

The list of [i1903ha](../i1903ha/README.md) (last table, unchanged), and:

| from | observable | expected | take it back when |
|---|---|---|---|
| gh | Hoardmonger bellows: a member's own two-minute defensive or a raid cooldown at each | bellows 1, 4, 7 own defensives, the others raid cooldowns | a bellow with neither in most parties |
| gh | Bonespike damage of the melee walk (`ground_walk` rows) | near 5k a second before the hit, not 20k | as before gh |
| gh | Rotten Mushroom soak by the tank | the tank stays in its circle (`Movement.owner.refused` for the chase) | an untouched mushroom's Putrid Burst |
| hb | first gathers with a tagger: `tag_skip`, `pull.chain` `tagged` | no `tag_skip`; the tagger's creatures fight by the stand | a tagger standing to its 15 s limit |
| hb | `regroup` in first gathers of 16 | median 12 s or less, every creature of the plan fighting | longer than the recorded 17.9 s |
| hb | damage dealers within 12 yd of the stand 2 s or more before the puller | none, but a boon errand | members swung at there |
| hb | tank's loss in the 5 s after the turn back | under 21% median (h5) | as here (66%): look at the movement abilities left for the walk back |
| gt | storms spent outside the eye (1297749 by member and storm) | 0 | any member with 3 ticks or more: the channel wait above |
| gt | Raging Squall impact 1235635 | 0-1 a pull | 2 a pull or more |
| gt | `recovery` `quiet_fight` rows | the run back starts although a creature holds a member it cannot reach | a member left in a real fight |
| gt | way to the Sentinel: parties that pull it within 1200 s | above gt's 3 of 8 | none |
