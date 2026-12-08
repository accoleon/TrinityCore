-- The Venomous Abyss (map 3004), The Tomb of Ula'tek: walk links over the two bridges of The Coiled Altar (gameobjects
-- 99401606 and 99401607, entry 99138504). The navmesh has no gameobjects, so the 34 yd holes of the raid WMO between the
-- entrance corridor (floor edge x 1074.5) and the altar (x 1108.8), and between the altar (x 1207.5) and the far landing
-- (x 1240.9), split it into three components. dev-tools/nav-links --routes: every mouth anchors and each side's walk
-- (entrance to near mouth, far mouth to the altar, the altar to the second link, the landing to Ula'tek) is FOLLOWABLE.
-- Both links run one way, toward Ula'tek: a raid finder raid released after a wipe returns at the tomb entrance, and a
-- bot that stalls in a far mouth would otherwise take the same link back across the hole.
INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `comment`, `verified`, `created_by`)
VALUES
  (3004, 1071, 0, 447.1, 1112, 0, 447.5, 4, 0, 'walk', 'The Venomous Abyss Coiled Altar west bridge: the tomb entrance corridor to The Coiled Altar over gameobject 99138504; the WMO hole x 1074.5..1108.8 splits the navmesh', 1, 'slice-i1385f'),
  (3004, 1203, 0, 447.3, 1245, 0, 447.2, 4, 0, 'walk', 'The Venomous Abyss Coiled Altar east bridge: The Coiled Altar to the landing toward Ula''tek over gameobject 99138504; the WMO hole x 1207.5..1240.9 splits the navmesh', 1, 'slice-i1385f')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
