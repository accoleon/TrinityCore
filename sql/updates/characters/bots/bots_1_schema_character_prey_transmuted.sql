CREATE TABLE IF NOT EXISTS `character_prey_transmuted` (
  `guid` bigint unsigned NOT NULL,
  `difficulty` tinyint unsigned NOT NULL,
  `itemId` int unsigned NOT NULL,
  PRIMARY KEY (`guid`,`difficulty`,`itemId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
