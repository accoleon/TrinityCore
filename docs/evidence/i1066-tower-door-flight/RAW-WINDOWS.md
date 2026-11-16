# i1066-tower-door-flight raw windows

Archived outside the tree (stacks/evidence-archive-2026-11-15/docs/evidence/i1066-tower-door-flight/):

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | 4ab61614f42382ccee603a8c8cda0c9f | slice-i1066 event log, builds 621d71176d, 943757b2fd, dbdf11e74f (runs to 16:59 PST) |
| Server.log | bc81de96c05171e5d0a88287c967e24b | slice-i1066 Server.log of the dbdf11e74f boot |

acceptance.txt is `acceptance.sh <archived bots-events.sqlite> "2026-11-16 00:39:12"`; console-reads.txt is the staging and
the front Mercenary respawn reads (stage.sh, round.sh, exitwatch.sh).

## run 2 (builds 39481f0bbc, dc622ad506)

stacks/evidence-archive-2026-11-15/docs/evidence/i1066-tower-door-flight/run2/:

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | 11f6732536c891cceb57d56dab99470a | slice-i1066 event log, all builds of the run (to 17:17 PST) |
| Server.log | d46b2c6e325783ed4c3f04ce17dc423c | slice-i1066 Server.log of the dc622ad506 boot |

acceptance-dc622ad506.txt is `acceptance.sh <run2 bots-events.sqlite> "2026-11-16 01:12:09"`; deaths-whole-run.txt is its death
section from 2026-11-16 00:33:00 UTC (every build).
