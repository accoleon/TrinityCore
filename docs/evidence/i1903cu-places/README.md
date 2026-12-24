# i1903cu-places: one danger map and one assignment of places per party (item 1903)

Base 8a8e93123bf. Eight +24 keys a wave, Den of Nalorakk, the party of run 26968381.

| wave | build | stage | played to |
|---|---|---|---|
| w1 | 13f655b8e7b | set24x8 (from the start) | 560 s |
| w2 | 28ce0166c68 | i1903ch's snow24x8 | 380 s |
| w3 | bc4afd5a5cf | set24x8 | 960 s |

The last commit (be501a8cd28, the repeated reach step) is built, booted and unit tested; no wave has played it.
A first w3 on ae0c313624b was stopped while its parties were being staged; nothing of it was read.

Compared with: lq17-lq22 (48 full keys, run 4 of each archive), i1903co-gather w3, i1903ch w2 and w4, i1903cq-pulverize w3.

## Tables (`tables/`)

| file | reader | what |
|---|---|---|
| by-place-560s.txt, base-960s.txt, w3-960s.txt | cmp.py | deaths, wipes, damage, walking, distances, moves by order / own search, by place |
| ground.txt | ground.py | hits of Rotten Ground 1297701, Toxic Spores 1234846, Bonespiked 1235405 a living member-minute |
| strike.txt | strike.py | escapes from Pulverize 1240280: replaced, spot given up, hits |
| snow.txt | snow.py | 120 s from the first strike of the snow gather |
| cryo-surge.txt | cryo2.py | every Cryo Surge 1239860 aura: what its bearer did, who was struck |
| orders-w*.txt | ord.py | the life of the place orders |
| after-a-step.txt | after.py | deaths and damage within 4 s of a step out of a danger |
| healer.txt | healer.py | healing, walking, reach orders |
| cost.txt | cost.py | `bots perf` with 35 bots and more |

## Result

- Deaths are not lower. First pull to the end of the boss, 560 s: w1 13, w3 24; lq17-lq22 21, 12, 4, 17, 11, 14.
- Pulverize: spots given up 0 in w3 (7-20 a base set over the same 960 s); escapes replaced 3 of 80 (29 of 433 in the base).
- Rotten Ground hits a member-minute, no tank: w1 0.038, w3 0.065; base 0.052-0.105.
- The starters of the deaths are the Bellows, Spoiled Supplies, Earth Bolt and loose creatures: no place in reach answers them.
