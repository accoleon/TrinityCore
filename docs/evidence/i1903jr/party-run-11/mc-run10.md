# mplus-compare: Rq8vjW6TXLaMwYPA#1 against run10

Command: `mplus-compare all --ref 26582959 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903jr/unpacked/run10.sqlite:5 --level 24 --out /home/accoleon/wowmidnight-runtime/evidence/i1903jr/work/mc10`

## Largest gaps

Ranked by the shortfall |1 - ours/reference| times the reference value's share of its table (a term where ours is ahead is not listed).

| # | section | what | reference | ours | ratio | weight | source |
|---|---|---|---|---|---|---|---|
| 1 | audit | Rogue-Outlaw Blade Flurry /cs | 445.4k | 139.4k | 0.31 | 0.56 | audit ability table |
| 2 | audit | Shaman-Restoration Acid Rain /cs | 61.7k | 36.7k | 0.60 | 0.81 | audit ability table |
| 3 | audit | Druid-Feral damage per in-combat second | 1.23M | 404.2k | 0.33 | 0.36 | audit: fight 0-270.003 s |
| 4 | gather | Druid-Feral stack damage /s | 2.55M | 1.21M | 0.47 | 0.36 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 5 | census | Druid-Feral Swipe cpm | 14.0 | 4.82 | 0.34 | 0.28 | census |
| 6 | audit | Druid-Feral Rip /cs | 292.9k | 75.5k | 0.26 | 0.24 | audit ability table |
| 7 | audit | Warrior-Arms damage per in-combat second | 929.7k | 476.6k | 0.51 | 0.27 | audit: fight 0-270.003 s |
| 8 | audit | Warrior-Arms Reap the Storm /cs | 184.5k | 66.4k | 0.36 | 0.20 | audit ability table |
| 9 | audit | Rogue-Outlaw damage per in-combat second | 794.2k | 362.9k | 0.46 | 0.23 | audit: fight 0-270.003 s |
| 10 | survival | tank Stagger cleared /s | 913.3k | 306.7k | 0.34 | 0.18 | survival: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 11 | census | Shaman-Restoration Healing Wave cpm | 7.33 | 2.89 | 0.39 | 0.19 | census |
| 12 | gather | Warrior-Arms stack damage /s | 1.79M | 979.5k | 0.55 | 0.25 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 13 | audit | Druid-Feral Rampant Ferocity /cs | 184.8k | 50.5k | 0.27 | 0.15 | audit ability table |
| 14 | gather | Rogue-Outlaw stack damage /s | 1.85M | 1.10M | 0.59 | 0.26 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 15 | audit | Monk-Brewmaster Harmonic Surge /cs | 63.1k | 23.4k | 0.37 | 0.15 | audit ability table |
| 16 | census | Warrior-Arms Mortal Strike cpm | 9.78 | 4.61 | 0.47 | 0.17 | census |
| 17 | census | Rogue-Outlaw Blade Flurry cpm | 6.44 | 0.00 | 0.00 | 0.09 | census |
| 18 | audit | Warrior-Arms Cleave /cs | 121.0k | 43.6k | 0.36 | 0.13 | audit ability table |
| 19 | tank-gather | tank walk speed | 11.8 | 10.9 | 0.92 | 1.00 | tank-gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 20 | census | Warrior-Arms Cleave cpm | 12.0 | 7.55 | 0.63 | 0.21 | census |
| 21 | audit | Warrior-Arms Bladestorm /cs | 131.8k | 58.6k | 0.44 | 0.14 | audit ability table |
| 22 | audit | Druid-Feral Frantic Frenzy /cs | 118.6k | 25.0k | 0.21 | 0.10 | audit ability table |
| 23 | audit | Druid-Feral Dreadful Wound /cs | 117.6k | 25.8k | 0.22 | 0.10 | audit ability table |
| 24 | audit | Warrior-Arms Dreadnaught /cs | 91.9k | 29.7k | 0.32 | 0.10 | audit ability table |
| 25 | kicks | Earthwhisper Tender interrupted share | 0.83 | 0.77 | 0.93 | 1.00 | kicks table |

## Damage per in-combat second per spec and ability

- source: reference Rq8vjW6TXLaMwYPA#1 DamageDone/Friendlies and Casts/Friendlies events, fight 0-270.003 s
- source: ours run10 runs 5: Combat.damage.done (target_entry > 0), Combat.rotation.cast_verified / cast_unverified (not-cast reasons out), Combat.heal.cast of unverified spells; 6 parties, window run
- source: in-combat seconds: a player's damage and cast times merged where <= 5 s apart, +1 s per interval (both sides)
- headline: party ratio **0.44**; Monk-Brewmaster ratio **0.54**; Shaman-Restoration ratio **0.86**; Druid-Feral ratio **0.33**; Rogue-Outlaw ratio **0.46**; Warrior-Arms ratio **0.51**

### Per spec, reference against ours pooled over the parties

Source: tgt/s = distinct hostile targets damaged per 1-s bin with damage; 7+ tgt = only the 1-s bins with 7 or more targets

| spec | ref dmg | ref cs | ref /cs | ours dmg/party | ours cs/party | ours /cs | ratio /cs | tgt/s ref | tgt/s ours | ref /s 7+ tgt | ours /s 7+ tgt | ratio 7+ tgt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | 101192257 | 248.2 | 407.8k | 286.57M | 1313.1 | 218.2k | 0.54 | 9.71 | 3.24 | 510.7k | 481.6k | 0.94 |
| Shaman-Restoration | 17518156 | 229.5 | 76.3k | 86.05M | 1317.8 | 65.3k | 0.86 | 5.60 | 2.57 | 234.2k | 225.2k | 0.96 |
| Druid-Feral | 254885533 | 207.6 | 1.23M | 488.39M | 1208.3 | 404.2k | 0.33 | 10.0 | 3.20 | 1.51M | 1.09M | 0.72 |
| Rogue-Outlaw | 188189442 | 236.9 | 794.2k | 460.09M | 1267.8 | 362.9k | 0.46 | 9.06 | 2.97 | 1.04M | 1.02M | 0.98 |
| Warrior-Arms | 204436905 | 219.9 | 929.7k | 612.21M | 1284.6 | 476.6k | 0.51 | 9.78 | 3.09 | 1.15M | 1.23M | 1.07 |
| party (sum of /cs) | - | - | 3.44M | - | - | 1.53M | 0.44 | - | - | - | - | - |

### Per party: damage per in-combat second, sum of the matched specs

| party | window s | ends | sum /cs | of ref | Brewma | Restor | Feral | Outlaw | Arms |
|---|---|---|---|---|---|---|---|---|---|
| run10 run 5 wb | 345.7 | key start to first wipe | 2.30M | 0.67 | 325.5k | 77.7k | 621.1k | 583.7k | 687.5k |
| run10 run 5 wa | 167.8 | key start to first wipe | 2.09M | 0.61 | 348.8k | 87.3k | 624.3k | 343.9k | 688.0k |
| run10 run 5 wf | 1945.5 | key start to first wipe | 1.61M | 0.47 | 218.4k | 66.0k | 424.9k | 383.3k | 514.9k |
| run10 run 5 we | 2279.3 | key start to first wipe | 1.51M | 0.44 | 218.8k | 64.8k | 395.1k | 376.2k | 459.2k |
| run10 run 5 wd | 2404.0 | key start to first wipe | 1.45M | 0.42 | 205.6k | 65.9k | 376.2k | 351.1k | 449.4k |
| run10 run 5 wc | 2569.5 | key start to first wipe | 1.40M | 0.41 | 205.0k | 61.3k | 372.7k | 315.9k | 442.3k |

### Monk-Brewmaster: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1271011 | Harmonic Surge | 0.00 | - | 15.5 | 38.4k | 47.5 | 63.1k | 0.00 | - | 10.7 | 52.9k | 23.4k | 0.37 | 39.7k | low |
| 452333 | Overwhelming Force | 0.00 | - | 13.1 | 18.8k | 0.00 | 53.3k | 0.00 | - | 12.4 | 23.7k | 27.1k | 0.51 | 26.2k | low |
| 100780 | Tiger Palm | 9.67 | 1.00 | 7.19 | 181.9k | 35.0 | 29.3k | 11.0 | 0.98 | 13.3 | 160.0k | 28.9k | 0.99 | 405.4 |  |
| 121253 | Keg Smash | 11.4 | 8.98 | 8.13 | 19.5k | 39.8 | 33.2k | 11.7 | 3.36 | 8.77 | 29.2k | 19.1k | 0.58 | 14.0k | low |
| 205523 | Blackout Kick | 10.4 | 2.84 | 5.52 | 45.8k | 40.2 | 22.5k | 12.4 | 2.11 | 9.29 | 46.7k | 20.3k | 0.90 | 2236.8 |  |
| 196733 | Special Delivery | 0.00 | - | 7.27 | 13.1k | 43.9 | 29.6k | 0.00 | - | 5.36 | 12.5k | 11.7k | 0.39 | 17.9k | low |
| 1301418 | Aflame | 0.00 | - | 7.14 | 3276.2 | 43.1 | 29.1k | 0.00 | - | 3.75 | 2847.5 | 8185.3 | 0.28 | 20.9k | low |
| 450763 | Aspect of Harmony | 0.00 | - | 3.43 | 3228.5 | 0.00 | 14.0k | 0.00 | - | 7.85 | 8560.5 | 17.1k | 1.22 | -3141.0 |  |
| 1292919 | Coalescence | 0.00 | - | 5.39 | 2983.6 | 0.00 | 22.0k | 0.00 | - | 3.91 | 4399.5 | 8532.8 | 0.39 | 13.5k | low |
| 1265133 | Empty Barrel | 0.00 | - | 4.74 | 57.1k | 48.8 | 19.3k | 0.00 | - | 4.95 | 54.8k | 10.8k | 0.56 | 8517.1 | low |
| 115181 | Breath of Fire | 10.2 | 9.29 | 4.50 | 11.7k | 44.4 | 18.3k | 11.2 | 3.26 | 4.42 | 15.8k | 9636.9 | 0.53 | 8703.2 | low |
| 148135 | Chi Burst | 0.00 | 10.5 | 5.01 | 80.5k | 42.9 | 20.4k | 0.00 | 2.25 | 2.05 | 82.1k | 4472.4 | 0.22 | 16.0k | low |
| 387621 | Dragonfire Brew | 0.00 | - | 3.90 | 5330.1 | 45.0 | 15.9k | 0.00 | - | 2.30 | 4540.1 | 5023.0 | 0.32 | 10.9k | low |
| 322109 | Touch of Death | 0.48 | 1.00 | 1.71 | 865.0k | 0.00 | 6971.4 | 0.50 | 1.00 | 3.23 | 841.3k | 7047.7 | 1.01 | -76.3 |  |
| 227291 | [pet] Stomp | 0.00 | - | 2.39 | 18.2k | 45.1 | 9761.6 | 0.00 | - | 0.63 | 16.8k | 1376.7 | 0.14 | 8384.9 | low |
| 0 | Melee | 0.00 | - | 1.11 | 14.8k | 42.1 | 4544.8 | 0.00 | - | 1.90 | 13.3k | 4153.1 | 0.91 | 391.7 |  |
| 123725 | Breath of Fire | 0.00 | 22.0 | 1.52 | 1660.0 | 44.2 | 6194.3 | 0.00 | 7.00 | 0.76 | 1274.4 | 1667.6 | 0.27 | 4526.7 | low |
| 1301619 | Fiery Shrapnel | 0.00 | - | 1.27 | 3194.1 | 45.4 | 5161.4 | 0.00 | - | 1.11 | 3903.8 | 2428.4 | 0.47 | 2733.0 | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.64 | 7956.6 | 40.7 | 2597.1 | 0.00 | - | 0.65 | 9206.3 | 1408.0 | 0.54 | 1189.0 | low |
| 1305374 | Devour Morsel | 0.00 | - | 0.22 | 15.6k | 42.9 | 880.6 | 0.00 | - | 0.70 | 17.4k | 1537.5 | 1.75 | -656.9 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.16 | 6293.5 | 0.00 | 659.4 | 0.00 | - | 0.57 | 8385.2 | 1251.6 | 1.90 | -592.2 |  |
| 0 | [pet] Melee | 0.00 | - | 0.10 | 3450.1 | 43.3 | 417.1 | 0.00 | - | 0.65 | 14.4k | 1422.5 | 3.41 | -1005.4 |  |
| 450820 | Purified Spirit | - | - | - | - | - | - | 0.00 | - | 0.53 | 24.6k | 1165.0 | - | -1165.0 | ours-only |
| 1287663 | Rune of Lingering | 0.00 | - | 0.07 | 392.9 | 0.00 | 280.3 | 0.00 | - | 0.15 | 376.0 | 325.7 | 1.16 | -45.5 |  |
| 107270 | Spinning Crane Kick | 0.00 | 19.0 | 0.04 | 2312.0 | 63.2 | 177.0 | 0.00 | 23.0 | 0.04 | 4721.4 | 82.7 | 0.47 | 94.3 | low |
| 116844 | Ring of Peace | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 123986 | Chi Burst | 1.45 | 0.00 | 0.00 | - | - | 0.00 | 1.45 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 1.45 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 119381 | Leg Sweep | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 0.77 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1241059 | Celestial Infusion | 2.90 | 0.00 | 0.00 | - | - | 0.00 | 3.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 119582 | Purifying Brew | 9.91 | 0.00 | 0.00 | - | - | 0.00 | 10.4 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322101 | Expel Harm | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.08 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 115399 | Black Ox Brew | 0.97 | 0.00 | 0.00 | - | - | 0.00 | 1.20 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 218164 | Detox | - | - | - | - | - | - | 0.27 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1236616 | Light's Potential | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115078 | Paralysis | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.34 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 116841 | Tiger's Lust | 0.73 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115546 | Provoke | 2.66 | 0.00 | 0.00 | - | - | 0.00 | 1.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 116705 | Spear Hand Strike | 2.42 | 0.00 | 0.00 | - | - | 0.00 | 0.85 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322729 | Spinning Crane Kick | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 0.05 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.61 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 109132 | Roll | 3.38 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 115203 | Fortifying Brew | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.17 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Shaman-Restoration: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 378597 | Acid Rain | 0.00 | - | 80.8 | 22.5k | 40.7 | 61.7k | 0.00 | - | 56.3 | 21.1k | 36.7k | 0.60 | 25.0k | low |
| 188443 | Chain Lightning | 1.57 | 3.00 | 9.28 | 90.3k | 66.7 | 7083.4 | 5.99 | 2.67 | 28.0 | 68.5k | 18.3k | 2.58 | -11.2k |  |
| 285452 | Lava Burst | 0.00 | 1.00 | 1.87 | 163.9k | 100.0 | 1428.6 | 0.00 | 0.89 | 7.73 | 155.3k | 5046.3 | 3.53 | -3617.7 |  |
| 1310209 | Void Eruption | 0.00 | - | 6.22 | 5065.0 | 41.4 | 4744.8 | 0.00 | - | 2.46 | 5719.2 | 1605.0 | 0.34 | 3139.7 | low |
| 188196 | Lightning Bolt | 0.52 | 1.00 | 1.20 | 104.8k | 50.0 | 913.7 | 1.12 | 0.98 | 2.85 | 101.6k | 1864.0 | 2.04 | -950.3 |  |
| 188389 | Flame Shock | 0.52 | 8.50 | 0.55 | 5648.2 | 29.4 | 418.4 | 0.00 | 9.19 | 2.39 | 6103.9 | 1560.9 | 3.73 | -1142.5 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.03 | 5874.0 | 0.00 | 25.6 | 0.00 | - | 0.21 | 7239.0 | 136.4 | 5.33 | -110.8 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.01 | 367.0 | 0.00 | 9.59 | 0.00 | - | 0.07 | 376.0 | 46.9 | 4.89 | -37.3 |  |
| 0 | Melee | - | - | - | - | - | - | 0.00 | - | 0.02 | 425.8 | 12.1 | - | -12.1 | ours-only |
| 470411 | Flame Shock | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.67 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239001 | Gather Berries | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1064 | Chain Heal | 8.10 | 0.00 | 0.00 | - | - | 0.00 | 6.00 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 462854 | Skyfury | - | - | - | - | - | - | 0.11 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 98008 | Spirit Link Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.26 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 383013 | Poison Cleansing Totem | - | - | - | - | - | - | 0.07 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 108271 | Astral Shift | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.28 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108280 | Healing Tide Totem | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77472 | Healing Wave | 8.63 | 0.00 | 0.00 | - | - | 0.00 | 3.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 8004 | Healing Surge | - | - | - | - | - | - | 2.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1267068 | Stormstream Totem | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.51 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77130 | Purify Spirit | 1.05 | 0.00 | 0.00 | - | - | 0.00 | 0.93 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192077 | Wind Rush Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 73685 | Unleash Life | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 1.75 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 378081 | Nature's Swiftness | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 0.97 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1295132 | Liquid Luster | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192058 | Capacitor Totem | - | - | - | - | - | - | 0.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 51505 | Lava Burst | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 2.19 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 33697 | Blood Fury | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.38 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 61295 | Riptide | 6.54 | 0.00 | 0.00 | - | - | 0.00 | 7.91 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 57994 | Wind Shear | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.25 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5394 | Healing Stream Totem | 2.88 | 0.00 | 0.00 | - | - | 0.00 | 3.87 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 444995 | Surging Totem | 2.09 | 0.00 | 0.00 | - | - | 0.00 | 2.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2645 | Ghost Wolf | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2825 | Bloodlust | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239490 | Placing Offering | 1.31 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 108287 | Totemic Projection | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 1.15 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 52127 | Water Shield | - | - | - | - | - | - | 0.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 79206 | Spiritwalker's Grace | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.20 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 58875 | Spirit Walk | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1291894 | Soulcoiler Ritual Vessel | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Druid-Feral: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1079 | Rip | 0.00 | - | 23.9 | 34.1k | 39.7 | 292.9k | 1.90 | 77.1 | 18.7 | 30.9k | 75.5k | 0.26 | 217.4k | low |
| 391710 | Rampant Ferocity | 0.00 | - | 15.1 | 60.4k | 45.5 | 184.8k | 0.00 | - | 12.5 | 87.5k | 50.5k | 0.27 | 134.3k | low |
| 1244079 | Frantic Frenzy | 0.00 | 153.8 | 9.66 | 40.1k | 37.7 | 118.6k | 0.00 | 33.3 | 6.19 | 31.1k | 25.0k | 0.21 | 93.6k | low |
| 441812 | Dreadful Wound | 0.00 | - | 9.58 | 30.0k | 45.5 | 117.6k | 0.00 | - | 6.39 | 28.4k | 25.8k | 0.22 | 91.8k | low |
| 441591 | Ravage | 6.36 | 11.0 | 6.28 | 65.8k | 37.9 | 77.0k | 5.35 | 3.18 | 8.05 | 114.6k | 32.5k | 0.42 | 44.5k | low |
| 155722 | Rake | 0.00 | 13.1 | 5.20 | 32.6k | 47.4 | 63.9k | 0.00 | 9.04 | 10.4 | 30.4k | 41.9k | 0.66 | 22.0k |  |
| 106785 | Swipe | 18.2 | 9.38 | 6.66 | 28.7k | 76.1 | 81.7k | 6.46 | 4.00 | 3.70 | 34.7k | 15.0k | 0.18 | 66.8k | low |
| 1263908 | Unseen Swipe | 0.00 | - | 6.42 | 23.7k | 43.0 | 78.8k | 0.00 | - | 4.38 | 31.9k | 17.7k | 0.22 | 61.1k | low |
| 391356 | Tear | 0.00 | - | 5.64 | 16.6k | 38.8 | 69.2k | 0.00 | - | 4.23 | 14.4k | 17.1k | 0.25 | 52.1k | low |
| 285381 | Primal Wrath | 6.65 | 10.3 | 4.26 | 45.6k | 43.7 | 52.3k | 3.91 | 4.74 | 3.43 | 44.9k | 13.9k | 0.27 | 38.4k | low |
| 22568 | Ferocious Bite | 10.4 | 1.00 | 3.23 | 228.5k | 38.9 | 39.6k | 7.53 | 0.98 | 5.86 | 193.0k | 23.7k | 0.60 | 15.9k | low |
| 0 | Melee | 0.00 | - | 1.35 | 12.5k | 44.6 | 16.6k | 0.00 | - | 4.23 | 13.0k | 17.1k | 1.03 | -554.1 |  |
| 1822 | Rake | 8.96 | 2.00 | 0.85 | 34.8k | 51.6 | 10.4k | 9.16 | 1.77 | 2.54 | 38.1k | 10.3k | 0.99 | 111.9 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.96 | 9825.5 | 44.8 | 11.7k | 0.00 | - | 0.64 | 11.0k | 2587.2 | 0.22 | 9148.6 | low |
| 5221 | Shred | - | - | - | - | - | - | 10.2 | 0.99 | 3.12 | 74.9k | 12.6k | - | -12.6k | ours-only |
| 1271863 | Unseen Slash | 0.00 | - | 0.07 | 27.1k | 28.6 | 912.5 | 0.00 | - | 2.61 | 37.0k | 10.6k | 11.6 | -9655.7 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.56 | 7064.1 | 37.8 | 6838.5 | 0.00 | - | 0.72 | 8409.8 | 2897.7 | 0.42 | 3940.8 | low |
| 1271636 | Twin Claw | 0.00 | - | 0.14 | 40.4k | 44.4 | 1751.3 | 0.00 | - | 0.91 | 44.9k | 3688.9 | 2.11 | -1937.6 |  |
| 1305374 | Devour Morsel | 0.00 | - | 0.12 | 20.4k | 53.3 | 1473.0 | 0.00 | - | 0.61 | 20.9k | 2473.4 | 1.68 | -1000.3 |  |
| 1263890 | Unseen Slash | 0.00 | - | 0.02 | 13.9k | 66.7 | 201.2 | 0.00 | - | 0.47 | 13.4k | 1892.9 | 9.41 | -1691.7 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.07 | 6104.0 | 0.00 | 882.0 | 0.00 | - | 0.28 | 6689.6 | 1135.9 | 1.29 | -253.9 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.03 | 381.0 | 0.00 | 372.5 | 0.00 | - | 0.09 | 376.0 | 350.1 | 0.94 | 22.4 |  |
| 1261867 | Heart of the Wild | - | - | - | - | - | - | 0.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1271538 | Burn Incense | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 58984 | Shadowmeld | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 252216 | Tiger Dash | 0.87 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61336 | Survival Instincts | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.29 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5215 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 106839 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | 0.89 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22812 | Barkskin | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.70 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.81 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 93985 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1126 | Mark of the Wild | - | - | - | - | - | - | 0.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1243807 | Frantic Frenzy | 1.16 | 0.00 | 0.00 | - | - | 0.00 | 1.45 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2782 | Remove Corruption | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.98 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 768 | Cat Form | - | - | - | - | - | - | 0.62 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 102547 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.81 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5487 | Bear Form | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.74 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 99 | Incapacitating Roar | 0.29 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77764 | Stampeding Roar | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2908 | Soothe | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22842 | Frenzied Regeneration | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239490 | Placing Offering | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5217 | Tiger's Fury | 1.73 | 0.00 | 0.00 | - | - | 0.00 | 2.15 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1236994 | Potion of Recklessness | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Rogue-Outlaw: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 22482 | Blade Flurry | 0.00 | 117.0 | 56.1 | 15.6k | 0.00 | 445.4k | 0.00 | 107.2 | 38.4 | 17.1k | 139.4k | 0.31 | 306.0k | low |
| 271881 | Blade Rush | 0.00 | 10.5 | 8.78 | 83.0k | 48.2 | 69.7k | 0.00 | 3.67 | 5.62 | 83.1k | 20.4k | 0.29 | 49.3k | low |
| 429951 | Blade Flurry | 0.00 | 3.74 | 6.36 | 55.1k | 48.8 | 50.5k | 0.00 | 3.69 | 3.74 | 48.1k | 13.6k | 0.27 | 36.9k | low |
| 0 | Melee | 0.00 | - | 3.21 | 10.7k | 45.4 | 25.5k | 0.00 | - | 7.05 | 12.8k | 25.6k | 1.00 | -104.5 |  |
| 315341 | Between the Eyes | 10.9 | 1.00 | 3.23 | 141.4k | 53.5 | 25.7k | 11.6 | 0.98 | 6.10 | 116.8k | 22.1k | 0.86 | 3539.7 |  |
| 86392 | Main Gauche | 0.00 | - | 3.25 | 35.0k | 44.6 | 25.8k | 0.00 | - | 5.62 | 29.8k | 20.4k | 0.79 | 5422.9 |  |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.52 | 143.5k | 54.5 | 20.0k | 0.00 | - | 3.92 | 140.4k | 14.2k | 0.71 | 5750.0 |  |
| 315585 | Instant Poison | 0.00 | - | 3.25 | 2442.4 | 47.3 | 25.8k | 0.00 | - | 2.02 | 1840.7 | 7338.2 | 0.28 | 18.5k | low |
| 57842 | Killing Spree | 0.00 | 7.83 | 1.80 | 71.9k | 44.7 | 14.3k | 0.00 | 8.08 | 4.50 | 63.0k | 16.3k | 1.15 | -2084.2 |  |
| 2098 | Dispatch | 9.12 | 1.00 | 1.97 | 102.7k | 52.8 | 15.6k | 10.5 | 0.97 | 4.10 | 87.9k | 14.9k | 0.95 | 720.6 |  |
| 57841 | Killing Spree | 0.00 | 8.00 | 1.73 | 67.9k | 35.4 | 13.7k | 0.00 | 8.11 | 4.50 | 62.8k | 16.3k | 1.19 | -2586.3 |  |
| 185763 | Pistol Shot | 14.2 | 1.00 | 0.95 | 31.8k | 69.6 | 7514.2 | 7.67 | 2.95 | 2.84 | 27.3k | 10.3k | 1.37 | -2794.1 |  |
| 441144 | Unseen Blade | 0.00 | - | 0.97 | 47.9k | 36.8 | 7688.4 | 0.00 | - | 2.52 | 46.3k | 9146.6 | 1.19 | -1458.2 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.61 | 5523.7 | 52.9 | 12.8k | 0.00 | - | 0.97 | 5764.1 | 3507.5 | 0.27 | 9314.3 | low |
| 1265918 | Scoundrel Strike | 0.00 | - | 0.91 | 39.6k | 51.2 | 7192.5 | 0.00 | - | 2.06 | 35.3k | 7462.7 | 1.04 | -270.2 |  |
| 1310209 | Void Eruption | 0.00 | - | 1.05 | 9544.6 | 52.4 | 8378.7 | 0.00 | - | 0.88 | 10.9k | 3195.7 | 0.38 | 5183.0 | low |
| 193315 | Sinister Strike | 11.1 | 1.00 | 0.49 | 20.8k | 40.9 | 3858.8 | 10.5 | 0.98 | 0.82 | 17.5k | 2989.7 | 0.77 | 869.1 |  |
| 462240 | Dispatch (Coup de Grace) | 0.00 | - | 0.38 | 78.7k | 33.3 | 2988.4 | 0.00 | - | 0.93 | 83.7k | 3377.5 | 1.13 | -389.1 |  |
| 1305395 | Breath of Corruption | 0.00 | - | 0.38 | 34.1k | 47.6 | 3024.1 | 0.00 | - | 0.60 | 38.4k | 2175.7 | 0.72 | 848.4 |  |
| 1306635 | Venomfang | 0.00 | - | 0.32 | 2368.8 | 46.3 | 2569.3 | 0.00 | - | 0.71 | 3072.5 | 2578.9 | 1.00 | -9.63 |  |
| 197834 | Sinister Strike | 0.00 | 0.43 | 0.19 | 18.7k | 31.6 | 1500.1 | 0.00 | 0.77 | 0.66 | 17.8k | 2393.8 | 1.60 | -893.7 |  |
| 462239 | Dispatch (Coup de Grace) | 0.00 | - | 0.22 | 46.4k | 44.4 | 1764.1 | 0.00 | - | 0.47 | 40.9k | 1716.0 | 0.97 | 48.1 |  |
| 462140 | Dispatch (Coup de Grace) | 0.00 | - | 0.20 | 42.2k | 33.3 | 1602.3 | 0.00 | - | 0.49 | 41.3k | 1770.8 | 1.11 | -168.5 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5969.0 | 0.00 | 831.3 | 0.00 | - | 0.35 | 7534.5 | 1256.9 | 1.51 | -425.6 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.05 | 373.5 | 0.00 | 357.8 | 0.00 | - | 0.09 | 376.0 | 337.4 | 0.94 | 20.4 |  |
| 5938 | Shiv | 0.51 | 1.00 | 0.01 | 8743.0 | 50.0 | 73.8 | 0.29 | 1.00 | 0.01 | 7210.7 | 35.1 | 0.48 | 38.7 | low |
| 51690 | Killing Spree | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 1.92 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5277 | Evasion | - | - | - | - | - | - | 0.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 185311 | Crimson Vial | - | - | - | - | - | - | 0.47 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13877 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | 4.57 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1966 | Feint | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.92 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2094 | Blind | - | - | - | - | - | - | 0.07 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13750 | Adrenaline Rush | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 1.92 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1766 | Kick | 2.53 | 0.00 | 0.00 | - | - | 0.00 | 0.48 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1784 | Stealth | 0.76 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2983 | Sprint | 3.80 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1277933 | Preparation | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 408 | Kidney Shot | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.03 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 31224 | Cloak of Shadows | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 315496 | Slice and Dice | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 195457 | Grappling Hook | 1.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 381989 | Keep It Rolling | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 0.67 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6770 | Sap | 0.51 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 426586 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1214909 | Roll the Bones | 1.01 | 0.00 | 0.00 | - | - | 0.00 | 2.37 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 271877 | Blade Rush | 4.81 | 0.00 | 0.00 | - | - | 0.00 | 4.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 441776 | Coup de Grace | 2.28 | 0.00 | 0.00 | - | - | 0.00 | 2.63 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1224098 | Tricks of the Trade | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.20 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Warrior-Arms: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 446005 | Reap the Storm | 0.00 | - | 19.8 | 81.1k | 43.8 | 184.5k | 0.00 | - | 13.9 | 111.6k | 66.4k | 0.36 | 118.1k | low |
| 50622 | Bladestorm | 0.00 | 123.1 | 14.2 | 33.6k | 44.0 | 131.8k | 0.00 | 33.3 | 12.3 | 50.6k | 58.6k | 0.44 | 73.2k | low |
| 845 | Cleave | 14.7 | 10.2 | 13.0 | 48.4k | 45.8 | 121.0k | 9.51 | 3.82 | 9.14 | 72.1k | 43.6k | 0.36 | 77.5k | low |
| 315961 | Dreadnaught | 0.00 | - | 9.89 | 34.6k | 57.7 | 91.9k | 0.00 | - | 6.24 | 64.3k | 29.7k | 0.32 | 62.2k | low |
| 260798 | Execute | 0.00 | 1.87 | 6.98 | 138.6k | 61.2 | 64.9k | 0.00 | 1.46 | 9.59 | 169.2k | 45.7k | 0.70 | 19.2k |  |
| 12294 | Mortal Strike | 12.0 | 1.14 | 2.92 | 119.3k | 50.0 | 27.1k | 5.81 | 3.48 | 10.3 | 145.2k | 48.9k | 1.80 | -21.8k |  |
| 7384 | Overpower | 9.82 | 1.86 | 4.56 | 139.2k | 59.7 | 42.4k | 6.90 | 1.55 | 6.23 | 166.5k | 29.7k | 0.70 | 12.7k |  |
| 1269383 | Heroic Strike | 0.55 | 21.5 | 4.17 | 198.0k | 62.8 | 38.7k | 4.13 | 2.37 | 6.14 | 179.8k | 29.3k | 0.76 | 9471.2 |  |
| 445579 | Slayer's Strike | 0.00 | - | 3.91 | 101.1k | 45.6 | 36.3k | 0.00 | - | 5.22 | 120.9k | 24.9k | 0.68 | 11.4k |  |
| 1300660 | Concussive Slam | 0.00 | - | 3.77 | 14.6k | 58.6 | 35.0k | 0.00 | - | 2.90 | 20.1k | 13.8k | 0.39 | 21.2k | low |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.58 | 138.7k | 44.7 | 24.0k | 0.00 | - | 3.51 | 125.9k | 16.7k | 0.70 | 7262.7 |  |
| 388539 | Rend | 0.00 | - | 3.35 | 6856.6 | 47.5 | 31.1k | 0.00 | - | 1.95 | 6715.3 | 9274.4 | 0.30 | 21.9k | low |
| 262115 | Deep Wounds | 0.00 | - | 2.44 | 7575.3 | 43.9 | 22.7k | 0.00 | - | 3.45 | 10.9k | 16.4k | 0.72 | 6282.9 |  |
| 1464 | Slam | 0.55 | 31.5 | 2.63 | 85.2k | 49.2 | 24.4k | 1.04 | 7.27 | 2.40 | 90.5k | 11.4k | 0.47 | 13.0k | low |
| 0 | Melee | 0.00 | - | 1.71 | 31.0k | 33.6 | 15.9k | 0.00 | - | 3.31 | 33.7k | 15.8k | 0.99 | 162.5 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.03 | 4400.9 | 42.3 | 9546.5 | 0.00 | - | 0.69 | 4197.2 | 3297.2 | 0.35 | 6249.3 | low |
| 1310209 | Void Eruption | 0.00 | - | 0.94 | 7232.1 | 41.7 | 8748.4 | 0.00 | - | 0.62 | 8166.8 | 2977.4 | 0.34 | 5771.0 | low |
| 167105 | Colossus Smash | 1.64 | 11.3 | 0.85 | 25.6k | 48.5 | 7902.8 | 2.09 | 2.86 | 0.71 | 33.8k | 3363.5 | 0.43 | 4539.3 | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.82 | 10.2k | 43.4 | 7669.5 | 0.00 | - | 0.63 | 11.1k | 2996.1 | 0.39 | 4673.4 | low |
| 1306635 | Venomfang | 0.00 | - | 0.27 | 1900.7 | 40.0 | 2506.6 | 0.00 | - | 0.44 | 2083.9 | 2111.0 | 0.84 | 395.7 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5851.8 | 0.00 | 904.8 | 0.00 | - | 0.24 | 6475.6 | 1134.2 | 1.25 | -229.4 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.04 | 365.1 | 0.00 | 368.6 | 0.00 | - | 0.07 | 376.6 | 344.7 | 0.94 | 23.9 |  |
| 52174 | Heroic Leap | 0.55 | 4.00 | 0.01 | 1387.0 | 12.5 | 50.5 | 0.00 | - | 0.01 | 3052.0 | 45.9 | 0.91 | 4.53 |  |
| 126664 | Charge | 0.27 | 1.00 | 0.00 | 1045.0 | 0.00 | 4.75 | 0.00 | 4.06 | 0.01 | 2511.2 | 70.0 | 14.7 | -65.3 |  |
| 202168 | Impending Victory | 0.27 | 1.00 | 0.00 | 3995.0 | 0.00 | 18.2 | 0.30 | 1.24 | 0.01 | 6715.7 | 41.0 | 2.25 | -22.8 |  |
| 107570 | Storm Bolt | 0.27 | 1.00 | 0.00 | 4011.0 | 100.0 | 18.2 | 0.13 | 1.00 | 0.00 | 4184.0 | 9.23 | 0.51 | 9.01 | low |
| 46968 | Shockwave | - | - | - | - | - | - | 0.02 | 6.67 | 0.00 | 2061.8 | 5.35 | - | -5.35 | ours-only |
| 97462 | Rallying Cry | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.28 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 100 | Charge | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.41 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 281000 | Execute | 15.0 | 0.00 | 0.00 | - | - | 0.00 | 11.1 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 107574 | Avatar | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.11 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 118038 | Die by the Sword | 0.55 | 0.00 | 0.00 | - | - | 0.00 | 0.48 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 260708 | Sweeping Strikes | 2.18 | 0.00 | 0.00 | - | - | 0.00 | 1.59 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386208 | Defensive Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.11 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 446035 | Bladestorm | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 2.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386164 | Battle Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.10 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6552 | Pummel | 3.00 | 0.00 | 0.00 | - | - | 0.00 | 0.71 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 23920 | Spell Reflection | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 1.37 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6673 | Battle Shout | - | - | - | - | - | - | 0.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295132 | Liquid Luster | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |


## Tank survival: damage taken, avoidance, absorbs, the deferred-damage pool, healing received

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster (actor 1): DamageTaken/Friendlies and Healing/Friendlies events, gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours run10 runs 5: the Monk-Brewmaster tank's Combat.damage.taken and Combat.damage.stagger_cleared, the members' Combat.heal.done on the tank; 6 parties, gather:1: stand -3 s to +29 s, cut at the tank's death; rates per alive second pooled over the parties
- source: units: after armor and damage-taken modifiers, before absorbs (Warcraft Logs amount + absorbed, ours `original`); pool = Stagger (absorb 115069, tick 124255); the reference's cleared amount = absorbed into the pool - ticks - the pool's change (pool = tick x 20), ours the stagger_cleared rows of a spell
- headline: effective loss ref /s **155.5k**; effective loss ours /s **72.9k**; cleared share ref **0.76**; cleared share ours **0.75**

### Monk-Brewmaster: per second of the window (reference 32 s; ours 192 tank-alive s over 6 parties)

| term | reference | ours | ratio |
|---|---|---|---|
| effective health loss /s (health lost + pool growth - healing) | 155.5k | 72.9k | 0.47 |
| health removed /s (pool ticks included) | 420.9k | 119.4k | 0.28 |
| Stagger ticks /s | 161.1k | 32.7k | 0.20 |
| absorbed into Stagger /s | 1.21M | 409.3k | 0.34 |
| Stagger cleared /s | 913.3k | 306.7k | 0.34 |
| Stagger cleared share | 0.76 | 0.75 | 0.99 |
| incoming after mitigation /s | 1.56M | 544.6k | 0.35 |
| healing received /s (effective) | 397.7k | 116.4k | 0.29 |
| absorbs other than the pool /s | 143.5k | 48.6k | 0.34 |
| melee swings per s | 5.78 | 2.69 | 0.46 |
| share of swings avoided | 0.64 | 0.66 | 1.02 |

### Healing received by spell, per second

| spell | reference | ours |
|---|---|---|
| Vital Flame | 71.2k | 20.9k |
| Celestial Fortune | 71.5k | 17.0k |
| Gai Plin's Imperial Brew | 52.2k | 14.0k |
| Gift of the Ox | 37.2k | 18.1k |
| Leech | 44.6k | 9960.8 |
| Refreshing Drink | 25.8k | 4482.1 |
| Concentrated Silvermoon Health Potion | 19.2k | 0.00 |
| Chain Heal | 16.2k | 2109.1 |
| Healing Stream Totem | 10.3k | 6185.9 |
| Earth Shield | 8503.5 | 4238.8 |
| Stormstream Totem | 8575.0 | 3944.9 |
| Riptide | 9478.9 | 2489.1 |
| Healing Rain | 4787.9 | 4224.3 |
| Healing Tide | 4193.0 | 0.00 |
| Tidewaters | 3161.8 | 761.9 |

### Absorbs other than the pool, per second

| spell | reference | ours |
|---|---|---|
| Celestial Infusion | 80.1k | 31.0k |
| Elixir of Determination | 40.2k | 0.00 |
| Soulcoil Barrier | 16.8k | 13.2k |
| Yu'lon's Grace | 4638.2 | 1424.9 |
| Condensation | 1692.4 | 2932.8 |

### Incoming damage by source creature and ability, per second

| source | ability | reference | ours |
|---|---|---|
| Thornclaw Gatherer / Melee | 587.3k | 353.0k |
| Territorial Matriarch / Melee | 409.2k | 74.2k |
| Keen-Eyed Striker / Melee | 245.8k | 74.4k |
| Spirit of Hunger / Melee | 182.9k | 0.00 |
| Earthwhisper Tender / Melee | 54.8k | 15.0k |
| Curious Yearling / Melee | 45.7k | 21.1k |
| Spirit of Hunger / Feast of Misery | 37.1k | 0.00 |
| Thornclaw Gatherer / Rotten Supplies | 0.00 | 4554.5 |
| Thornclaw Gatherer / Rotten Ground | 0.00 | 2316.4 |

Note: ours: 30 of 177 landed swings came from behind the tank (`front` false)

## Gather to stack: first damage from the stand, burst casts and their targets, compaction

- source: reference Rq8vjW6TXLaMwYPA#1: DamageDone/Friendlies and Casts/Friendlies events 10.3-61 s; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours run10 runs 5: Combat.damage.done and every cast row (rotation, heal, cooldown, kick, item, lust, the chain's draw / tag_cast / ring), each party's chain begin and stand rows (gather:1); 6 parties, each from the chain begin - 6 s to the party's next wipe or stand + 30 s
- source: creatures = distinct creatures the player damages in the 3 s after the cast; the new pack = creatures first hit from begin - 1 s that took no damage before the window
- headline: Brewmaster Keg Smash first after the stand / creatures **ref +0.1 s/13, ours +0.9 s/6**; Brewmaster Breath of Fire first after the stand / creatures **ref +3.8 s/16, ours +4.0 s/6**; Restoration Chain Heal first after the stand / creatures **ref +1.2 s/5, ours +19.7 s/8.50**; Feral Primal Wrath first after the stand / creatures **ref +5.4 s/17, ours +10.4 s/9.00**; Feral Frantic Frenzy first after the stand / creatures **ref +6.4 s/18, ours +9.2 s/9.00**; Feral Swipe first after the stand / creatures **ref +9.4 s/18, ours +7.9 s/6.00**; Feral Incarnation: Avatar of Ashamane first after the stand / creatures **ref +5.0 s/17, ours +8.0 s/8.50**; Feral Tiger's Fury first after the stand / creatures **ref +5.0 s/17, ours +8.1 s/8.50**; Outlaw Blade Flurry first after the stand / creatures **ref +5.9 s/17, ours +0.5 s/9.00**; Outlaw Killing Spree first after the stand / creatures **ref +2.3 s/12, ours +8.3 s/11.0**; Outlaw Blade Rush first after the stand / creatures **ref +6.7 s/17, ours +5.9 s/9.00**; Outlaw Adrenaline Rush first after the stand / creatures **ref +1.9 s/12, ours +8.1 s/9.50**; Arms Bladestorm first after the stand / creatures **ref +5.5 s/17, ours +9.6 s/9.00**; Arms Cleave first after the stand / creatures **ref +0.1 s/6, ours +1.6 s/7.00**; Arms Avatar first after the stand / creatures **ref +4.7 s/17, ours +7.6 s/8.00**; Arms Colossus Smash first after the stand / creatures **ref +4.7 s/17, ours +8.7 s/9.00**; Arms Sweeping Strikes first after the stand / creatures **ref +21.1 s/14, ours +1.0 s/3.50**

### First damage on the new pack (s from the stand) and damage per second in the gather and the stack

| spec | ref first | ref gather /s | ref stack /s | ours first (median) | ours earliest | ours gather /s (median) | ours stack /s (median) |
|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | -9.60 | 26.5k | 852.2k | 0.12 | -4.48 | 0.00 | 459.1k |
| Shaman-Restoration | 3.00 | 0.00 | 117.4k | 2.09 | -3.71 | 0.00 | 129.6k |
| Druid-Feral | 1.40 | 0.00 | 2.55M | 4.59 | 1.96 | 0.00 | 1.21M |
| Rogue-Outlaw | -10.2 | 77.4k | 1.85M | -3.49 | -4.78 | 24.4k | 1.10M |
| Warrior-Arms | -4.00 | 4343.7 | 1.79M | 0.49 | 0.01 | 0.00 | 979.5k |

### Burst and area casts around the stand: reference time/creatures, ours pooled

| spec | cast | ref (s from stand / creatures) | ref first after | ref creatures | ours before n | ours before creatures | ours after n | ours after creatures | ours first after (median per party) |
|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | Keg Smash | -10.1/3 -4.9/7 +0.1/13 +5.8/18 +10.6/18 +15.3/16 +19.3/15 +23.3/13 +28.1/14 | 0.10 | 13 | 3 | 2 | 41 | 6 | 0.89 |
| Monk-Brewmaster | Breath of Fire | -2.9/8 +3.8/16 +8.6/18 +13.3/18 +18.4/15 +21.4/14 +27.1/14 +29.1/14 | 3.80 | 16 | 0 | - | 39 | 6 | 3.97 |
| Monk-Brewmaster | Invoke Niuzao, the Black Ox | -0.9/8 | - | - | 0 | - | 12 | 4.00 | 1.08 |
| Shaman-Restoration | Chain Heal | +1.2/5 +2.4/7 +4.8/16 +14/17 +18.5/14 +20.2/14 +24.4/8 +28.8/0 | 1.20 | 5 | 0 | - | 8 | 8.50 | 19.7 |
| Druid-Feral | Primal Wrath | +5.4/17 +11.4/18 +21.4/14 | 5.40 | 17 | 0 | - | 16 | 9.00 | 10.4 |
| Druid-Feral | Frantic Frenzy | +6.4/18 | 6.40 | 18 | 0 | - | 6 | 9.00 | 9.24 |
| Druid-Feral | Swipe | +9.4/18 +16.4/16 +19.4/15 +22.4/14 +24.4/13 +27.4/14 +29.4/13 | 9.40 | 18 | 0 | - | 16 | 6.00 | 7.89 |
| Druid-Feral | Incarnation: Avatar of Ashamane | +5/17 | 5.00 | 17 | 0 | - | 12 | 8.50 | 7.97 |
| Druid-Feral | Tiger's Fury | +5/17 | 5.00 | 17 | 0 | - | 6 | 8.50 | 8.07 |
| Rogue-Outlaw | Blade Flurry | -2.7/10 +5.9/17 +9.9/14 +13.3/18 +19.3/14 +26/13 | 5.90 | 17 | 0 | - | 22 | 9.00 | 0.46 |
| Rogue-Outlaw | Killing Spree | +2.3/12 +16.5/15 | 2.30 | 12 | 0 | - | 20 | 11.0 | 8.33 |
| Rogue-Outlaw | Blade Rush | -0.7/11 +6.7/17 +14.1/18 +21.8/14 | 6.70 | 17 | 0 | - | 34 | 9.00 | 5.86 |
| Rogue-Outlaw | Adrenaline Rush | +1.9/12 +16.2/13 | 1.90 | 12 | 0 | - | 20 | 9.50 | 8.07 |
| Warrior-Arms | Bladestorm | +5.5/17 +15.8/16 | 5.50 | 17 | 0 | - | 22 | 9.00 | 9.63 |
| Warrior-Arms | Cleave | +0.1/6 +3.5/14 +8.9/18 +11.2/18 +13.5/18 +18.9/15 +21.8/14 +24.1/13 +26.4/13 +28.8/14 | 0.10 | 6 | 0 | - | 52 | 7.00 | 1.59 |
| Warrior-Arms | Avatar | +4.7/17 | 4.70 | 17 | 0 | - | 12 | 8.00 | 7.60 |
| Warrior-Arms | Colossus Smash | +4.7/17 | 4.70 | 17 | 0 | - | 6 | 9.00 | 8.73 |
| Warrior-Arms | Sweeping Strikes | -10.6/0 +21.1/14 | 21.1 | 14 | 0 | - | 6 | 3.50 | 0.97 |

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
| run10 run 5 wd | 9 | 6 | 37.7 |
| run10 run 5 wb | 9 | 4 | 40.6 |
| run10 run 5 we | 9 | 5 | 23.5 |
| run10 run 5 wc | 9 | 5 | 18.5 |
| run10 run 5 wf | 9 | 5 | 35.3 |


## Healer: per-second timeline, heal targets, proactive casts, the projection against actual damage

- source: reference Rq8vjW6TXLaMwYPA#1 healer Shaman-Restoration: DamageTaken/Friendlies, Healing/Friendlies, Casts/Friendlies 14.3-62 s (gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s)
- source: ours run10 runs 5: the healer's Combat.heal.cast (the projection the heal pick read), Combat.heal.done, Combat.rotation.cast_verified, the members' Combat.damage.taken; 6 parties, chain begin - 2 s to stand + 31 s
- source: projection check: the pick's numbers against the target's damage in the next 2.5 s (`original`, pool ticks out) and the health removed (pool ticks in), % of max health; taken = amount + absorbed, pool ticks out
- headline: tank picks at the stand **19**; predicted loss % **37.1**; actual original % **115.5**; actual removed % **32.3**; projected 0 **0**; proactive share ref **0.20**; proactive share ours **0.61**

### Per-second timeline from the stand (2-s means; ours median over the parties)

| s from stand | ref party taken /s | ref healer effective /s | ours party taken /s | ours healer effective /s |
|---|---|---|---|---|
| -6..-4 | 0.00 | 0.00 | 0.00 | 0.00 |
| -4..-2 | 248.3k | 6307.0 | 258.6k | 0.00 |
| -2..+0 | 1.02M | 155.9k | 0.00 | 0.00 |
| +0..+2 | 1.57M | 432.9k | 248.9k | 19.8k |
| +2..+4 | 1.27M | 151.2k | 578.2k | 137.1k |
| +4..+6 | 1.41M | 246.7k | 361.6k | 189.1k |
| +6..+8 | 1.03M | 80.7k | 818.7k | 100.5k |
| +8..+10 | 3.06M | 1.08M | 373.5k | 129.1k |
| +10..+12 | 1.82M | 801.2k | 483.6k | 81.9k |
| +12..+14 | 2.39M | 691.3k | 576.4k | 49.4k |
| +14..+16 | 2.70M | 159.1k | 589.6k | 67.6k |
| +16..+18 | 2.39M | 451.7k | 642.9k | 13.5k |
| +18..+20 | 2.48M | 224.9k | 748.8k | 22.6k |
| +20..+22 | 3.26M | 386.7k | 1.10M | 74.3k |
| +22..+24 | 1.66M | 131.0k | 1.28M | 122.2k |
| +24..+26 | 2.02M | 396.0k | 969.2k | 103.8k |
| +26..+28 | 3.79M | 386.8k | 887.5k | 205.9k |
| +28..+30 | 1.39M | 133.1k | 983.5k | 104.9k |

### Heal targets, stand 0-30 s: share of the healer's effective healing by target role

| role | reference | ours |
|---|---|---|
| tank | 0.16 | 0.32 |
| healer | 0.61 | 0.18 |
| dps | 0.23 | 0.50 |

### Casts on a target at 90% health or more (proactive), stand 0-30 s

| side | proactive | casts with a known target health | share |
|---|---|---|---|
| reference | 4 | 20 | 0.20 |
| ours | 37 | 61 | 0.61 |

### Ours: projection at the heal pick against the damage that arrived (medians, % of max health)

Source: Combat.heal.cast against Combat.damage.taken in the next 2.5 s

| target | phase | picks | now % | projected % | predicted loss % | rate loss % | actual original % | actual removed % | projected 0 | swing term |
|---|---|---|---|---|---|---|---|---|---|---|
| dps Druid-Feral | stand | 5 | 71.7 | 75.0 | 25.7 | 25.7 | 0.00 | 0.00 | 0 | 0 |
| dps Rogue-Outlaw | gather | 1 | 100 | 64.8 | 35.2 | 0 | 50.4 | 50.4 | 0 | 0 |
| dps Rogue-Outlaw | stand | 6 | 94.9 | 79.0 | 35.5 | 2.80 | 0.00 | 0.00 | 0 | 0 |
| dps Warrior-Arms | stand | 12 | 88.9 | 73.7 | 29.9 | 18.5 | 0.00 | 0.00 | 0 | 1 |
| healer Shaman-Restoration | stand | 10 | 98.3 | 86.9 | 24.9 | 12.4 | 0.00 | 0.00 | 0 | 1 |
| tank Monk-Brewmaster | gather | 4 | 100.0 | 84.5 | 15.5 | 0.00 | 0.00 | 0.00 | 0 | 0 |
| tank Monk-Brewmaster | stand | 19 | 94.7 | 86.9 | 37.1 | 21.9 | 115.5 | 32.3 | 0 | 15 |


## The tank's gather: casts per category, walk speed, first damage to the stand

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster: Casts/Friendlies 16.3-31 s; positions from every cached page with resources; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours run10 runs 5: the tank's rotation, cooldown, walk (move_ability ok), kick, item and chain (draw, tag_cast, ring) casts, the same spell within 0.35 s once; event x/y; chain begin to stand (no stand: to the wipe, the tank's death or begin + 60 s); 6 parties
- source: categories: the tool's spec table (present), DB2 spell effects for the rest; speed = distance per second between position samples, seconds under 40 yd/s
- headline: walk speed ref yd/s **11.8**; walk speed ours yd/s **10.9**; mitigation/control ref /s **0.14**; mitigation/control ours /s **0.00**

### Casts per second of the gather by category (reference 14.7 s; ours 50 party-s over 6 parties)

| category | reference /s | ours /s | ratio |
|---|---|---|---|
| tag/damage | 0.48 | 0.24 | 0.50 |
| mobility | 0.27 | 0.28 | 1.02 |
| mitigation/control | 0.14 | 0.00 | 0.00 |
| other | 0.07 | 0.00 | 0.00 |

### Walk

| term | reference | ours (median) | ratio |
|---|---|---|---|
| tank speed median yd/s | 11.8 | 10.9 | 0.92 |
| gather length s (begin to stand) | 14.7 | 8.38 | 0.57 |
| first damage to stand s | - | 2.42 | - |
| tank health % at the stand | - | - | - |

### Casts per second by spell

| spell | category | reference /s | ours /s | ours per party |
|---|---|---|---|---|
| Roll | mobility | 0.20 | 0.28 | 2.33 |
| Provoke | tag/damage | 0.14 | 0.12 | 1.00 |
| Keg Smash | tag/damage | 0.14 | 0.06 | 0.50 |
| Voracious Heart of Ula'tek | other | 0.07 | 0.00 | 0.00 |
| Invoke Niuzao, the Black Ox | mitigation/control | 0.07 | 0.00 | 0.00 |
| Tiger's Lust | mobility | 0.07 | 0.00 | 0.00 |
| Spinning Crane Kick | tag/damage | 0.07 | 0.00 | 0.00 |
| Breath of Fire | tag/damage | 0.07 | 0.00 | 0.00 |
| Blackout Kick | tag/damage | 0.07 | 0.00 | 0.00 |
| Purifying Brew | mitigation/control | 0.07 | 0.00 | 0.00 |
| Chi Burst | tag/damage | 0.00 | 0.06 | 0.50 |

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
- source: ours run10 runs 5: the tank's rows with x/y, Combat.spacing.posture geometry rows (x, y, facing, one target); 6 parties
- headline: walk median yd/s **11.8**; stand: s to 90% within 8 **8.80**; spread +0/+4/+8 s **-/5.45/4.51**

### Tank and pack per 0.5 s (fight seconds; - = no sample or a jump)

| t | phase | yd/s | dir deg | within 30 | within 8 | behind | spread | centroid yd | centroid deg |
|---|---|---|---|---|---|---|---|---|---|
| 16.3 | walk | - | - | 0 | 0 | 0 | - | - | - |
| 16.8 | walk | - | - | 0 | 0 | 0 | - | - | - |
| 17.3 | walk | 11.3 | 21 | 0 | 0 | 0 | - | - | - |
| 17.8 | walk | 11.3 | -10 | 0 | 0 | 0 | - | - | - |
| 18.3 | walk | 11.5 | 0 | 0 | 0 | 0 | - | - | - |
| 18.8 | walk | 22.1 | -1 | 0 | 0 | 0 | - | - | - |
| 19.3 | walk | 24.1 | 0 | 0 | 0 | 0 | - | - | - |
| 19.8 | walk | 18.7 | -3 | 0 | 0 | 0 | - | - | - |
| 20.3 | walk | 11.3 | 0 | 0 | 0 | 0 | - | - | - |
| 20.8 | walk | 11.5 | -2 | 0 | 0 | 0 | - | - | - |
| 21.3 | walk | 17.9 | 1 | 2 | 0 | 0 | 3.19 | 13.4 | 103 |
| 21.8 | walk | 27.7 | 0 | 2 | 0 | 0 | 3.29 | 20.4 | 141 |
| 22.3 | walk | - | - | 1 | 0 | 0 | 0.00 | 9.86 | 141 |
| 23.3 | walk | 16.0 | 19 | 2 | 1 | 0 | 15.7 | 10.5 | -168 |
| 23.8 | walk | 10.9 | 42 | 2 | 1 | 0 | 15.7 | 10.7 | -168 |
| 24.3 | walk | 11.0 | 11 | 2 | 1 | 1 | 11.4 | 13.3 | -173 |
| 24.8 | walk | 15.8 | 0 | 1 | 0 | 0 | 0.00 | 29.9 | -180 |
| 25.3 | walk | 22.0 | -1 | 1 | 0 | 0 | 0.00 | 28.5 | -174 |
| 25.8 | walk | 15.2 | -7 | 0 | 0 | 0 | - | - | - |
| 26.3 | walk | 5.15 | -56 | 0 | 0 | 0 | - | - | - |
| 26.8 | walk | 7.89 | -67 | 3 | 0 | 0 | 2.76 | 25.0 | 94 |
| 27.3 | walk | 9.69 | -73 | 4 | 0 | 0 | 20.0 | 13.9 | 92 |
| 27.8 | walk | 11.6 | -88 | 3 | 0 | 0 | 18.8 | 3.50 | -45 |
| 28.3 | walk | 11.9 | -94 | 5 | 0 | 0 | 22.2 | 3.41 | 29 |
| 28.8 | walk | 11.8 | -86 | 6 | 1 | 0 | 14.8 | 5.08 | -58 |
| 29.3 | walk | 11.9 | -89 | 6 | 3 | 2 | 10.2 | 7.72 | -39 |
| 29.8 | walk | 11.9 | -90 | 8 | 4 | 1 | 10.2 | 6.29 | -42 |
| 30.3 | walk | 11.8 | -94 | 9 | 5 | 1 | 10.2 | 6.78 | -29 |
| 30.8 | walk | 11.7 | -95 | 10 | 5 | 3 | 11.2 | 7.20 | 1 |
| 31.3 | stand | 7.89 | -110 | 9 | 4 | 1 | 9.98 | 7.76 | 0 |
| 31.8 | stand | 3.78 | -159 | 10 | 4 | 0 | 8.09 | 8.34 | -16 |
| 32.3 | stand | 2.98 | -148 | 11 | 6 | 1 | 7.74 | 6.36 | -33 |
| 32.8 | stand | 2.63 | -127 | 11 | 7 | 1 | 5.81 | 4.98 | -18 |
| 33.3 | stand | 0.40 | - | 11 | 10 | 1 | 4.06 | 3.13 | -20 |
| 33.8 | stand | 2.24 | 70 | 11 | 11 | 2 | 2.96 | 1.85 | -14 |
| 34.3 | stand | 0.32 | - | 11 | 11 | 3 | 2.44 | 2.11 | -55 |
| 34.8 | stand | 4.12 | -146 | 13 | 11 | 3 | 5.45 | 4.79 | 6 |
| 35.3 | stand | 4.21 | -161 | 15 | 11 | 0 | 7.59 | 6.37 | -3 |
| 35.8 | stand | 3.61 | -162 | 15 | 12 | 1 | 6.73 | 6.76 | -4 |
| 36.3 | stand | 3.19 | -170 | 15 | 12 | 1 | 5.97 | 6.75 | -5 |
| 36.8 | stand | 1.51 | 120 | 16 | 13 | 1 | 4.97 | 6.94 | 1 |
| 37.3 | stand | 1.87 | 64 | 16 | 14 | 1 | 4.34 | 5.22 | -15 |
| 37.8 | stand | 0.31 | - | 17 | 14 | 1 | 4.44 | 5.06 | -10 |
| 38.3 | stand | 0.00 | - | 17 | 14 | 1 | 4.04 | 4.62 | -6 |
| 38.8 | stand | 0.00 | - | 18 | 14 | 1 | 4.51 | 4.93 | -6 |
| 39.3 | stand | 1.35 | 103 | 18 | 15 | 1 | 3.74 | 4.24 | -8 |
| 39.8 | stand | 1.85 | 138 | 18 | 18 | 0 | 2.59 | 3.42 | -17 |
| 40.3 | stand | 0.28 | - | 18 | 17 | 0 | 2.27 | 3.72 | -15 |
| 40.8 | stand | 1.32 | -74 | 18 | 17 | 0 | 2.05 | 2.79 | -21 |
| 41.3 | stand | 1.62 | -115 | 18 | 18 | 0 | 2.03 | 2.87 | 6 |
| 41.8 | stand | 0.28 | - | 18 | 18 | 0 | 2.14 | 2.95 | 8 |
| 42.3 | stand | 0.05 | - | 18 | 18 | 0 | 2.24 | 2.80 | 2 |
| 42.8 | stand | 0.86 | - | 18 | 18 | 0 | 2.38 | 2.72 | 6 |
| 43.3 | stand | 2.20 | -90 | 18 | 18 | 1 | 2.52 | 2.78 | -15 |
| 43.8 | stand | 5.51 | -95 | 18 | 18 | 1 | 2.37 | 3.45 | 39 |
| 44.3 | stand | 3.55 | -154 | 18 | 17 | 1 | 1.90 | 4.59 | 14 |
| 44.8 | stand | 0.61 | - | 18 | 18 | 0 | 1.54 | 4.95 | 9 |
| 45.3 | stand | 1.94 | -109 | 18 | 18 | 1 | 1.47 | 3.11 | 10 |
| 45.8 | stand | 2.85 | -145 | 18 | 18 | 0 | 1.31 | 4.66 | 25 |
| 46.3 | stand | 0.95 | - | 17 | 17 | 0 | 1.33 | 4.79 | 18 |
| 46.8 | stand | 0.14 | - | 16 | 16 | 0 | 1.17 | 4.04 | 13 |
| 47.3 | stand | 2.00 | -11 | 16 | 16 | 0 | 1.09 | 3.95 | 18 |
| 47.8 | stand | 4.98 | -29 | 16 | 16 | 0 | 1.10 | 1.94 | 22 |
| 48.3 | stand | 5.19 | -123 | 16 | 16 | 0 | 1.40 | 2.93 | 25 |
| 48.8 | stand | 3.95 | -130 | 15 | 15 | 0 | 1.58 | 4.38 | 21 |
| 49.3 | stand | 3.61 | -155 | 15 | 14 | 0 | 1.64 | 5.02 | 14 |
| 49.8 | stand | 3.31 | -157 | 15 | 14 | 0 | 1.67 | 5.20 | 6 |
| 50.3 | stand | 2.08 | -145 | 15 | 14 | 0 | 1.83 | 5.43 | 11 |
| 50.8 | stand | 1.51 | 73 | 15 | 13 | 0 | 2.10 | 4.72 | 13 |
| 51.3 | stand | 1.73 | 116 | 15 | 14 | 0 | 2.06 | 3.32 | 3 |
| 51.8 | stand | 1.91 | -150 | 15 | 13 | 0 | 3.15 | 5.02 | -5 |
| 52.3 | stand | 1.10 | -125 | 14 | 12 | 0 | 3.33 | 5.39 | -2 |
| 52.8 | stand | 1.25 | -90 | 14 | 11 | 0 | 3.16 | 5.18 | -4 |
| 53.3 | stand | 3.59 | -111 | 14 | 13 | 0 | 2.79 | 4.85 | 15 |
| 53.8 | stand | 3.65 | -152 | 14 | 11 | 0 | 2.45 | 6.33 | 31 |
| 54.3 | stand | 3.39 | 165 | 14 | 10 | 0 | 2.46 | 6.44 | 12 |
| 54.8 | stand | 2.87 | -168 | 13 | 11 | 0 | 2.13 | 5.85 | 8 |
| 55.3 | stand | 2.71 | -161 | 13 | 12 | 0 | 1.71 | 5.82 | 10 |
| 55.8 | stand | 2.29 | -172 | 13 | 12 | 0 | 1.73 | 5.64 | 6 |
| 56.3 | stand | 2.61 | -177 | 13 | 12 | 0 | 1.78 | 4.84 | 9 |
| 56.8 | stand | 2.06 | 159 | 13 | 12 | 0 | 1.65 | 5.23 | 11 |
| 57.3 | stand | 2.27 | 158 | 13 | 13 | 0 | 1.30 | 4.25 | -3 |
| 57.8 | stand | 3.00 | 179 | 13 | 12 | 0 | 1.03 | 4.98 | -3 |
| 58.3 | stand | 1.51 | -153 | 13 | 13 | 0 | 1.26 | 5.18 | -1 |
| 58.8 | stand | 0.62 | - | 13 | 13 | 0 | 1.29 | 4.67 | 10 |
| 59.3 | stand | 2.59 | 100 | 13 | 13 | 0 | 1.34 | 4.61 | -1 |
| 59.8 | stand | 4.84 | 86 | 14 | 13 | 0 | 2.21 | 4.42 | -8 |

### Per phase (the stand at 31 s)

| phase | samples | median yd/s | moving | forward % | strafe % | back % | mean behind | pack within 30 | s to 90% within 8 |
|---|---|---|---|---|---|---|---|---|---|
| walk | 29 | 11.8 | 26 | 62 | 38 | 0 | 0.28 | - | - |
| stand | 58 | 2.14 | 45 | 4 | 44 | 51 | 0.41 | 18 | 8.80 |

### Pack spread (yd) after the stand

| +0 s | +4 s | +8 s |
|---|---|---|
| - | 5.45 | 4.51 |

Note: ours: no positions in telemetry (needs a facing for the tank at each sample, and x, y and health for every creature around it: Combat.spacing.posture geometry carries the bot's facing and one target's position only; no row carries the pack). In the window: 16678 tank rows with x/y, 0 with a facing, 0 creature positions over 6 parties

## Enemy casts begun, interrupted, stopped and completed per caster

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Enemies (begincast, cast) and Interrupts/Friendlies, fight 0-270.003 s
- source: ours run10 runs 5: Combat.timeline.enemy_cast_begin / enemy_cast of the party's instance, the members' Combat.rotation.interrupt_outcome; 6 parties, run
- source: completed = a cast with a begincast of the same unit within 15 s before; stopped = begun - interrupted - completed
- headline: interrupted share ref **0.58**; interrupted share ours **0.41**

### Per caster: reference counts, ours per party

| caster (entry) | ref begun | ref interrupted | ref completed | ref stopped | ref int share | ours begun | ours interrupted | ours completed | ours stopped | ours int share | ours kicks on no cast |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Earthwhisper Tender (241814) | 41 | 34 | 1 | 6 | 0.83 | 62.7 | 48.5 | 3.50 | 10.7 | 0.77 | 0.00 |
| Spirit of Hunger (245855) | 9 | 0 | 9 | 0 | 0.00 | 23.7 | 0.00 | 23.0 | 0.67 | 0.00 | 0.50 |
| Starvation Effigy (245567) | 8 | 0 | 3 | 5 | 0.00 | 24.2 | 0.00 | 13.2 | 11.0 | 0.00 | 0.00 |
| Frigid Mauler (241872) | 0 | 0 | 0 | 0 | - | 12.5 | 11.5 | 0.17 | 0.83 | 0.92 | 0.50 |
| The Hoardmonger (241812) | 0 | 0 | 0 | 0 | - | 11.3 | 0.00 | 11.2 | 0.17 | 0.00 | 2.00 |
| Avatar of Determination (241869) | 0 | 0 | 0 | 0 | - | 10.7 | 0.00 | 10.7 | 0.00 | 0.00 | 0.17 |
| Fractured Shivercore (244759) | 0 | 0 | 0 | 0 | - | 2.17 | 1.00 | 0.17 | 1.00 | 0.46 | 0.00 |
| Keen-Eyed Striker (245752) | 1 | 0 | 1 | 0 | 0.00 | 1.00 | 0.00 | 1.00 | 0.00 | 0.00 | 0.00 |
| Sentinel of Winter (244100) | 0 | 0 | 0 | 0 | - | 1.33 | 0.00 | 1.33 | 0.00 | 0.00 | 0.17 |
| The Winter Squall (250478) | 0 | 0 | 0 | 0 | - | 0.17 | 0.00 | 0.17 | 0.00 | 0.00 | 0.00 |


## Every ability's casts per minute per spec, reference against ours

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Friendlies (type cast, the same ability within 250 ms once), fight 0-270.003 s
- source: ours run10 runs 5: rotation, heal, cooldown, kick, item, lust, chain and walk casts (the same spell within 0.35 s once); 6 parties, run
- source: cpm = casts per minute of the window; never cast = the reference casts it and ours never does; abilities of the same name merge
- headline: abilities the reference casts and ours never does **16**

### Monk-Brewmaster: casts per minute (reference 4.5 min; ours 161.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 121253 | Keg Smash | 10.4 | 9.49 | 0.91 |  |
| 205523 | Blackout Kick | 9.56 | 10.0 | 1.05 |  |
| 115181 | Breath of Fire | 9.33 | 9.09 | 0.97 |  |
| 100780 | Tiger Palm | 8.89 | 8.95 | 1.01 |  |
| 119582 | Purifying Brew | 9.11 | 8.33 | 0.91 |  |
| 1241059 | Celestial Infusion | 2.67 | 2.51 | 0.94 |  |
| 109132 | Roll | 3.11 | 0.77 | 0.25 |  |
| 115546 | Provoke | 2.44 | 1.12 | 0.46 |  |
| 116705 | Spear Hand Strike | 2.22 | 0.69 | 0.31 |  |
| 123986 | Chi Burst | 1.33 | 1.18 | 0.89 |  |
| 115399 | Black Ox Brew | 0.89 | 0.97 | 1.09 |  |
| 377081 | Harpoon | 1.33 | 0.00 | 0.00 | never cast |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.65 | 1.46 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.44 | 0.49 | 1.11 |  |
| 119381 | Leg Sweep | 0.22 | 0.65 | 2.92 |  |
| 322109 | Touch of Death | 0.44 | 0.41 | 0.92 |  |
| 116841 | Tiger's Lust | 0.67 | 0.06 | 0.09 |  |
| 115078 | Paralysis | 0.44 | 0.28 | 0.63 |  |
| 115203 | Fortifying Brew | 0.44 | 0.14 | 0.31 |  |
| 116844 | Ring of Peace | 0.44 | 0.09 | 0.19 |  |
| 322101 | Expel Harm | 0.44 | 0.06 | 0.14 |  |
| 1236616 | Light's Potential | 0.22 | 0.12 | 0.53 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.04 | 0.17 |  |
| 322729 | Spinning Crane Kick | 0.22 | 0.04 | 0.17 |  |
| 218164 | Detox | 0.00 | 0.22 | - | ours-only |
| 1231411 | Recuperate | 0.00 | 0.01 | - | ours-only |

### Shaman-Restoration: casts per minute (reference 4.5 min; ours 161.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 61295 | Riptide | 5.56 | 6.43 | 1.16 |  |
| 1064 | Chain Heal | 6.67 | 4.89 | 0.73 |  |
| 77472 | Healing Wave | 7.33 | 2.89 | 0.39 |  |
| 188443 | Chain Lightning | 1.33 | 4.87 | 3.66 |  |
| 5394 | Healing Stream Totem | 2.44 | 3.15 | 1.29 |  |
| 444995 | Surging Totem | 1.78 | 1.72 | 0.97 |  |
| 73685 | Unleash Life | 1.56 | 1.43 | 0.92 |  |
| 108287 | Totemic Projection | 1.56 | 0.94 | 0.60 |  |
| 51505 | Lava Burst | 0.44 | 1.78 | 4.00 |  |
| 1267068 | Stormstream Totem | 0.67 | 1.23 | 1.84 |  |
| 470411 | Flame Shock | 0.44 | 1.36 | 3.06 |  |
| 8004 | Healing Surge | 0.00 | 1.71 | - | ours-only |
| 378081 | Nature's Swiftness | 0.67 | 1.03 | 1.54 |  |
| 77130 | Purify Spirit | 0.89 | 0.76 | 0.85 |  |
| 188196 | Lightning Bolt | 0.44 | 0.91 | 2.06 |  |
| 58875 | Spirit Walk | 0.67 | 0.56 | 0.83 |  |
| 1239490 | Placing Offering | 1.11 | 0.00 | 0.00 | never cast |
| 2645 | Ghost Wolf | 0.67 | 0.31 | 0.46 |  |
| 1291894 | Soulcoiler Ritual Vessel | 0.44 | 0.42 | 0.95 |  |
| 108280 | Healing Tide Totem | 0.44 | 0.41 | 0.92 |  |
| 33697 | Blood Fury | 0.44 | 0.36 | 0.82 |  |
| 79206 | Spiritwalker's Grace | 0.44 | 0.21 | 0.47 |  |
| 57994 | Wind Shear | 0.44 | 0.20 | 0.46 |  |
| 108271 | Astral Shift | 0.22 | 0.32 | 1.42 |  |
| 188389 | Flame Shock | 0.44 | 0.00 | 0.00 | never cast |
| 377081 | Harpoon | 0.44 | 0.00 | 0.00 | never cast |
| 98008 | Spirit Link Totem | 0.22 | 0.21 | 0.95 |  |
| 2825 | Bloodlust | 0.22 | 0.12 | 0.56 |  |
| 1295132 | Liquid Luster | 0.22 | 0.09 | 0.39 |  |
| 1291791 | Drink | 0.00 | 0.25 | - | ours-only |
| 192077 | Wind Rush Totem | 0.22 | 0.00 | 0.00 | never cast |
| 1239001 | Gather Berries | 0.22 | 0.00 | 0.00 | never cast |
| 462854 | Skyfury | 0.00 | 0.09 | - | ours-only |
| 1295247 | Concentrated Silvermoon Health Potio | 0.00 | 0.09 | - | ours-only |
| 383013 | Poison Cleansing Totem | 0.00 | 0.06 | - | ours-only |
| 1231411 | Recuperate | 0.00 | 0.01 | - | ours-only |
| 52127 | Water Shield | 0.00 | 0.01 | - | ours-only |
| 192058 | Capacitor Totem | 0.00 | 0.01 | - | ours-only |

### Druid-Feral: casts per minute (reference 4.5 min; ours 161.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 106785 | Swipe | 14.0 | 4.82 | 0.34 |  |
| 1822 | Rake | 6.89 | 6.84 | 0.99 |  |
| 22568 | Ferocious Bite | 8.00 | 5.62 | 0.70 |  |
| 441591 | Ravage | 4.89 | 4.00 | 0.82 |  |
| 285381 | Primal Wrath | 5.11 | 2.92 | 0.57 |  |
| 5221 | Shred | 0.00 | 7.61 | - | ours-only |
| 5217 | Tiger's Fury | 1.33 | 1.61 | 1.20 |  |
| 106839 | Skull Bash | 2.00 | 0.72 | 0.36 |  |
| 93985 | Skull Bash | 2.00 | 0.00 | 0.00 | never cast |
| 1243807 | Frantic Frenzy | 0.89 | 1.08 | 1.22 |  |
| 1079 | Rip | 0.00 | 1.42 | - | ours-only |
| 252216 | Tiger Dash | 0.67 | 0.71 | 1.07 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.44 | 0.61 | 1.38 |  |
| 102547 | Prowl | 0.44 | 0.61 | 1.36 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.61 | 1.36 |  |
| 22812 | Barkskin | 0.44 | 0.52 | 1.17 |  |
| 2782 | Remove Corruption | 0.22 | 0.74 | 3.31 |  |
| 5487 | Bear Form | 0.22 | 0.56 | 2.50 |  |
| 77764 | Stampeding Roar | 0.44 | 0.32 | 0.72 |  |
| 22842 | Frenzied Regeneration | 0.22 | 0.41 | 1.86 |  |
| 768 | Cat Form | 0.00 | 0.46 | - | ours-only |
| 5215 | Prowl | 0.44 | 0.00 | 0.00 | never cast |
| 61336 | Survival Instincts | 0.22 | 0.22 | 0.97 |  |
| 1261867 | Heart of the Wild | 0.00 | 0.32 | - | ours-only |
| 1236994 | Potion of Recklessness | 0.22 | 0.09 | 0.42 |  |
| 2908 | Soothe | 0.22 | 0.09 | 0.39 |  |
| 99 | Incapacitating Roar | 0.22 | 0.02 | 0.08 |  |
| 1239490 | Placing Offering | 0.22 | 0.00 | 0.00 | never cast |
| 58984 | Shadowmeld | 0.22 | 0.00 | 0.00 | never cast |
| 1271538 | Burn Incense | 0.22 | 0.00 | 0.00 | never cast |
| 1126 | Mark of the Wild | 0.00 | 0.10 | - | ours-only |
| 1295247 | Concentrated Silvermoon Health Potio | 0.00 | 0.07 | - | ours-only |
| 1291791 | Drink | 0.00 | 0.03 | - | ours-only |
| 1231411 | Recuperate | 0.00 | 0.01 | - | ours-only |

### Rogue-Outlaw: casts per minute (reference 4.5 min; ours 161.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 315341 | Between the Eyes | 9.56 | 9.11 | 0.95 |  |
| 193315 | Sinister Strike | 9.78 | 8.22 | 0.84 |  |
| 2098 | Dispatch | 8.00 | 8.20 | 1.02 |  |
| 185763 | Pistol Shot | 8.67 | 6.15 | 0.71 |  |
| 13877 | Blade Flurry | 6.44 | 3.58 | 0.56 |  |
| 271877 | Blade Rush | 4.22 | 3.42 | 0.81 |  |
| 426586 | Blade Flurry | 6.44 | 0.00 | 0.00 | never cast |
| 2983 | Sprint | 3.33 | 0.77 | 0.23 |  |
| 441776 | Coup de Grace | 2.00 | 2.06 | 1.03 |  |
| 51690 | Killing Spree | 1.33 | 1.54 | 1.16 |  |
| 13750 | Adrenaline Rush | 1.33 | 1.53 | 1.14 |  |
| 1214909 | Roll the Bones | 0.89 | 1.85 | 2.09 |  |
| 1766 | Kick | 2.22 | 0.38 | 0.17 |  |
| 1966 | Feint | 0.67 | 1.51 | 2.26 |  |
| 1224098 | Tricks of the Trade | 0.67 | 0.94 | 1.41 |  |
| 195457 | Grappling Hook | 1.33 | 0.00 | 0.00 | never cast |
| 381989 | Keep It Rolling | 0.67 | 0.53 | 0.79 |  |
| 5938 | Shiv | 0.44 | 0.23 | 0.51 |  |
| 1784 | Stealth | 0.67 | 0.00 | 0.00 | never cast |
| 1277933 | Preparation | 0.22 | 0.26 | 1.17 |  |
| 6770 | Sap | 0.44 | 0.00 | 0.00 | never cast |
| 31224 | Cloak of Shadows | 0.22 | 0.17 | 0.75 |  |
| 185311 | Crimson Vial | 0.00 | 0.36 | - | ours-only |
| 1295132 | Liquid Luster | 0.22 | 0.09 | 0.42 |  |
| 408 | Kidney Shot | 0.22 | 0.02 | 0.11 |  |
| 315496 | Slice and Dice | 0.22 | 0.01 | 0.06 |  |
| 5277 | Evasion | 0.00 | 0.17 | - | ours-only |
| 1295247 | Concentrated Silvermoon Health Potio | 0.00 | 0.08 | - | ours-only |
| 2094 | Blind | 0.00 | 0.06 | - | ours-only |
| 1231411 | Recuperate | 0.00 | 0.01 | - | ours-only |

### Warrior-Arms: casts per minute (reference 4.5 min; ours 161.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 281000 | Execute | 12.2 | 8.83 | 0.72 |  |
| 845 | Cleave | 12.0 | 7.55 | 0.63 |  |
| 12294 | Mortal Strike | 9.78 | 4.61 | 0.47 |  |
| 7384 | Overpower | 8.00 | 5.47 | 0.68 |  |
| 1269383 | Heroic Strike | 0.44 | 3.27 | 7.37 |  |
| 446035 | Bladestorm | 1.56 | 1.72 | 1.11 |  |
| 260708 | Sweeping Strikes | 1.78 | 1.26 | 0.71 |  |
| 6552 | Pummel | 2.44 | 0.56 | 0.23 |  |
| 167105 | Colossus Smash | 1.33 | 1.66 | 1.24 |  |
| 23920 | Spell Reflection | 1.56 | 1.09 | 0.70 |  |
| 126664 | Charge | 0.22 | 1.53 | 6.89 |  |
| 107574 | Avatar | 0.67 | 0.95 | 1.43 |  |
| 386208 | Defensive Stance | 0.67 | 0.88 | 1.32 |  |
| 386164 | Battle Stance | 0.67 | 0.87 | 1.31 |  |
| 1464 | Slam | 0.44 | 0.83 | 1.86 |  |
| 52174 | Heroic Leap | 0.44 | 0.74 | 1.65 |  |
| 118038 | Die by the Sword | 0.44 | 0.44 | 0.99 |  |
| 202168 | Impending Victory | 0.22 | 0.23 | 1.06 |  |
| 97462 | Rallying Cry | 0.22 | 0.22 | 1.00 |  |
| 107570 | Storm Bolt | 0.22 | 0.11 | 0.47 |  |
| 1295132 | Liquid Luster | 0.22 | 0.09 | 0.42 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.08 | 0.36 |  |
| 100 | Charge | 0.22 | 0.00 | 0.00 | never cast |
| 6673 | Battle Shout | 0.00 | 0.09 | - | ours-only |
| 46968 | Shockwave | 0.00 | 0.02 | - | ours-only |
| 1231411 | Recuperate | 0.00 | 0.01 | - | ours-only |


