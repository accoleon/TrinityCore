# Item 1712: The Twin Fangs per-hit losses, Demonology and Beast Mastery

Rosters: vNkXcCVTYx2p8BZD#1 (`3421-raid-finder-twin-fangs.stage`) and YrXcwT3CxzbGtPQg#6, three fresh raids per side
fighting at once; each wave's bots logged out (`park-*.stage`) before the next restart, so no stray re-pulls.
Before = bots c97df86ac2; after1 = 44cd0f4cc3 (Demonology); after2 = 084b739ea1 (+ Tyrant summon in the launch phase,
hunter pet cleave spot). Nek'zali `3470-raid-finder-nekzali.stage` suffixes k l on after2.

| side | pull | roster | kill s | deaths | raid k/s | ratio vs vNkX 3418 |
|---|---|---|---|---|---|---|
| before | 1 | vNkX g | 273.7 | 2 | 2030.6 | 0.59 |
| before | 2 | vNkX h | 265.2 | 0 | 2095.8 | 0.61 |
| before | 3 | YrXc g | 254.0 | 0 | 2188.1 | 0.64 |
| after1 | 4 | vNkX i | 271.5 | 0 | 2046.6 | 0.60 |
| after1 | 5 | vNkX j | 271.7 | 0 | 2045.7 | 0.60 |
| after1 | 6 | YrXc i | 253.9 | 0 | 2188.9 | 0.64 |
| after2 | 7 | vNkX k | 272.9 | 0 | 2036.4 | 0.60 |
| after2 | 8 | vNkX l | 299.8 | 5 | 1853.8 | 0.54 |
| after2 | 9 | YrXc k | 251.3 | 0 | 2211.8 | 0.65 |
| Nek'zali | 10 | k | 161.6 | 0 | 1975.8 | - |
| Nek'zali | 11 | l | 145.0 | 0 | 2130.8 | - |

Per ability (`demonology-hits.txt`, `spec_hits.py`; `wild-thrash-hits.txt`; retail from `wcl-ref events 3421 --ability`):

| ability | retail per hit | before | after | cause | fix |
|---|---|---|---|---|---|
| Fel Firebolt 104318 | 7.0 k mean, 5.1 k median; Hand of Gul'dan imps 3.6 k median, Imp Gang Boss imps (To Hell and Back) 9.3 k | 1.10 k, 4.0 k/s | 2.0-2.1 k, 8.1-9.2 k/s | imps at 100 % of the warlock's spell power; Imp Gang Boss 1250768, Infernal Rapidity 1263941, Hellbent Commander 1250897 not implemented | 44cd0f4cc3 |
| Burning Cleave 1264093 (Demonic Tyrant 250289) | 41.7 k median per target, 2 targets, 31 k/s | absent: both Tyrants summoned, single-target melee 12.8 k + 11.9 k, 2.9 k/s | 24.0-24.7 k per target, 5.1-5.4 k/s | Summon Demonic Tyrant summoned both variants; Antoran Armaments 1251000 (auto attack -> Burning Cleave) and Demonic Power 1276788 never applied | 44cd0f4cc3, 084b739ea1 |
| Wild Thrash 1264355 | 66.7 k per hit, 2.0 targets per volley, 14 volleys/min | 1.0 hits per cast, 27-56 k | 1.6 hits per cast, 71-81 k | the pet chased one twin; the 10 yd radius from the pet missed the other | 084b739ea1 |

Per spec k/s (`spec-ks.txt`, before 1-3 vs after2 7-9): Demonology 25.1 -> 31.7 (after1 35.6), Beast Mastery 144.0 -> 156.8.
Other specs move within pull-to-pull noise; pull 8 lost 5 players and runs 300 s.

Not fixed (Demonology): To Hell and Back 1281511 (Implosion summons Imp Gang Bosses with Unstable Soul 1281512, retail's
'Inner Demons/To Hell and Back' imps are half of retail Fel Firebolt hits at 2.6x per hit) and the rotation never casts
Implosion 196277 (retail 9 per kill); Isolated Implosion tier set (retail 2.1 M); Burning Cleave per hit still 0.58 of retail
(the Tyrant's weapon damage is its creature template's, no owner scaling); Hand of Gul'dan 21/min hits vs retail 16 casts/min.
Wild Thrash is cast 5.5/min vs retail 14/min.
