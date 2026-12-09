# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run14-heal-soak/` (slice i1385w)

| file | md5 | what |
|---|---|---|
| Server.attempt1.log | 54764748a0b7e6106e32f08a3a22d0e5 | boot of 3181bb3890: attempt 1 (roster dx, instance 2), encounters 1 and 2 |
| Server.attempt2-3.log | 2c4dc33063b25b1ed021d70c50f25708 | boot of d28ebd8e3b: attempts 2 (fx, instance 3) and 3 (gx, instance 4), encounters 3-6 |
| Server.attempt4-5.log | 96687bddb0031c5e3f649f6fb122fb5a | boot of f602193b09: attempt 4 (hx, instance 5) encounters 7 and 8; attempt 5 (ix) encounter 9, interrupted at 49.1 s when the stack was stopped from outside the run |
| Server.attempt6.log | cb34f0985dd3e0359c582bc16c2af5ce | boot of ba4e2746b7 (f602193b09's C++): attempt 6 (jx, instance 6), encounters 10 and 11 |
| bots-events.sqlite | 150404ba6de628008b770b685cc1d473 | `sqlite3 .backup` after attempt 6; pull.sh reads encounters 1-11 |

coil-crashes.txt is the `Spectral Coil crashes down` and `BotEncounterReport` lines of the four Server.log windows.
The ex roster (wing4-ex.stage) was staged before the out-of-sight change and replaced by fx before it formed a raid.
