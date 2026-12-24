# mplus-compare: GLnc8tjfHygRvNd4#13 against w1

Command: `mplus-compare align --ref 27217303 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/bots-events.sqlite --party af --on 245855 --watch 241816 --window 0-150 --span 45 --cache /home/accoleon/wowmidnight-runtime/cache/warcraftlogs --out /home/accoleon/wowmidnight-runtime/evidence/i1903dg/w1/al/af`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 150 s of the key, pets with their owner
- source: abilities: seconds 0 to 29, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Keen-Eyed Striker | log | 30.8 | 1.53 | 67.2 | 65.6 | 24.4k |
| Keen-Eyed Striker | log | 33.1 | 3.82 | 70.2 | 66.4 | 24.4k |
| Keen-Eyed Striker | log | 38.1 | 8.82 | 77.3 | 68.5 | 24.4k |
| Spirit of Hunger | log | 29.3 | 0.00 | 29.3 | 29.3 | 41.6k |
| Keen-Eyed Striker | w1 run 5 af | 26.5 | -4.03 | 79.7 | 83.8 | 24.5k |
| Keen-Eyed Striker | w1 run 5 af | 30.5 | 0.00 | 89.5 | 89.5 | 24.5k |
| Keen-Eyed Striker | w1 run 5 af | 31.5 | 1.04 | 75.0 | 74.0 | 24.5k |
| Spirit of Hunger | w1 run 5 af | 30.5 | 0.00 | 75.1 | 75.1 | 44.2k |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| Druid-Guardian | log | 27.2k | 2776.3 | 6 | 0.50 | Spirit of Hunger 50%, Starvation Effigy 33%, Keen-Eyed Striker 17% |
| Druid-Guardian | w1 run 5 af | 50.0k | 5041.8 | 16 | 0.25 | Keen-Eyed Striker 25%, Spirit of Hunger 25%, Curious Yearling 25% |
| Paladin-Retribution | log | 71.3k | 16.5k | 18 | 0.89 | Spirit of Hunger 89%, Warding Incense 6%, Earthwhisper Tender 6% |
| Paladin-Retribution | w1 run 5 af | 30.3k | 5441.5 | 9 | 0.78 | Spirit of Hunger 78%, Earthwhisper Tender 11%, Territorial Matriarch 11% |
| Rogue-Subtlety | log | 88.2k | 13.2k | 6 | 0.83 | Spirit of Hunger 83%, Earthwhisper Tender 17% |
| Rogue-Subtlety | w1 run 5 af | 57.4k | 6641.6 | 8 | 0.38 | Starvation Effigy 50%, Spirit of Hunger 38%, Earthwhisper Tender 12% |
| Shaman-Restoration | log | 3842.2 | 249.3 | 2 | 0.00 | Earthwhisper Tender 50%, Thornclaw Gatherer 50% |
| Shaman-Restoration | w1 run 5 af | 3314.6 | 428.2 | 1 | 0.00 | Territorial Matriarch 100% |
| Warrior-Arms | log | 42.1k | 8795.8 | 9 | 0.67 | Spirit of Hunger 67%, Earthwhisper Tender 33% |
| Warrior-Arms | w1 run 5 af | 35.4k | 4970.0 | 12 | 0.50 | Spirit of Hunger 50%, Starvation Effigy 42%, Earthwhisper Tender 8% |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 3 Thornclaw Gatherer | Stampeding Roar, Moonfire x3 | 0.00 | 0.00 | 66.3 | 3 |
| -10 | ours | 1 Keen-Eyed Striker | Thrash | 0.00 | 0.00 | 314.7 | 9 |
| -5 | log | 3 Earthwhisper Tender, 2 Territorial Matriarch, 1 Thornclaw Gatherer | Moonfire x2, Skull Bash x2, Thrash, Ironfur, Growl, Moonfire | 0.00 | 0.00 | 291.7 | 7 |
| -5 | ours | 1 Curious Yearling | Ironfur, Swipe, Ironfur, Barkskin | 0.00 | 38.5 | 404.1 | 14 |
| 0 | log | 3 Spirit of Hunger, 1 Keen-Eyed Striker | Moonfire, Barkskin, Thrash, Swipe, Moonfire, Lunar Beam x2 | 124.5 | 103.5 | 316.4 | 11 |
| 0 | ours | 1 Keen-Eyed Striker, 1 Spirit of Hunger, 1 Curious Yearling | Growl, Frenzied Regeneration, Incarnation: Guardian of Ursoc, Wild Guardian, Lunar Beam, Liquid Luster, Voracious Heart of Ula'tek, Maul, Thrash | 353.0 | 724.6 | 1722.4 | 17 |
| 5 | log | 1 Starvation Effigy | Ironfur, Thrash, Incarnation: Guardian of Ursoc, Liquid Luster, Wild Guardian, Voracious Heart of Ula'tek, Thrash, Ironfur, Swipe, Thrash, Ironfur, Mangle | 570.3 | 304.0 | 3859.0 | 18 |
| 5 | ours | 3 Spirit of Hunger, 2 Curious Yearling, 1 Keen-Eyed Striker | Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Skull Bash, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur | 1290.3 | 3570.3 | 10.1k | 17 |
| 10 | log | 1 Starvation Effigy | Ironfur, Thrash, Swipe, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur | 498.9 | 1068.0 | 5469.2 | 18 |
| 10 | ours | 2 Starvation Effigy, 2 Keen-Eyed Striker, 1 Curious Yearling | Mangle, Ironfur, Thrash, Maul, Thrash, Mangle, Ironfur | 684.1 | 1739.0 | 5836.7 | 17 |
| 15 | log | 3 Earthwhisper Tender, 2 Spirit of Hunger | Mangle, Skull Bash x2, Ironfur x2, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle | 533.1 | 889.0 | 4872.8 | 18 |
| 15 | ours | 6 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 1215.1 | 2697.2 | 7236.2 | 16 |
| 20 | log | 1 Territorial Matriarch | Ironfur, Thrash, Frenzied Regeneration, Thrash, Ironfur, Soothe, Thrash, Ironfur | 416.2 | 921.3 | 3131.6 | 14 |
| 20 | ours | 5 Spirit of Hunger | Soothe, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Thrash | 631.7 | 1231.5 | 3523.9 | 13 |
| 25 | log | 2 Spirit of Hunger | Remove Corruption, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 633.3 | 935.6 | 3704.7 | 13 |
| 25 | ours | 4 Spirit of Hunger, 1 Earthwhisper Tender | Ironfur, Thrash, Ironfur, Mangle, Ironfur, Frenzied Regeneration, Ironfur, Skull Bash, Thrash, Mangle, Ironfur | 867.6 | 1424.2 | 5299.7 | 13 |
| 30 | log | 2 Thornclaw Gatherer | Ironfur, Mangle, Ironfur x2, Thrash, Frenzied Regeneration, Ironfur, Thrash, Moonfire, Ironfur | 0.00 | 957.3 | 3278.5 | 12 |
| 30 | ours | 3 Spirit of Hunger, 3 Thornclaw Gatherer | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Barkskin, Thrash, Mangle | 667.5 | 1463.9 | 4937.9 | 14 |
| 35 | log | 3 Territorial Matriarch | Thrash, Moonfire, Ironfur, Thrash, Soothe, Ironfur x2, Thrash, Moonfire, Ironfur | 0.00 | 1042.6 | 3518.0 | 12 |
| 35 | ours | 3 Thornclaw Gatherer, 2 Spirit of Hunger | Ironfur, Thrash, Mangle, Ironfur, Frenzied Regeneration, Thrash, Mangle, Ironfur, Moonfire, Ironfur | 358.7 | 683.3 | 2295.7 | 14 |
| 40 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Moonfire, Ironfur | 0.00 | 724.7 | 2981.2 | 12 |
| 40 | ours | 5 Spirit of Hunger | Thrash, Ironfur, Moonfire, Lunar Beam, Ironfur, Mangle, Ironfur, Thrash | 436.5 | 827.5 | 3004.0 | 14 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 2776.3 | 5041.8 | 3994.4 | 11.3k | 20.4k | 33.7k | - | - | - | - | -22.9k |
| Swipe | 3 | 0.00 | 27.5 | 0.00 | 52.1 | 0.00 | 243.4 | 0.00 | 33 | 0.00 | 9.79 | - | 323.0 |
| Starsurge | 0 | 0.00 | 0.00 | 46.8 | 0.00 | 0.00 | 405.6 | 43.5 | 9 | 2.00 | 45.1 | 45.2 | 315.2 |
| Rune of Critical Mass | 0 | 0.00 | 25.4 | 0.00 | 41.4 | 0.00 | 243.6 | 0.00 | 25 | 0.00 | 12.4 | - | 310.5 |
| Acidbrood Scourge | 0 | 0.00 | 16.6 | 15.6 | 48.5 | 47.3 | 175.0 | 111.0 | 29 | 24.0 | 8.28 | 7.25 | 66.1 |
| Devour Morsel | 0 | 0.00 | 46.7 | 69.4 | 0.00 | 0.00 | 88.1 | 51.8 | 8 | 9.00 | 16.9 | 13.5 | 13.6 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.20 | 6.03 | 6.24 | 5.97 | 24.9 | 11.9 | 6 | 4.00 | 6.23 | 5.98 | 13.5 |
| Rune of Lingering | 0 | 0.00 | 2.33 | 3.02 | 3.12 | 1.86 | 10.5 | 2.67 | 41 | 20.0 | 0.39 | 0.38 | 8.41 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Frenzied Regeneration | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 17 | 22.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Remove Corruption | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Barkskin | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rampant Thorn | 0 | 0.00 | 105.1 | 104.5 | 150.6 | 164.7 | 881.7 | 872.0 | 253 | 276.0 | 4.50 | 4.13 | -3.94 |
| Auto Attack | 0 | 0.00 | 122.3 | 234.8 | 0.00 | 77.9 | 239.5 | 116.1 | 19 | 25.0 | 19.0 | 17.2 | -67.0 |
| Maul | 0 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 70.6 | 0 | 2.00 | - | 35.3 | -70.6 |
| Void Eruption | 0 | 0.00 | 17.1 | 21.9 | 28.5 | 71.8 | 108.0 | 257.9 | 22 | 69.0 | 6.98 | 5.10 | -198.0 |
| Lunar Beam | 2 | 1.00 | 347.7 | 242.2 | 198.9 | 354.4 | 735.4 | 958.3 | 66 | 66.0 | 19.4 | 23.6 | -272.8 |
| Boundless Moonlight | 0 | 0.00 | 0.00 | 50.7 | 0.00 | 206.8 | 0.00 | 617.5 | 0 | 25.0 | - | 35.0 | -875.0 |
| Vicious Brambles | 0 | 0.00 | 56.7 | 153.9 | 0.00 | 449.3 | 176.9 | 652.9 | 37 | 97.0 | 6.32 | 12.9 | -1022.4 |
| Spirit's Wrath | 0 | 0.00 | 0.00 | 299.7 | 0.00 | 350.1 | 70.7 | 839.1 | 2 | 23.0 | 35.4 | 64.7 | -1418.1 |
| Moonfire | 2 | 0.00 | 286.5 | 472.4 | 442.9 | 1065.6 | 3422.0 | 4481.2 | 264 | 319.0 | 15.7 | 18.9 | -1867.9 |
| Fury of Elune | 0 | 0.00 | 5.60 | 178.6 | 16.7 | 590.1 | 65.6 | 1794.9 | 39 | 274.0 | 2.25 | 9.36 | -2475.7 |
| Mangle | 7 | 12.0 | 396.3 | 794.7 | 0.00 | 1496.4 | 1075.4 | 3467.0 | 21 | 48.0 | 70.1 | 120.0 | -4286.4 |
| Thrash | 14 | 14.0 | 1314.3 | 2347.6 | 3005.4 | 6462.1 | 12.4k | 19.3k | 397 | 433.0 | 42.2 | 64.9 | -11.4k |

### Paladin-Retribution: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Territorial Matriarch | Execution Sentence | 0.00 | 0.00 | 5.64 | 1 |
| -5 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours | 1 Territorial Matriarch, 1 Earthwhisper Tender | Divine Toll, Divine Storm | 0.00 | 0.00 | 426.7 | 6 |
| 0 | log | 1 Warding Incense, 1 Spirit of Hunger | Burn Incense, Divine Steed, Judgment | 0.00 | 0.00 | 0.00 | 0 |
| 0 | ours | 1 Earthwhisper Tender, 1 Territorial Matriarch | Light's Potential, Avenging Wrath, Voracious Heart of Ula'tek, Wake of Ashes, Rebuke, Final Verdict | 120.3 | 155.7 | 1322.6 | 11 |
| 5 | log | 6 Spirit of Hunger | Blade of Justice, Potion of Recklessness, Crusading Strikes, Divine Storm, Judgment, Crusading Strikes, Avenging Wrath, Execution Sentence, Voracious Heart of Ula'tek, Crusading Strikes, Wake of Ashes | 504.8 | 374.2 | 2467.5 | 17 |
| 5 | ours | 1 Spirit of Hunger | Divine Storm | 6.16 | 25.1 | 337.7 | 13 |
| 10 | log | 9 Spirit of Hunger, 1 Earthwhisper Tender | Final Verdict, Crusading Strikes, Divine Storm, Crusading Strikes, Divine Toll, Divine Protection, Divine Storm, Crusading Strikes, Rebuke, Final Verdict, Crusading Strikes, Hammer of Wrath, Crusading Strikes | 2873.7 | 2679.5 | 12.0k | 18 |
| 10 | ours | 6 Spirit of Hunger | Blade of Justice, Final Verdict, Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm | 1952.2 | 1105.7 | 5118.5 | 17 |
| 15 | log | 7 Spirit of Hunger | Divine Storm, Hammer of Wrath, Crusading Strikes, Divine Storm, Crusading Strikes, Divine Storm, Hammer of Wrath, Crusading Strikes, Divine Storm, Crusading Strikes, Final Verdict | 9148.7 | 3802.5 | 12.9k | 18 |
| 15 | ours | 6 Spirit of Hunger | Blade of Justice, Divine Storm, Final Verdict, Divine Storm, Blade of Justice, Divine Storm | 1537.9 | 1300.2 | 4787.2 | 16 |
| 20 | log | 8 Spirit of Hunger | Crusading Strikes, Divine Storm, Blade of Justice, Crusading Strikes, Divine Storm, Crusading Strikes, Hammer of Wrath, Divine Storm, Crusading Strikes, Blade of Justice, Crusading Strikes | 1963.4 | 2617.6 | 7926.3 | 14 |
| 20 | ours | 4 Spirit of Hunger, 3 Territorial Matriarch | Final Verdict, Blade of Justice, Divine Storm, Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm | 957.6 | 2373.1 | 5398.9 | 13 |
| 25 | log | 7 Spirit of Hunger | Divine Storm, Crusading Strikes, Hammer of Wrath, Divine Storm, Crusading Strikes, Divine Storm, Crusading Strikes, Final Verdict, Hammer of Wrath, Crusading Strikes, Divine Storm | 2032.1 | 3433.4 | 8393.1 | 13 |
| 25 | ours | 6 Spirit of Hunger | Final Verdict, Judgment x2, Divine Storm, Blade of Justice, Divine Storm | 890.0 | 861.1 | 2374.2 | 13 |
| 30 | log | 8 Thornclaw Gatherer | Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Final Verdict, Crusading Strikes, Judgment, Divine Storm, Crusading Strikes, Blade of Justice | 0.00 | 1554.0 | 5833.4 | 12 |
| 30 | ours | 3 Territorial Matriarch, 1 Spirit of Hunger, 1 Starvation Effigy | Final Verdict, Gift of the Naaru, Wake of Ashes, Divine Storm, Blade of Justice, Divine Storm, Rebuke | 470.1 | 932.2 | 2873.4 | 14 |
| 35 | log | 6 Territorial Matriarch | Crusading Strikes, Divine Storm, Judgment, Crusading Strikes, Divine Storm, Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Divine Steed, Wake of Ashes | 0.00 | 775.2 | 3241.3 | 12 |
| 35 | ours | 6 Starvation Effigy | Final Verdict, Blade of Justice, Divine Storm, Blade of Justice, Divine Storm, Blade of Justice | 261.3 | 812.9 | 3591.2 | 14 |
| 40 | log | 7 Territorial Matriarch, 1 Earthwhisper Tender | Crusading Strikes, Divine Storm, Final Verdict, Crusading Strikes, Divine Storm, Crusading Strikes, Judgment, Blade of Justice, Crusading Strikes, Rebuke | 0.00 | 837.8 | 3850.7 | 12 |
| 40 | ours | 4 Spirit of Hunger, 1 Starvation Effigy, 1 Thornclaw Gatherer | Divine Storm, Blade of Justice, Divine Storm, Blade of Justice, Divine Storm, Judgment | 521.6 | 1010.1 | 2536.4 | 14 |

### Paladin-Retribution: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 16.5k | 5441.5 | 12.4k | 5749.4 | 42.4k | 19.1k | - | - | - | - | 41.0k |
| Divine Storm | 13 | 10.0 | 1106.0 | 471.8 | 2776.3 | 458.8 | 10.6k | 2338.1 | 469 | 75.0 | 30.9 | 43.6 | 11.2k |
| Execution Sentence | 1 | 0.00 | 6119.8 | 0.00 | 117.3 | 0.00 | 500.5 | 129.8 | 18 | 1.00 | 374.3 | 129.8 | 6607.8 |
| Sun's Avatar | 0 | 0.00 | 559.1 | 0.00 | 1359.5 | 0.00 | 3575.9 | 0.00 | 674 | 0.00 | 8.15 | - | 5494.5 |
| Hammer of Wrath | 6 | 2.00 | 1667.3 | 317.2 | 921.1 | 403.3 | 3008.1 | 1803.6 | 50 | 29.0 | 111.9 | 87.0 | 3072.4 |
| Highlord's Judgment | 0 | 0.00 | 581.6 | 39.1 | 528.6 | 0.00 | 2015.2 | 43.8 | 42 | 2.00 | 74.4 | 41.5 | 3042.4 |
| Truth's Wake | 0 | 0.00 | 218.5 | 0.00 | 529.6 | 0.00 | 2032.9 | 186.4 | 175 | 12.0 | 15.9 | 15.5 | 2594.6 |
| Sun Sear | 0 | 0.00 | 201.4 | 0.00 | 438.4 | 0.00 | 1833.8 | 0.00 | 710 | 0.00 | 3.48 | - | 2473.6 |
| Dawnlight | 0 | 0.00 | 1274.1 | 440.7 | 1416.1 | 0.00 | 751.0 | 573.4 | 561 | 24.0 | 6.13 | 42.3 | 2427.1 |
| Crusading Strikes | 21 | 0.00 | 1022.2 | 193.1 | 421.1 | 683.5 | 2712.9 | 982.6 | 170 | 62.0 | 24.4 | 30.0 | 2297.0 |
| Consecration | 0 | 0.00 | 81.7 | 0.00 | 238.5 | 0.00 | 879.2 | 0.00 | 690 | 0.00 | 1.74 | - | 1199.4 |
| Light Within | 0 | 0.00 | 865.8 | 1261.6 | 1050.6 | 1057.9 | 4193.2 | 2939.9 | 79 | 68.0 | 77.3 | 77.3 | 850.1 |
| Wake of Ashes | 1 | 1.00 | 59.1 | 25.3 | 294.9 | 155.7 | 1156.9 | 547.3 | 54 | 16.0 | 28.0 | 45.5 | 782.7 |
| Blade of Justice | 3 | 7.00 | 771.9 | 513.1 | 424.1 | 295.7 | 1612.4 | 1230.0 | 139 | 130.0 | 20.2 | 15.7 | 769.7 |
| Shield of Vengeance | 0 | 0.00 | 23.4 | 0.00 | 70.3 | 0.00 | 281.4 | 0.00 | 16 | 0.00 | 23.5 | - | 375.2 |
| Rune of Critical Mass | 0 | 0.00 | 16.0 | 0.00 | 31.4 | 0.00 | 94.2 | 0.00 | 13 | 0.00 | 10.9 | - | 141.7 |
| Void Eruption | 0 | 0.00 | 30.1 | 21.9 | 67.1 | 56.6 | 292.9 | 195.2 | 61 | 41.0 | 6.40 | 6.67 | 116.5 |
| Acidbrood Scourge | 0 | 0.00 | 29.1 | 18.3 | 77.2 | 48.9 | 196.1 | 134.9 | 33 | 23.0 | 9.16 | 8.79 | 100.3 |
| Devour Morsel | 0 | 0.00 | 60.4 | 130.6 | 25.2 | 0.00 | 111.7 | 38.7 | 12 | 8.00 | 16.4 | 21.2 | 28.0 |
| Divine Toll | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Steed | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Burn Incense | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avenging Wrath | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rebuke | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Protection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Venomfang | 0 | 0.00 | 7.68 | 19.7 | 0.00 | 17.0 | 42.6 | 19.5 | 24 | 32.0 | 2.09 | 1.76 | -5.92 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 6.66 | 1.71 | 2.22 | 3.42 | 6.56 | 12 | 42.0 | 0.43 | 0.37 | -10.3 |
| Final Verdict | 4 | 5.00 | 538.5 | 392.8 | 0.00 | 0.00 | 0.00 | 172.2 | 4 | 5.00 | 134.6 | 113.0 | -26.5 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 22.6 | 11.9 | 5.65 | 5.93 | 17.0 | 3 | 8.00 | 5.93 | 5.65 | -27.4 |
| Venomfang Burst | 0 | 0.00 | 20.4 | 31.4 | 70.4 | 82.0 | 233.5 | 267.9 | 75 | 93.0 | 4.32 | 4.10 | -57.1 |
| Perfected Guillotine | 0 | 0.00 | 64.4 | 115.3 | 0.00 | 136.8 | 53.5 | 52.4 | 2 | 4.00 | 58.9 | 76.1 | -186.6 |
| Judgment | 2 | 2.00 | 123.2 | 164.2 | 33.7 | 186.7 | 292.2 | 482.3 | 10 | 26.0 | 44.9 | 32.0 | -384.0 |
| Expurgation | 0 | 0.00 | 270.3 | 318.6 | 651.2 | 911.5 | 2285.0 | 2724.8 | 193 | 167.0 | 16.6 | 23.7 | -748.4 |
| Divine Arbiter | 0 | 0.00 | 810.5 | 937.4 | 831.0 | 1247.2 | 3617.7 | 4244.0 | 64 | 58.0 | 82.2 | 110.8 | -1169.5 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log | 1 Keen-Eyed Striker | Sap | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 3 Thornclaw Gatherer | Slice and Dice, Backstab, Shuriken Storm x2 | 0.00 | 0.00 | 324.5 | 5 |
| -5 | log | 1 Earthwhisper Tender | Gather Berries, Stealth, Tricks of the Trade, Shadowstep, Shadowstrike | 0.00 | 0.00 | 174.7 | 4 |
| -5 | ours |  | Feint | 0.00 | 0.00 | 22.2 | 4 |
| 0 | log | 1 Earthwhisper Tender, 1 Spirit of Hunger | Backstab, Shuriken Storm x2, Backstab | 87.5 | 41.4 | 280.2 | 8 |
| 0 | ours |  | Potion of Recklessness | 0.00 | 0.00 | 0.00 | 0 |
| 5 | log | 3 Spirit of Hunger | Backstab, Potion of Recklessness, Goremaw's Bite, Shadow Blades, Shadow Dance, Voracious Heart of Ula'tek, Secret Technique x2, Shuriken Storm x2 | 2390.7 | 867.8 | 11.4k | 17 |
| 5 | ours | 2 Starvation Effigy, 1 Earthwhisper Tender, 1 Spirit of Hunger | Shuriken Toss, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Feint, Secret Technique, Shuriken Storm | 1279.2 | 2471.9 | 8726.2 | 17 |
| 10 | log | 1 Spirit of Hunger | Coup de Grace, Cloak of Shadows, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Black Powder | 3383.3 | 1927.3 | 15.2k | 18 |
| 10 | ours | 2 Starvation Effigy, 2 Spirit of Hunger | Stoneform, Crimson Vial, Black Powder, Shuriken Storm, Coup de Grace, Feint, Shuriken Storm | 1611.4 | 1934.1 | 7213.3 | 17 |
| 15 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Kick, Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2 | 1763.2 | 2264.9 | 12.0k | 18 |
| 15 | ours | 5 Spirit of Hunger | Kick, Black Powder, Shadow Dance, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder, Tricks of the Trade | 1679.6 | 3686.8 | 11.5k | 16 |
| 20 | log | 2 Spirit of Hunger | Shadow Dance, Black Powder, Shuriken Storm x2, Secret Technique x2, Shuriken Storm x2, Coup de Grace | 3953.3 | 5247.4 | 17.8k | 14 |
| 20 | ours | 5 Territorial Matriarch | Shiv, Cloak of Shadows, Black Powder, Shuriken Storm, Coup de Grace, Shuriken Storm | 899.7 | 2225.3 | 7318.5 | 13 |
| 25 | log |  | Black Powder, Shuriken Storm x2, Black Powder x2, Shuriken Storm x2 | 1670.8 | 2196.4 | 5966.3 | 13 |
| 25 | ours | 4 Spirit of Hunger | Shuriken Storm, Backstab, Shadow Dance, Secret Technique, Shuriken Storm | 1230.2 | 1729.0 | 4757.7 | 13 |
| 30 | log |  | Feint, Black Powder x2, Shuriken Storm x2, Black Powder x2 | 0.00 | 1177.4 | 3903.5 | 12 |
| 30 | ours | 5 Spirit of Hunger | Black Powder, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 547.1 | 1399.5 | 4882.7 | 14 |
| 35 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Black Powder, Kick, Black Powder, Shuriken Storm x2, Feint | 0.00 | 426.1 | 1636.5 | 12 |
| 35 | ours | 4 Starvation Effigy, 1 Spirit of Hunger | Shuriken Storm, Black Powder, Feint, Black Powder, Evasion, Shuriken Storm x2 | 219.4 | 698.8 | 2151.2 | 14 |
| 40 | log | 2 Earthwhisper Tender | Black Powder, Shadowstep, Shadow Dance, Shuriken Storm x2, Secret Technique x2, Shuriken Storm x2, Black Powder | 0.00 | 1447.0 | 5579.8 | 12 |
| 40 | ours | 3 Spirit of Hunger, 1 Starvation Effigy | Shuriken Storm, Kick, Secret Technique, Feint, Shuriken Storm, Black Powder | 487.1 | 1000.8 | 2903.7 | 14 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.2k | 6641.6 | 12.5k | 11.9k | 62.5k | 38.9k | - | - | - | - | 30.8k |
| Black Powder | 8 | 5.00 | 641.3 | 324.0 | 1929.4 | 1186.4 | 8790.1 | 4158.6 | 123 | 74.0 | 92.4 | 76.6 | 5691.7 |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1622.5 | 615.0 | 1572.6 | 1144.7 | 7809.7 | 4007.1 | 29 | 28.0 | 379.5 | 206.0 | 5238.0 |
| Secret Technique | 4 | 2.00 | 1959.3 | 781.1 | 1626.8 | 1505.8 | 8419.4 | 5090.6 | 82 | 83.0 | 146.4 | 88.9 | 4627.9 |
| Shadow Blades | 1 | 1.00 | 1453.4 | 585.6 | 1553.7 | 1124.0 | 7272.5 | 4227.2 | 726 | 503.0 | 14.2 | 11.8 | 4342.8 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 585.0 | 264.2 | 1492.5 | 1096.1 | 5644.5 | 3372.3 | 93 | 73.0 | 83.0 | 64.8 | 2989.4 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 377.4 | 167.1 | 905.0 | 480.7 | 3318.0 | 1583.6 | 123 | 73.0 | 37.4 | 30.6 | 2369.1 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2137.6 | 1421.8 | 0.00 | 1419.8 | 4275.2 | 1420.4 | 48 | 750.0 | 133.6 | 5.68 | 2150.8 |
| Nimble Flurry | 0 | 0.00 | 0.00 | 557.3 | 1491.5 | 1978.4 | 9339.2 | 6628.9 | 722 | 805.0 | 15.0 | 11.4 | 1666.2 |
| Lingering Shadow | 0 | 0.00 | 505.1 | 200.9 | 905.7 | 723.6 | 3389.7 | 2395.6 | 371 | 196.0 | 12.9 | 16.9 | 1480.4 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1511.4 | 400.7 | 0.00 | 0.00 | 0.00 | 508.6 | 12 | 12.0 | 126.0 | 75.8 | 602.2 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 847.9 | 251.4 | 0.00 | 0.00 | 0.00 | 228.8 | 2 | 2.00 | 423.9 | 240.1 | 367.6 |
| Rune of Critical Mass | 0 | 0.00 | 11.8 | 0.00 | 22.9 | 0.00 | 121.5 | 0.00 | 18 | 0.00 | 8.68 | - | 156.2 |
| Goremaw's Bite | 1 | 1.00 | 221.0 | 178.2 | 0.00 | 178.6 | 432.7 | 179.0 | 36 | 42.0 | 18.2 | 12.8 | 118.0 |
| Devour Morsel | 0 | 0.00 | 117.3 | 124.2 | 14.2 | 0.00 | 101.3 | 13.6 | 13 | 7.00 | 17.9 | 19.7 | 95.0 |
| Backstab | 3 | 1.00 | 42.3 | 11.2 | 0.00 | 0.00 | 32.9 | 0.00 | 3 | 1.00 | 25.1 | 11.2 | 64.0 |
| Rune of Lingering | 0 | 0.00 | 2.97 | 4.24 | 2.97 | 0.00 | 5.93 | 3.18 | 32 | 21.0 | 0.37 | 0.35 | 4.45 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 11.3 | 5.93 | 0.00 | 11.9 | 11.3 | 4 | 4.00 | 5.93 | 5.65 | 1.11 |
| Cloak of Shadows | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shuriken Toss | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.75 | 0 | 1.00 | - | 0.75 | -0.75 |
| Shiv | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 14.4 | 0 | 1.00 | - | 14.4 | -14.4 |
| Instant Poison | 0 | 0.00 | 44.8 | 35.3 | 21.6 | 41.9 | 98.3 | 113.9 | 174 | 174.0 | 0.95 | 1.10 | -26.4 |
| Acidbrood Scourge | 0 | 0.00 | 18.2 | 16.6 | 56.2 | 57.1 | 152.4 | 197.1 | 26 | 28.0 | 8.73 | 9.67 | -43.9 |
| Breath of Corruption | 0 | 0.00 | 0.00 | 17.2 | 0.00 | 0.00 | 36.1 | 112.2 | 2 | 4.00 | 18.0 | 32.3 | -93.3 |
| Void Eruption | 0 | 0.00 | 9.95 | 21.6 | 36.1 | 71.0 | 157.1 | 205.6 | 29 | 41.0 | 7.00 | 7.27 | -95.0 |
| Unseen Blade | 0 | 0.00 | 370.5 | 0.00 | 0.00 | 0.00 | 0.00 | 480.2 | 8 | 6.00 | 46.3 | 80.0 | -109.7 |
| Auto Attack | 0 | 0.00 | 418.8 | 280.7 | 0.00 | 66.6 | 17.0 | 272.8 | 106 | 100.0 | 4.11 | 6.20 | -184.4 |
| Lashe Macabre | 0 | 0.00 | 83.9 | 107.6 | 185.2 | 0.00 | 425.8 | 790.2 | 12 | 13.0 | 57.9 | 69.1 | -203.0 |
| Shuriken Storm | 20 | 9.00 | 260.4 | 264.6 | 683.9 | 795.8 | 2642.1 | 2909.3 | 149 | 118.0 | 24.1 | 33.6 | -383.3 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours |  | Chain Heal, Riptide x2 | 0.00 | 0.00 | 0.00 | 0 |
| -5 | log |  | Riptide | 0.00 | 0.00 | 0.00 | 0 |
| -5 | ours |  | Wind Shear, Unleash Life | 0.00 | 0.00 | 0.00 | 0 |
| 0 | log |  | Surging Totem, Unleash Life, Healing Stream Totem, Chain Heal, Riptide, Nature's Swiftness, Stormstream Totem, Chain Heal | 0.00 | 0.00 | 235.1 | 8 |
| 0 | ours | 1 Territorial Matriarch | Nature's Swiftness, Chain Lightning, Riptide, Heroism, Stoneform | 0.00 | 0.00 | 146.5 | 3 |
| 5 | log | 1 Earthwhisper Tender | Totemic Projection, Heroism, Wind Shear, Chain Heal, Riptide, Healing Stream Totem, Chain Heal | 137.2 | 84.1 | 609.6 | 14 |
| 5 | ours |  | Riptide, Surging Totem, Chain Heal, Stormstream Totem | 0.00 | 45.2 | 157.5 | 9 |
| 10 | log | 1 Thornclaw Gatherer | Chain Lightning, Riptide, Healing Wave x2 | 35.4 | 84.1 | 646.4 | 18 |
| 10 | ours |  | Healing Tide Totem, Riptide, Healing Stream Totem, Chain Heal, Healing Wave | 0.00 | 94.5 | 363.4 | 12 |
| 15 | log |  | Purify Spirit, Riptide, Healing Wave, Totemic Projection, Stormstream Totem, Chain Heal | 50.5 | 102.6 | 320.8 | 10 |
| 15 | ours | 1 Spirit of Hunger | Chain Lightning | 31.8 | 64.0 | 398.1 | 15 |
| 20 | log |  | Unleash Life, Healing Stream Totem, Chain Heal | 0.00 | 182.4 | 694.9 | 10 |
| 20 | ours | 2 Spirit of Hunger | Chain Lightning x2, Healing Stream Totem, Riptide | 319.8 | 171.4 | 810.2 | 13 |
| 25 | log |  | Riptide, Surging Totem, Healing Tide Totem, Chain Heal, Healing Wave | 26.2 | 117.8 | 633.4 | 13 |
| 25 | ours |  | Riptide, Unleash Life, Chain Heal, Healing Wave x2 | 76.7 | 158.8 | 586.8 | 13 |
| 30 | log | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Chain Lightning x2, Capacitor Totem, Riptide, Totemic Projection | 0.00 | 130.5 | 1086.1 | 12 |
| 30 | ours |  | Healing Wave, Chain Heal x2 | 0.00 | 79.5 | 155.5 | 8 |
| 35 | log |  | Healing Wave, Riptide, Healing Stream Totem, Chain Heal | 0.00 | 204.5 | 469.0 | 12 |
| 35 | ours |  | Riptide, Surging Totem, Riptide, Purify Spirit, Spiritwalker's Grace, Liquid Luster, Spirit Link Totem | 0.00 | 84.0 | 98.0 | 9 |
| 40 | log |  | Riptide, Unstable Felheart Crystal, Healing Wave, Unleash Life | 0.00 | 252.4 | 601.6 | 11 |
| 40 | ours |  | Healing Stream Totem, Chain Heal x3 | 112.5 | 199.5 | 573.8 | 13 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 249.3 | 428.2 | 571.0 | 533.9 | 3021.9 | 2352.5 | - | - | - | - | 527.6 |
| Acid Rain | 0 | 0.00 | 249.3 | 172.8 | 571.0 | 533.9 | 2866.2 | 1694.8 | 165 | 105.0 | 22.3 | 22.9 | 1285.0 |
| Auto Attack | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.60 | 0.00 | 1 | 0.00 | 0.60 | - | 0.60 |
| Nature's Swiftness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 7 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 3 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wind Shear | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 5 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Tide Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 4 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Lightning | 1 | 4.00 | 0.00 | 255.4 | 0.00 | 0.00 | 155.1 | 657.7 | 3 | 12.0 | 51.7 | 76.1 | -758.0 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | Keen-Eyed Striker k | others k | struck |
|---|---|---|---|---|---|---|---|
| -10 | log |  | Sweeping Strikes | 0.00 | 0.00 | 0.00 | 0 |
| -10 | ours | 3 Thornclaw Gatherer | Execute, Battle Stance, Cleave, Overpower | 0.00 | 0.00 | 943.9 | 5 |
| -5 | log | 2 Earthwhisper Tender | Overpower, Pummel | 0.00 | 0.00 | 155.8 | 2 |
| -5 | ours | 3 Thornclaw Gatherer | Overpower, Cleave, Mortal Strike | 0.00 | 0.00 | 1361.1 | 6 |
| 0 | log | 2 Earthwhisper Tender | Execute, Cleave, Overpower | 0.00 | 138.5 | 795.3 | 6 |
| 0 | ours | 1 Earthwhisper Tender, 1 Spirit of Hunger | Potion of Recklessness, Avatar, Cleave, Colossus Smash, Bladestorm | 285.7 | 306.3 | 929.0 | 17 |
| 5 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Cleave, Overpower, Mortal Strike, Battle Stance, Cleave, Potion of Recklessness, Slam | 886.8 | 304.1 | 2924.8 | 17 |
| 5 | ours | 2 Spirit of Hunger, 1 Starvation Effigy | Cleave, Execute, Die by the Sword, Execute | 1366.6 | 1471.3 | 5899.8 | 17 |
| 10 | log | 3 Spirit of Hunger | Avatar, Colossus Smash, Execute, Cleave, Die by the Sword, Bladestorm, Mortal Strike x2 | 1620.8 | 1272.7 | 5676.5 | 18 |
| 10 | ours | 4 Starvation Effigy, 3 Spirit of Hunger | Shadowmeld, Cleave, Overpower, Mortal Strike, Cleave, Execute, Overpower, Cleave | 1075.8 | 2009.1 | 6866.4 | 17 |
| 15 | log | 6 Spirit of Hunger, 1 Earthwhisper Tender | Mortal Strike, Pummel, Mortal Strike x2, Execute, Cleave, Overpower, Execute | 2829.2 | 1697.3 | 7945.5 | 18 |
| 15 | ours | 5 Spirit of Hunger | Overpower, Mortal Strike, Cleave, Sweeping Strikes, Overpower x2 | 729.1 | 1225.9 | 2868.2 | 16 |
| 20 | log | 4 Spirit of Hunger | Cleave, Overpower, Execute, Sweeping Strikes, Cleave, Mortal Strike, Execute | 1911.8 | 2117.3 | 5593.7 | 14 |
| 20 | ours | 2 Territorial Matriarch, 1 Thornclaw Gatherer | Cleave, Execute, Pummel, Bladestorm | 413.5 | 1708.8 | 4089.2 | 13 |
| 25 | log | 3 Spirit of Hunger | Cleave, Execute, Overpower, Cleave, Bladestorm, Mortal Strike | 1547.1 | 1534.4 | 3766.6 | 13 |
| 25 | ours | 6 Spirit of Hunger | Cleave, Defensive Stance, Mortal Strike, Heroic Strike, Spell Reflection, Cleave, Rallying Cry, Overpower, Cleave | 1383.9 | 995.8 | 3565.1 | 13 |
| 30 | log | 3 Thornclaw Gatherer, 3 Territorial Matriarch, 1 Earthwhisper Tender | Mortal Strike x2, Pummel, Mortal Strike x2, Cleave, Execute, Overpower, Cleave | 0.00 | 1901.4 | 6137.2 | 12 |
| 30 | ours | 6 Spirit of Hunger | Execute x2, Cleave, Colossus Smash, Impending Victory, Execute | 1213.7 | 780.9 | 2744.4 | 14 |
| 35 | log | 4 Territorial Matriarch | Execute, Overpower, Cleave, Mortal Strike, Execute, Spell Reflection, Cleave | 0.00 | 1511.1 | 4730.8 | 12 |
| 35 | ours | 5 Starvation Effigy, 1 Thornclaw Gatherer | Cleave, Overpower x2, Cleave, Execute, Bladestorm | 384.4 | 1127.3 | 4562.3 | 14 |
| 40 | log | 3 Territorial Matriarch | Overpower, Heroic Leap, Execute, Colossus Smash, Cleave, Execute | 0.00 | 475.6 | 3448.2 | 12 |
| 40 | ours | 1 Spirit of Hunger | Battle Stance, Cleave | 1111.0 | 1215.4 | 3803.2 | 14 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | Keen-Eyed Striker log | Keen-Eyed Striker ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 8795.8 | 4970.0 | 6919.0 | 7366.3 | 26.4k | 23.1k | - | - | - | - | 6645.8 |
| Reap the Storm | 0 | 0.00 | 509.6 | 448.8 | 1824.4 | 1393.6 | 6364.8 | 5211.9 | 99 | 91.0 | 87.9 | 77.5 | 1644.5 |
| Execute | 8 | 4.00 | 1176.8 | 324.6 | 163.7 | 0.00 | 1223.5 | 997.2 | 16 | 8.00 | 160.3 | 165.2 | 1242.3 |
| Bladestorm | 2 | 2.00 | 428.4 | 332.4 | 1498.6 | 2059.8 | 5876.5 | 4562.0 | 196 | 193.0 | 39.8 | 36.0 | 849.3 |
| Slayer's Strike | 0 | 0.00 | 1567.1 | 566.9 | 0.00 | 0.00 | 0.00 | 284.0 | 12 | 9.00 | 130.6 | 94.5 | 716.2 |
| Venomfang Burst | 0 | 0.00 | 35.2 | 15.8 | 121.1 | 42.2 | 452.2 | 154.4 | 119 | 45.0 | 5.11 | 4.72 | 396.2 |
| Rune of Critical Mass | 0 | 0.00 | 21.6 | 0.00 | 82.5 | 0.00 | 258.9 | 0.00 | 28 | 0.00 | 13.0 | - | 363.0 |
| Mortal Strike | 8 | 3.00 | 1156.3 | 520.6 | 0.00 | 330.3 | 253.2 | 237.6 | 10 | 10.0 | 141.0 | 108.8 | 321.0 |
| Concussive Slam | 0 | 0.00 | 0.00 | 52.9 | 378.6 | 280.8 | 1349.4 | 1110.9 | 115 | 123.0 | 15.0 | 11.7 | 283.3 |
| Colossus Smash | 1 | 1.00 | 31.4 | 0.00 | 91.0 | 47.4 | 379.4 | 181.5 | 18 | 6.00 | 27.9 | 38.2 | 272.8 |
| Slam | 1 | 0.00 | 494.2 | 252.8 | 226.4 | 241.7 | 362.2 | 340.5 | 12 | 9.00 | 90.2 | 92.8 | 247.7 |
| Acidbrood Scourge | 0 | 0.00 | 33.7 | 22.5 | 89.2 | 67.4 | 355.2 | 149.3 | 46 | 25.0 | 10.4 | 9.57 | 239.0 |
| Deep Wounds | 0 | 0.00 | 588.2 | 296.3 | 47.7 | 181.2 | 517.6 | 473.1 | 104 | 132.0 | 11.1 | 7.20 | 202.9 |
| Perfected Guillotine | 0 | 0.00 | 122.0 | 131.7 | 35.5 | 134.6 | 335.6 | 38.0 | 6 | 3.00 | 82.2 | 101.4 | 188.8 |
| Cleave | 9 | 9.00 | 320.1 | 241.6 | 1051.6 | 1028.3 | 3817.9 | 3786.8 | 107 | 110.0 | 48.5 | 46.0 | 132.9 |
| Rend | 0 | 0.00 | 113.6 | 97.6 | 270.2 | 280.9 | 1132.3 | 1046.3 | 181 | 211.0 | 8.38 | 6.75 | 91.3 |
| Venomfang | 0 | 0.00 | 27.1 | 25.2 | 18.0 | 9.23 | 40.4 | 32.1 | 38 | 31.0 | 2.25 | 2.15 | 18.9 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 4.24 | 1.85 | 0.00 | 11.9 | 6.71 | 38 | 31.0 | 0.36 | 0.35 | 2.83 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 11.3 | 5.93 | 0.00 | 29.0 | 22.1 | 6 | 6.00 | 5.83 | 5.56 | 1.61 |
| Pummel | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroic Strike | 0 | 1.00 | 872.7 | 455.4 | 0.00 | 249.1 | 827.5 | 997.8 | 6 | 8.00 | 283.4 | 212.8 | -2.00 |
| Charge | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 3.25 | 0 | 1.00 | - | 3.25 | -3.25 |
| Auto Attack | 0 | 0.00 | 636.9 | 457.1 | 0.00 | 0.00 | 64.7 | 272.6 | 18 | 21.0 | 39.0 | 34.7 | -28.1 |
| Void Eruption | 0 | 0.00 | 9.29 | 15.6 | 46.4 | 55.4 | 192.7 | 225.5 | 36 | 46.0 | 6.90 | 6.45 | -48.1 |
| Overpower | 5 | 6.00 | 651.7 | 612.6 | 224.7 | 106.8 | 497.1 | 763.6 | 10 | 12.0 | 137.3 | 123.6 | -109.4 |
| Dreadnaught | 0 | 0.00 | 0.00 | 84.3 | 741.4 | 857.5 | 2022.0 | 2199.5 | 89 | 99.0 | 31.0 | 31.7 | -378.0 |


