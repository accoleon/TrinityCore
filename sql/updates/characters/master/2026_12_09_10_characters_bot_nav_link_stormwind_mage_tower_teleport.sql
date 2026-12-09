--
-- Player bots (local): the Stormwind Mage Tower's walk-on teleports as one-way `teleport` links (`bot_nav_link`).
--
-- The portal room under the Mage Tower is a navmesh island of its own, reached only through the static areatrigger
-- spawn on the tower's top floor (a teleport action to world_safe_locs "Stormwind - Mage Entrance Target"); the
-- spawn beside the portal room's exit teleports back up (world_safe_locs "Stormwind - Mage Exit Target").
-- Mouth A is the pad's center, mouth B the safe location it teleports to. The open-world crossing (BotSteer
-- PlanNavLink) walks the bot to within the radius of the pad, then onto it, and the pad's teleport crosses.
--
-- Idempotent: rows upsert on (map_id + both mouths), the table's unique key.
--

INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (0, -9016.11, 876.14, 148.62, -9003.3, 868.67, 64.86, 6, 0, 'teleport', 'Stormwind Mage Tower: the top floor''s teleport pad down to the portal room', 1, 'slice-i1356'),
  (0, -8999.87, 864.14, 65.89, -9014.86, 874.33, 148.62, 6, 0, 'teleport', 'Stormwind Mage Tower: the portal room''s teleport pad up to the top floor', 1, 'slice-i1356')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
