# mplus-compare: Rq8vjW6TXLaMwYPA#1 against lq31

Command: `mplus-compare align --ref 26582959 --ours /home/accoleon/.claude-personal/jobs/25936b7b/tmp/lq31.sqlite --party ab --on 245855 --watch 241816 --window 0-150 --span 45 --out /home/accoleon/.claude-personal/jobs/25936b7b/tmp/al/ab --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --json`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 150 s of the key, pets with their owner
- source: abilities: seconds 0 to 34, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Keen-Eyed Striker | log | 27.0 | -1.19 | 78.3 | 79.5 | 24.4k |
| Keen-Eyed Striker | log | 27.0 | -1.19 | 81.3 | 82.5 | 24.4k |
| Keen-Eyed Striker | log | 29.1 | 1.00 | 84.0 | 83.0 | 24.4k |
| Keen-Eyed Striker | log | 69.2 | 41.0 | 77.2 | 36.1 | 24.4k |
| Spirit of Hunger | log | 28.1 | 0.00 | 34.0 | 34.0 | 41.4k |
| Keen-Eyed Striker | lq31 run 4 ab | 25.2 | -23.7 | 86.6 | 110.4 | 17.6k |
| Keen-Eyed Striker | lq31 run 4 ab | 37.4 | -11.5 | 86.6 | 98.1 | 18.0k |
| Keen-Eyed Striker | lq31 run 4 ab | 37.4 | -11.5 | 86.6 | 98.1 | 17.9k |
| Spirit of Hunger | lq31 run 4 ab | 48.9 | 0.00 | 86.7 | 86.7 | 39.1k |

### Druid-Feral: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  |  | 0.00 | 0.00 | 241.3 | 5 |
| -5 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  |  | 0.00 | 61.3 | 296.8 | 14 |
| 0 | log | 1 Warding Incense, 1 Thornclaw Gatherer | Burn Incense, Tiger Dash, Rake | 20.9 | 5.83 | 65.6 | 7 |
| 0 | ours | 1 Thornclaw Gatherer | Ferocious Bite | 0.00 | 0.00 | 197.0 | 3 |
| 5 | log | 2 Thornclaw Gatherer, 1 Spirit of Hunger | Rake x3, Incarnation: Avatar of Ashamane, Tiger's Fury, Voracious Heart of Ula'tek, Potion of Recklessness, Primal Wrath, Frantic Frenzy, Barkskin | 267.2 | 161.3 | 2276.2 | 14 |
| 5 | ours | 2 Thornclaw Gatherer, 1 Spirit of Hunger | Rake, Rip, Bear Form, Frenzied Regeneration, Rake | 28.8 | 10.2 | 203.3 | 5 |
| 10 | log | 3 Spirit of Hunger | Ravage, Ferocious Bite, Swipe, Ravage, Primal Wrath, Prowl | 2782.1 | 2861.1 | 19.0k | 18 |
| 10 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer, 1 Starvation Effigy | Frantic Frenzy, Primal Wrath, Incarnation: Avatar of Ashamane, Potion of Recklessness, Voracious Heart of Ula'tek, Tiger's Fury, Prowl, Shadowmeld, Swipe, Ravage | 524.0 | 1235.5 | 6807.1 | 18 |
| 15 | log | 4 Spirit of Hunger, 2 Earthwhisper Tender | Rake, Skull Bash x2, Ferocious Bite x3, Swipe | 2756.3 | 3259.4 | 13.3k | 18 |
| 15 | ours | 3 Starvation Effigy, 1 Earthwhisper Tender, 1 Spirit of Hunger | Ferocious Bite, Swipe, Primal Wrath, Skull Bash, Remove Corruption, Swipe | 954.7 | 2435.8 | 11.0k | 18 |
| 20 | log | 3 Spirit of Hunger | Ferocious Bite x2, Swipe, Ravage, Primal Wrath | 2281.1 | 3027.0 | 9348.3 | 15 |
| 20 | ours | 5 Spirit of Hunger | Ravage, Ferocious Bite x3, Swipe | 2612.4 | 2748.7 | 12.5k | 17 |
| 25 | log | 3 Spirit of Hunger | Swipe, Ferocious Bite, Swipe, Survival Instincts, Ferocious Bite, Ravage | 1981.4 | 2208.1 | 7054.9 | 14 |
| 25 | ours | 2 Spirit of Hunger, 2 Keen-Eyed Striker | Ravage, Primal Wrath, Remove Corruption, Soothe, Ferocious Bite, Swipe | 1108.1 | 2769.4 | 8051.4 | 18 |
| 30 | log | 2 Earthwhisper Tender, 1 Spirit of Hunger | Swipe, Ferocious Bite, Skull Bash x2, Swipe, Primal Wrath, Swipe | 707.0 | 1272.8 | 4672.5 | 14 |
| 30 | ours | 2 Spirit of Hunger | Ravage, Swipe | 889.9 | 2217.5 | 6464.7 | 14 |
| 35 | log | 4 Earthwhisper Tender | Ferocious Bite x3, Swipe, Ravage | 0.00 | 1876.8 | 6333.8 | 12 |
| 35 | ours |  | Bear Form, Cat Form, Barkskin | 213.7 | 682.4 | 2319.4 | 14 |
| 40 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Swipe, Tiger's Fury, Rake x3, Primal Wrath | 0.00 | 932.9 | 3205.9 | 13 |
| 40 | ours |  |  | 5.76 | 23.5 | 67.3 | 13 |

### Druid-Feral: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 10.8k | 6035.1 | 12.5k | 11.2k | 54.7k | 44.5k | - | - | - | - | 16.2k |
| Frantic Frenzy | 1 | 1.00 | 979.4 | 330.9 | 1440.1 | 670.0 | 8333.7 | 3767.8 | 219 | 197.0 | 49.1 | 24.2 | 5984.5 |
| Rake | 5 | 2.00 | 1681.0 | 284.2 | 907.3 | 0.00 | 1878.1 | 544.6 | 96 | 29.0 | 46.5 | 28.6 | 3637.6 |
| Rampant Ferocity | 0 | 0.00 | 0.00 | 199.6 | 2498.6 | 2053.6 | 9420.8 | 7328.7 | 185 | 139.0 | 64.4 | 68.9 | 2337.5 |
| Unseen Swipe | 0 | 0.00 | 241.2 | 154.1 | 780.1 | 496.6 | 3228.2 | 2157.6 | 188 | 132.0 | 22.6 | 21.3 | 1441.1 |
| Ferocious Bite | 9 | 6.00 | 2769.5 | 922.2 | 0.00 | 198.0 | 0.00 | 318.8 | 9 | 6.00 | 307.7 | 239.8 | 1330.4 |
| Rip | 0 | 1.00 | 1816.6 | 1337.9 | 3027.3 | 3557.7 | 15.1k | 14.3k | 423 | 398.0 | 47.3 | 48.2 | 806.3 |
| Dreadful Wound | 0 | 0.00 | 517.2 | 398.8 | 1271.1 | 1179.3 | 4430.6 | 3946.5 | 161 | 142.0 | 38.6 | 38.9 | 694.2 |
| Primal Wrath | 4 | 3.00 | 188.2 | 110.1 | 561.6 | 474.0 | 2463.9 | 2080.6 | 58 | 51.0 | 55.4 | 52.2 | 549.0 |
| Tear | 0 | 0.00 | 313.8 | 312.5 | 543.4 | 834.1 | 3734.1 | 3227.9 | 167 | 196.0 | 27.5 | 22.3 | 216.8 |
| Auto Attack | 0 | 0.00 | 758.0 | 374.9 | 0.00 | 92.1 | 52.1 | 193.5 | 55 | 50.0 | 14.7 | 13.2 | 149.5 |
| Acidbrood Scourge | 0 | 0.00 | 53.7 | 46.6 | 101.2 | 85.3 | 574.2 | 455.9 | 88 | 72.0 | 8.29 | 8.16 | 141.4 |
| Unseen Slash | 0 | 0.00 | 0.00 | 0.00 | 94.9 | 0.00 | 34.1 | 0.00 | 6 | 0.00 | 21.5 | - | 129.0 |
| Swipe | 7 | 6.00 | 241.3 | 215.0 | 687.4 | 675.9 | 2693.0 | 2616.6 | 100 | 97.0 | 36.2 | 36.2 | 114.4 |
| Void Eruption | 0 | 0.00 | 30.5 | 19.0 | 49.8 | 49.1 | 264.8 | 242.9 | 58 | 54.0 | 5.95 | 5.76 | 34.1 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 24.3 | 23.3 | 4 | 4.00 | 6.08 | 5.82 | 1.04 |
| Incarnation: Avatar of Ashamane | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Survival Instincts | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Prowl | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Tiger Dash | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Barkskin | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Tiger's Fury | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 4 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Burn Incense | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 8.36 | 14.2 | 22 | 39.0 | 0.38 | 0.36 | -5.82 |
| Twin Claw | 0 | 0.00 | 38.2 | 0.00 | 0.00 | 71.1 | 18.4 | 0.00 | 2 | 1.00 | 28.3 | 71.1 | -14.6 |
| Devour Morsel | 0 | 0.00 | 133.8 | 36.8 | 13.1 | 24.9 | 65.2 | 233.8 | 10 | 15.0 | 21.2 | 19.7 | -83.4 |
| Ravage | 4 | 4.00 | 1033.6 | 1292.6 | 524.4 | 773.5 | 2346.3 | 3083.8 | 56 | 66.0 | 69.7 | 78.0 | -1245.6 |

### Monk-Brewmaster: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 2 Thornclaw Gatherer | Roll, Provoke, Keg Smash, Roll | 0.00 | 0.00 | 78.7 | 2 |
| -10 | ours | 2 Thornclaw Gatherer | Breath of Fire, Spinning Crane Kick, Purifying Brew, Keg Smash, Spinning Crane Kick | 0.00 | 262.7 | 599.4 | 11 |
| -5 | log | 1 Thornclaw Gatherer, 1 Territorial Matriarch | Blackout Kick, Roll, Keg Smash, Tiger's Lust | 0.00 | 28.2 | 153.6 | 7 |
| -5 | ours | 1 Territorial Matriarch | Stoneform, Celestial Infusion, Purifying Brew, Keg Smash, Purifying Brew, Spinning Crane Kick x2 | 0.00 | 102.0 | 715.0 | 13 |
| 0 | log | 2 Spirit of Hunger | Breath of Fire, Provoke, Spinning Crane Kick, Voracious Heart of Ula'tek, Invoke Niuzao, the Black Ox, Purifying Brew, Keg Smash, Celestial Infusion | 145.5 | 9.92 | 147.2 | 8 |
| 0 | ours | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Spinning Crane Kick, Breath of Fire, Spear Hand Strike, Invoke Niuzao, the Black Ox, Purifying Brew, Blackout Kick | 26.3 | 77.6 | 280.1 | 16 |
| 5 | log | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Light's Potential, Blackout Kick, Breath of Fire, Tiger Palm, Keg Smash, Purifying Brew, Spear Hand Strike, Harpoon | 910.3 | 192.7 | 3094.7 | 16 |
| 5 | ours | 3 Spirit of Hunger, 1 Keen-Eyed Striker | Tiger Palm, Voracious Heart of Ula'tek, Keg Smash, Leg Sweep, Black Ox Brew, Celestial Infusion, Purifying Brew, Blackout Kick | 357.7 | 814.4 | 1379.2 | 16 |
| 10 | log | 3 Spirit of Hunger | Chi Burst, Blackout Kick, Breath of Fire, Purifying Brew, Tiger Palm, Keg Smash, Purifying Brew, Celestial Infusion | 973.9 | 659.5 | 3988.3 | 18 |
| 10 | ours | 5 Spirit of Hunger | Light's Potential, Breath of Fire, Keg Smash, Breath of Fire, Purifying Brew, Blackout Kick, Tiger Palm, Purifying Brew | 988.9 | 1131.6 | 4242.3 | 18 |
| 15 | log | 4 Spirit of Hunger | Blackout Kick, Breath of Fire, Tiger Palm, Keg Smash, Purifying Brew, Black Ox Brew, Blackout Kick | 980.9 | 742.7 | 4079.9 | 18 |
| 15 | ours | 2 Starvation Effigy, 1 Earthwhisper Tender, 1 Spirit of Hunger | Keg Smash, Purifying Brew, Breath of Fire, Celestial Infusion, Blackout Kick, Purifying Brew, Keg Smash | 208.5 | 455.3 | 2882.4 | 18 |
| 20 | log | 3 Spirit of Hunger | Tiger Palm, Breath of Fire, Purifying Brew, Keg Smash, Blackout Kick, Breath of Fire, Purifying Brew | 846.4 | 715.2 | 2934.4 | 16 |
| 20 | ours | 5 Spirit of Hunger | Purifying Brew, Breath of Fire, Keg Smash, Purifying Brew, Blackout Kick, Purifying Brew, Breath of Fire, Keg Smash | 463.2 | 688.7 | 2743.1 | 17 |
| 25 | log | 4 Spirit of Hunger | Tiger Palm, Keg Smash, Purifying Brew, Celestial Infusion, Blackout Kick, Tiger Palm, Breath of Fire | 1003.8 | 628.5 | 2379.9 | 14 |
| 25 | ours | 2 Spirit of Hunger, 1 Territorial Matriarch, 1 Starvation Effigy | Purifying Brew, Paralysis, Blackout Kick, Black Ox Brew, Purifying Brew, Celestial Infusion, Breath of Fire, Provoke, Purifying Brew, Keg Smash | 341.9 | 457.3 | 2023.2 | 18 |
| 30 | log | 3 Spirit of Hunger, 1 Territorial Matriarch | Concentrated Silvermoon Health Potion, Purifying Brew, Keg Smash, Breath of Fire, Fortifying Brew, Blackout Kick, Touch of Death, Paralysis | 1410.1 | 551.9 | 1252.2 | 14 |
| 30 | ours | 3 Spirit of Hunger, 1 Starvation Effigy | Breath of Fire, Purifying Brew, Blackout Kick, Spear Hand Strike, Keg Smash, Celestial Infusion, Purifying Brew, Breath of Fire | 339.4 | 578.6 | 2449.0 | 14 |
| 35 | log | 2 Earthwhisper Tender, 1 Keen-Eyed Striker, 1 Thornclaw Gatherer | Roll, Provoke, Keg Smash, Breath of Fire, Spear Hand Strike, Blackout Kick | 0.00 | 231.5 | 1122.6 | 12 |
| 35 | ours | 5 Spirit of Hunger | Keg Smash, Purifying Brew, Blackout Kick, Tiger Palm, Breath of Fire, Purifying Brew, Keg Smash | 871.4 | 1029.3 | 3493.4 | 14 |
| 40 | log | 2 Keen-Eyed Striker, 1 Thornclaw Gatherer | Tiger Palm, Purifying Brew, Keg Smash, Harpoon, Chi Burst, Blackout Kick | 0.00 | 855.9 | 1914.8 | 13 |
| 40 | ours | 4 Spirit of Hunger, 1 Keen-Eyed Striker | Purifying Brew, Blackout Kick, Tiger Palm, Breath of Fire, Keg Smash, Purifying Brew, Blackout Kick | 528.7 | 502.9 | 1520.2 | 14 |

### Monk-Brewmaster: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 6270.8 | 2668.1 | 3458.7 | 4078.4 | 17.7k | 15.6k | - | - | - | - | 5159.0 |
| Overwhelming Force | 0 | 0.00 | 218.1 | 97.3 | 430.4 | 291.9 | 2458.9 | 945.6 | 149 | 114.0 | 20.9 | 11.7 | 1772.8 |
| Harmonic Surge | 0 | 0.00 | 453.6 | 379.9 | 545.5 | 667.4 | 3553.5 | 1869.5 | 92 | 27.0 | 49.5 | 108.0 | 1635.8 |
| Chi Burst | 1 | 0.00 | 84.0 | 0.00 | 104.3 | 0.00 | 1220.5 | 0.00 | 17 | 0.00 | 82.9 | - | 1408.9 |
| Tiger Palm | 6 | 2.00 | 1433.7 | 172.4 | 0.00 | 114.3 | 0.00 | 0.00 | 6 | 2.00 | 238.9 | 143.3 | 1147.0 |
| Touch of Death | 1 | 0.00 | 1052.3 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 1052.3 | - | 1052.3 |
| Stomp | 0 | 0.00 | 66.4 | 39.0 | 265.0 | 105.4 | 1312.3 | 517.2 | 77 | 34.0 | 21.3 | 19.5 | 982.1 |
| Coalescence | 0 | 0.00 | 236.1 | 121.6 | 196.6 | 151.6 | 817.3 | 602.4 | 366 | 364.0 | 3.42 | 2.41 | 374.4 |
| Dragonfire Brew | 0 | 0.00 | 87.6 | 49.9 | 206.4 | 154.2 | 921.8 | 708.2 | 189 | 156.0 | 6.43 | 5.85 | 303.5 |
| Breath of Fire | 8 | 8.00 | 378.2 | 107.3 | 223.7 | 292.5 | 993.9 | 1070.3 | 267 | 312.0 | 5.98 | 4.71 | 125.7 |
| Blackout Kick | 7 | 7.00 | 406.0 | 261.6 | 0.00 | 0.00 | 716.8 | 743.1 | 21 | 20.0 | 53.5 | 50.2 | 118.1 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 6.33 | 0.00 | 18.5 | 24.3 | 4 | 4.00 | 6.21 | 6.08 | 0.49 |
| Black Ox Brew | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Celestial Infusion | 3 | 4.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Provoke | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Concentrated Silvermoon Health Potion | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purifying Brew | 9 | 13.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Fortifying Brew | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Light's Potential | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Harpoon | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spear Hand Strike | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Invoke Niuzao, the Black Ox | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 3.16 | 0.00 | 8.02 | 12.3 | 29 | 35.0 | 0.39 | 0.35 | -1.10 |
| Spinning Crane Kick | 1 | 1.00 | 6.82 | 9.53 | 9.92 | 32.7 | 27.2 | 30.5 | 19 | 42.0 | 2.31 | 1.73 | -28.8 |
| Fiery Shrapnel | 0 | 0.00 | 71.5 | 56.3 | 51.0 | 53.0 | 200.7 | 255.5 | 91 | 127.0 | 3.55 | 2.87 | -41.6 |
| Devour Morsel | 0 | 0.00 | 10.4 | 31.1 | 0.00 | 44.4 | 109.2 | 86.2 | 7 | 10.0 | 17.1 | 16.2 | -42.1 |
| Acidbrood Scourge | 0 | 0.00 | 13.3 | 14.2 | 22.6 | 37.6 | 80.0 | 141.3 | 17 | 30.0 | 6.82 | 6.44 | -77.2 |
| Auto Attack | 0 | 0.00 | 321.8 | 183.4 | 0.00 | 0.00 | 0.00 | 254.2 | 31 | 27.0 | 10.4 | 16.2 | -115.8 |
| Empty Barrel | 0 | 0.00 | 445.3 | 328.2 | 157.0 | 307.7 | 736.2 | 857.7 | 20 | 20.0 | 66.9 | 74.7 | -155.1 |
| Keg Smash | 7 | 8.00 | 457.5 | 200.3 | 301.6 | 372.6 | 1137.6 | 1519.7 | 89 | 127.0 | 21.3 | 16.5 | -195.8 |
| Aflame | 0 | 0.00 | 123.8 | 118.8 | 341.5 | 366.3 | 1372.3 | 1592.1 | 450 | 531.0 | 4.08 | 3.91 | -239.6 |
| Aspect of Harmony | 0 | 0.00 | 235.2 | 154.3 | 109.5 | 243.5 | 499.0 | 942.8 | 238 | 440.0 | 3.55 | 3.05 | -496.8 |
| Special Delivery | 0 | 0.00 | 169.1 | 343.1 | 484.0 | 843.4 | 1542.6 | 3377.4 | 145 | 306.0 | 15.1 | 14.9 | -2368.2 |

### Rogue-Outlaw: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 3 Thornclaw Gatherer, 1 Keen-Eyed Striker | Sap, Sprint, Pistol Shot x3 | 0.00 | 0.00 | 228.7 | 2 |
| -10 | ours |  |  | 0.00 | 0.00 | 1.80 | 1 |
| -5 | log | 1 Territorial Matriarch, 1 Thornclaw Gatherer | Pistol Shot x2, Feint | 0.00 | 0.00 | 310.5 | 6 |
| -5 | ours |  | Feint, Cloak of Shadows | 0.00 | 0.00 | 105.6 | 2 |
| 0 | log | 2 Earthwhisper Tender, 2 Spirit of Hunger | Blade Flurry x2, Roll the Bones, Kick, Blade Rush, Keep It Rolling, Between the Eyes x2, Liquid Luster, Adrenaline Rush | 582.3 | 85.1 | 1589.0 | 11 |
| 0 | ours | 1 Earthwhisper Tender | Tricks of the Trade, Blade Flurry, Blade Rush | 22.5 | 43.0 | 257.7 | 10 |
| 5 | log | 2 Spirit of Hunger | Killing Spree, Coup de Grace, Blade Flurry x2, Blade Rush | 1910.1 | 381.4 | 8832.6 | 14 |
| 5 | ours | 3 Spirit of Hunger, 2 Keen-Eyed Striker | Feint, Sinister Strike, Evasion, Sinister Strike, Between the Eyes, Sinister Strike, Liquid Luster, Adrenaline Rush, Killing Spree | 381.0 | 465.9 | 1334.8 | 14 |
| 10 | log | 5 Spirit of Hunger | Between the Eyes x3, Blade Flurry x2, Between the Eyes, Sprint, Between the Eyes | 1597.2 | 153.8 | 5673.8 | 18 |
| 10 | ours | 2 Starvation Effigy, 1 Spirit of Hunger | Roll the Bones, Keep It Rolling, Coup de Grace, Dispatch, Feint, Blade Flurry, Pistol Shot | 753.4 | 791.5 | 5445.3 | 18 |
| 15 | log | 3 Spirit of Hunger | Preparation, Blade Flurry x2, Blade Rush, Between the Eyes, Sinister Strike, Adrenaline Rush, Killing Spree | 1967.1 | 1680.3 | 8582.6 | 18 |
| 15 | ours | 5 Starvation Effigy, 1 Spirit of Hunger | Dispatch, Blade Rush, Pistol Shot, Sinister Strike, Between the Eyes x2, Preparation | 473.3 | 660.3 | 4353.9 | 18 |
| 20 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Dispatch, Blade Flurry x2, Between the Eyes, Kick, Between the Eyes, Blade Rush | 2374.4 | 1189.5 | 9221.3 | 16 |
| 20 | ours | 4 Spirit of Hunger | Blade Rush, Blade Flurry, Killing Spree, Sinister Strike, Adrenaline Rush, Between the Eyes | 1630.9 | 1724.3 | 9230.7 | 17 |
| 25 | log | 4 Spirit of Hunger, 1 Territorial Matriarch | Sinister Strike x2, Coup de Grace, Sprint, Shiv, Blade Flurry x2, Dispatch | 1544.1 | 914.8 | 4799.1 | 13 |
| 25 | ours | 3 Spirit of Hunger, 2 Territorial Matriarch | Coup de Grace, Kick, Blade Flurry, Between the Eyes, Shiv, Between the Eyes, Blade Rush, Feint | 1358.2 | 2138.3 | 5565.9 | 18 |
| 30 | log | 6 Spirit of Hunger | Pistol Shot x2, Between the Eyes, Sinister Strike x2, Dispatch, Blade Flurry x2 | 1397.1 | 1151.7 | 3475.3 | 13 |
| 30 | ours | 4 Spirit of Hunger, 1 Starvation Effigy | Between the Eyes x2, Blade Flurry, Between the Eyes, Tricks of the Trade, Pistol Shot, Between the Eyes | 1094.7 | 531.6 | 1357.4 | 14 |
| 35 | log | 5 Thornclaw Gatherer | Dispatch, Blade Rush, Sinister Strike x2, Dispatch | 0.00 | 641.0 | 4025.6 | 12 |
| 35 | ours | 5 Spirit of Hunger | Pistol Shot, Dispatch, Blade Flurry, Dispatch, Blade Rush, Sinister Strike | 1616.1 | 2128.7 | 7152.8 | 14 |
| 40 | log | 4 Keen-Eyed Striker, 2 Thornclaw Gatherer | Pistol Shot x2, Between the Eyes, Blade Flurry x2, Dispatch, Pistol Shot x2, Sprint | 0.00 | 1107.0 | 2531.8 | 13 |
| 40 | ours | 3 Spirit of Hunger | Crimson Vial, Coup de Grace, Blade Flurry, Feint, Pistol Shot, Between the Eyes | 586.9 | 42.3 | 1058.0 | 14 |

### Rogue-Outlaw: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 11.4k | 5375.7 | 5108.8 | 6099.9 | 41.6k | 26.8k | - | - | - | - | 19.8k |
| Blade Flurry | 12 | 5.00 | 999.1 | 987.4 | 3668.4 | 4906.6 | 33.0k | 18.9k | 1579 | 1087.0 | 23.9 | 22.8 | 12.9k |
| Killing Spree | 2 | 2.00 | 1669.1 | 575.5 | 167.0 | 86.4 | 1217.5 | 1176.3 | 32 | 32.0 | 95.4 | 57.4 | 1215.3 |
| Blade Rush | 4 | 4.00 | 477.3 | 229.5 | 808.3 | 616.2 | 3688.9 | 3157.1 | 48 | 51.0 | 103.6 | 78.5 | 971.6 |
| Instant Poison | 0 | 0.00 | 203.3 | 98.9 | 183.0 | 179.9 | 1507.7 | 646.5 | 578 | 371.0 | 3.28 | 2.49 | 968.7 |
| Between the Eyes | 11 | 9.00 | 2249.2 | 959.9 | 0.00 | 0.00 | 0.00 | 483.9 | 11 | 9.00 | 204.5 | 160.4 | 805.4 |
| Dispatch | 3 | 2.00 | 748.9 | 0.00 | 0.00 | 0.00 | 0.00 | 123.6 | 3 | 2.00 | 249.6 | 61.8 | 625.3 |
| Auto Attack | 0 | 0.00 | 1769.2 | 713.1 | 0.00 | 60.2 | 53.1 | 439.5 | 132 | 84.0 | 13.8 | 14.4 | 609.6 |
| Main Gauche | 0 | 0.00 | 1176.5 | 354.9 | 20.3 | 66.1 | 523.2 | 732.8 | 38 | 28.0 | 45.3 | 41.2 | 566.2 |
| Perfected Guillotine | 0 | 0.00 | 341.3 | 156.8 | 0.00 | 0.00 | 444.2 | 73.9 | 4 | 2.00 | 196.4 | 115.4 | 554.8 |
| Venomfang Burst | 0 | 0.00 | 29.9 | 3.97 | 86.7 | 16.4 | 364.1 | 71.0 | 70 | 17.0 | 6.87 | 5.37 | 389.5 |
| Void Eruption | 0 | 0.00 | 67.5 | 36.5 | 166.2 | 98.8 | 575.0 | 422.9 | 79 | 67.0 | 10.2 | 8.33 | 250.5 |
| Breath of Corruption | 0 | 0.00 | 68.9 | 77.5 | 0.00 | 0.00 | 100.3 | 0.00 | 4 | 2.00 | 42.3 | 38.8 | 91.7 |
| Scoundrel Strike | 0 | 0.00 | 244.4 | 115.8 | 0.00 | 0.00 | 0.00 | 43.6 | 4 | 4.00 | 61.1 | 39.9 | 85.0 |
| Dispatch (Coup de Grace) | 0 | 0.00 | 530.1 | 471.0 | 0.00 | 0.00 | 0.00 | 0.00 | 6 | 6.00 | 88.4 | 78.5 | 59.1 |
| Venomfang | 0 | 0.00 | 35.8 | 29.9 | 0.00 | 0.00 | 46.7 | 16.2 | 37 | 17.0 | 2.23 | 2.71 | 36.4 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 2.88 | 2.96 | 0.00 | 14.4 | 6.45 | 47 | 26.0 | 0.37 | 0.36 | 7.99 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 5.76 | 5.91 | 0.00 | 23.6 | 17.2 | 5 | 4.00 | 5.91 | 5.74 | 6.58 |
| Sinister Strike | 5 | 5.00 | 230.2 | 111.8 | 0.00 | 47.3 | 0.00 | 69.7 | 6 | 9.00 | 38.4 | 25.4 | 1.38 |
| Adrenaline Rush | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Keep It Rolling | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Preparation | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Roll the Bones | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sprint | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shiv | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 7.03 | 18.6 | 1 | 1.00 | 7.03 | 18.6 | -11.6 |
| Unseen Blade | 0 | 0.00 | 348.6 | 216.2 | 0.00 | 21.9 | 0.00 | 126.1 | 5 | 6.00 | 69.7 | 60.7 | -15.6 |
| Pistol Shot | 2 | 3.00 | 182.9 | 228.3 | 0.00 | 0.00 | 0.00 | 234.1 | 3 | 9.00 | 61.0 | 51.4 | -279.6 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Ghost Wolf | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  | Riptide, Unleash Life, Riptide | 0.00 | 0.00 | 0.00 | 0 |
| -5 | log |  | Gather Berries | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  | Healing Surge, Spiritwalker's Grace, Healing Wave, Healing Tide Totem | 0.00 | 0.00 | 0.00 | 0 |
| 0 | log |  | Wind Rush Totem, Riptide, Nature's Swiftness, Astral Shift, Stormstream Totem, Chain Heal | 0.00 | 0.00 | 0.00 | 0 |
| 0 | ours |  | Riptide, Astral Shift, Healing Wave x2, Healing Surge | 0.00 | 0.00 | 70.4 | 1 |
| 5 | log |  | Chain Heal, Bloodlust, Chain Heal, Soulcoiler Ritual Vessel | 31.4 | 15.7 | 256.7 | 10 |
| 5 | ours |  | Surging Totem, Totemic Projection, Healing Surge, Healing Wave, Chain Heal, Nature's Swiftness, Spirit Link Totem | 0.00 | 95.5 | 146.1 | 9 |
| 10 | log |  | Surging Totem, Unleash Life, Riptide, Spiritwalker's Grace, Healing Wave | 5.92 | 119.8 | 576.0 | 18 |
| 10 | ours |  | Riptide, Bloodlust, Chain Heal, Wind Shear, Purify Spirit, Stormstream Totem, Healing Stream Totem | 15.1 | 157.5 | 536.3 | 18 |
| 15 | log |  | Healing Wave, Purify Spirit, Healing Stream Totem, Chain Heal, Healing Wave, Riptide | 54.0 | 190.7 | 632.6 | 17 |
| 15 | ours |  | Healing Stream Totem, Riptide, Unleash Life, Healing Wave x2 | 14.4 | 45.2 | 442.7 | 15 |
| 20 | log |  | Chain Heal x2, Riptide | 41.3 | 192.1 | 778.8 | 15 |
| 20 | ours |  | Purify Spirit, Riptide, Healing Wave, Riptide | 15.5 | 16.0 | 398.7 | 13 |
| 25 | log |  | Healing Wave x2, Liquid Luster, Healing Stream Totem, Chain Heal, Totemic Projection, Healing Wave | 32.2 | 113.0 | 284.1 | 12 |
| 25 | ours |  | Healing Wave x2, Healing Surge, Purify Spirit, Healing Wave, Healing Surge | 0.00 | 32.5 | 355.9 | 12 |
| 30 | log |  | Riptide, Blood Fury, Healing Tide Totem, Chain Heal x2, Riptide | 39.5 | 155.7 | 337.1 | 14 |
| 30 | ours |  | Riptide, Liquid Luster, Healing Surge, Healing Wave, Healing Surge, Healing Wave x2, Healing Surge | 3.20 | 72.3 | 184.5 | 14 |
| 35 | log |  | Healing Wave, Surging Totem, Riptide, Healing Wave | 0.00 | 130.1 | 374.2 | 12 |
| 35 | ours |  | Healing Wave, Purify Spirit, Healing Wave, Riptide | 36.1 | 160.1 | 329.4 | 14 |
| 40 | log |  | Unleash Life, Chain Heal, Healing Stream Totem, Chain Heal, Totemic Projection | 0.00 | 310.9 | 606.5 | 12 |
| 40 | ours |  | Unleash Life, Healing Wave, Healing Surge, Blood Fury, Riptide, Healing Wave, Healing Surge, Healing Wave | 24.0 | 123.7 | 376.7 | 13 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 204.2 | 48.2 | 787.0 | 419.0 | 2755.4 | 2134.5 | - | - | - | - | 1145.0 |
| Acid Rain | 0 | 0.00 | 179.4 | 45.0 | 700.5 | 409.4 | 2434.7 | 2078.9 | 163 | 124.0 | 20.3 | 20.4 | 781.2 |
| Void Eruption | 0 | 0.00 | 24.9 | 3.20 | 86.5 | 9.60 | 320.7 | 55.6 | 92 | 16.0 | 4.70 | 4.27 | 363.7 |
| Bloodlust | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Tide Totem | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wind Rush Totem | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soulcoiler Ritual Vessel | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Astral Shift | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Blood Fury | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Nature's Swiftness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 1 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 6 | 11.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 9 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 6 | 6.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spiritwalker's Grace | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Defensive Stance, Sweeping Strikes | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  |  | 0.00 | 13.8 | 150.9 | 5 |
| -5 | log |  |  | 0.00 | 0.00 | 48.3 | 1 |
| -5 | ours |  | Defensive Stance | 0.00 | 25.3 | 197.8 | 13 |
| 0 | log | 3 Spirit of Hunger | Charge x2, Cleave, Overpower | 253.4 | 0.00 | 392.6 | 6 |
| 0 | ours | 1 Spirit of Hunger | Spell Reflection, Concentrated Silvermoon Health Potion, Cleave, Sweeping Strikes | 82.9 | 38.2 | 177.4 | 12 |
| 5 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Battle Stance, Liquid Luster, Cleave, Colossus Smash, Avatar, Bladestorm, Mortal Strike, Pummel, Mortal Strike | 1017.0 | 430.6 | 3246.8 | 14 |
| 5 | ours | 4 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Overpower, Cleave, Shadowmeld, Overpower, Mortal Strike | 487.7 | 584.3 | 1285.4 | 17 |
| 10 | log | 5 Spirit of Hunger | Spell Reflection, Mortal Strike x2, Cleave, Die by the Sword, Execute x2, Cleave, Overpower | 2780.9 | 1492.3 | 8925.9 | 18 |
| 10 | ours | 2 Territorial Matriarch, 1 Spirit of Hunger | Liquid Luster, Slam, Battle Stance, Cleave, Colossus Smash, Avatar, Bladestorm | 263.9 | 701.4 | 3320.2 | 18 |
| 15 | log | 5 Spirit of Hunger | Execute, Cleave, Overpower, Execute, Bladestorm, Mortal Strike x2 | 2214.4 | 1674.5 | 8348.6 | 18 |
| 15 | ours | 1 Starvation Effigy, 1 Thornclaw Gatherer | Cleave, Defensive Stance, Cleave | 155.5 | 320.8 | 3887.4 | 18 |
| 20 | log | 5 Spirit of Hunger | Mortal Strike x3, Cleave, Overpower, Execute, Sweeping Strikes, Cleave | 2328.4 | 1434.7 | 5636.2 | 15 |
| 20 | ours | 5 Spirit of Hunger, 1 Keen-Eyed Striker | Execute x2, Cleave, Overpower, Spell Reflection, Cleave, Execute | 1561.4 | 1625.9 | 7385.8 | 17 |
| 25 | log | 4 Spirit of Hunger | Execute, Overpower, Cleave, Overpower, Execute, Cleave | 2210.3 | 1508.6 | 6661.1 | 14 |
| 25 | ours | 2 Spirit of Hunger | Execute, Bladestorm, Battle Stance, Cleave | 1581.7 | 1623.0 | 4823.6 | 18 |
| 30 | log | 4 Spirit of Hunger, 2 Earthwhisper Tender | Execute x2, Pummel, Cleave, Execute, Bladestorm, Mortal Strike, Rallying Cry, Mortal Strike, Spell Reflection | 1942.5 | 1612.1 | 4094.6 | 14 |
| 30 | ours | 2 Spirit of Hunger | Cleave, Execute, Sweeping Strikes | 369.2 | 378.2 | 1803.1 | 14 |
| 35 | log | 3 Earthwhisper Tender, 2 Territorial Matriarch | Mortal Strike x3, Cleave, Overpower x2, Cleave, Colossus Smash | 0.00 | 1532.3 | 6406.3 | 12 |
| 35 | ours | 6 Spirit of Hunger | Cleave, Rallying Cry, Defensive Stance, Overpower, Cleave, Execute, Pummel, Execute, Battle Stance, Cleave | 1827.7 | 1201.7 | 3872.3 | 14 |
| 40 | log | 4 Thornclaw Gatherer | Execute, Cleave, Execute x2, Cleave, Overpower | 0.00 | 1166.0 | 6211.0 | 13 |
| 40 | ours | 5 Spirit of Hunger | Impending Victory, Overpower, Defensive Stance, Cleave, Overpower, Mortal Strike | 813.4 | 528.0 | 1692.2 | 14 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.7k | 4497.4 | 7713.7 | 5271.8 | 35.9k | 22.6k | - | - | - | - | 24.0k |
| Reap the Storm | 0 | 0.00 | 884.1 | 329.6 | 2329.4 | 1208.0 | 10.3k | 5321.4 | 165 | 87.0 | 81.7 | 78.8 | 6621.0 |
| Bladestorm | 3 | 2.00 | 667.7 | 340.2 | 1863.5 | 1441.7 | 8408.3 | 5948.7 | 301 | 190.0 | 36.3 | 40.7 | 3208.9 |
| Dreadnaught | 0 | 0.00 | 0.00 | 83.2 | 915.5 | 276.9 | 3697.7 | 1213.4 | 131 | 55.0 | 35.2 | 28.6 | 3039.7 |
| Execute | 11 | 6.00 | 2378.5 | 991.4 | 196.7 | 0.00 | 1468.9 | 826.2 | 22 | 12.0 | 183.8 | 151.5 | 2226.5 |
| Cleave | 10 | 9.00 | 594.7 | 353.4 | 1305.7 | 745.5 | 3934.7 | 2668.1 | 124 | 95.0 | 47.1 | 39.7 | 2068.2 |
| Heroic Strike | 0 | 0.00 | 1020.1 | 177.7 | 85.2 | 0.00 | 1080.5 | 127.9 | 8 | 3.00 | 273.2 | 101.9 | 1880.3 |
| Overpower | 6 | 3.00 | 1038.4 | 118.4 | 0.00 | 466.6 | 1129.3 | 290.2 | 12 | 6.00 | 180.6 | 145.9 | 1292.5 |
| Slayer's Strike | 0 | 0.00 | 2106.0 | 613.5 | 0.00 | 0.00 | 0.00 | 452.2 | 17 | 10.0 | 123.9 | 106.6 | 1040.2 |
| Mortal Strike | 10 | 1.00 | 1256.2 | 296.2 | 0.00 | 54.9 | 0.00 | 131.2 | 10 | 6.00 | 125.6 | 80.4 | 773.9 |
| Perfected Guillotine | 0 | 0.00 | 585.1 | 35.6 | 95.7 | 0.00 | 583.2 | 488.8 | 8 | 8.00 | 158.0 | 65.5 | 739.7 |
| Concussive Slam | 0 | 0.00 | 0.00 | 41.2 | 359.7 | 253.6 | 1520.0 | 1013.0 | 126 | 113.0 | 14.9 | 11.6 | 571.9 |
| Deep Wounds | 0 | 0.00 | 553.0 | 249.6 | 6.32 | 29.0 | 556.8 | 314.2 | 119 | 83.0 | 9.38 | 7.14 | 523.3 |
| Slam | 0 | 1.00 | 630.0 | 326.6 | 0.00 | 76.3 | 581.4 | 454.3 | 12 | 12.0 | 100.9 | 71.4 | 354.2 |
| Auto Attack | 0 | 0.00 | 776.6 | 287.6 | 0.00 | 0.00 | 0.00 | 161.7 | 21 | 13.0 | 37.0 | 34.6 | 327.4 |
| Acidbrood Scourge | 0 | 0.00 | 22.8 | 12.4 | 72.2 | 44.8 | 320.6 | 203.2 | 44 | 31.0 | 9.44 | 8.40 | 155.1 |
| Rend | 0 | 0.00 | 154.5 | 119.5 | 354.4 | 374.5 | 1477.1 | 1414.9 | 244 | 259.0 | 8.14 | 7.37 | 77.1 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 5.89 | 0.00 | 23.4 | 21.4 | 5 | 4.00 | 5.87 | 5.35 | 7.94 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 2.95 | 0.00 | 10.6 | 10.2 | 37 | 29.0 | 0.37 | 0.35 | 3.35 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spell Reflection | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroic Leap | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 5.19 | 0 | 2.00 | - | 2.60 | -5.19 |
| Charge | 2 | 0.00 | 1.04 | 7.21 | 0.00 | 0.00 | 0.00 | 0.00 | 2 | 3.00 | 0.52 | 2.40 | -6.16 |
| Venomfang | 0 | 0.00 | 19.6 | 14.5 | 0.00 | 0.00 | 62.1 | 101.5 | 35 | 46.0 | 2.34 | 2.52 | -34.3 |
| Colossus Smash | 1 | 1.00 | 16.1 | 28.2 | 15.8 | 68.3 | 276.9 | 281.2 | 12 | 18.0 | 25.7 | 21.0 | -68.9 |
| Void Eruption | 0 | 0.00 | 20.7 | 29.1 | 47.8 | 90.7 | 259.9 | 368.5 | 48 | 81.0 | 6.84 | 6.03 | -160.0 |
| Rotten Supplies | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 309.5 | 0 | 1.00 | - | 309.5 | -309.5 |
| Venomfang Burst | 0 | 0.00 | 21.7 | 42.3 | 56.9 | 140.9 | 240.6 | 512.2 | 66 | 169.0 | 4.84 | 4.11 | -376.2 |


