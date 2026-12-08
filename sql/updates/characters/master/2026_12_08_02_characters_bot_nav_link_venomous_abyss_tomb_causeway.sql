--
-- Player bots (local): validated instance/dungeon traversal links (`bot_nav_link`).
--
-- Roadmap item 224's authoring half: emitted by dev-tools/nav-links, which
-- validated every pair below offline against the shipped navmeshes before it
-- wrote anything. The file exists only because the whole set validated.
--
--   candidates  docs/evidence/i1385/run7/nav-link-candidates.json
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
-- 4 link row(s):
--
--   map   rollup           verdict         polys   length  link
--   3004  NEEDED_OVER_CAP INCOMPLETE       2698    0.0y  The Venomous Abyss east tomb bridge: hall braziers to The Lost Explorers' platform over gameobject 99138501 (withdrawn while the explorers are fought); the WMO hole x 685.6..711.6, y 379.3..412.9 splits it (item 1385)
--   3004  NEEDED          NOPATH             49    0.0y  The Venomous Abyss west tomb bridge: The Lost Explorers' platform to the venom hall toward Sszorak over gameobject 99138503 (extended once the explorers are done); the WMO hole y 527.6..561.8 splits the navmesh (item 1385)
--   3004  NEEDED_OVER_CAP INCOMPLETE        787    0.0y  The Venomous Abyss Sszorak southwest causeway: the hall to Sszorak's arena over gameobject 99138502; the navmesh has no gameobjects, so the diagonal WMO hole between x-y -152 and -108 splits it (item 1385)
--   3004  NEEDED          NOPATH             49    0.0y  The Venomous Abyss north tomb bridge: The Lost Explorers' platform to Mor'zahi's Tomb over gameobject 99138501 (withdrawn while the explorers are fought); the WMO hole x 756.3..789.8 splits the navmesh (item 1385)
--

INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (3004, 698.6, 377.5, 451.6, 698.6, 414.5, 451.8, 4, 1, 'walk', 'The Venomous Abyss east tomb bridge: hall braziers to The Lost Explorers'' platform over gameobject 99138501 (withdrawn while the explorers are fought); the WMO hole x 685.6..711.6, y 379.3..412.9 splits it (item 1385)', 1, 'slice-i1385e'),
  (3004, 698.6, 525.5, 451.9, 698.6, 563.5, 451.9, 4, 1, 'walk', 'The Venomous Abyss west tomb bridge: The Lost Explorers'' platform to the venom hall toward Sszorak over gameobject 99138503 (extended once the explorers are done); the WMO hole y 527.6..561.8 splits the navmesh (item 1385)', 1, 'slice-i1385e'),
  (3004, 326, 488, 528.3, 357, 457, 528.7, 4, 1, 'walk', 'The Venomous Abyss Sszorak southwest causeway: the hall to Sszorak''s arena over gameobject 99138502; the navmesh has no gameobjects, so the diagonal WMO hole between x-y -152 and -108 splits it (item 1385)', 1, 'slice-i1385e'),
  (3004, 754, 470.4, 451.7, 792, 470.4, 451, 4, 1, 'walk', 'The Venomous Abyss north tomb bridge: The Lost Explorers'' platform to Mor''zahi''s Tomb over gameobject 99138501 (withdrawn while the explorers are fought); the WMO hole x 756.3..789.8 splits the navmesh (item 1385)', 1, 'slice-i1385e')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
