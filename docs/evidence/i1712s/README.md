# Item 1712: melee stand spot on The Twin Fangs (3421, raid finder)

Slice `i1712s`. Each wave is concurrent raids composed by `mkwave.py` (copied from `../i1712p/`, two-letter suffixes):
vNkXcCVTYx2p8BZD#1 three times + YrXcwT3CxzbGtPQg#6 (`finder 3316`, `cleared 3470`, `worldstate 31740 5`); the after wave
adds Nek'zali 4FPYv9xTKHgcLfrM#2 and T39wyHdYvPLpJMRG#43. Each wave's bots were logged out (`park-*.stage`) before the
next restart.

| wave | build | pulls |
|---|---|---|
| before | bots 5b4190a378 (the fix's file checked out at its parent) | 1 2 3 4 |
| after | c23c5bd374 (`BotSpotPicker::MeleeGround`) | 5 6 7 8; Nek'zali 9 10 |

Files: `melee-before.txt`, `melee-after.txt` (`melee.py`: per melee player active %, melee-range out_of_range rows/min,
white swings/min, melee_gate stand/spot rows; pooled per spec), `melee-nekzali.txt` (pulls 9-10) beside
`melee-nekzali-i1712r.txt` (i1712r pulls 13-14, the same rosters on the base), `dk-activity.txt` (`../i1712r/dk.py`,
pulls 1 2 3 5 6 8), telemetry per pull `before-enc<N>`/`after-enc<N>`/`nekzali-enc<N>` `.txt|.json`
(`telemetry encounter N --ref`; Nek'zali against its own roster's reference), `after.check` + `after-check.txt`,
`RAW-WINDOWS.md`.

## Cause

The two distances in the i1712r trace are one position in two measures: `distance 36.27` of the out_of_range row is the
centre-to-centre 3D distance `Spell::CheckRange` uses (`CastOutOfRange`, BotRotationMgrTick.cpp:325, mirrors it); the
`cast_distance 6.77` of a landed cast is `WorldObject::GetDistance` (centres less both combat reaches: 36.27 - 28 - 1.5).
Festering Strike 85948, Soul Reaper 343294 and Vampiric Strike 433895 have SpellRange 2 (Combat Range, melee flag):
`Unit::GetMeleeRange` = 1.5 + 28 + 4/3 = 30.83 yd. Scourge Strike 55090 (the cast the Vampiric Strike override goes
through) and Death Coil 47541 have SpellRange 4 (30 yd + both reaches = 59.5 yd), so they land where Festering Strike
cannot. The range check is right; the stand is wrong.

The stand: the twins stand in the venom (z 464.55), 3.85 yd under the platform (z 468.4); behind them is a 20 yd drop to
z 444.8. The chase to the spot behind the boss walks off that ledge, the melee gate refuses it (`ledge_drop`) and
`BotAI::MeleeGatePick` (BotAI.cpp) tests the ring at melee reach (28.75 yd) round the boss. It took a ring point only
within 3 yd of the boss's feet (`std::fabs(z - target z) <= 3.0f`); every platform point is 3.85 yd up and every point
over the pit has no ground within 10 yd, so the ring had no candidate (`tested 0` in every row) and the gate held the
bot where its refused chase stopped, 33-36 yd from the boss centre. The damage dealer's melee spot
(`BotAI::UpdateStandSpot` path at the `dps_spot_none ... candidates 0` rows) used the same 3 yd filter.

## Fix (c23c5bd374)

`BotSpotPicker::MeleeGround`: the ring point's ground within 3 yd of the victim's feet as before, else a floor above it
(searched from the height at which the point is still in melee reach) from which the bot reaches the victim in 3D
(`Unit::IsWithinMeleeRangeAt` less 0.5 yd). `MeleeGatePick` and the melee spot picker use it; the ledge rules
(`z >= target z - 1.5`, `MeleeGateReaches` path and drop test) are unchanged, so no spot is under the boss's floor.
On the twins the platform points are 29.0 yd (3D) from the boss centre.

## Results

melee_gate rows on the twins: before 68 `stand` (no spot), 0 `spot`; after 0 `stand`, 154 `spot` (victim_yd 29.0-29.2).

| spec (n) | active % before -> after | melee-range out_of_range rows/min before -> after | standing (not moving) rows/min |
|---|---|---|---|
| Arms (4) | 90.5 -> 94.0 | 3.61 -> 6.93 | 1.27 -> 0.94 |
| Enhancement (7) | 84.5 -> 92.4 | 4.69 -> 2.64 | 1.45 -> 0.62 |
| Feral (3) | 72.4 -> 79.6 | 12.74 -> 2.27 | 3.85 -> 0.19 |
| Unholy (3) | 62.7 -> 65.3 | 3.03 -> 2.55 | 1.22 -> 1.05 |
| Retribution (16) | 86.2 -> 89.6 | 0 -> 0 (no rows from its rotation) | - |
| Protection Warrior (6) | 94.1 -> 92.7 | 2.11 -> 1.56 | 0.14 -> 0 |
| Guardian (4) | 94.7 -> 96.7 | 3.69 -> 3.37 | 0.28 -> 0.14 |
| Protection Paladin (1) | 94.1 -> 96.6 | 0 -> 0 | - |

Rows are rate-limited (one per spell per 5 s). The rows left are mostly `moving: true` (walking to the next victim or out
of a hazard); the standing ones fall at 165-200 s, when Vexhul moves to the west pool (605, 2).

Kill time / raid damage (vNkX reference 160.2 s, 3418.1 k/s): before 211.9 / 2589.0, 210.1 / 2611.6, 217.5 / 2522.6,
212.6 / 2580.0 (median 212.3 s, worst 217.5 s); after 204.8 / 2678.1, 211.3 / 2596.6, 204.8 / 2678.7, 211.5 / 2594.3
(median 208.1 s, worst 211.5 s). Deaths on the twins: before 6 (Eternal Venom 1303196 x3, Toxic Fumes 1294976, Caustic
Deluge 1289994, Stone Breaker 1310371), after 0. Nek'zali: 135.8 s / 2275.0 k/s (4FPY ref 137.0 s, 2251.8 k/s) and
227.9 s / 1448.0 k/s (T39w ref 204.9 s, 1587.8 k/s), against 135.0 / 2287.5 and 224.0 / 1472.6 on the base in i1712r.

## Open

- Unholy stays idle ~30 % in short gaps (windows over 8 s: 1 per pull -> 0; `dk-activity.txt`): the long out-of-reach
  windows are gone, the rest is not range.
- Arms melee-range rows while moving doubled (2.68 -> 5.77/min): more walks to picked spots on target switches.
