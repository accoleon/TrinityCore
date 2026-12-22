# mplus-compare: Rq8vjW6TXLaMwYPA#1 against r24

Command: `mplus-compare all --ref 26582959 --ours /tmp/ea1/f/r24.sqlite:50 --level 24 --out stacks/active/i1903ea/tree/docs/evidence/i1903ea/party-run-1/compare-24`

## Largest gaps

Ranked by the shortfall |1 - ours/reference| times the reference value's share of its table (a term where ours is ahead is not listed).

| # | section | what | reference | ours | ratio | weight | source |
|---|---|---|---|---|---|---|---|
| 1 | audit | Rogue-Outlaw Blade Flurry /cs | 445.4k | 157.8k | 0.35 | 0.56 | audit ability table |
| 2 | audit | Shaman-Restoration Acid Rain /cs | 61.7k | 35.4k | 0.57 | 0.81 | audit ability table |
| 3 | kicks | Earthwhisper Tender interrupted share | 0.83 | 0.61 | 0.74 | 1.00 | kicks table |
| 4 | audit | Druid-Feral damage per in-combat second | 1.23M | 396.8k | 0.32 | 0.36 | audit: fight 0-270.003 s |
| 5 | audit | Druid-Feral Rip /cs | 292.9k | 78.2k | 0.27 | 0.24 | audit ability table |
| 6 | census | Druid-Feral Swipe cpm | 14.0 | 5.45 | 0.39 | 0.28 | census |
| 7 | gather | Druid-Feral stack damage /s | 2.55M | 1.65M | 0.64 | 0.36 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 8 | audit | Druid-Feral Rampant Ferocity /cs | 184.8k | 36.3k | 0.20 | 0.15 | audit ability table |
| 9 | audit | Warrior-Arms damage per in-combat second | 929.7k | 516.0k | 0.56 | 0.27 | audit: fight 0-270.003 s |
| 10 | audit | Rogue-Outlaw damage per in-combat second | 794.2k | 391.6k | 0.49 | 0.23 | audit: fight 0-270.003 s |
| 11 | audit | Warrior-Arms Reap the Storm /cs | 184.5k | 77.0k | 0.42 | 0.20 | audit ability table |
| 12 | gather | Rogue-Outlaw stack damage /s | 1.85M | 1.05M | 0.56 | 0.26 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 13 | census | Shaman-Restoration Healing Wave cpm | 7.33 | 3.35 | 0.46 | 0.19 | census |
| 14 | census | Warrior-Arms Cleave cpm | 12.0 | 6.23 | 0.52 | 0.21 | census |
| 15 | census | Warrior-Arms Mortal Strike cpm | 9.78 | 4.27 | 0.44 | 0.17 | census |
| 16 | census | Rogue-Outlaw Blade Flurry cpm | 6.44 | 0.00 | 0.00 | 0.09 | census |
| 17 | census | Druid-Feral Ferocious Bite cpm | 8.00 | 3.61 | 0.45 | 0.16 | census |
| 18 | audit | Monk-Brewmaster Harmonic Surge /cs | 63.1k | 28.1k | 0.44 | 0.15 | audit ability table |
| 19 | survival | tank Stagger cleared /s | 913.3k | 502.4k | 0.55 | 0.18 | survival: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 20 | tank-gather | tank walk speed | 11.8 | 10.9 | 0.92 | 1.00 | tank-gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 21 | audit | Warrior-Arms Bladestorm /cs | 131.8k | 60.7k | 0.46 | 0.14 | audit ability table |
| 22 | audit | Druid-Feral Dreadful Wound /cs | 117.6k | 25.5k | 0.22 | 0.10 | audit ability table |
| 23 | audit | Warrior-Arms Cleave /cs | 121.0k | 56.2k | 0.46 | 0.13 | audit ability table |
| 24 | audit | Druid-Feral Frantic Frenzy /cs | 118.6k | 34.2k | 0.29 | 0.10 | audit ability table |
| 25 | gather | Warrior-Arms stack damage /s | 1.79M | 1.31M | 0.73 | 0.25 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |

## Damage per in-combat second per spec and ability

- source: reference Rq8vjW6TXLaMwYPA#1 DamageDone/Friendlies and Casts/Friendlies events, fight 0-270.003 s
- source: ours r24 runs 50: Combat.damage.done (target_entry > 0), Combat.rotation.cast_verified / cast_unverified (not-cast reasons out), Combat.heal.cast of unverified spells; 6 parties, window run
- source: in-combat seconds: a player's damage and cast times merged where <= 5 s apart, +1 s per interval (both sides)
- headline: party ratio **0.47**; Monk-Brewmaster ratio **0.60**; Shaman-Restoration ratio **0.74**; Druid-Feral ratio **0.32**; Rogue-Outlaw ratio **0.49**; Warrior-Arms ratio **0.56**

### Per spec, reference against ours pooled over the parties

Source: tgt/s = distinct hostile targets damaged per 1-s bin with damage; 7+ tgt = only the 1-s bins with 7 or more targets

| spec | ref dmg | ref cs | ref /cs | ours dmg/party | ours cs/party | ours /cs | ratio /cs | tgt/s ref | tgt/s ours | ref /s 7+ tgt | ours /s 7+ tgt | ratio 7+ tgt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | 101192257 | 248.2 | 407.8k | 130.63M | 532.0 | 245.5k | 0.60 | 9.71 | 3.80 | 510.7k | 573.9k | 1.12 |
| Shaman-Restoration | 17518156 | 229.5 | 76.3k | 29.60M | 522.7 | 56.6k | 0.74 | 5.60 | 2.62 | 234.2k | 220.4k | 0.94 |
| Druid-Feral | 254885533 | 207.6 | 1.23M | 171.44M | 432.1 | 396.8k | 0.32 | 10.0 | 3.55 | 1.51M | 1.24M | 0.82 |
| Rogue-Outlaw | 188189442 | 236.9 | 794.2k | 190.41M | 486.2 | 391.6k | 0.49 | 9.06 | 3.42 | 1.04M | 1.02M | 0.98 |
| Warrior-Arms | 204436905 | 219.9 | 929.7k | 246.28M | 477.3 | 516.0k | 0.56 | 9.78 | 3.47 | 1.15M | 1.51M | 1.32 |
| party (sum of /cs) | - | - | 3.44M | - | - | 1.61M | 0.47 | - | - | - | - | - |

### Per party: damage per in-combat second, sum of the matched specs

| party | window s | ends | sum /cs | of ref | Brewma | Restor | Feral | Outlaw | Arms |
|---|---|---|---|---|---|---|---|---|---|
| r24 run 50 uc | 103.0 | key start to first wipe | 4.86M | 1.41 | 531.1k | 85.8k | 1.39M | 1.22M | 1.63M |
| r24 run 50 ub | 80.1 | key start to first wipe | 3.83M | 1.12 | 508.5k | 23.6k | 1.36M | 805.0k | 1.13M |
| r24 run 50 ue | 110.7 | key start to first wipe | 3.27M | 0.95 | 524.1k | 77.2k | 1.33M | 511.9k | 828.5k |
| r24 run 50 ua | 1186.2 | key start to first wipe | 1.56M | 0.45 | 247.1k | 46.9k | 376.5k | 395.7k | 492.2k |
| r24 run 50 ud | 1319.3 | key start to first wipe | 1.46M | 0.43 | 224.7k | 61.0k | 336.5k | 369.7k | 469.0k |
| r24 run 50 uf | 1469.3 | key start to first wipe | 1.33M | 0.39 | 202.4k | 57.6k | 295.5k | 332.1k | 440.5k |

### Monk-Brewmaster: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1271011 | Harmonic Surge | 0.00 | - | 15.5 | 38.4k | 47.5 | 63.1k | 0.00 | - | 11.4 | 52.9k | 28.1k | 0.44 | 35.1k | low |
| 452333 | Overwhelming Force | 0.00 | - | 13.1 | 18.8k | 0.00 | 53.3k | 0.00 | - | 12.5 | 22.2k | 30.6k | 0.57 | 22.7k | low |
| 100780 | Tiger Palm | 9.67 | 1.00 | 7.19 | 181.9k | 35.0 | 29.3k | 10.9 | 1.00 | 12.3 | 166.3k | 30.3k | 1.03 | -935.6 |  |
| 121253 | Keg Smash | 11.4 | 8.98 | 8.13 | 19.5k | 39.8 | 33.2k | 11.6 | 3.97 | 8.50 | 27.2k | 20.9k | 0.63 | 12.3k |  |
| 196733 | Special Delivery | 0.00 | - | 7.27 | 13.1k | 43.9 | 29.6k | 0.00 | - | 6.83 | 13.3k | 16.8k | 0.57 | 12.9k | low |
| 205523 | Blackout Kick | 10.4 | 2.84 | 5.52 | 45.8k | 40.2 | 22.5k | 12.5 | 2.15 | 8.69 | 47.7k | 21.3k | 0.95 | 1172.4 |  |
| 1301418 | Aflame | 0.00 | - | 7.14 | 3276.2 | 43.1 | 29.1k | 0.00 | - | 3.99 | 2949.9 | 9791.4 | 0.34 | 19.3k | low |
| 450763 | Aspect of Harmony | 0.00 | - | 3.43 | 3228.5 | 0.00 | 14.0k | 0.00 | - | 7.72 | 7600.9 | 18.9k | 1.35 | -4960.3 |  |
| 1292919 | Coalescence | 0.00 | - | 5.39 | 2983.6 | 0.00 | 22.0k | 0.00 | - | 4.05 | 4025.2 | 9941.0 | 0.45 | 12.0k | low |
| 1265133 | Empty Barrel | 0.00 | - | 4.74 | 57.1k | 48.8 | 19.3k | 0.00 | - | 4.76 | 56.3k | 11.7k | 0.61 | 7622.8 |  |
| 115181 | Breath of Fire | 10.2 | 9.29 | 4.50 | 11.7k | 44.4 | 18.3k | 10.5 | 4.00 | 4.17 | 14.6k | 10.2k | 0.56 | 8105.2 | low |
| 148135 | Chi Burst | 0.00 | 10.5 | 5.01 | 80.5k | 42.9 | 20.4k | 0.00 | 1.89 | 1.46 | 86.6k | 3580.0 | 0.18 | 16.8k | low |
| 387621 | Dragonfire Brew | 0.00 | - | 3.90 | 5330.1 | 45.0 | 15.9k | 0.00 | - | 2.53 | 4813.6 | 6201.9 | 0.39 | 9692.1 | low |
| 322109 | Touch of Death | 0.48 | 1.00 | 1.71 | 865.0k | 0.00 | 6971.4 | 0.49 | 1.00 | 3.24 | 975.4k | 7944.7 | 1.14 | -973.3 |  |
| 227291 | [pet] Stomp | 0.00 | - | 2.39 | 18.2k | 45.1 | 9761.6 | 0.00 | - | 0.77 | 17.7k | 1888.6 | 0.19 | 7873.1 | low |
| 0 | Melee | 0.00 | - | 1.11 | 14.8k | 42.1 | 4544.8 | 0.00 | - | 1.78 | 13.6k | 4381.5 | 0.96 | 163.3 |  |
| 123725 | Breath of Fire | 0.00 | 22.0 | 1.52 | 1660.0 | 44.2 | 6194.3 | 0.00 | 8.57 | 0.82 | 1339.2 | 2017.9 | 0.33 | 4176.5 | low |
| 1301619 | Fiery Shrapnel | 0.00 | - | 1.27 | 3194.1 | 45.4 | 5161.4 | 0.00 | - | 1.03 | 3582.0 | 2525.8 | 0.49 | 2635.5 | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.64 | 7956.6 | 40.7 | 2597.1 | 0.00 | - | 0.96 | 9442.8 | 2360.5 | 0.91 | 236.5 |  |
| 1305374 | Devour Morsel | 0.00 | - | 0.22 | 15.6k | 42.9 | 880.6 | 0.00 | - | 0.71 | 17.1k | 1755.2 | 1.99 | -874.6 |  |
| 0 | [pet] Melee | 0.00 | - | 0.10 | 3450.1 | 43.3 | 417.1 | 0.00 | - | 0.64 | 14.1k | 1560.2 | 3.74 | -1143.1 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.16 | 6293.5 | 0.00 | 659.4 | 0.00 | - | 0.52 | 8515.6 | 1288.4 | 1.95 | -629.1 |  |
| 450820 | Purified Spirit | - | - | - | - | - | - | 0.00 | - | 0.40 | 24.0k | 986.7 | - | -986.7 | ours-only |
| 1287663 | Rune of Lingering | 0.00 | - | 0.07 | 392.9 | 0.00 | 280.3 | 0.00 | - | 0.13 | 376.0 | 321.3 | 1.15 | -41.1 |  |
| 107270 | Spinning Crane Kick | 0.00 | 19.0 | 0.04 | 2312.0 | 63.2 | 177.0 | 0.00 | 16.3 | 0.08 | 3795.1 | 193.8 | 1.09 | -16.8 |  |
| 116844 | Ring of Peace | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 123986 | Chi Burst | 1.45 | 0.00 | 0.00 | - | - | 0.00 | 1.32 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 1.45 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 119381 | Leg Sweep | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 0.75 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1241059 | Celestial Infusion | 2.90 | 0.00 | 0.00 | - | - | 0.00 | 3.23 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 119582 | Purifying Brew | 9.91 | 0.00 | 0.00 | - | - | 0.00 | 10.8 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322101 | Expel Harm | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115399 | Black Ox Brew | 0.97 | 0.00 | 0.00 | - | - | 0.00 | 1.18 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 218164 | Detox | - | - | - | - | - | - | 0.30 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1236616 | Light's Potential | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115078 | Paralysis | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.43 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 116841 | Tiger's Lust | 0.73 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115546 | Provoke | 2.66 | 0.00 | 0.00 | - | - | 0.00 | 1.17 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 116705 | Spear Hand Strike | 2.42 | 0.00 | 0.00 | - | - | 0.00 | 1.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322729 | Spinning Crane Kick | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 0.19 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.64 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 109132 | Roll | 3.38 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115203 | Fortifying Brew | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.30 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Shaman-Restoration: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 378597 | Acid Rain | 0.00 | - | 80.8 | 22.5k | 40.7 | 61.7k | 0.00 | - | 62.5 | 21.7k | 35.4k | 0.57 | 26.3k | low |
| 188443 | Chain Lightning | 1.57 | 3.00 | 9.28 | 90.3k | 66.7 | 7083.4 | 4.04 | 2.49 | 21.2 | 71.5k | 12.0k | 1.69 | -4891.7 |  |
| 1310209 | Void Eruption | 0.00 | - | 6.22 | 5065.0 | 41.4 | 4744.8 | 0.00 | - | 3.49 | 5821.0 | 1974.8 | 0.42 | 2770.0 | low |
| 285452 | Lava Burst | 0.00 | 1.00 | 1.87 | 163.9k | 100.0 | 1428.6 | 0.00 | 0.94 | 6.47 | 113.7k | 3663.1 | 2.56 | -2234.5 |  |
| 188196 | Lightning Bolt | 0.52 | 1.00 | 1.20 | 104.8k | 50.0 | 913.7 | 1.26 | 1.00 | 3.67 | 98.7k | 2077.6 | 2.27 | -1163.9 |  |
| 188389 | Flame Shock | 0.52 | 8.50 | 0.55 | 5648.2 | 29.4 | 418.4 | 0.00 | 9.15 | 2.34 | 6053.9 | 1324.2 | 3.17 | -905.8 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.03 | 5874.0 | 0.00 | 25.6 | 0.00 | - | 0.26 | 7319.5 | 144.7 | 5.65 | -119.1 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.01 | 367.0 | 0.00 | 9.59 | 0.00 | - | 0.08 | 376.0 | 47.7 | 4.97 | -38.1 |  |
| 0 | Melee | - | - | - | - | - | - | 0.00 | - | 0.02 | 458.9 | 11.4 | - | -11.4 | ours-only |
| 470411 | Flame Shock | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.43 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239001 | Gather Berries | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1064 | Chain Heal | 8.10 | 0.00 | 0.00 | - | - | 0.00 | 6.31 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 462854 | Skyfury | - | - | - | - | - | - | 0.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 98008 | Spirit Link Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 383013 | Poison Cleansing Totem | - | - | - | - | - | - | 0.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 108271 | Astral Shift | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.59 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108280 | Healing Tide Totem | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.40 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77472 | Healing Wave | 8.63 | 0.00 | 0.00 | - | - | 0.00 | 4.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 8004 | Healing Surge | - | - | - | - | - | - | 2.85 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1267068 | Stormstream Totem | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.59 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77130 | Purify Spirit | 1.05 | 0.00 | 0.00 | - | - | 0.00 | 0.67 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192077 | Wind Rush Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 73685 | Unleash Life | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 1.86 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 378081 | Nature's Swiftness | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.05 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1295132 | Liquid Luster | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192058 | Capacitor Totem | - | - | - | - | - | - | 0.08 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 51505 | Lava Burst | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 2.05 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 33697 | Blood Fury | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61295 | Riptide | 6.54 | 0.00 | 0.00 | - | - | 0.00 | 8.72 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 57994 | Wind Shear | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.50 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5394 | Healing Stream Totem | 2.88 | 0.00 | 0.00 | - | - | 0.00 | 4.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 444995 | Surging Totem | 2.09 | 0.00 | 0.00 | - | - | 0.00 | 2.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2645 | Ghost Wolf | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2825 | Bloodlust | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1239490 | Placing Offering | 1.31 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 108287 | Totemic Projection | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 0.77 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 52127 | Water Shield | - | - | - | - | - | - | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 79206 | Spiritwalker's Grace | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.31 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 58875 | Spirit Walk | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1291894 | Soulcoiler Ritual Vessel | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Druid-Feral: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1079 | Rip | 0.00 | - | 23.9 | 34.1k | 39.7 | 292.9k | 1.46 | 99.0 | 19.7 | 32.5k | 78.2k | 0.27 | 214.7k | low |
| 391710 | Rampant Ferocity | 0.00 | - | 15.1 | 60.4k | 45.5 | 184.8k | 0.00 | - | 9.15 | 74.9k | 36.3k | 0.20 | 148.5k | low |
| 1244079 | Frantic Frenzy | 0.00 | 153.8 | 9.66 | 40.1k | 37.7 | 118.6k | 0.00 | 39.8 | 8.63 | 34.3k | 34.2k | 0.29 | 84.4k | low |
| 441812 | Dreadful Wound | 0.00 | - | 9.58 | 30.0k | 45.5 | 117.6k | 0.00 | - | 6.42 | 29.3k | 25.5k | 0.22 | 92.1k | low |
| 441591 | Ravage | 6.36 | 11.0 | 6.28 | 65.8k | 37.9 | 77.0k | 4.93 | 3.02 | 7.27 | 116.3k | 28.8k | 0.37 | 48.2k | low |
| 155722 | Rake | 0.00 | 13.1 | 5.20 | 32.6k | 47.4 | 63.9k | 0.00 | 9.17 | 10.2 | 30.2k | 40.6k | 0.64 | 23.3k |  |
| 106785 | Swipe | 18.2 | 9.38 | 6.66 | 28.7k | 76.1 | 81.7k | 8.98 | 3.57 | 4.15 | 30.9k | 16.5k | 0.20 | 65.3k | low |
| 1263908 | Unseen Swipe | 0.00 | - | 6.42 | 23.7k | 43.0 | 78.8k | 0.00 | - | 4.11 | 28.8k | 16.3k | 0.21 | 62.4k | low |
| 391356 | Tear | 0.00 | - | 5.64 | 16.6k | 38.8 | 69.2k | 0.00 | - | 4.86 | 17.5k | 19.3k | 0.28 | 49.9k | low |
| 285381 | Primal Wrath | 6.65 | 10.3 | 4.26 | 45.6k | 43.7 | 52.3k | 5.32 | 5.57 | 6.34 | 50.9k | 25.2k | 0.48 | 27.2k | low |
| 22568 | Ferocious Bite | 10.4 | 1.00 | 3.23 | 228.5k | 38.9 | 39.6k | 5.95 | 1.00 | 4.43 | 177.5k | 17.6k | 0.44 | 22.0k | low |
| 0 | Melee | 0.00 | - | 1.35 | 12.5k | 44.6 | 16.6k | 0.00 | - | 4.18 | 13.0k | 16.6k | 1.00 | -25.0 |  |
| 1822 | Rake | 8.96 | 2.00 | 0.85 | 34.8k | 51.6 | 10.4k | 8.79 | 1.00 | 1.39 | 37.5k | 5498.2 | 0.53 | 4892.2 | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.96 | 9825.5 | 44.8 | 11.7k | 0.00 | - | 0.92 | 11.2k | 3662.6 | 0.31 | 8073.2 | low |
| 5221 | Shred | - | - | - | - | - | - | 7.78 | 1.00 | 2.65 | 81.0k | 10.5k | - | -10.5k | ours-only |
| 1310209 | Void Eruption | 0.00 | - | 0.56 | 7064.1 | 37.8 | 6838.5 | 0.00 | - | 0.90 | 8499.6 | 3563.8 | 0.52 | 3274.8 | low |
| 1271863 | Unseen Slash | 0.00 | - | 0.07 | 27.1k | 28.6 | 912.5 | 0.00 | - | 2.37 | 37.9k | 9389.8 | 10.3 | -8477.4 |  |
| 1271636 | Twin Claw | 0.00 | - | 0.14 | 40.4k | 44.4 | 1751.3 | 0.00 | - | 0.74 | 45.3k | 2952.2 | 1.69 | -1200.9 |  |
| 1305374 | Devour Morsel | 0.00 | - | 0.12 | 20.4k | 53.3 | 1473.0 | 0.00 | - | 0.72 | 21.2k | 2839.3 | 1.93 | -1366.3 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.07 | 6104.0 | 0.00 | 882.0 | 0.00 | - | 0.29 | 6832.6 | 1151.7 | 1.31 | -269.8 |  |
| 1263890 | Unseen Slash | 0.00 | - | 0.02 | 13.9k | 66.7 | 201.2 | 0.00 | - | 0.46 | 13.7k | 1829.2 | 9.09 | -1628.0 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.03 | 381.0 | 0.00 | 372.5 | 0.00 | - | 0.09 | 376.0 | 351.7 | 0.94 | 20.8 |  |
| 1261867 | Heart of the Wild | - | - | - | - | - | - | 0.51 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1271538 | Burn Incense | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 58984 | Shadowmeld | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 252216 | Tiger Dash | 0.87 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61336 | Survival Instincts | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.44 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5215 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 106839 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | 0.86 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22812 | Barkskin | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 1.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.93 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 93985 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1126 | Mark of the Wild | - | - | - | - | - | - | 0.35 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1243807 | Frantic Frenzy | 1.16 | 0.00 | 0.00 | - | - | 0.00 | 1.50 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2782 | Remove Corruption | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 1.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 768 | Cat Form | - | - | - | - | - | - | 1.20 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 102547 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.93 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5487 | Bear Form | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 1.62 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 99 | Incapacitating Roar | 0.29 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.07 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77764 | Stampeding Roar | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2908 | Soothe | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.51 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22842 | Frenzied Regeneration | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239490 | Placing Offering | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5217 | Tiger's Fury | 1.73 | 0.00 | 0.00 | - | - | 0.00 | 2.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1236994 | Potion of Recklessness | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Rogue-Outlaw: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 22482 | Blade Flurry | 0.00 | 117.0 | 56.1 | 15.6k | 0.00 | 445.4k | 0.00 | 125.1 | 40.3 | 17.6k | 157.8k | 0.35 | 287.6k | low |
| 271881 | Blade Rush | 0.00 | 10.5 | 8.78 | 83.0k | 48.2 | 69.7k | 0.00 | 4.18 | 5.59 | 79.2k | 21.9k | 0.31 | 47.8k | low |
| 429951 | Blade Flurry | 0.00 | 3.74 | 6.36 | 55.1k | 48.8 | 50.5k | 0.00 | 3.87 | 3.44 | 48.6k | 13.5k | 0.27 | 37.0k | low |
| 0 | Melee | 0.00 | - | 3.21 | 10.7k | 45.4 | 25.5k | 0.00 | - | 6.61 | 13.0k | 25.9k | 1.02 | -389.3 |  |
| 86392 | Main Gauche | 0.00 | - | 3.25 | 35.0k | 44.6 | 25.8k | 0.00 | - | 5.55 | 29.9k | 21.7k | 0.84 | 4090.7 |  |
| 315341 | Between the Eyes | 10.9 | 1.00 | 3.23 | 141.4k | 53.5 | 25.7k | 11.4 | 0.99 | 5.58 | 115.8k | 21.8k | 0.85 | 3820.6 |  |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.52 | 143.5k | 54.5 | 20.0k | 0.00 | - | 3.84 | 136.0k | 15.1k | 0.75 | 4926.1 |  |
| 315585 | Instant Poison | 0.00 | - | 3.25 | 2442.4 | 47.3 | 25.8k | 0.00 | - | 1.98 | 1849.2 | 7771.9 | 0.30 | 18.1k | low |
| 2098 | Dispatch | 9.12 | 1.00 | 1.97 | 102.7k | 52.8 | 15.6k | 11.0 | 1.00 | 4.12 | 88.2k | 16.1k | 1.03 | -512.2 |  |
| 57842 | Killing Spree | 0.00 | 7.83 | 1.80 | 71.9k | 44.7 | 14.3k | 0.00 | 8.08 | 4.15 | 61.8k | 16.3k | 1.14 | -2010.3 |  |
| 57841 | Killing Spree | 0.00 | 8.00 | 1.73 | 67.9k | 35.4 | 13.7k | 0.00 | 8.15 | 4.18 | 61.7k | 16.4k | 1.19 | -2610.2 |  |
| 185763 | Pistol Shot | 14.2 | 1.00 | 0.95 | 31.8k | 69.6 | 7514.2 | 7.90 | 3.02 | 2.80 | 27.6k | 11.0k | 1.46 | -3442.3 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.61 | 5523.7 | 52.9 | 12.8k | 0.00 | - | 1.13 | 5720.2 | 4417.6 | 0.34 | 8404.3 | low |
| 441144 | Unseen Blade | 0.00 | - | 0.97 | 47.9k | 36.8 | 7688.4 | 0.00 | - | 2.40 | 47.4k | 9393.5 | 1.22 | -1705.1 |  |
| 1265918 | Scoundrel Strike | 0.00 | - | 0.91 | 39.6k | 51.2 | 7192.5 | 0.00 | - | 1.98 | 34.6k | 7748.0 | 1.08 | -555.5 |  |
| 1310209 | Void Eruption | 0.00 | - | 1.05 | 9544.6 | 52.4 | 8378.7 | 0.00 | - | 1.28 | 11.5k | 5031.4 | 0.60 | 3347.3 |  |
| 193315 | Sinister Strike | 11.1 | 1.00 | 0.49 | 20.8k | 40.9 | 3858.8 | 10.9 | 1.00 | 0.82 | 17.7k | 3199.5 | 0.83 | 659.3 |  |
| 462240 | Dispatch (Coup de Grace) | 0.00 | - | 0.38 | 78.7k | 33.3 | 2988.4 | 0.00 | - | 0.86 | 81.4k | 3348.8 | 1.12 | -360.4 |  |
| 1305395 | Breath of Corruption | 0.00 | - | 0.38 | 34.1k | 47.6 | 3024.1 | 0.00 | - | 0.68 | 38.6k | 2644.5 | 0.87 | 379.7 |  |
| 1306635 | Venomfang | 0.00 | - | 0.32 | 2368.8 | 46.3 | 2569.3 | 0.00 | - | 0.74 | 3169.3 | 2893.0 | 1.13 | -323.7 |  |
| 197834 | Sinister Strike | 0.00 | 0.43 | 0.19 | 18.7k | 31.6 | 1500.1 | 0.00 | 0.80 | 0.64 | 17.3k | 2499.2 | 1.67 | -999.0 |  |
| 462239 | Dispatch (Coup de Grace) | 0.00 | - | 0.22 | 46.4k | 44.4 | 1764.1 | 0.00 | - | 0.45 | 42.2k | 1777.7 | 1.01 | -13.7 |  |
| 462140 | Dispatch (Coup de Grace) | 0.00 | - | 0.20 | 42.2k | 33.3 | 1602.3 | 0.00 | - | 0.44 | 40.8k | 1734.3 | 1.08 | -132.1 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5969.0 | 0.00 | 831.3 | 0.00 | - | 0.35 | 7729.2 | 1359.2 | 1.63 | -527.8 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.05 | 373.5 | 0.00 | 357.8 | 0.00 | - | 0.09 | 376.0 | 349.7 | 0.98 | 8.16 |  |
| 5938 | Shiv | 0.51 | 1.00 | 0.01 | 8743.0 | 50.0 | 73.8 | 0.29 | 1.00 | 0.01 | 7124.3 | 34.2 | 0.46 | 39.6 | low |
| 51690 | Killing Spree | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 1.95 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5277 | Evasion | - | - | - | - | - | - | 0.39 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 185311 | Crimson Vial | - | - | - | - | - | - | 0.53 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13877 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | 4.30 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1966 | Feint | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 3.19 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2094 | Blind | - | - | - | - | - | - | 0.14 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13750 | Adrenaline Rush | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 1.93 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1766 | Kick | 2.53 | 0.00 | 0.00 | - | - | 0.00 | 0.80 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1784 | Stealth | 0.76 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2983 | Sprint | 3.80 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1277933 | Preparation | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.39 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 408 | Kidney Shot | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.16 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 31224 | Cloak of Shadows | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.51 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 315496 | Slice and Dice | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 195457 | Grappling Hook | 1.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 381989 | Keep It Rolling | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 0.41 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6770 | Sap | 0.51 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 426586 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1214909 | Roll the Bones | 1.01 | 0.00 | 0.00 | - | - | 0.00 | 2.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 271877 | Blade Rush | 4.81 | 0.00 | 0.00 | - | - | 0.00 | 3.97 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 441776 | Coup de Grace | 2.28 | 0.00 | 0.00 | - | - | 0.00 | 2.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1224098 | Tricks of the Trade | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Warrior-Arms: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 446005 | Reap the Storm | 0.00 | - | 19.8 | 81.1k | 43.8 | 184.5k | 0.00 | - | 14.9 | 114.0k | 77.0k | 0.42 | 107.5k | low |
| 50622 | Bladestorm | 0.00 | 123.1 | 14.2 | 33.6k | 44.0 | 131.8k | 0.00 | 44.6 | 11.8 | 50.6k | 60.7k | 0.46 | 71.1k | low |
| 845 | Cleave | 14.7 | 10.2 | 13.0 | 48.4k | 45.8 | 121.0k | 9.28 | 4.75 | 10.9 | 76.5k | 56.2k | 0.46 | 64.8k | low |
| 315961 | Dreadnaught | 0.00 | - | 9.89 | 34.6k | 57.7 | 91.9k | 0.00 | - | 7.46 | 70.4k | 38.5k | 0.42 | 53.4k | low |
| 260798 | Execute | 0.00 | 1.87 | 6.98 | 138.6k | 61.2 | 64.9k | 0.00 | 1.33 | 9.86 | 180.8k | 50.9k | 0.78 | 14.0k |  |
| 12294 | Mortal Strike | 12.0 | 1.14 | 2.92 | 119.3k | 50.0 | 27.1k | 6.37 | 2.99 | 9.53 | 154.8k | 49.2k | 1.81 | -22.0k |  |
| 7384 | Overpower | 9.82 | 1.86 | 4.56 | 139.2k | 59.7 | 42.4k | 7.02 | 1.48 | 6.01 | 179.1k | 31.0k | 0.73 | 11.4k |  |
| 1269383 | Heroic Strike | 0.55 | 21.5 | 4.17 | 198.0k | 62.8 | 38.7k | 1.53 | 6.32 | 6.66 | 213.6k | 34.4k | 0.89 | 4340.0 |  |
| 445579 | Slayer's Strike | 0.00 | - | 3.91 | 101.1k | 45.6 | 36.3k | 0.00 | - | 4.79 | 123.7k | 24.7k | 0.68 | 11.6k |  |
| 1300660 | Concussive Slam | 0.00 | - | 3.77 | 14.6k | 58.6 | 35.0k | 0.00 | - | 2.35 | 20.3k | 12.1k | 0.35 | 22.9k | low |
| 388539 | Rend | 0.00 | - | 3.35 | 6856.6 | 47.5 | 31.1k | 0.00 | - | 2.28 | 7313.3 | 11.8k | 0.38 | 19.4k | low |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.58 | 138.7k | 44.7 | 24.0k | 0.00 | - | 2.96 | 122.4k | 15.3k | 0.64 | 8716.1 |  |
| 262115 | Deep Wounds | 0.00 | - | 2.44 | 7575.3 | 43.9 | 22.7k | 0.00 | - | 2.95 | 10.7k | 15.2k | 0.67 | 7461.6 |  |
| 0 | Melee | 0.00 | - | 1.71 | 31.0k | 33.6 | 15.9k | 0.00 | - | 3.27 | 35.7k | 16.9k | 1.06 | -950.3 |  |
| 1464 | Slam | 0.55 | 31.5 | 2.63 | 85.2k | 49.2 | 24.4k | 0.84 | 3.05 | 0.71 | 86.1k | 3670.0 | 0.15 | 20.7k | low |
| 1306639 | Venomfang Burst | 0.00 | - | 1.03 | 4400.9 | 42.3 | 9546.5 | 0.00 | - | 0.75 | 4338.8 | 3875.9 | 0.41 | 5670.6 | low |
| 1310209 | Void Eruption | 0.00 | - | 0.94 | 7232.1 | 41.7 | 8748.4 | 0.00 | - | 0.73 | 8416.4 | 3782.7 | 0.43 | 4965.6 | low |
| 167105 | Colossus Smash | 1.64 | 11.3 | 0.85 | 25.6k | 48.5 | 7902.8 | 2.01 | 3.38 | 0.72 | 32.8k | 3712.1 | 0.47 | 4190.7 | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.82 | 10.2k | 43.4 | 7669.5 | 0.00 | - | 0.66 | 11.2k | 3403.1 | 0.44 | 4266.5 | low |
| 1306635 | Venomfang | 0.00 | - | 0.27 | 1900.7 | 40.0 | 2506.6 | 0.00 | - | 0.41 | 2187.2 | 2121.9 | 0.85 | 384.8 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5851.8 | 0.00 | 904.8 | 0.00 | - | 0.22 | 6600.7 | 1111.1 | 1.23 | -206.3 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.04 | 365.1 | 0.00 | 368.6 | 0.00 | - | 0.07 | 377.1 | 338.2 | 0.92 | 30.5 |  |
| 52174 | Heroic Leap | 0.55 | 4.00 | 0.01 | 1387.0 | 12.5 | 50.5 | 0.00 | - | 0.02 | 2947.5 | 82.3 | 1.63 | -31.9 |  |
| 202168 | Impending Victory | 0.27 | 1.00 | 0.00 | 3995.0 | 0.00 | 18.2 | 0.42 | 1.40 | 0.01 | 7480.8 | 73.1 | 4.03 | -55.0 |  |
| 126664 | Charge | 0.27 | 1.00 | 0.00 | 1045.0 | 0.00 | 4.75 | 0.00 | 7.75 | 0.01 | 2301.2 | 49.8 | 10.5 | -45.1 |  |
| 107570 | Storm Bolt | 0.27 | 1.00 | 0.00 | 4011.0 | 100.0 | 18.2 | 0.23 | 1.00 | 0.00 | 4088.0 | 15.7 | 0.86 | 2.54 |  |
| 46968 | Shockwave | - | - | - | - | - | - | 0.08 | 3.25 | 0.00 | 4253.8 | 19.3 | - | -19.3 | ours-only |
| 97462 | Rallying Cry | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.34 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 100 | Charge | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.17 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 281000 | Execute | 15.0 | 0.00 | 0.00 | - | - | 0.00 | 12.7 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 107574 | Avatar | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 118038 | Die by the Sword | 0.55 | 0.00 | 0.00 | - | - | 0.00 | 0.63 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 260708 | Sweeping Strikes | 2.18 | 0.00 | 0.00 | - | - | 0.00 | 1.49 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386208 | Defensive Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.84 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 446035 | Bladestorm | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 1.61 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386164 | Battle Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.78 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6552 | Pummel | 3.00 | 0.00 | 0.00 | - | - | 0.00 | 0.92 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 23920 | Spell Reflection | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 1.84 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6673 | Battle Shout | - | - | - | - | - | - | 0.27 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295132 | Liquid Luster | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |


## Tank survival: damage taken, avoidance, absorbs, the deferred-damage pool, healing received

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster (actor 1): DamageTaken/Friendlies and Healing/Friendlies events, gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours r24 runs 50: the Monk-Brewmaster tank's Combat.damage.taken and Combat.damage.stagger_cleared, the members' Combat.heal.done on the tank; 6 parties, gather:1: stand -3 s to +29 s, cut at the tank's death; rates per alive second pooled over the parties
- source: units: after armor and damage-taken modifiers, before absorbs (Warcraft Logs amount + absorbed, ours `original`); pool = Stagger (absorb 115069, tick 124255); the reference's cleared amount = absorbed into the pool - ticks - the pool's change (pool = tick x 20), ours the stagger_cleared rows of a spell
- headline: effective loss ref /s **155.5k**; effective loss ours /s **81.8k**; cleared share ref **0.76**; cleared share ours **0.78**

### Monk-Brewmaster: per second of the window (reference 32 s; ours 192 tank-alive s over 6 parties)

| term | reference | ours | ratio |
|---|---|---|---|
| effective health loss /s (health lost + pool growth - healing) | 155.5k | 81.8k | 0.53 |
| health removed /s (pool ticks included) | 420.9k | 215.3k | 0.51 |
| Stagger ticks /s | 161.1k | 52.6k | 0.33 |
| absorbed into Stagger /s | 1.21M | 643.6k | 0.53 |
| Stagger cleared /s | 913.3k | 502.4k | 0.55 |
| Stagger cleared share | 0.76 | 0.78 | 1.03 |
| incoming after mitigation /s | 1.56M | 871.0k | 0.56 |
| healing received /s (effective) | 397.7k | 222.2k | 0.56 |
| absorbs other than the pool /s | 143.5k | 64.6k | 0.45 |
| melee swings per s | 5.78 | 4.31 | 0.75 |
| share of swings avoided | 0.64 | 0.67 | 1.03 |

### Healing received by spell, per second

| spell | reference | ours |
|---|---|---|
| Vital Flame | 71.2k | 39.6k |
| Celestial Fortune | 71.5k | 33.2k |
| Gai Plin's Imperial Brew | 52.2k | 36.6k |
| Gift of the Ox | 37.2k | 28.6k |
| Leech | 44.6k | 20.1k |
| Refreshing Drink | 25.8k | 4251.2 |
| Chain Heal | 16.2k | 9358.2 |
| Concentrated Silvermoon Health Potion | 19.2k | 0.00 |
| Healing Stream Totem | 10.3k | 6864.3 |
| Earth Shield | 8503.5 | 4834.6 |
| Stormstream Totem | 8575.0 | 3413.5 |
| Riptide | 9478.9 | 1735.9 |
| Healing Tide | 4193.0 | 6238.2 |
| Healing Rain | 4787.9 | 5407.7 |
| Wild Growth | 0.00 | 8652.2 |

### Absorbs other than the pool, per second

| spell | reference | ours |
|---|---|---|
| Celestial Infusion | 80.1k | 54.4k |
| Elixir of Determination | 40.2k | 0.00 |
| Soulcoil Barrier | 16.8k | 7303.6 |
| Yu'lon's Grace | 4638.2 | 2015.0 |
| Condensation | 1692.4 | 907.8 |

### Incoming damage by source creature and ability, per second

| source | ability | reference | ours |
|---|---|---|
| Thornclaw Gatherer / Melee | 587.3k | 361.7k |
| Territorial Matriarch / Melee | 409.2k | 164.2k |
| Keen-Eyed Striker / Melee | 245.8k | 174.6k |
| Spirit of Hunger / Melee | 182.9k | 21.3k |
| Curious Yearling / Melee | 45.7k | 74.3k |
| Earthwhisper Tender / Melee | 54.8k | 45.1k |
| Spirit of Hunger / Feast of Misery | 37.1k | 2422.9 |
| Keen-Eyed Striker / Razor Dive | 0.00 | 16.7k |
| Earthwhisper Tender / Earth Bolt | 0.00 | 3691.9 |
| Starvation Effigy / Melee | 0.00 | 2724.3 |
| Thornclaw Gatherer / Rotten Ground | 0.00 | 2277.5 |
| Thornclaw Gatherer / Rotten Supplies | 0.00 | 1934.8 |

Note: ours: 16 of 277 landed swings came from behind the tank (`front` false)

## Gather to stack: first damage from the stand, burst casts and their targets, compaction

- source: reference Rq8vjW6TXLaMwYPA#1: DamageDone/Friendlies and Casts/Friendlies events 10.3-61 s; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours r24 runs 50: Combat.damage.done and every cast row (rotation, heal, cooldown, kick, item, lust, the chain's draw / tag_cast / ring), each party's chain begin and stand rows (gather:1); 6 parties, each from the chain begin - 6 s to the party's next wipe or stand + 30 s
- source: creatures = distinct creatures the player damages in the 3 s after the cast; the new pack = creatures first hit from begin - 1 s that took no damage before the window
- headline: Brewmaster Keg Smash first after the stand / creatures **ref +0.1 s/13, ours +5.6 s/14.0**; Brewmaster Breath of Fire first after the stand / creatures **ref +3.8 s/16, ours +4.4 s/14**; Restoration Chain Heal first after the stand / creatures **ref +1.2 s/5, ours +7.4 s/9.00**; Feral Primal Wrath first after the stand / creatures **ref +5.4 s/17, ours +10.3 s/15**; Feral Frantic Frenzy first after the stand / creatures **ref +6.4 s/18, ours +9.2 s/14.5**; Feral Swipe first after the stand / creatures **ref +9.4 s/18, ours +6.1 s/14**; Feral Incarnation: Avatar of Ashamane first after the stand / creatures **ref +5.0 s/17, ours +7.6 s/14.0**; Feral Tiger's Fury first after the stand / creatures **ref +5.0 s/17, ours +7.7 s/14.0**; Outlaw Blade Flurry first after the stand / creatures **ref +5.9 s/17, ours +7.4 s/12**; Outlaw Killing Spree first after the stand / creatures **ref +2.3 s/12, ours +8.6 s/15.0**; Outlaw Blade Rush first after the stand / creatures **ref +6.7 s/17, ours +8.5 s/14.0**; Outlaw Adrenaline Rush first after the stand / creatures **ref +1.9 s/12, ours +8.4 s/13.0**; Arms Bladestorm first after the stand / creatures **ref +5.5 s/17, ours +8.8 s/14.5**; Arms Cleave first after the stand / creatures **ref +0.1 s/6, ours +1.1 s/14.0**; Arms Avatar first after the stand / creatures **ref +4.7 s/17, ours +8.3 s/14.5**; Arms Colossus Smash first after the stand / creatures **ref +4.7 s/17, ours +8.6 s/14.5**; Arms Sweeping Strikes first after the stand / creatures **ref +21.1 s/14, ours +1.9 s/5**

### First damage on the new pack (s from the stand) and damage per second in the gather and the stack

| spec | ref first | ref gather /s | ref stack /s | ours first (median) | ours earliest | ours gather /s (median) | ours stack /s (median) |
|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | -9.60 | 26.5k | 852.2k | -17.2 | -21.5 | 35.7k | 670.6k |
| Shaman-Restoration | 3.00 | 0.00 | 117.4k | -13.5 | -19.7 | 10.8k | 91.3k |
| Druid-Feral | 1.40 | 0.00 | 2.55M | 0.30 | -5.62 | 0.00 | 1.65M |
| Rogue-Outlaw | -10.2 | 77.4k | 1.85M | -5.97 | -8.10 | 16.1k | 1.05M |
| Warrior-Arms | -4.00 | 4343.7 | 1.79M | -1.50 | -5.04 | 1427.9 | 1.31M |

### Burst and area casts around the stand: reference time/creatures, ours pooled

| spec | cast | ref (s from stand / creatures) | ref first after | ref creatures | ours before n | ours before creatures | ours after n | ours after creatures | ours first after (median per party) |
|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | Keg Smash | -10.1/3 -4.9/7 +0.1/13 +5.8/18 +10.6/18 +15.3/16 +19.3/15 +23.3/13 +28.1/14 | 0.10 | 13 | 20 | 3.00 | 34 | 14.0 | 5.64 |
| Monk-Brewmaster | Breath of Fire | -2.9/8 +3.8/16 +8.6/18 +13.3/18 +18.4/15 +21.4/14 +27.1/14 +29.1/14 | 3.80 | 16 | 1 | 8 | 35 | 14 | 4.38 |
| Monk-Brewmaster | Invoke Niuzao, the Black Ox | -0.9/8 | - | - | 0 | - | 12 | 10.0 | 0.50 |
| Shaman-Restoration | Chain Heal | +1.2/5 +2.4/7 +4.8/16 +14/17 +18.5/14 +20.2/14 +24.4/8 +28.8/0 | 1.20 | 5 | 3 | 1 | 34 | 9.00 | 7.38 |
| Druid-Feral | Primal Wrath | +5.4/17 +11.4/18 +21.4/14 | 5.40 | 17 | 0 | - | 29 | 15 | 10.3 |
| Druid-Feral | Frantic Frenzy | +6.4/18 | 6.40 | 18 | 0 | - | 6 | 14.5 | 9.24 |
| Druid-Feral | Swipe | +9.4/18 +16.4/16 +19.4/15 +22.4/14 +24.4/13 +27.4/14 +29.4/13 | 9.40 | 18 | 2 | 4.00 | 17 | 14 | 6.10 |
| Druid-Feral | Incarnation: Avatar of Ashamane | +5/17 | 5.00 | 17 | 0 | - | 12 | 14.0 | 7.55 |
| Druid-Feral | Tiger's Fury | +5/17 | 5.00 | 17 | 0 | - | 6 | 14.0 | 7.66 |
| Rogue-Outlaw | Blade Flurry | -2.7/10 +5.9/17 +9.9/14 +13.3/18 +19.3/14 +26/13 | 5.90 | 17 | 4 | 9.50 | 17 | 12 | 7.39 |
| Rogue-Outlaw | Killing Spree | +2.3/12 +16.5/15 | 2.30 | 12 | 0 | - | 20 | 15.0 | 8.57 |
| Rogue-Outlaw | Blade Rush | -0.7/11 +6.7/17 +14.1/18 +21.8/14 | 6.70 | 17 | 6 | 2.00 | 30 | 14.0 | 8.52 |
| Rogue-Outlaw | Adrenaline Rush | +1.9/12 +16.2/13 | 1.90 | 12 | 0 | - | 20 | 13.0 | 8.38 |
| Warrior-Arms | Bladestorm | +5.5/17 +15.8/16 | 5.50 | 17 | 0 | - | 18 | 14.5 | 8.83 |
| Warrior-Arms | Cleave | +0.1/6 +3.5/14 +8.9/18 +11.2/18 +13.5/18 +18.9/15 +21.8/14 +24.1/13 +26.4/13 +28.8/14 | 0.10 | 6 | 3 | 4 | 56 | 14.0 | 1.10 |
| Warrior-Arms | Avatar | +4.7/17 | 4.70 | 17 | 0 | - | 12 | 14.5 | 8.31 |
| Warrior-Arms | Colossus Smash | +4.7/17 | 4.70 | 17 | 0 | - | 6 | 14.5 | 8.56 |
| Warrior-Arms | Sweeping Strikes | -10.6/0 +21.1/14 | 21.1 | 14 | 3 | 4 | 5 | 5 | 1.88 |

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
| r24 run 50 ua | 11 | 5 | 27.7 |
| r24 run 50 ud | 16 | 7 | 36.1 |
| r24 run 50 uf | 9 | 4 | 25.7 |


## Healer: per-second timeline, heal targets, proactive casts, the projection against actual damage

- source: reference Rq8vjW6TXLaMwYPA#1 healer Shaman-Restoration: DamageTaken/Friendlies, Healing/Friendlies, Casts/Friendlies 14.3-62 s (gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s)
- source: ours r24 runs 50: the healer's Combat.heal.cast (the projection the heal pick read), Combat.heal.done, Combat.rotation.cast_verified, the members' Combat.damage.taken; 6 parties, chain begin - 2 s to stand + 31 s
- source: projection check: the pick's numbers against the target's damage in the next 2.5 s (`original`, pool ticks out) and the health removed (pool ticks in), % of max health; taken = amount + absorbed, pool ticks out
- headline: tank picks at the stand **24**; predicted loss % **40.6**; actual original % **165.6**; actual removed % **39.8**; projected 0 **0**; proactive share ref **0.20**; proactive share ours **0.43**

### Per-second timeline from the stand (2-s means; ours median over the parties)

| s from stand | ref party taken /s | ref healer effective /s | ours party taken /s | ours healer effective /s |
|---|---|---|---|---|
| -6..-4 | 0.00 | 0.00 | 263.7k | 62.3k |
| -4..-2 | 248.3k | 6307.0 | 364.5k | 75.6k |
| -2..+0 | 1.02M | 155.9k | 365.5k | 69.8k |
| +0..+2 | 1.57M | 432.9k | 359.4k | 228.5k |
| +2..+4 | 1.27M | 151.2k | 654.3k | 171.1k |
| +4..+6 | 1.41M | 246.7k | 570.2k | 206.1k |
| +6..+8 | 1.03M | 80.7k | 742.2k | 153.5k |
| +8..+10 | 3.06M | 1.08M | 1.18M | 240.9k |
| +10..+12 | 1.82M | 801.2k | 558.7k | 108.6k |
| +12..+14 | 2.39M | 691.3k | 1.49M | 181.6k |
| +14..+16 | 2.70M | 159.1k | 1.26M | 124.8k |
| +16..+18 | 2.39M | 451.7k | 1.25M | 154.2k |
| +18..+20 | 2.48M | 224.9k | 1.44M | 225.6k |
| +20..+22 | 3.26M | 386.7k | 1.81M | 201.4k |
| +22..+24 | 1.66M | 131.0k | 2.07M | 277.5k |
| +24..+26 | 2.02M | 396.0k | 2.39M | 281.2k |
| +26..+28 | 3.79M | 386.8k | 2.05M | 220.6k |
| +28..+30 | 1.39M | 133.1k | 1.63M | 189.3k |

### Heal targets, stand 0-30 s: share of the healer's effective healing by target role

| role | reference | ours |
|---|---|---|
| tank | 0.16 | 0.22 |
| healer | 0.61 | 0.31 |
| dps | 0.23 | 0.47 |

### Casts on a target at 90% health or more (proactive), stand 0-30 s

| side | proactive | casts with a known target health | share |
|---|---|---|---|
| reference | 4 | 20 | 0.20 |
| ours | 42 | 97 | 0.43 |

### Ours: projection at the heal pick against the damage that arrived (medians, % of max health)

Source: Combat.heal.cast against Combat.damage.taken in the next 2.5 s

| target | phase | picks | now % | projected % | predicted loss % | rate loss % | actual original % | actual removed % | projected 0 | swing term |
|---|---|---|---|---|---|---|---|---|---|---|
| dps Druid-Feral | gather | 5 | 77.5 | 77.5 | 0 | 0 | 0.00 | 0.00 | 0 | 0 |
| dps Druid-Feral | stand | 7 | 91.3 | 40.1 | 57.5 | 38.7 | 55.6 | 54.4 | 3 | 0 |
| dps Rogue-Outlaw | gather | 1 | 74.2 | 57.1 | 21.6 | 0 | 0.00 | 0.00 | 0 | 0 |
| dps Rogue-Outlaw | stand | 5 | 100 | 80.5 | 19.9 | 0 | 31.3 | 15.0 | 0 | 0 |
| dps Warrior-Arms | gather | 3 | 97.1 | 77.2 | 28.1 | 0 | 49.7 | 35.8 | 0 | 0 |
| dps Warrior-Arms | stand | 10 | 85.8 | 70.9 | 37.1 | 24.1 | 45.6 | 39.5 | 0 | 0 |
| healer Shaman-Restoration | gather | 8 | 96.2 | 85.9 | 20.6 | 0.00 | 27.7 | 16.8 | 0 | 0 |
| healer Shaman-Restoration | stand | 16 | 88.0 | 74.1 | 40.8 | 34.5 | 45.4 | 41.8 | 1 | 0 |
| tank Monk-Brewmaster | gather | 3 | 87.9 | 81.4 | 7.01 | 7.01 | 35.4 | 16.5 | 0 | 1 |
| tank Monk-Brewmaster | stand | 24 | 99.9 | 84.6 | 40.6 | 22.6 | 165.6 | 39.8 | 0 | 22 |


## The tank's gather: casts per category, walk speed, first damage to the stand

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster: Casts/Friendlies 16.3-31 s; positions from every cached page with resources; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours r24 runs 50: the tank's rotation, cooldown, walk (move_ability ok), kick, item and chain (draw, tag_cast, ring) casts, the same spell within 0.35 s once; event x/y; chain begin to stand (no stand: to the wipe, the tank's death or begin + 60 s); 6 parties
- source: categories: the tool's spec table (present), DB2 spell effects for the rest; speed = distance per second between position samples, seconds under 40 yd/s
- headline: walk speed ref yd/s **11.8**; walk speed ours yd/s **10.9**; mitigation/control ref /s **0.14**; mitigation/control ours /s **0.14**

### Casts per second of the gather by category (reference 14.7 s; ours 108 party-s over 6 parties)

| category | reference /s | ours /s | ratio |
|---|---|---|---|
| tag/damage | 0.48 | 0.41 | 0.85 |
| mobility | 0.27 | 0.26 | 0.95 |
| mitigation/control | 0.14 | 0.14 | 1.02 |
| other | 0.07 | 0.00 | 0.00 |

### Walk

| term | reference | ours (median) | ratio |
|---|---|---|---|
| tank speed median yd/s | 11.8 | 10.9 | 0.92 |
| gather length s (begin to stand) | 14.7 | 19.8 | 1.35 |
| first damage to stand s | - | 17.2 | - |
| tank health % at the stand | - | 72.3 | - |

### Casts per second by spell

| spell | category | reference /s | ours /s | ours per party |
|---|---|---|---|---|
| Roll | mobility | 0.20 | 0.20 | 3.67 |
| Keg Smash | tag/damage | 0.14 | 0.18 | 3.33 |
| Provoke | tag/damage | 0.14 | 0.09 | 1.67 |
| Spinning Crane Kick | tag/damage | 0.07 | 0.06 | 1.17 |
| Tiger's Lust | mobility | 0.07 | 0.06 | 1.00 |
| Blackout Kick | tag/damage | 0.07 | 0.04 | 0.67 |
| Purifying Brew | mitigation/control | 0.07 | 0.04 | 0.67 |
| Breath of Fire | tag/damage | 0.07 | 0.01 | 0.17 |
| Voracious Heart of Ula'tek | other | 0.07 | 0.00 | 0.00 |
| Invoke Niuzao, the Black Ox | mitigation/control | 0.07 | 0.00 | 0.00 |
| Ring of Peace | mitigation/control | 0.00 | 0.05 | 0.83 |
| Spear Hand Strike | mitigation/control | 0.00 | 0.03 | 0.50 |
| Fortifying Brew | mitigation/control | 0.00 | 0.02 | 0.33 |
| Chi Burst | tag/damage | 0.00 | 0.02 | 0.33 |
| Celestial Infusion | mitigation/control | 0.00 | 0.01 | 0.17 |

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
- source: ours r24 runs 50: the tank's rows with x/y, Combat.spacing.posture geometry rows (x, y, facing, one target); 6 parties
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
| 45.8 | stand | 2.85 | -36 | 18 | 18 | 17 | 1.31 | 4.66 | 134 |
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
| 51.8 | stand | 1.91 | -166 | 15 | 13 | 0 | 3.15 | 5.02 | -21 |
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
| stand | 58 | 2.14 | 45 | 4 | 51 | 44 | 2.64 | 18 | 8.80 |

### Pack spread (yd) after the stand

| +0 s | +4 s | +8 s |
|---|---|---|
| - | 5.45 | 4.51 |

Note: ours: no positions in telemetry (needs a facing for the tank at each sample, and x, y and health for every creature around it: Combat.spacing.posture geometry carries the bot's facing and one target's position only; no row carries the pack). In the window: 25313 tank rows with x/y, 0 with a facing, 0 creature positions over 6 parties

## Enemy casts begun, interrupted, stopped and completed per caster

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Enemies (begincast, cast) and Interrupts/Friendlies, fight 0-270.003 s
- source: ours r24 runs 50: Combat.timeline.enemy_cast_begin / enemy_cast of the party's instance, the members' Combat.rotation.interrupt_outcome; 6 parties, run
- source: completed = a cast with a begincast of the same unit within 15 s before; stopped = begun - interrupted - completed
- headline: interrupted share ref **0.58**; interrupted share ours **0.39**

### Per caster: reference counts, ours per party

| caster (entry) | ref begun | ref interrupted | ref completed | ref stopped | ref int share | ours begun | ours interrupted | ours completed | ours stopped | ours int share | ours kicks on no cast |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Earthwhisper Tender (241814) | 41 | 34 | 1 | 6 | 0.83 | 56.8 | 34.7 | 11.8 | 10.3 | 0.61 | 0.00 |
| Spirit of Hunger (245855) | 9 | 0 | 9 | 0 | 0.00 | 16.0 | 0.00 | 15.7 | 0.33 | 0.00 | 0.00 |
| Starvation Effigy (245567) | 8 | 0 | 3 | 5 | 0.00 | 12.0 | 0.00 | 4.00 | 8.00 | 0.00 | 0.00 |
| The Hoardmonger (241812) | 0 | 0 | 0 | 0 | - | 4.67 | 0.00 | 4.50 | 0.17 | 0.00 | 0.00 |
| Keen-Eyed Striker (245752) | 1 | 0 | 1 | 0 | 0.00 | 0.67 | 0.67 | 0.00 | 0.00 | 1.00 | 0.00 |


## Every ability's casts per minute per spec, reference against ours

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Friendlies (type cast, the same ability within 250 ms once), fight 0-270.003 s
- source: ours r24 runs 50: rotation, heal, cooldown, kick, item, lust, chain and walk casts (the same spell within 0.35 s once); 6 parties, run
- source: cpm = casts per minute of the window; never cast = the reference casts it and ours never does; abilities of the same name merge
- headline: abilities the reference casts and ours never does **18**

### Monk-Brewmaster: casts per minute (reference 4.5 min; ours 71.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 121253 | Keg Smash | 10.4 | 8.66 | 0.83 |  |
| 205523 | Blackout Kick | 9.56 | 9.32 | 0.98 |  |
| 115181 | Breath of Fire | 9.33 | 7.89 | 0.84 |  |
| 100780 | Tiger Palm | 8.89 | 8.17 | 0.92 |  |
| 119582 | Purifying Brew | 9.11 | 7.93 | 0.87 |  |
| 1241059 | Celestial Infusion | 2.67 | 2.42 | 0.91 |  |
| 109132 | Roll | 3.11 | 0.79 | 0.25 |  |
| 115546 | Provoke | 2.44 | 1.05 | 0.43 |  |
| 116705 | Spear Hand Strike | 2.22 | 0.93 | 0.42 |  |
| 123986 | Chi Burst | 1.33 | 0.96 | 0.72 |  |
| 115399 | Black Ox Brew | 0.89 | 0.89 | 1.00 |  |
| 377081 | Harpoon | 1.33 | 0.00 | 0.00 | never cast |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.63 | 1.42 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.44 | 0.48 | 1.08 |  |
| 322109 | Touch of Death | 0.44 | 0.38 | 0.85 |  |
| 119381 | Leg Sweep | 0.22 | 0.56 | 2.53 |  |
| 116841 | Tiger's Lust | 0.67 | 0.11 | 0.17 |  |
| 115078 | Paralysis | 0.44 | 0.32 | 0.73 |  |
| 115203 | Fortifying Brew | 0.44 | 0.22 | 0.51 |  |
| 116844 | Ring of Peace | 0.44 | 0.08 | 0.19 |  |
| 322101 | Expel Harm | 0.44 | 0.00 | 0.00 | never cast |
| 1236616 | Light's Potential | 0.22 | 0.21 | 0.95 |  |
| 322729 | Spinning Crane Kick | 0.22 | 0.14 | 0.63 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.04 | 0.19 |  |
| 218164 | Detox | 0.00 | 0.22 | - | ours-only |

### Shaman-Restoration: casts per minute (reference 4.5 min; ours 71.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 61295 | Riptide | 5.56 | 6.35 | 1.14 |  |
| 1064 | Chain Heal | 6.67 | 4.64 | 0.70 |  |
| 77472 | Healing Wave | 7.33 | 3.35 | 0.46 |  |
| 5394 | Healing Stream Totem | 2.44 | 3.04 | 1.24 |  |
| 188443 | Chain Lightning | 1.33 | 2.97 | 2.22 |  |
| 444995 | Surging Totem | 1.78 | 1.53 | 0.86 |  |
| 73685 | Unleash Life | 1.56 | 1.36 | 0.88 |  |
| 108287 | Totemic Projection | 1.56 | 0.56 | 0.36 |  |
| 8004 | Healing Surge | 0.00 | 2.08 | - | ours-only |
| 51505 | Lava Burst | 0.44 | 1.50 | 3.38 |  |
| 1267068 | Stormstream Totem | 0.67 | 1.17 | 1.75 |  |
| 378081 | Nature's Swiftness | 0.67 | 1.04 | 1.56 |  |
| 470411 | Flame Shock | 0.44 | 1.05 | 2.37 |  |
| 77130 | Purify Spirit | 0.89 | 0.49 | 0.55 |  |
| 188196 | Lightning Bolt | 0.44 | 0.93 | 2.09 |  |
| 1239490 | Placing Offering | 1.11 | 0.00 | 0.00 | never cast |
| 58875 | Spirit Walk | 0.67 | 0.41 | 0.61 |  |
| 2645 | Ghost Wolf | 0.67 | 0.31 | 0.46 |  |
| 1291894 | Soulcoiler Ritual Vessel | 0.44 | 0.45 | 1.01 |  |
| 108280 | Healing Tide Totem | 0.44 | 0.44 | 0.98 |  |
| 57994 | Wind Shear | 0.44 | 0.37 | 0.82 |  |
| 108271 | Astral Shift | 0.22 | 0.56 | 2.53 |  |
| 79206 | Spiritwalker's Grace | 0.44 | 0.32 | 0.73 |  |
| 98008 | Spirit Link Totem | 0.22 | 0.31 | 1.39 |  |
| 33697 | Blood Fury | 0.44 | 0.00 | 0.00 | never cast |
| 188389 | Flame Shock | 0.44 | 0.00 | 0.00 | never cast |
| 377081 | Harpoon | 0.44 | 0.00 | 0.00 | never cast |
| 1295132 | Liquid Luster | 0.22 | 0.17 | 0.76 |  |
| 2825 | Bloodlust | 0.22 | 0.14 | 0.63 |  |
| 1291791 | Drink | 0.00 | 0.27 | - | ours-only |
| 462854 | Skyfury | 0.00 | 0.24 | - | ours-only |
| 192077 | Wind Rush Totem | 0.22 | 0.00 | 0.00 | never cast |
| 1239001 | Gather Berries | 0.22 | 0.00 | 0.00 | never cast |
| 1295247 | Concentrated Silvermoon Health Potio | 0.00 | 0.15 | - | ours-only |
| 192058 | Capacitor Totem | 0.00 | 0.06 | - | ours-only |
| 383013 | Poison Cleansing Totem | 0.00 | 0.04 | - | ours-only |
| 52127 | Water Shield | 0.00 | 0.01 | - | ours-only |
| 1231411 | Recuperate | 0.00 | 0.01 | - | ours-only |

### Druid-Feral: casts per minute (reference 4.5 min; ours 71.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 106785 | Swipe | 14.0 | 5.45 | 0.39 |  |
| 1822 | Rake | 6.89 | 5.34 | 0.78 |  |
| 22568 | Ferocious Bite | 8.00 | 3.61 | 0.45 |  |
| 285381 | Primal Wrath | 5.11 | 3.22 | 0.63 |  |
| 441591 | Ravage | 4.89 | 2.99 | 0.61 |  |
| 5221 | Shred | 0.00 | 4.71 | - | ours-only |
| 5217 | Tiger's Fury | 1.33 | 1.36 | 1.02 |  |
| 106839 | Skull Bash | 2.00 | 0.60 | 0.30 |  |
| 93985 | Skull Bash | 2.00 | 0.00 | 0.00 | never cast |
| 1243807 | Frantic Frenzy | 0.89 | 0.91 | 1.03 |  |
| 252216 | Tiger Dash | 0.67 | 0.65 | 0.97 |  |
| 5487 | Bear Form | 0.22 | 0.98 | 4.43 |  |
| 22812 | Barkskin | 0.44 | 0.62 | 1.39 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.44 | 0.56 | 1.27 |  |
| 102547 | Prowl | 0.44 | 0.56 | 1.27 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.56 | 1.27 |  |
| 1079 | Rip | 0.00 | 0.89 | - | ours-only |
| 2782 | Remove Corruption | 0.22 | 0.65 | 2.91 |  |
| 77764 | Stampeding Roar | 0.44 | 0.30 | 0.66 |  |
| 768 | Cat Form | 0.00 | 0.73 | - | ours-only |
| 2908 | Soothe | 0.22 | 0.31 | 1.39 |  |
| 61336 | Survival Instincts | 0.22 | 0.27 | 1.20 |  |
| 5215 | Prowl | 0.44 | 0.00 | 0.00 | never cast |
| 1236994 | Potion of Recklessness | 0.22 | 0.17 | 0.76 |  |
| 22842 | Frenzied Regeneration | 0.22 | 0.13 | 0.57 |  |
| 1261867 | Heart of the Wild | 0.00 | 0.34 | - | ours-only |
| 99 | Incapacitating Roar | 0.22 | 0.04 | 0.19 |  |
| 1239490 | Placing Offering | 0.22 | 0.00 | 0.00 | never cast |
| 58984 | Shadowmeld | 0.22 | 0.00 | 0.00 | never cast |
| 1271538 | Burn Incense | 0.22 | 0.00 | 0.00 | never cast |
| 1126 | Mark of the Wild | 0.00 | 0.21 | - | ours-only |
| 1295247 | Concentrated Silvermoon Health Potio | 0.00 | 0.11 | - | ours-only |
| 1291791 | Drink | 0.00 | 0.03 | - | ours-only |

### Rogue-Outlaw: casts per minute (reference 4.5 min; ours 71.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 315341 | Between the Eyes | 9.56 | 7.77 | 0.81 |  |
| 193315 | Sinister Strike | 9.78 | 7.44 | 0.76 |  |
| 2098 | Dispatch | 8.00 | 7.49 | 0.94 |  |
| 185763 | Pistol Shot | 8.67 | 5.52 | 0.64 |  |
| 13877 | Blade Flurry | 6.44 | 2.94 | 0.46 |  |
| 271877 | Blade Rush | 4.22 | 2.91 | 0.69 |  |
| 426586 | Blade Flurry | 6.44 | 0.00 | 0.00 | never cast |
| 2983 | Sprint | 3.33 | 0.66 | 0.20 |  |
| 441776 | Coup de Grace | 2.00 | 1.74 | 0.87 |  |
| 1966 | Feint | 0.67 | 2.18 | 3.27 |  |
| 1766 | Kick | 2.22 | 0.55 | 0.25 |  |
| 13750 | Adrenaline Rush | 1.33 | 1.39 | 1.04 |  |
| 51690 | Killing Spree | 1.33 | 1.35 | 1.01 |  |
| 1214909 | Roll the Bones | 0.89 | 1.74 | 1.96 |  |
| 1224098 | Tricks of the Trade | 0.67 | 0.83 | 1.24 |  |
| 195457 | Grappling Hook | 1.33 | 0.00 | 0.00 | never cast |
| 381989 | Keep It Rolling | 0.67 | 0.28 | 0.42 |  |
| 1784 | Stealth | 0.67 | 0.00 | 0.00 | never cast |
| 5938 | Shiv | 0.44 | 0.20 | 0.44 |  |
| 31224 | Cloak of Shadows | 0.22 | 0.35 | 1.58 |  |
| 1277933 | Preparation | 0.22 | 0.27 | 1.20 |  |
| 6770 | Sap | 0.44 | 0.00 | 0.00 | never cast |
| 1295132 | Liquid Luster | 0.22 | 0.17 | 0.76 |  |
| 185311 | Crimson Vial | 0.00 | 0.37 | - | ours-only |
| 408 | Kidney Shot | 0.22 | 0.11 | 0.51 |  |
| 5277 | Evasion | 0.00 | 0.27 | - | ours-only |
| 315496 | Slice and Dice | 0.22 | 0.01 | 0.06 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.00 | 0.10 | - | ours-only |
| 2094 | Blind | 0.00 | 0.10 | - | ours-only |

### Warrior-Arms: casts per minute (reference 4.5 min; ours 71.1 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 281000 | Execute | 12.2 | 8.50 | 0.70 |  |
| 845 | Cleave | 12.0 | 6.23 | 0.52 |  |
| 12294 | Mortal Strike | 9.78 | 4.27 | 0.44 |  |
| 7384 | Overpower | 8.00 | 4.71 | 0.59 |  |
| 6552 | Pummel | 2.44 | 0.62 | 0.25 |  |
| 23920 | Spell Reflection | 1.56 | 1.24 | 0.80 |  |
| 260708 | Sweeping Strikes | 1.78 | 1.00 | 0.56 |  |
| 167105 | Colossus Smash | 1.33 | 1.35 | 1.01 |  |
| 446035 | Bladestorm | 1.56 | 1.11 | 0.71 |  |
| 386208 | Defensive Stance | 0.67 | 1.24 | 1.86 |  |
| 386164 | Battle Stance | 0.67 | 1.19 | 1.79 |  |
| 107574 | Avatar | 0.67 | 0.87 | 1.31 |  |
| 1269383 | Heroic Strike | 0.44 | 1.03 | 2.31 |  |
| 126664 | Charge | 0.22 | 0.98 | 4.43 |  |
| 52174 | Heroic Leap | 0.44 | 0.65 | 1.45 |  |
| 1464 | Slam | 0.44 | 0.56 | 1.27 |  |
| 118038 | Die by the Sword | 0.44 | 0.49 | 1.11 |  |
| 202168 | Impending Victory | 0.22 | 0.28 | 1.27 |  |
| 97462 | Rallying Cry | 0.22 | 0.22 | 1.01 |  |
| 1295132 | Liquid Luster | 0.22 | 0.17 | 0.76 |  |
| 107570 | Storm Bolt | 0.22 | 0.15 | 0.70 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.10 | 0.44 |  |
| 100 | Charge | 0.22 | 0.00 | 0.00 | never cast |
| 6673 | Battle Shout | 0.00 | 0.18 | - | ours-only |
| 46968 | Shockwave | 0.00 | 0.06 | - | ours-only |


