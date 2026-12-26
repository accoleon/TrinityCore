# i1903wh: the heal to full (Lay on Hands 633) for a falling member, its refusals named, and the causes of i1903vx's four deaths

Item 1903, Den of Nalorakk +21, route `log-22980036`, 14 whole keys in one wave (`set.stage`, suffixes za to zn), begun 12:14:17-12:14:18 PST on 2026-12-26, on **ed5cac6e8851**; later commits hold evidence only. Base: `slice/i1903vx` caf198e9c77.

## Result

**Fail**: 14 of 14 keys timed, 13 of 14 without a death (14 wanted). The two deaths are in one key (za).

| check | i1903wh | i1903vx | i1903vn | i1903uz, its 8 keys at +21 |
|---|---|---|---|---|
| timed in 1920 s | 14 of 14 | 14 of 14 (p 1.000) | 14 of 14 (p 1.000) | 8 of 8 (p 1.000) |
| keys without a death | 13 of 14 | 10 of 14 (p 0.326) | 8 of 14 (p 0.077) | 5 of 8 (p 0.117) |
| deaths | 2 | 4 (p 0.736) | 8 (p 0.166) | 3 (p 0.431) |
| wipes | 0 | 0 | 0 | 0 |
| median s | 1681 | 1711 (p 0.450) | 1728 (p 0.047) | 1696 (p 0.803) |
| falls below 25 %, members but the tank, a key minute | 0.031 (12) | 0.043 (17, p 0.406) | 0.047 (19, p 0.390) | 0.049 (11, p 0.343) |
| Lay on Hands a key (logs 2.67) | 3.29 = 1.23 times | 4.07 = 1.52 | 3.57 = 1.34 | 4.25 = 1.59 |

Fisher two-sided for keys, permutation over keys for the rest (`tables/sets.txt`, reader `readers/sets.py`; the whole report `tables/report-wh.md`). i1903uz's other 6 keys are +20 with another party and are left out. **No difference in deaths or falls is significant**; of the 15 p values one, the time against i1903vn, is below 0.05, as chance alone gives in about every second such table.
No member died after a second or more below 25 % with Lay on Hands ready and in reach: pass. Uses within 0.75-1.33 of the logs: pass; the rate fell from 4.07 without a rule that lowers it, so that is chance or fewer falls, not a result of the change.

## Why Lay on Hands was not used in i1903vx (its README said "ready" in all four)

i1903vx's reader did not count `rotation/full_heal` rows as uses. From the heals that landed (`tables/ours_loh.txt`):

| key, s | Lay on Hands | cause |
|---|---|---|
| yc 95 Holy, Rotten Ground | **ready** | The healer was out of combat (fight ended at 89.6 s): `RunFullHeal`, `RunLastAnswer` and `FallsNow` returned at once. And `RunAftercare` stopped the walk out of Rotten Ground each tick to begin Holy Light 82326, which the hazard walk cancelled each tick: 2 s on the same spot |
| yg 126 Elemental, Razor Dive | used on it 3.2 s before (48 %) | Forbearance barred it and Blessing of Protection. At 4 % a 1293 ms Holy Light was begun for a blow 2940 ms off; the next tick of Razor Dive killed 530 ms later |
| ye 1407 Elemental, Earthquake | on recovery, used on the healer 55 s before | 46 % hit at 46 % health in the healer's global cooldown |
| yk 1515 Arms, Overwhelming Onslaught | out of reach | An interrupt walk (`kick_step_in`) at 1464.9 s, after `door_ready`, led it back out of Nalorakk's room; the door shut at the pull and it stood outside the whole fight |

## Logs (18 fights, 6 of them with a Holy Paladin; `tables/logs_loh.txt`, `tables/logs_low.txt`)

16 Lay on Hands in 6 keys, 2.67 a key: about 8 on others, 5 on itself, 3 on the tank; low point of the target in the 3 s before mostly 20-45 %, 0.5-2.7 s after it fell below 50 %. 8 Blessing of Protection, 5 of them against Razor Dive. 25 stretches of a second or more below 25 %: 16 with it ready and unused (answered with Word of Glory, Flash of Light, Holy Shock), 7 on recovery, 2 used.

Overwhelming Onslaught 1297793, 114 waves in 18 fights: damage dealers and healer take a median 26 %, at most 39 % of their health, 0.156 of the unmitigated amount (at most 0.188), the tank 9 % (at most 18). Members stand a median 1.6 yd from the tank (90th 4.6, at most 9.5) and 3.4 yd from the healer. Own answers from 7 s before to 3 s after: Feint 90, Barkskin 23, few others. Ours behind Zul'jarra's barrier take 22-25 % and 14-15 %; the 119 % of yk is the hit without the barrier. **No server damage was changed.** The recovery of Lay on Hands (193 s, less by armaments and Holy Power) follows the talents in DB2.

## Offline replay

- A lower bar for the heal to full (`tables/replay.txt`): at 25 % or empty within 2 s it adds 0.29 uses a key and reaches 1 death (vn pg 807), half the uses taken from a later real one; at 35 % 1.50 a key, reaching only yc. **Left out.**
- The heal to full outside a fight (`tables/newrule.txt`): at most 0.50 uses a key in i1903vx and i1903vn, 0 and 0.14 in the two i1903vq sets, readiness not weighed; it reaches yc 95 and may reach vn 103.
- A cut of the care after a fight eight times in a second: yc 92.7, yk 600.8, vn 582.7.

## What was changed

1. `BotRotationMgrGuardOrders.cpp`: `RunFullHeal`, `RunLastAnswer` and `Dies` serve a member that a harmful effect kills outside a fight (`PeriodicDeathMs`).
2. Same file: a heal before a blow is picked to land before the member's own ticks kill it (`RunBlowOrders`).
3. Same file: `RunAftercare` does not stop a healer on its way out of harmful ground, and casts only instant heals there.
4. `BotRotationMgrKick.cpp`, `BotBossFloorOrders`: no interrupt walk whose end lies outside the door that shuts as the boss the puller begins is pulled (`why` = `boss_door`).
5. `BotBlowHeal`: every member at 25 % or less without the heal to full has a `rotation/full_heal` row `what=declined` with `why`, at most one a second for each healer and member (`NoFullHeal`).
6. `tests/game/BotBlowHeal.cpp`: two cases, for 5 and 2.

## What the wave shows of them

- 5: 37 rows (`recovers` 24, `lives` 6, `out_of_reach` 3, `parted` 2, `barred` 1, `no_sight` 1). None of the 6 `lives` members died.
- 4: one refusal, zn 1472.0 s (Elemental, Stormbound Mystic's cast 1297778). No member stood outside a shut door in a death.
- 1: **no Lay on Hands was cast outside a fight** (0 of 30 casts of the rule), 3: no repeated cut after a fight, 2: writes no row. That these three help is shown by the unit test (2) and by the code path only, not by the wave.

## The two deaths, za

| s | member, killer | health over the last 6 s | distances | ready |
|---|---|---|---|---|
| 781.4 (12:27:18) | Elemental, 1241464 | 35, 35, 25, 25, 16, 7, 2, 0 | 35 yd from the healer, 48-61 yd before 776 | Lay on Hands until 779.1 s, then used by the healer on itself at 34 %; across the storm shelter's edge (`parted`), no Forbearance. Astral Shift used at 756.8; healthstone empty |
| 796.1 (12:27:33) | Holy, Pulverize 1240280, 59 % | 82, 72, 64, 44, 44, 77, 58, 0 | 0 | Lay on Hands 17 s before; Forbearance bars Divine Shield and Blessing of Protection; Divine Protection used at 765.6 |

- **Elemental**: on its way to the party's shelter (index 12) at 762.8 a hazard on the way made its place `wait`; at 764.4 it was given shelter 10, alone, about 60 yd from the healer. No heal reached it for 12 s of wind. `PlanHealCrossing` weighs only members in heal range, so no walk began until 777.0.
- **Holy**: stood in Pulverize's 12 yd circle. From 792.3 it began Holy Light 82326 and the hazard walk cancelled it, seven times, every place out was `spot_blocked`, and the escape ended itself at 794.45 (`clear`) and began again at 794.85. It is change 3's fault inside a fight. Four cuts in a second: 1 case here, 2 in vx, 2 in vn, 0 in uz.

## Server

10 stalls (each party's counted) up to 1.4 s, 12:23:01 and 12:36:57 PST, in 9 of 14 keys (za: one, second 1347); no death within 6 s after one, so none is listed apart. World updates of each minute: `tables/world-updates.txt`; fewest 1381 (12:31:28), 1677 (12:16:53), 1682 (12:24:12). The minute of both deaths had 19132.

## Gates

Unit tests 823790 assertions in 1882 cases (`tables/tests.txt`); `tidy gate` against caf198e9c77 0 new; `bot-state-teardown.py` 0 findings; `wow-sql-migration check` ok; boot on ed5cac6e8851 without FATAL or Missing name. The first compile failed on one type error; the second build is the wave's.

Raw files: `RAW-WINDOWS.md`. Readers take unpacked archives (`readers/`).
