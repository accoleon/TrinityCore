# mplus-compare: VqtQ1w4mBkYLD68A#29 against 34b9a6dc28bd2db0

Command: `mplus-compare all --ref 22980036 --level 21 --ours /home/accoleon/wowmidnight-runtime/cache/telemetry-zst/34b9a6dc28bd2db0/bots-events.sqlite`

- log 22980036: second 0 is the start of the key's timer, fight second 8.7 (the fight's 1481.7 s less the clear time's 1518.0 s without 45 s for deaths)

## Largest gaps

Ranked by the shortfall |1 - ours/reference| times the reference value's share of its table (a term where ours is ahead is not listed).

| # | section | what | reference | ours | ratio | weight | source |
|---|---|---|---|---|---|---|---|
| 1 | cooldowns | Shaman-Elemental Ascendance with Freightrunner's Flask | 1.00 | 0.00 | 0.00 | 1.00 | cooldowns |
| 2 | idle | Paladin-Holy idle share of combat | 0.17 | 0.10 | 0.58 | 1.00 | idle |
| 3 | follow | party's yards to the walking tank | 14.3 | 19.7 | 1.38 | 1.00 | follow |
| 4 | cooldowns | Paladin-Holy Avenging Wrath with Hammer of Wrath | 0.62 | 0.47 | 0.76 | 1.00 | cooldowns |
| 5 | cooldowns | DeathKnight-Blood Voracious Heart of Ula'tek with Dancing Rune Weapon | 1.00 | 0.74 | 0.74 | 0.50 | cooldowns |
| 6 | cooldowns | Warrior-Arms Avatar with Bladestorm | 0.65 | 0.48 | 0.75 | 0.41 | cooldowns |
| 7 | census | Warrior-Arms Mortal Strike hits a minute | 16.5 | 12.2 | 0.74 | 0.31 | census |
| 8 | kicks | Earthwhisper Tender interrupted share | 0.91 | 0.66 | 0.72 | 0.27 | kicks table |
| 9 | audit | Rogue-Subtlety damage per in-combat second | 607.1k | 490.3k | 0.81 | 0.32 | audit: seconds 0-1473 |
| 10 | census | Rogue-Subtlety Black Powder cpm | 8.88 | 6.08 | 0.69 | 0.18 | census |
| 11 | gather | Rogue-Subtlety stack damage /s | 2.42M | 2.13M | 0.88 | 0.37 | gather: gather 1: begin 11.3 s, stand 31 s (detected); window 28-60 s |
| 12 | census | Warrior-Arms Execute cpm | 11.1 | 8.79 | 0.79 | 0.21 | census |
| 13 | cooldowns | DeathKnight-Blood Dancing Rune Weapon with Voracious Heart of Ula'tek | 1.00 | 0.91 | 0.91 | 0.50 | cooldowns |
| 14 | audit | DeathKnight-Blood Death Strike /cs | 60.5k | 49.8k | 0.82 | 0.23 | audit ability table |
| 15 | cooldowns | Warrior-Arms Avatar with Colossus Smash | 0.94 | 0.88 | 0.93 | 0.59 | cooldowns |
| 16 | census | DeathKnight-Blood Death Strike cpm | 15.7 | 12.6 | 0.80 | 0.19 | census |
| 17 | audit | Warrior-Arms Bladestorm /cs | 75.9k | 58.6k | 0.77 | 0.16 | audit ability table |
| 18 | cooldowns | Rogue-Subtlety Shadow Blades with Voracious Heart of Ula'tek | 1.00 | 0.81 | 0.81 | 0.19 | cooldowns |
| 19 | audit | Rogue-Subtlety Black Powder /cs | 77.1k | 55.8k | 0.72 | 0.13 | audit ability table |
| 20 | audit | DeathKnight-Blood Perfected Guillotine /cs | 9026.6 | 0.00 | 0.00 | 0.03 | audit ability table |
| 21 | census | Paladin-Holy Flash of Light cpm | 6.56 | 5.29 | 0.81 | 0.16 | census |
| 22 | audit | Rogue-Subtlety Nimble Flurry /cs | 83.2k | 64.2k | 0.77 | 0.14 | audit ability table |
| 23 | audit | Warrior-Arms damage per in-combat second | 462.8k | 403.2k | 0.87 | 0.24 | audit: seconds 0-1473 |
| 24 | census | Rogue-Subtlety Feint cpm | 1.75 | 0.29 | 0.16 | 0.04 | census |
| 25 | audit | DeathKnight-Blood [pet] Blood Plague /cs | 10.2k | 2506.9 | 0.24 | 0.04 | audit ability table |

## Damage per in-combat second per spec and ability

- source: reference VqtQ1w4mBkYLD68A#29 DamageDone/Friendlies and Casts/Friendlies events, seconds 0-1473
- source: ours 34b9a6dc28bd2db0: Combat.damage.done (target_entry > 0), Combat.rotation.cast_verified / cast_unverified (not-cast reasons out), Combat.heal.cast of unverified spells; 14 parties, window run
- source: in-combat seconds: a player's damage and cast times merged where <= 5 s apart, +1 s per interval (both sides)
- headline: party ratio **0.90**; party ratio 7+ tgt **0.97**; DeathKnight-Blood ratio **1.00**; Paladin-Holy ratio **1.04**; Rogue-Subtlety ratio **0.81**; Shaman-Elemental ratio **0.96**; Warrior-Arms ratio **0.87**

### Per spec, reference against ours pooled over the parties

Source: tgt/s = distinct hostile targets damaged per 1-s bin with damage; 7+ tgt = only the 1-s bins with 7 or more targets

| spec | ref dmg | ref cs | ref /cs | ours dmg/party | ours cs/party | ours /cs | ratio /cs | tgt/s ref | tgt/s ours | ref /s 7+ tgt | ours /s 7+ tgt | ratio 7+ tgt |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| DeathKnight-Blood | 340749928 | 1305.7 | 261.0k | 398.95M | 1526.9 | 261.3k | 1.00 | 5.18 | 4.78 | 552.0k | 614.7k | 1.11 |
| Paladin-Holy | 119699955 | 1248.7 | 95.9k | 146.97M | 1472.4 | 99.8k | 1.04 | 5.22 | 4.46 | 207.6k | 243.6k | 1.17 |
| Rogue-Subtlety | 781883285 | 1288.0 | 607.1k | 685.31M | 1397.8 | 490.3k | 0.81 | 4.96 | 4.53 | 1.48M | 1.22M | 0.82 |
| Shaman-Elemental | 598406386 | 1234.4 | 484.8k | 686.52M | 1477.0 | 464.8k | 0.96 | 5.02 | 4.52 | 1.12M | 1.12M | 1.00 |
| Warrior-Arms | 566721795 | 1224.4 | 462.8k | 586.01M | 1453.5 | 403.2k | 0.87 | 5.11 | 4.46 | 903.8k | 939.1k | 1.04 |
| party (sum of /cs) | - | - | 1.91M | - | - | 1.72M | 0.90 | - | - | - | - | - |

### Per party: damage per in-combat second, sum of the matched specs

| party | window s | ends | sum /cs | of ref | Blood | Holy | Subtle | Elemen | Arms |
|---|---|---|---|---|---|---|---|---|---|
| 34b9a6dc28bd2db0 run 3 yb | 1817.0 | key start to last event | 1.79M | 0.94 | 268.1k | 102.7k | 500.6k | 498.8k | 421.6k |
| 34b9a6dc28bd2db0 run 3 yc | 1833.6 | key start to last event | 1.77M | 0.93 | 262.4k | 104.4k | 507.7k | 491.0k | 406.5k |
| 34b9a6dc28bd2db0 run 3 yh | 1828.3 | key start to last event | 1.77M | 0.93 | 260.8k | 97.6k | 519.0k | 475.5k | 417.0k |
| 34b9a6dc28bd2db0 run 3 yj | 1832.1 | key start to last event | 1.74M | 0.91 | 274.9k | 96.5k | 489.6k | 483.4k | 399.1k |
| 34b9a6dc28bd2db0 run 3 yg | 1833.4 | key start to last event | 1.73M | 0.91 | 264.5k | 100.3k | 507.8k | 461.6k | 400.0k |
| 34b9a6dc28bd2db0 run 3 ye | 1843.5 | key start to last event | 1.73M | 0.91 | 261.4k | 102.3k | 472.2k | 488.8k | 406.5k |
| 34b9a6dc28bd2db0 run 3 ym | 1827.6 | key start to last event | 1.73M | 0.91 | 269.6k | 105.6k | 480.5k | 459.7k | 415.2k |
| 34b9a6dc28bd2db0 run 3 ya | 1833.5 | key start to last event | 1.72M | 0.90 | 261.4k | 102.5k | 484.6k | 485.5k | 385.4k |
| 34b9a6dc28bd2db0 run 3 yf | 1825.7 | key start to last event | 1.72M | 0.90 | 258.2k | 100.5k | 490.6k | 460.9k | 406.7k |
| 34b9a6dc28bd2db0 run 3 yi | 1833.6 | key start to last event | 1.72M | 0.90 | 265.8k | 104.5k | 489.7k | 467.3k | 387.8k |
| 34b9a6dc28bd2db0 run 3 yd | 1831.4 | key start to last event | 1.70M | 0.89 | 247.8k | 103.8k | 491.6k | 446.1k | 410.5k |
| 34b9a6dc28bd2db0 run 3 yl | 1816.2 | key start to last event | 1.70M | 0.89 | 265.8k | 89.5k | 491.8k | 442.1k | 407.2k |
| 34b9a6dc28bd2db0 run 3 yk | 1827.8 | key start to last event | 1.64M | 0.86 | 251.2k | 96.8k | 473.8k | 411.2k | 402.8k |
| 34b9a6dc28bd2db0 run 3 yn | 1827.5 | key start to last event | 1.63M | 0.85 | 247.2k | 91.3k | 468.9k | 442.8k | 378.3k |

### DeathKnight-Blood: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 49998 | Death Strike | 17.7 | 2.21 | 23.2 | 92.5k | 34.8 | 60.5k | 15.2 | 2.18 | 19.0 | 90.3k | 49.8k | 0.82 | 10.8k |  |
| 50842 | Blood Boil | 10.2 | 9.19 | 14.0 | 23.2k | 34.3 | 36.5k | 10.8 | 7.43 | 14.5 | 28.4k | 38.0k | 1.04 | -1529.7 |  |
| 55078 | Blood Plague | 0.00 | - | 4.76 | 6416.7 | 34.5 | 12.4k | 0.00 | - | 9.29 | 4948.3 | 24.3k | 1.95 | -11.8k |  |
| 433895 | Vampiric Strike | 10.0 | 2.97 | 5.77 | 30.4k | 35.2 | 15.1k | 8.22 | 3.07 | 5.86 | 36.4k | 15.3k | 1.02 | -259.4 |  |
| 206930 | Heart Strike | 11.9 | 2.30 | 4.66 | 26.7k | 37.3 | 12.2k | 12.0 | 2.65 | 6.04 | 29.8k | 15.8k | 1.30 | -3631.7 |  |
| 434246 | The Blood is Life | 0.00 | - | 4.93 | 184.7k | 0.00 | 12.9k | 0.00 | - | 5.22 | 234.4k | 13.7k | 1.06 | -780.9 |  |
| 50842 | [pet] Blood Boil | 0.00 | - | 3.77 | 8876.4 | 36.0 | 9837.3 | 0.00 | - | 6.14 | 12.9k | 16.0k | 1.63 | -6197.6 |  |
| 433895 | [pet] Vampiric Strike | 0.00 | - | 4.96 | 12.4k | 35.2 | 12.9k | 0.00 | - | 4.40 | 15.1k | 11.5k | 0.89 | 1460.8 |  |
| 0 | Melee | 0.00 | - | 4.65 | 16.1k | 36.2 | 12.1k | 0.00 | - | 3.90 | 16.3k | 10.2k | 0.84 | 1952.7 |  |
| 1310571 | Bloody Demise | 0.00 | - | 3.63 | 58.9k | 41.0 | 9468.5 | 0.00 | - | 3.10 | 66.9k | 8097.1 | 0.86 | 1371.4 |  |
| 49998 | [pet] Death Strike | 0.00 | - | 3.75 | 21.9k | 33.0 | 9791.0 | 0.00 | - | 2.94 | 22.3k | 7669.4 | 0.78 | 2121.6 |  |
| 52212 | Death and Decay | 0.00 | 67.8 | 2.52 | 1732.5 | 33.6 | 6570.7 | 0.00 | 53.2 | 2.80 | 1993.5 | 7312.1 | 1.11 | -741.4 |  |
| 460501 | Heart Strike | 0.00 | 0.39 | 2.05 | 69.2k | 28.7 | 5356.3 | 0.00 | 0.52 | 3.09 | 77.5k | 8063.4 | 1.51 | -2707.1 |  |
| 434574 | [pet] Corrupted Blood | 0.00 | - | 2.49 | 32.0k | 32.1 | 6495.3 | 0.00 | - | 2.49 | 40.8k | 6509.8 | 1.00 | -14.5 |  |
| 55078 | [pet] Blood Plague | 0.00 | - | 3.92 | 2576.5 | 37.5 | 10.2k | 0.00 | - | 0.96 | 3462.9 | 2506.9 | 0.24 | 7734.8 | low |
| 434144 | Infliction of Sorrow | 24.0 | 1.00 | 2.04 | 13.3k | 31.4 | 5314.2 | 0.00 | - | 2.52 | 16.1k | 6589.5 | 1.24 | -1275.3 |  |
| 1306624 | Perfected Guillotine | 0.00 | - | 3.46 | 59.5k | 31.3 | 9026.6 | - | - | - | - | - | 0.00 | 9026.6 | MISSING |
| 1306639 | Venomfang Burst | 0.00 | - | 1.53 | 2537.5 | 32.0 | 3982.2 | 0.00 | - | 0.63 | 2744.9 | 1644.5 | 0.41 | 2337.6 | low |
| 228645 | [pet] Heart Strike | 0.00 | - | 0.71 | 11.9k | 36.3 | 1856.0 | 0.00 | - | 1.12 | 12.3k | 2937.5 | 1.58 | -1081.5 |  |
| 460501 | [pet] Heart Strike | 0.00 | - | 0.49 | 28.3k | 42.4 | 1279.2 | 0.00 | - | 1.00 | 32.0k | 2612.1 | 2.04 | -1332.9 |  |
| 1310209 | Void Eruption | - | - | - | - | - | - | 0.00 | - | 1.13 | 4864.1 | 2957.2 | - | -2957.2 | ours-only |
| 0 | [pet] Melee | 0.00 | - | 0.50 | 1564.2 | 34.4 | 1314.2 | 0.00 | - | 0.50 | 1609.9 | 1294.2 | 0.98 | 20.1 |  |
| 1306635 | Venomfang | 0.00 | - | 0.70 | 1483.8 | 37.1 | 1822.9 | 0.00 | - | 0.29 | 1155.4 | 766.4 | 0.42 | 1056.4 | low |
| 1310088 | Acidbrood Scourge | - | - | - | - | - | - | 0.00 | - | 0.98 | 6294.9 | 2572.0 | - | -2572.0 | ours-only |
| 1305374 | Devour Morsel | 0.00 | - | 0.38 | 8379.9 | 34.4 | 988.4 | 0.00 | - | 0.47 | 11.4k | 1217.2 | 1.23 | -228.8 |  |
| 195182 | Marrowrend | 4.37 | 1.00 | 0.42 | 14.9k | 33.7 | 1083.9 | 2.81 | 1.00 | 0.30 | 16.6k | 776.4 | 0.72 | 307.5 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.25 | 732.6 | 0.00 | 655.3 | 0.00 | - | 0.13 | 355.2 | 347.1 | 0.53 | 308.3 | low |
| 1265400 | Frostbite | - | - | - | - | - | - | 0.00 | - | 0.36 | 411.1k | 942.3 | - | -942.3 | ours-only |
| 1286970 | Rune of Unleashed Fire | - | - | - | - | - | - | 0.00 | - | 0.36 | 5476.7 | 930.5 | - | -930.5 | ours-only |
| 374606 | Blood Draw | 0.00 | - | 0.21 | 8784.3 | 32.9 | 551.7 | 0.00 | - | 0.04 | 13.1k | 113.8 | 0.21 | 437.9 | low |
| 91776 | [pet] Claw | 0.00 | - | 0.06 | 1181.2 | 30.2 | 164.6 | 0.00 | - | 0.09 | 1313.3 | 244.0 | 1.48 | -79.3 |  |
| 195182 | [pet] Marrowrend | 0.00 | - | 0.08 | 5840.2 | 31.2 | 214.7 | 0.00 | - | 0.05 | 6108.7 | 120.9 | 0.56 | 93.8 | low |
| 1286716 | Rune of Void-Touched Orbs | 0.00 | - | 0.13 | 2917.2 | 0.00 | 330.7 | - | - | - | - | - | 0.00 | 330.7 | MISSING |
| 195292 | Death's Caress | 0.87 | 1.00 | 0.02 | 3637.7 | 26.3 | 52.9 | 1.90 | 1.24 | 0.07 | 4660.1 | 182.9 | 3.46 | -130.0 |  |
| 1241214 | Earth Bolt | - | - | - | - | - | - | 0.00 | - | 0.07 | 696.4k | 195.5 | - | -195.5 | ours-only |
| 1246687 | Lightning Bolt | - | - | - | - | - | - | 0.00 | - | 0.04 | 736.1k | 103.3 | - | -103.3 | ours-only |
| 1234734 | Spoiled Supplies | - | - | - | - | - | - | 0.00 | - | 0.03 | 554.3k | 77.8 | - | -77.8 | ours-only |
| 195292 | [pet] Death's Caress | 0.00 | - | 0.00 | 1580.2 | 40.0 | 6.05 | 0.00 | - | 0.01 | 1705.6 | 29.4 | 4.87 | -23.4 |  |
| 91800 | [pet] Gnaw | 0.00 | - | 0.00 | 19.0 | 0.00 | 0.12 | - | - | - | - | - | 0.00 | 0.12 | MISSING |
| 108199 | Gorefiend's Grasp | 0.23 | 1.40 | 0.00 | 0.00 | 0.00 | 0.00 | 0.08 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.03 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1233904 | Sheltered | 0.18 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1235841 | Snowdrift | 0.18 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1252825 | Harsh Winds | 0.09 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1261781 | Defensive Stance | 0.28 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1266193 | Snowdrift | 0.09 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1271714 | Decipher Runes | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.18 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1297761 | Voracious Heart of Ula'tek | 0.60 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 20594 | Stoneform | - | - | - | - | - | - | 0.25 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 212552 | Wraith Walk | 0.18 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 43265 | Death and Decay | 3.35 | 0.00 | 0.00 | - | - | 0.00 | 4.14 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 46585 | Raise Dead | 0.37 | 0.00 | 0.00 | - | - | 0.00 | 0.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 47528 | Mind Freeze | 1.24 | 0.00 | 0.00 | - | - | 0.00 | 1.39 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 48265 | Death's Advance | 1.10 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 48707 | Anti-Magic Shell | 0.51 | 0.00 | 0.00 | - | - | 0.00 | 0.30 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 48743 | Death Pact | - | - | - | - | - | - | 0.19 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 48792 | Icebound Fortitude | 0.18 | 0.00 | 0.00 | - | - | 0.00 | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 49028 | Dancing Rune Weapon | 0.60 | 0.00 | 0.00 | - | - | 0.00 | 0.49 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 49039 | Lichborne | 0.37 | 0.00 | 0.00 | - | - | 0.00 | 0.52 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 49576 | Death Grip | 0.87 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.40 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 51052 | Anti-Magic Zone | - | - | - | - | - | - | 0.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 55233 | Vampiric Blood | 1.52 | 0.00 | 0.00 | - | - | 0.00 | 0.28 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 56222 | Dark Command | 0.46 | 0.00 | 0.00 | - | - | 0.00 | 0.79 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 58984 | Shadowmeld | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61999 | Raise Ally | 0.14 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Paladin-Holy: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 415091 | Shield of the Righteous | 10.4 | 4.42 | 26.4 | 33.0k | 36.8 | 25.3k | 13.0 | 3.92 | 26.5 | 31.2k | 26.4k | 1.04 | -1115.9 |  |
| 432616 | Sacred Weapon | 0.00 | 61.4 | 15.4 | 13.1k | 37.3 | 14.8k | 0.00 | 81.0 | 20.2 | 12.4k | 20.2k | 1.36 | -5375.9 |  |
| 447258 | [pet] Forge's Reckoning | 0.00 | - | 13.2 | 44.8k | 45.0 | 12.7k | 0.00 | - | 13.1 | 44.6k | 13.1k | 1.03 | -426.8 |  |
| 81297 | Consecration | 0.00 | - | 11.5 | 942.8 | 33.7 | 11.0k | 0.00 | - | 9.63 | 899.1 | 9614.7 | 0.87 | 1401.9 |  |
| 414448 | Shining Righteousness | 0.00 | - | 6.47 | 36.7k | 34.6 | 6201.9 | 0.00 | - | 7.71 | 35.9k | 7693.4 | 1.24 | -1491.4 |  |
| 433808 | Divine Guidance | 0.00 | - | 6.90 | 11.2k | 36.0 | 6615.1 | 0.00 | - | 5.63 | 8527.0 | 5615.6 | 0.85 | 999.5 |  |
| 275773 | Judgment | 6.49 | 1.00 | 5.26 | 46.7k | 40.7 | 5045.5 | 6.99 | 1.00 | 4.88 | 42.0k | 4868.5 | 0.96 | 176.9 |  |
| 1239282 | Lesser Weapon | 0.00 | - | 5.05 | 17.6k | 34.3 | 4837.2 | 0.00 | - | 4.12 | 16.9k | 4108.3 | 0.85 | 728.9 |  |
| 1241413 | Hammer of Wrath | 1.97 | 1.00 | 3.67 | 107.1k | 63.4 | 3516.1 | 1.99 | 1.00 | 3.48 | 104.6k | 3471.4 | 0.99 | 44.7 |  |
| 25912 | Holy Shock | 0.00 | 0.70 | 2.41 | 31.4k | 35.9 | 2312.5 | 0.00 | 0.76 | 3.12 | 28.7k | 3111.7 | 1.35 | -799.2 |  |
| 1310088 | Acidbrood Scourge | 0.00 | - | 2.33 | 6594.6 | 34.8 | 2233.9 | - | - | - | - | - | 0.00 | 2233.9 | MISSING |
| 0 | Melee | 0.00 | - | 0.65 | 2316.3 | 38.2 | 621.4 | 0.00 | - | 0.90 | 2201.2 | 901.3 | 1.45 | -279.9 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.49 | 5657.6 | 0.00 | 471.2 | 0.00 | - | 0.52 | 5489.8 | 518.3 | 1.10 | -47.1 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.19 | 353.3 | 0.00 | 183.3 | 0.00 | - | 0.20 | 343.5 | 195.0 | 1.06 | -11.6 |  |
| 1022 | Blessing of Protection | 0.10 | 0.00 | 0.00 | - | - | 0.00 | 0.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1044 | Blessing of Freedom | 0.38 | 0.00 | 0.00 | - | - | 0.00 | 0.00 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1233904 | Sheltered | 0.19 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1235841 | Snowdrift | 0.14 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1239490 | Placing Offering | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1250701 | Primal Awakening | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1252825 | Harsh Winds | 0.10 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1261781 | Defensive Stance | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1266193 | Snowdrift | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1271538 | Burn Incense | 0.10 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1291894 | Soulcoiler Ritual Vessel | 0.34 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 156910 | Beacon of Faith | 0.14 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 190784 | Divine Steed | 1.11 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 19750 | Flash of Light | 7.74 | 0.00 | 0.00 | - | - | 0.00 | 6.58 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 20473 | Holy Shock | 6.29 | 0.00 | 0.00 | - | - | 0.00 | 8.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 20594 | Stoneform | - | - | - | - | - | - | 0.13 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 31821 | Aura Mastery | 0.19 | 0.00 | 0.00 | - | - | 0.00 | 0.35 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 31884 | Avenging Wrath | 0.62 | 0.00 | 0.00 | - | - | 0.00 | 0.66 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 432459 | Holy Bulwark | 1.20 | 0.00 | 0.00 | - | - | 0.00 | 1.22 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 432472 | Sacred Weapon | 1.11 | 0.00 | 0.00 | - | - | 0.00 | 1.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 498 | Divine Protection | 0.38 | 0.00 | 0.00 | - | - | 0.00 | 0.11 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 4987 | Cleanse | 0.96 | 0.00 | 0.00 | - | - | 0.00 | 0.26 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 53563 | Beacon of Light | 0.05 | 0.00 | 0.00 | - | - | 0.00 | 0.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 633 | Lay on Hands | 0.10 | 0.00 | 0.00 | - | - | 0.00 | 0.00 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 642 | Divine Shield | 0.10 | 0.00 | 0.00 | - | - | 0.00 | 0.03 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6940 | Blessing of Sacrifice | 0.14 | 0.00 | 0.00 | - | - | 0.00 | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 82326 | Holy Light | 2.79 | 0.00 | 0.00 | - | - | 0.00 | 3.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 853 | Hammer of Justice | 0.19 | 0.00 | 0.00 | - | - | 0.00 | 0.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 85673 | Word of Glory | 3.32 | 0.00 | 0.00 | - | - | 0.00 | 5.57 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Rogue-Subtlety: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 459497 | Nimble Flurry | 0.00 | - | 13.7 | 10.1k | 0.00 | 83.2k | 0.00 | - | 13.1 | 8312.8 | 64.2k | 0.77 | 19.0k |  |
| 319175 | Black Powder | 10.2 | 9.17 | 12.7 | 49.7k | 48.8 | 77.1k | 7.96 | 8.74 | 11.4 | 48.2k | 55.8k | 0.72 | 21.2k |  |
| 282449 | Secret Technique | 4.94 | 5.59 | 9.76 | 128.7k | 46.4 | 59.3k | 0.00 | 9.69 | 10.1 | 107.7k | 49.3k | 0.83 | 9934.5 |  |
| 1269560 | Secret Technique (Ancient Arts) | 0.00 | - | 9.13 | 242.9k | 43.9 | 55.4k | 0.00 | - | 9.23 | 205.7k | 45.2k | 0.82 | 10.2k |  |
| 386081 | Lingering Shadow | 0.00 | - | 6.49 | 8667.1 | 0.00 | 39.4k | 0.00 | - | 6.14 | 8236.6 | 30.1k | 0.76 | 9307.5 |  |
| 279043 | Shadow Blades | 0.00 | 348.7 | 6.25 | 10.8k | 0.00 | 37.9k | 0.00 | 220.5 | 6.10 | 12.2k | 29.9k | 0.79 | 8049.1 |  |
| 197835 | Shuriken Storm | 9.41 | 8.22 | 5.38 | 25.3k | 79.9 | 32.7k | 9.36 | 8.02 | 5.37 | 21.0k | 26.3k | 0.81 | 6331.9 |  |
| 1269565 | Black Powder (Ancient Arts) | 0.00 | - | 5.10 | 44.3k | 42.9 | 31.0k | 0.00 | - | 5.54 | 45.4k | 27.2k | 0.88 | 3796.2 |  |
| 1309309 | Goremaw's Bite (Echo) | 0.00 | - | 5.27 | 60.9k | 0.00 | 32.0k | 0.00 | - | 5.22 | 7232.9 | 25.6k | 0.80 | 6402.9 |  |
| 319190 | Black Powder (Shadowed Finishers) | 0.00 | - | 5.53 | 21.6k | 49.4 | 33.6k | 0.00 | - | 4.70 | 20.3k | 23.1k | 0.69 | 10.5k |  |
| 1264397 | Lashe Macabre | 0.00 | - | 2.55 | 59.9k | 42.8 | 15.5k | 0.00 | - | 2.48 | 51.4k | 12.1k | 0.79 | 3315.5 |  |
| 1269205 | Eviscerate (Ancient Arts) | 0.00 | - | 2.46 | 163.3k | 48.3 | 15.0k | 0.00 | - | 1.89 | 102.9k | 9246.2 | 0.62 | 5711.2 |  |
| 196819 | Eviscerate | 7.83 | 1.00 | 1.78 | 82.7k | 44.0 | 10.8k | 9.23 | 1.00 | 2.43 | 77.5k | 11.9k | 1.10 | -1127.7 |  |
| 280720 | Secret Technique | 0.00 | 1.92 | 2.03 | 52.0k | 54.8 | 12.3k | 0.00 | 4.96 | 2.00 | 41.9k | 9828.4 | 0.80 | 2476.4 |  |
| 441144 | Unseen Blade | 0.00 | - | 1.67 | 49.1k | 40.6 | 10.1k | 0.00 | - | 2.15 | 42.0k | 10.6k | 1.04 | -431.8 |  |
| 0 | Melee | 0.00 | - | 1.62 | 3779.3 | 43.8 | 9835.9 | 0.00 | - | 1.86 | 4219.8 | 9095.3 | 0.92 | 740.5 |  |
| 462243 | Eviscerate (Coup de Grace) | 0.00 | - | 1.03 | 141.9k | 56.1 | 6282.0 | 0.00 | - | 1.09 | 98.9k | 5332.7 | 0.85 | 949.2 |  |
| 328082 | Eviscerate (Shadowed Finishers) | 0.00 | - | 0.78 | 36.9k | 47.9 | 4725.2 | 0.00 | - | 0.99 | 33.2k | 4854.9 | 1.03 | -129.7 |  |
| 185438 | Shadowstrike | 4.10 | 1.00 | 0.88 | 78.4k | 40.9 | 5356.6 | 3.09 | 1.00 | 0.86 | 81.4k | 4198.4 | 0.78 | 1158.2 |  |
| 426593 | Goremaw's Bite | 0.00 | 18.0 | 0.81 | 14.6k | 12.0 | 4901.6 | 0.00 | 15.7 | 0.64 | 9509.4 | 3120.6 | 0.64 | 1780.9 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.61 | 7583.9 | 46.3 | 3709.6 | 0.00 | - | 0.67 | 7072.4 | 3264.1 | 0.88 | 445.5 |  |
| 426592 | Goremaw's Bite | 0.00 | 2.29 | 0.52 | 74.2k | 45.5 | 3170.3 | 0.00 | 2.07 | 0.62 | 69.9k | 3019.4 | 0.95 | 150.9 |  |
| 462241 | Eviscerate (Coup de Grace) | 0.00 | - | 0.53 | 70.5k | 54.2 | 3229.2 | 0.00 | - | 0.58 | 51.0k | 2860.9 | 0.89 | 368.2 |  |
| 53 | Backstab | 5.87 | 1.00 | 0.38 | 23.6k | 58.7 | 2308.6 | 8.63 | 1.00 | 0.70 | 23.7k | 3414.9 | 1.48 | -1106.4 |  |
| 462242 | Eviscerate (Coup de Grace) | 0.00 | - | 0.47 | 63.8k | 39.7 | 2874.2 | 0.00 | - | 0.57 | 50.6k | 2796.8 | 0.97 | 77.4 |  |
| 462248 | Eviscerate (Coup de Grace) | 0.00 | - | 0.42 | 58.0k | 44.6 | 2523.6 | 0.00 | - | 0.46 | 43.9k | 2241.6 | 0.89 | 281.9 |  |
| 1269336 | Shadowstrike | 0.00 | 0.39 | 0.35 | 81.2k | 50.0 | 2144.4 | 0.00 | 0.44 | 0.35 | 75.7k | 1731.9 | 0.81 | 412.6 |  |
| 1305374 | Devour Morsel | 0.00 | - | 0.31 | 21.4k | 50.9 | 1861.0 | 0.00 | - | 0.38 | 20.6k | 1878.7 | 1.01 | -17.7 |  |
| 315585 | Instant Poison | 0.00 | - | 0.33 | 898.3 | 43.6 | 2015.1 | 0.00 | - | 0.32 | 754.4 | 1588.3 | 0.79 | 426.8 |  |
| 1305395 | Breath of Corruption | 0.00 | - | 0.26 | 30.0k | 50.7 | 1608.7 | 0.00 | - | 0.34 | 28.7k | 1687.4 | 1.05 | -78.7 |  |
| 1310088 | Acidbrood Scourge | - | - | - | - | - | - | 0.00 | - | 0.66 | 9434.7 | 3240.7 | - | -3240.7 | ours-only |
| 462247 | Eviscerate (Coup de Grace) | 0.00 | - | 0.23 | 30.8k | 51.7 | 1389.0 | 0.00 | - | 0.24 | 22.0k | 1162.7 | 0.84 | 226.3 |  |
| 462244 | Eviscerate (Coup de Grace) | 0.00 | - | 0.20 | 26.9k | 37.9 | 1211.0 | 0.00 | - | 0.24 | 22.2k | 1199.0 | 0.99 | 12.0 |  |
| 1269340 | Shuriken Storm | 0.00 | 0.23 | 0.19 | 16.4k | 74.7 | 1157.7 | 0.00 | 0.37 | 0.20 | 17.5k | 995.8 | 0.86 | 161.9 |  |
| 1269209 | Backstab | 0.00 | 0.36 | 0.12 | 21.6k | 55.6 | 756.1 | 0.00 | 0.40 | 0.25 | 21.6k | 1249.6 | 1.65 | -493.5 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.11 | 5677.9 | 0.00 | 639.2 | 0.00 | - | 0.09 | 2759.6 | 459.6 | 0.72 | 179.7 |  |
| 1287663 | Rune of Lingering | 0.00 | - | 0.04 | 355.0 | 0.00 | 236.7 | 0.00 | - | 0.07 | 345.6 | 328.0 | 1.39 | -91.2 |  |
| 5938 | Shiv | 0.28 | 1.00 | 0.00 | 6066.3 | 33.3 | 28.3 | 0.75 | 1.00 | 0.02 | 6424.5 | 80.8 | 2.86 | -52.5 |  |
| 1269217 | Goremaw's Bite (Shadow Clone) | 0.00 | - | 0.01 | 45.2k | 100.0 | 35.1 | 0.00 | - | 0.01 | 27.8k | 52.6 | 1.50 | -17.5 |  |
| 114014 | Shuriken Toss | - | - | - | - | - | - | 1.66 | 1.00 | 0.01 | 1941.1 | 53.8 | - | -53.8 | ours-only |
| 1269343 | Shuriken Toss | - | - | - | - | - | - | 0.00 | 0.16 | 0.00 | 1813.3 | 7.88 | - | -7.88 | ours-only |
| 114018 | Shroud of Concealment | 0.09 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 121471 | Shadow Blades | 0.61 | 0.00 | 0.00 | - | - | 0.00 | 0.67 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1224098 | Tricks of the Trade | 0.23 | 0.00 | 0.00 | - | - | 0.00 | 1.07 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1233904 | Sheltered | 0.23 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1235841 | Snowdrift | 0.14 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1236616 | Light's Potential | 0.23 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1239001 | Gather Berries | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1250701 | Primal Awakening | 0.09 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1252825 | Harsh Winds | 0.14 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1261781 | Defensive Stance | 0.28 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1266193 | Snowdrift | 0.14 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1297761 | Voracious Heart of Ula'tek | 0.61 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1725 | Distract | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1766 | Kick | 0.98 | 0.00 | 0.00 | - | - | 0.00 | 0.91 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1784 | Stealth | 0.51 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 185311 | Crimson Vial | 0.33 | 0.00 | 0.00 | - | - | 0.00 | 0.30 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 185313 | Shadow Dance | 3.03 | 0.00 | 0.00 | - | - | 0.00 | 3.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1856 | Vanish | 0.14 | 0.00 | 0.00 | - | - | 0.00 | 0.17 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1966 | Feint | 2.00 | 0.00 | 0.00 | - | - | 0.00 | 0.37 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 20594 | Stoneform | - | - | - | - | - | - | 0.17 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 2094 | Blind | 0.09 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0.12 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 212743 | Shuriken Storm | 9.36 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 280719 | Secret Technique | 2.47 | 0.00 | 0.00 | - | - | 0.00 | 2.83 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 2983 | Sprint | 0.61 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 31224 | Cloak of Shadows | 0.19 | 0.00 | 0.00 | - | - | 0.00 | 0.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 315496 | Slice and Dice | - | - | - | - | - | - | 0.19 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 36554 | Shadowstep | 1.02 | 0.00 | 0.00 | - | - | 0.00 | 0.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 408 | Kidney Shot | 0.05 | 0.00 | 0.00 | - | - | 0.00 | 0.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 426591 | Goremaw's Bite | 1.12 | 0.00 | 0.00 | - | - | 0.00 | 1.25 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 441776 | Coup de Grace | 2.75 | 0.00 | 0.00 | - | - | 0.00 | 3.35 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 5277 | Evasion | 0.19 | 0.00 | 0.00 | - | - | 0.00 | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6770 | Sap | 0.28 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |

### Shaman-Elemental: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 77478 | Earthquake | 0.00 | 61.5 | 24.1 | 21.2k | 52.3 | 116.9k | 0.00 | 53.1 | 27.2 | 21.8k | 126.4k | 1.08 | -9471.4 |  |
| 447425 | [pet] Chain Lightning | 0.00 | - | 10.5 | 32.4k | 44.0 | 51.1k | 0.00 | - | 10.3 | 30.0k | 47.8k | 0.93 | 3347.8 |  |
| 285452 | Lava Burst | 0.00 | 2.71 | 9.24 | 101.8k | 99.3 | 44.8k | 0.00 | 2.45 | 8.70 | 96.2k | 40.4k | 0.90 | 4353.8 |  |
| 298765 | Earthquake Overload | 0.00 | - | 6.00 | 4060.0 | 55.1 | 29.1k | 0.00 | - | 7.61 | 3975.8 | 35.4k | 1.22 | -6278.0 |  |
| 117014 | Elemental Blast | 4.81 | 1.00 | 6.60 | 398.9k | 62.6 | 32.0k | 3.89 | 1.00 | 5.16 | 371.6k | 24.0k | 0.75 | 7999.3 |  |
| 447419 | [pet] Lava Burst | 0.00 | - | 6.03 | 33.5k | 100.0 | 29.3k | 0.00 | - | 5.43 | 32.2k | 25.3k | 0.86 | 3997.5 |  |
| 1259101 | Voltaic Blaze | 0.00 | 3.73 | 5.38 | 74.3k | 100.0 | 26.1k | 0.00 | 3.40 | 5.86 | 75.9k | 27.2k | 1.04 | -1167.3 |  |
| 188443 | Chain Lightning | 8.75 | 4.51 | 5.40 | 39.9k | 66.7 | 26.2k | 8.34 | 4.30 | 5.21 | 40.5k | 24.2k | 0.92 | 1996.3 |  |
| 45297 | Chain Lightning Overload | 0.00 | - | 5.00 | 14.4k | 67.0 | 24.2k | 0.00 | - | 4.97 | 14.4k | 23.1k | 0.95 | 1132.1 |  |
| 269005 | [pet] Stormfury | 0.00 | - | 5.29 | 46.5k | 51.8 | 25.6k | 0.00 | - | 3.90 | 44.2k | 18.1k | 0.71 | 7539.2 |  |
| 285466 | Lava Burst Overload | 0.00 | - | 4.79 | 38.3k | 99.5 | 23.2k | 0.00 | - | 4.18 | 32.6k | 19.4k | 0.84 | 3774.5 |  |
| 188389 | Flame Shock | 0.00 | - | 3.81 | 6180.6 | 56.5 | 18.5k | 0.00 | - | 3.43 | 5502.8 | 15.9k | 0.86 | 2517.5 |  |
| 188196 | Lightning Bolt | 5.05 | 1.00 | 1.23 | 70.6k | 65.4 | 5951.2 | 5.23 | 1.00 | 1.42 | 76.0k | 6612.8 | 1.11 | -661.6 |  |
| 120588 | Elemental Blast Overload | 0.00 | - | 1.32 | 67.4k | 53.8 | 6384.2 | 0.00 | - | 1.18 | 65.4k | 5489.9 | 0.86 | 894.3 |  |
| 117588 | [pet] Meteor | 0.00 | - | 1.29 | 130.7k | 55.9 | 6245.4 | 0.00 | - | 0.94 | 111.1k | 4368.9 | 0.70 | 1876.5 |  |
| 57984 | [pet] Fire Blast | 0.00 | - | 1.17 | 71.6k | 52.0 | 5680.4 | 0.00 | - | 0.95 | 64.5k | 4434.0 | 0.78 | 1246.4 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.60 | 7220.9 | 40.5 | 2918.9 | 0.00 | - | 0.73 | 6806.6 | 3370.8 | 1.15 | -451.9 |  |
| 465717 | [pet] Elemental Blast | 0.00 | - | 0.60 | 22.5k | 42.8 | 2904.3 | 0.00 | - | 0.63 | 22.3k | 2947.1 | 1.01 | -42.8 |  |
| 45284 | Lightning Bolt Overload | 0.00 | - | 0.55 | 24.2k | 57.8 | 2651.6 | 0.00 | - | 0.62 | 25.6k | 2861.8 | 1.08 | -210.2 |  |
| 157331 | [pet] Wind Gust | 0.00 | - | 0.34 | 29.9k | 42.0 | 1671.4 | 0.00 | - | 0.40 | 29.0k | 1872.1 | 1.12 | -200.7 |  |
| 1310088 | Acidbrood Scourge | - | - | - | - | - | - | 0.00 | - | 0.69 | 9117.9 | 3187.7 | - | -3187.7 | ours-only |
| 157348 | [pet] Call Lightning | 0.00 | - | 0.20 | 45.2k | 55.6 | 988.2 | 0.00 | - | 0.18 | 39.8k | 831.7 | 0.84 | 156.6 |  |
| 118297 | [pet] Immolate | 0.00 | - | 0.21 | 8500.7 | 40.5 | 1019.2 | 0.00 | - | 0.15 | 8921.5 | 706.7 | 0.69 | 312.4 |  |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.18 | 5678.0 | 0.00 | 892.3 | 0.00 | - | 0.10 | 2725.6 | 462.0 | 0.52 | 430.3 | low |
| 1287663 | Rune of Lingering | 0.00 | - | 0.07 | 354.8 | 0.00 | 323.9 | 0.00 | - | 0.07 | 340.9 | 332.2 | 1.03 | -8.22 |  |
| 196840 | Frost Shock | 0.34 | 1.00 | 0.02 | 16.7k | 28.6 | 94.5 | - | - | - | - | - | 0.00 | 94.5 | MISSING |
| 192109 | Lightning Shield | 0.00 | 2.00 | 0.00 | 1353.0 | 0.00 | 2.19 | 0.00 | - | 0.01 | 3034.6 | 33.9 | 15.5 | -31.7 |  |
| 0 | Melee | 0.00 | - | 0.00 | 340.0 | 40.0 | 1.38 | 0.00 | - | 0.00 | 316.0 | 14.9 | 10.8 | -13.5 |  |
| 0 | [pet] Melee | 0.00 | - | 0.00 | 944.5 | 66.7 | 9.18 | 0.00 | - | 0.00 | 710.5 | 0.41 | 0.04 | 8.77 | low |
| 10444 | Flametongue Attack | - | - | - | - | - | - | 0.00 | - | 0.00 | 174.8 | 8.24 | - | -8.24 | ours-only |
| 108271 | Astral Shift | 0.34 | 0.00 | 0.00 | - | - | 0.00 | 0.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 114050 | Ascendance | 0.58 | 0.00 | 0.00 | - | - | 0.00 | 0.53 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.04 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1233904 | Sheltered | 0.10 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1235841 | Snowdrift | 0.15 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1236616 | Light's Potential | 0.19 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1250533 | Freightrunner's Flask | 0.58 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1250701 | Primal Awakening | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1252825 | Harsh Winds | 0.10 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1261781 | Defensive Stance | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1266193 | Snowdrift | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 191634 | Stormkeeper | 1.31 | 0.00 | 0.00 | - | - | 0.00 | 1.29 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 192058 | Capacitor Totem | 0.05 | 0.00 | 0.00 | - | - | 0.00 | 0.27 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 192077 | Wind Rush Totem | 0.24 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 192106 | Lightning Shield | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 198103 | Earth Elemental | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 20594 | Stoneform | - | - | - | - | - | - | 0.21 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 2645 | Ghost Wolf | 1.17 | 0.00 | 0.00 | - | - | 0.00 | 0.20 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 32182 | Heroism | 0.15 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 370 | Purge | 0.10 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 383013 | Poison Cleansing Totem | 0.05 | 0.00 | 0.00 | - | - | 0.00 | 0.05 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 443454 | Ancestral Swiftness | 1.70 | 0.00 | 0.00 | - | - | 0.00 | 1.76 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 462854 | Skyfury | 0.19 | 0.00 | 0.00 | - | - | 0.00 | 0.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 470057 | Voltaic Blaze | 5.64 | 0.00 | 0.00 | - | - | 0.00 | 6.33 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 51505 | Lava Burst | 9.72 | 0.00 | 0.00 | - | - | 0.00 | 10.3 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 51886 | Cleanse Spirit | - | - | - | - | - | - | 0.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 57994 | Wind Shear | 1.65 | 0.00 | 0.00 | - | - | 0.00 | 1.24 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 58875 | Spirit Walk | 0.44 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 61882 | Earthquake | 5.40 | 0.00 | 0.00 | - | - | 0.00 | 6.55 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 79206 | Spiritwalker's Grace | 0.53 | 0.00 | 0.00 | - | - | 0.00 | 0.75 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |

### Warrior-Arms: abilities, reference against ours (pooled)

Source: cpm = casts per in-combat minute; hit/c = damage events per cast; ours carries no crit flag on spell damage

| spell | ability | ref cpm | ref hit/c | ref % | ref dmg/hit | ref crit% | ref /cs | ours cpm | ours hit/c | ours % | ours dmg/hit | ours /cs | ratio | lost /cs | flag |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 446005 | Reap the Storm | 0.00 | - | 15.3 | 76.6k | 51.5 | 70.9k | 0.00 | - | 16.6 | 75.9k | 67.1k | 0.95 | 3741.5 |  |
| 50622 | Bladestorm | 0.00 | 60.0 | 16.4 | 36.9k | 48.5 | 75.9k | 0.00 | 66.4 | 14.5 | 33.6k | 58.6k | 0.77 | 17.3k |  |
| 845 | Cleave | 7.15 | 7.80 | 8.76 | 43.6k | 45.8 | 40.5k | 8.26 | 6.10 | 9.06 | 43.5k | 36.5k | 0.90 | 4020.7 |  |
| 260798 | Execute | 0.00 | 1.50 | 9.17 | 126.7k | 68.3 | 42.4k | 0.00 | 1.49 | 8.56 | 125.6k | 34.5k | 0.81 | 7931.8 |  |
| 12294 | Mortal Strike | 16.8 | 1.19 | 8.31 | 116.0k | 49.5 | 38.5k | 5.49 | 2.79 | 6.75 | 106.7k | 27.2k | 0.71 | 11.2k |  |
| 1269383 | Heroic Strike | 2.60 | 3.64 | 6.17 | 181.3k | 57.0 | 28.6k | 3.09 | 2.46 | 5.46 | 173.6k | 22.0k | 0.77 | 6565.5 |  |
| 315961 | Dreadnaught | 0.00 | - | 5.96 | 32.2k | 59.4 | 27.6k | 0.00 | - | 5.48 | 30.4k | 22.1k | 0.80 | 5482.1 |  |
| 7384 | Overpower | 7.89 | 1.47 | 4.75 | 114.0k | 58.5 | 22.0k | 7.67 | 1.56 | 5.53 | 112.1k | 22.3k | 1.01 | -329.1 |  |
| 445579 | Slayer's Strike | 0.00 | - | 4.50 | 88.6k | 43.8 | 20.8k | 0.00 | - | 5.05 | 89.5k | 20.4k | 0.98 | 451.3 |  |
| 262115 | Deep Wounds | 0.00 | - | 3.47 | 8886.6 | 48.9 | 16.1k | 0.00 | - | 3.37 | 8147.6 | 13.6k | 0.85 | 2485.6 |  |
| 0 | Melee | 0.00 | - | 2.87 | 29.5k | 45.5 | 13.3k | 0.00 | - | 3.26 | 28.1k | 13.1k | 0.99 | 150.3 |  |
| 388539 | Rend | 0.00 | - | 3.07 | 6108.5 | 50.2 | 14.2k | 0.00 | - | 2.99 | 5875.2 | 12.0k | 0.85 | 2165.0 |  |
| 1306624 | Perfected Guillotine | 0.00 | - | 2.75 | 110.4k | 37.6 | 12.7k | 0.00 | - | 2.91 | 104.3k | 11.7k | 0.92 | 975.1 |  |
| 1300660 | Concussive Slam | 0.00 | - | 2.58 | 14.2k | 58.3 | 11.9k | 0.00 | - | 2.80 | 15.2k | 11.3k | 0.95 | 634.8 |  |
| 1464 | Slam | 0.64 | 9.08 | 1.64 | 78.7k | 61.0 | 7587.8 | 0.89 | 8.80 | 2.48 | 76.2k | 9983.4 | 1.32 | -2395.6 |  |
| 1306639 | Venomfang Burst | 0.00 | - | 1.21 | 4466.6 | 43.8 | 5577.6 | 0.00 | - | 1.11 | 4181.3 | 4461.4 | 0.80 | 1116.2 |  |
| 1310209 | Void Eruption | 0.00 | - | 0.94 | 7921.1 | 47.1 | 4366.7 | 0.00 | - | 0.91 | 7015.8 | 3658.3 | 0.84 | 708.4 |  |
| 167105 | Colossus Smash | 1.81 | 5.76 | 0.93 | 24.7k | 50.7 | 4304.8 | 1.52 | 5.19 | 0.78 | 24.0k | 3149.8 | 0.73 | 1155.0 |  |
| 1306635 | Venomfang | 0.00 | - | 0.51 | 2409.1 | 45.2 | 2361.0 | 0.00 | - | 0.47 | 1954.4 | 1884.5 | 0.80 | 476.5 |  |
| 1310088 | Acidbrood Scourge | - | - | - | - | - | - | 0.00 | - | 0.90 | 9474.9 | 3614.5 | - | -3614.5 | ours-only |
| 1286970 | Rune of Unleashed Fire | 0.00 | - | 0.20 | 5694.4 | 0.00 | 944.1 | 0.00 | - | 0.23 | 5354.0 | 908.7 | 0.96 | 35.3 |  |
| 23920 | Spell Reflection | 0.69 | 0.21 | 0.32 | 600.7k | 0.00 | 1471.7 | 0.85 | 0.00 | 0.00 | - | 0.00 | 0.00 | 1471.7 | MISSING |
| 1234734 | Spoiled Supplies | - | - | - | - | - | - | 0.00 | - | 0.29 | 557.8k | 1151.2 | - | -1151.2 | ours-only |
| 1287663 | Rune of Lingering | 0.00 | - | 0.08 | 355.8 | 0.00 | 373.7 | 0.00 | - | 0.08 | 343.7 | 332.8 | 0.89 | 40.9 |  |
| 1241214 | Earth Bolt | - | - | - | - | - | - | 0.00 | - | 0.15 | 668.1k | 591.0 | - | -591.0 | ours-only |
| 394354 | Wrecking Throw | 0.00 | 1.00 | 0.08 | 224.4k | 0.00 | 366.5 | - | - | - | - | - | 0.00 | 366.5 | MISSING |
| 1290205 | Lightning Bolt | - | - | - | - | - | - | 0.00 | - | 0.08 | 690.5k | 305.4 | - | -305.4 | ours-only |
| 1297699 | Rotten Supplies | - | - | - | - | - | - | 0.00 | - | 0.07 | 234.1k | 299.1 | - | -299.1 | ours-only |
| 46968 | Shockwave | 0.05 | 19.0 | 0.01 | 2923.8 | 63.2 | 45.4 | 0.19 | 9.95 | 0.02 | 2052.5 | 64.2 | 1.42 | -18.9 |  |
| 126664 | Charge | 1.13 | 1.00 | 0.01 | 1867.1 | 39.1 | 35.1 | 0.00 | 8.47 | 0.02 | 2055.6 | 62.4 | 1.78 | -27.4 |  |
| 52174 | Heroic Leap | 0.74 | 1.33 | 0.01 | 2598.3 | 45.0 | 42.4 | 0.00 | - | 0.01 | 2156.8 | 39.3 | 0.93 | 3.12 |  |
| 1246687 | Lightning Bolt | - | - | - | - | - | - | 0.00 | - | 0.02 | 698.4k | 68.6 | - | -68.6 | ours-only |
| 202168 | Impending Victory | 0.15 | 1.33 | 0.01 | 7862.5 | 100.0 | 25.7 | 0.20 | 1.41 | 0.01 | 5316.8 | 25.1 | 0.98 | 0.60 |  |
| 107570 | Storm Bolt | 0.15 | 1.00 | 0.00 | 4015.3 | 66.7 | 9.84 | 0.18 | 1.00 | 0.00 | 2838.1 | 8.51 | 0.86 | 1.33 |  |
| 100 | Charge | 1.13 | 0.00 | 0.00 | - | - | 0.00 | 0.22 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 107574 | Avatar | 0.83 | 0.00 | 0.00 | - | - | 0.00 | 0.78 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 118038 | Die by the Sword | 0.25 | 0.00 | 0.00 | - | - | 0.00 | 0.17 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 1231411 | Recuperate | - | - | - | - | - | - | 0.02 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 1233904 | Sheltered | 0.15 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1235841 | Snowdrift | 0.15 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1250701 | Primal Awakening | 0.10 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1252825 | Harsh Winds | 0.05 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1261781 | Defensive Stance | 0.29 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1266193 | Snowdrift | 0.10 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295132 | Liquid Luster | 0.25 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 1295247 | Concentrated Silvermoon Health Potion | 0.10 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 260708 | Sweeping Strikes | 1.37 | 0.00 | 0.00 | - | - | 0.00 | 1.42 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 281000 | Execute | 13.4 | 0.00 | 0.00 | - | - | 0.00 | 11.1 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 384110 | Wrecking Throw | 0.10 | 0.00 | 0.00 | - | - | 0.00 | - | - | - | - | - | - | 0.00 | MISSING (cast) |
| 386164 | Battle Stance | 0.10 | 0.00 | 0.00 | - | - | 0.00 | 2.52 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 386208 | Defensive Stance | 0.10 | 0.00 | 0.00 | - | - | 0.00 | 2.59 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 446035 | Bladestorm | 2.06 | 0.00 | 0.00 | - | - | 0.00 | 1.57 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 58984 | Shadowmeld | - | - | - | - | - | - | 0.06 | 0.00 | 0.00 | - | 0.00 | - | 0.00 | ours-only (cast) |
| 6552 | Pummel | 1.81 | 0.00 | 0.00 | - | - | 0.00 | 1.05 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 6673 | Battle Shout | 0.10 | 0.00 | 0.00 | - | - | 0.00 | 0.01 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |
| 97462 | Rallying Cry | 0.05 | 0.00 | 0.00 | - | - | 0.00 | 0.29 | 0.00 | 0.00 | - | 0.00 | - | 0.00 |  |


## survival: not run


Note: the Warcraft Logs cache does not cover Healing/Friendlies of VqtQ1w4mBkYLD68A#29 from 28.0-60.0 s (cached unfiltered pages, s: -28.7-36.3, 834.7-1035.2, 1053.0-1473.0, 1281.4-1473.5)

## Gather to stack: first damage from the stand, burst casts and their targets, compaction

- source: reference VqtQ1w4mBkYLD68A#29: DamageDone/Friendlies and Casts/Friendlies events 5.3-61 s; gather 1: begin 11.3 s, stand 31 s (detected); window 28-60 s
- source: ours 34b9a6dc28bd2db0: Combat.damage.done and every cast row (rotation, heal, cooldown, kick, item, lust, the chain's draw / tag_cast / ring), each party's chain begin and stand rows (gather:1); 14 parties, each from the chain begin - 6 s to the party's next wipe or stand + 30 s
- source: creatures = distinct creatures the player damages in the 3 s after the cast; the new pack = creatures first hit from begin - 1 s that took no damage before the window
- headline: Blood Dancing Rune Weapon first after the stand / creatures **ref +2.9 s/16, ours +0.5 s/16.0**; Blood Blood Boil first after the stand / creatures **ref +6.9 s/18, ours +2.3 s/15**; Blood Death and Decay first after the stand / creatures **ref +1.3 s/18, ours +4.2 s/16.0**; Holy Avenging Wrath first after the stand / creatures **ref +0.2 s/0, ours +0.2 s/16.0**; Subtlety Shadow Blades first after the stand / creatures **ref +5.7 s/18, ours +2.3 s/16.5**; Subtlety Shadow Dance first after the stand / creatures **ref +5.8 s/18, ours +2.4 s/17.0**; Subtlety Shuriken Storm first after the stand / creatures **ref +8.5 s/19, ours +2.8 s/16**; Subtlety Secret Technique first after the stand / creatures **ref +7.5 s/18, ours +4.4 s/16.0**; Elemental Ascendance first after the stand / creatures **ref +6.9 s/18, ours +3.5 s/18.0**; Elemental Stormkeeper first after the stand / creatures **ref +4.9 s/18, ours +1.9 s/16.0**; Elemental Chain Lightning first after the stand / creatures **ref +4.9 s/18, ours +5.3 s/15.0**; Elemental Earthquake first after the stand / creatures **ref +7.8 s/18, ours - s/-**; Arms Bladestorm first after the stand / creatures **ref +7.5 s/19, ours +4.6 s/16.0**; Arms Cleave first after the stand / creatures **ref +1.3 s/8, ours +1.6 s/15**; Arms Avatar first after the stand / creatures **ref +5.3 s/18, ours +2.6 s/16.0**; Arms Colossus Smash first after the stand / creatures **ref +4.9 s/18, ours +2.2 s/16.0**; Arms Sweeping Strikes first after the stand / creatures **ref +16.7 s/17, ours +16.0 s/15.5**

### First damage on the new pack (s from the stand) and damage per second in the gather and the stack

| spec | ref first | ref gather /s | ref stack /s | ours first (median) | ours earliest | ours gather /s (median) | ours stack /s (median) |
|---|---|---|---|---|---|---|---|
| DeathKnight-Blood | -15.2 | 19.3k | 804.2k | -22.1 | -24.9 | 41.5k | 1.28M |
| Paladin-Holy | 3.30 | 0.00 | 337.4k | -17.1 | -20.5 | 23.5k | 551.8k |
| Rogue-Subtlety | -6.20 | 21.8k | 2.42M | -18.7 | -22.0 | 24.2k | 2.13M |
| Shaman-Elemental | -3.70 | 17.3k | 1.71M | -17.4 | -22.7 | 59.9k | 1.97M |
| Warrior-Arms | -1.10 | 18.3k | 1.29M | -20.2 | -23.1 | 41.1k | 1.51M |

### Burst and area casts around the stand: reference time/creatures, ours pooled

| spec | cast | ref (s from stand / creatures) | ref first after | ref creatures | ours before n | ours before creatures | ours after n | ours after creatures | ours first after (median per party) |
|---|---|---|---|---|---|---|---|---|---|
| DeathKnight-Blood | Dancing Rune Weapon | +2.9/16 | 2.90 | 16 | 0 | - | 28 | 16.0 | 0.50 |
| DeathKnight-Blood | Blood Boil | -6.9/5 -2.9/11 +6.9/18 +11/19 +17.3/17 +18/15 +26.2/14 +29.2/14 | 6.90 | 18 | 71 | 9 | 67 | 15 | 2.31 |
| DeathKnight-Blood | Death and Decay | -3.8/10 +1.3/18 +14.2/19 +22.4/14 | 1.30 | 18 | 28 | 12.5 | 36 | 16.0 | 4.20 |
| Paladin-Holy | Avenging Wrath | +0.2/0 | 0.20 | 0 | 0 | - | 28 | 16.0 | 0.24 |
| Rogue-Subtlety | Shadow Blades | +5.7/18 | 5.70 | 18 | 0 | - | 28 | 16.5 | 2.28 |
| Rogue-Subtlety | Shadow Dance | +5.8/18 +14.7/19 +27.3/14 | 5.80 | 18 | 0 | - | 28 | 17.0 | 2.44 |
| Rogue-Subtlety | Shuriken Storm | +8.5/19 +11.5/19 +14.5/19 +17.7/17 +20.7/14 +23.7/14 +26.7/14 +28.7/14 | 8.50 | 19 | 25 | 6 | 135 | 16 | 2.77 |
| Rogue-Subtlety | Secret Technique | +7.5/18 +27.7/14 | 7.50 | 18 | 0 | - | 28 | 16.0 | 4.41 |
| Shaman-Elemental | Ascendance | +6.9/18 | 6.90 | 18 | 0 | - | 28 | 18.0 | 3.48 |
| Shaman-Elemental | Stormkeeper | +4.9/18 | 4.90 | 18 | 0 | - | 28 | 16.0 | 1.94 |
| Shaman-Elemental | Chain Lightning | +4.9/18 +5.7/18 +9.6/19 +14.5/19 +18.8/14 +21.2/14 +22.2/14 +28.8/14 | 4.90 | 18 | 23 | 6 | 118 | 15.0 | 5.27 |
| Shaman-Elemental | Earthquake | +7.8/18 +8.7/19 +10.3/19 +11.9/19 +12.8/19 +16/17 +16.9/17 +22.2/14 +23.2/14 +25.9/14 +26.8/14 | 7.80 | 18 | 0 | - | 0 | - | - |
| Warrior-Arms | Bladestorm | +7.5/19 | 7.50 | 19 | 0 | - | 54 | 16.0 | 4.63 |
| Warrior-Arms | Cleave | +1.3/8 +6.6/18 +12.7/19 +15/19 +18.3/14 +21.8/14 +24.3/14 +27.6/14 | 1.30 | 8 | 27 | 5 | 125 | 15 | 1.61 |
| Warrior-Arms | Avatar | +5.3/18 | 5.30 | 18 | 0 | - | 28 | 16.0 | 2.57 |
| Warrior-Arms | Colossus Smash | +4.9/18 | 4.90 | 18 | 0 | - | 14 | 16.0 | 2.22 |
| Warrior-Arms | Sweeping Strikes | -15.1/0 +16.7/17 | 16.7 | 17 | 14 | 3.00 | 14 | 15.5 | 16.0 |

### Reference pack compaction around the tank (new-pack creatures with a position)

Source: positions: every cached page of the report with resources

| s from stand | creatures | spread yd (mean to centroid) | within 8 yd of the tank |
|---|---|---|---|
| +0 | 16 | 21.9 | 0 |
| +2 | 18 | 16.8 | 4 |
| +4 | 18 | 8.87 | 10 |
| +6 | 18 | 3.75 | 16 |
| +8 | 19 | 2.87 | 17 |
| +10 | 19 | 2.04 | 17 |
| +12 | 19 | 1.51 | 19 |
| +14 | 19 | 2.49 | 19 |
| +16 | 17 | 2.06 | 17 |
| +18 | 14 | 2.47 | 13 |
| +20 | 14 | 1.45 | 13 |
| +22 | 14 | 1.16 | 14 |
| +24 | 14 | 0.84 | 14 |
| +26 | 14 | 1.12 | 14 |
| +28 | 14 | 2.69 | 13 |

### Ours: the chain's collapse_bound row

Source: Group.pull.chain result=collapse_bound

| party | fighting | near | farthest yd |
|---|---|---|---|
| 34b9a6dc28bd2db0 run 3 yn | 18 | 4 | 37.0 |


## healer: not run


Note: the Warcraft Logs cache does not cover Healing/Friendlies of VqtQ1w4mBkYLD68A#29 from 9.3-62.0 s (cached unfiltered pages, s: -28.7-36.3, 834.7-1035.2, 1053.0-1473.0, 1281.4-1473.5)

## mana: not run


Note: the Warcraft Logs cache does not cover Healing/Friendlies of VqtQ1w4mBkYLD68A#29 from 0.0-1473.0 s (cached unfiltered pages, s: -28.7-36.3, 834.7-1035.2, 1053.0-1473.0, 1281.4-1473.5)

## The tank's gather: casts per category, walk speed, first damage to the stand

- source: reference VqtQ1w4mBkYLD68A#29 DeathKnight-Blood: Casts/Friendlies 11.3-31 s; positions from every cached page with resources; gather 1: begin 11.3 s, stand 31 s (detected); window 28-60 s
- source: ours 34b9a6dc28bd2db0: the tank's rotation, cooldown, walk (move_ability ok), kick, item and chain (draw, tag_cast, ring) casts, the same spell within 0.35 s once; event x/y; chain begin to stand (no stand: to the wipe, the tank's death or begin + 60 s); 14 parties
- source: categories: the tool's spec table (present), DB2 spell effects for the rest; speed = distance per second between position samples, seconds under 40 yd/s
- headline: walk speed ref yd/s **9.46**; walk speed ours yd/s **10.5**; mitigation/control ref /s **0.10**; mitigation/control ours /s **0.02**

### Casts per second of the gather by category (reference 19.7 s; ours 407 party-s over 14 parties)

| category | reference /s | ours /s | ratio |
|---|---|---|---|
| tag/damage | 0.56 | 0.67 | 1.20 |
| mobility | 0.05 | 0.07 | 1.36 |
| mitigation/control | 0.10 | 0.02 | 0.22 |
| other | 0.10 | 0.01 | 0.07 |

### Walk

| term | reference | ours (median) | ratio |
|---|---|---|---|
| tank speed median yd/s | 9.46 | 10.5 | 1.11 |
| gather length s (begin to stand) | 19.7 | 29.3 | 1.49 |
| first damage to stand s | - | 22.1 | - |
| tank health % at the stand | - | 97.3 | - |

### Casts per second by spell

| spell | category | reference /s | ours /s | ours per party |
|---|---|---|---|---|
| Blood Boil | tag/damage | 0.10 | 0.17 | 5.07 |
| Death's Caress | tag/damage | 0.10 | 0.13 | 3.64 |
| Death Grip | tag/damage | 0.10 | 0.04 | 1.14 |
| Heart Strike | tag/damage | 0.05 | 0.09 | 2.57 |
| Dark Command | tag/damage | 0.05 | 0.08 | 2.21 |
| Death and Decay | tag/damage | 0.05 | 0.07 | 2.00 |
| Death's Advance | mobility | 0.05 | 0.07 | 2.00 |
| Death Strike | tag/damage | 0.05 | 0.07 | 1.93 |
| Marrowrend | tag/damage | 0.05 | 0.02 | 0.64 |
| Mind Freeze | mitigation/control | 0.05 | 0.02 | 0.64 |
| Liquid Luster | other | 0.05 | 0.00 | 0.00 |
| Raise Dead | other | 0.05 | 0.00 | 0.00 |
| Vampiric Blood | mitigation/control | 0.05 | 0.00 | 0.00 |
| Stoneform | other | 0.00 | 0.01 | 0.21 |
| Vampiric Strike | tag/damage | 0.00 | 0.01 | 0.21 |

### Reference cast timeline (s of the log's clock)

| t | spell | category |
|---|---|---|
| 15.1 | Death's Caress | tag/damage |
| 16.2 | Death Grip | tag/damage |
| 16.7 | Death's Advance | mobility |
| 19.0 | Dark Command | tag/damage |
| 19.6 | Death Grip | tag/damage |
| 20.2 | Marrowrend | tag/damage |
| 21.2 | Heart Strike | tag/damage |
| 23.2 | Death Strike | tag/damage |
| 23.5 | Mind Freeze | mitigation/control |
| 24.1 | Blood Boil | tag/damage |
| 25.8 | Death's Caress | tag/damage |
| 26.2 | Liquid Luster | other |
| 27.2 | Death and Decay | tag/damage |
| 28.1 | Blood Boil | tag/damage |
| 29.3 | Raise Dead | other |
| 29.8 | Vampiric Blood | mitigation/control |
| 31.4 | Death Grip | tag/damage |
| 32.3 | Death and Decay | tag/damage |
| 32.8 | Dark Command | tag/damage |


## The tank's movement against its facing, and the pack around it, per 0.5 s

- source: reference VqtQ1w4mBkYLD68A#29 DeathKnight-Blood: positions (x, y yards; facing radians) of the tank and of every NPC actor, nearest sample within 0.6 s; gather 1: begin 11.3 s, stand 31 s (detected); window 28-60 s
- source: speed and direction from the tank's samples at t-0.5 and t+0.5 (span 0.3-2 s); a dash is a gap: a span outside that, a speed over 30 yd/s (a Roll or a jump between samples), no facing; direction (0 forward, +-90 strafe, 180 back) only above 1 yd/s; forward under 45 deg, back over 135; creatures alive within 30 yd; close = within 8 yd; behind = close and over 90 deg off facing; spread = mean distance to the centroid; centroid angle off facing
- source: ours 34b9a6dc28bd2db0: member_sample (the tank) and creature_sample (each creature in combat with the party); 14 parties
- headline: walk median yd/s **8.50**; stand: s to 90% within 8 **7.80**; spread +0/+4/+8 s **-/11.5/2.83**; ours: walk median yd/s **10.0**; ours: s to 90% within 8 **6.45**; ours: spread +0/+4/+8 s **6.11/3.89/2.92**

### Tank and pack per 0.5 s (seconds of the log's clock; - = no sample or a jump)

| t | phase | yd/s | dir deg | within 30 | within 8 | behind | spread | centroid yd | centroid deg |
|---|---|---|---|---|---|---|---|---|---|
| 14.8 | walk | - | - | 0 | 0 | 0 | - | - | - |
| 15.3 | walk | 7.82 | -19 | 1 | 0 | 0 | 0.00 | 28.8 | -19 |
| 15.8 | walk | 7.82 | -13 | 1 | 0 | 0 | 0.00 | 19.9 | -13 |
| 16.3 | walk | 5.83 | 132 | 1 | 0 | 0 | 0.00 | 19.9 | -13 |
| 16.8 | walk | 5.83 | -4 | 1 | 0 | 0 | 0.00 | 13.8 | -156 |
| 17.3 | walk | - | - | 1 | 0 | 0 | 0.00 | 10.9 | -153 |
| 18.8 | walk | - | - | 1 | 0 | 0 | 0.00 | 20.6 | -175 |
| 19.3 | walk | 11.2 | 0 | 1 | 0 | 0 | 0.00 | 20.6 | -175 |
| 19.8 | walk | 8.50 | 1 | 2 | 1 | 0 | 11.5 | 8.89 | -172 |
| 20.3 | walk | 6.74 | -149 | 2 | 1 | 0 | 11.5 | 11.8 | 96 |
| 20.8 | walk | 9.80 | -177 | 2 | 1 | 0 | 8.65 | 10.8 | 52 |
| 21.3 | walk | - | - | 2 | 1 | 0 | 8.63 | 10.8 | 39 |
| 22.8 | walk | - | - | 3 | 1 | 0 | 9.68 | 9.23 | -157 |
| 23.3 | walk | 11.5 | 0 | 3 | 1 | 0 | 7.27 | 6.01 | -151 |
| 23.8 | walk | 11.2 | 82 | 4 | 1 | 1 | 9.45 | 3.91 | -52 |
| 24.3 | walk | 11.0 | 24 | 4 | 2 | 1 | 8.18 | 8.21 | -140 |
| 25.3 | walk | 10.1 | 68 | 4 | 0 | 0 | 6.20 | 17.5 | -127 |
| 25.8 | walk | 4.19 | -163 | 4 | 0 | 0 | 6.56 | 15.3 | -127 |
| 26.3 | walk | 7.05 | -89 | 4 | 2 | 0 | 6.81 | 10.4 | -24 |
| 26.8 | walk | 11.5 | -49 | 7 | 2 | 0 | 10.7 | 10.4 | 7 |
| 27.3 | walk | 11.4 | -48 | 7 | 2 | 0 | 9.55 | 8.17 | 25 |
| 27.8 | walk | 11.2 | -21 | 8 | 2 | 0 | 7.48 | 9.38 | 115 |
| 28.3 | walk | 11.0 | -61 | 8 | 2 | 0 | 6.93 | 9.12 | 125 |
| 28.8 | walk | 9.21 | -44 | 8 | 2 | 2 | 5.64 | 11.5 | 143 |
| 29.3 | walk | 7.78 | 126 | 8 | 0 | 0 | 5.14 | 15.7 | -40 |
| 29.8 | walk | 7.65 | 34 | 8 | 0 | 0 | 5.01 | 17.6 | -117 |
| 30.3 | walk | 7.63 | 15 | 8 | 0 | 0 | 4.07 | 21.9 | -142 |
| 30.8 | walk | 7.90 | 2 | 8 | 0 | 0 | 3.86 | 20.9 | -142 |
| 31.3 | stand | 7.06 | 21 | 8 | 0 | 0 | 3.74 | 24.4 | -149 |
| 31.8 | stand | 7.87 | 3 | 12 | 0 | 0 | 22.5 | 5.42 | 153 |
| 32.3 | stand | 7.63 | -10 | 11 | 0 | 0 | 21.1 | 5.54 | 159 |
| 32.8 | stand | 7.47 | -25 | 11 | 0 | 0 | 18.9 | 7.57 | 158 |
| 33.3 | stand | 5.63 | 11 | 11 | 1 | 0 | 17.5 | 9.14 | 157 |
| 33.8 | stand | 5.01 | 88 | 14 | 4 | 1 | 14.7 | 9.91 | -141 |
| 34.3 | stand | 3.25 | 163 | 15 | 4 | 0 | 13.6 | 10.2 | -108 |
| 34.8 | stand | 2.33 | -167 | 16 | 5 | 0 | 11.5 | 8.90 | -104 |
| 35.3 | stand | 0.66 | - | 16 | 5 | 1 | 9.70 | 6.83 | -77 |
| 35.8 | stand | 0.14 | - | 18 | 10 | 3 | 9.11 | 7.19 | -74 |
| 36.3 | stand | 0.62 | - | 18 | 10 | 3 | 7.92 | 5.89 | -74 |
| 36.8 | stand | 0.71 | - | 17 | 13 | 2 | 4.86 | 3.35 | -55 |
| 37.3 | stand | 0.57 | - | 17 | 14 | 3 | 4.34 | 3.10 | -53 |
| 37.8 | stand | 1.33 | -93 | 18 | 16 | 5 | 3.77 | 1.67 | -48 |
| 38.3 | stand | 1.31 | -158 | 18 | 16 | 5 | 3.40 | 1.18 | -59 |
| 38.8 | stand | 2.50 | 176 | 18 | 18 | 4 | 2.83 | 1.64 | -30 |
| 39.3 | stand | 5.63 | 111 | 18 | 18 | 2 | 2.49 | 2.52 | -28 |
| 39.8 | stand | 7.76 | 93 | 18 | 15 | 2 | 2.15 | 6.52 | -76 |
| 40.3 | stand | 4.14 | 97 | 18 | 14 | 3 | 3.10 | 5.23 | -75 |
| 40.8 | stand | 2.67 | 102 | 19 | 15 | 2 | 3.63 | 6.00 | -81 |
| 41.3 | stand | 1.18 | -179 | 19 | 16 | 0 | 2.69 | 4.76 | -63 |
| 41.8 | stand | 0.61 | - | 19 | 17 | 0 | 2.21 | 4.45 | -52 |
| 42.3 | stand | 0.41 | - | 19 | 17 | 0 | 1.80 | 3.90 | -47 |
| 42.8 | stand | 0.46 | - | 19 | 19 | 0 | 1.55 | 3.92 | -35 |
| 43.3 | stand | 0.00 | - | 19 | 19 | 0 | 0.64 | 4.32 | -31 |
| 43.8 | stand | 0.00 | - | 19 | 19 | 0 | 1.20 | 4.13 | -26 |
| 44.3 | stand | 0.00 | - | 19 | 19 | 1 | 2.12 | 3.61 | -29 |
| 44.8 | stand | 0.54 | - | 19 | 19 | 1 | 2.38 | 3.41 | -24 |
| 45.3 | stand | 0.59 | - | 19 | 19 | 1 | 2.51 | 3.82 | -25 |
| 45.8 | stand | 0.64 | - | 19 | 19 | 1 | 2.50 | 3.77 | -25 |
| 46.3 | stand | 1.65 | 103 | 19 | 19 | 1 | 2.48 | 4.39 | -45 |
| 46.8 | stand | 0.85 | - | 19 | 19 | 1 | 2.47 | 4.78 | -39 |
| 47.3 | stand | 0.17 | - | 18 | 18 | 1 | 2.31 | 4.44 | -35 |
| 47.8 | stand | 0.00 | - | 17 | 17 | 1 | 2.12 | 4.09 | -37 |
| 48.3 | stand | 1.63 | -83 | 17 | 17 | 1 | 2.18 | 3.50 | -29 |
| 48.8 | stand | 5.55 | -91 | 17 | 17 | 1 | 2.10 | 2.73 | -18 |
| 49.3 | stand | 6.58 | -108 | 16 | 15 | 0 | 2.00 | 3.61 | 35 |
| 49.8 | stand | 4.10 | -121 | 14 | 13 | 0 | 2.29 | 3.89 | 49 |
| 50.3 | stand | 3.99 | 179 | 14 | 13 | 1 | 2.52 | 4.89 | 4 |
| 50.8 | stand | 3.87 | -169 | 14 | 12 | 0 | 2.19 | 5.78 | 12 |
| 51.3 | stand | 2.63 | -170 | 14 | 14 | 0 | 1.50 | 5.51 | 15 |
| 51.8 | stand | 1.64 | -180 | 14 | 12 | 0 | 1.46 | 5.76 | 9 |
| 52.3 | stand | 0.37 | - | 14 | 13 | 0 | 1.65 | 4.48 | 2 |
| 52.8 | stand | 0.00 | - | 14 | 13 | 0 | 1.73 | 4.12 | 1 |
| 53.3 | stand | 0.79 | - | 14 | 14 | 0 | 1.32 | 3.86 | 3 |
| 53.8 | stand | 3.28 | -106 | 14 | 14 | 0 | 1.20 | 4.29 | 3 |
| 54.3 | stand | 2.65 | -140 | 14 | 14 | 0 | 1.12 | 5.64 | 0 |
| 54.8 | stand | 1.11 | -180 | 14 | 14 | 0 | 1.13 | 5.20 | 0 |
| 55.3 | stand | 2.32 | 180 | 14 | 13 | 0 | 1.15 | 5.72 | 0 |
| 55.8 | stand | 1.30 | 179 | 14 | 14 | 0 | 0.89 | 5.77 | 0 |
| 56.3 | stand | 0.04 | - | 14 | 14 | 0 | 0.87 | 4.72 | 0 |
| 56.8 | stand | 0.00 | - | 14 | 14 | 0 | 0.90 | 4.31 | 1 |
| 57.3 | stand | 0.00 | - | 14 | 14 | 0 | 0.92 | 4.15 | 4 |
| 57.8 | stand | 0.47 | - | 14 | 14 | 0 | 1.10 | 4.07 | 8 |
| 58.3 | stand | 0.50 | - | 14 | 14 | 0 | 1.17 | 4.29 | 8 |
| 58.8 | stand | 0.00 | - | 14 | 14 | 0 | 1.37 | 4.20 | 10 |
| 59.3 | stand | 0.61 | - | 14 | 14 | 1 | 2.31 | 3.23 | 6 |
| 59.8 | stand | 1.04 | -130 | 14 | 13 | 0 | 2.64 | 3.32 | 4 |

### Per phase (the stand at 31 s)

| phase | samples | median yd/s | moving | forward % | strafe % | back % | mean behind | pack within 30 | s to 90% within 8 |
|---|---|---|---|---|---|---|---|---|---|
| walk | 28 | 8.50 | 23 | 52 | 35 | 13 | 0.14 | - | - |
| stand | 58 | 1.14 | 31 | 16 | 42 | 42 | 0.83 | 19 | 7.80 |

### Pack spread (yd) after the stand

| +0 s | +4 s | +8 s |
|---|---|---|
| - | 11.5 | 2.83 |

### Ours per phase

| party | phase | samples | median yd/s | moving | forward % | strafe % | back % | mean behind | pack within 30 | s to 90% within 8 |
|---|---|---|---|---|---|---|---|---|---|---|
| 34b9a6dc28bd2db0 run 3 ye | walk | 54 | 9.81 | 54 | 63 | 11 | 26 | 0.37 | - | - |
| 34b9a6dc28bd2db0 run 3 ye | stand | 59 | 1.64 | 37 | 16 | 62 | 22 | 1.59 | 19 | 8.22 |
| 34b9a6dc28bd2db0 run 3 yc | walk | 53 | 10.1 | 53 | 72 | 6 | 23 | 0.34 | - | - |
| 34b9a6dc28bd2db0 run 3 yc | stand | 59 | 1.77 | 41 | 17 | 71 | 12 | 1.08 | 19 | - |
| 34b9a6dc28bd2db0 run 3 yf | walk | 64 | 9.89 | 63 | 65 | 27 | 8 | 0.20 | - | - |
| 34b9a6dc28bd2db0 run 3 yf | stand | 59 | 1.63 | 34 | 12 | 59 | 29 | 0.46 | 18 | - |
| 34b9a6dc28bd2db0 run 3 yi | walk | 62 | 10.2 | 62 | 77 | 13 | 10 | 0.98 | - | - |
| 34b9a6dc28bd2db0 run 3 yi | stand | 58 | 1.80 | 48 | 4 | 42 | 54 | 1.02 | 18 | 8.46 |
| 34b9a6dc28bd2db0 run 3 yj | walk | 53 | 10.0 | 53 | 74 | 6 | 21 | 0.43 | - | - |
| 34b9a6dc28bd2db0 run 3 yj | stand | 58 | 1.83 | 44 | 5 | 41 | 55 | 1.24 | 19 | - |
| 34b9a6dc28bd2db0 run 3 yh | walk | 61 | 10.2 | 61 | 80 | 5 | 15 | 0.92 | - | - |
| 34b9a6dc28bd2db0 run 3 yh | stand | 58 | 1.78 | 38 | 16 | 66 | 18 | 2.57 | 18 | - |
| 34b9a6dc28bd2db0 run 3 ya | walk | 64 | 9.71 | 61 | 61 | 23 | 16 | 0.48 | - | - |
| 34b9a6dc28bd2db0 run 3 ya | stand | 58 | 1.68 | 37 | 16 | 62 | 22 | 1.48 | 19 | 4.37 |
| 34b9a6dc28bd2db0 run 3 yb | walk | 55 | 10.1 | 55 | 67 | 15 | 18 | 0.20 | - | - |
| 34b9a6dc28bd2db0 run 3 yb | stand | 59 | 1.85 | 47 | 13 | 70 | 17 | 0.86 | 19 | - |
| 34b9a6dc28bd2db0 run 3 yd | walk | 56 | 10.0 | 56 | 73 | 9 | 18 | 0.32 | - | - |
| 34b9a6dc28bd2db0 run 3 yd | stand | 58 | 1.77 | 36 | 0 | 69 | 31 | 0.79 | 19 | - |
| 34b9a6dc28bd2db0 run 3 yg | walk | 61 | 10.1 | 61 | 72 | 18 | 10 | 0.98 | - | - |
| 34b9a6dc28bd2db0 run 3 yg | stand | 58 | 1.84 | 47 | 9 | 55 | 36 | 1.93 | 19 | - |
| 34b9a6dc28bd2db0 run 3 yk | walk | 65 | 9.41 | 65 | 57 | 11 | 32 | 0.89 | - | - |
| 34b9a6dc28bd2db0 run 3 yk | stand | 58 | 1.65 | 35 | 14 | 63 | 23 | 0.71 | 18 | 4.99 |
| 34b9a6dc28bd2db0 run 3 yl | walk | 59 | 9.48 | 59 | 61 | 15 | 24 | 0.51 | - | - |
| 34b9a6dc28bd2db0 run 3 yl | stand | 59 | 1.83 | 48 | 4 | 77 | 19 | 0.86 | 19 | - |
| 34b9a6dc28bd2db0 run 3 ym | walk | 59 | 9.84 | 59 | 71 | 17 | 12 | 0.69 | - | - |
| 34b9a6dc28bd2db0 run 3 ym | stand | 58 | 0.55 | 28 | 11 | 54 | 36 | 2.00 | 19 | 6.45 |
| 34b9a6dc28bd2db0 run 3 yn | walk | 55 | 10.2 | 55 | 65 | 11 | 24 | 0.22 | - | - |
| 34b9a6dc28bd2db0 run 3 yn | stand | 58 | 0.00 | 20 | 0 | 75 | 25 | 0.33 | 18 | - |

### Ours: pack spread (yd) after the stand, median of the parties

| +0 s | +4 s | +8 s |
|---|---|---|
| 6.11 | 3.89 | 2.92 |


## Enemy casts begun, interrupted, stopped and completed per caster

- source: reference VqtQ1w4mBkYLD68A#29: Casts/Enemies (begincast, cast) and Interrupts/Friendlies, seconds 0-1473
- source: ours 34b9a6dc28bd2db0: Combat.timeline.enemy_cast_begin / enemy_cast of the party's instance, the members' Combat.rotation.interrupt_outcome; 14 parties, run
- source: completed = a cast with a begincast of the same unit within 15 s before; stopped = begun - interrupted - completed
- headline: interrupted share ref **0.35**; interrupted share ours **0.28**

### Per caster: reference counts, ours per party

| caster (entry) | ref begun | ref interrupted | ref completed | ref stopped | ref int share | ours begun | ours interrupted | ours completed | ours stopped | ours int share | ours kicks on no cast |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Bonded Beasttamer (245145) | 77 | 0 | 65 | 12 | 0.00 | 114.3 | 0.00 | 101.2 | 13.1 | 0.00 | 0.14 |
| Earthwhisper Tender (241814) | 47 | 43 | 1 | 3 | 0.91 | 75.1 | 49.4 | 7.21 | 18.6 | 0.66 | 0.00 |
| Frigid Mauler (241872) | 33 | 24 | 1 | 8 | 0.73 | 28.3 | 23.9 | 0.14 | 4.21 | 0.85 | 0.00 |
| Stormbound Mystic (245139) | 26 | 18 | 2 | 6 | 0.69 | 32.0 | 22.9 | 2.57 | 6.57 | 0.71 | 0.00 |
| Loa Speaker Nanea (244889) | 20 | 10 | 10 | 0 | 0.50 | 19.6 | 9.93 | 9.14 | 0.50 | 0.51 | 0.00 |
| Nalorakk (246404) | 18 | 0 | 17 | 1 | 0.00 | 19.3 | 0.00 | 18.9 | 0.43 | 0.00 | 0.00 |
| Echo of Nalorakk (247301) | 0 | 0 | 0 | 0 | - | 37.3 | 0.00 | 36.9 | 0.43 | 0.00 | 0.00 |
| Grizzled Warbringer (245146) | 14 | 0 | 14 | 0 | 0.00 | 17.2 | 0.00 | 16.6 | 0.57 | 0.00 | 0.00 |
| Fractured Shivercore (244759) | 17 | 9 | 6 | 2 | 0.53 | 11.9 | 9.57 | 0.00 | 2.29 | 0.81 | 0.00 |
| The Hoardmonger (241812) | 13 | 0 | 13 | 0 | 0.00 | 14.8 | 0.00 | 14.6 | 0.21 | 0.00 | 0.00 |
| Sentinel of Winter (244100) | 12 | 0 | 12 | 0 | 0.00 | 13.9 | 0.00 | 13.4 | 0.43 | 0.00 | 0.00 |
| Avatar of Determination (241869) | 11 | 0 | 11 | 0 | 0.00 | 12.7 | 0.00 | 12.4 | 0.29 | 0.00 | 0.00 |
| Spirit of Hunger (245855) | 6 | 0 | 6 | 0 | 0.00 | 8.50 | 0.00 | 8.29 | 0.21 | 0.00 | 0.00 |
| Starvation Effigy (245567) | 5 | 0 | 2 | 3 | 0.00 | 5.93 | 0.00 | 1.93 | 4.00 | 0.00 | 0.00 |
| Keen-Eyed Striker (245752) | 1 | 0 | 1 | 0 | 0.00 | 1.00 | 0.00 | 1.00 | 0.00 | 0.00 | 0.00 |
| The Winter Squall (250478) | 1 | 0 | 1 | 0 | 0.00 | 1.00 | 0.00 | 1.00 | 0.00 | 0.00 | 0.00 |


## Every ability's casts per minute per spec, reference against ours

- source: reference VqtQ1w4mBkYLD68A#29: Casts/Friendlies (type cast, the same ability within 250 ms once), seconds 0-1473
- source: ours 34b9a6dc28bd2db0: rotation, heal, cooldown, kick, item, lust, chain and walk casts (the same spell within 0.35 s once); 14 parties, run
- source: cpm = casts per minute of the window; never cast = the reference casts it and ours never does; abilities of the same name merge; hits = its damage events a minute; triggered = the log's casts hold those a talent triggers, the hits compare
- headline: abilities the reference casts and ours never does **43**

### DeathKnight-Blood: casts per minute (reference 24.5 min; ours 426.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | ref hits | ours hits | flag |
|---|---|---|---|---|---|---|---|
| 49998 | Death Strike | 15.7 | 12.6 | 0.80 | 34.8 | 27.6 |  |
| 206930 | Heart Strike | 10.5 | 10.0 | 0.95 | 28.4 | 31.8 |  |
| 50842 | Blood Boil | 9.08 | 9.04 | 0.99 | 83.5 | 67.1 |  |
| 433895 | Vampiric Strike | 8.88 | 6.86 | 0.77 | 26.4 | 21.1 |  |
| 434144 | Infliction of Sorrow | 8.47 | 0.00 | 0.00 | 21.3 | 20.5 | triggered |
| 43265 | Death and Decay | 2.97 | 3.68 | 1.24 | 201.7 | 183.7 |  |
| 195182 | Marrowrend | 3.87 | 2.34 | 0.61 | 3.87 | 2.34 |  |
| 195292 | Death's Caress | 0.77 | 1.87 | 2.42 | 0.77 | 1.97 |  |
| 47528 | Mind Freeze | 1.10 | 1.16 | 1.06 | 0.00 | 0.00 |  |
| 48265 | Death's Advance | 0.98 | 0.68 | 0.69 | 0.00 | 0.00 |  |
| 55233 | Vampiric Blood | 1.34 | 0.23 | 0.17 | 0.00 | 0.00 |  |
| 49576 | Death Grip | 0.77 | 0.63 | 0.81 | 0.08 | 0.00 |  |
| 56222 | Dark Command | 0.41 | 0.84 | 2.06 | 0.00 | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.53 | 0.51 | 0.96 | 0.00 | 0.00 |  |
| 49028 | Dancing Rune Weapon | 0.53 | 0.41 | 0.77 | 0.00 | 0.00 |  |
| 49039 | Lichborne | 0.33 | 0.44 | 1.34 | 0.00 | 0.00 |  |
| 48707 | Anti-Magic Shell | 0.45 | 0.25 | 0.56 | 0.00 | 0.00 |  |
| 46585 | Raise Dead | 0.33 | 0.35 | 1.08 | 0.00 | 0.00 |  |
| 1295132 | Liquid Luster | 0.16 | 0.20 | 1.21 | 0.00 | 0.00 |  |
| 108199 | Gorefiend's Grasp | 0.20 | 0.07 | 0.32 | 0.29 | 0.00 |  |
| 1261781 | Defensive Stance | 0.24 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1235841 | Snowdrift | 0.24 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 20594 | Stoneform | 0.00 | 0.21 | - | 0.00 | 0.00 | ours-only |
| 48792 | Icebound Fortitude | 0.16 | 0.02 | 0.12 | 0.00 | 0.00 |  |
| 1233904 | Sheltered | 0.16 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 212552 | Wraith Walk | 0.16 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 48743 | Death Pact | 0.00 | 0.16 | - | 0.00 | 0.00 | ours-only |
| 61999 | Raise Ally | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 51052 | Anti-Magic Zone | 0.00 | 0.11 | - | 0.00 | 0.00 | ours-only |
| 1252825 | Harsh Winds | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1295247 | Concentrated Silvermoon Health Potio | 0.04 | 0.03 | 0.69 | 0.00 | 0.00 |  |
| 1271714 | Decipher Runes | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 58984 | Shadowmeld | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1231411 | Recuperate | 0.00 | 0.02 | - | 0.00 | 0.00 | ours-only |

### Paladin-Holy: casts per minute (reference 24.5 min; ours 426.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | ref hits | ours hits | flag |
|---|---|---|---|---|---|---|---|
| 415091 | Shield of the Righteous | 8.84 | 10.5 | 1.18 | 39.1 | 41.0 |  |
| 20473 | Holy Shock | 5.34 | 6.88 | 1.29 | 3.75 | 5.24 |  |
| 19750 | Flash of Light | 6.56 | 5.29 | 0.81 | 0.00 | 0.00 |  |
| 275773 | Judgment | 5.50 | 5.62 | 1.02 | 5.50 | 5.60 |  |
| 85673 | Word of Glory | 2.81 | 4.48 | 1.60 | 0.00 | 0.00 |  |
| 82326 | Holy Light | 2.36 | 2.58 | 1.09 | 0.00 | 0.00 |  |
| 1241413 | Hammer of Wrath | 1.67 | 1.60 | 0.96 | 1.67 | 1.60 |  |
| 190784 | Divine Steed | 0.94 | 1.24 | 1.33 | 0.00 | 0.00 |  |
| 432459 | Holy Bulwark | 1.02 | 0.98 | 0.96 | 0.00 | 0.00 |  |
| 432472 | Sacred Weapon | 0.94 | 0.97 | 1.04 | 57.5 | 78.6 |  |
| 31884 | Avenging Wrath | 0.53 | 0.53 | 1.01 | 0.00 | 0.00 |  |
| 4987 | Cleanse | 0.81 | 0.21 | 0.26 | 0.00 | 0.00 |  |
| 1291894 | Soulcoiler Ritual Vessel | 0.29 | 0.44 | 1.53 | 0.00 | 0.00 |  |
| 31821 | Aura Mastery | 0.16 | 0.28 | 1.73 | 0.00 | 0.00 |  |
| 498 | Divine Protection | 0.33 | 0.09 | 0.27 | 0.00 | 0.00 |  |
| 1044 | Blessing of Freedom | 0.33 | 0.00 | 0.01 | 0.00 | 0.00 |  |
| 853 | Hammer of Justice | 0.16 | 0.10 | 0.59 | 0.00 | 0.00 |  |
| 1261781 | Defensive Stance | 0.24 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1239490 | Placing Offering | 0.24 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1295132 | Liquid Luster | 0.20 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1022 | Blessing of Protection | 0.08 | 0.11 | 1.29 | 0.00 | 0.00 |  |
| 1236616 | Light's Potential | 0.00 | 0.16 | - | 0.00 | 0.00 | ours-only |
| 1233904 | Sheltered | 0.16 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1235841 | Snowdrift | 0.16 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 6940 | Blessing of Sacrifice | 0.12 | 0.02 | 0.15 | 0.00 | 0.00 |  |
| 156910 | Beacon of Faith | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 642 | Divine Shield | 0.08 | 0.03 | 0.35 | 0.00 | 0.00 |  |
| 20594 | Stoneform | 0.00 | 0.11 | - | 0.00 | 0.00 | ours-only |
| 633 | Lay on Hands | 0.08 | 0.00 | 0.03 | 0.00 | 0.00 |  |
| 1271538 | Burn Incense | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1252825 | Harsh Winds | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1291791 | Drink | 0.00 | 0.07 | - | 0.00 | 0.00 | ours-only |
| 1295247 | Concentrated Silvermoon Health Potio | 0.00 | 0.05 | - | 0.00 | 0.00 | ours-only |
| 53563 | Beacon of Light | 0.04 | 0.00 | 0.12 | 0.00 | 0.00 |  |
| 1250701 | Primal Awakening | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1231411 | Recuperate | 0.00 | 0.00 | - | 0.00 | 0.00 | ours-only |
| 1264426 | Void-Touched | 0.00 | 0.00 | - | 0.00 | 0.00 | ours-only |

### Rogue-Subtlety: casts per minute (reference 24.5 min; ours 426.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | ref hits | ours hits | flag |
|---|---|---|---|---|---|---|---|
| 197835 | Shuriken Storm | 8.23 | 7.15 | 0.87 | 71.4 | 60.0 |  |
| 319175 | Black Powder | 8.88 | 6.08 | 0.69 | 81.4 | 53.1 |  |
| 196819 | Eviscerate | 6.84 | 7.05 | 1.03 | 6.84 | 7.05 |  |
| 53 | Backstab | 5.13 | 6.59 | 1.28 | 6.97 | 9.25 |  |
| 185438 | Shadowstrike | 3.58 | 2.36 | 0.66 | 4.97 | 3.41 |  |
| 441776 | Coup de Grace | 2.40 | 2.56 | 1.07 | 0.00 | 0.00 |  |
| 185313 | Shadow Dance | 2.65 | 2.30 | 0.87 | 0.00 | 0.00 |  |
| 282449 | Secret Technique | 2.16 | 2.16 | 1.00 | 36.6 | 31.7 |  |
| 36554 | Shadowstep | 0.90 | 1.25 | 1.40 | 0.00 | 0.00 |  |
| 1966 | Feint | 1.75 | 0.29 | 0.16 | 0.00 | 0.00 |  |
| 426591 | Goremaw's Bite | 0.98 | 0.96 | 0.98 | 19.8 | 17.0 |  |
| 1766 | Kick | 0.86 | 0.69 | 0.81 | 0.00 | 0.00 |  |
| 2983 | Sprint | 0.53 | 0.77 | 1.45 | 0.00 | 0.00 |  |
| 114014 | Shuriken Toss | 0.00 | 1.27 | - | 0.00 | 1.47 | ours-only |
| 121471 | Shadow Blades | 0.53 | 0.51 | 0.96 | 184.6 | 112.6 |  |
| 1224098 | Tricks of the Trade | 0.20 | 0.82 | 4.03 | 0.00 | 0.00 |  |
| 1297761 | Voracious Heart of Ula'tek | 0.53 | 0.48 | 0.92 | 0.00 | 0.00 |  |
| 5938 | Shiv | 0.24 | 0.58 | 2.36 | 0.24 | 0.58 |  |
| 185311 | Crimson Vial | 0.29 | 0.23 | 0.81 | 0.00 | 0.00 |  |
| 1784 | Stealth | 0.45 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 31224 | Cloak of Shadows | 0.16 | 0.16 | 0.96 | 0.00 | 0.00 |  |
| 1856 | Vanish | 0.12 | 0.13 | 1.09 | 0.00 | 0.00 |  |
| 1261781 | Defensive Stance | 0.24 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 6770 | Sap | 0.24 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1235841 | Snowdrift | 0.24 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1236616 | Light's Potential | 0.20 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1233904 | Sheltered | 0.20 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 2094 | Blind | 0.08 | 0.09 | 1.15 | 0.08 | 0.00 |  |
| 5277 | Evasion | 0.16 | 0.01 | 0.07 | 0.00 | 0.00 |  |
| 1236994 | Potion of Recklessness | 0.00 | 0.15 | - | 0.00 | 0.00 | ours-only |
| 315496 | Slice and Dice | 0.00 | 0.14 | - | 0.00 | 0.00 | ours-only |
| 20594 | Stoneform | 0.00 | 0.13 | - | 0.00 | 0.00 | ours-only |
| 1252825 | Harsh Winds | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 408 | Kidney Shot | 0.04 | 0.04 | 1.09 | 0.00 | 0.00 |  |
| 1250701 | Primal Awakening | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 114018 | Shroud of Concealment | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1295247 | Concentrated Silvermoon Health Potio | 0.04 | 0.02 | 0.40 | 0.00 | 0.00 |  |
| 1725 | Distract | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1239001 | Gather Berries | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1295132 | Liquid Luster | 0.00 | 0.03 | - | 0.00 | 0.00 | ours-only |
| 1231411 | Recuperate | 0.00 | 0.01 | - | 0.00 | 0.00 | ours-only |

### Shaman-Elemental: casts per minute (reference 24.5 min; ours 426.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | ref hits | ours hits | flag |
|---|---|---|---|---|---|---|---|
| 51505 | Lava Burst | 8.15 | 8.27 | 1.02 | 22.1 | 20.4 |  |
| 188443 | Chain Lightning | 7.33 | 6.73 | 0.92 | 33.0 | 29.0 |  |
| 470057 | Voltaic Blaze | 4.73 | 5.11 | 1.08 | 17.6 | 17.4 |  |
| 61882 | Earthquake | 4.52 | 5.29 | 1.17 | 278.8 | 280.6 |  |
| 188196 | Lightning Bolt | 4.20 | 4.22 | 1.01 | 4.24 | 4.21 |  |
| 117014 | Elemental Blast | 4.03 | 3.14 | 0.78 | 4.03 | 3.13 |  |
| 443454 | Ancestral Swiftness | 1.43 | 1.42 | 1.00 | 0.00 | 0.00 |  |
| 57994 | Wind Shear | 1.38 | 1.00 | 0.72 | 0.00 | 0.00 |  |
| 191634 | Stormkeeper | 1.10 | 1.13 | 1.03 | 0.00 | 0.00 |  |
| 2645 | Ghost Wolf | 0.98 | 0.72 | 0.74 | 0.00 | 0.00 |  |
| 79206 | Spiritwalker's Grace | 0.45 | 0.61 | 1.36 | 0.00 | 0.00 |  |
| 58875 | Spirit Walk | 0.37 | 0.68 | 1.87 | 0.00 | 0.00 |  |
| 114050 | Ascendance | 0.49 | 0.43 | 0.89 | 0.00 | 0.00 |  |
| 1250533 | Freightrunner's Flask | 0.49 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1236616 | Light's Potential | 0.16 | 0.19 | 1.19 | 0.00 | 0.00 |  |
| 108271 | Astral Shift | 0.29 | 0.05 | 0.16 | 0.00 | 0.00 |  |
| 196840 | Frost Shock | 0.29 | 0.00 | 0.00 | 0.29 | 0.00 | never cast |
| 192058 | Capacitor Totem | 0.04 | 0.22 | 5.35 | 0.00 | 0.00 |  |
| 1261781 | Defensive Stance | 0.24 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 32182 | Heroism | 0.12 | 0.10 | 0.81 | 0.00 | 0.00 |  |
| 192077 | Wind Rush Totem | 0.20 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 20594 | Stoneform | 0.00 | 0.17 | - | 0.00 | 0.00 | ours-only |
| 462854 | Skyfury | 0.16 | 0.01 | 0.06 | 0.00 | 0.00 |  |
| 1235841 | Snowdrift | 0.16 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1295247 | Concentrated Silvermoon Health Potio | 0.04 | 0.05 | 1.32 | 0.00 | 0.00 |  |
| 1252825 | Harsh Winds | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 370 | Purge | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1233904 | Sheltered | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 383013 | Poison Cleansing Totem | 0.04 | 0.04 | 0.98 | 0.00 | 0.00 |  |
| 51886 | Cleanse Spirit | 0.00 | 0.05 | - | 0.00 | 0.00 | ours-only |
| 198103 | Earth Elemental | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 192106 | Lightning Shield | 0.04 | 0.00 | 0.00 | 0.08 | 0.54 | triggered |
| 1250701 | Primal Awakening | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1231411 | Recuperate | 0.00 | 0.03 | - | 0.00 | 0.00 | ours-only |
| 1264426 | Void-Touched | 0.00 | 0.00 | - | 0.00 | 0.00 | ours-only |

### Warrior-Arms: casts per minute (reference 24.5 min; ours 426.9 party-min)

| spell | ability | ref cpm | ours cpm | ratio | ref hits | ours hits | flag |
|---|---|---|---|---|---|---|---|
| 281000 | Execute | 11.1 | 8.79 | 0.79 | 16.7 | 13.1 |  |
| 12294 | Mortal Strike | 13.9 | 4.36 | 0.31 | 16.5 | 12.2 | triggered |
| 7384 | Overpower | 6.56 | 6.09 | 0.93 | 9.61 | 9.48 |  |
| 845 | Cleave | 5.95 | 6.57 | 1.10 | 46.4 | 40.0 |  |
| 1269383 | Heroic Strike | 2.16 | 2.45 | 1.14 | 7.86 | 6.04 |  |
| 446035 | Bladestorm | 1.71 | 1.25 | 0.73 | 102.6 | 83.1 |  |
| 167105 | Colossus Smash | 1.51 | 1.21 | 0.80 | 8.68 | 6.27 |  |
| 126664 | Charge | 0.94 | 1.49 | 1.60 | 1.75 | 1.45 |  |
| 1261781 | Defensive Stance | 0.33 | 2.06 | 6.31 | 0.00 | 0.00 |  |
| 6552 | Pummel | 1.51 | 0.84 | 0.55 | 0.00 | 0.00 |  |
| 260708 | Sweeping Strikes | 1.14 | 1.13 | 0.99 | 0.00 | 0.00 |  |
| 386164 | Battle Stance | 0.08 | 2.00 | 24.5 | 0.00 | 0.00 |  |
| 52174 | Heroic Leap | 0.61 | 0.80 | 1.32 | 0.81 | 0.87 |  |
| 107574 | Avatar | 0.69 | 0.62 | 0.89 | 0.00 | 0.00 |  |
| 23920 | Spell Reflection | 0.57 | 0.68 | 1.19 | 0.12 | 0.00 |  |
| 1464 | Slam | 0.53 | 0.71 | 1.34 | 4.81 | 6.24 |  |
| 1295132 | Liquid Luster | 0.20 | 0.21 | 1.02 | 0.00 | 0.00 |  |
| 118038 | Die by the Sword | 0.20 | 0.13 | 0.66 | 0.00 | 0.00 |  |
| 202168 | Impending Victory | 0.12 | 0.16 | 1.30 | 0.16 | 0.22 |  |
| 97462 | Rallying Cry | 0.04 | 0.23 | 5.58 | 0.00 | 0.00 |  |
| 107570 | Storm Bolt | 0.12 | 0.14 | 1.17 | 0.12 | 0.14 |  |
| 1235841 | Snowdrift | 0.20 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 46968 | Shockwave | 0.04 | 0.15 | 3.68 | 0.81 | 1.49 |  |
| 1233904 | Sheltered | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1295247 | Concentrated Silvermoon Health Potio | 0.08 | 0.02 | 0.29 | 0.00 | 0.00 |  |
| 6673 | Battle Shout | 0.08 | 0.01 | 0.12 | 0.00 | 0.00 |  |
| 1250701 | Primal Awakening | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 384110 | Wrecking Throw | 0.08 | 0.00 | 0.00 | 0.08 | 0.00 | never cast |
| 58984 | Shadowmeld | 0.00 | 0.05 | - | 0.00 | 0.00 | ours-only |
| 1252825 | Harsh Winds | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | never cast |
| 1231411 | Recuperate | 0.00 | 0.01 | - | 0.00 | 0.00 | ours-only |


## buffs: not run


Note: the Warcraft Logs cache does not cover Buffs/Friendlies of VqtQ1w4mBkYLD68A#29 from 0.0-1473.0 s (cached unfiltered pages, s: 834.7-1035.2, 1281.4-1473.5)

## healing: not run


Note: the Warcraft Logs cache does not cover Healing/Friendlies of VqtQ1w4mBkYLD68A#29 from 0.0-1473.0 s (cached unfiltered pages, s: -28.7-36.3, 834.7-1035.2, 1053.0-1473.0, 1281.4-1473.5)

## The cooldowns the reference casts together, and how often ours does; the damage they give on a pack

- source: reference VqtQ1w4mBkYLD68A#29: Casts and DamageDone/Friendlies, seconds 0-1473
- source: ours 34b9a6dc28bd2db0: every cast that landed, at its landing, and Combat.damage.done; 14 parties, run
- source: cooldown = cast at most 1.25 times a minute and 6 times or more by the reference; partner = an ability within 3 s of 60% or more of its casts and no more than four times as often cast; damage = of the 12 s after a cast that strike 5 creatures or more

### DeathKnight-Blood: cast together

| cooldown | partner | ref casts | ref share | partner ahead | ours casts | ours share |
|---|---|---|---|---|---|---|
| Voracious Heart of Ula'tek | Dancing Rune Weapon | 13 | 1.00 | 0.46 | 216 | 0.74 |
| Dancing Rune Weapon | Voracious Heart of Ula'tek | 13 | 1.00 | 0.69 | 174 | 0.91 |

### DeathKnight-Blood: damage of the 12 s after a cast into 5 creatures or more

| cooldown | ref casts | ours casts | reference | ours | ratio |
|---|---|---|---|---|---|
| Dark Command | 9 | 275 | 5.84M | 4.39M | 0.75 |
| Death's Advance | 12 | 224 | 2.04M | 1.64M | 0.80 |
| Death Grip | 15 | 165 | 3.19M | 2.69M | 0.84 |
| Anti-Magic Shell | 7 | 84 | 5.78M | 6.32M | 1.09 |
| Mind Freeze | 24 | 396 | 5.50M | 6.12M | 1.11 |
| Voracious Heart of Ula'tek | 9 | 131 | 9.70M | 11.68M | 1.20 |
| Dancing Rune Weapon | 9 | 115 | 9.74M | 12.59M | 1.29 |
| Raise Dead | 5 | 97 | 6.02M | 9.55M | 1.58 |
| Lichborne | 7 | 123 | 5.23M | 9.63M | 1.84 |
| Death's Caress | 11 | 408 | 1.91M | 3.66M | 1.92 |

### Paladin-Holy: cast together

| cooldown | partner | ref casts | ref share | partner ahead | ours casts | ours share |
|---|---|---|---|---|---|---|
| Avenging Wrath | Hammer of Wrath | 13 | 0.62 | 0.00 | 228 | 0.47 |

### Paladin-Holy: damage of the 12 s after a cast into 5 creatures or more

| cooldown | ref casts | ours casts | reference | ours | ratio |
|---|---|---|---|---|---|
| Placing Offering | 3 | 0 | 214.4k | - | - |
| Cleanse | 9 | 5 | 2.26M | 1.19M | 0.53 |
| Divine Protection | 4 | 26 | 1.85M | 1.16M | 0.63 |
| Blessing of Freedom | 4 | 1 | 2.45M | 1.62M | 0.66 |
| Holy Bulwark | 15 | 233 | 2.26M | 2.32M | 1.03 |
| Sacred Weapon | 15 | 221 | 2.29M | 2.59M | 1.13 |
| Avenging Wrath | 9 | 134 | 2.96M | 3.44M | 1.16 |
| Divine Steed | 9 | 201 | 1.30M | 1.59M | 1.23 |

### Rogue-Subtlety: cast together

| cooldown | partner | ref casts | ref share | partner ahead | ours casts | ours share |
|---|---|---|---|---|---|---|
| Shadow Blades | Voracious Heart of Ula'tek | 13 | 1.00 | 0.62 | 218 | 0.81 |
| Voracious Heart of Ula'tek | Shadow Blades | 13 | 1.00 | 1.00 | 207 | 0.85 |
| Shadow Blades | Goremaw's Bite | 13 | 0.92 | 0.77 | 218 | 0.79 |
| Goremaw's Bite | Secret Technique | 24 | 0.71 | 0.04 | 409 | 0.60 |
| Voracious Heart of Ula'tek | Goremaw's Bite | 13 | 0.85 | 0.69 | 207 | 0.76 |
| Goremaw's Bite | Shadow Dance | 24 | 0.71 | 0.08 | 409 | 0.69 |

### Rogue-Subtlety: damage of the 12 s after a cast into 5 creatures or more

| cooldown | ref casts | ours casts | reference | ours | ratio |
|---|---|---|---|---|---|
| Kick | 17 | 231 | 15.67M | 10.79M | 0.69 |
| Shadowstep | 4 | 256 | 13.25M | 9.14M | 0.69 |
| Voracious Heart of Ula'tek | 9 | 129 | 30.37M | 22.42M | 0.74 |
| Sprint | 3 | 126 | 10.65M | 7.96M | 0.75 |
| Goremaw's Bite | 13 | 198 | 22.96M | 17.36M | 0.76 |
| Shadow Blades | 9 | 136 | 30.48M | 23.44M | 0.77 |
| Shiv | 6 | 190 | 7.26M | 13.33M | 1.84 |

### Shaman-Elemental: cast together

| cooldown | partner | ref casts | ref share | partner ahead | ours casts | ours share |
|---|---|---|---|---|---|---|
| Ascendance | Freightrunner's Flask | 12 | 1.00 | 0.83 | 185 | 0.00 |
| Freightrunner's Flask | Ascendance | 12 | 1.00 | 0.33 | 0 | - |

### Shaman-Elemental: damage of the 12 s after a cast into 5 creatures or more

| cooldown | ref casts | ours casts | reference | ours | ratio |
|---|---|---|---|---|---|
| Freightrunner's Flask | 9 | 0 | 17.14M | - | - |
| Ghost Wolf | 9 | 79 | 7.76M | 4.39M | 0.57 |
| Spiritwalker's Grace | 7 | 125 | 11.41M | 6.64M | 0.58 |
| Ascendance | 9 | 117 | 17.49M | 17.51M | 1.00 |
| Stormkeeper | 17 | 236 | 12.99M | 14.21M | 1.09 |
| Astral Shift | 4 | 19 | 14.44M | 19.31M | 1.34 |

### Warrior-Arms: cast together

| cooldown | partner | ref casts | ref share | partner ahead | ours casts | ours share |
|---|---|---|---|---|---|---|
| Avatar | Bladestorm | 17 | 0.65 | 0.00 | 263 | 0.48 |
| Avatar | Colossus Smash | 17 | 0.94 | 0.88 | 263 | 0.88 |

### Warrior-Arms: damage of the 12 s after a cast into 5 creatures or more

| cooldown | ref casts | ours casts | reference | ours | ratio |
|---|---|---|---|---|---|
| Charge | 7 | 313 | 9.44M | 6.46M | 0.68 |
| Heroic Leap | 4 | 142 | 6.76M | 5.12M | 0.76 |
| Slam | 3 | 58 | 8.68M | 7.53M | 0.87 |
| Sweeping Strikes | 21 | 312 | 7.01M | 6.33M | 0.90 |
| Avatar | 9 | 125 | 13.36M | 12.91M | 0.97 |
| Defensive Stance | 3 | 359 | 6.49M | 8.07M | 1.24 |
| Spell Reflection | 3 | 205 | 6.81M | 8.87M | 1.30 |


## What each spec casts by the number of creatures in the fight, and what a cast deals there

- source: reference VqtQ1w4mBkYLD68A#29: Casts and DamageDone/Friendlies, seconds 0-1473
- source: ours 34b9a6dc28bd2db0: every cast and Combat.damage.done; 14 parties, run
- source: creatures = those the other four strike within 2 s of the cast; share = of the spec's listed casts at that number; listed = damages, and cast 0.5 times a minute or more by either side

### DeathKnight-Blood: share of the casts by creatures in the fight, reference / ours

| ability | 1 | 2 | 3-4 | 5-6 | 7-9 | 10+ |
|---|---|---|---|---|---|---|
| Death Strike | 0.24 / 0.25 | 0.26 / 0.25 | 0.26 / 0.27 | 0.24 / 0.28 | 0.27 / 0.30 | 0.30 / 0.31 |
| Heart Strike | 0.22 / 0.23 | 0.23 / 0.21 | 0.20 / 0.25 | 0.15 / 0.21 | 0.13 / 0.19 | 0.12 / 0.20 |
| Blood Boil | 0.16 / 0.21 | 0.14 / 0.21 | 0.17 / 0.22 | 0.13 / 0.19 | 0.15 / 0.17 | 0.14 / 0.16 |
| Vampiric Strike | 0.14 / 0.13 | 0.11 / 0.15 | 0.13 / 0.11 | 0.16 / 0.15 | 0.15 / 0.17 | 0.17 / 0.19 |
| Infliction of Sorrow | 0.14 / 0.00 | 0.11 / 0.00 | 0.13 / 0.00 | 0.16 / 0.00 | 0.14 / 0.00 | 0.15 / 0.00 |
| Marrowrend | 0.04 / 0.05 | 0.08 / 0.06 | 0.06 / 0.05 | 0.08 / 0.06 | 0.09 / 0.05 | 0.06 / 0.05 |
| Death and Decay | 0.05 / 0.08 | 0.05 / 0.08 | 0.04 / 0.07 | 0.06 / 0.08 | 0.06 / 0.08 | 0.04 / 0.07 |
| Death's Caress | 0.02 / 0.06 | 0.01 / 0.04 | 0.01 / 0.03 | 0.01 / 0.03 | 0.00 / 0.03 | 0.01 / 0.02 |

### DeathKnight-Blood: damage a cast by creatures in the fight, reference / ours

| ability | 1 | 2 | 3-4 | 5-6 | 7-9 | 10+ |
|---|---|---|---|---|---|---|
| Death Strike | 124k / 122k | 178k / 159k | 222k / 224k | 271k / 260k | 335k / 295k | 326k / 330k |
| Heart Strike | 26k / 29k | 35k / 51k | 64k / 87k | 118k / 195k | 227k / 277k | 271k / 305k |
| Blood Boil | 33k / 35k | 65k / 59k | 82k / 108k | 222k / 272k | 323k / 453k | 878k / 1120k |
| Vampiric Strike | 36k / 44k | 62k / 67k | 89k / 99k | 241k / 231k | 229k / 310k | 306k / 357k |
| Infliction of Sorrow | 15k / - | 22k / - | 26k / - | 45k / - | 44k / - | 50k / - |
| Marrowrend | 20k / 19k | 15k / 17k | 19k / 19k | 17k / 18k | 19k / 21k | 18k / 21k |
| Death and Decay | 23k / 20k | 34k / 35k | 61k / 46k | 96k / 88k | 147k / 136k | 314k / 284k |
| Death's Caress | 4k / 6k | - / 5k | - / 5k | - / 5k | - / 6k | - / 6k |

### Paladin-Holy: share of the casts by creatures in the fight, reference / ours

| ability | 1 | 2 | 3-4 | 5-6 | 7-9 | 10+ |
|---|---|---|---|---|---|---|
| Shield of the Righteous | 0.42 / 0.41 | 0.32 / 0.38 | 0.38 / 0.40 | 0.42 / 0.42 | 0.40 / 0.42 | 0.39 / 0.41 |
| Judgment | 0.25 / 0.24 | 0.35 / 0.23 | 0.28 / 0.24 | 0.18 / 0.19 | 0.22 / 0.21 | 0.26 / 0.20 |
| Holy Shock | 0.24 / 0.25 | 0.30 / 0.31 | 0.26 / 0.31 | 0.27 / 0.29 | 0.21 / 0.23 | 0.19 / 0.25 |
| Hammer of Wrath | 0.06 / 0.06 | 0.03 / 0.04 | 0.04 / 0.03 | 0.12 / 0.06 | 0.09 / 0.08 | 0.10 / 0.08 |
| Sacred Weapon | 0.04 / 0.03 | 0.00 / 0.03 | 0.04 / 0.03 | 0.01 / 0.04 | 0.08 / 0.05 | 0.06 / 0.05 |

### Paladin-Holy: damage a cast by creatures in the fight, reference / ours

| ability | 1 | 2 | 3-4 | 5-6 | 7-9 | 10+ |
|---|---|---|---|---|---|---|
| Shield of the Righteous | 30k / 29k | 44k / 36k | 58k / 55k | 126k / 102k | 176k / 142k | 412k / 370k |
| Judgment | 49k / 42k | 33k / 38k | 44k / 40k | 43k / 44k | 46k / 44k | 54k / 43k |
| Holy Shock | 19k / 26k | 29k / 20k | 26k / 21k | 29k / 19k | 16k / 18k | 20k / 21k |
| Hammer of Wrath | 97k / 111k | - / 111k | - / 110k | 110k / 91k | 118k / 93k | 99k / 109k |
| Sacred Weapon | 131k / 171k | - / 190k | - / 224k | - / 579k | 502k / 618k | 821k / 1230k |

### Rogue-Subtlety: share of the casts by creatures in the fight, reference / ours

| ability | 1 | 2 | 3-4 | 5-6 | 7-9 | 10+ |
|---|---|---|---|---|---|---|
| Shuriken Storm | 0.01 / 0.00 | 0.26 / 0.00 | 0.37 / 0.25 | 0.55 / 0.40 | 0.50 / 0.42 | 0.52 / 0.40 |
| Black Powder | 0.00 / 0.00 | 0.09 / 0.00 | 0.15 / 0.09 | 0.20 / 0.33 | 0.33 / 0.39 | 0.32 / 0.40 |
| Eviscerate | 0.38 / 0.37 | 0.28 / 0.37 | 0.15 / 0.28 | 0.05 / 0.03 | 0.01 / 0.01 | 0.00 / 0.01 |
| Backstab | 0.31 / 0.35 | 0.14 / 0.36 | 0.06 / 0.16 | 0.03 / 0.05 | 0.02 / 0.03 | 0.01 / 0.02 |
| Secret Technique | 0.11 / 0.06 | 0.09 / 0.05 | 0.11 / 0.07 | 0.10 / 0.06 | 0.08 / 0.06 | 0.08 / 0.07 |
| Shadowstrike | 0.17 / 0.13 | 0.12 / 0.14 | 0.11 / 0.08 | 0.05 / 0.01 | 0.02 / 0.00 | 0.01 / 0.00 |
| Goremaw's Bite | 0.02 / 0.02 | 0.01 / 0.02 | 0.04 / 0.04 | 0.01 / 0.03 | 0.02 / 0.03 | 0.02 / 0.03 |
| Shadow Blades | 0.01 / 0.01 | 0.00 / 0.01 | 0.01 / 0.01 | 0.01 / 0.02 | 0.02 / 0.02 | 0.01 / 0.02 |
| Shiv | 0.00 / 0.00 | 0.00 / 0.01 | 0.00 / 0.02 | 0.01 / 0.03 | 0.00 / 0.02 | 0.01 / 0.04 |
| Shuriken Toss | 0.00 / 0.06 | 0.00 / 0.05 | 0.00 / 0.02 | 0.00 / 0.04 | 0.00 / 0.02 | 0.00 / 0.01 |

### Rogue-Subtlety: damage a cast by creatures in the fight, reference / ours

| ability | 1 | 2 | 3-4 | 5-6 | 7-9 | 10+ |
|---|---|---|---|---|---|---|
| Shuriken Storm | - / - | 33k / - | 35k / 55k | 71k / 125k | 117k / 173k | 156k / 254k |
| Black Powder | - / - | 89k / - | 93k / 163k | 298k / 249k | 447k / 406k | 610k / 557k |
| Eviscerate | 82k / 81k | 76k / 73k | 85k / 69k | 118k / 66k | - / 73k | - / 91k |
| Backstab | 33k / 34k | 27k / 31k | 31k / 28k | - / 25k | - / 24k | - / 22k |
| Secret Technique | 248k / 413k | 285k / 506k | 440k / 616k | 697k / 1104k | 1141k / 1723k | 1969k / 3095k |
| Shadowstrike | 127k / 119k | 108k / 101k | 87k / 112k | 69k / 116k | - / 129k | - / 123k |
| Goremaw's Bite | 181k / 147k | - / 181k | 399k / 290k | - / 372k | 577k / 361k | 595k / 438k |
| Shadow Blades | - / 808k | - / 834k | - / 1013k | - / 2053k | - / 3048k | - / 4910k |
| Shiv | - / 10k | - / 5k | - / 5k | - / 6k | - / 7k | - / 7k |
| Shuriken Toss | - / 2k | - / 2k | - / 2k | - / 2k | - / 2k | - / 2k |

### Shaman-Elemental: share of the casts by creatures in the fight, reference / ours

| ability | 1 | 2 | 3-4 | 5-6 | 7-9 | 10+ |
|---|---|---|---|---|---|---|
| Lava Burst | 0.34 / 0.35 | 0.45 / 0.38 | 0.25 / 0.25 | 0.19 / 0.18 | 0.17 / 0.16 | 0.14 / 0.16 |
| Chain Lightning | 0.00 / 0.00 | 0.16 / 0.22 | 0.29 / 0.34 | 0.35 / 0.33 | 0.36 / 0.33 | 0.36 / 0.30 |
| Voltaic Blaze | 0.12 / 0.14 | 0.12 / 0.15 | 0.16 / 0.18 | 0.20 / 0.17 | 0.15 / 0.16 | 0.14 / 0.16 |
| Earthquake | 0.00 / 0.00 | 0.00 / 0.00 | 0.05 / 0.00 | 0.08 / 0.27 | 0.27 / 0.34 | 0.36 / 0.38 |
| Lightning Bolt | 0.36 / 0.34 | 0.14 / 0.09 | 0.02 / 0.04 | 0.00 / 0.01 | 0.00 / 0.00 | 0.00 / 0.00 |
| Elemental Blast | 0.18 / 0.17 | 0.14 / 0.15 | 0.23 / 0.18 | 0.18 / 0.05 | 0.06 / 0.01 | 0.00 / 0.00 |

### Shaman-Elemental: damage a cast by creatures in the fight, reference / ours

| ability | 1 | 2 | 3-4 | 5-6 | 7-9 | 10+ |
|---|---|---|---|---|---|---|
| Lava Burst | 222k / 201k | 201k / 202k | 329k / 308k | 720k / 550k | 1071k / 784k | 804k / 842k |
| Chain Lightning | - / - | 130k / 143k | 269k / 229k | 365k / 457k | 670k / 607k | 671k / 749k |
| Voltaic Blaze | 78k / 77k | 143k / 124k | 189k / 190k | 373k / 317k | 410k / 423k | 430k / 459k |
| Earthquake | - / - | - / - | - / - | 551k / 601k | 933k / 874k | 1624k / 1603k |
| Lightning Bolt | 71k / 77k | 85k / 70k | - / 49k | - / 64k | - / 60k | - / 84k |
| Elemental Blast | 427k / 400k | 417k / 375k | 372k / 381k | 423k / 406k | 480k / 473k | - / 366k |

### Warrior-Arms: share of the casts by creatures in the fight, reference / ours

| ability | 1 | 2 | 3-4 | 5-6 | 7-9 | 10+ |
|---|---|---|---|---|---|---|
| Mortal Strike | 0.29 / 0.18 | 0.29 / 0.18 | 0.32 / 0.13 | 0.26 / 0.08 | 0.30 / 0.07 | 0.32 / 0.07 |
| Execute | 0.28 / 0.28 | 0.20 / 0.24 | 0.22 / 0.22 | 0.19 / 0.22 | 0.22 / 0.26 | 0.23 / 0.26 |
| Overpower | 0.14 / 0.16 | 0.18 / 0.17 | 0.14 / 0.19 | 0.16 / 0.21 | 0.15 / 0.18 | 0.13 / 0.19 |
| Cleave | 0.03 / 0.06 | 0.06 / 0.11 | 0.11 / 0.25 | 0.24 / 0.30 | 0.21 / 0.28 | 0.21 / 0.31 |
| Heroic Strike | 0.08 / 0.15 | 0.14 / 0.13 | 0.07 / 0.05 | 0.00 / 0.01 | 0.00 / 0.00 | 0.00 / 0.00 |
| Charge | 0.06 / 0.04 | 0.03 / 0.05 | 0.03 / 0.05 | 0.06 / 0.05 | 0.02 / 0.04 | 0.02 / 0.03 |
| Bladestorm | 0.03 / 0.04 | 0.05 / 0.02 | 0.04 / 0.03 | 0.03 / 0.04 | 0.03 / 0.05 | 0.05 / 0.04 |
| Colossus Smash | 0.03 / 0.04 | 0.03 / 0.04 | 0.02 / 0.02 | 0.03 / 0.02 | 0.04 / 0.05 | 0.04 / 0.04 |
| Heroic Leap | 0.02 / 0.02 | 0.03 / 0.03 | 0.01 / 0.03 | 0.01 / 0.03 | 0.01 / 0.02 | 0.01 / 0.01 |
| Spell Reflection | 0.03 / 0.01 | 0.00 / 0.01 | 0.00 / 0.02 | 0.02 / 0.02 | 0.01 / 0.04 | 0.00 / 0.04 |
| Slam | 0.01 / 0.03 | 0.00 / 0.03 | 0.03 / 0.02 | 0.00 / 0.01 | 0.01 / 0.01 | 0.00 / 0.01 |

### Warrior-Arms: damage a cast by creatures in the fight, reference / ours

| ability | 1 | 2 | 3-4 | 5-6 | 7-9 | 10+ |
|---|---|---|---|---|---|---|
| Mortal Strike | 118k / 203k | 163k / 210k | 161k / 257k | 143k / 314k | 123k / 414k | 156k / 474k |
| Execute | 128k / 126k | 183k / 154k | 206k / 186k | 265k / 237k | 240k / 236k | 245k / 265k |
| Overpower | 118k / 132k | 111k / 150k | 158k / 167k | 200k / 196k | 179k / 203k | 250k / 218k |
| Cleave | 48k / 35k | - / 70k | 193k / 110k | 220k / 209k | 312k / 294k | 547k / 478k |
| Heroic Strike | 163k / 147k | 186k / 180k | 184k / 197k | - / 465k | - / 381k | - / 490k |
| Charge | 1k / 2k | - / 2k | - / 2k | 1k / 2k | - / 2k | - / 2k |
| Bladestorm | 554k / 494k | - / 595k | 1011k / 727k | - / 1684k | 2981k / 2331k | 4350k / 4015k |
| Colossus Smash | 21k / 29k | - / 35k | - / 56k | - / 131k | 201k / 175k | 298k / 298k |
| Heroic Leap | 0k / 1k | - / 2k | - / 2k | - / 3k | - / 4k | - / 8k |
| Spell Reflection | 164k / 0k | - / 0k | - / 0k | - / 0k | - / 0k | - / 0k |
| Slam | 47k / 58k | - / 65k | - / 93k | - / 324k | - / 293k | - / 367k |

### the dealers' targeted casts on a creature's entry while it lives beside another, % per log and ours

Source: an even split: its share of the living creatures

| creature | 22980036 | even split | ours | even split, ours |
|---|---|---|---|---|
| Nalorakk 246404 | 93 | 26 | 98 | 36 |
| The Hoardmonger 241812 | 93 | 21 | 96 | 25 |
| Volatile Totem 272074 | 87 | 45 | 70 | 63 |
| The Winter Squall 250478 | 84 | 11 | 80 | 12 |
| Sentinel of Winter 244100 | 77 | 31 | 43 | 27 |
| Spirit of Hunger 245855 | 72 | 9 | 71 | 9 |
| Avatar of Determination 241869 | 72 | 13 | 60 | 15 |
| Loa Speaker Nanea 244889 | 62 | 45 | 30 | 37 |
| Magma Totem 248666 | 53 | 11 | 24 | 14 |
| Grizzled Warbringer 245146 | 43 | 34 | 87 | 28 |
| Earthwhisper Tender 241814 | 36 | 13 | 23 | 15 |
| Fractured Shivercore 244759 | 33 | 48 | 93 | 46 |
| Stormbound Mystic 245139 | 25 | 21 | 8 | 22 |
| Terra Rumbler 241911 | 17 | 15 | 16 | 16 |
| Territorial Matriarch 241808 | 15 | 16 | 24 | 15 |
| Frigid Mauler 241872 | 14 | 31 | 11 | 30 |
| Thornclaw Gatherer 241813 | 10 | 40 | 11 | 41 |
| Keen-Eyed Striker 241816 | 6 | 26 | 5 | 24 |
| Starvation Effigy 245567 | 3 | 8 | 38 | 9 |
| Ruthless Totemcaller 245143 | 2 | 26 | 6 | 33 |
| Glacial Revenant 241876 | 2 | 8 | 1 | 9 |
| Frostfang 241874 | 2 | 41 | 7 | 40 |
| Curious Yearling 241809 | 1 | 26 | 5 | 25 |
| Bonded Beasttamer 245145 | 0 | 36 | 3 | 36 |
| Loyal Saberfang 245190 | 0 | 23 | 6 | 22 |
| Glacial Tomb 246591 | 0 | 26 | 22 | 24 |

### pairs the logs agree on: of the casts on either while both live, % on the first (casts); 3 logs or more, each 10 points off an even split

| aimed at | beside | 22980036 | ours |
|---|---|---|---|


## Combat time without an action, over the fight and inside each cooldown, and the casts our log leaves out

- source: reference VqtQ1w4mBkYLD68A#29: Casts and DamageDone/Friendlies, seconds 0-1473
- source: ours 34b9a6dc28bd2db0: every cast and Combat.damage.done; 14 parties, run
- source: idle = combat seconds outside the 1.2 s, or the cast bar, of an action; action = a cast, but no cooldown or defensive cast between two actions of the reference (it shares no global cooldown); inside = the 20 s after the cooldown's cast; no cast row = hits of ours without a cast within 0.6 s, of an ability that strikes at its cast in 90% of the reference's hits and has under 60% of its casts a minute in our log: counted as actions

### idle share of combat

| spec | reference | ours | ratio |
|---|---|---|---|
| DeathKnight-Blood | 0.07 | 0.08 | 1.16 |
| Paladin-Holy | 0.17 | 0.10 | 0.58 |
| Rogue-Subtlety | 0.32 | 0.34 | 1.04 |
| Shaman-Elemental | 0.29 | 0.29 | 1.00 |
| Warrior-Arms | 0.13 | 0.20 | 1.54 |

### idle share of the seconds after a cooldown

| spec | cooldown | reference | ours |
|---|---|---|---|
| Shaman-Elemental | Ghost Wolf | 0.29 | 0.48 |
| Warrior-Arms | Heroic Leap | 0.17 | 0.28 |
| Warrior-Arms | Defensive Stance | 0.05 | 0.16 |
| Shaman-Elemental | Spiritwalker's Grace | 0.17 | 0.27 |
| DeathKnight-Blood | Death's Advance | 0.13 | 0.20 |
| Warrior-Arms | Avatar | 0.02 | 0.09 |
| Warrior-Arms | Sweeping Strikes | 0.13 | 0.20 |
| Shaman-Elemental | Spirit Walk | 0.26 | 0.31 |
| DeathKnight-Blood | Death's Caress | 0.08 | 0.12 |
| Rogue-Subtlety | Voracious Heart of Ula'tek | 0.20 | 0.24 |
| Rogue-Subtlety | Shadow Blades | 0.20 | 0.23 |
| Warrior-Arms | Slam | 0.04 | 0.07 |
| Rogue-Subtlety | Kick | 0.32 | 0.35 |
| Warrior-Arms | Spell Reflection | 0.06 | 0.08 |
| Rogue-Subtlety | Shadowstep | 0.27 | 0.29 |
| Paladin-Holy | Avenging Wrath | 0.04 | 0.04 |
| DeathKnight-Blood | Death Grip | 0.09 | 0.10 |
| DeathKnight-Blood | Lichborne | 0.03 | 0.04 |
| Shaman-Elemental | Stormkeeper | 0.18 | 0.18 |
| DeathKnight-Blood | Mind Freeze | 0.05 | 0.05 |
| DeathKnight-Blood | Voracious Heart of Ula'tek | 0.05 | 0.05 |
| DeathKnight-Blood | Dancing Rune Weapon | 0.05 | 0.04 |
| DeathKnight-Blood | Dark Command | 0.08 | 0.07 |
| Rogue-Subtlety | Goremaw's Bite | 0.23 | 0.22 |
| Paladin-Holy | Blessing of Freedom | 0.13 | 0.11 |
| Shaman-Elemental | Ascendance | 0.21 | 0.19 |
| Paladin-Holy | Cleanse | 0.09 | 0.07 |
| Rogue-Subtlety | Shiv | 0.34 | 0.32 |
| DeathKnight-Blood | Raise Dead | 0.06 | 0.04 |
| Shaman-Elemental | Astral Shift | 0.20 | 0.18 |
| Paladin-Holy | Sacred Weapon | 0.07 | 0.05 |
| Paladin-Holy | Holy Bulwark | 0.07 | 0.05 |
| Paladin-Holy | Soulcoiler Ritual Vessel | 0.14 | 0.09 |
| Rogue-Subtlety | Crimson Vial | 0.34 | 0.29 |
| Paladin-Holy | Divine Steed | 0.18 | 0.13 |
| DeathKnight-Blood | Anti-Magic Shell | 0.11 | 0.04 |
| Paladin-Holy | Divine Protection | 0.14 | 0.06 |
| Rogue-Subtlety | Sprint | 0.49 | 0.35 |

### our hits with no cast row (counted as actions)

| spec | ability | hits without a cast | cast rows |
|---|---|---|---|
| DeathKnight-Blood | Infliction of Sorrow | 2901 | 0 |
| Rogue-Subtlety | Secret Technique | 40 | 924 |
| Rogue-Subtlety | Shuriken Storm | 29 | 3054 |
| Warrior-Arms | Mortal Strike | 2708 | 1863 |


## What is alive in the fight when the tank leaves it for a pull far away

- source: reference VqtQ1w4mBkYLD68A#29: DamageDone and DamageTaken/Friendlies, the tank's places, seconds 0-1473
- source: ours 34b9a6dc28bd2db0: creature_combat, creature_sample, the tank's samples; 14 parties, run
- source: a pull whose begin is over 40 yd from where the tank stood in the 25 s before; fought = in the fight for 25 s or more; creatures of 3M health or more; health left = the sum of their health shares

### the tank leaves for a pull far away

|  | reference | ours |
|---|---|---|
| pulls far away | 17 | 338 |
| with a living fight behind | 8 | 183 |
| with fought creatures in it | 5 | 130 |
| fought creatures (median) | 1 | 5.00 |
| healthiest of them (median) | 0.26 | 0.44 |
| fought health left, whole creatures (median) | 0.26 | 0.79 |
| the same (nine in ten below) | 6.83 | 5.40 |

### fought creatures left behind, by kind

| creature | ref a pull | ref health | ours a pull | ours health |
|---|---|---|---|---|
| Thornclaw Gatherer | 0.00 | - | 0.66 | 0.06 |
| Frostfang | 0.88 | 0.79 | 0.64 | 0.82 |
| Territorial Matriarch | 0.25 | 0.67 | 0.40 | 0.33 |
| Raging Squall | 0.00 | - | 0.33 | 1.00 |
| Curious Yearling | 0.25 | 0.06 | 0.24 | 0.33 |
| Keen-Eyed Striker | 0.00 | - | 0.22 | 0.07 |
| Terra Rumbler | 0.25 | 0.24 | 0.20 | 0.28 |
| Frigid Mauler | 0.00 | - | 0.16 | 0.90 |
| Grizzled Warbringer | 0.12 | 0.38 | 0.15 | 0.58 |
| Earthwhisper Tender | 0.00 | - | 0.09 | 0.21 |
| Avatar of Determination | 0.12 | 0.01 | 0.07 | 0.05 |
| Sentinel of Winter | 0.12 | 0.26 | 0.07 | 0.36 |
| Bonded Beasttamer | 0.00 | - | 0.05 | 0.08 |
| Ruthless Totemcaller | 0.00 | - | 0.04 | 0.04 |

### our pulls with the most fought health left behind

| party | at s | yd | alive | fought | health left | fought creatures |
|---|---|---|---|---|---|---|
| 34b9a6dc28bd2db0 run 3 yj | 672 | 89.3 | 14 | 11 | 9.11 | Frostfang 5, Curious Yearling 4, Territorial Matriarch 2 |
| 34b9a6dc28bd2db0 run 3 ye | 667 | 82.0 | 14 | 11 | 7.56 | Frostfang 5, Curious Yearling 4, Territorial Matriarch 2 |
| 34b9a6dc28bd2db0 run 3 yc | 735 | 88.2 | 14 | 11 | 7.10 | Frostfang 5, Curious Yearling 4, Territorial Matriarch 2 |
| 34b9a6dc28bd2db0 run 3 yi | 649 | 92.0 | 14 | 11 | 6.64 | Frostfang 5, Curious Yearling 4, Territorial Matriarch 2 |
| 34b9a6dc28bd2db0 run 3 yf | 708 | 82.3 | 14 | 11 | 6.36 | Frostfang 5, Curious Yearling 4, Territorial Matriarch 2 |
| 34b9a6dc28bd2db0 run 3 yd | 679 | 91.6 | 12 | 9 | 6.34 | Frostfang 5, Territorial Matriarch 2, Curious Yearling 2 |
| 34b9a6dc28bd2db0 run 3 yk | 653 | 87.3 | 12 | 9 | 6.06 | Frostfang 5, Territorial Matriarch 2, Curious Yearling 2 |
| 34b9a6dc28bd2db0 run 3 yb | 270 | 49.1 | 9 | 9 | 6.01 | Thornclaw Gatherer 4, Earthwhisper Tender 2, Curious Yearling 2, Territorial Matriarch 1 |
| 34b9a6dc28bd2db0 run 3 ya | 697 | 88.8 | 12 | 9 | 5.86 | Frostfang 5, Territorial Matriarch 2, Curious Yearling 2 |
| 34b9a6dc28bd2db0 run 3 yb | 678 | 81.3 | 11 | 8 | 5.67 | Frostfang 5, Territorial Matriarch 2, Curious Yearling 1 |
| 34b9a6dc28bd2db0 run 3 yl | 704 | 91.2 | 12 | 9 | 5.66 | Frostfang 5, Territorial Matriarch 2, Curious Yearling 2 |
| 34b9a6dc28bd2db0 run 3 yh | 656 | 90.0 | 11 | 8 | 5.46 | Frostfang 5, Territorial Matriarch 2, Curious Yearling 1 |
| 34b9a6dc28bd2db0 run 3 yg | 629 | 88.1 | 11 | 8 | 5.40 | Frostfang 5, Territorial Matriarch 2, Curious Yearling 1 |
| 34b9a6dc28bd2db0 run 3 yg | 1033 | 46.0 | 6 | 6 | 5.39 | Raging Squall 5, Sentinel of Winter 1 |
| 34b9a6dc28bd2db0 run 3 ym | 1122 | 41.3 | 6 | 6 | 5.38 | Raging Squall 5, Sentinel of Winter 1 |


## How far each member is from the tank while it walks with a living fight

- source: reference VqtQ1w4mBkYLD68A#29: places, DamageDone and DamageTaken/Friendlies, seconds 0-1473
- source: ours 34b9a6dc28bd2db0: member_sample, creature_combat; 14 parties, run
- source: the seconds the tank walks at 3 yd/s or more with 3 or more creatures in the fight, in stretches of 5 s or longer; far = over 40 yd; a member away for a task of its own (an offering, an incense) counts too

### yards to the tank

| member | ref s | ref median | ref nine in ten | ref far | ours s | ours median | ours nine in ten | ours far |
|---|---|---|---|---|---|---|---|---|
| Paladin-Holy | 105 | 16.0 | 55.5 | 0.21 | 3282 | 18.3 | 42.2 | 0.11 |
| Rogue-Subtlety | 117 | 12.4 | 27.6 | 0.06 | 3282 | 20.6 | 55.1 | 0.18 |
| Shaman-Elemental | 101 | 16.0 | 27.5 | 0.02 | 3282 | 20.7 | 43.9 | 0.12 |
| Warrior-Arms | 110 | 14.0 | 33.2 | 0.06 | 3282 | 19.5 | 45.6 | 0.16 |
| party | 433 | 14.3 | 37.0 | 0.09 | 13128 | 19.7 | 45.7 | 0.14 |

### our walks with the party farthest off

| party | at s | seconds | median yd | members |
|---|---|---|---|---|
| 34b9a6dc28bd2db0 run 3 yf | 921 | 31 | 51.6 | Elemental 67, Holy 60, Subtlety 43, Arms 20 |
| 34b9a6dc28bd2db0 run 3 ye | 945 | 33 | 45.6 | Elemental 60, Subtlety 49, Holy 42, Arms 39 |
| 34b9a6dc28bd2db0 run 3 yd | 953 | 26 | 48.7 | Elemental 66, Arms 55, Subtlety 42, Holy 30 |
| 34b9a6dc28bd2db0 run 3 yl | 922 | 29 | 43.2 | Subtlety 54, Arms 51, Holy 36, Elemental 33 |
| 34b9a6dc28bd2db0 run 3 yc | 956 | 27 | 44.6 | Holy 65, Elemental 49, Arms 41, Subtlety 13 |
| 34b9a6dc28bd2db0 run 3 ym | 949 | 35 | 34.1 | Arms 48, Subtlety 35, Elemental 33, Holy 27 |
| 34b9a6dc28bd2db0 run 3 yg | 84 | 34 | 33.4 | Holy 34, Subtlety 34, Elemental 33, Arms 17 |
| 34b9a6dc28bd2db0 run 3 yn | 1029 | 24 | 46.9 | Elemental 50, Arms 49, Subtlety 45, Holy 37 |
| 34b9a6dc28bd2db0 run 3 yi | 504 | 26 | 39.0 | Holy 39, Subtlety 39, Arms 39, Elemental 39 |
| 34b9a6dc28bd2db0 run 3 yj | 530 | 21 | 44.1 | Subtlety 185, Elemental 50, Holy 38, Arms 32 |
| 34b9a6dc28bd2db0 run 3 ym | 500 | 22 | 40.2 | Arms 55, Subtlety 42, Elemental 39, Holy 37 |
| 34b9a6dc28bd2db0 run 3 yh | 872 | 27 | 31.4 | Arms 47, Subtlety 36, Elemental 27, Holy 22 |
| 34b9a6dc28bd2db0 run 3 ya | 559 | 17 | 48.1 | Subtlety 279, Elemental 52, Holy 44, Arms 38 |
| 34b9a6dc28bd2db0 run 3 yj | 638 | 24 | 34.0 | Arms 41, Elemental 36, Subtlety 32, Holy 30 |
| 34b9a6dc28bd2db0 run 3 yd | 78 | 35 | 23.2 | Subtlety 27, Elemental 26, Holy 20, Arms 20 |


## Damage by place, spec and ability, reference against ours

- source: logs: 22980036; ours: 14 keys (ya, yb, yc, yd, ye, yf, yg, yh, yi, yj, yk, yl, ym, yn)
- source: per place a window from its first blow, equal on both sides: 100 s, cut at the end of the shorter side (its next place, a wipe of ours there, or the end of the key); every log is paired with every key that reached the place and holds the spec, and a row is the mean over the pairs
- source: damage = amount + absorbed on creatures, pets on their owner; a hit = one damage event; white hits are Melee; abilities of one name merge; missing = reference - ours; creature's spell = damage a member deals with a spell the creatures use on the party

### Damage by place and spec

| place | spec | reference | ours | ratio | window s (shortest-longest) | keys | logs |
|---|---|---|---|---|---|---|---|
| start | DeathKnight-Blood | 0.00 | 24.1k | - | 14 (15) | 14 | 1 |
| first gather | DeathKnight-Blood | 40.44M | 51.02M | 1.26 | 85 (73-97) | 14 | 1 |
| first gather | Paladin-Holy | 14.54M | 20.02M | 1.38 | 85 (73-97) | 14 | 1 |
| first gather | Rogue-Subtlety | 104.00M | 89.11M | 0.86 | 85 (73-97) | 14 | 1 |
| first gather | Shaman-Elemental | 78.99M | 85.59M | 1.08 | 85 (73-97) | 14 | 1 |
| first gather | Warrior-Arms | 73.20M | 68.90M | 0.94 | 85 (73-97) | 14 | 1 |
| second gather | DeathKnight-Blood | 27.41M | 32.87M | 1.20 | 86 (86) | 14 | 1 |
| second gather | Paladin-Holy | 6.24M | 7.79M | 1.25 | 86 (86) | 14 | 1 |
| second gather | Rogue-Subtlety | 67.62M | 53.20M | 0.79 | 86 (86) | 14 | 1 |
| second gather | Shaman-Elemental | 50.54M | 52.12M | 1.03 | 86 (86) | 14 | 1 |
| second gather | Warrior-Arms | 42.47M | 50.34M | 1.19 | 86 (86) | 14 | 1 |
| third gather | DeathKnight-Blood | 4.14M | 7.65M | 1.85 | 39 (33-40) | 14 | 1 |
| third gather | Paladin-Holy | 465.4k | 2.85M | 6.13 | 39 (33-40) | 14 | 1 |
| third gather | Rogue-Subtlety | 1.27M | 4.91M | 3.87 | 39 (33-40) | 14 | 1 |
| third gather | Shaman-Elemental | 5.05M | 7.81M | 1.55 | 39 (33-40) | 14 | 1 |
| third gather | Warrior-Arms | 3.51M | 4.80M | 1.37 | 39 (33-40) | 14 | 1 |
| The Hoardmonger | DeathKnight-Blood | 25.55M | 17.72M | 0.69 | 100 (100) | 14 | 1 |
| The Hoardmonger | Paladin-Holy | 4.84M | 6.00M | 1.24 | 100 (100) | 14 | 1 |
| The Hoardmonger | Rogue-Subtlety | 51.54M | 31.05M | 0.60 | 100 (100) | 14 | 1 |
| The Hoardmonger | Shaman-Elemental | 36.72M | 25.97M | 0.71 | 100 (100) | 14 | 1 |
| The Hoardmonger | Warrior-Arms | 29.89M | 23.93M | 0.80 | 100 (100) | 14 | 1 |
| walk to the valley | DeathKnight-Blood | 19.4k | 28.4k | 1.46 | 19 (15-21) | 14 | 1 |
| walk to the valley | Paladin-Holy | 0.00 | 824.9 | - | 19 (15-21) | 14 | 1 |
| walk to the valley | Rogue-Subtlety | 0.00 | 5051.2 | - | 19 (15-21) | 14 | 1 |
| walk to the valley | Shaman-Elemental | 0.00 | 47.9k | - | 19 (15-21) | 14 | 1 |
| walk to the valley | Warrior-Arms | 0.00 | 32.5k | - | 19 (15-21) | 14 | 1 |
| valley | DeathKnight-Blood | 37.23M | 46.19M | 1.24 | 98 (90-100) | 14 | 1 |
| valley | Paladin-Holy | 12.25M | 16.00M | 1.31 | 98 (90-100) | 14 | 1 |
| valley | Rogue-Subtlety | 94.80M | 82.85M | 0.87 | 98 (90-100) | 14 | 1 |
| valley | Shaman-Elemental | 74.05M | 88.57M | 1.20 | 98 (90-100) | 14 | 1 |
| valley | Warrior-Arms | 62.82M | 64.39M | 1.03 | 98 (90-100) | 14 | 1 |
| snow field | DeathKnight-Blood | 53.57M | 66.90M | 1.25 | 100 (100) | 14 | 1 |
| snow field | Paladin-Holy | 24.51M | 23.16M | 0.94 | 100 (100) | 14 | 1 |
| snow field | Rogue-Subtlety | 95.90M | 96.03M | 1.00 | 100 (100) | 14 | 1 |
| snow field | Shaman-Elemental | 78.88M | 95.82M | 1.21 | 100 (100) | 14 | 1 |
| snow field | Warrior-Arms | 83.61M | 81.32M | 0.97 | 100 (100) | 14 | 1 |
| ridge | DeathKnight-Blood | 28.41M | 31.66M | 1.11 | 100 (100) | 14 | 1 |
| ridge | Paladin-Holy | 6.13M | 6.99M | 1.14 | 100 (100) | 14 | 1 |
| ridge | Rogue-Subtlety | 73.43M | 61.38M | 0.84 | 100 (100) | 14 | 1 |
| ridge | Shaman-Elemental | 52.02M | 53.86M | 1.04 | 100 (100) | 14 | 1 |
| ridge | Warrior-Arms | 42.62M | 46.67M | 1.10 | 100 (100) | 14 | 1 |
| Sentinel of Winter | DeathKnight-Blood | 24.88M | 26.03M | 1.05 | 100 (100) | 14 | 1 |
| Sentinel of Winter | Paladin-Holy | 11.98M | 9.86M | 0.82 | 100 (100) | 14 | 1 |
| Sentinel of Winter | Rogue-Subtlety | 62.18M | 46.55M | 0.75 | 100 (100) | 14 | 1 |
| Sentinel of Winter | Shaman-Elemental | 43.34M | 44.53M | 1.03 | 100 (100) | 14 | 1 |
| Sentinel of Winter | Warrior-Arms | 42.05M | 37.52M | 0.89 | 100 (100) | 14 | 1 |
| walk to the stairs | DeathKnight-Blood | 0.00 | 1087.8 | - | 34 (31-37) | 14 | 1 |
| walk to the stairs | Paladin-Holy | 0.00 | 2983.0 | - | 34 (31-37) | 14 | 1 |
| walk to the stairs | Rogue-Subtlety | 0.00 | 12.3k | - | 34 (31-37) | 14 | 1 |
| walk to the stairs | Shaman-Elemental | 0.00 | 49.2k | - | 34 (31-37) | 14 | 1 |
| walk to the stairs | Warrior-Arms | 43.0k | 15.6k | 0.36 | 34 (31-37) | 14 | 1 |
| stairs and causeway | DeathKnight-Blood | 22.68M | 14.10M | 0.62 | 75 (75) | 14 | 1 |
| stairs and causeway | Paladin-Holy | 4.36M | 6.93M | 1.59 | 75 (75) | 14 | 1 |
| stairs and causeway | Rogue-Subtlety | 73.85M | 28.51M | 0.39 | 75 (75) | 14 | 1 |
| stairs and causeway | Shaman-Elemental | 40.39M | 33.76M | 0.84 | 75 (75) | 14 | 1 |
| stairs and causeway | Warrior-Arms | 35.67M | 28.07M | 0.79 | 75 (75) | 14 | 1 |
| Loa Speaker Nanea | DeathKnight-Blood | 9.02M | 6.76M | 0.75 | 100 (100) | 14 | 1 |
| Loa Speaker Nanea | Paladin-Holy | 4.44M | 4.74M | 1.07 | 100 (100) | 14 | 1 |
| Loa Speaker Nanea | Rogue-Subtlety | 14.45M | 13.90M | 0.96 | 100 (100) | 14 | 1 |
| Loa Speaker Nanea | Shaman-Elemental | 11.65M | 12.32M | 1.06 | 100 (100) | 14 | 1 |
| Loa Speaker Nanea | Warrior-Arms | 18.08M | 14.66M | 0.81 | 100 (100) | 14 | 1 |
| Nalorakk | DeathKnight-Blood | 23.31M | 24.24M | 1.04 | 100 (100) | 14 | 1 |
| Nalorakk | Paladin-Holy | 11.97M | 8.80M | 0.74 | 100 (100) | 14 | 1 |
| Nalorakk | Rogue-Subtlety | 46.48M | 35.74M | 0.77 | 100 (100) | 14 | 1 |
| Nalorakk | Shaman-Elemental | 38.08M | 37.65M | 0.99 | 100 (100) | 14 | 1 |
| Nalorakk | Warrior-Arms | 42.60M | 32.45M | 0.76 | 100 (100) | 14 | 1 |

### The largest damage missing, all places

| place | spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|---|
| stairs and causeway | Rogue-Subtlety | Nimble Flurry | 11.78M | 4.09M | 7.69M | 16 % | 14 % | 978.0 | 492.8 | 12.0k | 8308.6 |
| stairs and causeway | Rogue-Subtlety | Black Powder | 11.18M | 3.55M | 7.63M | 15 % | 12 % | 156.0 | 74.8 | 71.7k | 47.5k |
| Sentinel of Winter | Shaman-Elemental | Elemental Blast | 8.77M | 3.18M | 5.58M | 20 % | 7 % | 33.0 | 23.1 | 265.6k | 138.0k |
| The Hoardmonger | Rogue-Subtlety | Nimble Flurry | 8.54M | 2.96M | 5.58M | 17 % | 10 % | 556.0 | 257.2 | 15.4k | 11.5k |
| snow field | Warrior-Arms | Bladestorm | 16.52M | 11.35M | 5.17M | 20 % | 14 % | 557.0 | 404.6 | 29.7k | 28.0k |
| stairs and causeway | Rogue-Subtlety | Secret Technique | 8.13M | 3.02M | 5.11M | 11 % | 11 % | 69.0 | 35.3 | 117.8k | 85.4k |
| first gather | Rogue-Subtlety | Black Powder | 15.85M | 11.12M | 4.73M | 15 % | 12 % | 319.1 | 234.5 | 49.6k | 47.4k |
| stairs and causeway | Rogue-Subtlety | Secret Technique (Ancient Arts) | 6.93M | 2.54M | 4.39M | 9 % | 9 % | 23.0 | 11.5 | 301.4k | 220.9k |
| second gather | Shaman-Elemental | Chain Lightning | 13.74M | 9.93M | 3.80M | 27 % | 19 % | 398.0 | 311.7 | 34.5k | 31.9k |
| Sentinel of Winter | Rogue-Subtlety | Secret Technique (Ancient Arts) | 7.66M | 3.87M | 3.79M | 12 % | 8 % | 27.0 | 15.7 | 283.7k | 246.6k |
| stairs and causeway | Rogue-Subtlety | Lingering Shadow | 5.42M | 1.75M | 3.68M | 7 % | 6 % | 445.0 | 213.0 | 12.2k | 8193.6 |
| stairs and causeway | Rogue-Subtlety | Black Powder (Shadowed Finishers) | 4.81M | 1.50M | 3.31M | 7 % | 5 % | 156.0 | 74.5 | 30.8k | 20.2k |
| The Hoardmonger | DeathKnight-Blood | Death Strike | 8.23M | 4.98M | 3.25M | 32 % | 28 % | 126.0 | 74.1 | 65.3k | 67.2k |
| Nalorakk | Shaman-Elemental | Elemental Blast | 6.21M | 3.04M | 3.17M | 16 % | 8 % | 29.0 | 21.2 | 214.3k | 143.3k |
| stairs and causeway | Rogue-Subtlety | Black Powder (Ancient Arts) | 4.64M | 1.52M | 3.11M | 6 % | 5 % | 66.0 | 32.1 | 70.3k | 47.3k |
| Sentinel of Winter | Rogue-Subtlety | Nimble Flurry | 9.62M | 6.56M | 3.07M | 15 % | 14 % | 1024.0 | 646.8 | 9398.7 | 10.1k |
| second gather | Rogue-Subtlety | Black Powder | 10.71M | 7.72M | 2.98M | 16 % | 15 % | 169.0 | 150.1 | 63.3k | 51.5k |
| stairs and causeway | Shaman-Elemental | Earthquake | 10.95M | 8.00M | 2.96M | 27 % | 24 % | 507.0 | 360.5 | 21.6k | 22.2k |
| The Hoardmonger | Warrior-Arms | Bladestorm | 4.86M | 1.93M | 2.93M | 16 % | 8 % | 118.0 | 47.1 | 41.2k | 40.9k |
| The Hoardmonger | Shaman-Elemental | Lava Burst | 8.58M | 5.67M | 2.92M | 23 % | 22 % | 145.0 | 102.0 | 59.2k | 55.6k |
| Sentinel of Winter | Rogue-Subtlety | Secret Technique | 7.90M | 5.09M | 2.81M | 13 % | 11 % | 77.0 | 52.6 | 102.6k | 96.7k |
| Sentinel of Winter | Shaman-Elemental | Lava Burst | 10.01M | 7.21M | 2.81M | 23 % | 16 % | 181.0 | 137.7 | 55.3k | 52.3k |
| The Hoardmonger | Shaman-Elemental | Stormfury | 3.21M | 533.9k | 2.67M | 9 % | 2 % | 42.0 | 9.29 | 76.4k | 57.5k |
| The Hoardmonger | Shaman-Elemental | Chain Lightning | 5.82M | 3.15M | 2.67M | 16 % | 12 % | 166.0 | 91.2 | 35.1k | 34.5k |
| stairs and causeway | Rogue-Subtlety | Shadow Blades | 4.78M | 2.13M | 2.65M | 6 % | 7 % | 364.0 | 206.0 | 13.1k | 10.4k |
| second gather | Rogue-Subtlety | Nimble Flurry | 11.39M | 8.75M | 2.64M | 17 % | 16 % | 954.0 | 968.1 | 11.9k | 9038.3 |
| The Hoardmonger | Rogue-Subtlety | Secret Technique | 6.08M | 3.59M | 2.49M | 12 % | 12 % | 54.0 | 31.4 | 112.6k | 114.5k |
| first gather | Rogue-Subtlety | Black Powder (Shadowed Finishers) | 7.04M | 4.58M | 2.46M | 7 % | 5 % | 319.1 | 231.6 | 22.1k | 19.8k |
| valley | Rogue-Subtlety | Black Powder | 14.93M | 12.50M | 2.42M | 16 % | 15 % | 327.0 | 269.0 | 45.6k | 46.5k |
| first gather | Rogue-Subtlety | Nimble Flurry | 15.51M | 13.09M | 2.42M | 15 % | 15 % | 1442.8 | 1545.8 | 10.8k | 8470.3 |

### start: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| DeathKnight-Blood | Death's Caress | 0.00 | 3175.2 | -3175.2 | - | 13 % | 0.00 | 1.21 | - | 2614.9 |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 5490.0 | -5490.0 | - | 23 % | 0.00 | 1.00 | - | 5490.0 |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 6519.4 | -6519.4 | - | 27 % | 0.00 | 1.00 | - | 6519.4 |
| DeathKnight-Blood | Void Eruption | 0.00 | 8939.6 | -8939.6 | - | 37 % | 0.00 | 2.07 | - | 4315.7 |

### first gather: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Rogue-Subtlety | Black Powder | 15.85M | 11.12M | 4.73M | 15 % | 12 % | 319.1 | 234.5 | 49.6k | 47.4k |
| Rogue-Subtlety | Black Powder (Shadowed Finishers) | 7.04M | 4.58M | 2.46M | 7 % | 5 % | 319.1 | 231.6 | 22.1k | 19.8k |
| Rogue-Subtlety | Nimble Flurry | 15.51M | 13.09M | 2.42M | 15 % | 15 % | 1442.8 | 1545.8 | 10.8k | 8470.3 |
| Warrior-Arms | Execute | 5.80M | 3.94M | 1.86M | 8 % | 6 % | 39.0 | 27.3 | 148.6k | 144.4k |
| Rogue-Subtlety | Lingering Shadow | 7.16M | 5.66M | 1.50M | 7 % | 6 % | 855.4 | 656.6 | 8371.1 | 8622.3 |
| Rogue-Subtlety | Secret Technique (Ancient Arts) | 10.40M | 9.20M | 1.20M | 10 % | 10 % | 45.0 | 48.6 | 231.1k | 189.4k |
| DeathKnight-Blood | Perfected Guillotine | 1.04M | 0.00 | 1.04M | 3 % | 0 % | 14.3 | 0.00 | 73.0k | - |
| Warrior-Arms | Heroic Strike | 3.54M | 2.50M | 1.04M | 5 % | 4 % | 18.1 | 11.2 | 195.1k | 223.0k |
| Warrior-Arms | Mortal Strike | 3.29M | 2.32M | 970.9k | 4 % | 3 % | 27.5 | 21.1 | 119.6k | 109.7k |
| Rogue-Subtlety | Secret Technique | 13.63M | 12.71M | 918.6k | 13 % | 14 % | 133.0 | 152.9 | 102.5k | 83.1k |
| Rogue-Subtlety | Shadow Blades | 7.02M | 6.12M | 891.3k | 7 % | 7 % | 612.0 | 474.9 | 11.5k | 12.9k |
| Warrior-Arms | Cleave | 8.95M | 8.07M | 879.2k | 12 % | 12 % | 193.9 | 192.4 | 46.2k | 42.0k |
| Shaman-Elemental | Stormfury | 4.38M | 3.58M | 808.0k | 6 % | 4 % | 120.0 | 88.5 | 36.5k | 40.4k |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 1.97M | 1.37M | 599.5k | 2 % | 2 % | 23.1 | 24.9 | 85.1k | 55.1k |
| Rogue-Subtlety | Eviscerate (Ancient Arts) | 1.19M | 607.9k | 584.2k | 1 % | 1 % | 4.86 | 4.14 | 245.4k | 146.7k |
| Rogue-Subtlety | Lashe Macabre | 1.85M | 1.31M | 547.8k | 2 % | 1 % | 22.0 | 22.0 | 84.3k | 59.4k |
| Paladin-Holy | Acidbrood Scourge | 526.6k | 0.00 | 526.6k | 4 % | 0 % | 74.0 | 0.00 | 7116.0 | - |
| Warrior-Arms | Dreadnaught | 5.80M | 5.41M | 387.3k | 8 % | 8 % | 190.8 | 186.0 | 30.4k | 29.1k |
| Warrior-Arms | Slayer's Strike | 2.47M | 2.09M | 378.8k | 3 % | 3 % | 24.6 | 21.7 | 100.5k | 96.3k |
| Warrior-Arms | Bladestorm | 13.64M | 13.27M | 368.8k | 19 % | 19 % | 435.0 | 412.6 | 31.3k | 32.2k |
| DeathKnight-Blood | Melee | 1.71M | 1.36M | 357.4k | 4 % | 3 % | 196.1 | 173.2 | 8734.4 | 7827.5 |
| Warrior-Arms | Void Eruption | 1.05M | 714.0k | 333.7k | 1 % | 1 % | 128.9 | 108.0 | 8130.8 | 6610.8 |
| Warrior-Arms | Perfected Guillotine | 1.61M | 1.34M | 276.8k | 2 % | 2 % | 13.7 | 12.8 | 117.8k | 104.7k |
| Rogue-Subtlety | Goremaw's Bite | 1.30M | 1.03M | 275.1k | 1 % | 1 % | 51.3 | 42.6 | 25.4k | 24.1k |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 5.65M | 5.38M | 274.7k | 5 % | 6 % | 67.7 | 801.1 | 83.5k | 6711.4 |
| Warrior-Arms | Venomfang Burst | 1.23M | 979.6k | 251.5k | 2 % | 1 % | 251.7 | 216.9 | 4891.1 | 4517.4 |
| Warrior-Arms | Deep Wounds | 1.65M | 1.41M | 240.4k | 2 % | 2 % | 208.1 | 187.5 | 7939.8 | 7531.7 |
| Shaman-Elemental | Meteor | 1.14M | 915.0k | 226.4k | 1 % | 1 % | 8.00 | 7.64 | 142.7k | 119.7k |
| Warrior-Arms | Rend | 2.95M | 2.73M | 221.0k | 4 % | 4 % | 425.0 | 419.1 | 6939.4 | 6510.1 |
| Shaman-Elemental | Fire Blast | 914.9k | 701.6k | 213.3k | 1 % | 1 % | 11.0 | 9.50 | 83.2k | 73.9k |
| DeathKnight-Blood | Death Strike | 8.43M | 8.22M | 212.7k | 21 % | 16 % | 132.6 | 113.9 | 63.6k | 72.2k |
| Warrior-Arms | Overpower | 2.48M | 2.27M | 212.2k | 3 % | 3 % | 20.4 | 18.7 | 122.0k | 121.4k |
| Shaman-Elemental | Lava Burst Overload | 2.57M | 2.38M | 196.3k | 3 % | 3 % | 60.4 | 68.9 | 42.6k | 34.5k |
| DeathKnight-Blood | Venomfang Burst | 554.6k | 402.8k | 151.8k | 1 % | 1 % | 204.0 | 137.0 | 2718.8 | 2940.1 |
| Rogue-Subtlety | Eviscerate | 214.7k | 100.9k | 113.8k | 0 % | 0 % | 3.00 | 1.36 | 71.6k | 74.4k |
| Shaman-Elemental | Flame Shock | 2.42M | 2.30M | 113.6k | 3 % | 3 % | 364.1 | 383.4 | 6637.8 | 6007.5 |
| DeathKnight-Blood | Blood Draw | 145.9k | 33.4k | 112.5k | 0 % | 0 % | 14.0 | 2.71 | 10.4k | 12.3k |
| Paladin-Holy | Divine Guidance | 611.1k | 510.6k | 100.5k | 4 % | 3 % | 99.4 | 136.9 | 6146.3 | 3731.0 |
| DeathKnight-Blood | Venomfang | 143.6k | 83.8k | 59.8k | 0 % | 0 % | 96.4 | 68.6 | 1489.0 | 1220.2 |
| Rogue-Subtlety | Eviscerate (Shadowed Finishers) | 83.9k | 32.0k | 51.9k | 0 % | 0 % | 3.00 | 1.21 | 28.0k | 26.3k |
| Rogue-Subtlety | Shadowstrike | 101.8k | 53.7k | 48.1k | 0 % | 0 % | 2.00 | 0.86 | 50.9k | 62.6k |
| Shaman-Elemental | Rune of Unleashed Fire | 77.7k | 33.3k | 44.4k | 0 % | 0 % | 13.5 | 12.1 | 5755.1 | 2745.0 |
| Rogue-Subtlety | Backstab | 80.1k | 40.3k | 39.8k | 0 % | 0 % | 4.79 | 2.43 | 16.7k | 16.6k |
| DeathKnight-Blood | Rune of Void-Touched Orbs | 35.2k | 0.00 | 35.2k | 0 % | 0 % | 12.4 | 0.00 | 2849.4 | - |
| Rogue-Subtlety | Instant Poison | 330.2k | 295.6k | 34.6k | 0 % | 0 % | 317.5 | 322.4 | 1039.9 | 916.9 |
| Warrior-Arms | Rune of Unleashed Fire | 108.9k | 75.1k | 33.8k | 0 % | 0 % | 19.0 | 14.1 | 5732.1 | 5339.6 |
| Rogue-Subtlety | Unseen Blade | 989.1k | 960.3k | 28.8k | 1 % | 1 % | 18.7 | 19.9 | 52.9k | 48.2k |
| Shaman-Elemental | Immolate | 123.5k | 96.0k | 27.5k | 0 % | 0 % | 14.0 | 9.43 | 8821.9 | 10.2k |
| Rogue-Subtlety | Rune of Unleashed Fire | 62.1k | 34.7k | 27.4k | 0 % | 0 % | 10.8 | 12.6 | 5759.6 | 2744.8 |
| Paladin-Holy | Judgment | 391.5k | 365.0k | 26.5k | 3 % | 2 % | 8.07 | 8.29 | 48.5k | 44.1k |
| DeathKnight-Blood | Rune of Lingering | 53.8k | 32.5k | 21.2k | 0 % | 0 % | 73.9 | 92.6 | 727.5 | 351.5 |
| Warrior-Arms | Rune of Lingering | 47.0k | 29.4k | 17.6k | 0 % | 0 % | 131.1 | 85.4 | 358.2 | 344.0 |
| Warrior-Arms | Venomfang | 213.7k | 200.9k | 12.9k | 0 % | 0 % | 98.1 | 101.2 | 2179.5 | 1984.8 |
| Shaman-Elemental | Melee | 8707.6 | 1227.5 | 7480.1 | 0 % | 0 % | 9.14 | 2.79 | 952.4 | 440.6 |
| Warrior-Arms | Colossus Smash | 602.5k | 597.7k | 4729.9 | 1 % | 1 % | 24.0 | 28.1 | 25.1k | 21.2k |
| Shaman-Elemental | Rune of Lingering | 31.0k | 27.4k | 3579.4 | 0 % | 0 % | 86.2 | 80.0 | 359.8 | 343.0 |
| DeathKnight-Blood | Gnaw | 21.0 | 0.00 | 21.0 | 0 % | 0 % | 1.00 | 0.00 | 21.0 | - |
| DeathKnight-Blood | Gorefiend's Grasp | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 2.00 | 0.00 | 0.00 | - |
| DeathKnight-Blood | Tightening Grasp | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| Warrior-Arms | Storm Bolt | 0.00 | 248.9 | -248.9 | 0 % | 0 % | 0.00 | 0.14 | - | 1742.0 |
| Shaman-Elemental | Flametongue Attack | 0.00 | 330.6 | -330.6 | 0 % | 0 % | 0.00 | 2.00 | - | 165.3 |
| Rogue-Subtlety | Shuriken Toss | 0.00 | 407.1 | -407.1 | 0 % | 0 % | 0.00 | 0.29 | - | 1425.0 |
| Rogue-Subtlety | Goremaw's Bite (Shadow Clone) | 0.00 | 1543.9 | -1543.9 | 0 % | 0 % | 0.00 | 0.07 | - | 21.6k |
| Warrior-Arms | Charge | 2878.0 | 4502.0 | -1624.0 | 0 % | 0 % | 2.00 | 2.50 | 1439.0 | 1800.8 |
| Warrior-Arms | Impending Victory | 0.00 | 1777.1 | -1777.1 | 0 % | 0 % | 0.00 | 0.21 | - | 8293.3 |
| Shaman-Elemental | Lightning Shield | 1367.0 | 3530.1 | -2163.1 | 0 % | 0 % | 1.00 | 1.00 | 1367.0 | 3530.1 |
| Shaman-Elemental | Elemental Blast Overload | 0.00 | 2213.6 | -2213.6 | 0 % | 0 % | 0.00 | 0.07 | - | 31.0k |
| Rogue-Subtlety | Shiv | 14.8k | 19.8k | -4950.5 | 0 % | 0 % | 1.00 | 2.64 | 14.8k | 7477.3 |
| Rogue-Subtlety | Rune of Lingering | 21.9k | 27.1k | -5264.4 | 0 % | 0 % | 60.7 | 79.1 | 360.0 | 343.0 |
| DeathKnight-Blood | Claw | 40.9k | 46.4k | -5481.9 | 0 % | 0 % | 28.0 | 30.5 | 1460.3 | 1520.3 |
| Warrior-Arms | Heroic Leap | 0.00 | 5659.9 | -5659.9 | 0 % | 0 % | 0.00 | 1.86 | - | 3047.7 |
| Shaman-Elemental | Lightning Bolt Overload | 0.00 | 6127.2 | -6127.2 | 0 % | 0 % | 0.00 | 0.14 | - | 42.9k |
| Paladin-Holy | Lesser Weapon | 417.2k | 424.3k | -7129.2 | 3 % | 2 % | 22.8 | 22.4 | 18.3k | 19.0k |
| Shaman-Elemental | Lightning Bolt | 11.1k | 19.6k | -8512.8 | 0 % | 0 % | 0.50 | 0.21 | 22.3k | 91.7k |
| DeathKnight-Blood | Death's Caress | 6706.0 | 16.1k | -9347.1 | 0 % | 0 % | 2.00 | 5.64 | 3353.0 | 2844.9 |
| Paladin-Holy | Rune of Lingering | 6460.3 | 16.1k | -9611.7 | 0 % | 0 % | 18.1 | 46.9 | 356.1 | 343.0 |
| Warrior-Arms | Shockwave | 0.00 | 11.6k | -11.6k | 0 % | 0 % | 0.00 | 5.57 | - | 2079.3 |
| DeathKnight-Blood | Marrowrend | 89.8k | 103.6k | -13.8k | 0 % | 0 % | 9.00 | 6.50 | 9980.4 | 15.9k |
| Paladin-Holy | Rune of Unleashed Fire | 20.8k | 39.6k | -18.8k | 0 % | 0 % | 3.64 | 7.21 | 5709.5 | 5490.4 |
| DeathKnight-Blood | Devour Morsel | 139.0k | 158.1k | -19.1k | 0 % | 0 % | 15.0 | 13.6 | 9266.3 | 11.6k |
| Rogue-Subtlety | Void Eruption | 582.9k | 607.1k | -24.1k | 1 % | 1 % | 87.9 | 87.6 | 6634.9 | 6926.4 |
| Shaman-Elemental | Call Lightning | 52.6k | 85.4k | -32.8k | 0 % | 0 % | 2.00 | 2.00 | 26.3k | 42.7k |
| Paladin-Holy | Melee | 43.4k | 80.8k | -37.4k | 0 % | 0 % | 15.4 | 33.5 | 2826.4 | 2412.4 |
| Rogue-Subtlety | Breath of Corruption | 115.8k | 155.6k | -39.8k | 0 % | 0 % | 3.64 | 5.57 | 31.8k | 27.9k |
| Rogue-Subtlety | Devour Morsel | 212.9k | 254.0k | -41.1k | 0 % | 0 % | 9.00 | 11.1 | 23.7k | 22.9k |
| Warrior-Arms | Earth Bolt (creature's spell) | 0.00 | 51.7k | -51.7k | 0 % | 0 % | 0.00 | 0.07 | - | 724.4k |
| Shaman-Elemental | Wind Gust | 157.7k | 227.4k | -69.7k | 0 % | 0 % | 5.00 | 7.07 | 31.5k | 32.2k |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 72.2k | -72.2k | 0 % | 0 % | 0.00 | 13.1 | - | 5490.2 |
| Rogue-Subtlety | Melee | 936.2k | 1.01M | -78.0k | 1 % | 1 % | 232.4 | 207.0 | 4027.8 | 4899.3 |
| Paladin-Holy | Hammer of Wrath | 360.7k | 446.9k | -86.2k | 2 % | 2 % | 3.00 | 3.79 | 120.2k | 118.1k |
| Paladin-Holy | Holy Shock | 161.6k | 266.6k | -105.0k | 1 % | 1 % | 3.14 | 8.43 | 51.4k | 31.6k |
| Rogue-Subtlety | Shuriken Storm | 6.13M | 6.24M | -106.7k | 6 % | 7 % | 226.7 | 257.3 | 27.0k | 24.2k |
| Warrior-Arms | Melee | 1.15M | 1.26M | -114.7k | 2 % | 2 % | 35.4 | 42.4 | 32.5k | 29.8k |
| Shaman-Elemental | Elemental Blast | 214.2k | 335.4k | -121.2k | 0 % | 0 % | 9.00 | 11.6 | 23.8k | 28.8k |
| Shaman-Elemental | Void Eruption | 380.5k | 542.4k | -161.9k | 0 % | 1 % | 62.4 | 88.2 | 6095.7 | 6149.0 |
| Warrior-Arms | Rotten Supplies (creature's spell) | 0.00 | 165.9k | -165.9k | 0 % | 0 % | 0.00 | 0.71 | - | 232.3k |
| DeathKnight-Blood | Death and Decay | 1.32M | 1.53M | -201.3k | 3 % | 3 % | 696.6 | 676.4 | 1900.3 | 2254.7 |
| Paladin-Holy | Shining Righteousness | 442.9k | 696.9k | -254.0k | 3 % | 3 % | 12.5 | 17.2 | 35.4k | 40.5k |
| Warrior-Arms | Concussive Slam | 2.38M | 2.66M | -278.1k | 3 % | 4 % | 177.1 | 187.9 | 13.4k | 14.2k |
| DeathKnight-Blood | Bloody Demise | 1.28M | 1.56M | -281.8k | 3 % | 3 % | 24.0 | 22.2 | 53.5k | 70.4k |
| Paladin-Holy | Consecration | 2.17M | 2.46M | -284.1k | 15 % | 12 % | 2074.3 | 2485.9 | 1047.0 | 987.9 |
| Shaman-Elemental | Chain Lightning Overload | 3.48M | 3.86M | -387.4k | 4 % | 5 % | 245.4 | 253.4 | 14.2k | 15.2k |
| Shaman-Elemental | Acidbrood Scourge | 0.00 | 459.9k | -459.9k | 0 % | 1 % | 0.00 | 55.4 | - | 8297.9 |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 469.7k | -469.7k | 0 % | 1 % | 0.00 | 81.4 | - | 5768.3 |
| DeathKnight-Blood | Infliction of Sorrow | 618.7k | 1.11M | -490.9k | 2 % | 2 % | 45.3 | 63.7 | 13.7k | 17.4k |
| DeathKnight-Blood | Void Eruption | 0.00 | 569.0k | -569.0k | 0 % | 1 % | 0.00 | 124.4 | - | 4573.3 |
| Rogue-Subtlety | Acidbrood Scourge | 0.00 | 631.1k | -631.1k | 0 % | 1 % | 0.00 | 68.6 | - | 9193.6 |
| Shaman-Elemental | Voltaic Blaze | 3.07M | 3.73M | -666.9k | 4 % | 4 % | 39.1 | 45.6 | 78.3k | 81.8k |
| Shaman-Elemental | Lava Burst | 6.85M | 7.54M | -688.9k | 9 % | 9 % | 100.9 | 132.1 | 67.8k | 57.0k |
| Warrior-Arms | Acidbrood Scourge | 0.00 | 726.1k | -726.1k | 0 % | 1 % | 0.00 | 80.9 | - | 8972.4 |
| Warrior-Arms | Slam | 1.03M | 1.79M | -756.9k | 1 % | 3 % | 11.0 | 19.4 | 93.5k | 92.2k |
| DeathKnight-Blood | Corrupted Blood | 1.24M | 2.10M | -856.4k | 3 % | 4 % | 41.0 | 46.6 | 30.3k | 45.1k |
| Rogue-Subtlety | Black Powder (Ancient Arts) | 5.55M | 6.46M | -918.1k | 5 % | 7 % | 137.0 | 140.5 | 40.5k | 46.0k |
| DeathKnight-Blood | The Blood is Life | 4.48M | 5.50M | -1.02M | 11 % | 11 % | 19.0 | 16.7 | 235.8k | 329.0k |
| Warrior-Arms | Reap the Storm | 13.21M | 14.27M | -1.06M | 18 % | 21 % | 180.1 | 190.6 | 73.3k | 74.9k |
| DeathKnight-Blood | Blood Plague | 4.46M | 5.77M | -1.30M | 11 % | 11 % | 1007.1 | 1146.5 | 4432.6 | 5031.0 |
| Paladin-Holy | Sacred Weapon | 2.71M | 4.14M | -1.43M | 19 % | 21 % | 245.9 | 380.4 | 11.0k | 10.9k |
| Shaman-Elemental | Chain Lightning | 12.53M | 14.11M | -1.58M | 16 % | 16 % | 343.4 | 406.6 | 36.5k | 34.7k |
| Paladin-Holy | Forge's Reckoning | 2.45M | 4.19M | -1.74M | 17 % | 21 % | 52.0 | 103.9 | 47.1k | 40.3k |
| DeathKnight-Blood | Vampiric Strike | 3.81M | 5.63M | -1.82M | 9 % | 11 % | 203.2 | 258.2 | 18.7k | 21.8k |
| Shaman-Elemental | Earthquake Overload | 9.02M | 10.89M | -1.87M | 11 % | 13 % | 1971.3 | 2506.0 | 4574.8 | 4346.3 |
| DeathKnight-Blood | Heart Strike | 2.50M | 4.62M | -2.12M | 6 % | 9 % | 89.7 | 125.3 | 27.9k | 36.9k |
| Paladin-Holy | Shield of the Righteous | 4.22M | 6.38M | -2.16M | 29 % | 32 % | 122.6 | 178.5 | 34.5k | 35.8k |
| Shaman-Elemental | Earthquake | 31.57M | 33.74M | -2.18M | 40 % | 39 % | 1343.6 | 1457.4 | 23.5k | 23.2k |
| DeathKnight-Blood | Blood Boil | 8.32M | 11.63M | -3.31M | 21 % | 23 % | 490.4 | 513.6 | 17.0k | 22.7k |

### second gather: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Shaman-Elemental | Chain Lightning | 13.74M | 9.93M | 3.80M | 27 % | 19 % | 398.0 | 311.7 | 34.5k | 31.9k |
| Rogue-Subtlety | Black Powder | 10.71M | 7.72M | 2.98M | 16 % | 15 % | 169.0 | 150.1 | 63.3k | 51.5k |
| Rogue-Subtlety | Nimble Flurry | 11.39M | 8.75M | 2.64M | 17 % | 16 % | 954.0 | 968.1 | 11.9k | 9038.3 |
| Rogue-Subtlety | Secret Technique | 7.73M | 5.92M | 1.81M | 11 % | 11 % | 74.0 | 77.1 | 104.4k | 76.7k |
| Rogue-Subtlety | Shadow Blades | 5.33M | 3.64M | 1.69M | 8 % | 7 % | 443.0 | 274.1 | 12.0k | 13.3k |
| Rogue-Subtlety | Black Powder (Shadowed Finishers) | 4.60M | 3.18M | 1.42M | 7 % | 6 % | 169.0 | 146.2 | 27.2k | 21.8k |
| Rogue-Subtlety | Lingering Shadow | 4.63M | 3.25M | 1.37M | 7 % | 6 % | 427.0 | 404.5 | 10.8k | 8042.7 |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 3.95M | 2.67M | 1.28M | 6 % | 5 % | 33.0 | 383.4 | 119.7k | 6958.1 |
| DeathKnight-Blood | The Blood is Life | 2.73M | 1.64M | 1.08M | 10 % | 5 % | 8.00 | 7.50 | 340.8k | 219.1k |
| Shaman-Elemental | Stormfury | 3.37M | 2.47M | 893.7k | 7 % | 5 % | 73.0 | 57.5 | 46.1k | 43.0k |
| DeathKnight-Blood | Corrupted Blood | 1.54M | 736.8k | 802.2k | 6 % | 2 % | 42.0 | 17.5 | 36.6k | 42.1k |
| Rogue-Subtlety | Shuriken Storm | 3.95M | 3.26M | 690.6k | 6 % | 6 % | 135.0 | 145.4 | 29.3k | 22.4k |
| Warrior-Arms | Heroic Strike | 3.03M | 2.46M | 567.4k | 7 % | 5 % | 14.0 | 11.4 | 216.4k | 215.5k |
| Rogue-Subtlety | Black Powder (Ancient Arts) | 3.91M | 3.36M | 552.5k | 6 % | 6 % | 71.0 | 70.2 | 55.1k | 47.8k |
| Rogue-Subtlety | Eviscerate (Ancient Arts) | 946.8k | 446.9k | 499.9k | 1 % | 1 % | 4.00 | 4.07 | 236.7k | 109.8k |
| Warrior-Arms | Mortal Strike | 2.55M | 2.06M | 490.2k | 6 % | 4 % | 23.0 | 21.1 | 110.9k | 97.8k |
| Rogue-Subtlety | Lashe Macabre | 1.37M | 893.1k | 480.6k | 2 % | 2 % | 21.0 | 16.2 | 65.4k | 55.1k |
| DeathKnight-Blood | Perfected Guillotine | 365.1k | 0.00 | 365.1k | 1 % | 0 % | 9.00 | 0.00 | 40.6k | - |
| Shaman-Elemental | Lava Burst | 6.62M | 6.28M | 343.0k | 13 % | 12 % | 131.0 | 122.2 | 50.6k | 51.4k |
| Shaman-Elemental | Meteor | 981.7k | 726.1k | 255.6k | 2 % | 1 % | 8.00 | 7.07 | 122.7k | 102.7k |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 1.40M | 1.16M | 242.2k | 2 % | 2 % | 18.0 | 22.7 | 77.7k | 50.9k |
| DeathKnight-Blood | Venomfang Burst | 388.4k | 217.3k | 171.0k | 1 % | 1 % | 154.0 | 80.2 | 2521.8 | 2709.4 |
| Shaman-Elemental | Fire Blast | 432.3k | 295.0k | 137.3k | 1 % | 1 % | 7.00 | 4.93 | 61.8k | 59.9k |
| Rogue-Subtlety | Unseen Blade | 829.8k | 705.5k | 124.3k | 1 % | 1 % | 17.0 | 16.1 | 48.8k | 43.7k |
| Paladin-Holy | Judgment | 394.5k | 290.2k | 104.3k | 6 % | 4 % | 6.00 | 6.07 | 65.7k | 47.8k |
| Shaman-Elemental | Lava Burst Overload | 1.91M | 1.82M | 83.3k | 4 % | 3 % | 53.0 | 61.6 | 36.0k | 29.6k |
| Paladin-Holy | Acidbrood Scourge | 82.1k | 0.00 | 82.1k | 1 % | 0 % | 11.0 | 0.00 | 7467.5 | - |
| Warrior-Arms | Colossus Smash | 544.4k | 473.5k | 71.0k | 1 % | 1 % | 19.0 | 20.7 | 28.7k | 22.9k |
| Rogue-Subtlety | Devour Morsel | 232.4k | 171.8k | 60.5k | 0 % | 0 % | 9.00 | 8.64 | 25.8k | 19.9k |
| DeathKnight-Blood | Venomfang | 119.1k | 68.3k | 50.8k | 0 % | 0 % | 102.0 | 62.2 | 1167.5 | 1097.5 |
| Rogue-Subtlety | Breath of Corruption | 111.6k | 77.1k | 34.4k | 0 % | 0 % | 4.00 | 3.21 | 27.9k | 24.0k |
| Rogue-Subtlety | Backstab | 35.4k | 8851.4 | 26.5k | 0 % | 0 % | 2.00 | 0.50 | 17.7k | 17.7k |
| Shaman-Elemental | Immolate | 82.1k | 56.2k | 25.9k | 0 % | 0 % | 9.00 | 6.00 | 9125.0 | 9367.9 |
| Rogue-Subtlety | Rune of Unleashed Fire | 57.5k | 33.2k | 24.4k | 0 % | 0 % | 10.0 | 11.6 | 5753.7 | 2849.2 |
| DeathKnight-Blood | Rune of Void-Touched Orbs | 23.5k | 0.00 | 23.5k | 0 % | 0 % | 8.00 | 0.00 | 2939.1 | - |
| Rogue-Subtlety | Instant Poison | 171.4k | 149.7k | 21.7k | 0 % | 0 % | 178.0 | 190.8 | 962.9 | 784.8 |
| Rogue-Subtlety | Melee | 592.0k | 571.7k | 20.3k | 1 % | 1 % | 146.0 | 126.8 | 4054.6 | 4509.2 |
| Warrior-Arms | Venomfang | 208.1k | 188.6k | 19.5k | 0 % | 0 % | 104.0 | 101.3 | 2000.6 | 1861.6 |
| Shaman-Elemental | Call Lightning | 86.6k | 72.0k | 14.6k | 0 % | 0 % | 2.00 | 2.00 | 43.3k | 36.0k |
| Warrior-Arms | Impending Victory | 17.5k | 3574.9 | 13.9k | 0 % | 0 % | 2.00 | 0.57 | 8759.0 | 6256.1 |
| DeathKnight-Blood | Rune of Lingering | 39.8k | 31.3k | 8401.6 | 0 % | 0 % | 54.0 | 85.7 | 736.1 | 365.7 |
| Shaman-Elemental | Rune of Unleashed Fire | 46.0k | 40.5k | 5576.9 | 0 % | 0 % | 8.00 | 14.2 | 5756.0 | 2847.2 |
| Paladin-Holy | Rune of Unleashed Fire | 34.4k | 30.4k | 3917.8 | 1 % | 0 % | 6.00 | 5.36 | 5726.0 | 5681.8 |
| Rogue-Subtlety | Shiv | 8149.0 | 5805.4 | 2343.6 | 0 % | 0 % | 1.00 | 1.00 | 8149.0 | 5805.4 |
| DeathKnight-Blood | Marrowrend | 93.5k | 91.6k | 1946.0 | 0 % | 0 % | 8.00 | 6.50 | 11.7k | 14.1k |
| Shaman-Elemental | Flametongue Attack | 0.00 | 543.0 | -543.0 | 0 % | 0 % | 0.00 | 2.93 | - | 185.4 |
| Warrior-Arms | Storm Bolt | 0.00 | 605.6 | -605.6 | 0 % | 0 % | 0.00 | 0.14 | - | 4239.5 |
| Shaman-Elemental | Melee | 0.00 | 949.5 | -949.5 | 0 % | 0 % | 0.00 | 3.00 | - | 316.5 |
| Rogue-Subtlety | Rune of Lingering | 22.7k | 23.7k | -992.9 | 0 % | 0 % | 63.0 | 66.6 | 359.7 | 355.3 |
| Warrior-Arms | Rune of Unleashed Fire | 74.3k | 75.4k | -1120.8 | 0 % | 0 % | 13.0 | 13.7 | 5713.5 | 5497.6 |
| Rogue-Subtlety | Goremaw's Bite (Shadow Clone) | 0.00 | 1196.6 | -1196.6 | 0 % | 0 % | 0.00 | 0.07 | - | 16.8k |
| Paladin-Holy | Rune of Lingering | 10.4k | 11.6k | -1214.8 | 0 % | 0 % | 29.0 | 32.6 | 357.3 | 354.7 |
| Warrior-Arms | Rune of Lingering | 29.2k | 31.2k | -2016.4 | 0 % | 0 % | 82.0 | 87.9 | 356.3 | 355.5 |
| Rogue-Subtlety | Shuriken Toss | 0.00 | 2130.5 | -2130.5 | 0 % | 0 % | 0.00 | 1.36 | - | 1569.8 |
| DeathKnight-Blood | Claw | 0.00 | 2398.5 | -2398.5 | 0 % | 0 % | 0.00 | 1.71 | - | 1399.1 |
| Shaman-Elemental | Lightning Bolt Overload | 0.00 | 2566.6 | -2566.6 | 0 % | 0 % | 0.00 | 0.14 | - | 18.0k |
| Warrior-Arms | Charge | 1026.0 | 3811.6 | -2785.6 | 0 % | 0 % | 1.00 | 2.07 | 1026.0 | 1840.1 |
| Shaman-Elemental | Lightning Shield | 0.00 | 4804.9 | -4804.9 | 0 % | 0 % | 0.00 | 1.36 | - | 3540.5 |
| Warrior-Arms | Shockwave | 0.00 | 4883.8 | -4883.8 | 0 % | 0 % | 0.00 | 2.07 | - | 2357.7 |
| Warrior-Arms | Heroic Leap | 0.00 | 5210.9 | -5210.9 | 0 % | 0 % | 0.00 | 2.57 | - | 2026.5 |
| Rogue-Subtlety | Eviscerate | 169.6k | 177.0k | -7350.1 | 0 % | 0 % | 2.00 | 2.93 | 84.8k | 60.4k |
| DeathKnight-Blood | Death's Caress | 2515.0 | 10.5k | -8006.7 | 0 % | 0 % | 1.00 | 3.21 | 2515.0 | 3273.4 |
| Shaman-Elemental | Lightning Bolt | 0.00 | 11.8k | -11.8k | 0 % | 0 % | 0.00 | 0.14 | - | 82.7k |
| Shaman-Elemental | Rune of Lingering | 16.9k | 30.0k | -13.1k | 0 % | 0 % | 47.0 | 84.3 | 359.6 | 355.6 |
| Paladin-Holy | Divine Guidance | 430.9k | 444.1k | -13.2k | 7 % | 6 % | 41.0 | 56.2 | 10.5k | 7899.5 |
| Rogue-Subtlety | Shadowstrike | 30.9k | 45.3k | -14.4k | 0 % | 0 % | 1.00 | 0.64 | 30.9k | 70.5k |
| DeathKnight-Blood | Devour Morsel | 83.2k | 107.2k | -24.0k | 0 % | 0 % | 10.0 | 9.93 | 8319.1 | 10.8k |
| Shaman-Elemental | Wind Gust | 101.5k | 135.2k | -33.7k | 0 % | 0 % | 4.00 | 4.86 | 25.4k | 27.8k |
| Warrior-Arms | Perfected Guillotine | 1.40M | 1.44M | -34.5k | 3 % | 3 % | 15.0 | 13.9 | 93.4k | 103.1k |
| DeathKnight-Blood | Bloody Demise | 1.00M | 1.04M | -34.7k | 4 % | 3 % | 17.0 | 15.4 | 58.9k | 67.4k |
| Paladin-Holy | Holy Shock | 108.7k | 145.3k | -36.6k | 2 % | 2 % | 4.00 | 4.86 | 27.2k | 29.9k |
| Paladin-Holy | Lesser Weapon | 141.8k | 183.4k | -41.6k | 2 % | 2 % | 10.0 | 11.4 | 14.2k | 16.2k |
| Paladin-Holy | Melee | 18.5k | 61.1k | -42.6k | 0 % | 1 % | 9.00 | 27.1 | 2054.9 | 2251.9 |
| DeathKnight-Blood | Earth Bolt (creature's spell) | 0.00 | 50.5k | -50.5k | 0 % | 0 % | 0.00 | 0.07 | - | 706.8k |
| Warrior-Arms | Earth Bolt (creature's spell) | 0.00 | 51.4k | -51.4k | 0 % | 0 % | 0.00 | 0.07 | - | 719.6k |
| Rogue-Subtlety | Eviscerate (Shadowed Finishers) | 23.2k | 74.7k | -51.6k | 0 % | 0 % | 1.00 | 2.71 | 23.2k | 27.5k |
| Warrior-Arms | Rotten Supplies (creature's spell) | 0.00 | 67.2k | -67.2k | 0 % | 0 % | 0.00 | 0.29 | - | 235.2k |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 72.7k | -72.7k | 0 % | 0 % | 0.00 | 12.8 | - | 5684.0 |
| DeathKnight-Blood | Melee | 1.05M | 1.13M | -74.6k | 4 % | 3 % | 98.0 | 97.0 | 10.7k | 11.6k |
| Rogue-Subtlety | Goremaw's Bite | 468.2k | 543.4k | -75.3k | 1 % | 1 % | 20.0 | 28.5 | 23.4k | 19.1k |
| Paladin-Holy | Hammer of Wrath | 182.6k | 261.5k | -78.9k | 3 % | 3 % | 2.00 | 2.36 | 91.3k | 110.9k |
| Rogue-Subtlety | Void Eruption | 311.9k | 400.3k | -88.4k | 0 % | 1 % | 37.0 | 55.4 | 8429.7 | 7230.7 |
| DeathKnight-Blood | Death Strike | 6.62M | 6.73M | -110.5k | 24 % | 20 % | 97.0 | 98.9 | 68.2k | 68.0k |
| Warrior-Arms | Void Eruption | 343.8k | 460.8k | -117.0k | 1 % | 1 % | 43.0 | 63.8 | 7994.9 | 7224.2 |
| Shaman-Elemental | Void Eruption | 339.5k | 457.8k | -118.4k | 1 % | 1 % | 44.0 | 63.2 | 7715.1 | 7242.3 |
| Warrior-Arms | Deep Wounds | 1.19M | 1.31M | -119.9k | 3 % | 3 % | 148.0 | 193.4 | 8009.6 | 6748.4 |
| Paladin-Holy | Consecration | 566.1k | 693.6k | -127.6k | 9 % | 9 % | 630.0 | 783.8 | 898.5 | 885.0 |
| Paladin-Holy | Shining Righteousness | 253.0k | 385.8k | -132.8k | 4 % | 5 % | 8.00 | 10.9 | 31.6k | 35.3k |
| Warrior-Arms | Venomfang Burst | 463.5k | 617.3k | -153.8k | 1 % | 1 % | 116.0 | 151.9 | 3995.7 | 4063.1 |
| Warrior-Arms | Rend | 1.35M | 1.52M | -170.5k | 3 % | 3 % | 205.0 | 263.2 | 6601.6 | 5789.4 |
| Warrior-Arms | Melee | 849.0k | 1.03M | -181.2k | 2 % | 2 % | 31.0 | 37.3 | 27.4k | 27.6k |
| Shaman-Elemental | Elemental Blast Overload | 0.00 | 194.1k | -194.1k | 0 % | 0 % | 0.00 | 3.00 | - | 64.7k |
| DeathKnight-Blood | Infliction of Sorrow | 544.2k | 766.6k | -222.4k | 2 % | 2 % | 38.0 | 47.3 | 14.3k | 16.2k |
| Shaman-Elemental | Flame Shock | 1.65M | 1.87M | -222.4k | 3 % | 4 % | 258.0 | 335.6 | 6382.6 | 5570.0 |
| Shaman-Elemental | Earthquake Overload | 3.32M | 3.57M | -254.8k | 7 % | 7 % | 781.0 | 955.4 | 4247.3 | 3738.6 |
| Paladin-Holy | Forge's Reckoning | 803.8k | 1.09M | -286.3k | 13 % | 14 % | 16.0 | 23.9 | 50.2k | 45.6k |
| Warrior-Arms | Execute | 3.05M | 3.37M | -322.5k | 7 % | 7 % | 25.0 | 26.8 | 122.0k | 125.9k |
| Shaman-Elemental | Chain Lightning Overload | 3.19M | 3.53M | -337.5k | 6 % | 7 % | 214.0 | 242.8 | 14.9k | 14.5k |
| Paladin-Holy | Shield of the Righteous | 1.63M | 1.98M | -355.1k | 26 % | 25 % | 48.0 | 64.7 | 33.9k | 30.6k |
| Warrior-Arms | Overpower | 1.77M | 2.14M | -370.2k | 4 % | 4 % | 16.0 | 20.4 | 110.7k | 104.8k |
| Warrior-Arms | Cleave | 4.71M | 5.11M | -397.4k | 11 % | 10 % | 89.0 | 113.7 | 52.9k | 44.9k |
| Rogue-Subtlety | Acidbrood Scourge | 0.00 | 406.1k | -406.1k | 0 % | 1 % | 0.00 | 41.3 | - | 9836.8 |
| DeathKnight-Blood | Death and Decay | 599.6k | 1.01M | -407.8k | 2 % | 3 % | 348.0 | 508.4 | 1722.9 | 1981.5 |
| DeathKnight-Blood | Void Eruption | 0.00 | 411.1k | -411.1k | 0 % | 1 % | 0.00 | 79.0 | - | 5204.0 |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 415.8k | -415.8k | 0 % | 1 % | 0.00 | 62.7 | - | 6630.7 |
| Shaman-Elemental | Acidbrood Scourge | 0.00 | 516.1k | -516.1k | 0 % | 1 % | 0.00 | 52.1 | - | 9897.2 |
| Warrior-Arms | Concussive Slam | 1.13M | 1.65M | -522.0k | 3 % | 3 % | 68.0 | 103.9 | 16.6k | 15.9k |
| Warrior-Arms | Acidbrood Scourge | 0.00 | 523.6k | -523.6k | 0 % | 1 % | 0.00 | 53.6 | - | 9760.9 |
| Paladin-Holy | Sacred Weapon | 1.59M | 2.21M | -626.9k | 25 % | 28 % | 122.0 | 184.9 | 13.0k | 12.0k |
| Warrior-Arms | Dreadnaught | 2.82M | 3.45M | -627.1k | 7 % | 7 % | 69.0 | 110.3 | 40.9k | 31.3k |
| Warrior-Arms | Slam | 677.5k | 1.38M | -697.5k | 2 % | 3 % | 8.00 | 18.4 | 84.7k | 74.6k |
| Warrior-Arms | Slayer's Strike | 1.05M | 1.84M | -794.0k | 2 % | 4 % | 15.0 | 21.1 | 69.8k | 87.3k |
| Shaman-Elemental | Elemental Blast | 274.1k | 1.13M | -854.5k | 1 % | 2 % | 14.0 | 14.3 | 19.6k | 79.0k |
| Rogue-Subtlety | Secret Technique (Ancient Arts) | 4.64M | 5.56M | -912.2k | 7 % | 10 % | 20.0 | 25.1 | 232.1k | 220.9k |
| DeathKnight-Blood | Blood Boil | 6.24M | 7.22M | -971.0k | 23 % | 22 % | 363.0 | 351.6 | 17.2k | 20.5k |
| Warrior-Arms | Bladestorm | 8.56M | 9.61M | -1.05M | 20 % | 19 % | 194.0 | 260.3 | 44.1k | 36.9k |
| Shaman-Elemental | Voltaic Blaze | 2.47M | 3.63M | -1.16M | 5 % | 7 % | 35.0 | 47.9 | 70.5k | 75.7k |
| DeathKnight-Blood | Blood Plague | 1.94M | 3.38M | -1.44M | 7 % | 10 % | 532.0 | 720.0 | 3655.6 | 4701.0 |
| DeathKnight-Blood | Vampiric Strike | 1.77M | 3.22M | -1.45M | 6 % | 10 % | 103.0 | 131.4 | 17.1k | 24.5k |
| DeathKnight-Blood | Heart Strike | 2.26M | 4.53M | -2.27M | 8 % | 14 % | 73.0 | 125.9 | 31.0k | 36.0k |
| Warrior-Arms | Reap the Storm | 6.65M | 9.47M | -2.82M | 16 % | 19 % | 71.0 | 121.7 | 93.7k | 77.8k |
| Shaman-Elemental | Earthquake | 11.92M | 15.33M | -3.41M | 24 % | 29 % | 539.0 | 712.9 | 22.1k | 21.5k |

### third gather: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Shaman-Elemental | Elemental Blast | 547.3k | 117.7k | 429.6k | 11 % | 2 % | 1.86 | 1.71 | 294.7k | 68.7k |
| Shaman-Elemental | Lava Burst | 1.35M | 1.02M | 326.5k | 27 % | 13 % | 20.9 | 17.5 | 64.5k | 58.5k |
| DeathKnight-Blood | Perfected Guillotine | 249.8k | 0.00 | 249.8k | 6 % | 0 % | 8.00 | 0.00 | 31.2k | - |
| Rogue-Subtlety | Shadowstrike | 199.5k | 2792.0 | 196.7k | 16 % | 0 % | 2.00 | 0.07 | 99.7k | 39.1k |
| Shaman-Elemental | Lava Burst Overload | 421.2k | 249.1k | 172.2k | 8 % | 3 % | 14.0 | 8.64 | 30.1k | 28.8k |
| Warrior-Arms | Heroic Strike | 296.6k | 201.4k | 95.2k | 8 % | 4 % | 2.00 | 1.36 | 148.3k | 148.4k |
| DeathKnight-Blood | Venomfang Burst | 144.5k | 62.6k | 82.0k | 3 % | 1 % | 59.1 | 22.4 | 2443.8 | 2798.6 |
| Warrior-Arms | Void Eruption | 159.5k | 98.0k | 61.6k | 5 % | 2 % | 22.1 | 11.9 | 7205.3 | 8263.6 |
| Shaman-Elemental | Voltaic Blaze | 1.17M | 1.11M | 58.7k | 23 % | 14 % | 16.6 | 14.7 | 70.7k | 75.6k |
| Warrior-Arms | Melee | 159.4k | 101.7k | 57.8k | 5 % | 2 % | 5.86 | 4.57 | 27.2k | 22.2k |
| Rogue-Subtlety | Lingering Shadow | 96.5k | 47.2k | 49.2k | 8 % | 1 % | 24.6 | 9.71 | 3926.9 | 4863.7 |
| Shaman-Elemental | Elemental Blast Overload | 52.6k | 4391.7 | 48.2k | 1 % | 0 % | 1.86 | 0.14 | 28.3k | 30.7k |
| Paladin-Holy | Acidbrood Scourge | 34.9k | 0.00 | 34.9k | 7 % | 0 % | 5.57 | 0.00 | 6259.2 | - |
| DeathKnight-Blood | Venomfang | 65.7k | 30.9k | 34.8k | 2 % | 0 % | 57.3 | 26.8 | 1146.6 | 1154.5 |
| Rogue-Subtlety | Backstab | 35.3k | 2798.6 | 32.5k | 3 % | 0 % | 1.00 | 0.14 | 35.3k | 19.6k |
| DeathKnight-Blood | Marrowrend | 69.0k | 49.5k | 19.5k | 2 % | 1 % | 6.00 | 4.57 | 11.5k | 10.8k |
| DeathKnight-Blood | Rune of Lingering | 32.3k | 16.4k | 15.8k | 1 % | 0 % | 44.5 | 44.5 | 725.3 | 369.2 |
| DeathKnight-Blood | Rune of Void-Touched Orbs | 14.3k | 0.00 | 14.3k | 0 % | 0 % | 4.93 | 0.00 | 2897.1 | - |
| Warrior-Arms | Concussive Slam | 183.0k | 171.9k | 11.1k | 5 % | 4 % | 13.6 | 12.1 | 13.4k | 14.2k |
| Shaman-Elemental | Rune of Unleashed Fire | 22.2k | 12.5k | 9679.9 | 0 % | 0 % | 3.86 | 4.36 | 5756.2 | 2874.0 |
| DeathKnight-Blood | Bloody Demise | 364.4k | 358.6k | 5751.2 | 9 % | 5 % | 5.00 | 5.64 | 72.9k | 63.6k |
| Rogue-Subtlety | Melee | 113.6k | 109.0k | 4650.5 | 9 % | 2 % | 33.2 | 27.9 | 3420.3 | 3911.1 |
| DeathKnight-Blood | Claw | 762.4 | 0.00 | 762.4 | 0 % | 0 % | 0.93 | 0.00 | 821.0 | - |
| DeathKnight-Blood | Gnaw | 18.6 | 0.00 | 18.6 | 0 % | 0 % | 0.93 | 0.00 | 20.0 | - |
| Shaman-Elemental | Flametongue Attack | 0.00 | 48.7 | -48.7 | 0 % | 0 % | 0.00 | 0.21 | - | 227.3 |
| Warrior-Arms | Shockwave | 0.00 | 71.1 | -71.1 | 0 % | 0 % | 0.00 | 0.07 | - | 995.0 |
| Shaman-Elemental | Melee | 0.00 | 91.9 | -91.9 | 0 % | 0 % | 0.00 | 0.21 | - | 429.0 |
| Warrior-Arms | Storm Bolt | 0.00 | 213.2 | -213.2 | 0 % | 0 % | 0.00 | 0.14 | - | 1492.5 |
| Rogue-Subtlety | Shiv | 0.00 | 419.7 | -419.7 | 0 % | 0 % | 0.00 | 0.07 | - | 5876.0 |
| Warrior-Arms | Heroic Leap | 0.00 | 1071.4 | -1071.4 | 0 % | 0 % | 0.00 | 0.43 | - | 2500.0 |
| Warrior-Arms | Charge | 0.00 | 1517.9 | -1517.9 | 0 % | 0 % | 0.00 | 0.79 | - | 1931.8 |
| Shaman-Elemental | Lightning Bolt | 0.00 | 1669.5 | -1669.5 | 0 % | 0 % | 0.00 | 0.07 | - | 23.4k |
| Rogue-Subtlety | Shuriken Toss | 0.00 | 1871.9 | -1871.9 | 0 % | 0 % | 0.00 | 1.50 | - | 1247.9 |
| Shaman-Elemental | Lightning Bolt Overload | 0.00 | 1960.9 | -1960.9 | 0 % | 0 % | 0.00 | 0.07 | - | 27.5k |
| Rogue-Subtlety | Rune of Unleashed Fire | 5347.6 | 8629.4 | -3281.8 | 0 % | 0 % | 0.93 | 3.00 | 5759.0 | 2876.5 |
| Warrior-Arms | Rend | 130.4k | 133.8k | -3367.0 | 4 % | 3 % | 26.7 | 27.6 | 4882.0 | 4839.9 |
| Rogue-Subtlety | Eviscerate (Shadowed Finishers) | 0.00 | 3536.8 | -3536.8 | 0 % | 0 % | 0.00 | 0.14 | - | 24.8k |
| Shaman-Elemental | Flame Shock | 495.2k | 499.2k | -4000.8 | 10 % | 6 % | 86.9 | 90.6 | 5700.9 | 5511.3 |
| Warrior-Arms | Mortal Strike | 142.0k | 146.1k | -4067.8 | 4 % | 3 % | 2.86 | 1.64 | 49.7k | 88.9k |
| DeathKnight-Blood | Death's Caress | 2400.0 | 6832.6 | -4432.6 | 0 % | 0 % | 1.00 | 2.07 | 2400.0 | 3298.5 |
| Warrior-Arms | Rune of Lingering | 2700.0 | 7225.1 | -4525.1 | 0 % | 0 % | 7.50 | 20.1 | 360.0 | 360.0 |
| Paladin-Holy | Rune of Lingering | 2743.8 | 7310.9 | -4567.1 | 1 % | 0 % | 7.64 | 20.4 | 359.0 | 357.9 |
| Shaman-Elemental | Rune of Lingering | 4445.6 | 9497.5 | -5051.9 | 0 % | 0 % | 12.4 | 26.4 | 359.8 | 359.4 |
| Rogue-Subtlety | Instant Poison | 12.0k | 17.4k | -5396.5 | 1 % | 0 % | 18.6 | 26.1 | 646.1 | 665.4 |
| Rogue-Subtlety | Rune of Lingering | 1002.9 | 6628.6 | -5625.8 | 0 % | 0 % | 2.79 | 18.4 | 360.0 | 359.7 |
| Paladin-Holy | Rune of Unleashed Fire | 11.0k | 17.6k | -6547.1 | 2 % | 1 % | 1.93 | 3.07 | 5726.3 | 5727.2 |
| Warrior-Arms | Dreadnaught | 345.0k | 351.8k | -6812.0 | 10 % | 7 % | 12.4 | 12.4 | 27.9k | 28.5k |
| DeathKnight-Blood | Melee | 304.8k | 314.7k | -9928.4 | 7 % | 4 % | 31.4 | 26.8 | 9720.9 | 11.8k |
| Paladin-Holy | Melee | 12.4k | 24.3k | -11.9k | 3 % | 1 % | 6.71 | 11.9 | 1849.7 | 2037.6 |
| Shaman-Elemental | Call Lightning | 0.00 | 11.9k | -11.9k | 0 % | 0 % | 0.00 | 0.29 | - | 41.7k |
| Warrior-Arms | Rune of Unleashed Fire | 11.1k | 23.2k | -12.1k | 0 % | 0 % | 1.93 | 4.07 | 5757.0 | 5686.9 |
| Rogue-Subtlety | Eviscerate | 0.00 | 13.3k | -13.3k | 0 % | 0 % | 0.00 | 0.14 | - | 93.4k |
| Warrior-Arms | Rotten Supplies (creature's spell) | 0.00 | 17.4k | -17.4k | 0 % | 0 % | 0.00 | 0.07 | - | 244.0k |
| Warrior-Arms | Overpower | 224.6k | 252.3k | -27.7k | 6 % | 5 % | 3.86 | 3.00 | 58.2k | 84.1k |
| Rogue-Subtlety | Breath of Corruption | 0.00 | 30.9k | -30.9k | 0 % | 1 % | 0.00 | 1.14 | - | 27.1k |
| Warrior-Arms | Venomfang | 8936.0 | 40.2k | -31.3k | 0 % | 1 % | 6.00 | 20.1 | 1489.3 | 1997.2 |
| Warrior-Arms | Colossus Smash | 0.00 | 32.8k | -32.8k | 0 % | 1 % | 0.00 | 0.86 | - | 38.3k |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 34.1k | -34.1k | 0 % | 0 % | 0.00 | 5.93 | - | 5754.4 |
| Rogue-Subtlety | Eviscerate (Ancient Arts) | 0.00 | 39.9k | -39.9k | 0 % | 1 % | 0.00 | 0.29 | - | 139.5k |
| Shaman-Elemental | Void Eruption | 52.8k | 93.7k | -40.9k | 1 % | 1 % | 6.00 | 12.1 | 8807.3 | 7718.2 |
| Shaman-Elemental | Stormfury | 0.00 | 47.1k | -47.1k | 0 % | 1 % | 0.00 | 0.86 | - | 55.0k |
| Warrior-Arms | Deep Wounds | 80.6k | 128.3k | -47.7k | 2 % | 3 % | 22.7 | 24.7 | 3546.4 | 5190.4 |
| Paladin-Holy | Lesser Weapon | 0.00 | 50.3k | -50.3k | 0 % | 2 % | 0.00 | 3.14 | - | 16.0k |
| Warrior-Arms | Venomfang Burst | 29.8k | 84.9k | -55.1k | 1 % | 2 % | 6.00 | 19.6 | 4972.8 | 4340.4 |
| Rogue-Subtlety | Void Eruption | 53.8k | 111.5k | -57.7k | 4 % | 2 % | 5.57 | 13.6 | 9661.7 | 8214.7 |
| Rogue-Subtlety | Unseen Blade | 90.4k | 161.3k | -70.9k | 7 % | 3 % | 3.00 | 4.14 | 30.1k | 38.9k |
| Warrior-Arms | Bladestorm | 0.00 | 87.3k | -87.3k | 0 % | 2 % | 0.00 | 2.07 | - | 42.1k |
| Warrior-Arms | Slam | 123.5k | 221.2k | -97.7k | 4 % | 5 % | 2.86 | 3.64 | 43.2k | 60.7k |
| Paladin-Holy | Holy Shock | 0.00 | 97.9k | -97.9k | 0 % | 3 % | 0.00 | 3.50 | - | 28.0k |
| Rogue-Subtlety | Black Powder (Shadowed Finishers) | 0.00 | 106.9k | -106.9k | 0 % | 2 % | 0.00 | 5.29 | - | 20.2k |
| Rogue-Subtlety | Goremaw's Bite | 0.00 | 119.9k | -119.9k | 0 % | 2 % | 0.00 | 3.14 | - | 38.2k |
| Rogue-Subtlety | Lashe Macabre | 31.2k | 152.9k | -121.6k | 2 % | 3 % | 1.00 | 3.36 | 31.2k | 45.5k |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 0.00 | 122.8k | -122.8k | 0 % | 2 % | 0.00 | 2.43 | - | 50.6k |
| Warrior-Arms | Acidbrood Scourge | 0.00 | 124.0k | -124.0k | 0 % | 3 % | 0.00 | 11.3 | - | 11.0k |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 125.4k | -125.4k | 0 % | 2 % | 0.00 | 18.0 | - | 6967.6 |
| Warrior-Arms | Reap the Storm | 833.6k | 968.4k | -134.8k | 24 % | 20 % | 11.1 | 14.3 | 74.8k | 67.8k |
| DeathKnight-Blood | Void Eruption | 0.00 | 135.2k | -135.2k | 0 % | 2 % | 0.00 | 23.9 | - | 5666.8 |
| Rogue-Subtlety | Acidbrood Scourge | 0.00 | 139.0k | -139.0k | 0 % | 3 % | 0.00 | 12.9 | - | 10.8k |
| Shaman-Elemental | Acidbrood Scourge | 0.00 | 142.5k | -142.5k | 0 % | 2 % | 0.00 | 14.3 | - | 9974.4 |
| Rogue-Subtlety | Black Powder (Ancient Arts) | 0.00 | 149.0k | -149.0k | 0 % | 3 % | 0.00 | 3.57 | - | 41.7k |
| DeathKnight-Blood | Blood Plague | 436.3k | 604.9k | -168.7k | 11 % | 8 % | 131.5 | 137.1 | 3317.7 | 4413.3 |
| DeathKnight-Blood | Infliction of Sorrow | 38.4k | 207.9k | -169.5k | 1 % | 3 % | 3.00 | 16.1 | 12.8k | 12.9k |
| Warrior-Arms | Slayer's Strike | 128.8k | 298.4k | -169.6k | 4 % | 6 % | 2.93 | 3.57 | 44.0k | 83.6k |
| Paladin-Holy | Divine Guidance | 0.00 | 169.7k | -169.7k | 0 % | 6 % | 0.00 | 26.1 | - | 6490.4 |
| Warrior-Arms | Cleave | 422.9k | 592.7k | -169.8k | 12 % | 12 % | 16.6 | 15.7 | 25.5k | 37.7k |
| Shaman-Elemental | Chain Lightning Overload | 377.1k | 568.9k | -191.7k | 7 % | 7 % | 29.3 | 41.1 | 12.9k | 13.9k |
| Paladin-Holy | Judgment | 54.2k | 249.1k | -195.0k | 12 % | 9 % | 1.93 | 5.21 | 28.1k | 47.8k |
| DeathKnight-Blood | Death and Decay | 55.6k | 261.3k | -205.7k | 1 % | 3 % | 38.1 | 148.1 | 1459.1 | 1764.6 |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 0.00 | 214.6k | -214.6k | 0 % | 4 % | 0.00 | 34.1 | - | 6286.2 |
| Warrior-Arms | Execute | 222.9k | 445.8k | -222.9k | 6 % | 9 % | 3.71 | 4.43 | 60.0k | 100.7k |
| Rogue-Subtlety | Shuriken Storm | 220.6k | 446.5k | -225.9k | 17 % | 9 % | 23.6 | 29.6 | 9360.5 | 15.1k |
| Paladin-Holy | Shining Righteousness | 48.0k | 294.2k | -246.2k | 10 % | 10 % | 1.86 | 8.14 | 25.9k | 36.1k |
| Rogue-Subtlety | Black Powder | 0.00 | 258.7k | -258.7k | 0 % | 5 % | 0.00 | 5.71 | - | 45.3k |
| Warrior-Arms | Perfected Guillotine | 0.00 | 268.0k | -268.0k | 0 % | 6 % | 0.00 | 3.43 | - | 78.2k |
| Paladin-Holy | Consecration | 50.2k | 332.0k | -281.8k | 11 % | 12 % | 67.6 | 404.1 | 742.3 | 821.6 |
| Shaman-Elemental | Earthquake Overload | 0.00 | 360.4k | -360.4k | 0 % | 5 % | 0.00 | 102.2 | - | 3526.4 |
| Rogue-Subtlety | Nimble Flurry | 411.4k | 802.4k | -391.0k | 32 % | 16 % | 121.6 | 133.0 | 3383.9 | 6033.3 |
| Paladin-Holy | Sacred Weapon | 0.00 | 488.2k | -488.2k | 0 % | 17 % | 0.00 | 38.3 | - | 12.8k |
| DeathKnight-Blood | Vampiric Strike | 251.5k | 795.2k | -543.8k | 6 % | 10 % | 16.0 | 28.0 | 15.7k | 28.4k |
| DeathKnight-Blood | Death Strike | 950.8k | 1.54M | -585.8k | 23 % | 20 % | 29.6 | 37.0 | 32.2k | 41.5k |
| Paladin-Holy | Shield of the Righteous | 251.9k | 1.12M | -869.5k | 54 % | 39 % | 10.2 | 39.4 | 24.7k | 28.5k |
| Rogue-Subtlety | Secret Technique (Ancient Arts) | 0.00 | 907.5k | -907.5k | 0 % | 18 % | 0.00 | 4.07 | - | 222.9k |
| Rogue-Subtlety | Secret Technique | 0.00 | 935.0k | -935.0k | 0 % | 19 % | 0.00 | 12.2 | - | 76.6k |
| DeathKnight-Blood | Heart Strike | 480.2k | 1.45M | -973.8k | 12 % | 19 % | 25.6 | 50.7 | 18.8k | 28.7k |
| DeathKnight-Blood | Blood Boil | 682.1k | 1.66M | -975.6k | 16 % | 22 % | 52.1 | 85.4 | 13.1k | 19.4k |
| Shaman-Elemental | Chain Lightning | 553.8k | 1.71M | -1.16M | 11 % | 22 % | 14.6 | 51.5 | 37.8k | 33.3k |
| Shaman-Elemental | Earthquake | 0.00 | 1.84M | -1.84M | 0 % | 24 % | 0.00 | 83.1 | - | 22.2k |

### The Hoardmonger: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Rogue-Subtlety | Nimble Flurry | 8.54M | 2.96M | 5.58M | 17 % | 10 % | 556.0 | 257.2 | 15.4k | 11.5k |
| DeathKnight-Blood | Death Strike | 8.23M | 4.98M | 3.25M | 32 % | 28 % | 126.0 | 74.1 | 65.3k | 67.2k |
| Warrior-Arms | Bladestorm | 4.86M | 1.93M | 2.93M | 16 % | 8 % | 118.0 | 47.1 | 41.2k | 40.9k |
| Shaman-Elemental | Lava Burst | 8.58M | 5.67M | 2.92M | 23 % | 22 % | 145.0 | 102.0 | 59.2k | 55.6k |
| Shaman-Elemental | Stormfury | 3.21M | 533.9k | 2.67M | 9 % | 2 % | 42.0 | 9.29 | 76.4k | 57.5k |
| Shaman-Elemental | Chain Lightning | 5.82M | 3.15M | 2.67M | 16 % | 12 % | 166.0 | 91.2 | 35.1k | 34.5k |
| Rogue-Subtlety | Secret Technique | 6.08M | 3.59M | 2.49M | 12 % | 12 % | 54.0 | 31.4 | 112.6k | 114.5k |
| Shaman-Elemental | Elemental Blast | 6.06M | 3.75M | 2.31M | 16 % | 14 % | 26.0 | 21.7 | 232.9k | 172.6k |
| Rogue-Subtlety | Secret Technique (Ancient Arts) | 4.57M | 2.50M | 2.07M | 9 % | 8 % | 18.0 | 9.43 | 254.0k | 265.5k |
| Shaman-Elemental | Chain Lightning Overload | 2.68M | 913.6k | 1.77M | 7 % | 4 % | 168.0 | 59.9 | 16.0k | 15.2k |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 2.95M | 1.19M | 1.76M | 6 % | 4 % | 70.0 | 111.3 | 42.1k | 10.7k |
| Warrior-Arms | Reap the Storm | 4.09M | 2.63M | 1.46M | 14 % | 11 % | 42.0 | 32.7 | 97.3k | 80.4k |
| Rogue-Subtlety | Shuriken Storm | 2.67M | 1.33M | 1.33M | 5 % | 4 % | 82.0 | 43.0 | 32.5k | 31.0k |
| DeathKnight-Blood | Perfected Guillotine | 1.33M | 0.00 | 1.33M | 5 % | 0 % | 21.0 | 0.00 | 63.1k | - |
| Rogue-Subtlety | Black Powder | 3.56M | 2.27M | 1.29M | 7 % | 7 % | 61.0 | 33.6 | 58.4k | 67.6k |
| DeathKnight-Blood | Vampiric Strike | 3.87M | 2.68M | 1.19M | 15 % | 15 % | 174.0 | 105.4 | 22.2k | 25.4k |
| Rogue-Subtlety | Eviscerate (Ancient Arts) | 2.22M | 1.06M | 1.16M | 4 % | 3 % | 13.0 | 10.4 | 170.6k | 101.4k |
| Rogue-Subtlety | Shadow Blades | 3.15M | 2.09M | 1.06M | 6 % | 7 % | 257.0 | 159.3 | 12.2k | 13.1k |
| Rogue-Subtlety | Lingering Shadow | 2.77M | 1.74M | 1.03M | 5 % | 6 % | 271.0 | 170.3 | 10.2k | 10.2k |
| DeathKnight-Blood | Blood Boil | 3.40M | 2.48M | 918.9k | 13 % | 14 % | 189.0 | 131.9 | 18.0k | 18.8k |
| Shaman-Elemental | Voltaic Blaze | 2.46M | 1.65M | 805.7k | 7 % | 6 % | 33.0 | 21.1 | 74.5k | 78.5k |
| Shaman-Elemental | Flame Shock | 1.81M | 1.04M | 770.6k | 5 % | 4 % | 284.0 | 185.1 | 6381.6 | 5629.1 |
| Rogue-Subtlety | Lashe Macabre | 1.97M | 1.32M | 650.1k | 4 % | 4 % | 33.0 | 24.6 | 59.6k | 53.4k |
| Shaman-Elemental | Lava Burst Overload | 2.30M | 1.66M | 637.8k | 6 % | 6 % | 62.0 | 47.2 | 37.0k | 35.1k |
| Warrior-Arms | Execute | 2.90M | 2.30M | 594.9k | 10 % | 10 % | 22.0 | 18.6 | 131.7k | 124.0k |
| Warrior-Arms | Cleave | 1.94M | 1.37M | 568.5k | 6 % | 6 % | 39.0 | 29.3 | 49.8k | 46.9k |
| Rogue-Subtlety | Black Powder (Shadowed Finishers) | 1.51M | 941.9k | 564.1k | 3 % | 3 % | 61.0 | 32.0 | 24.7k | 29.4k |
| Warrior-Arms | Spell Reflection | 563.2k | 0.00 | 563.2k | 2 % | 0 % | 1.00 | 0.00 | 563.2k | - |
| Rogue-Subtlety | Goremaw's Bite | 918.5k | 361.7k | 556.8k | 2 % | 1 % | 44.0 | 22.9 | 20.9k | 15.8k |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 2.14M | 1.68M | 463.4k | 4 % | 5 % | 36.0 | 35.0 | 59.5k | 48.0k |
| Warrior-Arms | Heroic Strike | 2.25M | 1.80M | 442.6k | 8 % | 8 % | 11.0 | 12.9 | 204.2k | 140.3k |
| DeathKnight-Blood | Blood Plague | 1.89M | 1.45M | 441.3k | 7 % | 8 % | 479.0 | 324.3 | 3940.4 | 4459.6 |
| Rogue-Subtlety | Black Powder (Ancient Arts) | 1.38M | 1.04M | 342.5k | 3 % | 3 % | 23.0 | 14.9 | 60.2k | 70.1k |
| Rogue-Subtlety | Eviscerate | 1.92M | 1.61M | 303.8k | 4 % | 5 % | 23.0 | 21.7 | 83.4k | 74.4k |
| Shaman-Elemental | Elemental Blast Overload | 1.26M | 962.1k | 294.5k | 3 % | 4 % | 19.0 | 13.4 | 66.1k | 72.0k |
| Warrior-Arms | Dreadnaught | 989.9k | 712.0k | 277.9k | 3 % | 3 % | 28.0 | 21.6 | 35.4k | 33.0k |
| Warrior-Arms | Colossus Smash | 396.5k | 127.6k | 268.9k | 1 % | 1 % | 13.0 | 4.57 | 30.5k | 27.9k |
| DeathKnight-Blood | Infliction of Sorrow | 939.3k | 697.7k | 241.6k | 4 % | 4 % | 61.0 | 38.2 | 15.4k | 18.3k |
| DeathKnight-Blood | Bloody Demise | 584.2k | 353.3k | 230.9k | 2 % | 2 % | 10.0 | 4.79 | 58.4k | 73.8k |
| Warrior-Arms | Rend | 725.1k | 496.7k | 228.4k | 2 % | 2 % | 132.0 | 91.3 | 5493.2 | 5441.4 |
| Warrior-Arms | Deep Wounds | 1.29M | 1.07M | 223.7k | 4 % | 4 % | 155.0 | 127.9 | 8354.7 | 8379.0 |
| DeathKnight-Blood | Corrupted Blood | 734.3k | 524.8k | 209.6k | 3 % | 3 % | 20.0 | 12.9 | 36.7k | 40.8k |
| Warrior-Arms | Mortal Strike | 2.84M | 2.65M | 189.1k | 9 % | 11 % | 33.0 | 26.9 | 86.0k | 98.3k |
| DeathKnight-Blood | Melee | 1.39M | 1.20M | 185.7k | 5 % | 7 % | 193.0 | 174.6 | 7199.5 | 6892.7 |
| DeathKnight-Blood | The Blood is Life | 721.5k | 541.1k | 180.4k | 3 % | 3 % | 4.00 | 3.79 | 180.4k | 142.9k |
| Paladin-Holy | Acidbrood Scourge | 167.4k | 0.00 | 167.4k | 3 % | 0 % | 22.0 | 0.00 | 7610.3 | - |
| DeathKnight-Blood | Venomfang Burst | 232.1k | 71.9k | 160.2k | 1 % | 0 % | 97.0 | 26.5 | 2392.8 | 2712.3 |
| Warrior-Arms | Concussive Slam | 474.5k | 333.1k | 141.4k | 2 % | 1 % | 20.0 | 19.3 | 23.7k | 17.3k |
| Rogue-Subtlety | Void Eruption | 276.5k | 148.9k | 127.6k | 1 % | 0 % | 33.0 | 18.0 | 8378.5 | 8270.0 |
| DeathKnight-Blood | Venomfang | 200.9k | 76.1k | 124.8k | 1 % | 0 % | 128.0 | 62.4 | 1569.7 | 1221.1 |
| Shaman-Elemental | Void Eruption | 282.2k | 158.1k | 124.0k | 1 % | 1 % | 30.0 | 18.7 | 9405.4 | 8449.5 |
| Rogue-Subtlety | Eviscerate (Shadowed Finishers) | 814.0k | 692.7k | 121.3k | 2 % | 2 % | 23.0 | 21.4 | 35.4k | 32.3k |
| Paladin-Holy | Hammer of Wrath | 352.1k | 247.6k | 104.5k | 7 % | 4 % | 3.00 | 2.71 | 117.4k | 91.2k |
| DeathKnight-Blood | Death and Decay | 430.0k | 345.8k | 84.2k | 2 % | 2 % | 233.0 | 168.9 | 1845.5 | 2048.0 |
| Rogue-Subtlety | Shadowstrike | 1.04M | 959.2k | 79.8k | 2 % | 3 % | 17.0 | 11.6 | 61.1k | 82.9k |
| Shaman-Elemental | Call Lightning | 155.6k | 78.7k | 76.8k | 0 % | 0 % | 3.00 | 1.71 | 51.9k | 45.9k |
| Rogue-Subtlety | Melee | 985.4k | 912.6k | 72.9k | 2 % | 3 % | 273.0 | 212.1 | 3609.7 | 4303.2 |
| Paladin-Holy | Divine Guidance | 610.0k | 538.7k | 71.3k | 13 % | 9 % | 19.0 | 25.6 | 32.1k | 21.0k |
| Shaman-Elemental | Fire Blast | 556.0k | 509.3k | 46.7k | 2 % | 2 % | 8.00 | 8.07 | 69.5k | 63.1k |
| Shaman-Elemental | Wind Gust | 172.8k | 128.5k | 44.3k | 0 % | 0 % | 6.00 | 4.36 | 28.8k | 29.5k |
| Shaman-Elemental | Rune of Unleashed Fire | 91.9k | 48.6k | 43.3k | 0 % | 0 % | 16.0 | 16.9 | 5745.4 | 2873.1 |
| Rogue-Subtlety | Instant Poison | 145.6k | 105.0k | 40.7k | 0 % | 0 % | 176.0 | 135.9 | 827.5 | 772.7 |
| Warrior-Arms | Venomfang Burst | 218.3k | 178.4k | 39.8k | 1 % | 1 % | 54.0 | 45.9 | 4041.8 | 3890.8 |
| DeathKnight-Blood | Marrowrend | 124.3k | 87.7k | 36.6k | 0 % | 0 % | 10.0 | 5.86 | 12.4k | 15.0k |
| Warrior-Arms | Void Eruption | 178.6k | 142.8k | 35.8k | 1 % | 1 % | 21.0 | 17.9 | 8503.3 | 7995.6 |
| Shaman-Elemental | Immolate | 102.8k | 70.0k | 32.8k | 0 % | 0 % | 11.0 | 9.00 | 9343.0 | 7779.3 |
| DeathKnight-Blood | Rune of Void-Touched Orbs | 30.1k | 0.00 | 30.1k | 0 % | 0 % | 10.0 | 0.00 | 3011.6 | - |
| DeathKnight-Blood | Rune of Lingering | 61.8k | 32.9k | 28.9k | 0 % | 0 % | 82.0 | 87.4 | 753.5 | 376.3 |
| Paladin-Holy | Consecration | 350.0k | 328.9k | 21.0k | 7 % | 5 % | 366.0 | 369.4 | 956.2 | 890.6 |
| Warrior-Arms | Venomfang | 184.2k | 179.6k | 4568.8 | 1 % | 1 % | 84.0 | 89.0 | 2192.7 | 2018.2 |
| Rogue-Subtlety | Shiv | 3399.0 | 268.0 | 3131.0 | 0 % | 0 % | 1.00 | 0.07 | 3399.0 | 3752.0 |
| Shaman-Elemental | Rune of Lingering | 33.8k | 31.8k | 1936.9 | 0 % | 0 % | 94.0 | 88.6 | 359.1 | 359.2 |
| Warrior-Arms | Impending Victory | 6951.0 | 5989.7 | 961.3 | 0 % | 0 % | 1.00 | 1.14 | 6951.0 | 5241.0 |
| Rogue-Subtlety | Rune of Unleashed Fire | 46.1k | 45.4k | 618.4 | 0 % | 0 % | 8.00 | 15.8 | 5757.4 | 2878.6 |
| Shaman-Elemental | Melee | 745.0 | 321.4 | 423.6 | 0 % | 0 % | 2.00 | 0.86 | 372.5 | 374.9 |
| Shaman-Elemental | Flametongue Attack | 0.00 | 181.2 | -181.2 | 0 % | 0 % | 0.00 | 0.86 | - | 211.4 |
| Warrior-Arms | Shockwave | 0.00 | 214.8 | -214.8 | 0 % | 0 % | 0.00 | 0.07 | - | 3007.0 |
| Warrior-Arms | Storm Bolt | 0.00 | 250.4 | -250.4 | 0 % | 0 % | 0.00 | 0.07 | - | 3505.0 |
| Warrior-Arms | Heroic Leap | 0.00 | 1868.3 | -1868.3 | 0 % | 0 % | 0.00 | 0.79 | - | 2377.8 |
| Warrior-Arms | Rune of Lingering | 31.4k | 33.3k | -1905.9 | 0 % | 0 % | 87.0 | 92.4 | 360.5 | 360.2 |
| Paladin-Holy | Rune of Lingering | 17.9k | 20.6k | -2682.3 | 0 % | 0 % | 50.0 | 57.4 | 357.4 | 357.9 |
| Rogue-Subtlety | Devour Morsel | 170.9k | 173.8k | -2900.2 | 0 % | 1 % | 9.00 | 8.86 | 19.0k | 19.6k |
| Rogue-Subtlety | Goremaw's Bite (Shadow Clone) | 0.00 | 3169.3 | -3169.3 | 0 % | 0 % | 0.00 | 0.14 | - | 22.2k |
| Warrior-Arms | Charge | 4765.0 | 9878.0 | -5113.0 | 0 % | 0 % | 6.00 | 4.71 | 794.2 | 2095.3 |
| Rogue-Subtlety | Shuriken Toss | 0.00 | 7696.9 | -7696.9 | 0 % | 0 % | 0.00 | 4.00 | - | 1924.2 |
| Paladin-Holy | Rune of Unleashed Fire | 40.1k | 49.9k | -9816.9 | 1 % | 1 % | 7.00 | 8.71 | 5728.3 | 5727.9 |
| Rogue-Subtlety | Rune of Lingering | 20.9k | 30.7k | -9830.4 | 0 % | 0 % | 58.0 | 85.3 | 359.7 | 359.9 |
| DeathKnight-Blood | Claw | 26.3k | 37.7k | -11.4k | 0 % | 0 % | 23.0 | 27.9 | 1143.3 | 1351.9 |
| Warrior-Arms | Rune of Unleashed Fire | 86.4k | 99.8k | -13.3k | 0 % | 0 % | 15.0 | 18.2 | 5760.7 | 5476.9 |
| Warrior-Arms | Rotten Supplies (creature's spell) | 0.00 | 16.6k | -16.6k | 0 % | 0 % | 0.00 | 0.07 | - | 232.3k |
| Rogue-Subtlety | Unseen Blade | 1.12M | 1.13M | -16.8k | 2 % | 4 % | 22.0 | 26.1 | 50.7k | 43.5k |
| Shaman-Elemental | Meteor | 163.3k | 188.6k | -25.4k | 0 % | 1 % | 1.00 | 1.71 | 163.3k | 110.0k |
| DeathKnight-Blood | Death's Caress | 6222.0 | 36.2k | -30.0k | 0 % | 0 % | 1.00 | 8.86 | 6222.0 | 4092.3 |
| DeathKnight-Blood | Devour Morsel | 136.2k | 177.1k | -40.9k | 1 % | 1 % | 19.0 | 15.4 | 7167.3 | 11.5k |
| Paladin-Holy | Melee | 38.1k | 97.4k | -59.3k | 1 % | 2 % | 17.0 | 43.8 | 2241.1 | 2224.8 |
| Warrior-Arms | Slam | 551.9k | 617.9k | -65.9k | 2 % | 3 % | 6.00 | 9.21 | 92.0k | 67.1k |
| Paladin-Holy | Lesser Weapon | 323.6k | 391.2k | -67.6k | 7 % | 7 % | 15.0 | 24.4 | 21.6k | 16.1k |
| Rogue-Subtlety | Breath of Corruption | 91.1k | 170.9k | -79.8k | 0 % | 1 % | 4.00 | 5.64 | 22.8k | 30.3k |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 97.8k | -97.8k | 0 % | 1 % | 0.00 | 17.0 | - | 5752.5 |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 110.1k | -110.1k | 0 % | 1 % | 0.00 | 16.4 | - | 6704.1 |
| DeathKnight-Blood | Void Eruption | 0.00 | 133.0k | -133.0k | 0 % | 1 % | 0.00 | 23.5 | - | 5660.1 |
| Shaman-Elemental | Acidbrood Scourge | 0.00 | 146.4k | -146.4k | 0 % | 1 % | 0.00 | 14.0 | - | 10.5k |
| Rogue-Subtlety | Acidbrood Scourge | 0.00 | 150.1k | -150.1k | 0 % | 0 % | 0.00 | 13.6 | - | 11.0k |
| Paladin-Holy | Shield of the Righteous | 671.8k | 850.0k | -178.2k | 14 % | 14 % | 23.0 | 28.3 | 29.2k | 30.1k |
| Warrior-Arms | Acidbrood Scourge | 0.00 | 179.7k | -179.7k | 0 % | 1 % | 0.00 | 17.4 | - | 10.3k |
| Paladin-Holy | Forge's Reckoning | 576.8k | 777.6k | -200.8k | 12 % | 13 % | 8.00 | 13.2 | 72.1k | 58.8k |
| Warrior-Arms | Slayer's Strike | 1.73M | 1.95M | -216.8k | 6 % | 8 % | 19.0 | 22.9 | 91.2k | 85.0k |
| Paladin-Holy | Shining Righteousness | 422.3k | 641.8k | -219.5k | 9 % | 11 % | 10.0 | 17.9 | 42.2k | 35.8k |
| Paladin-Holy | Judgment | 258.7k | 480.1k | -221.5k | 5 % | 8 % | 6.00 | 11.4 | 43.1k | 42.0k |
| Paladin-Holy | Holy Shock | 51.5k | 283.7k | -232.2k | 1 % | 5 % | 2.00 | 10.3 | 25.8k | 27.6k |
| Warrior-Arms | Melee | 1.15M | 1.39M | -237.7k | 4 % | 6 % | 41.0 | 49.9 | 28.1k | 27.8k |
| Rogue-Subtlety | Backstab | 491.1k | 827.8k | -336.7k | 1 % | 3 % | 17.0 | 33.1 | 28.9k | 25.0k |
| Paladin-Holy | Sacred Weapon | 957.1k | 1.30M | -339.8k | 20 % | 22 % | 49.0 | 75.5 | 19.5k | 17.2k |
| Warrior-Arms | Overpower | 1.92M | 2.28M | -360.1k | 6 % | 10 % | 19.0 | 20.8 | 100.8k | 109.5k |
| DeathKnight-Blood | Heart Strike | 1.23M | 1.61M | -380.6k | 5 % | 9 % | 43.0 | 53.6 | 28.5k | 30.0k |
| Warrior-Arms | Perfected Guillotine | 512.3k | 910.2k | -397.9k | 2 % | 4 % | 8.00 | 9.93 | 64.0k | 91.7k |
| Shaman-Elemental | Lightning Bolt | 778.1k | 1.18M | -400.2k | 2 % | 5 % | 8.00 | 14.9 | 97.3k | 78.9k |
| Shaman-Elemental | Lightning Bolt Overload | 205.4k | 627.3k | -421.9k | 1 % | 2 % | 8.00 | 21.3 | 25.7k | 29.5k |
| Warrior-Arms | Spoiled Supplies (creature's spell) | 0.00 | 513.7k | -513.7k | 0 % | 2 % | 0.00 | 0.93 | - | 553.2k |
| Shaman-Elemental | Earthquake Overload | 0.00 | 680.2k | -680.2k | 0 % | 3 % | 0.00 | 170.9 | - | 3979.3 |
| Shaman-Elemental | Earthquake | 0.00 | 2.80M | -2.80M | 0 % | 11 % | 0.00 | 123.2 | - | 22.7k |

### walk to the valley: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| DeathKnight-Blood | Death Strike | 19.1k | 11.0k | 8123.7 | 98 % | 39 % | 1.00 | 0.07 | 19.1k | 154.1k |
| DeathKnight-Blood | Melee | 291.9 | 0.00 | 291.9 | 2 % | 0 % | 0.43 | 0.00 | 681.0 | - |
| Paladin-Holy | Consecration | 0.00 | 7.00 | -7.00 | - | 1 % | 0.00 | 0.07 | - | 98.0 |
| Rogue-Subtlety | Goremaw's Bite | 0.00 | 132.0 | -132.0 | - | 3 % | 0.00 | 0.07 | - | 1848.0 |
| Rogue-Subtlety | Lingering Shadow | 0.00 | 544.9 | -544.9 | - | 11 % | 0.00 | 0.07 | - | 7629.0 |
| Paladin-Holy | Lesser Weapon | 0.00 | 817.9 | -817.9 | - | 99 % | 0.00 | 0.07 | - | 11.4k |
| Rogue-Subtlety | Backstab | 0.00 | 917.4 | -917.4 | - | 18 % | 0.00 | 0.07 | - | 12.8k |
| Warrior-Arms | Deep Wounds | 0.00 | 1004.6 | -1004.6 | - | 3 % | 0.00 | 0.07 | - | 14.1k |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 0.00 | 1493.8 | -1493.8 | - | 30 % | 0.00 | 0.07 | - | 20.9k |
| DeathKnight-Blood | Death's Caress | 0.00 | 1847.1 | -1847.1 | 0 % | 7 % | 0.00 | 0.57 | - | 3232.4 |
| Rogue-Subtlety | Unseen Blade | 0.00 | 1963.1 | -1963.1 | - | 39 % | 0.00 | 0.07 | - | 27.5k |
| Warrior-Arms | Bladestorm | 0.00 | 1995.2 | -1995.2 | - | 6 % | 0.00 | 0.07 | - | 27.9k |
| Shaman-Elemental | Lava Burst Overload | 0.00 | 2821.0 | -2821.0 | - | 6 % | 0.00 | 0.14 | - | 19.7k |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 3289.2 | -3289.2 | 0 % | 12 % | 0.00 | 0.57 | - | 5756.1 |
| Shaman-Elemental | Lava Burst | 0.00 | 4308.8 | -4308.8 | - | 9 % | 0.00 | 0.07 | - | 60.3k |
| DeathKnight-Blood | Void Eruption | 0.00 | 5072.6 | -5072.6 | 0 % | 18 % | 0.00 | 1.14 | - | 4438.5 |
| Warrior-Arms | Slayer's Strike | 0.00 | 6783.6 | -6783.6 | - | 21 % | 0.00 | 0.14 | - | 47.5k |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 7146.2 | -7146.2 | 0 % | 25 % | 0.00 | 1.14 | - | 6252.9 |
| Warrior-Arms | Execute | 0.00 | 9005.5 | -9005.5 | - | 28 % | 0.00 | 0.07 | - | 126.1k |
| Warrior-Arms | Mortal Strike | 0.00 | 13.8k | -13.8k | - | 42 % | 0.00 | 0.14 | - | 96.3k |
| Shaman-Elemental | Elemental Blast | 0.00 | 40.8k | -40.8k | - | 85 % | 0.00 | 0.07 | - | 570.8k |

### valley: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Rogue-Subtlety | Black Powder | 14.93M | 12.50M | 2.42M | 16 % | 15 % | 327.0 | 269.0 | 45.6k | 46.5k |
| Shaman-Elemental | Chain Lightning | 15.77M | 14.11M | 1.66M | 21 % | 16 % | 481.0 | 413.2 | 32.8k | 34.2k |
| Rogue-Subtlety | Nimble Flurry | 12.95M | 11.31M | 1.64M | 14 % | 14 % | 1399.0 | 1267.7 | 9256.3 | 8918.8 |
| Rogue-Subtlety | Lingering Shadow | 6.57M | 5.02M | 1.55M | 7 % | 6 % | 772.0 | 678.1 | 8510.8 | 7399.6 |
| Warrior-Arms | Mortal Strike | 3.92M | 2.42M | 1.51M | 6 % | 4 % | 31.0 | 23.9 | 126.6k | 101.0k |
| Rogue-Subtlety | Black Powder (Shadowed Finishers) | 6.54M | 5.11M | 1.43M | 7 % | 6 % | 326.0 | 261.4 | 20.1k | 19.6k |
| Rogue-Subtlety | Secret Technique (Ancient Arts) | 9.80M | 8.41M | 1.40M | 10 % | 10 % | 41.0 | 43.1 | 239.1k | 195.2k |
| Warrior-Arms | Bladestorm | 14.63M | 13.24M | 1.39M | 23 % | 21 % | 422.0 | 422.4 | 34.7k | 31.3k |
| DeathKnight-Blood | Death Strike | 8.78M | 7.66M | 1.12M | 24 % | 17 % | 143.0 | 116.6 | 61.4k | 65.7k |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 6.68M | 5.59M | 1.10M | 7 % | 7 % | 86.0 | 957.5 | 77.7k | 5836.3 |
| Rogue-Subtlety | Shadow Blades | 6.20M | 5.34M | 859.2k | 7 % | 6 % | 606.0 | 395.9 | 10.2k | 13.5k |
| Rogue-Subtlety | Shuriken Storm | 6.04M | 5.21M | 834.7k | 6 % | 6 % | 259.0 | 262.8 | 23.3k | 19.8k |
| Warrior-Arms | Execute | 4.41M | 3.77M | 644.3k | 7 % | 6 % | 36.0 | 28.7 | 122.6k | 131.2k |
| DeathKnight-Blood | Perfected Guillotine | 629.4k | 0.00 | 629.4k | 2 % | 0 % | 9.00 | 0.00 | 69.9k | - |
| Shaman-Elemental | Chain Lightning Overload | 4.45M | 3.88M | 572.6k | 6 % | 4 % | 324.0 | 251.8 | 13.7k | 15.4k |
| Warrior-Arms | Deep Wounds | 1.93M | 1.41M | 516.9k | 3 % | 2 % | 249.0 | 213.6 | 7737.6 | 6600.7 |
| DeathKnight-Blood | Melee | 1.85M | 1.35M | 497.3k | 5 % | 3 % | 167.0 | 164.3 | 11.1k | 8227.7 |
| Warrior-Arms | Slayer's Strike | 2.61M | 2.12M | 495.2k | 4 % | 3 % | 30.0 | 22.2 | 87.1k | 95.4k |
| Rogue-Subtlety | Goremaw's Bite | 1.14M | 810.7k | 326.0k | 1 % | 1 % | 50.0 | 48.7 | 22.7k | 16.6k |
| Paladin-Holy | Acidbrood Scourge | 322.0k | 0.00 | 322.0k | 3 % | 0 % | 53.0 | 0.00 | 6076.3 | - |
| Rogue-Subtlety | Eviscerate (Ancient Arts) | 914.2k | 611.4k | 302.9k | 1 % | 1 % | 3.00 | 4.71 | 304.7k | 129.7k |
| Rogue-Subtlety | Black Powder (Ancient Arts) | 6.09M | 5.83M | 263.8k | 6 % | 7 % | 144.0 | 134.7 | 42.3k | 43.3k |
| Rogue-Subtlety | Secret Technique | 11.26M | 11.00M | 262.8k | 12 % | 13 % | 122.0 | 133.8 | 92.3k | 82.2k |
| Rogue-Subtlety | Lashe Macabre | 1.42M | 1.22M | 195.7k | 1 % | 1 % | 24.0 | 21.9 | 59.1k | 55.7k |
| Rogue-Subtlety | Melee | 851.0k | 691.6k | 159.4k | 1 % | 1 % | 213.0 | 164.9 | 3995.3 | 4193.4 |
| DeathKnight-Blood | Venomfang Burst | 474.8k | 332.6k | 142.2k | 1 % | 1 % | 190.0 | 120.2 | 2498.9 | 2766.4 |
| Paladin-Holy | Divine Guidance | 619.9k | 499.8k | 120.1k | 5 % | 3 % | 84.0 | 130.9 | 7380.2 | 3817.3 |
| Warrior-Arms | Void Eruption | 819.0k | 699.8k | 119.1k | 1 % | 1 % | 112.0 | 107.0 | 7312.3 | 6540.7 |
| Paladin-Holy | Lesser Weapon | 450.7k | 361.1k | 89.7k | 4 % | 2 % | 25.0 | 22.0 | 18.0k | 16.4k |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 1.36M | 1.28M | 83.5k | 1 % | 2 % | 18.0 | 23.4 | 75.8k | 54.7k |
| DeathKnight-Blood | Marrowrend | 163.5k | 88.9k | 74.6k | 0 % | 0 % | 15.0 | 6.07 | 10.9k | 14.6k |
| DeathKnight-Blood | Blood Draw | 88.6k | 43.3k | 45.3k | 0 % | 0 % | 12.0 | 2.79 | 7382.3 | 15.6k |
| Rogue-Subtlety | Instant Poison | 289.1k | 246.7k | 42.3k | 0 % | 0 % | 311.0 | 316.7 | 929.4 | 779.1 |
| Rogue-Subtlety | Void Eruption | 595.5k | 556.3k | 39.2k | 1 % | 1 % | 84.0 | 83.4 | 7089.3 | 6667.8 |
| Shaman-Elemental | Rune of Unleashed Fire | 80.6k | 42.3k | 38.3k | 0 % | 0 % | 14.0 | 14.7 | 5755.1 | 2874.9 |
| Warrior-Arms | Colossus Smash | 703.3k | 667.1k | 36.2k | 1 % | 1 % | 32.0 | 29.6 | 22.0k | 22.5k |
| DeathKnight-Blood | Rune of Void-Touched Orbs | 32.3k | 0.00 | 32.3k | 0 % | 0 % | 11.0 | 0.00 | 2931.9 | - |
| DeathKnight-Blood | Venomfang | 106.4k | 82.5k | 23.9k | 0 % | 0 % | 95.0 | 70.2 | 1119.9 | 1175.1 |
| Shaman-Elemental | Immolate | 145.7k | 124.1k | 21.7k | 0 % | 0 % | 19.0 | 11.4 | 7669.9 | 10.9k |
| Rogue-Subtlety | Rune of Unleashed Fire | 57.5k | 36.0k | 21.5k | 0 % | 0 % | 10.0 | 12.5 | 5753.8 | 2879.2 |
| Warrior-Arms | Slam | 1.48M | 1.46M | 18.0k | 2 % | 2 % | 18.0 | 18.4 | 82.3k | 79.4k |
| DeathKnight-Blood | Rune of Lingering | 51.4k | 39.7k | 11.7k | 0 % | 0 % | 70.0 | 107.4 | 734.7 | 370.1 |
| DeathKnight-Blood | Devour Morsel | 131.5k | 121.2k | 10.3k | 0 % | 0 % | 13.0 | 10.4 | 10.1k | 11.6k |
| Warrior-Arms | Rune of Lingering | 42.5k | 38.3k | 4243.9 | 0 % | 0 % | 118.0 | 105.9 | 360.2 | 361.5 |
| Rogue-Subtlety | Devour Morsel | 173.1k | 170.9k | 2248.0 | 0 % | 0 % | 8.00 | 8.36 | 21.6k | 20.4k |
| Shaman-Elemental | Rune of Lingering | 35.2k | 33.9k | 1355.4 | 0 % | 0 % | 98.0 | 94.3 | 359.7 | 359.5 |
| Warrior-Arms | Rune of Unleashed Fire | 92.4k | 92.3k | 99.3 | 0 % | 0 % | 16.0 | 16.4 | 5775.7 | 5619.0 |
| Shaman-Elemental | Lightning Shield | 1339.0 | 1699.1 | -360.1 | 0 % | 0 % | 1.00 | 0.57 | 1339.0 | 2973.4 |
| Shaman-Elemental | Flametongue Attack | 0.00 | 440.1 | -440.1 | 0 % | 0 % | 0.00 | 2.57 | - | 171.1 |
| Shaman-Elemental | Melee | 0.00 | 749.5 | -749.5 | 0 % | 0 % | 0.00 | 2.57 | - | 291.5 |
| Rogue-Subtlety | Shuriken Toss | 0.00 | 887.7 | -887.7 | 0 % | 0 % | 0.00 | 0.79 | - | 1129.8 |
| Warrior-Arms | Heroic Leap | 0.00 | 1835.1 | -1835.1 | 0 % | 0 % | 0.00 | 0.93 | - | 1976.2 |
| Warrior-Arms | Venomfang | 185.9k | 189.7k | -3877.6 | 0 % | 0 % | 105.0 | 104.5 | 1770.0 | 1815.6 |
| Rogue-Subtlety | Rune of Lingering | 25.5k | 29.6k | -4061.7 | 0 % | 0 % | 71.0 | 82.2 | 359.5 | 359.9 |
| Warrior-Arms | Charge | 0.00 | 4245.6 | -4245.6 | 0 % | 0 % | 0.00 | 2.29 | - | 1857.5 |
| Warrior-Arms | Storm Bolt | 0.00 | 5607.9 | -5607.9 | 0 % | 0 % | 0.00 | 2.07 | - | 2707.2 |
| Warrior-Arms | Rend | 2.08M | 2.09M | -5712.9 | 3 % | 3 % | 373.0 | 356.4 | 5580.5 | 5856.0 |
| Rogue-Subtlety | Breath of Corruption | 110.9k | 120.3k | -9477.8 | 0 % | 0 % | 3.00 | 4.79 | 37.0k | 25.1k |
| Shaman-Elemental | Call Lightning | 84.6k | 94.2k | -9552.7 | 0 % | 0 % | 2.00 | 2.07 | 42.3k | 45.5k |
| Rogue-Subtlety | Shiv | 3739.0 | 14.7k | -10.9k | 0 % | 0 % | 1.00 | 2.00 | 3739.0 | 7332.8 |
| Rogue-Subtlety | Goremaw's Bite (Shadow Clone) | 0.00 | 11.4k | -11.4k | 0 % | 0 % | 0.00 | 0.36 | - | 32.0k |
| DeathKnight-Blood | Death's Caress | 2375.0 | 14.9k | -12.6k | 0 % | 0 % | 1.00 | 4.21 | 2375.0 | 3541.8 |
| Paladin-Holy | Rune of Lingering | 5004.0 | 18.3k | -13.3k | 0 % | 0 % | 14.0 | 51.2 | 357.4 | 357.8 |
| Paladin-Holy | Hammer of Wrath | 288.5k | 302.3k | -13.8k | 2 % | 2 % | 3.00 | 2.93 | 96.2k | 103.2k |
| Shaman-Elemental | Elemental Blast Overload | 0.00 | 14.1k | -14.1k | 0 % | 0 % | 0.00 | 0.14 | - | 99.0k |
| Warrior-Arms | Melee | 1.12M | 1.13M | -17.6k | 2 % | 2 % | 39.0 | 40.1 | 28.6k | 28.3k |
| DeathKnight-Blood | Claw | 14.2k | 35.9k | -21.6k | 0 % | 0 % | 11.0 | 25.9 | 1295.4 | 1384.0 |
| Paladin-Holy | Forge's Reckoning | 2.45M | 2.47M | -27.8k | 20 % | 15 % | 65.0 | 68.4 | 37.6k | 36.1k |
| Shaman-Elemental | Fire Blast | 518.5k | 550.2k | -31.7k | 1 % | 1 % | 7.00 | 7.36 | 74.1k | 74.8k |
| Warrior-Arms | Shockwave | 0.00 | 32.9k | -32.9k | 0 % | 0 % | 0.00 | 16.2 | - | 2027.2 |
| Paladin-Holy | Rune of Unleashed Fire | 11.5k | 45.8k | -34.4k | 0 % | 0 % | 2.00 | 8.00 | 5725.5 | 5726.4 |
| Rogue-Subtlety | Backstab | 0.00 | 38.2k | -38.2k | 0 % | 0 % | 0.00 | 1.86 | - | 20.6k |
| Shaman-Elemental | Meteor | 890.2k | 938.0k | -47.8k | 1 % | 1 % | 8.00 | 8.00 | 111.3k | 117.3k |
| Paladin-Holy | Melee | 33.0k | 81.1k | -48.1k | 0 % | 1 % | 14.0 | 35.1 | 2357.1 | 2306.5 |
| Rogue-Subtlety | Eviscerate (Shadowed Finishers) | 0.00 | 49.6k | -49.6k | 0 % | 0 % | 0.00 | 1.57 | - | 31.6k |
| Warrior-Arms | Perfected Guillotine | 1.14M | 1.19M | -49.9k | 2 % | 2 % | 10.0 | 12.5 | 113.6k | 94.8k |
| Rogue-Subtlety | Shadowstrike | 29.1k | 86.1k | -57.0k | 0 % | 0 % | 1.00 | 1.07 | 29.1k | 80.3k |
| Paladin-Holy | Judgment | 340.0k | 401.8k | -61.9k | 3 % | 3 % | 8.00 | 9.07 | 42.5k | 44.3k |
| Shaman-Elemental | Wind Gust | 138.6k | 211.1k | -72.5k | 0 % | 0 % | 5.00 | 6.57 | 27.7k | 32.1k |
| Paladin-Holy | Holy Shock | 115.2k | 200.2k | -85.0k | 1 % | 1 % | 4.00 | 7.00 | 28.8k | 28.6k |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 87.6k | -87.6k | 0 % | 0 % | 0.00 | 15.2 | - | 5755.2 |
| Shaman-Elemental | Lava Burst Overload | 2.41M | 2.51M | -105.0k | 3 % | 3 % | 70.0 | 72.9 | 34.4k | 34.5k |
| Shaman-Elemental | Flame Shock | 2.20M | 2.31M | -106.7k | 3 % | 3 % | 370.0 | 379.1 | 5949.6 | 6088.7 |
| Warrior-Arms | Venomfang Burst | 744.5k | 864.3k | -119.9k | 1 % | 1 % | 182.0 | 208.0 | 4090.6 | 4155.5 |
| Rogue-Subtlety | Unseen Blade | 764.2k | 912.3k | -148.1k | 1 % | 1 % | 16.0 | 19.5 | 47.8k | 46.8k |
| Rogue-Subtlety | Eviscerate | 0.00 | 156.0k | -156.0k | 0 % | 0 % | 0.00 | 1.86 | - | 84.0k |
| Warrior-Arms | Rotten Supplies (creature's spell) | 0.00 | 167.6k | -167.6k | 0 % | 0 % | 0.00 | 0.71 | - | 234.6k |
| Shaman-Elemental | Elemental Blast | 263.0k | 441.1k | -178.1k | 0 % | 0 % | 12.0 | 13.9 | 21.9k | 31.8k |
| Shaman-Elemental | Void Eruption | 369.2k | 575.4k | -206.3k | 0 % | 1 % | 45.0 | 88.5 | 8203.5 | 6502.0 |
| Paladin-Holy | Shining Righteousness | 473.0k | 684.8k | -211.8k | 4 % | 4 % | 14.0 | 18.4 | 33.8k | 37.2k |
| Warrior-Arms | Heroic Strike | 2.23M | 2.45M | -216.9k | 4 % | 4 % | 14.0 | 12.4 | 159.2k | 196.7k |
| DeathKnight-Blood | Earth Bolt (creature's spell) | 0.00 | 248.0k | -248.0k | 0 % | 1 % | 0.00 | 0.36 | - | 694.3k |
| DeathKnight-Blood | Bloody Demise | 1.39M | 1.69M | -300.8k | 4 % | 4 % | 24.0 | 25.9 | 57.8k | 65.1k |
| Warrior-Arms | Overpower | 1.91M | 2.24M | -329.4k | 3 % | 3 % | 14.0 | 20.8 | 136.1k | 107.5k |
| DeathKnight-Blood | Death and Decay | 1.19M | 1.52M | -335.6k | 3 % | 3 % | 726.0 | 770.0 | 1633.1 | 1975.6 |
| DeathKnight-Blood | Infliction of Sorrow | 539.6k | 938.1k | -398.6k | 1 % | 2 % | 42.0 | 63.6 | 12.8k | 14.7k |
| Shaman-Elemental | Stormfury | 3.78M | 4.20M | -424.6k | 5 % | 5 % | 74.0 | 106.9 | 51.1k | 39.3k |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 461.5k | -461.5k | 0 % | 1 % | 0.00 | 78.2 | - | 5900.3 |
| Warrior-Arms | Concussive Slam | 1.80M | 2.27M | -467.9k | 3 % | 4 % | 144.0 | 161.1 | 12.5k | 14.1k |
| DeathKnight-Blood | Void Eruption | 0.00 | 474.9k | -474.9k | 0 % | 1 % | 0.00 | 103.9 | - | 4569.3 |
| Rogue-Subtlety | Acidbrood Scourge | 0.00 | 490.3k | -490.3k | 0 % | 1 % | 0.00 | 56.4 | - | 8689.2 |
| Shaman-Elemental | Acidbrood Scourge | 0.00 | 574.9k | -574.9k | 0 % | 1 % | 0.00 | 64.8 | - | 8873.6 |
| Paladin-Holy | Consecration | 1.21M | 1.80M | -589.2k | 10 % | 11 % | 1351.0 | 2051.9 | 898.2 | 878.5 |
| DeathKnight-Blood | Vampiric Strike | 4.20M | 4.79M | -593.7k | 11 % | 10 % | 217.0 | 217.2 | 19.3k | 22.1k |
| Warrior-Arms | Acidbrood Scourge | 0.00 | 654.9k | -654.9k | 0 % | 1 % | 0.00 | 74.5 | - | 8790.9 |
| DeathKnight-Blood | Corrupted Blood | 994.1k | 1.67M | -679.1k | 3 % | 4 % | 34.0 | 40.9 | 29.2k | 41.0k |
| Warrior-Arms | Earth Bolt (creature's spell) | 0.00 | 755.9k | -755.9k | 0 % | 1 % | 0.00 | 1.14 | - | 661.4k |
| Warrior-Arms | Cleave | 5.95M | 6.76M | -801.8k | 9 % | 10 % | 161.0 | 170.9 | 37.0k | 39.5k |
| Warrior-Arms | Reap the Storm | 12.04M | 12.98M | -942.1k | 19 % | 20 % | 171.0 | 181.7 | 70.4k | 71.4k |
| Shaman-Elemental | Lava Burst | 7.11M | 8.41M | -1.30M | 10 % | 9 % | 128.0 | 146.0 | 55.6k | 57.6k |
| Shaman-Elemental | Voltaic Blaze | 2.97M | 4.35M | -1.38M | 4 % | 5 % | 41.0 | 53.5 | 72.4k | 81.3k |
| DeathKnight-Blood | Blood Plague | 3.77M | 5.21M | -1.44M | 10 % | 11 % | 1045.0 | 1135.3 | 3608.4 | 4590.4 |
| Paladin-Holy | Sacred Weapon | 1.76M | 3.21M | -1.45M | 14 % | 20 % | 167.0 | 314.9 | 10.5k | 10.2k |
| Warrior-Arms | Dreadnaught | 2.98M | 4.71M | -1.73M | 5 % | 7 % | 118.0 | 181.1 | 25.3k | 26.0k |
| Paladin-Holy | Shield of the Righteous | 4.18M | 5.93M | -1.75M | 34 % | 37 % | 128.0 | 193.1 | 32.6k | 30.7k |
| DeathKnight-Blood | The Blood is Life | 2.03M | 3.83M | -1.80M | 5 % | 8 % | 12.0 | 15.2 | 169.0k | 251.7k |
| DeathKnight-Blood | Blood Boil | 8.46M | 10.44M | -1.98M | 23 % | 23 % | 500.0 | 493.8 | 16.9k | 21.1k |
| DeathKnight-Blood | Heart Strike | 2.34M | 5.05M | -2.71M | 6 % | 11 % | 96.0 | 146.8 | 24.4k | 34.4k |
| Shaman-Elemental | Earthquake Overload | 5.78M | 9.91M | -4.13M | 8 % | 11 % | 1588.0 | 2333.8 | 3641.3 | 4246.6 |
| Shaman-Elemental | Earthquake | 27.05M | 35.27M | -8.23M | 37 % | 40 % | 1361.0 | 1526.4 | 19.9k | 23.1k |

### snow field: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Warrior-Arms | Bladestorm | 16.52M | 11.35M | 5.17M | 20 % | 14 % | 557.0 | 404.6 | 29.7k | 28.0k |
| Warrior-Arms | Dreadnaught | 8.51M | 6.34M | 2.17M | 10 % | 8 % | 289.0 | 220.4 | 29.5k | 28.8k |
| Rogue-Subtlety | Black Powder | 16.21M | 14.14M | 2.07M | 17 % | 15 % | 481.0 | 372.1 | 33.7k | 38.0k |
| Rogue-Subtlety | Lingering Shadow | 7.62M | 5.79M | 1.82M | 8 % | 6 % | 1302.0 | 973.1 | 5848.8 | 5952.2 |
| Warrior-Arms | Mortal Strike | 3.94M | 2.39M | 1.55M | 5 % | 3 % | 35.0 | 19.3 | 112.5k | 124.0k |
| DeathKnight-Blood | Death Strike | 10.24M | 9.01M | 1.23M | 19 % | 13 % | 161.0 | 135.9 | 63.6k | 66.3k |
| DeathKnight-Blood | Perfected Guillotine | 1.11M | 0.00 | 1.11M | 2 % | 0 % | 22.0 | 0.00 | 50.4k | - |
| Rogue-Subtlety | Black Powder (Shadowed Finishers) | 6.93M | 5.83M | 1.10M | 7 % | 6 % | 485.0 | 365.4 | 14.3k | 16.0k |
| DeathKnight-Blood | Venomfang Burst | 1.59M | 508.7k | 1.08M | 3 % | 1 % | 606.0 | 169.4 | 2617.9 | 3002.4 |
| Warrior-Arms | Heroic Strike | 3.89M | 2.85M | 1.05M | 5 % | 4 % | 21.0 | 12.8 | 185.5k | 222.8k |
| Paladin-Holy | Consecration | 4.31M | 3.27M | 1.03M | 18 % | 14 % | 4372.0 | 3255.7 | 984.8 | 1005.1 |
| DeathKnight-Blood | Bloody Demise | 3.61M | 2.75M | 862.9k | 7 % | 4 % | 59.0 | 37.9 | 61.2k | 72.4k |
| Paladin-Holy | Acidbrood Scourge | 735.0k | 0.00 | 735.0k | 3 % | 0 % | 126.0 | 0.00 | 5833.6 | - |
| Paladin-Holy | Forge's Reckoning | 3.86M | 3.14M | 721.2k | 16 % | 14 % | 115.0 | 84.6 | 33.6k | 37.2k |
| Rogue-Subtlety | Shuriken Storm | 7.36M | 6.65M | 707.8k | 8 % | 7 % | 413.0 | 399.4 | 17.8k | 16.6k |
| Paladin-Holy | Shield of the Righteous | 9.34M | 8.66M | 679.2k | 38 % | 37 % | 271.0 | 257.6 | 34.5k | 33.6k |
| Warrior-Arms | Venomfang Burst | 2.05M | 1.52M | 530.8k | 2 % | 2 % | 438.0 | 334.5 | 4672.5 | 4531.5 |
| Warrior-Arms | Cleave | 10.95M | 10.56M | 385.1k | 13 % | 13 % | 288.0 | 269.1 | 38.0k | 39.3k |
| Warrior-Arms | Colossus Smash | 1.10M | 718.3k | 383.7k | 1 % | 1 % | 51.0 | 33.1 | 21.6k | 21.7k |
| Rogue-Subtlety | Eviscerate (Ancient Arts) | 1.02M | 638.3k | 379.8k | 1 % | 1 % | 5.00 | 5.21 | 203.6k | 122.4k |
| Warrior-Arms | Rend | 4.38M | 4.05M | 329.1k | 5 % | 5 % | 705.0 | 617.9 | 6213.5 | 6557.3 |
| Rogue-Subtlety | Goremaw's Bite | 768.9k | 442.8k | 326.1k | 1 % | 0 % | 33.0 | 25.6 | 23.3k | 17.3k |
| Shaman-Elemental | Meteor | 1.26M | 945.9k | 318.3k | 2 % | 1 % | 8.00 | 7.93 | 158.0k | 119.3k |
| Rogue-Subtlety | Nimble Flurry | 14.31M | 14.00M | 315.6k | 15 % | 15 % | 1792.0 | 1916.1 | 7988.2 | 7306.2 |
| DeathKnight-Blood | Blood Draw | 373.1k | 71.6k | 301.5k | 1 % | 0 % | 46.0 | 5.29 | 8111.6 | 13.5k |
| DeathKnight-Blood | Melee | 1.69M | 1.46M | 229.7k | 3 % | 2 % | 154.0 | 150.9 | 11.0k | 9697.1 |
| Paladin-Holy | Lesser Weapon | 678.0k | 457.4k | 220.6k | 3 % | 2 % | 38.0 | 24.4 | 17.8k | 18.8k |
| Shaman-Elemental | Fire Blast | 796.7k | 609.2k | 187.5k | 1 % | 1 % | 10.0 | 9.64 | 79.7k | 63.2k |
| Paladin-Holy | Judgment | 693.7k | 542.4k | 151.3k | 3 % | 2 % | 12.0 | 10.9 | 57.8k | 49.6k |
| DeathKnight-Blood | Venomfang | 238.7k | 91.0k | 147.7k | 0 % | 0 % | 190.0 | 77.0 | 1256.2 | 1181.3 |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 4.38M | 4.25M | 134.8k | 5 % | 4 % | 51.0 | 686.8 | 85.9k | 6183.4 |
| Rogue-Subtlety | Shadowstrike | 197.4k | 63.1k | 134.3k | 0 % | 0 % | 3.00 | 0.86 | 65.8k | 73.7k |
| Rogue-Subtlety | Shadow Blades | 5.66M | 5.55M | 103.0k | 6 % | 6 % | 731.0 | 508.6 | 7739.8 | 10.9k |
| Shaman-Elemental | Flame Shock | 2.92M | 2.83M | 88.7k | 4 % | 3 % | 504.0 | 502.5 | 5792.5 | 5633.3 |
| Paladin-Holy | Hammer of Wrath | 434.5k | 345.9k | 88.5k | 2 % | 1 % | 5.00 | 3.21 | 86.9k | 107.6k |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 1.65M | 1.57M | 81.6k | 2 % | 2 % | 24.0 | 31.3 | 68.8k | 50.2k |
| DeathKnight-Blood | Marrowrend | 152.0k | 89.6k | 62.4k | 0 % | 0 % | 13.0 | 5.29 | 11.7k | 17.0k |
| Rogue-Subtlety | Devour Morsel | 271.5k | 230.7k | 40.8k | 0 % | 0 % | 11.0 | 10.6 | 24.7k | 21.8k |
| Rogue-Subtlety | Lashe Macabre | 1.38M | 1.34M | 36.8k | 1 % | 1 % | 25.0 | 25.4 | 55.2k | 52.9k |
| Warrior-Arms | Shockwave | 55.6k | 18.9k | 36.7k | 0 % | 0 % | 20.0 | 8.43 | 2777.7 | 2239.2 |
| Rogue-Subtlety | Instant Poison | 381.8k | 349.8k | 32.1k | 0 % | 0 % | 463.0 | 450.8 | 824.7 | 775.9 |
| DeathKnight-Blood | Rune of Void-Touched Orbs | 31.8k | 0.00 | 31.8k | 0 % | 0 % | 11.0 | 0.00 | 2893.5 | - |
| Shaman-Elemental | Immolate | 103.2k | 72.6k | 30.7k | 0 % | 0 % | 12.0 | 8.64 | 8603.0 | 8396.6 |
| DeathKnight-Blood | Rune of Lingering | 68.4k | 43.3k | 25.1k | 0 % | 0 % | 94.0 | 118.5 | 728.1 | 365.7 |
| Warrior-Arms | Venomfang | 262.9k | 250.1k | 12.8k | 0 % | 0 % | 107.0 | 124.5 | 2457.2 | 2008.8 |
| Paladin-Holy | Rune of Unleashed Fire | 57.1k | 45.0k | 12.1k | 0 % | 0 % | 10.0 | 7.93 | 5711.4 | 5679.1 |
| Shaman-Elemental | Lava Burst Overload | 2.71M | 2.70M | 11.7k | 3 % | 3 % | 77.0 | 84.1 | 35.3k | 32.1k |
| Rogue-Subtlety | Rune of Unleashed Fire | 57.5k | 49.9k | 7632.6 | 0 % | 0 % | 10.0 | 17.4 | 5749.4 | 2860.9 |
| Shaman-Elemental | Rune of Unleashed Fire | 57.5k | 50.2k | 7304.2 | 0 % | 0 % | 10.0 | 17.6 | 5750.1 | 2856.7 |
| Warrior-Arms | Rune of Unleashed Fire | 103.8k | 98.1k | 5773.3 | 0 % | 0 % | 18.0 | 17.4 | 5768.5 | 5649.5 |
| Paladin-Holy | Rune of Lingering | 25.0k | 19.6k | 5462.0 | 0 % | 0 % | 70.0 | 55.1 | 357.5 | 355.2 |
| Warrior-Arms | Rune of Lingering | 47.2k | 42.4k | 4838.2 | 0 % | 0 % | 131.0 | 118.7 | 360.5 | 357.1 |
| DeathKnight-Blood | Gorefiend's Grasp | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| DeathKnight-Blood | Tightening Grasp | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| Shaman-Elemental | Capacitor Totem | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| Shaman-Elemental | Flametongue Attack | 0.00 | 521.3 | -521.3 | 0 % | 0 % | 0.00 | 2.71 | - | 192.1 |
| Warrior-Arms | Heroic Leap | 4287.0 | 4825.8 | -538.8 | 0 % | 0 % | 2.00 | 1.86 | 2143.5 | 2598.5 |
| Shaman-Elemental | Melee | 0.00 | 915.1 | -915.1 | 0 % | 0 % | 0.00 | 2.71 | - | 337.2 |
| Warrior-Arms | Storm Bolt | 0.00 | 1504.6 | -1504.6 | 0 % | 0 % | 0.00 | 0.36 | - | 4212.8 |
| Rogue-Subtlety | Shuriken Toss | 0.00 | 2486.1 | -2486.1 | 0 % | 0 % | 0.00 | 1.14 | - | 2175.3 |
| Shaman-Elemental | Elemental Blast Overload | 0.00 | 4466.1 | -4466.1 | 0 % | 0 % | 0.00 | 0.14 | - | 31.3k |
| Warrior-Arms | Charge | 1135.0 | 8226.1 | -7091.1 | 0 % | 0 % | 1.00 | 3.71 | 1135.0 | 2214.7 |
| Rogue-Subtlety | Shiv | 6300.0 | 14.8k | -8470.9 | 0 % | 0 % | 2.00 | 2.43 | 3150.0 | 6082.1 |
| Shaman-Elemental | Lightning Bolt Overload | 0.00 | 12.5k | -12.5k | 0 % | 0 % | 0.00 | 0.57 | - | 21.8k |
| Rogue-Subtlety | Rune of Lingering | 25.9k | 42.1k | -16.2k | 0 % | 0 % | 72.0 | 117.6 | 359.5 | 357.7 |
| Shaman-Elemental | Rune of Lingering | 26.2k | 42.8k | -16.5k | 0 % | 0 % | 73.0 | 119.7 | 359.5 | 357.2 |
| Paladin-Holy | Melee | 77.5k | 95.1k | -17.6k | 0 % | 0 % | 29.0 | 38.9 | 2671.6 | 2446.9 |
| DeathKnight-Blood | Claw | 0.00 | 23.1k | -23.1k | 0 % | 0 % | 0.00 | 13.8 | - | 1678.7 |
| DeathKnight-Blood | Death's Caress | 8185.0 | 37.2k | -29.1k | 0 % | 0 % | 3.00 | 10.4 | 2728.3 | 3595.9 |
| Shaman-Elemental | Lightning Bolt | 0.00 | 30.2k | -30.2k | 0 % | 0 % | 0.00 | 0.50 | - | 60.5k |
| Rogue-Subtlety | Backstab | 0.00 | 33.3k | -33.3k | 0 % | 0 % | 0.00 | 1.79 | - | 18.7k |
| Rogue-Subtlety | Eviscerate (Shadowed Finishers) | 0.00 | 36.8k | -36.8k | 0 % | 0 % | 0.00 | 1.21 | - | 30.3k |
| Shaman-Elemental | Call Lightning | 27.8k | 65.0k | -37.2k | 0 % | 0 % | 1.00 | 1.79 | 27.8k | 36.4k |
| Rogue-Subtlety | Black Powder (Ancient Arts) | 7.11M | 7.15M | -38.2k | 7 % | 7 % | 241.0 | 201.7 | 29.5k | 35.5k |
| Paladin-Holy | Divine Guidance | 566.2k | 616.0k | -49.8k | 2 % | 3 % | 229.0 | 196.8 | 2472.6 | 3130.5 |
| Rogue-Subtlety | Breath of Corruption | 130.1k | 186.2k | -56.1k | 0 % | 0 % | 5.00 | 6.79 | 26.0k | 27.4k |
| DeathKnight-Blood | Devour Morsel | 96.3k | 153.5k | -57.3k | 0 % | 0 % | 10.0 | 12.5 | 9625.5 | 12.3k |
| Rogue-Subtlety | Unseen Blade | 953.7k | 1.01M | -59.9k | 1 % | 1 % | 19.0 | 23.1 | 50.2k | 43.8k |
| Shaman-Elemental | Wind Gust | 80.6k | 156.9k | -76.3k | 0 % | 0 % | 3.00 | 5.36 | 26.9k | 29.3k |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 94.3k | -94.3k | 0 % | 0 % | 0.00 | 16.5 | - | 5713.4 |
| Rogue-Subtlety | Melee | 953.8k | 1.06M | -101.9k | 1 % | 1 % | 262.0 | 248.1 | 3640.4 | 4255.5 |
| Paladin-Holy | Holy Shock | 214.9k | 318.4k | -103.5k | 1 % | 1 % | 8.00 | 10.1 | 26.9k | 31.6k |
| Rogue-Subtlety | Eviscerate | 0.00 | 104.1k | -104.1k | 0 % | 0 % | 0.00 | 1.36 | - | 76.7k |
| Warrior-Arms | Perfected Guillotine | 1.42M | 1.55M | -131.8k | 2 % | 2 % | 16.0 | 14.8 | 88.5k | 104.7k |
| Rogue-Subtlety | Void Eruption | 662.5k | 803.0k | -140.5k | 1 % | 1 % | 105.0 | 130.0 | 6309.6 | 6177.2 |
| Warrior-Arms | Deep Wounds | 1.55M | 1.70M | -153.8k | 2 % | 2 % | 218.0 | 241.9 | 7115.3 | 7047.3 |
| Shaman-Elemental | Elemental Blast | 200.5k | 355.2k | -154.7k | 0 % | 0 % | 9.00 | 13.4 | 22.3k | 26.6k |
| Warrior-Arms | Void Eruption | 850.1k | 1.04M | -189.0k | 1 % | 1 % | 116.0 | 159.9 | 7328.2 | 6497.3 |
| Warrior-Arms | Overpower | 2.87M | 3.06M | -189.2k | 3 % | 4 % | 24.0 | 25.6 | 119.5k | 119.3k |
| Paladin-Holy | Shining Righteousness | 634.3k | 827.3k | -192.9k | 3 % | 4 % | 16.0 | 21.6 | 39.6k | 38.4k |
| DeathKnight-Blood | Death and Decay | 1.98M | 2.23M | -248.1k | 4 % | 3 % | 1096.0 | 989.6 | 1806.0 | 2250.9 |
| Warrior-Arms | Slayer's Strike | 2.25M | 2.52M | -274.4k | 3 % | 3 % | 22.0 | 26.0 | 102.1k | 97.0k |
| Warrior-Arms | Melee | 1.26M | 1.57M | -303.8k | 2 % | 2 % | 43.0 | 51.4 | 29.4k | 30.5k |
| Warrior-Arms | Concussive Slam | 3.21M | 3.57M | -369.3k | 4 % | 4 % | 284.0 | 268.4 | 11.3k | 13.3k |
| Shaman-Elemental | Void Eruption | 549.7k | 958.0k | -408.4k | 1 % | 1 % | 97.0 | 163.2 | 5666.6 | 5869.7 |
| Warrior-Arms | Slam | 1.38M | 1.87M | -495.0k | 2 % | 2 % | 17.0 | 23.9 | 81.1k | 78.3k |
| DeathKnight-Blood | Vampiric Strike | 4.25M | 4.78M | -529.4k | 8 % | 7 % | 233.0 | 192.6 | 18.3k | 24.8k |
| DeathKnight-Blood | Infliction of Sorrow | 637.1k | 1.19M | -552.4k | 1 % | 2 % | 51.0 | 64.6 | 12.5k | 18.4k |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 612.4k | -612.4k | 0 % | 1 % | 0.00 | 105.7 | - | 5792.8 |
| Shaman-Elemental | Voltaic Blaze | 4.10M | 4.79M | -690.2k | 5 % | 5 % | 57.0 | 62.1 | 72.0k | 77.2k |
| Rogue-Subtlety | Acidbrood Scourge | 0.00 | 831.9k | -831.9k | 0 % | 1 % | 0.00 | 100.8 | - | 8254.1 |
| Shaman-Elemental | Acidbrood Scourge | 0.00 | 837.7k | -837.7k | 0 % | 1 % | 0.00 | 106.3 | - | 7881.8 |
| DeathKnight-Blood | Void Eruption | 0.00 | 847.8k | -847.8k | 0 % | 1 % | 0.00 | 195.5 | - | 4336.5 |
| DeathKnight-Blood | Heart Strike | 5.23M | 6.09M | -864.2k | 10 % | 9 % | 135.0 | 149.0 | 38.7k | 40.9k |
| Shaman-Elemental | Stormfury | 2.24M | 3.19M | -949.1k | 3 % | 3 % | 95.0 | 95.7 | 23.5k | 33.3k |
| Warrior-Arms | Acidbrood Scourge | 0.00 | 1.03M | -1.03M | 0 % | 1 % | 0.00 | 113.9 | - | 9075.0 |
| Shaman-Elemental | Chain Lightning Overload | 2.78M | 3.84M | -1.06M | 4 % | 4 % | 207.0 | 272.1 | 13.4k | 14.1k |
| DeathKnight-Blood | Frostbite (creature's spell) | 0.00 | 1.08M | -1.08M | 0 % | 2 % | 0.00 | 2.64 | - | 410.5k |
| Shaman-Elemental | Lava Burst | 7.31M | 8.52M | -1.21M | 9 % | 9 % | 128.0 | 152.1 | 57.1k | 56.0k |
| DeathKnight-Blood | Corrupted Blood | 858.8k | 2.18M | -1.32M | 2 % | 3 % | 31.0 | 50.1 | 27.7k | 43.4k |
| Warrior-Arms | Execute | 2.74M | 4.41M | -1.68M | 3 % | 5 % | 23.0 | 30.9 | 119.0k | 143.1k |
| Paladin-Holy | Sacred Weapon | 2.88M | 4.81M | -1.93M | 12 % | 21 % | 300.0 | 500.4 | 9609.4 | 9614.0 |
| Rogue-Subtlety | Secret Technique (Ancient Arts) | 7.44M | 9.85M | -2.42M | 8 % | 10 % | 44.0 | 62.9 | 169.0k | 156.8k |
| DeathKnight-Blood | Blood Plague | 5.80M | 8.73M | -2.94M | 11 % | 13 % | 1339.0 | 1669.6 | 4328.6 | 5231.8 |
| Shaman-Elemental | Chain Lightning | 10.00M | 13.30M | -3.30M | 13 % | 14 % | 305.0 | 410.7 | 32.8k | 32.4k |
| DeathKnight-Blood | The Blood is Life | 2.34M | 5.82M | -3.48M | 4 % | 9 % | 18.0 | 17.5 | 130.0k | 332.6k |
| Rogue-Subtlety | Secret Technique | 10.41M | 13.99M | -3.58M | 11 % | 15 % | 134.0 | 194.9 | 77.7k | 71.8k |
| Shaman-Elemental | Earthquake Overload | 8.59M | 12.19M | -3.60M | 11 % | 13 % | 2344.0 | 3123.6 | 3665.2 | 3904.0 |
| Warrior-Arms | Reap the Storm | 14.28M | 18.78M | -4.50M | 17 % | 23 % | 229.0 | 264.9 | 62.4k | 70.9k |
| Shaman-Elemental | Earthquake | 35.12M | 40.32M | -5.19M | 45 % | 42 % | 1835.0 | 1922.1 | 19.1k | 21.0k |
| DeathKnight-Blood | Blood Boil | 13.27M | 19.01M | -5.74M | 25 % | 28 % | 668.0 | 833.9 | 19.9k | 22.8k |

### ridge: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Shaman-Elemental | Chain Lightning | 9.56M | 7.27M | 2.30M | 18 % | 13 % | 256.0 | 208.4 | 37.4k | 34.9k |
| Rogue-Subtlety | Nimble Flurry | 11.63M | 9.60M | 2.03M | 16 % | 16 % | 990.0 | 1065.1 | 11.7k | 9008.5 |
| Rogue-Subtlety | Secret Technique | 7.68M | 6.00M | 1.68M | 10 % | 10 % | 64.0 | 69.8 | 120.1k | 86.0k |
| Rogue-Subtlety | Black Powder | 11.44M | 9.78M | 1.66M | 16 % | 16 % | 182.0 | 149.9 | 62.8k | 65.2k |
| Rogue-Subtlety | Shuriken Storm | 5.28M | 3.71M | 1.56M | 7 % | 6 % | 151.0 | 159.1 | 34.9k | 23.3k |
| Rogue-Subtlety | Lingering Shadow | 5.72M | 4.31M | 1.42M | 8 % | 7 % | 457.0 | 378.2 | 12.5k | 11.4k |
| Rogue-Subtlety | Shadow Blades | 4.85M | 3.68M | 1.18M | 7 % | 6 % | 386.0 | 284.0 | 12.6k | 12.9k |
| DeathKnight-Blood | Perfected Guillotine | 1.16M | 0.00 | 1.16M | 4 % | 0 % | 20.0 | 0.00 | 57.9k | - |
| Rogue-Subtlety | Black Powder (Ancient Arts) | 4.73M | 3.78M | 954.8k | 6 % | 6 % | 81.0 | 60.1 | 58.4k | 62.8k |
| Rogue-Subtlety | Black Powder (Shadowed Finishers) | 4.95M | 4.03M | 913.1k | 7 % | 7 % | 183.0 | 146.3 | 27.0k | 27.6k |
| DeathKnight-Blood | Death Strike | 7.86M | 6.98M | 872.6k | 28 % | 22 % | 114.0 | 112.3 | 68.9k | 62.2k |
| Rogue-Subtlety | Secret Technique (Ancient Arts) | 5.99M | 5.23M | 758.4k | 8 % | 9 % | 21.0 | 22.1 | 285.2k | 237.0k |
| DeathKnight-Blood | Vampiric Strike | 4.75M | 4.01M | 749.2k | 17 % | 13 % | 273.0 | 171.7 | 17.4k | 23.3k |
| Rogue-Subtlety | Eviscerate (Ancient Arts) | 1.38M | 754.1k | 626.2k | 2 % | 1 % | 4.00 | 6.86 | 345.1k | 110.0k |
| Shaman-Elemental | Earthquake | 16.70M | 16.14M | 555.9k | 32 % | 30 % | 715.0 | 736.0 | 23.4k | 21.9k |
| Warrior-Arms | Perfected Guillotine | 1.63M | 1.15M | 484.7k | 4 % | 2 % | 14.0 | 10.6 | 116.7k | 108.6k |
| Rogue-Subtlety | Lashe Macabre | 1.38M | 997.5k | 386.6k | 2 % | 2 % | 21.0 | 19.8 | 65.9k | 50.4k |
| Shaman-Elemental | Meteor | 1.20M | 836.6k | 366.6k | 2 % | 2 % | 8.00 | 7.43 | 150.4k | 112.6k |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 3.17M | 2.84M | 335.9k | 4 % | 5 % | 62.0 | 358.1 | 51.2k | 7923.0 |
| DeathKnight-Blood | Venomfang Burst | 405.0k | 153.4k | 251.7k | 1 % | 0 % | 171.0 | 58.9 | 2368.7 | 2602.7 |
| Paladin-Holy | Hammer of Wrath | 380.1k | 167.6k | 212.5k | 6 % | 2 % | 3.00 | 1.79 | 126.7k | 93.9k |
| Paladin-Holy | Consecration | 910.1k | 723.5k | 186.6k | 15 % | 10 % | 1075.0 | 864.8 | 846.6 | 836.6 |
| Rogue-Subtlety | Goremaw's Bite | 939.5k | 754.5k | 184.9k | 1 % | 1 % | 45.0 | 47.9 | 20.9k | 15.8k |
| Shaman-Elemental | Fire Blast | 587.9k | 412.7k | 175.1k | 1 % | 1 % | 7.00 | 6.93 | 84.0k | 59.6k |
| Paladin-Holy | Lesser Weapon | 437.8k | 287.0k | 150.8k | 7 % | 4 % | 30.0 | 18.7 | 14.6k | 15.3k |
| Paladin-Holy | Acidbrood Scourge | 133.0k | 0.00 | 133.0k | 2 % | 0 % | 20.0 | 0.00 | 6650.2 | - |
| DeathKnight-Blood | Venomfang | 198.0k | 71.2k | 126.8k | 1 % | 0 % | 164.0 | 65.5 | 1207.3 | 1087.2 |
| Warrior-Arms | Venomfang Burst | 480.3k | 353.9k | 126.4k | 1 % | 1 % | 105.0 | 88.1 | 4574.7 | 4018.8 |
| Warrior-Arms | Heroic Strike | 2.79M | 2.68M | 107.6k | 7 % | 6 % | 14.0 | 14.1 | 198.9k | 190.3k |
| Paladin-Holy | Judgment | 501.7k | 430.4k | 71.4k | 8 % | 6 % | 10.0 | 9.79 | 50.2k | 44.0k |
| Rogue-Subtlety | Instant Poison | 232.9k | 171.0k | 62.0k | 0 % | 0 % | 215.0 | 220.7 | 1083.4 | 774.6 |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 1.58M | 1.54M | 36.4k | 2 % | 3 % | 18.0 | 30.9 | 87.6k | 49.8k |
| DeathKnight-Blood | Rune of Void-Touched Orbs | 32.5k | 0.00 | 32.5k | 0 % | 0 % | 11.0 | 0.00 | 2950.5 | - |
| Warrior-Arms | Venomfang | 192.0k | 160.5k | 31.4k | 0 % | 0 % | 86.0 | 89.2 | 2232.1 | 1799.4 |
| Rogue-Subtlety | Rune of Unleashed Fire | 74.7k | 46.8k | 28.0k | 0 % | 0 % | 13.0 | 16.8 | 5749.7 | 2785.4 |
| Warrior-Arms | Dreadnaught | 2.47M | 2.45M | 26.8k | 6 % | 5 % | 70.0 | 69.1 | 35.3k | 35.4k |
| Paladin-Holy | Holy Shock | 172.8k | 146.3k | 26.5k | 3 % | 2 % | 6.00 | 5.50 | 28.8k | 26.6k |
| Warrior-Arms | Execute | 4.32M | 4.29M | 25.3k | 10 % | 9 % | 31.0 | 33.9 | 139.3k | 126.8k |
| DeathKnight-Blood | Rune of Lingering | 58.7k | 38.3k | 20.4k | 0 % | 0 % | 79.0 | 105.9 | 742.9 | 361.3 |
| Shaman-Elemental | Rune of Unleashed Fire | 69.1k | 54.3k | 14.7k | 0 % | 0 % | 12.0 | 19.5 | 5755.2 | 2785.4 |
| Rogue-Subtlety | Devour Morsel | 186.1k | 173.7k | 12.4k | 0 % | 0 % | 8.00 | 8.57 | 23.3k | 20.3k |
| DeathKnight-Blood | Marrowrend | 121.5k | 110.8k | 10.8k | 0 % | 0 % | 9.00 | 7.57 | 13.5k | 14.6k |
| Paladin-Holy | Rune of Unleashed Fire | 57.4k | 48.1k | 9236.2 | 1 % | 1 % | 10.0 | 8.64 | 5736.3 | 5568.4 |
| Warrior-Arms | Void Eruption | 375.5k | 366.4k | 9134.7 | 1 % | 1 % | 42.0 | 48.4 | 8940.2 | 7576.0 |
| Paladin-Holy | Rune of Lingering | 20.8k | 17.5k | 3289.9 | 0 % | 0 % | 58.0 | 50.3 | 358.7 | 348.3 |
| Shaman-Elemental | Immolate | 77.5k | 75.9k | 1591.7 | 0 % | 0 % | 10.0 | 8.57 | 7746.4 | 8851.8 |
| DeathKnight-Blood | Gnaw | 24.0 | 0.00 | 24.0 | 0 % | 0 % | 1.00 | 0.00 | 24.0 | - |
| Warrior-Arms | Impending Victory | 6981.0 | 7956.3 | -975.3 | 0 % | 0 % | 1.00 | 1.43 | 6981.0 | 5569.4 |
| Shaman-Elemental | Flametongue Attack | 0.00 | 1049.7 | -1049.7 | 0 % | 0 % | 0.00 | 6.43 | - | 163.3 |
| Warrior-Arms | Heroic Leap | 5703.0 | 7005.4 | -1302.4 | 0 % | 0 % | 2.00 | 3.29 | 2851.5 | 2132.1 |
| Rogue-Subtlety | Melee | 858.4k | 859.8k | -1405.6 | 1 % | 1 % | 200.0 | 203.3 | 4291.8 | 4229.3 |
| Rogue-Subtlety | Goremaw's Bite (Shadow Clone) | 0.00 | 1801.9 | -1801.9 | 0 % | 0 % | 0.00 | 0.14 | - | 12.6k |
| Shaman-Elemental | Lightning Bolt Overload | 0.00 | 1819.6 | -1819.6 | 0 % | 0 % | 0.00 | 0.07 | - | 25.5k |
| Shaman-Elemental | Melee | 0.00 | 1964.6 | -1964.6 | 0 % | 0 % | 0.00 | 6.43 | - | 305.6 |
| Rogue-Subtlety | Shuriken Toss | 0.00 | 2428.9 | -2428.9 | 0 % | 0 % | 0.00 | 1.36 | - | 1789.7 |
| Warrior-Arms | Charge | 1108.0 | 4025.6 | -2917.6 | 0 % | 0 % | 2.00 | 2.29 | 554.0 | 1761.2 |
| Warrior-Arms | Rune of Lingering | 31.7k | 37.8k | -6128.9 | 0 % | 0 % | 88.0 | 108.1 | 359.7 | 349.4 |
| Shaman-Elemental | Lightning Bolt | 0.00 | 7634.7 | -7634.7 | 0 % | 0 % | 0.00 | 0.14 | - | 53.4k |
| Shaman-Elemental | Rune of Lingering | 30.2k | 38.7k | -8531.4 | 0 % | 0 % | 84.0 | 111.4 | 359.7 | 347.8 |
| DeathKnight-Blood | Claw | 29.0k | 37.8k | -8825.1 | 0 % | 0 % | 27.0 | 29.2 | 1073.4 | 1294.2 |
| Warrior-Arms | Shockwave | 0.00 | 9058.4 | -9058.4 | 0 % | 0 % | 0.00 | 4.36 | - | 2079.0 |
| Rogue-Subtlety | Rune of Lingering | 22.3k | 33.0k | -10.8k | 0 % | 0 % | 62.0 | 94.9 | 359.5 | 348.1 |
| DeathKnight-Blood | Death's Caress | 4724.0 | 23.7k | -18.9k | 0 % | 0 % | 1.00 | 7.29 | 4724.0 | 3248.9 |
| Shaman-Elemental | Lava Burst Overload | 2.40M | 2.42M | -20.0k | 5 % | 4 % | 54.0 | 74.9 | 44.4k | 32.3k |
| Shaman-Elemental | Call Lightning | 58.7k | 80.4k | -21.7k | 0 % | 0 % | 2.00 | 2.00 | 29.3k | 40.2k |
| Warrior-Arms | Rune of Unleashed Fire | 69.1k | 96.3k | -27.2k | 0 % | 0 % | 12.0 | 17.8 | 5756.0 | 5412.7 |
| Paladin-Holy | Melee | 48.5k | 87.3k | -38.8k | 1 % | 1 % | 23.0 | 39.8 | 2108.8 | 2194.5 |
| DeathKnight-Blood | Devour Morsel | 77.3k | 118.3k | -41.0k | 0 % | 0 % | 8.00 | 10.4 | 9659.1 | 11.3k |
| Shaman-Elemental | Wind Gust | 127.7k | 173.4k | -45.7k | 0 % | 0 % | 5.00 | 5.93 | 25.5k | 29.2k |
| Shaman-Elemental | Stormfury | 2.45M | 2.50M | -49.1k | 5 % | 5 % | 45.0 | 47.2 | 54.5k | 52.9k |
| Paladin-Holy | Divine Guidance | 391.6k | 458.8k | -67.3k | 6 % | 7 % | 50.0 | 52.6 | 7831.3 | 8715.8 |
| DeathKnight-Blood | Melee | 1.16M | 1.23M | -68.8k | 4 % | 4 % | 169.0 | 170.8 | 6886.0 | 7216.8 |
| Rogue-Subtlety | Void Eruption | 299.7k | 374.4k | -74.7k | 0 % | 1 % | 32.0 | 46.0 | 9366.4 | 8139.2 |
| Warrior-Arms | Deep Wounds | 1.33M | 1.41M | -85.1k | 3 % | 3 % | 152.0 | 195.3 | 8726.7 | 7228.1 |
| Warrior-Arms | Colossus Smash | 323.8k | 413.2k | -89.5k | 1 % | 1 % | 13.0 | 15.4 | 24.9k | 26.8k |
| DeathKnight-Blood | Bloody Demise | 879.8k | 972.8k | -93.0k | 3 % | 3 % | 19.0 | 14.3 | 46.3k | 68.1k |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 106.7k | -106.7k | 0 % | 0 % | 0.00 | 19.1 | - | 5573.0 |
| Rogue-Subtlety | Breath of Corruption | 54.5k | 163.6k | -109.1k | 0 % | 0 % | 2.00 | 6.14 | 27.3k | 26.6k |
| Warrior-Arms | Mortal Strike | 2.66M | 2.79M | -129.5k | 6 % | 6 % | 23.0 | 28.7 | 115.6k | 97.1k |
| Shaman-Elemental | Flame Shock | 1.92M | 2.07M | -145.5k | 4 % | 4 % | 288.0 | 364.1 | 6676.1 | 5679.7 |
| Rogue-Subtlety | Eviscerate (Shadowed Finishers) | 44.0k | 197.1k | -153.1k | 0 % | 0 % | 3.00 | 6.57 | 14.7k | 30.0k |
| Rogue-Subtlety | Backstab | 61.7k | 223.8k | -162.1k | 0 % | 0 % | 2.00 | 10.1 | 30.9k | 22.2k |
| DeathKnight-Blood | Death and Decay | 696.5k | 859.9k | -163.4k | 2 % | 3 % | 417.0 | 441.9 | 1670.2 | 1945.7 |
| DeathKnight-Blood | Infliction of Sorrow | 679.4k | 857.3k | -177.9k | 2 % | 3 % | 54.0 | 56.5 | 12.6k | 15.2k |
| DeathKnight-Blood | The Blood is Life | 1.17M | 1.35M | -180.8k | 4 % | 4 % | 7.00 | 7.71 | 166.6k | 174.6k |
| Shaman-Elemental | Elemental Blast Overload | 92.7k | 274.0k | -181.3k | 0 % | 1 % | 1.00 | 4.43 | 92.7k | 61.9k |
| Shaman-Elemental | Void Eruption | 210.8k | 393.0k | -182.2k | 0 % | 1 % | 26.0 | 50.1 | 8106.3 | 7837.8 |
| Paladin-Holy | Sacred Weapon | 1.54M | 1.75M | -207.4k | 25 % | 25 % | 118.0 | 135.0 | 13.1k | 13.0k |
| Paladin-Holy | Shining Righteousness | 329.2k | 545.1k | -215.9k | 5 % | 8 % | 11.0 | 16.3 | 29.9k | 33.5k |
| Rogue-Subtlety | Shadowstrike | 0.00 | 240.0k | -240.0k | 0 % | 0 % | 0.00 | 3.64 | - | 65.9k |
| Warrior-Arms | Concussive Slam | 1.20M | 1.47M | -267.2k | 3 % | 3 % | 63.0 | 76.4 | 19.0k | 19.2k |
| DeathKnight-Blood | Corrupted Blood | 605.3k | 872.6k | -267.2k | 2 % | 3 % | 19.0 | 21.7 | 31.9k | 40.2k |
| Warrior-Arms | Slayer's Strike | 1.88M | 2.17M | -290.4k | 4 % | 5 % | 21.0 | 24.7 | 89.6k | 87.9k |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 292.8k | -292.8k | 0 % | 1 % | 0.00 | 43.1 | - | 6798.3 |
| Rogue-Subtlety | Unseen Blade | 738.7k | 1.05M | -309.3k | 1 % | 2 % | 15.0 | 25.3 | 49.2k | 41.4k |
| Warrior-Arms | Melee | 1.02M | 1.34M | -312.8k | 2 % | 3 % | 34.0 | 48.4 | 30.1k | 27.6k |
| DeathKnight-Blood | Void Eruption | 0.00 | 316.5k | -316.5k | 0 % | 1 % | 0.00 | 58.1 | - | 5450.7 |
| Rogue-Subtlety | Eviscerate | 138.1k | 465.7k | -327.6k | 0 % | 1 % | 3.00 | 6.79 | 46.0k | 68.6k |
| Warrior-Arms | Slam | 859.0k | 1.21M | -348.5k | 2 % | 3 % | 10.0 | 15.9 | 85.9k | 76.1k |
| Warrior-Arms | Bladestorm | 7.28M | 7.63M | -350.3k | 17 % | 16 % | 184.0 | 238.9 | 39.6k | 31.9k |
| Warrior-Arms | Rend | 852.7k | 1.21M | -353.2k | 2 % | 3 % | 151.0 | 212.6 | 5646.7 | 5672.9 |
| Shaman-Elemental | Chain Lightning Overload | 2.93M | 3.29M | -358.4k | 6 % | 6 % | 192.0 | 223.8 | 15.3k | 14.7k |
| Warrior-Arms | Acidbrood Scourge | 0.00 | 386.6k | -386.6k | 0 % | 1 % | 0.00 | 37.3 | - | 10.4k |
| Rogue-Subtlety | Acidbrood Scourge | 0.00 | 391.2k | -391.2k | 0 % | 1 % | 0.00 | 36.1 | - | 10.8k |
| Shaman-Elemental | Acidbrood Scourge | 0.00 | 391.5k | -391.5k | 0 % | 1 % | 0.00 | 37.6 | - | 10.4k |
| Shaman-Elemental | Earthquake Overload | 4.59M | 5.02M | -433.7k | 9 % | 9 % | 1021.0 | 1228.2 | 4493.1 | 4088.2 |
| Warrior-Arms | Overpower | 1.91M | 2.41M | -500.6k | 4 % | 5 % | 15.0 | 21.3 | 127.3k | 113.2k |
| Paladin-Holy | Shield of the Righteous | 1.21M | 1.74M | -529.8k | 20 % | 25 % | 45.0 | 60.1 | 26.9k | 29.0k |
| Paladin-Holy | Forge's Reckoning | 0.00 | 585.6k | -585.6k | 0 % | 8 % | 0.00 | 12.3 | - | 47.7k |
| Warrior-Arms | Cleave | 3.79M | 4.40M | -611.2k | 9 % | 9 % | 74.0 | 90.1 | 51.2k | 48.9k |
| DeathKnight-Blood | Blood Plague | 2.21M | 3.00M | -783.7k | 8 % | 9 % | 622.0 | 637.1 | 3558.8 | 4704.4 |
| Shaman-Elemental | Lava Burst | 5.63M | 6.56M | -924.9k | 11 % | 12 % | 75.0 | 97.1 | 75.1k | 67.5k |
| Shaman-Elemental | Voltaic Blaze | 2.96M | 3.98M | -1.02M | 6 % | 7 % | 36.0 | 50.1 | 82.2k | 79.4k |
| Warrior-Arms | Reap the Storm | 7.14M | 8.24M | -1.09M | 17 % | 18 % | 91.0 | 97.6 | 78.5k | 84.4k |
| Shaman-Elemental | Elemental Blast | 410.1k | 1.86M | -1.45M | 1 % | 3 % | 10.0 | 12.4 | 41.0k | 150.7k |
| DeathKnight-Blood | Blood Boil | 4.41M | 6.21M | -1.79M | 16 % | 20 % | 264.0 | 298.2 | 16.7k | 20.8k |
| DeathKnight-Blood | Heart Strike | 1.89M | 4.05M | -2.16M | 7 % | 13 % | 72.0 | 131.9 | 26.2k | 30.7k |

### Sentinel of Winter: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Shaman-Elemental | Elemental Blast | 8.77M | 3.18M | 5.58M | 20 % | 7 % | 33.0 | 23.1 | 265.6k | 138.0k |
| Rogue-Subtlety | Secret Technique (Ancient Arts) | 7.66M | 3.87M | 3.79M | 12 % | 8 % | 27.0 | 15.7 | 283.7k | 246.6k |
| Rogue-Subtlety | Nimble Flurry | 9.62M | 6.56M | 3.07M | 15 % | 14 % | 1024.0 | 646.8 | 9398.7 | 10.1k |
| Rogue-Subtlety | Secret Technique | 7.90M | 5.09M | 2.81M | 13 % | 11 % | 77.0 | 52.6 | 102.6k | 96.7k |
| Shaman-Elemental | Lava Burst | 10.01M | 7.21M | 2.81M | 23 % | 16 % | 181.0 | 137.7 | 55.3k | 52.3k |
| DeathKnight-Blood | Death Strike | 8.11M | 6.29M | 1.83M | 33 % | 24 % | 134.0 | 98.2 | 60.6k | 64.0k |
| Warrior-Arms | Dreadnaught | 3.31M | 1.81M | 1.50M | 8 % | 5 % | 81.0 | 49.9 | 40.9k | 36.4k |
| Shaman-Elemental | Stormfury | 3.53M | 2.08M | 1.45M | 8 % | 5 % | 57.0 | 39.4 | 61.9k | 52.8k |
| Paladin-Holy | Shield of the Righteous | 3.36M | 1.99M | 1.38M | 28 % | 20 % | 99.0 | 67.4 | 34.0k | 29.5k |
| Warrior-Arms | Mortal Strike | 4.05M | 2.68M | 1.37M | 10 % | 7 % | 35.0 | 27.9 | 115.8k | 96.4k |
| Rogue-Subtlety | Black Powder | 6.05M | 4.72M | 1.33M | 10 % | 10 % | 110.0 | 74.9 | 55.0k | 63.1k |
| Warrior-Arms | Bladestorm | 6.13M | 4.89M | 1.23M | 15 % | 13 % | 143.0 | 121.6 | 42.8k | 40.3k |
| DeathKnight-Blood | Perfected Guillotine | 1.16M | 0.00 | 1.16M | 5 % | 0 % | 18.0 | 0.00 | 64.3k | - |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 2.68M | 1.64M | 1.05M | 4 % | 4 % | 42.0 | 33.2 | 63.9k | 49.3k |
| Warrior-Arms | Heroic Strike | 3.50M | 2.58M | 918.9k | 8 % | 7 % | 19.0 | 16.3 | 184.0k | 158.3k |
| Rogue-Subtlety | Black Powder (Shadowed Finishers) | 2.76M | 1.97M | 792.5k | 4 % | 4 % | 109.0 | 73.9 | 25.3k | 26.6k |
| Shaman-Elemental | Lava Burst Overload | 2.72M | 1.93M | 790.9k | 6 % | 4 % | 74.0 | 61.7 | 36.8k | 31.3k |
| Rogue-Subtlety | Shadow Blades | 3.78M | 3.03M | 751.0k | 6 % | 7 % | 367.0 | 242.7 | 10.3k | 12.5k |
| Warrior-Arms | Reap the Storm | 6.58M | 5.84M | 741.7k | 16 % | 16 % | 73.0 | 67.9 | 90.2k | 86.0k |
| Paladin-Holy | Forge's Reckoning | 2.14M | 1.45M | 692.8k | 18 % | 15 % | 41.0 | 25.9 | 52.3k | 56.1k |
| Rogue-Subtlety | Eviscerate (Ancient Arts) | 1.62M | 955.3k | 660.4k | 3 % | 2 % | 11.0 | 9.64 | 146.9k | 99.1k |
| Warrior-Arms | Execute | 3.66M | 3.18M | 476.0k | 9 % | 8 % | 27.0 | 25.8 | 135.5k | 123.4k |
| Shaman-Elemental | Elemental Blast Overload | 1.31M | 846.6k | 466.1k | 3 % | 2 % | 23.0 | 12.0 | 57.1k | 70.6k |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 2.87M | 2.42M | 456.8k | 5 % | 5 % | 64.0 | 279.2 | 44.9k | 8653.0 |
| Warrior-Arms | Perfected Guillotine | 1.44M | 995.2k | 445.9k | 3 % | 3 % | 13.0 | 10.2 | 110.9k | 97.4k |
| Rogue-Subtlety | Lashe Macabre | 1.73M | 1.33M | 395.2k | 3 % | 3 % | 33.0 | 25.4 | 52.3k | 52.3k |
| DeathKnight-Blood | Bloody Demise | 962.9k | 588.8k | 374.1k | 4 % | 2 % | 16.0 | 9.07 | 60.2k | 64.9k |
| Shaman-Elemental | Flame Shock | 1.99M | 1.62M | 367.2k | 5 % | 4 % | 334.0 | 298.8 | 5957.2 | 5430.1 |
| Rogue-Subtlety | Shadowstrike | 882.0k | 576.6k | 305.3k | 1 % | 1 % | 9.00 | 8.21 | 98.0k | 70.2k |
| Rogue-Subtlety | Black Powder (Ancient Arts) | 2.58M | 2.31M | 274.4k | 4 % | 5 % | 50.0 | 36.5 | 51.6k | 63.2k |
| Warrior-Arms | Deep Wounds | 1.58M | 1.31M | 268.6k | 4 % | 3 % | 198.0 | 184.3 | 7977.7 | 7114.1 |
| Rogue-Subtlety | Goremaw's Bite | 1.10M | 832.3k | 264.1k | 2 % | 2 % | 47.0 | 41.9 | 23.3k | 19.9k |
| Shaman-Elemental | Meteor | 581.2k | 347.2k | 234.1k | 1 % | 1 % | 5.00 | 3.07 | 116.2k | 113.0k |
| Rogue-Subtlety | Melee | 1.13M | 923.1k | 205.2k | 2 % | 2 % | 310.0 | 217.7 | 3639.8 | 4240.0 |
| Paladin-Holy | Divine Guidance | 878.3k | 676.3k | 202.0k | 7 % | 7 % | 65.0 | 62.8 | 13.5k | 10.8k |
| Warrior-Arms | Colossus Smash | 491.2k | 298.3k | 192.9k | 1 % | 1 % | 16.0 | 11.3 | 30.7k | 26.4k |
| Paladin-Holy | Lesser Weapon | 586.5k | 393.7k | 192.8k | 5 % | 4 % | 36.0 | 23.6 | 16.3k | 16.7k |
| Rogue-Subtlety | Void Eruption | 424.8k | 263.1k | 161.7k | 1 % | 1 % | 52.0 | 32.6 | 8169.8 | 8060.3 |
| Paladin-Holy | Hammer of Wrath | 456.2k | 309.3k | 147.0k | 4 % | 3 % | 4.00 | 3.50 | 114.1k | 88.4k |
| DeathKnight-Blood | Venomfang Burst | 259.3k | 114.4k | 144.9k | 1 % | 0 % | 102.0 | 42.3 | 2542.3 | 2705.2 |
| DeathKnight-Blood | Venomfang | 212.8k | 76.4k | 136.4k | 1 % | 0 % | 123.0 | 64.0 | 1730.1 | 1194.0 |
| DeathKnight-Blood | Melee | 1.34M | 1.21M | 130.8k | 5 % | 5 % | 144.0 | 128.6 | 9307.9 | 9407.2 |
| Paladin-Holy | Acidbrood Scourge | 129.2k | 0.00 | 129.2k | 1 % | 0 % | 19.0 | 0.00 | 6801.3 | - |
| Shaman-Elemental | Fire Blast | 558.6k | 446.5k | 112.1k | 1 % | 1 % | 8.00 | 7.21 | 69.8k | 61.9k |
| Paladin-Holy | Holy Shock | 461.0k | 362.9k | 98.2k | 4 % | 4 % | 15.0 | 12.4 | 30.7k | 29.2k |
| DeathKnight-Blood | Marrowrend | 189.5k | 96.1k | 93.4k | 1 % | 0 % | 15.0 | 7.07 | 12.6k | 13.6k |
| Rogue-Subtlety | Instant Poison | 204.8k | 137.1k | 67.6k | 0 % | 0 % | 242.0 | 179.4 | 846.1 | 764.3 |
| Warrior-Arms | Rend | 940.9k | 878.0k | 63.0k | 2 % | 2 % | 163.0 | 159.3 | 5772.7 | 5512.0 |
| Warrior-Arms | Venomfang | 226.3k | 176.1k | 50.1k | 1 % | 0 % | 93.0 | 91.9 | 2432.9 | 1916.0 |
| Shaman-Elemental | Call Lightning | 148.7k | 104.7k | 44.0k | 0 % | 0 % | 3.00 | 2.71 | 49.6k | 38.6k |
| Rogue-Subtlety | Eviscerate | 1.14M | 1.10M | 38.1k | 2 % | 2 % | 14.0 | 16.1 | 81.3k | 68.2k |
| Shaman-Elemental | Wind Gust | 194.1k | 157.5k | 36.6k | 0 % | 0 % | 6.00 | 5.43 | 32.3k | 29.0k |
| DeathKnight-Blood | Rune of Lingering | 69.3k | 34.8k | 34.5k | 0 % | 0 % | 93.0 | 95.9 | 745.2 | 363.2 |
| Shaman-Elemental | Rune of Unleashed Fire | 80.6k | 48.6k | 32.0k | 0 % | 0 % | 14.0 | 17.5 | 5755.8 | 2777.2 |
| Shaman-Elemental | Immolate | 94.4k | 64.2k | 30.2k | 0 % | 0 % | 11.0 | 7.79 | 8583.5 | 8243.6 |
| DeathKnight-Blood | Rune of Void-Touched Orbs | 29.8k | 0.00 | 29.8k | 0 % | 0 % | 10.0 | 0.00 | 2975.2 | - |
| Warrior-Arms | Void Eruption | 338.3k | 310.1k | 28.2k | 1 % | 1 % | 43.0 | 38.9 | 7868.0 | 7966.7 |
| Paladin-Holy | Consecration | 732.5k | 704.4k | 28.0k | 6 % | 7 % | 830.0 | 809.9 | 882.5 | 869.8 |
| Warrior-Arms | Overpower | 2.84M | 2.81M | 22.3k | 7 % | 7 % | 26.0 | 24.9 | 109.1k | 112.9k |
| Rogue-Subtlety | Breath of Corruption | 173.2k | 159.3k | 13.9k | 0 % | 0 % | 6.00 | 6.14 | 28.9k | 25.9k |
| Paladin-Holy | Rune of Unleashed Fire | 85.8k | 74.7k | 11.1k | 1 % | 1 % | 15.0 | 13.4 | 5720.6 | 5566.2 |
| Rogue-Subtlety | Rune of Unleashed Fire | 57.5k | 50.0k | 7493.1 | 0 % | 0 % | 10.0 | 18.0 | 5753.4 | 2780.1 |
| Warrior-Arms | Rune of Lingering | 39.0k | 32.4k | 6589.6 | 0 % | 0 % | 108.0 | 93.1 | 360.9 | 348.0 |
| Paladin-Holy | Rune of Lingering | 28.6k | 23.5k | 5152.1 | 0 % | 0 % | 80.0 | 67.5 | 357.7 | 347.6 |
| DeathKnight-Blood | Gnaw | 19.0 | 0.00 | 19.0 | 0 % | 0 % | 1.00 | 0.00 | 19.0 | - |
| DeathKnight-Blood | Gorefiend's Grasp | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| DeathKnight-Blood | Tightening Grasp | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| Warrior-Arms | Storm Bolt | 0.00 | 212.4 | -212.4 | 0 % | 0 % | 0.00 | 0.14 | - | 1487.0 |
| Warrior-Arms | Impending Victory | 0.00 | 782.6 | -782.6 | 0 % | 0 % | 0.00 | 0.21 | - | 3652.0 |
| Warrior-Arms | Rune of Unleashed Fire | 92.4k | 93.3k | -912.9 | 0 % | 0 % | 16.0 | 16.9 | 5776.6 | 5537.1 |
| Shaman-Elemental | Flametongue Attack | 0.00 | 1335.0 | -1335.0 | 0 % | 0 % | 0.00 | 7.64 | - | 174.7 |
| Shaman-Elemental | Melee | 0.00 | 2510.4 | -2510.4 | 0 % | 0 % | 0.00 | 7.64 | - | 328.5 |
| Rogue-Subtlety | Unseen Blade | 1.09M | 1.10M | -2695.6 | 2 % | 2 % | 26.0 | 25.6 | 42.1k | 42.9k |
| Rogue-Subtlety | Shuriken Toss | 0.00 | 2731.2 | -2731.2 | 0 % | 0 % | 0.00 | 1.64 | - | 1662.5 |
| DeathKnight-Blood | Claw | 1807.0 | 5109.6 | -3302.6 | 0 % | 0 % | 2.00 | 3.71 | 903.5 | 1375.7 |
| Warrior-Arms | Heroic Leap | 0.00 | 3497.1 | -3497.1 | 0 % | 0 % | 0.00 | 1.71 | - | 2040.0 |
| Rogue-Subtlety | Eviscerate (Shadowed Finishers) | 450.6k | 454.3k | -3782.8 | 1 % | 1 % | 14.0 | 15.8 | 32.2k | 28.8k |
| Shaman-Elemental | Rune of Lingering | 30.6k | 35.2k | -4657.7 | 0 % | 0 % | 85.0 | 101.5 | 359.9 | 347.3 |
| Warrior-Arms | Charge | 0.00 | 5777.8 | -5777.8 | 0 % | 0 % | 0.00 | 3.36 | - | 1721.0 |
| DeathKnight-Blood | Death's Caress | 8191.0 | 14.0k | -5835.9 | 0 % | 0 % | 2.00 | 3.43 | 4095.5 | 4091.2 |
| Shaman-Elemental | Void Eruption | 244.0k | 253.9k | -9929.0 | 1 % | 1 % | 28.0 | 31.7 | 8714.1 | 8006.6 |
| Rogue-Subtlety | Rune of Lingering | 24.1k | 35.5k | -11.5k | 0 % | 0 % | 67.0 | 102.2 | 359.1 | 347.7 |
| Paladin-Holy | Melee | 95.3k | 108.9k | -13.6k | 1 % | 1 % | 41.0 | 48.6 | 2323.8 | 2241.9 |
| Rogue-Subtlety | Goremaw's Bite (Shadow Clone) | 0.00 | 21.7k | -21.7k | 0 % | 0 % | 0.00 | 0.64 | - | 33.8k |
| Rogue-Subtlety | Shuriken Storm | 3.04M | 3.07M | -22.2k | 5 % | 7 % | 117.0 | 115.3 | 26.0k | 26.6k |
| DeathKnight-Blood | The Blood is Life | 1.06M | 1.09M | -22.8k | 4 % | 4 % | 7.00 | 6.21 | 152.0k | 174.9k |
| Warrior-Arms | Venomfang Burst | 286.0k | 312.3k | -26.3k | 1 % | 1 % | 68.0 | 75.6 | 4206.4 | 4129.3 |
| Paladin-Holy | Judgment | 610.6k | 639.7k | -29.1k | 5 % | 6 % | 14.0 | 15.3 | 43.6k | 41.9k |
| DeathKnight-Blood | Frostbite (creature's spell) | 0.00 | 30.1k | -30.1k | 0 % | 0 % | 0.00 | 0.07 | - | 421.4k |
| DeathKnight-Blood | Devour Morsel | 95.7k | 133.6k | -37.9k | 0 % | 1 % | 13.0 | 11.8 | 7362.2 | 11.3k |
| Rogue-Subtlety | Devour Morsel | 166.6k | 217.6k | -51.0k | 0 % | 0 % | 10.0 | 10.9 | 16.7k | 20.0k |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 91.1k | -91.1k | 0 % | 0 % | 0.00 | 16.4 | - | 5571.2 |
| Warrior-Arms | Concussive Slam | 889.0k | 982.1k | -93.1k | 2 % | 3 % | 46.0 | 54.3 | 19.3k | 18.1k |
| Shaman-Elemental | Lightning Bolt Overload | 142.8k | 259.6k | -116.8k | 0 % | 1 % | 7.00 | 12.4 | 20.4k | 21.0k |
| Rogue-Subtlety | Lingering Shadow | 2.78M | 2.92M | -136.9k | 4 % | 6 % | 370.0 | 295.8 | 7526.6 | 9877.7 |
| DeathKnight-Blood | Corrupted Blood | 590.8k | 740.2k | -149.4k | 2 % | 3 % | 16.0 | 18.8 | 36.9k | 39.4k |
| Shaman-Elemental | Lightning Bolt | 414.1k | 611.0k | -196.9k | 1 % | 1 % | 7.00 | 10.0 | 59.2k | 61.1k |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 226.2k | -226.2k | 0 % | 1 % | 0.00 | 31.7 | - | 7133.8 |
| Warrior-Arms | Melee | 1.12M | 1.35M | -229.7k | 3 % | 4 % | 41.0 | 50.9 | 27.4k | 26.5k |
| Paladin-Holy | Shining Righteousness | 893.1k | 1.13M | -237.8k | 7 % | 11 % | 25.0 | 31.3 | 35.7k | 36.1k |
| Shaman-Elemental | Acidbrood Scourge | 0.00 | 253.0k | -253.0k | 0 % | 1 % | 0.00 | 23.7 | - | 10.7k |
| DeathKnight-Blood | Death and Decay | 391.9k | 654.8k | -263.0k | 2 % | 3 % | 217.0 | 322.7 | 1805.9 | 2029.2 |
| Shaman-Elemental | Voltaic Blaze | 2.57M | 2.83M | -263.9k | 6 % | 6 % | 35.0 | 37.5 | 73.3k | 75.5k |
| Rogue-Subtlety | Acidbrood Scourge | 0.00 | 265.2k | -265.2k | 0 % | 1 % | 0.00 | 24.6 | - | 10.8k |
| Warrior-Arms | Acidbrood Scourge | 0.00 | 273.7k | -273.7k | 0 % | 1 % | 0.00 | 26.0 | - | 10.5k |
| Rogue-Subtlety | Backstab | 259.4k | 534.1k | -274.7k | 0 % | 1 % | 11.0 | 22.6 | 23.6k | 23.6k |
| DeathKnight-Blood | Void Eruption | 0.00 | 283.9k | -283.9k | 0 % | 1 % | 0.00 | 50.1 | - | 5669.7 |
| DeathKnight-Blood | Heart Strike | 2.47M | 2.80M | -336.0k | 10 % | 11 % | 90.0 | 86.2 | 27.4k | 32.5k |
| Shaman-Elemental | Chain Lightning Overload | 2.70M | 3.12M | -420.5k | 6 % | 7 % | 201.0 | 219.8 | 13.5k | 14.2k |
| DeathKnight-Blood | Infliction of Sorrow | 401.7k | 835.1k | -433.4k | 2 % | 3 % | 34.0 | 47.5 | 11.8k | 17.6k |
| Paladin-Holy | Sacred Weapon | 1.52M | 2.00M | -480.1k | 13 % | 20 % | 89.0 | 138.1 | 17.1k | 14.5k |
| Warrior-Arms | Slam | 658.5k | 1.23M | -568.2k | 2 % | 3 % | 9.00 | 17.8 | 73.2k | 69.0k |
| Warrior-Arms | Cleave | 2.59M | 3.35M | -758.0k | 6 % | 9 % | 56.0 | 65.4 | 46.3k | 51.2k |
| DeathKnight-Blood | Blood Plague | 1.69M | 2.46M | -772.8k | 7 % | 9 % | 450.0 | 529.9 | 3757.1 | 4649.3 |
| Warrior-Arms | Slayer's Strike | 1.29M | 2.12M | -829.7k | 3 % | 6 % | 19.0 | 24.6 | 67.7k | 85.9k |
| DeathKnight-Blood | Vampiric Strike | 2.57M | 3.63M | -1.06M | 10 % | 14 % | 146.0 | 152.6 | 17.6k | 23.8k |
| DeathKnight-Blood | Blood Boil | 3.26M | 4.63M | -1.38M | 13 % | 18 % | 196.0 | 230.1 | 16.6k | 20.1k |
| Shaman-Elemental | Earthquake Overload | 0.00 | 1.47M | -1.47M | 0 % | 3 % | 0.00 | 406.9 | - | 3610.5 |
| Shaman-Elemental | Chain Lightning | 7.25M | 9.53M | -2.28M | 17 % | 21 % | 201.0 | 293.4 | 36.1k | 32.5k |
| Shaman-Elemental | Earthquake | 0.00 | 8.12M | -8.12M | 0 % | 18 % | 0.00 | 361.4 | - | 22.5k |

### walk to the stairs: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Warrior-Arms | Bladestorm | 43.0k | 0.00 | 43.0k | 100 % | 0 % | 1.00 | 0.00 | 43.0k | - |
| Warrior-Arms | Heroic Leap | 0.00 | 9.14 | -9.14 | 0 % | 0 % | 0.00 | 0.57 | - | 16.0 |
| Paladin-Holy | Consecration | 0.00 | 82.9 | -82.9 | - | 3 % | 0.00 | 0.14 | - | 580.5 |
| Paladin-Holy | Judgment | 0.00 | 196.1 | -196.1 | - | 7 % | 0.00 | 0.07 | - | 2745.0 |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 370.1 | -370.1 | - | 34 % | 0.00 | 0.07 | - | 5182.0 |
| Warrior-Arms | Rend | 0.00 | 399.9 | -399.9 | 0 % | 3 % | 0.00 | 0.07 | - | 5598.0 |
| Warrior-Arms | Deep Wounds | 0.00 | 412.5 | -412.5 | 0 % | 3 % | 0.00 | 0.07 | - | 5775.0 |
| Shaman-Elemental | Void Eruption | 0.00 | 483.6 | -483.6 | - | 1 % | 0.00 | 0.07 | - | 6770.0 |
| DeathKnight-Blood | Blood Boil | 0.00 | 717.6 | -717.6 | - | 66 % | 0.00 | 0.07 | - | 10.0k |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 0.00 | 1265.6 | -1265.6 | - | 10 % | 0.00 | 0.07 | - | 17.7k |
| Rogue-Subtlety | Shadow Blades | 0.00 | 1432.0 | -1432.0 | - | 12 % | 0.00 | 0.07 | - | 20.0k |
| Warrior-Arms | Melee | 0.00 | 1962.9 | -1962.9 | 0 % | 13 % | 0.00 | 0.07 | - | 27.5k |
| Paladin-Holy | Divine Guidance | 0.00 | 2704.0 | -2704.0 | - | 91 % | 0.00 | 0.07 | - | 37.9k |
| Warrior-Arms | Reap the Storm | 0.00 | 2875.6 | -2875.6 | 0 % | 18 % | 0.00 | 0.07 | - | 40.3k |
| Rogue-Subtlety | Lashe Macabre | 0.00 | 3602.3 | -3602.3 | - | 29 % | 0.00 | 0.07 | - | 50.4k |
| Warrior-Arms | Mortal Strike | 0.00 | 4153.6 | -4153.6 | 0 % | 27 % | 0.00 | 0.07 | - | 58.1k |
| Warrior-Arms | Slayer's Strike | 0.00 | 5748.9 | -5748.9 | 0 % | 37 % | 0.00 | 0.07 | - | 80.5k |
| Rogue-Subtlety | Eviscerate | 0.00 | 6029.5 | -6029.5 | - | 49 % | 0.00 | 0.14 | - | 42.2k |
| Shaman-Elemental | Elemental Blast | 0.00 | 48.7k | -48.7k | - | 99 % | 0.00 | 0.14 | - | 341.0k |

### stairs and causeway: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Rogue-Subtlety | Nimble Flurry | 11.78M | 4.09M | 7.69M | 16 % | 14 % | 978.0 | 492.8 | 12.0k | 8308.6 |
| Rogue-Subtlety | Black Powder | 11.18M | 3.55M | 7.63M | 15 % | 12 % | 156.0 | 74.8 | 71.7k | 47.5k |
| Rogue-Subtlety | Secret Technique | 8.13M | 3.02M | 5.11M | 11 % | 11 % | 69.0 | 35.3 | 117.8k | 85.4k |
| Rogue-Subtlety | Secret Technique (Ancient Arts) | 6.93M | 2.54M | 4.39M | 9 % | 9 % | 23.0 | 11.5 | 301.4k | 220.9k |
| Rogue-Subtlety | Lingering Shadow | 5.42M | 1.75M | 3.68M | 7 % | 6 % | 445.0 | 213.0 | 12.2k | 8193.6 |
| Rogue-Subtlety | Black Powder (Shadowed Finishers) | 4.81M | 1.50M | 3.31M | 7 % | 5 % | 156.0 | 74.5 | 30.8k | 20.2k |
| Rogue-Subtlety | Black Powder (Ancient Arts) | 4.64M | 1.52M | 3.11M | 6 % | 5 % | 66.0 | 32.1 | 70.3k | 47.3k |
| Shaman-Elemental | Earthquake | 10.95M | 8.00M | 2.96M | 27 % | 24 % | 507.0 | 360.5 | 21.6k | 22.2k |
| Rogue-Subtlety | Shadow Blades | 4.78M | 2.13M | 2.65M | 6 % | 7 % | 364.0 | 206.0 | 13.1k | 10.4k |
| Rogue-Subtlety | Shuriken Storm | 4.18M | 1.97M | 2.21M | 6 % | 7 % | 123.0 | 85.2 | 34.0k | 23.2k |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 3.84M | 1.65M | 2.19M | 5 % | 6 % | 58.0 | 224.6 | 66.3k | 7357.7 |
| DeathKnight-Blood | Death Strike | 6.01M | 3.82M | 2.19M | 27 % | 27 % | 105.0 | 55.9 | 57.3k | 68.5k |
| Warrior-Arms | Bladestorm | 6.09M | 3.96M | 2.14M | 17 % | 14 % | 152.0 | 89.4 | 40.1k | 44.3k |
| Warrior-Arms | Reap the Storm | 6.12M | 4.14M | 1.98M | 17 % | 15 % | 75.0 | 44.4 | 81.6k | 93.2k |
| DeathKnight-Blood | Vampiric Strike | 2.53M | 1.03M | 1.50M | 11 % | 7 % | 165.0 | 32.1 | 15.3k | 32.2k |
| Shaman-Elemental | Lava Burst | 6.14M | 4.77M | 1.37M | 15 % | 14 % | 102.0 | 88.5 | 60.2k | 53.9k |
| Warrior-Arms | Dreadnaught | 2.90M | 1.62M | 1.28M | 8 % | 6 % | 91.0 | 41.1 | 31.9k | 39.6k |
| DeathKnight-Blood | The Blood is Life | 1.29M | 45.4k | 1.24M | 6 % | 0 % | 8.00 | 0.29 | 161.3k | 159.0k |
| DeathKnight-Blood | Corrupted Blood | 875.0k | 33.3k | 841.7k | 4 % | 0 % | 27.0 | 0.86 | 32.4k | 38.8k |
| DeathKnight-Blood | Perfected Guillotine | 778.0k | 0.00 | 778.0k | 3 % | 0 % | 14.0 | 0.00 | 55.6k | - |
| DeathKnight-Blood | Blood Boil | 3.32M | 2.59M | 727.3k | 15 % | 18 % | 203.0 | 105.5 | 16.4k | 24.6k |
| DeathKnight-Blood | Blood Plague | 1.70M | 989.4k | 706.1k | 7 % | 7 % | 531.0 | 165.5 | 3193.0 | 5978.1 |
| Shaman-Elemental | Voltaic Blaze | 2.74M | 2.05M | 692.9k | 7 % | 6 % | 36.0 | 27.9 | 76.1k | 73.3k |
| Shaman-Elemental | Stormfury | 1.87M | 1.18M | 684.7k | 5 % | 4 % | 37.0 | 20.6 | 50.4k | 57.3k |
| Shaman-Elemental | Earthquake Overload | 3.26M | 2.59M | 667.3k | 8 % | 8 % | 748.0 | 622.2 | 4354.3 | 4162.1 |
| Rogue-Subtlety | Lashe Macabre | 1.37M | 736.9k | 633.7k | 2 % | 3 % | 21.0 | 14.4 | 65.3k | 51.3k |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 1.47M | 866.7k | 598.4k | 2 % | 3 % | 24.0 | 18.1 | 61.0k | 47.8k |
| Rogue-Subtlety | Goremaw's Bite | 1.05M | 498.1k | 556.1k | 1 % | 2 % | 43.0 | 29.8 | 24.5k | 16.7k |
| Shaman-Elemental | Flame Shock | 1.78M | 1.27M | 518.8k | 4 % | 4 % | 268.0 | 237.4 | 6658.7 | 5331.2 |
| Rogue-Subtlety | Eviscerate (Ancient Arts) | 944.9k | 438.5k | 506.4k | 1 % | 2 % | 3.00 | 3.29 | 315.0k | 133.5k |
| Shaman-Elemental | Lava Burst Overload | 2.26M | 1.76M | 504.7k | 6 % | 5 % | 53.0 | 55.9 | 42.6k | 31.4k |
| Shaman-Elemental | Meteor | 944.4k | 476.4k | 468.0k | 2 % | 1 % | 8.00 | 4.57 | 118.0k | 104.2k |
| Warrior-Arms | Overpower | 2.09M | 1.66M | 428.0k | 6 % | 6 % | 22.0 | 15.5 | 95.1k | 107.4k |
| Warrior-Arms | Cleave | 3.37M | 2.97M | 402.4k | 9 % | 11 % | 81.0 | 47.4 | 41.7k | 62.8k |
| Warrior-Arms | Rend | 947.9k | 593.4k | 354.5k | 3 % | 2 % | 177.0 | 95.4 | 5355.1 | 6218.1 |
| DeathKnight-Blood | Melee | 1.08M | 733.4k | 349.8k | 5 % | 5 % | 160.0 | 52.1 | 6770.4 | 14.1k |
| Rogue-Subtlety | Void Eruption | 505.6k | 178.5k | 327.1k | 1 % | 1 % | 66.0 | 22.9 | 7661.0 | 7809.9 |
| DeathKnight-Blood | Venomfang Burst | 357.2k | 84.7k | 272.5k | 2 % | 1 % | 151.0 | 28.8 | 2365.5 | 2942.2 |
| Rogue-Subtlety | Unseen Blade | 839.2k | 568.8k | 270.4k | 1 % | 2 % | 16.0 | 14.1 | 52.5k | 40.4k |
| Rogue-Subtlety | Melee | 779.2k | 513.7k | 265.5k | 1 % | 2 % | 197.0 | 125.2 | 3955.3 | 4102.6 |
| Warrior-Arms | Slayer's Strike | 1.66M | 1.40M | 259.4k | 5 % | 5 % | 21.0 | 15.0 | 79.2k | 93.6k |
| Warrior-Arms | Void Eruption | 471.3k | 213.8k | 257.5k | 1 % | 1 % | 61.0 | 25.3 | 7725.8 | 8455.2 |
| Warrior-Arms | Concussive Slam | 1.08M | 846.1k | 235.2k | 3 % | 3 % | 69.0 | 38.1 | 15.7k | 22.2k |
| Warrior-Arms | Execute | 2.72M | 2.51M | 214.3k | 8 % | 9 % | 26.0 | 18.8 | 104.7k | 133.4k |
| Warrior-Arms | Heroic Strike | 1.95M | 1.74M | 212.0k | 5 % | 6 % | 10.0 | 8.43 | 195.0k | 206.2k |
| Rogue-Subtlety | Backstab | 324.5k | 115.4k | 209.1k | 0 % | 0 % | 13.0 | 5.36 | 25.0k | 21.5k |
| Shaman-Elemental | Lightning Bolt | 218.8k | 11.3k | 207.5k | 1 % | 0 % | 1.00 | 0.29 | 218.8k | 39.5k |
| Shaman-Elemental | Void Eruption | 342.6k | 166.1k | 176.5k | 1 % | 0 % | 46.0 | 21.5 | 7447.3 | 7726.6 |
| Warrior-Arms | Venomfang Burst | 392.7k | 237.9k | 154.8k | 1 % | 1 % | 99.0 | 51.0 | 3966.6 | 4664.6 |
| Warrior-Arms | Colossus Smash | 377.0k | 225.9k | 151.1k | 1 % | 1 % | 15.0 | 7.36 | 25.1k | 30.7k |
| Shaman-Elemental | Fire Blast | 520.4k | 400.5k | 119.9k | 1 % | 1 % | 6.00 | 6.71 | 86.7k | 59.7k |
| DeathKnight-Blood | Death and Decay | 541.3k | 424.8k | 116.5k | 2 % | 3 % | 354.0 | 210.9 | 1529.0 | 2014.4 |
| Rogue-Subtlety | Instant Poison | 193.3k | 82.7k | 110.6k | 0 % | 0 % | 194.0 | 115.9 | 996.2 | 713.3 |
| Shaman-Elemental | Frost Shock | 103.2k | 0.00 | 103.2k | 0 % | 0 % | 6.00 | 0.00 | 17.2k | - |
| DeathKnight-Blood | Venomfang | 134.5k | 48.8k | 85.6k | 1 % | 0 % | 110.0 | 42.4 | 1222.5 | 1153.0 |
| DeathKnight-Blood | Blood Draw | 82.4k | 0.00 | 82.4k | 0 % | 0 % | 7.00 | 0.00 | 11.8k | - |
| Paladin-Holy | Acidbrood Scourge | 71.2k | 0.00 | 71.2k | 2 % | 0 % | 9.00 | 0.00 | 7909.2 | - |
| Rogue-Subtlety | Breath of Corruption | 156.8k | 95.8k | 61.0k | 0 % | 0 % | 5.00 | 3.71 | 31.4k | 25.8k |
| Shaman-Elemental | Immolate | 148.7k | 95.0k | 53.7k | 0 % | 0 % | 17.0 | 11.4 | 8747.5 | 8313.6 |
| DeathKnight-Blood | Rune of Lingering | 73.1k | 25.7k | 47.4k | 0 % | 0 % | 104.0 | 72.1 | 702.6 | 355.8 |
| Rogue-Subtlety | Rune of Unleashed Fire | 76.9k | 30.6k | 46.3k | 0 % | 0 % | 14.0 | 11.1 | 5490.7 | 2745.0 |
| Rogue-Subtlety | Goremaw's Bite (Shadow Clone) | 45.2k | 0.00 | 45.2k | 0 % | 0 % | 1.00 | 0.00 | 45.2k | - |
| DeathKnight-Blood | Bloody Demise | 487.7k | 446.8k | 41.0k | 2 % | 3 % | 9.00 | 5.86 | 54.2k | 76.3k |
| Warrior-Arms | Venomfang | 161.3k | 122.5k | 38.8k | 0 % | 0 % | 90.0 | 61.0 | 1792.4 | 2008.6 |
| DeathKnight-Blood | Rune of Void-Touched Orbs | 36.4k | 0.00 | 36.4k | 0 % | 0 % | 13.0 | 0.00 | 2802.3 | - |
| DeathKnight-Blood | Infliction of Sorrow | 417.8k | 382.7k | 35.0k | 2 % | 3 % | 36.0 | 20.9 | 11.6k | 18.3k |
| Shaman-Elemental | Rune of Unleashed Fire | 60.4k | 26.9k | 33.5k | 0 % | 0 % | 11.0 | 9.79 | 5490.6 | 2745.0 |
| DeathKnight-Blood | Marrowrend | 123.8k | 93.2k | 30.5k | 1 % | 1 % | 10.0 | 6.50 | 12.4k | 14.3k |
| DeathKnight-Blood | Claw | 28.0k | 0.00 | 28.0k | 0 % | 0 % | 25.0 | 0.00 | 1121.4 | - |
| Shaman-Elemental | Lightning Bolt Overload | 22.0k | 2993.9 | 19.0k | 0 % | 0 % | 1.00 | 0.14 | 22.0k | 21.0k |
| Shaman-Elemental | Call Lightning | 91.0k | 75.3k | 15.7k | 0 % | 0 % | 2.00 | 2.00 | 45.5k | 37.6k |
| Warrior-Arms | Rune of Unleashed Fire | 71.9k | 58.1k | 13.9k | 0 % | 0 % | 13.0 | 11.0 | 5532.9 | 5277.5 |
| Rogue-Subtlety | Devour Morsel | 118.9k | 107.5k | 11.4k | 0 % | 0 % | 7.00 | 5.14 | 17.0k | 20.9k |
| Rogue-Subtlety | Eviscerate (Shadowed Finishers) | 66.6k | 62.2k | 4434.1 | 0 % | 0 % | 3.00 | 1.93 | 22.2k | 32.3k |
| Warrior-Arms | Rune of Lingering | 27.0k | 22.7k | 4252.0 | 0 % | 0 % | 78.0 | 66.3 | 346.0 | 343.0 |
| Paladin-Holy | Lesser Weapon | 349.4k | 345.2k | 4115.9 | 8 % | 5 % | 20.0 | 18.5 | 17.5k | 18.7k |
| Rogue-Subtlety | Rune of Lingering | 27.5k | 23.7k | 3710.5 | 0 % | 0 % | 80.0 | 69.2 | 343.1 | 343.0 |
| Shaman-Elemental | Rune of Lingering | 21.3k | 19.6k | 1690.5 | 0 % | 0 % | 62.0 | 57.1 | 343.0 | 343.0 |
| DeathKnight-Blood | Gnaw | 17.0 | 0.00 | 17.0 | 0 % | 0 % | 1.00 | 0.00 | 17.0 | - |
| DeathKnight-Blood | Gorefiend's Grasp | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 2.00 | 0.00 | 0.00 | - |
| DeathKnight-Blood | Tightening Grasp | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| Rogue-Subtlety | Blind | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 2.00 | 0.00 | 0.00 | - |
| Warrior-Arms | Storm Bolt | 0.00 | 114.6 | -114.6 | 0 % | 0 % | 0.00 | 0.07 | - | 1605.0 |
| Shaman-Elemental | Melee | 955.0 | 1168.3 | -213.3 | 0 % | 0 % | 3.00 | 4.00 | 318.3 | 292.1 |
| Shaman-Elemental | Wind Gust | 109.9k | 110.3k | -436.4 | 0 % | 0 % | 3.00 | 4.21 | 36.6k | 26.2k |
| Shaman-Elemental | Lightning Shield | 0.00 | 618.0 | -618.0 | 0 % | 0 % | 0.00 | 0.14 | - | 4326.0 |
| Shaman-Elemental | Flametongue Attack | 0.00 | 701.9 | -701.9 | 0 % | 0 % | 0.00 | 4.00 | - | 175.5 |
| Warrior-Arms | Impending Victory | 0.00 | 1023.3 | -1023.3 | 0 % | 0 % | 0.00 | 0.21 | - | 4775.3 |
| Warrior-Arms | Heroic Leap | 0.00 | 1886.9 | -1886.9 | 0 % | 0 % | 0.00 | 0.79 | - | 2401.5 |
| Rogue-Subtlety | Shuriken Toss | 0.00 | 2020.2 | -2020.2 | 0 % | 0 % | 0.00 | 1.43 | - | 1414.2 |
| Warrior-Arms | Shockwave | 0.00 | 3416.5 | -3416.5 | 0 % | 0 % | 0.00 | 1.43 | - | 2391.6 |
| Paladin-Holy | Rune of Lingering | 8232.0 | 11.7k | -3479.0 | 0 % | 0 % | 24.0 | 34.1 | 343.0 | 343.0 |
| Warrior-Arms | Charge | 0.00 | 3684.7 | -3684.7 | 0 % | 0 % | 0.00 | 2.29 | - | 1612.1 |
| Paladin-Holy | Divine Guidance | 365.4k | 369.4k | -3958.9 | 8 % | 5 % | 22.0 | 33.9 | 16.6k | 10.9k |
| DeathKnight-Blood | Death's Caress | 0.00 | 7020.4 | -7020.4 | 0 % | 0 % | 0.00 | 1.79 | - | 3931.4 |
| Paladin-Holy | Rune of Unleashed Fire | 22.0k | 29.0k | -7057.4 | 1 % | 0 % | 4.00 | 5.29 | 5490.8 | 5490.3 |
| Warrior-Arms | Melee | 879.5k | 887.2k | -7696.5 | 2 % | 3 % | 36.0 | 29.8 | 24.4k | 29.8k |
| Rogue-Subtlety | Shiv | 0.00 | 13.9k | -13.9k | 0 % | 0 % | 0.00 | 2.07 | - | 6700.6 |
| Warrior-Arms | Mortal Strike | 1.79M | 1.80M | -14.3k | 5 % | 6 % | 22.0 | 16.6 | 81.2k | 108.2k |
| Paladin-Holy | Holy Shock | 146.2k | 168.3k | -22.0k | 3 % | 2 % | 5.00 | 5.14 | 29.2k | 32.7k |
| Rogue-Subtlety | Eviscerate | 154.2k | 179.8k | -25.7k | 0 % | 1 % | 3.00 | 2.29 | 51.4k | 78.7k |
| DeathKnight-Blood | Devour Morsel | 51.1k | 76.8k | -25.8k | 0 % | 1 % | 7.00 | 5.64 | 7294.0 | 13.6k |
| Warrior-Arms | Deep Wounds | 1.00M | 1.03M | -25.8k | 3 % | 4 % | 154.0 | 116.4 | 6520.2 | 8846.0 |
| Shaman-Elemental | Elemental Blast Overload | 180.9k | 216.1k | -35.2k | 0 % | 1 % | 2.00 | 3.29 | 90.5k | 65.8k |
| Paladin-Holy | Melee | 24.9k | 64.5k | -39.6k | 1 % | 1 % | 11.0 | 25.9 | 2259.5 | 2486.0 |
| Rogue-Subtlety | Shadowstrike | 27.8k | 81.3k | -53.5k | 0 % | 0 % | 1.00 | 1.07 | 27.8k | 75.9k |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 63.1k | -63.1k | 0 % | 0 % | 0.00 | 11.5 | - | 5490.2 |
| Paladin-Holy | Sacred Weapon | 1.49M | 1.56M | -66.0k | 34 % | 23 % | 117.0 | 89.4 | 12.8k | 17.5k |
| Paladin-Holy | Hammer of Wrath | 132.3k | 210.4k | -78.1k | 3 % | 3 % | 1.00 | 2.00 | 132.3k | 105.2k |
| Paladin-Holy | Judgment | 213.4k | 293.0k | -79.6k | 5 % | 4 % | 6.00 | 6.07 | 35.6k | 48.3k |
| Paladin-Holy | Consecration | 368.1k | 478.8k | -110.6k | 8 % | 7 % | 417.0 | 513.4 | 882.8 | 932.5 |
| DeathKnight-Blood | Heart Strike | 2.75M | 2.87M | -116.0k | 12 % | 20 % | 77.0 | 83.5 | 35.8k | 34.4k |
| Warrior-Arms | Perfected Guillotine | 638.6k | 769.9k | -131.3k | 2 % | 3 % | 7.00 | 6.93 | 91.2k | 111.1k |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 148.0k | -148.0k | 0 % | 1 % | 0.00 | 18.9 | - | 7818.9 |
| Shaman-Elemental | Acidbrood Scourge | 0.00 | 151.2k | -151.2k | 0 % | 0 % | 0.00 | 14.9 | - | 10.1k |
| Warrior-Arms | Slam | 913.2k | 1.07M | -161.7k | 3 % | 4 % | 11.0 | 12.7 | 83.0k | 84.5k |
| DeathKnight-Blood | Void Eruption | 0.00 | 167.7k | -167.7k | 0 % | 1 % | 0.00 | 28.0 | - | 5989.7 |
| Warrior-Arms | Acidbrood Scourge | 0.00 | 169.3k | -169.3k | 0 % | 1 % | 0.00 | 15.2 | - | 11.1k |
| Rogue-Subtlety | Acidbrood Scourge | 0.00 | 181.0k | -181.0k | 0 % | 1 % | 0.00 | 17.9 | - | 10.1k |
| Shaman-Elemental | Elemental Blast | 1.01M | 1.22M | -214.7k | 2 % | 4 % | 10.0 | 12.7 | 100.7k | 96.1k |
| Paladin-Holy | Shining Righteousness | 249.2k | 559.9k | -310.6k | 6 % | 8 % | 7.00 | 14.1 | 35.6k | 39.8k |
| Shaman-Elemental | Chain Lightning Overload | 1.79M | 2.45M | -655.9k | 4 % | 7 % | 130.0 | 174.9 | 13.8k | 14.0k |
| Shaman-Elemental | Chain Lightning | 5.83M | 6.73M | -902.7k | 14 % | 20 % | 178.0 | 213.9 | 32.7k | 31.5k |
| Paladin-Holy | Forge's Reckoning | 284.2k | 1.23M | -945.3k | 7 % | 18 % | 8.00 | 18.1 | 35.5k | 68.0k |
| Paladin-Holy | Shield of the Righteous | 626.0k | 1.61M | -987.0k | 14 % | 23 % | 24.0 | 49.4 | 26.1k | 32.7k |

### Loa Speaker Nanea: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Warrior-Arms | Execute | 3.10M | 2.10M | 998.6k | 17 % | 14 % | 23.0 | 17.6 | 134.8k | 119.2k |
| Warrior-Arms | Bladestorm | 2.02M | 1.08M | 942.5k | 11 % | 7 % | 40.0 | 21.6 | 50.6k | 50.1k |
| DeathKnight-Blood | Death Strike | 3.48M | 2.69M | 790.9k | 39 % | 40 % | 57.0 | 45.3 | 61.1k | 59.4k |
| Warrior-Arms | Spell Reflection | 688.7k | 0.00 | 688.7k | 4 % | 0 % | 1.00 | 0.00 | 688.7k | - |
| Warrior-Arms | Mortal Strike | 2.94M | 2.32M | 626.1k | 16 % | 16 % | 27.0 | 21.4 | 109.1k | 108.2k |
| DeathKnight-Blood | Perfected Guillotine | 495.4k | 0.00 | 495.4k | 5 % | 0 % | 9.00 | 0.00 | 55.0k | - |
| DeathKnight-Blood | Heart Strike | 868.1k | 412.9k | 455.3k | 10 % | 6 % | 27.0 | 24.9 | 32.2k | 16.6k |
| Shaman-Elemental | Elemental Blast | 3.43M | 2.98M | 448.0k | 29 % | 24 % | 18.0 | 18.1 | 190.4k | 164.2k |
| DeathKnight-Blood | Vampiric Strike | 999.2k | 616.4k | 382.8k | 11 % | 9 % | 56.0 | 33.9 | 17.8k | 18.2k |
| Warrior-Arms | Deep Wounds | 1.13M | 890.5k | 238.1k | 6 % | 6 % | 88.0 | 81.5 | 12.8k | 10.9k |
| Rogue-Subtlety | Secret Technique (Ancient Arts) | 1.11M | 891.4k | 222.9k | 8 % | 6 % | 3.00 | 3.86 | 371.4k | 231.1k |
| Rogue-Subtlety | Shadowstrike | 1.03M | 826.2k | 205.4k | 7 % | 6 % | 14.0 | 10.4 | 73.7k | 79.8k |
| Rogue-Subtlety | Black Powder | 217.1k | 15.0k | 202.2k | 2 % | 0 % | 6.00 | 0.29 | 36.2k | 52.3k |
| Shaman-Elemental | Stormfury | 528.3k | 326.5k | 201.9k | 5 % | 3 % | 8.00 | 5.71 | 66.0k | 57.1k |
| Rogue-Subtlety | Eviscerate (Ancient Arts) | 1.01M | 833.8k | 179.9k | 7 % | 6 % | 9.00 | 9.14 | 112.6k | 91.2k |
| Paladin-Holy | Divine Guidance | 675.3k | 505.1k | 170.2k | 15 % | 11 % | 14.0 | 12.7 | 48.2k | 39.7k |
| Rogue-Subtlety | Black Powder (Shadowed Finishers) | 172.9k | 4962.6 | 167.9k | 1 % | 0 % | 6.00 | 0.29 | 28.8k | 17.4k |
| Rogue-Subtlety | Devour Morsel | 245.4k | 97.1k | 148.3k | 2 % | 1 % | 11.0 | 4.86 | 22.3k | 20.0k |
| Warrior-Arms | Reap the Storm | 1.13M | 977.6k | 147.6k | 6 % | 7 % | 13.0 | 10.9 | 86.6k | 89.5k |
| Warrior-Arms | Slam | 199.8k | 75.1k | 124.7k | 1 % | 1 % | 6.00 | 1.43 | 33.3k | 52.5k |
| Rogue-Subtlety | Eviscerate | 1.82M | 1.70M | 119.7k | 13 % | 12 % | 18.0 | 22.4 | 101.1k | 75.8k |
| Warrior-Arms | Heroic Strike | 1.43M | 1.31M | 118.3k | 8 % | 9 % | 12.0 | 8.93 | 118.9k | 146.6k |
| Rogue-Subtlety | Lashe Macabre | 944.7k | 836.2k | 108.5k | 7 % | 6 % | 19.0 | 17.4 | 49.7k | 48.2k |
| DeathKnight-Blood | Infliction of Sorrow | 325.0k | 218.2k | 106.8k | 4 % | 3 % | 24.0 | 13.8 | 13.5k | 15.8k |
| Rogue-Subtlety | Black Powder (Ancient Arts) | 103.7k | 3891.4 | 99.8k | 1 % | 0 % | 2.00 | 0.07 | 51.9k | 54.5k |
| Warrior-Arms | Dreadnaught | 125.0k | 37.3k | 87.7k | 1 % | 0 % | 4.00 | 0.93 | 31.2k | 40.1k |
| DeathKnight-Blood | Melee | 935.1k | 857.7k | 77.4k | 10 % | 13 % | 113.0 | 98.9 | 8275.6 | 8676.5 |
| Rogue-Subtlety | Shuriken Storm | 138.8k | 63.6k | 75.3k | 1 % | 0 % | 6.00 | 4.36 | 23.1k | 14.6k |
| Rogue-Subtlety | Nimble Flurry | 163.3k | 89.8k | 73.5k | 1 % | 1 % | 34.0 | 19.0 | 4804.0 | 4726.3 |
| Shaman-Elemental | Call Lightning | 110.9k | 46.0k | 64.9k | 1 % | 0 % | 2.00 | 1.43 | 55.5k | 32.2k |
| DeathKnight-Blood | Venomfang | 123.7k | 60.4k | 63.3k | 1 % | 1 % | 66.0 | 52.8 | 1873.6 | 1143.5 |
| Warrior-Arms | Slayer's Strike | 1.56M | 1.49M | 62.2k | 9 % | 10 % | 19.0 | 17.1 | 81.9k | 87.5k |
| Rogue-Subtlety | Secret Technique | 1.59M | 1.52M | 62.1k | 11 % | 11 % | 12.0 | 12.4 | 132.1k | 123.2k |
| Warrior-Arms | Concussive Slam | 71.4k | 9872.1 | 61.5k | 0 % | 0 % | 4.00 | 0.57 | 17.8k | 17.3k |
| Rogue-Subtlety | Shadow Blades | 903.2k | 842.1k | 61.2k | 6 % | 6 % | 129.0 | 86.1 | 7001.6 | 9775.1 |
| Shaman-Elemental | Rune of Unleashed Fire | 76.9k | 33.1k | 43.7k | 1 % | 0 % | 14.0 | 12.1 | 5490.9 | 2745.0 |
| Warrior-Arms | Colossus Smash | 107.6k | 66.8k | 40.8k | 1 % | 0 % | 4.00 | 2.50 | 26.9k | 26.7k |
| Rogue-Subtlety | Breath of Corruption | 143.8k | 104.1k | 39.7k | 1 % | 1 % | 6.00 | 3.79 | 24.0k | 27.5k |
| Paladin-Holy | Shining Righteousness | 781.0k | 748.7k | 32.3k | 18 % | 16 % | 18.0 | 21.6 | 43.4k | 34.7k |
| DeathKnight-Blood | Venomfang Burst | 53.2k | 22.6k | 30.6k | 1 % | 0 % | 25.0 | 9.14 | 2129.5 | 2474.5 |
| DeathKnight-Blood | Death and Decay | 153.1k | 122.9k | 30.2k | 2 % | 2 % | 89.0 | 68.2 | 1720.4 | 1802.2 |
| Shaman-Elemental | Void Eruption | 106.5k | 76.5k | 30.0k | 1 % | 1 % | 12.0 | 9.21 | 8878.3 | 8303.4 |
| DeathKnight-Blood | Blood Boil | 596.2k | 567.2k | 29.0k | 7 % | 8 % | 43.0 | 34.0 | 13.9k | 16.7k |
| DeathKnight-Blood | Bloody Demise | 205.4k | 176.5k | 28.9k | 2 % | 3 % | 4.00 | 2.14 | 51.3k | 82.4k |
| DeathKnight-Blood | Rune of Lingering | 54.8k | 26.4k | 28.4k | 1 % | 0 % | 76.0 | 73.7 | 720.5 | 357.9 |
| DeathKnight-Blood | Rune of Void-Touched Orbs | 23.1k | 0.00 | 23.1k | 0 % | 0 % | 8.00 | 0.00 | 2882.4 | - |
| Paladin-Holy | Acidbrood Scourge | 20.9k | 0.00 | 20.9k | 0 % | 0 % | 4.00 | 0.00 | 5215.2 | - |
| Paladin-Holy | Hammer of Wrath | 357.4k | 337.0k | 20.3k | 8 % | 7 % | 4.00 | 3.57 | 89.3k | 94.4k |
| DeathKnight-Blood | Marrowrend | 83.6k | 63.7k | 20.0k | 1 % | 1 % | 8.00 | 4.86 | 10.5k | 13.1k |
| Shaman-Elemental | Lava Burst Overload | 736.1k | 716.5k | 19.7k | 6 % | 6 % | 22.0 | 21.6 | 33.5k | 33.2k |
| Warrior-Arms | Rune of Unleashed Fire | 89.5k | 72.3k | 17.2k | 0 % | 0 % | 16.0 | 13.1 | 5593.6 | 5499.7 |
| Rogue-Subtlety | Rune of Unleashed Fire | 54.9k | 37.8k | 17.1k | 0 % | 0 % | 10.0 | 13.8 | 5490.8 | 2745.0 |
| Warrior-Arms | Venomfang Burst | 71.1k | 54.9k | 16.2k | 0 % | 0 % | 17.0 | 13.8 | 4179.9 | 3982.6 |
| Warrior-Arms | Venomfang | 137.3k | 122.8k | 14.5k | 1 % | 1 % | 66.0 | 61.1 | 2079.7 | 2007.9 |
| Shaman-Elemental | Frost Shock | 13.4k | 0.00 | 13.4k | 0 % | 0 % | 1.00 | 0.00 | 13.4k | - |
| Warrior-Arms | Cleave | 188.1k | 177.6k | 10.5k | 1 % | 1 % | 3.00 | 5.36 | 62.7k | 33.2k |
| Paladin-Holy | Forge's Reckoning | 378.1k | 370.2k | 7940.3 | 9 % | 8 % | 7.00 | 6.36 | 54.0k | 58.2k |
| Warrior-Arms | Rune of Lingering | 29.7k | 23.9k | 5776.6 | 0 % | 0 % | 85.0 | 68.5 | 349.3 | 349.1 |
| Shaman-Elemental | Rune of Lingering | 25.4k | 22.6k | 2781.5 | 0 % | 0 % | 74.0 | 65.9 | 343.2 | 343.0 |
| Shaman-Elemental | Wind Gust | 124.8k | 122.5k | 2356.2 | 1 % | 1 % | 4.00 | 4.29 | 31.2k | 28.6k |
| Paladin-Holy | Rune of Lingering | 21.3k | 19.2k | 2066.0 | 0 % | 0 % | 62.0 | 56.0 | 343.1 | 343.0 |
| Warrior-Arms | Charge | 8854.0 | 7309.7 | 1544.3 | 0 % | 0 % | 10.0 | 3.36 | 885.4 | 2177.4 |
| DeathKnight-Blood | Insidious Chill | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 2.00 | 0.00 | 0.00 | - |
| Warrior-Arms | Mortal Wounds | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| Warrior-Arms | Overwhelmed | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| Shaman-Elemental | Flametongue Attack | 0.00 | 58.5 | -58.5 | 0 % | 0 % | 0.00 | 0.71 | - | 81.9 |
| Shaman-Elemental | Melee | 0.00 | 257.3 | -257.3 | 0 % | 0 % | 0.00 | 0.79 | - | 327.5 |
| Warrior-Arms | Heroic Leap | 0.00 | 485.7 | -485.7 | 0 % | 0 % | 0.00 | 0.21 | - | 2266.7 |
| DeathKnight-Blood | The Blood is Life | 31.9k | 32.5k | -576.1 | 0 % | 0 % | 1.00 | 1.00 | 31.9k | 32.5k |
| Rogue-Subtlety | Instant Poison | 61.0k | 61.9k | -885.6 | 0 % | 0 % | 76.0 | 90.4 | 803.3 | 684.9 |
| Warrior-Arms | Perfected Guillotine | 637.4k | 638.7k | -1335.4 | 4 % | 4 % | 5.00 | 6.79 | 127.5k | 94.1k |
| Warrior-Arms | Impending Victory | 0.00 | 3248.2 | -3248.2 | 0 % | 0 % | 0.00 | 0.64 | - | 5052.8 |
| Paladin-Holy | Rune of Unleashed Fire | 49.4k | 53.3k | -3915.8 | 1 % | 1 % | 9.00 | 9.71 | 5491.0 | 5490.3 |
| DeathKnight-Blood | Death's Caress | 5778.0 | 10.6k | -4815.9 | 0 % | 0 % | 2.00 | 2.93 | 2889.0 | 3617.4 |
| Rogue-Subtlety | Goremaw's Bite (Shadow Clone) | 0.00 | 5367.6 | -5367.6 | 0 % | 0 % | 0.00 | 0.21 | - | 25.0k |
| Rogue-Subtlety | Melee | 699.5k | 705.3k | -5755.9 | 5 % | 5 % | 197.0 | 172.6 | 3550.9 | 4086.9 |
| Rogue-Subtlety | Rune of Lingering | 18.2k | 24.2k | -5975.0 | 0 % | 0 % | 53.0 | 70.4 | 343.1 | 343.0 |
| DeathKnight-Blood | Devour Morsel | 79.6k | 86.4k | -6874.1 | 1 % | 1 % | 11.0 | 8.57 | 7233.3 | 10.1k |
| Warrior-Arms | Rend | 221.6k | 229.8k | -8183.8 | 1 % | 2 % | 37.0 | 42.6 | 5988.4 | 5387.8 |
| Paladin-Holy | Consecration | 166.1k | 179.1k | -13.0k | 4 % | 4 % | 197.0 | 210.8 | 843.3 | 849.7 |
| Rogue-Subtlety | Shuriken Toss | 0.00 | 14.0k | -14.0k | 0 % | 0 % | 0.00 | 6.21 | - | 2256.2 |
| Paladin-Holy | Melee | 65.3k | 82.0k | -16.7k | 1 % | 2 % | 29.0 | 37.4 | 2250.1 | 2194.6 |
| Warrior-Arms | Void Eruption | 45.0k | 63.4k | -18.4k | 0 % | 0 % | 5.00 | 8.43 | 9000.6 | 7526.2 |
| DeathKnight-Blood | Corrupted Blood | 76.4k | 100.4k | -24.0k | 1 % | 1 % | 3.00 | 2.79 | 25.5k | 36.0k |
| Rogue-Subtlety | Void Eruption | 39.9k | 71.2k | -31.3k | 0 % | 1 % | 5.00 | 8.86 | 7985.2 | 8038.6 |
| DeathKnight-Blood | Blood Plague | 428.1k | 460.6k | -32.6k | 5 % | 7 % | 128.0 | 109.5 | 3344.1 | 4206.7 |
| Shaman-Elemental | Flame Shock | 399.7k | 436.9k | -37.1k | 3 % | 4 % | 74.0 | 86.1 | 5401.7 | 5075.6 |
| Shaman-Elemental | Lightning Bolt Overload | 477.9k | 535.3k | -57.4k | 4 % | 4 % | 20.0 | 24.6 | 23.9k | 21.7k |
| Rogue-Subtlety | Unseen Blade | 731.9k | 789.7k | -57.9k | 5 % | 6 % | 18.0 | 20.7 | 40.7k | 38.1k |
| Paladin-Holy | Judgment | 326.9k | 389.0k | -62.1k | 7 % | 8 % | 9.00 | 9.93 | 36.3k | 39.2k |
| Warrior-Arms | Acidbrood Scourge | 0.00 | 66.4k | -66.4k | 0 % | 0 % | 0.00 | 6.71 | - | 9889.8 |
| Rogue-Subtlety | Acidbrood Scourge | 0.00 | 70.2k | -70.2k | 0 % | 1 % | 0.00 | 6.93 | - | 10.1k |
| DeathKnight-Blood | Void Eruption | 0.00 | 70.7k | -70.7k | 0 % | 1 % | 0.00 | 14.6 | - | 4855.0 |
| Shaman-Elemental | Acidbrood Scourge | 0.00 | 72.6k | -72.6k | 0 % | 1 % | 0.00 | 7.21 | - | 10.1k |
| Shaman-Elemental | Chain Lightning Overload | 0.00 | 77.6k | -77.6k | 0 % | 1 % | 0.00 | 6.50 | - | 11.9k |
| Paladin-Holy | Shield of the Righteous | 560.0k | 638.1k | -78.1k | 13 % | 13 % | 19.0 | 21.6 | 29.5k | 29.6k |
| Paladin-Holy | Lesser Weapon | 332.2k | 411.5k | -79.4k | 7 % | 9 % | 20.0 | 25.4 | 16.6k | 16.2k |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 79.6k | -79.6k | 0 % | 1 % | 0.00 | 11.9 | - | 6674.5 |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 81.2k | -81.2k | 0 % | 1 % | 0.00 | 14.8 | - | 5490.0 |
| Warrior-Arms | Melee | 1000.0k | 1.09M | -85.3k | 6 % | 7 % | 37.0 | 39.2 | 27.0k | 27.7k |
| Paladin-Holy | Sacred Weapon | 532.6k | 625.8k | -93.2k | 12 % | 13 % | 17.0 | 28.0 | 31.3k | 22.4k |
| Rogue-Subtlety | Lingering Shadow | 628.8k | 738.6k | -109.8k | 4 % | 5 % | 69.0 | 71.3 | 9113.0 | 10.4k |
| Shaman-Elemental | Voltaic Blaze | 570.8k | 686.1k | -115.4k | 5 % | 6 % | 8.00 | 9.29 | 71.3k | 73.9k |
| Rogue-Subtlety | Eviscerate (Shadowed Finishers) | 584.2k | 704.2k | -120.0k | 4 % | 5 % | 17.0 | 20.7 | 34.4k | 34.0k |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 613.2k | 734.6k | -121.5k | 4 % | 5 % | 17.0 | 36.4 | 36.1k | 20.2k |
| Rogue-Subtlety | Goremaw's Bite | 182.2k | 308.2k | -126.0k | 1 % | 2 % | 11.0 | 21.1 | 16.6k | 14.6k |
| Warrior-Arms | Overpower | 1.15M | 1.31M | -157.3k | 6 % | 9 % | 9.00 | 11.6 | 127.9k | 112.4k |
| Shaman-Elemental | Elemental Blast Overload | 420.4k | 595.0k | -174.6k | 4 % | 5 % | 8.00 | 9.36 | 52.5k | 63.6k |
| Rogue-Subtlety | Backstab | 501.3k | 683.9k | -182.6k | 3 % | 5 % | 22.0 | 30.1 | 22.8k | 22.7k |
| Paladin-Holy | Holy Shock | 176.3k | 384.3k | -208.0k | 4 % | 8 % | 6.00 | 13.8 | 29.4k | 27.9k |
| Shaman-Elemental | Lava Burst | 3.47M | 3.73M | -260.9k | 30 % | 30 % | 77.0 | 76.6 | 45.1k | 48.7k |
| Shaman-Elemental | Lightning Bolt | 1.16M | 1.43M | -265.4k | 10 % | 12 % | 16.0 | 21.7 | 72.8k | 65.8k |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 740.8k | 1.12M | -378.6k | 5 % | 8 % | 17.0 | 25.9 | 43.6k | 43.3k |
| Shaman-Elemental | Chain Lightning | 0.00 | 435.8k | -435.8k | 0 % | 4 % | 0.00 | 13.8 | - | 31.6k |
| Warrior-Arms | Lightning Bolt (creature's spell) | 0.00 | 443.9k | -443.9k | 0 % | 3 % | 0.00 | 0.64 | - | 690.5k |

### Nalorakk: abilities by the damage missing

| spec | ability | reference | ours | missing | ref share | ours share | ref hits | ours hits | ref a hit | ours a hit |
|---|---|---|---|---|---|---|---|---|---|---|
| Shaman-Elemental | Elemental Blast | 6.21M | 3.04M | 3.17M | 16 % | 8 % | 29.0 | 21.2 | 214.3k | 143.3k |
| Warrior-Arms | Bladestorm | 5.91M | 3.56M | 2.35M | 14 % | 11 % | 127.0 | 86.6 | 46.5k | 41.2k |
| Rogue-Subtlety | Black Powder | 4.56M | 2.38M | 2.18M | 10 % | 7 % | 65.0 | 36.9 | 70.1k | 64.4k |
| Warrior-Arms | Mortal Strike | 5.17M | 3.08M | 2.09M | 12 % | 9 % | 44.0 | 30.3 | 117.5k | 101.6k |
| Rogue-Subtlety | Secret Technique (Ancient Arts) | 5.01M | 2.99M | 2.02M | 11 % | 8 % | 17.0 | 11.8 | 294.9k | 253.5k |
| Warrior-Arms | Heroic Strike | 4.13M | 2.22M | 1.91M | 10 % | 7 % | 21.0 | 12.2 | 196.7k | 181.5k |
| Shaman-Elemental | Lava Burst | 8.34M | 6.76M | 1.58M | 22 % | 18 % | 154.0 | 117.1 | 54.1k | 57.7k |
| Paladin-Holy | Forge's Reckoning | 2.35M | 832.3k | 1.52M | 20 % | 9 % | 32.0 | 14.6 | 73.4k | 56.8k |
| DeathKnight-Blood | Vampiric Strike | 4.52M | 3.18M | 1.34M | 19 % | 13 % | 259.0 | 155.6 | 17.5k | 20.4k |
| DeathKnight-Blood | Perfected Guillotine | 1.21M | 0.00 | 1.21M | 5 % | 0 % | 20.0 | 0.00 | 60.7k | - |
| Rogue-Subtlety | Secret Technique | 5.09M | 3.90M | 1.19M | 11 % | 11 % | 49.0 | 36.7 | 103.9k | 106.2k |
| Shaman-Elemental | Stormfury | 2.49M | 1.31M | 1.18M | 7 % | 3 % | 39.0 | 22.9 | 63.8k | 57.1k |
| Warrior-Arms | Reap the Storm | 4.91M | 3.84M | 1.08M | 12 % | 12 % | 55.0 | 42.3 | 89.3k | 90.7k |
| Rogue-Subtlety | Black Powder (Shadowed Finishers) | 1.92M | 886.2k | 1.03M | 4 % | 2 % | 65.0 | 35.9 | 29.5k | 24.7k |
| Rogue-Subtlety | Shadow Blades | 3.06M | 2.08M | 977.3k | 7 % | 6 % | 300.0 | 194.4 | 10.2k | 10.7k |
| Warrior-Arms | Execute | 4.41M | 3.44M | 975.6k | 10 % | 11 % | 32.0 | 24.9 | 137.9k | 137.9k |
| Shaman-Elemental | Elemental Blast Overload | 1.52M | 644.2k | 880.3k | 4 % | 2 % | 21.0 | 10.6 | 72.6k | 60.9k |
| Paladin-Holy | Shield of the Righteous | 2.29M | 1.52M | 772.6k | 19 % | 17 % | 60.0 | 50.5 | 38.2k | 30.1k |
| Warrior-Arms | Dreadnaught | 1.70M | 961.0k | 741.0k | 4 % | 3 % | 31.0 | 23.4 | 54.9k | 41.0k |
| Shaman-Elemental | Chain Lightning Overload | 3.45M | 2.74M | 713.0k | 9 % | 7 % | 199.0 | 171.5 | 17.4k | 16.0k |
| Rogue-Subtlety | Lingering Shadow | 2.63M | 1.95M | 677.5k | 6 % | 5 % | 248.0 | 202.1 | 10.6k | 9658.0 |
| Rogue-Subtlety | Goremaw's Bite | 1.18M | 577.7k | 600.6k | 3 % | 2 % | 67.0 | 44.5 | 17.6k | 13.0k |
| Rogue-Subtlety | Eviscerate (Ancient Arts) | 1.47M | 904.3k | 567.2k | 3 % | 3 % | 13.0 | 10.4 | 113.2k | 87.3k |
| Rogue-Subtlety | Shuriken Storm | 2.37M | 1.82M | 544.9k | 5 % | 5 % | 88.0 | 70.6 | 26.9k | 25.8k |
| Warrior-Arms | Cleave | 2.92M | 2.39M | 528.9k | 7 % | 7 % | 48.0 | 42.8 | 60.8k | 55.8k |
| Rogue-Subtlety | Goremaw's Bite (Echo) | 2.34M | 1.81M | 525.2k | 5 % | 5 % | 71.0 | 186.5 | 32.9k | 9712.3 |
| Warrior-Arms | Concussive Slam | 1.02M | 491.6k | 525.0k | 2 % | 2 % | 43.0 | 21.7 | 23.6k | 22.6k |
| Rogue-Subtlety | Void Eruption | 609.2k | 214.9k | 394.4k | 1 % | 1 % | 66.0 | 28.4 | 9231.0 | 7557.6 |
| Shaman-Elemental | Lightning Bolt | 598.8k | 220.3k | 378.6k | 2 % | 1 % | 10.0 | 3.00 | 59.9k | 73.4k |
| DeathKnight-Blood | Corrupted Blood | 787.2k | 445.8k | 341.4k | 3 % | 2 % | 26.0 | 10.9 | 30.3k | 41.1k |
| Warrior-Arms | Deep Wounds | 1.87M | 1.54M | 331.1k | 4 % | 5 % | 211.0 | 171.9 | 8849.4 | 8938.3 |
| Shaman-Elemental | Lava Burst Overload | 2.87M | 2.54M | 329.1k | 8 % | 7 % | 76.0 | 79.1 | 37.8k | 32.1k |
| Paladin-Holy | Lesser Weapon | 854.1k | 528.9k | 325.2k | 7 % | 6 % | 44.0 | 30.4 | 19.4k | 17.4k |
| DeathKnight-Blood | The Blood is Life | 827.9k | 512.4k | 315.6k | 4 % | 2 % | 4.00 | 3.93 | 207.0k | 130.4k |
| Rogue-Subtlety | Lashe Macabre | 1.79M | 1.48M | 313.4k | 4 % | 4 % | 31.0 | 28.5 | 57.8k | 51.8k |
| Warrior-Arms | Melee | 1.72M | 1.41M | 308.1k | 4 % | 4 % | 50.0 | 49.0 | 34.3k | 28.7k |
| Rogue-Subtlety | Eviscerate (Coup de Grace) | 1.98M | 1.68M | 303.2k | 4 % | 5 % | 30.0 | 35.2 | 66.0k | 47.6k |
| Paladin-Holy | Consecration | 1.11M | 859.6k | 246.5k | 9 % | 10 % | 1128.0 | 1013.3 | 980.5 | 848.3 |
| Warrior-Arms | Rend | 1.09M | 873.0k | 218.7k | 3 % | 3 % | 157.0 | 149.6 | 6953.7 | 5834.0 |
| Shaman-Elemental | Flame Shock | 2.25M | 2.05M | 207.7k | 6 % | 5 % | 360.0 | 385.6 | 6258.8 | 5304.2 |
| Rogue-Subtlety | Black Powder (Ancient Arts) | 1.64M | 1.44M | 198.8k | 4 % | 4 % | 25.0 | 24.7 | 65.7k | 58.4k |
| Rogue-Subtlety | Breath of Corruption | 347.5k | 160.2k | 187.3k | 1 % | 0 % | 11.0 | 5.57 | 31.6k | 28.8k |
| DeathKnight-Blood | Venomfang Burst | 289.2k | 108.6k | 180.6k | 1 % | 0 % | 106.0 | 39.6 | 2728.2 | 2738.7 |
| DeathKnight-Blood | Bloody Demise | 575.2k | 397.0k | 178.3k | 2 % | 2 % | 10.0 | 5.50 | 57.5k | 72.2k |
| Shaman-Elemental | Voltaic Blaze | 2.54M | 2.36M | 176.4k | 7 % | 6 % | 35.0 | 31.8 | 72.6k | 74.4k |
| DeathKnight-Blood | Death Strike | 7.58M | 7.42M | 165.6k | 33 % | 31 % | 119.0 | 116.6 | 63.7k | 63.6k |
| Paladin-Holy | Divine Guidance | 804.4k | 647.1k | 157.3k | 7 % | 7 % | 42.0 | 61.1 | 19.2k | 10.6k |
| Shaman-Elemental | Lightning Bolt Overload | 184.6k | 61.4k | 123.2k | 0 % | 0 % | 11.0 | 2.93 | 16.8k | 21.0k |
| Rogue-Subtlety | Melee | 1.14M | 1.02M | 117.2k | 2 % | 3 % | 305.0 | 238.4 | 3734.7 | 4287.1 |
| Paladin-Holy | Acidbrood Scourge | 112.4k | 0.00 | 112.4k | 1 % | 0 % | 16.0 | 0.00 | 7027.9 | - |
| DeathKnight-Blood | Venomfang | 195.7k | 89.9k | 105.7k | 1 % | 0 % | 143.0 | 71.7 | 1368.2 | 1254.3 |
| Paladin-Holy | Hammer of Wrath | 495.5k | 394.3k | 101.1k | 4 % | 4 % | 5.00 | 4.43 | 99.1k | 89.0k |
| Shaman-Elemental | Fire Blast | 745.8k | 648.9k | 96.9k | 2 % | 2 % | 11.0 | 10.6 | 67.8k | 61.4k |
| Warrior-Arms | Slayer's Strike | 2.33M | 2.24M | 94.9k | 5 % | 7 % | 22.0 | 23.6 | 106.0k | 94.6k |
| Warrior-Arms | Colossus Smash | 262.2k | 184.3k | 77.9k | 1 % | 1 % | 9.00 | 6.57 | 29.1k | 28.0k |
| Warrior-Arms | Venomfang Burst | 349.6k | 278.8k | 70.8k | 1 % | 1 % | 68.0 | 66.1 | 5140.9 | 4215.4 |
| Paladin-Holy | Shining Righteousness | 1.02M | 949.6k | 68.2k | 9 % | 11 % | 27.0 | 27.6 | 37.7k | 34.4k |
| Rogue-Subtlety | Eviscerate (Shadowed Finishers) | 546.1k | 485.5k | 60.6k | 1 % | 1 % | 17.0 | 16.7 | 32.1k | 29.0k |
| Shaman-Elemental | Rune of Unleashed Fire | 93.3k | 48.4k | 44.9k | 0 % | 0 % | 17.0 | 17.6 | 5490.7 | 2744.9 |
| DeathKnight-Blood | Rune of Lingering | 71.2k | 35.5k | 35.7k | 0 % | 0 % | 99.0 | 99.1 | 719.3 | 358.8 |
| Rogue-Subtlety | Instant Poison | 153.4k | 118.7k | 34.7k | 0 % | 0 % | 169.0 | 156.3 | 907.8 | 759.4 |
| Shaman-Elemental | Call Lightning | 140.8k | 106.9k | 34.0k | 0 % | 0 % | 3.00 | 2.64 | 46.9k | 40.4k |
| DeathKnight-Blood | Blood Draw | 30.3k | 0.00 | 30.3k | 0 % | 0 % | 3.00 | 0.00 | 10.1k | - |
| DeathKnight-Blood | Rune of Void-Touched Orbs | 28.7k | 0.00 | 28.7k | 0 % | 0 % | 10.0 | 0.00 | 2871.8 | - |
| Warrior-Arms | Void Eruption | 280.4k | 253.1k | 27.3k | 1 % | 1 % | 28.0 | 29.2 | 10.0k | 8664.6 |
| Shaman-Elemental | Immolate | 102.3k | 85.2k | 17.1k | 0 % | 0 % | 14.0 | 10.8 | 7303.7 | 7897.1 |
| Paladin-Holy | Sacred Weapon | 1.77M | 1.76M | 14.3k | 15 % | 20 % | 103.0 | 108.0 | 17.2k | 16.3k |
| Warrior-Arms | Venomfang | 228.8k | 214.5k | 14.3k | 1 % | 1 % | 98.0 | 105.6 | 2334.4 | 2030.3 |
| DeathKnight-Blood | Marrowrend | 103.0k | 94.1k | 8925.4 | 0 % | 0 % | 9.00 | 7.07 | 11.4k | 13.3k |
| Paladin-Holy | Rune of Unleashed Fire | 60.4k | 54.1k | 6281.4 | 1 % | 1 % | 11.0 | 9.86 | 5490.9 | 5490.3 |
| Warrior-Arms | Storm Bolt | 5940.0 | 0.00 | 5940.0 | 0 % | 0 % | 1.00 | 0.00 | 5940.0 | - |
| Warrior-Arms | Charge | 9143.0 | 5639.3 | 3503.7 | 0 % | 0 % | 8.00 | 2.64 | 1142.9 | 2133.8 |
| Paladin-Holy | Rune of Lingering | 24.0k | 21.7k | 2378.0 | 0 % | 0 % | 70.0 | 63.1 | 343.4 | 343.0 |
| DeathKnight-Blood | Gnaw | 18.0 | 0.00 | 18.0 | 0 % | 0 % | 1.00 | 0.00 | 18.0 | - |
| DeathKnight-Blood | Death Grip | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| DeathKnight-Blood | Gorefiend's Grasp | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| DeathKnight-Blood | Tightening Grasp | 0.00 | 0.00 | 0.00 | 0 % | 0 % | 1.00 | 0.00 | 0.00 | - |
| Warrior-Arms | Impending Victory | 0.00 | 409.1 | -409.1 | 0 % | 0 % | 0.00 | 0.14 | - | 2863.5 |
| Shaman-Elemental | Rune of Lingering | 35.3k | 37.4k | -2045.0 | 0 % | 0 % | 103.0 | 109.0 | 343.1 | 343.0 |
| Warrior-Arms | Rune of Lingering | 31.6k | 33.9k | -2296.7 | 0 % | 0 % | 92.0 | 98.7 | 343.4 | 343.3 |
| Shaman-Elemental | Flametongue Attack | 0.00 | 2701.9 | -2701.9 | 0 % | 0 % | 0.00 | 14.6 | - | 185.4 |
| Shaman-Elemental | Wind Gust | 227.0k | 231.3k | -4302.4 | 1 % | 1 % | 7.00 | 8.14 | 32.4k | 28.4k |
| Rogue-Subtlety | Unseen Blade | 1.11M | 1.11M | -4320.3 | 2 % | 3 % | 21.0 | 26.4 | 52.6k | 42.0k |
| Shaman-Elemental | Melee | 0.00 | 4687.6 | -4687.6 | 0 % | 0 % | 0.00 | 14.6 | - | 321.7 |
| Rogue-Subtlety | Rune of Unleashed Fire | 38.4k | 43.1k | -4699.3 | 0 % | 0 % | 7.00 | 15.7 | 5490.9 | 2745.0 |
| Warrior-Arms | Rune of Unleashed Fire | 82.4k | 87.1k | -4756.9 | 0 % | 0 % | 15.0 | 16.3 | 5490.8 | 5349.4 |
| Rogue-Subtlety | Goremaw's Bite (Shadow Clone) | 0.00 | 6470.0 | -6470.0 | 0 % | 0 % | 0.00 | 0.21 | - | 30.2k |
| Warrior-Arms | Heroic Leap | 0.00 | 7027.8 | -7027.8 | 0 % | 0 % | 0.00 | 2.64 | - | 2659.2 |
| Rogue-Subtlety | Shuriken Toss | 0.00 | 9259.3 | -9259.3 | 0 % | 0 % | 0.00 | 4.14 | - | 2235.0 |
| DeathKnight-Blood | Devour Morsel | 162.8k | 172.7k | -9923.6 | 1 % | 1 % | 20.0 | 14.7 | 8137.7 | 11.7k |
| Shaman-Elemental | Meteor | 145.5k | 158.2k | -12.7k | 0 % | 0 % | 1.00 | 1.57 | 145.5k | 100.7k |
| DeathKnight-Blood | Death's Caress | 2900.0 | 15.8k | -12.9k | 0 % | 0 % | 1.00 | 3.93 | 2900.0 | 4030.0 |
| DeathKnight-Blood | Claw | 34.2k | 48.2k | -14.0k | 0 % | 0 % | 30.0 | 34.4 | 1140.9 | 1399.7 |
| Rogue-Subtlety | Rune of Lingering | 18.5k | 33.9k | -15.4k | 0 % | 0 % | 54.0 | 98.9 | 343.1 | 343.0 |
| Rogue-Subtlety | Shiv | 0.00 | 16.3k | -16.3k | 0 % | 0 % | 0.00 | 2.93 | - | 5579.9 |
| Shaman-Elemental | Lightning Shield | 0.00 | 18.2k | -18.2k | 0 % | 0 % | 0.00 | 6.57 | - | 2767.2 |
| Paladin-Holy | Melee | 75.8k | 110.0k | -34.2k | 1 % | 1 % | 32.0 | 50.9 | 2369.5 | 2163.3 |
| DeathKnight-Blood | Melee | 1.34M | 1.39M | -50.9k | 6 % | 6 % | 207.0 | 210.7 | 6465.7 | 6593.5 |
| Paladin-Holy | Judgment | 571.4k | 632.2k | -60.7k | 5 % | 7 % | 14.0 | 15.4 | 40.8k | 41.2k |
| Paladin-Holy | Holy Shock | 432.6k | 495.5k | -63.0k | 4 % | 6 % | 11.0 | 17.4 | 39.3k | 28.4k |
| Warrior-Arms | Perfected Guillotine | 1.19M | 1.26M | -64.3k | 3 % | 4 % | 11.0 | 12.9 | 108.3k | 97.7k |
| DeathKnight-Blood | Death and Decay | 408.6k | 487.0k | -78.4k | 2 % | 2 % | 235.0 | 237.1 | 1738.7 | 2054.4 |
| DeathKnight-Blood | Rune of Unleashed Fire | 0.00 | 97.6k | -97.6k | 0 % | 0 % | 0.00 | 17.8 | - | 5490.1 |
| Rogue-Subtlety | Devour Morsel | 152.0k | 250.3k | -98.4k | 0 % | 1 % | 7.00 | 11.9 | 21.7k | 21.1k |
| Rogue-Subtlety | Eviscerate | 1.07M | 1.18M | -116.0k | 2 % | 3 % | 17.0 | 16.9 | 62.7k | 69.8k |
| DeathKnight-Blood | Infliction of Sorrow | 704.5k | 846.3k | -141.8k | 3 % | 3 % | 61.0 | 47.6 | 11.5k | 17.8k |
| Rogue-Subtlety | Backstab | 189.0k | 346.3k | -157.3k | 0 % | 1 % | 9.00 | 17.2 | 21.0k | 20.1k |
| Rogue-Subtlety | Shadowstrike | 571.9k | 730.2k | -158.3k | 1 % | 2 % | 11.0 | 9.86 | 52.0k | 74.1k |
| DeathKnight-Blood | Acidbrood Scourge | 0.00 | 166.7k | -166.7k | 0 % | 1 % | 0.00 | 22.3 | - | 7479.0 |
| Rogue-Subtlety | Acidbrood Scourge | 0.00 | 168.9k | -168.9k | 0 % | 0 % | 0.00 | 15.7 | - | 10.7k |
| Shaman-Elemental | Acidbrood Scourge | 0.00 | 190.5k | -190.5k | 0 % | 1 % | 0.00 | 18.1 | - | 10.5k |
| Shaman-Elemental | Void Eruption | 72.2k | 264.0k | -191.8k | 0 % | 1 % | 9.00 | 35.0 | 8020.2 | 7543.1 |
| DeathKnight-Blood | Void Eruption | 0.00 | 220.5k | -220.5k | 0 % | 1 % | 0.00 | 39.2 | - | 5623.2 |
| Warrior-Arms | Acidbrood Scourge | 0.00 | 223.8k | -223.8k | 0 % | 1 % | 0.00 | 19.4 | - | 11.5k |
| Warrior-Arms | Overpower | 2.51M | 2.91M | -402.2k | 6 % | 9 % | 22.0 | 25.4 | 114.0k | 114.4k |
| Rogue-Subtlety | Nimble Flurry | 5.51M | 5.95M | -433.5k | 12 % | 17 % | 622.0 | 711.9 | 8865.0 | 8354.1 |
| Warrior-Arms | Slam | 476.5k | 967.0k | -490.5k | 1 % | 3 % | 6.00 | 11.4 | 79.4k | 84.6k |
| DeathKnight-Blood | Blood Plague | 1.28M | 2.05M | -779.0k | 5 % | 8 % | 288.0 | 431.5 | 4429.4 | 4761.8 |
| DeathKnight-Blood | Heart Strike | 965.8k | 2.25M | -1.29M | 4 % | 9 % | 47.0 | 93.6 | 20.5k | 24.1k |
| Shaman-Elemental | Chain Lightning | 6.05M | 7.51M | -1.46M | 16 % | 20 % | 163.0 | 224.2 | 37.1k | 33.5k |
| Shaman-Elemental | Earthquake Overload | 0.00 | 1.70M | -1.70M | 0 % | 5 % | 0.00 | 400.5 | - | 4252.7 |
| DeathKnight-Blood | Blood Boil | 2.19M | 4.21M | -2.02M | 9 % | 17 % | 114.0 | 206.5 | 19.2k | 20.4k |
| Shaman-Elemental | Earthquake | 0.00 | 4.91M | -4.91M | 0 % | 13 % | 0.00 | 214.1 | - | 22.9k |


## Buffs whose share differs by place and spec, reference against ours

- source: logs: 22980036; ours: 14 keys (ya, yb, yc, yd, ye, yf, yg, yh, yi, yj, yk, yl, ym, yn)
- source: the windows of `abilities` (100 s); share = of the seconds in which the member itself deals damage, those with the buff up at a blow: the reference's damage events' `buffs` field, ours `member_aura` (beneficial auras); buffs of one name merge, the damage potions into `damage potion`, Bloodlust, Heroism and their like into `raid haste`
- source: listed: shares 10 points or more apart, of the buffs both sides record: in a `buffs` field of these logs and in a key's member_aura

### Buffs by place

| place | spec | buff | reference | ours | points | flag |
|---|---|---|---|---|---|---|
| first gather | Paladin-Holy | Warding Incense | 100 % | 0 % | -100 | not in these windows of ours |
| first gather | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| first gather | Warrior-Arms | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| first gather | Warrior-Arms | Warding Incense | 100 % | 0 % | -100 | not in these windows of ours |
| first gather | DeathKnight-Blood | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| first gather | Shaman-Elemental | Warding Incense | 99 % | 0 % | -99 | not in these windows of ours |
| first gather | Rogue-Subtlety | Warding Incense | 93 % | 0 % | -93 | not in these windows of ours |
| first gather | Shaman-Elemental | Rune of Burning Haste | 0 % | 91 % | +91 | not in these windows of the logs |
| first gather | Shaman-Elemental | Rune of Critical Power | 90 % | 0 % | -90 | not in these windows of ours |
| first gather | Paladin-Holy | Rune of Masterful Cunning | 84 % | 0 % | -84 | not in these windows of ours |
| first gather | DeathKnight-Blood | Warding Incense | 83 % | 0 % | -83 | not in these windows of ours |
| first gather | DeathKnight-Blood | Bloodied Blade | 33 % | 89 % | +55 |  |
| first gather | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 55 % | +55 | not in these windows of the logs |
| first gather | Paladin-Holy | Lustrous Gleam | 46 % | 0 % | -46 | not in these windows of ours |
| first gather | Paladin-Holy | Halazzi's Rite | 49 % | 5 % | -44 |  |
| first gather | Rogue-Subtlety | Lustrous Gleam | 0 % | 43 % | +43 | not in these windows of the logs |
| first gather | Rogue-Subtlety | Sacred Weapon | 0 % | 43 % | +43 | not in these windows of the logs |
| first gather | Warrior-Arms | Halazzi's Rite | 14 % | 54 % | +40 |  |
| first gather | Shaman-Elemental | Sacred Weapon | 0 % | 39 % | +39 | not in these windows of the logs |
| first gather | Paladin-Holy | Jan'alai's Rite | 22 % | 58 % | +37 |  |
| first gather | DeathKnight-Blood | Blood-Soaked Ground | 100 % | 65 % | -35 |  |
| first gather | DeathKnight-Blood | Sanguine Ground | 100 % | 65 % | -35 |  |
| first gather | Shaman-Elemental | Halazzi's Rite | 49 % | 17 % | -32 |  |
| first gather | Warrior-Arms | Winding Up | 84 % | 53 % | -31 |  |
| first gather | DeathKnight-Blood | Sacred Weapon | 46 % | 16 % | -30 |  |
| first gather | Warrior-Arms | Venomcursed Critical Strike | 74 % | 44 % | -30 |  |
| first gather | Shaman-Elemental | Akil'zon's Rite | 14 % | 43 % | +29 |  |
| first gather | Paladin-Holy | Venomcursed Critical Strike | 76 % | 48 % | -29 |  |
| first gather | Paladin-Holy | Masterwork: Weapon | 83 % | 56 % | -27 |  |
| first gather | Paladin-Holy | Rune of Lingering | 26 % | 0 % | -26 | not in these windows of ours |
| first gather | Shaman-Elemental | Lava Surge | 77 % | 51 % | -26 |  |
| first gather | Shaman-Elemental | Arcanoweave Insight | 63 % | 88 % | +26 |  |
| first gather | Rogue-Subtlety | Halazzi's Rite | 39 % | 13 % | -26 |  |
| first gather | Warrior-Arms | Rune of Lingering | 26 % | 0 % | -26 | not in these windows of ours |
| first gather | Warrior-Arms | Venomcursed Ascendance | 73 % | 48 % | -25 |  |
| first gather | Shaman-Elemental | Rune of Lingering | 24 % | 0 % | -24 | not in these windows of ours |
| first gather | Warrior-Arms | Opportunist | 29 % | 53 % | +23 |  |
| first gather | Rogue-Subtlety | Rune of Lingering | 23 % | 0 % | -23 | not in these windows of ours |
| first gather | Rogue-Subtlety | Masterful Ritual | 0 % | 22 % | +22 | not in these windows of the logs |
| first gather | DeathKnight-Blood | Hemostasis | 49 % | 71 % | +21 |  |
| first gather | Shaman-Elemental | Primal Earth Elemental | 23 % | 2 % | -21 |  |
| first gather | Warrior-Arms | Jan'alai's Rite | 23 % | 3 % | -20 |  |
| first gather | DeathKnight-Blood | Venomcursed Critical Strike | 26 % | 45 % | +20 |  |
| first gather | Rogue-Subtlety | Versatile Ritual | 0 % | 20 % | +20 | not in these windows of the logs |
| first gather | DeathKnight-Blood | Crimson Scourge | 23 % | 3 % | -19 |  |
| first gather | DeathKnight-Blood | Vampiric Strike | 18 % | 36 % | +18 |  |
| first gather | Rogue-Subtlety | Venomcursed Haste | 25 % | 43 % | +18 |  |
| first gather | Warrior-Arms | Nalorakk's Rite | 21 % | 5 % | -17 |  |
| first gather | Warrior-Arms | Imminent Demise | 81 % | 66 % | -16 |  |
| first gather | Rogue-Subtlety | Lingering Shadow | 72 % | 57 % | -14 |  |
| first gather | Warrior-Arms | Master of Warfare | 83 % | 69 % | -14 |  |
| first gather | Shaman-Elemental | Purging Flames | 41 % | 55 % | +14 |  |
| first gather | Warrior-Arms | Heroic Might | 71 % | 57 % | -14 |  |
| first gather | Shaman-Elemental | Nalorakk's Rite | 14 % | 0 % | -14 | not in these windows of ours |
| first gather | Rogue-Subtlety | Critical Ritual | 2 % | 15 % | +13 |  |
| first gather | Warrior-Arms | Sudden Death | 41 % | 54 % | +13 |  |
| first gather | Warrior-Arms | Sweeping Strikes | 80 % | 93 % | +13 |  |
| first gather | DeathKnight-Blood | Blood Debt | 89 % | 77 % | -12 |  |
| first gather | Rogue-Subtlety | Find Weakness | 100 % | 88 % | -12 |  |
| first gather | Warrior-Arms | Executioner | 97 % | 85 % | -12 |  |
| first gather | Shaman-Elemental | Lesser Weapon | 20 % | 8 % | -12 |  |
| first gather | Warrior-Arms | Executioner's Precision | 70 % | 60 % | -10 |  |
| first gather | DeathKnight-Blood | Coagulopathy | 91 % | 80 % | -10 |  |
| second gather | DeathKnight-Blood | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| second gather | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| second gather | Warrior-Arms | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| second gather | Shaman-Elemental | Rune of Burning Haste | 0 % | 92 % | +92 | not in these windows of the logs |
| second gather | Paladin-Holy | Rune of Masterful Cunning | 89 % | 0 % | -89 | not in these windows of ours |
| second gather | Shaman-Elemental | Rune of Critical Power | 87 % | 0 % | -87 | not in these windows of ours |
| second gather | DeathKnight-Blood | Bloodied Blade | 29 % | 93 % | +65 |  |
| second gather | Paladin-Holy | Jan'alai's Rite | 0 % | 48 % | +48 | not in these windows of the logs |
| second gather | Rogue-Subtlety | Halazzi's Rite | 52 % | 8 % | -44 |  |
| second gather | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 44 % | +44 | not in these windows of the logs |
| second gather | Paladin-Holy | Venomcursed Ascendance | 91 % | 47 % | -44 |  |
| second gather | Shaman-Elemental | Arcanoweave Insight | 44 % | 86 % | +42 |  |
| second gather | Warrior-Arms | Rune of Lingering | 37 % | 0 % | -37 | not in these windows of ours |
| second gather | Rogue-Subtlety | Masterful Ritual | 0 % | 35 % | +35 | not in these windows of the logs |
| second gather | Shaman-Elemental | Purging Flames | 38 % | 70 % | +32 |  |
| second gather | Shaman-Elemental | Soul Fang Alacrity | 87 % | 56 % | -30 |  |
| second gather | Paladin-Holy | Masterwork: Weapon | 81 % | 52 % | -29 |  |
| second gather | Rogue-Subtlety | Sacred Weapon | 51 % | 23 % | -28 |  |
| second gather | Shaman-Elemental | Elemental Blast: Critical Strike | 81 % | 53 % | -27 |  |
| second gather | Paladin-Holy | Nalorakk's Rite | 31 % | 4 % | -27 |  |
| second gather | Rogue-Subtlety | Rune of Lingering | 26 % | 0 % | -26 | not in these windows of ours |
| second gather | Rogue-Subtlety | Warding Incense | 100 % | 74 % | -26 |  |
| second gather | Paladin-Holy | Arcanoweave Insight | 57 % | 82 % | +25 |  |
| second gather | Shaman-Elemental | Lava Surge | 65 % | 41 % | -24 |  |
| second gather | Paladin-Holy | Divine Guidance | 59 % | 83 % | +24 |  |
| second gather | DeathKnight-Blood | Warding Incense | 100 % | 77 % | -23 |  |
| second gather | Warrior-Arms | Venomcursed Ascendance | 70 % | 47 % | -23 |  |
| second gather | Warrior-Arms | Warding Incense | 100 % | 77 % | -23 |  |
| second gather | Warrior-Arms | Winding Up | 90 % | 67 % | -23 |  |
| second gather | DeathKnight-Blood | Sacred Weapon | 0 % | 23 % | +23 | not in these windows of the logs |
| second gather | Warrior-Arms | War Machine | 34 % | 57 % | +23 |  |
| second gather | Warrior-Arms | Executioner's Precision | 50 % | 73 % | +23 |  |
| second gather | DeathKnight-Blood | Death and Decay | 66 % | 88 % | +22 |  |
| second gather | Shaman-Elemental | Venomcursed Mastery | 23 % | 45 % | +22 |  |
| second gather | Warrior-Arms | Venomcursed Critical Strike | 19 % | 40 % | +22 |  |
| second gather | Shaman-Elemental | Warding Incense | 100 % | 78 % | -22 |  |
| second gather | DeathKnight-Blood | Visceral Strength | 18 % | 39 % | +21 |  |
| second gather | DeathKnight-Blood | Vampiric Strike | 15 % | 36 % | +21 |  |
| second gather | Rogue-Subtlety | Cold Blood | 80 % | 60 % | -20 |  |
| second gather | Paladin-Holy | Warding Incense | 100 % | 80 % | -20 |  |
| second gather | DeathKnight-Blood | Blood-Soaked Ground | 100 % | 81 % | -19 |  |
| second gather | DeathKnight-Blood | Sanguine Ground | 100 % | 81 % | -19 |  |
| second gather | Paladin-Holy | Awakening | 41 % | 23 % | -18 |  |
| second gather | Warrior-Arms | Jan'alai's Rite | 23 % | 6 % | -17 |  |
| second gather | Paladin-Holy | Sacred Weapon | 98 % | 81 % | -17 |  |
| second gather | Shaman-Elemental | Rune of Lingering | 17 % | 1 % | -17 |  |
| second gather | Rogue-Subtlety | Hasty Ritual | 0 % | 16 % | +16 | not in these windows of the logs |
| second gather | Shaman-Elemental | Wind Gust | 38 % | 23 % | -15 |  |
| second gather | DeathKnight-Blood | Venomcursed Critical Strike | 33 % | 48 % | +15 |  |
| second gather | Rogue-Subtlety | Lingering Shadow | 58 % | 73 % | +15 |  |
| second gather | Rogue-Subtlety | Ancient Arts | 71 % | 57 % | -14 |  |
| second gather | Shaman-Elemental | Lesser Weapon | 17 % | 4 % | -13 |  |
| second gather | Rogue-Subtlety | Akil'zon's Rite | 34 % | 47 % | +13 |  |
| second gather | Warrior-Arms | Opportunist | 56 % | 43 % | -13 |  |
| second gather | Shaman-Elemental | Ascendance | 31 % | 19 % | -12 |  |
| second gather | Shaman-Elemental | Jan'alai's Rite | 0 % | 12 % | +12 | not in these windows of the logs |
| second gather | Warrior-Arms | Halazzi's Rite | 47 % | 59 % | +12 |  |
| second gather | Warrior-Arms | Sweeping Strikes | 86 % | 97 % | +12 |  |
| second gather | Warrior-Arms | Tactician | 40 % | 29 % | -11 |  |
| second gather | Shaman-Elemental | Elemental Blast: Mastery | 67 % | 57 % | -10 |  |
| second gather | DeathKnight-Blood | Arcanoweave Insight | 89 % | 79 % | -10 |  |
| second gather | Rogue-Subtlety | Venomcursed Ascendance | 37 % | 47 % | +10 |  |
| third gather | DeathKnight-Blood | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| third gather | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| third gather | Warrior-Arms | Devastating Power | 0 % | 98 % | +98 | not in these windows of the logs |
| third gather | Shaman-Elemental | Rune of Burning Haste | 0 % | 96 % | +96 | not in these windows of the logs |
| third gather | Paladin-Holy | Rune of Masterful Cunning | 91 % | 0 % | -91 | not in these windows of ours |
| third gather | Shaman-Elemental | Arcanoweave Insight | 0 % | 87 % | +87 | not in these windows of the logs |
| third gather | Paladin-Holy | Jan'alai's Rite | 0 % | 75 % | +75 | not in these windows of the logs |
| third gather | DeathKnight-Blood | Death and Decay | 16 % | 87 % | +71 |  |
| third gather | Shaman-Elemental | Rune of Critical Power | 66 % | 0 % | -66 | not in these windows of ours |
| third gather | DeathKnight-Blood | Bloodied Blade | 17 % | 82 % | +65 |  |
| third gather | Rogue-Subtlety | Lingering Shadow | 78 % | 14 % | -64 |  |
| third gather | Warrior-Arms | Arcanoweave Insight | 13 % | 74 % | +61 |  |
| third gather | Rogue-Subtlety | Venomcursed Ascendance | 0 % | 59 % | +59 | not in these windows of the logs |
| third gather | Warrior-Arms | Venomcursed Ascendance | 0 % | 52 % | +52 | not in these windows of the logs |
| third gather | Shaman-Elemental | Call of the Ancestors | 50 % | 100 % | +50 |  |
| third gather | Shaman-Elemental | Venomcursed Ascendance | 5 % | 54 % | +48 |  |
| third gather | Paladin-Holy | Venomcursed Ascendance | 0 % | 48 % | +48 | not in these windows of the logs |
| third gather | Paladin-Holy | Venomcursed Critical Strike | 0 % | 47 % | +47 | not in these windows of the logs |
| third gather | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 45 % | +45 | not in these windows of the logs |
| third gather | Warrior-Arms | Venomcursed Critical Strike | 0 % | 41 % | +41 | not in these windows of the logs |
| third gather | Warrior-Arms | Wild Strikes | 79 % | 40 % | -39 |  |
| third gather | Paladin-Holy | Arcanoweave Insight | 57 % | 94 % | +37 |  |
| third gather | DeathKnight-Blood | Essence of the Blood Queen | 98 % | 62 % | -36 |  |
| third gather | DeathKnight-Blood | Blood-Soaked Ground | 100 % | 64 % | -36 |  |
| third gather | DeathKnight-Blood | Sanguine Ground | 100 % | 64 % | -36 |  |
| third gather | Rogue-Subtlety | Sacred Weapon | 0 % | 34 % | +34 | not in these windows of the logs |
| third gather | DeathKnight-Blood | Crimson Scourge | 37 % | 4 % | -33 |  |
| third gather | Paladin-Holy | Sacred Weapon | 24 % | 57 % | +33 |  |
| third gather | Paladin-Holy | Divine Guidance | 48 % | 81 % | +33 |  |
| third gather | DeathKnight-Blood | Venomcursed Critical Strike | 30 % | 61 % | +32 |  |
| third gather | Warrior-Arms | Master of Warfare | 72 % | 41 % | -31 |  |
| third gather | Shaman-Elemental | Lava Surge | 11 % | 43 % | +31 |  |
| third gather | Warrior-Arms | Rune of Burning Haste | 66 % | 96 % | +31 |  |
| third gather | Warrior-Arms | Executioner's Precision | 38 % | 68 % | +30 |  |
| third gather | Rogue-Subtlety | Rune of Lingering | 27 % | 0 % | -27 | not in these windows of ours |
| third gather | Warrior-Arms | Winding Up | 61 % | 34 % | -27 |  |
| third gather | Warrior-Arms | Heroic Might | 52 % | 25 % | -27 |  |
| third gather | Rogue-Subtlety | Ancient Arts | 100 % | 74 % | -26 |  |
| third gather | Rogue-Subtlety | Critical Ritual | 0 % | 26 % | +26 | not in these windows of the logs |
| third gather | Shaman-Elemental | Soul Fang Alacrity | 37 % | 62 % | +25 |  |
| third gather | Paladin-Holy | Akil'zon's Rite | 24 % | 0 % | -24 | not in these windows of ours |
| third gather | Rogue-Subtlety | Cold Blood | 100 % | 76 % | -24 |  |
| third gather | DeathKnight-Blood | Rune of Lingering | 22 % | 0 % | -22 | not in these windows of ours |
| third gather | Warrior-Arms | Sacred Weapon | 0 % | 20 % | +20 | not in these windows of the logs |
| third gather | Rogue-Subtlety | Rune of Masterful Cunning | 77 % | 98 % | +20 |  |
| third gather | Shaman-Elemental | Akil'zon's Rite | 94 % | 74 % | -20 |  |
| third gather | Rogue-Subtlety | Arcanoweave Insight | 100 % | 80 % | -20 |  |
| third gather | Paladin-Holy | Awakening | 0 % | 19 % | +19 | not in these windows of the logs |
| third gather | Rogue-Subtlety | Silent Storm | 46 % | 27 % | -19 |  |
| third gather | Rogue-Subtlety | Flawless Form | 62 % | 80 % | +18 |  |
| third gather | DeathKnight-Blood | Boiling Point | 29 % | 46 % | +18 |  |
| third gather | Rogue-Subtlety | Find Weakness | 100 % | 82 % | -18 |  |
| third gather | Rogue-Subtlety | Hasty Ritual | 0 % | 18 % | +18 | not in these windows of the logs |
| third gather | Warrior-Arms | Sudden Death | 26 % | 44 % | +18 |  |
| third gather | Warrior-Arms | Sweeping Strikes | 66 % | 82 % | +17 |  |
| third gather | Shaman-Elemental | Venomcursed Mastery | 49 % | 32 % | -16 |  |
| third gather | Rogue-Subtlety | Versatile Ritual | 5 % | 22 % | +16 |  |
| third gather | Rogue-Subtlety | Akil'zon's Rite | 83 % | 68 % | -15 |  |
| third gather | Rogue-Subtlety | Master of Shadows | 0 % | 14 % | +14 | not in these windows of the logs |
| third gather | Warrior-Arms | Executioner | 93 % | 80 % | -13 |  |
| third gather | Warrior-Arms | Imminent Demise | 100 % | 88 % | -12 |  |
| third gather | Rogue-Subtlety | Premeditation | 6 % | 18 % | +12 |  |
| third gather | Paladin-Holy | Divine Purpose | 16 % | 27 % | +11 |  |
| third gather | Shaman-Elemental | Master of the Elements | 44 % | 33 % | -11 |  |
| The Hoardmonger | Paladin-Holy | Rune of Masterful Cunning | 100 % | 0 % | -100 | not in these windows of ours |
| The Hoardmonger | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| The Hoardmonger | Warrior-Arms | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| The Hoardmonger | DeathKnight-Blood | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| The Hoardmonger | Shaman-Elemental | Rune of Burning Haste | 0 % | 91 % | +91 | not in these windows of the logs |
| The Hoardmonger | Shaman-Elemental | Rune of Critical Power | 88 % | 0 % | -88 | not in these windows of ours |
| The Hoardmonger | Warrior-Arms | Void-Touched | 26 % | 100 % | +74 |  |
| The Hoardmonger | DeathKnight-Blood | Bloodied Blade | 28 % | 91 % | +64 |  |
| The Hoardmonger | Paladin-Holy | Jan'alai's Rite | 0 % | 58 % | +58 | not in these windows of the logs |
| The Hoardmonger | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 51 % | +51 | not in these windows of the logs |
| The Hoardmonger | Rogue-Subtlety | Rune of Lingering | 47 % | 0 % | -47 | not in these windows of ours |
| The Hoardmonger | Paladin-Holy | Masterwork: Weapon | 91 % | 45 % | -46 |  |
| The Hoardmonger | Shaman-Elemental | Halazzi's Rite | 44 % | 8 % | -36 |  |
| The Hoardmonger | Paladin-Holy | Rune of Lingering | 34 % | 0 % | -34 | not in these windows of ours |
| The Hoardmonger | Warrior-Arms | Sweeping Strikes | 59 % | 92 % | +33 |  |
| The Hoardmonger | DeathKnight-Blood | Boiling Point | 60 % | 31 % | -30 |  |
| The Hoardmonger | Rogue-Subtlety | Akil'zon's Rite | 20 % | 49 % | +30 |  |
| The Hoardmonger | Warrior-Arms | Rune of Lingering | 30 % | 1 % | -29 |  |
| The Hoardmonger | Paladin-Holy | Halazzi's Rite | 31 % | 2 % | -29 |  |
| The Hoardmonger | Shaman-Elemental | Call of the Ancestors | 73 % | 100 % | +27 |  |
| The Hoardmonger | DeathKnight-Blood | Sacred Weapon | 0 % | 24 % | +24 | not in these windows of the logs |
| The Hoardmonger | Shaman-Elemental | Venomcursed Ascendance | 60 % | 37 % | -23 |  |
| The Hoardmonger | DeathKnight-Blood | Death and Decay | 68 % | 91 % | +22 |  |
| The Hoardmonger | Warrior-Arms | Imminent Demise | 61 % | 84 % | +22 |  |
| The Hoardmonger | Warrior-Arms | Master of Warfare | 77 % | 99 % | +22 |  |
| The Hoardmonger | Rogue-Subtlety | Sacred Weapon | 1 % | 22 % | +21 |  |
| The Hoardmonger | Shaman-Elemental | Akil'zon's Rite | 27 % | 47 % | +20 |  |
| The Hoardmonger | Paladin-Holy | Akil'zon's Rite | 21 % | 1 % | -19 |  |
| The Hoardmonger | Shaman-Elemental | Lava Surge | 39 % | 20 % | -19 |  |
| The Hoardmonger | Warrior-Arms | Heroic Might | 66 % | 85 % | +19 |  |
| The Hoardmonger | Warrior-Arms | Avatar | 42 % | 23 % | -19 |  |
| The Hoardmonger | Warrior-Arms | Halazzi's Rite | 65 % | 47 % | -18 |  |
| The Hoardmonger | Shaman-Elemental | Venomcursed Mastery | 29 % | 47 % | +18 |  |
| The Hoardmonger | DeathKnight-Blood | Vampiric Strike | 27 % | 43 % | +16 |  |
| The Hoardmonger | Warrior-Arms | Executioner's Precision | 39 % | 55 % | +16 |  |
| The Hoardmonger | Shaman-Elemental | Nalorakk's Rite | 16 % | 0 % | -16 |  |
| The Hoardmonger | Rogue-Subtlety | Arcanoweave Insight | 93 % | 78 % | -15 |  |
| The Hoardmonger | DeathKnight-Blood | Blood-Soaked Ground | 100 % | 85 % | -15 |  |
| The Hoardmonger | DeathKnight-Blood | Sanguine Ground | 100 % | 85 % | -15 |  |
| The Hoardmonger | Shaman-Elemental | Rune of Lingering | 15 % | 0 % | -15 | not in these windows of ours |
| The Hoardmonger | Rogue-Subtlety | Masterful Ritual | 6 % | 20 % | +14 |  |
| The Hoardmonger | Shaman-Elemental | Elemental Blast: Mastery | 89 % | 75 % | -14 |  |
| The Hoardmonger | DeathKnight-Blood | Dancing Rune Weapon | 53 % | 67 % | +13 |  |
| The Hoardmonger | DeathKnight-Blood | Visceral Strength | 45 % | 32 % | -13 |  |
| The Hoardmonger | Shaman-Elemental | Wind Gust | 25 % | 14 % | -11 |  |
| The Hoardmonger | Rogue-Subtlety | Shadow Focus | 56 % | 45 % | -11 |  |
| The Hoardmonger | Rogue-Subtlety | Critical Ritual | 24 % | 13 % | -11 |  |
| The Hoardmonger | Warrior-Arms | Collateral Damage | 36 % | 25 % | -11 |  |
| The Hoardmonger | Shaman-Elemental | Flowing Elements | 24 % | 14 % | -10 |  |
| The Hoardmonger | Warrior-Arms | War Machine | 28 % | 17 % | -10 |  |
| The Hoardmonger | DeathKnight-Blood | Rune Mastery | 50 % | 61 % | +10 |  |
| The Hoardmonger | Rogue-Subtlety | Danse Macabre | 55 % | 45 % | -10 |  |
| The Hoardmonger | Rogue-Subtlety | Lingering Shadow | 84 % | 74 % | -10 |  |
| The Hoardmonger | Rogue-Subtlety | Shadow Dance | 55 % | 45 % | -10 |  |
| The Hoardmonger | Rogue-Subtlety | Silent Storm | 64 % | 74 % | +10 |  |
| walk to the valley | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| walk to the valley | Shaman-Elemental | Rune of Critical Power | 100 % | 0 % | -100 | not in these windows of ours |
| walk to the valley | Shaman-Elemental | Rune of Burning Haste | 0 % | 83 % | +83 | not in these windows of the logs |
| walk to the valley | DeathKnight-Blood | Devastating Power | 0 % | 82 % | +82 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Hasty Ritual | 100 % | 27 % | -73 |  |
| walk to the valley | DeathKnight-Blood | Crimson Scourge | 70 % | 0 % | -70 | not in these windows of ours |
| walk to the valley | Shaman-Elemental | Purging Flames | 100 % | 33 % | -67 |  |
| walk to the valley | DeathKnight-Blood | Boiling Point | 70 % | 6 % | -64 |  |
| walk to the valley | Rogue-Subtlety | Cold Blood | 0 % | 64 % | +64 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Critical Ritual | 100 % | 36 % | -64 |  |
| walk to the valley | Rogue-Subtlety | Venomcursed Haste | 100 % | 36 % | -64 |  |
| walk to the valley | Shaman-Elemental | Master of the Elements | 0 % | 58 % | +58 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Versatile Ritual | 0 % | 55 % | +55 | not in these windows of the logs |
| walk to the valley | DeathKnight-Blood | Blood-Soaked Ground | 100 % | 47 % | -53 |  |
| walk to the valley | DeathKnight-Blood | Bloodied Blade | 0 % | 53 % | +53 | not in these windows of the logs |
| walk to the valley | DeathKnight-Blood | Sanguine Ground | 100 % | 47 % | -53 |  |
| walk to the valley | DeathKnight-Blood | Death and Decay | 0 % | 47 % | +47 | not in these windows of the logs |
| walk to the valley | DeathKnight-Blood | Venomcursed Critical Strike | 0 % | 47 % | +47 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Arcanoweave Insight | 100 % | 55 % | -45 |  |
| walk to the valley | Rogue-Subtlety | Venomcursed Ascendance | 0 % | 45 % | +45 | not in these windows of the logs |
| walk to the valley | Shaman-Elemental | Venomcursed Ascendance | 0 % | 42 % | +42 | not in these windows of the logs |
| walk to the valley | Shaman-Elemental | Venomcursed Mastery | 0 % | 42 % | +42 | not in these windows of the logs |
| walk to the valley | Shaman-Elemental | Elemental Blast: Critical Strike | 100 % | 58 % | -42 |  |
| walk to the valley | Shaman-Elemental | Soul Fang Alacrity | 100 % | 58 % | -42 |  |
| walk to the valley | DeathKnight-Blood | Rune Mastery | 70 % | 35 % | -35 |  |
| walk to the valley | Shaman-Elemental | Akil'zon's Rite | 100 % | 67 % | -33 |  |
| walk to the valley | Shaman-Elemental | Elemental Blast: Mastery | 100 % | 67 % | -33 |  |
| walk to the valley | DeathKnight-Blood | Rune of Critical Power | 70 % | 100 % | +30 |  |
| walk to the valley | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 29 % | +29 | not in these windows of the logs |
| walk to the valley | DeathKnight-Blood | Hemostasis | 70 % | 41 % | -29 |  |
| walk to the valley | Rogue-Subtlety | Akil'zon's Rite | 0 % | 27 % | +27 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Ancient Arts | 0 % | 27 % | +27 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Escalating Blade | 100 % | 73 % | -27 |  |
| walk to the valley | Shaman-Elemental | Arcanoweave Insight | 100 % | 75 % | -25 |  |
| walk to the valley | Shaman-Elemental | Elemental Blast: Haste | 100 % | 75 % | -25 |  |
| walk to the valley | Shaman-Elemental | Sacred Weapon | 0 % | 25 % | +25 | not in these windows of the logs |
| walk to the valley | DeathKnight-Blood | Tricks of the Trade | 30 % | 6 % | -24 |  |
| walk to the valley | DeathKnight-Blood | Dance of Midnight | 30 % | 12 % | -18 |  |
| walk to the valley | Rogue-Subtlety | Danse Macabre | 0 % | 18 % | +18 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Lesser Weapon | 0 % | 18 % | +18 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Masterful Ritual | 0 % | 18 % | +18 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Nalorakk's Rite | 0 % | 18 % | +18 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Sacred Weapon | 0 % | 18 % | +18 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Shadow Dance | 0 % | 18 % | +18 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Shadow Focus | 0 % | 18 % | +18 | not in these windows of the logs |
| walk to the valley | Rogue-Subtlety | Lingering Shadow | 100 % | 82 % | -18 |  |
| walk to the valley | DeathKnight-Blood | Coagulopathy | 70 % | 53 % | -17 |  |
| walk to the valley | DeathKnight-Blood | Icy Talons | 70 % | 53 % | -17 |  |
| walk to the valley | Shaman-Elemental | Jan'alai's Rite | 0 % | 17 % | +17 | not in these windows of the logs |
| walk to the valley | DeathKnight-Blood | Lesser Weapon | 0 % | 12 % | +12 | not in these windows of the logs |
| walk to the valley | DeathKnight-Blood | Sacred Weapon | 0 % | 12 % | +12 | not in these windows of the logs |
| walk to the valley | DeathKnight-Blood | Visceral Strength | 0 % | 12 % | +12 | not in these windows of the logs |
| valley | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| valley | Warrior-Arms | Void-Touched | 0 % | 100 % | +100 | not in these windows of the logs |
| valley | DeathKnight-Blood | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| valley | Warrior-Arms | Devastating Power | 0 % | 99 % | +99 | not in these windows of the logs |
| valley | Shaman-Elemental | Rune of Burning Haste | 0 % | 93 % | +93 | not in these windows of the logs |
| valley | Shaman-Elemental | Rune of Critical Power | 91 % | 0 % | -91 | not in these windows of ours |
| valley | Paladin-Holy | Rune of Masterful Cunning | 82 % | 0 % | -82 | not in these windows of ours |
| valley | Rogue-Subtlety | Halazzi's Rite | 77 % | 6 % | -71 |  |
| valley | Rogue-Subtlety | Akil'zon's Rite | 0 % | 60 % | +60 | not in these windows of the logs |
| valley | Paladin-Holy | Jan'alai's Rite | 0 % | 59 % | +59 | not in these windows of the logs |
| valley | Rogue-Subtlety | Arcanoweave Insight | 28 % | 81 % | +53 |  |
| valley | DeathKnight-Blood | Bloodied Blade | 40 % | 85 % | +44 |  |
| valley | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 44 % | +44 | not in these windows of the logs |
| valley | DeathKnight-Blood | Arcanoweave Insight | 40 % | 81 % | +41 |  |
| valley | Warrior-Arms | Halazzi's Rite | 26 % | 65 % | +39 |  |
| valley | Rogue-Subtlety | Rune of Lingering | 38 % | 0 % | -38 | not in these windows of ours |
| valley | Paladin-Holy | Nalorakk's Rite | 46 % | 8 % | -38 |  |
| valley | DeathKnight-Blood | Visceral Strength | 67 % | 32 % | -36 |  |
| valley | Warrior-Arms | Jan'alai's Rite | 40 % | 7 % | -33 |  |
| valley | Warrior-Arms | Sacred Weapon | 0 % | 33 % | +33 | not in these windows of the logs |
| valley | Rogue-Subtlety | Venomcursed Ascendance | 16 % | 48 % | +32 |  |
| valley | Shaman-Elemental | Venomcursed Ascendance | 82 % | 51 % | -30 |  |
| valley | Shaman-Elemental | damage potion | 0 % | 30 % | +30 | not in these windows of the logs |
| valley | Paladin-Holy | Masterwork: Weapon | 82 % | 52 % | -29 |  |
| valley | Shaman-Elemental | Purging Flames | 29 % | 57 % | +28 |  |
| valley | Paladin-Holy | Venomcursed Critical Strike | 18 % | 46 % | +28 |  |
| valley | Rogue-Subtlety | Masterful Ritual | 0 % | 27 % | +27 | not in these windows of the logs |
| valley | DeathKnight-Blood | Blood-Soaked Ground | 100 % | 73 % | -27 |  |
| valley | DeathKnight-Blood | Sanguine Ground | 100 % | 73 % | -27 |  |
| valley | Rogue-Subtlety | Venomcursed Haste | 16 % | 42 % | +26 |  |
| valley | Shaman-Elemental | Sacred Weapon | 51 % | 26 % | -25 |  |
| valley | Rogue-Subtlety | Critical Ritual | 0 % | 25 % | +25 | not in these windows of the logs |
| valley | Shaman-Elemental | Soul Fang Alacrity | 30 % | 54 % | +24 |  |
| valley | DeathKnight-Blood | Rune Mastery | 78 % | 55 % | -23 |  |
| valley | Warrior-Arms | Arcanoweave Insight | 65 % | 87 % | +22 |  |
| valley | DeathKnight-Blood | Sacred Weapon | 0 % | 22 % | +22 | not in these windows of the logs |
| valley | Shaman-Elemental | Akil'zon's Rite | 20 % | 41 % | +21 |  |
| valley | Shaman-Elemental | Halazzi's Rite | 38 % | 17 % | -20 |  |
| valley | Rogue-Subtlety | Sacred Weapon | 52 % | 32 % | -20 |  |
| valley | Shaman-Elemental | Call of the Ancestors | 80 % | 100 % | +20 |  |
| valley | Rogue-Subtlety | Nalorakk's Rite | 19 % | 0 % | -19 | not in these windows of ours |
| valley | Paladin-Holy | Sacred Weapon | 100 % | 82 % | -18 |  |
| valley | DeathKnight-Blood | Venomcursed Critical Strike | 27 % | 45 % | +18 |  |
| valley | Warrior-Arms | Sudden Death | 65 % | 48 % | -17 |  |
| valley | Warrior-Arms | Venomcursed Critical Strike | 33 % | 50 % | +17 |  |
| valley | Warrior-Arms | Akil'zon's Rite | 18 % | 1 % | -16 |  |
| valley | Paladin-Holy | Divine Guidance | 65 % | 81 % | +16 |  |
| valley | Warrior-Arms | War Machine | 58 % | 41 % | -16 |  |
| valley | Warrior-Arms | Winding Up | 75 % | 59 % | -16 |  |
| valley | Warrior-Arms | Opportunist | 55 % | 40 % | -15 |  |
| valley | Warrior-Arms | Tactician | 42 % | 28 % | -15 |  |
| valley | Shaman-Elemental | Arcanoweave Insight | 66 % | 80 % | +14 |  |
| valley | DeathKnight-Blood | Crimson Scourge | 20 % | 6 % | -14 |  |
| valley | Rogue-Subtlety | Silent Storm | 19 % | 33 % | +14 |  |
| valley | Rogue-Subtlety | damage potion | 0 % | 14 % | +14 | not in these windows of the logs |
| valley | Rogue-Subtlety | Find Weakness | 100 % | 87 % | -13 |  |
| valley | Shaman-Elemental | Elemental Blast: Mastery | 32 % | 44 % | +12 |  |
| valley | Rogue-Subtlety | Lingering Shadow | 71 % | 59 % | -12 |  |
| valley | Warrior-Arms | Collateral Damage | 92 % | 80 % | -12 |  |
| valley | DeathKnight-Blood | Relentless Rider's Strength | 37 % | 25 % | -12 |  |
| valley | Warrior-Arms | Master of Warfare | 92 % | 80 % | -12 |  |
| valley | Rogue-Subtlety | Cold Blood | 80 % | 68 % | -12 |  |
| valley | Rogue-Subtlety | Versatile Ritual | 20 % | 9 % | -11 |  |
| valley | Shaman-Elemental | Elemental Blast: Critical Strike | 60 % | 49 % | -11 |  |
| valley | DeathKnight-Blood | Hemostasis | 63 % | 74 % | +11 |  |
| valley | Warrior-Arms | Rune of Lingering | 11 % | 0 % | -11 | not in these windows of ours |
| valley | Warrior-Arms | Executioner | 96 % | 86 % | -10 |  |
| snow field | DeathKnight-Blood | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| snow field | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| snow field | Warrior-Arms | Void-Touched | 0 % | 100 % | +100 | not in these windows of the logs |
| snow field | Warrior-Arms | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| snow field | Shaman-Elemental | Rune of Burning Haste | 0 % | 94 % | +94 | not in these windows of the logs |
| snow field | Paladin-Holy | Rune of Masterful Cunning | 90 % | 0 % | -90 | not in these windows of ours |
| snow field | Shaman-Elemental | Rune of Critical Power | 84 % | 0 % | -84 | not in these windows of ours |
| snow field | DeathKnight-Blood | Bloodied Blade | 40 % | 95 % | +55 |  |
| snow field | Rogue-Subtlety | Rune of Lingering | 51 % | 0 % | -51 | not in these windows of ours |
| snow field | Paladin-Holy | Jan'alai's Rite | 12 % | 62 % | +50 |  |
| snow field | Shaman-Elemental | Call of the Ancestors | 57 % | 100 % | +43 |  |
| snow field | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 38 % | +38 | not in these windows of the logs |
| snow field | Paladin-Holy | Lustrous Gleam | 35 % | 0 % | -35 | not in these windows of ours |
| snow field | Warrior-Arms | Winding Up | 90 % | 60 % | -30 |  |
| snow field | Paladin-Holy | Akil'zon's Rite | 30 % | 0 % | -30 | not in these windows of ours |
| snow field | DeathKnight-Blood | Blood-Soaked Ground | 100 % | 72 % | -28 |  |
| snow field | DeathKnight-Blood | Sanguine Ground | 100 % | 72 % | -28 |  |
| snow field | Warrior-Arms | Executioner's Precision | 45 % | 72 % | +28 |  |
| snow field | Paladin-Holy | Masterwork: Weapon | 60 % | 33 % | -28 |  |
| snow field | Warrior-Arms | Arcanoweave Insight | 57 % | 82 % | +25 |  |
| snow field | Shaman-Elemental | Lesser Weapon | 29 % | 6 % | -23 |  |
| snow field | Warrior-Arms | Sacred Weapon | 0 % | 22 % | +22 | not in these windows of the logs |
| snow field | Rogue-Subtlety | Critical Ritual | 0 % | 22 % | +22 | not in these windows of the logs |
| snow field | Shaman-Elemental | Elemental Blast: Haste | 22 % | 44 % | +22 |  |
| snow field | Shaman-Elemental | Purging Flames | 37 % | 59 % | +21 |  |
| snow field | Shaman-Elemental | Akil'zon's Rite | 28 % | 49 % | +21 |  |
| snow field | DeathKnight-Blood | Death and Decay | 63 % | 83 % | +19 |  |
| snow field | Shaman-Elemental | Rune of Lingering | 19 % | 0 % | -19 | not in these windows of ours |
| snow field | Rogue-Subtlety | Akil'zon's Rite | 31 % | 51 % | +19 |  |
| snow field | Shaman-Elemental | Elemental Blast: Critical Strike | 25 % | 43 % | +18 |  |
| snow field | Warrior-Arms | Halazzi's Rite | 36 % | 53 % | +17 |  |
| snow field | Rogue-Subtlety | Hasty Ritual | 0 % | 17 % | +17 | not in these windows of the logs |
| snow field | Warrior-Arms | Opportunist | 58 % | 41 % | -17 |  |
| snow field | Paladin-Holy | Warding Incense | 100 % | 83 % | -17 |  |
| snow field | DeathKnight-Blood | Hemostasis | 52 % | 69 % | +17 |  |
| snow field | Shaman-Elemental | Halazzi's Rite | 2 % | 18 % | +16 |  |
| snow field | Rogue-Subtlety | Cold Blood | 82 % | 66 % | -16 |  |
| snow field | Rogue-Subtlety | Ancient Arts | 81 % | 65 % | -16 |  |
| snow field | Shaman-Elemental | Nalorakk's Rite | 17 % | 1 % | -16 |  |
| snow field | Rogue-Subtlety | Versatile Ritual | 31 % | 17 % | -15 |  |
| snow field | Rogue-Subtlety | Warding Incense | 100 % | 85 % | -15 |  |
| snow field | Shaman-Elemental | Warding Incense | 100 % | 86 % | -14 |  |
| snow field | Warrior-Arms | Warding Incense | 100 % | 86 % | -14 |  |
| snow field | DeathKnight-Blood | Warding Incense | 100 % | 86 % | -14 |  |
| snow field | Rogue-Subtlety | Venomcursed Haste | 51 % | 37 % | -14 |  |
| snow field | Rogue-Subtlety | Escalating Blade | 97 % | 83 % | -13 |  |
| snow field | Warrior-Arms | Lesser Weapon | 17 % | 5 % | -12 |  |
| snow field | Warrior-Arms | Collateral Damage | 93 % | 81 % | -12 |  |
| snow field | Warrior-Arms | Tactician | 40 % | 29 % | -12 |  |
| snow field | Warrior-Arms | Jan'alai's Rite | 0 % | 11 % | +11 | not in these windows of the logs |
| snow field | Paladin-Holy | Nalorakk's Rite | 10 % | 0 % | -10 | not in these windows of ours |
| snow field | Shaman-Elemental | Elemental Blast: Mastery | 31 % | 42 % | +10 |  |
| snow field | Shaman-Elemental | Sacred Weapon | 44 % | 34 % | -10 |  |
| snow field | Shaman-Elemental | Stormkeeper | 1 % | 11 % | +10 |  |
| ridge | DeathKnight-Blood | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| ridge | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| ridge | Warrior-Arms | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| ridge | Warrior-Arms | Void-Touched | 0 % | 100 % | +100 | not in these windows of the logs |
| ridge | Paladin-Holy | Rune of Masterful Cunning | 97 % | 0 % | -97 | not in these windows of ours |
| ridge | Shaman-Elemental | Rune of Burning Haste | 0 % | 93 % | +93 | not in these windows of the logs |
| ridge | Shaman-Elemental | Rune of Critical Power | 89 % | 0 % | -89 | not in these windows of ours |
| ridge | DeathKnight-Blood | Bloodied Blade | 21 % | 92 % | +71 |  |
| ridge | Rogue-Subtlety | Warding Incense | 100 % | 30 % | -70 |  |
| ridge | Shaman-Elemental | Warding Incense | 100 % | 30 % | -70 |  |
| ridge | Warrior-Arms | Warding Incense | 100 % | 30 % | -70 |  |
| ridge | DeathKnight-Blood | Warding Incense | 100 % | 30 % | -70 |  |
| ridge | Paladin-Holy | Warding Incense | 100 % | 31 % | -69 |  |
| ridge | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 45 % | +45 | not in these windows of the logs |
| ridge | Rogue-Subtlety | Halazzi's Rite | 53 % | 13 % | -40 |  |
| ridge | DeathKnight-Blood | Arcanoweave Insight | 43 % | 80 % | +37 |  |
| ridge | Rogue-Subtlety | Sacred Weapon | 0 % | 35 % | +35 | not in these windows of the logs |
| ridge | Shaman-Elemental | Sacred Weapon | 0 % | 34 % | +34 | not in these windows of the logs |
| ridge | Shaman-Elemental | Call of the Ancestors | 66 % | 100 % | +34 |  |
| ridge | Warrior-Arms | Venomcursed Critical Strike | 75 % | 45 % | -30 |  |
| ridge | Paladin-Holy | Divine Guidance | 51 % | 81 % | +30 |  |
| ridge | DeathKnight-Blood | Sacred Weapon | 42 % | 14 % | -28 |  |
| ridge | Paladin-Holy | Jan'alai's Rite | 22 % | 49 % | +27 |  |
| ridge | Warrior-Arms | Sacred Weapon | 51 % | 25 % | -26 |  |
| ridge | Shaman-Elemental | Purging Flames | 29 % | 54 % | +26 |  |
| ridge | Rogue-Subtlety | Venomcursed Haste | 18 % | 44 % | +25 |  |
| ridge | Warrior-Arms | Halazzi's Rite | 82 % | 57 % | -25 |  |
| ridge | Rogue-Subtlety | Rune of Lingering | 25 % | 0 % | -25 | not in these windows of ours |
| ridge | Rogue-Subtlety | Silent Storm | 15 % | 38 % | +23 |  |
| ridge | Rogue-Subtlety | Akil'zon's Rite | 21 % | 43 % | +22 |  |
| ridge | DeathKnight-Blood | Vampiric Strike | 15 % | 36 % | +21 |  |
| ridge | Rogue-Subtlety | Masterful Ritual | 0 % | 21 % | +21 | not in these windows of the logs |
| ridge | Shaman-Elemental | Venomcursed Mastery | 16 % | 37 % | +21 |  |
| ridge | Shaman-Elemental | Venomcursed Ascendance | 16 % | 36 % | +20 |  |
| ridge | DeathKnight-Blood | Boiling Point | 75 % | 55 % | -20 |  |
| ridge | Rogue-Subtlety | Versatile Ritual | 38 % | 18 % | -19 |  |
| ridge | Rogue-Subtlety | Nalorakk's Rite | 21 % | 2 % | -19 |  |
| ridge | DeathKnight-Blood | Dancing Rune Weapon | 45 % | 64 % | +19 |  |
| ridge | Shaman-Elemental | Akil'zon's Rite | 28 % | 46 % | +18 |  |
| ridge | Rogue-Subtlety | Lesser Weapon | 24 % | 5 % | -18 |  |
| ridge | Warrior-Arms | Sudden Death | 34 % | 52 % | +18 |  |
| ridge | DeathKnight-Blood | Death and Decay | 71 % | 89 % | +18 |  |
| ridge | DeathKnight-Blood | Crimson Scourge | 23 % | 5 % | -18 |  |
| ridge | Warrior-Arms | Akil'zon's Rite | 20 % | 3 % | -17 |  |
| ridge | Paladin-Holy | Akil'zon's Rite | 19 % | 2 % | -16 |  |
| ridge | Rogue-Subtlety | Cold Blood | 85 % | 68 % | -16 |  |
| ridge | Paladin-Holy | Awakening | 35 % | 19 % | -16 |  |
| ridge | Rogue-Subtlety | Shadow Focus | 53 % | 37 % | -16 |  |
| ridge | Shaman-Elemental | Lesser Weapon | 21 % | 6 % | -16 |  |
| ridge | Shaman-Elemental | Elemental Blast: Haste | 54 % | 38 % | -15 |  |
| ridge | Rogue-Subtlety | Shadow Dance | 51 % | 36 % | -15 |  |
| ridge | Paladin-Holy | Divine Purpose | 39 % | 25 % | -14 |  |
| ridge | Shaman-Elemental | Elemental Blast: Mastery | 49 % | 35 % | -14 |  |
| ridge | Shaman-Elemental | Elemental Blast: Critical Strike | 25 % | 39 % | +14 |  |
| ridge | DeathKnight-Blood | Rune Mastery | 43 % | 56 % | +13 |  |
| ridge | DeathKnight-Blood | Blood-Soaked Ground | 100 % | 87 % | -13 |  |
| ridge | DeathKnight-Blood | Sanguine Ground | 100 % | 87 % | -13 |  |
| ridge | Shaman-Elemental | Nalorakk's Rite | 15 % | 2 % | -13 |  |
| ridge | DeathKnight-Blood | Essence of the Blood Queen | 100 % | 87 % | -13 |  |
| ridge | Paladin-Holy | Halazzi's Rite | 20 % | 7 % | -13 |  |
| ridge | Warrior-Arms | Opportunist | 60 % | 47 % | -13 |  |
| ridge | Shaman-Elemental | Halazzi's Rite | 24 % | 11 % | -13 |  |
| ridge | Rogue-Subtlety | Danse Macabre | 49 % | 36 % | -12 |  |
| ridge | Rogue-Subtlety | damage potion | 42 % | 29 % | -12 |  |
| ridge | Paladin-Holy | Rune of Lingering | 12 % | 0 % | -12 | not in these windows of ours |
| ridge | Rogue-Subtlety | Lingering Shadow | 64 % | 52 % | -12 |  |
| ridge | Shaman-Elemental | Rune of Lingering | 11 % | 0 % | -11 | not in these windows of ours |
| ridge | DeathKnight-Blood | Venomcursed Critical Strike | 37 % | 48 % | +11 |  |
| ridge | Paladin-Holy | Masterwork: Weapon | 70 % | 59 % | -11 |  |
| ridge | Shaman-Elemental | Lava Surge | 59 % | 49 % | -10 |  |
| Sentinel of Winter | DeathKnight-Blood | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| Sentinel of Winter | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| Sentinel of Winter | Warrior-Arms | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| Sentinel of Winter | Warrior-Arms | Void-Touched | 0 % | 100 % | +100 | not in these windows of the logs |
| Sentinel of Winter | Shaman-Elemental | Rune of Burning Haste | 0 % | 93 % | +93 | not in these windows of the logs |
| Sentinel of Winter | Paladin-Holy | Rune of Masterful Cunning | 85 % | 0 % | -85 | not in these windows of ours |
| Sentinel of Winter | Shaman-Elemental | Rune of Critical Power | 84 % | 0 % | -84 | not in these windows of ours |
| Sentinel of Winter | Rogue-Subtlety | Warding Incense | 100 % | 28 % | -72 |  |
| Sentinel of Winter | Paladin-Holy | Warding Incense | 100 % | 29 % | -71 |  |
| Sentinel of Winter | Warrior-Arms | Warding Incense | 100 % | 29 % | -71 |  |
| Sentinel of Winter | DeathKnight-Blood | Warding Incense | 100 % | 29 % | -71 |  |
| Sentinel of Winter | Shaman-Elemental | Warding Incense | 100 % | 29 % | -71 |  |
| Sentinel of Winter | DeathKnight-Blood | Bloodied Blade | 24 % | 88 % | +65 |  |
| Sentinel of Winter | Paladin-Holy | Arcanoweave Insight | 36 % | 82 % | +46 |  |
| Sentinel of Winter | Paladin-Holy | Jan'alai's Rite | 15 % | 59 % | +44 |  |
| Sentinel of Winter | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 41 % | +41 | not in these windows of the logs |
| Sentinel of Winter | DeathKnight-Blood | Arcanoweave Insight | 47 % | 82 % | +36 |  |
| Sentinel of Winter | Paladin-Holy | Nalorakk's Rite | 41 % | 5 % | -36 |  |
| Sentinel of Winter | Warrior-Arms | Arcanoweave Insight | 51 % | 84 % | +33 |  |
| Sentinel of Winter | DeathKnight-Blood | Death and Decay | 65 % | 97 % | +31 |  |
| Sentinel of Winter | Rogue-Subtlety | Rune of Lingering | 29 % | 0 % | -29 | not in these windows of ours |
| Sentinel of Winter | Warrior-Arms | Venomcursed Ascendance | 13 % | 41 % | +28 |  |
| Sentinel of Winter | Shaman-Elemental | Purging Flames | 32 % | 59 % | +27 |  |
| Sentinel of Winter | Shaman-Elemental | Soul Fang Alacrity | 82 % | 55 % | -27 |  |
| Sentinel of Winter | Shaman-Elemental | Sacred Weapon | 0 % | 27 % | +27 | not in these windows of the logs |
| Sentinel of Winter | DeathKnight-Blood | Lustrous Gleam | 0 % | 27 % | +27 | not in these windows of the logs |
| Sentinel of Winter | DeathKnight-Blood | damage potion | 0 % | 27 % | +27 | not in these windows of the logs |
| Sentinel of Winter | DeathKnight-Blood | Crimson Scourge | 30 % | 3 % | -26 |  |
| Sentinel of Winter | Shaman-Elemental | Call of the Ancestors | 75 % | 100 % | +25 |  |
| Sentinel of Winter | Rogue-Subtlety | Arcanoweave Insight | 64 % | 89 % | +24 |  |
| Sentinel of Winter | DeathKnight-Blood | Vampiric Strike | 16 % | 40 % | +24 |  |
| Sentinel of Winter | Paladin-Holy | Venomcursed Ascendance | 60 % | 37 % | -23 |  |
| Sentinel of Winter | Shaman-Elemental | Elemental Blast: Mastery | 94 % | 73 % | -21 |  |
| Sentinel of Winter | Shaman-Elemental | Akil'zon's Rite | 27 % | 47 % | +20 |  |
| Sentinel of Winter | DeathKnight-Blood | Hemostasis | 49 % | 69 % | +20 |  |
| Sentinel of Winter | DeathKnight-Blood | Sacred Weapon | 41 % | 22 % | -19 |  |
| Sentinel of Winter | Rogue-Subtlety | Hasty Ritual | 11 % | 29 % | +18 |  |
| Sentinel of Winter | DeathKnight-Blood | Dance of Midnight | 73 % | 55 % | -18 |  |
| Sentinel of Winter | DeathKnight-Blood | Rune Mastery | 74 % | 56 % | -18 |  |
| Sentinel of Winter | Warrior-Arms | Heroic Might | 65 % | 82 % | +17 |  |
| Sentinel of Winter | Shaman-Elemental | Elemental Blast: Critical Strike | 87 % | 70 % | -17 |  |
| Sentinel of Winter | DeathKnight-Blood | Visceral Strength | 50 % | 33 % | -16 |  |
| Sentinel of Winter | Shaman-Elemental | Halazzi's Rite | 0 % | 16 % | +16 | not in these windows of the logs |
| Sentinel of Winter | Paladin-Holy | Akil'zon's Rite | 15 % | 0 % | -15 | not in these windows of ours |
| Sentinel of Winter | Shaman-Elemental | Nalorakk's Rite | 16 % | 1 % | -15 |  |
| Sentinel of Winter | Warrior-Arms | Avatar | 41 % | 26 % | -15 |  |
| Sentinel of Winter | Shaman-Elemental | Venomcursed Mastery | 25 % | 39 % | +14 |  |
| Sentinel of Winter | Warrior-Arms | Imminent Demise | 72 % | 86 % | +14 |  |
| Sentinel of Winter | Shaman-Elemental | Elemental Blast: Haste | 88 % | 75 % | -13 |  |
| Sentinel of Winter | Rogue-Subtlety | Cold Blood | 76 % | 64 % | -12 |  |
| Sentinel of Winter | Paladin-Holy | Venomcursed Critical Strike | 58 % | 47 % | -12 |  |
| Sentinel of Winter | Paladin-Holy | Masterwork: Weapon | 55 % | 44 % | -11 |  |
| Sentinel of Winter | Rogue-Subtlety | Lesser Weapon | 16 % | 5 % | -11 |  |
| Sentinel of Winter | Paladin-Holy | Halazzi's Rite | 16 % | 5 % | -11 |  |
| Sentinel of Winter | Warrior-Arms | Winding Up | 83 % | 73 % | -10 |  |
| walk to the stairs | DeathKnight-Blood | Crimson Scourge | 100 % | 0 % | -100 | not in these windows of ours |
| walk to the stairs | Warrior-Arms | Collateral Damage | 100 % | 0 % | -100 | not in these windows of ours |
| walk to the stairs | Warrior-Arms | Void-Touched | 0 % | 100 % | +100 | not in these windows of the logs |
| walk to the stairs | Warrior-Arms | Devastating Power | 0 % | 97 % | +97 | not in these windows of the logs |
| walk to the stairs | Warrior-Arms | Warding Incense | 100 % | 3 % | -97 |  |
| walk to the stairs | DeathKnight-Blood | Warding Incense | 100 % | 5 % | -95 |  |
| walk to the stairs | DeathKnight-Blood | Devastating Power | 0 % | 89 % | +89 | not in these windows of the logs |
| walk to the stairs | Warrior-Arms | Bladestorm | 100 % | 13 % | -87 |  |
| walk to the stairs | DeathKnight-Blood | Boiling Point | 100 % | 16 % | -84 |  |
| walk to the stairs | DeathKnight-Blood | Vampiric Strike | 100 % | 16 % | -84 |  |
| walk to the stairs | DeathKnight-Blood | Rune Mastery | 100 % | 21 % | -79 |  |
| walk to the stairs | Warrior-Arms | Halazzi's Rite | 0 % | 74 % | +74 | not in these windows of the logs |
| walk to the stairs | DeathKnight-Blood | Dance of Midnight | 100 % | 26 % | -74 |  |
| walk to the stairs | DeathKnight-Blood | Dancing Rune Weapon | 100 % | 26 % | -74 |  |
| walk to the stairs | Warrior-Arms | Heroic Might | 100 % | 32 % | -68 |  |
| walk to the stairs | Warrior-Arms | Wild Strikes | 100 % | 32 % | -68 |  |
| walk to the stairs | Warrior-Arms | Winding Up | 100 % | 32 % | -68 |  |
| walk to the stairs | Warrior-Arms | Opportunist | 100 % | 35 % | -65 |  |
| walk to the stairs | DeathKnight-Blood | Blood-Soaked Ground | 100 % | 37 % | -63 |  |
| walk to the stairs | DeathKnight-Blood | Sanguine Ground | 100 % | 37 % | -63 |  |
| walk to the stairs | Warrior-Arms | Imminent Demise | 0 % | 61 % | +61 | not in these windows of the logs |
| walk to the stairs | Warrior-Arms | Executioner | 100 % | 42 % | -58 |  |
| walk to the stairs | Warrior-Arms | Master of Warfare | 100 % | 42 % | -58 |  |
| walk to the stairs | Warrior-Arms | Sweeping Strikes | 100 % | 42 % | -58 |  |
| walk to the stairs | DeathKnight-Blood | Coagulopathy | 100 % | 42 % | -58 |  |
| walk to the stairs | DeathKnight-Blood | Essence of the Blood Queen | 100 % | 42 % | -58 |  |
| walk to the stairs | DeathKnight-Blood | Icy Talons | 100 % | 42 % | -58 |  |
| walk to the stairs | DeathKnight-Blood | Hemostasis | 0 % | 53 % | +53 | not in these windows of the logs |
| walk to the stairs | Warrior-Arms | Venomcursed Ascendance | 0 % | 48 % | +48 | not in these windows of the logs |
| walk to the stairs | Warrior-Arms | Venomcursed Critical Strike | 0 % | 45 % | +45 | not in these windows of the logs |
| walk to the stairs | DeathKnight-Blood | Bloodied Blade | 0 % | 42 % | +42 | not in these windows of the logs |
| walk to the stairs | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 42 % | +42 | not in these windows of the logs |
| walk to the stairs | DeathKnight-Blood | Venomcursed Critical Strike | 100 % | 58 % | -42 |  |
| walk to the stairs | Warrior-Arms | Sudden Death | 0 % | 39 % | +39 | not in these windows of the logs |
| walk to the stairs | DeathKnight-Blood | Death and Decay | 0 % | 37 % | +37 | not in these windows of the logs |
| walk to the stairs | DeathKnight-Blood | Devoured Strength | 0 % | 32 % | +32 | not in these windows of the logs |
| walk to the stairs | DeathKnight-Blood | Voracious Heart of Ula'tek | 0 % | 32 % | +32 | not in these windows of the logs |
| walk to the stairs | Warrior-Arms | Avatar | 0 % | 29 % | +29 | not in these windows of the logs |
| walk to the stairs | Warrior-Arms | Rune of Burning Haste | 100 % | 71 % | -29 |  |
| walk to the stairs | DeathKnight-Blood | Arcanoweave Insight | 100 % | 74 % | -26 |  |
| walk to the stairs | Warrior-Arms | Tactician | 0 % | 23 % | +23 | not in these windows of the logs |
| walk to the stairs | DeathKnight-Blood | Relentless Rider's Strength | 0 % | 21 % | +21 | not in these windows of the logs |
| walk to the stairs | DeathKnight-Blood | Visceral Strength | 0 % | 21 % | +21 | not in these windows of the logs |
| walk to the stairs | Warrior-Arms | Arcanoweave Insight | 100 % | 81 % | -19 |  |
| walk to the stairs | Warrior-Arms | Executioner's Precision | 0 % | 19 % | +19 | not in these windows of the logs |
| walk to the stairs | Warrior-Arms | Violent Euphoria | 0 % | 16 % | +16 | not in these windows of the logs |
| walk to the stairs | DeathKnight-Blood | Sacred Weapon | 0 % | 11 % | +11 | not in these windows of the logs |
| stairs and causeway | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| stairs and causeway | Warrior-Arms | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| stairs and causeway | Warrior-Arms | Void-Touched | 0 % | 100 % | +100 | not in these windows of the logs |
| stairs and causeway | DeathKnight-Blood | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| stairs and causeway | Shaman-Elemental | Rune of Burning Haste | 0 % | 92 % | +92 | not in these windows of the logs |
| stairs and causeway | Paladin-Holy | Rune of Masterful Cunning | 91 % | 0 % | -91 | not in these windows of ours |
| stairs and causeway | Shaman-Elemental | Rune of Critical Power | 86 % | 0 % | -86 | not in these windows of ours |
| stairs and causeway | Paladin-Holy | damage potion | 0 % | 55 % | +55 | not in these windows of the logs |
| stairs and causeway | DeathKnight-Blood | Bloodied Blade | 36 % | 88 % | +53 |  |
| stairs and causeway | Warrior-Arms | Lustrous Gleam | 0 % | 52 % | +52 | not in these windows of the logs |
| stairs and causeway | Warrior-Arms | damage potion | 0 % | 52 % | +52 | not in these windows of the logs |
| stairs and causeway | DeathKnight-Blood | Lustrous Gleam | 0 % | 49 % | +49 | not in these windows of the logs |
| stairs and causeway | DeathKnight-Blood | damage potion | 0 % | 49 % | +49 | not in these windows of the logs |
| stairs and causeway | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 46 % | +46 | not in these windows of the logs |
| stairs and causeway | Warrior-Arms | Sacred Weapon | 0 % | 45 % | +45 | not in these windows of the logs |
| stairs and causeway | Shaman-Elemental | Call of the Ancestors | 56 % | 100 % | +44 |  |
| stairs and causeway | Rogue-Subtlety | Venomcursed Ascendance | 80 % | 37 % | -43 |  |
| stairs and causeway | Shaman-Elemental | damage potion | 42 % | 0 % | -42 | not in these windows of ours |
| stairs and causeway | Paladin-Holy | Jan'alai's Rite | 18 % | 60 % | +41 |  |
| stairs and causeway | Rogue-Subtlety | damage potion | 41 % | 0 % | -41 | not in these windows of ours |
| stairs and causeway | DeathKnight-Blood | Crimson Scourge | 41 % | 7 % | -34 |  |
| stairs and causeway | Shaman-Elemental | Lesser Weapon | 36 % | 7 % | -29 |  |
| stairs and causeway | DeathKnight-Blood | Essence of the Blood Queen | 96 % | 68 % | -28 |  |
| stairs and causeway | Shaman-Elemental | Elemental Blast: Haste | 36 % | 63 % | +28 |  |
| stairs and causeway | Shaman-Elemental | Halazzi's Rite | 34 % | 7 % | -27 |  |
| stairs and causeway | Rogue-Subtlety | Venomcursed Haste | 17 % | 44 % | +27 |  |
| stairs and causeway | Rogue-Subtlety | Versatile Ritual | 0 % | 26 % | +26 | not in these windows of the logs |
| stairs and causeway | Warrior-Arms | Venomcursed Critical Strike | 28 % | 54 % | +26 |  |
| stairs and causeway | Rogue-Subtlety | Lingering Shadow | 77 % | 52 % | -26 |  |
| stairs and causeway | Shaman-Elemental | Rune of Lingering | 25 % | 0 % | -25 | not in these windows of ours |
| stairs and causeway | DeathKnight-Blood | Death and Decay | 63 % | 87 % | +24 |  |
| stairs and causeway | Warrior-Arms | Winding Up | 96 % | 73 % | -23 |  |
| stairs and causeway | Shaman-Elemental | Venomcursed Ascendance | 16 % | 39 % | +23 |  |
| stairs and causeway | DeathKnight-Blood | Hemostasis | 49 % | 71 % | +23 |  |
| stairs and causeway | DeathKnight-Blood | Dance of Midnight | 63 % | 43 % | -20 |  |
| stairs and causeway | Shaman-Elemental | Nalorakk's Rite | 22 % | 2 % | -20 |  |
| stairs and causeway | DeathKnight-Blood | Arcanoweave Insight | 97 % | 78 % | -19 |  |
| stairs and causeway | Paladin-Holy | Masterwork: Weapon | 82 % | 62 % | -19 |  |
| stairs and causeway | Shaman-Elemental | Flowing Elements | 22 % | 41 % | +19 |  |
| stairs and causeway | Paladin-Holy | Halazzi's Rite | 23 % | 5 % | -18 |  |
| stairs and causeway | Paladin-Holy | Rune of Lingering | 18 % | 0 % | -18 | not in these windows of ours |
| stairs and causeway | Warrior-Arms | Sudden Death | 32 % | 50 % | +18 |  |
| stairs and causeway | Warrior-Arms | Heroic Might | 81 % | 63 % | -18 |  |
| stairs and causeway | DeathKnight-Blood | Dancing Rune Weapon | 62 % | 44 % | -18 |  |
| stairs and causeway | Warrior-Arms | Opportunist | 36 % | 54 % | +17 |  |
| stairs and causeway | Rogue-Subtlety | Nalorakk's Rite | 17 % | 0 % | -17 | not in these windows of ours |
| stairs and causeway | Rogue-Subtlety | Silent Storm | 17 % | 34 % | +17 |  |
| stairs and causeway | Rogue-Subtlety | Hasty Ritual | 33 % | 17 % | -16 |  |
| stairs and causeway | Rogue-Subtlety | Sacred Weapon | 56 % | 40 % | -16 |  |
| stairs and causeway | DeathKnight-Blood | Gift of the San'layn | 17 % | 1 % | -16 |  |
| stairs and causeway | Rogue-Subtlety | Arcanoweave Insight | 99 % | 83 % | -16 |  |
| stairs and causeway | Paladin-Holy | Venomcursed Critical Strike | 54 % | 39 % | -15 |  |
| stairs and causeway | Shaman-Elemental | Akil'zon's Rite | 36 % | 50 % | +15 |  |
| stairs and causeway | Rogue-Subtlety | Ancient Arts | 49 % | 64 % | +14 |  |
| stairs and causeway | DeathKnight-Blood | Blood-Soaked Ground | 100 % | 86 % | -14 |  |
| stairs and causeway | DeathKnight-Blood | Sanguine Ground | 100 % | 86 % | -14 |  |
| stairs and causeway | Shaman-Elemental | Elemental Blast: Mastery | 48 % | 62 % | +14 |  |
| stairs and causeway | Shaman-Elemental | Jan'alai's Rite | 0 % | 14 % | +14 | not in these windows of the logs |
| stairs and causeway | Warrior-Arms | Master of Warfare | 97 % | 84 % | -14 |  |
| stairs and causeway | Rogue-Subtlety | Slice and Dice | 87 % | 100 % | +13 |  |
| stairs and causeway | Warrior-Arms | Lesser Weapon | 20 % | 7 % | -13 |  |
| stairs and causeway | DeathKnight-Blood | Visceral Strength | 49 % | 36 % | -12 |  |
| stairs and causeway | DeathKnight-Blood | Boiling Point | 66 % | 54 % | -12 |  |
| stairs and causeway | Shaman-Elemental | Purging Flames | 40 % | 52 % | +12 |  |
| stairs and causeway | Warrior-Arms | Avatar | 28 % | 16 % | -12 |  |
| stairs and causeway | Rogue-Subtlety | Rune of Lingering | 12 % | 0 % | -12 | not in these windows of ours |
| stairs and causeway | Shaman-Elemental | Venomcursed Mastery | 34 % | 46 % | +12 |  |
| stairs and causeway | Rogue-Subtlety | Halazzi's Rite | 21 % | 10 % | -11 |  |
| stairs and causeway | Warrior-Arms | Halazzi's Rite | 64 % | 53 % | -11 |  |
| stairs and causeway | DeathKnight-Blood | Rune of Lingering | 11 % | 0 % | -11 | not in these windows of ours |
| Loa Speaker Nanea | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| Loa Speaker Nanea | Warrior-Arms | Void-Touched | 0 % | 100 % | +100 | not in these windows of the logs |
| Loa Speaker Nanea | DeathKnight-Blood | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| Loa Speaker Nanea | Warrior-Arms | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| Loa Speaker Nanea | Shaman-Elemental | Rune of Critical Power | 93 % | 0 % | -93 | not in these windows of ours |
| Loa Speaker Nanea | Paladin-Holy | Rune of Masterful Cunning | 87 % | 0 % | -87 | not in these windows of ours |
| Loa Speaker Nanea | Shaman-Elemental | Rune of Burning Haste | 0 % | 81 % | +81 | not in these windows of the logs |
| Loa Speaker Nanea | Rogue-Subtlety | Rune of Lingering | 53 % | 0 % | -53 | not in these windows of ours |
| Loa Speaker Nanea | DeathKnight-Blood | Bloodied Blade | 8 % | 58 % | +49 |  |
| Loa Speaker Nanea | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 45 % | +45 | not in these windows of the logs |
| Loa Speaker Nanea | DeathKnight-Blood | Visceral Strength | 73 % | 28 % | -45 |  |
| Loa Speaker Nanea | Paladin-Holy | Arcanoweave Insight | 47 % | 85 % | +37 |  |
| Loa Speaker Nanea | Shaman-Elemental | Soul Fang Alacrity | 26 % | 60 % | +34 |  |
| Loa Speaker Nanea | Paladin-Holy | Jan'alai's Rite | 23 % | 57 % | +34 |  |
| Loa Speaker Nanea | Rogue-Subtlety | Halazzi's Rite | 38 % | 6 % | -32 |  |
| Loa Speaker Nanea | Rogue-Subtlety | Akil'zon's Rite | 21 % | 52 % | +30 |  |
| Loa Speaker Nanea | Rogue-Subtlety | Sacred Weapon | 0 % | 30 % | +30 | not in these windows of the logs |
| Loa Speaker Nanea | DeathKnight-Blood | Boiling Point | 54 % | 25 % | -29 |  |
| Loa Speaker Nanea | Paladin-Holy | Void-Touched | 71 % | 100 % | +29 |  |
| Loa Speaker Nanea | DeathKnight-Blood | Dance of Midnight | 72 % | 46 % | -26 |  |
| Loa Speaker Nanea | Paladin-Holy | Halazzi's Rite | 31 % | 5 % | -26 |  |
| Loa Speaker Nanea | Warrior-Arms | Rune of Lingering | 25 % | 0 % | -25 | not in these windows of ours |
| Loa Speaker Nanea | Rogue-Subtlety | Venomcursed Haste | 63 % | 39 % | -24 |  |
| Loa Speaker Nanea | Paladin-Holy | Venomcursed Critical Strike | 21 % | 44 % | +23 |  |
| Loa Speaker Nanea | Shaman-Elemental | Sacred Weapon | 0 % | 23 % | +23 | not in these windows of the logs |
| Loa Speaker Nanea | Shaman-Elemental | Call of the Ancestors | 77 % | 100 % | +23 |  |
| Loa Speaker Nanea | Paladin-Holy | Masterwork: Weapon | 50 % | 28 % | -22 |  |
| Loa Speaker Nanea | Shaman-Elemental | Rune of Lingering | 22 % | 0 % | -22 |  |
| Loa Speaker Nanea | Warrior-Arms | Avatar | 49 % | 29 % | -21 |  |
| Loa Speaker Nanea | Paladin-Holy | Divine Purpose | 47 % | 27 % | -20 |  |
| Loa Speaker Nanea | Warrior-Arms | Jan'alai's Rite | 37 % | 17 % | -20 |  |
| Loa Speaker Nanea | Shaman-Elemental | Purging Flames | 27 % | 47 % | +20 |  |
| Loa Speaker Nanea | Warrior-Arms | Halazzi's Rite | 19 % | 38 % | +19 |  |
| Loa Speaker Nanea | Rogue-Subtlety | Escalating Blade | 72 % | 91 % | +19 |  |
| Loa Speaker Nanea | DeathKnight-Blood | Sacred Weapon | 42 % | 24 % | -19 |  |
| Loa Speaker Nanea | Warrior-Arms | Akil'zon's Rite | 19 % | 1 % | -18 |  |
| Loa Speaker Nanea | Rogue-Subtlety | Masterful Ritual | 11 % | 28 % | +18 |  |
| Loa Speaker Nanea | Shaman-Elemental | Nalorakk's Rite | 17 % | 0 % | -17 | not in these windows of ours |
| Loa Speaker Nanea | DeathKnight-Blood | Rune Mastery | 67 % | 51 % | -17 |  |
| Loa Speaker Nanea | Shaman-Elemental | Arcanoweave Insight | 60 % | 77 % | +17 |  |
| Loa Speaker Nanea | Warrior-Arms | Collateral Damage | 41 % | 24 % | -16 |  |
| Loa Speaker Nanea | Paladin-Holy | Divine Guidance | 72 % | 88 % | +16 |  |
| Loa Speaker Nanea | DeathKnight-Blood | Blood-Soaked Ground | 100 % | 84 % | -16 |  |
| Loa Speaker Nanea | DeathKnight-Blood | Sanguine Ground | 100 % | 84 % | -16 |  |
| Loa Speaker Nanea | Rogue-Subtlety | Cold Blood | 67 % | 51 % | -16 |  |
| Loa Speaker Nanea | Rogue-Subtlety | Arcanoweave Insight | 72 % | 88 % | +16 |  |
| Loa Speaker Nanea | DeathKnight-Blood | Dancing Rune Weapon | 72 % | 56 % | -16 |  |
| Loa Speaker Nanea | Shaman-Elemental | Elemental Blast: Haste | 59 % | 74 % | +16 |  |
| Loa Speaker Nanea | Rogue-Subtlety | Silent Storm | 89 % | 76 % | -13 |  |
| Loa Speaker Nanea | DeathKnight-Blood | Icy Talons | 100 % | 87 % | -13 |  |
| Loa Speaker Nanea | Rogue-Subtlety | Voracious Heart of Ula'tek | 26 % | 14 % | -12 |  |
| Loa Speaker Nanea | Paladin-Holy | Akil'zon's Rite | 13 % | 1 % | -12 |  |
| Loa Speaker Nanea | Warrior-Arms | Wild Strikes | 86 % | 73 % | -12 |  |
| Loa Speaker Nanea | DeathKnight-Blood | Crimson Scourge | 14 % | 3 % | -12 |  |
| Loa Speaker Nanea | Warrior-Arms | Executioner's Precision | 51 % | 62 % | +12 |  |
| Loa Speaker Nanea | Paladin-Holy | Sacred Weapon | 68 % | 80 % | +12 |  |
| Loa Speaker Nanea | DeathKnight-Blood | Essence of the Blood Queen | 100 % | 88 % | -12 |  |
| Loa Speaker Nanea | DeathKnight-Blood | Rune of Critical Power | 100 % | 89 % | -11 |  |
| Loa Speaker Nanea | Shaman-Elemental | Wind Gust | 24 % | 13 % | -11 |  |
| Loa Speaker Nanea | Shaman-Elemental | Venomcursed Ascendance | 29 % | 40 % | +11 |  |
| Loa Speaker Nanea | Warrior-Arms | Violent Euphoria | 33 % | 22 % | -11 |  |
| Nalorakk | DeathKnight-Blood | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| Nalorakk | Paladin-Holy | Void-Touched | 0 % | 100 % | +100 | not in these windows of the logs |
| Nalorakk | Shaman-Elemental | Flask of the Magisters | 100 % | 0 % | -100 | not in these windows of ours |
| Nalorakk | Warrior-Arms | Devastating Power | 0 % | 100 % | +100 | not in these windows of the logs |
| Nalorakk | Warrior-Arms | Void-Touched | 0 % | 100 % | +100 | not in these windows of the logs |
| Nalorakk | Shaman-Elemental | Rune of Critical Power | 93 % | 0 % | -93 | not in these windows of ours |
| Nalorakk | Paladin-Holy | Rune of Masterful Cunning | 93 % | 0 % | -93 | not in these windows of ours |
| Nalorakk | Shaman-Elemental | Rune of Burning Haste | 0 % | 92 % | +92 | not in these windows of the logs |
| Nalorakk | DeathKnight-Blood | Bloodied Blade | 7 % | 67 % | +60 |  |
| Nalorakk | Rogue-Subtlety | Halazzi's Rite | 64 % | 10 % | -53 |  |
| Nalorakk | Rogue-Subtlety | Akil'zon's Rite | 0 % | 50 % | +50 | not in these windows of the logs |
| Nalorakk | Paladin-Holy | Nalorakk's Rite | 46 % | 5 % | -41 |  |
| Nalorakk | DeathKnight-Blood | Venomcursed Ascendance | 0 % | 39 % | +39 | not in these windows of the logs |
| Nalorakk | Rogue-Subtlety | Rune of Lingering | 36 % | 0 % | -36 | not in these windows of ours |
| Nalorakk | Paladin-Holy | Venomcursed Ascendance | 14 % | 49 % | +36 |  |
| Nalorakk | Paladin-Holy | Lustrous Gleam | 32 % | 0 % | -32 | not in these windows of ours |
| Nalorakk | Paladin-Holy | damage potion | 32 % | 0 % | -32 | not in these windows of ours |
| Nalorakk | DeathKnight-Blood | Visceral Strength | 65 % | 40 % | -26 |  |
| Nalorakk | DeathKnight-Blood | Sacred Weapon | 0 % | 25 % | +25 | not in these windows of the logs |
| Nalorakk | Shaman-Elemental | Venomcursed Ascendance | 14 % | 37 % | +23 |  |
| Nalorakk | Shaman-Elemental | Purging Flames | 29 % | 52 % | +23 |  |
| Nalorakk | Shaman-Elemental | Call of the Ancestors | 77 % | 100 % | +23 |  |
| Nalorakk | Paladin-Holy | Divine Purpose | 52 % | 29 % | -23 |  |
| Nalorakk | DeathKnight-Blood | Arcanoweave Insight | 57 % | 80 % | +23 |  |
| Nalorakk | Shaman-Elemental | Halazzi's Rite | 32 % | 12 % | -20 |  |
| Nalorakk | Rogue-Subtlety | Critical Ritual | 0 % | 19 % | +19 | not in these windows of the logs |
| Nalorakk | Rogue-Subtlety | Venomcursed Haste | 24 % | 43 % | +19 |  |
| Nalorakk | Rogue-Subtlety | Venomcursed Ascendance | 26 % | 44 % | +18 |  |
| Nalorakk | Warrior-Arms | Venomcursed Critical Strike | 26 % | 44 % | +18 |  |
| Nalorakk | Shaman-Elemental | Lesser Weapon | 23 % | 6 % | -17 |  |
| Nalorakk | Rogue-Subtlety | Rune of Masterful Cunning | 74 % | 90 % | +16 |  |
| Nalorakk | Shaman-Elemental | Arcanoweave Insight | 91 % | 76 % | -15 |  |
| Nalorakk | DeathKnight-Blood | Boiling Point | 71 % | 56 % | -15 |  |
| Nalorakk | Paladin-Holy | Venomcursed Critical Strike | 58 % | 43 % | -15 |  |
| Nalorakk | DeathKnight-Blood | Hemostasis | 54 % | 69 % | +15 |  |
| Nalorakk | DeathKnight-Blood | Vampiric Strike | 28 % | 42 % | +14 |  |
| Nalorakk | Rogue-Subtlety | Versatile Ritual | 32 % | 18 % | -14 |  |
| Nalorakk | Warrior-Arms | Arcanoweave Insight | 92 % | 78 % | -14 |  |
| Nalorakk | Paladin-Holy | Rune of Lingering | 14 % | 0 % | -14 | not in these windows of ours |
| Nalorakk | Paladin-Holy | Arcanoweave Insight | 67 % | 79 % | +13 |  |
| Nalorakk | Warrior-Arms | Sacred Weapon | 41 % | 28 % | -12 |  |
| Nalorakk | DeathKnight-Blood | Lesser Weapon | 19 % | 8 % | -11 |  |
| Nalorakk | Warrior-Arms | Avatar | 41 % | 30 % | -11 |  |
| Nalorakk | Paladin-Holy | Masterwork: Weapon | 44 % | 33 % | -11 |  |
| Nalorakk | Shaman-Elemental | Flowing Elements | 26 % | 15 % | -11 |  |
| Nalorakk | Shaman-Elemental | Wind Gust | 28 % | 18 % | -10 |  |
| Nalorakk | Warrior-Arms | Wild Strikes | 94 % | 84 % | -10 |  |
| Nalorakk | Rogue-Subtlety | Sacred Weapon | 20 % | 31 % | +10 |  |

### Buffs the logs' field holds and no key's member_aura ever does (a debuff, a passive, or one ours lacks)

| spec | buff | places |
|---|---|---|
| DeathKnight-Blood | Blood Beast | first gather, second gather, The Hoardmonger, valley, ridge, Sentinel of Winter, stairs and causeway, Loa Speaker Nanea, Nalorakk |
| DeathKnight-Blood | Bloodshot | first gather, second gather, third gather, The Hoardmonger, walk to the valley, valley, snow field, ridge, Sentinel of Winter, walk to the stairs, stairs and causeway, Loa Speaker Nanea, Nalorakk |
| DeathKnight-Blood | Infliction of Sorrow | first gather, second gather, third gather, The Hoardmonger, walk to the valley, valley, snow field, ridge, Sentinel of Winter, walk to the stairs, stairs and causeway, Loa Speaker Nanea, Nalorakk |
| DeathKnight-Blood | Pact of the San'layn | first gather, second gather, third gather, The Hoardmonger, walk to the valley, valley, snow field, ridge, Sentinel of Winter, walk to the stairs, stairs and causeway, Loa Speaker Nanea, Nalorakk |
| DeathKnight-Blood | Void-Touched Orbs | first gather, second gather, third gather, The Hoardmonger, walk to the valley, valley, snow field, ridge, Sentinel of Winter, stairs and causeway, Loa Speaker Nanea, Nalorakk |
| DeathKnight-Blood | spell 391477 | first gather, second gather, third gather, The Hoardmonger, walk to the valley, valley, snow field, ridge, Sentinel of Winter, walk to the stairs, stairs and causeway, Loa Speaker Nanea, Nalorakk |
| DeathKnight-Blood | spell 434260 | first gather, second gather, third gather, The Hoardmonger, walk to the valley, valley, snow field, ridge, Sentinel of Winter, walk to the stairs, stairs and causeway, Loa Speaker Nanea, Nalorakk |
| Shaman-Elemental | Freightrunner's Flask | first gather, second gather, The Hoardmonger, valley, snow field, ridge, Sentinel of Winter, stairs and causeway, Nalorakk |
| Warrior-Arms | Colossus Smash | first gather, second gather, The Hoardmonger, valley, snow field, ridge, Sentinel of Winter, stairs and causeway, Loa Speaker Nanea, Nalorakk |
| Warrior-Arms | Focus of Ula'tek | first gather, second gather, third gather, The Hoardmonger, valley, snow field, ridge, Sentinel of Winter, walk to the stairs, stairs and causeway, Loa Speaker Nanea, Nalorakk |

Note: left out, never in a `buffs` field of these logs: 50-Lb Midnight Salmon, Afterimage, Ancestral Swiftness, Anti-Magic Shell, Anti-Magic Zone, Astral Shift, Atrophic Poison, Aura Mastery, Battle Shout, Battle Stance, Beacon of Faith, Beacon of Light, Beacon of the Savior, Blessing of Freedom, Blessing of Protection, Blessing of Sacrifice, Blinky's Collar, Blizzard's Wrath, Blood Draw, Blood Shield, Bone Shield, Bounding Stride, Brittle Torga Totem, Cloak of Shadows, Crimson Vial, Death's Advance, Defensive Stance, Devotion Aura, Die by the Sword, Divine Protection, Divine Shield, Divine Steed, Earth Elemental, Earthquake, Echoing Maul, Empyrean Legacy, Evasion, Exhilarating Execution, Fade to Nothing, Faith's Armor, Falco Strikes, Feint, Flametongue Weapon, Flask of the Shattered Sun, Flight Style: Steady, Frost Shield, Ghost Wolf, Glistening Radiance, Grip of the Dead, Hand of Divinity, Holy Armament Override, Holy Armaments, Holy Bulwark, Hunter's Ritual Stone, Icebound Fortitude, In For The Kill, Infusion of Light, Instant Poison, Leeching Poison, Lesser Bulwark, Lichborne, Masterwork: Bulwark, Nature's Guardian, Ossuary, Powerful Eversong Diamond, Preternatural Antivenom, Primal Fire Elemental, Primal Storm Elemental, Primordial Bond, Rallying Cry, Recently Used Death Strike, Recuperate, Relentless Pursuit, Rite of Sanctification, Rotten Ground, Rotting Voidfin, Rune of Lynxlike Reflexes, Rune of Sanguination, Rune of the Versatile Warrior, Saved by the Light, Second Wind, Seriously Sharp Seashell, Shadowmeld, Shadowstep, Skyfury, Slick and Slimy Gralstone, Smokescreen, Soulcoil Barrier, Soulcoiler Ritual Vessel, Spell Reflection, Spirit Walk, Spirit Wolf, Spiritwalker's Grace, Sprint, Stealth, Stoneform, Tattered Tortollan Scroll, Tempered in Battle, Touch of Elune - Night, Umbilicus Eternus, Vampiric Blood, Vampiric Speed, Victorious, Voracious, Ward of the Uncoiled, Wind Rush, Windveil, spell 1219179, spell 1233713, spell 1271702, spell 1309274, spell 1309951, spell 158185, spell 18461, spell 298762, spell 35729, spell 434255, spell 459485, spell 462128, spell 58876

## Damage potions, raid haste and major cooldowns: when they are used, reference against ours

- source: logs: 22980036; ours: 14 keys (ya, yb, yc, yd, ye, yf, yg, yh, yi, yj, yk, yl, ym, yn)
- source: seconds of the key's clock; logs: Casts/Friendlies; ours: cast_verified, cast_unverified (not-cast reasons left out), heal, cooldown, consumable, trinket and lust_order rows
- source: one member's rows of one of them within 10 s are one use; a place runs from its first blow to the next one's; share = of the logs (of our keys) that hold the spec and reached the place, those that used it there; flagged: more than half on one side, fewer than half on the other

### By place

| place | spec | what | logs | ref share | our keys | ours share | flag |
|---|---|---|---|---|---|---|---|

### party: raid haste, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 34 first gather (Heroism); 635 snow field (Heroism); 1293 Nalorakk (Heroism) |
| log ya | 39 first gather (Heroism); 724 snow field (Heroism); 1489 Nalorakk (Heroism) |
| log yb | 35 first gather (Heroism); 706 snow field (Heroism); 1472 Nalorakk (Heroism) |
| log yc | 34 first gather (Heroism); 762 snow field (Heroism); 1517 Nalorakk (Heroism) |
| log yd | 35 first gather (Heroism); 703 snow field (Heroism); 1530 Nalorakk (Heroism) |
| log ye | 34 first gather (Heroism); 694 snow field (Heroism); 1522 Nalorakk (Heroism) |
| log yf | 40 first gather (Heroism); 734 snow field (Heroism); 1511 Nalorakk (Heroism) |
| log yg | 37 first gather (Heroism); 656 snow field (Heroism); 1450 Nalorakk (Heroism) |
| log yh | 37 first gather (Heroism); 684 snow field (Heroism); 1436 Nalorakk (Heroism) |
| log yi | 38 first gather (Heroism); 679 snow field (Heroism); 1461 Nalorakk (Heroism) |
| log yj | 33 first gather (Heroism); 700 snow field (Heroism); 1474 Nalorakk (Heroism) |
| log yk | 39 first gather (Heroism); 681 snow field (Heroism); 1471 Nalorakk (Heroism) |
| log yl | 37 first gather (Heroism); 732 snow field (Heroism); 1509 Nalorakk (Heroism) |
| log ym | 36 first gather (Heroism); 706 snow field (Heroism); 1540 Nalorakk (Heroism) |
| log yn | 35 first gather (Heroism); 755 snow field (Heroism); 1630 Nalorakk (Heroism) |

### DeathKnight-Blood: damage potion, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 26 first gather (Liquid Luster); 328 The Hoardmonger (Liquid Luster); 630 snow field (Liquid Luster); 1298 Nalorakk (Liquid Luster) |
| log ya | 39 first gather (Liquid Luster); 404 The Hoardmonger (Liquid Luster); 720 snow field (Liquid Luster); 1020 Sentinel of Winter (Liquid Luster); 1212 stairs and causeway (Liquid Luster); 1512 Nalorakk (Liquid Luster) |
| log yb | 35 first gather (Liquid Luster); 369 The Hoardmonger (Liquid Luster); 701 snow field (Liquid Luster); 1001 Sentinel of Winter (Liquid Luster); 1183 stairs and causeway (Liquid Luster); 1483 Nalorakk (Liquid Luster) |
| log yc | 34 first gather (Liquid Luster); 416 The Hoardmonger (Liquid Luster); 758 snow field (Liquid Luster); 1058 Sentinel of Winter (Liquid Luster); 1255 stairs and causeway (Liquid Luster); 1555 Nalorakk (Liquid Luster) |
| log yd | 35 first gather (Liquid Luster); 363 The Hoardmonger (Liquid Luster); 699 snow field (Liquid Luster); 999 Sentinel of Winter (Liquid Luster); 1247 stairs and causeway (Liquid Luster); 1547 Nalorakk (Liquid Luster) |
| log ye | 34 first gather (Liquid Luster); 383 The Hoardmonger (Liquid Luster); 690 snow field (Liquid Luster); 990 ridge (Liquid Luster); 1262 stairs and causeway (Liquid Luster); 1562 Nalorakk (Liquid Luster) |
| log yf | 40 first gather (Liquid Luster); 423 The Hoardmonger (Liquid Luster); 729 snow field (Liquid Luster); 1029 Sentinel of Winter (Liquid Luster); 1224 stairs and causeway (Liquid Luster); 1524 Nalorakk (Liquid Luster) |
| log yg | 38 first gather (Liquid Luster); 366 The Hoardmonger (Liquid Luster); 651 snow field (Liquid Luster); 951 Sentinel of Winter (Liquid Luster); 1168 stairs and causeway (Liquid Luster); 1468 Nalorakk (Liquid Luster) |
| log yh | 38 first gather (Liquid Luster); 353 The Hoardmonger (Liquid Luster); 680 snow field (Liquid Luster); 996 Sentinel of Winter (Liquid Luster); 1183 stairs and causeway (Liquid Luster); 1483 Nalorakk (Liquid Luster) |
| log yi | 38 first gather (Liquid Luster); 345 The Hoardmonger (Liquid Luster); 674 snow field (Liquid Luster); 974 Sentinel of Winter (Liquid Luster); 1167 stairs and causeway (Liquid Luster); 1468 Nalorakk (Liquid Luster) |
| log yj | 34 first gather (Liquid Luster); 369 The Hoardmonger (Liquid Luster); 695 snow field (Liquid Luster); 1003 Sentinel of Winter (Liquid Luster); 1178 stairs and causeway (Liquid Luster); 1481 Nalorakk (Liquid Luster) |
| log yk | 40 first gather (Liquid Luster); 364 The Hoardmonger (Liquid Luster); 676 snow field (Liquid Luster); 976 Sentinel of Winter (Liquid Luster); 1179 stairs and causeway (Liquid Luster); 1479 Nalorakk (Liquid Luster) |
| log yl | 37 first gather (Liquid Luster); 382 The Hoardmonger (Liquid Luster); 727 snow field (Liquid Luster); 1027 Sentinel of Winter (Liquid Luster); 1254 stairs and causeway (Liquid Luster); 1555 Nalorakk (Liquid Luster) |
| log ym | 36 first gather (Liquid Luster); 336 The Hoardmonger (Liquid Luster); 701 snow field (Liquid Luster); 1001 Sentinel of Winter (Liquid Luster); 1251 stairs and causeway (Liquid Luster); 1551 Nalorakk (Liquid Luster) |
| log yn | 35 first gather (Liquid Luster); 423 The Hoardmonger (Liquid Luster); 750 snow field (Liquid Luster); 1052 ridge (Liquid Luster); 1335 stairs and causeway (Liquid Luster); 1636 Nalorakk (Liquid Luster) |

### DeathKnight-Blood: Dancing Rune Weapon, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 34 first gather; 137 second gather; 238 The Hoardmonger; 329 The Hoardmonger; 477 valley; 621 snow field; 749 ridge; 848 ridge; 946 Sentinel of Winter; 1100 stairs and causeway; 1198 Loa Speaker Nanea; 1297 Nalorakk; 1387 Nalorakk |
| log ya | 39 first gather; 131 second gather; 316 The Hoardmonger; 406 The Hoardmonger; 577 valley; 717 snow field; 834 ridge; 948 Sentinel of Winter; 1043 Sentinel of Winter; 1268 stairs and causeway; 1375 Loa Speaker Nanea; 1493 Nalorakk; 1583 Nalorakk |
| log yb | 35 first gather; 281 The Hoardmonger; 373 The Hoardmonger; 550 valley; 697 snow field; 814 ridge; 942 Sentinel of Winter; 1037 Sentinel of Winter; 1258 stairs and causeway; 1360 Loa Speaker Nanea; 1475 Nalorakk; 1566 Nalorakk |
| log yc | 34 first gather; 188 second gather; 328 The Hoardmonger; 419 The Hoardmonger; 612 valley; 754 snow field; 866 ridge; 1000 Sentinel of Winter; 1094 Sentinel of Winter; 1313 stairs and causeway; 1415 Loa Speaker Nanea; 1521 Nalorakk; 1612 Nalorakk |
| log yd | 36 first gather; 275 The Hoardmonger; 367 The Hoardmonger; 562 valley; 695 snow field; 865 ridge; 997 Sentinel of Winter; 1094 Sentinel of Winter; 1321 stairs and causeway; 1434 Loa Speaker Nanea; 1534 Nalorakk; 1624 Nalorakk |
| log ye | 34 first gather; 133 second gather; 295 The Hoardmonger; 386 The Hoardmonger; 553 valley; 686 snow field; 855 ridge; 995 Sentinel of Winter; 1090 Sentinel of Winter; 1317 stairs and causeway; 1408 Loa Speaker Nanea; 1526 Nalorakk; 1616 Nalorakk |
| log yf | 41 first gather; 131 second gather; 333 The Hoardmonger; 424 The Hoardmonger; 588 valley; 726 snow field; 840 ridge; 976 Sentinel of Winter; 1072 Sentinel of Winter; 1301 stairs and causeway; 1412 Loa Speaker Nanea; 1515 Nalorakk; 1606 Nalorakk |
| log yg | 38 first gather; 276 The Hoardmonger; 367 The Hoardmonger; 524 valley; 647 snow field; 765 ridge; 896 Sentinel of Winter; 991 Sentinel of Winter; 1231 stairs and causeway; 1356 Loa Speaker Nanea; 1453 Nalorakk; 1545 Nalorakk |
| log yh | 38 first gather; 262 The Hoardmonger; 353 The Hoardmonger; 541 valley; 676 snow field; 786 ridge; 901 Sentinel of Winter; 996 Sentinel of Winter; 1230 stairs and causeway; 1336 Loa Speaker Nanea; 1439 Nalorakk; 1529 Nalorakk |
| log yi | 38 first gather; 140 second gather; 256 The Hoardmonger; 347 The Hoardmonger; 783 ridge; 921 Sentinel of Winter; 1016 Sentinel of Winter; 1240 stairs and causeway; 1344 Loa Speaker Nanea; 1464 Nalorakk; 1554 Nalorakk |
| log yj | 34 first gather; 125 second gather; 280 The Hoardmonger; 373 The Hoardmonger; 551 valley; 692 snow field; 804 ridge; 928 Sentinel of Winter; 1023 Sentinel of Winter; 1253 stairs and causeway; 1357 Loa Speaker Nanea; 1477 Nalorakk; 1574 Nalorakk |
| log yk | 40 first gather; 132 second gather; 275 The Hoardmonger; 366 The Hoardmonger; 540 valley; 672 snow field; 785 ridge; 929 Sentinel of Winter; 1024 Sentinel of Winter; 1254 stairs and causeway; 1366 Loa Speaker Nanea; 1474 Nalorakk; 1565 Nalorakk |
| log yl | 37 first gather; 128 second gather; 293 The Hoardmonger; 384 The Hoardmonger; 588 valley; 723 snow field; 836 ridge; 976 Sentinel of Winter; 1071 Sentinel of Winter; 1413 Loa Speaker Nanea; 1512 Nalorakk; 1603 Nalorakk |
| log ym | 36 first gather; 245 The Hoardmonger; 335 The Hoardmonger; 523 valley; 697 snow field; 860 ridge; 988 Sentinel of Winter; 1081 Sentinel of Winter; 1314 stairs and causeway; 1431 Loa Speaker Nanea; 1543 Nalorakk; 1635 Nalorakk |
| log yn | 35 first gather; 125 second gather; 334 The Hoardmonger; 425 The Hoardmonger; 600 valley; 746 snow field; 925 ridge; 1065 Sentinel of Winter; 1161 Sentinel of Winter; 1396 stairs and causeway; 1518 Loa Speaker Nanea; 1634 Nalorakk; 1725 Nalorakk |

### Paladin-Holy: damage potion, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 35 first gather (Liquid Luster); 335 The Hoardmonger (Liquid Luster); 638 snow field (Liquid Luster); 941 Sentinel of Winter (Liquid Luster); 1293 Nalorakk (Liquid Luster) |
| log ya | 42 first gather (Light's Potential); 413 The Hoardmonger (Light's Potential); 728 snow field (Light's Potential); 1038 Sentinel of Winter (Light's Potential); 1194 stairs and causeway (Light's Potential) |
| log yb | 36 first gather (Light's Potential); 385 The Hoardmonger (Light's Potential); 709 snow field (Light's Potential); 1033 Sentinel of Winter (Light's Potential); 1184 stairs and causeway (Light's Potential) |
| log yc | 35 first gather (Light's Potential); 424 The Hoardmonger (Light's Potential); 767 snow field (Light's Potential); 1089 Sentinel of Winter (Light's Potential); 1235 stairs and causeway (Light's Potential) |
| log yd | 38 first gather (Light's Potential); 371 The Hoardmonger (Light's Potential); 707 snow field (Light's Potential); 1089 Sentinel of Winter (Light's Potential); 1241 stairs and causeway (Light's Potential) |
| log ye | 38 first gather (Light's Potential); 391 The Hoardmonger (Light's Potential); 698 snow field (Light's Potential); 1085 Sentinel of Winter (Light's Potential); 1241 stairs and causeway (Light's Potential) |
| log yf | 41 first gather (Light's Potential); 434 The Hoardmonger (Light's Potential); 738 snow field (Light's Potential); 1067 Sentinel of Winter (Light's Potential); 1225 stairs and causeway (Light's Potential) |
| log yg | 39 first gather (Light's Potential); 374 The Hoardmonger (Light's Potential); 662 snow field (Light's Potential); 986 Sentinel of Winter (Light's Potential); 1153 stairs and causeway (Light's Potential) |
| log yh | 39 first gather (Light's Potential); 365 The Hoardmonger (Light's Potential); 688 snow field (Light's Potential); 991 Sentinel of Winter (Light's Potential); 1156 stairs and causeway (Light's Potential) |
| log yi | 39 first gather (Light's Potential); 356 The Hoardmonger (Light's Potential); 682 snow field (Light's Potential); 1011 Sentinel of Winter (Light's Potential); 1165 stairs and causeway (Light's Potential) |
| log yj | 34 first gather (Light's Potential); 379 The Hoardmonger (Light's Potential); 704 snow field (Light's Potential); 1018 Sentinel of Winter (Light's Potential); 1170 stairs and causeway (Light's Potential) |
| log yk | 42 first gather (Light's Potential); 380 The Hoardmonger (Light's Potential); 685 snow field (Light's Potential); 1020 Sentinel of Winter (Light's Potential); 1178 stairs and causeway (Light's Potential) |
| log yl | 38 first gather (Light's Potential); 398 The Hoardmonger (Light's Potential); 735 snow field (Light's Potential); 1066 Sentinel of Winter (Light's Potential); 1221 stairs and causeway (Light's Potential) |
| log ym | 39 first gather (Light's Potential); 350 The Hoardmonger (Light's Potential); 711 snow field (Light's Potential); 1076 Sentinel of Winter (Light's Potential); 1238 stairs and causeway (Light's Potential) |
| log yn | 37 first gather (Light's Potential); 433 The Hoardmonger (Light's Potential); 758 snow field (Light's Potential); 1156 Sentinel of Winter (Light's Potential); 1308 stairs and causeway (Light's Potential) |

### Paladin-Holy: Avenging Wrath, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 31 first gather; 139 second gather; 246 The Hoardmonger; 368 The Hoardmonger; 487 valley; 630 snow field; 747 ridge; 851 Sentinel of Winter; 943 Sentinel of Winter; 1107 stairs and causeway; 1202 Loa Speaker Nanea; 1294 Nalorakk; 1393 Nalorakk |
| log ya | 39 first gather; 136 second gather; 322 The Hoardmonger; 455 The Hoardmonger; 580 valley; 725 snow field; 832 ridge; 950 Sentinel of Winter; 1040 Sentinel of Winter; 1130 Sentinel of Winter; 1190 stairs and causeway; 1283 stairs and causeway; 1374 Loa Speaker Nanea; 1490 Nalorakk; 1586 Nalorakk |
| log yb | 35 first gather; 132 second gather; 287 The Hoardmonger; 410 The Hoardmonger; 551 valley; 701 snow field; 813 ridge; 943 Sentinel of Winter; 1034 Sentinel of Winter; 1126 Sentinel of Winter; 1182 stairs and causeway; 1273 stairs and causeway; 1364 Loa Speaker Nanea; 1471 Nalorakk; 1570 Nalorakk; 1660 Nalorakk |
| log yc | 34 first gather; 181 second gather; 334 The Hoardmonger; 446 The Hoardmonger; 540 The Hoardmonger; 614 valley; 758 snow field; 865 ridge; 960 ridge; 1091 Sentinel of Winter; 1181 Sentinel of Winter; 1231 stairs and causeway; 1321 stairs and causeway; 1419 Loa Speaker Nanea; 1517 Nalorakk; 1614 Nalorakk; 1704 Nalorakk |
| log yd | 35 first gather; 126 second gather; 282 The Hoardmonger; 405 The Hoardmonger; 562 valley; 699 snow field; 862 ridge; 999 Sentinel of Winter; 1090 Sentinel of Winter; 1180 Sentinel of Winter; 1233 stairs and causeway; 1334 stairs and causeway; 1433 Loa Speaker Nanea; 1530 Nalorakk; 1629 Nalorakk; 1719 Nalorakk |
| log ye | 38 first gather; 132 second gather; 302 The Hoardmonger; 428 The Hoardmonger; 553 valley; 690 snow field; 855 ridge; 970 ridge; 1087 Sentinel of Winter; 1177 Sentinel of Winter; 1235 stairs and causeway; 1328 stairs and causeway; 1418 Loa Speaker Nanea; 1522 Nalorakk; 1621 Nalorakk; 1712 Nalorakk |
| log yf | 40 first gather; 131 second gather; 340 The Hoardmonger; 473 The Hoardmonger; 587 valley; 718 snow field; 838 ridge; 979 Sentinel of Winter; 1069 Sentinel of Winter; 1159 Sentinel of Winter; 1219 stairs and causeway; 1311 stairs and causeway; 1416 Loa Speaker Nanea; 1511 Nalorakk; 1608 Nalorakk; 1698 Nalorakk |
| log yg | 38 first gather; 128 second gather; 283 The Hoardmonger; 405 The Hoardmonger; 524 valley; 651 snow field; 765 ridge; 872 ridge; 988 Sentinel of Winter; 1078 Sentinel of Winter; 1149 stairs and causeway; 1239 stairs and causeway; 1360 Loa Speaker Nanea; 1450 Nalorakk; 1549 Nalorakk; 1639 Nalorakk |
| log yh | 39 first gather; 129 second gather; 269 The Hoardmonger; 394 The Hoardmonger; 543 valley; 681 snow field; 787 ridge; 904 Sentinel of Winter; 994 Sentinel of Winter; 1086 Sentinel of Winter; 1149 stairs and causeway; 1240 stairs and causeway; 1340 Loa Speaker Nanea; 1436 Nalorakk; 1534 Nalorakk |
| log yi | 38 first gather; 128 second gather; 263 The Hoardmonger; 388 The Hoardmonger; 531 valley; 665 snow field; 790 ridge; 923 Sentinel of Winter; 1013 Sentinel of Winter; 1103 Sentinel of Winter; 1157 stairs and causeway; 1247 stairs and causeway; 1344 Loa Speaker Nanea; 1461 Nalorakk; 1557 Nalorakk; 1647 Nalorakk |
| log yj | 33 first gather; 128 second gather; 288 The Hoardmonger; 420 The Hoardmonger; 551 valley; 685 snow field; 806 ridge; 905 ridge; 1020 Sentinel of Winter; 1110 Sentinel of Winter; 1166 stairs and causeway; 1259 stairs and causeway; 1361 Loa Speaker Nanea; 1475 Nalorakk; 1571 Nalorakk; 1661 Nalorakk |
| log yk | 40 first gather; 130 second gather; 282 The Hoardmonger; 404 The Hoardmonger; 541 valley; 676 snow field; 783 ridge; 913 ridge; 1021 Sentinel of Winter; 1112 Sentinel of Winter; 1178 stairs and causeway; 1268 stairs and causeway; 1370 Loa Speaker Nanea; 1471 Nalorakk; 1570 Nalorakk; 1660 Nalorakk; 1750 Nalorakk |
| log yl | 37 first gather; 128 second gather; 300 The Hoardmonger; 426 The Hoardmonger; 586 valley; 716 snow field; 835 ridge; 976 Sentinel of Winter; 1068 Sentinel of Winter; 1158 Sentinel of Winter; 1218 stairs and causeway; 1311 stairs and causeway; 1416 Loa Speaker Nanea; 1509 Nalorakk; 1608 Nalorakk; 1698 Nalorakk |
| log ym | 36 first gather; 127 second gather; 252 The Hoardmonger; 374 The Hoardmonger; 524 valley; 704 snow field; 859 ridge; 990 Sentinel of Winter; 1080 Sentinel of Winter; 1170 Sentinel of Winter; 1234 stairs and causeway; 1324 stairs and causeway; 1435 Loa Speaker Nanea; 1540 Nalorakk; 1639 Nalorakk; 1729 Nalorakk |
| log yn | 36 first gather; 127 second gather; 341 The Hoardmonger; 434 The Hoardmonger; 601 valley; 745 snow field; 923 ridge; 1067 Sentinel of Winter; 1158 Sentinel of Winter; 1248 Sentinel of Winter; 1302 stairs and causeway; 1403 stairs and causeway; 1520 Loa Speaker Nanea; 1639 Nalorakk; 1730 Nalorakk |

### Rogue-Subtlety: damage potion, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 35 first gather (Light's Potential); 352 The Hoardmonger (Light's Potential); 749 ridge (Light's Potential); 1104 stairs and causeway (Light's Potential); 1408 Nalorakk (Light's Potential) |
| log ya | 40 first gather (Liquid Luster); 428 The Hoardmonger (Potion of Recklessness); 838 ridge (Potion of Recklessness); 1270 stairs and causeway (Potion of Recklessness); 1604 Nalorakk (Potion of Recklessness) |
| log yb | 36 first gather (Liquid Luster); 393 The Hoardmonger (Potion of Recklessness); 817 ridge (Potion of Recklessness); 1260 stairs and causeway (Potion of Recklessness); 1585 Nalorakk (Potion of Recklessness) |
| log yc | 36 first gather (Liquid Luster); 440 The Hoardmonger (Potion of Recklessness); 874 ridge (Potion of Recklessness); 1315 stairs and causeway (Potion of Recklessness); 1631 Nalorakk (Potion of Recklessness) |
| log yd | 37 first gather (Liquid Luster); 387 The Hoardmonger (Potion of Recklessness); 563 valley (Potion of Recklessness); 868 ridge (Potion of Recklessness); 1330 stairs and causeway (Potion of Recklessness); 1644 Nalorakk (Potion of Recklessness) |
| log ye | 36 first gather (Liquid Luster); 407 The Hoardmonger (Potion of Recklessness); 865 ridge (Potion of Recklessness); 1318 stairs and causeway (Potion of Recklessness); 1637 Nalorakk (Potion of Recklessness) |
| log yf | 40 first gather (Liquid Luster); 446 The Hoardmonger (Potion of Recklessness); 847 ridge (Potion of Recklessness); 1303 stairs and causeway (Potion of Recklessness); 1626 Nalorakk (Potion of Recklessness) |
| log yg | 39 first gather (Liquid Luster); 389 The Hoardmonger (Potion of Recklessness); 525 valley (Potion of Recklessness); 825 ridge (Potion of Recklessness); 1233 stairs and causeway (Potion of Recklessness); 1564 Nalorakk (Potion of Recklessness) |
| log yh | 38 first gather (Liquid Luster); 375 The Hoardmonger (Potion of Recklessness); 798 ridge (Potion of Recklessness); 1236 stairs and causeway (Potion of Recklessness); 1549 Nalorakk (Potion of Recklessness) |
| log yi | 39 first gather (Liquid Luster); 369 The Hoardmonger (Potion of Recklessness); 786 ridge (Potion of Recklessness); 1242 stairs and causeway (Potion of Recklessness); 1573 Nalorakk (Potion of Recklessness) |
| log yj | 35 first gather (Liquid Luster); 394 The Hoardmonger (Potion of Recklessness); 552 valley (Potion of Recklessness); 853 ridge (Potion of Recklessness); 1252 stairs and causeway (Potion of Recklessness); 1588 Nalorakk (Potion of Recklessness) |
| log yk | 40 first gather (Liquid Luster); 389 The Hoardmonger (Potion of Recklessness); 543 valley (Potion of Recklessness); 843 ridge (Potion of Recklessness); 1256 stairs and causeway (Potion of Recklessness); 1585 Nalorakk (Potion of Recklessness) |
| log yl | 39 first gather (Liquid Luster); 408 The Hoardmonger (Potion of Recklessness); 592 valley (Potion of Recklessness); 892 ridge (Potion of Recklessness); 1307 stairs and causeway (Potion of Recklessness); 1623 Nalorakk (Potion of Recklessness) |
| log ym | 36 first gather (Liquid Luster); 358 The Hoardmonger (Potion of Recklessness); 865 ridge (Potion of Recklessness); 1323 stairs and causeway (Potion of Recklessness); 1655 Nalorakk (Potion of Recklessness) |
| log yn | 37 first gather (Liquid Luster); 447 The Hoardmonger (Potion of Recklessness); 926 ridge (Potion of Recklessness); 1398 stairs and causeway (Potion of Recklessness); 1745 Nalorakk (Potion of Recklessness) |

### Rogue-Subtlety: Shadow Blades, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 37 first gather; 136 second gather; 240 The Hoardmonger; 352 The Hoardmonger; 484 valley; 628 snow field; 762 ridge; 852 Sentinel of Winter; 944 Sentinel of Winter; 1105 stairs and causeway; 1206 Loa Speaker Nanea; 1296 Nalorakk; 1409 Nalorakk |
| log ya | 40 first gather; 143 second gather; 316 The Hoardmonger; 428 The Hoardmonger; 589 valley; 716 snow field; 846 ridge; 951 Sentinel of Winter; 1041 Sentinel of Winter; 1137 Sentinel of Winter; 1196 stairs and causeway; 1286 stairs and causeway; 1376 Loa Speaker Nanea; 1491 Nalorakk; 1605 Nalorakk |
| log yb | 37 first gather; 144 second gather; 281 The Hoardmonger; 394 The Hoardmonger; 553 valley; 698 snow field; 825 ridge; 945 Sentinel of Winter; 1035 Sentinel of Winter; 1131 Sentinel of Winter; 1188 stairs and causeway; 1280 stairs and causeway; 1370 Loa Speaker Nanea; 1479 Nalorakk; 1587 Nalorakk |
| log yc | 37 first gather; 188 second gather; 328 The Hoardmonger; 441 The Hoardmonger; 615 valley; 756 snow field; 880 ridge; 1003 Sentinel of Winter; 1093 Sentinel of Winter; 1242 stairs and causeway; 1335 stairs and causeway; 1426 Loa Speaker Nanea; 1526 Nalorakk; 1632 Nalorakk; 1725 Nalorakk |
| log yd | 37 first gather; 146 second gather; 275 The Hoardmonger; 388 The Hoardmonger; 563 valley; 697 snow field; 874 ridge; 1000 Sentinel of Winter; 1091 Sentinel of Winter; 1185 Sentinel of Winter; 1239 stairs and causeway; 1332 stairs and causeway; 1434 Loa Speaker Nanea; 1530 Nalorakk; 1646 Nalorakk |
| log ye | 37 first gather; 141 second gather; 296 The Hoardmonger; 408 The Hoardmonger; 555 valley; 689 snow field; 873 ridge; 998 Sentinel of Winter; 1088 Sentinel of Winter; 1189 Sentinel of Winter; 1245 stairs and causeway; 1339 stairs and causeway; 1429 Loa Speaker Nanea; 1523 Nalorakk; 1638 Nalorakk |
| log yf | 41 first gather; 143 second gather; 334 The Hoardmonger; 446 The Hoardmonger; 590 valley; 727 snow field; 855 ridge; 980 Sentinel of Winter; 1070 Sentinel of Winter; 1185 Sentinel of Winter; 1231 stairs and causeway; 1321 stairs and causeway; 1414 Loa Speaker Nanea; 1515 Nalorakk; 1627 Nalorakk |
| log yg | 39 first gather; 152 second gather; 278 The Hoardmonger; 389 The Hoardmonger; 525 valley; 649 snow field; 779 ridge; 899 Sentinel of Winter; 989 Sentinel of Winter; 1104 Sentinel of Winter; 1155 stairs and causeway; 1246 stairs and causeway; 1350 Loa Speaker Nanea; 1450 Nalorakk; 1565 Nalorakk; 1659 Nalorakk |
| log yh | 40 first gather; 143 second gather; 265 The Hoardmonger; 375 The Hoardmonger; 546 valley; 677 snow field; 800 ridge; 905 Sentinel of Winter; 996 Sentinel of Winter; 1102 Sentinel of Winter; 1160 stairs and causeway; 1252 stairs and causeway; 1342 Loa Speaker Nanea; 1437 Nalorakk; 1551 Nalorakk |
| log yi | 40 first gather; 143 second gather; 259 The Hoardmonger; 369 The Hoardmonger; 533 valley; 671 snow field; 798 ridge; 923 Sentinel of Winter; 1014 Sentinel of Winter; 1118 Sentinel of Winter; 1165 stairs and causeway; 1261 stairs and causeway; 1351 Loa Speaker Nanea; 1465 Nalorakk; 1574 Nalorakk |
| log yj | 36 first gather; 132 second gather; 281 The Hoardmonger; 394 The Hoardmonger; 552 valley; 693 snow field; 815 ridge; 930 Sentinel of Winter; 1023 Sentinel of Winter; 1126 Sentinel of Winter; 1179 stairs and causeway; 1299 stairs and causeway; 1391 Loa Speaker Nanea; 1483 Nalorakk; 1589 Nalorakk |
| log yk | 41 first gather; 144 second gather; 276 The Hoardmonger; 389 The Hoardmonger; 543 valley; 674 snow field; 798 ridge; 933 Sentinel of Winter; 1023 Sentinel of Winter; 1125 Sentinel of Winter; 1178 stairs and causeway; 1269 stairs and causeway; 1363 Loa Speaker Nanea; 1474 Nalorakk; 1586 Nalorakk; 1679 Nalorakk; 1771 Nalorakk |
| log yl | 40 first gather; 133 second gather; 293 The Hoardmonger; 408 The Hoardmonger; 592 valley; 724 snow field; 850 ridge; 979 Sentinel of Winter; 1069 Sentinel of Winter; 1166 Sentinel of Winter; 1223 stairs and causeway; 1314 stairs and causeway; 1407 Loa Speaker Nanea; 1509 Nalorakk; 1624 Nalorakk |
| log ym | 37 first gather; 130 second gather; 248 The Hoardmonger; 358 The Hoardmonger; 524 valley; 698 snow field; 872 ridge; 991 Sentinel of Winter; 1081 Sentinel of Winter; 1176 Sentinel of Winter; 1237 stairs and causeway; 1328 stairs and causeway; 1431 Loa Speaker Nanea; 1550 Nalorakk; 1656 Nalorakk |
| log yn | 37 first gather; 127 second gather; 335 The Hoardmonger; 447 The Hoardmonger; 601 valley; 750 snow field; 938 ridge; 1068 Sentinel of Winter; 1159 Sentinel of Winter; 1260 Sentinel of Winter; 1308 stairs and causeway; 1400 stairs and causeway; 1518 Loa Speaker Nanea; 1632 Nalorakk; 1746 Nalorakk |

### Shaman-Elemental: damage potion, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 37 first gather (Light's Potential); 342 The Hoardmonger (Light's Potential); 754 ridge (Light's Potential); 1133 stairs and causeway (Light's Potential) |
| log ya | 41 first gather (Light's Potential); 418 The Hoardmonger (Light's Potential); 577 valley (Light's Potential); 877 ridge (Light's Potential); 1297 stairs and causeway (Light's Potential); 1597 Nalorakk (Light's Potential) |
| log yb | 37 first gather (Light's Potential); 384 The Hoardmonger (Light's Potential); 549 valley (Light's Potential); 849 ridge (Light's Potential); 1287 stairs and causeway (Light's Potential); 1588 Nalorakk (Light's Potential) |
| log yc | 39 first gather (Light's Potential); 431 The Hoardmonger (Light's Potential); 612 valley (Light's Potential); 912 ridge (Light's Potential); 1342 stairs and causeway (Light's Potential); 1642 Nalorakk (Light's Potential) |
| log yd | 37 first gather (Light's Potential); 377 The Hoardmonger (Light's Potential); 562 valley (Light's Potential); 870 ridge (Light's Potential); 1357 stairs and causeway (Light's Potential); 1657 Nalorakk (Light's Potential) |
| log ye | 37 first gather (Light's Potential); 399 The Hoardmonger (Light's Potential); 553 valley (Light's Potential); 867 ridge (Light's Potential); 1344 stairs and causeway (Light's Potential); 1645 Nalorakk (Light's Potential) |
| log yf | 42 first gather (Light's Potential); 436 The Hoardmonger (Light's Potential); 587 valley (Light's Potential); 888 ridge (Light's Potential); 1330 stairs and causeway (Light's Potential); 1630 Nalorakk (Light's Potential) |
| log yg | 39 first gather (Light's Potential); 379 The Hoardmonger (Light's Potential); 524 valley (Light's Potential); 824 ridge (Light's Potential); 1260 stairs and causeway (Light's Potential); 1560 Nalorakk (Light's Potential) |
| log yh | 40 first gather (Light's Potential); 365 The Hoardmonger (Light's Potential); 541 valley (Light's Potential); 841 ridge (Light's Potential); 1261 stairs and causeway (Light's Potential); 1562 Nalorakk (Light's Potential) |
| log yi | 40 first gather (Light's Potential); 360 The Hoardmonger (Light's Potential); 788 ridge (Light's Potential); 1269 stairs and causeway (Light's Potential); 1569 Nalorakk (Light's Potential) |
| log yj | 36 first gather (Light's Potential); 384 The Hoardmonger (Light's Potential); 550 valley (Light's Potential); 850 ridge (Light's Potential); 1279 stairs and causeway (Light's Potential); 1579 Nalorakk (Light's Potential) |
| log yk | 41 first gather (Light's Potential); 378 The Hoardmonger (Light's Potential); 540 valley (Light's Potential); 840 ridge (Light's Potential); 1283 stairs and causeway (Light's Potential); 1583 Nalorakk (Light's Potential) |
| log yl | 41 first gather (Light's Potential); 396 The Hoardmonger (Light's Potential); 588 valley (Light's Potential); 888 ridge (Light's Potential); 1334 stairs and causeway (Light's Potential); 1634 Nalorakk (Light's Potential) |
| log ym | 39 first gather (Light's Potential); 350 The Hoardmonger (Light's Potential); 867 ridge (Light's Potential); 1343 stairs and causeway (Light's Potential); 1644 Nalorakk (Light's Potential) |
| log yn | 38 first gather (Light's Potential); 438 The Hoardmonger (Light's Potential); 600 valley (Light's Potential); 928 ridge (Light's Potential); 1425 stairs and causeway (Light's Potential); 1725 Nalorakk (Light's Potential) |

### Shaman-Elemental: Ancestral Swiftness, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 38 first gather; 74 first gather; 139 second gather; 174 second gather; 240 The Hoardmonger; 272 The Hoardmonger; 304 The Hoardmonger; 338 The Hoardmonger; 368 The Hoardmonger; 399 The Hoardmonger; 430 The Hoardmonger; 475 valley; 508 valley; 543 valley; 629 snow field; 662 snow field; 694 snow field; 753 ridge; 789 ridge; 849 Sentinel of Winter; 882 Sentinel of Winter; 918 Sentinel of Winter; 949 Sentinel of Winter; 979 Sentinel of Winter; 1012 Sentinel of Winter; 1100 stairs and causeway; 1137 stairs and causeway; 1190 Loa Speaker Nanea; 1223 Loa Speaker Nanea; 1295 Nalorakk; 1327 Nalorakk; 1361 Nalorakk; 1394 Nalorakk; 1425 Nalorakk; 1462 Nalorakk |
| log ya | 41 first gather; 73 first gather; 134 second gather; 165 second gather; 239 third gather; 270 third gather; 317 The Hoardmonger; 349 The Hoardmonger; 379 The Hoardmonger; 414 The Hoardmonger; 446 The Hoardmonger; 476 The Hoardmonger; 507 The Hoardmonger; 537 The Hoardmonger; 582 valley; 613 valley; 643 valley; 675 snow field; 719 snow field; 752 snow field; 784 snow field; 839 ridge; 871 ridge; 905 ridge; 949 Sentinel of Winter; 979 Sentinel of Winter; 1011 Sentinel of Winter; 1046 Sentinel of Winter; 1076 Sentinel of Winter; 1110 Sentinel of Winter; 1142 Sentinel of Winter; 1189 stairs and causeway; 1222 stairs and causeway; 1271 stairs and causeway; 1304 stairs and causeway; 1349 Loa Speaker Nanea; 1489 Nalorakk; 1522 Nalorakk; 1552 Nalorakk; 1590 Nalorakk; 1620 Nalorakk; 1651 Nalorakk |
| log yb | 38 first gather; 69 first gather; 101 second gather; 132 second gather; 162 second gather; 267 third gather; 314 The Hoardmonger; 348 The Hoardmonger; 379 The Hoardmonger; 410 The Hoardmonger; 440 The Hoardmonger; 472 The Hoardmonger; 503 The Hoardmonger; 556 valley; 587 valley; 618 valley; 648 snow field; 699 snow field; 729 snow field; 759 snow field; 820 ridge; 850 ridge; 881 ridge; 941 Sentinel of Winter; 974 Sentinel of Winter; 1004 Sentinel of Winter; 1040 Sentinel of Winter; 1071 Sentinel of Winter; 1104 Sentinel of Winter; 1136 Sentinel of Winter; 1177 stairs and causeway; 1210 stairs and causeway; 1260 stairs and causeway; 1290 stairs and causeway; 1322 stairs and causeway; 1356 Loa Speaker Nanea; 1472 Nalorakk; 1506 Nalorakk; 1536 Nalorakk; 1573 Nalorakk; 1603 Nalorakk; 1634 Nalorakk; 1666 Nalorakk |
| log yc | 39 first gather; 71 first gather; 191 second gather; 223 second gather; 314 third gather; 361 The Hoardmonger; 392 The Hoardmonger; 426 The Hoardmonger; 457 The Hoardmonger; 488 The Hoardmonger; 521 The Hoardmonger; 617 valley; 648 valley; 679 valley; 709 snow field; 757 snow field; 787 snow field; 818 snow field; 875 ridge; 907 ridge; 937 ridge; 967 ridge; 1031 Sentinel of Winter; 1062 Sentinel of Winter; 1098 Sentinel of Winter; 1129 Sentinel of Winter; 1162 Sentinel of Winter; 1229 stairs and causeway; 1265 stairs and causeway; 1315 stairs and causeway; 1346 stairs and causeway; 1389 Loa Speaker Nanea; 1517 Nalorakk; 1553 Nalorakk; 1585 Nalorakk; 1618 Nalorakk; 1648 Nalorakk; 1679 Nalorakk; 1709 Nalorakk |
| log yd | 37 first gather; 72 first gather; 112 second gather; 142 second gather; 173 second gather; 245 third gather; 277 The Hoardmonger; 309 The Hoardmonger; 339 The Hoardmonger; 373 The Hoardmonger; 404 The Hoardmonger; 435 The Hoardmonger; 466 The Hoardmonger; 498 The Hoardmonger; 565 valley; 600 valley; 632 snow field; 699 snow field; 733 snow field; 764 snow field; 870 ridge; 900 ridge; 930 ridge; 962 ridge; 1030 Sentinel of Winter; 1060 Sentinel of Winter; 1097 Sentinel of Winter; 1127 Sentinel of Winter; 1161 Sentinel of Winter; 1193 Sentinel of Winter; 1231 stairs and causeway; 1268 stairs and causeway; 1315 stairs and causeway; 1360 stairs and causeway; 1393 stairs and causeway; 1431 Loa Speaker Nanea; 1462 Loa Speaker Nanea; 1530 Nalorakk; 1563 Nalorakk; 1594 Nalorakk; 1631 Nalorakk; 1663 Nalorakk; 1693 Nalorakk; 1724 Nalorakk |
| log ye | 38 first gather; 69 first gather; 139 second gather; 171 second gather; 290 third gather; 329 The Hoardmonger; 360 The Hoardmonger; 394 The Hoardmonger; 425 The Hoardmonger; 455 The Hoardmonger; 486 The Hoardmonger; 556 valley; 587 valley; 618 valley; 649 snow field; 689 snow field; 721 snow field; 753 snow field; 783 snow field; 867 ridge; 897 ridge; 929 ridge; 960 ridge; 1026 Sentinel of Winter; 1058 Sentinel of Winter; 1093 Sentinel of Winter; 1123 Sentinel of Winter; 1157 Sentinel of Winter; 1189 Sentinel of Winter; 1234 stairs and causeway; 1266 stairs and causeway; 1318 stairs and causeway; 1349 stairs and causeway; 1381 stairs and causeway; 1412 Loa Speaker Nanea; 1446 Loa Speaker Nanea; 1522 Nalorakk; 1555 Nalorakk; 1586 Nalorakk; 1624 Nalorakk; 1655 Nalorakk; 1685 Nalorakk; 1716 Nalorakk |
| log yf | 42 first gather; 73 first gather; 134 second gather; 164 second gather; 240 third gather; 272 third gather; 334 The Hoardmonger; 366 The Hoardmonger; 397 The Hoardmonger; 432 The Hoardmonger; 463 The Hoardmonger; 495 The Hoardmonger; 526 The Hoardmonger; 595 valley; 627 valley; 660 valley; 691 snow field; 728 snow field; 759 snow field; 790 snow field; 847 ridge; 880 ridge; 913 ridge; 978 Sentinel of Winter; 1009 Sentinel of Winter; 1039 Sentinel of Winter; 1074 Sentinel of Winter; 1106 Sentinel of Winter; 1138 Sentinel of Winter; 1171 Sentinel of Winter; 1220 stairs and causeway; 1257 stairs and causeway; 1303 stairs and causeway; 1337 stairs and causeway; 1367 stairs and causeway; 1420 Loa Speaker Nanea; 1450 Loa Speaker Nanea; 1511 Nalorakk; 1545 Nalorakk; 1576 Nalorakk; 1612 Nalorakk; 1642 Nalorakk; 1673 Nalorakk; 1703 Nalorakk |
| log yg | 39 first gather; 73 first gather; 106 second gather; 137 second gather; 170 second gather; 277 The Hoardmonger; 309 The Hoardmonger; 339 The Hoardmonger; 374 The Hoardmonger; 405 The Hoardmonger; 437 The Hoardmonger; 468 The Hoardmonger; 528 valley; 559 valley; 592 snow field; 648 snow field; 679 snow field; 709 snow field; 770 ridge; 800 ridge; 832 ridge; 862 ridge; 927 Sentinel of Winter; 959 Sentinel of Winter; 994 Sentinel of Winter; 1025 Sentinel of Winter; 1058 Sentinel of Winter; 1091 Sentinel of Winter; 1146 stairs and causeway; 1181 stairs and causeway; 1234 stairs and causeway; 1267 stairs and causeway; 1298 stairs and causeway; 1349 Loa Speaker Nanea; 1380 Loa Speaker Nanea; 1450 Nalorakk; 1483 Nalorakk; 1514 Nalorakk; 1551 Nalorakk; 1581 Nalorakk; 1612 Nalorakk; 1643 Nalorakk |
| log yh | 40 first gather; 73 first gather; 104 second gather; 136 second gather; 167 second gather; 239 third gather; 295 The Hoardmonger; 327 The Hoardmonger; 362 The Hoardmonger; 392 The Hoardmonger; 423 The Hoardmonger; 454 The Hoardmonger; 488 The Hoardmonger; 548 valley; 580 valley; 621 snow field; 678 snow field; 708 snow field; 793 ridge; 826 ridge; 859 ridge; 904 Sentinel of Winter; 936 Sentinel of Winter; 968 Sentinel of Winter; 999 Sentinel of Winter; 1030 Sentinel of Winter; 1062 Sentinel of Winter; 1093 Sentinel of Winter; 1150 stairs and causeway; 1185 stairs and causeway; 1235 stairs and causeway; 1267 stairs and causeway; 1333 Loa Speaker Nanea; 1363 Loa Speaker Nanea; 1436 Nalorakk; 1468 Nalorakk; 1499 Nalorakk; 1535 Nalorakk; 1566 Nalorakk; 1596 Nalorakk |
| log yi | 41 first gather; 73 first gather; 105 second gather; 135 second gather; 168 second gather; 229 third gather; 260 The Hoardmonger; 290 The Hoardmonger; 322 The Hoardmonger; 356 The Hoardmonger; 386 The Hoardmonger; 416 The Hoardmonger; 447 The Hoardmonger; 477 The Hoardmonger; 533 valley; 564 valley; 595 valley; 628 snow field; 672 snow field; 703 snow field; 734 snow field; 788 ridge; 819 ridge; 850 ridge; 880 ridge; 922 Sentinel of Winter; 953 Sentinel of Winter; 983 Sentinel of Winter; 1019 Sentinel of Winter; 1051 Sentinel of Winter; 1084 Sentinel of Winter; 1114 Sentinel of Winter; 1157 stairs and causeway; 1192 stairs and causeway; 1242 stairs and causeway; 1272 stairs and causeway; 1302 stairs and causeway; 1342 Loa Speaker Nanea; 1373 Loa Speaker Nanea; 1462 Nalorakk; 1495 Nalorakk; 1525 Nalorakk; 1559 Nalorakk; 1589 Nalorakk; 1620 Nalorakk |
| log yj | 37 first gather; 70 first gather; 123 second gather; 157 second gather; 253 third gather; 285 The Hoardmonger; 316 The Hoardmonger; 346 The Hoardmonger; 379 The Hoardmonger; 411 The Hoardmonger; 441 The Hoardmonger; 471 The Hoardmonger; 503 The Hoardmonger; 555 valley; 586 valley; 618 valley; 649 snow field; 695 snow field; 727 snow field; 759 snow field; 806 ridge; 836 ridge; 867 ridge; 898 ridge; 960 Sentinel of Winter; 991 Sentinel of Winter; 1026 Sentinel of Winter; 1057 Sentinel of Winter; 1091 Sentinel of Winter; 1122 Sentinel of Winter; 1164 stairs and causeway; 1200 stairs and causeway; 1246 stairs and causeway; 1282 stairs and causeway; 1315 stairs and causeway; 1354 Loa Speaker Nanea; 1385 Loa Speaker Nanea; 1474 Nalorakk; 1511 Nalorakk; 1541 Nalorakk; 1575 Nalorakk; 1606 Nalorakk; 1638 Nalorakk; 1668 Nalorakk |
| log yk | 41 first gather; 73 first gather; 131 second gather; 167 second gather; 251 third gather; 282 The Hoardmonger; 312 The Hoardmonger; 343 The Hoardmonger; 374 The Hoardmonger; 405 The Hoardmonger; 435 The Hoardmonger; 466 The Hoardmonger; 497 The Hoardmonger; 542 valley; 576 valley; 616 snow field; 673 snow field; 704 snow field; 735 snow field; 790 ridge; 822 ridge; 853 ridge; 883 ridge; 931 Sentinel of Winter; 961 Sentinel of Winter; 991 Sentinel of Winter; 1027 Sentinel of Winter; 1059 Sentinel of Winter; 1091 Sentinel of Winter; 1123 Sentinel of Winter; 1172 stairs and causeway; 1206 stairs and causeway; 1257 stairs and causeway; 1290 stairs and causeway; 1323 stairs and causeway; 1362 Loa Speaker Nanea; 1392 Loa Speaker Nanea; 1472 Nalorakk; 1504 Nalorakk; 1535 Nalorakk; 1572 Nalorakk; 1602 Nalorakk; 1633 Nalorakk; 1665 Nalorakk; 1698 Nalorakk; 1750 Nalorakk |
| log yl | 41 first gather; 75 first gather; 129 second gather; 161 second gather; 196 second gather; 289 third gather; 327 The Hoardmonger; 357 The Hoardmonger; 393 The Hoardmonger; 424 The Hoardmonger; 455 The Hoardmonger; 486 The Hoardmonger; 517 The Hoardmonger; 594 valley; 627 valley; 667 snow field; 726 snow field; 758 snow field; 788 snow field; 844 ridge; 874 ridge; 906 ridge; 938 ridge; 1008 Sentinel of Winter; 1039 Sentinel of Winter; 1074 Sentinel of Winter; 1106 Sentinel of Winter; 1138 Sentinel of Winter; 1170 Sentinel of Winter; 1215 stairs and causeway; 1250 stairs and causeway; 1308 stairs and causeway; 1340 stairs and causeway; 1405 Loa Speaker Nanea; 1435 Loa Speaker Nanea; 1508 Nalorakk; 1542 Nalorakk; 1572 Nalorakk; 1609 Nalorakk; 1641 Nalorakk; 1672 Nalorakk; 1704 Nalorakk |
| log ym | 39 first gather; 72 first gather; 114 second gather; 144 second gather; 226 third gather; 278 The Hoardmonger; 310 The Hoardmonger; 344 The Hoardmonger; 375 The Hoardmonger; 406 The Hoardmonger; 436 The Hoardmonger; 469 The Hoardmonger; 523 valley; 556 valley; 590 valley; 623 valley; 699 snow field; 729 snow field; 761 snow field; 866 ridge; 899 ridge; 932 ridge; 962 ridge; 1017 Sentinel of Winter; 1047 Sentinel of Winter; 1084 Sentinel of Winter; 1114 Sentinel of Winter; 1148 Sentinel of Winter; 1178 Sentinel of Winter; 1232 stairs and causeway; 1267 stairs and causeway; 1318 stairs and causeway; 1348 stairs and causeway; 1379 stairs and causeway; 1428 Loa Speaker Nanea; 1458 Loa Speaker Nanea; 1540 Nalorakk; 1574 Nalorakk; 1604 Nalorakk; 1641 Nalorakk; 1672 Nalorakk; 1703 Nalorakk; 1735 Nalorakk |
| log yn | 38 first gather; 71 first gather; 102 second gather; 133 second gather; 167 second gather; 242 third gather; 280 third gather; 334 The Hoardmonger; 368 The Hoardmonger; 398 The Hoardmonger; 433 The Hoardmonger; 465 The Hoardmonger; 495 The Hoardmonger; 527 The Hoardmonger; 603 valley; 635 valley; 666 valley; 698 snow field; 749 snow field; 786 snow field; 818 snow field; 928 ridge; 960 ridge; 993 ridge; 1024 ridge; 1066 Sentinel of Winter; 1098 Sentinel of Winter; 1129 Sentinel of Winter; 1164 Sentinel of Winter; 1196 Sentinel of Winter; 1230 Sentinel of Winter; 1261 Sentinel of Winter; 1302 stairs and causeway; 1336 stairs and causeway; 1367 stairs and causeway; 1398 stairs and causeway; 1432 stairs and causeway; 1467 stairs and causeway; 1512 Loa Speaker Nanea; 1542 Loa Speaker Nanea; 1630 Nalorakk; 1664 Nalorakk; 1694 Nalorakk; 1731 Nalorakk; 1761 Nalorakk; 1792 Nalorakk |

### Shaman-Elemental: Ascendance, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 38 first gather; 158 second gather; 278 The Hoardmonger; 398 The Hoardmonger; 519 valley; 639 snow field; 771 ridge; 892 Sentinel of Winter; 1012 Sentinel of Winter; 1133 stairs and causeway; 1295 Nalorakk; 1415 Nalorakk |
| log ya | 42 first gather; 165 second gather; 355 The Hoardmonger; 475 The Hoardmonger; 582 valley; 720 snow field; 845 ridge; 990 Sentinel of Winter; 1111 Sentinel of Winter; 1199 stairs and causeway; 1489 Nalorakk; 1611 Nalorakk |
| log yb | 38 first gather; 163 second gather; 319 The Hoardmonger; 440 The Hoardmonger; 556 valley; 701 snow field; 822 ridge; 984 Sentinel of Winter; 1105 Sentinel of Winter; 1189 stairs and causeway; 1472 Nalorakk; 1593 Nalorakk |
| log yc | 39 first gather; 192 second gather; 366 The Hoardmonger; 487 The Hoardmonger; 618 valley; 759 snow field; 879 ridge; 1041 Sentinel of Winter; 1162 Sentinel of Winter; 1239 stairs and causeway; 1517 Nalorakk; 1639 Nalorakk |
| log yd | 38 first gather; 166 second gather; 315 The Hoardmonger; 435 The Hoardmonger; 565 valley; 700 snow field; 873 ridge; 1041 Sentinel of Winter; 1162 Sentinel of Winter; 1240 stairs and causeway; 1360 stairs and causeway; 1529 Nalorakk; 1652 Nalorakk |
| log ye | 38 first gather; 158 second gather; 334 The Hoardmonger; 455 The Hoardmonger; 556 valley; 692 snow field; 870 ridge; 1036 Sentinel of Winter; 1157 Sentinel of Winter; 1244 stairs and causeway; 1364 stairs and causeway; 1521 Nalorakk; 1644 Nalorakk |
| log yf | 42 first gather; 163 second gather; 372 The Hoardmonger; 493 The Hoardmonger; 595 valley; 730 snow field; 853 ridge; 1018 Sentinel of Winter; 1138 Sentinel of Winter; 1228 stairs and causeway; 1349 stairs and causeway; 1510 Nalorakk; 1633 Nalorakk |
| log yg | 40 first gather; 163 second gather; 315 The Hoardmonger; 435 The Hoardmonger; 528 valley; 651 snow field; 774 ridge; 938 Sentinel of Winter; 1059 Sentinel of Winter; 1155 stairs and causeway; 1275 stairs and causeway; 1450 Nalorakk; 1572 Nalorakk |
| log yh | 40 first gather; 162 second gather; 301 The Hoardmonger; 422 The Hoardmonger; 548 valley; 680 snow field; 801 ridge; 942 Sentinel of Winter; 1070 Sentinel of Winter; 1159 stairs and causeway; 1280 stairs and causeway; 1436 Nalorakk; 1556 Nalorakk |
| log yi | 41 first gather; 164 second gather; 295 The Hoardmonger; 415 The Hoardmonger; 537 valley; 673 snow field; 794 ridge; 963 Sentinel of Winter; 1089 Sentinel of Winter; 1166 stairs and causeway; 1290 stairs and causeway; 1462 Nalorakk; 1583 Nalorakk |
| log yj | 37 first gather; 158 second gather; 279 The Hoardmonger; 440 The Hoardmonger; 555 valley; 696 snow field; 817 ridge; 970 Sentinel of Winter; 1091 Sentinel of Winter; 1174 stairs and causeway; 1295 stairs and causeway; 1474 Nalorakk; 1595 Nalorakk |
| log yk | 42 first gather; 164 second gather; 315 The Hoardmonger; 435 The Hoardmonger; 542 valley; 677 snow field; 797 ridge; 970 Sentinel of Winter; 1091 Sentinel of Winter; 1181 stairs and causeway; 1304 stairs and causeway; 1472 Nalorakk; 1593 Nalorakk; 1722 Nalorakk |
| log yl | 41 first gather; 161 second gather; 334 The Hoardmonger; 455 The Hoardmonger; 594 valley; 727 snow field; 859 ridge; 1017 Sentinel of Winter; 1138 Sentinel of Winter; 1223 stairs and causeway; 1343 stairs and causeway; 1508 Nalorakk; 1630 Nalorakk |
| log ym | 39 first gather; 159 second gather; 285 The Hoardmonger; 405 The Hoardmonger; 528 valley; 701 snow field; 870 ridge; 1027 Sentinel of Winter; 1154 Sentinel of Winter; 1243 stairs and causeway; 1364 stairs and causeway; 1540 Nalorakk; 1662 Nalorakk |
| log yn | 38 first gather; 159 second gather; 374 The Hoardmonger; 495 The Hoardmonger; 603 valley; 753 snow field; 931 ridge; 1109 Sentinel of Winter; 1230 Sentinel of Winter; 1311 stairs and causeway; 1432 stairs and causeway; 1630 Nalorakk; 1753 Nalorakk |

### Shaman-Elemental: Stormkeeper, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 36 first gather; 76 first gather; 138 second gather; 170 second gather; 240 The Hoardmonger; 282 The Hoardmonger; 332 The Hoardmonger; 376 The Hoardmonger; 425 The Hoardmonger; 475 valley; 521 valley; 629 snow field; 671 snow field; 753 ridge; 792 ridge; 849 Sentinel of Winter; 889 Sentinel of Winter; 942 Sentinel of Winter; 992 Sentinel of Winter; 1104 stairs and causeway; 1150 stairs and causeway; 1199 Loa Speaker Nanea; 1246 Loa Speaker Nanea; 1298 Nalorakk; 1336 Nalorakk; 1386 Nalorakk; 1427 Nalorakk |
| log ya | 40 first gather; 74 first gather; 132 second gather; 163 second gather; 238 third gather; 316 The Hoardmonger; 359 The Hoardmonger; 411 The Hoardmonger; 454 The Hoardmonger; 500 The Hoardmonger; 581 valley; 616 valley; 663 snow field; 718 snow field; 755 snow field; 791 snow field; 844 ridge; 882 ridge; 948 Sentinel of Winter; 989 Sentinel of Winter; 1040 Sentinel of Winter; 1085 Sentinel of Winter; 1132 Sentinel of Winter; 1188 stairs and causeway; 1228 stairs and causeway; 1273 stairs and causeway; 1312 stairs and causeway; 1373 Loa Speaker Nanea; 1492 Nalorakk; 1532 Nalorakk; 1583 Nalorakk; 1624 Nalorakk; 1655 Nalorakk |
| log yb | 37 first gather; 74 first gather; 118 second gather; 162 second gather; 271 third gather; 324 The Hoardmonger; 377 The Hoardmonger; 426 The Hoardmonger; 472 The Hoardmonger; 554 valley; 595 valley; 632 valley; 698 snow field; 732 snow field; 819 ridge; 857 ridge; 892 ridge; 940 Sentinel of Winter; 981 Sentinel of Winter; 1034 Sentinel of Winter; 1076 Sentinel of Winter; 1123 Sentinel of Winter; 1177 stairs and causeway; 1215 stairs and causeway; 1263 stairs and causeway; 1303 stairs and causeway; 1359 Loa Speaker Nanea; 1474 Nalorakk; 1515 Nalorakk; 1565 Nalorakk; 1606 Nalorakk; 1650 Nalorakk |
| log yc | 38 first gather; 75 first gather; 190 second gather; 231 second gather; 313 third gather; 371 The Hoardmonger; 423 The Hoardmonger; 466 The Hoardmonger; 504 The Hoardmonger; 615 valley; 656 valley; 700 snow field; 756 snow field; 791 snow field; 874 ridge; 909 ridge; 1000 Sentinel of Winter; 1038 Sentinel of Winter; 1090 Sentinel of Winter; 1128 Sentinel of Winter; 1180 Sentinel of Winter; 1228 stairs and causeway; 1263 stairs and causeway; 1319 stairs and causeway; 1354 stairs and causeway; 1411 Loa Speaker Nanea; 1519 Nalorakk; 1611 Nalorakk; 1655 Nalorakk; 1699 Nalorakk |
| log yd | 36 first gather; 72 first gather; 120 second gather; 163 second gather; 244 third gather; 318 The Hoardmonger; 371 The Hoardmonger; 416 The Hoardmonger; 462 The Hoardmonger; 564 valley; 603 valley; 698 snow field; 742 snow field; 869 ridge; 912 ridge; 996 ridge; 1040 Sentinel of Winter; 1090 Sentinel of Winter; 1131 Sentinel of Winter; 1181 Sentinel of Winter; 1232 stairs and causeway; 1282 stairs and causeway; 1334 stairs and causeway; 1369 stairs and causeway; 1435 Loa Speaker Nanea; 1532 Nalorakk; 1573 Nalorakk; 1624 Nalorakk; 1670 Nalorakk; 1725 Nalorakk |
| log ye | 36 first gather; 70 first gather; 138 second gather; 175 second gather; 291 third gather; 338 The Hoardmonger; 390 The Hoardmonger; 432 The Hoardmonger; 478 The Hoardmonger; 555 valley; 581 valley; 610 valley; 688 snow field; 732 snow field; 775 snow field; 866 ridge; 909 ridge; 995 Sentinel of Winter; 1086 Sentinel of Winter; 1135 Sentinel of Winter; 1182 Sentinel of Winter; 1234 stairs and causeway; 1274 stairs and causeway; 1321 stairs and causeway; 1352 stairs and causeway; 1412 Loa Speaker Nanea; 1459 Loa Speaker Nanea; 1525 Nalorakk; 1571 Nalorakk; 1616 Nalorakk; 1659 Nalorakk; 1709 Nalorakk |
| log yf | 41 first gather; 81 first gather; 133 second gather; 170 second gather; 241 third gather; 333 The Hoardmonger; 376 The Hoardmonger; 427 The Hoardmonger; 474 The Hoardmonger; 514 The Hoardmonger; 594 valley; 623 valley; 667 snow field; 727 snow field; 759 snow field; 799 snow field; 852 ridge; 887 ridge; 976 Sentinel of Winter; 1017 Sentinel of Winter; 1070 Sentinel of Winter; 1111 Sentinel of Winter; 1158 Sentinel of Winter; 1218 stairs and causeway; 1260 stairs and causeway; 1309 stairs and causeway; 1355 stairs and causeway; 1409 Loa Speaker Nanea; 1445 Loa Speaker Nanea; 1513 Nalorakk; 1557 Nalorakk; 1604 Nalorakk; 1651 Nalorakk; 1704 Nalorakk |
| log yg | 38 first gather; 75 first gather; 121 second gather; 162 second gather; 277 The Hoardmonger; 320 The Hoardmonger; 369 The Hoardmonger; 415 The Hoardmonger; 452 The Hoardmonger; 527 valley; 564 valley; 601 snow field; 650 snow field; 687 snow field; 769 ridge; 807 ridge; 840 ridge; 896 Sentinel of Winter; 943 Sentinel of Winter; 988 Sentinel of Winter; 1031 Sentinel of Winter; 1075 Sentinel of Winter; 1145 stairs and causeway; 1192 stairs and causeway; 1238 stairs and causeway; 1284 stairs and causeway; 1352 Loa Speaker Nanea; 1452 Nalorakk; 1544 Nalorakk; 1591 Nalorakk; 1634 Nalorakk |
| log yh | 38 first gather; 76 first gather; 120 second gather; 161 second gather; 240 third gather; 306 The Hoardmonger; 356 The Hoardmonger; 402 The Hoardmonger; 454 The Hoardmonger; 547 valley; 587 valley; 626 snow field; 677 snow field; 711 snow field; 792 ridge; 839 ridge; 903 Sentinel of Winter; 940 Sentinel of Winter; 992 Sentinel of Winter; 1029 Sentinel of Winter; 1068 Sentinel of Winter; 1148 stairs and causeway; 1192 stairs and causeway; 1242 stairs and causeway; 1293 stairs and causeway; 1342 Loa Speaker Nanea; 1389 Loa Speaker Nanea; 1439 Nalorakk; 1478 Nalorakk; 1528 Nalorakk; 1575 Nalorakk |
| log yi | 39 first gather; 74 first gather; 120 second gather; 163 second gather; 228 third gather; 299 The Hoardmonger; 351 The Hoardmonger; 393 The Hoardmonger; 433 The Hoardmonger; 470 The Hoardmonger; 533 valley; 580 valley; 671 snow field; 709 snow field; 741 snow field; 796 ridge; 840 ridge; 921 Sentinel of Winter; 959 Sentinel of Winter; 1013 Sentinel of Winter; 1053 Sentinel of Winter; 1088 Sentinel of Winter; 1156 stairs and causeway; 1192 stairs and causeway; 1245 stairs and causeway; 1288 stairs and causeway; 1344 Loa Speaker Nanea; 1385 Loa Speaker Nanea; 1464 Nalorakk; 1552 Nalorakk; 1596 Nalorakk; 1638 Nalorakk |
| log yj | 36 first gather; 85 first gather; 132 second gather; 172 second gather; 254 third gather; 324 The Hoardmonger; 374 The Hoardmonger; 420 The Hoardmonger; 467 The Hoardmonger; 554 valley; 593 valley; 624 valley; 694 snow field; 725 snow field; 805 ridge; 844 ridge; 928 Sentinel of Winter; 969 Sentinel of Winter; 1019 Sentinel of Winter; 1063 Sentinel of Winter; 1109 Sentinel of Winter; 1163 stairs and causeway; 1209 stairs and causeway; 1257 stairs and causeway; 1304 stairs and causeway; 1358 Loa Speaker Nanea; 1404 Loa Speaker Nanea; 1477 Nalorakk; 1567 Nalorakk; 1614 Nalorakk; 1664 Nalorakk |
| log yk | 40 first gather; 77 first gather; 130 second gather; 176 second gather; 250 third gather; 320 The Hoardmonger; 372 The Hoardmonger; 418 The Hoardmonger; 461 The Hoardmonger; 541 valley; 581 valley; 673 snow field; 789 ridge; 839 ridge; 929 Sentinel of Winter; 978 Sentinel of Winter; 1028 Sentinel of Winter; 1076 Sentinel of Winter; 1122 Sentinel of Winter; 1174 stairs and causeway; 1218 stairs and causeway; 1265 stairs and causeway; 1303 stairs and causeway; 1364 Loa Speaker Nanea; 1411 Loa Speaker Nanea; 1475 Nalorakk; 1521 Nalorakk; 1564 Nalorakk; 1611 Nalorakk; 1664 Nalorakk; 1721 Nalorakk; 1771 Nalorakk |
| log yl | 39 first gather; 81 first gather; 128 second gather; 172 second gather; 288 third gather; 338 The Hoardmonger; 387 The Hoardmonger; 430 The Hoardmonger; 470 The Hoardmonger; 520 The Hoardmonger; 593 valley; 631 valley; 725 snow field; 765 snow field; 843 ridge; 887 ridge; 974 Sentinel of Winter; 1015 Sentinel of Winter; 1068 Sentinel of Winter; 1111 Sentinel of Winter; 1155 Sentinel of Winter; 1214 stairs and causeway; 1251 stairs and causeway; 1311 stairs and causeway; 1357 stairs and causeway; 1408 Loa Speaker Nanea; 1447 Loa Speaker Nanea; 1511 Nalorakk; 1552 Nalorakk; 1602 Nalorakk; 1641 Nalorakk; 1686 Nalorakk |
| log ym | 38 first gather; 70 first gather; 113 second gather; 147 second gather; 227 third gather; 290 The Hoardmonger; 342 The Hoardmonger; 382 The Hoardmonger; 428 The Hoardmonger; 469 The Hoardmonger; 526 valley; 573 valley; 698 snow field; 748 snow field; 865 ridge; 902 ridge; 947 ridge; 1024 Sentinel of Winter; 1077 Sentinel of Winter; 1112 Sentinel of Winter; 1153 Sentinel of Winter; 1231 stairs and causeway; 1278 stairs and causeway; 1350 stairs and causeway; 1386 stairs and causeway; 1433 Loa Speaker Nanea; 1543 Nalorakk; 1591 Nalorakk; 1640 Nalorakk; 1672 Nalorakk; 1728 Nalorakk |
| log yn | 37 first gather; 81 first gather; 121 second gather; 167 second gather; 243 third gather; 288 third gather; 378 The Hoardmonger; 430 The Hoardmonger; 474 The Hoardmonger; 524 The Hoardmonger; 602 valley; 642 valley; 749 snow field; 790 snow field; 926 ridge; 967 ridge; 1012 ridge; 1065 Sentinel of Winter; 1108 Sentinel of Winter; 1158 Sentinel of Winter; 1201 Sentinel of Winter; 1245 Sentinel of Winter; 1301 stairs and causeway; 1344 stairs and causeway; 1390 stairs and causeway; 1434 stairs and causeway; 1514 Loa Speaker Nanea; 1633 Nalorakk; 1673 Nalorakk; 1724 Nalorakk; 1770 Nalorakk; 1808 Nalorakk |

### Warrior-Arms: damage potion, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 29 first gather (Liquid Luster); 332 The Hoardmonger (Liquid Luster); 633 snow field (Liquid Luster); 969 Sentinel of Winter (Liquid Luster); 1297 Nalorakk (Liquid Luster) |
| log ya | 43 first gather (Liquid Luster); 408 The Hoardmonger (Liquid Luster); 718 snow field (Liquid Luster); 1065 Sentinel of Winter (Liquid Luster); 1193 stairs and causeway (Liquid Luster); 1497 Nalorakk (Liquid Luster) |
| log yb | 36 first gather (Liquid Luster); 376 The Hoardmonger (Liquid Luster); 699 snow field (Liquid Luster); 1060 Sentinel of Winter (Liquid Luster); 1183 stairs and causeway (Liquid Luster); 1483 Nalorakk (Liquid Luster) |
| log yc | 36 first gather (Liquid Luster); 420 The Hoardmonger (Liquid Luster); 757 snow field (Liquid Luster); 1117 Sentinel of Winter (Liquid Luster); 1234 stairs and causeway (Liquid Luster); 1534 Nalorakk (Liquid Luster) |
| log yd | 36 first gather (Liquid Luster); 368 The Hoardmonger (Liquid Luster); 705 snow field (Liquid Luster); 1116 Sentinel of Winter (Liquid Luster); 1238 stairs and causeway (Liquid Luster); 1538 Nalorakk (Liquid Luster) |
| log ye | 36 first gather (Liquid Luster); 387 The Hoardmonger (Liquid Luster); 692 snow field (Liquid Luster); 1112 Sentinel of Winter (Liquid Luster); 1241 stairs and causeway (Liquid Luster); 1541 Nalorakk (Liquid Luster) |
| log yf | 40 first gather (Liquid Luster); 426 The Hoardmonger (Liquid Luster); 728 snow field (Liquid Luster); 1094 Sentinel of Winter (Liquid Luster); 1224 stairs and causeway (Liquid Luster); 1524 Nalorakk (Liquid Luster) |
| log yg | 39 first gather (Liquid Luster); 368 The Hoardmonger (Liquid Luster); 654 snow field (Liquid Luster); 1013 Sentinel of Winter (Liquid Luster); 1153 stairs and causeway (Liquid Luster); 1453 Nalorakk (Liquid Luster) |
| log yh | 38 first gather (Liquid Luster); 355 The Hoardmonger (Liquid Luster); 685 snow field (Liquid Luster); 1018 Sentinel of Winter (Liquid Luster); 1154 stairs and causeway (Liquid Luster); 1454 Nalorakk (Liquid Luster) |
| log yi | 39 first gather (Liquid Luster); 349 The Hoardmonger (Liquid Luster); 679 snow field (Liquid Luster); 1039 Sentinel of Winter (Liquid Luster); 1162 stairs and causeway (Liquid Luster); 1462 Nalorakk (Liquid Luster) |
| log yj | 35 first gather (Liquid Luster); 374 The Hoardmonger (Liquid Luster); 699 snow field (Liquid Luster); 1046 Sentinel of Winter (Liquid Luster); 1170 stairs and causeway (Liquid Luster); 1473 Nalorakk (Liquid Luster) |
| log yk | 40 first gather (Liquid Luster); 368 The Hoardmonger (Liquid Luster); 675 snow field (Liquid Luster); 1047 Sentinel of Winter (Liquid Luster); 1178 stairs and causeway (Liquid Luster); 1478 Nalorakk (Liquid Luster) |
| log yl | 39 first gather (Liquid Luster); 386 The Hoardmonger (Liquid Luster); 735 snow field (Liquid Luster); 1094 Sentinel of Winter (Liquid Luster); 1219 stairs and causeway (Liquid Luster); 1519 Nalorakk (Liquid Luster) |
| log ym | 36 first gather (Liquid Luster); 338 The Hoardmonger (Liquid Luster); 699 snow field (Liquid Luster); 1103 Sentinel of Winter (Liquid Luster); 1237 stairs and causeway (Liquid Luster); 1540 Nalorakk (Liquid Luster) |
| log yn | 37 first gather (Liquid Luster); 427 The Hoardmonger (Liquid Luster); 756 snow field (Liquid Luster); 1184 Sentinel of Winter (Liquid Luster); 1307 stairs and causeway (Liquid Luster); 1629 Nalorakk (Liquid Luster) |

### Warrior-Arms: Avatar, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 36 first gather; 136 second gather; 240 The Hoardmonger; 313 The Hoardmonger; 378 The Hoardmonger; 483 valley; 632 snow field; 752 ridge; 852 Sentinel of Winter; 927 Sentinel of Winter; 983 Sentinel of Winter; 1105 stairs and causeway; 1174 Loa Speaker Nanea; 1236 Loa Speaker Nanea; 1303 Nalorakk; 1367 Nalorakk; 1428 Nalorakk |
| log ya | 43 first gather; 133 second gather; 316 The Hoardmonger; 455 The Hoardmonger; 507 The Hoardmonger; 579 valley; 717 snow field; 839 ridge; 904 ridge; 1023 Sentinel of Winter; 1081 Sentinel of Winter; 1139 Sentinel of Winter; 1234 stairs and causeway; 1309 stairs and causeway; 1384 Loa Speaker Nanea; 1497 Nalorakk; 1561 Nalorakk; 1623 Nalorakk |
| log yb | 38 first gather; 119 second gather; 267 third gather; 356 The Hoardmonger; 420 The Hoardmonger; 476 The Hoardmonger; 553 valley; 618 valley; 699 snow field; 826 ridge; 889 ridge; 1018 Sentinel of Winter; 1077 Sentinel of Winter; 1130 Sentinel of Winter; 1260 stairs and causeway; 1327 stairs and causeway; 1393 Loa Speaker Nanea; 1475 Nalorakk; 1606 Nalorakk; 1662 Nalorakk |
| log yc | 36 first gather; 189 second gather; 307 third gather; 374 The Hoardmonger; 467 The Hoardmonger; 519 The Hoardmonger; 614 valley; 681 valley; 756 snow field; 874 ridge; 937 ridge; 1075 Sentinel of Winter; 1137 Sentinel of Winter; 1187 Sentinel of Winter; 1320 stairs and causeway; 1391 Loa Speaker Nanea; 1454 Loa Speaker Nanea; 1529 Nalorakk; 1651 Nalorakk; 1719 Nalorakk |
| log yd | 38 first gather; 111 second gather; 274 The Hoardmonger; 416 The Hoardmonger; 467 The Hoardmonger; 563 valley; 705 snow field; 869 ridge; 934 ridge; 1074 Sentinel of Winter; 1134 Sentinel of Winter; 1190 Sentinel of Winter; 1331 stairs and causeway; 1396 stairs and causeway; 1467 Loa Speaker Nanea; 1537 Nalorakk; 1666 Nalorakk; 1717 Nalorakk |
| log ye | 37 first gather; 138 second gather; 295 The Hoardmonger; 370 The Hoardmonger; 434 The Hoardmonger; 485 The Hoardmonger; 560 valley; 692 snow field; 865 ridge; 931 ridge; 1071 Sentinel of Winter; 1127 Sentinel of Winter; 1184 Sentinel of Winter; 1279 stairs and causeway; 1355 stairs and causeway; 1417 Loa Speaker Nanea; 1474 Loa Speaker Nanea; 1562 Nalorakk; 1656 Nalorakk; 1709 Nalorakk |
| log yf | 41 first gather; 132 second gather; 240 third gather; 334 The Hoardmonger; 472 The Hoardmonger; 589 valley; 728 snow field; 847 ridge; 977 Sentinel of Winter; 1052 Sentinel of Winter; 1110 Sentinel of Winter; 1166 Sentinel of Winter; 1235 stairs and causeway; 1305 stairs and causeway; 1408 Loa Speaker Nanea; 1514 Nalorakk; 1582 Nalorakk; 1650 Nalorakk |
| log yg | 39 first gather; 116 second gather; 276 The Hoardmonger; 416 The Hoardmonger; 526 valley; 654 snow field; 772 ridge; 839 ridge; 972 Sentinel of Winter; 1036 Sentinel of Winter; 1089 Sentinel of Winter; 1158 stairs and causeway; 1234 stairs and causeway; 1299 stairs and causeway; 1388 Loa Speaker Nanea; 1459 Nalorakk; 1588 Nalorakk; 1645 Nalorakk |
| log yh | 39 first gather; 120 second gather; 262 The Hoardmonger; 402 The Hoardmonger; 463 The Hoardmonger; 547 valley; 677 snow field; 792 ridge; 902 Sentinel of Winter; 977 Sentinel of Winter; 1037 Sentinel of Winter; 1088 Sentinel of Winter; 1159 stairs and causeway; 1235 stairs and causeway; 1333 Loa Speaker Nanea; 1442 Nalorakk; 1503 Nalorakk; 1571 Nalorakk |
| log yi | 39 first gather; 118 second gather; 235 third gather; 302 The Hoardmonger; 397 The Hoardmonger; 535 valley; 671 snow field; 791 ridge; 859 ridge; 997 Sentinel of Winter; 1055 Sentinel of Winter; 1105 Sentinel of Winter; 1243 stairs and causeway; 1342 Loa Speaker Nanea; 1465 Nalorakk; 1530 Nalorakk; 1598 Nalorakk |
| log yj | 36 first gather; 125 second gather; 258 third gather; 325 The Hoardmonger; 420 The Hoardmonger; 474 The Hoardmonger; 552 valley; 618 valley; 700 snow field; 805 ridge; 874 ridge; 1004 Sentinel of Winter; 1068 Sentinel of Winter; 1122 Sentinel of Winter; 1253 stairs and causeway; 1363 Loa Speaker Nanea; 1477 Nalorakk; 1548 Nalorakk; 1613 Nalorakk; 1674 Nalorakk |
| log yk | 41 first gather; 131 second gather; 251 third gather; 319 The Hoardmonger; 415 The Hoardmonger; 470 The Hoardmonger; 541 valley; 675 snow field; 793 ridge; 857 ridge; 929 Sentinel of Winter; 1005 Sentinel of Winter; 1065 Sentinel of Winter; 1122 Sentinel of Winter; 1216 stairs and causeway; 1292 stairs and causeway; 1367 Loa Speaker Nanea |
| log yl | 40 first gather; 127 second gather; 195 second gather; 293 The Hoardmonger; 433 The Hoardmonger; 492 The Hoardmonger; 592 valley; 735 snow field; 843 ridge; 909 ridge; 1052 Sentinel of Winter; 1110 Sentinel of Winter; 1167 Sentinel of Winter; 1310 stairs and causeway; 1388 Loa Speaker Nanea; 1449 Loa Speaker Nanea; 1549 Nalorakk; 1648 Nalorakk |
| log ym | 37 first gather; 114 second gather; 247 The Hoardmonger; 385 The Hoardmonger; 440 The Hoardmonger; 524 valley; 593 valley; 698 snow field; 866 ridge; 933 ridge; 1061 Sentinel of Winter; 1119 Sentinel of Winter; 1175 Sentinel of Winter; 1247 stairs and causeway; 1324 stairs and causeway; 1431 Loa Speaker Nanea; 1489 Loa Speaker Nanea; 1580 Nalorakk; 1679 Nalorakk; 1735 Nalorakk |
| log yn | 37 first gather; 126 second gather; 335 The Hoardmonger; 474 The Hoardmonger; 526 The Hoardmonger; 602 valley; 756 snow field; 939 ridge; 1066 Sentinel of Winter; 1142 Sentinel of Winter; 1205 Sentinel of Winter; 1254 Sentinel of Winter; 1355 stairs and causeway; 1421 stairs and causeway; 1516 Loa Speaker Nanea; 1641 Nalorakk; 1704 Nalorakk; 1775 Nalorakk |

### Warrior-Arms: Bladestorm, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 38 first gather; 63 first gather; 78 first gather; 138 second gather; 168 second gather; 240 The Hoardmonger; 257 The Hoardmonger; 293 The Hoardmonger; 318 The Hoardmonger; 348 The Hoardmonger; 379 The Hoardmonger; 408 The Hoardmonger; 483 valley; 498 valley; 518 valley; 547 valley; 598 snow field; 635 snow field; 662 snow field; 692 snow field; 754 ridge; 783 ridge; 799 ridge; 860 Sentinel of Winter; 886 Sentinel of Winter; 920 Sentinel of Winter; 956 Sentinel of Winter; 986 Sentinel of Winter; 1011 Sentinel of Winter; 1029 Sentinel of Winter; 1109 stairs and causeway; 1139 stairs and causeway; 1175 Loa Speaker Nanea; 1207 Loa Speaker Nanea; 1236 Loa Speaker Nanea; 1303 Nalorakk; 1323 Nalorakk; 1335 Nalorakk; 1369 Nalorakk; 1402 Nalorakk; 1428 Nalorakk; 1455 Nalorakk |
| log ya | 44 first gather; 61 first gather; 78 first gather; 94 first gather; 139 second gather; 157 second gather; 172 second gather; 317 The Hoardmonger; 369 The Hoardmonger; 399 The Hoardmonger; 456 The Hoardmonger; 485 The Hoardmonger; 511 The Hoardmonger; 580 valley; 597 valley; 619 valley; 983 Sentinel of Winter; 1053 Sentinel of Winter; 1084 Sentinel of Winter; 1099 Sentinel of Winter; 1120 Sentinel of Winter; 1150 Sentinel of Winter; 1205 stairs and causeway; 1235 stairs and causeway; 1276 stairs and causeway; 1300 stairs and causeway; 1321 stairs and causeway; 1370 Loa Speaker Nanea; 1403 Loa Speaker Nanea; 1498 Nalorakk; 1522 Nalorakk; 1538 Nalorakk; 1566 Nalorakk; 1583 Nalorakk; 1600 Nalorakk; 1625 Nalorakk; 1654 Nalorakk |
| log yb | 43 first gather; 58 first gather; 73 first gather; 120 second gather; 137 second gather; 153 second gather; 277 third gather; 306 The Hoardmonger; 335 The Hoardmonger; 360 The Hoardmonger; 388 The Hoardmonger; 421 The Hoardmonger; 451 The Hoardmonger; 477 The Hoardmonger; 494 The Hoardmonger; 511 The Hoardmonger; 560 valley; 585 valley; 601 valley; 621 valley; 729 snow field; 883 ridge; 945 Sentinel of Winter; 978 Sentinel of Winter; 1019 Sentinel of Winter; 1048 Sentinel of Winter; 1080 Sentinel of Winter; 1131 Sentinel of Winter; 1190 stairs and causeway; 1203 stairs and causeway; 1265 stairs and causeway; 1289 stairs and causeway; 1315 stairs and causeway; 1346 Loa Speaker Nanea; 1396 Loa Speaker Nanea; 1478 Nalorakk; 1514 Nalorakk; 1580 Nalorakk; 1607 Nalorakk; 1639 Nalorakk; 1667 Nalorakk |
| log yc | 38 first gather; 68 first gather; 85 first gather; 190 second gather; 221 second gather; 309 third gather; 381 The Hoardmonger; 469 The Hoardmonger; 496 The Hoardmonger; 526 The Hoardmonger; 615 valley; 634 valley; 651 valley; 662 valley; 893 ridge; 908 ridge; 928 ridge; 1004 Sentinel of Winter; 1035 Sentinel of Winter; 1076 Sentinel of Winter; 1107 Sentinel of Winter; 1133 Sentinel of Winter; 1163 Sentinel of Winter; 1187 Sentinel of Winter; 1250 stairs and causeway; 1321 stairs and causeway; 1345 stairs and causeway; 1392 Loa Speaker Nanea; 1420 Loa Speaker Nanea; 1455 Loa Speaker Nanea; 1521 Nalorakk; 1550 Nalorakk; 1593 Nalorakk; 1626 Nalorakk; 1664 Nalorakk; 1686 Nalorakk; 1721 Nalorakk |
| log yd | 39 first gather; 51 first gather; 70 first gather; 112 second gather; 135 second gather; 157 second gather; 235 third gather; 328 The Hoardmonger; 354 The Hoardmonger; 417 The Hoardmonger; 444 The Hoardmonger; 479 The Hoardmonger; 502 The Hoardmonger; 576 valley; 598 valley; 616 valley; 999 Sentinel of Winter; 1034 Sentinel of Winter; 1050 Sentinel of Winter; 1076 Sentinel of Winter; 1105 Sentinel of Winter; 1135 Sentinel of Winter; 1162 Sentinel of Winter; 1186 Sentinel of Winter; 1241 stairs and causeway; 1261 stairs and causeway; 1289 stairs and causeway; 1335 stairs and causeway; 1360 stairs and causeway; 1375 stairs and causeway; 1436 Loa Speaker Nanea; 1468 Loa Speaker Nanea; 1526 Loa Speaker Nanea; 1541 Nalorakk; 1563 Nalorakk; 1574 Nalorakk; 1590 Nalorakk; 1605 Nalorakk; 1669 Nalorakk; 1693 Nalorakk; 1719 Nalorakk |
| log ye | 38 first gather; 59 first gather; 76 first gather; 144 second gather; 160 second gather; 180 second gather; 296 The Hoardmonger; 348 The Hoardmonger; 379 The Hoardmonger; 405 The Hoardmonger; 435 The Hoardmonger; 464 The Hoardmonger; 489 The Hoardmonger; 556 valley; 589 valley; 606 valley; 999 Sentinel of Winter; 1030 Sentinel of Winter; 1071 Sentinel of Winter; 1102 Sentinel of Winter; 1128 Sentinel of Winter; 1144 Sentinel of Winter; 1164 Sentinel of Winter; 1195 Sentinel of Winter; 1252 stairs and causeway; 1281 stairs and causeway; 1323 stairs and causeway; 1347 stairs and causeway; 1363 stairs and causeway; 1412 Loa Speaker Nanea; 1436 Loa Speaker Nanea; 1463 Loa Speaker Nanea; 1526 Nalorakk; 1556 Nalorakk; 1572 Nalorakk; 1632 Nalorakk; 1659 Nalorakk; 1686 Nalorakk |
| log yf | 43 first gather; 61 first gather; 76 first gather; 133 second gather; 155 second gather; 170 second gather; 242 third gather; 275 third gather; 387 The Hoardmonger; 417 The Hoardmonger; 473 The Hoardmonger; 504 The Hoardmonger; 591 valley; 614 valley; 632 valley; 647 valley; 864 ridge; 980 Sentinel of Winter; 1012 Sentinel of Winter; 1052 Sentinel of Winter; 1083 Sentinel of Winter; 1111 Sentinel of Winter; 1141 Sentinel of Winter; 1167 Sentinel of Winter; 1231 stairs and causeway; 1262 stairs and causeway; 1310 stairs and causeway; 1326 stairs and causeway; 1342 stairs and causeway; 1358 stairs and causeway; 1414 Loa Speaker Nanea; 1442 Loa Speaker Nanea; 1515 Nalorakk; 1543 Nalorakk; 1556 Nalorakk; 1584 Nalorakk; 1620 Nalorakk; 1652 Nalorakk |
| log yg | 40 first gather; 53 first gather; 74 first gather; 118 second gather; 134 second gather; 159 second gather; 174 second gather; 277 The Hoardmonger; 330 The Hoardmonger; 357 The Hoardmonger; 417 The Hoardmonger; 449 The Hoardmonger; 527 valley; 543 valley; 563 valley; 900 Sentinel of Winter; 931 Sentinel of Winter; 972 Sentinel of Winter; 1007 Sentinel of Winter; 1032 Sentinel of Winter; 1058 Sentinel of Winter; 1085 Sentinel of Winter; 1159 stairs and causeway; 1181 stairs and causeway; 1198 stairs and causeway; 1238 stairs and causeway; 1262 stairs and causeway; 1282 stairs and causeway; 1301 stairs and causeway; 1361 Loa Speaker Nanea; 1390 Loa Speaker Nanea; 1453 Nalorakk; 1483 Nalorakk; 1502 Nalorakk; 1559 Nalorakk; 1597 Nalorakk; 1619 Nalorakk; 1646 Nalorakk |
| log yh | 43 first gather; 65 first gather; 77 first gather; 121 second gather; 136 second gather; 162 second gather; 264 The Hoardmonger; 316 The Hoardmonger; 403 The Hoardmonger; 464 The Hoardmonger; 492 The Hoardmonger; 548 valley; 564 valley; 582 valley; 603 valley; 714 snow field; 730 snow field; 844 ridge; 908 Sentinel of Winter; 936 Sentinel of Winter; 1006 Sentinel of Winter; 1039 Sentinel of Winter; 1069 Sentinel of Winter; 1103 Sentinel of Winter; 1167 stairs and causeway; 1195 stairs and causeway; 1242 stairs and causeway; 1264 stairs and causeway; 1279 stairs and causeway; 1335 Loa Speaker Nanea; 1368 Loa Speaker Nanea; 1444 Nalorakk; 1469 Nalorakk; 1508 Nalorakk; 1544 Nalorakk; 1573 Nalorakk; 1602 Nalorakk |
| log yi | 42 first gather; 57 first gather; 73 first gather; 86 first gather; 119 second gather; 137 second gather; 165 second gather; 237 third gather; 271 The Hoardmonger; 310 The Hoardmonger; 340 The Hoardmonger; 398 The Hoardmonger; 425 The Hoardmonger; 536 valley; 557 valley; 573 valley; 592 valley; 697 snow field; 714 snow field; 803 ridge; 925 Sentinel of Winter; 956 Sentinel of Winter; 997 Sentinel of Winter; 1030 Sentinel of Winter; 1075 Sentinel of Winter; 1107 Sentinel of Winter; 1174 stairs and causeway; 1248 stairs and causeway; 1280 stairs and causeway; 1300 stairs and causeway; 1344 Loa Speaker Nanea; 1375 Loa Speaker Nanea; 1466 Nalorakk; 1490 Nalorakk; 1506 Nalorakk; 1532 Nalorakk; 1567 Nalorakk; 1599 Nalorakk |
| log yj | 38 first gather; 55 first gather; 70 first gather; 85 first gather; 135 second gather; 159 second gather; 170 second gather; 259 third gather; 335 The Hoardmonger; 360 The Hoardmonger; 422 The Hoardmonger; 450 The Hoardmonger; 480 The Hoardmonger; 504 The Hoardmonger; 564 valley; 586 valley; 599 valley; 621 valley; 931 Sentinel of Winter; 963 Sentinel of Winter; 1006 Sentinel of Winter; 1034 Sentinel of Winter; 1069 Sentinel of Winter; 1101 Sentinel of Winter; 1126 Sentinel of Winter; 1184 stairs and causeway; 1196 stairs and causeway; 1258 stairs and causeway; 1281 stairs and causeway; 1298 stairs and causeway; 1358 Loa Speaker Nanea; 1397 Loa Speaker Nanea; 1478 Nalorakk; 1489 Nalorakk; 1516 Nalorakk; 1536 Nalorakk; 1584 Nalorakk; 1615 Nalorakk; 1644 Nalorakk; 1684 Nalorakk |
| log yk | 42 first gather; 60 first gather; 74 first gather; 86 first gather; 132 second gather; 163 second gather; 183 second gather; 253 third gather; 330 The Hoardmonger; 355 The Hoardmonger; 416 The Hoardmonger; 444 The Hoardmonger; 471 The Hoardmonger; 543 valley; 578 valley; 594 valley; 933 Sentinel of Winter; 965 Sentinel of Winter; 1036 Sentinel of Winter; 1068 Sentinel of Winter; 1088 Sentinel of Winter; 1124 Sentinel of Winter; 1182 stairs and causeway; 1205 stairs and causeway; 1226 stairs and causeway; 1286 stairs and causeway; 1306 stairs and causeway; 1368 Loa Speaker Nanea; 1402 Loa Speaker Nanea |
| log yl | 42 first gather; 60 first gather; 77 first gather; 128 second gather; 143 second gather; 163 second gather; 179 second gather; 294 The Hoardmonger; 347 The Hoardmonger; 373 The Hoardmonger; 434 The Hoardmonger; 468 The Hoardmonger; 500 The Hoardmonger; 521 The Hoardmonger; 593 valley; 606 valley; 628 valley; 644 valley; 743 snow field; 978 Sentinel of Winter; 1011 Sentinel of Winter; 1082 Sentinel of Winter; 1111 Sentinel of Winter; 1127 Sentinel of Winter; 1169 Sentinel of Winter; 1229 stairs and causeway; 1248 stairs and causeway; 1311 stairs and causeway; 1337 stairs and causeway; 1390 Loa Speaker Nanea; 1427 Loa Speaker Nanea; 1455 Loa Speaker Nanea; 1512 Nalorakk; 1545 Nalorakk; 1567 Nalorakk; 1618 Nalorakk; 1651 Nalorakk |
| log ym | 39 first gather; 54 first gather; 70 first gather; 115 second gather; 149 second gather; 164 second gather; 248 The Hoardmonger; 299 The Hoardmonger; 325 The Hoardmonger; 387 The Hoardmonger; 441 The Hoardmonger; 525 valley; 541 valley; 562 valley; 578 valley; 598 valley; 618 valley; 991 Sentinel of Winter; 1021 Sentinel of Winter; 1036 Sentinel of Winter; 1091 Sentinel of Winter; 1122 Sentinel of Winter; 1155 Sentinel of Winter; 1184 Sentinel of Winter; 1249 stairs and causeway; 1269 stairs and causeway; 1284 stairs and causeway; 1346 stairs and causeway; 1361 stairs and causeway; 1376 stairs and causeway; 1435 Loa Speaker Nanea; 1464 Loa Speaker Nanea; 1544 Nalorakk; 1575 Nalorakk; 1595 Nalorakk; 1649 Nalorakk; 1681 Nalorakk; 1736 Nalorakk |
| log yn | 39 first gather; 51 first gather; 69 first gather; 84 first gather; 127 second gather; 144 second gather; 164 second gather; 337 The Hoardmonger; 388 The Hoardmonger; 414 The Hoardmonger; 475 The Hoardmonger; 503 The Hoardmonger; 533 The Hoardmonger; 603 valley; 629 valley; 647 valley; 663 valley; 808 snow field; 940 ridge; 1068 Sentinel of Winter; 1102 Sentinel of Winter; 1143 Sentinel of Winter; 1172 Sentinel of Winter; 1201 Sentinel of Winter; 1218 Sentinel of Winter; 1254 Sentinel of Winter; 1313 stairs and causeway; 1360 stairs and causeway; 1404 stairs and causeway; 1428 stairs and causeway; 1451 stairs and causeway; 1469 stairs and causeway; 1522 Loa Speaker Nanea; 1545 Loa Speaker Nanea; 1575 Loa Speaker Nanea; 1642 Nalorakk; 1661 Nalorakk; 1683 Nalorakk; 1709 Nalorakk; 1744 Nalorakk; 1778 Nalorakk; 1807 Nalorakk |

### Warrior-Arms: Colossus Smash, every use (second of the key, place)

| side | uses |
|---|---|
| log 22980036 | 36 first gather; 61 first gather; 136 second gather; 164 second gather; 239 The Hoardmonger; 281 The Hoardmonger; 314 The Hoardmonger; 347 The Hoardmonger; 378 The Hoardmonger; 405 The Hoardmonger; 432 The Hoardmonger; 482 valley; 517 valley; 546 valley; 597 snow field; 631 snow field; 661 snow field; 691 snow field; 752 ridge; 782 ridge; 851 Sentinel of Winter; 884 Sentinel of Winter; 919 Sentinel of Winter; 954 Sentinel of Winter; 983 Sentinel of Winter; 1009 Sentinel of Winter; 1104 stairs and causeway; 1137 stairs and causeway; 1174 Loa Speaker Nanea; 1205 Loa Speaker Nanea; 1235 Loa Speaker Nanea; 1302 Nalorakk; 1333 Nalorakk; 1366 Nalorakk; 1401 Nalorakk; 1427 Nalorakk; 1452 Nalorakk |
| log ya | 43 first gather; 77 first gather; 133 second gather; 168 second gather; 316 The Hoardmonger; 357 The Hoardmonger; 390 The Hoardmonger; 455 The Hoardmonger; 482 The Hoardmonger; 506 The Hoardmonger; 532 The Hoardmonger; 579 valley; 616 valley; 717 snow field; 750 snow field; 874 ridge; 904 ridge; 948 Sentinel of Winter; 980 Sentinel of Winter; 1051 Sentinel of Winter; 1081 Sentinel of Winter; 1113 Sentinel of Winter; 1138 Sentinel of Winter; 1201 stairs and causeway; 1234 stairs and causeway; 1274 stairs and causeway; 1309 stairs and causeway; 1352 Loa Speaker Nanea; 1384 Loa Speaker Nanea; 1415 Loa Speaker Nanea; 1497 Nalorakk; 1529 Nalorakk; 1561 Nalorakk; 1597 Nalorakk; 1624 Nalorakk; 1650 Nalorakk |
| log yb | 38 first gather; 68 first gather; 119 second gather; 152 second gather; 267 third gather; 323 The Hoardmonger; 356 The Hoardmonger; 387 The Hoardmonger; 420 The Hoardmonger; 449 The Hoardmonger; 476 The Hoardmonger; 508 The Hoardmonger; 553 valley; 584 valley; 618 valley; 699 snow field; 728 snow field; 826 ridge; 859 ridge; 889 ridge; 941 Sentinel of Winter; 976 Sentinel of Winter; 1046 Sentinel of Winter; 1075 Sentinel of Winter; 1104 Sentinel of Winter; 1129 Sentinel of Winter; 1189 stairs and causeway; 1260 stairs and causeway; 1298 stairs and causeway; 1327 stairs and causeway; 1361 Loa Speaker Nanea; 1393 Loa Speaker Nanea; 1418 Loa Speaker Nanea; 1474 Nalorakk; 1511 Nalorakk; 1578 Nalorakk; 1606 Nalorakk; 1637 Nalorakk; 1662 Nalorakk |
| log yc | 36 first gather; 67 first gather; 189 second gather; 218 second gather; 307 third gather; 370 The Hoardmonger; 403 The Hoardmonger; 467 The Hoardmonger; 494 The Hoardmonger; 519 The Hoardmonger; 542 The Hoardmonger; 614 valley; 648 valley; 681 valley; 755 snow field; 786 snow field; 874 ridge; 905 ridge; 937 ridge; 999 Sentinel of Winter; 1033 Sentinel of Winter; 1103 Sentinel of Winter; 1132 Sentinel of Winter; 1160 Sentinel of Winter; 1184 Sentinel of Winter; 1240 stairs and causeway; 1320 stairs and causeway; 1354 stairs and causeway; 1391 Loa Speaker Nanea; 1425 Loa Speaker Nanea; 1454 Loa Speaker Nanea; 1520 Nalorakk; 1557 Nalorakk; 1587 Nalorakk; 1625 Nalorakk; 1659 Nalorakk; 1684 Nalorakk; 1719 Nalorakk |
| log yd | 38 first gather; 68 first gather; 111 second gather; 146 second gather; 274 The Hoardmonger; 316 The Hoardmonger; 349 The Hoardmonger; 416 The Hoardmonger; 441 The Hoardmonger; 467 The Hoardmonger; 495 The Hoardmonger; 563 valley; 595 valley; 705 snow field; 733 snow field; 869 ridge; 903 ridge; 934 ridge; 998 Sentinel of Winter; 1032 Sentinel of Winter; 1102 Sentinel of Winter; 1132 Sentinel of Winter; 1157 Sentinel of Winter; 1184 Sentinel of Winter; 1239 stairs and causeway; 1331 stairs and causeway; 1365 stairs and causeway; 1395 stairs and causeway; 1434 Loa Speaker Nanea; 1467 Loa Speaker Nanea; 1533 Nalorakk; 1570 Nalorakk; 1638 Nalorakk; 1666 Nalorakk; 1692 Nalorakk; 1717 Nalorakk |
| log ye | 37 first gather; 70 first gather; 138 second gather; 174 second gather; 295 The Hoardmonger; 337 The Hoardmonger; 370 The Hoardmonger; 402 The Hoardmonger; 434 The Hoardmonger; 461 The Hoardmonger; 485 The Hoardmonger; 554 valley; 588 valley; 692 snow field; 723 snow field; 865 ridge; 902 ridge; 931 ridge; 995 Sentinel of Winter; 1028 Sentinel of Winter; 1099 Sentinel of Winter; 1127 Sentinel of Winter; 1156 Sentinel of Winter; 1184 Sentinel of Winter; 1245 stairs and causeway; 1279 stairs and causeway; 1319 stairs and causeway; 1355 stairs and causeway; 1411 Loa Speaker Nanea; 1443 Loa Speaker Nanea; 1472 Loa Speaker Nanea; 1525 Nalorakk; 1562 Nalorakk; 1594 Nalorakk; 1630 Nalorakk; 1656 Nalorakk; 1682 Nalorakk; 1709 Nalorakk |
| log yf | 41 first gather; 71 first gather; 132 second gather; 168 second gather; 241 third gather; 273 third gather; 334 The Hoardmonger; 375 The Hoardmonger; 408 The Hoardmonger; 472 The Hoardmonger; 499 The Hoardmonger; 589 valley; 625 valley; 728 snow field; 757 snow field; 847 ridge; 882 ridge; 977 Sentinel of Winter; 1009 Sentinel of Winter; 1080 Sentinel of Winter; 1110 Sentinel of Winter; 1137 Sentinel of Winter; 1165 Sentinel of Winter; 1229 stairs and causeway; 1261 stairs and causeway; 1303 stairs and causeway; 1337 stairs and causeway; 1367 stairs and causeway; 1407 Loa Speaker Nanea; 1439 Loa Speaker Nanea; 1514 Nalorakk; 1552 Nalorakk; 1582 Nalorakk; 1619 Nalorakk; 1650 Nalorakk; 1681 Nalorakk |
| log yg | 39 first gather; 70 first gather; 116 second gather; 154 second gather; 276 The Hoardmonger; 318 The Hoardmonger; 351 The Hoardmonger; 416 The Hoardmonger; 442 The Hoardmonger; 526 valley; 562 valley; 654 snow field; 683 snow field; 772 ridge; 807 ridge; 839 ridge; 896 Sentinel of Winter; 930 Sentinel of Winter; 999 Sentinel of Winter; 1029 Sentinel of Winter; 1055 Sentinel of Winter; 1083 Sentinel of Winter; 1108 Sentinel of Winter; 1158 stairs and causeway; 1192 stairs and causeway; 1233 stairs and causeway; 1269 stairs and causeway; 1299 stairs and causeway; 1356 Loa Speaker Nanea; 1387 Loa Speaker Nanea; 1452 Nalorakk; 1490 Nalorakk; 1558 Nalorakk; 1589 Nalorakk; 1616 Nalorakk; 1645 Nalorakk |
| log yh | 39 first gather; 71 first gather; 120 second gather; 155 second gather; 262 The Hoardmonger; 304 The Hoardmonger; 338 The Hoardmonger; 402 The Hoardmonger; 436 The Hoardmonger; 463 The Hoardmonger; 489 The Hoardmonger; 547 valley; 581 valley; 677 snow field; 710 snow field; 792 ridge; 830 ridge; 902 Sentinel of Winter; 934 Sentinel of Winter; 1004 Sentinel of Winter; 1035 Sentinel of Winter; 1060 Sentinel of Winter; 1088 Sentinel of Winter; 1159 stairs and causeway; 1192 stairs and causeway; 1235 stairs and causeway; 1272 stairs and causeway; 1333 Loa Speaker Nanea; 1366 Loa Speaker Nanea; 1442 Nalorakk; 1475 Nalorakk; 1503 Nalorakk; 1543 Nalorakk; 1571 Nalorakk; 1601 Nalorakk |
| log yi | 39 first gather; 72 first gather; 118 second gather; 153 second gather; 236 third gather; 298 The Hoardmonger; 331 The Hoardmonger; 397 The Hoardmonger; 424 The Hoardmonger; 535 valley; 571 valley; 670 snow field; 697 snow field; 791 ridge; 859 ridge; 922 Sentinel of Winter; 954 Sentinel of Winter; 1025 Sentinel of Winter; 1055 Sentinel of Winter; 1080 Sentinel of Winter; 1105 Sentinel of Winter; 1166 stairs and causeway; 1243 stairs and causeway; 1279 stairs and causeway; 1342 Loa Speaker Nanea; 1374 Loa Speaker Nanea; 1465 Nalorakk; 1498 Nalorakk; 1529 Nalorakk; 1566 Nalorakk; 1598 Nalorakk; 1626 Nalorakk |
| log yj | 36 first gather; 69 first gather; 125 second gather; 158 second gather; 258 third gather; 324 The Hoardmonger; 356 The Hoardmonger; 420 The Hoardmonger; 448 The Hoardmonger; 474 The Hoardmonger; 499 The Hoardmonger; 552 valley; 585 valley; 618 valley; 699 snow field; 727 snow field; 805 ridge; 840 ridge; 873 ridge; 928 Sentinel of Winter; 961 Sentinel of Winter; 1004 Sentinel of Winter; 1038 Sentinel of Winter; 1068 Sentinel of Winter; 1096 Sentinel of Winter; 1122 Sentinel of Winter; 1181 stairs and causeway; 1253 stairs and causeway; 1288 stairs and causeway; 1327 stairs and causeway; 1363 Loa Speaker Nanea; 1394 Loa Speaker Nanea; 1476 Nalorakk; 1514 Nalorakk; 1547 Nalorakk; 1582 Nalorakk; 1614 Nalorakk; 1643 Nalorakk; 1674 Nalorakk |
| log yk | 41 first gather; 72 first gather; 130 second gather; 162 second gather; 252 third gather; 319 The Hoardmonger; 351 The Hoardmonger; 415 The Hoardmonger; 443 The Hoardmonger; 470 The Hoardmonger; 495 The Hoardmonger; 541 valley; 576 valley; 675 snow field; 710 snow field; 793 ridge; 824 ridge; 856 ridge; 929 Sentinel of Winter; 963 Sentinel of Winter; 1006 Sentinel of Winter; 1035 Sentinel of Winter; 1065 Sentinel of Winter; 1096 Sentinel of Winter; 1121 Sentinel of Winter; 1181 stairs and causeway; 1216 stairs and causeway; 1257 stairs and causeway; 1292 stairs and causeway; 1322 stairs and causeway; 1367 Loa Speaker Nanea; 1400 Loa Speaker Nanea |
| log yl | 40 first gather; 72 first gather; 127 second gather; 162 second gather; 195 second gather; 293 third gather; 335 The Hoardmonger; 369 The Hoardmonger; 433 The Hoardmonger; 466 The Hoardmonger; 491 The Hoardmonger; 520 The Hoardmonger; 592 valley; 626 valley; 736 snow field; 763 snow field; 843 ridge; 876 ridge; 909 ridge; 975 Sentinel of Winter; 1009 Sentinel of Winter; 1079 Sentinel of Winter; 1110 Sentinel of Winter; 1142 Sentinel of Winter; 1166 Sentinel of Winter; 1225 stairs and causeway; 1310 stairs and causeway; 1346 stairs and causeway; 1388 Loa Speaker Nanea; 1419 Loa Speaker Nanea; 1449 Loa Speaker Nanea; 1511 Nalorakk; 1549 Nalorakk; 1580 Nalorakk; 1616 Nalorakk; 1650 Nalorakk; 1679 Nalorakk |
| log ym | 37 first gather; 67 first gather; 114 second gather; 148 second gather; 247 The Hoardmonger; 288 The Hoardmonger; 320 The Hoardmonger; 385 The Hoardmonger; 412 The Hoardmonger; 439 The Hoardmonger; 465 The Hoardmonger; 524 valley; 560 valley; 594 valley; 698 snow field; 727 snow field; 866 ridge; 899 ridge; 933 ridge; 988 Sentinel of Winter; 1020 Sentinel of Winter; 1089 Sentinel of Winter; 1119 Sentinel of Winter; 1149 Sentinel of Winter; 1175 Sentinel of Winter; 1243 stairs and causeway; 1279 stairs and causeway; 1322 stairs and causeway; 1354 stairs and causeway; 1386 stairs and causeway; 1431 Loa Speaker Nanea; 1462 Loa Speaker Nanea; 1488 Loa Speaker Nanea; 1542 Nalorakk; 1580 Nalorakk; 1611 Nalorakk; 1648 Nalorakk; 1680 Nalorakk; 1709 Nalorakk; 1735 Nalorakk |
| log yn | 37 first gather; 74 first gather; 126 second gather; 163 second gather; 335 The Hoardmonger; 376 The Hoardmonger; 409 The Hoardmonger; 474 The Hoardmonger; 501 The Hoardmonger; 526 The Hoardmonger; 551 The Hoardmonger; 602 valley; 638 valley; 756 snow field; 787 snow field; 945 ridge; 980 ridge; 1066 Sentinel of Winter; 1099 Sentinel of Winter; 1169 Sentinel of Winter; 1200 Sentinel of Winter; 1228 Sentinel of Winter; 1251 Sentinel of Winter; 1312 stairs and causeway; 1355 stairs and causeway; 1398 stairs and causeway; 1433 stairs and causeway; 1468 stairs and causeway; 1511 Loa Speaker Nanea; 1543 Loa Speaker Nanea; 1570 Loa Speaker Nanea; 1641 Nalorakk; 1673 Nalorakk; 1704 Nalorakk; 1739 Nalorakk; 1775 Nalorakk; 1804 Nalorakk |


