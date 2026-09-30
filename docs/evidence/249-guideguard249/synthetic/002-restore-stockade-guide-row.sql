-- guideguard249 (roadmap item 249): undo of 001-inject-out-of-instance-step.sql.
-- Both positional rows of the Stockade guide's first two orders back to their compiled points, so
-- the control arm runs the guide exactly as the compiler wrote it.
--   order 1 (id 170492): (145.5, 0.7)      - the compiled point
--   order 0 (id 158031): (48.6991, 0.367353) - the compiled point (the zone percentage 50.1/68.2
--                        resolved through the client's UiMapAssignment, item 245's evidence)
UPDATE bot_guide_step SET world_x = 145.5,    world_y = 0.7        WHERE id = 170492;
UPDATE bot_guide_step SET world_x = 48.6991,  world_y = 0.367353   WHERE id = 158031;
SELECT id, step_order, action, coord_frame, ROUND(world_x, 4) AS world_x, ROUND(world_y, 4) AS world_y
  FROM bot_guide_step WHERE id IN (158031, 170492) ORDER BY step_order;
