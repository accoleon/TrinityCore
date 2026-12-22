# When a party casts Bloodlust: the reference, our parties, the schedule

Offline: no party was staged. The server was built and booted with the change; no fight was played on it.

## Reference (`ref-lust.txt`, `ref-lust-24.txt`, `ref-potions.txt`)

mplus-ref 26582959 (+24, Rq8vjW6TXLaMwYPA#1), fight time; the key starts at 7.9 s.

| cast | where | enemies | after the stand | ready before it for | exhausted until |
|---|---|---|---|---|---|
| 34.3 s | first gather | 18 | 3.3 s | from the start | 634 s |
| 679.7 s | gather with the Avatar of Determination | 22 | 4.7 s | 45 s | 1280 s |
| 1436.4 s | Nalorakk at 97% | 6 | 12.4 s into the fight | 157 s | 2036 s |

Potions and major cooldowns go out within about 5 s of each cast. In the ten +24 runs read, the first cast is on the first gather
in 10 of 10 (34-43 s) and the second on the gather of the Avatar's valley in 10 of 10 (644-839 s); none is on The Hoardmonger or
Sentinel of Winter. The third is on Nalorakk in 5 and at 1261-1355 s on trash or Loa Speaker Nanea in 5.

## Our parties (`ours.txt`: every cast, potions and cooldowns within 10 s, exhaustion, fights ready and unused)

i1903df runs 2 and 3 (18 parties), i1903dg runs 2, 3, 5 and 6 (54 parties). Seconds are from the key start. No party in them reached
a boss. "Ready and unused" counts fights of 4 or more creatures, or of 25 s or more, that began with no exhaustion on the party and no cast.

## Cause

`BotRotationMgr::PlanLustOrders` let a trash fight take the haste in two cases only: a creature of a guide `lust route` pull
(7 or 20) was in the pull (or in its chained gather, at the stand), or the gather was a `forced` capacity decision. Spirit of Hunger
(spawn 11000504) is route pull 7, the end of the first gather. Where the capacity lane trimmed that gather to 2 of 17 creatures, neither held although a
lust was ready. i1903df run 3 party a: 2 of 17 at 16 s, 2 of 15 at 69 s, 2 of 13 at 143 s, then the cast at 193 s when the Spirit joined a
small pull; the exhaustion then covered the forced 10-creature stand at 281 s. A cast in progress added at most 1.5 s.
Potions: `boss_fight` counts a trash creature of ten times the bot's health as a boss, so they were drunk at the first 2-creature pull, before the haste.

## The rule (`BotLustSchedule`, read from the world by `BotLustOrders`)

A fight's worth is `n^a` on its living creatures over the haste's 40 s, more for a boss (+2), a `forced` pull (x1.5) and a guide
`lust route` pull (x1.25). The party casts when this fight plus the best later fights 600 s apart is worth at least 1/1.2 of the best
set without it. The fights ahead are the route's pulls and the guide's bosses, their times stretched by the party's own pace. A held fight
is asked again only once it is worth 1.2 times what it was held at. It covers any party instance with a run, any caster, not raids.
No boss choice was needed in the guide, so there is no guide diff. The rotation gate `potion_waits_for_lust` keeps the potion when the haste
is due sooner than the potion would be back and is worth the wait.

## Replay (`replay.txt`, `numbers.txt`, `ref-replay.txt`)

The server's own `BotLustSchedule.cpp`, compiled into `replay_main.cpp`, over the archived fights.

| run | parties | first cast median (worst), ours | first cast median (worst), rule | casts ours/rule | haste gain M ours/rule | fights ready and unused | first casts with 3+ potions within 10 s |
| ---|---|---|---|---|---|---|--- |
| i1903df run 2 | 9 | 30 (187) | 29 (31) | 15 / 24 | 273 / 458 | 50 | 6 |
| i1903df run 3 | 9 | 89 (293) | 28 (31) | 14 / 15 | 224 / 287 | 21 | 2 |
| i1903dg run 2 | 9 | 95 (206) | 29 (31) | 9 / 9 | 190 / 143 | 9 | 0 |
| i1903dg run 3 | 9 | 29 (31) | 28 (32) | 9 / 9 | 225 / 226 | 0 | 9 |
| i1903dg run 5 | 18 | 29 (75) | 28 (75) | 23 / 23 | 530 / 545 | 17 | 18 |
| i1903dg run 6 | 18 | 30 (32) | 30 (33) | 18 / 18 | 442 / 440 | 0 | 18 |

"Haste gain" is 0.3 of the damage the party dealt in the 40 s after a cast, the real haste's share taken out: which fight was
chosen, not a predicted gain. Per party the rule's figure is over 3% higher in 17 of 72, over 3% lower in 11.

- The late first casts go: worst 293 s to 31 s, bar one party of i1903dg run 5 whose first fight begins at 65 s.
- i1903dg run 2 is worse (190M to 143M), and so are i1903df run 3 e, f and g. There the capacity lane first took 2 creatures, then
  4 or more in the next part; the rule expects the next part to be as small as the last and casts on the first two. It is a consequence
  of the trimmed first gather: with gathers of 4 or more (i1903dg runs 3, 5, 6) the rule and the old one choose the same fight.
- On five reference fights (+21 to +25) the first cast is 0-9 s from the reference's and the third 5-114 s. The second is 1-12 s from it in four;
  in g1yVTahJpmx7ndZk#33 the rule casts at 646 s where the players waited for 748 s.

The weights and the hold margin were set while looking at these same archives and reference fights, so the agreement is a fit, not an independent test.

What the replay cannot show: a faster kill after a moved cast (or its effect on the next gather's size); any boss fight of ours, the boss plan's hold, or the
potion gate, none of which it exercises; the creatures' real positions (it takes a stand as 70% of them struck in the last 3 s, the server as 70% within
20 yd of the tank, or 8 s with no creature joining); real walks (40 yd to a pull, 100 yd to a boss in both). Creature health is the reference log's.

## What one combined party run can check

`Combat.controller.lust_schedule` (result, worths, next pull, pace, potion_waits) is written at every change of answer; `keystone_lust` at each order.

1. First cast at most 45 s from key start in every party whose first stand is before 40 s (archives: 20 of 72 later than 45 s).
2. No fight of 4 or more creatures lasting 25 s starts with the haste ready and gets none, unless its `lust_schedule` row says `hold` and the named next pull gets it.
3. At least 3 members' potions within 10 s of each cast that has them ready (archives: first cast in 53 of 72 parties).
4. A second cast on route pulls 16-20 at the time the exhaustion allows, for a party that gets there; the hold on The Hoardmonger and Sentinel of Winter.

## Scripts

Written for `/tmp/ed` (paths inside): `parties.py` reads the archives, `replay.py` and `table.py` replay, `one.py` traces one party
(`dg:5:kd`), `refreplay.py` replays the reference, `ours.py` and `summary_numbers.py` make the tables. `unit-tests.txt` is the test run.
