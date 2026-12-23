CREATE TABLE IF NOT EXISTS `perks_activity_intervals` (
  `interval_id` int unsigned NOT NULL COMMENT 'IntervalID from PerksActivityXInterval.db2',
  `month_start` int unsigned NOT NULL COMMENT 'Unix timestamp: window open (0 = always)',
  `month_end` int unsigned NOT NULL COMMENT 'Unix timestamp: window close (INT_MAX = always)',
  `is_threshold` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0 = main activity list, 1 = trailing milestone slots',
  `comment` varchar(255) DEFAULT NULL,
  PRIMARY KEY (`interval_id`,`month_start`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Perks Program activity interval schedule';
