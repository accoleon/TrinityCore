# Run 53: ranged dealers that stand still when the stand picker finds no spot (Nek'zali the Soulcoiler, raid finder wing 3316, DungeonEncounter 3470)

Slice `slice-i1385-r53`, based on `bots` (6b619e7a90). Rosters: run 49's Hero-track `wing1-mw.stage` under fresh suffixes
`nb`, `nc`, `nd`, `ne`, `nf`, `ng` (`stage-library check`: the one `role` finding every finder roster has; every stage
501/501 ok). `Bot.Raid.PartiesPerWing` was raised 2 -> 3 -> 4 -> 5 -> 6 in the slice's conf (`reload config`) so each new
roster got a group while the earlier ones held theirs. Every restart re-ran the earlier rosters in new instances (their
pulls are listed as re-runs below).

## Cause (run 48's rows)
Two separate faults put the bots on the raised ground west of the Soulcoil Well, and a third kept them there.

1. **A detour waypoint with no floor** (`cause-run48-wgmageqd-moves.txt`). `BotEncounter::DetourFor` settled every
   rewritten waypoint with `UpdateAllowedPositionZ`. The Latent Cultist rim point (154.5, -20.8) lies where the room's
   model has no floor at the bot's height, so the height came back as the terrain far below: `dest_z 0`. The order to it
   had no path (`path_type 8`, `path_yd` 525) and a straight spline of about 75 s down into the ground; the bot crept
   0.13 yd per 1.5 s along it and up the slope, from z 522.1 to z 531.5 (Wgmageqd, pull 5, 68.6-101.6 s). It ended on a
   navmesh island: `.bots navpath` from there searches 2 polygons and stops at the island's edge
   (`navpath ... status=ok|partial searched=2 npolys=1 ... gen : type=4`, this run).
2. **The island test against an unreachable tank** (`cause-run48-keelorqf-spots.txt`). `UpdateStandSpot` keeps a spot
   only when the walk from it back to the tank is complete. The tank Elrondqf chased a Restless Amani up the raised
   walkway (z 530-540) that the navmesh does not join to the floor, so every floor spot failed: Keelorqf on the floor at
   241.7 s, `island_rejected` 8 of 8. The follow then walked Keelorqf along its incomplete path towards the tank to
   (149.4, 16.1, 526.3), where every spot failed the same test against the boss (8 of 8 at 262-268 s).
3. **No way off an island.** From Wgmageqd's island no walk reaches any point (`pathed` 7-8, none kept, 0
   island-rejected), and the fallback walk towards the tank is incomplete, so the picker logged `dps_spot_none` every
   3 s for 176.6 s (`no-spot-run48-encounter-5.txt`). The encounter's arc stand (`UpdateEncounterRoleStand`) re-issued
   its move to the slot every tick; from the island that path stops at the edge (`path_type 4`), so the bot stood there.

Two more showed up in this run's pulls:
- the arc stand tested its slot's reach in two dimensions; a Restless Amani on the walkway is 7-10 yd above the floor,
  so a slot "in reach" was out of the spell's range (Keelornc, pull 9: 11.7 s of out-of-range refusals at its slot);
- a damage dealer whose skull-marked Echo of Jawae stood 98 yd from the party healer had no spot holding both
  (`passed 0`), and the fallback walked it to the tank on the far side (Kozalnd, pull 5: 15.1 s `dps_spot_none`).

## Fix (`src/server/game/Bots/BotEncounter.cpp`, `BotAI.cpp`, `BotAI.h`)
- `WaypointFloor`: a detour waypoint needs a floor within 2.5 yd up / 3 yd down of the bot. `HazardDetour` skips a rim
  point without one; `DetourFor` keeps the walk's own end when its waypoint has none (the way out of the no-go disk
  still takes the ground within 8 yd).
- `HazardDetour`: a side whose rim points another hazard blocks goes round on an outer ring, one disk radius further
  out, before the walker turns to the other side.
- `UpdateStandSpot`: a spot leads back when its walk reaches the tank, the target or the encounter's boss. A damage
  dealer with no spot holding both its victim and the party healer takes a spot holding the victim alone. A bot on a
  navmesh island (its own position leads back to none of them) steps straight, without a path, to the nearest point
  that holds and leads back, no higher than the bot and in sight (also tested 4 yd higher, over the island's lip). With
  no such point it walks to the island's edge first. A walking add with no spot at all is given back: the dealer leaves it
  for 10 s (`IsAssistTargetInReach`) and takes another add or the boss (`target stand_given_back` row).
- `UpdateEncounterRoleStand`: the slot's reach is three-dimensional. A bot whose path to its slot stops more than 5 yd
  short of it is handed to the stand picker. A straight walk off an island runs to its end before the arc stand
  paths the bot again.

## Result
`no_spot.py` counts `dps_spot_none` streaks over 10 s, island exits, hand-backs and orders over 5 yd off the bot's floor
or without a path. `still_out_of_range.py` and `stand_stalls.py` are run 48's and run 47's. The rows of
`still_out_of_range.py` for Restoration shaman, Preservation, Mistweaver, Holy and Discipline are damage spells refused
at the healer stand, as in run 48: no ranged dealer is in them unless named below.

| pull | roster, instance | binary | kill | `dps_spot_none` > 10 s | ranged dealer still > 10 s out of range | arc stand stalls | hand-backs | island exits |
|---|---|---|---|---|---|---|---|---|
| run 48 pull 3 | qf, fresh | 3fc3cf4fa5 | 283.7 s | 8 (Keelorqf 41.7 s) | Keelorqf 11.4 s | 0 | - | - |
| run 48 pull 5 | qd, re-run | 50dfbfc2c6 | 305.6 s | 3 (Wgmageqd 176.6 s) | Wgmageqd 26.1 s / 10.1 s | 4 | - | - |
| run 48 pull 8 | qh, fresh | 50dfbfc2c6 | 263.5 s | 0 | none | 1 | - | - |
| 1 | nb, fresh | 144877b49d | 259.6 s | 0 | none | 0 | 2 | 0 |
| 2 | nc, fresh | 144877b49d | 263.5 s | 0 | none | 0 | 4 | 0 |
| 3 (staged ledge, interrupted) | nd, fresh | 144877b49d | - | - | - | - | - | 1 |
| 4 | nb, re-run | 18e7ba0db0 | 254.9 s | 0 | none | 0 | 0 | 0 |
| 5 | nd, re-run | 18e7ba0db0 | 255.0 s | 1 (Kozalnd 15.1 s, the far Echo) | Kozalnd 13.3 s | 0 | 1 | 0 |
| 6 | nc, re-run | 18e7ba0db0 | 264.5 s | 0 | none | 0 | 0 | 0 |
| 7 (staged ledge) | ne, fresh | 18e7ba0db0 | 248.9 s | 0 | none | 0 | 1 | 1 |
| 8 (staged ledge) | nb, re-run | 3dbc2ad489 | 300.0 s | 1 (Wgmagenb 45.6 s on the island) | Wgmagenb 43.2 s | 1 | 9 | 1 |
| 9 | nc, re-run | 3dbc2ad489 | 264.3 s | 0 | Keelornc 11.7 s (2-D slot reach) | 0 | 7 | 0 |
| 12 | nd, re-run | 3dbc2ad489 | 242.9 s | 0 | none | 0 | 0 | 0 |
| 13 | ne, re-run | 3dbc2ad489 | 241.0 s | 0 | none | 0 | 2 | 0 |
| 14 | nf, fresh | 3dbc2ad489 | 244.4 s | 0 | none | 0 | 1 | 0 |
| 15 (staged ledge) | nb, re-run | f7f07bc9b1 | 263.9 s | 0 | none | 0 | 0 | 2 |
| 16 | nf, re-run | f7f07bc9b1 | 244.3 s | 0 | none | 0 | 0 | 0 |
| 17 | nc, re-run | f7f07bc9b1 | 243.7 s | 0 | none | 0 | 3 | 0 |
| 19 | nd, re-run | f7f07bc9b1 | 251.4 s | 0 | none | 1 (Kozalnd 15.0 s) | 5 | 0 |
| 20 | ne, re-run | f7f07bc9b1 | 248.6 s | 0 | none | 1 (Gregoryne 10.6 s) | 5 | 0 |
| **21** | **ng, fresh** | **f7f07bc9b1** | **241.8 s** | **0** | **none** | **0** | **2** | **0** |

Pull 21 is the acceptance pull: fresh roster, fresh instance, final binary. Kill 241.8 s against run 48's 263.5 s and
the Warcraft Logs median of about 235 s (`pull-encounter-21.txt`, `.json`).

### Staged ledge (`staged_ledge.py`, `staged-ledge-*.txt`)
During the boss fight a caster was teleported (`.bots teleport`) to Wgmageqd's island (152.7, -15.9, 531.5) and another
to Keelorqf's raised point (149.4, 16.1, 526.3):
- pull 3 (144877b49d): Wgmagend took a Restless Amani 3.6 s after landing; the arc stand held it at the island's edge
  (`path_type 4`, 1-ms splines) until an `island_exit` at 13.8 s. Keelornd walked down at 2.5 s (`tank_line_end`).
- pull 7 (18e7ba0db0): the arc stand walked Wgmagene to the island's edge (159.0, -17.1) by 3.6 s and handed it over;
  `island_exit` at 5.9 s, on the floor at 7.3 s. Keelorne walked down within 1.5 s.
- pull 8 (3dbc2ad489): the arc stand handed the bot to the picker at once, whose island exit found no point in sight
  from the teleport point: Wgmagenb stood 45.6 s (the regression fixed by f7f07bc9b1).
- pull 15 (f7f07bc9b1, final): Wgmagenb cast Arcane Blast at Nek'zali from the island (5 casts verified, 38.7 yd),
  `dps_spot` `from island_exit` `bot_island true` at 6.5 s, on the floor at 8.6 s; it took a Restless Amani at 15.4 s.
  Keelornb walked down within 2 s (on the floor at 3.4 s).

## Left
- Wgmagenb's island exit came 6.5 s after the teleport, not within 5 s: the picker waits out its 1.5 s miss grace and
  starts no walk during a cast, and the bot was casting at a target in range for the whole wait.
- Kozalnd (pull 19, 15.0 s) and Gregoryne (pull 20, 10.6 s): the arc stand walks between rim waypoints of the no-go disk
  and the Latent Cultists on its way to a slot across the well (orders flip between (172.6, -22.0), (168.6, -16.6) and
  (159.2, -13.5)), moving but not arriving. Their target was out of range (9 refusals, 1 cast) for Kozalnd.
- Tanks and melee still get an occasional order with `dest_z 0` / `path_type 8` (`why` `melee` 3, `walk_out` 12 over
  pulls 13-21: Elrondne, Halseyne, Halseync, Andersnc, Wghuntnc, Wgwarrnc): the melee spot's own z, not a detour.
  Outside this run's code (`UpdateStandSpot`, `EncounterSpreadPick`, `HazardDetour`).

## Files
| file | what |
|---|---|
| `wing1-n{b,c,d,e,f,g}.stage` | the rosters |
| `no_spot.py`, `no-spot-encounter-N.txt`, `no-spot-run48-encounter-{3,5,8}.txt` | picker streaks, island exits, hand-backs, off-floor and no-path orders per pull (run 48 baselines) |
| `still_out_of_range.py`, `still-out-of-range-encounter-N.txt` | run 48's check per pull |
| `stand_stalls.py`, `stand-stalls-encounter-N.txt` | run 47's check per pull (lines of the pull's own roster) |
| `staged_ledge.py`, `staged-ledge-*.txt` | the staged ledge bots' rows from the teleport on |
| `cause-run48-*.txt` | run 48's rows behind the cause |
| `pull-encounter-N.txt` / `.json` | the encounter reports with the Warcraft Logs reference |
