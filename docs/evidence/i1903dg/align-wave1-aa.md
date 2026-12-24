# mplus-compare: 36Q9x2WAbDnG4rBv#28 against w1

Command: `mplus-compare align --ref 26019547 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/bots-events.sqlite --party aa --on 245855 --watch 241816 --window 0-150 --span 45 --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --out /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/al/aa`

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
| Keen-Eyed Striker | w1 run 5 aa | 25.0 | -18.6 | 83.5 | 102.1 | 24.5k |
| Keen-Eyed Striker | w1 run 5 aa | 25.0 | -18.6 | 81.5 | 100.0 | 24.5k |
| Keen-Eyed Striker | w1 run 5 aa | 33.2 | -10.4 | 73.9 | 84.2 | 24.5k |
| Spirit of Hunger | w1 run 5 aa | 43.6 | 0.00 | 75.2 | 75.2 | 44.4k |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| Druid-Feral | log | 81.0k | 9412.7 | 9 | 0.11 | Earthwhisper Tender 33%, Starvation Effigy 33%, Warding Incense 11% |
| Druid-Feral | w1 run 5 aa | 72.1k | 7646.6 | 13 | 0.38 | Spirit of Hunger 38%, Starvation Effigy 31%, Earthwhisper Tender 23% |
| Monk-Brewmaster | log | 31.0k | 6813.0 | 11 | 0.91 | Spirit of Hunger 91%, Keen-Eyed Striker 9% |
| Monk-Brewmaster | w1 run 5 aa | 33.6k | 5061.0 | 12 | 0.50 | Spirit of Hunger 50%, Starvation Effigy 33%, Keen-Eyed Striker 8% |
| Rogue-Outlaw | log | 62.1k | 11.9k | 12 | 1.00 | Spirit of Hunger 100% |
| Rogue-Outlaw | w1 run 5 aa | 34.5k | 4333.4 | 5 | 0.00 | Earthwhisper Tender 100% |
| Shaman-Restoration | log | 3857.8 | 234.2 | 1 | 0.00 | Earthwhisper Tender 100% |
| Shaman-Restoration | w1 run 5 aa | 3351.2 | 217.7 | 0 | 0.00 |  |
| Warrior-Arms | log | 63.4k | 13.3k | 12 | 0.83 | Spirit of Hunger 83%, Thornclaw Gatherer 8%, Earthwhisper Tender 8% |
| Warrior-Arms | w1 run 5 aa | 51.2k | 9270.3 | 12 | 0.75 | Spirit of Hunger 75%, Starvation Effigy 25% |

### Druid-Feral: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 3 Keen-Eyed Striker | Frenzied Regeneration, Barkskin, Survival Instincts, Rake, Swipe, Ravage | 0.00 | 440.8 | 853.7 | 16 |
| -5 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours | 1 Keen-Eyed Striker | Swipe, Shadowmeld | 0.00 | 195.7 | 616.9 | 16 |
| 0 | log | 1 Warding Incense | Burn Incense, Tiger Dash, Incarnation: Avatar of Ashamane, Tiger's Fury, Voracious Heart of Ula'tek, Potion of Recklessness, Frantic Frenzy, Primal Wrath, Swipe | 399.2 | 364.0 | 3119.9 | 12 |
| 0 | ours | 3 Earthwhisper Tender | Rake, Incarnation: Avatar of Ashamane, Tiger's Fury, Voracious Heart of Ula'tek, Potion of Recklessness, Prowl, Skull Bash, Shred | 0.00 | 229.3 | 877.5 | 14 |
| 5 | log | 1 Spirit of Hunger, 1 Earthwhisper Tender | Ravage, Swipe, Primal Wrath, Ravage, Swipe, Barkskin | 2367.6 | 1943.9 | 15.5k | 18 |
| 5 | ours | 4 Starvation Effigy, 1 Spirit of Hunger | Primal Wrath, Frantic Frenzy, Primal Wrath, Swipe, Ravage | 971.5 | 2350.7 | 11.0k | 18 |
| 10 | log | 3 Starvation Effigy, 2 Earthwhisper Tender, 1 Thornclaw Gatherer | Ferocious Bite, Prowl, Rake, Ferocious Bite, Skull Bash x2, Ferocious Bite, Swipe | 787.7 | 2025.7 | 12.1k | 18 |
| 10 | ours | 4 Spirit of Hunger, 1 Thornclaw Gatherer | Swipe, Ravage, Ferocious Bite, Swipe, Primal Wrath | 1575.2 | 3352.9 | 13.2k | 18 |
| 15 | log | 3 Spirit of Hunger | Ferocious Bite, Primal Wrath, Remove Corruption, Ravage, Ferocious Bite | 1997.6 | 2270.6 | 9446.9 | 17 |
| 15 | ours | 4 Spirit of Hunger | Swipe, Ravage, Ferocious Bite x2, Soothe | 1642.8 | 2353.4 | 9587.0 | 17 |
| 20 | log | 2 Spirit of Hunger | Swipe x2, Ravage, Swipe, Ravage | 1344.3 | 2276.9 | 7390.6 | 15 |
| 20 | ours | 5 Spirit of Hunger | Ferocious Bite x2, Swipe, Ravage, Primal Wrath | 1446.8 | 1988.8 | 6126.4 | 13 |
| 25 | log | 2 Earthwhisper Tender, 1 Spirit of Hunger | Swipe, Primal Wrath, Swipe, Ferocious Bite, Skull Bash x2, Swipe | 808.8 | 1481.8 | 4843.8 | 13 |
| 25 | ours | 5 Spirit of Hunger | Swipe, Ravage, Swipe, Ravage, Swipe | 1429.2 | 1881.1 | 6213.8 | 13 |
| 30 | log | 3 Spirit of Hunger | Ferocious Bite, Swipe, Ravage, Tiger's Fury, Primal Wrath, Ravage | 1548.9 | 1943.0 | 5524.3 | 14 |
| 30 | ours | 3 Territorial Matriarch, 1 Spirit of Hunger | Ravage, Tiger's Fury, Rake x2, Bear Form, Rake | 545.5 | 1081.5 | 3580.2 | 14 |
| 35 | log | 2 Territorial Matriarch, 1 Thornclaw Gatherer | Swipe, Shadowmeld, Rake, Ravage, Ferocious Bite, Swipe | 158.6 | 2136.0 | 7117.8 | 14 |
| 35 | ours | 3 Territorial Matriarch, 1 Earthwhisper Tender, 1 Thornclaw Gatherer | Primal Wrath, Skull Bash, Bear Form, Rake, Ravage, Rake | 447.6 | 1498.8 | 4843.9 | 14 |
| 40 | log | 3 Thornclaw Gatherer, 3 Earthwhisper Tender | Ferocious Bite, Ravage, Rake x2, Skull Bash x2, Primal Wrath | 0.00 | 1576.0 | 5291.0 | 13 |
| 40 | ours | 3 Starvation Effigy, 1 Spirit of Hunger | Rake x2, Ferocious Bite, Shred, Remove Corruption | 388.9 | 1307.7 | 4858.5 | 14 |

### Druid-Feral: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 9412.7 | 7646.6 | 12.6k | 13.4k | 59.0k | 51.1k | - | - | - | - | 8959.3 |
| Rip | 0 | 0.00 | 1830.2 | 1771.6 | 3804.4 | 3631.1 | 16.9k | 13.7k | 510 | 463.0 | 44.3 | 41.2 | 3483.1 |
| Rampant Ferocity | 0 | 0.00 | 259.4 | 134.3 | 2622.8 | 2137.4 | 9756.9 | 8562.0 | 193 | 165.0 | 65.5 | 65.7 | 1805.4 |
| Tear | 0 | 0.00 | 476.6 | 260.9 | 931.9 | 735.5 | 4441.4 | 3398.2 | 226 | 182.0 | 25.9 | 24.1 | 1455.3 |
| Primal Wrath | 5 | 4.00 | 224.1 | 179.0 | 733.1 | 598.9 | 3321.8 | 2170.2 | 72 | 49.0 | 59.4 | 60.2 | 1330.8 |
| Ferocious Bite | 7 | 5.00 | 996.0 | 1088.7 | 0.00 | 0.00 | 933.3 | 0.00 | 7 | 5.00 | 275.6 | 217.7 | 840.5 |
| Swipe | 12 | 8.00 | 351.7 | 296.1 | 945.8 | 876.2 | 3819.0 | 3229.4 | 166 | 119.0 | 30.8 | 37.0 | 714.8 |
| Dreadful Wound | 0 | 0.00 | 542.4 | 448.2 | 1183.9 | 1565.1 | 5743.5 | 4743.7 | 203 | 205.0 | 36.8 | 33.0 | 712.7 |
| Unseen Swipe | 0 | 0.00 | 293.6 | 217.7 | 593.9 | 679.0 | 3007.6 | 2327.9 | 177 | 157.0 | 22.0 | 20.5 | 670.6 |
| Ravage | 7 | 7.00 | 2632.3 | 1935.9 | 911.7 | 1055.2 | 3485.1 | 3749.3 | 94 | 102.0 | 74.8 | 66.1 | 288.7 |
| Acidbrood Scourge | 0 | 0.00 | 44.1 | 24.7 | 94.9 | 67.2 | 433.2 | 227.9 | 70 | 39.0 | 8.17 | 8.20 | 252.4 |
| Devour Morsel | 0 | 0.00 | 50.1 | 25.0 | 0.00 | 0.00 | 83.2 | 74.9 | 10 | 7.00 | 13.3 | 14.3 | 33.4 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 12.2 | 6.09 | 12.2 | 12.2 | 4 | 3.00 | 6.09 | 6.09 | 6.10 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 6.09 | 3.05 | 6.10 | 5.71 | 32 | 23.0 | 0.38 | 0.38 | 3.42 |
| Burn Incense | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Remove Corruption | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Avatar of Ashamane | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Barkskin | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Tiger Dash | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 4 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Tiger's Fury | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Prowl | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Twin Claw | 0 | 0.00 | 26.8 | 31.7 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 1.00 | 26.8 | 31.7 | -4.96 |
| Rake | 1 | 4.00 | 0.00 | 0.00 | 0.00 | 181.6 | 974.1 | 848.7 | 13 | 32.0 | 74.9 | 32.2 | -56.2 |
| Shred | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 80.1 | 0 | 1.00 | - | 80.1 | -80.1 |
| Auto Attack | 0 | 0.00 | 585.2 | 591.9 | 0.00 | 0.00 | 188.0 | 265.8 | 61 | 67.0 | 12.7 | 12.8 | -84.5 |
| Unseen Slash | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 186.2 | 0 | 6.00 | - | 31.0 | -186.2 |
| Void Eruption | 0 | 0.00 | 13.2 | 26.0 | 35.4 | 78.3 | 117.1 | 248.6 | 28 | 61.0 | 5.92 | 5.78 | -187.2 |
| Frantic Frenzy | 1 | 1.00 | 1087.0 | 614.8 | 721.3 | 1752.3 | 5765.2 | 7245.2 | 142 | 201.0 | 53.3 | 47.8 | -2038.8 |

### Monk-Brewmaster: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 2 Thornclaw Gatherer | Keg Smash, Breath of Fire, Roll, Blackout Kick, Celestial Infusion | 0.00 | 30.8 | 99.3 | 4 |
| -10 | ours | 1 Earthwhisper Tender | Breath of Fire, Purifying Brew | 0.00 | 72.7 | 269.7 | 15 |
| -5 | log | 1 Territorial Matriarch | Keg Smash, Tiger's Lust, Roll, Breath of Fire, Purifying Brew | 0.00 | 42.4 | 374.3 | 8 |
| -5 | ours | 1 Curious Yearling, 1 Keen-Eyed Striker | Celestial Infusion, Keg Smash, Purifying Brew, Voracious Heart of Ula'tek, Light's Potential, Invoke Niuzao, the Black Ox | 0.00 | 211.8 | 862.9 | 15 |
| 0 | log | 4 Spirit of Hunger | Voracious Heart of Ula'tek, Invoke Niuzao, the Black Ox, Light's Potential, Provoke, Keg Smash, Blackout Kick, Breath of Fire, Purifying Brew, Tiger Palm | 826.0 | 265.5 | 2659.2 | 16 |
| 0 | ours | 2 Spirit of Hunger, 1 Keen-Eyed Striker, 1 Curious Yearling | Blackout Kick, Tiger Palm, Purifying Brew, Breath of Fire, Black Ox Brew, Celestial Infusion, Purifying Brew, Keg Smash, Purifying Brew, Blackout Kick | 646.2 | 1074.6 | 3937.0 | 18 |
| 5 | log | 3 Spirit of Hunger | Keg Smash, Celestial Infusion, Harpoon, Chi Burst, Blackout Kick, Breath of Fire, Purifying Brew, Tiger Palm | 564.7 | 700.9 | 3844.3 | 18 |
| 5 | ours | 3 Starvation Effigy | Tiger Palm, Breath of Fire, Purifying Brew, Chi Burst, Purifying Brew, Blackout Kick | 349.3 | 1051.0 | 4625.7 | 17 |
| 10 | log | 3 Spirit of Hunger, 1 Keen-Eyed Striker | Keg Smash, Blackout Kick, Purifying Brew, Black Ox Brew, Breath of Fire, Tiger Palm, Keg Smash | 598.4 | 857.3 | 2550.4 | 18 |
| 10 | ours | 4 Spirit of Hunger | Celestial Infusion, Tiger Palm, Purifying Brew, Keg Smash, Purifying Brew, Blackout Kick, Tiger Palm | 1162.1 | 1138.7 | 3956.4 | 17 |
| 15 | log | 3 Spirit of Hunger | Blackout Kick, Breath of Fire, Purifying Brew, Tiger Palm, Keg Smash, Purifying Brew, Celestial Infusion | 1145.1 | 822.1 | 3446.0 | 17 |
| 15 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Purifying Brew, Breath of Fire, Spear Hand Strike, Keg Smash, Purifying Brew, Blackout Kick, Paralysis, Purifying Brew, Tiger Palm | 761.9 | 803.4 | 3061.7 | 17 |
| 20 | log | 3 Spirit of Hunger, 1 Territorial Matriarch | Blackout Kick, Breath of Fire, Tiger Palm, Purifying Brew, Paralysis, Keg Smash | 968.9 | 904.0 | 2592.9 | 15 |
| 20 | ours | 4 Spirit of Hunger | Black Ox Brew, Purifying Brew, Celestial Infusion, Blackout Kick, Tiger Palm, Purifying Brew, Breath of Fire, Keg Smash | 597.1 | 681.0 | 2071.0 | 13 |
| 25 | log | 3 Spirit of Hunger | Purifying Brew, Blackout Kick, Celestial Infusion, Breath of Fire, Tiger Palm, Keg Smash | 748.3 | 555.8 | 2206.3 | 13 |
| 25 | ours | 4 Spirit of Hunger | Purifying Brew, Blackout Kick, Tiger Palm, Purifying Brew, Celestial Infusion, Breath of Fire, Keg Smash, Purifying Brew | 811.5 | 813.7 | 1721.8 | 14 |
| 30 | log | 4 Spirit of Hunger | Fortifying Brew, Blackout Kick, Breath of Fire, Purifying Brew, Tiger Palm, Keg Smash, Blackout Kick | 827.4 | 563.6 | 2183.9 | 14 |
| 30 | ours | 5 Spirit of Hunger | Blackout Kick, Tiger Palm, Fortifying Brew, Purifying Brew, Breath of Fire, Keg Smash, Blackout Kick, Purifying Brew | 680.5 | 712.1 | 2625.3 | 14 |
| 35 | log | 2 Thornclaw Gatherer, 1 Spirit of Hunger, 1 Keen-Eyed Striker | Touch of Death, Breath of Fire, Tiger Palm, Provoke, Blackout Kick | 1134.4 | 224.6 | 983.0 | 14 |
| 35 | ours | 2 Spirit of Hunger, 1 Territorial Matriarch, 1 Keen-Eyed Striker | Breath of Fire, Tiger Palm, Keg Smash, Purifying Brew, Celestial Infusion, Blackout Kick | 299.5 | 609.9 | 2020.7 | 14 |
| 40 | log | 4 Thornclaw Gatherer | Tiger Palm, Purifying Brew, Keg Smash, Breath of Fire, Blackout Kick, Tiger Palm, Purifying Brew | 0.00 | 465.0 | 1742.7 | 13 |
| 40 | ours | 3 Spirit of Hunger | Purifying Brew, Tiger Palm, Breath of Fire, Purifying Brew, Chi Burst, Blackout Kick, Spear Hand Strike, Black Ox Brew, Purifying Brew, Celestial Infusion | 490.3 | 506.8 | 1771.5 | 13 |

### Monk-Brewmaster: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 6813.0 | 5061.0 | 4685.9 | 6343.1 | 19.5k | 22.2k | - | - | - | - | -2521.9 |
| Coalescence | 0 | 0.00 | 295.8 | 62.5 | 277.5 | 39.4 | 921.8 | 212.6 | 419 | 123.0 | 3.57 | 2.56 | 1180.5 |
| Touch of Death | 1 | 0.00 | 1120.7 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 1120.7 | - | 1120.7 |
| Keg Smash | 8 | 6.00 | 484.1 | 228.1 | 399.9 | 254.8 | 1366.5 | 1077.3 | 107 | 89.0 | 21.0 | 17.5 | 690.4 |
| Stomp | 0 | 0.00 | 98.1 | 55.6 | 296.8 | 233.8 | 1303.3 | 812.8 | 76 | 48.0 | 22.3 | 23.0 | 595.9 |
| Dragonfire Brew | 0 | 0.00 | 102.2 | 42.8 | 230.4 | 184.2 | 1003.3 | 627.0 | 210 | 134.0 | 6.36 | 6.37 | 481.9 |
| Tiger Palm | 7 | 8.00 | 1847.5 | 1422.8 | 0.00 | 0.00 | 0.00 | 175.9 | 7 | 8.00 | 263.9 | 199.8 | 248.8 |
| Aflame | 0 | 0.00 | 119.5 | 110.6 | 339.3 | 352.4 | 1432.5 | 1251.6 | 481 | 449.0 | 3.93 | 3.82 | 176.8 |
| Chi Burst | 1 | 1.00 | 45.7 | 48.9 | 101.4 | 199.8 | 1220.6 | 948.4 | 17 | 17.0 | 80.5 | 70.4 | 170.5 |
| Fiery Shrapnel | 0 | 0.00 | 53.6 | 54.7 | 58.0 | 46.2 | 217.4 | 170.6 | 107 | 89.0 | 3.08 | 3.05 | 57.7 |
| Purifying Brew | 8 | 17.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Fortifying Brew | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Harpoon | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Celestial Infusion | 3 | 4.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Invoke Niuzao, the Black Ox | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Paralysis | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Black Ox Brew | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Light's Potential | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Provoke | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Breath of Fire | 7 | 6.00 | 226.9 | 92.7 | 268.3 | 385.5 | 1054.6 | 1073.2 | 311 | 336.0 | 4.98 | 4.62 | -1.56 |
| Rune of Lingering | 0 | 0.00 | 2.37 | 2.92 | 0.00 | 4.01 | 11.6 | 15.3 | 36 | 61.0 | 0.39 | 0.36 | -8.22 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.32 | 12.6 | 0.00 | 6.33 | 18.9 | 31.6 | 4 | 8.00 | 6.31 | 6.31 | -25.3 |
| Devour Morsel | 0 | 0.00 | 44.4 | 33.4 | 0.00 | 71.0 | 33.1 | 0.00 | 5 | 6.00 | 15.5 | 17.4 | -26.9 |
| Empty Barrel | 0 | 0.00 | 287.6 | 378.4 | 184.4 | 381.0 | 808.1 | 572.4 | 20 | 24.0 | 64.0 | 55.5 | -51.7 |
| Auto Attack | 0 | 0.00 | 322.7 | 198.0 | 0.00 | 144.9 | 0.00 | 61.9 | 30 | 28.0 | 10.8 | 14.5 | -82.1 |
| Blackout Kick | 8 | 9.00 | 413.5 | 449.9 | 272.3 | 40.0 | 765.9 | 1155.4 | 24 | 27.0 | 60.5 | 60.9 | -193.5 |
| Overwhelming Force | 0 | 0.00 | 350.2 | 311.0 | 837.8 | 950.3 | 3124.1 | 3438.6 | 189 | 246.0 | 22.8 | 19.1 | -387.7 |
| Harmonic Surge | 0 | 0.00 | 557.9 | 705.7 | 700.2 | 1222.2 | 3814.7 | 4291.8 | 102 | 119.0 | 49.7 | 52.3 | -1147.0 |
| Aspect of Harmony | 0 | 0.00 | 233.0 | 476.5 | 183.0 | 626.9 | 464.1 | 2006.1 | 331 | 524.0 | 2.66 | 5.93 | -2229.4 |
| Special Delivery | 0 | 0.00 | 200.8 | 373.8 | 536.5 | 1200.4 | 1976.0 | 4230.9 | 178 | 387.0 | 15.2 | 15.0 | -3091.8 |

### Rogue-Outlaw: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Thornclaw Gatherer, 1 Territorial Matriarch, 1 Earthwhisper Tender | Pistol Shot x3 | 0.00 | 0.00 | 138.4 | 4 |
| -10 | ours | 2 Territorial Matriarch | Feint, Blade Rush, Cloak of Shadows, Dispatch | 0.00 | 252.9 | 1312.8 | 15 |
| -5 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Pistol Shot, Kick, Blade Flurry x2, Feint, Roll the Bones, Blade Rush | 0.00 | 0.00 | 535.0 | 6 |
| -5 | ours | 1 Territorial Matriarch | Sinister Strike, Tricks of the Trade, Feint | 0.00 | 210.5 | 624.9 | 15 |
| 0 | log | 4 Spirit of Hunger | Between the Eyes x2, Liquid Luster, Adrenaline Rush, Between the Eyes, Killing Spree, Between the Eyes | 1455.7 | 418.9 | 5459.1 | 12 |
| 0 | ours |  |  | 28.1 | 102.7 | 365.7 | 17 |
| 5 | log | 2 Spirit of Hunger | Roll the Bones, Blade Flurry x2, Between the Eyes, Blade Rush, Preparation | 745.5 | 494.6 | 4039.2 | 18 |
| 5 | ours | 2 Earthwhisper Tender | Evasion, Pistol Shot, Feint, Crimson Vial, Concentrated Silvermoon Health Potion, Liquid Luster, Adrenaline Rush, Killing Spree | 4.49 | 20.4 | 764.9 | 18 |
| 10 | log | 6 Spirit of Hunger | Blade Rush, Blade Flurry x2, Between the Eyes, Sinister Strike, Coup de Grace, Sprint, Pistol Shot x2 | 2126.2 | 1818.1 | 6490.7 | 18 |
| 10 | ours | 3 Earthwhisper Tender | Sinister Strike, Dispatch, Stoneform, Roll the Bones, Blade Flurry, Pistol Shot | 0.00 | 0.38 | 1295.1 | 2 |
| 15 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Dispatch, Adrenaline Rush, Killing Spree, Roll the Bones, Between the Eyes x2, Kick | 2197.9 | 3527.9 | 7587.7 | 17 |
| 15 | ours | 5 Spirit of Hunger, 1 Territorial Matriarch | Blade Rush, Coup de Grace, Sinister Strike x2, Dispatch, Shiv | 1031.8 | 948.8 | 3995.5 | 17 |
| 20 | log | 4 Spirit of Hunger, 1 Territorial Matriarch | Blade Rush, Between the Eyes, Blade Flurry x2, Between the Eyes, Sinister Strike, Shiv | 1789.1 | 1211.6 | 7391.0 | 15 |
| 20 | ours | 5 Spirit of Hunger | Pistol Shot, Dispatch, Blade Flurry, Dispatch, Sinister Strike x2 | 1083.8 | 1031.2 | 3121.4 | 13 |
| 25 | log | 5 Spirit of Hunger | Between the Eyes, Pistol Shot x2, Sinister Strike, Coup de Grace, Sprint, Blade Flurry x2 | 2007.9 | 1308.4 | 5621.1 | 13 |
| 25 | ours | 5 Spirit of Hunger | Between the Eyes, Pistol Shot, Between the Eyes, Tricks of the Trade, Blade Rush, Between the Eyes, Kick | 973.2 | 1305.8 | 3081.2 | 13 |
| 30 | log | 8 Spirit of Hunger | Dispatch, Pistol Shot x2, Sinister Strike, Dispatch, Pistol Shot x2, Between the Eyes | 1530.4 | 1004.0 | 3698.9 | 13 |
| 30 | ours | 2 Territorial Matriarch, 1 Spirit of Hunger | Preparation, Adrenaline Rush, Roll the Bones, Feint, Blade Rush, Killing Spree, Between the Eyes | 1134.7 | 3454.0 | 10.1k | 13 |
| 35 | log | 3 Territorial Matriarch, 1 Spirit of Hunger, 1 Earthwhisper Tender | Blade Rush, Kick, Sinister Strike, Dispatch, Blade Flurry x2, Dispatch | 24.7 | 746.6 | 2227.3 | 13 |
| 35 | ours | 2 Thornclaw Gatherer, 1 Territorial Matriarch, 1 Starvation Effigy | Between the Eyes, Blade Flurry, Between the Eyes, Sinister Strike, Feint, Coup de Grace, Crimson Vial | 279.0 | 509.4 | 3841.7 | 14 |
| 40 | log | 3 Keen-Eyed Striker, 1 Thornclaw Gatherer | Feint, Sinister Strike x2, Dispatch, Sinister Strike | 0.00 | 704.4 | 1464.9 | 13 |
| 40 | ours | 5 Starvation Effigy | Pistol Shot, Dispatch, Blade Rush, Blade Flurry, Sinister Strike, Between the Eyes | 8.10 | 26.8 | 1483.0 | 14 |

### Rogue-Outlaw: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 11.9k | 4333.4 | 9809.3 | 6863.3 | 40.4k | 23.3k | - | - | - | - | 27.5k |
| Blade Flurry | 8 | 2.00 | 981.4 | 885.2 | 7558.3 | 5528.1 | 31.7k | 15.0k | 1722 | 1030.0 | 23.4 | 20.8 | 18.9k |
| Main Gauche | 0 | 0.00 | 1767.3 | 301.8 | 161.9 | 19.7 | 590.5 | 525.6 | 48 | 28.0 | 52.5 | 30.2 | 1672.8 |
| Blade Rush | 4 | 3.00 | 326.0 | 286.4 | 873.4 | 633.0 | 3436.7 | 2070.1 | 49 | 43.0 | 94.6 | 69.5 | 1646.7 |
| Between the Eyes | 12 | 5.00 | 2276.5 | 471.4 | 0.00 | 0.00 | 0.00 | 464.3 | 12 | 5.00 | 189.7 | 187.1 | 1340.7 |
| Instant Poison | 0 | 0.00 | 201.4 | 115.6 | 313.2 | 219.7 | 1461.4 | 626.9 | 619 | 392.0 | 3.19 | 2.45 | 1013.7 |
| Void Eruption | 0 | 0.00 | 82.4 | 10.6 | 175.3 | 50.6 | 640.1 | 187.7 | 104 | 30.0 | 8.63 | 8.30 | 648.8 |
| Pistol Shot | 8 | 4.00 | 793.5 | 123.1 | 0.00 | 0.00 | 0.00 | 169.7 | 12 | 12.0 | 66.1 | 24.4 | 500.8 |
| Unseen Blade | 0 | 0.00 | 703.7 | 162.7 | 0.00 | 0.00 | 0.00 | 121.8 | 8 | 5.00 | 88.0 | 56.9 | 419.2 |
| Perfected Guillotine | 0 | 0.00 | 343.1 | 95.1 | 0.00 | 192.6 | 313.5 | 0.00 | 6 | 2.00 | 109.4 | 143.9 | 368.8 |
| Dispatch (Coup de Grace) | 0 | 0.00 | 502.0 | 179.7 | 0.00 | 0.00 | 0.00 | 0.00 | 6 | 3.00 | 83.7 | 59.9 | 322.4 |
| Dispatch | 3 | 4.00 | 609.0 | 209.0 | 0.00 | 0.00 | 0.00 | 168.2 | 3 | 4.00 | 203.0 | 94.3 | 231.8 |
| Venomfang Burst | 0 | 0.00 | 68.0 | 57.2 | 218.5 | 171.2 | 769.5 | 637.2 | 178 | 150.0 | 5.93 | 5.77 | 190.4 |
| Auto Attack | 0 | 0.00 | 1420.9 | 952.4 | 0.00 | 0.00 | 34.9 | 385.3 | 128 | 93.0 | 11.4 | 14.4 | 118.1 |
| Breath of Corruption | 0 | 0.00 | 112.5 | 110.8 | 78.8 | 0.00 | 46.9 | 47.1 | 6 | 4.00 | 39.7 | 39.5 | 80.3 |
| Venomfang | 0 | 0.00 | 68.3 | 26.5 | 35.8 | 29.4 | 57.5 | 45.1 | 59 | 39.0 | 2.74 | 2.59 | 60.5 |
| Scoundrel Strike | 0 | 0.00 | 241.8 | 152.2 | 0.00 | 0.00 | 0.00 | 45.3 | 5 | 5.00 | 48.4 | 39.5 | 44.3 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 5.89 | 11.9 | 35.5 | 11.9 | 7 | 4.00 | 5.92 | 5.96 | 17.6 |
| Shiv | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 23.1 | 12.7 | 1 | 1.00 | 23.1 | 12.7 | 10.4 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 2.94 | 7.09 | 17.4 | 3.73 | 55 | 29.0 | 0.37 | 0.37 | 9.53 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Roll the Bones | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Adrenaline Rush | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sprint | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Preparation | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Killing Spree | 2 | 2.00 | 1149.4 | 0.00 | 385.3 | 0.00 | 1231.1 | 2787.2 | 32 | 32.0 | 86.4 | 87.1 | -21.3 |
| Sinister Strike | 4 | 5.00 | 230.2 | 193.6 | 0.00 | 0.00 | 0.00 | 63.2 | 8 | 9.00 | 28.8 | 28.5 | -26.5 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Gather Berries, Spirit Walk | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  | Healing Stream Totem, Chain Heal x2 | 0.00 | 139.0 | 329.5 | 15 |
| -5 | log |  | Surging Totem, Nature's Swiftness, Stormstream Totem, Chain Heal | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  | Chain Heal, Riptide, Healing Tide Totem, Surging Totem | 0.00 | 31.2 | 213.9 | 9 |
| 0 | log |  | Riptide, Unleash Life, Bloodlust, Healing Wave | 30.1 | 62.7 | 170.3 | 9 |
| 0 | ours |  | Healing Stream Totem, Bloodlust, Healing Wave, Riptide, Unleash Life | 31.1 | 94.3 | 251.9 | 9 |
| 5 | log | 1 Earthwhisper Tender | Chain Heal, Wind Shear, Riptide, Healing Stream Totem, Chain Heal, Riptide, Astral Shift | 31.0 | 30.5 | 361.2 | 14 |
| 5 | ours |  | Nature's Swiftness, Healing Wave, Healing Surge, Chain Heal x2, Spirit Link Totem, Wind Shear | 21.0 | 40.2 | 422.1 | 17 |
| 10 | log |  | Spiritwalker's Grace, Chain Heal x4, Riptide | 48.7 | 273.4 | 541.3 | 16 |
| 10 | ours |  | Riptide, Stormstream Totem, Chain Heal x2 | 15.0 | 93.7 | 357.6 | 14 |
| 15 | log |  | Chain Heal, Healing Wave, Totemic Projection, Healing Stream Totem, Chain Heal | 24.6 | 100.2 | 827.2 | 16 |
| 15 | ours |  | Healing Stream Totem, Riptide, Stormstream Totem, Chain Heal, Riptide | 31.3 | 48.5 | 219.1 | 12 |
| 20 | log |  | Riptide, Healing Wave, Purify Spirit, Healing Wave | 31.8 | 15.5 | 305.1 | 10 |
| 20 | ours |  | Chain Heal x2, Healing Wave, Chain Heal | 49.1 | 146.1 | 469.0 | 12 |
| 25 | log |  | Surging Totem, Riptide, Healing Wave x2, Soulcoiler Ritual Vessel | 6.55 | 115.1 | 325.5 | 13 |
| 25 | ours |  | Surging Totem, Unleash Life, Chain Heal, Riptide, Healing Wave | 54.6 | 202.3 | 418.5 | 13 |
| 30 | log |  | Healing Stream Totem, Chain Heal, Riptide | 46.1 | 107.9 | 310.8 | 12 |
| 30 | ours |  | Riptide, Chain Heal, Healing Wave, Healing Surge, Stormstream Totem | 0.00 | 94.9 | 194.1 | 9 |
| 35 | log |  | Healing Wave, Unleash Life, Blood Fury, Healing Tide Totem, Chain Heal, Riptide | 15.2 | 109.5 | 336.3 | 12 |
| 35 | ours |  | Healing Stream Totem, Riptide, Chain Heal, Purify Spirit, Healing Wave, Healing Surge | 63.5 | 126.4 | 193.0 | 10 |
| 40 | log | 1 Territorial Matriarch | Chain Lightning, Liquid Luster, Totemic Projection, Stormstream Totem, Chain Heal, Riptide | 0.00 | 204.5 | 427.5 | 11 |
| 40 | ours |  | Healing Wave, Blood Fury, Riptide, Liquid Luster | 15.7 | 132.0 | 194.1 | 9 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 234.2 | 217.7 | 735.8 | 736.0 | 2887.8 | 2397.5 | - | - | - | - | 506.6 |
| Acid Rain | 0 | 0.00 | 218.5 | 204.9 | 667.9 | 717.5 | 2714.7 | 2300.7 | 165 | 150.0 | 21.8 | 21.5 | 378.0 |
| Void Eruption | 0 | 0.00 | 15.8 | 12.8 | 67.9 | 18.4 | 173.1 | 96.9 | 57 | 30.0 | 4.50 | 4.27 | 128.7 |
| Unleash Life | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 9 | 10.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 7 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Bloodlust | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Astral Shift | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soulcoiler Ritual Vessel | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wind Shear | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 7 | 6.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 3 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spiritwalker's Grace | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Thornclaw Gatherer | Overpower | 0.00 | 0.00 | 263.4 | 2 |
| -10 | ours | 2 Keen-Eyed Striker | Die by the Sword, Spell Reflection, Cleave, Execute | 0.00 | 307.3 | 822.2 | 15 |
| -5 | log | 1 Thornclaw Gatherer | Mortal Strike | 0.00 | 0.00 | 87.1 | 1 |
| -5 | ours | 2 Thornclaw Gatherer, 2 Territorial Matriarch, 1 Keen-Eyed Striker | Overpower, Cleave, Overpower, Mortal Strike, Cleave | 0.00 | 574.5 | 2049.9 | 15 |
| 0 | log | 1 Thornclaw Gatherer, 1 Spirit of Hunger | Cleave, Overpower, Mortal Strike, Die by the Sword, Battle Stance, Liquid Luster, Cleave | 389.7 | 277.2 | 1149.5 | 12 |
| 0 | ours | 4 Spirit of Hunger | Battle Stance, Sweeping Strikes, Execute, Liquid Luster, Overpower, Cleave, Colossus Smash, Avatar | 750.6 | 675.0 | 3000.8 | 16 |
| 5 | log | 5 Spirit of Hunger | Colossus Smash, Avatar, Spell Reflection, Bladestorm, Mortal Strike x5, Cleave | 1670.4 | 857.0 | 6502.0 | 18 |
| 5 | ours | 2 Starvation Effigy | Bladestorm, Defensive Stance, Shadowmeld, Cleave, Execute | 800.3 | 1424.1 | 8344.0 | 17 |
| 10 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Execute x2, Cleave, Pummel, Overpower, Execute, Cleave | 2598.1 | 1521.4 | 9849.8 | 18 |
| 10 | ours | 5 Spirit of Hunger, 1 Starvation Effigy | Execute, Cleave, Battle Stance, Overpower x2, Cleave, Mortal Strike, Defensive Stance | 1248.8 | 1326.1 | 5995.0 | 18 |
| 15 | log | 5 Spirit of Hunger | Overpower x2, Cleave, Execute, Bladestorm, Mortal Strike x2 | 2001.6 | 1709.6 | 6762.0 | 17 |
| 15 | ours | 7 Spirit of Hunger | Cleave, Spell Reflection, Execute, Overpower, Cleave, Overpower, Mortal Strike, Cleave | 1369.7 | 1189.0 | 4764.7 | 17 |
| 20 | log | 5 Spirit of Hunger | Mortal Strike x3, Cleave, Sweeping Strikes, Execute x2, Cleave | 2042.2 | 1539.6 | 5883.2 | 15 |
| 20 | ours | 3 Spirit of Hunger | Bladestorm, Battle Stance, Pummel, Cleave, Execute | 1820.0 | 1653.2 | 6499.7 | 13 |
| 25 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Overpower, Mortal Strike, Cleave, Execute, Pummel, Overpower, Spell Reflection, Cleave | 1994.8 | 1007.6 | 5181.0 | 13 |
| 25 | ours | 7 Spirit of Hunger | Overpower, Cleave, Overpower, Mortal Strike, Cleave, Overpower x2 | 2032.8 | 833.8 | 2418.3 | 13 |
| 30 | log | 6 Spirit of Hunger | Execute, Bladestorm, Mortal Strike x4, Rallying Cry, Mortal Strike | 2131.9 | 1403.4 | 5642.2 | 14 |
| 30 | ours | 4 Spirit of Hunger | Execute, Sweeping Strikes, Cleave, Execute, Rallying Cry, Defensive Stance, Cleave | 1239.5 | 1012.3 | 2686.2 | 13 |
| 35 | log | 3 Thornclaw Gatherer | Cleave, Overpower, Execute, Cleave, Colossus Smash, Execute | 467.5 | 929.5 | 3896.1 | 13 |
| 35 | ours | 4 Territorial Matriarch, 1 Thornclaw Gatherer | Overpower, Mortal Strike, Colossus Smash, Spell Reflection, Battle Stance, Cleave, Bladestorm | 447.5 | 1390.1 | 4093.2 | 13 |
| 40 | log | 2 Thornclaw Gatherer, 2 Earthwhisper Tender | Cleave, Overpower x2, Cleave, Execute, Pummel | 0.00 | 1994.2 | 6485.4 | 13 |
| 40 | ours | 2 Starvation Effigy, 1 Thornclaw Gatherer | Defensive Stance, Execute, Cleave, Execute | 348.4 | 1284.8 | 4856.2 | 14 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.3k | 9270.3 | 8471.5 | 8134.9 | 41.7k | 33.8k | - | - | - | - | 12.3k |
| Bladestorm | 3 | 2.00 | 1043.4 | 666.2 | 2790.3 | 1970.6 | 12.4k | 7939.8 | 447 | 298.0 | 36.2 | 35.5 | 5618.1 |
| Execute | 8 | 7.00 | 1626.8 | 586.9 | 0.00 | 0.00 | 1871.4 | 1102.6 | 16 | 12.0 | 218.6 | 140.8 | 1808.7 |
| Reap the Storm | 0 | 0.00 | 607.1 | 551.3 | 1855.4 | 1717.4 | 7659.9 | 6389.5 | 119 | 135.0 | 85.1 | 64.1 | 1464.1 |
| Perfected Guillotine | 0 | 0.00 | 400.8 | 105.8 | 105.9 | 195.6 | 1127.8 | 360.6 | 12 | 9.00 | 136.2 | 73.6 | 972.5 |
| Mortal Strike | 17 | 3.00 | 2160.6 | 1152.3 | 0.00 | 0.00 | 333.5 | 407.0 | 19 | 15.0 | 131.3 | 104.0 | 934.7 |
| Cleave | 11 | 12.0 | 521.9 | 393.1 | 1253.9 | 1314.0 | 5280.1 | 4578.2 | 145 | 178.0 | 48.7 | 35.3 | 770.6 |
| Heroic Strike | 0 | 0.00 | 1564.8 | 1224.0 | 0.00 | 0.00 | 1307.1 | 944.7 | 12 | 7.00 | 239.3 | 309.8 | 703.1 |
| Slayer's Strike | 0 | 0.00 | 1919.7 | 1143.0 | 0.00 | 0.00 | 0.00 | 300.4 | 15 | 13.0 | 128.0 | 111.0 | 476.4 |
| Auto Attack | 0 | 0.00 | 1023.5 | 692.3 | 0.00 | 0.00 | 48.2 | 43.6 | 26 | 26.0 | 41.2 | 28.3 | 335.8 |
| Deep Wounds | 0 | 0.00 | 628.3 | 387.8 | 0.00 | 8.72 | 442.8 | 360.8 | 101 | 86.0 | 10.6 | 8.81 | 313.9 |
| Spell Reflection | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 309.3 | 0.00 | 1 | 0.00 | 309.3 | - | 309.3 |
| Fatal Mark | 0 | 0.00 | 249.3 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 2 | 0.00 | 124.6 | - | 249.3 |
| Concussive Slam | 0 | 0.00 | 0.00 | 14.6 | 461.8 | 479.0 | 1879.9 | 1789.5 | 128 | 166.0 | 18.3 | 13.8 | 58.5 |
| Colossus Smash | 1 | 1.00 | 15.6 | 14.5 | 15.4 | 78.0 | 333.0 | 238.7 | 14 | 16.0 | 26.0 | 20.7 | 32.9 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 5.32 | 0.00 | 5.88 | 52.7 | 11.7 | 9 | 4.00 | 5.86 | 5.72 | 29.8 |
| Dreadnaught | 0 | 0.00 | 37.1 | 95.3 | 1103.1 | 1255.9 | 4159.3 | 3930.1 | 136 | 188.0 | 39.0 | 28.1 | 18.2 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 2.96 | 0.00 | 3.68 | 19.7 | 7.83 | 54 | 39.0 | 0.37 | 0.37 | 5.27 |
| Battle Stance | 1 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rallying Cry | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 0.00 | 0.00 | 1.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 1.00 | - | 1.12 | -1.12 |
| Venomfang | 0 | 0.00 | 38.7 | 21.2 | 21.6 | 41.2 | 61.1 | 64.1 | 59 | 70.0 | 2.06 | 1.81 | -5.12 |
| Venomfang Burst | 0 | 0.00 | 55.1 | 59.5 | 142.6 | 188.1 | 620.2 | 637.5 | 162 | 187.0 | 5.05 | 4.73 | -67.3 |
| Rend | 0 | 0.00 | 176.5 | 161.1 | 403.8 | 503.3 | 1702.3 | 1816.4 | 272 | 337.0 | 8.39 | 7.36 | -198.2 |
| Void Eruption | 0 | 0.00 | 62.4 | 62.9 | 97.4 | 151.6 | 449.1 | 616.7 | 81 | 119.0 | 7.52 | 6.98 | -222.4 |
| Slam | 0 | 0.00 | 553.4 | 519.6 | 40.0 | 0.00 | 413.1 | 866.7 | 10 | 15.0 | 100.6 | 92.4 | -379.9 |
| Overpower | 6 | 9.00 | 568.1 | 1326.6 | 75.5 | 0.00 | 823.6 | 593.4 | 12 | 14.0 | 122.3 | 137.1 | -452.9 |
| Acidbrood Scourge | 0 | 0.00 | 43.4 | 82.8 | 104.9 | 221.9 | 409.7 | 767.7 | 56 | 114.0 | 9.96 | 9.41 | -514.4 |


