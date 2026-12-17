--
-- Player bots (local): instance traversal links (`bot_nav_link`), The Venomous Abyss (map 3004), the Blood Sacrifice Altar.
--
-- The Writhing Behemoth's Tail Whip (spell 1299461, SpellEffect 144 knock back to dest: speed xy 7.5 = misc value 75 / 10,
-- speed z 30 = base points 300 / 10, from the caster) throws the members behind it east onto the altar's slopes and the
-- ledge island west of it (x 364-377, y 36-52, z 527-533). The landing spots are off the navmesh or on a closed navmesh
-- island, so no walk leads back to the raid's floor. One-way `drop` links lead off them to the floor (z 516-526).
--
-- Validation (dev-tools/nav-links --report, data/mmaps; `.bots walkcheck ... drop` on map 3004):
--   link                                         nav-links           far mouth from the raid floor (358.4, 6.7, 516.4)  walkcheck
--   slope (361, 41, 534) -> (358, 34, 516)      UNANCHORED (off mesh) NORMAL                                            ok from 7 landing points
--   slope (360, 38, 524) -> (358, 34, 516)      UNANCHORED (off mesh) NORMAL                                            ok from 5 landing points (to (358, 36, 516.5) the drop met a step_up after the walk to the mouth)
--   slope (356, 43, 527) -> (358, 36, 516.5)    off mesh             NORMAL                                            ok
--   floor island (367, 29, 516) -> (366, 24, 518) walk: NEEDED_OVER_CAP (no corridor), walkcheck walk ok
--   slope (362, 31, 523) -> (366, 24, 518)      NEEDED  NOPATH       NORMAL                                            ok from 4 landing points
--   slope (367, 30, 519) -> (366, 24, 518)      off mesh             NORMAL                                            ok
--   island south (379, 35, 530) -> (378, 39, 526) UNANCHORED (off mesh) NORMAL                                          ok, and from (377.3, 36.1, 530.4)
--   island north-east (374, 48, 530) -> (376, 49, 525) NEEDED NOPATH  NORMAL                                            ok
--   west rock island (339, 41, 519) -> (336, 30, 520.5) (the island over the pool's west arm; landing (341, 43, 518))
--                                                                                                                   ok from (341, 43, 518), (340, 44, 519.2), (342, 42, 518.5)
--   west rock slope (341.5, 45, 523) -> (339, 41, 519) (the landing (342, 47, 523), off mesh; a walk of 2.5 yd to the
--                                                    cliff edge, the drop ends in the island link's mouth)  ok, and from (342, 47, 523)
-- The island's east and south-east edges are left out: the drop's head ray clears their overhang by under 2 yd
-- (head_hit for a bot of greater height). A near mouth off the navmesh is where the knockback lands: TryNavLinkCross takes a link by the bot's distance to its
-- near mouth, not by a path to it. The blood pool under the altar's east edge (liquid 1256, level 501.5, navmesh islands
-- at z 501-507) has no way up: the nearest floor polygon is 13.9 yd above its edge, so it gets no link.
-- Re-applying replaces this file's rows (the DELETE is scoped to its created_by).
DELETE FROM `bot_nav_link` WHERE `map_id` = 3004 AND `created_by` = 'slice-i1823st';
INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (3004, 361.1, 41.0, 533.7, 358.0, 34.0, 516.0, 3, 0, 'drop', 'Blood Sacrifice Altar: Tail Whip landing on the altar east slope (361, 41, 534) to the floor', 1, 'slice-i1823st'),
  (3004, 359.6, 38.2, 524.0, 358.0, 34.0, 516.0, 3, 0, 'drop', 'Blood Sacrifice Altar: Tail Whip landing on the altar east slope (360, 38, 524) to the floor', 1, 'slice-i1823st'),
  (3004, 356.3, 42.7, 527.0, 358.0, 36.0, 516.5, 2, 0, 'drop', 'Blood Sacrifice Altar: Tail Whip landing on the altar east slope (356, 43, 527) to the floor', 1, 'slice-i1823st'),
  (3004, 367.3, 28.8, 516.4, 366.0, 24.0, 518.0, 3, 0, 'walk', 'Blood Sacrifice Altar: the floor island east of the altar (x 367-380, y 24-32, z 517) up its step to the floor', 1, 'slice-i1823st'),
  (3004, 362.2, 31.4, 523.1, 366.0, 24.0, 518.0, 3, 0, 'drop', 'Blood Sacrifice Altar: Tail Whip landing on the altar east slope (362, 31, 523) to the floor', 1, 'slice-i1823st'),
  (3004, 366.6, 29.9, 518.7, 366.0, 24.0, 518.0, 2, 0, 'drop', 'Blood Sacrifice Altar: Tail Whip landing on the altar east slope (367, 30, 519) to the floor', 1, 'slice-i1823st'),
  (3004, 379.2, 34.8, 529.9, 378.0, 39.0, 526.05, 3, 0, 'drop', 'Blood Sacrifice Altar: ledge island south end (379, 35, 530) to the floor', 1, 'slice-i1823st'),
  (3004, 373.61, 47.84, 529.56, 376.43, 49.34, 524.78, 3, 0, 'drop', 'Blood Sacrifice Altar: ledge island north-east edge to the floor', 1, 'slice-i1823st'),
  (3004, 339.0, 40.5, 518.5, 336.0, 30.0, 520.5, 3, 0, 'drop', 'Blood Sacrifice Altar: the rock island west of the altar over the Deadly Venom pool (x 338-343, y 40-47, z 517-521) to the floor', 1, 'slice-i1823st'),
  (3004, 341.5, 44.6, 522.8, 339.0, 40.5, 518.5, 3, 0, 'drop', 'Blood Sacrifice Altar: Tail Whip landing on the rock slope west of the altar (342, 47, 523) to the rock island below', 1, 'slice-i1823st')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
