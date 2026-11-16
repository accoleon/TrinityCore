# Item 1037 raw windows

Temporary LEAPSTOP instrumentation (removed before this commit): a log with a backtrace in
`MoveSplineInit::Launch`/`Stop` when a player has UNIT_STATE_JUMPING|UNIT_STATE_CHARGING, and in
`MotionMaster::Delete` for a jump or charge generator. Run 6 of `logs/worldserver/bots-events.sqlite`
(binary 791d860944c5+ with the instrumentation; Furyleap guid 47, Leapfury 48, Leapfurb 49, Fury, level 30).

| file | md5 |
|---|---|
| `stacks/evidence-archive-20261116/docs/evidence/i1037/leapstop-run6-Server.log` (62 LEAPSTOP lines) | b66015dac9ab5b87bb1e784148b9af77 |
| `stacks/evidence-archive-20261116/docs/evidence/i1037/leapstop-run6-symbolized.log` (frames resolved with `nm`) | b53f654323f09023a783a14ff7f56279 |

Read: no frame in any of the 62 backtraces is bot code. The stoppers are the core's own:
`Unit::SetStunned` -> `Unit::StopMoving` from a creature SmartAI cast (`HandleAuraModStun`, Rockjaw Bonesnapper
1117 Knockdown 5164) on two Charge 100 splines, and `MotionMaster::StopOnDeath` (a creature melee kill) on one
Heroic Leap and two charges. Two leaps ended on the ground (`DeleteJumpInform`, splineDone) and verified.
