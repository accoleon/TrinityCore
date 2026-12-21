# mplus-compare: Rq8vjW6TXLaMwYPA#1 against after1

Command: `mplus-compare all --ref 26582959 --ours /home/accoleon/wowmidnight-runtime/scratch/i1903co/after1.sqlite:6 --level 24 --out stacks/active/i1903co/tree/docs/evidence/i1903co/after-own/report`

## Largest gaps

Ranked by the shortfall |1 - ours/reference| times the reference value's share of its table (a term where ours is ahead is not listed).

| # | section | what | reference | ours | ratio | weight | source |
|---|---|---|---|---|---|---|---|
| 1 | tank-gather | tank mitigation/control casts /s in the gather | 0.14 | 0.17 | 1.27 | 1.00 | tank-gather category table |
| 2 | census | Druid-Feral Swipe cpm | 14.0 | 2.76 | 0.20 | 0.28 | census |
| 3 | gather | Druid-Feral stack damage /s | 2.55M | 1.04M | 0.41 | 0.36 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 4 | census | Warrior-Arms Mortal Strike cpm | 9.78 | 0.86 | 0.09 | 0.17 | census |
| 5 | tank-gather | tank walk speed | 11.8 | 10.2 | 0.86 | 1.00 | tank-gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 6 | census | Warrior-Arms Execute cpm | 12.2 | 4.43 | 0.36 | 0.22 | census |
| 7 | audit | Shaman-Restoration Acid Rain /cs | 61.7k | 51.5k | 0.83 | 0.81 | audit ability table |
| 8 | census | Shaman-Restoration Healing Wave cpm | 7.33 | 3.00 | 0.41 | 0.19 | census |
| 9 | census | Druid-Feral Rake cpm | 6.89 | 1.72 | 0.25 | 0.14 | census |
| 10 | census | Monk-Brewmaster Tiger Palm cpm | 8.89 | 2.43 | 0.27 | 0.13 | census |
| 11 | gather | Rogue-Outlaw stack damage /s | 1.85M | 1.17M | 0.63 | 0.26 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 12 | census | Warrior-Arms Cleave cpm | 12.0 | 6.67 | 0.56 | 0.21 | census |
| 13 | census | Druid-Feral Ferocious Bite cpm | 8.00 | 3.29 | 0.41 | 0.16 | census |
| 14 | census | Rogue-Outlaw Blade Flurry cpm | 6.44 | 0.00 | 0.00 | 0.09 | census |
| 15 | census | Rogue-Outlaw Sinister Strike cpm | 9.78 | 3.57 | 0.37 | 0.14 | census |
| 16 | census | Shaman-Restoration Chain Heal cpm | 6.67 | 3.34 | 0.50 | 0.17 | census |
| 17 | census | Monk-Brewmaster Breath of Fire cpm | 9.33 | 3.86 | 0.41 | 0.14 | census |
| 18 | census | Rogue-Outlaw Between the Eyes cpm | 9.56 | 3.77 | 0.39 | 0.14 | census |
| 19 | census | Warrior-Arms Overpower cpm | 8.00 | 3.43 | 0.43 | 0.14 | census |
| 20 | census | Rogue-Outlaw Pistol Shot cpm | 8.67 | 3.81 | 0.44 | 0.12 | census |
| 21 | survival | tank Stagger cleared /s | 913.3k | 574.2k | 0.63 | 0.18 | survival: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 22 | census | Druid-Feral Ravage cpm | 4.89 | 1.57 | 0.32 | 0.10 | census |
| 23 | census | Monk-Brewmaster Blackout Kick cpm | 9.56 | 5.29 | 0.55 | 0.14 | census |
| 24 | census | Rogue-Outlaw Dispatch cpm | 8.00 | 4.00 | 0.50 | 0.11 | census |
| 25 | census | Druid-Feral Primal Wrath cpm | 5.11 | 2.34 | 0.46 | 0.10 | census |

## Damage per in-combat second per spec and ability

- source: reference Rq8vjW6TXLaMwYPA#1 DamageDone/Friendlies and Casts/Friendlies events, fight 0-270.003 s
- source: ours after1 runs 6: Combat.damage.done (target_entry > 0), Combat.rotation.cast_verified / cast_unverified (not-cast reasons out), Combat.heal.cast of unverified spells; 18 parties, window run
- source: in-combat seconds: a player's damage and cast times merged where <= 5 s apart, +1 s per interval (both sides)
- headline: party ratio **1.11**; Monk-Brewmaster ratio **0.86**; Shaman-Restoration ratio **0.90**; Druid-Feral ratio **0.94**; Rogue-Outlaw ratio **1.05**; Warrior-Arms ratio **1.50**

### Per spec, reference against ours pooled over the parties

Source: tgt/s = distinct hostile targets damaged per 1-s bin with damage; 7+ tgt = only the 1-s bins with 7 or more targets

| spec | ref dmg | ref cs | ref /cs | ours dmg/party | ours cs/party | ours /cs | ratio /cs | tgt/s ref | tgt/s ours | ref /s 7+ tgt | ours /s 7+ tgt | ratio 7+ tgt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | 101192257 | 248.2 | 407.8k | 17.73M | 50.6 | 350.1k | 0.86 | 9.71 | 9.93 | 510.7k | 530.8k | 1.04 |
| Shaman-Restoration | 17518156 | 229.5 | 76.3k | 3.29M | 48.0 | 68.5k | 0.90 | 5.60 | 4.52 | 234.2k | 271.2k | 1.16 |
| Druid-Feral | 254885533 | 207.6 | 1.23M | 33.67M | 29.1 | 1.16M | 0.94 | 10.0 | 10.2 | 1.51M | 1.83M | 1.21 |
| Rogue-Outlaw | 188189442 | 236.9 | 794.2k | 29.87M | 35.9 | 831.3k | 1.05 | 9.06 | 9.44 | 1.04M | 1.34M | 1.29 |
| Warrior-Arms | 204436905 | 219.9 | 929.7k | 45.59M | 32.6 | 1.40M | 1.50 | 9.78 | 11.0 | 1.15M | 2.01M | 1.74 |
| party (sum of /cs) | - | - | 3.44M | - | - | 3.80M | 1.11 | - | - | - | - | - |

### Per party: damage per in-combat second, sum of the matched specs

| party | window s | ends | sum /cs | of ref | Brewma | Restor | Feral | Outlaw | Arms |
|---|---|---|---|---|---|---|---|---|---|
| after1 run 6 og | 80.8 | key start to first wipe | 5.86M | 1.71 | 387.4k | 78.7k | 2.31M | 884.1k | 2.20M |
| after1 run 6 od | 83.2 | key start to first wipe | 4.95M | 1.44 | 372.0k | 99.7k | 2.29M | 1.07M | 1.11M |
| after1 run 6 of | 79.4 | key start to first wipe | 4.90M | 1.43 | 319.9k | 67.5k | 1.10M | 945.4k | 2.47M |
| after1 run 6 oc | 82.7 | key start to first wipe | 4.89M | 1.42 | 507.9k | 106.9k | 1.39M | 1.03M | 1.86M |
| after1 run 6 pf | 73.0 | key start to first wipe | 4.66M | 1.36 | 401.8k | 62.7k | 1.10M | 995.1k | 2.10M |
| after1 run 6 ph | 63.5 | key start to first wipe | 4.61M | 1.34 | 397.6k | 35.9k | 1.34M | 1.08M | 1.76M |
| after1 run 6 ob | 67.3 | key start to first wipe | 4.26M | 1.24 | 320.7k | 122.0k | 637.1k | 898.7k | 2.28M |
| after1 run 6 oi | 70.1 | key start to first wipe | 4.10M | 1.19 | 411.2k | 40.3k | 1.30M | 779.8k | 1.57M |
| after1 run 6 pa | 94.8 | key start to first wipe | 4.07M | 1.18 | 371.0k | 75.4k | 1.31M | 807.5k | 1.51M |
| after1 run 6 pg | 73.6 | key start to first wipe | 3.93M | 1.14 | 364.6k | 88.0k | 1.10M | 1.29M | 1.09M |
| after1 run 6 oe | 94.6 | key start to first wipe | 3.29M | 0.96 | 489.2k | 58.4k | 947.4k | 823.0k | 970.2k |
| after1 run 6 pi | 57.6 | key start to first wipe | 3.07M | 0.89 | 233.1k | 82.0k | 1.43M | 482.4k | 844.3k |
| after1 run 6 pe | 73.1 | key start to first wipe | 2.48M | 0.72 | 373.8k | 85.2k | 737.5k | 1.06M | 221.8k |
| after1 run 6 pb | 68.0 | key start to first wipe | 1.54M | 0.45 | 361.9k | 67.1k | 16.4k | 71.1k | 1.02M |
| after1 run 6 pc | 51.1 | key start to first wipe | 942.7k | 0.27 | 71.0k | 21.0k | 381.4k | 183.0k | 286.4k |
| after1 run 6 pd | 48.5 | key start to first wipe | 661.1k | 0.19 | 107.2k | 15.1k | 89.5k | 90.1k | 359.2k |
| after1 run 6 oa | 49.6 | key start to first wipe | 612.2k | 0.18 | 113.7k | 16.5k | 392.0k | 35.4k | 54.6k |
| after1 run 6 oh | 47.9 | key start to first wipe | 400.7k | 0.12 | 64.1k | 19.8k | 29.3k | 120.4k | 167.1k |

### Monk-Brewmaster: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1271011 | Harmonic Surge | 0.00 | - | 15.5 | 38.4k | 47.5 | 63.1k | 0.00 | - | 12.9 | 56.0k | 45.3k | 0.72 | 17.8k |  |
| 452333 | Overwhelming Force | 0.00 | - | 13.1 | 18.8k | 0.00 | 53.3k | 0.00 | - | 9.76 | 15.7k | 34.2k | 0.64 | 19.1k |  |
| 196733 | Special Delivery | 0.00 | - | 7.27 | 13.1k | 43.9 | 29.6k | 0.00 | - | 16.2 | 12.8k | 56.8k | 1.92 | -27.2k |  |
| 121253 | Keg Smash | 11.4 | 8.98 | 8.13 | 19.5k | 39.8 | 33.2k | 10.1 | 8.97 | 7.63 | 17.8k | 26.7k | 0.81 | 6431.0 |  |
| 1265133 | Empty Barrel | 0.00 | - | 4.74 | 57.1k | 48.8 | 19.3k | 0.00 | - | 6.98 | 54.6k | 24.4k | 1.26 | -5108.1 |  |
| 1301418 | Aflame | 0.00 | - | 7.14 | 3276.2 | 43.1 | 29.1k | 0.00 | - | 3.96 | 2925.0 | 13.9k | 0.48 | 15.3k | low |
| 100780 | Tiger Palm | 9.67 | 1.00 | 7.19 | 181.9k | 35.0 | 29.3k | 3.36 | 1.00 | 3.10 | 194.3k | 10.9k | 0.37 | 18.5k | low |
| 205523 | Blackout Kick | 10.4 | 2.84 | 5.52 | 45.8k | 40.2 | 22.5k | 7.31 | 2.80 | 4.78 | 49.1k | 16.8k | 0.74 | 5758.2 |  |
| 450763 | Aspect of Harmony | 0.00 | - | 3.43 | 3228.5 | 0.00 | 14.0k | 0.00 | - | 6.34 | 4304.8 | 22.2k | 1.59 | -8196.7 |  |
| 1292919 | Coalescence | 0.00 | - | 5.39 | 2983.6 | 0.00 | 22.0k | 0.00 | - | 3.56 | 2369.7 | 12.5k | 0.57 | 9532.1 | low |
| 148135 | Chi Burst | 0.00 | 10.5 | 5.01 | 80.5k | 42.9 | 20.4k | 0.00 | 8.04 | 3.52 | 55.8k | 12.3k | 0.60 | 8124.2 |  |
| 115181 | Breath of Fire | 10.2 | 9.29 | 4.50 | 11.7k | 44.4 | 18.3k | 5.33 | 13.4 | 3.02 | 8884.6 | 10.6k | 0.58 | 7764.6 | low |
| 387621 | Dragonfire Brew | 0.00 | - | 3.90 | 5330.1 | 45.0 | 15.9k | 0.00 | - | 2.51 | 4744.6 | 8781.0 | 0.55 | 7113.0 | low |
| 227291 | [pet] Stomp | 0.00 | - | 2.39 | 18.2k | 45.1 | 9761.6 | 0.00 | - | 2.60 | 14.9k | 9086.1 | 0.93 | 675.5 |  |
| 107270 | Spinning Crane Kick | 0.00 | 19.0 | 0.04 | 2312.0 | 63.2 | 177.0 | 0.00 | 44.8 | 4.67 | 4895.7 | 16.3k | 92.4 | -16.2k |  |
| 1301619 | Fiery Shrapnel | 0.00 | - | 1.27 | 3194.1 | 45.4 | 5161.4 | 0.00 | - | 2.23 | 7216.8 | 7814.4 | 1.51 | -2653.0 |  |
| 123725 | Breath of Fire | 0.00 | 22.0 | 1.52 | 1660.0 | 44.2 | 6194.3 | 0.00 | 35.7 | 1.19 | 1310.3 | 4158.7 | 0.67 | 2035.6 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.64 | 7956.6 | 40.7 | 2597.1 | 0.00 | - | 1.68 | 9209.5 | 5880.2 | 2.26 | -3283.1 |  |
| 0 | Melee | 0.00 | - | 1.11 | 14.8k | 42.1 | 4544.8 | 0.00 | - | 1.01 | 14.4k | 3528.0 | 0.78 | 1016.8 |  |
| 322109 | Touch of Death | 0.48 | 1.00 | 1.71 | 865.0k | 0.00 | 6971.4 | - | - | - | - | - | 0.00 | 6971.4 | MISSING |
| 1305374 | Devour Morsel | 0.00 | - | 0.22 | 15.6k | 42.9 | 880.6 | 0.00 | - | 0.62 | 18.0k | 2175.7 | 2.47 | -1295.1 |  |
| 0 | [pet] Melee | 0.00 | - | 0.10 | 3450.1 | 43.3 | 417.1 | 0.00 | - | 0.68 | 14.2k | 2377.9 | 5.70 | -1960.8 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.16 | 6293.5 | 0.00 | 659.4 | 0.00 | - | 0.35 | 8583.9 | 1233.6 | 1.87 | -574.3 |  |
| 450820 | Purified Spirit | - | - | - | - | - | - | 0.00 | - | 0.52 | 8930.0 | 1812.4 | - | -1812.4 | ours-only |
| 1287663 | Rune of Lingering | 0.00 | - | 0.07 | 392.9 | 0.00 | 280.3 | 0.00 | - | 0.12 | 399.0 | 408.4 | 1.46 | -128.2 |  |
| 116844 | Ring of Peace | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 123986 | Chi Burst | 1.45 | 0.00 | 0.00 | - | - | 0.00 | 1.65 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 1.45 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 119381 | Leg Sweep | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 0.99 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1241059 | Celestial Infusion | 2.90 | 0.00 | 0.00 | - | - | 0.00 | 4.15 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 119582 | Purifying Brew | 9.91 | 0.00 | 0.00 | - | - | 0.00 | 15.7 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322101 | Expel Harm | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.39 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 115399 | Black Ox Brew | 0.97 | 0.00 | 0.00 | - | - | 0.00 | 1.78 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1236616 | Light's Potential | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115078 | Paralysis | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.07 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 116841 | Tiger's Lust | 0.73 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115546 | Provoke | 2.66 | 0.00 | 0.00 | - | - | 0.00 | 1.45 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 116705 | Spear Hand Strike | 2.42 | 0.00 | 0.00 | - | - | 0.00 | 1.91 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322729 | Spinning Crane Kick | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 4.48 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.92 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 109132 | Roll | 3.38 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115203 | Fortifying Brew | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 1.05 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Shaman-Restoration: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 378597 | Acid Rain | 0.00 | - | 80.8 | 22.5k | 40.7 | 61.7k | 0.00 | - | 75.1 | 26.5k | 51.5k | 0.83 | 10.2k |  |
| 188443 | Chain Lightning | 1.57 | 3.00 | 9.28 | 90.3k | 66.7 | 7083.4 | 1.67 | 2.75 | 11.0 | 98.3k | 7514.2 | 1.06 | -430.7 |  |
| 1310209 | Void Eruption | 0.00 | - | 6.22 | 5065.0 | 41.4 | 4744.8 | 0.00 | - | 10.00 | 7423.1 | 6850.3 | 1.44 | -2105.5 |  |
| 188389 | Flame Shock | 0.52 | 8.50 | 0.55 | 5648.2 | 29.4 | 418.4 | 0.00 | 10.7 | 2.70 | 7116.0 | 1853.9 | 4.43 | -1435.5 |  |
| 285452 | Lava Burst | 0.00 | 1.00 | 1.87 | 163.9k | 100.0 | 1428.6 | 0.00 | 0.80 | 0.86 | 126.9k | 588.0 | 0.41 | 840.7 | low |
| 188196 | Lightning Bolt | 0.52 | 1.00 | 1.20 | 104.8k | 50.0 | 913.7 | - | - | - | - | - | 0.00 | 913.7 | MISSING |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.03 | 5874.0 | 0.00 | 25.6 | 0.00 | - | 0.26 | 8902.9 | 175.2 | 6.85 | -149.7 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.01 | 367.0 | 0.00 | 9.59 | 0.00 | - | 0.07 | 401.0 | 44.6 | 4.65 | -35.0 |  |
| 0 | Melee | - | - | - | - | - | - | 0.00 | - | 0.01 | 501.4 | 6.97 | - | -6.97 | ours-only |
| 470411 | Flame Shock | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.46 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239001 | Gather Berries | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1064 | Chain Heal | 8.10 | 0.00 | 0.00 | - | - | 0.00 | 4.86 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 462854 | Skyfury | - | - | - | - | - | - | 0.14 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 98008 | Spirit Link Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 1.04 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108271 | Astral Shift | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 1.25 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108280 | Healing Tide Totem | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.18 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77472 | Healing Wave | 8.63 | 0.00 | 0.00 | - | - | 0.00 | 4.38 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 8004 | Healing Surge | - | - | - | - | - | - | 3.47 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1267068 | Stormstream Totem | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 2.08 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77130 | Purify Spirit | 1.05 | 0.00 | 0.00 | - | - | 0.00 | 2.78 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192077 | Wind Rush Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 73685 | Unleash Life | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 2.64 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 378081 | Nature's Swiftness | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.25 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1295132 | Liquid Luster | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 51505 | Lava Burst | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.35 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 33697 | Blood Fury | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61295 | Riptide | 6.54 | 0.00 | 0.00 | - | - | 0.00 | 10.4 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 57994 | Wind Shear | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.04 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5394 | Healing Stream Totem | 2.88 | 0.00 | 0.00 | - | - | 0.00 | 5.00 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 444995 | Surging Totem | 2.09 | 0.00 | 0.00 | - | - | 0.00 | 1.74 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2645 | Ghost Wolf | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2825 | Bloodlust | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1239490 | Placing Offering | 1.31 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 108287 | Totemic Projection | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 1.60 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 52127 | Water Shield | - | - | - | - | - | - | 0.07 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 79206 | Spiritwalker's Grace | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 58875 | Spirit Walk | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1291894 | Soulcoiler Ritual Vessel | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Druid-Feral: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1079 | Rip | 0.00 | - | 23.9 | 34.1k | 39.7 | 292.9k | 0.11 | 3434.0 | 23.3 | 41.2k | 270.1k | 0.92 | 22.8k |  |
| 391710 | Rampant Ferocity | 0.00 | - | 15.1 | 60.4k | 45.5 | 184.8k | 0.00 | - | 13.5 | 60.9k | 156.6k | 0.85 | 28.2k |  |
| 1244079 | Frantic Frenzy | 0.00 | 153.8 | 9.66 | 40.1k | 37.7 | 118.6k | 0.00 | 146.2 | 12.7 | 44.0k | 147.4k | 1.24 | -28.8k |  |
| 1263908 | Unseen Swipe | 0.00 | - | 6.42 | 23.7k | 43.0 | 78.8k | 0.00 | - | 10.8 | 43.1k | 125.5k | 1.59 | -46.7k |  |
| 441812 | Dreadful Wound | 0.00 | - | 9.58 | 30.0k | 45.5 | 117.6k | 0.00 | - | 6.22 | 33.1k | 72.0k | 0.61 | 45.6k |  |
| 391356 | Tear | 0.00 | - | 5.64 | 16.6k | 38.8 | 69.2k | 0.00 | - | 8.27 | 51.8k | 95.7k | 1.38 | -26.5k |  |
| 441591 | Ravage | 6.36 | 11.0 | 6.28 | 65.8k | 37.9 | 77.0k | 3.78 | 13.9 | 5.45 | 72.1k | 63.1k | 0.82 | 14.0k |  |
| 106785 | Swipe | 18.2 | 9.38 | 6.66 | 28.7k | 76.1 | 81.7k | 6.65 | 7.62 | 3.69 | 50.6k | 42.7k | 0.52 | 39.0k | low |
| 285381 | Primal Wrath | 6.65 | 10.3 | 4.26 | 45.6k | 43.7 | 52.3k | 5.62 | 11.6 | 5.69 | 60.5k | 65.9k | 1.26 | -13.6k |  |
| 155722 | Rake | 0.00 | 13.1 | 5.20 | 32.6k | 47.4 | 63.9k | 0.00 | 9.58 | 2.18 | 38.3k | 25.2k | 0.40 | 38.6k | low |
| 22568 | Ferocious Bite | 10.4 | 1.00 | 3.23 | 228.5k | 38.9 | 39.6k | 7.91 | 1.01 | 2.88 | 249.6k | 33.4k | 0.84 | 6236.2 |  |
| 0 | Melee | 0.00 | - | 1.35 | 12.5k | 44.6 | 16.6k | 0.00 | - | 1.62 | 23.0k | 18.8k | 1.13 | -2205.9 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.96 | 9825.5 | 44.8 | 11.7k | 0.00 | - | 1.23 | 12.2k | 14.2k | 1.21 | -2462.7 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.56 | 7064.1 | 37.8 | 6838.5 | 0.00 | - | 1.37 | 9072.8 | 15.9k | 2.32 | -9039.6 |  |
| 1822 | Rake | 8.96 | 2.00 | 0.85 | 34.8k | 51.6 | 10.4k | 4.13 | 1.00 | 0.24 | 41.2k | 2833.7 | 0.27 | 7556.7 | low |
| 1305374 | Devour Morsel | 0.00 | - | 0.12 | 20.4k | 53.3 | 1473.0 | 0.00 | - | 0.27 | 23.1k | 3176.7 | 2.16 | -1703.7 |  |
| 1271636 | Twin Claw | 0.00 | - | 0.14 | 40.4k | 44.4 | 1751.3 | 0.00 | - | 0.19 | 41.2k | 2202.8 | 1.26 | -451.5 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.07 | 6104.0 | 0.00 | 882.0 | 0.00 | - | 0.10 | 7172.9 | 1178.6 | 1.34 | -296.6 |  |
| 5221 | Shred | - | - | - | - | - | - | 1.83 | 1.00 | 0.12 | 43.7k | 1335.2 | - | -1335.2 | ours-only |
| 1271863 | Unseen Slash | 0.00 | - | 0.07 | 27.1k | 28.6 | 912.5 | 0.00 | - | 0.02 | 20.6k | 236.6 | 0.26 | 675.8 | low |
| 1287663 | Rune of Lingering | 0.00 | - | 0.03 | 381.0 | 0.00 | 372.5 | 0.00 | - | 0.03 | 398.5 | 378.4 | 1.02 | -5.87 |  |
| 1263890 | Unseen Slash | 0.00 | - | 0.02 | 13.9k | 66.7 | 201.2 | 0.00 | - | 0.01 | 15.5k | 88.6 | 0.44 | 112.6 | low |
| 768 | Cat Form | - | - | - | - | - | - | 4.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1271538 | Burn Incense | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 58984 | Shadowmeld | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 102547 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.83 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 252216 | Tiger Dash | 0.87 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61336 | Survival Instincts | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 1.15 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5487 | Bear Form | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 99 | Incapacitating Roar | 0.29 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5215 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 106839 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | 2.29 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22812 | Barkskin | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.38 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77764 | Stampeding Roar | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 102543 | Incarnation: Avatar of Ashamane | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.95 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2908 | Soothe | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 93985 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 22842 | Frenzied Regeneration | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1126 | Mark of the Wild | - | - | - | - | - | - | 0.23 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1243807 | Frantic Frenzy | 1.16 | 0.00 | 0.00 | - | - | 0.00 | 1.38 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239490 | Placing Offering | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5217 | Tiger's Fury | 1.73 | 0.00 | 0.00 | - | - | 0.00 | 2.41 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1236994 | Potion of Recklessness | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2782 | Remove Corruption | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 3.78 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Rogue-Outlaw: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 22482 | Blade Flurry | 0.00 | 117.0 | 56.1 | 15.6k | 0.00 | 445.4k | 0.00 | 269.6 | 59.3 | 19.7k | 492.9k | 1.11 | -47.4k |  |
| 271881 | Blade Rush | 0.00 | 10.5 | 8.78 | 83.0k | 48.2 | 69.7k | 0.00 | 11.1 | 6.86 | 72.0k | 57.0k | 0.82 | 12.7k |  |
| 429951 | Blade Flurry | 0.00 | 3.74 | 6.36 | 55.1k | 48.8 | 50.5k | 0.00 | 5.68 | 3.68 | 58.0k | 30.6k | 0.61 | 19.9k |  |
| 0 | Melee | 0.00 | - | 3.21 | 10.7k | 45.4 | 25.5k | 0.00 | - | 3.58 | 16.9k | 29.7k | 1.17 | -4244.1 |  |
| 86392 | Main Gauche | 0.00 | - | 3.25 | 35.0k | 44.6 | 25.8k | 0.00 | - | 3.08 | 35.7k | 25.6k | 0.99 | 230.9 |  |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.52 | 143.5k | 54.5 | 20.0k | 0.00 | - | 3.63 | 163.9k | 30.2k | 1.51 | -10.2k |  |
| 315585 | Instant Poison | 0.00 | - | 3.25 | 2442.4 | 47.3 | 25.8k | 0.00 | - | 2.26 | 2060.6 | 18.8k | 0.73 | 7051.2 |  |
| 315341 | Between the Eyes | 10.9 | 1.00 | 3.23 | 141.4k | 53.5 | 25.7k | 7.33 | 1.00 | 2.01 | 137.1k | 16.7k | 0.65 | 8915.7 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.61 | 5523.7 | 52.9 | 12.8k | 0.00 | - | 2.56 | 6523.1 | 21.2k | 1.66 | -8417.9 |  |
| 2098 | Dispatch | 9.12 | 1.00 | 1.97 | 102.7k | 52.8 | 15.6k | 7.79 | 1.01 | 1.94 | 122.7k | 16.1k | 1.03 | -521.8 |  |
| 57841 | Killing Spree | 0.00 | 8.00 | 1.73 | 67.9k | 35.4 | 13.7k | 0.00 | 7.70 | 2.04 | 52.8k | 17.0k | 1.23 | -3216.9 |  |
| 57842 | Killing Spree | 0.00 | 7.83 | 1.80 | 71.9k | 44.7 | 14.3k | 0.00 | 7.67 | 1.94 | 50.5k | 16.2k | 1.13 | -1903.6 |  |
| 1310209 | Void Eruption | 0.00 | - | 1.05 | 9544.6 | 52.4 | 8378.7 | 0.00 | - | 2.01 | 12.2k | 16.7k | 1.99 | -8303.5 |  |
| 185763 | Pistol Shot | 14.2 | 1.00 | 0.95 | 31.8k | 69.6 | 7514.2 | 4.45 | 3.67 | 1.03 | 31.5k | 8574.6 | 1.14 | -1060.4 |  |
| 441144 | Unseen Blade | 0.00 | - | 0.97 | 47.9k | 36.8 | 7688.4 | 0.00 | - | 0.83 | 52.4k | 6880.0 | 0.89 | 808.4 |  |
| 1265918 | Scoundrel Strike | 0.00 | - | 0.91 | 39.6k | 51.2 | 7192.5 | 0.00 | - | 0.81 | 44.9k | 6740.0 | 0.94 | 452.5 |  |
| 1305395 | Breath of Corruption | 0.00 | - | 0.38 | 34.1k | 47.6 | 3024.1 | 0.00 | - | 0.57 | 44.0k | 4758.2 | 1.57 | -1734.0 |  |
| 1306635 | Venomfang | 0.00 | - | 0.32 | 2368.8 | 46.3 | 2569.3 | 0.00 | - | 0.59 | 4086.3 | 4934.2 | 1.92 | -2364.9 |  |
| 193315 | Sinister Strike | 11.1 | 1.00 | 0.49 | 20.8k | 40.9 | 3858.8 | 6.96 | 1.01 | 0.33 | 23.6k | 2772.4 | 0.72 | 1086.3 |  |
| 462240 | Dispatch (Coup de Grace) | 0.00 | - | 0.38 | 78.7k | 33.3 | 2988.4 | 0.00 | - | 0.25 | 110.6k | 2052.1 | 0.69 | 936.3 |  |
| 197834 | Sinister Strike | 0.00 | 0.43 | 0.19 | 18.7k | 31.6 | 1500.1 | 0.00 | 0.72 | 0.22 | 21.7k | 1810.0 | 1.21 | -309.9 |  |
| 462140 | Dispatch (Coup de Grace) | 0.00 | - | 0.20 | 42.2k | 33.3 | 1602.3 | 0.00 | - | 0.15 | 62.9k | 1264.2 | 0.79 | 338.0 |  |
| 462239 | Dispatch (Coup de Grace) | 0.00 | - | 0.22 | 46.4k | 44.4 | 1764.1 | 0.00 | - | 0.11 | 45.1k | 905.8 | 0.51 | 858.2 | low |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5969.0 | 0.00 | 831.3 | 0.00 | - | 0.18 | 8767.2 | 1518.2 | 1.83 | -686.8 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.05 | 373.5 | 0.00 | 357.8 | 0.00 | - | 0.05 | 398.5 | 396.8 | 1.11 | -39.0 |  |
| 5938 | Shiv | 0.51 | 1.00 | 0.01 | 8743.0 | 50.0 | 73.8 | - | - | - | - | - | 0.00 | 73.8 | MISSING |
| 51690 | Killing Spree | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 2.50 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5277 | Evasion | - | - | - | - | - | - | 1.39 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13877 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | 5.57 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1966 | Feint | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 3.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2094 | Blind | - | - | - | - | - | - | 0.19 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13750 | Adrenaline Rush | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 2.69 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1766 | Kick | 2.53 | 0.00 | 0.00 | - | - | 0.00 | 1.76 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1784 | Stealth | 0.76 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2983 | Sprint | 3.80 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1277933 | Preparation | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 1.39 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 408 | Kidney Shot | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 31224 | Cloak of Shadows | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 1.58 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 315496 | Slice and Dice | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 195457 | Grappling Hook | 1.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 381989 | Keep It Rolling | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6770 | Sap | 0.51 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 426586 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1214909 | Roll the Bones | 1.01 | 0.00 | 0.00 | - | - | 0.00 | 3.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 271877 | Blade Rush | 4.81 | 0.00 | 0.00 | - | - | 0.00 | 4.27 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 441776 | Coup de Grace | 2.28 | 0.00 | 0.00 | - | - | 0.00 | 1.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1224098 | Tricks of the Trade | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.76 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Warrior-Arms: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 50622 | Bladestorm | 0.00 | 123.1 | 14.2 | 33.6k | 44.0 | 131.8k | 0.00 | 146.0 | 29.7 | 66.7k | 414.2k | 3.14 | -282.4k |  |
| 446005 | Reap the Storm | 0.00 | - | 19.8 | 81.1k | 43.8 | 184.5k | 0.00 | - | 16.6 | 142.0k | 231.3k | 1.25 | -46.8k |  |
| 845 | Cleave | 14.7 | 10.2 | 13.0 | 48.4k | 45.8 | 121.0k | 14.3 | 11.2 | 18.1 | 94.8k | 253.1k | 2.09 | -132.0k |  |
| 315961 | Dreadnaught | 0.00 | - | 9.89 | 34.6k | 57.7 | 91.9k | 0.00 | - | 6.10 | 65.9k | 85.2k | 0.93 | 6698.5 |  |
| 260798 | Execute | 0.00 | 1.87 | 6.98 | 138.6k | 61.2 | 64.9k | 0.00 | 1.46 | 3.07 | 185.1k | 42.8k | 0.66 | 22.1k |  |
| 7384 | Overpower | 9.82 | 1.86 | 4.56 | 139.2k | 59.7 | 42.4k | 7.35 | 1.89 | 3.00 | 181.0k | 41.9k | 0.99 | 533.3 |  |
| 12294 | Mortal Strike | 12.0 | 1.14 | 2.92 | 119.3k | 50.0 | 27.1k | 1.84 | 12.9 | 3.98 | 140.6k | 55.5k | 2.05 | -28.4k |  |
| 388539 | Rend | 0.00 | - | 3.35 | 6856.6 | 47.5 | 31.1k | 0.00 | - | 3.27 | 8635.7 | 45.7k | 1.47 | -14.5k |  |
| 1300660 | Concussive Slam | 0.00 | - | 3.77 | 14.6k | 58.6 | 35.0k | 0.00 | - | 2.82 | 27.8k | 39.4k | 1.13 | -4409.0 |  |
| 445579 | Slayer's Strike | 0.00 | - | 3.91 | 101.1k | 45.6 | 36.3k | 0.00 | - | 2.53 | 144.4k | 35.4k | 0.97 | 910.2 |  |
| 167105 | Colossus Smash | 1.64 | 11.3 | 0.85 | 25.6k | 48.5 | 7902.8 | 4.39 | 14.9 | 4.09 | 52.5k | 57.1k | 7.23 | -49.2k |  |
| 1464 | Slam | 0.55 | 31.5 | 2.63 | 85.2k | 49.2 | 24.4k | 0.00 | - | 2.40 | 122.5k | 33.6k | 1.38 | -9154.9 |  |
| 1269383 | Heroic Strike | 0.55 | 21.5 | 4.17 | 198.0k | 62.8 | 38.7k | 0.61 | 1.00 | 0.09 | 129.6k | 1323.5 | 0.03 | 37.4k | low |
| 0 | Melee | 0.00 | - | 1.71 | 31.0k | 33.6 | 15.9k | 0.00 | - | 1.27 | 42.1k | 17.8k | 1.12 | -1833.4 |  |
| 262115 | Deep Wounds | 0.00 | - | 2.44 | 7575.3 | 43.9 | 22.7k | 0.00 | - | 0.69 | 7799.7 | 9662.9 | 0.43 | 13.0k | low |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.58 | 138.7k | 44.7 | 24.0k | 0.00 | - | 0.51 | 85.7k | 7148.8 | 0.30 | 16.8k | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.82 | 10.2k | 43.4 | 7669.5 | 0.00 | - | 0.70 | 12.0k | 9804.6 | 1.28 | -2135.1 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.94 | 7232.1 | 41.7 | 8748.4 | 0.00 | - | 0.52 | 8911.2 | 7324.6 | 0.84 | 1423.8 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.03 | 4400.9 | 42.3 | 9546.5 | 0.00 | - | 0.36 | 4536.5 | 5087.5 | 0.53 | 4458.9 | low |
| 1306635 | Venomfang | 0.00 | - | 0.27 | 1900.7 | 40.0 | 2506.6 | 0.00 | - | 0.10 | 2107.0 | 1448.6 | 0.58 | 1058.0 | low |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5851.8 | 0.00 | 904.8 | 0.00 | - | 0.06 | 7098.8 | 833.5 | 0.92 | 71.3 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.04 | 365.1 | 0.00 | 368.6 | 0.00 | - | 0.02 | 416.3 | 307.5 | 0.83 | 61.1 |  |
| 52174 | Heroic Leap | 0.55 | 4.00 | 0.01 | 1387.0 | 12.5 | 50.5 | 0.00 | - | 0.01 | 2528.3 | 137.7 | 2.73 | -87.2 |  |
| 202168 | Impending Victory | 0.27 | 1.00 | 0.00 | 3995.0 | 0.00 | 18.2 | 0.31 | 3.33 | 0.01 | 8761.6 | 149.1 | 8.21 | -130.9 |  |
| 126664 | Charge | 0.27 | 1.00 | 0.00 | 1045.0 | 0.00 | 4.75 | 0.00 | 11.0 | 0.01 | 2411.9 | 90.3 | 19.0 | -85.5 |  |
| 107570 | Storm Bolt | 0.27 | 1.00 | 0.00 | 4011.0 | 100.0 | 18.2 | 0.20 | 1.00 | 0.00 | 6648.5 | 22.6 | 1.24 | -4.39 |  |
| 97462 | Rallying Cry | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.92 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 100 | Charge | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.20 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 281000 | Execute | 15.0 | 0.00 | 0.00 | - | - | 0.00 | 9.50 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 107574 | Avatar | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 2.35 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 118038 | Die by the Sword | 0.55 | 0.00 | 0.00 | - | - | 0.00 | 1.43 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 260708 | Sweeping Strikes | 2.18 | 0.00 | 0.00 | - | - | 0.00 | 2.04 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386208 | Defensive Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.84 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 446035 | Bladestorm | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 2.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386164 | Battle Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.84 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6552 | Pummel | 3.00 | 0.00 | 0.00 | - | - | 0.00 | 1.53 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 23920 | Spell Reflection | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 1.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6673 | Battle Shout | - | - | - | - | - | - | 0.20 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295132 | Liquid Luster | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |


## Tank survival: damage taken, avoidance, absorbs, the deferred-damage pool, healing received

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster (actor 1): DamageTaken/Friendlies and Healing/Friendlies events, gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours after1 runs 6: the Monk-Brewmaster tank's Combat.damage.taken and Combat.damage.stagger_cleared, the members' Combat.heal.done on the tank; 14 parties, gather:1: stand -3 s to +29 s, cut at the tank's death; rates per alive second pooled over the parties
- source: units: after armor and damage-taken modifiers, before absorbs (Warcraft Logs amount + absorbed, ours `original`); pool = Stagger (absorb 115069, tick 124255); the reference's cleared amount = absorbed into the pool - ticks - the pool's change (pool = tick x 20), ours the stagger_cleared rows of a spell
- headline: effective loss ref /s **155.5k**; effective loss ours /s **302.1k**; cleared share ref **0.76**; cleared share ours **0.60**

### Monk-Brewmaster: per second of the window (reference 32 s; ours 421 tank-alive s over 14 parties)

| term | reference | ours | ratio |
|---|---|---|---|
| effective health loss /s (health lost + pool growth - healing) | 155.5k | 302.1k | 1.94 |
| health removed /s (pool ticks included) | 420.9k | 348.4k | 0.83 |
| Stagger ticks /s | 161.1k | 90.9k | 0.56 |
| absorbed into Stagger /s | 1.21M | 952.7k | 0.79 |
| Stagger cleared /s | 913.3k | 574.2k | 0.63 |
| Stagger cleared share | 0.76 | 0.60 | 0.80 |
| incoming after mitigation /s | 1.56M | 1.35M | 0.86 |
| healing received /s (effective) | 397.7k | 333.9k | 0.84 |
| absorbs other than the pool /s | 143.5k | 84.0k | 0.59 |
| melee swings per s | 5.78 | 5.06 | 0.87 |
| share of swings avoided | 0.64 | 0.64 | 0.99 |

### Healing received by spell, per second

| spell | reference | ours |
|---|---|---|
| Gai Plin's Imperial Brew | 52.2k | 78.7k |
| Vital Flame | 71.2k | 44.5k |
| Celestial Fortune | 71.5k | 43.8k |
| Leech | 44.6k | 40.0k |
| Gift of the Ox | 37.2k | 31.7k |
| Refreshing Drink | 25.8k | 8496.5 |
| Chain Heal | 16.2k | 17.8k |
| Concentrated Silvermoon Health Potion | 19.2k | 7961.7 |
| Riptide | 9478.9 | 9677.4 |
| Healing Stream Totem | 10.3k | 7018.5 |
| Stormstream Totem | 8575.0 | 8294.4 |
| Earth Shield | 8503.5 | 5500.8 |
| Healing Rain | 4787.9 | 6007.5 |
| Tidewaters | 3161.8 | 2762.6 |
| Healing Wave | 0.00 | 5443.5 |

### Absorbs other than the pool, per second

| spell | reference | ours |
|---|---|---|
| Celestial Infusion | 80.1k | 39.3k |
| Elixir of Determination | 40.2k | 38.1k |
| Soulcoil Barrier | 16.8k | 1220.9 |
| Yu'lon's Grace | 4638.2 | 5093.9 |
| Condensation | 1692.4 | 412.0 |

### Incoming damage by source creature and ability, per second

| source | ability | reference | ours |
|---|---|---|
| Thornclaw Gatherer / Melee | 587.3k | 475.2k |
| Territorial Matriarch / Melee | 409.2k | 307.0k |
| Keen-Eyed Striker / Melee | 245.8k | 205.7k |
| Spirit of Hunger / Melee | 182.9k | 61.9k |
| Curious Yearling / Melee | 45.7k | 125.7k |
| Earthwhisper Tender / Melee | 54.8k | 69.4k |
| Spirit of Hunger / Feast of Misery | 37.1k | 57.2k |
| Keen-Eyed Striker / Razor Dive | 0.00 | 22.5k |
| Thornclaw Gatherer / Rotten Supplies | 0.00 | 15.2k |
| Thornclaw Gatherer / Rotten Ground | 0.00 | 7582.8 |

Note: ours: 66 of 772 landed swings came from behind the tank (`front` false)
Note: ours: the tank dies in 5 of 14 windows, 17.3-29.0 s after the stand

## Gather to stack: first damage from the stand, burst casts and their targets, compaction

- source: reference Rq8vjW6TXLaMwYPA#1: DamageDone/Friendlies and Casts/Friendlies events 10.3-61 s; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours after1 runs 6: Combat.damage.done and every cast row (rotation, heal, cooldown, kick, item, lust, the chain's draw / tag_cast / ring), each party's chain begin and stand rows (gather:1); 14 parties, each from the chain begin - 6 s to the party's next wipe or stand + 30 s
- source: creatures = distinct creatures the player damages in the 3 s after the cast; the new pack = creatures first hit from begin - 1 s that took no damage before the window
- headline: Brewmaster Keg Smash first after the stand / creatures **ref +0.1 s/13, ours +6.0 s/17**; Brewmaster Breath of Fire first after the stand / creatures **ref +3.8 s/16, ours +6.5 s/17**; Restoration Chain Heal first after the stand / creatures **ref +1.2 s/5, ours +8.9 s/9.00**; Feral Primal Wrath first after the stand / creatures **ref +5.4 s/17, ours +11.8 s/17.0**; Feral Frantic Frenzy first after the stand / creatures **ref +6.4 s/18, ours +14.8 s/17**; Feral Swipe first after the stand / creatures **ref +9.4 s/18, ours +9.8 s/17.0**; Feral Incarnation: Avatar of Ashamane first after the stand / creatures **ref +5.0 s/17, ours +8.5 s/17.0**; Feral Tiger's Fury first after the stand / creatures **ref +5.0 s/17, ours +8.6 s/17**; Outlaw Blade Flurry first after the stand / creatures **ref +5.9 s/17, ours +7.2 s/16**; Outlaw Killing Spree first after the stand / creatures **ref +2.3 s/12, ours +7.9 s/16.0**; Outlaw Blade Rush first after the stand / creatures **ref +6.7 s/17, ours +8.0 s/16.0**; Outlaw Adrenaline Rush first after the stand / creatures **ref +1.9 s/12, ours +0.2 s/15.5**; Arms Bladestorm first after the stand / creatures **ref +5.5 s/17, ours +8.8 s/16.0**; Arms Cleave first after the stand / creatures **ref +0.1 s/6, ours +1.6 s/16**; Arms Avatar first after the stand / creatures **ref +4.7 s/17, ours +6.1 s/16.0**; Arms Colossus Smash first after the stand / creatures **ref +4.7 s/17, ours +7.0 s/16**; Arms Sweeping Strikes first after the stand / creatures **ref +21.1 s/14, ours +0.9 s/12.0**

### First damage on the new pack (s from the stand) and damage per second in the gather and the stack

| spec | ref first | ref gather /s | ref stack /s | ours first (median) | ours earliest | ours gather /s (median) | ours stack /s (median) |
|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | -9.60 | 26.5k | 852.2k | -20.2 | -26.0 | 61.4k | 613.1k |
| Shaman-Restoration | 3.00 | 0.00 | 117.4k | -16.0 | -24.3 | 8060.6 | 119.0k |
| Druid-Feral | 1.40 | 0.00 | 2.55M | -1.73 | -10.3 | 1634.9 | 1.04M |
| Rogue-Outlaw | -10.2 | 77.4k | 1.85M | -7.11 | -9.64 | 21.0k | 1.17M |
| Warrior-Arms | -4.00 | 4343.7 | 1.79M | -0.85 | -10.9 | 1077.7 | 2.00M |

### Burst and area casts around the stand: reference time/creatures, ours pooled

| spec | cast | ref (s from stand / creatures) | ref first after | ref creatures | ours before n | ours before creatures | ours after n | ours after creatures | ours first after (median per party) |
|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | Keg Smash | -10.1/3 -4.9/7 +0.1/13 +5.8/18 +10.6/18 +15.3/16 +19.3/15 +23.3/13 +28.1/14 | 0.10 | 13 | 59 | 4 | 59 | 17 | 6.03 |
| Monk-Brewmaster | Breath of Fire | -2.9/8 +3.8/16 +8.6/18 +13.3/18 +18.4/15 +21.4/14 +27.1/14 +29.1/14 | 3.80 | 16 | 5 | 12 | 59 | 17 | 6.54 |
| Monk-Brewmaster | Invoke Niuzao, the Black Ox | -0.9/8 | - | - | 0 | - | 28 | 15.0 | 1.30 |
| Shaman-Restoration | Chain Heal | +1.2/5 +2.4/7 +4.8/16 +14/17 +18.5/14 +20.2/14 +24.4/8 +28.8/0 | 1.20 | 5 | 6 | 1.00 | 48 | 9.00 | 8.89 |
| Druid-Feral | Primal Wrath | +5.4/17 +11.4/18 +21.4/14 | 5.40 | 17 | 0 | - | 38 | 17.0 | 11.8 |
| Druid-Feral | Frantic Frenzy | +6.4/18 | 6.40 | 18 | 0 | - | 9 | 17 | 14.8 |
| Druid-Feral | Swipe | +9.4/18 +16.4/16 +19.4/15 +22.4/14 +24.4/13 +27.4/14 +29.4/13 | 9.40 | 18 | 4 | 1.00 | 36 | 17.0 | 9.76 |
| Druid-Feral | Incarnation: Avatar of Ashamane | +5/17 | 5.00 | 17 | 0 | - | 26 | 17.0 | 8.46 |
| Druid-Feral | Tiger's Fury | +5/17 | 5.00 | 17 | 0 | - | 13 | 17 | 8.56 |
| Rogue-Outlaw | Blade Flurry | -2.7/10 +5.9/17 +9.9/14 +13.3/18 +19.3/14 +26/13 | 5.90 | 17 | 10 | 2.50 | 35 | 16 | 7.15 |
| Rogue-Outlaw | Killing Spree | +2.3/12 +16.5/15 | 2.30 | 12 | 0 | - | 50 | 16.0 | 7.91 |
| Rogue-Outlaw | Blade Rush | -0.7/11 +6.7/17 +14.1/18 +21.8/14 | 6.70 | 17 | 18 | 2.00 | 58 | 16.0 | 7.96 |
| Rogue-Outlaw | Adrenaline Rush | +1.9/12 +16.2/13 | 1.90 | 12 | 0 | - | 52 | 15.5 | 0.18 |
| Warrior-Arms | Bladestorm | +5.5/17 +15.8/16 | 5.50 | 17 | 0 | - | 42 | 16.0 | 8.81 |
| Warrior-Arms | Cleave | +0.1/6 +3.5/14 +8.9/18 +11.2/18 +13.5/18 +18.9/15 +21.8/14 +24.1/13 +26.4/13 +28.8/14 | 0.10 | 6 | 5 | 1 | 113 | 16 | 1.61 |
| Warrior-Arms | Avatar | +4.7/17 | 4.70 | 17 | 0 | - | 42 | 16.0 | 6.12 |
| Warrior-Arms | Colossus Smash | +4.7/17 | 4.70 | 17 | 0 | - | 37 | 16 | 7.04 |
| Warrior-Arms | Sweeping Strikes | -10.6/0 +21.1/14 | 21.1 | 14 | 4 | 3.50 | 10 | 12.0 | 0.93 |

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
| after1 run 6 oe | 16 | 8 | 34.3 |
| after1 run 6 og | 17 | 13 | 23.1 |
| after1 run 6 oi | 17 | 11 | 29.2 |
| after1 run 6 pb | 17 | 11 | 25.9 |
| after1 run 6 pf | 17 | 13 | 42.6 |
| after1 run 6 ph | 17 | 13 | 16.3 |
| after1 run 6 pi | 17 | 9 | 32.0 |


## Healer: per-second timeline, heal targets, proactive casts, the projection against actual damage

- source: reference Rq8vjW6TXLaMwYPA#1 healer Shaman-Restoration: DamageTaken/Friendlies, Healing/Friendlies, Casts/Friendlies 14.3-62 s (gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s)
- source: ours after1 runs 6: the healer's Combat.heal.cast (the projection the heal pick read), Combat.heal.done, Combat.rotation.cast_verified, the members' Combat.damage.taken; 14 parties, chain begin - 2 s to stand + 31 s
- source: projection check: the pick's numbers against the target's damage in the next 2.5 s (`original`, pool ticks out) and the health removed (pool ticks in), % of max health; taken = amount + absorbed, pool ticks out
- headline: tank picks at the stand **50**; predicted loss % **94.1**; actual original % **293.0**; actual removed % **80.8**; projected 0 **4**; proactive share ref **0.20**; proactive share ours **0.48**

### Per-second timeline from the stand (2-s means; ours median over the parties)

| s from stand | ref party taken /s | ref healer effective /s | ours party taken /s | ours healer effective /s |
|---|---|---|---|---|
| -6..-4 | 0.00 | 0.00 | 740.5k | 148.6k |
| -4..-2 | 248.3k | 6307.0 | 475.4k | 234.8k |
| -2..+0 | 1.02M | 155.9k | 725.7k | 182.2k |
| +0..+2 | 1.57M | 432.9k | 749.4k | 283.9k |
| +2..+4 | 1.27M | 151.2k | 1.28M | 235.6k |
| +4..+6 | 1.41M | 246.7k | 1.86M | 247.8k |
| +6..+8 | 1.03M | 80.7k | 1.59M | 266.2k |
| +8..+10 | 3.06M | 1.08M | 1.62M | 281.3k |
| +10..+12 | 1.82M | 801.2k | 2.02M | 236.8k |
| +12..+14 | 2.39M | 691.3k | 1.70M | 193.5k |
| +14..+16 | 2.70M | 159.1k | 2.21M | 235.0k |
| +16..+18 | 2.39M | 451.7k | 1.99M | 145.1k |
| +18..+20 | 2.48M | 224.9k | 1.87M | 288.5k |
| +20..+22 | 3.26M | 386.7k | 2.49M | 225.2k |
| +22..+24 | 1.66M | 131.0k | 2.32M | 301.7k |
| +24..+26 | 2.02M | 396.0k | 2.30M | 213.5k |
| +26..+28 | 3.79M | 386.8k | 2.49M | 266.5k |
| +28..+30 | 1.39M | 133.1k | 2.23M | 223.2k |

### Heal targets, stand 0-30 s: share of the healer's effective healing by target role

| role | reference | ours |
|---|---|---|
| tank | 0.16 | 0.24 |
| healer | 0.61 | 0.36 |
| dps | 0.23 | 0.39 |

### Casts on a target at 90% health or more (proactive), stand 0-30 s

| side | proactive | casts with a known target health | share |
|---|---|---|---|
| reference | 4 | 20 | 0.20 |
| ours | 93 | 192 | 0.48 |

### Ours: projection at the heal pick against the damage that arrived (medians, % of max health)

Source: Combat.heal.cast against Combat.damage.taken in the next 2.5 s

| target | phase | picks | now % | projected % | predicted loss % | rate loss % | actual original % | actual removed % | projected 0 | swing term |
|---|---|---|---|---|---|---|---|---|---|---|
| dps Druid-Feral | gather | 10 | 80.7 | 79.7 | 27.6 | 0.00 | 51.9 | 5.18 | 0 | 1 |
| dps Druid-Feral | stand | 22 | 75.4 | 52.7 | 42.0 | 30.8 | 48.3 | 42.0 | 2 | 1 |
| dps Rogue-Outlaw | gather | 5 | 56.2 | 21.2 | 29.3 | 18.6 | 43.8 | 18.6 | 1 | 0 |
| dps Rogue-Outlaw | stand | 20 | 82.7 | 57.3 | 47.9 | 27.6 | 34.2 | 30.8 | 3 | 0 |
| dps Warrior-Arms | gather | 9 | 100.0 | 49.4 | 45.3 | 0 | 0.00 | 0.00 | 1 | 1 |
| dps Warrior-Arms | stand | 20 | 84.7 | 50.4 | 51.0 | 29.9 | 49.0 | 39.4 | 4 | 1 |
| healer Shaman-Restoration | gather | 13 | 84.8 | 76.8 | 27.1 | 17.6 | 38.1 | 32.1 | 0 | 0 |
| healer Shaman-Restoration | stand | 9 | 96.0 | 83.3 | 44.5 | 44.5 | 17.2 | 15.0 | 1 | 1 |
| tank Monk-Brewmaster | gather | 5 | 55.0 | 31.3 | 41.3 | 41.3 | 18.2 | 18.2 | 0 | 0 |
| tank Monk-Brewmaster | stand | 50 | 87.4 | 52.3 | 94.1 | 67.6 | 293.0 | 80.8 | 4 | 50 |


## The tank's gather: casts per category, walk speed, first damage to the stand

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster: Casts/Friendlies 16.3-31 s; positions from every cached page with resources; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours after1 runs 6: the tank's rotation, cooldown, walk (move_ability ok), kick, item and chain (draw, tag_cast, ring) casts, the same spell within 0.35 s once; event x/y; chain begin to stand (no stand: to the wipe, the tank's death or begin + 60 s); 18 parties
- source: categories: the tool's spec table (present), DB2 spell effects for the rest; speed = distance per second between position samples, seconds under 40 yd/s
- headline: walk speed ref yd/s **11.8**; walk speed ours yd/s **10.2**; mitigation/control ref /s **0.14**; mitigation/control ours /s **0.17**

### Casts per second of the gather by category (reference 14.7 s; ours 440 party-s over 18 parties)

| category | reference /s | ours /s | ratio |
|---|---|---|---|
| tag/damage | 0.48 | 0.43 | 0.89 |
| mobility | 0.27 | 0.21 | 0.79 |
| mitigation/control | 0.14 | 0.17 | 1.27 |
| other | 0.07 | 0.10 | 1.47 |

### Walk

| term | reference | ours (median) | ratio |
|---|---|---|---|
| tank speed median yd/s | 11.8 | 10.2 | 0.86 |
| gather length s (begin to stand) | 14.7 | 24.4 | 1.66 |
| first damage to stand s | - | 20.8 | - |
| tank health % at the stand | - | 77.7 | - |

### Casts per second by spell

| spell | category | reference /s | ours /s | ours per party |
|---|---|---|---|---|
| Roll | mobility | 0.20 | 0.17 | 4.22 |
| Keg Smash | tag/damage | 0.14 | 0.18 | 4.28 |
| Provoke | tag/damage | 0.14 | 0.10 | 2.56 |
| Purifying Brew | mitigation/control | 0.07 | 0.09 | 2.11 |
| Blackout Kick | tag/damage | 0.07 | 0.05 | 1.28 |
| Spinning Crane Kick | tag/damage | 0.07 | 0.05 | 1.28 |
| Voracious Heart of Ula'tek | other | 0.07 | 0.04 | 1.00 |
| Tiger's Lust | mobility | 0.07 | 0.04 | 1.00 |
| Breath of Fire | tag/damage | 0.07 | 0.01 | 0.33 |
| Invoke Niuzao, the Black Ox | mitigation/control | 0.07 | 0.00 | 0.00 |
| Liquid Luster | other | 0.00 | 0.06 | 1.44 |
| Ring of Peace | mitigation/control | 0.00 | 0.03 | 0.72 |
| Chi Burst | tag/damage | 0.00 | 0.03 | 0.67 |
| Spear Hand Strike | mitigation/control | 0.00 | 0.01 | 0.33 |
| Fortifying Brew | mitigation/control | 0.00 | 0.01 | 0.28 |
| Concentrated Silvermoon Health Potion | mitigation/control | 0.00 | 0.01 | 0.28 |
| Black Ox Brew | mitigation/control | 0.00 | 0.01 | 0.22 |
| Celestial Infusion | mitigation/control | 0.00 | 0.01 | 0.22 |
| Expel Harm | mitigation/control | 0.00 | 0.00 | 0.06 |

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
- source: ours after1 runs 6: Combat.timeline.enemy_cast_begin / enemy_cast of the party's instance, the members' Combat.rotation.interrupt_outcome; 18 parties, run
- source: completed = a cast with a begincast of the same unit within 15 s before; stopped = begun - interrupted - completed
- headline: interrupted share ref **0.58**; interrupted share ours **0.31**

### Per caster: reference counts, ours per party

| caster (entry) | ref begun | ref interrupted | ref completed | ref stopped | ref int share | ours begun | ours interrupted | ours completed | ours stopped | ours int share | ours kicks on no cast |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Earthwhisper Tender (241814) | 41 | 34 | 1 | 6 | 0.83 | 6.39 | 5.44 | 0.39 | 0.56 | 0.85 | 0.00 |
| Starvation Effigy (245567) | 8 | 0 | 3 | 5 | 0.00 | 7.56 | 0.00 | 5.83 | 1.72 | 0.00 | 0.00 |
| Spirit of Hunger (245855) | 9 | 0 | 9 | 0 | 0.00 | 3.44 | 0.00 | 3.44 | 0.00 | 0.00 | 0.00 |
| Keen-Eyed Striker (245752) | 1 | 0 | 1 | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - | 0.00 |


## Every ability's casts per minute per spec, reference against ours

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Friendlies (type cast, the same ability within 250 ms once), fight 0-270.003 s
- source: ours after1 runs 6: rotation, heal, cooldown, kick, item, lust, chain and walk casts (the same spell within 0.35 s once); 18 parties, run
- source: cpm = casts per minute of the window; never cast = the reference casts it and ours never does; abilities of the same name merge
- headline: abilities the reference casts and ours never does **31**

### Monk-Brewmaster: casts per minute (reference 4.5 min; ours 21.0 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 119582 | Purifying Brew | 9.11 | 11.1 | 1.21 |  |
| 121253 | Keg Smash | 10.4 | 7.29 | 0.70 |  |
| 205523 | Blackout Kick | 9.56 | 5.29 | 0.55 |  |
| 115181 | Breath of Fire | 9.33 | 3.86 | 0.41 |  |
| 100780 | Tiger Palm | 8.89 | 2.43 | 0.27 |  |
| 109132 | Roll | 3.11 | 3.62 | 1.16 |  |
| 1241059 | Celestial Infusion | 2.67 | 3.00 | 1.13 |  |
| 115546 | Provoke | 2.44 | 2.91 | 1.19 |  |
| 116705 | Spear Hand Strike | 2.22 | 1.38 | 0.62 |  |
| 322729 | Spinning Crane Kick | 0.22 | 3.24 | 14.6 |  |
| 123986 | Chi Burst | 1.33 | 1.19 | 0.89 |  |
| 115399 | Black Ox Brew | 0.89 | 1.29 | 1.45 |  |
| 116841 | Tiger's Lust | 0.67 | 0.86 | 1.29 |  |
| 377081 | Harpoon | 1.33 | 0.00 | 0.00 | never cast |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.86 | 1.93 |  |
| 1295132 | Liquid Luster | 0.00 | 1.24 | - | ours-only |
| 115203 | Fortifying Brew | 0.44 | 0.76 | 1.72 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.44 | 0.67 | 1.50 |  |
| 116844 | Ring of Peace | 0.44 | 0.62 | 1.39 |  |
| 119381 | Leg Sweep | 0.22 | 0.81 | 3.65 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.62 | 2.79 |  |
| 322101 | Expel Harm | 0.44 | 0.29 | 0.64 |  |
| 115078 | Paralysis | 0.44 | 0.05 | 0.11 |  |
| 322109 | Touch of Death | 0.44 | 0.00 | 0.00 | never cast |
| 1236616 | Light's Potential | 0.22 | 0.00 | 0.00 | never cast |

### Shaman-Restoration: casts per minute (reference 4.5 min; ours 21.0 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 61295 | Riptide | 5.56 | 7.10 | 1.28 |  |
| 77472 | Healing Wave | 7.33 | 3.00 | 0.41 |  |
| 1064 | Chain Heal | 6.67 | 3.34 | 0.50 |  |
| 5394 | Healing Stream Totem | 2.44 | 3.43 | 1.40 |  |
| 73685 | Unleash Life | 1.56 | 1.81 | 1.16 |  |
| 444995 | Surging Totem | 1.78 | 1.19 | 0.67 |  |
| 77130 | Purify Spirit | 0.89 | 1.91 | 2.14 |  |
| 108287 | Totemic Projection | 1.56 | 1.10 | 0.70 |  |
| 188443 | Chain Lightning | 1.33 | 1.14 | 0.86 |  |
| 8004 | Healing Surge | 0.00 | 2.38 | - | ours-only |
| 1267068 | Stormstream Totem | 0.67 | 1.43 | 2.14 |  |
| 378081 | Nature's Swiftness | 0.67 | 0.95 | 1.43 |  |
| 58875 | Spirit Walk | 0.67 | 0.86 | 1.29 |  |
| 2645 | Ghost Wolf | 0.67 | 0.81 | 1.22 |  |
| 470411 | Flame Shock | 0.44 | 1.00 | 2.25 |  |
| 108280 | Healing Tide Totem | 0.44 | 0.95 | 2.14 |  |
| 1291894 | Soulcoiler Ritual Vessel | 0.44 | 0.86 | 1.93 |  |
| 57994 | Wind Shear | 0.44 | 0.71 | 1.61 |  |
| 108271 | Astral Shift | 0.22 | 0.91 | 4.08 |  |
| 1239490 | Placing Offering | 1.11 | 0.00 | 0.00 | never cast |
| 1295132 | Liquid Luster | 0.22 | 0.86 | 3.86 |  |
| 98008 | Spirit Link Totem | 0.22 | 0.71 | 3.22 |  |
| 2825 | Bloodlust | 0.22 | 0.57 | 2.57 |  |
| 51505 | Lava Burst | 0.44 | 0.24 | 0.54 |  |
| 33697 | Blood Fury | 0.44 | 0.00 | 0.00 | never cast |
| 188196 | Lightning Bolt | 0.44 | 0.00 | 0.00 | never cast |
| 188389 | Flame Shock | 0.44 | 0.00 | 0.00 | never cast |
| 79206 | Spiritwalker's Grace | 0.44 | 0.00 | 0.00 | never cast |
| 377081 | Harpoon | 0.44 | 0.00 | 0.00 | never cast |
| 192077 | Wind Rush Totem | 0.22 | 0.00 | 0.00 | never cast |
| 1239001 | Gather Berries | 0.22 | 0.00 | 0.00 | never cast |
| 462854 | Skyfury | 0.00 | 0.10 | - | ours-only |
| 52127 | Water Shield | 0.00 | 0.05 | - | ours-only |

### Druid-Feral: casts per minute (reference 4.5 min; ours 21.0 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 106785 | Swipe | 14.0 | 2.76 | 0.20 |  |
| 22568 | Ferocious Bite | 8.00 | 3.29 | 0.41 |  |
| 1822 | Rake | 6.89 | 1.72 | 0.25 |  |
| 285381 | Primal Wrath | 5.11 | 2.34 | 0.46 |  |
| 441591 | Ravage | 4.89 | 1.57 | 0.32 |  |
| 106839 | Skull Bash | 2.00 | 1.10 | 0.55 |  |
| 5217 | Tiger's Fury | 1.33 | 1.00 | 0.75 |  |
| 93985 | Skull Bash | 2.00 | 0.00 | 0.00 | never cast |
| 2782 | Remove Corruption | 0.22 | 1.57 | 7.08 |  |
| 768 | Cat Form | 0.00 | 1.67 | - | ours-only |
| 252216 | Tiger Dash | 0.67 | 0.91 | 1.36 |  |
| 1243807 | Frantic Frenzy | 0.89 | 0.57 | 0.64 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.86 | 1.93 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.44 | 0.81 | 1.82 |  |
| 102547 | Prowl | 0.44 | 0.76 | 1.72 |  |
| 1236994 | Potion of Recklessness | 0.22 | 0.86 | 3.86 |  |
| 22812 | Barkskin | 0.44 | 0.62 | 1.39 |  |
| 5221 | Shred | 0.00 | 0.76 | - | ours-only |
| 61336 | Survival Instincts | 0.22 | 0.48 | 2.14 |  |
| 77764 | Stampeding Roar | 0.44 | 0.00 | 0.00 | never cast |
| 5215 | Prowl | 0.44 | 0.00 | 0.00 | never cast |
| 22842 | Frenzied Regeneration | 0.22 | 0.00 | 0.00 | never cast |
| 1239490 | Placing Offering | 0.22 | 0.00 | 0.00 | never cast |
| 2908 | Soothe | 0.22 | 0.00 | 0.00 | never cast |
| 99 | Incapacitating Roar | 0.22 | 0.00 | 0.00 | never cast |
| 58984 | Shadowmeld | 0.22 | 0.00 | 0.00 | never cast |
| 5487 | Bear Form | 0.22 | 0.00 | 0.00 | never cast |
| 1271538 | Burn Incense | 0.22 | 0.00 | 0.00 | never cast |
| 1126 | Mark of the Wild | 0.00 | 0.10 | - | ours-only |
| 1079 | Rip | 0.00 | 0.05 | - | ours-only |

### Rogue-Outlaw: casts per minute (reference 4.5 min; ours 21.0 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 193315 | Sinister Strike | 9.78 | 3.57 | 0.37 |  |
| 315341 | Between the Eyes | 9.56 | 3.77 | 0.39 |  |
| 185763 | Pistol Shot | 8.67 | 3.81 | 0.44 |  |
| 2098 | Dispatch | 8.00 | 4.00 | 0.50 |  |
| 13877 | Blade Flurry | 6.44 | 2.86 | 0.44 |  |
| 271877 | Blade Rush | 4.22 | 2.57 | 0.61 |  |
| 426586 | Blade Flurry | 6.44 | 0.00 | 0.00 | never cast |
| 2983 | Sprint | 3.33 | 0.86 | 0.26 |  |
| 1766 | Kick | 2.22 | 0.91 | 0.41 |  |
| 13750 | Adrenaline Rush | 1.33 | 1.53 | 1.14 |  |
| 51690 | Killing Spree | 1.33 | 1.38 | 1.04 |  |
| 441776 | Coup de Grace | 2.00 | 0.62 | 0.31 |  |
| 1214909 | Roll the Bones | 0.89 | 1.57 | 1.77 |  |
| 1966 | Feint | 0.67 | 1.57 | 2.36 |  |
| 1224098 | Tricks of the Trade | 0.67 | 0.91 | 1.36 |  |
| 195457 | Grappling Hook | 1.33 | 0.00 | 0.00 | never cast |
| 381989 | Keep It Rolling | 0.67 | 0.62 | 0.93 |  |
| 1295132 | Liquid Luster | 0.22 | 0.86 | 3.86 |  |
| 31224 | Cloak of Shadows | 0.22 | 0.81 | 3.65 |  |
| 1277933 | Preparation | 0.22 | 0.71 | 3.22 |  |
| 5277 | Evasion | 0.00 | 0.86 | - | ours-only |
| 1784 | Stealth | 0.67 | 0.00 | 0.00 | never cast |
| 5938 | Shiv | 0.44 | 0.00 | 0.00 | never cast |
| 6770 | Sap | 0.44 | 0.00 | 0.00 | never cast |
| 408 | Kidney Shot | 0.22 | 0.00 | 0.00 | never cast |
| 315496 | Slice and Dice | 0.22 | 0.00 | 0.00 | never cast |
| 2094 | Blind | 0.00 | 0.10 | - | ours-only |

### Warrior-Arms: casts per minute (reference 4.5 min; ours 21.0 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 845 | Cleave | 12.0 | 6.67 | 0.56 |  |
| 281000 | Execute | 12.2 | 4.43 | 0.36 |  |
| 7384 | Overpower | 8.00 | 3.43 | 0.43 |  |
| 12294 | Mortal Strike | 9.78 | 0.86 | 0.09 |  |
| 167105 | Colossus Smash | 1.33 | 2.05 | 1.54 |  |
| 6552 | Pummel | 2.44 | 0.71 | 0.29 |  |
| 446035 | Bladestorm | 1.56 | 1.24 | 0.80 |  |
| 260708 | Sweeping Strikes | 1.78 | 0.95 | 0.54 |  |
| 23920 | Spell Reflection | 1.56 | 0.62 | 0.40 |  |
| 107574 | Avatar | 0.67 | 1.24 | 1.86 |  |
| 126664 | Charge | 0.22 | 1.53 | 6.86 |  |
| 386208 | Defensive Stance | 0.67 | 0.86 | 1.29 |  |
| 386164 | Battle Stance | 0.67 | 0.86 | 1.29 |  |
| 52174 | Heroic Leap | 0.44 | 0.86 | 1.93 |  |
| 118038 | Die by the Sword | 0.44 | 0.76 | 1.72 |  |
| 1295132 | Liquid Luster | 0.22 | 0.86 | 3.86 |  |
| 1269383 | Heroic Strike | 0.44 | 0.29 | 0.64 |  |
| 97462 | Rallying Cry | 0.22 | 0.43 | 1.93 |  |
| 1464 | Slam | 0.44 | 0.00 | 0.00 | never cast |
| 202168 | Impending Victory | 0.22 | 0.14 | 0.64 |  |
| 107570 | Storm Bolt | 0.22 | 0.10 | 0.43 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.00 | 0.00 | never cast |
| 100 | Charge | 0.22 | 0.00 | 0.00 | never cast |
| 6673 | Battle Shout | 0.00 | 0.10 | - | ours-only |


