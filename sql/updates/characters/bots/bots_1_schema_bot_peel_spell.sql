CREATE TABLE IF NOT EXISTS `bot_peel_spell` (
  `spell_id` int unsigned NOT NULL,
  `kind` enum('drop','push') COLLATE utf8mb4_unicode_ci NOT NULL,
  `comment` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`spell_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
