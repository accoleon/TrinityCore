# Den of Nalorakk: wave against vj, ux

Limit 1920 s; every key is read to its end. A second counts as fight when a blow falls between the party and a creature it struck, gaps up to 5 s closed. Full rows: `report.json`.

**Server stalls** in wave: 54 (each party's counted) of 1.0 to 1.9 s, at seconds 19-25, 671, 1027-1035, 1083-1089, 1128-1129 of the keys' clocks, in 14 of 14 keys. 0 of 8 deaths come within 6 s after one: such a death may be the server's, not the play's.

**Server stalls** in vj: 63 (each party's counted) of 1.0 to 3.3 s, at seconds 530-567 of the keys' clocks, in 14 of 14 keys. 2 of 35 deaths come within 6 s after one: such a death may be the server's, not the play's.

**Server stalls** in ux: 27 (each party's counted) of 1.4 to 4.2 s, at seconds 733-739, 1224 of the keys' clocks, in 14 of 14 keys. 0 of 15 deaths come within 6 s after one: such a death may be the server's, not the play's.

**This comparison has server stalls** in wave, vj, ux: a difference between the sets can come from the server. The counts without the keys a stall touched stand under *Totals*.

- log 22980036: second 0 is the start of the key's timer, fight second 8.7 (the fight's 1481.7 s less the clear time's 1518.0 s without 45 s for deaths)

## The log each key is compared with

| set | keys | level | route | party | log | its party | specializations shared | why this one |
|---|---|---|---|---|---|---|---|---|
| wave | pa, pb, pc, pd, pe, pf, pg, ph, pi, pj, pk, pl, pm, pn | +21 | log-22980036 | DeathKnight-Blood, Paladin-Holy, Rogue-Subtlety, Shaman-Elemental, Warrior-Arms | 22980036: +21, 1518 s, 3 deaths | DeathKnight-Blood, Paladin-Holy, Rogue-Subtlety, Shaman-Elemental, Warrior-Arms | 5 of 5 | the log of route log-22980036 |
| vj | ja, jb, jc, jd, je, jf, jg, jh, ji, jj, jk, jl, jm, jn | +21 | log-22980036 | DeathKnight-Blood, Paladin-Holy, Rogue-Subtlety, Shaman-Elemental, Warrior-Arms | 22980036: +21, 1518 s, 3 deaths | DeathKnight-Blood, Paladin-Holy, Rogue-Subtlety, Shaman-Elemental, Warrior-Arms | 5 of 5 | the log of route log-22980036 |
| ux | ua, ub, uc, ud, ue, uf, ug, uh, ui, uj, uk, ul, um, un | +21 | log-22980036 | DeathKnight-Blood, Paladin-Holy, Rogue-Subtlety, Shaman-Elemental, Warrior-Arms | 22980036: +21, 1518 s, 3 deaths | DeathKnight-Blood, Paladin-Holy, Rogue-Subtlety, Shaman-Elemental, Warrior-Arms | 5 of 5 | the log of route log-22980036 |

## Totals

| key | set | finished | in time | median s | deaths | wipes | boss kills | median forces | median s: The Hoardmonger / Sentinel of Winter / Nalorakk | mean s: fight / draw / walk / wait / recover |
|---|---|---|---|---|---|---|---|---|---|---|
| +21 | wave | 14/14 | 14 | 1728 | 8 | 0 | 42 | 775 | 222 / 237 / 197 | 1549 / 51 / 74 / 52 / 10 |
| +21 | vj | 13/14 | 9 | 1752 | 35 | 5 | 41 | 775 | 225 / 204 / 192 | 1593 / 51 / 75 / 41 / 22 |
| +21 | ux | 13/14 | 13 | 1725 | 15 | 1 | 41 | 775 | 230 / 205 / 196 | 1538 / 51 / 76 / 48 / 11 |

### With and without the keys a server stall touched

| key | set | keys counted | keys | deaths | keys without a death | wipes | median s | median forces |
|---|---|---|---|---|---|---|---|---|
| +21 | wave | all | 14 | 8 | 8 | 0 | 1728 | 775 |
| +21 | wave | without a stall | 0 | 0 | 0 | 0 | - | - |
| +21 | vj | all | 14 | 35 | 6 | 5 | 1752 | 775 |
| +21 | vj | without a stall | 0 | 0 | 0 | 0 | - | - |
| +21 | ux | all | 14 | 15 | 7 | 1 | 1725 | 775 |
| +21 | ux | without a stall | 0 | 0 | 0 | 0 | - | - |

## Keys of wave

| key | level | result | deaths | wipes at s | bosses killed at s (fight s) | forces | longest without a fight (s) | where it stood | server stalls (count, longest, at s) |
|---|---|---|---|---|---|---|---|---|---|
| pa | +21 | 1885 s, in time | 1 | - | 535 (215) / 1327 (244) / 1870 (206) | 770/729 | 46 from 274, third gather (4248, -5232) |  | 4, up to 1.8 s, at 25, 1033-1035, 1089 |
| pb | +21 | 1845 s, in time | 2 | - | 602 (226) / 1269 (224) / 1815 (199) | 788/729 | 89 from 94, first gather (4244, -5126) |  | 3, up to 1.7 s, at 25, 1033-1035 |
| pc | +21 | 1716 s, in time | 0 | - | 512 (233) / 1184 (240) / 1716 (201) | 775/729 | 32 from 1184, walk to the stairs (4660, -4898) |  | 4, up to 1.8 s, at 19, 1027-1029, 1083 |
| pd | +21 | 1701 s, in time | 0 | - | 512 (199) / 1167 (239) / 1701 (186) | 775/729 | 37 from 1167, walk to the stairs (4656, -4902) |  | 4, up to 1.8 s, at 25, 1033-1035, 1089 |
| pe | +21 | 1691 s, in time | 2 | - | 493 (225) / 1118 (210) / 1661 (198) | 794/729 | 47 from 1118, walk to the stairs (4659, -4899) |  | 5, up to 1.8 s, at 25, 1033-1035, 1089 and 1 more times |
| pf | +21 | 1763 s, in time | 0 | - | 552 (221) / 1198 (239) / 1763 (193) | 775/729 | 36 from 295, third gather (4249, -5235) |  | 4, up to 1.8 s, at 25, 1033-1035, 1089 |
| pg | +21 | 1759 s, in time | 1 | - | 521 (224) / 1172 (248) / 1744 (210) | 800/729 | 33 from 1172, walk to the stairs (4658, -4900) |  | 4, up to 1.8 s, at 25, 1033-1035, 1089 |
| ph | +21 | 1714 s, in time | 0 | - | 462 (214) / 1204 (224) / 1714 (185) | 789/729 | 35 from 1204, walk to the stairs (4657, -4901) |  | 4, up to 1.8 s, at 25, 1033-1035, 1089 |
| pi | +21 | 1739 s, in time | 0 | - | 545 (219) / 1210 (238) / 1739 (196) | 775/729 | 35 from 290, third gather (4250, -5232) |  | 4, up to 1.8 s, at 25, 1033-1035, 1089 |
| pj | +21 | 1643 s, in time | 0 | - | 486 (232) / 1119 (210) / 1643 (185) | 769/729 | 39 from 1119, walk to the stairs (4664, -4894) |  | 5, up to 1.8 s, at 25, 1033-1035, 1089 and 1 more times |
| pk | +21 | 1693 s, in time | 1 | - | 472 (224) / 1137 (237) / 1678 (192) | 775/729 | 35 from 1137, walk to the stairs (4662, -4896) |  | 3, up to 1.8 s, at 25, 1034, 1089 |
| pl | +21 | 1858 s, in time | 0 | - | 536 (216) / 1326 (213) / 1858 (193) | 775/729 | 74 from 825, snow field (4476, -5418) |  | 4, up to 1.3 s, at 25, 671, 1033 and 1 more times |
| pm | +21 | 1741 s, in time | 1 | - | 545 (217) / 1190 (243) / 1726 (198) | 775/729 | 34 from 198, second gather (4261, -5185) |  | 3, up to 1.9 s, at 25, 1035, 1089 |
| pn | +21 | 1667 s, in time | 0 | - | 502 (233) / 1128 (209) / 1667 (201) | 770/729 | 36 from 1128, walk to the stairs (4658, -4900) |  | 3, up to 1.3 s, at 19, 1030, 1084 |

| set | level | keys |
|---|---|---|
| vj | +21 | ja 1659, 0 d, 5 server stalls; jb 1641, 0 d, 4 server stalls; jc 1760, 3 d, 4 server stalls; jd 1752, 1 d, 5 server stalls; je 2066, 6 d, 1 w, 5 server stalls; jf 1731, 0 d, 5 server stalls; jg 1695, 1 d, 4 server stalls; jh 2030, 6 d, 1 w, 4 server stalls; ji 1951, 6 d, 1 w, 5 server stalls; jj 1718, 0 d, 4 server stalls; jk 1632, 0 d, 4 server stalls; jl no, 788 forces, 6 d, 1 w, 4 server stalls; jm 1975, 6 d, 1 w, 4 server stalls; jn 1752, 0 d, 6 server stalls |
| ux | +21 | ua 1801, 1 d, 2 server stalls; ub no, 756 forces, 8 d, 1 w, 2 server stalls; uc 1676, 0 d, 2 server stalls; ud 1725, 0 d, 2 server stalls; ue 1673, 0 d, 2 server stalls; uf 1736, 0 d, 2 server stalls; ug 1686, 0 d, 2 server stalls; uh 1710, 1 d, 2 server stalls; ui 1728, 0 d, 2 server stalls; uj 1728, 1 d, 2 server stalls; uk 1829, 1 d, 2 server stalls; ul 1756, 1 d, 2 server stalls; um 1700, 2 d, 1 server stalls; un 1669, 0 d, 2 server stalls |

## Damage by place and part, +21

Party damage on creatures (pets with their owners) beside the log each key is compared with. `gather`: from the place's first blow until 90 % of its most creatures stand in the fight; `stack`: from there to the next place. Every second counts, out of combat too. A place a key finished is beside the log's own place; a place it has not finished (`to`: the second of its clock it is read to) is beside the same seconds from the log's own arrival there. `s lost`: of a finished place, our seconds less the log's; of one not finished, the damage we are short of over those seconds, at the log's DPS there. Creatures in the fight are the average over the part's seconds. The rows of a place and part are ordered by the seconds wave lost. `s behind`: the second a key is read to less the second its log had dealt as much.

| set | key | log | damage M, ours / log | DPS M, ours / log | to s | s behind |
|---|---|---|---|---|---|---|
| wave | pa | 22980036 | 2474 / 2407 | 1.32 / 1.29 | 1870 | - |
| wave | pb | 22980036 | 2604 / 2407 | 1.43 / 1.33 | 1815 | - |
| wave | pc | 22980036 | 2522 / 2407 | 1.47 / 1.40 | 1716 | - |
| wave | pd | 22980036 | 2523 / 2407 | 1.48 / 1.42 | 1701 | - |
| wave | pe | 22980036 | 2565 / 2407 | 1.54 / 1.45 | 1661 | - |
| wave | pf | 22980036 | 2522 / 2407 | 1.43 / 1.37 | 1763 | - |
| wave | pg | 22980036 | 2527 / 2407 | 1.45 / 1.38 | 1744 | - |
| wave | ph | 22980036 | 2508 / 2407 | 1.46 / 1.40 | 1714 | - |
| wave | pi | 22980036 | 2477 / 2407 | 1.42 / 1.38 | 1739 | - |
| wave | pj | 22980036 | 2443 / 2407 | 1.49 / 1.46 | 1643 | - |
| wave | pk | 22980036 | 2476 / 2407 | 1.48 / 1.43 | 1678 | - |
| wave | pl | 22980036 | 2524 / 2407 | 1.36 / 1.30 | 1858 | - |
| wave | pm | 22980036 | 2478 / 2407 | 1.44 / 1.40 | 1726 | - |
| wave | pn | 22980036 | 2517 / 2407 | 1.51 / 1.44 | 1667 | - |
| vj | ja | 22980036 | 2543 / 2407 | 1.53 / 1.45 | 1659 | - |
| vj | jb | 22980036 | 2460 / 2407 | 1.50 / 1.47 | 1641 | - |
| vj | jc | 22980036 | 2514 / 2407 | 1.47 / 1.40 | 1715 | - |
| vj | jd | 22980036 | 2510 / 2407 | 1.45 / 1.39 | 1737 | - |
| vj | je | 22980036 | 2632 / 2407 | 1.33 / 1.22 | 1976 | - |
| vj | jf | 22980036 | 2474 / 2407 | 1.43 / 1.39 | 1731 | - |
| vj | jg | 22980036 | 2495 / 2407 | 1.49 / 1.43 | 1680 | - |
| vj | jh | 22980036 | 2619 / 2407 | 1.35 / 1.24 | 1940 | - |
| vj | ji | 22980036 | 2589 / 2407 | 1.39 / 1.29 | 1861 | - |
| vj | jj | 22980036 | 2564 / 2407 | 1.49 / 1.40 | 1718 | - |
| vj | jk | 22980036 | 2514 / 2407 | 1.54 / 1.47 | 1632 | - |
| vj | jl | 22980036 | 2594 / 2407 | 1.29 / 1.20 | 2014 | - |
| vj | jm | 22980036 | 2594 / 2407 | 1.38 / 1.28 | 1885 | - |
| vj | jn | 22980036 | 2462 / 2407 | 1.41 / 1.37 | 1752 | - |
| ux | ua | 22980036 | 2512 / 2407 | 1.41 / 1.35 | 1786 | - |
| ux | ub | 22980036 | 2500 / 2407 | 1.37 / 1.32 | 1821 | - |
| ux | uc | 22980036 | 2470 / 2407 | 1.47 / 1.44 | 1676 | - |
| ux | ud | 22980036 | 2493 / 2407 | 1.45 / 1.40 | 1725 | - |
| ux | ue | 22980036 | 2513 / 2407 | 1.50 / 1.44 | 1673 | - |
| ux | uf | 22980036 | 2467 / 2407 | 1.42 / 1.39 | 1736 | - |
| ux | ug | 22980036 | 2516 / 2407 | 1.49 / 1.43 | 1686 | - |
| ux | uh | 22980036 | 2468 / 2407 | 1.46 / 1.42 | 1695 | - |
| ux | ui | 22980036 | 2559 / 2407 | 1.48 / 1.39 | 1728 | - |
| ux | uj | 22980036 | 2577 / 2407 | 1.50 / 1.41 | 1713 | - |
| ux | uk | 22980036 | 2564 / 2407 | 1.41 / 1.33 | 1814 | - |
| ux | ul | 22980036 | 2615 / 2407 | 1.50 / 1.38 | 1741 | - |
| ux | um | 22980036 | 2470 / 2407 | 1.48 / 1.44 | 1670 | - |
| ux | un | 22980036 | 2467 / 2407 | 1.48 / 1.44 | 1669 | - |

### beside log 22980036

| place | part | set | seconds, ours / log | damage M, ours / log | DPS M, ours / log | struck per s, ours / log | creatures in the fight, ours / log | killed, ours / log | enemy forces added, % of the need, ours / log | s lost |
|---|---|---|---|---|---|---|---|---|---|---|
| stairs and causeway | gather | wave | 87 / 7 | 125 / 3 | 1.44 / 0.49 | 3.6 / 8.1 | 3.6 / 7.0 | 12 / 0 | 6.3 / 0.0 | 80 |
|  |  | vj | 85 / 7 | 118 / 3 | 1.39 / 0.49 | 3.5 / 8.1 | 3.5 / 7.0 | 12 / 0 | 6.3 / 0.0 | 78 |
|  |  | ux | 92 / 7 | 128 / 3 | 1.39 / 0.49 | 3.6 / 8.1 | 3.5 / 7.0 | 12 / 0 | 6.6 / 0.0 | 85 |
| third gather | stack | wave | 77 / 23 | 62 / 13 | 0.80 / 0.57 | 4.3 / 6.1 | 4.7 / 6.0 | 3 / 0 | 1.3 / 0.0 | 54 |
|  |  | vj | 66 / 23 | 52 / 13 | 0.80 / 0.57 | 4.8 / 6.1 | 5.2 / 6.0 | 3 / 0 | 0.7 / 0.0 | 43 |
|  |  | ux | 34 / 23 | 26 / 13 | 0.77 / 0.57 | 5.5 / 6.1 | 5.9 / 6.0 | 1 / 0 | 0.1 / 0.0 | 11 |
| Sentinel of Winter | boss | wave | 230 / 185 | 254 / 261 | 1.11 / 1.41 | 2.6 / 3.1 | 2.7 / 3.1 | 13 / 12 | 5.5 / 5.5 | 45 |
|  |  | vj | 205 / 185 | 250 / 261 | 1.22 / 1.41 | 2.6 / 3.1 | 2.7 / 3.1 | 12 / 12 | 5.4 / 5.5 | 21 |
|  |  | ux | 207 / 185 | 252 / 261 | 1.22 / 1.41 | 2.7 / 3.1 | 2.7 / 3.1 | 12 / 12 | 5.4 / 5.5 | 22 |
| ridge | stack | wave | 121 / 79 | 164 / 126 | 1.36 / 1.60 | 5.5 / 5.1 | 6.0 / 5.5 | 17 / 17 | 15.1 / 15.5 | 42 |
|  |  | vj | 116 / 79 | 178 / 126 | 1.54 / 1.60 | 5.5 / 5.1 | 5.9 / 5.5 | 17 / 17 | 15.6 / 15.5 | 37 |
|  |  | ux | 123 / 79 | 160 / 126 | 1.32 / 1.60 | 5.1 / 5.1 | 5.6 / 5.5 | 19 / 17 | 15.6 / 15.5 | 44 |
| second gather | stack | wave | 92 / 62 | 197 / 184 | 2.17 / 2.97 | 6.5 / 6.2 | 6.6 / 6.2 | 16 / 14 | 10.6 / 9.7 | 30 |
|  |  | vj | 129 / 62 | 215 / 184 | 2.04 / 2.97 | 6.0 / 6.2 | 6.0 / 6.2 | 17 / 14 | 10.3 / 9.7 | 67 |
|  |  | ux | 111 / 62 | 200 / 184 | 1.94 / 2.97 | 5.7 / 6.2 | 5.8 / 6.2 | 16 / 14 | 9.9 / 9.7 | 49 |
| Loa Speaker Nanea | stack | wave | 28 / 5 | 12 / 2 | 0.52 / 0.39 | 4.3 / 5.4 | 4.9 / 5.0 | 0 / 0 | 0.0 / 0.0 | 23 |
|  |  | vj | 33 / 5 | 16 / 2 | 0.50 / 0.39 | 3.9 / 5.4 | 5.0 / 5.0 | 0 / 0 | 0.0 / 0.0 | 28 |
|  |  | ux | 35 / 5 | 14 / 2 | 0.42 / 0.39 | 3.9 / 5.4 | 4.8 / 5.0 | 0 / 0 | 0.3 / 0.0 | 30 |
| stairs and causeway | stack | wave | 86 / 68 | 168 / 174 | 1.96 / 2.56 | 5.1 / 5.9 | 5.2 / 6.1 | 15 / 13 | 11.7 / 8.2 | 19 |
|  |  | vj | 88 / 68 | 175 / 174 | 2.02 / 2.56 | 5.2 / 5.9 | 5.3 / 6.1 | 15 / 13 | 11.7 / 8.2 | 20 |
|  |  | ux | 83 / 68 | 172 / 174 | 2.08 / 2.56 | 5.3 / 5.9 | 5.4 / 6.1 | 15 / 13 | 11.7 / 8.2 | 15 |
| The Hoardmonger | boss | wave | 221 / 206 | 178 / 227 | 0.80 / 1.10 | 1.4 / 2.1 | 1.4 / 2.1 | 3 / 6 | 2.1 / 3.4 | 15 |
|  |  | vj | 247 / 206 | 197 / 227 | 0.82 / 1.10 | 1.5 / 2.1 | 1.5 / 2.1 | 3 / 6 | 2.7 / 3.4 | 41 |
|  |  | ux | 231 / 206 | 213 / 227 | 0.92 / 1.10 | 1.7 / 2.1 | 1.7 / 2.1 | 5 / 6 | 3.4 / 3.4 | 25 |
| Nalorakk | boss | wave | 196 / 182 | 210 / 225 | 1.08 / 1.24 | 2.3 / 2.2 | 2.3 / 2.2 | 5 / 5 | 3.9 / 4.0 | 14 |
|  |  | vj (13 keys) | 194 / 182 | 208 / 225 | 1.07 / 1.24 | 2.2 / 2.2 | 2.2 / 2.2 | 5 / 5 | 3.9 / 4.0 | 12 |
|  |  | vj (1 keys) | 107 to 2014 / 107 | 138 / 168 | 1.28 / 1.57 | 3.4 / 3.1 | 3.4 / 3.1 | 4 / 5 | 3.2 / 4.0 | 19 |
|  |  | ux (13 keys) | 197 / 182 | 208 / 225 | 1.05 / 1.24 | 2.2 / 2.2 | 2.2 / 2.2 | 5 / 5 | 3.7 / 4.0 | 16 |
|  |  | ux (1 keys) | 26 to 1821 / 26 | 78 / 86 | 3.01 / 3.34 | 5.7 / 6.0 | 5.7 / 6.0 | 2 / 0 | 1.4 / 0.0 | 3 |
| snow field | stack | wave | 111 / 102 | 330 / 329 | 3.15 / 3.23 | 8.6 / 10.8 | 8.7 / 10.8 | 26 / 31 | 19.8 / 19.8 | 9 |
|  |  | vj | 104 / 102 | 336 / 329 | 3.31 / 3.23 | 9.6 / 10.8 | 9.8 / 10.8 | 27 / 31 | 19.8 / 19.8 | 2 |
|  |  | ux | 129 / 102 | 353 / 329 | 2.98 / 3.23 | 8.9 / 10.8 | 9.3 / 10.8 | 28 / 31 | 20.0 / 19.8 | 27 |
| first gather | gather | wave | 21 / 18 | 6 / 3 | 0.27 / 0.18 | 7.3 / 5.9 | 7.5 / 5.6 | 1 / 0 | 0.0 / 0.0 | 3 |
|  |  | vj | 23 / 18 | 7 / 3 | 0.29 / 0.18 | 7.5 / 5.9 | 7.7 / 5.6 | 1 / 0 | 0.0 / 0.0 | 5 |
|  |  | ux | 23 / 18 | 9 / 3 | 0.35 / 0.18 | 7.6 / 5.9 | 7.8 / 5.6 | 1 / 0 | 0.0 / 0.0 | 5 |
| valley | gather | wave | 22 / 21 | 10 / 38 | 0.43 / 1.82 | 6.9 / 8.5 | 6.8 / 8.0 | 0 / 0 | 0.0 / 0.0 | 1 |
|  |  | vj | 22 / 21 | 3 / 38 | 0.15 / 1.82 | 6.3 / 8.5 | 7.2 / 8.0 | 0 / 0 | 0.0 / 0.0 | 1 |
|  |  | ux | 21 / 21 | 9 / 38 | 0.42 / 1.82 | 7.0 / 8.5 | 7.0 / 8.0 | 0 / 0 | 0.0 / 0.0 | 0 |
| valley | stack | wave | 80 / 81 | 293 / 243 | 3.68 / 3.00 | 10.7 / 9.0 | 10.8 / 9.0 | 17 / 17 | 11.1 / 11.1 | -1 |
|  |  | vj | 120 / 81 | 315 / 243 | 2.95 / 3.00 | 9.7 / 9.0 | 10.1 / 9.0 | 17 / 17 | 11.1 / 11.1 | 39 |
|  |  | ux | 87 / 81 | 297 / 243 | 3.46 / 3.00 | 10.7 / 9.0 | 10.8 / 9.0 | 17 / 17 | 11.1 / 11.1 | 6 |
| second gather | gather | wave | 23 / 24 | 15 / 10 | 0.64 / 0.42 | 7.2 / 6.9 | 7.1 / 6.5 | 4 / 0 | 1.0 / 0.0 | -1 |
|  |  | vj | 25 / 24 | 15 / 10 | 0.59 / 0.42 | 7.3 / 6.9 | 7.4 / 6.5 | 4 / 0 | 0.8 / 0.0 | 1 |
|  |  | ux | 25 / 24 | 19 / 10 | 0.69 / 0.42 | 6.6 / 6.9 | 6.7 / 6.5 | 4 / 0 | 1.1 / 0.0 | 1 |
| walk to the valley | stack | wave | 20 / 21 | 0 / 0 | 0.01 / 0.00 | 0.2 / 0.1 | 0.1 / 0.0 | 1 / 1 | 0.0 / 0.0 | -1 |
|  |  | vj | 23 / 21 | 0 / 0 | 0.01 / 0.00 | 0.2 / 0.1 | 0.2 / 0.0 | 1 / 1 | 0.0 / 0.0 | 1 |
|  |  | ux | 24 / 21 | 0 / 0 | 0.00 / 0.00 | 0.2 / 0.1 | 0.1 / 0.0 | 1 / 1 | 0.0 / 0.0 | 3 |
| start | gather | wave | 14 / 16 | 0 / 0 | 0.00 / 0.00 | 0.1 / 0.0 | 0.0 / 0.0 | 0 / 0 | 0.0 / 0.0 | -1 |
|  |  | vj | 14 / 16 | 0 / 0 | 0.00 / 0.00 | 0.1 / 0.0 | 0.0 / 0.0 | 0 / 0 | 0.0 / 0.0 | -1 |
|  |  | ux | 14 / 16 | 0 / 0 | 0.00 / 0.00 | 0.1 / 0.0 | 0.0 / 0.0 | 0 / 0 | 0.0 / 0.0 | -1 |
| snow field | gather | wave | 61 / 64 | 89 / 117 | 1.46 / 1.82 | 12.0 / 13.2 | 12.3 / 13.6 | 3 / 4 | 0.0 / 0.0 | -3 |
|  |  | vj | 60 / 64 | 82 / 117 | 1.33 / 1.82 | 12.2 / 13.2 | 12.7 / 13.6 | 3 / 4 | 0.0 / 0.0 | -4 |
|  |  | ux | 59 / 64 | 70 / 117 | 1.19 / 1.82 | 12.4 / 13.2 | 12.8 / 13.6 | 2 / 4 | 0.0 / 0.0 | -5 |
| ridge | gather | wave | 32 / 36 | 35 / 81 | 0.88 / 2.24 | 5.2 / 6.9 | 5.2 / 6.7 | 1 / 2 | 0.4 / 0.0 | -4 |
|  |  | vj | 23 / 36 | 19 / 81 | 0.64 / 2.24 | 5.2 / 6.9 | 5.2 / 6.7 | 0 / 2 | 0.0 / 0.0 | -13 |
|  |  | ux | 38 / 36 | 38 / 81 | 0.90 / 2.24 | 5.0 / 6.9 | 5.1 / 6.7 | 0 / 2 | 0.0 / 0.0 | 2 |
| Loa Speaker Nanea | gather | wave | 106 / 114 | 53 / 58 | 0.51 / 0.51 | 1.5 / 1.1 | 1.5 / 1.3 | 7 / 8 | 4.8 / 8.2 | -8 |
|  |  | vj | 104 / 114 | 53 / 58 | 0.51 / 0.51 | 1.4 / 1.1 | 1.5 / 1.3 | 7 / 8 | 4.8 / 8.2 | -10 |
|  |  | ux | 97 / 114 | 49 / 58 | 0.51 / 0.51 | 1.4 / 1.1 | 1.4 / 1.3 | 6 / 8 | 4.5 / 8.2 | -17 |
| first gather | stack | wave | 68 / 79 | 308 / 312 | 4.85 / 3.97 | 12.1 / 10.6 | 12.4 / 10.6 | 18 / 19 | 13.3 / 14.5 | -11 |
|  |  | vj | 67 / 79 | 307 / 312 | 4.75 / 3.97 | 12.0 / 10.6 | 12.2 / 10.6 | 18 / 19 | 13.5 / 14.5 | -12 |
|  |  | ux | 66 / 79 | 306 / 312 | 4.80 / 3.97 | 12.1 / 10.6 | 12.3 / 10.6 | 18 / 19 | 13.4 / 14.5 | -13 |
| third gather | gather | wave | 3 / 17 | 0 / 2 | 0.03 / 0.11 | 4.2 / 4.1 | 3.9 / 4.3 | 0 / 0 | 0.0 / 0.0 | -14 |
|  |  | vj | 4 / 17 | 0 / 2 | 0.02 / 0.11 | 3.8 / 4.1 | 3.7 / 4.3 | 0 / 0 | 0.0 / 0.0 | -14 |
|  |  | ux | 6 / 17 | 1 / 2 | 0.06 / 0.11 | 4.0 / 4.1 | 3.9 / 4.3 | 0 / 0 | 0.0 / 0.0 | -11 |
| walk to the stairs | stack | wave | 36 / 64 | 0 / 0 | 0.00 / 0.00 | 0.0 / 0.0 | 0.0 / 0.0 | 2 / 1 | 0.0 / 0.0 | -28 |
|  |  | vj | 34 / 64 | 0 / 0 | 0.00 / 0.00 | 0.0 / 0.0 | 0.0 / 0.0 | 2 / 1 | 0.0 / 0.0 | -30 |
|  |  | ux | 34 / 64 | 0 / 0 | 0.00 / 0.00 | 0.0 / 0.0 | 0.0 / 0.0 | 1 / 1 | 0.0 / 0.0 | -30 |
| walk to the valley | gather | vj (1 keys) | 13 / - | 0 / - | 0.00 / - | 0.1 / - | 0.1 / - | 1 / - | 0.0 / - | - |

The 3 largest losses of each key:

| key | place | part | s of the clock | we struck (spawn, M) | the log struck (M) | the tank's walk | stands and waits |
|---|---|---|---|---|---|---|---|
| pa | third gather | stack | 194-320 | Territorial Matriarch 11000551 24, Thornclaw Gatherer 11000564 20, Thornclaw Gatherer 11000562 20 | Earthwhisper Tender 4, Curious Yearling 4, Thornclaw Gatherer 3 | 133 yd, third gather (4288,-5176) to third gather (4248,-5232), 5 yd of an off-route stretch | gather_stand 61 s; reason none 33 s; gather 5 s |
| pi | third gather | stack | 202-325 | Territorial Matriarch 11000551 24, Thornclaw Gatherer 11000562 20, Thornclaw Gatherer 11000564 20 | Earthwhisper Tender 4, Curious Yearling 4, Thornclaw Gatherer 3 | 109 yd, third gather (4277,-5179) to third gather (4250,-5232) | gather_stand 61 s; reason none 29 s; gather 7 s |
| pf | third gather | stack | 209-331 | Territorial Matriarch 11000551 23, Thornclaw Gatherer 11000562 20, Thornclaw Gatherer 11000564 20 | Earthwhisper Tender 4, Curious Yearling 4, Thornclaw Gatherer 3 | 133 yd, third gather (4273,-5174) to third gather (4248,-5231), 18 yd of an off-route stretch | gather_stand 62 s; reason none 27 s; walk 7 s |
| pl | third gather | stack | 205-320 | Territorial Matriarch 11000551 23, Thornclaw Gatherer 11000564 20, Thornclaw Gatherer 11000562 20 | Earthwhisper Tender 4, Curious Yearling 4, Thornclaw Gatherer 3 | 155 yd, third gather (4288,-5176) to third gather (4247,-5232), 30 yd of an off-route stretch | gather_stand 50 s; reason none 30 s; gather 5 s |
| pd | third gather | stack | 199-313 | Territorial Matriarch 11000551 23, Thornclaw Gatherer 11000564 20, Thornclaw Gatherer 11000562 20 | Earthwhisper Tender 4, Curious Yearling 4, Thornclaw Gatherer 3 | 115 yd, third gather (4278,-5179) to third gather (4248,-5232) | gather_stand 49 s; reason none 27 s; gather 7 s |
| pb | stairs and causeway | gather | 1302-1399 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000642 20, Ruthless Totemcaller 11000644 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 307 yd, stairs and causeway (4664,-4895) to stairs and causeway (4862,-4853) | gather_stand 39 s; passage 6 s; gather 3 s; approach blocked Ruthless Totemcaller 12197006 |
| ph | snow field | stack | 642-832 | Avatar of Determination 12195065 38, Frigid Mauler 12195092 21, Frigid Mauler 12195091 21 | Frostfang 134, Frigid Mauler 72, Avatar of Determination 36 | 424 yd, snow field (4478,-5536) to snow field (4486,-5438) | gather_stand 107 s; healer hold 68 s (Mabredaph 91% mana); shelter 17 s; approach blocked Glacial Revenant 12195067 |
| pl | ridge | stack | 948-1113 | Avatar of Determination 12195086 40, The Winter Squall 12195087 20, Glacial Revenant 12195085 19 | Frigid Mauler 35, Avatar of Determination 31, Terra Rumbler 20 | 460 yd, ridge (4519,-5302) to ridge (4565,-5243) | healer hold 165 s (Mabredapl 100% mana); gather_stand 87 s; gather 8 s |
| ph | stairs and causeway | gather | 1240-1331 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000642 20, Ruthless Totemcaller 11000644 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 309 yd, stairs and causeway (4660,-4898) to stairs and causeway (4868,-4856) | healer hold 91 s (Mabredaph 91% mana); gather_stand 40 s; passage 4 s; approach blocked Ruthless Totemcaller 12197006 |
| pg | stairs and causeway | gather | 1206-1296 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000644 20, Ruthless Totemcaller 11000642 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 312 yd, stairs and causeway (4660,-4898) to stairs and causeway (4871,-4858) | gather_stand 34 s; passage 5 s; gather 4 s; approach blocked Ruthless Totemcaller 12197006 |
| pj | stairs and causeway | gather | 1158-1248 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000642 20, Ruthless Totemcaller 11000644 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 293 yd, stairs and causeway (4664,-4894) to stairs and causeway (4863,-4858) | gather_stand 41 s; passage 6 s; gather 1 s; approach blocked Ruthless Totemcaller 12197006 |
| pi | stairs and causeway | gather | 1246-1335 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000644 20, Ruthless Totemcaller 11000642 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 350 yd, stairs and causeway (4662,-4897) to stairs and causeway (4874,-4858) | gather_stand 26 s; passage 4 s; gather 2 s; approach blocked Ruthless Totemcaller 12197006 |
| pl | stairs and causeway | gather | 1358-1447 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000642 20, Ruthless Totemcaller 11000644 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 279 yd, stairs and causeway (4663,-4895) to stairs and causeway (4866,-4857) | healer hold 89 s (Mabredapl 100% mana); gather_stand 41 s; passage 4 s; approach blocked Ruthless Totemcaller 12197006 |
| pf | stairs and causeway | gather | 1235-1322 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000642 20, Ruthless Totemcaller 11000644 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 339 yd, stairs and causeway (4663,-4897) to stairs and causeway (4885,-4859) | gather_stand 29 s; passage 5 s; gather 3 s; approach blocked Ruthless Totemcaller 12197006 |
| pc | stairs and causeway | gather | 1216-1302 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000642 20, Ruthless Totemcaller 11000644 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 281 yd, stairs and causeway (4664,-4896) to stairs and causeway (4889,-4859) | gather_stand 34 s; passage 6 s; gather 3 s; approach blocked Ruthless Totemcaller 12197006 |
| pm | stairs and causeway | gather | 1225-1311 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000644 20, Ruthless Totemcaller 11000642 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 292 yd, stairs and causeway (4664,-4896) to stairs and causeway (4862,-4857) | gather_stand 40 s; gather 3 s; passage 3 s; approach blocked Ruthless Totemcaller 12197006 |
| pn | stairs and causeway | gather | 1164-1249 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000642 20, Ruthless Totemcaller 11000644 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 279 yd, stairs and causeway (4666,-4895) to stairs and causeway (4862,-4858) | gather_stand 43 s; passage 1 s; gather 1 s; approach blocked Ruthless Totemcaller 12197006 |
| pa | stairs and causeway | gather | 1359-1443 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000642 20, Ruthless Totemcaller 11000644 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 276 yd, stairs and causeway (4666,-4894) to stairs and causeway (4876,-4858) | gather_stand 30 s; passage 10 s; gather 1 s; approach blocked Ruthless Totemcaller 12197006 |
| pk | stairs and causeway | gather | 1172-1256 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000644 20, Ruthless Totemcaller 11000642 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 273 yd, stairs and causeway (4665,-4894) to stairs and causeway (4870,-4858) | gather_stand 27 s; passage 10 s; gather 6 s; approach blocked Ruthless Totemcaller 12197006 |
| pd | stairs and causeway | gather | 1205-1286 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000644 20, Ruthless Totemcaller 11000642 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 275 yd, stairs and causeway (4665,-4894) to stairs and causeway (4877,-4856) | gather_stand 36 s; passage 4 s; gather 3 s; approach blocked Ruthless Totemcaller 12197006 |
| pb | first gather | stack | 33-183 | Spirit of Hunger 11000504 32, Territorial Matriarch 11000542 23, Territorial Matriarch 11000527 23 | Thornclaw Gatherer 120, Keen-Eyed Striker 73, Territorial Matriarch 47 | 392 yd, first gather (4306,-5093) to first gather (4246,-5125), 44 yd of an off-route stretch | recovery 51 s; gather_stand 40 s; reason none 6 s; approach blocked Thornclaw Gatherer 11000594; approach blocked Spirit of Hunger 11000565 |
| pm | third gather | stack | 235-329 | Territorial Matriarch 11000551 23, Thornclaw Gatherer 11000564 20, Thornclaw Gatherer 11000562 20 | Earthwhisper Tender 4, Curious Yearling 4, Thornclaw Gatherer 3 | 168 yd, third gather (4283,-5176) to third gather (4248,-5237), 41 yd of an off-route stretch | healer hold 94 s (Mabredapm 64% mana); gather_stand 65 s; gather 4 s |
| pe | stairs and causeway | gather | 1165-1242 | Grizzled Warbringer 11000483 35, Ruthless Totemcaller 11000644 20, Ruthless Totemcaller 11000642 20 | Stormbound Mystic 1, Ruthless Totemcaller 1, Grizzled Warbringer 1 | 290 yd, stairs and causeway (4662,-4897) to stairs and causeway (4872,-4858) | gather_stand 24 s; passage 6 s; gather 4 s; approach blocked Ruthless Totemcaller 12197006 |
| pc | ridge | stack | 798-944 | Avatar of Determination 12195086 41, Frigid Mauler 12195071 21, Frigid Mauler 12195072 20 | Frigid Mauler 35, Avatar of Determination 31, Terra Rumbler 20 | 369 yd, ridge (4519,-5302) to ridge (4564,-5239) | gather_stand 74 s; gather 17 s |
| pg | Sentinel of Winter | boss | 924-1172 | Sentinel of Winter 12190000 134, Fractured Shivercore 34, Frigid Mauler 12195083 21 | Sentinel of Winter 134, Frostfang 51, Frigid Mauler 43 | 697 yd, Sentinel of Winter (4567,-5240) to Sentinel of Winter (4586,-5197) | gather_stand 141 s |
| pa | snow field | stack | 717-879 | Avatar of Determination 12195065 40, Frigid Mauler 12195091 22, Frigid Mauler 12195092 22 | Frostfang 134, Frigid Mauler 72, Avatar of Determination 36 | 358 yd, snow field (4474,-5525) to snow field (4477,-5421) | gather_stand 104 s; passage 4 s; gather 2 s |
| pm | Sentinel of Winter | boss | 947-1190 | Sentinel of Winter 12190000 134, Fractured Shivercore 34, Frigid Mauler 12195083 22 | Sentinel of Winter 134, Frostfang 51, Frigid Mauler 43 | 498 yd, Sentinel of Winter (4566,-5239) to Sentinel of Winter (4579,-5184) | gather_stand 164 s |
| pi | ridge | stack | 835-972 | Avatar of Determination 12195086 40, Frigid Mauler 12195071 21, Frigid Mauler 12195072 20 | Frigid Mauler 35, Avatar of Determination 31, Terra Rumbler 20 | 369 yd, ridge (4519,-5302) to ridge (4565,-5241) | gather_stand 76 s; gather 16 s |
| pc | Sentinel of Winter | boss | 944-1184 | Sentinel of Winter 12190000 134, Fractured Shivercore 34, Frigid Mauler 12195083 18 | Sentinel of Winter 134, Frostfang 51, Frigid Mauler 43 | 649 yd, Sentinel of Winter (4566,-5236) to Sentinel of Winter (4576,-5192) | gather_stand 143 s |
| pf | Sentinel of Winter | boss | 959-1198 | Sentinel of Winter 12190000 134, Fractured Shivercore 34, Frigid Mauler 12195083 20 | Sentinel of Winter 134, Frostfang 51, Frigid Mauler 43 | 638 yd, Sentinel of Winter (4569,-5242) to Sentinel of Winter (4576,-5186) | gather_stand 138 s |
| pd | Sentinel of Winter | boss | 928-1167 | Sentinel of Winter 12190000 134, Fractured Shivercore 34, Frigid Mauler 12195083 21 | Sentinel of Winter 134, Frostfang 51, Frigid Mauler 43 | 528 yd, Sentinel of Winter (4563,-5238) to Sentinel of Winter (4579,-5189) | gather_stand 158 s |
| pg | second gather | stack | 112-228 | Spirit of Hunger 11000565 35, Spirit of Hunger 11000625 33, Territorial Matriarch 11000619 22 | Keen-Eyed Striker 51, Thornclaw Gatherer 41, Spirit of Hunger 31 | 291 yd, second gather (4130,-5111) to second gather (4281,-5179), 11 yd of an off-route stretch | gather_stand 56 s; healer hold 8 s (Mabredapg 45% mana); loot 4 s |
| pk | Sentinel of Winter | boss | 900-1137 | Sentinel of Winter 12190000 134, Fractured Shivercore 33, Frigid Mauler 12195083 21 | Sentinel of Winter 134, Frostfang 51, Frigid Mauler 43 | 538 yd, Sentinel of Winter (4568,-5238) to Sentinel of Winter (4577,-5195) | gather_stand 153 s |
| pe | second gather | stack | 119-231 | Spirit of Hunger 11000625 35, Territorial Matriarch 11000619 25, Thornclaw Gatherer 11000594 24 | Keen-Eyed Striker 51, Thornclaw Gatherer 41, Spirit of Hunger 31 | 261 yd, second gather (4127,-5113) to second gather (4266,-5184) | gather_stand 58 s; patrol 8 s; healer hold 5 s (Mabredape 66% mana) |
| ph | ridge | stack | 851-980 | Avatar of Determination 12195086 40, Frigid Mauler 12195071 21, The Winter Squall 12195087 20 | Frigid Mauler 35, Avatar of Determination 31, Terra Rumbler 20 | 366 yd, ridge (4519,-5302) to ridge (4566,-5241) | healer hold 129 s (Mabredaph 91% mana); gather_stand 65 s; gather 10 s |
| pb | second gather | stack | 207-316 | Spirit of Hunger 11000625 31, Territorial Matriarch 11000619 22, Thornclaw Gatherer 11000594 20 | Keen-Eyed Striker 51, Thornclaw Gatherer 41, Spirit of Hunger 31 | 298 yd, second gather (4139,-5116) to second gather (4262,-5185) | gather_stand 59 s |
| pe | ridge | stack | 788-908 | Avatar of Determination 12195086 40, Frigid Mauler 12195071 21, Frigid Mauler 12195072 20 | Frigid Mauler 35, Avatar of Determination 31, Terra Rumbler 20 | 348 yd, ridge (4520,-5302) to ridge (4562,-5242) | gather_stand 59 s; gather 11 s |
| pj | ridge | stack | 797-909 | Avatar of Determination 12195086 31, Frigid Mauler 12195071 11, Glacial Revenant 12195085 10 | Frigid Mauler 35, Avatar of Determination 31, Terra Rumbler 20 | 320 yd, ridge (4520,-5300) to ridge (4567,-5238) | gather_stand 62 s; gather 10 s |
| pk | ridge | stack | 789-900 | Avatar of Determination 12195086 34, Frigid Mauler 12195071 15, Frigid Mauler 12195072 14 | Frigid Mauler 35, Avatar of Determination 31, Terra Rumbler 20 | 288 yd, ridge (4519,-5302) to ridge (4565,-5241) | gather_stand 68 s; gather 8 s |
| pj | second gather | stack | 104-197 | Spirit of Hunger 11000625 32, Territorial Matriarch 11000619 23, Thornclaw Gatherer 11000622 20 | Keen-Eyed Striker 51, Thornclaw Gatherer 41, Spirit of Hunger 31 | 230 yd, second gather (4135,-5126) to second gather (4266,-5184), 16 yd of an off-route stretch | gather_stand 51 s; gather 3 s; walk 2 s |
| pn | third gather | stack | 220-270 | Territorial Matriarch 11000551 10, Earthwhisper Tender 11000592 9, Thornclaw Gatherer 11000564 8 | Earthwhisper Tender 4, Curious Yearling 4, Thornclaw Gatherer 3 | 119 yd, third gather (4278,-5179) to third gather (4251,-5233) | gather_stand 23 s; gather 9 s; ground_area 2 s |
| pn | The Hoardmonger | boss | 270-502 | The Hoardmonger 11000640 147, Territorial Matriarch 11000551 14, Thornclaw Gatherer 11000562 13 | The Hoardmonger 149, Thornclaw Gatherer 37, Territorial Matriarch 21 | 740 yd, The Hoardmonger (4249,-5237) to The Hoardmonger (4243,-5246) | gather_stand 138 s |

## Pulls no log makes

Spawns the parties of wave fight that neither the key's own log nor any other stored log of the dungeon has a creature of (a log's creature is the spawn of its entry nearest to where it was first seen). Per key: the second the fight began, the seconds the creature was fought, why it was pulled.

None.

## Presses, +21

A press is a cast no other ability triggered, one per global cooldown (0.7 s apart). Idle: a gap between presses over 2 s, less 1.5 s. Over the first gather's fight (the first fight of 20 s and more of each side) and over all fight seconds, a log to the second its key is read to; ours without the member's dead seconds, a log's deaths are not told apart. Cells: presses a minute, share of the seconds idle. Summed over the keys.

| spec | keys | first gather: log | first gather: ours | all fights: log | all fights: ours |
|---|---|---|---|---|---|
| DeathKnight-Blood | 14 | 64/min, 3 % | 58/min, 8 % | 61/min, 4 % | 56/min, 6 % |
| Paladin-Holy | 14 | 42/min, 19 % | 51/min, 5 % | 41/min, 15 % | 47/min, 8 % |
| Rogue-Subtlety | 14 | 48/min, 11 % | 46/min, 16 % | 46/min, 14 % | 46/min, 15 % |
| Shaman-Elemental | 14 | 40/min, 19 % | 46/min, 18 % | 34/min, 24 % | 43/min, 15 % |
| Warrior-Arms | 14 | 49/min, 21 % | 44/min, 22 % | 43/min, 18 % | 42/min, 20 % |

## Presses, key by key, +21

Cells: presses in the seconds counted, idle seconds.

| key | log | spec | first gather: log | first gather: ours | all fights: log | all fights: ours |
|---|---|---|---|---|---|---|
| pa | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 157 in 164 s, idle 15 | 1315 in 1296 s, idle 56 | 1553 in 1668 s, idle 102 |
| pa | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 141 in 164 s, idle 6 | 894 in 1296 s, idle 188 | 1317 in 1668 s, idle 125 |
| pa | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 121 in 164 s, idle 37 | 937 in 1296 s, idle 230 | 1182 in 1663 s, idle 330 |
| pa | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 111 in 164 s, idle 43 | 740 in 1296 s, idle 315 | 1161 in 1668 s, idle 262 |
| pa | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 111 in 164 s, idle 40 | 993 in 1296 s, idle 175 | 1275 in 1668 s, idle 262 |
| pb | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 84 in 80 s, idle 5 | 1315 in 1296 s, idle 56 | 1473 in 1554 s, idle 82 |
| pb | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 73 in 80 s, idle 2 | 894 in 1296 s, idle 188 | 1214 in 1554 s, idle 127 |
| pb | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 64 in 80 s, idle 16 | 937 in 1296 s, idle 230 | 1106 in 1554 s, idle 317 |
| pb | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 61 in 80 s, idle 14 | 740 in 1296 s, idle 315 | 1099 in 1551 s, idle 229 |
| pb | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 61 in 80 s, idle 14 | 993 in 1296 s, idle 175 | 1162 in 1554 s, idle 261 |
| pc | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 78 in 78 s, idle 8 | 1315 in 1296 s, idle 56 | 1430 in 1540 s, idle 93 |
| pc | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 73 in 78 s, idle 1 | 894 in 1296 s, idle 188 | 1210 in 1540 s, idle 120 |
| pc | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 61 in 78 s, idle 15 | 937 in 1296 s, idle 230 | 1051 in 1540 s, idle 359 |
| pc | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 65 in 78 s, idle 12 | 740 in 1296 s, idle 315 | 1089 in 1540 s, idle 241 |
| pc | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 56 in 78 s, idle 17 | 993 in 1296 s, idle 175 | 1142 in 1540 s, idle 261 |
| pd | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 160 in 165 s, idle 11 | 1315 in 1296 s, idle 56 | 1396 in 1507 s, idle 99 |
| pd | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 141 in 165 s, idle 6 | 894 in 1296 s, idle 188 | 1200 in 1507 s, idle 102 |
| pd | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 113 in 165 s, idle 45 | 937 in 1296 s, idle 230 | 1061 in 1507 s, idle 311 |
| pd | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 127 in 165 s, idle 24 | 740 in 1296 s, idle 315 | 1094 in 1507 s, idle 194 |
| pd | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 128 in 165 s, idle 23 | 993 in 1296 s, idle 175 | 1143 in 1507 s, idle 234 |
| pe | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 177 in 186 s, idle 18 | 1315 in 1296 s, idle 56 | 1368 in 1469 s, idle 89 |
| pe | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 160 in 186 s, idle 4 | 894 in 1296 s, idle 188 | 1171 in 1467 s, idle 97 |
| pe | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 141 in 186 s, idle 37 | 937 in 1296 s, idle 230 | 1028 in 1469 s, idle 314 |
| pe | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 141 in 186 s, idle 32 | 740 in 1296 s, idle 315 | 1055 in 1466 s, idle 195 |
| pe | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 152 in 186 s, idle 23 | 993 in 1296 s, idle 175 | 1149 in 1469 s, idle 195 |
| pf | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 176 in 175 s, idle 9 | 1315 in 1296 s, idle 56 | 1434 in 1539 s, idle 94 |
| pf | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 142 in 175 s, idle 12 | 894 in 1296 s, idle 188 | 1222 in 1539 s, idle 99 |
| pf | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 140 in 175 s, idle 27 | 937 in 1296 s, idle 230 | 1092 in 1539 s, idle 306 |
| pf | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 128 in 175 s, idle 33 | 740 in 1296 s, idle 315 | 1117 in 1539 s, idle 201 |
| pf | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 135 in 175 s, idle 27 | 993 in 1296 s, idle 175 | 1207 in 1539 s, idle 200 |
| pg | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 185 in 192 s, idle 13 | 1315 in 1296 s, idle 56 | 1480 in 1591 s, idle 93 |
| pg | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 153 in 192 s, idle 16 | 894 in 1296 s, idle 188 | 1257 in 1591 s, idle 111 |
| pg | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 153 in 192 s, idle 30 | 937 in 1296 s, idle 230 | 1139 in 1591 s, idle 311 |
| pg | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 144 in 192 s, idle 36 | 740 in 1296 s, idle 315 | 1111 in 1564 s, idle 221 |
| pg | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 153 in 192 s, idle 26 | 993 in 1296 s, idle 175 | 1219 in 1591 s, idle 230 |
| ph | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 85 in 83 s, idle 6 | 1315 in 1296 s, idle 56 | 1412 in 1534 s, idle 106 |
| ph | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 73 in 83 s, idle 5 | 894 in 1296 s, idle 188 | 1189 in 1534 s, idle 130 |
| ph | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 63 in 83 s, idle 18 | 937 in 1296 s, idle 230 | 1064 in 1534 s, idle 332 |
| ph | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 66 in 83 s, idle 15 | 740 in 1296 s, idle 315 | 1090 in 1534 s, idle 225 |
| ph | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 64 in 83 s, idle 13 | 993 in 1296 s, idle 175 | 1143 in 1534 s, idle 257 |
| pi | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 164 in 167 s, idle 9 | 1315 in 1296 s, idle 56 | 1422 in 1544 s, idle 111 |
| pi | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 140 in 167 s, idle 9 | 894 in 1296 s, idle 188 | 1205 in 1544 s, idle 119 |
| pi | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 120 in 167 s, idle 37 | 937 in 1296 s, idle 230 | 1082 in 1544 s, idle 314 |
| pi | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 125 in 167 s, idle 29 | 740 in 1296 s, idle 315 | 1068 in 1544 s, idle 251 |
| pi | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 134 in 167 s, idle 21 | 993 in 1296 s, idle 175 | 1187 in 1544 s, idle 222 |
| pj | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 144 in 159 s, idle 21 | 1315 in 1296 s, idle 56 | 1366 in 1464 s, idle 88 |
| pj | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 139 in 159 s, idle 5 | 894 in 1296 s, idle 188 | 1158 in 1464 s, idle 113 |
| pj | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 116 in 159 s, idle 32 | 937 in 1296 s, idle 230 | 1042 in 1464 s, idle 289 |
| pj | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 111 in 159 s, idle 41 | 740 in 1296 s, idle 315 | 1025 in 1464 s, idle 228 |
| pj | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 125 in 159 s, idle 23 | 993 in 1296 s, idle 175 | 1124 in 1464 s, idle 211 |
| pk | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 78 in 77 s, idle 6 | 1315 in 1296 s, idle 56 | 1392 in 1515 s, idle 94 |
| pk | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 73 in 77 s, idle 1 | 894 in 1296 s, idle 188 | 1201 in 1515 s, idle 111 |
| pk | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 60 in 77 s, idle 16 | 937 in 1296 s, idle 230 | 1081 in 1515 s, idle 293 |
| pk | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 65 in 77 s, idle 11 | 740 in 1296 s, idle 315 | 1080 in 1515 s, idle 220 |
| pk | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 51 in 77 s, idle 19 | 993 in 1296 s, idle 175 | 1105 in 1488 s, idle 238 |
| pl | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 155 in 160 s, idle 14 | 1315 in 1296 s, idle 56 | 1502 in 1601 s, idle 86 |
| pl | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 130 in 160 s, idle 14 | 894 in 1296 s, idle 188 | 1261 in 1601 s, idle 125 |
| pl | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 109 in 160 s, idle 46 | 937 in 1296 s, idle 230 | 1133 in 1601 s, idle 328 |
| pl | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 130 in 160 s, idle 16 | 740 in 1296 s, idle 315 | 1158 in 1601 s, idle 219 |
| pl | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 119 in 160 s, idle 29 | 993 in 1296 s, idle 175 | 1236 in 1601 s, idle 236 |
| pm | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 168 in 183 s, idle 20 | 1315 in 1296 s, idle 56 | 1449 in 1570 s, idle 105 |
| pm | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 147 in 183 s, idle 17 | 894 in 1296 s, idle 188 | 1218 in 1570 s, idle 141 |
| pm | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 122 in 183 s, idle 48 | 937 in 1296 s, idle 230 | 1106 in 1570 s, idle 322 |
| pm | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 130 in 172 s, idle 27 | 740 in 1296 s, idle 315 | 1071 in 1559 s, idle 265 |
| pm | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 141 in 183 s, idle 26 | 993 in 1296 s, idle 175 | 1164 in 1570 s, idle 262 |
| pn | 22980036 | DeathKnight-Blood | 93 in 88 s, idle 3 | 80 in 78 s, idle 7 | 1315 in 1296 s, idle 56 | 1370 in 1479 s, idle 92 |
| pn | 22980036 | Paladin-Holy | 61 in 88 s, idle 16 | 71 in 78 s, idle 2 | 894 in 1296 s, idle 188 | 1165 in 1479 s, idle 110 |
| pn | 22980036 | Warrior-Arms | 71 in 88 s, idle 18 | 61 in 78 s, idle 18 | 937 in 1296 s, idle 230 | 1052 in 1479 s, idle 285 |
| pn | 22980036 | Shaman-Elemental | 58 in 88 s, idle 17 | 66 in 78 s, idle 13 | 740 in 1296 s, idle 315 | 1039 in 1479 s, idle 234 |
| pn | 22980036 | Rogue-Subtlety | 70 in 88 s, idle 9 | 56 in 78 s, idle 16 | 993 in 1296 s, idle 175 | 1100 in 1479 s, idle 240 |

## Front page, +21

**This comparison has server stalls** in wave, vj, ux: a difference between the sets can come from the server. The counts without the keys a stall touched stand under *Totals*.

Seconds a key loses to the +21 log, by place (340 s in all; the 8 largest). A place a key did not finish counts for what it had lost there by then.

| place | lost to | s lost a key | ours s | log s | DPS in the fight, ours / log |
|---|---|---|---|---|---|
| stairs and causeway | fight | 62 | 137 | 75 | 2.14 / 2.36 M |
| Sentinel of Winter | fight | 45 | 230 | 185 | 1.11 / 1.41 M |
| Loa Speaker Nanea | fight | 38 | 134 | 96 | 0.48 / 0.62 M |
| ridge | fight | 38 | 153 | 115 | 1.30 / 1.80 M |
| stairs and causeway | out of combat | 36 | 36 | 0 |  |
| third gather | fight | 27 | 67 | 40 | 0.92 / 0.37 M |
| second gather | fight | 22 | 94 | 72 | 2.26 / 2.70 M |
| snow field | out of combat | 17 | 29 | 12 |  |

Wipes (0 in 14 keys):

What kills, by the groups of deaths it starts:

| killing blow | starts a group | deaths | keys | mostly at | a defensive was ready |
|---|---|---|---|---|---|
| Avatar of Determination Glacial Tomb | 2 | 2 | 2 | ridge | 2 |
| Keen-Eyed Striker Razor Dive | 2 | 2 | 2 | first gather, second gather | 2 |
| Earthwhisper Tender Earth Bolt | 1 | 1 | 1 | second gather | 1 |
| Sentinel of Winter melee | 1 | 1 | 1 | Sentinel of Winter | 1 |
| Sentinel of Winter Raging Squall | 1 | 1 | 1 | Sentinel of Winter | 1 |
| The Hoardmonger Hearty Bellow | 1 | 1 | 1 | The Hoardmonger | 1 |

What else was in the fight as a boss was begun:

| boss | log | ours |
|---|---|---|
| The Hoardmonger | 1 Territorial Matriarch, 2 Curious Yearling, 2 Thornclaw Gatherer, 1 Earthwhisper Tender | pa 320 s: none; pb 376 s: 1 Territorial Matriarch, 2 Thornclaw Gatherer, 1 Earthwhisper Tender; pc 279 s: 1 Territorial Matriarch, 2 Thornclaw Gatherer, 1 Earthwhisper Tender; pd 313 s: none; pe 269 s: 1 Territorial Matriarch, 1 Curious Yearling, 2 Thornclaw Gatherer, 1 Earthwhisper Tender; pf 331 s: none; pg 297 s: 1 Territorial Matriarch, 2 Thornclaw Gatherer, 1 Earthwhisper Tender; ph 248 s: 1 Territorial Matriarch, 2 Curious Yearling, 2 Thornclaw Gatherer, 1 Earthwhisper Tender; pi 325 s: none; pj 253 s: 1 Territorial Matriarch, 2 Thornclaw Gatherer, 1 Earthwhisper Tender; pk 248 s: 1 Territorial Matriarch, 2 Curious Yearling, 2 Thornclaw Gatherer, 1 Earthwhisper Tender; pl 320 s: none; pm 328 s: 1 Territorial Matriarch, 2 Thornclaw Gatherer; pn 269 s: 1 Territorial Matriarch, 2 Thornclaw Gatherer, 1 Earthwhisper Tender |
| Sentinel of Winter | 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler | pa 1083 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pb 1046 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pc 944 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pd 928 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pe 908 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pf 959 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pg 924 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; ph 980 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pi 972 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pj 909 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pk 900 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pl 1113 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pm 947 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler; pn 919 s: 2 Frigid Mauler, 3 Frostfang, 1 Terra Rumbler |
| Nalorakk | 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang | pa 1665 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pb 1616 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pc 1515 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pd 1515 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pe 1464 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pf 1570 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pg 1534 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; ph 1529 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pi 1544 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pj 1458 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pk 1486 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pl 1664 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pm 1528 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang; pn 1466 s: 1 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang |

Mean a key against vj (14 and 14 keys). By chance: how often a random deal of these keys into two sets differs as much; above 10 % the difference is not shown to be real.

|  | wave | vj | by chance |
|---|---|---|---|
| timed | 1.00 | 0.64 | 4 % |
| seconds until it was over | 1735.27 | 1781.47 | 25 % |
| deaths in 10 min | 0.20 | 0.79 | 2 % |
| wipes in 10 min | 0.00 | 0.11 | 4 % |
| enemy forces, % | 106.85 | 106.56 | 50 % |
| bosses killed | 3.00 | 2.93 | 100 % |
| in wipes, % | 0.00 | 6.52 | 4 % |
| out of combat, % | 10.75 | 9.48 | 7 % |
| damage a fight second, M | 1.62 | 1.60 | 41 % |

Mean a key against ux (14 and 14 keys). By chance: how often a random deal of these keys into two sets differs as much; above 10 % the difference is not shown to be real.

|  | wave | ux | by chance |
|---|---|---|---|
| timed | 1.00 | 0.93 | 100 % |
| seconds until it was over | 1735.27 | 1723.72 | 62 % |
| deaths in 10 min | 0.20 | 0.36 | 51 % |
| wipes in 10 min | 0.00 | 0.02 | 100 % |
| enemy forces, % | 106.85 | 106.59 | 67 % |
| bosses killed | 3.00 | 2.93 | 100 % |
| in wipes, % | 0.00 | 1.60 | 100 % |
| out of combat, % | 10.75 | 10.58 | 84 % |
| damage a fight second, M | 1.62 | 1.63 | 84 % |

## Deaths of each key

The first wipe: from the first death of the run of deaths (each 30 s or less after the one before) to the one that left no member alive.

| key | level | set | read to s | deaths | deaths at s | first wipe at s | killing blows | deaths after a server stall, at s |
|---|---|---|---|---|---|---|---|---|
| ja | +21 | vj | 1659 | 0 | - | - | - | - |
| jb | +21 | vj | 1641 | 0 | - | - | - | - |
| jc | +21 | vj | 1715 | 3 | 823, 1301, 1301 | - | Grizzled Warbringer Primal Echo x1, Magma Totem Searing Magma x1, The Winter Squall 1252825 x1 | - |
| jd | +21 | vj | 1737 | 1 | 571 | - | The Hoardmonger Bonespike Slam x1 | 571 |
| je | +21 | vj | 1976 | 6 | 108, 139, 160, 167, 175, 193 | 139-193 | Earthwhisper Tender Earth Bolt x2, Keen-Eyed Striker Razor Dive x2, Spirit of Hunger Feast of Misery x2 | - |
| jf | +21 | vj | 1731 | 0 | - | - | - | - |
| jg | +21 | vj | 1680 | 1 | 1404 | - | Loa Speaker Nanea 1247367 x1 | - |
| jh | +21 | vj | 1940 | 6 | 577, 581, 587, 589, 595, 628 | 577-595 | Keen-Eyed Striker Razor Dive x2, Thornclaw Gatherer melee x2, Keen-Eyed Striker melee x1, Territorial Matriarch melee x1 | - |
| ji | +21 | vj | 1861 | 6 | 148, 152, 174, 175, 186, 209 | 148-209 | Keen-Eyed Striker Razor Dive x3, Spirit of Hunger Feast of Misery x2, Thornclaw Gatherer melee x1 | - |
| jj | +21 | vj | 1718 | 0 | - | - | - | - |
| jk | +21 | vj | 1632 | 0 | - | - | - | - |
| jl | +21 | vj | 2014 | 6 | 536, 573, 573, 573, 575, 598 | 573-598 | The Hoardmonger Putrid Burst x3, The Hoardmonger Hearty Bellow x2, The Hoardmonger Spoiled Supplies x1 | 536 |
| jm | +21 | vj | 1885 | 6 | 172, 198, 209, 213, 217, 220 | 172-220 | Spirit of Hunger melee x4, Keen-Eyed Striker Razor Dive x1, Spirit of Hunger Feast of Misery x1 | - |
| jn | +21 | vj | 1752 | 0 | - | - | - | - |
| pa | +21 | wave | 1870 | 1 | 1084 | - | Sentinel of Winter melee x1 | - |
| pb | +21 | wave | 1815 | 2 | 103, 227 | - | Earthwhisper Tender Earth Bolt x1, Keen-Eyed Striker Razor Dive x1 | - |
| pc | +21 | wave | 1716 | 0 | - | - | - | - |
| pd | +21 | wave | 1701 | 0 | - | - | - | - |
| pe | +21 | wave | 1661 | 2 | 484, 1050 | - | Sentinel of Winter Raging Squall x1, The Hoardmonger Hearty Bellow x1 | - |
| pf | +21 | wave | 1763 | 0 | - | - | - | - |
| pg | +21 | wave | 1744 | 1 | 809 | - | Avatar of Determination Glacial Tomb x1 | - |
| ph | +21 | wave | 1714 | 0 | - | - | - | - |
| pi | +21 | wave | 1739 | 0 | - | - | - | - |
| pj | +21 | wave | 1643 | 0 | - | - | - | - |
| pk | +21 | wave | 1678 | 1 | 783 | - | Avatar of Determination Glacial Tomb x1 | - |
| pl | +21 | wave | 1858 | 0 | - | - | - | - |
| pm | +21 | wave | 1726 | 1 | 187 | - | Keen-Eyed Striker Razor Dive x1 | - |
| pn | +21 | wave | 1667 | 0 | - | - | - | - |
| ua | +21 | ux | 1786 | 1 | 153 | - | Spirit of Hunger Feast of Misery x1 | - |
| ub | +21 | ux | 1821 | 8 | 139, 158, 176, 179, 204, 220, 1042, 1074 | 139-220 | Spirit of Hunger Feast of Misery x3, Keen-Eyed Striker Razor Dive x1, Territorial Matriarch melee x1, The Winter Squall 1252825 x1, The Winter Squall Harsh Winter x1, Thornclaw Gatherer Rotten Supplies x1 | - |
| uc | +21 | ux | 1676 | 0 | - | - | - | - |
| ud | +21 | ux | 1725 | 0 | - | - | - | - |
| ue | +21 | ux | 1673 | 0 | - | - | - | - |
| uf | +21 | ux | 1736 | 0 | - | - | - | - |
| ug | +21 | ux | 1686 | 0 | - | - | - | - |
| uh | +21 | ux | 1695 | 1 | 1274 | - | Grizzled Warbringer 1247030 x1 | - |
| ui | +21 | ux | 1728 | 0 | - | - | - | - |
| uj | +21 | ux | 1713 | 1 | 949 | - | Sentinel of Winter melee x1 | - |
| uk | +21 | ux | 1814 | 1 | 832 | - | The Winter Squall 1252825 x1 | - |
| ul | +21 | ux | 1741 | 1 | 191 | - | Keen-Eyed Striker Razor Dive x1 | - |
| um | +21 | ux | 1670 | 2 | 554, 559 | - | Keen-Eyed Striker melee x1, Territorial Matriarch melee x1 | - |
| un | +21 | ux | 1669 | 0 | - | - | - | - |

## Target changes by the auto attack

The auto attack lands on the selected target. Each key from its start to its span or our party's first wipe, the log to the same second; changes and returns to the earlier target while it lived are a minute of swinging.

No row by this measure for: Paladin-Holy, Shaman-Elemental.

| spec | side | keys | changes a min | back to the earlier a min | interrupts | off the swing target | swings turned to it |
|---|---|---|---|---|---|---|---|
| DeathKnight-Blood | log beside wave | 14 | 5.3 | 2.3 | 364 | 266 | 14 |
| DeathKnight-Blood | wave | 14 | 5.1 | 2.2 | 437 | 410 | 15 |
| DeathKnight-Blood | log beside vj | 14 | 5.6 | 2.4 | 275 | 203 | 13 |
| DeathKnight-Blood | vj | 14 | 5.0 | 2.0 | 315 | 291 | 4 |
| DeathKnight-Blood | log beside ux | 14 | 5.3 | 2.3 | 342 | 250 | 13 |
| DeathKnight-Blood | ux | 14 | 5.2 | 2.3 | 407 | 371 | 9 |
| Rogue-Subtlety | log beside wave | 14 | 3.1 | 0.9 | 294 | 154 | 0 |
| Rogue-Subtlety | wave | 14 | 6.8 | 3.4 | 307 | 199 | 21 |
| Rogue-Subtlety | log beside vj | 14 | 3.1 | 0.9 | 208 | 110 | 0 |
| Rogue-Subtlety | vj | 14 | 6.7 | 3.2 | 219 | 140 | 10 |
| Rogue-Subtlety | log beside ux | 14 | 3.1 | 0.9 | 274 | 144 | 0 |
| Rogue-Subtlety | ux | 14 | 6.7 | 3.2 | 284 | 186 | 12 |
| Warrior-Arms | log beside wave | 14 | 2.8 | 0.7 | 490 | 336 | 28 |
| Warrior-Arms | wave | 14 | 4.9 | 1.9 | 371 | 234 | 16 |
| Warrior-Arms | log beside vj | 14 | 2.9 | 0.6 | 361 | 252 | 18 |
| Warrior-Arms | vj | 14 | 4.9 | 1.9 | 242 | 171 | 7 |
| Warrior-Arms | log beside ux | 14 | 2.8 | 0.7 | 459 | 316 | 26 |
| Warrior-Arms | ux | 14 | 5.0 | 2.0 | 328 | 231 | 14 |

Ours, each change by the target row before it (the 6 most frequent per spec):

| spec | set | reason | changes | share |
|---|---|---|---|---|
| DeathKnight-Blood | wave | drop: it switches to X (attack: it has the most health left, at the gather's stand) | 800 | 49 % |
| DeathKnight-Blood | wave | no target row | 157 | 10 % |
| DeathKnight-Blood | wave | drop: it died | 156 | 10 % |
| DeathKnight-Blood | wave | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 151 | 9 % |
| DeathKnight-Blood | wave | drop: it switches to X (attack: it is hitting the tank but slipping) | 116 | 7 % |
| DeathKnight-Blood | wave | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 62 | 4 % |
| DeathKnight-Blood | vj | drop: it switches to X (attack: it has the most health left, at the gather's stand) | 525 | 48 % |
| DeathKnight-Blood | vj | no target row | 123 | 11 % |
| DeathKnight-Blood | vj | drop: it died | 97 | 9 % |
| DeathKnight-Blood | vj | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 97 | 9 % |
| DeathKnight-Blood | vj | drop: it switches to X (attack: it is hitting the tank but slipping) | 86 | 8 % |
| DeathKnight-Blood | vj | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 56 | 5 % |
| DeathKnight-Blood | ux | drop: it switches to X (attack: it has the most health left, at the gather's stand) | 763 | 50 % |
| DeathKnight-Blood | ux | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 165 | 11 % |
| DeathKnight-Blood | ux | drop: it died | 129 | 8 % |
| DeathKnight-Blood | ux | drop: it switches to X (attack: it is hitting the tank but slipping) | 114 | 7 % |
| DeathKnight-Blood | ux | no target row | 112 | 7 % |
| DeathKnight-Blood | ux | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 79 | 5 % |
| Rogue-Subtlety | wave | drop: it switches to X (attack: the controller's focus order N) | 638 | 29 % |
| Rogue-Subtlety | wave | no target row | 620 | 28 % |
| Rogue-Subtlety | wave | drop: it died | 284 | 13 % |
| Rogue-Subtlety | wave | drop: it is out of the reach of the chained pull's wait point | 237 | 11 % |
| Rogue-Subtlety | wave | drop: X is in reach of the held spot | 224 | 10 % |
| Rogue-Subtlety | wave | drop: it is gone from the map | 38 | 2 % |
| Rogue-Subtlety | vj | no target row | 436 | 29 % |
| Rogue-Subtlety | vj | drop: it switches to X (attack: the controller's focus order N) | 389 | 26 % |
| Rogue-Subtlety | vj | drop: it is out of the reach of the chained pull's wait point | 186 | 12 % |
| Rogue-Subtlety | vj | drop: it died | 184 | 12 % |
| Rogue-Subtlety | vj | drop: X is in reach of the held spot | 153 | 10 % |
| Rogue-Subtlety | vj | drop: the controller's focus order N | 30 | 2 % |
| Rogue-Subtlety | ux | no target row | 557 | 27 % |
| Rogue-Subtlety | ux | drop: it switches to X (attack: the controller's focus order N) | 554 | 27 % |
| Rogue-Subtlety | ux | drop: it died | 256 | 13 % |
| Rogue-Subtlety | ux | drop: X is in reach of the held spot | 241 | 12 % |
| Rogue-Subtlety | ux | drop: it is out of the reach of the chained pull's wait point | 205 | 10 % |
| Rogue-Subtlety | ux | drop: the controller's focus order N | 45 | 2 % |
| Warrior-Arms | wave | drop: it switches to X (attack: the controller's focus order N) | 515 | 33 % |
| Warrior-Arms | wave | drop: it died | 267 | 17 % |
| Warrior-Arms | wave | no target row | 260 | 17 % |
| Warrior-Arms | wave | drop: it is out of the reach of the chained pull's wait point | 212 | 13 % |
| Warrior-Arms | wave | drop: X is in reach of the held spot | 145 | 9 % |
| Warrior-Arms | wave | drop: it brings a caster into the stack | 28 | 2 % |
| Warrior-Arms | vj | drop: it switches to X (attack: the controller's focus order N) | 308 | 28 % |
| Warrior-Arms | vj | drop: it died | 186 | 17 % |
| Warrior-Arms | vj | no target row | 185 | 17 % |
| Warrior-Arms | vj | drop: it is out of the reach of the chained pull's wait point | 182 | 17 % |
| Warrior-Arms | vj | drop: X is in reach of the held spot | 121 | 11 % |
| Warrior-Arms | vj | drop: the controller's focus order N | 27 | 2 % |
| Warrior-Arms | ux | drop: it switches to X (attack: the controller's focus order N) | 399 | 27 % |
| Warrior-Arms | ux | no target row | 285 | 19 % |
| Warrior-Arms | ux | drop: it died | 248 | 17 % |
| Warrior-Arms | ux | drop: it is out of the reach of the chained pull's wait point | 194 | 13 % |
| Warrior-Arms | ux | drop: X is in reach of the held spot | 176 | 12 % |
| Warrior-Arms | ux | drop: the controller's focus order N | 42 | 3 % |

## Seconds per place, +21

Mean over the keys that finished the place (seconds out of combat; creatures alive; keys when not all).

| place | log +21 | wave | vj | ux |
|---|---|---|---|---|
| start | 16 (15; 0.0) | 14 (14; 0.0) | 14 (14; 0.0) | 14 (14; 0.0) |
| first gather | 97 (8; 9.7) | 89 (10; 11.1) | 89 (6; 11.0) | 88 (2; 11.1) |
| second gather | 86 (14; 6.3) | 115 (21; 6.7) | 155 (31; 6.2) | 136 (27; 6.0) |
| third gather | 40 (0; 5.3) | 80 (13; 4.6) | 70 (9; 5.1) | 40 (0; 5.7) |
| The Hoardmonger | 206 (0; 2.1) | 221 (0; 1.4) | 247 (4; 1.5) | 231 (0; 1.7) |
| walk to the valley | 21 (20; 0.0) | 20 (19; 0.1) | 24 (22; 0.1) | 24 (23; 0.1) |
| valley | 102 (13; 8.8) | 103 (11; 9.9) | 142 (12; 9.6) | 108 (12; 10.0) |
| snow field | 166 (12; 11.8) | 172 (29; 10.0) | 165 (24; 10.9) | 188 (39; 10.3) |
| ridge | 115 (0; 5.9) | 153 (0; 5.9) | 139 (0; 5.8) | 161 (1; 5.5) |
| Sentinel of Winter | 185 (0; 3.1) | 230 (0; 2.7) | 205 (0; 2.7) | 207 (0; 2.7) |
| walk to the stairs | 64 (63; 0.0) | 36 (34; 0.0) | 34 (33; 0.0) | 34 (33; 0.0) |
| stairs and causeway | 75 (0; 6.2) | 173 (36; 4.4) | 173 (35; 4.4) | 175 (35; 4.4) |
| Loa Speaker Nanea | 119 (23; 1.4) | 134 (0; 2.2) | 137 (0; 2.3) | 132 (0; 2.3) |
| Nalorakk | 182 (0; 2.2) | 196 (0; 2.3) | 194 (0; 2.2; 13 keys) | 197 (0; 2.2; 13 keys) |

Largest losses of wave against the +21 log: stairs and causeway +98 s (+36 s of it out of combat); Sentinel of Winter +45 s (+0 s of it out of combat); third gather +41 s (+13 s of it out of combat); ridge +38 s (+0 s of it out of combat); second gather +29 s (+7 s of it out of combat).

## By member and by creatures in the fight, +21

Enemy forces in % and bosses dead by the clock (a mean of all keys; one that finished keeps its last value):

| s | log +21 | wave | vj | ux |
|---|---|---|---|---|
| 300 | 28 % / 0.0 | 27 % / 0.0 | 25 % / 0.0 | 25 % / 0.0 |
| 600 | 39 % / 1.0 | 32 % / 0.9 | 29 % / 0.7 | 32 % / 0.9 |
| 900 | 77 % / 1.0 | 70 % / 1.0 | 57 % / 1.0 | 66 % / 1.0 |
| 1200 | 91 % / 2.0 | 80 % / 1.6 | 78 % / 1.4 | 80 % / 1.6 |
| 1500 | 100 % / 3.0 | 101 % / 2.0 | 97 % / 1.9 | 101 % / 2.0 |
| 1800 | 100 % / 3.0 | 107 % / 2.8 | 106 % / 2.6 | 106 % / 2.9 |

DPS per spec in thousands, log / wave (ratio):

| place | part | DeathKnight-Blood | Paladin-Holy | Rogue-Subtlety | Shaman-Elemental | Warrior-Arms |
|---|---|---|---|---|---|---|
| start | gather | 0 / 2 (-) | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) |
| first gather | gather | 28 / 46 (1.65) | 0 / 36 (-) | 31 / 38 (1.21) | 21 / 84 (4.06) | 102 / 65 (0.64) |
| first gather | stack | 518 / 779 (1.50) | 190 / 289 (1.52) | 1322 / 1311 (0.99) | 1010 / 1399 (1.38) | 925 / 1077 (1.16) |
| second gather | gather | 101 / 92 (0.90) | 13 / 13 (1.03) | 51 / 183 (3.57) | 26 / 194 (7.43) | 225 / 155 (0.69) |
| second gather | stack | 403 / 359 (0.89) | 96 / 95 (0.99) | 1071 / 592 (0.55) | 805 / 596 (0.74) | 598 / 525 (0.88) |
| third gather | gather | 113 / 24 (0.21) | 0 / 2 (-) | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) |
| third gather | stack | 101 / 186 (1.85) | 22 / 69 (3.17) | 56 / 135 (2.38) | 227 / 245 (1.08) | 162 / 170 (1.05) |
| The Hoardmonger | boss | 166 / 105 (0.63) | 39 / 50 (1.28) | 366 / 234 (0.64) | 281 / 213 (0.76) | 248 / 202 (0.81) |
| walk to the valley | stack | 1 / 2 (1.84) | 0 / 0 (-) | 0 / 1 (-) | 0 / 1 (-) | 0 / 2 (-) |
| valley | gather | 308 / 97 (0.32) | 0 / 17 (-) | 580 / 90 (0.16) | 575 / 128 (0.22) | 352 / 98 (0.28) |
| valley | stack | 380 / 546 (1.44) | 151 / 184 (1.22) | 1020 / 1078 (1.06) | 765 / 1093 (1.43) | 684 / 780 (1.14) |
| snow field | gather | 309 / 216 (0.70) | 63 / 64 (1.02) | 631 / 457 (0.72) | 323 / 363 (1.12) | 496 / 365 (0.74) |
| snow field | stack | 487 / 595 (1.22) | 256 / 229 (0.89) | 845 / 757 (0.90) | 891 / 880 (0.99) | 751 / 690 (0.92) |
| ridge | gather | 392 / 177 (0.45) | 52 / 38 (0.73) | 924 / 241 (0.26) | 416 / 200 (0.48) | 455 / 223 (0.49) |
| ridge | stack | 189 / 235 (1.24) | 58 / 47 (0.81) | 515 / 382 (0.74) | 498 / 370 (0.74) | 339 / 330 (0.97) |
| Sentinel of Winter | boss | 192 / 162 (0.85) | 93 / 77 (0.83) | 442 / 299 (0.68) | 323 / 288 (0.89) | 363 / 282 (0.78) |
| walk to the stairs | stack | 0 / 0 (-) | 0 / 0 (-) | 0 / 0 (-) | 0 / 1 (-) | 1 / 1 (1.56) |
| stairs and causeway | gather | 167 / 178 (1.07) | 33 / 82 (2.46) | 50 / 415 (8.25) | 111 / 405 (3.65) | 124 / 362 (2.92) |
| stairs and causeway | stack | 317 / 276 (0.87) | 61 / 88 (1.45) | 1084 / 579 (0.53) | 584 / 565 (0.97) | 513 / 454 (0.89) |
| Loa Speaker Nanea | gather | 80 / 68 (0.85) | 39 / 47 (1.20) | 127 / 138 (1.09) | 102 / 116 (1.14) | 159 / 138 (0.87) |
| Loa Speaker Nanea | stack | 62 / 97 (1.56) | 0 / 55 (-) | 43 / 36 (0.83) | 98 / 197 (2.02) | 182 / 139 (0.76) |
| Nalorakk | boss | 168 / 174 (1.03) | 84 / 70 (0.84) | 372 / 276 (0.74) | 291 / 296 (1.02) | 324 / 261 (0.80) |

Fight seconds in which the member deals no damage, gaps up to 3 s closed, log / wave (of those, dead; the log's deaths are not told apart):

| place | part | DeathKnight-Blood | Paladin-Holy | Rogue-Subtlety | Shaman-Elemental | Warrior-Arms |
|---|---|---|---|---|---|---|
| start | gather | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| first gather | gather | 0 / 0 | 18 / 6 | 9 / 4 | 12 / 6 | 14 / 2 |
| first gather | stack | 0 / 0 | 1 / 1 | 1 / 1 | 0 / 0 | 0 / 0 |
| second gather | gather | 0 / 0 | 15 / 15 | 3 / 6 | 17 / 3 | 2 / 1 |
| second gather | stack | 0 / 0 | 2 / 3 | 2 / 4 | 0 / 1 (1) | 0 / 1 |
| third gather | gather | 0 / 0 | 17 / 3 | 17 / 3 | 17 / 3 | 17 / 3 |
| third gather | stack | 0 / 0 | 12 / 10 | 4 / 21 | 4 / 18 | 9 / 19 |
| The Hoardmonger | boss | 0 / 0 | 58 / 5 | 0 / 1 | 0 / 0 | 0 / 0 |
| walk to the valley | stack | 0 / 0 | 1 / 0 | 0 / 0 | 0 / 0 | 1 / 0 |
| valley | gather | 0 / 0 | 21 / 13 | 9 / 9 | 7 / 1 | 3 / 4 |
| valley | stack | 0 / 0 | 3 / 1 | 1 / 1 | 0 / 0 | 1 / 0 |
| snow field | gather | 0 / 0 | 15 / 20 | 9 / 4 | 10 / 3 | 9 / 3 |
| snow field | stack | 0 / 0 | 1 / 6 | 2 / 5 | 0 / 5 | 1 / 5 |
| ridge | gather | 0 / 0 | 7 / 10 | 7 / 3 | 13 / 3 | 11 / 1 |
| ridge | stack | 0 / 0 | 32 / 36 | 30 / 37 (2) | 6 / 17 (1) | 15 / 20 |
| Sentinel of Winter | boss | 0 / 0 | 0 / 1 | 0 / 0 | 0 / 0 | 0 / 0 |
| walk to the stairs | stack | 0 / 1 | 1 / 1 | 1 / 1 | 1 / 0 | 0 / 0 |
| stairs and causeway | gather | 0 / 0 | 5 / 9 | 1 / 2 | 2 / 3 | 2 / 1 |
| stairs and causeway | stack | 0 / 0 | 4 / 1 | 0 / 0 | 0 / 0 | 0 / 0 |
| Loa Speaker Nanea | gather | 5 / 1 | 13 / 21 | 15 / 21 | 8 / 8 | 8 / 8 |
| Loa Speaker Nanea | stack | 0 / 0 | 5 / 12 | 1 / 12 | 0 / 5 | 0 / 10 |
| Nalorakk | boss | 0 / 0 | 12 / 0 | 0 / 2 | 0 / 0 | 0 / 0 |
| all |  | 5 / 3 | 243 / 174 | 112 / 137 (2) | 97 / 77 (2) | 93 / 78 |

Seconds from the place's start until 25 % / 50 % / 75 % / 90 % of its damage is dealt / its last blow / the next place:

| place | log +21 | wave | vj | ux |
|---|---|---|---|---|
| first gather | 28 / 38 / 53 / 66 / 88 / 97 | 34 / 42 / 55 / 65 / 82 / 89 | 35 / 43 / 57 / 67 / 86 / 89 | 34 / 43 / 57 / 68 / 87 / 88 |
| second gather | 29 / 39 / 53 / 61 / 71 / 86 | 36 / 50 / 66 / 76 / 115 / 115 | 37 / 70 / 99 / 116 / 155 / 155 | 38 / 53 / 76 / 89 / 132 / 136 |
| third gather | 23 / 32 / 37 / 38 / 40 / 40 | 33 / 41 / 51 / 58 / 67 / 80 | 31 / 40 / 49 / 55 / 61 / 70 | 21 / 26 / 32 / 37 / 40 / 40 |
| The Hoardmonger | 14 / 49 / 124 / 173 / 206 / 206 | 32 / 87 / 151 / 191 / 221 / 221 | 28 / 93 / 169 / 213 / 247 / 247 | 17 / 62 / 145 / 195 / 231 / 231 |
| valley | 25 / 40 / 61 / 75 / 88 / 102 | 34 / 46 / 65 / 79 / 103 / 103 | 41 / 67 / 97 / 115 / 142 / 142 | 33 / 46 / 68 / 82 / 108 / 108 |
| snow field | 64 / 78 / 99 / 115 / 153 / 166 | 64 / 78 / 93 / 110 / 165 / 172 | 67 / 79 / 95 / 108 / 162 / 165 | 66 / 79 / 97 / 124 / 180 / 188 |
| ridge | 29 / 40 / 55 / 70 / 115 / 115 | 37 / 54 / 76 / 106 / 153 / 153 | 34 / 47 / 67 / 93 / 139 / 139 | 46 / 59 / 82 / 110 / 161 / 161 |
| Sentinel of Winter | 19 / 45 / 108 / 159 / 185 / 185 | 24 / 58 / 144 / 197 / 230 / 230 | 22 / 53 / 128 / 176 / 205 / 205 | 23 / 53 / 127 / 176 / 207 / 207 |
| stairs and causeway | 16 / 28 / 42 / 52 / 75 / 75 | 33 / 95 / 121 / 135 / 156 / 173 | 35 / 95 / 119 / 134 / 157 / 173 | 37 / 100 / 125 / 139 / 158 / 175 |
| Loa Speaker Nanea | 19 / 39 / 67 / 77 / 119 / 119 | 30 / 51 / 84 / 123 / 134 / 134 | 31 / 54 / 89 / 130 / 137 / 137 | 29 / 48 / 79 / 123 / 132 / 132 |
| Nalorakk | 16 / 39 / 109 / 145 / 182 / 182 | 17 / 49 / 119 / 161 / 196 / 196 | 17 / 50 / 119 / 160 / 194 / 194 | 18 / 50 / 120 / 162 / 197 / 197 |

Seconds outside boss fights by creatures in the fight: share of the seconds / DPS in millions:

| creatures | log +21 | wave | vj | ux |
|---|---|---|---|---|
| 0 | 17 % / 0.00 | 17 % / 0.00 | 16 % / 0.00 | 17 % / 0.00 |
| 1 | 15 % / 0.46 | 10 % / 0.49 | 11 % / 0.48 | 11 % / 0.48 |
| 2-3 | 10 % / 0.60 | 11 % / 0.67 | 12 % / 0.73 | 11 % / 0.65 |
| 4-7 | 18 % / 1.29 | 27 % / 1.25 | 26 % / 1.26 | 25 % / 1.19 |
| 8-11 | 18 % / 2.94 | 16 % / 2.48 | 15 % / 2.39 | 16 % / 2.41 |
| 12+ | 22 % / 4.56 | 19 % / 4.51 | 20 % / 4.14 | 20 % / 4.34 |

## Creatures' lives, +21

Per place and creature: killed / mean seconds in the fight / mean damage taken in millions / mean others still in the fight as it died. A set's cell is the mean of its keys that finished the place.

| place | creature | log +21 | wave | vj | ux |
|---|---|---|---|---|---|
| start | Thornclaw Gatherer | - | 2.0 / 75 / 20.4 / 5.4 | 2.0 / 76 / 20.4 / 7.3 | 2.0 / 75 / 20.4 / 7.2 |
|  | Snake | - | 0.1 / 0 / 0.0 / 2.0 | - | - |
| first gather | Thornclaw Gatherer | 6.0 / 65 / 20.4 / 5.8 | 4.0 / 67 / 20.4 / 5.6 | 4.0 / 69 / 20.4 / 5.8 | 4.0 / 68 / 20.4 / 5.6 |
|  | Keen-Eyed Striker | 4.0 / 60 / 18.4 / 5.5 | 5.4 / 55 / 18.5 / 8.4 | 5.2 / 57 / 18.4 / 8.0 | 5.5 / 62 / 19.3 / 7.9 |
|  | Territorial Matriarch | 2.0 / 63 / 23.5 / 5.5 | 2.0 / 59 / 23.5 / 6.5 | 2.0 / 64 / 23.8 / 4.8 | 2.0 / 63 / 23.5 / 4.3 |
|  | Curious Yearling | 4.0 / 18 / 4.9 / 17.0 | 4.0 / 22 / 4.9 / 15.6 | 4.0 / 21 / 4.9 / 15.7 | 4.0 / 22 / 4.9 / 14.8 |
|  | Earthwhisper Tender | 1.0 / 58 / 18.4 / 12.0 | 1.0 / 81 / 19.2 / 8.1 | 1.0 / 84 / 20.1 / 8.0 | 1.0 / 69 / 18.4 / 9.9 |
|  | Spirit of Hunger | 1.0 / 29 / 31.2 / 13.0 | 1.0 / 36 / 31.2 / 13.3 | 1.0 / 32 / 31.0 / 13.5 | 1.0 / 36 / 31.2 / 13.4 |
|  | Starvation Effigy | 1.0 / 8 / 2.7 / 14.0 | 1.4 / 7 / 2.7 / 16.8 | 1.1 / 5 / 2.7 / 17.6 | 1.4 / 6 / 2.7 / 16.3 |
|  | Snake | - | 1.0 / 0 / 0.0 / 14.1 | 0.9 / 0 / 0.0 / 13.6 | 0.9 / 0 / 0.0 / 13.5 |
|  | 254924 | - | 0.1 / 0 / 0.0 / 4.5 | 0.1 / 0 / 0.0 / 6.0 | 0.2 / 0 / 0.0 / 11.4 |
| second gather | Curious Yearling | 4.0 / 19 / 4.9 / 10.8 | 6.0 / 34 / 4.9 / 8.8 | 6.0 / 35 / 4.9 / 8.7 | 5.7 / 34 / 4.9 / 9.0 |
|  | Keen-Eyed Striker | 3.0 / 67 / 18.4 / 2.7 | 1.6 / 75 / 18.4 / 6.2 | 1.8 / 87 / 21.1 / 5.2 | 1.5 / 68 / 18.4 / 5.6 |
|  | Territorial Matriarch | 1.0 / 55 / 23.5 / 5.0 | 2.0 / 82 / 23.7 / 2.0 | 2.0 / 89 / 25.0 / 2.2 | 1.9 / 84 / 24.5 / 2.0 |
|  | Thornclaw Gatherer | 2.0 / 47 / 20.4 / 2.5 | 2.1 / 66 / 20.8 / 2.3 | 2.1 / 73 / 22.4 / 1.6 | 2.1 / 73 / 22.4 / 1.8 |
|  | Earthwhisper Tender | 1.0 / 42 / 18.4 / 7.0 | 1.3 / 68 / 18.9 / 3.4 | 1.3 / 69 / 20.3 / 3.3 | 1.1 / 69 / 20.6 / 4.2 |
|  | Spirit of Hunger | 1.0 / 45 / 31.4 / 6.0 | 1.1 / 60 / 33.0 / 4.7 | 1.0 / 71 / 35.3 / 3.8 | 1.0 / 63 / 34.5 / 4.4 |
|  | Starvation Effigy | 2.0 / 8 / 2.7 / 9.0 | 2.5 / 9 / 2.7 / 9.7 | 2.8 / 10 / 2.7 / 9.4 | 2.4 / 11 / 2.7 / 9.1 |
|  | Snake | - | 2.1 / 0 / 0.0 / 8.0 | 3.0 / 0 / 0.0 / 7.7 | 2.9 / 0 / 0.0 / 7.0 |
|  | 254924 | - | 1.6 / 0 / 0.0 / 8.3 | 1.9 / 0 / 0.0 / 7.2 | 1.6 / 0 / 0.0 / 7.0 |
| third gather | Thornclaw Gatherer | 2.0 / 87 / 20.4 / 2.5 | 2.0 / 84 / 20.5 / 1.8 | 2.0 / 86 / 20.5 / 1.8 | 2.0 / 76 / 20.4 / 2.5 |
|  | Territorial Matriarch | 1.0 / 93 / 23.5 / 2.0 | - | - | 0.1 / 87 / 23.4 / 1.0 |
|  | Curious Yearling | 2.0 / 44 / 4.9 / 5.5 | - | - | 0.3 / 38 / 4.9 / 5.0 |
|  | Earthwhisper Tender | 1.0 / 67 / 18.4 / 4.0 | 1.0 / 73 / 18.4 / 3.1 | 1.0 / 76 / 18.2 / 3.6 | 1.0 / 71 / 18.4 / 3.4 |
|  | 254924 | - | - | - | 0.3 / 0 / 0.0 / 4.2 |
| The Hoardmonger | The Hoardmonger | 1.0 / 206 / 149.0 / 0.0 | 0.9 / 220 / 147.2 / 0.0 | 1.0 / 227 / 146.9 / 0.0 | 1.0 / 231 / 147.1 / 0.0 |
| walk to the valley | Thornclaw Gatherer | 1.0 / 73 / 20.4 / 7.0 | 2.0 / 85 / 22.3 / 6.6 | 2.0 / 105 / 23.3 / 2.6 | 2.0 / 92 / 22.4 / 4.5 |
| valley | Thornclaw Gatherer | 5.0 / 68 / 20.4 / 6.2 | 4.0 / 78 / 22.3 / 4.1 | 4.0 / 94 / 23.5 / 4.0 | 4.0 / 83 / 22.5 / 3.7 |
|  | Territorial Matriarch | 2.0 / 72 / 23.5 / 3.0 | 3.0 / 74 / 24.6 / 9.0 | 3.0 / 89 / 25.7 / 8.0 | 3.0 / 81 / 24.8 / 8.4 |
|  | Earthwhisper Tender | 3.0 / 39 / 18.4 / 8.3 | 3.0 / 61 / 19.7 / 10.4 | 3.0 / 75 / 20.5 / 9.7 | 3.0 / 65 / 19.9 / 10.2 |
|  | Frostfang | - | 2.0 / 90 / 17.5 / 16.1 | 2.0 / 94 / 17.5 / 16.6 | 2.0 / 97 / 17.4 / 15.8 |
|  | Curious Yearling | 4.0 / 16 / 4.9 / 13.5 | 6.0 / 25 / 4.9 / 14.2 | 5.7 / 30 / 5.0 / 14.8 | 5.9 / 28 / 5.0 / 15.9 |
|  | Keen-Eyed Striker | 2.0 / 67 / 18.4 / 5.5 | 2.0 / 69 / 20.2 / 5.1 | 2.0 / 82 / 21.2 / 6.8 | 2.0 / 70 / 20.2 / 8.1 |
| snow field | Frostfang | 10.0 / 89 / 17.6 / 12.2 | 7.9 / 73 / 17.4 / 11.6 | 8.0 / 77 / 17.5 / 12.2 | 8.2 / 77 / 17.4 / 12.4 |
|  | Frigid Mauler | 4.0 / 79 / 22.5 / 6.8 | 5.6 / 71 / 22.4 / 3.6 | 5.7 / 73 / 22.4 / 3.6 | 5.3 / 78 / 22.4 / 3.7 |
|  | Territorial Matriarch | 2.0 / 103 / 23.5 / 18.0 | 1.0 / 97 / 23.5 / 10.4 | 1.0 / 99 / 23.5 / 11.6 | 1.0 / 106 / 23.5 / 8.6 |
|  | Curious Yearling | 4.0 / 44 / 4.9 / 16.0 | 2.0 / 44 / 4.9 / 16.3 | 2.3 / 45 / 4.9 / 16.3 | 2.1 / 49 / 4.9 / 18.4 |
|  | Terra Rumbler | 1.0 / 125 / 40.4 / 0.0 | 1.0 / 92 / 18.4 / 0.1 | 1.0 / 98 / 18.4 / 0.0 | 1.0 / 102 / 18.4 / 0.0 |
|  | Glacial Revenant | 1.0 / 94 / 19.4 / 4.0 | 1.1 / 68 / 19.4 / 6.0 | 1.0 / 70 / 19.4 / 8.1 | 1.1 / 68 / 19.4 / 7.9 |
|  | Avatar of Determination | 1.0 / 63 / 40.9 / 8.0 | 1.0 / 59 / 40.8 / 7.4 | 1.0 / 63 / 40.8 / 8.5 | 1.0 / 63 / 40.8 / 9.3 |
|  | Glacial Tomb | 12.0 / 5 / 1.0 / 18.2 | 5.9 / 3 / 1.0 / 17.2 | 6.9 / 4 / 1.0 / 17.0 | 6.4 / 4 / 1.0 / 17.4 |
| ridge | Frostfang | 5.0 / 60 / 17.6 / 5.8 | 5.0 / 77 / 17.5 / 5.4 | 5.0 / 69 / 17.5 / 5.2 | 5.0 / 75 / 17.5 / 5.0 |
|  | Frigid Mauler | 4.0 / 82 / 22.5 / 3.8 | 2.4 / 89 / 22.4 / 2.1 | 2.3 / 88 / 22.4 / 2.0 | 2.7 / 89 / 22.4 / 2.6 |
|  | Terra Rumbler | 1.0 / 117 / 36.5 / 6.0 | 1.0 / 165 / 18.4 / 5.6 | 1.0 / 142 / 18.4 / 5.4 | 1.0 / 154 / 18.4 / 5.6 |
|  | Avatar of Determination | 1.0 / 71 / 40.9 / 1.0 | 1.0 / 96 / 40.8 / 3.5 | 1.0 / 87 / 40.8 / 1.5 | 1.0 / 97 / 40.8 / 3.4 |
|  | Glacial Revenant | 1.0 / 45 / 19.4 / 6.0 | 1.0 / 66 / 19.4 / 4.9 | 1.0 / 57 / 19.4 / 5.1 | 1.0 / 64 / 19.4 / 3.4 |
|  | Glacial Tomb | 12.0 / 4 / 1.0 / 7.6 | 11.1 / 4 / 1.0 / 6.7 | 10.1 / 4 / 1.0 / 7.1 | 12.0 / 4 / 1.0 / 6.3 |
|  | The Winter Squall | 1.0 / 26 / 20.4 / 12.0 | 1.0 / 41 / 20.4 / 6.6 | 1.0 / 39 / 20.4 / 7.2 | 1.0 / 40 / 20.4 / 6.1 |
| Sentinel of Winter | Sentinel of Winter | 1.0 / 185 / 134.1 / 0.0 | 1.0 / 230 / 134.0 / 0.3 | 1.0 / 205 / 134.0 / 0.1 | 1.0 / 207 / 134.0 / 0.1 |
|  | Fractured Shivercore | 6.0 / 18 / 4.3 / 2.5 | 7.1 / 12 / 4.3 / 2.7 | 6.0 / 11 / 4.3 / 2.7 | 6.0 / 11 / 4.3 / 3.0 |
| walk to the stairs | Fetid Roach | - | 0.5 / 0 / 0.0 / 0.0 | 0.5 / 0 / 0.0 / 0.0 | 0.2 / 0 / 0.0 / 0.0 |
| stairs and causeway | Ruthless Totemcaller | 2.0 / 54 / 20.4 / 3.5 | 4.0 / 52 / 20.4 / 3.5 | 4.0 / 53 / 20.4 / 3.3 | 4.0 / 52 / 20.4 / 3.4 |
|  | Grizzled Warbringer | 2.0 / 73 / 34.7 / 2.0 | 3.0 / 66 / 34.7 / 1.0 | 3.0 / 65 / 34.7 / 1.4 | 3.0 / 64 / 34.7 / 1.1 |
|  | Bonded Beasttamer | 1.0 / 53 / 19.4 / 4.0 | 2.0 / 60 / 19.4 / 1.7 | 2.0 / 62 / 19.4 / 1.5 | 2.1 / 60 / 19.4 / 1.8 |
|  | Stormbound Mystic | 2.0 / 49 / 18.4 / 5.5 | 2.0 / 54 / 17.9 / 4.6 | 2.0 / 54 / 17.9 / 4.8 | 2.1 / 52 / 18.1 / 5.1 |
|  | Loyal Saberfang | 1.0 / 53 / 16.3 / 5.0 | 2.0 / 42 / 16.3 / 5.5 | 2.0 / 42 / 16.3 / 5.8 | 2.1 / 43 / 16.3 / 5.5 |
|  | Magma Totem | 6.0 / 2 / 0.0 / 8.5 | 13.4 / 1 / 0.0 / 6.5 | 13.6 / 1 / 0.0 / 6.5 | 13.6 / 1 / 0.0 / 6.6 |
| Loa Speaker Nanea | Bonded Beasttamer | 2.0 / 69 / 19.4 / 1.5 | 1.9 / 107 / 19.4 / 1.5 | 1.9 / 106 / 19.4 / 1.6 | 1.7 / 108 / 19.4 / 1.5 |
|  | Loyal Saberfang | 2.0 / 36 / 16.3 / 4.0 | 2.0 / 61 / 16.3 / 4.4 | 2.0 / 63 / 16.3 / 4.4 | 1.9 / 62 / 16.3 / 4.5 |
|  | Loa Speaker Nanea | 1.0 / 83 / 49.0 / 0.0 | - | - | - |
|  | Stormbound Mystic | 1.0 / 54 / 18.4 / 5.0 | 1.0 / 74 / 18.4 / 2.9 | 1.0 / 72 / 18.4 / 3.0 | 0.9 / 72 / 18.4 / 3.3 |
|  | Volatile Totem | 6.0 / 2 / 0.4 / 2.3 | 6.9 / 3 / 0.4 / 2.2 | 6.8 / 4 / 0.4 / 2.1 | 7.0 / 4 / 0.4 / 2.1 |

## Damage taken by place, +21

Before absorbs, the hits that landed. Per place and side the 6 largest by the greater of the two totals; all others in one row. A row is the mean of the keys that finished the place, beside the log's place; `to`: the keys that have not, read to that second of their clock, beside the log over the same seconds from its own arrival there.

| place | to | from | log +21: hits / mean hit k / total M | wave: hits / mean hit k / total M | total / log |
|---|---|---|---|---|---|
| first gather | tank | all | 161.0 / 250 / 40.3 | 106.6 / 213 / 22.7 | 0.56 |
|  |  | Territorial Matriarch melee | 20.0 / 739 / 14.8 | 13.4 / 441 / 5.9 | 0.40 |
|  |  | Thornclaw Gatherer melee | 62.0 / 186 / 11.5 | 46.6 / 186 / 8.7 | 0.75 |
|  |  | Keen-Eyed Striker melee | 55.0 / 191 / 10.5 | 26.2 / 186 / 4.9 | 0.47 |
|  |  | Earthwhisper Tender melee | 7.0 / 179 / 1.3 | 4.4 / 194 / 0.8 | 0.67 |
|  |  | Spirit of Hunger melee | 3.0 / 262 / 0.8 | 3.6 / 279 / 1.0 | 1.29 |
|  |  | Spirit of Hunger Feast of Misery 1238725 | 5.0 / 144 / 0.7 | 6.1 / 137 / 0.8 | 1.15 |
|  |  | the rest | 9.0 / 79 / 0.7 | 6.4 / 91 / 0.6 | 0.82 |
| first gather | others | all | 123.0 / 181 / 22.2 | 87.3 / 160 / 14.0 | 0.63 |
|  |  | Keen-Eyed Striker Razor Dive 1238439 | 66.0 / 162 / 10.7 | 39.7 / 151 / 6.0 | 0.56 |
|  |  | Thornclaw Gatherer Rotten Supplies 1297699 | 24.0 / 180 / 4.3 | 22.4 / 176 / 3.9 | 0.91 |
|  |  | Thornclaw Gatherer Rotten Ground 1297701 | 12.0 / 326 / 3.9 | 0.9 / 339 / 0.3 | 0.07 |
|  |  | Spirit of Hunger Feast of Misery 1238725 | 20.0 / 146 / 2.9 | 20.7 / 139 / 2.9 | 0.99 |
|  |  | Thornclaw Gatherer melee | 1.0 / 381 / 0.4 | 1.1 / 296 / 0.3 | 0.83 |
|  |  | Earthwhisper Tender Earth Bolt 1241214 | - | 0.5 / 411 / 0.2 | - |
|  |  | the rest | - | 2.0 / 167 / 0.3 | - |
| second gather | tank | all | 87.0 / 211 / 18.3 | 111.2 / 202 / 22.5 | 1.23 |
|  |  | Keen-Eyed Striker melee | 30.0 / 197 / 5.9 | 31.1 / 192 / 6.0 | 1.01 |
|  |  | Thornclaw Gatherer melee | 20.0 / 190 / 3.8 | 27.0 / 190 / 5.1 | 1.35 |
|  |  | Territorial Matriarch melee | 9.0 / 459 / 4.1 | 12.4 / 331 / 4.1 | 0.99 |
|  |  | Spirit of Hunger melee | 5.0 / 303 / 1.5 | 8.1 / 320 / 2.6 | 1.72 |
|  |  | Earthwhisper Tender melee | 1.0 / 199 / 0.2 | 9.7 / 189 / 1.8 | 9.26 |
|  |  | Spirit of Hunger Feast of Misery 1238725 | 10.0 / 163 / 1.6 | 8.0 / 162 / 1.3 | 0.80 |
|  |  | the rest | 12.0 / 96 / 1.1 | 14.9 / 107 / 1.6 | 1.40 |
| second gather | others | all | 120.0 / 158 / 18.9 | 131.7 / 154 / 20.3 | 1.07 |
|  |  | Keen-Eyed Striker Razor Dive 1238439 | 78.0 / 151 / 11.8 | 71.5 / 154 / 11.0 | 0.93 |
|  |  | Spirit of Hunger Feast of Misery 1238725 | 35.0 / 162 / 5.7 | 44.9 / 154 / 6.9 | 1.22 |
|  |  | Thornclaw Gatherer Rotten Supplies 1297699 | 6.0 / 183 / 1.1 | 7.8 / 179 / 1.4 | 1.27 |
|  |  | Earthwhisper Tender Earth Bolt 1241214 | - | 1.4 / 459 / 0.6 | - |
|  |  | Thornclaw Gatherer Rotten Ground 1297701 | 1.0 / 351 / 0.4 | 0.3 / 334 / 0.1 | 0.27 |
|  |  | Keen-Eyed Striker 6940 | - | 3.4 / 36 / 0.1 | - |
|  |  | the rest | - | 2.6 / 54 / 0.1 | - |
| third gather | tank | all | 30.0 / 198 / 5.9 | 47.9 / 205 / 9.8 | 1.65 |
|  |  | Thornclaw Gatherer melee | 7.0 / 222 / 1.6 | 20.6 / 199 / 4.1 | 2.64 |
|  |  | Territorial Matriarch melee | 6.0 / 361 / 2.2 | 8.7 / 356 / 3.1 | 1.43 |
|  |  | Curious Yearling melee | 14.0 / 112 / 1.6 | 11.9 / 101 / 1.2 | 0.76 |
|  |  | Earthwhisper Tender melee | 1.0 / 223 / 0.2 | 6.0 / 202 / 1.2 | 5.41 |
|  |  | Thornclaw Gatherer Rotten Supplies 1297699 | 2.0 / 210 / 0.4 | 0.2 / 181 / 0.0 | 0.09 |
|  |  | Thornclaw Gatherer Rotten Ground 1297701 | - | 0.5 / 320 / 0.2 | - |
| third gather | others | all | 2.0 / 220 / 0.4 | 7.9 / 223 / 1.8 | 4.02 |
|  |  | Thornclaw Gatherer Rotten Supplies 1297699 | 2.0 / 220 / 0.4 | 7.1 / 195 / 1.4 | 3.17 |
|  |  | Earthwhisper Tender Earth Bolt 1241214 | - | 0.4 / 566 / 0.2 | - |
|  |  | Thornclaw Gatherer Rotten Ground 1297701 | - | 0.3 / 358 / 0.1 | - |
|  |  | Thornclaw Gatherer melee | - | 0.1 / 438 / 0.0 | - |
| The Hoardmonger | tank | all | 178.0 / 222 / 39.5 | 156.5 / 220 / 34.5 | 0.87 |
|  |  | The Hoardmonger melee | 35.0 / 325 / 11.4 | 45.1 / 309 / 13.9 | 1.22 |
|  |  | The Hoardmonger Hearty Bellow 1235125 | 33.0 / 166 / 5.5 | 41.9 / 166 / 7.0 | 1.27 |
|  |  | Territorial Matriarch melee | 10.0 / 579 / 5.8 | 4.0 / 303 / 1.2 | 0.21 |
|  |  | The Hoardmonger Toxic Spores 1234846 | 36.0 / 120 / 4.3 | 22.3 / 172 / 3.8 | 0.89 |
|  |  | The Hoardmonger Spoiled Supplies 1234734 | 10.0 / 389 / 3.9 | 8.4 / 380 / 3.2 | 0.81 |
|  |  | The Hoardmonger Ravenous Bellow 1234681 | 22.0 / 165 / 3.6 | 22.0 / 155 / 3.4 | 0.94 |
|  |  | the rest | 32.0 / 156 / 5.0 | 12.9 / 151 / 1.9 | 0.39 |
| The Hoardmonger | others | all | 320.0 / 174 / 55.7 | 337.1 / 153 / 51.5 | 0.92 |
|  |  | The Hoardmonger Hearty Bellow 1235125 | 132.0 / 156 / 20.6 | 166.3 / 137 / 22.7 | 1.10 |
|  |  | The Hoardmonger Spoiled Supplies 1234734 | 33.0 / 419 / 13.8 | 32.9 / 399 / 13.1 | 0.95 |
|  |  | The Hoardmonger Ravenous Bellow 1234681 | 88.0 / 157 / 13.8 | 88.0 / 127 / 11.1 | 0.81 |
|  |  | The Hoardmonger Toxic Spores 1234846 | 50.0 / 94 / 4.7 | 32.3 / 98 / 3.2 | 0.67 |
|  |  | Thornclaw Gatherer Rotten Supplies 1297699 | 6.0 / 199 / 1.2 | 2.4 / 174 / 0.4 | 0.35 |
|  |  | The Hoardmonger Bonespiked 1235405 | 9.0 / 87 / 0.8 | 5.4 / 88 / 0.5 | 0.61 |
|  |  | the rest | 2.0 / 429 / 0.9 | 9.7 / 43 / 0.4 | 0.48 |
| walk to the valley | tank | all | 1.0 / 96 / 0.1 | 0.1 / 440 / 0.1 | 0.65 |
|  |  | The Hoardmonger Toxic Spores 1234846 | 1.0 / 96 / 0.1 | 0.1 / 440 / 0.1 | 0.65 |
| valley | tank | all | 142.0 / 291 / 41.3 | 131.5 / 229 / 30.1 | 0.73 |
|  |  | Territorial Matriarch melee | 26.0 / 721 / 18.7 | 18.7 / 449 / 8.4 | 0.45 |
|  |  | Thornclaw Gatherer melee | 69.0 / 197 / 13.6 | 68.3 / 200 / 13.6 | 1.00 |
|  |  | Keen-Eyed Striker melee | 28.0 / 204 / 5.7 | 22.9 / 199 / 4.6 | 0.80 |
|  |  | Earthwhisper Tender melee | 9.0 / 206 / 1.9 | 12.0 / 202 / 2.4 | 1.31 |
|  |  | Curious Yearling melee | 8.0 / 94 / 0.8 | 8.8 / 85 / 0.7 | 0.99 |
|  |  | Thornclaw Gatherer Rotten Ground 1297701 | 2.0 / 320 / 0.6 | 0.1 / 353 / 0.1 | 0.08 |
|  |  | the rest | - | 0.6 / 368 / 0.2 | - |
| valley | others | all | 77.0 / 172 / 13.3 | 62.1 / 170 / 10.6 | 0.80 |
|  |  | Keen-Eyed Striker Razor Dive 1238439 | 49.0 / 147 / 7.2 | 32.9 / 143 / 4.7 | 0.65 |
|  |  | Thornclaw Gatherer Rotten Supplies 1297699 | 24.0 / 182 / 4.4 | 25.8 / 178 / 4.6 | 1.05 |
|  |  | Keen-Eyed Striker melee | 2.0 / 448 / 0.9 | 0.1 / 475 / 0.0 | 0.04 |
|  |  | Earthwhisper Tender Earth Bolt 1241214 | - | 1.8 / 468 / 0.8 | - |
|  |  | Thornclaw Gatherer Rotten Ground 1297701 | 2.0 / 410 / 0.8 | 0.7 / 339 / 0.2 | 0.30 |
|  |  | Thornclaw Gatherer melee | - | 0.3 / 310 / 0.1 | - |
|  |  | the rest | - | 0.6 / 138 / 0.1 | - |
| snow field | tank | all | 377.0 / 190 / 71.6 | 240.0 / 185 / 44.3 | 0.62 |
|  |  | Frostfang melee | 157.0 / 118 / 18.5 | 93.6 / 117 / 11.0 | 0.59 |
|  |  | Territorial Matriarch melee | 31.0 / 545 / 16.9 | 22.9 / 429 / 9.8 | 0.58 |
|  |  | Frigid Mauler melee | 45.0 / 230 / 10.4 | 35.9 / 226 / 8.1 | 0.78 |
|  |  | Frostfang Frostbite 1265400 | 36.0 / 273 / 9.8 | 15.4 / 277 / 4.3 | 0.43 |
|  |  | Terra Rumbler melee | 23.0 / 186 / 4.3 | 12.8 / 178 / 2.3 | 0.53 |
|  |  | Terra Rumbler Rumbling Ward 1296519 | 39.0 / 95 / 3.7 | 24.1 / 92 / 2.2 | 0.60 |
|  |  | the rest | 46.0 / 175 / 8.0 | 35.4 / 187 / 6.6 | 0.82 |
| snow field | others | all | 199.0 / 124 / 24.6 | 130.7 / 114 / 14.9 | 0.60 |
|  |  | Terra Rumbler Rumbling Ward 1296519 | 156.0 / 104 / 16.2 | 94.9 / 97 / 9.2 | 0.57 |
|  |  | Glacial Revenant Cryo Surge 1239871 | 22.0 / 210 / 4.6 | 8.6 / 193 / 1.7 | 0.36 |
|  |  | Avatar of Determination Glacial Tomb 1241464 | 21.0 / 182 / 3.8 | 5.1 / 175 / 0.9 | 0.24 |
|  |  | The Winter Squall 1252825 | - | 21.4 / 143 / 3.0 | - |
|  |  | Frostfang melee | - | 0.1 / 219 / 0.0 | - |
|  |  | Avatar of Determination 6940 | - | 0.1 / 74 / 0.0 | - |
|  |  | the rest | - | 0.5 / 36 / 0.0 | - |
| ridge | tank | all | 111.0 / 193 / 21.5 | 174.5 / 177 / 31.0 | 1.44 |
|  |  | Frigid Mauler melee | 22.0 / 270 / 5.9 | 23.0 / 256 / 5.9 | 0.99 |
|  |  | Frostfang melee | 13.0 / 116 / 1.5 | 37.4 / 133 / 5.0 | 3.31 |
|  |  | Terra Rumbler Rumbling Ward 1296519 | 29.0 / 108 / 3.1 | 45.8 / 101 / 4.6 | 1.48 |
|  |  | Avatar of Determination melee | 8.0 / 461 / 3.7 | 10.0 / 436 / 4.4 | 1.18 |
|  |  | Terra Rumbler melee | 13.0 / 192 / 2.5 | 18.9 / 190 / 3.6 | 1.44 |
|  |  | The Winter Squall Harsh Winter 1309964 | 12.0 / 158 / 1.9 | 15.9 / 156 / 2.5 | 1.31 |
|  |  | the rest | 14.0 / 202 / 2.8 | 23.5 / 215 / 5.1 | 1.79 |
| ridge | others | all | 136.0 / 143 / 19.4 | 253.3 / 119 / 30.1 | 1.55 |
|  |  | Terra Rumbler Rumbling Ward 1296519 | 72.0 / 106 / 7.6 | 171.1 / 98 / 16.8 | 2.20 |
|  |  | The Winter Squall Harsh Winter 1309964 | 47.0 / 183 / 8.6 | 51.0 / 168 / 8.6 | 1.00 |
|  |  | Avatar of Determination Glacial Tomb 1241464 | 14.0 / 182 / 2.6 | 12.4 / 175 / 2.2 | 0.85 |
|  |  | Glacial Revenant Cryo Surge 1239871 | 3.0 / 196 / 0.6 | 6.8 / 198 / 1.3 | 2.29 |
|  |  | The Winter Squall 1252825 | - | 7.4 / 116 / 0.9 | - |
|  |  | Avatar of Determination 1240280 | - | 0.1 / 684 / 0.1 | - |
|  |  | the rest | - | 4.4 / 47 / 0.2 | - |
| Sentinel of Winter | tank | all | 105.0 / 213 / 22.3 | 108.9 / 231 / 25.2 | 1.13 |
|  |  | Sentinel of Winter melee | 20.0 / 393 / 7.9 | 27.2 / 418 / 11.4 | 1.45 |
|  |  | Frigid Mauler melee | 20.0 / 252 / 5.0 | 15.9 / 242 / 3.8 | 0.76 |
|  |  | Sentinel of Winter Frozen Tempest 1235658 | 24.0 / 151 / 3.6 | 27.4 / 144 / 3.9 | 1.09 |
|  |  | Frostfang melee | 31.0 / 120 / 3.7 | 18.5 / 121 / 2.2 | 0.61 |
|  |  | Frostfang Frostbite 1265400 | 3.0 / 303 / 0.9 | 3.7 / 289 / 1.1 | 1.18 |
|  |  | Terra Rumbler Rumbling Ward 1296519 | 3.0 / 93 / 0.3 | 8.6 / 96 / 0.8 | 2.94 |
|  |  | the rest | 4.0 / 232 / 0.9 | 7.6 / 242 / 1.8 | 1.99 |
| Sentinel of Winter | others | all | 129.0 / 175 / 22.5 | 170.4 / 141 / 24.0 | 1.07 |
|  |  | Sentinel of Winter Frozen Tempest 1235658 | 93.0 / 144 / 13.4 | 109.4 / 117 / 12.8 | 0.96 |
|  |  | Sentinel of Winter Glacial Torment 1235549 | 16.0 / 291 / 4.7 | 20.2 / 297 / 6.0 | 1.29 |
|  |  | Terra Rumbler Rumbling Ward 1296519 | 12.0 / 107 / 1.3 | 33.9 / 103 / 3.5 | 2.72 |
|  |  | Sentinel of Winter Frozen Tempest 1297749 | 3.0 / 660 / 2.0 | - | 0.00 |
|  |  | Fractured Shivercore Rimeshatter 1263590 | 5.0 / 246 / 1.2 | - | 0.00 |
|  |  | Sentinel of Winter Rimeshatter 1263590 | - | 4.0 / 235 / 0.9 | - |
|  |  | the rest | - | 2.9 / 258 / 0.7 | - |
| stairs and causeway | tank | all | 159.0 / 187 / 29.8 | 263.5 / 178 / 46.8 | 1.57 |
|  |  | Ruthless Totemcaller melee | 45.0 / 152 / 6.8 | 85.9 / 135 / 11.6 | 1.70 |
|  |  | Bonded Beasttamer Shoot 1246847 | 14.0 / 304 / 4.3 | 31.3 / 277 / 8.7 | 2.04 |
|  |  | Grizzled Warbringer Primal Echo 1246957 | 20.0 / 205 / 4.1 | 36.3 / 192 / 7.0 | 1.70 |
|  |  | Grizzled Warbringer Melee 1311572 | 23.0 / 173 / 4.0 | 40.1 / 162 / 6.5 | 1.63 |
|  |  | Grizzled Warbringer melee | 24.0 / 224 / 5.4 | 29.9 / 217 / 6.5 | 1.21 |
|  |  | Loyal Saberfang melee | 11.0 / 201 / 2.2 | 15.6 / 193 / 3.0 | 1.36 |
|  |  | the rest | 22.0 / 138 / 3.0 | 24.3 / 146 / 3.5 | 1.17 |
| stairs and causeway | others | all | 130.0 / 170 / 22.1 | 201.8 / 148 / 29.8 | 1.35 |
|  |  | Grizzled Warbringer Primal Echo 1246957 | 76.0 / 191 / 14.5 | 137.0 / 161 / 22.1 | 1.52 |
|  |  | Magma Totem Searing Magma 1246825 | 53.0 / 133 / 7.0 | 58.0 / 119 / 6.9 | 0.98 |
|  |  | Stormbound Mystic Lightning Bolt 1246687 | 1.0 / 567 / 0.6 | 0.5 / 552 / 0.3 | 0.49 |
|  |  | Ruthless Totemcaller melee | - | 0.4 / 239 / 0.1 | - |
|  |  | Grizzled Warbringer 6940 | - | 1.9 / 45 / 0.1 | - |
|  |  | Grizzled Warbringer Melee 1311572 | - | 0.2 / 294 / 0.1 | - |
|  |  | the rest | - | 3.9 / 66 / 0.3 | - |
| Loa Speaker Nanea | tank | all | 27.0 / 243 / 6.6 | 38.4 / 249 / 9.5 | 1.46 |
|  |  | Bonded Beasttamer Shoot 1246847 | - | 10.6 / 307 / 3.2 | - |
|  |  | Volatile Totem Volatile Flames 1309931 | 7.0 / 222 / 1.6 | 11.7 / 199 / 2.3 | 1.50 |
|  |  | Loyal Saberfang melee | 5.0 / 315 / 1.6 | 9.5 / 209 / 2.0 | 1.26 |
|  |  | Loa Speaker Nanea melee | 3.0 / 312 / 0.9 | 3.8 / 329 / 1.2 | 1.33 |
|  |  | Grizzled Warbringer Primal Echo 1246957 | 4.0 / 222 / 0.9 | - | 0.00 |
|  |  | Grizzled Warbringer Melee 1311572 | 4.0 / 177 / 0.7 | - | 0.00 |
|  |  | the rest | 4.0 / 224 / 0.9 | 2.8 / 266 / 0.7 | 0.83 |
| Loa Speaker Nanea | others | all | 56.0 / 261 / 14.6 | 57.0 / 212 / 12.1 | 0.83 |
|  |  | Volatile Totem Volatile Flames 1309931 | 27.0 / 199 / 5.4 | 45.1 / 171 / 7.7 | 1.43 |
|  |  | Loa Speaker Nanea Earthquake 1247366 | 11.0 / 480 / 5.3 | 10.0 / 409 / 4.1 | 0.78 |
|  |  | Grizzled Warbringer Primal Echo 1246957 | 16.0 / 175 / 2.8 | - | 0.00 |
|  |  | Loa Speaker Nanea Lightning Bolt 1290205 | 1.0 / 583 / 0.6 | - | 0.00 |
|  |  | Stormbound Mystic Lightning Bolt 1246687 | 1.0 / 568 / 0.6 | 0.3 / 516 / 0.1 | 0.26 |
|  |  | Bonded Beasttamer Shoot 1246847 | - | 0.2 / 470 / 0.1 | - |
|  |  | the rest | - | 1.4 / 47 / 0.1 | - |
| Nalorakk | tank | all | 95.0 / 332 / 31.6 | 110.4 / 304 / 33.5 | 1.06 |
|  |  | Bonded Beasttamer Shoot 1246847 | 45.0 / 291 / 13.1 | 55.3 / 274 / 15.1 | 1.16 |
|  |  | Nalorakk Forceful Slam 1297797 | 5.0 / 1124 / 5.6 | 6.0 / 1008 / 6.0 | 1.08 |
|  |  | Nalorakk Overwhelming Onslaught 1297793 | 18.0 / 273 / 4.9 | 18.0 / 255 / 4.6 | 0.93 |
|  |  | Echo of Nalorakk Echoing Fury 1243408 | - | 13.6 / 286 / 3.9 | - |
|  |  | Nalorakk melee | 5.0 / 512 / 2.6 | 2.9 / 466 / 1.3 | 0.52 |
|  |  | Loyal Saberfang melee | 11.0 / 199 / 2.2 | 9.7 / 181 / 1.8 | 0.80 |
|  |  | the rest | 11.0 / 293 / 3.2 | 4.9 / 155 / 0.8 | 0.23 |
| Nalorakk | others | all | 100.0 / 327 / 32.7 | 102.1 / 288 / 29.4 | 0.90 |
|  |  | Nalorakk Overwhelming Onslaught 1297793 | 72.0 / 254 / 18.3 | 71.6 / 213 / 15.3 | 0.84 |
|  |  | Nalorakk Echoing Maul 1242887 | 17.0 / 646 / 11.0 | 17.1 / 596 / 10.2 | 0.93 |
|  |  | Echo of Nalorakk Echoing Fury 1243408 | - | 10.8 / 335 / 3.6 | - |
|  |  | Nalorakk Echoing Fury 1243408 | 11.0 / 310 / 3.4 | - | 0.00 |
|  |  | Echo of Nalorakk 1255577 | - | 0.5 / 350 / 0.2 | - |
|  |  | Bonded Beasttamer 6940 | - | 1.1 / 51 / 0.1 | - |
|  |  | the rest | - | 1.1 / 93 / 0.1 | - |

## Off the route, +21

Shares of the yards the tank walks, boss fights and death left out. Off the route: outside the corridor and over 10 yd from every log's way. A log is measured against the other logs; the corridor is the reference's own way, so it counts for its second share alone. Left out of both: where every log has a straight line.

|  | off the route | outside the reference's corridor | yd left out |
|---|---|---|---|
| wave | 1 % | 18 % | 99 a key |
| vj | 2 % | 19 % | 91 a key |
| ux | 2 % | 19 % | 124 a key |
| log 22980036, the reference | 0 % | 2 % | 0 |
| 7 other logs | 0 % to 2 % | 12 % to 30 % | 0 to 85 |

| key | off the route | outside the reference's corridor | yd left out | s off | longest stretches off the route |
|---|---|---|---|---|---|
| pa | 3 % | 21 % | 64 | 12 | 81-88 s by pull 10, up to 29 yd at (4268, -5090); 69-76 s by pull 5, up to 18 yd at (4278, -5079); 58-65 s by pull 5, up to 16 yd at (4284, -5080) |
| pb | 2 % | 17 % | 71 | 11 | 333-346 s by pull 14, up to 20 yd at (4227, -5205); 362-367 s by pull 14, up to 15 yd at (4226, -5199); 105-107 s by pull 10, up to 19 yd at (4290, -5094) |
| pc | 1 % | 18 % | 70 | 7 | 130-138 s by pull 13, up to 18 yd at (4150, -5111); 268-271 s by pull 14, up to 15 yd at (4227, -5200); 238-240 s by pull 14, up to 19 yd at (4228, -5205) |
| pd | 1 % | 18 % | 67 | 7 | 544-546 s by pull 22, up to 15 yd at (4266, -5507); 102-104 s by pull 14, up to 18 yd at (4197, -5149); 24-26 s by pull 2, up to 15 yd at (4278, -5050) |
| pe | 0 % | 18 % | 83 | 4 | 253-257 s by pull 14, up to 19 yd at (4228, -5205); 662-664 s by pull 28, up to 16 yd at (4458, -5507); 16-17 s by pull 1, up to 11 yd at (4289, -5013) |
| pf | 1 % | 16 % | 80 | 8 | 228-232 s by pull 14, up to 16 yd at (4227, -5201); 32-34 s by pull 10, up to 23 yd at (4287, -5088); 219-221 s by pull 14, up to 13 yd at (4230, -5200) |
| pg | 0 % | 18 % | 88 | 1 | 216-217 s by pull 14, up to 14 yd at (4180, -5145) |
| ph | 0 % | 17 % | 170 | 1 | 16-16 s by pull 1, up to 13 yd at (4293, -5018); 22-23 s by pull 2, up to 11 yd at (4305, -5031); 602-602 s by pull 25, up to 17 yd at (4374, -5599) |
| pi | 3 % | 20 % | 92 | 18 | 55-66 s by pull 10, up to 23 yd at (4283, -5092); 582-586 s by pull 22, up to 16 yd at (4261, -5511); 187-189 s by pull 14, up to 13 yd at (4174, -5143) |
| pj | 1 % | 17 % | 156 | 9 | 211-217 s by pull 14, up to 18 yd at (4227, -5203); 240-244 s by pull 14, up to 14 yd at (4229, -5200); 182-184 s by pull 14, up to 13 yd at (4168, -5139) |
| pk | 2 % | 19 % | 74 | 9 | 28-34 s by pull 2, up to 33 yd at (4261, -5046); 39-41 s by pull 10, up to 22 yd at (4289, -5088); 639-640 s by pull 28, up to 13 yd at (4457, -5509) |
| pl | 1 % | 18 % | 137 | 7 | 276-278 s by pull 14, up to 18 yd at (4231, -5205); 220-225 s by pull 14, up to 20 yd at (4227, -5205); 244-245 s by pull 14, up to 17 yd at (4228, -5203) |
| pm | 3 % | 21 % | 97 | 18 | 314-320 s by pull 14, up to 20 yd at (4220, -5202); 58-65 s by pull 10, up to 23 yd at (4288, -5091); 583-587 s by pull 22, up to 17 yd at (4260, -5513) |
| pn | 1 % | 16 % | 134 | 5 | 136-139 s by pull 13, up to 38 yd at (4169, -5106); 116-117 s by pull 11, up to 18 yd at (4197, -5149); 16-16 s by pull 1, up to 13 yd at (4293, -5018) |

| place | nearest route pull | keys | s off the route in all | furthest from the corridor's middle |
|---|---|---|---|---|
| third gather | 14 | 9 | 39 | 20 yd at (4227, -5205) |
| first gather | 10 | 6 | 29 | 29 yd at (4268, -5090) |
| valley | 22 | 3 | 10 | 17 yd at (4260, -5513) |
| second gather | 14 | 5 | 10 | 18 yd at (4197, -5149) |
| first gather | 2 | 3 | 8 | 33 yd at (4261, -5046) |
| second gather | 13 | 2 | 6 | 38 yd at (4169, -5106) |
| first gather | 5 | 1 | 6 | 18 yd at (4278, -5079) |
| first gather | 1 | 10 | 5 | 13 yd at (4292, -5017) |
| snow field | 28 | 4 | 3 | 16 yd at (4458, -5507) |
| second gather | 11 | 1 | 1 | 18 yd at (4197, -5149) |
| snow field | 25 | 2 | 1 | 17 yd at (4374, -5599) |

Packs on no pull of the route that were woken:

| key | s | pack | spawns | yd of each member | what woke it |
|---|---|---|---|---|---|
| pb | 207 | Thornclaw Gatherer, Earthwhisper Tender x2 | 11000594, 11000600, 11000601 | DeathKnight-Blood 45, Warrior-Arms 54, Shaman-Elemental 57, Rogue-Subtlety 58, Paladin-Holy 61 | hit by the DeathKnight-Blood's Void Eruption (1310209) |
| pe | 115 | Thornclaw Gatherer, Earthwhisper Tender x2 | 11000594, 11000600, 11000601 | DeathKnight-Blood 51, Shaman-Elemental 57, Rogue-Subtlety 61, Warrior-Arms 61, Paladin-Holy 79 | hit by the DeathKnight-Blood's Void Eruption (1310209) |
| pg | 122 | Spirit of Hunger | 11000565 | Warrior-Arms 36, Shaman-Elemental 36, Rogue-Subtlety 38, Paladin-Holy 42, DeathKnight-Blood 42 | hit by the Warrior-Arms's Void Eruption (1310209), which also struck 1 creature of the fight |
| ph | 766 | Glacial Revenant x2 | 12195069, 12195070 | Rogue-Subtlety 1, Warrior-Arms 13, Paladin-Holy 15, DeathKnight-Blood 19, Shaman-Elemental 21 | hit by the Warrior-Arms's Rune of Unleashed Fire (1286970) |

## Deaths

| key | s | member | group of deaths | place | alive | killing blow | lost in 8 s (of maximum health) | party | ready, not pressed | server stall before |
|---|---|---|---|---|---|---|---|---|---|---|
| pa +21 | 1084 | Warrior-Arms | starts | Sentinel of Winter | 7 | Sentinel of Winter melee, boss | Sentinel of Winter melee x1 100 %, Terra Rumbler Rumbling Ward x3 35 % | - | Die by the Sword, healer's Blessing of Sacrifice, healer's Lay on Hands | - |
| pb +21 | 103 | Rogue-Subtlety | starts | first gather | 0 | Keen-Eyed Striker Razor Dive, pull 7, outside the gather | Keen-Eyed Striker Razor Dive x9 151 % | - | Crimson Vial, healer's Blessing of Sacrifice, healer's Blessing of Protection, healer's Lay on Hands | - |
| pb +21 | 227 | Shaman-Elemental | starts | second gather | 11 | Earthwhisper Tender Earth Bolt, no route pull | Earthwhisper Tender Earth Bolt x4 120 % | - | Earth Elemental, healer's Blessing of Sacrifice, healer's Blessing of Protection, healer's Lay on Hands, healer's Aura Mastery | - |
| pe +21 | 484 | Shaman-Elemental | starts | The Hoardmonger | 1 | The Hoardmonger Hearty Bellow, boss | The Hoardmonger Hearty Bellow x7 148 %, The Hoardmonger Toxic Spores x2 16 % | - | Earth Elemental, healer's Blessing of Sacrifice, healer's Lay on Hands | - |
| pe +21 | 1050 | Paladin-Holy | starts | Sentinel of Winter | 1 | Sentinel of Winter Raging Squall, boss | Sentinel of Winter Raging Squall x1 90 %, Sentinel of Winter Glacial Torment x1 12 % | - | Divine Shield, Lay on Hands, Stoneform | - |
| pg +21 | 809 | Shaman-Elemental | starts | ridge | 10 | Avatar of Determination Glacial Tomb, pull 33, in the gather | Avatar of Determination Glacial Tomb x5 58 %, Avatar of Determination 1240280 x1 35 % | - | Earth Elemental, Stoneform, healer's Blessing of Sacrifice | - |
| pk +21 | 783 | Rogue-Subtlety | starts | ridge | 9 | Avatar of Determination Glacial Tomb, pull 33, in the gather | Avatar of Determination Glacial Tomb x5 73 %, The Winter Squall 1252825 x6 70 % | - | Stoneform, healer's Blessing of Sacrifice | - |
| pm +21 | 187 | Shaman-Elemental | starts | second gather | 2 | Keen-Eyed Striker Razor Dive, pull 10, in the gather | Keen-Eyed Striker Razor Dive x8 122 %, Spirit of Hunger Feast of Misery x4 56 % | - | Earth Elemental, healer's Blessing of Sacrifice, healer's Blessing of Protection | - |

## Gathers

| key | set | gathers | median pack | packs of 8+ | largest | median draw s | forced | % of 5 s windows with 4+ / 8+ / 12+ struck |
|---|---|---|---|---|---|---|---|---|
| +21 | wave | 113 | 13.0 | 71 | 23 | 28.0 | 79 | 78 / 45 / 26 |
| +21 | vj | 112 | 13.0 | 69 | 23 | 29.2 | 78 | 76 / 43 / 26 |
| +21 | ux | 112 | 12.0 | 77 | 23 | 30.1 | 79 | 78 / 45 / 26 |
| +21 | log | 16 (4 or more creatures) | - | - | - | - | - | 74 / 51 / 29 |

The planner's death chance against the deaths of the gather:

| key | set | chance | gathers | expected with a death | with a death | deaths |
|---|---|---|---|---|---|---|
| +21 | wave | 0.10-0.15 | 4 | 0.6 | 0 | 0 |
| +21 | wave | 0.15-0.20 | 11 | 1.8 | 0 | 0 |
| +21 | wave | 0.20-0.25 | 4 | 0.9 | 1 | 1 |
| +21 | wave | 0.25-0.32 | 11 | 3.1 | 3 | 3 |
| +21 | wave | 0.32-0.40 | 44 | 15.8 | 1 | 1 |
| +21 | wave | 0.40-1.00 | 24 | 10.8 | 1 | 1 |
| +21 | vj | 0.10-0.15 | 3 | 0.4 | 0 | 0 |
| +21 | vj | 0.15-0.20 | 10 | 1.6 | 0 | 0 |
| +21 | vj | 0.20-0.25 | 8 | 1.8 | 1 | 1 |
| +21 | vj | 0.25-0.32 | 13 | 3.8 | 0 | 0 |
| +21 | vj | 0.32-0.40 | 41 | 14.9 | 1 | 2 |
| +21 | vj | 0.40-1.00 | 23 | 10.7 | 5 | 24 |
| +21 | ux | 0.10-0.15 | 3 | 0.4 | 0 | 0 |
| +21 | ux | 0.15-0.20 | 10 | 1.7 | 0 | 0 |
| +21 | ux | 0.20-0.25 | 7 | 1.6 | 1 | 2 |
| +21 | ux | 0.25-0.32 | 7 | 2.0 | 1 | 1 |
| +21 | ux | 0.32-0.40 | 44 | 15.8 | 4 | 9 |
| +21 | ux | 0.40-1.00 | 27 | 12.9 | 1 | 2 |

The tank's own part of that chance against its deaths (beside: gathers that join a fight that runs):

| key | set | tank's chance | gathers | beside | expected tank deaths | tank died | wipes with it |
|---|---|---|---|---|---|---|---|
| +21 | wave | 0.00-0.05 | 32 | 9 | 1.2 | 0 | 0 |
| +21 | wave | 0.05-0.10 | 22 | 3 | 1.5 | 0 | 0 |
| +21 | wave | 0.10-0.15 | 29 | 0 | 3.4 | 0 | 0 |
| +21 | wave | 0.15-0.20 | 10 | 9 | 1.7 | 0 | 0 |
| +21 | wave | 0.20-0.25 | 4 | 4 | 0.8 | 0 | 0 |
| +21 | wave | 0.25-0.32 | 1 | 0 | 0.2 | 0 | 0 |
| +21 | vj | 0.00-0.05 | 38 | 9 | 1.4 | 3 | 3 |
| +21 | vj | 0.05-0.10 | 21 | 1 | 1.4 | 0 | 0 |
| +21 | vj | 0.10-0.15 | 27 | 2 | 3.2 | 1 | 1 |
| +21 | vj | 0.15-0.20 | 12 | 10 | 2.1 | 0 | 0 |
| +21 | ux | 0.00-0.05 | 32 | 9 | 1.2 | 1 | 1 |
| +21 | ux | 0.05-0.10 | 27 | 3 | 1.8 | 1 | 0 |
| +21 | ux | 0.10-0.15 | 26 | 2 | 3.1 | 0 | 0 |
| +21 | ux | 0.15-0.20 | 9 | 6 | 1.6 | 0 | 0 |
| +21 | ux | 0.20-0.25 | 4 | 2 | 0.8 | 0 | 0 |

Seconds a wipe costs, from the start of the lost fight to the next gather:

| key | set | wipes | median s | longest s |
|---|---|---|---|---|
| +21 | vj | 5 | 357 | 473 |
| +21 | ux | 1 | 406 | 406 |

Gathers by the planner's reason for its choice (seconds: from the tank's first step to the end of the fight or the next gather):

| key | set | reason | gathers | mean creatures planned | expected with a death | with a death | deaths | wipes | mean s |
|---|---|---|---|---|---|---|---|---|---|
| +21 | wave | given | 98 | 14.4 | 33.0 | 6 | 6 | 0 | 142 |
| +21 | vj | given | 98 | 14.3 | 33.3 | 7 | 27 | 4 | 142 |
| +21 | ux | given | 98 | 14.0 | 34.5 | 7 | 14 | 1 | 139 |

The gathers of wave at a chance of 0.25 and over, or with a death:

| key | s | place | route pulls | creatures planned | pack at the stand | reason | chance | seconds | deaths | wipes |
|---|---|---|---|---|---|---|---|---|---|---|
| pa +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 18 | given | 0.37 | 75 | 0 | 0 |
| pa +21 | 82 | first gather | 10, 11, 12, 13 | 24 | 13 | given | 0.34 | 97 | 0 | 0 |
| pa +21 | 536 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.47 | 95 | 0 | 0 |
| pa +21 | 632 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 25 | - | given | 0.32 | 232 | 0 | 0 |
| pa +21 | 913 | ridge | 32, 33, 34 | 8 | - | given | 0.35 | 419 | 1 | 0 |
| pa +21 | 1437 | stairs and causeway | 38, 39 | 8 | 10 | given | 0.42 | 81 | 0 | 0 |
| pb +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 18 | given | 0.37 | 88 | 0 | 0 |
| pb +21 | 96 | first gather | 10, 11, 12, 13 | 12 | 16 | given | 0.32 | 204 | 1 | 0 |
| pb +21 | 607 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.49 | 136 | 0 | 0 |
| pb +21 | 743 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 30 | 23 | given | 0.33 | 141 | 0 | 0 |
| pb +21 | 1377 | stairs and causeway | 38, 39 | 8 | 10 | given | 0.34 | 78 | 0 | 0 |
| pc +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 18 | given | 0.37 | 85 | 0 | 0 |
| pc +21 | 92 | first gather | 10, 11, 12, 13 | 12 | 13 | given | 0.41 | 104 | 0 | 0 |
| pc +21 | 514 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.48 | 101 | 0 | 0 |
| pc +21 | 615 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 27 | 23 | given | 0.35 | 148 | 0 | 0 |
| pc +21 | 780 | snow field | 31, 32, 33, 34 | 8 | - | given | 0.27 | 409 | 0 | 0 |
| pc +21 | 1293 | stairs and causeway | 38, 39 | 8 | 10 | given | 0.35 | 79 | 0 | 0 |
| pd +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 19 | given | 0.37 | 81 | 0 | 0 |
| pd +21 | 88 | first gather | 10, 11, 12, 13 | 21 | 13 | given | 0.41 | 92 | 0 | 0 |
| pd +21 | 514 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.48 | 113 | 0 | 0 |
| pd +21 | 627 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 27 | 23 | given | 0.36 | 146 | 0 | 0 |
| pd +21 | 791 | snow field | 31, 32, 33, 34 | 8 | - | given | 0.26 | 381 | 0 | 0 |
| pd +21 | 1279 | stairs and causeway | 38, 39 | 8 | 10 | given | 0.35 | 88 | 0 | 0 |
| pe +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 18 | given | 0.37 | 74 | 0 | 0 |
| pe +21 | 82 | first gather | 10, 11, 12, 13 | 22 | 15 | given | 0.42 | 124 | 0 | 0 |
| pe +21 | 497 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.49 | 104 | 0 | 0 |
| pe +21 | 600 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 29 | 23 | given | 0.34 | 150 | 0 | 0 |
| pe +21 | 766 | snow field | 31, 32, 33, 34 | 8 | - | given | 0.25 | 357 | 1 | 0 |
| pe +21 | 1237 | stairs and causeway | 38, 39 | 8 | 8 | given | 0.36 | 88 | 0 | 0 |
| pf +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 18 | given | 0.37 | 84 | 0 | 0 |
| pf +21 | 91 | first gather | 10, 11, 12, 13 | 19 | 13 | given | 0.36 | 99 | 0 | 0 |
| pf +21 | 556 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.51 | 100 | 0 | 0 |
| pf +21 | 656 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 25 | 23 | given | 0.39 | 138 | 0 | 0 |
| pf +21 | 1312 | stairs and causeway | 38, 39 | 8 | 9 | given | 0.36 | 99 | 0 | 0 |
| pg +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 18 | given | 0.37 | 70 | 0 | 0 |
| pg +21 | 78 | first gather | 10, 11, 12, 13 | 15 | 13 | given | 0.31 | 134 | 0 | 0 |
| pg +21 | 521 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.47 | 91 | 0 | 0 |
| pg +21 | 613 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 30 | 23 | given | 0.39 | 154 | 0 | 0 |
| pg +21 | 780 | snow field | 31, 32, 33, 34 | 8 | - | given | 0.26 | 397 | 1 | 0 |
| pg +21 | 1290 | stairs and causeway | 38, 39 | 8 | 10 | given | 0.40 | 83 | 0 | 0 |
| ph +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 19 | given | 0.37 | 91 | 0 | 0 |
| ph +21 | 99 | first gather | 10, 11, 12, 13 | 12 | 13 | given | 0.46 | 104 | 0 | 0 |
| ph +21 | 471 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.45 | 91 | 0 | 0 |
| ph +21 | 562 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 27 | 23 | given | 0.34 | 177 | 0 | 0 |
| ph +21 | 1324 | stairs and causeway | 38, 39 | 8 | 10 | given | 0.33 | 70 | 0 | 0 |
| pi +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 19 | given | 0.37 | 79 | 0 | 0 |
| pi +21 | 87 | first gather | 10, 11, 12, 13 | 24 | 13 | given | 0.34 | 96 | 0 | 0 |
| pi +21 | 547 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.50 | 103 | 0 | 0 |
| pi +21 | 650 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 28 | 23 | given | 0.37 | 139 | 0 | 0 |
| pi +21 | 815 | snow field | 31, 32, 33, 34 | 8 | - | given | 0.26 | 400 | 0 | 0 |
| pi +21 | 1313 | stairs and causeway | 38, 39 | 8 | 10 | given | 0.39 | 89 | 0 | 0 |
| pj +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 18 | given | 0.37 | 65 | 0 | 0 |
| pj +21 | 72 | first gather | 10, 11, 12, 13 | 23 | 13 | given | 0.33 | 104 | 0 | 0 |
| pj +21 | 486 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.41 | 95 | 0 | 0 |
| pj +21 | 581 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 29 | 23 | given | 0.40 | 146 | 0 | 0 |
| pj +21 | 1239 | stairs and causeway | 38, 39 | 8 | 9 | given | 0.37 | 80 | 0 | 0 |
| pk +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 19 | given | 0.37 | 87 | 0 | 0 |
| pk +21 | 94 | first gather | 10, 11, 12, 13 | 12 | 13 | given | 0.39 | 99 | 0 | 0 |
| pk +21 | 474 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.48 | 102 | 0 | 0 |
| pk +21 | 575 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 26 | 23 | given | 0.34 | 152 | 0 | 0 |
| pk +21 | 746 | snow field | 31, 32, 33, 34 | 8 | - | given | 0.23 | 396 | 1 | 0 |
| pk +21 | 1249 | stairs and causeway | 38, 39 | 8 | 10 | given | 0.34 | 86 | 0 | 0 |
| pl +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 18 | given | 0.37 | 80 | 0 | 0 |
| pl +21 | 87 | first gather | 10, 11, 12, 13 | 19 | 14 | given | 0.37 | 92 | 0 | 0 |
| pl +21 | 538 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.44 | 117 | 0 | 0 |
| pl +21 | 656 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 29 | 23 | given | 0.33 | 175 | 0 | 0 |
| pl +21 | 936 | ridge | 32, 33, 34 | 8 | - | given | 0.28 | 394 | 0 | 0 |
| pl +21 | 1439 | stairs and causeway | 38, 39 | 8 | 10 | given | 0.38 | 79 | 0 | 0 |
| pm +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 18 | given | 0.37 | 86 | 0 | 0 |
| pm +21 | 94 | first gather | 10, 11, 12, 13 | 14 | 14 | given | 0.41 | 109 | 1 | 0 |
| pm +21 | 549 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.53 | 105 | 0 | 0 |
| pm +21 | 654 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 23 | 23 | given | 0.40 | 147 | 0 | 0 |
| pm +21 | 818 | snow field | 31, 32, 33, 34 | 8 | - | given | 0.27 | 377 | 0 | 0 |
| pm +21 | 1303 | stairs and causeway | 38, 39 | 8 | 10 | given | 0.38 | 428 | 0 | 0 |
| pn +21 | 7 | start | 1, 2, 3, 4, 5, 6, 7, 8, 9 | 18 | 19 | given | 0.37 | 87 | 0 | 0 |
| pn +21 | 94 | first gather | 10, 11, 12, 13 | 12 | 12 | given | 0.42 | 102 | 0 | 0 |
| pn +21 | 503 | walk to the valley | 16, 17, 18, 19, 20, 21 | 17 | 17 | given | 0.48 | 119 | 0 | 0 |
| pn +21 | 622 | valley | 22, 23, 24, 25, 26, 27, 28, 29, 30 | 25 | 23 | given | 0.33 | 153 | 0 | 0 |
| pn +21 | 793 | snow field | 31, 32, 33, 34 | 8 | - | given | 0.27 | 339 | 0 | 0 |
| pn +21 | 1240 | stairs and causeway | 38, 39 | 8 | 10 | given | 0.33 | 78 | 0 | 0 |

## Seconds out of combat

Mean per key.

| key | set | all | walk | draw | wait, no cause named | recover | hold: walk | server stall | passage | gate use | hold: healers | shelter | patrol | hold: pull |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| +21 | wave | 187 | 74 | 51 | 17 | 10 | 9 | 9 | 6 | 4 | 4 | 2 | 0 | - |
| +21 | vj | 189 | 75 | 51 | 15 | 22 | 8 | 6 | 5 | 3 | 3 | 1 | - | 1 |
| +21 | ux | 186 | 76 | 51 | 12 | 11 | 8 | 10 | 6 | 1 | 4 | 2 | 0 | 5 |

Fight seconds outside boss fights with 4 creatures or fewer, by the planner's last answer to whether the next pull is brought to that fight (mean per key):

| key | set | all | boss_closed | gathers | none_left | walks to the next pull | jailer | a pull comes | passage | shelter | summoner | opener | fought_short | no_pack |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| +21 | wave | 290 | 70 | 64 | 31 | 30 | 19 | 19 | 9 | 8 | 7 | 6 | 6 | 5 |
| +21 | vj | 324 | 70 | 59 | 31 | 31 | 20 | 21 | 11 | 9 | 8 | 7 | 6 | 2 |
| +21 | ux | 293 | 69 | 73 | 17 | 29 | 25 | 16 | 10 | 8 | 6 | 6 | 6 | 5 |

The same of wave per place:

| key | place | seconds | answers |
|---|---|---|---|
| +21 | Loa Speaker Nanea | 111 | boss_closed 70, gathers 26, walks to the next pull 9, fought_short 3, member_health 2, fight_long 0 |
| +21 | ridge | 44 | jailer 19, a pull comes 10, gathers 8, no_pack 2, walks to the next pull 1, fought_short 1 |
| +21 | stairs and causeway | 39 | walks to the next pull 7, none_left 7, summoner 7, opener 6, gathers 6, member_health 1 |
| +21 | snow field | 29 | shelter 8, passage 7, walks to the next pull 7, no_pack 2, gathers 1, a pull comes 1 |
| +21 | third gather | 25 | none_left 15, a pull comes 4, walks to the next pull 2, gathers 1, boss_wakes 1, boss_floor 1 |
| +21 | second gather | 21 | none_left 9, gathers 6, walks to the next pull 2, a pull comes 1, recovery 1, no_pack 0 |
| +21 | valley | 9 | gathers 6, walks to the next pull 3, far 0, dead 0, no_pack 0 |
| +21 | first gather | 9 | gathers 6, a pull comes 2, far 1, walks to the next pull 0, chance_40%_over_20%_damage 0, no_pack 0 |

Waits of 20 s and more of wave (7; the longest 10):

| key | s | seconds | place | the tank's rows | reasons |
|---|---|---|---|---|---|
| pa +21 | 280 | 36 | third gather | pull.stand_reason:, carry.round:clear, gate.pick: | none, walk |
| pd +21 | 277 | 33 | third gather | pull.capacity:incoming, pull.stand_reason:, carry.round:clear | no_pack, none, walk |
| pf +21 | 295 | 33 | third gather | pull.stand_reason:, pull.capacity:incoming, carry.round:clear | none, walk, no_pack |
| pl +21 | 284 | 32 | third gather | pull.capacity:incoming, pull.stand_reason:, carry.round:clear | none, walk |
| pi +21 | 291 | 31 | third gather | pull.capacity:incoming, pull.stand_reason:, carry.round:clear | none, walk, no_pack |
| pl +21 | 838 | 30 | snow field | pull.stand_reason:, passage.member:passed, passage.result:passed | Mabredapl 100% mana 69% health, healers, passage |
| pl +21 | 869 | 23 | snow field | pull.stand_reason: | healers |

## mplus-compare

Not run: see the notes under Sources.

## Sources

- wave: `/home/accoleon/wowmidnight-runtime/evidence/i1903vn-reach/wave/bots-events.sqlite.zst` run 2, build 6ca997423ae1
- vj: `/home/accoleon/wowmidnight-runtime/evidence/i1903vj-plus21/wave/bots-events.sqlite.zst` run 3, build 2d0417f62aac
- ux: `/home/accoleon/wowmidnight-runtime/evidence/i1903ux-reach/wave/bots-events.sqlite.zst` run 3, build 0c3ab3c87179
- log 22980036: +21, 1518 s, 3 deaths
- mplus-compare is left out: --no-compare
- logs 22759760, 27702609 cannot be read: their creatures do not count for *Pulls no log makes*
