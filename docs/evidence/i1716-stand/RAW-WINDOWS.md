# Raw windows for i1716-stand

- `stacks/evidence-archive-20261211/docs/evidence/i1716-stand/bots-events-snapshot.sqlite` (md5 d4c25d4ba014b7b582cb1b40dd612ed2): slice i1716s bot
  event log after the last pull. Encounter rows: 1 before (the 8 yd hold, instrumented); 2 the held spot without the
  walking-hazard test; 3 interrupted by a restart; 4 the walking-hazard test without the cast wait during a walk;
  5, 6 and 8 the final code; 7 the in-or-out-first slot search (reverted).
  `stand-moves.py <file> <row>` reads the stand_walk, move_interrupt, encounter move and stand_release events of one row.
