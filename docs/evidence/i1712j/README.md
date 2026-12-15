# Item 1712: The Twin Fangs raid-wide multipliers against the reference raid

Slice `i1712j`. Rosters: the stored references vNkXcCVTYx2p8BZD#1 (twice) and YrXcwT3CxzbGtPQg#6, three raids at once per
side (`before-wave.stage`, `after-wave.stage`: `finder 3316` + `cleared 3470`). Before = bots 033aa1a825; after = e425aafa0c.
Each wave's bots are logged out with `park-*.stage`. Nek'zali regression: `nekzali-wave.stage` (3470 reference, suffixes k l).

## Pulls

| side | enc | roster | kill s | raid k/s | vs vNkX 3418 | vs own reference | deaths | dps active % (damage-weighted) |
|---|---|---|---|---|---|---|---|---|
| before | 1 | vNkX a | 275.5 | 2017.4 | 0.59 | 0.59 | 0 | 84.4 |
| before | 2 | YrXc | 266.6 | 2084.4 | 0.61 | 0.76 (2740) | 2 | 81.0 |
| before | 3 | vNkX | 272.3 | 2041.3 | 0.60 | 0.60 | 1 | 82.7 |
| after | 7 | vNkX c | 230.3 | 2381.7 | 0.70 | 0.70 | 1 | 88.7 |
| after | 8 | YrXc b | 220.9 | 2483.2 | 0.73 | 0.91 (2740) | 1 | 89.0 |
| after | 9 | vNkX b | 235.4 | 2330.8 | 0.68 | 0.68 | 2 | 86.1 |

Median before 272.3 s / 2041 k/s (0.60), after 230.3 s / 2382 k/s (0.70); worst before 275.5 s, after 235.4 s.
Encounters 4-6 are the before wave's bots, back online after the restart that deployed the after build although they were
logged out before it (item 1830); they were logged out again 60-70 s into their re-pull and are not counted.

Files: `before-enc*.txt/json`, `after-enc*.txt/json` (`telemetry i1712j encounter N --ref [--json]`),
`before-enc1-players.txt`, `after-enc7-players.txt` (`--ref --players`), `spawn-time-enc*.txt` (`spawn_time.py`: per player
the seconds its assist target is a Spawn of Vexhul, its damage to the twins and to the spawns, and the raid's damage per
10 s window).

## Nek'zali regression (after build, `nekzali-wave.stage`, reference YrXcwT3CxzbGtPQg#1 2042.5 k/s)

| enc | roster | kill s | raid k/s | ratio | deaths |
|---|---|---|---|---|---|
| 10 | k | 142.0 | 2175.2 | 1.06 | 0 |
| 11 | l | 139.2 | 2218.3 | 1.09 | 0 |

`nekzali-enc*.txt/json`. The run's own entrance quest gives these raids Fury of the Dead (+6 %), which the retail Nek'zali
fight of the same report lacks. YrXc rosters against their own reference: `before-enc2-ref-YrXc.txt` 0.76 (266.6 s),
`after-enc8-ref-YrXc.txt` 0.91 (220.9 s, in the 200-250 s band).

## Multipliers (vNkX#1, 160.2 s, 3.42 M/s; ours = before pulls 1-3)

The gap is 3418 / 2047 = 1.67x; a factor's share of it is ln(factor) / ln(1.67).

| multiplier | retail | ours (before) | est. share of the gap | fixed |
|---|---|---|---|---|
| Fury of the Dead 1296934 (the Venomous Abyss buff, +6 % damage and healing, world state 31740 = 6) | 100 % uptime on every player sampled (Warrior-Arms 1, Paladin-Retribution 1, Mage-Arcane 1); absent on the same raid's Nek'zali fight | absent: a `cleared` stage places the raid past Nek'zali and the run's entrance quest (Strongblood Jak'mo, quest 96794) finds no giver within 60 yd, so the quest is never rewarded and `spell_area` never casts the buff | 11 % (x1.06) | yes: the stage's `cleared` step takes the map's entrance quests while the group stands at the entrance (`entry quests rewarded 25` per raid; `.bots aura Bumub 1296934`: present, effects 0-4 = 6) |
| Time active: melee sent to the Spawns of Vexhul | dps active 98.2 % (mean of `players[].active_s`); melee swings on the spawns 0-22 per kill (i1712 `twins_melee_reach.py`), the ranged kill them | dps active 81-84 %; every dealer, melee included, held a Spawn of Vexhul focus order for 27-43 s of the pull (`spawn-time-enc1.txt`: Warrior-Arms 35.9 s, Paladin-Retribution 35.0/42.9 s, Druid-Feral 42.7 s), walking 55 yd from the twins (636, 0) and back three times; the raid's damage fell to 0.57-1.5 M/s in the 40-70 s and 120-150 s windows | about 19 % (measured: after / before 2382 / 2047 = 1.16, of which 1.06 is Fury of the Dead) | yes: the target lane gives a priority add that stands away from the damageable bosses (body gap > 10 yd) and shields none of them to the ranged dealers only; melee spawn time 0 s after (`spawn-time-enc7.txt`), Warrior-Arms 130 -> 204 k/s, dps active 86-89 % |
| Time active: hazard movement (Stir the Depths, Coiling Ichor, Corrosive Spit lines) and the Submerge window (Ithraz 162.5 s, only reached because the kill is slow) | no median retail kill reaches 162.5 s | 50-60 s window still 1.0-1.5 M/s after the fix; 170-190 s 0.8-1.4 M/s | about 15 % | no |
| Bloodlust / Heroism / Time Warp | one cast at the pull (Bloodlust, Shaman-Restoration), 40 s, 25 % of the kill | one Time Warp at 0:00 in every pull (40 s, 14.5 % of a 275 s kill) | 0 (same 40 s; the share differs only through the kill length) | n/a |
| Combat potions | Potion of Recklessness 1236994: 2 of 24 players (vNkX), 1 of 25 (YrXc) | none (the bots use no combat damage potion) | < 1 % | no |
| Flasks, augment runes, food | flask on the players `stage-library from-report` found (`.bots give ... 241322`); augment runes Void-Touched 1264426 / Tidesworn 1295329 on 2 of 3 sampled players; no food aura in the sampled buffs | flasks used (Freightrunner's Flask casts, flask auras); no augment rune | about 2 % (the primary stat below) | no |
| Raid buffs | Arcane Intellect, Battle Shout, Mark of the Wild, Power Word: Fortitude, Skyfury, Devotion Aura 100 % | Arcane Intellect, Battle Shout, Mark of the Wild, Power Word: Fortitude, Skyfury present (`.bots aura Bumu`) | 0 | n/a |
| Power Infusion | Warrior-Arms 1 and Paladin-Retribution 1 received it (15 s each) | cast 3 times by the Shadow priest, not on the Arms warrior (`before-enc1-players.txt`) | < 1 % | no |
| Gear and stats | item level median 325.0 | median 325.5; primary stat 2-7 % under the reference player's (Arms 2856/2995, Retribution 2474/2620, Arcane 3373/3518, Feral 2427/2631); secondary stats within the same band; trinket on-use casts present (Empowering Venom, Voracious Heart of Ula'tek, Font of Venomous Rage, Freightrunner's Flask) and procs present (Venomcursed, Might of the Void, Rune of Burning Haste at retail rates) | about 6 % | no |
| Fight-specific player buffs | Fury of the Dead (above); no journal spell of the encounter raises player damage or the twins' damage taken (Envenomed 1310360 raises Caustic Deluge damage taken by players) | - | - | - |
| Per-spec rotations | - | Warlock-Demonology 0.14, Druid-Feral 0.19, DeathKnight-Unholy 0.32, Warrior-Arms 0.44, Priest-Shadow 0.47 of the reference player (pull 1 per-spec table) | the rest, about 45 % | no (slice i1712i holds Balance, Demonology Implosion, Wild Thrash, Comet Storm) |

## Changes

- `BotDungeonMgr::TakeEntryQuestsAtEntrance` and `BotStageMgr::StepClear`: a `cleared` group, standing at the entrance,
  takes the map's `bot_instance_entry_quest` quests from the giver within 60 yd through the core's quest calls before it
  is placed past the cleared bosses; the action reply reports `entry quests rewarded N`.
- `BotTargetPlan::Plan` (`MeleeAddGapYd` 10, `Party::AddShield`): a priority add whose body lies more than 10 yd from every
  damageable boss's body, in an encounter whose adds do not shield the boss, is the ranged dealers' focus; the melee
  dealers stay on the bosses (split between them as before). Nek'zali's Echoes of Jawae (the `shield` aura) keep every
  dealer. Unit test `tests/game/BotTargetOrders.cpp` (not built: the slice build has `BUILD_TESTING` off).
