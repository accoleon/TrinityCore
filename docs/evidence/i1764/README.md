# i1764: Den of Nalorakk step 1 (`kill The Hoardmonger`) give-up at the rock lip

Slice i1764. Four concurrent all-bot Den of Nalorakk Normal finder parties (map 2825, LFG 3051) per wave, each from
`docs/evidence/i1748a/dungeon-party.stage` (`--suffix a|b|c|d`); bots.conf Bot.Dungeon.QueueWithoutPlayer=1,
Bot.Dungeon.DungeonId=3051, Bot.Dungeon.PartiesPerDungeon=4, Bot.Stage.SkipFinderItemLevel=1, Bot.AutoLogin 0/5.

- Wave 1 (before): bots 95c523d1a5 (`wave1-base.txt`).
- Wave 2 (after): slice/i1764 763cf6a801 (`wave2-fix.txt`), the same four staged parties after the restart (they
  left their wave 1 instances; fresh instances).

`wave.sql` makes both tables from the wave's event log (the latest worldserver run in it). Raw: RAW-WINDOWS.md.

## Cause

Once the offerings gate (world state 921911) is done, the tank stands on the lower floor west of The Hoardmonger's
terrace, around (4192..4221, -5165..-5183). The navmesh path to the step point (4251.58, -5241.55, 108.96) climbs the
rock lip at (4233, -5196..-5198): terrain z 98.3 to 103.5 in 2 yd (`.bots walkcheck ... trace`: g=99.04 at y -5196.10,
no ground under probe top 102.42 at y -5198.10, grid 4.45 yd over the walker). The mesh joined both floors over it;
the walk validator refuses the segment `step_up` (grid branch, no ray hit). Inside the steer horizon MoveTo had only
the direct path and the floor probes as candidates, so every call was `blocked` (`direct:1:109.0:- walk:direct:step_up@N`)
and the guide step's progress clock ran out (BotDungeonMgr.cpp `no_progress`, 60 s).
The walk escape (5 ray refusals within 10 yd) launched in wave 1 instance 1 (the bot then walked the lip) and not in
instances 2 and 4: its EscapeClimbOk depends on the rest of the path's segments.

## Fix

BotSteer MoveTo: a direct path (near) or far path prefix the walk validator refuses is searched again with the polygon
at the refusal paid PathDoorFilter::AVOID_COST (PathGenerator::SearchLongPath avoid list); the way is walked when the
validator accepts it, and a refusal of that way adds its polygon (3 searches per call, 8 polygons per target, kept
with the target). The validator is unchanged.
