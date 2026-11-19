--
-- Player bots (local): the drop off the Defias Hideout's front awning to the Moonbrook street (Westfall), a one-way `drop`
-- link (`bot_nav_link`), for the Westfall (5-70) guide's walk into the building (guide order 71, quest 26320 A Vision of
-- the Past, rows 26166 'Enter the building' and 26167).
--
-- The awning over the hideout's door (WMO 499 group 177, outdoors, z 51-56 at (-11077..-11093, 1522..1537)) is a
-- navmesh island of 5 polygons: `.bots navpath` from (-11077, 1522, 58) to the room's floor at row 26167
-- (-11079.0, 1498.7, 43.33): searched 5, reached 0, the corridor ends at the awning's edge. With no floor of row 26167
-- walkable from there, the floor rule fell back to the floor nearest the bot's height, the hideout's roof at z 63.98
-- (`.bots floors 0 -11079.0 1498.7`: 63.98 outdoors group 177 = the roof, 60.16 and 43.33 indoors group 182), and every
-- steer tick refused the cellar links (`Travel.steer.nav_link_refused stalled=true`) until the step's travel_timeout.
--
-- From mouth A (on the awning, its lower edge) the crossing (BotSteer PlanNavLink) runs level over the edge to above
-- mouth B, then down 7.7 yd to B on the street. Checked: `.bots walkcheck ... drop` ok for both segments (level
-- (-11090.5, 1535.3, 52.2) -> (-11090.5, 1542.0, 52.2), down to 44.4); the straight line at x -11093.3 and -11088 hits
-- the awning's edge beam (head_hit), at -11090.5 it is clear; `.bots walkprobe` at B: floor 44.46; `.bots navpath` from
-- the room's floor (-11079.0, 1498.7, 44) to B: NORMAL, 19 polygons. With the link the floor rule's walk
-- (BotGuideMgr FindWalkableFloor, one link per walk) reaches row 26167's floor 43.33 from the awning.
--
-- Idempotent: rows upsert on (map_id + both mouths), the table's unique key.
--

INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (0, -11090.5, 1535.3, 52.2, -11090.5, 1542.0, 44.4, 2, 0, 'drop', 'Defias Hideout front awning (Westfall): the drop off its lower edge to the Moonbrook street; the awning is a 5-polygon navmesh island over the door (quest 26320 walk-in, item 1070)', 1, 'slice-i1070')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
