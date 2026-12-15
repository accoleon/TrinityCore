# Item 1712: The Twin Fangs second-target hits, per ability

Rosters: vNkXcCVTYx2p8BZD#1 (`3421-raid-finder-twin-fangs.stage`, suffixes c d / e f) and YrXcwT3CxzbGtPQg#6
(`3421-raid-finder-twin-fangs-YrXcwT3CxzbGtPQg-6.stage`, suffix c / e), three fresh raids per side staged one after another
and fighting at once; Nek'zali `3470-raid-finder-nekzali.stage` suffixes e f on the after build.
Before = bots 806ad41490 (i1712f + i1712e landed); after = d74e1dbfbc (59c20e7ed8 Arcane Missiles + d74e1dbfbc cleave facing).

| side | pull | roster | kill s | deaths | raid k/s | ratio vs vNkX 3418 | ratio vs own reference |
|---|---|---|---|---|---|---|---|
| before | 6 | vNkX c | 261.0 | 1 | 2129.6 | 0.62 | 0.62 |
| before | 7 | vNkX d | 273.4 | 0 | 2032.8 | 0.59 | 0.59 |
| before | 8 | YrXc c | 252.0 | 1 | 2205.5 | 0.65 | 0.80 (YrXc 2742) |
| after | 11 | vNkX e | 265.8 | 0 | 2091.2 | 0.61 | 0.61 |
| after | 12 | vNkX f | 273.2 | 0 | 2034.6 | 0.60 | 0.60 |
| after | 13 | YrXc e | 240.5 | 0 | 2281.0 | 0.67 | 0.83 (YrXc 2742) |
| Nek'zali after | 14 | YrXc#1 e | 142.1 | 0 | 2174.0 | - | 1.06 (2042) |
| Nek'zali after | 15 | YrXc#1 f | 146.5 | 0 | 2109.2 | - | 1.03 (2042) |

Pulls 1-3 (`before-410dcb5963/`) ran on the slice's first base, before the rebase; pulls 4, 5, 9, 10 are the
first two raids re-pulling after a worldserver restart (left-over state, not counted).

Per ability, hits per volley (a volley = one source's events of the spell within 1 s; `hits.py`, `hits-before.txt`,
`hits-after.txt`; retail from `wcl-ref events 3421 --ability ...`, vNkX#1 and YrXc#6 both 2.0 for every ability below):

| ability | retail t/vol | before t/vol, k/s | after t/vol, k/s | cause | fix |
|---|---|---|---|---|---|
| Arcane Missiles 7268 | 2.0 (88 % of waves hit both twins, second at 0.51 of the first) | 1.26, 114.0 | 1.93, 119.8 | the splash (effect 1) was gated on legacy Aether Attunement 453600; the talent the bots (and retail) take is 1243307 "damages 2 additional targets at 50 %"; the victim also took the splash on top of effect 0 under Overpowered Missiles | 59c20e7ed8 |
| Crash Lightning 187874 / 195592 (120-degree cone) | 2.0 | 1.17 / 1.17, 20.0 | 1.68 / 1.67, 34.1 | the cleave spot sees the twins ~86-116 degrees apart and the bot faced its target, the other twin outside the cone | d74e1dbfbc |
| Cleave 845 (cone) | - | 1.25, 3.5 | 1.54, 3.8 | same | d74e1dbfbc |
| Wild Thrash 1264355 | 2.0 | 1.18, 2.6 | 1.21, 3.0 | pet at one twin (radius 10 from the pet); also cast 4x less often than retail | not fixed |
| Divine Storm, Divine Arbiter, Chain Lightning, Arcane Barrage | 2.0 | 1.79-1.97 | 1.80-1.99 | already hit both | - |

`am-ticks.txt`: Arcane Missiles waves before {1: 2021, 2: 589}, median alone 16.8 k, primary 49.4 k (the splash merged into it),
splash 14.9 k; after {2: 2194, 1: 454, 3+: 86}, primary 20.0 k, splash 9.3 k (retail 21.9 k / 11.2 k). Per mage 49.1 -> 51.9 k/s:
the correct splash on every wave replaces the double hit the victim took on Overpowered waves.
`spec-ks.txt`: Enhancement 92.2 -> 106.0 k/s (1.15), Arcane 159.3 -> 158.4, Arms 130.8 -> 133.5; the raid total moves within
pull-to-pull noise (vNkX 2081 -> 2063 k/s mean, YrXc 2206 -> 2281).

Remaining gaps the retail per-hit tables show (not second-target): Starfall 191037 7.7 k per hit vs retail 22.9 k;
Fel Firebolt 104318 1.2 k vs 60.9 k per target; Shatter 1246949 ~43 k per target-volley vs 124 k; Wild Thrash cast rate.
