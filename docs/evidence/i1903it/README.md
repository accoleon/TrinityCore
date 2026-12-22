# i1903it: merge round F (Den of Nalorakk, map 2825, Mythic+)

Base `slice/i1903ip` fea55208e59. Waved revision `86e162e0f76f`; `slice/i1903im` and the regenerated boss event casts were added after the wave
and booted, not waved.

## Merges

| commit | merged | conflicts and resolution |
|---|---|---|
| 3baaca338ae | i1903io | none |
| d8f8024ee85 | i1903iq | none |
| 92c272fb497 | i1903ij ad8b5c07457 | three files, below (`merge-ij-resolution.diff.txt`) |
| 179fa3e8f61 | i1903in 20fff7ddeaa | none (the BotAIAssist.cpp resolution of the i1903ij merge already removes the `HoldsDamage` call) |
| (last) | i1903im | none; one line in `boss_sentinel_of_winter.cpp` and party run 7's evidence |

- `BotAIAssist.cpp`: only the include block conflicted; i1903ip's `BotEncounterBoss.h` stays, `BotCarryOrders.h` and the `HoldsDamage` call go.
- `BotDungeonMgrInternal.h`: `BOT_DUNGEON_CHAIN_TANK_HP_PCT = BotPullApproach::STOP_PCT` with i1903ij's carry comment; `BOT_DUNGEON_CARRY_HOLD_YD` goes.
- `BotPullApproachOrders.cpp`: `GatherWalksThrough` in i1903ih's form without the `WalkCarryBoss` exception, for the tank and the members. The other
  functions merged cleanly and were read: `GatherWait`, `EndWalkBackAtGround`, `LastLeg` and `Execute` carry no carry exception any more except
  `walksBack` (i1903ij keeps it: the carry puller secures); `Advance` has the gather bound with the jailer waits taken off, `StopsDraw`, the
  strike step of a carry, the jailer wait and `nothing_drawn`.
- `BotPullChainOrders::MemberWaitOf`: the `WalkCarryBoss` exclusion is dropped. When i1903ih wrote it a carry had no stand, so the
  `StandKind != Party` test beside it already covered it; with i1903ij's stand the members arrive as at any `Party` stand.
- i1903in's rotation migration: `compile_dsl.py --migration` leaves it unchanged (54 rows).
- `BotSoakPlanner.h`: the docs of `Gathering` and `PlanSoaks` wrapped; the last sentence about the tank's circles reads "could still reach it".
- `2026_11_14_02_characters_bot_boss_event_cast.sql` regenerated (four lines of the Sentinel of Winter moved by one).

## Two branches deciding the same thing

- i1903hz's jailer wait still skips a carry gather (`JailView`: `!WalkCarryBoss.IsEmpty()`), while i1903ij removed the carry's other exceptions.
  Left as it is; no wave ran into it.
- i1903ij's strike step holds a carry's leg open; i1903ip's `StopsDraw` and the carry's time bound end the drawing over it, as for any gather.

## Checks

| check | result |
|---|---|
| offline tests, new directory `/build/it-tests-1`, on 86e162e0f76f | 749745 assertions in 765 cases pass |
| `rotation-dsl-tree`, `dslcheck-pool`, `dslcheck-siblings`, `dslview-kits` | exit 0 each |
| `compile_dsl.py --verify-migrations`, `dslcheck.py --check-engine` | pass |
| `bot-state-teardown`, `bot-event-log-schema` (`--ref slice/i1903it`) | 0 failing |
| `wow-sql-migration check --stack i1903it` | ok, 0 pending (`2026_12_22_01` once in characters, once in world) |
| boot | `Missing name` 0, FATAL 0, ASSERT 0 |

Configuration: `configs/bots.d/bots.conf` is i1903im's (`GatherLearn` 0, `Bot.Perf.Enable` 1, `GatherMaxCreatures` 10, `AutoLogin` 0 / 1).

## Wave (`wave.sh`, reader `read.py`, output `wave.txt`)

Seconds from each key's `running` row. `wave.txt` reads to the end of the log (the parties ran on past their windows until deleted).

| party | key | carry | route pull 5 dead | deaths by then | The Hoardmonger |
|---|---|---|---|---|---|
| ta | +20 | off | 130 | 0 | |
| tb | +20 | off | 121 | 0 | |
| tc | +24 | off | 192 | 0 (5 from 332) | |
| td | +24 | off | 169 | 0 (6 from 288) | |
| te | +20 | on | 124 | 0 | pulled 651 with the carried pack, kill in 183 s |
| tf | +20 | on | 126 | 0 (1 at 208) | **not pulled by 754**; no `pull.carry` row (the route had not reached the carry) |
| tg | +24 | put at boss | | | pulled 112, kill in 258 s, 1 death |
| th | +24 | put at boss | | | pulled 213, kill in 261 s, 1 death |

No crash, ASSERT or FATAL.

Rows of the merged branches:
- Gather legs and stands: `pull.chain` begin / draw / stand in every party from the key.
- i1903io: every `gate.use` row names a spawn.
- i1903iq: 126 soak orders issued, 124 landed, 1 missed, 1 refused; `hit_in_ms` on the order rows.
- i1903ij (te): `pull.carry` `stand` 45.0 yd before the boss, `gather` of 2 creatures; at the chain's `stand` the members were 7.5 yd away and 6
  creatures fought; the boss was pulled and the carried creatures died 18 to 54 s later.
- i1903in: `group_ready` on `pull.capacity` decide rows, `enraged_s` on its incoming rows; Soothe 2908 rows 5 `cast` and 19
  `cast_unverified`, Shiv 5938 rows 5 `cast` and 24 `cast_verified`.

| timer | calls | longest, us |
|---|---|---|
| `pull_way` | 84 | 1130 |
| `gather_choose` | 37 | 6692 |
| `cooldown_plan` | 51266 | 5571 |
| `member_wait` | 216242 | 2306 |
