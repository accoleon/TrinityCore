--
-- Player bots (local): the two 'Jump down here' drops and the wooden planks of the Westfall (5-70) guide's walk to the Deadmines
-- portal (guide order 71, quest 26320 A Vision of the Past), as one-way `drop` links (`bot_nav_link`).
--
-- The Defias Hideout cellar floor (z 36.2) has a hole down to the mine tunnel (z 23.8); the navmesh has no
-- polygon across it (`.bots navpath` from the cellar to (-11130.7, 1501.0, 23.7): 1 polygon, reached 0), and a
-- bot inside the guide's 10 yd radius on the cellar floor, 12 yd over the point, steered blocked until the step
-- budget ran out. From mouth A (on the cellar mesh, at its edge) the open-world crossing (BotSteer PlanNavLink)
-- runs level over the hole to above mouth B, then down to B on the tunnel's mesh. The second drop is the ledge
-- (z 33.1) above the portal cave (z 27.7) at Westfall/17 38.24,54.47.
--
-- Checked: `.bots walkcheck ... drop` ok for both segments of each hop; `.bots walkprobe` at B: vmap floor 23.80
-- under the hole; dev-tools/nav-links --routes: B1 -> the next row (-11170.89, 1540.91, 20.31) NORMAL in 13
-- polygons (map 0 tiles).
--
-- The walk-out (orders 75-76) crosses the wooden planks beside that hole at the cellar's height: the mine path's
-- end (polygon 1152, -11126.1,1506.4,36.2) and the cellar (polygon 1132, -11132.0,1496.8,36.2) are two islands
-- (`.bots navpath` from 1152 to 1132: reached 0; from row 182's point to 1152: NORMAL 8 polygons; from 1132 to the
-- next rows 26189/26190/26193: NORMAL). A two-way `walk` link joins them: `.bots walkcheck` ok both ways (23 steps,
-- max above 0.16), `.bots walkprobe` floor 36.20 at five points along the line.
--
-- Idempotent: rows upsert on (map_id + both mouths), the table's unique key.
--

INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (0, -11132.0, 1496.8, 36.2, -11132.4, 1502.2, 23.8, 3, 0, 'drop', 'Defias Hideout cellar (Westfall): the hole down to the mine tunnel, guide ''Jump down here'' Westfall/17 64.78,25.23 (quest 26320, item 1069)', 1, 'slice-i1069'),
  (0, -11218.4, 1622.0, 33.1, -11218.4, 1626.4, 27.7, 3, 0, 'drop', 'Defias Hideout mine: the ledge down to the Deadmines portal cave, guide ''Jump down here'' Westfall/17 38.24,54.47 (quest 26320, item 1069)', 1, 'slice-i1069'),
  (0, -11126.1, 1506.4, 36.2, -11132.0, 1496.8, 36.2, 3, 1, 'walk', 'Defias Hideout cellar: the wooden planks beside the hole, guide ''Cross the wooden planks'' Westfall/17 63.73,23.83 (Westfall 5-70 order 75); the mine path''s polygon 1152 and the cellar''s 1132 are two navmesh islands (quest 26320 walk-out, item 1069)', 1, 'slice-i1069')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
