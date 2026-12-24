# mplus-compare: nMqTCFLx9XH31vG6#14 against w1

Command: `mplus-compare align --ref 26968381 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/bots-events.sqlite --party ac --on 241816 --watch 241816 --window 0-150 --span 45 --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --out /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/al/ac`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Keen-Eyed Striker (241816); damage and casts of the party from 0 to 150 s of the key, pets with their owner
- source: abilities: seconds 0 to 77, when the logged Keen-Eyed Striker took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Keen-Eyed Striker | log | 28.5 | 0.00 | 76.5 | 76.5 | 24.4k |
| Keen-Eyed Striker | log | 35.2 | 6.65 | 84.7 | 78.0 | 24.4k |
| Keen-Eyed Striker | log | 35.2 | 6.65 | 72.6 | 66.0 | 24.4k |
| Keen-Eyed Striker | w1 run 5 ac | 19.8 | 0.00 | 85.6 | 85.6 | 24.5k |
| Keen-Eyed Striker | w1 run 5 ac | 23.0 | 3.27 | 92.3 | 89.0 | 24.5k |
| Keen-Eyed Striker | w1 run 5 ac | 23.0 | 3.27 | 90.8 | 87.6 | 24.5k |

### members: damage until Keen-Eyed Striker is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Keen-Eyed Striker k | casts aimed | on Keen-Eyed Striker | aimed at |
|---|---|---|---|---|---|---|
| DeathKnight-Blood | log | 59.7k | 10.9k | 9 | 0.33 | Keen-Eyed Striker 33%, Curious Yearling 22%, Earthwhisper Tender 22% |
| DeathKnight-Blood | w1 run 5 ac | 44.0k | 9606.7 | 10 | 0.40 | Thornclaw Gatherer 60%, Keen-Eyed Striker 40% |
| Paladin-Holy | log | 23.1k | 5390.0 | 0 | 0.00 |  |
| Paladin-Holy | w1 run 5 ac | 20.5k | 4170.2 | 0 | 0.00 |  |
| Rogue-Subtlety | log | 98.8k | 21.5k | 2 | 0.50 | Warding Incense 50%, Keen-Eyed Striker 50% |
| Rogue-Subtlety | w1 run 5 ac | 55.8k | 11.2k | 0 | 0.00 |  |
| Shaman-Elemental | log | 86.2k | 19.0k | 1 | 1.00 | Keen-Eyed Striker 100% |
| Shaman-Elemental | w1 run 5 ac | 86.2k | 21.1k | 4 | 0.00 | Thornclaw Gatherer 75%, Earthwhisper Tender 25% |
| Warrior-Arms | log | 80.8k | 14.4k | 7 | 0.00 | Thornclaw Gatherer 86%, Earthwhisper Tender 14% |
| Warrior-Arms | w1 run 5 ac | 78.0k | 17.2k | 7 | 0.43 | Keen-Eyed Striker 43%, Territorial Matriarch 29%, Thornclaw Gatherer 14% |

### DeathKnight-Blood: casts and damage every 5 s

| s | side | aimed at | casts | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 2 Thornclaw Gatherer | Death's Caress, Death's Advance, Marrowrend | 0.00 | 64.1 | 2 |
| -10 | ours | 1 Thornclaw Gatherer | Blood Boil | 0.00 | 41.5 | 4 |
| -5 | log | 1 Thornclaw Gatherer | Blood Boil, Heart Strike | 0.00 | 77.8 | 3 |
| -5 | ours | 2 Thornclaw Gatherer | Heart Strike, Blood Boil | 0.00 | 68.1 | 3 |
| 0 | log | 2 Keen-Eyed Striker | Blood Boil, Death Strike, Death's Caress | 106.2 | 60.6 | 4 |
| 0 | ours | 2 Thornclaw Gatherer | Blood Boil, Icebound Fortitude, Heart Strike | 67.1 | 100.8 | 9 |
| 5 | log | 2 Curious Yearling, 1 Territorial Matriarch | Marrowrend, Vampiric Blood, Death's Advance, Blood Boil, Heart Strike, Death Strike | 128.1 | 412.3 | 9 |
| 5 | ours | 3 Thornclaw Gatherer | Death's Caress, Blood Boil x2 | 60.3 | 158.8 | 10 |
| 10 | log | 2 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Keen-Eyed Striker | Death and Decay, Death Grip, Blood Boil, Mind Freeze, Vampiric Strike, Concentrated Silvermoon Health Potion, Infliction of Sorrow | 58.4 | 223.3 | 12 |
| 10 | ours | 4 Keen-Eyed Striker, 1 Thornclaw Gatherer | Vampiric Blood, Marrowrend, Stoneform, Dark Command, Death Grip, Concentrated Silvermoon Health Potion, Anti-Magic Shell, Lichborne, Death Pact, Death and Decay, Liquid Luster, Voracious Heart of Ula'tek, Death Strike, Dancing Rune Weapon | 247.0 | 213.0 | 12 |
| 15 | log | 4 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Territorial Matriarch | Icebound Fortitude, Blood Boil, Death Strike, Liquid Luster, Lichborne, Voracious Heart of Ula'tek, Dancing Rune Weapon, Vampiric Strike, Infliction of Sorrow, Vampiric Strike, Infliction of Sorrow, Blood Boil | 526.8 | 3581.3 | 15 |
| 15 | ours | 3 Thornclaw Gatherer, 2 Keen-Eyed Striker | Blood Boil, Death's Caress, Death and Decay, Death Strike, Mind Freeze, Blood Boil | 363.8 | 1325.3 | 15 |
| 20 | log | 5 Earthwhisper Tender, 2 Thornclaw Gatherer, 1 Keen-Eyed Striker | Death Strike, Vampiric Strike, Infliction of Sorrow, Vampiric Strike, Infliction of Sorrow, Vampiric Strike, Infliction of Sorrow, Death and Decay, Death Strike | 865.5 | 4794.7 | 15 |
| 20 | ours | 6 Thornclaw Gatherer | Gorefiend's Grasp, Death Strike, Vampiric Strike x3, Raise Dead, Death Strike | 1250.1 | 4501.2 | 15 |
| 25 | log | 7 Earthwhisper Tender, 2 Thornclaw Gatherer, 1 Keen-Eyed Striker | Vampiric Strike, Infliction of Sorrow, Vampiric Strike, Infliction of Sorrow, Death Strike x2, Raise Dead, Vampiric Strike, Infliction of Sorrow, Vampiric Strike, Infliction of Sorrow, Death Grip | 2339.8 | 10.3k | 15 |
| 25 | ours | 5 Thornclaw Gatherer, 1 Curious Yearling | Vampiric Strike x2, Blood Boil, Vampiric Strike, Death Strike, Heart Strike | 687.1 | 3728.3 | 15 |
| 30 | log | 7 Earthwhisper Tender | Heart Strike, Death Strike, Mind Freeze, Heart Strike, Death Strike, Heart Strike x2, Vampiric Blood, Death and Decay | 742.5 | 6250.1 | 14 |
| 30 | ours | 5 Thornclaw Gatherer | Death Strike, Death and Decay, Mind Freeze, Heart Strike, Death Strike, Vampiric Strike, Death Strike | 523.5 | 2739.1 | 14 |
| 35 | log | 7 Earthwhisper Tender, 2 Keen-Eyed Striker | Death Strike, Vampiric Strike, Infliction of Sorrow, Heart Strike, Death Strike x2, Marrowrend, Vampiric Strike, Infliction of Sorrow | 1265.9 | 4911.9 | 13 |
| 35 | ours | 5 Thornclaw Gatherer, 2 Territorial Matriarch | Vampiric Strike, Heart Strike x2, Death Strike, Vampiric Strike, Heart Strike, Death Strike, Vampiric Blood | 285.3 | 2240.1 | 13 |
| 40 | log | 6 Earthwhisper Tender, 1 Thornclaw Gatherer | Death's Advance, Death Strike, Heart Strike x2, Death Strike, Vampiric Strike, Infliction of Sorrow, Death Strike | 994.4 | 5048.6 | 13 |
| 40 | ours | 5 Thornclaw Gatherer, 2 Territorial Matriarch | Marrowrend, Blood Boil, Death Strike, Heart Strike, Blood Boil, Death Strike, Heart Strike | 1043.3 | 3947.0 | 13 |

### DeathKnight-Blood: abilities until Keen-Eyed Striker is dead in the log

| ability | casts log | ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 10.9k | 9606.7 | 48.8k | 34.4k | - | - | - | - | 15.7k |
| Death Strike | 26 | 22.0 | 1872.5 | 781.8 | 10.4k | 6229.0 | 139 | 120.0 | 88.4 | 58.4 | 5270.5 |
| Blood Boil | 7 | 13.0 | 3013.4 | 1943.5 | 9842.1 | 6811.5 | 516 | 469.0 | 24.9 | 18.7 | 4100.5 |
| The Blood is Life | 0 | 0.00 | 927.9 | 477.4 | 3794.8 | 1755.0 | 15 | 14.0 | 314.8 | 159.5 | 2490.3 |
| Heart Strike | 19 | 15.0 | 281.2 | 2036.0 | 6547.1 | 3648.5 | 178 | 139.0 | 38.4 | 40.9 | 1143.7 |
| Vampiric Strike | 17 | 16.0 | 1272.8 | 1202.7 | 4967.9 | 3980.9 | 269 | 251.0 | 23.2 | 20.7 | 1057.1 |
| Infliction of Sorrow | 17 | 0.00 | 360.3 | 175.1 | 1165.5 | 678.2 | 83 | 58.0 | 18.4 | 14.7 | 672.5 |
| Auto Attack | 0 | 0.00 | 167.4 | 194.4 | 1794.9 | 1266.1 | 192 | 163.0 | 10.2 | 8.96 | 501.9 |
| Corrupted Blood | 0 | 0.00 | 203.2 | 235.0 | 1230.4 | 753.0 | 43 | 23.0 | 33.3 | 43.0 | 445.6 |
| Blood Plague | 0 | 0.00 | 1564.4 | 1405.9 | 4821.7 | 4601.8 | 1284 | 1292.0 | 4.97 | 4.65 | 378.4 |
| Death and Decay | 6 | 6.00 | 415.9 | 350.1 | 1350.0 | 1126.5 | 753 | 700.0 | 2.35 | 2.11 | 289.2 |
| Venomfang Burst | 0 | 0.00 | 113.0 | 98.5 | 403.7 | 334.7 | 182 | 146.0 | 2.84 | 2.97 | 83.6 |
| Blood Draw | 0 | 0.00 | 33.8 | 22.1 | 73.3 | 60.9 | 11 | 9.00 | 9.73 | 9.21 | 24.1 |
| Rune of Unleashed Fire | 0 | 0.00 | 23.0 | 5.76 | 56.7 | 62.2 | 14 | 12.0 | 5.69 | 5.66 | 11.8 |
| Venomfang | 0 | 0.00 | 12.2 | 19.6 | 83.1 | 65.3 | 88 | 75.0 | 1.08 | 1.13 | 10.4 |
| Rune of Lingering | 0 | 0.00 | 10.2 | 3.02 | 28.8 | 31.4 | 106 | 94.0 | 0.37 | 0.37 | 4.53 |
| Claw | 0 | 0.00 | 6.16 | 0.00 | 36.7 | 41.7 | 24 | 28.0 | 1.79 | 1.49 | 1.19 |
| Gnaw | 0 | 0.00 | 0.00 | 0.00 | 0.06 | 0.00 | 1 | 0.00 | 0.06 | - | 0.06 |
| Death Grip | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Icebound Fortitude | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Death's Advance | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Anti-Magic Shell | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Dancing Rune Weapon | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Concentrated Silvermoon Health Potion | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Mind Freeze | 2 | 4.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Raise Dead | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Vampiric Blood | 3 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Lichborne | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Devour Morsel | 0 | 0.00 | 0.00 | 26.6 | 205.2 | 183.1 | 14 | 16.0 | 14.7 | 13.1 | -4.58 |
| Marrowrend | 3 | 4.00 | 0.00 | 17.2 | 81.8 | 77.7 | 4 | 7.00 | 20.5 | 13.6 | -13.0 |
| Death's Caress | 1 | 2.00 | 2.61 | 10.9 | 0.00 | 5.43 | 1 | 4.00 | 2.61 | 4.07 | -13.7 |
| Acidbrood Scourge | 0 | 0.00 | 120.7 | 130.8 | 363.4 | 444.8 | 80 | 92.0 | 6.05 | 6.26 | -91.5 |
| Void Eruption | 0 | 0.00 | 105.5 | 138.7 | 343.9 | 478.6 | 90 | 125.0 | 4.99 | 4.94 | -167.8 |
| Bloody Demise | 0 | 0.00 | 394.3 | 331.7 | 1182.3 | 1777.4 | 24 | 26.0 | 65.7 | 81.1 | -532.5 |

### Paladin-Holy: casts and damage every 5 s

| s | side | aimed at | casts | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  | Crusader Aura | 0.00 | 0.00 | 0 |
| -10 | ours |  |  | 0.00 | 0.00 | 0 |
| -5 | log |  | Devotion Aura | 0.00 | 0.00 | 0 |
| -5 | ours |  | Holy Light, Holy Shock | 0.00 | 0.00 | 0 |
| 0 | log |  | Holy Shock x2 | 0.00 | 0.00 | 0 |
| 0 | ours |  | Flash of Light x2 | 0.00 | 0.00 | 0 |
| 5 | log |  | Holy Light, Flash of Light | 0.00 | 0.00 | 0 |
| 5 | ours |  | Stoneform, Holy Shock | 0.00 | 0.00 | 0 |
| 10 | log |  | Divine Steed, Soulcoiler Ritual Vessel, Word of Glory, Flash of Light | 0.00 | 0.00 | 0 |
| 10 | ours |  | Divine Protection, Word of Glory, Soulcoiler Ritual Vessel, Aura Mastery, Concentrated Silvermoon Health Potion, Holy Bulwark | 0.00 | 3.00 | 1 |
| 15 | log | 2 Earthwhisper Tender | Judgment, Holy Shock, Divine Steed, Shield of the Righteous, Avenging Wrath, Light's Potential, Shield of the Righteous, Holy Light | 146.2 | 1225.4 | 15 |
| 15 | ours | 1 Territorial Matriarch | Avenging Wrath, Light's Potential, Blessing of Sacrifice, Word of Glory, Holy Light, Flash of Light x2, Shield of the Righteous | 266.6 | 830.9 | 12 |
| 20 | log | 1 Earthwhisper Tender | Shield of the Righteous, Hammer of Wrath, Flash of Light, Shield of the Righteous x2, Word of Glory | 826.0 | 3494.5 | 15 |
| 20 | ours | 4 Territorial Matriarch | Holy Light, Shield of the Righteous, Hammer of Wrath, Shield of the Righteous, Holy Shock | 685.4 | 1820.6 | 15 |
| 25 | log | 1 Earthwhisper Tender | Holy Light, Hammer of Wrath, Shield of the Righteous, Sacred Weapon, Shield of the Righteous x2 | 824.9 | 3190.9 | 15 |
| 25 | ours | 5 Territorial Matriarch | Sacred Weapon, Shield of the Righteous, Hammer of Wrath, Shield of the Righteous x2, Holy Shock | 972.8 | 4206.3 | 15 |
| 30 | log | 1 Earthwhisper Tender | Hammer of Wrath, Shield of the Righteous, Holy Bulwark, Shield of the Righteous x2 | 764.5 | 3089.0 | 14 |
| 30 | ours | 6 Territorial Matriarch | Hammer of Wrath, Shield of the Righteous x2, Holy Shock, Judgment, Shield of the Righteous | 884.3 | 3683.7 | 14 |
| 35 | log | 3 Earthwhisper Tender | Hammer of Wrath, Shield of the Righteous x2, Holy Shock, Judgment, Flash of Light | 463.4 | 2018.4 | 13 |
| 35 | ours | 1 Earthwhisper Tender | Holy Bulwark, Word of Glory x2, Flash of Light, Hammer of Justice | 138.3 | 526.0 | 13 |
| 40 | log | 1 Earthwhisper Tender | Shield of the Righteous, Lay on Hands, Holy Shock x2, Judgment, Word of Glory | 292.5 | 843.4 | 13 |
| 40 | ours | 3 Territorial Matriarch | Judgment, Word of Glory, Holy Shock, Judgment, Blessing of Protection, Shield of the Righteous | 272.9 | 1144.7 | 13 |

### Paladin-Holy: abilities until Keen-Eyed Striker is dead in the log

| ability | casts log | ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 5390.0 | 4170.2 | 17.7k | 16.3k | - | - | - | - | 2607.5 |
| Forge's Reckoning | 0 | 0.00 | 1293.9 | 1104.4 | 5085.0 | 3356.7 | 151 | 102.0 | 42.2 | 43.7 | 1917.8 |
| Shield of the Righteous | 22 | 16.0 | 1610.8 | 1543.0 | 5569.9 | 4852.2 | 188 | 175.0 | 38.2 | 36.5 | 785.6 |
| Divine Guidance | 0 | 0.00 | 281.5 | 116.1 | 704.1 | 362.6 | 137 | 158.0 | 7.19 | 3.03 | 506.8 |
| Consecration | 0 | 0.00 | 705.7 | 595.4 | 2286.6 | 1906.5 | 2939 | 2701.0 | 1.02 | 0.93 | 490.4 |
| Lesser Weapon | 0 | 0.00 | 158.2 | 61.1 | 550.4 | 415.5 | 36 | 23.0 | 19.7 | 20.7 | 232.0 |
| Lay on Hands | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Word of Glory | 5 | 9.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Holy Light | 4 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Holy Bulwark | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Steed | 3 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Protection | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soulcoiler Ritual Vessel | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Flash of Light | 9 | 6.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avenging Wrath | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Light's Potential | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 5.74 | 0.00 | 5.73 | 14.6 | 32 | 41.0 | 0.36 | 0.36 | -3.11 |
| Hammer of Wrath | 4 | 3.00 | 0.00 | 0.00 | 520.0 | 524.6 | 4 | 3.00 | 130.0 | 174.9 | -4.59 |
| Shining Righteousness | 0 | 0.00 | 221.3 | 0.00 | 594.0 | 826.7 | 16 | 16.0 | 51.0 | 51.7 | -11.4 |
| Rune of Unleashed Fire | 0 | 0.00 | 11.5 | 0.00 | 11.5 | 39.9 | 4 | 7.00 | 5.73 | 5.70 | -17.0 |
| Auto Attack | 0 | 0.00 | 22.7 | 0.00 | 26.8 | 70.2 | 20 | 28.0 | 2.47 | 2.51 | -20.8 |
| Judgment | 9 | 10.0 | 313.9 | 0.00 | 244.7 | 629.8 | 9 | 10.0 | 62.1 | 63.0 | -71.2 |
| Holy Shock | 11 | 12.0 | 65.2 | 0.00 | 74.2 | 316.5 | 6 | 10.0 | 23.2 | 31.6 | -177.0 |
| Sacred Weapon | 2 | 2.00 | 699.5 | 750.2 | 2007.0 | 2976.5 | 224 | 340.0 | 12.1 | 11.0 | -1020.1 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 1 Keen-Eyed Striker | Sap | 0.00 | 0.00 | 0 |
| -10 | ours |  |  | 0.00 | 0.00 | 0 |
| -5 | log |  | Shadow Dance | 0.00 | 0.00 | 0 |
| -5 | ours |  |  | 0.00 | 0.00 | 0 |
| 0 | log |  |  | 0.00 | 0.00 | 0 |
| 0 | ours |  |  | 0.00 | 0.00 | 0 |
| 5 | log | 1 Warding Incense | Burn Incense, Stealth, Sprint, Tricks of the Trade | 0.00 | 0.00 | 0 |
| 5 | ours |  |  | 0.00 | 0.00 | 0 |
| 10 | log | 1 Keen-Eyed Striker | Shadowstrike, Slice and Dice, Shuriken Storm x2 | 200.4 | 103.2 | 6 |
| 10 | ours |  |  | 0.00 | 0.00 | 0 |
| 15 | log | 1 Thornclaw Gatherer | Feint, Shuriken Storm x2, Goremaw's Bite | 40.1 | 332.7 | 15 |
| 15 | ours |  |  | 0.00 | 0.00 | 0 |
| 20 | log | 1 Earthwhisper Tender, 1 Thornclaw Gatherer | Kick, Potion of Recklessness, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Shadowstep, Secret Technique x2, Shuriken Storm x2 | 884.6 | 4606.4 | 15 |
| 20 | ours |  |  | 0.00 | 0.00 | 0 |
| 25 | log | 1 Thornclaw Gatherer | Secret Technique, Black Powder, Feint, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Coup de Grace | 2983.9 | 15.5k | 15 |
| 25 | ours |  |  | 0.00 | 0.00 | 0 |
| 30 | log |  | Shuriken Storm x2, Shadow Dance, Black Powder, Feint, Shuriken Storm x2, Black Powder | 3832.5 | 15.3k | 14 |
| 30 | ours |  |  | 0.00 | 0.00 | 0 |
| 35 | log | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Shuriken Storm x2, Black Powder, Shuriken Storm x2, Secret Technique, Kick, Secret Technique, Shuriken Storm x2 | 3601.0 | 13.5k | 13 |
| 35 | ours |  | Crimson Vial, Feint, Cloak of Shadows, Evasion | 0.00 | 0.00 | 0 |
| 40 | log |  | Black Powder x2, Cloak of Shadows, Shuriken Storm x2, Shadowstep, Black Powder x2 | 1248.9 | 4308.3 | 13 |
| 40 | ours | 2 Territorial Matriarch | Feint, Shuriken Toss, Tricks of the Trade, Goremaw's Bite, Liquid Luster, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance | 0.00 | 172.5 | 3 |

### Rogue-Subtlety: abilities until Keen-Eyed Striker is dead in the log

| ability | casts log | ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 21.5k | 11.2k | 77.3k | 44.5k | - | - | - | - | 43.0k |
| Secret Technique | 9 | 2.00 | 3196.4 | 1162.7 | 11.6k | 5068.0 | 146 | 78.0 | 101.2 | 79.9 | 8539.7 |
| Nimble Flurry | 0 | 0.00 | 4560.7 | 2317.8 | 10.5k | 5962.3 | 1714 | 651.0 | 8.80 | 12.7 | 6800.9 |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1903.4 | 488.4 | 6696.8 | 1610.7 | 33 | 13.0 | 260.6 | 161.5 | 6501.1 |
| Black Powder | 21 | 11.0 | 3229.1 | 1689.3 | 9813.2 | 6034.7 | 235 | 140.0 | 55.5 | 55.2 | 5318.2 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 1853.0 | 1164.2 | 7138.9 | 3869.4 | 150 | 78.0 | 59.9 | 64.5 | 3958.3 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 1367.2 | 779.8 | 4454.6 | 2243.4 | 234 | 140.0 | 24.9 | 21.6 | 2798.5 |
| Shuriken Storm | 42 | 12.0 | 1588.7 | 1207.3 | 5159.2 | 3673.2 | 240 | 148.0 | 28.1 | 33.0 | 1867.4 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 369.8 | 0.00 | 4459.4 | 3298.9 | 64 | 567.0 | 75.5 | 5.82 | 1530.3 |
| Lingering Shadow | 0 | 0.00 | 1397.4 | 1020.5 | 4840.8 | 3745.9 | 686 | 416.0 | 9.09 | 11.5 | 1471.7 |
| Auto Attack | 0 | 0.00 | 0.00 | 22.9 | 1147.8 | 445.2 | 246 | 74.0 | 4.67 | 6.33 | 679.7 |
| Lashe Macabre | 0 | 0.00 | 242.8 | 0.00 | 1048.8 | 702.0 | 21 | 10.0 | 61.5 | 70.2 | 589.6 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 0.00 | 0.00 | 1305.9 | 756.2 | 18 | 12.0 | 72.5 | 63.0 | 549.7 |
| Shadow Blades | 1 | 1.00 | 1135.5 | 1132.8 | 5008.0 | 4473.4 | 576 | 424.0 | 10.7 | 13.2 | 537.3 |
| Unseen Blade | 0 | 0.00 | 76.7 | 0.00 | 921.8 | 535.6 | 20 | 9.00 | 49.9 | 59.5 | 462.8 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 0.00 | 0.00 | 941.8 | 499.9 | 3 | 2.00 | 313.9 | 249.9 | 441.9 |
| Acidbrood Scourge | 0 | 0.00 | 127.8 | 76.6 | 388.3 | 185.9 | 52 | 22.0 | 9.93 | 11.9 | 253.7 |
| Goremaw's Bite | 2 | 1.00 | 131.8 | 0.00 | 773.6 | 666.6 | 58 | 39.0 | 15.6 | 17.1 | 238.8 |
| Instant Poison | 0 | 0.00 | 58.0 | 53.7 | 270.8 | 136.6 | 325 | 175.0 | 1.01 | 1.09 | 138.5 |
| Void Eruption | 0 | 0.00 | 105.8 | 81.8 | 365.4 | 271.0 | 68 | 38.0 | 6.93 | 9.28 | 118.4 |
| Breath of Corruption | 0 | 0.00 | 54.5 | 0.00 | 112.0 | 64.3 | 7 | 2.00 | 23.8 | 32.2 | 102.2 |
| Devour Morsel | 0 | 0.00 | 13.8 | 36.4 | 336.7 | 240.7 | 14 | 11.0 | 25.0 | 25.2 | 73.3 |
| Shadowstrike | 1 | 0.00 | 63.8 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 63.8 | - | 63.8 |
| Backstab | 1 | 0.00 | 0.00 | 0.00 | 31.3 | 0.00 | 1 | 0.00 | 31.3 | - | 31.3 |
| Shiv | 1 | 1.00 | 0.00 | 0.00 | 7.87 | 4.37 | 1 | 1.00 | 7.87 | 4.37 | 3.50 |
| Coup de Grace | 3 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Feint | 4 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadowstep | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Slice and Dice | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sprint | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Cloak of Shadows | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Burn Incense | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stealth | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 4 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Tricks of the Trade | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shuriken Toss | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 1.99 | 0 | 1.00 | - | 1.99 | -1.99 |
| Rune of Unleashed Fire | 0 | 0.00 | 2.88 | 0.00 | 8.63 | 17.1 | 4 | 6.00 | 2.88 | 2.86 | -5.63 |
| Rune of Lingering | 0 | 0.00 | 2.88 | 0.00 | 6.49 | 30.7 | 26 | 43.0 | 0.36 | 0.71 | -21.4 |

### Shaman-Elemental: casts and damage every 5 s

| s | side | aimed at | casts | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours |  | Spiritwalker's Grace | 0.00 | 0.00 | 0 |
| -5 | log |  | Gather Berries | 0.00 | 0.00 | 0 |
| -5 | ours | 2 Thornclaw Gatherer | Voltaic Blaze, Lava Burst, Chain Lightning, Lava Burst | 0.00 | 560.6 | 2 |
| 0 | log |  |  | 0.00 | 0.00 | 0 |
| 0 | ours | 3 Thornclaw Gatherer | Chain Lightning, Lava Burst, Chain Lightning, Voltaic Blaze | 83.3 | 698.2 | 3 |
| 5 | log |  |  | 0.00 | 0.00 | 0 |
| 5 | ours |  | Lava Burst | 133.3 | 278.4 | 3 |
| 10 | log | 1 Keen-Eyed Striker | Chain Lightning | 24.3 | 140.5 | 8 |
| 10 | ours | 1 Earthwhisper Tender | Wind Shear, Elemental Blast, Heroism, Capacitor Totem, Stormkeeper | 28.8 | 222.3 | 4 |
| 15 | log | 5 Earthwhisper Tender | Voltaic Blaze, Wind Shear, Heroism, Stormkeeper, Ascendance, Ancestral Swiftness, Light's Potential, Lava Burst, Earthquake | 771.5 | 4177.2 | 15 |
| 15 | ours | 6 Territorial Matriarch | Ascendance, Ancestral Swiftness, Light's Potential, Voltaic Blaze, Chain Lightning, Earthquake, Chain Lightning, Earthquake | 2619.5 | 7567.4 | 12 |
| 20 | log | 5 Thornclaw Gatherer, 1 Earthwhisper Tender | Earthquake, Chain Lightning x2, Earthquake, Voltaic Blaze, Lava Burst | 1793.5 | 9764.1 | 15 |
| 20 | ours | 3 Territorial Matriarch, 2 Earthwhisper Tender | Earthquake, Lava Burst, Earthquake x2, Chain Lightning, Voltaic Blaze | 1917.2 | 5809.4 | 13 |
| 25 | log | 6 Thornclaw Gatherer, 1 Earthwhisper Tender | Earthquake, Chain Lightning, Spiritwalker's Grace, Chain Lightning x2, Earthquake x2, Wind Shear | 1555.4 | 11.2k | 15 |
| 25 | ours | 3 Thornclaw Gatherer | Lava Burst, Earthquake, Chain Lightning, Wind Shear, Chain Lightning | 1339.1 | 6083.9 | 15 |
| 30 | log | 6 Thornclaw Gatherer | Chain Lightning, Voltaic Blaze, Lava Burst, Earthquake, Astral Shift, Chain Lightning, Earthquake | 2368.3 | 8634.5 | 14 |
| 30 | ours | 5 Territorial Matriarch | Earthquake x2, Voltaic Blaze, Lava Burst, Earthquake x2 | 2768.7 | 8159.0 | 14 |
| 35 | log | 5 Thornclaw Gatherer | Chain Lightning, Earthquake x2, Voltaic Blaze, Lava Burst | 1788.7 | 5845.8 | 13 |
| 35 | ours | 5 Territorial Matriarch | Astral Shift, Stoneform, Chain Lightning x3, Earthquake, Chain Lightning | 2491.1 | 6474.4 | 13 |
| 40 | log | 5 Thornclaw Gatherer | Earthquake, Chain Lightning x3, Earthquake | 1738.4 | 6069.0 | 13 |
| 40 | ours | 3 Territorial Matriarch | Voltaic Blaze, Earthquake, Lava Burst, Wind Shear, Earthquake | 2145.5 | 4631.3 | 13 |

### Shaman-Elemental: abilities until Keen-Eyed Striker is dead in the log

| ability | casts log | ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 19.0k | 21.1k | 67.1k | 65.1k | - | - | - | - | -2.56 |
| Lava Burst | 8 | 10.0 | 3032.1 | 1643.4 | 6366.2 | 6255.5 | 163 | 133.0 | 57.7 | 59.4 | 1499.4 |
| Earthquake Overload | 0 | 0.00 | 1936.2 | 1784.5 | 5983.5 | 5626.0 | 1858 | 1758.0 | 4.26 | 4.22 | 509.2 |
| Fire Blast | 0 | 0.00 | 0.00 | 0.00 | 908.1 | 632.5 | 10 | 9.00 | 90.8 | 70.3 | 275.7 |
| Meteor | 0 | 0.00 | 74.0 | 0.00 | 760.7 | 708.7 | 8 | 8.00 | 104.3 | 88.6 | 126.0 |
| Earthquake | 22 | 21.0 | 8689.6 | 7973.5 | 25.3k | 25.9k | 1433 | 1363.0 | 23.7 | 24.8 | 101.6 |
| Lava Burst Overload | 0 | 0.00 | 782.6 | 543.6 | 2374.7 | 2520.8 | 79 | 88.0 | 40.0 | 34.8 | 92.8 |
| Acidbrood Scourge | 0 | 0.00 | 132.8 | 113.0 | 415.8 | 363.3 | 66 | 61.0 | 8.31 | 7.81 | 72.3 |
| Immolate | 0 | 0.00 | 0.00 | 0.00 | 202.9 | 141.8 | 27 | 15.0 | 7.51 | 9.45 | 61.1 |
| Call Lightning | 0 | 0.00 | 0.00 | 0.00 | 85.3 | 63.8 | 2 | 2.00 | 42.7 | 31.9 | 21.5 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Capacitor Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Astral Shift | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Spiritwalker's Grace | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormkeeper | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ascendance | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Light's Potential | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wind Shear | 2 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ancestral Swiftness | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Lightning Shield | 0 | 0.00 | 0.00 | 1.75 | 0.00 | 0.00 | 0 | 1.00 | - | 1.75 | -1.75 |
| Flametongue Attack | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 2.30 | 0 | 10.0 | - | 0.23 | -2.30 |
| Auto Attack | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 3.81 | 0 | 10.0 | - | 0.38 | -3.81 |
| Rune of Unleashed Fire | 0 | 0.00 | 2.88 | 11.4 | 20.1 | 17.0 | 8 | 10.0 | 2.88 | 2.84 | -5.36 |
| Elemental Blast Overload | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 21.5 | 0 | 1.00 | - | 21.5 | -21.5 |
| Void Eruption | 0 | 0.00 | 57.2 | 107.0 | 321.0 | 297.3 | 52 | 64.0 | 7.27 | 6.32 | -26.1 |
| Rune of Lingering | 0 | 0.00 | 2.88 | 22.8 | 18.0 | 40.9 | 58 | 90.0 | 0.36 | 0.71 | -42.7 |
| Wind Gust | 0 | 0.00 | 0.00 | 0.00 | 175.0 | 230.6 | 7 | 9.00 | 25.0 | 25.6 | -55.6 |
| Voltaic Blaze | 8 | 9.00 | 1443.7 | 1007.1 | 2446.4 | 2981.4 | 48 | 48.0 | 81.0 | 83.1 | -98.4 |
| Stormfury | 0 | 0.00 | 893.7 | 845.1 | 2915.9 | 3117.9 | 104 | 100.0 | 36.6 | 39.6 | -153.4 |
| Flame Shock | 0 | 0.00 | 907.8 | 740.9 | 1623.3 | 1990.8 | 405 | 449.0 | 6.25 | 6.08 | -200.6 |
| Elemental Blast | 0 | 1.00 | 0.00 | 0.00 | 250.3 | 475.9 | 10 | 14.0 | 25.0 | 34.0 | -225.6 |
| Chain Lightning | 20 | 19.0 | 691.1 | 4626.6 | 13.1k | 9710.5 | 395 | 434.0 | 34.9 | 33.0 | -545.6 |
| Chain Lightning Overload | 0 | 0.00 | 395.3 | 1655.9 | 3891.8 | 4010.5 | 275 | 340.0 | 15.6 | 16.7 | -1379.3 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours |  | Sweeping Strikes | 0.00 | 14.2 | 3 |
| -5 | log | 5 Thornclaw Gatherer | Charge x2, Slam, Overpower, Cleave, Heroic Strike | 0.00 | 683.0 | 2 |
| -5 | ours | 4 Thornclaw Gatherer | Cleave, Execute, Mortal Strike, Overpower | 0.00 | 695.4 | 2 |
| 0 | log | 2 Thornclaw Gatherer | Overpower, Sweeping Strikes, Slam | 0.00 | 429.8 | 2 |
| 0 | ours | 2 Keen-Eyed Striker, 1 Thornclaw Gatherer | Cleave, Battle Stance, Overpower, Execute | 347.4 | 468.8 | 4 |
| 5 | log | 4 Thornclaw Gatherer | Charge x2, Heroic Strike, Cleave, Execute | 2.39 | 758.9 | 4 |
| 5 | ours |  |  | 48.3 | 108.8 | 8 |
| 10 | log | 1 Earthwhisper Tender | Liquid Luster, Charge | 0.00 | 332.8 | 3 |
| 10 | ours | 2 Territorial Matriarch, 1 Keen-Eyed Striker, 1 Earthwhisper Tender | Cleave, Shadowmeld, Execute, Liquid Luster, Die by the Sword, Defensive Stance, Spell Reflection, Overpower, Execute | 1250.7 | 1688.4 | 12 |
| 15 | log | 3 Earthwhisper Tender | Battle Stance, Charge, Overpower x2, Cleave | 198.5 | 2951.7 | 15 |
| 15 | ours | 2 Territorial Matriarch, 1 Earthwhisper Tender | Cleave, Execute, Colossus Smash, Avatar, Bladestorm | 1466.7 | 3788.4 | 12 |
| 20 | log | 6 Earthwhisper Tender | Colossus Smash, Avatar, Bladestorm, Pummel, Mortal Strike x5 | 1617.9 | 7628.3 | 15 |
| 20 | ours | 2 Earthwhisper Tender, 1 Curious Yearling, 1 Thornclaw Gatherer | Battle Stance, Execute, Pummel, Cleave, Overpower x2 | 1238.2 | 4231.3 | 15 |
| 25 | log | 5 Earthwhisper Tender | Execute, Cleave, Execute, Overpower, Cleave, Die by the Sword, Overpower, Execute | 2162.8 | 11.4k | 15 |
| 25 | ours | 5 Territorial Matriarch, 2 Earthwhisper Tender | Cleave, Storm Bolt, Mortal Strike, Execute, Cleave, Execute, Overpower | 1371.6 | 6503.9 | 15 |
| 30 | log | 3 Earthwhisper Tender | Cleave, Overpower x2, Cleave, Execute, Sweeping Strikes | 1437.6 | 7948.4 | 13 |
| 30 | ours | 5 Territorial Matriarch | Cleave, Defensive Stance, Overpower, Sweeping Strikes, Overpower, Cleave, Execute | 2410.2 | 5932.5 | 14 |
| 35 | log | 7 Earthwhisper Tender | Bladestorm, Pummel, Mortal Strike x5, Cleave, Execute | 1752.0 | 6572.0 | 13 |
| 35 | ours | 2 Territorial Matriarch | Bladestorm, Pummel, Spell Reflection, Rallying Cry, Cleave, Battle Stance | 1498.9 | 6451.1 | 14 |
| 40 | log | 2 Earthwhisper Tender, 2 Thornclaw Gatherer | Overpower, Execute, Heroic Leap, Cleave, Overpower x2 | 1126.4 | 4294.2 | 13 |
| 40 | ours | 6 Territorial Matriarch | Overpower, Mortal Strike, Cleave, Execute, Overpower, Cleave | 1447.9 | 6156.0 | 13 |

### Warrior-Arms: abilities until Keen-Eyed Striker is dead in the log

| ability | casts log | ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 14.4k | 17.2k | 66.4k | 60.8k | - | - | - | - | 2780.5 |
| Bladestorm | 3 | 3.00 | 3660.2 | 3294.8 | 11.9k | 10.0k | 389 | 359.0 | 40.0 | 37.1 | 2269.2 |
| Dreadnaught | 0 | 0.00 | 2381.1 | 1820.3 | 6921.0 | 5299.2 | 266 | 237.0 | 35.0 | 30.0 | 2182.6 |
| Overpower | 15 | 15.0 | 83.5 | 586.9 | 4576.3 | 2844.3 | 30 | 26.0 | 155.3 | 132.0 | 1228.6 |
| Cleave | 18 | 19.0 | 2172.7 | 2132.3 | 7702.3 | 6645.4 | 194 | 198.0 | 50.9 | 44.3 | 1097.2 |
| Concussive Slam | 0 | 0.00 | 781.1 | 612.4 | 2060.7 | 1699.1 | 176 | 197.0 | 16.1 | 11.7 | 530.4 |
| Slam | 2 | 0.00 | 71.4 | 154.4 | 1612.3 | 1106.4 | 20 | 17.0 | 84.2 | 74.2 | 422.9 |
| Auto Attack | 0 | 0.00 | 0.00 | 67.8 | 1387.4 | 1173.7 | 44 | 41.0 | 31.5 | 30.3 | 145.8 |
| Slayer's Strike | 0 | 0.00 | 0.00 | 373.1 | 2607.8 | 2091.0 | 22 | 24.0 | 118.5 | 102.7 | 143.7 |
| Mortal Strike | 17 | 5.00 | 0.00 | 129.3 | 2659.9 | 2390.0 | 18 | 23.0 | 147.8 | 109.5 | 140.6 |
| Void Eruption | 0 | 0.00 | 230.0 | 213.4 | 743.7 | 670.3 | 130 | 122.0 | 7.49 | 7.24 | 90.0 |
| Execute | 15 | 18.0 | 119.6 | 806.1 | 4767.4 | 3993.8 | 29 | 34.0 | 168.5 | 141.2 | 87.2 |
| Acidbrood Scourge | 0 | 0.00 | 234.9 | 282.6 | 802.8 | 696.8 | 103 | 88.0 | 10.1 | 11.1 | 58.4 |
| Heroic Leap | 1 | 0.00 | 10.2 | 0.00 | 25.7 | 0.00 | 13 | 0.00 | 2.76 | - | 35.9 |
| Charge | 4 | 0.00 | 0.00 | 1.02 | 3.44 | 0.00 | 2 | 1.00 | 1.72 | 1.02 | 2.42 |
| Sweeping Strikes | 3 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 2 | 4.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Storm Bolt | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 2.35 | 0 | 1.00 | - | 2.35 | -2.35 |
| Colossus Smash | 2 | 2.00 | 164.9 | 113.1 | 409.1 | 467.8 | 26 | 25.0 | 22.1 | 23.2 | -6.84 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 8.46 | 11.5 | 32.1 | 32 | 114.0 | 0.36 | 0.36 | -29.1 |
| Venomfang | 0 | 0.00 | 13.2 | 25.2 | 201.5 | 238.6 | 110 | 138.0 | 1.95 | 1.91 | -49.1 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 15.8 | 22.9 | 68.1 | 4 | 15.0 | 5.73 | 5.60 | -61.0 |
| Deep Wounds | 0 | 0.00 | 65.1 | 367.6 | 1563.6 | 1414.6 | 193 | 252.0 | 8.44 | 7.07 | -153.5 |
| Rend | 0 | 0.00 | 590.5 | 703.6 | 2151.4 | 2253.5 | 386 | 464.0 | 7.10 | 6.37 | -215.2 |
| Rotten Supplies | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 309.5 | 0 | 1.00 | - | 309.5 | -309.5 |
| Venomfang Burst | 0 | 0.00 | 248.1 | 305.8 | 847.2 | 1162.6 | 228 | 320.0 | 4.80 | 4.59 | -373.0 |
| Perfected Guillotine | 0 | 0.00 | 174.7 | 80.1 | 954.3 | 1474.4 | 8 | 14.0 | 141.1 | 111.0 | -425.4 |
| Heroic Strike | 1 | 0.00 | 607.0 | 1015.1 | 2586.9 | 3028.2 | 16 | 16.0 | 199.6 | 252.7 | -849.5 |
| Reap the Storm | 0 | 0.00 | 2762.5 | 4046.5 | 9866.5 | 11.8k | 144 | 227.0 | 87.7 | 69.6 | -3179.9 |


