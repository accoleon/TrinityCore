-- The amount of the shields creatures put on themselves whose spell gives none (a script sets it), as a share of the creature's maximum health.
-- The gather projection reads it, and writes what it sees on a creature when that is more.
CREATE TABLE IF NOT EXISTS `bot_creature_shield` (
  `spell` int unsigned NOT NULL,
  `health_share` float NOT NULL DEFAULT 0,
  PRIMARY KEY (`spell`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Rumbling Ward of a Terra Rumbler.
INSERT IGNORE INTO `bot_creature_shield` (`spell`, `health_share`) VALUES (1296518, 0.2);
