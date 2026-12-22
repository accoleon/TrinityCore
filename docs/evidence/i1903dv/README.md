# i1903dv: Sentinel of Winter (DungeonEncounter 3208, creature 244100) against 24 logged runs

Offline round: no party was staged and nothing below "Expected numbers" was measured on our server. References: the 24 stored
runs +2 to +25 (`ref-timeline.txt`); positions from the runs with resource events (`ref-geometry.txt` and the other `ref-*.txt`).

## Ability table

Times are seconds from the pull; "before" is the script at 75e66390504.

| ability | retail (logs) | before | now |
|---|---|---|---|
| cycle | 63.1 s | 62 s | 63.1 s |
| Glacial Torment 1235548 / 1235549 | cast begins 7.0 (1 s cast); 3 targets; tick at once, then every 2 s for 16 s; dispellable (magic), not interruptible | the same | unchanged |
| Raging Squall 1235623 / 1235635 | begins 13.0 (3 s cast); one impact per player at its position at the cast's begin, landing at the cast's end; 11 hits in 260 impacts; each leaves a Raging Squall 244696 | one impact on a random player's position at the cast's end | one impact per player at its cast-begin position |
| Raging Squall touch 1235641 | 9 hits in 24 runs; 4 yd | 4 yd plus both combat reaches | 4 yd centre to centre |
| Shattering Frostspike 1235783 / 1235795 | begins 25.2 (3 s cast); two Fractured Shivercores 1.0 s after the cast ends, 15 yd from the boss at right angles to its facing (36 of 36, `ref-core-axis.txt`), pulled in by quarters at the arena's edge; 2 hits in 102 | on two random players at the cast's end | as retail |
| Winter's Shroud 1235829 | 4 s cast, interruptible; first 2.0 s after the core appears; again as soon as a cast ends, 4.0-6.9 s after an interrupted one | first at 1 s, then every 8 s | first at 2 s, back to back; a refused cast is tried again after 1.2 s |
| Snowdrift 1234314 | at a dead core, 5 yd; gone when the Frozen Tempest ends | stayed for the whole fight | removed at the Tempest's end |
| Rimeshatter 1263585 / 1263590 | circle of 5 yd within 10 yd of the dead core, 6.0 s; hits the players inside | missing | scripted (areatrigger 40313) |
| Rime Detonation 1263597 | when a Rimeshatter hits nobody: every player, 4 s root (4 of 24 runs) | missing | scripted |
| Frozen Tempest 1235656 / 1235658 | begins 50.6 (4 s cast), 9 hits on every player over 8 s; eye 10 yd | begins 50 | begins 50.6 |
| Frozen Tempest outside the eye 1297749 | while more than 10 yd from the boss | the same | unchanged |
| Blizzard's Wrath 1236289 | every 1.5 s while a player stands past the blizzard's edge round the arena (`ref-blizzard-edge.txt`) | missing | scripted from the edge polygon |
| melee | every 2.0 s | 2.0 s | unchanged |

Damage per hit scales with the spell data and the level multiplier at every logged level, so no spell damage was changed.

Blizzard's Wrath is the arena's edge, not Harsh Winds: it starts and ends as a player crosses the edge, mostly the tank against
the north wall.

## Harsh Winds (item 1361)

- Settled: Harsh Winds follows Sheltered's removal by a median 0.07 s, so our immediate removal is right.
- Settled and fixed: no player inside The Winter Squall's Harsh Winter (1309964) took Harsh Winds while a wind blew (4 runs,
  `ref-winds.txt`). `instance_den_of_nalorakk.cpp` no longer applies it there, and the storm is offered to the bots as a shelter
  while the Squall fights.
- Open: the dream grass and the Loa Speaker Nanea line; the logs do not show them.

## Reference play against the guide

| ability | reference party | guide before | now |
|---|---|---|---|
| Raging Squall | stacked at the cast (median largest distance between two members 9 yd), everyone walks off (median 9.4 yd at the impact) | a tip | `hazard 1235623 cast_spots 1235635`; tornado reach row |
| Fractured Shivercore | killed 8.5-30 s after it appears, 0-3 completed Shrouds a run | `kill_first` | `priority 244759` in the encounter block, which replaces `kill_first` while the policy is engaged |
| Rimeshatter | usually one member stands in it, the healer or the tank | nothing | `soak ... areatrigger`, one member |
| Frozen Tempest | 2-9 yd from the boss, often in a Snowdrift | nothing | two `soak` lines: walk in during the cast, stand in the eye for the storm |
| Frozen Tempest cooldowns | Healing Tide Totem, Spirit Link Totem, Aura Mastery, Rallying Cry, Darkness from 2 s before to 9 s after the cast's end (most runs +18 to +25) | nothing | `raid_cooldown 1235656 from 0 to 8000` |
| arena edge | the tank holds the boss at the north wall (4572,-5181) for the Frostspike, so one core appears 0-7.5 yd from the boss | nothing | `arena 4582 -5210 radius 29` and a `bot_boss_arena` row; the wall hold is open, see below |

`den-of-nalorakk.guide.diff` is the change to `dungeon_guides/den-of-nalorakk.guide`; the committed SQL is compiled from the
patched guide (sha256 43bd8fcf4243...). The compile read the slice's world DB (`--db`): the default snapshot lacks spawns
12197000-12197007 and 12197020.

## Expected numbers at +24 (for the combined run)

| check | expected |
|---|---|
| cast begins (from the pull) | Torment 7.0, Squall 13.0, Frostspike 25.2, Tempest 50.6; then +63.1 s each; +/-1.5 s |
| per full cycle | 1 Torment on 3 targets, 1 Squall with 5 impacts (one per living player), 2 cores, 2 Rimeshatters unless the Tempest's end removes one, 1 Tempest |
| Raging Squall impact hits | at most 1 in 10 impacts (retail 11 of 260) |
| Shattering Frostspike hits | at most 1 in 20 cores (retail 2 of 102) |
| core position | 15.0 yd from the boss at 90 degrees, or 11.25 / 7.5 / 3.75 / 0 yd at the edge |
| Shroud completed | 0-3 a kill |
| Rime Detonation | 0 a kill (retail 4 of 24 runs) |
| Tempest hits | 9 per player per cast |
| kill time | reference 223.8 s; band to 280 s |
| deaths | 0 |

Unmitigated damage per hit, band 0.75-1.33: Glacial Torment tick 518k, Frozen Tempest hit 296k, Rimeshatter 473k, Blizzard's Wrath
1481k, Shattering Frostspike 2964k, melee on the Brewmaster 2300k. Estimated from other levels, not logged at +24: Raging Squall
impact 2.1-2.7M, tornado 1.0-1.2M, Winter's Shroud 0.77M, outside the eye 0.76-1.1M, Rime Detonation 1.25M.

Damage taken by the +24 party in its 223.8 s: Frozen Tempest 24.5M, Glacial Torment 10.3M, melee 69.6M, Blizzard's Wrath 4.1M,
Shattering Frostspike 1.6M, Rimeshatter 1.6M.

## Starting a +24 pull at the boss

`cleared` does not work with a keystone start. `HandleStartChallengeMode` (`MythicPlusHandler.cpp`) refuses the keystone when any
boss state is DONE or the lock has a completed encounter, `cleared 3207` sets that state before the key, and the keystone lane also
needs a Font of Power near the party (`no_font`, `BotKeystoneOrders.cpp`), which stands at the entrance. A `cleared` party would
pull at Mythic, without the +24 scaling.

`.bots atboss` runs after the keystone start and is the way in: `sentinel-key24.stage`, then `sentinel-atboss.stage`. It goes to the
first boss not DONE, so The Hoardmonger's state has to be DONE first. No `.bots` command does that. The core's console command
`instance setbossstate` does, but a slice may use it only when its task's Staging block lists the line. Neither file has been run.

## Open

- The bots do not hold the boss at the north wall for the Frostspike: that needs the `tank_at` guide line of the held slice i1903dm.
- In the eye a bot ignores hazard escapes (a soak outranks them), a passing tornado included.
- The edge polygon is read from where players gained and lost Blizzard's Wrath; between those points it is straight lines.
