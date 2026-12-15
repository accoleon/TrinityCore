# Item 1712 slice i1712af: Eternal Venom stacks (Twin Fangs 3421, raid finder)

Reference vNkXcCVTYx2p8BZD#1. Waves of three concurrent copies of docs/reference/wcl/3421-raid-finder-twin-fangs.stage:
- before (17a1d30ad2: base bd52506bae + the tick debug line): Twin Fangs pulls 1-3, before-enc{1,2,3}
- after A (9925cfd283: Feasted): Twin Fangs pulls 4-6, after-enc{4,5,6}; Nek'zali pulls 7-8, after-enc{7,8}
- after B (7713b1885d: Feasted + strikes at the tank): Twin Fangs pulls 9-11, after2-enc{9,10,11}; Nek'zali pulls 12-13
- feast.check / feast.check.out: the after B boot's check file
Replays: ref-replay.txt (retail), before-replay.txt, after-replay.txt, after2-replay.txt, ours-avoidable.txt. Raw windows: RAW-WINDOWS.md.

## Eternal Venom (DB2)

1290336: duration -1 (it never expires), CumulativeAura 99, periodic dummy every 1 s -> 1290480, effect 1 = 11 (overload 1303196:
50% of maximum health and an 8 s stun in raid finder). 1290480: 3351 per stack in both (WCL unmitigatedAmount, our debug line).
Stacks never refresh or fall off; they leave only through Ravenous Feast, the overload, or the end of the encounter.

## Stack replay (stack-seconds per player per minute from the first stack; max stacks per player)

| side | pull (instance) | stack-s/player-min | mean stacks per tick | max stacks median / max | Feast consumptions |
|---|---|---|---|---|---|
| retail vNkX#1 | - | 155.8 | 3.09 | 5 / 11 | 28 (one per player per Feast) |
| before | 1 (i1) | 121.3 | 2.62 | 5 / 8 | 48 |
| before | 2 (i2) | 127.7 | 2.90 | 5 / 10 | 63 |
| before | 3 (i3) | 107.9 | 2.43 | 5 / 10 | 58 |
| after A | 4 (i5) | 138.3 | 2.99 | 6 / 9 | 46 |
| after A | 5 (i4) | 153.2 | 3.42 | 6 / 10 | 46 |
| after A | 6 (i6) | 165.2 | 3.40 | 6 / 10 | 24 |
| after B | 9 (i9) | 195.4 | 4.17 | 9 / 10 | 33 |
| after B | 10 (i10) | 155.0 | 3.28 | 5 / 10 | 25 |
| after B | 11 (i11) | 142.5 | 2.77 | 5 / 10 | 21 |

## Cause

1. spell_ithraz_ravenous_feast_strike consumed a stack on every strike hit and never applied Feasted 1310096 ("Ravenous Feast
   does not consume Eternal Venom"). Retail: 74 strike hits, 27 Feasted applies + 47 refreshes, 28 consumptions.
2. EVENT_RAVENOUS_FEAST_STRIKE struck three random players 1.1 s apart: 11-25 distinct players per Feast. Retail (four stored
   kills) strikes the same group three times at +0, +2.0, +3.5 s, a tank in every group (union 7-16 players, 4-13 in all three).

## Sources of a stack (retail by the hit on the same player within 0.15 s; ours by the script's lines)

| source | avoidable | retail /pull | ours before (1-3) | ours after B (9-11) |
|---|---|---|---|---|
| Venomous Emergence 1308122 | no (all players) | 50 | 2 x 25 | 2 x 25 |
| Caustic Globule 1289201 | no (random player) | 26 | 26 | 26 |
| Stir the Depths wave 1292807 | yes | 38 | 69 / 88 / 83 | 157 / 63 / 64 |
| Corrosive Spit line 1293295 | yes | 13 | 5 / 4 / 4 | 18 / 5 / 4 |
| Caustic Deluge splash 1289994 | yes | 10 | 0 / 2 / 0 | 1 / 0 / 2 |
| late, no hit within 0.15 s (154-158 s: Vile Flood) | yes | 11 | Vile Flood 7 / 5 / 39 | 25 / 24 / 13 |

No source is missing; the unavoidable sources match exactly. Bots take more avoidable stacks than retail players (wave entries
2-4x, a quarter to a third of them re-entries within 1 s of the last one; retail 4 of 32), and fewer from Corrosive Spit and the splash.

Retail per player (ref-replay.txt): avoidable stacks do not follow damage (correlation 0.03 over the damage dealers; the top 7
average 2.29, the rest 3.00); melee 3.44, tanks 2.33, ranged 1.88, healers 1.60. Retail players do not take avoidable stacks to
keep casting; melee take more because the waves start at the centre near the bosses.

## Per pull (telemetry encounter N --ref; ratio = ours k/s / reference k/s)

| side | pull | kill s | raid k/s (ratio) | Eternal Venom tick 1290480 | overload 1303196 | Ravenous Feast 1290662 | deaths |
|---|---|---|---|---|---|---|---|
| before | 1 | 204.5 | 2682.2 (0.78) | 107.3/160.8 = 0.67 | 0/2.1 | 0.29 | 0 |
| before | 2 | 193.2 | 2839.4 (0.83) | 112.5/160.8 = 0.70 | 0/2.1 | 0.30 | 0 |
| before | 3 | 200.2 | 2740.1 (0.80) | 93.0/160.8 = 0.58 | 4.4/2.1 | 0.30 | 2 (1303196 at 3:06, 3:07) |
| after A | 4 | 192.3 | 2852.1 (0.83) | 114.8/160.8 = 0.71 | 2.4/2.1 | 0.32 | 0 |
| after A | 5 | 202.8 | 2704.5 (0.79) | 129.8/160.8 = 0.81 | 5.5/2.1 | 0.30 | 0 |
| after A | 6 | 196.4 | 2792.8 (0.82) | 139.8/160.8 = 0.87 | 0/2.1 | 0.31 | 0 |
| after B | 9 | 203.9 | 2689.7 (0.79) | 168.0/160.8 = 1.04 | 23.1/2.1 | 0.28 | 1 (1303196 at 3:04) |
| after B | 10 | 202.5 | 2708.7 (0.79) | 130.1/160.8 = 0.81 | 5.4/2.1 | 0.25 | 1 (1303196 at 2:59) |
| after B | 11 | 197.0 | 2785.1 (0.81) | 119.8/160.8 = 0.75 | 6.5/2.1 | 0.25 | 0 |

Median before / after B: tick 0.67 / 0.81 (worst 0.58 / 0.75). Nek'zali: 154.5, 146.2, 147.6, 141.8 s, raid 0.99-1.07, no deaths.
Overload deaths come after the reference's 160 s kill in both builds. Each is a bot that took 5-7 stacks within 1.5 s: Vile Flood
1294605 (pulls 9, 10) or repeated Stir the Depths wave entries (pull 3).
Ravenous Feast damage was 0.25-0.32 of the reference before the change too.
