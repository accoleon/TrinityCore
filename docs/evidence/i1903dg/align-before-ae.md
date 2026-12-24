# mplus-compare: 1gtpwxF3DGCTaXhP#10 against lq31

Command: `mplus-compare align --ref 27177711 --ours /home/accoleon/.claude-personal/jobs/25936b7b/tmp/lq31.sqlite --party ae --on 245855 --watch 241816 --window 0-150 --span 45 --out /home/accoleon/.claude-personal/jobs/25936b7b/tmp/al/ae --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --json`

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
| Keen-Eyed Striker | lq31 run 4 ae | 26.4 | -3.37 | 64.2 | 67.5 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 ae | 29.7 | 0.00 | 65.6 | 65.6 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 ae | 31.2 | 1.48 | 75.7 | 74.2 | 24.5k |
| Spirit of Hunger | lq31 run 4 ae | 29.7 | 0.00 | 55.5 | 55.5 | 42.4k |

### DemonHunter-Havoc: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 3 Thornclaw Gatherer, 2 Earthwhisper Tender | Chaos Strike, Glide, Shattered Souls, Immolation Aura, Throw Glaive, Blade Dance, Throw Glaive x3 | 0.00 | 0.00 | 335.3 | 6 |
| -10 | ours | 3 Thornclaw Gatherer | Reaver's Glaive, Chaos Strike, Blade Dance | 0.00 | 0.00 | 1447.2 | 5 |
| -5 | log | 7 Earthwhisper Tender, 1 Thornclaw Gatherer | Throw Glaive, Chaos Strike, Disrupt, Shattered Souls, Chaos Strike x2, Felblade x2, Chaos Strike | 0.00 | 19.1 | 569.8 | 9 |
| -5 | ours | 2 Territorial Matriarch, 1 Thornclaw Gatherer | Chaos Strike, Felblade, Chaos Strike | 0.00 | 0.00 | 1044.4 | 6 |
| 0 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Shattered Souls, Chaos Strike, Shattered Souls, The Hunt x2, Reaver's Glaive, Shattered Souls, Chaos Strike, Potion of Recklessness | 696.3 | 161.8 | 931.4 | 17 |
| 0 | ours | 2 Territorial Matriarch, 1 Spirit of Hunger | Immolation Aura, Blade Dance, Disrupt, Chaos Strike, Throw Glaive | 19.1 | 130.4 | 1144.3 | 15 |
| 5 | log | 3 Curious Yearling, 2 Spirit of Hunger, 1 Thornclaw Gatherer | Shattered Souls, Eye Beam, Felblade x2, Blur, Essence Break, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive x2 | 1637.4 | 1631.9 | 11.2k | 18 |
| 5 | ours | 2 Spirit of Hunger, 1 Starvation Effigy | Potion of Recklessness, Chaos Strike, Eye Beam, Essence Break, Death Sweep, Felblade, Shadowmeld, Death Sweep | 869.6 | 1138.9 | 5582.9 | 17 |
| 10 | log | 9 Thornclaw Gatherer, 3 Starvation Effigy | Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive, Shattered Souls, Throw Glaive x2, Vengeful Retreat, Throw Glaive, Metamorphosis, Eye Beam, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive x2, Death Sweep, Throw Glaive x2 | 4276.3 | 1543.0 | 7478.9 | 18 |
| 10 | ours | 1 Starvation Effigy, 1 Territorial Matriarch | Metamorphosis, Eye Beam, Death Sweep, Felblade | 373.5 | 1225.6 | 4088.6 | 17 |
| 15 | log | 6 Spirit of Hunger, 4 Thornclaw Gatherer, 2 Keen-Eyed Striker | Reaver's Glaive, Throw Glaive, Shattered Souls, Annihilation x2, Felblade x2, Annihilation, Throw Glaive x2, Death Sweep, Disrupt, Throw Glaive x3, Immolation Aura, Shattered Souls | 2890.7 | 803.7 | 3211.3 | 14 |
| 15 | ours | 3 Spirit of Hunger | Death Sweep, Annihilation x2, Immolation Aura, Annihilation, Death Sweep | 643.1 | 1085.2 | 1226.9 | 14 |
| 20 | log | 9 Spirit of Hunger, 2 Thornclaw Gatherer | Annihilation, Shattered Souls, Annihilation, Shattered Souls, Annihilation x2, Shattered Souls, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Shattered Souls, Throw Glaive, Annihilation, Throw Glaive, Shattered Souls, Throw Glaive, Annihilation | 1765.5 | 329.4 | 1131.9 | 13 |
| 20 | ours | 5 Spirit of Hunger | Felblade, Annihilation x2, Disrupt, Annihilation x2, Death Sweep | 795.9 | 678.9 | 1599.7 | 13 |
| 25 | log | 5 Spirit of Hunger, 5 Thornclaw Gatherer | Shattered Souls, Annihilation, Reaver's Glaive, Shattered Souls, Annihilation, Throw Glaive x2, Death Sweep, Throw Glaive, Annihilation, Throw Glaive, Shattered Souls, Throw Glaive, Annihilation, Shattered Souls | 3245.8 | 1178.3 | 2748.5 | 13 |
| 25 | ours | 6 Spirit of Hunger | Reaver's Glaive, Annihilation x4, Death Sweep, Felblade | 2639.7 | 1054.7 | 3010.9 | 13 |
| 30 | log | 4 Territorial Matriarch, 3 Spirit of Hunger, 3 Thornclaw Gatherer | Felblade x2, Shattered Souls, Annihilation x3, Shattered Souls, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive x3, Reaver's Glaive, Throw Glaive x2, Annihilation | 175.7 | 633.8 | 2693.2 | 13 |
| 30 | ours | 1 Spirit of Hunger, 1 Thornclaw Gatherer, 1 Territorial Matriarch | Annihilation, Darkness, Blur, Annihilation, Death Sweep, Annihilation | 861.5 | 272.8 | 1382.4 | 14 |
| 35 | log | 3 Earthwhisper Tender, 3 Thornclaw Gatherer, 2 Keen-Eyed Striker | Annihilation, Immolation Aura, Vengeful Retreat, Disrupt, Eye Beam, Shattered Souls, Throw Glaive x2, Death Sweep, Throw Glaive x4, Death Sweep, Throw Glaive, Shattered Souls | 0.00 | 991.4 | 5564.9 | 12 |
| 35 | ours | 4 Starvation Effigy | Reaver's Glaive, Immolation Aura, Annihilation x2, Death Sweep, Annihilation, Eye Beam | 462.8 | 719.5 | 4558.8 | 14 |
| 40 | log | 4 Territorial Matriarch, 1 Earthwhisper Tender | Throw Glaive, Annihilation x2, Essence Break, Annihilation x2, Shattered Souls | 0.00 | 621.0 | 3253.0 | 12 |
| 40 | ours | 3 Thornclaw Gatherer, 2 Spirit of Hunger | Annihilation x2, Disrupt, Annihilation, Death Sweep, Reaver's Glaive, Annihilation | 345.3 | 549.7 | 1586.3 | 13 |

### DemonHunter-Havoc: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 14.7k | 5423.8 | 5727.0 | 5330.6 | 26.7k | 16.7k | - | - | - | - | 19.7k |
| Wounded Quarry | 0 | 0.00 | 6519.3 | 1377.0 | 0.00 | 0.00 | 0.00 | 746.7 | 22 | 10.0 | 296.3 | 212.4 | 4395.7 |
| Fury of the Aldrachi | 0 | 0.00 | 410.6 | 132.4 | 1118.5 | 389.2 | 3838.5 | 1270.9 | 528 | 156.0 | 10.2 | 11.5 | 3575.2 |
| Essence Break | 1 | 1.00 | 594.2 | 558.2 | 1070.1 | 1011.2 | 6835.7 | 3375.4 | 79 | 35.0 | 107.6 | 141.3 | 3555.2 |
| The Hunt | 2 | 0.00 | 625.8 | 0.00 | 0.00 | 0.00 | 2451.0 | 0.00 | 56 | 0.00 | 54.9 | - | 3076.8 |
| Eye Beam | 2 | 2.00 | 569.1 | 265.5 | 840.6 | 777.7 | 3639.6 | 2473.6 | 373 | 314.0 | 13.5 | 11.2 | 1532.5 |
| Preemptive Strike | 0 | 0.00 | 78.3 | 0.00 | 300.5 | 0.00 | 904.9 | 0.00 | 564 | 0.00 | 2.28 | - | 1283.8 |
| Soulscar | 0 | 0.00 | 550.3 | 275.5 | 368.5 | 384.7 | 1367.5 | 581.1 | 123 | 72.0 | 18.6 | 17.2 | 1045.0 |
| Reaver's Glaive | 7 | 1.00 | 382.8 | 134.7 | 311.3 | 120.9 | 434.5 | 71.6 | 12 | 4.00 | 94.0 | 81.8 | 801.5 |
| Trail of Ruin | 0 | 0.00 | 173.6 | 148.5 | 472.2 | 380.6 | 1625.4 | 1170.0 | 102 | 78.0 | 22.3 | 21.8 | 572.0 |
| Rune of Critical Mass | 0 | 0.00 | 16.9 | 0.00 | 39.7 | 0.00 | 225.6 | 0.00 | 18 | 0.00 | 15.7 | - | 282.2 |
| Metamorphosis | 1 | 1.00 | 14.4 | 0.00 | 40.8 | 0.00 | 164.1 | 0.00 | 16 | 0.00 | 13.7 | - | 219.3 |
| Venomfang Burst | 0 | 0.00 | 48.8 | 58.5 | 175.2 | 202.5 | 716.1 | 615.7 | 129 | 106.0 | 7.29 | 8.27 | 63.5 |
| Warblade's Hunger | 0 | 0.00 | 153.5 | 108.1 | 0.00 | 0.00 | 14.2 | 0.00 | 8 | 4.00 | 21.0 | 27.0 | 59.5 |
| Demon Blades | 0 | 0.00 | 294.5 | 164.1 | 0.00 | 0.00 | 10.3 | 84.8 | 40 | 38.0 | 7.62 | 6.55 | 56.0 |
| Void Eruption | 0 | 0.00 | 60.2 | 38.5 | 157.2 | 157.9 | 546.4 | 518.1 | 66 | 55.0 | 11.6 | 13.0 | 49.2 |
| Vengeful Retreat | 1 | 0.00 | 2.22 | 0.00 | 6.09 | 0.00 | 25.4 | 0.00 | 17 | 0.00 | 1.99 | - | 33.8 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 6.33 | 6.05 | 25.3 | 6.02 | 5 | 2.00 | 6.33 | 6.03 | 19.6 |
| Annihilation | 14 | 12.0 | 1048.5 | 1032.1 | 0.00 | 0.00 | 0.00 | 0.00 | 27 | 24.0 | 38.8 | 43.0 | 16.4 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 3.16 | 2.27 | 19.4 | 4.13 | 57 | 17.0 | 0.40 | 0.38 | 16.1 |
| Felblade | 6 | 4.00 | 80.9 | 51.1 | 0.00 | 0.00 | 0.00 | 15.2 | 3 | 4.00 | 27.0 | 16.6 | 14.6 |
| Disrupt | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shattered Souls | 17 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Blur | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Death Sweep | 7 | 7.00 | 1848.5 | 301.3 | 504.9 | 643.5 | 1953.9 | 3372.6 | 415 | 283.0 | 10.4 | 15.3 | -10.1 |
| Chaos Strike | 2 | 2.00 | 73.8 | 66.9 | 0.00 | 0.00 | 51.9 | 76.8 | 4 | 4.00 | 31.4 | 35.9 | -17.9 |
| Venomfang | 0 | 0.00 | 51.2 | 0.00 | 17.5 | 72.3 | 72.7 | 95.8 | 49 | 49.0 | 2.89 | 3.43 | -26.6 |
| Auto Attack | 0 | 0.00 | 598.9 | 480.6 | 0.00 | 0.00 | 16.8 | 187.0 | 47 | 38.0 | 13.1 | 17.6 | -51.9 |
| Perfected Guillotine | 0 | 0.00 | 372.9 | 0.00 | 105.6 | 688.5 | 715.8 | 571.5 | 8 | 6.00 | 149.3 | 210.0 | -65.7 |
| Acidbrood Scourge | 0 | 0.00 | 39.4 | 41.7 | 75.7 | 110.9 | 335.9 | 369.8 | 30 | 28.0 | 15.0 | 18.7 | -71.4 |
| Throw Glaive | 32 | 1.00 | 43.6 | 141.9 | 54.7 | 244.9 | 516.4 | 314.9 | 126 | 130.0 | 4.88 | 5.40 | -86.8 |
| Immolation Aura | 1 | 2.00 | 35.2 | 47.2 | 58.3 | 103.6 | 211.2 | 339.7 | 178 | 213.0 | 1.71 | 2.30 | -185.8 |
| Blade Dance | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 34.1 | 0.00 | 392.1 | 0 | 18.0 | - | 23.7 | -426.2 |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 2 Earthwhisper Tender, 2 Territorial Matriarch, 1 Thornclaw Gatherer | Skull Bash x2, Thrash, Moonfire, Ironfur, Moonfire, Barkskin, Mangle | 0.00 | 0.00 | 444.7 | 9 |
| -10 | ours | 2 Thornclaw Gatherer | Moonfire, Ironfur, Thrash | 0.00 | 0.00 | 616.8 | 9 |
| -5 | log | 3 Spirit of Hunger, 1 Curious Yearling, 1 Keen-Eyed Striker | Ironfur, Thrash, Moonfire x2, Ironfur, Growl, Lunar Beam x2 | 0.00 | 90.3 | 593.4 | 14 |
| -5 | ours | 2 Curious Yearling, 1 Earthwhisper Tender | Ironfur, Moonfire, Skull Bash, Frenzied Regeneration, Barkskin, Growl | 0.00 | 22.1 | 454.1 | 13 |
| 0 | log | 1 Spirit of Hunger | Thrash, Ironfur, Incarnation: Guardian of Ursoc, Liquid Luster, Voracious Heart of Ula'tek, Wild Guardian, Thrash, Frenzied Regeneration, Thrash, Ironfur, Moonfire | 678.4 | 962.2 | 4303.8 | 17 |
| 0 | ours | 3 Keen-Eyed Striker, 3 Curious Yearling | Incarnation: Guardian of Ursoc, Growl, Wild Guardian, Lunar Beam, Liquid Luster, Voracious Heart of Ula'tek, Maul, Thrash, Ironfur, Moonfire, Ironfur, Thrash | 281.6 | 1731.0 | 3994.8 | 17 |
| 5 | log | 3 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Maul, Ironfur, Thrash | 1101.3 | 1616.5 | 8123.3 | 18 |
| 5 | ours | 2 Territorial Matriarch, 2 Spirit of Hunger, 2 Curious Yearling | Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 857.6 | 3513.6 | 9781.7 | 18 |
| 10 | log | 2 Earthwhisper Tender, 2 Spirit of Hunger | Frenzied Regeneration, Ironfur, Thrash, Skull Bash x2, Mangle, Ironfur x2, Growl, Thrash, Frenzied Regeneration, Ironfur | 486.3 | 1122.6 | 4534.6 | 18 |
| 10 | ours | 2 Thornclaw Gatherer, 1 Keen-Eyed Striker, 1 Earthwhisper Tender | Ironfur, Mangle, Ironfur, Thrash, Mangle, Soothe, Ironfur, Thrash, Ironfur, Mangle | 534.5 | 1857.0 | 5790.6 | 18 |
| 15 | log | 2 Spirit of Hunger | Thrash, Mangle, Ironfur, Thrash, Ironfur, Frenzied Regeneration, Thrash, Mangle, Ironfur | 731.8 | 1577.4 | 3724.2 | 14 |
| 15 | ours | 6 Spirit of Hunger | Skull Bash, Thrash, Ironfur, Mangle, Thrash, Ironfur, Moonfire, Thrash, Ironfur, Mangle | 1088.2 | 2099.9 | 4248.2 | 14 |
| 20 | log | 3 Spirit of Hunger, 1 Territorial Matriarch | Thrash, Ironfur, Soothe, Thrash, Ironfur, Growl, Mangle, Ironfur, Thrash, Mangle, Ironfur | 620.9 | 842.6 | 3862.0 | 13 |
| 20 | ours | 4 Spirit of Hunger | Ironfur, Thrash, Mangle, Thrash, Ironfur x2, Thrash, Soothe, Ironfur | 840.1 | 1937.3 | 6860.9 | 13 |
| 25 | log | 2 Spirit of Hunger | Ironfur, Thrash, Frenzied Regeneration, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle | 687.7 | 1239.2 | 3898.1 | 13 |
| 25 | ours | 6 Spirit of Hunger | Thrash, Ironfur, Mangle, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 937.2 | 2009.0 | 3914.3 | 13 |
| 30 | log | 3 Earthwhisper Tender | Ironfur, Thrash, Ironfur, Skull Bash x2, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Thrash | 157.7 | 1010.8 | 3293.2 | 13 |
| 30 | ours | 2 Territorial Matriarch, 1 Spirit of Hunger, 1 Keen-Eyed Striker | Thrash, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Barkskin, Thrash, Frenzied Regeneration | 403.4 | 1181.6 | 3408.7 | 14 |
| 35 | log | 5 Earthwhisper Tender | Mangle, Maul, Ironfur, Thrash, Ironfur, Frenzied Regeneration, Moonfire, Lunar Beam x2, Ironfur | 0.00 | 652.2 | 2456.0 | 12 |
| 35 | ours | 3 Keen-Eyed Striker, 2 Thornclaw Gatherer | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Frenzied Regeneration, Moonfire, Ironfur, Mangle | 416.8 | 1205.8 | 3076.2 | 14 |
| 40 | log | 3 Earthwhisper Tender | Thrash, Mangle, Ironfur x2, Moonfire, Ironfur, Moonfire, Frenzied Regeneration, Ironfur | 0.00 | 685.0 | 2912.5 | 12 |
| 40 | ours | 5 Spirit of Hunger, 1 Keen-Eyed Striker | Moonfire, Ironfur, Thrash, Ironfur, Lunar Beam, Mangle, Ironfur, Moonfire, Ironfur, Thrash | 586.7 | 921.9 | 2266.2 | 13 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 4464.3 | 4674.4 | 7725.9 | 13.5k | 29.3k | 35.7k | - | - | - | - | -12.4k |
| Rune of Critical Mass | 0 | 0.00 | 24.1 | 0.00 | 56.2 | 0.00 | 260.5 | 0.00 | 27 | 0.00 | 12.6 | - | 340.9 |
| Rampant Thorn | 0 | 0.00 | 105.4 | 105.1 | 253.1 | 348.1 | 1132.9 | 905.5 | 335 | 312.0 | 4.45 | 4.36 | 132.7 |
| Acidbrood Scourge | 0 | 0.00 | 5.51 | 9.79 | 30.0 | 24.3 | 156.5 | 63.1 | 23 | 12.0 | 8.35 | 8.10 | 94.8 |
| Maul | 1 | 1.00 | 66.0 | 0.00 | 0.00 | 30.2 | 0.00 | 0.00 | 1 | 1.00 | 66.0 | 30.2 | 35.9 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 6.41 | 6.26 | 32.3 | 12.5 | 6 | 3.00 | 6.46 | 6.26 | 20.0 |
| Starsurge | 0 | 0.00 | 0.00 | 109.6 | 82.1 | 148.2 | 327.0 | 137.9 | 8 | 6.00 | 51.1 | 65.9 | 13.4 |
| Auto Attack | 0 | 0.00 | 319.6 | 160.1 | 0.00 | 30.9 | 0.00 | 118.3 | 20 | 21.0 | 16.0 | 14.7 | 10.3 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 3.20 | 3.13 | 15.8 | 8.22 | 47 | 29.0 | 0.40 | 0.39 | 7.67 |
| Devour Morsel | 0 | 0.00 | 10.1 | 49.1 | 41.3 | 15.8 | 117.9 | 101.3 | 11 | 12.0 | 15.4 | 13.8 | 3.23 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Frenzied Regeneration | 5 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Growl | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 21 | 23.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Void Eruption | 0 | 0.00 | 12.2 | 35.7 | 27.7 | 78.4 | 129.3 | 257.6 | 31 | 67.0 | 5.46 | 5.55 | -202.5 |
| Spirit's Wrath | 0 | 0.00 | 120.3 | 0.00 | 193.2 | 324.2 | 258.3 | 757.6 | 12 | 19.0 | 47.6 | 56.9 | -510.0 |
| Vicious Brambles | 0 | 0.00 | 163.7 | 155.1 | 0.00 | 522.9 | 350.5 | 816.5 | 74 | 110.0 | 6.95 | 13.6 | -980.3 |
| Lunar Beam | 0 | 1.00 | 276.1 | 78.8 | 0.00 | 424.3 | 0.00 | 1006.1 | 14 | 62.0 | 19.7 | 24.3 | -1233.1 |
| Moonfire | 1 | 2.00 | 551.7 | 542.3 | 1240.8 | 1662.8 | 4433.3 | 5854.0 | 343 | 398.0 | 18.2 | 20.2 | -1833.2 |
| Mangle | 9 | 12.0 | 616.9 | 850.1 | 0.00 | 2049.5 | 1276.0 | 3032.8 | 27 | 48.0 | 70.1 | 123.6 | -4039.4 |
| Thrash | 18 | 17.0 | 2192.6 | 2578.7 | 5791.9 | 7801.8 | 20.8k | 22.7k | 526 | 488.0 | 54.8 | 67.7 | -4244.8 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Thornclaw Gatherer | Backstab, Shuriken Storm x2 | 0.00 | 0.00 | 166.0 | 4 |
| -10 | ours | 3 Thornclaw Gatherer, 1 Curious Yearling | Backstab x3, Feint, Shuriken Storm | 0.00 | 0.00 | 256.7 | 5 |
| -5 | log | 2 Earthwhisper Tender | Backstab, Shuriken Storm x2, Backstab, Potion of Recklessness | 0.00 | 60.7 | 360.1 | 9 |
| -5 | ours | 1 Thornclaw Gatherer | Shuriken Storm, Crimson Vial | 0.00 | 2.33 | 138.6 | 7 |
| 0 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Goremaw's Bite, Shadow Dance, Shadow Blades, Voracious Heart of Ula'tek, Secret Technique x2, Kick, Shuriken Storm x2, Coup de Grace | 3568.4 | 3540.4 | 13.8k | 17 |
| 0 | ours | 3 Thornclaw Gatherer, 1 Spirit of Hunger | Backstab, Potion of Recklessness, Goremaw's Bite, Shadow Dance, Shadow Blades, Voracious Heart of Ula'tek, Secret Technique, Shuriken Storm, Stoneform | 721.8 | 3859.4 | 11.3k | 14 |
| 5 | log |  | Shuriken Storm x2, Feint, Black Powder, Shuriken Storm x2, Black Powder | 3120.9 | 2435.4 | 15.3k | 18 |
| 5 | ours | 4 Spirit of Hunger, 1 Starvation Effigy | Coup de Grace, Shuriken Storm, Black Powder, Eviscerate, Feint, Shuriken Storm, Shadow Dance | 1938.2 | 2285.6 | 8435.2 | 17 |
| 10 | log |  | Shuriken Storm x2, Black Powder, Shuriken Storm x2, Shadow Dance, Black Powder, Shuriken Storm x2 | 2087.1 | 2558.9 | 12.0k | 18 |
| 10 | ours | 3 Territorial Matriarch, 2 Spirit of Hunger | Black Powder, Shuriken Storm, Black Powder, Shiv, Coup de Grace | 1263.7 | 3853.2 | 13.2k | 17 |
| 15 | log | 2 Spirit of Hunger, 1 Territorial Matriarch | Coup de Grace, Shuriken Storm x2, Secret Technique x2, Black Powder, Shiv | 3781.7 | 4936.1 | 12.6k | 14 |
| 15 | ours | 5 Spirit of Hunger | Feint, Shuriken Storm, Black Powder, Shuriken Storm, Tricks of the Trade, Secret Technique, Shuriken Storm | 2157.0 | 3007.0 | 8834.4 | 14 |
| 20 | log |  | Black Powder x2, Shuriken Storm x2, Black Powder x2 | 577.8 | 1752.6 | 5341.2 | 13 |
| 20 | ours | 5 Spirit of Hunger | Black Powder x2, Shuriken Storm, Black Powder x2 | 463.0 | 1400.1 | 4022.7 | 13 |
| 25 | log |  | Shuriken Storm x2, Black Powder, Feint, Evasion, Black Powder, Shuriken Storm x2, Black Powder | 423.9 | 1034.7 | 3366.9 | 13 |
| 25 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Feint, Black Powder, Cloak of Shadows, Black Powder, Shiv, Kick, Black Powder | 333.2 | 816.8 | 2624.4 | 13 |
| 30 | log | 2 Territorial Matriarch | Black Powder, Shuriken Storm x2, Shadow Dance, Secret Technique x2, Shuriken Storm x2, Coup de Grace | 36.0 | 1676.5 | 6370.8 | 14 |
| 30 | ours | 4 Spirit of Hunger | Shuriken Storm, Shadow Dance, Coup de Grace, Shuriken Storm, Secret Technique | 1477.0 | 1420.0 | 5347.2 | 14 |
| 35 | log |  | Black Powder, Shuriken Storm x2, Black Powder x2, Shuriken Storm x2 | 0.00 | 1486.4 | 4336.2 | 12 |
| 35 | ours | 4 Spirit of Hunger | Shuriken Storm, Evasion, Crimson Vial, Black Powder, Shuriken Storm, Black Powder, Feint | 371.0 | 933.3 | 2929.8 | 14 |
| 40 | log | 1 Earthwhisper Tender | Black Powder x2, Shuriken Storm x2, Black Powder x2, Kick | 0.00 | 879.2 | 2802.4 | 12 |
| 40 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Black Powder x2, Shuriken Storm, Black Powder | 248.1 | 816.3 | 2155.1 | 13 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.6k | 6910.8 | 16.4k | 15.3k | 62.7k | 48.6k | - | - | - | - | 21.8k |
| Secret Technique | 4 | 2.00 | 1870.1 | 675.3 | 2713.9 | 1599.6 | 8409.2 | 5599.8 | 83 | 74.0 | 156.5 | 106.4 | 5118.4 |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1226.5 | 519.9 | 2360.5 | 1416.9 | 6870.4 | 4634.4 | 30 | 25.0 | 348.6 | 262.8 | 3886.3 |
| Shadow Blades | 1 | 1.00 | 1631.1 | 858.7 | 1822.7 | 1302.2 | 6578.6 | 4419.3 | 673 | 411.0 | 14.9 | 16.0 | 3452.2 |
| Black Powder | 13 | 11.0 | 899.0 | 675.2 | 2334.7 | 2109.1 | 9390.3 | 6890.3 | 185 | 149.0 | 68.2 | 64.9 | 2949.3 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 683.9 | 433.9 | 1790.2 | 1459.6 | 6731.1 | 4622.9 | 121 | 95.0 | 76.1 | 68.6 | 2688.8 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2510.6 | 0.00 | 0.00 | 1716.3 | 3992.2 | 3434.6 | 40 | 594.0 | 162.6 | 8.67 | 1351.9 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 362.7 | 297.6 | 1106.8 | 866.7 | 3877.1 | 2909.2 | 186 | 149.0 | 28.7 | 27.3 | 1273.0 |
| Nimble Flurry | 0 | 0.00 | 139.0 | 72.6 | 2127.0 | 2434.6 | 8896.6 | 7709.7 | 926 | 764.0 | 12.1 | 13.4 | 945.8 |
| Rune of Critical Mass | 0 | 0.00 | 30.2 | 0.00 | 70.9 | 0.00 | 333.2 | 0.00 | 44 | 0.00 | 9.87 | - | 434.3 |
| Shuriken Storm | 20 | 9.00 | 203.4 | 238.8 | 661.1 | 736.8 | 2582.6 | 2143.8 | 153 | 121.0 | 22.5 | 25.8 | 327.8 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1315.0 | 1083.4 | 0.00 | 0.00 | 0.00 | 0.00 | 12 | 12.0 | 109.6 | 90.3 | 231.7 |
| Goremaw's Bite | 1 | 1.00 | 308.7 | 0.00 | 0.00 | 212.5 | 439.1 | 377.8 | 37 | 38.0 | 20.2 | 15.5 | 157.5 |
| Auto Attack | 0 | 0.00 | 407.9 | 326.8 | 0.00 | 42.0 | 182.0 | 75.2 | 127 | 90.0 | 4.65 | 4.93 | 145.9 |
| Unseen Blade | 0 | 0.00 | 396.6 | 40.4 | 0.00 | 0.00 | 129.0 | 381.8 | 9 | 9.00 | 58.4 | 46.9 | 103.3 |
| Searing Lightwood | 0 | 0.00 | 13.9 | 0.00 | 0.00 | 0.00 | 43.9 | 0.00 | 6 | 0.00 | 9.63 | - | 57.8 |
| Breath of Corruption | 0 | 0.00 | 0.00 | 0.00 | 39.3 | 0.00 | 18.5 | 19.4 | 2 | 1.00 | 28.9 | 19.4 | 38.4 |
| Lashe Macabre | 0 | 0.00 | 262.4 | 85.6 | 233.0 | 0.00 | 307.4 | 687.5 | 13 | 12.0 | 61.8 | 64.4 | 29.7 |
| Instant Poison | 0 | 0.00 | 37.8 | 30.5 | 25.6 | 27.3 | 91.8 | 83.6 | 173 | 175.0 | 0.90 | 0.81 | 13.8 |
| Devour Morsel | 0 | 0.00 | 119.0 | 96.6 | 0.00 | 0.00 | 115.5 | 127.0 | 12 | 12.0 | 19.5 | 18.6 | 10.9 |
| Evasion | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Feint | 2 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 7.26 | 0.00 | 0.00 | 7.62 | 9.80 | 20 | 47.0 | 0.38 | 0.36 | -9.44 |
| Shiv | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 4.53 | 22.6 | 1 | 2.00 | 4.53 | 11.3 | -18.1 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 17.5 | 0.00 | 0.00 | 24.4 | 29.1 | 4 | 8.00 | 6.11 | 5.82 | -22.2 |
| Backstab | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 26.4 | 0 | 1.00 | - | 26.4 | -26.4 |
| Eviscerate | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 98.1 | 0 | 1.00 | - | 98.1 | -98.1 |
| Eviscerate (Shadowed Finishers) | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 102.1 | 0 | 1.00 | - | 102.1 | -102.1 |
| Void Eruption | 0 | 0.00 | 24.9 | 44.7 | 76.2 | 134.3 | 262.8 | 398.0 | 59 | 90.0 | 6.17 | 6.41 | -213.2 |
| Acidbrood Scourge | 0 | 0.00 | 7.66 | 23.3 | 33.4 | 75.9 | 103.7 | 273.8 | 17 | 44.0 | 8.52 | 8.48 | -228.2 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 580.6 | 843.2 | 0.00 | 0.00 | 0.00 | 0.00 | 2 | 2.00 | 290.3 | 421.6 | -262.6 |
| Lingering Shadow | 0 | 0.00 | 564.9 | 539.5 | 957.4 | 1142.5 | 3272.0 | 3547.9 | 441 | 428.0 | 10.9 | 12.2 | -435.6 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Riptide, Unleash Life | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  | Chain Heal, Stormstream Totem, Soulcoiler Ritual Vessel | 0.00 | 0.00 | 63.4 | 4 |
| -5 | log |  | Riptide, Healing Stream Totem, Chain Heal, Surging Totem | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  | Riptide x2 | 0.00 | 0.00 | 145.9 | 5 |
| 0 | log |  | Liquid Luster, Bloodlust, Nature's Swiftness, Healing Wave, Riptide, Chain Heal | 58.9 | 59.6 | 278.3 | 13 |
| 0 | ours | 1 Keen-Eyed Striker | Liquid Luster, Nature's Swiftness, Surging Totem, Bloodlust, Lightning Bolt, Stormstream Totem, Healing Stream Totem | 22.9 | 163.8 | 291.8 | 14 |
| 5 | log |  | Healing Wave, Totemic Projection, Soulcoiler Ritual Vessel | 17.5 | 54.2 | 384.2 | 14 |
| 5 | ours |  | Riptide, Chain Heal, Unleash Life, Chain Heal, Healing Tide Totem | 0.00 | 136.6 | 553.0 | 12 |
| 10 | log |  | Chain Heal x2, Riptide, Purify Spirit, Stormstream Totem, Chain Heal | 79.6 | 207.8 | 643.9 | 18 |
| 10 | ours |  | Healing Stream Totem, Riptide, Chain Heal, Purify Spirit | 35.2 | 164.0 | 471.1 | 13 |
| 15 | log | 1 Earthwhisper Tender | Riptide, Totemic Projection, Chain Lightning | 91.8 | 165.4 | 839.1 | 14 |
| 15 | ours |  | Healing Wave, Totemic Projection, Chain Heal, Riptide | 17.9 | 130.4 | 350.1 | 12 |
| 20 | log | 2 Earthwhisper Tender | Chain Lightning x2, Riptide, Healing Wave, Purify Spirit | 257.1 | 92.0 | 534.1 | 10 |
| 20 | ours |  | Chain Heal, Healing Stream Totem, Purify Spirit, Riptide | 19.1 | 38.6 | 383.1 | 10 |
| 25 | log |  | Healing Stream Totem, Chain Heal, Surging Totem, Healing Stream Totem, Chain Heal, Unleash Life | 0.00 | 0.00 | 369.2 | 6 |
| 25 | ours |  | Healing Surge, Healing Wave, Surging Totem, Unleash Life, Healing Wave, Riptide | 66.4 | 52.8 | 435.5 | 13 |
| 30 | log |  | Riptide, Chain Heal, Riptide, Totemic Projection | 0.00 | 137.2 | 293.0 | 12 |
| 30 | ours |  | Concentrated Silvermoon Health Potion, Purify Spirit, Chain Heal, Healing Wave, Healing Surge, Healing Wave | 68.5 | 187.7 | 474.6 | 14 |
| 35 | log |  | Blood Fury, Healing Tide Totem, Chain Heal x2, Riptide | 0.00 | 172.0 | 247.7 | 10 |
| 35 | ours |  | Riptide, Healing Wave, Healing Surge, Healing Wave, Spirit Link Totem | 0.00 | 138.9 | 279.1 | 12 |
| 40 | log | 2 Thornclaw Gatherer | Chain Lightning x2, Riptide | 0.00 | 126.0 | 683.9 | 10 |
| 40 | ours |  | Healing Stream Totem, Healing Wave, Healing Surge, Riptide, Blood Fury, Healing Wave, Healing Surge | 0.00 | 63.1 | 253.0 | 10 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 504.9 | 194.4 | 578.9 | 718.9 | 3048.7 | 2565.0 | - | - | - | - | 654.2 |
| Chain Lightning | 3 | 0.00 | 183.3 | 0.00 | 0.00 | 0.00 | 424.3 | 0.00 | 9 | 0.00 | 67.5 | - | 607.6 |
| Void Eruption | 0 | 0.00 | 12.3 | 11.8 | 35.8 | 23.8 | 181.7 | 109.8 | 40 | 27.0 | 5.75 | 5.38 | 84.5 |
| Acid Rain | 0 | 0.00 | 309.3 | 182.6 | 543.1 | 621.0 | 2442.7 | 2455.2 | 131 | 126.0 | 25.2 | 25.9 | 36.2 |
| Healing Wave | 3 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 6 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soulcoiler Ritual Vessel | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Bloodlust | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 2 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Nature's Swiftness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 5 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Lightning Bolt | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 74.1 | 0.00 | 0.00 | 0 | 1.00 | - | 74.1 | -74.1 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Liquid Luster | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 4 Thornclaw Gatherer | Execute, Battle Stance, Overpower, Execute, Cleave | 0.00 | 0.00 | 1406.5 | 4 |
| -5 | log | 1 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Keen-Eyed Striker | Overpower, Cleave, Overpower x2 | 0.00 | 341.6 | 590.8 | 4 |
| -5 | ours |  | Defensive Stance, Rallying Cry, Battle Stance | 0.00 | 0.00 | 127.4 | 4 |
| 0 | log | 1 Keen-Eyed Striker, 1 Earthwhisper Tender | Mortal Strike, Cleave, Pummel | 522.8 | 207.5 | 732.1 | 15 |
| 0 | ours | 1 Thornclaw Gatherer, 1 Territorial Matriarch, 1 Spirit of Hunger | Liquid Luster, Cleave, Execute x2 | 205.8 | 267.5 | 1818.3 | 16 |
| 5 | log | 3 Spirit of Hunger | Execute, Colossus Smash, Avatar, Execute, Cleave, Spell Reflection, Bladestorm, Mortal Strike | 1513.8 | 1288.1 | 5990.4 | 18 |
| 5 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Cleave, Colossus Smash, Avatar, Execute, Die by the Sword, Execute, Bladestorm, Pummel, Defensive Stance, Spell Reflection | 980.6 | 1815.8 | 5778.2 | 17 |
| 10 | log | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Mortal Strike x3, Cleave, Overpower | 1400.2 | 1631.2 | 6631.8 | 18 |
| 10 | ours | 3 Territorial Matriarch | Cleave, Battle Stance, Execute x2 | 368.9 | 2434.5 | 7443.1 | 17 |
| 15 | log | 2 Thornclaw Gatherer, 1 Territorial Matriarch | Cleave, Execute, Overpower, Sweeping Strikes, Cleave, Mortal Strike | 868.6 | 1486.1 | 7201.1 | 14 |
| 15 | ours | 5 Territorial Matriarch, 1 Spirit of Hunger | Cleave, Overpower x2, Cleave, Mortal Strike, Sweeping Strikes, Slam | 911.4 | 1378.5 | 4838.2 | 14 |
| 20 | log | 4 Spirit of Hunger | Execute, Cleave, Overpower, Execute, Cleave, Execute | 2142.6 | 1168.3 | 6325.9 | 13 |
| 20 | ours | 5 Spirit of Hunger | Cleave, Execute, Mortal Strike, Cleave, Slam | 1392.8 | 1764.2 | 2872.1 | 13 |
| 25 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Pummel, Mortal Strike, Cleave, Execute, Overpower, Execute | 1368.3 | 981.4 | 2563.0 | 13 |
| 25 | ours | 4 Spirit of Hunger, 1 Earthwhisper Tender | Slam, Execute, Cleave, Bladestorm, Storm Bolt | 1615.3 | 1674.1 | 5337.3 | 13 |
| 30 | log | 2 Earthwhisper Tender | Cleave, Die by the Sword, Overpower, Cleave, Overpower | 278.1 | 928.0 | 3344.9 | 14 |
| 30 | ours | 5 Spirit of Hunger | Execute, Cleave, Overpower x2, Cleave | 1672.9 | 1856.7 | 5357.0 | 14 |
| 35 | log | 3 Earthwhisper Tender | Mortal Strike, Colossus Smash, Execute, Cleave, Bladestorm, Mortal Strike | 0.00 | 1236.3 | 4358.1 | 12 |
| 35 | ours | 6 Spirit of Hunger | Defensive Stance, Spell Reflection, Overpower, Pummel, Mortal Strike, Colossus Smash, Execute, Cleave, Battle Stance, Execute | 1379.2 | 1396.7 | 3083.2 | 14 |
| 40 | log | 7 Earthwhisper Tender | Mortal Strike x4, Execute, Cleave, Pummel, Overpower | 0.00 | 1513.4 | 6361.1 | 12 |
| 40 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Overpower, Cleave, Overpower, Mortal Strike, Bladestorm | 1576.7 | 1680.9 | 3803.6 | 13 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 8094.3 | 5654.6 | 7119.4 | 9649.9 | 30.9k | 28.9k | - | - | - | - | 1843.4 |
| Cleave | 9 | 8.00 | 455.8 | 404.5 | 1328.0 | 1212.8 | 4956.5 | 2950.0 | 121 | 86.0 | 55.7 | 53.1 | 2173.1 |
| Dreadnaught | 0 | 0.00 | 154.9 | 88.8 | 759.4 | 300.0 | 2619.4 | 998.1 | 92 | 44.0 | 38.4 | 31.5 | 2146.7 |
| Slayer's Strike | 0 | 0.00 | 1258.7 | 359.0 | 0.00 | 0.00 | 540.3 | 474.4 | 11 | 9.00 | 163.5 | 92.6 | 965.6 |
| Heroic Strike | 0 | 0.00 | 671.6 | 282.9 | 0.00 | 625.3 | 1386.9 | 208.4 | 10 | 6.00 | 205.8 | 186.1 | 941.9 |
| Overpower | 4 | 2.00 | 323.9 | 58.9 | 380.2 | 0.00 | 248.0 | 478.3 | 8 | 4.00 | 119.0 | 134.3 | 415.0 |
| Spell Reflection | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 318.6 | 0.00 | 1 | 0.00 | 318.6 | - | 318.6 |
| Concussive Slam | 0 | 0.00 | 88.7 | 49.1 | 444.4 | 410.6 | 1473.3 | 1322.5 | 116 | 125.0 | 17.3 | 14.3 | 224.3 |
| Execute | 8 | 8.00 | 1453.4 | 567.2 | 140.8 | 707.1 | 1715.0 | 1817.7 | 16 | 16.0 | 206.8 | 193.2 | 217.2 |
| Acidbrood Scourge | 0 | 0.00 | 63.6 | 29.2 | 101.3 | 89.2 | 374.6 | 310.9 | 52 | 41.0 | 10.4 | 10.5 | 110.2 |
| Rend | 0 | 0.00 | 145.8 | 111.8 | 332.3 | 362.3 | 1236.6 | 1159.1 | 201 | 197.0 | 8.53 | 8.29 | 81.5 |
| Colossus Smash | 1 | 1.00 | 15.5 | 34.6 | 84.2 | 79.4 | 277.1 | 228.5 | 17 | 12.0 | 22.2 | 28.5 | 34.3 |
| Rune of Lingering | 0 | 0.00 | 3.00 | 0.00 | 0.00 | 0.00 | 6.43 | 7.23 | 25 | 20.0 | 0.38 | 0.36 | 2.20 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.00 | 0.00 | 0.00 | 0.00 | 12.1 | 17.4 | 3 | 3.00 | 6.04 | 5.79 | 0.74 |
| Pummel | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1.22 | 0 | 1.00 | - | 1.22 | -1.22 |
| Storm Bolt | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 2.28 | 0 | 1.00 | - | 2.28 | -2.28 |
| Venomfang | 0 | 0.00 | 0.00 | 27.7 | 1.16 | 11.3 | 89.7 | 82.4 | 34 | 56.0 | 2.67 | 2.17 | -30.6 |
| Auto Attack | 0 | 0.00 | 480.9 | 528.7 | 19.2 | 0.00 | 237.9 | 276.5 | 17 | 19.0 | 43.4 | 42.4 | -67.1 |
| Venomfang Burst | 0 | 0.00 | 35.6 | 46.5 | 83.2 | 145.7 | 318.6 | 406.7 | 80 | 106.0 | 5.47 | 5.65 | -161.6 |
| Void Eruption | 0 | 0.00 | 36.2 | 51.5 | 78.2 | 155.4 | 345.6 | 513.1 | 61 | 94.0 | 7.54 | 7.66 | -260.0 |
| Rotten Supplies | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 318.8 | 0 | 1.00 | - | 318.8 | -318.8 |
| Mortal Strike | 7 | 2.00 | 1016.9 | 734.8 | 97.3 | 210.8 | 488.0 | 978.2 | 10 | 12.0 | 160.2 | 160.3 | -321.6 |
| Perfected Guillotine | 0 | 0.00 | 0.00 | 203.1 | 0.00 | 69.2 | 533.7 | 746.3 | 4 | 8.00 | 133.4 | 127.3 | -485.0 |
| Deep Wounds | 0 | 0.00 | 442.2 | 276.1 | 42.2 | 282.9 | 401.8 | 813.3 | 93 | 163.0 | 9.53 | 8.42 | -486.2 |
| Slam | 0 | 3.00 | 270.5 | 473.7 | 0.00 | 157.8 | 549.5 | 734.4 | 8 | 16.0 | 102.5 | 85.4 | -545.9 |
| Reap the Storm | 0 | 0.00 | 778.8 | 697.0 | 1924.8 | 2818.2 | 7360.6 | 7581.2 | 112 | 117.0 | 89.9 | 94.8 | -1032.4 |
| Bladestorm | 1 | 2.00 | 392.2 | 629.6 | 1302.6 | 2011.8 | 5360.4 | 6489.3 | 156 | 251.0 | 45.2 | 36.4 | -2075.5 |


