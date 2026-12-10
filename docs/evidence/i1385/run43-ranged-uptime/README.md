# Run 43: ranged bots' time not casting at Nek'zali the Soulcoiler (raid finder wing 3316)

Slice `slice-i1385-r43`, based on `slice/i1385-tier-land`. Rosters: `wing1-qu.stage` and `wing1-pu.stage` (run 41's
`wing1-tier.stage` under fresh suffixes; `stage-library check`: the one `role` finding every finder roster has).

## What the trace showed

- **No-target time was a measuring artefact.** `run31-caster-rotations/casting_loss.py` starts every bot with no victim
  until its first `target assist` row; the pull's engage writes none, so the first 50-53 s on the boss counted as
  "none". `casting_loss.py` here seeds the victim from the bot's first ranged posture or encounter stand row. Run 38
  re-read: Argyllcr and Kozalcr none_s 53 -> 0, boss_s 108 -> 160 (they cast 7-13 times per 10 s in that window).
- **The stand walk into casting reach was cut every 1-2 s.** In run 38 the Elemental shaman stood 64 yd from the
  Echo of Jawae for 50 s (zero casts 110-160 s): `UpdateStandSpot` picked a spot 27 yd away every 2 s and the bot
  never got there. Causes, from the new `spacing posture stand_walk_end` row:
  1. The walk from the ranged arc to an Echo or a Restless Amani crosses the Soulcoil Well's no-go disk;
     `BotEncounter::DetourFor` sends the point move to a rim waypoint, the move ends there (`active_type` 20,
     `left_yd` 15-25), and the stand only walked on after its 1.5 s miss grace and a new pick: ~5 yd per 2 s.
  2. A cast-time spell started in the tick the walk was installed (the point move's spline launches at the motion
     master's next update, so `isMoving` is still false) and its face hold stopped the walk (`casting 1`,
     `face_hold 1`, `walked_ms` 6-11).
- **Fix** (`BotAI.cpp`): a walk that ends short of its spot with nothing else moving the bot goes on at once to the
  spot (next detour leg, up to 8 legs); the rotation starts no cast that holds the bot in place while that walk's
  point move is the active one (`BotAI::IsStandWalking`, gate `stand_walk`; instants still go out); a damage dealer
  keeps the walking add `EncounterSpreadPick` gave it for 5 s while the add carries its barrier and stands in casting
  reach (the split moved with every step of the adds: run 38's Elemental switched Restless Amani 15 times in 20 s).
- **Movement casting** (`dsl/native/`, migration `2026_12_09_16_characters_bot_rotation_movement_casting.sql`):
  Devastation casts Hover 358267 while moving; Disintegrate and Living Flame run under it (aura 330, class mask 4:
  Disintegrate's mask 77 and Living Flame's 132 hold the bit; `Unit::CanCastSpellWhileMoving` and the channel's
  movement check at `Unit.cpp:3207` honour it). Elemental casts Spiritwalker's Grace 79206 while moving.
  Encounter 3: Hover 11 casts, Disintegrate 38, Spiritwalker's Grace 4.

## Pulls

| file | what |
|---|---|
| `pull-encounter-1.txt` / `.json` | encounter 1, roster `qu`, first fix only (commit 219987b4fa): kill 403.0 s |
| `pull-encounter-3.txt` / `.json` | encounter 3, roster `pu`, fresh instance, both fixes and the rotations (commit 0e9c3399df): kill 317.7 s |
| `casting-loss-encounter-1.txt` / `-3.txt` | `casting_loss.py` over the 11 ranged damage dealers |

Encounter 2 is roster `qu` re-pulling in its old instance after the restart, ended by logging that roster out: not a test.

## Ranged out-of-range refusals (11 ranged damage dealers, `cast_refused` SPELL_FAILED_OUT_OF_RANGE rows)

| target | encounter 1 | encounter 3 |
|---|---|---|
| Echo of Jawae | 244 | 144 |
| Nek'zali the Soulcoiler | 184 | 8 |
| Restless Amani | 595 | 385 |
| total | 1023 | 537 |

Run 38 (Argyllcr / Kozalcr): 84 / 66. Encounter 3 (Argyllpu / Kozalpu): 57 / 47.

## Active time (`--wcl` active%), encounter 3

Arcane 91.5, Marksmanship 95.5, Frost 84.4, Balance 81.9 / 81.0 / 78.6, Affliction 72.3 / 72.3, Devastation 70.6 (run 38: 66.0),
Elemental 68.6 (run 38: 60.8), Beast Mastery 60.4. No-target time 0 s for every ranged bot.

## What is left

The Restless Amani walks: 194 stand walks to an Amani ended, 153 of them more than 3 yd short of the spot (the add
walks on and the spot was picked at its old position; a barrier broken mid-walk ends it too); 385 refusals remain.
Elemental and Devastation stay under 80% active.
