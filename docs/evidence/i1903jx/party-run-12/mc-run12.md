# mplus-compare: Rq8vjW6TXLaMwYPA#1 against run12

Command: `mplus-compare all --ref 26582959 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903jx/work/../unpacked/run12.sqlite:3 --level 24 --out mc12`

## Largest gaps

Ranked by the shortfall |1 - ours/reference| times the reference value's share of its table (a term where ours is ahead is not listed).

| # | section | what | reference | ours | ratio | weight | source |
|---|---|---|---|---|---|---|---|
| 1 | audit | Rogue-Outlaw Blade Flurry /cs | 445.4k | 163.7k | 0.37 | 0.56 | audit ability table |
| 2 | audit | Shaman-Restoration Acid Rain /cs | 61.7k | 39.5k | 0.64 | 0.81 | audit ability table |
| 3 | audit | Druid-Feral damage per in-combat second | 1.23M | 473.3k | 0.39 | 0.36 | audit: fight 0-270.003 s |
| 4 | gather | Rogue-Outlaw stack damage /s | 1.85M | 508.7k | 0.27 | 0.26 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 5 | census | Druid-Feral Swipe cpm | 14.0 | 5.16 | 0.37 | 0.28 | census |
| 6 | gather | Druid-Feral stack damage /s | 2.55M | 1.31M | 0.51 | 0.36 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 7 | audit | Druid-Feral Rip /cs | 292.9k | 98.2k | 0.34 | 0.24 | audit ability table |
| 8 | audit | Warrior-Arms damage per in-combat second | 929.7k | 450.9k | 0.49 | 0.27 | audit: fight 0-270.003 s |
| 9 | gather | Warrior-Arms stack damage /s | 1.79M | 849.1k | 0.48 | 0.25 | gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 10 | audit | Warrior-Arms Reap the Storm /cs | 184.5k | 69.3k | 0.38 | 0.20 | audit ability table |
| 11 | audit | Rogue-Outlaw damage per in-combat second | 794.2k | 383.3k | 0.48 | 0.23 | audit: fight 0-270.003 s |
| 12 | survival | tank Stagger cleared /s | 913.3k | 363.7k | 0.40 | 0.18 | survival: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 13 | audit | Druid-Feral Rampant Ferocity /cs | 184.8k | 59.1k | 0.32 | 0.15 | audit ability table |
| 14 | census | Warrior-Arms Mortal Strike cpm | 9.78 | 4.39 | 0.45 | 0.17 | census |
| 15 | census | Rogue-Outlaw Blade Flurry cpm | 6.44 | 0.00 | 0.00 | 0.09 | census |
| 16 | census | Shaman-Restoration Healing Wave cpm | 7.33 | 3.86 | 0.53 | 0.19 | census |
| 17 | tank-gather | tank walk speed | 11.8 | 10.8 | 0.91 | 1.00 | tank-gather: gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s |
| 18 | audit | Monk-Brewmaster Harmonic Surge /cs | 63.1k | 28.7k | 0.46 | 0.15 | audit ability table |
| 19 | audit | Warrior-Arms Cleave /cs | 121.0k | 45.2k | 0.37 | 0.13 | audit ability table |
| 20 | audit | Warrior-Arms Bladestorm /cs | 131.8k | 60.9k | 0.46 | 0.14 | audit ability table |
| 21 | audit | Druid-Feral Dreadful Wound /cs | 117.6k | 29.7k | 0.25 | 0.10 | audit ability table |
| 22 | census | Warrior-Arms Cleave cpm | 12.0 | 8.05 | 0.67 | 0.21 | census |
| 23 | audit | Warrior-Arms Dreadnaught /cs | 91.9k | 27.5k | 0.30 | 0.10 | audit ability table |
| 24 | audit | Druid-Feral Frantic Frenzy /cs | 118.6k | 37.5k | 0.32 | 0.10 | audit ability table |
| 25 | audit | Monk-Brewmaster Overwhelming Force /cs | 53.3k | 28.3k | 0.53 | 0.13 | audit ability table |

## Damage per in-combat second per spec and ability

- source: reference Rq8vjW6TXLaMwYPA#1 DamageDone/Friendlies and Casts/Friendlies events, fight 0-270.003 s
- source: ours run12 runs 3: Combat.damage.done (target_entry > 0), Combat.rotation.cast_verified / cast_unverified (not-cast reasons out), Combat.heal.cast of unverified spells; 6 parties, window run
- source: in-combat seconds: a player's damage and cast times merged where <= 5 s apart, +1 s per interval (both sides)
- headline: party ratio **0.47**; Monk-Brewmaster ratio **0.57**; Shaman-Restoration ratio **0.84**; Druid-Feral ratio **0.39**; Rogue-Outlaw ratio **0.48**; Warrior-Arms ratio **0.49**

### Per spec, reference against ours pooled over the parties

Source: tgt/s = distinct hostile targets damaged per 1-s bin with damage; 7+ tgt = only the 1-s bins with 7 or more targets

| spec | ref dmg | ref cs | ref /cs | ours dmg/party | ours cs/party | ours /cs | ratio /cs | tgt/s ref | tgt/s ours | ref /s 7+ tgt | ours /s 7+ tgt | ratio 7+ tgt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | 101192257 | 248.2 | 407.8k | 223.73M | 960.0 | 233.1k | 0.57 | 9.71 | 3.97 | 510.7k | 444.0k | 0.87 |
| Shaman-Restoration | 17518156 | 229.5 | 76.3k | 61.18M | 955.7 | 64.0k | 0.84 | 5.60 | 3.01 | 234.2k | 203.9k | 0.87 |
| Druid-Feral | 254885533 | 207.6 | 1.23M | 390.73M | 825.6 | 473.3k | 0.39 | 10.0 | 4.09 | 1.51M | 1.02M | 0.68 |
| Rogue-Outlaw | 188189442 | 236.9 | 794.2k | 343.40M | 895.9 | 383.3k | 0.48 | 9.06 | 3.59 | 1.04M | 830.2k | 0.80 |
| Warrior-Arms | 204436905 | 219.9 | 929.7k | 410.98M | 911.4 | 450.9k | 0.49 | 9.78 | 3.73 | 1.15M | 942.1k | 0.82 |
| party (sum of /cs) | - | - | 3.44M | - | - | 1.60M | 0.47 | - | - | - | - | - |

### Per party: damage per in-combat second, sum of the matched specs

| party | window s | ends | sum /cs | of ref | Brewma | Restor | Feral | Outlaw | Arms |
|---|---|---|---|---|---|---|---|---|---|
| run12 run 3 wa | 438.3 | key start to first wipe | 1.96M | 0.57 | 280.7k | 69.7k | 568.3k | 475.7k | 567.5k |
| run12 run 3 wd | 436.5 | key start to first wipe | 1.94M | 0.56 | 277.2k | 84.5k | 542.6k | 459.5k | 576.0k |
| run12 run 3 wc | 661.1 | key start to first wipe | 1.91M | 0.56 | 302.4k | 67.4k | 536.6k | 410.1k | 597.2k |
| run12 run 3 wf | 1755.6 | key start to first wipe | 1.64M | 0.48 | 235.7k | 61.2k | 511.1k | 376.8k | 457.9k |
| run12 run 3 wb | 2432.9 | key start to first wipe | 1.46M | 0.42 | 211.7k | 62.7k | 419.1k | 372.8k | 393.3k |
| run12 run 3 we | 1279.2 | key start to first wipe | 1.40M | 0.41 | 203.1k | 58.8k | 410.6k | 336.1k | 387.0k |

### Monk-Brewmaster: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1271011 | Harmonic Surge | 0.00 | - | 15.5 | 38.4k | 47.5 | 63.1k | 0.00 | - | 12.3 | 51.5k | 28.7k | 0.46 | 34.4k | low |
| 452333 | Overwhelming Force | 0.00 | - | 13.1 | 18.8k | 0.00 | 53.3k | 0.00 | - | 12.1 | 20.1k | 28.3k | 0.53 | 25.0k | low |
| 100780 | Tiger Palm | 9.67 | 1.00 | 7.19 | 181.9k | 35.0 | 29.3k | 11.1 | 0.98 | 11.2 | 143.9k | 26.1k | 0.89 | 3199.1 |  |
| 121253 | Keg Smash | 11.4 | 8.98 | 8.13 | 19.5k | 39.8 | 33.2k | 11.6 | 4.11 | 8.15 | 23.9k | 19.0k | 0.57 | 14.2k | low |
| 196733 | Special Delivery | 0.00 | - | 7.27 | 13.1k | 43.9 | 29.6k | 0.00 | - | 6.21 | 11.0k | 14.5k | 0.49 | 15.2k | low |
| 205523 | Blackout Kick | 10.4 | 2.84 | 5.52 | 45.8k | 40.2 | 22.5k | 12.5 | 2.28 | 8.46 | 41.5k | 19.7k | 0.88 | 2797.9 |  |
| 1301418 | Aflame | 0.00 | - | 7.14 | 3276.2 | 43.1 | 29.1k | 0.00 | - | 4.42 | 2876.3 | 10.3k | 0.35 | 18.8k | low |
| 450763 | Aspect of Harmony | 0.00 | - | 3.43 | 3228.5 | 0.00 | 14.0k | 0.00 | - | 8.31 | 7471.4 | 19.4k | 1.38 | -5378.6 |  |
| 1265133 | Empty Barrel | 0.00 | - | 4.74 | 57.1k | 48.8 | 19.3k | 0.00 | - | 4.81 | 47.6k | 11.2k | 0.58 | 8121.1 | low |
| 1292919 | Coalescence | 0.00 | - | 5.39 | 2983.6 | 0.00 | 22.0k | 0.00 | - | 3.64 | 3477.2 | 8480.8 | 0.39 | 13.5k | low |
| 115181 | Breath of Fire | 10.2 | 9.29 | 4.50 | 11.7k | 44.4 | 18.3k | 11.2 | 4.05 | 4.73 | 14.6k | 11.0k | 0.60 | 7305.7 |  |
| 148135 | Chi Burst | 0.00 | 10.5 | 5.01 | 80.5k | 42.9 | 20.4k | 0.00 | 2.97 | 2.43 | 79.7k | 5671.9 | 0.28 | 14.8k | low |
| 387621 | Dragonfire Brew | 0.00 | - | 3.90 | 5330.1 | 45.0 | 15.9k | 0.00 | - | 2.69 | 4569.5 | 6275.8 | 0.39 | 9618.2 | low |
| 322109 | Touch of Death | 0.48 | 1.00 | 1.71 | 865.0k | 0.00 | 6971.4 | 0.51 | 1.00 | 3.05 | 836.1k | 7112.7 | 1.02 | -141.3 |  |
| 227291 | [pet] Stomp | 0.00 | - | 2.39 | 18.2k | 45.1 | 9761.6 | 0.00 | - | 0.67 | 14.1k | 1557.3 | 0.16 | 8204.3 | low |
| 123725 | Breath of Fire | 0.00 | 22.0 | 1.52 | 1660.0 | 44.2 | 6194.3 | 0.00 | 8.83 | 0.91 | 1289.7 | 2120.5 | 0.34 | 4073.8 | low |
| 0 | Melee | 0.00 | - | 1.11 | 14.8k | 42.1 | 4544.8 | 0.00 | - | 1.62 | 11.8k | 3764.5 | 0.83 | 780.3 |  |
| 1301619 | Fiery Shrapnel | 0.00 | - | 1.27 | 3194.1 | 45.4 | 5161.4 | 0.00 | - | 1.19 | 3651.3 | 2779.0 | 0.54 | 2382.4 | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.64 | 7956.6 | 40.7 | 2597.1 | 0.00 | - | 0.65 | 9242.0 | 1513.0 | 0.58 | 1084.0 | low |
| 1305374 | Devour Morsel | 0.00 | - | 0.22 | 15.6k | 42.9 | 880.6 | 0.00 | - | 0.56 | 14.7k | 1295.5 | 1.47 | -414.8 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.16 | 6293.5 | 0.00 | 659.4 | 0.00 | - | 0.53 | 8411.5 | 1233.9 | 1.87 | -574.6 |  |
| 0 | [pet] Melee | 0.00 | - | 0.10 | 3450.1 | 43.3 | 417.1 | 0.00 | - | 0.60 | 12.8k | 1393.6 | 3.34 | -976.5 |  |
| 450820 | Purified Spirit | - | - | - | - | - | - | 0.00 | - | 0.48 | 25.3k | 1126.5 | - | -1126.5 | ours-only |
| 1287663 | Rune of Lingering | 0.00 | - | 0.07 | 392.9 | 0.00 | 280.3 | 0.00 | - | 0.14 | 375.9 | 322.1 | 1.15 | -41.9 |  |
| 107270 | Spinning Crane Kick | 0.00 | 19.0 | 0.04 | 2312.0 | 63.2 | 177.0 | 0.00 | 16.2 | 0.07 | 3530.2 | 159.3 | 0.90 | 17.7 |  |
| 116844 | Ring of Peace | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 123986 | Chi Burst | 1.45 | 0.00 | 0.00 | - | - | 0.00 | 1.44 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 1.45 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 119381 | Leg Sweep | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 0.80 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1241059 | Celestial Infusion | 2.90 | 0.00 | 0.00 | - | - | 0.00 | 3.28 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 119582 | Purifying Brew | 9.91 | 0.00 | 0.00 | - | - | 0.00 | 12.2 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322101 | Expel Harm | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.04 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 115399 | Black Ox Brew | 0.97 | 0.00 | 0.00 | - | - | 0.00 | 1.29 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 218164 | Detox | - | - | - | - | - | - | 0.34 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1236616 | Light's Potential | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115078 | Paralysis | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 116841 | Tiger's Lust | 0.73 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115546 | Provoke | 2.66 | 0.00 | 0.00 | - | - | 0.00 | 0.46 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 116705 | Spear Hand Strike | 2.42 | 0.00 | 0.00 | - | - | 0.00 | 1.14 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322729 | Spinning Crane Kick | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 0.17 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.62 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 109132 | Roll | 3.38 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.05 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115203 | Fortifying Brew | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Shaman-Restoration: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 378597 | Acid Rain | 0.00 | - | 80.8 | 22.5k | 40.7 | 61.7k | 0.00 | - | 61.8 | 21.2k | 39.5k | 0.64 | 22.2k |  |
| 188443 | Chain Lightning | 1.57 | 3.00 | 9.28 | 90.3k | 66.7 | 7083.4 | 5.45 | 2.74 | 27.0 | 69.6k | 17.3k | 2.44 | -10.2k |  |
| 1310209 | Void Eruption | 0.00 | - | 6.22 | 5065.0 | 41.4 | 4744.8 | 0.00 | - | 2.70 | 5738.4 | 1728.2 | 0.36 | 3016.5 | low |
| 285452 | Lava Burst | 0.00 | 1.00 | 1.87 | 163.9k | 100.0 | 1428.6 | 0.00 | 0.88 | 5.01 | 151.9k | 3205.5 | 2.24 | -1776.9 |  |
| 188196 | Lightning Bolt | 0.52 | 1.00 | 1.20 | 104.8k | 50.0 | 913.7 | 0.65 | 0.97 | 1.75 | 107.0k | 1119.1 | 1.22 | -205.4 |  |
| 188389 | Flame Shock | 0.52 | 8.50 | 0.55 | 5648.2 | 29.4 | 418.4 | 0.00 | 8.79 | 1.57 | 6017.2 | 1005.3 | 2.40 | -586.9 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.03 | 5874.0 | 0.00 | 25.6 | 0.00 | - | 0.12 | 7355.6 | 77.0 | 3.01 | -51.4 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.01 | 367.0 | 0.00 | 9.59 | 0.00 | - | 0.04 | 376.0 | 23.2 | 2.42 | -13.6 |  |
| 0 | Melee | - | - | - | - | - | - | 0.00 | - | 0.01 | 376.1 | 7.21 | - | -7.21 | ours-only |
| 470411 | Flame Shock | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.14 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239001 | Gather Berries | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1064 | Chain Heal | 8.10 | 0.00 | 0.00 | - | - | 0.00 | 6.23 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 462854 | Skyfury | - | - | - | - | - | - | 0.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 98008 | Spirit Link Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.26 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 383013 | Poison Cleansing Totem | - | - | - | - | - | - | 0.07 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 108271 | Astral Shift | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.36 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108280 | Healing Tide Totem | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.37 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77472 | Healing Wave | 8.63 | 0.00 | 0.00 | - | - | 0.00 | 4.73 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 8004 | Healing Surge | - | - | - | - | - | - | 2.90 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1267068 | Stormstream Totem | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.40 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77130 | Purify Spirit | 1.05 | 0.00 | 0.00 | - | - | 0.00 | 1.38 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192077 | Wind Rush Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 73685 | Unleash Life | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 2.00 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 378081 | Nature's Swiftness | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 0.99 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1295132 | Liquid Luster | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192058 | Capacitor Totem | - | - | - | - | - | - | 0.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 51505 | Lava Burst | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 1.43 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 33697 | Blood Fury | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.40 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 61295 | Riptide | 6.54 | 0.00 | 0.00 | - | - | 0.00 | 8.62 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 57994 | Wind Shear | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.36 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5394 | Healing Stream Totem | 2.88 | 0.00 | 0.00 | - | - | 0.00 | 3.60 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 444995 | Surging Totem | 2.09 | 0.00 | 0.00 | - | - | 0.00 | 1.94 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2645 | Ghost Wolf | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2825 | Bloodlust | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.03 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239490 | Placing Offering | 1.31 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 108287 | Totemic Projection | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 0.76 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 79206 | Spiritwalker's Grace | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 58875 | Spirit Walk | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1291894 | Soulcoiler Ritual Vessel | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Druid-Feral: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1079 | Rip | 0.00 | - | 23.9 | 34.1k | 39.7 | 292.9k | 1.45 | 130.0 | 20.8 | 31.2k | 98.2k | 0.34 | 194.7k | low |
| 391710 | Rampant Ferocity | 0.00 | - | 15.1 | 60.4k | 45.5 | 184.8k | 0.00 | - | 12.5 | 75.7k | 59.1k | 0.32 | 125.6k | low |
| 1244079 | Frantic Frenzy | 0.00 | 153.8 | 9.66 | 40.1k | 37.7 | 118.6k | 0.00 | 47.0 | 7.93 | 33.8k | 37.5k | 0.32 | 81.1k | low |
| 441812 | Dreadful Wound | 0.00 | - | 9.58 | 30.0k | 45.5 | 117.6k | 0.00 | - | 6.28 | 25.1k | 29.7k | 0.25 | 87.9k | low |
| 155722 | Rake | 0.00 | 13.1 | 5.20 | 32.6k | 47.4 | 63.9k | 0.00 | 9.87 | 11.2 | 30.1k | 52.9k | 0.83 | 11.0k |  |
| 441591 | Ravage | 6.36 | 11.0 | 6.28 | 65.8k | 37.9 | 77.0k | 5.43 | 3.76 | 6.66 | 92.7k | 31.5k | 0.41 | 45.5k | low |
| 1263908 | Unseen Swipe | 0.00 | - | 6.42 | 23.7k | 43.0 | 78.8k | 0.00 | - | 4.83 | 28.0k | 22.9k | 0.29 | 55.9k | low |
| 106785 | Swipe | 18.2 | 9.38 | 6.66 | 28.7k | 76.1 | 81.7k | 7.29 | 4.56 | 3.50 | 29.9k | 16.6k | 0.20 | 65.2k | low |
| 391356 | Tear | 0.00 | - | 5.64 | 16.6k | 38.8 | 69.2k | 0.00 | - | 4.73 | 14.3k | 22.4k | 0.32 | 46.8k | low |
| 285381 | Primal Wrath | 6.65 | 10.3 | 4.26 | 45.6k | 43.7 | 52.3k | 4.37 | 5.58 | 3.53 | 41.1k | 16.7k | 0.32 | 35.6k | low |
| 22568 | Ferocious Bite | 10.4 | 1.00 | 3.23 | 228.5k | 38.9 | 39.6k | 8.08 | 0.97 | 5.01 | 181.4k | 23.7k | 0.60 | 15.9k | low |
| 0 | Melee | 0.00 | - | 1.35 | 12.5k | 44.6 | 16.6k | 0.00 | - | 3.30 | 11.7k | 15.6k | 0.94 | 936.7 |  |
| 1822 | Rake | 8.96 | 2.00 | 0.85 | 34.8k | 51.6 | 10.4k | 10.7 | 1.82 | 2.61 | 38.0k | 12.4k | 1.19 | -1964.0 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.96 | 9825.5 | 44.8 | 11.7k | 0.00 | - | 0.80 | 11.3k | 3763.9 | 0.32 | 7971.9 | low |
| 1310209 | Void Eruption | 0.00 | - | 0.56 | 7064.1 | 37.8 | 6838.5 | 0.00 | - | 0.76 | 8411.3 | 3611.7 | 0.53 | 3226.9 | low |
| 1271863 | Unseen Slash | 0.00 | - | 0.07 | 27.1k | 28.6 | 912.5 | 0.00 | - | 2.01 | 37.7k | 9505.3 | 10.4 | -8592.8 |  |
| 5221 | Shred | - | - | - | - | - | - | 7.53 | 0.99 | 1.83 | 69.4k | 8640.4 | - | -8640.4 | ours-only |
| 1271636 | Twin Claw | 0.00 | - | 0.14 | 40.4k | 44.4 | 1751.3 | 0.00 | - | 0.65 | 38.6k | 3062.9 | 1.75 | -1311.6 |  |
| 1305374 | Devour Morsel | 0.00 | - | 0.12 | 20.4k | 53.3 | 1473.0 | 0.00 | - | 0.53 | 18.8k | 2496.4 | 1.69 | -1023.4 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.07 | 6104.0 | 0.00 | 882.0 | 0.00 | - | 0.22 | 6731.1 | 1059.9 | 1.20 | -177.9 |  |
| 1263890 | Unseen Slash | 0.00 | - | 0.02 | 13.9k | 66.7 | 201.2 | 0.00 | - | 0.32 | 12.3k | 1499.7 | 7.45 | -1298.5 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.03 | 381.0 | 0.00 | 372.5 | 0.00 | - | 0.07 | 375.9 | 350.2 | 0.94 | 22.3 |  |
| 1261867 | Heart of the Wild | - | - | - | - | - | - | 0.47 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1271538 | Burn Incense | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 58984 | Shadowmeld | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 252216 | Tiger Dash | 0.87 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61336 | Survival Instincts | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.30 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5215 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 106839 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | 1.05 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22812 | Barkskin | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.67 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.84 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 93985 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1126 | Mark of the Wild | - | - | - | - | - | - | 0.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1243807 | Frantic Frenzy | 1.16 | 0.00 | 0.00 | - | - | 0.00 | 1.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2782 | Remove Corruption | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 1.70 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 768 | Cat Form | - | - | - | - | - | - | 0.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 102547 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.84 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5487 | Bear Form | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.74 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 99 | Incapacitating Roar | 0.29 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.04 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77764 | Stampeding Roar | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2908 | Soothe | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.15 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22842 | Frenzied Regeneration | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.62 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239490 | Placing Offering | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5217 | Tiger's Fury | 1.73 | 0.00 | 0.00 | - | - | 0.00 | 2.16 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.04 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1236994 | Potion of Recklessness | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Rogue-Outlaw: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 22482 | Blade Flurry | 0.00 | 117.0 | 56.1 | 15.6k | 0.00 | 445.4k | 0.00 | 126.4 | 42.7 | 15.3k | 163.7k | 0.37 | 281.7k | low |
| 271881 | Blade Rush | 0.00 | 10.5 | 8.78 | 83.0k | 48.2 | 69.7k | 0.00 | 4.30 | 5.72 | 72.1k | 21.9k | 0.31 | 47.8k | low |
| 429951 | Blade Flurry | 0.00 | 3.74 | 6.36 | 55.1k | 48.8 | 50.5k | 0.00 | 4.34 | 4.15 | 43.2k | 15.9k | 0.32 | 34.6k | low |
| 0 | Melee | 0.00 | - | 3.21 | 10.7k | 45.4 | 25.5k | 0.00 | - | 6.14 | 11.3k | 23.5k | 0.92 | 1960.2 |  |
| 315341 | Between the Eyes | 10.9 | 1.00 | 3.23 | 141.4k | 53.5 | 25.7k | 12.1 | 0.98 | 5.46 | 106.6k | 20.9k | 0.82 | 4737.7 |  |
| 86392 | Main Gauche | 0.00 | - | 3.25 | 35.0k | 44.6 | 25.8k | 0.00 | - | 4.99 | 26.5k | 19.1k | 0.74 | 6709.9 |  |
| 315585 | Instant Poison | 0.00 | - | 3.25 | 2442.4 | 47.3 | 25.8k | 0.00 | - | 2.33 | 1853.6 | 8944.8 | 0.35 | 16.9k | low |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.52 | 143.5k | 54.5 | 20.0k | 0.00 | - | 3.63 | 123.0k | 13.9k | 0.70 | 6068.9 |  |
| 2098 | Dispatch | 9.12 | 1.00 | 1.97 | 102.7k | 52.8 | 15.6k | 10.9 | 0.98 | 3.67 | 79.0k | 14.1k | 0.90 | 1547.4 |  |
| 57842 | Killing Spree | 0.00 | 7.83 | 1.80 | 71.9k | 44.7 | 14.3k | 0.00 | 8.18 | 4.01 | 55.4k | 15.4k | 1.08 | -1094.3 |  |
| 57841 | Killing Spree | 0.00 | 8.00 | 1.73 | 67.9k | 35.4 | 13.7k | 0.00 | 8.16 | 3.92 | 54.3k | 15.0k | 1.09 | -1264.1 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.61 | 5523.7 | 52.9 | 12.8k | 0.00 | - | 1.19 | 5655.3 | 4563.9 | 0.36 | 8258.0 | low |
| 185763 | Pistol Shot | 14.2 | 1.00 | 0.95 | 31.8k | 69.6 | 7514.2 | 7.57 | 2.97 | 2.40 | 24.5k | 9192.0 | 1.22 | -1677.8 |  |
| 441144 | Unseen Blade | 0.00 | - | 0.97 | 47.9k | 36.8 | 7688.4 | 0.00 | - | 2.17 | 40.9k | 8328.5 | 1.08 | -640.1 |  |
| 1265918 | Scoundrel Strike | 0.00 | - | 0.91 | 39.6k | 51.2 | 7192.5 | 0.00 | - | 1.79 | 31.0k | 6866.6 | 0.95 | 325.9 |  |
| 1310209 | Void Eruption | 0.00 | - | 1.05 | 9544.6 | 52.4 | 8378.7 | 0.00 | - | 1.10 | 10.9k | 4207.2 | 0.50 | 4171.5 | low |
| 193315 | Sinister Strike | 11.1 | 1.00 | 0.49 | 20.8k | 40.9 | 3858.8 | 10.1 | 0.98 | 0.67 | 15.6k | 2563.6 | 0.66 | 1295.2 |  |
| 462240 | Dispatch (Coup de Grace) | 0.00 | - | 0.38 | 78.7k | 33.3 | 2988.4 | 0.00 | - | 0.77 | 71.8k | 2964.0 | 0.99 | 24.4 |  |
| 1305395 | Breath of Corruption | 0.00 | - | 0.38 | 34.1k | 47.6 | 3024.1 | 0.00 | - | 0.64 | 39.6k | 2459.2 | 0.81 | 564.9 |  |
| 1306635 | Venomfang | 0.00 | - | 0.32 | 2368.8 | 46.3 | 2569.3 | 0.00 | - | 0.74 | 3108.4 | 2832.9 | 1.10 | -263.6 |  |
| 197834 | Sinister Strike | 0.00 | 0.43 | 0.19 | 18.7k | 31.6 | 1500.1 | 0.00 | 0.80 | 0.55 | 15.8k | 2127.3 | 1.42 | -627.2 |  |
| 462239 | Dispatch (Coup de Grace) | 0.00 | - | 0.22 | 46.4k | 44.4 | 1764.1 | 0.00 | - | 0.40 | 35.5k | 1540.3 | 0.87 | 223.8 |  |
| 462140 | Dispatch (Coup de Grace) | 0.00 | - | 0.20 | 42.2k | 33.3 | 1602.3 | 0.00 | - | 0.42 | 36.4k | 1596.7 | 1.00 | 5.58 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5969.0 | 0.00 | 831.3 | 0.00 | - | 0.33 | 7570.9 | 1257.7 | 1.51 | -426.4 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.05 | 373.5 | 0.00 | 357.8 | 0.00 | - | 0.09 | 376.0 | 359.5 | 1.00 | -1.64 |  |
| 5938 | Shiv | 0.51 | 1.00 | 0.01 | 8743.0 | 50.0 | 73.8 | 0.32 | 1.00 | 0.01 | 6742.7 | 36.4 | 0.49 | 37.4 | low |
| 51690 | Killing Spree | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 2.03 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5277 | Evasion | - | - | - | - | - | - | 0.25 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 185311 | Crimson Vial | - | - | - | - | - | - | 0.58 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13877 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | 5.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1966 | Feint | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.89 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2094 | Blind | - | - | - | - | - | - | 0.07 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13750 | Adrenaline Rush | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 1.99 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1766 | Kick | 2.53 | 0.00 | 0.00 | - | - | 0.00 | 0.66 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1784 | Stealth | 0.76 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2983 | Sprint | 3.80 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1277933 | Preparation | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 408 | Kidney Shot | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 31224 | Cloak of Shadows | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.27 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 315496 | Slice and Dice | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 195457 | Grappling Hook | 1.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 381989 | Keep It Rolling | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 0.69 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6770 | Sap | 0.51 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 426586 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1214909 | Roll the Bones | 1.01 | 0.00 | 0.00 | - | - | 0.00 | 2.40 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 271877 | Blade Rush | 4.81 | 0.00 | 0.00 | - | - | 0.00 | 4.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.04 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 441776 | Coup de Grace | 2.28 | 0.00 | 0.00 | - | - | 0.00 | 2.69 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1224098 | Tricks of the Trade | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Warrior-Arms: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 446005 | Reap the Storm | 0.00 | - | 19.8 | 81.1k | 43.8 | 184.5k | 0.00 | - | 15.4 | 91.2k | 69.3k | 0.38 | 115.2k | low |
| 50622 | Bladestorm | 0.00 | 123.1 | 14.2 | 33.6k | 44.0 | 131.8k | 0.00 | 40.4 | 13.5 | 40.5k | 60.9k | 0.46 | 71.0k | low |
| 845 | Cleave | 14.7 | 10.2 | 13.0 | 48.4k | 45.8 | 121.0k | 10.3 | 4.62 | 10.0 | 56.9k | 45.2k | 0.37 | 75.8k | low |
| 315961 | Dreadnaught | 0.00 | - | 9.89 | 34.6k | 57.7 | 91.9k | 0.00 | - | 6.10 | 42.1k | 27.5k | 0.30 | 64.4k | low |
| 260798 | Execute | 0.00 | 1.87 | 6.98 | 138.6k | 61.2 | 64.9k | 0.00 | 1.48 | 9.19 | 140.0k | 41.4k | 0.64 | 23.4k |  |
| 7384 | Overpower | 9.82 | 1.86 | 4.56 | 139.2k | 59.7 | 42.4k | 7.84 | 1.52 | 5.65 | 127.9k | 25.5k | 0.60 | 16.9k |  |
| 12294 | Mortal Strike | 12.0 | 1.14 | 2.92 | 119.3k | 50.0 | 27.1k | 5.63 | 3.92 | 9.02 | 110.7k | 40.7k | 1.50 | -13.5k |  |
| 445579 | Slayer's Strike | 0.00 | - | 3.91 | 101.1k | 45.6 | 36.3k | 0.00 | - | 4.94 | 98.9k | 22.3k | 0.61 | 14.0k |  |
| 1269383 | Heroic Strike | 0.55 | 21.5 | 4.17 | 198.0k | 62.8 | 38.7k | 2.28 | 2.82 | 3.67 | 154.0k | 16.5k | 0.43 | 22.2k | low |
| 1300660 | Concussive Slam | 0.00 | - | 3.77 | 14.6k | 58.6 | 35.0k | 0.00 | - | 3.18 | 16.4k | 14.4k | 0.41 | 20.7k | low |
| 388539 | Rend | 0.00 | - | 3.35 | 6856.6 | 47.5 | 31.1k | 0.00 | - | 2.40 | 6364.6 | 10.8k | 0.35 | 20.3k | low |
| 262115 | Deep Wounds | 0.00 | - | 2.44 | 7575.3 | 43.9 | 22.7k | 0.00 | - | 3.73 | 10.4k | 16.8k | 0.74 | 5866.0 |  |
| 1464 | Slam | 0.55 | 31.5 | 2.63 | 85.2k | 49.2 | 24.4k | 1.12 | 10.1 | 3.27 | 78.5k | 14.7k | 0.60 | 9671.5 |  |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.58 | 138.7k | 44.7 | 24.0k | 0.00 | - | 2.86 | 111.9k | 12.9k | 0.54 | 11.1k | low |
| 0 | Melee | 0.00 | - | 1.71 | 31.0k | 33.6 | 15.9k | 0.00 | - | 3.11 | 28.9k | 14.0k | 0.88 | 1891.0 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.03 | 4400.9 | 42.3 | 9546.5 | 0.00 | - | 0.84 | 4227.9 | 3788.4 | 0.40 | 5758.0 | low |
| 1310209 | Void Eruption | 0.00 | - | 0.94 | 7232.1 | 41.7 | 8748.4 | 0.00 | - | 0.83 | 8338.1 | 3746.4 | 0.43 | 5002.0 | low |
| 167105 | Colossus Smash | 1.64 | 11.3 | 0.85 | 25.6k | 48.5 | 7902.8 | 2.03 | 3.39 | 0.75 | 29.7k | 3399.7 | 0.43 | 4503.1 | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.82 | 10.2k | 43.4 | 7669.5 | 0.00 | - | 0.75 | 10.9k | 3382.1 | 0.44 | 4287.5 | low |
| 1306635 | Venomfang | 0.00 | - | 0.27 | 1900.7 | 40.0 | 2506.6 | 0.00 | - | 0.46 | 2109.7 | 2059.3 | 0.82 | 447.3 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5851.8 | 0.00 | 904.8 | 0.00 | - | 0.24 | 6478.5 | 1068.6 | 1.18 | -163.8 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.04 | 365.1 | 0.00 | 368.6 | 0.00 | - | 0.08 | 376.9 | 356.1 | 0.97 | 12.5 |  |
| 202168 | Impending Victory | 0.27 | 1.00 | 0.00 | 3995.0 | 0.00 | 18.2 | 0.45 | 1.34 | 0.02 | 7361.6 | 74.0 | 4.08 | -55.9 |  |
| 52174 | Heroic Leap | 0.55 | 4.00 | 0.01 | 1387.0 | 12.5 | 50.5 | 0.00 | - | 0.00 | 2155.4 | 20.5 | 0.41 | 30.0 | low |
| 126664 | Charge | 0.27 | 1.00 | 0.00 | 1045.0 | 0.00 | 4.75 | 0.00 | 4.10 | 0.01 | 2090.0 | 45.5 | 9.57 | -40.7 |  |
| 107570 | Storm Bolt | 0.27 | 1.00 | 0.00 | 4011.0 | 100.0 | 18.2 | 0.10 | 1.00 | 0.00 | 2746.9 | 4.52 | 0.25 | 13.7 | low |
| 46968 | Shockwave | - | - | - | - | - | - | 0.03 | 1.00 | 0.00 | 1839.3 | 1.01 | - | -1.01 | ours-only |
| 97462 | Rallying Cry | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.29 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 100 | Charge | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.32 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 281000 | Execute | 15.0 | 0.00 | 0.00 | - | - | 0.00 | 12.0 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 107574 | Avatar | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.10 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 118038 | Die by the Sword | 0.55 | 0.00 | 0.00 | - | - | 0.00 | 0.48 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 260708 | Sweeping Strikes | 2.18 | 0.00 | 0.00 | - | - | 0.00 | 1.57 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386208 | Defensive Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.39 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 446035 | Bladestorm | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 2.23 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386164 | Battle Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.36 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6552 | Pummel | 3.00 | 0.00 | 0.00 | - | - | 0.00 | 0.89 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 23920 | Spell Reflection | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 1.50 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6673 | Battle Shout | - | - | - | - | - | - | 0.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295132 | Liquid Luster | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.10 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |


## Tank survival: damage taken, avoidance, absorbs, the deferred-damage pool, healing received

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster (actor 1): DamageTaken/Friendlies and Healing/Friendlies events, gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours run12 runs 3: the Monk-Brewmaster tank's Combat.damage.taken and Combat.damage.stagger_cleared, the members' Combat.heal.done on the tank; 6 parties, gather:1: stand -3 s to +29 s, cut at the tank's death; rates per alive second pooled over the parties
- source: units: after armor and damage-taken modifiers, before absorbs (Warcraft Logs amount + absorbed, ours `original`); pool = Stagger (absorb 115069, tick 124255); the reference's cleared amount = absorbed into the pool - ticks - the pool's change (pool = tick x 20), ours the stagger_cleared rows of a spell
- headline: effective loss ref /s **155.5k**; effective loss ours /s **49.8k**; cleared share ref **0.76**; cleared share ours **0.81**

### Monk-Brewmaster: per second of the window (reference 32 s; ours 192 tank-alive s over 6 parties)

| term | reference | ours | ratio |
|---|---|---|---|
| effective health loss /s (health lost + pool growth - healing) | 155.5k | 49.8k | 0.32 |
| health removed /s (pool ticks included) | 420.9k | 132.5k | 0.31 |
| Stagger ticks /s | 161.1k | 33.1k | 0.21 |
| absorbed into Stagger /s | 1.21M | 447.0k | 0.37 |
| Stagger cleared /s | 913.3k | 363.7k | 0.40 |
| Stagger cleared share | 0.76 | 0.81 | 1.08 |
| incoming after mitigation /s | 1.56M | 602.9k | 0.39 |
| healing received /s (effective) | 397.7k | 132.9k | 0.33 |
| absorbs other than the pool /s | 143.5k | 56.5k | 0.39 |
| melee swings per s | 5.78 | 3.08 | 0.53 |
| share of swings avoided | 0.64 | 0.65 | 1.02 |

### Healing received by spell, per second

| spell | reference | ours |
|---|---|---|
| Vital Flame | 71.2k | 23.3k |
| Celestial Fortune | 71.5k | 20.5k |
| Gai Plin's Imperial Brew | 52.2k | 13.0k |
| Leech | 44.6k | 12.1k |
| Gift of the Ox | 37.2k | 19.3k |
| Refreshing Drink | 25.8k | 3458.1 |
| Chain Heal | 16.2k | 3386.4 |
| Concentrated Silvermoon Health Potion | 19.2k | 0.00 |
| Healing Stream Totem | 10.3k | 7513.9 |
| Riptide | 9478.9 | 5098.0 |
| Stormstream Totem | 8575.0 | 3957.8 |
| Earth Shield | 8503.5 | 3986.0 |
| Healing Rain | 4787.9 | 4077.6 |
| Healing Tide | 4193.0 | 544.6 |
| Ancestral Awakening | 2225.7 | 1592.6 |

### Absorbs other than the pool, per second

| spell | reference | ours |
|---|---|---|
| Celestial Infusion | 80.1k | 36.7k |
| Elixir of Determination | 40.2k | 0.00 |
| Soulcoil Barrier | 16.8k | 15.7k |
| Yu'lon's Grace | 4638.2 | 1541.7 |
| Condensation | 1692.4 | 2604.0 |

### Incoming damage by source creature and ability, per second

| source | ability | reference | ours |
|---|---|---|
| Thornclaw Gatherer / Melee | 587.3k | 394.4k |
| Territorial Matriarch / Melee | 409.2k | 72.9k |
| Keen-Eyed Striker / Melee | 245.8k | 64.5k |
| Spirit of Hunger / Melee | 182.9k | 0.00 |
| Curious Yearling / Melee | 45.7k | 35.0k |
| Earthwhisper Tender / Melee | 54.8k | 20.2k |
| Spirit of Hunger / Feast of Misery | 37.1k | 0.00 |
| Keen-Eyed Striker / Razor Dive | 0.00 | 11.3k |
| Thornclaw Gatherer / Rotten Ground | 0.00 | 4609.5 |

Note: ours: 6 of 205 landed swings came from behind the tank (`front` false)

## Gather to stack: first damage from the stand, burst casts and their targets, compaction

- source: reference Rq8vjW6TXLaMwYPA#1: DamageDone/Friendlies and Casts/Friendlies events 10.3-61 s; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours run12 runs 3: Combat.damage.done and every cast row (rotation, heal, cooldown, kick, item, lust, the chain's draw / tag_cast / ring), each party's chain begin and stand rows (gather:1); 6 parties, each from the chain begin - 6 s to the party's next wipe or stand + 30 s
- source: creatures = distinct creatures the player damages in the 3 s after the cast; the new pack = creatures first hit from begin - 1 s that took no damage before the window
- headline: Brewmaster Keg Smash first after the stand / creatures **ref +0.1 s/13, ours +5.8 s/9.00**; Brewmaster Breath of Fire first after the stand / creatures **ref +3.8 s/16, ours +4.8 s/9**; Restoration Chain Heal first after the stand / creatures **ref +1.2 s/5, ours +12.0 s/8**; Feral Primal Wrath first after the stand / creatures **ref +5.4 s/17, ours +11.9 s/10**; Feral Frantic Frenzy first after the stand / creatures **ref +6.4 s/18, ours +11.4 s/10.5**; Feral Swipe first after the stand / creatures **ref +9.4 s/18, ours +14.4 s/8.00**; Feral Incarnation: Avatar of Ashamane first after the stand / creatures **ref +5.0 s/17, ours +8.9 s/10.5**; Feral Tiger's Fury first after the stand / creatures **ref +5.0 s/17, ours +9.0 s/10.5**; Outlaw Blade Flurry first after the stand / creatures **ref +5.9 s/17, ours +0.9 s/7.50**; Outlaw Killing Spree first after the stand / creatures **ref +2.3 s/12, ours +9.6 s/9.00**; Outlaw Blade Rush first after the stand / creatures **ref +6.7 s/17, ours +4.6 s/7**; Outlaw Adrenaline Rush first after the stand / creatures **ref +1.9 s/12, ours +11.3 s/9.00**; Arms Bladestorm first after the stand / creatures **ref +5.5 s/17, ours +11.2 s/10.0**; Arms Cleave first after the stand / creatures **ref +0.1 s/6, ours +1.7 s/9**; Arms Avatar first after the stand / creatures **ref +4.7 s/17, ours +9.7 s/11.0**; Arms Colossus Smash first after the stand / creatures **ref +4.7 s/17, ours +10.9 s/11.0**; Arms Sweeping Strikes first after the stand / creatures **ref +21.1 s/14, ours +0.7 s/4.00**

### First damage on the new pack (s from the stand) and damage per second in the gather and the stack

| spec | ref first | ref gather /s | ref stack /s | ours first (median) | ours earliest | ours gather /s (median) | ours stack /s (median) |
|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | -9.60 | 26.5k | 852.2k | -3.03 | -6.49 | 13.7k | 471.2k |
| Shaman-Restoration | 3.00 | 0.00 | 117.4k | 2.10 | -2.11 | 0.00 | 98.6k |
| Druid-Feral | 1.40 | 0.00 | 2.55M | 5.07 | 1.44 | 0.00 | 1.31M |
| Rogue-Outlaw | -10.2 | 77.4k | 1.85M | -5.42 | -5.95 | 25.0k | 508.7k |
| Warrior-Arms | -4.00 | 4343.7 | 1.79M | 0.10 | -0.13 | 0.00 | 849.1k |

### Burst and area casts around the stand: reference time/creatures, ours pooled

| spec | cast | ref (s from stand / creatures) | ref first after | ref creatures | ours before n | ours before creatures | ours after n | ours after creatures | ours first after (median per party) |
|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | Keg Smash | -10.1/3 -4.9/7 +0.1/13 +5.8/18 +10.6/18 +15.3/16 +19.3/15 +23.3/13 +28.1/14 | 0.10 | 13 | 10 | 4.00 | 36 | 9.00 | 5.84 |
| Monk-Brewmaster | Breath of Fire | -2.9/8 +3.8/16 +8.6/18 +13.3/18 +18.4/15 +21.4/14 +27.1/14 +29.1/14 | 3.80 | 16 | 0 | - | 39 | 9 | 4.80 |
| Monk-Brewmaster | Invoke Niuzao, the Black Ox | -0.9/8 | - | - | 0 | - | 12 | 5.00 | 0.36 |
| Shaman-Restoration | Chain Heal | +1.2/5 +2.4/7 +4.8/16 +14/17 +18.5/14 +20.2/14 +24.4/8 +28.8/0 | 1.20 | 5 | 0 | - | 25 | 8 | 12.0 |
| Druid-Feral | Primal Wrath | +5.4/17 +11.4/18 +21.4/14 | 5.40 | 17 | 0 | - | 21 | 10 | 11.9 |
| Druid-Feral | Frantic Frenzy | +6.4/18 | 6.40 | 18 | 0 | - | 6 | 10.5 | 11.4 |
| Druid-Feral | Swipe | +9.4/18 +16.4/16 +19.4/15 +22.4/14 +24.4/13 +27.4/14 +29.4/13 | 9.40 | 18 | 0 | - | 10 | 8.00 | 14.4 |
| Druid-Feral | Incarnation: Avatar of Ashamane | +5/17 | 5.00 | 17 | 0 | - | 12 | 10.5 | 8.86 |
| Druid-Feral | Tiger's Fury | +5/17 | 5.00 | 17 | 0 | - | 6 | 10.5 | 8.96 |
| Rogue-Outlaw | Blade Flurry | -2.7/10 +5.9/17 +9.9/14 +13.3/18 +19.3/14 +26/13 | 5.90 | 17 | 0 | - | 18 | 7.50 | 0.91 |
| Rogue-Outlaw | Killing Spree | +2.3/12 +16.5/15 | 2.30 | 12 | 0 | - | 18 | 9.00 | 9.65 |
| Rogue-Outlaw | Blade Rush | -0.7/11 +6.7/17 +14.1/18 +21.8/14 | 6.70 | 17 | 0 | - | 25 | 7 | 4.60 |
| Rogue-Outlaw | Adrenaline Rush | +1.9/12 +16.2/13 | 1.90 | 12 | 0 | - | 20 | 9.00 | 11.3 |
| Warrior-Arms | Bladestorm | +5.5/17 +15.8/16 | 5.50 | 17 | 0 | - | 16 | 10.0 | 11.2 |
| Warrior-Arms | Cleave | +0.1/6 +3.5/14 +8.9/18 +11.2/18 +13.5/18 +18.9/15 +21.8/14 +24.1/13 +26.4/13 +28.8/14 | 0.10 | 6 | 0 | - | 49 | 9 | 1.70 |
| Warrior-Arms | Avatar | +4.7/17 | 4.70 | 17 | 0 | - | 12 | 11.0 | 9.67 |
| Warrior-Arms | Colossus Smash | +4.7/17 | 4.70 | 17 | 0 | - | 6 | 11.0 | 10.9 |
| Warrior-Arms | Sweeping Strikes | -10.6/0 +21.1/14 | 21.1 | 14 | 0 | - | 6 | 4.00 | 0.70 |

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
| run12 run 3 wd | 9 | 6 | 33.4 |
| run12 run 3 wb | 9 | 5 | 21.2 |


## Healer: per-second timeline, heal targets, proactive casts, the projection against actual damage

- source: reference Rq8vjW6TXLaMwYPA#1 healer Shaman-Restoration: DamageTaken/Friendlies, Healing/Friendlies, Casts/Friendlies 14.3-62 s (gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s)
- source: ours run12 runs 3: the healer's Combat.heal.cast (the projection the heal pick read), Combat.heal.done, Combat.rotation.cast_verified, the members' Combat.damage.taken; 6 parties, chain begin - 2 s to stand + 31 s
- source: projection check: the pick's numbers against the target's damage in the next 2.5 s (`original`, pool ticks out) and the health removed (pool ticks in), % of max health; taken = amount + absorbed, pool ticks out
- headline: tank picks at the stand **17**; predicted loss % **40.6**; actual original % **77.2**; actual removed % **24.8**; projected 0 **1**; proactive share ref **0.20**; proactive share ours **0.48**

### Per-second timeline from the stand (2-s means; ours median over the parties)

| s from stand | ref party taken /s | ref healer effective /s | ours party taken /s | ours healer effective /s |
|---|---|---|---|---|
| -6..-4 | 0.00 | 0.00 | 0.00 | 0.00 |
| -4..-2 | 248.3k | 6307.0 | 125.4k | 4525.5 |
| -2..+0 | 1.02M | 155.9k | 288.6k | 30.8k |
| +0..+2 | 1.57M | 432.9k | 338.1k | 117.2k |
| +2..+4 | 1.27M | 151.2k | 473.5k | 190.6k |
| +4..+6 | 1.41M | 246.7k | 713.4k | 200.8k |
| +6..+8 | 1.03M | 80.7k | 412.0k | 194.5k |
| +8..+10 | 3.06M | 1.08M | 717.8k | 91.9k |
| +10..+12 | 1.82M | 801.2k | 859.3k | 122.7k |
| +12..+14 | 2.39M | 691.3k | 854.0k | 88.2k |
| +14..+16 | 2.70M | 159.1k | 658.2k | 68.1k |
| +16..+18 | 2.39M | 451.7k | 902.7k | 82.0k |
| +18..+20 | 2.48M | 224.9k | 1.45M | 184.1k |
| +20..+22 | 3.26M | 386.7k | 1.15M | 64.7k |
| +22..+24 | 1.66M | 131.0k | 1.20M | 151.0k |
| +24..+26 | 2.02M | 396.0k | 876.3k | 143.3k |
| +26..+28 | 3.79M | 386.8k | 1.33M | 202.3k |
| +28..+30 | 1.39M | 133.1k | 1.10M | 170.4k |

### Heal targets, stand 0-30 s: share of the healer's effective healing by target role

| role | reference | ours |
|---|---|---|
| tank | 0.16 | 0.28 |
| healer | 0.61 | 0.32 |
| dps | 0.23 | 0.40 |

### Casts on a target at 90% health or more (proactive), stand 0-30 s

| side | proactive | casts with a known target health | share |
|---|---|---|---|
| reference | 4 | 20 | 0.20 |
| ours | 42 | 88 | 0.48 |

### Ours: projection at the heal pick against the damage that arrived (medians, % of max health)

Source: Combat.heal.cast against Combat.damage.taken in the next 2.5 s

| target | phase | picks | now % | projected % | predicted loss % | rate loss % | actual original % | actual removed % | projected 0 | swing term |
|---|---|---|---|---|---|---|---|---|---|---|
| dps Druid-Feral | stand | 7 | 85.5 | 79.5 | 16.4 | 15.4 | 35.6 | 35.6 | 0 | 0 |
| dps Rogue-Outlaw | gather | 2 | 100.0 | 66.7 | 33.3 | 0.00 | 26.8 | 26.8 | 0 | 0 |
| dps Rogue-Outlaw | stand | 7 | 81.8 | 72.5 | 28.5 | 26.9 | 0.00 | 0.00 | 1 | 0 |
| dps Warrior-Arms | stand | 10 | 100.0 | 67.8 | 34.3 | 7.15 | 0.00 | 0.00 | 1 | 2 |
| healer Shaman-Restoration | gather | 1 | 100 | 76.9 | 23.1 | 0 | 18.7 | 11.4 | 0 | 0 |
| healer Shaman-Restoration | stand | 19 | 92.3 | 80.9 | 28.2 | 24.6 | 36.8 | 35.9 | 0 | 0 |
| tank Monk-Brewmaster | gather | 9 | 100 | 80.6 | 19.4 | 0 | 29.8 | 8.88 | 0 | 2 |
| tank Monk-Brewmaster | stand | 17 | 92.0 | 81.8 | 40.6 | 34.4 | 77.2 | 24.8 | 1 | 17 |


## The tank's gather: casts per category, walk speed, first damage to the stand

- source: reference Rq8vjW6TXLaMwYPA#1 Monk-Brewmaster: Casts/Friendlies 16.3-31 s; positions from every cached page with resources; gather 1: begin 16.3 s, stand 31 s (detected); window 28-60 s
- source: ours run12 runs 3: the tank's rotation, cooldown, walk (move_ability ok), kick, item and chain (draw, tag_cast, ring) casts, the same spell within 0.35 s once; event x/y; chain begin to stand (no stand: to the wipe, the tank's death or begin + 60 s); 6 parties
- source: categories: the tool's spec table (present), DB2 spell effects for the rest; speed = distance per second between position samples, seconds under 40 yd/s
- headline: walk speed ref yd/s **11.8**; walk speed ours yd/s **10.8**; mitigation/control ref /s **0.14**; mitigation/control ours /s **0.03**

### Casts per second of the gather by category (reference 14.7 s; ours 62 party-s over 6 parties)

| category | reference /s | ours /s | ratio |
|---|---|---|---|
| tag/damage | 0.48 | 0.32 | 0.68 |
| mobility | 0.27 | 0.28 | 1.01 |
| mitigation/control | 0.14 | 0.03 | 0.24 |
| other | 0.07 | 0.00 | 0.00 |

### Walk

| term | reference | ours (median) | ratio |
|---|---|---|---|
| tank speed median yd/s | 11.8 | 10.8 | 0.91 |
| gather length s (begin to stand) | 14.7 | 10.3 | 0.70 |
| first damage to stand s | - | 3.03 | - |
| tank health % at the stand | - | 89.0 | - |

### Casts per second by spell

| spell | category | reference /s | ours /s | ours per party |
|---|---|---|---|---|
| Roll | mobility | 0.20 | 0.28 | 2.83 |
| Keg Smash | tag/damage | 0.14 | 0.15 | 1.50 |
| Provoke | tag/damage | 0.14 | 0.10 | 1.00 |
| Blackout Kick | tag/damage | 0.07 | 0.02 | 0.17 |
| Voracious Heart of Ula'tek | other | 0.07 | 0.00 | 0.00 |
| Invoke Niuzao, the Black Ox | mitigation/control | 0.07 | 0.00 | 0.00 |
| Tiger's Lust | mobility | 0.07 | 0.00 | 0.00 |
| Spinning Crane Kick | tag/damage | 0.07 | 0.00 | 0.00 |
| Breath of Fire | tag/damage | 0.07 | 0.00 | 0.00 |
| Purifying Brew | mitigation/control | 0.07 | 0.00 | 0.00 |
| Chi Burst | tag/damage | 0.00 | 0.06 | 0.67 |
| Ring of Peace | mitigation/control | 0.00 | 0.03 | 0.33 |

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
- source: ours run12 runs 3: the tank's rows with x/y, Combat.spacing.posture geometry rows (x, y, facing, one target); 6 parties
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

Note: ours: no positions in telemetry (needs a facing for the tank at each sample, and x, y and health for every creature around it: Combat.spacing.posture geometry carries the bot's facing and one target's position only; no row carries the pack). In the window: 19676 tank rows with x/y, 0 with a facing, 0 creature positions over 6 parties

## Enemy casts begun, interrupted, stopped and completed per caster

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Enemies (begincast, cast) and Interrupts/Friendlies, fight 0-270.003 s
- source: ours run12 runs 3: Combat.timeline.enemy_cast_begin / enemy_cast of the party's instance, the members' Combat.rotation.interrupt_outcome; 6 parties, run
- source: completed = a cast with a begincast of the same unit within 15 s before; stopped = begun - interrupted - completed
- headline: interrupted share ref **0.58**; interrupted share ours **0.41**

### Per caster: reference counts, ours per party

| caster (entry) | ref begun | ref interrupted | ref completed | ref stopped | ref int share | ours begun | ours interrupted | ours completed | ours stopped | ours int share | ours kicks on no cast |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Earthwhisper Tender (241814) | 41 | 34 | 1 | 6 | 0.83 | 65.5 | 53.2 | 5.00 | 7.33 | 0.81 | 0.17 |
| Starvation Effigy (245567) | 8 | 0 | 3 | 5 | 0.00 | 33.0 | 0.00 | 21.7 | 11.3 | 0.00 | 0.00 |
| Spirit of Hunger (245855) | 9 | 0 | 9 | 0 | 0.00 | 23.8 | 0.00 | 23.2 | 0.67 | 0.00 | 1.00 |
| The Hoardmonger (241812) | 0 | 0 | 0 | 0 | - | 8.67 | 0.00 | 8.67 | 0.00 | 0.00 | 1.00 |
| Avatar of Determination (241869) | 0 | 0 | 0 | 0 | - | 6.33 | 0.00 | 6.17 | 0.17 | 0.00 | 0.00 |
| Frigid Mauler (241872) | 0 | 0 | 0 | 0 | - | 5.33 | 5.17 | 0.00 | 0.17 | 0.97 | 0.00 |
| Keen-Eyed Striker (245752) | 1 | 0 | 1 | 0 | 0.00 | 1.00 | 0.00 | 1.00 | 0.00 | 0.00 | 0.00 |


## Every ability's casts per minute per spec, reference against ours

- source: reference Rq8vjW6TXLaMwYPA#1: Casts/Friendlies (type cast, the same ability within 250 ms once), fight 0-270.003 s
- source: ours run12 runs 3: rotation, heal, cooldown, kick, item, lust, chain and walk casts (the same spell within 0.35 s once); 6 parties, run
- source: cpm = casts per minute of the window; never cast = the reference casts it and ours never does; abilities of the same name merge
- headline: abilities the reference casts and ours never does **16**

### Monk-Brewmaster: casts per minute (reference 4.5 min; ours 116.7 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 121253 | Keg Smash | 10.4 | 9.53 | 0.91 |  |
| 205523 | Blackout Kick | 9.56 | 10.3 | 1.08 |  |
| 119582 | Purifying Brew | 9.11 | 9.63 | 1.06 |  |
| 115181 | Breath of Fire | 9.33 | 9.18 | 0.98 |  |
| 100780 | Tiger Palm | 8.89 | 9.11 | 1.02 |  |
| 1241059 | Celestial Infusion | 2.67 | 2.70 | 1.01 |  |
| 109132 | Roll | 3.11 | 0.82 | 0.26 |  |
| 116705 | Spear Hand Strike | 2.22 | 0.93 | 0.42 |  |
| 115546 | Provoke | 2.44 | 0.69 | 0.28 |  |
| 123986 | Chi Burst | 1.33 | 1.18 | 0.89 |  |
| 115399 | Black Ox Brew | 0.89 | 1.06 | 1.20 |  |
| 377081 | Harpoon | 1.33 | 0.00 | 0.00 | never cast |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.66 | 1.48 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.44 | 0.51 | 1.16 |  |
| 119381 | Leg Sweep | 0.22 | 0.67 | 3.01 |  |
| 322109 | Touch of Death | 0.44 | 0.42 | 0.94 |  |
| 116841 | Tiger's Lust | 0.67 | 0.07 | 0.10 |  |
| 115078 | Paralysis | 0.44 | 0.27 | 0.62 |  |
| 115203 | Fortifying Brew | 0.44 | 0.10 | 0.23 |  |
| 116844 | Ring of Peace | 0.44 | 0.10 | 0.23 |  |
| 322101 | Expel Harm | 0.44 | 0.03 | 0.08 |  |
| 1236616 | Light's Potential | 0.22 | 0.16 | 0.73 |  |
| 322729 | Spinning Crane Kick | 0.22 | 0.14 | 0.62 |  |
| 218164 | Detox | 0.00 | 0.28 | - | ours-only |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.06 | 0.27 |  |
| 1231411 | Recuperate | 0.00 | 0.04 | - | ours-only |

### Shaman-Restoration: casts per minute (reference 4.5 min; ours 116.7 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 61295 | Riptide | 5.56 | 7.02 | 1.26 |  |
| 1064 | Chain Heal | 6.67 | 5.10 | 0.76 |  |
| 77472 | Healing Wave | 7.33 | 3.86 | 0.53 |  |
| 188443 | Chain Lightning | 1.33 | 4.46 | 3.35 |  |
| 5394 | Healing Stream Totem | 2.44 | 2.95 | 1.21 |  |
| 444995 | Surging Totem | 1.78 | 1.58 | 0.89 |  |
| 73685 | Unleash Life | 1.56 | 1.64 | 1.05 |  |
| 8004 | Healing Surge | 0.00 | 2.36 | - | ours-only |
| 108287 | Totemic Projection | 1.56 | 0.63 | 0.40 |  |
| 77130 | Purify Spirit | 0.89 | 1.13 | 1.27 |  |
| 1267068 | Stormstream Totem | 0.67 | 1.15 | 1.72 |  |
| 378081 | Nature's Swiftness | 0.67 | 1.06 | 1.59 |  |
| 51505 | Lava Burst | 0.44 | 1.17 | 2.64 |  |
| 470411 | Flame Shock | 0.44 | 0.93 | 2.10 |  |
| 58875 | Spirit Walk | 0.67 | 0.51 | 0.77 |  |
| 1239490 | Placing Offering | 1.11 | 0.00 | 0.00 | never cast |
| 2645 | Ghost Wolf | 0.67 | 0.33 | 0.49 |  |
| 188196 | Lightning Bolt | 0.44 | 0.53 | 1.20 |  |
| 1291894 | Soulcoiler Ritual Vessel | 0.44 | 0.44 | 0.98 |  |
| 108280 | Healing Tide Totem | 0.44 | 0.44 | 0.98 |  |
| 33697 | Blood Fury | 0.44 | 0.40 | 0.91 |  |
| 57994 | Wind Shear | 0.44 | 0.29 | 0.66 |  |
| 79206 | Spiritwalker's Grace | 0.44 | 0.24 | 0.54 |  |
| 108271 | Astral Shift | 0.22 | 0.41 | 1.85 |  |
| 188389 | Flame Shock | 0.44 | 0.00 | 0.00 | never cast |
| 377081 | Harpoon | 0.44 | 0.00 | 0.00 | never cast |
| 98008 | Spirit Link Totem | 0.22 | 0.21 | 0.96 |  |
| 2825 | Bloodlust | 0.22 | 0.14 | 0.62 |  |
| 1295132 | Liquid Luster | 0.22 | 0.13 | 0.58 |  |
| 1291791 | Drink | 0.00 | 0.28 | - | ours-only |
| 192077 | Wind Rush Totem | 0.22 | 0.00 | 0.00 | never cast |
| 1239001 | Gather Berries | 0.22 | 0.00 | 0.00 | never cast |
| 1295247 | Concentrated Silvermoon Health Potio | 0.00 | 0.12 | - | ours-only |
| 462854 | Skyfury | 0.00 | 0.08 | - | ours-only |
| 1231411 | Recuperate | 0.00 | 0.08 | - | ours-only |
| 383013 | Poison Cleansing Totem | 0.00 | 0.06 | - | ours-only |
| 192058 | Capacitor Totem | 0.00 | 0.01 | - | ours-only |

### Druid-Feral: casts per minute (reference 4.5 min; ours 116.7 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 106785 | Swipe | 14.0 | 5.16 | 0.37 |  |
| 1822 | Rake | 6.89 | 7.56 | 1.10 |  |
| 22568 | Ferocious Bite | 8.00 | 5.71 | 0.71 |  |
| 441591 | Ravage | 4.89 | 3.84 | 0.79 |  |
| 285381 | Primal Wrath | 5.11 | 3.09 | 0.61 |  |
| 5221 | Shred | 0.00 | 5.32 | - | ours-only |
| 5217 | Tiger's Fury | 1.33 | 1.52 | 1.14 |  |
| 106839 | Skull Bash | 2.00 | 0.86 | 0.43 |  |
| 93985 | Skull Bash | 2.00 | 0.00 | 0.00 | never cast |
| 1243807 | Frantic Frenzy | 0.89 | 1.00 | 1.13 |  |
| 2782 | Remove Corruption | 0.22 | 1.20 | 5.40 |  |
| 252216 | Tiger Dash | 0.67 | 0.65 | 0.98 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.44 | 0.60 | 1.35 |  |
| 102547 | Prowl | 0.44 | 0.59 | 1.33 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.44 | 0.59 | 1.33 |  |
| 1079 | Rip | 0.00 | 1.03 | - | ours-only |
| 22812 | Barkskin | 0.44 | 0.48 | 1.08 |  |
| 5487 | Bear Form | 0.22 | 0.52 | 2.35 |  |
| 77764 | Stampeding Roar | 0.44 | 0.26 | 0.58 |  |
| 22842 | Frenzied Regeneration | 0.22 | 0.44 | 1.97 |  |
| 5215 | Prowl | 0.44 | 0.00 | 0.00 | never cast |
| 61336 | Survival Instincts | 0.22 | 0.21 | 0.96 |  |
| 768 | Cat Form | 0.00 | 0.39 | - | ours-only |
| 1236994 | Potion of Recklessness | 0.22 | 0.14 | 0.62 |  |
| 1261867 | Heart of the Wild | 0.00 | 0.33 | - | ours-only |
| 2908 | Soothe | 0.22 | 0.10 | 0.46 |  |
| 99 | Incapacitating Roar | 0.22 | 0.03 | 0.12 |  |
| 1239490 | Placing Offering | 0.22 | 0.00 | 0.00 | never cast |
| 58984 | Shadowmeld | 0.22 | 0.00 | 0.00 | never cast |
| 1271538 | Burn Incense | 0.22 | 0.00 | 0.00 | never cast |
| 1126 | Mark of the Wild | 0.00 | 0.09 | - | ours-only |
| 1295247 | Concentrated Silvermoon Health Potio | 0.00 | 0.09 | - | ours-only |
| 1291791 | Drink | 0.00 | 0.08 | - | ours-only |
| 1231411 | Recuperate | 0.00 | 0.03 | - | ours-only |

### Rogue-Outlaw: casts per minute (reference 4.5 min; ours 116.7 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 315341 | Between the Eyes | 9.56 | 9.26 | 0.97 |  |
| 193315 | Sinister Strike | 9.78 | 7.76 | 0.79 |  |
| 2098 | Dispatch | 8.00 | 8.38 | 1.05 |  |
| 185763 | Pistol Shot | 8.67 | 5.99 | 0.69 |  |
| 13877 | Blade Flurry | 6.44 | 3.91 | 0.61 |  |
| 271877 | Blade Rush | 4.22 | 3.48 | 0.82 |  |
| 426586 | Blade Flurry | 6.44 | 0.00 | 0.00 | never cast |
| 441776 | Coup de Grace | 2.00 | 2.06 | 1.03 |  |
| 2983 | Sprint | 3.33 | 0.70 | 0.21 |  |
| 51690 | Killing Spree | 1.33 | 1.58 | 1.18 |  |
| 13750 | Adrenaline Rush | 1.33 | 1.57 | 1.18 |  |
| 1214909 | Roll the Bones | 0.89 | 1.84 | 2.07 |  |
| 1766 | Kick | 2.22 | 0.51 | 0.23 |  |
| 1966 | Feint | 0.67 | 1.45 | 2.17 |  |
| 1224098 | Tricks of the Trade | 0.67 | 0.93 | 1.39 |  |
| 195457 | Grappling Hook | 1.33 | 0.00 | 0.00 | never cast |
| 381989 | Keep It Rolling | 0.67 | 0.53 | 0.80 |  |
| 5938 | Shiv | 0.44 | 0.25 | 0.56 |  |
| 1784 | Stealth | 0.67 | 0.00 | 0.00 | never cast |
| 1277933 | Preparation | 0.22 | 0.26 | 1.16 |  |
| 185311 | Crimson Vial | 0.00 | 0.45 | - | ours-only |
| 31224 | Cloak of Shadows | 0.22 | 0.22 | 1.00 |  |
| 6770 | Sap | 0.44 | 0.00 | 0.00 | never cast |
| 1295132 | Liquid Luster | 0.22 | 0.14 | 0.62 |  |
| 408 | Kidney Shot | 0.22 | 0.02 | 0.08 |  |
| 315496 | Slice and Dice | 0.22 | 0.02 | 0.08 |  |
| 5277 | Evasion | 0.00 | 0.19 | - | ours-only |
| 1295247 | Concentrated Silvermoon Health Potio | 0.00 | 0.09 | - | ours-only |
| 2094 | Blind | 0.00 | 0.05 | - | ours-only |
| 1231411 | Recuperate | 0.00 | 0.03 | - | ours-only |

### Warrior-Arms: casts per minute (reference 4.5 min; ours 116.7 party-min)

| spell | ability | ref cpm | ours cpm | ratio | flag |
|---|---|---|---|---|---|
| 281000 | Execute | 12.2 | 9.39 | 0.77 |  |
| 845 | Cleave | 12.0 | 8.05 | 0.67 |  |
| 12294 | Mortal Strike | 9.78 | 4.39 | 0.45 |  |
| 7384 | Overpower | 8.00 | 6.12 | 0.76 |  |
| 446035 | Bladestorm | 1.56 | 1.80 | 1.16 |  |
| 6552 | Pummel | 2.44 | 0.69 | 0.28 |  |
| 260708 | Sweeping Strikes | 1.78 | 1.23 | 0.69 |  |
| 167105 | Colossus Smash | 1.33 | 1.58 | 1.19 |  |
| 23920 | Spell Reflection | 1.56 | 1.17 | 0.75 |  |
| 1269383 | Heroic Strike | 0.44 | 1.78 | 4.01 |  |
| 386208 | Defensive Stance | 0.67 | 1.09 | 1.63 |  |
| 386164 | Battle Stance | 0.67 | 1.06 | 1.59 |  |
| 107574 | Avatar | 0.67 | 0.92 | 1.38 |  |
| 126664 | Charge | 0.22 | 1.19 | 5.36 |  |
| 1464 | Slam | 0.44 | 0.87 | 1.97 |  |
| 52174 | Heroic Leap | 0.44 | 0.67 | 1.50 |  |
| 118038 | Die by the Sword | 0.44 | 0.38 | 0.85 |  |
| 202168 | Impending Victory | 0.22 | 0.35 | 1.58 |  |
| 97462 | Rallying Cry | 0.22 | 0.22 | 1.00 |  |
| 1295132 | Liquid Luster | 0.22 | 0.14 | 0.62 |  |
| 1295247 | Concentrated Silvermoon Health Potio | 0.22 | 0.09 | 0.42 |  |
| 107570 | Storm Bolt | 0.22 | 0.08 | 0.35 |  |
| 100 | Charge | 0.22 | 0.00 | 0.00 | never cast |
| 6673 | Battle Shout | 0.00 | 0.10 | - | ours-only |
| 1231411 | Recuperate | 0.00 | 0.08 | - | ours-only |
| 46968 | Shockwave | 0.00 | 0.03 | - | ours-only |


