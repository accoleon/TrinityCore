CREATE TABLE IF NOT EXISTS `bot_walk_pace` (
  `spec_id` int unsigned NOT NULL DEFAULT '0',
  `ordinal` tinyint unsigned NOT NULL,
  `spell` int unsigned NOT NULL,
  `min_yd` float NOT NULL,
  `kept_for` enum('none','fight','boss') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'none',
  `need_s` int unsigned NOT NULL DEFAULT '0',
  `charges_kept` int NOT NULL DEFAULT '0',
  `comment` varchar(120) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`spec_id`,`ordinal`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
