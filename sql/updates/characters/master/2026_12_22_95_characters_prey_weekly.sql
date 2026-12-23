-- The Prey hunts a character turned in since the weekly reset, by difficulty (1 Normal, 2 Hard, 3 Nightmare).
CREATE TABLE IF NOT EXISTS `character_prey_weekly` (
  `guid` bigint unsigned NOT NULL,
  `difficulty` tinyint unsigned NOT NULL,
  `hunts` int unsigned NOT NULL,
  PRIMARY KEY (`guid`,`difficulty`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
