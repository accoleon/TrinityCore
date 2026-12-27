# A member told off a spear's point at the north edge of the deck (Den of Nalorakk, map 2825)

Poison Spear Volley 1247030 (cast 1246986) of the Grizzled Warbringers 245146/245148. The server that played ran the sources of commit f64dca108e2 (built before the commit, so its banner reads
266f3a3dc641+; the later commits change tests and evidence only). `wave.stage`: 28 parties of log-22980036, +21, `readers/round.sh`; `readers/place.py` puts the Shaman and the healer on the edge before a cast.

## Cause of the refused steps (`tables/queries-before.txt`, binary 266f3a3dc641)
The member stands on the good navmesh, at its north edge (y -4851.6). The refused ends (4883.13 -4845.79, 4879.86 -4844.24, 4888.71 -4847.58; 4862.61 -4844.5) lie on parts of the navmesh that do not join
the deck: a path to them is incomplete from the member's place, from 3-12 yd round it and from 70 yd away. Steps south, west and east on the deck are complete paths. The search had 30 questions
(6 + 24) and put them all to spots on the far side, which the rings round the victim rank first.

## Cause of the fall (`tables/floors.txt`, `tables/chase-gap.txt`)
At x 4868.43 the deck stops at y -4851.5 and the stairs' landing starts at y -4849.0 (-54.15); between them the floor is -61.02 under water at -60.17. The Paladin of i1903xt stood at y -4849.22, 0.2 yd beside
the landing. `OnFloorSeam` finds that floor; it only guarded `hover`, not `water_hover`. A chase had carried it over the gap: an incomplete path of one polygon ends at the raw point.

The two defects have different sources. The refused spots' heights are right: -59.78 is the terrain at 4879.86 -4844.24, with no floor above it; at 4883.13 -4845.79 and 4862.61 -4844.5 the floor above (-53.87, -54.85) is refused as well.

## The wave (`tables/spears-w1.txt`, `places-w1.txt`, `counts-w1.txt`)
| | before: i1903xo, i1903xf (`spears-xo-xf.txt`) | wave |
|---|---|---|
| casts on the deck | 83, 83 | 133 |
| spears matched to a member | 343, 359 | 583 (81 not matched) |
| members struck by 1247030 | 1, 1 | 0 |
| `escape_too_far`, `no_spot` rows of the spear | 3, 4 | 0 |
| falls (`Travel.steer.fall`), members below the deck | - | 0, 0 |

Spears aimed at the staged places, the wave + the one-party plays: Shaman 4881.71 -4851.62 21 + 6, 4876 -4852 9 + 4; healer crack 4868.43 -4849.22 4 + 2, 4867.33 -4852.82 1 + 4. Least distance from the point as they landed: 5.4 yd.
42 hazard steers began at the crack, none was a fall.

248 of the 298 teleport calls of `place.py` returned an error in the wave (the console took 8 s a call), so the edge was tested less often than planned.
15 spears aimed at the crack (12 + 3) and 19 aimed at other places (17 + 2) are left out of `places-*.txt`: the member's place jumped during the cast. Those at the crack are `Group.floor.leave` (`closed_part`): the landing does not join the deck, and the framework teleports a member there back to its party.

Cost: one `EscapeGround::CutOff` 3.2-4.1 us on average (0.01-0.11 % of a core with 194 bots); a path question it saves (`escape_spot`) 22-26 us.
