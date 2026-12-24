CREATE TABLE IF NOT EXISTS `bot_creature_shield` (
  `spell` int unsigned NOT NULL,
  `health_share` float NOT NULL DEFAULT '0',
  PRIMARY KEY (`spell`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
