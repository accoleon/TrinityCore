# Objective rows ahead of the turn-in at route load

- `step104.stage`: two level 14 Alliance bots on the `bb)` and `br)` Waking Shores guides at step 104, quest 66115 held.
- `events.sql` over the run's `bots-events.sqlite` gives `events.txt` (guid 95 `bb)`, guid 96 `br)`): the reorder line per
  guide, step 109 opening as `kill` 189260, the credited talk, objective 427107, the turn-in and step 110 opening. No
  `cursor rewound` and no `step failed` row exists for either bot.
- `reordered-steps.py` (run from the repo root) replays the load-time order over every step holding a turn-in row and
  writes `reordered-steps.tsv`: source, guide, step_order, rows moved. No moved row crosses an accept of its quest and no
  run of consecutive bound rows changes.
