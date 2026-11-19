# i1099-seat-restore raw windows

Rows read from the slice's `logs/worldserver/bots-events.sqlite` with `events.sh` (UTC); archived outside the tree.

| file | md5 | window |
|---|---|---|
| stacks/evidence-archive-2026-11-19/docs/evidence/i1099-seat-restore/baseline-restart-events.txt | 2007a1c4450c1239a371034eb1dd7f9c | unchanged build: restart at 23:02:30 (shutdown logouts, lfg_restore at logout, run.enter after boot) |
| stacks/evidence-archive-2026-11-19/docs/evidence/i1099-seat-restore/fixed-restart-two-parties-and-tankless-events.txt | 0e0b033003fc05e66b40ad72dff0d8c7 | fixed build: restart at 23:10:12 (seat_kept / seat_adopted, has_tank, first pulls) and the forced tankless exit at 23:12:20-23:13:25 |
| stacks/evidence-archive-2026-11-19/docs/evidence/i1099-seat-restore/fixed-restart-three-parties-events.txt | 172f50e2f73023e64bcca9ae4d3f4ba5 | fixed build: restart at 23:14:10 with three parties inside, pulls, Fanley logout 23:19:30, tankless exit 23:20:30 |
| stacks/evidence-archive-2026-11-19/docs/evidence/i1099-seat-restore/fixed-tankless-exit-era-requeue-events.txt | 5eb926d9db4a60debc78bf2075a7e13d | Group.finder rows from 23:19:25: era restore at the exit and the re-queue |
| stacks/evidence-archive-2026-11-19/docs/evidence/i1099-seat-restore/seat-restore-check-output.txt | 4eb315a02b521dda120b9fc70cba670f | observe check seat-restore.check after the exit |
