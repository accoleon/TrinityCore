--
-- Player bots (local): the mouth of Moonclaw Cavern (Val'sharah), a two-way `walk` link (`bot_nav_link`).
--
-- The inside of the cavern is a navmesh island of its own (no polygon of it borders the outdoor mesh); its border runs
-- under 2 yd from the border of the outdoor mesh in the mouth, over a floor a player walks across. Mouth A stands on
-- the outdoor mesh, mouth B on the cavern's, each inside its own border. The straight line between them, and from the
-- points around each mouth to the other, passes the walk validator both ways.
--
-- Idempotent: rows upsert on (map_id + both mouths), the table's unique key.
--

INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (1220, 2458.0, 6137.0, 158.6, 2464.5, 6134.0, 157.6, 3, 1, 'walk', 'Moonclaw Cavern mouth (Val''sharah): the outdoor mesh to the cavern floor, a navmesh island behind a seam under 2 yd wide', 1, 'slice-i2040')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
