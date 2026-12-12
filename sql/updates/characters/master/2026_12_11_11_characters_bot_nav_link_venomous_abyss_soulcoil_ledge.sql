--
-- Player bots (local): validated instance/dungeon traversal links (`bot_nav_link`).
--
-- Roadmap item 224's authoring half: emitted by dev-tools/nav-links, which
-- validated every pair below offline against the shipped navmeshes before it
-- wrote anything. The file exists only because the whole set validated.
--
--   candidates  the outer-ledge lip and floor points along the radial from the Soulcoil Well (205.82, -0.18)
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
-- 15 link row(s):
--
--   map   rollup           verdict         polys   length  link
--   3004  NEEDED          NOPATH            322    0.0y  Soulcoil Well outer ledge to the arena floor, 38 deg round the well, ledge end, reconstructed
--   3004  NEEDED          NOPATH            322    0.0y  Soulcoil Well outer ledge to the arena floor, 57 deg round the well, outer sarcophagus (244.62, 60.48)
--   3004  NEEDED          NOPATH            322    0.0y  Soulcoil Well outer ledge to the arena floor, 79 deg round the well, outer sarcophagus (219.17, 69.98)
--   3004  NEEDED          NOPATH            322    0.0y  Soulcoil Well outer ledge to the arena floor, 84 deg round the well, outer sarcophagus (213.49, 70.81)
--   3004  NEEDED          NOPATH            322    0.0y  Soulcoil Well outer ledge to the arena floor, 96 deg round the well, outer sarcophagus (198.34, 70.81)
--   3004  NEEDED_OVER_CAP INCOMPLETE        319    0.0y  Soulcoil Well outer ledge to the arena floor, 139 deg round the well, outer sarcophagus (148.96, 49.45)
--   3004  NEEDED_OVER_CAP INCOMPLETE        319    0.0y  Soulcoil Well outer ledge to the arena floor, 146 deg round the well, outer sarcophagus (141.88, 43.80)
--   3004  NEEDED_OVER_CAP INCOMPLETE        318    0.0y  Soulcoil Well outer ledge to the arena floor, 152 deg round the well, ledge end, reconstructed
--   3004  NEEDED          NOPATH            298    0.0y  Soulcoil Well outer ledge to the arena floor, 205 deg round the well, ledge end, reconstructed
--   3004  NEEDED          NOPATH            298    0.0y  Soulcoil Well outer ledge to the arena floor, 221 deg round the well, outer sarcophagus (149.18, -49.46)
--   3004  NEEDED          NOPATH            298    0.0y  Soulcoil Well outer ledge to the arena floor, 263 deg round the well, outer sarcophagus (196.58, -74.79)
--   3004  NEEDED          NOPATH            298    0.0y  Soulcoil Well outer ledge to the arena floor, 277 deg round the well, outer sarcophagus (214.59, -75.27)
--   3004  NEEDED          NOPATH            298    0.0y  Soulcoil Well outer ledge to the arena floor, 282 deg round the well, outer sarcophagus (222.53, -75.34)
--   3004  NEEDED          NOPATH            298    0.0y  Soulcoil Well outer ledge to the arena floor, 303 deg round the well, outer sarcophagus (247.14, -63.02)
--   3004  NEEDED          NOPATH            298    0.0y  Soulcoil Well outer ledge to the arena floor, 324 deg round the well, ledge end, reconstructed
--

-- The Venomous Abyss (map 3004), the Soulcoil Well arena (Nek'zali the Soulcoiler, DungeonEncounter 3470): one-way `drop`
-- links from the outer ledge (z 530-533, 55-77 yd from the well, where 11 Profaned Sarcophagi stand) down to the arena
-- floor (z 522.5). The ledge meets the floor in a slope of about 70 degrees (`.bots walkprobe` along the 263 deg radial:
-- vmap 529.97 at 55.5 yd, 527.67 at 54.5, 524.85 at 53.5, 522.72 at 52.5), so the navmesh has two ledge islands (-y and
-- +y of the entrance ramp) with no polygon to the floor. Mouth A is on the ledge mesh at its inner edge, mouth B on the
-- floor mesh whose path reaches the well (dev-tools/nav-links: every row NEEDED, B -> well NORMAL); 11 links lie on the
-- radials of the outer sarcophagi and 4 at the ledge islands' ends (38, 152, 205, 324 deg, positions reconstructed).
-- `.bots walkcheck ... drop`: verdict ok for all 15. Nothing climbs back up: the slope is not walkable.
-- Re-applying replaces this file's rows (the DELETE is scoped to its created_by).
DELETE FROM `bot_nav_link` WHERE `map_id` = 3004 AND `created_by` = 'slice-i1763rd';
INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (3004, 251.92, 35.83, 530.2, 248.77, 33.37, 522.7, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 38 deg round the well, ledge end, reconstructed', 1, 'slice-i1763rd'),
  (3004, 236.94, 48.47, 530.2, 234.65, 44.89, 522.4, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 57 deg round the well, outer sarcophagus (244.62, 60.48)', 1, 'slice-i1763rd'),
  (3004, 216.57, 56.3, 530.2, 215.73, 51.88, 522.9, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 79 deg round the well, outer sarcophagus (219.17, 69.98)', 1, 'slice-i1763rd'),
  (3004, 211.68, 54, 529.8, 211.17, 49.28, 522.7, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 84 deg round the well, outer sarcophagus (213.49, 70.81)', 1, 'slice-i1763rd'),
  (3004, 199.87, 56.25, 530.2, 200.48, 50.54, 522.6, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 96 deg round the well, outer sarcophagus (198.34, 70.81)', 1, 'slice-i1763rd'),
  (3004, 163.26, 36.97, 530.2, 166.08, 34.5, 522.7, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 139 deg round the well, outer sarcophagus (148.96, 49.45)', 1, 'slice-i1763rd'),
  (3004, 158.04, 32.69, 530.2, 161.33, 30.42, 522.9, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 146 deg round the well, outer sarcophagus (141.88, 43.80)', 1, 'slice-i1763rd'),
  (3004, 155.05, 26.81, 530.2, 159.03, 24.7, 522.3, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 152 deg round the well, ledge end, reconstructed', 1, 'slice-i1763rd'),
  (3004, 155.07, -23.85, 530.2, 161.41, -20.89, 522.2, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 205 deg round the well, ledge end, reconstructed', 1, 'slice-i1763rd'),
  (3004, 163.57, -36.94, 530.2, 166.59, -34.31, 522.6, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 221 deg round the well, outer sarcophagus (149.18, -49.46)', 1, 'slice-i1763rd'),
  (3004, 198.91, -56.01, 530.2, 199.49, -51.29, 522.4, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 263 deg round the well, outer sarcophagus (196.58, -74.79)', 1, 'slice-i1763rd'),
  (3004, 212.32, -55.8, 530.2, 211.56, -49.35, 522.8, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 277 deg round the well, outer sarcophagus (214.59, -75.27)', 1, 'slice-i1763rd'),
  (3004, 218.14, -55.58, 530.1, 217.22, -51.43, 522.3, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 282 deg round the well, outer sarcophagus (222.53, -75.34)', 1, 'slice-i1763rd'),
  (3004, 237.28, -48.02, 530.2, 234.8, -44.26, 522.4, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 303 deg round the well, outer sarcophagus (247.14, -63.02)', 1, 'slice-i1763rd'),
  (3004, 252.54, -34.13, 530.2, 249.71, -32.07, 523.1, 4, 0, 'drop', 'Soulcoil Well outer ledge to the arena floor, 324 deg round the well, ledge end, reconstructed', 1, 'slice-i1763rd')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
