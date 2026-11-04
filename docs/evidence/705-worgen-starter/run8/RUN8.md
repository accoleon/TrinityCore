# Item 705 run 8 - 14222 Last Stand: Northgate Rebels + a mage deathless

Slice `slice-i705` reset onto bots b18f494070. Builds in order: b18f494070 (counterfactual, 5 rebels),
b18f494070 + migration `2026_11_04_02_world_worgen_14222_northgate_rebels.sql` (12 rebels),
c325fb590b (+ kill-step objectives handed to the target layer from the step's first tick).

Staging (`run8/stage.sh`): `.bots create <n> 22 8`, `.bots mode <n> staged`, `.bots quest <n> reward` for the
guide's turn-ins before step_order 43 plus 14221, `.bots quest <n> add 14222`, `.bots teleport <n> -1619.6 1498.1 32.9 654`
(Crowley 35566), `.bots guide stage <n> 44` (index 115, the kill step 10758). The first 2-3 rewards (14078/14091/14094)
answer "not online" while the new bot logs in; 14222's own prerequisite 14221 and the rest are rewarded (status 6).
Bots reach step 115 at level 7 (the chain's reward XP), not 6.

## Data
7 rebels added at the Wowhead positions, z 29.33, every other column from the existing 41015 rows; each point has a
navmesh corridor to the 14222 guide point (`dev-tools/nav-links/bin/nav-links --routes run8/rebels-navmesh.jsonl
--report --tolerance 3`: 14/14 FOLLOWABLE NORMAL). Rebel deaths read from `characters.respawn` (`rebels-alive.check`).

## Results (`run8/run8-metrics.txt`, span = first to eighth credit)
| bot | build | rebels | deaths at step 115 | span s | s/kill | turn-in |
|---|---|---|---|---|---|---|
| Wmcfa | b18f494070 | 5 | 1 | 56.8 | 8.1 | 21:43:45 |
| Wmcfb | b18f494070 | 5 | 0 | 25.4 | 3.6 | 21:53:10 |
| Wmacca | b18f494070 + migration | 12 | 2 | 55.1 | 7.9 | 21:58:47 |
| Wmaccb | b18f494070 + migration | 12 | 0 | 38.2 | 5.5 | yes (step 130 reached) |
| Wmfixa | c325fb590b | 12 | 0 | 23.9 | 3.4 | 22:08:41 |
| Wmfixb | c325fb590b | 12 | 0 | 26.6 | 3.8 | 22:11:47 |
| Wmfixc | c325fb590b | 11 (377437 respawning) | 0 | 27.4 | 3.9 | 22:14:34 |

## Cause of the deaths (telemetry `Combat/target/decision`)
The deaths follow one thing, not the rebel count: whether the target layer has 35627 as an objective when the step opens.
- With it (`objectives` 24-38, `objective:1`): the mage stays beside Crowley at (-1611..-1619, 1498..1502) and Fire
  Blast/Frostbolts stalkers at 18-29 yd as they come off the rebels; 0 deaths (Wmcfb, Wmaccb, Wmfix*).
- Without it (`objectives:0`, `objective:false` on every decision): Wmacca's step opened into the routed trip to the
  Zygor point (-1563.2,1553.5) (Travel trip_open 21:57:25, 73 yd). `UpdateTravelPlan` returns before `DoKill`, so
  `HandObjectivesToLayer` never ran. The layer answered only what caught it: first decision at (-1570,1546), 6.3 yd,
  2 attackers, 26 in the way. Death 1 at (-1569.5,1546.9); death 2 at 4 attackers, bot_hp 53 -> 0. Wmcfa (5 rebels)
  is the same, dying at (-1589.3,1525.1) with 4 attackers.
- Whether it happens depends on staging timing: the step opens with the bot already at Crowley (the trip), or during
  the teleport, in which case `DoKill` ran once between trips and primed the hints. A live bot arrives through
  14221's turn-in and 14222's accept at Crowley and opens the step into the trip, which is the Wmacca case.
- Fix (BotQuestMgr.cpp `BuildTargetHints`): a non-bound kill/mob step with an NpcId and an open objective hands that
  entry to the layer on every tick, so the travelling block's `engage nearest(objectives, distance <= 30)` runs.

## Side findings (not fixed)
- Revive at the corpse inside the pack: "the 30 yd offset point (-1541.5,1557.9,10.7) ... is no walk from the corpse
  (path type 4)" (BotAI.cpp:2460-2486 tries only the bearing directly away from the nearest hostile). Wmacca revived
  among the stalkers and died again. Both deaths logged "death 1 of 3 there".
- Mage ladder (spec 100008, native): Arcane Explosion 1449 (PBAoE) has no range condition and fires at targets 35-37 yd
  away ("did NOT land ... target is at full health"). Fire Blast 319836 verification FAILED lines at 0.2-7 yd.
- Rebel count: on this slice it did not decide the outcome (5 rebels: 1/2 deaths; 12 rebels on the old code: 1/2).
  The live 3-of-5-dead state was not reproduced (one mage, no other bots in the cathedral).
