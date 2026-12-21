# mplus-compare: Rq8vjW6TXLaMwYPA#1 against before

Command: `mplus-compare all --ref 26582959 --ours /home/accoleon/wowmidnight-runtime/scratch/i1903co/before.sqlite:2 --level 24 --out stacks/active/i1903co/tree/docs/evidence/i1903co/before/report`

## Largest gaps

Ranked by the shortfall |1 - ours/reference| times the reference value's share of its table (a term where ours is ahead is not listed).

| # | section | what | reference | ours | ratio | weight | source |
|---|---|---|---|---|---|---|---|
| 1 | tank-gather | tank mitigation/control casts /s in the gather | 0.14 | 0.18 | 1.30 | 1.00 | tank-gather category table |
| 2 | census | Druid-Feral Swipe cpm | 14.0 | 2.30 | 0.16 | 0.28 | census |
| 3 | gather | Druid-Feral stack damage /s | 2.55M | 995.0k | 0.39 | 0.36 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 4 | census | Warrior-Arms Mortal Strike cpm | 9.78 | 0.42 | 0.04 | 0.17 | census |
| 5 | census | Warrior-Arms Execute cpm | 12.2 | 3.77 | 0.31 | 0.22 | census |
| 6 | tank-gather | tank walk speed | 11.8 | 10.1 | 0.86 | 1.00 | tank-gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 7 | census | Shaman-Restoration Chain Heal cpm | 6.67 | 2.43 | 0.36 | 0.17 | census |
| 8 | census | Warrior-Arms Cleave cpm | 12.0 | 5.95 | 0.50 | 0.21 | census |
| 9 | census | Druid-Feral Rake cpm | 6.89 | 1.51 | 0.22 | 0.14 | census |
| 10 | census | Warrior-Arms Overpower cpm | 8.00 | 2.22 | 0.28 | 0.14 | census |
| 11 | census | Monk-Brewmaster Tiger Palm cpm | 8.89 | 2.60 | 0.29 | 0.13 | census |
| 12 | census | Rogue-Outlaw Blade Flurry cpm | 6.44 | 0.00 | 0.00 | 0.09 | census |
| 13 | audit | Shaman-Restoration Acid Rain /cs | 61.7k | 54.9k | 0.89 | 0.81 | audit ability table |
| 14 | census | Rogue-Outlaw Sinister Strike cpm | 9.78 | 3.60 | 0.37 | 0.14 | census |
| 15 | census | Shaman-Restoration Healing Wave cpm | 7.33 | 3.94 | 0.54 | 0.19 | census |
| 16 | gather | Rogue-Outlaw stack damage /s | 1.85M | 1.26M | 0.68 | 0.26 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 17 | census | Druid-Feral Ferocious Bite cpm | 8.00 | 3.90 | 0.49 | 0.16 | census |
| 18 | census | Rogue-Outlaw Between the Eyes cpm | 9.56 | 4.02 | 0.42 | 0.14 | census |
| 19 | census | Monk-Brewmaster Breath of Fire cpm | 9.33 | 4.15 | 0.44 | 0.14 | census |
| 20 | census | Druid-Feral Ravage cpm | 4.89 | 1.30 | 0.27 | 0.10 | census |
| 21 | survival | tank Stagger cleared /s | 913.3k | 578.5k | 0.63 | 0.18 | survival: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 22 | census | Monk-Brewmaster Blackout Kick cpm | 9.56 | 5.32 | 0.56 | 0.14 | census |
| 23 | kicks | Earthwhisper Tender interrupted share | 0.83 | 0.78 | 0.94 | 1.00 | kicks table |
| 24 | census | Druid-Feral Primal Wrath cpm | 5.11 | 1.97 | 0.39 | 0.10 | census |
| 25 | census | Rogue-Outlaw Dispatch cpm | 8.00 | 3.85 | 0.48 | 0.11 | census |

## Damage per in-combat second per spec and ability

- source: reference Rq8vjW6TXLaMwYPA#1 DamageDone/Friendlies and Casts/Friendlies events, fight 0-270.003 s
- source: ours before runs 2: Combat.damage.done (target_entry > 0), Combat.rotation.cast_verified / cast_unverified (not-cast reasons out), Combat.heal.cast of unverified spells; 18 parties, window run
- source: in-combat seconds: a player's damage and cast times merged where <= 5 s apart, +1 s per interval (both sides)
- headline: party ratio **1.20**; Monk-Brewmaster ratio **1.03**; Shaman-Restoration ratio **0.99**; Druid-Feral ratio **1.16**; Rogue-Outlaw ratio **1.11**; Warrior-Arms ratio **1.42**

### Per spec, reference against ours pooled over the parties

Source: tgt/s = distinct hostile targets damaged per 1-s bin with damage; 7+ tgt = only the 1-s bins with 7 or more targets

| spec | ref dmg | ref cs | ref /cs | ours dmg/party | ours cs/party | ours /cs | ratio /cs | tgt/s ref | tgt/s ours | ref /s 7+ tgt | ours /s 7+ tgt | ratio 7+ tgt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | 101192257 | 248.2 | 407.8k | 23.64M | 56.1 | 421.1k | 1.03 | 9.71 | 10.4 | 510.7k | 627.1k | 1.23 |
| Shaman-Restoration | 17518156 | 229.5 | 76.3k | 4.16M | 55.0 | 75.6k | 0.99 | 5.60 | 4.68 | 234.2k | 275.0k | 1.17 |
| Druid-Feral | 254885533 | 207.6 | 1.23M | 39.90M | 28.0 | 1.43M | 1.16 | 10.0 | 11.5 | 1.51M | 2.06M | 1.36 |
| Rogue-Outlaw | 188189442 | 236.9 | 794.2k | 36.54M | 41.4 | 881.7k | 1.11 | 9.06 | 9.94 | 1.04M | 1.39M | 1.34 |
| Warrior-Arms | 204436905 | 219.9 | 929.7k | 42.76M | 32.5 | 1.32M | 1.42 | 9.78 | 11.2 | 1.15M | 1.87M | 1.63 |
| party (sum of /cs) | - | - | 3.44M | - | - | 4.12M | 1.20 | - | - | - | - | - |

### Per party: damage per in-combat second, sum of the matched specs

| party | window s | ends | sum /cs | of ref | Brewma | Restor | Feral | Outlaw | Arms |
|---|---|---|---|---|---|---|---|---|---|
| before run 2 lc | 65.8 | key start to first wipe | 6.14M | 1.79 | 382.3k | 15.2k | 2.91M | 989.5k | 1.84M |
| before run 2 lh | 89.9 | key start to first wipe | 5.54M | 1.61 | 482.5k | 94.8k | 1.99M | 995.3k | 1.98M |
| before run 2 kc | 81.3 | key start to first wipe | 5.11M | 1.49 | 424.9k | 113.0k | 1.61M | 950.5k | 2.00M |
| before run 2 kd | 68.3 | key start to first wipe | 4.97M | 1.45 | 430.5k | 62.0k | 1.63M | 1.11M | 1.73M |
| before run 2 kb | 80.3 | key start to first wipe | 4.64M | 1.35 | 477.7k | 103.5k | 2.82M | 990.0k | 243.7k |
| before run 2 lb | 69.3 | key start to first wipe | 4.49M | 1.31 | 337.3k | 81.8k | 1.72M | 570.1k | 1.78M |
| before run 2 lf | 82.9 | key start to first wipe | 4.11M | 1.20 | 515.4k | 106.4k | 2.06M | 992.3k | 431.2k |
| before run 2 le | 129.5 | key start to first wipe | 3.88M | 1.13 | 543.9k | 92.5k | 1.58M | 892.3k | 772.1k |
| before run 2 li | 83.9 | key start to first wipe | 3.84M | 1.12 | 532.1k | 94.4k | 902.4k | 920.6k | 1.39M |
| before run 2 kh | 87.7 | key start to first wipe | 3.81M | 1.11 | 518.4k | 71.8k | 1.65M | 991.6k | 584.3k |
| before run 2 lg | 83.7 | key start to first wipe | 3.69M | 1.07 | 486.1k | 75.4k | 259.8k | 1.10M | 1.76M |
| before run 2 la | 76.5 | key start to first wipe | 3.24M | 0.94 | 499.1k | 73.0k | 4612.6 | 1.07M | 1.60M |
| before run 2 ka | 58.8 | key start to first wipe | 2.92M | 0.85 | 209.6k | 83.8k | 32.3k | 709.3k | 1.88M |
| before run 2 kf | 67.2 | key start to first wipe | 2.62M | 0.76 | 219.7k | 31.3k | 1.53M | 522.7k | 311.3k |
| before run 2 ki | 82.8 | key start to first wipe | 2.59M | 0.75 | 425.3k | 49.1k | 0.00 | 886.5k | 1.23M |
| before run 2 ke | 63.1 | key start to first wipe | 2.30M | 0.67 | 238.8k | 27.0k | 151.0k | 765.9k | 1.11M |
| before run 2 ld | 111.3 | key start to first wipe | 902.5k | 0.26 | 361.6k | 69.9k | 93.7k | 36.7k | 340.6k |
| before run 2 kg | 49.8 | key start to first wipe | 755.6k | 0.22 | 78.2k | 19.8k | 186.1k | 271.2k | 200.4k |

### Monk-Brewmaster: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1271011 | Harmonic Surge | 0.00 | - | 15.5 | 38.4k | 47.5 | 63.1k | 0.00 | - | 11.9 | 58.1k | 49.9k | 0.79 | 13.2k |  |
| 196733 | Special Delivery | 0.00 | - | 7.27 | 13.1k | 43.9 | 29.6k | 0.00 | - | 15.9 | 14.4k | 67.1k | 2.26 | -37.4k |  |
| 452333 | Overwhelming Force | 0.00 | - | 13.1 | 18.8k | 0.00 | 53.3k | 0.00 | - | 9.93 | 17.1k | 41.8k | 0.78 | 11.5k |  |
| 121253 | Keg Smash | 11.4 | 8.98 | 8.13 | 19.5k | 39.8 | 33.2k | 10.4 | 9.72 | 7.72 | 19.3k | 32.5k | 0.98 | 629.1 |  |
| 1265133 | Empty Barrel | 0.00 | - | 4.74 | 57.1k | 48.8 | 19.3k | 0.00 | - | 6.87 | 62.1k | 28.9k | 1.50 | -9626.5 |  |
| 1301418 | Aflame | 0.00 | - | 7.14 | 3276.2 | 43.1 | 29.1k | 0.00 | - | 4.28 | 3335.5 | 18.0k | 0.62 | 11.1k |  |
| 205523 | Blackout Kick | 10.4 | 2.84 | 5.52 | 45.8k | 40.2 | 22.5k | 7.54 | 2.92 | 4.93 | 56.5k | 20.8k | 0.92 | 1752.8 |  |
| 100780 | Tiger Palm | 9.67 | 1.00 | 7.19 | 181.9k | 35.0 | 29.3k | 3.68 | 1.00 | 3.22 | 221.0k | 13.6k | 0.46 | 15.8k | low |
| 450763 | Aspect of Harmony | 0.00 | - | 3.43 | 3228.5 | 0.00 | 14.0k | 0.00 | - | 6.37 | 4705.5 | 26.8k | 1.92 | -12.8k |  |
| 148135 | Chi Burst | 0.00 | 10.5 | 5.01 | 80.5k | 42.9 | 20.4k | 0.00 | 9.17 | 4.24 | 65.6k | 17.8k | 0.87 | 2580.9 |  |
| 1292919 | Coalescence | 0.00 | - | 5.39 | 2983.6 | 0.00 | 22.0k | 0.00 | - | 3.74 | 2639.5 | 15.8k | 0.72 | 6222.6 |  |
| 115181 | Breath of Fire | 10.2 | 9.29 | 4.50 | 11.7k | 44.4 | 18.3k | 5.88 | 13.8 | 3.20 | 9984.7 | 13.5k | 0.74 | 4854.1 |  |
| 387621 | Dragonfire Brew | 0.00 | - | 3.90 | 5330.1 | 45.0 | 15.9k | 0.00 | - | 2.51 | 5308.5 | 10.6k | 0.67 | 5304.6 |  |
| 107270 | Spinning Crane Kick | 0.00 | 19.0 | 0.04 | 2312.0 | 63.2 | 177.0 | 0.00 | 50.5 | 4.97 | 5439.2 | 20.9k | 118.2 | -20.8k |  |
| 227291 | [pet] Stomp | 0.00 | - | 2.39 | 18.2k | 45.1 | 9761.6 | 0.00 | - | 2.30 | 17.0k | 9686.1 | 0.99 | 75.6 |  |
| 1301619 | Fiery Shrapnel | 0.00 | - | 1.27 | 3194.1 | 45.4 | 5161.4 | 0.00 | - | 2.52 | 8310.8 | 10.6k | 2.05 | -5438.7 |  |
| 123725 | Breath of Fire | 0.00 | 22.0 | 1.52 | 1660.0 | 44.2 | 6194.3 | 0.00 | 34.9 | 1.21 | 1487.5 | 5080.8 | 0.82 | 1113.5 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.64 | 7956.6 | 40.7 | 2597.1 | 0.00 | - | 1.66 | 10.4k | 7001.4 | 2.70 | -4404.4 |  |
| 0 | Melee | 0.00 | - | 1.11 | 14.8k | 42.1 | 4544.8 | 0.00 | - | 1.01 | 15.7k | 4250.5 | 0.94 | 294.3 |  |
| 322109 | Touch of Death | 0.48 | 1.00 | 1.71 | 865.0k | 0.00 | 6971.4 | - | - | - | - | - | 0.00 | 6971.4 | MISSING |
| 0 | [pet] Melee | 0.00 | - | 0.10 | 3450.1 | 43.3 | 417.1 | 0.00 | - | 0.73 | 16.6k | 3064.1 | 7.35 | -2647.0 |  |
| 1305374 | Devour Morsel | 0.00 | - | 0.22 | 15.6k | 42.9 | 880.6 | 0.00 | - | 0.38 | 16.3k | 1597.0 | 1.81 | -716.4 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.16 | 6293.5 | 0.00 | 659.4 | 0.00 | - | 0.32 | 9399.7 | 1348.6 | 2.05 | -689.3 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.07 | 392.9 | 0.00 | 280.3 | 0.00 | - | 0.09 | 398.4 | 387.9 | 1.38 | -107.6 |  |
| 116844 | Ring of Peace | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 123986 | Chi Burst | 1.45 | 0.00 | 0.00 | - | - | 0.00 | 1.78 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 1.45 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 119381 | Leg Sweep | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 1.07 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1241059 | Celestial Infusion | 2.90 | 0.00 | 0.00 | - | - | 0.00 | 4.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 119582 | Purifying Brew | 9.91 | 0.00 | 0.00 | - | - | 0.00 | 17.3 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322101 | Expel Harm | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.30 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 115399 | Black Ox Brew | 0.97 | 0.00 | 0.00 | - | - | 0.00 | 1.90 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1236616 | Light's Potential | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115078 | Paralysis | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.18 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 116841 | Tiger's Lust | 0.73 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115546 | Provoke | 2.66 | 0.00 | 0.00 | - | - | 0.00 | 2.14 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 116705 | Spear Hand Strike | 2.42 | 0.00 | 0.00 | - | - | 0.00 | 1.90 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322729 | Spinning Crane Kick | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 4.57 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 1.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 109132 | Roll | 3.38 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115203 | Fortifying Brew | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 1.25 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Shaman-Restoration: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 378597 | Acid Rain | 0.00 | - | 80.8 | 22.5k | 40.7 | 61.7k | 0.00 | - | 72.5 | 25.8k | 54.9k | 0.89 | 6835.1 |  |
| 188443 | Chain Lightning | 1.57 | 3.00 | 9.28 | 90.3k | 66.7 | 7083.4 | 2.91 | 2.83 | 14.9 | 81.9k | 11.2k | 1.59 | -4166.4 |  |
| 1310209 | Void Eruption | 0.00 | - | 6.22 | 5065.0 | 41.4 | 4744.8 | 0.00 | - | 8.67 | 6901.5 | 6560.7 | 1.38 | -1815.9 |  |
| 188389 | Flame Shock | 0.52 | 8.50 | 0.55 | 5648.2 | 29.4 | 418.4 | 0.00 | 11.2 | 2.74 | 7059.5 | 2075.3 | 4.96 | -1657.0 |  |
| 285452 | Lava Burst | 0.00 | 1.00 | 1.87 | 163.9k | 100.0 | 1428.6 | 0.00 | 0.86 | 0.82 | 102.2k | 619.3 | 0.43 | 809.3 | low |
| 188196 | Lightning Bolt | 0.52 | 1.00 | 1.20 | 104.8k | 50.0 | 913.7 | - | - | - | - | - | 0.00 | 913.7 | MISSING |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.03 | 5874.0 | 0.00 | 25.6 | 0.00 | - | 0.26 | 8834.8 | 196.4 | 7.67 | -170.8 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.01 | 367.0 | 0.00 | 9.59 | 0.00 | - | 0.08 | 401.0 | 57.5 | 6.00 | -47.9 |  |
| 0 | Melee | - | - | - | - | - | - | 0.00 | - | 0.01 | 457.8 | 4.62 | - | -4.62 | ours-only |
| 470411 | Flame Shock | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.58 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239001 | Gather Berries | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1064 | Chain Heal | 8.10 | 0.00 | 0.00 | - | - | 0.00 | 3.52 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 462854 | Skyfury | - | - | - | - | - | - | 0.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 98008 | Spirit Link Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.97 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108271 | Astral Shift | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 1.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108280 | Healing Tide Totem | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77472 | Healing Wave | 8.63 | 0.00 | 0.00 | - | - | 0.00 | 5.70 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 8004 | Healing Surge | - | - | - | - | - | - | 4.91 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1267068 | Stormstream Totem | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.70 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77130 | Purify Spirit | 1.05 | 0.00 | 0.00 | - | - | 0.00 | 3.52 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192077 | Wind Rush Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 73685 | Unleash Life | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 2.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 378081 | Nature's Swiftness | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1295132 | Liquid Luster | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 51505 | Lava Burst | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 33697 | Blood Fury | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61295 | Riptide | 6.54 | 0.00 | 0.00 | - | - | 0.00 | 9.46 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 57994 | Wind Shear | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.97 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5394 | Healing Stream Totem | 2.88 | 0.00 | 0.00 | - | - | 0.00 | 4.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 444995 | Surging Totem | 2.09 | 0.00 | 0.00 | - | - | 0.00 | 1.52 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2645 | Ghost Wolf | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2825 | Bloodlust | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1239490 | Placing Offering | 1.31 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 108287 | Totemic Projection | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 1.27 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 52127 | Water Shield | - | - | - | - | - | - | 0.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 79206 | Spiritwalker's Grace | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 58875 | Spirit Walk | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1291894 | Soulcoiler Ritual Vessel | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Druid-Feral: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1079 | Rip | 0.00 | - | 23.9 | 34.1k | 39.7 | 292.9k | 0.24 | 1929.5 | 22.7 | 42.3k | 324.2k | 1.11 | -31.3k |  |
| 391710 | Rampant Ferocity | 0.00 | - | 15.1 | 60.4k | 45.5 | 184.8k | 0.00 | - | 14.4 | 63.0k | 205.6k | 1.11 | -20.8k |  |
| 1244079 | Frantic Frenzy | 0.00 | 153.8 | 9.66 | 40.1k | 37.7 | 118.6k | 0.00 | 138.1 | 11.0 | 44.0k | 156.8k | 1.32 | -38.1k |  |
| 1263908 | Unseen Swipe | 0.00 | - | 6.42 | 23.7k | 43.0 | 78.8k | 0.00 | - | 10.9 | 43.8k | 155.1k | 1.97 | -76.4k |  |
| 391356 | Tear | 0.00 | - | 5.64 | 16.6k | 38.8 | 69.2k | 0.00 | - | 10.3 | 55.4k | 147.2k | 2.13 | -78.0k |  |
| 441812 | Dreadful Wound | 0.00 | - | 9.58 | 30.0k | 45.5 | 117.6k | 0.00 | - | 6.19 | 38.5k | 88.3k | 0.75 | 29.3k |  |
| 441591 | Ravage | 6.36 | 11.0 | 6.28 | 65.8k | 37.9 | 77.0k | 3.69 | 12.9 | 4.46 | 80.2k | 63.5k | 0.82 | 13.5k |  |
| 106785 | Swipe | 18.2 | 9.38 | 6.66 | 28.7k | 76.1 | 81.7k | 6.55 | 8.56 | 3.70 | 56.4k | 52.7k | 0.65 | 29.0k |  |
| 285381 | Primal Wrath | 6.65 | 10.3 | 4.26 | 45.6k | 43.7 | 52.3k | 5.60 | 13.4 | 5.45 | 62.2k | 77.7k | 1.48 | -25.3k |  |
| 22568 | Ferocious Bite | 10.4 | 1.00 | 3.23 | 228.5k | 38.9 | 39.6k | 11.1 | 1.00 | 3.89 | 300.1k | 55.4k | 1.40 | -15.8k |  |
| 155722 | Rake | 0.00 | 13.1 | 5.20 | 32.6k | 47.4 | 63.9k | 0.00 | 9.97 | 2.04 | 40.8k | 29.1k | 0.46 | 34.8k | low |
| 0 | Melee | 0.00 | - | 1.35 | 12.5k | 44.6 | 16.6k | 0.00 | - | 1.48 | 24.5k | 21.1k | 1.27 | -4529.5 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.96 | 9825.5 | 44.8 | 11.7k | 0.00 | - | 1.02 | 12.0k | 14.6k | 1.24 | -2874.5 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.56 | 7064.1 | 37.8 | 6838.5 | 0.00 | - | 1.31 | 8984.6 | 18.7k | 2.73 | -11.8k |  |
| 1822 | Rake | 8.96 | 2.00 | 0.85 | 34.8k | 51.6 | 10.4k | 4.29 | 1.00 | 0.24 | 48.5k | 3467.1 | 0.33 | 6923.3 | low |
| 1305374 | Devour Morsel | 0.00 | - | 0.12 | 20.4k | 53.3 | 1473.0 | 0.00 | - | 0.36 | 22.1k | 5137.9 | 3.49 | -3664.9 |  |
| 1271636 | Twin Claw | 0.00 | - | 0.14 | 40.4k | 44.4 | 1751.3 | 0.00 | - | 0.23 | 51.1k | 3349.3 | 1.91 | -1598.0 |  |
| 1271863 | Unseen Slash | 0.00 | - | 0.07 | 27.1k | 28.6 | 912.5 | 0.00 | - | 0.09 | 63.6k | 1262.3 | 1.38 | -349.8 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.07 | 6104.0 | 0.00 | 882.0 | 0.00 | - | 0.08 | 7198.2 | 1143.1 | 1.30 | -261.1 |  |
| 5221 | Shred | - | - | - | - | - | - | 0.83 | 1.00 | 0.07 | 68.8k | 955.7 | - | -955.7 | ours-only |
| 1287663 | Rune of Lingering | 0.00 | - | 0.03 | 381.0 | 0.00 | 372.5 | 0.00 | - | 0.03 | 397.2 | 364.2 | 0.98 | 8.30 |  |
| 1263890 | Unseen Slash | 0.00 | - | 0.02 | 13.9k | 66.7 | 201.2 | 0.00 | - | 0.01 | 18.1k | 179.7 | 0.89 | 21.6 |  |
| 768 | Cat Form | - | - | - | - | - | - | 4.41 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1271538 | Burn Incense | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 58984 | Shadowmeld | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 102547 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.91 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 252216 | Tiger Dash | 0.87 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61336 | Survival Instincts | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 1.31 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5487 | Bear Form | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 99 | Incapacitating Roar | 0.29 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5215 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 106839 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | 1.91 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22812 | Barkskin | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.31 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77764 | Stampeding Roar | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 102543 | Incarnation: Avatar of Ashamane | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.91 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2908 | Soothe | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 93985 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 22842 | Frenzied Regeneration | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1126 | Mark of the Wild | - | - | - | - | - | - | 0.48 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1243807 | Frantic Frenzy | 1.16 | 0.00 | 0.00 | - | - | 0.00 | 1.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239490 | Placing Offering | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5217 | Tiger's Fury | 1.73 | 0.00 | 0.00 | - | - | 0.00 | 2.50 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1236994 | Potion of Recklessness | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2782 | Remove Corruption | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 5.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Rogue-Outlaw: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 22482 | Blade Flurry | 0.00 | 117.0 | 56.1 | 15.6k | 0.00 | 445.4k | 0.00 | 315.1 | 60.5 | 19.4k | 533.7k | 1.20 | -88.3k |  |
| 271881 | Blade Rush | 0.00 | 10.5 | 8.78 | 83.0k | 48.2 | 69.7k | 0.00 | 11.8 | 6.16 | 67.2k | 54.3k | 0.78 | 15.4k |  |
| 429951 | Blade Flurry | 0.00 | 3.74 | 6.36 | 55.1k | 48.8 | 50.5k | 0.00 | 5.86 | 3.31 | 57.1k | 29.2k | 0.58 | 21.3k | low |
| 0 | Melee | 0.00 | - | 3.21 | 10.7k | 45.4 | 25.5k | 0.00 | - | 3.61 | 16.6k | 31.8k | 1.25 | -6332.8 |  |
| 86392 | Main Gauche | 0.00 | - | 3.25 | 35.0k | 44.6 | 25.8k | 0.00 | - | 3.42 | 37.7k | 30.1k | 1.17 | -4325.8 |  |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.52 | 143.5k | 54.5 | 20.0k | 0.00 | - | 3.57 | 163.1k | 31.5k | 1.58 | -11.5k |  |
| 315585 | Instant Poison | 0.00 | - | 3.25 | 2442.4 | 47.3 | 25.8k | 0.00 | - | 2.32 | 2059.3 | 20.4k | 0.79 | 5402.2 |  |
| 315341 | Between the Eyes | 10.9 | 1.00 | 3.23 | 141.4k | 53.5 | 25.7k | 7.72 | 1.01 | 1.94 | 131.3k | 17.1k | 0.67 | 8592.0 |  |
| 57842 | Killing Spree | 0.00 | 7.83 | 1.80 | 71.9k | 44.7 | 14.3k | 0.00 | 8.00 | 2.28 | 56.9k | 20.1k | 1.41 | -5864.1 |  |
| 57841 | Killing Spree | 0.00 | 8.00 | 1.73 | 67.9k | 35.4 | 13.7k | 0.00 | 8.00 | 2.29 | 56.9k | 20.2k | 1.47 | -6403.3 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.61 | 5523.7 | 52.9 | 12.8k | 0.00 | - | 2.09 | 6353.7 | 18.4k | 1.44 | -5618.8 |  |
| 2098 | Dispatch | 9.12 | 1.00 | 1.97 | 102.7k | 52.8 | 15.6k | 7.40 | 1.01 | 1.61 | 113.5k | 14.2k | 0.91 | 1454.1 |  |
| 1310209 | Void Eruption | 0.00 | - | 1.05 | 9544.6 | 52.4 | 8378.7 | 0.00 | - | 2.22 | 12.0k | 19.6k | 2.33 | -11.2k |  |
| 185763 | Pistol Shot | 14.2 | 1.00 | 0.95 | 31.8k | 69.6 | 7514.2 | 5.07 | 3.75 | 1.02 | 28.5k | 9029.2 | 1.20 | -1515.0 |  |
| 441144 | Unseen Blade | 0.00 | - | 0.97 | 47.9k | 36.8 | 7688.4 | 0.00 | - | 0.74 | 50.5k | 6561.3 | 0.85 | 1127.1 |  |
| 1265918 | Scoundrel Strike | 0.00 | - | 0.91 | 39.6k | 51.2 | 7192.5 | 0.00 | - | 0.63 | 40.4k | 5580.9 | 0.78 | 1611.6 |  |
| 1305395 | Breath of Corruption | 0.00 | - | 0.38 | 34.1k | 47.6 | 3024.1 | 0.00 | - | 0.56 | 46.8k | 4894.5 | 1.62 | -1870.3 |  |
| 1306635 | Venomfang | 0.00 | - | 0.32 | 2368.8 | 46.3 | 2569.3 | 0.00 | - | 0.52 | 3735.8 | 4617.4 | 1.80 | -2048.1 |  |
| 193315 | Sinister Strike | 11.1 | 1.00 | 0.49 | 20.8k | 40.9 | 3858.8 | 6.92 | 1.01 | 0.28 | 21.1k | 2458.5 | 0.64 | 1400.3 |  |
| 462240 | Dispatch (Coup de Grace) | 0.00 | - | 0.38 | 78.7k | 33.3 | 2988.4 | 0.00 | - | 0.20 | 99.0k | 1726.0 | 0.58 | 1262.4 | low |
| 197834 | Sinister Strike | 0.00 | 0.43 | 0.19 | 18.7k | 31.6 | 1500.1 | 0.00 | 0.83 | 0.25 | 23.5k | 2241.2 | 1.49 | -741.1 |  |
| 462239 | Dispatch (Coup de Grace) | 0.00 | - | 0.22 | 46.4k | 44.4 | 1764.1 | 0.00 | - | 0.12 | 54.5k | 1022.3 | 0.58 | 741.8 | low |
| 462140 | Dispatch (Coup de Grace) | 0.00 | - | 0.20 | 42.2k | 33.3 | 1602.3 | 0.00 | - | 0.12 | 52.2k | 1049.1 | 0.65 | 553.2 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5969.0 | 0.00 | 831.3 | 0.00 | - | 0.17 | 8764.2 | 1527.4 | 1.84 | -696.0 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.05 | 373.5 | 0.00 | 357.8 | 0.00 | - | 0.05 | 398.7 | 417.4 | 1.17 | -59.6 |  |
| 5938 | Shiv | 0.51 | 1.00 | 0.01 | 8743.0 | 50.0 | 73.8 | - | - | - | - | - | 0.00 | 73.8 | MISSING |
| 51690 | Killing Spree | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 2.65 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5277 | Evasion | - | - | - | - | - | - | 1.45 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13877 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | 5.23 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1966 | Feint | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 3.46 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2094 | Blind | - | - | - | - | - | - | 0.16 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13750 | Adrenaline Rush | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 2.73 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1766 | Kick | 2.53 | 0.00 | 0.00 | - | - | 0.00 | 1.53 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1784 | Stealth | 0.76 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2983 | Sprint | 3.80 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1277933 | Preparation | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 1.37 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 408 | Kidney Shot | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 31224 | Cloak of Shadows | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 1.29 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 315496 | Slice and Dice | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 195457 | Grappling Hook | 1.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 381989 | Keep It Rolling | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.29 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6770 | Sap | 0.51 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 426586 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1214909 | Roll the Bones | 1.01 | 0.00 | 0.00 | - | - | 0.00 | 2.73 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 271877 | Blade Rush | 4.81 | 0.00 | 0.00 | - | - | 0.00 | 4.10 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 441776 | Coup de Grace | 2.28 | 0.00 | 0.00 | - | - | 0.00 | 1.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1224098 | Tricks of the Trade | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.45 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Warrior-Arms: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 50622 | Bladestorm | 0.00 | 123.1 | 14.2 | 33.6k | 44.0 | 131.8k | 0.00 | 153.5 | 30.5 | 63.7k | 401.4k | 3.05 | -269.6k |  |
| 446005 | Reap the Storm | 0.00 | - | 19.8 | 81.1k | 43.8 | 184.5k | 0.00 | - | 17.9 | 135.4k | 236.2k | 1.28 | -51.7k |  |
| 845 | Cleave | 14.7 | 10.2 | 13.0 | 48.4k | 45.8 | 121.0k | 14.6 | 11.3 | 17.8 | 85.9k | 235.1k | 1.94 | -114.1k |  |
| 315961 | Dreadnaught | 0.00 | - | 9.89 | 34.6k | 57.7 | 91.9k | 0.00 | - | 3.98 | 56.7k | 52.5k | 0.57 | 39.4k | low |
| 260798 | Execute | 0.00 | 1.87 | 6.98 | 138.6k | 61.2 | 64.9k | 0.00 | 1.51 | 3.41 | 192.8k | 44.9k | 0.69 | 20.0k |  |
| 12294 | Mortal Strike | 12.0 | 1.14 | 2.92 | 119.3k | 50.0 | 27.1k | 1.03 | 22.9 | 3.84 | 129.0k | 50.6k | 1.86 | -23.4k |  |
| 388539 | Rend | 0.00 | - | 3.35 | 6856.6 | 47.5 | 31.1k | 0.00 | - | 3.37 | 8468.9 | 44.4k | 1.43 | -13.3k |  |
| 445579 | Slayer's Strike | 0.00 | - | 3.91 | 101.1k | 45.6 | 36.3k | 0.00 | - | 2.66 | 143.3k | 35.1k | 0.97 | 1223.2 |  |
| 1300660 | Concussive Slam | 0.00 | - | 3.77 | 14.6k | 58.6 | 35.0k | 0.00 | - | 2.69 | 26.5k | 35.5k | 1.01 | -459.6 |  |
| 7384 | Overpower | 9.82 | 1.86 | 4.56 | 139.2k | 59.7 | 42.4k | 5.44 | 1.98 | 2.00 | 146.9k | 26.4k | 0.62 | 16.0k |  |
| 167105 | Colossus Smash | 1.64 | 11.3 | 0.85 | 25.6k | 48.5 | 7902.8 | 4.52 | 14.8 | 4.12 | 48.6k | 54.3k | 6.87 | -46.4k |  |
| 1464 | Slam | 0.55 | 31.5 | 2.63 | 85.2k | 49.2 | 24.4k | 0.00 | - | 2.49 | 122.2k | 32.8k | 1.35 | -8422.3 |  |
| 1269383 | Heroic Strike | 0.55 | 21.5 | 4.17 | 198.0k | 62.8 | 38.7k | 0.10 | 2.00 | 0.03 | 97.7k | 334.4 | 0.01 | 38.4k | low |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.58 | 138.7k | 44.7 | 24.0k | 0.00 | - | 1.00 | 88.4k | 13.2k | 0.55 | 10.8k | low |
| 262115 | Deep Wounds | 0.00 | - | 2.44 | 7575.3 | 43.9 | 22.7k | 0.00 | - | 0.76 | 8250.5 | 9982.9 | 0.44 | 12.7k | low |
| 0 | Melee | 0.00 | - | 1.71 | 31.0k | 33.6 | 15.9k | 0.00 | - | 1.23 | 41.9k | 16.1k | 1.01 | -219.6 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.94 | 7232.1 | 41.7 | 8748.4 | 0.00 | - | 0.62 | 9152.3 | 8207.7 | 0.94 | 540.7 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.03 | 4400.9 | 42.3 | 9546.5 | 0.00 | - | 0.55 | 4696.3 | 7249.7 | 0.76 | 2296.8 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.82 | 10.2k | 43.4 | 7669.5 | 0.00 | - | 0.67 | 12.4k | 8806.1 | 1.15 | -1136.6 |  |
| 1306635 | Venomfang | 0.00 | - | 0.27 | 1900.7 | 40.0 | 2506.6 | 0.00 | - | 0.17 | 2217.9 | 2247.1 | 0.90 | 259.5 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5851.8 | 0.00 | 904.8 | 0.00 | - | 0.07 | 7178.5 | 896.8 | 0.99 | 7.96 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.04 | 365.1 | 0.00 | 368.6 | 0.00 | - | 0.03 | 417.0 | 345.4 | 0.94 | 23.2 |  |
| 202168 | Impending Victory | 0.27 | 1.00 | 0.00 | 3995.0 | 0.00 | 18.2 | 1.75 | 1.88 | 0.04 | 9290.2 | 508.8 | 28.0 | -490.6 |  |
| 52174 | Heroic Leap | 0.55 | 4.00 | 0.01 | 1387.0 | 12.5 | 50.5 | 0.00 | - | 0.00 | 2664.4 | 45.6 | 0.90 | 4.86 |  |
| 126664 | Charge | 0.27 | 1.00 | 0.00 | 1045.0 | 0.00 | 4.75 | 0.00 | 12.0 | 0.01 | 2120.0 | 87.1 | 18.3 | -82.3 |  |
| 107570 | Storm Bolt | 0.27 | 1.00 | 0.00 | 4011.0 | 100.0 | 18.2 | 0.31 | 1.00 | 0.00 | 3715.7 | 19.1 | 1.05 | -0.84 |  |
| 97462 | Rallying Cry | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 1.23 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 100 | Charge | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 281000 | Execute | 15.0 | 0.00 | 0.00 | - | - | 0.00 | 9.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 107574 | Avatar | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 2.88 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 118038 | Die by the Sword | 0.55 | 0.00 | 0.00 | - | - | 0.00 | 1.75 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 260708 | Sweeping Strikes | 2.18 | 0.00 | 0.00 | - | - | 0.00 | 2.26 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386208 | Defensive Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.85 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 446035 | Bladestorm | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 2.46 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386164 | Battle Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.85 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6552 | Pummel | 3.00 | 0.00 | 0.00 | - | - | 0.00 | 1.64 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 23920 | Spell Reflection | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 1.44 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6673 | Battle Shout | - | - | - | - | - | - | 0.41 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295132 | Liquid Luster | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |


## Tank survival: damage taken, avoidance, absorbs, the deferred-damage pool, healing received

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster (actor 1): DamageTaken/Friendlies and Healing/Friendlies events, gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours before runs 2: the Monk-Brewmaster tank's Combat.damage.taken and Combat.damage.stagger_cleared, the members' Combat.heal.done on the tank; 16 parties, gather:1: stand -3 s to +29 s, cut at the tank's death; rates per alive second pooled over the parties
- source: units: after armor and damage-taken modifiers, before absorbs (Warcraft Logs amount + absorbed, ours `original`); pool = Stagger (absorb 115069, tick 124255); the reference's cleared amount = absorbed into the pool - ticks - the pool's change (pool = tick x 20), ours the stagger_cleared rows of a spell
- headline: effective loss ref /s **155.5k**; effective loss ours /s **268.4k**; cleared share ref **0.76**; cleared share ours **0.62**

### Monk-Brewmaster: per second of the window (reference 32 s; ours 477 tank-alive s over 16 parties)

| term | reference | ours | ratio |
|---|---|---|---|
| effective health loss /s (health lost + pool growth - healing) | 155.5k | 268.4k | 1.73 |
| health removed /s (pool ticks included) | 420.9k | 360.7k | 0.86 |
| Stagger ticks /s | 161.1k | 95.7k | 0.59 |
| absorbed into Stagger /s | 1.21M | 936.9k | 0.78 |
| Stagger cleared /s | 913.3k | 578.5k | 0.63 |
| Stagger cleared share | 0.76 | 0.62 | 0.82 |
| incoming after mitigation /s | 1.56M | 1.32M | 0.85 |
| healing received /s (effective) | 397.7k | 355.0k | 0.89 |
| absorbs other than the pool /s | 143.5k | 57.7k | 0.40 |
| melee swings per s | 5.78 | 5.37 | 0.93 |
| share of swings avoided | 0.64 | 0.62 | 0.96 |

### Healing received by spell, per second

| spell | reference | ours |
|---|---|---|
| Gai Plin's Imperial Brew | 52.2k | 78.0k |
| Vital Flame | 71.2k | 51.1k |
| Celestial Fortune | 71.5k | 42.8k |
| Leech | 44.6k | 45.4k |
| Gift of the Ox | 37.2k | 40.7k |
| Refreshing Drink | 25.8k | 11.0k |
| Chain Heal | 16.2k | 15.8k |
| Concentrated Silvermoon Health Potion | 19.2k | 7968.6 |
| Stormstream Totem | 8575.0 | 9088.2 |
| Riptide | 9478.9 | 7797.8 |
| Healing Stream Totem | 10.3k | 6078.8 |
| Earth Shield | 8503.5 | 5025.7 |
| Healing Rain | 4787.9 | 5815.3 |
| Healing Wave | 0.00 | 8355.3 |
| Ancestral Awakening | 2225.7 | 3870.3 |

### Absorbs other than the pool, per second

| spell | reference | ours |
|---|---|---|
| Celestial Infusion | 80.1k | 41.9k |
| Elixir of Determination | 40.2k | 8417.9 |
| Soulcoil Barrier | 16.8k | 1947.0 |
| Yu'lon's Grace | 4638.2 | 4896.8 |
| Condensation | 1692.4 | 570.7 |

### Incoming damage by source creature and ability, per second

| source | ability | reference | ours |
|---|---|---|
| Thornclaw Gatherer / Melee | 587.3k | 491.2k |
| Territorial Matriarch / Melee | 409.2k | 274.1k |
| Keen-Eyed Striker / Melee | 245.8k | 211.7k |
| Spirit of Hunger / Melee | 182.9k | 71.0k |
| Curious Yearling / Melee | 45.7k | 139.8k |
| Earthwhisper Tender / Melee | 54.8k | 61.2k |
| Spirit of Hunger / Feast of Misery | 37.1k | 38.4k |
| Thornclaw Gatherer / Rotten Supplies | 0.00 | 14.6k |
| Thornclaw Gatherer / Rotten Ground | 0.00 | 11.5k |
| Keen-Eyed Striker / Razor Dive | 0.00 | 7284.2 |
| Earthwhisper Tender / Earth Bolt | 0.00 | 4041.7 |

Note: ours: 125 of 984 landed swings came from behind the tank (`front` false)
Note: ours: the tank dies in 3 of 16 windows, 15.5-19.5 s after the stand

## Gather to stack: first damage from the stand, burst casts and their targets, compaction

- source: reference Rq8vjW6TXLaMwYPA#1: DamageDone/Friendlies and Casts/Friendlies events 10.3-61 s; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours before runs 2: Combat.damage.done and every cast row (rotation, heal, cooldown, kick, item, lust, the chain's draw / tag_cast / ring), each party's chain begin and stand rows (gather:1); 16 parties, each from the chain begin - 6 s to the party's next wipe or stand + 30 s
- source: creatures = distinct creatures the player damages in the 3 s after the cast; the new pack = creatures first hit from begin - 1 s that took no damage before the window
- headline: Brewmaster Keg Smash first after the stand / creatures **ref +0.1 s/13, ours +5.4 s/17.0**; Brewmaster Breath of Fire first after the stand / creatures **ref +3.8 s/16, ours +6.2 s/17**; Restoration Chain Heal first after the stand / creatures **ref +1.2 s/5, ours +8.6 s/9.50**; Feral Primal Wrath first after the stand / creatures **ref +5.4 s/17, ours +11.2 s/17**; Feral Frantic Frenzy first after the stand / creatures **ref +6.4 s/18, ours +15.7 s/17.0**; Feral Swipe first after the stand / creatures **ref +9.4 s/18, ours +7.8 s/17**; Feral Incarnation: Avatar of Ashamane first after the stand / creatures **ref +5.0 s/17, ours +9.7 s/16.0**; Feral Tiger's Fury first after the stand / creatures **ref +5.0 s/17, ours +9.7 s/16.0**; Outlaw Blade Flurry first after the stand / creatures **ref +5.9 s/17, ours +3.9 s/16.0**; Outlaw Killing Spree first after the stand / creatures **ref +2.3 s/12, ours +10.4 s/17.0**; Outlaw Blade Rush first after the stand / creatures **ref +6.7 s/17, ours +5.7 s/17**; Outlaw Adrenaline Rush first after the stand / creatures **ref +1.9 s/12, ours +0.1 s/16.0**; Arms Bladestorm first after the stand / creatures **ref +5.5 s/17, ours +7.9 s/16**; Arms Cleave first after the stand / creatures **ref +0.1 s/6, ours +1.9 s/16**; Arms Avatar first after the stand / creatures **ref +4.7 s/17, ours +6.8 s/16**; Arms Colossus Smash first after the stand / creatures **ref +4.7 s/17, ours +7.3 s/16.0**; Arms Sweeping Strikes first after the stand / creatures **ref +21.1 s/14, ours +1.8 s/8.00**

### First damage on the new pack (s from the stand) and damage per second in the gather and the stack

| spec | ref first | ref gather /s | ref stack /s | ours first (median) | ours earliest | ours gather /s (median) | ours stack /s (median) |
|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | -9.60 | 26.5k | 852.2k | -19.1 | -27.0 | 55.3k | 642.6k |
| Shaman-Restoration | 3.00 | 0.00 | 117.4k | -15.1 | -25.7 | 11.4k | 130.9k |
| Druid-Feral | 1.40 | 0.00 | 2.55M | 3.09 | -6.01 | 0.00 | 995.0k |
| Rogue-Outlaw | -10.2 | 77.4k | 1.85M | -5.72 | -13.6 | 15.9k | 1.26M |
| Warrior-Arms | -4.00 | 4343.7 | 1.79M | 0.25 | -6.77 | 0.00 | 1.69M |

### Burst and area casts around the stand: reference time/creatures, ours pooled

| spec | cast | ref (s from stand / creatures) | ref first after | ref creatures | ours before n | ours before creatures | ours after n | ours after creatures | ours first after (median per party) |
|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | Keg Smash | -10.1/3 -4.9/7 +0.1/13 +5.8/18 +10.6/18 +15.3/16 +19.3/15 +23.3/13 +28.1/14 | 0.10 | 13 | 68 | 4.00 | 68 | 17.0 | 5.42 |
| Monk-Brewmaster | Breath of Fire | -2.9/8 +3.8/16 +8.6/18 +13.3/18 +18.4/15 +21.4/14 +27.1/14 +29.1/14 | 3.80 | 16 | 4 | 9.00 | 65 | 17 | 6.24 |
| Monk-Brewmaster | Invoke Niuzao, the Black Ox | -0.9/8 | - | - | 0 | - | 32 | 13.0 | 1.37 |
| Shaman-Restoration | Chain Heal | +1.2/5 +2.4/7 +4.8/16 +14/17 +18.5/14 +20.2/14 +24.4/8 +28.8/0 | 1.20 | 5 | 4 | 1.00 | 34 | 9.50 | 8.58 |
| Druid-Feral | Primal Wrath | +5.4/17 +11.4/18 +21.4/14 | 5.40 | 17 | 0 | - | 31 | 17 | 11.2 |
| Druid-Feral | Frantic Frenzy | +6.4/18 | 6.40 | 18 | 0 | - | 10 | 17.0 | 15.7 |
| Druid-Feral | Swipe | +9.4/18 +16.4/16 +19.4/15 +22.4/14 +24.4/13 +27.4/14 +29.4/13 | 9.40 | 18 | 0 | - | 35 | 17 | 7.79 |
| Druid-Feral | Incarnation: Avatar of Ashamane | +5/17 | 5.00 | 17 | 0 | - | 28 | 16.0 | 9.70 |
| Druid-Feral | Tiger's Fury | +5/17 | 5.00 | 17 | 0 | - | 14 | 16.0 | 9.69 |
| Rogue-Outlaw | Blade Flurry | -2.7/10 +5.9/17 +9.9/14 +13.3/18 +19.3/14 +26/13 | 5.90 | 17 | 7 | 4 | 44 | 16.0 | 3.86 |
| Rogue-Outlaw | Killing Spree | +2.3/12 +16.5/15 | 2.30 | 12 | 2 | 5.00 | 58 | 17.0 | 10.4 |
| Rogue-Outlaw | Blade Rush | -0.7/11 +6.7/17 +14.1/18 +21.8/14 | 6.70 | 17 | 15 | 3 | 69 | 17 | 5.73 |
| Rogue-Outlaw | Adrenaline Rush | +1.9/12 +16.2/13 | 1.90 | 12 | 0 | - | 62 | 16.0 | 0.13 |
| Warrior-Arms | Bladestorm | +5.5/17 +15.8/16 | 5.50 | 17 | 0 | - | 41 | 16 | 7.89 |
| Warrior-Arms | Cleave | +0.1/6 +3.5/14 +8.9/18 +11.2/18 +13.5/18 +18.9/15 +21.8/14 +24.1/13 +26.4/13 +28.8/14 | 0.10 | 6 | 4 | 1.50 | 109 | 16 | 1.88 |
| Warrior-Arms | Avatar | +4.7/17 | 4.70 | 17 | 0 | - | 51 | 16 | 6.76 |
| Warrior-Arms | Colossus Smash | +4.7/17 | 4.70 | 17 | 0 | - | 36 | 16.0 | 7.35 |
| Warrior-Arms | Sweeping Strikes | -10.6/0 +21.1/14 | 21.1 | 14 | 2 | 2.00 | 14 | 8.00 | 1.80 |

### Reference pack compaction around the tank (new-pack creatures with a position)

Source: positions: every cached page of the report with resources

| s from stand | creatures | spread yd (mean to centroid) | within 8 yd of the tank |
|---|---|---|---|
| +0 | 13 | 14.1 | 7 |
| +2 | 14 | 9.41 | 11 |
| +4 | 16 | 9.42 | 12 |
| +6 | 17 | 4.15 | 14 |
| +8 | 18 | 2.46 | 17 |
| +10 | 18 | 2.18 | 18 |
| +12 | 18 | 2.13 | 18 |
| +14 | 17 | 1.39 | 17 |
| +16 | 16 | 1.15 | 16 |
| +18 | 15 | 1.73 | 14 |
| +20 | 14 | 3.40 | 12 |
| +22 | 14 | 2.44 | 13 |
| +24 | 13 | 1.76 | 12 |
| +26 | 13 | 1.03 | 13 |
| +28 | 14 | 2.38 | 13 |

### Ours: the chain's collapse_bound row

Source: Group.pull.chain result=collapse_bound

| party | fighting | near | farthest yd |
|---|---|---|---|
| before run 2 kc | 17 | 11 | 34.9 |
| before run 2 kd | 17 | 13 | 29.0 |
| before run 2 la | 16 | 7 | 23.6 |
| before run 2 lf | 17 | 4 | 63.5 |


## Healer: per-second timeline, heal targets, proactive casts, the projection against actual damage

- source: reference Rq8vjW6TXLaMwYPA#1 healer Shaman-Restoration: DamageTaken/Friendlies, Healing/Friendlies, Casts/Friendlies 14.3-62 s (gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s)
- source: ours before runs 2: the healer's Combat.heal.cast (the projection the heal pick read), Combat.heal.done, Combat.rotation.cast_verified, the members' Combat.damage.taken; 16 parties, chain begin - 2 s to stand + 31 s
- source: projection check: the pick's numbers against the target's damage in the next 2.5 s (`original`, pool ticks out) and the health removed (pool ticks in), % of max health; taken = amount + absorbed, pool ticks out
- headline: tank picks at the stand **58**; predicted loss % **104.5**; actual original % **296.1**; actual removed % **77.0**; projected 0 **4**; proactive share ref **0.20**; proactive share ours **0.45**

### Per-second timeline from the stand (2-s means; ours median over the parties)

| s from stand | ref party taken /s | ref healer effective /s | ours party taken /s | ours healer effective /s |
|---|---|---|---|---|
| -6..-4 | 0.00 | 0.00 | 549.2k | 121.5k |
| -4..-2 | 248.3k | 6307.0 | 565.2k | 158.8k |
| -2..+0 | 1.02M | 155.9k | 663.2k | 130.4k |
| +0..+2 | 1.57M | 432.9k | 697.4k | 276.1k |
| +2..+4 | 1.27M | 151.2k | 1.05M | 367.7k |
| +4..+6 | 1.41M | 246.7k | 1.50M | 224.7k |
| +6..+8 | 1.03M | 80.7k | 1.98M | 233.4k |
| +8..+10 | 3.06M | 1.08M | 1.84M | 217.8k |
| +10..+12 | 1.82M | 801.2k | 2.11M | 264.8k |
| +12..+14 | 2.39M | 691.3k | 1.73M | 233.5k |
| +14..+16 | 2.70M | 159.1k | 1.73M | 137.3k |
| +16..+18 | 2.39M | 451.7k | 1.91M | 236.5k |
| +18..+20 | 2.48M | 224.9k | 2.08M | 127.7k |
| +20..+22 | 3.26M | 386.7k | 1.87M | 192.7k |
| +22..+24 | 1.66M | 131.0k | 1.46M | 127.6k |
| +24..+26 | 2.02M | 396.0k | 1.94M | 74.5k |
| +26..+28 | 3.79M | 386.8k | 1.81M | 100.9k |
| +28..+30 | 1.39M | 133.1k | 2.40M | 175.7k |

### Heal targets, stand 0-30 s: share of the healer's effective healing by target role

| role | reference | ours |
|---|---|---|
| tank | 0.16 | 0.30 |
| healer | 0.61 | 0.30 |
| dps | 0.23 | 0.39 |

### Casts on a target at 90% health or more (proactive), stand 0-30 s

| side | proactive | casts with a known target health | share |
|---|---|---|---|
| reference | 4 | 20 | 0.20 |
| ours | 89 | 197 | 0.45 |

### Ours: projection at the heal pick against the damage that arrived (medians, % of max health)

Source: Combat.heal.cast against Combat.damage.taken in the next 2.5 s

| target | phase | picks | now % | projected % | predicted loss % | rate loss % | actual original % | actual removed % | projected 0 | swing term |
|---|---|---|---|---|---|---|---|---|---|---|
| dps Druid-Feral | gather | 11 | 84.4 | 65.6 | 35.4 | 0 | 0.00 | 0.00 | 0 | 0 |
| dps Druid-Feral | stand | 16 | 81.0 | 58.5 | 41.9 | 35.6 | 39.4 | 36.1 | 1 | 0 |
| dps Rogue-Outlaw | gather | 3 | 100 | 78.0 | 19.9 | 0 | 0.00 | 0.00 | 0 | 0 |
| dps Rogue-Outlaw | stand | 29 | 63.6 | 39.6 | 61.8 | 36.7 | 52.5 | 42.7 | 3 | 0 |
| dps Warrior-Arms | gather | 10 | 100.0 | 48.8 | 49.4 | 0.00 | 0.00 | 0.00 | 0 | 1 |
| dps Warrior-Arms | stand | 22 | 71.5 | 19.2 | 89.6 | 46.7 | 71.3 | 61.1 | 7 | 3 |
| healer Shaman-Restoration | gather | 12 | 93.1 | 81.5 | 27.6 | 19.0 | 26.1 | 16.3 | 1 | 0 |
| healer Shaman-Restoration | stand | 14 | 86.5 | 71.7 | 32.1 | 14.8 | 34.0 | 28.9 | 0 | 0 |
| tank Monk-Brewmaster | gather | 7 | 61.4 | 19.0 | 67.3 | 40.0 | 29.7 | 34.2 | 2 | 2 |
| tank Monk-Brewmaster | stand | 58 | 85.6 | 50.6 | 104.5 | 71.5 | 296.1 | 77.0 | 4 | 55 |


## The tank's gather: casts per category, walk speed, first damage to the stand

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster: Casts/Friendlies 16.3-31 s; positions from every cached page with resources; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours before runs 2: the tank's rotation, cooldown, walk (move_ability ok), kick, item and chain (draw, tag_cast, ring) casts, the same spell within 0.35 s once; event x/y; chain begin to stand (no stand: to the wipe, the tank's death or begin + 60 s); 18 parties
- source: categories: the tool's spec table (present), DB2 spell effects for the rest; speed = distance per second between position samples, seconds under 40 yd/s
- headline: walk speed ref yd/s **11.8**; walk speed ours yd/s **10.1**; mitigation/control ref /s **0.14**; mitigation/control ours /s **0.18**

### Casts per second of the gather by category (reference 14.7 s; ours 429 party-s over 18 parties)

| category | reference /s | ours /s | ratio |
|---|---|---|---|
| tag/damage | 0.48 | 0.39 | 0.82 |
| mobility | 0.27 | 0.22 | 0.81 |
| mitigation/control | 0.14 | 0.18 | 1.30 |
| other | 0.07 | 0.11 | 1.61 |

### Walk

| term | reference | ours (median) | ratio |
|---|---|---|---|
| tank speed median yd/s | 11.8 | 10.1 | 0.86 |
| gather length s (begin to stand) | 14.7 | 23.0 | 1.56 |
| first damage to stand s | - | 19.9 | - |
| tank health % at the stand | - | 68.6 | - |

### Casts per second by spell

| spell | category | reference /s | ours /s | ours per party |
|---|---|---|---|---|
| Roll | mobility | 0.20 | 0.18 | 4.22 |
| Keg Smash | tag/damage | 0.14 | 0.18 | 4.33 |
| Provoke | tag/damage | 0.14 | 0.10 | 2.44 |
| Purifying Brew | mitigation/control | 0.07 | 0.08 | 1.89 |
| Voracious Heart of Ula'tek | other | 0.07 | 0.04 | 1.00 |
| Tiger's Lust | mobility | 0.07 | 0.04 | 1.00 |
| Spinning Crane Kick | tag/damage | 0.07 | 0.04 | 0.89 |
| Blackout Kick | tag/damage | 0.07 | 0.03 | 0.67 |
| Breath of Fire | tag/damage | 0.07 | 0.01 | 0.22 |
| Invoke Niuzao, the Black Ox | mitigation/control | 0.07 | 0.00 | 0.00 |
| Liquid Luster | other | 0.00 | 0.07 | 1.61 |
| Ring of Peace | mitigation/control | 0.00 | 0.04 | 1.00 |
| Chi Burst | tag/damage | 0.00 | 0.03 | 0.78 |
| Concentrated Silvermoon Health Potion | mitigation/control | 0.00 | 0.02 | 0.50 |
| Fortifying Brew | mitigation/control | 0.00 | 0.01 | 0.33 |
| Spear Hand Strike | mitigation/control | 0.00 | 0.01 | 0.28 |
| Black Ox Brew | mitigation/control | 0.00 | 0.00 | 0.11 |
| Celestial Infusion | mitigation/control | 0.00 | 0.00 | 0.11 |

### Reference cast timeline (fight s)

| t | spell | category |
|---|---|---|
| 18.7 | Roll | mobility |
| 20.6 | Provoke | tag/damage |
| 20.9 | Keg Smash | tag/damage |
| 21.6 | Roll | mobility |
| 23.8 | Blackout Kick | tag/damage |
| 25.0 | Roll | mobility |
| 26.1 | Keg Smash | tag/damage |
| 27.1 | Tiger's Lust | mobility |
| 28.1 | Breath of Fire | tag/damage |
| 28.8 | Provoke | tag/damage |
| 29.1 | Spinning Crane Kick | tag/damage |
| 29.9 | Voracious Heart of Ula'tek | other |
| 30.1 | Invoke Niuzao, the Black Ox | mitigation/control |
| 30.2 | Purifying Brew | mitigation/control |
| 31.1 | Keg Smash | tag/damage |
| 32.1 | Celestial Infusion | mitigation/control |


## Enemy casts begun, interrupted, stopped and completed per caster

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Enemies (begincast, cast) and Interrupts/Friendlies, fight 0-270.003 s
- source: ours before runs 2: Combat.timeline.enemy_cast_begin / enemy_cast of the party's instance, the members' Combat.rotation.interrupt_outcome; 18 parties, run
- source: completed = a cast with a begincast of the same unit within 15 s before; stopped = begun - interrupted - completed
- headline: interrupted share ref **0.58**; interrupted share ours **0.28**

### Per caster: reference counts, ours per party

| caster (entry) | ref begun | ref interrupted | ref completed | ref stopped | ref int share | ours begun | ours interrupted | ours completed | ours stopped | ours int share | ours kicks on no cast |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Earthwhisper Tender (241814) | 41 | 34 | 1 | 6 | 0.83 | 7.22 | 5.61 | 0.89 | 0.72 | 0.78 | 0.00 |
| Starvation Effigy (245567) | 8 | 0 | 3 | 5 | 0.00 | 9.17 | 0.00 | 7.39 | 1.78 | 0.00 | 0.00 |
| Spirit of Hunger (245855) | 9 | 0 | 9 | 0 | 0.00 | 4.00 | 0.00 | 3.78 | 0.22 | 0.00 | 0.00 |
| Keen-Eyed Striker (245752) | 1 | 0 | 1 | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - | 0.00 |


## Every ability's casts per minute per spec, reference against ours

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Friendlies (type cast, the same ability within 250 ms once), fight 0-270.003 s
- source: ours before runs 2: rotation, heal, cooldown, kick, item, lust, chain and walk casts (the same spell within 0.35 s once); 18 parties, run
- source: cpm = casts per minute of the window; never cast = the reference casts it and ours never does; abilities of the same name merge
- headline: abilities the reference casts and ours never does **31**

### Monk-Brewmaster: casts per minute (reference 4.5 min; ours 23.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 119582 | Purifying Brew | 9.11 | 11.6 | 1.28 |  |
| 121253 | Keg Smash | 10.4 | 7.33 | 0.70 |  |
| 205523 | Blackout Kick | 9.56 | 5.32 | 0.56 |  |
| 115181 | Breath of Fire | 9.33 | 4.15 | 0.44 |  |
| 100780 | Tiger Palm | 8.89 | 2.60 | 0.29 |  |
| 109132 | Roll | 3.11 | 3.18 | 1.02 |  |
| 1241059 | Celestial Infusion | 2.67 | 3.06 | 1.15 |  |
| 115546 | Provoke | 2.44 | 3.06 | 1.25 |  |
| 116705 | Spear Hand Strike | 2.22 | 1.34 | 0.60 |  |
| 322729 | Spinning Crane Kick | 0.22 | 3.23 | 14.5 |  |
| 123986 | Chi Burst | 1.33 | 1.26 | 0.94 |  |
| 115399 | Black Ox Brew | 0.89 | 1.34 | 1.51 |  |
| 116841 | Tiger's Lust | 0.67 | 0.75 | 1.13 |  |
| 377081 | Harpoon | 1.33 | 0.00 | 0.00 | never cast |
| 115203 | Fortifying Brew | 0.44 | 0.88 | 1.98 |  |
| 1295132 | Liquid Luster | 0.00 | 1.21 | - | ours-only |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.75 | 1.70 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.44 | 0.75 | 1.70 |  |
| 116844 | Ring of Peace | 0.44 | 0.75 | 1.70 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.92 | 4.15 |  |
| 119381 | Leg Sweep | 0.22 | 0.80 | 3.58 |  |
| 322101 | Expel Harm | 0.44 | 0.21 | 0.47 |  |
| 115078 | Paralysis | 0.44 | 0.13 | 0.28 |  |
| 322109 | Touch of Death | 0.44 | 0.00 | 0.00 | never cast |
| 1236616 | Light's Potential | 0.22 | 0.00 | 0.00 | never cast |

### Shaman-Restoration: casts per minute (reference 4.5 min; ours 23.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 61295 | Riptide | 5.56 | 6.45 | 1.16 |  |
| 77472 | Healing Wave | 7.33 | 3.94 | 0.54 |  |
| 1064 | Chain Heal | 6.67 | 2.43 | 0.36 |  |
| 5394 | Healing Stream Totem | 2.44 | 3.14 | 1.29 |  |
| 8004 | Healing Surge | 0.00 | 3.39 | - | ours-only |
| 188443 | Chain Lightning | 1.33 | 2.01 | 1.51 |  |
| 77130 | Purify Spirit | 0.89 | 2.43 | 2.73 |  |
| 73685 | Unleash Life | 1.56 | 1.68 | 1.08 |  |
| 444995 | Surging Totem | 1.78 | 1.05 | 0.59 |  |
| 108287 | Totemic Projection | 1.56 | 0.88 | 0.57 |  |
| 1267068 | Stormstream Totem | 0.67 | 1.17 | 1.76 |  |
| 470411 | Flame Shock | 0.44 | 1.09 | 2.45 |  |
| 378081 | Nature's Swiftness | 0.67 | 0.80 | 1.19 |  |
| 58875 | Spirit Walk | 0.67 | 0.75 | 1.13 |  |
| 108280 | Healing Tide Totem | 0.44 | 0.96 | 2.17 |  |
| 1291894 | Soulcoiler Ritual Vessel | 0.44 | 0.75 | 1.70 |  |
| 108271 | Astral Shift | 0.22 | 0.96 | 4.34 |  |
| 57994 | Wind Shear | 0.44 | 0.67 | 1.51 |  |
| 1239490 | Placing Offering | 1.11 | 0.00 | 0.00 | never cast |
| 2645 | Ghost Wolf | 0.67 | 0.38 | 0.57 |  |
| 1295132 | Liquid Luster | 0.22 | 0.75 | 3.39 |  |
| 98008 | Spirit Link Totem | 0.22 | 0.67 | 3.02 |  |
| 2825 | Bloodlust | 0.22 | 0.59 | 2.64 |  |
| 51505 | Lava Burst | 0.44 | 0.29 | 0.66 |  |
| 33697 | Blood Fury | 0.44 | 0.00 | 0.00 | never cast |
| 188196 | Lightning Bolt | 0.44 | 0.00 | 0.00 | never cast |
| 188389 | Flame Shock | 0.44 | 0.00 | 0.00 | never cast |
| 79206 | Spiritwalker's Grace | 0.44 | 0.00 | 0.00 | never cast |
| 377081 | Harpoon | 0.44 | 0.00 | 0.00 | never cast |
| 192077 | Wind Rush Totem | 0.22 | 0.00 | 0.00 | never cast |
| 1239001 | Gather Berries | 0.22 | 0.00 | 0.00 | never cast |
| 462854 | Skyfury | 0.00 | 0.17 | - | ours-only |
| 52127 | Water Shield | 0.00 | 0.08 | - | ours-only |

### Druid-Feral: casts per minute (reference 4.5 min; ours 23.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 106785 | Swipe | 14.0 | 2.30 | 0.16 |  |
| 22568 | Ferocious Bite | 8.00 | 3.90 | 0.49 |  |
| 1822 | Rake | 6.89 | 1.51 | 0.22 |  |
| 285381 | Primal Wrath | 5.11 | 1.97 | 0.39 |  |
| 441591 | Ravage | 4.89 | 1.30 | 0.27 |  |
| 106839 | Skull Bash | 2.00 | 0.92 | 0.46 |  |
| 5217 | Tiger's Fury | 1.33 | 0.88 | 0.66 |  |
| 2782 | Remove Corruption | 0.22 | 1.84 | 8.29 |  |
| 93985 | Skull Bash | 2.00 | 0.00 | 0.00 | never cast |
| 768 | Cat Form | 0.00 | 1.55 | - | ours-only |
| 252216 | Tiger Dash | 0.67 | 0.80 | 1.19 |  |
| 1243807 | Frantic Frenzy | 0.89 | 0.54 | 0.61 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.71 | 1.60 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.44 | 0.67 | 1.51 |  |
| 102547 | Prowl | 0.44 | 0.67 | 1.51 |  |
| 1236994 | Potion of Recklessness | 0.22 | 0.75 | 3.39 |  |
| 22812 | Barkskin | 0.44 | 0.46 | 1.04 |  |
| 61336 | Survival Instincts | 0.22 | 0.46 | 2.07 |  |
| 77764 | Stampeding Roar | 0.44 | 0.00 | 0.00 | never cast |
| 5215 | Prowl | 0.44 | 0.00 | 0.00 | never cast |
| 5221 | Shred | 0.00 | 0.29 | - | ours-only |
| 22842 | Frenzied Regeneration | 0.22 | 0.00 | 0.00 | never cast |
| 1239490 | Placing Offering | 0.22 | 0.00 | 0.00 | never cast |
| 2908 | Soothe | 0.22 | 0.00 | 0.00 | never cast |
| 99 | Incapacitating Roar | 0.22 | 0.00 | 0.00 | never cast |
| 58984 | Shadowmeld | 0.22 | 0.00 | 0.00 | never cast |
| 5487 | Bear Form | 0.22 | 0.00 | 0.00 | never cast |
| 1271538 | Burn Incense | 0.22 | 0.00 | 0.00 | never cast |
| 1126 | Mark of the Wild | 0.00 | 0.17 | - | ours-only |
| 1079 | Rip | 0.00 | 0.08 | - | ours-only |

### Rogue-Outlaw: casts per minute (reference 4.5 min; ours 23.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 315341 | Between the Eyes | 9.56 | 4.02 | 0.42 |  |
| 193315 | Sinister Strike | 9.78 | 3.60 | 0.37 |  |
| 185763 | Pistol Shot | 8.67 | 4.65 | 0.54 |  |
| 2098 | Dispatch | 8.00 | 3.85 | 0.48 |  |
| 13877 | Blade Flurry | 6.44 | 2.72 | 0.42 |  |
| 271877 | Blade Rush | 4.22 | 2.39 | 0.57 |  |
| 426586 | Blade Flurry | 6.44 | 0.00 | 0.00 | never cast |
| 2983 | Sprint | 3.33 | 0.75 | 0.23 |  |
| 1766 | Kick | 2.22 | 0.80 | 0.36 |  |
| 13750 | Adrenaline Rush | 1.33 | 1.42 | 1.07 |  |
| 51690 | Killing Spree | 1.33 | 1.38 | 1.04 |  |
| 441776 | Coup de Grace | 2.00 | 0.63 | 0.31 |  |
| 1966 | Feint | 0.67 | 1.80 | 2.70 |  |
| 1214909 | Roll the Bones | 0.89 | 1.42 | 1.60 |  |
| 1224098 | Tricks of the Trade | 0.67 | 0.75 | 1.13 |  |
| 381989 | Keep It Rolling | 0.67 | 0.67 | 1.01 |  |
| 195457 | Grappling Hook | 1.33 | 0.00 | 0.00 | never cast |
| 1295132 | Liquid Luster | 0.22 | 0.75 | 3.39 |  |
| 1277933 | Preparation | 0.22 | 0.71 | 3.20 |  |
| 31224 | Cloak of Shadows | 0.22 | 0.67 | 3.02 |  |
| 5277 | Evasion | 0.00 | 0.75 | - | ours-only |
| 1784 | Stealth | 0.67 | 0.00 | 0.00 | never cast |
| 5938 | Shiv | 0.44 | 0.00 | 0.00 | never cast |
| 6770 | Sap | 0.44 | 0.00 | 0.00 | never cast |
| 408 | Kidney Shot | 0.22 | 0.00 | 0.00 | never cast |
| 315496 | Slice and Dice | 0.22 | 0.00 | 0.00 | never cast |
| 2094 | Blind | 0.00 | 0.08 | - | ours-only |

### Warrior-Arms: casts per minute (reference 4.5 min; ours 23.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 845 | Cleave | 12.0 | 5.95 | 0.50 |  |
| 281000 | Execute | 12.2 | 3.77 | 0.31 |  |
| 7384 | Overpower | 8.00 | 2.22 | 0.28 |  |
| 12294 | Mortal Strike | 9.78 | 0.42 | 0.04 |  |
| 167105 | Colossus Smash | 1.33 | 1.84 | 1.38 |  |
| 6552 | Pummel | 2.44 | 0.67 | 0.27 |  |
| 260708 | Sweeping Strikes | 1.78 | 0.92 | 0.52 |  |
| 446035 | Bladestorm | 1.56 | 1.01 | 0.65 |  |
| 23920 | Spell Reflection | 1.56 | 0.59 | 0.38 |  |
| 107574 | Avatar | 0.67 | 1.30 | 1.95 |  |
| 126664 | Charge | 0.22 | 1.26 | 5.66 |  |
| 386208 | Defensive Stance | 0.67 | 0.75 | 1.13 |  |
| 386164 | Battle Stance | 0.67 | 0.75 | 1.13 |  |
| 118038 | Die by the Sword | 0.44 | 0.80 | 1.79 |  |
| 52174 | Heroic Leap | 0.44 | 0.71 | 1.60 |  |
| 1295132 | Liquid Luster | 0.22 | 0.75 | 3.39 |  |
| 202168 | Impending Victory | 0.22 | 0.71 | 3.20 |  |
| 97462 | Rallying Cry | 0.22 | 0.50 | 2.26 |  |
| 1269383 | Heroic Strike | 0.44 | 0.04 | 0.09 |  |
| 1464 | Slam | 0.44 | 0.00 | 0.00 | never cast |
| 107570 | Storm Bolt | 0.22 | 0.13 | 0.57 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.00 | 0.00 | never cast |
| 100 | Charge | 0.22 | 0.00 | 0.00 | never cast |
| 6673 | Battle Shout | 0.00 | 0.17 | - | ours-only |


