# Den of Nalorakk: i2083a against ry

Limit 1920 s; every key is cut at 2000 s. A second counts as fight when a blow falls between the party and a creature it struck, gaps up to 5 s closed. Full rows: `report.json`.

## Totals

| key | set | finished | in time | median s | deaths | wipes | boss kills | median forces | median s: The Hoardmonger / Sentinel of Winter / Nalorakk | mean s: fight / draw / walk / wait / recover |
|---|---|---|---|---|---|---|---|---|---|---|
| +20 | i2083a | 1/1 | 1 | 1849 | 4 | 1 | 3 | 779 | 204 / 182 / 192 | 1627 / 31 / 92 / 39 / 0 |
| +20 | ry | 4/4 | 4 | 1713 | 6 | 0 | 12 | 790 | 189 / 184 / 187 | 1534 / 39 / 66 / 46 / 1 |
| +24 | i2083a | 0/1 | 0 | - | 5 | 1 | 2 | 629 | 268 / 303 / - | 1868 / 38 / 71 / 24 / 0 |
| +24 | ry | 0/4 | 0 | - | 18 | 3 | 7 | 639 | 269 / 300 / - | 1809 / 38 / 56 / 63 / 34 |

## Keys of i2083a

| key | level | result | deaths | wipes at s | bosses killed at s (fight s) | forces | where it stood |
|---|---|---|---|---|---|---|---|
| aa | +20 | 1849 s, in time | 4 | 866 | 412 (204) / 1277 (182) / 1789 (192) | 779/729 |  |
| ba | +24 | not timed, given up at 2000 s | 5 | 1192 | 598 (268) / 1774 (303) / not reached | 629/729 | stairs and causeway, pull 33 |

| set | level | keys |
|---|---|---|
| ry | +20 | aa 1672, 1 d; ab 1754, 2 d; ac 1628, 1 d; ad 1781, 2 d |
| ry | +24 | ba no, 680 forces, 2 d; bb no, 662 forces, 5 d, 1 w; bc no, 616 forces, 5 d, 1 w; bd no, 595 forces, 6 d, 1 w |

## Seconds per place, +20

Mean over the keys that finished the place (seconds out of combat; creatures alive; keys when not all).

| place | log +21 | log +24 | i2083a | ry |
|---|---|---|---|---|
| start | 18 (17; 0.0) | 15 (14; 0.0) | 11 (11; 0.0) | 11 (11; 0.0) |
| first gather | 97 (8; 9.7) | 103 (10; 8.7) | 92 (17; 7.8) | 121 (18; 6.7) |
| second gather | 86 (14; 6.2) | 78 (8; 5.0) | 65 (0; 4.9) | 91 (11; 4.8) |
| third gather | 40 (0; 5.3) | 42 (0; 5.0) | 39 (0; 8.7) | 74 (4; 6.5) |
| The Hoardmonger | 206 (0; 2.1) | 254 (0; 2.6) | 204 (0; 2.7) | 187 (0; 1.7) |
| walk to the valley | 21 (20; 0.0) | 14 (12; 0.1) | 20 (19; 0.1) | 19 (18; 0.1) |
| valley | 102 (13; 8.8) | 131 (11; 8.0) | 97 (13; 9.5) | 87 (14; 8.3) |
| snow field | 166 (12; 11.9) | 190 (0; 9.3) | 188 (0; 8.5) | 176 (4; 12.3) |
| ridge | 115 (0; 5.9) | 151 (0; 7.2) | 378 (36; 3.3) | 220 (5; 6.6) |
| Sentinel of Winter | 185 (0; 3.1) | 256 (0; 2.8) | 182 (0; 2.6) | 185 (0; 2.0) |
| walk to the stairs | 64 (63; 0.0) | 36 (35; 0.0) | 30 (30; 0.0) | 31 (30; 0.0) |
| stairs and causeway | 75 (0; 6.2) | 160 (8; 4.6) | 171 (36; 3.2) | 169 (38; 3.3) |
| Loa Speaker Nanea | 119 (23; 1.4) | 151 (12; 2.0) | 120 (0; 2.1) | 110 (0; 1.7) |
| Nalorakk | 182 (0; 2.2) | 243 (0; 3.0) | 191 (0; 2.5) | 205 (0; 2.1) |

Largest losses of i2083a against the +21 log: ridge +263 s (+36 s of it out of combat); stairs and causeway +96 s (+36 s of it out of combat); snow field +22 s (-12 s of it out of combat); Nalorakk +9 s (+0 s of it out of combat); Loa Speaker Nanea +1 s (-23 s of it out of combat).

## Damage and healing per second of the clock, +20

Every second counts, out of combat too. `gather`: from the place's first blow until 90 % of its most creatures stand in the fight; `stack`: from there to the next place. Each cell: seconds / most creatures / damage in millions / DPS in millions / effective HPS in millions, a mean of the keys that finished the place.

The whole key, DPS in millions: log 1.63; i2083a 1.33; ry 1.38.

| place | phase | log +21 | i2083a | ry | DPS i2083a / log |
|---|---|---|---|---|---|
| start | gather | 18 / 0 / 0 / 0.00 / - | 11 / 0 / 0 / 0.00 / 0.00 | 11 / 0 / 0 / 0.00 / 0.00 | - |
| first gather | gather | 19 / 19 / 4 / 0.22 / - | 20 / 14 / 7 / 0.37 / 0.13 | 35 / 13 / 51 / 1.47 / 0.07 | 1.70 |
| first gather | stack | 78 / 19 / 311 / 4.01 / - | 72 / 14 / 236 / 3.26 / 0.13 | 86 / 13 / 205 / 2.38 / 0.08 | 0.81 |
| second gather | gather | 24 / 13 / 10 / 0.42 / - | 13 / 10 / 16 / 1.26 / 0.07 | 12 / 10 / 14 / 1.18 / 0.05 | 3.04 |
| second gather | stack | 62 / 13 / 184 / 2.97 / - | 52 / 10 / 110 / 2.11 / 0.10 | 79 / 10 / 119 / 1.50 / 0.10 | 0.71 |
| third gather | gather | 17 / 6 / 2 / 0.11 / - | 15 / 11 / 2 / 0.13 / 0.01 | 20 / 10 / 4 / 0.22 / 0.05 | 1.18 |
| third gather | stack | 23 / 6 / 13 / 0.57 / - | 24 / 11 / 47 / 1.94 / 0.28 | 54 / 10 / 86 / 1.59 / 0.16 | 3.42 |
| The Hoardmonger | boss | 206 / 7 / 227 / 1.10 / - | 204 / 10 / 231 / 1.13 / 0.27 | 187 / 5 / 174 / 0.93 / 0.20 | 1.03 |
| walk to the valley | stack | 21 / 1 / 0 / 0.00 / - | 20 / 1 / 0 / 0.00 / 0.00 | 19 / 1 / 0 / 0.01 / 0.01 | 0.13 |
| valley | gather | 21 / 16 / 38 / 1.82 / - | 19 / 16 / 30 / 1.58 / 0.16 | 16 / 16 / 21 / 1.29 / 0.10 | 0.87 |
| valley | stack | 81 / 16 / 243 / 3.00 / - | 78 / 16 / 236 / 3.02 / 0.17 | 71 / 16 / 212 / 3.01 / 0.15 | 1.01 |
| snow field | gather | 64 / 24 / 117 / 1.82 / - | 19 / 17 / 23 / 1.24 / 0.04 | 62 / 21 / 134 / 2.15 / 0.20 | 0.68 |
| snow field | stack | 102 / 24 / 329 / 3.23 / - | 169 / 17 / 447 / 2.64 / 0.11 | 114 / 21 / 307 / 2.69 / 0.17 | 0.82 |
| ridge | gather | 36 / 13 / 81 / 2.24 / - | 58 / 9 / 123 / 2.12 / 0.12 | 46 / 15 / 53 / 1.17 / 0.19 | 0.95 |
| ridge | stack | 79 / 13 / 126 / 1.60 / - | 320 / 9 / 136 / 0.43 / 0.15 | 174 / 15 / 235 / 1.35 / 0.29 | 0.27 |
| Sentinel of Winter | boss | 185 / 8 / 261 / 1.41 / - | 182 / 7 / 207 / 1.14 / 0.06 | 185 / 6 / 188 / 1.02 / 0.07 | 0.80 |
| walk to the stairs | stack | 64 / 1 / 0 / 0.00 / - | 30 / 1 / 0 / 0.00 / 0.00 | 31 / 2 / 0 / 0.00 / 0.00 | 1.14 |
| stairs and causeway | gather | 7 / 10 / 3 / 0.49 / - | 103 / 10 / 155 / 1.50 / 0.12 | 103 / 10 / 172 / 1.67 / 0.13 | 3.10 |
| stairs and causeway | stack | 68 / 10 / 174 / 2.56 / - | 68 / 10 / 112 / 1.65 / 0.19 | 66 / 10 / 116 / 1.75 / 0.14 | 0.64 |
| Loa Speaker Nanea | gather | 114 / 5 / 58 / 0.51 / - | 103 / 5 / 49 / 0.48 / 0.04 | 89 / 5 / 46 / 0.51 / 0.06 | 0.94 |
| Loa Speaker Nanea | stack | 5 / 5 / 2 / 0.39 / - | 17 / 5 / 18 / 1.08 / 0.05 | 21 / 5 / 13 / 0.64 / 0.06 | 2.79 |
| Nalorakk | boss | 182 / 6 / 225 / 1.24 / - | 191 / 6 / 186 / 0.97 / 0.17 | 205 / 5 / 172 / 0.84 / 0.15 | 0.79 |

DPS per spec in thousands, log / i2083a (ratio):

| place | phase | DeathKnight-Blood | Paladin-Holy | Rogue-Subtlety | Shaman-Elemental | Warrior-Arms |
|---|---|---|---|---|---|---|
| start | gather | 0 / 2 (-) | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) |
| first gather | gather | 28 / 46 (1.64) | 4 / 21 (4.87) | 32 / 0 (-) | 20 / 241 (12.30) | 136 / 64 (0.47) |
| first gather | stack | 525 / 447 (0.85) | 192 / 238 (1.24) | 1338 / 886 (0.66) | 1023 / 822 (0.80) | 927 / 867 (0.93) |
| second gather | gather | 101 / 121 (1.19) | 13 / 74 (5.89) | 51 / 529 (10.31) | 26 / 243 (9.33) | 225 / 295 (1.32) |
| second gather | stack | 403 / 407 (1.01) | 96 / 215 (2.24) | 1071 / 552 (0.52) | 805 / 570 (0.71) | 598 / 371 (0.62) |
| third gather | gather | 113 / 19 (0.16) | 0 / 0 (-) | 0 / 0 (-) | 0 / 115 (-) | 0 / 0 (-) |
| third gather | stack | 101 / 276 (2.74) | 22 / 67 (3.07) | 56 / 410 (7.25) | 227 / 1005 (4.42) | 162 / 183 (1.13) |
| The Hoardmonger | boss | 166 / 179 (1.07) | 39 / 59 (1.52) | 366 / 332 (0.91) | 281 / 276 (0.98) | 248 / 285 (1.15) |
| walk to the valley | stack | 1 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) |
| valley | gather | 308 / 119 (0.39) | 0 / 87 (-) | 580 / 0 (-) | 575 / 980 (1.70) | 352 / 398 (1.13) |
| valley | stack | 380 / 460 (1.21) | 151 / 168 (1.11) | 1020 / 853 (0.84) | 765 / 731 (0.96) | 684 / 811 (1.19) |
| snow field | gather | 309 / 62 (0.20) | 63 / 38 (0.61) | 631 / 329 (0.52) | 323 / 601 (1.86) | 496 / 207 (0.42) |
| snow field | stack | 487 / 413 (0.85) | 256 / 179 (0.70) | 845 / 607 (0.72) | 891 / 788 (0.88) | 751 / 652 (0.87) |
| ridge | gather | 392 / 367 (0.94) | 52 / 135 (2.62) | 924 / 480 (0.52) | 416 / 537 (1.29) | 455 / 603 (1.33) |
| ridge | stack | 189 / 100 (0.53) | 58 / 33 (0.58) | 515 / 138 (0.27) | 498 / 100 (0.20) | 339 / 56 (0.16) |
| Sentinel of Winter | boss | 192 / 149 (0.78) | 93 / 87 (0.94) | 442 / 275 (0.62) | 323 / 337 (1.04) | 363 / 288 (0.79) |
| walk to the stairs | stack | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) | 1 / 1 (1.14) |
| stairs and causeway | gather | 167 / 204 (1.22) | 33 / 98 (2.92) | 50 / 384 (7.63) | 111 / 392 (3.53) | 124 / 428 (3.44) |
| stairs and causeway | stack | 317 / 277 (0.87) | 61 / 155 (2.54) | 1084 / 470 (0.43) | 584 / 399 (0.68) | 513 / 346 (0.68) |
| Loa Speaker Nanea | gather | 80 / 55 (0.69) | 39 / 54 (1.39) | 127 / 125 (0.98) | 102 / 117 (1.14) | 159 / 124 (0.78) |
| Loa Speaker Nanea | stack | 62 / 281 (4.51) | 0 / 193 (-) | 43 / 195 (4.56) | 98 / 262 (2.69) | 182 / 145 (0.79) |
| Nalorakk | boss | 168 / 154 (0.92) | 84 / 62 (0.74) | 372 / 283 (0.76) | 291 / 257 (0.88) | 324 / 218 (0.67) |

Seconds from the place's start until 25 % / 50 % / 75 % / 90 % of its damage is dealt / its last blow / the next place:

| place | log +21 | i2083a | ry |
|---|---|---|---|
| first gather | 28 / 38 / 53 / 66 / 88 / 97 | 35 / 44 / 53 / 61 / 92 / 92 | 37 / 51 / 81 / 91 / 121 / 121 |
| second gather | 29 / 39 / 53 / 61 / 71 / 86 | 19 / 31 / 40 / 45 / 65 / 65 | 22 / 35 / 47 / 70 / 91 / 91 |
| third gather | 23 / 32 / 37 / 38 / 40 / 40 | 25 / 31 / 35 / 37 / 39 / 39 | 35 / 44 / 52 / 57 / 72 / 74 |
| The Hoardmonger | 14 / 49 / 124 / 173 / 206 / 206 | 22 / 45 / 114 / 168 / 204 / 204 | 30 / 68 / 127 / 163 / 187 / 187 |
| valley | 25 / 40 / 61 / 75 / 88 / 102 | 29 / 43 / 60 / 72 / 97 / 97 | 24 / 34 / 48 / 59 / 84 / 87 |
| snow field | 64 / 78 / 99 / 115 / 153 / 166 | 51 / 90 / 145 / 165 / 188 / 188 | 53 / 76 / 114 / 138 / 171 / 176 |
| ridge | 29 / 40 / 55 / 70 / 115 / 115 | 34 / 62 / 175 / 353 / 378 / 378 | 45 / 84 / 133 / 175 / 216 / 220 |
| Sentinel of Winter | 19 / 45 / 108 / 159 / 185 / 185 | 20 / 62 / 126 / 165 / 182 / 182 | 33 / 71 / 123 / 160 / 185 / 185 |
| stairs and causeway | 16 / 28 / 42 / 52 / 75 / 75 | 30 / 97 / 112 / 126 / 155 / 171 | 35 / 97 / 114 / 128 / 151 / 169 |
| Loa Speaker Nanea | 19 / 39 / 67 / 77 / 119 / 119 | 27 / 49 / 105 / 116 / 120 / 120 | 25 / 44 / 82 / 99 / 110 / 110 |
| Nalorakk | 16 / 39 / 109 / 145 / 182 / 182 | 25 / 65 / 123 / 164 / 191 / 191 | 28 / 73 / 132 / 174 / 205 / 205 |

Seconds outside boss fights by creatures in the fight: share of the seconds / DPS in millions:

| creatures | log +21 | i2083a | ry |
|---|---|---|---|
| 0 | 17 % / 0.00 | 14 % / 0.00 | 14 % / 0.00 |
| 1 | 15 % / 0.46 | 13 % / 0.38 | 14 % / 0.50 |
| 2-3 | 10 % / 0.60 | 16 % / 0.56 | 13 % / 0.92 |
| 4-7 | 18 % / 1.30 | 36 % / 1.69 | 25 % / 1.79 |
| 8-11 | 17 % / 2.96 | 9 % / 2.38 | 17 % / 2.26 |
| 12+ | 22 % / 4.56 | 12 % / 3.97 | 17 % / 3.56 |

## Seconds per place, +24

Mean over the keys that finished the place (seconds out of combat; creatures alive; keys when not all).

| place | log +21 | log +24 | i2083a | ry |
|---|---|---|---|---|
| start | 18 (17; 0.0) | 15 (14; 0.0) | 11 (11; 0.0) | 11 (11; 0.0) |
| first gather | 97 (8; 9.7) | 103 (10; 8.7) | 122 (17; 7.4) | 140 (10; 7.9) |
| second gather | 86 (14; 6.2) | 78 (8; 5.0) | 83 (0; 5.6) | 141 (18; 4.3) |
| third gather | 40 (0; 5.3) | 42 (0; 5.0) | 114 (0; 5.8) | 211 (22; 3.6) |
| The Hoardmonger | 206 (0; 2.1) | 254 (0; 2.6) | 268 (0; 1.0) | 266 (0; 1.2) |
| walk to the valley | 21 (20; 0.0) | 14 (12; 0.1) | 26 (25; 0.0) | 26 (24; 0.0) |
| valley | 102 (13; 8.8) | 131 (11; 8.0) | 123 (17; 7.4) | 125 (15; 7.9) |
| snow field | 166 (12; 11.9) | 190 (0; 9.3) | 246 (0; 7.2) | 353 (32; 6.2) |
| ridge | 115 (0; 5.9) | 151 (0; 7.2) | 478 (10; 3.3) | 327 (28; 4.0) |
| Sentinel of Winter | 185 (0; 3.1) | 256 (0; 2.8) | 303 (0; 3.1) | 298 (0; 3.2; 3 keys) |
| walk to the stairs | 64 (63; 0.0) | 36 (35; 0.0) | 31 (30; 0.0) | 32 (32; 0.0; 2 keys) |
| stairs and causeway | 75 (0; 6.2) | 160 (8; 4.6) | - | - |
| Loa Speaker Nanea | 119 (23; 1.4) | 151 (12; 2.0) | - | - |
| Nalorakk | 182 (0; 2.2) | 243 (0; 3.0) | - | - |

Largest losses of i2083a against the +24 log: ridge +328 s (+10 s of it out of combat); third gather +72 s (+0 s of it out of combat); snow field +56 s (+0 s of it out of combat); Sentinel of Winter +47 s (+0 s of it out of combat); first gather +19 s (+7 s of it out of combat).

## Damage and healing per second of the clock, +24

Every second counts, out of combat too. `gather`: from the place's first blow until 90 % of its most creatures stand in the fight; `stack`: from there to the next place. Each cell: seconds / most creatures / damage in millions / DPS in millions / effective HPS in millions, a mean of the keys that finished the place.

The whole key, DPS in millions: log 1.81; i2083a 1.44; ry 1.47.

| place | phase | log +24 | i2083a | ry | DPS i2083a / log |
|---|---|---|---|---|---|
| start | gather | 15 / 0 / 0 / 0.00 / 0.00 | 11 / 0 / 0 / 0.00 / 0.00 | 11 / 0 / 0 / 0.00 / 0.00 | - |
| first gather | gather | 23 / 15 / 5 / 0.21 / 0.10 | 20 / 13 / 6 / 0.31 / 0.23 | 34 / 14 / 54 / 1.57 / 0.14 | 1.43 |
| first gather | stack | 80 / 15 / 352 / 4.39 / 0.27 | 102 / 13 / 349 / 3.42 / 0.14 | 106 / 14 / 307 / 2.91 / 0.25 | 0.78 |
| second gather | gather | 8 / 10 / 1 / 0.18 / 0.08 | 12 / 10 / 10 / 0.85 / 0.05 | 10 / 10 / 15 / 1.51 / 0.12 | 4.70 |
| second gather | stack | 70 / 10 / 184 / 2.63 / 0.13 | 71 / 10 / 180 / 2.53 / 0.17 | 131 / 10 / 196 / 1.49 / 0.18 | 0.96 |
| third gather | stack | 42 / 5 / 11 / 0.27 / 0.10 | 81 / 10 / 182 / 2.24 / 0.17 | 166 / 8 / 169 / 1.02 / 0.11 | 8.30 |
| The Hoardmonger | boss | 254 / 6 / 327 / 1.29 / 0.37 | 268 / 2 / 197 / 0.74 / 0.34 | 266 / 2 / 205 / 0.77 / 0.33 | 0.57 |
| walk to the valley | stack | 14 / 1 / 0 / 0.01 / 0.16 | 26 / 1 / 0 / 0.00 / 0.00 | 26 / 1 / 0 / 0.01 / 0.00 | 0.06 |
| valley | gather | 26 / 15 / 17 / 0.66 / 0.14 | 16 / 14 / 8 / 0.50 / 0.10 | 28 / 14 / 75 / 2.68 / 0.15 | 0.76 |
| valley | stack | 105 / 15 / 325 / 3.10 / 0.36 | 107 / 14 / 334 / 3.12 / 0.13 | 97 / 14 / 267 / 2.75 / 0.18 | 1.01 |
| snow field | gather | 35 / 16 / 21 / 0.60 / 0.16 | 30 / 14 / 59 / 1.97 / 0.08 | 44 / 14 / 93 / 2.13 / 0.15 | 3.28 |
| snow field | stack | 155 / 16 / 625 / 4.03 / 0.27 | 216 / 14 / 537 / 2.49 / 0.15 | 310 / 14 / 614 / 1.98 / 0.15 | 0.62 |
| ridge | gather | 21 / 16 / 27 / 1.28 / 0.14 | 7 / 9 / 13 / 1.83 / 0.09 | 28 / 12 / 55 / 2.00 / 0.19 | 1.43 |
| ridge | stack | 130 / 16 / 268 / 2.07 / 0.36 | 471 / 9 / 337 / 0.71 / 0.20 | 299 / 12 / 334 / 1.12 / 0.25 | 0.35 |
| Sentinel of Winter | boss | 256 / 9 / 368 / 1.44 / 0.14 | 303 / 8 / 362 / 1.20 / 0.14 | 298 / 8 / 361 / 1.21 / 0.13 | 0.83 |
| walk to the stairs | stack | 36 / 1 / 0 / 0.00 / 0.00 | 31 / 1 / 0 / 0.00 / 0.00 | 32 / 2 / 0 / 0.00 / 0.00 | 9.95 |
| stairs and causeway | gather | 100 / 9 / 209 / 2.09 / 0.40 | - | - | - |
| stairs and causeway | stack | 60 / 9 / 168 / 2.81 / 0.31 | - | - | - |
| Loa Speaker Nanea | gather | 134 / 5 / 85 / 0.64 / 0.18 | - | - | - |
| Loa Speaker Nanea | stack | 17 / 5 / 0 / 0.03 / 0.00 | - | - | - |
| Nalorakk | boss | 243 / 6 / 301 / 1.24 / 0.31 | - | - | - |

DPS per spec in thousands, log / i2083a (ratio):

| place | phase | DeathKnight-Blood | Paladin-Holy | Rogue-Subtlety | Shaman-Elemental | Warrior-Arms |
|---|---|---|---|---|---|---|
| start | gather | 0 / 2 (-) | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) |
| first gather | gather | 62 / 21 (0.33) | 7 / 6 (0.81) | 15 / 0 (-) | 32 / 256 (8.11) | 99 / 25 (0.25) |
| first gather | stack | 755 / 593 (0.79) | 287 / 259 (0.90) | 1247 / 832 (0.67) | 1099 / 944 (0.86) | 1006 / 792 (0.79) |
| second gather | gather | 95 / 196 (2.06) | 0 / 219 (-) | 15 / 0 (-) | 71 / 275 (3.89) | 0 / 160 (-) |
| second gather | stack | 507 / 329 (0.65) | 169 / 134 (0.79) | 667 / 736 (1.10) | 687 / 728 (1.06) | 598 / 599 (1.00) |
| third gather | stack | 71 / 384 (5.40) | 5 / 197 (41.26) | 11 / 589 (53.27) | 53 / 560 (10.57) | 130 / 511 (3.93) |
| The Hoardmonger | boss | 220 / 86 (0.39) | 53 / 42 (0.80) | 343 / 213 (0.62) | 289 / 187 (0.65) | 382 / 208 (0.54) |
| walk to the valley | stack | 1 / 0 (-) | 0 / 0 (-) | 7 / 0 (0.07) | 0 / 0 (-) | 0 / 0 (-) |
| valley | gather | 213 / 49 (0.23) | 5 / 81 (15.79) | 44 / 0 (-) | 186 / 196 (1.05) | 215 / 177 (0.82) |
| valley | stack | 455 / 495 (1.09) | 165 / 218 (1.32) | 882 / 815 (0.92) | 855 / 770 (0.90) | 741 / 823 (1.11) |
| snow field | gather | 79 / 211 (2.67) | 18 / 128 (7.28) | 197 / 463 (2.35) | 169 / 637 (3.77) | 138 / 530 (3.85) |
| snow field | stack | 677 / 383 (0.57) | 266 / 146 (0.55) | 1145 / 680 (0.59) | 1003 / 632 (0.63) | 941 / 648 (0.69) |
| ridge | gather | 197 / 69 (0.35) | 29 / 4 (0.13) | 368 / 579 (1.57) | 329 / 572 (1.74) | 358 / 610 (1.70) |
| ridge | stack | 399 / 142 (0.35) | 84 / 40 (0.48) | 537 / 174 (0.32) | 520 / 175 (0.34) | 530 / 184 (0.35) |
| Sentinel of Winter | boss | 249 / 177 (0.71) | 86 / 78 (0.90) | 425 / 291 (0.68) | 318 / 345 (1.08) | 359 / 305 (0.85) |
| walk to the stairs | stack | 0 / 1 (-) | 0 / 0 (-) | 0 / 1 (-) | 0 / 0 (-) | 0 / 0 (-) |

Seconds from the place's start until 25 % / 50 % / 75 % / 90 % of its damage is dealt / its last blow / the next place:

| place | log +24 | i2083a | ry |
|---|---|---|---|
| first gather | 34 / 43 / 60 / 74 / 91 / 103 | 37 / 49 / 65 / 81 / 122 / 122 | 43 / 61 / 84 / 100 / 140 / 140 |
| second gather | 19 / 29 / 45 / 54 / 78 / 78 | 22 / 36 / 53 / 67 / 83 / 83 | 23 / 45 / 70 / 98 / 141 / 141 |
| third gather | 19 / 33 / 38 / 40 / 42 / 42 | 45 / 55 / 77 / 91 / 114 / 114 | 36 / 79 / 113 / 147 / 192 / 211 |
| The Hoardmonger | 38 / 95 / 150 / 202 / 254 / 254 | 49 / 117 / 197 / 237 / 268 / 268 | 51 / 120 / 190 / 236 / 266 / 266 |
| valley | 35 / 51 / 81 / 99 / 131 / 131 | 27 / 43 / 64 / 81 / 105 / 123 | 30 / 49 / 75 / 92 / 121 / 125 |
| snow field | 56 / 78 / 142 / 163 / 190 / 190 | 51 / 102 / 179 / 228 / 246 / 246 | 86 / 157 / 249 / 291 / 348 / 353 |
| ridge | 35 / 51 / 73 / 97 / 151 / 151 | 32 / 68 / 143 / 190 / 478 / 478 | 47 / 79 / 160 / 226 / 327 / 327 |
| Sentinel of Winter | 16 / 52 / 148 / 212 / 256 / 256 | 33 / 89 / 194 / 263 / 303 / 303 | 44 / 93 / 190 / 254 / 298 / 298 |
| stairs and causeway | 37 / 95 / 113 / 127 / 160 / 160 | - | - |
| Loa Speaker Nanea | 29 / 53 / 80 / 102 / 151 / 151 | - | - |
| Nalorakk | 36 / 80 / 138 / 201 / 243 / 243 | - | - |

Seconds outside boss fights by creatures in the fight: share of the seconds / DPS in millions:

| creatures | log +24 | i2083a | ry |
|---|---|---|---|
| 0 | 10 % / 0.00 | 10 % / 0.00 | 14 % / 0.00 |
| 1 | 9 % / 0.47 | 12 % / 0.18 | 10 % / 0.52 |
| 2-3 | 13 % / 0.83 | 19 % / 0.67 | 21 % / 0.92 |
| 4-7 | 34 % / 1.71 | 35 % / 1.86 | 30 % / 1.96 |
| 8-11 | 23 % / 3.26 | 19 % / 2.97 | 17 % / 3.08 |
| 12+ | 12 % / 5.83 | 5 % / 5.15 | 8 % / 3.59 |

## Deaths

| key | s | member | group of deaths | place | alive | killing blow | lost in 8 s (of maximum health) | party | ready, not pressed |
|---|---|---|---|---|---|---|---|---|---|
| aa +20 | 816 | Paladin-Holy | starts | ridge | 6 | The Winter Squall 1309964, pull 28, in the gather | Glacial Revenant 1239871 x4 70 %, The Winter Squall 1309964 x4 57 % | - | Divine Shield |
| aa +20 | 860 | Warrior-Arms | starts, wipe | ridge | 4 | Avatar of Determination 1241464, pull 27, in the gather | Avatar of Determination 1241464 x4 64 %, Terra Rumbler 1296519 x4 38 % | - | - |
| aa +20 | 864 | Shaman-Elemental | follows, wipe | ridge | 3 | Avatar of Determination 1241464, pull 27, in the gather | Avatar of Determination 1241464 x5 61 %, Terra Rumbler 1296519 x4 32 % | - | - |
| aa +20 | 866 | Rogue-Subtlety | follows, wipe | ridge | 3 | Avatar of Determination 1241464, pull 27, in the gather | Avatar of Determination 1241464 x4 48 %, Terra Rumbler 1296519 x4 42 % | - | Stoneform |
| ba +24 | 1188 | Paladin-Holy | starts, wipe | ridge | 4 | Terra Rumbler 1296519, pull 27, in the gather | The Winter Squall 1309964 x4 102 %, Avatar of Determination 1241464 x2 46 % | - | Stoneform |
| ba +24 | 1192 | Rogue-Subtlety | follows, wipe | ridge | 3 | The Winter Squall 1309964, pull 28, outside the gather | Terra Rumbler 1296519 x4 55 %, The Winter Squall 1309964 x3 47 % | - | Stoneform |
| ba +24 | 1192 | Shaman-Elemental | follows, wipe | ridge | 3 | The Winter Squall 1309964, pull 28, outside the gather | The Winter Squall 1309964 x3 59 %, Terra Rumbler 1296519 x4 47 % | - | Stoneform |
| ba +24 | 1192 | Warrior-Arms | follows, wipe | ridge | 3 | The Winter Squall 1309964, pull 28, outside the gather | The Winter Squall 1309964 x3 66 %, Terra Rumbler 1296519 x4 51 % | - | - |
| ba +24 | 1198 | Rogue-Subtlety | follows | ridge | 3 | The Winter Squall 1309964, pull 28, outside the gather | Terra Rumbler 1296519 x3 40 %, The Winter Squall 1309964 x2 26 % | - | Stoneform |

Wipes:

| key | s | place | deaths in the 40 s before | first of them |
|---|---|---|---|---|
| aa +20 | 866 | ridge | 3 | Warrior-Arms at 860 s to Avatar of Determination 1241464 |
| ba +24 | 1192 | ridge | 4 | Paladin-Holy at 1188 s to Terra Rumbler 1296519 |

## Gathers

| key | set | gathers | median pack | packs of 8+ | largest | median draw s | forced | % of 5 s windows with 4+ / 8+ / 12+ struck |
|---|---|---|---|---|---|---|---|---|
| +20 | i2083a | 12 | 7.0 | 5 | 15 | 13.4 | 0 | 72 / 28 / 14 |
| +20 | ry | 50 | 10.0 | 28 | 28 | 11.8 | 0 | 73 / 42 / 22 |
| +24 | i2083a | 14 | 9.0 | 9 | 16 | 11.7 | 3 | 69 / 30 / 8 |
| +24 | ry | 50 | 8.0 | 21 | 13 | 9.6 | 11 | 68 / 32 / 10 |
| +21 | log | 16 (4 or more creatures) | - | - | - | - | - | 72 / 50 / 28 |
| +24 | log | 16 (4 or more creatures) | - | - | - | - | - | 75 / 42 / 15 |

The planner's death chance against the deaths of the gather:

| key | set | chance | gathers | expected with a death | with a death | deaths |
|---|---|---|---|---|---|---|
| +20 | i2083a | 0.00-0.05 | 3 | 0.1 | 0 | 0 |
| +20 | i2083a | 0.05-0.10 | 1 | 0.1 | 0 | 0 |
| +20 | i2083a | 0.10-0.15 | 3 | 0.4 | 0 | 0 |
| +20 | i2083a | 0.15-0.20 | 3 | 0.5 | 1 | 4 |
| +20 | i2083a | 0.20-0.25 | 1 | 0.2 | 0 | 0 |
| +20 | ry | 0.00-0.05 | 10 | 0.1 | 0 | 0 |
| +20 | ry | 0.10-0.15 | 14 | 1.8 | 0 | 0 |
| +20 | ry | 0.15-0.20 | 15 | 2.7 | 2 | 3 |
| +20 | ry | 0.20-0.25 | 5 | 1.1 | 0 | 0 |
| +24 | i2083a | 0.00-0.05 | 2 | 0.1 | 0 | 0 |
| +24 | i2083a | 0.05-0.10 | 5 | 0.4 | 0 | 0 |
| +24 | i2083a | 0.10-0.15 | 1 | 0.1 | 0 | 0 |
| +24 | i2083a | 0.15-0.20 | 2 | 0.4 | 0 | 0 |
| +24 | i2083a | 0.20-0.25 | 1 | 0.2 | 0 | 0 |
| +24 | i2083a | 0.32-0.40 | 2 | 0.7 | 1 | 5 |
| +24 | ry | 0.00-0.05 | 9 | 0.2 | 0 | 0 |
| +24 | ry | 0.05-0.10 | 10 | 0.8 | 0 | 0 |
| +24 | ry | 0.10-0.15 | 9 | 1.1 | 0 | 0 |
| +24 | ry | 0.15-0.20 | 8 | 1.5 | 1 | 5 |
| +24 | ry | 0.20-0.25 | 3 | 0.7 | 1 | 5 |
| +24 | ry | 0.25-0.32 | 5 | 1.3 | 0 | 0 |
| +24 | ry | 0.32-0.40 | 4 | 1.4 | 0 | 0 |

## Seconds out of combat

Mean per key.

| key | set | all | walk | draw | wait, no cause named | hold: walk | hold: healers | hold: pull | passage | patrol | gate use | hold: countdown | recover | server stall | shelter |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| +20 | i2083a | 162 | 92 | 31 | 27 | 7 | - | 3 | 2 | - | - | - | - | - | - |
| +20 | ry | 153 | 66 | 39 | 13 | 14 | - | 1 | 3 | - | 6 | 0 | 1 | 9 | - |
| +24 | i2083a | 133 | 71 | 38 | 9 | 5 | 5 | 1 | 3 | 1 | - | - | - | - | - |
| +24 | ry | 192 | 56 | 38 | 17 | 8 | 13 | 1 | 3 | 1 | 10 | 0 | 34 | 8 | 2 |

## mplus-compare

| key | set | points passed | failed | not measured |
|---|---|---|---|---|
| +20 | i2083a | 57 | 38 | 1 |
| +20 | ry | 81 | 44 | 0 |
| +24 | i2083a | 36 | 33 | 27 |
| +24 | ry | 60 | 30 | 27 |

Largest gaps of i2083a +20 (`compare-20/report.md`; the failed points: `accept-i2083a-20.txt`): tank incoming after mitigation /s 1.87; Stormbound Mystic interrupted share 0.00; Fractured Shivercore interrupted share 0.00; Warrior-Arms Mortal Strike cpm 0.28; DeathKnight-Blood Infliction of Sorrow cpm 0.00; tank health removed /s (pool ticks included) 2.26.

Largest gaps of i2083a +24 (`compare-24/report.md`; the failed points: `accept-i2083a-24.txt`): Stormbound Mystic interrupted share 0.00; Fractured Shivercore interrupted share 0.00; Warrior-Arms Mortal Strike cpm 0.33; DeathKnight-Blood Infliction of Sorrow cpm 0.00; Loa Speaker Nanea interrupted share 0.00; Rogue-Subtlety Shuriken Storm cpm 0.00.

## Sources

- i2083a: `/home/accoleon/wowmidnight-runtime/evidence/i2083a/bots-events.sqlite.zst` run 1, build c4423ab98ad4
- ry: `/home/accoleon/.claude-personal/jobs/25936b7b/tmp/i2083a/a/ry.sqlite` run 2, build 4f5b10b11c50
- log 22980036: +21, 1518 s, 3 deaths; key second = fight second -6.6
- log 26968381: +24, 1822 s, 0 deaths; key second = fight second -7.1
