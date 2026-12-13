# Raid finder Nek'zali: the Intermission (50% crossing to Stage Two)

All times in seconds; "cross" = Ritual of Awakening cast (1295124) at the 50% crossing.

## Retail (5 references, Warcraft Logs damage to Echo of Jawae per target instance, `retail.py` -> retail-echo-timeline.txt)

| reference | cross | Echoes join | Echo 1 dies | Echo 2 dies = Stage Two | Intermission | Echo 2 window | Amani |
|---|---|---|---|---|---|---|---|
| YrXcwT3CxzbGtPQg#1 | 42.5 | +10.6 | +47.3 | +78.7 | 78.7 | 31.4 | 6 |
| 4XywCMHbAdz9fcKr#15 | 72.8 | +10.6 | +45.7 | +79.3 | 79.3 | 33.6 | 12 |
| c8N64RMyFKbCwGJD#2 | 62.1 | +10.6 | +45.0 | +79.0 | 79.0 | 34.0 | 10 |
| vA1kCT6mPNJVq8yc#4 | 62.0 | +10.5 | +47.2 | +81.9 | 81.9 | 34.7 | 8 |
| T39wyHdYvPLpJMRG#43 | 63.3 | +10.6 | +50.3 | +87.0 | 87.0 | 36.7 | 18 (Intermission wave) |

Warcraft Logs phase 2 (Ritual of Awakening aura 1289683) = cross + 21.5 on all five. Retail Intermission 78.7-87.0
(median 79.3); Echo 1 dies cross+45.0-50.3; the second Echo takes its first hit 1-3.6 s after the first dies and dies
31-37 s later at 1.5-2.0 M/s with 21-24 sources; in T39w (wave in the Intermission) the Amani took 0.04-0.39 M/s.

## Take 9 (slice i1763t9, roster with 7 melee damage dealers)

Echoes join +12.0, Echo 1 dies +53.8 (4.6 s past the both-alive check at +49.2: the Intermission wave rose, 8 Amani),
Echo 2 window 56.8 s. Damage to the second Echo (take9-damage-by-target-5s.txt): 105-125 s 0.10-0.32 M/s, 125-155 s
0.6-1.3 M/s (first Echo 90-105 s: 1.8-2.2 M/s). Causes in the window (take9-echo2-track.txt, Bots events):
- the Soulcoil Well rim trap: melee walking from Echo 1 (y +49) to Echo 2 (y -49.5) stop at the well's rim (211, 9);
  the encounter melee stand walk (`EncounterMoveTo` -> `StandWalkDest` -> `NoGoDetourFor`) starts inside the grown
  disk, its way out is under a yard so the walk goes straight through the well, the hazard avoidance steps the bot
  back to the rim, repeat (Vehousork 109-150 s, 0 damage; 11 bots stepped out 37 times, take9-rim.txt);
- melee 13-20 yd from Echo 2 for 14-25 s after the Hungering Pyre soak ends (122.7 s) with the behind chase installed
  and not moving (Vlaeleln, Taekaeveik, Gigun, Nirelglek, Vaehel; stall.py: 15 samples). Not traced to a cause (lead:
  the behind spot of an Echo at the floor edge lies on the slope); not fixed;
- the Intermission Amani wave: 0.6-0.94 M/s on Amani 115-130 s.

## Fix

`NoGoDetourFor` (src/server/game/Bots/BotEncounter.cpp): a bot at the rim whose walk crosses the disk plans the rim
detour from the rim point instead of walking straight.

## Kills (default roster docs/reference/wcl/3470-raid-finder-nekzali.stage, three raids in parallel each)

| set | raid | members | Enhancement | kill | cross | Echo 1 (+cross) | Echo 2 window | Intermission | Stage Two | Amani | well step-outs |
|---|---|---|---|---|---|---|---|---|---|---|---|
| take 9 | i1 | 25 (other roster) | - | 227.7 | 50.5 | 53.8 | 56.8 | 110.6 | 66.6 | 18 | 37 |
| before | i4 | 23 | absent | 237.4 | 54.6 | 47.9 | 35.5 | 83.4 | 99.4 | 18 | 32 |
| before | i5 | 24 | 574k dps | 146.6 | 37.2 | 40.6 | 33.4 | 74.0 | 35.4 | 2 | 42 |
| before | i6 | 22 | absent | 277.8 | 76.3 | 50.0 | 54.0 | 104.0 | 97.5 | 24 | 30 |
| after | i1 | 25 | 479k dps | 162.0 | 45.1 | 46.9 | 27.2 | 74.1 | 42.8 | 12 | 0 |
| after | i2 | 25 | 534k dps | 150.8 | 37.9 | 37.0 | 36.3 | 73.3 | 39.6 | 6 | 0 |
| after | i3 | 25 | 487k dps | 167.0 | 44.9 | 38.0 | 28.7 | 66.7 | 55.4 | 12 | 0 |

Before median Intermission 83.4 s (74.0-104.0), after 73.3 s (66.7-74.1), retail 79.3 s (78.7-87.0). Kills before
146.6-277.8 s, after 150.8-167.0 s (reference 156.1 s, band 156.1-195.2 s).

Confounders (the sets are not like for like): the before staging lost members (the first attempt was torn down by
`Bot.Dungeon.QueueWithoutPlayer = 0` until `Bot.Raid.Enabled = 1`; the re-stage formed raids of 22-24) and the
Shaman-Enhancement bot was absent from before i4 and i6. Where present, the Enhancement bot deals 479-574k dps
(3.1-3.5x the reference spec, 4200-5000 casts/min, 24-27 % of the raid's damage): every after raid and before i5 carry
it, which is why their Intermission falls below retail. Only the well step-outs (30-42 -> 0) are a direct reading of
the fix.
