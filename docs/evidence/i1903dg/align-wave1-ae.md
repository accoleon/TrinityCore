# mplus-compare: 1gtpwxF3DGCTaXhP#10 against w1

Command: `mplus-compare align --ref 27177711 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/bots-events.sqlite --party ae --on 245855 --watch 241816 --window 0-150 --span 45 --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --out /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/al/ae`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 150 s of the key, pets with their owner
- source: abilities: seconds 0 to 31, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Keen-Eyed Striker | log | 34.1 | -4.37 | 74.4 | 78.8 | 24.4k |
| Keen-Eyed Striker | log | 36.6 | -1.88 | 77.1 | 79.0 | 24.4k |
| Keen-Eyed Striker | log | 39.7 | 1.18 | 77.7 | 76.5 | 24.4k |
| Spirit of Hunger | log | 38.5 | 0.00 | 30.8 | 30.8 | 41.3k |
| Keen-Eyed Striker | w1 run 5 ae | 26.8 | -5.66 | 81.2 | 86.9 | 24.5k |
| Keen-Eyed Striker | w1 run 5 ae | 32.4 | 0.00 | 80.6 | 80.6 | 24.5k |
| Keen-Eyed Striker | w1 run 5 ae | 33.9 | 1.53 | 81.6 | 80.1 | 24.5k |
| Spirit of Hunger | w1 run 5 ae | 32.4 | 0.00 | 74.3 | 74.3 | 43.9k |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| DemonHunter-Havoc | log | 47.1k | 14.7k | 23 | 0.26 | Thornclaw Gatherer 43%, Spirit of Hunger 26%, Curious Yearling 13% |
| DemonHunter-Havoc | w1 run 5 ae | 29.2k | 2196.6 | 7 | 0.29 | Thornclaw Gatherer 29%, Earthwhisper Tender 29%, Spirit of Hunger 29% |
| Druid-Guardian | log | 41.5k | 4464.3 | 8 | 0.75 | Spirit of Hunger 75%, Earthwhisper Tender 25% |
| Druid-Guardian | w1 run 5 ae | 61.0k | 4164.3 | 16 | 0.31 | Thornclaw Gatherer 38%, Spirit of Hunger 31%, Curious Yearling 19% |
| Rogue-Subtlety | log | 92.6k | 13.6k | 4 | 0.75 | Spirit of Hunger 75%, Earthwhisper Tender 25% |
| Rogue-Subtlety | w1 run 5 ae | 56.9k | 6026.3 | 13 | 0.85 | Spirit of Hunger 85%, Keen-Eyed Striker 8%, Territorial Matriarch 8% |
| Shaman-Restoration | log | 4132.5 | 504.9 | 0 | 0.00 |  |
| Shaman-Restoration | w1 run 5 ae | 4185.4 | 553.0 | 0 | 0.00 |  |
| Warrior-Arms | log | 46.1k | 8094.3 | 9 | 0.67 | Spirit of Hunger 67%, Keen-Eyed Striker 11%, Earthwhisper Tender 11% |
| Warrior-Arms | w1 run 5 ae | 8896.3 | 1574.2 | 2 | 0.00 | Earthwhisper Tender 100% |

### DemonHunter-Havoc: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 3 Thornclaw Gatherer, 2 Earthwhisper Tender | Chaos Strike, Glide, Shattered Souls, Immolation Aura, Throw Glaive, Blade Dance, Throw Glaive x3 | 0.00 | 0.00 | 335.3 | 6 |
| -10 | ours |  |  | 0.00 | 0.00 | 490.7 | 3 |
| -5 | log | 7 Earthwhisper Tender, 1 Thornclaw Gatherer | Throw Glaive, Chaos Strike, Disrupt, Shattered Souls, Chaos Strike x2, Felblade x2, Chaos Strike | 0.00 | 19.1 | 569.8 | 9 |
| -5 | ours | 1 Territorial Matriarch, 1 Earthwhisper Tender | Felblade, Disrupt, Chaos Strike | 0.00 | 0.00 | 473.2 | 6 |
| 0 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Shattered Souls, Chaos Strike, Shattered Souls, The Hunt x2, Reaver's Glaive, Shattered Souls, Chaos Strike, Potion of Recklessness | 696.3 | 161.8 | 931.4 | 17 |
| 0 | ours | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Immolation Aura, Blade Dance, Chaos Strike x2 | 26.1 | 69.2 | 1152.9 | 16 |
| 5 | log | 3 Curious Yearling, 2 Spirit of Hunger, 1 Thornclaw Gatherer | Shattered Souls, Eye Beam, Felblade x2, Blur, Essence Break, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive x2 | 1637.4 | 1631.9 | 11.2k | 18 |
| 5 | ours | 2 Spirit of Hunger | Potion of Recklessness, Eye Beam, Felblade, Death Sweep, Essence Break, Shadowmeld | 519.9 | 936.6 | 4817.2 | 18 |
| 10 | log | 9 Thornclaw Gatherer, 3 Starvation Effigy | Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive, Shattered Souls, Throw Glaive x2, Vengeful Retreat, Throw Glaive, Metamorphosis, Eye Beam, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive x2, Death Sweep, Throw Glaive x2 | 4276.3 | 1543.0 | 7478.9 | 18 |
| 10 | ours | 1 Earthwhisper Tender, 1 Territorial Matriarch | Death Sweep, Metamorphosis, Eye Beam, Felblade, Death Sweep | 317.4 | 1677.7 | 7399.6 | 18 |
| 15 | log | 6 Spirit of Hunger, 4 Thornclaw Gatherer, 2 Keen-Eyed Striker | Reaver's Glaive, Throw Glaive, Shattered Souls, Annihilation x2, Felblade x2, Annihilation, Throw Glaive x2, Death Sweep, Disrupt, Throw Glaive x3, Immolation Aura, Shattered Souls | 2890.7 | 803.7 | 3211.3 | 14 |
| 15 | ours | 2 Starvation Effigy, 2 Territorial Matriarch | Death Sweep, Disrupt, Annihilation x4 | 111.5 | 321.9 | 2232.5 | 16 |
| 20 | log | 9 Spirit of Hunger, 2 Thornclaw Gatherer | Annihilation, Shattered Souls, Annihilation, Shattered Souls, Annihilation x2, Shattered Souls, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Shattered Souls, Throw Glaive, Annihilation, Throw Glaive, Shattered Souls, Throw Glaive, Annihilation | 1765.5 | 329.4 | 1131.9 | 13 |
| 20 | ours | 3 Territorial Matriarch, 2 Spirit of Hunger | Death Sweep, Annihilation x4, Reaver's Glaive | 347.7 | 358.2 | 2298.8 | 14 |
| 25 | log | 5 Spirit of Hunger, 5 Thornclaw Gatherer | Shattered Souls, Annihilation, Reaver's Glaive, Shattered Souls, Annihilation, Throw Glaive x2, Death Sweep, Throw Glaive, Annihilation, Throw Glaive, Shattered Souls, Throw Glaive, Annihilation, Shattered Souls | 3245.8 | 1178.3 | 2748.5 | 13 |
| 25 | ours | 4 Spirit of Hunger, 2 Territorial Matriarch | Annihilation, Death Sweep, Felblade, Annihilation x4 | 766.3 | 959.6 | 4737.9 | 13 |
| 30 | log | 4 Territorial Matriarch, 3 Spirit of Hunger, 3 Thornclaw Gatherer | Felblade x2, Shattered Souls, Annihilation x3, Shattered Souls, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive x3, Reaver's Glaive, Throw Glaive x2, Annihilation | 175.7 | 633.8 | 2693.2 | 13 |
| 30 | ours | 5 Spirit of Hunger | Annihilation, Death Sweep, Annihilation, Blur, Reaver's Glaive, Annihilation x2 | 1062.1 | 769.1 | 1315.7 | 13 |
| 35 | log | 3 Earthwhisper Tender, 3 Thornclaw Gatherer, 2 Keen-Eyed Striker | Annihilation, Immolation Aura, Vengeful Retreat, Disrupt, Eye Beam, Shattered Souls, Throw Glaive x2, Death Sweep, Throw Glaive x4, Death Sweep, Throw Glaive, Shattered Souls | 0.00 | 991.4 | 5564.9 | 12 |
| 35 | ours | 4 Spirit of Hunger | Annihilation, Immolation Aura, Death Sweep, Annihilation, Disrupt, Annihilation x2 | 2965.0 | 839.3 | 2383.1 | 14 |
| 40 | log | 4 Territorial Matriarch, 1 Earthwhisper Tender | Throw Glaive, Annihilation x2, Essence Break, Annihilation x2, Shattered Souls | 0.00 | 621.0 | 3253.0 | 12 |
| 40 | ours | 1 Starvation Effigy, 1 Spirit of Hunger, 1 Keen-Eyed Striker | Eye Beam, Reaver's Glaive, Annihilation, Death Sweep x2, Annihilation | 1791.3 | 1057.0 | 4086.0 | 14 |

### DemonHunter-Havoc: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 14.7k | 2196.6 | 5727.0 | 4330.0 | 26.7k | 22.7k | - | - | - | - | 17.9k |
| Fury of the Aldrachi | 0 | 0.00 | 410.6 | 121.5 | 1118.5 | 336.4 | 3838.5 | 1323.5 | 528 | 156.0 | 10.2 | 11.4 | 3586.2 |
| Wounded Quarry | 0 | 0.00 | 6519.3 | 0.00 | 0.00 | 0.00 | 0.00 | 3206.1 | 22 | 16.0 | 296.3 | 200.4 | 3313.2 |
| Essence Break | 1 | 1.00 | 594.2 | 354.1 | 1070.1 | 1017.1 | 6835.7 | 3819.8 | 79 | 45.0 | 107.6 | 115.4 | 3309.1 |
| The Hunt | 2 | 0.00 | 625.8 | 0.00 | 0.00 | 0.00 | 2451.0 | 0.00 | 56 | 0.00 | 54.9 | - | 3076.8 |
| Eye Beam | 2 | 2.00 | 569.1 | 133.3 | 840.6 | 671.4 | 3639.6 | 2913.9 | 373 | 381.0 | 13.5 | 9.76 | 1330.6 |
| Preemptive Strike | 0 | 0.00 | 78.3 | 0.00 | 300.5 | 0.00 | 904.9 | 0.00 | 564 | 0.00 | 2.28 | - | 1283.8 |
| Soulscar | 0 | 0.00 | 550.3 | 69.7 | 368.5 | 259.8 | 1367.5 | 898.4 | 123 | 77.0 | 18.6 | 15.9 | 1058.3 |
| Perfected Guillotine | 0 | 0.00 | 372.9 | 0.00 | 105.6 | 189.4 | 715.8 | 331.8 | 8 | 4.00 | 149.3 | 130.3 | 673.2 |
| Reaver's Glaive | 7 | 1.00 | 382.8 | 0.00 | 311.3 | 149.6 | 434.5 | 331.8 | 12 | 4.00 | 94.0 | 120.3 | 647.2 |
| Rune of Critical Mass | 0 | 0.00 | 16.9 | 0.00 | 39.7 | 0.00 | 225.6 | 0.00 | 18 | 0.00 | 15.7 | - | 282.2 |
| Metamorphosis | 1 | 1.00 | 14.4 | 0.00 | 40.8 | 0.00 | 164.1 | 0.00 | 16 | 0.00 | 13.7 | - | 219.3 |
| Trail of Ruin | 0 | 0.00 | 173.6 | 148.7 | 472.2 | 387.8 | 1625.4 | 1572.2 | 102 | 91.0 | 22.3 | 23.2 | 162.4 |
| Throw Glaive | 32 | 0.00 | 43.6 | 45.1 | 54.7 | 76.6 | 516.4 | 400.5 | 126 | 90.0 | 4.88 | 5.80 | 92.6 |
| Demon Blades | 0 | 0.00 | 294.5 | 39.7 | 0.00 | 0.00 | 10.3 | 212.3 | 40 | 33.0 | 7.62 | 7.64 | 52.8 |
| Auto Attack | 0 | 0.00 | 598.9 | 92.0 | 0.00 | 0.00 | 16.8 | 474.6 | 47 | 33.0 | 13.1 | 17.2 | 49.1 |
| Warblade's Hunger | 0 | 0.00 | 153.5 | 36.3 | 0.00 | 0.00 | 14.2 | 83.0 | 8 | 6.00 | 21.0 | 19.9 | 48.4 |
| Immolation Aura | 1 | 1.00 | 35.2 | 14.2 | 58.3 | 43.9 | 211.2 | 208.2 | 178 | 106.0 | 1.71 | 2.51 | 38.3 |
| Vengeful Retreat | 1 | 0.00 | 2.22 | 0.00 | 6.09 | 0.00 | 25.4 | 0.00 | 17 | 0.00 | 1.99 | - | 33.8 |
| Chaos Strike | 2 | 2.00 | 73.8 | 0.00 | 0.00 | 0.00 | 51.9 | 96.6 | 4 | 4.00 | 31.4 | 24.1 | 29.2 |
| Felblade | 6 | 3.00 | 80.9 | 27.3 | 0.00 | 0.00 | 0.00 | 35.4 | 3 | 3.00 | 27.0 | 20.9 | 18.2 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 3.16 | 3.16 | 19.4 | 12.9 | 57 | 41.0 | 0.40 | 0.39 | 6.44 |
| Void Eruption | 0 | 0.00 | 60.2 | 56.9 | 157.2 | 152.3 | 546.4 | 548.2 | 66 | 63.0 | 11.6 | 12.0 | 6.29 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 6.33 | 6.33 | 25.3 | 25.3 | 5 | 5.00 | 6.33 | 6.33 | 0.03 |
| Disrupt | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shattered Souls | 17 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Blur | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Venomfang | 0 | 0.00 | 51.2 | 0.00 | 17.5 | 17.6 | 72.7 | 190.9 | 49 | 51.0 | 2.89 | 4.09 | -67.1 |
| Death Sweep | 7 | 6.00 | 1848.5 | 177.8 | 504.9 | 602.7 | 1953.9 | 3613.3 | 415 | 363.0 | 10.4 | 12.1 | -86.5 |
| Blade Dance | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 202.6 | 0 | 14.0 | - | 14.5 | -202.6 |
| Venomfang Burst | 0 | 0.00 | 48.8 | 57.9 | 175.2 | 223.2 | 716.1 | 907.5 | 129 | 146.0 | 7.29 | 8.14 | -248.4 |
| Annihilation | 14 | 14.0 | 1048.5 | 761.9 | 0.00 | 0.00 | 0.00 | 558.4 | 27 | 28.0 | 38.8 | 47.2 | -271.8 |
| Acidbrood Scourge | 0 | 0.00 | 39.4 | 60.0 | 75.7 | 192.7 | 335.9 | 726.2 | 30 | 58.0 | 15.0 | 16.9 | -527.9 |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 2 Earthwhisper Tender, 2 Territorial Matriarch, 1 Thornclaw Gatherer | Skull Bash x2, Thrash, Moonfire, Ironfur, Moonfire, Barkskin, Mangle | 0.00 | 0.00 | 444.7 | 9 |
| -10 | ours | 1 Thornclaw Gatherer, 1 Keen-Eyed Striker | Thrash, Swipe, Frenzied Regeneration, Ironfur | 0.00 | 42.1 | 362.3 | 11 |
| -5 | log | 3 Spirit of Hunger, 1 Curious Yearling, 1 Keen-Eyed Striker | Ironfur, Thrash, Moonfire x2, Ironfur, Growl, Lunar Beam x2 | 0.00 | 90.3 | 593.4 | 14 |
| -5 | ours | 3 Thornclaw Gatherer | Thrash, Swipe x2, Ironfur, Barkskin | 0.00 | 42.2 | 520.6 | 13 |
| 0 | log | 1 Spirit of Hunger | Thrash, Ironfur, Incarnation: Guardian of Ursoc, Liquid Luster, Voracious Heart of Ula'tek, Wild Guardian, Thrash, Frenzied Regeneration, Thrash, Ironfur, Moonfire | 678.4 | 962.2 | 4303.8 | 17 |
| 0 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer, 1 Curious Yearling | Ironfur, Incarnation: Guardian of Ursoc, Wild Guardian, Thrash, Ironfur, Lunar Beam, Liquid Luster, Voracious Heart of Ula'tek, Thrash, Ironfur, Mangle, Ironfur, Thrash | 825.8 | 1904.9 | 4941.4 | 17 |
| 5 | log | 3 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Maul, Ironfur, Thrash | 1101.3 | 1616.5 | 8123.3 | 18 |
| 5 | ours | 3 Spirit of Hunger, 2 Curious Yearling | Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Maul, Thrash | 935.9 | 3208.7 | 10.6k | 18 |
| 10 | log | 2 Earthwhisper Tender, 2 Spirit of Hunger | Frenzied Regeneration, Ironfur, Thrash, Skull Bash x2, Mangle, Ironfur x2, Growl, Thrash, Frenzied Regeneration, Ironfur | 486.3 | 1122.6 | 4534.6 | 18 |
| 10 | ours | 5 Thornclaw Gatherer, 1 Keen-Eyed Striker | Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 532.0 | 2833.4 | 10.9k | 18 |
| 15 | log | 2 Spirit of Hunger | Thrash, Mangle, Ironfur, Thrash, Ironfur, Frenzied Regeneration, Thrash, Mangle, Ironfur | 731.8 | 1577.4 | 3724.2 | 14 |
| 15 | ours | 4 Starvation Effigy | Mangle, Ironfur, Thrash, Ironfur, Soothe, Thrash, Ironfur, Mangle, Ironfur | 487.2 | 1572.5 | 5409.7 | 16 |
| 20 | log | 3 Spirit of Hunger, 1 Territorial Matriarch | Thrash, Ironfur, Soothe, Thrash, Ironfur, Growl, Mangle, Ironfur, Thrash, Mangle, Ironfur | 620.9 | 842.6 | 3862.0 | 13 |
| 20 | ours | 4 Spirit of Hunger, 1 Starvation Effigy, 1 Earthwhisper Tender | Remove Corruption, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Skull Bash, Mangle, Ironfur, Thrash | 711.1 | 2932.6 | 5275.0 | 14 |
| 25 | log | 2 Spirit of Hunger | Ironfur, Thrash, Frenzied Regeneration, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle | 687.7 | 1239.2 | 3898.1 | 13 |
| 25 | ours | 4 Spirit of Hunger | Mangle, Ironfur, Frenzied Regeneration, Thrash, Ironfur, Thrash, Remove Corruption, Ironfur, Thrash | 590.8 | 1969.0 | 4828.1 | 13 |
| 30 | log | 3 Earthwhisper Tender | Ironfur, Thrash, Ironfur, Skull Bash x2, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Thrash | 157.7 | 1010.8 | 3293.2 | 13 |
| 30 | ours | 6 Spirit of Hunger | Ironfur, Moonfire, Thrash, Ironfur, Mangle, Ironfur, Thrash, Barkskin, Mangle, Ironfur, Thrash | 950.2 | 1896.7 | 4250.4 | 14 |
| 35 | log | 5 Earthwhisper Tender | Mangle, Maul, Ironfur, Thrash, Ironfur, Frenzied Regeneration, Moonfire, Lunar Beam x2, Ironfur | 0.00 | 652.2 | 2456.0 | 12 |
| 35 | ours | 4 Thornclaw Gatherer, 1 Earthwhisper Tender | Ironfur, Mangle, Ironfur, Frenzied Regeneration, Thrash, Mangle, Ironfur, Moonfire, Ironfur, Moonfire | 183.7 | 521.2 | 1836.3 | 14 |
| 40 | log | 3 Earthwhisper Tender | Thrash, Mangle, Ironfur x2, Moonfire, Ironfur, Moonfire, Frenzied Regeneration, Ironfur | 0.00 | 685.0 | 2912.5 | 12 |
| 40 | ours | 2 Thornclaw Gatherer, 2 Spirit of Hunger | Frenzied Regeneration, Thrash, Ironfur, Lunar Beam, Mangle, Ironfur, Thrash | 278.7 | 764.1 | 2729.3 | 14 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 4464.3 | 4164.3 | 7725.9 | 14.6k | 29.3k | 42.2k | - | - | - | - | -19.5k |
| Rune of Critical Mass | 0 | 0.00 | 24.1 | 0.00 | 56.2 | 0.00 | 260.5 | 0.00 | 27 | 0.00 | 12.6 | - | 340.9 |
| Rampant Thorn | 0 | 0.00 | 105.4 | 116.5 | 253.1 | 293.0 | 1132.9 | 969.6 | 335 | 306.0 | 4.45 | 4.51 | 112.4 |
| Starsurge | 0 | 0.00 | 0.00 | 0.00 | 82.1 | 194.0 | 327.0 | 128.6 | 8 | 6.00 | 51.1 | 53.8 | 86.5 |
| Maul | 1 | 1.00 | 66.0 | 40.7 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 1.00 | 66.0 | 40.7 | 25.3 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 3.18 | 3.20 | 0.00 | 15.8 | 12.5 | 47 | 39.0 | 0.40 | 0.40 | 3.38 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 6.35 | 6.41 | 0.00 | 32.3 | 32.1 | 6 | 6.00 | 6.46 | 6.40 | 0.32 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Growl | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 21 | 25.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Frenzied Regeneration | 5 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Auto Attack | 0 | 0.00 | 319.6 | 79.4 | 0.00 | 53.0 | 0.00 | 235.3 | 20 | 22.0 | 16.0 | 16.7 | -48.2 |
| Devour Morsel | 0 | 0.00 | 10.1 | 40.8 | 41.3 | 29.5 | 117.9 | 155.9 | 11 | 14.0 | 15.4 | 16.2 | -56.8 |
| Void Eruption | 0 | 0.00 | 12.2 | 19.2 | 27.7 | 63.5 | 129.3 | 181.1 | 31 | 48.0 | 5.46 | 5.50 | -94.6 |
| Acidbrood Scourge | 0 | 0.00 | 5.51 | 49.0 | 30.0 | 135.1 | 156.5 | 358.1 | 23 | 69.0 | 8.35 | 7.86 | -350.2 |
| Vicious Brambles | 0 | 0.00 | 163.7 | 110.5 | 0.00 | 631.0 | 350.5 | 937.2 | 74 | 110.0 | 6.95 | 15.3 | -1164.6 |
| Spirit's Wrath | 0 | 0.00 | 120.3 | 36.9 | 193.2 | 463.9 | 258.3 | 1416.6 | 12 | 27.0 | 47.6 | 71.0 | -1345.6 |
| Lunar Beam | 0 | 1.00 | 276.1 | 163.1 | 0.00 | 356.4 | 0.00 | 1322.6 | 14 | 66.0 | 19.7 | 27.9 | -1566.0 |
| Moonfire | 1 | 1.00 | 551.7 | 681.2 | 1240.8 | 1734.2 | 4433.3 | 5436.7 | 343 | 356.0 | 18.2 | 22.1 | -1626.2 |
| Mangle | 9 | 11.0 | 616.9 | 355.0 | 0.00 | 2295.7 | 1276.0 | 2692.9 | 27 | 44.0 | 70.1 | 121.4 | -3450.6 |
| Thrash | 18 | 16.0 | 2192.6 | 2462.3 | 5791.9 | 8320.1 | 20.8k | 28.3k | 526 | 497.0 | 54.8 | 78.7 | -10.3k |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Thornclaw Gatherer | Backstab, Shuriken Storm x2 | 0.00 | 0.00 | 166.0 | 4 |
| -10 | ours |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -5 | log | 2 Earthwhisper Tender | Backstab, Shuriken Storm x2, Backstab, Potion of Recklessness | 0.00 | 60.7 | 360.1 | 9 |
| -5 | ours | 1 Keen-Eyed Striker | Tricks of the Trade, Shuriken Storm, Slice and Dice | 0.00 | 47.9 | 163.8 | 8 |
| 0 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Goremaw's Bite, Shadow Dance, Shadow Blades, Voracious Heart of Ula'tek, Secret Technique x2, Kick, Shuriken Storm x2, Coup de Grace | 3568.4 | 3540.4 | 13.8k | 17 |
| 0 | ours | 3 Spirit of Hunger, 1 Keen-Eyed Striker, 1 Territorial Matriarch | Shuriken Storm, Potion of Recklessness, Goremaw's Bite, Shadow Dance, Shadow Blades, Voracious Heart of Ula'tek, Secret Technique, Shuriken Storm, Black Powder | 1539.7 | 3198.7 | 8458.4 | 15 |
| 5 | log |  | Shuriken Storm x2, Feint, Black Powder, Shuriken Storm x2, Black Powder | 3120.9 | 2435.4 | 15.3k | 18 |
| 5 | ours | 4 Spirit of Hunger | Shuriken Storm, Coup de Grace, Shuriken Storm, Stoneform, Black Powder, Shadow Dance | 2202.0 | 3297.0 | 11.5k | 17 |
| 10 | log |  | Shuriken Storm x2, Black Powder, Shuriken Storm x2, Shadow Dance, Black Powder, Shuriken Storm x2 | 2087.1 | 2558.9 | 12.0k | 18 |
| 10 | ours | 4 Spirit of Hunger | Crimson Vial, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder, Feint | 1475.0 | 4544.8 | 12.1k | 18 |
| 15 | log | 2 Spirit of Hunger, 1 Territorial Matriarch | Coup de Grace, Shuriken Storm x2, Secret Technique x2, Black Powder, Shiv | 3781.7 | 4936.1 | 12.6k | 14 |
| 15 | ours | 4 Starvation Effigy | Shuriken Storm, Black Powder, Shuriken Storm x2 | 568.1 | 1916.3 | 3892.3 | 16 |
| 20 | log |  | Black Powder x2, Shuriken Storm x2, Black Powder x2 | 577.8 | 1752.6 | 5341.2 | 13 |
| 20 | ours | 3 Territorial Matriarch | Shiv, Shuriken Storm x2 | 59.0 | 147.1 | 491.4 | 14 |
| 25 | log |  | Shuriken Storm x2, Black Powder, Feint, Evasion, Black Powder, Shuriken Storm x2, Black Powder | 423.9 | 1034.7 | 3366.9 | 13 |
| 25 | ours | 2 Spirit of Hunger | Shuriken Storm, Tricks of the Trade, Shuriken Storm | 129.5 | 245.1 | 711.2 | 13 |
| 30 | log | 2 Territorial Matriarch | Black Powder, Shuriken Storm x2, Shadow Dance, Secret Technique x2, Shuriken Storm x2, Coup de Grace | 36.0 | 1676.5 | 6370.8 | 14 |
| 30 | ours | 4 Spirit of Hunger | Shuriken Storm, Shadow Dance, Secret Technique, Shuriken Storm, Coup de Grace, Feint | 1736.7 | 1781.9 | 6555.8 | 14 |
| 35 | log |  | Black Powder, Shuriken Storm x2, Black Powder x2, Shuriken Storm x2 | 0.00 | 1486.4 | 4336.2 | 12 |
| 35 | ours | 3 Spirit of Hunger, 1 Thornclaw Gatherer, 1 Territorial Matriarch | Shuriken Storm, Black Powder, Shuriken Storm, Black Powder, Shuriken Storm | 510.3 | 1254.6 | 3798.7 | 14 |
| 40 | log | 1 Earthwhisper Tender | Black Powder x2, Shuriken Storm x2, Black Powder x2, Kick | 0.00 | 879.2 | 2802.4 | 12 |
| 40 | ours | 3 Thornclaw Gatherer, 1 Starvation Effigy | Cloak of Shadows, Feint, Black Powder x2, Shuriken Storm x2, Kick | 138.2 | 514.3 | 1747.2 | 14 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.6k | 6026.3 | 16.4k | 13.4k | 62.7k | 37.5k | - | - | - | - | 35.7k |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1226.5 | 0.00 | 2360.5 | 0.00 | 6870.4 | 0.00 | 30 | 0.00 | 348.6 | - | 10.5k |
| Secret Technique | 4 | 1.00 | 1870.1 | 914.3 | 2713.9 | 1342.3 | 8409.2 | 3544.7 | 83 | 34.0 | 156.5 | 170.6 | 7192.0 |
| Black Powder | 13 | 5.00 | 899.0 | 618.8 | 2334.7 | 1813.5 | 9390.3 | 5560.8 | 185 | 64.0 | 68.2 | 124.9 | 4630.9 |
| Nimble Flurry | 0 | 0.00 | 139.0 | 156.4 | 2127.0 | 1493.8 | 8896.6 | 5869.9 | 926 | 612.0 | 12.1 | 12.3 | 3642.6 |
| Shadow Blades | 1 | 1.00 | 1631.1 | 958.8 | 1822.7 | 1579.3 | 6578.6 | 4347.3 | 673 | 406.0 | 14.9 | 17.0 | 3147.1 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 362.7 | 289.2 | 1106.8 | 970.7 | 3877.1 | 2111.2 | 186 | 63.0 | 28.7 | 53.5 | 1975.5 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 683.9 | 536.2 | 1790.2 | 1710.4 | 6731.1 | 5040.0 | 121 | 62.0 | 76.1 | 117.5 | 1918.5 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2510.6 | 0.00 | 0.00 | 1783.1 | 3992.2 | 3564.0 | 40 | 615.0 | 162.6 | 8.69 | 1155.8 |
| Lingering Shadow | 0 | 0.00 | 564.9 | 336.7 | 957.4 | 1090.8 | 3272.0 | 2658.8 | 441 | 214.0 | 10.9 | 19.1 | 707.9 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1315.0 | 621.8 | 0.00 | 0.00 | 0.00 | 0.00 | 12 | 6.00 | 109.6 | 103.6 | 693.3 |
| Rune of Critical Mass | 0 | 0.00 | 30.2 | 0.00 | 70.9 | 0.00 | 333.2 | 0.00 | 44 | 0.00 | 9.87 | - | 434.3 |
| Auto Attack | 0 | 0.00 | 407.9 | 317.6 | 0.00 | 21.4 | 182.0 | 28.5 | 127 | 72.0 | 4.65 | 5.10 | 222.5 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 580.6 | 403.5 | 0.00 | 0.00 | 0.00 | 0.00 | 2 | 1.00 | 290.3 | 403.5 | 177.1 |
| Goremaw's Bite | 1 | 1.00 | 308.7 | 0.00 | 0.00 | 175.1 | 439.1 | 434.7 | 37 | 39.0 | 20.2 | 15.6 | 138.0 |
| Lashe Macabre | 0 | 0.00 | 262.4 | 249.9 | 233.0 | 99.4 | 307.4 | 343.0 | 13 | 9.00 | 61.8 | 76.9 | 110.5 |
| Instant Poison | 0 | 0.00 | 37.8 | 15.0 | 25.6 | 14.4 | 91.8 | 58.6 | 173 | 101.0 | 0.90 | 0.87 | 67.1 |
| Breath of Corruption | 0 | 0.00 | 0.00 | 0.00 | 39.3 | 0.00 | 18.5 | 0.00 | 2 | 0.00 | 28.9 | - | 57.9 |
| Searing Lightwood | 0 | 0.00 | 13.9 | 0.00 | 0.00 | 0.00 | 43.9 | 0.00 | 6 | 0.00 | 9.63 | - | 57.8 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Evasion | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Feint | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shiv | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 4.53 | 10.9 | 1 | 1.00 | 4.53 | 10.9 | -6.34 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 6.10 | 0.00 | 0.00 | 7.62 | 12.2 | 20 | 48.0 | 0.38 | 0.38 | -10.7 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 12.0 | 0.00 | 0.00 | 24.4 | 24.3 | 4 | 6.00 | 6.11 | 6.05 | -11.9 |
| Acidbrood Scourge | 0 | 0.00 | 7.66 | 13.4 | 33.4 | 48.9 | 103.7 | 94.8 | 17 | 20.0 | 8.52 | 7.86 | -12.4 |
| Devour Morsel | 0 | 0.00 | 119.0 | 103.0 | 0.00 | 0.00 | 115.5 | 147.4 | 12 | 12.0 | 19.5 | 20.9 | -16.0 |
| Void Eruption | 0 | 0.00 | 24.9 | 31.2 | 76.2 | 79.7 | 262.8 | 276.8 | 59 | 60.0 | 6.17 | 6.46 | -23.8 |
| Unseen Blade | 0 | 0.00 | 396.6 | 91.0 | 0.00 | 90.8 | 129.0 | 376.9 | 9 | 9.00 | 58.4 | 62.1 | -33.2 |
| Shuriken Storm | 20 | 14.0 | 203.4 | 351.3 | 661.1 | 1104.6 | 2582.6 | 2989.8 | 153 | 166.0 | 22.5 | 26.8 | -998.5 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Riptide, Unleash Life | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Earthwhisper Tender | Riptide, Wind Shear, Flame Shock | 0.00 | 0.00 | 65.7 | 4 |
| -5 | log |  | Riptide, Healing Stream Totem, Chain Heal, Surging Totem | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  |  | 0.00 | 0.00 | 21.8 | 1 |
| 0 | log |  | Liquid Luster, Bloodlust, Nature's Swiftness, Healing Wave, Riptide, Chain Heal | 58.9 | 59.6 | 278.3 | 13 |
| 0 | ours |  | Riptide, Bloodlust, Liquid Luster, Nature's Swiftness, Surging Totem, Healing Wave, Healing Surge, Riptide, Stormstream Totem | 15.8 | 32.6 | 298.7 | 12 |
| 5 | log |  | Healing Wave, Totemic Projection, Soulcoiler Ritual Vessel | 17.5 | 54.2 | 384.2 | 14 |
| 5 | ours |  | Healing Wave, Chain Heal, Riptide, Concentrated Silvermoon Health Potion, Healing Stream Totem | 55.4 | 122.6 | 437.7 | 17 |
| 10 | log |  | Chain Heal x2, Riptide, Purify Spirit, Stormstream Totem, Chain Heal | 79.6 | 207.8 | 643.9 | 18 |
| 10 | ours |  | Healing Tide Totem, Healing Stream Totem, Chain Heal x2, Purify Spirit | 90.9 | 161.6 | 303.6 | 13 |
| 15 | log | 1 Earthwhisper Tender | Riptide, Totemic Projection, Chain Lightning | 91.8 | 165.4 | 839.1 | 14 |
| 15 | ours | 1 Spirit of Hunger | Riptide, Totemic Projection, Chain Lightning | 0.00 | 54.9 | 365.2 | 9 |
| 20 | log | 2 Earthwhisper Tender | Chain Lightning x2, Riptide, Healing Wave, Purify Spirit | 257.1 | 92.0 | 534.1 | 10 |
| 20 | ours |  | Chain Heal x2, Riptide, Purify Spirit | 136.8 | 274.5 | 426.4 | 12 |
| 25 | log |  | Healing Stream Totem, Chain Heal, Surging Totem, Healing Stream Totem, Chain Heal, Unleash Life | 0.00 | 0.00 | 369.2 | 6 |
| 25 | ours | 1 Spirit of Hunger | Unleash Life, Riptide, Surging Totem, Healing Stream Totem, Chain Lightning | 185.8 | 267.3 | 508.6 | 12 |
| 30 | log |  | Riptide, Chain Heal, Riptide, Totemic Projection | 0.00 | 137.2 | 293.0 | 12 |
| 30 | ours |  | Riptide, Purify Spirit, Chain Heal, Healing Wave, Healing Surge | 116.4 | 535.7 | 461.4 | 13 |
| 35 | log |  | Blood Fury, Healing Tide Totem, Chain Heal x2, Riptide | 0.00 | 172.0 | 247.7 | 10 |
| 35 | ours |  | Healing Wave, Healing Surge, Spirit Link Totem, Riptide, Healing Wave | 56.7 | 244.8 | 394.5 | 14 |
| 40 | log | 2 Thornclaw Gatherer | Chain Lightning x2, Riptide | 0.00 | 126.0 | 683.9 | 10 |
| 40 | ours |  | Healing Wave, Purify Spirit, Spiritwalker's Grace, Totemic Projection, Healing Wave, Blood Fury | 48.5 | 63.4 | 223.4 | 10 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 504.9 | 553.0 | 578.9 | 1230.0 | 3048.7 | 2402.4 | - | - | - | - | -52.9 |
| Void Eruption | 0 | 0.00 | 12.3 | 3.53 | 35.8 | 18.2 | 181.7 | 50.2 | 40 | 15.0 | 5.75 | 4.80 | 157.9 |
| Chain Lightning | 3 | 2.00 | 183.3 | 127.3 | 0.00 | 392.9 | 424.3 | 0.00 | 9 | 6.00 | 67.5 | 86.7 | 87.3 |
| Healing Wave | 3 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 5 | 6.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Nature's Swiftness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Bloodlust | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soulcoiler Ritual Vessel | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 2 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 6 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Flame Shock | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 42.8 | 0 | 7.00 | - | 6.11 | -42.8 |
| Acid Rain | 0 | 0.00 | 309.3 | 422.1 | 543.1 | 818.9 | 2442.7 | 2309.4 | 131 | 142.0 | 25.2 | 25.0 | -255.3 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Liquid Luster | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  |  | 0.00 | 0.00 | 68.3 | 2 |
| -5 | log | 1 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Keen-Eyed Striker | Overpower, Cleave, Overpower x2 | 0.00 | 341.6 | 590.8 | 4 |
| -5 | ours |  | Spell Reflection | 0.00 | 0.00 | 46.1 | 2 |
| 0 | log | 1 Keen-Eyed Striker, 1 Earthwhisper Tender | Mortal Strike, Cleave, Pummel | 522.8 | 207.5 | 732.1 | 15 |
| 0 | ours |  |  | 0.00 | 0.00 | 10.9 | 1 |
| 5 | log | 3 Spirit of Hunger | Execute, Colossus Smash, Avatar, Execute, Cleave, Spell Reflection, Bladestorm, Mortal Strike | 1513.8 | 1288.1 | 5990.4 | 18 |
| 5 | ours | 2 Earthwhisper Tender | Cleave, Liquid Luster, Colossus Smash, Avatar, Stoneform, Pummel, Bladestorm | 0.00 | 0.00 | 644.2 | 2 |
| 10 | log | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Mortal Strike x3, Cleave, Overpower | 1400.2 | 1631.2 | 6631.8 | 18 |
| 10 | ours |  |  | 24.8 | 76.7 | 519.6 | 18 |
| 15 | log | 2 Thornclaw Gatherer, 1 Territorial Matriarch | Cleave, Execute, Overpower, Sweeping Strikes, Cleave, Mortal Strike | 868.6 | 1486.1 | 7201.1 | 14 |
| 15 | ours |  | Sweeping Strikes, Battle Stance | 4.40 | 18.2 | 130.1 | 15 |
| 20 | log | 4 Spirit of Hunger | Execute, Cleave, Overpower, Execute, Cleave, Execute | 2142.6 | 1168.3 | 6325.9 | 13 |
| 20 | ours | 2 Spirit of Hunger | Cleave, Charge | 12.1 | 351.8 | 479.1 | 14 |
| 25 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Pummel, Mortal Strike, Cleave, Execute, Overpower, Execute | 1368.3 | 981.4 | 2563.0 | 13 |
| 25 | ours | 6 Spirit of Hunger | Spell Reflection, Cleave, Execute x2, Cleave, Overpower, Defensive Stance, Overpower | 1311.5 | 1073.1 | 3470.8 | 13 |
| 30 | log | 2 Earthwhisper Tender | Cleave, Die by the Sword, Overpower, Cleave, Overpower | 278.1 | 928.0 | 3344.9 | 14 |
| 30 | ours | 5 Spirit of Hunger | Cleave, Pummel, Mortal Strike, Execute, Overpower, Cleave | 1456.7 | 1068.0 | 3147.8 | 13 |
| 35 | log | 3 Earthwhisper Tender | Mortal Strike, Colossus Smash, Execute, Cleave, Bladestorm, Mortal Strike | 0.00 | 1236.3 | 4358.1 | 12 |
| 35 | ours | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Mortal Strike, Heroic Strike, Cleave, Execute, Bladestorm | 1012.7 | 782.6 | 2705.1 | 14 |
| 40 | log | 7 Earthwhisper Tender | Mortal Strike x4, Execute, Cleave, Pummel, Overpower | 0.00 | 1513.4 | 6361.1 | 12 |
| 40 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Battle Stance, Execute, Colossus Smash, Cleave | 850.5 | 869.5 | 3893.1 | 14 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 8094.3 | 1574.2 | 7119.4 | 1659.5 | 30.9k | 5662.6 | - | - | - | - | 37.2k |
| Reap the Storm | 0 | 0.00 | 778.8 | 252.4 | 1924.8 | 468.1 | 7360.6 | 1122.0 | 112 | 26.0 | 89.9 | 70.9 | 8221.6 |
| Bladestorm | 1 | 1.00 | 392.2 | 0.00 | 1302.6 | 0.00 | 5360.4 | 318.0 | 156 | 5.00 | 45.2 | 63.6 | 6737.3 |
| Cleave | 9 | 4.00 | 455.8 | 55.8 | 1328.0 | 457.1 | 4956.5 | 502.0 | 121 | 24.0 | 55.7 | 42.3 | 5725.4 |
| Execute | 8 | 2.00 | 1453.4 | 404.4 | 140.8 | 0.00 | 1715.0 | 392.8 | 16 | 4.00 | 206.8 | 199.3 | 2511.9 |
| Dreadnaught | 0 | 0.00 | 154.9 | 52.4 | 759.4 | 271.1 | 2619.4 | 898.6 | 92 | 48.0 | 38.4 | 25.5 | 2311.6 |
| Heroic Strike | 0 | 0.00 | 671.6 | 0.00 | 0.00 | 0.00 | 1386.9 | 88.8 | 10 | 1.00 | 205.8 | 88.8 | 1969.6 |
| Concussive Slam | 0 | 0.00 | 88.7 | 23.8 | 444.4 | 117.3 | 1473.3 | 285.9 | 116 | 36.0 | 17.3 | 11.9 | 1579.5 |
| Mortal Strike | 7 | 0.00 | 1016.9 | 0.00 | 97.3 | 0.00 | 488.0 | 119.8 | 10 | 2.00 | 160.2 | 59.9 | 1482.4 |
| Rend | 0 | 0.00 | 145.8 | 8.30 | 332.3 | 84.2 | 1236.6 | 183.0 | 201 | 37.0 | 8.53 | 7.45 | 1439.2 |
| Slayer's Strike | 0 | 0.00 | 1258.7 | 309.6 | 0.00 | 0.00 | 540.3 | 70.6 | 11 | 3.00 | 163.5 | 126.7 | 1418.7 |
| Deep Wounds | 0 | 0.00 | 442.2 | 40.8 | 42.2 | 0.00 | 401.8 | 65.1 | 93 | 13.0 | 9.53 | 8.15 | 780.2 |
| Slam | 0 | 0.00 | 270.5 | 42.6 | 0.00 | 0.00 | 549.5 | 153.8 | 8 | 3.00 | 102.5 | 65.5 | 623.6 |
| Auto Attack | 0 | 0.00 | 480.9 | 40.9 | 19.2 | 0.00 | 237.9 | 113.6 | 17 | 6.00 | 43.4 | 25.7 | 583.6 |
| Overpower | 4 | 2.00 | 323.9 | 116.0 | 380.2 | 0.00 | 248.0 | 313.1 | 8 | 4.00 | 119.0 | 107.3 | 523.0 |
| Acidbrood Scourge | 0 | 0.00 | 63.6 | 0.00 | 101.3 | 0.00 | 374.6 | 38.7 | 52 | 3.00 | 10.4 | 12.9 | 500.8 |
| Colossus Smash | 1 | 1.00 | 15.5 | 0.00 | 84.2 | 0.00 | 277.1 | 38.9 | 17 | 1.00 | 22.2 | 38.9 | 338.0 |
| Spell Reflection | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 318.6 | 0.00 | 1 | 0.00 | 318.6 | - | 318.6 |
| Void Eruption | 0 | 0.00 | 36.2 | 13.0 | 78.2 | 34.8 | 345.6 | 158.4 | 61 | 33.0 | 7.54 | 6.25 | 253.9 |
| Perfected Guillotine | 0 | 0.00 | 0.00 | 171.3 | 0.00 | 82.6 | 533.7 | 201.7 | 4 | 5.00 | 133.4 | 91.1 | 78.0 |
| Rune of Lingering | 0 | 0.00 | 3.00 | 0.00 | 0.00 | 0.00 | 6.43 | 8.85 | 25 | 23.0 | 0.38 | 0.38 | 0.58 |
| Pummel | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 1.00 | 0.00 | 1.78 | 0.00 | 0.00 | 0.00 | 1.19 | 0 | 2.00 | - | 1.49 | -2.97 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.00 | 0.00 | 0.00 | 0.00 | 12.1 | 33.5 | 3 | 6.00 | 6.04 | 5.58 | -15.4 |
| Venomfang | 0 | 0.00 | 0.00 | 10.1 | 1.16 | 15.1 | 89.7 | 91.4 | 34 | 41.0 | 2.67 | 2.84 | -25.8 |
| Venomfang Burst | 0 | 0.00 | 35.6 | 30.8 | 83.2 | 129.3 | 318.6 | 462.8 | 80 | 124.0 | 5.47 | 5.02 | -185.6 |


