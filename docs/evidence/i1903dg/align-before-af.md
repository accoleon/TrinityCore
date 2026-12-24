# mplus-compare: GLnc8tjfHygRvNd4#13 against lq31

Command: `mplus-compare align --ref 27217303 --ours /home/accoleon/.claude-personal/jobs/25936b7b/tmp/lq31.sqlite --party af --on 245855 --watch 241816 --window 0-150 --span 45 --out /home/accoleon/.claude-personal/jobs/25936b7b/tmp/al/af --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --json`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 150 s of the key, pets with their owner
- source: abilities: seconds 0 to 29, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Keen-Eyed Striker | log | 30.8 | 1.53 | 67.2 | 65.6 | 24.4k |
| Keen-Eyed Striker | log | 33.1 | 3.82 | 70.2 | 66.4 | 24.4k |
| Keen-Eyed Striker | log | 38.1 | 8.82 | 77.3 | 68.5 | 24.4k |
| Spirit of Hunger | log | 29.3 | 0.00 | 29.3 | 29.3 | 41.6k |
| Keen-Eyed Striker | lq31 run 4 af | 28.7 | -3.58 | 80.2 | 83.8 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 af | 32.2 | 0.00 | 94.0 | 94.0 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 af | 34.2 | 1.94 | 89.5 | 87.5 | 24.5k |
| Spirit of Hunger | lq31 run 4 af | 32.2 | 0.00 | 89.5 | 89.5 | 43.8k |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 3 Thornclaw Gatherer | Stampeding Roar, Moonfire x3 | 0.00 | 0.00 | 66.3 | 3 |
| -10 | ours | 1 Earthwhisper Tender | Skull Bash, Ironfur, Frenzied Regeneration | 0.00 | 0.00 | 291.6 | 9 |
| -5 | log | 3 Earthwhisper Tender, 2 Territorial Matriarch, 1 Thornclaw Gatherer | Moonfire x2, Skull Bash x2, Thrash, Ironfur, Growl, Moonfire | 0.00 | 0.00 | 291.7 | 7 |
| -5 | ours | 1 Keen-Eyed Striker, 1 Curious Yearling | Thrash, Ironfur x2, Thrash, Ironfur, Barkskin | 0.00 | 230.7 | 1523.4 | 14 |
| 0 | log | 3 Spirit of Hunger, 1 Keen-Eyed Striker | Moonfire, Barkskin, Thrash, Swipe, Moonfire, Lunar Beam x2 | 124.5 | 103.5 | 316.4 | 11 |
| 0 | ours | 4 Spirit of Hunger, 1 Keen-Eyed Striker | Ironfur, Incarnation: Guardian of Ursoc, Lunar Beam, Liquid Luster, Voracious Heart of Ula'tek, Wild Guardian, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur | 601.3 | 1463.0 | 3561.0 | 17 |
| 5 | log | 1 Starvation Effigy | Ironfur, Thrash, Incarnation: Guardian of Ursoc, Liquid Luster, Wild Guardian, Voracious Heart of Ula'tek, Thrash, Ironfur, Swipe, Thrash, Ironfur, Mangle | 570.3 | 304.0 | 3859.0 | 18 |
| 5 | ours | 2 Territorial Matriarch, 2 Starvation Effigy, 1 Curious Yearling | Thrash, Ironfur, Mangle, Maul, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur | 814.8 | 2780.2 | 10.3k | 18 |
| 10 | log | 1 Starvation Effigy | Ironfur, Thrash, Swipe, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur | 498.9 | 1068.0 | 5469.2 | 18 |
| 10 | ours | 2 Curious Yearling, 1 Earthwhisper Tender, 1 Starvation Effigy | Skull Bash, Mangle, Ironfur, Thrash, Ironfur x2, Mangle, Soothe, Thrash, Ironfur x2 | 796.7 | 2157.5 | 10.5k | 18 |
| 15 | log | 3 Earthwhisper Tender, 2 Spirit of Hunger | Mangle, Skull Bash x2, Ironfur x2, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle | 533.1 | 889.0 | 4872.8 | 18 |
| 15 | ours | 5 Spirit of Hunger, 1 Thornclaw Gatherer | Mangle, Thrash, Ironfur, Mangle, Thrash, Ironfur, Moonfire, Ironfur, Thrash | 590.5 | 1283.0 | 4316.7 | 14 |
| 20 | log | 1 Territorial Matriarch | Ironfur, Thrash, Frenzied Regeneration, Thrash, Ironfur, Soothe, Thrash, Ironfur | 416.2 | 921.3 | 3131.6 | 14 |
| 20 | ours | 5 Spirit of Hunger | Mangle, Ironfur, Thrash, Ironfur, Mangle, Soothe, Ironfur, Thrash, Mangle | 848.0 | 1601.0 | 4771.1 | 13 |
| 25 | log | 2 Spirit of Hunger | Remove Corruption, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 633.3 | 935.6 | 3704.7 | 13 |
| 25 | ours | 5 Spirit of Hunger | Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash | 636.9 | 1792.8 | 4143.5 | 13 |
| 30 | log | 2 Thornclaw Gatherer | Ironfur, Mangle, Ironfur x2, Thrash, Frenzied Regeneration, Ironfur, Thrash, Moonfire, Ironfur | 0.00 | 957.3 | 3278.5 | 12 |
| 30 | ours | 2 Thornclaw Gatherer, 2 Spirit of Hunger | Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Thrash, Barkskin, Mangle, Ironfur | 421.3 | 1346.4 | 3380.0 | 14 |
| 35 | log | 3 Territorial Matriarch | Thrash, Moonfire, Ironfur, Thrash, Soothe, Ironfur x2, Thrash, Moonfire, Ironfur | 0.00 | 1042.6 | 3518.0 | 12 |
| 35 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch, 1 Thornclaw Gatherer | Thrash, Ironfur, Mangle, Ironfur, Thrash, Frenzied Regeneration, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 683.9 | 1483.9 | 4568.2 | 14 |
| 40 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Moonfire, Ironfur | 0.00 | 724.7 | 2981.2 | 12 |
| 40 | ours | 3 Keen-Eyed Striker, 2 Spirit of Hunger, 1 Earthwhisper Tender | Moonfire, Ironfur, Lunar Beam, Thrash, Skull Bash, Ironfur, Mangle, Ironfur, Moonfire | 452.4 | 1027.3 | 2806.8 | 14 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 2776.3 | 4171.1 | 3994.4 | 10.8k | 20.4k | 36.6k | - | - | - | - | -24.4k |
| Swipe | 3 | 0.00 | 27.5 | 0.00 | 52.1 | 0.00 | 243.4 | 0.00 | 33 | 0.00 | 9.79 | - | 323.0 |
| Rune of Critical Mass | 0 | 0.00 | 25.4 | 0.00 | 41.4 | 0.00 | 243.6 | 0.00 | 25 | 0.00 | 12.4 | - | 310.5 |
| Acidbrood Scourge | 0 | 0.00 | 16.6 | 11.6 | 48.5 | 22.7 | 175.0 | 68.1 | 29 | 13.0 | 8.28 | 7.88 | 137.6 |
| Void Eruption | 0 | 0.00 | 17.1 | 7.32 | 28.5 | 25.3 | 108.0 | 99.2 | 22 | 28.0 | 6.98 | 4.71 | 21.7 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.20 | 0.00 | 6.24 | 0.00 | 24.9 | 18.1 | 6 | 3.00 | 6.23 | 6.02 | 19.3 |
| Rune of Lingering | 0 | 0.00 | 2.33 | 0.00 | 3.12 | 0.00 | 10.5 | 15.1 | 41 | 40.0 | 0.39 | 0.38 | 0.86 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Remove Corruption | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 17 | 22.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Frenzied Regeneration | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Barkskin | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Auto Attack | 0 | 0.00 | 122.3 | 188.9 | 0.00 | 36.8 | 239.5 | 155.4 | 19 | 23.0 | 19.0 | 16.6 | -19.4 |
| Rampant Thorn | 0 | 0.00 | 105.1 | 96.8 | 150.6 | 229.7 | 881.7 | 834.1 | 253 | 282.0 | 4.50 | 4.12 | -23.4 |
| Maul | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 72.5 | 0 | 1.00 | - | 72.5 | -72.5 |
| Lunar Beam | 2 | 1.00 | 347.7 | 155.0 | 198.9 | 373.0 | 735.4 | 838.7 | 66 | 62.0 | 19.4 | 22.0 | -84.6 |
| Devour Morsel | 0 | 0.00 | 46.7 | 56.1 | 0.00 | 9.92 | 88.1 | 168.4 | 8 | 13.0 | 16.9 | 18.0 | -99.6 |
| Starsurge | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 105.1 | 405.6 | 583.7 | 9 | 12.0 | 45.1 | 57.4 | -283.3 |
| Boundless Moonlight | 0 | 0.00 | 0.00 | 33.7 | 0.00 | 137.7 | 0.00 | 508.5 | 0 | 17.0 | - | 40.0 | -679.9 |
| Vicious Brambles | 0 | 0.00 | 56.7 | 176.6 | 0.00 | 159.9 | 176.9 | 684.0 | 37 | 131.0 | 6.32 | 7.79 | -786.9 |
| Spirit's Wrath | 0 | 0.00 | 0.00 | 152.9 | 0.00 | 408.2 | 70.7 | 435.8 | 2 | 14.0 | 35.4 | 71.2 | -926.1 |
| Fury of Elune | 0 | 0.00 | 5.60 | 107.0 | 16.7 | 335.5 | 65.6 | 1571.9 | 39 | 170.0 | 2.25 | 11.8 | -1926.5 |
| Moonfire | 2 | 1.00 | 286.5 | 386.9 | 442.9 | 1441.1 | 3422.0 | 4794.0 | 264 | 365.0 | 15.7 | 18.1 | -2470.6 |
| Mangle | 7 | 13.0 | 396.3 | 802.8 | 0.00 | 1011.2 | 1075.4 | 2693.6 | 21 | 52.0 | 70.1 | 86.7 | -3035.9 |
| Thrash | 14 | 14.0 | 1314.3 | 1995.5 | 3005.4 | 6455.7 | 12.4k | 23.1k | 397 | 503.0 | 42.2 | 62.7 | -14.8k |

### Paladin-Retribution: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Thornclaw Gatherer, 1 Territorial Matriarch | Divine Toll, Divine Storm | 0.00 | 0.00 | 276.6 | 5 |
| -5 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours | 2 Territorial Matriarch, 2 Earthwhisper Tender | Blade of Justice, Divine Storm, Blade of Justice, Final Verdict | 0.00 | 0.00 | 675.4 | 9 |
| 0 | log | 1 Warding Incense, 1 Spirit of Hunger | Burn Incense, Divine Steed, Judgment | 0.00 | 0.00 | 0.00 | 0 |
| 0 | ours | 5 Earthwhisper Tender | Judgment x2, Final Verdict, Light's Potential, Avenging Wrath, Voracious Heart of Ula'tek, Wake of Ashes, Final Verdict | 91.6 | 225.9 | 2062.2 | 16 |
| 5 | log | 6 Spirit of Hunger | Blade of Justice, Potion of Recklessness, Crusading Strikes, Divine Storm, Judgment, Crusading Strikes, Avenging Wrath, Execution Sentence, Voracious Heart of Ula'tek, Crusading Strikes, Wake of Ashes | 504.8 | 374.2 | 2467.5 | 17 |
| 5 | ours | 4 Earthwhisper Tender, 2 Territorial Matriarch, 1 Spirit of Hunger | Divine Storm, Blade of Justice, Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm, Blade of Justice | 592.1 | 1051.1 | 5031.5 | 17 |
| 10 | log | 9 Spirit of Hunger, 1 Earthwhisper Tender | Final Verdict, Crusading Strikes, Divine Storm, Crusading Strikes, Divine Toll, Divine Protection, Divine Storm, Crusading Strikes, Rebuke, Final Verdict, Crusading Strikes, Hammer of Wrath, Crusading Strikes | 2873.7 | 2679.5 | 12.0k | 18 |
| 10 | ours | 3 Territorial Matriarch, 2 Thornclaw Gatherer, 1 Spirit of Hunger | Divine Storm, Blade of Justice, Divine Storm, Gift of the Naaru, Divine Storm, Blade of Justice, Final Verdict | 518.9 | 1420.4 | 6470.5 | 18 |
| 15 | log | 7 Spirit of Hunger | Divine Storm, Hammer of Wrath, Crusading Strikes, Divine Storm, Crusading Strikes, Divine Storm, Hammer of Wrath, Crusading Strikes, Divine Storm, Crusading Strikes, Final Verdict | 9148.7 | 3802.5 | 12.9k | 18 |
| 15 | ours | 4 Territorial Matriarch, 3 Spirit of Hunger | Divine Storm, Rebuke, Blade of Justice, Divine Storm, Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm | 628.1 | 2111.2 | 6116.6 | 14 |
| 20 | log | 8 Spirit of Hunger | Crusading Strikes, Divine Storm, Blade of Justice, Crusading Strikes, Divine Storm, Crusading Strikes, Hammer of Wrath, Divine Storm, Crusading Strikes, Blade of Justice, Crusading Strikes | 1963.4 | 2617.6 | 7926.3 | 14 |
| 20 | ours | 6 Spirit of Hunger | Blade of Justice, Divine Storm, Final Verdict, Blade of Justice, Divine Storm, Hammer of Wrath | 1860.8 | 2463.5 | 6065.4 | 13 |
| 25 | log | 7 Spirit of Hunger | Divine Storm, Crusading Strikes, Hammer of Wrath, Divine Storm, Crusading Strikes, Divine Storm, Crusading Strikes, Final Verdict, Hammer of Wrath, Crusading Strikes, Divine Storm | 2032.1 | 3433.4 | 8393.1 | 13 |
| 25 | ours | 7 Spirit of Hunger | Divine Storm, Blade of Justice, Divine Storm, Blade of Justice, Divine Storm, Final Verdict, Blade of Justice | 1195.6 | 1700.2 | 4060.8 | 13 |
| 30 | log | 8 Thornclaw Gatherer | Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Final Verdict, Crusading Strikes, Judgment, Divine Storm, Crusading Strikes, Blade of Justice | 0.00 | 1554.0 | 5833.4 | 12 |
| 30 | ours | 5 Territorial Matriarch | Divine Storm, Blade of Justice, Divine Storm, Blade of Justice, Divine Storm | 291.3 | 1021.8 | 2830.6 | 14 |
| 35 | log | 6 Territorial Matriarch | Crusading Strikes, Divine Storm, Judgment, Crusading Strikes, Divine Storm, Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Divine Steed, Wake of Ashes | 0.00 | 775.2 | 3241.3 | 12 |
| 35 | ours | 5 Territorial Matriarch, 1 Starvation Effigy | Wake of Ashes, Divine Storm, Rebuke, Blade of Justice, Divine Storm, Blade of Justice, Divine Storm | 452.8 | 1435.5 | 3782.7 | 14 |
| 40 | log | 7 Territorial Matriarch, 1 Earthwhisper Tender | Crusading Strikes, Divine Storm, Final Verdict, Crusading Strikes, Divine Storm, Crusading Strikes, Judgment, Blade of Justice, Crusading Strikes, Rebuke | 0.00 | 837.8 | 3850.7 | 12 |
| 40 | ours | 4 Starvation Effigy | Final Verdict, Judgment x2, Blade of Justice | 215.3 | 1010.5 | 3157.8 | 14 |

### Paladin-Retribution: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 16.5k | 4686.2 | 12.4k | 8817.5 | 42.4k | 29.2k | - | - | - | - | 28.6k |
| Divine Storm | 13 | 15.0 | 1106.0 | 183.9 | 2776.3 | 1172.3 | 10.6k | 3400.2 | 469 | 115.0 | 30.9 | 41.4 | 9737.9 |
| Execution Sentence | 1 | 0.00 | 6119.8 | 0.00 | 117.3 | 0.00 | 500.5 | 0.00 | 18 | 0.00 | 374.3 | - | 6737.6 |
| Sun's Avatar | 0 | 0.00 | 559.1 | 0.00 | 1359.5 | 0.00 | 3575.9 | 0.00 | 674 | 0.00 | 8.15 | - | 5494.5 |
| Highlord's Judgment | 0 | 0.00 | 581.6 | 91.2 | 528.6 | 0.00 | 2015.2 | 58.9 | 42 | 3.00 | 74.4 | 50.0 | 2975.2 |
| Sun Sear | 0 | 0.00 | 201.4 | 0.00 | 438.4 | 0.00 | 1833.8 | 0.00 | 710 | 0.00 | 3.48 | - | 2473.6 |
| Dawnlight | 0 | 0.00 | 1274.1 | 0.00 | 1416.1 | 0.00 | 751.0 | 1000.8 | 561 | 24.0 | 6.13 | 41.7 | 2440.4 |
| Hammer of Wrath | 6 | 3.00 | 1667.3 | 239.4 | 921.1 | 717.2 | 3008.1 | 2378.6 | 50 | 43.0 | 111.9 | 77.6 | 2261.3 |
| Truth's Wake | 0 | 0.00 | 218.5 | 72.8 | 529.6 | 280.1 | 2032.9 | 926.8 | 175 | 87.0 | 15.9 | 14.7 | 1501.4 |
| Consecration | 0 | 0.00 | 81.7 | 0.00 | 238.5 | 0.00 | 879.2 | 0.00 | 690 | 0.00 | 1.74 | - | 1199.4 |
| Divine Arbiter | 0 | 0.00 | 810.5 | 493.4 | 831.0 | 843.7 | 3617.7 | 3172.2 | 64 | 41.0 | 82.2 | 110.0 | 749.8 |
| Crusading Strikes | 21 | 0.00 | 1022.2 | 452.9 | 421.1 | 1273.6 | 2712.9 | 1763.1 | 170 | 120.0 | 24.4 | 29.1 | 666.7 |
| Shield of Vengeance | 0 | 0.00 | 23.4 | 0.00 | 70.3 | 0.00 | 281.4 | 0.00 | 16 | 0.00 | 23.5 | - | 375.2 |
| Judgment | 2 | 2.00 | 123.2 | 0.00 | 33.7 | 0.00 | 292.2 | 277.9 | 10 | 6.00 | 44.9 | 46.3 | 171.3 |
| Rune of Critical Mass | 0 | 0.00 | 16.0 | 0.00 | 31.4 | 0.00 | 94.2 | 0.00 | 13 | 0.00 | 10.9 | - | 141.7 |
| Acidbrood Scourge | 0 | 0.00 | 29.1 | 16.4 | 77.2 | 43.7 | 196.1 | 170.8 | 33 | 28.0 | 9.16 | 8.25 | 71.5 |
| Final Verdict | 4 | 5.00 | 538.5 | 251.6 | 0.00 | 0.00 | 0.00 | 231.8 | 4 | 5.00 | 134.6 | 96.7 | 55.1 |
| Venomfang Burst | 0 | 0.00 | 20.4 | 22.5 | 70.4 | 67.6 | 233.5 | 211.5 | 75 | 79.0 | 4.32 | 3.82 | 22.7 |
| Void Eruption | 0 | 0.00 | 30.1 | 35.0 | 67.1 | 64.3 | 292.9 | 270.1 | 61 | 54.0 | 6.40 | 6.84 | 20.8 |
| Potion of Recklessness | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avenging Wrath | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Burn Incense | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rebuke | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Protection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Steed | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Toll | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Venomfang | 0 | 0.00 | 7.68 | 0.00 | 0.00 | 0.00 | 42.6 | 53.5 | 24 | 28.0 | 2.09 | 1.91 | -3.21 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 1.85 | 1.71 | 0.00 | 3.42 | 11.8 | 12 | 37.0 | 0.43 | 0.37 | -8.54 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 5.65 | 11.9 | 0.00 | 5.93 | 22.6 | 3 | 5.00 | 5.93 | 5.65 | -10.5 |
| Perfected Guillotine | 0 | 0.00 | 64.4 | 0.00 | 0.00 | 0.00 | 53.5 | 165.5 | 2 | 3.00 | 58.9 | 55.2 | -47.6 |
| Devour Morsel | 0 | 0.00 | 60.4 | 119.3 | 25.2 | 0.00 | 111.7 | 129.1 | 12 | 17.0 | 16.4 | 14.6 | -51.1 |
| Wake of Ashes | 1 | 1.00 | 59.1 | 82.0 | 294.9 | 221.3 | 1156.9 | 1266.8 | 54 | 37.0 | 28.0 | 42.4 | -59.1 |
| Blade of Justice | 3 | 11.0 | 771.9 | 771.8 | 424.1 | 508.5 | 1612.4 | 2290.3 | 139 | 190.0 | 20.2 | 18.8 | -762.1 |
| Expurgation | 0 | 0.00 | 270.3 | 465.5 | 651.2 | 1434.5 | 2285.0 | 4830.0 | 193 | 244.0 | 16.6 | 27.6 | -3523.5 |
| Light Within | 0 | 0.00 | 865.8 | 1381.2 | 1050.6 | 2190.7 | 4193.2 | 6603.8 | 79 | 140.0 | 77.3 | 72.7 | -4066.1 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Keen-Eyed Striker | Sap | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 2 Earthwhisper Tender, 1 Thornclaw Gatherer | Backstab, Crimson Vial, Feint, Backstab, Shuriken Storm | 0.00 | 0.00 | 216.6 | 9 |
| -5 | log | 1 Earthwhisper Tender | Gather Berries, Stealth, Tricks of the Trade, Shadowstep, Shadowstrike | 0.00 | 0.00 | 174.7 | 4 |
| -5 | ours | 2 Earthwhisper Tender | Shuriken Storm, Kick, Backstab | 0.00 | 0.00 | 274.2 | 9 |
| 0 | log | 1 Earthwhisper Tender, 1 Spirit of Hunger | Backstab, Shuriken Storm x2, Backstab | 87.5 | 41.4 | 280.2 | 8 |
| 0 | ours | 3 Spirit of Hunger | Potion of Recklessness, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Secret Technique, Shuriken Storm | 2008.5 | 2978.0 | 9202.9 | 16 |
| 5 | log | 3 Spirit of Hunger | Backstab, Potion of Recklessness, Goremaw's Bite, Shadow Blades, Shadow Dance, Voracious Heart of Ula'tek, Secret Technique x2, Shuriken Storm x2 | 2390.7 | 867.8 | 11.4k | 17 |
| 5 | ours | 5 Spirit of Hunger | Coup de Grace, Shuriken Storm, Stoneform, Black Powder, Feint, Shuriken Storm, Black Powder | 2147.3 | 3114.8 | 10.0k | 17 |
| 10 | log | 1 Spirit of Hunger | Coup de Grace, Cloak of Shadows, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Black Powder | 3383.3 | 1927.3 | 15.2k | 18 |
| 10 | ours | 4 Territorial Matriarch, 1 Spirit of Hunger | Shuriken Storm, Shadow Dance, Black Powder, Shiv, Black Powder, Feint, Shuriken Storm | 1680.2 | 3624.3 | 13.3k | 18 |
| 15 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Kick, Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2 | 1763.2 | 2264.9 | 12.0k | 18 |
| 15 | ours | 3 Territorial Matriarch, 2 Spirit of Hunger | Coup de Grace, Shuriken Storm, Tricks of the Trade, Black Powder, Shuriken Storm x2 | 955.4 | 2076.7 | 7750.8 | 15 |
| 20 | log | 2 Spirit of Hunger | Shadow Dance, Black Powder, Shuriken Storm x2, Secret Technique x2, Shuriken Storm x2, Coup de Grace | 3953.3 | 5247.4 | 17.8k | 14 |
| 20 | ours | 3 Spirit of Hunger | Shuriken Storm x2, Kick, Shadow Dance, Shuriken Storm | 143.7 | 247.1 | 834.8 | 13 |
| 25 | log |  | Black Powder, Shuriken Storm x2, Black Powder x2, Shuriken Storm x2 | 1670.8 | 2196.4 | 5966.3 | 13 |
| 25 | ours | 3 Spirit of Hunger, 2 Territorial Matriarch | Secret Technique, Shuriken Storm, Shiv, Black Powder, Shuriken Storm, Feint | 1351.5 | 2132.1 | 7143.3 | 13 |
| 30 | log |  | Feint, Black Powder x2, Shuriken Storm x2, Black Powder x2 | 0.00 | 1177.4 | 3903.5 | 12 |
| 30 | ours | 3 Thornclaw Gatherer, 2 Spirit of Hunger | Cloak of Shadows, Coup de Grace, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 450.1 | 1031.6 | 3857.4 | 14 |
| 35 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Black Powder, Kick, Black Powder, Shuriken Storm x2, Feint | 0.00 | 426.1 | 1636.5 | 12 |
| 35 | ours | 2 Spirit of Hunger, 2 Starvation Effigy | Black Powder, Shuriken Storm, Crimson Vial, Black Powder, Shuriken Storm, Evasion | 207.3 | 662.5 | 2063.1 | 14 |
| 40 | log | 2 Earthwhisper Tender | Black Powder, Shadowstep, Shadow Dance, Shuriken Storm x2, Secret Technique x2, Shuriken Storm x2, Black Powder | 0.00 | 1447.0 | 5579.8 | 12 |
| 40 | ours | 4 Starvation Effigy | Black Powder, Shuriken Storm, Coup de Grace, Shuriken Storm | 111.0 | 333.9 | 1441.9 | 14 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.2k | 8226.9 | 12.5k | 14.0k | 62.5k | 47.9k | - | - | - | - | 18.1k |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1622.5 | 518.4 | 1572.6 | 1127.2 | 7809.7 | 4289.6 | 29 | 28.0 | 379.5 | 212.0 | 5069.6 |
| Black Powder | 8 | 6.00 | 641.3 | 357.6 | 1929.4 | 1648.3 | 8790.1 | 5969.8 | 123 | 93.0 | 92.4 | 85.8 | 3385.0 |
| Secret Technique | 4 | 2.00 | 1959.3 | 1370.9 | 1626.8 | 1688.1 | 8419.4 | 5606.9 | 82 | 84.0 | 146.4 | 103.2 | 3339.6 |
| Shadow Blades | 1 | 1.00 | 1453.4 | 722.3 | 1553.7 | 1286.6 | 7272.5 | 5067.3 | 726 | 530.0 | 14.2 | 13.4 | 3203.4 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 377.4 | 187.7 | 905.0 | 568.6 | 3318.0 | 2402.2 | 123 | 92.0 | 37.4 | 34.3 | 1441.8 |
| Nimble Flurry | 0 | 0.00 | 0.00 | 585.8 | 1491.5 | 1968.0 | 9339.2 | 7101.3 | 722 | 924.0 | 15.0 | 10.4 | 1175.7 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2137.6 | 1801.8 | 0.00 | 1798.4 | 4275.2 | 1803.8 | 48 | 810.0 | 133.6 | 6.67 | 1008.7 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 847.9 | 206.0 | 0.00 | 0.00 | 0.00 | 180.5 | 2 | 2.00 | 423.9 | 193.3 | 461.4 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1511.4 | 511.1 | 0.00 | 0.00 | 0.00 | 547.8 | 12 | 12.0 | 126.0 | 88.2 | 452.6 |
| Rune of Critical Mass | 0 | 0.00 | 11.8 | 0.00 | 22.9 | 0.00 | 121.5 | 0.00 | 18 | 0.00 | 8.68 | - | 156.2 |
| Lingering Shadow | 0 | 0.00 | 505.1 | 281.4 | 905.7 | 909.6 | 3389.7 | 3459.9 | 371 | 288.0 | 12.9 | 16.1 | 149.7 |
| Backstab | 3 | 0.00 | 42.3 | 0.00 | 0.00 | 0.00 | 32.9 | 0.00 | 3 | 0.00 | 25.1 | - | 75.2 |
| Goremaw's Bite | 1 | 1.00 | 221.0 | 183.0 | 0.00 | 181.8 | 432.7 | 227.5 | 36 | 42.0 | 18.2 | 14.1 | 61.4 |
| Void Eruption | 0 | 0.00 | 9.95 | 8.03 | 36.1 | 33.5 | 157.1 | 124.5 | 29 | 29.0 | 7.00 | 5.73 | 37.0 |
| Devour Morsel | 0 | 0.00 | 117.3 | 83.9 | 14.2 | 29.2 | 101.3 | 99.9 | 13 | 10.0 | 17.9 | 21.3 | 19.7 |
| Rune of Lingering | 0 | 0.00 | 2.97 | 4.59 | 2.97 | 0.00 | 5.93 | 6.00 | 32 | 30.0 | 0.37 | 0.35 | 1.27 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 11.3 | 5.93 | 0.00 | 11.9 | 11.3 | 4 | 4.00 | 5.93 | 5.65 | 1.11 |
| Instant Poison | 0 | 0.00 | 44.8 | 35.7 | 21.6 | 22.6 | 98.3 | 105.8 | 174 | 169.0 | 0.95 | 0.97 | 0.59 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Cloak of Shadows | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Breath of Corruption | 0 | 0.00 | 0.00 | 36.7 | 0.00 | 0.00 | 36.1 | 0.00 | 2 | 1.00 | 18.0 | 36.7 | -0.66 |
| Shiv | 0 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 25.3 | 0 | 2.00 | - | 12.7 | -25.3 |
| Auto Attack | 0 | 0.00 | 418.8 | 340.5 | 0.00 | 85.6 | 17.0 | 126.6 | 106 | 114.0 | 4.11 | 4.85 | -117.0 |
| Acidbrood Scourge | 0 | 0.00 | 18.2 | 22.7 | 56.2 | 73.9 | 152.4 | 255.8 | 26 | 41.0 | 8.73 | 8.60 | -125.6 |
| Unseen Blade | 0 | 0.00 | 370.5 | 0.00 | 0.00 | 0.00 | 0.00 | 498.8 | 8 | 9.00 | 46.3 | 55.4 | -128.3 |
| Lashe Macabre | 0 | 0.00 | 83.9 | 113.5 | 185.2 | 0.00 | 425.8 | 764.5 | 12 | 17.0 | 57.9 | 51.6 | -183.2 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 585.0 | 492.8 | 1492.5 | 1608.1 | 5644.5 | 5835.9 | 93 | 91.0 | 83.0 | 87.2 | -214.8 |
| Shuriken Storm | 20 | 12.0 | 260.4 | 351.1 | 683.9 | 997.4 | 2642.1 | 3341.0 | 149 | 171.0 | 24.1 | 27.4 | -1103.2 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  | Riptide, Unleash Life | 0.00 | 0.00 | 14.6 | 1 |
| -5 | log |  | Riptide | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours | 1 Earthwhisper Tender | Riptide, Flame Shock | 0.00 | 0.00 | 15.2 | 1 |
| 0 | log |  | Surging Totem, Unleash Life, Healing Stream Totem, Chain Heal, Riptide, Nature's Swiftness, Stormstream Totem, Chain Heal | 0.00 | 0.00 | 235.1 | 8 |
| 0 | ours | 1 Spirit of Hunger | Heroism, Nature's Swiftness, Lightning Bolt, Stormstream Totem, Riptide, Surging Totem | 100.1 | 14.7 | 102.2 | 6 |
| 5 | log | 1 Earthwhisper Tender | Totemic Projection, Heroism, Wind Shear, Chain Heal, Riptide, Healing Stream Totem, Chain Heal | 137.2 | 84.1 | 609.6 | 14 |
| 5 | ours |  | Wind Shear, Chain Heal, Riptide, Healing Stream Totem | 15.2 | 45.5 | 380.9 | 12 |
| 10 | log | 1 Thornclaw Gatherer | Chain Lightning, Riptide, Healing Wave x2 | 35.4 | 84.1 | 646.4 | 18 |
| 10 | ours |  | Healing Tide Totem, Chain Heal x3 | 30.8 | 97.2 | 300.8 | 14 |
| 15 | log |  | Purify Spirit, Riptide, Healing Wave, Totemic Projection, Stormstream Totem, Chain Heal | 50.5 | 102.6 | 320.8 | 10 |
| 15 | ours |  | Riptide, Chain Heal x2, Riptide | 33.9 | 31.0 | 288.4 | 12 |
| 20 | log |  | Unleash Life, Healing Stream Totem, Chain Heal | 0.00 | 182.4 | 694.9 | 10 |
| 20 | ours |  | Healing Stream Totem, Chain Heal, Unleash Life | 49.7 | 0.00 | 179.2 | 8 |
| 25 | log |  | Riptide, Surging Totem, Healing Tide Totem, Chain Heal, Healing Wave | 26.2 | 117.8 | 633.4 | 13 |
| 25 | ours | 1 Spirit of Hunger | Flame Shock, Totemic Projection, Riptide, Chain Heal, Surging Totem | 73.9 | 114.0 | 274.7 | 11 |
| 30 | log | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Chain Lightning x2, Capacitor Totem, Riptide, Totemic Projection | 0.00 | 130.5 | 1086.1 | 12 |
| 30 | ours |  | Healing Wave, Healing Surge, Stoneform, Riptide, Healing Wave, Healing Surge, Healing Wave, Healing Surge | 21.7 | 49.6 | 301.2 | 12 |
| 35 | log |  | Healing Wave, Riptide, Healing Stream Totem, Chain Heal | 0.00 | 204.5 | 469.0 | 12 |
| 35 | ours |  | Liquid Luster, Chain Heal x2, Spirit Link Totem, Riptide | 51.8 | 136.9 | 305.6 | 12 |
| 40 | log |  | Riptide, Unstable Felheart Crystal, Healing Wave, Unleash Life | 0.00 | 252.4 | 601.6 | 11 |
| 40 | ours |  | Purify Spirit, Healing Stream Totem, Healing Wave, Totemic Projection, Riptide | 141.5 | 164.5 | 411.8 | 11 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 249.3 | 261.3 | 571.0 | 286.5 | 3021.9 | 1443.6 | - | - | - | - | 1850.8 |
| Acid Rain | 0 | 0.00 | 249.3 | 177.3 | 571.0 | 286.5 | 2866.2 | 1367.5 | 165 | 85.0 | 22.3 | 21.5 | 1855.1 |
| Chain Lightning | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 155.1 | 0.00 | 3 | 0.00 | 51.7 | - | 155.1 |
| Auto Attack | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.60 | 0.00 | 1 | 0.00 | 0.60 | - | 0.60 |
| Healing Tide Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 7 | 8.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wind Shear | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Nature's Swiftness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 3 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 5 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 4 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Lightning Bolt | 0 | 1.00 | 0.00 | 68.1 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 1.00 | - | 68.1 | -68.1 |
| Flame Shock | 0 | 1.00 | 0.00 | 15.8 | 0.00 | 0.00 | 0.00 | 76.1 | 0 | 14.0 | - | 6.57 | -91.9 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Sweeping Strikes | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 2 Thornclaw Gatherer | Overpower, Cleave, Die by the Sword, Spell Reflection | 0.00 | 0.00 | 158.6 | 5 |
| -5 | log | 2 Earthwhisper Tender | Overpower, Pummel | 0.00 | 0.00 | 155.8 | 2 |
| -5 | ours | 3 Territorial Matriarch, 1 Thornclaw Gatherer | Battle Stance, Cleave, Execute, Overpower, Cleave | 0.00 | 32.8 | 2449.3 | 11 |
| 0 | log | 2 Earthwhisper Tender | Execute, Cleave, Overpower | 0.00 | 138.5 | 795.3 | 6 |
| 0 | ours | 1 Territorial Matriarch, 1 Spirit of Hunger | Overpower, Potion of Recklessness, Avatar, Colossus Smash, Bladestorm | 983.1 | 706.0 | 3410.5 | 17 |
| 5 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Cleave, Overpower, Mortal Strike, Battle Stance, Cleave, Potion of Recklessness, Slam | 886.8 | 304.1 | 2924.8 | 17 |
| 5 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Cleave, Execute x2, Defensive Stance, Cleave, Mortal Strike, Shadowmeld | 2604.8 | 1713.4 | 8205.9 | 18 |
| 10 | log | 3 Spirit of Hunger | Avatar, Colossus Smash, Execute, Cleave, Die by the Sword, Bladestorm, Mortal Strike x2 | 1620.8 | 1272.7 | 5676.5 | 18 |
| 10 | ours | 3 Starvation Effigy, 1 Curious Yearling, 1 Spirit of Hunger | Execute, Cleave, Execute, Overpower, Cleave, Execute, Spell Reflection | 515.0 | 779.1 | 4908.6 | 18 |
| 15 | log | 6 Spirit of Hunger, 1 Earthwhisper Tender | Mortal Strike, Pummel, Mortal Strike x2, Execute, Cleave, Overpower, Execute | 2829.2 | 1697.3 | 7945.5 | 18 |
| 15 | ours | 3 Territorial Matriarch, 3 Spirit of Hunger | Sweeping Strikes, Cleave, Overpower x2, Battle Stance, Cleave, Execute, Bladestorm | 1276.9 | 1388.7 | 4749.4 | 15 |
| 20 | log | 4 Spirit of Hunger | Cleave, Overpower, Execute, Sweeping Strikes, Cleave, Mortal Strike, Execute | 1911.8 | 2117.3 | 5593.7 | 14 |
| 20 | ours | 3 Spirit of Hunger | Cleave, Execute, Overpower | 1417.1 | 1335.3 | 4682.4 | 13 |
| 25 | log | 3 Spirit of Hunger | Cleave, Execute, Overpower, Cleave, Bladestorm, Mortal Strike | 1547.1 | 1534.4 | 3766.6 | 13 |
| 25 | ours | 6 Spirit of Hunger | Cleave, Mortal Strike, Overpower, Cleave, Defensive Stance, Overpower, Pummel, Overpower | 1212.8 | 856.1 | 2959.4 | 13 |
| 30 | log | 3 Thornclaw Gatherer, 3 Territorial Matriarch, 1 Earthwhisper Tender | Mortal Strike x2, Pummel, Mortal Strike x2, Cleave, Execute, Overpower, Cleave | 0.00 | 1901.4 | 6137.2 | 12 |
| 30 | ours | 3 Territorial Matriarch, 2 Spirit of Hunger | Rallying Cry, Execute, Colossus Smash, Execute, Cleave, Execute | 946.2 | 974.4 | 4777.8 | 14 |
| 35 | log | 4 Territorial Matriarch | Execute, Overpower, Cleave, Mortal Strike, Execute, Spell Reflection, Cleave | 0.00 | 1511.1 | 4730.8 | 12 |
| 35 | ours | 2 Territorial Matriarch, 1 Spirit of Hunger | Bladestorm, Spell Reflection, Execute, Cleave | 1377.4 | 1626.7 | 5577.2 | 14 |
| 40 | log | 3 Territorial Matriarch | Overpower, Heroic Leap, Execute, Colossus Smash, Cleave, Execute | 0.00 | 475.6 | 3448.2 | 12 |
| 40 | ours | 3 Spirit of Hunger | Mortal Strike, Battle Stance, Overpower, Cleave | 645.6 | 405.5 | 1680.9 | 14 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 8795.8 | 7879.1 | 6919.0 | 6753.4 | 26.4k | 28.8k | - | - | - | - | -1352.8 |
| Reap the Storm | 0 | 0.00 | 509.6 | 445.6 | 1824.4 | 1549.1 | 6364.8 | 5017.8 | 99 | 84.0 | 87.9 | 83.5 | 1686.4 |
| Slayer's Strike | 0 | 0.00 | 1567.1 | 744.9 | 0.00 | 0.00 | 0.00 | 302.5 | 12 | 10.0 | 130.6 | 104.7 | 519.7 |
| Rune of Critical Mass | 0 | 0.00 | 21.6 | 0.00 | 82.5 | 0.00 | 258.9 | 0.00 | 28 | 0.00 | 13.0 | - | 363.0 |
| Venomfang Burst | 0 | 0.00 | 35.2 | 15.9 | 121.1 | 64.4 | 452.2 | 197.8 | 119 | 58.0 | 5.11 | 4.79 | 330.5 |
| Acidbrood Scourge | 0 | 0.00 | 33.7 | 15.9 | 89.2 | 56.0 | 355.2 | 189.0 | 46 | 30.0 | 10.4 | 8.70 | 217.2 |
| Execute | 8 | 7.00 | 1176.8 | 766.1 | 163.7 | 0.00 | 1223.5 | 1631.1 | 16 | 14.0 | 160.3 | 171.2 | 166.8 |
| Concussive Slam | 0 | 0.00 | 0.00 | 37.0 | 378.6 | 363.5 | 1349.4 | 1229.4 | 115 | 131.0 | 15.0 | 12.4 | 98.1 |
| Colossus Smash | 1 | 1.00 | 31.4 | 32.8 | 91.0 | 61.9 | 379.4 | 320.7 | 18 | 15.0 | 27.9 | 27.7 | 86.3 |
| Deep Wounds | 0 | 0.00 | 588.2 | 503.2 | 47.7 | 0.00 | 517.6 | 566.6 | 104 | 112.0 | 11.1 | 9.55 | 83.7 |
| Slam | 1 | 0.00 | 494.2 | 421.7 | 226.4 | 0.00 | 362.2 | 585.3 | 12 | 12.0 | 90.2 | 83.9 | 75.8 |
| Void Eruption | 0 | 0.00 | 9.29 | 14.4 | 46.4 | 39.3 | 192.7 | 161.0 | 36 | 34.0 | 6.90 | 6.32 | 33.6 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 5.93 | 0.00 | 29.0 | 17.0 | 6 | 3.00 | 5.83 | 5.66 | 18.0 |
| Venomfang | 0 | 0.00 | 27.1 | 0.00 | 18.0 | 0.00 | 40.4 | 77.6 | 38 | 37.0 | 2.25 | 2.10 | 7.91 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 1.85 | 0.00 | 11.9 | 7.06 | 38 | 20.0 | 0.36 | 0.35 | 6.71 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 0.00 | 0.00 | 1.33 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 1.00 | - | 1.33 | -1.33 |
| Heroic Strike | 0 | 0.00 | 872.7 | 822.5 | 0.00 | 0.00 | 827.5 | 927.2 | 6 | 6.00 | 283.4 | 291.6 | -49.5 |
| Auto Attack | 0 | 0.00 | 636.9 | 651.0 | 0.00 | 0.00 | 64.7 | 104.6 | 18 | 22.0 | 39.0 | 34.3 | -54.1 |
| Rend | 0 | 0.00 | 113.6 | 108.6 | 270.2 | 320.7 | 1132.3 | 1283.6 | 181 | 243.0 | 8.38 | 7.05 | -196.9 |
| Overpower | 5 | 7.00 | 651.7 | 592.7 | 224.7 | 0.00 | 497.1 | 1034.6 | 10 | 13.0 | 137.3 | 125.2 | -253.8 |
| Mortal Strike | 8 | 2.00 | 1156.3 | 1369.2 | 0.00 | 0.00 | 253.2 | 302.4 | 10 | 13.0 | 141.0 | 128.6 | -262.1 |
| Perfected Guillotine | 0 | 0.00 | 122.0 | 0.00 | 35.5 | 0.00 | 335.6 | 838.9 | 6 | 6.00 | 82.2 | 139.8 | -345.8 |
| Cleave | 9 | 9.00 | 320.1 | 462.9 | 1051.6 | 1268.8 | 3817.9 | 4127.5 | 107 | 127.0 | 48.5 | 46.1 | -669.5 |
| Dreadnaught | 0 | 0.00 | 0.00 | 149.9 | 741.4 | 937.8 | 2022.0 | 3039.4 | 89 | 149.0 | 31.0 | 27.7 | -1363.7 |
| Bladestorm | 2 | 2.00 | 428.4 | 723.5 | 1498.6 | 2091.8 | 5876.5 | 6838.1 | 196 | 267.0 | 39.8 | 36.2 | -1849.8 |


