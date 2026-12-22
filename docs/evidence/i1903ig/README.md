# The bots' places that read `Creature::IsDungeonBoss()` (Den of Nalorakk, +24)

Base slice/i1903if 359c0f03fe9. The wave ran build c3839fb56ea (branch hold/i1903ig-mana-budget); the head is that without the mana budget commit, and
**the head itself has not been played**.

## Why the flag is never set

`CREATURE_FLAG_EXTRA_DUNGEON_BOSS` came with fd66517473b (2011): `ObjectMgr::LoadInstanceEncounters` set it on each creature of `instance_encounters`.
47fc3cb8523 (2023-09-19, "Kill instance_encounters table") deleted that loader with the table and only removed "SET DYNAMICALLY, DO NOT ADD IN DB" from the flag's
comment. `CREATURE_FLAG_EXTRA_DB_ALLOWED` still masks it from the database (`ObjectMgr.cpp` 1209). origin/master is the same: an **upstream gap**; every read is false.

| core read | with a true answer |
|---|---|
| `Creature.cpp` 1149, 2261, 2268 | a killed dungeon boss never respawns in its instance. Now it keeps its spawn time: the Den's three have 7200 s |
| `SpellEffects.cpp` 4191 | players' knock backs do not move a dungeon boss. Now only a creature with the BOSS_MOB type flag resists by this rule |
| `PlayerAI.cpp` 725, 909 | a charmed paladin or death knight supports a boss charmer with other spells |
| `ChallengeModeRun.cpp` 732 (ours) | chooses the Tyrannical or Fortified factors. **Right today**: line 736 also asks `InstanceScript::IsEncounterBoss` |
| `cs_mythicplus.cpp` 324, 333 (ours) | `.mythicplus forces` leaves bosses alive. Only creatures with a forces weight are candidates. Not changed |

`isWorldBoss()` reads the BOSS_MOB type flag: true for every boss of the raid 3004, false for the Den's. So a place that asks both was already right in the raid.
The Den has three encounters (3207, 3208, 3209), not four; Zul'jarra 246409 of Nalorakk's trial has BOSS_MOB and no encounter.

## The places

One helper, `BotDungeonDetail::IsEncounterBoss`, now in `BotEncounterBoss.h`. It costs 14 ns on a boss and about 25 ns on another creature; one +24 party makes at most
about 9000 calls a second, 0.2 ms of a second (`boss-test-cost.txt`). No cache.

| place | today at a boss | with the right test | decision, commit |
|---|---|---|---|
| `BotForcesOrders` 678, 855, `BotPrepOrders` 368, 561 | right, `IsEncounterBoss` stands beside it | nothing | dead read dropped, ee104e65f65 |
| `BotAIInternal` 84 `KeepsCombatBand` | right through `GetBossDungeonEncounter` | nothing (also a boss known only by object data) | helper, ee104e65f65 |
| `BotAIHazard` 95 `InBossEncounter`, `BotRotationMgr` 560 `InBossFight` | right while the encounter is in progress | nothing in a fight | helper, ee104e65f65 |
| `BotDungeonMgrMoveGate` 691 `WaitsForTank` | members wait for the tank's first hit at a boss too, until its encounter begins | members may strike a boss the tank has only chosen | **left as it plays**, read dropped, comment says it, ee104e65f65 |
| `BotStageMgr` 1837 | right through three other tests | nothing | helper, ee104e65f65 |
| `BotStageMgr` 1852 | a stage puts the group at the nearest creature of the encounter | at its boss | helper, d5cd7ff9606 |
| `BotDungeonMgrGuideWalk` 184 | a run **without a guide** never prefers the unfinished boss | it does, and does not walk to one still locked | read dropped, cb7af029d52. Den: guided, nothing |
| `BotAIAssist` 974 | ranged pass the tank's threat on a dungeon boss that holds its ground | held as at any boss | helper, e3855130a2a. Den: no such boss |
| `BotAIEngage` 246 | a dungeon boss out of sight is left for a seen enemy | kept | helper, 003c7df4f86. No row in any recorded boss pull |
| `BotAIFacing` 1058, 1081 | the tank may turn from the boss to an add for the facing | keeps the boss | helper, 12af12b073b. No row in any recorded boss pull |
| `BotAIHazard` 1111 | **a raid boss too** counts as "an add that stands still": the tank of The Twin Fangs may leave melee for an area that strikes once | keeps its reach, as before 573efd54efb | helper or `isWorldBoss`, c23841c5e65. Den: nothing |
| `BotAITargetOrders` 194, 835 | a stand's priority enemy, or a guard on the boss itself, in a boss fight | neither | helper, 5cb78a85e70. Den and 3004: both lanes run only without an encounter policy, and every boss there has one |
| `BotPullApproachOrders` 2424 `AnchorFight` | the stand lane may hold the tank at an immobile creature in a boss fight | not | helper, 67d1fb4d6fa. Den and 3004: as above |
| `BotRotationMgrTimelineBuild` 629 `entry.Boss` | a boss's spell is a "boss ability" only when it is deadly alone | always | helper, 1174e4ae311, **played** |
| `BotRotationMgr` 601 `FightBoss` | the mana budget reads the gather's projection or 30 s | the boss's own time left | **left out**, d15983ec96d on hold/i1903ig-mana-budget, **played**; dead read dropped, 4fb9f2a0602 |

Later work that relied on the wrong value: 573efd54efb (the add rule reached The Twin Fangs), faeb1f4e739 (the wait for the tank's first hit has always covered bosses), and
the Restoration rows on `mana_budget_pct` (below).

## Rotation rows whose gate changes at a dungeon boss

| gate | rows | in the head |
|---|---|---|
| `boss_fight` | Feral 103 lines 81, 101, 104; Brewmaster 268 line 106; `_shared/trinkets.dsl` 15, 43 (all five specs); 62, 63, 72, 262 | same value in a fight |
| `mana_budget_pct` | Restoration 264 lines 183, 193, 220, 221, 247 (Chain Heal 1064); no other spec | same value (commit left out) |
| `deadly_by_ability` | Brewmaster 268 line 48 (Fortifying Brew above 40 percent health); `_kits/external_deadly.dsl` in 105, 256, 257, 270, 1468; 65 line 36 | true at more hits |
| `self_deadly` | with a second healer in the group the own defensive waits 500 ms for an external; not in a party of five | true for raids already |

The defensive and external planners read the same flag (`BotRotationMgrResourceOrders` 403, `BotRotationMgrExternalOrders` 326). Arms and Outlaw have no row on these gates but `boss_fight`.

## The wave: eight +24 first pulls of The Hoardmonger, `GatherLearn` 0

| | i1903hy wave 1 | wave 2 | this wave |
|---|---|---|---|
| kills | 8 of 8 (249-274 s) | 5 of 8 (251-265 s) | **4 of 8** (247-262 s) |
| first death, median | 238 s | 227 s | 215 s |
| the healer dead within 8 s of bellow 6 | 2 of 7 that took it | 1 of 6 | **5 of 8** |
| Chain Heal / Healing Wave a minute, 40-80 s | 14.2 / 5.1 | 14.1 / 3.4 | 8.2 / 7.3 |
| the same, 200-240 s | 2.7 / 14.5 | 2.9 / 15.8 | **9.1 / 8.0** |
| healed a second by the healer, 200-240 s | 264k | 259k | 286k |
| predicted throws 1234734 with no defensive ready, Arms / Restoration a minute | 0 / 0.06 | 0 / 0.04 | 1.46 / 1.07 |
| Astral Shift, Die by the Sword, Fortifying Brew presses in 240 s | 2.7, 2.6, 2.5 | 2.7, 2.2, 2.1 | 2.7, 2.3, 2.3 |

- Kills fell: 4 of 8 against 13 of 16 (Fisher two-sided p = 0.17), the healer's deaths 5 of 8 against 3 of 13 (p = 0.16). Neither is proof.
- **The rows point to the mana budget.** With the boss's own time left the budget holds to the end (`tables/mana-budget.txt`: 95-150 percent, mana 5 percent at the kill), so the
  Chain Heal rows, which stand above Healing Wave, stay open. Chain Heal gives the healer 6 percent of its health, Healing Wave 21. In the 6 s before bellow 6 it cast mostly Healing Wave
  before and mostly Chain Heal now; it met the bellow at 90 percent health instead of 100 (`tables/healer_bellow6.txt`, `health_into_bellows.txt`). The budget itself is right;
  the rows were tuned while it ran out. The budget of the i1903hy waves was not recorded (their Bots.log is not archived).
- **The timeline flag changed orders, not presses**: more throws are planned for, nearly all with no defensive ready, and the defensives go out as often and at the same moments
  (`tables/defensive_answers.txt`, `defensive_presses.txt`). It stays in the head; if a later wave doubts it, 1174e4ae311 reverts alone.
- Not of these places: the tank struck by Bonespike Slam 1235129 in 2 pulls (gg dead at 102 s, gf at 222 s), 3 of 16 before (`tables/slam_hits.txt`).
- gh was put at the boss during its first gather and pulled him 3 minutes after the others; its long defensives and raid cooldowns were as far back as the others' (`tables/start_state.txt`).

## What the next party run must show

- Kills of The Hoardmonger's first pull and the healer's life at bellow 6 as in i1903hy: the head has not been played without the mana budget commit.
- Sentinel of Winter and Nalorakk: `Combat.target.tank_pack` never from or to the boss; no Fortifying Brew spent on a small boss spell before a larger hit.
- The Twin Fangs: the tank stays in reach for areas that strike once.

## Open

The mana budget for dungeon bosses needs the Restoration rows changed with it: Healing Wave on the healer and the lowest member ahead of Chain Heal before and after a party-wide
hit (`party_hit_ms`), Chain Heal between them. Then d15983ec96d can come back.

## For the merge

No SQL, no config key, no rotation row, no guide. `git merge-tree` against ho, ic, id, ie: clean; ib and hz conflict as they do against the base.
Readers: `readers/*.py DB RUN`; tables: `tables/`; checks: `checks.txt`; raw recording: `RAW-WINDOWS.md`.
