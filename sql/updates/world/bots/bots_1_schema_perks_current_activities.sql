CREATE TABLE IF NOT EXISTS `perks_current_activities` (
  `activity_id` int NOT NULL COMMENT 'PerksActivity ID from PerksActivity.db2',
  `is_threshold` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '0 = main list, 1 = threshold milestone slot',
  `month_start` int unsigned NOT NULL COMMENT 'Unix timestamp: window open',
  `month_end` int unsigned NOT NULL COMMENT 'Unix timestamp: window close',
  PRIMARY KEY (`activity_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Perks Program direct activity list per Trading Post month';
