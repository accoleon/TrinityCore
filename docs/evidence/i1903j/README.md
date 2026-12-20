# i1903j - Nalorakk Mythic: reach escape before cover, tank holds from the arena centre's side (item 1903)

## Changes
- `BotAICover.cpp` `UpdateEncounterCover`: while the covered cast's first hit is more than 1.5 s away (`hitInMs`, the cast's
  remaining timer, else the announced window's end less its slack), a member standing inside a still creature's reach
  (`BotHazard::Hazard::ReachEntry`, `Inside`) gets `false` from the cover, so the hazard escape (rank 7) runs. Cover slots are
  placed outside every reach (centre distance >= reach + both combat reaches + 0.5 yd), turned along the arc in 0.15 rad steps
  (the tank's line does not turn); no clear slot: the old floor-only slot. Round 2 reads reaches always (round 1 only until the
  hit was near, so the slot snapped back into a reach for the last 1.5 s of the window).
- `BotAICover.cpp` `UpdateTankCoverHold` (called after `UpdateTankHomeOrder` in `BotAIMeleeGate.cpp`): a tank holding a boss of
  an encounter with a cover rule and an arena (`bot_encounter_arena`) stands on the arena centre's side of the boss.
- `bot_encounter_arena` row for 3209: centre (4992, -4850) radius 45, in the generated SQL; the guide diff for the root repo
  is `den-of-nalorakk.guide.diff` (`arena 4992 -4850 radius 45`). The centre is estimated from the kill point (4998.9, -4852.4),
  the Vine Door (4954.7, -4853.3) and the Slam spots (5000-5004, -4850..-4856); the floor edge was not measured.

## Round results (3 copies in parallel, stage i1903g/den-nalorakk-mythic-x3.stage, run_id 2 = round 1, 3 = round 2)
| copy | kill | Onslaught cover (hits with all living behind) | Slam hits | deaths | Spectral Slash share (hits) |
|---|---|---|---|---|---|
| r1 d (enc 1) | 93.8 s | 3/3, 3/3, 3/3 | 1, 1, 1 | none | 28.9 % (34) |
| r1 e (enc 3) | 93.9 s | 3/3, 3/3, 1/3 (4/5 ticks) | 2, 1, 1 | none | 35.4 % (40) |
| r1 f (enc 2) | 96.8 s | 3/3, 3/3, 3/3 | 1, 1, 2 | none | 29.5 % (26) |
| r2 d (enc 4) | 90 s | 3/3, 3/3, 3/3 | 1, 2 | none | 32.5 % (43) |
| r2 e (enc 5) | 84 s | 3/3, 3/3, none (ended) | 1, 1 | none | 14.1 % (10) |
| r2 f (enc 6) | 95 s | 3/3, 3/3, 3/3 | 1, 1, 1 | none | 45.4 % (44) |
Reference: 2.2 %, kill 220.7 s (every kill is "faster than the reference": a +24 with adds; not comparable).
Check (`nalorakk.check`): 6 of 7 pass, `Spectral Slash 1255577 on <= 6` fails (20 casts r1, 18 r2). No death, every Onslaught fully
behind except r1 e's third (one member) and r2 e's third (the boss died first), Slam hits <= 2: met. **Spectral Slash share <= 10 %: not met.**

## What the round shows
- Slashes at +21-24, +49 (right after a cover window ends) fell in round 2 (the slot-in-reach snap-back); `round2-spectral-slash.txt`
  now lists mostly mid-fight hits at +35, +44, +52-56, +65-68, +74-80, +84-90, 5-8 yd from the dropped Echo (the Echoes walk
  to Zul'jarra during Fury of the War God and stand where members were). The preceding events are `avoid.hazard ground/ring`
  and `reach_seen`: the member leaves an Echoing Maul / Echo ring and the escape or the posture walk takes it into another
  Echo's reach (39 `least_bad` choices in round 2, 18 with `safe 0`; a still creature's reach weighs 0.5 in the score).
- Slam spots stayed within 9 yd of each other (5004.5 -> 5000 -> 4995.6 in the worst copy), against 10+ yd west in the i1903g
  round; the tank cover hold fired (38 `tank_cover_hold` events in round 2).
- Catch2: `tests/game/BotEncounterCover.cpp` builds and passes (42 assertions, 5 cases; configure `-DBUILD_TESTING=ON
  -DSCRIPTS=none -DTOOLS=0` in /build/.dev-loop-tests of wow-i1903j-builder, `make game/BotEncounterCover.cpp.o`, link with
  `_deps/catch2-build/src/libCatch2Main.a libCatch2.a`). `tests/game/BotHazardEscape.cpp` compiles but cannot link standalone:
  `BotHazard::ScoreSpotDepth`, `IsEscapeSpotSafe`, `ChooseEscapeSpot`, `SweepEscape`, `GetEscapeKindName` are defined in
  `BotHazardMgr.cpp` (inside the game library). The `tests` target as a whole still fails to compile:
  `BotGuideMgr.h:592` `unknown type name 'ObjectGuid'` (header not self-contained). No test for the new cover code (it reads the
  live creature list); the geometry helper is unchanged.

## Next
- The remaining Spectral Slash share is a walk into a still Echo's reach from a ring escape or a posture/chase walk, not the
  cover. Make the hazard escape treat a still creature's reach as a hard shape when a spot outside exists (the spots are
  `safe 0` only because of 12 Echoes; weigh the reach by how many Echoes overlap), and make the walk-to-posture
  (`StandWalkDest`, `EncounterMoveTo` hazards) detour round a still creature's reach, not only ground hazards.
- Confirm the arena centre and radius against the floor (the guide diff is a proposal; the root guide is not edited here).
