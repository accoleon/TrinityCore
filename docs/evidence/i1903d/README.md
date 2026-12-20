# i1903d: Den of Nalorakk Mythic Keystone pull route from raider.io 26582959 (item 1903)

## Round 2 (rebased onto bots da2c14a9b78; check run_id 6, suffixes e/f, instances 3 and 4)

Changes: the route rows moved into the generated encounter guides file
(`sql/updates/characters/master/2026_12_18_02_characters_bot_encounter_guides_generated.sql`, edited in place; the
`--encounters` compile emits `bot_dungeon_route_pull`, a table that holds only guide rows; the guide-steps file
2026_11_28_04 cannot hold it: `wow-sql-migration check` blocks its re-apply, which reverts 2026_11_29_01's
`bot_dungeon_gate` and 2026_12_17_01's `bot_dungeon_pull_chain`). The round 1 file 2026_12_19_01 is gone.
Proposals on root main: `compile_dungeon_guide.route.diff`, `test_dungeon_guide.route.diff` (route parse, refusals,
rows, the guide-steps compile emits none, the Den file's 27 pulls / 114 spawns; 105 pass, `pytest-dungeon-guide.txt`),
`den-of-nalorakk.guide.route.diff` (the whole proposed file: `den-of-nalorakk.route.guide`).

1. Gate use target (`BotDungeonMgr::GateEval`, `BotDungeonRoute::ApproachCost`/`PickApproach`): a new use is the one
   whose straight walk from the puller reaches the aggro radius (`AggroRadius` + 5 yd) of the fewest idle hostiles (an
   off-route one counts 2, a route one 1), the nearest among equals; `Group.gate.pick` row (`gate-picks.txt`). Catch2
   6 cases / 34 assertions (`catch2-route.txt`), the suite 280 cases (`catch2-all.txt`).
2. Neighbours joining a route pull: (b), our linking is wider than retail's. Every "no committed pack" joiner of round 1's
   pulls 6, 13, 17, 19 is in a `creature_formations` group (groupAI 3) with a route spawn or within 12 yd of one
   (`Creature::CallAssistance`, CreatureFamilyAssistanceRadius 10 plus reaches): four drafted formations of item 1274's
   stretch spawns (2026_11_29_04, wowhead-sighting clusters: leaders 12195003, 12195008, 12195031, 12195041) mix route
   and off-route spawns, and no reference unit pairs to any joiner (the reference did not fight them). The route now
   carries them (`route_lines.py`: formation members and hostile spawns within 12 yd, transitively; `formations-2825.tsv`)
   and leaves out round 1's route pull 12 (37 forces) to stay near 106% (773 forces, 27 pulls, 114 spawns).
3. Result (`check.txt`, `offroute-e.txt`, `offroute-f.txt`):

| | party e (instance 3) | party f (instance 4) | reference |
|---|---|---|---|
| The Hoardmonger pull (s after the timer start) | 670.4 | 686.3 | 270.0 |
| Sentinel of Winter pull | 1397.7 | 1307.4 | 918.8 |
| Nalorakk pull | 1852.3 | 1640.6 | 1422.9 |
| end (full clear) | 1950.6 (over 1920 by 30.6) | 1788.2 (timed) | 1638.1 |
| Enemy Forces at Hoardmonger / Sentinel / Nalorakk pull | 340 / 844 / 970 (133.1%) | 326 / 830 / 956 (131.1%) | 181 / 543 / 703 (96.4%) |
| kills | 153 | 154 | 132 |
| route spawns killed | 111 of 114 (left 11000644, 11000642; Loa Speaker Nanea 12190001 ends Gravely Wounded, not killed, so no kill row) | 111 of 114 (same) | |
| off-route kills (forces) | 32 (235) | 32 (221) | |
| pulls by picker | route 27, engaged 14, walk_clear 2 | route 23, engaged 15, walk_clear 2 | |

Round 1 -> round 2: Hoardmonger pull 763/775 -> 670/686 s, Sentinel 1769/1691 -> 1398/1307 s, end 2212/2167 ->
1951/1788 s; forces 145.4/130.5% -> 133.1/131.1%; the formation joiners of pulls 17 and 19 (round 1: 27/31 "no
committed pack" kills) are gone. Pass criteria: forces 100-110% - fail (133.1%, 131.1%); timed - fail (party e 30.6 s
over; party f timed).

Off-route attribution (both parties alike):
- Before The Hoardmonger, 136 / 122 forces: Spirits of Hunger 11000518 and 11000565 (25 each) die in the route pull 10
  fight at 256-292 s: route pull 10 is gathered as chain 21 (`bot_dungeon_pull_chain`, item 1777's 19-spawn chain from
  LGJvDXd9Y24gfBR7#4), and the tank's gather walk across (4120-4255, -5065..-5160) wakes them (17-21 yd off the chain's
  route spawns). Gate-driven `engaged` pulls: Spirit of Hunger 11000593 beside Salmon Pool 11000498 (cost 2), Gatherers
  11000553/558 and Tender 11000566 beside Barrel 11000479 (cost 6), Striker 11000540, Matriarchs 11000519/532 and
  Yearlings on the walk to Barrel 11000480 (264 yd, cost 8-10) and to Salmon Pool 11000492 (cost 16). Of the 8 gathering
  uses only 11000478, 11000458, 11000453 are clear of off-route packs; 11000469/11000492 (west Salmon Pools) stand beside
  round 1's route pull 12, which round 2 dropped - the reference killed that pack and used those pools. The first use
  (Berry Bush 11000478) is given up `stalled` at 169/200 s: the gate opens at the timer start and its 120 s stall clock
  runs while the route pulls hold the puller.
- After The Hoardmonger, 99 forces each: Terra Rumblers 12195039/053-055 and Striker 12195040 (14-48 yd from route
  pulls 18-19), Frostfangs 12195062-064, Glacial Revenants 12195067-070/075, Terra Rumblers 12195066/074 (14-47 yd from
  route pulls 20-22) join the route fights or the walks between them: the walk past an off-route spawn does not keep out
  of its aggro radius (`RouteWalksPast` only keeps it out of the picks).

Wipe and regroup stalls: party e, Heart of Rage: route pull 26 (Grizzled Warbringers, 1580-1636 s) was given up and
Loa Speaker Nanea 12190001 engaged at once (`engaged` pull, no rest between); 3 dead at 1650 s (`Group.wipe.detected`,
`encounter` false), regroup from 535 yd until 1729 s (79 s). Less those 79 s party e ends about 1871 s. Party f: no wipe. Not
fixed (the Nanea trial is new on bots; the cause needs its fight log).

## Round 1

Base: bots c392d82170c (item 1901's walk-in landed). Check staging: `docs/evidence/i1902a/den-key2.stage --suffix c` and
`--suffix d` (two parties at once, fresh instances 3 and 4, telemetry run_id 3). Run_id 2 (suffixes a/b) was stopped
after its first pulls: the route picker never opened (the bound-kill test read `run.Walk.GuideOrder`, the done-boss
cursor, instead of the step the run acts on); fixed in 325d116a24c before run_id 3.

## Route derivation (offline)

1. `wcl_positions.py`: every enemy unit of Warcraft Logs Rq8vjW6TXLaMwYPA#1 with its first damage taken and the unit's
   own position at that event (`includeResources`, `resourceActor` 2) and its death (`ref-units.jsonl`, 172 units).
   Warcraft Logs x/y are game coordinates swapped and negated: game_x = wcl_y/100, game_y = -wcl_x/100 (median 3.9 yd to
   the nearest spawn of the same entry; every other mapping is thousands of yards off).
2. `ref_route.py`: each reference unit is paired to the nearest unpaired spawn of its entry within 60 yd (`spawns-2825.tsv`,
   spawn difficulties 8/23), globally nearest first (`ref-route.json`). 94 units pair; 78 do not: 36 Glacial Tombs, 9
   Volatile Totems, 6 Magma Totems, 8 Fractured Shivercores, 5 Starvation Effigies (summons), and 11 forces-bearing units
   in Heart of Rage and two dragged Gatherers.
3. `route_lines.py`: route pulls follow the first hits (a spawn joins the current pull within 45 yd and 30 s), each bound
   to the boss whose reference pull follows it (270.0 / 918.8 / 1422.9 s). Heart of Rage: our spawns there are not retail's
   (retail's packs at 4854,-4866 and 4813,-4870 hold Beasttamers, Saberfangs and Totemcallers we spawn at 4695,-4885 and
   4618,-4894; we hold one Beasttamer and one Saberfang against retail's 3 and 3), so every forces-bearing spawn of the
   wing is on the route in walking order (retail killed 174 forces there; ours hold 171). Result `route-lines.txt`:
   28 route pulls, 101 spawns, 744 forces = 102.1% (206 before The Hoardmonger, 367 before Sentinel of Winter, 171 before
   Nalorakk); with the two Berry Bush Keen-Eyed Strikers the gate summons, about 104%.
4. Enemy Forces weights: the DB2 criteria tree of scenario 3371 step 16867 (`Enemy Forces`, CriteriaTree 224224, Amount
   729) gives every entry the same weight as raider.io's `enemy_forces_value` (18 entries checked; 245752, the Berry Bush
   Keen-Eyed Striker, is 7 like 241816). No fidelity fix needed.
5. The existing `pull` chains (item 1777) come from Warcraft Logs LGJvDXd9Y24gfBR7#4, not this run; on a route run the
   chain gather keeps only route spawns.

## Data and code

- Guide line (proposed, root repo): `route DIFFICULTY PULL spawn S[,S...] | label`, DIFFICULTY `keystone` (8), `mythic`,
  `heroic`, `normal` or a DifficultyID; pull numbers rise in file order; the pull is bound to the next `kill` line.
  `den-of-nalorakk.guide.route.diff` (the 28 lines plus a header comment), `compile_dungeon_guide.route.diff` (the
  compiler: `RoutePull`, the parse and checks, `bot_dungeon_route_pull` create/delete/insert). The slice migration
  `sql/updates/characters/master/2026_12_19_01_characters_bot_dungeon_route_den_of_nalorakk.sql` is that compiler's
  output for the proposed guide alone (`--dir` holding only den-of-nalorakk.guide, the slice world DB).
- `BotDungeonRoute.{h,cpp}` (no game types): `Build` (rows -> ordered pulls per map and difficulty), `RunDifficulty`
  (8 while the map's challenge mode exists), `WalksPast` (a spawn off the route, no encounter boss, not fighting the
  party), `Pending` (pulls whose bound kill is reached and that hold a living spawn). Catch2 `tests/game/BotDungeonRoute.cpp`:
  4 cases, 26 assertions (`catch2-route.txt`); the full suite 267 cases pass (`catch2-all.txt`).
- `BotDungeonMgrRoute.cpp`: `LoadRoutes` (with the pull chains), `RunRoute` (per run, re-resolved when the run difficulty
  changes; `Group.pull.route` row), `RouteWalksPast` (`Group.pull.route_skip`, once per creature), `PickRoutePull`
  (the first pending route pull with a living creature within 200 yd, `PickNextPack` limited to its spawns;
  `Group.pull.route_pull`). `PullerGuideWalk` asks it before the walk clear; `PickNextPack` (heads, pack pool, the
  path's first group), the boss-room pick and `ChainBegin` leave off-route spawns out. No map, spawn or entry in C++.

## Check run (run_id 3) - see `check.txt`, `offroute-3.txt`, `offroute-4.txt`

| | party c (instance 3) | party d (instance 4) | reference |
|---|---|---|---|
| The Hoardmonger pull (s after the timer start) | 763.1 | 774.6 | 270.0 |
| Sentinel of Winter pull | 1768.6 | 1690.5 | 918.8 |
| Nalorakk pull | 2082.6 | 2041.5 | 1422.9 |
| end (full clear) | 2211.6 (over 1920) | 2167.3 (over 1920) | 1638.1 |
| Enemy Forces at Hoardmonger / Sentinel / Nalorakk pull | 402 / 881 / 1060 (145.4%) | 336 / 757 / 951 (130.5%) | 181 / 543 / 703 (96.4%) |
| kills (spawned + summoned) | 162 | 152 | 132 |
| route spawns killed | 99 of 101 (left 11000644, 11000642) | 98 of 101 (left 12195087, 11000644, 11000642) | |
| off-route kills (forces) | 50 (319; 2 bosses among them) | 45 (260) | |
| pulls by picker | route 27+, engaged 20, walk_clear 1 | route 25+, engaged 9, walk_clear 3 | |

The route is followed (route picks in route order 1, 2, 3, 4, 5, 7/9, 10, 14, 17, 19-23, 24-28; pulls 11-13 and 15-16
join pulls 10 and 14 through the chained pulls 21 and 11), but the forces overshoot by the off-route creatures that
join a fight on their own:

- 410-664 s, the Hoardmonger's offering gate (`GateAct`, out of scope) walks the party to the Salmon Pools and
  Barrels of Apples (4219,-5088 / 4248,-5170 / 4309,-5179 / 4348,-5170 / 4124,-5115); the packs beside them aggro and
  are fought as `engaged` pulls: Spirit of Hunger 11000593 beside Salmon Pool 11000498, Keen-Eyed Strikers 11000579/580,
  Gatherer 11000553 and Tender 11000566 beside Barrel 11000479, Spirit of Hunger 11000541, Matriarchs 11000519/532
  (party c: 20 engaged pulls). The Hoardmonger is pulled 493-505 s after the reference (i1902a: 812/851 s).
- `no committed pack` (27/31 kills): creatures beside a route pack join its fight by themselves, e.g. Curious Yearlings
  and Tenders 12195000-12195011 with route pull 17 (866-909 s), Frostfang/Rumbler/Revenant 12195031-12195055 with route
  pulls 19-21. Retail's reference hit 18 Yearlings; our neighbours of a route pack come along.
- Party c wiped on route pull 22 (Avatar of Determination, The Winter Squall and 9 more in one pull, 1275 s; 3 dead,
  regrouped from 526 yd); 1179-1535 s nothing was pulled. Party d stood 1457-1690 s regrouping members 300+ yd away
  (`lead.regroup strung_out`, `crossing` 3) and re-walked the Sentinel path from its first waypoint.

Pass criteria: forces 100-110% at the last boss - fail (145.4%, 130.5%); timer - fail (both over 1920 s).

## Glacial Tomb, Volatile Totem, Magma Totem (reported, not fixed)

- Glacial Tomb 246591: Avatar of Determination 241869 casts Glacial Tomb 1241463 (SmartAI); the aura 1241464 on each
  player summons the tomb (1241468, `npc_den_of_nalorakk_glacial_tomb`). Our runs do encase players (i1902a: 41
  damage-taken rows of 1241464, 121 damage-done rows on 246591) and the party breaks the tombs, but a tomb despawns at
  death, and `CreditKillBook` books only a creature whose corpse it sees, so no `Group.pull.kill` row is written.
- Magma Totem 248666: Ruthless Totemcaller 245143 casts Magma Totem 1246820 (SmartAI); retail 10 summons by two
  Totemcallers. Ours casts it rarely (i1902a: 2 timeline entries, 3 damage rows on the totem) and a dead totem despawns
  unbooked, as the tombs.
- Volatile Totem 272074: Loa Speaker Nanea 244889 casts Volatile Totem 1309924 (retail 9 summons, three volleys of 3 in her
  fight); `npc_den_of_nalorakk_loa_speaker_nanea` holds no combat ability, so none spawn.
- Source: `wcl_summons.py` (Warcraft Logs Summons events of the reference fight).

## Next

- Forces: the route alone is 773 + the Berry Bush Strikers 14 = 108%, so the 100-110% band leaves about 15 forces for
  off-route kills; both parties killed 221-235. The three sources, by size:
  1. Walks past off-route spawns enter their aggro radius (99 forces after The Hoardmonger, the Spirits of Hunger
     11000518/11000565 before it): the route walk needs to keep out of a walked-past spawn's `AggroRadius` (the walk
     planner and the chain gather walk), or the route must carry them (then drop other packs).
  2. Gate uses beside off-route packs: restore round 1's route pull 12 (west Salmon Pools 11000469/11000492 stand
     beside it; the reference killed it) and count a route spawn 0 in `ApproachCost` (a use beside a route pack is then
     free, as retail players take it); drop instead a pack no use and no walk needs. The gate's stall clock must not run
     while route pulls hold the puller (Berry Bush 11000478 given up at 169/200 s).
  3. Chain 21 (item 1777, 19 spawns from LGJvDXd9Y24gfBR7#4) drives route pull 10's gather across the whole west area.
- Timer: party f timed (1788.2 s); party e lost 79 s to a wipe on Loa Speaker Nanea engaged right after route pull 26.
- Read first: `check.txt`, `offroute-e.txt`, `offroute-f.txt`, `gate-picks.txt`, `route-lines.txt`, `formations-2825.tsv`;
  raw window in `RAW-WINDOWS.md`.
