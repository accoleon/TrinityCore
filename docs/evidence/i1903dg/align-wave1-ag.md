# mplus-compare: 87RHznXKB94bpfDg#57 against w1

Command: `mplus-compare align --ref 27263458 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/bots-events.sqlite --party ag --on 245855 --watch 241816 --window 0-150 --span 45 --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --out /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/al/ag`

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
| Keen-Eyed Striker | w1 run 5 ag | 20.9 | -10.1 | 71.3 | 81.3 | 24.5k |
| Keen-Eyed Striker | w1 run 5 ag | 31.0 | 0.00 | 55.0 | 55.0 | 24.5k |
| Keen-Eyed Striker | w1 run 5 ag | 32.8 | 1.83 | 74.9 | 73.1 | 24.5k |
| Spirit of Hunger | w1 run 5 ag | 31.0 | 0.00 | 61.6 | 61.6 | 42.5k |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| DeathKnight-Frost | log | 83.6k | 11.7k | 11 | 0.91 | Spirit of Hunger 91%, Earthwhisper Tender 9% |
| DeathKnight-Frost | w1 run 5 ag | 42.1k | 2810.6 | 10 | 0.00 | Territorial Matriarch 80%, Curious Yearling 20% |
| Druid-Guardian | log | 44.0k | 4152.3 | 11 | 0.82 | Spirit of Hunger 82%, Earthwhisper Tender 18% |
| Druid-Guardian | w1 run 5 ag | 67.7k | 6399.0 | 15 | 0.60 | Spirit of Hunger 60%, Earthwhisper Tender 20%, Territorial Matriarch 20% |
| Rogue-Subtlety | log | 89.0k | 12.6k | 5 | 0.80 | Spirit of Hunger 80%, Earthwhisper Tender 20% |
| Rogue-Subtlety | w1 run 5 ag | 71.2k | 9267.5 | 11 | 0.64 | Spirit of Hunger 64%, Starvation Effigy 18%, Keen-Eyed Striker 9% |
| Shaman-Restoration | log | 5612.0 | 660.5 | 1 | 1.00 | Spirit of Hunger 100% |
| Shaman-Restoration | w1 run 5 ag | 5535.3 | 429.1 | 1 | 0.00 | Territorial Matriarch 100% |
| Warrior-Arms | log | 57.6k | 12.7k | 11 | 0.91 | Spirit of Hunger 91%, Thornclaw Gatherer 9% |
| Warrior-Arms | w1 run 5 ag | 46.5k | 7971.1 | 13 | 0.31 | Spirit of Hunger 31%, Territorial Matriarch 23%, Starvation Effigy 23% |

### DeathKnight-Frost: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 3 Thornclaw Gatherer | Death Strike, Frostscythe, Howling Blast, Glacial Advance | 0.00 | 2.71 | 271.8 | 8 |
| -5 | log | 1 Warding Incense | Burn Incense | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours | 2 Curious Yearling | Howling Blast, Frostscythe | 0.00 | 32.9 | 331.5 | 10 |
| 0 | log | 4 Spirit of Hunger | Potion of Recklessness, Empower Rune Weapon, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Breath of Sindragosa, Frostscythe, Empower Rune Weapon, Exterminate, Frostwyrm's Fury, Exterminate | 1207.3 | 1221.5 | 4713.0 | 18 |
| 0 | ours | 2 Curious Yearling | Glacial Advance, Potion of Recklessness, Empower Rune Weapon, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Breath of Sindragosa | 67.0 | 349.2 | 1518.9 | 17 |
| 5 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Frostscythe, Exterminate, Howling Blast, Exterminate, Frostscythe, Empower Rune Weapon, Exterminate, Frostscythe, Exterminate, Glacial Advance, Mind Freeze, Frostscythe | 2905.0 | 2450.2 | 11.8k | 18 |
| 5 | ours | 4 Territorial Matriarch | Frostwyrm's Fury, Frostscythe x2, Howling Blast, Glacial Advance, Empower Rune Weapon | 681.3 | 2569.1 | 12.3k | 18 |
| 10 | log | 2 Spirit of Hunger | Howling Blast, Frostscythe, Glacial Advance, Frostwyrm's Fury, Frostscythe, Howling Blast, Frostscythe, Glacial Advance | 2557.6 | 3388.0 | 14.3k | 18 |
| 10 | ours | 4 Territorial Matriarch | Mind Freeze, Frostscythe, Glacial Advance x2, Empower Rune Weapon, Frostscythe, Howling Blast, Glacial Advance | 768.6 | 1872.0 | 7976.7 | 18 |
| 15 | log | 2 Spirit of Hunger | Anti-Magic Shell, Frostscythe, Glacial Advance, Frostscythe, Howling Blast, Frostscythe, Empower Rune Weapon, Frostscythe | 2093.3 | 3512.4 | 10.3k | 13 |
| 15 | ours | 4 Spirit of Hunger | Glacial Advance, Frostscythe, Howling Blast, Frostscythe x2 | 417.6 | 1185.1 | 2943.2 | 14 |
| 20 | log | 2 Spirit of Hunger | Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance | 1454.3 | 2262.3 | 7491.0 | 13 |
| 20 | ours | 3 Spirit of Hunger, 2 Territorial Matriarch | Frostscythe x4, Howling Blast | 270.4 | 647.3 | 2307.4 | 13 |
| 25 | log | 2 Spirit of Hunger | Frostscythe, Glacial Advance, Howling Blast, Frostscythe, Empower Rune Weapon, Glacial Advance | 1109.1 | 1912.9 | 5504.2 | 13 |
| 25 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Frostscythe, Stoneform, Glacial Advance, Frostscythe, Glacial Advance, Frost Strike, Empower Rune Weapon, Frostscythe | 533.5 | 1016.4 | 2903.0 | 13 |
| 30 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Frostscythe, Mind Freeze, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Howling Blast | 402.5 | 1282.2 | 4477.7 | 13 |
| 30 | ours | 4 Territorial Matriarch | Death Strike, Howling Blast, Frostscythe, Howling Blast, Glacial Advance | 168.0 | 655.9 | 2769.2 | 14 |
| 35 | log | 1 Keen-Eyed Striker | Glacial Advance, Frostscythe, Glacial Advance, Howling Blast, Frostscythe, Glacial Advance | 0.00 | 1553.9 | 4271.9 | 12 |
| 35 | ours | 6 Starvation Effigy | Frostscythe, Death Strike, Howling Blast, Empower Rune Weapon, Frostscythe x2 | 368.8 | 1098.5 | 3693.5 | 14 |
| 40 | log | 3 Keen-Eyed Striker | Howling Blast, Empower Rune Weapon, Frostscythe, Glacial Advance, Howling Blast, Glacial Advance | 0.00 | 1316.0 | 3162.1 | 12 |
| 40 | ours | 2 Spirit of Hunger, 1 Territorial Matriarch | Glacial Advance, Frost Strike, Frostscythe, Howling Blast | 339.6 | 498.2 | 1493.6 | 14 |

### DeathKnight-Frost: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 11.7k | 2810.6 | 15.6k | 8033.0 | 56.4k | 31.3k | - | - | - | - | 41.5k |
| Glacial Advance | 10 | 8.00 | 1056.9 | 0.00 | 2756.6 | 0.00 | 10.1k | 0.00 | 387 | 0.00 | 36.0 | - | 13.9k |
| Icy Death Torrent | 0 | 0.00 | 1323.4 | 243.2 | 3421.5 | 1094.6 | 11.0k | 3080.3 | 397 | 77.0 | 39.7 | 57.4 | 11.3k |
| Frostscythe | 18 | 14.0 | 712.6 | 239.7 | 2119.0 | 623.9 | 7444.2 | 2244.6 | 260 | 150.0 | 39.5 | 20.7 | 7167.7 |
| Exterminate | 6 | 0.00 | 844.5 | 0.00 | 353.8 | 0.00 | 1578.8 | 0.00 | 56 | 0.00 | 49.6 | - | 2777.1 |
| Breath of Sindragosa | 1 | 1.00 | 1194.3 | 121.0 | 753.2 | 379.7 | 2594.1 | 1710.8 | 429 | 63.0 | 10.6 | 35.1 | 2330.2 |
| Frostwyrm's Fury | 2 | 1.00 | 522.2 | 113.7 | 970.8 | 758.8 | 3910.1 | 2697.1 | 32 | 17.0 | 168.8 | 210.0 | 1833.5 |
| Hypopyrexia | 0 | 0.00 | 222.4 | 0.00 | 301.4 | 0.00 | 1195.7 | 0.00 | 391 | 0.00 | 4.40 | - | 1719.5 |
| Reaper's Mark | 1 | 1.00 | 686.8 | 0.00 | 223.9 | 0.00 | 1567.0 | 890.5 | 19 | 2.00 | 130.4 | 445.3 | 1587.1 |
| Auto Attack | 0 | 0.00 | 1608.3 | 151.2 | 0.00 | 8.64 | 0.00 | 278.4 | 111 | 65.0 | 14.5 | 6.74 | 1170.0 |
| Frost Fever | 0 | 0.00 | 369.3 | 234.3 | 1094.3 | 903.4 | 3951.9 | 3165.1 | 230 | 231.0 | 23.5 | 18.6 | 1112.7 |
| Wave of Souls | 0 | 0.00 | 122.5 | 0.00 | 170.6 | 0.00 | 642.2 | 0.00 | 32 | 0.00 | 29.2 | - | 935.4 |
| Void Eruption | 0 | 0.00 | 58.9 | 20.8 | 157.2 | 54.1 | 532.1 | 189.7 | 96 | 43.0 | 7.79 | 6.15 | 483.6 |
| Howling Blast | 7 | 5.00 | 1784.5 | 457.2 | 855.5 | 1018.0 | 3312.5 | 4189.3 | 104 | 72.0 | 57.2 | 78.7 | 288.0 |
| Venomfang Burst | 0 | 0.00 | 29.9 | 8.14 | 73.6 | 42.7 | 313.6 | 103.4 | 87 | 40.0 | 4.79 | 3.86 | 262.7 |
| Rune of Critical Mass | 0 | 0.00 | 15.2 | 0.00 | 45.5 | 0.00 | 151.7 | 0.00 | 14 | 0.00 | 15.2 | - | 212.4 |
| Devour Morsel | 0 | 0.00 | 113.2 | 0.00 | 37.7 | 0.00 | 164.5 | 154.1 | 16 | 10.0 | 19.7 | 15.4 | 161.4 |
| Venomfang | 0 | 0.00 | 0.00 | 1.03 | 2.30 | 0.00 | 67.3 | 27.9 | 35 | 19.0 | 1.99 | 1.52 | 40.7 |
| Acidbrood Scourge | 0 | 0.00 | 10.8 | 5.56 | 32.5 | 29.2 | 111.3 | 87.5 | 17 | 13.0 | 9.10 | 9.40 | 32.4 |
| Claw | 0 | 0.00 | 28.4 | 0.00 | 0.00 | 0.00 | 0.00 | 22.0 | 15 | 17.0 | 1.89 | 1.29 | 6.42 |
| Gnaw | 0 | 0.00 | 0.02 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.02 | - | 0.02 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Absolute Zero | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.00 | - | 0.00 |
| Anti-Magic Shell | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pillar of Frost | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Raise Dead | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Mind Freeze | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Death Strike | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 7.53 | 0 | 1.00 | - | 7.53 | -7.53 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 2.97 | 0.00 | 5.93 | 18.7 | 24 | 53.0 | 0.37 | 0.35 | -9.81 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 0.00 | 5.93 | 0.00 | 17.8 | 45.2 | 5 | 8.00 | 5.93 | 5.65 | -15.6 |
| Frost Strike Off-Hand | 0 | 0.00 | 0.00 | 30.5 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 1.00 | - | 30.5 | -30.5 |
| Frost Strike | 0 | 1.00 | 0.00 | 62.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 1.00 | - | 62.0 | -62.0 |
| Remorseless Winter | 0 | 0.00 | 658.5 | 813.4 | 1869.3 | 2192.6 | 6651.4 | 8992.9 | 541 | 260.0 | 17.0 | 46.1 | -2819.7 |
| Empower Rune Weapon | 5 | 4.00 | 360.4 | 308.9 | 304.0 | 927.4 | 1021.5 | 3374.8 | 74 | 62.0 | 22.8 | 74.4 | -2925.2 |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch, 1 Keen-Eyed Striker | Stampeding Roar, Barkskin, Innervate, Thrash, Skull Bash x2, Moonfire, Ironfur, Moonfire | 0.00 | 44.3 | 430.4 | 8 |
| -10 | ours | 1 Thornclaw Gatherer | Ironfur, Thrash | 0.00 | 118.2 | 767.9 | 11 |
| -5 | log | 2 Territorial Matriarch, 1 Spirit of Hunger | Thrash, Ironfur, Moonfire x2, Growl, Thrash | 0.00 | 103.3 | 473.5 | 13 |
| -5 | ours | 3 Thornclaw Gatherer, 1 Earthwhisper Tender, 1 Curious Yearling | Moonfire, Skull Bash, Ironfur, Mangle, Moonfire, Barkskin, Ironfur, Growl | 0.00 | 55.1 | 534.7 | 13 |
| 0 | log | 3 Spirit of Hunger | Ironfur, Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Wild Guardian, Liquid Luster, Thrash, Ironfur, Lunar Beam x2, Thrash, Mangle, Ironfur | 363.1 | 588.2 | 2933.2 | 17 |
| 0 | ours | 3 Earthwhisper Tender, 2 Territorial Matriarch | Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Liquid Luster, Wild Guardian, Thrash, Lunar Beam, Maul, Ironfur, Thrash, Ironfur, Mangle | 228.8 | 1142.2 | 4077.0 | 18 |
| 5 | log | 3 Spirit of Hunger, 2 Earthwhisper Tender | Thrash, Maul, Thrash, Ironfur, Mangle, Ironfur, Thrash, Skull Bash x2, Mangle, Ironfur | 1083.1 | 1363.3 | 6859.6 | 18 |
| 5 | ours | 5 Spirit of Hunger, 1 Territorial Matriarch | Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle | 1445.0 | 2664.8 | 9939.3 | 18 |
| 10 | log | 3 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Maul, Thrash, Ironfur x2, Mangle | 1146.5 | 1685.7 | 7286.7 | 18 |
| 10 | ours | 4 Spirit of Hunger | Ironfur, Thrash, Maul, Thrash, Ironfur x2, Mangle, Ironfur, Soothe | 1306.7 | 2576.4 | 12.0k | 18 |
| 15 | log | 2 Territorial Matriarch | Ironfur, Thrash, Soothe, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur x2 | 630.2 | 1434.8 | 4569.6 | 13 |
| 15 | ours | 6 Spirit of Hunger, 1 Earthwhisper Tender | Thrash, Ironfur, Mangle, Ironfur, Thrash, Skull Bash, Ironfur, Mangle, Ironfur, Thrash, Maul | 1094.3 | 2704.0 | 6477.4 | 14 |
| 20 | log | 3 Territorial Matriarch, 2 Earthwhisper Tender | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Skull Bash x2, Ironfur, Thrash | 334.6 | 1027.3 | 4504.8 | 13 |
| 20 | ours | 5 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur x2, Mangle, Ironfur, Thrash | 1107.3 | 3091.2 | 6980.7 | 13 |
| 25 | log | 3 Territorial Matriarch | Ironfur, Mangle, Thrash, Ironfur, Soothe, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 368.7 | 1167.1 | 3905.2 | 13 |
| 25 | ours | 6 Spirit of Hunger | Mangle, Ironfur x2, Thrash, Mangle, Ironfur, Thrash, Maul, Thrash | 1059.6 | 2611.4 | 4700.9 | 13 |
| 30 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Thrash, Ironfur x2, Mangle, Thrash, Ironfur, Mangle, Ironfur | 226.3 | 992.8 | 3274.7 | 13 |
| 30 | ours | 3 Thornclaw Gatherer, 2 Keen-Eyed Striker | Ironfur, Mangle, Ironfur, Thrash, Ironfur, Barkskin, Moonfire, Thrash, Ironfur, Mangle, Ironfur | 382.8 | 1252.2 | 3669.9 | 14 |
| 35 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Barkskin, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 0.00 | 992.0 | 3364.3 | 12 |
| 35 | ours | 3 Thornclaw Gatherer, 2 Starvation Effigy, 1 Earthwhisper Tender | Frenzied Regeneration, Thrash, Ironfur, Mangle, Skull Bash, Moonfire, Ironfur, Moonfire, Ironfur, Thrash | 393.7 | 910.0 | 2429.9 | 14 |
| 40 | log | 6 Territorial Matriarch | Moonfire, Ironfur, Moonfire, Thrash, Ironfur, Mangle, Ironfur, Lunar Beam x2, Ironfur, Moonfire | 0.00 | 910.7 | 2832.6 | 12 |
| 40 | ours | 4 Spirit of Hunger | Mangle, Ironfur, Frenzied Regeneration, Lunar Beam, Ironfur, Thrash, Ironfur, Mangle | 401.0 | 1078.9 | 2516.5 | 14 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 4152.3 | 6399.0 | 7915.3 | 15.6k | 31.9k | 45.8k | - | - | - | - | -23.8k |
| Rune of Critical Mass | 0 | 0.00 | 16.8 | 0.00 | 50.5 | 0.00 | 255.2 | 0.00 | 19 | 0.00 | 17.0 | - | 322.6 |
| Acidbrood Scourge | 0 | 0.00 | 14.1 | 8.49 | 38.8 | 12.2 | 161.8 | 79.5 | 30 | 17.0 | 7.15 | 5.90 | 114.4 |
| Devour Morsel | 0 | 0.00 | 49.4 | 63.5 | 31.9 | 0.00 | 95.4 | 55.7 | 11 | 9.00 | 16.1 | 13.2 | 57.5 |
| Rampant Thorn | 0 | 0.00 | 150.3 | 84.1 | 176.1 | 351.4 | 1295.1 | 1145.0 | 334 | 353.0 | 4.85 | 4.48 | 41.0 |
| Void Eruption | 0 | 0.00 | 17.2 | 19.2 | 62.1 | 48.4 | 162.7 | 135.0 | 39 | 40.0 | 6.20 | 5.06 | 39.4 |
| Rune of Lingering | 0 | 0.00 | 3.14 | 0.00 | 3.12 | 0.00 | 16.6 | 8.30 | 58 | 22.0 | 0.39 | 0.38 | 14.6 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.28 | 0.00 | 6.23 | 0.00 | 18.8 | 18.1 | 5 | 3.00 | 6.25 | 6.02 | 13.2 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 4 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 26 | 26.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Auto Attack | 0 | 0.00 | 238.2 | 336.7 | 0.00 | 7.91 | 152.6 | 84.5 | 24 | 27.0 | 16.3 | 15.9 | -38.4 |
| Maul | 2 | 4.00 | 66.6 | 104.9 | 0.00 | 0.00 | 0.00 | 31.6 | 2 | 4.00 | 33.3 | 34.1 | -69.9 |
| Lunar Beam | 2 | 1.00 | 315.9 | 32.8 | 229.7 | 268.1 | 976.0 | 1290.9 | 66 | 66.0 | 23.1 | 24.1 | -70.2 |
| Starsurge | 0 | 0.00 | 0.00 | 0.00 | 102.4 | 80.6 | 169.0 | 444.6 | 8 | 9.00 | 33.9 | 58.4 | -253.8 |
| Spirit's Wrath | 0 | 0.00 | 331.5 | 202.5 | 93.9 | 396.6 | 1005.8 | 1708.3 | 23 | 33.0 | 62.2 | 69.9 | -876.2 |
| Boundless Moonlight | 0 | 0.00 | 0.00 | 48.8 | 0.00 | 234.6 | 0.00 | 680.3 | 0 | 27.0 | - | 35.7 | -963.6 |
| Vicious Brambles | 0 | 0.00 | 209.0 | 513.4 | 19.0 | 807.4 | 463.4 | 368.0 | 79 | 69.0 | 8.75 | 24.5 | -997.4 |
| Moonfire | 0 | 0.00 | 463.3 | 444.3 | 1179.3 | 1237.4 | 3872.3 | 4957.4 | 325 | 370.0 | 17.0 | 17.9 | -1124.1 |
| Fury of Elune | 0 | 0.00 | 0.00 | 75.3 | 0.00 | 257.0 | 0.00 | 1061.5 | 0 | 155.0 | - | 8.99 | -1393.9 |
| Mangle | 12 | 12.0 | 455.8 | 1936.4 | 47.4 | 3471.5 | 2109.1 | 2137.6 | 36 | 48.0 | 72.6 | 157.2 | -4933.2 |
| Thrash | 18 | 17.0 | 1814.8 | 2528.6 | 5874.9 | 8387.0 | 21.1k | 31.6k | 516 | 604.0 | 55.9 | 70.4 | -13.7k |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Thornclaw Gatherer | Gather Berries, Stealth, Shadowstrike | 0.00 | 0.00 | 72.1 | 1 |
| -10 | ours | 2 Earthwhisper Tender | Shuriken Storm x2 | 0.00 | 18.7 | 257.3 | 9 |
| -5 | log | 1 Earthwhisper Tender | Backstab | 0.00 | 0.00 | 88.1 | 6 |
| -5 | ours | 1 Thornclaw Gatherer, 1 Territorial Matriarch | Shuriken Storm x2, Feint | 0.00 | 56.3 | 383.6 | 10 |
| 0 | log | 1 Earthwhisper Tender, 1 Spirit of Hunger | Backstab x2, Potion of Recklessness | 60.7 | 41.7 | 263.5 | 16 |
| 0 | ours | 1 Keen-Eyed Striker, 1 Territorial Matriarch, 1 Spirit of Hunger | Stoneform, Blind, Potion of Recklessness, Shuriken Storm x2 | 19.2 | 72.5 | 360.8 | 16 |
| 5 | log | 2 Spirit of Hunger | Shuriken Storm x2, Goremaw's Bite, Shadow Blades, Shadow Dance, Voracious Heart of Ula'tek, Secret Technique x2, Shuriken Storm x2 | 2218.9 | 2871.0 | 13.4k | 18 |
| 5 | ours | 4 Spirit of Hunger | Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Secret Technique, Shuriken Storm, Coup de Grace, Feint | 3338.3 | 4118.3 | 15.2k | 18 |
| 10 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Coup de Grace, Cloak of Shadows | 3519.6 | 3361.1 | 14.2k | 18 |
| 10 | ours | 2 Spirit of Hunger, 2 Starvation Effigy | Crimson Vial, Shuriken Storm, Black Powder, Shuriken Storm, Coup de Grace | 1503.0 | 1994.1 | 7635.7 | 18 |
| 15 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Shadow Dance, Black Powder, Kick, Shuriken Storm x2, Black Powder, Shuriken Storm x2 | 2543.7 | 3913.3 | 12.2k | 13 |
| 15 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Feint, Tricks of the Trade, Shadow Dance, Shuriken Storm, Black Powder, Shiv, Black Powder | 1918.9 | 3539.9 | 10.3k | 14 |
| 20 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Secret Technique x2, Black Powder, Shuriken Storm x2 | 2948.5 | 5144.6 | 13.7k | 13 |
| 20 | ours | 5 Spirit of Hunger | Shuriken Storm, Secret Technique, Shuriken Storm, Black Powder, Kick, Cloak of Shadows, Shuriken Storm | 1854.5 | 3212.7 | 8890.6 | 13 |
| 25 | log | 1 Spirit of Hunger | Black Powder x2, Shuriken Storm x2, Coup de Grace, Black Powder | 1163.9 | 1552.2 | 4611.7 | 13 |
| 25 | ours | 5 Spirit of Hunger | Black Powder x2, Shuriken Storm, Black Powder, Shuriken Storm | 508.2 | 1085.3 | 3780.1 | 13 |
| 30 | log |  | Shuriken Storm x2, Black Powder x2, Shuriken Storm x2, Black Powder | 164.9 | 896.8 | 2575.8 | 14 |
| 30 | ours | 3 Thornclaw Gatherer, 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Feint, Evasion, Shadow Dance, Secret Technique | 372.4 | 557.4 | 1996.5 | 14 |
| 35 | log | 1 Territorial Matriarch | Black Powder, Feint, Shuriken Storm x2, Shadow Dance, Secret Technique x2, Shuriken Storm x2, Black Powder | 0.00 | 2007.1 | 7441.6 | 12 |
| 35 | ours | 4 Spirit of Hunger | Shuriken Storm, Coup de Grace, Shuriken Storm, Black Powder | 1373.0 | 2098.3 | 6769.2 | 14 |
| 40 | log | 1 Earthwhisper Tender | Black Powder, Shuriken Storm x2, Black Powder x2, Kick, Shuriken Storm x2 | 0.00 | 1337.9 | 4154.4 | 12 |
| 40 | ours | 5 Spirit of Hunger | Shuriken Storm, Black Powder, Shuriken Storm, Coup de Grace, Kick, Black Powder | 644.7 | 911.7 | 3025.8 | 14 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.6k | 9267.5 | 17.2k | 14.4k | 59.2k | 47.5k | - | - | - | - | 17.9k |
| Black Powder | 10 | 8.00 | 720.6 | 606.2 | 2932.4 | 1439.7 | 7937.7 | 5019.5 | 139 | 108.0 | 83.4 | 65.4 | 4525.3 |
| Secret Technique | 4 | 2.00 | 1761.7 | 1441.7 | 2555.6 | 1949.3 | 10.2k | 7672.7 | 93 | 89.0 | 156.3 | 124.3 | 3467.8 |
| Shadow Blades | 1 | 1.00 | 1347.4 | 1016.5 | 2142.1 | 1455.4 | 7124.9 | 5320.2 | 698 | 457.0 | 15.2 | 17.1 | 2822.4 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 436.9 | 188.4 | 1219.7 | 596.7 | 3672.5 | 2124.9 | 139 | 108.0 | 38.3 | 26.9 | 2419.1 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2993.1 | 1761.1 | 0.00 | 1766.8 | 4204.3 | 1763.7 | 39 | 624.0 | 184.5 | 8.48 | 1905.9 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 461.7 | 503.5 | 1677.4 | 1501.8 | 5726.8 | 4110.0 | 86 | 96.0 | 91.5 | 63.7 | 1750.5 |
| Lingering Shadow | 0 | 0.00 | 485.6 | 362.2 | 1255.5 | 1010.5 | 3388.8 | 3064.7 | 359 | 355.0 | 14.3 | 12.5 | 692.4 |
| Acidbrood Scourge | 0 | 0.00 | 22.6 | 10.4 | 65.1 | 20.1 | 288.4 | 90.8 | 46 | 17.0 | 8.18 | 7.14 | 254.8 |
| Rune of Critical Mass | 0 | 0.00 | 7.70 | 0.00 | 49.2 | 0.00 | 147.7 | 0.00 | 13 | 0.00 | 15.7 | - | 204.6 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1216.5 | 599.9 | 0.00 | 0.00 | 0.00 | 418.7 | 12 | 12.0 | 101.4 | 84.9 | 198.0 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 488.4 | 193.1 | 0.00 | 0.00 | 0.00 | 158.3 | 2 | 2.00 | 244.2 | 175.7 | 137.0 |
| Backstab | 2 | 0.00 | 25.0 | 0.00 | 0.00 | 0.00 | 25.5 | 0.00 | 2 | 0.00 | 25.2 | - | 50.5 |
| Devour Morsel | 0 | 0.00 | 144.1 | 85.5 | 0.00 | 0.00 | 89.1 | 100.0 | 13 | 9.00 | 17.9 | 20.6 | 47.7 |
| Nimble Flurry | 0 | 0.00 | 0.00 | 537.7 | 2464.5 | 1638.3 | 6827.0 | 7070.3 | 804 | 938.0 | 11.6 | 9.86 | 45.3 |
| Instant Poison | 0 | 0.00 | 45.0 | 26.5 | 37.8 | 25.5 | 91.7 | 83.7 | 186 | 173.0 | 0.94 | 0.78 | 38.7 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 11.3 | 17.8 | 0.00 | 41.5 | 28.3 | 11 | 7.00 | 5.93 | 5.65 | 25.7 |
| Rune of Lingering | 0 | 0.00 | 2.96 | 4.59 | 6.68 | 0.00 | 17.4 | 12.7 | 73 | 49.0 | 0.37 | 0.35 | 9.70 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Cloak of Shadows | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shiv | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 4.72 | 0 | 1.00 | - | 4.72 | -4.72 |
| Void Eruption | 0 | 0.00 | 9.95 | 17.9 | 43.3 | 49.8 | 141.1 | 140.6 | 31 | 30.0 | 6.27 | 6.94 | -13.9 |
| Breath of Corruption | 0 | 0.00 | 38.4 | 57.0 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 2.00 | 38.4 | 28.5 | -18.7 |
| Auto Attack | 0 | 0.00 | 472.2 | 315.4 | 0.00 | 56.8 | 3.41 | 133.4 | 105 | 112.0 | 4.53 | 4.51 | -30.0 |
| Goremaw's Bite | 1 | 1.00 | 201.2 | 221.8 | 0.00 | 222.6 | 372.6 | 176.3 | 28 | 39.0 | 20.5 | 15.9 | -46.8 |
| Unseen Blade | 0 | 0.00 | 368.8 | 0.00 | 0.00 | 0.00 | 0.00 | 440.0 | 8 | 8.00 | 46.1 | 55.0 | -71.2 |
| Lashe Macabre | 0 | 0.00 | 43.6 | 215.5 | 213.7 | 0.00 | 279.9 | 475.1 | 9 | 12.0 | 59.7 | 57.6 | -153.4 |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1032.0 | 829.9 | 1842.4 | 1808.6 | 5853.9 | 6278.5 | 31 | 30.0 | 281.6 | 297.2 | -188.7 |
| Shuriken Storm | 22 | 12.0 | 288.8 | 261.3 | 711.3 | 867.6 | 2734.3 | 2811.2 | 161 | 169.0 | 23.2 | 23.3 | -205.7 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Wind Rush Totem, Riptide | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Earthwhisper Tender | Wind Shear, Riptide, Flame Shock | 0.00 | 0.00 | 7.67 | 1 |
| -5 | log |  | Healing Wave, Unleash Life, Nature's Swiftness, Chain Heal | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  | Riptide, Chain Heal | 0.00 | 0.00 | 20.3 | 1 |
| 0 | log |  | Riptide, Surging Totem, Heroism, Stormstream Totem, Chain Heal, Liquid Luster, Healing Wave, Healing Stream Totem, Chain Heal | 16.8 | 46.9 | 299.9 | 12 |
| 0 | ours | 1 Territorial Matriarch | Surging Totem, Heroism, Healing Stream Totem, Nature's Swiftness, Liquid Luster, Chain Lightning, Stormstream Totem, Riptide | 48.6 | 203.9 | 391.9 | 12 |
| 5 | log | 1 Spirit of Hunger | Healing Wave, Riptide, Chain Lightning, Healing Stream Totem, Chain Heal | 145.5 | 170.2 | 860.0 | 17 |
| 5 | ours |  | Chain Heal, Riptide, Chain Heal | 31.9 | 196.2 | 648.3 | 17 |
| 10 | log |  | Chain Heal, Healing Tide Totem, Healing Wave, Riptide | 71.8 | 89.4 | 723.9 | 14 |
| 10 | ours |  | Healing Tide Totem, Unleash Life, Healing Wave, Healing Surge, Healing Stream Totem, Healing Wave | 85.6 | 149.4 | 678.5 | 16 |
| 15 | log |  | Chain Heal x2 | 55.1 | 222.8 | 538.2 | 12 |
| 15 | ours |  | Chain Heal, Riptide, Healing Stream Totem | 0.00 | 88.8 | 460.3 | 11 |
| 20 | log | 1 Spirit of Hunger | Chain Lightning, Totemic Projection, Chain Heal | 165.5 | 76.8 | 522.8 | 11 |
| 20 | ours | 2 Spirit of Hunger | Chain Lightning, Riptide, Chain Lightning | 98.3 | 460.0 | 673.4 | 13 |
| 25 | log |  | Riptide, Healing Wave, Surging Totem, Healing Wave | 100.5 | 177.3 | 810.6 | 12 |
| 25 | ours |  | Healing Surge, Surging Totem, Riptide, Chain Heal x3 | 164.7 | 363.9 | 577.9 | 12 |
| 30 | log |  | Healing Wave, Riptide, Unleash Life, Chain Heal, Riptide, Healing Stream Totem, Chain Heal | 105.2 | 139.9 | 512.1 | 12 |
| 30 | ours |  | Healing Wave, Healing Surge, Unleash Life, Riptide, Chain Heal | 0.00 | 79.7 | 377.2 | 11 |
| 35 | log |  | Totemic Projection, Riptide, Chain Heal | 0.00 | 210.1 | 468.5 | 12 |
| 35 | ours |  | Healing Wave, Healing Surge, Spirit Link Totem, Healing Stream Totem, Riptide, Healing Wave | 15.3 | 90.5 | 270.4 | 10 |
| 40 | log | 2 Thornclaw Gatherer | Chain Lightning x2 | 0.00 | 193.5 | 963.2 | 12 |
| 40 | ours |  | Chain Heal x2, Totemic Projection, Chain Heal | 0.00 | 148.5 | 325.1 | 10 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 660.5 | 429.1 | 865.7 | 1482.0 | 4085.9 | 3624.2 | - | - | - | - | 76.8 |
| Acid Rain | 0 | 0.00 | 421.0 | 243.5 | 865.7 | 1069.8 | 3792.6 | 3413.8 | 207 | 205.0 | 24.5 | 23.1 | 352.1 |
| Auto Attack | 0 | 0.00 | 0.70 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.70 | - | 0.70 |
| Riptide | 5 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 2 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 6 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Tide Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 7 | 6.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 2.81 | 0 | 8.00 | - | 0.35 | -2.81 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 5.62 | 0 | 1.00 | - | 5.62 | -5.62 |
| Flame Shock | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 41.4 | 0 | 8.00 | - | 5.18 | -41.4 |
| Chain Lightning | 2 | 3.00 | 238.8 | 185.6 | 0.00 | 412.1 | 293.3 | 160.6 | 6 | 9.00 | 88.7 | 84.3 | -226.2 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 3 Thornclaw Gatherer | Defensive Stance, Cleave, Overpower, Battle Stance, Overpower | 0.00 | 2.71 | 591.1 | 10 |
| -5 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Overpower, Cleave, Mortal Strike, Pummel | 0.00 | 17.1 | 695.3 | 5 |
| -5 | ours | 2 Territorial Matriarch, 2 Curious Yearling | Cleave, Overpower, Mortal Strike, Slam | 0.00 | 58.6 | 1240.6 | 11 |
| 0 | log | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Overpower, Cleave, Battle Stance, Execute, Overpower, Cleave, Potion of Recklessness | 358.7 | 473.7 | 2431.3 | 17 |
| 0 | ours | 2 Territorial Matriarch, 1 Thornclaw Gatherer, 1 Spirit of Hunger | Die by the Sword, Spell Reflection, Cleave, Execute, Pummel, Execute, Potion of Recklessness, Overpower, Avatar | 321.9 | 719.2 | 2767.8 | 17 |
| 5 | log | 3 Spirit of Hunger | Avatar, Colossus Smash, Execute, Cleave, Bladestorm, Mortal Strike x2 | 2003.5 | 1385.1 | 6443.1 | 18 |
| 5 | ours | 2 Earthwhisper Tender, 1 Spirit of Hunger | Colossus Smash, Cleave, Execute, Bladestorm | 1182.8 | 1766.0 | 8329.3 | 18 |
| 10 | log | 5 Spirit of Hunger | Mortal Strike, Spell Reflection, Mortal Strike, Cleave, Execute, Overpower, Cleave, Overpower | 2893.4 | 2180.3 | 9522.3 | 18 |
| 10 | ours | 3 Starvation Effigy, 2 Spirit of Hunger, 1 Territorial Matriarch | Defensive Stance, Shadowmeld, Cleave, Execute x2, Battle Stance, Cleave, Mortal Strike, Overpower | 1641.8 | 1243.2 | 6718.9 | 18 |
| 15 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Cleave, Pummel, Mortal Strike, Sweeping Strikes, Cleave, Execute | 2056.9 | 1344.6 | 4112.5 | 13 |
| 15 | ours | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Cleave, Sweeping Strikes, Cleave, Execute, Overpower | 1193.5 | 551.4 | 2697.0 | 14 |
| 20 | log | 4 Spirit of Hunger | Overpower, Cleave, Execute, Bladestorm, Mortal Strike x2 | 2241.3 | 1619.9 | 5821.9 | 13 |
| 20 | ours | 5 Spirit of Hunger | Cleave, Overpower, Mortal Strike, Cleave, Bladestorm | 1439.2 | 1363.3 | 4192.7 | 13 |
| 25 | log | 6 Spirit of Hunger | Mortal Strike x3, Cleave, Execute, Overpower, Cleave, Execute | 2264.2 | 1583.9 | 5765.7 | 13 |
| 25 | ours | 3 Spirit of Hunger | Spell Reflection, Execute, Cleave, Execute | 1782.5 | 1226.3 | 4476.8 | 13 |
| 30 | log | 2 Spirit of Hunger, 2 Thornclaw Gatherer | Mortal Strike, Die by the Sword, Cleave, Execute, Overpower, Cleave, Execute | 877.6 | 795.8 | 3899.0 | 14 |
| 30 | ours | 4 Spirit of Hunger, 3 Territorial Matriarch | Mortal Strike, Cleave, Pummel, Overpower x2, Cleave, Execute, Mortal Strike | 1028.5 | 1064.0 | 4800.9 | 14 |
| 35 | log | 3 Thornclaw Gatherer, 1 Earthwhisper Tender | Colossus Smash, Cleave, Execute, Pummel, Bladestorm, Mortal Strike x2 | 0.00 | 1517.8 | 5832.8 | 12 |
| 35 | ours | 3 Starvation Effigy | Colossus Smash, Defensive Stance, Execute, Bladestorm | 477.4 | 987.9 | 4154.6 | 14 |
| 40 | log | 3 Thornclaw Gatherer, 2 Territorial Matriarch | Mortal Strike x3, Cleave, Overpower, Execute | 0.00 | 1427.4 | 6281.2 | 12 |
| 40 | ours | 3 Spirit of Hunger, 2 Territorial Matriarch | Battle Stance, Execute, Cleave, Execute, Overpower, Cleave | 1775.9 | 1813.3 | 7277.0 | 14 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.7k | 7971.1 | 9036.5 | 7315.1 | 35.9k | 31.2k | - | - | - | - | 11.2k |
| Reap the Storm | 0 | 0.00 | 848.6 | 528.1 | 2321.7 | 1791.2 | 8756.4 | 6555.8 | 146 | 117.0 | 81.7 | 75.9 | 3051.5 |
| Cleave | 11 | 10.0 | 497.9 | 238.7 | 1327.3 | 1027.4 | 4677.4 | 3530.3 | 143 | 100.0 | 45.5 | 48.0 | 1706.2 |
| Dreadnaught | 0 | 0.00 | 0.00 | 194.6 | 1010.1 | 767.7 | 3124.4 | 1708.9 | 121 | 75.0 | 34.2 | 35.6 | 1463.2 |
| Bladestorm | 2 | 2.00 | 776.5 | 692.1 | 2207.1 | 2226.0 | 8437.7 | 7596.3 | 291 | 300.0 | 39.2 | 35.0 | 906.9 |
| Execute | 9 | 8.00 | 1559.0 | 533.8 | 0.00 | 117.4 | 1398.8 | 1642.6 | 17 | 16.0 | 174.0 | 143.4 | 664.0 |
| Slam | 0 | 0.00 | 820.2 | 444.3 | 364.3 | 0.00 | 436.0 | 541.5 | 14 | 8.00 | 115.8 | 123.2 | 634.8 |
| Concussive Slam | 0 | 0.00 | 15.4 | 27.1 | 446.6 | 340.3 | 1624.0 | 1142.6 | 131 | 101.0 | 15.9 | 15.0 | 575.9 |
| Overpower | 6 | 5.00 | 954.9 | 498.1 | 0.00 | 47.6 | 1000.3 | 837.8 | 12 | 9.00 | 162.9 | 153.7 | 571.8 |
| Perfected Guillotine | 0 | 0.00 | 265.7 | 78.6 | 267.8 | 38.4 | 788.1 | 683.9 | 12 | 8.00 | 110.1 | 100.1 | 520.6 |
| Slayer's Strike | 0 | 0.00 | 2196.2 | 1346.9 | 0.00 | 0.00 | 0.00 | 470.3 | 17 | 15.0 | 129.2 | 121.1 | 379.0 |
| Spell Reflection | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 309.3 | 0.00 | 1 | 0.00 | 309.3 | - | 309.3 |
| Venomfang Burst | 0 | 0.00 | 73.6 | 49.3 | 230.1 | 170.8 | 815.6 | 635.3 | 218 | 175.0 | 5.13 | 4.89 | 263.8 |
| Auto Attack | 0 | 0.00 | 868.1 | 420.3 | 0.00 | 0.00 | 14.2 | 226.9 | 23 | 21.0 | 38.4 | 30.8 | 235.1 |
| Rune of Critical Mass | 0 | 0.00 | 12.2 | 0.00 | 30.4 | 0.00 | 140.7 | 0.00 | 17 | 0.00 | 10.8 | - | 183.4 |
| Rend | 0 | 0.00 | 135.8 | 83.8 | 374.0 | 406.3 | 1459.2 | 1375.9 | 242 | 244.0 | 8.14 | 7.65 | 103.0 |
| Colossus Smash | 1 | 1.00 | 14.0 | 30.9 | 91.8 | 59.0 | 416.9 | 347.6 | 18 | 16.0 | 29.0 | 27.3 | 85.2 |
| Deep Wounds | 0 | 0.00 | 836.1 | 483.4 | 141.2 | 42.1 | 449.9 | 823.2 | 116 | 150.0 | 12.3 | 8.99 | 78.4 |
| Mortal Strike | 11 | 3.00 | 1832.9 | 1640.8 | 0.00 | 0.00 | 276.0 | 423.4 | 13 | 15.0 | 162.2 | 137.6 | 44.7 |
| Void Eruption | 0 | 0.00 | 21.1 | 22.9 | 60.2 | 64.8 | 283.0 | 273.7 | 57 | 51.0 | 6.39 | 7.09 | 2.97 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 11.3 | 5.93 | 0.00 | 35.6 | 27.7 | 7 | 7.00 | 5.93 | 5.57 | 2.48 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 5.65 | 0.00 | 0.00 | 17.6 | 11.6 | 48 | 49.0 | 0.37 | 0.35 | 0.29 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 0.00 | 0.00 | 1.15 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 1.00 | - | 1.15 | -1.15 |
| Venomfang | 0 | 0.00 | 39.8 | 40.6 | 22.4 | 21.8 | 91.1 | 95.3 | 75 | 69.0 | 2.04 | 2.29 | -4.51 |
| Heroic Strike | 0 | 0.00 | 880.8 | 543.9 | 0.00 | 0.00 | 847.1 | 1207.8 | 8 | 7.00 | 216.0 | 250.2 | -23.7 |
| Acidbrood Scourge | 0 | 0.00 | 46.8 | 54.9 | 135.6 | 194.2 | 480.9 | 703.1 | 68 | 99.0 | 9.75 | 9.62 | -288.8 |
| Rotten Supplies | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 309.5 | 0 | 1.00 | - | 309.5 | -309.5 |


