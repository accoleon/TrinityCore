# mplus-compare: Rq8vjW6TXLaMwYPA#1 against final

Command: `mplus-compare audit --ref 26582959 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dd/scratch/final.sqlite:5 --level 24 --window run --pulls 12 --out /home/accoleon/wowmidnight/stacks/active/i1903dd/tree/docs/evidence/i1903dd/audit-ab`

## Largest gaps

Ranked by the shortfall |1 - ours/reference| times the reference value's share of its table (a term where ours is ahead is not listed).

| # | section | what | reference | ours | ratio | weight | source |
|---|---|---|---|---|---|---|---|
| 1 | audit | Rogue-Outlaw Blade Flurry /cs | 445.4k | 114.5k | 0.26 | 0.56 | audit ability table |
| 2 | audit | Shaman-Restoration Acid Rain /cs | 61.7k | 38.3k | 0.62 | 0.81 | audit ability table |
| 3 | audit | Druid-Feral damage per in-combat second | 1.23M | 345.3k | 0.28 | 0.36 | audit: fight 0-270.003 s |
| 4 | audit | Druid-Feral Rip /cs | 292.9k | 59.6k | 0.20 | 0.24 | audit ability table |
| 5 | audit | Warrior-Arms Reap the Storm /cs | 184.5k | 54.3k | 0.29 | 0.20 | audit ability table |
| 6 | audit | Warrior-Arms damage per in-combat second | 929.7k | 462.4k | 0.50 | 0.27 | audit: fight 0-270.003 s |
| 7 | audit | Rogue-Outlaw damage per in-combat second | 794.2k | 343.8k | 0.43 | 0.23 | audit: fight 0-270.003 s |
| 8 | audit | Druid-Feral Rampant Ferocity /cs | 184.8k | 28.0k | 0.15 | 0.15 | audit ability table |
| 9 | audit | Monk-Brewmaster Harmonic Surge /cs | 63.1k | 18.3k | 0.29 | 0.15 | audit ability table |
| 10 | audit | Warrior-Arms Cleave /cs | 121.0k | 39.7k | 0.33 | 0.13 | audit ability table |
| 11 | audit | Warrior-Arms Bladestorm /cs | 131.8k | 54.2k | 0.41 | 0.14 | audit ability table |
| 12 | audit | Druid-Feral Frantic Frenzy /cs | 118.6k | 18.0k | 0.15 | 0.10 | audit ability table |
| 13 | audit | Druid-Feral Dreadful Wound /cs | 117.6k | 20.7k | 0.18 | 0.10 | audit ability table |
| 14 | audit | Warrior-Arms Dreadnaught /cs | 91.9k | 21.8k | 0.24 | 0.10 | audit ability table |
| 15 | audit | Rogue-Outlaw Blade Rush /cs | 69.7k | 13.2k | 0.19 | 0.09 | audit ability table |
| 16 | audit | Monk-Brewmaster Aflame /cs | 29.1k | 4404.3 | 0.15 | 0.07 | audit ability table |
| 17 | audit | Druid-Feral Unseen Swipe /cs | 78.8k | 12.9k | 0.16 | 0.06 | audit ability table |
| 18 | audit | Monk-Brewmaster damage per in-combat second | 407.8k | 227.9k | 0.56 | 0.12 | audit: fight 0-270.003 s |
| 19 | audit | Rogue-Outlaw Blade Flurry /cs | 50.5k | 10.4k | 0.21 | 0.06 | audit ability table |
| 20 | audit | Monk-Brewmaster Overwhelming Force /cs | 53.3k | 33.0k | 0.62 | 0.13 | audit ability table |
| 21 | audit | Druid-Feral Swipe /cs | 81.7k | 21.2k | 0.26 | 0.07 | audit ability table |
| 22 | audit | Monk-Brewmaster Special Delivery /cs | 29.6k | 9795.0 | 0.33 | 0.07 | audit ability table |
| 23 | audit | Monk-Brewmaster Keg Smash /cs | 33.2k | 14.3k | 0.43 | 0.08 | audit ability table |
| 24 | audit | Druid-Feral Tear /cs | 69.2k | 16.0k | 0.23 | 0.06 | audit ability table |
| 25 | audit | Shaman-Restoration Void Eruption /cs | 4744.8 | 1565.2 | 0.33 | 0.06 | audit ability table |

## Damage per in-combat second per spec and ability

- source: reference Rq8vjW6TXLaMwYPA#1 DamageDone/Friendlies and Casts/Friendlies events, fight 0-270.003 s
- source: ours final runs 5: Combat.damage.done (target_entry > 0), Combat.rotation.cast_verified / cast_unverified (not-cast reasons out), Combat.heal.cast of unverified spells; 18 parties, window run
- source: in-combat seconds: a player's damage and cast times merged where <= 5 s apart, +1 s per interval (both sides)
- headline: party ratio **0.43**; Monk-Brewmaster ratio **0.56**; Shaman-Restoration ratio **1.07**; Druid-Feral ratio **0.28**; Rogue-Outlaw ratio **0.43**; Warrior-Arms ratio **0.50**

### Per spec, reference against ours pooled over the parties

Source: tgt/s = distinct hostile targets damaged per 1-s bin with damage; 7+ tgt = only the 1-s bins with 7 or more targets

| spec | ref dmg | ref cs | ref /cs | ours dmg/party | ours cs/party | ours /cs | ratio /cs | tgt/s ref | tgt/s ours | ref /s 7+ tgt | ours /s 7+ tgt | ratio 7+ tgt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Monk-Brewmaster | 101192257 | 248.2 | 407.8k | 119.65M | 525.1 | 227.9k | 0.56 | 9.71 | 2.74 | 510.7k | 420.8k | 0.82 |
| Shaman-Restoration | 17518156 | 229.5 | 76.3k | 44.76M | 548.1 | 81.7k | 1.07 | 5.60 | 2.36 | 234.2k | 233.1k | 1.00 |
| Druid-Feral | 254885533 | 207.6 | 1.23M | 175.79M | 509.1 | 345.3k | 0.28 | 10.0 | 2.64 | 1.51M | 842.9k | 0.56 |
| Rogue-Outlaw | 188189442 | 236.9 | 794.2k | 174.83M | 508.5 | 343.8k | 0.43 | 9.06 | 2.59 | 1.04M | 588.4k | 0.57 |
| Warrior-Arms | 204436905 | 219.9 | 929.7k | 231.59M | 500.8 | 462.4k | 0.50 | 9.78 | 2.62 | 1.15M | 1.03M | 0.90 |
| party (sum of /cs) | - | - | 3.44M | - | - | 1.46M | 0.43 | - | - | - | - | - |

### Per party: damage per in-combat second, sum of the matched specs

| party | window s | ends | sum /cs | of ref | Brewma | Restor | Feral | Outlaw | Arms |
|---|---|---|---|---|---|---|---|---|---|
| final run 5 yd | 95.5 | key start to first wipe | 2.22M | 0.65 | 367.2k | 99.4k | 750.8k | 552.9k | 451.3k |
| final run 5 xe | 95.6 | key start to first wipe | 1.76M | 0.51 | 210.5k | 100.7k | 518.4k | 449.6k | 481.0k |
| final run 5 xf | 870.1 | key start to route pull 13 begins | 1.54M | 0.45 | 234.1k | 74.7k | 385.2k | 367.6k | 482.7k |
| final run 5 xb | 849.4 | key start to route pull 13 begins | 1.50M | 0.44 | 230.9k | 84.1k | 336.7k | 359.1k | 485.5k |
| final run 5 yb | 820.5 | key start to route pull 13 begins | 1.50M | 0.44 | 239.2k | 83.7k | 348.4k | 354.5k | 469.8k |
| final run 5 xh | 838.7 | key start to route pull 13 begins | 1.49M | 0.43 | 228.0k | 78.6k | 397.6k | 347.3k | 442.9k |
| final run 5 yh | 612.7 | key start to first wipe | 1.47M | 0.43 | 230.5k | 76.2k | 342.7k | 340.1k | 480.6k |
| final run 5 ye | 467.1 | key start to first wipe | 1.47M | 0.43 | 232.6k | 79.2k | 346.5k | 334.1k | 477.2k |
| final run 5 xg | 423.8 | key start to first wipe | 1.47M | 0.43 | 240.9k | 80.2k | 344.9k | 326.0k | 475.4k |
| final run 5 ya | 888.4 | key start to route pull 13 begins | 1.46M | 0.43 | 237.6k | 81.0k | 342.7k | 349.3k | 454.2k |
| final run 5 yf | 914.1 | key start to route pull 13 begins | 1.45M | 0.42 | 235.2k | 80.7k | 344.2k | 355.8k | 438.5k |
| final run 5 yc | 847.8 | key start to route pull 13 begins | 1.45M | 0.42 | 218.7k | 91.3k | 348.4k | 328.9k | 465.1k |
| final run 5 xc | 594.4 | key start to first wipe | 1.44M | 0.42 | 219.6k | 86.1k | 316.5k | 338.0k | 481.2k |
| final run 5 xa | 812.9 | key start to route pull 13 begins | 1.42M | 0.41 | 223.5k | 82.5k | 330.4k | 321.7k | 463.4k |
| final run 5 yg | 614.8 | key start to route pull 13 begins | 1.42M | 0.41 | 225.0k | 80.4k | 329.1k | 355.0k | 431.6k |
| final run 5 xd | 938.0 | key start to route pull 13 begins | 1.41M | 0.41 | 219.0k | 80.2k | 354.1k | 315.4k | 445.5k |
| final run 5 yi | 841.0 | key start to route pull 13 begins | 1.39M | 0.40 | 207.8k | 79.5k | 300.7k | 343.0k | 456.0k |
| final run 5 xi | 892.8 | key start to route pull 13 begins | 1.38M | 0.40 | 214.6k | 81.4k | 296.7k | 323.4k | 464.7k |

### Monk-Brewmaster: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 452333 | Overwhelming Force | 0.00 | - | 13.1 | 18.8k | 0.00 | 53.3k | 0.00 | - | 14.5 | 24.8k | 33.0k | 0.62 | 20.3k |  |
| 1271011 | Harmonic Surge | 0.00 | - | 15.5 | 38.4k | 47.5 | 63.1k | 0.00 | - | 8.05 | 44.5k | 18.3k | 0.29 | 44.8k | low |
| 100780 | Tiger Palm | 9.67 | 1.00 | 7.19 | 181.9k | 35.0 | 29.3k | 18.8 | 1.00 | 18.3 | 133.7k | 41.8k | 1.43 | -12.5k |  |
| 121253 | Keg Smash | 11.4 | 8.98 | 8.13 | 19.5k | 39.8 | 33.2k | 9.57 | 2.79 | 6.30 | 32.3k | 14.3k | 0.43 | 18.8k | low |
| 205523 | Blackout Kick | 10.4 | 2.84 | 5.52 | 45.8k | 40.2 | 22.5k | 12.9 | 2.14 | 9.55 | 47.2k | 21.8k | 0.97 | 755.5 |  |
| 196733 | Special Delivery | 0.00 | - | 7.27 | 13.1k | 43.9 | 29.6k | 0.00 | - | 4.30 | 12.6k | 9795.0 | 0.33 | 19.8k | low |
| 1265133 | Empty Barrel | 0.00 | - | 4.74 | 57.1k | 48.8 | 19.3k | 0.00 | - | 7.98 | 55.5k | 18.2k | 0.94 | 1141.1 |  |
| 1301418 | Aflame | 0.00 | - | 7.14 | 3276.2 | 43.1 | 29.1k | 0.00 | - | 1.93 | 2850.7 | 4404.3 | 0.15 | 24.7k | low |
| 450763 | Aspect of Harmony | 0.00 | - | 3.43 | 3228.5 | 0.00 | 14.0k | 0.00 | - | 7.84 | 12.1k | 17.9k | 1.28 | -3881.6 |  |
| 1292919 | Coalescence | 0.00 | - | 5.39 | 2983.6 | 0.00 | 22.0k | 0.00 | - | 3.39 | 4717.7 | 7725.0 | 0.35 | 14.3k | low |
| 148135 | Chi Burst | 0.00 | 10.5 | 5.01 | 80.5k | 42.9 | 20.4k | 0.00 | 2.57 | 3.25 | 89.6k | 7396.7 | 0.36 | 13.0k | low |
| 115181 | Breath of Fire | 10.2 | 9.29 | 4.50 | 11.7k | 44.4 | 18.3k | 8.14 | 2.65 | 3.06 | 19.4k | 6976.0 | 0.38 | 11.4k | low |
| 387621 | Dragonfire Brew | 0.00 | - | 3.90 | 5330.1 | 45.0 | 15.9k | 0.00 | - | 1.33 | 4548.6 | 3025.4 | 0.19 | 12.9k | low |
| 322109 | Touch of Death | 0.48 | 1.00 | 1.71 | 865.0k | 0.00 | 6971.4 | 0.58 | 1.00 | 2.42 | 573.0k | 5516.7 | 0.79 | 1454.8 |  |
| 227291 | [pet] Stomp | 0.00 | - | 2.39 | 18.2k | 45.1 | 9761.6 | 0.00 | - | 0.53 | 15.8k | 1205.7 | 0.12 | 8556.0 | low |
| 0 | Melee | 0.00 | - | 1.11 | 14.8k | 42.1 | 4544.8 | 0.00 | - | 2.11 | 13.6k | 4806.3 | 1.06 | -261.5 |  |
| 123725 | Breath of Fire | 0.00 | 22.0 | 1.52 | 1660.0 | 44.2 | 6194.3 | 0.00 | 7.62 | 0.59 | 1298.4 | 1343.3 | 0.22 | 4851.0 | low |
| 1301619 | Fiery Shrapnel | 0.00 | - | 1.27 | 3194.1 | 45.4 | 5161.4 | 0.00 | - | 1.04 | 6888.0 | 2368.3 | 0.46 | 2793.1 | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.64 | 7956.6 | 40.7 | 2597.1 | 0.00 | - | 0.80 | 9216.3 | 1829.1 | 0.70 | 767.9 |  |
| 1305374 | Devour Morsel | 0.00 | - | 0.22 | 15.6k | 42.9 | 880.6 | 0.00 | - | 0.78 | 17.3k | 1788.2 | 2.03 | -907.5 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.16 | 6293.5 | 0.00 | 659.4 | 0.00 | - | 0.60 | 8435.2 | 1370.7 | 2.08 | -711.3 |  |
| 0 | [pet] Melee | 0.00 | - | 0.10 | 3450.1 | 43.3 | 417.1 | 0.00 | - | 0.52 | 13.5k | 1174.6 | 2.82 | -757.6 |  |
| 450820 | Purified Spirit | - | - | - | - | - | - | 0.00 | - | 0.59 | 27.9k | 1334.4 | - | -1334.4 | ours-only |
| 1287663 | Rune of Lingering | 0.00 | - | 0.07 | 392.9 | 0.00 | 280.3 | 0.00 | - | 0.14 | 395.5 | 326.0 | 1.16 | -45.7 |  |
| 107270 | Spinning Crane Kick | 0.00 | 19.0 | 0.04 | 2312.0 | 63.2 | 177.0 | 0.00 | 29.8 | 0.06 | 4383.0 | 138.2 | 0.78 | 38.8 |  |
| 116844 | Ring of Peace | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 123986 | Chi Burst | 1.45 | 0.00 | 0.00 | - | - | 0.00 | 1.92 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 1.45 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 119381 | Leg Sweep | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 0.85 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1241059 | Celestial Infusion | 2.90 | 0.00 | 0.00 | - | - | 0.00 | 3.03 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 119582 | Purifying Brew | 9.91 | 0.00 | 0.00 | - | - | 0.00 | 10.3 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322101 | Expel Harm | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.03 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 115399 | Black Ox Brew | 0.97 | 0.00 | 0.00 | - | - | 0.00 | 1.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1236616 | Light's Potential | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115078 | Paralysis | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.04 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.48 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 116841 | Tiger's Lust | 0.73 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115546 | Provoke | 2.66 | 0.00 | 0.00 | - | - | 0.00 | 1.25 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 116705 | Spear Hand Strike | 2.42 | 0.00 | 0.00 | - | - | 0.00 | 1.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 322729 | Spinning Crane Kick | 0.24 | 0.00 | 0.00 | - | - | 0.00 | 0.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 132578 | Invoke Niuzao, the Black Ox | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.45 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 109132 | Roll | 3.38 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 115203 | Fortifying Brew | 0.48 | 0.00 | 0.00 | - | - | 0.00 | 0.65 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Shaman-Restoration: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 378597 | Acid Rain | 0.00 | - | 80.8 | 22.5k | 40.7 | 61.7k | 0.00 | - | 47.0 | 23.0k | 38.3k | 0.62 | 23.4k |  |
| 188443 | Chain Lightning | 1.57 | 3.00 | 9.28 | 90.3k | 66.7 | 7083.4 | 8.65 | 2.66 | 35.6 | 75.8k | 29.1k | 4.10 | -22.0k |  |
| 285452 | Lava Burst | 0.00 | 1.00 | 1.87 | 163.9k | 100.0 | 1428.6 | 0.00 | 0.94 | 7.73 | 123.0k | 6308.9 | 4.42 | -4880.3 |  |
| 1310209 | Void Eruption | 0.00 | - | 6.22 | 5065.0 | 41.4 | 4744.8 | 0.00 | - | 1.92 | 6204.8 | 1565.2 | 0.33 | 3179.5 | low |
| 188196 | Lightning Bolt | 0.52 | 1.00 | 1.20 | 104.8k | 50.0 | 913.7 | 2.23 | 0.98 | 4.81 | 107.6k | 3927.4 | 4.30 | -3013.8 |  |
| 188389 | Flame Shock | 0.52 | 8.50 | 0.55 | 5648.2 | 29.4 | 418.4 | 0.00 | 8.06 | 2.40 | 6976.3 | 1961.4 | 4.69 | -1543.0 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.03 | 5874.0 | 0.00 | 25.6 | 0.00 | - | 0.45 | 7904.2 | 370.1 | 14.5 | -344.5 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.01 | 367.0 | 0.00 | 9.59 | 0.00 | - | 0.12 | 395.5 | 102.1 | 10.6 | -92.5 |  |
| 0 | Melee | - | - | - | - | - | - | 0.00 | - | 0.01 | 464.6 | 11.0 | - | -11.0 | ours-only |
| 470411 | Flame Shock | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 2.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1239001 | Gather Berries | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1064 | Chain Heal | 8.10 | 0.00 | 0.00 | - | - | 0.00 | 1.76 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 462854 | Skyfury | - | - | - | - | - | - | 0.11 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 98008 | Spirit Link Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.32 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108271 | Astral Shift | 0.26 | 0.00 | 0.00 | - | - | 0.00 | 0.49 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 108280 | Healing Tide Totem | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.31 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77472 | Healing Wave | 8.63 | 0.00 | 0.00 | - | - | 0.00 | 3.27 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 8004 | Healing Surge | - | - | - | - | - | - | 2.52 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1267068 | Stormstream Totem | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 1.53 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77130 | Purify Spirit | 1.05 | 0.00 | 0.00 | - | - | 0.00 | 1.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 377081 | Harpoon | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192077 | Wind Rush Totem | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 73685 | Unleash Life | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 2.07 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 378081 | Nature's Swiftness | 0.78 | 0.00 | 0.00 | - | - | 0.00 | 0.98 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1295132 | Liquid Luster | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 51505 | Lava Burst | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 3.29 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 33697 | Blood Fury | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61295 | Riptide | 6.54 | 0.00 | 0.00 | - | - | 0.00 | 8.15 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 57994 | Wind Shear | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.27 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5394 | Healing Stream Totem | 2.88 | 0.00 | 0.00 | - | - | 0.00 | 3.99 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 444995 | Surging Totem | 2.09 | 0.00 | 0.00 | - | - | 0.00 | 2.41 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2645 | Ghost Wolf | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2825 | Bloodlust | 0.26 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1239490 | Placing Offering | 1.31 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 108287 | Totemic Projection | 1.83 | 0.00 | 0.00 | - | - | 0.00 | 1.17 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 52127 | Water Shield | - | - | - | - | - | - | 0.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 79206 | Spiritwalker's Grace | 0.52 | 0.00 | 0.00 | - | - | 0.00 | 0.15 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 58875 | Spirit Walk | 0.78 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1291894 | Soulcoiler Ritual Vessel | 0.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Druid-Feral: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1079 | Rip | 0.00 | - | 23.9 | 34.1k | 39.7 | 292.9k | 1.54 | 66.9 | 17.3 | 34.8k | 59.6k | 0.20 | 233.3k | low |
| 391710 | Rampant Ferocity | 0.00 | - | 15.1 | 60.4k | 45.5 | 184.8k | 0.00 | - | 8.12 | 99.7k | 28.0k | 0.15 | 156.7k | low |
| 441812 | Dreadful Wound | 0.00 | - | 9.58 | 30.0k | 45.5 | 117.6k | 0.00 | - | 6.00 | 31.5k | 20.7k | 0.18 | 96.9k | low |
| 1244079 | Frantic Frenzy | 0.00 | 153.8 | 9.66 | 40.1k | 37.7 | 118.6k | 0.00 | 24.4 | 5.23 | 30.4k | 18.0k | 0.15 | 100.6k | low |
| 441591 | Ravage | 6.36 | 11.0 | 6.28 | 65.8k | 37.9 | 77.0k | 5.10 | 2.53 | 8.66 | 139.0k | 29.9k | 0.39 | 47.1k | low |
| 106785 | Swipe | 18.2 | 9.38 | 6.66 | 28.7k | 76.1 | 81.7k | 12.9 | 2.96 | 6.14 | 33.4k | 21.2k | 0.26 | 60.5k | low |
| 155722 | Rake | 0.00 | 13.1 | 5.20 | 32.6k | 47.4 | 63.9k | 0.00 | 8.78 | 11.2 | 32.2k | 38.5k | 0.60 | 25.4k |  |
| 1263908 | Unseen Swipe | 0.00 | - | 6.42 | 23.7k | 43.0 | 78.8k | 0.00 | - | 3.73 | 41.2k | 12.9k | 0.16 | 65.9k | low |
| 391356 | Tear | 0.00 | - | 5.64 | 16.6k | 38.8 | 69.2k | 0.00 | - | 4.62 | 15.3k | 16.0k | 0.23 | 53.3k | low |
| 285381 | Primal Wrath | 6.65 | 10.3 | 4.26 | 45.6k | 43.7 | 52.3k | 8.05 | 3.41 | 6.46 | 48.8k | 22.3k | 0.43 | 30.0k | low |
| 22568 | Ferocious Bite | 10.4 | 1.00 | 3.23 | 228.5k | 38.9 | 39.6k | 5.08 | 1.00 | 4.77 | 194.5k | 16.5k | 0.42 | 23.1k | low |
| 0 | Melee | 0.00 | - | 1.35 | 12.5k | 44.6 | 16.6k | 0.00 | - | 5.86 | 14.2k | 20.2k | 1.22 | -3666.9 |  |
| 1822 | Rake | 8.96 | 2.00 | 0.85 | 34.8k | 51.6 | 10.4k | 8.16 | 1.00 | 1.25 | 31.6k | 4302.0 | 0.41 | 6088.4 | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.96 | 9825.5 | 44.8 | 11.7k | 0.00 | - | 0.81 | 12.3k | 2809.9 | 0.24 | 8926.0 | low |
| 1271863 | Unseen Slash | 0.00 | - | 0.07 | 27.1k | 28.6 | 912.5 | 0.00 | - | 3.89 | 54.6k | 13.4k | 14.7 | -12.5k |  |
| 1310209 | Void Eruption | 0.00 | - | 0.56 | 7064.1 | 37.8 | 6838.5 | 0.00 | - | 0.85 | 9285.4 | 2940.7 | 0.43 | 3897.8 | low |
| 5221 | Shred | - | - | - | - | - | - | 6.70 | 1.00 | 2.32 | 71.7k | 8002.2 | - | -8002.2 | ours-only |
| 1271636 | Twin Claw | 0.00 | - | 0.14 | 40.4k | 44.4 | 1751.3 | 0.00 | - | 0.93 | 50.6k | 3214.0 | 1.84 | -1462.7 |  |
| 1305374 | Devour Morsel | 0.00 | - | 0.12 | 20.4k | 53.3 | 1473.0 | 0.00 | - | 0.85 | 23.5k | 2925.4 | 1.99 | -1452.4 |  |
| 1263890 | Unseen Slash | 0.00 | - | 0.02 | 13.9k | 66.7 | 201.2 | 0.00 | - | 0.59 | 15.0k | 2043.3 | 10.2 | -1842.1 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.07 | 6104.0 | 0.00 | 882.0 | 0.00 | - | 0.38 | 7351.8 | 1327.8 | 1.51 | -445.9 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.03 | 381.0 | 0.00 | 372.5 | 0.00 | - | 0.11 | 396.0 | 364.9 | 0.98 | 7.59 |  |
| 1271538 | Burn Incense | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 58984 | Shadowmeld | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 252216 | Tiger Dash | 0.87 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61336 | Survival Instincts | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.23 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5215 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 106839 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | 0.73 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 22812 | Barkskin | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.35 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 102543 | Incarnation: Avatar of Ashamane | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.84 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 93985 | Skull Bash | 2.60 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1126 | Mark of the Wild | - | - | - | - | - | - | 0.11 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1243807 | Frantic Frenzy | 1.16 | 0.00 | 0.00 | - | - | 0.00 | 1.46 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2782 | Remove Corruption | 0.29 | 0.00 | 0.00 | - | - | 0.00 | 0.72 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 768 | Cat Form | - | - | - | - | - | - | 0.64 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 102547 | Prowl | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.84 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5487 | Bear Form | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 99 | Incapacitating Roar | 0.29 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 77764 | Stampeding Roar | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2908 | Soothe | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 22842 | Frenzied Regeneration | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1239490 | Placing Offering | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 5217 | Tiger's Fury | 1.73 | 0.00 | 0.00 | - | - | 0.00 | 2.23 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1236994 | Potion of Recklessness | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Rogue-Outlaw: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 22482 | Blade Flurry | 0.00 | 117.0 | 56.1 | 15.6k | 0.00 | 445.4k | 0.00 | 86.6 | 33.3 | 14.8k | 114.5k | 0.26 | 330.9k | low |
| 271881 | Blade Rush | 0.00 | 10.5 | 8.78 | 83.0k | 48.2 | 69.7k | 0.00 | 2.63 | 3.85 | 86.8k | 13.2k | 0.19 | 56.5k | low |
| 0 | Melee | 0.00 | - | 3.21 | 10.7k | 45.4 | 25.5k | 0.00 | - | 11.0 | 14.1k | 37.8k | 1.48 | -12.3k |  |
| 429951 | Blade Flurry | 0.00 | 3.74 | 6.36 | 55.1k | 48.8 | 50.5k | 0.00 | 2.47 | 3.02 | 47.1k | 10.4k | 0.21 | 40.1k | low |
| 86392 | Main Gauche | 0.00 | - | 3.25 | 35.0k | 44.6 | 25.8k | 0.00 | - | 7.45 | 33.2k | 25.6k | 0.99 | 201.7 |  |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.52 | 143.5k | 54.5 | 20.0k | 0.00 | - | 6.78 | 159.4k | 23.3k | 1.17 | -3327.2 |  |
| 315341 | Between the Eyes | 10.9 | 1.00 | 3.23 | 141.4k | 53.5 | 25.7k | 8.46 | 1.00 | 4.47 | 109.3k | 15.4k | 0.60 | 10.3k | low |
| 2098 | Dispatch | 9.12 | 1.00 | 1.97 | 102.7k | 52.8 | 15.6k | 14.1 | 1.00 | 6.04 | 88.4k | 20.8k | 1.33 | -5146.7 |  |
| 315585 | Instant Poison | 0.00 | - | 3.25 | 2442.4 | 47.3 | 25.8k | 0.00 | - | 2.16 | 1847.0 | 7440.7 | 0.29 | 18.4k | low |
| 57842 | Killing Spree | 0.00 | 7.83 | 1.80 | 71.9k | 44.7 | 14.3k | 0.00 | 8.37 | 2.75 | 47.5k | 9466.9 | 0.66 | 4791.8 |  |
| 57841 | Killing Spree | 0.00 | 8.00 | 1.73 | 67.9k | 35.4 | 13.7k | 0.00 | 8.38 | 2.68 | 46.2k | 9209.6 | 0.67 | 4538.3 |  |
| 185763 | Pistol Shot | 14.2 | 1.00 | 0.95 | 31.8k | 69.6 | 7514.2 | 9.53 | 2.99 | 3.79 | 27.4k | 13.0k | 1.73 | -5510.6 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.61 | 5523.7 | 52.9 | 12.8k | 0.00 | - | 1.15 | 5795.8 | 3962.9 | 0.31 | 8858.9 | low |
| 1265918 | Scoundrel Strike | 0.00 | - | 0.91 | 39.6k | 51.2 | 7192.5 | 0.00 | - | 2.75 | 36.2k | 9463.4 | 1.32 | -2270.9 |  |
| 441144 | Unseen Blade | 0.00 | - | 0.97 | 47.9k | 36.8 | 7688.4 | 0.00 | - | 1.81 | 47.2k | 6208.9 | 0.81 | 1479.5 |  |
| 1310209 | Void Eruption | 0.00 | - | 1.05 | 9544.6 | 52.4 | 8378.7 | 0.00 | - | 1.18 | 11.3k | 4071.1 | 0.49 | 4307.6 | low |
| 193315 | Sinister Strike | 11.1 | 1.00 | 0.49 | 20.8k | 40.9 | 3858.8 | 12.5 | 1.00 | 1.10 | 18.2k | 3768.4 | 0.98 | 90.4 |  |
| 1305395 | Breath of Corruption | 0.00 | - | 0.38 | 34.1k | 47.6 | 3024.1 | 0.00 | - | 0.94 | 39.8k | 3238.0 | 1.07 | -213.8 |  |
| 1306635 | Venomfang | 0.00 | - | 0.32 | 2368.8 | 46.3 | 2569.3 | 0.00 | - | 1.05 | 3660.3 | 3602.5 | 1.40 | -1033.2 |  |
| 462240 | Dispatch (Coup de Grace) | 0.00 | - | 0.38 | 78.7k | 33.3 | 2988.4 | 0.00 | - | 0.64 | 79.0k | 2193.4 | 0.73 | 795.0 |  |
| 197834 | Sinister Strike | 0.00 | 0.43 | 0.19 | 18.7k | 31.6 | 1500.1 | 0.00 | 0.79 | 0.87 | 18.3k | 2984.0 | 1.99 | -1483.9 |  |
| 462239 | Dispatch (Coup de Grace) | 0.00 | - | 0.22 | 46.4k | 44.4 | 1764.1 | 0.00 | - | 0.34 | 40.1k | 1153.7 | 0.65 | 610.4 |  |
| 462140 | Dispatch (Coup de Grace) | 0.00 | - | 0.20 | 42.2k | 33.3 | 1602.3 | 0.00 | - | 0.35 | 41.2k | 1207.4 | 0.75 | 394.9 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5969.0 | 0.00 | 831.3 | 0.00 | - | 0.42 | 8120.4 | 1443.6 | 1.74 | -612.2 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.05 | 373.5 | 0.00 | 357.8 | 0.00 | - | 0.10 | 395.8 | 354.5 | 0.99 | 3.35 |  |
| 5938 | Shiv | 0.51 | 1.00 | 0.01 | 8743.0 | 50.0 | 73.8 | - | - | - | - | - | 0.00 | 73.8 | MISSING |
| 51690 | Killing Spree | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 1.43 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5277 | Evasion | - | - | - | - | - | - | 0.27 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13877 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | 5.35 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1966 | Feint | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 0.64 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2094 | Blind | - | - | - | - | - | - | 0.11 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 13750 | Adrenaline Rush | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 1.43 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1766 | Kick | 2.53 | 0.00 | 0.00 | - | - | 0.00 | 0.80 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1784 | Stealth | 0.76 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 2983 | Sprint | 3.80 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1277933 | Preparation | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.37 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 408 | Kidney Shot | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.09 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 31224 | Cloak of Shadows | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.26 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 315496 | Slice and Dice | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 195457 | Grappling Hook | 1.52 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 381989 | Keep It Rolling | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 0.61 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6770 | Sap | 0.51 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 426586 | Blade Flurry | 7.34 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1214909 | Roll the Bones | 1.01 | 0.00 | 0.00 | - | - | 0.00 | 2.35 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 271877 | Blade Rush | 4.81 | 0.00 | 0.00 | - | - | 0.00 | 3.48 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 441776 | Coup de Grace | 2.28 | 0.00 | 0.00 | - | - | 0.00 | 1.76 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1224098 | Tricks of the Trade | 0.76 | 0.00 | 0.00 | - | - | 0.00 | 1.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Warrior-Arms: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 446005 | Reap the Storm | 0.00 | - | 19.8 | 81.1k | 43.8 | 184.5k | 0.00 | - | 11.7 | 125.9k | 54.3k | 0.29 | 130.3k | low |
| 50622 | Bladestorm | 0.00 | 123.1 | 14.2 | 33.6k | 44.0 | 131.8k | 0.00 | 32.3 | 11.7 | 56.5k | 54.2k | 0.41 | 77.6k | low |
| 845 | Cleave | 14.7 | 10.2 | 13.0 | 48.4k | 45.8 | 121.0k | 10.2 | 3.10 | 8.59 | 75.6k | 39.7k | 0.33 | 81.3k | low |
| 260798 | Execute | 0.00 | 1.87 | 6.98 | 138.6k | 61.2 | 64.9k | 0.00 | 1.31 | 13.1 | 174.3k | 60.6k | 0.93 | 4262.6 |  |
| 315961 | Dreadnaught | 0.00 | - | 9.89 | 34.6k | 57.7 | 91.9k | 0.00 | - | 4.72 | 61.5k | 21.8k | 0.24 | 70.1k | low |
| 7384 | Overpower | 9.82 | 1.86 | 4.56 | 139.2k | 59.7 | 42.4k | 8.79 | 1.64 | 8.30 | 159.4k | 38.4k | 0.90 | 4031.1 |  |
| 12294 | Mortal Strike | 12.0 | 1.14 | 2.92 | 119.3k | 50.0 | 27.1k | 6.18 | 3.85 | 11.2 | 130.7k | 51.8k | 1.91 | -24.6k |  |
| 445579 | Slayer's Strike | 0.00 | - | 3.91 | 101.1k | 45.6 | 36.3k | 0.00 | - | 6.43 | 130.9k | 29.7k | 0.82 | 6592.1 |  |
| 1464 | Slam | 0.55 | 31.5 | 2.63 | 85.2k | 49.2 | 24.4k | 1.31 | 10.2 | 5.16 | 106.6k | 23.9k | 0.98 | 540.9 |  |
| 1269383 | Heroic Strike | 0.55 | 21.5 | 4.17 | 198.0k | 62.8 | 38.7k | 1.84 | 1.44 | 1.57 | 163.8k | 7249.9 | 0.19 | 31.5k | low |
| 1300660 | Concussive Slam | 0.00 | - | 3.77 | 14.6k | 58.6 | 35.0k | 0.00 | - | 2.32 | 25.9k | 10.7k | 0.31 | 24.3k | low |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.58 | 138.7k | 44.7 | 24.0k | 0.00 | - | 3.37 | 141.1k | 15.6k | 0.65 | 8368.1 |  |
| 388539 | Rend | 0.00 | - | 3.35 | 6856.6 | 47.5 | 31.1k | 0.00 | - | 1.71 | 7528.1 | 7897.0 | 0.25 | 23.3k | low |
| 262115 | Deep Wounds | 0.00 | - | 2.44 | 7575.3 | 43.9 | 22.7k | 0.00 | - | 2.59 | 9185.8 | 12.0k | 0.53 | 10.7k | low |
| 0 | Melee | 0.00 | - | 1.71 | 31.0k | 33.6 | 15.9k | 0.00 | - | 4.04 | 38.2k | 18.7k | 1.17 | -2742.7 |  |
| 167105 | Colossus Smash | 1.64 | 11.3 | 0.85 | 25.6k | 48.5 | 7902.8 | 2.87 | 2.82 | 1.22 | 41.7k | 5620.7 | 0.71 | 2282.1 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.03 | 4400.9 | 42.3 | 9546.5 | 0.00 | - | 0.41 | 4875.9 | 1910.5 | 0.20 | 7636.0 | low |
| 1310209 | Void Eruption | 0.00 | - | 0.94 | 7232.1 | 41.7 | 8748.4 | 0.00 | - | 0.52 | 9091.3 | 2410.4 | 0.28 | 6337.9 | low |
| 1310088 | Acidbrood Scourge | 0.00 | - | 0.82 | 10.2k | 43.4 | 7669.5 | 0.00 | - | 0.49 | 12.2k | 2264.1 | 0.30 | 5405.4 | low |
| 1306635 | Venomfang | 0.00 | - | 0.27 | 1900.7 | 40.0 | 2506.6 | 0.00 | - | 0.42 | 2439.2 | 1937.7 | 0.77 | 568.9 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.10 | 5851.8 | 0.00 | 904.8 | 0.00 | - | 0.24 | 7482.4 | 1113.1 | 1.23 | -208.3 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.04 | 365.1 | 0.00 | 368.6 | 0.00 | - | 0.07 | 414.8 | 321.8 | 0.87 | 46.9 |  |
| 202168 | Impending Victory | 0.27 | 1.00 | 0.00 | 3995.0 | 0.00 | 18.2 | 0.69 | 1.63 | 0.03 | 8335.2 | 157.2 | 8.65 | -139.0 |  |
| 52174 | Heroic Leap | 0.55 | 4.00 | 0.01 | 1387.0 | 12.5 | 50.5 | 0.00 | - | 0.03 | 2724.1 | 116.3 | 2.31 | -65.9 |  |
| 126664 | Charge | 0.27 | 1.00 | 0.00 | 1045.0 | 0.00 | 4.75 | 0.00 | 5.00 | 0.01 | 2697.8 | 28.4 | 5.98 | -23.7 |  |
| 107570 | Storm Bolt | 0.27 | 1.00 | 0.00 | 4011.0 | 100.0 | 18.2 | 0.09 | 1.00 | 0.00 | 3405.4 | 5.29 | 0.29 | 13.0 | low |
| 46968 | Shockwave | - | - | - | - | - | - | 0.03 | 3.75 | 0.00 | 2344.0 | 3.90 | - | -3.90 | ours-only |
| 97462 | Rallying Cry | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.15 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 100 | Charge | 0.27 | 0.00 | 0.00 | - | - | 0.00 | 0.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 281000 | Execute | 15.0 | 0.00 | 0.00 | - | - | 0.00 | 15.9 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 107574 | Avatar | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 1.53 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 118038 | Die by the Sword | 0.55 | 0.00 | 0.00 | - | - | 0.00 | 0.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 260708 | Sweeping Strikes | 2.18 | 0.00 | 0.00 | - | - | 0.00 | 1.64 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386208 | Defensive Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 0.15 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 446035 | Bladestorm | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 1.78 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386164 | Battle Stance | 0.82 | 0.00 | 0.00 | - | - | 0.00 | 0.15 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6552 | Pummel | 3.00 | 0.00 | 0.00 | - | - | 0.00 | 0.91 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 23920 | Spell Reflection | 1.91 | 0.00 | 0.00 | - | - | 0.00 | 0.39 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6673 | Battle Shout | - | - | - | - | - | - | 0.11 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295132 | Liquid Luster | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.19 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.27 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |


