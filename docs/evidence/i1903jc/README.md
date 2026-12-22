# i1903jc: Nalorakk (encounter 3209) second by second against the stored kills (item 1903)

Base: slice/i1903iy db30022df18. Its wave 1 had 0 kills in 4 first pulls at +20 (wipes 229 to 378 s, first deaths 21 to 113 s).
Parties: `../i1903ea/den-key20.stage` and `den-key24.stage` with `--suffix`, then `.bots atboss Viadok<suffix> 13 1 3209` once the keystone runs
(`wave.sh`); `GatherLearn = 0`, `GatherMaxCreatures = 10`. References: 24 stored Warcraft Logs kills at +2 to +25 and mplus-ref 26582959 (+24, 223 s).

## First pulls

`readers/pulls.py` over the archives (`pulls.txt`: every party with its first death). Each wave is one sample per party on one build. A party whose first
pull had not ended when the server was restarted is not counted, so some waves count fewer than 8 and 4.

| wave | build | +20 kills / first pulls | without a death | kill s | +24 kills / first pulls | kill s |
|---|---|---|---|---|---|---|
| i1903iy wave 1 | as reported there | 0 / 4 | 0 | - | - | - |
| w1 | c3569055eed | 0 / 3 | 0 | - | - | - |
| w2 | 01c79c00135 | 0 / 8 | 0 | - | - | - |
| w3 | d613bdb2b4b | 7 / 8 | 0 | 170, 180, 208, 211, 211, 272, 517 | 0 / 3 | - |
| w4 | 70f797ea4ba | 7 / 8 | 3 | 179, 182, 182, 188, 214, 255, 277 | 0 / 2 | - |
| w5 | 7c2962b2558 | 5 / 7 | 1 | 184, 192, 197, 210, 229 | 0 / 4 | - |
| w6 | own defensives at a mark | 6 / 8 | 4 | 177, 189, 194, 196, 196, 272 | 1 / 4 | 253 |
| w7 | 527ed481d79 | 5 / 7 | 3 | 163, 176, 181, 196, 263 | 0 / 3 | - |
| w8 | 38b3e59901f | 1 / 2 | 0 | 251 | 0 / 1 | - |
| w9 | 9f4807d909c | 6 / 7 | 3 | 178, 180, 188, 199, 206, 207 | 0 / 3 | - |
| w10 | ee443e7b27d | 3 / 6 | 2 | 184, 200, 204 | 0 / 3 | - |
| w11 | 6ffa33a50b2 | 6 / 7 | 4 | 170, 194, 197, 204, 226, 303 | 0 / 4 | - |
| w12 | ee6bafb845a | 5 / 8 | 2 | 188, 198, 203, 220, 272 | 2 / 4 | 282, 377 |
| w13 | 7b124731e07 | 6 / 8 | 4 | 199, 201, 202, 222, 606, 637 | 0 / 4 | - |

At +20 the step is between waves 2 and 3 (0 of 11, then 14 of 16 in waves 3 and 4). **The later builds have not shown more kills at +20**: 16 of 22 in waves 5 to 7 and
26 of 36 in waves 9 to 13, which is inside what waves this size vary by; what grew is the share of kills without a death (3 of 14 in waves 3 and 4, 15 of 26 in waves 9 to 13).
At +24 0 of 9 before the own defensives (waves 3 to 5) and 3 of 26 since (253, 282 and 377 s; reference 223 s). Wave 8 was stopped early: its build was worse.

## The fight, 65 s cycle from the pull

Echoing Maul 5 / 30 (three marks, 4 s, an Echo stays at each), Overwhelming Onslaught 13 / 38 (7 s cast, hits at 8, 9 and 10 s, the last throws everyone 10 yd
straight away from him), Forceful Slam 23 / 48, Echoing Fury 54.

- **1242887** is the area of a mark (and of every standing Echo's own cast): 8 yd to the member's centre. **1297793** is the Onslaught's hit, 80 % less inside
  Zul'jarra's barrier 1261781, which begins 3.5 yd before her: of the kills' 173 hits taken 0.5 yd or more nearer him than her, 171 were covered.
- Size without reductions, +20 / +24: Maul 1007k / 1466k, Onslaught 1646k / 2409k, Slam 3031k / 5929k. Ours match; the key scaling is right.
- **His swings are right.** Between casts he swings at about 0.5, 2.5, 4.5, 11, 36, 66, 68, 76 and 101 s of ours and the same pattern in the kills
  (`readers/refswings.py`); the kills at +20 and above were pulled together with other creatures, whose swings are the rest of the 14 to 22 a minute.

## Causes, by evidence

Wrong mechanic (script, data):

1. **Echoing Maul reached 1.5 yd too far** (the member's combat reach was added): 0 of 34 members of the kills at 8.5 to 9.5 yd were struck; ours were.
2. **Onslaught was reduced by armor**; in the kills it is not (`readers/armor.py`).
3. **Zul'jarra's barrier**: began at her and not 3.5 yd before her, missed stealthed members, and ended before the hits when the server stood still for 2 to 3 s.
4. **Nalorakk's combat reach** is 8.07 yd: melee dealers reach him from her cover, as in the kills (9.0 yd at the median through the Onslaught).

Bots:

5. **The party ran to Zul'jarra's old place** in the first tick of the Onslaught (she leaps with the cast): 45 yd off, at the arena's door. Whoever got past the door had no
   path back and took no further part in the fight. Members without a path stand in six pulls (`readers/nopath.py`, and party kf of wave 8 by its trace). Four of the six had also begun
   with members outside (cause 10), so this cause alone is shown for two: kw (24 s) and kf (53 s), both +24. The commit message of 6ffa33a50b2 counts all six.
6. **The cover was read from the wrong spell slot**, so most members stood outside it for the first hit.
7. **The last hit threw members onto an Echo** (Spectral Slash 1255577, 12 s, doubling with each touch): the most frequent blow in long fights. The kills have the nearest Echo 16 to
   22 yd from the line of the throw. The tank now holds him by a clear lane, drops go to his far side, and the guide's five `tank_at` rows walk him from the edge over the floor.
8. **No own defensive at a mark**: at +24 a Maul takes most of a dealer's health. In the kills 33 of 34 Outlaw marks have Feint or Evasion up, 21 of 22 Arms marks at +21 and
   above a defensive. Feint was then also spent on a Slam its caster had already left, and 6.2 s before a mark it lasts 6 s for.
9. **A bearer left its fresh Echo through the next one**, whose Maul landed 0.3 s later.
10. **He was pulled with members outside.** The countdown waited 35 s for a member far away and then pulled; the door closed on it (`readers/shutout.py`).

## Lanes and Slash touches

`readers/lanecmp.py`, `readers/slashctx.py`: nearest Echo to the throw with nine Echoes standing, and first touches in the wave.

| wave | Onslaughts with nine Echoes | an Echo within 4.5 yd of the throw | median yd | first touches in the wave |
|---|---|---|---|---|
| w4 | 41 | 3 | 6.2 | 26 |
| w6 | 65 | 19 | 5.3 | 38 |
| w7 | 45 | 14 | 6.1 | 36 |
| w9 | 37 | 9 | 6.3 | 31 |
| w10 | 30 | 8 | 7.0 | 22 |
| w11 | 52 | 9 | 5.6 | 28 |
| w12 | 60 | 5 | 7.7 | 30 |
| w13 | 69 | 18 | 6.0 | 44 |
| 22 of the kills | 22 | 0 | 20.1 | - |

The tank's turn past a blocked lane is in waves 11 to 13: 32 of 181 against 17 of 67 in waves 9 and 10. Wave 12 looked solved (5 of 60) and wave 13 did not (18 of 69): this is **not
corrected**. The kills drop the marks and hold him so that no Echo is near the line at all.

## Abilities

`readers/abilities.py` (first pulls to their first death or end; the kills whole). A "hit" is before absorbs; ours is after the member's own reductions, the kills' before them.

```
== ours +20: 8 fights, 156 s each
   melee                   tank  3.47/min  other member  0.00/min  hit    1034k  party    7.5k/s
   Echoing Maul            tank  0.05/min  other member  1.56/min  hit     575k  party   60.3k/s
   Overwhelming Onslaught  tank  5.34/min  other member  5.34/min  hit     229k  party   97.9k/s
   Forceful Slam           tank  1.59/min  other member  0.00/min  hit    2132k  party   53.2k/s
   Echoing Fury            tank  1.83/min  other member  1.48/min  hit     304k  party   39.4k/s
   Spectral Slash          tank  0.34/min  other member  0.75/min  hit     312k  party   16.1k/s
   scream                  tank  0.10/min  other member  0.10/min  hit     367k  party    2.9k/s
== kills +19 to +21: 3 fights, 172 s each
   melee                   tank 13.83/min  other member  0.00/min  hit     654k  party   25.6k/s
   Echoing Maul            tank  0.12/min  other member  1.39/min  hit    1018k  party   55.7k/s
   Overwhelming Onslaught  tank  5.58/min  other member  5.58/min  hit    1646k  party  106.1k/s
   Forceful Slam           tank  1.51/min  other member  0.00/min  hit    3031k  party   18.0k/s
   Echoing Fury            tank  2.67/min  other member  0.90/min  hit     327k  party   26.8k/s
   Spectral Slash          tank  0.00/min  other member  0.00/min  hit       0k  party    0.0k/s
   scream                  tank  0.00/min  other member  0.00/min  hit       0k  party    0.0k/s
== ours +24: 4 fights, 41 s each
   melee                   tank  7.28/min  other member  0.09/min  hit    1629k  party   41.5k/s
   Echoing Maul            tank  0.00/min  other member  1.73/min  hit     740k  party   73.1k/s
   Overwhelming Onslaught  tank  5.46/min  other member  4.92/min  hit     289k  party  114.0k/s
   Forceful Slam           tank  1.82/min  other member  0.00/min  hit    2522k  party   82.5k/s
   Echoing Fury            tank  1.09/min  other member  0.27/min  hit     418k  party   15.5k/s
   Spectral Slash          tank  0.00/min  other member  1.37/min  hit     405k  party   38.4k/s
   scream                  tank  0.00/min  other member  0.00/min  hit       0k  party    0.0k/s
== kills +23 to +25: 3 fights, 229 s each
   melee                   tank 22.05/min  other member  0.00/min  hit     863k  party   67.3k/s
   Echoing Maul            tank  0.00/min  other member  1.37/min  hit    1478k  party   73.0k/s
   Overwhelming Onslaught  tank  5.49/min  other member  5.49/min  hit    2409k  party  149.8k/s
   Forceful Slam           tank  1.66/min  other member  0.00/min  hit    4880k  party   38.4k/s
   Echoing Fury            tank  2.35/min  other member  1.33/min  hit     510k  party   47.3k/s
   Spectral Slash          tank  0.00/min  other member  0.17/min  hit     623k  party    3.6k/s
   scream                  tank  0.00/min  other member  0.00/min  hit       0k  party    0.0k/s
```

Within 0.75 to 1.33 of the kills at +20: Maul, Onslaught and their rates. Outside: Slam (2.9 times, the kills' tanks there are two Guardians and a Blood Death Knight), Fury
(1.5, members do not stand apart when the Echoes charge), Slash (none in the kills), swings (the kills' other creatures). The +24 columns of ours are 41 s a fight.

## Healer

`readers/healref.py`. Casts a minute, group cooldowns a fight and mana are those of the Restoration Shaman kills: Healing Tide 1 to 2, Spirit Link 1, Rallying Cry 1; Chain Heal 6
to 12 against 7 to 14, Riptide 9 to 10 against 6 to 8. Mana at the end of a kill 20 to 78 % (kills 63 to 100 %).

## What remains

1. **Echoes on the throw's lane** (above): Spectral Slash is still the leading blow of wave 13's wipes. The nearest Echo is 6 yd from the line at the median, 20 in the kills.
2. **+24**: a mark still kills an Outlaw from full health with neither Feint nor Evasion up (wave 13, party jq, 75 s: its last Feint 31 s earlier; why it was not cast again was not read).
3. **Forceful Slam** struck dealers near Zul'jarra in 2 pulls of wave 13 that still had their tank (oh 54 s, jq 53 s); cause not established. On our Brewmaster it takes .70 of its size,
   on the kills' Brewmasters .55 (`readers/slam.py`).
4. **Two wipes in wave 13 began short**, both +24 parties whose member stood 783 yd away after Loa Speaker Nanea's trial (`shutout.txt`); the six +20 kills and two wipes began with five.
   In all 18 of 127 first pulls began short and none was a kill.
5. **World updates of 2 to 3.4 s** with twelve parties at once; the barrier now survives them, other timings may not.
6. Damage on the boss: wave 13's four +20 kills without a death took 199 to 222 s; the three +19 to +21 kills 164 to 189 s.

## Files

`*.txt` are the readers' outputs on the last wave; `RAW-WINDOWS.md` names the archives. `python3 -B readers/<name>.py` prints its arguments in its first lines. Guide: source
`../i1903ea/guides/den-of-nalorakk.guide`, compiled with the root compiler plus `../i1903ea/compile_dungeon_guide.tank_at.patch.txt`:
`compile_dungeon_guide.py --encounters --write --dir ../i1903ea/guides --out sql/updates/characters/master/2026_12_18_02_characters_bot_encounter_guides_generated.sql --engine src/server/game/Bots/BotEncounter.cpp --db <world database command>`.
The patched compiler's own tests: 146 passed, 2 failed (`test_den_sql_rows`, `test_den_route_lines`: they pin the root guide's 22 steps and 27 route pulls); the root compiler's 138 pass.
