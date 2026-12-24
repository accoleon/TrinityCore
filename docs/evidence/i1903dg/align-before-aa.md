# mplus-compare: 36Q9x2WAbDnG4rBv#28 against lq31

Command: `mplus-compare align --ref 26019547 --ours /home/accoleon/.claude-personal/jobs/25936b7b/tmp/lq31.sqlite --party aa --on 245855 --watch 241816 --window 0-150 --span 45 --out /home/accoleon/.claude-personal/jobs/25936b7b/tmp/al/aa --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --json`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 150 s of the key, pets with their owner
- source: abilities: seconds 0 to 36, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Keen-Eyed Striker | log | 25.2 | -6.39 | 74.0 | 80.4 | 24.4k |
| Keen-Eyed Striker | log | 28.6 | -2.93 | 85.9 | 88.9 | 24.4k |
| Keen-Eyed Striker | log | 28.6 | -2.93 | 79.5 | 82.5 | 24.4k |
| Keen-Eyed Striker | log | 73.4 | 41.8 | 85.7 | 43.9 | 24.4k |
| Spirit of Hunger | log | 31.6 | 0.00 | 35.6 | 35.6 | 41.6k |
| Keen-Eyed Striker | lq31 run 4 aa | 39.7 | -5.94 | 93.7 | 99.6 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 aa | 47.2 | 1.57 | 91.5 | 89.9 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 aa | 50.7 | 5.09 | 92.9 | 87.8 | 24.5k |
| Spirit of Hunger | lq31 run 4 aa | 45.6 | 0.00 | 79.3 | 79.3 | 45.2k |

### Druid-Feral: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Curious Yearling, 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Rake, Barkskin, Rake x2 | 0.00 | 0.00 | 802.3 | 7 |
| -5 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours | 3 Earthwhisper Tender | Rip, Shred x2, Skull Bash | 0.00 | 0.00 | 891.0 | 7 |
| 0 | log | 1 Warding Incense | Burn Incense, Tiger Dash, Incarnation: Avatar of Ashamane, Tiger's Fury, Voracious Heart of Ula'tek, Potion of Recklessness, Frantic Frenzy, Primal Wrath, Swipe | 399.2 | 364.0 | 3119.9 | 12 |
| 0 | ours | 2 Spirit of Hunger | Swipe, Incarnation: Avatar of Ashamane, Tiger's Fury, Voracious Heart of Ula'tek, Potion of Recklessness, Prowl, Rake | 116.7 | 72.2 | 784.0 | 16 |
| 5 | log | 1 Spirit of Hunger, 1 Earthwhisper Tender | Ravage, Swipe, Primal Wrath, Ravage, Swipe, Barkskin | 2367.6 | 1943.9 | 15.5k | 18 |
| 5 | ours | 5 Spirit of Hunger | Ferocious Bite x2, Swipe, Frantic Frenzy, Survival Instincts, Primal Wrath | 1261.3 | 1949.0 | 5868.6 | 15 |
| 10 | log | 3 Starvation Effigy, 2 Earthwhisper Tender, 1 Thornclaw Gatherer | Ferocious Bite, Prowl, Rake, Ferocious Bite, Skull Bash x2, Ferocious Bite, Swipe | 787.7 | 2025.7 | 12.1k | 18 |
| 10 | ours | 5 Spirit of Hunger | Shadowmeld, Rake, Heart of the Wild, Rake, Primal Wrath, Swipe, Ravage | 1754.0 | 2559.0 | 10.4k | 18 |
| 15 | log | 3 Spirit of Hunger | Ferocious Bite, Primal Wrath, Remove Corruption, Ravage, Ferocious Bite | 1997.6 | 2270.6 | 9446.9 | 17 |
| 15 | ours | 5 Spirit of Hunger | Swipe, Ravage, Ferocious Bite, Swipe, Ravage | 1982.5 | 2455.6 | 10.6k | 17 |
| 20 | log | 2 Spirit of Hunger | Swipe x2, Ravage, Swipe, Ravage | 1344.3 | 2276.9 | 7390.6 | 15 |
| 20 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Primal Wrath, Swipe, Ravage, Swipe, Ravage | 1408.6 | 2278.5 | 8000.0 | 14 |
| 25 | log | 2 Earthwhisper Tender, 1 Spirit of Hunger | Swipe, Primal Wrath, Swipe, Ferocious Bite, Skull Bash x2, Swipe | 808.8 | 1481.8 | 4843.8 | 13 |
| 25 | ours | 3 Spirit of Hunger | Ferocious Bite, Swipe, Soothe, Ravage, Frenzied Regeneration | 1204.1 | 1602.6 | 4972.4 | 14 |
| 30 | log | 3 Spirit of Hunger | Ferocious Bite, Swipe, Ravage, Tiger's Fury, Primal Wrath, Ravage | 1548.9 | 1943.0 | 5524.3 | 14 |
| 30 | ours | 3 Spirit of Hunger, 2 Territorial Matriarch, 1 Earthwhisper Tender | Ferocious Bite, Primal Wrath, Swipe, Ravage, Skull Bash, Tiger's Fury, Ferocious Bite | 788.6 | 1787.5 | 6056.2 | 14 |
| 35 | log | 2 Territorial Matriarch, 1 Thornclaw Gatherer | Swipe, Shadowmeld, Rake, Ravage, Ferocious Bite, Swipe | 158.6 | 2136.0 | 7117.8 | 14 |
| 35 | ours | 2 Thornclaw Gatherer, 1 Territorial Matriarch | Bear Form, Shred, Ferocious Bite, Soothe, Primal Wrath | 369.6 | 1155.2 | 3757.1 | 14 |
| 40 | log | 3 Thornclaw Gatherer, 3 Earthwhisper Tender | Ferocious Bite, Ravage, Rake x2, Skull Bash x2, Primal Wrath | 0.00 | 1576.0 | 5291.0 | 13 |
| 40 | ours | 3 Starvation Effigy | Swipe x3 | 402.5 | 1051.8 | 4075.0 | 14 |

### Druid-Feral: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 9412.7 | 8552.0 | 12.6k | 12.8k | 59.0k | 46.8k | - | - | - | - | 12.9k |
| Rip | 0 | 0.00 | 1830.2 | 1180.1 | 3804.4 | 3124.5 | 16.9k | 11.7k | 510 | 421.0 | 44.3 | 38.0 | 6565.1 |
| Dreadful Wound | 0 | 0.00 | 542.4 | 273.1 | 1183.9 | 986.6 | 5743.5 | 3327.0 | 203 | 147.0 | 36.8 | 31.2 | 2883.0 |
| Tear | 0 | 0.00 | 476.6 | 260.9 | 931.9 | 957.9 | 4441.4 | 3030.1 | 226 | 187.0 | 25.9 | 22.7 | 1600.9 |
| Rampant Ferocity | 0 | 0.00 | 259.4 | 68.2 | 2622.8 | 2417.5 | 9756.9 | 8683.6 | 193 | 176.0 | 65.5 | 63.5 | 1469.9 |
| Primal Wrath | 5 | 4.00 | 224.1 | 246.2 | 733.1 | 674.6 | 3321.8 | 2196.8 | 72 | 58.0 | 59.4 | 53.8 | 1161.3 |
| Ferocious Bite | 7 | 6.00 | 996.0 | 958.7 | 0.00 | 0.00 | 933.3 | 140.4 | 7 | 6.00 | 275.6 | 183.2 | 830.0 |
| Swipe | 12 | 9.00 | 351.7 | 271.6 | 945.8 | 914.9 | 3819.0 | 3345.2 | 166 | 121.0 | 30.8 | 37.5 | 584.8 |
| Frantic Frenzy | 1 | 1.00 | 1087.0 | 572.0 | 721.3 | 1644.9 | 5765.2 | 4811.5 | 142 | 154.0 | 53.3 | 45.6 | 545.2 |
| Unseen Swipe | 0 | 0.00 | 293.6 | 278.5 | 593.9 | 855.6 | 3007.6 | 2531.9 | 177 | 138.0 | 22.0 | 26.6 | 229.1 |
| Acidbrood Scourge | 0 | 0.00 | 44.1 | 29.3 | 94.9 | 105.9 | 433.2 | 272.8 | 70 | 42.0 | 8.17 | 9.71 | 164.2 |
| Ravage | 7 | 7.00 | 2632.3 | 2233.1 | 911.7 | 960.9 | 3485.1 | 3785.8 | 94 | 105.0 | 74.8 | 66.5 | 49.2 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Barkskin | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Tiger's Fury | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Remove Corruption | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 4 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Prowl | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Avatar of Ashamane | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Tiger Dash | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Burn Incense | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 11.6 | 12.2 | 0.00 | 12.2 | 17.4 | 4 | 5.00 | 6.09 | 5.82 | -4.70 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 5.45 | 6.09 | 0.00 | 6.10 | 11.6 | 32 | 47.0 | 0.38 | 0.36 | -4.90 |
| Twin Claw | 0 | 0.00 | 26.8 | 0.00 | 0.00 | 0.00 | 0.00 | 117.3 | 1 | 2.00 | 26.8 | 58.6 | -90.5 |
| Devour Morsel | 0 | 0.00 | 50.1 | 149.9 | 0.00 | 0.00 | 83.2 | 149.2 | 10 | 12.0 | 13.3 | 24.9 | -165.8 |
| Auto Attack | 0 | 0.00 | 585.2 | 853.8 | 0.00 | 0.00 | 188.0 | 123.2 | 61 | 63.0 | 12.7 | 15.5 | -203.8 |
| Void Eruption | 0 | 0.00 | 13.2 | 52.9 | 35.4 | 131.3 | 117.1 | 464.1 | 28 | 85.0 | 5.92 | 7.63 | -482.6 |
| Rake | 1 | 3.00 | 0.00 | 1106.5 | 0.00 | 0.00 | 974.1 | 2117.7 | 13 | 71.0 | 74.9 | 45.4 | -2250.1 |

### Monk-Brewmaster: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 2 Thornclaw Gatherer | Keg Smash, Breath of Fire, Roll, Blackout Kick, Celestial Infusion | 0.00 | 30.8 | 99.3 | 4 |
| -10 | ours | 1 Keen-Eyed Striker | Keg Smash | 0.00 | 24.3 | 109.1 | 8 |
| -5 | log | 1 Territorial Matriarch | Keg Smash, Tiger's Lust, Roll, Breath of Fire, Purifying Brew | 0.00 | 42.4 | 374.3 | 8 |
| -5 | ours | 1 Spirit of Hunger | Purifying Brew, Spinning Crane Kick x2, Keg Smash, Voracious Heart of Ula'tek, Purifying Brew | 0.00 | 66.4 | 70.7 | 6 |
| 0 | log | 4 Spirit of Hunger | Voracious Heart of Ula'tek, Invoke Niuzao, the Black Ox, Light's Potential, Provoke, Keg Smash, Blackout Kick, Breath of Fire, Purifying Brew, Tiger Palm | 826.0 | 265.5 | 2659.2 | 16 |
| 0 | ours | 3 Spirit of Hunger, 1 Curious Yearling | Black Ox Brew, Light's Potential, Purifying Brew, Invoke Niuzao, the Black Ox, Celestial Infusion, Blackout Kick, Leg Sweep, Breath of Fire | 208.4 | 216.0 | 1004.2 | 10 |
| 5 | log | 3 Spirit of Hunger | Keg Smash, Celestial Infusion, Harpoon, Chi Burst, Blackout Kick, Breath of Fire, Purifying Brew, Tiger Palm | 564.7 | 700.9 | 3844.3 | 18 |
| 5 | ours | 4 Starvation Effigy, 1 Spirit of Hunger, 1 Keen-Eyed Striker | Keg Smash, Provoke, Purifying Brew, Blackout Kick, Tiger Palm, Breath of Fire, Keg Smash | 580.5 | 934.7 | 2745.3 | 15 |
| 10 | log | 3 Spirit of Hunger, 1 Keen-Eyed Striker | Keg Smash, Blackout Kick, Purifying Brew, Black Ox Brew, Breath of Fire, Tiger Palm, Keg Smash | 598.4 | 857.3 | 2550.4 | 18 |
| 10 | ours | 3 Starvation Effigy, 1 Spirit of Hunger | Blackout Kick, Purifying Brew, Celestial Infusion, Spear Hand Strike, Breath of Fire, Purifying Brew, Keg Smash, Breath of Fire | 221.5 | 535.8 | 2741.7 | 18 |
| 15 | log | 3 Spirit of Hunger | Blackout Kick, Breath of Fire, Purifying Brew, Tiger Palm, Keg Smash, Purifying Brew, Celestial Infusion | 1145.1 | 822.1 | 3446.0 | 17 |
| 15 | ours | 4 Spirit of Hunger | Purifying Brew, Blackout Kick, Tiger Palm, Purifying Brew, Keg Smash, Breath of Fire, Purifying Brew, Celestial Infusion, Fortifying Brew | 958.2 | 914.1 | 3934.4 | 17 |
| 20 | log | 3 Spirit of Hunger, 1 Territorial Matriarch | Blackout Kick, Breath of Fire, Tiger Palm, Purifying Brew, Paralysis, Keg Smash | 968.9 | 904.0 | 2592.9 | 15 |
| 20 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Paralysis, Purifying Brew, Blackout Kick, Tiger Palm, Purifying Brew, Keg Smash, Breath of Fire, Purifying Brew | 682.7 | 668.3 | 2400.3 | 14 |
| 25 | log | 3 Spirit of Hunger | Purifying Brew, Blackout Kick, Celestial Infusion, Breath of Fire, Tiger Palm, Keg Smash | 748.3 | 555.8 | 2206.3 | 13 |
| 25 | ours | 4 Spirit of Hunger | Blackout Kick, Tiger Palm, Purifying Brew, Black Ox Brew, Purifying Brew, Celestial Infusion, Keg Smash, Purifying Brew, Breath of Fire | 774.4 | 795.5 | 2103.3 | 14 |
| 30 | log | 4 Spirit of Hunger | Fortifying Brew, Blackout Kick, Breath of Fire, Purifying Brew, Tiger Palm, Keg Smash, Blackout Kick | 827.4 | 563.6 | 2183.9 | 14 |
| 30 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Blackout Kick, Keg Smash, Purifying Brew, Breath of Fire, Purifying Brew, Tiger Palm, Blackout Kick, Purifying Brew | 612.0 | 764.6 | 2659.3 | 14 |
| 35 | log | 2 Thornclaw Gatherer, 1 Spirit of Hunger, 1 Keen-Eyed Striker | Touch of Death, Breath of Fire, Tiger Palm, Provoke, Blackout Kick | 1134.4 | 224.6 | 983.0 | 14 |
| 35 | ours | 3 Territorial Matriarch, 1 Thornclaw Gatherer | Celestial Infusion, Keg Smash, Purifying Brew, Breath of Fire, Keg Smash, Purifying Brew, Blackout Kick | 221.8 | 434.4 | 1888.1 | 14 |
| 40 | log | 4 Thornclaw Gatherer | Tiger Palm, Purifying Brew, Keg Smash, Breath of Fire, Blackout Kick, Tiger Palm, Purifying Brew | 0.00 | 465.0 | 1742.7 | 13 |
| 40 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Spear Hand Strike, Stoneform, Breath of Fire, Expel Harm, Chi Burst, Keg Smash, Purifying Brew, Blackout Kick, Tiger Palm, Purifying Brew | 686.3 | 921.5 | 2777.1 | 14 |

### Monk-Brewmaster: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 6813.0 | 4066.6 | 4685.9 | 4874.0 | 19.5k | 17.7k | - | - | - | - | 4390.7 |
| Chi Burst | 1 | 0.00 | 45.7 | 0.00 | 101.4 | 0.00 | 1220.6 | 0.00 | 17 | 0.00 | 80.5 | - | 1367.7 |
| Overwhelming Force | 0 | 0.00 | 350.2 | 230.9 | 837.8 | 599.2 | 3124.1 | 2173.7 | 189 | 166.0 | 22.8 | 18.1 | 1308.4 |
| Touch of Death | 1 | 0.00 | 1120.7 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 1120.7 | - | 1120.7 |
| Stomp | 0 | 0.00 | 98.1 | 59.8 | 296.8 | 156.5 | 1303.3 | 459.0 | 76 | 38.0 | 22.3 | 17.8 | 1022.8 |
| Tiger Palm | 7 | 5.00 | 1847.5 | 892.3 | 0.00 | 0.00 | 0.00 | 156.3 | 7 | 5.00 | 263.9 | 209.7 | 798.9 |
| Coalescence | 0 | 0.00 | 295.8 | 201.1 | 277.5 | 92.6 | 921.8 | 560.0 | 419 | 318.0 | 3.57 | 2.68 | 641.3 |
| Keg Smash | 8 | 7.00 | 484.1 | 261.2 | 399.9 | 366.3 | 1366.5 | 1250.4 | 107 | 101.0 | 21.0 | 18.6 | 372.6 |
| Blackout Kick | 8 | 8.00 | 413.5 | 273.3 | 272.3 | 117.8 | 765.9 | 775.8 | 24 | 24.0 | 60.5 | 48.6 | 284.8 |
| Dragonfire Brew | 0 | 0.00 | 102.2 | 75.8 | 230.4 | 231.7 | 1003.3 | 794.1 | 210 | 187.0 | 6.36 | 5.89 | 234.3 |
| Aflame | 0 | 0.00 | 119.5 | 123.7 | 339.3 | 350.1 | 1432.5 | 1298.7 | 481 | 485.0 | 3.93 | 3.65 | 119.0 |
| Empty Barrel | 0 | 0.00 | 287.6 | 319.4 | 184.4 | 318.5 | 808.1 | 572.4 | 20 | 20.0 | 64.0 | 60.5 | 69.8 |
| Fiery Shrapnel | 0 | 0.00 | 53.6 | 41.6 | 58.0 | 44.1 | 217.4 | 190.9 | 107 | 100.0 | 3.08 | 2.77 | 52.5 |
| Rune of Lingering | 0 | 0.00 | 2.37 | 0.70 | 0.00 | 0.00 | 11.6 | 8.07 | 36 | 25.0 | 0.39 | 0.35 | 5.24 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.32 | 6.08 | 0.00 | 0.00 | 18.9 | 18.2 | 4 | 4.00 | 6.31 | 6.08 | 0.93 |
| Paralysis | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purifying Brew | 8 | 16.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Fortifying Brew | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Harpoon | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Provoke | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Light's Potential | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Celestial Infusion | 3 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Invoke Niuzao, the Black Ox | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Black Ox Brew | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Devour Morsel | 0 | 0.00 | 44.4 | 10.3 | 0.00 | 0.00 | 33.1 | 95.7 | 5 | 8.00 | 15.5 | 13.2 | -28.5 |
| Breath of Fire | 7 | 8.00 | 226.9 | 102.7 | 268.3 | 275.2 | 1054.6 | 1211.2 | 311 | 308.0 | 4.98 | 5.16 | -39.2 |
| Auto Attack | 0 | 0.00 | 322.7 | 318.8 | 0.00 | 21.5 | 0.00 | 78.3 | 30 | 30.0 | 10.8 | 14.0 | -95.9 |
| Harmonic Surge | 0 | 0.00 | 557.9 | 627.0 | 700.2 | 1142.4 | 3814.7 | 3759.0 | 102 | 71.0 | 49.7 | 77.9 | -455.8 |
| Aspect of Harmony | 0 | 0.00 | 233.0 | 230.7 | 183.0 | 334.2 | 464.1 | 1245.0 | 331 | 409.0 | 2.66 | 4.43 | -929.8 |
| Special Delivery | 0 | 0.00 | 200.8 | 291.3 | 536.5 | 823.7 | 1976.0 | 3057.4 | 178 | 314.0 | 15.2 | 13.3 | -1459.0 |

### Rogue-Outlaw: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Thornclaw Gatherer, 1 Territorial Matriarch, 1 Earthwhisper Tender | Pistol Shot x3 | 0.00 | 0.00 | 138.4 | 4 |
| -10 | ours | 4 Territorial Matriarch | Pistol Shot, Dispatch, Feint, Sinister Strike, Blade Flurry, Dispatch | 0.00 | 0.00 | 470.0 | 2 |
| -5 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Pistol Shot, Kick, Blade Flurry x2, Feint, Roll the Bones, Blade Rush | 0.00 | 0.00 | 535.0 | 6 |
| -5 | ours | 5 Territorial Matriarch | Dispatch, Pistol Shot, Coup de Grace, Blade Rush, Sinister Strike | 0.00 | 0.00 | 761.7 | 1 |
| 0 | log | 4 Spirit of Hunger | Between the Eyes x2, Liquid Luster, Adrenaline Rush, Between the Eyes, Killing Spree, Between the Eyes | 1455.7 | 418.9 | 5459.1 | 12 |
| 0 | ours | 2 Spirit of Hunger, 1 Keen-Eyed Striker | Blind, Between the Eyes, Liquid Luster, Adrenaline Rush, Tricks of the Trade, Roll the Bones, Killing Spree | 207.8 | 334.4 | 1157.3 | 11 |
| 5 | log | 2 Spirit of Hunger | Roll the Bones, Blade Flurry x2, Between the Eyes, Blade Rush, Preparation | 745.5 | 494.6 | 4039.2 | 18 |
| 5 | ours | 2 Earthwhisper Tender, 1 Spirit of Hunger | Between the Eyes, Preparation, Stoneform, Blade Flurry, Blade Rush, Feint, Killing Spree | 1188.2 | 1821.6 | 6032.8 | 16 |
| 10 | log | 6 Spirit of Hunger | Blade Rush, Blade Flurry x2, Between the Eyes, Sinister Strike, Coup de Grace, Sprint, Pistol Shot x2 | 2126.2 | 1818.1 | 6490.7 | 18 |
| 10 | ours | 4 Spirit of Hunger, 1 Thornclaw Gatherer | Pistol Shot, Between the Eyes, Sinister Strike, Pistol Shot, Coup de Grace, Roll the Bones, Feint | 1645.7 | 1061.5 | 5502.6 | 18 |
| 15 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Dispatch, Adrenaline Rush, Killing Spree, Roll the Bones, Between the Eyes x2, Kick | 2197.9 | 3527.9 | 7587.7 | 17 |
| 15 | ours | 5 Spirit of Hunger, 1 Territorial Matriarch | Blade Flurry, Dispatch, Sinister Strike, Dispatch, Adrenaline Rush, Between the Eyes x2, Kick, Shiv | 1326.3 | 1126.1 | 4453.3 | 17 |
| 20 | log | 4 Spirit of Hunger, 1 Territorial Matriarch | Blade Rush, Between the Eyes, Blade Flurry x2, Between the Eyes, Sinister Strike, Shiv | 1789.1 | 1211.6 | 7391.0 | 15 |
| 20 | ours | 5 Spirit of Hunger | Blade Rush, Blade Flurry, Dispatch, Pistol Shot, Dispatch, Sinister Strike | 1334.4 | 1550.4 | 5039.8 | 14 |
| 25 | log | 5 Spirit of Hunger | Between the Eyes, Pistol Shot x2, Sinister Strike, Coup de Grace, Sprint, Blade Flurry x2 | 2007.9 | 1308.4 | 5621.1 | 13 |
| 25 | ours | 6 Spirit of Hunger | Sinister Strike, Pistol Shot, Sinister Strike, Dispatch, Feint, Between the Eyes x2 | 1248.9 | 1296.8 | 3608.9 | 14 |
| 30 | log | 8 Spirit of Hunger | Dispatch, Pistol Shot x2, Sinister Strike, Dispatch, Pistol Shot x2, Between the Eyes | 1530.4 | 1004.0 | 3698.9 | 13 |
| 30 | ours | 3 Territorial Matriarch, 2 Spirit of Hunger | Between the Eyes, Cloak of Shadows, Blade Flurry, Pistol Shot, Dispatch, Tricks of the Trade, Blade Rush, Pistol Shot | 1029.3 | 1525.1 | 4979.7 | 14 |
| 35 | log | 3 Territorial Matriarch, 1 Spirit of Hunger, 1 Earthwhisper Tender | Blade Rush, Kick, Sinister Strike, Dispatch, Blade Flurry x2, Dispatch | 24.7 | 746.6 | 2227.3 | 13 |
| 35 | ours | 2 Territorial Matriarch | Dispatch, Sinister Strike, Crimson Vial, Evasion, Feint | 140.4 | 419.1 | 1513.1 | 14 |
| 40 | log | 3 Keen-Eyed Striker, 1 Thornclaw Gatherer | Feint, Sinister Strike x2, Dispatch, Sinister Strike | 0.00 | 704.4 | 1464.9 | 13 |
| 40 | ours |  |  | 10.2 | 30.5 | 139.5 | 14 |

### Rogue-Outlaw: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 11.9k | 7985.8 | 9809.3 | 8746.9 | 40.4k | 30.9k | - | - | - | - | 14.5k |
| Blade Flurry | 8 | 4.00 | 981.4 | 913.0 | 7558.3 | 7063.0 | 31.7k | 24.5k | 1722 | 1547.0 | 23.4 | 21.0 | 7846.9 |
| Blade Rush | 4 | 3.00 | 326.0 | 231.2 | 873.4 | 506.3 | 3436.7 | 1867.8 | 49 | 37.0 | 94.6 | 70.4 | 2030.8 |
| Main Gauche | 0 | 0.00 | 1767.3 | 687.7 | 161.9 | 215.7 | 590.5 | 383.5 | 48 | 38.0 | 52.5 | 33.9 | 1232.8 |
| Between the Eyes | 12 | 8.00 | 2276.5 | 1275.9 | 0.00 | 0.00 | 0.00 | 0.00 | 12 | 8.00 | 189.7 | 159.5 | 1000.6 |
| Killing Spree | 2 | 2.00 | 1149.4 | 683.6 | 385.3 | 260.5 | 1231.1 | 891.1 | 32 | 30.0 | 86.4 | 61.2 | 930.7 |
| Instant Poison | 0 | 0.00 | 201.4 | 153.1 | 313.2 | 253.8 | 1461.4 | 1006.5 | 619 | 544.0 | 3.19 | 2.60 | 562.6 |
| Unseen Blade | 0 | 0.00 | 703.7 | 294.6 | 0.00 | 0.00 | 0.00 | 70.9 | 8 | 7.00 | 88.0 | 52.2 | 338.2 |
| Venomfang Burst | 0 | 0.00 | 68.0 | 53.8 | 218.5 | 143.3 | 769.5 | 583.8 | 178 | 145.0 | 5.93 | 5.39 | 275.1 |
| Void Eruption | 0 | 0.00 | 82.4 | 35.7 | 175.3 | 146.4 | 640.1 | 449.8 | 104 | 79.0 | 8.63 | 8.00 | 265.8 |
| Dispatch (Coup de Grace) | 0 | 0.00 | 502.0 | 262.4 | 0.00 | 0.00 | 0.00 | 0.00 | 6 | 3.00 | 83.7 | 87.5 | 239.6 |
| Breath of Corruption | 0 | 0.00 | 112.5 | 73.9 | 78.8 | 0.00 | 46.9 | 20.6 | 6 | 3.00 | 39.7 | 31.5 | 143.7 |
| Perfected Guillotine | 0 | 0.00 | 343.1 | 260.3 | 0.00 | 0.00 | 313.5 | 324.3 | 6 | 5.00 | 109.4 | 116.9 | 72.0 |
| Venomfang | 0 | 0.00 | 68.3 | 35.3 | 35.8 | 0.00 | 57.5 | 75.8 | 59 | 46.0 | 2.74 | 2.42 | 50.4 |
| Sinister Strike | 4 | 5.00 | 230.2 | 195.5 | 0.00 | 0.00 | 0.00 | 0.00 | 8 | 10.0 | 28.8 | 19.5 | 34.8 |
| Shiv | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 23.1 | 6.54 | 1 | 1.00 | 23.1 | 6.54 | 16.5 |
| Roll the Bones | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sprint | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Preparation | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Adrenaline Rush | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 6.44 | 2.94 | 0.00 | 17.4 | 13.9 | 55 | 57.0 | 0.37 | 0.36 | -0.03 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 17.2 | 5.89 | 0.00 | 35.5 | 28.6 | 7 | 8.00 | 5.92 | 5.72 | -4.32 |
| Pistol Shot | 8 | 6.00 | 793.5 | 668.2 | 0.00 | 0.00 | 0.00 | 208.6 | 12 | 18.0 | 66.1 | 48.7 | -83.2 |
| Scoundrel Strike | 0 | 0.00 | 241.8 | 252.5 | 0.00 | 0.00 | 0.00 | 81.4 | 5 | 7.00 | 48.4 | 47.7 | -92.0 |
| Dispatch | 3 | 6.00 | 609.0 | 647.9 | 0.00 | 0.00 | 0.00 | 107.8 | 3 | 6.00 | 203.0 | 125.9 | -146.7 |
| Auto Attack | 0 | 0.00 | 1420.9 | 1237.6 | 0.00 | 157.8 | 34.9 | 290.5 | 128 | 124.0 | 11.4 | 13.6 | -230.1 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Gather Berries, Spirit Walk | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  | Soulcoiler Ritual Vessel, Healing Stream Totem x2 | 0.00 | 0.00 | 39.8 | 2 |
| -5 | log |  | Surging Totem, Nature's Swiftness, Stormstream Totem, Chain Heal | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  | Riptide x2, Nature's Swiftness | 0.00 | 36.3 | 115.9 | 4 |
| 0 | log |  | Riptide, Unleash Life, Bloodlust, Healing Wave | 30.1 | 62.7 | 170.3 | 9 |
| 0 | ours | 1 Spirit of Hunger | Chain Lightning, Astral Shift, Capacitor Totem, Bloodlust, Stormstream Totem, Surging Totem, Riptide | 46.1 | 0.00 | 136.0 | 5 |
| 5 | log | 1 Earthwhisper Tender | Chain Heal, Wind Shear, Riptide, Healing Stream Totem, Chain Heal, Riptide, Astral Shift | 31.0 | 30.5 | 361.2 | 14 |
| 5 | ours |  | Chain Heal x2, Healing Tide Totem | 63.0 | 45.5 | 327.6 | 12 |
| 10 | log |  | Spiritwalker's Grace, Chain Heal x4, Riptide | 48.7 | 273.4 | 541.3 | 16 |
| 10 | ours |  | Unleash Life, Healing Stream Totem, Riptide, Purify Spirit, Healing Wave | 0.00 | 62.5 | 389.9 | 14 |
| 15 | log |  | Chain Heal, Healing Wave, Totemic Projection, Healing Stream Totem, Chain Heal | 24.6 | 100.2 | 827.2 | 16 |
| 15 | ours |  | Chain Heal, Riptide, Chain Heal x2 | 20.6 | 41.7 | 239.0 | 17 |
| 20 | log |  | Riptide, Healing Wave, Purify Spirit, Healing Wave | 31.8 | 15.5 | 305.1 | 10 |
| 20 | ours |  | Chain Heal, Purify Spirit, Riptide, Chain Heal | 30.9 | 93.4 | 186.3 | 9 |
| 25 | log |  | Surging Totem, Riptide, Healing Wave x2, Soulcoiler Ritual Vessel | 6.55 | 115.1 | 325.5 | 13 |
| 25 | ours |  | Chain Heal, Healing Stream Totem, Surging Totem | 0.00 | 0.00 | 0.00 | 0 |
| 30 | log |  | Healing Stream Totem, Chain Heal, Riptide | 46.1 | 107.9 | 310.8 | 12 |
| 30 | ours |  | Chain Heal, Purify Spirit, Riptide, Chain Heal x2 | 39.3 | 106.8 | 438.6 | 14 |
| 35 | log |  | Healing Wave, Unleash Life, Blood Fury, Healing Tide Totem, Chain Heal, Riptide | 15.2 | 109.5 | 336.3 | 12 |
| 35 | ours |  | Riptide, Chain Heal, Spirit Link Totem, Unleash Life, Healing Wave, Healing Surge | 29.9 | 165.2 | 286.2 | 12 |
| 40 | log | 1 Territorial Matriarch | Chain Lightning, Liquid Luster, Totemic Projection, Stormstream Totem, Chain Heal, Riptide | 0.00 | 204.5 | 427.5 | 11 |
| 40 | ours |  | Riptide, Concentrated Silvermoon Health Potion, Purify Spirit, Chain Heal, Healing Stream Totem, Blood Fury | 2.96 | 58.4 | 274.8 | 14 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 234.2 | 199.9 | 735.8 | 349.8 | 2887.8 | 1717.5 | - | - | - | - | 1590.6 |
| Acid Rain | 0 | 0.00 | 218.5 | 138.5 | 667.9 | 306.7 | 2714.7 | 1491.3 | 165 | 96.0 | 21.8 | 20.2 | 1664.5 |
| Void Eruption | 0 | 0.00 | 15.8 | 15.3 | 67.9 | 43.1 | 173.1 | 133.7 | 57 | 44.0 | 4.50 | 4.37 | 64.6 |
| Riptide | 7 | 6.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 3 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spiritwalker's Grace | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Bloodlust | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wind Shear | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 1 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 7 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Astral Shift | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 9 | 11.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soulcoiler Ritual Vessel | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Auto Attack | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.54 | 0 | 1.00 | - | 0.54 | -0.54 |
| Chain Lightning | 0 | 1.00 | 0.00 | 46.1 | 0.00 | 0.00 | 0.00 | 91.9 | 0 | 3.00 | - | 46.0 | -138.0 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Thornclaw Gatherer | Overpower | 0.00 | 0.00 | 263.4 | 2 |
| -10 | ours | 3 Thornclaw Gatherer | Execute, Pummel, Overpower, Cleave | 0.00 | 0.00 | 2058.3 | 7 |
| -5 | log | 1 Thornclaw Gatherer | Mortal Strike | 0.00 | 0.00 | 87.1 | 1 |
| -5 | ours | 3 Territorial Matriarch | Cleave, Mortal Strike, Heroic Strike | 0.00 | 0.00 | 600.6 | 8 |
| 0 | log | 1 Thornclaw Gatherer, 1 Spirit of Hunger | Cleave, Overpower, Mortal Strike, Die by the Sword, Battle Stance, Liquid Luster, Cleave | 389.7 | 277.2 | 1149.5 | 12 |
| 0 | ours | 1 Keen-Eyed Striker, 1 Spirit of Hunger, 1 Territorial Matriarch | Storm Bolt, Cleave, Shadowmeld, Spell Reflection, Execute, Liquid Luster, Sweeping Strikes, Execute | 176.6 | 264.0 | 1963.4 | 16 |
| 5 | log | 5 Spirit of Hunger | Colossus Smash, Avatar, Spell Reflection, Bladestorm, Mortal Strike x5, Cleave | 1670.4 | 857.0 | 6502.0 | 18 |
| 5 | ours | 1 Earthwhisper Tender, 1 Spirit of Hunger | Colossus Smash, Avatar, Pummel, Bladestorm, Defensive Stance, Cleave | 999.0 | 1064.6 | 4307.9 | 18 |
| 10 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Execute x2, Cleave, Pummel, Overpower, Execute, Cleave | 2598.1 | 1521.4 | 9849.8 | 18 |
| 10 | ours | 7 Spirit of Hunger | Execute, Overpower, Cleave, Overpower x2, Cleave, Execute | 1348.2 | 1076.9 | 6428.0 | 18 |
| 15 | log | 5 Spirit of Hunger | Overpower x2, Cleave, Execute, Bladestorm, Mortal Strike x2 | 2001.6 | 1709.6 | 6762.0 | 17 |
| 15 | ours | 6 Spirit of Hunger | Overpower, Battle Stance, Cleave, Mortal Strike, Overpower, Cleave, Execute | 1915.5 | 1727.2 | 4370.6 | 17 |
| 20 | log | 5 Spirit of Hunger | Mortal Strike x3, Cleave, Sweeping Strikes, Execute x2, Cleave | 2042.2 | 1539.6 | 5883.2 | 15 |
| 20 | ours | 6 Spirit of Hunger | Overpower, Cleave, Execute, Overpower, Cleave, Overpower | 1746.6 | 1235.4 | 4191.5 | 14 |
| 25 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Overpower, Mortal Strike, Cleave, Execute, Pummel, Overpower, Spell Reflection, Cleave | 1994.8 | 1007.6 | 5181.0 | 13 |
| 25 | ours | 5 Spirit of Hunger, 1 Curious Yearling | Mortal Strike, Cleave, Pummel, Execute, Slam, Cleave, Defensive Stance, Spell Reflection, Execute | 1113.0 | 412.0 | 1185.7 | 14 |
| 30 | log | 6 Spirit of Hunger | Execute, Bladestorm, Mortal Strike x4, Rallying Cry, Mortal Strike | 2131.9 | 1403.4 | 5642.2 | 14 |
| 30 | ours | 1 Territorial Matriarch | Rallying Cry, Execute, Bladestorm | 532.2 | 894.7 | 3605.8 | 14 |
| 35 | log | 3 Thornclaw Gatherer | Cleave, Overpower, Execute, Cleave, Colossus Smash, Execute | 467.5 | 929.5 | 3896.1 | 13 |
| 35 | ours | 4 Territorial Matriarch, 1 Starvation Effigy | Sweeping Strikes, Cleave, Charge, Overpower, Colossus Smash, Concentrated Silvermoon Health Potion, Execute | 538.7 | 860.8 | 3404.5 | 14 |
| 40 | log | 2 Thornclaw Gatherer, 2 Earthwhisper Tender | Cleave, Overpower x2, Cleave, Execute, Pummel | 0.00 | 1994.2 | 6485.4 | 13 |
| 40 | ours | 6 Territorial Matriarch | Battle Stance, Cleave, Execute, Overpower, Cleave, Overpower, Mortal Strike | 327.7 | 907.0 | 5009.2 | 14 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.3k | 7894.7 | 8471.5 | 6824.1 | 41.7k | 26.6k | - | - | - | - | 22.1k |
| Bladestorm | 3 | 2.00 | 1043.4 | 484.0 | 2790.3 | 1477.7 | 12.4k | 4967.6 | 447 | 234.0 | 36.2 | 29.6 | 9265.3 |
| Reap the Storm | 0 | 0.00 | 607.1 | 446.6 | 1855.4 | 1255.4 | 7659.9 | 4570.2 | 119 | 88.0 | 85.1 | 71.3 | 3850.2 |
| Heroic Strike | 0 | 0.00 | 1564.8 | 565.4 | 0.00 | 0.00 | 1307.1 | 546.6 | 12 | 5.00 | 239.3 | 222.4 | 1759.9 |
| Execute | 8 | 9.00 | 1626.8 | 610.1 | 0.00 | 77.9 | 1871.4 | 1071.6 | 16 | 14.0 | 218.6 | 125.7 | 1738.6 |
| Cleave | 11 | 10.0 | 521.9 | 330.4 | 1253.9 | 1084.0 | 5280.1 | 3991.6 | 145 | 141.0 | 48.7 | 38.3 | 1649.8 |
| Perfected Guillotine | 0 | 0.00 | 400.8 | 140.9 | 105.9 | 37.4 | 1127.8 | 262.7 | 12 | 7.00 | 136.2 | 63.0 | 1193.5 |
| Mortal Strike | 17 | 2.00 | 2160.6 | 1007.0 | 0.00 | 104.8 | 333.5 | 457.5 | 19 | 12.0 | 131.3 | 130.8 | 924.7 |
| Slayer's Strike | 0 | 0.00 | 1919.7 | 1222.5 | 0.00 | 0.00 | 0.00 | 97.6 | 15 | 14.0 | 128.0 | 94.3 | 599.6 |
| Concussive Slam | 0 | 0.00 | 0.00 | 13.3 | 461.8 | 412.7 | 1879.9 | 1430.6 | 128 | 148.0 | 18.3 | 12.5 | 485.1 |
| Auto Attack | 0 | 0.00 | 1023.5 | 596.0 | 0.00 | 0.00 | 48.2 | 150.8 | 26 | 22.0 | 41.2 | 33.9 | 324.8 |
| Spell Reflection | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 309.3 | 0.00 | 1 | 0.00 | 309.3 | - | 309.3 |
| Deep Wounds | 0 | 0.00 | 628.3 | 401.3 | 0.00 | 88.4 | 442.8 | 296.5 | 101 | 101.0 | 10.6 | 7.78 | 284.9 |
| Void Eruption | 0 | 0.00 | 62.4 | 32.0 | 97.4 | 56.3 | 449.1 | 236.3 | 81 | 53.0 | 7.52 | 6.12 | 284.3 |
| Rend | 0 | 0.00 | 176.5 | 118.3 | 403.8 | 333.0 | 1702.3 | 1547.1 | 272 | 296.0 | 8.39 | 6.75 | 284.2 |
| Colossus Smash | 1 | 1.00 | 15.6 | 0.00 | 15.4 | 0.00 | 333.0 | 101.1 | 14 | 4.00 | 26.0 | 25.3 | 262.9 |
| Fatal Mark | 0 | 0.00 | 249.3 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 2 | 0.00 | 124.6 | - | 249.3 |
| Acidbrood Scourge | 0 | 0.00 | 43.4 | 24.9 | 104.9 | 79.4 | 409.7 | 217.5 | 56 | 35.0 | 9.96 | 9.19 | 236.2 |
| Venomfang Burst | 0 | 0.00 | 55.1 | 40.6 | 142.6 | 163.4 | 620.2 | 569.7 | 162 | 175.0 | 5.05 | 4.42 | 44.2 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 5.07 | 0.00 | 5.64 | 52.7 | 16.3 | 9 | 5.00 | 5.86 | 5.40 | 25.7 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 2.82 | 0.00 | 2.82 | 19.7 | 9.15 | 54 | 42.0 | 0.37 | 0.35 | 4.95 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rallying Cry | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 0.00 | 0.00 | 3.44 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 1.00 | - | 3.44 | -3.44 |
| Storm Bolt | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 3.49 | 0.00 | 0.00 | 0 | 1.00 | - | 3.49 | -3.49 |
| Venomfang | 0 | 0.00 | 38.7 | 54.6 | 21.6 | 11.3 | 61.1 | 60.2 | 59 | 62.0 | 2.06 | 2.03 | -4.74 |
| Slam | 0 | 1.00 | 553.4 | 643.6 | 40.0 | 160.9 | 413.1 | 252.3 | 10 | 12.0 | 100.6 | 88.1 | -50.3 |
| Rotten Supplies | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 309.5 | 0 | 1.00 | - | 309.5 | -309.5 |
| Overpower | 6 | 8.00 | 568.1 | 973.1 | 75.5 | 215.2 | 823.6 | 914.4 | 12 | 14.0 | 122.3 | 150.2 | -635.5 |
| Dreadnaught | 0 | 0.00 | 37.1 | 178.7 | 1103.1 | 1254.4 | 4159.3 | 4534.1 | 136 | 203.0 | 39.0 | 29.4 | -667.8 |


