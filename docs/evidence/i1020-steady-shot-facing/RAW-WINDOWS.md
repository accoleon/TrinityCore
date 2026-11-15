# Item 1020 raw windows

Raw files live outside the tree, under `stacks/evidence-archive-2026-11-14/docs/evidence/i1020-steady-shot-facing/`.
Each Bots.log file is one worldserver boot of slice-i1020 with hunter bot Regis (level 12, native) against
summoned Starving Bonepaw 4689 / Gritjaw Basilisk 4728 in Desolace.

| file | md5 | build | what it shows |
|---|---|---|---|
| Bots.log.2026-11-15_04-49-21 | 068c3c1f80583417bff68b9949487038 | 3fb29ec | first hold build: 2 backward_move (UpdateSpacing de-stack; the strafe's point move left in place) |
| Bots.log.2026-11-15_04-59-16 | 61a38fb45ea2718fd7cec2016e517793 | 4f759a7 | 1 backward_move (engage chase installed mid-cast) |
| Bots.log.2026-11-15_05-08-47 | 72beb8c332031d60695b2bf700ad30b6 | 70a9125 | 1 backward_move (closing chase re-pathed away once the mob reached the bot) |
| Bots.log.2026-11-15_05-15-17 | b9f56de030c3ab7ca0442261ec80b07f | 8f78419 | 0 backward_move, 0 stale |
| Bots.log.2026-11-15_05-21-50 | 1dee11f4c9a030182e309107aebb053d | 05beb5e | 8 face_hold_end with self_approach_yd >= 1.0 (85/87 degree strafe) |
| bots-final-boot-486d05c.log | 108603306d92cd3a4426ddabf3728719 | 486d05c | the acceptance boot: acceptance.check 7/7 PASS |
| bots-events.sqlite | b657bfae5045a09332906e55de21f7ee | all | the slice's bot event log (`.backup` copy) at 486d05c; run 9 is that acceptance boot |

The arc-spline rework (one curved spline per strafed cast, on top of 7ed055da1c):

| file | md5 | build | what it shows |
|---|---|---|---|
| Bots.log.2026-11-15_05-37-14 | 8ac2b5381380d0fc1e7a8c5c9b0acdd4 | uncommitted (Catmull-Rom, 0.75 yd points) | 2 arcs a cast; backward_move at 94-100 degrees |
| Bots.log.2026-11-15_05-42-53 | 45af3b1658284b61fc0fbce88a75f781 | uncommitted (+ centre heading in the WARN) | outward headings with the target still: the path itself |
| Bots.log.2026-11-15_05-44-52 | 3a516499a52be1f52e64a848bb873c5c | uncommitted (dense Catmull-Rom) | 105-171 degrees: the virtual first point loops the first segments |
| Bots.log.2026-11-15_05-47-38 | edffd613512fd2f6ba0069581ad418a3 | uncommitted (dense linear) | strafes at 89-90; one arc refused by `_checkPathLengths` (0.09 yd segment), the back-off spline ran on |
| Bots.log.2026-11-15_05-55-11 | c92a0ceeafbb1be56e8884df9d816dbf | de5f918 | 2.27 arcs a strafed cast (pushback); 19 WARNs at 90-91 (hitbox-floor segments, target drift) |
| Bots.log.2026-11-15_06-01-28 | 9ec0aa3399dccd8b173933a9b7dcef4e | c9b7b03 | 1.2 arcs a cast; 1 WARN at 111 (arc built from the unit's position, launched from the spline's) |
| Bots.log.2026-11-15_06-07-56 | 800464dde3f3f3b235fbe6271541d8d4 | d29da50 | 0 WARN; 2 casts on an evading summon re-launched up to 9 arcs |
| Bots.log.2026-11-15_06-14-33 | 165b4701060106eacbf6cc080c7d2ac6 | a10ffe1 | arcs max 3, average 1.57; 1 WARN right after the staging loop's mid-cast `.bots teleport` |
| bots-final-boot-d0bbfed.log | ee21af1c6619f735ee052da9ca7da5b4 | d0bbfed | the arc acceptance boot (run 20): 1 WARN at 99-100 and 1 self_approach_yd 2.1, both in the cast right after the staging loop's mid-cast `.bots teleport` |
| bots-events-arc.sqlite | 9c5e97794fcdd432c30d9e22fc5d84b4 | all | the slice's bot event log (`.backup` copy) at d0bbfed; run 20 is the arc acceptance boot |

Run 3 (no relaunch after a jump, one collision probe per yard):

| file | md5 | build | what it shows |
|---|---|---|---|
| bots-run3-9fd0b49.log | 544bce56fe853dda8f44ae340daedadd | 9fd0b49 | jumped casts end strafe 0; 1 WARN at 108 on a closing chase handed to the arc (the queued generator launched a tick late) |
| bots-99601d1.log | 0306183d95eebe2c1ac1ac8cd502895d | 99601d1 | 0 WARN; 1 cast-end UNIT_NOT_INFRONT: a `.bots teleport` landed in the cast's last tick |
| bots-final-boot-3e39a65.log | 2de38ca1740eb4577c538be3d468dc41 | 3e39a65 | the run 3 acceptance boot (run 25): acceptance.check 10/10 PASS |
| bots-events-run3.sqlite | 6f1f294baa244ea6d455aa356b651683 | all | the slice's bot event log (`.backup`) at 3e39a65; run 25 is the acceptance boot |

Review fix (a jumped held cast re-faces once the teleport is applied):

| file | md5 | build | what it shows |
|---|---|---|---|
| bots-final-boot-c563ad4.log | c1f0e878789da14f5539863a56f63550 | c563ad4 | 15 min, Marksmanship only, 56 staging rounds (run 27): acceptance.check 10/10 PASS, 9 jumped casts |
| bots-events-c563ad4.sqlite | 4eba25e80d62709a46f16d6e0a66d8df | all | the slice's bot event log (`.backup`) at c563ad4; run 27 is that boot |

`acceptance-events.out.txt` and `face-hold-pairs.out.txt` are the two queries' output for run 27 (c563ad4).
