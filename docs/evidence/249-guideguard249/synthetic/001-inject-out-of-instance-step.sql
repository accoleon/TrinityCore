-- guideguard249 (roadmap item 249): the deterministic out-of-instance step.
--
-- The defect (WC, map 43) is a *data* fact - the guide's zone percentages were
-- resolved against the Barrens' own map rectangle, so every positional row sits
-- ~2400 yd from the instance's entrance. A slice must not depend on the live bad
-- data, so the same shape is injected into the Stockade's own guide instead: the
-- one positional row of order 1 (the run's second instruction) is moved 2400 yd
-- away in y, 19 yd from the run's entrance row in x - the far-away-in-one-axis
-- shape WC's rows have.
--
-- characters.bot_guide_step, map 34, guide 'Dungeon Guides\Classic Dungeons\The
-- Stormwind Stockade', order 1 ('objective'), arrive_radius 5.
--   before: (145.5, 0.7)   - 79 yd from world_safe_locs 3599 (66.8395, 0.820416)
--   after:  (47.5, 2400.7) - 2400 yd from it (the guard's bound is 2000)
--
-- Apply (the guide rows are loaded once at worldserver start, so the container
-- must be restarted after this):
--   mysql characters < 001-inject-out-of-instance-step.sql
-- Undo:
--   mysql characters < 002-restore-stockade-guide-row.sql
UPDATE bot_guide_step
   SET world_x = 47.5, world_y = 2400.7
 WHERE id = 170492;
SELECT id, step_order, action, coord_frame, ROUND(world_x, 1) AS world_x, ROUND(world_y, 1) AS world_y
  FROM bot_guide_step WHERE id = 170492;
