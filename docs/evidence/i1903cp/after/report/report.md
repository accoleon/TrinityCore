# mplus-compare: Rq8vjW6TXLaMwYPA#1 against after

Command: `mplus-compare all --ref 26582959 --ours /tmp/i1903cp/fin/after.sqlite:5 --out stacks/active/i1903cp/tree/docs/evidence/i1903cp/after/report`

## Largest gaps

Ranked by the shortfall |1 - ours/reference| times the reference value's share of its table (a term where ours is ahead is not listed).

| # | section | what | reference | ours | ratio | weight | source |
|---|---|---|---|---|---|---|---|
| 1 | tank-gather | tank mitigation/control casts /s in the gather | 0.14 | 0.22 | 1.64 | 1.00 | tank-gather category table |
| 2 | audit | Shaman-Restoration Acid Rain /cs | 61.7k | 46.7k | 0.76 | 0.81 | audit ability table |
| 3 | census | Druid-Feral Swipe cpm | 14.0 | 4.86 | 0.35 | 0.28 | census |
| 4 | tank-gather | tank walk speed | 11.8 | 9.86 | 0.83 | 1.00 | tank-gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 5 | census | Warrior-Arms Mortal Strike cpm | 9.78 | 0.57 | 0.06 | 0.17 | census |
| 6 | census | Warrior-Arms Execute cpm | 12.2 | 4.59 | 0.38 | 0.22 | census |
| 7 | gather | Druid-Feral stack damage /s | 2.55M | 1.82M | 0.71 | 0.36 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 8 | gather | Rogue-Outlaw stack damage /s | 1.85M | 1.15M | 0.62 | 0.26 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 9 | census | Monk-Brewmaster Tiger Palm cpm | 8.89 | 2.65 | 0.30 | 0.13 | census |
| 10 | census | Warrior-Arms Cleave cpm | 12.0 | 6.75 | 0.56 | 0.21 | census |
| 11 | census | Rogue-Outlaw Blade Flurry cpm | 6.44 | 0.00 | 0.00 | 0.09 | census |
| 12 | census | Rogue-Outlaw Between the Eyes cpm | 9.56 | 3.31 | 0.35 | 0.14 | census |
| 13 | census | Warrior-Arms Overpower cpm | 8.00 | 3.05 | 0.38 | 0.14 | census |
| 14 | census | Rogue-Outlaw Sinister Strike cpm | 9.78 | 3.97 | 0.41 | 0.14 | census |
| 15 | census | Shaman-Restoration Chain Heal cpm | 6.67 | 3.71 | 0.56 | 0.17 | census |
| 16 | census | Shaman-Restoration Healing Wave cpm | 7.33 | 4.41 | 0.60 | 0.19 | census |
| 17 | census | Druid-Feral Rake cpm | 6.89 | 3.13 | 0.45 | 0.14 | census |
| 18 | census | Monk-Brewmaster Breath of Fire cpm | 9.33 | 4.50 | 0.48 | 0.14 | census |
| 19 | survival | tank Stagger cleared /s | 913.3k | 587.9k | 0.64 | 0.18 | survival: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 20 | census | Druid-Feral Ferocious Bite cpm | 8.00 | 5.16 | 0.65 | 0.16 | census |
| 21 | census | Rogue-Outlaw Blade Flurry cpm | 6.44 | 2.52 | 0.39 | 0.09 | census |
| 22 | census | Rogue-Outlaw Pistol Shot cpm | 8.67 | 4.81 | 0.56 | 0.12 | census |
| 23 | gather | Warrior-Arms stack damage /s | 1.79M | 1.41M | 0.79 | 0.25 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 24 | census | Monk-Brewmaster Blackout Kick cpm | 9.56 | 6.09 | 0.64 | 0.14 | census |
| 25 | kicks | Earthwhisper Tender interrupted share | 0.83 | 0.79 | 0.95 | 1.00 | kicks table |

## Damage per in-combat second per spec and ability

- source: reference Rq8vjW6TXLaMwYPA#1 DamageDone/Friendlies and Casts/Friendlies events, fight 0-270.003 s
- source: ours after runs 5: Combat.damage.done (target_entry > 0), Combat.rotation.cast_verified / cast_unverified (not-cast reasons out), Combat.heal.cast of unverified spells; 18 parties, window run
- source: in-combat seconds: a player's damage and cast times merged where <= 5 s apart, +1 s per interval (both sides)
- headline: party ratio **1.09**; Monk-Brewmaster ratio **1.01**; Shaman-Restoration ratio **0.85**; Druid-Feral ratio **1.09**; Rogue-Outlaw ratio **1.02**; Warrior-Arms ratio **1.19**

### Per spec, reference against ours pooled over the parties

Source: tgt/s = distinct hostile targets damaged per 1-s bin with damage; 7+ tgt = only the 1-s bins with 7 or more targets

| spec | ref dmg | ref cs | ref /cs | ours dmg/party | ours cs/party | ours /cs | ratio /cs | tgt/s ref | tgt/s ours | ref /s 7+ tgt | ours /s 7+ tgt | ratio 7+ tgt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | 101192257 | 248.2 | 407.8k | 23.24M | 56.6 | 410.6k | 1.01 | 9.71 | 10.2 | 510.7k | 588.6k | 1.15 |
| Shaman-Restoration | 17518156 | 229.5 | 76.3k | 3.71M | 57.3 | 64.8k | 0.85 | 5.60 | 4.30 | 234.2k | 274.1k | 1.17 |
| Druid-Feral | 254885533 | 207.6 | 1.23M | 54.21M | 40.4 | 1.34M | 1.09 | 10.0 | 11.3 | 1.51M | 1.92M | 1.27 |
| Rogue-Outlaw | 188189442 | 236.9 | 794.2k | 32.15M | 39.6 | 811.7k | 1.02 | 9.06 | 9.17 | 1.04M | 1.29M | 1.24 |
| Warrior-Arms | 204436905 | 219.9 | 929.7k | 39.86M | 36.0 | 1.11M | 1.19 | 9.78 | 11.1 | 1.15M | 1.47M | 1.28 |
| party (sum of /cs) | - | - | 3.44M | - | - | 3.73M | 1.09 | - | - | - | - | - |

### Per party: damage per in-combat second, sum of the matched specs

| party | window s | ends | sum /cs | of ref | Brewma | Restor | Feral | Outlaw | Arms |
|---|---|---|---|---|---|---|---|---|---|
| after run 5 ve | 63.6 | key start to first wipe | 5.13M | 1.49 | 331.0k | 89.1k | 2.04M | 1.14M | 1.52M |
| after run 5 wf | 89.5 | key start to first wipe | 4.80M | 1.40 | 484.1k | 108.6k | 1.17M | 1.09M | 1.95M |
| after run 5 vd | 95.1 | key start to first wipe | 4.57M | 1.33 | 495.0k | 58.6k | 1.49M | 827.0k | 1.70M |
| after run 5 wc | 88.5 | key start to first wipe | 4.38M | 1.27 | 493.0k | 87.3k | 1.47M | 894.4k | 1.43M |
| after run 5 wi | 98.6 | key start to first wipe | 4.34M | 1.26 | 479.5k | 26.5k | 1.65M | 793.7k | 1.38M |
| after run 5 wd | 80.9 | key start to first wipe | 4.30M | 1.25 | 498.3k | 91.2k | 1.70M | 985.0k | 1.03M |
| after run 5 vh | 82.0 | key start to first wipe | 4.27M | 1.24 | 436.6k | 83.3k | 1.72M | 1.13M | 903.5k |
| after run 5 vg | 79.0 | key start to first wipe | 4.08M | 1.19 | 494.2k | 50.5k | 1.82M | 838.6k | 873.9k |
| after run 5 vb | 79.3 | key start to first wipe | 3.98M | 1.16 | 443.3k | 116.4k | 1.43M | 763.2k | 1.23M |
| after run 5 wh | 92.1 | key start to first wipe | 3.70M | 1.08 | 532.1k | 89.4k | 1.40M | 654.4k | 1.02M |
| after run 5 wb | 54.6 | key start to first wipe | 3.43M | 1.00 | 290.0k | 56.2k | 1.42M | 520.3k | 1.14M |
| after run 5 wg | 78.5 | key start to first wipe | 2.96M | 0.86 | 423.7k | 53.3k | 1.06M | 925.3k | 505.3k |
| after run 5 vc | 70.4 | key start to first wipe | 2.88M | 0.84 | 397.1k | 36.7k | 1.25M | 65.3k | 1.13M |
| after run 5 wa | 78.4 | key start to first wipe | 2.58M | 0.75 | 348.2k | 51.3k | 1.16M | 738.2k | 281.3k |
| after run 5 vf | 66.4 | key start to first wipe | 2.08M | 0.61 | 339.5k | 51.8k | 242.3k | 851.5k | 593.8k |
| after run 5 vi | 60.3 | key start to first wipe | 1.99M | 0.58 | 191.9k | 9600.8 | 746.1k | 168.6k | 878.6k |
| after run 5 va | 54.3 | key start to first wipe | 938.1k | 0.27 | 102.3k | 9916.6 | 139.5k | 103.5k | 582.8k |
| after run 5 we | 47.7 | key start to first wipe | 316.7k | 0.09 | 52.9k | 18.3k | 20.3k | 215.5k | 9576.2 |

### Monk-Brewmaster: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1271011 | Harmonic Surge | 0.00 | - | 15.5 | 38.4k | 47.5 | 63.1k | 0.00 | - | 13.2 | 68.2k | 54.2k | 0.86 | 8916.9 |  |
| 196733 | Special Delivery | 0.00 | - | 7.27 | 13.1k | 43.9 | 29.6k | 0.00 | - | 15.2 | 14.3k | 62.3k | 2.10 | -32.6k |  |
| 452333 | Overwhelming Force | 0.00 | - | 13.1 | 18.8k | 0.00 | 53.3k | 0.00 | - | 9.31 | 15.9k | 38.2k | 0.72 | 15.1k |  |
| 121253 | Keg Smash | 11.4 | 8.98 | 8.13 | 19.5k | 39.8 | 33.2k | 10.2 | 9.21 | 7.49 | 19.7k | 30.8k | 0.93 | 2393.2 |  |
| 1301418 | Aflame | 0.00 | - | 7.14 | 3276.2 | 43.1 | 29.1k | 0.00 | - | 4.27 | 3291.4 | 17.5k | 0.60 | 11.6k |  |
| 1265133 | Empty Barrel | 0.00 | - | 4.74 | 57.1k | 48.8 | 19.3k | 0.00 | - | 6.39 | 60.2k | 26.2k | 1.36 | -6910.2 |  |
| 205523 | Blackout Kick | 10.4 | 2.84 | 5.52 | 45.8k | 40.2 | 22.5k | 8.13 | 2.87 | 5.17 | 54.6k | 21.2k | 0.94 | 1284.9 |  |
| 450763 | Aspect of Harmony | 0.00 | - | 3.43 | 3228.5 | 0.00 | 14.0k | 0.00 | - | 6.78 | 4766.6 | 27.8k | 1.99 | -13.8k |  |
| 100780 | Tiger Palm | 9.67 | 1.00 | 7.19 | 181.9k | 35.0 | 29.3k | 3.53 | 1.00 | 3.03 | 210.9k | 12.4k | 0.42 | 16.9k | low |
| 1292919 | Coalescence | 0.00 | - | 5.39 | 2983.6 | 0.00 | 22.0k | 0.00 | - | 3.62 | 2706.8 | 14.9k | 0.68 | 7134.3 |  |
| 148135 | Chi Burst | 0.00 | 10.5 | 5.01 | 80.5k | 42.9 | 20.4k | 0.00 | 9.88 | 3.83 | 62.3k | 15.7k | 0.77 | 4707.4 |  |
| 115181 | Breath of Fire | 10.2 | 9.29 | 4.50 | 11.7k | 44.4 | 18.3k | 6.01 | 13.4 | 3.23 | 9915.8 | 13.3k | 0.72 | 5073.0 |  |
| 387621 | Dragonfire Brew | 0.00 | - | 3.90 | 5330.1 | 45.0 | 15.9k | 0.00 | - | 2.95 | 5390.2 | 12.1k | 0.76 | 3766.5 |  |
| 107270 | Spinning Crane Kick | 0.00 | 19.0 | 0.04 | 2312.0 | 63.2 | 177.0 | 0.00 | 48.1 | 5.16 | 5676.6 | 21.2k | 119.7 | -21.0k |  |
| 227291 | [pet] Stomp | 0.00 | - | 2.39 | 18.2k | 45.1 | 9761.6 | 0.00 | - | 2.34 | 17.6k | 9589.6 | 0.98 | 172.0 |  |
| 1301619 | Fiery Shrapnel | 0.00 | - | 1.27 | 3194.1 | 45.4 | 5161.4 | 0.00 | - | 2.33 | 8149.7 | 9568.0 | 1.85 | -4406.6 |  |
| 123725 | Breath of Fire | 0.00 | 22.0 | 1.52 | 1660.0 | 44.2 | 6194.3 | 0.00 | 33.3 | 1.21 | 1489.2 | 4967.5 | 0.80 | 1226.9 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.64 | 7956.6 | 40.7 | 2597.1 | 0.00 | - | 1.90 | 10.5k | 7788.7 | 3.00 | -5191.7 |  |
| 0 | Melee | 0.00 | - | 1.11 | 14.8k | 42.1 | 4544.8 | 0.00 | - | 1.03 | 15.1k | 4217.3 | 0.93 | 327.5 |  |
| 322109 | Touch of Death | 0.48 | 1.00 | 1.71 | 865.0k | 0.00 | 6971.4 | - | - | - | - | - | 0.00 | 6971.4 | MISSING |
| 0 | [pet] Melee | 0.00 | - | 0.10 | 3450.1 | 43.3 | 417.1 | 0.00 | - | 0.68 | 15.7k | 2792.8 | 6.70 | -2375.7 |  |
| 1305374 | Devour Morsel | 0.00 | - | 0.22 | 15.6k | 42.9 | 880.6 | 0.00 | - | 0.48 | 17.7k | 1966.4 | 2.23 | -1085.8 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.16 | 6293.5 | 0.00 | 659.4 | 0.00 | - | 0.35 | 9449.1 | 1437.7 | 2.18 | -778.3 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.07 | 392.9 | 0.00 | 280.3 | 0.00 | - | 0.10 | 398.9 | 423.3 | 1.51 | -143.1 |  |
| 116844 | Ring of Peace | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 123986 | Chi Burst | 1.45 | 0.00 | 0.00 | - | - | 0.00 | 1.53 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 1.45 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 119381 | Leg Sweep | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 1.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1241059 | Celestial Infusion | 2.90 | 0.00 | 0.00 | - | - | 0.00 | 4.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 119582 | Purifying Brew | 9.91 | 0.00 | 0.00 | - | - | 0.00 | 16.8 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322101 | Expel Harm | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.18 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 115399 | Black Ox Brew | 0.97 | 0.00 | 0.00 | - | - | 0.00 | 1.94 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1236616 | Light's Potential | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115078 | Paralysis | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 116841 | Tiger's Lust | 0.73 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115546 | Provoke | 2.66 | 0.00 | 0.00 | - | - | 0.00 | 2.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 116705 | Spear Hand Strike | 2.42 | 0.00 | 0.00 | - | - | 0.00 | 1.77 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322729 | Spinning Crane Kick | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 4.65 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 1.00 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 109132 | Roll | 3.38 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115203 | Fortifying Brew | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 1.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Shaman-Restoration: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 378597 | Acid Rain | 0.00 | - | 80.8 | 22.5k | 40.7 | 61.7k | 0.00 | - | 72.1 | 26.6k | 46.7k | 0.76 | 15.0k |  |
| 188443 | Chain Lightning | 1.57 | 3.00 | 9.28 | 90.3k | 66.7 | 7083.4 | 2.10 | 2.86 | 13.6 | 87.9k | 8779.4 | 1.24 | -1696.0 |  |
| 1310209 | Void Eruption | 0.00 | - | 6.22 | 5065.0 | 41.4 | 4744.8 | 0.00 | - | 10.1 | 7110.8 | 6519.8 | 1.37 | -1775.1 |  |
| 285452 | Lava Burst | 0.00 | 1.00 | 1.87 | 163.9k | 100.0 | 1428.6 | 0.00 | 1.00 | 1.26 | 120.1k | 815.6 | 0.57 | 613.1 | low |
| 188389 | Flame Shock | 0.52 | 8.50 | 0.55 | 5648.2 | 29.4 | 418.4 | 0.00 | 11.0 | 2.47 | 6786.2 | 1600.0 | 3.82 | -1181.6 |  |
| 188196 | Lightning Bolt | 0.52 | 1.00 | 1.20 | 104.8k | 50.0 | 913.7 | - | - | - | - | - | 0.00 | 913.7 | MISSING |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.03 | 5874.0 | 0.00 | 25.6 | 0.00 | - | 0.41 | 8570.1 | 266.1 | 10.4 | -240.5 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.01 | 367.0 | 0.00 | 9.59 | 0.00 | - | 0.13 | 401.0 | 83.3 | 8.68 | -73.7 |  |
| 0 | Melee | - | - | - | - | - | - | 0.00 | - | 0.02 | 540.5 | 9.96 | - | -9.96 | ours-only |
| 470411 | Flame Shock | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.28 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239001 | Gather Berries | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1064 | Chain Heal | 8.10 | 0.00 | 0.00 | - | - | 0.00 | 4.89 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 462854 | Skyfury | - | - | - | - | - | - | 0.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 98008 | Spirit Link Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.99 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108271 | Astral Shift | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 1.05 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108280 | Healing Tide Totem | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.99 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77472 | Healing Wave | 8.63 | 0.00 | 0.00 | - | - | 0.00 | 5.82 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 8004 | Healing Surge | - | - | - | - | - | - | 5.30 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1267068 | Stormstream Totem | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.51 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77130 | Purify Spirit | 1.05 | 0.00 | 0.00 | - | - | 0.00 | 2.91 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192077 | Wind Rush Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 73685 | Unleash Life | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 2.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 378081 | Nature's Swiftness | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.11 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1295132 | Liquid Luster | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 51505 | Lava Burst | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.41 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 33697 | Blood Fury | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61295 | Riptide | 6.54 | 0.00 | 0.00 | - | - | 0.00 | 9.95 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 57994 | Wind Shear | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.70 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5394 | Healing Stream Totem | 2.88 | 0.00 | 0.00 | - | - | 0.00 | 4.31 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 444995 | Surging Totem | 2.09 | 0.00 | 0.00 | - | - | 0.00 | 1.46 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2645 | Ghost Wolf | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2825 | Bloodlust | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1239490 | Placing Offering | 1.31 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 108287 | Totemic Projection | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 1.16 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 52127 | Water Shield | - | - | - | - | - | - | 0.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 79206 | Spiritwalker's Grace | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.82 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 58875 | Spirit Walk | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1291894 | Soulcoiler Ritual Vessel | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Druid-Feral: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1079 | Rip | 0.00 | - | 23.9 | 34.1k | 39.7 | 292.9k | 0.25 | 1778.3 | 22.6 | 41.3k | 303.0k | 1.03 | -10.1k |  |
| 391710 | Rampant Ferocity | 0.00 | - | 15.1 | 60.4k | 45.5 | 184.8k | 0.00 | - | 13.3 | 54.8k | 177.9k | 0.96 | 6915.5 |  |
| 1244079 | Frantic Frenzy | 0.00 | 153.8 | 9.66 | 40.1k | 37.7 | 118.6k | 0.00 | 154.2 | 13.7 | 54.2k | 183.9k | 1.55 | -65.3k |  |
| 441812 | Dreadful Wound | 0.00 | - | 9.58 | 30.0k | 45.5 | 117.6k | 0.00 | - | 8.00 | 34.8k | 107.3k | 0.91 | 10.4k |  |
| 441591 | Ravage | 6.36 | 11.0 | 6.28 | 65.8k | 37.9 | 77.0k | 4.86 | 14.3 | 7.08 | 81.7k | 94.9k | 1.23 | -17.9k |  |
| 285381 | Primal Wrath | 6.65 | 10.3 | 4.26 | 45.6k | 43.7 | 52.3k | 8.41 | 14.1 | 8.81 | 59.6k | 118.2k | 2.26 | -65.9k |  |
| 1263908 | Unseen Swipe | 0.00 | - | 6.42 | 23.7k | 43.0 | 78.8k | 0.00 | - | 6.65 | 26.3k | 89.2k | 1.13 | -10.4k |  |
| 391356 | Tear | 0.00 | - | 5.64 | 16.6k | 38.8 | 69.2k | 0.00 | - | 5.73 | 21.5k | 76.9k | 1.11 | -7642.2 |  |
| 106785 | Swipe | 18.2 | 9.38 | 6.66 | 28.7k | 76.1 | 81.7k | 9.07 | 9.05 | 3.49 | 34.3k | 46.8k | 0.57 | 34.9k | low |
| 155722 | Rake | 0.00 | 13.1 | 5.20 | 32.6k | 47.4 | 63.9k | 0.00 | 11.1 | 3.07 | 38.1k | 41.1k | 0.64 | 22.8k |  |
| 22568 | Ferocious Bite | 10.4 | 1.00 | 3.23 | 228.5k | 38.9 | 39.6k | 9.65 | 1.01 | 3.16 | 261.1k | 42.3k | 1.07 | -2714.0 |  |
| 0 | Melee | 0.00 | - | 1.35 | 12.5k | 44.6 | 16.6k | 0.00 | - | 1.27 | 15.0k | 17.1k | 1.03 | -505.8 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.96 | 9825.5 | 44.8 | 11.7k | 0.00 | - | 0.88 | 12.1k | 11.7k | 1.00 | 0.40 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.56 | 7064.1 | 37.8 | 6838.5 | 0.00 | - | 1.10 | 9050.0 | 14.8k | 2.16 | -7960.0 |  |
| 1822 | Rake | 8.96 | 2.00 | 0.85 | 34.8k | 51.6 | 10.4k | 5.85 | 1.03 | 0.36 | 47.5k | 4766.8 | 0.46 | 5623.6 | low |
| 1305374 | Devour Morsel | 0.00 | - | 0.12 | 20.4k | 53.3 | 1473.0 | 0.00 | - | 0.36 | 22.2k | 4826.1 | 3.28 | -3353.0 |  |
| 1271636 | Twin Claw | 0.00 | - | 0.14 | 40.4k | 44.4 | 1751.3 | 0.00 | - | 0.19 | 48.2k | 2515.6 | 1.44 | -764.3 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.07 | 6104.0 | 0.00 | 882.0 | 0.00 | - | 0.08 | 7171.9 | 1074.2 | 1.22 | -192.2 |  |
| 1271863 | Unseen Slash | 0.00 | - | 0.07 | 27.1k | 28.6 | 912.5 | 0.00 | - | 0.07 | 38.1k | 993.7 | 1.09 | -81.2 |  |
| 5221 | Shred | - | - | - | - | - | - | 1.24 | 1.00 | 0.07 | 47.4k | 977.0 | - | -977.0 | ours-only |
| 1287663 | Rune of Lingering | 0.00 | - | 0.03 | 381.0 | 0.00 | 372.5 | 0.00 | - | 0.03 | 396.9 | 352.9 | 0.95 | 19.6 |  |
| 1263890 | Unseen Slash | 0.00 | - | 0.02 | 13.9k | 66.7 | 201.2 | 0.00 | - | 0.01 | 17.1k | 187.7 | 0.93 | 13.6 |  |
| 768 | Cat Form | - | - | - | - | - | - | 2.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1271538 | Burn Incense | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 58984 | Shadowmeld | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 102547 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.48 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 252216 | Tiger Dash | 0.87 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61336 | Survival Instincts | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 1.32 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5487 | Bear Form | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 99 | Incapacitating Roar | 0.29 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5215 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 106839 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | 2.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22812 | Barkskin | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77764 | Stampeding Roar | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 102543 | Incarnation: Avatar of Ashamane | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.48 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2908 | Soothe | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 93985 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 22842 | Frenzied Regeneration | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1126 | Mark of the Wild | - | - | - | - | - | - | 0.25 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1243807 | Frantic Frenzy | 1.16 | 0.00 | 0.00 | - | - | 0.00 | 1.32 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239490 | Placing Offering | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5217 | Tiger's Fury | 1.73 | 0.00 | 0.00 | - | - | 0.00 | 2.31 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1236994 | Potion of Recklessness | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2782 | Remove Corruption | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 4.20 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Rogue-Outlaw: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 22482 | Blade Flurry | 0.00 | 117.0 | 56.1 | 15.6k | 0.00 | 445.4k | 0.00 | 317.4 | 59.9 | 19.2k | 486.6k | 1.09 | -41.1k |  |
| 271881 | Blade Rush | 0.00 | 10.5 | 8.78 | 83.0k | 48.2 | 69.7k | 0.00 | 9.85 | 5.61 | 71.7k | 45.5k | 0.65 | 24.2k |  |
| 429951 | Blade Flurry | 0.00 | 3.74 | 6.36 | 55.1k | 48.8 | 50.5k | 0.00 | 5.60 | 3.22 | 58.4k | 26.1k | 0.52 | 24.4k | low |
| 0 | Melee | 0.00 | - | 3.21 | 10.7k | 45.4 | 25.5k | 0.00 | - | 3.88 | 17.0k | 31.5k | 1.24 | -6006.4 |  |
| 86392 | Main Gauche | 0.00 | - | 3.25 | 35.0k | 44.6 | 25.8k | 0.00 | - | 3.52 | 37.6k | 28.6k | 1.11 | -2726.6 |  |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.52 | 143.5k | 54.5 | 20.0k | 0.00 | - | 3.98 | 173.2k | 32.3k | 1.62 | -12.3k |  |
| 315585 | Instant Poison | 0.00 | - | 3.25 | 2442.4 | 47.3 | 25.8k | 0.00 | - | 2.28 | 2041.8 | 18.5k | 0.72 | 7314.7 |  |
| 315341 | Between the Eyes | 10.9 | 1.00 | 3.23 | 141.4k | 53.5 | 25.7k | 6.31 | 1.03 | 1.87 | 140.6k | 15.2k | 0.59 | 10.5k | low |
| 2098 | Dispatch | 9.12 | 1.00 | 1.97 | 102.7k | 52.8 | 15.6k | 8.50 | 1.01 | 2.07 | 117.4k | 16.8k | 1.08 | -1185.5 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.61 | 5523.7 | 52.9 | 12.8k | 0.00 | - | 2.10 | 6299.7 | 17.0k | 1.33 | -4194.1 |  |
| 57841 | Killing Spree | 0.00 | 8.00 | 1.73 | 67.9k | 35.4 | 13.7k | 0.00 | 6.93 | 1.94 | 55.9k | 15.8k | 1.15 | -2007.6 |  |
| 57842 | Killing Spree | 0.00 | 7.83 | 1.80 | 71.9k | 44.7 | 14.3k | 0.00 | 6.90 | 1.87 | 54.2k | 15.2k | 1.07 | -939.7 |  |
| 1310209 | Void Eruption | 0.00 | - | 1.05 | 9544.6 | 52.4 | 8378.7 | 0.00 | - | 2.07 | 12.0k | 16.8k | 2.00 | -8417.6 |  |
| 185763 | Pistol Shot | 14.2 | 1.00 | 0.95 | 31.8k | 69.6 | 7514.2 | 5.64 | 3.63 | 1.26 | 29.9k | 10.2k | 1.36 | -2690.6 |  |
| 441144 | Unseen Blade | 0.00 | - | 0.97 | 47.9k | 36.8 | 7688.4 | 0.00 | - | 0.89 | 53.8k | 7238.7 | 0.94 | 449.7 |  |
| 1265918 | Scoundrel Strike | 0.00 | - | 0.91 | 39.6k | 51.2 | 7192.5 | 0.00 | - | 0.86 | 42.3k | 6949.0 | 0.97 | 243.5 |  |
| 1305395 | Breath of Corruption | 0.00 | - | 0.38 | 34.1k | 47.6 | 3024.1 | 0.00 | - | 0.67 | 44.6k | 5444.6 | 1.80 | -2420.4 |  |
| 1306635 | Venomfang | 0.00 | - | 0.32 | 2368.8 | 46.3 | 2569.3 | 0.00 | - | 0.55 | 3493.0 | 4482.3 | 1.74 | -1913.0 |  |
| 193315 | Sinister Strike | 11.1 | 1.00 | 0.49 | 20.8k | 40.9 | 3858.8 | 7.57 | 1.00 | 0.35 | 22.7k | 2869.7 | 0.74 | 989.1 |  |
| 462240 | Dispatch (Coup de Grace) | 0.00 | - | 0.38 | 78.7k | 33.3 | 2988.4 | 0.00 | - | 0.31 | 128.6k | 2524.3 | 0.84 | 464.1 |  |
| 197834 | Sinister Strike | 0.00 | 0.43 | 0.19 | 18.7k | 31.6 | 1500.1 | 0.00 | 0.79 | 0.26 | 21.3k | 2124.7 | 1.42 | -624.5 |  |
| 462239 | Dispatch (Coup de Grace) | 0.00 | - | 0.22 | 46.4k | 44.4 | 1764.1 | 0.00 | - | 0.14 | 53.8k | 1130.8 | 0.64 | 633.3 |  |
| 462140 | Dispatch (Coup de Grace) | 0.00 | - | 0.20 | 42.2k | 33.3 | 1602.3 | 0.00 | - | 0.14 | 52.1k | 1096.4 | 0.68 | 505.9 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5969.0 | 0.00 | 831.3 | 0.00 | - | 0.17 | 8817.7 | 1372.7 | 1.65 | -541.3 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.05 | 373.5 | 0.00 | 357.8 | 0.00 | - | 0.04 | 397.5 | 363.0 | 1.01 | -5.13 |  |
| 5938 | Shiv | 0.51 | 1.00 | 0.01 | 8743.0 | 50.0 | 73.8 | - | - | - | - | - | 0.00 | 73.8 | MISSING |
| 51690 | Killing Spree | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 2.44 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5277 | Evasion | - | - | - | - | - | - | 1.35 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13877 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | 4.80 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1966 | Feint | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 3.37 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 13750 | Adrenaline Rush | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 2.52 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1766 | Kick | 2.53 | 0.00 | 0.00 | - | - | 0.00 | 1.60 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1784 | Stealth | 0.76 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2983 | Sprint | 3.80 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1277933 | Preparation | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 1.26 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 408 | Kidney Shot | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 31224 | Cloak of Shadows | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 1.51 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 315496 | Slice and Dice | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 195457 | Grappling Hook | 1.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 381989 | Keep It Rolling | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.26 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6770 | Sap | 0.51 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 426586 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1214909 | Roll the Bones | 1.01 | 0.00 | 0.00 | - | - | 0.00 | 3.03 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 271877 | Blade Rush | 4.81 | 0.00 | 0.00 | - | - | 0.00 | 3.87 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 441776 | Coup de Grace | 2.28 | 0.00 | 0.00 | - | - | 0.00 | 1.26 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1224098 | Tricks of the Trade | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.51 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Warrior-Arms: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 50622 | Bladestorm | 0.00 | 123.1 | 14.2 | 33.6k | 44.0 | 131.8k | 0.00 | 159.2 | 27.3 | 49.1k | 301.5k | 2.29 | -169.7k |  |
| 446005 | Reap the Storm | 0.00 | - | 19.8 | 81.1k | 43.8 | 184.5k | 0.00 | - | 21.2 | 135.3k | 234.6k | 1.27 | -50.0k |  |
| 845 | Cleave | 14.7 | 10.2 | 13.0 | 48.4k | 45.8 | 121.0k | 14.2 | 10.8 | 12.3 | 53.6k | 136.3k | 1.13 | -15.3k |  |
| 315961 | Dreadnaught | 0.00 | - | 9.89 | 34.6k | 57.7 | 91.9k | 0.00 | - | 5.75 | 59.2k | 63.6k | 0.69 | 28.3k |  |
| 260798 | Execute | 0.00 | 1.87 | 6.98 | 138.6k | 61.2 | 64.9k | 0.00 | 1.44 | 3.71 | 177.4k | 41.0k | 0.63 | 23.9k |  |
| 7384 | Overpower | 9.82 | 1.86 | 4.56 | 139.2k | 59.7 | 42.4k | 6.38 | 1.97 | 3.09 | 163.3k | 34.2k | 0.81 | 8186.0 |  |
| 12294 | Mortal Strike | 12.0 | 1.14 | 2.92 | 119.3k | 50.0 | 27.1k | 1.20 | 18.1 | 4.44 | 135.6k | 49.1k | 1.81 | -22.0k |  |
| 388539 | Rend | 0.00 | - | 3.35 | 6856.6 | 47.5 | 31.1k | 0.00 | - | 3.97 | 8139.9 | 43.9k | 1.41 | -12.7k |  |
| 445579 | Slayer's Strike | 0.00 | - | 3.91 | 101.1k | 45.6 | 36.3k | 0.00 | - | 3.23 | 149.4k | 35.7k | 0.98 | 602.9 |  |
| 1300660 | Concussive Slam | 0.00 | - | 3.77 | 14.6k | 58.6 | 35.0k | 0.00 | - | 2.78 | 27.2k | 30.8k | 0.88 | 4226.1 |  |
| 1464 | Slam | 0.55 | 31.5 | 2.63 | 85.2k | 49.2 | 24.4k | 0.00 | - | 2.67 | 116.8k | 29.5k | 1.21 | -5134.4 |  |
| 167105 | Colossus Smash | 1.64 | 11.3 | 0.85 | 25.6k | 48.5 | 7902.8 | 4.07 | 14.7 | 3.25 | 36.1k | 36.0k | 4.56 | -28.1k |  |
| 1269383 | Heroic Strike | 0.55 | 21.5 | 4.17 | 198.0k | 62.8 | 38.7k | 0.19 | 1.00 | 0.02 | 69.6k | 214.6 | 0.01 | 38.5k | low |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.58 | 138.7k | 44.7 | 24.0k | 0.00 | - | 1.14 | 104.0k | 12.7k | 0.53 | 11.3k | low |
| 0 | Melee | 0.00 | - | 1.71 | 31.0k | 33.6 | 15.9k | 0.00 | - | 1.64 | 44.8k | 18.2k | 1.14 | -2250.0 |  |
| 262115 | Deep Wounds | 0.00 | - | 2.44 | 7575.3 | 43.9 | 22.7k | 0.00 | - | 0.92 | 8055.2 | 10.2k | 0.45 | 12.5k | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.82 | 10.2k | 43.4 | 7669.5 | 0.00 | - | 0.88 | 12.5k | 9713.8 | 1.27 | -2044.3 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.94 | 7232.1 | 41.7 | 8748.4 | 0.00 | - | 0.78 | 9405.8 | 8587.4 | 0.98 | 161.0 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.03 | 4400.9 | 42.3 | 9546.5 | 0.00 | - | 0.58 | 4831.3 | 6378.0 | 0.67 | 3168.5 |  |
| 1306635 | Venomfang | 0.00 | - | 0.27 | 1900.7 | 40.0 | 2506.6 | 0.00 | - | 0.19 | 2141.5 | 2123.6 | 0.85 | 383.0 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5851.8 | 0.00 | 904.8 | 0.00 | - | 0.09 | 7487.0 | 993.0 | 1.10 | -88.2 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.04 | 365.1 | 0.00 | 368.6 | 0.00 | - | 0.03 | 416.5 | 337.2 | 0.91 | 31.4 |  |
| 202168 | Impending Victory | 0.27 | 1.00 | 0.00 | 3995.0 | 0.00 | 18.2 | 1.39 | 1.87 | 0.04 | 9750.4 | 421.0 | 23.2 | -402.9 |  |
| 52174 | Heroic Leap | 0.55 | 4.00 | 0.01 | 1387.0 | 12.5 | 50.5 | 0.00 | - | 0.01 | 2524.9 | 120.7 | 2.39 | -70.3 |  |
| 126664 | Charge | 0.27 | 1.00 | 0.00 | 1045.0 | 0.00 | 4.75 | 0.00 | 14.5 | 0.01 | 2304.5 | 103.1 | 21.7 | -98.3 |  |
| 46968 | Shockwave | - | - | - | - | - | - | 0.28 | 3.33 | 0.01 | 3746.8 | 57.8 | - | -57.8 | ours-only |
| 107570 | Storm Bolt | 0.27 | 1.00 | 0.00 | 4011.0 | 100.0 | 18.2 | 0.28 | 1.00 | 0.00 | 4257.3 | 19.7 | 1.08 | -1.46 |  |
| 97462 | Rallying Cry | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 1.30 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 100 | Charge | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.19 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 281000 | Execute | 15.0 | 0.00 | 0.00 | - | - | 0.00 | 9.62 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 107574 | Avatar | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 2.41 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 118038 | Die by the Sword | 0.55 | 0.00 | 0.00 | - | - | 0.00 | 1.20 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 260708 | Sweeping Strikes | 2.18 | 0.00 | 0.00 | - | - | 0.00 | 2.04 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386208 | Defensive Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.67 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 446035 | Bladestorm | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 2.31 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386164 | Battle Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.67 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6552 | Pummel | 3.00 | 0.00 | 0.00 | - | - | 0.00 | 1.30 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 23920 | Spell Reflection | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 0.83 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6673 | Battle Shout | - | - | - | - | - | - | 0.19 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295132 | Liquid Luster | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |


## Tank survival: damage taken, avoidance, absorbs, the deferred-damage pool, healing received

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster (actor 1): DamageTaken/Friendlies and Healing/Friendlies events, gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours after runs 5: the Monk-Brewmaster tank's Combat.damage.taken and Combat.damage.stagger_cleared, the members' Combat.heal.done on the tank; 16 parties, gather:1: stand -3 s to +29 s, cut at the tank's death; rates per alive second pooled over the parties
- source: units: after armor and damage-taken modifiers, before absorbs (Warcraft Logs amount + absorbed, ours `original`); pool = Stagger (absorb 115069, tick 124255); the reference's cleared amount = absorbed into the pool - ticks - the pool's change (pool = tick x 20), ours the stagger_cleared rows of a spell
- headline: effective loss ref /s **155.5k**; effective loss ours /s **280.0k**; cleared share ref **0.76**; cleared share ours **0.61**

### Monk-Brewmaster: per second of the window (reference 32 s; ours 478 tank-alive s over 16 parties)

| term | reference | ours | ratio |
|---|---|---|---|
| effective health loss /s (health lost + pool growth - healing) | 155.5k | 280.0k | 1.80 |
| health removed /s (pool ticks included) | 420.9k | 361.7k | 0.86 |
| Stagger ticks /s | 161.1k | 95.1k | 0.59 |
| absorbed into Stagger /s | 1.21M | 961.0k | 0.80 |
| Stagger cleared /s | 913.3k | 587.9k | 0.64 |
| Stagger cleared share | 0.76 | 0.61 | 0.81 |
| incoming after mitigation /s | 1.56M | 1.37M | 0.88 |
| healing received /s (effective) | 397.7k | 359.7k | 0.90 |
| absorbs other than the pool /s | 143.5k | 78.9k | 0.55 |
| melee swings per s | 5.78 | 5.12 | 0.88 |
| share of swings avoided | 0.64 | 0.62 | 0.96 |

### Healing received by spell, per second

| spell | reference | ours |
|---|---|---|
| Gai Plin's Imperial Brew | 52.2k | 81.8k |
| Vital Flame | 71.2k | 54.4k |
| Celestial Fortune | 71.5k | 49.7k |
| Leech | 44.6k | 44.7k |
| Gift of the Ox | 37.2k | 36.1k |
| Refreshing Drink | 25.8k | 10.7k |
| Chain Heal | 16.2k | 13.5k |
| Concentrated Silvermoon Health Potion | 19.2k | 7798.8 |
| Riptide | 9478.9 | 9261.4 |
| Healing Stream Totem | 10.3k | 7318.6 |
| Stormstream Totem | 8575.0 | 7467.7 |
| Earth Shield | 8503.5 | 5336.2 |
| Healing Rain | 4787.9 | 5029.7 |
| Ancestral Awakening | 2225.7 | 6514.6 |
| Tidewaters | 3161.8 | 2642.2 |

### Absorbs other than the pool, per second

| spell | reference | ours |
|---|---|---|
| Celestial Infusion | 80.1k | 41.9k |
| Elixir of Determination | 40.2k | 27.4k |
| Soulcoil Barrier | 16.8k | 4659.2 |
| Yu'lon's Grace | 4638.2 | 4566.4 |
| Condensation | 1692.4 | 385.7 |

### Incoming damage by source creature and ability, per second

| source | ability | reference | ours |
|---|---|---|
| Thornclaw Gatherer / Melee | 587.3k | 479.1k |
| Territorial Matriarch / Melee | 409.2k | 336.8k |
| Keen-Eyed Striker / Melee | 245.8k | 234.6k |
| Spirit of Hunger / Melee | 182.9k | 77.1k |
| Curious Yearling / Melee | 45.7k | 100.6k |
| Earthwhisper Tender / Melee | 54.8k | 56.0k |
| Spirit of Hunger / Feast of Misery | 37.1k | 46.4k |
| Thornclaw Gatherer / Rotten Supplies | 0.00 | 16.8k |
| Thornclaw Gatherer / Rotten Ground | 0.00 | 14.6k |
| Earthwhisper Tender / Earth Bolt | 0.00 | 3945.9 |
| Keen-Eyed Striker / Razor Dive | 0.00 | 2616.8 |

Note: ours: 144 of 938 landed swings came from behind the tank (`front` false)
Note: ours: the tank dies in 3 of 16 windows, 13.5-23.9 s after the stand

## Gather to stack: first damage from the stand, burst casts and their targets, compaction

- source: reference Rq8vjW6TXLaMwYPA#1: DamageDone/Friendlies and Casts/Friendlies events 10.3-61 s; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours after runs 5: Combat.damage.done and every cast row (rotation, heal, cooldown, kick, item, lust, the chain's draw / tag_cast / ring), each party's chain begin and stand rows (gather:1); 16 parties, each from the chain begin - 6 s to the party's next wipe or stand + 30 s
- source: creatures = distinct creatures the player damages in the 3 s after the cast; the new pack = creatures first hit from begin - 1 s that took no damage before the window
- headline: Brewmaster Keg Smash first after the stand / creatures **ref +0.1 s/13, ours +5.4 s/16**; Brewmaster Breath of Fire first after the stand / creatures **ref +3.8 s/16, ours +6.4 s/16**; Restoration Chain Heal first after the stand / creatures **ref +1.2 s/5, ours +8.2 s/9**; Feral Primal Wrath first after the stand / creatures **ref +5.4 s/17, ours +6.9 s/16**; Feral Frantic Frenzy first after the stand / creatures **ref +6.4 s/18, ours +9.1 s/16.0**; Feral Swipe first after the stand / creatures **ref +9.4 s/18, ours +0.7 s/15.0**; Feral Incarnation: Avatar of Ashamane first after the stand / creatures **ref +5.0 s/17, ours +5.7 s/16.0**; Feral Tiger's Fury first after the stand / creatures **ref +5.0 s/17, ours +5.8 s/16.0**; Outlaw Blade Flurry first after the stand / creatures **ref +5.9 s/17, ours +5.1 s/15.0**; Outlaw Killing Spree first after the stand / creatures **ref +2.3 s/12, ours +3.3 s/16.0**; Outlaw Blade Rush first after the stand / creatures **ref +6.7 s/17, ours +4.9 s/15**; Outlaw Adrenaline Rush first after the stand / creatures **ref +1.9 s/12, ours +0.1 s/14.5**; Arms Bladestorm first after the stand / creatures **ref +5.5 s/17, ours +8.1 s/16.0**; Arms Cleave first after the stand / creatures **ref +0.1 s/6, ours +1.2 s/16.0**; Arms Avatar first after the stand / creatures **ref +4.7 s/17, ours +5.6 s/15.0**; Arms Colossus Smash first after the stand / creatures **ref +4.7 s/17, ours +6.6 s/16.0**; Arms Sweeping Strikes first after the stand / creatures **ref +21.1 s/14, ours +1.3 s/13**

### First damage on the new pack (s from the stand) and damage per second in the gather and the stack

| spec | ref first | ref gather /s | ref stack /s | ours first (median) | ours earliest | ours gather /s (median) | ours stack /s (median) |
|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | -9.60 | 26.5k | 852.2k | -21.5 | -28.3 | 61.8k | 673.4k |
| Shaman-Restoration | 3.00 | 0.00 | 117.4k | -17.3 | -25.7 | 9719.4 | 106.2k |
| Druid-Feral | 1.40 | 0.00 | 2.55M | -0.47 | -9.90 | 783.9 | 1.82M |
| Rogue-Outlaw | -10.2 | 77.4k | 1.85M | -8.45 | -14.5 | 14.5k | 1.15M |
| Warrior-Arms | -4.00 | 4343.7 | 1.79M | -0.95 | -10.5 | 2983.5 | 1.41M |

### Burst and area casts around the stand: reference time/creatures, ours pooled

| spec | cast | ref (s from stand / creatures) | ref first after | ref creatures | ours before n | ours before creatures | ours after n | ours after creatures | ours first after (median per party) |
|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | Keg Smash | -10.1/3 -4.9/7 +0.1/13 +5.8/18 +10.6/18 +15.3/16 +19.3/15 +23.3/13 +28.1/14 | 0.10 | 13 | 66 | 4.00 | 71 | 16 | 5.36 |
| Monk-Brewmaster | Breath of Fire | -2.9/8 +3.8/16 +8.6/18 +13.3/18 +18.4/15 +21.4/14 +27.1/14 +29.1/14 | 3.80 | 16 | 3 | 9 | 69 | 16 | 6.36 |
| Monk-Brewmaster | Invoke Niuzao, the Black Ox | -0.9/8 | - | - | 0 | - | 32 | 14.0 | 1.21 |
| Shaman-Restoration | Chain Heal | +1.2/5 +2.4/7 +4.8/16 +14/17 +18.5/14 +20.2/14 +24.4/8 +28.8/0 | 1.20 | 5 | 12 | 1.00 | 51 | 9 | 8.21 |
| Druid-Feral | Primal Wrath | +5.4/17 +11.4/18 +21.4/14 | 5.40 | 17 | 0 | - | 79 | 16 | 6.95 |
| Druid-Feral | Frantic Frenzy | +6.4/18 | 6.40 | 18 | 0 | - | 16 | 16.0 | 9.09 |
| Druid-Feral | Swipe | +9.4/18 +16.4/16 +19.4/15 +22.4/14 +24.4/13 +27.4/14 +29.4/13 | 9.40 | 18 | 5 | 1 | 78 | 15.0 | 0.67 |
| Druid-Feral | Incarnation: Avatar of Ashamane | +5/17 | 5.00 | 17 | 0 | - | 32 | 16.0 | 5.74 |
| Druid-Feral | Tiger's Fury | +5/17 | 5.00 | 17 | 0 | - | 16 | 16.0 | 5.85 |
| Rogue-Outlaw | Blade Flurry | -2.7/10 +5.9/17 +9.9/14 +13.3/18 +19.3/14 +26/13 | 5.90 | 17 | 9 | 3 | 38 | 15.0 | 5.08 |
| Rogue-Outlaw | Killing Spree | +2.3/12 +16.5/15 | 2.30 | 12 | 0 | - | 56 | 16.0 | 3.33 |
| Rogue-Outlaw | Blade Rush | -0.7/11 +6.7/17 +14.1/18 +21.8/14 | 6.70 | 17 | 20 | 2.50 | 59 | 15 | 4.88 |
| Rogue-Outlaw | Adrenaline Rush | +1.9/12 +16.2/13 | 1.90 | 12 | 0 | - | 56 | 14.5 | 0.15 |
| Warrior-Arms | Bladestorm | +5.5/17 +15.8/16 | 5.50 | 17 | 0 | - | 42 | 16.0 | 8.07 |
| Warrior-Arms | Cleave | +0.1/6 +3.5/14 +8.9/18 +11.2/18 +13.5/18 +18.9/15 +21.8/14 +24.1/13 +26.4/13 +28.8/14 | 0.10 | 6 | 6 | 1.00 | 116 | 16.0 | 1.20 |
| Warrior-Arms | Avatar | +4.7/17 | 4.70 | 17 | 0 | - | 44 | 15.0 | 5.56 |
| Warrior-Arms | Colossus Smash | +4.7/17 | 4.70 | 17 | 0 | - | 34 | 16.0 | 6.65 |
| Warrior-Arms | Sweeping Strikes | -10.6/0 +21.1/14 | 21.1 | 14 | 3 | 6 | 13 | 13 | 1.28 |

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
| after run 5 vf | 17 | 6 | 29.2 |
| after run 5 vb | 17 | 9 | 18.6 |
| after run 5 vd | 17 | 11 | 33.6 |
| after run 5 wh | 17 | 13 | 15.0 |
| after run 5 wc | 17 | 8 | 31.0 |
| after run 5 ve | 17 | 6 | 62.4 |
| after run 5 wb | 17 | 13 | 43.8 |
| after run 5 wd | 17 | 13 | 37.3 |


## Healer: per-second timeline, heal targets, proactive casts, the projection against actual damage

- source: reference Rq8vjW6TXLaMwYPA#1 healer Shaman-Restoration: DamageTaken/Friendlies, Healing/Friendlies, Casts/Friendlies 14.3-62 s (gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s)
- source: ours after runs 5: the healer's Combat.heal.cast (the projection the heal pick read), Combat.heal.done, Combat.rotation.cast_verified, the members' Combat.damage.taken; 16 parties, chain begin - 2 s to stand + 31 s
- source: projection check: the pick's numbers against the target's damage in the next 2.5 s (`original`, pool ticks out) and the health removed (pool ticks in), % of max health; taken = amount + absorbed, pool ticks out
- headline: tank picks at the stand **55**; predicted loss % **90.4**; actual original % **309.9**; actual removed % **83.8**; projected 0 **3**; proactive share ref **0.20**; proactive share ours **0.40**

### Per-second timeline from the stand (2-s means; ours median over the parties)

| s from stand | ref party taken /s | ref healer effective /s | ours party taken /s | ours healer effective /s |
|---|---|---|---|---|
| -6..-4 | 0.00 | 0.00 | 757.9k | 249.8k |
| -4..-2 | 248.3k | 6307.0 | 1.00M | 224.1k |
| -2..+0 | 1.02M | 155.9k | 1.19M | 324.8k |
| +0..+2 | 1.57M | 432.9k | 722.8k | 307.5k |
| +2..+4 | 1.27M | 151.2k | 1.43M | 184.3k |
| +4..+6 | 1.41M | 246.7k | 1.70M | 233.1k |
| +6..+8 | 1.03M | 80.7k | 1.54M | 208.6k |
| +8..+10 | 3.06M | 1.08M | 1.91M | 250.2k |
| +10..+12 | 1.82M | 801.2k | 1.86M | 216.2k |
| +12..+14 | 2.39M | 691.3k | 1.78M | 170.0k |
| +14..+16 | 2.70M | 159.1k | 1.45M | 171.1k |
| +16..+18 | 2.39M | 451.7k | 1.85M | 105.7k |
| +18..+20 | 2.48M | 224.9k | 1.87M | 195.4k |
| +20..+22 | 3.26M | 386.7k | 1.79M | 159.5k |
| +22..+24 | 1.66M | 131.0k | 2.71M | 208.6k |
| +24..+26 | 2.02M | 396.0k | 2.58M | 356.8k |
| +26..+28 | 3.79M | 386.8k | 1.94M | 132.8k |
| +28..+30 | 1.39M | 133.1k | 2.14M | 37.5k |

### Heal targets, stand 0-30 s: share of the healer's effective healing by target role

| role | reference | ours |
|---|---|---|
| tank | 0.16 | 0.29 |
| healer | 0.61 | 0.30 |
| dps | 0.23 | 0.42 |

### Casts on a target at 90% health or more (proactive), stand 0-30 s

| side | proactive | casts with a known target health | share |
|---|---|---|---|
| reference | 4 | 20 | 0.20 |
| ours | 90 | 225 | 0.40 |

### Ours: projection at the heal pick against the damage that arrived (medians, % of max health)

Source: Combat.heal.cast against Combat.damage.taken in the next 2.5 s

| target | phase | picks | now % | projected % | predicted loss % | rate loss % | actual original % | actual removed % | projected 0 | swing term |
|---|---|---|---|---|---|---|---|---|---|---|
| dps Druid-Feral | gather | 11 | 80.2 | 77.8 | 20.2 | 0 | 0.00 | 0.00 | 0 | 0 |
| dps Druid-Feral | stand | 23 | 78.7 | 54.4 | 55.4 | 45.9 | 64.5 | 49.3 | 2 | 2 |
| dps Rogue-Outlaw | gather | 7 | 81.1 | 69.2 | 30.2 | 7.40 | 0.00 | 0.00 | 1 | 0 |
| dps Rogue-Outlaw | stand | 24 | 75.5 | 50.5 | 47.5 | 31.4 | 45.4 | 39.3 | 3 | 0 |
| dps Warrior-Arms | gather | 11 | 82.8 | 50.1 | 45.3 | 0 | 40.1 | 29.6 | 2 | 1 |
| dps Warrior-Arms | stand | 44 | 83.4 | 53.7 | 52.5 | 28.9 | 43.9 | 38.3 | 3 | 2 |
| healer Shaman-Restoration | gather | 22 | 87.8 | 78.5 | 29.5 | 18.6 | 29.4 | 25.0 | 0 | 0 |
| healer Shaman-Restoration | stand | 10 | 84.8 | 70.7 | 40.1 | 27.8 | 36.3 | 8.67 | 1 | 0 |
| tank Monk-Brewmaster | gather | 8 | 85.4 | 79.3 | 16.4 | 2.46 | 15.7 | 10.6 | 1 | 2 |
| tank Monk-Brewmaster | stand | 55 | 87.6 | 57.4 | 90.4 | 65.0 | 309.9 | 83.8 | 3 | 54 |


## The tank's gather: casts per category, walk speed, first damage to the stand

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster: Casts/Friendlies 16.3-31 s; positions from every cached page with resources; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours after runs 5: the tank's rotation, cooldown, walk (move_ability ok), kick, item and chain (draw, tag_cast, ring) casts, the same spell within 0.35 s once; event x/y; chain begin to stand (no stand: to the wipe, the tank's death or begin + 60 s); 18 parties
- source: categories: the tool's spec table (present), DB2 spell effects for the rest; speed = distance per second between position samples, seconds under 40 yd/s
- headline: walk speed ref yd/s **11.8**; walk speed ours yd/s **9.86**; mitigation/control ref /s **0.14**; mitigation/control ours /s **0.22**

### Casts per second of the gather by category (reference 14.7 s; ours 443 party-s over 18 parties)

| category | reference /s | ours /s | ratio |
|---|---|---|---|
| tag/damage | 0.48 | 0.37 | 0.77 |
| mobility | 0.27 | 0.22 | 0.80 |
| mitigation/control | 0.14 | 0.22 | 1.64 |
| other | 0.07 | 0.11 | 1.66 |

### Walk

| term | reference | ours (median) | ratio |
|---|---|---|---|
| tank speed median yd/s | 11.8 | 9.86 | 0.83 |
| gather length s (begin to stand) | 14.7 | 24.5 | 1.67 |
| first damage to stand s | - | 21.5 | - |
| tank health % at the stand | - | 55.8 | - |

### Casts per second by spell

| spell | category | reference /s | ours /s | ours per party |
|---|---|---|---|---|
| Roll | mobility | 0.20 | 0.18 | 4.33 |
| Keg Smash | tag/damage | 0.14 | 0.17 | 4.17 |
| Provoke | tag/damage | 0.14 | 0.09 | 2.33 |
| Purifying Brew | mitigation/control | 0.07 | 0.11 | 2.78 |
| Blackout Kick | tag/damage | 0.07 | 0.04 | 1.00 |
| Voracious Heart of Ula'tek | other | 0.07 | 0.04 | 1.00 |
| Tiger's Lust | mobility | 0.07 | 0.04 | 1.00 |
| Spinning Crane Kick | tag/damage | 0.07 | 0.03 | 0.83 |
| Breath of Fire | tag/damage | 0.07 | 0.01 | 0.28 |
| Liquid Luster | other | 0.00 | 0.07 | 1.78 |
| Invoke Niuzao, the Black Ox | mitigation/control | 0.07 | 0.00 | 0.00 |
| Ring of Peace | mitigation/control | 0.00 | 0.04 | 0.89 |
| Fortifying Brew | mitigation/control | 0.00 | 0.02 | 0.50 |
| Chi Burst | tag/damage | 0.00 | 0.02 | 0.44 |
| Concentrated Silvermoon Health Potion | mitigation/control | 0.00 | 0.02 | 0.39 |
| Black Ox Brew | mitigation/control | 0.00 | 0.01 | 0.33 |
| Spear Hand Strike | mitigation/control | 0.00 | 0.01 | 0.33 |
| Celestial Infusion | mitigation/control | 0.00 | 0.01 | 0.28 |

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


## The tank's movement against its facing, and the pack around it, per 0.5 s

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster: positions (x, y yards; facing radians) of the tank and of every NPC actor, nearest sample within 0.6 s; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: speed and direction from the tank's samples at t-0.5 and t+0.5 (span 0.3-2 s); a dash is a gap: a span outside that, a speed over 30 yd/s (a Roll or a jump between samples), no facing; direction (0 forward, +-90 strafe, 180 back) only above 1 yd/s; forward under 45 deg, back over 135; creatures alive within 30 yd; close = within 8 yd; behind = close and over 90 deg off facing; spread = mean distance to the centroid; centroid angle off facing
- source: ours after runs 5: the tank's rows with x/y, Combat.spacing.posture geometry rows (x, y, facing, one target); 18 parties
- headline: walk median yd/s **11.8**; stand: s to 90% within 8 **8.80**; spread +0/+4/+8 s **-/5.45/4.51**

### Tank and pack per 0.5 s (fight seconds; - = no sample or a jump)

| t | phase | yd/s | dir deg | within 30 | within 8 | behind | spread | centroid yd | centroid deg |
|---|---|---|---|---|---|---|---|---|---|
| 16.3 | walk | - | - | 0 | 0 | 0 | - | - | - |
| 16.8 | walk | - | - | 0 | 0 | 0 | - | - | - |
| 17.3 | walk | 11.3 | -64 | 0 | 0 | 0 | - | - | - |
| 17.8 | walk | 11.3 | -33 | 0 | 0 | 0 | - | - | - |
| 18.3 | walk | 11.5 | -23 | 0 | 0 | 0 | - | - | - |
| 18.8 | walk | 22.1 | -22 | 0 | 0 | 0 | - | - | - |
| 19.3 | walk | 24.1 | -21 | 0 | 0 | 0 | - | - | - |
| 19.8 | walk | 18.7 | -17 | 0 | 0 | 0 | - | - | - |
| 20.3 | walk | 11.3 | -16 | 0 | 0 | 0 | - | - | - |
| 20.8 | walk | 11.5 | -13 | 0 | 0 | 0 | - | - | - |
| 21.3 | walk | 17.9 | -27 | 2 | 0 | 0 | 3.19 | 13.4 | 75 |
| 21.8 | walk | 27.7 | -32 | 2 | 0 | 0 | 3.29 | 20.4 | 109 |
| 22.3 | walk | - | - | 1 | 0 | 0 | 0.00 | 9.86 | 109 |
| 23.3 | walk | 16.0 | -21 | 2 | 1 | 0 | 15.7 | 10.5 | 152 |
| 23.8 | walk | 10.9 | 2 | 2 | 1 | 0 | 15.7 | 10.7 | 153 |
| 24.3 | walk | 11.0 | 14 | 2 | 1 | 1 | 11.4 | 13.3 | -170 |
| 24.8 | walk | 15.8 | -4 | 1 | 0 | 0 | 0.00 | 29.9 | 177 |
| 25.3 | walk | 22.0 | -9 | 1 | 0 | 0 | 0.00 | 28.5 | 177 |
| 25.8 | walk | 15.2 | -25 | 0 | 0 | 0 | - | - | - |
| 26.3 | walk | 5.15 | -163 | 0 | 0 | 0 | - | - | - |
| 26.8 | walk | 7.89 | 106 | 3 | 0 | 0 | 2.76 | 25.0 | -93 |
| 27.3 | walk | 9.69 | 114 | 4 | 0 | 0 | 20.0 | 13.9 | -81 |
| 27.8 | walk | 11.6 | 120 | 3 | 0 | 0 | 18.8 | 3.50 | 163 |
| 28.3 | walk | 11.9 | 118 | 5 | 0 | 0 | 22.2 | 3.41 | -119 |
| 28.8 | walk | 11.8 | 103 | 6 | 1 | 1 | 14.8 | 5.08 | 130 |
| 29.3 | walk | 11.9 | 100 | 6 | 3 | 1 | 10.2 | 7.72 | 150 |
| 29.8 | walk | 11.9 | 99 | 8 | 4 | 2 | 10.2 | 6.29 | 147 |
| 30.3 | walk | 11.8 | 110 | 9 | 5 | 3 | 10.2 | 6.78 | 175 |
| 30.8 | walk | 11.7 | 119 | 10 | 5 | 1 | 11.2 | 7.20 | -145 |
| 31.3 | stand | 7.89 | 142 | 9 | 4 | 1 | 9.98 | 7.76 | -109 |
| 31.8 | stand | 3.78 | 159 | 10 | 4 | 0 | 8.09 | 8.34 | -58 |
| 32.3 | stand | 2.98 | -170 | 11 | 6 | 2 | 7.74 | 6.36 | -55 |
| 32.8 | stand | 2.63 | -132 | 11 | 7 | 1 | 5.81 | 4.98 | -23 |
| 33.3 | stand | 0.40 | - | 11 | 10 | 1 | 4.06 | 3.13 | -20 |
| 33.8 | stand | 2.24 | 82 | 11 | 11 | 2 | 2.96 | 1.85 | -2 |
| 34.3 | stand | 0.32 | - | 11 | 11 | 2 | 2.44 | 2.11 | -37 |
| 34.8 | stand | 4.12 | -105 | 13 | 11 | 2 | 5.45 | 4.79 | 47 |
| 35.3 | stand | 4.21 | -120 | 15 | 11 | 1 | 7.59 | 6.37 | 38 |
| 35.8 | stand | 3.61 | -109 | 15 | 12 | 1 | 6.73 | 6.76 | 49 |
| 36.3 | stand | 3.19 | -119 | 15 | 12 | 1 | 5.97 | 6.75 | 47 |
| 36.8 | stand | 1.51 | 166 | 16 | 13 | 1 | 4.97 | 6.94 | 48 |
| 37.3 | stand | 1.87 | 100 | 16 | 14 | 1 | 4.34 | 5.22 | 21 |
| 37.8 | stand | 0.31 | - | 17 | 14 | 1 | 4.44 | 5.06 | 22 |
| 38.3 | stand | 0.00 | - | 17 | 14 | 1 | 4.04 | 4.62 | 16 |
| 38.8 | stand | 0.00 | - | 18 | 14 | 1 | 4.51 | 4.93 | 16 |
| 39.3 | stand | 1.35 | 126 | 18 | 15 | 1 | 3.74 | 4.24 | 15 |
| 39.8 | stand | 1.85 | 140 | 18 | 18 | 0 | 2.59 | 3.42 | -15 |
| 40.3 | stand | 0.28 | - | 18 | 17 | 0 | 2.27 | 3.72 | -13 |
| 40.8 | stand | 1.32 | -77 | 18 | 17 | 0 | 2.05 | 2.79 | -24 |
| 41.3 | stand | 1.62 | -106 | 18 | 18 | 0 | 2.03 | 2.87 | 14 |
| 41.8 | stand | 0.28 | - | 18 | 18 | 0 | 2.14 | 2.95 | 16 |
| 42.3 | stand | 0.05 | - | 18 | 18 | 0 | 2.24 | 2.80 | 12 |
| 42.8 | stand | 0.86 | - | 18 | 18 | 0 | 2.38 | 2.72 | 17 |
| 43.3 | stand | 2.20 | -89 | 18 | 18 | 0 | 2.52 | 2.78 | -13 |
| 43.8 | stand | 5.51 | -82 | 18 | 18 | 2 | 2.37 | 3.45 | 52 |
| 44.3 | stand | 3.55 | -55 | 18 | 17 | 16 | 1.90 | 4.59 | 114 |
| 44.8 | stand | 0.61 | - | 18 | 18 | 17 | 1.54 | 4.95 | 112 |
| 45.3 | stand | 1.94 | -1 | 18 | 18 | 17 | 1.47 | 3.11 | 118 |
| 45.8 | stand | 2.85 | -36 | 17 | 17 | 16 | 1.35 | 4.70 | 134 |
| 46.3 | stand | 0.95 | - | 17 | 17 | 17 | 1.33 | 4.79 | 132 |
| 46.8 | stand | 0.14 | - | 16 | 16 | 15 | 1.17 | 4.04 | 126 |
| 47.3 | stand | 2.00 | 104 | 16 | 16 | 16 | 1.09 | 3.95 | 134 |
| 47.8 | stand | 4.98 | 99 | 16 | 16 | 15 | 1.10 | 1.94 | 150 |
| 48.3 | stand | 5.19 | 157 | 16 | 16 | 1 | 1.40 | 2.93 | -55 |
| 48.8 | stand | 3.95 | 178 | 15 | 15 | 0 | 1.58 | 4.38 | -31 |
| 49.3 | stand | 3.61 | -169 | 15 | 14 | 0 | 1.64 | 5.02 | 0 |
| 49.8 | stand | 3.31 | -158 | 15 | 14 | 0 | 1.67 | 5.20 | 5 |
| 50.3 | stand | 2.08 | -136 | 15 | 14 | 0 | 1.83 | 5.43 | 20 |
| 50.8 | stand | 1.51 | 79 | 15 | 13 | 0 | 2.10 | 4.72 | 19 |
| 51.3 | stand | 1.73 | 100 | 15 | 14 | 0 | 2.06 | 3.32 | -13 |
| 51.8 | stand | 1.91 | -166 | 14 | 12 | 0 | 3.31 | 5.14 | -21 |
| 52.3 | stand | 1.10 | -134 | 14 | 12 | 0 | 3.33 | 5.39 | -11 |
| 52.8 | stand | 1.25 | -91 | 14 | 11 | 0 | 3.16 | 5.18 | -4 |
| 53.3 | stand | 3.59 | -118 | 14 | 13 | 0 | 2.79 | 4.85 | 8 |
| 53.8 | stand | 3.65 | -163 | 14 | 11 | 0 | 2.45 | 6.33 | 20 |
| 54.3 | stand | 3.39 | 175 | 14 | 10 | 0 | 2.46 | 6.44 | 22 |
| 54.8 | stand | 2.87 | -156 | 13 | 11 | 0 | 2.13 | 5.85 | 21 |
| 55.3 | stand | 2.71 | -146 | 13 | 12 | 0 | 1.71 | 5.82 | 24 |
| 55.8 | stand | 2.29 | -148 | 13 | 12 | 0 | 1.73 | 5.64 | 30 |
| 56.3 | stand | 2.61 | -150 | 13 | 12 | 0 | 1.78 | 4.84 | 37 |
| 56.8 | stand | 2.06 | -171 | 13 | 12 | 0 | 1.65 | 5.23 | 40 |
| 57.3 | stand | 2.27 | -170 | 13 | 13 | 0 | 1.30 | 4.25 | 29 |
| 57.8 | stand | 3.00 | -146 | 13 | 12 | 0 | 1.03 | 4.98 | 31 |
| 58.3 | stand | 1.51 | -119 | 13 | 13 | 0 | 1.26 | 5.18 | 33 |
| 58.8 | stand | 0.62 | - | 13 | 13 | 0 | 1.29 | 4.67 | 42 |
| 59.3 | stand | 2.59 | 130 | 13 | 13 | 0 | 1.34 | 4.61 | 29 |
| 59.8 | stand | 4.84 | 113 | 14 | 13 | 0 | 2.21 | 4.42 | 18 |

### Per phase (the stand at 31 s)

| phase | samples | median yd/s | moving | forward % | strafe % | back % | mean behind | pack within 30 | s to 90% within 8 |
|---|---|---|---|---|---|---|---|---|---|
| walk | 29 | 11.8 | 26 | 58 | 38 | 4 | 0.31 | - | - |
| stand | 58 | 2.14 | 45 | 4 | 51 | 44 | 2.62 | 18 | 8.80 |

### Pack spread (yd) after the stand

| +0 s | +4 s | +8 s |
|---|---|---|
| - | 5.45 | 4.51 |

Note: ours: no positions in telemetry (needs a facing for the tank at each sample, and x, y and health for every creature around it: Combat.spacing.posture geometry carries the bot's facing and one target's position only; no row carries the pack). In the window: 123398 tank rows with x/y, 67 with a facing, 0 creature positions over 18 parties

## Enemy casts begun, interrupted, stopped and completed per caster

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Enemies (begincast, cast) and Interrupts/Friendlies, fight 0-270.003 s
- source: ours after runs 5: Combat.timeline.enemy_cast_begin / enemy_cast of the party's instance, the members' Combat.rotation.interrupt_outcome; 18 parties, run
- source: completed = a cast with a begincast of the same unit within 15 s before; stopped = begun - interrupted - completed
- headline: interrupted share ref **0.58**; interrupted share ours **0.26**

### Per caster: reference counts, ours per party

| caster (entry) | ref begun | ref interrupted | ref completed | ref stopped | ref int share | ours begun | ours interrupted | ours completed | ours stopped | ours int share | ours kicks on no cast |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Earthwhisper Tender (241814) | 41 | 34 | 1 | 6 | 0.83 | 7.06 | 5.56 | 1.06 | 0.44 | 0.79 | 0.00 |
| Starvation Effigy (245567) | 8 | 0 | 3 | 5 | 0.00 | 9.94 | 0.00 | 7.83 | 2.11 | 0.00 | 0.00 |
| Spirit of Hunger (245855) | 9 | 0 | 9 | 0 | 0.00 | 4.28 | 0.00 | 4.06 | 0.22 | 0.00 | 0.00 |
| Keen-Eyed Striker (245752) | 1 | 0 | 1 | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - | 0.00 |


## Every ability's casts per minute per spec, reference against ours

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Friendlies (type cast, the same ability within 250 ms once), fight 0-270.003 s
- source: ours after runs 5: rotation, heal, cooldown, kick, item, lust, chain and walk casts (the same spell within 0.35 s once); 18 parties, run
- source: cpm = casts per minute of the window; never cast = the reference casts it and ours never does; abilities of the same name merge
- headline: abilities the reference casts and ours never does **30**

### Monk-Brewmaster: casts per minute (reference 4.5 min; ours 22.7 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 119582 | Purifying Brew | 9.11 | 12.2 | 1.34 |  |
| 121253 | Keg Smash | 10.4 | 7.64 | 0.73 |  |
| 205523 | Blackout Kick | 9.56 | 6.09 | 0.64 |  |
| 115181 | Breath of Fire | 9.33 | 4.50 | 0.48 |  |
| 100780 | Tiger Palm | 8.89 | 2.65 | 0.30 |  |
| 109132 | Roll | 3.11 | 3.44 | 1.11 |  |
| 1241059 | Celestial Infusion | 2.67 | 3.31 | 1.24 |  |
| 115546 | Provoke | 2.44 | 2.83 | 1.16 |  |
| 322729 | Spinning Crane Kick | 0.22 | 3.49 | 15.7 |  |
| 116705 | Spear Hand Strike | 2.22 | 1.32 | 0.60 |  |
| 123986 | Chi Burst | 1.33 | 1.15 | 0.86 |  |
| 115399 | Black Ox Brew | 0.89 | 1.46 | 1.64 |  |
| 116841 | Tiger's Lust | 0.67 | 0.79 | 1.19 |  |
| 1295132 | Liquid Luster | 0.00 | 1.41 | - | ours-only |
| 115203 | Fortifying Brew | 0.44 | 0.93 | 2.09 |  |
| 377081 | Harpoon | 1.33 | 0.00 | 0.00 | never cast |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.79 | 1.79 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.44 | 0.75 | 1.69 |  |
| 116844 | Ring of Peace | 0.44 | 0.71 | 1.59 |  |
| 119381 | Leg Sweep | 0.22 | 0.84 | 3.77 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.66 | 2.98 |  |
| 322101 | Expel Harm | 0.44 | 0.13 | 0.30 |  |
| 115078 | Paralysis | 0.44 | 0.04 | 0.10 |  |
| 322109 | Touch of Death | 0.44 | 0.00 | 0.00 | never cast |
| 1236616 | Light's Potential | 0.22 | 0.00 | 0.00 | never cast |

### Shaman-Restoration: casts per minute (reference 4.5 min; ours 22.7 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 61295 | Riptide | 5.56 | 7.55 | 1.36 |  |
| 77472 | Healing Wave | 7.33 | 4.41 | 0.60 |  |
| 1064 | Chain Heal | 6.67 | 3.71 | 0.56 |  |
| 5394 | Healing Stream Totem | 2.44 | 3.27 | 1.34 |  |
| 8004 | Healing Surge | 0.00 | 4.02 | - | ours-only |
| 73685 | Unleash Life | 1.56 | 1.77 | 1.14 |  |
| 77130 | Purify Spirit | 0.89 | 2.21 | 2.48 |  |
| 188443 | Chain Lightning | 1.33 | 1.59 | 1.19 |  |
| 444995 | Surging Totem | 1.78 | 1.10 | 0.62 |  |
| 108287 | Totemic Projection | 1.56 | 0.88 | 0.57 |  |
| 1267068 | Stormstream Totem | 0.67 | 1.15 | 1.72 |  |
| 378081 | Nature's Swiftness | 0.67 | 0.88 | 1.32 |  |
| 58875 | Spirit Walk | 0.67 | 0.79 | 1.19 |  |
| 470411 | Flame Shock | 0.44 | 0.97 | 2.19 |  |
| 108280 | Healing Tide Totem | 0.44 | 0.88 | 1.99 |  |
| 79206 | Spiritwalker's Grace | 0.44 | 0.75 | 1.69 |  |
| 108271 | Astral Shift | 0.22 | 0.97 | 4.37 |  |
| 1239490 | Placing Offering | 1.11 | 0.00 | 0.00 | never cast |
| 2645 | Ghost Wolf | 0.67 | 0.35 | 0.53 |  |
| 1295132 | Liquid Luster | 0.22 | 0.79 | 3.58 |  |
| 57994 | Wind Shear | 0.44 | 0.53 | 1.19 |  |
| 98008 | Spirit Link Totem | 0.22 | 0.75 | 3.38 |  |
| 1291894 | Soulcoiler Ritual Vessel | 0.44 | 0.35 | 0.79 |  |
| 2825 | Bloodlust | 0.22 | 0.57 | 2.58 |  |
| 51505 | Lava Burst | 0.44 | 0.31 | 0.70 |  |
| 33697 | Blood Fury | 0.44 | 0.00 | 0.00 | never cast |
| 188196 | Lightning Bolt | 0.44 | 0.00 | 0.00 | never cast |
| 188389 | Flame Shock | 0.44 | 0.00 | 0.00 | never cast |
| 377081 | Harpoon | 0.44 | 0.00 | 0.00 | never cast |
| 192077 | Wind Rush Totem | 0.22 | 0.00 | 0.00 | never cast |
| 1239001 | Gather Berries | 0.22 | 0.00 | 0.00 | never cast |
| 462854 | Skyfury | 0.00 | 0.09 | - | ours-only |
| 52127 | Water Shield | 0.00 | 0.04 | - | ours-only |

### Druid-Feral: casts per minute (reference 4.5 min; ours 22.7 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 106785 | Swipe | 14.0 | 4.86 | 0.35 |  |
| 22568 | Ferocious Bite | 8.00 | 5.16 | 0.65 |  |
| 1822 | Rake | 6.89 | 3.13 | 0.45 |  |
| 285381 | Primal Wrath | 5.11 | 4.50 | 0.88 |  |
| 441591 | Ravage | 4.89 | 2.60 | 0.53 |  |
| 106839 | Skull Bash | 2.00 | 1.37 | 0.68 |  |
| 5217 | Tiger's Fury | 1.33 | 1.24 | 0.93 |  |
| 2782 | Remove Corruption | 0.22 | 2.25 | 10.1 |  |
| 93985 | Skull Bash | 2.00 | 0.00 | 0.00 | never cast |
| 1243807 | Frantic Frenzy | 0.89 | 0.71 | 0.79 |  |
| 252216 | Tiger Dash | 0.67 | 0.84 | 1.26 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.44 | 0.79 | 1.79 |  |
| 102547 | Prowl | 0.44 | 0.79 | 1.79 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.79 | 1.79 |  |
| 22812 | Barkskin | 0.44 | 0.71 | 1.59 |  |
| 768 | Cat Form | 0.00 | 1.10 | - | ours-only |
| 1236994 | Potion of Recklessness | 0.22 | 0.79 | 3.58 |  |
| 61336 | Survival Instincts | 0.22 | 0.71 | 3.18 |  |
| 5221 | Shred | 0.00 | 0.66 | - | ours-only |
| 77764 | Stampeding Roar | 0.44 | 0.00 | 0.00 | never cast |
| 5215 | Prowl | 0.44 | 0.00 | 0.00 | never cast |
| 22842 | Frenzied Regeneration | 0.22 | 0.00 | 0.00 | never cast |
| 1239490 | Placing Offering | 0.22 | 0.00 | 0.00 | never cast |
| 2908 | Soothe | 0.22 | 0.00 | 0.00 | never cast |
| 99 | Incapacitating Roar | 0.22 | 0.00 | 0.00 | never cast |
| 58984 | Shadowmeld | 0.22 | 0.00 | 0.00 | never cast |
| 5487 | Bear Form | 0.22 | 0.00 | 0.00 | never cast |
| 1271538 | Burn Incense | 0.22 | 0.00 | 0.00 | never cast |
| 1079 | Rip | 0.00 | 0.13 | - | ours-only |
| 1126 | Mark of the Wild | 0.00 | 0.13 | - | ours-only |

### Rogue-Outlaw: casts per minute (reference 4.5 min; ours 22.7 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 193315 | Sinister Strike | 9.78 | 3.97 | 0.41 |  |
| 185763 | Pistol Shot | 8.67 | 4.81 | 0.56 |  |
| 315341 | Between the Eyes | 9.56 | 3.31 | 0.35 |  |
| 2098 | Dispatch | 8.00 | 4.46 | 0.56 |  |
| 13877 | Blade Flurry | 6.44 | 2.52 | 0.39 |  |
| 271877 | Blade Rush | 4.22 | 2.30 | 0.54 |  |
| 426586 | Blade Flurry | 6.44 | 0.00 | 0.00 | never cast |
| 2983 | Sprint | 3.33 | 0.79 | 0.24 |  |
| 1766 | Kick | 2.22 | 0.84 | 0.38 |  |
| 441776 | Coup de Grace | 2.00 | 0.66 | 0.33 |  |
| 13750 | Adrenaline Rush | 1.33 | 1.32 | 0.99 |  |
| 51690 | Killing Spree | 1.33 | 1.28 | 0.96 |  |
| 1214909 | Roll the Bones | 0.89 | 1.59 | 1.79 |  |
| 1966 | Feint | 0.67 | 1.77 | 2.65 |  |
| 1224098 | Tricks of the Trade | 0.67 | 0.79 | 1.19 |  |
| 195457 | Grappling Hook | 1.33 | 0.00 | 0.00 | never cast |
| 381989 | Keep It Rolling | 0.67 | 0.66 | 0.99 |  |
| 1295132 | Liquid Luster | 0.22 | 0.79 | 3.58 |  |
| 31224 | Cloak of Shadows | 0.22 | 0.79 | 3.58 |  |
| 1277933 | Preparation | 0.22 | 0.66 | 2.98 |  |
| 5277 | Evasion | 0.00 | 0.71 | - | ours-only |
| 1784 | Stealth | 0.67 | 0.00 | 0.00 | never cast |
| 5938 | Shiv | 0.44 | 0.00 | 0.00 | never cast |
| 6770 | Sap | 0.44 | 0.00 | 0.00 | never cast |
| 408 | Kidney Shot | 0.22 | 0.00 | 0.00 | never cast |
| 315496 | Slice and Dice | 0.22 | 0.00 | 0.00 | never cast |
| 2094 | Blind | 0.00 | 0.04 | - | ours-only |

### Warrior-Arms: casts per minute (reference 4.5 min; ours 22.7 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 845 | Cleave | 12.0 | 6.75 | 0.56 |  |
| 281000 | Execute | 12.2 | 4.59 | 0.38 |  |
| 7384 | Overpower | 8.00 | 3.05 | 0.38 |  |
| 12294 | Mortal Strike | 9.78 | 0.57 | 0.06 |  |
| 167105 | Colossus Smash | 1.33 | 1.94 | 1.46 |  |
| 6552 | Pummel | 2.44 | 0.62 | 0.25 |  |
| 260708 | Sweeping Strikes | 1.78 | 0.97 | 0.55 |  |
| 446035 | Bladestorm | 1.56 | 1.10 | 0.71 |  |
| 107574 | Avatar | 0.67 | 1.32 | 1.99 |  |
| 23920 | Spell Reflection | 1.56 | 0.40 | 0.26 |  |
| 126664 | Charge | 0.22 | 1.50 | 6.75 |  |
| 386208 | Defensive Stance | 0.67 | 0.79 | 1.19 |  |
| 386164 | Battle Stance | 0.67 | 0.79 | 1.19 |  |
| 1295132 | Liquid Luster | 0.22 | 1.06 | 4.77 |  |
| 52174 | Heroic Leap | 0.44 | 0.71 | 1.59 |  |
| 118038 | Die by the Sword | 0.44 | 0.62 | 1.39 |  |
| 202168 | Impending Victory | 0.22 | 0.66 | 2.98 |  |
| 97462 | Rallying Cry | 0.22 | 0.62 | 2.78 |  |
| 1269383 | Heroic Strike | 0.44 | 0.09 | 0.20 |  |
| 1464 | Slam | 0.44 | 0.00 | 0.00 | never cast |
| 107570 | Storm Bolt | 0.22 | 0.13 | 0.60 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.00 | 0.00 | never cast |
| 100 | Charge | 0.22 | 0.00 | 0.00 | never cast |
| 46968 | Shockwave | 0.00 | 0.13 | - | ours-only |
| 6673 | Battle Shout | 0.00 | 0.09 | - | ours-only |


