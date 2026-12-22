# i1903jf: merge round H (item 1903, Den of Nalorakk, map 2825)

Base 130434f8b26 (slice/i1903jb's last commit that changes code or SQL). No party run here.

## Merges

| commit on this branch | what | conflicts |
|---|---|---|
| merge | slice/i1903iy db30022df18 (Sentinel of Winter) | `tests/game/BotHazardEscape.cpp`: both sides' tests kept |
| merge | slice/i1903iz 2286bdc72ab (cooldown and defensive planners) | none |
| merge | slice/i1903ja aa00def7ad3 (enemy timings, SmartAI cast checks, swing timer) | none textual |
| 2bb0a8742f2 | i1903ja's four world files take ids `2026_12_22_03` to `_06`, same order (`_02` was the tender pair's) | - |
| 4745df31a01 | comment change in `2026_12_22_02_characters_..._route_pull_15.sql` so the updater applies it again | - |

**Route pull 15 and the encounter guides file.** `2026_12_18_02_characters_bot_encounter_guides_generated.sql` deletes and writes every
`bot_dungeon_route_pull` row and names 11000591 at Den keystone pull 15; `2026_12_22_02_characters_...` corrects it to 11000566.
slice/i1903iy changes the guides file, so on a database that already has both the updater re-applies the guides file alone and pull 15
goes back to 11000591 (read so on this slice after the first build). The comment change re-applies the update after it. A database that
takes both files for the first time gets them in name order. Any later change of the guides file does this again: the lasting fix is to
name 11000566 in the guides' source (not done; the guides file is kept as slice/i1903iy's).

Generated SQL: `compile_dsl.py --migration` and `compile_boss_events.py` changed nothing (the merged files are current).

## Checks

`merge-checks.txt`: offline tests from a new directory (749865 assertions, 782 cases), the four rotation tests, `--verify-migrations`,
`--check-engine`, teardown, event-log schema, migration check, boot (Missing name, FATAL, ASSERT 0; no DBErrors.log line naming a changed
creature or spawn), and the database read back: Tender 11000591 spawnDifficulties 1,2,205; the four casters' six rows with flag 0x1000;
run speeds 241808 1.14286, 241874 and 241876 1; `tank_at` 3208 idx 1 at (4576, -5234); 11 encounter policies, 76 rules, 0 dropped.

Wave (`wave.txt`): four +20 parties staged from `../i1903ea/den-key20.stage` (suffixes xa to xd), read about 5 minutes after the
last was staged: all four on The Hoardmonger step, 5 to 6 pulls and 26 to 36 kills each, 0 deaths, worldserver not restarted,
Missing name, FATAL and ASSERT 0. Bots deleted with `delete.stage`.

## Rules that decide the same thing

Read: the diffs of slice/i1903iy and of slice/i1903iu in the shared files and every caller of the hazard rules they add. The shared
files were not read end to end.

1. **Whether a landing may lie in a creature's cast area.** `BotAI::UseWalkAbility` (`BotAIEncounterWalk.cpp`): a charge asks
   `BotHazard::LandsInCastArea` (slice/i1903iu; the boss's cast areas count), a leap to a point asks `EncounterSpotHazardAhead`
   (`BotAIInternal.cpp`), which skips the encounter's boss entries' areas round itself. Both refuse with `landing_hazard`. So a leap may
   land in a boss's cast area that a charge or a rotation cast (`BotRotationMgrDsl.cpp`, `lands_in_cast_area`) is refused.
2. **A wandering creature that stays about its place.** slice/i1903iy makes it ground to walk round (`LastingGround` for the soak walk,
   the melee walk, `LegRoundGround`; `WithoutStayers` at the soak and melee posture gates). `BotAI::WalkPastWanderers`
   (`BotAIEncounterWalk.cpp`, the encounter's moves: arena, walk out, stand, tank swap) still asks every wanderer and answers with its
   own side leg or a wait of up to 3 s. The hazard escape's spot gate (`BotAIHazard.cpp`, `blockedSpot`) also counts stayers, which fits
   its straight walk.

No clash found between slice/i1903iu's stay-for-prison and slice/i1903iy's walks: the stay applies to a cast area (a trigger spell from
a creature), which is not in `LastingGround`, and a wanderer's reach is not a cast area.

## Slice configuration left for the party run

`configs/bots.d/bots.conf`: `GatherMaxCreatures = 10`, `GatherLearn = 0`, `KeystoneForces = 1`, `ForcesLeaveOut = 0`,
`OverlapPullYards = 80`, `WalkOnLeftoverSeconds = 4`, `Bot.Perf.Enable = 1`, `Bot.AutoLogin.Min = 0`, `Max = 1`.
