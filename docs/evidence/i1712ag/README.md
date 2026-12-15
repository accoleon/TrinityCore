# Item 1712 slice i1712ag: Stir the Depths re-entries and Vile Flood stacks (Twin Fangs 3421, raid finder)

Reference vNkXcCVTYx2p8BZD#1. Waves of concurrent copies of docs/reference/wcl/3421-raid-finder-twin-fangs.stage
(composed with `stage-library compose`, names respelled by hand; the stage files are in the raw archive, RAW-WINDOWS.md):
- before (3f577e7799 + the edge debug lines only, no behaviour change): Twin Fangs pulls 1-3, before-enc{1,2,3}
- after (c5e76f37fb): wave A Twin Fangs pulls 4-6, wave B Twin Fangs pulls 7-9 and Nek'zali pulls 10-11, after-enc{4..11}
- edges-before.txt / edges-after.txt: per pull from the Server.log (edges.py in the archive); waves.check(.out): the after boot

Debug lines: `Logger.scripts.venomous_abyss.edge=2,Server` (slice worldserver.conf) logs every entry and exit of a
Venomous Abyss ground areatrigger with the areatrigger GUID counter, its position and facing, the player's position,
2D/3D distance and whether it moves, and Vexhul's/the Vile Flood areatrigger's facing on each Vile Flood tick.

## Question 1: a wave re-entry is a real re-entry

The core fires OnUnitEnter once per crossing (AreaTrigger::HandleUnitEnterExit: an entry needs an exit first). The wave
(areatrigger 42316, sphere radius 4, created at the venom hole z 464.55; the platform is at z 468.41) takes a player whose
3D distance less both reaches is 4: every entry and exit line is at 5.43-5.56 yd 3D / 3.83-4.0 yd 2D. Same-areatrigger
re-entries per pull before: 27 / 32 / 39, mostly "ahead" (the player ahead of the wave along its travel). Example, pull 1:

    t=74.0s Telflosel enters #110 at (656.17, 11.99): player (656.02, 15.90), not moving
    t=77.0s Telflosel leaves #110 at (672.51, 15.17): player (676.27, 16.28), moving       <- ran 20 yd along the wave's travel
    t=77.8s Telflosel enters #110 at (676.69, 15.99): player (681.18, 17.45), not moving   <- stopped ahead of it, overtaken

Cause: BotHazard::GetEscapePoint ran straight away from a ground effect's centre - for a bot ahead of a moving wave that
is along its travel - and the episode ended at the core's exit (an areatrigger the bot is not inside was no candidate),
so the bot stopped just past the front edge and the wave (5.5 yd/s) took it again.

## Question 2: Vile Flood stacks

Vile Flood's areatrigger 42841 is a triangle (0,0), (45,-26), (45,26) attached to Vexhul and turning with it (the
areatrigger facing follows Vexhul's facing one 250 ms tick behind; no flicker). Its straight far side reaches 45 yd on the
centre line and 52.0 yd at the corners. The bots were shown a 45 yd cone (NoteFloodSweep, and the cast_line row's wedge
length = the largest vertex x): 43 of 49 before-side Vile Flood entries were beyond 46 yd from Vexhul (the ranged ring at
48-50 yd), in the triangle's corners outside the 45 yd cone; the script's own count ("Vile Flood: 0 player(s) in the line")
used 45 yd too.

## Fix (c5e76f37fb)

- src/server/game/Bots/BotHazardMgr.h/.cpp: a Hazard from an areatrigger on a spline path still under way carries its line
  of travel, speed and yards left (SetMovingPath). GetEscapePoint steps sideways off that line (to the side the bot is
  on); StillThreatens keeps the episode while the bot is in its path for the next MOVING_PATH_HORIZON_MS (InMovingPath).
  A cast_line wedge (a polygon from the caster's apex) is as long as its farthest corner.
- src/server/game/Bots/BotAI.cpp UpdateCombatHazardAvoidance: the moving areatrigger the episode stepped out of stays its
  candidate; every moving areatrigger is a line shape over its next 3 s of travel that no escape spot is chosen in.
- boss_the_venomous_abyss.cpp: NoteFloodSweep and the in-line count use FloodReach() (the farthest vertex of 42841: 52.0 yd);
  the edge debug lines. No mechanic changed: the areatriggers, their shapes, speeds and stacks are as before.

## Per pull (wave stacks = 1292807 entries; re-entries = a wave entry within 1 s of the bot's previous one; tick = telemetry --ref k/s ratio)

| side | pull (inst) | wave stacks | re-entries <=1 s | same-AT re-entries | Vile Flood stacks | spit | overloads | deaths | tick 1290480 | kill s | raid k/s (ratio) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| retail vNkX#1 | - | 38 | 4 of 32 | - | 11 | 13 | 1 | 0 | 160.8 | 160.2 | 3418.1 |
| before | 1 (i1) | 102 | 26 | 27 | 21 | 7 | 4 | 1 (1303196 3:05) | 0.80 | 203.8 | 2691.7 (0.79) |
| before | 2 (i2) | 77 | 29 | 32 | 17 | 5 | 2 | 1 (1303196 3:02) | 0.86 | 197.3 | 2780.4 (0.81) |
| before | 3 (i3) | 78 | 37 | 39 | 11 | 8 | 2 | 0 | 0.62 | 201.6 | 2721.0 (0.80) |
| after A | 4 (i4) | 65 | 4 | 2 | 5 | 6 | 0 | 0 | 0.85 | 195.1 | 2811.3 (0.82) |
| after A | 5 (i5) | 47 | 0 | 0 | 4 | 3 | 0 | 0 | 0.62 | 196.2 | 2795.9 (0.82) |
| after A | 6 (i6) | 23 | 0 | 0 | 6 | 8 | 0 | 0 | 0.71 | 199.7 | 2747.1 (0.80) |
| after B | 7 (i9) | 93 | 5 | 6 | 0 | 3 | 2 | 0 | 1.00 | 211.9 | 2588.6 (0.76) |
| after B | 8 (i7) | 24 | 0 | 1 | 13 | 4 | 0 | 0 | 0.69 | 197.4 | 2778.3 (0.81) |
| after B | 9 (i8) | 67 | 5 | 3 | 8 | 6 | 0 | 0 | 0.76 | 199.1 | 2755.8 (0.81) |

Pooled before / after: wave stacks median 78 / 56 (worst 102 / 93); re-entries within 1 s median 29 / 2 (worst 37 / 5);
Vile Flood stacks median 17 / 5.5 (worst 21 / 13); overloads 8 in 3 pulls / 2 in 6 pulls; overload deaths 2 / 0;
tick ratio median 0.80 / 0.735 (worst 0.62 / 0.62). The two after-side overloads (pull 7) come from single wave entries
spread over 171-196 s (Salelss 8->11 at 171.4, 172.6, 174.0, 184.4 s; Boushorths 7->11 over 169-196 s), not a burst.

Avoidable stacks per pull (wave + spit + splash + Vile Flood, the lines naming an Eternal Venom stack): before 130 / 99 / 97,
after 76 / 54 / 37 / 96 / 41 / 81 (median 64), retail 72. The tick ratio follows them (96 -> 1.00, 81 -> 0.76, 76 -> 0.85,
54 -> 0.62, 41 -> 0.69, 37 -> 0.71): with re-entries gone the bots take about retail's avoidable stacks and the tick sits at
0.62-1.00, median 0.735.

Nek'zali after: 151.3 s and 144.1 s (reference 156.1 s), raid 1.00 / 1.05; one death (Kiatoxt, Soulcoil Rite 1288772 at 2:20).
