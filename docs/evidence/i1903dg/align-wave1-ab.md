# mplus-compare: Rq8vjW6TXLaMwYPA#1 against w1

Command: `mplus-compare align --ref 26582959 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/bots-events.sqlite --party ab --on 245855 --watch 241816 --window 0-150 --span 45 --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --out /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/al/ab`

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
| Keen-Eyed Striker | w1 run 5 ab | 29.9 | 2.11 | 75.6 | 73.5 | 19.9k |
| Keen-Eyed Striker | w1 run 5 ab | 29.9 | 2.11 | 75.6 | 73.5 | 19.7k |
| Keen-Eyed Striker | w1 run 5 ab | 31.8 | 4.03 | 75.6 | 71.6 | 20.3k |
| Spirit of Hunger | w1 run 5 ab | 27.8 | 0.00 | 75.6 | 75.6 | 37.6k |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| Druid-Feral | log | 78.0k | 10.8k | 8 | 0.50 | Spirit of Hunger 50%, Thornclaw Gatherer 38%, Warding Incense 12% |
| Druid-Feral | w1 run 5 ab | 58.8k | 4227.4 | 8 | 0.38 | Spirit of Hunger 38%, Territorial Matriarch 25%, Earthwhisper Tender 12% |
| Monk-Brewmaster | log | 27.5k | 6270.8 | 9 | 0.89 | Spirit of Hunger 89%, Thornclaw Gatherer 11% |
| Monk-Brewmaster | w1 run 5 ab | 25.4k | 1911.8 | 10 | 0.10 | Keen-Eyed Striker 40%, Thornclaw Gatherer 20%, Spirit of Hunger 10% |
| Rogue-Outlaw | log | 58.1k | 11.4k | 11 | 0.82 | Spirit of Hunger 82%, Earthwhisper Tender 18% |
| Rogue-Outlaw | w1 run 5 ab | 1426.0 | 97.8 | 0 | 0.00 |  |
| Shaman-Restoration | log | 3746.7 | 204.2 | 0 | 0.00 |  |
| Shaman-Restoration | w1 run 5 ab | 2548.6 | 128.4 | 0 | 0.00 |  |
| Warrior-Arms | log | 56.4k | 12.7k | 12 | 0.92 | Spirit of Hunger 92%, Earthwhisper Tender 8% |
| Warrior-Arms | w1 run 5 ab | 42.7k | 5624.1 | 7 | 0.29 | Territorial Matriarch 57%, Spirit of Hunger 29%, Earthwhisper Tender 14% |

### Druid-Feral: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -5 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  | Barkskin, Frenzied Regeneration, Cat Form | 0.00 | 0.00 | 0.00 | 0 |
| 0 | log | 1 Warding Incense, 1 Thornclaw Gatherer | Burn Incense, Tiger Dash, Rake | 20.9 | 5.83 | 65.6 | 7 |
| 0 | ours | 1 Earthwhisper Tender | Skull Bash, Heart of the Wild, Cat Form | 0.00 | 0.00 | 29.4 | 2 |
| 5 | log | 2 Thornclaw Gatherer, 1 Spirit of Hunger | Rake x3, Incarnation: Avatar of Ashamane, Tiger's Fury, Voracious Heart of Ula'tek, Potion of Recklessness, Primal Wrath, Frantic Frenzy, Barkskin | 267.2 | 161.3 | 2276.2 | 14 |
| 5 | ours | 1 Territorial Matriarch, 1 Spirit of Hunger, 1 Keen-Eyed Striker | Survival Instincts, Rake x3 | 20.6 | 10.2 | 131.6 | 7 |
| 10 | log | 3 Spirit of Hunger | Ravage, Ferocious Bite, Swipe, Ravage, Primal Wrath, Prowl | 2782.1 | 2861.1 | 19.0k | 18 |
| 10 | ours | 2 Spirit of Hunger, 1 Curious Yearling, 1 Territorial Matriarch | Ravage, Swipe, Rake, Swipe | 320.6 | 292.4 | 1012.1 | 14 |
| 15 | log | 4 Spirit of Hunger, 2 Earthwhisper Tender | Rake, Skull Bash x2, Ferocious Bite x3, Swipe | 2756.3 | 3259.4 | 13.3k | 18 |
| 15 | ours | 2 Territorial Matriarch, 1 Spirit of Hunger, 1 Starvation Effigy | Ravage, Incarnation: Avatar of Ashamane, Potion of Recklessness, Voracious Heart of Ula'tek, Tiger's Fury, Prowl, Swipe, Frantic Frenzy, Primal Wrath, Remove Corruption | 501.7 | 1364.3 | 8046.5 | 17 |
| 20 | log | 3 Spirit of Hunger | Ferocious Bite x2, Swipe, Ravage, Primal Wrath | 2281.1 | 3027.0 | 9348.3 | 15 |
| 20 | ours | 2 Starvation Effigy, 1 Earthwhisper Tender, 1 Spirit of Hunger | Bear Form, Shred, Ravage, Skull Bash, Frenzied Regeneration, Ferocious Bite | 623.4 | 3865.8 | 16.9k | 18 |
| 25 | log | 3 Spirit of Hunger | Swipe, Ferocious Bite, Swipe, Survival Instincts, Ferocious Bite, Ravage | 1981.4 | 2208.1 | 7054.9 | 14 |
| 25 | ours | 4 Spirit of Hunger | Ferocious Bite, Primal Wrath, Shadowmeld, Rake, Remove Corruption, Ravage | 1786.9 | 2590.5 | 10.9k | 18 |
| 30 | log | 2 Earthwhisper Tender, 1 Spirit of Hunger | Swipe, Ferocious Bite, Skull Bash x2, Swipe, Primal Wrath, Swipe | 707.0 | 1272.8 | 4672.5 | 14 |
| 30 | ours | 3 Territorial Matriarch | Ravage, Primal Wrath, Soothe, Swipe | 1204.2 | 2349.5 | 9320.0 | 18 |
| 35 | log | 4 Earthwhisper Tender | Ferocious Bite x3, Swipe, Ravage | 0.00 | 1876.8 | 6333.8 | 12 |
| 35 | ours | 5 Starvation Effigy | Ravage, Swipe x2, Ravage, Ferocious Bite | 894.9 | 1923.6 | 7732.2 | 16 |
| 40 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Swipe, Tiger's Fury, Rake x3, Primal Wrath | 0.00 | 932.9 | 3205.9 | 13 |
| 40 | ours | 2 Spirit of Hunger, 1 Starvation Effigy, 1 Thornclaw Gatherer | Ferocious Bite x3, Primal Wrath, Skull Bash, Soothe | 720.0 | 1656.2 | 5283.4 | 16 |

### Druid-Feral: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 10.8k | 4227.4 | 12.5k | 9929.9 | 54.7k | 44.7k | - | - | - | - | 19.2k |
| Rampant Ferocity | 0 | 0.00 | 0.00 | 73.8 | 2498.6 | 1228.6 | 9420.8 | 4955.9 | 185 | 91.0 | 64.4 | 68.8 | 5661.0 |
| Rip | 0 | 0.00 | 1816.6 | 650.3 | 3027.3 | 2630.6 | 15.1k | 11.6k | 423 | 275.0 | 47.3 | 54.3 | 5061.9 |
| Unseen Swipe | 0 | 0.00 | 241.2 | 49.2 | 780.1 | 262.5 | 3228.2 | 1055.2 | 188 | 64.0 | 22.6 | 21.4 | 2882.5 |
| Swipe | 7 | 3.00 | 241.3 | 85.2 | 687.4 | 246.8 | 2693.0 | 825.4 | 100 | 42.0 | 36.2 | 27.6 | 2464.4 |
| Dreadful Wound | 0 | 0.00 | 517.2 | 436.2 | 1271.1 | 680.5 | 4430.6 | 2769.4 | 161 | 94.0 | 38.6 | 41.3 | 2332.6 |
| Ferocious Bite | 9 | 2.00 | 2769.5 | 705.2 | 0.00 | 0.00 | 0.00 | 0.00 | 9 | 2.00 | 307.7 | 352.6 | 2064.3 |
| Rake | 5 | 5.00 | 1681.0 | 855.3 | 907.3 | 222.3 | 1878.1 | 2003.1 | 96 | 74.0 | 46.5 | 41.6 | 1385.7 |
| Tear | 0 | 0.00 | 313.8 | 118.4 | 543.4 | 741.0 | 3734.1 | 3038.5 | 167 | 129.0 | 27.5 | 30.2 | 693.5 |
| Acidbrood Scourge | 0 | 0.00 | 53.7 | 10.3 | 101.2 | 47.8 | 574.2 | 230.9 | 88 | 36.0 | 8.29 | 8.03 | 440.0 |
| Auto Attack | 0 | 0.00 | 758.0 | 251.3 | 0.00 | 0.00 | 52.1 | 307.2 | 55 | 48.0 | 14.7 | 11.6 | 251.5 |
| Void Eruption | 0 | 0.00 | 30.5 | 17.7 | 49.8 | 44.1 | 264.8 | 149.8 | 58 | 38.0 | 5.95 | 5.57 | 133.6 |
| Unseen Slash | 0 | 0.00 | 0.00 | 0.00 | 94.9 | 0.00 | 34.1 | 83.6 | 6 | 4.00 | 21.5 | 20.9 | 45.4 |
| Twin Claw | 0 | 0.00 | 38.2 | 0.00 | 0.00 | 0.00 | 18.4 | 34.0 | 2 | 1.00 | 28.3 | 34.0 | 22.5 |
| Barkskin | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Avatar of Ashamane | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Burn Incense | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Tiger Dash | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Survival Instincts | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Tiger's Fury | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Prowl | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 4 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Devour Morsel | 0 | 0.00 | 133.8 | 85.9 | 13.1 | 0.00 | 65.2 | 127.2 | 10 | 13.0 | 21.2 | 16.4 | -0.94 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 3.05 | 0.00 | 0.00 | 8.36 | 8.38 | 22 | 30.0 | 0.38 | 0.38 | -3.07 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 12.2 | 0.00 | 0.00 | 24.3 | 18.3 | 4 | 5.00 | 6.08 | 6.09 | -6.16 |
| Shred | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 175.4 | 0 | 1.00 | - | 175.4 | -175.4 |
| Primal Wrath | 4 | 3.00 | 188.2 | 188.0 | 561.6 | 643.3 | 2463.9 | 2599.1 | 58 | 51.0 | 55.4 | 67.3 | -216.7 |
| Ravage | 4 | 5.00 | 1033.6 | 685.2 | 524.4 | 773.8 | 2346.3 | 3758.6 | 56 | 54.0 | 69.7 | 96.6 | -1313.4 |
| Frantic Frenzy | 1 | 1.00 | 979.4 | 0.00 | 1440.1 | 2408.4 | 8333.7 | 10.9k | 219 | 205.0 | 49.1 | 64.9 | -2558.2 |

### Monk-Brewmaster: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 2 Thornclaw Gatherer | Roll, Provoke, Keg Smash, Roll | 0.00 | 0.00 | 78.7 | 2 |
| -10 | ours | 1 Territorial Matriarch, 1 Thornclaw Gatherer | Keg Smash, Provoke | 0.00 | 0.00 | 46.9 | 4 |
| -5 | log | 1 Thornclaw Gatherer, 1 Territorial Matriarch | Blackout Kick, Roll, Keg Smash, Tiger's Lust | 0.00 | 28.2 | 153.6 | 7 |
| -5 | ours | 1 Spirit of Hunger | Keg Smash | 0.00 | 0.00 | 24.0 | 3 |
| 0 | log | 2 Spirit of Hunger | Breath of Fire, Provoke, Spinning Crane Kick, Voracious Heart of Ula'tek, Invoke Niuzao, the Black Ox, Purifying Brew, Keg Smash, Celestial Infusion | 145.5 | 9.92 | 147.2 | 8 |
| 0 | ours | 1 Spirit of Hunger, 1 Thornclaw Gatherer | Purifying Brew x2, Keg Smash, Stoneform, Fortifying Brew, Celestial Infusion, Keg Smash | 165.7 | 129.0 | 499.5 | 12 |
| 5 | log | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Light's Potential, Blackout Kick, Breath of Fire, Tiger Palm, Keg Smash, Purifying Brew, Spear Hand Strike, Harpoon | 910.3 | 192.7 | 3094.7 | 16 |
| 5 | ours | 2 Keen-Eyed Striker, 1 Curious Yearling, 1 Earthwhisper Tender | Blackout Kick, Breath of Fire, Invoke Niuzao, the Black Ox, Purifying Brew, Spear Hand Strike, Tiger Palm, Black Ox Brew, Purifying Brew, Celestial Infusion, Purifying Brew | 193.7 | 748.5 | 1972.9 | 13 |
| 10 | log | 3 Spirit of Hunger | Chi Burst, Blackout Kick, Breath of Fire, Purifying Brew, Tiger Palm, Keg Smash, Purifying Brew, Celestial Infusion | 973.9 | 659.5 | 3988.3 | 18 |
| 10 | ours | 2 Keen-Eyed Striker, 1 Territorial Matriarch, 1 Thornclaw Gatherer | Voracious Heart of Ula'tek, Blackout Kick, Tiger Palm, Purifying Brew, Keg Smash, Light's Potential, Breath of Fire | 77.7 | 720.6 | 2169.9 | 15 |
| 15 | log | 4 Spirit of Hunger | Blackout Kick, Breath of Fire, Tiger Palm, Keg Smash, Purifying Brew, Black Ox Brew, Blackout Kick | 980.9 | 742.7 | 4079.9 | 18 |
| 15 | ours | 3 Keen-Eyed Striker, 1 Thornclaw Gatherer | Blackout Kick, Tiger Palm, Purifying Brew, Celestial Infusion, Keg Smash, Purifying Brew, Blackout Kick | 38.5 | 936.2 | 3407.3 | 17 |
| 20 | log | 3 Spirit of Hunger | Tiger Palm, Breath of Fire, Purifying Brew, Keg Smash, Blackout Kick, Breath of Fire, Purifying Brew | 846.4 | 715.2 | 2934.4 | 16 |
| 20 | ours | 2 Starvation Effigy, 2 Spirit of Hunger, 1 Keen-Eyed Striker | Tiger Palm, Purifying Brew, Breath of Fire, Keg Smash, Purifying Brew, Provoke, Blackout Kick, Tiger Palm, Purifying Brew | 474.3 | 1364.2 | 4496.6 | 18 |
| 25 | log | 4 Spirit of Hunger | Tiger Palm, Keg Smash, Purifying Brew, Celestial Infusion, Blackout Kick, Tiger Palm, Breath of Fire | 1003.8 | 628.5 | 2379.9 | 14 |
| 25 | ours | 4 Spirit of Hunger | Breath of Fire, Celestial Infusion, Purifying Brew, Keg Smash, Blackout Kick, Purifying Brew, Tiger Palm, Purifying Brew | 771.8 | 878.9 | 4438.5 | 18 |
| 30 | log | 3 Spirit of Hunger, 1 Territorial Matriarch | Concentrated Silvermoon Health Potion, Purifying Brew, Keg Smash, Breath of Fire, Fortifying Brew, Blackout Kick, Touch of Death, Paralysis | 1410.1 | 551.9 | 1252.2 | 14 |
| 30 | ours | 2 Territorial Matriarch, 2 Spirit of Hunger, 1 Thornclaw Gatherer | Spear Hand Strike, Paralysis, Breath of Fire, Blackout Kick, Purifying Brew, Black Ox Brew, Purifying Brew, Celestial Infusion, Tiger Palm, Purifying Brew, Keg Smash | 431.4 | 505.8 | 2320.6 | 18 |
| 35 | log | 2 Earthwhisper Tender, 1 Keen-Eyed Striker, 1 Thornclaw Gatherer | Roll, Provoke, Keg Smash, Breath of Fire, Spear Hand Strike, Blackout Kick | 0.00 | 231.5 | 1122.6 | 12 |
| 35 | ours | 2 Territorial Matriarch, 1 Thornclaw Gatherer | Breath of Fire, Purifying Brew, Blackout Kick, Tiger Palm, Purifying Brew, Celestial Infusion, Chi Burst | 497.3 | 802.9 | 3710.1 | 16 |
| 40 | log | 2 Keen-Eyed Striker, 1 Thornclaw Gatherer | Tiger Palm, Purifying Brew, Keg Smash, Harpoon, Chi Burst, Blackout Kick | 0.00 | 855.9 | 1914.8 | 13 |
| 40 | ours | 2 Thornclaw Gatherer, 2 Spirit of Hunger | Keg Smash, Purifying Brew, Blackout Kick, Tiger Palm, Purifying Brew, Breath of Fire | 651.6 | 944.7 | 3027.2 | 16 |

### Monk-Brewmaster: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 6270.8 | 1911.8 | 3458.7 | 5082.3 | 17.7k | 18.4k | - | - | - | - | 2031.8 |
| Chi Burst | 1 | 0.00 | 84.0 | 0.00 | 104.3 | 0.00 | 1220.5 | 0.00 | 17 | 0.00 | 82.9 | - | 1408.9 |
| Touch of Death | 1 | 0.00 | 1052.3 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 1052.3 | - | 1052.3 |
| Coalescence | 0 | 0.00 | 236.1 | 72.8 | 196.6 | 49.3 | 817.3 | 278.6 | 366 | 163.0 | 3.42 | 2.46 | 849.3 |
| Stomp | 0 | 0.00 | 66.4 | 28.5 | 265.0 | 156.7 | 1312.3 | 685.0 | 77 | 45.0 | 21.3 | 19.3 | 773.5 |
| Dragonfire Brew | 0 | 0.00 | 87.6 | 23.7 | 206.4 | 130.1 | 921.8 | 542.6 | 189 | 106.0 | 6.43 | 6.57 | 519.5 |
| Aflame | 0 | 0.00 | 123.8 | 61.7 | 341.5 | 251.9 | 1372.3 | 1024.5 | 450 | 318.0 | 4.08 | 4.21 | 499.5 |
| Breath of Fire | 8 | 5.00 | 378.2 | 34.7 | 223.7 | 204.6 | 993.9 | 890.1 | 267 | 242.0 | 5.98 | 4.67 | 466.4 |
| Keg Smash | 7 | 6.00 | 457.5 | 139.0 | 301.6 | 315.8 | 1137.6 | 1043.7 | 89 | 82.0 | 21.3 | 18.3 | 398.3 |
| Fiery Shrapnel | 0 | 0.00 | 71.5 | 22.7 | 51.0 | 27.3 | 200.7 | 145.6 | 91 | 64.0 | 3.55 | 3.06 | 127.5 |
| Spinning Crane Kick | 1 | 0.00 | 6.82 | 0.00 | 9.92 | 0.00 | 27.2 | 0.00 | 19 | 0.00 | 2.31 | - | 43.9 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 2.93 | 3.16 | 0.00 | 8.02 | 6.94 | 29 | 27.0 | 0.39 | 0.37 | 1.32 |
| Devour Morsel | 0 | 0.00 | 10.4 | 0.00 | 0.00 | 32.4 | 109.2 | 86.1 | 7 | 7.00 | 17.1 | 16.9 | 1.09 |
| Fortifying Brew | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purifying Brew | 9 | 16.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Harpoon | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spear Hand Strike | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Invoke Niuzao, the Black Ox | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Black Ox Brew | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Light's Potential | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Celestial Infusion | 3 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Concentrated Silvermoon Health Potion | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Provoke | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 6.33 | 6.33 | 0.00 | 18.5 | 25.3 | 4 | 5.00 | 6.21 | 6.32 | -6.77 |
| Tiger Palm | 6 | 6.00 | 1433.7 | 360.5 | 0.00 | 354.7 | 0.00 | 739.8 | 6 | 6.00 | 238.9 | 242.5 | -21.3 |
| Acidbrood Scourge | 0 | 0.00 | 13.3 | 16.3 | 22.6 | 49.7 | 80.0 | 131.7 | 17 | 25.0 | 6.82 | 7.91 | -81.8 |
| Empty Barrel | 0 | 0.00 | 445.3 | 184.0 | 157.0 | 277.2 | 736.2 | 970.9 | 20 | 23.0 | 66.9 | 62.3 | -93.5 |
| Auto Attack | 0 | 0.00 | 321.8 | 48.2 | 0.00 | 88.3 | 0.00 | 295.5 | 31 | 28.0 | 10.4 | 15.4 | -110.2 |
| Blackout Kick | 7 | 7.00 | 406.0 | 131.7 | 0.00 | 127.3 | 716.8 | 989.3 | 21 | 21.0 | 53.5 | 59.4 | -125.4 |
| Harmonic Surge | 0 | 0.00 | 453.6 | 321.3 | 545.5 | 1054.0 | 3553.5 | 3556.1 | 92 | 92.0 | 49.5 | 53.6 | -378.8 |
| Overwhelming Force | 0 | 0.00 | 218.1 | 131.2 | 430.4 | 806.1 | 2458.9 | 2891.6 | 149 | 185.0 | 20.9 | 20.7 | -721.4 |
| Aspect of Harmony | 0 | 0.00 | 235.2 | 157.2 | 109.5 | 459.4 | 499.0 | 1240.0 | 238 | 408.0 | 3.55 | 4.55 | -1012.8 |
| Special Delivery | 0 | 0.00 | 169.1 | 169.1 | 484.0 | 697.7 | 1542.6 | 2886.6 | 145 | 248.0 | 15.1 | 15.1 | -1557.8 |

### Rogue-Outlaw: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 3 Thornclaw Gatherer, 1 Keen-Eyed Striker | Sap, Sprint, Pistol Shot x3 | 0.00 | 0.00 | 228.7 | 2 |
| -10 | ours |  | Cloak of Shadows | 0.00 | 0.00 | 73.4 | 3 |
| -5 | log | 1 Territorial Matriarch, 1 Thornclaw Gatherer | Pistol Shot x2, Feint | 0.00 | 0.00 | 310.5 | 6 |
| -5 | ours |  |  | 0.00 | 0.00 | 91.8 | 4 |
| 0 | log | 2 Earthwhisper Tender, 2 Spirit of Hunger | Blade Flurry x2, Roll the Bones, Kick, Blade Rush, Keep It Rolling, Between the Eyes x2, Liquid Luster, Adrenaline Rush | 582.3 | 85.1 | 1589.0 | 11 |
| 0 | ours |  |  | 0.00 | 0.00 | 43.0 | 6 |
| 5 | log | 2 Spirit of Hunger | Killing Spree, Coup de Grace, Blade Flurry x2, Blade Rush | 1910.1 | 381.4 | 8832.6 | 14 |
| 5 | ours |  | Stoneform, Blade Flurry, Feint, Evasion, Roll the Bones, Keep It Rolling | 0.00 | 19.0 | 80.4 | 11 |
| 10 | log | 5 Spirit of Hunger | Between the Eyes x3, Blade Flurry x2, Between the Eyes, Sprint, Between the Eyes | 1597.2 | 153.8 | 5673.8 | 18 |
| 10 | ours |  | Crimson Vial, Tricks of the Trade, Feint | 18.5 | 71.9 | 225.9 | 13 |
| 15 | log | 3 Spirit of Hunger | Preparation, Blade Flurry x2, Blade Rush, Between the Eyes, Sinister Strike, Adrenaline Rush, Killing Spree | 1967.1 | 1680.3 | 8582.6 | 18 |
| 15 | ours |  |  | 0.00 | 17.8 | 90.6 | 16 |
| 20 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Dispatch, Blade Flurry x2, Between the Eyes, Kick, Between the Eyes, Blade Rush | 2374.4 | 1189.5 | 9221.3 | 16 |
| 20 | ours |  | Liquid Luster | 9.52 | 28.6 | 112.8 | 17 |
| 25 | log | 4 Spirit of Hunger, 1 Territorial Matriarch | Sinister Strike x2, Coup de Grace, Sprint, Shiv, Blade Flurry x2, Dispatch | 1544.1 | 914.8 | 4799.1 | 13 |
| 25 | ours |  |  | 7.55 | 14.7 | 100.3 | 18 |
| 30 | log | 6 Spirit of Hunger | Pistol Shot x2, Between the Eyes, Sinister Strike x2, Dispatch, Blade Flurry x2 | 1397.1 | 1151.7 | 3475.3 | 13 |
| 30 | ours | 1 Starvation Effigy, 1 Territorial Matriarch, 1 Thornclaw Gatherer | Blade Rush, Adrenaline Rush, Shiv, Between the Eyes | 62.2 | 22.7 | 601.4 | 16 |
| 35 | log | 5 Thornclaw Gatherer | Dispatch, Blade Rush, Sinister Strike x2, Dispatch | 0.00 | 641.0 | 4025.6 | 12 |
| 35 | ours | 2 Spirit of Hunger | Blade Flurry, Killing Spree, Preparation, Feint, Blade Rush, Roll the Bones | 1290.0 | 2654.5 | 9193.4 | 16 |
| 40 | log | 4 Keen-Eyed Striker, 2 Thornclaw Gatherer | Pistol Shot x2, Between the Eyes, Blade Flurry x2, Dispatch, Pistol Shot x2, Sprint | 0.00 | 1107.0 | 2531.8 | 13 |
| 40 | ours | 3 Spirit of Hunger, 1 Starvation Effigy, 1 Thornclaw Gatherer | Killing Spree, Between the Eyes, Blade Flurry, Dispatch, Sinister Strike, Tricks of the Trade, Sinister Strike | 1131.1 | 2020.5 | 7357.1 | 16 |

### Rogue-Outlaw: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 11.4k | 97.8 | 5108.8 | 174.6 | 41.6k | 1153.7 | - | - | - | - | 56.7k |
| Blade Flurry | 12 | 1.00 | 999.1 | 0.00 | 3668.4 | 1.05 | 33.0k | 4.18 | 1579 | 5.00 | 23.9 | 1.05 | 37.7k |
| Blade Rush | 4 | 1.00 | 477.3 | 50.5 | 808.3 | 0.00 | 3688.9 | 182.7 | 48 | 4.00 | 103.6 | 58.3 | 4741.2 |
| Killing Spree | 2 | 0.00 | 1669.1 | 0.00 | 167.0 | 0.00 | 1217.5 | 0.00 | 32 | 0.00 | 95.4 | - | 3053.6 |
| Between the Eyes | 11 | 0.00 | 2249.2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 11 | 0.00 | 204.5 | - | 2249.2 |
| Instant Poison | 0 | 0.00 | 203.3 | 0.00 | 183.0 | 0.00 | 1507.7 | 10.0 | 578 | 4.00 | 3.28 | 2.50 | 1884.0 |
| Auto Attack | 0 | 0.00 | 1769.2 | 0.00 | 0.00 | 0.00 | 53.1 | 27.8 | 132 | 3.00 | 13.8 | 9.27 | 1794.4 |
| Main Gauche | 0 | 0.00 | 1176.5 | 0.00 | 20.3 | 0.00 | 523.2 | 16.7 | 38 | 1.00 | 45.3 | 16.7 | 1703.3 |
| Dispatch | 3 | 0.00 | 748.9 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 3 | 0.00 | 249.6 | - | 748.9 |
| Perfected Guillotine | 0 | 0.00 | 341.3 | 0.00 | 0.00 | 0.00 | 444.2 | 114.1 | 4 | 1.00 | 196.4 | 114.1 | 671.4 |
| Dispatch (Coup de Grace) | 0 | 0.00 | 530.1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 6 | 0.00 | 88.4 | - | 530.1 |
| Unseen Blade | 0 | 0.00 | 348.6 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 5 | 0.00 | 69.7 | - | 348.6 |
| Void Eruption | 0 | 0.00 | 67.5 | 32.4 | 166.2 | 109.0 | 575.0 | 357.6 | 79 | 56.0 | 10.2 | 8.91 | 309.7 |
| Scoundrel Strike | 0 | 0.00 | 244.4 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 4 | 0.00 | 61.1 | - | 244.4 |
| Sinister Strike | 5 | 0.00 | 230.2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 6 | 0.00 | 38.4 | - | 230.2 |
| Pistol Shot | 2 | 0.00 | 182.9 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 3 | 0.00 | 61.0 | - | 182.9 |
| Breath of Corruption | 0 | 0.00 | 68.9 | 0.00 | 0.00 | 0.00 | 100.3 | 24.5 | 4 | 1.00 | 42.3 | 24.5 | 144.6 |
| Venomfang Burst | 0 | 0.00 | 29.9 | 14.8 | 86.7 | 64.6 | 364.1 | 293.4 | 70 | 64.0 | 6.87 | 5.83 | 108.0 |
| Venomfang | 0 | 0.00 | 35.8 | 0.00 | 0.00 | 0.00 | 46.7 | 61.2 | 37 | 29.0 | 2.23 | 2.11 | 21.3 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 2.96 | 0.00 | 14.4 | 14.6 | 47 | 39.0 | 0.37 | 0.37 | 2.70 |
| Shiv | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 7.03 | 4.80 | 1 | 1.00 | 7.03 | 4.80 | 2.23 |
| Keep It Rolling | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sprint | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Roll the Bones | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Adrenaline Rush | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Preparation | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 5.91 | 0.00 | 23.6 | 42.0 | 5 | 7.00 | 5.91 | 6.00 | -12.4 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Ghost Wolf | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  | Healing Stream Totem, Riptide, Wind Shear, Riptide | 0.00 | 0.00 | 16.2 | 2 |
| -5 | log |  | Gather Berries | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  | Unleash Life, Stormstream Totem, Healing Wave, Healing Surge | 0.00 | 0.00 | 23.9 | 1 |
| 0 | log |  | Wind Rush Totem, Riptide, Nature's Swiftness, Astral Shift, Stormstream Totem, Chain Heal | 0.00 | 0.00 | 0.00 | 0 |
| 0 | ours |  | Riptide, Healing Wave, Healing Surge | 0.00 | 0.00 | 19.6 | 1 |
| 5 | log |  | Chain Heal, Bloodlust, Chain Heal, Soulcoiler Ritual Vessel | 31.4 | 15.7 | 256.7 | 10 |
| 5 | ours |  | Chain Heal, Riptide, Surging Totem, Healing Stream Totem | 3.37 | 41.9 | 85.1 | 12 |
| 10 | log |  | Surging Totem, Unleash Life, Riptide, Spiritwalker's Grace, Healing Wave | 5.92 | 119.8 | 576.0 | 18 |
| 10 | ours |  | Healing Tide Totem, Totemic Projection, Riptide, Healing Wave, Healing Surge, Purify Spirit, Spiritwalker's Grace | 0.00 | 64.2 | 161.3 | 8 |
| 15 | log |  | Healing Wave, Purify Spirit, Healing Stream Totem, Chain Heal, Healing Wave, Riptide | 54.0 | 190.7 | 632.6 | 17 |
| 15 | ours |  | Bloodlust, Spirit Link Totem, Chain Heal, Riptide, Chain Heal x2 | 31.8 | 60.4 | 322.6 | 12 |
| 20 | log |  | Chain Heal x2, Riptide | 41.3 | 192.1 | 778.8 | 15 |
| 20 | ours | 1 Spirit of Hunger | Nature's Swiftness, Chain Lightning, Stormstream Totem, Purify Spirit, Healing Stream Totem | 47.3 | 93.0 | 877.5 | 19 |
| 25 | log |  | Healing Wave x2, Liquid Luster, Healing Stream Totem, Chain Heal, Totemic Projection, Healing Wave | 32.2 | 113.0 | 284.1 | 12 |
| 25 | ours |  | Chain Heal, Riptide, Chain Heal x2 | 30.4 | 62.7 | 407.1 | 17 |
| 30 | log |  | Riptide, Blood Fury, Healing Tide Totem, Chain Heal x2, Riptide | 39.5 | 155.7 | 337.1 | 14 |
| 30 | ours |  | Riptide, Purify Spirit, Healing Wave, Surging Totem, Astral Shift, Healing Wave | 50.4 | 66.9 | 310.5 | 15 |
| 35 | log |  | Healing Wave, Surging Totem, Riptide, Healing Wave | 0.00 | 130.1 | 374.2 | 12 |
| 35 | ours |  | Healing Wave, Chain Heal, Riptide, Unleash Life | 0.00 | 94.7 | 286.7 | 11 |
| 40 | log |  | Unleash Life, Chain Heal, Healing Stream Totem, Chain Heal, Totemic Projection | 0.00 | 310.9 | 606.5 | 12 |
| 40 | ours |  | Purify Spirit, Concentrated Silvermoon Health Potion, Healing Stream Totem, Riptide, Healing Wave, Liquid Luster | 80.5 | 286.9 | 297.5 | 13 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 204.2 | 128.4 | 787.0 | 370.1 | 2755.4 | 2050.1 | - | - | - | - | 1198.1 |
| Acid Rain | 0 | 0.00 | 179.4 | 77.7 | 700.5 | 360.0 | 2434.7 | 1843.2 | 163 | 110.0 | 20.3 | 20.7 | 1033.7 |
| Void Eruption | 0 | 0.00 | 24.9 | 3.37 | 86.5 | 10.1 | 320.7 | 37.9 | 92 | 12.0 | 4.70 | 4.29 | 380.7 |
| Riptide | 6 | 6.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 9 | 7.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 6 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Blood Fury | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Bloodlust | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Astral Shift | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spiritwalker's Grace | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wind Rush Totem | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Tide Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soulcoiler Ritual Vessel | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 1 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Nature's Swiftness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1.41 | 0 | 4.00 | - | 0.35 | -1.41 |
| Flame Shock | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 18.2 | 0 | 4.00 | - | 4.55 | -18.2 |
| Chain Lightning | 0 | 1.00 | 0.00 | 47.3 | 0.00 | 0.00 | 0.00 | 149.3 | 0 | 3.00 | - | 65.6 | -196.7 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Defensive Stance, Sweeping Strikes | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 2 Thornclaw Gatherer | Overpower, Shadowmeld, Slam | 0.00 | 0.00 | 663.1 | 2 |
| -5 | log |  |  | 0.00 | 0.00 | 48.3 | 1 |
| -5 | ours |  |  | 0.00 | 0.00 | 83.5 | 4 |
| 0 | log | 3 Spirit of Hunger | Charge x2, Cleave, Overpower | 253.4 | 0.00 | 392.6 | 6 |
| 0 | ours |  |  | 0.00 | 0.00 | 9.05 | 2 |
| 5 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Battle Stance, Liquid Luster, Cleave, Colossus Smash, Avatar, Bladestorm, Mortal Strike, Pummel, Mortal Strike | 1017.0 | 430.6 | 3246.8 | 14 |
| 5 | ours | 1 Earthwhisper Tender, 1 Territorial Matriarch, 1 Spirit of Hunger | Cleave, Overpower x2 | 78.3 | 248.3 | 782.4 | 12 |
| 10 | log | 5 Spirit of Hunger | Spell Reflection, Mortal Strike x2, Cleave, Die by the Sword, Execute x2, Cleave, Overpower | 2780.9 | 1492.3 | 8925.9 | 18 |
| 10 | ours | 3 Territorial Matriarch, 1 Spirit of Hunger | Cleave, Execute, Spell Reflection, Overpower, Concentrated Silvermoon Health Potion, Cleave | 252.8 | 790.8 | 1708.9 | 15 |
| 15 | log | 5 Spirit of Hunger | Execute, Cleave, Overpower, Execute, Bladestorm, Mortal Strike x2 | 2214.4 | 1674.5 | 8348.6 | 18 |
| 15 | ours | 2 Territorial Matriarch, 1 Earthwhisper Tender | Liquid Luster, Overpower, Pummel, Mortal Strike, Colossus Smash, Avatar, Battle Stance, Bladestorm | 57.4 | 1009.7 | 4723.4 | 17 |
| 20 | log | 5 Spirit of Hunger | Mortal Strike x3, Cleave, Overpower, Execute, Sweeping Strikes, Cleave | 2328.4 | 1434.7 | 5636.2 | 15 |
| 20 | ours | 3 Starvation Effigy, 3 Spirit of Hunger | Cleave, Execute x2, Cleave, Execute, Overpower | 1948.6 | 2317.0 | 11.1k | 18 |
| 25 | log | 4 Spirit of Hunger | Execute, Overpower, Cleave, Overpower, Execute, Cleave | 2210.3 | 1508.6 | 6661.1 | 14 |
| 25 | ours | 2 Spirit of Hunger | Sweeping Strikes, Cleave, Execute, Bladestorm | 1671.5 | 1363.1 | 7369.0 | 18 |
| 30 | log | 4 Spirit of Hunger, 2 Earthwhisper Tender | Execute x2, Pummel, Cleave, Execute, Bladestorm, Mortal Strike, Rallying Cry, Mortal Strike, Spell Reflection | 1942.5 | 1612.1 | 4094.6 | 14 |
| 30 | ours | 2 Spirit of Hunger, 2 Thornclaw Gatherer, 1 Territorial Matriarch | Defensive Stance, Cleave, Charge, Cleave, Overpower x2 | 1778.9 | 1575.5 | 6447.2 | 17 |
| 35 | log | 3 Earthwhisper Tender, 2 Territorial Matriarch | Mortal Strike x3, Cleave, Overpower x2, Cleave, Colossus Smash | 0.00 | 1532.3 | 6406.3 | 12 |
| 35 | ours | 3 Spirit of Hunger, 2 Starvation Effigy | Spell Reflection, Cleave, Execute, Overpower, Pummel, Rallying Cry, Cleave, Overpower | 1296.6 | 964.7 | 5251.2 | 16 |
| 40 | log | 4 Thornclaw Gatherer | Execute, Cleave, Execute x2, Cleave, Overpower | 0.00 | 1166.0 | 6211.0 | 13 |
| 40 | ours | 4 Spirit of Hunger, 1 Starvation Effigy, 1 Thornclaw Gatherer | Mortal Strike, Cleave, Battle Stance, Execute, Slam, Cleave, Mortal Strike | 1415.9 | 989.9 | 4797.6 | 16 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.7k | 5624.1 | 7713.7 | 6772.5 | 35.9k | 30.3k | - | - | - | - | 13.7k |
| Reap the Storm | 0 | 0.00 | 884.1 | 579.3 | 2329.4 | 1682.3 | 10.3k | 6932.0 | 165 | 104.0 | 81.7 | 88.4 | 4286.4 |
| Execute | 11 | 5.00 | 2378.5 | 489.5 | 196.7 | 0.00 | 1468.9 | 1229.7 | 22 | 9.00 | 183.8 | 191.0 | 2324.9 |
| Dreadnaught | 0 | 0.00 | 0.00 | 58.6 | 915.5 | 533.5 | 3697.7 | 1804.1 | 131 | 81.0 | 35.2 | 29.6 | 2217.1 |
| Slayer's Strike | 0 | 0.00 | 2106.0 | 720.8 | 0.00 | 0.00 | 0.00 | 297.1 | 17 | 10.0 | 123.9 | 101.8 | 1088.2 |
| Perfected Guillotine | 0 | 0.00 | 585.1 | 0.00 | 95.7 | 77.6 | 583.2 | 308.1 | 8 | 4.00 | 158.0 | 96.4 | 878.4 |
| Cleave | 10 | 8.00 | 594.7 | 253.0 | 1305.7 | 1089.3 | 3934.7 | 3711.3 | 124 | 115.0 | 47.1 | 43.9 | 781.5 |
| Deep Wounds | 0 | 0.00 | 553.0 | 146.0 | 6.32 | 56.2 | 556.8 | 293.0 | 119 | 70.0 | 9.38 | 7.07 | 620.9 |
| Slam | 0 | 0.00 | 630.0 | 271.2 | 0.00 | 0.00 | 581.4 | 346.6 | 12 | 8.00 | 100.9 | 77.2 | 593.5 |
| Concussive Slam | 0 | 0.00 | 0.00 | 31.4 | 359.7 | 245.2 | 1520.0 | 1053.0 | 126 | 113.0 | 14.9 | 11.8 | 550.1 |
| Overpower | 6 | 6.00 | 1038.4 | 488.7 | 0.00 | 0.00 | 1129.3 | 1244.5 | 12 | 12.0 | 180.6 | 144.4 | 434.6 |
| Acidbrood Scourge | 0 | 0.00 | 22.8 | 24.2 | 72.2 | 18.1 | 320.6 | 99.5 | 44 | 16.0 | 9.44 | 8.87 | 273.7 |
| Rend | 0 | 0.00 | 154.5 | 83.2 | 354.4 | 352.6 | 1477.1 | 1281.9 | 244 | 223.0 | 8.14 | 7.70 | 268.3 |
| Auto Attack | 0 | 0.00 | 776.6 | 267.7 | 0.00 | 0.00 | 0.00 | 280.9 | 21 | 20.0 | 37.0 | 27.4 | 228.1 |
| Mortal Strike | 10 | 1.00 | 1256.2 | 663.9 | 0.00 | 0.00 | 0.00 | 542.7 | 10 | 11.0 | 125.6 | 109.7 | 49.7 |
| Colossus Smash | 1 | 1.00 | 16.1 | 13.9 | 15.8 | 40.0 | 276.9 | 226.3 | 12 | 16.0 | 25.7 | 17.5 | 28.6 |
| Venomfang | 0 | 0.00 | 19.6 | 6.29 | 0.00 | 12.1 | 62.1 | 48.0 | 35 | 37.0 | 2.34 | 1.79 | 15.4 |
| Spell Reflection | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 2.95 | 0.00 | 10.6 | 15.8 | 37 | 43.0 | 0.37 | 0.37 | -2.21 |
| Heroic Strike | 0 | 0.00 | 1020.1 | 1018.8 | 85.2 | 404.4 | 1080.5 | 765.6 | 8 | 8.00 | 273.2 | 273.6 | -2.92 |
| Charge | 2 | 1.00 | 1.04 | 0.00 | 0.00 | 0.00 | 0.00 | 6.59 | 2 | 2.00 | 0.52 | 3.29 | -5.54 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 5.24 | 5.89 | 0.00 | 23.4 | 34.0 | 5 | 7.00 | 5.87 | 5.61 | -9.90 |
| Venomfang Burst | 0 | 0.00 | 21.7 | 15.3 | 56.9 | 65.2 | 240.6 | 256.0 | 66 | 76.0 | 4.84 | 4.43 | -17.4 |
| Heroic Leap | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 7.71 | 0.00 | 40.2 | 0 | 13.0 | - | 3.68 | -47.9 |
| Bladestorm | 3 | 2.00 | 667.7 | 445.2 | 1863.5 | 2035.6 | 8408.3 | 8817.8 | 301 | 317.0 | 36.3 | 35.6 | -359.0 |
| Void Eruption | 0 | 0.00 | 20.7 | 42.2 | 47.8 | 152.8 | 259.9 | 621.5 | 48 | 130.0 | 6.84 | 6.28 | -488.1 |


