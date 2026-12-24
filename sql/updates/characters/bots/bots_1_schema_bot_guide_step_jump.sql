CREATE TABLE IF NOT EXISTS `bot_guide_step_jump` (
  `step_id` int unsigned NOT NULL,
  `ord` tinyint unsigned NOT NULL,
  `on_complete` tinyint unsigned NOT NULL DEFAULT '0',
  `cond_id` int unsigned DEFAULT NULL,
  `target_order` int unsigned DEFAULT NULL,
  `target_guide` varchar(255) DEFAULT NULL,
  `label` varchar(255) DEFAULT NULL,
  PRIMARY KEY (`step_id`,`ord`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
