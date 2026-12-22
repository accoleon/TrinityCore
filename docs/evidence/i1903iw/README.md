# i1903iw: the tank's survival, the members' arrival and the draw (Den of Nalorakk +24)

Second 0 is the tank's collapse to the stand of the first gather. Waves j to p: six +24 parties each, map cut to the reference's spawns, the route's gathers whole. All figures are counts of
single parties; one build gave 2 and 5 wipes of 6 before.

| wave | build | wiped | first death, s (`-` none to +90) | done to +20, M (median) | done to +60, M (median) | creatures that struck a member before 0 | Matriarch swings over 1.5M before Stagger to +60 | median yards of a member from the tank at 0 / second within 12 yd |
|---|---|---|---|---|---|---|---|---|
| f (i1903is) | before the merge | 5 of 6 | 6 50 37 - 34 1 | 118 | 249 | 2 3 1 5 1 2 | 43 | 24 / 4 |
| j | the merge | 4 of 6 | - 10 - 41 -3 45 | 114 | 261 | 1 1 2 0 4 0 | 2 | 28 / 3 |
| k | + walk share, stand 33 yd, peel, 2.5 s for threat, lone creature | 4 of 6 | 36 50 28 77 81 37 | 94 | 254 | 0 1 1 0 0 0 | 9 | 56 / 7 |
| l | + the walk by the trail's length | 6 of 6 | 54 -1 71 70 2 31 | 91 | 278 | 0 2 0 0 4 0 | 11 | 50 / 6.5 |
| m | + last Keg Smash kept, stragglers next, pack before the stand | 3 of 6 | 54 59 36 - - 62 | 96 | 303 | 0 0 1 0 0 0 | 6 | 52 / 6 |
| n | + own way to the stand | 3 of 6 | - - 38 43 61 63 | 123 | 291 | 0 0 1 0 0 1 | 3 | 19 / 2.5 |
| o | + ranged hold 20 yd (judged) | 2 of 6 | 45 65 - 39 36 60 | 109 | 295 | 0 1 0 0 0 1 | 4 | 24 / 4 |
| p | same build as o (judged) | 2 of 5 at the stand, and pe's tank died in the draw | - 53 - 40 37 | 116 | 272 | 1 1 0 2 1 | 6 | 23 / 5.5 |
| reference 26582959 | | 0 | - | 154 | 349 | 0 | up to 3.28M at +25 | |

Judged build: 4 wipes at the stand and one tank death in the draw in twelve parties, against 4 of 6 on the merge. Damage to +20 did not rise (o and p 109 and 116, merge 114). Waves o and p were not
wholly separate: the o parties were still in the world while p staged, since their removal waited on a copy of the event database that never finished.

The last column is `arrive.py`. The members reach the tank no earlier on the judged build than on the merge: the faster draw of waves k to m left them behind, and the later corrections win that back.

## 1. The tank, ours beside the reference (`tank-*.txt`, `swings` reader)

| | reference | ours |
|---|---|---|
| lowest health | 11 % at +27, lives | dies at +28 to +62 in wave f, +38 to +86 later |
| Stagger's share of a swing | 78 % | 78 % |
| Purifying Brew, Celestial Infusion, Keg Smash, Breath of Fire | | similar counts by 5 s |
| Fortifying Brew | about +29, at the low point, with a healing potion | wave f: -2 and -1 (two parties, before the stand), +20 at full health, +31 |
| enraged Matriarch | 3.28M at +25, then Touch of Death, Paralysis and Provoke at +30 to +34 | wave f 43 swings over 1.5M; merged build 2 to 11 a wave |
| maximum health | 1.465M to 1.245M (one curse) | jf to 0.37M, jd to 0.39M: a living Starvation Effigy curses every 6 s |
| control of the pack | none by the Brewmaster but Paralysis | Leg Sweep at +0 to +10 |
| Provoke | a Gatherer at -10.4, the Spirit at -2.2 | the draw's legs 1 and 4; and on the sessile Effigy, for nothing |

Not measured: the tanks of the other stored references (27700909, 27681167, 27596246; none is a Brewmaster), Shuffle uptime, trinkets, externals, Dampen Harm and Expel Harm beside the reference, and
kiting beyond the reference tank's drift of about 16 yd in the first 10 s.

## 2. The healer (`healer-idle-n.txt`, `razor-dive.txt`)

- The reference's healer heals 2.8 to 4.6M in 10 s, ours 1.0 to 5.4M (wave n), mostly 1.6 to 3. Gaps over 2.2 s between casts add up to 10.8 to 19.6 s of the first minute against 6.9 s.
- It dies first in the judged wipes: oe +36, od +39, pf +37, pd +40, each time to Razor Dive 1238439 (1.2 to 1.4M in 6 s) and Feast of Misery 1238725 (0.4 to 1.2M) in the same 6 s on 1.04M maximum health.
  Razor Dive's hits and size are the reference's (84 hits, median 230 thousand).
- nd: it stood in Rotten Ground 1297701 for 2.8M over the minute, 7 ticks, the last ones fatal, while 128 safe spots were refused because it stood 2.3 yd from its target.

## 3. Creatures the tank did not strike (`draw-*.txt`, `unstruck-*.txt`)

Drawn creatures that waited more than 2 s for the tank's first strike: merge 43 of 99, then 21 of 97, 19 of 102, 16 of 98, 14 of 91, judged 15 of 93 and 17 of 78.
The repeated case is the partner Gatherer of a Provoke draw (no threat but the healer's), because both Keg Smash charges went into the first pack within a second.

## 4. Causes and corrections, each its own commit

| cause | seen | correction |
|---|---|---|
| the members reach the tank late: they walk the tank's trail over the west packs (110 to 168 yd), are timed by the straight line, and stop at an undrawn pack beside the trail | median 28 yd at second 0 (j), 50 to 56 (k to m) | walk timed by the trail's length; own way where clear and shorter; a pack before the stand is drawn in passing |
| drawn creatures without the tank's threat | 43 of 99 (j) | Keg Smash on a lone creature not hit yet, last charge kept, up to 2.5 s for threat, stragglers before the next pack |
| the Effigy lives on | jd, jf | one dealer's walk costs one dealer's share; stand 33 yd from the summoner, not 40; no Provoke on a sessile creature |
| the healer held in ground | nd, nc | a member that fights at range may leave its target by 20 yd |

The 33 yd stand is not shown to help by itself: wave k's Effigies lived 11 to 36 s.

## 5. Wave b, ordinary map, the build's own gathers, four +24 parties

| | qa | qb | qc | qd |
|---|---|---|---|---|
| forces 134 reached (last death of the third gather), s from the keystone | wiped there, +397 to +425 | 443 | 433 | past it by 531 |
| deaths to then | 6 | 0 | 0 | 1 |

That forces 134 is route pull 12's end is inferred from its time (450 to 576 s in i1903ie), not read from the route.

## 6. Remaining

1. The healer's death at +36 to +40 to Razor Dive and Feast together: its own defensive and the party's group heals are not planned for that overlap.
2. pe: the tank fell from 76 % to dead in 5 s of the draw. No wall is spent above 35 % in the walk.
3. The healer's lost casts (Rotten Ground moves, dispels, holds).
4. The Effigy beside the unpulled Striker 11000545: neither the stack nor a dealer goes there.
