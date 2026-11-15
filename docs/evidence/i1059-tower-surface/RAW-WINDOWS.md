# Raw windows of the i1059-tower-surface set

Archived outside the tree under `stacks/evidence-archive-2026-11-15/docs/evidence/i1059-tower-surface/` (slice-i1059, 2026-11-15 11:56-12:27 PST, builds f6568eb1d2 baseline, c8b56e6b4d, 418ae9062a, 65a8262413).
`bots-events.sqlite` is the slice's event DB (sqlite3 .backup); `Server.log*` one file per worldserver boot; `Bots.log*` carry no bot lines in this slice (the events DB is the record).
`acceptance.sh <bots-events.sqlite>` reproduces `acceptance.txt`.

| file | md5 |
|---|---|
| bots-events.sqlite | 173c32a194ad36b7cf9861f52b50ea7b |
| Bots.log | d66ee12701a769fc2825f5d20ee1ddbe |
| Bots.log.2026-11-15_19-56-00 | 4caf94882ddf8f5c8a0cbe7d873d7611 |
| Bots.log.2026-11-15_19-57-18 | 82dda0afcfe223fdf6a38da25571ca83 |
| Bots.log.2026-11-15_20-09-19 | 6d5d2dc8af5cc2fa355096a06d42c68c |
| Bots.log.2026-11-15_20-09-58 | 61d32b77cdcda329f7c8a9e388381471 |
| Bots.log.2026-11-15_20-14-26 | 47daf278f42f68e6b5c410125f611498 |
| Bots.log.2026-11-15_20-14-58 | 89897eff0b2bd377e9ff7e80e2c7a029 |
| Bots.log.2026-11-15_20-18-48 | fb14dd8989701bcfd2f52d2874091e2a |
| Server.log | 93139706012117b2e84059738190d52a |
| Server.log.2026-11-15_19-56-00 | ad25b6023c870518060642b04d41f3ef |
| Server.log.2026-11-15_19-57-18 | 38ae31b616e8d9fe4334ad951b30106e |
| Server.log.2026-11-15_20-09-19 | 1ad03434d88d1ab6b11430ee87907387 |
| Server.log.2026-11-15_20-09-58 | 1a48dc9326ac7af3ece7b8c30567eff8 |
| Server.log.2026-11-15_20-14-26 | d76e5732638e1a312ae081c39dfe1440 |
| Server.log.2026-11-15_20-14-58 | a777e6520db94b355cbaa74a52e7ed3a |
| Server.log.2026-11-15_20-18-48 | 5d508d6ada4d86aae0d5a0abb705e366 |

## Run 2 (slice-i1059, 2026-11-15 12:40-13:30 PST, builds 854aa0f411, ee251bed49, 0325481cfa, final 1ac809a65a)

Archived under `stacks/evidence-archive-2026-11-15/docs/evidence/i1059-tower-surface/run2/` (`MD5SUMS` there).
`bots-events.sqlite` is the slice's event DB after the run (sqlite3 .backup; it holds run 1's rows too);
`acceptance-run2.sh <bots-events.sqlite>` reproduces `acceptance-run2.txt`. One `Server.log*` per worldserver boot of run 2.

| file | md5 |
|---|---|
| bots-events.sqlite | 41fd819d8f97d20a36d28583609a643c |
| Server.log | 41d83840bada43ab604c8fe7af7638ab |
| Server.log.2026-11-15_20-34-52 | 1e692fdc3ec03af26886ba5e200ccdcb |
| Server.log.2026-11-15_20-46-16 | 33f4054315d00dd467f8e8b8923a6c62 |
| Server.log.2026-11-15_20-46-54 | f9d4e611d6e55f605213e0df1ac5f8e4 |
| Server.log.2026-11-15_20-48-16 | c284948e812a60b9516f2b63c8c8c94c |
| Server.log.2026-11-15_20-48-46 | 7fad500201fb3ee56473332abfb6af39 |
| Server.log.2026-11-15_20-58-06 | 0deb23ae95aea98a25a1340d5e111598 |
| Server.log.2026-11-15_21-16-22 | 465a54df9b0c94ef1c6f3bbc07c55c37 |

## Run 3 (fix build ac20ed78bd, 2026-11-15 13:46-14:05 PST)

Archived under `stacks/evidence-archive-2026-11-15/docs/evidence/i1059-tower-surface/`. `acceptance-run3.sh <run3-bots-events.sqlite>` reproduces `acceptance-run3.txt`. Debug-on boot = Server.log.2026-11-15_21-46-49 (boot 1; the 21-56-03 file is the first debug-off restart).

| file | md5 |
|---|---|
| run3-bots-events.sqlite | e8ed4bccdc74a469ca2497a256c63797 |
| run3-Server.log.2026-11-15_21-46-49 | c2f94ffc905c4066fcb59cbb4114633a |
| run3-Server.log.2026-11-15_21-56-03 | 7df78050e4abe761575d19c36cb64ad2 |
