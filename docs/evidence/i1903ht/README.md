# i1903ht: creatures notice a level-90 player at 15 yd again (Den of Nalorakk, map 2825, +24)

Base: `slice/i1903hf` (4326d098ecb) with `slice/i1903hk` merged in (6b71015d7d9; both sides of each conflict kept). The change is its own commit, 1bace1a0f52, and can be taken alone.
Cause and references: `slice/i1903hq`, `docs/evidence/i1903hq/README.md`.

## The change

`Creature::GetAggroExpansion` (new), used by `Creature::GetAttackDistance` for the level cap: the ExpansionID of the creature's resolved content tuning
(`m_unitData->ContentTuningID`), a negative one being the current expansion; `HealthScalingExpansion` only without a tuning record.
Two store lookups, no allocation. `Formulas.h`, data rows and the bots are unchanged.

The tuning is redirected by the viewer's `CtrOptions` flags as `GetViewerScalingLevels` redirects it for the level, so level and cap come from one record.
Of 2588 `ConditionalContentTuning` rows 1603 change the expansion; the server sets only bit 0 (Chromie Time) and bit 5, so a Chromie Time character
is the case where this matters. No Den bot sets a flag.

**Distance between centres is 15 yd + the player's reach, 16.5 yd, whatever the creature's size**: `GetAttackDistance` takes the creature's reach off the 15
and the server adds it back. It is not 15 yd plus both reaches.

## Radius read (`radius-probe.txt`, a log line not committed: `radius-probe.diff.txt`; stage `radius-probe.stage`)

| creature | level, player | tuning expansion | HealthScalingExpansion | before | now |
|---|---|---|---|---|---|
| 54524 Wicked Little Helper | 90, 90 | 11 | 11 | 13.5 | 13.5 |
| 29264 Spirit Wolf | 90, 90 | 11 | 11 | 13.5 | 13.5 |
| 244047 Void-Runed Disruptor | 80, 90 | 10 | 11 | 5 | 5 |
| 5185 Hammerhead Shark | 30, 90 | 0 | 11 | 5 | 5 |
| 42937 Blackrock Invader (low level) | 30, 90 | 0 | 0 | 5 | 5 |
| 195319 Ageless Rockfang | 70, 90 | 9 | 9 | 5 | 5 |
| 525, 94, 30 (low level, player of the same level) | 2-3 | 0 | 0 | 13.5-14.4 | the same |

Values are `GetAttackDistance` (without reaches). A creature whose `HealthScalingExpansion` is above its tuning's expansion can narrow
(`slice/i1903hq` `touched.txt`: 3 world spawns for a level-90 player, more for a player of the content's level, Shadowfang Keep's 16 and 17 yd among them).

In the two waves the server's value as the bots' rows carry it (`wave-rows.txt`, `nearest_aggro_yd` / `core_aggro_yd`):

| | without | with |
|---|---|---|
| 241813, 241814, 245855 (without / with reaches) | 5 / 7.6-8.9 | 13-13.9 / 16.5-17.4 |
| 241816, 245752 (without reaches) | 5 | 12.6 |

## Waves: six +24 parties a side, bound 11, key's start to route pull 5 dead or 360 s (`wave.sh`, `wave.py` -> `wave-change.txt`, `wave-control.txt`)

| | without (ca-cf) | with (ta-tf) |
|---|---|---|
| first gather: creatures chosen | 4-5 (`capacity`) | 10 (`gather_max`) |
| first gather: fighting at its stand, median | 4 | 4 (7 in ta) |
| second gather: fighting at its stand | 3-7 | 5-11 |
| first stand, s after the key | 23-28 | 40-46 |
| pull 5 dead | 6 of 6 | 5 of 6 (tf 3 of 5) |
| creatures woken outside the plan, median | 2.5 | 2 |
| - by the tank walking / a member walking / a tank's spell / a member's spell | 2 / 2 / 4 / 6 | 6 / 3 / 1 / 3 |
| `pull.chain` skip / defer / stop, all parties | 0 / 0 / 0 | 10 / 4 / 2 |
| `Group.way.round` round / hold / gave_up, all parties | 8 / 5 / 3 | 1 / 3 / 3 |
| `pull.move_refused` rows, median | 11 | 21.5 |
| `patrol_stand` `no_spot` rows, median | 37.5 | 54 |
| deaths by party | 0 1 5 0 0 0 | 0 1 1 2 4 6 |

**The waves are not like for like beyond the radius.** The wave with the change ran first on seed rows; its fights wrote 8 `learned` rows
(`learned-rows.txt`), which the control loaded. Its first gather's 7 pulls then fail the survival test at 15.5 s, so it takes 2 route pulls where the
change wave takes 5 (the effect `i1903hc` saw). Gather sizes, stand times, chain refusals, woken creatures and deaths depend on that. No row can be
removed by a permitted route. The radius rows above do not depend on it. Six parties a side do not decide deaths.

**Noticing distance** (first creature of a formation, not damaged, not just drawn by a taunt or tag, no fighting creature within 12 yd; centre to the
nearest member's last logged place): with the change, 9 cases, standing creatures 9.0, 12.3, 15.0, 21.4, patrols 15.5, 15.5, 15.5, 17.0, 21.4;
without, 1 case, 5.9. The row is written at the controller's tick and a member's last logged place lags, so single values spread; the radius rows
above are the exact reading.

## The bots' side, read from the code

Wider through `BotDungeonDetail::AggroRadius` (trash: about 8 -> 16.5):

| where | margin added | radius now |
|---|---|---|
| gather walk threats (`BotPullApproachOrders`, `WALK_MARGIN_YD`) | 7 | 23.5 |
| the walk while the drawn pack fights (`GATHER_FIGHT_MARGIN_YD`) | 2 | 18.5 |
| boon guard and walk guard (`GUARD_MARGIN_YD`) | 5 | 21.5 |
| `BotWayRules` standing / patrol, and `BotWayOrders::Wakes`, `Taken` (leaps, shelters) | 2 / 3 | 18.5 / 19.5 |
| carry round and lone walks (`BotCarryOrders`) | 5 | 21.5 |
| guard caster and kill-first ways (`UnpulledRound`) | 3 | 19.5 |
| patrol pass reach, draw and patrol projection | 3 | 19.5 |
| pull chain stand, offering, prep, pace spots (`BOT_DUNGEON_CLEAR_SPOT_MARGIN`) | 5 | 21.5 |
| ranged pull beside a boss, pre-pull reach | 15 | 31.5 |
| gate spots | 0 | 16.5 |

Wider through `GetAttackDistance` (without reaches, about 5 -> 13.5): `ClearOfUnengaged` (+5 and the reaches past a default pair: 18.5), a member's
standing spot (+5), the revive point (+5), the wipe's clear spots (+10), the puller's path pick (`BOT_DUNGEON_PATH_AGGRO_MARGIN` 5), later-step kills,
patrol courses, and in the open world `BotAggroMap::Reach` (travel, targets).

Unchanged: the patrol watch of a gather's stand (`StandReach` = max(8 + aggro, 12 + 18) + 3, 33 yd before and after: the area term holds);
`Bot.Dungeon.WalkClearRange` 30 and `BossRoomClearRange` 40; `BOT_DUNGEON_PARTY_SPREAD_YD` 8, `CHAIN_ASSIST_YD` 34, `CHAIN_OWN_KEEP_YD` 28,
`CHAIN_DRAWN_KEEP_YD` 25, `MEMBERS_WAIT_YD` 20, the pull chain's `FIGHT_YD` 26 and `WAIT_KEEP_YD` 24, `HOLD_YD` 8 and `LOOK_YD` 40 of the way lane.
None of them stands in for a radius in a way the code shows to be wrong: **nothing was changed on the bots' side.**

Named, not fixed:
- `WALK_MARGIN_YD` 7 was set beside a radius near 8. At 23.5 yd it is the widest margin on the gather's ways; the change wave has `pull.chain` `defer` rows with both sides blocked (not attributed to the margin alone).
- `BotRecoveryOrders::RevivalThreat` compares a centre distance with `GetAttackDistance` without the reaches (13.5 against 16.5); short by the reaches before the change too.
- The guide's first gather stand (chain 12, 4303,-5033) is 9 yd from the off-route Earthwhisper Tender 11000539; the moved stand (4313,-5033) is 17 yd,
  inside the clear test's 18.5. The data row is unchanged; the gather's stand mover handles it (`stand_moved` in every party).

## Ways and stands offline (`radius_ground.py` -> `radius_ground.txt`: the server's vmaps and navmesh, standing creatures only, patrols left out)

Radii between centres 8.5 (before), 16.5 (real), 18.5 (way lane), 23.5 (gather walk). Pulls 1, 16, 23, 26 and 28 have no walk at any radius
(drops or gaps of the navmesh): nothing is said about them.

| way to route pull | 8.5 | 16.5 | 18.5 | 23.5 | creatures in the way |
|---|---|---|---|---|---|
| 5 (from pull 4) | 116 yd | none | none | none | Tender 11000528 (pull 8), Tender 11000539 (off route), Striker 11000500 (pull 8) |
| 6 | 51 | 51 | 52 | none | Striker 11000500 |
| 18 | 173 | 187 | none | none | off route 241808 022 and 031, 241874 032 and 033 |
| 10 | 148 | 191 | 197 | 208 | longer, still there |
| 13 | 286 | 314 | 320 | 330 | longer, still there |
| 7 | 34 | 36 | 36 | 230 | two creatures already reach the start |

Every other pull's way is as before. Stands (chain 21, 51, 61, 81 and the other pulls' centres): no unpulled creature within 23.5 yd, but for the centres of
pulls 3, 6, 8 (first gather's ground), 4 and 14 (off-route Spirits of Hunger 11000518 and 11000593) and 13 (Tender 11000591 of pull 15, 10 yd).

## What the next party run must show

- Creatures notice at about 16.5 yd (`core_aggro_yd` 16.5-17.4 for trash; 7.6-8.9 is the old value).
- Learned rows matter as much as the radius for the gathers: record which the run starts with. The survival test reads rows learned at the old radius' fights.
- `pull.chain` `skip` `no_way` 11000520 and 11000522 and `defer` of 11000513, 11000527, 11000619: in how many parties a planned creature is left out of the first gathers.
- Route pull 5: whether the way past Tenders 11000528 and 11000539 wakes them or stops the party. Route pull 18: the same past the two off-route Matriarchs.
- Creatures woken by a walk (tank and members) against by a spell; `way.round` `hold` and `gave_up`.
- Deaths per party over a whole key; six parties to pull 5 say nothing.
