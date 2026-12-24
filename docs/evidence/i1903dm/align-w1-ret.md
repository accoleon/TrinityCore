# mplus-compare: GLnc8tjfHygRvNd4#13 against w1

Command: `mplus-compare align --ref 27217303 --level 24 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dm/w1/bots-events.sqlite.zst --party aa,ac --on 245855 --out /tmp/dm/al/w1-ret`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 300 s of the key, pets with their owner
- source: abilities: seconds 0 to 29, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Spirit of Hunger | log | 29.3 | 0.00 | 29.3 | 29.3 | 41.6k |
| Spirit of Hunger | w1 run 5 aa | 28.5 | 0.00 | 36.0 | 36.0 | 41.2k |
| Spirit of Hunger | w1 run 5 ac | 29.0 | 0.00 | 37.9 | 37.9 | 42.1k |

### first damage after the pull (the first damage of each side from 0 to 300 s of the key)

| spec | side | key s | s after the pull | creature struck | tank had struck it |
|---|---|---|---|---|---|
| Druid-Guardian | log | 20.9 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w1 run 5 aa | 12.9 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w1 run 5 ac | 13.1 | 0.0 | Thornclaw Gatherer | - |
| Paladin-Retribution | log | 34.3 | 13.4 | Spirit of Hunger | yes |
| Paladin-Retribution | w1 run 5 aa | 22.5 | 9.5 | Earthwhisper Tender | yes |
| Paladin-Retribution | w1 run 5 ac | 24.9 | 11.8 | Curious Yearling | yes |
| Rogue-Subtlety | log | 28.3 | 7.4 | Earthwhisper Tender | yes |
| Rogue-Subtlety | w1 run 5 aa | 19.9 | 7.0 | Thornclaw Gatherer | yes |
| Rogue-Subtlety | w1 run 5 ac | 18.9 | 5.8 | Thornclaw Gatherer | yes |
| Shaman-Restoration | log | 31.6 | 10.7 | Thornclaw Gatherer | yes |
| Shaman-Restoration | w1 run 5 aa | 24.9 | 12.0 | Territorial Matriarch | yes |
| Shaman-Restoration | w1 run 5 ac | 22.5 | 9.5 | Thornclaw Gatherer | yes |
| Warrior-Arms | log | 28.9 | 7.9 | Thornclaw Gatherer | yes |
| Warrior-Arms | w1 run 5 aa | 14.1 | 1.2 | Thornclaw Gatherer | yes |
| Warrior-Arms | w1 run 5 ac | 18.6 | 5.5 | Thornclaw Gatherer | yes |

### damage in the first 35 s after the first hit on Spirit of Hunger

| member | side | all k | on Spirit of Hunger k |
|---|---|---|---|
| party | log | 262.4k | 41.6k |
| party | w1 run 5 aa | 252.2k | 40.6k |
| party | w1 run 5 ac | 252.8k | 40.2k |
| Druid-Guardian | log | 32.6k | 2776.3 |
| Druid-Guardian | w1 run 5 aa | 53.9k | 4510.3 |
| Druid-Guardian | w1 run 5 ac | 50.2k | 4940.6 |
| Paladin-Retribution | log | 80.5k | 16.5k |
| Paladin-Retribution | w1 run 5 aa | 71.2k | 15.0k |
| Paladin-Retribution | w1 run 5 ac | 75.0k | 14.8k |
| Rogue-Subtlety | log | 93.5k | 13.2k |
| Rogue-Subtlety | w1 run 5 aa | 69.9k | 10.8k |
| Rogue-Subtlety | w1 run 5 ac | 76.1k | 9881.0 |
| Shaman-Restoration | log | 5177.2 | 249.3 |
| Shaman-Restoration | w1 run 5 aa | 3413.4 | 243.1 |
| Shaman-Restoration | w1 run 5 ac | 3967.8 | 599.9 |
| Warrior-Arms | log | 50.6k | 8795.8 |
| Warrior-Arms | w1 run 5 aa | 53.7k | 10.2k |
| Warrior-Arms | w1 run 5 ac | 47.6k | 9899.8 |

### Spirit of Hunger: its death and casts, seconds after the first hit on it

| side | first hit, key s | died |
|---|---|---|
| log | 29.3 | 29.4 |
| w1 run 5 aa | 28.5 | 36.0 |
| w1 run 5 ac | 29.0 | 37.9 |

### target changes by the auto attack, key seconds

| spec | side | s | changes a min | back to the earlier a min | interrupts | off the swing target | swings turned to it |
|---|---|---|---|---|---|---|---|
| Druid-Guardian | log | 0-300 | 6.6 | 2.5 | 7 | 6 | 1 |
| Druid-Guardian | w1 run 5 aa | 0-300 | 10.4 | 4.0 | 2 | 2 | 1 |
| Rogue-Subtlety | log | 0-300 | 1.9 | 0.3 | 9 | 6 | 0 |
| Rogue-Subtlety | w1 run 5 aa | 0-300 | 12.0 | 7.1 | 2 | 1 | 0 |
| Warrior-Arms | log | 0-300 | 5.2 | 1.2 | 10 | 8 | 0 |
| Warrior-Arms | w1 run 5 aa | 0-300 | 11.6 | 5.5 | 1 | 1 | 0 |
| Druid-Guardian | log | 0-300 | 6.6 | 2.5 | 7 | 6 | 1 |
| Druid-Guardian | w1 run 5 ac | 0-300 | 10.6 | 4.6 | 2 | 2 | 0 |
| Rogue-Subtlety | log | 0-300 | 1.9 | 0.3 | 9 | 6 | 0 |
| Rogue-Subtlety | w1 run 5 ac | 0-300 | 12.7 | 8.5 | 1 | 1 | 0 |
| Warrior-Arms | log | 0-300 | 5.2 | 1.2 | 10 | 8 | 0 |
| Warrior-Arms | w1 run 5 ac | 0-300 | 11.2 | 6.3 | 1 | 1 | 0 |

### our target changes by the reason of the target row before them

| spec | side | reason | changes |
|---|---|---|---|
| Druid-Guardian | w1 run 5 aa | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 7 |
| Druid-Guardian | w1 run 5 aa | drop: it died | 3 |
| Druid-Guardian | w1 run 5 aa | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 2 |
| Druid-Guardian | w1 run 5 aa | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 1 |
| Rogue-Subtlety | w1 run 5 aa | no target row | 8 |
| Rogue-Subtlety | w1 run 5 aa | drop: it switches to X (attack: the controller's focus order N) | 6 |
| Rogue-Subtlety | w1 run 5 aa | drop: it brings a caster into the stack | 1 |
| Rogue-Subtlety | w1 run 5 aa | drop: it died | 1 |
| Rogue-Subtlety | w1 run 5 aa | drop: it is out of the reach of the chained pull's wait point | 1 |
| Warrior-Arms | w1 run 5 aa | no target row | 8 |
| Warrior-Arms | w1 run 5 aa | drop: it switches to X (attack: the controller's focus order N) | 5 |
| Warrior-Arms | w1 run 5 aa | drop: X is in reach of the held spot | 2 |
| Warrior-Arms | w1 run 5 aa | drop: it is out of the reach of the chained pull's wait point | 2 |
| Druid-Guardian | w1 run 5 ac | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 8 |
| Druid-Guardian | w1 run 5 ac | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 2 |
| Druid-Guardian | w1 run 5 ac | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 2 |
| Druid-Guardian | w1 run 5 ac | drop: it died | 1 |
| Druid-Guardian | w1 run 5 ac | no target row | 1 |
| Rogue-Subtlety | w1 run 5 ac | no target row | 12 |
| Rogue-Subtlety | w1 run 5 ac | drop: it switches to X (attack: the controller's focus order N) | 3 |
| Rogue-Subtlety | w1 run 5 ac | drop: it is out of the reach of the chained pull's wait point | 2 |
| Rogue-Subtlety | w1 run 5 ac | drop: X is in reach of the held spot | 1 |
| Warrior-Arms | w1 run 5 ac | no target row | 6 |
| Warrior-Arms | w1 run 5 ac | drop: X is in reach of the held spot | 4 |
| Warrior-Arms | w1 run 5 ac | drop: it switches to X (attack: the controller's focus order N) | 3 |
| Warrior-Arms | w1 run 5 ac | drop: it brings a caster into the stack | 1 |
| Warrior-Arms | w1 run 5 ac | drop: it cannot be struck now | 1 |
| Warrior-Arms | w1 run 5 ac | drop: the controller's focus order N | 1 |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| Druid-Guardian | log | 27.2k | 2776.3 | 6 | 0.50 | Spirit of Hunger 50%, Starvation Effigy 33%, Keen-Eyed Striker 17% |
| Druid-Guardian | w1 run 5 aa | 45.7k | 3474.2 | 14 | 0.29 | Thornclaw Gatherer 50%, Spirit of Hunger 29%, Keen-Eyed Striker 14% |
| Druid-Guardian | w1 run 5 ac | 42.3k | 4068.2 | 14 | 0.57 | Spirit of Hunger 57%, Territorial Matriarch 21%, Thornclaw Gatherer 14% |
| Paladin-Retribution | log | 71.3k | 16.5k | 18 | 0.89 | Spirit of Hunger 89%, Warding Incense 6%, Earthwhisper Tender 6% |
| Paladin-Retribution | w1 run 5 aa | 62.0k | 14.0k | 13 | 0.77 | Spirit of Hunger 77%, Thornclaw Gatherer 23% |
| Paladin-Retribution | w1 run 5 ac | 62.9k | 13.5k | 11 | 0.82 | Spirit of Hunger 82%, Thornclaw Gatherer 18% |
| Rogue-Subtlety | log | 88.2k | 13.2k | 6 | 0.83 | Spirit of Hunger 83%, Earthwhisper Tender 17% |
| Rogue-Subtlety | w1 run 5 aa | 66.3k | 10.4k | 13 | 0.62 | Spirit of Hunger 62%, Earthwhisper Tender 31%, Territorial Matriarch 8% |
| Rogue-Subtlety | w1 run 5 ac | 69.0k | 9205.9 | 10 | 1.00 | Spirit of Hunger 100% |
| Shaman-Restoration | log | 3842.2 | 249.3 | 2 | 0.00 | Earthwhisper Tender 50%, Thornclaw Gatherer 50% |
| Shaman-Restoration | w1 run 5 aa | 2513.7 | 92.6 | 0 | 0.00 |  |
| Shaman-Restoration | w1 run 5 ac | 3575.3 | 519.0 | 1 | 0.00 | Keen-Eyed Striker 100% |
| Warrior-Arms | log | 42.1k | 8795.8 | 9 | 0.67 | Spirit of Hunger 67%, Earthwhisper Tender 33% |
| Warrior-Arms | w1 run 5 aa | 45.2k | 8614.8 | 10 | 0.90 | Spirit of Hunger 90%, Territorial Matriarch 10% |
| Warrior-Arms | w1 run 5 ac | 39.6k | 8576.2 | 12 | 0.67 | Spirit of Hunger 67%, Earthwhisper Tender 33% |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 3 Thornclaw Gatherer | Stampeding Roar, Moonfire x3 | 0.00 | 66.3 | 3 |
| -10 | ours | 1 Thornclaw Gatherer | Thrash | 0.00 | 454.6 | 8 |
| -10 | ours | 1 Thornclaw Gatherer | Thrash, Ironfur | 0.00 | 406.0 | 9 |
| -5 | log | 3 Earthwhisper Tender, 2 Territorial Matriarch, 1 Thornclaw Gatherer | Moonfire x2, Skull Bash x2, Thrash, Ironfur, Growl, Moonfire | 0.00 | 291.7 | 7 |
| -5 | ours | 2 Curious Yearling, 1 Thornclaw Gatherer | Ironfur, Swipe, Moonfire, Growl | 0.00 | 726.8 | 13 |
| -5 | ours | 1 Keen-Eyed Striker, 1 Thornclaw Gatherer | Thrash, Ironfur, Swipe | 0.00 | 738.0 | 13 |
| 0 | log | 3 Spirit of Hunger, 1 Keen-Eyed Striker | Moonfire, Barkskin, Thrash, Swipe, Moonfire, Lunar Beam x2 | 124.5 | 419.8 | 11 |
| 0 | ours | 2 Keen-Eyed Striker, 1 Spirit of Hunger | Ironfur, Thrash, Ironfur, Mangle, Frenzied Regeneration, Moonfire, Ironfur | 114.6 | 988.4 | 17 |
| 0 | ours | 2 Thornclaw Gatherer, 1 Territorial Matriarch | Ironfur, Thrash, Frenzied Regeneration, Ironfur, Mangle, Moonfire, Ironfur | 43.9 | 1285.6 | 17 |
| 5 | log | 1 Starvation Effigy | Ironfur, Thrash, Incarnation: Guardian of Ursoc, Liquid Luster, Wild Guardian, Voracious Heart of Ula'tek, Thrash, Ironfur, Swipe, Thrash, Ironfur, Mangle | 570.3 | 4163.1 | 18 |
| 5 | ours | 3 Spirit of Hunger, 1 Earthwhisper Tender, 1 Thornclaw Gatherer | Thrash, Ironfur, Lunar Beam, Skull Bash, Mangle, Incarnation: Guardian of Ursoc, Liquid Luster, Voracious Heart of Ula'tek, Ironfur, Thrash, Frenzied Regeneration, Ironfur | 491.7 | 3923.6 | 18 |
| 5 | ours | 3 Spirit of Hunger, 2 Territorial Matriarch | Thrash, Ironfur, Moonfire, Lunar Beam, Incarnation: Guardian of Ursoc, Liquid Luster, Voracious Heart of Ula'tek, Thrash, Ironfur, Mangle | 270.7 | 3125.7 | 16 |
| 10 | log | 1 Starvation Effigy | Ironfur, Thrash, Swipe, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur | 498.9 | 6537.2 | 18 |
| 10 | ours | 6 Thornclaw Gatherer | Thrash, Mangle, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur | 618.8 | 11.3k | 18 |
| 10 | ours | 5 Spirit of Hunger, 1 Curious Yearling | Thrash, Skull Bash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur, Mangle | 1081.1 | 10.5k | 16 |
| 15 | log | 3 Earthwhisper Tender, 2 Spirit of Hunger | Mangle, Skull Bash x2, Ironfur x2, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle | 533.1 | 5761.8 | 18 |
| 15 | ours | 3 Spirit of Hunger, 2 Starvation Effigy | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash | 876.8 | 11.3k | 18 |
| 15 | ours | 3 Starvation Effigy, 1 Thornclaw Gatherer | Ironfur, Thrash, Mangle, Ironfur, Frenzied Regeneration, Ironfur, Thrash, Mangle, Ironfur, Remove Corruption | 676.3 | 9795.7 | 17 |
| 20 | log | 1 Territorial Matriarch | Ironfur, Thrash, Frenzied Regeneration, Thrash, Ironfur, Soothe, Thrash, Ironfur | 416.2 | 4052.9 | 14 |
| 20 | ours | 5 Spirit of Hunger | Ironfur, Soothe, Thrash, Mangle, Ironfur, Frenzied Regeneration, Thrash, Ironfur, Thrash, Ironfur, Mangle | 744.3 | 8347.4 | 13 |
| 20 | ours | 4 Spirit of Hunger, 1 Starvation Effigy | Soothe, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 1070.4 | 7726.4 | 14 |
| 25 | log | 2 Spirit of Hunger | Remove Corruption, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 633.3 | 4640.3 | 13 |
| 25 | ours | 6 Spirit of Hunger | Ironfur, Thrash, Mangle, Ironfur x2, Thrash, Moonfire, Ironfur, Thrash, Mangle | 890.4 | 7060.7 | 13 |
| 25 | ours | 4 Spirit of Hunger | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Remove Corruption, Thrash, Ironfur | 960.8 | 6149.8 | 13 |
| 30 | log | 2 Thornclaw Gatherer | Ironfur, Mangle, Ironfur x2, Thrash, Frenzied Regeneration, Ironfur, Thrash, Moonfire, Ironfur | 0.00 | 4235.8 | 12 |
| 30 | ours | 5 Spirit of Hunger, 1 Earthwhisper Tender | Ironfur x2, Thrash, Mangle, Ironfur, Thrash, Ironfur, Frenzied Regeneration, Thrash, Skull Bash, Mangle | 773.8 | 6523.7 | 14 |
| 30 | ours | 3 Spirit of Hunger, 2 Thornclaw Gatherer, 1 Territorial Matriarch | Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 837.3 | 6591.4 | 14 |
| 35 | log | 3 Territorial Matriarch | Thrash, Moonfire, Ironfur, Thrash, Soothe, Ironfur x2, Thrash, Moonfire, Ironfur | 0.00 | 4560.6 | 12 |
| 35 | ours | 4 Earthwhisper Tender, 1 Spirit of Hunger | Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur | 111.2 | 6721.9 | 14 |
| 35 | ours | 3 Spirit of Hunger, 1 Earthwhisper Tender, 1 Keen-Eyed Striker | Mangle, Ironfur x2, Thrash, Mangle, Ironfur, Skull Bash, Thrash, Ironfur, Mangle | 533.5 | 5897.0 | 14 |
| 40 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Moonfire, Ironfur | 0.00 | 3705.9 | 12 |
| 40 | ours | 4 Territorial Matriarch, 1 Earthwhisper Tender | Mangle, Thrash, Ironfur, Mangle, Ironfur, Thrash, Frenzied Regeneration, Mangle, Ironfur | 0.00 | 3314.6 | 12 |
| 40 | ours | 5 Thornclaw Gatherer | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Frenzied Regeneration, Thrash, Ironfur | 0.00 | 5747.7 | 12 |
| 45 | log | 4 Earthwhisper Tender | Lunar Beam x2, Ironfur, Thrash, Mangle, Ironfur x2, Moonfire, Ironfur, Thrash | 0.00 | 3810.3 | 12 |
| 45 | ours | 4 Territorial Matriarch | Moonfire, Ironfur, Thrash, Lunar Beam, Mangle, Ironfur, Frenzied Regeneration | 0.00 | 2153.1 | 12 |
| 45 | ours | 4 Thornclaw Gatherer | Mangle, Moonfire, Ironfur, Moonfire, Ironfur, Lunar Beam, Frenzied Regeneration | 0.00 | 1700.0 | 12 |
| 50 | log | 2 Earthwhisper Tender | Frenzied Regeneration, Mangle, Ironfur, Moonfire, Ironfur x2, Thrash, Ironfur | 0.00 | 2960.6 | 12 |
| 50 | ours | 3 Keen-Eyed Striker, 1 Territorial Matriarch | Moonfire, Thrash, Ironfur, Moonfire, Ironfur, Mangle | 0.00 | 2914.3 | 11 |
| 50 | ours | 4 Thornclaw Gatherer | Thrash, Ironfur, Mangle, Moonfire, Ironfur, Thrash, Ironfur | 0.00 | 4504.5 | 11 |
| 55 | log | 4 Earthwhisper Tender, 2 Thornclaw Gatherer | Mangle, Ironfur, Moonfire, Ironfur, Moonfire, Barkskin, Thrash, Ironfur, Skull Bash x2, Mangle | 0.00 | 3456.5 | 12 |
| 55 | ours | 4 Keen-Eyed Striker | Moonfire, Ironfur, Thrash, Ironfur, Moonfire x2, Frenzied Regeneration | 0.00 | 2620.4 | 11 |
| 55 | ours | 4 Thornclaw Gatherer | Moonfire, Ironfur, Mangle, Ironfur, Moonfire, Thrash, Ironfur | 0.00 | 2597.7 | 10 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 2776.3 | 3771.2 | 24.4k | 40.2k | - | - | - | - | -16.8k |
| Swipe | 3 | 0.00 | 27.5 | 0.00 | 295.5 | 0.00 | 33 | 0.00 | 9.79 | - | 323.0 |
| Rune of Critical Mass | 0 | 0.00 | 25.4 | 0.00 | 285.0 | 0.00 | 25 | 0.00 | 12.4 | - | 310.5 |
| Auto Attack | 0 | 0.00 | 122.3 | 226.0 | 239.5 | 120.0 | 19 | 20.5 | 19.0 | 16.9 | 15.8 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.20 | 6.26 | 31.2 | 22.0 | 6 | 4.50 | 6.23 | 6.29 | 9.08 |
| Rampant Thorn | 0 | 0.00 | 105.1 | 90.6 | 1032.2 | 1041.7 | 253 | 258.0 | 4.50 | 4.39 | 4.94 |
| Rune of Lingering | 0 | 0.00 | 2.33 | 2.16 | 13.6 | 10.3 | 41 | 31.5 | 0.39 | 0.39 | 3.53 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 17 | 20.0 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Frenzied Regeneration | 1 | 2.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Remove Corruption | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Barkskin | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Void Eruption | 0 | 0.00 | 17.1 | 14.3 | 136.5 | 170.2 | 22 | 39.5 | 6.98 | 4.67 | -30.9 |
| Devour Morsel | 0 | 0.00 | 46.7 | 64.0 | 88.1 | 103.1 | 8 | 11.0 | 16.9 | 15.2 | -32.4 |
| Starsurge | 0 | 0.00 | 0.00 | 19.6 | 405.6 | 562.9 | 9 | 10.5 | 45.1 | 55.5 | -176.9 |
| Acidbrood Scourge | 0 | 0.00 | 16.6 | 31.3 | 223.4 | 447.3 | 29 | 70.5 | 8.28 | 6.79 | -238.6 |
| Boundless Moonlight | 0 | 0.00 | 0.00 | 13.8 | 0.00 | 239.7 | 0 | 6.50 | - | 39.0 | -253.5 |
| Lunar Beam | 2 | 1.00 | 347.7 | 251.8 | 934.3 | 1352.8 | 66 | 66.0 | 19.4 | 24.3 | -322.6 |
| Spirit's Wrath | 0 | 0.00 | 0.00 | 0.00 | 70.7 | 629.3 | 2 | 8.00 | 35.4 | 78.7 | -558.6 |
| Fury of Elune | 0 | 0.00 | 5.60 | 42.2 | 82.3 | 642.6 | 39 | 71.5 | 2.25 | 9.58 | -596.8 |
| Vicious Brambles | 0 | 0.00 | 56.7 | 122.5 | 176.9 | 944.2 | 37 | 73.5 | 6.32 | 14.5 | -833.0 |
| Moonfire | 2 | 2.00 | 286.5 | 424.4 | 3864.9 | 5694.9 | 264 | 344.0 | 15.7 | 17.8 | -1968.0 |
| Mangle | 7 | 10.5 | 396.3 | 697.0 | 1075.4 | 4170.6 | 21 | 37.5 | 70.1 | 129.8 | -3395.9 |
| Thrash | 14 | 14.0 | 1314.3 | 1765.3 | 15.4k | 24.0k | 397 | 434.5 | 42.2 | 59.4 | -9068.3 |

### Paladin-Retribution: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Earthwhisper Tender | Blade of Justice, Rebuke | 0.00 | 54.1 | 1 |
| -10 | ours | 1 Curious Yearling | Judgment | 0.00 | 0.00 | 0 |
| -5 | log |  |  | 0.00 | 0.00 | 0 |
| -5 | ours | 4 Earthwhisper Tender | Blade of Justice, Final Verdict, Judgment, Divine Storm | 0.00 | 677.0 | 7 |
| -5 | ours | 2 Thornclaw Gatherer, 1 Curious Yearling | Concentrated Silvermoon Health Potion, Blade of Justice, Eternal Flame, Blade of Justice, Divine Storm | 0.00 | 778.6 | 7 |
| 0 | log | 1 Warding Incense, 1 Spirit of Hunger | Burn Incense, Divine Steed, Judgment | 0.00 | 0.00 | 0 |
| 0 | ours | 1 Spirit of Hunger | Judgment | 0.00 | 56.8 | 3 |
| 0 | ours | 2 Thornclaw Gatherer, 1 Spirit of Hunger | Judgment, Rebuke, Divine Storm, Judgment | 0.00 | 522.9 | 9 |
| 5 | log | 6 Spirit of Hunger | Blade of Justice, Potion of Recklessness, Crusading Strikes, Divine Storm, Judgment, Crusading Strikes, Avenging Wrath, Execution Sentence, Voracious Heart of Ula'tek, Crusading Strikes, Wake of Ashes | 504.8 | 2841.7 | 17 |
| 5 | ours | 3 Thornclaw Gatherer, 2 Spirit of Hunger | Blade of Justice, Divine Storm, Light's Potential, Judgment, Divine Storm, Blade of Justice, Avenging Wrath, Voracious Heart of Ula'tek | 262.2 | 2322.1 | 18 |
| 5 | ours | 2 Spirit of Hunger | Blade of Justice, Divine Storm, Light's Potential | 247.0 | 1357.8 | 14 |
| 10 | log | 9 Spirit of Hunger, 1 Earthwhisper Tender | Final Verdict, Crusading Strikes, Divine Storm, Crusading Strikes, Divine Toll, Divine Protection, Divine Storm, Crusading Strikes, Rebuke, Final Verdict, Crusading Strikes, Hammer of Wrath, Crusading Strikes | 2873.7 | 14.7k | 18 |
| 10 | ours | 7 Spirit of Hunger | Execution Sentence, Wake of Ashes, Final Verdict, Divine Storm x2, Hammer of Wrath, Divine Storm | 1830.5 | 12.3k | 18 |
| 10 | ours | 6 Spirit of Hunger | Avenging Wrath, Execution Sentence, Voracious Heart of Ula'tek, Wake of Ashes, Final Verdict, Divine Storm, Hammer of Wrath, Divine Storm | 1672.7 | 9438.4 | 17 |
| 15 | log | 7 Spirit of Hunger | Divine Storm, Hammer of Wrath, Crusading Strikes, Divine Storm, Crusading Strikes, Divine Storm, Hammer of Wrath, Crusading Strikes, Divine Storm, Crusading Strikes, Final Verdict | 9148.7 | 16.7k | 18 |
| 15 | ours | 6 Spirit of Hunger | Final Verdict, Hammer of Wrath, Divine Storm, Final Verdict, Hammer of Wrath, Divine Storm | 2388.0 | 13.0k | 18 |
| 15 | ours | 7 Spirit of Hunger | Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm, Hammer of Wrath, Divine Storm, Blade of Justice | 2198.1 | 13.9k | 18 |
| 20 | log | 8 Spirit of Hunger | Crusading Strikes, Divine Storm, Blade of Justice, Crusading Strikes, Divine Storm, Crusading Strikes, Hammer of Wrath, Divine Storm, Crusading Strikes, Blade of Justice, Crusading Strikes | 1963.4 | 10.5k | 14 |
| 20 | ours | 6 Spirit of Hunger | Hammer of Wrath, Rebuke, Divine Storm, Blade of Justice, Hammer of Wrath, Divine Storm x2 | 7916.3 | 11.3k | 13 |
| 20 | ours | 6 Spirit of Hunger | Divine Storm, Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm, Blade of Justice | 6680.6 | 11.6k | 14 |
| 25 | log | 7 Spirit of Hunger | Divine Storm, Crusading Strikes, Hammer of Wrath, Divine Storm, Crusading Strikes, Divine Storm, Crusading Strikes, Final Verdict, Hammer of Wrath, Crusading Strikes, Divine Storm | 2032.1 | 11.8k | 13 |
| 25 | ours | 6 Spirit of Hunger | Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm, Hammer of Wrath, Divine Storm | 1720.8 | 10.2k | 13 |
| 25 | ours | 6 Spirit of Hunger, 1 Thornclaw Gatherer | Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm, Final Verdict, Hammer of Wrath, Divine Storm | 2837.0 | 14.3k | 13 |
| 30 | log | 8 Thornclaw Gatherer | Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Final Verdict, Crusading Strikes, Judgment, Divine Storm, Crusading Strikes, Blade of Justice | 0.00 | 7387.3 | 12 |
| 30 | ours | 4 Spirit of Hunger, 1 Thornclaw Gatherer, 1 Territorial Matriarch | Blade of Justice, Divine Storm, Hammer of Wrath, Divine Storm, Judgment, Divine Storm | 835.1 | 6969.9 | 14 |
| 30 | ours | 4 Spirit of Hunger, 2 Thornclaw Gatherer | Divine Storm, Rebuke, Divine Toll, Divine Storm, Hammer of Wrath, Divine Storm, Blade of Justice, Eternal Flame | 1206.9 | 8974.9 | 15 |
| 35 | log | 6 Territorial Matriarch | Crusading Strikes, Divine Storm, Judgment, Crusading Strikes, Divine Storm, Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Divine Steed, Wake of Ashes | 0.00 | 4016.6 | 12 |
| 35 | ours | 4 Earthwhisper Tender, 1 Spirit of Hunger, 1 Thornclaw Gatherer | Divine Toll, Divine Storm, Final Verdict, Blade of Justice, Divine Storm, Blade of Justice | 116.9 | 5218.6 | 14 |
| 35 | ours | 3 Spirit of Hunger, 2 Earthwhisper Tender | Blade of Justice, Divine Storm, Blade of Justice, Divine Storm x2 | 490.8 | 5287.3 | 14 |
| 40 | log | 7 Territorial Matriarch, 1 Earthwhisper Tender | Crusading Strikes, Divine Storm, Final Verdict, Crusading Strikes, Divine Storm, Crusading Strikes, Judgment, Blade of Justice, Crusading Strikes, Rebuke | 0.00 | 4688.5 | 12 |
| 40 | ours | 5 Earthwhisper Tender, 1 Thornclaw Gatherer | Divine Storm, Rebuke, Wake of Ashes, Divine Storm, Final Verdict, Blade of Justice, Divine Storm | 0.00 | 5865.0 | 12 |
| 40 | ours | 6 Earthwhisper Tender | Blade of Justice, Divine Storm, Wake of Ashes, Divine Storm, Final Verdict, Divine Storm | 0.00 | 5845.7 | 12 |
| 45 | log | 6 Territorial Matriarch | Divine Storm, Crusading Strikes, Final Verdict, Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Judgment | 0.00 | 4896.9 | 12 |
| 45 | ours | 3 Territorial Matriarch, 2 Earthwhisper Tender | Divine Storm, Final Verdict, Divine Storm, Judgment, Divine Storm | 0.00 | 5272.8 | 12 |
| 45 | ours | 3 Earthwhisper Tender, 2 Thornclaw Gatherer | Blade of Justice, Divine Storm, Final Verdict, Judgment, Rebuke, Divine Storm | 0.00 | 4788.6 | 12 |
| 50 | log | 4 Territorial Matriarch | Crusading Strikes, Divine Storm, Crusading Strikes, Divine Storm, Blade of Justice, Crusading Strikes, Divine Storm | 0.00 | 5004.8 | 12 |
| 50 | ours | 4 Territorial Matriarch | Blade of Justice, Judgment, Divine Storm, Blade of Justice | 0.00 | 3271.0 | 11 |
| 50 | ours | 4 Thornclaw Gatherer | Judgment, Blade of Justice, Divine Storm, Blade of Justice | 0.00 | 3356.9 | 11 |
| 55 | log | 2 Territorial Matriarch, 2 Thornclaw Gatherer | Crusading Strikes, Judgment, Crusading Strikes, Divine Storm, Gift of the Naaru, Crusading Strikes | 0.00 | 2418.2 | 12 |
| 55 | ours | 3 Territorial Matriarch, 1 Thornclaw Gatherer | Divine Storm, Judgment, Divine Storm, Blade of Justice | 0.00 | 3105.7 | 11 |
| 55 | ours | 5 Thornclaw Gatherer | Divine Storm, Blade of Justice, Divine Storm, Final Verdict, Divine Storm | 0.00 | 3681.2 | 10 |

### Paladin-Retribution: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 16.5k | 13.8k | 54.8k | 48.6k | - | - | - | - | 8884.1 |
| Hammer of Wrath | 6 | 6.50 | 1667.3 | 703.5 | 3929.1 | 2646.5 | 50 | 42.0 | 111.9 | 79.8 | 2246.4 |
| Divine Arbiter | 0 | 0.00 | 810.5 | 546.7 | 4448.6 | 2575.4 | 64 | 39.0 | 82.2 | 80.1 | 2137.0 |
| Divine Storm | 13 | 12.0 | 1106.0 | 979.6 | 13.4k | 11.7k | 469 | 475.0 | 30.9 | 26.7 | 1791.0 |
| Highlord's Judgment | 0 | 0.00 | 581.6 | 222.8 | 2543.8 | 1690.3 | 42 | 24.0 | 74.4 | 79.7 | 1212.2 |
| Dawnlight | 0 | 0.00 | 1274.1 | 1156.4 | 2167.1 | 1211.1 | 561 | 521.0 | 6.13 | 4.54 | 1073.6 |
| Execution Sentence | 1 | 1.00 | 6119.8 | 5310.6 | 617.8 | 726.8 | 18 | 16.5 | 374.3 | 365.9 | 700.2 |
| Sun's Avatar | 0 | 0.00 | 559.1 | 327.1 | 4935.4 | 4491.2 | 674 | 509.0 | 8.15 | 9.47 | 676.3 |
| Sun Sear | 0 | 0.00 | 201.4 | 153.6 | 2272.2 | 1671.0 | 710 | 549.5 | 3.48 | 3.32 | 649.0 |
| Blade of Justice | 3 | 5.00 | 771.9 | 834.5 | 2036.6 | 1597.2 | 139 | 156.5 | 20.2 | 15.5 | 376.8 |
| Final Verdict | 4 | 2.50 | 538.5 | 260.4 | 0.00 | 0.00 | 4 | 2.50 | 134.6 | 104.2 | 278.1 |
| Light Within | 0 | 0.00 | 865.8 | 1020.4 | 5243.8 | 4852.7 | 79 | 74.0 | 77.3 | 79.4 | 236.5 |
| Wake of Ashes | 1 | 1.00 | 59.1 | 154.8 | 1451.8 | 1124.2 | 54 | 41.0 | 28.0 | 31.2 | 231.9 |
| Consecration | 0 | 0.00 | 81.7 | 77.8 | 1117.7 | 956.7 | 690 | 634.0 | 1.74 | 1.63 | 164.9 |
| Rune of Critical Mass | 0 | 0.00 | 16.0 | 0.00 | 125.6 | 0.00 | 13 | 0.00 | 10.9 | - | 141.7 |
| Acidbrood Scourge | 0 | 0.00 | 29.1 | 18.0 | 273.3 | 203.4 | 33 | 26.5 | 9.16 | 8.35 | 81.1 |
| Truth's Wake | 0 | 0.00 | 218.5 | 250.8 | 2562.5 | 2463.6 | 175 | 131.0 | 15.9 | 20.7 | 66.7 |
| Judgment | 2 | 2.00 | 123.2 | 49.7 | 325.9 | 344.8 | 10 | 10.0 | 44.9 | 39.5 | 54.6 |
| Crusading Strikes | 21 | 0.00 | 1022.2 | 813.4 | 3134.0 | 3288.4 | 170 | 165.0 | 24.4 | 24.9 | 54.4 |
| Shield of Vengeance | 0 | 0.00 | 23.4 | 25.1 | 351.8 | 301.4 | 16 | 13.0 | 23.5 | 25.1 | 48.7 |
| Venomfang Burst | 0 | 0.00 | 20.4 | 19.0 | 303.9 | 280.2 | 75 | 67.5 | 4.32 | 4.43 | 25.0 |
| Avenging Wrath | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Protection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Steed | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rebuke | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Burn Incense | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Toll | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Venomfang | 0 | 0.00 | 7.68 | 6.23 | 42.6 | 48.2 | 24 | 31.5 | 2.09 | 1.73 | -4.11 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 5.05 | 5.14 | 15.1 | 12 | 52.0 | 0.43 | 0.39 | -15.0 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 11.9 | 17.8 | 35.6 | 3 | 8.00 | 5.93 | 5.93 | -29.6 |
| Perfected Guillotine | 0 | 0.00 | 64.4 | 33.6 | 53.5 | 152.4 | 2 | 3.00 | 58.9 | 62.0 | -68.2 |
| Devour Morsel | 0 | 0.00 | 60.4 | 213.6 | 136.9 | 86.5 | 12 | 15.5 | 16.4 | 19.4 | -102.8 |
| Void Eruption | 0 | 0.00 | 30.1 | 47.7 | 360.0 | 532.2 | 61 | 86.0 | 6.40 | 6.74 | -189.7 |
| Expurgation | 0 | 0.00 | 270.3 | 536.9 | 2936.2 | 5622.3 | 193 | 202.5 | 16.6 | 30.4 | -2952.7 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 1 Keen-Eyed Striker | Sap | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Thornclaw Gatherer | Tricks of the Trade, Shuriken Storm, Slice and Dice, Feint | 0.00 | 117.6 | 3 |
| -10 | ours | 3 Thornclaw Gatherer | Slice and Dice, Backstab, Shuriken Storm x2 | 0.00 | 179.0 | 6 |
| -5 | log | 1 Earthwhisper Tender | Gather Berries, Stealth, Tricks of the Trade, Shadowstep, Shadowstrike | 0.00 | 174.7 | 4 |
| -5 | ours | 3 Earthwhisper Tender | Backstab x3 | 0.00 | 394.9 | 8 |
| -5 | ours | 1 Thornclaw Gatherer | Shuriken Storm | 0.00 | 154.0 | 4 |
| 0 | log | 1 Earthwhisper Tender, 1 Spirit of Hunger | Backstab, Shuriken Storm x2, Backstab | 87.5 | 321.6 | 8 |
| 0 | ours | 3 Earthwhisper Tender | Shuriken Storm, Eviscerate, Backstab | 0.00 | 262.4 | 4 |
| 0 | ours | 1 Spirit of Hunger | Shuriken Toss | 0.00 | 0.00 | 0 |
| 5 | log | 3 Spirit of Hunger | Backstab, Potion of Recklessness, Goremaw's Bite, Shadow Blades, Shadow Dance, Voracious Heart of Ula'tek, Secret Technique x2, Shuriken Storm x2 | 2390.7 | 12.3k | 17 |
| 5 | ours | 4 Spirit of Hunger, 1 Earthwhisper Tender | Shuriken Toss, Shuriken Storm x2, Potion of Recklessness, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Feint, Secret Technique | 2462.7 | 11.4k | 18 |
| 5 | ours | 4 Spirit of Hunger | Black Powder, Shuriken Storm x2, Feint, Potion of Recklessness, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance | 203.5 | 1040.9 | 14 |
| 10 | log | 1 Spirit of Hunger | Coup de Grace, Cloak of Shadows, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Black Powder | 3383.3 | 17.1k | 18 |
| 10 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Coup de Grace, Kick, Shuriken Storm, Black Powder, Shuriken Storm | 2095.1 | 9634.4 | 18 |
| 10 | ours | 5 Spirit of Hunger | Secret Technique, Shuriken Storm, Black Powder, Shuriken Storm, Coup de Grace | 3694.4 | 19.8k | 15 |
| 15 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Kick, Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2 | 1763.2 | 14.2k | 18 |
| 15 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Black Powder, Shuriken Storm, Black Powder, Shuriken Storm, Shiv | 1077.3 | 8460.3 | 18 |
| 15 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Kick, Black Powder, Shuriken Storm, Shadow Dance, Black Powder, Shiv, Tricks of the Trade | 1840.4 | 13.4k | 18 |
| 20 | log | 2 Spirit of Hunger | Shadow Dance, Black Powder, Shuriken Storm x2, Secret Technique x2, Shuriken Storm x2, Coup de Grace | 3953.3 | 23.1k | 14 |
| 20 | ours | 5 Spirit of Hunger | Shadow Dance, Secret Technique, Tricks of the Trade, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 3344.0 | 19.3k | 13 |
| 20 | ours | 5 Spirit of Hunger | Black Powder, Shuriken Storm, Black Powder, Shuriken Storm, Secret Technique | 2006.8 | 12.6k | 14 |
| 25 | log |  | Black Powder, Shuriken Storm x2, Black Powder x2, Shuriken Storm x2 | 1670.8 | 8162.7 | 13 |
| 25 | ours | 4 Spirit of Hunger, 1 Thornclaw Gatherer | Shuriken Storm, Coup de Grace, Shuriken Storm, Black Powder, Shuriken Storm | 1506.7 | 7325.3 | 13 |
| 25 | ours | 4 Spirit of Hunger, 1 Thornclaw Gatherer | Shuriken Storm, Black Powder, Shuriken Storm, Coup de Grace, Shuriken Storm | 1733.4 | 14.4k | 13 |
| 30 | log |  | Feint, Black Powder x2, Shuriken Storm x2, Black Powder x2 | 0.00 | 5080.9 | 12 |
| 30 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Black Powder, Shuriken Storm, Stoneform, Shuriken Storm x2 | 276.8 | 2694.1 | 14 |
| 30 | ours | 3 Spirit of Hunger, 2 Thornclaw Gatherer | Black Powder x2, Shuriken Storm, Feint, Evasion, Black Powder x2 | 402.4 | 5075.1 | 14 |
| 35 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Black Powder, Kick, Black Powder, Shuriken Storm x2, Feint | 0.00 | 2062.6 | 12 |
| 35 | ours | 2 Earthwhisper Tender | Feint, Crimson Vial, Evasion, Shuriken Storm x2 | 13.2 | 1276.5 | 13 |
| 35 | ours | 2 Spirit of Hunger, 1 Earthwhisper Tender | Shuriken Storm, Crimson Vial, Shuriken Storm x2 | 80.2 | 1028.9 | 14 |
| 40 | log | 2 Earthwhisper Tender | Black Powder, Shadowstep, Shadow Dance, Shuriken Storm x2, Secret Technique x2, Shuriken Storm x2, Black Powder | 0.00 | 7026.9 | 12 |
| 40 | ours | 4 Earthwhisper Tender | Shuriken Storm, Shadow Dance, Coup de Grace, Secret Technique, Shuriken Storm | 0.00 | 7183.3 | 12 |
| 40 | ours | 4 Earthwhisper Tender | Shuriken Storm x2, Shadow Dance, Coup de Grace, Secret Technique | 0.00 | 3106.9 | 12 |
| 45 | log | 1 Territorial Matriarch | Black Powder, Shuriken Storm x2, Coup de Grace, Black Powder, Shuriken Storm x2 | 0.00 | 4138.9 | 12 |
| 45 | ours | 3 Territorial Matriarch, 2 Earthwhisper Tender | Black Powder, Shuriken Storm, Kick, Black Powder, Shuriken Storm, Black Powder | 0.00 | 4953.5 | 12 |
| 45 | ours | 2 Earthwhisper Tender, 2 Thornclaw Gatherer, 1 Territorial Matriarch | Shuriken Storm, Black Powder, Shuriken Storm, Stoneform, Black Powder, Shuriken Storm | 0.00 | 7259.0 | 12 |
| 50 | log | 1 Territorial Matriarch | Black Powder x2, Shuriken Storm x2, Goremaw's Bite, Black Powder | 0.00 | 2994.6 | 12 |
| 50 | ours | 5 Territorial Matriarch | Shuriken Storm, Black Powder, Tricks of the Trade, Black Powder, Shuriken Storm x2, Feint | 0.00 | 2238.2 | 11 |
| 50 | ours | 5 Thornclaw Gatherer | Tricks of the Trade, Coup de Grace, Black Powder, Shuriken Storm, Black Powder x2 | 0.00 | 3987.1 | 11 |
| 55 | log |  | Black Powder, Shuriken Storm x2, Black Powder x2, Shuriken Storm x2 | 0.00 | 3369.5 | 12 |
| 55 | ours | 2 Territorial Matriarch, 2 Thornclaw Gatherer | Goremaw's Bite, Shadow Dance, Secret Technique, Shuriken Storm, Coup de Grace | 0.00 | 8449.3 | 11 |
| 55 | ours | 5 Thornclaw Gatherer | Goremaw's Bite, Shuriken Storm x2, Shadow Dance, Secret Technique, Black Powder | 0.00 | 7320.0 | 10 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.2k | 9823.8 | 75.0k | 57.8k | - | - | - | - | 20.6k |
| Black Powder | 8 | 6.50 | 641.3 | 518.7 | 10.7k | 6265.7 | 123 | 94.0 | 92.4 | 72.2 | 4576.4 |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1622.5 | 895.3 | 9382.3 | 7054.9 | 29 | 27.5 | 379.5 | 289.1 | 3054.6 |
| Secret Technique | 4 | 2.00 | 1959.3 | 1334.9 | 10.0k | 7986.6 | 82 | 82.5 | 146.4 | 113.0 | 2684.0 |
| Shadow Blades | 1 | 1.00 | 1453.4 | 1114.0 | 8826.1 | 6867.5 | 726 | 560.0 | 14.2 | 14.3 | 2298.1 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 585.0 | 443.4 | 7137.0 | 5166.1 | 93 | 87.0 | 83.0 | 64.5 | 2112.5 |
| Nimble Flurry | 0 | 0.00 | 0.00 | 118.3 | 10.8k | 8635.4 | 722 | 922.0 | 15.0 | 9.49 | 2077.0 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 377.4 | 130.7 | 4223.0 | 2623.0 | 123 | 93.5 | 37.4 | 29.5 | 1846.7 |
| Lingering Shadow | 0 | 0.00 | 505.1 | 379.6 | 4295.5 | 2917.2 | 371 | 191.5 | 12.9 | 17.2 | 1503.8 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2137.6 | 1860.2 | 4275.2 | 3723.1 | 48 | 808.5 | 133.6 | 6.91 | 829.5 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1511.4 | 833.3 | 0.00 | 0.00 | 12 | 11.0 | 126.0 | 75.8 | 678.1 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 847.9 | 443.5 | 0.00 | 0.00 | 2 | 2.00 | 423.9 | 221.8 | 404.3 |
| Acidbrood Scourge | 0 | 0.00 | 18.2 | 2.92 | 208.6 | 59.5 | 26 | 8.00 | 8.73 | 7.80 | 164.4 |
| Rune of Critical Mass | 0 | 0.00 | 11.8 | 0.00 | 144.4 | 0.00 | 18 | 0.00 | 8.68 | - | 156.2 |
| Backstab | 3 | 0.50 | 42.3 | 0.00 | 32.9 | 33.8 | 3 | 1.00 | 25.1 | 33.8 | 41.4 |
| Breath of Corruption | 0 | 0.00 | 0.00 | 19.1 | 36.1 | 0.00 | 2 | 0.50 | 18.0 | 38.2 | 17.0 |
| Rune of Lingering | 0 | 0.00 | 2.97 | 6.67 | 8.90 | 4.07 | 32 | 29.0 | 0.37 | 0.37 | 1.12 |
| Cloak of Shadows | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shuriken Toss | 0 | 1.00 | 0.00 | 0.97 | 0.00 | 0.00 | 0 | 1.00 | - | 0.97 | -0.97 |
| Shiv | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 5.02 | 0 | 1.00 | - | 5.02 | -5.02 |
| Eviscerate (Shadowed Finishers) | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 8.61 | 0 | 0.50 | - | 17.2 | -8.61 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 20.7 | 17.8 | 11.8 | 4 | 5.50 | 5.93 | 5.92 | -8.86 |
| Eviscerate | 0 | 0.50 | 0.00 | 0.00 | 0.00 | 19.7 | 0 | 0.50 | - | 39.4 | -19.7 |
| Instant Poison | 0 | 0.00 | 44.8 | 42.1 | 120.0 | 143.1 | 174 | 179.5 | 0.95 | 1.03 | -20.5 |
| Void Eruption | 0 | 0.00 | 9.95 | 17.3 | 193.1 | 238.5 | 29 | 42.5 | 7.00 | 6.02 | -52.7 |
| Lashe Macabre | 0 | 0.00 | 83.9 | 226.9 | 610.9 | 559.3 | 12 | 12.5 | 57.9 | 62.9 | -91.4 |
| Goremaw's Bite | 1 | 1.00 | 221.0 | 242.6 | 432.7 | 503.4 | 36 | 46.5 | 18.2 | 16.0 | -92.3 |
| Devour Morsel | 0 | 0.00 | 117.3 | 249.2 | 115.5 | 81.1 | 13 | 16.0 | 17.9 | 20.6 | -97.6 |
| Unseen Blade | 0 | 0.00 | 370.5 | 59.1 | 0.00 | 456.4 | 8 | 9.00 | 46.3 | 57.3 | -145.0 |
| Auto Attack | 0 | 0.00 | 418.8 | 517.7 | 17.0 | 111.8 | 106 | 115.0 | 4.11 | 5.47 | -193.7 |
| Shuriken Storm | 20 | 11.0 | 260.4 | 346.7 | 3326.0 | 4345.5 | 149 | 148.0 | 24.1 | 31.7 | -1105.8 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours |  | Riptide, Soulcoiler Ritual Vessel, Healing Stream Totem | 0.00 | 0.00 | 0 |
| -10 | ours |  | Riptide, Healing Stream Totem, Soulcoiler Ritual Vessel | 0.00 | 65.4 | 3 |
| -5 | log |  | Riptide | 0.00 | 0.00 | 0 |
| -5 | ours |  | Riptide | 0.00 | 227.4 | 7 |
| -5 | ours |  | Riptide, Unleash Life, Wind Shear | 0.00 | 46.8 | 3 |
| 0 | log |  | Surging Totem, Unleash Life, Healing Stream Totem, Chain Heal, Riptide, Nature's Swiftness, Stormstream Totem, Chain Heal | 0.00 | 235.1 | 8 |
| 0 | ours |  | Wind Shear, Stoneform, Surging Totem, Totemic Projection, Healing Stream Totem, Riptide, Nature's Swiftness | 0.00 | 103.0 | 6 |
| 0 | ours | 1 Keen-Eyed Striker | Riptide, Healing Stream Totem, Flame Shock, Surging Totem | 0.00 | 27.4 | 2 |
| 5 | log | 1 Earthwhisper Tender | Totemic Projection, Heroism, Wind Shear, Chain Heal, Riptide, Healing Stream Totem, Chain Heal | 137.2 | 693.7 | 14 |
| 5 | ours |  | Heroism, Unleash Life, Chain Heal, Stormstream Totem | 0.00 | 1.83 | 1 |
| 5 | ours |  | Stoneform, Heroism, Nature's Swiftness, Chain Heal, Stormstream Totem, Healing Stream Totem | 66.7 | 282.0 | 10 |
| 10 | log | 1 Thornclaw Gatherer | Chain Lightning, Riptide, Healing Wave x2 | 35.4 | 730.5 | 18 |
| 10 | ours |  | Riptide, Concentrated Silvermoon Health Potion, Healing Stream Totem, Purify Spirit, Totemic Projection | 0.00 | 391.6 | 11 |
| 10 | ours |  | Chain Heal, Riptide, Purify Spirit, Healing Wave | 86.2 | 625.3 | 14 |
| 15 | log |  | Purify Spirit, Riptide, Healing Wave, Totemic Projection, Stormstream Totem, Chain Heal | 50.5 | 423.4 | 10 |
| 15 | ours |  | Spiritwalker's Grace, Healing Wave, Chain Heal x2 | 15.5 | 703.1 | 16 |
| 15 | ours | 1 Spirit of Hunger | Totemic Projection, Chain Lightning | 17.5 | 649.6 | 16 |
| 20 | log |  | Unleash Life, Healing Stream Totem, Chain Heal | 0.00 | 877.3 | 10 |
| 20 | ours |  | Riptide, Purify Spirit, Chain Heal x2 | 46.6 | 743.4 | 13 |
| 20 | ours | 2 Spirit of Hunger | Chain Lightning, Purify Spirit, Chain Lightning, Unleash Life | 243.0 | 908.1 | 12 |
| 25 | log |  | Riptide, Surging Totem, Healing Tide Totem, Chain Heal, Healing Wave | 26.2 | 751.2 | 13 |
| 25 | ours |  | Healing Tide Totem, Surging Totem, Riptide | 30.5 | 607.4 | 11 |
| 25 | ours | 1 Spirit of Hunger | Flame Shock, Healing Stream Totem, Riptide, Healing Tide Totem | 105.6 | 563.9 | 12 |
| 30 | log | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Chain Lightning x2, Capacitor Totem, Riptide, Totemic Projection | 0.00 | 1216.6 | 12 |
| 30 | ours |  | Purify Spirit, Unleash Life | 150.5 | 620.1 | 13 |
| 30 | ours |  |  | 80.8 | 311.6 | 9 |
| 35 | log |  | Healing Wave, Riptide, Healing Stream Totem, Chain Heal | 0.00 | 673.4 | 12 |
| 35 | ours |  | Healing Stream Totem | 34.3 | 755.4 | 12 |
| 35 | ours |  | Purify Spirit, Stormstream Totem | 17.7 | 0.00 | 1 |
| 40 | log |  | Riptide, Unstable Felheart Crystal, Healing Wave, Unleash Life | 0.00 | 854.0 | 11 |
| 40 | ours |  | Riptide, Totemic Projection, Healing Wave x2, Healing Surge, Healing Wave, Healing Surge | 0.00 | 676.5 | 12 |
| 40 | ours |  | Surging Totem, Healing Stream Totem, Riptide | 0.00 | 727.0 | 11 |
| 45 | log | 1 Thornclaw Gatherer | Chain Heal, Chain Lightning, Riptide, Liquid Luster | 0.00 | 431.7 | 6 |
| 45 | ours | 1 Keen-Eyed Striker | Healing Surge, Riptide, Healing Stream Totem, Chain Lightning | 0.00 | 720.3 | 12 |
| 45 | ours |  | Riptide, Unleash Life, Chain Heal | 0.00 | 591.4 | 10 |
| 50 | log |  | Healing Wave x2, Surging Totem, Riptide | 0.00 | 138.3 | 5 |
| 50 | ours |  | Chain Heal, Unleash Life, Chain Heal | 0.00 | 451.1 | 10 |
| 50 | ours |  | Riptide | 0.00 | 325.3 | 10 |
| 55 | log | 1 Earthwhisper Tender | Healing Wave, Healing Stream Totem, Chain Heal, Astral Shift, Wind Shear, Riptide | 0.00 | 643.6 | 12 |
| 55 | ours |  | Surging Totem, Liquid Luster | 0.00 | 360.0 | 9 |
| 55 | ours |  | Healing Surge, Liquid Luster | 0.00 | 312.4 | 10 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 249.3 | 305.8 | 3592.9 | 2738.7 | - | - | - | - | 797.7 |
| Acid Rain | 0 | 0.00 | 249.3 | 175.3 | 3437.1 | 2477.8 | 165 | 118.5 | 22.3 | 22.4 | 1033.4 |
| Auto Attack | 0 | 0.00 | 0.00 | 0.00 | 0.60 | 0.00 | 1 | 0.00 | 0.60 | - | 0.60 |
| Wind Shear | 1 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 5 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Tide Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 4 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 1.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 3 | 2.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 2 | 1.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Nature's Swiftness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 7 | 3.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 1.46 | 0 | 4.00 | - | 0.37 | -1.46 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 2.93 | 0 | 0.50 | - | 5.86 | -2.93 |
| Flame Shock | 0 | 1.00 | 0.00 | 17.4 | 0.00 | 32.4 | 0 | 8.00 | - | 6.22 | -49.8 |
| Chain Lightning | 1 | 1.50 | 0.00 | 113.1 | 155.1 | 224.1 | 3 | 4.50 | 51.7 | 74.9 | -182.1 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  | Sweeping Strikes | 0.00 | 0.00 | 0 |
| -10 | ours | 3 Thornclaw Gatherer, 1 Earthwhisper Tender | Mortal Strike, Cleave, Battle Stance, Impending Victory, Storm Bolt | 0.00 | 232.9 | 3 |
| -10 | ours | 4 Thornclaw Gatherer | Cleave, Execute, Overpower, Battle Stance, Overpower | 0.00 | 656.8 | 5 |
| -5 | log | 2 Earthwhisper Tender | Overpower, Pummel | 0.00 | 155.8 | 2 |
| -5 | ours | 3 Thornclaw Gatherer, 1 Curious Yearling | Cleave, Overpower x2, Cleave | 0.00 | 2513.7 | 10 |
| -5 | ours | 3 Thornclaw Gatherer, 1 Earthwhisper Tender | Cleave, Mortal Strike, Slam, Cleave | 0.00 | 1394.5 | 9 |
| 0 | log | 2 Earthwhisper Tender | Execute, Cleave, Overpower | 0.00 | 933.8 | 6 |
| 0 | ours | 1 Territorial Matriarch | Defensive Stance, Execute | 67.5 | 875.3 | 15 |
| 0 | ours | 4 Earthwhisper Tender | Execute, Overpower, Cleave, Heroic Strike | 5.97 | 1224.1 | 16 |
| 5 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Cleave, Overpower, Mortal Strike, Battle Stance, Cleave, Potion of Recklessness, Slam | 886.8 | 3228.9 | 17 |
| 5 | ours | 5 Spirit of Hunger | Cleave, Mortal Strike, Slam x2, Cleave, Shadowmeld | 698.0 | 1934.3 | 17 |
| 5 | ours | 2 Spirit of Hunger | Cleave, Overpower, Shadowmeld, Rallying Cry | 372.1 | 1450.4 | 16 |
| 10 | log | 3 Spirit of Hunger | Avatar, Colossus Smash, Execute, Cleave, Die by the Sword, Bladestorm, Mortal Strike x2 | 1620.8 | 6949.2 | 18 |
| 10 | ours | 4 Spirit of Hunger | Rallying Cry, Potion of Recklessness, Execute, Avatar, Battle Stance, Colossus Smash, Execute, Cleave, Bladestorm | 1258.4 | 7297.4 | 18 |
| 10 | ours | 6 Spirit of Hunger | Cleave, Execute, Potion of Recklessness, Overpower, Avatar, Colossus Smash, Cleave, Execute | 1308.6 | 5652.7 | 17 |
| 15 | log | 6 Spirit of Hunger, 1 Earthwhisper Tender | Mortal Strike, Pummel, Mortal Strike x2, Execute, Cleave, Overpower, Execute | 2829.2 | 9642.8 | 18 |
| 15 | ours | 4 Spirit of Hunger | Execute, Cleave, Overpower x2 | 3278.5 | 14.1k | 18 |
| 15 | ours | 2 Spirit of Hunger | Bladestorm, Cleave, Execute | 2894.9 | 11.1k | 18 |
| 20 | log | 4 Spirit of Hunger | Cleave, Overpower, Execute, Sweeping Strikes, Cleave, Mortal Strike, Execute | 1911.8 | 7710.9 | 14 |
| 20 | ours | 5 Spirit of Hunger | Sweeping Strikes, Cleave, Execute, Defensive Stance, Execute, Cleave, Overpower | 1815.3 | 8011.0 | 13 |
| 20 | ours | 6 Spirit of Hunger | Overpower, Cleave, Overpower, Mortal Strike, Sweeping Strikes, Cleave, Pummel, Execute | 2121.7 | 6545.1 | 14 |
| 25 | log | 3 Spirit of Hunger | Cleave, Execute, Overpower, Cleave, Bladestorm, Mortal Strike | 1547.1 | 5301.0 | 13 |
| 25 | ours | 6 Spirit of Hunger | Overpower, Cleave, Mortal Strike, Overpower, Pummel, Cleave, Execute | 1787.7 | 5779.6 | 13 |
| 25 | ours | 5 Spirit of Hunger | Execute, Cleave, Overpower, Mortal Strike, Cleave, Defensive Stance | 1880.7 | 5052.4 | 13 |
| 30 | log | 3 Thornclaw Gatherer, 3 Territorial Matriarch, 1 Earthwhisper Tender | Mortal Strike x2, Pummel, Mortal Strike x2, Cleave, Execute, Overpower, Cleave | 0.00 | 8038.6 | 12 |
| 30 | ours | 1 Spirit of Hunger | Bladestorm, Cleave | 1262.3 | 5554.1 | 13 |
| 30 | ours | 2 Spirit of Hunger | Bladestorm, Execute, Cleave | 1315.8 | 6649.6 | 14 |
| 35 | log | 4 Territorial Matriarch | Execute, Overpower, Cleave, Mortal Strike, Execute, Spell Reflection, Cleave | 0.00 | 6242.0 | 12 |
| 35 | ours | 5 Earthwhisper Tender, 1 Spirit of Hunger | Execute, Battle Stance, Execute, Cleave, Overpower x2, Cleave | 304.0 | 5979.8 | 13 |
| 35 | ours | 4 Spirit of Hunger, 2 Earthwhisper Tender | Overpower, Execute, Spell Reflection, Cleave, Overpower, Battle Stance, Mortal Strike, Cleave | 785.6 | 4207.1 | 14 |
| 40 | log | 3 Territorial Matriarch | Overpower, Heroic Leap, Execute, Colossus Smash, Cleave, Execute | 0.00 | 3923.8 | 12 |
| 40 | ours | 5 Earthwhisper Tender, 1 Thornclaw Gatherer | Execute, Mortal Strike, Cleave, Overpower, Execute, Colossus Smash | 0.00 | 3405.7 | 12 |
| 40 | ours | 5 Earthwhisper Tender, 1 Thornclaw Gatherer | Execute x2, Cleave, Overpower, Mortal Strike, Storm Bolt | 0.00 | 2666.2 | 12 |
| 45 | log | 3 Territorial Matriarch | Overpower, Cleave, Bladestorm, Mortal Strike x2 | 0.00 | 7282.4 | 12 |
| 45 | ours | 2 Earthwhisper Tender, 1 Territorial Matriarch | Execute, Bladestorm, Execute | 0.00 | 9203.3 | 12 |
| 45 | ours | 2 Earthwhisper Tender, 1 Thornclaw Gatherer | Colossus Smash, Bladestorm, Cleave | 0.00 | 7640.3 | 12 |
| 50 | log | 4 Territorial Matriarch, 1 Earthwhisper Tender | Mortal Strike, Pummel, Mortal Strike x2, Execute, Cleave, Sweeping Strikes | 0.00 | 5627.1 | 12 |
| 50 | ours | 5 Territorial Matriarch | Cleave, Sweeping Strikes, Overpower x2, Cleave, Defensive Stance, Mortal Strike | 0.00 | 5187.0 | 11 |
| 50 | ours | 5 Thornclaw Gatherer | Defensive Stance, Execute x2, Cleave, Overpower x2 | 0.00 | 5960.2 | 11 |
| 55 | log | 2 Thornclaw Gatherer, 1 Territorial Matriarch, 1 Earthwhisper Tender | Overpower, Execute, Cleave, Overpower, Mortal Strike | 0.00 | 4128.5 | 12 |
| 55 | ours | 3 Territorial Matriarch, 1 Thornclaw Gatherer | Execute, Cleave, Impending Victory, Execute | 0.00 | 2806.9 | 11 |
| 55 | ours | 4 Thornclaw Gatherer, 1 Territorial Matriarch | Sweeping Strikes, Cleave, Execute, Mortal Strike, Impending Victory, Spell Reflection, Battle Stance, Cleave | 0.00 | 3059.9 | 10 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 8795.8 | 8595.5 | 33.3k | 33.8k | - | - | - | - | -326.0 |
| Execute | 8 | 6.00 | 1176.8 | 911.3 | 1387.2 | 1013.9 | 16 | 11.5 | 160.3 | 167.4 | 638.9 |
| Bladestorm | 2 | 1.00 | 428.4 | 468.5 | 7375.2 | 6741.3 | 196 | 169.5 | 39.8 | 42.5 | 593.7 |
| Reap the Storm | 0 | 0.00 | 509.6 | 581.7 | 8189.2 | 7648.4 | 99 | 92.0 | 87.9 | 89.5 | 468.8 |
| Slayer's Strike | 0 | 0.00 | 1567.1 | 1109.6 | 0.00 | 56.8 | 12 | 10.5 | 130.6 | 111.1 | 400.7 |
| Rune of Critical Mass | 0 | 0.00 | 21.6 | 0.00 | 341.4 | 0.00 | 28 | 0.00 | 13.0 | - | 363.0 |
| Acidbrood Scourge | 0 | 0.00 | 33.7 | 15.2 | 444.5 | 265.8 | 46 | 32.0 | 10.4 | 8.78 | 197.2 |
| Venomfang Burst | 0 | 0.00 | 35.2 | 33.7 | 573.4 | 446.0 | 119 | 94.5 | 5.11 | 5.08 | 128.8 |
| Perfected Guillotine | 0 | 0.00 | 122.0 | 83.6 | 371.1 | 301.5 | 6 | 4.00 | 82.2 | 96.3 | 108.0 |
| Deep Wounds | 0 | 0.00 | 588.2 | 497.6 | 565.3 | 584.1 | 104 | 106.5 | 11.1 | 10.2 | 71.7 |
| Auto Attack | 0 | 0.00 | 636.9 | 617.2 | 64.7 | 48.3 | 18 | 16.5 | 39.0 | 40.3 | 36.0 |
| Mortal Strike | 8 | 2.00 | 1156.3 | 985.3 | 253.2 | 400.9 | 10 | 9.00 | 141.0 | 154.0 | 23.3 |
| Colossus Smash | 1 | 1.00 | 31.4 | 35.3 | 470.4 | 450.9 | 18 | 15.5 | 27.9 | 31.4 | 15.6 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 11.6 | 35.0 | 20.5 | 6 | 5.50 | 5.83 | 5.82 | 2.96 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 4.45 | 13.8 | 8.94 | 38 | 36.0 | 0.36 | 0.37 | 0.38 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 0.00 | 0.00 | 1.18 | 0.00 | 0.00 | 0 | 0.50 | - | 2.37 | -1.18 |
| Venomfang | 0 | 0.00 | 27.1 | 21.2 | 58.4 | 69.3 | 38 | 40.0 | 2.25 | 2.26 | -4.98 |
| Slam | 1 | 1.00 | 494.2 | 542.2 | 588.6 | 588.8 | 12 | 11.0 | 90.2 | 102.8 | -48.3 |
| Concussive Slam | 0 | 0.00 | 0.00 | 0.00 | 1727.9 | 1787.5 | 115 | 117.0 | 15.0 | 15.3 | -59.6 |
| Rend | 0 | 0.00 | 113.6 | 104.3 | 1402.5 | 1537.4 | 181 | 213.0 | 8.38 | 7.71 | -125.6 |
| Heroic Strike | 0 | 0.50 | 872.7 | 929.9 | 827.5 | 918.6 | 6 | 8.00 | 283.4 | 231.1 | -148.3 |
| Void Eruption | 0 | 0.00 | 9.29 | 41.0 | 239.1 | 479.8 | 36 | 72.5 | 6.90 | 7.18 | -272.4 |
| Cleave | 9 | 8.50 | 320.1 | 440.6 | 4869.5 | 5228.0 | 107 | 111.5 | 48.5 | 50.8 | -479.0 |
| Overpower | 5 | 5.50 | 651.7 | 967.2 | 721.8 | 960.3 | 10 | 11.0 | 137.3 | 175.2 | -554.0 |
| Dreadnaught | 0 | 0.00 | 0.00 | 192.9 | 2763.4 | 4252.2 | 89 | 122.5 | 31.0 | 36.3 | -1681.7 |

Note: no target changes by the auto attack for: Paladin-Retribution (no swing in the log), Shaman-Restoration

