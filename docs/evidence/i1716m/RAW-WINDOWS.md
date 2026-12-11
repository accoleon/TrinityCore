# Raw windows for item 1716, Devourer per-hit (slice i1716m)

Archived under `/home/accoleon/wowmidnight-runtime/stacks/evidence-archive-2026-12-10/docs/evidence/i1716m`.
The slice's telemetry file `stacks/active/i1716m/logs/worldserver/bots-events.sqlite` holds every pull
(`telemetry i1716m encounters`: 1 baseline, 3 and 4 on the fixed code; 2 is not a Nek'zali pull).

| file | md5 | what |
|---|---|---|
| Server.log.2026-12-11_01-17-27 | e65d89ca64a5c9b3d39a53cebed276f7 | baseline boot (bots tip), pull 1 (encounter 1) |
| Bots.log.pull1 | 1a47dd0893538127cd6dfc5b81d87096 | baseline boot |
| Server.log.2026-12-11_01-29-17 | f403a69e38c4fc4ef09aab6351359098 | fixed code, pull 2 (encounter 3): Feast of Souls and Devourer's Bite stack lines |
| Bots.log.pull2 | e4eabd4b966b6988a6d6d5702c2f04ae | fixed code, pull 2 |
| Server.log.pull3 | d2e2b9c05164aeba72ab057e7711b1a6 | fixed code, pull 3 (encounter 4) |
| Bots.log.pull3 | 2ab89c978d3596d2ff7a9b783a26d3af | fixed code, pull 3 |

`perhit.py <slice> <encounter> <bot> ref-devourer-damage-events.json` prints the non-critical median per ability on
Nek'zali against the reference kill (`perhit-pull1-baseline.txt`, `perhit-pull2.txt`, `perhit-pull3.txt`).
