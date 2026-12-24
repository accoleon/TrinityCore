# mplus-compare: GLnc8tjfHygRvNd4#13 against w3

Command: `mplus-compare align --ref 27217303 --level 24 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dm/w3/bots-events.sqlite.zst --party aa,ac --on 245855 --out /tmp/dm/al/w3-ret`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 300 s of the key, pets with their owner
- source: abilities: seconds 0 to 29, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Spirit of Hunger | log | 29.3 | 0.00 | 29.3 | 29.3 | 41.6k |
| Spirit of Hunger | w3 run 2 ac | 30.9 | 0.00 | 35.0 | 35.0 | 41.2k |
| Spirit of Hunger | w3 run 2 aa | 35.0 | 0.00 | 36.3 | 36.3 | 41.4k |

### first damage after the pull (the first damage of each side from 0 to 300 s of the key)

| spec | side | key s | s after the pull | creature struck | tank had struck it |
|---|---|---|---|---|---|
| Druid-Guardian | log | 20.9 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w3 run 2 ac | 13.3 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w3 run 2 aa | 13.4 | 0.0 | Thornclaw Gatherer | - |
| Paladin-Retribution | log | 34.3 | 13.4 | Spirit of Hunger | yes |
| Paladin-Retribution | w3 run 2 ac | 27.8 | 14.5 | Curious Yearling | yes |
| Paladin-Retribution | w3 run 2 aa | 22.1 | 8.8 | Thornclaw Gatherer | yes |
| Rogue-Subtlety | log | 28.3 | 7.4 | Earthwhisper Tender | yes |
| Rogue-Subtlety | w3 run 2 ac | 19.3 | 6.0 | Thornclaw Gatherer | yes |
| Rogue-Subtlety | w3 run 2 aa | 19.2 | 5.9 | Thornclaw Gatherer | yes |
| Shaman-Restoration | log | 31.6 | 10.7 | Thornclaw Gatherer | yes |
| Shaman-Restoration | w3 run 2 ac | 29.6 | 16.3 | Earthwhisper Tender | yes |
| Shaman-Restoration | w3 run 2 aa | 22.2 | 8.9 | Thornclaw Gatherer | yes |
| Warrior-Arms | log | 28.9 | 7.9 | Thornclaw Gatherer | yes |
| Warrior-Arms | w3 run 2 ac | 15.9 | 2.6 | Thornclaw Gatherer | yes |
| Warrior-Arms | w3 run 2 aa | 19.2 | 5.9 | Thornclaw Gatherer | yes |

### damage in the first 35 s after the first hit on Spirit of Hunger

| member | side | all k | on Spirit of Hunger k |
|---|---|---|---|
| party | log | 262.4k | 41.6k |
| party | w3 run 2 ac | 263.4k | 41.2k |
| party | w3 run 2 aa | 253.4k | 40.7k |
| Druid-Guardian | log | 32.6k | 2776.3 |
| Druid-Guardian | w3 run 2 ac | 55.3k | 4974.8 |
| Druid-Guardian | w3 run 2 aa | 53.2k | 4889.2 |
| Paladin-Retribution | log | 80.5k | 16.5k |
| Paladin-Retribution | w3 run 2 ac | 79.3k | 16.0k |
| Paladin-Retribution | w3 run 2 aa | 79.4k | 16.7k |
| Rogue-Subtlety | log | 93.5k | 13.2k |
| Rogue-Subtlety | w3 run 2 ac | 75.7k | 9669.8 |
| Rogue-Subtlety | w3 run 2 aa | 69.5k | 9450.5 |
| Shaman-Restoration | log | 5177.2 | 249.3 |
| Shaman-Restoration | w3 run 2 ac | 1499.2 | 169.0 |
| Shaman-Restoration | w3 run 2 aa | 4217.0 | 410.5 |
| Warrior-Arms | log | 50.6k | 8795.8 |
| Warrior-Arms | w3 run 2 ac | 51.5k | 10.5k |
| Warrior-Arms | w3 run 2 aa | 47.1k | 9255.0 |

### Spirit of Hunger: its death and casts, seconds after the first hit on it

| side | first hit, key s | died |
|---|---|---|
| log | 29.3 | 29.4 |
| w3 run 2 ac | 30.9 | 35.0 |
| w3 run 2 aa | 35.0 | 36.3 |

### target changes by the auto attack, key seconds

| spec | side | s | changes a min | back to the earlier a min | interrupts | off the swing target | swings turned to it |
|---|---|---|---|---|---|---|---|
| Druid-Guardian | log | 0-300 | 6.6 | 2.5 | 7 | 6 | 1 |
| Druid-Guardian | w3 run 2 ac | 0-300 | 11.8 | 4.4 | 2 | 2 | 0 |
| Rogue-Subtlety | log | 0-300 | 1.9 | 0.3 | 9 | 6 | 0 |
| Rogue-Subtlety | w3 run 2 ac | 0-300 | 16.0 | 11.1 | 0 | 0 | 0 |
| Warrior-Arms | log | 0-300 | 5.2 | 1.2 | 10 | 8 | 0 |
| Warrior-Arms | w3 run 2 ac | 0-300 | 10.8 | 5.0 | 1 | 0 | 0 |
| Druid-Guardian | log | 0-300 | 6.6 | 2.5 | 7 | 6 | 1 |
| Druid-Guardian | w3 run 2 aa | 0-300 | 9.7 | 2.4 | 2 | 2 | 0 |
| Rogue-Subtlety | log | 0-300 | 1.9 | 0.3 | 9 | 6 | 0 |
| Rogue-Subtlety | w3 run 2 aa | 0-300 | 10.1 | 6.5 | 1 | 1 | 0 |
| Warrior-Arms | log | 0-300 | 5.2 | 1.2 | 10 | 8 | 0 |
| Warrior-Arms | w3 run 2 aa | 0-300 | 6.8 | 3.8 | 1 | 0 | 0 |

### our target changes by the reason of the target row before them

| spec | side | reason | changes |
|---|---|---|---|
| Druid-Guardian | w3 run 2 ac | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 9 |
| Druid-Guardian | w3 run 2 ac | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 2 |
| Druid-Guardian | w3 run 2 ac | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 2 |
| Druid-Guardian | w3 run 2 ac | drop: it died | 1 |
| Druid-Guardian | w3 run 2 ac | drop: it is gone from the map | 1 |
| Druid-Guardian | w3 run 2 ac | no target row | 1 |
| Rogue-Subtlety | w3 run 2 ac | no target row | 16 |
| Rogue-Subtlety | w3 run 2 ac | drop: it switches to X (attack: the controller's focus order N) | 4 |
| Rogue-Subtlety | w3 run 2 ac | drop: X is in reach of the held spot | 1 |
| Rogue-Subtlety | w3 run 2 ac | drop: it brings a caster into the stack | 1 |
| Rogue-Subtlety | w3 run 2 ac | drop: it is out of the reach of the chained pull's wait point | 1 |
| Warrior-Arms | w3 run 2 ac | no target row | 5 |
| Warrior-Arms | w3 run 2 ac | drop: X is in reach of the held spot | 3 |
| Warrior-Arms | w3 run 2 ac | drop: it switches to X (attack: the controller's focus order N) | 2 |
| Warrior-Arms | w3 run 2 ac | drop: it brings a caster into the stack | 1 |
| Warrior-Arms | w3 run 2 ac | drop: it cannot be struck now | 1 |
| Warrior-Arms | w3 run 2 ac | drop: it is out of the reach of the chained pull's wait point | 1 |
| Druid-Guardian | w3 run 2 aa | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 9 |
| Druid-Guardian | w3 run 2 aa | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 2 |
| Druid-Guardian | w3 run 2 aa | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 1 |
| Rogue-Subtlety | w3 run 2 aa | no target row | 7 |
| Rogue-Subtlety | w3 run 2 aa | drop: it switches to X (attack: the controller's focus order N) | 3 |
| Rogue-Subtlety | w3 run 2 aa | drop: it died | 2 |
| Rogue-Subtlety | w3 run 2 aa | drop: it is out of the reach of the chained pull's wait point | 2 |
| Warrior-Arms | w3 run 2 aa | no target row | 4 |
| Warrior-Arms | w3 run 2 aa | drop: it is out of the reach of the chained pull's wait point | 2 |
| Warrior-Arms | w3 run 2 aa | drop: it switches to X (attack: the controller's focus order N) | 2 |
| Warrior-Arms | w3 run 2 aa | drop: it switches to X (attack: it carries the party's Skull mark) | 1 |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| Druid-Guardian | log | 27.2k | 2776.3 | 6 | 0.50 | Spirit of Hunger 50%, Starvation Effigy 33%, Keen-Eyed Striker 17% |
| Druid-Guardian | w3 run 2 ac | 48.1k | 4240.2 | 15 | 0.13 | Starvation Effigy 33%, Curious Yearling 27%, Spirit of Hunger 13% |
| Druid-Guardian | w3 run 2 aa | 44.4k | 3943.6 | 14 | 0.21 | Territorial Matriarch 29%, Curious Yearling 21%, Spirit of Hunger 21% |
| Paladin-Retribution | log | 71.3k | 16.5k | 18 | 0.89 | Spirit of Hunger 89%, Warding Incense 6%, Earthwhisper Tender 6% |
| Paladin-Retribution | w3 run 2 ac | 66.4k | 14.0k | 14 | 0.71 | Spirit of Hunger 71%, Earthwhisper Tender 14%, Territorial Matriarch 14% |
| Paladin-Retribution | w3 run 2 aa | 67.6k | 15.0k | 12 | 1.00 | Spirit of Hunger 100% |
| Rogue-Subtlety | log | 88.2k | 13.2k | 6 | 0.83 | Spirit of Hunger 83%, Earthwhisper Tender 17% |
| Rogue-Subtlety | w3 run 2 ac | 70.0k | 8852.4 | 10 | 0.80 | Spirit of Hunger 80%, Thornclaw Gatherer 10%, Territorial Matriarch 10% |
| Rogue-Subtlety | w3 run 2 aa | 63.8k | 8938.4 | 9 | 1.00 | Spirit of Hunger 100% |
| Shaman-Restoration | log | 3842.2 | 249.3 | 2 | 0.00 | Earthwhisper Tender 50%, Thornclaw Gatherer 50% |
| Shaman-Restoration | w3 run 2 ac | 1499.2 | 169.0 | 0 | 0.00 |  |
| Shaman-Restoration | w3 run 2 aa | 3406.5 | 277.1 | 1 | 1.00 | Spirit of Hunger 100% |
| Warrior-Arms | log | 42.1k | 8795.8 | 9 | 0.67 | Spirit of Hunger 67%, Earthwhisper Tender 33% |
| Warrior-Arms | w3 run 2 ac | 42.6k | 8727.4 | 10 | 0.60 | Spirit of Hunger 60%, Territorial Matriarch 40% |
| Warrior-Arms | w3 run 2 aa | 38.4k | 7298.7 | 9 | 1.00 | Spirit of Hunger 100% |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 3 Thornclaw Gatherer | Stampeding Roar, Moonfire x3 | 0.00 | 66.3 | 3 |
| -10 | ours | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Moonfire, Skull Bash | 0.00 | 292.1 | 9 |
| -10 | ours | 3 Thornclaw Gatherer | Thrash, Ironfur, Moonfire, Ironfur, Thrash | 0.00 | 975.3 | 11 |
| -5 | log | 3 Earthwhisper Tender, 2 Territorial Matriarch, 1 Thornclaw Gatherer | Moonfire x2, Skull Bash x2, Thrash, Ironfur, Growl, Moonfire | 0.00 | 291.7 | 7 |
| -5 | ours | 1 Curious Yearling | Frenzied Regeneration, Thrash, Ironfur x2 | 0.00 | 916.6 | 14 |
| -5 | ours | 3 Thornclaw Gatherer | Ironfur, Moonfire x3 | 0.00 | 797.5 | 13 |
| 0 | log | 3 Spirit of Hunger, 1 Keen-Eyed Striker | Moonfire, Barkskin, Thrash, Swipe, Moonfire, Lunar Beam x2 | 124.5 | 419.8 | 11 |
| 0 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer, 1 Curious Yearling | Thrash, Ironfur, Mangle, Ironfur, Moonfire, Ironfur, Moonfire | 279.6 | 1286.9 | 17 |
| 0 | ours | 2 Keen-Eyed Striker, 1 Curious Yearling, 1 Spirit of Hunger | Growl, Thrash, Ironfur, Moonfire, Ironfur, Moonfire, Frenzied Regeneration | 90.7 | 784.2 | 17 |
| 5 | log | 1 Starvation Effigy | Ironfur, Thrash, Incarnation: Guardian of Ursoc, Liquid Luster, Wild Guardian, Voracious Heart of Ula'tek, Thrash, Ironfur, Swipe, Thrash, Ironfur, Mangle | 570.3 | 4163.1 | 18 |
| 5 | ours | 3 Curious Yearling, 2 Starvation Effigy, 1 Keen-Eyed Striker | Lunar Beam, Ironfur, Growl, Incarnation: Guardian of Ursoc, Liquid Luster, Voracious Heart of Ula'tek, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle | 466.7 | 8108.9 | 18 |
| 5 | ours | 2 Spirit of Hunger, 1 Curious Yearling, 1 Thornclaw Gatherer | Thrash, Ironfur, Lunar Beam, Ironfur, Mangle, Incarnation: Guardian of Ursoc, Liquid Luster, Voracious Heart of Ula'tek, Thrash, Ironfur, Frenzied Regeneration, Ironfur | 570.9 | 5122.8 | 18 |
| 10 | log | 1 Starvation Effigy | Ironfur, Thrash, Swipe, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur | 498.9 | 6537.2 | 18 |
| 10 | ours | 3 Starvation Effigy, 2 Territorial Matriarch | Ironfur, Thrash, Mangle, Ironfur, Thrash, Mangle, Ironfur x2, Thrash | 667.9 | 12.0k | 18 |
| 10 | ours | 4 Territorial Matriarch, 1 Curious Yearling, 1 Thornclaw Gatherer | Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle | 574.8 | 10.6k | 18 |
| 15 | log | 3 Earthwhisper Tender, 2 Spirit of Hunger | Mangle, Skull Bash x2, Ironfur x2, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle | 533.1 | 5761.8 | 18 |
| 15 | ours | 5 Spirit of Hunger | Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Soothe, Thrash | 1042.6 | 10.4k | 17 |
| 15 | ours | 3 Starvation Effigy, 1 Territorial Matriarch, 1 Spirit of Hunger | Ironfur, Thrash, Mangle, Ironfur, Thrash, Skull Bash, Ironfur, Thrash, Ironfur, Mangle | 780.7 | 9299.8 | 18 |
| 20 | log | 1 Territorial Matriarch | Ironfur, Thrash, Frenzied Regeneration, Thrash, Ironfur, Soothe, Thrash, Ironfur | 416.2 | 4052.9 | 14 |
| 20 | ours | 5 Spirit of Hunger | Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Mangle, Ironfur | 738.3 | 4809.7 | 13 |
| 20 | ours | 5 Spirit of Hunger | Thrash, Ironfur, Soothe, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle | 871.9 | 8399.7 | 15 |
| 25 | log | 2 Spirit of Hunger | Remove Corruption, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 633.3 | 4640.3 | 13 |
| 25 | ours | 5 Spirit of Hunger, 1 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur x2, Thrash, Mangle | 1278.7 | 7999.0 | 12 |
| 25 | ours | 5 Spirit of Hunger | Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur | 1100.8 | 6550.5 | 13 |
| 30 | log | 2 Thornclaw Gatherer | Ironfur, Mangle, Ironfur x2, Thrash, Frenzied Regeneration, Ironfur, Thrash, Moonfire, Ironfur | 0.00 | 4235.8 | 12 |
| 30 | ours | 2 Starvation Effigy, 1 Spirit of Hunger, 1 Keen-Eyed Striker | Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur | 501.1 | 5778.7 | 13 |
| 30 | ours | 5 Spirit of Hunger | Mangle, Ironfur, Thrash, Soothe, Ironfur, Thrash, Ironfur, Mangle, Thrash | 899.4 | 7502.9 | 14 |
| 35 | log | 3 Territorial Matriarch | Thrash, Moonfire, Ironfur, Thrash, Soothe, Ironfur x2, Thrash, Moonfire, Ironfur | 0.00 | 4560.6 | 12 |
| 35 | ours | 5 Thornclaw Gatherer | Moonfire, Thrash, Ironfur, Mangle, Ironfur, Thrash, Frenzied Regeneration, Thrash | 0.00 | 5533.7 | 11 |
| 35 | ours | 4 Keen-Eyed Striker, 1 Spirit of Hunger | Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle | 204.5 | 6159.7 | 14 |
| 40 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Moonfire, Ironfur | 0.00 | 3705.9 | 12 |
| 40 | ours | 2 Thornclaw Gatherer, 2 Territorial Matriarch | Ironfur, Mangle, Ironfur, Thrash, Frenzied Regeneration, Thrash, Ironfur x2, Moonfire | 0.00 | 4470.3 | 11 |
| 40 | ours | 5 Keen-Eyed Striker | Thrash, Ironfur, Mangle, Ironfur, Thrash, Frenzied Regeneration, Thrash, Ironfur, Moonfire | 0.00 | 4027.4 | 12 |
| 45 | log | 4 Earthwhisper Tender | Lunar Beam x2, Ironfur, Thrash, Mangle, Ironfur x2, Moonfire, Ironfur, Thrash | 0.00 | 3810.3 | 12 |
| 45 | ours | 5 Territorial Matriarch | Mangle, Ironfur, Moonfire, Ironfur, Lunar Beam, Thrash, Ironfur, Moonfire, Ironfur | 0.00 | 3743.3 | 11 |
| 45 | ours | 5 Territorial Matriarch | Ironfur, Moonfire, Ironfur, Lunar Beam, Mangle, Ironfur, Skull Bash, Thrash, Ironfur, Moonfire | 0.00 | 5940.1 | 12 |
| 50 | log | 2 Earthwhisper Tender | Frenzied Regeneration, Mangle, Ironfur, Moonfire, Ironfur x2, Thrash, Ironfur | 0.00 | 2960.6 | 12 |
| 50 | ours | 5 Thornclaw Gatherer | Mangle, Moonfire, Ironfur, Thrash, Ironfur, Moonfire, Mangle | 0.00 | 2819.7 | 11 |
| 50 | ours | 4 Territorial Matriarch | Ironfur, Moonfire, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Moonfire | 0.00 | 3130.4 | 12 |
| 55 | log | 4 Earthwhisper Tender, 2 Thornclaw Gatherer | Mangle, Ironfur, Moonfire, Ironfur, Moonfire, Barkskin, Thrash, Ironfur, Skull Bash x2, Mangle | 0.00 | 3456.5 | 12 |
| 55 | ours | 3 Thornclaw Gatherer | Ironfur, Moonfire, Thrash, Ironfur, Moonfire, Frenzied Regeneration | 0.00 | 2277.5 | 11 |
| 55 | ours | 2 Territorial Matriarch, 2 Keen-Eyed Striker | Moonfire, Ironfur, Thrash, Ironfur, Mangle, Moonfire, Ironfur | 0.00 | 2370.6 | 12 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 2776.3 | 4091.9 | 24.4k | 42.1k | - | - | - | - | -19.1k |
| Swipe | 3 | 0.00 | 27.5 | 0.00 | 295.5 | 0.00 | 33 | 0.00 | 9.79 | - | 323.0 |
| Rune of Critical Mass | 0 | 0.00 | 25.4 | 0.00 | 285.0 | 0.00 | 25 | 0.00 | 12.4 | - | 310.5 |
| Starsurge | 0 | 0.00 | 0.00 | 0.00 | 405.6 | 345.3 | 9 | 5.00 | 45.1 | 69.1 | 60.3 |
| Auto Attack | 0 | 0.00 | 122.3 | 212.8 | 239.5 | 124.7 | 19 | 21.5 | 19.0 | 15.7 | 24.3 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.20 | 3.15 | 31.2 | 31.4 | 6 | 5.50 | 6.23 | 6.28 | 2.85 |
| Soothe | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Barkskin | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Remove Corruption | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 2 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 17 | 20.5 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Frenzied Regeneration | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 2.33 | 1.58 | 13.6 | 15.6 | 41 | 43.5 | 0.39 | 0.39 | -1.18 |
| Devour Morsel | 0 | 0.00 | 46.7 | 49.2 | 88.1 | 108.0 | 8 | 12.0 | 16.9 | 13.1 | -22.4 |
| Rampant Thorn | 0 | 0.00 | 105.1 | 92.5 | 1032.2 | 1116.5 | 253 | 264.0 | 4.50 | 4.58 | -71.7 |
| Acidbrood Scourge | 0 | 0.00 | 16.6 | 25.5 | 223.4 | 321.9 | 29 | 50.5 | 8.28 | 6.88 | -107.4 |
| Void Eruption | 0 | 0.00 | 17.1 | 27.6 | 136.5 | 326.5 | 22 | 64.5 | 6.98 | 5.49 | -200.5 |
| Boundless Moonlight | 0 | 0.00 | 0.00 | 26.4 | 0.00 | 194.3 | 0 | 6.00 | - | 36.8 | -220.6 |
| Lunar Beam | 2 | 1.00 | 347.7 | 120.1 | 934.3 | 1419.7 | 66 | 63.5 | 19.4 | 24.2 | -257.7 |
| Spirit's Wrath | 0 | 0.00 | 0.00 | 27.6 | 70.7 | 538.6 | 2 | 9.00 | 35.4 | 62.9 | -495.5 |
| Fury of Elune | 0 | 0.00 | 5.60 | 49.9 | 82.3 | 545.2 | 39 | 60.0 | 2.25 | 9.92 | -507.2 |
| Vicious Brambles | 0 | 0.00 | 56.7 | 120.0 | 176.9 | 1093.5 | 37 | 81.5 | 6.32 | 14.9 | -979.8 |
| Moonfire | 2 | 2.00 | 286.5 | 524.2 | 3864.9 | 6043.1 | 264 | 344.5 | 15.7 | 19.1 | -2415.9 |
| Mangle | 7 | 11.0 | 396.3 | 889.4 | 1075.4 | 4765.5 | 21 | 41.0 | 70.1 | 137.9 | -4183.2 |
| Thrash | 14 | 14.5 | 1314.3 | 1922.1 | 15.4k | 25.1k | 397 | 439.5 | 42.2 | 61.6 | -10.3k |

### Paladin-Retribution: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours |  |  | 0.00 | 0.00 | 0 |
| -10 | ours | 4 Thornclaw Gatherer | Blade of Justice, Divine Storm, Judgment, Divine Storm | 0.00 | 1400.8 | 9 |
| -5 | log |  |  | 0.00 | 0.00 | 0 |
| -5 | ours | 2 Territorial Matriarch, 2 Earthwhisper Tender | Judgment, Blade of Justice x2, Divine Storm | 0.00 | 1080.4 | 9 |
| -5 | ours | 2 Thornclaw Gatherer, 1 Curious Yearling | Blade of Justice, Divine Storm, Judgment | 0.00 | 1049.9 | 8 |
| 0 | log | 1 Warding Incense, 1 Spirit of Hunger | Burn Incense, Divine Steed, Judgment | 0.00 | 0.00 | 0 |
| 0 | ours | 2 Earthwhisper Tender | Judgment, Divine Storm | 2.85 | 592.2 | 17 |
| 0 | ours |  |  | 0.00 | 217.5 | 7 |
| 5 | log | 6 Spirit of Hunger | Blade of Justice, Potion of Recklessness, Crusading Strikes, Divine Storm, Judgment, Crusading Strikes, Avenging Wrath, Execution Sentence, Voracious Heart of Ula'tek, Crusading Strikes, Wake of Ashes | 504.8 | 2841.7 | 17 |
| 5 | ours | 5 Spirit of Hunger | Judgment, Blade of Justice, Divine Storm, Light's Potential, Blade of Justice, Avenging Wrath, Voracious Heart of Ula'tek, Execution Sentence, Divine Protection | 305.7 | 2744.3 | 18 |
| 5 | ours | 5 Spirit of Hunger | Blade of Justice, Divine Storm, Light's Potential, Blade of Justice, Divine Storm, Blade of Justice, Avenging Wrath, Voracious Heart of Ula'tek | 572.5 | 3018.6 | 18 |
| 10 | log | 9 Spirit of Hunger, 1 Earthwhisper Tender | Final Verdict, Crusading Strikes, Divine Storm, Crusading Strikes, Divine Toll, Divine Protection, Divine Storm, Crusading Strikes, Rebuke, Final Verdict, Crusading Strikes, Hammer of Wrath, Crusading Strikes | 2873.7 | 14.7k | 18 |
| 10 | ours | 5 Spirit of Hunger, 2 Territorial Matriarch | Wake of Ashes, Final Verdict, Divine Storm, Divine Toll, Divine Storm, Final Verdict, Hammer of Wrath | 2082.5 | 13.5k | 19 |
| 10 | ours | 7 Spirit of Hunger | Execution Sentence, Wake of Ashes, Final Verdict, Divine Storm x2, Divine Toll, Divine Storm | 1609.7 | 10.6k | 18 |
| 15 | log | 7 Spirit of Hunger | Divine Storm, Hammer of Wrath, Crusading Strikes, Divine Storm, Crusading Strikes, Divine Storm, Hammer of Wrath, Crusading Strikes, Divine Storm, Crusading Strikes, Final Verdict | 9148.7 | 16.7k | 18 |
| 15 | ours | 6 Spirit of Hunger | Divine Storm, Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm, Hammer of Wrath | 7865.1 | 13.3k | 16 |
| 15 | ours | 5 Spirit of Hunger, 1 Territorial Matriarch | Hammer of Wrath, Divine Storm, Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm | 2191.4 | 12.8k | 19 |
| 20 | log | 8 Spirit of Hunger | Crusading Strikes, Divine Storm, Blade of Justice, Crusading Strikes, Divine Storm, Crusading Strikes, Hammer of Wrath, Divine Storm, Crusading Strikes, Blade of Justice, Crusading Strikes | 1963.4 | 10.5k | 14 |
| 20 | ours | 7 Spirit of Hunger | Divine Storm, Blade of Justice, Divine Storm, Hammer of Wrath, Divine Storm, Final Verdict, Divine Storm | 1973.5 | 11.9k | 12 |
| 20 | ours | 7 Spirit of Hunger | Final Verdict, Hammer of Wrath, Divine Storm, Final Verdict, Divine Storm, Final Verdict, Hammer of Wrath, Rebuke | 8438.0 | 15.1k | 15 |
| 25 | log | 7 Spirit of Hunger | Divine Storm, Crusading Strikes, Hammer of Wrath, Divine Storm, Crusading Strikes, Divine Storm, Crusading Strikes, Final Verdict, Hammer of Wrath, Crusading Strikes, Divine Storm | 2032.1 | 11.8k | 13 |
| 25 | ours | 7 Spirit of Hunger | Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm, Blade of Justice, Divine Storm, Hammer of Wrath | 2141.1 | 11.5k | 12 |
| 25 | ours | 7 Spirit of Hunger | Divine Storm, Hammer of Wrath, Divine Storm, Blade of Justice, Divine Storm, Final Verdict, Hammer of Wrath | 2258.6 | 11.5k | 13 |
| 30 | log | 8 Thornclaw Gatherer | Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Final Verdict, Crusading Strikes, Judgment, Divine Storm, Crusading Strikes, Blade of Justice | 0.00 | 7387.3 | 12 |
| 30 | ours | 4 Spirit of Hunger, 2 Thornclaw Gatherer | Divine Storm, Blade of Justice, Divine Storm, Hammer of Wrath, Divine Storm, Final Verdict | 1594.6 | 9867.1 | 13 |
| 30 | ours | 6 Spirit of Hunger | Divine Storm, Blade of Justice, Hammer of Wrath, Divine Storm x2, Final Verdict | 1637.1 | 9491.6 | 14 |
| 35 | log | 6 Territorial Matriarch | Crusading Strikes, Divine Storm, Judgment, Crusading Strikes, Divine Storm, Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Divine Steed, Wake of Ashes | 0.00 | 4016.6 | 12 |
| 35 | ours | 4 Thornclaw Gatherer, 2 Territorial Matriarch | Blade of Justice, Divine Storm, Final Verdict, Blade of Justice, Divine Storm x2 | 0.00 | 5015.5 | 11 |
| 35 | ours | 4 Earthwhisper Tender, 2 Spirit of Hunger | Divine Storm, Final Verdict, Blade of Justice, Divine Storm, Judgment, Divine Storm | 236.0 | 4964.2 | 14 |
| 40 | log | 7 Territorial Matriarch, 1 Earthwhisper Tender | Crusading Strikes, Divine Storm, Final Verdict, Crusading Strikes, Divine Storm, Crusading Strikes, Judgment, Blade of Justice, Crusading Strikes, Rebuke | 0.00 | 4688.5 | 12 |
| 40 | ours | 4 Thornclaw Gatherer, 1 Territorial Matriarch | Wake of Ashes, Final Verdict, Divine Storm, Blade of Justice, Divine Storm | 0.00 | 5250.4 | 11 |
| 40 | ours | 5 Earthwhisper Tender | Wake of Ashes, Divine Storm, Final Verdict, Blade of Justice, Divine Storm | 0.00 | 5459.3 | 12 |
| 45 | log | 6 Territorial Matriarch | Divine Storm, Crusading Strikes, Final Verdict, Crusading Strikes, Blade of Justice, Divine Storm, Crusading Strikes, Judgment | 0.00 | 4896.9 | 12 |
| 45 | ours | 5 Thornclaw Gatherer | Divine Storm x2, Final Verdict, Judgment, Blade of Justice | 0.00 | 5313.1 | 12 |
| 45 | ours | 5 Earthwhisper Tender | Blade of Justice, Divine Storm x2, Blade of Justice, Final Verdict | 0.00 | 5146.2 | 12 |
| 50 | log | 4 Territorial Matriarch | Crusading Strikes, Divine Storm, Crusading Strikes, Divine Storm, Blade of Justice, Crusading Strikes, Divine Storm | 0.00 | 5004.8 | 12 |
| 50 | ours | 4 Thornclaw Gatherer | Divine Storm, Judgment, Divine Storm, Blade of Justice | 0.00 | 3803.5 | 11 |
| 50 | ours | 4 Earthwhisper Tender | Divine Storm, Judgment, Final Verdict, Judgment | 0.00 | 3842.0 | 12 |
| 55 | log | 2 Territorial Matriarch, 2 Thornclaw Gatherer | Crusading Strikes, Judgment, Crusading Strikes, Divine Storm, Gift of the Naaru, Crusading Strikes | 0.00 | 2418.2 | 12 |
| 55 | ours | 5 Thornclaw Gatherer | Blade of Justice, Divine Storm, Blade of Justice, Divine Storm x2 | 0.00 | 3500.3 | 12 |
| 55 | ours | 3 Earthwhisper Tender | Divine Storm, Rebuke, Blade of Justice, Divine Storm | 0.00 | 2949.4 | 12 |

### Paladin-Retribution: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 16.5k | 14.5k | 54.8k | 52.6k | - | - | - | - | 4271.5 |
| Hammer of Wrath | 6 | 5.00 | 1667.3 | 1119.2 | 3929.1 | 3357.2 | 50 | 55.5 | 111.9 | 80.7 | 1120.1 |
| Divine Storm | 13 | 13.5 | 1106.0 | 1038.0 | 13.4k | 12.5k | 469 | 494.0 | 30.9 | 27.3 | 995.3 |
| Execution Sentence | 1 | 1.00 | 6119.8 | 4956.8 | 617.8 | 792.7 | 18 | 15.5 | 374.3 | 370.9 | 988.2 |
| Highlord's Judgment | 0 | 0.00 | 581.6 | 204.6 | 2543.8 | 2030.8 | 42 | 27.5 | 74.4 | 81.3 | 889.9 |
| Blade of Justice | 3 | 5.50 | 771.9 | 768.3 | 2036.6 | 1296.2 | 139 | 145.0 | 20.2 | 14.2 | 744.0 |
| Sun's Avatar | 0 | 0.00 | 559.1 | 360.8 | 4935.4 | 4439.4 | 674 | 499.5 | 8.15 | 9.61 | 694.3 |
| Sun Sear | 0 | 0.00 | 201.4 | 143.4 | 2272.2 | 1732.9 | 710 | 576.5 | 3.48 | 3.25 | 597.3 |
| Dawnlight | 0 | 0.00 | 1274.1 | 1182.2 | 2167.1 | 1768.5 | 561 | 521.0 | 6.13 | 5.66 | 490.5 |
| Judgment | 2 | 1.00 | 123.2 | 16.4 | 325.9 | 99.2 | 10 | 3.50 | 44.9 | 33.0 | 333.5 |
| Consecration | 0 | 0.00 | 81.7 | 67.8 | 1117.7 | 932.5 | 690 | 620.5 | 1.74 | 1.61 | 199.1 |
| Rune of Critical Mass | 0 | 0.00 | 16.0 | 0.00 | 125.6 | 0.00 | 13 | 0.00 | 10.9 | - | 141.7 |
| Truth's Wake | 0 | 0.00 | 218.5 | 107.8 | 2562.5 | 2554.1 | 175 | 136.5 | 15.9 | 19.5 | 119.2 |
| Crusading Strikes | 21 | 0.00 | 1022.2 | 880.3 | 3134.0 | 3172.9 | 170 | 166.0 | 24.4 | 24.4 | 103.0 |
| Acidbrood Scourge | 0 | 0.00 | 29.1 | 17.9 | 273.3 | 226.7 | 33 | 29.0 | 9.16 | 8.43 | 57.8 |
| Venomfang Burst | 0 | 0.00 | 20.4 | 17.7 | 303.9 | 270.0 | 75 | 64.0 | 4.32 | 4.49 | 36.6 |
| Wake of Ashes | 1 | 1.00 | 59.1 | 133.6 | 1451.8 | 1346.0 | 54 | 49.5 | 28.0 | 29.9 | 31.3 |
| Divine Toll | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Protection | 1 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rebuke | 1 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Divine Steed | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Burn Incense | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avenging Wrath | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 5.92 | 17.8 | 14.8 | 3 | 3.50 | 5.93 | 5.92 | -2.94 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 2.52 | 5.14 | 12.5 | 12 | 39.0 | 0.43 | 0.39 | -9.90 |
| Venomfang | 0 | 0.00 | 7.68 | 16.8 | 42.6 | 45.6 | 24 | 37.5 | 2.09 | 1.67 | -12.2 |
| Devour Morsel | 0 | 0.00 | 60.4 | 167.2 | 136.9 | 43.7 | 12 | 13.5 | 16.4 | 15.6 | -13.6 |
| Void Eruption | 0 | 0.00 | 30.1 | 30.5 | 360.0 | 393.1 | 61 | 66.0 | 6.40 | 6.42 | -33.5 |
| Divine Arbiter | 0 | 0.00 | 810.5 | 1107.1 | 4448.6 | 4195.4 | 64 | 56.5 | 82.2 | 93.8 | -43.3 |
| Perfected Guillotine | 0 | 0.00 | 64.4 | 46.5 | 53.5 | 116.0 | 2 | 2.50 | 58.9 | 65.0 | -44.6 |
| Shield of Vengeance | 0 | 0.00 | 23.4 | 32.3 | 351.8 | 388.0 | 16 | 13.0 | 23.5 | 32.3 | -45.1 |
| Final Verdict | 4 | 4.00 | 538.5 | 566.6 | 0.00 | 41.2 | 4 | 4.00 | 134.6 | 151.9 | -69.3 |
| Light Within | 0 | 0.00 | 865.8 | 1056.8 | 5243.8 | 5541.2 | 79 | 89.0 | 77.3 | 74.1 | -488.5 |
| Expurgation | 0 | 0.00 | 270.3 | 408.5 | 2936.2 | 5305.6 | 193 | 230.5 | 16.6 | 24.8 | -2507.6 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 1 Keen-Eyed Striker | Sap | 0.00 | 0.00 | 0 |
| -10 | ours | 5 Thornclaw Gatherer | Backstab x5 | 0.00 | 202.2 | 2 |
| -10 | ours | 2 Territorial Matriarch, 1 Thornclaw Gatherer, 1 Curious Yearling | Backstab, Shuriken Storm, Coup de Grace, Backstab | 0.00 | 794.1 | 8 |
| -5 | log | 1 Earthwhisper Tender | Gather Berries, Stealth, Tricks of the Trade, Shadowstep, Shadowstrike | 0.00 | 174.7 | 4 |
| -5 | ours | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Feint, Backstab, Blind | 0.00 | 241.6 | 5 |
| -5 | ours | 3 Earthwhisper Tender | Shuriken Storm x2, Stoneform, Shuriken Storm | 0.00 | 130.0 | 8 |
| 0 | log | 1 Earthwhisper Tender, 1 Spirit of Hunger | Backstab, Shuriken Storm x2, Backstab | 87.5 | 321.6 | 8 |
| 0 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Shuriken Storm, Backstab, Shuriken Storm | 57.2 | 248.5 | 17 |
| 0 | ours |  | Kick | 0.00 | 80.2 | 4 |
| 5 | log | 3 Spirit of Hunger | Backstab, Potion of Recklessness, Goremaw's Bite, Shadow Blades, Shadow Dance, Voracious Heart of Ula'tek, Secret Technique x2, Shuriken Storm x2 | 2390.7 | 12.3k | 17 |
| 5 | ours | 3 Spirit of Hunger | Potion of Recklessness, Backstab, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Secret Technique, Feint | 3018.0 | 15.3k | 17 |
| 5 | ours | 4 Spirit of Hunger | Feint, Shuriken Storm x2, Evasion, Potion of Recklessness, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Secret Technique | 1900.3 | 12.0k | 15 |
| 10 | log | 1 Spirit of Hunger | Coup de Grace, Cloak of Shadows, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Black Powder | 3383.3 | 17.1k | 18 |
| 10 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Crimson Vial, Shuriken Storm, Coup de Grace, Shuriken Storm, Black Powder | 980.2 | 11.6k | 17 |
| 10 | ours | 5 Spirit of Hunger | Shuriken Storm, Black Powder, Shuriken Storm, Black Powder, Tricks of the Trade, Shuriken Storm | 1546.7 | 11.6k | 17 |
| 15 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Kick, Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2 | 1763.2 | 14.2k | 18 |
| 15 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Shadow Dance, Black Powder, Shuriken Storm, Black Powder, Tricks of the Trade, Shiv | 1309.1 | 15.2k | 16 |
| 15 | ours | 5 Spirit of Hunger | Coup de Grace, Shadow Dance, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 3015.6 | 16.7k | 18 |
| 20 | log | 2 Spirit of Hunger | Shadow Dance, Black Powder, Shuriken Storm x2, Secret Technique x2, Shuriken Storm x2, Coup de Grace | 3953.3 | 23.1k | 14 |
| 20 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Black Powder, Shuriken Storm, Coup de Grace, Shuriken Storm, Secret Technique | 2483.9 | 10.5k | 12 |
| 20 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Shiv, Feint, Crimson Vial, Black Powder, Shuriken Storm, Secret Technique | 1119.8 | 7822.3 | 14 |
| 25 | log |  | Black Powder, Shuriken Storm x2, Black Powder x2, Shuriken Storm x2 | 1670.8 | 8162.7 | 13 |
| 25 | ours | 5 Spirit of Hunger | Shuriken Storm, Black Powder x2, Shuriken Storm, Black Powder | 1098.0 | 9290.8 | 12 |
| 25 | ours | 4 Spirit of Hunger | Shuriken Storm, Coup de Grace, Feint, Black Powder, Shuriken Storm | 1407.1 | 7109.5 | 13 |
| 30 | log |  | Feint, Black Powder x2, Shuriken Storm x2, Black Powder x2 | 0.00 | 5080.9 | 12 |
| 30 | ours | 4 Spirit of Hunger, 1 Thornclaw Gatherer | Black Powder, Shuriken Storm, Coup de Grace, Black Powder, Feint, Stoneform, Shuriken Storm | 723.5 | 3976.3 | 13 |
| 30 | ours | 5 Spirit of Hunger | Black Powder x2, Shuriken Storm, Kick, Black Powder x2 | 461.0 | 4660.2 | 14 |
| 35 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Black Powder, Kick, Black Powder, Shuriken Storm x2, Feint | 0.00 | 2062.6 | 12 |
| 35 | ours | 3 Thornclaw Gatherer | Shuriken Storm x3 | 0.00 | 771.5 | 11 |
| 35 | ours | 3 Earthwhisper Tender, 1 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Shiv, Shuriken Storm x3 | 23.8 | 1204.7 | 14 |
| 40 | log | 2 Earthwhisper Tender | Black Powder, Shadowstep, Shadow Dance, Shuriken Storm x2, Secret Technique x2, Shuriken Storm x2, Black Powder | 0.00 | 7026.9 | 12 |
| 40 | ours | 1 Territorial Matriarch, 1 Thornclaw Gatherer | Feint, Evasion, Shadow Dance, Shuriken Storm, Crimson Vial, Secret Technique | 0.00 | 1452.8 | 11 |
| 40 | ours | 4 Earthwhisper Tender | Shuriken Storm, Shadow Dance, Coup de Grace, Secret Technique, Feint, Tricks of the Trade, Shuriken Storm | 0.00 | 6308.5 | 12 |
| 45 | log | 1 Territorial Matriarch | Black Powder, Shuriken Storm x2, Coup de Grace, Black Powder, Shuriken Storm x2 | 0.00 | 4138.9 | 12 |
| 45 | ours | 5 Thornclaw Gatherer | Shuriken Storm, Black Powder, Shuriken Storm, Tricks of the Trade, Black Powder, Coup de Grace | 0.00 | 8840.5 | 11 |
| 45 | ours | 5 Earthwhisper Tender | Black Powder, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 0.00 | 3845.0 | 12 |
| 50 | log | 1 Territorial Matriarch | Black Powder x2, Shuriken Storm x2, Goremaw's Bite, Black Powder | 0.00 | 2994.6 | 12 |
| 50 | ours | 4 Thornclaw Gatherer | Shuriken Storm, Black Powder x2, Goremaw's Bite | 0.00 | 2592.1 | 11 |
| 50 | ours | 4 Earthwhisper Tender | Shuriken Storm, Black Powder, Feint, Shuriken Storm, Crimson Vial, Goremaw's Bite | 0.00 | 2533.6 | 12 |
| 55 | log |  | Black Powder, Shuriken Storm x2, Black Powder x2, Shuriken Storm x2 | 0.00 | 3369.5 | 12 |
| 55 | ours | 3 Thornclaw Gatherer, 1 Earthwhisper Tender | Shuriken Storm x2, Feint, Shadow Dance, Secret Technique, Shuriken Toss | 0.00 | 6333.4 | 12 |
| 55 | ours | 4 Earthwhisper Tender | Shuriken Storm, Shadow Dance, Secret Technique, Shuriken Storm, Coup de Grace | 0.00 | 9732.0 | 12 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 13.2k | 8895.4 | 75.0k | 58.0k | - | - | - | - | 21.3k |
| Black Powder | 8 | 6.00 | 641.3 | 498.0 | 10.7k | 6502.0 | 123 | 85.0 | 92.4 | 82.4 | 4360.8 |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1622.5 | 753.4 | 9382.3 | 6227.5 | 29 | 27.5 | 379.5 | 253.9 | 4023.9 |
| Secret Technique | 4 | 2.00 | 1959.3 | 1182.6 | 10.0k | 7264.2 | 82 | 82.0 | 146.4 | 103.0 | 3558.7 |
| Shadow Blades | 1 | 1.00 | 1453.4 | 872.7 | 8826.1 | 6059.9 | 726 | 460.5 | 14.2 | 15.1 | 3347.0 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 585.0 | 397.1 | 7137.0 | 5134.5 | 93 | 63.5 | 83.0 | 87.1 | 2190.4 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 377.4 | 211.2 | 4223.0 | 2750.2 | 123 | 82.5 | 37.4 | 35.9 | 1639.0 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2137.6 | 1837.7 | 4275.2 | 3671.9 | 48 | 723.0 | 133.6 | 7.62 | 903.2 |
| Nimble Flurry | 0 | 0.00 | 0.00 | 266.4 | 10.8k | 9733.9 | 722 | 806.0 | 15.0 | 12.4 | 830.5 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1511.4 | 565.6 | 0.00 | 294.8 | 12 | 12.0 | 126.0 | 71.7 | 650.9 |
| Lingering Shadow | 0 | 0.00 | 505.1 | 430.6 | 4295.5 | 3915.9 | 371 | 230.5 | 12.9 | 18.9 | 454.1 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 847.9 | 417.8 | 0.00 | 167.7 | 2 | 2.00 | 423.9 | 292.7 | 262.4 |
| Rune of Critical Mass | 0 | 0.00 | 11.8 | 0.00 | 144.4 | 0.00 | 18 | 0.00 | 8.68 | - | 156.2 |
| Goremaw's Bite | 1 | 1.00 | 221.0 | 180.9 | 432.7 | 407.2 | 36 | 39.0 | 18.2 | 15.1 | 65.6 |
| Backstab | 3 | 1.00 | 42.3 | 27.2 | 32.9 | 0.00 | 3 | 1.00 | 25.1 | 27.2 | 48.1 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 1 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Cloak of Shadows | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 2.97 | 1.48 | 8.90 | 10.9 | 32 | 33.5 | 0.37 | 0.37 | -0.52 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 2.96 | 17.8 | 23.7 | 4 | 4.50 | 5.93 | 5.93 | -2.94 |
| Shiv | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 10.4 | 0 | 1.00 | - | 10.4 | -10.4 |
| Instant Poison | 0 | 0.00 | 44.8 | 35.5 | 120.0 | 141.3 | 174 | 155.0 | 0.95 | 1.14 | -12.1 |
| Acidbrood Scourge | 0 | 0.00 | 18.2 | 14.0 | 208.6 | 234.2 | 26 | 24.0 | 8.73 | 10.3 | -21.3 |
| Breath of Corruption | 0 | 0.00 | 0.00 | 47.8 | 36.1 | 19.1 | 2 | 2.00 | 18.0 | 33.4 | -30.8 |
| Void Eruption | 0 | 0.00 | 9.95 | 16.8 | 193.1 | 227.5 | 29 | 39.0 | 7.00 | 6.26 | -41.2 |
| Devour Morsel | 0 | 0.00 | 117.3 | 128.0 | 115.5 | 151.0 | 13 | 10.5 | 17.9 | 26.6 | -46.2 |
| Lashe Macabre | 0 | 0.00 | 83.9 | 164.3 | 610.9 | 644.5 | 12 | 11.0 | 57.9 | 73.5 | -114.0 |
| Auto Attack | 0 | 0.00 | 418.8 | 461.8 | 17.0 | 108.0 | 106 | 93.0 | 4.11 | 6.13 | -134.1 |
| Unseen Blade | 0 | 0.00 | 370.5 | 117.3 | 0.00 | 508.9 | 8 | 10.0 | 46.3 | 62.6 | -255.6 |
| Shuriken Storm | 20 | 9.50 | 260.4 | 264.3 | 3326.0 | 3829.1 | 149 | 131.5 | 24.1 | 31.1 | -507.0 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours |  | Soulcoiler Ritual Vessel, Riptide, Unleash Life | 0.00 | 0.00 | 0 |
| -10 | ours | 2 Earthwhisper Tender | Riptide, Surging Totem, Flame Shock, Wind Shear, Chain Lightning | 0.00 | 153.3 | 5 |
| -5 | log |  | Riptide | 0.00 | 0.00 | 0 |
| -5 | ours | 1 Earthwhisper Tender | Riptide, Flame Shock | 0.00 | 7.51 | 1 |
| -5 | ours |  | Riptide, Unleash Life | 0.00 | 558.8 | 6 |
| 0 | log |  | Surging Totem, Unleash Life, Healing Stream Totem, Chain Heal, Riptide, Nature's Swiftness, Stormstream Totem, Chain Heal | 0.00 | 235.1 | 8 |
| 0 | ours |  | Healing Stream Totem x2, Riptide, Nature's Swiftness | 0.00 | 32.3 | 2 |
| 0 | ours | 1 Spirit of Hunger | Riptide, Healing Stream Totem, Flame Shock, Stoneform, Totemic Projection | 7.55 | 236.0 | 6 |
| 5 | log | 1 Earthwhisper Tender | Totemic Projection, Heroism, Wind Shear, Chain Heal, Riptide, Healing Stream Totem, Chain Heal | 137.2 | 693.7 | 14 |
| 5 | ours |  | Healing Wave, Healing Surge, Heroism, Stormstream Totem, Surging Totem, Riptide | 0.00 | 141.1 | 7 |
| 5 | ours |  | Heroism, Chain Heal, Riptide | 23.2 | 342.9 | 13 |
| 10 | log | 1 Thornclaw Gatherer | Chain Lightning, Riptide, Healing Wave x2 | 35.4 | 730.5 | 18 |
| 10 | ours |  | Chain Heal | 49.0 | 354.4 | 15 |
| 10 | ours |  | Nature's Swiftness, Stormstream Totem, Healing Surge, Healing Wave, Stormstream Totem, Spiritwalker's Grace, Astral Shift, Purify Spirit | 46.2 | 693.9 | 15 |
| 15 | log |  | Purify Spirit, Riptide, Healing Wave, Totemic Projection, Stormstream Totem, Chain Heal | 50.5 | 423.4 | 10 |
| 15 | ours |  | Healing Wave, Chain Heal x2 | 32.4 | 428.0 | 13 |
| 15 | ours |  | Healing Stream Totem, Healing Wave, Chain Heal, Surging Totem, Chain Heal | 39.2 | 811.0 | 16 |
| 20 | log |  | Unleash Life, Healing Stream Totem, Chain Heal | 0.00 | 877.3 | 10 |
| 20 | ours |  | Healing Stream Totem, Healing Wave, Chain Heal, Riptide, Chain Heal | 87.6 | 374.3 | 10 |
| 20 | ours |  | Chain Heal, Healing Stream Totem, Purify Spirit, Riptide, Chain Heal | 93.0 | 736.2 | 12 |
| 25 | log |  | Riptide, Surging Totem, Healing Tide Totem, Chain Heal, Healing Wave | 26.2 | 751.2 | 13 |
| 25 | ours |  | Riptide, Healing Tide Totem, Spiritwalker's Grace, Healing Wave | 0.00 | 0.00 | 0 |
| 25 | ours |  | Healing Tide Totem, Chain Heal | 101.8 | 390.1 | 12 |
| 30 | log | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Chain Lightning x2, Capacitor Totem, Riptide, Totemic Projection | 0.00 | 1216.6 | 12 |
| 30 | ours |  |  | 0.00 | 0.00 | 0 |
| 30 | ours |  | Purify Spirit | 99.6 | 596.4 | 14 |
| 35 | log |  | Healing Wave, Riptide, Healing Stream Totem, Chain Heal | 0.00 | 673.4 | 12 |
| 35 | ours |  | Surging Totem, Healing Stream Totem, Riptide | 0.00 | 336.7 | 10 |
| 35 | ours |  | Totemic Projection, Stormstream Totem | 15.4 | 583.5 | 13 |
| 40 | log |  | Riptide, Unstable Felheart Crystal, Healing Wave, Unleash Life | 0.00 | 854.0 | 11 |
| 40 | ours |  | Healing Wave, Healing Surge, Healing Wave, Healing Surge, Healing Wave, Healing Surge | 0.00 | 900.6 | 11 |
| 40 | ours |  | Healing Stream Totem, Healing Wave, Riptide | 0.00 | 602.3 | 10 |
| 45 | log | 1 Thornclaw Gatherer | Chain Heal, Chain Lightning, Riptide, Liquid Luster | 0.00 | 431.7 | 6 |
| 45 | ours |  | Wind Shear, Riptide, Liquid Luster | 0.00 | 374.4 | 10 |
| 45 | ours |  | Surging Totem, Healing Wave, Healing Surge x2, Healing Wave | 0.00 | 520.0 | 10 |
| 50 | log |  | Healing Wave x2, Surging Totem, Riptide | 0.00 | 138.3 | 5 |
| 50 | ours | 1 Keen-Eyed Striker | Riptide, Stoneform, Healing Surge, Healing Wave, Healing Stream Totem, Chain Lightning | 0.00 | 354.3 | 10 |
| 50 | ours |  | Healing Wave, Healing Surge, Healing Wave, Healing Surge | 0.00 | 290.6 | 10 |
| 55 | log | 1 Earthwhisper Tender | Healing Wave, Healing Stream Totem, Chain Heal, Astral Shift, Wind Shear, Riptide | 0.00 | 643.6 | 12 |
| 55 | ours |  | Riptide, Chain Heal | 0.00 | 607.9 | 9 |
| 55 | ours |  | Liquid Luster, Healing Stream Totem | 0.00 | 357.0 | 8 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 249.3 | 223.1 | 3592.9 | 2229.8 | - | - | - | - | 1389.4 |
| Acid Rain | 0 | 0.00 | 249.3 | 184.3 | 3437.1 | 2178.1 | 165 | 106.0 | 22.3 | 22.3 | 1324.1 |
| Chain Lightning | 1 | 0.00 | 0.00 | 0.00 | 155.1 | 0.00 | 3 | 0.00 | 51.7 | - | 155.1 |
| Auto Attack | 0 | 0.00 | 0.00 | 0.00 | 0.60 | 0.00 | 1 | 0.00 | 0.60 | - | 0.60 |
| Healing Wave | 4 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 2 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 5 | 3.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Nature's Swiftness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wind Shear | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Tide Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 7 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 2 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 3 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Purify Spirit | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 2 | 1.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 2.20 | 0 | 6.00 | - | 0.37 | -2.20 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 2.93 | 0 | 0.50 | - | 5.85 | -2.93 |
| Flame Shock | 0 | 0.50 | 0.00 | 38.8 | 0.00 | 46.5 | 0 | 16.5 | - | 5.17 | -85.3 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  | Sweeping Strikes | 0.00 | 0.00 | 0 |
| -10 | ours | 4 Thornclaw Gatherer | Overpower, Mortal Strike, Slam, Heroic Strike | 0.00 | 528.0 | 5 |
| -10 | ours | 3 Territorial Matriarch, 1 Thornclaw Gatherer | Cleave, Battle Stance, Overpower, Mortal Strike, Cleave | 0.00 | 1196.8 | 9 |
| -5 | log | 2 Earthwhisper Tender | Overpower, Pummel | 0.00 | 155.8 | 2 |
| -5 | ours | 3 Thornclaw Gatherer, 1 Earthwhisper Tender | Overpower, Cleave, Heroic Strike, Storm Bolt | 0.00 | 549.3 | 3 |
| -5 | ours | 2 Territorial Matriarch, 1 Earthwhisper Tender | Slam, Overpower, Cleave | 0.00 | 1361.9 | 7 |
| 0 | log | 2 Earthwhisper Tender | Execute, Cleave, Overpower | 0.00 | 933.8 | 6 |
| 0 | ours | 1 Territorial Matriarch | Battle Stance, Cleave | 215.8 | 516.1 | 17 |
| 0 | ours |  | Defensive Stance | 0.00 | 80.4 | 5 |
| 5 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Cleave, Overpower, Mortal Strike, Battle Stance, Cleave, Potion of Recklessness, Slam | 886.8 | 3228.9 | 17 |
| 5 | ours | 5 Spirit of Hunger | Execute, Overpower, Mortal Strike, Cleave, Execute, Potion of Recklessness | 1107.7 | 3280.4 | 17 |
| 5 | ours | 4 Spirit of Hunger | Cleave, Battle Stance, Execute, Overpower x2, Spell Reflection, Shadowmeld | 499.6 | 2193.6 | 17 |
| 10 | log | 3 Spirit of Hunger | Avatar, Colossus Smash, Execute, Cleave, Die by the Sword, Bladestorm, Mortal Strike x2 | 1620.8 | 6949.2 | 18 |
| 10 | ours | 3 Territorial Matriarch, 1 Spirit of Hunger | Shadowmeld, Rallying Cry, Avatar, Execute, Colossus Smash, Cleave, Execute, Spell Reflection | 891.1 | 6127.7 | 17 |
| 10 | ours | 5 Spirit of Hunger | Rallying Cry, Potion of Recklessness, Cleave, Avatar, Mortal Strike, Colossus Smash, Execute, Cleave, Bladestorm | 1267.8 | 4506.5 | 18 |
| 15 | log | 6 Spirit of Hunger, 1 Earthwhisper Tender | Mortal Strike, Pummel, Mortal Strike x2, Execute, Cleave, Overpower, Execute | 2829.2 | 9642.8 | 18 |
| 15 | ours | 3 Spirit of Hunger | Bladestorm, Execute, Cleave, Execute | 3042.9 | 13.1k | 16 |
| 15 | ours | 4 Spirit of Hunger | Execute, Cleave, Execute, Overpower | 2292.1 | 11.4k | 18 |
| 20 | log | 4 Spirit of Hunger | Cleave, Overpower, Execute, Sweeping Strikes, Cleave, Mortal Strike, Execute | 1911.8 | 7710.9 | 14 |
| 20 | ours | 5 Spirit of Hunger | Overpower, Cleave, Overpower x2, Cleave, Sweeping Strikes | 1806.1 | 6548.3 | 12 |
| 20 | ours | 6 Spirit of Hunger | Cleave, Overpower, Sweeping Strikes, Cleave, Overpower, Execute, Cleave | 1993.8 | 8286.0 | 15 |
| 25 | log | 3 Spirit of Hunger | Cleave, Execute, Overpower, Cleave, Bladestorm, Mortal Strike | 1547.1 | 5301.0 | 13 |
| 25 | ours | 6 Spirit of Hunger | Execute, Mortal Strike, Cleave, Execute, Overpower, Cleave | 1983.6 | 5112.8 | 12 |
| 25 | ours | 3 Spirit of Hunger | Execute, Bladestorm, Cleave | 1741.6 | 6277.0 | 13 |
| 30 | log | 3 Thornclaw Gatherer, 3 Territorial Matriarch, 1 Earthwhisper Tender | Mortal Strike x2, Pummel, Mortal Strike x2, Cleave, Execute, Overpower, Cleave | 0.00 | 8038.6 | 12 |
| 30 | ours | 1 Spirit of Hunger | Defensive Stance, Bladestorm, Execute | 1423.1 | 6394.8 | 13 |
| 30 | ours | 6 Spirit of Hunger | Mortal Strike, Execute, Cleave, Execute, Overpower, Cleave | 1460.2 | 5163.9 | 14 |
| 35 | log | 4 Territorial Matriarch | Execute, Overpower, Cleave, Mortal Strike, Execute, Spell Reflection, Cleave | 0.00 | 6242.0 | 12 |
| 35 | ours | 3 Territorial Matriarch, 3 Thornclaw Gatherer, 1 Spirit of Hunger | Cleave, Overpower, Impending Victory, Cleave, Mortal Strike, Execute, Battle Stance, Cleave | 0.00 | 5083.4 | 11 |
| 35 | ours | 5 Earthwhisper Tender, 2 Spirit of Hunger | Overpower x2, Cleave, Mortal Strike, Overpower, Cleave, Execute | 228.2 | 3991.2 | 13 |
| 40 | log | 3 Territorial Matriarch | Overpower, Heroic Leap, Execute, Colossus Smash, Cleave, Execute | 0.00 | 3923.8 | 12 |
| 40 | ours | 3 Territorial Matriarch, 2 Thornclaw Gatherer | Execute x2, Cleave, Execute, Bladestorm | 0.00 | 4993.1 | 11 |
| 40 | ours | 6 Earthwhisper Tender | Execute, Pummel, Cleave, Overpower, Mortal Strike, Colossus Smash, Bladestorm | 0.00 | 4103.7 | 12 |
| 45 | log | 3 Territorial Matriarch | Overpower, Cleave, Bladestorm, Mortal Strike x2 | 0.00 | 7282.4 | 12 |
| 45 | ours | 1 Earthwhisper Tender, 1 Thornclaw Gatherer | Charge, Colossus Smash | 0.00 | 2764.2 | 12 |
| 45 | ours | 3 Earthwhisper Tender | Execute x2, Cleave | 0.00 | 11.5k | 12 |
| 50 | log | 4 Territorial Matriarch, 1 Earthwhisper Tender | Mortal Strike, Pummel, Mortal Strike x2, Execute, Cleave, Sweeping Strikes | 0.00 | 5627.1 | 12 |
| 50 | ours | 4 Earthwhisper Tender, 1 Thornclaw Gatherer | Execute, Storm Bolt, Cleave, Heroic Strike, Mortal Strike | 0.00 | 2237.6 | 12 |
| 50 | ours | 4 Earthwhisper Tender | Overpower x2, Cleave, Sweeping Strikes, Execute | 0.00 | 6131.8 | 12 |
| 55 | log | 2 Thornclaw Gatherer, 1 Territorial Matriarch, 1 Earthwhisper Tender | Overpower, Execute, Cleave, Overpower, Mortal Strike | 0.00 | 4128.5 | 12 |
| 55 | ours | 4 Earthwhisper Tender, 1 Thornclaw Gatherer | Execute, Overpower, Execute, Pummel, Cleave, Mortal Strike | 0.00 | 2304.5 | 12 |
| 55 | ours | 3 Earthwhisper Tender | Execute, Cleave, Bladestorm | 0.00 | 4927.3 | 12 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 8795.8 | 8013.1 | 33.3k | 32.5k | - | - | - | - | 1579.0 |
| Cleave | 9 | 7.00 | 320.1 | 326.7 | 4869.5 | 4371.8 | 107 | 94.0 | 48.5 | 50.0 | 491.1 |
| Concussive Slam | 0 | 0.00 | 0.00 | 0.00 | 1727.9 | 1290.2 | 115 | 89.5 | 15.0 | 14.4 | 437.7 |
| Slam | 1 | 0.00 | 494.2 | 349.1 | 588.6 | 312.6 | 12 | 7.00 | 90.2 | 94.5 | 421.0 |
| Rune of Critical Mass | 0 | 0.00 | 21.6 | 0.00 | 341.4 | 0.00 | 28 | 0.00 | 13.0 | - | 363.0 |
| Slayer's Strike | 0 | 0.00 | 1567.1 | 1219.0 | 0.00 | 0.00 | 12 | 9.50 | 130.6 | 128.3 | 348.1 |
| Execute | 8 | 7.00 | 1176.8 | 978.3 | 1387.2 | 1264.4 | 16 | 14.0 | 160.3 | 160.2 | 321.3 |
| Venomfang Burst | 0 | 0.00 | 35.2 | 22.0 | 573.4 | 302.8 | 119 | 71.0 | 5.11 | 4.58 | 283.7 |
| Deep Wounds | 0 | 0.00 | 588.2 | 387.0 | 565.3 | 505.7 | 104 | 87.0 | 11.1 | 10.3 | 260.8 |
| Acidbrood Scourge | 0 | 0.00 | 33.7 | 20.4 | 444.5 | 230.0 | 46 | 29.0 | 10.4 | 8.63 | 227.8 |
| Reap the Storm | 0 | 0.00 | 509.6 | 614.8 | 8189.2 | 7976.0 | 99 | 106.0 | 87.9 | 81.0 | 108.0 |
| Auto Attack | 0 | 0.00 | 636.9 | 558.9 | 64.7 | 82.5 | 18 | 16.5 | 39.0 | 38.9 | 60.2 |
| Colossus Smash | 1 | 1.00 | 31.4 | 23.5 | 470.4 | 426.8 | 18 | 16.5 | 27.9 | 27.3 | 51.5 |
| Heroic Strike | 0 | 0.00 | 872.7 | 787.4 | 827.5 | 883.7 | 6 | 7.00 | 283.4 | 238.7 | 29.1 |
| Venomfang | 0 | 0.00 | 27.1 | 27.8 | 58.4 | 49.8 | 38 | 39.0 | 2.25 | 1.99 | 7.95 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 8.89 | 35.0 | 20.1 | 6 | 5.00 | 5.83 | 5.81 | 5.95 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 2.96 | 13.8 | 8.14 | 38 | 30.0 | 0.36 | 0.37 | 2.67 |
| Battle Stance | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroic Leap | 0 | 0.00 | 0.00 | 1.48 | 0.00 | 20.8 | 0 | 10.0 | - | 2.23 | -22.3 |
| Perfected Guillotine | 0 | 0.00 | 122.0 | 147.8 | 371.1 | 368.9 | 6 | 5.00 | 82.2 | 103.3 | -23.6 |
| Mortal Strike | 8 | 1.50 | 1156.3 | 982.0 | 253.2 | 473.4 | 10 | 9.50 | 141.0 | 153.2 | -45.8 |
| Overpower | 5 | 5.00 | 651.7 | 673.9 | 721.8 | 773.8 | 10 | 10.0 | 137.3 | 144.8 | -74.2 |
| Bladestorm | 2 | 1.50 | 428.4 | 572.0 | 7375.2 | 7383.5 | 196 | 207.0 | 39.8 | 38.4 | -152.0 |
| Rend | 0 | 0.00 | 113.6 | 115.6 | 1402.5 | 1580.8 | 181 | 229.0 | 8.38 | 7.41 | -180.3 |
| Void Eruption | 0 | 0.00 | 9.29 | 39.3 | 239.1 | 495.0 | 36 | 77.0 | 6.90 | 6.94 | -285.9 |
| Dreadnaught | 0 | 0.00 | 0.00 | 154.2 | 2763.4 | 3665.9 | 89 | 118.0 | 31.0 | 32.4 | -1056.7 |

Note: no target changes by the auto attack for: Paladin-Retribution (no swing in the log), Shaman-Restoration

