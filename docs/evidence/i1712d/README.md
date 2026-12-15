# Item 1712: The Twin Fangs tanks in melee range

Measure: `python3 tank_range.py <bots-events.sqlite> <Server.log> <suffixes>` (tanks Vlaetheik, Dalith of the vNkX
roster; lances = Concentrated Spittle 1295107 / Clotted Bolt 1295115 casts by victim from the Server.log ability
lines). Telemetry against vNkXcCVTYx2p8BZD#1: `telemetry-enc<N>.txt|json`.

| side | roster | enc | kill s | lance casts (log) | Spittle hits / k/s | Bolt hits / k/s | raid k/s (ref 3418) |
|---|---|---|---|---|---|---|---|
| before 60d0be6c02 | fa | 10 | 311.0 | 111 | 62 / 44.7 | 40 / 28.0 | 1972 |
| before | fc | 11 | 290.8 | 89 | 54 / 41.5 | 30 / 23.0 | 2031 |
| before | fb | 13 | 808.2 (10 deaths) | 254 | 4 / 0.9 | 5 / 1.9 | 697 |
| after3 03b6e9e0e8 | ga | 9 | 258.0 | 13 | 1 / 1.3 | 11 / 6.3 | 2172 |
| after3 | gb | 8 | 264.6 | 6 | 4 / 3.8 | 2 / 1.7 | 2118 |
| after3 | gc | 7 | 261.7 | 11 | 2 / 2.4 | 2 / 1.5 | 2157 |

Reference vNkX: Spittle 2 hits 2.3 k/s, Clotted Bolt 8 hits 18.3 k/s, kill 160.2 s. Intermediate waves: after1
(da/db/dc, enc 1-3) and after2 (ea/eb/ec, enc 4-6) in `tank-range-after1.txt`, `tank-range-after2.txt`.

Cause, from the i1712b rebased pulls (`/tmp`-free reads of the archived i1712b sqlite):
1. The victim of a twin was a tank standing elsewhere: the tank of the other twin (aj t=16-40 s: Vexhul's victim
   Vlamaeaj fought Ithraz from (663.7, 3.2), 34 yd from Vexhul) or a tank that left for a loose or Skull-marked Spawn
   of Vexhul / Hatchling (aj t=45-57, 120-142, 215-268 s). The tank threat pick kept a boss only for an encounter with a
   stand rule; the twins have none.
2. The cleave spot (the spot reaching both twins) never held while the twins stood in the venom: `SpotOffTargetFloor`
   compared each spot with the target's z (464.55, 3.85 yd under the platform at 468.4, step 2.0), so every spot was
   off the floor. It worked only when a Death Grip had pulled Ithraz onto the platform (rebased rosters af, ai, ak:
   every cleave stand had target Ithraz).
3. With the tanks at the cleave spot, a tank walking from its Stone Breaker point to the spot made the slam strike
   nobody; its knockback threw both tanks into the venom pit at z 444.8 (after2 roster ea, 20 Clotted Bolts after).
