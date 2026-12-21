# mplus-compare: Rq8vjW6TXLaMwYPA#1 against final

Command: `mplus-compare all --ref 26582959 --ours /home/accoleon/wowmidnight-runtime/scratch/i1903co/final.sqlite:8 --level 24 --out stacks/active/i1903co/tree/docs/evidence/i1903co/after/report`

## Largest gaps

Ranked by the shortfall |1 - ours/reference| times the reference value's share of its table (a term where ours is ahead is not listed).

| # | section | what | reference | ours | ratio | weight | source |
|---|---|---|---|---|---|---|---|
| 1 | tank-gather | tank mitigation/control casts /s in the gather | 0.14 | 0.23 | 1.69 | 1.00 | tank-gather category table |
| 2 | gather | Druid-Feral stack damage /s | 2.55M | 641.3k | 0.25 | 0.36 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 3 | census | Druid-Feral Swipe cpm | 14.0 | 2.75 | 0.20 | 0.28 | census |
| 4 | census | Warrior-Arms Mortal Strike cpm | 9.78 | 1.14 | 0.12 | 0.17 | census |
| 5 | kicks | Earthwhisper Tender interrupted share | 0.83 | 0.71 | 0.86 | 1.00 | kicks table |
| 6 | tank-gather | tank walk speed | 11.8 | 10.2 | 0.86 | 1.00 | tank-gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 7 | audit | Shaman-Restoration Acid Rain /cs | 61.7k | 51.7k | 0.84 | 0.81 | audit ability table |
| 8 | census | Warrior-Arms Execute cpm | 12.2 | 5.21 | 0.43 | 0.22 | census |
| 9 | audit | Druid-Feral damage per in-combat second | 1.23M | 848.3k | 0.69 | 0.36 | audit: fight 0-270.003 s |
| 10 | census | Druid-Feral Ferocious Bite cpm | 8.00 | 2.75 | 0.34 | 0.16 | census |
| 11 | census | Druid-Feral Rake cpm | 6.89 | 1.75 | 0.25 | 0.14 | census |
| 12 | census | Monk-Brewmaster Tiger Palm cpm | 8.89 | 2.42 | 0.27 | 0.13 | census |
| 13 | gather | Rogue-Outlaw stack damage /s | 1.85M | 1.16M | 0.63 | 0.26 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 14 | census | Rogue-Outlaw Sinister Strike cpm | 9.78 | 3.17 | 0.32 | 0.14 | census |
| 15 | census | Rogue-Outlaw Blade Flurry cpm | 6.44 | 0.00 | 0.00 | 0.09 | census |
| 16 | census | Shaman-Restoration Healing Wave cpm | 7.33 | 3.84 | 0.52 | 0.19 | census |
| 17 | census | Rogue-Outlaw Between the Eyes cpm | 9.56 | 3.41 | 0.36 | 0.14 | census |
| 18 | census | Shaman-Restoration Chain Heal cpm | 6.67 | 3.65 | 0.55 | 0.17 | census |
| 19 | census | Monk-Brewmaster Breath of Fire cpm | 9.33 | 4.36 | 0.47 | 0.14 | census |
| 20 | audit | Druid-Feral Rip /cs | 292.9k | 203.5k | 0.69 | 0.24 | audit ability table |
| 21 | census | Druid-Feral Primal Wrath cpm | 5.11 | 1.56 | 0.31 | 0.10 | census |
| 22 | census | Druid-Feral Ravage cpm | 4.89 | 1.42 | 0.29 | 0.10 | census |
| 23 | census | Warrior-Arms Overpower cpm | 8.00 | 4.26 | 0.53 | 0.14 | census |
| 24 | census | Warrior-Arms Cleave cpm | 12.0 | 8.29 | 0.69 | 0.21 | census |
| 25 | census | Rogue-Outlaw Dispatch cpm | 8.00 | 3.51 | 0.44 | 0.11 | census |

## Damage per in-combat second per spec and ability

- source: reference Rq8vjW6TXLaMwYPA#1 DamageDone/Friendlies and Casts/Friendlies events, fight 0-270.003 s
- source: ours final runs 8: Combat.damage.done (target_entry > 0), Combat.rotation.cast_verified / cast_unverified (not-cast reasons out), Combat.heal.cast of unverified spells; 18 parties, window run
- source: in-combat seconds: a player's damage and cast times merged where <= 5 s apart, +1 s per interval (both sides)
- headline: party ratio **1.01**; Monk-Brewmaster ratio **0.98**; Shaman-Restoration ratio **0.91**; Druid-Feral ratio **0.69**; Rogue-Outlaw ratio **0.96**; Warrior-Arms ratio **1.52**

### Per spec, reference against ours pooled over the parties

Source: tgt/s = distinct hostile targets damaged per 1-s bin with damage; 7+ tgt = only the 1-s bins with 7 or more targets

| spec | ref dmg | ref cs | ref /cs | ours dmg/party | ours cs/party | ours /cs | ratio /cs | tgt/s ref | tgt/s ours | ref /s 7+ tgt | ours /s 7+ tgt | ratio 7+ tgt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | 101192257 | 248.2 | 407.8k | 20.56M | 51.6 | 398.5k | 0.98 | 9.71 | 10.3 | 510.7k | 581.6k | 1.14 |
| Shaman-Restoration | 17518156 | 229.5 | 76.3k | 3.70M | 53.5 | 69.1k | 0.91 | 5.60 | 4.76 | 234.2k | 245.1k | 1.05 |
| Druid-Feral | 254885533 | 207.6 | 1.23M | 25.74M | 30.3 | 848.3k | 0.69 | 10.0 | 8.44 | 1.51M | 1.64M | 1.08 |
| Rogue-Outlaw | 188189442 | 236.9 | 794.2k | 27.86M | 36.7 | 759.5k | 0.96 | 9.06 | 9.09 | 1.04M | 1.30M | 1.25 |
| Warrior-Arms | 204436905 | 219.9 | 929.7k | 49.72M | 35.3 | 1.41M | 1.52 | 9.78 | 11.5 | 1.15M | 1.93M | 1.68 |
| party (sum of /cs) | - | - | 3.44M | - | - | 3.48M | 1.01 | - | - | - | - | - |

### Per party: damage per in-combat second, sum of the matched specs

| party | window s | ends | sum /cs | of ref | Brewma | Restor | Feral | Outlaw | Arms |
|---|---|---|---|---|---|---|---|---|---|
| final run 8 qc | 68.5 | key start to first wipe | 5.42M | 1.58 | 523.3k | 82.6k | 2.18M | 999.2k | 1.63M |
| final run 8 ra | 99.6 | key start to first wipe | 4.81M | 1.40 | 498.3k | 107.3k | 1.43M | 990.9k | 1.78M |
| final run 8 re | 89.4 | key start to first wipe | 4.67M | 1.36 | 465.6k | 67.6k | 1.34M | 1.04M | 1.77M |
| final run 8 qa | 94.9 | key start to first wipe | 4.54M | 1.32 | 523.4k | 87.0k | 1.50M | 590.4k | 1.85M |
| final run 8 rh | 84.7 | key start to first wipe | 4.47M | 1.30 | 545.8k | 71.6k | 873.4k | 876.2k | 2.11M |
| final run 8 qf | 65.3 | key start to first wipe | 3.66M | 1.06 | 386.0k | 76.5k | 860.3k | 853.1k | 1.48M |
| final run 8 qi | 73.7 | key start to first wipe | 3.62M | 1.05 | 409.4k | 84.3k | 822.5k | 1.04M | 1.26M |
| final run 8 qg | 75.3 | key start to first wipe | 3.25M | 0.95 | 314.8k | 82.1k | 819.2k | 831.5k | 1.20M |
| final run 8 ri | 77.7 | key start to first wipe | 3.14M | 0.92 | 510.4k | 90.5k | 81.9k | 849.0k | 1.61M |
| final run 8 rb | 67.2 | key start to first wipe | 2.88M | 0.84 | 386.8k | 53.5k | 39.9k | 1.15M | 1.25M |
| final run 8 qb | 84.9 | key start to first wipe | 2.74M | 0.80 | 423.9k | 102.8k | 175.3k | 755.2k | 1.28M |
| final run 8 rc | 66.8 | key start to first wipe | 2.29M | 0.67 | 378.6k | 35.5k | 51.8k | 387.4k | 1.44M |
| final run 8 rd | 65.0 | key start to first wipe | 2.27M | 0.66 | 247.4k | 82.1k | 916.6k | 135.1k | 888.9k |
| final run 8 qd | 52.4 | key start to first wipe | 1.89M | 0.55 | 300.2k | 15.3k | 36.0k | 506.8k | 1.03M |
| final run 8 qe | 50.6 | key start to first wipe | 1.39M | 0.40 | 223.1k | 25.3k | 22.7k | 436.9k | 679.2k |
| final run 8 rg | 55.3 | key start to first wipe | 769.9k | 0.22 | 236.8k | 5933.8 | 184.9k | 127.9k | 214.4k |
| final run 8 qh | 47.5 | key start to first wipe | 491.1k | 0.14 | 69.7k | 9276.2 | 113.7k | 74.0k | 224.4k |
| final run 8 rf | 48.0 | key start to first wipe | 367.4k | 0.11 | 46.9k | 24.8k | 125.0k | 24.2k | 146.5k |

### Monk-Brewmaster: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1271011 | Harmonic Surge | 0.00 | - | 15.5 | 38.4k | 47.5 | 63.1k | 0.00 | - | 12.4 | 63.4k | 49.5k | 0.78 | 13.7k |  |
| 196733 | Special Delivery | 0.00 | - | 7.27 | 13.1k | 43.9 | 29.6k | 0.00 | - | 16.1 | 14.2k | 64.3k | 2.17 | -34.7k |  |
| 452333 | Overwhelming Force | 0.00 | - | 13.1 | 18.8k | 0.00 | 53.3k | 0.00 | - | 9.35 | 16.0k | 37.3k | 0.70 | 16.0k |  |
| 121253 | Keg Smash | 11.4 | 8.98 | 8.13 | 19.5k | 39.8 | 33.2k | 10.3 | 9.56 | 7.85 | 19.0k | 31.3k | 0.94 | 1856.0 |  |
| 1265133 | Empty Barrel | 0.00 | - | 4.74 | 57.1k | 48.8 | 19.3k | 0.00 | - | 6.94 | 59.3k | 27.6k | 1.43 | -8325.0 |  |
| 1301418 | Aflame | 0.00 | - | 7.14 | 3276.2 | 43.1 | 29.1k | 0.00 | - | 4.19 | 3252.0 | 16.7k | 0.57 | 12.4k | low |
| 100780 | Tiger Palm | 9.67 | 1.00 | 7.19 | 181.9k | 35.0 | 29.3k | 3.29 | 1.02 | 3.05 | 217.0k | 12.1k | 0.41 | 17.2k | low |
| 205523 | Blackout Kick | 10.4 | 2.84 | 5.52 | 45.8k | 40.2 | 22.5k | 7.36 | 2.88 | 4.62 | 52.2k | 18.4k | 0.82 | 4084.3 |  |
| 450763 | Aspect of Harmony | 0.00 | - | 3.43 | 3228.5 | 0.00 | 14.0k | 0.00 | - | 6.52 | 4210.8 | 26.0k | 1.86 | -12.0k |  |
| 1292919 | Coalescence | 0.00 | - | 5.39 | 2983.6 | 0.00 | 22.0k | 0.00 | - | 3.71 | 2725.9 | 14.8k | 0.67 | 7220.5 |  |
| 148135 | Chi Burst | 0.00 | 10.5 | 5.01 | 80.5k | 42.9 | 20.4k | 0.00 | 9.22 | 3.51 | 61.3k | 14.0k | 0.69 | 6431.4 |  |
| 115181 | Breath of Fire | 10.2 | 9.29 | 4.50 | 11.7k | 44.4 | 18.3k | 5.94 | 13.9 | 3.31 | 9575.0 | 13.2k | 0.72 | 5146.2 |  |
| 387621 | Dragonfire Brew | 0.00 | - | 3.90 | 5330.1 | 45.0 | 15.9k | 0.00 | - | 2.77 | 5163.1 | 11.0k | 0.69 | 4849.8 |  |
| 107270 | Spinning Crane Kick | 0.00 | 19.0 | 0.04 | 2312.0 | 63.2 | 177.0 | 0.00 | 45.9 | 4.90 | 5488.9 | 19.5k | 110.4 | -19.4k |  |
| 227291 | [pet] Stomp | 0.00 | - | 2.39 | 18.2k | 45.1 | 9761.6 | 0.00 | - | 2.42 | 17.0k | 9659.5 | 0.99 | 102.1 |  |
| 1301619 | Fiery Shrapnel | 0.00 | - | 1.27 | 3194.1 | 45.4 | 5161.4 | 0.00 | - | 2.40 | 7962.8 | 9557.9 | 1.85 | -4396.6 |  |
| 123725 | Breath of Fire | 0.00 | 22.0 | 1.52 | 1660.0 | 44.2 | 6194.3 | 0.00 | 33.3 | 1.20 | 1451.6 | 4789.6 | 0.77 | 1404.7 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.64 | 7956.6 | 40.7 | 2597.1 | 0.00 | - | 2.01 | 10.3k | 7996.4 | 3.08 | -5399.3 |  |
| 0 | Melee | 0.00 | - | 1.11 | 14.8k | 42.1 | 4544.8 | 0.00 | - | 0.95 | 15.3k | 3796.1 | 0.84 | 748.7 |  |
| 322109 | Touch of Death | 0.48 | 1.00 | 1.71 | 865.0k | 0.00 | 6971.4 | - | - | - | - | - | 0.00 | 6971.4 | MISSING |
| 0 | [pet] Melee | 0.00 | - | 0.10 | 3450.1 | 43.3 | 417.1 | 0.00 | - | 0.65 | 15.8k | 2606.5 | 6.25 | -2189.4 |  |
| 1305374 | Devour Morsel | 0.00 | - | 0.22 | 15.6k | 42.9 | 880.6 | 0.00 | - | 0.50 | 18.5k | 1990.6 | 2.26 | -1109.9 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.16 | 6293.5 | 0.00 | 659.4 | 0.00 | - | 0.38 | 9196.1 | 1514.7 | 2.30 | -855.3 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.07 | 392.9 | 0.00 | 280.3 | 0.00 | - | 0.11 | 398.2 | 448.3 | 1.60 | -168.1 |  |
| 450820 | Purified Spirit | - | - | - | - | - | - | 0.00 | - | 0.07 | 5914.2 | 280.1 | - | -280.1 | ours-only |
| 116844 | Ring of Peace | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 123986 | Chi Burst | 1.45 | 0.00 | 0.00 | - | - | 0.00 | 1.49 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 1.45 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 119381 | Leg Sweep | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 1.10 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1241059 | Celestial Infusion | 2.90 | 0.00 | 0.00 | - | - | 0.00 | 4.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 119582 | Purifying Brew | 9.91 | 0.00 | 0.00 | - | - | 0.00 | 17.1 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322101 | Expel Harm | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.52 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 115399 | Black Ox Brew | 0.97 | 0.00 | 0.00 | - | - | 0.00 | 2.00 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1236616 | Light's Potential | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115078 | Paralysis | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 116841 | Tiger's Lust | 0.73 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115546 | Provoke | 2.66 | 0.00 | 0.00 | - | - | 0.00 | 1.74 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 116705 | Spear Hand Strike | 2.42 | 0.00 | 0.00 | - | - | 0.00 | 1.74 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322729 | Spinning Crane Kick | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 4.65 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.97 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 109132 | Roll | 3.38 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115203 | Fortifying Brew | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 1.36 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Shaman-Restoration: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 378597 | Acid Rain | 0.00 | - | 80.8 | 22.5k | 40.7 | 61.7k | 0.00 | - | 74.8 | 25.9k | 51.7k | 0.84 | 10.0k |  |
| 188443 | Chain Lightning | 1.57 | 3.00 | 9.28 | 90.3k | 66.7 | 7083.4 | 1.93 | 2.87 | 10.9 | 81.7k | 7551.6 | 1.07 | -468.1 |  |
| 1310209 | Void Eruption | 0.00 | - | 6.22 | 5065.0 | 41.4 | 4744.8 | 0.00 | - | 10.4 | 6716.3 | 7189.4 | 1.52 | -2444.6 |  |
| 285452 | Lava Burst | 0.00 | 1.00 | 1.87 | 163.9k | 100.0 | 1428.6 | 0.00 | 0.86 | 1.09 | 121.0k | 753.9 | 0.53 | 674.8 | low |
| 188389 | Flame Shock | 0.52 | 8.50 | 0.55 | 5648.2 | 29.4 | 418.4 | 0.00 | 10.4 | 2.26 | 6858.7 | 1559.5 | 3.73 | -1141.2 |  |
| 188196 | Lightning Bolt | 0.52 | 1.00 | 1.20 | 104.8k | 50.0 | 913.7 | - | - | - | - | - | 0.00 | 913.7 | MISSING |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.03 | 5874.0 | 0.00 | 25.6 | 0.00 | - | 0.37 | 8453.9 | 254.5 | 9.95 | -228.9 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.01 | 367.0 | 0.00 | 9.59 | 0.00 | - | 0.13 | 401.0 | 91.2 | 9.50 | -81.6 |  |
| 0 | Melee | - | - | - | - | - | - | 0.00 | - | 0.01 | 489.3 | 5.59 | - | -5.59 | ours-only |
| 470411 | Flame Shock | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.31 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239001 | Gather Berries | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1064 | Chain Heal | 8.10 | 0.00 | 0.00 | - | - | 0.00 | 4.80 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 462854 | Skyfury | - | - | - | - | - | - | 0.44 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 98008 | Spirit Link Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 1.00 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108271 | Astral Shift | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 1.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108280 | Healing Tide Totem | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77472 | Healing Wave | 8.63 | 0.00 | 0.00 | - | - | 0.00 | 5.05 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 8004 | Healing Surge | - | - | - | - | - | - | 4.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1267068 | Stormstream Totem | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.56 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77130 | Purify Spirit | 1.05 | 0.00 | 0.00 | - | - | 0.00 | 2.37 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192077 | Wind Rush Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 73685 | Unleash Life | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 2.49 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 378081 | Nature's Swiftness | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.18 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1295132 | Liquid Luster | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 51505 | Lava Burst | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.44 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 33697 | Blood Fury | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61295 | Riptide | 6.54 | 0.00 | 0.00 | - | - | 0.00 | 9.78 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 57994 | Wind Shear | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.81 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5394 | Healing Stream Totem | 2.88 | 0.00 | 0.00 | - | - | 0.00 | 4.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 444995 | Surging Totem | 2.09 | 0.00 | 0.00 | - | - | 0.00 | 1.50 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2645 | Ghost Wolf | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2825 | Bloodlust | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1239490 | Placing Offering | 1.31 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 108287 | Totemic Projection | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 1.50 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 52127 | Water Shield | - | - | - | - | - | - | 0.37 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 79206 | Spiritwalker's Grace | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.87 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 58875 | Spirit Walk | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1291894 | Soulcoiler Ritual Vessel | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Druid-Feral: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1079 | Rip | 0.00 | - | 23.9 | 34.1k | 39.7 | 292.9k | 0.55 | 555.2 | 24.0 | 40.0k | 203.5k | 0.69 | 89.4k |  |
| 391710 | Rampant Ferocity | 0.00 | - | 15.1 | 60.4k | 45.5 | 184.8k | 0.00 | - | 16.2 | 65.1k | 137.4k | 0.74 | 47.3k |  |
| 1244079 | Frantic Frenzy | 0.00 | 153.8 | 9.66 | 40.1k | 37.7 | 118.6k | 0.00 | 151.2 | 12.2 | 46.6k | 103.2k | 0.87 | 15.4k |  |
| 441812 | Dreadful Wound | 0.00 | - | 9.58 | 30.0k | 45.5 | 117.6k | 0.00 | - | 7.55 | 34.7k | 64.1k | 0.54 | 53.5k | low |
| 441591 | Ravage | 6.36 | 11.0 | 6.28 | 65.8k | 37.9 | 77.0k | 3.30 | 13.8 | 7.11 | 79.8k | 60.3k | 0.78 | 16.7k |  |
| 1263908 | Unseen Swipe | 0.00 | - | 6.42 | 23.7k | 43.0 | 78.8k | 0.00 | - | 6.59 | 25.1k | 55.9k | 0.71 | 22.9k |  |
| 391356 | Tear | 0.00 | - | 5.64 | 16.6k | 38.8 | 69.2k | 0.00 | - | 7.71 | 43.4k | 65.4k | 0.94 | 3818.0 |  |
| 106785 | Swipe | 18.2 | 9.38 | 6.66 | 28.7k | 76.1 | 81.7k | 6.37 | 7.84 | 2.84 | 28.9k | 24.1k | 0.29 | 57.7k | low |
| 285381 | Primal Wrath | 6.65 | 10.3 | 4.26 | 45.6k | 43.7 | 52.3k | 3.63 | 10.6 | 4.57 | 60.3k | 38.8k | 0.74 | 13.6k |  |
| 155722 | Rake | 0.00 | 13.1 | 5.20 | 32.6k | 47.4 | 63.9k | 0.00 | 8.95 | 2.35 | 32.9k | 19.9k | 0.31 | 43.9k | low |
| 22568 | Ferocious Bite | 10.4 | 1.00 | 3.23 | 228.5k | 38.9 | 39.6k | 6.37 | 1.02 | 3.11 | 243.8k | 26.3k | 0.66 | 13.3k |  |
| 0 | Melee | 0.00 | - | 1.35 | 12.5k | 44.6 | 16.6k | 0.00 | - | 1.21 | 14.3k | 10.3k | 0.62 | 6296.0 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.96 | 9825.5 | 44.8 | 11.7k | 0.00 | - | 1.22 | 11.7k | 10.3k | 0.88 | 1412.7 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.56 | 7064.1 | 37.8 | 6838.5 | 0.00 | - | 1.71 | 8902.5 | 14.5k | 2.13 | -7700.2 |  |
| 1822 | Rake | 8.96 | 2.00 | 0.85 | 34.8k | 51.6 | 10.4k | 4.06 | 1.00 | 0.39 | 48.6k | 3292.3 | 0.32 | 7098.1 | low |
| 1305374 | Devour Morsel | 0.00 | - | 0.12 | 20.4k | 53.3 | 1473.0 | 0.00 | - | 0.43 | 21.8k | 3630.6 | 2.46 | -2157.5 |  |
| 1271636 | Twin Claw | 0.00 | - | 0.14 | 40.4k | 44.4 | 1751.3 | 0.00 | - | 0.19 | 48.0k | 1581.8 | 0.90 | 169.5 |  |
| 5221 | Shred | - | - | - | - | - | - | 3.52 | 1.00 | 0.32 | 46.7k | 2734.1 | - | -2734.1 | ours-only |
| 1271863 | Unseen Slash | 0.00 | - | 0.07 | 27.1k | 28.6 | 912.5 | 0.00 | - | 0.16 | 35.9k | 1316.3 | 1.44 | -403.9 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.07 | 6104.0 | 0.00 | 882.0 | 0.00 | - | 0.14 | 7161.6 | 1153.8 | 1.31 | -271.9 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.03 | 381.0 | 0.00 | 372.5 | 0.00 | - | 0.04 | 398.6 | 370.8 | 1.00 | 1.75 |  |
| 1263890 | Unseen Slash | 0.00 | - | 0.02 | 13.9k | 66.7 | 201.2 | 0.00 | - | 0.02 | 13.6k | 174.9 | 0.87 | 26.3 |  |
| 768 | Cat Form | - | - | - | - | - | - | 4.17 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1271538 | Burn Incense | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 58984 | Shadowmeld | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 102547 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.54 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 252216 | Tiger Dash | 0.87 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61336 | Survival Instincts | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 1.43 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5487 | Bear Form | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 99 | Incapacitating Roar | 0.29 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5215 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 106839 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | 1.32 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22812 | Barkskin | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.32 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77764 | Stampeding Roar | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 102543 | Incarnation: Avatar of Ashamane | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.54 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2908 | Soothe | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 93985 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 22842 | Frenzied Regeneration | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1126 | Mark of the Wild | - | - | - | - | - | - | 0.66 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1243807 | Frantic Frenzy | 1.16 | 0.00 | 0.00 | - | - | 0.00 | 0.88 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239490 | Placing Offering | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5217 | Tiger's Fury | 1.73 | 0.00 | 0.00 | - | - | 0.00 | 1.98 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1236994 | Potion of Recklessness | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2782 | Remove Corruption | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 3.19 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Rogue-Outlaw: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 22482 | Blade Flurry | 0.00 | 117.0 | 56.1 | 15.6k | 0.00 | 445.4k | 0.00 | 275.2 | 59.4 | 19.3k | 450.8k | 1.01 | -5351.1 |  |
| 271881 | Blade Rush | 0.00 | 10.5 | 8.78 | 83.0k | 48.2 | 69.7k | 0.00 | 12.0 | 6.71 | 65.5k | 51.0k | 0.73 | 18.7k |  |
| 429951 | Blade Flurry | 0.00 | 3.74 | 6.36 | 55.1k | 48.8 | 50.5k | 0.00 | 5.23 | 3.28 | 56.2k | 24.9k | 0.49 | 25.6k | low |
| 0 | Melee | 0.00 | - | 3.21 | 10.7k | 45.4 | 25.5k | 0.00 | - | 3.70 | 16.6k | 28.1k | 1.10 | -2633.5 |  |
| 86392 | Main Gauche | 0.00 | - | 3.25 | 35.0k | 44.6 | 25.8k | 0.00 | - | 3.60 | 36.4k | 27.3k | 1.06 | -1481.9 |  |
| 315585 | Instant Poison | 0.00 | - | 3.25 | 2442.4 | 47.3 | 25.8k | 0.00 | - | 2.30 | 2029.4 | 17.4k | 0.67 | 8402.2 |  |
| 315341 | Between the Eyes | 10.9 | 1.00 | 3.23 | 141.4k | 53.5 | 25.7k | 6.54 | 1.00 | 2.00 | 139.2k | 15.2k | 0.59 | 10.5k | low |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.52 | 143.5k | 54.5 | 20.0k | 0.00 | - | 2.74 | 138.9k | 20.8k | 1.04 | -838.9 |  |
| 57842 | Killing Spree | 0.00 | 7.83 | 1.80 | 71.9k | 44.7 | 14.3k | 0.00 | 7.46 | 2.10 | 50.4k | 16.0k | 1.12 | -1697.3 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.61 | 5523.7 | 52.9 | 12.8k | 0.00 | - | 2.28 | 6352.2 | 17.3k | 1.35 | -4492.4 |  |
| 57841 | Killing Spree | 0.00 | 8.00 | 1.73 | 67.9k | 35.4 | 13.7k | 0.00 | 7.46 | 2.14 | 51.3k | 16.2k | 1.18 | -2473.6 |  |
| 1310209 | Void Eruption | 0.00 | - | 1.05 | 9544.6 | 52.4 | 8378.7 | 0.00 | - | 2.83 | 12.0k | 21.5k | 2.56 | -13.1k |  |
| 2098 | Dispatch | 9.12 | 1.00 | 1.97 | 102.7k | 52.8 | 15.6k | 6.72 | 1.01 | 1.79 | 119.9k | 13.6k | 0.87 | 1993.7 |  |
| 185763 | Pistol Shot | 14.2 | 1.00 | 0.95 | 31.8k | 69.6 | 7514.2 | 4.82 | 3.79 | 1.21 | 30.2k | 9185.4 | 1.22 | -1671.2 |  |
| 441144 | Unseen Blade | 0.00 | - | 0.97 | 47.9k | 36.8 | 7688.4 | 0.00 | - | 0.83 | 49.4k | 6278.0 | 0.82 | 1410.4 |  |
| 1265918 | Scoundrel Strike | 0.00 | - | 0.91 | 39.6k | 51.2 | 7192.5 | 0.00 | - | 0.75 | 43.7k | 5697.2 | 0.79 | 1495.3 |  |
| 1305395 | Breath of Corruption | 0.00 | - | 0.38 | 34.1k | 47.6 | 3024.1 | 0.00 | - | 0.54 | 42.3k | 4100.9 | 1.36 | -1076.7 |  |
| 1306635 | Venomfang | 0.00 | - | 0.32 | 2368.8 | 46.3 | 2569.3 | 0.00 | - | 0.54 | 3613.9 | 4131.7 | 1.61 | -1562.4 |  |
| 193315 | Sinister Strike | 11.1 | 1.00 | 0.49 | 20.8k | 40.9 | 3858.8 | 6.09 | 1.00 | 0.31 | 22.9k | 2326.6 | 0.60 | 1532.2 |  |
| 462240 | Dispatch (Coup de Grace) | 0.00 | - | 0.38 | 78.7k | 33.3 | 2988.4 | 0.00 | - | 0.22 | 112.8k | 1708.3 | 0.57 | 1280.1 | low |
| 197834 | Sinister Strike | 0.00 | 0.43 | 0.19 | 18.7k | 31.6 | 1500.1 | 0.00 | 0.88 | 0.28 | 23.4k | 2088.8 | 1.39 | -588.7 |  |
| 462239 | Dispatch (Coup de Grace) | 0.00 | - | 0.22 | 46.4k | 44.4 | 1764.1 | 0.00 | - | 0.13 | 61.5k | 1024.6 | 0.58 | 739.5 | low |
| 462140 | Dispatch (Coup de Grace) | 0.00 | - | 0.20 | 42.2k | 33.3 | 1602.3 | 0.00 | - | 0.13 | 53.0k | 963.1 | 0.60 | 639.2 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5969.0 | 0.00 | 831.3 | 0.00 | - | 0.19 | 8656.2 | 1428.8 | 1.72 | -597.4 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.05 | 373.5 | 0.00 | 357.8 | 0.00 | - | 0.05 | 399.7 | 395.8 | 1.11 | -38.0 |  |
| 5938 | Shiv | 0.51 | 1.00 | 0.01 | 8743.0 | 50.0 | 73.8 | - | - | - | - | - | 0.00 | 73.8 | MISSING |
| 51690 | Killing Spree | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 2.54 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5277 | Evasion | - | - | - | - | - | - | 1.64 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13877 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | 5.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1966 | Feint | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 3.54 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2094 | Blind | - | - | - | - | - | - | 0.18 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13750 | Adrenaline Rush | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 2.63 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1766 | Kick | 2.53 | 0.00 | 0.00 | - | - | 0.00 | 1.64 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1784 | Stealth | 0.76 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2983 | Sprint | 3.80 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1277933 | Preparation | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 1.36 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 408 | Kidney Shot | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 31224 | Cloak of Shadows | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 1.64 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 315496 | Slice and Dice | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 195457 | Grappling Hook | 1.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 381989 | Keep It Rolling | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.27 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6770 | Sap | 0.51 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 426586 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1214909 | Roll the Bones | 1.01 | 0.00 | 0.00 | - | - | 0.00 | 2.63 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 271877 | Blade Rush | 4.81 | 0.00 | 0.00 | - | - | 0.00 | 3.91 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 441776 | Coup de Grace | 2.28 | 0.00 | 0.00 | - | - | 0.00 | 1.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1224098 | Tricks of the Trade | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.82 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Warrior-Arms: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 446005 | Reap the Storm | 0.00 | - | 19.8 | 81.1k | 43.8 | 184.5k | 0.00 | - | 21.8 | 140.3k | 306.6k | 1.66 | -122.1k |  |
| 50622 | Bladestorm | 0.00 | 123.1 | 14.2 | 33.6k | 44.0 | 131.8k | 0.00 | 165.4 | 23.5 | 47.1k | 331.2k | 2.51 | -199.3k |  |
| 845 | Cleave | 14.7 | 10.2 | 13.0 | 48.4k | 45.8 | 121.0k | 16.5 | 12.3 | 12.8 | 53.6k | 181.0k | 1.50 | -60.0k |  |
| 315961 | Dreadnaught | 0.00 | - | 9.89 | 34.6k | 57.7 | 91.9k | 0.00 | - | 9.20 | 66.9k | 129.7k | 1.41 | -37.8k |  |
| 260798 | Execute | 0.00 | 1.87 | 6.98 | 138.6k | 61.2 | 64.9k | 0.00 | 1.47 | 3.54 | 195.7k | 49.9k | 0.77 | 15.0k |  |
| 1300660 | Concussive Slam | 0.00 | - | 3.77 | 14.6k | 58.6 | 35.0k | 0.00 | - | 3.75 | 29.2k | 52.9k | 1.51 | -17.8k |  |
| 7384 | Overpower | 9.82 | 1.86 | 4.56 | 139.2k | 59.7 | 42.4k | 8.50 | 1.88 | 2.94 | 155.6k | 41.4k | 0.98 | 1006.4 |  |
| 12294 | Mortal Strike | 12.0 | 1.14 | 2.92 | 119.3k | 50.0 | 27.1k | 2.27 | 11.4 | 3.90 | 128.0k | 55.0k | 2.03 | -27.9k |  |
| 445579 | Slayer's Strike | 0.00 | - | 3.91 | 101.1k | 45.6 | 36.3k | 0.00 | - | 3.20 | 151.5k | 45.1k | 1.24 | -8782.7 |  |
| 388539 | Rend | 0.00 | - | 3.35 | 6856.6 | 47.5 | 31.1k | 0.00 | - | 3.48 | 8855.9 | 49.0k | 1.57 | -17.8k |  |
| 1464 | Slam | 0.55 | 31.5 | 2.63 | 85.2k | 49.2 | 24.4k | 0.38 | 51.5 | 2.93 | 127.1k | 41.2k | 1.69 | -16.8k |  |
| 167105 | Colossus Smash | 1.64 | 11.3 | 0.85 | 25.6k | 48.5 | 7902.8 | 5.29 | 14.9 | 3.62 | 38.9k | 51.0k | 6.46 | -43.1k |  |
| 1269383 | Heroic Strike | 0.55 | 21.5 | 4.17 | 198.0k | 62.8 | 38.7k | 0.66 | 1.14 | 0.11 | 121.7k | 1533.1 | 0.04 | 37.2k | low |
| 0 | Melee | 0.00 | - | 1.71 | 31.0k | 33.6 | 15.9k | 0.00 | - | 1.39 | 42.0k | 19.7k | 1.23 | -3728.1 |  |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.58 | 138.7k | 44.7 | 24.0k | 0.00 | - | 0.80 | 90.2k | 11.2k | 0.47 | 12.8k | low |
| 262115 | Deep Wounds | 0.00 | - | 2.44 | 7575.3 | 43.9 | 22.7k | 0.00 | - | 0.85 | 8939.4 | 11.9k | 0.52 | 10.8k | low |
| 1310209 | Void Eruption | 0.00 | - | 0.94 | 7232.1 | 41.7 | 8748.4 | 0.00 | - | 0.78 | 9025.8 | 11.0k | 1.26 | -2268.1 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.82 | 10.2k | 43.4 | 7669.5 | 0.00 | - | 0.63 | 12.0k | 8847.7 | 1.15 | -1178.2 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.03 | 4400.9 | 42.3 | 9546.5 | 0.00 | - | 0.46 | 4626.9 | 6463.5 | 0.68 | 3082.9 |  |
| 1306635 | Venomfang | 0.00 | - | 0.27 | 1900.7 | 40.0 | 2506.6 | 0.00 | - | 0.16 | 2255.2 | 2273.1 | 0.91 | 233.5 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5851.8 | 0.00 | 904.8 | 0.00 | - | 0.09 | 7230.7 | 1264.0 | 1.40 | -359.2 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.04 | 365.1 | 0.00 | 368.6 | 0.00 | - | 0.03 | 415.5 | 433.2 | 1.18 | -64.6 |  |
| 202168 | Impending Victory | 0.27 | 1.00 | 0.00 | 3995.0 | 0.00 | 18.2 | 1.23 | 2.00 | 0.03 | 9585.3 | 392.5 | 21.6 | -374.3 |  |
| 52174 | Heroic Leap | 0.55 | 4.00 | 0.01 | 1387.0 | 12.5 | 50.5 | 0.00 | - | 0.02 | 3845.7 | 266.5 | 5.28 | -216.0 |  |
| 126664 | Charge | 0.27 | 1.00 | 0.00 | 1045.0 | 0.00 | 4.75 | 0.00 | 21.0 | 0.00 | 2126.2 | 70.3 | 14.8 | -65.6 |  |
| 107570 | Storm Bolt | 0.27 | 1.00 | 0.00 | 4011.0 | 100.0 | 18.2 | 0.09 | 1.00 | 0.00 | 2452.0 | 3.86 | 0.21 | 14.4 | low |
| 97462 | Rallying Cry | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 1.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 100 | Charge | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 281000 | Execute | 15.0 | 0.00 | 0.00 | - | - | 0.00 | 10.4 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 107574 | Avatar | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 2.83 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 118038 | Die by the Sword | 0.55 | 0.00 | 0.00 | - | - | 0.00 | 1.51 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 260708 | Sweeping Strikes | 2.18 | 0.00 | 0.00 | - | - | 0.00 | 2.46 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386208 | Defensive Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.70 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 446035 | Bladestorm | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 2.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386164 | Battle Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.61 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6552 | Pummel | 3.00 | 0.00 | 0.00 | - | - | 0.00 | 1.70 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 23920 | Spell Reflection | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 1.23 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6673 | Battle Shout | - | - | - | - | - | - | 0.57 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295132 | Liquid Luster | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |


## Tank survival: damage taken, avoidance, absorbs, the deferred-damage pool, healing received

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster (actor 1): DamageTaken/Friendlies and Healing/Friendlies events, gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours final runs 8: the Monk-Brewmaster tank's Combat.damage.taken and Combat.damage.stagger_cleared, the members' Combat.heal.done on the tank; 14 parties, gather:1: stand -3 s to +29 s, cut at the tank's death; rates per alive second pooled over the parties
- source: units: after armor and damage-taken modifiers, before absorbs (Warcraft Logs amount + absorbed, ours `original`); pool = Stagger (absorb 115069, tick 124255); the reference's cleared amount = absorbed into the pool - ticks - the pool's change (pool = tick x 20), ours the stagger_cleared rows of a spell
- headline: effective loss ref /s **155.5k**; effective loss ours /s **272.6k**; cleared share ref **0.76**; cleared share ours **0.63**

### Monk-Brewmaster: per second of the window (reference 32 s; ours 422 tank-alive s over 14 parties)

| term | reference | ours | ratio |
|---|---|---|---|
| effective health loss /s (health lost + pool growth - healing) | 155.5k | 272.6k | 1.75 |
| health removed /s (pool ticks included) | 420.9k | 362.2k | 0.86 |
| Stagger ticks /s | 161.1k | 95.1k | 0.59 |
| absorbed into Stagger /s | 1.21M | 994.4k | 0.82 |
| Stagger cleared /s | 913.3k | 624.5k | 0.68 |
| Stagger cleared share | 0.76 | 0.63 | 0.83 |
| incoming after mitigation /s | 1.56M | 1.41M | 0.90 |
| healing received /s (effective) | 397.7k | 364.4k | 0.92 |
| absorbs other than the pool /s | 143.5k | 84.7k | 0.59 |
| melee swings per s | 5.78 | 5.57 | 0.96 |
| share of swings avoided | 0.64 | 0.62 | 0.96 |

### Healing received by spell, per second

| spell | reference | ours |
|---|---|---|
| Gai Plin's Imperial Brew | 52.2k | 88.7k |
| Vital Flame | 71.2k | 55.8k |
| Celestial Fortune | 71.5k | 46.1k |
| Leech | 44.6k | 46.7k |
| Gift of the Ox | 37.2k | 37.4k |
| Refreshing Drink | 25.8k | 11.7k |
| Chain Heal | 16.2k | 17.9k |
| Concentrated Silvermoon Health Potion | 19.2k | 3034.5 |
| Riptide | 9478.9 | 8233.8 |
| Stormstream Totem | 8575.0 | 8017.3 |
| Healing Stream Totem | 10.3k | 5701.7 |
| Earth Shield | 8503.5 | 4866.5 |
| Healing Rain | 4787.9 | 5720.2 |
| Ancestral Awakening | 2225.7 | 4112.3 |
| Tidewaters | 3161.8 | 2636.9 |

### Absorbs other than the pool, per second

| spell | reference | ours |
|---|---|---|
| Celestial Infusion | 80.1k | 44.2k |
| Elixir of Determination | 40.2k | 28.5k |
| Soulcoil Barrier | 16.8k | 6226.0 |
| Yu'lon's Grace | 4638.2 | 5159.6 |
| Condensation | 1692.4 | 613.5 |

### Incoming damage by source creature and ability, per second

| source | ability | reference | ours |
|---|---|---|
| Thornclaw Gatherer / Melee | 587.3k | 506.2k |
| Territorial Matriarch / Melee | 409.2k | 313.3k |
| Keen-Eyed Striker / Melee | 245.8k | 221.1k |
| Spirit of Hunger / Melee | 182.9k | 51.2k |
| Curious Yearling / Melee | 45.7k | 148.8k |
| Earthwhisper Tender / Melee | 54.8k | 61.5k |
| Spirit of Hunger / Feast of Misery | 37.1k | 53.0k |
| Thornclaw Gatherer / Rotten Supplies | 0.00 | 19.0k |
| Keen-Eyed Striker / Razor Dive | 0.00 | 16.7k |
| Earthwhisper Tender / Earth Bolt | 0.00 | 10.4k |
| Thornclaw Gatherer / Rotten Ground | 0.00 | 4822.1 |

Note: ours: 119 of 894 landed swings came from behind the tank (`front` false)
Note: ours: the tank dies in 3 of 14 windows, 11.6-25.7 s after the stand

## Gather to stack: first damage from the stand, burst casts and their targets, compaction

- source: reference Rq8vjW6TXLaMwYPA#1: DamageDone/Friendlies and Casts/Friendlies events 10.3-61 s; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours final runs 8: Combat.damage.done and every cast row (rotation, heal, cooldown, kick, item, lust, the chain's draw / tag_cast / ring), each party's chain begin and stand rows (gather:1); 14 parties, each from the chain begin - 6 s to the party's next wipe or stand + 30 s
- source: creatures = distinct creatures the player damages in the 3 s after the cast; the new pack = creatures first hit from begin - 1 s that took no damage before the window
- headline: Brewmaster Keg Smash first after the stand / creatures **ref +0.1 s/13, ours +6.0 s/17.0**; Brewmaster Breath of Fire first after the stand / creatures **ref +3.8 s/16, ours +6.6 s/17**; Restoration Chain Heal first after the stand / creatures **ref +1.2 s/5, ours +7.8 s/11.0**; Feral Primal Wrath first after the stand / creatures **ref +5.4 s/17, ours +12.9 s/17.0**; Feral Frantic Frenzy first after the stand / creatures **ref +6.4 s/18, ours +17.0 s/16.5**; Feral Swipe first after the stand / creatures **ref +9.4 s/18, ours +7.0 s/16.0**; Feral Incarnation: Avatar of Ashamane first after the stand / creatures **ref +5.0 s/17, ours +12.2 s/17**; Feral Tiger's Fury first after the stand / creatures **ref +5.0 s/17, ours +12.3 s/17**; Outlaw Blade Flurry first after the stand / creatures **ref +5.9 s/17, ours +5.6 s/16**; Outlaw Killing Spree first after the stand / creatures **ref +2.3 s/12, ours +8.7 s/17.0**; Outlaw Blade Rush first after the stand / creatures **ref +6.7 s/17, ours +5.8 s/16**; Outlaw Adrenaline Rush first after the stand / creatures **ref +1.9 s/12, ours +0.9 s/16.0**; Arms Bladestorm first after the stand / creatures **ref +5.5 s/17, ours +7.5 s/16.0**; Arms Cleave first after the stand / creatures **ref +0.1 s/6, ours +1.2 s/17**; Arms Avatar first after the stand / creatures **ref +4.7 s/17, ours +5.8 s/16.0**; Arms Colossus Smash first after the stand / creatures **ref +4.7 s/17, ours +6.4 s/17**; Arms Sweeping Strikes first after the stand / creatures **ref +21.1 s/14, ours +1.6 s/13**

### First damage on the new pack (s from the stand) and damage per second in the gather and the stack

| spec | ref first | ref gather /s | ref stack /s | ours first (median) | ours earliest | ours gather /s (median) | ours stack /s (median) |
|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | -9.60 | 26.5k | 852.2k | -20.5 | -28.4 | 61.4k | 670.3k |
| Shaman-Restoration | 3.00 | 0.00 | 117.4k | -17.2 | -28.0 | 11.3k | 108.5k |
| Druid-Feral | 1.40 | 0.00 | 2.55M | -0.91 | -10.9 | 3440.6 | 641.3k |
| Rogue-Outlaw | -10.2 | 77.4k | 1.85M | -7.19 | -16.8 | 16.9k | 1.16M |
| Warrior-Arms | -4.00 | 4343.7 | 1.79M | -1.53 | -11.5 | 4310.3 | 1.76M |

### Burst and area casts around the stand: reference time/creatures, ours pooled

| spec | cast | ref (s from stand / creatures) | ref first after | ref creatures | ours before n | ours before creatures | ours after n | ours after creatures | ours first after (median per party) |
|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | Keg Smash | -10.1/3 -4.9/7 +0.1/13 +5.8/18 +10.6/18 +15.3/16 +19.3/15 +23.3/13 +28.1/14 | 0.10 | 13 | 59 | 4 | 58 | 17.0 | 5.97 |
| Monk-Brewmaster | Breath of Fire | -2.9/8 +3.8/16 +8.6/18 +13.3/18 +18.4/15 +21.4/14 +27.1/14 +29.1/14 | 3.80 | 16 | 5 | 9 | 59 | 17 | 6.61 |
| Monk-Brewmaster | Invoke Niuzao, the Black Ox | -0.9/8 | - | - | 0 | - | 28 | 15.0 | 1.44 |
| Shaman-Restoration | Chain Heal | +1.2/5 +2.4/7 +4.8/16 +14/17 +18.5/14 +20.2/14 +24.4/8 +28.8/0 | 1.20 | 5 | 8 | 1.00 | 50 | 11.0 | 7.83 |
| Druid-Feral | Primal Wrath | +5.4/17 +11.4/18 +21.4/14 | 5.40 | 17 | 0 | - | 20 | 17.0 | 12.9 |
| Druid-Feral | Frantic Frenzy | +6.4/18 | 6.40 | 18 | 0 | - | 6 | 16.5 | 17.0 |
| Druid-Feral | Swipe | +9.4/18 +16.4/16 +19.4/15 +22.4/14 +24.4/13 +27.4/14 +29.4/13 | 9.40 | 18 | 2 | 4.50 | 32 | 16.0 | 6.98 |
| Druid-Feral | Incarnation: Avatar of Ashamane | +5/17 | 5.00 | 17 | 0 | - | 21 | 17 | 12.2 |
| Druid-Feral | Tiger's Fury | +5/17 | 5.00 | 17 | 0 | - | 11 | 17 | 12.3 |
| Rogue-Outlaw | Blade Flurry | -2.7/10 +5.9/17 +9.9/14 +13.3/18 +19.3/14 +26/13 | 5.90 | 17 | 6 | 4.00 | 37 | 16 | 5.60 |
| Rogue-Outlaw | Killing Spree | +2.3/12 +16.5/15 | 2.30 | 12 | 2 | 16.0 | 50 | 17.0 | 8.73 |
| Rogue-Outlaw | Blade Rush | -0.7/11 +6.7/17 +14.1/18 +21.8/14 | 6.70 | 17 | 11 | 3 | 59 | 16 | 5.80 |
| Rogue-Outlaw | Adrenaline Rush | +1.9/12 +16.2/13 | 1.90 | 12 | 0 | - | 52 | 16.0 | 0.87 |
| Warrior-Arms | Bladestorm | +5.5/17 +15.8/16 | 5.50 | 17 | 0 | - | 44 | 16.0 | 7.45 |
| Warrior-Arms | Cleave | +0.1/6 +3.5/14 +8.9/18 +11.2/18 +13.5/18 +18.9/15 +21.8/14 +24.1/13 +26.4/13 +28.8/14 | 0.10 | 6 | 7 | 2 | 125 | 17 | 1.19 |
| Warrior-Arms | Avatar | +4.7/17 | 4.70 | 17 | 0 | - | 48 | 16.0 | 5.78 |
| Warrior-Arms | Colossus Smash | +4.7/17 | 4.70 | 17 | 0 | - | 39 | 17 | 6.40 |
| Warrior-Arms | Sweeping Strikes | -10.6/0 +21.1/14 | 21.1 | 14 | 6 | 2.50 | 11 | 13 | 1.62 |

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
| final run 8 qb | 17 | 13 | 30.9 |
| final run 8 qf | 17 | 11 | 26.1 |
| final run 8 qi | 17 | 11 | 45.2 |
| final run 8 ra | 17 | 10 | 40.3 |


## Healer: per-second timeline, heal targets, proactive casts, the projection against actual damage

- source: reference Rq8vjW6TXLaMwYPA#1 healer Shaman-Restoration: DamageTaken/Friendlies, Healing/Friendlies, Casts/Friendlies 14.3-62 s (gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s)
- source: ours final runs 8: the healer's Combat.heal.cast (the projection the heal pick read), Combat.heal.done, Combat.rotation.cast_verified, the members' Combat.damage.taken; 14 parties, chain begin - 2 s to stand + 31 s
- source: projection check: the pick's numbers against the target's damage in the next 2.5 s (`original`, pool ticks out) and the health removed (pool ticks in), % of max health; taken = amount + absorbed, pool ticks out
- headline: tank picks at the stand **56**; predicted loss % **97.1**; actual original % **261.2**; actual removed % **69.0**; projected 0 **5**; proactive share ref **0.20**; proactive share ours **0.40**

### Per-second timeline from the stand (2-s means; ours median over the parties)

| s from stand | ref party taken /s | ref healer effective /s | ours party taken /s | ours healer effective /s |
|---|---|---|---|---|
| -6..-4 | 0.00 | 0.00 | 606.9k | 140.8k |
| -4..-2 | 248.3k | 6307.0 | 968.8k | 165.2k |
| -2..+0 | 1.02M | 155.9k | 606.8k | 213.6k |
| +0..+2 | 1.57M | 432.9k | 734.3k | 261.1k |
| +2..+4 | 1.27M | 151.2k | 1.41M | 271.1k |
| +4..+6 | 1.41M | 246.7k | 2.24M | 233.7k |
| +6..+8 | 1.03M | 80.7k | 1.84M | 239.0k |
| +8..+10 | 3.06M | 1.08M | 2.10M | 273.7k |
| +10..+12 | 1.82M | 801.2k | 2.01M | 279.9k |
| +12..+14 | 2.39M | 691.3k | 2.16M | 257.7k |
| +14..+16 | 2.70M | 159.1k | 1.95M | 308.5k |
| +16..+18 | 2.39M | 451.7k | 1.76M | 129.5k |
| +18..+20 | 2.48M | 224.9k | 2.10M | 213.1k |
| +20..+22 | 3.26M | 386.7k | 2.33M | 174.2k |
| +22..+24 | 1.66M | 131.0k | 2.43M | 163.4k |
| +24..+26 | 2.02M | 396.0k | 2.58M | 254.0k |
| +26..+28 | 3.79M | 386.8k | 2.65M | 233.1k |
| +28..+30 | 1.39M | 133.1k | 1.44M | 230.1k |

### Heal targets, stand 0-30 s: share of the healer's effective healing by target role

| role | reference | ours |
|---|---|---|
| tank | 0.16 | 0.24 |
| healer | 0.61 | 0.34 |
| dps | 0.23 | 0.42 |

### Casts on a target at 90% health or more (proactive), stand 0-30 s

| side | proactive | casts with a known target health | share |
|---|---|---|---|
| reference | 4 | 20 | 0.20 |
| ours | 87 | 220 | 0.40 |

### Ours: projection at the heal pick against the damage that arrived (medians, % of max health)

Source: Combat.heal.cast against Combat.damage.taken in the next 2.5 s

| target | phase | picks | now % | projected % | predicted loss % | rate loss % | actual original % | actual removed % | projected 0 | swing term |
|---|---|---|---|---|---|---|---|---|---|---|
| dps Druid-Feral | gather | 15 | 78.8 | 58.1 | 37.8 | 0 | 0.00 | 0.00 | 0 | 1 |
| dps Druid-Feral | stand | 26 | 75.6 | 50.2 | 47.9 | 36.7 | 55.1 | 46.8 | 2 | 0 |
| dps Rogue-Outlaw | gather | 4 | 55.7 | 5.48 | 70.3 | 70.3 | 0.00 | 0.00 | 2 | 0 |
| dps Rogue-Outlaw | stand | 33 | 83.2 | 55.0 | 45.8 | 27.4 | 47.5 | 47.0 | 2 | 0 |
| dps Warrior-Arms | gather | 8 | 100.0 | 46.1 | 47.8 | 0.00 | 20.4 | 15.1 | 0 | 1 |
| dps Warrior-Arms | stand | 20 | 78.8 | 45.7 | 47.8 | 43.7 | 40.7 | 29.9 | 4 | 2 |
| healer Shaman-Restoration | gather | 17 | 78.6 | 65.8 | 31.6 | 18.5 | 33.2 | 28.8 | 0 | 0 |
| healer Shaman-Restoration | stand | 6 | 100.0 | 82.8 | 28.9 | 8.90 | 41.4 | 38.5 | 0 | 0 |
| tank Monk-Brewmaster | gather | 9 | 68.2 | 67.0 | 27.1 | 21.1 | 65.0 | 45.5 | 0 | 4 |
| tank Monk-Brewmaster | stand | 56 | 82.7 | 47.9 | 97.1 | 62.6 | 261.2 | 69.0 | 5 | 52 |


## The tank's gather: casts per category, walk speed, first damage to the stand

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster: Casts/Friendlies 16.3-31 s; positions from every cached page with resources; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours final runs 8: the tank's rotation, cooldown, walk (move_ability ok), kick, item and chain (draw, tag_cast, ring) casts, the same spell within 0.35 s once; event x/y; chain begin to stand (no stand: to the wipe, the tank's death or begin + 60 s); 18 parties
- source: categories: the tool's spec table (present), DB2 spell effects for the rest; speed = distance per second between position samples, seconds under 40 yd/s
- headline: walk speed ref yd/s **11.8**; walk speed ours yd/s **10.2**; mitigation/control ref /s **0.14**; mitigation/control ours /s **0.23**

### Casts per second of the gather by category (reference 14.7 s; ours 448 party-s over 18 parties)

| category | reference /s | ours /s | ratio |
|---|---|---|---|
| tag/damage | 0.48 | 0.40 | 0.83 |
| mobility | 0.27 | 0.21 | 0.78 |
| mitigation/control | 0.14 | 0.23 | 1.69 |
| other | 0.07 | 0.12 | 1.84 |

### Walk

| term | reference | ours (median) | ratio |
|---|---|---|---|
| tank speed median yd/s | 11.8 | 10.2 | 0.86 |
| gather length s (begin to stand) | 14.7 | 23.5 | 1.60 |
| first damage to stand s | - | 20.5 | - |
| tank health % at the stand | - | 63.4 | - |

### Casts per second by spell

| spell | category | reference /s | ours /s | ours per party |
|---|---|---|---|---|
| Roll | mobility | 0.20 | 0.17 | 4.28 |
| Keg Smash | tag/damage | 0.14 | 0.17 | 4.28 |
| Provoke | tag/damage | 0.14 | 0.09 | 2.17 |
| Purifying Brew | mitigation/control | 0.07 | 0.11 | 2.67 |
| Spinning Crane Kick | tag/damage | 0.07 | 0.06 | 1.39 |
| Voracious Heart of Ula'tek | other | 0.07 | 0.04 | 1.00 |
| Tiger's Lust | mobility | 0.07 | 0.04 | 1.00 |
| Blackout Kick | tag/damage | 0.07 | 0.03 | 0.78 |
| Breath of Fire | tag/damage | 0.07 | 0.02 | 0.61 |
| Liquid Luster | other | 0.00 | 0.08 | 2.11 |
| Invoke Niuzao, the Black Ox | mitigation/control | 0.07 | 0.00 | 0.00 |
| Ring of Peace | mitigation/control | 0.00 | 0.04 | 1.00 |
| Fortifying Brew | mitigation/control | 0.00 | 0.02 | 0.56 |
| Chi Burst | tag/damage | 0.00 | 0.02 | 0.56 |
| Celestial Infusion | mitigation/control | 0.00 | 0.02 | 0.50 |
| Concentrated Silvermoon Health Potion | mitigation/control | 0.00 | 0.02 | 0.39 |
| Black Ox Brew | mitigation/control | 0.00 | 0.01 | 0.28 |
| Spear Hand Strike | mitigation/control | 0.00 | 0.01 | 0.22 |
| Tiger Palm | tag/damage | 0.00 | 0.00 | 0.11 |
| Expel Harm | mitigation/control | 0.00 | 0.00 | 0.11 |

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
- source: ours final runs 8: Combat.timeline.enemy_cast_begin / enemy_cast of the party's instance, the members' Combat.rotation.interrupt_outcome; 18 parties, run
- source: completed = a cast with a begincast of the same unit within 15 s before; stopped = begun - interrupted - completed
- headline: interrupted share ref **0.58**; interrupted share ours **0.26**

### Per caster: reference counts, ours per party

| caster (entry) | ref begun | ref interrupted | ref completed | ref stopped | ref int share | ours begun | ours interrupted | ours completed | ours stopped | ours int share | ours kicks on no cast |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Earthwhisper Tender (241814) | 41 | 34 | 1 | 6 | 0.83 | 6.89 | 4.89 | 1.33 | 0.67 | 0.71 | 0.00 |
| Starvation Effigy (245567) | 8 | 0 | 3 | 5 | 0.00 | 8.17 | 0.00 | 6.33 | 1.83 | 0.00 | 0.00 |
| Spirit of Hunger (245855) | 9 | 0 | 9 | 0 | 0.00 | 3.89 | 0.00 | 3.83 | 0.06 | 0.00 | 0.00 |
| Keen-Eyed Striker (245752) | 1 | 0 | 1 | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - | 0.00 |


## Every ability's casts per minute per spec, reference against ours

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Friendlies (type cast, the same ability within 250 ms once), fight 0-270.003 s
- source: ours final runs 8: rotation, heal, cooldown, kick, item, lust, chain and walk casts (the same spell within 0.35 s once); 18 parties, run
- source: cpm = casts per minute of the window; never cast = the reference casts it and ours never does; abilities of the same name merge
- headline: abilities the reference casts and ours never does **29**

### Monk-Brewmaster: casts per minute (reference 4.5 min; ours 21.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 119582 | Purifying Brew | 9.11 | 12.2 | 1.34 |  |
| 121253 | Keg Smash | 10.4 | 7.58 | 0.73 |  |
| 205523 | Blackout Kick | 9.56 | 5.40 | 0.57 |  |
| 115181 | Breath of Fire | 9.33 | 4.36 | 0.47 |  |
| 100780 | Tiger Palm | 8.89 | 2.42 | 0.27 |  |
| 109132 | Roll | 3.11 | 3.65 | 1.17 |  |
| 1241059 | Celestial Infusion | 2.67 | 3.17 | 1.19 |  |
| 115546 | Provoke | 2.44 | 2.94 | 1.20 |  |
| 322729 | Spinning Crane Kick | 0.22 | 3.41 | 15.3 |  |
| 116705 | Spear Hand Strike | 2.22 | 1.28 | 0.58 |  |
| 123986 | Chi Burst | 1.33 | 1.09 | 0.82 |  |
| 115399 | Black Ox Brew | 0.89 | 1.47 | 1.65 |  |
| 1295132 | Liquid Luster | 0.00 | 1.80 | - | ours-only |
| 116841 | Tiger's Lust | 0.67 | 0.85 | 1.28 |  |
| 115203 | Fortifying Brew | 0.44 | 0.99 | 2.24 |  |
| 377081 | Harpoon | 1.33 | 0.00 | 0.00 | never cast |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.85 | 1.92 |  |
| 116844 | Ring of Peace | 0.44 | 0.85 | 1.92 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.44 | 0.76 | 1.71 |  |
| 119381 | Leg Sweep | 0.22 | 0.81 | 3.62 |  |
| 322101 | Expel Harm | 0.44 | 0.38 | 0.85 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.57 | 2.56 |  |
| 115078 | Paralysis | 0.44 | 0.05 | 0.11 |  |
| 322109 | Touch of Death | 0.44 | 0.00 | 0.00 | never cast |
| 1236616 | Light's Potential | 0.22 | 0.00 | 0.00 | never cast |

### Shaman-Restoration: casts per minute (reference 4.5 min; ours 21.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 61295 | Riptide | 5.56 | 7.39 | 1.33 |  |
| 77472 | Healing Wave | 7.33 | 3.84 | 0.52 |  |
| 1064 | Chain Heal | 6.67 | 3.65 | 0.55 |  |
| 5394 | Healing Stream Totem | 2.44 | 3.36 | 1.38 |  |
| 8004 | Healing Surge | 0.00 | 3.46 | - | ours-only |
| 73685 | Unleash Life | 1.56 | 1.89 | 1.22 |  |
| 444995 | Surging Totem | 1.78 | 1.14 | 0.64 |  |
| 188443 | Chain Lightning | 1.33 | 1.47 | 1.10 |  |
| 108287 | Totemic Projection | 1.56 | 1.14 | 0.73 |  |
| 77130 | Purify Spirit | 0.89 | 1.80 | 2.02 |  |
| 1267068 | Stormstream Totem | 0.67 | 1.18 | 1.78 |  |
| 378081 | Nature's Swiftness | 0.67 | 0.95 | 1.42 |  |
| 58875 | Spirit Walk | 0.67 | 0.85 | 1.28 |  |
| 470411 | Flame Shock | 0.44 | 0.99 | 2.24 |  |
| 108280 | Healing Tide Totem | 0.44 | 0.90 | 2.02 |  |
| 108271 | Astral Shift | 0.22 | 1.04 | 4.69 |  |
| 79206 | Spiritwalker's Grace | 0.44 | 0.76 | 1.71 |  |
| 1239490 | Placing Offering | 1.11 | 0.00 | 0.00 | never cast |
| 2645 | Ghost Wolf | 0.67 | 0.43 | 0.64 |  |
| 1295132 | Liquid Luster | 0.22 | 0.85 | 3.84 |  |
| 57994 | Wind Shear | 0.44 | 0.62 | 1.39 |  |
| 98008 | Spirit Link Totem | 0.22 | 0.76 | 3.41 |  |
| 2825 | Bloodlust | 0.22 | 0.62 | 2.77 |  |
| 1291894 | Soulcoiler Ritual Vessel | 0.44 | 0.38 | 0.85 |  |
| 51505 | Lava Burst | 0.44 | 0.33 | 0.75 |  |
| 33697 | Blood Fury | 0.44 | 0.00 | 0.00 | never cast |
| 188196 | Lightning Bolt | 0.44 | 0.00 | 0.00 | never cast |
| 188389 | Flame Shock | 0.44 | 0.00 | 0.00 | never cast |
| 377081 | Harpoon | 0.44 | 0.00 | 0.00 | never cast |
| 462854 | Skyfury | 0.00 | 0.33 | - | ours-only |
| 52127 | Water Shield | 0.00 | 0.28 | - | ours-only |
| 192077 | Wind Rush Totem | 0.22 | 0.00 | 0.00 | never cast |
| 1239001 | Gather Berries | 0.22 | 0.00 | 0.00 | never cast |

### Druid-Feral: casts per minute (reference 4.5 min; ours 21.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 106785 | Swipe | 14.0 | 2.75 | 0.20 |  |
| 22568 | Ferocious Bite | 8.00 | 2.75 | 0.34 |  |
| 1822 | Rake | 6.89 | 1.75 | 0.25 |  |
| 285381 | Primal Wrath | 5.11 | 1.56 | 0.31 |  |
| 441591 | Ravage | 4.89 | 1.42 | 0.29 |  |
| 106839 | Skull Bash | 2.00 | 0.66 | 0.33 |  |
| 5217 | Tiger's Fury | 1.33 | 0.85 | 0.64 |  |
| 93985 | Skull Bash | 2.00 | 0.00 | 0.00 | never cast |
| 768 | Cat Form | 0.00 | 1.80 | - | ours-only |
| 2782 | Remove Corruption | 0.22 | 1.37 | 6.18 |  |
| 252216 | Tiger Dash | 0.67 | 0.85 | 1.28 |  |
| 5221 | Shred | 0.00 | 1.52 | - | ours-only |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.85 | 1.92 |  |
| 1243807 | Frantic Frenzy | 0.89 | 0.38 | 0.43 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.44 | 0.71 | 1.60 |  |
| 102547 | Prowl | 0.44 | 0.66 | 1.49 |  |
| 1236994 | Potion of Recklessness | 0.22 | 0.81 | 3.62 |  |
| 22812 | Barkskin | 0.44 | 0.57 | 1.28 |  |
| 61336 | Survival Instincts | 0.22 | 0.62 | 2.77 |  |
| 77764 | Stampeding Roar | 0.44 | 0.00 | 0.00 | never cast |
| 5215 | Prowl | 0.44 | 0.00 | 0.00 | never cast |
| 1126 | Mark of the Wild | 0.00 | 0.28 | - | ours-only |
| 1079 | Rip | 0.00 | 0.24 | - | ours-only |
| 22842 | Frenzied Regeneration | 0.22 | 0.00 | 0.00 | never cast |
| 1239490 | Placing Offering | 0.22 | 0.00 | 0.00 | never cast |
| 2908 | Soothe | 0.22 | 0.00 | 0.00 | never cast |
| 99 | Incapacitating Roar | 0.22 | 0.00 | 0.00 | never cast |
| 58984 | Shadowmeld | 0.22 | 0.00 | 0.00 | never cast |
| 5487 | Bear Form | 0.22 | 0.00 | 0.00 | never cast |
| 1271538 | Burn Incense | 0.22 | 0.00 | 0.00 | never cast |

### Rogue-Outlaw: casts per minute (reference 4.5 min; ours 21.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 185763 | Pistol Shot | 8.67 | 4.40 | 0.51 |  |
| 315341 | Between the Eyes | 9.56 | 3.41 | 0.36 |  |
| 193315 | Sinister Strike | 9.78 | 3.17 | 0.32 |  |
| 2098 | Dispatch | 8.00 | 3.51 | 0.44 |  |
| 13877 | Blade Flurry | 6.44 | 2.65 | 0.41 |  |
| 271877 | Blade Rush | 4.22 | 2.46 | 0.58 |  |
| 426586 | Blade Flurry | 6.44 | 0.00 | 0.00 | never cast |
| 2983 | Sprint | 3.33 | 0.85 | 0.26 |  |
| 1766 | Kick | 2.22 | 0.85 | 0.38 |  |
| 13750 | Adrenaline Rush | 1.33 | 1.42 | 1.07 |  |
| 51690 | Killing Spree | 1.33 | 1.37 | 1.03 |  |
| 441776 | Coup de Grace | 2.00 | 0.57 | 0.28 |  |
| 1966 | Feint | 0.67 | 1.85 | 2.77 |  |
| 1214909 | Roll the Bones | 0.89 | 1.37 | 1.55 |  |
| 1224098 | Tricks of the Trade | 0.67 | 0.95 | 1.42 |  |
| 195457 | Grappling Hook | 1.33 | 0.00 | 0.00 | never cast |
| 381989 | Keep It Rolling | 0.67 | 0.66 | 0.99 |  |
| 31224 | Cloak of Shadows | 0.22 | 0.90 | 4.05 |  |
| 1295132 | Liquid Luster | 0.22 | 0.85 | 3.84 |  |
| 1277933 | Preparation | 0.22 | 0.71 | 3.20 |  |
| 5277 | Evasion | 0.00 | 0.90 | - | ours-only |
| 1784 | Stealth | 0.67 | 0.00 | 0.00 | never cast |
| 5938 | Shiv | 0.44 | 0.00 | 0.00 | never cast |
| 6770 | Sap | 0.44 | 0.00 | 0.00 | never cast |
| 408 | Kidney Shot | 0.22 | 0.00 | 0.00 | never cast |
| 315496 | Slice and Dice | 0.22 | 0.00 | 0.00 | never cast |
| 2094 | Blind | 0.00 | 0.09 | - | ours-only |

### Warrior-Arms: casts per minute (reference 4.5 min; ours 21.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 845 | Cleave | 12.0 | 8.29 | 0.69 |  |
| 281000 | Execute | 12.2 | 5.21 | 0.43 |  |
| 7384 | Overpower | 8.00 | 4.26 | 0.53 |  |
| 12294 | Mortal Strike | 9.78 | 1.14 | 0.12 |  |
| 167105 | Colossus Smash | 1.33 | 2.65 | 1.99 |  |
| 6552 | Pummel | 2.44 | 0.85 | 0.35 |  |
| 260708 | Sweeping Strikes | 1.78 | 1.23 | 0.69 |  |
| 446035 | Bladestorm | 1.56 | 1.33 | 0.85 |  |
| 107574 | Avatar | 0.67 | 1.52 | 2.27 |  |
| 23920 | Spell Reflection | 1.56 | 0.62 | 0.40 |  |
| 126664 | Charge | 0.22 | 1.56 | 7.03 |  |
| 386208 | Defensive Stance | 0.67 | 0.85 | 1.28 |  |
| 386164 | Battle Stance | 0.67 | 0.81 | 1.21 |  |
| 118038 | Die by the Sword | 0.44 | 0.99 | 2.24 |  |
| 52174 | Heroic Leap | 0.44 | 0.85 | 1.92 |  |
| 1295132 | Liquid Luster | 0.22 | 0.81 | 3.62 |  |
| 202168 | Impending Victory | 0.22 | 0.62 | 2.77 |  |
| 97462 | Rallying Cry | 0.22 | 0.57 | 2.56 |  |
| 1269383 | Heroic Strike | 0.44 | 0.33 | 0.75 |  |
| 1464 | Slam | 0.44 | 0.19 | 0.43 |  |
| 6673 | Battle Shout | 0.00 | 0.28 | - | ours-only |
| 107570 | Storm Bolt | 0.22 | 0.05 | 0.21 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.00 | 0.00 | never cast |
| 100 | Charge | 0.22 | 0.00 | 0.00 | never cast |


