# mplus-compare: 87RHznXKB94bpfDg#57 against lq31

Command: `mplus-compare align --ref 27263458 --ours /home/accoleon/.claude-personal/jobs/25936b7b/tmp/lq31.sqlite --party ag --on 245855 --watch 241816 --window 0-150 --span 45 --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --out /home/accoleon/.claude-personal/jobs/25936b7b/tmp/al/ag`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 150 s of the key, pets with their owner
- source: abilities: seconds 0 to 32, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Keen-Eyed Striker | log | 28.8 | -5.17 | 53.1 | 58.3 | 24.4k |
| Keen-Eyed Striker | log | 32.5 | -1.49 | 54.8 | 56.2 | 24.4k |
| Keen-Eyed Striker | log | 34.8 | 0.76 | 55.5 | 54.7 | 24.4k |
| Spirit of Hunger | log | 34.0 | 0.00 | 32.2 | 32.2 | 41.9k |
| Keen-Eyed Striker | lq31 run 4 ag | 26.4 | -5.42 | 86.8 | 92.2 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 ag | 31.9 | 0.00 | 76.9 | 76.9 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 ag | 33.0 | 1.14 | 75.7 | 74.5 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 ag | 37.3 | 5.41 | 97.9 | 92.5 | 24.5k |
| Spirit of Hunger | lq31 run 4 ag | 31.9 | 0.00 | 99.5 | 99.5 | 45.9k |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| DeathKnight-Frost | log | 83.6k | 11.7k | 11 | 0.91 | Spirit of Hunger 91%, Earthwhisper Tender 9% |
| DeathKnight-Frost | lq31 run 4 ag | 36.6k | 3993.8 | 13 | 0.54 | Spirit of Hunger 54%, Earthwhisper Tender 31%, Starvation Effigy 15% |
| Druid-Guardian | log | 44.0k | 4152.3 | 11 | 0.82 | Spirit of Hunger 82%, Earthwhisper Tender 18% |
| Druid-Guardian | lq31 run 4 ag | 64.1k | 5155.7 | 17 | 0.24 | Keen-Eyed Striker 35%, Spirit of Hunger 24%, Thornclaw Gatherer 24% |
| Rogue-Subtlety | log | 89.0k | 12.6k | 5 | 0.80 | Spirit of Hunger 80%, Earthwhisper Tender 20% |
| Rogue-Subtlety | lq31 run 4 ag | 71.1k | 4927.3 | 10 | 0.20 | Territorial Matriarch 50%, Spirit of Hunger 20%, Starvation Effigy 20% |
| Shaman-Restoration | log | 5612.0 | 660.5 | 1 | 1.00 | Spirit of Hunger 100% |
| Shaman-Restoration | lq31 run 4 ag | 3207.4 | 161.7 | 1 | 0.00 | Keen-Eyed Striker 100% |
| Warrior-Arms | log | 57.6k | 12.7k | 11 | 0.91 | Spirit of Hunger 91%, Thornclaw Gatherer 9% |
| Warrior-Arms | lq31 run 4 ag | 42.1k | 5699.0 | 7 | 0.43 | Territorial Matriarch 57%, Spirit of Hunger 43% |

### DeathKnight-Frost: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  |  | 0.00 | 0.00 | 63.3 | 4 |
| -5 | log | 1 Warding Incense | Burn Incense | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours | 2 Earthwhisper Tender, 1 Territorial Matriarch | Howling Blast, Glacial Advance, Empower Rune Weapon, Obliterate | 0.00 | 5.01 | 639.1 | 10 |
| 0 | log | 4 Spirit of Hunger | Potion of Recklessness, Empower Rune Weapon, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Breath of Sindragosa, Frostscythe, Empower Rune Weapon, Exterminate, Frostwyrm's Fury, Exterminate | 1207.3 | 1221.5 | 4713.0 | 18 |
| 0 | ours | 4 Earthwhisper Tender, 1 Spirit of Hunger | Howling Blast, Frost Strike, Obliterate, Frostscythe, Stoneform, Howling Blast, Potion of Recklessness | 77.6 | 112.0 | 1077.6 | 16 |
| 5 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Frostscythe, Exterminate, Howling Blast, Exterminate, Frostscythe, Empower Rune Weapon, Exterminate, Frostscythe, Exterminate, Glacial Advance, Mind Freeze, Frostscythe | 2905.0 | 2450.2 | 11.8k | 18 |
| 5 | ours | 5 Spirit of Hunger | Empower Rune Weapon, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Icebound Fortitude, Breath of Sindragosa, Frostwyrm's Fury, Frostscythe, Glacial Advance, Empower Rune Weapon, Frostscythe | 1707.3 | 3022.2 | 9642.0 | 18 |
| 10 | log | 2 Spirit of Hunger | Howling Blast, Frostscythe, Glacial Advance, Frostwyrm's Fury, Frostscythe, Howling Blast, Frostscythe, Glacial Advance | 2557.6 | 3388.0 | 14.3k | 18 |
| 10 | ours | 2 Starvation Effigy, 1 Spirit of Hunger | Glacial Advance, Mind Freeze, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Frostscythe | 578.1 | 1556.0 | 4923.7 | 18 |
| 15 | log | 2 Spirit of Hunger | Anti-Magic Shell, Frostscythe, Glacial Advance, Frostscythe, Howling Blast, Frostscythe, Empower Rune Weapon, Frostscythe | 2093.3 | 3512.4 | 10.3k | 13 |
| 15 | ours | 2 Starvation Effigy, 2 Spirit of Hunger | Glacial Advance, Frostscythe x3, Howling Blast | 562.4 | 1460.4 | 4273.1 | 19 |
| 20 | log | 2 Spirit of Hunger | Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance | 1454.3 | 2262.3 | 7491.0 | 13 |
| 20 | ours | 5 Spirit of Hunger | Frostscythe x3, Glacial Advance, Frostscythe, Howling Blast | 643.2 | 1211.2 | 2912.5 | 14 |
| 25 | log | 2 Spirit of Hunger | Frostscythe, Glacial Advance, Howling Blast, Frostscythe, Empower Rune Weapon, Glacial Advance | 1109.1 | 1912.9 | 5504.2 | 13 |
| 25 | ours | 3 Spirit of Hunger | Frostscythe x2, Howling Blast, Glacial Advance | 251.2 | 358.8 | 1053.7 | 14 |
| 30 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Frostscythe, Mind Freeze, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Howling Blast | 402.5 | 1282.2 | 4477.7 | 13 |
| 30 | ours | 4 Starvation Effigy, 3 Spirit of Hunger | Frostscythe, Frost Strike, Empower Rune Weapon, Frostscythe, Howling Blast, Frostscythe, Death Strike | 485.1 | 1306.8 | 3401.2 | 15 |
| 35 | log | 1 Keen-Eyed Striker | Glacial Advance, Frostscythe, Glacial Advance, Howling Blast, Frostscythe, Glacial Advance | 0.00 | 1553.9 | 4271.9 | 12 |
| 35 | ours | 4 Starvation Effigy | Howling Blast, Glacial Advance, Frostscythe x2, Frost Strike | 168.7 | 547.8 | 1543.4 | 15 |
| 40 | log | 3 Keen-Eyed Striker | Howling Blast, Empower Rune Weapon, Frostscythe, Glacial Advance, Howling Blast, Glacial Advance | 0.00 | 1316.0 | 3162.1 | 12 |
| 40 | ours | 3 Spirit of Hunger, 2 Starvation Effigy, 1 Thornclaw Gatherer | Frostscythe, Howling Blast, Frost Strike, Mind Freeze, Frostscythe, Frost Strike, Empower Rune Weapon | 206.5 | 566.8 | 1401.9 | 15 |

### DeathKnight-Frost: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 11.7k | 3993.8 | 15.6k | 8026.7 | 56.4k | 24.6k | - | - | - | - | 47.1k |
| Glacial Advance | 10 | 7.00 | 1056.9 | 0.00 | 2756.6 | 0.00 | 10.1k | 0.00 | 387 | 0.00 | 36.0 | - | 13.9k |
| Icy Death Torrent | 0 | 0.00 | 1323.4 | 320.2 | 3421.5 | 1065.5 | 11.0k | 2694.6 | 397 | 67.0 | 39.7 | 60.9 | 11.7k |
| Frostscythe | 18 | 16.0 | 712.6 | 192.5 | 2119.0 | 589.6 | 7444.2 | 1567.8 | 260 | 154.0 | 39.5 | 15.3 | 7926.0 |
| Breath of Sindragosa | 1 | 1.00 | 1194.3 | 179.5 | 753.2 | 186.9 | 2594.1 | 688.9 | 429 | 28.0 | 10.6 | 37.7 | 3486.4 |
| Exterminate | 6 | 0.00 | 844.5 | 0.00 | 353.8 | 0.00 | 1578.8 | 0.00 | 56 | 0.00 | 49.6 | - | 2777.1 |
| Frostwyrm's Fury | 2 | 1.00 | 522.2 | 217.9 | 970.8 | 497.9 | 3910.1 | 2081.6 | 32 | 15.0 | 168.8 | 186.5 | 2605.6 |
| Howling Blast | 7 | 6.00 | 1784.5 | 594.8 | 855.5 | 809.7 | 3312.5 | 2569.0 | 104 | 77.0 | 57.2 | 51.6 | 1979.0 |
| Reaper's Mark | 1 | 1.00 | 686.8 | 633.0 | 223.9 | 0.00 | 1567.0 | 0.00 | 19 | 2.00 | 130.4 | 316.5 | 1844.6 |
| Hypopyrexia | 0 | 0.00 | 222.4 | 0.00 | 301.4 | 0.00 | 1195.7 | 0.00 | 391 | 0.00 | 4.40 | - | 1719.5 |
| Auto Attack | 0 | 0.00 | 1608.3 | 457.1 | 0.00 | 29.1 | 0.00 | 183.2 | 111 | 77.0 | 14.5 | 8.69 | 938.8 |
| Wave of Souls | 0 | 0.00 | 122.5 | 0.00 | 170.6 | 0.00 | 642.2 | 0.00 | 32 | 0.00 | 29.2 | - | 935.4 |
| Frost Fever | 0 | 0.00 | 369.3 | 298.6 | 1094.3 | 1062.8 | 3951.9 | 3301.9 | 230 | 258.0 | 23.5 | 18.1 | 752.1 |
| Void Eruption | 0 | 0.00 | 58.9 | 23.0 | 157.2 | 64.0 | 532.1 | 267.2 | 96 | 52.0 | 7.79 | 6.81 | 394.0 |
| Venomfang Burst | 0 | 0.00 | 29.9 | 8.48 | 73.6 | 42.7 | 313.6 | 127.7 | 87 | 40.0 | 4.79 | 4.47 | 238.2 |
| Rune of Critical Mass | 0 | 0.00 | 15.2 | 0.00 | 45.5 | 0.00 | 151.7 | 0.00 | 14 | 0.00 | 15.2 | - | 212.4 |
| Devour Morsel | 0 | 0.00 | 113.2 | 122.3 | 37.7 | 0.00 | 164.5 | 84.9 | 16 | 9.00 | 19.7 | 23.0 | 108.3 |
| Venomfang | 0 | 0.00 | 0.00 | 0.00 | 2.30 | 0.00 | 67.3 | 23.9 | 35 | 13.0 | 1.99 | 1.84 | 45.7 |
| Claw | 0 | 0.00 | 28.4 | 0.00 | 0.00 | 0.00 | 0.00 | 23.8 | 15 | 15.0 | 1.89 | 1.59 | 4.62 |
| Gnaw | 0 | 0.00 | 0.02 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.02 | - | 0.02 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Anti-Magic Shell | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pillar of Frost | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Absolute Zero | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.00 | - | 0.00 |
| Mind Freeze | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Raise Dead | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 0.00 | 5.93 | 11.3 | 17.8 | 22.6 | 5 | 6.00 | 5.93 | 5.65 | -4.28 |
| Obliterate Off-Hand | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 4.99 | 0 | 2.00 | - | 2.50 | -4.99 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 2.97 | 5.65 | 5.93 | 9.53 | 24 | 43.0 | 0.37 | 0.35 | -6.28 |
| Obliterate | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 11.1 | 0 | 2.00 | - | 5.56 | -11.1 |
| Frost Strike Off-Hand | 0 | 0.00 | 0.00 | 8.24 | 0.00 | 0.00 | 0.00 | 8.98 | 0 | 2.00 | - | 8.61 | -17.2 |
| Frost Strike | 0 | 2.00 | 0.00 | 15.9 | 0.00 | 0.00 | 0.00 | 18.1 | 0 | 2.00 | - | 17.0 | -34.1 |
| Acidbrood Scourge | 0 | 0.00 | 10.8 | 21.0 | 32.5 | 98.3 | 111.3 | 336.7 | 17 | 50.0 | 9.10 | 9.12 | -301.4 |
| Empower Rune Weapon | 5 | 3.00 | 360.4 | 148.4 | 304.0 | 708.1 | 1021.5 | 1938.5 | 74 | 45.0 | 22.8 | 62.1 | -1109.1 |
| Remorseless Winter | 0 | 0.00 | 658.5 | 752.7 | 1869.3 | 2855.1 | 6651.4 | 8589.7 | 541 | 281.0 | 17.0 | 43.4 | -3018.3 |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch, 1 Keen-Eyed Striker | Stampeding Roar, Barkskin, Innervate, Thrash, Skull Bash x2, Moonfire, Ironfur, Moonfire | 0.00 | 44.3 | 430.4 | 8 |
| -10 | ours | 1 Thornclaw Gatherer | Ironfur, Thrash, Ironfur | 0.00 | 10.6 | 580.8 | 11 |
| -5 | log | 2 Territorial Matriarch, 1 Spirit of Hunger | Thrash, Ironfur, Moonfire x2, Growl, Thrash | 0.00 | 103.3 | 473.5 | 13 |
| -5 | ours | 3 Thornclaw Gatherer, 1 Curious Yearling | Moonfire x2, Ironfur, Thrash, Ironfur, Barkskin, Growl | 0.00 | 87.3 | 899.8 | 14 |
| 0 | log | 3 Spirit of Hunger | Ironfur, Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Wild Guardian, Liquid Luster, Thrash, Ironfur, Lunar Beam x2, Thrash, Mangle, Ironfur | 363.1 | 588.2 | 2933.2 | 17 |
| 0 | ours | 3 Keen-Eyed Striker, 1 Earthwhisper Tender, 1 Spirit of Hunger | Moonfire, Ironfur, Thrash, Incarnation: Guardian of Ursoc, Wild Guardian, Voracious Heart of Ula'tek, Liquid Luster, Thrash, Skull Bash, Maul | 215.7 | 461.4 | 1873.8 | 17 |
| 5 | log | 3 Spirit of Hunger, 2 Earthwhisper Tender | Thrash, Maul, Thrash, Ironfur, Mangle, Ironfur, Thrash, Skull Bash x2, Mangle, Ironfur | 1083.1 | 1363.3 | 6859.6 | 18 |
| 5 | ours | 3 Spirit of Hunger, 2 Earthwhisper Tender, 1 Keen-Eyed Striker | Growl, Lunar Beam, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur x2, Mangle | 1031.4 | 2942.2 | 10.2k | 18 |
| 10 | log | 3 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Maul, Thrash, Ironfur x2, Mangle | 1146.5 | 1685.7 | 7286.7 | 18 |
| 10 | ours | 4 Thornclaw Gatherer, 2 Keen-Eyed Striker | Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur | 513.6 | 3870.2 | 12.6k | 18 |
| 15 | log | 2 Territorial Matriarch | Ironfur, Thrash, Soothe, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur x2 | 630.2 | 1434.8 | 4569.6 | 13 |
| 15 | ours | 3 Starvation Effigy, 2 Spirit of Hunger | Thrash, Mangle, Ironfur, Thrash, Ironfur, Soothe, Thrash, Ironfur, Moonfire | 1001.9 | 2419.8 | 6661.7 | 19 |
| 20 | log | 3 Territorial Matriarch, 2 Earthwhisper Tender | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Skull Bash x2, Ironfur, Thrash | 334.6 | 1027.3 | 4504.8 | 13 |
| 20 | ours | 5 Spirit of Hunger | Thrash, Ironfur, Mangle, Thrash, Ironfur, Thrash, Ironfur, Mangle | 998.2 | 2651.6 | 4869.0 | 14 |
| 25 | log | 3 Territorial Matriarch | Ironfur, Mangle, Thrash, Ironfur, Soothe, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 368.7 | 1167.1 | 3905.2 | 13 |
| 25 | ours | 6 Spirit of Hunger | Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur, Mangle, Ironfur | 1135.3 | 2316.9 | 5863.1 | 14 |
| 30 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Thrash, Ironfur x2, Mangle, Thrash, Ironfur, Mangle, Ironfur | 226.3 | 992.8 | 3274.7 | 13 |
| 30 | ours | 3 Spirit of Hunger, 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Thrash, Skull Bash, Ironfur, Mangle, Thrash, Growl, Ironfur, Mangle, Barkskin, Ironfur, Thrash | 467.5 | 1568.8 | 3761.0 | 15 |
| 35 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Barkskin, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 0.00 | 992.0 | 3364.3 | 12 |
| 35 | ours | 5 Thornclaw Gatherer | Ironfur, Mangle, Thrash, Ironfur, Mangle, Thrash, Ironfur, Frenzied Regeneration, Thrash, Ironfur | 267.0 | 1108.7 | 3529.2 | 15 |
| 40 | log | 6 Territorial Matriarch | Moonfire, Ironfur, Moonfire, Thrash, Ironfur, Mangle, Ironfur, Lunar Beam x2, Ironfur, Moonfire | 0.00 | 910.7 | 2832.6 | 12 |
| 40 | ours | 2 Thornclaw Gatherer, 2 Spirit of Hunger, 1 Keen-Eyed Striker | Mangle, Ironfur, Moonfire, Ironfur, Moonfire, Thrash, Ironfur, Mangle, Ironfur | 381.9 | 986.1 | 2285.3 | 15 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 4152.3 | 5155.7 | 7915.3 | 15.3k | 31.9k | 43.6k | - | - | - | - | -20.1k |
| Rune of Critical Mass | 0 | 0.00 | 16.8 | 0.00 | 50.5 | 0.00 | 255.2 | 0.00 | 19 | 0.00 | 17.0 | - | 322.6 |
| Maul | 2 | 1.00 | 66.6 | 26.4 | 0.00 | 0.00 | 0.00 | 0.00 | 2 | 1.00 | 33.3 | 26.4 | 40.2 |
| Devour Morsel | 0 | 0.00 | 49.4 | 68.6 | 31.9 | 29.8 | 95.4 | 39.6 | 11 | 11.0 | 16.1 | 12.5 | 38.6 |
| Rampant Thorn | 0 | 0.00 | 150.3 | 125.2 | 176.1 | 306.0 | 1295.1 | 1160.1 | 334 | 360.0 | 4.85 | 4.42 | 30.2 |
| Auto Attack | 0 | 0.00 | 238.2 | 224.5 | 0.00 | 12.8 | 152.6 | 134.9 | 24 | 23.0 | 16.3 | 16.2 | 18.6 |
| Acidbrood Scourge | 0 | 0.00 | 14.1 | 13.7 | 38.8 | 48.9 | 161.8 | 135.0 | 30 | 29.0 | 7.15 | 6.81 | 17.1 |
| Rune of Lingering | 0 | 0.00 | 3.14 | 0.00 | 3.12 | 3.01 | 16.6 | 7.54 | 58 | 28.0 | 0.39 | 0.38 | 12.4 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.28 | 0.00 | 6.23 | 6.01 | 18.8 | 24.0 | 5 | 5.00 | 6.25 | 6.00 | 1.27 |
| Soothe | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 26 | 24.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 4 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Lunar Beam | 2 | 1.00 | 315.9 | 257.7 | 229.7 | 429.9 | 976.0 | 859.8 | 66 | 66.0 | 23.1 | 23.4 | -25.7 |
| Spirit's Wrath | 0 | 0.00 | 331.5 | 0.00 | 93.9 | 421.5 | 1005.8 | 1087.2 | 23 | 22.0 | 62.2 | 68.6 | -77.4 |
| Void Eruption | 0 | 0.00 | 17.2 | 16.7 | 62.1 | 95.7 | 162.7 | 254.3 | 39 | 78.0 | 6.20 | 4.70 | -124.7 |
| Starsurge | 0 | 0.00 | 0.00 | 0.00 | 102.4 | 92.3 | 169.0 | 428.3 | 8 | 10.0 | 33.9 | 52.1 | -249.2 |
| Vicious Brambles | 0 | 0.00 | 209.0 | 233.5 | 19.0 | 301.5 | 463.4 | 1040.8 | 79 | 124.0 | 8.75 | 12.7 | -884.5 |
| Moonfire | 0 | 2.00 | 463.3 | 468.7 | 1179.3 | 1778.3 | 3872.3 | 4825.4 | 325 | 389.0 | 17.0 | 18.2 | -1557.5 |
| Mangle | 12 | 12.0 | 455.8 | 1215.9 | 47.4 | 943.2 | 2109.1 | 3797.9 | 36 | 48.0 | 72.6 | 124.1 | -3344.7 |
| Thrash | 18 | 17.0 | 1814.8 | 2504.9 | 5874.9 | 10.8k | 21.1k | 29.8k | 516 | 637.0 | 55.9 | 67.7 | -14.3k |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Thornclaw Gatherer | Gather Berries, Stealth, Shadowstrike | 0.00 | 0.00 | 72.1 | 1 |
| -10 | ours | 2 Earthwhisper Tender, 1 Thornclaw Gatherer | Shuriken Storm, Backstab, Shuriken Storm | 0.00 | 0.00 | 247.1 | 8 |
| -5 | log | 1 Earthwhisper Tender | Backstab | 0.00 | 0.00 | 88.1 | 6 |
| -5 | ours | 1 Earthwhisper Tender | Shuriken Storm, Kick | 0.00 | 0.00 | 158.8 | 8 |
| 0 | log | 1 Earthwhisper Tender, 1 Spirit of Hunger | Backstab x2, Potion of Recklessness | 60.7 | 41.7 | 263.5 | 16 |
| 0 | ours | 1 Territorial Matriarch, 1 Earthwhisper Tender | Shuriken Toss, Shuriken Storm | 12.6 | 17.8 | 122.9 | 15 |
| 5 | log | 2 Spirit of Hunger | Shuriken Storm x2, Goremaw's Bite, Shadow Blades, Shadow Dance, Voracious Heart of Ula'tek, Secret Technique x2, Shuriken Storm x2 | 2218.9 | 2871.0 | 13.4k | 18 |
| 5 | ours | 2 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Potion of Recklessness, Shuriken Storm, Feint, Stoneform, Cloak of Shadows, Goremaw's Bite | 54.7 | 261.1 | 610.2 | 17 |
| 10 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Coup de Grace, Cloak of Shadows | 3519.6 | 3361.1 | 14.2k | 18 |
| 10 | ours | 3 Territorial Matriarch, 2 Starvation Effigy | Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Secret Technique, Shuriken Storm, Coup de Grace, Shuriken Storm, Black Powder | 1086.4 | 7036.6 | 17.6k | 18 |
| 15 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Shadow Dance, Black Powder, Kick, Shuriken Storm x2, Black Powder, Shuriken Storm x2 | 2543.7 | 3913.3 | 12.2k | 13 |
| 15 | ours | 2 Starvation Effigy, 1 Territorial Matriarch, 1 Spirit of Hunger | Tricks of the Trade, Shuriken Storm, Feint, Black Powder, Shiv, Shadow Dance, Black Powder | 1015.6 | 4724.5 | 9790.4 | 19 |
| 20 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Secret Technique x2, Black Powder, Shuriken Storm x2 | 2948.5 | 5144.6 | 13.7k | 13 |
| 20 | ours | 5 Spirit of Hunger | Shuriken Storm, Black Powder, Shuriken Storm, Black Powder, Kick, Shuriken Storm | 1311.5 | 5103.8 | 9891.4 | 14 |
| 25 | log | 1 Spirit of Hunger | Black Powder x2, Shuriken Storm x2, Coup de Grace, Black Powder | 1163.9 | 1552.2 | 4611.7 | 13 |
| 25 | ours | 5 Spirit of Hunger | Feint, Black Powder, Shuriken Storm, Secret Technique, Shuriken Storm, Coup de Grace | 1294.0 | 3352.6 | 7030.7 | 14 |
| 30 | log |  | Shuriken Storm x2, Black Powder x2, Shuriken Storm x2, Black Powder | 164.9 | 896.8 | 2575.8 | 14 |
| 30 | ours | 4 Spirit of Hunger | Evasion, Crimson Vial, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 357.6 | 816.2 | 2417.0 | 15 |
| 35 | log | 1 Territorial Matriarch | Black Powder, Feint, Shuriken Storm x2, Shadow Dance, Secret Technique x2, Shuriken Storm x2, Black Powder | 0.00 | 2007.1 | 7441.6 | 12 |
| 35 | ours | 3 Spirit of Hunger | Black Powder, Shuriken Storm x2, Feint | 223.3 | 576.1 | 1450.2 | 15 |
| 40 | log | 1 Earthwhisper Tender | Black Powder, Shuriken Storm x2, Black Powder x2, Kick, Shuriken Storm x2 | 0.00 | 1337.9 | 4154.4 | 12 |
| 40 | ours | 2 Starvation Effigy, 2 Spirit of Hunger, 1 Thornclaw Gatherer | Shuriken Storm, Shadow Dance, Secret Technique, Shuriken Storm, Coup de Grace, Black Powder | 757.1 | 1430.6 | 3395.2 | 15 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.6k | 4927.3 | 17.2k | 20.6k | 59.2k | 45.5k | - | - | - | - | 18.0k |
| Secret Technique | 4 | 2.00 | 1761.7 | 655.2 | 2555.6 | 2541.0 | 10.2k | 6616.4 | 93 | 96.0 | 156.3 | 102.2 | 4719.0 |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1032.0 | 317.8 | 1842.4 | 1325.9 | 5853.9 | 4637.9 | 31 | 32.0 | 281.6 | 196.3 | 2446.7 |
| Shadow Blades | 1 | 1.00 | 1347.4 | 538.8 | 2142.1 | 2047.8 | 7124.9 | 5658.8 | 698 | 541.0 | 15.2 | 15.2 | 2369.0 |
| Black Powder | 10 | 6.00 | 720.6 | 819.4 | 2932.4 | 2473.9 | 7937.7 | 5992.6 | 139 | 90.0 | 83.4 | 103.2 | 2304.9 |
| Nimble Flurry | 0 | 0.00 | 0.00 | 457.9 | 2464.5 | 1862.6 | 6827.0 | 4685.5 | 804 | 840.0 | 11.6 | 8.34 | 2285.6 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 436.9 | 262.6 | 1219.7 | 894.1 | 3672.5 | 2219.7 | 139 | 88.0 | 38.3 | 38.4 | 1952.7 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2993.1 | 0.00 | 0.00 | 4261.3 | 4204.3 | 2125.4 | 39 | 825.0 | 184.5 | 7.74 | 810.7 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 461.7 | 442.4 | 1677.4 | 2074.8 | 5726.8 | 4864.6 | 86 | 88.0 | 91.5 | 83.9 | 484.1 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1216.5 | 229.1 | 0.00 | 0.00 | 0.00 | 561.3 | 12 | 12.0 | 101.4 | 65.9 | 426.1 |
| Lingering Shadow | 0 | 0.00 | 485.6 | 462.7 | 1255.5 | 1320.3 | 3388.8 | 2968.9 | 359 | 260.0 | 14.3 | 18.3 | 378.0 |
| Rune of Critical Mass | 0 | 0.00 | 7.70 | 0.00 | 49.2 | 0.00 | 147.7 | 0.00 | 13 | 0.00 | 15.7 | - | 204.6 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 488.4 | 99.9 | 0.00 | 0.00 | 0.00 | 195.6 | 2 | 2.00 | 244.2 | 147.7 | 192.9 |
| Auto Attack | 0 | 0.00 | 472.2 | 248.8 | 0.00 | 21.2 | 3.41 | 147.1 | 105 | 101.0 | 4.53 | 4.13 | 58.5 |
| Backstab | 2 | 0.00 | 25.0 | 0.00 | 0.00 | 0.00 | 25.5 | 0.00 | 2 | 0.00 | 25.2 | - | 50.5 |
| Acidbrood Scourge | 0 | 0.00 | 22.6 | 22.1 | 65.1 | 95.1 | 288.4 | 221.1 | 46 | 43.0 | 8.18 | 7.87 | 37.9 |
| Devour Morsel | 0 | 0.00 | 144.1 | 85.4 | 0.00 | 13.6 | 89.1 | 98.8 | 13 | 10.0 | 17.9 | 19.8 | 35.5 |
| Breath of Corruption | 0 | 0.00 | 38.4 | 0.00 | 0.00 | 0.00 | 0.00 | 17.2 | 1 | 1.00 | 38.4 | 17.2 | 21.2 |
| Instant Poison | 0 | 0.00 | 45.0 | 21.2 | 37.8 | 35.0 | 91.7 | 97.8 | 186 | 176.0 | 0.94 | 0.88 | 20.5 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 0.00 | 17.8 | 5.66 | 41.5 | 39.6 | 11 | 8.00 | 5.93 | 5.65 | 20.0 |
| Goremaw's Bite | 1 | 1.00 | 201.2 | 0.00 | 0.00 | 390.5 | 372.6 | 171.0 | 28 | 39.0 | 20.5 | 14.4 | 12.3 |
| Rune of Lingering | 0 | 0.00 | 2.96 | 0.00 | 6.68 | 2.82 | 17.4 | 17.6 | 73 | 58.0 | 0.37 | 0.35 | 6.52 |
| Cloak of Shadows | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shuriken Toss | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.93 | 0 | 1.00 | - | 0.93 | -0.93 |
| Shiv | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 3.64 | 0 | 1.00 | - | 3.64 | -3.64 |
| Unseen Blade | 0 | 0.00 | 368.8 | 0.00 | 0.00 | 0.00 | 0.00 | 389.1 | 8 | 8.00 | 46.1 | 48.6 | -20.3 |
| Lashe Macabre | 0 | 0.00 | 43.6 | 0.00 | 213.7 | 0.00 | 279.9 | 576.2 | 9 | 9.00 | 59.7 | 64.0 | -38.9 |
| Void Eruption | 0 | 0.00 | 9.95 | 19.2 | 43.3 | 111.8 | 141.1 | 283.8 | 31 | 78.0 | 6.27 | 5.32 | -220.4 |
| Shuriken Storm | 22 | 12.0 | 288.8 | 244.9 | 711.3 | 1169.7 | 2734.3 | 2917.4 | 161 | 181.0 | 23.2 | 23.9 | -597.6 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Wind Rush Totem, Riptide | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Earthwhisper Tender | Healing Stream Totem, Wind Shear, Riptide, Flame Shock | 0.00 | 0.00 | 57.0 | 2 |
| -5 | log |  | Healing Wave, Unleash Life, Nature's Swiftness, Chain Heal | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  |  | 0.00 | 0.00 | 20.2 | 1 |
| 0 | log |  | Riptide, Surging Totem, Heroism, Stormstream Totem, Chain Heal, Liquid Luster, Healing Wave, Healing Stream Totem, Chain Heal | 16.8 | 46.9 | 299.9 | 12 |
| 0 | ours | 1 Keen-Eyed Striker | Flame Shock, Surging Totem, Nature's Swiftness, Riptide, Heroism | 0.00 | 21.3 | 15.7 | 2 |
| 5 | log | 1 Spirit of Hunger | Healing Wave, Riptide, Chain Lightning, Healing Stream Totem, Chain Heal | 145.5 | 170.2 | 860.0 | 17 |
| 5 | ours |  | Chain Heal, Liquid Luster, Riptide, Unleash Life, Chain Heal, Stormstream Totem | 15.6 | 145.4 | 543.3 | 17 |
| 10 | log |  | Chain Heal, Healing Tide Totem, Healing Wave, Riptide | 71.8 | 89.4 | 723.9 | 14 |
| 10 | ours |  | Healing Tide Totem, Riptide, Healing Stream Totem, Chain Heal x2 | 31.5 | 244.9 | 592.8 | 17 |
| 15 | log |  | Chain Heal x2 | 55.1 | 222.8 | 538.2 | 12 |
| 15 | ours |  | Chain Heal, Stoneform, Chain Heal, Riptide | 17.4 | 107.1 | 264.5 | 13 |
| 20 | log | 1 Spirit of Hunger | Chain Lightning, Totemic Projection, Chain Heal | 165.5 | 76.8 | 522.8 | 11 |
| 20 | ours |  | Healing Stream Totem, Chain Heal x2, Riptide | 18.4 | 92.0 | 433.3 | 12 |
| 25 | log |  | Riptide, Healing Wave, Surging Totem, Healing Wave | 100.5 | 177.3 | 810.6 | 12 |
| 25 | ours |  | Chain Heal x2, Surging Totem, Riptide | 78.7 | 233.8 | 253.6 | 11 |
| 30 | log |  | Healing Wave, Riptide, Unleash Life, Chain Heal, Riptide, Healing Stream Totem, Chain Heal | 105.2 | 139.9 | 512.1 | 12 |
| 30 | ours |  | Healing Wave, Chain Heal, Healing Wave, Chain Heal | 0.00 | 180.2 | 317.3 | 12 |
| 35 | log |  | Totemic Projection, Riptide, Chain Heal | 0.00 | 210.1 | 468.5 | 12 |
| 35 | ours |  | Riptide, Healing Wave, Chain Heal, Spirit Link Totem, Spiritwalker's Grace, Healing Stream Totem | 55.5 | 138.1 | 576.5 | 14 |
| 40 | log | 2 Thornclaw Gatherer | Chain Lightning x2 | 0.00 | 193.5 | 963.2 | 12 |
| 40 | ours |  | Riptide, Healing Wave, Chain Heal x2 | 66.6 | 230.6 | 299.0 | 10 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 660.5 | 161.7 | 865.7 | 844.5 | 4085.9 | 2201.2 | - | - | - | - | 2404.6 |
| Acid Rain | 0 | 0.00 | 421.0 | 161.7 | 865.7 | 764.6 | 3792.6 | 2159.1 | 207 | 135.0 | 24.5 | 22.9 | 1993.8 |
| Chain Lightning | 2 | 0.00 | 238.8 | 0.00 | 0.00 | 0.00 | 293.3 | 0.00 | 6 | 0.00 | 88.7 | - | 532.1 |
| Auto Attack | 0 | 0.00 | 0.70 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.70 | - | 0.70 |
| Totemic Projection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 5 | 6.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Tide Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 7 | 11.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 6 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Flame Shock | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 79.9 | 0.00 | 42.1 | 0 | 20.0 | - | 6.10 | -122.0 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  | Die by the Sword | 0.00 | 0.00 | 93.6 | 4 |
| -5 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Overpower, Cleave, Mortal Strike, Pummel | 0.00 | 17.1 | 695.3 | 5 |
| -5 | ours |  |  | 0.00 | 5.18 | 40.8 | 9 |
| 0 | log | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Overpower, Cleave, Battle Stance, Execute, Overpower, Cleave, Potion of Recklessness | 358.7 | 473.7 | 2431.3 | 17 |
| 0 | ours |  | Battle Stance | 4.75 | 24.4 | 146.6 | 16 |
| 5 | log | 3 Spirit of Hunger | Avatar, Colossus Smash, Execute, Cleave, Bladestorm, Mortal Strike x2 | 2003.5 | 1385.1 | 6443.1 | 18 |
| 5 | ours | 3 Spirit of Hunger, 3 Territorial Matriarch | Cleave, Overpower x2, Potion of Recklessness, Avatar, Colossus Smash, Execute, Shadowmeld, Cleave | 686.3 | 1466.0 | 3936.6 | 16 |
| 10 | log | 5 Spirit of Hunger | Mortal Strike, Spell Reflection, Mortal Strike, Cleave, Execute, Overpower, Cleave, Overpower | 2893.4 | 2180.3 | 9522.3 | 18 |
| 10 | ours | 1 Territorial Matriarch | Execute, Bladestorm | 201.2 | 2586.4 | 7177.3 | 18 |
| 15 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Cleave, Pummel, Mortal Strike, Sweeping Strikes, Cleave, Execute | 2056.9 | 1344.6 | 4112.5 | 13 |
| 15 | ours | 3 Spirit of Hunger, 2 Territorial Matriarch, 1 Starvation Effigy | Cleave, Sweeping Strikes, Mortal Strike, Pummel, Execute, Cleave, Execute, Overpower | 1024.8 | 2100.5 | 5831.2 | 19 |
| 20 | log | 4 Spirit of Hunger | Overpower, Cleave, Execute, Bladestorm, Mortal Strike x2 | 2241.3 | 1619.9 | 5821.9 | 13 |
| 20 | ours | 6 Spirit of Hunger | Cleave, Overpower, Mortal Strike, Overpower, Cleave, Execute | 1514.0 | 1746.2 | 5046.0 | 14 |
| 25 | log | 6 Spirit of Hunger | Mortal Strike x3, Cleave, Execute, Overpower, Cleave, Execute | 2264.2 | 1583.9 | 5765.7 | 13 |
| 25 | ours | 5 Spirit of Hunger, 1 Thornclaw Gatherer | Mortal Strike, Cleave, Slam, Overpower, Mortal Strike, Cleave | 1698.8 | 1249.8 | 3510.0 | 14 |
| 30 | log | 2 Spirit of Hunger, 2 Thornclaw Gatherer | Mortal Strike, Die by the Sword, Cleave, Execute, Overpower, Cleave, Execute | 877.6 | 795.8 | 3899.0 | 14 |
| 30 | ours | 5 Spirit of Hunger | Execute, Overpower, Rallying Cry, Cleave, Execute, Overpower | 1561.9 | 1135.2 | 2573.1 | 15 |
| 35 | log | 3 Thornclaw Gatherer, 1 Earthwhisper Tender | Colossus Smash, Cleave, Execute, Pummel, Bladestorm, Mortal Strike x2 | 0.00 | 1517.8 | 5832.8 | 12 |
| 35 | ours | 4 Starvation Effigy, 1 Spirit of Hunger | Cleave, Defensive Stance, Spell Reflection, Pummel, Overpower, Colossus Smash, Cleave, Bladestorm | 557.3 | 994.6 | 2987.1 | 15 |
| 40 | log | 3 Thornclaw Gatherer, 2 Territorial Matriarch | Mortal Strike x3, Cleave, Overpower, Execute | 0.00 | 1427.4 | 6281.2 | 12 |
| 40 | ours | 2 Thornclaw Gatherer, 1 Spirit of Hunger | Battle Stance, Execute, Cleave, Execute | 982.2 | 2250.0 | 7650.5 | 15 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.7k | 5699.0 | 9036.5 | 9599.3 | 35.9k | 26.8k | - | - | - | - | 15.5k |
| Bladestorm | 2 | 1.00 | 776.5 | 66.0 | 2207.1 | 1655.0 | 8437.7 | 4507.1 | 291 | 162.0 | 39.2 | 38.4 | 5193.2 |
| Cleave | 11 | 8.00 | 497.9 | 359.1 | 1327.3 | 1331.1 | 4677.4 | 3149.4 | 143 | 116.0 | 45.5 | 41.7 | 1663.0 |
| Reap the Storm | 0 | 0.00 | 848.6 | 635.3 | 2321.7 | 2851.3 | 8756.4 | 7204.9 | 146 | 136.0 | 81.7 | 78.6 | 1235.1 |
| Execute | 9 | 6.00 | 1559.0 | 471.3 | 0.00 | 354.5 | 1398.8 | 1200.6 | 17 | 12.0 | 174.0 | 168.9 | 931.4 |
| Mortal Strike | 11 | 4.00 | 1832.9 | 411.1 | 0.00 | 60.2 | 276.0 | 783.2 | 13 | 10.0 | 162.2 | 125.4 | 854.3 |
| Perfected Guillotine | 0 | 0.00 | 265.7 | 90.9 | 267.8 | 48.1 | 788.1 | 338.6 | 12 | 8.00 | 110.1 | 59.7 | 843.9 |
| Slayer's Strike | 0 | 0.00 | 2196.2 | 1103.2 | 0.00 | 0.00 | 0.00 | 290.3 | 17 | 13.0 | 129.2 | 107.2 | 802.7 |
| Heroic Strike | 0 | 0.00 | 880.8 | 212.0 | 0.00 | 306.2 | 847.1 | 524.4 | 8 | 4.00 | 216.0 | 260.7 | 685.3 |
| Overpower | 6 | 7.00 | 954.9 | 810.5 | 0.00 | 0.00 | 1000.3 | 641.3 | 12 | 13.0 | 162.9 | 111.7 | 503.4 |
| Deep Wounds | 0 | 0.00 | 836.1 | 215.2 | 141.2 | 179.6 | 449.9 | 530.8 | 116 | 103.0 | 12.3 | 8.99 | 501.5 |
| Concussive Slam | 0 | 0.00 | 15.4 | 34.5 | 446.6 | 469.9 | 1624.0 | 1127.7 | 131 | 125.0 | 15.9 | 13.1 | 453.9 |
| Slam | 0 | 1.00 | 820.2 | 456.3 | 364.3 | 158.5 | 436.0 | 575.9 | 14 | 13.0 | 115.8 | 91.6 | 429.9 |
| Acidbrood Scourge | 0 | 0.00 | 46.8 | 15.9 | 135.6 | 47.3 | 480.9 | 172.7 | 68 | 29.0 | 9.75 | 8.13 | 427.4 |
| Spell Reflection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 309.3 | 0.00 | 1 | 0.00 | 309.3 | - | 309.3 |
| Dreadnaught | 0 | 0.00 | 0.00 | 133.3 | 1010.1 | 1104.2 | 3124.4 | 2591.3 | 121 | 173.0 | 34.2 | 22.1 | 305.7 |
| Rune of Critical Mass | 0 | 0.00 | 12.2 | 0.00 | 30.4 | 0.00 | 140.7 | 0.00 | 17 | 0.00 | 10.8 | - | 183.4 |
| Rend | 0 | 0.00 | 135.8 | 132.7 | 374.0 | 445.3 | 1459.2 | 1217.5 | 242 | 237.0 | 8.14 | 7.58 | 173.4 |
| Auto Attack | 0 | 0.00 | 868.1 | 374.7 | 0.00 | 0.00 | 14.2 | 360.4 | 23 | 18.0 | 38.4 | 40.8 | 147.2 |
| Venomfang Burst | 0 | 0.00 | 73.6 | 65.3 | 230.1 | 302.2 | 815.6 | 718.7 | 218 | 219.0 | 5.13 | 4.96 | 33.2 |
| Colossus Smash | 1 | 1.00 | 14.0 | 31.9 | 91.8 | 128.3 | 416.9 | 333.2 | 18 | 16.0 | 29.0 | 30.8 | 29.4 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 3.53 | 0.00 | 2.82 | 17.6 | 13.9 | 48 | 57.0 | 0.37 | 0.35 | -2.62 |
| Charge | 0 | 0.00 | 0.00 | 2.69 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 1.00 | - | 2.69 | -2.69 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 11.3 | 5.93 | 5.66 | 35.6 | 28.0 | 7 | 8.00 | 5.93 | 5.62 | -3.44 |
| Venomfang | 0 | 0.00 | 39.8 | 38.3 | 22.4 | 10.9 | 91.1 | 119.6 | 75 | 78.0 | 2.04 | 2.16 | -15.6 |
| Void Eruption | 0 | 0.00 | 21.1 | 24.1 | 60.2 | 138.2 | 283.0 | 388.2 | 57 | 83.0 | 6.39 | 6.63 | -186.2 |


