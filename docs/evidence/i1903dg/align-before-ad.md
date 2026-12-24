# mplus-compare: CX2H3BzaRfc6gykG#6 against lq31

Command: `mplus-compare align --ref 26976463 --ours /home/accoleon/.claude-personal/jobs/25936b7b/tmp/lq31.sqlite --party ad --on 245855 --watch 241816 --window 0-150 --span 45 --out /home/accoleon/.claude-personal/jobs/25936b7b/tmp/al/ad --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --json`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 150 s of the key, pets with their owner
- source: abilities: seconds 0 to 32, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Keen-Eyed Striker | log | 32.3 | -3.89 | 69.6 | 73.5 | 24.4k |
| Keen-Eyed Striker | log | 34.7 | -1.50 | 70.2 | 71.7 | 24.4k |
| Keen-Eyed Striker | log | 38.1 | 1.93 | 77.1 | 75.2 | 24.4k |
| Spirit of Hunger | log | 36.2 | 0.00 | 31.8 | 31.8 | 41.5k |
| Keen-Eyed Striker | lq31 run 4 ad | 27.0 | -5.19 | 84.0 | 89.2 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 ad | 32.2 | 0.00 | 86.8 | 86.8 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 ad | 32.5 | 0.34 | 82.0 | 81.7 | 24.5k |
| Spirit of Hunger | lq31 run 4 ad | 32.2 | 0.00 | 62.6 | 62.6 | 42.4k |

### DemonHunter-Havoc: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 2 Thornclaw Gatherer, 2 Earthwhisper Tender | Glide, Fel Rush, Chaos Strike, Shattered Souls, Chaos Strike, Felblade x2, Immolation Aura | 0.00 | 0.00 | 198.0 | 3 |
| -10 | ours | 4 Earthwhisper Tender | Felblade, Blade Dance, Chaos Strike x2 | 0.00 | 0.00 | 1435.0 | 5 |
| -5 | log | 5 Thornclaw Gatherer, 4 Earthwhisper Tender | Chaos Strike x2, Throw Glaive x2, Blade Dance, Disrupt, Throw Glaive x3, Chaos Strike | 0.00 | 73.7 | 473.5 | 5 |
| -5 | ours | 1 Earthwhisper Tender | Disrupt, Chaos Strike | 0.00 | 0.00 | 366.9 | 5 |
| 0 | log | 5 Spirit of Hunger | Shattered Souls, Chaos Strike x2, The Hunt x2, Reaver's Glaive | 561.0 | 29.0 | 326.2 | 17 |
| 0 | ours | 3 Thornclaw Gatherer, 1 Spirit of Hunger | Blade Dance, Felblade, Immolation Aura, Throw Glaive, Chaos Strike | 7.92 | 8.80 | 1290.8 | 9 |
| 5 | log | 4 Curious Yearling, 3 Spirit of Hunger | Shattered Souls, Potion of Recklessness, Eye Beam, Felblade x2, Annihilation, Essence Break, Shattered Souls, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive x2 | 1846.5 | 1858.2 | 10.6k | 18 |
| 5 | ours | 1 Earthwhisper Tender | Blur, Potion of Recklessness, Eye Beam, Essence Break, Shadowmeld, Death Sweep | 656.7 | 1753.5 | 4699.2 | 15 |
| 10 | log | 3 Thornclaw Gatherer, 3 Earthwhisper Tender, 2 Territorial Matriarch | Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive, Shattered Souls, Throw Glaive, Metamorphosis, Throw Glaive x2, Eye Beam, Death Sweep, Throw Glaive x5, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive, Immolation Aura | 4559.1 | 1804.2 | 8265.8 | 18 |
| 10 | ours | 2 Thornclaw Gatherer, 2 Starvation Effigy | Death Sweep, Annihilation, Felblade, Metamorphosis, Reaver's Glaive, Annihilation | 265.0 | 739.7 | 4990.9 | 15 |
| 15 | log | 7 Spirit of Hunger, 5 Thornclaw Gatherer, 2 Keen-Eyed Striker | Throw Glaive x2, Annihilation, Reaver's Glaive, Shattered Souls, Annihilation x2, Vengeful Retreat, Felblade x2, Shattered Souls, Throw Glaive x2, Death Sweep, Throw Glaive x2, Annihilation, Throw Glaive | 3251.3 | 653.9 | 2536.8 | 14 |
| 15 | ours | 5 Spirit of Hunger | Eye Beam, Death Sweep x2, Annihilation, Disrupt, Annihilation x3 | 1061.6 | 1462.2 | 4658.4 | 13 |
| 20 | log | 5 Spirit of Hunger, 3 Thornclaw Gatherer, 2 Keen-Eyed Striker | Shattered Souls, Annihilation, Shattered Souls, Disrupt, Annihilation, Shattered Souls, Annihilation x2, Shattered Souls, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Shattered Souls, Throw Glaive, Annihilation, Throw Glaive x2 | 2082.1 | 413.1 | 1942.1 | 13 |
| 20 | ours | 4 Spirit of Hunger | Annihilation, Death Sweep, Felblade, Annihilation x2, Immolation Aura | 892.5 | 701.2 | 1399.4 | 12 |
| 25 | log | 4 Spirit of Hunger, 2 Keen-Eyed Striker, 1 Territorial Matriarch | Annihilation, Shattered Souls, Annihilation x2, Shattered Souls, Reaver's Glaive, Shattered Souls, Annihilation, Throw Glaive x2, Death Sweep, Shattered Souls | 905.2 | 599.7 | 2962.7 | 13 |
| 25 | ours | 3 Territorial Matriarch, 2 Spirit of Hunger | Annihilation x2, Death Sweep, Annihilation, Felblade, Annihilation | 533.6 | 492.0 | 1809.7 | 12 |
| 30 | log | 5 Thornclaw Gatherer, 2 Spirit of Hunger, 2 Territorial Matriarch | Throw Glaive, Annihilation, Shattered Souls, Annihilation x3, Shattered Souls, Felblade x2, Shattered Souls, Annihilation, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep | 619.3 | 333.4 | 2653.6 | 13 |
| 30 | ours | 3 Spirit of Hunger | Darkness, Annihilation, Death Sweep, Annihilation x2 | 654.4 | 291.6 | 948.6 | 12 |
| 35 | log | 5 Territorial Matriarch, 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Throw Glaive, Immolation Aura, Throw Glaive x2, Annihilation, Disrupt, Annihilation, Shattered Souls, Reaver's Glaive, Blur, Eye Beam, Annihilation | 0.00 | 496.8 | 3479.8 | 12 |
| 35 | ours | 2 Starvation Effigy, 1 Spirit of Hunger, 1 Territorial Matriarch | Felblade, Annihilation, Death Sweep, Disrupt, Annihilation x2 | 155.0 | 244.7 | 1417.3 | 15 |
| 40 | log | 4 Territorial Matriarch, 3 Earthwhisper Tender, 3 Keen-Eyed Striker | Annihilation, Vengeful Retreat, Essence Break, Shattered Souls, Felblade x2, Throw Glaive x2, Death Sweep, Throw Glaive x2, Reaver's Glaive, Throw Glaive, Death Sweep, Shattered Souls, Throw Glaive, Annihilation, Throw Glaive, Shattered Souls, Throw Glaive | 0.00 | 1779.7 | 7619.2 | 12 |
| 40 | ours | 3 Spirit of Hunger, 1 Starvation Effigy | Immolation Aura, Annihilation, Reaver's Glaive, Annihilation, Eye Beam | 516.3 | 174.0 | 1140.6 | 15 |

### DemonHunter-Havoc: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.8k | 3617.2 | 5627.0 | 5201.4 | 28.5k | 19.0k | - | - | - | - | 20.1k |
| Wounded Quarry | 0 | 0.00 | 5864.8 | 0.00 | 0.00 | 0.00 | 1476.9 | 1079.8 | 20 | 9.00 | 367.1 | 120.0 | 6261.8 |
| Essence Break | 1 | 1.00 | 532.5 | 490.8 | 1589.7 | 1304.1 | 6805.7 | 3383.3 | 83 | 33.0 | 107.6 | 156.9 | 3749.7 |
| Fury of the Aldrachi | 0 | 0.00 | 396.8 | 138.0 | 1075.3 | 427.4 | 3868.9 | 1331.8 | 528 | 156.0 | 10.1 | 12.2 | 3443.8 |
| The Hunt | 2 | 0.00 | 652.2 | 0.00 | 0.00 | 0.00 | 2725.2 | 0.00 | 56 | 0.00 | 60.3 | - | 3377.3 |
| Eye Beam | 2 | 2.00 | 481.8 | 289.0 | 819.4 | 848.9 | 3449.8 | 2297.5 | 371 | 284.0 | 12.8 | 12.1 | 1315.6 |
| Preemptive Strike | 0 | 0.00 | 90.8 | 0.00 | 235.3 | 0.00 | 830.2 | 0.00 | 529 | 0.00 | 2.19 | - | 1156.3 |
| Soulscar | 0 | 0.00 | 463.2 | 232.3 | 113.4 | 245.7 | 1807.9 | 999.7 | 132 | 96.0 | 18.1 | 15.4 | 906.8 |
| Reaver's Glaive | 7 | 1.00 | 354.8 | 0.00 | 0.00 | 0.00 | 676.3 | 486.6 | 12 | 4.00 | 85.9 | 121.7 | 544.4 |
| Trail of Ruin | 0 | 0.00 | 202.4 | 151.9 | 499.2 | 415.4 | 1647.0 | 1263.5 | 103 | 81.0 | 22.8 | 22.6 | 517.8 |
| Acidbrood Scourge | 0 | 0.00 | 81.3 | 41.6 | 170.1 | 82.5 | 505.7 | 243.9 | 52 | 23.0 | 14.6 | 16.0 | 389.2 |
| Rune of Critical Mass | 0 | 0.00 | 22.1 | 0.00 | 66.3 | 0.00 | 171.2 | 0.00 | 13 | 0.00 | 20.0 | - | 259.6 |
| Metamorphosis | 1 | 1.00 | 15.9 | 0.00 | 34.3 | 0.00 | 185.3 | 0.00 | 18 | 0.00 | 13.1 | - | 235.5 |
| Warblade's Hunger | 0 | 0.00 | 177.5 | 45.2 | 0.00 | 0.00 | 5.70 | 61.6 | 12 | 5.00 | 15.3 | 21.4 | 76.4 |
| Vengeful Retreat | 1 | 0.00 | 2.25 | 0.00 | 5.78 | 0.00 | 15.3 | 0.00 | 13 | 0.00 | 1.79 | - | 23.3 |
| Chaos Strike | 2 | 1.00 | 51.0 | 0.00 | 0.00 | 0.00 | 0.00 | 48.3 | 4 | 2.00 | 12.8 | 24.1 | 2.73 |
| Shattered Souls | 16 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Disrupt | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 3.02 | 0.00 | 6.43 | 9.47 | 10.9 | 24 | 54.0 | 0.39 | 0.38 | -10.9 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 6.05 | 0.00 | 18.1 | 19.0 | 18.0 | 3 | 7.00 | 6.32 | 6.02 | -23.2 |
| Felblade | 4 | 4.00 | 33.4 | 24.9 | 0.00 | 0.00 | 0.00 | 59.4 | 2 | 4.00 | 16.7 | 21.1 | -50.9 |
| Demon Blades | 0 | 0.00 | 270.1 | 150.5 | 0.00 | 0.00 | 17.4 | 188.1 | 40 | 41.0 | 7.19 | 8.26 | -51.2 |
| Venomfang | 0 | 0.00 | 91.5 | 48.7 | 34.3 | 36.2 | 56.9 | 170.4 | 52 | 69.0 | 3.51 | 3.70 | -72.6 |
| Death Sweep | 7 | 6.00 | 1963.9 | 201.2 | 519.5 | 641.4 | 1943.6 | 3681.9 | 426 | 308.0 | 10.4 | 14.7 | -97.5 |
| Auto Attack | 0 | 0.00 | 600.6 | 347.1 | 0.00 | 0.00 | 18.9 | 373.0 | 46 | 41.0 | 13.5 | 17.6 | -100.6 |
| Immolation Aura | 1 | 2.00 | 38.3 | 34.9 | 66.1 | 113.2 | 233.3 | 307.7 | 197 | 194.0 | 1.71 | 2.35 | -118.1 |
| Void Eruption | 0 | 0.00 | 40.1 | 64.0 | 114.3 | 179.9 | 445.9 | 501.7 | 61 | 52.0 | 9.84 | 14.3 | -145.3 |
| Throw Glaive | 32 | 1.00 | 11.8 | 178.9 | 76.4 | 179.9 | 500.1 | 392.3 | 117 | 162.0 | 5.03 | 4.64 | -162.7 |
| Annihilation | 16 | 14.0 | 1055.1 | 998.9 | 0.00 | 0.00 | 108.8 | 422.3 | 31 | 28.0 | 37.5 | 50.8 | -257.3 |
| Venomfang Burst | 0 | 0.00 | 67.0 | 113.6 | 207.6 | 325.8 | 805.1 | 938.5 | 152 | 145.0 | 7.10 | 9.50 | -298.1 |
| Blade Dance | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 337.9 | 0 | 16.0 | - | 21.1 | -337.9 |
| Perfected Guillotine | 0 | 0.00 | 263.7 | 56.6 | 0.00 | 376.5 | 139.2 | 366.0 | 4 | 8.00 | 100.7 | 99.9 | -396.2 |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 3 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Territorial Matriarch | Moonfire x2, Skull Bash x2, Thrash, Ironfur, Moonfire | 0.00 | 0.00 | 392.5 | 7 |
| -10 | ours | 2 Thornclaw Gatherer, 1 Keen-Eyed Striker | Thrash, Moonfire, Ironfur, Swipe | 0.00 | 4.52 | 541.2 | 11 |
| -5 | log | 3 Spirit of Hunger, 2 Keen-Eyed Striker, 1 Territorial Matriarch | Moonfire, Mangle, Barkskin, Ironfur, Thrash, Moonfire, Lunar Beam x2, Growl | 0.00 | 180.0 | 393.0 | 11 |
| -5 | ours | 2 Curious Yearling, 1 Thornclaw Gatherer, 1 Keen-Eyed Striker | Swipe, Thrash, Ironfur, Moonfire, Barkskin, Growl | 0.00 | 156.0 | 477.8 | 14 |
| 0 | log | 1 Curious Yearling | Ironfur, Moonfire, Thrash, Incarnation: Guardian of Ursoc, Liquid Luster, Voracious Heart of Ula'tek, Wild Guardian, Ironfur, Thrash, Frenzied Regeneration, Thrash, Ironfur | 413.0 | 707.5 | 3119.2 | 18 |
| 0 | ours | 2 Spirit of Hunger, 1 Curious Yearling, 1 Earthwhisper Tender | Ironfur, Thrash, Moonfire, Incarnation: Guardian of Ursoc, Wild Guardian, Lunar Beam, Liquid Luster, Voracious Heart of Ula'tek, Maul, Thrash | 300.0 | 791.7 | 1759.2 | 17 |
| 5 | log | 2 Spirit of Hunger, 2 Starvation Effigy | Mangle, Maul, Thrash, Mangle, Ironfur x2, Thrash, Ironfur, Mangle | 723.5 | 1716.1 | 6270.2 | 18 |
| 5 | ours | 3 Spirit of Hunger, 2 Curious Yearling, 1 Thornclaw Gatherer | Ironfur, Mangle, Ironfur, Moonfire, Ironfur, Thrash, Mangle, Ironfur, Thrash, Mangle, Ironfur | 1115.4 | 2210.1 | 5930.7 | 18 |
| 10 | log | 2 Spirit of Hunger, 2 Earthwhisper Tender | Ironfur, Thrash, Mangle, Ironfur x2, Thrash, Mangle, Ironfur x2, Thrash, Skull Bash x2, Frenzied Regeneration | 925.6 | 1591.8 | 7514.2 | 18 |
| 10 | ours | 4 Curious Yearling, 2 Thornclaw Gatherer | Ironfur, Moonfire, Thrash, Skull Bash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash | 640.7 | 1980.4 | 7295.7 | 18 |
| 15 | log | 2 Spirit of Hunger | Ironfur, Thrash, Mangle, Maul, Ironfur, Thrash, Frenzied Regeneration, Ironfur, Thrash | 660.6 | 1161.8 | 3926.2 | 14 |
| 15 | ours | 5 Spirit of Hunger | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Soothe, Thrash, Ironfur, Mangle | 884.9 | 2595.0 | 4765.7 | 15 |
| 20 | log | 3 Territorial Matriarch | Mangle, Soothe, Ironfur, Thrash, Ironfur, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur | 386.5 | 762.2 | 3521.8 | 13 |
| 20 | ours | 5 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur | 1156.9 | 2365.8 | 5168.5 | 12 |
| 25 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 353.4 | 842.4 | 3137.9 | 13 |
| 25 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Mangle, Ironfur, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Soothe, Thrash, Ironfur, Mangle | 888.9 | 2666.2 | 3579.8 | 12 |
| 30 | log | 3 Territorial Matriarch | Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 271.6 | 1639.6 | 5273.2 | 14 |
| 30 | ours | 3 Spirit of Hunger, 2 Territorial Matriarch | Ironfur, Thrash, Mangle, Ironfur, Thrash, Frenzied Regeneration, Barkskin, Ironfur, Thrash, Ironfur, Mangle | 780.5 | 1959.1 | 3792.7 | 13 |
| 35 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch, 1 Thornclaw Gatherer | Ironfur, Thrash, Barkskin, Mangle, Skull Bash x2, Ironfur x2, Thrash, Frenzied Regeneration, Ironfur, Mangle, Ironfur | 0.00 | 916.6 | 3124.9 | 12 |
| 35 | ours | 3 Spirit of Hunger, 1 Starvation Effigy | Thrash, Ironfur x2, Moonfire, Frenzied Regeneration, Remove Corruption, Thrash, Ironfur, Mangle | 436.4 | 1079.3 | 2521.5 | 15 |
| 40 | log | 5 Thornclaw Gatherer | Lunar Beam x2, Ironfur, Thrash, Mangle, Ironfur, Moonfire, Ironfur, Moonfire | 0.00 | 580.1 | 2076.2 | 12 |
| 40 | ours | 4 Spirit of Hunger, 1 Curious Yearling | Ironfur, Thrash, Moonfire, Ironfur, Moonfire, Lunar Beam, Ironfur, Thrash | 363.9 | 813.3 | 2359.7 | 15 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 3734.1 | 5263.9 | 7484.2 | 13.6k | 29.7k | 29.8k | - | - | - | - | -7702.7 |
| Thrash | 17 | 15.0 | 1874.0 | 2330.4 | 5486.5 | 6168.0 | 20.1k | 17.6k | 533 | 445.0 | 51.5 | 58.6 | 1388.8 |
| Acidbrood Scourge | 0 | 0.00 | 15.1 | 21.2 | 61.7 | 63.5 | 202.0 | 109.5 | 40 | 23.0 | 6.97 | 8.44 | 84.7 |
| Void Eruption | 0 | 0.00 | 17.2 | 28.6 | 60.5 | 64.4 | 253.3 | 189.0 | 68 | 47.0 | 4.87 | 6.00 | 49.0 |
| Maul | 2 | 1.00 | 50.9 | 62.7 | 0.00 | 0.00 | 54.5 | 0.00 | 2 | 1.00 | 52.7 | 62.7 | 42.6 |
| Rampant Thorn | 0 | 0.00 | 97.2 | 92.5 | 160.3 | 279.5 | 1036.9 | 899.1 | 327 | 286.0 | 3.96 | 4.44 | 23.4 |
| Starsurge | 0 | 0.00 | 0.00 | 0.00 | 45.7 | 75.5 | 251.8 | 219.2 | 8 | 7.00 | 37.2 | 42.1 | 2.70 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 24 | 23.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Frenzied Regeneration | 4 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Devour Morsel | 0 | 0.00 | 22.1 | 49.8 | 0.00 | 0.00 | 128.0 | 106.8 | 9 | 11.0 | 16.7 | 14.2 | -6.47 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 3.14 | 4.79 | 5.44 | 7.23 | 12.4 | 30 | 54.0 | 0.40 | 0.39 | -8.93 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 6.10 | 12.8 | 12.4 | 12.9 | 24.6 | 4 | 7.00 | 6.41 | 6.16 | -17.5 |
| Spirit's Wrath | 0 | 0.00 | 352.9 | 137.9 | 72.6 | 265.9 | 602.0 | 681.1 | 19 | 15.0 | 54.1 | 72.3 | -57.4 |
| Auto Attack | 0 | 0.00 | 131.8 | 259.0 | 0.00 | 6.63 | 156.9 | 136.1 | 21 | 25.0 | 13.7 | 16.1 | -113.1 |
| Lunar Beam | 0 | 1.00 | 285.0 | 229.5 | 111.0 | 577.0 | 655.2 | 1009.2 | 60 | 66.0 | 17.5 | 27.5 | -764.6 |
| Vicious Brambles | 0 | 0.00 | 135.4 | 266.2 | 117.3 | 755.4 | 348.7 | 590.5 | 80 | 101.0 | 7.52 | 16.0 | -1010.6 |
| Moonfire | 1 | 3.00 | 422.6 | 677.1 | 1081.5 | 1836.9 | 4076.0 | 6041.1 | 361 | 410.0 | 15.5 | 20.9 | -2975.0 |
| Mangle | 12 | 14.0 | 329.8 | 1099.8 | 269.6 | 3479.4 | 1849.3 | 2209.7 | 36 | 56.0 | 68.0 | 121.2 | -4340.2 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Warding Incense, 1 Earthwhisper Tender | Burn Incense, Tricks of the Trade, Shuriken Storm x4, Shadowstep, Shuriken Storm x2 | 0.00 | 0.00 | 426.3 | 4 |
| -10 | ours | 1 Thornclaw Gatherer, 1 Curious Yearling | Shuriken Storm x2 | 0.00 | 0.00 | 285.8 | 8 |
| -5 | log | 1 Thornclaw Gatherer | Shuriken Storm x2, Backstab | 0.00 | 16.1 | 114.7 | 4 |
| -5 | ours | 1 Curious Yearling, 1 Earthwhisper Tender | Shuriken Storm x2 | 0.00 | 0.00 | 283.2 | 8 |
| 0 | log | 4 Spirit of Hunger | Goremaw's Bite, Light's Potential, Shadow Dance, Secret Technique, Shadow Blades, Voracious Heart of Ula'tek, Secret Technique, Shiv, Coup de Grace | 2599.2 | 3045.0 | 7186.2 | 13 |
| 0 | ours | 3 Earthwhisper Tender | Shuriken Storm, Goremaw's Bite, Light's Potential, Shadow Dance, Secret Technique, Shadow Blades, Voracious Heart of Ula'tek | 0.00 | 0.00 | 4030.4 | 5 |
| 5 | log | 1 Earthwhisper Tender | Kick, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Feint | 2668.5 | 2541.4 | 14.0k | 18 |
| 5 | ours | 2 Starvation Effigy, 1 Earthwhisper Tender, 1 Spirit of Hunger | Eviscerate, Kick, Stoneform, Shuriken Storm, Coup de Grace, Feint, Cloak of Shadows, Shuriken Storm, Black Powder | 416.0 | 1812.4 | 7567.7 | 14 |
| 10 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Shadow Dance, Coup de Grace, Shuriken Storm x2, Black Powder | 3330.7 | 2844.7 | 11.3k | 18 |
| 10 | ours | 4 Starvation Effigy, 1 Territorial Matriarch | Shuriken Storm, Shadow Dance, Black Powder, Shuriken Storm, Black Powder, Shiv | 1026.3 | 3141.1 | 14.0k | 15 |
| 15 | log | 1 Spirit of Hunger | Shuriken Storm x2, Secret Technique x2, Black Powder, Shuriken Storm x2, Black Powder | 2856.6 | 4516.4 | 13.7k | 15 |
| 15 | ours | 5 Spirit of Hunger | Black Powder, Tricks of the Trade, Shuriken Storm, Secret Technique, Shuriken Storm, Black Powder | 1626.8 | 4188.2 | 10.6k | 13 |
| 20 | log | 1 Territorial Matriarch | Shiv, Black Powder x2, Shuriken Storm x2, Black Powder | 373.4 | 836.1 | 2959.9 | 13 |
| 20 | ours | 4 Spirit of Hunger | Black Powder, Shuriken Storm, Coup de Grace, Black Powder, Kick | 840.2 | 1165.6 | 3405.9 | 12 |
| 25 | log | 1 Spirit of Hunger, 1 Earthwhisper Tender | Black Powder, Shuriken Storm x2, Coup de Grace, Kick, Black Powder | 906.5 | 858.2 | 3313.9 | 13 |
| 25 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Black Powder x2, Shuriken Storm, Black Powder | 444.4 | 1115.6 | 2787.2 | 12 |
| 30 | log | 1 Spirit of Hunger | Shuriken Storm x2, Shadow Dance, Secret Technique x2, Shuriken Storm x2, Black Powder x2, Feint | 1070.5 | 1917.8 | 6929.4 | 14 |
| 30 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shiv, Shuriken Storm x2, Shadow Dance, Secret Technique, Shuriken Storm | 807.9 | 1401.3 | 3888.4 | 13 |
| 35 | log |  | Shuriken Storm x2, Concentrated Silvermoon Health Potion, Black Powder x2, Shuriken Storm x2, Black Powder | 0.00 | 1132.4 | 3640.9 | 12 |
| 35 | ours | 2 Spirit of Hunger, 2 Starvation Effigy | Coup de Grace, Shuriken Storm, Feint, Crimson Vial, Black Powder, Shuriken Storm | 639.9 | 940.0 | 2806.0 | 15 |
| 40 | log | 1 Keen-Eyed Striker, 1 Earthwhisper Tender | Coup de Grace, Shuriken Storm x2, Black Powder x2, Kick, Shuriken Storm x2 | 0.00 | 1038.5 | 2317.7 | 12 |
| 40 | ours | 3 Spirit of Hunger, 2 Starvation Effigy | Black Powder, Shuriken Storm, Black Powder, Feint, Black Powder, Shuriken Storm, Kick | 256.5 | 731.8 | 2559.4 | 15 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.8k | 4399.9 | 15.7k | 11.5k | 56.6k | 42.6k | - | - | - | - | 27.6k |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1853.5 | 237.3 | 2579.8 | 1008.7 | 7280.2 | 2434.4 | 39 | 15.0 | 300.3 | 245.4 | 8033.0 |
| Secret Technique | 6 | 2.00 | 1643.4 | 503.3 | 2508.3 | 964.1 | 7120.9 | 3527.0 | 96 | 47.0 | 117.4 | 106.3 | 6278.2 |
| Nimble Flurry | 0 | 0.00 | 14.3 | 359.9 | 1596.3 | 2126.3 | 12.0k | 5922.7 | 873 | 827.0 | 15.6 | 10.2 | 5249.3 |
| Shadow Blades | 1 | 1.00 | 1523.5 | 462.7 | 1591.6 | 1216.8 | 5499.8 | 4497.1 | 672 | 428.0 | 12.8 | 14.4 | 2438.4 |
| Black Powder | 11 | 10.0 | 656.3 | 616.3 | 1819.5 | 1833.8 | 7007.0 | 5589.4 | 159 | 127.0 | 59.6 | 63.3 | 1443.3 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 1563.5 | 0.00 | 1563.5 | 0.00 | 1563.5 | 3605.8 | 54 | 495.0 | 86.9 | 7.28 | 1084.8 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 310.5 | 293.2 | 818.7 | 836.1 | 3116.9 | 2091.5 | 159 | 125.0 | 26.7 | 25.8 | 1025.3 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 396.1 | 363.9 | 1045.3 | 1128.0 | 5104.5 | 4157.3 | 107 | 92.0 | 61.2 | 61.4 | 896.7 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 1266.9 | 94.4 | 0.00 | 0.00 | 0.00 | 328.6 | 3 | 2.00 | 422.3 | 211.5 | 843.9 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1541.7 | 235.3 | 0.00 | 0.00 | 0.00 | 538.7 | 17 | 12.0 | 90.7 | 64.5 | 767.7 |
| Shuriken Storm | 20 | 11.0 | 317.7 | 243.8 | 898.7 | 966.9 | 3240.1 | 2636.2 | 152 | 128.0 | 29.3 | 30.1 | 609.7 |
| Acidbrood Scourge | 0 | 0.00 | 32.9 | 19.8 | 112.2 | 58.9 | 361.4 | 129.7 | 55 | 23.0 | 9.21 | 9.06 | 298.1 |
| Goremaw's Bite | 1 | 1.00 | 355.3 | 0.00 | 238.1 | 0.00 | 268.5 | 630.2 | 39 | 35.0 | 22.1 | 18.0 | 231.6 |
| Breath of Corruption | 0 | 0.00 | 82.3 | 0.00 | 18.9 | 0.00 | 0.00 | 17.8 | 3 | 1.00 | 33.7 | 17.8 | 83.4 |
| Instant Poison | 0 | 0.00 | 50.9 | 16.7 | 26.1 | 26.6 | 147.8 | 103.1 | 206 | 151.0 | 1.09 | 0.97 | 78.4 |
| Searing Lightwood | 0 | 0.00 | 45.1 | 0.00 | 0.00 | 0.00 | 15.3 | 0.00 | 5 | 0.00 | 12.1 | - | 60.4 |
| Auto Attack | 0 | 0.00 | 572.4 | 270.7 | 0.00 | 67.2 | 28.7 | 237.5 | 115 | 104.0 | 5.23 | 5.53 | 25.7 |
| Shiv | 2 | 2.00 | 5.34 | 0.00 | 0.00 | 0.00 | 4.19 | 6.87 | 2 | 2.00 | 4.76 | 3.43 | 2.66 |
| Devour Morsel | 0 | 0.00 | 138.8 | 57.7 | 29.4 | 0.00 | 106.0 | 214.5 | 12 | 13.0 | 22.8 | 20.9 | 1.90 |
| Feint | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 3 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Light's Potential | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 3 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Lashe Macabre | 0 | 0.00 | 171.1 | 107.2 | 55.7 | 0.00 | 792.0 | 920.1 | 13 | 13.0 | 78.4 | 79.0 | -8.45 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 6.53 | 0.00 | 0.00 | 6.10 | 9.80 | 16 | 45.0 | 0.38 | 0.36 | -10.2 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 17.5 | 0.00 | 0.00 | 12.2 | 29.1 | 2 | 8.00 | 6.09 | 5.82 | -34.4 |
| Unseen Blade | 0 | 0.00 | 511.5 | 0.00 | 0.00 | 0.00 | 0.00 | 601.7 | 9 | 11.0 | 56.8 | 54.7 | -90.2 |
| Eviscerate (Shadowed Finishers) | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 116.1 | 0 | 1.00 | - | 116.1 | -116.1 |
| Void Eruption | 0 | 0.00 | 38.8 | 46.0 | 89.3 | 130.1 | 352.5 | 439.8 | 74 | 93.0 | 6.49 | 6.62 | -135.4 |
| Eviscerate | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 258.6 | 0 | 1.00 | - | 258.6 | -258.6 |
| Lingering Shadow | 0 | 0.00 | 713.5 | 447.7 | 744.4 | 1154.3 | 2548.0 | 3569.7 | 392 | 397.0 | 10.2 | 13.0 | -1165.9 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Unleash Life | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Earthwhisper Tender | Unleash Life, Flame Shock, Wind Shear, Riptide, Lava Burst | 0.00 | 0.00 | 161.3 | 6 |
| -5 | log |  | Riptide, Healing Stream Totem, Chain Heal, Riptide | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  |  | 0.00 | 0.00 | 166.4 | 1 |
| 0 | log |  | Surging Totem, Liquid Luster, Bloodlust, Nature's Swiftness, Healing Wave, Chain Heal | 7.22 | 64.4 | 268.5 | 17 |
| 0 | ours | 1 Territorial Matriarch | Riptide, Liquid Luster, Flame Shock, Bloodlust, Nature's Swiftness, Riptide, Surging Totem | 0.00 | 0.00 | 32.5 | 2 |
| 5 | log | 1 Curious Yearling, 1 Spirit of Hunger | Chain Lightning x2 | 230.3 | 134.7 | 670.2 | 15 |
| 5 | ours |  | Chain Heal, Riptide, Chain Heal, Blood Fury, Healing Tide Totem | 50.0 | 84.8 | 265.9 | 12 |
| 10 | log |  | Spirit Link Totem, Chain Heal x2, Riptide | 110.0 | 172.3 | 569.0 | 18 |
| 10 | ours |  | Stormstream Totem, Unleash Life, Healing Stream Totem, Purify Spirit, Chain Heal | 37.5 | 74.8 | 353.0 | 12 |
| 15 | log |  | Purify Spirit, Unleash Life, Totemic Projection, Chain Heal | 50.2 | 143.9 | 653.1 | 14 |
| 15 | ours |  | Riptide, Chain Heal x2 | 19.3 | 152.5 | 459.2 | 12 |
| 20 | log | 4 Territorial Matriarch | Chain Lightning, Flame Shock x2, Chain Lightning, Purify Spirit | 51.2 | 199.4 | 1036.3 | 13 |
| 20 | ours |  | Riptide, Purify Spirit, Healing Stream Totem, Healing Wave, Healing Surge | 89.2 | 294.4 | 561.5 | 12 |
| 25 | log | 1 Territorial Matriarch | Chain Lightning, Riptide, Surging Totem, Chain Heal, Riptide | 7.07 | 136.3 | 628.5 | 11 |
| 25 | ours | 2 Spirit of Hunger | Riptide, Flame Shock, Chain Lightning, Totemic Projection, Astral Shift, Spiritwalker's Grace | 236.8 | 209.9 | 340.8 | 12 |
| 30 | log |  | Stormstream Totem, Chain Heal, Riptide, Healing Wave | 21.0 | 68.1 | 443.6 | 10 |
| 30 | ours |  | Surging Totem, Healing Wave, Healing Surge, Purify Spirit, Chain Heal, Riptide, Chain Heal | 110.8 | 123.9 | 340.6 | 13 |
| 35 | log |  | Water Shield, Unleash Life, Healing Stream Totem, Chain Heal, Healing Stream Totem, Chain Heal | 0.00 | 66.9 | 217.9 | 7 |
| 35 | ours |  | Unleash Life, Healing Wave, Riptide, Spirit Link Totem, Stormstream Totem | 83.3 | 187.1 | 648.5 | 13 |
| 40 | log |  | Riptide, Healing Wave, Totemic Projection, Riptide | 0.00 | 0.00 | 92.9 | 5 |
| 40 | ours |  | Purify Spirit, Healing Stream Totem, Healing Wave, Healing Surge, Healing Wave | 61.8 | 158.9 | 254.1 | 14 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 477.1 | 476.6 | 871.0 | 816.4 | 3945.7 | 2128.0 | - | - | - | - | 1872.9 |
| Chain Lightning | 5 | 1.00 | 214.0 | 124.8 | 0.00 | 120.1 | 1187.2 | 0.00 | 15 | 3.00 | 93.4 | 81.6 | 1156.3 |
| Acid Rain | 0 | 0.00 | 231.2 | 284.2 | 798.3 | 664.8 | 2434.9 | 1914.6 | 144 | 117.0 | 24.1 | 24.5 | 600.9 |
| Void Eruption | 0 | 0.00 | 24.1 | 18.6 | 72.7 | 31.6 | 257.4 | 95.0 | 69 | 27.0 | 5.13 | 5.38 | 209.1 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.95 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 5.95 | - | 5.95 |
| Rune of Lingering | 0 | 0.00 | 1.86 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 5 | 0.00 | 0.37 | - | 1.86 |
| Totemic Projection | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 2 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Bloodlust | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spirit Link Totem | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 3 | 6.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Nature's Swiftness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 6 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Auto Attack | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.26 | 0 | 1.00 | - | 0.26 | -0.26 |
| Flame Shock | 2 | 2.00 | 0.00 | 49.0 | 0.00 | 0.00 | 66.2 | 118.1 | 9 | 23.0 | 7.36 | 7.27 | -100.9 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 4 Thornclaw Gatherer | Overpower, Mortal Strike, Cleave, Execute | 0.00 | 0.00 | 1547.5 | 7 |
| -5 | log | 2 Earthwhisper Tender, 2 Thornclaw Gatherer | Charge x2, Overpower, Liquid Luster, Cleave, Execute | 0.00 | 224.6 | 689.5 | 4 |
| -5 | ours | 4 Thornclaw Gatherer | Heroic Strike, Cleave, Execute, Mortal Strike | 0.00 | 0.00 | 1960.9 | 8 |
| 0 | log | 1 Thornclaw Gatherer | Overpower, Cleave, Colossus Smash, Avatar | 397.8 | 357.9 | 1075.8 | 17 |
| 0 | ours | 2 Earthwhisper Tender | Cleave, Liquid Luster, Execute | 0.00 | 0.00 | 1188.5 | 9 |
| 5 | log | 4 Spirit of Hunger | Execute, Cleave, Execute, Bladestorm, Spell Reflection, Mortal Strike x2 | 1922.2 | 1276.2 | 6255.8 | 18 |
| 5 | ours | 4 Earthwhisper Tender | Colossus Smash, Avatar, Execute, Mortal Strike, Die by the Sword, Cleave, Bladestorm, Defensive Stance | 0.00 | 0.00 | 2403.1 | 9 |
| 10 | log | 5 Spirit of Hunger | Mortal Strike x3, Cleave, Overpower, Execute, Cleave | 2202.3 | 1945.2 | 9503.7 | 18 |
| 10 | ours | 1 Spirit of Hunger | Spell Reflection, Battle Stance, Cleave | 404.9 | 386.9 | 1558.5 | 18 |
| 15 | log | 4 Spirit of Hunger | Mortal Strike, Overpower, Cleave, Sweeping Strikes, Execute x2 | 1982.0 | 794.9 | 4003.9 | 15 |
| 15 | ours | 6 Spirit of Hunger | Execute, Overpower, Cleave, Execute, Sweeping Strikes, Overpower, Cleave | 1800.1 | 1390.9 | 4479.9 | 14 |
| 20 | log | 4 Spirit of Hunger | Cleave, Overpower, Execute, Cleave, Overpower, Execute | 1681.2 | 1224.8 | 5408.5 | 13 |
| 20 | ours | 5 Spirit of Hunger | Mortal Strike, Overpower, Cleave, Slam, Overpower | 1441.7 | 1578.2 | 3129.3 | 12 |
| 25 | log | 3 Spirit of Hunger | Cleave, Overpower, Execute, Cleave, Execute | 1305.1 | 1027.3 | 4101.0 | 13 |
| 25 | ours | 2 Spirit of Hunger, 1 Territorial Matriarch | Cleave, Execute, Bladestorm | 1532.0 | 1676.9 | 4145.9 | 12 |
| 30 | log | 2 Keen-Eyed Striker, 1 Spirit of Hunger, 1 Thornclaw Gatherer | Mortal Strike, Colossus Smash, Spell Reflection, Bladestorm, Mortal Strike x3 | 173.1 | 1621.9 | 3467.7 | 14 |
| 30 | ours | 5 Spirit of Hunger, 1 Territorial Matriarch | Stoneform, Cleave, Pummel, Overpower x2, Cleave, Mortal Strike, Overpower | 1464.7 | 1109.8 | 3779.2 | 13 |
| 35 | log | 5 Keen-Eyed Striker, 1 Earthwhisper Tender | Mortal Strike x2, Cleave, Pummel, Execute x2, Cleave, Overpower | 0.00 | 2956.3 | 6082.5 | 12 |
| 35 | ours | 5 Starvation Effigy, 1 Territorial Matriarch | Execute, Cleave, Defensive Stance, Spell Reflection, Colossus Smash, Execute, Cleave, Execute | 452.6 | 1018.4 | 5048.5 | 15 |
| 40 | log | 3 Keen-Eyed Striker | Execute, Cleave, Overpower, Execute, Cleave, Bladestorm | 0.00 | 2569.7 | 5190.0 | 12 |
| 40 | ours | 2 Starvation Effigy, 1 Spirit of Hunger | Execute, Battle Stance, Cleave, Bladestorm | 978.6 | 962.4 | 4571.1 | 15 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 9663.7 | 5737.4 | 6681.0 | 5407.7 | 30.9k | 18.4k | - | - | - | - | 17.8k |
| Reap the Storm | 0 | 0.00 | 697.2 | 470.3 | 1703.2 | 1388.5 | 6502.5 | 3749.0 | 93 | 66.0 | 95.7 | 85.0 | 3295.2 |
| Bladestorm | 1 | 2.00 | 419.7 | 293.1 | 1192.7 | 1050.4 | 5745.5 | 3357.8 | 177 | 127.0 | 41.6 | 37.0 | 2656.7 |
| Cleave | 9 | 8.00 | 463.9 | 373.0 | 1369.5 | 785.8 | 4260.8 | 2449.4 | 118 | 76.0 | 51.6 | 47.5 | 2486.1 |
| Dreadnaught | 0 | 0.00 | 52.5 | 90.0 | 1111.3 | 708.0 | 3885.5 | 2127.4 | 125 | 87.0 | 40.4 | 33.6 | 2123.8 |
| Execute | 9 | 5.00 | 1785.4 | 485.4 | 0.00 | 0.00 | 1612.6 | 1143.9 | 18 | 10.0 | 188.8 | 162.9 | 1768.6 |
| Heroic Strike | 0 | 0.00 | 879.2 | 451.3 | 0.00 | 0.00 | 891.9 | 505.8 | 8 | 4.00 | 221.4 | 239.3 | 814.0 |
| Colossus Smash | 2 | 1.00 | 67.0 | 0.00 | 125.4 | 0.00 | 566.1 | 81.4 | 31 | 3.00 | 24.5 | 27.1 | 677.1 |
| Rend | 0 | 0.00 | 130.8 | 62.8 | 361.2 | 212.9 | 1413.2 | 975.4 | 220 | 175.0 | 8.66 | 7.15 | 654.1 |
| Concussive Slam | 0 | 0.00 | 0.00 | 0.00 | 344.7 | 293.4 | 1471.8 | 1033.1 | 117 | 84.0 | 15.5 | 15.8 | 490.0 |
| Overpower | 6 | 4.00 | 745.1 | 738.9 | 99.4 | 209.1 | 861.8 | 271.9 | 12 | 8.00 | 142.2 | 152.5 | 486.4 |
| Venomfang Burst | 0 | 0.00 | 45.9 | 15.1 | 125.1 | 50.8 | 502.2 | 169.7 | 124 | 46.0 | 5.43 | 5.12 | 437.6 |
| Deep Wounds | 0 | 0.00 | 572.4 | 191.1 | 31.7 | 62.5 | 581.3 | 566.0 | 120 | 105.0 | 9.88 | 7.81 | 365.8 |
| Auto Attack | 0 | 0.00 | 892.9 | 353.2 | 0.00 | 0.00 | 0.00 | 189.9 | 20 | 17.0 | 44.6 | 31.9 | 349.8 |
| Void Eruption | 0 | 0.00 | 53.0 | 22.6 | 133.4 | 67.5 | 444.5 | 199.1 | 73 | 38.0 | 8.64 | 7.61 | 341.8 |
| Spell Reflection | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 318.6 | 0.00 | 1 | 0.00 | 318.6 | - | 318.6 |
| Rune of Critical Mass | 0 | 0.00 | 7.78 | 0.00 | 41.0 | 0.00 | 114.2 | 0.00 | 13 | 0.00 | 12.5 | - | 163.0 |
| Perfected Guillotine | 0 | 0.00 | 0.00 | 174.2 | 0.00 | 81.6 | 402.8 | 0.00 | 4 | 2.00 | 100.7 | 127.9 | 146.9 |
| Slam | 0 | 1.00 | 559.5 | 468.0 | 0.00 | 332.1 | 564.4 | 203.2 | 10 | 11.0 | 112.4 | 91.2 | 120.6 |
| Acidbrood Scourge | 0 | 0.00 | 14.7 | 19.0 | 42.4 | 58.6 | 278.0 | 188.7 | 29 | 28.0 | 11.6 | 9.51 | 68.9 |
| Venomfang | 0 | 0.00 | 36.1 | 29.6 | 0.00 | 10.9 | 84.8 | 35.7 | 43 | 29.0 | 2.81 | 2.63 | 44.6 |
| Mortal Strike | 7 | 2.00 | 1074.5 | 703.1 | 0.00 | 95.6 | 413.2 | 681.3 | 9 | 10.0 | 165.3 | 148.0 | 7.74 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 0.00 | 0.00 | 3.21 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 1.00 | - | 3.21 | -3.21 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 3.00 | 10.1 | 8 | 28.0 | 0.38 | 0.36 | -7.12 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 6.00 | 17.4 | 1 | 3.00 | 6.00 | 5.79 | -11.4 |
| Slayer's Strike | 0 | 0.00 | 1166.0 | 793.6 | 0.00 | 0.00 | 0.00 | 405.5 | 9 | 9.00 | 129.6 | 133.2 | -33.0 |


