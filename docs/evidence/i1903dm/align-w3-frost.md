# mplus-compare: 87RHznXKB94bpfDg#57 against w3

Command: `mplus-compare align --ref 27263458 --level 24 --ours /home/accoleon/wowmidnight-runtime/evidence/i1903dm/w3/bots-events.sqlite.zst --party ab,ad --on 245855 --out /tmp/dm/al/w3-frost`

## One stretch of the key, member beside member on one clock

- source: second 0 = the first hit on Spirit of Hunger (245855); damage and casts of the party from 0 to 300 s of the key, pets with their owner
- source: abilities: seconds 0 to 32, when the logged Spirit of Hunger took its last hit; damage in thousands

### life of the watched creatures

| creature | side | key s | first hit | last hit | lived | damage k |
|---|---|---|---|---|---|---|
| Spirit of Hunger | log | 34.0 | 0.00 | 32.2 | 32.2 | 41.9k |
| Spirit of Hunger | w3 run 2 ad | 30.8 | 0.00 | 50.7 | 50.7 | 42.3k |
| Spirit of Hunger | w3 run 2 ab | 35.5 | 0.00 | 48.9 | 48.9 | 42.2k |

### first damage after the pull (the first damage of each side from 0 to 300 s of the key)

| spec | side | key s | s after the pull | creature struck | tank had struck it |
|---|---|---|---|---|---|
| DeathKnight-Frost | log | 36.5 | 17.1 | Curious Yearling | yes |
| DeathKnight-Frost | w3 run 2 ad | 21.2 | 10.2 | Thornclaw Gatherer | yes |
| DeathKnight-Frost | w3 run 2 ab | 20.5 | 9.4 | Thornclaw Gatherer | yes |
| Druid-Guardian | log | 19.4 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w3 run 2 ad | 11.0 | 0.0 | Thornclaw Gatherer | - |
| Druid-Guardian | w3 run 2 ab | 11.1 | 0.0 | Thornclaw Gatherer | - |
| Rogue-Subtlety | log | 28.8 | 9.3 | Thornclaw Gatherer | yes |
| Rogue-Subtlety | w3 run 2 ad | 17.6 | 6.6 | Thornclaw Gatherer | yes |
| Rogue-Subtlety | w3 run 2 ab | 19.4 | 8.2 | Thornclaw Gatherer | yes |
| Shaman-Restoration | log | 37.2 | 17.8 | Keen-Eyed Striker | yes |
| Shaman-Restoration | w3 run 2 ad | 17.9 | 6.9 | Thornclaw Gatherer | yes |
| Shaman-Restoration | w3 run 2 ab | 30.2 | 19.1 | Curious Yearling | yes |
| Warrior-Arms | log | 30.6 | 11.1 | Thornclaw Gatherer | yes |
| Warrior-Arms | w3 run 2 ad | 16.1 | 5.1 | Thornclaw Gatherer | no |
| Warrior-Arms | w3 run 2 ab | 16.4 | 5.3 | Thornclaw Gatherer | yes |

### damage in the first 35 s after the first hit on Spirit of Hunger

| member | side | all k | on Spirit of Hunger k |
|---|---|---|---|
| party | log | 289.4k | 41.9k |
| party | w3 run 2 ad | 258.3k | 31.6k |
| party | w3 run 2 ab | 250.9k | 34.7k |
| DeathKnight-Frost | log | 86.3k | 11.7k |
| DeathKnight-Frost | w3 run 2 ad | 80.5k | 9981.9 |
| DeathKnight-Frost | w3 run 2 ab | 82.4k | 10.7k |
| Druid-Guardian | log | 45.7k | 4152.3 |
| Druid-Guardian | w3 run 2 ad | 53.2k | 5045.2 |
| Druid-Guardian | w3 run 2 ab | 52.8k | 4588.1 |
| Rogue-Subtlety | log | 91.4k | 12.6k |
| Rogue-Subtlety | w3 run 2 ad | 67.5k | 7393.7 |
| Rogue-Subtlety | w3 run 2 ab | 72.1k | 10.8k |
| Shaman-Restoration | log | 5851.1 | 660.5 |
| Shaman-Restoration | w3 run 2 ad | 3447.9 | 433.8 |
| Shaman-Restoration | w3 run 2 ab | 2933.3 | 390.3 |
| Warrior-Arms | log | 60.1k | 12.7k |
| Warrior-Arms | w3 run 2 ad | 53.5k | 8732.9 |
| Warrior-Arms | w3 run 2 ab | 40.7k | 8256.9 |

### Spirit of Hunger: its death and casts, seconds after the first hit on it

| side | first hit, key s | died |
|---|---|---|
| log | 34.0 | 32.2 |
| w3 run 2 ad | 30.8 | 50.7 |
| w3 run 2 ab | 35.5 | 48.9 |

### target changes by the auto attack, key seconds

| spec | side | s | changes a min | back to the earlier a min | interrupts | off the swing target | swings turned to it |
|---|---|---|---|---|---|---|---|
| DeathKnight-Frost | log | 0-300 | 3.8 | 0.0 | 10 | 8 | 0 |
| DeathKnight-Frost | w3 run 2 ad | 0-300 | 11.0 | 4.7 | 2 | 2 | 0 |
| Druid-Guardian | log | 0-300 | 4.9 | 1.2 | 8 | 7 | 0 |
| Druid-Guardian | w3 run 2 ad | 0-300 | 11.1 | 4.4 | 3 | 3 | 0 |
| Rogue-Subtlety | log | 0-300 | 2.5 | 0.3 | 8 | 8 | 0 |
| Rogue-Subtlety | w3 run 2 ad | 0-300 | 15.3 | 9.3 | 2 | 2 | 1 |
| Warrior-Arms | log | 0-300 | 5.8 | 1.2 | 8 | 7 | 0 |
| Warrior-Arms | w3 run 2 ad | 0-300 | 6.7 | 2.0 | 2 | 2 | 0 |
| DeathKnight-Frost | log | 0-300 | 3.8 | 0.0 | 10 | 8 | 0 |
| DeathKnight-Frost | w3 run 2 ab | 0-300 | 11.0 | 6.5 | 3 | 3 | 0 |
| Druid-Guardian | log | 0-300 | 4.9 | 1.2 | 8 | 7 | 0 |
| Druid-Guardian | w3 run 2 ab | 0-300 | 10.2 | 4.8 | 2 | 2 | 0 |
| Rogue-Subtlety | log | 0-300 | 2.5 | 0.3 | 8 | 8 | 0 |
| Rogue-Subtlety | w3 run 2 ab | 0-300 | 11.0 | 7.1 | 2 | 2 | 0 |
| Warrior-Arms | log | 0-300 | 5.8 | 1.2 | 8 | 7 | 0 |
| Warrior-Arms | w3 run 2 ab | 0-300 | 10.0 | 6.2 | 1 | 1 | 0 |

### our target changes by the reason of the target row before them

| spec | side | reason | changes |
|---|---|---|---|
| DeathKnight-Frost | w3 run 2 ad | no target row | 5 |
| DeathKnight-Frost | w3 run 2 ad | drop: X is in reach of the held spot | 4 |
| DeathKnight-Frost | w3 run 2 ad | drop: it switches to X (attack: the controller's focus order N) | 3 |
| DeathKnight-Frost | w3 run 2 ad | drop: it cannot be struck now | 1 |
| DeathKnight-Frost | w3 run 2 ad | drop: the controller's focus order N | 1 |
| Druid-Guardian | w3 run 2 ad | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 9 |
| Druid-Guardian | w3 run 2 ad | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 4 |
| Druid-Guardian | w3 run 2 ad | drop: it died | 2 |
| Rogue-Subtlety | w3 run 2 ad | no target row | 12 |
| Rogue-Subtlety | w3 run 2 ad | drop: it switches to X (attack: the controller's focus order N) | 4 |
| Rogue-Subtlety | w3 run 2 ad | drop: it is out of the reach of the chained pull's wait point | 2 |
| Rogue-Subtlety | w3 run 2 ad | drop: X is in reach of the held spot | 1 |
| Rogue-Subtlety | w3 run 2 ad | drop: it cannot be struck now | 1 |
| Rogue-Subtlety | w3 run 2 ad | drop: it died | 1 |
| Rogue-Subtlety | w3 run 2 ad | drop: it stands outside the stack on the tank | 1 |
| Rogue-Subtlety | w3 run 2 ad | drop: the controller's focus order N | 1 |
| Warrior-Arms | w3 run 2 ad | no target row | 5 |
| Warrior-Arms | w3 run 2 ad | drop: it switches to X (attack: the controller's focus order N) | 3 |
| Warrior-Arms | w3 run 2 ad | drop: it is out of the reach of the chained pull's wait point | 1 |
| Warrior-Arms | w3 run 2 ad | drop: the controller's focus order N | 1 |
| DeathKnight-Frost | w3 run 2 ab | no target row | 10 |
| DeathKnight-Frost | w3 run 2 ab | drop: it switches to X (attack: the controller's focus order N) | 3 |
| DeathKnight-Frost | w3 run 2 ab | drop: it is out of the reach of the chained pull's wait point | 2 |
| DeathKnight-Frost | w3 run 2 ab | drop: X has far more health left | 1 |
| DeathKnight-Frost | w3 run 2 ab | drop: it died | 1 |
| Druid-Guardian | w3 run 2 ab | drop: it switches to X (attack: it is in melee reach at the gather's stand, over a target out of reach) | 5 |
| Druid-Guardian | w3 run 2 ab | drop: it switches to X (attack: it summons kill-first creatures, at the gather's stand) | 4 |
| Druid-Guardian | w3 run 2 ab | drop: it died | 2 |
| Druid-Guardian | w3 run 2 ab | drop: it left the assist's reach | 1 |
| Druid-Guardian | w3 run 2 ab | drop: it switches to X (attack: it is a kill-first creature beside its summoner, at the gather's stand) | 1 |
| Druid-Guardian | w3 run 2 ab | drop: it switches to X (attack: it is hitting the party healer X, over the current target slipping) | 1 |
| Druid-Guardian | w3 run 2 ab | no target row | 1 |
| Rogue-Subtlety | w3 run 2 ab | no target row | 6 |
| Rogue-Subtlety | w3 run 2 ab | drop: it switches to X (attack: the controller's focus order N) | 4 |
| Rogue-Subtlety | w3 run 2 ab | drop: it died | 2 |
| Rogue-Subtlety | w3 run 2 ab | drop: X has far more health left | 1 |
| Rogue-Subtlety | w3 run 2 ab | drop: X is in reach of the held spot | 1 |
| Rogue-Subtlety | w3 run 2 ab | drop: it cannot be struck now | 1 |
| Rogue-Subtlety | w3 run 2 ab | drop: it is out of the reach of the chained pull's wait point | 1 |
| Rogue-Subtlety | w3 run 2 ab | drop: the controller's focus order N | 1 |
| Warrior-Arms | w3 run 2 ab | no target row | 7 |
| Warrior-Arms | w3 run 2 ab | drop: it switches to X (attack: the controller's focus order N) | 3 |
| Warrior-Arms | w3 run 2 ab | drop: it died | 2 |
| Warrior-Arms | w3 run 2 ab | drop: it brings a caster into the stack | 1 |
| Warrior-Arms | w3 run 2 ab | drop: it cannot be struck now | 1 |
| Warrior-Arms | w3 run 2 ab | drop: it is out of the reach of the chained pull's wait point | 1 |
| Warrior-Arms | w3 run 2 ab | drop: the controller's focus order N | 1 |

### members: damage until Spirit of Hunger is dead in the log, aims of seconds 0 to 15

| spec | side | damage k | on Spirit of Hunger k | casts aimed | on Spirit of Hunger | aimed at |
|---|---|---|---|---|---|---|
| DeathKnight-Frost | log | 83.6k | 11.7k | 11 | 0.91 | Spirit of Hunger 91%, Earthwhisper Tender 9% |
| DeathKnight-Frost | w3 run 2 ad | 73.2k | 9079.8 | 15 | 0.80 | Spirit of Hunger 80%, Starvation Effigy 13%, Thornclaw Gatherer 7% |
| DeathKnight-Frost | w3 run 2 ab | 77.9k | 10.1k | 14 | 0.86 | Spirit of Hunger 86%, Territorial Matriarch 14% |
| Druid-Guardian | log | 44.0k | 4152.3 | 11 | 0.82 | Spirit of Hunger 82%, Earthwhisper Tender 18% |
| Druid-Guardian | w3 run 2 ad | 49.2k | 4538.3 | 15 | 0.20 | Curious Yearling 27%, Thornclaw Gatherer 20%, Keen-Eyed Striker 20% |
| Druid-Guardian | w3 run 2 ab | 50.6k | 4271.5 | 16 | 0.38 | Spirit of Hunger 38%, Starvation Effigy 38%, Keen-Eyed Striker 12% |
| Rogue-Subtlety | log | 89.0k | 12.6k | 5 | 0.80 | Spirit of Hunger 80%, Earthwhisper Tender 20% |
| Rogue-Subtlety | w3 run 2 ad | 65.6k | 7205.2 | 10 | 0.70 | Spirit of Hunger 70%, Thornclaw Gatherer 20%, Starvation Effigy 10% |
| Rogue-Subtlety | w3 run 2 ab | 64.7k | 9757.6 | 11 | 0.91 | Spirit of Hunger 91%, Earthwhisper Tender 9% |
| Shaman-Restoration | log | 5612.0 | 660.5 | 1 | 1.00 | Spirit of Hunger 100% |
| Shaman-Restoration | w3 run 2 ad | 3437.8 | 423.8 | 1 | 0.00 | Keen-Eyed Striker 100% |
| Shaman-Restoration | w3 run 2 ab | 2893.4 | 390.3 | 0 | 0.00 |  |
| Warrior-Arms | log | 57.6k | 12.7k | 11 | 0.91 | Spirit of Hunger 91%, Thornclaw Gatherer 9% |
| Warrior-Arms | w3 run 2 ad | 50.8k | 7943.3 | 11 | 0.55 | Spirit of Hunger 55%, Territorial Matriarch 27%, Thornclaw Gatherer 9% |
| Warrior-Arms | w3 run 2 ab | 37.8k | 7604.0 | 11 | 0.55 | Spirit of Hunger 55%, Earthwhisper Tender 18%, Territorial Matriarch 18% |

### DeathKnight-Frost: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours | 3 Thornclaw Gatherer | Empower Rune Weapon, Frostscythe, Howling Blast | 0.00 | 214.4 | 4 |
| -10 | ours | 1 Territorial Matriarch | Glacial Advance, Howling Blast, Glacial Advance | 0.00 | 512.1 | 7 |
| -5 | log | 1 Warding Incense | Burn Incense | 0.00 | 0.00 | 0 |
| -5 | ours | 2 Keen-Eyed Striker | Howling Blast, Glacial Advance, Howling Blast | 0.00 | 521.9 | 10 |
| -5 | ours | 3 Thornclaw Gatherer, 1 Territorial Matriarch | Frostscythe, Howling Blast, Empower Rune Weapon, Glacial Advance, Frostscythe, Glacial Advance | 0.00 | 2032.3 | 10 |
| 0 | log | 4 Spirit of Hunger | Potion of Recklessness, Empower Rune Weapon, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Breath of Sindragosa, Frostscythe, Empower Rune Weapon, Exterminate, Frostwyrm's Fury, Exterminate | 1207.3 | 5934.4 | 18 |
| 0 | ours | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Glacial Advance, Frostscythe, Mind Freeze, Howling Blast, Potion of Recklessness, Empower Rune Weapon, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Breath of Sindragosa | 351.3 | 3700.4 | 16 |
| 0 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Mind Freeze, Glacial Advance, Howling Blast, Potion of Recklessness, Empower Rune Weapon, Voracious Heart of Ula'tek, Pillar of Frost, Reaper's Mark, Raise Dead, Breath of Sindragosa, Empower Rune Weapon, Frostwyrm's Fury | 1043.7 | 9613.5 | 16 |
| 5 | log | 4 Spirit of Hunger, 1 Earthwhisper Tender | Frostscythe, Exterminate, Howling Blast, Exterminate, Frostscythe, Empower Rune Weapon, Exterminate, Frostscythe, Exterminate, Glacial Advance, Mind Freeze, Frostscythe | 2905.0 | 14.2k | 18 |
| 5 | ours | 6 Spirit of Hunger | Frostwyrm's Fury, Frostscythe, Frostwyrm's Fury, Frostscythe x2, Howling Blast, Empower Rune Weapon, Frostscythe, Glacial Advance | 2735.4 | 19.0k | 17 |
| 5 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Frostscythe, Frostwyrm's Fury, Frostscythe x2, Howling Blast, Glacial Advance, Icebound Fortitude, Frostscythe | 2320.9 | 16.5k | 17 |
| 10 | log | 2 Spirit of Hunger | Howling Blast, Frostscythe, Glacial Advance, Frostwyrm's Fury, Frostscythe, Howling Blast, Frostscythe, Glacial Advance | 2557.6 | 17.7k | 18 |
| 10 | ours | 3 Spirit of Hunger, 2 Starvation Effigy | Frostscythe, Glacial Advance, Frostscythe, Glacial Advance, Howling Blast, Frost Strike, Empower Rune Weapon | 1139.1 | 9881.0 | 17 |
| 10 | ours | 5 Spirit of Hunger | Howling Blast, Glacial Advance, Frostscythe, Howling Blast, Frostscythe x2, Glacial Advance | 1896.9 | 12.7k | 17 |
| 15 | log | 2 Spirit of Hunger | Anti-Magic Shell, Frostscythe, Glacial Advance, Frostscythe, Howling Blast, Frostscythe, Empower Rune Weapon, Frostscythe | 2093.3 | 13.8k | 13 |
| 15 | ours | 4 Spirit of Hunger, 1 Starvation Effigy | Frostscythe, Howling Blast, Frostscythe, Glacial Advance, Frostscythe, Glacial Advance, Howling Blast | 1539.8 | 10.2k | 16 |
| 15 | ours | 4 Spirit of Hunger | Howling Blast, Glacial Advance, Frostscythe, Glacial Advance, Empower Rune Weapon, Frostscythe, Glacial Advance | 1971.3 | 12.0k | 14 |
| 20 | log | 2 Spirit of Hunger | Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance | 1454.3 | 9753.4 | 13 |
| 20 | ours | 5 Spirit of Hunger | Glacial Advance, Empower Rune Weapon, Frostscythe, Howling Blast, Frostscythe, Glacial Advance, Frostscythe | 1519.7 | 9274.2 | 13 |
| 20 | ours | 5 Spirit of Hunger, 1 Territorial Matriarch | Frostscythe x2, Mind Freeze, Howling Blast, Glacial Advance, Howling Blast, Glacial Advance, Empower Rune Weapon, Frostscythe | 1318.2 | 7004.8 | 13 |
| 25 | log | 2 Spirit of Hunger | Frostscythe, Glacial Advance, Howling Blast, Frostscythe, Empower Rune Weapon, Glacial Advance | 1109.1 | 7417.1 | 13 |
| 25 | ours | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Glacial Advance, Howling Blast, Stoneform, Frostscythe, Glacial Advance, Frostscythe, Howling Blast | 1108.6 | 8612.7 | 13 |
| 25 | ours | 3 Spirit of Hunger | Glacial Advance, Howling Blast, Frostscythe, Glacial Advance, Frostscythe | 983.6 | 7270.5 | 13 |
| 30 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Frostscythe, Mind Freeze, Glacial Advance, Frostscythe, Howling Blast, Glacial Advance, Howling Blast | 402.5 | 5760.0 | 13 |
| 30 | ours | 4 Spirit of Hunger | Glacial Advance, Howling Blast, Glacial Advance, Empower Rune Weapon, Frostscythe, Howling Blast, Glacial Advance | 1588.0 | 9881.3 | 14 |
| 30 | ours | 3 Spirit of Hunger | Frostscythe, Howling Blast, Glacial Advance, Frostscythe, Glacial Advance x2 | 1124.0 | 6688.1 | 14 |
| 35 | log | 1 Keen-Eyed Striker | Glacial Advance, Frostscythe, Glacial Advance, Howling Blast, Frostscythe, Glacial Advance | 0.00 | 5825.8 | 12 |
| 35 | ours | 5 Spirit of Hunger | Frostscythe, Howling Blast, Glacial Advance, Howling Blast, Glacial Advance, Empower Rune Weapon, Frostscythe | 924.1 | 6432.4 | 14 |
| 35 | ours | 2 Spirit of Hunger, 2 Thornclaw Gatherer, 1 Territorial Matriarch | Frostscythe, Mind Freeze, Glacial Advance, Howling Blast, Empower Rune Weapon, Glacial Advance, Frostscythe, Howling Blast | 648.8 | 5864.3 | 14 |
| 40 | log | 3 Keen-Eyed Striker | Howling Blast, Empower Rune Weapon, Frostscythe, Glacial Advance, Howling Blast, Glacial Advance | 0.00 | 4478.2 | 12 |
| 40 | ours | 2 Thornclaw Gatherer, 2 Spirit of Hunger | Death Strike, Frostscythe, Mind Freeze, Howling Blast, Glacial Advance x2, Frostscythe | 603.9 | 4099.2 | 14 |
| 40 | ours | 2 Spirit of Hunger | Glacial Advance, Howling Blast, Frostscythe, Glacial Advance | 453.2 | 3483.3 | 14 |
| 45 | log | 2 Territorial Matriarch | Frostscythe, Howling Blast, Pillar of Frost, Reaper's Mark, Glacial Advance | 0.00 | 7183.9 | 12 |
| 45 | ours | 3 Spirit of Hunger | Howling Blast, Frostscythe, Pillar of Frost, Howling Blast | 1181.1 | 11.1k | 14 |
| 45 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Stoneform, Frostscythe, Glacial Advance, Frostscythe, Pillar of Frost, Howling Blast | 1023.1 | 11.1k | 14 |
| 50 | log | 5 Territorial Matriarch, 1 Earthwhisper Tender | Frostscythe, Empower Rune Weapon, Exterminate x2, Frostscythe, Mind Freeze, Exterminate x2, Howling Blast, Frostscythe, Exterminate | 0.00 | 10.5k | 12 |
| 50 | ours | 2 Earthwhisper Tender, 1 Spirit of Hunger | Glacial Advance, Empower Rune Weapon, Frostscythe, Howling Blast, Glacial Advance | 91.3 | 4027.9 | 14 |
| 50 | ours | 4 Earthwhisper Tender | Glacial Advance, Empower Rune Weapon, Frostscythe, Glacial Advance, Reaper's Mark, Frostscythe | 0.00 | 5799.7 | 12 |
| 55 | log | 1 Territorial Matriarch | Exterminate, Frostscythe, Anti-Magic Shell, Glacial Advance, Frostscythe, Glacial Advance, Obliterate | 0.00 | 2935.1 | 8 |
| 55 | ours | 3 Thornclaw Gatherer, 1 Territorial Matriarch | Reaper's Mark, Frostscythe, Glacial Advance, Frostscythe x2 | 0.00 | 6431.5 | 10 |
| 55 | ours | 2 Thornclaw Gatherer | Howling Blast, Glacial Advance, Frostscythe | 0.00 | 7652.4 | 12 |

### DeathKnight-Frost: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 11.7k | 9576.8 | 71.9k | 66.0k | - | - | - | - | 8071.9 |
| Icy Death Torrent | 0 | 0.00 | 1323.4 | 509.3 | 14.4k | 5614.8 | 397 | 131.0 | 39.7 | 46.7 | 9626.1 |
| Glacial Advance | 10 | 12.0 | 1056.9 | 914.1 | 12.9k | 11.0k | 387 | 349.5 | 36.0 | 34.1 | 2007.1 |
| Auto Attack | 0 | 0.00 | 1608.3 | 656.0 | 0.00 | 220.1 | 111 | 88.5 | 14.5 | 9.90 | 732.2 |
| Frostscythe | 18 | 15.0 | 712.6 | 692.4 | 9563.2 | 9193.5 | 260 | 203.5 | 39.5 | 48.6 | 390.0 |
| Venomfang Burst | 0 | 0.00 | 29.9 | 4.24 | 387.2 | 58.1 | 87 | 14.0 | 4.79 | 4.46 | 354.7 |
| Frostwyrm's Fury | 2 | 2.00 | 522.2 | 390.7 | 4880.9 | 4742.8 | 32 | 32.0 | 168.8 | 160.4 | 269.6 |
| Hypopyrexia | 0 | 0.00 | 222.4 | 166.7 | 1497.1 | 1304.5 | 391 | 369.0 | 4.40 | 3.99 | 248.3 |
| Rune of Critical Mass | 0 | 0.00 | 15.2 | 0.00 | 197.2 | 0.00 | 14 | 0.00 | 15.2 | - | 212.4 |
| Void Eruption | 0 | 0.00 | 58.9 | 41.3 | 689.3 | 526.0 | 96 | 79.5 | 7.79 | 7.14 | 181.0 |
| Breath of Sindragosa | 1 | 1.00 | 1194.3 | 1241.9 | 3347.3 | 3136.2 | 429 | 365.0 | 10.6 | 12.0 | 163.6 |
| Devour Morsel | 0 | 0.00 | 113.2 | 89.4 | 202.3 | 78.8 | 16 | 10.5 | 19.7 | 16.0 | 147.3 |
| Wave of Souls | 0 | 0.00 | 122.5 | 35.2 | 812.8 | 770.6 | 32 | 24.0 | 29.2 | 33.6 | 129.6 |
| Empower Rune Weapon | 5 | 4.50 | 360.4 | 353.6 | 1325.5 | 1269.9 | 74 | 58.0 | 22.8 | 28.0 | 62.4 |
| Venomfang | 0 | 0.00 | 0.00 | 5.42 | 69.6 | 14.5 | 35 | 11.0 | 1.99 | 1.81 | 49.7 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 0.00 | 23.7 | 25.4 | 5 | 4.50 | 5.93 | 5.65 | 4.21 |
| Gnaw | 0 | 0.00 | 0.02 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.02 | - | 0.02 |
| Raise Dead | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Mind Freeze | 2 | 1.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Pillar of Frost | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Absolute Zero | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.00 | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Anti-Magic Shell | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Claw | 0 | 0.00 | 28.4 | 0.00 | 0.00 | 31.2 | 15 | 18.5 | 1.89 | 1.68 | -2.76 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 0.00 | 8.90 | 12.9 | 24 | 36.5 | 0.37 | 0.35 | -3.99 |
| Frost Strike Off-Hand | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 15.0 | 0 | 0.50 | - | 30.0 | -15.0 |
| Frost Strike | 0 | 0.50 | 0.00 | 0.00 | 0.00 | 29.5 | 0 | 0.50 | - | 58.9 | -29.5 |
| Reaper's Mark | 1 | 1.00 | 686.8 | 642.8 | 1790.8 | 1897.1 | 19 | 17.0 | 130.4 | 149.4 | -62.3 |
| Remorseless Winter | 0 | 0.00 | 658.5 | 640.1 | 8520.7 | 8619.8 | 541 | 496.5 | 17.0 | 18.7 | -80.8 |
| Acidbrood Scourge | 0 | 0.00 | 10.8 | 19.2 | 143.8 | 274.8 | 17 | 34.5 | 9.10 | 8.52 | -139.4 |
| Rotten Supplies | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 309.5 | 0 | 1.00 | - | 309.5 | -309.5 |
| Exterminate | 6 | 0.00 | 844.5 | 575.8 | 1932.6 | 2640.6 | 56 | 52.5 | 49.6 | 61.3 | -439.3 |
| Frost Fever | 0 | 0.00 | 369.3 | 468.7 | 5046.2 | 5902.6 | 230 | 248.5 | 23.5 | 25.6 | -955.9 |
| Howling Blast | 7 | 9.00 | 1784.5 | 1963.9 | 4168.0 | 5812.8 | 104 | 125.5 | 57.2 | 62.0 | -1824.2 |
| Cryogenic Chamber | 0 | 0.00 | 0.00 | 166.0 | 0.00 | 2477.6 | 0 | 14.5 | - | 182.3 | -2643.6 |

### Druid-Guardian: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 2 Earthwhisper Tender, 1 Territorial Matriarch, 1 Keen-Eyed Striker | Stampeding Roar, Barkskin, Innervate, Thrash, Skull Bash x2, Moonfire, Ironfur, Moonfire | 0.00 | 474.7 | 8 |
| -10 | ours | 1 Thornclaw Gatherer | Moonfire, Ironfur | 0.00 | 457.3 | 11 |
| -10 | ours | 2 Thornclaw Gatherer, 2 Curious Yearling, 1 Earthwhisper Tender | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Swipe, Skull Bash | 0.00 | 1093.5 | 11 |
| -5 | log | 2 Territorial Matriarch, 1 Spirit of Hunger | Thrash, Ironfur, Moonfire x2, Growl, Thrash | 0.00 | 576.9 | 13 |
| -5 | ours | 2 Thornclaw Gatherer | Ironfur, Thrash, Moonfire, Ironfur x2 | 0.00 | 1038.3 | 13 |
| -5 | ours | 3 Curious Yearling, 1 Keen-Eyed Striker | Swipe, Ironfur x2, Swipe, Growl, Thrash, Ironfur | 0.00 | 1978.4 | 17 |
| 0 | log | 3 Spirit of Hunger | Ironfur, Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Wild Guardian, Liquid Luster, Thrash, Ironfur, Lunar Beam x2, Thrash, Mangle, Ironfur | 363.1 | 3521.3 | 17 |
| 0 | ours | 2 Keen-Eyed Striker, 1 Curious Yearling, 1 Thornclaw Gatherer | Moonfire, Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Liquid Luster, Thrash, Ironfur, Lunar Beam, Thrash, Ironfur | 299.0 | 4741.2 | 17 |
| 0 | ours | 2 Spirit of Hunger, 1 Keen-Eyed Striker, 1 Curious Yearling | Moonfire, Ironfur, Incarnation: Guardian of Ursoc, Voracious Heart of Ula'tek, Liquid Luster, Thrash, Ironfur, Lunar Beam, Mangle, Ironfur | 234.8 | 2889.4 | 17 |
| 5 | log | 3 Spirit of Hunger, 2 Earthwhisper Tender | Thrash, Maul, Thrash, Ironfur, Mangle, Ironfur, Thrash, Skull Bash x2, Mangle, Ironfur | 1083.1 | 8222.9 | 18 |
| 5 | ours | 3 Spirit of Hunger, 1 Thornclaw Gatherer, 1 Earthwhisper Tender | Mangle, Ironfur, Frenzied Regeneration, Thrash, Skull Bash, Mangle, Ironfur, Thrash, Ironfur, Mangle | 593.1 | 7313.8 | 17 |
| 5 | ours | 3 Spirit of Hunger, 2 Starvation Effigy, 1 Keen-Eyed Striker | Thrash, Ironfur, Mangle, Thrash, Ironfur, Mangle, Thrash, Ironfur, Mangle, Ironfur | 779.4 | 10.6k | 18 |
| 10 | log | 3 Spirit of Hunger | Thrash, Ironfur, Mangle, Ironfur, Thrash, Maul, Thrash, Ironfur x2, Mangle | 1146.5 | 8972.4 | 18 |
| 10 | ours | 2 Curious Yearling, 1 Keen-Eyed Striker, 1 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur | 792.3 | 9596.7 | 17 |
| 10 | ours | 4 Starvation Effigy, 1 Earthwhisper Tender, 1 Spirit of Hunger | Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle | 723.0 | 10.6k | 18 |
| 15 | log | 2 Territorial Matriarch | Ironfur, Thrash, Soothe, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur x2 | 630.2 | 6004.4 | 13 |
| 15 | ours | 5 Spirit of Hunger | Mangle, Soothe, Ironfur, Thrash, Mangle, Ironfur, Thrash, Moonfire, Ironfur | 768.2 | 5516.9 | 15 |
| 15 | ours | 4 Spirit of Hunger | Ironfur, Soothe, Thrash, Mangle, Ironfur, Thrash, Ironfur, Thrash | 700.4 | 5619.4 | 13 |
| 20 | log | 3 Territorial Matriarch, 2 Earthwhisper Tender | Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Skull Bash x2, Ironfur, Thrash | 334.6 | 5532.1 | 13 |
| 20 | ours | 6 Spirit of Hunger | Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle | 1024.2 | 7646.3 | 13 |
| 20 | ours | 5 Spirit of Hunger, 1 Thornclaw Gatherer | Mangle, Ironfur x2, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Ironfur x2, Thrash | 854.6 | 8186.9 | 13 |
| 25 | log | 3 Territorial Matriarch | Ironfur, Mangle, Thrash, Ironfur, Soothe, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 368.7 | 5072.2 | 13 |
| 25 | ours | 5 Spirit of Hunger | Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle, Skull Bash, Ironfur x2, Thrash | 785.7 | 6296.0 | 13 |
| 25 | ours | 5 Spirit of Hunger, 1 Earthwhisper Tender | Mangle, Ironfur, Thrash, Ironfur, Mangle, Thrash, Skull Bash, Ironfur, Mangle, Ironfur | 644.6 | 4933.1 | 13 |
| 30 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Thrash, Ironfur x2, Mangle, Thrash, Ironfur, Mangle, Ironfur | 226.3 | 4267.5 | 13 |
| 30 | ours | 5 Spirit of Hunger, 1 Keen-Eyed Striker | Mangle, Ironfur, Thrash, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle | 782.6 | 7069.9 | 13 |
| 30 | ours | 6 Spirit of Hunger | Thrash, Mangle, Ironfur, Thrash, Ironfur, Mangle, Ironfur, Thrash, Mangle | 651.2 | 5370.0 | 13 |
| 35 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Thrash, Ironfur, Mangle, Barkskin, Ironfur, Thrash, Ironfur, Mangle, Ironfur | 0.00 | 4356.3 | 12 |
| 35 | ours | 3 Spirit of Hunger | Ironfur, Thrash, Ironfur, Frenzied Regeneration, Thrash, Remove Corruption, Ironfur, Mangle, Ironfur | 519.0 | 4100.0 | 13 |
| 35 | ours | 3 Spirit of Hunger, 2 Earthwhisper Tender | Frenzied Regeneration, Ironfur, Thrash, Mangle, Ironfur, Thrash, Ironfur, Moonfire x2 | 440.2 | 3578.2 | 14 |
| 40 | log | 6 Territorial Matriarch | Moonfire, Ironfur, Moonfire, Thrash, Ironfur, Mangle, Ironfur, Lunar Beam x2, Ironfur, Moonfire | 0.00 | 3743.3 | 12 |
| 40 | ours | 4 Spirit of Hunger, 1 Keen-Eyed Striker, 1 Thornclaw Gatherer | Moonfire, Ironfur, Thrash, Moonfire, Mangle, Ironfur, Lunar Beam, Moonfire, Ironfur | 333.0 | 2773.0 | 13 |
| 40 | ours | 4 Spirit of Hunger | Frenzied Regeneration, Ironfur, Thrash, Mangle, Ironfur, Lunar Beam, Ironfur, Moonfire | 371.5 | 2112.2 | 14 |
| 45 | log | 3 Territorial Matriarch | Thrash, Ironfur, Mangle, Ironfur, Moonfire, Ironfur, Moonfire, Thrash | 0.00 | 3633.3 | 12 |
| 45 | ours | 3 Spirit of Hunger, 2 Earthwhisper Tender | Thrash, Remove Corruption, Ironfur, Mangle, Ironfur, Skull Bash, Moonfire, Thrash, Ironfur | 398.9 | 3253.8 | 13 |
| 45 | ours | 3 Spirit of Hunger, 1 Keen-Eyed Striker | Remove Corruption, Thrash, Ironfur, Mangle, Ironfur, Moonfire x2 | 303.9 | 2447.3 | 14 |
| 50 | log | 2 Territorial Matriarch | Mangle, Ironfur x2, Moonfire, Ironfur, Frenzied Regeneration, Thrash | 0.00 | 3780.2 | 12 |
| 50 | ours | 2 Thornclaw Gatherer, 1 Spirit of Hunger | Moonfire, Mangle, Ironfur x2, Survival Instincts, Moonfire, Frenzied Regeneration | 90.4 | 1681.8 | 13 |
| 50 | ours | 2 Keen-Eyed Striker, 1 Earthwhisper Tender | Ironfur, Skull Bash, Thrash, Ironfur, Mangle, Frenzied Regeneration, Ironfur, Remove Corruption | 0.00 | 2160.9 | 12 |
| 55 | log | 3 Territorial Matriarch | Mangle, Ironfur x2, Thrash, Mangle, Ironfur, Moonfire | 0.00 | 1030.1 | 7 |
| 55 | ours | 4 Thornclaw Gatherer | Remove Corruption, Ironfur, Thrash, Mangle, Ironfur, Moonfire, Ironfur, Moonfire | 0.00 | 1762.3 | 10 |
| 55 | ours | 3 Keen-Eyed Striker | Thrash, Ironfur, Mangle, Ironfur, Moonfire, Frenzied Regeneration, Survival Instincts, Ironfur | 0.00 | 1521.3 | 12 |

### Druid-Guardian: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 4152.3 | 4404.9 | 39.8k | 45.5k | - | - | - | - | -5928.8 |
| Spirit's Wrath | 0 | 0.00 | 331.5 | 42.1 | 1099.8 | 529.3 | 23 | 11.0 | 62.2 | 51.9 | 859.9 |
| Rune of Critical Mass | 0 | 0.00 | 16.8 | 0.00 | 305.8 | 0.00 | 19 | 0.00 | 17.0 | - | 322.6 |
| Rampant Thorn | 0 | 0.00 | 150.3 | 107.4 | 1471.2 | 1230.2 | 334 | 312.0 | 4.85 | 4.29 | 283.9 |
| Maul | 2 | 0.00 | 66.6 | 0.00 | 0.00 | 0.00 | 2 | 0.00 | 33.3 | - | 66.6 |
| Acidbrood Scourge | 0 | 0.00 | 14.1 | 13.5 | 200.6 | 155.3 | 30 | 22.0 | 7.15 | 7.67 | 45.9 |
| Devour Morsel | 0 | 0.00 | 49.4 | 37.1 | 127.3 | 115.4 | 11 | 11.0 | 16.1 | 13.9 | 24.2 |
| Rune of Lingering | 0 | 0.00 | 3.14 | 1.54 | 19.8 | 9.98 | 58 | 30.5 | 0.39 | 0.38 | 11.4 |
| Rune of Unleashed Fire | 0 | 0.00 | 6.28 | 3.07 | 25.0 | 27.0 | 5 | 5.00 | 6.25 | 6.02 | 1.17 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Incarnation: Guardian of Ursoc | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Soothe | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Ironfur | 26 | 23.5 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Wild Guardian | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Skull Bash | 4 | 1.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Auto Attack | 0 | 0.00 | 238.2 | 231.4 | 152.6 | 210.5 | 24 | 27.0 | 16.3 | 16.4 | -51.1 |
| Boundless Moonlight | 0 | 0.00 | 0.00 | 0.00 | 0.00 | 51.3 | 0 | 2.00 | - | 25.7 | -51.3 |
| Void Eruption | 0 | 0.00 | 17.2 | 21.3 | 224.8 | 279.4 | 39 | 54.5 | 6.20 | 5.52 | -58.8 |
| Lunar Beam | 2 | 1.00 | 315.9 | 223.6 | 1205.7 | 1393.2 | 66 | 66.0 | 23.1 | 24.5 | -95.2 |
| Starsurge | 0 | 0.00 | 0.00 | 33.3 | 271.4 | 468.6 | 8 | 10.0 | 33.9 | 50.2 | -230.5 |
| Fury of Elune | 0 | 0.00 | 0.00 | 22.0 | 0.00 | 350.4 | 0 | 53.0 | - | 7.03 | -372.4 |
| Vicious Brambles | 0 | 0.00 | 209.0 | 184.1 | 482.4 | 1154.2 | 79 | 115.0 | 8.75 | 11.6 | -647.0 |
| Thrash | 18 | 17.0 | 1814.8 | 2140.8 | 27.0k | 28.1k | 516 | 523.5 | 55.9 | 57.8 | -1438.1 |
| Moonfire | 0 | 1.50 | 463.3 | 513.4 | 5051.6 | 6805.9 | 325 | 384.0 | 17.0 | 19.1 | -1804.3 |
| Mangle | 12 | 14.0 | 455.8 | 830.2 | 2156.5 | 4577.7 | 36 | 56.0 | 72.6 | 96.6 | -2795.6 |

### Rogue-Subtlety: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log | 1 Thornclaw Gatherer | Gather Berries, Stealth, Shadowstrike | 0.00 | 72.1 | 1 |
| -10 | ours | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Shuriken Storm x3, Kick | 0.00 | 270.7 | 7 |
| -10 | ours | 1 Territorial Matriarch, 1 Curious Yearling | Shuriken Storm x2 | 0.00 | 157.3 | 6 |
| -5 | log | 1 Earthwhisper Tender | Backstab | 0.00 | 88.1 | 6 |
| -5 | ours | 2 Thornclaw Gatherer | Shuriken Storm x2 | 0.00 | 356.9 | 8 |
| -5 | ours | 2 Curious Yearling | Shuriken Storm x2 | 0.00 | 533.3 | 10 |
| 0 | log | 1 Earthwhisper Tender, 1 Spirit of Hunger | Backstab x2, Potion of Recklessness | 60.7 | 305.2 | 16 |
| 0 | ours | 1 Thornclaw Gatherer, 1 Spirit of Hunger | Shuriken Storm, Potion of Recklessness, Shuriken Storm | 23.2 | 551.6 | 16 |
| 0 | ours | 2 Spirit of Hunger, 1 Earthwhisper Tender | Black Powder, Shuriken Storm x2, Potion of Recklessness | 119.1 | 1167.2 | 16 |
| 5 | log | 2 Spirit of Hunger | Shuriken Storm x2, Goremaw's Bite, Shadow Blades, Shadow Dance, Voracious Heart of Ula'tek, Secret Technique x2, Shuriken Storm x2 | 2218.9 | 16.3k | 18 |
| 5 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Shuriken Storm, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Secret Technique, Feint, Crimson Vial | 1939.2 | 15.2k | 17 |
| 5 | ours | 3 Spirit of Hunger | Crimson Vial, Stoneform, Feint, Shuriken Storm, Goremaw's Bite, Shadow Blades, Voracious Heart of Ula'tek, Shadow Dance, Secret Technique, Evasion | 2106.2 | 11.7k | 17 |
| 10 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Black Powder, Shuriken Storm x2, Coup de Grace, Cloak of Shadows | 3519.6 | 17.5k | 18 |
| 10 | ours | 4 Spirit of Hunger, 1 Starvation Effigy | Shuriken Storm, Black Powder, Shuriken Storm, Black Powder, Shuriken Storm | 1538.5 | 12.8k | 17 |
| 10 | ours | 5 Spirit of Hunger | Shuriken Storm, Coup de Grace, Shuriken Storm, Kick, Tricks of the Trade, Feint, Black Powder, Shuriken Storm | 2013.9 | 9977.1 | 17 |
| 15 | log | 1 Earthwhisper Tender | Shuriken Storm x2, Shadow Dance, Black Powder, Kick, Shuriken Storm x2, Black Powder, Shuriken Storm x2 | 2543.7 | 16.1k | 13 |
| 15 | ours | 3 Spirit of Hunger, 1 Starvation Effigy, 1 Territorial Matriarch | Feint, Coup de Grace, Shadow Dance, Shiv, Tricks of the Trade, Black Powder, Shuriken Storm, Black Powder | 1378.0 | 12.3k | 15 |
| 15 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Black Powder, Shiv, Black Powder, Shuriken Storm, Secret Technique, Shadow Dance | 1259.6 | 6204.6 | 13 |
| 20 | log | 1 Spirit of Hunger | Black Powder, Shuriken Storm x2, Secret Technique x2, Black Powder, Shuriken Storm x2 | 2948.5 | 18.9k | 13 |
| 20 | ours | 5 Spirit of Hunger | Shuriken Storm, Kick, Black Powder, Shuriken Storm, Secret Technique, Shuriken Storm | 1471.2 | 11.5k | 13 |
| 20 | ours | 4 Spirit of Hunger, 1 Territorial Matriarch | Shuriken Storm, Black Powder, Shuriken Storm, Black Powder, Feint, Shuriken Storm | 2935.9 | 18.2k | 13 |
| 25 | log | 1 Spirit of Hunger | Black Powder x2, Shuriken Storm x2, Coup de Grace, Black Powder | 1163.9 | 6163.9 | 13 |
| 25 | ours | 5 Spirit of Hunger | Black Powder x2, Shuriken Storm, Coup de Grace, Black Powder | 778.6 | 5124.4 | 14 |
| 25 | ours | 5 Spirit of Hunger | Coup de Grace, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 1047.7 | 6103.1 | 13 |
| 30 | log |  | Shuriken Storm x2, Black Powder x2, Shuriken Storm x2, Black Powder | 164.9 | 3472.6 | 14 |
| 30 | ours | 5 Spirit of Hunger | Shuriken Storm, Black Powder x2, Shuriken Storm x2 | 265.1 | 2671.2 | 13 |
| 30 | ours | 4 Spirit of Hunger | Shuriken Storm, Shadow Dance, Secret Technique, Shuriken Storm, Coup de Grace | 1307.1 | 7867.3 | 14 |
| 35 | log | 1 Territorial Matriarch | Black Powder, Feint, Shuriken Storm x2, Shadow Dance, Secret Technique x2, Shuriken Storm x2, Black Powder | 0.00 | 9448.7 | 12 |
| 35 | ours | 4 Spirit of Hunger | Feint, Shadow Dance, Secret Technique, Evasion, Shuriken Storm, Black Powder, Shuriken Storm | 1239.2 | 6939.3 | 13 |
| 35 | ours | 3 Thornclaw Gatherer, 1 Spirit of Hunger, 1 Earthwhisper Tender | Shuriken Storm, Crimson Vial, Concentrated Silvermoon Health Potion, Black Powder, Shuriken Storm, Black Powder, Shuriken Storm | 312.9 | 4913.0 | 14 |
| 40 | log | 1 Earthwhisper Tender | Black Powder, Shuriken Storm x2, Black Powder x2, Kick, Shuriken Storm x2 | 0.00 | 5492.4 | 12 |
| 40 | ours | 2 Thornclaw Gatherer, 2 Spirit of Hunger | Black Powder, Feint, Shuriken Storm, Coup de Grace, Stoneform, Shuriken Storm | 850.0 | 4383.8 | 13 |
| 40 | ours | 4 Spirit of Hunger, 1 Thornclaw Gatherer | Black Powder, Shuriken Storm, Secret Technique, Kick, Tricks of the Trade, Shuriken Storm, Black Powder | 827.8 | 5268.2 | 13 |
| 45 | log | 1 Territorial Matriarch | Coup de Grace, Black Powder, Shuriken Storm x2, Black Powder x2 | 0.00 | 4597.0 | 12 |
| 45 | ours | 4 Spirit of Hunger | Black Powder, Shuriken Storm, Tricks of the Trade, Coup de Grace, Crimson Vial, Shuriken Storm | 493.1 | 2610.9 | 13 |
| 45 | ours | 3 Spirit of Hunger, 1 Thornclaw Gatherer | Black Powder, Shuriken Storm, Coup de Grace, Black Powder | 452.3 | 3038.4 | 14 |
| 50 | log | 2 Territorial Matriarch | Shuriken Storm x2, Goremaw's Bite, Shadow Dance, Secret Technique x2 | 0.00 | 4866.4 | 12 |
| 50 | ours | 2 Earthwhisper Tender, 1 Spirit of Hunger | Shuriken Storm x2, Goremaw's Bite, Concentrated Silvermoon Health Potion, Feint | 19.6 | 805.9 | 13 |
| 50 | ours | 5 Earthwhisper Tender | Shuriken Storm, Black Powder, Shuriken Storm, Feint, Goremaw's Bite, Black Powder | 0.00 | 2597.0 | 12 |
| 55 | log | 1 Territorial Matriarch | Shuriken Storm x2, Feint, Black Powder x2, Shuriken Storm x2, Coup de Grace | 0.00 | 3998.7 | 8 |
| 55 | ours | 4 Thornclaw Gatherer, 1 Territorial Matriarch | Shadow Dance, Secret Technique, Shuriken Storm, Black Powder, Shuriken Storm, Black Powder | 0.00 | 8726.6 | 10 |
| 55 | ours | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Black Powder, Shuriken Storm x2, Shadow Dance | 0.00 | 1076.7 | 12 |

### Rogue-Subtlety: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.6k | 8481.4 | 76.4k | 56.7k | - | - | - | - | 23.9k |
| Secret Technique | 4 | 2.50 | 1761.7 | 1149.8 | 12.8k | 7655.1 | 93 | 93.5 | 156.3 | 94.2 | 5726.6 |
| Black Powder | 10 | 8.50 | 720.6 | 577.2 | 10.9k | 6937.0 | 139 | 116.0 | 83.4 | 64.8 | 4076.6 |
| Shadow Blades | 1 | 1.00 | 1347.4 | 828.7 | 9267.1 | 6296.0 | 698 | 500.5 | 15.2 | 14.2 | 3489.8 |
| Black Powder (Shadowed Finishers) | 0 | 0.00 | 436.9 | 235.7 | 4892.2 | 2652.6 | 139 | 108.5 | 38.3 | 26.6 | 2440.9 |
| Secret Technique (Ancient Arts) | 0 | 0.00 | 1032.0 | 606.1 | 7696.3 | 5844.4 | 31 | 29.0 | 281.6 | 222.4 | 2277.8 |
| Goremaw's Bite (Echo) | 0 | 0.00 | 2993.1 | 1766.1 | 4204.3 | 3534.5 | 39 | 772.5 | 184.5 | 6.86 | 1896.8 |
| Black Powder (Ancient Arts) | 0 | 0.00 | 461.7 | 406.7 | 7404.1 | 5827.7 | 86 | 96.0 | 91.5 | 64.9 | 1631.5 |
| Lingering Shadow | 0 | 0.00 | 485.6 | 368.3 | 4644.3 | 3302.1 | 359 | 273.0 | 14.3 | 13.4 | 1459.5 |
| Nimble Flurry | 0 | 0.00 | 0.00 | 362.4 | 9291.6 | 7846.3 | 804 | 941.5 | 11.6 | 8.72 | 1082.8 |
| Eviscerate (Coup de Grace) | 0 | 0.00 | 1216.5 | 551.5 | 0.00 | 169.3 | 12 | 12.0 | 101.4 | 60.1 | 495.8 |
| Rune of Critical Mass | 0 | 0.00 | 7.70 | 0.00 | 196.9 | 0.00 | 13 | 0.00 | 15.7 | - | 204.6 |
| Eviscerate (Ancient Arts) | 0 | 0.00 | 488.4 | 309.5 | 0.00 | 78.0 | 2 | 2.00 | 244.2 | 193.8 | 100.8 |
| Acidbrood Scourge | 0 | 0.00 | 22.6 | 22.0 | 353.6 | 282.0 | 46 | 39.5 | 8.18 | 7.70 | 72.1 |
| Backstab | 2 | 0.00 | 25.0 | 0.00 | 25.5 | 0.00 | 2 | 0.00 | 25.2 | - | 50.5 |
| Rune of Unleashed Fire | 0 | 0.00 | 5.93 | 8.48 | 59.3 | 22.6 | 11 | 5.50 | 5.93 | 5.65 | 34.1 |
| Rune of Lingering | 0 | 0.00 | 2.96 | 3.00 | 24.0 | 9.17 | 73 | 34.5 | 0.37 | 0.35 | 14.8 |
| Instant Poison | 0 | 0.00 | 45.0 | 32.8 | 129.5 | 135.2 | 186 | 186.5 | 0.94 | 0.90 | 6.52 |
| Kick | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Coup de Grace | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Voracious Heart of Ula'tek | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Shadow Dance | 2 | 2.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Cloak of Shadows | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Breath of Corruption | 0 | 0.00 | 38.4 | 8.58 | 0.00 | 38.1 | 1 | 2.00 | 38.4 | 23.3 | -8.28 |
| Shiv | 0 | 1.00 | 0.00 | 0.00 | 0.00 | 10.3 | 0 | 1.00 | - | 10.3 | -10.3 |
| Void Eruption | 0 | 0.00 | 9.95 | 23.3 | 184.5 | 191.4 | 31 | 37.0 | 6.27 | 5.80 | -20.3 |
| Devour Morsel | 0 | 0.00 | 144.1 | 142.8 | 89.1 | 113.9 | 13 | 14.0 | 17.9 | 18.3 | -23.5 |
| Goremaw's Bite | 1 | 1.00 | 201.2 | 201.1 | 372.6 | 426.5 | 28 | 45.0 | 20.5 | 13.9 | -53.8 |
| Auto Attack | 0 | 0.00 | 472.2 | 428.6 | 3.41 | 131.7 | 105 | 115.5 | 4.53 | 4.85 | -84.7 |
| Unseen Blade | 0 | 0.00 | 368.8 | 0.00 | 0.00 | 600.8 | 8 | 11.5 | 46.1 | 52.2 | -232.0 |
| Lashe Macabre | 0 | 0.00 | 43.6 | 144.0 | 493.6 | 628.9 | 9 | 11.5 | 59.7 | 67.2 | -235.6 |
| Shuriken Storm | 22 | 12.5 | 288.8 | 304.8 | 3445.6 | 3921.5 | 161 | 169.0 | 23.2 | 25.0 | -491.9 |

### Shaman-Restoration: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  | Wind Rush Totem, Riptide | 0.00 | 0.00 | 0 |
| -10 | ours | 1 Earthwhisper Tender | Unleash Life, Chain Heal, Riptide, Chain Lightning | 0.00 | 0.00 | 0 |
| -10 | ours |  | Riptide, Spiritwalker's Grace, Healing Wave x2, Healing Surge | 0.00 | 103.2 | 6 |
| -5 | log |  | Healing Wave, Unleash Life, Nature's Swiftness, Chain Heal | 0.00 | 0.00 | 0 |
| -5 | ours | 2 Earthwhisper Tender | Chain Lightning x2 | 0.00 | 369.6 | 4 |
| -5 | ours | 1 Earthwhisper Tender | Riptide, Chain Lightning, Stormstream Totem | 0.00 | 203.0 | 4 |
| 0 | log |  | Riptide, Surging Totem, Heroism, Stormstream Totem, Chain Heal, Liquid Luster, Healing Wave, Healing Stream Totem, Chain Heal | 16.8 | 346.8 | 12 |
| 0 | ours | 1 Keen-Eyed Striker | Nature's Swiftness, Lightning Bolt, Soulcoiler Ritual Vessel, Heroism, Liquid Luster, Riptide, Stoneform | 0.00 | 303.8 | 4 |
| 0 | ours |  | Healing Stream Totem, Nature's Swiftness, Surging Totem, Healing Wave, Healing Surge, Heroism, Riptide, Liquid Luster, Chain Heal | 16.1 | 207.3 | 9 |
| 5 | log | 1 Spirit of Hunger | Healing Wave, Riptide, Chain Lightning, Healing Stream Totem, Chain Heal | 145.5 | 1030.1 | 17 |
| 5 | ours |  | Chain Heal, Surging Totem | 16.1 | 275.4 | 11 |
| 5 | ours |  |  | 45.9 | 344.3 | 10 |
| 10 | log |  | Chain Heal, Healing Tide Totem, Healing Wave, Riptide | 71.8 | 813.3 | 14 |
| 10 | ours |  | Healing Tide Totem, Stormstream Totem, Healing Stream Totem | 35.4 | 778.4 | 15 |
| 10 | ours |  | Stormstream Totem, Stoneform, Healing Tide Totem, Chain Heal x2 | 0.00 | 368.5 | 11 |
| 15 | log |  | Chain Heal x2 | 55.1 | 761.0 | 12 |
| 15 | ours |  | Riptide, Chain Heal, Riptide, Healing Stream Totem | 89.2 | 419.1 | 12 |
| 15 | ours | 2 Spirit of Hunger | Healing Stream Totem, Riptide, Chain Lightning x2 | 113.9 | 625.8 | 13 |
| 20 | log | 1 Spirit of Hunger | Chain Lightning, Totemic Projection, Chain Heal | 165.5 | 599.6 | 11 |
| 20 | ours | 1 Spirit of Hunger | Chain Heal x2, Riptide, Flame Shock | 43.8 | 454.1 | 12 |
| 20 | ours | 1 Spirit of Hunger | Chain Lightning, Riptide | 214.4 | 841.4 | 13 |
| 25 | log |  | Riptide, Healing Wave, Surging Totem, Healing Wave | 100.5 | 987.9 | 12 |
| 25 | ours | 1 Spirit of Hunger | Chain Lightning | 190.5 | 531.9 | 10 |
| 25 | ours |  | Healing Wave, Healing Surge | 0.00 | 95.6 | 5 |
| 30 | log |  | Healing Wave, Riptide, Unleash Life, Chain Heal, Riptide, Healing Stream Totem, Chain Heal | 105.2 | 652.0 | 12 |
| 30 | ours |  | Riptide, Chain Heal | 58.7 | 251.2 | 9 |
| 30 | ours |  |  | 0.00 | 60.2 | 1 |
| 35 | log |  | Totemic Projection, Riptide, Chain Heal | 0.00 | 678.6 | 12 |
| 35 | ours |  | Healing Surge, Healing Wave | 15.7 | 0.00 | 1 |
| 35 | ours |  | Spirit Link Totem | 0.00 | 0.00 | 0 |
| 40 | log | 2 Thornclaw Gatherer | Chain Lightning x2 | 0.00 | 1156.7 | 12 |
| 40 | ours |  | Surging Totem, Riptide, Healing Stream Totem, Healing Wave x2, Healing Surge | 35.1 | 469.5 | 12 |
| 40 | ours |  | Surging Totem, Healing Stream Totem, Riptide | 30.0 | 177.6 | 9 |
| 45 | log | 2 Thornclaw Gatherer | Chain Lightning x2, Riptide | 0.00 | 599.4 | 11 |
| 45 | ours |  | Riptide | 29.4 | 496.8 | 11 |
| 45 | ours |  | Healing Wave, Healing Surge | 45.0 | 267.7 | 11 |
| 50 | log | 1 Territorial Matriarch | Chain Lightning, Riptide, Surging Totem, Healing Wave, Capacitor Totem | 0.00 | 609.7 | 10 |
| 50 | ours |  |  | 14.8 | 298.7 | 11 |
| 50 | ours |  |  | 0.00 | 598.8 | 12 |
| 55 | log |  | Healing Stream Totem, Chain Heal, Healing Wave, Riptide, Unleash Life | 0.00 | 215.2 | 5 |
| 55 | ours |  | Healing Stream Totem, Riptide | 0.00 | 401.1 | 8 |
| 55 | ours |  | Healing Stream Totem, Healing Surge, Healing Wave, Healing Surge | 0.00 | 420.4 | 10 |

### Shaman-Restoration: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 660.5 | 407.1 | 4951.6 | 2758.6 | - | - | - | - | 2446.4 |
| Acid Rain | 0 | 0.00 | 421.0 | 176.3 | 4658.3 | 2308.4 | 207 | 105.5 | 24.5 | 23.6 | 2594.6 |
| Auto Attack | 0 | 0.00 | 0.70 | 0.00 | 0.00 | 0.00 | 1 | 0.00 | 0.70 | - | 0.70 |
| Healing Wave | 6 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Stream Totem | 2 | 2.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Surging Totem | 2 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Heroism | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Riptide | 5 | 4.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Chain Heal | 7 | 3.50 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Stormstream Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Liquid Luster | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Healing Tide Totem | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Unleash Life | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Totemic Projection | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Flame Shock | 0 | 0.50 | 0.00 | 24.6 | 0.00 | 0.00 | 0 | 3.50 | - | 7.04 | -24.6 |
| Lightning Bolt | 0 | 0.50 | 0.00 | 0.00 | 0.00 | 32.8 | 0 | 0.50 | - | 65.6 | -32.8 |
| Chain Lightning | 2 | 2.00 | 238.8 | 206.2 | 293.3 | 417.4 | 6 | 7.50 | 88.7 | 83.1 | -91.5 |

### Warrior-Arms: casts and damage every 5 s

| s | side | aimed at | casts | Spirit of Hunger k | others k | struck |
|---|---|---|---|---|---|---|
| -10 | log |  |  | 0.00 | 0.00 | 0 |
| -10 | ours | 4 Thornclaw Gatherer | Cleave, Mortal Strike, Execute, Overpower | 0.00 | 923.3 | 5 |
| -10 | ours | 5 Earthwhisper Tender | Overpower, Mortal Strike, Cleave, Overpower x2 | 0.00 | 791.5 | 7 |
| -5 | log | 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Overpower, Cleave, Mortal Strike, Pummel | 0.00 | 712.5 | 5 |
| -5 | ours | 3 Thornclaw Gatherer | Cleave, Defensive Stance, Execute, Battle Stance, Cleave | 0.00 | 1545.5 | 9 |
| -5 | ours | 2 Thornclaw Gatherer, 1 Earthwhisper Tender, 1 Curious Yearling | Execute, Cleave, Mortal Strike, Slam | 0.00 | 1771.9 | 10 |
| 0 | log | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Overpower, Cleave, Battle Stance, Execute, Overpower, Cleave, Potion of Recklessness | 358.7 | 2905.0 | 17 |
| 0 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer, 1 Keen-Eyed Striker | Mortal Strike, Overpower, Cleave, Slam | 406.7 | 1024.3 | 16 |
| 0 | ours | 2 Earthwhisper Tender, 1 Curious Yearling, 1 Territorial Matriarch | Slam, Cleave, Mortal Strike, Defensive Stance, Slam | 18.3 | 1330.4 | 16 |
| 5 | log | 3 Spirit of Hunger | Avatar, Colossus Smash, Execute, Cleave, Bladestorm, Mortal Strike x2 | 2003.5 | 7828.2 | 18 |
| 5 | ours | 4 Spirit of Hunger | Potion of Recklessness, Mortal Strike, Defensive Stance, Avatar, Colossus Smash, Execute, Cleave, Bladestorm | 1079.0 | 7194.6 | 17 |
| 5 | ours | 3 Spirit of Hunger, 1 Territorial Matriarch | Cleave, Potion of Recklessness, Avatar, Colossus Smash, Pummel, Execute, Cleave, Shadowmeld, Bladestorm | 957.3 | 5134.3 | 17 |
| 10 | log | 5 Spirit of Hunger | Mortal Strike, Spell Reflection, Mortal Strike, Cleave, Execute, Overpower, Cleave, Overpower | 2893.4 | 11.7k | 18 |
| 10 | ours | 3 Territorial Matriarch | Shadowmeld, Rallying Cry, Execute, Battle Stance, Execute, Pummel, Cleave | 567.5 | 10.7k | 17 |
| 10 | ours | 3 Spirit of Hunger | Rallying Cry, Battle Stance, Execute, Cleave, Execute | 2608.2 | 10.1k | 17 |
| 15 | log | 3 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Cleave, Pummel, Mortal Strike, Sweeping Strikes, Cleave, Execute | 2056.9 | 5457.1 | 13 |
| 15 | ours | 4 Spirit of Hunger, 2 Territorial Matriarch | Execute, Overpower, Cleave, Overpower, Execute, Sweeping Strikes, Cleave | 1845.9 | 7780.3 | 16 |
| 15 | ours | 6 Spirit of Hunger | Overpower, Sweeping Strikes, Cleave, Mortal Strike, Overpower, Cleave, Overpower | 1672.8 | 5453.9 | 13 |
| 20 | log | 4 Spirit of Hunger | Overpower, Cleave, Execute, Bladestorm, Mortal Strike x2 | 2241.3 | 7441.7 | 13 |
| 20 | ours | 2 Spirit of Hunger | Bladestorm, Cleave | 1931.4 | 6616.3 | 13 |
| 20 | ours | 4 Spirit of Hunger | Mortal Strike, Cleave, Execute, Bladestorm | 980.5 | 3616.3 | 13 |
| 25 | log | 6 Spirit of Hunger | Mortal Strike x3, Cleave, Execute, Overpower, Cleave, Execute | 2264.2 | 7349.5 | 13 |
| 25 | ours | 6 Spirit of Hunger, 1 Thornclaw Gatherer | Execute, Overpower, Cleave, Defensive Stance, Overpower x2, Cleave, Mortal Strike | 1803.8 | 8220.7 | 13 |
| 25 | ours | 1 Spirit of Hunger | Defensive Stance, Cleave | 708.1 | 1522.4 | 13 |
| 30 | log | 2 Spirit of Hunger, 2 Thornclaw Gatherer | Mortal Strike, Die by the Sword, Cleave, Execute, Overpower, Cleave, Execute | 877.6 | 4694.9 | 14 |
| 30 | ours | 5 Spirit of Hunger, 1 Earthwhisper Tender | Execute, Cleave, Execute, Overpower, Spell Reflection, Cleave, Overpower | 1098.6 | 3196.7 | 13 |
| 30 | ours | 6 Spirit of Hunger | Execute, Overpower, Cleave, Overpower, Execute, Spell Reflection, Cleave | 1311.7 | 5226.1 | 13 |
| 35 | log | 3 Thornclaw Gatherer, 1 Earthwhisper Tender | Colossus Smash, Cleave, Execute, Pummel, Bladestorm, Mortal Strike x2 | 0.00 | 7350.6 | 12 |
| 35 | ours | 5 Spirit of Hunger | Pummel, Mortal Strike, Cleave, Concentrated Silvermoon Health Potion, Colossus Smash, Execute, Bladestorm | 840.1 | 2925.6 | 13 |
| 35 | ours | 3 Spirit of Hunger, 2 Thornclaw Gatherer, 1 Earthwhisper Tender | Overpower, Mortal Strike, Cleave, Concentrated Silvermoon Health Potion, Execute, Colossus Smash, Execute, Battle Stance | 721.5 | 3174.0 | 14 |
| 40 | log | 3 Thornclaw Gatherer, 2 Territorial Matriarch | Mortal Strike x3, Cleave, Overpower, Execute | 0.00 | 7708.6 | 12 |
| 40 | ours | 3 Spirit of Hunger | Battle Stance, Execute, Cleave, Overpower | 1718.7 | 8436.4 | 13 |
| 40 | ours | 2 Spirit of Hunger, 1 Thornclaw Gatherer | Bladestorm, Execute, Cleave | 1362.8 | 6851.0 | 13 |
| 45 | log | 3 Territorial Matriarch | Cleave, Execute, Mortal Strike, Cleave, Execute | 0.00 | 4603.4 | 12 |
| 45 | ours | 4 Spirit of Hunger, 1 Thornclaw Gatherer | Mortal Strike, Cleave, Execute, Defensive Stance, Overpower, Sweeping Strikes, Cleave | 1273.5 | 3786.8 | 13 |
| 45 | ours | 3 Spirit of Hunger, 1 Earthwhisper Tender | Sweeping Strikes, Overpower, Cleave, Overpower, Defensive Stance, Overpower | 570.6 | 3249.3 | 13 |
| 50 | log | 2 Territorial Matriarch, 1 Earthwhisper Tender | Sweeping Strikes, Cleave, Heroic Leap, Execute, Pummel, Overpower, Cleave | 0.00 | 2780.8 | 11 |
| 50 | ours | 4 Earthwhisper Tender | Impending Victory, Overpower, Cleave, Execute | 6.97 | 2419.8 | 13 |
| 50 | ours | 4 Earthwhisper Tender | Cleave, Execute, Mortal Strike, Cleave | 0.00 | 3329.5 | 12 |
| 55 | log | 4 Territorial Matriarch | Execute, Mortal Strike, Cleave, Execute x2 | 0.00 | 1836.0 | 8 |
| 55 | ours | 1 Thornclaw Gatherer, 1 Territorial Matriarch | Bladestorm, Spell Reflection, Battle Stance, Execute | 0.00 | 3950.3 | 10 |
| 55 | ours | 1 Earthwhisper Tender, 1 Thornclaw Gatherer | Execute, Bladestorm, Spell Reflection, Battle Stance | 0.00 | 3843.0 | 12 |

### Warrior-Arms: abilities until Spirit of Hunger is dead in the log

| ability | casts log | ours | Spirit of Hunger log | Spirit of Hunger ours | others log | ours | hits log | ours | a hit log | ours | missing |
|---|---|---|---|---|---|---|---|---|---|---|---|
| all | - | - | 12.7k | 7773.7 | 44.9k | 36.5k | - | - | - | - | 13.3k |
| Reap the Storm | 0 | 0.00 | 848.6 | 567.7 | 11.1k | 8287.4 | 146 | 107.0 | 81.7 | 82.8 | 3071.5 |
| Bladestorm | 2 | 2.00 | 776.5 | 610.2 | 10.6k | 8467.0 | 291 | 250.0 | 39.2 | 36.3 | 2344.1 |
| Cleave | 11 | 9.00 | 497.9 | 436.6 | 6004.7 | 4970.5 | 143 | 113.5 | 45.5 | 47.6 | 1095.5 |
| Slayer's Strike | 0 | 0.00 | 2196.2 | 1095.5 | 0.00 | 86.1 | 17 | 11.0 | 129.2 | 107.4 | 1014.6 |
| Execute | 9 | 6.00 | 1559.0 | 717.5 | 1398.8 | 1438.8 | 17 | 12.0 | 174.0 | 179.7 | 801.5 |
| Perfected Guillotine | 0 | 0.00 | 265.7 | 31.8 | 1055.8 | 569.5 | 12 | 6.50 | 110.1 | 92.5 | 720.2 |
| Overpower | 6 | 5.00 | 954.9 | 492.5 | 1000.3 | 747.5 | 12 | 10.0 | 162.9 | 124.0 | 715.4 |
| Dreadnaught | 0 | 0.00 | 0.00 | 189.4 | 4134.5 | 3236.0 | 121 | 106.0 | 34.2 | 32.3 | 709.1 |
| Venomfang Burst | 0 | 0.00 | 73.6 | 42.2 | 1045.7 | 543.1 | 218 | 127.5 | 5.13 | 4.59 | 534.1 |
| Mortal Strike | 11 | 3.00 | 1832.9 | 1033.9 | 276.0 | 601.1 | 13 | 13.0 | 162.2 | 125.8 | 473.9 |
| Slam | 0 | 1.50 | 820.2 | 584.0 | 800.3 | 623.3 | 14 | 14.0 | 115.8 | 86.2 | 413.2 |
| Spell Reflection | 1 | 0.00 | 0.00 | 0.00 | 309.3 | 0.00 | 1 | 0.00 | 309.3 | - | 309.3 |
| Concussive Slam | 0 | 0.00 | 15.4 | 22.1 | 2070.6 | 1766.3 | 131 | 128.5 | 15.9 | 13.9 | 297.7 |
| Deep Wounds | 0 | 0.00 | 836.1 | 477.4 | 591.1 | 688.0 | 116 | 135.0 | 12.3 | 8.63 | 261.7 |
| Rend | 0 | 0.00 | 135.8 | 123.2 | 1833.1 | 1629.1 | 242 | 247.5 | 8.14 | 7.08 | 216.6 |
| Rune of Critical Mass | 0 | 0.00 | 12.2 | 0.00 | 171.1 | 0.00 | 17 | 0.00 | 10.8 | - | 183.4 |
| Heroic Strike | 0 | 0.00 | 880.8 | 610.3 | 847.1 | 936.7 | 8 | 5.50 | 216.0 | 281.3 | 180.9 |
| Colossus Smash | 1 | 1.00 | 14.0 | 27.7 | 508.8 | 338.1 | 18 | 16.5 | 29.0 | 22.2 | 156.9 |
| Auto Attack | 0 | 0.00 | 868.1 | 578.4 | 14.2 | 184.2 | 23 | 22.0 | 38.4 | 34.7 | 119.7 |
| Venomfang | 0 | 0.00 | 39.8 | 26.4 | 113.5 | 65.4 | 75 | 40.5 | 2.04 | 2.27 | 61.4 |
| Rune of Unleashed Fire | 0 | 0.00 | 0.00 | 2.83 | 41.5 | 26.6 | 7 | 5.50 | 5.93 | 5.34 | 12.1 |
| Rune of Lingering | 0 | 0.00 | 0.00 | 1.41 | 17.6 | 13.1 | 48 | 41.0 | 0.37 | 0.35 | 3.11 |
| Pummel | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Avatar | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Potion of Recklessness | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Die by the Sword | 1 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Sweeping Strikes | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Battle Stance | 1 | 1.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0 | 0.00 | - | - | 0.00 |
| Charge | 0 | 0.00 | 0.00 | 3.16 | 0.00 | 0.00 | 0 | 1.00 | - | 3.16 | -3.16 |
| Acidbrood Scourge | 0 | 0.00 | 46.8 | 56.7 | 616.5 | 762.8 | 68 | 84.0 | 9.75 | 9.76 | -156.2 |
| Void Eruption | 0 | 0.00 | 21.1 | 42.9 | 343.2 | 523.9 | 57 | 90.0 | 6.39 | 6.30 | -202.5 |

Note: no target changes by the auto attack for: Shaman-Restoration

