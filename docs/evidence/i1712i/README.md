# Item 1712: The Twin Fangs spec gaps - Demonology, Balance, Beast Mastery, Frost

Rosters: vNkXcCVTYx2p8BZD#1 (`3421-raid-finder-twin-fangs.stage`) and YrXcwT3CxzbGtPQg#6, three fresh raids per wave fighting
at once; each wave's bots logged out (`park-after*-bots.stage`) before the next restart. Before = i1712h's after2 wave
(pulls 7-9 of `../i1712h/`, bots 084b739ea1, the same code as this slice's base 033aa1a825; its telemetry is the i1712h
raw-window `bots-events.sqlite`). Retail per hit from `wcl-ref events 3421 --ability ...` (vNkX and YrXc).

Waves: 1 = fab2f1edfa + the Frost/Beast Mastery source of 66a20d06f3 (built from the tree before that commit); 2 = 361de8371c
(+ Starfall overlap, Starfall on two enemies, Implosion at 4 imps); 3 = ef1382075c (+ Wild Imp counter 296553, which
Implosion needs as its caster aura). Nek'zali `3470-raid-finder-nekzali.stage` on waves 2 and 3.

| side | pull | roster | kill s | deaths | raid k/s | ratio vs vNkX 3418 |
|---|---|---|---|---|---|---|
| before | i1712h 7 | vNkX k | 272.9 | 0 | 2036.4 | 0.60 |
| before | i1712h 8 | vNkX l | 299.8 | 5 | 1853.8 | 0.54 |
| before | i1712h 9 | YrXc k | 251.3 | 0 | 2211.8 | 0.65 |
| wave 1 | 1 | vNkX m | 286.5 | 0 | 1940.0 | 0.57 |
| wave 1 | 2 | vNkX n | 299.3 | 4 | 1856.7 | 0.54 |
| wave 1 | 3 | YrXc m | 277.5 | 3 | 2003.0 | 0.59 |
| wave 2 | 4 | vNkX p | 286.9 | 4 | 1937.3 | 0.57 |
| wave 2 | 5 | vNkX q | 274.1 | 1 | 2027.9 | 0.59 |
| wave 2 | 6 | YrXc p | 263.7 | 1 | 2107.3 | 0.62 |
| wave 3 | 9 | vNkX s | 312.4 | 3 | 1780.1 | 0.52 |
| wave 3 | 10 | vNkX t | 269.0 | 1 | 2066.2 | 0.60 |
| wave 3 | 11 | YrXc t | 266.9 | 1 | 2082.5 | 0.61 |
| Nek'zali | 7, 8 | p, q | 145.0, 143.7 | 0, 0 | 2130.4, 2149.6 | - |
| Nek'zali | 12, 13 | r, s | 151.0, 144.8 | 0, 0 | 2275.8, 2133.4 | - |

Per spec k/s: `spec-ks-wave2.txt`, `spec-ks-wave3.txt` (`xks.py`, before i1712h 7-9). Per ability: `spec-hits.txt` (`spec_hits.py`).

| ability | retail | before | after | cause | fix |
|---|---|---|---|---|---|
| Implosion 196277 | 9 casts per kill (3.4/min) | never cast (no script, no rule) | wave 3: 49 casts in 3 bot-pulls, 3.5/min per bot | no script; the rotation had no Implosion line; Implosion's caster aura Wild Imp 296553 was never applied | fab2f1edfa, 361de8371c, ef1382075c |
| Fel Firebolt 104318, To Hell and Back imps 143622 | 715 hits, 9.3 k median | absent | 387 hits/min per bot, 4.6 k per hit, 29.6 k/s | To Hell and Back 1281511, Unstable Soul 1281512 (jumps to 4 more targets), creature 143622 unscripted | fab2f1edfa |
| Isolated Implosion 1306077 | 13.2 k/s, 47.0 k mean | absent | 3.7-5.0 k/s, 34.6-35.7 k per hit | 12.1 class set 4pc not implemented | fab2f1edfa |
| Implosion damage 196278 | 5.2 k/s, 10.3 k mean | absent | absent: the explosions deal no damage (open) | - | - |
| Starfall 191037 | 9.0-19.3 k per hit, 15.7 casts/min | 6.7 k per hit, 18.8 hits/min, 2.1 k/s | 11.8 k per hit, 81.8 hits/min, 16.1 k/s (wave 2) | overlapping Starfalls did not stack their damage (SimulationCraft: damage x active Starfall stacks, each stack its own duration); rotation held Starfall to 3 enemies | 361de8371c |
| Wild Thrash 1264355 | 5.6 casts/min, 4-6 hits per cast (pet + Animal Companion + Nature's Ally) | pet only, 8.4 hits/min, 10.6 k/s | pet 6.2 + companion 8.9 hits/min, 18.7 k/s (wave 2) | the companion beasts did not thrash | 66a20d06f3 |
| Comet Storm 153596 | 3 Comet Storms per kill (one per Ray of Frost) | 165 casts per pull, 2131 hits, 115 k/s | 14.8 hits/min, 3.6 k/s; Ray of Frost 205021 now cast | talent 1247777's proc has no spell filter: Comet Storm! 1247778 applied at the first cast and never spent, replacing every Ray of Frost press | 66a20d06f3 |

Per spec k/s, before -> wave 3: Demonology 31.7 -> 62.5 (retail 248), Balance 122.1 -> 129.6 (wave 2 126.5; retail 207),
Beast Mastery 156.8 -> 153.5 (wave 2 158.1; retail 234), Frost 140.6 -> 70.7 (retail 149: Comet Storm was 82 % of the
bot's damage; the spell is now cast at retail's rate and the spec's real gap shows).
