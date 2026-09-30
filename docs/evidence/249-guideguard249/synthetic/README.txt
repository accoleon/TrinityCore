Two variants of the same test were run (see ../evidence/README.md):
 * 001-inject-out-of-instance-step.sql  - moves ORDER 1's positional row (id 170492) to
   (47.5, 2400.7); this is the row the run walks to once order 0 is done, and it is what the
   BEFORE arm (the unguarded binary) was measured on: the walk to it was issued, 2427 yd to go.
 * the variant the AFTER/control arms use - ORDER 0's positional row (id 158031) at
   (48.7, 2400.4), i.e. 2400 yd from the run's entrance (66.8, 0.8):
     UPDATE bot_guide_step SET world_x = 48.7, world_y = 2400.4 WHERE id = 158031;
   order 0 is the run's first walk, so the guard's answer is read without waiting for the run to
   finish an earlier order. Undo: 002-restore-stockade-guide-row.sql (both rows).
