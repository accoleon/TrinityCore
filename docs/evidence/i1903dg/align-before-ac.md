# mplus-compare: nMqTCFLx9XH31vG6#14 against lq31

Command: `mplus-compare align --ref 26968381 --ours /home/accoleon/.claude-personal/jobs/25936b7b/tmp/lq31.sqlite --party ac --on 241816 --watch 245855 --window 0-150 --span 45 --out /home/accoleon/.claude-personal/jobs/25936b7b/tmp/al/ac --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --json`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Keen-Eyed Striker (241816); damage and casts of the party from 0 to 150 s of the key, pets with their owner
- source: abilities: seconds 0 to 77, when the logged Keen-Eyed Striker took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Keen-Eyed Striker | log | 28.5 | 0.00 | 76.5 | 76.5 | 24.4k |
| Keen-Eyed Striker | log | 35.2 | 6.65 | 84.7 | 78.0 | 24.4k |
| Keen-Eyed Striker | log | 35.2 | 6.65 | 72.6 | 66.0 | 24.4k |
| Keen-Eyed Striker | lq31 run 4 ac | 18.2 | 0.00 | 67.9 | 67.9 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 ac | 22.0 | 3.75 | 76.9 | 73.1 | 24.5k |
| Keen-Eyed Striker | lq31 run 4 ac | 22.0 | 3.75 | 71.1 | 67.3 | 24.5k |

### DeathKnight-Blood: casts and damage every 5 s

| s | side | aimed at | casts | Keen-Eyed Striker k | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 2 Thornclaw Gatherer | Death's Caress, Death's Advance, Marrowrend | 0.00 | 0.00 | 64.1 | 2 |
| -10 | ours | 1 Thornclaw Gatherer | Blood Boil | 0.00 | 0.00 | 48.4 | 5 |
| -5 | log | 1 Thornclaw Gatherer | Blood Boil, Heart Strike | 0.00 | 0.00 | 77.8 | 3 |
| -5 | ours | 2 Thornclaw Gatherer | Heart Strike, Blood Boil | 0.00 | 0.00 | 114.6 | 3 |
| 0 | log | 2 Keen-Eyed Striker | Blood Boil, Death Strike, Death's Caress | 106.2 | 0.00 | 60.6 | 4 |
| 0 | ours | 1 Thornclaw Gatherer | Heart Strike, Icebound Fortitude | 42.7 | 0.00 | 96.6 | 9 |
| 5 | log | 2 Curious Yearling, 1 Territorial Matriarch | Marrowrend, Vampiric Blood, Death's Advance, Blood Boil, Heart Strike, Death Strike | 128.1 | 0.00 | 412.3 | 9 |
| 5 | ours | 3 Thornclaw Gatherer | Death's Caress, Blood Boil x2 | 45.2 | 0.00 | 153.2 | 9 |
| 10 | log | 2 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Keen-Eyed Striker | Death and Decay, Death Grip, Blood Boil, Mind Freeze, Vampiric Strike, Concentrated Silvermoon Health Potion, Infliction of Sorrow | 58.4 | 0.00 | 223.3 | 12 |
| 10 | ours | 2 Curious Yearling, 2 Keen-Eyed Striker, 1 Thornclaw Gatherer | Heart Strike, Stoneform, Vampiric Blood, Death Strike, Anti-Magic Shell, Lichborne, Death Pact, Blood Boil, Liquid Luster, Voracious Heart of Ula'tek, Death Strike | 98.1 | 0.00 | 499.3 | 15 |
| 15 | log | 4 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Territorial Matriarch | Icebound Fortitude, Blood Boil, Death Strike, Liquid Luster, Lichborne, Voracious Heart of Ula'tek, Dancing Rune Weapon, Vampiric Strike, Infliction of Sorrow, Vampiric Strike, Infliction of Sorrow, Blood Boil | 526.8 | 0.00 | 3581.3 | 15 |
| 15 | ours | 3 Thornclaw Gatherer, 2 Territorial Matriarch, 1 Earthwhisper Tender | Dancing Rune Weapon, Dark Command, Mind Freeze, Death Grip, Blood Boil, Death's Caress, Vampiric Strike, Death and Decay, Death Strike | 509.7 | 0.00 | 2580.7 | 15 |
| 20 | log | 5 Earthwhisper Tender, 2 Thornclaw Gatherer, 1 Keen-Eyed Striker | Death Strike, Vampiric Strike, Infliction of Sorrow, Vampiric Strike, Infliction of Sorrow, Vampiric Strike, Infliction of Sorrow, Death and Decay, Death Strike | 865.5 | 0.00 | 4794.7 | 15 |
| 20 | ours | 3 Earthwhisper Tender, 3 Keen-Eyed Striker | Vampiric Strike x2, Death Strike, Vampiric Strike x2, Death Strike | 1173.3 | 0.00 | 5089.8 | 15 |
| 25 | log | 7 Earthwhisper Tender, 2 Thornclaw Gatherer, 1 Keen-Eyed Striker | Vampiric Strike, Infliction of Sorrow, Vampiric Strike, Infliction of Sorrow, Death Strike x2, Raise Dead, Vampiric Strike, Infliction of Sorrow, Vampiric Strike, Infliction of Sorrow, Death Grip | 2339.8 | 0.00 | 10.3k | 15 |
| 25 | ours | 7 Keen-Eyed Striker | Raise Dead, Vampiric Strike x2, Death Strike, Blood Boil, Vampiric Strike, Heart Strike, Marrowrend | 3009.1 | 0.00 | 7742.7 | 15 |
| 30 | log | 7 Earthwhisper Tender | Heart Strike, Death Strike, Mind Freeze, Heart Strike, Death Strike, Heart Strike x2, Vampiric Blood, Death and Decay | 742.5 | 0.00 | 6250.1 | 14 |
| 30 | ours | 5 Keen-Eyed Striker | Mind Freeze, Death Strike, Death and Decay, Heart Strike x2, Death Strike, Heart Strike | 1780.5 | 0.00 | 2946.8 | 13 |
| 35 | log | 7 Earthwhisper Tender, 2 Keen-Eyed Striker | Death Strike, Vampiric Strike, Infliction of Sorrow, Heart Strike, Death Strike x2, Marrowrend, Vampiric Strike, Infliction of Sorrow | 1265.9 | 0.00 | 4911.9 | 13 |
| 35 | ours | 7 Keen-Eyed Striker | Death Strike, Heart Strike, Death Strike, Vampiric Blood, Marrowrend, Blood Boil, Vampiric Strike, Death Strike | 2995.8 | 0.00 | 5109.1 | 13 |
| 40 | log | 6 Earthwhisper Tender, 1 Thornclaw Gatherer | Death's Advance, Death Strike, Heart Strike x2, Death Strike, Vampiric Strike, Infliction of Sorrow, Death Strike | 994.4 | 0.00 | 5048.6 | 13 |
| 40 | ours | 5 Territorial Matriarch, 1 Keen-Eyed Striker | Vampiric Strike, Blood Boil, Heart Strike, Death Strike, Vampiric Strike, Mind Freeze, Death Strike, Death and Decay | 1745.8 | 0.00 | 4121.8 | 13 |

### DeathKnight-Blood: abilities until Keen-Eyed Striker is dead in the log

| ability | casts log | ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 10.9k | 16.4k | 0 | 0 | 48.8k | 43.2k | - | - | - | - | 137.7 |
| Death Strike | 26 | 25.0 | 1872.5 | 2028.9 | 0.00 | 0.00 | 10.4k | 7836.5 | 139 | 137.0 | 88.4 | 72.0 | 2415.9 |
| Auto Attack | 0 | 0.00 | 167.4 | 678.9 | 0.00 | 0.00 | 1794.9 | 811.4 | 192 | 182.0 | 10.2 | 8.19 | 472.0 |
| Blood Plague | 0 | 0.00 | 1564.4 | 1367.8 | 0.00 | 0.00 | 4821.7 | 4633.2 | 1284 | 1151.0 | 4.97 | 5.21 | 385.2 |
| Infliction of Sorrow | 17 | 0.00 | 360.3 | 546.0 | 0.00 | 0.00 | 1165.5 | 714.7 | 83 | 72.0 | 18.4 | 17.5 | 265.2 |
| Venomfang Burst | 0 | 0.00 | 113.0 | 74.0 | 0.00 | 0.00 | 403.7 | 329.5 | 182 | 129.0 | 2.84 | 3.13 | 113.3 |
| Death and Decay | 6 | 5.00 | 415.9 | 376.4 | 0.00 | 0.00 | 1350.0 | 1320.8 | 753 | 759.0 | 2.35 | 2.24 | 68.7 |
| Blood Draw | 0 | 0.00 | 33.8 | 15.3 | 0.00 | 0.00 | 73.3 | 62.1 | 11 | 8.00 | 9.73 | 9.67 | 29.7 |
| Venomfang | 0 | 0.00 | 12.2 | 21.2 | 0.00 | 0.00 | 83.1 | 52.8 | 88 | 71.0 | 1.08 | 1.04 | 21.2 |
| Rune of Unleashed Fire | 0 | 0.00 | 23.0 | 11.5 | 0.00 | 0.00 | 56.7 | 51.4 | 14 | 11.0 | 5.69 | 5.72 | 16.8 |
| Marrowrend | 3 | 3.00 | 0.00 | 41.5 | 0.00 | 0.00 | 81.8 | 25.4 | 4 | 4.00 | 20.5 | 16.7 | 15.0 |
| Rune of Lingering | 0 | 0.00 | 10.2 | 6.01 | 0.00 | 0.00 | 28.8 | 25.6 | 106 | 86.0 | 0.37 | 0.37 | 7.29 |
| Gnaw | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.06 | 0.00 | 1 | 0.00 | 0.06 | - | 0.06 |
| Claw | 0 | 0.00 | 6.16 | 40.2 | 0.00 | 0.00 | 36.7 | 2.67 | 24 | 29.0 | 1.79 | 1.48 | 0.03 |
| Vampiric Blood | 3 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Death's Advance | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Death Grip | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Concentrated Silvermoon Health Potion | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Raise Dead | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Anti-Magic Shell | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Icebound Fortitude | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Mind Freeze | 2 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Dancing Rune Weapon | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Lichborne | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Death's Caress | 1 | 2.00 | 2.61 | 0.00 | 0.00 | 0.00 | 0.00 | 10.7 | 1 | 5.00 | 2.61 | 2.14 | -8.07 |
| Devour Morsel | 0 | 0.00 | 0.00 | 103.8 | 0.00 | 0.00 | 205.2 | 111.2 | 14 | 14.0 | 14.7 | 15.4 | -9.87 |
| Heart Strike | 19 | 21.0 | 281.2 | 3219.6 | 0.00 | 0.00 | 6547.1 | 3718.1 | 178 | 189.0 | 38.4 | 36.7 | -109.4 |
| Acidbrood Scourge | 0 | 0.00 | 120.7 | 181.3 | 0.00 | 0.00 | 363.4 | 566.3 | 80 | 122.0 | 6.05 | 6.13 | -263.5 |
| Bloody Demise | 0 | 0.00 | 394.3 | 549.0 | 0.00 | 0.00 | 1182.3 | 1310.2 | 24 | 25.0 | 65.7 | 74.4 | -282.6 |
| The Blood is Life | 0 | 0.00 | 927.9 | 1014.5 | 0.00 | 0.00 | 3794.8 | 4054.8 | 15 | 15.0 | 314.8 | 338.0 | -346.7 |
| Void Eruption | 0 | 0.00 | 105.5 | 175.3 | 0.00 | 0.00 | 343.9 | 660.0 | 90 | 154.0 | 4.99 | 5.42 | -385.8 |
| Corrupted Blood | 0 | 0.00 | 203.2 | 289.4 | 0.00 | 0.00 | 1230.4 | 1604.0 | 43 | 42.0 | 33.3 | 45.1 | -459.9 |
| Blood Boil | 7 | 10.0 | 3013.4 | 3138.9 | 0.00 | 0.00 | 9842.1 | 10.3k | 516 | 525.0 | 24.9 | 25.5 | -536.4 |
| Vampiric Strike | 17 | 15.0 | 1272.8 | 2490.5 | 0.00 | 0.00 | 4967.9 | 5020.5 | 269 | 304.0 | 23.2 | 24.7 | -1270.3 |

### Paladin-Holy: casts and damage every 5 s

| s | side | aimed at | casts | Keen-Eyed Striker k | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Crusader Aura | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -5 | log |  | Devotion Aura | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  | Holy Shock x2 | 0.00 | 0.00 | 0.00 | 0 |
| 0 | log |  | Holy Shock x2 | 0.00 | 0.00 | 0.00 | 0 |
| 0 | ours |  | Holy Shock, Flash of Light x2, Word of Glory | 0.00 | 0.00 | 0.00 | 0 |
| 5 | log |  | Holy Light, Flash of Light | 0.00 | 0.00 | 0.00 | 0 |
| 5 | ours |  | Holy Shock | 0.00 | 0.00 | 0.00 | 0 |
| 10 | log |  | Divine Steed, Soulcoiler Ritual Vessel, Word of Glory, Flash of Light | 0.00 | 0.00 | 0.00 | 0 |
| 10 | ours |  | Stoneform, Holy Shock, Soulcoiler Ritual Vessel, Blessing of Protection | 1.65 | 0.00 | 0.00 | 1 |
| 15 | log | 2 Earthwhisper Tender | Judgment, Holy Shock, Divine Steed, Shield of the Righteous, Avenging Wrath, Light's Potential, Shield of the Righteous, Holy Light | 146.2 | 0.00 | 1225.4 | 15 |
| 15 | ours | 3 Territorial Matriarch | Aura Mastery, Avenging Wrath, Light's Potential, Divine Protection, Holy Light, Shield of the Righteous, Holy Bulwark, Shield of the Righteous x2 | 1071.0 | 0.00 | 3337.3 | 15 |
| 20 | log | 1 Earthwhisper Tender | Shield of the Righteous, Hammer of Wrath, Flash of Light, Shield of the Righteous x2, Word of Glory | 826.0 | 0.00 | 3494.5 | 15 |
| 20 | ours | 5 Territorial Matriarch | Shield of the Righteous, Hammer of Wrath, Holy Light, Shield of the Righteous x2, Holy Shock | 1094.8 | 0.00 | 4250.4 | 15 |
| 25 | log | 1 Earthwhisper Tender | Holy Light, Hammer of Wrath, Shield of the Righteous, Sacred Weapon, Shield of the Righteous x2 | 824.9 | 0.00 | 3190.9 | 15 |
| 25 | ours | 5 Territorial Matriarch | Hammer of Wrath, Shield of the Righteous x4 | 154.5 | 0.00 | 728.4 | 15 |
| 30 | log | 1 Earthwhisper Tender | Hammer of Wrath, Shield of the Righteous, Holy Bulwark, Shield of the Righteous x2 | 764.5 | 0.00 | 3089.0 | 14 |
| 30 | ours | 5 Territorial Matriarch | Shield of the Righteous x5, Word of Glory | 110.3 | 0.00 | 411.3 | 13 |
| 35 | log | 3 Earthwhisper Tender | Hammer of Wrath, Shield of the Righteous x2, Holy Shock, Judgment, Flash of Light | 463.4 | 0.00 | 2018.4 | 13 |
| 35 | ours | 4 Territorial Matriarch | Sacred Weapon, Shield of the Righteous, Blessing of Sacrifice, Flash of Light, Judgment, Holy Shock x2 | 256.2 | 0.00 | 1125.9 | 13 |
| 40 | log | 1 Earthwhisper Tender | Shield of the Righteous, Lay on Hands, Holy Shock x2, Judgment, Word of Glory | 292.5 | 0.00 | 843.4 | 13 |
| 40 | ours | 4 Territorial Matriarch | Word of Glory, Judgment, Shield of the Righteous x2, Holy Shock | 508.2 | 0.00 | 1653.6 | 13 |

### Paladin-Holy: abilities until Keen-Eyed Striker is dead in the log

| ability | casts log | ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 5390.0 | 4028.8 | 0 | 0 | 17.7k | 14.7k | - | - | - | - | 4332.8 |
| Forge's Reckoning | 0 | 0.00 | 1293.9 | 753.7 | 0.00 | 0.00 | 5085.0 | 2908.6 | 151 | 86.0 | 42.2 | 42.6 | 2716.6 |
| Consecration | 0 | 0.00 | 705.7 | 491.1 | 0.00 | 0.00 | 2286.6 | 1599.8 | 2939 | 2206.0 | 1.02 | 0.95 | 901.4 |
| Shield of the Righteous | 22 | 23.0 | 1610.8 | 1616.4 | 0.00 | 0.00 | 5569.9 | 4771.9 | 188 | 168.0 | 38.2 | 38.0 | 792.4 |
| Divine Guidance | 0 | 0.00 | 281.5 | 103.3 | 0.00 | 0.00 | 704.1 | 390.3 | 137 | 127.0 | 7.19 | 3.89 | 492.0 |
| Lesser Weapon | 0 | 0.00 | 158.2 | 29.6 | 0.00 | 0.00 | 550.4 | 360.1 | 36 | 21.0 | 19.7 | 18.6 | 318.9 |
| Shining Righteousness | 0 | 0.00 | 221.3 | 109.9 | 0.00 | 0.00 | 594.0 | 445.1 | 16 | 14.0 | 51.0 | 39.6 | 260.3 |
| Hammer of Wrath | 4 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 520.0 | 360.5 | 4 | 2.00 | 130.0 | 180.2 | 159.5 |
| Judgment | 9 | 8.00 | 313.9 | 30.4 | 0.00 | 0.00 | 244.7 | 452.6 | 9 | 8.00 | 62.1 | 60.4 | 75.6 |
| Rune of Lingering | 0 | 0.00 | 5.74 | 0.00 | 0.00 | 0.00 | 5.73 | 6.80 | 32 | 19.0 | 0.36 | 0.36 | 4.66 |
| Rune of Unleashed Fire | 0 | 0.00 | 11.5 | 5.71 | 0.00 | 0.00 | 11.5 | 17.2 | 4 | 4.00 | 5.73 | 5.72 | 0.01 |
| Light's Potential | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Flash of Light | 9 | 9.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Lay on Hands | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Protection | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Holy Light | 4 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soulcoiler Ritual Vessel | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Steed | 3 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avenging Wrath | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Holy Bulwark | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Word of Glory | 5 | 9.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Auto Attack | 0 | 0.00 | 22.7 | 24.6 | 0.00 | 0.00 | 26.8 | 39.5 | 20 | 28.0 | 2.47 | 2.29 | -14.6 |
| Holy Shock | 11 | 12.0 | 65.2 | 22.1 | 0.00 | 0.00 | 74.2 | 247.0 | 6 | 8.00 | 23.2 | 33.6 | -129.7 |
| Sacred Weapon | 2 | 2.00 | 699.5 | 841.9 | 0.00 | 0.00 | 2007.0 | 3109.0 | 224 | 349.0 | 12.1 | 11.3 | -1244.3 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Keen-Eyed Striker k | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Keen-Eyed Striker | Sap | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -5 | log |  | Shadow Dance | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  |  | 0.00 | 0.00 | 0.00 | 0 |
| 0 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| 0 | ours |  |  | 0.00 | 0.00 | 0.00 | 0 |
| 5 | log | 1 Warding Incense | Burn Incense, Stealth, Sprint, Tricks of the Trade | 0.00 | 0.00 | 0.00 | 0 |
| 5 | ours |  |  | 0.00 | 0.00 | 0.00 | 0 |
| 10 | log | 1 Keen-Eyed Striker | Shadowstrike, Slice and Dice, Shuriken Storm x2 | 200.4 | 0.00 | 103.2 | 6 |
| 10 | ours |  |  | 0.00 | 0.00 | 0.00 | 0 |
| 15 | log | 1 Thornclaw Gatherer | Feint, Shuriken Storm x2, Goremaw's Bite | 40.1 | 0.00 | 332.7 | 15 |
| 15 | ours | 3 Territorial Matriarch, 1 Thornclaw Gatherer | Shuriken Toss, Tricks of the Trade, Slice and Dice, Goremaw's Bite, Liquid Luster, Shuriken Storm, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Shuriken Storm | 125.0 | 0.00 | 574.8 | 15 |
| 20 | log | 1 Earthwhisper Tender, 1 Thornclaw Gatherer | Kick, Potion of Recklessness, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Shadowstep, Secret Technique x2, Shuriken Storm x2 | 884.6 | 0.00 | 4606.4 | 15 |
| 20 | ours | 2 Thornclaw Gatherer, 2 Territorial Matriarch | Kick, Shuriken Storm, Secret Technique, Shuriken Storm, Feint, Coup de Grace | 4187.4 | 0.00 | 16.0k | 15 |
| 25 | log | 1 Thornclaw Gatherer | Secret Technique, Black Powder, Feint, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Coup de Grace | 2983.9 | 0.00 | 15.5k | 15 |
| 25 | ours | 2 Territorial Matriarch, 2 Thornclaw Gatherer, 1 Keen-Eyed Striker | Shuriken Storm, Black Powder, Shiv, Shadow Dance, Black Powder, Shuriken Storm | 2882.0 | 0.00 | 9245.4 | 15 |
| 30 | log |  | Shuriken Storm x2, Shadow Dance, Black Powder, Feint, Shuriken Storm x2, Black Powder | 3832.5 | 0.00 | 15.3k | 14 |
| 30 | ours | 3 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Keen-Eyed Striker | Black Powder, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 3250.6 | 0.00 | 10.7k | 13 |
| 35 | log | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Shuriken Storm x2, Black Powder, Shuriken Storm x2, Secret Technique, Kick, Secret Technique, Shuriken Storm x2 | 3601.0 | 0.00 | 13.5k | 13 |
| 35 | ours | 4 Earthwhisper Tender, 1 Thornclaw Gatherer | Shuriken Storm, Kick, Secret Technique, Shuriken Storm, Black Powder, Stoneform, Black Powder | 2469.5 | 0.00 | 9686.7 | 13 |
| 40 | log |  | Black Powder x2, Cloak of Shadows, Shuriken Storm x2, Shadowstep, Black Powder x2 | 1248.9 | 0.00 | 4308.3 | 13 |
| 40 | ours | 4 Earthwhisper Tender, 1 Thornclaw Gatherer | Shuriken Storm, Coup de Grace, Black Powder, Shuriken Storm, Black Powder | 853.6 | 0.00 | 3665.5 | 13 |

### Rogue-Subtlety: abilities until Keen-Eyed Striker is dead in the log

| ability | casts log | ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 21.5k | 20.0k | 0 | 0 | 77.3k | 77.1k | - | - | - | - | 1727.7 |
| Black Powder | 21 | 18.0 | 3229.1 | 2263.4 | 0.00 | 0.00 | 9813.2 | 8500.4 | 235 | 214.0 | 55.5 | 50.3 | 2278.5 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 1367.2 | 980.8 | 0.00 | 0.00 | 4454.6 | 3193.3 | 234 | 213.0 | 24.9 | 19.6 | 1647.7 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 1853.0 | 1675.2 | 0.00 | 0.00 | 7138.9 | 5921.1 | 150 | 156.0 | 59.9 | 48.7 | 1395.5 |
| Nimble Flurry | 0 | 0.00 | 4560.7 | 3319.8 | 0.00 | 0.00 | 10.5k | 11.0k | 1714 | 1799.0 | 8.80 | 7.99 | 715.2 |
| Secret Technique | 9 | 4.00 | 3196.4 | 2604.4 | 0.00 | 0.00 | 11.6k | 11.6k | 146 | 159.0 | 101.2 | 89.6 | 528.7 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 941.8 | 512.5 | 3 | 4.00 | 313.9 | 128.1 | 429.3 |
| Shadow Blades | 1 | 1.00 | 1135.5 | 1232.8 | 0.00 | 0.00 | 5008.0 | 4689.7 | 576 | 478.0 | 10.7 | 12.4 | 221.0 |
| Devour Morsel | 0 | 0.00 | 13.8 | 0.00 | 0.00 | 0.00 | 336.7 | 203.5 | 14 | 9.00 | 25.0 | 22.6 | 147.0 |
| Shadowstrike | 1 | 0.00 | 63.8 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 63.8 | - | 63.8 |
| Backstab | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 31.3 | 0.00 | 1 | 0.00 | 31.3 | - | 31.3 |
| Auto Attack | 0 | 0.00 | 0.00 | 120.1 | 0.00 | 0.00 | 1147.8 | 1003.8 | 246 | 218.0 | 4.67 | 5.16 | 23.9 |
| Shiv | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 7.87 | 5.33 | 1 | 1.00 | 7.87 | 5.33 | 2.53 |
| Instant Poison | 0 | 0.00 | 58.0 | 60.8 | 0.00 | 0.00 | 270.8 | 267.3 | 325 | 341.0 | 1.01 | 0.96 | 0.66 |
| Burn Incense | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Cloak of Shadows | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 2 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Slice and Dice | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadowstep | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Feint | 4 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Tricks of the Trade | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 4 | 4.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stealth | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 3 | 4.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sprint | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shuriken Toss | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.79 | 0 | 1.00 | - | 0.79 | -0.79 |
| Rune of Unleashed Fire | 0 | 0.00 | 2.88 | 2.85 | 0.00 | 0.00 | 8.63 | 20.1 | 4 | 8.00 | 2.88 | 2.86 | -11.4 |
| Goremaw's Bite (Shadow Clone) | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 28.3 | 0 | 1.00 | - | 28.3 | -28.3 |
| Acidbrood Scourge | 0 | 0.00 | 127.8 | 108.3 | 0.00 | 0.00 | 388.3 | 437.9 | 52 | 54.0 | 9.93 | 10.1 | -30.1 |
| Rune of Lingering | 0 | 0.00 | 2.88 | 5.71 | 0.00 | 0.00 | 6.49 | 40.1 | 26 | 64.0 | 0.36 | 0.72 | -36.5 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1305.9 | 1352.2 | 18 | 24.0 | 72.5 | 56.3 | -46.3 |
| Breath of Corruption | 0 | 0.00 | 54.5 | 0.00 | 0.00 | 0.00 | 112.0 | 228.4 | 7 | 6.00 | 23.8 | 38.1 | -62.0 |
| Unseen Blade | 0 | 0.00 | 76.7 | 104.4 | 0.00 | 0.00 | 921.8 | 969.2 | 20 | 21.0 | 49.9 | 51.1 | -75.2 |
| Void Eruption | 0 | 0.00 | 105.8 | 129.4 | 0.00 | 0.00 | 365.4 | 418.6 | 68 | 77.0 | 6.93 | 7.12 | -76.8 |
| Goremaw's Bite | 2 | 2.00 | 131.8 | 198.0 | 0.00 | 0.00 | 773.6 | 798.1 | 58 | 56.0 | 15.6 | 17.8 | -90.6 |
| Lashe Macabre | 0 | 0.00 | 242.8 | 0.00 | 0.00 | 0.00 | 1048.8 | 1413.6 | 21 | 24.0 | 61.5 | 58.9 | -121.9 |
| Lingering Shadow | 0 | 0.00 | 1397.4 | 1475.8 | 0.00 | 0.00 | 4840.8 | 5462.1 | 686 | 746.0 | 9.09 | 9.30 | -699.7 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 369.8 | 1470.8 | 0.00 | 0.00 | 4459.4 | 4113.5 | 64 | 823.0 | 75.5 | 6.79 | -755.1 |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1903.4 | 2288.0 | 0.00 | 0.00 | 6696.8 | 7433.7 | 33 | 52.0 | 260.6 | 187.0 | -1121.5 |
| Shuriken Storm | 42 | 27.0 | 1588.7 | 1982.7 | 0.00 | 0.00 | 5159.2 | 7366.4 | 240 | 339.0 | 28.1 | 27.6 | -2601.2 |

### Shaman-Elemental: casts and damage every 5 s

| s | side | aimed at | casts | Keen-Eyed Striker k | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  | Spiritwalker's Grace | 0.00 | 0.00 | 0.00 | 0 |
| -5 | log |  | Gather Berries | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours | 2 Thornclaw Gatherer | Voltaic Blaze, Lava Burst, Chain Lightning | 0.00 | 0.00 | 518.5 | 2 |
| 0 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| 0 | ours | 2 Thornclaw Gatherer | Lava Burst, Chain Lightning, Lava Burst, Chain Lightning | 0.00 | 0.00 | 562.4 | 2 |
| 5 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| 5 | ours | 2 Keen-Eyed Striker | Voltaic Blaze, Elemental Blast, Lava Burst | 429.9 | 0.00 | 771.2 | 4 |
| 10 | log | 1 Keen-Eyed Striker | Chain Lightning | 24.3 | 0.00 | 140.5 | 8 |
| 10 | ours | 2 Keen-Eyed Striker | Chain Lightning, Lava Burst, Wind Shear, Capacitor Totem, Heroism, Earthquake | 216.2 | 0.00 | 520.8 | 12 |
| 15 | log | 5 Earthwhisper Tender | Voltaic Blaze, Wind Shear, Heroism, Stormkeeper, Ascendance, Ancestral Swiftness, Light's Potential, Lava Burst, Earthquake | 771.5 | 0.00 | 4177.2 | 15 |
| 15 | ours | 4 Territorial Matriarch | Stormkeeper, Ascendance, Ancestral Swiftness, Light's Potential, Voltaic Blaze, Chain Lightning, Earthquake | 2112.8 | 0.00 | 6202.9 | 15 |
| 20 | log | 5 Thornclaw Gatherer, 1 Earthwhisper Tender | Earthquake, Chain Lightning x2, Earthquake, Voltaic Blaze, Lava Burst | 1793.5 | 0.00 | 9764.1 | 15 |
| 20 | ours | 5 Territorial Matriarch | Earthquake, Chain Lightning, Earthquake, Lava Burst, Earthquake x2 | 3047.2 | 0.00 | 10.8k | 15 |
| 25 | log | 6 Thornclaw Gatherer, 1 Earthwhisper Tender | Earthquake, Chain Lightning, Spiritwalker's Grace, Chain Lightning x2, Earthquake x2, Wind Shear | 1555.4 | 0.00 | 11.2k | 15 |
| 25 | ours | 3 Earthwhisper Tender, 2 Territorial Matriarch | Voltaic Blaze, Lava Burst, Earthquake, Chain Lightning x2, Earthquake | 2940.4 | 0.00 | 10.3k | 15 |
| 30 | log | 6 Thornclaw Gatherer | Chain Lightning, Voltaic Blaze, Lava Burst, Earthquake, Astral Shift, Chain Lightning, Earthquake | 2368.3 | 0.00 | 8634.5 | 14 |
| 30 | ours | 5 Earthwhisper Tender | Wind Shear, Chain Lightning x2, Earthquake, Voltaic Blaze, Earthquake | 1718.7 | 0.00 | 6479.6 | 13 |
| 35 | log | 5 Thornclaw Gatherer | Chain Lightning, Earthquake x2, Voltaic Blaze, Lava Burst | 1788.7 | 0.00 | 5845.8 | 13 |
| 35 | ours | 3 Earthwhisper Tender | Lava Burst, Earthquake, Astral Shift, Stoneform, Chain Lightning, Earthquake, Lava Burst | 1728.9 | 0.00 | 5903.8 | 13 |
| 40 | log | 5 Thornclaw Gatherer | Earthquake, Chain Lightning x3, Earthquake | 1738.4 | 0.00 | 6069.0 | 13 |
| 40 | ours | 5 Earthwhisper Tender | Chain Lightning, Voltaic Blaze, Earthquake, Lava Burst, Chain Lightning x2 | 728.4 | 0.00 | 6133.4 | 13 |

### Shaman-Elemental: abilities until Keen-Eyed Striker is dead in the log

| ability | casts log | ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 19.0k | 20.1k | 0 | 0 | 67.1k | 68.5k | - | - | - | - | -2467.5 |
| Chain Lightning | 20 | 22.0 | 691.1 | 2389.8 | 0.00 | 0.00 | 13.1k | 8245.1 | 395 | 298.0 | 34.9 | 35.7 | 3156.8 |
| Lava Burst | 8 | 12.0 | 3032.1 | 1411.6 | 0.00 | 0.00 | 6366.2 | 5171.2 | 163 | 104.0 | 57.7 | 63.3 | 2815.4 |
| Lava Burst Overload | 0 | 0.00 | 782.6 | 573.0 | 0.00 | 0.00 | 2374.7 | 2334.0 | 79 | 82.0 | 40.0 | 35.5 | 250.3 |
| Fire Blast | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 908.1 | 753.5 | 10 | 10.0 | 90.8 | 75.4 | 154.6 |
| Stormfury | 0 | 0.00 | 893.7 | 822.5 | 0.00 | 0.00 | 2915.9 | 2852.1 | 104 | 103.0 | 36.6 | 35.7 | 135.0 |
| Immolate | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 202.9 | 115.3 | 27 | 15.0 | 7.51 | 7.69 | 87.6 |
| Meteor | 0 | 0.00 | 74.0 | 151.6 | 0.00 | 0.00 | 760.7 | 603.3 | 8 | 8.00 | 104.3 | 94.4 | 79.7 |
| Flame Shock | 0 | 0.00 | 907.8 | 562.4 | 0.00 | 0.00 | 1623.3 | 1919.1 | 405 | 422.0 | 6.25 | 5.88 | 49.6 |
| Call Lightning | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 85.3 | 59.9 | 2 | 2.00 | 42.7 | 30.0 | 25.4 |
| Wind Gust | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 175.0 | 157.4 | 7 | 7.00 | 25.0 | 22.5 | 17.6 |
| Light's Potential | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ancestral Swiftness | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ascendance | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Astral Shift | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wind Shear | 2 | 4.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Capacitor Totem | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spiritwalker's Grace | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormkeeper | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Flametongue Attack | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.29 | 0 | 1.00 | - | 0.29 | -0.29 |
| Auto Attack | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 9.76 | 0 | 15.0 | - | 0.65 | -9.76 |
| Rune of Unleashed Fire | 0 | 0.00 | 2.88 | 2.88 | 0.00 | 0.00 | 20.1 | 31.5 | 8 | 12.0 | 2.88 | 2.86 | -11.3 |
| Rune of Lingering | 0 | 0.00 | 2.88 | 5.76 | 0.00 | 0.00 | 18.0 | 47.7 | 58 | 75.0 | 0.36 | 0.71 | -32.6 |
| Elemental Blast | 0 | 1.00 | 0.00 | 136.8 | 0.00 | 0.00 | 250.3 | 176.3 | 10 | 8.00 | 25.0 | 39.1 | -62.9 |
| Acidbrood Scourge | 0 | 0.00 | 132.8 | 159.2 | 0.00 | 0.00 | 415.8 | 493.9 | 66 | 76.0 | 8.31 | 8.59 | -104.6 |
| Voltaic Blaze | 8 | 9.00 | 1443.7 | 950.5 | 0.00 | 0.00 | 2446.4 | 3199.1 | 48 | 51.0 | 81.0 | 81.4 | -259.5 |
| Void Eruption | 0 | 0.00 | 57.2 | 179.9 | 0.00 | 0.00 | 321.0 | 714.0 | 52 | 137.0 | 7.27 | 6.52 | -515.6 |
| Chain Lightning Overload | 0 | 0.00 | 395.3 | 1654.8 | 0.00 | 0.00 | 3891.8 | 4041.4 | 275 | 341.0 | 15.6 | 16.7 | -1409.1 |
| Earthquake | 22 | 21.0 | 8689.6 | 8517.3 | 0.00 | 0.00 | 25.3k | 28.4k | 1433 | 1599.0 | 23.7 | 23.1 | -2945.2 |
| Earthquake Overload | 0 | 0.00 | 1936.2 | 2588.1 | 0.00 | 0.00 | 5983.5 | 9220.3 | 1858 | 2653.0 | 4.26 | 4.45 | -3888.6 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Keen-Eyed Striker k | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  | Sweeping Strikes | 0.00 | 0.00 | 0.00 | 0 |
| -5 | log | 5 Thornclaw Gatherer | Charge x2, Slam, Overpower, Cleave, Heroic Strike | 0.00 | 0.00 | 683.0 | 2 |
| -5 | ours | 4 Thornclaw Gatherer | Cleave, Execute, Mortal Strike, Overpower | 0.00 | 0.00 | 541.0 | 2 |
| 0 | log | 2 Thornclaw Gatherer | Overpower, Sweeping Strikes, Slam | 0.00 | 0.00 | 429.8 | 2 |
| 0 | ours | 4 Thornclaw Gatherer | Overpower, Cleave, Heroic Strike, Mortal Strike | 0.00 | 0.00 | 786.8 | 2 |
| 5 | log | 4 Thornclaw Gatherer | Charge x2, Heroic Strike, Cleave, Execute | 2.39 | 0.00 | 758.9 | 4 |
| 5 | ours |  |  | 10.2 | 0.00 | 92.6 | 6 |
| 10 | log | 1 Earthwhisper Tender | Liquid Luster, Charge | 0.00 | 0.00 | 332.8 | 3 |
| 10 | ours | 2 Keen-Eyed Striker | Die by the Sword, Spell Reflection, Battle Stance, Charge, Cleave, Liquid Luster | 113.0 | 0.00 | 150.6 | 9 |
| 15 | log | 3 Earthwhisper Tender | Battle Stance, Charge, Overpower x2, Cleave | 198.5 | 0.00 | 2951.7 | 15 |
| 15 | ours | 2 Earthwhisper Tender, 1 Territorial Matriarch | Execute, Cleave, Colossus Smash, Avatar, Bladestorm | 385.4 | 0.00 | 1646.2 | 15 |
| 20 | log | 6 Earthwhisper Tender | Colossus Smash, Avatar, Bladestorm, Pummel, Mortal Strike x5 | 1617.9 | 0.00 | 7628.3 | 15 |
| 20 | ours | 2 Earthwhisper Tender, 1 Territorial Matriarch | Execute, Pummel, Cleave, Execute | 1339.6 | 0.00 | 7653.2 | 15 |
| 25 | log | 5 Earthwhisper Tender | Execute, Cleave, Execute, Overpower, Cleave, Die by the Sword, Overpower, Execute | 2162.8 | 0.00 | 11.4k | 15 |
| 25 | ours | 1 Territorial Matriarch, 1 Keen-Eyed Striker, 1 Earthwhisper Tender | Execute, Cleave, Sweeping Strikes, Cleave | 907.7 | 0.00 | 2886.8 | 15 |
| 30 | log | 3 Earthwhisper Tender | Cleave, Overpower x2, Cleave, Execute, Sweeping Strikes | 1437.6 | 0.00 | 7948.4 | 13 |
| 30 | ours | 2 Earthwhisper Tender, 1 Territorial Matriarch | Cleave x2, Execute | 1221.2 | 0.00 | 3889.5 | 13 |
| 35 | log | 7 Earthwhisper Tender | Bladestorm, Pummel, Mortal Strike x5, Cleave, Execute | 1752.0 | 0.00 | 6572.0 | 13 |
| 35 | ours | 2 Earthwhisper Tender | Bladestorm, Pummel, Execute | 1455.3 | 0.00 | 6044.0 | 13 |
| 40 | log | 2 Earthwhisper Tender, 2 Thornclaw Gatherer | Overpower, Execute, Heroic Leap, Cleave, Overpower x2 | 1126.4 | 0.00 | 4294.2 | 13 |
| 40 | ours | 7 Earthwhisper Tender | Cleave, Overpower x2, Mortal Strike, Cleave, Execute, Overpower | 1103.3 | 0.00 | 4902.2 | 13 |

### Warrior-Arms: abilities until Keen-Eyed Striker is dead in the log

| ability | casts log | ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 14.4k | 12.8k | 0 | 0 | 66.4k | 54.8k | - | - | - | - | 13.2k |
| Dreadnaught | 0 | 0.00 | 2381.1 | 869.4 | 0.00 | 0.00 | 6921.0 | 2594.7 | 266 | 131.0 | 35.0 | 26.4 | 5838.0 |
| Cleave | 18 | 18.0 | 2172.7 | 1576.8 | 0.00 | 0.00 | 7702.3 | 4916.5 | 194 | 185.0 | 50.9 | 35.1 | 3381.6 |
| Overpower | 15 | 9.00 | 83.5 | 226.4 | 0.00 | 0.00 | 4576.3 | 1670.7 | 30 | 18.0 | 155.3 | 105.4 | 2762.7 |
| Heroic Strike | 1 | 1.00 | 607.0 | 147.2 | 0.00 | 0.00 | 2586.9 | 1442.1 | 16 | 10.0 | 199.6 | 158.9 | 1604.5 |
| Execute | 15 | 14.0 | 119.6 | 333.6 | 0.00 | 0.00 | 4767.4 | 3815.7 | 29 | 28.0 | 168.5 | 148.2 | 737.8 |
| Concussive Slam | 0 | 0.00 | 781.1 | 498.6 | 0.00 | 0.00 | 2060.7 | 1619.0 | 176 | 174.0 | 16.1 | 12.2 | 724.3 |
| Mortal Strike | 17 | 4.00 | 0.00 | 176.1 | 0.00 | 0.00 | 2659.9 | 2082.8 | 18 | 22.0 | 147.8 | 102.7 | 401.1 |
| Void Eruption | 0 | 0.00 | 230.0 | 169.9 | 0.00 | 0.00 | 743.7 | 529.8 | 130 | 94.0 | 7.49 | 7.44 | 274.0 |
| Deep Wounds | 0 | 0.00 | 65.1 | 67.5 | 0.00 | 0.00 | 1563.6 | 1292.5 | 193 | 213.0 | 8.44 | 6.39 | 268.7 |
| Auto Attack | 0 | 0.00 | 0.00 | 18.2 | 0.00 | 0.00 | 1387.4 | 1132.3 | 44 | 36.0 | 31.5 | 32.0 | 236.8 |
| Acidbrood Scourge | 0 | 0.00 | 234.9 | 178.2 | 0.00 | 0.00 | 802.8 | 631.9 | 103 | 87.0 | 10.1 | 9.31 | 227.5 |
| Colossus Smash | 2 | 2.00 | 164.9 | 94.0 | 0.00 | 0.00 | 409.1 | 281.4 | 26 | 14.0 | 22.1 | 26.8 | 198.7 |
| Rend | 0 | 0.00 | 590.5 | 578.7 | 0.00 | 0.00 | 2151.4 | 2017.8 | 386 | 415.0 | 7.10 | 6.26 | 145.4 |
| Slam | 2 | 0.00 | 71.4 | 106.0 | 0.00 | 0.00 | 1612.3 | 1433.4 | 20 | 18.0 | 84.2 | 85.5 | 144.3 |
| Bladestorm | 3 | 4.00 | 3660.2 | 3209.7 | 0.00 | 0.00 | 11.9k | 12.2k | 389 | 456.0 | 40.0 | 33.8 | 140.7 |
| Heroic Leap | 1 | 0.00 | 10.2 | 0.00 | 0.00 | 0.00 | 25.7 | 0.00 | 13 | 0.00 | 2.76 | - | 35.9 |
| Battle Stance | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 3 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 4 | 1.00 | 0.00 | 2.91 | 0.00 | 0.00 | 3.44 | 1.32 | 2 | 2.00 | 1.72 | 2.12 | -0.79 |
| Storm Bolt | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 2.27 | 0 | 1.00 | - | 2.27 | -2.27 |
| Impending Victory | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 3.03 | 0 | 1.00 | - | 3.03 | -3.03 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 5.70 | 0.00 | 0.00 | 11.5 | 22.3 | 32 | 79.0 | 0.36 | 0.35 | -16.6 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 11.4 | 0.00 | 0.00 | 22.9 | 47.9 | 4 | 11.0 | 5.73 | 5.39 | -36.3 |
| Slayer's Strike | 0 | 0.00 | 0.00 | 118.7 | 0.00 | 0.00 | 2607.8 | 2581.9 | 22 | 24.0 | 118.5 | 112.5 | -92.8 |
| Venomfang | 0 | 0.00 | 13.2 | 61.5 | 0.00 | 0.00 | 201.5 | 274.3 | 110 | 154.0 | 1.95 | 2.18 | -121.1 |
| Rotten Supplies | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 634.6 | 0 | 2.00 | - | 317.3 | -634.6 |
| Venomfang Burst | 0 | 0.00 | 248.1 | 390.3 | 0.00 | 0.00 | 847.2 | 1374.5 | 228 | 374.0 | 4.80 | 4.72 | -669.4 |
| Perfected Guillotine | 0 | 0.00 | 174.7 | 653.3 | 0.00 | 0.00 | 954.3 | 1400.5 | 8 | 20.0 | 141.1 | 102.7 | -924.8 |
| Reap the Storm | 0 | 0.00 | 2762.5 | 3302.1 | 0.00 | 0.00 | 9866.5 | 10.7k | 144 | 198.0 | 87.7 | 70.9 | -1411.1 |


