# Den of Nalorakk: the key by level, a boss beside the last pack, walks between pulls

Offline. Nothing here was played: the numbers are simulations on the learned values of our +24 parties.
Base: `slice/i1903ea` a84d91ee504, `slice/i1903fk` 1857f1c5c2b, `slice/i1903fl` 225aa29d026.

## Key level

Our core (`ChallengeModeRun::GetLevelMultiplier`) multiplies enemy health and damage alike: 1.07 a level up to +10, 1.10 a level above.
Tyrannical (boss health 1.25, boss damage 1.15) and Fortified (others 1.20 and 1.20) apply at every level compared. A level is 10% more of both.

`levels.py`, 400 parties a level, limit 1921 s, a death 35 s. Code after this branch (`levels-after.txt`):

| level | median (10-90%), s | in time with 0 / 1 / 2 / 3 deaths |
|---|---|---|
| +15 | 1309 (1240-1383) | 100 / 100 / 100 / 100% |
| +16 | 1371 (1299-1447) | 100 / 100 / 100 / 100% |
| +17 | 1438 (1364-1517) | 100 / 100 / 100 / 100% |
| +18 | 1512 (1437-1605) | 100 / 100 / 100 / 100% |
| +19 | 1599 (1516-1727) | 100 / 100 / 100 / 98% |
| **+20** | **1689 (1582-1819)** | **100 / 98 / 94 / 89%** |
| +21 | 1817 (1703-1947) | 87 / 75 / 64 / 50% |
| +22 | 1949 (1831-2108) | 41 / 26 / 16 / 6% |
| +23 | 2113 (1973-2338) | 2 / 0 / 0 / 0% |
| +24 | 2370 (2183-2603) | 0 / 0 / 0 / 0% |
| +25 | 2645 (2421-2955) | 0 / 0 / 0 / 0% |

- The median is in time up to **+21**, nine draws of ten up to **+20** (with three deaths +20 and +19). At 105 s a death, with one death: +20 and +19.
- **The combined run should stage +20.** +24 is 449 s over at the median.

| code | +20 | +21 | +24 | highest level: median / nine of ten |
|---|---|---|---|---|
| merged branches as they were (`levels-merged.txt`) | 1895 | 2016 | 2623 | +20 / +19 |
| overlap after The Hoardmonger too, as i1903fl assumed (`levels-before.txt`) | 1712 | 1840 | 2393 | +21 / +20 |
| with Nanea's intro and the walks (`levels-after.txt`) | 1689 | 1817 | 2370 | +21 / +20 |

i1903fl's 2508 s at +24 became 2393 s through the newer gather projection, the opening cooldowns and the two Bloodlusts, which it left out.

## What stops the overlap

| cause | place | change |
|---|---|---|
| `run.Carry.Carried` was filled by The Hoardmonger's carry and never emptied. A non-empty list switched the leftover walk and the overlap off for the rest of the key: 183 s at +20, 230 s at +24 | `BotPrepOrders::UpdateLeftover` | only a carried creature that lives counts |
| A boss ends the search for the next pull | `BotDungeonPrepRules::BesideOf` | a boss comes when no script, gate or carry holds it, `BotCarryRules::TankHolds` allows it with the fight, the party is projected through the fight alone, and no creature of it hits the whole party (`HitsTankOnly`: the Terra Rumbler never comes along) |
| A boss of the guide's `kill` step is on no route pull | `BotPrepOrders::NextBeside` | the kill step's boss is asked when no route pull is left |
| The pre-pull waits up to 12 s for combat to end, then counts 5 s | `BotPrepOrders::PrePullHolds` | skipped for a boss brought to a fight |
| Nanea starts by a script, 10.2 s after a member comes within 50 yd of Zul'jarra | `instance_den_of_nalorakk.cpp` | the instance reports the time; the last pack may live 8.7 s more instead of 4 |

The creatures left are carried creatures from then on: the members strike the boss, they die to the cleave.

**In this dungeon the boss rule brings no boss.** Sentinel of Winter stands 170 yd from route pull 21 and 184 yd from route pull 22, the overlap's reach is 80 yd;
The Hoardmonger has his carry; Nalorakk follows Nanea. It serves other dungeons. References (`boss-pull.txt`): all five pull Sentinel with a Terra Rumbler and
route pull 22 alive (90-100% health); at Nanea two of five have a creature left, under 20% health.

### Route pull 22 into Sentinel of Winter

The overlap does not give that walk, so `docs/evidence/i1903fe/carry-from-afar.patch.txt` is still needed. It is merged by hand onto i1903fk's carry, built and
tested. The guide does not use it. i1903fl left route pull 22 out, so the 33-57 s against killing it are already saved. Carrying it would replace route pulls 23
and 25 (761 forces of 729). `route22.txt`, gain less the 14 s way:

| +19 | +20 | +21 | +22 | +23 | +24 |
|---|---|---|---|---|---|
| -18 s | -18 s | -5 s | 9 s | 14 s | 21 s |

At +20 it costs time. Route pulls 23 and 25 also stand on the way, which this does not count. Not adding `into 244100 keys 19-23` is the proposal.

## Walks

References (`walk-ref.txt`): 8-11 walks a key, 127-196 s; no mount cast. Most used: Rogue Sprint 26, Druid Travel Form 26, Ghost Wolf 16, Fel Rush 11,
Shroud of Concealment 10, Stampeding Roar 10, Roll 10. Our bots: `BotAI::UseWalkAbility` refused everyone out of combat, and a tank walking to a point; only the
gather walk was allowed.

`BotPaceOrders` (controller) with `BotPaceRules` (pure) and `characters.bot_walk_pace` (data, by spec):
- in a keystone run, nobody in combat, the tank walking; the walk left is at least the row's `min_yd`;
- the tank spends nothing while a member is over 30 yd behind; Stampeding Roar needs the tank and half of the others within 15 yd;
- `kept_for` fight or boss: only when it is back in time; `charges_kept`: a Brewmaster's next gather finds two Rolls;
- a dash whose way passes a waiting creature's aggro radius is not made.

Saved (`walk-sim.txt`, the rule's own code): **18 s** a key: 1 before The Hoardmonger, 5 after him, 6 to Sentinel, 5 to route pull 23. Walks of overlapped pulls
are in combat and gain nothing. The walk lengths are derived from i1903fl's seconds, not measured. Left out: Shroud of Concealment, Travel Form, Grappling Hook (no script).

## What this cannot show

- Whether a real party plays like the draws: damage, heal and inflow are those of +24 parties, scaled by enemy health only. No wipe is in the table.
- Boss seconds between levels: the +24 range times health^0.75-1.
- That the overlap runs after the carry on a server, that Nanea's intro starts with the pack alive, any pace cast, the carry from afar.

## The combined run: numbers and commands

| number | expected at +20 | command |
|---|---|---|
| The Hoardmonger dead / key done | 626 s / 1689 s (1582-1819) | `tools/observe/observe SLICE logs --grep 'Mythic\+'` |
| overlap after The Hoardmonger | `leftover` rows `overlap` with `route_pull` 17 or more; none = the carry list still blocks | `observe SLICE logs --log Bots.log --since-boot --grep 'pull.leftover'` or the archive's `Group.pull.leftover` |
| Nanea | a `walk_on` row with `within_s` 8.7 before route pull 28 | same |
| walks | `Combat.encounter.move_ability` rows with `why` travel, result ok: 5 or more a key by the tank and the Druid | archive |
| a pack woken by a dash | 0 `pull.add` rows within 5 s of a travel dash | archive |
| table loaded | `Loaded 22 bot walk abilities (0 refused)` | `observe SLICE logs --grep 'bot walk abilities'` |

Reproduce: `python3 levels.py --samples 400 [--overlap 2 | --bosses --walks] [--deaths 105]`, `python3 walk_sim.py`, `python3 route22.py`.
