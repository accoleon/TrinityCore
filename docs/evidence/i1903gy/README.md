# i1903gy: first deaths in the draw and the first seconds of the stand at +24 (item 1903)

Input: 21 first and 18 second gathers of eighteen +24 party runs and three one-party checks (`RAW-WINDOWS.md`); reference 26582959 (+24, Brewmaster
Viadok). It is the only Brewmaster among the stored +20 to +25 keystones; the others have Guardian (4) or Blood (1) tanks. One reference, so its
figures are one player's one gather. Seconds are from the decision to gather unless said otherwise.

## Causes, by the first deaths they explain (25 gathers with a death, `first-deaths.txt`, `killers.txt`)

Nine first deaths fall in the draw, on the way back or up to 6 s after the stand's start. Sixteen come 30 s and more into the stand and are not this slice's.

| cause | first deaths | state |
|---|---|---|
| **An item proc of a member struck a drawn creature the tank had not hit**, and it turned on the member | 3: p50 ub Arms 22.6 s, p50 ue second gather Arms 11.1 s, p6 ud Arms 27.2 s | i1903gm, in the base |
| **The stand never started: a Rotten Ground pool lay on or in front of its spot** | 2, both the tank, both a wipe: p5 uf 31.8 s, c2 31.8 s. Also the tank of p6 ud, dead third at 35.9 s | fixed here |
| Acid Rain 378597 of a Surging Totem still standing from the fight before struck creatures the tank was drawing past it | 2: p6 ua second gather Arms (with Razor Dive, 152% of its health), p6 ub second gather Feral | open |
| Members' own first strikes (Feral Rake, Outlaw 429951) on creatures the tank had drawn but not hit, the tank held 4.3 s at a loose creature 21 yd short of the stand | 1: p6 uf Restoration 28.4 s | i1903gm holds the strikes in part; the hold is open |
| The healer's Chain Lightning jumped to a Spirit of Hunger outside the fight, one swing killed the healer | 1: p5 uf second gather 11.7 s | fixed here |
| Razor Dive, Feast of Misery, Rotten Supplies and Rotten Ground on a member, 30-116 s into the stand (one, p50 ua second gather, is swings at 159 s) | 16 | not this slice |

## 1. The draw (`draw.txt`, `members-swung-at.txt`)

| | ours, 20 first gathers of 11 and more creatures | 26582959 Brewmaster | five other tanks |
|---|---|---|---|
| 80% of the creatures struck or engaged by | 7-16 s, median 13.4 | 6.2 s | 15-18 s |
| last creature | 11-19 s | 14.9 s (the pack by 8.3 s) | 18-22 s |
| members' median distance to the tank | 50-84 yd | 55 yd | 15-24 yd |
| swings on members, of all swings in 30 s | 0-16 a gather, 0% to over half | 0 of 132 | 4 of 437 |
| tank's loss, draw and 5 s after, of maximum health | 49-226%, median 114 | 53% in its 9 s draw | |

The draw is twice the reference Brewmaster's and no longer than the other tanks'. Before the i1903gm fix 56 creatures swung at a member by 45 s in 39 gathers:
35 were first struck by an item proc (Acidbrood Scourge 1310088, Void Eruption 1310209, Rune of Unleashed Fire), 11 by a member's own spell, 6 by a member and then the tank, 3 by nobody, 1 by
the tank. In the staged check, with i1903gm, it is 2 creatures in four first gathers (2.1 a first gather to 0.5; both procs of the healer, party ga).

## 2. The tank (`presses.txt`, `tank.txt`, `walk-back.txt`, `tank-draw.txt`)

The reference Brewmaster, from the party's first hit: nothing in the draw; at 9.0 s, as it stops with 55% health, Voracious Heart, Invoke Niuzao 9.3 and Purifying Brew 9.4, Celestial Infusion 11.3 (53%),
Light's Potential 12.5, then a purify about every 3 s, Celestial Infusion 21.8 and 34.5, Black Ox Brew 25.8, health potion 37.6, Fortifying Brew 39.4. No Dampen Harm or Diffuse Magic. Shuffle 98% (ours 68-93%), Infusion shield 45%.
Ours press the same things in the same order, mostly within 4 s of the stand's clock.

**Why the tank of check-2 pressed none of them.** Not the plan: `DefensiveHeldForWindow` returns false for the tank before it asks `HeldForWindow` or `KeptForFight`. The rows for Niuzao and Infusion, the trinket and the
potion wait for the stand (`stand_ms` > 0, or `pull_gather` not 1; Infusion under 35% health excepted). The stand started when the walk back ended, and that needed the tank within 3 yd of the stand's spot. A pool lay on the spot. The tank walked in,
the hazard rule sent it out, and so on until it died. In that time it moves with its back to the pack: swings landed 67-73% in the two lost stands, 21-41% in the other full stands, 31% for the reference; its loss was 660 and 831 thousand a second against 73-348 thousand and the reference's 317.
In its last 2.3 s the tank of check-2 also began two Spinning Crane Kick channels. The rotation asks no row but `cancel_channel` while a channel runs (42 casts in the recordings, 4 with a brew pressed inside),
so the Fortifying Brew row at 35% most likely waited for them; no row in the recording says so.

**The defect fixed in i1903gh** (`ReadyByFire`, `ReadyInMs`) explains neither tank death: no defensive order of either tank was refused. Fortifying Brew was refused as on cooldown six times in five other gathers; in p6 ud that cost 1.5 s. Not cherry-picked.

## 3. The healer

| thousand a second | reference draw / next 20 s | ours draw / stand, median (range) |
|---|---|---|
| healer on the tank | 22 / 36 | 10 (0-47) / 67 (14-244) |
| tank on itself | 9 / 255 | 10 (0-33) / 166 (33-343) |
| healer on the members | 0 / 274 | 38 (3-93) / 177 (67-412) |

The healer is not the cause of the early deaths. The two tanks that died got 208% and 253% of their health in the last 6 s. The members got 0-224% and died to swings of 66-100% of their health each, or to several creatures at once; the healer stood 2-27 yd
away, in range. In p5 uf it cast Lava Burst and Chain Lightning at 82% own health; in p6 ub nothing on the Feral at 66%. `first-deaths.txt` lists the casts.

## Fixes

1. `BotPullApproachOrders.cpp`: the stand starts within 8 yd of its spot (the distance from which no walk back was planned before either), and the walk back ends where a lasting ground area lies on its last 15 yd (`BotPullApproach::EndsAtGround`, row `pull.chain` `stand_in_ground`).
2. `268_brewmaster.dsl`: no Spinning Crane Kick in the walk at 70% health or less; its channel is cut at 35% when Fortifying Brew or Celestial Infusion is ready.
3. `BotRotationMgrDsl.cpp`: a member's chain spell counts its jump (10 yd for magic) as an area, so it waits where an enemy outside the fight is in reach.

Replay of fix 1 (`stand-replay.txt`; it moves the clock, not the fight). Fix 1 was written from six gathers; the other 34 walks back in the recordings, second and later gathers included, judge it:

| | walks back | clock never / over 6 s, recorded | under the rule |
|---|---|---|---|
| built on | 6 | 3 / 2 | 0 / 2 |
| judged | 34 | 0 / 3 | 0 / 2 |

The judged half holds no gather whose stand never started, so it shows that the rule does no harm to the clock, and one late start (p6 uf second, 11.1 s to 2.7 s), not that it saves a tank. Fixes 2 and 3 were not replayed.

## Staged check: four +24 parties at once, gathermax 11, ended 119 s after the last key (150-190 s for each party; `check-*.txt`)

It shows that the mechanics work, not a survival rate: 9 creatures were chosen where the recordings chose 16.
- The stand started in all four, 2.6-4.7 s after the turn back; in gb by `stand_in_ground`, 14.3 yd short. All four tanks pressed Voracious Heart, Niuzao, Purifying Brew and Celestial Infusion within 4 s of it.
- Nobody died in the window. The tank of gb fell to 9% in the draw (swings 75%, Stagger 29%, Earth Bolt 26% of its health) and lived by its health potion.
- No Spinning Crane Kick was cast, so the cut channel was not seen; nor was a refused Chain Lightning looked for.
- Offline tests 612 cases pass; migrations ok; no `Missing name`; rotation SQL carries the source; `--check-spells` 13 `no-owner`, as in the base; bot-state-teardown and event schema 0 findings.

## What the next party run must show

- Every first gather has a `pull.chain` `stand` row within 6 s of `regroup` in most parties, and none is without one (`t3.py`; 3 of 21 without, 5 of 21 without or over 6 s before).
- No tank dies on the way back with Niuzao and Celestial Infusion unpressed (`dt.py`, `press.py`).
- Swings that land on the tank from the turn back on: about a third in every party (`t5.py`).
- Creatures that swing at a member in a first gather: 0.5 or fewer (`sw.py`).

## Open

- Surging Totem from the fight before, in the way of the next draw. The tank's hold for one loose creature short of the stand (`SecureDrawn`, up to 4 s).
- The tank's loss in the draw, about its whole health: no change made. The reference's draw is half as long.

Readers: `ex.py DB RUN OUT.pkl [prefix]` writes the pickles, `r2.py` the reference's (paths in `g.py`, `/tmp/gy`); `NEW=1` reads the check.
