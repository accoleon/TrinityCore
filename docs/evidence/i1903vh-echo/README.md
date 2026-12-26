# Den of Nalorakk, Nalorakk's Echoes: why Spectral Slash kills a melee member, and 28 kills without a death

Wave: 28 parties at +21 (`round1.stage`, `round2.stage`: 7 of route `blood` and 7 of `log-22980036` each) on commit db76dfd0c80, from after Loa Speaker Nanea to the boss's death.
Raw data: `RAW-WINDOWS.md`. **Result: pass**; what the wave does not show stands under "Limits".

| check | asked | wave |
|---|---|---|
| deaths by Spectral Slash | 0 in 28 | 0 |
| deaths by anything, wipes | at most 1, 0 | 0, 0 |
| touches a member and minute | 0.75 to 1.33 of the logs' 0.032, or the reason | 0.004, 0.14 of the logs; reason below |
| Nalorakk, median | 200.6 s or less | 192.1 s (175.2 to 211.8); round 1 195.4, round 2 189.8 |
| stalls of 1000 ms and more | counted | 12, all between seconds 1 and 18 of a key of round 1, none in a fight |

## What Spectral Slash is

It is no series of strikes. An Echo that has settled (2.1 s) puts a stack of a 12 s effect on whoever comes within 3.0 yd, which ticks at once and every 2 s, and throws the member about 10 yd.
"Four hits in 6 s" are ticks. A second touch adds a stack, and the throw carries a member into the next Echo when they stand 8 to 10 yd apart (`tables/logs-slash.txt`, `touches-before.txt`).

The core agrees with the logs: reach, first tick, period and throw; a tick takes about 38 % of maximum health at +21, the logs show 41 % at +20 and 43 % at +24. `boss_nalorakk_loa_of_war.cpp` is unchanged.
`damage_taken.original` is written after the target's reductions, so the raw values cannot be laid beside the logs' unmitigated ones (`readers/raw.py`).

## Causes, by what they brought

1. **Sent back through a row of Echoes** (both deaths, the i1903uq Rogue and the i1903ul Arms Warrior). The walk margins closed every gap under 9 yd, so the chase went straight through
   (`walk_cross`), and Charge led through an Echo. 4 of 14 touches were such walks, 5 the throw into the next Echo.
2. **Echoes dropped too close**: nearest other Echo to a drop, median 9.8 yd against 11.3 in the logs; others within 10 yd of a drop 0.98 against 0.26.
3. **The escape's own straight way enters another Echo**: 5 of 14.
4. **Alter Time returns the Arcane Mage onto its own Echo** (i1903uh only, about 8 of 12 touches there). Not corrected: no such spec in this wave, and the hold rules of defensives are i1903vi's.

## Changes

- A way through the gap between two such creatures, just out of their reach, is tried before a way straight through (`BotGroundWalk`, `BotAI::WalkPastGround`, `EscapeBetweenTouches`).
- Charges and leaps that lead through a touch are refused, as a walk ability and in the rotation (`BotHazard::ChargeMeetsTouch`, gate `meets_touch`).
- Drops keep 10.5 yd between two such creatures where the floor allows (`BotDropPlan::OpenGapYd`, `ClosedCost`).
- Group blocks of a stage file that follow one another are placed together: 14 keys began within 16.4 and 6.5 s, 51 s before.
- `BotHazardMgr.h` and `BotBurstOrders.h` declare what they name; without that the unit tests did not compile at the base.

## Before and now

| | i1903uq, ul, uw (36 kills without a stall there) | wave (28) | logs |
|---|---|---|---|
| touches | 14 | 2 | 15 in 36 fights |
| of them crossing walk / thrown on / escape / own Echo | 4 / 5 / 5 / 0 | 0 / 0 / 1 / 1 | |
| nearest other Echo to a drop, median | 9.8 yd | 11.1 | 11.3 |
| others within 10 yd of a drop | 0.98 | 0.19 | 0.26 (+18 and up) |
| falls below 35 % a fight | 0.21 to 0.50 | 0.14 | not read |

The logs' players touch an Echo eight times as often as the parties do now. The Echo is not the reason: it strikes at the same reach and as hard. The members come near one less often: under 4.5 yd for
0.0 to 0.1 % of the time, the logs' melee 0.2 to 0.3 %; 5 of the logs' touches are on an Echo 2.2 s old or younger that the member dropped itself, one here.
All casts of all five around each touch are in `tables/casts-*.txt`: in the logs the member presses a defensive of its own within 8 s after 4 of 15 touches.

## Limits

- Deaths are rare: 2 Slash deaths in 36 kills before and 0 in 28 now is p 0.31, all deaths 3 in 36 is p 0.17, fights with a touch 6 of 36 against 2 of 28 is p 0.23 (`tables/rate.txt`). i1903uw alone had 1 touch in
  14 kills without this change. That the causes are gone shows in the kinds of touches and in the distances, not in the death count.
- World updates: median 1 ms, 95th percentile 39, maximum 1130 (as round 1's keys began). Updates a minute were read in round 2 only; one minute of its fights has 6749, under the 8500 that i1903vc calls
  starved, longest update in it 78 ms. Round 1's were not asked. Without round 2 the median is 195.4 s.
- The parties are staged after Nanea with the cooldowns of whole keys; no whole key was played.
- `blood` keys read `over_time`: the stage sets the clock from the route's own log. It is no result of the parties.
- Open: the Arms Warrior of i17 escaped one Echo into another (Charge 0.1 s after the touch), the Elemental Shaman of i25 stood on its own Echo until it settled and fell to 35 %.
- The logs' health readings gave falls that cannot be right; no table of the logs' near deaths is kept.
- `tables/casts-logs.txt` lists "Defensive Stance" for members of every class at one second; those rows are not presses of theirs.
