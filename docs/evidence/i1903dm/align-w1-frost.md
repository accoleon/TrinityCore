# mplus-compare: 87RHznXKB94bpfDg#57 against w1

Command: `mplus-compare align --ref 27263458 --level 24 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dm/w1/bots-events.sqlite.zst --party ab,ad --on 245855 --out /tmp/dm/al/w1-frost`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 300 s of the key, pets with their owner
- source: abilities: seconds 0 to 32, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Spirit of Hunger | log | 34.0 | 0.00 | 32.2 | 32.2 | 41.9k |
| Spirit of Hunger | w1 run 5 ad | 32.3 | 0.00 | 38.3 | 38.3 | 41.7k |
| Spirit of Hunger | w1 run 5 ad | 80.6 | 48.4 | 79.8 | 31.4 | 13.2k |
| Spirit of Hunger | w1 run 5 ab | 38.0 | 0.00 | 33.0 | 33.0 | 41.5k |

### first damage after the pull (the first damage of each side from 0 to 300 s of the key)

| spec | side | key s | s after the pull | creature struck | tank had struck it |
|---|---|---|---|---|---|
| DeathKnight-Frost | log | 36.5 | 17.1 | Curious Yearling | yes |
| DeathKnight-Frost | w1 run 5 ad | 23.2 | 12.2 | Keen-Eyed Striker | yes |
| DeathKnight-Frost | w1 run 5 ab | 21.0 | 10.0 | Thornclaw Gatherer | yes |
| Druid-Guardian | log | 19.4 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w1 run 5 ad | 11.0 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w1 run 5 ab | 11.0 | 0.0 | Thornclaw Gatherer | - |
| Rogue-Subtlety | log | 28.8 | 9.3 | Thornclaw Gatherer | yes |
| Rogue-Subtlety | w1 run 5 ad | 18.4 | 7.5 | Thornclaw Gatherer | yes |
| Rogue-Subtlety | w1 run 5 ab | 17.2 | 6.2 | Thornclaw Gatherer | yes |
| Shaman-Restoration | log | 37.2 | 17.8 | Keen-Eyed Striker | yes |
| Shaman-Restoration | w1 run 5 ad | 20.1 | 9.2 | Thornclaw Gatherer | yes |
| Shaman-Restoration | w1 run 5 ab | 18.1 | 7.1 | Thornclaw Gatherer | yes |
| Warrior-Arms | log | 30.6 | 11.1 | Thornclaw Gatherer | yes |
| Warrior-Arms | w1 run 5 ad | 16.9 | 5.9 | Thornclaw Gatherer | yes |
| Warrior-Arms | w1 run 5 ab | 16.2 | 5.2 | Thornclaw Gatherer | yes |

### damage in the first 35 s after the first hit on Spirit of Hunger

| member | side | all k | on Spirit of Hunger k |
|---|---|---|---|
| party | log | 289.4k | 41.9k |
| party | w1 run 5 ad | 295.8k | 39.7k |
| party | w1 run 5 ab | 290.8k | 41.5k |
| DeathKnight-Frost | log | 86.3k | 11.7k |
| DeathKnight-Frost | w1 run 5 ad | 108.7k | 13.6k |
| DeathKnight-Frost | w1 run 5 ab | 101.3k | 13.5k |
| Druid-Guardian | log | 45.7k | 4152.3 |
| Druid-Guardian | w1 run 5 ad | 55.5k | 5031.6 |
| Druid-Guardian | w1 run 5 ab | 57.5k | 6269.8 |
| Rogue-Subtlety | log | 91.4k | 12.6k |
| Rogue-Subtlety | w1 run 5 ad | 74.4k | 9093.8 |
| Rogue-Subtlety | w1 run 5 ab | 77.8k | 10.5k |
| Shaman-Restoration | log | 5851.1 | 660.5 |
| Shaman-Restoration | w1 run 5 ad | 4776.7 | 392.4 |
| Shaman-Restoration | w1 run 5 ab | 3710.3 | 260.6 |
| Warrior-Arms | log | 60.1k | 12.7k |
| Warrior-Arms | w1 run 5 ad | 52.4k | 11.6k |
| Warrior-Arms | w1 run 5 ab | 50.5k | 10.9k |

### Spirit of Hunger: its death and casts, seconds after the first hit on it

| side | first hit, key s | died |
|---|---|---|
| log | 34.0 | 32.2 |
| w1 run 5 ad | 32.3 | 38.3 |
| w1 run 5 ab | 38.0 | 33.0 |

### target changes by the auto attack, key seconds

| spec | side | s | changes a min | back to the earlier a min | interrupts | off the swing target | swings turned to it |
|---|---|---|---|---|---|---|---|
| DeathKnight-Frost | log | 0-300 | 3.8 | 0.0 | 10 | 8 | 0 |
| DeathKnight-Frost | w1 run 5 ad | 0-300 | 9.3 | 4.7 | 2 | 2 | 0 |
| Druid-Guardian | log | 0-300 | 4.9 | 1.2 | 8 | 7 | 0 |
| Druid-Guardian | w1 run 5 ad | 0-300 | 12.1 | 4.3 | 2 | 2 | 0 |
| Rogue-Subtlety | log | 0-300 | 2.5 | 0.3 | 8 | 8 | 0 |
| Rogue-Subtlety | w1 run 5 ad | 0-300 | 20.6 | 13.5 | 1 | 1 | 0 |
| Warrior-Arms | log | 0-300 | 5.8 | 1.2 | 8 | 7 | 0 |
| Warrior-Arms | w1 run 5 ad | 0-300 | 7.3 | 1.3 | 2 | 2 | 0 |
| DeathKnight-Frost | log | 0-300 | 3.8 | 0.0 | 10 | 8 | 0 |
| DeathKnight-Frost | w1 run 5 ab | 0-300 | 7.4 | 3.3 | 2 | 2 | 0 |
| Druid-Guardian | log | 0-300 | 4.9 | 1.2 | 8 | 7 | 0 |
| Druid-Guardian | w1 run 5 ab | 0-300 | 12.3 | 5.3 | 1 | 1 | 0 |
| Rogue-Subtlety | log | 0-300 | 2.5 | 0.3 | 8 | 8 | 0 |
| Rogue-Subtlety | w1 run 5 ab | 0-300 | 9.1 | 4.6 | 2 | 1 | 0 |
| Warrior-Arms | log | 0-300 | 5.8 | 1.2 | 8 | 7 | 0 |
| Warrior-Arms | w1 run 5 ab | 0-300 | 4.0 | 0.8 | 2 | 2 | 0 |

### our target changes by the reason of the target row before them

| spec | side | reason | changes |
|---|---|---|---|
| DeathKnight-Frost | w1 run 5 ad | no target row | 7 |
| DeathKnight-Frost | w1 run 5 ad | drop: it switches to X (attack: the controller's focus order N) | 2 |
| DeathKnight-Frost | w1 run 5 ad | drop: X is in reach of the held spot | 1 |
| DeathKnight-Frost | w1 run 5 ad | drop: it is out of the reach of the chained pull's wait point | 1 |
| DeathKnight-Frost | w1 run 5 ad | drop: the controller's focus order N | 1 |
| Druid-Guardian | w1 run 5 ad | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 10 |
| Druid-Guardian | w1 run 5 ad | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 3 |
| Druid-Guardian | w1 run 5 ad | drop: it died | 1 |
| Druid-Guardian | w1 run 5 ad | drop: it is gone from the map | 1 |
| Druid-Guardian | w1 run 5 ad | drop: it switches to X (attack: it is hitting the party healer X) | 1 |
| Druid-Guardian | w1 run 5 ad | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 1 |
| Rogue-Subtlety | w1 run 5 ad | no target row | 17 |
| Rogue-Subtlety | w1 run 5 ad | drop: it is out of the reach of the chained pull's wait point | 6 |
| Rogue-Subtlety | w1 run 5 ad | drop: X is in reach of the held spot | 3 |
| Rogue-Subtlety | w1 run 5 ad | drop: the controller's focus order N | 3 |
| Rogue-Subtlety | w1 run 5 ad | drop: it switches to X (attack: the controller's focus order N) | 2 |
| Rogue-Subtlety | w1 run 5 ad | drop: it died | 1 |
| Warrior-Arms | w1 run 5 ad | no target row | 4 |
| Warrior-Arms | w1 run 5 ad | drop: it is out of the reach of the chained pull's wait point | 3 |
| Warrior-Arms | w1 run 5 ad | drop: it switches to X (attack: the controller's focus order N) | 2 |
| Warrior-Arms | w1 run 5 ad | drop: the controller's focus order N | 2 |
| DeathKnight-Frost | w1 run 5 ab | drop: it switches to X (attack: the controller's focus order N) | 4 |
| DeathKnight-Frost | w1 run 5 ab | no target row | 4 |
| DeathKnight-Frost | w1 run 5 ab | drop: it died | 1 |
| Druid-Guardian | w1 run 5 ab | drop: it died | 4 |
| Druid-Guardian | w1 run 5 ab | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 4 |
| Druid-Guardian | w1 run 5 ab | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 3 |
| Druid-Guardian | w1 run 5 ab | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 2 |
| Druid-Guardian | w1 run 5 ab | drop: it switches to X (attack: it is hitting the tank but slipping) | 1 |
| Rogue-Subtlety | w1 run 5 ab | drop: it switches to X (attack: the controller's focus order N) | 5 |
| Rogue-Subtlety | w1 run 5 ab | no target row | 4 |
| Rogue-Subtlety | w1 run 5 ab | drop: X is in reach of the held spot | 1 |
| Rogue-Subtlety | w1 run 5 ab | drop: it brings a caster into the stack | 1 |
| Rogue-Subtlety | w1 run 5 ab | drop: the controller's focus order N | 1 |
| Warrior-Arms | w1 run 5 ab | drop: it switches to X (attack: the controller's focus order N) | 2 |
| Warrior-Arms | w1 run 5 ab | drop: it is out of the reach of the chained pull's wait point | 1 |
| Warrior-Arms | w1 run 5 ab | drop: the controller's focus order N | 1 |
| Warrior-Arms | w1 run 5 ab | no target row | 1 |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| DeathKnight-Frost | log | 83.6k | 11.7k | 11 | 0.91 | Spirit of Hunger 91%, Earthwhisper Tender 9% |
| DeathKnight-Frost | w1 run 5 ad | 101.9k | 12.5k | 13 | 0.85 | Spirit of Hunger 85%, Territorial Matriarch 15% |
| DeathKnight-Frost | w1 run 5 ab | 97.6k | 13.4k | 14 | 1.00 | Spirit of Hunger 100% |
| Druid-Guardian | log | 44.0k | 4152.3 | 11 | 0.82 | Spirit of Hunger 82%, Earthwhisper Tender 18% |
| Druid-Guardian | w1 run 5 ad | 51.7k | 4717.7 | 17 | 0.24 | Thornclaw Gatherer 29%, Starvation Effigy 24%, Spirit of Hunger 24% |
| Druid-Guardian | w1 run 5 ab | 55.0k | 6208.9 | 18 | 0.44 | Spirit of Hunger 44%, Thornclaw Gatherer 22%, Keen-Eyed Striker 11% |
| Rogue-Subtlety | log | 89.0k | 12.6k | 5 | 0.80 | Spirit of Hunger 80%, Earthwhisper Tender 20% |
| Rogue-Subtlety | w1 run 5 ad | 72.8k | 8927.4 | 11 | 0.73 | Spirit of Hunger 73%, Territorial Matriarch 27% |
| Rogue-Subtlety | w1 run 5 ab | 76.8k | 10.4k | 11 | 0.91 | Spirit of Hunger 91%, Territorial Matriarch 9% |
| Shaman-Restoration | log | 5612.0 | 660.5 | 1 | 1.00 | Spirit of Hunger 100% |
| Shaman-Restoration | w1 run 5 ad | 4523.7 | 350.5 | 0 | 0.00 |  |
| Shaman-Restoration | w1 run 5 ab | 3454.7 | 241.0 | 0 | 0.00 |  |
| Warrior-Arms | log | 57.6k | 12.7k | 11 | 0.91 | Spirit of Hunger 91%, Thornclaw Gatherer 9% |
| Warrior-Arms | w1 run 5 ad | 50.6k | 11.2k | 12 | 0.83 | Spirit of Hunger 83%, Territorial Matriarch 17% |
| Warrior-Arms | w1 run 5 ab | 47.8k | 10.5k | 12 | 0.75 | Spirit of Hunger 75%, Thornclaw Gatherer 8%, Earthwhisper Tender 8% |

### DeathKnight-Frost: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours | 4 Keen-Eyed Striker | Empower Rune Weapon, Frostscythe, Howling Blast, Glacial Advance, Howling Blast | 0.00 | 1034.6 | 10 |
| -10 | ours | 1 Thornclaw Gatherer, 1 Territorial Matriarch | Frostscythe, Howling Blast, Glacial Advance | 0.00 | 1263.4 | 10 |
| -5 | log | 1 Warding Incense | Burn Incense | 0.00 | 0.00 | 0 |
| -5 | ours | 1 Keen-Eyed Striker, 1 Territorial Matriarch | Glacial Advance, Mind Freeze, Frostscythe, Glacial Advance, Frostscythe | 0.00 | 1080.1 | 11 |
| -5 | ours | 1 Earthwhisper Tender | Mind Freeze, Frostscythe, Glacial Advance | 0.00 | 891.1 | 10 |
| 0 | log | 4 Spirit of Hunger | Potion of Recklessness, Empower Rune Weapon, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Breath of Sindragosa, Frostscythe, Empower Rune Weapon, Exterminate, Frostwyrm's Fury, Exterminate | 1207.3 | 5934.4 | 18 |
| 0 | ours | 2 Territorial Matriarch, 2 Spirit of Hunger | Stoneform, Howling Blast, Glacial Advance, Potion of Recklessness, Empower Rune Weapon, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Breath of Sindragosa, Empower Rune Weapon | 635.6 | 7347.5 | 17 |
| 0 | ours | 5 Spirit of Hunger | Howling Blast, Potion of Recklessness, Empower Rune Weapon, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Breath of Sindragosa, Empower Rune Weapon, Frostwyrm's Fury, Frostscythe | 838.2 | 9099.3 | 16 |
| 5 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Frostscythe, Exterminate, Howling Blast, Exterminate, Frostscythe, Empower Rune Weapon, Exterminate, Frostscythe, Exterminate, Glacial Advance, Mind Freeze, Frostscythe | 2905.0 | 14.2k | 18 |
| 5 | ours | 5 Spirit of Hunger | Frostwyrm's Fury, Frostscythe, Frostwyrm's Fury, Frostscythe x3, Howling Blast, Icebound Fortitude, Glacial Advance | 3132.2 | 24.4k | 18 |
| 5 | ours | 5 Spirit of Hunger | Frostwyrm's Fury, Frostscythe x2, Howling Blast, Icebound Fortitude, Glacial Advance, Frostscythe, Howling Blast | 3040.1 | 17.8k | 17 |
| 10 | log | 2 Spirit of Hunger | Howling Blast, Frostscythe, Glacial Advance, Frostwyrm's Fury, Frostscythe, Howling Blast, Frostscythe, Glacial Advance | 2557.6 | 17.7k | 18 |
| 10 | ours | 4 Spirit of Hunger | Frostscythe, Glacial Advance, Frostscythe, Glacial Advance x2, Empower Rune Weapon, Frostscythe | 1778.8 | 13.2k | 17 |
| 10 | ours | 4 Spirit of Hunger | Glacial Advance, Frostscythe, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Howling Blast | 2278.3 | 16.1k | 17 |
| 15 | log | 2 Spirit of Hunger | Anti-Magic Shell, Frostscythe, Glacial Advance, Frostscythe, Howling Blast, Frostscythe, Empower Rune Weapon, Frostscythe | 2093.3 | 13.8k | 13 |
| 15 | ours | 4 Spirit of Hunger | Howling Blast, Frostscythe, Glacial Advance, Frostscythe, Mind Freeze, Glacial Advance, Howling Blast, Glacial Advance | 2665.7 | 14.8k | 14 |
| 15 | ours | 5 Spirit of Hunger | Empower Rune Weapon, Frostscythe x2, Glacial Advance, Frostscythe, Glacial Advance, Howling Blast | 2335.2 | 14.7k | 13 |
| 20 | log | 2 Spirit of Hunger | Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance | 1454.3 | 9753.4 | 13 |
| 20 | ours | 5 Spirit of Hunger | Frostscythe, Glacial Advance, Empower Rune Weapon, Frostscythe x2, Glacial Advance, Frostscythe | 2245.2 | 16.4k | 14 |
| 20 | ours | 5 Spirit of Hunger | Glacial Advance, Empower Rune Weapon, Frostscythe x2, Glacial Advance, Mind Freeze, Frostscythe, Howling Blast | 2038.6 | 13.0k | 13 |
| 25 | log | 2 Spirit of Hunger | Frostscythe, Glacial Advance, Howling Blast, Frostscythe, Empower Rune Weapon, Glacial Advance | 1109.1 | 7417.1 | 13 |
| 25 | ours | 3 Spirit of Hunger | Frostscythe, Glacial Advance, Howling Blast, Glacial Advance, Frostscythe, Glacial Advance | 1352.0 | 9046.6 | 14 |
| 25 | ours | 4 Spirit of Hunger | Glacial Advance, Howling Blast, Glacial Advance, Empower Rune Weapon, Frostscythe, Howling Blast, Glacial Advance | 2198.2 | 9142.5 | 13 |
| 30 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Frostscythe, Mind Freeze, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Howling Blast | 402.5 | 5760.0 | 13 |
| 30 | ours | 5 Spirit of Hunger | Howling Blast, Frostscythe, Glacial Advance, Howling Blast, Empower Rune Weapon, Glacial Advance, Frostscythe | 1740.7 | 9946.7 | 14 |
| 30 | ours | 2 Spirit of Hunger, 2 Earthwhisper Tender | Howling Blast, Frostscythe, Glacial Advance, Howling Blast, Frostscythe | 806.7 | 7811.6 | 14 |
| 35 | log | 1 Keen-Eyed Striker | Glacial Advance, Frostscythe, Glacial Advance, Howling Blast, Frostscythe, Glacial Advance | 0.00 | 5825.8 | 12 |
| 35 | ours | 2 Spirit of Hunger | Glacial Advance, Howling Blast, Frostscythe | 645.1 | 4584.2 | 14 |
| 35 | ours | 3 Earthwhisper Tender, 1 Thornclaw Gatherer | Glacial Advance, Howling Blast, Glacial Advance, Empower Rune Weapon, Frostscythe, Glacial Advance, Frostscythe | 0.00 | 5258.0 | 12 |
| 40 | log | 3 Keen-Eyed Striker | Howling Blast, Empower Rune Weapon, Frostscythe, Glacial Advance, Howling Blast, Glacial Advance | 0.00 | 4478.2 | 12 |
| 40 | ours | 2 Earthwhisper Tender | Glacial Advance, Frostscythe, Howling Blast | 0.00 | 3827.6 | 12 |
| 40 | ours | 2 Thornclaw Gatherer | Glacial Advance, Howling Blast, Glacial Advance, Frostscythe | 0.00 | 3464.3 | 11 |
| 45 | log | 2 Territorial Matriarch | Frostscythe, Howling Blast, Pillar of Frost, Reaper's Mark, Glacial Advance | 0.00 | 7183.9 | 12 |
| 45 | ours | 3 Keen-Eyed Striker | Glacial Advance, Howling Blast, Empower Rune Weapon, Pillar of Frost, Reaper's Mark | 0.00 | 3759.7 | 10 |
| 45 | ours | 4 Thornclaw Gatherer | Howling Blast, Frostscythe, Pillar of Frost, Howling Blast, Glacial Advance, Empower Rune Weapon | 0.00 | 9581.0 | 11 |
| 50 | log | 5 Territorial Matriarch, 1 Earthwhisper Tender | Frostscythe, Empower Rune Weapon, Exterminate x2, Frostscythe, Mind Freeze, Exterminate x2, Howling Blast, Frostscythe, Exterminate | 0.00 | 10.5k | 12 |
| 50 | ours | 2 Spirit of Hunger, 1 Territorial Matriarch | Frostscythe, Howling Blast, Obliterate | 540.3 | 2566.8 | 11 |
| 50 | ours | 3 Thornclaw Gatherer | Frostscythe, Reaper's Mark, Glacial Advance, Frostscythe | 0.00 | 3850.4 | 6 |
| 55 | log | 1 Territorial Matriarch | Exterminate, Frostscythe, Anti-Magic Shell, Glacial Advance, Frostscythe, Glacial Advance, Obliterate | 0.00 | 2935.1 | 8 |
| 55 | ours | 2 Spirit of Hunger | Glacial Advance x2, Frostscythe, Howling Blast | 866.4 | 2364.1 | 11 |
| 55 | ours | 2 Territorial Matriarch, 1 Thornclaw Gatherer | Frostscythe, Glacial Advance, Frostscythe, Glacial Advance, Howling Blast | 0.00 | 2480.0 | 4 |

### DeathKnight-Frost: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 11.7k | 13.0k | 71.9k | 86.8k | - | - | - | - | -16.1k |
| Remorseless Winter | 0 | 0.00 | 658.5 | 580.6 | 8520.7 | 7272.1 | 541 | 399.0 | 17.0 | 19.7 | 1326.5 |
| Icy Death Torrent | 0 | 0.00 | 1323.4 | 1063.5 | 14.4k | 13.6k | 397 | 310.5 | 39.7 | 47.4 | 1039.9 |
| Auto Attack | 0 | 0.00 | 1608.3 | 1134.3 | 0.00 | 160.2 | 111 | 101.0 | 14.5 | 12.8 | 313.8 |
| Frostscythe | 18 | 15.0 | 712.6 | 666.7 | 9563.2 | 9382.7 | 260 | 215.0 | 39.5 | 46.7 | 226.6 |
| Rune of Critical Mass | 0 | 0.00 | 15.2 | 0.00 | 197.2 | 0.00 | 14 | 0.00 | 15.2 | - | 212.4 |
| Void Eruption | 0 | 0.00 | 58.9 | 48.8 | 689.3 | 540.0 | 96 | 79.5 | 7.79 | 7.41 | 159.4 |
| Venomfang Burst | 0 | 0.00 | 29.9 | 19.5 | 387.2 | 262.7 | 87 | 57.0 | 4.79 | 4.95 | 134.8 |
| Venomfang | 0 | 0.00 | 0.00 | 30.7 | 69.6 | 29.1 | 35 | 26.0 | 1.99 | 2.30 | 9.82 |
| Gnaw | 0 | 0.00 | 0.02 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.02 | - | 0.02 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Raise Dead | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Anti-Magic Shell | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pillar of Frost | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Absolute Zero | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.00 | - | 0.00 |
| Mind Freeze | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wave of Souls | 0 | 0.00 | 122.5 | 51.6 | 812.8 | 887.5 | 32 | 25.0 | 29.2 | 37.6 | -3.72 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 4.64 | 8.90 | 10.0 | 24 | 39.5 | 0.37 | 0.37 | -5.74 |
| Claw | 0 | 0.00 | 28.4 | 18.2 | 0.00 | 17.9 | 15 | 19.0 | 1.89 | 1.90 | -7.74 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 14.8 | 23.7 | 23.7 | 5 | 6.50 | 5.93 | 5.93 | -8.89 |
| Devour Morsel | 0 | 0.00 | 113.2 | 286.8 | 202.3 | 37.7 | 16 | 14.5 | 19.7 | 22.4 | -8.99 |
| Reaper's Mark | 1 | 1.00 | 686.8 | 656.7 | 1790.8 | 1895.2 | 19 | 17.0 | 130.4 | 150.1 | -74.3 |
| Frostwyrm's Fury | 2 | 2.00 | 522.2 | 264.7 | 4880.9 | 5279.1 | 32 | 32.5 | 168.8 | 170.6 | -140.7 |
| Rotten Supplies | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 154.7 | 0 | 0.50 | - | 309.5 | -154.7 |
| Acidbrood Scourge | 0 | 0.00 | 10.8 | 22.9 | 143.8 | 337.7 | 17 | 36.5 | 9.10 | 9.88 | -206.0 |
| Empower Rune Weapon | 5 | 4.50 | 360.4 | 412.4 | 1325.5 | 1539.8 | 74 | 65.0 | 22.8 | 30.0 | -266.2 |
| Breath of Sindragosa | 1 | 1.00 | 1194.3 | 1288.1 | 3347.3 | 3721.6 | 429 | 397.5 | 10.6 | 12.6 | -468.0 |
| Exterminate | 6 | 0.00 | 844.5 | 710.6 | 1932.6 | 2553.9 | 56 | 53.5 | 49.6 | 61.0 | -487.3 |
| Glacial Advance | 10 | 12.0 | 1056.9 | 1022.2 | 12.9k | 14.0k | 387 | 379.5 | 36.0 | 39.7 | -1117.5 |
| Howling Blast | 7 | 8.00 | 1784.5 | 1742.5 | 4168.0 | 5389.6 | 104 | 112.0 | 57.2 | 63.7 | -1179.6 |
| Frost Fever | 0 | 0.00 | 369.3 | 377.4 | 5046.2 | 6770.4 | 230 | 261.0 | 23.5 | 27.4 | -1732.3 |
| Cryogenic Chamber | 0 | 0.00 | 0.00 | 200.6 | 0.00 | 3277.0 | 0 | 16.0 | - | 217.4 | -3477.6 |
| Hypopyrexia | 0 | 0.00 | 222.4 | 2363.4 | 1497.1 | 9543.9 | 391 | 379.5 | 4.40 | 31.4 | -10.2k |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch, 1 Keen-Eyed Striker | Stampeding Roar, Barkskin, Innervate, Thrash, Skull Bash x2, Moonfire, Ironfur, Moonfire | 0.00 | 474.7 | 8 |
| -10 | ours | 5 Thornclaw Gatherer | Moonfire, Ironfur, Moonfire x2, Ironfur, Thrash, Moonfire, Ironfur | 0.00 | 981.0 | 11 |
| -10 | ours | 3 Thornclaw Gatherer, 1 Curious Yearling | Moonfire x2, Ironfur, Moonfire, Ironfur, Thrash | 0.00 | 1452.4 | 11 |
| -5 | log | 2 Territorial Matriarch, 1 Spirit of Hunger | Thrash, Ironfur, Moonfire x2, Growl, Thrash | 0.00 | 576.9 | 13 |
| -5 | ours | 1 Curious Yearling, 1 Spirit of Hunger, 1 Keen-Eyed Striker | Ironfur, Growl, Swipe, Survival Instincts, Frenzied Regeneration, Thrash | 0.00 | 1203.2 | 16 |
| -5 | ours | 3 Thornclaw Gatherer, 1 Curious Yearling | Moonfire, Ironfur, Moonfire x2, Ironfur, Growl | 0.00 | 1165.5 | 13 |
| 0 | log | 3 Spirit of Hunger | Ironfur, Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Wild Guardian, Liquid Luster, Thrash, Ironfur, Lunar Beam x2, Thrash, Mangle, Ironfur | 363.1 | 3521.3 | 17 |
| 0 | ours | 4 Thornclaw Gatherer, 1 Keen-Eyed Striker, 1 Earthwhisper Tender | Ironfur, Moonfire, Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Liquid Luster, Thrash, Ironfur, Lunar Beam, Skull Bash, Mangle, Thrash, Ironfur | 180.3 | 4238.0 | 17 |
| 0 | ours | 3 Spirit of Hunger, 2 Keen-Eyed Striker, 1 Territorial Matriarch | Thrash, Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Growl, Liquid Luster, Ironfur, Thrash, Lunar Beam, Ironfur, Mangle, Ironfur, Thrash | 794.4 | 5982.0 | 17 |
| 5 | log | 3 Spirit of Hunger, 2 Earthwhisper Tender | Thrash, Maul, Thrash, Ironfur, Mangle, Ironfur, Thrash, Skull Bash x2, Mangle, Ironfur | 1083.1 | 8222.9 | 18 |
| 5 | ours | 3 Starvation Effigy, 2 Territorial Matriarch, 1 Thornclaw Gatherer | Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 555.1 | 10.0k | 18 |
| 5 | ours | 3 Thornclaw Gatherer, 2 Spirit of Hunger, 1 Earthwhisper Tender | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Skull Bash, Ironfur, Mangle, Ironfur, Soothe | 1242.4 | 10.2k | 17 |
| 10 | log | 3 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Maul, Thrash, Ironfur x2, Mangle | 1146.5 | 8972.4 | 18 |
| 10 | ours | 4 Spirit of Hunger, 1 Starvation Effigy | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Soothe, Ironfur, Mangle | 1283.5 | 11.0k | 18 |
| 10 | ours | 3 Spirit of Hunger, 2 Starvation Effigy, 1 Thornclaw Gatherer | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur, Mangle | 1472.9 | 12.6k | 16 |
| 15 | log | 2 Territorial Matriarch | Ironfur, Thrash, Soothe, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur x2 | 630.2 | 6004.4 | 13 |
| 15 | ours | 6 Spirit of Hunger | Ironfur, Thrash, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Mangle, Ironfur | 1030.6 | 7032.0 | 14 |
| 15 | ours | 5 Spirit of Hunger | Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Thrash, Ironfur | 837.2 | 6927.0 | 13 |
| 20 | log | 3 Territorial Matriarch, 2 Earthwhisper Tender | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Skull Bash x2, Ironfur, Thrash | 334.6 | 5532.1 | 13 |
| 20 | ours | 6 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Thrash, Mangle, Ironfur | 776.6 | 6967.0 | 14 |
| 20 | ours | 5 Spirit of Hunger | Soothe, Thrash, Ironfur, Mangle, Thrash, Ironfur, Mangle, Ironfur, Thrash | 673.5 | 5023.9 | 13 |
| 25 | log | 3 Territorial Matriarch | Ironfur, Mangle, Thrash, Ironfur, Soothe, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 368.7 | 5072.2 | 13 |
| 25 | ours | 5 Spirit of Hunger | Thrash, Ironfur, Mangle, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur | 637.1 | 5934.5 | 14 |
| 25 | ours | 6 Spirit of Hunger | Mangle, Ironfur, Thrash, Ironfur, Moonfire, Thrash, Ironfur, Mangle, Ironfur, Thrash | 765.8 | 5268.9 | 13 |
| 30 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Thrash, Ironfur x2, Mangle, Thrash, Ironfur, Mangle, Ironfur | 226.3 | 4267.5 | 13 |
| 30 | ours | 2 Spirit of Hunger, 2 Territorial Matriarch, 1 Thornclaw Gatherer | Soothe, Thrash, Ironfur, Mangle, Thrash, Ironfur, Moonfire, Ironfur, Thrash | 568.4 | 5258.9 | 14 |
| 30 | ours | 2 Spirit of Hunger, 2 Thornclaw Gatherer, 1 Territorial Matriarch | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur | 483.6 | 5127.7 | 14 |
| 35 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Barkskin, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 0.00 | 4356.3 | 12 |
| 35 | ours | 3 Thornclaw Gatherer, 2 Earthwhisper Tender | Mangle, Ironfur, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Skull Bash, Moonfire, Ironfur | 305.2 | 4049.8 | 14 |
| 35 | ours | 5 Thornclaw Gatherer | Ironfur, Thrash, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Moonfire, Ironfur, Moonfire | 0.00 | 3494.3 | 12 |
| 40 | log | 6 Territorial Matriarch | Moonfire, Ironfur, Moonfire, Thrash, Ironfur, Mangle, Ironfur, Lunar Beam x2, Ironfur, Moonfire | 0.00 | 3743.3 | 12 |
| 40 | ours | 6 Territorial Matriarch | Moonfire, Thrash, Ironfur, Mangle, Ironfur, Moonfire, Ironfur, Lunar Beam, Thrash | 0.00 | 3431.1 | 12 |
| 40 | ours | 5 Thornclaw Gatherer | Thrash, Mangle, Ironfur, Lunar Beam, Moonfire, Ironfur, Thrash | 0.00 | 2939.4 | 11 |
| 45 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Moonfire, Ironfur, Moonfire, Thrash | 0.00 | 3633.3 | 12 |
| 45 | ours | 3 Territorial Matriarch | Mangle, Ironfur, Moonfire, Ironfur, Thrash, Ironfur | 16.0 | 2542.1 | 11 |
| 45 | ours | 4 Thornclaw Gatherer | Ironfur, Mangle, Ironfur, Moonfire x2, Ironfur, Thrash | 0.00 | 2522.2 | 11 |
| 50 | log | 2 Territorial Matriarch | Mangle, Ironfur x2, Moonfire, Ironfur, Frenzied Regeneration, Thrash | 0.00 | 3780.2 | 12 |
| 50 | ours | 2 Territorial Matriarch, 1 Thornclaw Gatherer | Mangle, Frenzied Regeneration, Ironfur, Moonfire, Thrash, Ironfur | 42.7 | 1815.3 | 11 |
| 50 | ours | 2 Thornclaw Gatherer, 2 Territorial Matriarch | Mangle, Ironfur, Frenzied Regeneration, Moonfire, Ironfur, Thrash, Mangle | 0.00 | 1160.7 | 6 |
| 55 | log | 3 Territorial Matriarch | Mangle, Ironfur x2, Thrash, Mangle, Ironfur, Moonfire | 0.00 | 1030.1 | 7 |
| 55 | ours | 2 Keen-Eyed Striker, 1 Territorial Matriarch, 1 Thornclaw Gatherer | Growl, Mangle, Ironfur, Moonfire, Frenzied Regeneration, Ironfur, Concentrated Silvermoon Health Potion, Thrash | 79.0 | 990.9 | 11 |
| 55 | ours | 4 Territorial Matriarch | Ironfur, Moonfire x2, Ironfur, Thrash, Mangle, Ironfur | 0.00 | 495.2 | 4 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 4152.3 | 5463.3 | 39.8k | 47.9k | - | - | - | - | -9380.3 |
| Spirit's Wrath | 0 | 0.00 | 331.5 | 0.00 | 1099.8 | 395.2 | 23 | 5.00 | 62.2 | 79.0 | 1036.1 |
| Rune of Critical Mass | 0 | 0.00 | 16.8 | 0.00 | 305.8 | 0.00 | 19 | 0.00 | 17.0 | - | 322.6 |
| Rampant Thorn | 0 | 0.00 | 150.3 | 124.7 | 1471.2 | 1338.9 | 334 | 321.0 | 4.85 | 4.56 | 157.9 |
| Void Eruption | 0 | 0.00 | 17.2 | 11.8 | 224.8 | 161.5 | 39 | 40.0 | 6.20 | 4.33 | 68.6 |
| Maul | 2 | 0.00 | 66.6 | 0.00 | 0.00 | 0.00 | 2 | 0.00 | 33.3 | - | 66.6 |
| Devour Morsel | 0 | 0.00 | 49.4 | 77.3 | 127.3 | 80.8 | 11 | 11.0 | 16.1 | 14.4 | 18.6 |
| Rune of Lingering | 0 | 0.00 | 3.14 | 1.56 | 19.8 | 12.2 | 58 | 35.0 | 0.39 | 0.39 | 9.16 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.28 | 3.11 | 25.0 | 25.0 | 5 | 4.50 | 6.25 | 6.26 | 3.11 |
| Wild Guardian | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 4 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 26 | 24.5 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Auto Attack | 0 | 0.00 | 238.2 | 329.0 | 152.6 | 146.3 | 24 | 28.0 | 16.3 | 17.0 | -84.5 |
| Acidbrood Scourge | 0 | 0.00 | 14.1 | 18.8 | 200.6 | 282.4 | 30 | 42.0 | 7.15 | 7.17 | -86.5 |
| Starsurge | 0 | 0.00 | 0.00 | 33.4 | 271.4 | 351.2 | 8 | 7.50 | 33.9 | 51.3 | -113.3 |
| Lunar Beam | 2 | 1.00 | 315.9 | 186.6 | 1205.7 | 1505.1 | 66 | 66.0 | 23.1 | 25.6 | -170.0 |
| Boundless Moonlight | 0 | 0.00 | 0.00 | 37.4 | 0.00 | 422.8 | 0 | 8.50 | - | 54.1 | -460.2 |
| Vicious Brambles | 0 | 0.00 | 209.0 | 347.6 | 482.4 | 1288.8 | 79 | 100.5 | 8.75 | 16.3 | -945.1 |
| Fury of Elune | 0 | 0.00 | 0.00 | 48.9 | 0.00 | 1084.2 | 0 | 85.0 | - | 13.3 | -1133.1 |
| Thrash | 18 | 17.5 | 1814.8 | 2292.2 | 27.0k | 28.2k | 516 | 528.5 | 55.9 | 57.6 | -1625.8 |
| Moonfire | 0 | 1.00 | 463.3 | 556.8 | 5051.6 | 7382.3 | 325 | 383.0 | 17.0 | 20.7 | -2424.3 |
| Mangle | 12 | 15.0 | 455.8 | 1394.2 | 2156.5 | 5238.4 | 36 | 60.0 | 72.6 | 110.5 | -4020.3 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 1 Thornclaw Gatherer | Gather Berries, Stealth, Shadowstrike | 0.00 | 72.1 | 1 |
| -10 | ours | 4 Thornclaw Gatherer | Backstab, Eviscerate, Shuriken Storm, Black Powder | 0.00 | 411.2 | 10 |
| -10 | ours | 3 Thornclaw Gatherer | Shuriken Storm x3 | 0.00 | 503.6 | 10 |
| -5 | log | 1 Earthwhisper Tender | Backstab | 0.00 | 88.1 | 6 |
| -5 | ours | 1 Thornclaw Gatherer, 1 Territorial Matriarch, 1 Earthwhisper Tender | Shuriken Storm x3 | 0.00 | 728.2 | 16 |
| -5 | ours | 3 Earthwhisper Tender, 1 Thornclaw Gatherer | Black Powder, Shuriken Storm, Coup de Grace, Backstab | 0.00 | 1756.8 | 10 |
| 0 | log | 1 Earthwhisper Tender, 1 Spirit of Hunger | Backstab x2, Potion of Recklessness | 60.7 | 305.2 | 16 |
| 0 | ours | 2 Territorial Matriarch, 1 Spirit of Hunger | Crimson Vial, Stoneform, Shuriken Storm, Coup de Grace, Feint, Shuriken Storm | 29.2 | 1638.6 | 16 |
| 0 | ours | 3 Spirit of Hunger | Shuriken Toss x2, Shuriken Storm | 8.46 | 118.2 | 16 |
| 5 | log | 2 Spirit of Hunger | Shuriken Storm x2, Goremaw's Bite, Shadow Blades, Shadow Dance, Voracious Heart of Ula'tek, Secret Technique x2, Shuriken Storm x2 | 2218.9 | 16.3k | 18 |
| 5 | ours | 3 Spirit of Hunger | Potion of Recklessness, Shuriken Storm x2, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Feint | 197.5 | 526.4 | 17 |
| 5 | ours | 3 Spirit of Hunger | Potion of Recklessness, Shuriken Storm, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Feint, Stoneform, Secret Technique, Tricks of the Trade, Crimson Vial | 3237.9 | 16.8k | 17 |
| 10 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Coup de Grace, Cloak of Shadows | 3519.6 | 17.5k | 18 |
| 10 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Secret Technique, Shuriken Storm, Black Powder, Shuriken Storm, Shiv | 3590.2 | 24.3k | 17 |
| 10 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Evasion, Shiv, Coup de Grace, Shuriken Storm, Feint, Black Powder, Kick | 1973.7 | 8218.9 | 17 |
| 15 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Shadow Dance, Black Powder, Kick, Shuriken Storm x2, Black Powder, Shuriken Storm x2 | 2543.7 | 16.1k | 13 |
| 15 | ours | 5 Spirit of Hunger | Black Powder, Shuriken Storm, Black Powder, Tricks of the Trade, Shadow Dance, Shuriken Storm, Coup de Grace | 2211.1 | 12.6k | 14 |
| 15 | ours | 5 Spirit of Hunger | Shuriken Storm, Shadow Dance, Black Powder, Shuriken Storm, Black Powder, Shuriken Storm | 2406.9 | 19.5k | 13 |
| 20 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Secret Technique x2, Black Powder, Shuriken Storm x2 | 2948.5 | 18.9k | 13 |
| 20 | ours | 5 Spirit of Hunger | Shuriken Storm, Black Powder, Shuriken Storm, Feint, Evasion, Secret Technique, Kick, Shuriken Storm | 2258.4 | 17.0k | 14 |
| 20 | ours | 5 Spirit of Hunger | Black Powder, Shuriken Storm, Secret Technique, Shuriken Storm, Coup de Grace | 1821.4 | 13.7k | 13 |
| 25 | log | 1 Spirit of Hunger | Black Powder x2, Shuriken Storm x2, Coup de Grace, Black Powder | 1163.9 | 6163.9 | 13 |
| 25 | ours | 2 Spirit of Hunger, 2 Thornclaw Gatherer, 1 Territorial Matriarch | Black Powder x2, Shuriken Storm, Black Powder, Shiv | 515.4 | 6405.4 | 14 |
| 25 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Black Powder, Shiv, Black Powder x2 | 814.1 | 5304.0 | 13 |
| 30 | log |  | Shuriken Storm x2, Black Powder x2, Shuriken Storm x2, Black Powder | 164.9 | 3472.6 | 14 |
| 30 | ours | 4 Spirit of Hunger | Crimson Vial, Black Powder x2, Feint, Shuriken Storm x2 | 292.0 | 2876.0 | 14 |
| 30 | ours | 3 Spirit of Hunger, 2 Earthwhisper Tender | Shuriken Storm, Feint, Black Powder x2, Shuriken Storm x2 | 233.2 | 3722.6 | 14 |
| 35 | log | 1 Territorial Matriarch | Black Powder, Feint, Shuriken Storm x2, Shadow Dance, Secret Technique x2, Shuriken Storm x2, Black Powder | 0.00 | 9448.7 | 12 |
| 35 | ours | 2 Spirit of Hunger, 2 Earthwhisper Tender | Shuriken Storm, Shadow Dance, Secret Technique, Shuriken Storm, Coup de Grace | 252.9 | 2163.7 | 14 |
| 35 | ours | 5 Earthwhisper Tender | Shuriken Storm, Shadow Dance, Secret Technique, Kick, Shuriken Storm, Feint, Coup de Grace, Shuriken Storm | 0.00 | 11.4k | 12 |
| 40 | log | 1 Earthwhisper Tender | Black Powder, Shuriken Storm x2, Black Powder x2, Kick, Shuriken Storm x2 | 0.00 | 5492.4 | 12 |
| 40 | ours | 4 Earthwhisper Tender | Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 0.00 | 6138.7 | 12 |
| 40 | ours | 5 Thornclaw Gatherer | Black Powder, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 0.00 | 4548.2 | 11 |
| 45 | log | 1 Territorial Matriarch | Coup de Grace, Black Powder, Shuriken Storm x2, Black Powder x2 | 0.00 | 4597.0 | 12 |
| 45 | ours | 3 Keen-Eyed Striker, 2 Territorial Matriarch | Shuriken Storm, Black Powder x2, Tricks of the Trade, Shuriken Storm, Black Powder | 0.00 | 3741.0 | 10 |
| 45 | ours | 5 Thornclaw Gatherer | Shuriken Storm, Black Powder x2, Shuriken Storm, Black Powder | 0.00 | 2389.8 | 11 |
| 50 | log | 2 Territorial Matriarch | Shuriken Storm x2, Goremaw's Bite, Shadow Dance, Secret Technique x2 | 0.00 | 4866.4 | 12 |
| 50 | ours | 3 Spirit of Hunger, 1 Keen-Eyed Striker, 1 Territorial Matriarch | Black Powder, Shuriken Storm, Backstab, Eviscerate, Goremaw's Bite | 306.7 | 736.8 | 12 |
| 50 | ours | 3 Thornclaw Gatherer | Shuriken Storm x2, Goremaw's Bite, Feint, Shadow Dance | 0.00 | 821.9 | 6 |
| 55 | log | 1 Territorial Matriarch | Shuriken Storm x2, Feint, Black Powder x2, Shuriken Storm x2, Coup de Grace | 0.00 | 3998.7 | 8 |
| 55 | ours | 4 Spirit of Hunger | Backstab, Shadow Dance, Secret Technique, Black Powder, Shuriken Storm | 1301.9 | 3590.1 | 10 |
| 55 | ours | 4 Territorial Matriarch, 1 Thornclaw Gatherer | Secret Technique, Shuriken Storm, Coup de Grace, Eviscerate, Shadowstrike | 0.00 | 4759.2 | 4 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.6k | 9688.5 | 76.4k | 65.1k | - | - | - | - | 14.2k |
| Secret Technique | 4 | 2.00 | 1761.7 | 1294.5 | 12.8k | 10.0k | 93 | 91.5 | 156.3 | 123.8 | 3206.3 |
| Black Powder | 10 | 8.50 | 720.6 | 556.3 | 10.9k | 7863.3 | 139 | 114.5 | 83.4 | 73.5 | 3171.1 |
| Shadow Blades | 1 | 1.00 | 1347.4 | 1081.0 | 9267.1 | 7460.7 | 698 | 499.5 | 15.2 | 17.1 | 2072.8 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 436.9 | 215.3 | 4892.2 | 3080.9 | 139 | 107.0 | 38.3 | 30.8 | 2032.9 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 461.7 | 452.2 | 7404.1 | 5894.7 | 86 | 80.5 | 91.5 | 78.8 | 1519.0 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2993.1 | 2021.7 | 4204.3 | 4041.8 | 39 | 711.0 | 184.5 | 8.53 | 1133.9 |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1032.0 | 805.5 | 7696.3 | 7258.3 | 31 | 30.5 | 281.6 | 264.4 | 664.4 |
| Nimble Flurry | 0 | 0.00 | 0.00 | 164.7 | 9291.6 | 8483.6 | 804 | 951.0 | 11.6 | 9.09 | 643.3 |
| Lingering Shadow | 0 | 0.00 | 485.6 | 505.2 | 4644.3 | 4177.7 | 359 | 300.0 | 14.3 | 15.6 | 447.0 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1216.5 | 692.6 | 0.00 | 104.8 | 12 | 12.0 | 101.4 | 66.4 | 419.2 |
| Rune of Critical Mass | 0 | 0.00 | 7.70 | 0.00 | 196.9 | 0.00 | 13 | 0.00 | 15.7 | - | 204.6 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 488.4 | 387.7 | 0.00 | 27.9 | 2 | 2.00 | 244.2 | 207.8 | 72.8 |
| Backstab | 2 | 0.00 | 25.0 | 0.00 | 25.5 | 0.00 | 2 | 0.00 | 25.2 | - | 50.5 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 20.7 | 59.3 | 5.92 | 11 | 4.50 | 5.93 | 5.92 | 38.6 |
| Rune of Lingering | 0 | 0.00 | 2.96 | 6.66 | 24.0 | 4.44 | 73 | 30.0 | 0.37 | 0.37 | 15.9 |
| Instant Poison | 0 | 0.00 | 45.0 | 38.3 | 129.5 | 136.1 | 186 | 184.5 | 0.94 | 0.95 | 0.09 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Cloak of Shadows | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shuriken Toss | 0 | 1.00 | 0.00 | 1.01 | 0.00 | 0.00 | 0 | 1.00 | - | 1.01 | -1.01 |
| Breath of Corruption | 0 | 0.00 | 38.4 | 19.3 | 0.00 | 20.6 | 1 | 1.00 | 38.4 | 39.9 | -1.54 |
| Shiv | 0 | 2.00 | 0.00 | 0.00 | 0.00 | 11.6 | 0 | 2.00 | - | 5.82 | -11.6 |
| Devour Morsel | 0 | 0.00 | 144.1 | 194.2 | 89.1 | 53.1 | 13 | 11.5 | 17.9 | 21.5 | -14.1 |
| Goremaw's Bite | 1 | 1.00 | 201.2 | 215.3 | 372.6 | 430.8 | 28 | 39.0 | 20.5 | 16.6 | -72.4 |
| Void Eruption | 0 | 0.00 | 9.95 | 22.5 | 184.5 | 264.3 | 31 | 47.5 | 6.27 | 6.04 | -92.3 |
| Auto Attack | 0 | 0.00 | 472.2 | 467.1 | 3.41 | 120.4 | 105 | 113.0 | 4.53 | 5.20 | -111.9 |
| Unseen Blade | 0 | 0.00 | 368.8 | 0.00 | 0.00 | 499.9 | 8 | 9.00 | 46.1 | 55.5 | -131.1 |
| Acidbrood Scourge | 0 | 0.00 | 22.6 | 31.4 | 353.6 | 523.3 | 46 | 68.0 | 8.18 | 8.16 | -178.6 |
| Lashe Macabre | 0 | 0.00 | 43.6 | 206.6 | 493.6 | 621.6 | 9 | 12.0 | 59.7 | 69.0 | -290.9 |
| Shuriken Storm | 22 | 11.0 | 288.8 | 288.6 | 3445.6 | 3992.5 | 161 | 155.5 | 23.2 | 27.5 | -546.7 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  | Wind Rush Totem, Riptide | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Earthwhisper Tender | Riptide, Wind Shear, Chain Lightning | 0.00 | 77.7 | 2 |
| -10 | ours |  | Unleash Life, Riptide | 0.00 | 12.7 | 1 |
| -5 | log |  | Healing Wave, Unleash Life, Nature's Swiftness, Chain Heal | 0.00 | 0.00 | 0 |
| -5 | ours |  | Riptide, Chain Heal | 0.00 | 245.7 | 3 |
| -5 | ours |  | Lava Burst, Riptide, Stormstream Totem | 0.00 | 174.2 | 1 |
| 0 | log |  | Riptide, Surging Totem, Heroism, Stormstream Totem, Chain Heal, Liquid Luster, Healing Wave, Healing Stream Totem, Chain Heal | 16.8 | 346.8 | 12 |
| 0 | ours |  | Soulcoiler Ritual Vessel, Heroism, Surging Totem, Nature's Swiftness, Liquid Luster, Spirit Link Totem | 33.9 | 290.3 | 12 |
| 0 | ours |  | Nature's Swiftness, Healing Wave, Healing Surge, Heroism, Stormstream Totem, Surging Totem, Healing Stream Totem | 0.00 | 97.1 | 6 |
| 5 | log | 1 Spirit of Hunger | Healing Wave, Riptide, Chain Lightning, Healing Stream Totem, Chain Heal | 145.5 | 1030.1 | 17 |
| 5 | ours |  | Chain Heal x2, Riptide | 50.9 | 610.6 | 12 |
| 5 | ours |  | Riptide, Chain Heal x2 | 46.2 | 773.2 | 17 |
| 10 | log |  | Chain Heal, Healing Tide Totem, Healing Wave, Riptide | 71.8 | 813.3 | 14 |
| 10 | ours |  | Stormstream Totem, Healing Stream Totem, Healing Tide Totem, Chain Heal | 18.8 | 479.0 | 12 |
| 10 | ours |  | Healing Tide Totem, Liquid Luster, Healing Stream Totem, Stoneform, Chain Heal | 49.6 | 386.9 | 14 |
| 15 | log |  | Chain Heal x2 | 55.1 | 761.0 | 12 |
| 15 | ours | 2 Territorial Matriarch | Chain Heal, Chain Lightning x2 | 56.6 | 859.7 | 13 |
| 15 | ours |  | Unleash Life, Chain Heal, Healing Wave, Healing Surge | 51.8 | 546.1 | 12 |
| 20 | log | 1 Spirit of Hunger | Chain Lightning, Totemic Projection, Chain Heal | 165.5 | 599.6 | 11 |
| 20 | ours | 1 Territorial Matriarch | Flame Shock, Healing Stream Totem, Riptide x2, Stoneform | 132.5 | 1298.6 | 13 |
| 20 | ours |  | Riptide, Healing Wave, Healing Surge | 55.5 | 290.1 | 11 |
| 25 | log |  | Riptide, Healing Wave, Surging Totem, Healing Wave | 100.5 | 987.9 | 12 |
| 25 | ours |  | Stormstream Totem, Chain Heal, Surging Totem | 37.6 | 472.3 | 10 |
| 25 | ours |  | Healing Wave, Healing Surge, Surging Totem, Chain Heal | 37.9 | 698.9 | 13 |
| 30 | log |  | Healing Wave, Riptide, Unleash Life, Chain Heal, Riptide, Healing Stream Totem, Chain Heal | 105.2 | 652.0 | 12 |
| 30 | ours |  | Chain Heal x3 | 62.1 | 373.6 | 10 |
| 30 | ours |  | Riptide, Healing Stream Totem | 19.5 | 657.5 | 12 |
| 35 | log |  | Totemic Projection, Riptide, Chain Heal | 0.00 | 678.6 | 12 |
| 35 | ours |  | Healing Stream Totem | 15.2 | 445.4 | 12 |
| 35 | ours |  | Chain Heal, Riptide | 0.00 | 488.0 | 12 |
| 40 | log | 2 Thornclaw Gatherer | Chain Lightning x2 | 0.00 | 1156.7 | 12 |
| 40 | ours | 1 Territorial Matriarch | Chain Heal, Riptide, Chain Lightning, Chain Heal | 0.00 | 580.2 | 10 |
| 40 | ours |  | Chain Heal, Riptide | 0.00 | 671.5 | 11 |
| 45 | log | 2 Thornclaw Gatherer | Chain Lightning x2, Riptide | 0.00 | 599.4 | 11 |
| 45 | ours |  | Healing Wave | 0.00 | 0.00 | 0 |
| 45 | ours |  | Stormstream Totem, Healing Wave, Healing Surge, Riptide, Healing Stream Totem | 0.00 | 506.4 | 10 |
| 50 | log | 1 Territorial Matriarch | Chain Lightning, Riptide, Surging Totem, Healing Wave, Capacitor Totem | 0.00 | 609.7 | 10 |
| 50 | ours |  | Totemic Projection, Healing Wave, Chain Heal | 0.00 | 183.1 | 7 |
| 50 | ours | 1 Territorial Matriarch | Chain Heal, Chain Lightning | 0.00 | 578.8 | 6 |
| 55 | log |  | Healing Stream Totem, Chain Heal, Healing Wave, Riptide, Unleash Life | 0.00 | 215.2 | 5 |
| 55 | ours |  | Riptide, Surging Totem, Healing Stream Totem, Riptide | 60.2 | 377.2 | 10 |
| 55 | ours |  | Surging Totem | 0.00 | 145.1 | 3 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 660.5 | 295.8 | 4951.6 | 3693.5 | - | - | - | - | 1622.8 |
| Acid Rain | 0 | 0.00 | 421.0 | 295.8 | 4658.3 | 3347.1 | 207 | 154.5 | 24.5 | 23.6 | 1436.4 |
| Chain Lightning | 2 | 1.00 | 238.8 | 0.00 | 293.3 | 298.2 | 6 | 3.00 | 88.7 | 99.4 | 233.8 |
| Healing Stream Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 6 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 7 | 5.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 0.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 1 | 1.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Tide Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 5 | 3.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Auto Attack | 0 | 0.00 | 0.70 | 0.00 | 0.00 | 1.41 | 1 | 4.00 | 0.70 | 0.35 | -0.70 |
| Flame Shock | 0 | 0.50 | 0.00 | 0.00 | 0.00 | 46.7 | 0 | 6.00 | - | 7.78 | -46.7 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours | 4 Thornclaw Gatherer | Cleave, Mortal Strike, Overpower, Cleave | 0.00 | 1361.7 | 11 |
| -10 | ours | 2 Thornclaw Gatherer, 1 Territorial Matriarch | Cleave, Execute, Cleave | 0.00 | 3041.8 | 10 |
| -5 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Overpower, Cleave, Mortal Strike, Pummel | 0.00 | 712.5 | 5 |
| -5 | ours | 1 Curious Yearling, 1 Territorial Matriarch | Heroic Strike, Cleave | 0.00 | 438.7 | 6 |
| -5 | ours | 1 Territorial Matriarch, 1 Earthwhisper Tender, 1 Thornclaw Gatherer | Overpower, Mortal Strike, Heroic Strike | 0.00 | 1004.8 | 10 |
| 0 | log | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Overpower, Cleave, Battle Stance, Execute, Overpower, Cleave, Potion of Recklessness | 358.7 | 2905.0 | 17 |
| 0 | ours | 2 Territorial Matriarch, 1 Spirit of Hunger | Overpower, Defensive Stance, Cleave, Execute | 358.9 | 2270.1 | 17 |
| 0 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Overpower, Pummel, Cleave, Overpower, Mortal Strike, Execute, Potion of Recklessness | 472.8 | 2204.7 | 17 |
| 5 | log | 3 Spirit of Hunger | Avatar, Colossus Smash, Execute, Cleave, Bladestorm, Mortal Strike x2 | 2003.5 | 7828.2 | 18 |
| 5 | ours | 5 Spirit of Hunger | Potion of Recklessness, Overpower, Avatar, Shadowmeld, Colossus Smash, Cleave, Execute x2, Bladestorm | 1855.3 | 6500.6 | 18 |
| 5 | ours | 4 Spirit of Hunger | Avatar, Colossus Smash, Cleave, Execute, Overpower, Bladestorm, Defensive Stance | 2079.4 | 8582.4 | 17 |
| 10 | log | 5 Spirit of Hunger | Mortal Strike, Spell Reflection, Mortal Strike, Cleave, Execute, Overpower, Cleave, Overpower | 2893.4 | 11.7k | 18 |
| 10 | ours | 4 Spirit of Hunger | Pummel, Rallying Cry, Battle Stance, Cleave, Execute, Overpower, Cleave | 3099.0 | 11.9k | 17 |
| 10 | ours | 3 Spirit of Hunger | Rallying Cry, Battle Stance, Cleave, Execute, Overpower, Sweeping Strikes | 2524.3 | 9231.9 | 16 |
| 15 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Cleave, Pummel, Mortal Strike, Sweeping Strikes, Cleave, Execute | 2056.9 | 5457.1 | 13 |
| 15 | ours | 5 Spirit of Hunger | Overpower, Mortal Strike, Sweeping Strikes, Cleave, Execute, Mortal Strike | 1592.7 | 4148.7 | 14 |
| 15 | ours | 6 Spirit of Hunger | Defensive Stance, Cleave, Overpower, Execute, Cleave, Mortal Strike, Slam | 1346.1 | 3979.1 | 13 |
| 20 | log | 4 Spirit of Hunger | Overpower, Cleave, Execute, Bladestorm, Mortal Strike x2 | 2241.3 | 7441.7 | 13 |
| 20 | ours | 6 Spirit of Hunger | Cleave, Execute, Overpower, Cleave, Defensive Stance, Execute, Bladestorm | 2020.5 | 6260.2 | 14 |
| 20 | ours | 5 Spirit of Hunger | Cleave, Execute, Overpower, Cleave, Bladestorm, Battle Stance | 1383.3 | 5032.2 | 13 |
| 25 | log | 6 Spirit of Hunger | Mortal Strike x3, Cleave, Execute, Overpower, Cleave, Execute | 2264.2 | 7349.5 | 13 |
| 25 | ours | 3 Spirit of Hunger | Execute, Cleave, Overpower | 1569.5 | 6043.6 | 14 |
| 25 | ours | 3 Spirit of Hunger | Execute, Cleave, Execute, Pummel | 2067.1 | 6795.4 | 13 |
| 30 | log | 2 Spirit of Hunger, 2 Thornclaw Gatherer | Mortal Strike, Die by the Sword, Cleave, Execute, Overpower, Cleave, Execute | 877.6 | 4694.9 | 14 |
| 30 | ours | 7 Spirit of Hunger | Overpower, Cleave, Execute, Pummel, Overpower, Cleave, Spell Reflection, Overpower, Mortal Strike | 1118.5 | 3654.6 | 14 |
| 30 | ours | 4 Spirit of Hunger, 3 Earthwhisper Tender | Overpower, Cleave, Overpower, Mortal Strike, Cleave, Execute, Overpower | 1024.9 | 3764.6 | 13 |
| 35 | log | 3 Thornclaw Gatherer, 1 Earthwhisper Tender | Colossus Smash, Cleave, Execute, Pummel, Bladestorm, Mortal Strike x2 | 0.00 | 7350.6 | 12 |
| 35 | ours | 4 Spirit of Hunger, 1 Earthwhisper Tender | Cleave, Execute, Colossus Smash, Execute, Battle Stance, Bladestorm | 754.1 | 4927.4 | 14 |
| 35 | ours | 4 Earthwhisper Tender, 1 Thornclaw Gatherer | Cleave, Overpower, Colossus Smash, Execute, Bladestorm | 0.00 | 6342.3 | 12 |
| 40 | log | 3 Thornclaw Gatherer, 2 Territorial Matriarch | Mortal Strike x3, Cleave, Overpower, Execute | 0.00 | 7708.6 | 12 |
| 40 | ours | 3 Earthwhisper Tender | Cleave, Overpower, Cleave | 0.00 | 10.0k | 12 |
| 40 | ours | 4 Thornclaw Gatherer | Execute x2, Cleave, Overpower | 0.00 | 9461.8 | 11 |
| 45 | log | 3 Territorial Matriarch | Cleave, Execute, Mortal Strike, Cleave, Execute | 0.00 | 4603.4 | 12 |
| 45 | ours | 3 Keen-Eyed Striker, 1 Territorial Matriarch | Execute, Overpower, Sweeping Strikes, Cleave, Execute | 0.00 | 5367.1 | 10 |
| 45 | ours | 4 Thornclaw Gatherer | Overpower, Sweeping Strikes, Cleave, Execute, Overpower | 0.00 | 5272.6 | 11 |
| 50 | log | 2 Territorial Matriarch, 1 Earthwhisper Tender | Sweeping Strikes, Cleave, Heroic Leap, Execute, Pummel, Overpower, Cleave | 0.00 | 2780.8 | 11 |
| 50 | ours | 2 Spirit of Hunger, 1 Keen-Eyed Striker, 1 Territorial Matriarch | Mortal Strike, Cleave, Execute, Heroic Strike | 336.0 | 2739.7 | 11 |
| 50 | ours | 4 Thornclaw Gatherer | Cleave, Mortal Strike, Execute, Cleave | 0.00 | 1636.8 | 6 |
| 55 | log | 4 Territorial Matriarch | Execute, Mortal Strike, Cleave, Execute x2 | 0.00 | 1836.0 | 8 |
| 55 | ours | 3 Spirit of Hunger | Cleave, Execute, Spell Reflection, Defensive Stance, Overpower | 930.6 | 811.4 | 9 |
| 55 | ours | 1 Thornclaw Gatherer, 1 Territorial Matriarch | Bladestorm, Spell Reflection, Cleave | 0.00 | 763.9 | 4 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.7k | 10.8k | 44.9k | 38.4k | - | - | - | - | 8408.4 |
| Reap the Storm | 0 | 0.00 | 848.6 | 634.9 | 11.1k | 8060.1 | 146 | 115.0 | 81.7 | 75.6 | 3231.6 |
| Bladestorm | 2 | 2.00 | 776.5 | 665.3 | 10.6k | 9544.5 | 291 | 295.0 | 39.2 | 34.6 | 1211.5 |
| Perfected Guillotine | 0 | 0.00 | 265.7 | 188.9 | 1055.8 | 333.0 | 12 | 5.00 | 110.1 | 104.4 | 799.6 |
| Slayer's Strike | 0 | 0.00 | 2196.2 | 1466.5 | 0.00 | 0.00 | 17 | 12.0 | 129.2 | 122.2 | 729.7 |
| Venomfang Burst | 0 | 0.00 | 73.6 | 35.0 | 1045.7 | 480.3 | 218 | 105.5 | 5.13 | 4.88 | 604.1 |
| Execute | 9 | 8.00 | 1559.0 | 1363.8 | 1398.8 | 1039.1 | 17 | 14.5 | 174.0 | 165.7 | 554.9 |
| Cleave | 11 | 9.00 | 497.9 | 411.0 | 6004.7 | 5539.9 | 143 | 120.5 | 45.5 | 49.4 | 551.8 |
| Slam | 0 | 0.50 | 820.2 | 607.8 | 800.3 | 566.0 | 14 | 11.5 | 115.8 | 102.1 | 446.8 |
| Spell Reflection | 1 | 0.00 | 0.00 | 0.00 | 309.3 | 0.00 | 1 | 0.00 | 309.3 | - | 309.3 |
| Mortal Strike | 11 | 2.00 | 1832.9 | 1529.8 | 276.0 | 293.9 | 13 | 13.5 | 162.2 | 135.1 | 285.2 |
| Deep Wounds | 0 | 0.00 | 836.1 | 694.7 | 591.1 | 539.8 | 116 | 103.5 | 12.3 | 11.9 | 192.6 |
| Rune of Critical Mass | 0 | 0.00 | 12.2 | 0.00 | 171.1 | 0.00 | 17 | 0.00 | 10.8 | - | 183.4 |
| Auto Attack | 0 | 0.00 | 868.1 | 756.9 | 14.2 | 31.4 | 23 | 21.0 | 38.4 | 37.5 | 94.1 |
| Concussive Slam | 0 | 0.00 | 15.4 | 0.00 | 2070.6 | 1993.3 | 131 | 119.0 | 15.9 | 16.8 | 92.8 |
| Venomfang | 0 | 0.00 | 39.8 | 34.0 | 113.5 | 53.3 | 75 | 41.0 | 2.04 | 2.13 | 65.9 |
| Acidbrood Scourge | 0 | 0.00 | 46.8 | 38.2 | 616.5 | 563.8 | 68 | 66.0 | 9.75 | 9.12 | 61.4 |
| Colossus Smash | 1 | 1.00 | 14.0 | 32.1 | 508.8 | 429.4 | 18 | 16.0 | 29.0 | 28.8 | 61.2 |
| Void Eruption | 0 | 0.00 | 21.1 | 29.4 | 343.2 | 318.3 | 57 | 50.0 | 6.39 | 6.95 | 16.6 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 1.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 1 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 0.00 | 0.00 | 0.61 | 0.00 | 0.00 | 0 | 0.50 | - | 1.23 | -0.61 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 6.12 | 17.6 | 15.8 | 48 | 59.0 | 0.37 | 0.37 | -4.29 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 23.4 | 41.5 | 36.2 | 7 | 10.5 | 5.93 | 5.67 | -18.1 |
| Rend | 0 | 0.00 | 135.8 | 138.8 | 1833.1 | 1862.7 | 242 | 264.5 | 8.14 | 7.57 | -32.5 |
| Heroic Strike | 0 | 0.00 | 880.8 | 940.7 | 847.1 | 833.7 | 8 | 6.00 | 216.0 | 295.7 | -46.5 |
| Overpower | 6 | 7.50 | 954.9 | 1040.4 | 1000.3 | 1045.7 | 12 | 13.5 | 162.9 | 154.5 | -130.9 |
| Dreadnaught | 0 | 0.00 | 0.00 | 203.3 | 4134.5 | 4782.3 | 121 | 161.0 | 34.2 | 31.0 | -851.1 |

Note: no target changes by the auto attack for: Shaman-Restoration

