# i2051: verification of the stall fixes of items 2049, 2051 and 2052

One build (479c8ca2748: efa5a7da4d3 plus the 70132 guide-row correction), one wave. Times are UTC.

- `stalls.stage`: cases A-N (20:14:44). `gear.stage`: level gear for every bot but J (20:15:11). `restage.stage`: the one
  restage of J (86769 rewarded, without which the bot is not in phase 26776) and N (20:21:23).
- `stalls.check` / `check.out`: the database end state, read after the wave (17 pass, 4 fail: C, F, H 80217, H 83181).

## Boot check: pass

The three SQL files are in `updates`; 68798's glyph objective has Order 1, spawn 99482691 is at z 64.1, 65782's kill row is
a click on 375887, the 40122 reminder accept is gone. `2026_12_24_99` did nothing for 70132 as committed: the RestedXP rows
are `kill` rows on 198729, not `talk` rows on 194076. Its WHERE was corrected (479c8ca2748) and re-applied before staging.

## Cases

| case | result | line |
|---|---|---|
| A 70058 | pass | `quest.turned_in` 70058 by all five: 20:17:19, 20:17:58, 20:18:29, 20:19:05, 20:19:44; no `no_drop_source` |
| B 70132 | pass | 20:16:28 Caseb `objective` 431875 0 to 1, `turned_in` 70132 |
| C 68798 | fail | order 134 done 20:15:05; 20:20:31 Casec `step.failed` order 137 `objective_unhandled`: "CRITERIA_TREE objective 431836 (criteria tree 139844) is unmet" (Caseb the same at 20:22:43) |
| D 65782 | pass | 20:16:18 cell 375887 used, `objective` 423353 (185628) 0 to 1; turned in 20:16:20 |
| E 65691 | pass | no stall (no `no_progress` watchdog row); 20:18:59 `objective` 186118 0 to 1; turned in 20:19:41 |
| F 66524 | fail | both copies `aim_place`; Casefb photo 20:17:10 and turned in 20:17:55. Casef: `target_unreachable` 191284 spawn 99029026 at 20:17:12, then 20:17:23 `step.failed` `walk_oscillation`: 26 flips in 30 s between (992.2, 1337.5, 42.8) and (1020.7, 1134.1, 46.2), the excluded whelp's perch |
| G 66121 | pass | 20:16:31 Caseg `talk` 190131 `hello_credit` credited, objective 427241 0 to 1 |
| H 83338 | pass | 20:15:04 Casehone `objective` 451077 (226298) 0 to 1 |
| H 80217, 83181 | not reached | the order 472 and 478 rows carry `only_cond` achievement 20598, which a staged bot lacks: skipped in 0-8 ms. `creature` has no spawn of 225218, 219801 or 222612 |
| I 91349, 86781 | pass | Caseione `accepted` 91349 20:14:58; Caseitwo `accepted` 86781 20:14:49 |
| J 86780 | fail | Casejd 20:33:08 `target_avoided` 239390 and 86780 not given up, but its last bar credit was 20:22:29 (none after). Casejc 20:27:29 `step.failed` `objective_outmatched` on Voidswarm Reserve 238788, the only creditor of 238724 (no other creature to hunt), so 86780 is given up |
| K 86848 | pass | 20:16:48 Casek order 43 `objective` 459702 and `step.done` |
| L 78562 | pass | 20:14:45 Casel order 30 `step.done` `objectives_complete`, objective 444579 0 to 1 |
| M 40122 | pass | 20:16:03 Casem `accepted` 40122 on map 1220 from 91462; the Bel'ameth step took 78 s |
| N guide choice | not reached | no `opening_quests_above_level` row. Casen (Zygor Midnight quests rewarded) got `RestedXP Midnight\caa) Midnight Intro Route 3 (A)`; Casenb (every Midnight guide's quests rewarded but the Coiled Isle's) got `Midnight Intro & Campaign (Full Zone)`, then `level_grind_failed` at its `ding 90` step; the Coiled Isle guide was never a candidate |

Also seen, outside the pass lines: both I bots stop at Eversong order 293 with `no_drop_source` for item 249492 (quest 91349,
listed only in `gameobject_questitem`).

## Re-check on bb58856d4ff (fresh slice DB, `recheck.stage`, staged 21:02:18)

Boot check: **fail** on one line. world `2026_12_26_15`-`_17` and characters `2026_12_24_99` are in `updates`, none of the
removed objective ids is in `quest_objectives`, and `DBErrors.log` names none of the 29 quests. The Overcharged Delves
rows of 91026, 91030 and 91031 (`objective`, ids 259072, 259082, 259092) keep `objective_index` 2 on quests that now have one
objective; their index-1 `collect`/`kill` rows (259071, 259081, 259088) belong to the removed objectives.

| case | result | line |
|---|---|---|
| C 68798 | pass | turned in: Casecb 21:04:05, Casecz (Zygor) 21:04:08, Casec 21:05:05 |
| F 66524 | pass | all four turned in: Casefd 21:04:46, Casefc 21:04:54, Casef 21:05:04, Casefb 21:05:04; no `walk_oscillation` on it |
| J 86780, level gear | pass | Casejh turned in 21:09:26, Casejg 21:09:48; no `target_avoided` needed |
| J 86780, weak gear | pass on the named line | no `objective_outmatched` and no `target_avoided`. Casejx died at 21:03:03 (killer 238855), 21:03:39 (238856) and 21:05:47 (239390) with no credit: `step.failed` `step_kills_bot` 21:05:51. Casejw still on the step at the cut, 6/19 of 238879 |
| A 91349 | pass | Caseione `accepted` 91349 21:02:39 |

After their pass lines: Casecb 21:11:36 `step.failed` `walk_oscillation` at step 242 (`use`, quest 70994); the four F bots
21:09:55-21:10:49 `interaction_no_credit` at step 379 (66078, creature 187187); Caseione `no_drop_source` for item 249492.

## Check of 6ad4931528f (`retest.stage`, staged 21:34:48, one wave; rows: `retest.sql`)

Older bots were logged out with the auto-login pool off (`Min = 0`, `Max = 0` for the wave). Times below are PST;
seconds count from the stage.

Boot: pass. `2026_12_24_99` (characters) and `2026_12_26_16` (world) are in `updates`, gameobject 99543340 is at
5190.63 -3890.4 68.99, `DBErrors.log` names none of 568515, 134724, 249492, 91026, 91030, 91031, and the
`bot_guide_step` rows of the three delve quests (259072, 259082, 259091) have `objective_index` 1.

| bot | check | result | s | rows |
|---|---|---|---|---|
| Duela | 66078 | fail | 150 | 423893 at 2/8 (13:36:49); 13:37:18 `step.failed` `interaction_no_credit`, "'Blacktalon Avenger' (entry 187187) is not an objective, starter or ender of quest 66078" |
| Duelb | 66078 | fail | 141 | 1/8; 13:37:09 the same, entry 187189 |
| Duelc | 66078 | fail | 152 | 1/8; 13:37:20 the same, entry 187189 |
| Caveda | 70994 | pass | 324 | 197840 8/8 13:39:56, turned in 13:40:12 |
| Cavedb | 70994 | pass | 543 | 197840 8/8 and turned in 13:43:51 |
| Blooma | 91349 | pass | 93 | 13:36:21 `loot.looted` 249492 from 568515; turned in 13:36:31 |
| Bloomz | 91349 | pass | 94 | 13:36:22 the same; turned in 13:36:33 |

Hunt points of 70994 lie between z 17.6 and 25.2; no `walk_oscillation`. No `no_drop_source`.

66078: the option 54628 is picked (`picked_by` `step_gossip_id`) and the duel is fought, credit 187158 counts. Each
Duel bot made exactly 12 picks (all logged `credits_nothing`, the credit coming later from the fight), and its fights
mostly end `evade` (15 of 16, 12 of 12, 12 of 12). 12 is `BOT_PAID_GOSSIP_MAX_ATTEMPTS`: by the code,
`CreditGossipSelectObjective` then returns false and `DoKill` goes on to the `not an objective` test, which fails the
step. After the failure the bots log nothing more (`Pool.hold.kept` `step_relog`; the pool was off in this wave).

## Combined wave on d80374e2608 (items 2051, 2062, 2088; `combined.stage`, staged 14:37:44 PST, fresh events database)

Boot: pass. The branch's world SQL `2026_12_26_15`-`_24` and characters `2026_12_24_99` are in `updates`, `smart_scripts`
25, 27, 28 of 187187 and 187189 and spawns 99543320-99543329 are present. `DBErrors.log` has one line for a 187189
spawn (`WaypointMovementGenerator::DoInitialize: couldn't load path`). Auto-login pool off for the wave.
Rows: `combined-events.py` / `combined-events.txt`.

| bot | check | result | s | rows |
|---|---|---|---|---|
| Duelh | 66078 | pass | 298 | 423893 8/8 14:42:42, turned in 14:42:53; 0 deaths |
| Duelg | 66078 | fail | 153 | 2/8; 14:40:17 `step.failed` `interaction_no_credit` on 187189 `...04CA`, which Dueli had beaten at 14:40:15; 0 deaths |
| Dueli | 66078 | fail | 174 | 2/8; 14:40:38 the same on 187187 `...04CC`, which Duelh had beaten at 14:40:36; 0 deaths |
| Sxanna | 79105 | pass | 472 | 445483 10/10 14:45:36 |
| Sxberta | 79105 | pass | 539 | `wait_respawn` 14:40:08 and 14:42:48, 10/10 14:46:43, turned in 14:47:20 |
| Catchaa (R1) | catch-up | pass | 35 | 14:38:19 `cursor.resumed` step 310 (`zygor_step` 196), no `cursor.dropped`, no give-up |
| Catchba (B1) | catch-up | fail | 300 | 14:37:44 `fast_forward` `caught_up`; four deaths to 93031, 38721 given up 14:39:59 (`objective_outmatched`), no credit, accept or turn-in; 14:42:56 `step_break_offs` on the 38719 turn-in |

No `mechanic_skip`, `spawnless_objective` or `interacting` row for 66078 or 79105.

The two 66078 failures are a bot reaching a Blacktalon in the 3 s between its defeat by another bot and its despawn (no
gossip flag). `DoKill` fails the row instead of holding it, so by the conditions before `HoldBoundRow`
(`BotQuestMgrActions.cpp`) `ObjectiveCreditStalled` was set; which call sets it is not logged (`Bot.Questing.Debug = 0`).

## Re-check on d175a904ee7 (items 2051, 2062; `recheck4.stage`, staged 14:53:42 PST, fresh events database)

Boot: pass. The stack ran d175a904ee7c; world `2026_12_26_25` is in `updates`. `DBErrors.log` has three `SmartAIMgr`
lines for the demons' `Kill Credit` rows ("There is a killcredit spell for creatureEntry ..."); the credits arrived.
`Bot.Questing.Debug = 1` and the auto-login pool off for the wave, both restored. Rows: `recheck4-events.py` /
`recheck4-events.txt`. Seconds count from the stage.

| bot | check | result | s | rows | deaths during the quest |
|---|---|---|---|---|---|
| Duelj | 66078 | pass | 323 | 423893 8/8 14:58:58, turned in 14:59:05 | 0 |
| Duelk | 66078 | pass | 372 | 8/8 14:59:47, turned in 14:59:54 | 0 |
| Duell | 66078 | pass | 312 | 8/8 14:58:45, turned in 14:58:54 | 0 |
| Duelm | 66078 | pass | 318 | 8/8 14:58:51, turned in 14:59:00 | 0 |
| Demona (priest) | 39774 | pass | 336 | 280099 14:55:30, 280100 14:58:20, `wait_respawn` 97181 14:58:34, 279931 14:59:18 | 1 (97895, 14:56:10) |
| Demonb (warrior) | 39774 | pass | 288 | 280099 14:54:07, 280100 14:57:20, 279931 14:58:30 | 1 (97064, 14:54:41) |

No `step.failed`, `mechanic_skip`, `spawnless_objective` or `interacting` row. The duel bots logged `waiting beside
objective ... (tapped, or in another fight)` while another bot's duel held the Blacktalon. Duelj died to 186261 at
15:00:39, after the turn-in.

`RestedXP Midnight\bd) Highmountain Speedrun Midnight 1 (A) 2` has no `turnin` row for 39774 (rows 74-77 only; the
ender is creature 97193 or 97846): both bots moved on to the guide's next rows and keep 39774 complete in the log.
