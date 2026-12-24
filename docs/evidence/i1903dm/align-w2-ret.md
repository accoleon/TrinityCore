# mplus-compare: GLnc8tjfHygRvNd4#13 against w2

Command: `mplus-compare align --ref 27217303 --level 24 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dm/w2/bots-events.sqlite.zst --party aa,ac --on 245855 --out /tmp/dm/al/w2-ret`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 300 s of the key, pets with their owner
- source: abilities: seconds 0 to 29, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Spirit of Hunger | log | 29.3 | 0.00 | 29.3 | 29.3 | 41.6k |
| Spirit of Hunger | w2 run 2 aa | 30.7 | 0.00 | 51.7 | 51.7 | 46.2k |
| Spirit of Hunger | w2 run 2 ac | 30.6 | 0.00 | 73.0 | 73.0 | 43.8k |

### first damage after the pull (the first damage of each side from 0 to 300 s of the key)

| spec | side | key s | s after the pull | creature struck | tank had struck it |
|---|---|---|---|---|---|
| Druid-Guardian | log | 20.9 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w2 run 2 aa | 13.4 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w2 run 2 ac | 13.5 | 0.0 | Thornclaw Gatherer | - |
| Paladin-Retribution | log | 34.3 | 13.4 | Spirit of Hunger | yes |
| Paladin-Retribution | w2 run 2 aa | 22.1 | 8.7 | Thornclaw Gatherer | yes |
| Paladin-Retribution | w2 run 2 ac | 22.3 | 8.8 | Thornclaw Gatherer | yes |
| Rogue-Subtlety | log | 28.3 | 7.4 | Earthwhisper Tender | yes |
| Rogue-Subtlety | w2 run 2 aa | 19.3 | 5.9 | Thornclaw Gatherer | yes |
| Rogue-Subtlety | w2 run 2 ac | 19.2 | 5.6 | Thornclaw Gatherer | yes |
| Shaman-Restoration | log | 31.6 | 10.7 | Thornclaw Gatherer | yes |
| Shaman-Restoration | w2 run 2 aa | 24.2 | 10.9 | Thornclaw Gatherer | yes |
| Shaman-Restoration | w2 run 2 ac | 25.8 | 12.3 | Thornclaw Gatherer | yes |
| Warrior-Arms | log | 28.9 | 7.9 | Thornclaw Gatherer | yes |
| Warrior-Arms | w2 run 2 aa | 19.2 | 5.8 | Thornclaw Gatherer | yes |
| Warrior-Arms | w2 run 2 ac | 18.9 | 5.3 | Thornclaw Gatherer | yes |

### damage in the first 35 s after the first hit on Spirit of Hunger

| member | side | all k | on Spirit of Hunger k |
|---|---|---|---|
| party | log | 262.4k | 41.6k |
| party | w2 run 2 aa | 230.2k | 34.2k |
| party | w2 run 2 ac | 231.9k | 26.6k |
| Druid-Guardian | log | 32.6k | 2776.3 |
| Druid-Guardian | w2 run 2 aa | 62.8k | 5683.3 |
| Druid-Guardian | w2 run 2 ac | 66.3k | 5820.2 |
| Paladin-Retribution | log | 80.5k | 16.5k |
| Paladin-Retribution | w2 run 2 aa | 33.0k | 7771.8 |
| Paladin-Retribution | w2 run 2 ac | 64.6k | 7889.7 |
| Rogue-Subtlety | log | 93.5k | 13.2k |
| Rogue-Subtlety | w2 run 2 aa | 76.1k | 9697.8 |
| Rogue-Subtlety | w2 run 2 ac | 77.8k | 9247.6 |
| Shaman-Restoration | log | 5177.2 | 249.3 |
| Shaman-Restoration | w2 run 2 aa | 3748.2 | 428.6 |
| Shaman-Restoration | w2 run 2 ac | 3347.9 | 244.2 |
| Warrior-Arms | log | 50.6k | 8795.8 |
| Warrior-Arms | w2 run 2 aa | 54.5k | 10.6k |
| Warrior-Arms | w2 run 2 ac | 19.8k | 3415.0 |

### Spirit of Hunger: its death and casts, seconds after the first hit on it

| side | first hit, key s | died |
|---|---|---|
| log | 29.3 | 29.4 |
| w2 run 2 aa | 30.7 | 51.7 |
| w2 run 2 ac | 30.6 | 73.0 |

### target changes by the auto attack, key seconds

| spec | side | s | changes a min | back to the earlier a min | interrupts | off the swing target | swings turned to it |
|---|---|---|---|---|---|---|---|
| Druid-Guardian | log | 0-300 | 6.6 | 2.5 | 7 | 6 | 1 |
| Druid-Guardian | w2 run 2 aa | 0-300 | 8.2 | 3.7 | 1 | 1 | 0 |
| Rogue-Subtlety | log | 0-300 | 1.9 | 0.3 | 9 | 6 | 0 |
| Rogue-Subtlety | w2 run 2 aa | 0-300 | 6.7 | 3.3 | 2 | 0 | 0 |
| Warrior-Arms | log | 0-300 | 5.2 | 1.2 | 10 | 8 | 0 |
| Warrior-Arms | w2 run 2 aa | 0-300 | 4.1 | 2.1 | 3 | 1 | 1 |
| Druid-Guardian | log | 0-300 | 6.6 | 2.5 | 7 | 6 | 1 |
| Druid-Guardian | w2 run 2 ac | 0-300 | 9.8 | 3.8 | 3 | 3 | 0 |
| Rogue-Subtlety | log | 0-300 | 1.9 | 0.3 | 9 | 6 | 0 |
| Rogue-Subtlety | w2 run 2 ac | 0-300 | 13.8 | 8.3 | 4 | 3 | 1 |
| Warrior-Arms | log | 0-300 | 5.2 | 1.2 | 10 | 8 | 0 |
| Warrior-Arms | w2 run 2 ac | 0-300 | 11.1 | 5.6 | 1 | 1 | 0 |

### our target changes by the reason of the target row before them

| spec | side | reason | changes |
|---|---|---|---|
| Druid-Guardian | w2 run 2 aa | drop: it died | 4 |
| Druid-Guardian | w2 run 2 aa | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 3 |
| Druid-Guardian | w2 run 2 aa | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 2 |
| Druid-Guardian | w2 run 2 aa | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 1 |
| Druid-Guardian | w2 run 2 aa | no target row | 1 |
| Rogue-Subtlety | w2 run 2 aa | no target row | 5 |
| Rogue-Subtlety | w2 run 2 aa | drop: it is out of the reach of the chained pull's wait point | 2 |
| Rogue-Subtlety | w2 run 2 aa | drop: it switches to X (attack: the controller's focus order N) | 2 |
| Rogue-Subtlety | w2 run 2 aa | drop: X is in reach of the held spot | 1 |
| Warrior-Arms | w2 run 2 aa | drop: X is in reach of the held spot | 2 |
| Warrior-Arms | w2 run 2 aa | drop: it is out of the reach of the chained pull's wait point | 2 |
| Warrior-Arms | w2 run 2 aa | drop: it switches to X (attack: the controller's focus order N) | 1 |
| Warrior-Arms | w2 run 2 aa | no target row | 1 |
| Druid-Guardian | w2 run 2 ac | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 4 |
| Druid-Guardian | w2 run 2 ac | drop: it died | 3 |
| Druid-Guardian | w2 run 2 ac | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 2 |
| Druid-Guardian | w2 run 2 ac | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 2 |
| Druid-Guardian | w2 run 2 ac | no target row | 2 |
| Rogue-Subtlety | w2 run 2 ac | no target row | 8 |
| Rogue-Subtlety | w2 run 2 ac | drop: it switches to X (attack: the controller's focus order N) | 4 |
| Rogue-Subtlety | w2 run 2 ac | drop: it cannot be struck now | 2 |
| Rogue-Subtlety | w2 run 2 ac | drop: it is out of the reach of the chained pull's wait point | 2 |
| Rogue-Subtlety | w2 run 2 ac | drop: X is in reach of the held spot | 1 |
| Rogue-Subtlety | w2 run 2 ac | drop: it brings a caster into the stack | 1 |
| Rogue-Subtlety | w2 run 2 ac | drop: it died | 1 |
| Rogue-Subtlety | w2 run 2 ac | drop: the controller's focus order N | 1 |
| Warrior-Arms | w2 run 2 ac | drop: X is in reach of the held spot | 6 |
| Warrior-Arms | w2 run 2 ac | drop: it switches to X (attack: the controller's focus order N) | 4 |
| Warrior-Arms | w2 run 2 ac | no target row | 3 |
| Warrior-Arms | w2 run 2 ac | drop: it brings a caster into the stack | 1 |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| Druid-Guardian | log | 27.2k | 2776.3 | 6 | 0.50 | Spirit of Hunger 50%, Starvation Effigy 33%, Keen-Eyed Striker 17% |
| Druid-Guardian | w2 run 2 aa | 55.0k | 4823.4 | 13 | 0.23 | Starvation Effigy 46%, Spirit of Hunger 23%, Keen-Eyed Striker 23% |
| Druid-Guardian | w2 run 2 ac | 57.3k | 4932.1 | 12 | 0.33 | Spirit of Hunger 33%, Starvation Effigy 33%, Territorial Matriarch 17% |
| Paladin-Retribution | log | 71.3k | 16.5k | 18 | 0.89 | Spirit of Hunger 89%, Warding Incense 6%, Earthwhisper Tender 6% |
| Paladin-Retribution | w2 run 2 aa | 18.6k | 5588.3 | 0 | 0.00 |  |
| Paladin-Retribution | w2 run 2 ac | 58.7k | 7060.3 | 12 | 0.50 | Spirit of Hunger 50%, Territorial Matriarch 25%, Thornclaw Gatherer 17% |
| Rogue-Subtlety | log | 88.2k | 13.2k | 6 | 0.83 | Spirit of Hunger 83%, Earthwhisper Tender 17% |
| Rogue-Subtlety | w2 run 2 aa | 70.9k | 8921.0 | 11 | 0.82 | Spirit of Hunger 82%, Earthwhisper Tender 18% |
| Rogue-Subtlety | w2 run 2 ac | 73.4k | 8835.4 | 9 | 0.67 | Spirit of Hunger 67%, Thornclaw Gatherer 11%, Territorial Matriarch 11% |
| Shaman-Restoration | log | 3842.2 | 249.3 | 2 | 0.00 | Earthwhisper Tender 50%, Thornclaw Gatherer 50% |
| Shaman-Restoration | w2 run 2 aa | 3666.5 | 428.6 | 0 | 0.00 |  |
| Shaman-Restoration | w2 run 2 ac | 2824.3 | 197.3 | 0 | 0.00 |  |
| Warrior-Arms | log | 42.1k | 8795.8 | 9 | 0.67 | Spirit of Hunger 67%, Earthwhisper Tender 33% |
| Warrior-Arms | w2 run 2 aa | 43.1k | 8058.5 | 11 | 0.73 | Spirit of Hunger 73%, Earthwhisper Tender 27% |
| Warrior-Arms | w2 run 2 ac | 11.7k | 2171.9 | 8 | 0.50 | Spirit of Hunger 50%, Earthwhisper Tender 25%, Territorial Matriarch 12% |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 3 Thornclaw Gatherer | Stampeding Roar, Moonfire x3 | 0.00 | 66.3 | 3 |
| -10 | ours | 2 Thornclaw Gatherer | Growl, Moonfire, Ironfur | 0.00 | 300.2 | 9 |
| -10 | ours | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Thrash, Ironfur, Moonfire, Skull Bash, Ironfur x2 | 0.00 | 669.4 | 9 |
| -5 | log | 3 Earthwhisper Tender, 2 Territorial Matriarch, 1 Thornclaw Gatherer | Moonfire x2, Skull Bash x2, Thrash, Ironfur, Growl, Moonfire | 0.00 | 291.7 | 7 |
| -5 | ours | 1 Thornclaw Gatherer, 1 Curious Yearling | Thrash, Ironfur, Thrash, Ironfur | 0.00 | 908.0 | 14 |
| -5 | ours | 1 Thornclaw Gatherer, 1 Curious Yearling | Thrash, Swipe | 0.00 | 724.5 | 13 |
| 0 | log | 3 Spirit of Hunger, 1 Keen-Eyed Striker | Moonfire, Barkskin, Thrash, Swipe, Moonfire, Lunar Beam x2 | 124.5 | 419.8 | 11 |
| 0 | ours | 3 Spirit of Hunger, 1 Curious Yearling | Moonfire x2, Frenzied Regeneration, Ironfur, Thrash, Mangle | 222.9 | 1292.9 | 17 |
| 0 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Ironfur, Thrash, Frenzied Regeneration, Ironfur, Mangle, Ironfur, Moonfire | 211.9 | 1346.6 | 17 |
| 5 | log | 1 Starvation Effigy | Ironfur, Thrash, Incarnation: Guardian of Ursoc, Liquid Luster, Wild Guardian, Voracious Heart of Ula'tek, Thrash, Ironfur, Swipe, Thrash, Ironfur, Mangle | 570.3 | 4163.1 | 18 |
| 5 | ours | 3 Keen-Eyed Striker, 1 Starvation Effigy | Ironfur x2, Thrash, Lunar Beam, Ironfur x2, Moonfire, Incarnation: Guardian of Ursoc, Liquid Luster, Voracious Heart of Ula'tek, Thrash, Ironfur | 586.0 | 7304.8 | 18 |
| 5 | ours | 2 Spirit of Hunger, 1 Curious Yearling, 1 Starvation Effigy | Ironfur, Thrash, Ironfur, Lunar Beam, Mangle, Ironfur, Incarnation: Guardian of Ursoc, Liquid Luster, Voracious Heart of Ula'tek, Thrash, Ironfur, Frenzied Regeneration | 493.9 | 5844.3 | 18 |
| 10 | log | 1 Starvation Effigy | Ironfur, Thrash, Swipe, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur | 498.9 | 6537.2 | 18 |
| 10 | ours | 5 Starvation Effigy | Mangle, Ironfur, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur | 684.8 | 12.2k | 18 |
| 10 | ours | 3 Starvation Effigy, 2 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Frenzied Regeneration, Thrash, Mangle, Ironfur | 520.6 | 10.9k | 18 |
| 15 | log | 3 Earthwhisper Tender, 2 Spirit of Hunger | Mangle, Skull Bash x2, Ironfur x2, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle | 533.1 | 5761.8 | 18 |
| 15 | ours | 5 Spirit of Hunger, 1 Starvation Effigy | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 1404.4 | 14.4k | 18 |
| 15 | ours | 5 Spirit of Hunger, 1 Earthwhisper Tender | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Skull Bash, Frenzied Regeneration, Thrash, Ironfur, Mangle | 1192.5 | 13.7k | 17 |
| 20 | log | 1 Territorial Matriarch | Ironfur, Thrash, Frenzied Regeneration, Thrash, Ironfur, Soothe, Thrash, Ironfur | 416.2 | 4052.9 | 14 |
| 20 | ours | 5 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Soothe, Ironfur, Thrash | 948.6 | 8711.6 | 17 |
| 20 | ours | 5 Spirit of Hunger | Thrash, Ironfur x2, Mangle, Soothe, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur | 1074.4 | 8887.2 | 16 |
| 25 | log | 2 Spirit of Hunger | Remove Corruption, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 633.3 | 4640.3 | 13 |
| 25 | ours | 6 Spirit of Hunger | Mangle, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur, Mangle, Ironfur, Thrash | 1113.0 | 7319.5 | 13 |
| 25 | ours | 6 Spirit of Hunger | Mangle, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Thrash, Ironfur, Mangle | 1525.5 | 12.5k | 13 |
| 30 | log | 2 Thornclaw Gatherer | Ironfur, Mangle, Ironfur x2, Thrash, Frenzied Regeneration, Ironfur, Thrash, Moonfire, Ironfur | 0.00 | 4235.8 | 12 |
| 30 | ours | 6 Spirit of Hunger, 1 Earthwhisper Tender | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Skull Bash, Thrash | 723.5 | 6011.4 | 14 |
| 30 | ours | 3 Keen-Eyed Striker, 2 Starvation Effigy, 1 Territorial Matriarch | Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Moonfire | 801.5 | 7386.1 | 14 |
| 35 | log | 3 Territorial Matriarch | Thrash, Moonfire, Ironfur, Thrash, Soothe, Ironfur x2, Thrash, Moonfire, Ironfur | 0.00 | 4560.6 | 12 |
| 35 | ours | 5 Spirit of Hunger | Mangle, Ironfur, Thrash, Moonfire, Ironfur, Thrash, Ironfur, Mangle | 792.8 | 5739.1 | 14 |
| 35 | ours | 5 Starvation Effigy | Ironfur, Thrash, Mangle, Ironfur, Thrash, Frenzied Regeneration, Ironfur, Thrash, Mangle, Ironfur | 408.3 | 6217.8 | 14 |
| 40 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Moonfire, Ironfur | 0.00 | 3705.9 | 12 |
| 40 | ours | 5 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Frenzied Regeneration, Ironfur, Thrash | 496.4 | 4215.9 | 14 |
| 40 | ours | 5 Starvation Effigy | Thrash, Ironfur, Mangle, Thrash, Ironfur, Mangle, Ironfur, Thrash, Frenzied Regeneration | 457.5 | 5126.0 | 14 |
| 45 | log | 4 Earthwhisper Tender | Lunar Beam x2, Ironfur, Thrash, Mangle, Ironfur x2, Moonfire, Ironfur, Thrash | 0.00 | 3810.3 | 12 |
| 45 | ours | 2 Starvation Effigy, 1 Spirit of Hunger | Remove Corruption, Mangle, Ironfur x2, Lunar Beam, Frenzied Regeneration, Thrash, Ironfur | 321.7 | 2813.5 | 14 |
| 45 | ours | 4 Spirit of Hunger | Moonfire, Ironfur, Lunar Beam, Thrash, Ironfur, Mangle, Ironfur, Frenzied Regeneration | 486.7 | 2796.2 | 14 |
| 50 | log | 2 Earthwhisper Tender | Frenzied Regeneration, Mangle, Ironfur, Moonfire, Ironfur x2, Thrash, Ironfur | 0.00 | 2960.6 | 12 |
| 50 | ours | 2 Keen-Eyed Striker, 1 Spirit of Hunger | Mangle, Moonfire, Ironfur, Moonfire, Ironfur, Remove Corruption | 196.0 | 2095.3 | 13 |
| 50 | ours | 4 Spirit of Hunger | Ironfur, Moonfire, Thrash, Ironfur, Mangle, Ironfur, Moonfire | 448.1 | 3722.6 | 13 |
| 55 | log | 4 Earthwhisper Tender, 2 Thornclaw Gatherer | Mangle, Ironfur, Moonfire, Ironfur, Moonfire, Barkskin, Thrash, Ironfur, Skull Bash x2, Mangle | 0.00 | 3456.5 | 12 |
| 55 | ours | 5 Keen-Eyed Striker | Thrash, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Moonfire, Ironfur, Moonfire | 0.00 | 6232.3 | 12 |
| 55 | ours | 4 Spirit of Hunger | Ironfur, Thrash, Moonfire, Ironfur, Moonfire, Ironfur, Mangle, Ironfur | 382.3 | 2690.9 | 13 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 2776.3 | 4877.8 | 24.4k | 51.3k | - | - | - | - | -29.0k |
| Swipe | 3 | 0.00 | 27.5 | 0.00 | 295.5 | 0.00 | 33 | 0.00 | 9.79 | - | 323.0 |
| Rune of Critical Mass | 0 | 0.00 | 25.4 | 0.00 | 285.0 | 0.00 | 25 | 0.00 | 12.4 | - | 310.5 |
| Starsurge | 0 | 0.00 | 0.00 | 50.1 | 405.6 | 278.2 | 9 | 7.00 | 45.1 | 46.9 | 77.3 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.20 | 3.08 | 31.2 | 28.2 | 6 | 5.00 | 6.23 | 6.25 | 6.11 |
| Rune of Lingering | 0 | 0.00 | 2.33 | 0.00 | 13.6 | 11.6 | 41 | 29.5 | 0.39 | 0.39 | 4.33 |
| Ironfur | 17 | 23.5 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 2 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Barkskin | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Remove Corruption | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Frenzied Regeneration | 1 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Auto Attack | 0 | 0.00 | 122.3 | 241.0 | 239.5 | 138.7 | 19 | 22.5 | 19.0 | 16.9 | -18.0 |
| Acidbrood Scourge | 0 | 0.00 | 16.6 | 20.5 | 223.4 | 265.9 | 29 | 48.0 | 8.28 | 5.97 | -46.4 |
| Devour Morsel | 0 | 0.00 | 46.7 | 49.7 | 88.1 | 148.0 | 8 | 12.5 | 16.9 | 15.8 | -62.9 |
| Rampant Thorn | 0 | 0.00 | 105.1 | 82.3 | 1032.2 | 1156.5 | 253 | 288.0 | 4.50 | 4.30 | -101.6 |
| Lunar Beam | 2 | 1.00 | 347.7 | 130.7 | 934.3 | 1272.6 | 66 | 66.0 | 19.4 | 21.3 | -121.3 |
| Void Eruption | 0 | 0.00 | 17.1 | 21.0 | 136.5 | 362.1 | 22 | 80.0 | 6.98 | 4.79 | -229.6 |
| Vicious Brambles | 0 | 0.00 | 56.7 | 159.5 | 176.9 | 967.1 | 37 | 65.0 | 6.32 | 17.3 | -892.9 |
| Spirit's Wrath | 0 | 0.00 | 0.00 | 75.4 | 70.7 | 1024.8 | 2 | 16.5 | 35.4 | 66.7 | -1029.5 |
| Boundless Moonlight | 0 | 0.00 | 0.00 | 75.2 | 0.00 | 971.6 | 0 | 38.5 | - | 27.2 | -1046.8 |
| Moonfire | 2 | 2.00 | 286.5 | 408.2 | 3864.9 | 5881.4 | 264 | 378.5 | 15.7 | 16.6 | -2138.2 |
| Fury of Elune | 0 | 0.00 | 5.60 | 182.9 | 82.3 | 2175.3 | 39 | 318.5 | 2.25 | 7.40 | -2270.4 |
| Mangle | 7 | 11.0 | 396.3 | 901.8 | 1075.4 | 4352.0 | 21 | 39.5 | 70.1 | 133.0 | -3782.1 |
| Thrash | 14 | 14.0 | 1314.3 | 2476.2 | 15.4k | 32.3k | 397 | 519.5 | 42.2 | 66.9 | -18.0k |

### Paladin-Retribution: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Thornclaw Gatherer | Concentrated Silvermoon Health Potion, Blade of Justice | 0.00 | 202.4 | 5 |
| -10 | ours | 1 Thornclaw Gatherer | Blade of Justice | 0.00 | 325.0 | 5 |
| -5 | log |  |  | 0.00 | 0.00 | 0 |
| -5 | ours |  |  | 0.00 | 44.6 | 5 |
| -5 | ours | 4 Thornclaw Gatherer | Blade of Justice, Divine Storm x2, Final Verdict | 0.00 | 1282.7 | 12 |
| 0 | log | 1 Warding Incense, 1 Spirit of Hunger | Burn Incense, Divine Steed, Judgment | 0.00 | 0.00 | 0 |
| 0 | ours |  |  | 0.00 | 31.3 | 4 |
| 0 | ours | 2 Thornclaw Gatherer, 1 Territorial Matriarch, 1 Spirit of Hunger | Judgment x2, Blade of Justice, Divine Storm | 19.5 | 1890.3 | 16 |
| 5 | log | 6 Spirit of Hunger | Blade of Justice, Potion of Recklessness, Crusading Strikes, Divine Storm, Judgment, Crusading Strikes, Avenging Wrath, Execution Sentence, Voracious Heart of Ula'tek, Crusading Strikes, Wake of Ashes | 504.8 | 2841.7 | 17 |
| 5 | ours |  |  | 0.00 | 0.00 | 0 |
| 5 | ours | 3 Spirit of Hunger | Divine Storm, Light's Potential, Blade of Justice, Divine Storm | 399.5 | 2714.0 | 18 |
| 10 | log | 9 Spirit of Hunger, 1 Earthwhisper Tender | Final Verdict, Crusading Strikes, Divine Storm, Crusading Strikes, Divine Toll, Divine Protection, Divine Storm, Crusading Strikes, Rebuke, Final Verdict, Crusading Strikes, Hammer of Wrath, Crusading Strikes | 2873.7 | 14.7k | 18 |
| 10 | ours |  | Lay on Hands | 0.00 | 0.00 | 0 |
| 10 | ours | 2 Spirit of Hunger, 2 Territorial Matriarch, 1 Starvation Effigy | Judgment, Avenging Wrath, Voracious Heart of Ula'tek, Wake of Ashes, Rebuke, Concentrated Silvermoon Health Potion, Execution Sentence, Final Verdict, Divine Storm, Eternal Flame | 998.7 | 8674.0 | 18 |
| 15 | log | 7 Spirit of Hunger | Divine Storm, Hammer of Wrath, Crusading Strikes, Divine Storm, Crusading Strikes, Divine Storm, Hammer of Wrath, Crusading Strikes, Divine Storm, Crusading Strikes, Final Verdict | 9148.7 | 16.7k | 18 |
| 15 | ours | 3 Spirit of Hunger, 1 Earthwhisper Tender | Light's Potential, Judgment x2, Avenging Wrath, Execution Sentence, Hammer of Justice | 195.1 | 1438.2 | 17 |
| 15 | ours | 6 Spirit of Hunger, 1 Territorial Matriarch | Divine Toll, Divine Storm, Hammer of Wrath, Divine Storm, Final Verdict, Hammer of Wrath, Divine Storm | 1855.9 | 14.2k | 17 |
| 20 | log | 8 Spirit of Hunger | Crusading Strikes, Divine Storm, Blade of Justice, Crusading Strikes, Divine Storm, Crusading Strikes, Hammer of Wrath, Divine Storm, Crusading Strikes, Blade of Justice, Crusading Strikes | 1963.4 | 10.5k | 14 |
| 20 | ours | 6 Spirit of Hunger | Hammer of Wrath, Final Verdict, Voracious Heart of Ula'tek, Hammer of Wrath, Divine Storm, Divine Toll, Divine Storm | 1058.5 | 4054.0 | 18 |
| 20 | ours | 6 Spirit of Hunger | Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm, Hammer of Wrath, Divine Storm | 1957.8 | 12.6k | 16 |
| 25 | log | 7 Spirit of Hunger | Divine Storm, Crusading Strikes, Hammer of Wrath, Divine Storm, Crusading Strikes, Divine Storm, Crusading Strikes, Final Verdict, Hammer of Wrath, Crusading Strikes, Divine Storm | 2032.1 | 11.8k | 13 |
| 25 | ours | 6 Spirit of Hunger | Wake of Ashes, Divine Storm, Final Verdict, Hammer of Wrath, Divine Storm, Hammer of Wrath | 4736.9 | 8592.6 | 13 |
| 25 | ours | 5 Spirit of Hunger | Divine Storm x2, Blade of Justice, Hammer of Wrath, Final Verdict | 1847.4 | 11.9k | 13 |
| 30 | log | 8 Thornclaw Gatherer | Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Final Verdict, Crusading Strikes, Judgment, Divine Storm, Crusading Strikes, Blade of Justice | 0.00 | 7387.3 | 12 |
| 30 | ours | 7 Spirit of Hunger | Divine Storm, Blade of Justice, Divine Storm, Final Verdict, Hammer of Wrath, Divine Storm, Blade of Justice | 1781.3 | 11.1k | 14 |
| 30 | ours | 5 Spirit of Hunger | Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm, Final Verdict | 810.8 | 4784.0 | 14 |
| 35 | log | 6 Territorial Matriarch | Crusading Strikes, Divine Storm, Judgment, Crusading Strikes, Divine Storm, Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Divine Steed, Wake of Ashes | 0.00 | 4016.6 | 12 |
| 35 | ours | 5 Spirit of Hunger | Divine Storm, Hammer of Wrath, Divine Storm x2, Gift of the Naaru, Blade of Justice | 1209.6 | 9351.5 | 14 |
| 35 | ours | 5 Spirit of Hunger | Judgment, Divine Storm, Blade of Justice, Divine Storm, Judgment, Rebuke | 820.4 | 4050.2 | 14 |
| 40 | log | 7 Territorial Matriarch, 1 Earthwhisper Tender | Crusading Strikes, Divine Storm, Final Verdict, Crusading Strikes, Divine Storm, Crusading Strikes, Judgment, Blade of Justice, Crusading Strikes, Rebuke | 0.00 | 4688.5 | 12 |
| 40 | ours | 6 Spirit of Hunger | Eternal Flame, Hammer of Wrath, Rebuke, Divine Storm, Blade of Justice, Divine Storm x2, Judgment | 1235.6 | 8882.3 | 14 |
| 40 | ours | 5 Spirit of Hunger, 1 Territorial Matriarch | Blade of Justice, Divine Storm, Judgment, Divine Storm, Wake of Ashes, Blade of Justice | 684.1 | 4869.3 | 14 |
| 45 | log | 6 Territorial Matriarch | Divine Storm, Crusading Strikes, Final Verdict, Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Judgment | 0.00 | 4896.9 | 12 |
| 45 | ours | 4 Spirit of Hunger | Blade of Justice, Divine Storm, Judgment, Divine Storm | 490.9 | 4085.8 | 14 |
| 45 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Divine Storm, Final Verdict, Gift of the Naaru, Divine Storm, Judgment, Divine Storm | 545.3 | 4475.6 | 14 |
| 50 | log | 4 Territorial Matriarch | Crusading Strikes, Divine Storm, Crusading Strikes, Divine Storm, Blade of Justice, Crusading Strikes, Divine Storm | 0.00 | 5004.8 | 12 |
| 50 | ours | 2 Earthwhisper Tender, 1 Spirit of Hunger | Judgment, Eternal Flame, Blade of Justice, Divine Storm | 232.8 | 2742.5 | 13 |
| 50 | ours | 4 Spirit of Hunger | Blade of Justice, Divine Storm, Blade of Justice, Divine Storm | 480.1 | 3840.2 | 13 |
| 55 | log | 2 Territorial Matriarch, 2 Thornclaw Gatherer | Crusading Strikes, Judgment, Crusading Strikes, Divine Storm, Gift of the Naaru, Crusading Strikes | 0.00 | 2418.2 | 12 |
| 55 | ours | 5 Earthwhisper Tender | Final Verdict, Wake of Ashes, Divine Storm, Final Verdict, Blade of Justice | 0.00 | 4976.3 | 12 |
| 55 | ours | 3 Spirit of Hunger | Judgment, Divine Storm, Lay on Hands, Rebuke, Blade of Justice | 427.8 | 2552.9 | 13 |

### Paladin-Retribution: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 16.5k | 6324.3 | 54.8k | 32.3k | - | - | - | - | 32.7k |
| Divine Storm | 13 | 8.00 | 1106.0 | 568.5 | 13.4k | 7468.8 | 469 | 281.0 | 30.9 | 28.6 | 6456.9 |
| Execution Sentence | 1 | 1.00 | 6119.8 | 1486.1 | 617.8 | 771.9 | 18 | 17.5 | 374.3 | 129.0 | 4479.6 |
| Light Within | 0 | 0.00 | 865.8 | 346.9 | 5243.8 | 1960.9 | 79 | 30.0 | 77.3 | 76.9 | 3801.7 |
| Sun's Avatar | 0 | 0.00 | 559.1 | 171.7 | 4935.4 | 2308.5 | 674 | 258.5 | 8.15 | 9.59 | 3014.3 |
| Hammer of Wrath | 6 | 4.00 | 1667.3 | 716.0 | 3929.1 | 2506.5 | 50 | 41.5 | 111.9 | 77.7 | 2373.9 |
| Divine Arbiter | 0 | 0.00 | 810.5 | 752.2 | 4448.6 | 2340.6 | 64 | 34.0 | 82.2 | 91.0 | 2166.3 |
| Dawnlight | 0 | 0.00 | 1274.1 | 31.6 | 2167.1 | 1475.5 | 561 | 250.5 | 6.13 | 6.02 | 1934.0 |
| Blade of Justice | 3 | 2.00 | 771.9 | 310.9 | 2036.6 | 757.7 | 139 | 82.5 | 20.2 | 13.0 | 1739.9 |
| Crusading Strikes | 21 | 0.00 | 1022.2 | 418.4 | 3134.0 | 2059.0 | 170 | 102.0 | 24.4 | 24.3 | 1678.8 |
| Sun Sear | 0 | 0.00 | 201.4 | 93.3 | 2272.2 | 1157.8 | 710 | 383.0 | 3.48 | 3.27 | 1222.6 |
| Highlord's Judgment | 0 | 0.00 | 581.6 | 280.8 | 2543.8 | 1691.8 | 42 | 25.5 | 74.4 | 77.4 | 1152.7 |
| Truth's Wake | 0 | 0.00 | 218.5 | 96.1 | 2562.5 | 1598.3 | 175 | 83.5 | 15.9 | 20.3 | 1086.6 |
| Consecration | 0 | 0.00 | 81.7 | 39.3 | 1117.7 | 547.4 | 690 | 350.5 | 1.74 | 1.67 | 612.7 |
| Wake of Ashes | 1 | 1.00 | 59.1 | 104.9 | 1451.8 | 1067.1 | 54 | 36.5 | 28.0 | 32.1 | 339.0 |
| Void Eruption | 0 | 0.00 | 30.1 | 6.59 | 360.0 | 94.3 | 61 | 15.5 | 6.40 | 6.51 | 289.2 |
| Expurgation | 0 | 0.00 | 270.3 | 178.3 | 2936.2 | 2798.4 | 193 | 148.0 | 16.6 | 20.1 | 229.7 |
| Shield of Vengeance | 0 | 0.00 | 23.4 | 11.3 | 351.8 | 180.1 | 16 | 8.50 | 23.5 | 22.5 | 183.8 |
| Rune of Critical Mass | 0 | 0.00 | 16.0 | 0.00 | 125.6 | 0.00 | 13 | 0.00 | 10.9 | - | 141.7 |
| Final Verdict | 4 | 2.50 | 538.5 | 386.8 | 0.00 | 44.8 | 4 | 2.50 | 134.6 | 172.6 | 106.9 |
| Venomfang Burst | 0 | 0.00 | 20.4 | 15.5 | 303.9 | 252.8 | 75 | 58.5 | 4.32 | 4.59 | 55.9 |
| Devour Morsel | 0 | 0.00 | 60.4 | 81.5 | 136.9 | 86.2 | 12 | 9.50 | 16.4 | 17.7 | 29.6 |
| Venomfang | 0 | 0.00 | 7.68 | 11.9 | 42.6 | 33.2 | 24 | 19.5 | 2.09 | 2.31 | 5.19 |
| Burn Incense | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Steed | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avenging Wrath | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Toll | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Protection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rebuke | 1 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 5.14 | 5.14 | 8.17 | 12 | 35.0 | 0.43 | 0.38 | -8.18 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 17.5 | 17.8 | 23.3 | 3 | 7.00 | 5.93 | 5.83 | -23.0 |
| Judgment | 2 | 2.50 | 123.2 | 86.7 | 325.9 | 475.9 | 10 | 12.5 | 44.9 | 45.0 | -113.5 |
| Acidbrood Scourge | 0 | 0.00 | 29.1 | 33.2 | 273.3 | 409.2 | 33 | 51.0 | 9.16 | 8.67 | -140.0 |
| Perfected Guillotine | 0 | 0.00 | 64.4 | 73.2 | 53.5 | 198.1 | 2 | 3.00 | 58.9 | 90.4 | -153.4 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 1 Keen-Eyed Striker | Sap | 0.00 | 0.00 | 0 |
| -10 | ours | 4 Thornclaw Gatherer | Backstab x2, Feint, Backstab x2 | 0.00 | 377.2 | 2 |
| -10 | ours | 4 Thornclaw Gatherer | Backstab x2, Feint, Backstab x2 | 0.00 | 217.4 | 2 |
| -5 | log | 1 Earthwhisper Tender | Gather Berries, Stealth, Tricks of the Trade, Shadowstep, Shadowstrike | 0.00 | 174.7 | 4 |
| -5 | ours | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Backstab, Shuriken Storm | 0.00 | 447.0 | 9 |
| -5 | ours | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Shuriken Storm, Kick, Shuriken Storm | 0.00 | 294.1 | 9 |
| 0 | log | 1 Earthwhisper Tender, 1 Spirit of Hunger | Backstab, Shuriken Storm x2, Backstab | 87.5 | 321.6 | 8 |
| 0 | ours | 2 Spirit of Hunger, 1 Earthwhisper Tender | Coup de Grace, Shuriken Toss, Shuriken Storm | 9.64 | 323.8 | 13 |
| 0 | ours | 1 Thornclaw Gatherer, 1 Spirit of Hunger | Shuriken Storm x2 | 14.1 | 344.0 | 17 |
| 5 | log | 3 Spirit of Hunger | Backstab, Potion of Recklessness, Goremaw's Bite, Shadow Blades, Shadow Dance, Voracious Heart of Ula'tek, Secret Technique x2, Shuriken Storm x2 | 2390.7 | 12.3k | 17 |
| 5 | ours | 2 Spirit of Hunger, 1 Earthwhisper Tender | Blind, Shuriken Storm, Feint, Potion of Recklessness, Crimson Vial, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance | 107.9 | 621.7 | 15 |
| 5 | ours | 3 Spirit of Hunger | Shuriken Storm, Potion of Recklessness, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Secret Technique | 707.2 | 1869.4 | 18 |
| 10 | log | 1 Spirit of Hunger | Coup de Grace, Cloak of Shadows, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Black Powder | 3383.3 | 17.1k | 18 |
| 10 | ours | 5 Spirit of Hunger | Secret Technique, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 3775.7 | 24.6k | 17 |
| 10 | ours | 2 Spirit of Hunger, 1 Territorial Matriarch, 1 Starvation Effigy | Crimson Vial, Feint, Shuriken Storm, Coup de Grace, Shuriken Storm, Black Powder | 2901.8 | 22.4k | 18 |
| 15 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Kick, Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2 | 1763.2 | 14.2k | 18 |
| 15 | ours | 4 Spirit of Hunger | Shuriken Storm, Coup de Grace, Shadow Dance, Shuriken Storm, Tricks of the Trade, Black Powder | 2863.6 | 17.0k | 17 |
| 15 | ours | 5 Spirit of Hunger | Black Powder, Shuriken Storm, Shadow Dance, Black Powder, Tricks of the Trade, Black Powder, Shuriken Storm | 2353.7 | 19.6k | 17 |
| 20 | log | 2 Spirit of Hunger | Shadow Dance, Black Powder, Shuriken Storm x2, Secret Technique x2, Shuriken Storm x2, Coup de Grace | 3953.3 | 23.1k | 14 |
| 20 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Black Powder, Shuriken Storm, Shiv, Black Powder | 1290.5 | 12.2k | 16 |
| 20 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Black Powder, Shiv, Black Powder, Shuriken Storm, Secret Technique | 1352.0 | 11.5k | 16 |
| 25 | log |  | Black Powder, Shuriken Storm x2, Black Powder x2, Shuriken Storm x2 | 1670.8 | 8162.7 | 13 |
| 25 | ours | 5 Spirit of Hunger | Shuriken Storm, Secret Technique, Shuriken Storm, Black Powder x2 | 935.6 | 7497.3 | 12 |
| 25 | ours | 5 Spirit of Hunger | Kick, Feint, Shuriken Storm, Coup de Grace, Black Powder, Stoneform, Shuriken Toss, Black Powder | 1547.8 | 9586.8 | 13 |
| 30 | log |  | Feint, Black Powder x2, Shuriken Storm x2, Black Powder x2 | 0.00 | 5080.9 | 12 |
| 30 | ours | 5 Spirit of Hunger | Shuriken Storm, Black Powder, Shuriken Storm, Feint, Coup de Grace, Black Powder | 714.8 | 4097.8 | 14 |
| 30 | ours | 5 Spirit of Hunger | Shuriken Storm, Black Powder x2, Shuriken Storm x2 | 371.0 | 3301.1 | 14 |
| 35 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Black Powder, Kick, Black Powder, Shuriken Storm x2, Feint | 0.00 | 2062.6 | 12 |
| 35 | ours | 3 Spirit of Hunger | Shuriken Storm, Evasion, Shuriken Storm x2, Feint, Crimson Vial | 104.7 | 895.9 | 14 |
| 35 | ours | 2 Spirit of Hunger | Shuriken Storm, Feint, Shuriken Storm | 106.9 | 748.7 | 14 |
| 40 | log | 2 Earthwhisper Tender | Black Powder, Shadowstep, Shadow Dance, Shuriken Storm x2, Secret Technique x2, Shuriken Storm x2, Black Powder | 0.00 | 7026.9 | 12 |
| 40 | ours | 4 Spirit of Hunger | Shuriken Storm x2, Shadow Dance, Coup de Grace, Stoneform, Secret Technique | 1046.2 | 3942.0 | 14 |
| 40 | ours | 1 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Feint, Shadow Dance, Secret Technique | 258.7 | 5436.8 | 14 |
| 45 | log | 1 Territorial Matriarch | Black Powder, Shuriken Storm x2, Coup de Grace, Black Powder, Shuriken Storm x2 | 0.00 | 4138.9 | 12 |
| 45 | ours | 4 Spirit of Hunger | Shuriken Storm, Black Powder, Shuriken Storm, Black Powder, Tricks of the Trade | 575.4 | 7366.3 | 14 |
| 45 | ours | 4 Spirit of Hunger | Shuriken Storm, Coup de Grace, Shuriken Storm, Black Powder, Tricks of the Trade, Evasion, Crimson Vial | 692.8 | 3745.8 | 14 |
| 50 | log | 1 Territorial Matriarch | Black Powder x2, Shuriken Storm x2, Goremaw's Bite, Black Powder | 0.00 | 2994.6 | 12 |
| 50 | ours | 3 Earthwhisper Tender, 2 Spirit of Hunger | Shuriken Storm, Black Powder, Shuriken Storm, Black Powder x2 | 153.6 | 3529.4 | 13 |
| 50 | ours | 5 Spirit of Hunger | Shuriken Storm, Black Powder, Shuriken Storm, Kick, Black Powder, Shuriken Storm | 349.2 | 3316.5 | 13 |
| 55 | log |  | Black Powder, Shuriken Storm x2, Black Powder x2, Shuriken Storm x2 | 0.00 | 3369.5 | 12 |
| 55 | ours | 4 Earthwhisper Tender | Shuriken Storm, Kick, Goremaw's Bite, Shuriken Storm, Shadow Dance, Secret Technique | 0.00 | 7579.3 | 12 |
| 55 | ours | 4 Spirit of Hunger | Goremaw's Bite, Feint, Shadow Dance, Secret Technique, Shuriken Storm, Coup de Grace | 1367.5 | 6120.1 | 13 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.2k | 8878.2 | 75.0k | 63.3k | - | - | - | - | 16.1k |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1622.5 | 524.1 | 9382.3 | 6257.3 | 29 | 30.0 | 379.5 | 226.0 | 4223.4 |
| Nimble Flurry | 0 | 0.00 | 0.00 | 271.8 | 10.8k | 7677.4 | 722 | 664.0 | 15.0 | 12.0 | 2881.5 |
| Shadow Blades | 1 | 1.00 | 1453.4 | 878.0 | 8826.1 | 7154.0 | 726 | 525.5 | 14.2 | 15.3 | 2247.5 |
| Black Powder | 8 | 7.00 | 641.3 | 477.6 | 10.7k | 8876.6 | 123 | 105.0 | 92.4 | 89.1 | 2006.5 |
| Secret Technique | 4 | 2.00 | 1959.3 | 1675.7 | 10.0k | 8818.0 | 82 | 89.0 | 146.4 | 117.9 | 1511.8 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 585.0 | 377.7 | 7137.0 | 6012.6 | 93 | 75.0 | 83.0 | 85.2 | 1331.7 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 377.4 | 198.3 | 4223.0 | 3324.2 | 123 | 98.0 | 37.4 | 35.9 | 1078.0 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1511.4 | 463.2 | 0.00 | 184.1 | 12 | 11.0 | 126.0 | 58.8 | 864.1 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 847.9 | 262.3 | 0.00 | 56.9 | 2 | 2.00 | 423.9 | 159.6 | 528.7 |
| Rune of Critical Mass | 0 | 0.00 | 11.8 | 0.00 | 144.4 | 0.00 | 18 | 0.00 | 8.68 | - | 156.2 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2137.6 | 2111.8 | 4275.2 | 4222.3 | 48 | 835.5 | 133.6 | 7.58 | 78.7 |
| Backstab | 3 | 0.00 | 42.3 | 0.00 | 32.9 | 0.00 | 3 | 0.00 | 25.1 | - | 75.2 |
| Goremaw's Bite | 1 | 1.00 | 221.0 | 185.7 | 432.7 | 396.9 | 36 | 39.0 | 18.2 | 14.9 | 71.1 |
| Instant Poison | 0 | 0.00 | 44.8 | 30.3 | 120.0 | 129.7 | 174 | 159.0 | 0.95 | 1.01 | 4.80 |
| Cloak of Shadows | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 1 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 2.97 | 3.15 | 8.90 | 11.3 | 32 | 39.0 | 0.37 | 0.37 | -2.55 |
| Shuriken Toss | 0 | 1.00 | 0.00 | 2.67 | 0.00 | 0.00 | 0 | 1.00 | - | 2.67 | -2.67 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 8.89 | 17.8 | 20.7 | 4 | 5.00 | 5.93 | 5.92 | -5.87 |
| Lashe Macabre | 0 | 0.00 | 83.9 | 141.7 | 610.9 | 559.4 | 12 | 11.0 | 57.9 | 63.7 | -6.33 |
| Void Eruption | 0 | 0.00 | 9.95 | 15.0 | 193.1 | 198.8 | 29 | 40.5 | 7.00 | 5.28 | -10.7 |
| Auto Attack | 0 | 0.00 | 418.8 | 355.2 | 17.0 | 95.5 | 106 | 83.0 | 4.11 | 5.43 | -15.0 |
| Shiv | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 16.8 | 0 | 1.00 | - | 16.8 | -16.8 |
| Breath of Corruption | 0 | 0.00 | 0.00 | 20.3 | 36.1 | 42.4 | 2 | 2.50 | 18.0 | 25.1 | -26.6 |
| Devour Morsel | 0 | 0.00 | 117.3 | 153.8 | 115.5 | 142.6 | 13 | 13.5 | 17.9 | 22.0 | -63.6 |
| Lingering Shadow | 0 | 0.00 | 505.1 | 438.0 | 4295.5 | 4501.3 | 371 | 255.5 | 12.9 | 19.3 | -138.7 |
| Unseen Blade | 0 | 0.00 | 370.5 | 0.00 | 0.00 | 517.0 | 8 | 7.00 | 46.3 | 73.9 | -146.5 |
| Acidbrood Scourge | 0 | 0.00 | 18.2 | 26.6 | 208.6 | 395.8 | 26 | 52.5 | 8.73 | 8.05 | -195.6 |
| Shuriken Storm | 20 | 9.50 | 260.4 | 256.2 | 3326.0 | 3660.6 | 149 | 139.5 | 24.1 | 28.1 | -330.5 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours |  | Riptide, Healing Stream Totem, Wind Shear, Riptide, Unleash Life | 0.00 | 150.9 | 5 |
| -10 | ours |  | Soulcoiler Ritual Vessel, Spiritwalker's Grace, Stormstream Totem, Healing Wave, Healing Surge | 0.00 | 0.00 | 0 |
| -5 | log |  | Riptide | 0.00 | 0.00 | 0 |
| -5 | ours | 1 Earthwhisper Tender | Riptide, Flame Shock | 0.00 | 204.1 | 4 |
| -5 | ours |  | Riptide | 0.00 | 126.2 | 5 |
| 0 | log |  | Surging Totem, Unleash Life, Healing Stream Totem, Chain Heal, Riptide, Nature's Swiftness, Stormstream Totem, Chain Heal | 0.00 | 235.1 | 8 |
| 0 | ours |  | Healing Stream Totem, Riptide, Stoneform, Surging Totem | 0.00 | 114.0 | 6 |
| 0 | ours |  | Stormstream Totem, Surging Totem, Healing Stream Totem, Wind Shear, Riptide | 0.00 | 131.7 | 5 |
| 5 | log | 1 Earthwhisper Tender | Totemic Projection, Heroism, Wind Shear, Chain Heal, Riptide, Healing Stream Totem, Chain Heal | 137.2 | 693.7 | 14 |
| 5 | ours |  | Nature's Swiftness, Chain Heal, Heroism, Chain Heal, Stormstream Totem | 85.1 | 631.9 | 14 |
| 5 | ours |  | Nature's Swiftness, Stoneform, Riptide, Heroism | 16.0 | 405.0 | 14 |
| 10 | log | 1 Thornclaw Gatherer | Chain Lightning, Riptide, Healing Wave x2 | 35.4 | 730.5 | 18 |
| 10 | ours |  | Spiritwalker's Grace, Stormstream Totem, Purify Spirit, Skyfury | 84.9 | 651.4 | 17 |
| 10 | ours |  | Stormstream Totem | 48.5 | 857.9 | 18 |
| 15 | log |  | Purify Spirit, Riptide, Healing Wave, Totemic Projection, Stormstream Totem, Chain Heal | 50.5 | 423.4 | 10 |
| 15 | ours |  | Riptide, Unleash Life, Healing Stream Totem, Chain Heal | 0.00 | 561.4 | 12 |
| 15 | ours |  | Healing Stream Totem, Riptide | 33.1 | 343.6 | 12 |
| 20 | log |  | Unleash Life, Healing Stream Totem, Chain Heal | 0.00 | 877.3 | 10 |
| 20 | ours | 2 Spirit of Hunger | Chain Lightning, Purify Spirit, Chain Lightning | 143.7 | 619.7 | 13 |
| 20 | ours | 2 Spirit of Hunger | Chain Lightning, Healing Stream Totem, Flame Shock, Chain Heal | 77.1 | 578.1 | 13 |
| 25 | log |  | Riptide, Surging Totem, Healing Tide Totem, Chain Heal, Healing Wave | 26.2 | 751.2 | 13 |
| 25 | ours |  | Wind Shear, Healing Tide Totem | 114.9 | 659.6 | 11 |
| 25 | ours |  | Chain Heal x2, Surging Totem, Healing Tide Totem | 26.7 | 310.9 | 11 |
| 30 | log | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Chain Lightning x2, Capacitor Totem, Riptide, Totemic Projection | 0.00 | 1216.6 | 12 |
| 30 | ours |  |  | 0.00 | 81.7 | 1 |
| 30 | ours |  |  | 42.7 | 476.6 | 11 |
| 35 | log |  | Healing Wave, Riptide, Healing Stream Totem, Chain Heal | 0.00 | 673.4 | 12 |
| 35 | ours |  |  | 0.00 | 31.3 | 1 |
| 35 | ours |  | Riptide | 89.0 | 684.3 | 13 |
| 40 | log |  | Riptide, Unstable Felheart Crystal, Healing Wave, Unleash Life | 0.00 | 854.0 | 11 |
| 40 | ours |  | Healing Wave, Healing Surge, Purify Spirit, Surging Totem, Healing Wave, Healing Surge | 0.00 | 112.5 | 5 |
| 40 | ours |  | Purify Spirit, Concentrated Silvermoon Health Potion, Healing Stream Totem, Riptide, Healing Wave, Healing Surge | 83.2 | 761.0 | 13 |
| 45 | log | 1 Thornclaw Gatherer | Chain Heal, Chain Lightning, Riptide, Liquid Luster | 0.00 | 431.7 | 6 |
| 45 | ours |  | Healing Stream Totem, Riptide, Healing Surge | 0.00 | 357.4 | 10 |
| 45 | ours |  | Healing Surge, Riptide, Healing Surge, Wind Shear, Healing Wave | 34.7 | 318.9 | 10 |
| 50 | log |  | Healing Wave x2, Surging Totem, Riptide | 0.00 | 138.3 | 5 |
| 50 | ours |  | Spirit Link Totem | 0.00 | 278.1 | 9 |
| 50 | ours |  |  | 0.00 | 235.8 | 7 |
| 55 | log | 1 Earthwhisper Tender | Healing Wave, Healing Stream Totem, Chain Heal, Astral Shift, Wind Shear, Riptide | 0.00 | 643.6 | 12 |
| 55 | ours |  | Purify Spirit, Healing Stream Totem, Healing Wave, Liquid Luster, Riptide | 0.00 | 600.5 | 11 |
| 55 | ours |  | Liquid Luster, Spirit Link Totem | 0.00 | 0.00 | 0 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 249.3 | 312.9 | 3592.9 | 2932.5 | - | - | - | - | 596.8 |
| Acid Rain | 0 | 0.00 | 249.3 | 158.2 | 3437.1 | 2623.2 | 165 | 121.5 | 22.3 | 22.9 | 905.1 |
| Auto Attack | 0 | 0.00 | 0.00 | 0.00 | 0.60 | 0.00 | 1 | 0.00 | 0.60 | - | 0.60 |
| Healing Tide Totem | 1 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 2 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 4 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 1.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 3 | 2.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Nature's Swiftness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 7 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wind Shear | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 5 | 2.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 1.46 | 0 | 4.00 | - | 0.36 | -1.46 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 2.92 | 0 | 0.50 | - | 5.85 | -2.92 |
| Flame Shock | 0 | 0.50 | 0.00 | 17.0 | 0.00 | 31.8 | 0 | 8.00 | - | 6.10 | -48.8 |
| Chain Lightning | 1 | 1.50 | 0.00 | 137.7 | 155.1 | 273.1 | 3 | 4.50 | 51.7 | 91.3 | -255.7 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  | Sweeping Strikes | 0.00 | 0.00 | 0 |
| -10 | ours | 4 Thornclaw Gatherer | Overpower x2, Slam, Cleave | 0.00 | 422.1 | 2 |
| -10 | ours | 3 Thornclaw Gatherer | Overpower, Mortal Strike, Overpower | 0.00 | 437.6 | 2 |
| -5 | log | 2 Earthwhisper Tender | Overpower, Pummel | 0.00 | 155.8 | 2 |
| -5 | ours | 3 Earthwhisper Tender, 1 Thornclaw Gatherer | Overpower, Battle Stance, Mortal Strike, Cleave, Pummel, Execute | 0.00 | 1540.1 | 9 |
| -5 | ours | 4 Thornclaw Gatherer, 1 Earthwhisper Tender | Cleave, Overpower, Heroic Strike, Battle Stance, Cleave, Mortal Strike | 0.00 | 1033.2 | 9 |
| 0 | log | 2 Earthwhisper Tender | Execute, Cleave, Overpower | 0.00 | 933.8 | 6 |
| 0 | ours | 3 Earthwhisper Tender | Slam, Overpower, Cleave | 0.00 | 361.7 | 6 |
| 0 | ours | 2 Earthwhisper Tender | Overpower, Cleave | 5.53 | 535.1 | 17 |
| 5 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Cleave, Overpower, Mortal Strike, Battle Stance, Cleave, Potion of Recklessness, Slam | 886.8 | 3228.9 | 17 |
| 5 | ours | 3 Spirit of Hunger | Mortal Strike, Cleave, Execute, Shadowmeld, Rallying Cry | 556.7 | 1891.6 | 16 |
| 5 | ours | 2 Spirit of Hunger, 1 Territorial Matriarch | Defensive Stance, Execute, Overpower, Cleave, Shadowmeld, Rallying Cry | 355.8 | 2055.8 | 18 |
| 10 | log | 3 Spirit of Hunger | Avatar, Colossus Smash, Execute, Cleave, Die by the Sword, Bladestorm, Mortal Strike x2 | 1620.8 | 6949.2 | 18 |
| 10 | ours | 5 Spirit of Hunger | Spell Reflection, Cleave, Potion of Recklessness, Mortal Strike, Avatar, Execute, Colossus Smash, Cleave | 1236.0 | 7176.1 | 18 |
| 10 | ours | 2 Spirit of Hunger, 1 Starvation Effigy | Spell Reflection, Potion of Recklessness, Mortal Strike, Cleave, Avatar, Die by the Sword, Cleave | 582.3 | 1947.3 | 18 |
| 15 | log | 6 Spirit of Hunger, 1 Earthwhisper Tender | Mortal Strike, Pummel, Mortal Strike x2, Execute, Cleave, Overpower, Execute | 2829.2 | 9642.8 | 18 |
| 15 | ours | 1 Spirit of Hunger | Battle Shout, Bladestorm, Execute | 1977.4 | 9657.9 | 17 |
| 15 | ours | 2 Spirit of Hunger | Battle Stance, Cleave, Sweeping Strikes, Cleave | 484.6 | 1596.2 | 17 |
| 20 | log | 4 Spirit of Hunger | Cleave, Overpower, Execute, Sweeping Strikes, Cleave, Mortal Strike, Execute | 1911.8 | 7710.9 | 14 |
| 20 | ours | 7 Spirit of Hunger | Execute, Cleave, Execute, Overpower, Cleave, Overpower, Mortal Strike | 3205.0 | 11.4k | 17 |
| 20 | ours | 1 Spirit of Hunger | Cleave | 235.5 | 849.5 | 13 |
| 25 | log | 3 Spirit of Hunger | Cleave, Execute, Overpower, Cleave, Bladestorm, Mortal Strike | 1547.1 | 5301.0 | 13 |
| 25 | ours | 3 Spirit of Hunger | Sweeping Strikes, Execute, Cleave, Bladestorm | 1374.6 | 5390.9 | 12 |
| 25 | ours | 2 Spirit of Hunger, 1 Territorial Matriarch | Cleave x2, Defensive Stance, Execute | 519.5 | 2652.5 | 13 |
| 30 | log | 3 Thornclaw Gatherer, 3 Territorial Matriarch, 1 Earthwhisper Tender | Mortal Strike x2, Pummel, Mortal Strike x2, Cleave, Execute, Overpower, Cleave | 0.00 | 8038.6 | 12 |
| 30 | ours | 5 Spirit of Hunger | Cleave, Execute, Overpower, Cleave, Execute | 2275.6 | 7981.1 | 14 |
| 30 | ours | 2 Spirit of Hunger | Bladestorm, Pummel, Execute, Cleave | 1231.7 | 6741.5 | 14 |
| 35 | log | 4 Territorial Matriarch | Execute, Overpower, Cleave, Mortal Strike, Execute, Spell Reflection, Cleave | 0.00 | 6242.0 | 12 |
| 35 | ours | 7 Spirit of Hunger | Overpower, Mortal Strike, Defensive Stance, Cleave, Execute, Overpower, Cleave, Execute | 2280.6 | 5736.0 | 14 |
| 35 | ours | 6 Spirit of Hunger | Overpower x2, Spell Reflection, Cleave, Execute, Overpower, Mortal Strike | 1496.8 | 4636.7 | 14 |
| 40 | log | 3 Territorial Matriarch | Overpower, Heroic Leap, Execute, Colossus Smash, Cleave, Execute | 0.00 | 3923.8 | 12 |
| 40 | ours | 5 Spirit of Hunger | Battle Stance, Overpower, Cleave, Mortal Strike, Overpower, Cleave | 1289.6 | 2864.3 | 14 |
| 40 | ours | 2 Spirit of Hunger, 2 Territorial Matriarch, 1 Thornclaw Gatherer | Battle Stance, Cleave, Impending Victory, Execute, Cleave, Colossus Smash | 710.2 | 3758.6 | 14 |
| 45 | log | 3 Territorial Matriarch | Overpower, Cleave, Bladestorm, Mortal Strike x2 | 0.00 | 7282.4 | 12 |
| 45 | ours | 3 Spirit of Hunger, 1 Earthwhisper Tender | Colossus Smash, Bladestorm, Defensive Stance, Storm Bolt, Pummel, Execute | 740.8 | 6155.9 | 14 |
| 45 | ours | 3 Spirit of Hunger | Bladestorm, Execute, Defensive Stance, Execute | 1633.1 | 7843.7 | 13 |
| 50 | log | 4 Territorial Matriarch, 1 Earthwhisper Tender | Mortal Strike, Pummel, Mortal Strike x2, Execute, Cleave, Sweeping Strikes | 0.00 | 5627.1 | 12 |
| 50 | ours | 3 Earthwhisper Tender, 2 Spirit of Hunger | Execute, Cleave, Overpower, Mortal Strike, Execute | 836.2 | 5089.5 | 13 |
| 50 | ours | 5 Spirit of Hunger | Cleave, Overpower x2, Mortal Strike, Cleave | 1426.7 | 3376.7 | 13 |
| 55 | log | 2 Thornclaw Gatherer, 1 Territorial Matriarch, 1 Earthwhisper Tender | Overpower, Execute, Cleave, Overpower, Mortal Strike | 0.00 | 4128.5 | 12 |
| 55 | ours | 4 Earthwhisper Tender | Cleave, Battle Stance, Sweeping Strikes, Overpower, Execute, Bladestorm | 0.00 | 3482.6 | 12 |
| 55 | ours | 2 Spirit of Hunger, 2 Starvation Effigy | Sweeping Strikes, Execute, Mortal Strike, Cleave, Slam, Spell Reflection | 498.3 | 2104.1 | 13 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 8795.8 | 5115.2 | 33.3k | 22.3k | - | - | - | - | 14.7k |
| Bladestorm | 2 | 1.00 | 428.4 | 296.6 | 7375.2 | 4265.3 | 196 | 104.0 | 39.8 | 43.9 | 3241.6 |
| Reap the Storm | 0 | 0.00 | 509.6 | 429.6 | 8189.2 | 6355.2 | 99 | 76.5 | 87.9 | 88.7 | 1914.0 |
| Dreadnaught | 0 | 0.00 | 0.00 | 46.8 | 2763.4 | 1047.0 | 89 | 39.0 | 31.0 | 28.0 | 1669.6 |
| Cleave | 9 | 8.00 | 320.1 | 211.6 | 4869.5 | 3616.3 | 107 | 101.5 | 48.5 | 37.7 | 1361.8 |
| Execute | 8 | 4.00 | 1176.8 | 588.8 | 1387.2 | 773.1 | 16 | 8.00 | 160.3 | 170.2 | 1202.1 |
| Heroic Strike | 0 | 0.00 | 872.7 | 330.5 | 827.5 | 369.0 | 6 | 3.00 | 283.4 | 233.2 | 1000.7 |
| Overpower | 5 | 2.50 | 651.7 | 193.6 | 721.8 | 252.7 | 10 | 4.00 | 137.3 | 111.6 | 927.2 |
| Slayer's Strike | 0 | 0.00 | 1567.1 | 935.9 | 0.00 | 23.8 | 12 | 9.50 | 130.6 | 101.0 | 607.5 |
| Deep Wounds | 0 | 0.00 | 588.2 | 335.2 | 565.3 | 352.8 | 104 | 73.5 | 11.1 | 9.36 | 465.4 |
| Mortal Strike | 8 | 2.00 | 1156.3 | 754.5 | 253.2 | 232.6 | 10 | 7.50 | 141.0 | 131.6 | 422.4 |
| Rune of Critical Mass | 0 | 0.00 | 21.6 | 0.00 | 341.4 | 0.00 | 28 | 0.00 | 13.0 | - | 363.0 |
| Venomfang Burst | 0 | 0.00 | 35.2 | 16.1 | 573.4 | 234.3 | 119 | 50.0 | 5.11 | 5.01 | 358.2 |
| Perfected Guillotine | 0 | 0.00 | 122.0 | 66.7 | 371.1 | 84.0 | 6 | 1.50 | 82.2 | 100.4 | 342.4 |
| Concussive Slam | 0 | 0.00 | 0.00 | 6.84 | 1727.9 | 1384.2 | 115 | 100.0 | 15.0 | 13.9 | 336.9 |
| Slam | 1 | 0.50 | 494.2 | 382.2 | 588.6 | 375.6 | 12 | 9.50 | 90.2 | 79.8 | 325.0 |
| Auto Attack | 0 | 0.00 | 636.9 | 348.9 | 64.7 | 83.9 | 18 | 11.0 | 39.0 | 39.3 | 268.7 |
| Colossus Smash | 1 | 0.50 | 31.4 | 17.0 | 470.4 | 251.5 | 18 | 8.50 | 27.9 | 31.6 | 233.2 |
| Acidbrood Scourge | 0 | 0.00 | 33.7 | 18.6 | 444.5 | 324.1 | 46 | 40.5 | 10.4 | 8.46 | 135.5 |
| Venomfang | 0 | 0.00 | 27.1 | 10.0 | 58.4 | 43.8 | 38 | 24.0 | 2.25 | 2.24 | 31.6 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 8.89 | 35.0 | 14.5 | 6 | 4.00 | 5.83 | 5.86 | 11.6 |
| Pummel | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 3.52 | 13.8 | 10.6 | 38 | 38.0 | 0.36 | 0.37 | -0.36 |
| Charge | 0 | 0.00 | 0.00 | 1.39 | 0.00 | 0.00 | 0 | 0.50 | - | 2.77 | -1.39 |
| Void Eruption | 0 | 0.00 | 9.29 | 12.7 | 239.1 | 250.6 | 36 | 38.5 | 6.90 | 6.84 | -14.9 |
| Rend | 0 | 0.00 | 113.6 | 99.3 | 1402.5 | 1461.0 | 181 | 205.0 | 8.38 | 7.61 | -44.2 |
| Earth Bolt | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 478.4 | 0 | 0.50 | - | 956.7 | -478.4 |

Note: no target changes by the auto attack for: Paladin-Retribution (no swing in the log), Shaman-Restoration

