# i1903hd: a tank on a closed ledge, and a boss that keeps fighting a wiped party

## The ledge (party tc, +20, 1168 s)
- The floor is one navmesh part of 6837 polygons; the ledge at (4160,-5176,113) is a closed part of 4. The tank's `stand_step` moves
  led from (4152.9,-5170.3,104.8) off the mesh and onto it (`steps.txt`, `steps.py`): each step was tested for height (2.5 yd) and sight
  only. The later hazard dodges stayed inside the ledge. The other four followed through the floor exit, which took a closed part when it
  held the target.
- The floor exit found no way down: 14 of 16 bearings end at the knee-high rim, one reaches another closed part, none ends in a fall. The
  follow's teleport serves a follower in a gather hold; the tank is its anchor.
- `BotFloor::StepRefused` (`BotFloorRules::JudgeStep`) is the one test of the stand and ground steps, the hazard escape and the walk-outs
  that use its spot test, the tank's step back, the step aside, the kick's step-in and stop walk, the caster escort, and leap landings.
  On the recorded walk it refuses the step off the mesh at (4154.5,-5171.8) and the one onto the ledge (`steps.txt`).
  Not covered: the soak and stack walks, the cover spot, the shelter walk and charges to a target.
- `BotFloorOrders` (`run.Floor`): a member 4 s on a closed part, or 10 s off the mesh, jumps to the last open floor point it stood on
  when a player's jump carries there, else is teleported to it.
- Staged: 5 of 5 members put on the ledge (tank 4, healer 1) were off it by teleport within about 5 s (`ledge-staged.txt`). At this ledge the
  jump's line is blocked every time: **the jump has not run on a server**.
- Cost (`perf.txt`): the step test 4.3 us a call, 0.058% of a core for one party in a fight; the member sample 0.004%.

Time off the floor for 5 s and longer (`offfloor.py`, `off1/off2a/off2b/off3.txt`):

| run | stays | members | seconds | place of the longest |
|---|---|---|---|---|
| party run 1 | 16 | 14 | 1391 | (4290..4320,-5270..-5290,115-129), about 960 s |
| party run 2, wave 1 | 4 | 3 | 62 | |
| party run 2, wave 2 | 15 | 11 | 345 | |
| party run 3 | 12 | 9 | 6626 | (4160,-5176,113), five members |

## The boss (party ua, +24, 678 s, 22 deaths)
- The healer had died, been raised and died again; its corpse hold counted from the first death, so it released during the encounter.
  The Hoardmonger's heartbeat (`ForcePartyMembersIntoCombat`) put it back in combat at the entrance. When the tank died the boss took it as
  victim at 238 yd and stood at (4246,-5241) in combat for 580 s. The recovery read that far attacker as a fight, and the others' hold ended at 45 s.
- Server: the heartbeat leaves out players beyond the map's visibility range (170 yd); the pull itself still takes everyone. That
  the retail boss resets then is taken from the task, not from a log. A checkpoint nearer than 170 yd still holds a boss.
- Party: the corpse hold counts from the party's last death; an attacker over 50 yd away (100 when it moves) is no fight; the run-back waits for
  the encounter's end (180 s at most), the pack's reset (90 s), the members' fight (45 s) and everyone standing (90 s), named in
  `wipe_hold.waits_for`.
- Staged (`boss-staged.txt`), two wipes. First: all dead at about 199 s, encounter over at once, all five released and ran back together, all arrived,
  resumed. Second, the healer held at the entrance by teleport while the other four died: encounter over 7.5 s after the last death with the healer alive; the
  four released together and left together. The build with the last commit (sample skip, a log field) was not run at the boss.
- The four wipes with corpses over 45 s: tb 60.9 s and td 54.4 s, the tank fought on alone and the bound counts from the last death; uf 46.3 s, the bound
  itself, creatures still fought living members. Not changed.

## What the next party run must show
| read | good | bad |
|---|---|---|
| `offfloor.py`, stays of 15 s and longer | none | any |
| `Group.floor.leave` | few; `leave_landed` after a jump | many at one place (a step without the test); `why=jump_missed` |
| `rejected_floor`, `floor` in the refusal rows | small | a tank that stays in ground because every spot is refused |
| `move_ability` `landing_floor` with `land_z` | rare | most leaps on a ramp (seen 6 times on the ramp at (4269..4308,-5003); the likely cause, the floor under the ramp read as landing, is not proven) |
| `wipe_hold` at a boss | one `waits_for` chain, then all leave within a second | `encounter_ends` to 180 s |
| encounter's end after the last death at the boss | under 15 s | minutes |
