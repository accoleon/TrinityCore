# mplus-compare: CX2H3BzaRfc6gykG#6 against w1

Command: `mplus-compare align --ref 26976463 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/bots-events.sqlite --party ad --on 245855 --watch 241816 --window 0-150 --span 45 --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --out /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/al/ad`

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
| Keen-Eyed Striker | w1 run 5 ad | 23.6 | -5.33 | 62.0 | 67.3 | 17.1k |
| Keen-Eyed Striker | w1 run 5 ad | 28.9 | 0.00 | 62.0 | 62.0 | 17.1k |
| Keen-Eyed Striker | w1 run 5 ad | 28.9 | 0.00 | 62.0 | 62.0 | 16.3k |
| Spirit of Hunger | w1 run 5 ad | 28.9 | 0.00 | 62.0 | 62.0 | 34.3k |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| DemonHunter-Havoc | log | 47.9k | 13.8k | 25 | 0.32 | Spirit of Hunger 32%, Curious Yearling 20%, Thornclaw Gatherer 12% |
| DemonHunter-Havoc | w1 run 5 ad | 37.0k | 7993.2 | 12 | 0.25 | Starvation Effigy 33%, Earthwhisper Tender 25%, Spirit of Hunger 25% |
| Druid-Guardian | log | 41.0k | 3734.1 | 9 | 0.44 | Spirit of Hunger 44%, Starvation Effigy 22%, Earthwhisper Tender 22% |
| Druid-Guardian | w1 run 5 ad | 52.8k | 4310.8 | 17 | 0.41 | Spirit of Hunger 41%, Thornclaw Gatherer 24%, Keen-Eyed Striker 18% |
| Rogue-Subtlety | log | 86.2k | 13.8k | 6 | 0.83 | Spirit of Hunger 83%, Earthwhisper Tender 17% |
| Rogue-Subtlety | w1 run 5 ad | 42.9k | 2622.7 | 9 | 0.33 | Spirit of Hunger 33%, Territorial Matriarch 33%, Starvation Effigy 33% |
| Shaman-Restoration | log | 5293.9 | 477.1 | 2 | 0.50 | Curious Yearling 50%, Spirit of Hunger 50% |
| Shaman-Restoration | w1 run 5 ad | 4751.7 | 200.1 | 1 | 0.00 | Keen-Eyed Striker 100% |
| Warrior-Arms | log | 47.3k | 9663.7 | 10 | 0.90 | Spirit of Hunger 90%, Thornclaw Gatherer 10% |
| Warrior-Arms | w1 run 5 ad | 42.7k | 3744.8 | 13 | 0.08 | Earthwhisper Tender 46%, Territorial Matriarch 23%, Starvation Effigy 23% |

### DemonHunter-Havoc: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 2 Thornclaw Gatherer, 2 Earthwhisper Tender | Glide, Fel Rush, Chaos Strike, Shattered Souls, Chaos Strike, Felblade x2, Immolation Aura | 0.00 | 0.00 | 198.0 | 3 |
| -10 | ours | 3 Thornclaw Gatherer | Chaos Strike, Blade Dance, Chaos Strike | 0.00 | 0.00 | 1636.7 | 2 |
| -5 | log | 5 Thornclaw Gatherer, 4 Earthwhisper Tender | Chaos Strike x2, Throw Glaive x2, Blade Dance, Disrupt, Throw Glaive x3, Chaos Strike | 0.00 | 73.7 | 473.5 | 5 |
| -5 | ours | 3 Earthwhisper Tender | Throw Glaive, Chaos Strike x2 | 0.00 | 0.00 | 367.1 | 3 |
| 0 | log | 5 Spirit of Hunger | Shattered Souls, Chaos Strike x2, The Hunt x2, Reaver's Glaive | 561.0 | 29.0 | 326.2 | 17 |
| 0 | ours | 2 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Territorial Matriarch | Felblade, Blade Dance, Disrupt, Immolation Aura, Chaos Strike x2, Potion of Recklessness, Eye Beam | 55.5 | 154.4 | 1172.1 | 15 |
| 5 | log | 4 Curious Yearling, 3 Spirit of Hunger | Shattered Souls, Potion of Recklessness, Eye Beam, Felblade x2, Annihilation, Essence Break, Shattered Souls, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive x2 | 1846.5 | 1858.2 | 10.6k | 18 |
| 5 | ours | 3 Spirit of Hunger | Metamorphosis, Reaver's Glaive, Essence Break, Annihilation, Death Sweep, Shadowmeld, Death Sweep | 1546.7 | 2242.7 | 6514.1 | 17 |
| 10 | log | 3 Thornclaw Gatherer, 3 Earthwhisper Tender, 2 Territorial Matriarch | Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive, Shattered Souls, Throw Glaive, Metamorphosis, Throw Glaive x2, Eye Beam, Death Sweep, Throw Glaive x5, Reaver's Glaive, Throw Glaive, Death Sweep, Throw Glaive, Immolation Aura | 4559.1 | 1804.2 | 8265.8 | 18 |
| 10 | ours | 4 Starvation Effigy, 1 Earthwhisper Tender | Blur, Eye Beam, Annihilation, Felblade, Annihilation x2, Death Sweep | 2437.9 | 1198.1 | 5455.2 | 18 |
| 15 | log | 7 Spirit of Hunger, 5 Thornclaw Gatherer, 2 Keen-Eyed Striker | Throw Glaive x2, Annihilation, Reaver's Glaive, Shattered Souls, Annihilation x2, Vengeful Retreat, Felblade x2, Shattered Souls, Throw Glaive x2, Death Sweep, Throw Glaive x2, Annihilation, Throw Glaive | 3251.3 | 653.9 | 2536.8 | 14 |
| 15 | ours | 5 Spirit of Hunger | Death Sweep, Annihilation x2, Felblade, Annihilation x2 | 1622.9 | 322.6 | 2196.3 | 17 |
| 20 | log | 5 Spirit of Hunger, 3 Thornclaw Gatherer, 2 Keen-Eyed Striker | Shattered Souls, Annihilation, Shattered Souls, Disrupt, Annihilation, Shattered Souls, Annihilation x2, Shattered Souls, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep, Shattered Souls, Throw Glaive, Annihilation, Throw Glaive x2 | 2082.1 | 413.1 | 1942.1 | 13 |
| 20 | ours | 3 Spirit of Hunger, 2 Thornclaw Gatherer | Death Sweep, Disrupt, Reaver's Glaive, Annihilation x4 | 1120.2 | 614.2 | 2009.5 | 15 |
| 25 | log | 4 Spirit of Hunger, 2 Keen-Eyed Striker, 1 Territorial Matriarch | Annihilation, Shattered Souls, Annihilation x2, Shattered Souls, Reaver's Glaive, Shattered Souls, Annihilation, Throw Glaive x2, Death Sweep, Shattered Souls | 905.2 | 599.7 | 2962.7 | 13 |
| 25 | ours | 5 Spirit of Hunger | Annihilation, Death Sweep, Annihilation x2, Immolation Aura, Felblade, Annihilation | 898.8 | 1037.2 | 4470.7 | 13 |
| 30 | log | 5 Thornclaw Gatherer, 2 Spirit of Hunger, 2 Territorial Matriarch | Throw Glaive, Annihilation, Shattered Souls, Annihilation x3, Shattered Souls, Felblade x2, Shattered Souls, Annihilation, Throw Glaive, Reaver's Glaive, Throw Glaive, Death Sweep | 619.3 | 333.4 | 2653.6 | 13 |
| 30 | ours | 3 Spirit of Hunger | Death Sweep, Annihilation x3 | 663.8 | 510.9 | 1689.6 | 14 |
| 35 | log | 5 Territorial Matriarch, 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Throw Glaive, Immolation Aura, Throw Glaive x2, Annihilation, Disrupt, Annihilation, Shattered Souls, Reaver's Glaive, Blur, Eye Beam, Annihilation | 0.00 | 496.8 | 3479.8 | 12 |
| 35 | ours | 4 Spirit of Hunger, 2 Territorial Matriarch | Felblade, Death Sweep, Annihilation x3, Reaver's Glaive, Disrupt, Annihilation | 524.7 | 481.5 | 1952.7 | 14 |
| 40 | log | 4 Territorial Matriarch, 3 Earthwhisper Tender, 3 Keen-Eyed Striker | Annihilation, Vengeful Retreat, Essence Break, Shattered Souls, Felblade x2, Throw Glaive x2, Death Sweep, Throw Glaive x2, Reaver's Glaive, Throw Glaive, Death Sweep, Shattered Souls, Throw Glaive, Annihilation, Throw Glaive, Shattered Souls, Throw Glaive | 0.00 | 1779.7 | 7619.2 | 12 |
| 40 | ours | 3 Territorial Matriarch, 1 Spirit of Hunger | Eye Beam, Death Sweep x2, Annihilation, Felblade, Annihilation | 490.9 | 1125.0 | 5021.6 | 14 |

### DemonHunter-Havoc: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.8k | 7993.2 | 5627.0 | 5989.6 | 28.5k | 23.0k | - | - | - | - | 10.9k |
| Essence Break | 1 | 1.00 | 532.5 | 529.8 | 1589.7 | 1445.0 | 6805.7 | 3518.3 | 83 | 41.0 | 107.6 | 134.0 | 3434.8 |
| The Hunt | 2 | 0.00 | 652.2 | 0.00 | 0.00 | 0.00 | 2725.2 | 0.00 | 56 | 0.00 | 60.3 | - | 3377.3 |
| Eye Beam | 2 | 2.00 | 481.8 | 143.7 | 819.4 | 358.9 | 3449.8 | 1459.4 | 371 | 150.0 | 12.8 | 13.1 | 2789.1 |
| Wounded Quarry | 0 | 0.00 | 5864.8 | 3346.1 | 0.00 | 0.00 | 1476.9 | 2723.4 | 20 | 24.0 | 367.1 | 252.9 | 1272.2 |
| Fury of the Aldrachi | 0 | 0.00 | 396.8 | 272.6 | 1075.3 | 877.0 | 3868.9 | 3021.8 | 528 | 353.0 | 10.1 | 11.8 | 1169.5 |
| Preemptive Strike | 0 | 0.00 | 90.8 | 0.00 | 235.3 | 0.00 | 830.2 | 0.00 | 529 | 0.00 | 2.19 | - | 1156.3 |
| Acidbrood Scourge | 0 | 0.00 | 81.3 | 5.95 | 170.1 | 102.4 | 505.7 | 364.5 | 52 | 28.0 | 14.6 | 16.9 | 284.3 |
| Rune of Critical Mass | 0 | 0.00 | 22.1 | 0.00 | 66.3 | 0.00 | 171.2 | 0.00 | 13 | 0.00 | 20.0 | - | 259.6 |
| Metamorphosis | 1 | 1.00 | 15.9 | 0.00 | 34.3 | 0.00 | 185.3 | 0.00 | 18 | 0.00 | 13.1 | - | 235.5 |
| Reaver's Glaive | 7 | 2.00 | 354.8 | 192.8 | 0.00 | 435.0 | 676.3 | 333.2 | 12 | 8.00 | 85.9 | 120.1 | 70.0 |
| Warblade's Hunger | 0 | 0.00 | 177.5 | 40.1 | 0.00 | 0.00 | 5.70 | 75.7 | 12 | 7.00 | 15.3 | 16.5 | 67.4 |
| Vengeful Retreat | 1 | 0.00 | 2.25 | 0.00 | 5.78 | 0.00 | 15.3 | 0.00 | 13 | 0.00 | 1.79 | - | 23.3 |
| Venomfang | 0 | 0.00 | 91.5 | 62.5 | 34.3 | 0.00 | 56.9 | 111.8 | 52 | 53.0 | 3.51 | 3.29 | 8.48 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shattered Souls | 16 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Disrupt | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 2.27 | 0.00 | 0.00 | 9.47 | 7.94 | 24 | 27.0 | 0.39 | 0.38 | -0.73 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 12.1 | 0.00 | 0.00 | 19.0 | 18.1 | 3 | 5.00 | 6.32 | 6.05 | -11.3 |
| Trail of Ruin | 0 | 0.00 | 202.4 | 135.9 | 499.2 | 445.3 | 1647.0 | 1801.8 | 103 | 111.0 | 22.8 | 21.5 | -34.4 |
| Chaos Strike | 2 | 2.00 | 51.0 | 0.00 | 0.00 | 0.00 | 0.00 | 88.5 | 4 | 4.00 | 12.8 | 22.1 | -37.5 |
| Demon Blades | 0 | 0.00 | 270.1 | 194.5 | 0.00 | 0.00 | 17.4 | 141.3 | 40 | 42.0 | 7.19 | 8.00 | -48.4 |
| Felblade | 4 | 4.00 | 33.4 | 50.0 | 0.00 | 0.00 | 0.00 | 32.8 | 2 | 4.00 | 16.7 | 20.7 | -49.5 |
| Auto Attack | 0 | 0.00 | 600.6 | 385.2 | 0.00 | 0.00 | 18.9 | 318.7 | 46 | 42.0 | 13.5 | 16.8 | -84.4 |
| Soulscar | 0 | 0.00 | 463.2 | 566.9 | 113.4 | 734.9 | 1807.9 | 1175.9 | 132 | 104.0 | 18.1 | 23.8 | -93.2 |
| Immolation Aura | 1 | 2.00 | 38.3 | 29.9 | 66.1 | 86.5 | 233.3 | 326.6 | 197 | 185.0 | 1.71 | 2.39 | -105.3 |
| Venomfang Burst | 0 | 0.00 | 67.0 | 85.2 | 207.6 | 240.4 | 805.1 | 875.4 | 152 | 145.0 | 7.10 | 8.28 | -121.3 |
| Throw Glaive | 32 | 0.00 | 11.8 | 229.9 | 76.4 | 66.3 | 500.1 | 462.7 | 117 | 174.0 | 5.03 | 4.36 | -170.6 |
| Blade Dance | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 199.7 | 0 | 15.0 | - | 13.3 | -199.7 |
| Perfected Guillotine | 0 | 0.00 | 263.7 | 232.1 | 0.00 | 228.6 | 139.2 | 180.6 | 4 | 4.00 | 100.7 | 160.3 | -238.4 |
| Annihilation | 16 | 16.0 | 1055.1 | 1144.0 | 0.00 | 0.00 | 108.8 | 382.7 | 31 | 31.0 | 37.5 | 49.2 | -362.8 |
| Void Eruption | 0 | 0.00 | 40.1 | 90.4 | 114.3 | 249.9 | 445.9 | 872.6 | 61 | 105.0 | 9.84 | 11.6 | -612.5 |
| Death Sweep | 7 | 7.00 | 1963.9 | 241.4 | 519.5 | 719.3 | 1943.6 | 4529.3 | 426 | 425.0 | 10.4 | 12.9 | -1063.1 |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 3 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Territorial Matriarch | Moonfire x2, Skull Bash x2, Thrash, Ironfur, Moonfire | 0.00 | 0.00 | 392.5 | 7 |
| -10 | ours |  | Barkskin, Frenzied Regeneration, Ironfur | 0.00 | 4.63 | 279.6 | 10 |
| -5 | log | 3 Spirit of Hunger, 2 Keen-Eyed Striker, 1 Territorial Matriarch | Moonfire, Mangle, Barkskin, Ironfur, Thrash, Moonfire, Lunar Beam x2, Growl | 0.00 | 180.0 | 393.0 | 11 |
| -5 | ours | 2 Thornclaw Gatherer, 1 Curious Yearling | Thrash, Swipe, Ironfur, Swipe | 0.00 | 44.8 | 582.0 | 14 |
| 0 | log | 1 Curious Yearling | Ironfur, Moonfire, Thrash, Incarnation: Guardian of Ursoc, Liquid Luster, Voracious Heart of Ula'tek, Wild Guardian, Ironfur, Thrash, Frenzied Regeneration, Thrash, Ironfur | 413.0 | 707.5 | 3119.2 | 18 |
| 0 | ours | 2 Keen-Eyed Striker, 2 Curious Yearling, 1 Spirit of Hunger | Ironfur, Incarnation: Guardian of Ursoc, Wild Guardian, Lunar Beam, Liquid Luster, Voracious Heart of Ula'tek, Thrash, Ironfur, Moonfire, Ironfur, Thrash, Mangle, Ironfur | 277.7 | 1569.4 | 3697.5 | 17 |
| 5 | log | 2 Spirit of Hunger, 2 Starvation Effigy | Mangle, Maul, Thrash, Mangle, Ironfur x2, Thrash, Ironfur, Mangle | 723.5 | 1716.1 | 6270.2 | 18 |
| 5 | ours | 6 Spirit of Hunger, 1 Earthwhisper Tender | Thrash, Mangle, Ironfur x2, Thrash, Skull Bash, Mangle, Maul, Ironfur, Thrash | 1160.2 | 2498.9 | 7875.1 | 18 |
| 10 | log | 2 Spirit of Hunger, 2 Earthwhisper Tender | Ironfur, Thrash, Mangle, Ironfur x2, Thrash, Mangle, Ironfur x2, Thrash, Skull Bash x2, Frenzied Regeneration | 925.6 | 1591.8 | 7514.2 | 18 |
| 10 | ours | 4 Thornclaw Gatherer, 1 Keen-Eyed Striker | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur | 538.9 | 1635.9 | 8620.9 | 18 |
| 15 | log | 2 Spirit of Hunger | Ironfur, Thrash, Mangle, Maul, Ironfur, Thrash, Frenzied Regeneration, Ironfur, Thrash | 660.6 | 1161.8 | 3926.2 | 14 |
| 15 | ours | 6 Spirit of Hunger | Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Moonfire, Ironfur, Thrash, Mangle | 994.4 | 1893.0 | 7826.4 | 17 |
| 20 | log | 3 Territorial Matriarch | Mangle, Soothe, Ironfur, Thrash, Ironfur, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur | 386.5 | 762.2 | 3521.8 | 13 |
| 20 | ours | 4 Spirit of Hunger | Ironfur, Thrash, Ironfur, Soothe, Thrash, Mangle, Ironfur, Thrash, Barkskin | 513.5 | 1193.6 | 4520.1 | 15 |
| 25 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 353.4 | 842.4 | 3137.9 | 13 |
| 25 | ours | 6 Spirit of Hunger | Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 600.8 | 1476.8 | 3944.3 | 13 |
| 30 | log | 3 Territorial Matriarch | Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 271.6 | 1639.6 | 5273.2 | 14 |
| 30 | ours | 6 Spirit of Hunger, 1 Earthwhisper Tender | Mangle, Ironfur, Thrash, Mangle, Ironfur, Skull Bash, Thrash, Ironfur, Mangle, Ironfur, Moonfire | 670.8 | 1659.6 | 3109.9 | 14 |
| 35 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch, 1 Thornclaw Gatherer | Ironfur, Thrash, Barkskin, Mangle, Skull Bash x2, Ironfur x2, Thrash, Frenzied Regeneration, Ironfur, Mangle, Ironfur | 0.00 | 916.6 | 3124.9 | 12 |
| 35 | ours | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Frenzied Regeneration, Thrash, Ironfur, Mangle, Moonfire, Ironfur, Moonfire, Frenzied Regeneration | 252.5 | 523.1 | 1285.4 | 14 |
| 40 | log | 5 Thornclaw Gatherer | Lunar Beam x2, Ironfur, Thrash, Mangle, Ironfur, Moonfire, Ironfur, Moonfire | 0.00 | 580.1 | 2076.2 | 12 |
| 40 | ours | 5 Spirit of Hunger | Survival Instincts, Thrash, Ironfur, Lunar Beam, Mangle, Ironfur x2, Moonfire, Thrash | 560.1 | 1103.7 | 2769.3 | 14 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 3734.1 | 4310.8 | 7484.2 | 11.0k | 29.7k | 37.5k | - | - | - | - | -11.8k |
| Devour Morsel | 0 | 0.00 | 22.1 | 28.9 | 0.00 | 0.00 | 128.0 | 46.2 | 9 | 8.00 | 16.7 | 9.39 | 75.0 |
| Acidbrood Scourge | 0 | 0.00 | 15.1 | 17.4 | 61.7 | 45.5 | 202.0 | 167.2 | 40 | 26.0 | 6.97 | 8.85 | 48.8 |
| Maul | 2 | 1.00 | 50.9 | 74.0 | 0.00 | 0.00 | 54.5 | 0.00 | 2 | 1.00 | 52.7 | 74.0 | 31.4 |
| Rampant Thorn | 0 | 0.00 | 97.2 | 94.1 | 160.3 | 276.2 | 1036.9 | 909.8 | 327 | 300.0 | 3.96 | 4.27 | 14.4 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 6.15 | 12.8 | 0.00 | 12.9 | 12.5 | 4 | 3.00 | 6.41 | 6.20 | 7.03 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 3.07 | 4.79 | 0.00 | 7.23 | 8.15 | 30 | 29.0 | 0.40 | 0.39 | 0.81 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 24 | 23.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Frenzied Regeneration | 4 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spirit's Wrath | 0 | 0.00 | 352.9 | 0.00 | 72.6 | 201.6 | 602.0 | 952.7 | 19 | 14.0 | 54.1 | 82.5 | -126.8 |
| Void Eruption | 0 | 0.00 | 17.2 | 30.7 | 60.5 | 100.4 | 253.3 | 327.3 | 68 | 86.0 | 4.87 | 5.33 | -127.4 |
| Auto Attack | 0 | 0.00 | 131.8 | 319.8 | 0.00 | 17.3 | 156.9 | 82.2 | 21 | 25.0 | 13.7 | 16.8 | -130.5 |
| Starsurge | 0 | 0.00 | 0.00 | 0.00 | 45.7 | 187.1 | 251.8 | 263.1 | 8 | 8.00 | 37.2 | 56.3 | -152.7 |
| Lunar Beam | 0 | 1.00 | 285.0 | 111.8 | 111.0 | 363.7 | 655.2 | 1222.2 | 60 | 64.0 | 17.5 | 26.5 | -646.6 |
| Vicious Brambles | 0 | 0.00 | 135.4 | 295.8 | 117.3 | 397.0 | 348.7 | 1224.4 | 80 | 118.0 | 7.52 | 16.2 | -1315.7 |
| Moonfire | 1 | 2.00 | 422.6 | 499.8 | 1081.5 | 1552.5 | 4076.0 | 5945.1 | 361 | 396.0 | 15.5 | 20.2 | -2417.4 |
| Thrash | 17 | 17.0 | 1874.0 | 1733.9 | 5486.5 | 6204.1 | 20.1k | 22.7k | 533 | 497.0 | 51.5 | 61.6 | -3135.0 |
| Mangle | 12 | 13.0 | 329.8 | 1095.4 | 269.6 | 1615.4 | 1849.3 | 3674.2 | 36 | 52.0 | 68.0 | 122.8 | -3936.3 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Warding Incense, 1 Earthwhisper Tender | Burn Incense, Tricks of the Trade, Shuriken Storm x4, Shadowstep, Shuriken Storm x2 | 0.00 | 0.00 | 426.3 | 4 |
| -10 | ours |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -5 | log | 1 Thornclaw Gatherer | Shuriken Storm x2, Backstab | 0.00 | 16.1 | 114.7 | 4 |
| -5 | ours | 1 Keen-Eyed Striker | Tricks of the Trade, Shuriken Storm, Slice and Dice | 0.00 | 163.4 | 166.4 | 5 |
| 0 | log | 4 Spirit of Hunger | Goremaw's Bite, Light's Potential, Shadow Dance, Secret Technique, Shadow Blades, Voracious Heart of Ula'tek, Secret Technique, Shiv, Coup de Grace | 2599.2 | 3045.0 | 7186.2 | 13 |
| 0 | ours |  |  | 8.94 | 14.6 | 48.4 | 13 |
| 5 | log | 1 Earthwhisper Tender | Kick, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Feint | 2668.5 | 2541.4 | 14.0k | 18 |
| 5 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Toss x2, Feint, Goremaw's Bite, Light's Potential, Shadow Dance, Secret Technique, Shadow Blades, Voracious Heart of Ula'tek, Crimson Vial | 355.2 | 458.5 | 2728.5 | 17 |
| 10 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Shadow Dance, Coup de Grace, Shuriken Storm x2, Black Powder | 3330.7 | 2844.7 | 11.3k | 18 |
| 10 | ours | 3 Starvation Effigy, 2 Territorial Matriarch | Shuriken Storm, Black Powder, Shuriken Storm, Coup de Grace, Feint, Kick, Shuriken Storm | 753.4 | 2017.0 | 11.7k | 18 |
| 15 | log | 1 Spirit of Hunger | Shuriken Storm x2, Secret Technique x2, Black Powder, Shuriken Storm x2, Black Powder | 2856.6 | 4516.4 | 13.7k | 15 |
| 15 | ours | 3 Spirit of Hunger, 2 Territorial Matriarch | Black Powder, Shuriken Storm, Shadow Dance, Black Powder, Shuriken Storm, Black Powder | 1035.6 | 2585.7 | 12.1k | 17 |
| 20 | log | 1 Territorial Matriarch | Shiv, Black Powder x2, Shuriken Storm x2, Black Powder | 373.4 | 836.1 | 2959.9 | 13 |
| 20 | ours | 4 Territorial Matriarch, 1 Spirit of Hunger | Shuriken Storm, Shiv, Black Powder x2, Shuriken Storm | 275.4 | 1943.4 | 5270.4 | 14 |
| 25 | log | 1 Spirit of Hunger, 1 Earthwhisper Tender | Black Powder, Shuriken Storm x2, Coup de Grace, Kick, Black Powder | 906.5 | 858.2 | 3313.9 | 13 |
| 25 | ours | 3 Spirit of Hunger | Black Powder, Tricks of the Trade, Shadow Dance, Black Powder, Shuriken Toss | 194.2 | 655.6 | 696.1 | 13 |
| 30 | log | 1 Spirit of Hunger | Shuriken Storm x2, Shadow Dance, Secret Technique x2, Shuriken Storm x2, Black Powder x2, Feint | 1070.5 | 1917.8 | 6929.4 | 14 |
| 30 | ours | 2 Spirit of Hunger | Feint, Black Powder, Cloak of Shadows, Shuriken Toss | 15.8 | 0.00 | 1.09 | 2 |
| 35 | log |  | Shuriken Storm x2, Concentrated Silvermoon Health Potion, Black Powder x2, Shuriken Storm x2, Black Powder | 0.00 | 1132.4 | 3640.9 | 12 |
| 35 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Secret Technique, Coup de Grace, Shuriken Storm, Feint, Black Powder | 788.3 | 1268.8 | 4213.6 | 14 |
| 40 | log | 1 Keen-Eyed Striker, 1 Earthwhisper Tender | Coup de Grace, Shuriken Storm x2, Black Powder x2, Kick, Shuriken Storm x2 | 0.00 | 1038.5 | 2317.7 | 12 |
| 40 | ours | 2 Territorial Matriarch, 1 Thornclaw Gatherer, 1 Spirit of Hunger | Crimson Vial, Evasion, Black Powder, Shuriken Storm, Black Powder x2 | 230.7 | 637.2 | 2373.0 | 14 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.8k | 2622.7 | 15.7k | 7674.8 | 56.6k | 32.6k | - | - | - | - | 43.3k |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1853.5 | 0.00 | 2579.8 | 0.00 | 7280.2 | 0.00 | 39 | 0.00 | 300.3 | - | 11.7k |
| Nimble Flurry | 0 | 0.00 | 14.3 | 406.5 | 1596.3 | 1020.1 | 12.0k | 4051.7 | 873 | 497.0 | 15.6 | 11.0 | 8179.9 |
| Secret Technique | 6 | 1.00 | 1643.4 | 397.2 | 2508.3 | 679.8 | 7120.9 | 2791.7 | 96 | 48.0 | 117.4 | 80.6 | 7403.9 |
| Black Powder | 11 | 8.00 | 656.3 | 367.7 | 1819.5 | 1444.8 | 7007.0 | 4125.7 | 159 | 79.0 | 59.6 | 75.2 | 3544.7 |
| Shadow Blades | 1 | 1.00 | 1523.5 | 299.3 | 1591.6 | 942.1 | 5499.8 | 3878.3 | 672 | 457.0 | 12.8 | 11.2 | 3495.2 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 396.1 | 201.2 | 1045.3 | 984.1 | 5104.5 | 3205.8 | 107 | 66.0 | 61.2 | 66.5 | 2154.7 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 310.5 | 134.8 | 818.7 | 637.1 | 3116.9 | 1710.1 | 159 | 76.0 | 26.7 | 32.7 | 1764.0 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 1266.9 | 0.00 | 0.00 | 0.00 | 0.00 | 136.9 | 3 | 1.00 | 422.3 | 136.9 | 1130.0 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1541.7 | 0.00 | 0.00 | 0.00 | 0.00 | 471.2 | 17 | 6.00 | 90.7 | 78.5 | 1070.4 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 1563.5 | 0.00 | 1563.5 | 0.00 | 1563.5 | 3624.7 | 54 | 747.0 | 86.9 | 4.85 | 1065.9 |
| Lingering Shadow | 0 | 0.00 | 713.5 | 224.6 | 744.4 | 790.5 | 2548.0 | 2152.2 | 392 | 156.0 | 10.2 | 20.3 | 838.5 |
| Auto Attack | 0 | 0.00 | 572.4 | 95.4 | 0.00 | 7.68 | 28.7 | 237.1 | 115 | 59.0 | 5.23 | 5.76 | 261.0 |
| Lashe Macabre | 0 | 0.00 | 171.1 | 119.0 | 55.7 | 0.00 | 792.0 | 645.5 | 13 | 11.0 | 78.4 | 69.5 | 254.3 |
| Acidbrood Scourge | 0 | 0.00 | 32.9 | 18.3 | 112.2 | 70.4 | 361.4 | 274.6 | 55 | 42.0 | 9.21 | 8.65 | 143.2 |
| Instant Poison | 0 | 0.00 | 50.9 | 8.65 | 26.1 | 16.9 | 147.8 | 87.8 | 206 | 96.0 | 1.09 | 1.18 | 111.4 |
| Unseen Blade | 0 | 0.00 | 511.5 | 0.00 | 0.00 | 0.00 | 0.00 | 412.1 | 9 | 5.00 | 56.8 | 82.4 | 99.4 |
| Goremaw's Bite | 1 | 1.00 | 355.3 | 0.00 | 238.1 | 0.00 | 268.5 | 772.3 | 39 | 45.0 | 22.1 | 17.2 | 89.6 |
| Devour Morsel | 0 | 0.00 | 138.8 | 0.00 | 29.4 | 0.00 | 106.0 | 213.2 | 12 | 10.0 | 22.8 | 21.3 | 60.9 |
| Searing Lightwood | 0 | 0.00 | 45.1 | 0.00 | 0.00 | 0.00 | 15.3 | 0.00 | 5 | 0.00 | 12.1 | - | 60.4 |
| Breath of Corruption | 0 | 0.00 | 82.3 | 0.00 | 18.9 | 0.00 | 0.00 | 55.7 | 3 | 2.00 | 33.7 | 27.9 | 45.5 |
| Shuriken Storm | 20 | 7.00 | 317.7 | 275.7 | 898.7 | 939.5 | 3240.1 | 3218.3 | 152 | 104.0 | 29.3 | 42.6 | 23.0 |
| Feint | 1 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 3 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Light's Potential | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 3 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shuriken Toss | 0 | 3.00 | 0.00 | 5.81 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 3.00 | - | 1.94 | -5.81 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 5.81 | 0.00 | 2.15 | 6.10 | 5.81 | 16 | 38.0 | 0.38 | 0.36 | -7.66 |
| Shiv | 2 | 1.00 | 5.34 | 0.00 | 0.00 | 0.00 | 4.19 | 18.5 | 2 | 1.00 | 4.76 | 18.5 | -8.99 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 11.6 | 0.00 | 0.00 | 12.2 | 17.5 | 2 | 5.00 | 6.09 | 5.82 | -16.9 |
| Void Eruption | 0 | 0.00 | 38.8 | 51.1 | 89.3 | 139.7 | 352.5 | 485.1 | 74 | 118.0 | 6.49 | 5.73 | -195.4 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Unleash Life | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  | Healing Stream Totem, Riptide x2 | 0.00 | 0.00 | 76.4 | 5 |
| -5 | log |  | Riptide, Healing Stream Totem, Chain Heal, Riptide | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours | 1 Earthwhisper Tender | Wind Shear, Flame Shock | 0.00 | 8.79 | 94.4 | 9 |
| 0 | log |  | Surging Totem, Liquid Luster, Bloodlust, Nature's Swiftness, Healing Wave, Chain Heal | 7.22 | 64.4 | 268.5 | 17 |
| 0 | ours | 1 Keen-Eyed Striker | Surging Totem, Liquid Luster, Bloodlust, Nature's Swiftness, Chain Lightning, Stormstream Totem, Blood Fury, Riptide, Chain Heal | 16.8 | 172.7 | 574.6 | 16 |
| 5 | log | 1 Curious Yearling, 1 Spirit of Hunger | Chain Lightning x2 | 230.3 | 134.7 | 670.2 | 15 |
| 5 | ours |  | Riptide, Chain Heal, Unleash Life, Healing Wave, Healing Surge, Healing Tide Totem | 71.6 | 241.7 | 773.5 | 16 |
| 10 | log |  | Spirit Link Totem, Chain Heal x2, Riptide | 110.0 | 172.3 | 569.0 | 18 |
| 10 | ours |  | Healing Stream Totem, Riptide, Healing Stream Totem, Healing Wave, Healing Surge | 48.5 | 119.7 | 466.4 | 17 |
| 15 | log |  | Purify Spirit, Unleash Life, Totemic Projection, Chain Heal | 50.2 | 143.9 | 653.1 | 14 |
| 15 | ours |  | Chain Heal x2, Riptide, Stormstream Totem | 0.00 | 62.5 | 323.5 | 13 |
| 20 | log | 4 Territorial Matriarch | Chain Lightning, Flame Shock x2, Chain Lightning, Purify Spirit | 51.2 | 199.4 | 1036.3 | 13 |
| 20 | ours |  | Healing Wave, Healing Surge, Healing Wave, Healing Surge, Healing Wave, Healing Surge, Riptide | 4.14 | 115.4 | 457.1 | 13 |
| 25 | log | 1 Territorial Matriarch | Chain Lightning, Riptide, Surging Totem, Chain Heal, Riptide | 7.07 | 136.3 | 628.5 | 11 |
| 25 | ours |  | Surging Totem, Healing Stream Totem, Unleash Life, Riptide | 41.2 | 175.3 | 676.1 | 13 |
| 30 | log |  | Stormstream Totem, Chain Heal, Riptide, Healing Wave | 21.0 | 68.1 | 443.6 | 10 |
| 30 | ours |  | Chain Heal, Healing Wave, Healing Surge, Chain Heal | 17.8 | 156.6 | 645.8 | 13 |
| 35 | log |  | Water Shield, Unleash Life, Healing Stream Totem, Chain Heal, Healing Stream Totem, Chain Heal | 0.00 | 66.9 | 217.9 | 7 |
| 35 | ours |  | Spirit Link Totem, Riptide, Healing Wave x2 | 61.8 | 152.7 | 670.4 | 14 |
| 40 | log |  | Riptide, Healing Wave, Totemic Projection, Riptide | 0.00 | 0.00 | 92.9 | 5 |
| 40 | ours |  | Healing Wave, Purify Spirit, Riptide, Healing Wave, Healing Surge | 33.3 | 155.3 | 356.4 | 14 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 477.1 | 200.1 | 871.0 | 937.0 | 3945.7 | 3614.6 | - | - | - | - | 542.1 |
| Chain Lightning | 5 | 1.00 | 214.0 | 0.00 | 0.00 | 110.4 | 1187.2 | 165.8 | 15 | 3.00 | 93.4 | 92.1 | 1125.0 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.95 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 5.95 | - | 5.95 |
| Rune of Lingering | 0 | 0.00 | 1.86 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 5 | 0.00 | 0.37 | - | 1.86 |
| Purify Spirit | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 3 | 6.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 6 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Nature's Swiftness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 1 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spirit Link Totem | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Bloodlust | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Auto Attack | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.28 | 0 | 1.00 | - | 0.28 | -0.28 |
| Flame Shock | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 66.2 | 77.1 | 9 | 9.00 | 7.36 | 8.57 | -10.9 |
| Void Eruption | 0 | 0.00 | 24.1 | 19.2 | 72.7 | 87.9 | 257.4 | 285.8 | 69 | 66.0 | 5.13 | 5.95 | -38.7 |
| Acid Rain | 0 | 0.00 | 231.2 | 180.9 | 798.3 | 738.7 | 2434.9 | 3085.6 | 144 | 155.0 | 24.1 | 25.8 | -540.8 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 3 Thornclaw Gatherer | Overpower, Mortal Strike, Battle Stance, Cleave | 0.00 | 0.00 | 471.5 | 5 |
| -5 | log | 2 Earthwhisper Tender, 2 Thornclaw Gatherer | Charge x2, Overpower, Liquid Luster, Cleave, Execute | 0.00 | 224.6 | 689.5 | 4 |
| -5 | ours | 1 Thornclaw Gatherer | Overpower | 0.00 | 0.00 | 352.6 | 7 |
| 0 | log | 1 Thornclaw Gatherer | Overpower, Cleave, Colossus Smash, Avatar | 397.8 | 357.9 | 1075.8 | 17 |
| 0 | ours | 5 Earthwhisper Tender | Liquid Luster, Cleave, Overpower, Colossus Smash, Avatar, Execute, Cleave | 12.0 | 65.5 | 2233.3 | 16 |
| 5 | log | 4 Spirit of Hunger | Execute, Cleave, Execute, Bladestorm, Spell Reflection, Mortal Strike x2 | 1922.2 | 1276.2 | 6255.8 | 18 |
| 5 | ours | 1 Earthwhisper Tender, 1 Territorial Matriarch, 1 Spirit of Hunger | Execute, Mortal Strike, Cleave, Bladestorm, Defensive Stance | 1018.1 | 824.8 | 5579.8 | 17 |
| 10 | log | 5 Spirit of Hunger | Mortal Strike x3, Cleave, Overpower, Execute, Cleave | 2202.3 | 1945.2 | 9503.7 | 18 |
| 10 | ours | 3 Starvation Effigy, 2 Territorial Matriarch | Cleave, Stoneform, Spell Reflection, Overpower x2, Cleave, Battle Stance, Execute | 461.0 | 1312.7 | 8137.3 | 17 |
| 15 | log | 4 Spirit of Hunger | Mortal Strike, Overpower, Cleave, Sweeping Strikes, Execute x2 | 1982.0 | 794.9 | 4003.9 | 15 |
| 15 | ours | 3 Territorial Matriarch, 3 Curious Yearling | Mortal Strike, Cleave, Execute x3, Cleave | 188.3 | 520.5 | 4614.0 | 17 |
| 20 | log | 4 Spirit of Hunger | Cleave, Overpower, Execute, Cleave, Overpower, Execute | 1681.2 | 1224.8 | 5408.5 | 13 |
| 20 | ours | 3 Territorial Matriarch, 1 Earthwhisper Tender, 1 Spirit of Hunger | Execute, Overpower, Cleave, Sweeping Strikes, Overpower, Mortal Strike | 560.9 | 1396.0 | 5276.6 | 15 |
| 25 | log | 3 Spirit of Hunger | Cleave, Overpower, Execute, Cleave, Execute | 1305.1 | 1027.3 | 4101.0 | 13 |
| 25 | ours | 3 Spirit of Hunger | Cleave, Execute, Pummel, Bladestorm | 1234.4 | 1504.7 | 5018.1 | 13 |
| 30 | log | 2 Keen-Eyed Striker, 1 Spirit of Hunger, 1 Thornclaw Gatherer | Mortal Strike, Colossus Smash, Spell Reflection, Bladestorm, Mortal Strike x3 | 173.1 | 1621.9 | 3467.7 | 14 |
| 30 | ours | 6 Spirit of Hunger | Colossus Smash, Execute, Cleave, Defensive Stance, Execute, Overpower, Spell Reflection, Cleave | 1900.4 | 1477.4 | 5506.5 | 14 |
| 35 | log | 5 Keen-Eyed Striker, 1 Earthwhisper Tender | Mortal Strike x2, Cleave, Pummel, Execute x2, Cleave, Overpower | 0.00 | 2956.3 | 6082.5 | 12 |
| 35 | ours | 4 Spirit of Hunger | Execute x2, Cleave, Bladestorm | 1207.5 | 1603.0 | 5143.2 | 14 |
| 40 | log | 3 Keen-Eyed Striker | Execute, Cleave, Overpower, Execute, Cleave, Bladestorm | 0.00 | 2569.7 | 5190.0 | 12 |
| 40 | ours | 4 Territorial Matriarch | Cleave, Rallying Cry, Battle Stance, Execute, Cleave, Execute | 469.8 | 990.1 | 5235.3 | 14 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 9663.7 | 3744.8 | 6681.0 | 6193.5 | 30.9k | 32.7k | - | - | - | - | 4586.3 |
| Dreadnaught | 0 | 0.00 | 52.5 | 147.5 | 1111.3 | 735.3 | 3885.5 | 2406.1 | 125 | 109.0 | 40.4 | 30.2 | 1760.4 |
| Reap the Storm | 0 | 0.00 | 697.2 | 425.0 | 1703.2 | 1511.2 | 6502.5 | 5441.2 | 93 | 88.0 | 95.7 | 83.8 | 1525.6 |
| Cleave | 9 | 9.00 | 463.9 | 354.9 | 1369.5 | 990.2 | 4260.8 | 3519.3 | 118 | 106.0 | 51.6 | 45.9 | 1229.8 |
| Execute | 9 | 9.00 | 1785.4 | 162.3 | 0.00 | 0.00 | 1612.6 | 2638.3 | 18 | 17.0 | 188.8 | 164.7 | 597.4 |
| Overpower | 6 | 5.00 | 745.1 | 0.00 | 99.4 | 154.4 | 861.8 | 1127.9 | 12 | 9.00 | 142.2 | 142.5 | 423.9 |
| Void Eruption | 0 | 0.00 | 53.0 | 10.2 | 133.4 | 60.4 | 444.5 | 143.2 | 73 | 29.0 | 8.64 | 7.37 | 417.2 |
| Concussive Slam | 0 | 0.00 | 0.00 | 42.0 | 344.7 | 275.2 | 1471.8 | 1086.4 | 117 | 116.0 | 15.5 | 12.1 | 412.9 |
| Slam | 0 | 0.00 | 559.5 | 120.1 | 0.00 | 0.00 | 564.4 | 626.3 | 10 | 8.00 | 112.4 | 93.3 | 377.5 |
| Spell Reflection | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 318.6 | 0.00 | 1 | 0.00 | 318.6 | - | 318.6 |
| Colossus Smash | 2 | 2.00 | 67.0 | 33.9 | 125.4 | 64.4 | 566.1 | 384.2 | 31 | 20.0 | 24.5 | 24.1 | 275.9 |
| Deep Wounds | 0 | 0.00 | 572.4 | 211.2 | 31.7 | 0.00 | 581.3 | 798.2 | 120 | 108.0 | 9.88 | 9.35 | 176.0 |
| Rune of Critical Mass | 0 | 0.00 | 7.78 | 0.00 | 41.0 | 0.00 | 114.2 | 0.00 | 13 | 0.00 | 12.5 | - | 163.0 |
| Rend | 0 | 0.00 | 130.8 | 106.1 | 361.2 | 322.2 | 1413.2 | 1319.5 | 220 | 230.0 | 8.66 | 7.60 | 157.3 |
| Auto Attack | 0 | 0.00 | 892.9 | 209.7 | 0.00 | 0.00 | 0.00 | 538.7 | 20 | 21.0 | 44.6 | 35.6 | 144.5 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1.20 | 0 | 1.00 | - | 1.20 | -1.20 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 3.00 | 13.4 | 8 | 37.0 | 0.38 | 0.36 | -10.4 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 6.00 | 34.8 | 1 | 6.00 | 6.00 | 5.80 | -28.8 |
| Mortal Strike | 7 | 3.00 | 1074.5 | 504.4 | 0.00 | 0.00 | 413.2 | 1025.1 | 9 | 12.0 | 165.3 | 127.5 | -41.8 |
| Venomfang | 0 | 0.00 | 36.1 | 5.58 | 0.00 | 0.00 | 84.8 | 161.9 | 43 | 78.0 | 2.81 | 2.15 | -46.6 |
| Slayer's Strike | 0 | 0.00 | 1166.0 | 213.2 | 0.00 | 0.00 | 0.00 | 1003.8 | 9 | 11.0 | 129.6 | 110.6 | -50.9 |
| Heroic Strike | 0 | 0.00 | 879.2 | 343.3 | 0.00 | 0.00 | 891.9 | 1634.8 | 8 | 8.00 | 221.4 | 247.3 | -206.9 |
| Acidbrood Scourge | 0 | 0.00 | 14.7 | 26.1 | 42.4 | 137.0 | 278.0 | 401.9 | 29 | 63.0 | 11.6 | 8.97 | -229.9 |
| Venomfang Burst | 0 | 0.00 | 45.9 | 53.4 | 125.1 | 181.5 | 502.2 | 711.5 | 124 | 186.0 | 5.43 | 5.09 | -273.2 |
| Perfected Guillotine | 0 | 0.00 | 0.00 | 93.5 | 0.00 | 0.00 | 402.8 | 861.5 | 4 | 8.00 | 100.7 | 119.4 | -552.2 |
| Bladestorm | 1 | 2.00 | 419.7 | 682.5 | 1192.7 | 1761.8 | 5745.5 | 6865.7 | 177 | 280.0 | 41.6 | 33.3 | -1952.1 |


