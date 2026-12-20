# i1903g - Nalorakk Mythic: Spectral Slash reach, cover slot floor, least-bad weights (item 1903)

## Reference
`3209-dungeon-mythic-plus-nalorakk-Rq8vjW6TXLaMwYPA-1.{json,txt}`: the Nalorakk window (1433163-1653890 ms, first
Nalorakk cast/damage to the run's end; Nalorakk is defeated, not killed, so `boss_window` finds no death) of the stored
run Rq8vjW6TXLaMwYPA#1 (keystone 24), built by `ref3209-window.py` with wcl-ref's own `build`. `telemetry ... encounter N
--ref <that json>` reads it. Warcraft Logs files Spectral Slash damage under 1242953 "Echo of Nalorakk" (7 hits,
11.1 k/s, 2.2 % of damage taken): one application on one player, 2.5 s after the Echo dropped at that player's feet
(events query: applydebuff 1255577 at +8.5 s on the bearer of the Echo summoned at +6.0 s).

## Found (round 3 of i1903e, raw logs in $RUNTIME_ROOT/evidence/i1903e)
- Spectral Slash: `npc_nalorakk_echo` slashed the nearest player within 10 yd beyond both bodies (the Echo's combat reach
  is 4 yd: model 2 x display scale 2), so about 15.5 yd centre to centre; 49 slashes in 3 copies, measured distances
  11-15.9 yd. With up to 12 Echoes the arena has no spot outside every reach: the hazard escape logs `least_bad` with
  `safe 0`.
- Copy e Onslaught 4: Kukokarne's cover slot (4956.5, -4838.7) has its floor at z -64.7 (the cover's -23.4): past the
  west ledge; the healer stood 11 yd short of it for every tick (`encounter.move why=cover dest_z -64.68`).
- Copy f Slam 3: the melee's hazard escape had `safe 0` and `least_bad` took a spot inside the Forceful Slam to leave an
  Echo's reach (score 2003 -> 1006: one shape left, the slam), then the melee posture walked them back to Nalorakk.

## Changes
- Spectral Slash at touch reach: 2 yd beyond both bodies, first look 2 s after the Echo stops, every 500 ms, 12 s gap;
  `bot_hazard_creature_reach` 247301 reach 10 -> 2 (the migration edited in place, re-applied by the updater).
- Cover: a slot whose floor is more than 3 yd from the cover's moves in toward the cover, then onto the line.
- Least-bad score: a still creature's reach shape weighs 0.5 (REACH_SHAPE_WEIGHT); Catch2 case added in
  `tests/game/BotHazardEscape.cpp` (not built: see Next).

## Round 1 (c6b35683990, run_id 2, copies d/e/f = i1/i2/i3; barrier-table.txt, encounter-N-ref.txt/.json, nalorakk.check.out)

| copy | kill | Onslaught cover (hits with all living behind) | Slam hits | deaths | Spectral Slash share (casts) |
|---|---|---|---|---|---|
| d i1 | 149.8 s | 3/3, 3/3, 3/3, 0/3 (Saedragliaxd dead), 5th none | 1, 2, 2, 2 | Saedragliaxd, Spectral Slash 1:51 | 28.8 % (9 casts) |
| e i2 | 125.3 s | 3/3, 3/3, 3/3, 3/3 | 1, 2, 1, 1 | none | 20.4 % (6 casts) |
| f i3 | 128.1 s | 3/3, 0/3, 0/3, none | 2, 1, 1, 1 | Tuflashorf 1:14, Tretrarreisf 1:42, Spectral Slash | 36.1 % (19 casts) |

Reference: Spectral Slash 2.2 % of damage taken; kill 220.7 s at keystone 24 with the Bonded Beasttamer pack in the pull
(our kills are faster than the band: the reference is a +24 with adds, not comparable in time). No Slam hit more than 2
(round 3: 4). The slash count fell from 49 to 34 but the share did not.

`spectral-slash-round1.txt` (`slash.py`): every remaining slash is a touch (distance 1.5-7.8 yd), and most fall 2 s after
an Echo drops (+11, +76-77.5, +101 s): the mark bearers stand on their own Echo because the cover window (opened 3 s
before Overwhelming Onslaught, which follows Echoing Maul by 8 s) and the melee chase (`move_ability` Charge) move them
there, and the cover move outranks the hazard escape.

Copy f Onslaughts 2-4: no one behind. The fight drifted west each cycle (Zul'jarra leaps 4 yd behind the tank; Slams at
x 4961, 4956, 4953, 4951); the tank stood on Zul'jarra's landing spot (0.6 yd, on Nalorakk's side), the others' slots
past the west ledge.

## Next
- Spectral Slash: the cover rule and the melee chase take a member standing inside a still creature's reach (its own
  Echo) and keep it there; the reach escape must outrank the cover move until the first hit is near, and a cover slot
  must lie outside still creature reaches (shift along the arc).
- Copy f: the tank holds Nalorakk with its back to the ledge, so the barrier lands off the floor; the tank should hold
  the boss with the floor behind it when a `cover` rule is next (the arena centre behind the tank).
- Catch2: `tests/game/BotHazardEscape.cpp` least-bad case is written, not built (the slice builder has no
  `BUILD_TESTING` configure; the whole tests target does not compile, per i1903e/unit-tests.txt).
- Guide: no change proposed; the Echo tips already say to stay out of an Echo's reach.
