# mplus-compare: Rq8vjW6TXLaMwYPA#1 against final

Command: `mplus-compare all --ref 26582959 --ours /tmp/i1903cn/final.sqlite:4,5,6,7 --out stacks/active/i1903cn/tree/docs/evidence/i1903cn/mplus-compare/all-w1-4`

## Largest gaps

Ranked by the shortfall |1 - ours/reference| times the reference value's share of its table (a term where ours is ahead is not listed).

| # | section | what | reference | ours | ratio | weight | source |
|---|---|---|---|---|---|---|---|
| 1 | tank-gather | tank mitigation/control casts /s in the gather | 0.14 | 0.34 | 2.47 | 1.00 | tank-gather category table |
| 2 | tank-gather | tank walk speed | 11.8 | 6.96 | 0.59 | 1.00 | tank-gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 3 | gather | Druid-Feral stack damage /s | 2.55M | 623.2k | 0.24 | 0.36 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 4 | census | Druid-Feral Swipe cpm | 14.0 | 2.08 | 0.15 | 0.28 | census |
| 5 | census | Warrior-Arms Mortal Strike cpm | 9.78 | 1.28 | 0.13 | 0.17 | census |
| 6 | audit | Shaman-Restoration Acid Rain /cs | 61.7k | 51.7k | 0.84 | 0.81 | audit ability table |
| 7 | census | Warrior-Arms Execute cpm | 12.2 | 5.36 | 0.44 | 0.22 | census |
| 8 | audit | Druid-Feral damage per in-combat second | 1.23M | 862.8k | 0.70 | 0.36 | audit: fight 0-270.003 s |
| 9 | census | Druid-Feral Ferocious Bite cpm | 8.00 | 2.71 | 0.34 | 0.16 | census |
| 10 | census | Druid-Feral Rake cpm | 6.89 | 1.65 | 0.24 | 0.14 | census |
| 11 | gather | Rogue-Outlaw stack damage /s | 1.85M | 1.15M | 0.62 | 0.26 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 12 | census | Shaman-Restoration Chain Heal cpm | 6.67 | 2.95 | 0.44 | 0.17 | census |
| 13 | census | Rogue-Outlaw Blade Flurry cpm | 6.44 | 0.00 | 0.00 | 0.09 | census |
| 14 | census | Rogue-Outlaw Sinister Strike cpm | 9.78 | 3.67 | 0.38 | 0.14 | census |
| 15 | census | Monk-Brewmaster Tiger Palm cpm | 8.89 | 3.30 | 0.37 | 0.13 | census |
| 16 | census | Rogue-Outlaw Between the Eyes cpm | 9.56 | 4.06 | 0.42 | 0.14 | census |
| 17 | census | Warrior-Arms Overpower cpm | 8.00 | 3.69 | 0.46 | 0.14 | census |
| 18 | census | Shaman-Restoration Healing Wave cpm | 7.33 | 4.39 | 0.60 | 0.19 | census |
| 19 | survival | tank Stagger cleared /s | 913.3k | 556.9k | 0.61 | 0.18 | survival: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 20 | kicks | Earthwhisper Tender interrupted share | 0.83 | 0.77 | 0.93 | 1.00 | kicks table |
| 21 | census | Druid-Feral Primal Wrath cpm | 5.11 | 1.58 | 0.31 | 0.10 | census |
| 22 | census | Warrior-Arms Cleave cpm | 12.0 | 8.12 | 0.68 | 0.21 | census |
| 23 | census | Druid-Feral Ravage cpm | 4.89 | 1.52 | 0.31 | 0.10 | census |
| 24 | audit | Druid-Feral Rip /cs | 292.9k | 215.0k | 0.73 | 0.24 | audit ability table |
| 25 | census | Rogue-Outlaw Pistol Shot cpm | 8.67 | 4.47 | 0.52 | 0.12 | census |

## Damage per in-combat second per spec and ability

- source: reference Rq8vjW6TXLaMwYPA#1 DamageDone/Friendlies and Casts/Friendlies events, fight 0-270.003 s
- source: ours final runs 4,5,6,7: Combat.damage.done (target_entry > 0), Combat.rotation.cast_verified / cast_unverified (not-cast reasons out), Combat.heal.cast of unverified spells; 36 parties, window run
- source: in-combat seconds: a player's damage and cast times merged where <= 5 s apart, +1 s per interval (both sides)
- headline: party ratio **1.04**; Monk-Brewmaster ratio **1.03**; Shaman-Restoration ratio **0.91**; Druid-Feral ratio **0.70**; Rogue-Outlaw ratio **1.04**; Warrior-Arms ratio **1.49**

### Per spec, reference against ours pooled over the parties

Source: tgt/s = distinct hostile targets damaged per 1-s bin with damage; 7+ tgt = only the 1-s bins with 7 or more targets

| spec | ref dmg | ref cs | ref /cs | ours dmg/party | ours cs/party | ours /cs | ratio /cs | tgt/s ref | tgt/s ours | ref /s 7+ tgt | ours /s 7+ tgt | ratio 7+ tgt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | 101192257 | 248.2 | 407.8k | 24.38M | 57.8 | 421.8k | 1.03 | 9.71 | 10.6 | 510.7k | 600.8k | 1.18 |
| Shaman-Restoration | 17518156 | 229.5 | 76.3k | 3.76M | 54.0 | 69.6k | 0.91 | 5.60 | 4.90 | 234.2k | 265.1k | 1.13 |
| Druid-Feral | 254885533 | 207.6 | 1.23M | 28.42M | 32.9 | 862.8k | 0.70 | 10.0 | 8.66 | 1.51M | 1.64M | 1.09 |
| Rogue-Outlaw | 188189442 | 236.9 | 794.2k | 34.02M | 41.4 | 822.6k | 1.04 | 9.06 | 8.89 | 1.04M | 1.41M | 1.35 |
| Warrior-Arms | 204436905 | 219.9 | 929.7k | 57.36M | 41.4 | 1.38M | 1.49 | 9.78 | 10.7 | 1.15M | 1.91M | 1.66 |
| party (sum of /cs) | - | - | 3.44M | - | - | 3.56M | 1.04 | - | - | - | - | - |

### Per party: damage per in-combat second, sum of the matched specs

| party | window s | ends | sum /cs | of ref | Brewma | Restor | Feral | Outlaw | Arms |
|---|---|---|---|---|---|---|---|---|---|
| final run 4 ya | 77.9 | key start to first wipe | 5.89M | 1.71 | 466.7k | 73.6k | 2.16M | 914.0k | 2.28M |
| final run 6 wd | 101.0 | key start to first wipe | 5.36M | 1.56 | 476.2k | 89.4k | 1.95M | 911.3k | 1.93M |
| final run 4 yh | 75.3 | key start to first wipe | 5.35M | 1.56 | 463.1k | 48.1k | 1.99M | 1.03M | 1.82M |
| final run 6 wb | 68.7 | key start to first wipe | 5.19M | 1.51 | 439.0k | 116.0k | 2.13M | 834.0k | 1.67M |
| final run 4 yd | 73.5 | key start to first wipe | 5.01M | 1.46 | 548.8k | 16.8k | 1.78M | 779.4k | 1.88M |
| final run 7 vh | 82.9 | key start to first wipe | 4.97M | 1.45 | 477.4k | 108.4k | 1.13M | 898.1k | 2.36M |
| final run 6 wg | 80.5 | key start to first wipe | 4.86M | 1.41 | 441.9k | 28.1k | 1.55M | 1.03M | 1.81M |
| final run 4 yg | 68.8 | key start to first wipe | 4.46M | 1.30 | 456.8k | 29.5k | 1.04M | 1.14M | 1.80M |
| final run 5 zc | 73.3 | key start to first wipe | 3.91M | 1.14 | 491.2k | 82.7k | 720.7k | 935.4k | 1.68M |
| final run 5 zb | 71.0 | key start to first wipe | 3.90M | 1.14 | 422.9k | 28.8k | 651.2k | 1.14M | 1.65M |
| final run 7 va | 81.0 | key start to first wipe | 3.90M | 1.13 | 544.1k | 96.5k | 44.0k | 1.05M | 2.16M |
| final run 7 vd | 76.9 | key start to first wipe | 3.86M | 1.12 | 409.0k | 88.1k | 38.2k | 1.17M | 2.15M |
| final run 5 ze | 84.7 | key start to first wipe | 3.77M | 1.10 | 397.4k | 92.3k | 752.0k | 1.14M | 1.39M |
| final run 7 vb | 65.9 | key start to first wipe | 3.76M | 1.09 | 454.0k | 65.1k | 405.4k | 1.14M | 1.70M |
| final run 7 ve | 68.7 | key start to first wipe | 3.59M | 1.04 | 371.8k | 43.8k | 2.23M | 47.8k | 888.6k |
| final run 5 zg | 95.4 | key start to first wipe | 3.52M | 1.02 | 349.0k | 60.3k | 1.18M | 675.3k | 1.25M |
| final run 4 yc | 86.1 | key start to first wipe | 3.39M | 0.99 | 500.8k | 137.9k | 526.7k | 1.03M | 1.20M |
| final run 6 wj | 78.3 | key start to first wipe | 3.34M | 0.97 | 315.8k | 95.0k | 592.5k | 818.4k | 1.52M |
| final run 6 wc | 68.7 | key start to first wipe | 3.28M | 0.95 | 231.5k | 21.2k | 1.23M | 578.8k | 1.21M |
| final run 4 yb | 94.4 | key start to first wipe | 3.17M | 0.92 | 503.4k | 65.2k | 598.0k | 846.5k | 1.16M |
| final run 5 za | 76.8 | key start to first wipe | 3.16M | 0.92 | 483.2k | 84.5k | 66.3k | 617.2k | 1.91M |
| final run 4 yj | 79.2 | key start to first wipe | 3.15M | 0.92 | 464.2k | 37.5k | 0.00 | 829.6k | 1.82M |
| final run 6 wh | 142.2 | key start to first wipe | 2.91M | 0.85 | 361.2k | 82.5k | 818.1k | 749.8k | 896.6k |
| final run 7 vc | 71.0 | key start to first wipe | 2.83M | 0.82 | 501.0k | 70.0k | 83.9k | 992.8k | 1.18M |
| final run 5 zf | 63.1 | key start to first wipe | 2.69M | 0.78 | 435.7k | 37.0k | 84.2k | 900.2k | 1.23M |
| final run 5 zj | 63.5 | key start to first wipe | 2.46M | 0.72 | 294.7k | 46.8k | 180.9k | 899.8k | 1.04M |
| final run 4 yf | 89.8 | key start to first wipe | 2.35M | 0.68 | 467.0k | 85.6k | 974.6k | 35.1k | 785.0k |
| final run 6 we | 65.4 | key start to first wipe | 2.23M | 0.65 | 499.3k | 33.2k | 298.3k | 207.3k | 1.19M |
| final run 4 ye | 67.7 | key start to first wipe | 2.09M | 0.61 | 422.8k | 37.5k | 193.1k | 1.14M | 294.1k |
| final run 7 vg | 81.6 | key start to first wipe | 2.02M | 0.59 | 524.9k | 102.7k | 0.00 | 232.3k | 1.16M |
| final run 7 vf | 67.7 | key start to first wipe | 1.79M | 0.52 | 234.1k | 38.9k | 32.8k | 849.8k | 631.2k |
| final run 5 zh | 58.4 | key start to first wipe | 1.78M | 0.52 | 231.3k | 59.5k | 0.00 | 988.5k | 504.8k |
| final run 6 wa | 84.6 | key start to first wipe | 1.72M | 0.50 | 529.5k | 87.1k | 86.6k | 245.7k | 773.9k |
| final run 5 zd | 61.2 | key start to first wipe | 1.72M | 0.50 | 147.5k | 20.0k | 624.9k | 769.7k | 160.5k |
| final run 7 vj | 64.3 | key start to first wipe | 1.64M | 0.48 | 400.6k | 94.7k | 62.7k | 987.1k | 90.2k |
| final run 6 wf | 54.3 | key start to first wipe | 509.5k | 0.15 | 153.6k | 7554.5 | 72.6k | 162.0k | 113.8k |

### Monk-Brewmaster: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1271011 | Harmonic Surge | 0.00 | - | 15.5 | 38.4k | 47.5 | 63.1k | 0.00 | - | 12.3 | 64.9k | 51.9k | 0.82 | 11.2k |  |
| 452333 | Overwhelming Force | 0.00 | - | 13.1 | 18.8k | 0.00 | 53.3k | 0.00 | - | 9.98 | 17.2k | 42.1k | 0.79 | 11.2k |  |
| 196733 | Special Delivery | 0.00 | - | 7.27 | 13.1k | 43.9 | 29.6k | 0.00 | - | 15.4 | 14.5k | 64.9k | 2.19 | -35.3k |  |
| 121253 | Keg Smash | 11.4 | 8.98 | 8.13 | 19.5k | 39.8 | 33.2k | 10.3 | 8.81 | 7.09 | 19.8k | 29.9k | 0.90 | 3262.2 |  |
| 1301418 | Aflame | 0.00 | - | 7.14 | 3276.2 | 43.1 | 29.1k | 0.00 | - | 4.81 | 3325.2 | 20.3k | 0.70 | 8837.1 |  |
| 1265133 | Empty Barrel | 0.00 | - | 4.74 | 57.1k | 48.8 | 19.3k | 0.00 | - | 6.49 | 60.9k | 27.4k | 1.42 | -8051.9 |  |
| 100780 | Tiger Palm | 9.67 | 1.00 | 7.19 | 181.9k | 35.0 | 29.3k | 4.38 | 1.01 | 3.70 | 212.1k | 15.6k | 0.53 | 13.7k | low |
| 205523 | Blackout Kick | 10.4 | 2.84 | 5.52 | 45.8k | 40.2 | 22.5k | 7.93 | 2.90 | 5.00 | 55.0k | 21.1k | 0.94 | 1406.5 |  |
| 450763 | Aspect of Harmony | 0.00 | - | 3.43 | 3228.5 | 0.00 | 14.0k | 0.00 | - | 6.46 | 4604.3 | 27.3k | 1.95 | -13.3k |  |
| 1292919 | Coalescence | 0.00 | - | 5.39 | 2983.6 | 0.00 | 22.0k | 0.00 | - | 3.45 | 2701.6 | 14.6k | 0.66 | 7439.8 |  |
| 115181 | Breath of Fire | 10.2 | 9.29 | 4.50 | 11.7k | 44.4 | 18.3k | 9.34 | 9.31 | 3.65 | 10.6k | 15.4k | 0.84 | 2927.8 |  |
| 148135 | Chi Burst | 0.00 | 10.5 | 5.01 | 80.5k | 42.9 | 20.4k | 0.00 | 9.23 | 3.10 | 61.4k | 13.1k | 0.64 | 7357.3 |  |
| 387621 | Dragonfire Brew | 0.00 | - | 3.90 | 5330.1 | 45.0 | 15.9k | 0.00 | - | 2.80 | 5254.4 | 11.8k | 0.74 | 4075.6 |  |
| 107270 | Spinning Crane Kick | 0.00 | 19.0 | 0.04 | 2312.0 | 63.2 | 177.0 | 0.00 | 55.5 | 4.70 | 5629.2 | 19.8k | 112.0 | -19.6k |  |
| 227291 | [pet] Stomp | 0.00 | - | 2.39 | 18.2k | 45.1 | 9761.6 | 0.00 | - | 2.35 | 17.2k | 9920.3 | 1.02 | -158.6 |  |
| 1301619 | Fiery Shrapnel | 0.00 | - | 1.27 | 3194.1 | 45.4 | 5161.4 | 0.00 | - | 2.66 | 8031.0 | 11.2k | 2.18 | -6070.6 |  |
| 123725 | Breath of Fire | 0.00 | 22.0 | 1.52 | 1660.0 | 44.2 | 6194.3 | 0.00 | 24.1 | 1.32 | 1489.7 | 5583.8 | 0.90 | 610.6 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.64 | 7956.6 | 40.7 | 2597.1 | 0.00 | - | 1.91 | 10.4k | 8051.0 | 3.10 | -5454.0 |  |
| 0 | Melee | 0.00 | - | 1.11 | 14.8k | 42.1 | 4544.8 | 0.00 | - | 0.98 | 15.9k | 4142.3 | 0.91 | 402.5 |  |
| 322109 | Touch of Death | 0.48 | 1.00 | 1.71 | 865.0k | 0.00 | 6971.4 | 0.12 | 1.00 | 0.29 | 643.5k | 1237.0 | 0.18 | 5734.4 | low |
| 0 | [pet] Melee | 0.00 | - | 0.10 | 3450.1 | 43.3 | 417.1 | 0.00 | - | 0.67 | 15.6k | 2810.7 | 6.74 | -2393.6 |  |
| 1305374 | Devour Morsel | 0.00 | - | 0.22 | 15.6k | 42.9 | 880.6 | 0.00 | - | 0.43 | 17.3k | 1804.2 | 2.05 | -923.6 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.16 | 6293.5 | 0.00 | 659.4 | 0.00 | - | 0.34 | 9436.6 | 1437.7 | 2.18 | -778.3 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.07 | 392.9 | 0.00 | 280.3 | 0.00 | - | 0.09 | 398.1 | 394.3 | 1.41 | -114.1 |  |
| 116844 | Ring of Peace | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 123986 | Chi Burst | 1.45 | 0.00 | 0.00 | - | - | 0.00 | 1.38 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 1.45 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 119381 | Leg Sweep | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 1.56 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1241059 | Celestial Infusion | 2.90 | 0.00 | 0.00 | - | - | 0.00 | 4.56 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 119582 | Purifying Brew | 9.91 | 0.00 | 0.00 | - | - | 0.00 | 18.0 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322101 | Expel Harm | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.43 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 115399 | Black Ox Brew | 0.97 | 0.00 | 0.00 | - | - | 0.00 | 2.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1236616 | Light's Potential | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115078 | Paralysis | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.23 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 116841 | Tiger's Lust | 0.73 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115546 | Provoke | 2.66 | 0.00 | 0.00 | - | - | 0.00 | 1.87 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 116705 | Spear Hand Strike | 2.42 | 0.00 | 0.00 | - | - | 0.00 | 1.93 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322729 | Spinning Crane Kick | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 3.81 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 1.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 109132 | Roll | 3.38 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115203 | Fortifying Brew | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 1.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Shaman-Restoration: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 378597 | Acid Rain | 0.00 | - | 80.8 | 22.5k | 40.7 | 61.7k | 0.00 | - | 74.3 | 25.8k | 51.7k | 0.84 | 10.0k |  |
| 188443 | Chain Lightning | 1.57 | 3.00 | 9.28 | 90.3k | 66.7 | 7083.4 | 2.19 | 2.90 | 13.3 | 87.5k | 9278.9 | 1.31 | -2195.5 |  |
| 1310209 | Void Eruption | 0.00 | - | 6.22 | 5065.0 | 41.4 | 4744.8 | 0.00 | - | 9.06 | 6946.1 | 6304.5 | 1.33 | -1559.8 |  |
| 285452 | Lava Burst | 0.00 | 1.00 | 1.87 | 163.9k | 100.0 | 1428.6 | 0.00 | 0.90 | 0.86 | 128.8k | 596.6 | 0.42 | 832.0 | low |
| 188389 | Flame Shock | 0.52 | 8.50 | 0.55 | 5648.2 | 29.4 | 418.4 | 0.00 | 10.7 | 1.90 | 6882.3 | 1320.8 | 3.16 | -902.5 |  |
| 188196 | Lightning Bolt | 0.52 | 1.00 | 1.20 | 104.8k | 50.0 | 913.7 | 0.06 | 1.00 | 0.18 | 123.3k | 126.9 | 0.14 | 786.8 | low |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.03 | 5874.0 | 0.00 | 25.6 | 0.00 | - | 0.27 | 8746.4 | 184.5 | 7.21 | -158.9 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.01 | 367.0 | 0.00 | 9.59 | 0.00 | - | 0.08 | 399.4 | 52.8 | 5.51 | -43.2 |  |
| 0 | Melee | - | - | - | - | - | - | 0.00 | - | 0.01 | 478.6 | 6.16 | - | -6.16 | ours-only |
| 470411 | Flame Shock | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.08 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239001 | Gather Berries | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1064 | Chain Heal | 8.10 | 0.00 | 0.00 | - | - | 0.00 | 4.20 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 462854 | Skyfury | - | - | - | - | - | - | 0.31 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 98008 | Spirit Link Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 1.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108271 | Astral Shift | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 1.14 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108280 | Healing Tide Totem | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.08 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77472 | Healing Wave | 8.63 | 0.00 | 0.00 | - | - | 0.00 | 6.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 8004 | Healing Surge | - | - | - | - | - | - | 5.50 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1267068 | Stormstream Totem | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.98 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77130 | Purify Spirit | 1.05 | 0.00 | 0.00 | - | - | 0.00 | 3.46 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192077 | Wind Rush Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 73685 | Unleash Life | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 2.59 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 378081 | Nature's Swiftness | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.17 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1295132 | Liquid Luster | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 51505 | Lava Burst | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.31 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 33697 | Blood Fury | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61295 | Riptide | 6.54 | 0.00 | 0.00 | - | - | 0.00 | 10.3 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 57994 | Wind Shear | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.99 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5394 | Healing Stream Totem | 2.88 | 0.00 | 0.00 | - | - | 0.00 | 4.75 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 444995 | Surging Totem | 2.09 | 0.00 | 0.00 | - | - | 0.00 | 1.57 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2645 | Ghost Wolf | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2825 | Bloodlust | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1239490 | Placing Offering | 1.31 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 52127 | Water Shield | - | - | - | - | - | - | 0.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 108287 | Totemic Projection | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 1.14 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 79206 | Spiritwalker's Grace | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.96 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 58875 | Spirit Walk | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1291894 | Soulcoiler Ritual Vessel | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Druid-Feral: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1079 | Rip | 0.00 | - | 23.9 | 34.1k | 39.7 | 292.9k | 0.35 | 871.3 | 24.9 | 41.8k | 215.0k | 0.73 | 77.9k |  |
| 391710 | Rampant Ferocity | 0.00 | - | 15.1 | 60.4k | 45.5 | 184.8k | 0.00 | - | 14.8 | 64.6k | 127.4k | 0.69 | 57.4k |  |
| 1244079 | Frantic Frenzy | 0.00 | 153.8 | 9.66 | 40.1k | 37.7 | 118.6k | 0.00 | 126.4 | 10.5 | 42.6k | 90.8k | 0.77 | 27.8k |  |
| 441812 | Dreadful Wound | 0.00 | - | 9.58 | 30.0k | 45.5 | 117.6k | 0.00 | - | 6.96 | 35.5k | 60.1k | 0.51 | 57.5k | low |
| 1263908 | Unseen Swipe | 0.00 | - | 6.42 | 23.7k | 43.0 | 78.8k | 0.00 | - | 8.45 | 31.8k | 72.9k | 0.93 | 5808.8 |  |
| 391356 | Tear | 0.00 | - | 5.64 | 16.6k | 38.8 | 69.2k | 0.00 | - | 8.15 | 46.7k | 70.3k | 1.02 | -1130.1 |  |
| 441591 | Ravage | 6.36 | 11.0 | 6.28 | 65.8k | 37.9 | 77.0k | 3.54 | 12.2 | 6.41 | 76.8k | 55.3k | 0.72 | 21.7k |  |
| 106785 | Swipe | 18.2 | 9.38 | 6.66 | 28.7k | 76.1 | 81.7k | 4.86 | 8.55 | 2.95 | 36.8k | 25.5k | 0.31 | 56.3k | low |
| 285381 | Primal Wrath | 6.65 | 10.3 | 4.26 | 45.6k | 43.7 | 52.3k | 3.69 | 12.8 | 5.21 | 57.1k | 45.0k | 0.86 | 7353.3 |  |
| 155722 | Rake | 0.00 | 13.1 | 5.20 | 32.6k | 47.4 | 63.9k | 0.00 | 9.86 | 2.70 | 36.9k | 23.3k | 0.37 | 40.5k | low |
| 22568 | Ferocious Bite | 10.4 | 1.00 | 3.23 | 228.5k | 38.9 | 39.6k | 6.32 | 1.02 | 3.41 | 274.5k | 29.4k | 0.74 | 10.2k |  |
| 0 | Melee | 0.00 | - | 1.35 | 12.5k | 44.6 | 16.6k | 0.00 | - | 1.22 | 14.5k | 10.5k | 0.63 | 6064.1 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.96 | 9825.5 | 44.8 | 11.7k | 0.00 | - | 1.39 | 12.0k | 12.0k | 1.02 | -221.4 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.56 | 7064.1 | 37.8 | 6838.5 | 0.00 | - | 1.57 | 8760.7 | 13.6k | 1.99 | -6740.8 |  |
| 1822 | Rake | 8.96 | 2.00 | 0.85 | 34.8k | 51.6 | 10.4k | 3.85 | 1.00 | 0.33 | 44.8k | 2874.4 | 0.28 | 7516.0 | low |
| 1305374 | Devour Morsel | 0.00 | - | 0.12 | 20.4k | 53.3 | 1473.0 | 0.00 | - | 0.38 | 22.6k | 3314.7 | 2.25 | -1841.6 |  |
| 1271636 | Twin Claw | 0.00 | - | 0.14 | 40.4k | 44.4 | 1751.3 | 0.00 | - | 0.25 | 50.1k | 2114.6 | 1.21 | -363.3 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.07 | 6104.0 | 0.00 | 882.0 | 0.00 | - | 0.12 | 7205.7 | 1014.8 | 1.15 | -132.9 |  |
| 1271863 | Unseen Slash | 0.00 | - | 0.07 | 27.1k | 28.6 | 912.5 | 0.00 | - | 0.07 | 29.5k | 623.0 | 0.68 | 289.5 |  |
| 5221 | Shred | - | - | - | - | - | - | 1.97 | 1.00 | 0.17 | 43.3k | 1425.1 | - | -1425.1 | ours-only |
| 1287663 | Rune of Lingering | 0.00 | - | 0.03 | 381.0 | 0.00 | 372.5 | 0.00 | - | 0.04 | 398.1 | 315.9 | 0.85 | 56.6 |  |
| 1263890 | Unseen Slash | 0.00 | - | 0.02 | 13.9k | 66.7 | 201.2 | 0.00 | - | 0.02 | 14.2k | 132.0 | 0.66 | 69.2 |  |
| 768 | Cat Form | - | - | - | - | - | - | 5.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1271538 | Burn Incense | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 58984 | Shadowmeld | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 102547 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 252216 | Tiger Dash | 0.87 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61336 | Survival Instincts | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 1.47 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5487 | Bear Form | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 99 | Incapacitating Roar | 0.29 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5215 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 106839 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | 1.52 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22812 | Barkskin | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77764 | Stampeding Roar | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 102543 | Incarnation: Avatar of Ashamane | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2908 | Soothe | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 93985 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 22842 | Frenzied Regeneration | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1126 | Mark of the Wild | - | - | - | - | - | - | 0.46 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1243807 | Frantic Frenzy | 1.16 | 0.00 | 0.00 | - | - | 0.00 | 1.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239490 | Placing Offering | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5217 | Tiger's Fury | 1.73 | 0.00 | 0.00 | - | - | 0.00 | 1.77 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1236994 | Potion of Recklessness | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2782 | Remove Corruption | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 4.00 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Rogue-Outlaw: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 22482 | Blade Flurry | 0.00 | 117.0 | 56.1 | 15.6k | 0.00 | 445.4k | 0.00 | 289.4 | 61.0 | 19.8k | 501.5k | 1.13 | -56.1k |  |
| 271881 | Blade Rush | 0.00 | 10.5 | 8.78 | 83.0k | 48.2 | 69.7k | 0.00 | 10.7 | 5.88 | 70.2k | 48.3k | 0.69 | 21.4k |  |
| 429951 | Blade Flurry | 0.00 | 3.74 | 6.36 | 55.1k | 48.8 | 50.5k | 0.00 | 5.02 | 3.14 | 59.0k | 25.8k | 0.51 | 24.7k | low |
| 0 | Melee | 0.00 | - | 3.21 | 10.7k | 45.4 | 25.5k | 0.00 | - | 3.85 | 16.7k | 31.7k | 1.24 | -6198.0 |  |
| 86392 | Main Gauche | 0.00 | - | 3.25 | 35.0k | 44.6 | 25.8k | 0.00 | - | 3.69 | 39.0k | 30.4k | 1.18 | -4541.7 |  |
| 315585 | Instant Poison | 0.00 | - | 3.25 | 2442.4 | 47.3 | 25.8k | 0.00 | - | 2.34 | 2098.7 | 19.2k | 0.74 | 6607.8 |  |
| 315341 | Between the Eyes | 10.9 | 1.00 | 3.23 | 141.4k | 53.5 | 25.7k | 7.54 | 1.02 | 2.17 | 140.0k | 17.9k | 0.70 | 7788.7 |  |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.52 | 143.5k | 54.5 | 20.0k | 0.00 | - | 2.55 | 143.2k | 21.0k | 1.05 | -981.4 |  |
| 57842 | Killing Spree | 0.00 | 7.83 | 1.80 | 71.9k | 44.7 | 14.3k | 0.00 | 7.35 | 2.09 | 52.8k | 17.2k | 1.21 | -2954.8 |  |
| 2098 | Dispatch | 9.12 | 1.00 | 1.97 | 102.7k | 52.8 | 15.6k | 7.90 | 1.00 | 1.93 | 120.3k | 15.8k | 1.01 | -231.1 |  |
| 57841 | Killing Spree | 0.00 | 8.00 | 1.73 | 67.9k | 35.4 | 13.7k | 0.00 | 7.35 | 2.13 | 53.9k | 17.5k | 1.28 | -3801.3 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.61 | 5523.7 | 52.9 | 12.8k | 0.00 | - | 1.97 | 6370.6 | 16.2k | 1.26 | -3348.6 |  |
| 1310209 | Void Eruption | 0.00 | - | 1.05 | 9544.6 | 52.4 | 8378.7 | 0.00 | - | 2.09 | 12.1k | 17.2k | 2.05 | -8785.5 |  |
| 185763 | Pistol Shot | 14.2 | 1.00 | 0.95 | 31.8k | 69.6 | 7514.2 | 5.52 | 3.50 | 1.23 | 31.4k | 10.1k | 1.35 | -2620.6 |  |
| 441144 | Unseen Blade | 0.00 | - | 0.97 | 47.9k | 36.8 | 7688.4 | 0.00 | - | 0.84 | 48.3k | 6913.0 | 0.90 | 775.4 |  |
| 1265918 | Scoundrel Strike | 0.00 | - | 0.91 | 39.6k | 51.2 | 7192.5 | 0.00 | - | 0.81 | 44.3k | 6642.2 | 0.92 | 550.3 |  |
| 1305395 | Breath of Corruption | 0.00 | - | 0.38 | 34.1k | 47.6 | 3024.1 | 0.00 | - | 0.49 | 39.5k | 4001.9 | 1.32 | -977.7 |  |
| 1306635 | Venomfang | 0.00 | - | 0.32 | 2368.8 | 46.3 | 2569.3 | 0.00 | - | 0.49 | 3618.9 | 3996.2 | 1.56 | -1426.9 |  |
| 193315 | Sinister Strike | 11.1 | 1.00 | 0.49 | 20.8k | 40.9 | 3858.8 | 6.81 | 1.01 | 0.30 | 21.6k | 2486.1 | 0.64 | 1372.6 |  |
| 462240 | Dispatch (Coup de Grace) | 0.00 | - | 0.38 | 78.7k | 33.3 | 2988.4 | 0.00 | - | 0.27 | 105.3k | 2193.5 | 0.73 | 794.9 |  |
| 197834 | Sinister Strike | 0.00 | 0.43 | 0.19 | 18.7k | 31.6 | 1500.1 | 0.00 | 0.88 | 0.28 | 23.2k | 2309.4 | 1.54 | -809.2 |  |
| 462239 | Dispatch (Coup de Grace) | 0.00 | - | 0.22 | 46.4k | 44.4 | 1764.1 | 0.00 | - | 0.14 | 50.4k | 1151.7 | 0.65 | 612.3 |  |
| 462140 | Dispatch (Coup de Grace) | 0.00 | - | 0.20 | 42.2k | 33.3 | 1602.3 | 0.00 | - | 0.14 | 51.8k | 1182.9 | 0.74 | 419.4 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5969.0 | 0.00 | 831.3 | 0.00 | - | 0.18 | 8713.9 | 1463.3 | 1.76 | -631.9 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.05 | 373.5 | 0.00 | 357.8 | 0.00 | - | 0.05 | 397.6 | 392.3 | 1.10 | -34.5 |  |
| 5938 | Shiv | 0.51 | 1.00 | 0.01 | 8743.0 | 50.0 | 73.8 | - | - | - | - | - | 0.00 | 73.8 | MISSING |
| 51690 | Killing Spree | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 2.66 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5277 | Evasion | - | - | - | - | - | - | 1.41 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13877 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | 5.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1966 | Feint | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 3.18 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2094 | Blind | - | - | - | - | - | - | 0.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13750 | Adrenaline Rush | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 2.62 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1766 | Kick | 2.53 | 0.00 | 0.00 | - | - | 0.00 | 1.49 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1784 | Stealth | 0.76 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2983 | Sprint | 3.80 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1277933 | Preparation | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 1.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 408 | Kidney Shot | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.04 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 31224 | Cloak of Shadows | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 1.41 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 315496 | Slice and Dice | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 195457 | Grappling Hook | 1.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 381989 | Keep It Rolling | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6770 | Sap | 0.51 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 426586 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1214909 | Roll the Bones | 1.01 | 0.00 | 0.00 | - | - | 0.00 | 2.94 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 271877 | Blade Rush | 4.81 | 0.00 | 0.00 | - | - | 0.00 | 3.87 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 441776 | Coup de Grace | 2.28 | 0.00 | 0.00 | - | - | 0.00 | 1.37 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1224098 | Tricks of the Trade | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.53 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Warrior-Arms: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 50622 | Bladestorm | 0.00 | 123.1 | 14.2 | 33.6k | 44.0 | 131.8k | 0.00 | 161.0 | 29.3 | 66.0k | 406.1k | 3.08 | -274.3k |  |
| 446005 | Reap the Storm | 0.00 | - | 19.8 | 81.1k | 43.8 | 184.5k | 0.00 | - | 16.2 | 138.8k | 224.6k | 1.22 | -40.1k |  |
| 845 | Cleave | 14.7 | 10.2 | 13.0 | 48.4k | 45.8 | 121.0k | 15.0 | 11.0 | 18.5 | 93.1k | 256.2k | 2.12 | -135.2k |  |
| 315961 | Dreadnaught | 0.00 | - | 9.89 | 34.6k | 57.7 | 91.9k | 0.00 | - | 5.36 | 59.7k | 74.2k | 0.81 | 17.7k |  |
| 260798 | Execute | 0.00 | 1.87 | 6.98 | 138.6k | 61.2 | 64.9k | 0.00 | 1.45 | 3.30 | 190.5k | 45.7k | 0.70 | 19.2k |  |
| 12294 | Mortal Strike | 12.0 | 1.14 | 2.92 | 119.3k | 50.0 | 27.1k | 2.37 | 10.2 | 4.04 | 138.8k | 55.9k | 2.06 | -28.8k |  |
| 7384 | Overpower | 9.82 | 1.86 | 4.56 | 139.2k | 59.7 | 42.4k | 6.84 | 1.89 | 2.55 | 163.5k | 35.3k | 0.83 | 7126.6 |  |
| 388539 | Rend | 0.00 | - | 3.35 | 6856.6 | 47.5 | 31.1k | 0.00 | - | 3.33 | 8559.5 | 46.1k | 1.48 | -15.0k |  |
| 1300660 | Concussive Slam | 0.00 | - | 3.77 | 14.6k | 58.6 | 35.0k | 0.00 | - | 2.79 | 28.3k | 38.6k | 1.10 | -3542.2 |  |
| 445579 | Slayer's Strike | 0.00 | - | 3.91 | 101.1k | 45.6 | 36.3k | 0.00 | - | 2.61 | 145.7k | 36.1k | 1.00 | 170.9 |  |
| 167105 | Colossus Smash | 1.64 | 11.3 | 0.85 | 25.6k | 48.5 | 7902.8 | 4.42 | 14.2 | 3.96 | 52.5k | 54.8k | 6.94 | -46.9k |  |
| 1464 | Slam | 0.55 | 31.5 | 2.63 | 85.2k | 49.2 | 24.4k | 0.20 | 82.6 | 2.53 | 126.4k | 35.0k | 1.43 | -10.6k |  |
| 1269383 | Heroic Strike | 0.55 | 21.5 | 4.17 | 198.0k | 62.8 | 38.7k | 0.64 | 1.31 | 0.13 | 128.1k | 1802.9 | 0.05 | 36.9k | low |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.58 | 138.7k | 44.7 | 24.0k | 0.00 | - | 1.00 | 107.2k | 13.9k | 0.58 | 10.1k | low |
| 0 | Melee | 0.00 | - | 1.71 | 31.0k | 33.6 | 15.9k | 0.00 | - | 1.33 | 43.7k | 18.5k | 1.16 | -2553.7 |  |
| 262115 | Deep Wounds | 0.00 | - | 2.44 | 7575.3 | 43.9 | 22.7k | 0.00 | - | 0.76 | 8050.6 | 10.5k | 0.46 | 12.2k | low |
| 1310209 | Void Eruption | 0.00 | - | 0.94 | 7232.1 | 41.7 | 8748.4 | 0.00 | - | 0.71 | 9350.4 | 9803.0 | 1.12 | -1054.6 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.82 | 10.2k | 43.4 | 7669.5 | 0.00 | - | 0.72 | 12.7k | 9922.5 | 1.29 | -2253.0 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.03 | 4400.9 | 42.3 | 9546.5 | 0.00 | - | 0.47 | 4720.3 | 6448.6 | 0.68 | 3097.9 |  |
| 1306635 | Venomfang | 0.00 | - | 0.27 | 1900.7 | 40.0 | 2506.6 | 0.00 | - | 0.16 | 2348.4 | 2270.1 | 0.91 | 236.6 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5851.8 | 0.00 | 904.8 | 0.00 | - | 0.07 | 7482.7 | 1003.2 | 1.11 | -98.4 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.04 | 365.1 | 0.00 | 368.6 | 0.00 | - | 0.02 | 417.4 | 324.6 | 0.88 | 44.0 |  |
| 202168 | Impending Victory | 0.27 | 1.00 | 0.00 | 3995.0 | 0.00 | 18.2 | 1.37 | 1.85 | 0.03 | 10.2k | 430.5 | 23.7 | -412.4 |  |
| 52174 | Heroic Leap | 0.55 | 4.00 | 0.01 | 1387.0 | 12.5 | 50.5 | 0.00 | - | 0.03 | 3790.0 | 358.2 | 7.10 | -307.8 |  |
| 46968 | Shockwave | - | - | - | - | - | - | 0.12 | 16.7 | 0.01 | 3911.6 | 131.1 | - | -131.1 | ours-only |
| 126664 | Charge | 0.27 | 1.00 | 0.00 | 1045.0 | 0.00 | 4.75 | 0.00 | 7.17 | 0.00 | 2387.1 | 68.8 | 14.5 | -64.1 |  |
| 107570 | Storm Bolt | 0.27 | 1.00 | 0.00 | 4011.0 | 100.0 | 18.2 | 0.52 | 1.00 | 0.00 | 4200.2 | 36.6 | 2.01 | -18.4 |  |
| 97462 | Rallying Cry | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 1.05 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 100 | Charge | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 281000 | Execute | 15.0 | 0.00 | 0.00 | - | - | 0.00 | 9.93 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 107574 | Avatar | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 2.45 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 118038 | Die by the Sword | 0.55 | 0.00 | 0.00 | - | - | 0.00 | 1.29 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 260708 | Sweeping Strikes | 2.18 | 0.00 | 0.00 | - | - | 0.00 | 1.97 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386208 | Defensive Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.45 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 446035 | Bladestorm | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 2.29 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386164 | Battle Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.41 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6552 | Pummel | 3.00 | 0.00 | 0.00 | - | - | 0.00 | 1.89 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 23920 | Spell Reflection | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 0.97 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6673 | Battle Shout | - | - | - | - | - | - | 0.32 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295132 | Liquid Luster | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |


## Tank survival: damage taken, avoidance, absorbs, the deferred-damage pool, healing received

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster (actor 1): DamageTaken/Friendlies and Healing/Friendlies events, gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours final runs 4,5,6,7: the Monk-Brewmaster tank's Combat.damage.taken and Combat.damage.stagger_cleared, the members' Combat.heal.done on the tank; 35 parties, gather:1: stand -3 s to +29 s, cut at the tank's death; rates per alive second pooled over the parties
- source: units: after armor and damage-taken modifiers, before absorbs (Warcraft Logs amount + absorbed, ours `original`); pool = Stagger (absorb 115069, tick 124255); the reference's cleared amount = absorbed into the pool - ticks - the pool's change (pool = tick x 20), ours the stagger_cleared rows of a spell
- headline: effective loss ref /s **155.5k**; effective loss ours /s **278.2k**; cleared share ref **0.76**; cleared share ours **0.61**

### Monk-Brewmaster: per second of the window (reference 32 s; ours 1018 tank-alive s over 35 parties)

| term | reference | ours | ratio |
|---|---|---|---|
| effective health loss /s (health lost + pool growth - healing) | 155.5k | 278.2k | 1.79 |
| health removed /s (pool ticks included) | 420.9k | 356.4k | 0.85 |
| Stagger ticks /s | 161.1k | 93.2k | 0.58 |
| absorbed into Stagger /s | 1.21M | 915.9k | 0.76 |
| Stagger cleared /s | 913.3k | 556.9k | 0.61 |
| Stagger cleared share | 0.76 | 0.61 | 0.80 |
| incoming after mitigation /s | 1.56M | 1.30M | 0.83 |
| healing received /s (effective) | 397.7k | 344.0k | 0.87 |
| absorbs other than the pool /s | 143.5k | 64.2k | 0.45 |
| melee swings per s | 5.78 | 5.28 | 0.91 |
| share of swings avoided | 0.64 | 0.62 | 0.97 |

### Healing received by spell, per second

| spell | reference | ours |
|---|---|---|
| Gai Plin's Imperial Brew | 52.2k | 78.5k |
| Vital Flame | 71.2k | 53.4k |
| Celestial Fortune | 71.5k | 43.8k |
| Leech | 44.6k | 45.7k |
| Gift of the Ox | 37.2k | 38.9k |
| Refreshing Drink | 25.8k | 10.2k |
| Chain Heal | 16.2k | 10.1k |
| Concentrated Silvermoon Health Potion | 19.2k | 5712.6 |
| Riptide | 9478.9 | 7438.1 |
| Healing Stream Totem | 10.3k | 5705.9 |
| Stormstream Totem | 8575.0 | 7384.7 |
| Earth Shield | 8503.5 | 5132.4 |
| Healing Rain | 4787.9 | 5398.9 |
| Ancestral Awakening | 2225.7 | 5626.7 |
| Healing Wave | 0.00 | 6036.7 |

### Absorbs other than the pool, per second

| spell | reference | ours |
|---|---|---|
| Celestial Infusion | 80.1k | 44.6k |
| Elixir of Determination | 40.2k | 10.4k |
| Soulcoil Barrier | 16.8k | 3948.0 |
| Yu'lon's Grace | 4638.2 | 4668.0 |
| Condensation | 1692.4 | 495.9 |

### Incoming damage by source creature and ability, per second

| source | ability | reference | ours |
|---|---|---|
| Thornclaw Gatherer / Melee | 587.3k | 482.5k |
| Territorial Matriarch / Melee | 409.2k | 279.3k |
| Keen-Eyed Striker / Melee | 245.8k | 189.8k |
| Spirit of Hunger / Melee | 182.9k | 66.1k |
| Curious Yearling / Melee | 45.7k | 127.4k |
| Earthwhisper Tender / Melee | 54.8k | 65.2k |
| Spirit of Hunger / Feast of Misery | 37.1k | 54.8k |
| Thornclaw Gatherer / Rotten Supplies | 0.00 | 15.6k |
| Thornclaw Gatherer / Rotten Ground | 0.00 | 9478.6 |
| Keen-Eyed Striker / Razor Dive | 0.00 | 4735.8 |
| Earthwhisper Tender / Earth Bolt | 0.00 | 4044.3 |

Note: ours: 293 of 2035 landed swings came from behind the tank (`front` false)
Note: ours: the tank dies in 9 of 35 windows, 0.1-27.9 s after the stand

## Gather to stack: first damage from the stand, burst casts and their targets, compaction

- source: reference Rq8vjW6TXLaMwYPA#1: DamageDone/Friendlies and Casts/Friendlies events 10.3-61 s; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours final runs 4,5,6,7: Combat.damage.done and every cast row (rotation, heal, cooldown, kick, item, lust, the chain's draw / tag_cast / ring), each party's chain begin and stand rows (gather:1); 35 parties, each from the chain begin - 6 s to the party's next wipe or stand + 30 s
- source: creatures = distinct creatures the player damages in the 3 s after the cast; the new pack = creatures first hit from begin - 1 s that took no damage before the window
- headline: Brewmaster Keg Smash first after the stand / creatures **ref +0.1 s/13, ours +4.7 s/17.0**; Brewmaster Breath of Fire first after the stand / creatures **ref +3.8 s/16, ours +5.4 s/17.0**; Restoration Chain Heal first after the stand / creatures **ref +1.2 s/5, ours +6.9 s/9.00**; Feral Primal Wrath first after the stand / creatures **ref +5.4 s/17, ours +13.1 s/16**; Feral Frantic Frenzy first after the stand / creatures **ref +6.4 s/18, ours +12.4 s/16**; Feral Swipe first after the stand / creatures **ref +9.4 s/18, ours +10.8 s/15.0**; Feral Incarnation: Avatar of Ashamane first after the stand / creatures **ref +5.0 s/17, ours +8.6 s/16.0**; Feral Tiger's Fury first after the stand / creatures **ref +5.0 s/17, ours +8.7 s/16.0**; Outlaw Blade Flurry first after the stand / creatures **ref +5.9 s/17, ours +6.5 s/16**; Outlaw Killing Spree first after the stand / creatures **ref +2.3 s/12, ours +5.6 s/17**; Outlaw Blade Rush first after the stand / creatures **ref +6.7 s/17, ours +5.7 s/16**; Outlaw Adrenaline Rush first after the stand / creatures **ref +1.9 s/12, ours +0.1 s/13**; Arms Bladestorm first after the stand / creatures **ref +5.5 s/17, ours +8.0 s/16.0**; Arms Cleave first after the stand / creatures **ref +0.1 s/6, ours +1.4 s/16.0**; Arms Avatar first after the stand / creatures **ref +4.7 s/17, ours +5.9 s/15**; Arms Colossus Smash first after the stand / creatures **ref +4.7 s/17, ours +6.5 s/16.0**; Arms Sweeping Strikes first after the stand / creatures **ref +21.1 s/14, ours +1.1 s/11.5**

### First damage on the new pack (s from the stand) and damage per second in the gather and the stack

| spec | ref first | ref gather /s | ref stack /s | ours first (median) | ours earliest | ours gather /s (median) | ours stack /s (median) |
|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | -9.60 | 26.5k | 852.2k | -20.3 | -29.6 | 65.8k | 670.8k |
| Shaman-Restoration | 3.00 | 0.00 | 117.4k | -14.6 | -27.8 | 4330.7 | 105.8k |
| Druid-Feral | 1.40 | 0.00 | 2.55M | -0.10 | -19.0 | 0.00 | 623.2k |
| Rogue-Outlaw | -10.2 | 77.4k | 1.85M | -8.65 | -17.4 | 18.5k | 1.15M |
| Warrior-Arms | -4.00 | 4343.7 | 1.79M | -1.32 | -19.3 | 4244.4 | 1.83M |

### Burst and area casts around the stand: reference time/creatures, ours pooled

| spec | cast | ref (s from stand / creatures) | ref first after | ref creatures | ours before n | ours before creatures | ours after n | ours after creatures | ours first after (median per party) |
|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | Keg Smash | -10.1/3 -4.9/7 +0.1/13 +5.8/18 +10.6/18 +15.3/16 +19.3/15 +23.3/13 +28.1/14 | 0.10 | 13 | 139 | 6 | 156 | 17.0 | 4.71 |
| Monk-Brewmaster | Breath of Fire | -2.9/8 +3.8/16 +8.6/18 +13.3/18 +18.4/15 +21.4/14 +27.1/14 +29.1/14 | 3.80 | 16 | 114 | 5.00 | 148 | 17.0 | 5.42 |
| Monk-Brewmaster | Invoke Niuzao, the Black Ox | -0.9/8 | - | - | 0 | - | 70 | 14.0 | 0.40 |
| Shaman-Restoration | Chain Heal | +1.2/5 +2.4/7 +4.8/16 +14/17 +18.5/14 +20.2/14 +24.4/8 +28.8/0 | 1.20 | 5 | 16 | 1.00 | 92 | 9.00 | 6.93 |
| Druid-Feral | Primal Wrath | +5.4/17 +11.4/18 +21.4/14 | 5.40 | 17 | 0 | - | 57 | 16 | 13.1 |
| Druid-Feral | Frantic Frenzy | +6.4/18 | 6.40 | 18 | 0 | - | 19 | 16 | 12.4 |
| Druid-Feral | Swipe | +9.4/18 +16.4/16 +19.4/15 +22.4/14 +24.4/13 +27.4/14 +29.4/13 | 9.40 | 18 | 1 | 1 | 70 | 15.0 | 10.8 |
| Druid-Feral | Incarnation: Avatar of Ashamane | +5/17 | 5.00 | 17 | 0 | - | 54 | 16.0 | 8.56 |
| Druid-Feral | Tiger's Fury | +5/17 | 5.00 | 17 | 0 | - | 28 | 16.0 | 8.66 |
| Rogue-Outlaw | Blade Flurry | -2.7/10 +5.9/17 +9.9/14 +13.3/18 +19.3/14 +26/13 | 5.90 | 17 | 25 | 3 | 85 | 16 | 6.47 |
| Rogue-Outlaw | Killing Spree | +2.3/12 +16.5/15 | 2.30 | 12 | 2 | 6.00 | 127 | 17 | 5.57 |
| Rogue-Outlaw | Blade Rush | -0.7/11 +6.7/17 +14.1/18 +21.8/14 | 6.70 | 17 | 46 | 4.00 | 125 | 16 | 5.65 |
| Rogue-Outlaw | Adrenaline Rush | +1.9/12 +16.2/13 | 1.90 | 12 | 0 | - | 127 | 13 | 0.15 |
| Warrior-Arms | Bladestorm | +5.5/17 +15.8/16 | 5.50 | 17 | 0 | - | 96 | 16.0 | 7.96 |
| Warrior-Arms | Cleave | +0.1/6 +3.5/14 +8.9/18 +11.2/18 +13.5/18 +18.9/15 +21.8/14 +24.1/13 +26.4/13 +28.8/14 | 0.10 | 6 | 20 | 1.00 | 288 | 16.0 | 1.43 |
| Warrior-Arms | Avatar | +4.7/17 | 4.70 | 17 | 0 | - | 115 | 15 | 5.90 |
| Warrior-Arms | Colossus Smash | +4.7/17 | 4.70 | 17 | 0 | - | 86 | 16.0 | 6.47 |
| Warrior-Arms | Sweeping Strikes | -10.6/0 +21.1/14 | 21.1 | 14 | 8 | 4.00 | 28 | 11.5 | 1.12 |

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
| final run 4 yb | 17 | 6 | 37.9 |
| final run 4 yc | 17 | 7 | 26.8 |
| final run 4 yf | 15 | 6 | 44.1 |
| final run 4 yj | 17 | 9 | 23.9 |
| final run 5 za | 17 | 10 | 38.1 |
| final run 5 zc | 17 | 8 | 50.6 |
| final run 5 zh | 17 | 10 | 29.6 |
| final run 6 wd | 17 | 12 | 31.1 |
| final run 6 we | 17 | 11 | 20.1 |
| final run 6 wh | 12 | 8 | 30.6 |
| final run 7 va | 17 | 13 | 36.1 |
| final run 7 vd | 17 | 11 | 21.8 |
| final run 7 vh | 17 | 13 | 16.3 |


## Healer: per-second timeline, heal targets, proactive casts, the projection against actual damage

- source: reference Rq8vjW6TXLaMwYPA#1 healer Shaman-Restoration: DamageTaken/Friendlies, Healing/Friendlies, Casts/Friendlies 14.3-62 s (gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s)
- source: ours final runs 4,5,6,7: the healer's Combat.heal.cast (the projection the heal pick read), Combat.heal.done, Combat.rotation.cast_verified, the members' Combat.damage.taken; 35 parties, chain begin - 2 s to stand + 31 s
- source: projection check: the pick's numbers against the target's damage in the next 2.5 s (`original`, pool ticks out) and the health removed (pool ticks in), % of max health; taken = amount + absorbed, pool ticks out
- headline: tank picks at the stand **121**; predicted loss % **96.8**; actual original % **286.6**; actual removed % **81.7**; projected 0 **10**; proactive share ref **0.20**; proactive share ours **0.49**

### Per-second timeline from the stand (2-s means; ours median over the parties)

| s from stand | ref party taken /s | ref healer effective /s | ours party taken /s | ours healer effective /s |
|---|---|---|---|---|
| -6..-4 | 0.00 | 0.00 | 717.6k | 175.2k |
| -4..-2 | 248.3k | 6307.0 | 1.05M | 157.1k |
| -2..+0 | 1.02M | 155.9k | 858.8k | 218.0k |
| +0..+2 | 1.57M | 432.9k | 1.03M | 273.7k |
| +2..+4 | 1.27M | 151.2k | 1.25M | 282.9k |
| +4..+6 | 1.41M | 246.7k | 1.52M | 203.1k |
| +6..+8 | 1.03M | 80.7k | 1.54M | 267.4k |
| +8..+10 | 3.06M | 1.08M | 1.92M | 204.6k |
| +10..+12 | 1.82M | 801.2k | 1.83M | 337.3k |
| +12..+14 | 2.39M | 691.3k | 1.56M | 212.5k |
| +14..+16 | 2.70M | 159.1k | 1.65M | 179.3k |
| +16..+18 | 2.39M | 451.7k | 1.65M | 178.3k |
| +18..+20 | 2.48M | 224.9k | 1.91M | 218.6k |
| +20..+22 | 3.26M | 386.7k | 1.93M | 201.7k |
| +22..+24 | 1.66M | 131.0k | 2.18M | 193.1k |
| +24..+26 | 2.02M | 396.0k | 2.20M | 132.6k |
| +26..+28 | 3.79M | 386.8k | 2.39M | 234.6k |
| +28..+30 | 1.39M | 133.1k | 2.10M | 163.0k |

### Heal targets, stand 0-30 s: share of the healer's effective healing by target role

| role | reference | ours |
|---|---|---|
| tank | 0.16 | 0.24 |
| healer | 0.61 | 0.32 |
| dps | 0.23 | 0.44 |

### Casts on a target at 90% health or more (proactive), stand 0-30 s

| side | proactive | casts with a known target health | share |
|---|---|---|---|
| reference | 4 | 20 | 0.20 |
| ours | 247 | 508 | 0.49 |

### Ours: projection at the heal pick against the damage that arrived (medians, % of max health)

Source: Combat.heal.cast against Combat.damage.taken in the next 2.5 s

| target | phase | picks | now % | projected % | predicted loss % | rate loss % | actual original % | actual removed % | projected 0 | swing term |
|---|---|---|---|---|---|---|---|---|---|---|
| dps Druid-Feral | gather | 23 | 78.8 | 50.9 | 30.5 | 4.97 | 45.3 | 14.2 | 1 | 4 |
| dps Druid-Feral | stand | 53 | 66.1 | 37.7 | 53.0 | 37.6 | 53.3 | 46.4 | 10 | 1 |
| dps Rogue-Outlaw | gather | 6 | 88.2 | 61.1 | 22.7 | 9.76 | 0.00 | 0.00 | 1 | 0 |
| dps Rogue-Outlaw | stand | 51 | 84.3 | 57.2 | 43.1 | 25.8 | 36.4 | 32.7 | 5 | 0 |
| dps Warrior-Arms | gather | 41 | 94.2 | 46.9 | 45.4 | 0 | 0.00 | 0.00 | 5 | 14 |
| dps Warrior-Arms | stand | 66 | 81.0 | 49.8 | 69.0 | 37.6 | 46.1 | 41.4 | 14 | 5 |
| healer Shaman-Restoration | gather | 38 | 90.1 | 77.0 | 29.3 | 12.0 | 26.6 | 21.2 | 3 | 0 |
| healer Shaman-Restoration | stand | 36 | 90.0 | 78.2 | 26.2 | 18.9 | 30.4 | 28.1 | 5 | 2 |
| tank Monk-Brewmaster | gather | 4 | 65.5 | 14.2 | 78.8 | 44.8 | 151.5 | 86.4 | 1 | 4 |
| tank Monk-Brewmaster | stand | 121 | 92.4 | 57.5 | 96.8 | 64.6 | 286.6 | 81.7 | 10 | 114 |


## The tank's gather: casts per category, walk speed, first damage to the stand

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster: Casts/Friendlies 16.3-31 s; positions from every cached page with resources; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours final runs 4,5,6,7: the tank's rotation, cooldown, walk (move_ability ok), kick, item and chain (draw, tag_cast, ring) casts, the same spell within 0.35 s once; event x/y; chain begin to stand (no stand: to the wipe, the tank's death or begin + 60 s); 36 parties
- source: categories: the tool's spec table (present), DB2 spell effects for the rest; speed = distance per second between position samples, seconds under 40 yd/s
- headline: walk speed ref yd/s **11.8**; walk speed ours yd/s **6.96**; mitigation/control ref /s **0.14**; mitigation/control ours /s **0.34**

### Casts per second of the gather by category (reference 14.7 s; ours 877 party-s over 36 parties)

| category | reference /s | ours /s | ratio |
|---|---|---|---|
| tag/damage | 0.48 | 0.44 | 0.91 |
| mobility | 0.27 | 0.21 | 0.76 |
| mitigation/control | 0.14 | 0.34 | 2.47 |
| other | 0.07 | 0.10 | 1.53 |

### Walk

| term | reference | ours (median) | ratio |
|---|---|---|---|
| tank speed median yd/s | 11.8 | 6.96 | 0.59 |
| gather length s (begin to stand) | 14.7 | 24.9 | 1.69 |
| first damage to stand s | - | 20.3 | - |
| tank health % at the stand | - | 78.0 | - |

### Casts per second by spell

| spell | category | reference /s | ours /s | ours per party |
|---|---|---|---|---|
| Roll | mobility | 0.20 | 0.16 | 4.00 |
| Keg Smash | tag/damage | 0.14 | 0.17 | 4.03 |
| Provoke | tag/damage | 0.14 | 0.09 | 2.08 |
| Purifying Brew | mitigation/control | 0.07 | 0.15 | 3.69 |
| Breath of Fire | tag/damage | 0.07 | 0.13 | 3.28 |
| Tiger's Lust | mobility | 0.07 | 0.04 | 1.03 |
| Voracious Heart of Ula'tek | other | 0.07 | 0.04 | 1.00 |
| Blackout Kick | tag/damage | 0.07 | 0.02 | 0.50 |
| Spinning Crane Kick | tag/damage | 0.07 | 0.01 | 0.31 |
| Invoke Niuzao, the Black Ox | mitigation/control | 0.07 | 0.00 | 0.00 |
| Liquid Luster | other | 0.00 | 0.06 | 1.53 |
| Leg Sweep | mitigation/control | 0.00 | 0.04 | 1.03 |
| Ring of Peace | mitigation/control | 0.00 | 0.04 | 0.94 |
| Celestial Infusion | mitigation/control | 0.00 | 0.03 | 0.61 |
| Fortifying Brew | mitigation/control | 0.00 | 0.02 | 0.53 |
| Spear Hand Strike | mitigation/control | 0.00 | 0.02 | 0.53 |
| Black Ox Brew | mitigation/control | 0.00 | 0.02 | 0.50 |
| Chi Burst | tag/damage | 0.00 | 0.01 | 0.25 |
| Concentrated Silvermoon Health Potion | mitigation/control | 0.00 | 0.01 | 0.17 |
| Tiger Palm | tag/damage | 0.00 | 0.01 | 0.17 |
| Expel Harm | mitigation/control | 0.00 | 0.00 | 0.11 |
| Paralysis | mitigation/control | 0.00 | 0.00 | 0.08 |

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
- source: ours final runs 4,5,6,7: Combat.timeline.enemy_cast_begin / enemy_cast of the party's instance, the members' Combat.rotation.interrupt_outcome; 36 parties, run
- source: completed = a cast with a begincast of the same unit within 15 s before; stopped = begun - interrupted - completed
- headline: interrupted share ref **0.58**; interrupted share ours **0.26**

### Per caster: reference counts, ours per party

| caster (entry) | ref begun | ref interrupted | ref completed | ref stopped | ref int share | ours begun | ours interrupted | ours completed | ours stopped | ours int share | ours kicks on no cast |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Earthwhisper Tender (241814) | 41 | 34 | 1 | 6 | 0.83 | 7.72 | 5.94 | 0.89 | 0.89 | 0.77 | 0.00 |
| Starvation Effigy (245567) | 8 | 0 | 3 | 5 | 0.00 | 10.5 | 0.00 | 8.31 | 2.19 | 0.00 | 0.00 |
| Spirit of Hunger (245855) | 9 | 0 | 9 | 0 | 0.00 | 4.33 | 0.00 | 4.22 | 0.11 | 0.00 | 0.00 |
| Keen-Eyed Striker (245752) | 1 | 0 | 1 | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - | 0.00 |


## Every ability's casts per minute per spec, reference against ours

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Friendlies (type cast, the same ability within 250 ms once), fight 0-270.003 s
- source: ours final runs 4,5,6,7: rotation, heal, cooldown, kick, item, lust, chain and walk casts (the same spell within 0.35 s once); 36 parties, run
- source: cpm = casts per minute of the window; never cast = the reference casts it and ours never does; abilities of the same name merge
- headline: abilities the reference casts and ours never does **25**

### Monk-Brewmaster: casts per minute (reference 4.5 min; ours 46.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 119582 | Purifying Brew | 9.11 | 13.3 | 1.46 |  |
| 121253 | Keg Smash | 10.4 | 7.73 | 0.74 |  |
| 115181 | Breath of Fire | 9.33 | 7.03 | 0.75 |  |
| 205523 | Blackout Kick | 9.56 | 5.97 | 0.62 |  |
| 100780 | Tiger Palm | 8.89 | 3.30 | 0.37 |  |
| 109132 | Roll | 3.11 | 3.13 | 1.00 |  |
| 1241059 | Celestial Infusion | 2.67 | 3.43 | 1.29 |  |
| 115546 | Provoke | 2.44 | 2.54 | 1.04 |  |
| 116705 | Spear Hand Strike | 2.22 | 1.45 | 0.65 |  |
| 322729 | Spinning Crane Kick | 0.22 | 2.87 | 12.9 |  |
| 115399 | Black Ox Brew | 0.89 | 1.52 | 1.71 |  |
| 123986 | Chi Burst | 1.33 | 1.04 | 0.78 |  |
| 116841 | Tiger's Lust | 0.67 | 0.80 | 1.20 |  |
| 119381 | Leg Sweep | 0.22 | 1.19 | 5.37 |  |
| 377081 | Harpoon | 1.33 | 0.00 | 0.00 | never cast |
| 115203 | Fortifying Brew | 0.44 | 0.85 | 1.91 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.80 | 1.81 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.44 | 0.76 | 1.71 |  |
| 1295132 | Liquid Luster | 0.00 | 1.19 | - | ours-only |
| 116844 | Ring of Peace | 0.44 | 0.74 | 1.66 |  |
| 322101 | Expel Harm | 0.44 | 0.33 | 0.73 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.52 | 2.34 |  |
| 115078 | Paralysis | 0.44 | 0.17 | 0.39 |  |
| 322109 | Touch of Death | 0.44 | 0.09 | 0.20 |  |
| 1236616 | Light's Potential | 0.22 | 0.00 | 0.00 | never cast |

### Shaman-Restoration: casts per minute (reference 4.5 min; ours 46.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 61295 | Riptide | 5.56 | 7.25 | 1.31 |  |
| 77472 | Healing Wave | 7.33 | 4.39 | 0.60 |  |
| 1064 | Chain Heal | 6.67 | 2.95 | 0.44 |  |
| 5394 | Healing Stream Totem | 2.44 | 3.34 | 1.37 |  |
| 8004 | Healing Surge | 0.00 | 3.84 | - | ours-only |
| 73685 | Unleash Life | 1.56 | 1.82 | 1.17 |  |
| 77130 | Purify Spirit | 0.89 | 2.43 | 2.74 |  |
| 444995 | Surging Totem | 1.78 | 1.11 | 0.62 |  |
| 188443 | Chain Lightning | 1.33 | 1.54 | 1.16 |  |
| 108287 | Totemic Projection | 1.56 | 0.80 | 0.52 |  |
| 1267068 | Stormstream Totem | 0.67 | 1.39 | 2.08 |  |
| 378081 | Nature's Swiftness | 0.67 | 0.82 | 1.24 |  |
| 58875 | Spirit Walk | 0.67 | 0.80 | 1.20 |  |
| 108280 | Healing Tide Totem | 0.44 | 0.96 | 2.15 |  |
| 79206 | Spiritwalker's Grace | 0.44 | 0.85 | 1.91 |  |
| 1291894 | Soulcoiler Ritual Vessel | 0.44 | 0.78 | 1.76 |  |
| 470411 | Flame Shock | 0.44 | 0.76 | 1.71 |  |
| 108271 | Astral Shift | 0.22 | 0.93 | 4.20 |  |
| 57994 | Wind Shear | 0.44 | 0.69 | 1.56 |  |
| 1239490 | Placing Offering | 1.11 | 0.00 | 0.00 | never cast |
| 2645 | Ghost Wolf | 0.67 | 0.37 | 0.55 |  |
| 1295132 | Liquid Luster | 0.22 | 0.78 | 3.52 |  |
| 2825 | Bloodlust | 0.22 | 0.74 | 3.32 |  |
| 98008 | Spirit Link Totem | 0.22 | 0.72 | 3.22 |  |
| 51505 | Lava Burst | 0.44 | 0.22 | 0.49 |  |
| 188196 | Lightning Bolt | 0.44 | 0.04 | 0.10 |  |
| 33697 | Blood Fury | 0.44 | 0.00 | 0.00 | never cast |
| 188389 | Flame Shock | 0.44 | 0.00 | 0.00 | never cast |
| 377081 | Harpoon | 0.44 | 0.00 | 0.00 | never cast |
| 192077 | Wind Rush Totem | 0.22 | 0.00 | 0.00 | never cast |
| 1239001 | Gather Berries | 0.22 | 0.00 | 0.00 | never cast |
| 462854 | Skyfury | 0.00 | 0.22 | - | ours-only |
| 52127 | Water Shield | 0.00 | 0.09 | - | ours-only |

### Druid-Feral: casts per minute (reference 4.5 min; ours 46.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 106785 | Swipe | 14.0 | 2.08 | 0.15 |  |
| 22568 | Ferocious Bite | 8.00 | 2.71 | 0.34 |  |
| 1822 | Rake | 6.89 | 1.65 | 0.24 |  |
| 285381 | Primal Wrath | 5.11 | 1.58 | 0.31 |  |
| 441591 | Ravage | 4.89 | 1.52 | 0.31 |  |
| 106839 | Skull Bash | 2.00 | 0.85 | 0.42 |  |
| 768 | Cat Form | 0.00 | 2.17 | - | ours-only |
| 5217 | Tiger's Fury | 1.33 | 0.76 | 0.57 |  |
| 93985 | Skull Bash | 2.00 | 0.00 | 0.00 | never cast |
| 2782 | Remove Corruption | 0.22 | 1.72 | 7.72 |  |
| 252216 | Tiger Dash | 0.67 | 0.76 | 1.14 |  |
| 1243807 | Frantic Frenzy | 0.89 | 0.43 | 0.49 |  |
| 77764 | Stampeding Roar | 0.44 | 0.74 | 1.66 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.74 | 1.66 |  |
| 22812 | Barkskin | 0.44 | 0.63 | 1.42 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.44 | 0.61 | 1.37 |  |
| 102547 | Prowl | 0.44 | 0.61 | 1.37 |  |
| 1236994 | Potion of Recklessness | 0.22 | 0.76 | 3.42 |  |
| 61336 | Survival Instincts | 0.22 | 0.63 | 2.83 |  |
| 5221 | Shred | 0.00 | 0.85 | - | ours-only |
| 5215 | Prowl | 0.44 | 0.00 | 0.00 | never cast |
| 22842 | Frenzied Regeneration | 0.22 | 0.00 | 0.00 | never cast |
| 1239490 | Placing Offering | 0.22 | 0.00 | 0.00 | never cast |
| 2908 | Soothe | 0.22 | 0.00 | 0.00 | never cast |
| 99 | Incapacitating Roar | 0.22 | 0.00 | 0.00 | never cast |
| 58984 | Shadowmeld | 0.22 | 0.00 | 0.00 | never cast |
| 5487 | Bear Form | 0.22 | 0.00 | 0.00 | never cast |
| 1271538 | Burn Incense | 0.22 | 0.00 | 0.00 | never cast |
| 1126 | Mark of the Wild | 0.00 | 0.20 | - | ours-only |
| 1079 | Rip | 0.00 | 0.15 | - | ours-only |

### Rogue-Outlaw: casts per minute (reference 4.5 min; ours 46.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 315341 | Between the Eyes | 9.56 | 4.06 | 0.42 |  |
| 193315 | Sinister Strike | 9.78 | 3.67 | 0.38 |  |
| 185763 | Pistol Shot | 8.67 | 4.47 | 0.52 |  |
| 2098 | Dispatch | 8.00 | 4.26 | 0.53 |  |
| 13877 | Blade Flurry | 6.44 | 2.82 | 0.44 |  |
| 271877 | Blade Rush | 4.22 | 2.61 | 0.62 |  |
| 426586 | Blade Flurry | 6.44 | 0.00 | 0.00 | never cast |
| 2983 | Sprint | 3.33 | 0.82 | 0.25 |  |
| 1766 | Kick | 2.22 | 0.80 | 0.36 |  |
| 13750 | Adrenaline Rush | 1.33 | 1.45 | 1.09 |  |
| 51690 | Killing Spree | 1.33 | 1.45 | 1.09 |  |
| 441776 | Coup de Grace | 2.00 | 0.74 | 0.37 |  |
| 1214909 | Roll the Bones | 0.89 | 1.58 | 1.78 |  |
| 1966 | Feint | 0.67 | 1.72 | 2.57 |  |
| 1224098 | Tricks of the Trade | 0.67 | 0.82 | 1.24 |  |
| 195457 | Grappling Hook | 1.33 | 0.00 | 0.00 | never cast |
| 381989 | Keep It Rolling | 0.67 | 0.65 | 0.98 |  |
| 1295132 | Liquid Luster | 0.22 | 0.78 | 3.52 |  |
| 31224 | Cloak of Shadows | 0.22 | 0.76 | 3.42 |  |
| 1277933 | Preparation | 0.22 | 0.72 | 3.22 |  |
| 5277 | Evasion | 0.00 | 0.76 | - | ours-only |
| 1784 | Stealth | 0.67 | 0.00 | 0.00 | never cast |
| 5938 | Shiv | 0.44 | 0.00 | 0.00 | never cast |
| 6770 | Sap | 0.44 | 0.00 | 0.00 | never cast |
| 408 | Kidney Shot | 0.22 | 0.02 | 0.10 |  |
| 315496 | Slice and Dice | 0.22 | 0.00 | 0.00 | never cast |
| 2094 | Blind | 0.00 | 0.13 | - | ours-only |

### Warrior-Arms: casts per minute (reference 4.5 min; ours 46.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 845 | Cleave | 12.0 | 8.12 | 0.68 |  |
| 281000 | Execute | 12.2 | 5.36 | 0.44 |  |
| 7384 | Overpower | 8.00 | 3.69 | 0.46 |  |
| 12294 | Mortal Strike | 9.78 | 1.28 | 0.13 |  |
| 167105 | Colossus Smash | 1.33 | 2.39 | 1.79 |  |
| 6552 | Pummel | 2.44 | 1.02 | 0.42 |  |
| 260708 | Sweeping Strikes | 1.78 | 1.06 | 0.60 |  |
| 446035 | Bladestorm | 1.56 | 1.24 | 0.80 |  |
| 107574 | Avatar | 0.67 | 1.43 | 2.15 |  |
| 23920 | Spell Reflection | 1.56 | 0.52 | 0.33 |  |
| 386208 | Defensive Stance | 0.67 | 0.78 | 1.17 |  |
| 126664 | Charge | 0.22 | 1.22 | 5.47 |  |
| 386164 | Battle Stance | 0.67 | 0.76 | 1.14 |  |
| 52174 | Heroic Leap | 0.44 | 0.89 | 2.00 |  |
| 118038 | Die by the Sword | 0.44 | 0.76 | 1.71 |  |
| 1295132 | Liquid Luster | 0.22 | 0.78 | 3.52 |  |
| 202168 | Impending Victory | 0.22 | 0.74 | 3.32 |  |
| 1269383 | Heroic Strike | 0.44 | 0.35 | 0.78 |  |
| 97462 | Rallying Cry | 0.22 | 0.56 | 2.54 |  |
| 1464 | Slam | 0.44 | 0.11 | 0.24 |  |
| 107570 | Storm Bolt | 0.22 | 0.28 | 1.27 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.00 | 0.00 | never cast |
| 100 | Charge | 0.22 | 0.00 | 0.00 | never cast |
| 6673 | Battle Shout | 0.00 | 0.17 | - | ours-only |
| 46968 | Shockwave | 0.00 | 0.07 | - | ours-only |


