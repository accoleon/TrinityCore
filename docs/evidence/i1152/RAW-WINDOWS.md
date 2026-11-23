# Item 1152 raw windows

Archived under `stacks/evidence-archive-2026-11-23/docs/evidence/i1152/` (not in the tree). Times UTC; Jayson = guid 73
(`Player-1-00000049`).

| file | md5 | window |
|---|---|---|
| `Server-base-diag-stagingAB.log` | ca4317eb6d86b8209e4d1519a50fb4fd | base 4062cbf4ec + the diagnostic leg fields (cc409ba551): Staging A (event-log run 2, label i1152-A) and B (label i1152-B); 25,983 `MoveSplineInitArgs::Validate: expression '_checkPathLengths()' failed for Player-1-00000049`, no other GUID |
| `Server-fix-2ff1a7763e-stagingC-burst3.log` | d0792b06de94b7ea4dc5e53a9c6f18ff | the fix 2ff1a7763e (run 4): Staging C (label i1152-C) and burst3.sh from 19:45:54; five consecutive Server.log files of one boot (a config reload reopens the file), concatenated; 0 `_checkPathLengths` lines |
| `Server-base-burst3.log` | 836139c786d39c27f764ddb894b43c2e | base Bots sources (BotSteer/BotMgr/BotQuestMgr.cpp at 4062cbf4ec, banner 2ff1a7763e98+, run 5, label i1152-base): burst3.sh from 19:52:01; 0 `_checkPathLengths` lines |
| `bots-events-slice-i1152.sqlite` | a94a748d627329a3361641bc0ae88ec2 | the slice's event log (runs 2, 4, 5), a `.backup` copy taken after the base burst |

Readers: `legs.sql` (leg-end runs over 20, every Travel.moveto.result, the seg_dropped / spline_dead / dead_legs fields) and
`burst3.sql` (fix vs base per walk); `acceptance.check` (`tools/observe/observe slice-i1152 check acceptance.check` on the
fix boot: PASS).

Key event ids (run 2): first moveto arrived 1037 (15 legs); repeat moveto 1286/1287, mount 1303, flight refused 1305; the
stuck run of Travel.steer.leg rows to (-10242.9, 1255.8) is 1306..27324 (25,985 rows, `wide_path`, seg_min 0.001,
seg_short 1, point_was_running 0, bot at (-10300.0, 1200.0) on every row). Staging B: placed mounted at 6278, moveto at
6400, no Travel.moveto.mount after 6278, the same loop continues 6401..27324 (mounted 1, casting 0).
