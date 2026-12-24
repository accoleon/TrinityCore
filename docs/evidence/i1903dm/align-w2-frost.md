# mplus-compare: 87RHznXKB94bpfDg#57 against w2

Command: `mplus-compare align --ref 27263458 --level 24 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dm/w2/bots-events.sqlite.zst --party ab,ad --on 245855 --out /tmp/dm/al/w2-frost`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 300 s of the key, pets with their owner
- source: abilities: seconds 0 to 32, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Spirit of Hunger | log | 34.0 | 0.00 | 32.2 | 32.2 | 41.9k |
| Spirit of Hunger | w2 run 2 ad | 30.9 | 0.00 | 62.0 | 62.0 | 42.1k |
| Spirit of Hunger | w2 run 2 ab | 31.7 | 0.00 | 45.0 | 45.0 | 42.3k |

### first damage after the pull (the first damage of each side from 0 to 300 s of the key)

| spec | side | key s | s after the pull | creature struck | tank had struck it |
|---|---|---|---|---|---|
| DeathKnight-Frost | log | 36.5 | 17.1 | Curious Yearling | yes |
| DeathKnight-Frost | w2 run 2 ad | 21.7 | 10.6 | Thornclaw Gatherer | yes |
| DeathKnight-Frost | w2 run 2 ab | 21.4 | 10.4 | Thornclaw Gatherer | yes |
| Druid-Guardian | log | 19.4 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w2 run 2 ad | 11.1 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w2 run 2 ab | 11.0 | 0.0 | Thornclaw Gatherer | - |
| Rogue-Subtlety | log | 28.8 | 9.3 | Thornclaw Gatherer | yes |
| Rogue-Subtlety | w2 run 2 ad | 17.7 | 6.6 | Thornclaw Gatherer | yes |
| Rogue-Subtlety | w2 run 2 ab | 17.7 | 6.7 | Thornclaw Gatherer | yes |
| Shaman-Restoration | log | 37.2 | 17.8 | Keen-Eyed Striker | yes |
| Shaman-Restoration | w2 run 2 ad | 20.0 | 8.9 | Thornclaw Gatherer | yes |
| Shaman-Restoration | w2 run 2 ab | 19.7 | 8.7 | Thornclaw Gatherer | yes |
| Warrior-Arms | log | 30.6 | 11.1 | Thornclaw Gatherer | yes |
| Warrior-Arms | w2 run 2 ad | 16.4 | 5.3 | Thornclaw Gatherer | no |
| Warrior-Arms | w2 run 2 ab | 16.0 | 5.0 | Thornclaw Gatherer | yes |

### damage in the first 35 s after the first hit on Spirit of Hunger

| member | side | all k | on Spirit of Hunger k |
|---|---|---|---|
| party | log | 289.4k | 41.9k |
| party | w2 run 2 ad | 261.0k | 29.6k |
| party | w2 run 2 ab | 278.7k | 37.1k |
| DeathKnight-Frost | log | 86.3k | 11.7k |
| DeathKnight-Frost | w2 run 2 ad | 77.9k | 9751.3 |
| DeathKnight-Frost | w2 run 2 ab | 76.2k | 8904.0 |
| Druid-Guardian | log | 45.7k | 4152.3 |
| Druid-Guardian | w2 run 2 ad | 59.8k | 5653.4 |
| Druid-Guardian | w2 run 2 ab | 70.5k | 6048.3 |
| Rogue-Subtlety | log | 91.4k | 12.6k |
| Rogue-Subtlety | w2 run 2 ad | 72.0k | 6464.7 |
| Rogue-Subtlety | w2 run 2 ab | 78.6k | 10.9k |
| Shaman-Restoration | log | 5851.1 | 660.5 |
| Shaman-Restoration | w2 run 2 ad | 3662.3 | 439.0 |
| Shaman-Restoration | w2 run 2 ab | 3076.3 | 323.9 |
| Warrior-Arms | log | 60.1k | 12.7k |
| Warrior-Arms | w2 run 2 ad | 47.6k | 7257.0 |
| Warrior-Arms | w2 run 2 ab | 50.3k | 11.0k |

### Spirit of Hunger: its death and casts, seconds after the first hit on it

| side | first hit, key s | died |
|---|---|---|
| log | 34.0 | 32.2 |
| w2 run 2 ad | 30.9 | 62.0 |
| w2 run 2 ab | 31.7 | 45.0 |

### target changes by the auto attack, key seconds

| spec | side | s | changes a min | back to the earlier a min | interrupts | off the swing target | swings turned to it |
|---|---|---|---|---|---|---|---|
| DeathKnight-Frost | log | 0-300 | 3.8 | 0.0 | 10 | 8 | 0 |
| DeathKnight-Frost | w2 run 2 ad | 0-300 | 12.5 | 6.6 | 3 | 3 | 1 |
| Druid-Guardian | log | 0-300 | 4.9 | 1.2 | 8 | 7 | 0 |
| Druid-Guardian | w2 run 2 ad | 0-300 | 13.9 | 6.6 | 2 | 2 | 0 |
| Rogue-Subtlety | log | 0-300 | 2.5 | 0.3 | 8 | 8 | 0 |
| Rogue-Subtlety | w2 run 2 ad | 0-300 | 13.8 | 8.5 | 1 | 1 | 0 |
| Warrior-Arms | log | 0-300 | 5.8 | 1.2 | 8 | 7 | 0 |
| Warrior-Arms | w2 run 2 ad | 0-300 | 10.8 | 5.1 | 3 | 3 | 0 |
| DeathKnight-Frost | log | 0-300 | 3.8 | 0.0 | 10 | 8 | 0 |
| DeathKnight-Frost | w2 run 2 ab | 0-300 | 10.1 | 5.4 | 2 | 2 | 0 |
| Druid-Guardian | log | 0-300 | 4.9 | 1.2 | 8 | 7 | 0 |
| Druid-Guardian | w2 run 2 ab | 0-300 | 8.1 | 2.9 | 2 | 2 | 0 |
| Rogue-Subtlety | log | 0-300 | 2.5 | 0.3 | 8 | 8 | 0 |
| Rogue-Subtlety | w2 run 2 ab | 0-300 | 10.8 | 5.4 | 2 | 2 | 0 |
| Warrior-Arms | log | 0-300 | 5.8 | 1.2 | 8 | 7 | 0 |
| Warrior-Arms | w2 run 2 ab | 0-300 | 8.2 | 3.4 | 1 | 1 | 0 |

### our target changes by the reason of the target row before them

| spec | side | reason | changes |
|---|---|---|---|
| DeathKnight-Frost | w2 run 2 ad | no target row | 10 |
| DeathKnight-Frost | w2 run 2 ad | drop: it switches to X (attack: the controller's focus order N) | 3 |
| DeathKnight-Frost | w2 run 2 ad | drop: X is in reach of the held spot | 1 |
| DeathKnight-Frost | w2 run 2 ad | drop: it cannot be struck now | 1 |
| DeathKnight-Frost | w2 run 2 ad | drop: it is out of the reach of the chained pull's wait point | 1 |
| DeathKnight-Frost | w2 run 2 ad | drop: the controller's focus order N | 1 |
| Druid-Guardian | w2 run 2 ad | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 7 |
| Druid-Guardian | w2 run 2 ad | drop: it died | 4 |
| Druid-Guardian | w2 run 2 ad | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 4 |
| Druid-Guardian | w2 run 2 ad | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 3 |
| Druid-Guardian | w2 run 2 ad | no target row | 1 |
| Rogue-Subtlety | w2 run 2 ad | no target row | 12 |
| Rogue-Subtlety | w2 run 2 ad | drop: it switches to X (attack: the controller's focus order N) | 3 |
| Rogue-Subtlety | w2 run 2 ad | drop: X is in reach of the held spot | 2 |
| Rogue-Subtlety | w2 run 2 ad | drop: it is out of the reach of the chained pull's wait point | 2 |
| Rogue-Subtlety | w2 run 2 ad | drop: it cannot be struck now | 1 |
| Rogue-Subtlety | w2 run 2 ad | drop: the controller's focus order N | 1 |
| Warrior-Arms | w2 run 2 ad | drop: it switches to X (attack: the controller's focus order N) | 4 |
| Warrior-Arms | w2 run 2 ad | drop: X is in reach of the held spot | 3 |
| Warrior-Arms | w2 run 2 ad | drop: it is out of the reach of the chained pull's wait point | 3 |
| Warrior-Arms | w2 run 2 ad | no target row | 3 |
| Warrior-Arms | w2 run 2 ad | drop: it cannot be struck now | 2 |
| DeathKnight-Frost | w2 run 2 ab | drop: it switches to X (attack: the controller's focus order N) | 4 |
| DeathKnight-Frost | w2 run 2 ab | no target row | 4 |
| DeathKnight-Frost | w2 run 2 ab | drop: X is in reach of the held spot | 1 |
| DeathKnight-Frost | w2 run 2 ab | drop: it brings a caster into the stack | 1 |
| DeathKnight-Frost | w2 run 2 ab | drop: it cannot be struck now | 1 |
| DeathKnight-Frost | w2 run 2 ab | drop: it is out of the reach of the chained pull's wait point | 1 |
| DeathKnight-Frost | w2 run 2 ab | drop: the controller's focus order N | 1 |
| Druid-Guardian | w2 run 2 ab | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 5 |
| Druid-Guardian | w2 run 2 ab | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 3 |
| Druid-Guardian | w2 run 2 ab | drop: it died | 1 |
| Druid-Guardian | w2 run 2 ab | drop: it is gone from the map | 1 |
| Druid-Guardian | w2 run 2 ab | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 1 |
| Rogue-Subtlety | w2 run 2 ab | no target row | 7 |
| Rogue-Subtlety | w2 run 2 ab | drop: it switches to X (attack: the controller's focus order N) | 5 |
| Rogue-Subtlety | w2 run 2 ab | drop: X is in reach of the held spot | 2 |
| Rogue-Subtlety | w2 run 2 ab | drop: it is out of the reach of the chained pull's wait point | 1 |
| Rogue-Subtlety | w2 run 2 ab | drop: the controller's focus order N | 1 |
| Warrior-Arms | w2 run 2 ab | no target row | 5 |
| Warrior-Arms | w2 run 2 ab | drop: it switches to X (attack: the controller's focus order N) | 4 |
| Warrior-Arms | w2 run 2 ab | drop: it is out of the reach of the chained pull's wait point | 2 |
| Warrior-Arms | w2 run 2 ab | drop: the controller's focus order N | 1 |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| DeathKnight-Frost | log | 83.6k | 11.7k | 11 | 0.91 | Spirit of Hunger 91%, Earthwhisper Tender 9% |
| DeathKnight-Frost | w2 run 2 ad | 74.4k | 9226.1 | 14 | 0.71 | Spirit of Hunger 71%, Thornclaw Gatherer 14%, Territorial Matriarch 14% |
| DeathKnight-Frost | w2 run 2 ab | 74.2k | 8716.1 | 16 | 0.75 | Spirit of Hunger 75%, Earthwhisper Tender 12%, Territorial Matriarch 6% |
| Druid-Guardian | log | 44.0k | 4152.3 | 11 | 0.82 | Spirit of Hunger 82%, Earthwhisper Tender 18% |
| Druid-Guardian | w2 run 2 ad | 55.8k | 5154.8 | 17 | 0.47 | Spirit of Hunger 47%, Thornclaw Gatherer 18%, Territorial Matriarch 18% |
| Druid-Guardian | w2 run 2 ab | 64.6k | 5658.6 | 15 | 0.33 | Spirit of Hunger 33%, Curious Yearling 20%, Keen-Eyed Striker 20% |
| Rogue-Subtlety | log | 89.0k | 12.6k | 5 | 0.80 | Spirit of Hunger 80%, Earthwhisper Tender 20% |
| Rogue-Subtlety | w2 run 2 ad | 69.2k | 6154.9 | 12 | 0.33 | Spirit of Hunger 33%, Territorial Matriarch 33%, Thornclaw Gatherer 25% |
| Rogue-Subtlety | w2 run 2 ab | 76.8k | 10.7k | 10 | 0.70 | Spirit of Hunger 70%, Territorial Matriarch 20%, Curious Yearling 10% |
| Shaman-Restoration | log | 5612.0 | 660.5 | 1 | 1.00 | Spirit of Hunger 100% |
| Shaman-Restoration | w2 run 2 ad | 3556.5 | 409.6 | 2 | 0.00 | Keen-Eyed Striker 100% |
| Shaman-Restoration | w2 run 2 ab | 2768.7 | 285.0 | 0 | 0.00 |  |
| Warrior-Arms | log | 57.6k | 12.7k | 11 | 0.91 | Spirit of Hunger 91%, Thornclaw Gatherer 9% |
| Warrior-Arms | w2 run 2 ad | 44.2k | 6348.2 | 7 | 0.43 | Spirit of Hunger 43%, Territorial Matriarch 43%, Thornclaw Gatherer 14% |
| Warrior-Arms | w2 run 2 ab | 46.5k | 10.5k | 12 | 0.67 | Spirit of Hunger 67%, Territorial Matriarch 17%, Thornclaw Gatherer 8% |

### DeathKnight-Frost: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours | 4 Thornclaw Gatherer | Empower Rune Weapon, Frostscythe, Howling Blast, Obliterate | 0.00 | 321.2 | 5 |
| -10 | ours | 2 Thornclaw Gatherer, 1 Territorial Matriarch | Howling Blast, Glacial Advance, Howling Blast x2 | 0.00 | 451.2 | 8 |
| -5 | log | 1 Warding Incense | Burn Incense | 0.00 | 0.00 | 0 |
| -5 | ours | 2 Thornclaw Gatherer | Glacial Advance, Howling Blast, Obliterate, Glacial Advance | 0.00 | 641.1 | 10 |
| -5 | ours | 2 Territorial Matriarch | Glacial Advance, Frostscythe, Glacial Advance, Frostscythe | 0.00 | 873.2 | 8 |
| 0 | log | 4 Spirit of Hunger | Potion of Recklessness, Empower Rune Weapon, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Breath of Sindragosa, Frostscythe, Empower Rune Weapon, Exterminate, Frostwyrm's Fury, Exterminate | 1207.3 | 5934.4 | 18 |
| 0 | ours | 2 Thornclaw Gatherer, 1 Spirit of Hunger, 1 Territorial Matriarch | Glacial Advance, Mind Freeze, Frostscythe, Potion of Recklessness, Empower Rune Weapon, Howling Blast, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Breath of Sindragosa, Frostwyrm's Fury | 601.6 | 7471.7 | 17 |
| 0 | ours | 2 Earthwhisper Tender, 2 Spirit of Hunger, 1 Territorial Matriarch | Howling Blast, Potion of Recklessness, Empower Rune Weapon, Glacial Advance, Voracious Heart of Ula'tek, Pillar of Frost, Frostwyrm's Fury, Reaper's Mark, Raise Dead, Frostwyrm's Fury, Frostscythe, Breath of Sindragosa, Empower Rune Weapon, Frostscythe | 427.6 | 8591.3 | 16 |
| 5 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Frostscythe, Exterminate, Howling Blast, Exterminate, Frostscythe, Empower Rune Weapon, Exterminate, Frostscythe, Exterminate, Glacial Advance, Mind Freeze, Frostscythe | 2905.0 | 14.2k | 18 |
| 5 | ours | 5 Spirit of Hunger, 1 Territorial Matriarch | Frostscythe, Frostwyrm's Fury, Frostscythe x2, Howling Blast, Empower Rune Weapon, Frostscythe, Icebound Fortitude, Glacial Advance | 2329.3 | 15.7k | 17 |
| 5 | ours | 5 Spirit of Hunger | Frostscythe x3, Howling Blast, Mind Freeze, Frostscythe, Icebound Fortitude, Glacial Advance | 1853.5 | 16.4k | 17 |
| 10 | log | 2 Spirit of Hunger | Howling Blast, Frostscythe, Glacial Advance, Frostwyrm's Fury, Frostscythe, Howling Blast, Frostscythe, Glacial Advance | 2557.6 | 17.7k | 18 |
| 10 | ours | 4 Spirit of Hunger | Frostscythe, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Frostscythe | 975.9 | 8189.3 | 17 |
| 10 | ours | 5 Spirit of Hunger | Frostscythe, Glacial Advance, Howling Blast, Glacial Advance, Empower Rune Weapon, Frostscythe, Glacial Advance, Frostscythe | 1802.7 | 11.9k | 18 |
| 15 | log | 2 Spirit of Hunger | Anti-Magic Shell, Frostscythe, Glacial Advance, Frostscythe, Howling Blast, Frostscythe, Empower Rune Weapon, Frostscythe | 2093.3 | 13.8k | 13 |
| 15 | ours | 5 Spirit of Hunger | Howling Blast, Frostscythe, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Frostscythe, Mind Freeze | 1876.4 | 10.7k | 18 |
| 15 | ours | 4 Spirit of Hunger | Glacial Advance, Frostscythe x2, Glacial Advance, Frostscythe, Howling Blast | 1758.8 | 12.7k | 13 |
| 20 | log | 2 Spirit of Hunger | Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance | 1454.3 | 9753.4 | 13 |
| 20 | ours | 5 Spirit of Hunger | Empower Rune Weapon, Frostscythe, Howling Blast, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance | 1896.3 | 12.3k | 13 |
| 20 | ours | 4 Spirit of Hunger | Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Mind Freeze, Frostscythe, Howling Blast, Glacial Advance | 1253.4 | 7758.7 | 13 |
| 25 | log | 2 Spirit of Hunger | Frostscythe, Glacial Advance, Howling Blast, Frostscythe, Empower Rune Weapon, Glacial Advance | 1109.1 | 7417.1 | 13 |
| 25 | ours | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Howling Blast, Glacial Advance, Empower Rune Weapon, Frostscythe, Glacial Advance, Howling Blast | 1157.7 | 6753.7 | 13 |
| 25 | ours | 5 Spirit of Hunger | Frostscythe, Glacial Advance, Empower Rune Weapon, Howling Blast, Frostscythe, Glacial Advance, Howling Blast, Glacial Advance | 1175.9 | 5724.5 | 14 |
| 30 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Frostscythe, Mind Freeze, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Howling Blast | 402.5 | 5760.0 | 13 |
| 30 | ours | 4 Spirit of Hunger | Frostscythe, Stoneform, Glacial Advance, Howling Blast, Glacial Advance, Empower Rune Weapon, Frostscythe, Glacial Advance | 914.2 | 7093.6 | 14 |
| 30 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Empower Rune Weapon, Frostscythe, Howling Blast, Glacial Advance, Howling Blast, Stoneform, Frostscythe | 632.1 | 4231.9 | 14 |
| 35 | log | 1 Keen-Eyed Striker | Glacial Advance, Frostscythe, Glacial Advance, Howling Blast, Frostscythe, Glacial Advance | 0.00 | 5825.8 | 12 |
| 35 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Howling Blast, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Empower Rune Weapon, Frostscythe | 724.3 | 3829.2 | 14 |
| 35 | ours | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Glacial Advance, Howling Blast, Frostscythe, Glacial Advance, Howling Blast, Glacial Advance, Empower Rune Weapon | 586.4 | 4119.9 | 14 |
| 40 | log | 3 Keen-Eyed Striker | Howling Blast, Empower Rune Weapon, Frostscythe, Glacial Advance, Howling Blast, Glacial Advance | 0.00 | 4478.2 | 12 |
| 40 | ours | 3 Spirit of Hunger | Howling Blast, Glacial Advance, Howling Blast, Glacial Advance, Howling Blast | 566.8 | 2842.0 | 14 |
| 40 | ours | 3 Spirit of Hunger | Frostscythe, Howling Blast, Glacial Advance, Mind Freeze, Howling Blast, Glacial Advance | 538.2 | 2681.9 | 14 |
| 45 | log | 2 Territorial Matriarch | Frostscythe, Howling Blast, Pillar of Frost, Reaper's Mark, Glacial Advance | 0.00 | 7183.9 | 12 |
| 45 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Frostscythe, Glacial Advance, Howling Blast, Empower Rune Weapon, Pillar of Frost, Reaper's Mark | 958.0 | 9912.1 | 14 |
| 45 | ours | 4 Earthwhisper Tender | Howling Blast, Glacial Advance, Pillar of Frost, Empower Rune Weapon, Frostscythe, Reaper's Mark | 3.68 | 8222.1 | 14 |
| 50 | log | 5 Territorial Matriarch, 1 Earthwhisper Tender | Frostscythe, Empower Rune Weapon, Exterminate x2, Frostscythe, Mind Freeze, Exterminate x2, Howling Blast, Frostscythe, Exterminate | 0.00 | 10.5k | 12 |
| 50 | ours | 4 Spirit of Hunger | Howling Blast, Frostscythe x3 | 1344.2 | 7694.3 | 14 |
| 50 | ours | 2 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Territorial Matriarch | Frostscythe x2, Howling Blast, Frostscythe | 0.00 | 6348.5 | 12 |
| 55 | log | 1 Territorial Matriarch | Exterminate, Frostscythe, Anti-Magic Shell, Glacial Advance, Frostscythe, Glacial Advance, Obliterate | 0.00 | 2935.1 | 8 |
| 55 | ours | 2 Spirit of Hunger | Glacial Advance, Howling Blast, Glacial Advance, Frostscythe, Glacial Advance | 659.5 | 4481.2 | 13 |
| 55 | ours | 2 Thornclaw Gatherer | Glacial Advance, Howling Blast, Frostscythe, Glacial Advance | 0.00 | 5746.2 | 10 |

### DeathKnight-Frost: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 11.7k | 8971.1 | 71.9k | 65.3k | - | - | - | - | 9353.3 |
| Icy Death Torrent | 0 | 0.00 | 1323.4 | 981.1 | 14.4k | 10.6k | 397 | 274.0 | 39.7 | 42.1 | 4204.5 |
| Remorseless Winter | 0 | 0.00 | 658.5 | 451.6 | 8520.7 | 5974.3 | 541 | 375.5 | 17.0 | 17.1 | 2753.2 |
| Frostwyrm's Fury | 2 | 2.00 | 522.2 | 173.3 | 4880.9 | 3469.1 | 32 | 30.0 | 168.8 | 121.4 | 1760.6 |
| Frostscythe | 18 | 16.0 | 712.6 | 680.7 | 9563.2 | 8623.4 | 260 | 206.5 | 39.5 | 45.1 | 971.8 |
| Glacial Advance | 10 | 12.5 | 1056.9 | 913.6 | 12.9k | 12.2k | 387 | 392.5 | 36.0 | 33.4 | 831.3 |
| Breath of Sindragosa | 1 | 1.00 | 1194.3 | 1071.9 | 3347.3 | 2973.9 | 429 | 350.0 | 10.6 | 11.6 | 495.9 |
| Auto Attack | 0 | 0.00 | 1608.3 | 919.0 | 0.00 | 254.1 | 111 | 109.0 | 14.5 | 10.8 | 435.1 |
| Void Eruption | 0 | 0.00 | 58.9 | 18.7 | 689.3 | 379.4 | 96 | 58.0 | 7.79 | 6.86 | 350.1 |
| Hypopyrexia | 0 | 0.00 | 222.4 | 191.5 | 1497.1 | 1280.7 | 391 | 384.0 | 4.40 | 3.83 | 247.4 |
| Exterminate | 6 | 0.00 | 844.5 | 601.8 | 1932.6 | 1951.3 | 56 | 50.0 | 49.6 | 51.1 | 224.0 |
| Rune of Critical Mass | 0 | 0.00 | 15.2 | 0.00 | 197.2 | 0.00 | 14 | 0.00 | 15.2 | - | 212.4 |
| Venomfang Burst | 0 | 0.00 | 29.9 | 17.0 | 387.2 | 244.8 | 87 | 60.5 | 4.79 | 4.33 | 155.3 |
| Empower Rune Weapon | 5 | 4.50 | 360.4 | 339.7 | 1325.5 | 1241.3 | 74 | 56.5 | 22.8 | 28.0 | 104.9 |
| Venomfang | 0 | 0.00 | 0.00 | 35.1 | 69.6 | 17.9 | 35 | 25.5 | 1.99 | 2.08 | 16.6 |
| Devour Morsel | 0 | 0.00 | 113.2 | 182.1 | 202.3 | 126.7 | 16 | 15.0 | 19.7 | 20.6 | 6.74 |
| Gnaw | 0 | 0.00 | 0.02 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.02 | - | 0.02 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pillar of Frost | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Absolute Zero | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.00 | - | 0.00 |
| Anti-Magic Shell | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Raise Dead | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Mind Freeze | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Claw | 0 | 0.00 | 28.4 | 0.00 | 0.00 | 30.5 | 15 | 18.0 | 1.89 | 1.70 | -2.12 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 2.83 | 23.7 | 31.1 | 5 | 6.00 | 5.93 | 5.66 | -4.28 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 1.41 | 8.90 | 14.1 | 24 | 44.0 | 0.37 | 0.35 | -6.64 |
| Wave of Souls | 0 | 0.00 | 122.5 | 62.9 | 812.8 | 927.1 | 32 | 29.0 | 29.2 | 34.1 | -54.7 |
| Reaper's Mark | 1 | 1.00 | 686.8 | 121.8 | 1790.8 | 2415.8 | 19 | 17.0 | 130.4 | 149.3 | -60.1 |
| Rotten Supplies | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 154.7 | 0 | 0.50 | - | 309.5 | -154.7 |
| Acidbrood Scourge | 0 | 0.00 | 10.8 | 19.9 | 143.8 | 338.2 | 17 | 35.0 | 9.10 | 10.2 | -203.4 |
| Frost Fever | 0 | 0.00 | 369.3 | 386.5 | 5046.2 | 5351.9 | 230 | 236.0 | 23.5 | 24.3 | -323.0 |
| Howling Blast | 7 | 9.50 | 1784.5 | 1726.7 | 4168.0 | 5488.2 | 104 | 127.0 | 57.2 | 56.8 | -1262.4 |
| Cryogenic Chamber | 0 | 0.00 | 0.00 | 71.9 | 0.00 | 1273.3 | 0 | 11.5 | - | 117.0 | -1345.2 |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch, 1 Keen-Eyed Striker | Stampeding Roar, Barkskin, Innervate, Thrash, Skull Bash x2, Moonfire, Ironfur, Moonfire | 0.00 | 474.7 | 8 |
| -10 | ours | 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Moonfire, Ironfur x2, Skull Bash | 0.00 | 385.6 | 11 |
| -10 | ours | 1 Earthwhisper Tender | Ironfur, Skull Bash | 0.00 | 431.4 | 11 |
| -5 | log | 2 Territorial Matriarch, 1 Spirit of Hunger | Thrash, Ironfur, Moonfire x2, Growl, Thrash | 0.00 | 576.9 | 13 |
| -5 | ours | 2 Thornclaw Gatherer, 1 Curious Yearling | Thrash, Moonfire, Ironfur, Growl | 0.00 | 681.5 | 13 |
| -5 | ours | 1 Thornclaw Gatherer | Frenzied Regeneration, Ironfur, Thrash | 0.00 | 590.0 | 14 |
| 0 | log | 3 Spirit of Hunger | Ironfur, Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Wild Guardian, Liquid Luster, Thrash, Ironfur, Lunar Beam x2, Thrash, Mangle, Ironfur | 363.1 | 3521.3 | 17 |
| 0 | ours | 2 Keen-Eyed Striker, 1 Thornclaw Gatherer, 1 Spirit of Hunger | Frenzied Regeneration, Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Liquid Luster, Growl, Ironfur, Thrash, Ironfur, Lunar Beam, Mangle, Ironfur | 178.8 | 2278.1 | 17 |
| 0 | ours | 2 Thornclaw Gatherer, 2 Keen-Eyed Striker, 1 Curious Yearling | Ironfur, Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Liquid Luster, Thrash, Ironfur, Lunar Beam, Growl, Moonfire, Ironfur, Thrash, Mangle | 224.4 | 4999.4 | 17 |
| 5 | log | 3 Spirit of Hunger, 2 Earthwhisper Tender | Thrash, Maul, Thrash, Ironfur, Mangle, Ironfur, Thrash, Skull Bash x2, Mangle, Ironfur | 1083.1 | 8222.9 | 18 |
| 5 | ours | 6 Spirit of Hunger | Thrash, Mangle, Ironfur x2, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 1252.7 | 11.1k | 17 |
| 5 | ours | 2 Starvation Effigy, 1 Keen-Eyed Striker, 1 Curious Yearling | Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash | 699.3 | 13.5k | 17 |
| 10 | log | 3 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Maul, Thrash, Ironfur x2, Mangle | 1146.5 | 8972.4 | 18 |
| 10 | ours | 3 Territorial Matriarch, 2 Thornclaw Gatherer, 1 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Skull Bash, Thrash, Ironfur, Mangle | 679.8 | 11.1k | 17 |
| 10 | ours | 3 Spirit of Hunger, 1 Curious Yearling | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Soothe | 701.8 | 9061.4 | 18 |
| 15 | log | 2 Territorial Matriarch | Ironfur, Thrash, Soothe, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur x2 | 630.2 | 6004.4 | 13 |
| 15 | ours | 3 Spirit of Hunger, 1 Curious Yearling, 1 Thornclaw Gatherer | Thrash, Ironfur, Thrash, Ironfur, Soothe, Thrash, Ironfur, Moonfire, Thrash, Ironfur | 858.3 | 9837.5 | 18 |
| 15 | ours | 6 Spirit of Hunger | Thrash, Ironfur, Mangle, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 1548.5 | 10.0k | 13 |
| 20 | log | 3 Territorial Matriarch, 2 Earthwhisper Tender | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Skull Bash x2, Ironfur, Thrash | 334.6 | 5532.1 | 13 |
| 20 | ours | 6 Spirit of Hunger | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash | 972.4 | 6732.2 | 13 |
| 20 | ours | 6 Spirit of Hunger | Thrash, Mangle, Ironfur x2, Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle | 1212.7 | 8539.7 | 13 |
| 25 | log | 3 Territorial Matriarch | Ironfur, Mangle, Thrash, Ironfur, Soothe, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 368.7 | 5072.2 | 13 |
| 25 | ours | 5 Spirit of Hunger, 1 Keen-Eyed Striker | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash | 1036.6 | 7061.8 | 13 |
| 25 | ours | 5 Spirit of Hunger, 1 Earthwhisper Tender | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Skull Bash, Thrash | 953.5 | 10.1k | 14 |
| 30 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Thrash, Ironfur x2, Mangle, Thrash, Ironfur, Mangle, Ironfur | 226.3 | 4267.5 | 13 |
| 30 | ours | 3 Spirit of Hunger, 2 Keen-Eyed Striker, 1 Thornclaw Gatherer | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur x2, Thrash | 674.8 | 6001.9 | 14 |
| 30 | ours | 5 Spirit of Hunger | Mangle, Ironfur x2, Thrash, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur | 708.1 | 8205.5 | 14 |
| 35 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Barkskin, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 0.00 | 4356.3 | 12 |
| 35 | ours | 4 Thornclaw Gatherer | Mangle, Ironfur, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Remove Corruption, Moonfire | 289.5 | 3052.3 | 14 |
| 35 | ours | 4 Territorial Matriarch, 1 Spirit of Hunger | Ironfur, Mangle, Ironfur, Frenzied Regeneration, Thrash, Ironfur, Mangle, Ironfur, Moonfire, Ironfur, Thrash | 722.8 | 5669.8 | 14 |
| 40 | log | 6 Territorial Matriarch | Moonfire, Ironfur, Moonfire, Thrash, Ironfur, Mangle, Ironfur, Lunar Beam x2, Ironfur, Moonfire | 0.00 | 3743.3 | 12 |
| 40 | ours | 2 Thornclaw Gatherer, 1 Keen-Eyed Striker, 1 Starvation Effigy | Frenzied Regeneration, Ironfur, Thrash, Mangle, Moonfire, Ironfur, Lunar Beam | 231.3 | 2140.3 | 14 |
| 40 | ours | 4 Thornclaw Gatherer, 1 Territorial Matriarch | Moonfire, Ironfur, Mangle, Ironfur, Moonfire, Lunar Beam, Remove Corruption, Ironfur, Thrash | 314.5 | 2712.3 | 14 |
| 45 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Moonfire, Ironfur, Moonfire, Thrash | 0.00 | 3633.3 | 12 |
| 45 | ours | 3 Starvation Effigy, 1 Earthwhisper Tender | Ironfur, Thrash, Skull Bash, Mangle, Ironfur, Remove Corruption, Moonfire, Ironfur, Thrash | 189.8 | 3446.4 | 14 |
| 45 | ours | 4 Keen-Eyed Striker | Ironfur, Mangle, Ironfur, Moonfire, Ironfur, Moonfire, Thrash | 0.00 | 2748.3 | 12 |
| 50 | log | 2 Territorial Matriarch | Mangle, Ironfur x2, Moonfire, Ironfur, Frenzied Regeneration, Thrash | 0.00 | 3780.2 | 12 |
| 50 | ours | 2 Starvation Effigy, 1 Spirit of Hunger | Ironfur, Mangle, Moonfire, Ironfur, Moonfire, Frenzied Regeneration | 192.8 | 1911.5 | 14 |
| 50 | ours | 3 Keen-Eyed Striker, 1 Earthwhisper Tender | Frenzied Regeneration, Skull Bash, Ironfur, Thrash, Remove Corruption, Mangle, Ironfur x2, Moonfire | 0.00 | 2733.5 | 12 |
| 55 | log | 3 Territorial Matriarch | Mangle, Ironfur x2, Thrash, Mangle, Ironfur, Moonfire | 0.00 | 1030.1 | 7 |
| 55 | ours | 2 Spirit of Hunger, 2 Thornclaw Gatherer | Thrash, Ironfur, Remove Corruption, Thrash, Ironfur, Mangle, Ironfur, Moonfire | 227.8 | 2661.0 | 13 |
| 55 | ours | 3 Territorial Matriarch | Frenzied Regeneration, Ironfur, Thrash, Mangle, Ironfur, Moonfire, Ironfur | 0.00 | 1244.9 | 8 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 4152.3 | 5406.7 | 39.8k | 54.8k | - | - | - | - | -16.2k |
| Lunar Beam | 2 | 1.00 | 315.9 | 32.5 | 1205.7 | 952.5 | 66 | 43.0 | 23.1 | 22.9 | 536.7 |
| Rune of Critical Mass | 0 | 0.00 | 16.8 | 0.00 | 305.8 | 0.00 | 19 | 0.00 | 17.0 | - | 322.6 |
| Spirit's Wrath | 0 | 0.00 | 331.5 | 0.00 | 1099.8 | 1150.8 | 23 | 15.5 | 62.2 | 74.2 | 280.4 |
| Rampant Thorn | 0 | 0.00 | 150.3 | 113.9 | 1471.2 | 1396.5 | 334 | 351.0 | 4.85 | 4.30 | 111.1 |
| Maul | 2 | 0.00 | 66.6 | 0.00 | 0.00 | 0.00 | 2 | 0.00 | 33.3 | - | 66.6 |
| Void Eruption | 0 | 0.00 | 17.2 | 13.0 | 224.8 | 217.4 | 39 | 48.0 | 6.20 | 4.80 | 11.5 |
| Rune of Lingering | 0 | 0.00 | 3.14 | 0.00 | 19.8 | 11.7 | 58 | 31.0 | 0.39 | 0.38 | 11.2 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.28 | 0.00 | 25.0 | 21.1 | 5 | 3.50 | 6.25 | 6.02 | 10.2 |
| Ironfur | 26 | 26.5 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 4 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Devour Morsel | 0 | 0.00 | 49.4 | 53.8 | 127.3 | 143.5 | 11 | 14.0 | 16.1 | 14.1 | -20.6 |
| Auto Attack | 0 | 0.00 | 238.2 | 273.0 | 152.6 | 143.0 | 24 | 24.5 | 16.3 | 17.0 | -25.2 |
| Acidbrood Scourge | 0 | 0.00 | 14.1 | 22.1 | 200.6 | 268.8 | 30 | 44.0 | 7.15 | 6.61 | -76.2 |
| Starsurge | 0 | 0.00 | 0.00 | 42.9 | 271.4 | 434.6 | 8 | 9.00 | 33.9 | 53.1 | -206.1 |
| Vicious Brambles | 0 | 0.00 | 209.0 | 356.4 | 482.4 | 1351.3 | 79 | 89.0 | 8.75 | 19.2 | -1016.3 |
| Boundless Moonlight | 0 | 0.00 | 0.00 | 70.0 | 0.00 | 1009.8 | 0 | 27.5 | - | 39.3 | -1079.8 |
| Moonfire | 0 | 1.00 | 463.3 | 500.2 | 5051.6 | 7047.1 | 325 | 402.0 | 17.0 | 18.8 | -2032.4 |
| Fury of Elune | 0 | 0.00 | 0.00 | 212.4 | 0.00 | 2741.3 | 0 | 292.0 | - | 10.1 | -2953.7 |
| Mangle | 12 | 14.0 | 455.8 | 1433.4 | 2156.5 | 5569.0 | 36 | 56.0 | 72.6 | 125.0 | -4390.0 |
| Thrash | 18 | 17.5 | 1814.8 | 2283.2 | 27.0k | 32.3k | 516 | 548.5 | 55.9 | 63.1 | -5771.3 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 1 Thornclaw Gatherer | Gather Berries, Stealth, Shadowstrike | 0.00 | 72.1 | 1 |
| -10 | ours | 3 Thornclaw Gatherer | Backstab x2, Shuriken Storm | 0.00 | 269.2 | 5 |
| -10 | ours | 1 Thornclaw Gatherer, 1 Curious Yearling | Shuriken Storm x2 | 0.00 | 288.0 | 8 |
| -5 | log | 1 Earthwhisper Tender | Backstab | 0.00 | 88.1 | 6 |
| -5 | ours | 5 Thornclaw Gatherer | Black Powder x2, Backstab x3 | 0.00 | 749.3 | 7 |
| -5 | ours | 2 Curious Yearling | Shuriken Storm x2, Kick | 0.00 | 421.4 | 8 |
| 0 | log | 1 Earthwhisper Tender, 1 Spirit of Hunger | Backstab x2, Potion of Recklessness | 60.7 | 305.2 | 16 |
| 0 | ours | 2 Thornclaw Gatherer, 1 Spirit of Hunger, 1 Territorial Matriarch | Backstab, Coup de Grace, Shuriken Storm, Potion of Recklessness, Stoneform, Shuriken Storm, Feint | 10.8 | 1040.8 | 15 |
| 0 | ours | 1 Curious Yearling, 1 Territorial Matriarch | Shuriken Storm x2, Potion of Recklessness, Feint | 4.18 | 529.1 | 15 |
| 5 | log | 2 Spirit of Hunger | Shuriken Storm x2, Goremaw's Bite, Shadow Blades, Shadow Dance, Voracious Heart of Ula'tek, Secret Technique x2, Shuriken Storm x2 | 2218.9 | 16.3k | 18 |
| 5 | ours | 2 Spirit of Hunger, 1 Territorial Matriarch | Backstab, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Secret Technique, Crimson Vial | 1625.3 | 14.6k | 16 |
| 5 | ours | 4 Spirit of Hunger | Backstab, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Secret Technique, Crimson Vial, Shuriken Storm | 3899.6 | 16.8k | 17 |
| 10 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Coup de Grace, Cloak of Shadows | 3519.6 | 17.5k | 18 |
| 10 | ours | 2 Territorial Matriarch, 1 Earthwhisper Tender, 1 Spirit of Hunger | Shuriken Storm, Feint, Black Powder, Shuriken Storm, Black Powder, Shuriken Storm | 470.6 | 13.4k | 17 |
| 10 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Coup de Grace, Stoneform, Shuriken Storm, Feint, Black Powder, Shiv | 2193.2 | 10.8k | 18 |
| 15 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Shadow Dance, Black Powder, Kick, Shuriken Storm x2, Black Powder, Shuriken Storm x2 | 2543.7 | 16.1k | 13 |
| 15 | ours | 3 Spirit of Hunger, 2 Territorial Matriarch | Shadow Dance, Black Powder, Shiv, Tricks of the Trade, Black Powder, Shuriken Storm, Coup de Grace | 1359.4 | 14.7k | 16 |
| 15 | ours | 5 Spirit of Hunger | Shadow Dance, Black Powder, Tricks of the Trade, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 2206.6 | 21.0k | 13 |
| 20 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Secret Technique x2, Black Powder, Shuriken Storm x2 | 2948.5 | 18.9k | 13 |
| 20 | ours | 4 Spirit of Hunger | Shuriken Storm, Black Powder, Shuriken Storm, Secret Technique | 2063.0 | 12.9k | 13 |
| 20 | ours | 5 Spirit of Hunger | Shuriken Storm, Black Powder, Shuriken Storm, Secret Technique, Shuriken Storm | 1352.3 | 10.7k | 13 |
| 25 | log | 1 Spirit of Hunger | Black Powder x2, Shuriken Storm x2, Coup de Grace, Black Powder | 1163.9 | 6163.9 | 13 |
| 25 | ours | 4 Spirit of Hunger, 1 Thornclaw Gatherer | Shuriken Storm, Feint, Evasion, Black Powder x2, Shuriken Storm, Black Powder | 556.4 | 5276.7 | 13 |
| 25 | ours | 5 Spirit of Hunger | Coup de Grace, Black Powder, Shuriken Storm, Black Powder x2 | 981.0 | 5121.7 | 14 |
| 30 | log |  | Shuriken Storm x2, Black Powder x2, Shuriken Storm x2, Black Powder | 164.9 | 3472.6 | 14 |
| 30 | ours | 3 Spirit of Hunger, 2 Thornclaw Gatherer | Black Powder, Shuriken Storm, Black Powder x2, Shuriken Storm, Feint | 379.3 | 3663.1 | 14 |
| 30 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Feint, Evasion, Black Powder x2, Shuriken Storm x2 | 235.4 | 2850.5 | 14 |
| 35 | log | 1 Territorial Matriarch | Black Powder, Feint, Shuriken Storm x2, Shadow Dance, Secret Technique x2, Shuriken Storm x2, Black Powder | 0.00 | 9448.7 | 12 |
| 35 | ours | 4 Spirit of Hunger | Shuriken Storm x2, Shadow Dance, Secret Technique, Kick, Shuriken Storm | 707.7 | 5498.8 | 14 |
| 35 | ours | 3 Thornclaw Gatherer, 1 Spirit of Hunger | Kick, Shuriken Storm, Shadow Dance, Concentrated Silvermoon Health Potion, Feint, Secret Technique, Shuriken Storm, Coup de Grace | 724.4 | 7835.8 | 14 |
| 40 | log | 1 Earthwhisper Tender | Black Powder, Shuriken Storm x2, Black Powder x2, Kick, Shuriken Storm x2 | 0.00 | 5492.4 | 12 |
| 40 | ours | 5 Spirit of Hunger | Black Powder x2, Shuriken Storm, Black Powder, Coup de Grace | 438.8 | 3955.7 | 14 |
| 40 | ours | 4 Spirit of Hunger | Black Powder, Crimson Vial, Shuriken Storm, Black Powder, Shuriken Storm | 333.2 | 2935.6 | 14 |
| 45 | log | 1 Territorial Matriarch | Coup de Grace, Black Powder, Shuriken Storm x2, Black Powder x2 | 0.00 | 4597.0 | 12 |
| 45 | ours | 5 Spirit of Hunger | Shuriken Storm, Black Powder, Tricks of the Trade, Black Powder, Shuriken Storm x2 | 374.7 | 2894.3 | 14 |
| 45 | ours | 4 Earthwhisper Tender, 1 Thornclaw Gatherer | Black Powder, Tricks of the Trade, Black Powder, Shuriken Storm, Black Powder, Shuriken Storm | 0.00 | 3314.7 | 12 |
| 50 | log | 2 Territorial Matriarch | Shuriken Storm x2, Goremaw's Bite, Shadow Dance, Secret Technique x2 | 0.00 | 4866.4 | 12 |
| 50 | ours | 4 Spirit of Hunger | Shuriken Storm, Goremaw's Bite, Shadow Dance, Secret Technique, Shuriken Storm | 1160.6 | 5072.8 | 14 |
| 50 | ours | 2 Earthwhisper Tender, 1 Thornclaw Gatherer, 1 Territorial Matriarch | Shuriken Storm, Goremaw's Bite, Shadow Dance, Secret Technique, Shuriken Storm | 0.00 | 6502.1 | 12 |
| 55 | log | 1 Territorial Matriarch | Shuriken Storm x2, Feint, Black Powder x2, Shuriken Storm x2, Coup de Grace | 0.00 | 3998.7 | 8 |
| 55 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Black Powder, Shuriken Storm, Black Powder, Shuriken Storm | 777.5 | 5505.3 | 13 |
| 55 | ours | 5 Thornclaw Gatherer | Black Powder x2, Shuriken Storm, Coup de Grace, Shuriken Storm | 0.00 | 4618.5 | 10 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.6k | 8440.9 | 76.4k | 64.5k | - | - | - | - | 16.1k |
| Secret Technique | 4 | 2.00 | 1761.7 | 1449.2 | 12.8k | 8620.5 | 93 | 87.0 | 156.3 | 115.7 | 4461.8 |
| Shadow Blades | 1 | 1.00 | 1347.4 | 922.2 | 9267.1 | 6709.1 | 698 | 480.0 | 15.2 | 15.9 | 2983.1 |
| Black Powder | 10 | 9.00 | 720.6 | 645.2 | 10.9k | 8807.3 | 139 | 122.5 | 83.4 | 77.2 | 2138.2 |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1032.0 | 783.4 | 7696.3 | 5926.3 | 31 | 29.0 | 281.6 | 231.4 | 2018.6 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 436.9 | 228.9 | 4892.2 | 3492.1 | 139 | 120.0 | 38.3 | 31.0 | 1608.1 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2993.1 | 1066.2 | 4204.3 | 4929.2 | 39 | 703.0 | 184.5 | 8.53 | 1202.0 |
| Nimble Flurry | 0 | 0.00 | 0.00 | 205.0 | 9291.6 | 8158.5 | 804 | 989.5 | 11.6 | 8.45 | 928.1 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 461.7 | 359.9 | 7404.1 | 6662.4 | 86 | 87.5 | 91.5 | 80.3 | 843.6 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1216.5 | 715.8 | 0.00 | 112.9 | 12 | 12.0 | 101.4 | 69.1 | 387.9 |
| Rune of Critical Mass | 0 | 0.00 | 7.70 | 0.00 | 196.9 | 0.00 | 13 | 0.00 | 15.7 | - | 204.6 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 488.4 | 426.0 | 0.00 | 0.00 | 2 | 1.50 | 244.2 | 284.0 | 62.4 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 8.48 | 59.3 | 28.2 | 11 | 6.50 | 5.93 | 5.65 | 28.5 |
| Backstab | 2 | 1.50 | 25.0 | 25.2 | 25.5 | 5.63 | 2 | 1.50 | 25.2 | 20.5 | 19.7 |
| Instant Poison | 0 | 0.00 | 45.0 | 36.9 | 129.5 | 123.4 | 186 | 177.5 | 0.94 | 0.90 | 14.2 |
| Rune of Lingering | 0 | 0.00 | 2.96 | 4.24 | 24.0 | 11.8 | 73 | 45.5 | 0.37 | 0.35 | 10.9 |
| Acidbrood Scourge | 0 | 0.00 | 22.6 | 17.1 | 353.6 | 355.0 | 46 | 48.5 | 8.18 | 7.67 | 4.04 |
| Unseen Blade | 0 | 0.00 | 368.8 | 0.00 | 0.00 | 365.8 | 8 | 7.00 | 46.1 | 52.3 | 3.04 |
| Goremaw's Bite | 1 | 1.00 | 201.2 | 110.6 | 372.6 | 462.5 | 28 | 37.0 | 20.5 | 15.5 | 0.71 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Cloak of Shadows | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Kick | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shiv | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 4.80 | 0 | 1.00 | - | 4.80 | -4.80 |
| Breath of Corruption | 0 | 0.00 | 38.4 | 28.1 | 0.00 | 37.8 | 1 | 2.50 | 38.4 | 26.4 | -27.6 |
| Devour Morsel | 0 | 0.00 | 144.1 | 99.7 | 89.1 | 164.0 | 13 | 13.0 | 17.9 | 20.3 | -30.5 |
| Void Eruption | 0 | 0.00 | 9.95 | 16.1 | 184.5 | 229.2 | 31 | 45.5 | 6.27 | 5.39 | -50.8 |
| Shuriken Storm | 22 | 11.0 | 288.8 | 233.8 | 3445.6 | 3616.0 | 161 | 147.0 | 23.2 | 26.2 | -115.4 |
| Auto Attack | 0 | 0.00 | 472.2 | 388.6 | 3.41 | 240.4 | 105 | 122.0 | 4.53 | 5.16 | -153.4 |
| Lashe Macabre | 0 | 0.00 | 43.6 | 154.6 | 493.6 | 586.5 | 9 | 10.5 | 59.7 | 70.6 | -203.8 |
| Lingering Shadow | 0 | 0.00 | 485.6 | 515.8 | 4644.3 | 4887.7 | 359 | 353.5 | 14.3 | 15.3 | -273.6 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  | Wind Rush Totem, Riptide | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Earthwhisper Tender | Wind Shear, Flame Shock, Riptide, Unleash Life | 0.00 | 51.1 | 2 |
| -10 | ours |  | Riptide | 0.00 | 14.2 | 1 |
| -5 | log |  | Healing Wave, Unleash Life, Nature's Swiftness, Chain Heal | 0.00 | 0.00 | 0 |
| -5 | ours |  | Chain Heal, Riptide | 0.00 | 16.0 | 1 |
| -5 | ours |  | Healing Wave, Healing Surge, Riptide | 0.00 | 0.00 | 0 |
| 0 | log |  | Riptide, Surging Totem, Heroism, Stormstream Totem, Chain Heal, Liquid Luster, Healing Wave, Healing Stream Totem, Chain Heal | 16.8 | 346.8 | 12 |
| 0 | ours | 2 Keen-Eyed Striker | Flame Shock, Nature's Swiftness, Lightning Bolt, Heroism, Soulcoiler Ritual Vessel | 0.00 | 102.9 | 3 |
| 0 | ours |  | Nature's Swiftness, Healing Surge, Healing Wave, Heroism, Stoneform, Chain Heal, Riptide, Liquid Luster, Soulcoiler Ritual Vessel | 0.00 | 0.00 | 0 |
| 5 | log | 1 Spirit of Hunger | Healing Wave, Riptide, Chain Lightning, Healing Stream Totem, Chain Heal | 145.5 | 1030.1 | 17 |
| 5 | ours |  | Liquid Luster, Chain Heal, Riptide, Surging Totem, Stormstream Totem | 0.00 | 302.4 | 11 |
| 5 | ours |  | Surging Totem, Chain Heal, Stormstream Totem | 0.00 | 193.4 | 7 |
| 10 | log |  | Chain Heal, Healing Tide Totem, Healing Wave, Riptide | 71.8 | 813.3 | 14 |
| 10 | ours |  | Spirit Link Totem, Riptide, Healing Tide Totem, Healing Stream Totem, Chain Heal | 49.6 | 915.3 | 17 |
| 10 | ours |  | Spirit Link Totem, Riptide, Healing Tide Totem, Healing Stream Totem, Chain Heal | 18.2 | 535.0 | 13 |
| 15 | log |  | Chain Heal x2 | 55.1 | 761.0 | 12 |
| 15 | ours |  | Unleash Life | 53.8 | 454.0 | 12 |
| 15 | ours | 2 Spirit of Hunger | Riptide, Stormstream Totem, Chain Lightning x2 | 118.7 | 763.9 | 13 |
| 20 | log | 1 Spirit of Hunger | Chain Lightning, Totemic Projection, Chain Heal | 165.5 | 599.6 | 11 |
| 20 | ours | 3 Spirit of Hunger | Chain Lightning, Healing Stream Totem, Flame Shock, Chain Lightning, Riptide | 163.9 | 810.1 | 12 |
| 20 | ours |  | Healing Stream Totem, Riptide, Unleash Life | 91.5 | 550.1 | 12 |
| 25 | log |  | Riptide, Healing Wave, Surging Totem, Healing Wave | 100.5 | 987.9 | 12 |
| 25 | ours |  | Riptide, Wind Shear, Chain Heal | 67.3 | 465.9 | 12 |
| 25 | ours |  | Totemic Projection, Riptide, Healing Surge | 56.6 | 263.6 | 8 |
| 30 | log |  | Healing Wave, Riptide, Unleash Life, Chain Heal, Riptide, Healing Stream Totem, Chain Heal | 105.2 | 652.0 | 12 |
| 30 | ours |  | Chain Heal, Riptide, Totemic Projection, Chain Heal, Surging Totem, Chain Heal | 104.3 | 172.7 | 7 |
| 30 | ours |  | Healing Wave, Chain Heal | 38.9 | 446.3 | 12 |
| 35 | log |  | Totemic Projection, Riptide, Chain Heal | 0.00 | 678.6 | 12 |
| 35 | ours |  | Healing Wave, Healing Surge, Riptide, Healing Stream Totem, Stoneform, Healing Wave | 27.0 | 336.4 | 10 |
| 35 | ours |  | Surging Totem, Riptide | 103.8 | 428.4 | 13 |
| 40 | log | 2 Thornclaw Gatherer | Chain Lightning x2 | 0.00 | 1156.7 | 12 |
| 40 | ours |  | Unleash Life, Healing Wave, Riptide, Spiritwalker's Grace | 77.8 | 329.3 | 11 |
| 40 | ours |  | Healing Stream Totem, Spiritwalker's Grace, Healing Wave, Healing Surge, Chain Heal | 58.2 | 492.5 | 12 |
| 45 | log | 2 Thornclaw Gatherer | Chain Lightning x2, Riptide | 0.00 | 599.4 | 11 |
| 45 | ours |  | Astral Shift, Healing Wave, Healing Surge | 0.00 | 290.0 | 9 |
| 45 | ours |  | Chain Heal, Healing Wave, Riptide | 0.00 | 320.3 | 11 |
| 50 | log | 1 Territorial Matriarch | Chain Lightning, Riptide, Surging Totem, Healing Wave, Capacitor Totem | 0.00 | 609.7 | 10 |
| 50 | ours |  | Healing Wave | 15.0 | 291.0 | 9 |
| 50 | ours |  | Riptide, Healing Stream Totem | 0.00 | 370.5 | 9 |
| 55 | log |  | Healing Stream Totem, Chain Heal, Healing Wave, Riptide, Unleash Life | 0.00 | 215.2 | 5 |
| 55 | ours |  | Chain Heal, Healing Stream Totem, Riptide, Surging Totem | 59.8 | 308.6 | 10 |
| 55 | ours |  | Riptide | 0.00 | 328.7 | 7 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 660.5 | 347.3 | 4951.6 | 2815.3 | - | - | - | - | 2449.5 |
| Acid Rain | 0 | 0.00 | 421.0 | 172.9 | 4658.3 | 2411.1 | 207 | 108.0 | 24.5 | 23.9 | 2495.2 |
| Chain Lightning | 2 | 2.00 | 238.8 | 144.7 | 293.3 | 320.2 | 6 | 6.00 | 88.7 | 77.5 | 67.2 |
| Auto Attack | 0 | 0.00 | 0.70 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.70 | - | 0.70 |
| Riptide | 5 | 5.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 7 | 4.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 1 | 1.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Tide Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Wave | 6 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Lightning Bolt | 0 | 0.50 | 0.00 | 0.00 | 0.00 | 32.3 | 0 | 0.50 | - | 64.6 | -32.3 |
| Flame Shock | 0 | 1.00 | 0.00 | 29.7 | 0.00 | 51.7 | 0 | 13.5 | - | 6.03 | -81.4 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours | 5 Thornclaw Gatherer | Cleave, Execute, Heroic Strike, Mortal Strike, Cleave | 0.00 | 1140.8 | 4 |
| -10 | ours | 4 Thornclaw Gatherer | Cleave, Overpower, Mortal Strike, Execute | 0.00 | 1279.0 | 5 |
| -5 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Overpower, Cleave, Mortal Strike, Pummel | 0.00 | 712.5 | 5 |
| -5 | ours | 3 Thornclaw Gatherer | Defensive Stance, Overpower, Mortal Strike, Overpower | 0.00 | 349.5 | 4 |
| -5 | ours | 4 Earthwhisper Tender | Cleave, Execute, Overpower, Cleave | 0.00 | 3284.6 | 8 |
| 0 | log | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Overpower, Cleave, Battle Stance, Execute, Overpower, Cleave, Potion of Recklessness | 358.7 | 2905.0 | 17 |
| 0 | ours |  |  | 7.33 | 125.7 | 16 |
| 0 | ours | 2 Territorial Matriarch, 1 Thornclaw Gatherer, 1 Keen-Eyed Striker | Execute, Overpower, Cleave, Mortal Strike, Potion of Recklessness, Avatar, Colossus Smash | 210.1 | 2895.6 | 16 |
| 5 | log | 3 Spirit of Hunger | Avatar, Colossus Smash, Execute, Cleave, Bladestorm, Mortal Strike x2 | 2003.5 | 7828.2 | 18 |
| 5 | ours | 3 Spirit of Hunger | Cleave, Potion of Recklessness, Avatar, Colossus Smash, Pummel, Execute, Bladestorm | 911.4 | 5272.9 | 17 |
| 5 | ours | 3 Spirit of Hunger | Cleave, Execute x2, Bladestorm, Defensive Stance | 1733.2 | 7776.1 | 17 |
| 10 | log | 5 Spirit of Hunger | Mortal Strike, Spell Reflection, Mortal Strike, Cleave, Execute, Overpower, Cleave, Overpower | 2893.4 | 11.7k | 18 |
| 10 | ours | 3 Territorial Matriarch, 1 Thornclaw Gatherer | Shadowmeld, Battle Stance, Execute, Cleave, Overpower x2 | 237.2 | 9690.4 | 16 |
| 10 | ours | 4 Spirit of Hunger | Shadowmeld, Cleave, Battle Stance, Execute, Overpower, Cleave, Sweeping Strikes | 2353.5 | 8325.5 | 18 |
| 15 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Cleave, Pummel, Mortal Strike, Sweeping Strikes, Cleave, Execute | 2056.9 | 5457.1 | 13 |
| 15 | ours | 6 Spirit of Hunger, 1 Territorial Matriarch | Cleave, Execute x2, Cleave, Overpower, Mortal Strike, Cleave | 2054.9 | 8640.5 | 18 |
| 15 | ours | 6 Spirit of Hunger | Pummel, Execute, Cleave, Mortal Strike, Slam, Cleave, Slam | 1695.0 | 4169.2 | 13 |
| 20 | log | 4 Spirit of Hunger | Overpower, Cleave, Execute, Bladestorm, Mortal Strike x2 | 2241.3 | 7441.7 | 13 |
| 20 | ours | 5 Spirit of Hunger | Sweeping Strikes, Slam, Mortal Strike, Cleave, Execute, Bladestorm | 1005.7 | 3533.8 | 13 |
| 20 | ours | 6 Spirit of Hunger | Overpower, Cleave, Execute, Overpower, Cleave, Bladestorm | 1997.2 | 6675.5 | 13 |
| 25 | log | 6 Spirit of Hunger | Mortal Strike x3, Cleave, Execute, Overpower, Cleave, Execute | 2264.2 | 7349.5 | 13 |
| 25 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Execute, Cleave, Overpower | 1776.3 | 7187.2 | 13 |
| 25 | ours | 2 Spirit of Hunger | Cleave, Mortal Strike | 1619.2 | 4557.3 | 13 |
| 30 | log | 2 Spirit of Hunger, 2 Thornclaw Gatherer | Mortal Strike, Die by the Sword, Cleave, Execute, Overpower, Cleave, Execute | 877.6 | 4694.9 | 14 |
| 30 | ours | 4 Spirit of Hunger, 2 Thornclaw Gatherer | Overpower, Cleave, Execute, Pummel, Mortal Strike, Overpower, Cleave | 1264.0 | 5873.2 | 14 |
| 30 | ours | 4 Spirit of Hunger, 3 Territorial Matriarch | Execute, Cleave, Execute, Overpower, Cleave, Colossus Smash, Execute | 1391.9 | 4926.4 | 14 |
| 35 | log | 3 Thornclaw Gatherer, 1 Earthwhisper Tender | Colossus Smash, Cleave, Execute, Pummel, Bladestorm, Mortal Strike x2 | 0.00 | 7350.6 | 12 |
| 35 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Overpower, Mortal Strike, Defensive Stance, Rallying Cry, Spell Reflection, Colossus Smash, Cleave, Execute, Battle Stance | 762.3 | 3886.5 | 14 |
| 35 | ours | 3 Spirit of Hunger | Rallying Cry, Defensive Stance, Spell Reflection, Cleave, Overpower, Cleave, Battle Stance | 1072.8 | 2226.0 | 14 |
| 40 | log | 3 Thornclaw Gatherer, 2 Territorial Matriarch | Mortal Strike x3, Cleave, Overpower, Execute | 0.00 | 7708.6 | 12 |
| 40 | ours | 2 Spirit of Hunger | Bladestorm, Cleave, Defensive Stance | 140.1 | 3466.6 | 14 |
| 40 | ours | 3 Spirit of Hunger | Cleave, Execute, Defensive Stance, Bladestorm | 700.5 | 2454.1 | 14 |
| 45 | log | 3 Territorial Matriarch | Cleave, Execute, Mortal Strike, Cleave, Execute | 0.00 | 4603.4 | 12 |
| 45 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Execute, Cleave, Overpower x2 | 490.1 | 3530.3 | 14 |
| 45 | ours | 1 Territorial Matriarch | Battle Stance, Sweeping Strikes, Execute | 0.00 | 1534.6 | 12 |
| 50 | log | 2 Territorial Matriarch, 1 Earthwhisper Tender | Sweeping Strikes, Cleave, Heroic Leap, Execute, Pummel, Overpower, Cleave | 0.00 | 2780.8 | 11 |
| 50 | ours | 4 Spirit of Hunger | Execute, Cleave, Pummel, Sweeping Strikes, Battle Stance, Execute, Impending Victory | 725.6 | 2239.6 | 14 |
| 50 | ours | 2 Earthwhisper Tender, 2 Thornclaw Gatherer, 1 Territorial Matriarch | Cleave, Overpower, Defensive Stance, Overpower, Cleave, Concentrated Silvermoon Health Potion, Execute | 0.00 | 3993.6 | 12 |
| 55 | log | 4 Territorial Matriarch | Execute, Mortal Strike, Cleave, Execute x2 | 0.00 | 1836.0 | 8 |
| 55 | ours | 2 Spirit of Hunger, 1 Territorial Matriarch | Cleave, Execute, Bladestorm | 504.9 | 3094.0 | 13 |
| 55 | ours | 4 Thornclaw Gatherer | Mortal Strike, Cleave, Overpower, Spell Reflection, Overpower | 0.00 | 2074.1 | 10 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.7k | 8425.2 | 44.9k | 36.9k | - | - | - | - | 12.3k |
| Reap the Storm | 0 | 0.00 | 848.6 | 626.1 | 11.1k | 8492.5 | 146 | 107.0 | 81.7 | 85.2 | 2808.0 |
| Bladestorm | 2 | 2.00 | 776.5 | 647.5 | 10.6k | 9180.6 | 291 | 288.0 | 39.2 | 34.1 | 1593.2 |
| Slayer's Strike | 0 | 0.00 | 2196.2 | 1028.6 | 0.00 | 182.7 | 17 | 11.0 | 129.2 | 110.1 | 984.9 |
| Perfected Guillotine | 0 | 0.00 | 265.7 | 221.7 | 1055.8 | 156.8 | 12 | 3.50 | 110.1 | 108.1 | 943.0 |
| Dreadnaught | 0 | 0.00 | 0.00 | 134.3 | 4134.5 | 3143.4 | 121 | 104.5 | 34.2 | 31.4 | 856.8 |
| Cleave | 11 | 9.00 | 497.9 | 345.9 | 6004.7 | 5353.4 | 143 | 122.0 | 45.5 | 46.7 | 803.3 |
| Overpower | 6 | 4.50 | 954.9 | 315.5 | 1000.3 | 837.3 | 12 | 9.00 | 162.9 | 128.1 | 802.5 |
| Mortal Strike | 11 | 2.50 | 1832.9 | 1203.8 | 276.0 | 352.6 | 13 | 13.0 | 162.2 | 119.7 | 552.4 |
| Venomfang Burst | 0 | 0.00 | 73.6 | 39.1 | 1045.7 | 542.7 | 218 | 122.5 | 5.13 | 4.75 | 537.5 |
| Execute | 9 | 7.50 | 1559.0 | 1092.9 | 1398.8 | 1329.7 | 17 | 14.0 | 174.0 | 173.0 | 535.2 |
| Slam | 0 | 1.50 | 820.2 | 487.0 | 800.3 | 602.7 | 14 | 12.0 | 115.8 | 90.8 | 530.9 |
| Spell Reflection | 1 | 0.00 | 0.00 | 0.00 | 309.3 | 0.00 | 1 | 0.00 | 309.3 | - | 309.3 |
| Acidbrood Scourge | 0 | 0.00 | 46.8 | 16.3 | 616.5 | 354.2 | 68 | 38.5 | 9.75 | 9.62 | 292.8 |
| Rend | 0 | 0.00 | 135.8 | 113.7 | 1833.1 | 1605.5 | 242 | 244.0 | 8.14 | 7.05 | 249.8 |
| Deep Wounds | 0 | 0.00 | 836.1 | 510.0 | 591.1 | 676.8 | 116 | 123.5 | 12.3 | 9.61 | 240.4 |
| Rune of Critical Mass | 0 | 0.00 | 12.2 | 0.00 | 171.1 | 0.00 | 17 | 0.00 | 10.8 | - | 183.4 |
| Concussive Slam | 0 | 0.00 | 15.4 | 16.6 | 2070.6 | 1912.2 | 131 | 126.0 | 15.9 | 15.3 | 157.2 |
| Colossus Smash | 1 | 1.00 | 14.0 | 13.5 | 508.8 | 373.7 | 18 | 15.5 | 29.0 | 25.0 | 135.5 |
| Auto Attack | 0 | 0.00 | 868.1 | 726.5 | 14.2 | 96.3 | 23 | 23.0 | 38.4 | 35.8 | 59.6 |
| Venomfang | 0 | 0.00 | 39.8 | 26.2 | 113.5 | 67.7 | 75 | 48.0 | 2.04 | 1.95 | 59.4 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 8.48 | 41.5 | 27.8 | 7 | 6.50 | 5.93 | 5.59 | 5.20 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 2.12 | 17.6 | 14.5 | 48 | 47.0 | 0.37 | 0.35 | 0.95 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pummel | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 0.00 | 0.00 | 1.29 | 0.00 | 0.00 | 0 | 0.50 | - | 2.58 | -1.29 |
| Heroic Strike | 0 | 0.00 | 880.8 | 794.1 | 847.1 | 981.1 | 8 | 7.50 | 216.0 | 236.7 | -47.2 |
| Void Eruption | 0 | 0.00 | 21.1 | 54.0 | 343.2 | 636.2 | 57 | 98.5 | 6.39 | 7.01 | -325.8 |

Note: no target changes by the auto attack for: Shaman-Restoration

