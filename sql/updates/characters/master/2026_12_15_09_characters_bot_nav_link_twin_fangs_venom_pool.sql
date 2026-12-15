--
-- Player bots (local): validated instance/dungeon traversal links (`bot_nav_link`).
--
-- Roadmap item 224's authoring half: emitted by dev-tools/nav-links, which
-- validated every pair below offline against the shipped navmeshes before it
-- wrote anything. The file exists only because the whole set validated.
--
--   candidates  /tmp/i1712ah/swim-links.json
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
-- 70 link row(s):
--
--   map   rollup           verdict         polys   length  link
--   3004  NEEDED          NOPATH             32    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 182 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 182 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 182 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              8    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 184 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 189 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              8    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 194 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 196 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 201 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              4    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 201 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 206 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 211 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              4    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 208 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 216 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              2    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 225 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              8    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 214 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              3    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 231 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 235 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 238 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              8    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 217 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 243 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 249 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 256 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 265 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              8    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 225 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 276 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 279 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH             20    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 281 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 277 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 283 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 290 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH             20    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 293 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 295 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 308 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              2    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 324 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              2    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 333 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 349 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH             60    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 359 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 0 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 11 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              2    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 27 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              2    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 36 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 52 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              8    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 120 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 65 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH             21    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 68 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 68 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 72 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 83 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 80 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH             21    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 79 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 81 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 93 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              8    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 138 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 104 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 111 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 117 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 122 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 125 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              8    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 145 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 127 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              2    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 135 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 144 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 149 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 154 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              4    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 157 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 159 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 164 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH              8    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 166 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 171 deg round the arena to the platform edge; a fallen player swims up and climbs out
--   3004  NEEDED          NOPATH            218    0.0y  The Twin Fangs venom pool (Pit of Fangs): the bed at 172 deg round the arena to the platform edge; a fallen player swims up and climbs out
--

INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (3004, 531, -3.3, 444.8, 536, -2.6, 468.8, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 182 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 545, -3.5, 444.8, 539, -2.5, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 182 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 558, -3.1, 444.8, 563, -2.9, 468.1, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 182 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 592, -3, 444.8, 587, -3, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 184 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 560, -12.2, 444.8, 566, -11.8, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 189 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 592, -12, 444.8, 587, -12, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 194 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 559.4, -22.8, 444.8, 565.7, -19.7, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 196 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 560, -30, 444.8, 566, -30, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 201 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 592.9, -18.3, 444.8, 587.8, -23, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 201 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 559, -39, 444.8, 566, -39, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 206 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 560, -48, 444.8, 566, -48, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 211 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 599.4, -22, 444.8, 598.3, -27.9, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 208 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 560, -57.3, 444.8, 566, -56.7, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 216 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 571.6, -68, 444.8, 572.5, -63, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 225 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 608.8, -20.7, 444.8, 612.7, -26.5, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 214 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 580.8, -74, 444.8, 581.2, -69, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 231 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 592.3, -69.2, 444.8, 588.2, -63.6, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 235 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 599.8, -64.8, 444.8, 597.8, -60.2, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 238 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 620.6, -14.8, 444.8, 624.8, -20.4, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 217 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 609.8, -59.4, 444.8, 606.2, -54.6, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 243 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 619.3, -54.2, 444.8, 615.2, -48.6, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 249 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 627.1, -50.8, 444.8, 624.9, -45.2, 468.7, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 256 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 635.7, -46.9, 444.8, 634, -42.2, 468.8, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 265 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 630.8, -9.2, 444.8, 633.2, -14.8, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 225 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 648.3, -77, 444.8, 652.6, -79.5, 468.5, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 276 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 654.1, -90.7, 444.8, 658.8, -89, 469.2, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 279 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 660.4, -106.1, 444.8, 664.5, -103.3, 469.2, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 281 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 645, -40.7, 444.8, 642.5, -36.4, 468.7, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 277 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 656.7, -70.6, 444.8, 660.4, -77.7, 468.3, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 283 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 671.3, -84.7, 444.8, 665.5, -88.7, 469.1, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 290 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 680.5, -94, 444.8, 674.4, -97.5, 469.3, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 293 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 655.6, -33, 444.8, 651, -27.7, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 295 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 662.8, -28.8, 444.8, 660.8, -24.2, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 308 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 673.3, -24.2, 444.8, 669.2, -18.6, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 324 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 680.8, -20.9, 444.8, 679.2, -15.1, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 333 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 689, -9.2, 444.8, 683, -8.8, 468.5, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 349 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 650.1, -0.2, 444.8, 655.2, -5.1, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 359 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 689, 0, 444.8, 683, 0, 468.5, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 0 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 689, 9.2, 444.8, 683, 8.8, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 11 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 680.8, 20.9, 444.8, 679.2, 15.1, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 27 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 673.3, 24.2, 444.8, 669.2, 18.6, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 36 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 662.8, 28.8, 444.8, 660.8, 24.2, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 52 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 636.1, 6.7, 444.8, 639.9, 11.3, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 120 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 655.6, 33, 444.8, 651, 27.7, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 65 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 679, 95.6, 444.8, 674, 96.5, 468.8, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 68 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 672.8, 83.2, 444.8, 668.3, 85.2, 469.3, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 68 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 662.3, 68, 444.8, 661.8, 75, 468.7, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 72 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 645, 40.7, 444.8, 642.5, 36.4, 468.8, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 83 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 656.1, 92.7, 444.8, 661.2, 88, 468.9, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 80 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 660.1, 104.3, 444.8, 663.9, 99.7, 468.8, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 79 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 651.8, 73.4, 444.8, 654.8, 77.4, 468.4, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 81 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 637.6, 45.1, 444.8, 633.1, 39.7, 468.8, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 93 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 626.7, 11.8, 444.8, 630.8, 17.4, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 138 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 627.1, 50.8, 444.8, 624.9, 45.2, 468.7, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 104 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 619.3, 54.2, 444.8, 615.2, 48.6, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 111 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 609.8, 59.4, 444.8, 606.2, 54.6, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 117 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 599.8, 64.8, 444.8, 597.8, 60.2, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 122 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 592.3, 69.2, 444.8, 588.2, 63.6, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 125 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 614.8, 17.7, 444.8, 618.7, 23.5, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 145 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 582.3, 75.8, 444.8, 580.1, 69.2, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 127 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 571.6, 68, 444.8, 572.5, 63, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 135 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 560, 57.3, 444.8, 566, 56.7, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 144 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 560, 48, 444.8, 566, 48, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 149 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 559, 39, 444.8, 566, 39, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 154 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 594.1, 19.3, 444.8, 591.4, 23.6, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 157 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 560, 30, 444.8, 566, 30, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 159 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 559.4, 22.8, 444.8, 565.7, 19.7, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 164 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 592, 12, 444.8, 587, 12, 468.6, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 166 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 560, 12.2, 444.8, 566, 11.8, 468.4, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 171 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah'),
  (3004, 541.6, 13.3, 444.8, 537.4, 6.4, 469, 20, 0, 'swim', 'The Twin Fangs venom pool (Pit of Fangs): the bed at 172 deg round the arena to the platform edge; a fallen player swims up and climbs out', 1, 'i1712ah')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
