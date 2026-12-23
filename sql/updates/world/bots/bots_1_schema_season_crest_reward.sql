CREATE TABLE IF NOT EXISTS `season_crest_reward` (
  `Source` tinyint unsigned NOT NULL COMMENT '1 season pool dungeon final encounter (value = Difficulty), 2 Mythic+ completion (value = keystone level), 3 season raid boss kill (value = Difficulty), 4 delve completion (value = tier)',
  `RangeMin` int unsigned NOT NULL,
  `RangeMax` int unsigned NOT NULL,
  `CurrencyID` int unsigned NOT NULL COMMENT 'CurrencyTypes.ID',
  `Amount` int unsigned NOT NULL,
  PRIMARY KEY (`Source`,`RangeMin`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
