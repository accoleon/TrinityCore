# Item 1712: The Twin Fangs, Vile Flood and Death Grip

Per pull: `sqlite3 -readonly -header -column bots-events.sqlite < pulls.sql` (output `pulls.out`); telemetry against
vNkXcCVTYx2p8BZD#1: `telemetry-enc<N>.txt|json`; acceptance of the after2 boot: `after.check`.
Rosters: a/b/c, g/h/i, m/n/o = vNkX stage (no death knight); d/e/f, j/k/l, p/q/s = 9YMvchz32nfwg7qX-6 stage (Blood DK
Vlamae, the gripper). Raid finder, stage `finder 3316` + `cleared 3470`, six raids per wave in parallel.

| side | enc | roster | kill s | Vile Flood hits | players hit | Storm hits | deaths | Vile Flood deaths | grip on twin | raid k/s (ratio to vNkX 3418) |
|---|---|---|---|---|---|---|---|---|---|---|
| before 410dcb5963 | 1 | a | 261.5 | 100 | 14 | 8 | 1 | 0 | 0 | 2125.6 (0.62) |
| before | 2 | b | 264.9 | 198 | 21 | 6 | 3 | 3 | 0 | 2098.3 (0.61) |
| before | 3 | c | 259.9 | 241 | 17 | 2 | 0 | 0 | 0 | 2138.6 (0.63) |
| before | 4 | d | 201.6 | 179 | 16 | 7 | 3 | 1 | 1 | 2720.8 (0.80) |
| before | 5 | e | 200.4 | 133 | 15 | 9 | 1 | 0 | 1 | 2737.9 (0.80) |
| before | 6 | f | 199.2 | 102 | 8 | 9 | 1 | 1 | 1 | 2754.7 (0.81) |
| after1 357509b965 (rotating beam) | 7 | g | 271.0 | 23 | 7 | 3 | 0 | 0 | 0 | 2050.9 (0.60) |
| after1 | 8 | h | 275.3 | 43 | 14 | 6 | 0 | 0 | 0 | 2018.6 (0.59) |
| after1 | 9 | i | 267.5 | 73 | 15 | 4 | 0 | 0 | 0 | 2077.2 (0.61) |
| after1 | 10 | j | 221.9 | 77 | 13 | 3 | 1 | 1 | 2 | 2471.8 (0.72) |
| after1 | 11 | k | 231.7 | 93 | 18 | 1 | 1 | 0 | 2 | 2367.8 (0.69) |
| after1 | 12 | l | 228.9 | 128 | 22 | 4 | 2 | 1 | 2 | 2396.3 (0.70) |
| after2 81ea7f67fd (+ sweep shown to bots) | 13 | m | 283.2 | 33 | 13 | 0 | 1 | 0 | 0 | 1962.6 (0.57) |
| after2 | 14 | n | 270.8 | 30 | 12 | 3 | 2 | 1 | 0 | 2052.1 (0.60) |
| after2 | 15 | o | 265.7 | 57 | 15 | 8 | 0 | 0 | 0 | 2091.5 (0.61) |
| after2 | 16 | p | 222.9 | 16 | 2 | 5 | 0 | 0 | 2 | 2461.2 (0.72) |
| after2 | 17 | q | 234.8 | 21 | 7 | 10 | 1 | 0 | 2 | 2336.9 (0.68) |
| after2 | 18 | s | 223.8 | 0 | 0 | 3 | 0 | 0 | 0 | 2450.8 (0.72) |

Vile Flood players in the beam over the sweep (script line `Vile Flood ends: N player(s) in the line`): after1 4, 10,
13, 13, 16, 17; after2 1, 3, 4, 2, 1, 1. The before script logs only the first tick (13, 18, 16, 14, 9, 8 of 25).

## Retail Vile Flood, what was measured

- DB2: 1294293 is a 4 s cast (CastingTimeIndex 15), duration 14 s (DurationIndex 305), effect 1 the areatrigger aura
  42841 on the caster; 1294605 the damage over time (0.5 s period) and slow; 1293749 (instant) triggers 1294293. Journal
  section 35759. The spell text says "a frontal direction"; nothing in DB2 carries the turn.
- Warcraft Logs, mythic (`wcl-mythic-vile-flood-events.txt`): begincast at 136.0 s, applybuff 140.0 s on Vexhul and on
  a unit "Surge" (creature 265238), removebuff 154.0 s; second cast 291.0 s (155 s later). 1294605 is on a player for
  0.2-0.8 s: players cross the beam, they are not held in it.
- Raid finder video fHeIvIFODbA, minimap crops 640-662 s (`frames/mini.jpg`): a triangular platform ring around a
  triangular venom hole; the boss marker is in the hole at 656-658 s; the raid travels from the ring's top side
  (640-646 s) to its left side (652 s) to its bottom side (660 s), about half a turn around the centre in the beam's
  14 s. That is the source of the half turn (12.9 degrees/s); the beam width (60 degrees, 45 yd, the stored polygon of
  areatrigger 42841) is unchanged.
- Normal video VE5KyPRIoFY 1:15:28-1:15:45 (`frames/nrm-0*.jpg`): third-person tank camera at the rim; the angle per
  second cannot be read from it.
- Hole centre (605.0, 2.0): bot positions in the Twin Fangs pulls (an empty triangle from x 591 to 634, y -35 to 27)
  and the Hatchling of Vexhul spawns in the hole ((619.6, 3.4), (592.7, -12.8), (599.3, 12.6)).
- Energy: unit_class 4 (energy); 100 at 162.5 s matches the existing submerge time; refills from each emergence.
- Not measured: where Ithraz surfaces (kept at its spawn), whether Vexhul returns to its spawn after the flood
  (it does here), the globule tell's own spell (the 4 s cast is the tell; no separate spell found near 1294293).

## Death Grip

creature_template.CreatureImmunitiesId was 0 for every map 3004 boss; Nek'zali alone had script immunities
(`ApplyNekzaliCrowdControlImmunity`, grip included). Now -173 (TrinityCore's boss mechanic set, grip included,
interrupt not) on the 13 other boss entries. Death Grip 49576 and 49575 carry Mechanic 6 (grip). After: 10 peel Death
Grips at a twin (j, k, l, p, q: 2 each); no twin was found off its spawn point (`after.check` in after2; in after1
only Vexhul's own teleport home, logged in the tick before the move landed, which 81ea7f67fd waits out).
