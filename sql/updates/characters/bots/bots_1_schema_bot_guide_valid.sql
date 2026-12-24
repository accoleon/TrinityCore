CREATE TABLE IF NOT EXISTS `bot_guide_valid` (
  `source` varchar(16) NOT NULL,
  `guide` varchar(255) NOT NULL,
  `cond_id` int unsigned NOT NULL,
  PRIMARY KEY (`source`,`guide`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
