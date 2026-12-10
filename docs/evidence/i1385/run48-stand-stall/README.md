# Run 48: a ranged bot standing still at Nek'zali the Soulcoiler (raid finder wing 3316, DungeonEncounter 3470)

Slice `slice-i1385-r48`, based on `bots` (ec91959235). Rosters: run 47's `wing1-xk.stage` under fresh suffixes
(`wing1-qd.stage`, `wing1-qf.stage`, `wing1-qg.stage`, `wing1-qh.stage`; `stage-library check`: the one `role`
finding every finder roster has), each staged after the last restart and finder-formed into its own instance.
`Bot.Raid.PartiesPerWing` was raised 1 -> 2 -> 3 -> 4 in the slice's conf (`reload config`) so each new roster got a
group while the earlier rosters still held theirs.

## Cause
`EncounterMoveTo` now writes an `encounter move` row per order (at most one a second): the destination after the
detours, the generator installed, the spline, the path the order would take, and how far the bot went since the last
logged order (`a08ad14e80`). The diagnostic pull (encounter 1, roster `qd`, binary a08ad14e80) reproduced the stall:

- `stand-stalls-diagnostic.txt`: 9 ranged arc stalls (10-40 s);
- `stall-moves-diagnostic.txt`: every logged order in every stall went to a point under the bot (dest_yd < 1 yd) and
  every one was a detour; 417 of the pull's 987 logged orders were.
- `move-rows-kevynqd.txt`: Kevynqd at (187.84, 10.54) from 313.3 s, every order `detoured: true`, `dest_yd: 0`,
  `finalized: true`, `path_yd: 0`, `moved_since_yd: 0`, until the hazard went.

The point under the bot is `HazardDetour`'s rim point. A walk whose line crosses a ground hazard (a Latent Cultist's,
8.5 yd grown) goes to a rim point on a ring of 9.80 yd round it, the 30-degree point at `ceil(bearing / 30 degrees)`.
A bot that reached that point stands on it, and the next order picks the same point again (its bearing is that
multiple), so the move ends in the tick it starts. `EncounterMoveTo` re-issues it every tick (the bot is not moving),
and each order interrupts a cast in progress. Run 47's Yvesxk stood at (181.25, 4.49): 9.80 yd due south (-90 degrees)
of the Latent Cultist at (181.25, 14.29), which lasted from 67.5 s to 139.8 s of that pull. It was on that rim point
for its whole 55 s stall.

## Fix
- `BotEncounter::HazardDetour`: the rim points start at least 10 degrees ahead of the walker's bearing (as
  `CircleDetour`'s do), and a point within a yard of the bot is skipped (`3fc3cf4fa5`).
- `BotAI::EncounterMoveTo` goes through `StandWalkDest`: a detour waypoint under the bot is no walk, and the move goes
  to the spot itself (`3fc3cf4fa5`).
- Pull 4 then showed Sarsamqg walking back and forth between two rim points of the Latent Cultist at (189.02, -34.25).
  The shorter side's next point was inside the Latent Cultist at (179.07, -26.9), so the leg from there took the other
  side, and the leg after that took the shorter side again. `HazardDetour` now keeps the side each bot last went round
  a hazard by (the hazard's centre, kept 10 s). That side goes first and is taken whenever it has a clear rim point
  (`50dfbfc2c6`).

## Result
Orders to a point under the bot (`stall-moves-encounter-N.txt`): 417 of 987 in the diagnostic pull, 0 of 1043 in
pull 3, 0 of 1261 in pull 4 and 0 of 970 in pull 8.

| pull | roster, instance | binary | kill | ranged arc stalls (`stand_stalls.py`) | ranged damage dealers still > 10 s with the target out of range (`still_out_of_range.py`) |
|---|---|---|---|---|---|
| run 47 enc 1 | xk, fresh | 684988ea3c | 298.3 s | 9 (Yvesxk 55.1 s) | Yvesxk 24.0 s, Gunnarxk 23.3 s / 11.0 s (`still-out-of-range-run47.txt`) |
| 1 (diagnostic, interrupted by the fix's restart) | qd, fresh | a08ad14e80 | - | 9 (Joelqd 40 s) | - (healers only) |
| 2 | qd, its instance after the restart | 3fc3cf4fa5 | 296.8 s | 0 | none |
| 3 | qf, fresh | 3fc3cf4fa5 | 283.7 s | 0 | Keelorqf 11.4 s (see below) |
| 4 | qg, fresh | 3fc3cf4fa5 | 294.8 s | 1 (Sarsamqg 10.0 s, the back-and-forth) | none |
| 5 | qd, its instance after the restart | 50dfbfc2c6 | 305.6 s | 4 (Wgmageqd 10-15 s) | Wgmageqd 26.1 s / 10.1 s (see below) |
| 6 | qf, its instance after the restart | 50dfbfc2c6 | 269.0 s | 0 | Keelorqf 10.4 s |
| 7 | qg, its instance after the restart | 50dfbfc2c6 | 294.7 s | 0 | none |
| **8** | **qh, fresh** | **50dfbfc2c6** | **263.5 s** | **1 (Keelorqh 20.0 s, target in range)** | **none** |

The healers' rows in `still-out-of-range-encounter-N.txt` (Restoration shaman, Preservation, Mistweaver, Holy,
Discipline) are damage spells refused at the healer stand, whose healing goes on. The healers are not ranged arc stands.

Pull 8 is the acceptance pull: fresh roster, fresh instance, final binary. Ranged active% (`pull-encounter-8.txt`,
`--wcl`) against run 47:

| spec | run 47 | run 48 pull 3 | run 48 pull 8 |
|---|---|---|---|
| kill | 298.3 s | 283.7 s | 263.5 s |
| Elemental | 78.9 | 62.8 | 79.7 |
| Devastation | 79.5 | 76.1 | 82.9 |
| Affliction | 79.9 / 58.2 | 77.5 / 63.4 | 86.9 / 84.9 |
| Beast Mastery | 61.8 | 61.6 | 61.5 |

## Left
- Keelorqh (pull 8, 20 s, `stand_stalls.py`): it walks back and forth between two rim points, 5 yd apart, of one
  Latent Cultist, about 41 yd from the well. Each side's next rim point is blocked by another hazard, so the kept side
  has no clear point and the other side is taken in turn. Its target was in reach: 2 out-of-range refusals and 111
  damage rows (1.18 M) in the 20 s. Only the adjacent rim point is ever reachable: a 60-degree chord of the 9.80 yd
  ring passes 8.49 yd from the centre, inside the 8.5 yd disk, so steps 2-6 of the rim loop never pass `clearWalk`.
- Keelorqf (pull 3, 11.4 s) and Wgmageqd (pull 5, 26.1 s) stood above the floor west of the well, 47 to 58 yd from
  it, as dealers to a far Restless Amani. Keelorqf was at z 526.3 and Wgmageqd at z 531.5; the floor is z 522.1.
  `UpdateEncounterRoleStand` logged no stand row there. The stand picker logged `dps_spot_none` reason `out_of_range`
  every 3 s: Keelorqf with `island_rejected` 8 of 8 pathed candidates, Wgmageqd with 7-8 pathed and 0 island-rejected.
  That is another code path (the stand picker with no spot), not the arc stand's move.

## Files
| file | what |
|---|---|
| `wing1-q{d,f,g,h}.stage` | the rosters |
| `stand-stalls-*.txt` | run 47's `stand_stalls.py` per pull (lines of the pull's own roster) |
| `stall_moves.py`, `stall-moves-*.txt` | the stand's move orders in each stall and per bot: how many went to a point under the bot |
| `still_out_of_range.py`, `still-out-of-range-*.txt` | every bot still over 10 s through a run of out-of-range refusals, whatever layer holds it |
| `move-rows-kevynqd.txt` | the diagnostic rows of one stall |
| `pull-encounter-3.txt`/`.json`, `pull-encounter-8.txt`/`.json` | the encounter reports with the Warcraft Logs reference |
