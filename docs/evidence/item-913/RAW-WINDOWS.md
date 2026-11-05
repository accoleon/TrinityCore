# Raw windows (item 913)

Full slice bots-events.sqlite copies, archived outside the tree:
- 77892a29cd1720dc3670ed090f576198  stacks/evidence-archive-2026-11-04/docs/evidence/item-913/bots-events-final.sqlite
- 26987f9153586a4d91175890fbece2d9  stacks/evidence-archive-2026-11-04/docs/evidence/item-913/bots-events-repro-build-A.sqlite

Builds: A = sampler without fix (repro-build-A: event 1780 = walk repro, 1549 = fly); final = all later runs.

## Rev 2 (oracle, swim state, steer control, fall over water, FLYING on flight)
- 675642fc8a47b6359793897359239c67  stacks/evidence-archive-2026-11-04/docs/evidence/item-913/bots-events-r2.sqlite
  (slice bots-events.sqlite after the rev-2 runs, `.backup`; guid 33 = Tsteer). Queries: `acceptance-r2.sql`,
  output `acceptance-r2.out`. Result events: fixed walk 6637, 6813 (before the fall fix, b263668c86), 7094
  (after it, bb23a7911d); control 8032 (50a308e3d7); build A walk 8466 (474f47738b = Walkable reverted).

## Rev 3 (rebased onto bots 28e9880377, walk validator on)
- stacks/evidence-archive-2026-11-04/docs/evidence/item-913/bots-events-r3.sqlite, md5 0e218b327396c7d0a57b1e15bbc57f3b (slice bots-events.sqlite
  `.backup`, guid 33 = Tsteer). Queries: `acceptance-r3.sql` / `acceptance-r3.out`. Fixed walk result 9328 (tip 57d881e74b),
  build A walk result 10418 (645f9717b3 = tip + revert of 8f0fbea0a1, branch tmp/buildA), control result 14844 (fly start 14.. then steer).
