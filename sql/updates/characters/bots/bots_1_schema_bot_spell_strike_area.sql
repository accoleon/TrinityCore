CREATE TABLE IF NOT EXISTS `bot_spell_strike_area` (
  `spell_id` int unsigned NOT NULL,
  `strike_spell_id` int unsigned NOT NULL,
  `needs_aura` int unsigned NOT NULL DEFAULT '0',
  `comment` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`spell_id`,`needs_aura`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
