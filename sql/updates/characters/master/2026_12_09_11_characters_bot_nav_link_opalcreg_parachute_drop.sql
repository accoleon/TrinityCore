--
-- Player bots (local): the parachute jump into the Opalcreg pit (Isle of Dorn, map 2552), a one-way `drop` link
-- (`bot_nav_link`) whose use is the Parachute gameobject 453062 beside the Third Mine Blind.
--
-- The guide 'Intro & Isle of Dorn (Full Zone)' step 262 is quest 82797 'Hit Rock Bottom' objective 'Opalcreg explored'
-- (quest_objectives 450858, AREA_TRIGGER_ENTER 33862: the server-side areatrigger spawn 103, a cylinder of radius 60
-- from z -42.1 up 7 yd at 1622.47,-2412.86). The pit floor under it (z -49.41) is a navmesh island apart from the rim:
-- from the rim at (1628, -2393, 75) the walk to it is `direct:4` and the wide search ends `unreached` after 30138 nodes,
-- so a bot stood at the rim until island recovery moved it away.
--
-- The Parachute (gameobject 453062, a goober at 1628.19,-2381.84,80.79) casts spell 454504 on its user: the kill credit
-- 226301 ('Parachute equipped') and the override bar 2902, whose spell 456509 'Parachute' is a feather fall
-- (SPELL_AURA_FEATHER_FALL) for 120 s. BotSteer's crossing uses the object, casts 456509 and takes the drop only with
-- the feather fall up.
--
-- Mouth A is the rim's slope 6 yd from the Parachute (vmap floor 78.63 at 1628,-2388); the drop runs level to over mouth B
-- and down. B is the pit floor at the trigger's centre (`.bots floors 2552 1622.47 -2412.86`: one surface, z -49.41, open
-- above); the floors along the level leg are the pit floor (-47.9 to -49.2) and the rim's slope below the line.
--
-- Idempotent: rows upsert on (map_id + both mouths), the table's unique key.
--

INSERT INTO `bot_nav_link`
  (`map_id`, `from_x`, `from_y`, `from_z`, `to_x`, `to_y`, `to_z`, `radius`, `bidirectional`, `kind`, `use_type`, `use_entry`, `comment`, `verified`, `created_by`)
VALUES
  (2552, 1628.0, -2388.0, 78.6, 1622.47, -2412.86, -49.41, 3, 0, 'drop', 'gameobject', 453062, 'Opalcreg pit (Isle of Dorn): the parachute jump from the Third Mine Blind to the pit floor, with the Parachute 453062''s feather fall (quest 82797 Hit Rock Bottom, item 1665)', 1, 'slice-i1665')
AS `new`
ON DUPLICATE KEY UPDATE
  `radius` = `new`.`radius`,
  `bidirectional` = `new`.`bidirectional`,
  `kind` = `new`.`kind`,
  `use_type` = `new`.`use_type`,
  `use_entry` = `new`.`use_entry`,
  `comment` = `new`.`comment`,
  `verified` = `new`.`verified`,
  `created_by` = `new`.`created_by`;
