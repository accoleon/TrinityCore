--
-- Player bots (local): validated instance/dungeon traversal links (`bot_nav_link`).
--
-- Roadmap item 224's authoring half: emitted by dev-tools/nav-links, which
-- validated every pair below offline against the shipped navmeshes before it
-- wrote anything. The file exists only because the whole set validated.
--
--   candidates  stacks/active/i967/work/links.json
--   navmeshes   /home/accoleon/wowmidnight/data/mmaps
--   rule        cap 74 polygons (the core's MAX_PATH_LENGTH), mouth tolerance
--               7y (the core's own FARFROMPOLY bound); one poly cap is
--               never raised - raising it froze the reference's world thread
--   portals     tile-border portals joined only where the two edges' heights
--               lie within 2 yd (Detour's findConnectingPolys/overlapSlabs).
--               Without that height test the reader joins the stair at z 106
--               to the street at z 97.5 under it across the tile border at
--               y 533.3 and reports this pair REDUNDANT (52 polygons); with it
--               the platform, the stair and its foot are one 79-polygon island.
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
-- 1 link row(s):
--
--   map   rollup           verdict         polys   length  link
--      0  NEEDED          NOPATH             79    0.0y  Stormwind flight master (Dungar Longdrink 352): foot of the stair from the flight master's platform down to the Trade District street; the mmap ends the stair's polygons 1.6 yd short of the street (item 967)
--

INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (0, -8839, 540, 98.9, -8837.6, 544.6, 97, 3, 1, 'walk', 'Stormwind flight master (Dungar Longdrink 352): foot of the stair from the flight master''s platform down to the Trade District street; the mmap ends the stair''s polygons 1.6 yd short of the street (item 967)', 1, 'slice-i967')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
