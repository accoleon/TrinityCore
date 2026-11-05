--
-- Player bots (local): validated instance/dungeon traversal links (`bot_nav_link`).
--
-- Roadmap item 224's authoring half: emitted by dev-tools/nav-links, which
-- validated every pair below offline against the shipped navmeshes before it
-- wrote anything. The file exists only because the whole set validated.
--
--   candidates  stacks/active/slice-i705/work/links.json
--   navmeshes   /home/accoleon/wowmidnight/data/mmaps
--   rule        cap 74 polygons (the core's MAX_PATH_LENGTH), mouth tolerance
--               7y (the core's own FARFROMPOLY bound); one poly cap is
--               never raised - raising it froze the reference's world thread
--
-- The table is the schema migration
-- local_sql_fixes/characters/2026_10_07_02_characters_bot_nav_link.sql;
-- this file is the data. `verified` is whatever the candidate carried: the
-- validator proves polygon topology, not that a crossing survives in-game.
--
-- Idempotent: rows upsert on (map_id + both mouths), the table's unique key, so
-- re-applying an edited file updates the rows it names instead of duplicating
-- them. A link this file later drops is not deleted by re-applying it.
--
-- 2 link row(s):
--
--   map   rollup           verdict         polys   length  link
--    654  NEEDED          NOPATH             20    0.0y  Gilneas Forsaken ship 1 (Captain Anson 36397, quest 14382): raised deck -> stair to the main deck and hold; the mmap splits the deck into a 20-poly island at a 1.1 yd seam (item 705)
--    654  NEEDED          NOPATH             20    0.0y  Gilneas Forsaken ship 2 (Captain Morris 36399, quest 14382): raised deck -> stair to the main deck and hold; the mmap splits the deck into a 20-poly island at a 0.3 yd seam (item 705)
--

INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (654, -2102.6, 2682.6, 18.3, -2105.6, 2679.4, 15, 3, 1, 'walk', 'Gilneas Forsaken ship 1 (Captain Anson 36397, quest 14382): raised deck -> stair to the main deck and hold; the mmap splits the deck into a 20-poly island at a 1.1 yd seam (item 705)', 1, 'slice-i705'),
  (654, -2202.6, 2582.7, 18.6, -2205.5, 2578.7, 14.8, 3, 1, 'walk', 'Gilneas Forsaken ship 2 (Captain Morris 36399, quest 14382): raised deck -> stair to the main deck and hold; the mmap splits the deck into a 20-poly island at a 0.3 yd seam (item 705)', 1, 'slice-i705')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
