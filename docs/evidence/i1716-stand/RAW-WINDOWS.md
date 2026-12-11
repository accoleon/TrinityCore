# Raw windows for i1716-stand

- `stacks/evidence-archive-20261211/docs/evidence/i1716-stand/bots-events-snapshot.sqlite` (md5 47ce05c7b0e8b1b931fd44b86e75bb0a): slice i1716s bot
  event log after pull 4; encounter rows 1 (before: the 8 yd hold, instrumented), 2 (final pull 1, before the
  walking-hazard test), 4 (pull 2, walking-hazard test, before the cast wait during a walk), 5 and 6 (final code).
  `stand-moves.py <file> <row>` reads the stand_walk, move_interrupt, encounter move and stand_release events of one row.
