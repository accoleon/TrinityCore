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
| bots-events.sqlite | b657bfae5045a09332906e55de21f7ee | all | the slice's bot event log (`.backup` copy); run 9 is the acceptance boot |

`acceptance-events.out.txt` and `face-hold-pairs.out.txt` are the two queries' output for run 9.
