--
-- Player bots (local): validated instance/dungeon traversal links (`bot_nav_link`).
--
-- Roadmap item 224's authoring half: emitted by dev-tools/nav-links, which
-- validated every pair below offline against the shipped navmeshes before it
-- wrote anything. The file exists only because the whole set validated.
--
--   candidates  /tmp/i1763rd/links-in.json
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
--   3004  NEEDED          NOPATH              3    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 32 deg round the well, ledge end, reconstructed; the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED          NOPATH            322    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 57 deg round the well, outer sarcophagus (244.62, 60.48); the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED          NOPATH            322    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 79 deg round the well, outer sarcophagus (219.17, 69.98); the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED          NOPATH            322    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 84 deg round the well, outer sarcophagus (213.49, 70.81); the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED          NOPATH            322    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 96 deg round the well, outer sarcophagus (198.34, 70.81); the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED_OVER_CAP INCOMPLETE        319    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 139 deg round the well, outer sarcophagus (148.96, 49.45); the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED_OVER_CAP INCOMPLETE        319    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 146 deg round the well, outer sarcophagus (141.88, 43.80); the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED_OVER_CAP INCOMPLETE        318    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 156 deg round the well, ledge end, reconstructed; the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED          NOPATH            298    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 205 deg round the well, ledge end, reconstructed; the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED          NOPATH            298    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 221 deg round the well, outer sarcophagus (149.18, -49.46); the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED          NOPATH            298    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 263 deg round the well, outer sarcophagus (196.58, -74.79); the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED          NOPATH            298    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 277 deg round the well, outer sarcophagus (214.59, -75.27); the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED          NOPATH            298    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 282 deg round the well, outer sarcophagus (222.53, -75.34); the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED          NOPATH            298    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 303 deg round the well, outer sarcophagus (247.14, -63.02); the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--   3004  NEEDED          NOPATH              2    0.0y  The Venomous Abyss Soulcoil Well (Nek'zali the Soulcoiler): drop from the outer ledge to the arena floor, 328 deg round the well, ledge end, reconstructed; the ledge stands about 8 yd above the floor, the navmesh has no polygon across
--

INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (3004, 256.92, 31.75, 530.2, 251.62, 28.43, 522.6, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 32 deg round the well, ledge end, reconstructed; the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 236.94, 48.47, 530.2, 234.65, 44.89, 522.4, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 57 deg round the well, outer sarcophagus (244.62, 60.48); the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 216.57, 56.3, 530.2, 215.73, 51.88, 522.9, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 79 deg round the well, outer sarcophagus (219.17, 69.98); the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 211.68, 54, 529.8, 211.17, 49.28, 522.7, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 84 deg round the well, outer sarcophagus (213.49, 70.81); the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 199.87, 56.25, 530.2, 200.48, 50.54, 522.6, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 96 deg round the well, outer sarcophagus (198.34, 70.81); the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 163.26, 36.97, 530.2, 166.08, 34.5, 522.7, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 139 deg round the well, outer sarcophagus (148.96, 49.45); the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 158.04, 32.69, 530.2, 161.33, 30.42, 522.9, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 146 deg round the well, outer sarcophagus (141.88, 43.80); the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 154.67, 22.59, 530.2, 161.75, 19.44, 522.2, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 156 deg round the well, ledge end, reconstructed; the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 155.07, -23.85, 530.2, 161.41, -20.89, 522.2, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 205 deg round the well, ledge end, reconstructed; the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 163.57, -36.94, 530.2, 166.59, -34.31, 522.6, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 221 deg round the well, outer sarcophagus (149.18, -49.46); the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 198.91, -56.01, 530.2, 199.49, -51.29, 522.4, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 263 deg round the well, outer sarcophagus (196.58, -74.79); the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 212.32, -55.8, 530.2, 211.56, -49.35, 522.8, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 277 deg round the well, outer sarcophagus (214.59, -75.27); the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 218.14, -55.58, 530.1, 217.22, -51.43, 522.3, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 282 deg round the well, outer sarcophagus (222.53, -75.34); the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 237.28, -48.02, 530.2, 234.8, -44.26, 522.4, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 303 deg round the well, outer sarcophagus (247.14, -63.02); the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd'),
  (3004, 256.49, -31.85, 530.2, 251.62, -28.8, 523, 4, 0, 'drop', 'The Venomous Abyss Soulcoil Well (Nek''zali the Soulcoiler): drop from the outer ledge to the arena floor, 328 deg round the well, ledge end, reconstructed; the ledge stands about 8 yd above the floor, the navmesh has no polygon across', 1, 'slice-i1763rd')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
